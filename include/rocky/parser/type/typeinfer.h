/**
 * @file
 * @brief Expression types and implicit conversions in the syntax tree.
 * @ingroup Parser
 */

#ifndef ROCKY_TYPEINFER_H
#define ROCKY_TYPEINFER_H

#include <rocky/parser/sema/sema.h>

/**
 * @brief Infers and checks an expression's type.
 * @param sema Active semantic-analysis state.
 * @param expr Expression to check.
 * @return Shared type description. TYPE_ERROR means a diagnostic was reported.
 *
 * This pass also resolves names and records type information in the expression
 * tree. Expected types from declarations and function calls can guide numeric
 * literal inference.
 */
TypeExpr* infer_expr(Sema* sema, Expr* expr);

/**
 * @brief Wraps an expression in an implicit conversion node when needed.
 * @param sema Semantic state that owns the new syntax node.
 * @param expr Expression slot to replace.
 * @param target Type kind to convert to.
 *
 * Call this only after checking that the conversion is allowed. The original
 * expression becomes the operand of the new cast node.
 */
void insert_conversion(Sema* sema, Expr** expr, TypeKind target);

/**
 * @brief Checks a value against a required type and inserts a valid conversion.
 * @param sema Active semantic-analysis state.
 * @param value Expression slot; it may be replaced by a conversion node.
 * @param target Required type.
 * @param message Context text used if the types do not match.
 *
 * This reports an error through the semantic checker when the value cannot be
 * used at the required type. Fixed-size array literals use the target's element
 * type and length during checking.
 */
void check_value(Sema* sema, Expr** value, TypeExpr* target, const char* message);

#endif
