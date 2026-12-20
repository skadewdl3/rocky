/**
 * @file
 * @brief Resolve declarations and check types, scopes, and control flow.
 * @ingroup Parser
 */

#include <rocky/debug.h>
#include <rocky/parser/sema/sema.h>
#include <rocky/parser/type/typeinfer.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void init_sema(Sema* sema, Arena* arena) {
    *sema = (Sema){.arena = arena};
    init_sym_table(&sema->table);
}

void free_sema(Sema* sema) {
    free_sym_table(&sema->table);
}

void sema_error(Sema* sema, const Token* token, const char* format, ...) {
    sema->errors++;
    va_list args;
    va_start(args, format);
    fprintf(stderr, "type error at line %d col %d: ", token->line, token->column);
    vfprintf(stderr, format, args);
    fputc('\n', stderr);
    va_end(args);
}

/** Adds a name to the current scope and reports duplicate declarations. */
static void declare(Sema* sema, Token* name, TypeExpr* type, Stmt* function) {
    if (!declare_symbol(&sema->table, name, type, function))
        sema_error(sema, name, "'%.*s' already declared in this scope", (int)name->length,
                   name->start);
}

bool same_name(const Token* left, const Token* right) {
    return left->length == right->length && memcmp(left->start, right->start, left->length) == 0;
}

Stmt* find_record(const Sema* sema, const Token* name) {
    for (Stmt* stmt = sema->program; stmt; stmt = stmt->next) {
        if (stmt->kind == STMT_STRUCT && same_name(name, &stmt->defi.record_stmt.name))
            return stmt;
    }
    return NULL;
}

/** Resolves the named struct inside a type and returns TYPE_ERROR for an unknown name. */
static TypeExpr* resolve_type(Sema* sema, TypeExpr* type) {
    TypeExpr* base = type;
    while (base->kind == TYPE_POINTER || base->kind == TYPE_ARRAY)
        base = base->kind == TYPE_POINTER ? base->defi.pointer.base : base->defi.array.element;
    if (base->kind == TYPE_RECORD) {
        Token* name = &base->defi.record.name;
        base->defi.record.declaration = find_record(sema, name);
        if (!base->defi.record.declaration) {
            sema_error(sema, name, "unknown type '%.*s'", (int)name->length, name->start);
            return primitive_type(TYPE_ERROR);
        }
    }
    return type;
}

/** Tests whether a resolved field type is valid in an external struct. */
static bool c_field_type(const TypeExpr* type) {
    while (type->kind == TYPE_ARRAY)
        type = type->defi.array.element;
    return sema_type_is_numeric(type) || type->kind == TYPE_BOOL || type->kind == TYPE_POINTER ||
           (type->kind == TYPE_RECORD && type->defi.record.declaration->defi.record_stmt.external);
}

/** Checks struct names, field types, and duplicate fields. */
static void check_record(Sema* sema, Stmt* stmt) {
    Token* name = &stmt->defi.record_stmt.name;
    if (find_record(sema, name) != stmt)
        sema_error(sema, name, "duplicate struct '%.*s'", (int)name->length, name->start);
    Param* fields = stmt->defi.record_stmt.fields;
    if (!fields)
        sema_error(sema, name, "%s requires at least one field",
                   stmt->defi.record_stmt.external ? "extern struct" : "struct");
    for (Param* field = fields; field; field = field->next) {
        field->type = resolve_type(sema, field->type);
        if (stmt->defi.record_stmt.external && field->type->kind != TYPE_ERROR &&
            !c_field_type(field->type))
            sema_error(sema, &field->name, "extern struct fields require C-compatible types");
        for (const Param* previous = fields; previous != field; previous = previous->next) {
            if (same_name(&previous->name, &field->name)) {
                sema_error(sema, &field->name, "duplicate struct field '%.*s'",
                           (int)field->name.length, field->name.start);
                break;
            }
        }
    }
}

/** Parent chain used to detect recursive by-value struct fields. */
typedef struct RecordPath {
    const struct RecordPath* parent; /**< Next enclosing struct check. */
    const Stmt* record;              /**< Struct declaration checked here. */
} RecordPath;

/** Checks nested struct fields for cycles by value and excessive layout depth. */
static void check_record_layout(Sema* sema, Stmt* record, const RecordPath* path,
                                const Token* field_name) {
    if (record->defi.record_stmt.layout_checked)
        return;
    unsigned depth = 0;
    for (const RecordPath* entry = path; entry; entry = entry->parent) {
        if (entry->record == record) {
            sema_error(sema, field_name, "recursive struct field by value");
            return;
        }
        // shortcut: cap by-value nesting until layout checking uses an explicit stack.
        if (++depth == 128) {
            sema_error(sema, field_name, "struct layout is nested too deeply");
            return;
        }
    }
    RecordPath here = {path, record};
    for (const Param* field = record->defi.record_stmt.fields; field; field = field->next) {
        const TypeExpr* type = field->type;
        while (type->kind == TYPE_ARRAY)
            type = type->defi.array.element;
        if (type->kind == TYPE_RECORD)
            check_record_layout(sema, type->defi.record.declaration, &here, &field->name);
    }
    record->defi.record_stmt.layout_checked = true;
}

/** Checks whether a parameter or result type is allowed in an external function. */
static void check_extern_signature(Sema* sema, TypeExpr* type, const Token* token) {
    if (type->kind == TYPE_ARRAY)
        sema_error(sema, token, "extern functions cannot take or return arrays by value");
    else if (type->kind == TYPE_RECORD && !type->defi.record.declaration->defi.record_stmt.external)
        sema_error(sema, token, "extern functions require extern struct types by value");
}

/** Checks the initializer before binding the new variable in the current scope. */
static void check_declaration(Sema* sema, Stmt* stmt) {
    Expr** value = &stmt->defi.declaration_stmt.expr;
    TypeExpr* type = stmt->defi.declaration_stmt.type;
    if (type) {
        type = resolve_type(sema, type);
        stmt->defi.declaration_stmt.type = type;
        check_value(sema, value, type, "cannot initialize variable");
    } else {
        type = infer_expr(sema, *value);
        if (type->kind == TYPE_VOID) {
            sema_error(sema, &stmt->token, "cannot infer a variable from a void call");
            type = primitive_type(TYPE_ERROR);
        }
        stmt->defi.declaration_stmt.type = type;
    }
    // Bind after checking the initializer. An outer name is still visible here.
    declare(sema, &stmt->defi.declaration_stmt.name, type, NULL);
}

/** Checks a condition and inserts a conversion to bool when allowed. */
static void check_condition(Sema* sema, Expr** condition) {
    TypeExpr* type = infer_expr(sema, *condition);
    if (type->kind == TYPE_ERROR)
        return;
    if (!sema_type_can_convert_to_bool(type))
        sema_error(sema, &(*condition)->token, "condition requires bool or integer");
    else
        insert_conversion(sema, condition, TYPE_BOOL);
}

static bool check_stmt(Sema* sema, Stmt* stmt);

/** Checks a statement list and returns whether a statement guarantees a return. */
static bool check_statements(Sema* sema, Stmt* body) {
    bool returns = false;
    for (Stmt* s = body; s; s = s->next) {
        if (check_stmt(sema, s))
            returns = true;
    }
    return returns;
}

/** Checks a branch in its own lexical scope and reports whether it guarantees a return. */
static bool check_branch(Sema* sema, Stmt* branch) {
    if (branch->kind == STMT_BLOCK)
        return check_stmt(sema, branch);
    begin_scope(&sema->table);
    bool returns = check_stmt(sema, branch);
    end_scope(&sema->table);
    return returns;
}

/** Checks one statement. Returns true when it guarantees a function return. */
static bool check_stmt(Sema* sema, Stmt* stmt) {
    switch (stmt->kind) {
    case STMT_DECLARATION:
        check_declaration(sema, stmt);
        break;
    case STMT_ASSIGN: {
        Expr* target = stmt->defi.assign_stmt.target;
        if (target->kind == EXPR_IDENT) {
            Symbol* entry = resolve_symbol(&sema->table, &target->token);
            if (entry && entry->function) {
                sema_error(sema, &target->token, "cannot assign to function '%.*s'",
                           (int)target->token.length, target->token.start);
                break;
            }
        }

        TypeExpr* type = infer_expr(sema, target);
        if (type->kind == TYPE_ERROR)
            break;
        if (!target->is_place) {
            sema_error(sema, &target->token, "assignment requires writable storage");
            break;
        }
        if (stmt->defi.assign_stmt.op != TOKEN_EQUAL && !sema_type_is_numeric(type)) {
            sema_error(sema, &stmt->token, "%s",
                       type->kind == TYPE_POINTER
                           ? "pointer arithmetic is not allowed"
                           : "compound assignment requires a numeric target");
            break;
        }
        check_value(sema, &stmt->defi.assign_stmt.value, type, "cannot assign value");
        break;
    }
    case STMT_EXPR:
        if (stmt->defi.expr_stmt.expr)
            infer_expr(sema, stmt->defi.expr_stmt.expr);
        break;
    case STMT_BLOCK: {
        begin_scope(&sema->table);
        bool returns = check_statements(sema, stmt->defi.block_stmt.body);
        end_scope(&sema->table);
        return returns;
    }
    case STMT_IF: {
        check_condition(sema, &stmt->defi.if_stmt.cond);
        bool then_returns = check_branch(sema, stmt->defi.if_stmt.body);
        bool else_returns =
            stmt->defi.if_stmt.else_body && check_branch(sema, stmt->defi.if_stmt.else_body);
        return then_returns && else_returns;
    }
    case STMT_WHILE:
        check_condition(sema, &stmt->defi.while_stmt.cond);
        sema->loop_depth++;
        check_branch(sema, stmt->defi.while_stmt.body);
        sema->loop_depth--;
        break;
    case STMT_FOR:
        begin_scope(&sema->table);
        check_stmt(sema, stmt->defi.for_stmt.declaration);
        check_condition(sema, &stmt->defi.for_stmt.cond);
        check_stmt(sema, stmt->defi.for_stmt.update);
        sema->loop_depth++;
        check_branch(sema, stmt->defi.for_stmt.body);
        sema->loop_depth--;
        end_scope(&sema->table);
        break;
    case STMT_BREAK:
    case STMT_CONTINUE:
        if (!sema->loop_depth)
            sema_error(sema, &stmt->token, "%s outside a loop", stmt_kind_str(stmt->kind));
        break;
    case STMT_RETURN:
        if (sema->current_return_type->kind == TYPE_VOID) {
            if (stmt->defi.return_stmt.value)
                sema_error(sema, &stmt->token, "void function cannot return a value");
        } else if (!stmt->defi.return_stmt.value) {
            sema_error(sema, &stmt->token, "return requires a value");
        } else {
            check_value(sema, &stmt->defi.return_stmt.value, sema->current_return_type,
                        "cannot return value");
        }
        return true;
    case STMT_STRUCT:
        break;
    case STMT_FUNC: {
        begin_scope(&sema->table);
        for (Param* p = stmt->defi.func_stmt.params; p; p = p->next)
            declare(sema, &p->name, p->type, NULL);
        Stmt* body = stmt->defi.func_stmt.body;
        if (body) {
            sema->current_return_type = stmt->defi.func_stmt.return_type;
            bool returns = check_statements(sema, body->defi.block_stmt.body);
            if (!returns && sema->current_return_type->kind != TYPE_VOID)
                sema_error(sema, &stmt->defi.func_stmt.name, "missing return on some paths");
            sema->current_return_type = NULL;
        }
        end_scope(&sema->table);
        break;
    }
    }
    return false;
}

bool sema_check(Sema* sema, Stmt* program) {
    sema->program = program;
    for (Stmt* s = program; s; s = s->next)
        if (s->kind == STMT_STRUCT)
            check_record(sema, s);

    for (Stmt* s = program; s; s = s->next)
        if (s->kind == STMT_STRUCT)
            check_record_layout(sema, s, NULL, &s->defi.record_stmt.name);

    // Function signatures are visible before their definitions. The value pass keeps variable
    // order.
    for (Stmt* s = program; s; s = s->next) {
        if (s->kind == STMT_FUNC) {
            if (!s->defi.func_stmt.return_type)
                s->defi.func_stmt.return_type = primitive_type(TYPE_VOID);
            else
                s->defi.func_stmt.return_type = resolve_type(sema, s->defi.func_stmt.return_type);
            for (Param* p = s->defi.func_stmt.params; p; p = p->next)
                p->type = resolve_type(sema, p->type);
            if (!s->defi.func_stmt.body) {
                check_extern_signature(sema, s->defi.func_stmt.return_type,
                                       &s->defi.func_stmt.name);
                for (Param* p = s->defi.func_stmt.params; p; p = p->next)
                    check_extern_signature(sema, p->type, &p->name);
            }
            declare(sema, &s->defi.func_stmt.name, s->defi.func_stmt.return_type, s);
        }
    }
    for (Stmt* s = program; s; s = s->next)
        check_stmt(sema, s);
    return sema->errors == 0;
}
