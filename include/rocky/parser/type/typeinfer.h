#ifndef ROCKY_TYPEINFER_H
#define ROCKY_TYPEINFER_H

#include <rocky/parser/sema/sema.h>

// Check operands and record each result in the syntax tree.
TypeExpr* infer_expr(Sema* sema, Expr* expr);
void insert_conversion(Sema* sema, Expr** expr, TypeKind target);
void check_value(Sema* sema, Expr** value, TypeExpr* target, const char* message);

#endif
