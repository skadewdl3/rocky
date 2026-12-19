#include <rocky/debug.h>
#include <rocky/parser/type/typeinfer.h>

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

void check_value(Sema* sema, Expr** value, TypeExpr* target, const char* message) {
    TypeExpr* source = infer_expr(sema, *value);
    if (source->kind == TYPE_ERROR || target->kind == TYPE_ERROR)
        return;
    if (!sema_type_assignable(target, source)) {
        sema_error(sema, &(*value)->token, "%s (expected %s, got %s)", message,
                   datatype_str(target->kind), datatype_str(source->kind));
        return;
    }
    insert_conversion(sema, value, target->kind);
}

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

static TypeExpr* infer_binary(Sema* sema, Expr* expr) {
    TypeExpr* left = infer_expr(sema, expr->as.binary.lhs);
    TypeExpr* right = infer_expr(sema, expr->as.binary.rhs);
    if (left->kind == TYPE_ERROR || right->kind == TYPE_ERROR)
        return primitive_type(TYPE_ERROR);

    BinaryOp op = expr->as.binary.op;
    TypeExpr* common = sema_type_common_numeric(left, right);
    TypeExpr* boolean = primitive_type(TYPE_BOOL);
    const char* error = NULL;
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
        if (sema_type_is_integer(left) && left->kind == right->kind)
            return left;
        error = "operator requires matching integer operands";
        break;
    case BINOP_EQ:
    case BINOP_NEQ:
        if (left->kind != TYPE_VOID && sema_type_equal(left, right))
            return boolean;
        if (common->kind == TYPE_ERROR)
            error = "equality requires compatible values";
        break;
    case BINOP_LT:
    case BINOP_GT:
    case BINOP_LE:
    case BINOP_GE:
    case BINOP_ADD:
    case BINOP_SUB:
    case BINOP_MUL:
    case BINOP_DIV:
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
    return op == BINOP_ADD || op == BINOP_SUB || op == BINOP_MUL || op == BINOP_DIV ? common
                                                                                    : boolean;
}

static TypeExpr* infer_type(Sema* sema, Expr* expr) {
    Token* token = &expr->token;
    switch (expr->kind) {
    case EXPR_INT_LIT:
        return primitive_type(TYPE_INT);
    case EXPR_FLOAT_LIT:
        return primitive_type(TYPE_FLOAT);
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
            return entry->type;
        }
        break;
    }
    case EXPR_CALL:
        return infer_call(sema, expr);
    case EXPR_BINARY:
        return infer_binary(sema, expr);
    case EXPR_UNARY: {
        TypeExpr* operand = infer_expr(sema, expr->as.unary.operand);
        UnaryOp op = expr->as.unary.op;
        if (operand->kind == TYPE_ERROR || (op == UNOP_NEG && sema_type_is_numeric(operand)) ||
            (op == UNOP_BITNOT && sema_type_is_integer(operand)) ||
            (op == UNOP_LOGICNOT && operand->kind == TYPE_BOOL))
            return operand;
        sema_error(sema, token, "invalid operand for '%s'", unary_op_str(op));
        break;
    }
    case EXPR_CAST: {
        TypeExpr* source = infer_expr(sema, expr->as.cast.operand);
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
