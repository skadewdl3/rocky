#include <rocky/parser/sema/type.h>

TypeExpr* primitive_type(TypeKind kind) {
    static TypeExpr types[] = {
        [TYPE_INT] = {.kind = TYPE_INT},           [TYPE_FLOAT] = {.kind = TYPE_FLOAT},
        [TYPE_STRING] = {.kind = TYPE_STRING},     [TYPE_BOOL] = {.kind = TYPE_BOOL},
        [TYPE_SIZE_T] = {.kind = TYPE_SIZE_T},     [TYPE_VOID] = {.kind = TYPE_VOID},
        [TYPE_FUNCTION] = {.kind = TYPE_FUNCTION}, [TYPE_ERROR] = {.kind = TYPE_ERROR},
    };
    return &types[kind];
}

bool sema_type_equal(const TypeExpr* left, const TypeExpr* right) {
    while (left->kind == TYPE_POINTER && right->kind == TYPE_POINTER) {
        left = left->defi.pointer.base;
        right = right->defi.pointer.base;
    }
    return left->kind == right->kind;
}

bool sema_type_assignable(const TypeExpr* target, const TypeExpr* value) {
    return sema_type_equal(target, value) ||
           (target->kind == TYPE_FLOAT && value->kind == TYPE_INT);
}

bool sema_type_is_integer(const TypeExpr* type) {
    return type->kind == TYPE_INT || type->kind == TYPE_SIZE_T;
}

bool sema_type_is_numeric(const TypeExpr* type) {
    return sema_type_is_integer(type) || type->kind == TYPE_FLOAT;
}

bool sema_type_can_convert_to_bool(const TypeExpr* type) {
    return type->kind == TYPE_BOOL || sema_type_is_integer(type);
}

TypeExpr* sema_type_common_numeric(TypeExpr* left, TypeExpr* right) {
    if (sema_type_is_numeric(left) && sema_type_is_numeric(right)) {
        if (sema_type_assignable(left, right))
            return left;
        if (sema_type_assignable(right, left))
            return right;
    }
    return primitive_type(TYPE_ERROR);
}
