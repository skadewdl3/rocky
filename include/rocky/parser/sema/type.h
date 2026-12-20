/**
 * @file
 * @brief Primitive types and rules for type comparison and conversion.
 * @ingroup Parser
 */

#ifndef ROCKY_SEMA_TYPE_H
#define ROCKY_SEMA_TYPE_H

#include <rocky/parser/nodes.h>

/**
 * @brief Maps a built-in type keyword token to its semantic type kind.
 * @param token Token kind returned for a type name.
 * @return Matching primitive kind, or TYPE_ERROR when @p token is not a type.
 */
TypeKind builtin_type_from_token(TokenKind token);

/** @brief Returns the width in bits for an integer type, or zero otherwise. */
unsigned integer_bits(TypeKind kind);

/** @brief Returns true for signed integer kinds. */
bool signed_integer(TypeKind kind);

/** @brief Returns true for f32 and f64. */
bool float_type(TypeKind kind);

/**
 * @brief Returns a shared immutable description of a primitive type.
 * @param kind Primitive kind to look up.
 * @return Shared type description for the primitive kind.
 *
 * The parser and semantic checker share these descriptions. Do not modify or
 * free the returned value.
 */
TypeExpr* primitive_type(TypeKind kind);

/** @brief Tests whether two complete type descriptions are equal. */
bool sema_type_equal(const TypeExpr* left, const TypeExpr* right);

/**
 * @brief Tests whether a value can be used at a target type without a cast.
 * @param target Required type.
 * @param value Type of the available value.
 * @return true for equal types or a lossless implicit conversion.
 *
 * Integer conversions must preserve signedness and fit in a wider type.
 * Floating-point conversions only widen f32 to f64. Conversion to usize is
 * never implicit, including from another integer type.
 */
bool sema_type_assignable(const TypeExpr* target, const TypeExpr* value);

/** @brief Tests whether a type is an integer type, including usize. */
bool sema_type_is_integer(const TypeExpr* type);

/** @brief Tests whether a type is an integer or floating-point type. */
bool sema_type_is_numeric(const TypeExpr* type);

/** @brief Tests whether a value can be used as a condition. */
bool sema_type_can_convert_to_bool(const TypeExpr* type);

/**
 * @brief Finds a numeric type that can represent both operands losslessly.
 * @return A shared common type, or TYPE_ERROR when no such type exists.
 */
TypeExpr* sema_type_common_numeric(TypeExpr* left, TypeExpr* right);

#endif
