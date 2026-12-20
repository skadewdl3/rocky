/** @defgroup Debug Debugging and diagnostics
 * @brief Inspect tokens, syntax trees, and semantic state.
 */

/**
 * @file debug.h
 * @brief Diagnostic tools and AST printers.
 * @ingroup Debug
 */

#ifndef ROCKY_DEBUG_DEBUG_H
#define ROCKY_DEBUG_DEBUG_H

#include <rocky/lexer/token.h>
#include <rocky/parser/ast.h>
#include <rocky/parser/nodes.h>

/** @brief Bitmask controlling which token fields are printed. */
typedef enum {
    TOK_PRINT_FLAG_KIND = 1 << 0,   /**< Token category. */
    TOK_PRINT_FLAG_LEXEME = 1 << 1, /**< Source text or lexer error message. */
    TOK_PRINT_FLAG_LINE = 1 << 2,   /**< Source line number. */
    TOK_PRINT_FLAG_COL = 1 << 3,    /**< Source column number. */
    TOK_PRINT_ALL = 0xF,            /**< All four token fields. */
} TokenPrintFlags;

/** @brief Converts token kind to display string. */
const char* token_type_str(TokenKind type);

/** @brief Converts unary operator to display string. */
const char* unary_op_str(UnaryOp op);

/** @brief Converts type kind to display string. */
const char* datatype_str(TypeKind t);

/** @brief Converts binary operator to display string. */
const char* binary_op_str(BinaryOp op);

/**
 * @brief Prints token diagnostics.
 * @param token Token to print.
 * @param flags Print-field bitmask.
 */
void print_token(Token* token, TokenPrintFlags flags);

/** @brief Converts a statement kind to a human-readable display string. */
const char* stmt_kind_str(StmtKind kind);

/** Prints the checked statement list and its children. */
void print_stmt(const Stmt* stmt);
#endif
