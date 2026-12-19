#include <rocky/debug.h>
#include <rocky/parser/sema/sema.h>
#include <rocky/parser/type/typeinfer.h>
#include <stdarg.h>
#include <stdio.h>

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

static void declare(Sema* sema, Token* name, TypeExpr* type, Stmt* function) {
    if (!declare_symbol(&sema->table, name, type, function))
        sema_error(sema, name, "'%.*s' already declared in this scope", (int)name->length,
                   name->start);
}

static void check_declaration(Sema* sema, Stmt* stmt) {
    Expr** value = &stmt->defi.declaration_stmt.expr;
    TypeExpr* type = stmt->defi.declaration_stmt.type;
    if (type) {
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

static bool check_statements(Sema* sema, Stmt* body) {
    bool returns = false;
    for (Stmt* s = body; s; s = s->next) {
        if (check_stmt(sema, s))
            returns = true;
    }
    return returns;
}

static bool check_branch(Sema* sema, Stmt* branch) {
    if (branch->kind == STMT_BLOCK)
        return check_stmt(sema, branch);
    begin_scope(&sema->table);
    bool returns = check_stmt(sema, branch);
    end_scope(&sema->table);
    return returns;
}

// True means this statement guarantees a return. Loops are conservative.
static bool check_stmt(Sema* sema, Stmt* stmt) {
    switch (stmt->kind) {
    case STMT_DECLARATION:
        check_declaration(sema, stmt);
        break;
    case STMT_ASSIGN: {
        Token* name = &stmt->defi.assign_stmt.name;
        Symbol* target = resolve_symbol(&sema->table, name);
        if (!target)
            sema_error(sema, name, "variable '%.*s' is not declared", (int)name->length,
                       name->start);
        else if (target->function)
            sema_error(sema, name, "cannot assign to function '%.*s'", (int)name->length,
                       name->start);
        else {
            stmt->defi.assign_stmt.binding = target->name;
            check_value(sema, &stmt->defi.assign_stmt.value, target->type, "cannot assign value");
        }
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
    // Only function signatures are visible before their definitions.
    for (Stmt* s = program; s; s = s->next) {
        if (s->kind == STMT_FUNC) {
            if (!s->defi.func_stmt.return_type)
                s->defi.func_stmt.return_type = primitive_type(TYPE_VOID);
            declare(sema, &s->defi.func_stmt.name, s->defi.func_stmt.return_type, s);
        }
    }
    for (Stmt* s = program; s; s = s->next)
        check_stmt(sema, s);
    return sema->errors == 0;
}
