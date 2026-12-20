/**
 * @file
 * @brief Compare types and select lossless numeric conversions.
 * @ingroup Parser
 */

#include <rocky/parser/sema/type.h>
#include <limits.h>

TypeKind builtin_type_from_token(TokenKind token) {
    switch (token) {
    case TOKEN_TYPE_I8:
        return TYPE_I8;
    case TOKEN_TYPE_I16:
        return TYPE_I16;
    case TOKEN_TYPE_I32:
        return TYPE_I32;
    case TOKEN_TYPE_I64:
        return TYPE_I64;
    case TOKEN_TYPE_U8:
        return TYPE_U8;
    case TOKEN_TYPE_U16:
        return TYPE_U16;
    case TOKEN_TYPE_U32:
        return TYPE_U32;
    case TOKEN_TYPE_U64:
        return TYPE_U64;
    case TOKEN_TYPE_USIZE:
        return TYPE_USIZE;
    case TOKEN_TYPE_F32:
        return TYPE_F32;
    case TOKEN_TYPE_F64:
        return TYPE_F64;
    case TOKEN_TYPE_BOOL:
        return TYPE_BOOL;
    case TOKEN_TYPE_STRING:
        return TYPE_STRING;
    default:
        return TYPE_ERROR;
    }
}

TypeExpr* primitive_type(TypeKind kind) {
    static TypeExpr types[] = {
        [TYPE_I8] = {.kind = TYPE_I8},       [TYPE_I16] = {.kind = TYPE_I16},
        [TYPE_I32] = {.kind = TYPE_I32},     [TYPE_I64] = {.kind = TYPE_I64},
        [TYPE_U8] = {.kind = TYPE_U8},       [TYPE_U16] = {.kind = TYPE_U16},
        [TYPE_U32] = {.kind = TYPE_U32},     [TYPE_U64] = {.kind = TYPE_U64},
        [TYPE_USIZE] = {.kind = TYPE_USIZE},
        [TYPE_F32] = {.kind = TYPE_F32},     [TYPE_F64] = {.kind = TYPE_F64},
        [TYPE_BOOL] = {.kind = TYPE_BOOL},   [TYPE_STRING] = {.kind = TYPE_STRING},
        [TYPE_VOID] = {.kind = TYPE_VOID},   [TYPE_FUNCTION] = {.kind = TYPE_FUNCTION},
        [TYPE_ERROR] = {.kind = TYPE_ERROR},
    };
    return &types[kind];
}

bool sema_type_equal(const TypeExpr* left, const TypeExpr* right) {
    while (left->kind == right->kind) {
        switch (left->kind) {
        case TYPE_POINTER:
            left = left->defi.pointer.base;
            right = right->defi.pointer.base;
            break;
        case TYPE_ARRAY:
            if (left->defi.array.length != right->defi.array.length)
                return false;
            left = left->defi.array.element;
            right = right->defi.array.element;
            break;
        case TYPE_RECORD:
            return left->defi.record.declaration == right->defi.record.declaration;
        default:
            return true;
        }
    }
    return false;
}

unsigned integer_bits(TypeKind kind) {
    switch (kind) {
    case TYPE_I8:
    case TYPE_U8:
        return 8;
    case TYPE_I16:
    case TYPE_U16:
        return 16;
    case TYPE_I32:
    case TYPE_U32:
        return 32;
    case TYPE_I64:
    case TYPE_U64:
        return 64;
    case TYPE_USIZE:
        return sizeof(uintptr_t) * CHAR_BIT;
    default:
        return 0;
    }
}

bool signed_integer(TypeKind kind) {
    return kind == TYPE_I8 || kind == TYPE_I16 || kind == TYPE_I32 || kind == TYPE_I64;
}

bool float_type(TypeKind kind) {
    return kind == TYPE_F32 || kind == TYPE_F64;
}

bool sema_type_assignable(const TypeExpr* target, const TypeExpr* value) {
    if (sema_type_equal(target, value))
        return true;
    if (target->kind == TYPE_USIZE)
        return false;

    unsigned from_bits = integer_bits(value->kind);
    unsigned to_bits = integer_bits(target->kind);
    if (from_bits && to_bits)
        return from_bits < to_bits && signed_integer(target->kind) == signed_integer(value->kind);

    if (float_type(target->kind)) {
        if (from_bits) {
            // Every source value must fit in the floating-point significand.
            unsigned precision = target->kind == TYPE_F32 ? 24 : 53;
            return from_bits - signed_integer(value->kind) <= precision;
        }
        return target->kind == TYPE_F64 && value->kind == TYPE_F32;
    }
    return false;
}

bool sema_type_is_integer(const TypeExpr* type) {
    return integer_bits(type->kind) != 0;
}

bool sema_type_is_numeric(const TypeExpr* type) {
    return sema_type_is_integer(type) || float_type(type->kind);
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
