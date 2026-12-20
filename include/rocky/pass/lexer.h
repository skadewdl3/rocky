/**
 * @file
 * @brief Token storage and command-line options for the lexer pass.
 * @ingroup Core
 */

#ifndef ROCKY_PASS_LEXER_H
#define ROCKY_PASS_LEXER_H

#include <rocky/cli.h>
#include <rocky/lexer/token.h>
#include <rocky/pass/pass.h>

/** Result of lexing the source text, stored for later passes. */
typedef struct {
    Token* tokens; /**< Token array ending with TOKEN_EOF. */
    size_t count;  /**< Number of tokens, including TOKEN_EOF. */
    int failed;    /**< Non-zero when the lexer reports an error. */
} LexerPassResult;

/** Context key for the token array produced by the lexer pass. */
#define ROCKY_CONTEXT_TOKENS "tokens"

/** @brief Registers command-line options used by the lexer pass. */
void lexer_pass_register_cli_flags(RockyCliParser* parser, RockyCliOptions* options);

/** @brief Converts the source text in the context into a token array. */
void lexer_pass(PassManager* pm);

#endif /* ROCKY_PASS_LEXER_H */
