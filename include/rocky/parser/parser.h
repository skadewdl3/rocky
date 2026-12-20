/**
 * @file
 * @brief Parser state and entry points for expressions and programs.
 * @ingroup Parser
 */

#ifndef ROCKY_PARSER_PARSER_H
#define ROCKY_PARSER_PARSER_H

#include <rocky/arena.h>
#include <rocky/parser/nodes.h>
#include <setjmp.h>

/**
 * @brief Parser state for a token stream.
 *
 * The token stream must end with @c TOKEN_EOF and stay alive until parsing
 * ends. Nodes are allocated from @p arena. A parse error marks @p failed and
 * stops the current parse without exiting the process.
 */
typedef struct Parser {
    const Token* tokens; /**< Token stream ending with TOKEN_EOF. */
    size_t pos;           /**< Index of the current token. */
    Arena* arena;         /**< Storage used for syntax nodes. */
    unsigned depth;       /**< Current nested parse depth. */
    unsigned expression_nodes; /**< Number of expressions created so far. */
    bool failed;          /**< True after a parse error. */
    jmp_buf on_error;     /**< Recovery point used to stop the current parse. */
} Parser;

/** @brief Initializes parser state for tokens and node storage. */
void parser_init(Parser* p, const Token* tokens, Arena* arena);

/**
 * @brief Parses one expression from the current token position.
 * @return Parsed expression, or NULL after a parse error.
 */
Expr* parse_expression(Parser* p);

/**
 * @brief Parses a complete program from the current token position.
 * @return First statement in the program, or NULL when parsing fails.
 */
Stmt* parse_program(Parser* p);

#endif
