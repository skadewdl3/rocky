/**
 * @file
 * @brief Infer expression types and insert implicit casts in the syntax tree.
 * @ingroup Parser
 */

#include <math.h>
#include <rocky/debug.h>
#include <rocky/parser/type/typeinfer.h>
#include <stdlib.h>

static TypeExpr* infer_array(Sema* sema, Expr* expr, TypeExpr* expected);

/** Tests whether an expression is an integer or floating-point literal. */
static bool numeric_literal(const Expr* expr) {
    return expr->kind == EXPR_INT_LIT || expr->kind == EXPR_FLOAT_LIT;
}

/** Selects a numeric literal type using the preferred kind and checks its range. */
static TypeExpr* infer_literal(Sema* sema, Expr* expr, TypeKind preferred) {
    if (expr->kind == EXPR_INT_LIT) {
        TypeKind kind = integer_bits(preferred) ? preferred : TYPE_I32;
        unsigned width = integer_bits(kind);
        bool is_signed = signed_integer(kind);
        bool negative = expr->as.integer.negative;
        uint64_t magnitude = expr->as.integer.magnitude;
        uint64_t limit = UINT64_MAX >> (64 - width + is_signed);
        if ((negative && !is_signed) || magnitude > limit + (negative && is_signed)) {
            sema_error(sema, &expr->token, "integer literal is out of range for %s",
                       datatype_str(kind));
            return primitive_type(TYPE_ERROR);
        }
        return primitive_type(kind);
    }

    if (preferred == TYPE_F32) {
        // Parse at the requested precision to avoid rounding a double twice.
        float value = strtof(expr->token.start, NULL);
        if (!isfinite(value) || (value == 0.0f && expr->as.fval != 0.0)) {
            sema_error(sema, &expr->token, "float literal is out of range for f32");
            return primitive_type(TYPE_ERROR);
        }
        expr->as.fval = signbit(expr->as.fval) ? -value : value;
        return primitive_type(TYPE_F32);
    }
    return primitive_type(TYPE_F64);
}

/** Uses a preferred type for numeric literals and records the inferred type. */
static TypeExpr* infer_expr_as(Sema* sema, Expr* expr, TypeKind preferred) {
    if (!numeric_literal(expr))
        return infer_expr(sema, expr);
    TypeExpr* type = infer_literal(sema, expr, preferred);
    expr->type = type;
    return type;
}

// Keep the original operand type so the next pass can select a conversion.
void insert_conversion(Sema* sema, Expr** expr, TypeKind target) {
    if ((*expr)->type->kind == target)
        return;
    Expr* cast = arena_alloc(sema->arena, sizeof(*cast));
    *cast = (Expr){.kind = EXPR_CAST,
                   .token = (*expr)->token,
                   .type = primitive_type(target),
                   .as.cast = {target, *expr}};
    *expr = cast;
}

/** Checks assignment compatibility and inserts a cast. Returns false on a type error. */
static bool convert_value(Sema* sema, Expr** value, TypeExpr* target, const TypeExpr* source,
                          const char* message) {
    if (source->kind == TYPE_ERROR || target->kind == TYPE_ERROR)
        return false;
    if (!sema_type_assignable(target, source)) {
        if (target->kind == TYPE_RECORD && source->kind == TYPE_RECORD) {
            const Token* expected = &target->defi.record.name;
            const Token* actual = &source->defi.record.name;
            sema_error(sema, &(*value)->token, "%s (expected %.*s, got %.*s)", message,
                       (int)expected->length, expected->start, (int)actual->length, actual->start);
        } else if (target->kind == TYPE_POINTER && source->kind == TYPE_ARRAY) {
            sema_error(sema, &(*value)->token, "arrays do not decay to pointers");
        } else if (target->kind == TYPE_ARRAY && source->kind == TYPE_ARRAY &&
                   target->defi.array.length != source->defi.array.length) {
            sema_error(sema, &(*value)->token, "%s (array lengths differ)", message);
        } else {
            sema_error(sema, &(*value)->token, "%s (expected %s, got %s)", message,
                       datatype_str(target->kind), datatype_str(source->kind));
        }
        return false;
    }
    insert_conversion(sema, value, target->kind);
    return true;
}

void check_value(Sema* sema, Expr** value, TypeExpr* target, const char* message) {
    TypeExpr* source;
    if ((*value)->kind == EXPR_ARRAY && target->kind == TYPE_ARRAY) {
        source = infer_array(sema, *value, target);
        (*value)->type = source;
    } else {
        source = infer_expr_as(sema, *value, target->kind);
    }
    convert_value(sema, value, target, source, message);
}

/** Checks array elements and length against an optional expected type, or infers the array type. */
static TypeExpr* infer_array(Sema* sema, Expr* expr, TypeExpr* expected) {
    uint64_t length = 0;
    ExprList* items = expr->as.elements;
    TypeExpr* element = expected ? expected->defi.array.element : NULL;
    int errors = sema->errors;

    for (ExprList* item = items; item; item = item->next) {
        length++;
        if (expected || numeric_literal(item->expr))
            continue;
        TypeExpr* type = infer_expr(sema, item->expr);
        if (type->kind == TYPE_ERROR)
            continue;
        if (!element || sema_type_assignable(type, element))
            element = type;
    }

    if (length == 0 || (expected && length != expected->defi.array.length)) {
        sema_error(sema, &expr->token,
                   length ? "array literal length does not match its type"
                          : "array literal requires at least one element");
        return primitive_type(TYPE_ERROR);
    }

    if (!element) {
        // All items are numeric literals, or another diagnostic already explains the failure.
        if (sema->errors != errors)
            return primitive_type(TYPE_ERROR);
        element = primitive_type(TYPE_I32);
        for (ExprList* item = items; item; item = item->next) {
            if (item->expr->kind == EXPR_FLOAT_LIT) {
                element = primitive_type(TYPE_F64);
                break;
            }
        }
    }
    if (element->kind == TYPE_VOID) {
        sema_error(sema, &expr->token, "array elements cannot have type void");
        return primitive_type(TYPE_ERROR);
    }

    for (ExprList* item = items; item; item = item->next) {
        if (expected) {
            check_value(sema, &item->expr, element, "incompatible array element type");
        } else {
            const TypeExpr* type = numeric_literal(item->expr)
                                       ? infer_expr_as(sema, item->expr, element->kind)
                                       : item->expr->type;
            convert_value(sema, &item->expr, element, type, "incompatible array element type");
        }
    }
    if (sema->errors != errors)
        return primitive_type(TYPE_ERROR);
    if (expected)
        return expected;
    TypeExpr* array = arena_alloc(sema->arena, sizeof(*array));
    *array = (TypeExpr){.kind = TYPE_ARRAY, .defi.array = {element, length}};
    return array;
}

/** Finds a named field in a struct declaration, or returns NULL. */
static const Param* find_field(const Stmt* record, const Token* name) {
    for (const Param* field = record->defi.record_stmt.fields; field; field = field->next)
        if (same_name(&field->name, name))
            return field;
    return NULL;
}

/** Resolves a struct literal, checks its field values, and creates its type description. */
static TypeExpr* infer_record(Sema* sema, Expr* expr) {
    Token* name = &expr->token;
    Stmt* record = find_record(sema, name);
    if (!record) {
        sema_error(sema, name, "unknown struct '%.*s'", (int)name->length, name->start);
        return primitive_type(TYPE_ERROR);
    }
    for (FieldInit* init = expr->as.fields; init; init = init->next) {
        init->field = find_field(record, &init->name);
        if (!init->field) {
            sema_error(sema, &init->name, "unknown field '%.*s'", (int)init->name.length,
                       init->name.start);
            continue;
        }
        for (FieldInit* previous = expr->as.fields; previous != init; previous = previous->next) {
            if (previous->field == init->field) {
                sema_error(sema, &init->name, "duplicate initializer for field '%.*s'",
                           (int)init->name.length, init->name.start);
                break;
            }
        }
        check_value(sema, &init->value, init->field->type, "incompatible field type");
    }
    for (const Param* field = record->defi.record_stmt.fields; field; field = field->next) {
        const FieldInit* init = expr->as.fields;
        while (init && init->field != field)
            init = init->next;
        if (!init)
            sema_error(sema, name, "missing initializer for field '%.*s'", (int)field->name.length,
                       field->name.start);
    }
    TypeExpr* type = arena_alloc(sema->arena, sizeof(*type));
    *type = (TypeExpr){.kind = TYPE_RECORD, .defi.record = {*name, record}};
    return type;
}

/** Resolves a struct field and preserves the base expression storage status. */
static TypeExpr* infer_field(Sema* sema, Expr* expr) {
    Expr* base = expr->as.field.base;
    TypeExpr* type = infer_expr(sema, base);
    if (type->kind == TYPE_ERROR)
        return type;
    if (type->kind != TYPE_RECORD) {
        sema_error(sema, &expr->token, "field access requires a struct value");
        return primitive_type(TYPE_ERROR);
    }
    Token* name = &expr->as.field.name;
    const Param* field = find_field(type->defi.record.declaration, name);
    if (!field) {
        sema_error(sema, name, "unknown field '%.*s'", (int)name->length, name->start);
        return primitive_type(TYPE_ERROR);
    }
    expr->as.field.field = field;
    expr->is_place = base->is_place;
    return field->type;
}

/** Checks an array index and constant bounds, then returns the element type. */
static TypeExpr* infer_index(Sema* sema, Expr* expr) {
    Expr* base = expr->as.subscript.base;
    Expr* index = expr->as.subscript.index;
    TypeExpr* type = infer_expr(sema, base);
    if (type->kind == TYPE_ERROR)
        return type;
    if (type->kind != TYPE_ARRAY) {
        sema_error(sema, &expr->token, "indexing requires an array value");
        return primitive_type(TYPE_ERROR);
    }

    TypeExpr* index_type;
    if (index->kind == EXPR_INT_LIT) {
        if (index->as.integer.negative || index->as.integer.magnitude >= type->defi.array.length) {
            sema_error(sema, &index->token, "array index is out of bounds");
            return primitive_type(TYPE_ERROR);
        }
        index_type = infer_expr_as(sema, index, TYPE_USIZE);
    } else {
        index_type = infer_expr(sema, index);
    }
    if (index_type->kind == TYPE_ERROR)
        return index_type;
    if (index_type->kind != TYPE_USIZE) {
        sema_error(sema, &index->token, "array index requires usize");
        return primitive_type(TYPE_ERROR);
    }
    expr->is_place = base->is_place;
    return type->defi.array.element;
}

/** Resolves a function call, checks its arguments, and returns the declared result type. */
static TypeExpr* infer_call(Sema* sema, Expr* expr) {
    Expr* callee = expr->as.call.callee;
    if (callee->kind != EXPR_IDENT) {
        sema_error(sema, &callee->token, "call target must be a function identifier");
        return primitive_type(TYPE_ERROR);
    }
    Token* name = &callee->token;
    Symbol* symbol = resolve_symbol(&sema->table, name);
    if (!symbol) {
        sema_error(sema, name, "function '%.*s' is not declared", (int)name->length, name->start);
        return primitive_type(TYPE_ERROR);
    }
    if (!symbol->function) {
        sema_error(sema, name, "expression is not callable");
        return primitive_type(TYPE_ERROR);
    }
    callee->as.binding = symbol->name;
    callee->type = primitive_type(TYPE_FUNCTION);
    Param* param = symbol->function->defi.func_stmt.params;
    int expected = 0, actual = 0;
    for (ExprList* arg = expr->as.call.args; arg; arg = arg->next) {
        actual++;
        if (param) {
            check_value(sema, &arg->expr, param->type, "incompatible argument type");
            param = param->next;
            expected++;
        } else {
            infer_expr(sema, arg->expr);
        }
    }
    for (; param; param = param->next)
        expected++;
    if (actual != expected)
        sema_error(sema, name, "function '%.*s' expects %d argument(s), got %d", (int)name->length,
                   name->start, expected, actual);
    return symbol->type;
}

/** Checks binary operands, inserts allowed numeric conversions, and returns the result type. */
static TypeExpr* infer_binary(Sema* sema, Expr* expr) {
    Expr* lhs = expr->as.binary.lhs;
    Expr* rhs = expr->as.binary.rhs;
    TypeExpr* left;
    TypeExpr* right;
    if (numeric_literal(lhs) && !numeric_literal(rhs)) {
        right = infer_expr(sema, rhs);
        left = infer_expr_as(sema, lhs, right->kind);
    } else {
        left = infer_expr(sema, lhs);
        right = infer_expr_as(sema, rhs, left->kind);
    }
    if (left->kind == TYPE_ERROR || right->kind == TYPE_ERROR)
        return primitive_type(TYPE_ERROR);

    BinaryOp op = expr->as.binary.op;
    if ((op == BINOP_ADD || op == BINOP_SUB) &&
        (left->kind == TYPE_POINTER || right->kind == TYPE_POINTER)) {
        sema_error(sema, &expr->token, "pointer arithmetic is not allowed");
        return primitive_type(TYPE_ERROR);
    }
    TypeExpr* common = sema_type_common_numeric(left, right);
    TypeExpr* boolean = primitive_type(TYPE_BOOL);
    const char* error = NULL;
    TypeExpr* result = boolean;
    switch (op) {
    case BINOP_AND:
    case BINOP_OR:
        if (left->kind == TYPE_BOOL && right->kind == TYPE_BOOL)
            return boolean;
        error = "logical operators require bool operands";
        break;
    case BINOP_MOD:
    case BINOP_BAND:
    case BINOP_BOR:
    case BINOP_BXOR:
    case BINOP_SHL:
    case BINOP_SHR:
        if (!sema_type_is_integer(common))
            error = "operator requires compatible integer operands";
        result = common;
        break;
    case BINOP_EQ:
    case BINOP_NEQ:
        if (left->kind != TYPE_VOID && left->kind != TYPE_RECORD && left->kind != TYPE_ARRAY &&
            sema_type_equal(left, right))
            return boolean;
        if (common->kind == TYPE_ERROR)
            error = "equality requires compatible values";
        break;
    case BINOP_LT:
    case BINOP_GT:
    case BINOP_LE:
    case BINOP_GE:
        if (common->kind == TYPE_ERROR)
            error = "operator requires compatible numeric operands";
        break;
    case BINOP_ADD:
    case BINOP_SUB:
    case BINOP_MUL:
    case BINOP_DIV:
        result = common;
        if (common->kind == TYPE_ERROR)
            error = "operator requires compatible numeric operands";
        break;
    }
    if (error) {
        sema_error(sema, &expr->token, "%s", error);
        return primitive_type(TYPE_ERROR);
    }
    insert_conversion(sema, &expr->as.binary.lhs, common->kind);
    insert_conversion(sema, &expr->as.binary.rhs, common->kind);
    return result;
}

/** Selects type rules by expression kind and records resolved names and storage status. */
static TypeExpr* infer_type(Sema* sema, Expr* expr) {
    Token* token = &expr->token;
    switch (expr->kind) {
    case EXPR_INT_LIT:
    case EXPR_FLOAT_LIT:
        return infer_literal(sema, expr, TYPE_ERROR);
    case EXPR_STRING_LIT:
        return primitive_type(TYPE_STRING);
    case EXPR_BOOL_LIT:
        return primitive_type(TYPE_BOOL);
    case EXPR_IDENT: {
        Symbol* entry = resolve_symbol(&sema->table, token);
        if (!entry)
            sema_error(sema, token, "variable '%.*s' used before declaration", (int)token->length,
                       token->start);
        else if (entry->function)
            sema_error(sema, token, "function '%.*s' requires a call", (int)token->length,
                       token->start);
        else {
            expr->as.binding = entry->name;
            expr->is_place = true;
            return entry->type;
        }
        break;
    }
    case EXPR_CALL:
        return infer_call(sema, expr);
    case EXPR_ARRAY:
        return infer_array(sema, expr, NULL);
    case EXPR_RECORD:
        return infer_record(sema, expr);
    case EXPR_FIELD:
        return infer_field(sema, expr);
    case EXPR_INDEX:
        return infer_index(sema, expr);
    case EXPR_BINARY:
        return infer_binary(sema, expr);
    case EXPR_UNARY: {
        TypeExpr* operand = infer_expr(sema, expr->as.unary.operand);
        UnaryOp op = expr->as.unary.op;
        if (operand->kind == TYPE_ERROR)
            return operand;
        if (op == UNOP_ADDRESS) {
            if (!expr->as.unary.operand->is_place) {
                sema_error(sema, token, "address-of requires writable storage");
                break;
            }
            TypeExpr* pointer = arena_alloc(sema->arena, sizeof(*pointer));
            *pointer = (TypeExpr){.kind = TYPE_POINTER, .defi.pointer = {operand}};
            return pointer;
        }
        if (op == UNOP_DEREF) {
            if (operand->kind != TYPE_POINTER) {
                sema_error(sema, token, "dereference requires a pointer");
                break;
            }
            expr->is_place = true;
            return operand->defi.pointer.base;
        }
        if ((op == UNOP_NEG && (signed_integer(operand->kind) || float_type(operand->kind))) ||
            (op == UNOP_BITNOT && sema_type_is_integer(operand)) ||
            (op == UNOP_LOGICNOT && operand->kind == TYPE_BOOL))
            return operand;
        sema_error(sema, token, "invalid operand for '%s'", unary_op_str(op));
        break;
    }
    case EXPR_CAST: {
        TypeExpr* source = infer_expr_as(sema, expr->as.cast.operand, expr->as.cast.to);
        TypeExpr* target = primitive_type(expr->as.cast.to);
        if (source->kind == TYPE_ERROR)
            return source;
        if (sema_type_equal(source, target) ||
            (sema_type_is_numeric(source) && sema_type_is_numeric(target)) ||
            (target->kind == TYPE_BOOL && sema_type_can_convert_to_bool(source)))
            return target;
        sema_error(sema, token, "invalid cast");
        break;
    }
    }
    return primitive_type(TYPE_ERROR);
}

TypeExpr* infer_expr(Sema* sema, Expr* expr) {
    TypeExpr* type = infer_type(sema, expr);
    expr->type = type;
    return type;
}
