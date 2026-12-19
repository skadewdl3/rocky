#ifndef ROCKY_SEMA_TYPE_H
#define ROCKY_SEMA_TYPE_H

#include <rocky/parser/nodes.h>

// The parser and the checker share immutable type descriptions.
TypeExpr* primitive_type(TypeKind kind);
bool sema_type_equal(const TypeExpr* left, const TypeExpr* right);
bool sema_type_assignable(const TypeExpr* target, const TypeExpr* value);
bool sema_type_is_integer(const TypeExpr* type);
bool sema_type_is_numeric(const TypeExpr* type);
bool sema_type_can_convert_to_bool(const TypeExpr* type);
TypeExpr* sema_type_common_numeric(TypeExpr* left, TypeExpr* right);

#endif
