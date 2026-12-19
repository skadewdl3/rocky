/** @defgroup Lexer Lexical analysis
 * @brief Turn source text into tokens for the parser.
 * @{
 */

/**
 * @file lexer.h
 * @brief Scan Rocky source text and produce tokens.
 *
 * A lexer reads one character at a time and groups characters into tokens for
 * the parser. It does not build syntax trees or decide whether an expression
 * is valid.
 *
 * @ingroup Lexer
 */

#ifndef ROCKY_LEXER_LEXER_H
#define ROCKY_LEXER_LEXER_H

#include <rocky/lexer/token.h>

/** @brief Stateful lexer cursor over an input source buffer. */
typedef struct {
    /** @brief Start pointer of current lexeme. */
    const char* start;
    /** @brief Current scanning cursor. */
    const char* current;
    /** @brief Current 1-based line in source. */
    int line;
    /** @brief Current 1-based column in source. */
    int column;
    /** @brief 1-based line where the token now being scanned began. */
    int start_line;
    /** @brief 1-based column where the token now being scanned began. */
    int start_column;
} Lexer;

/**
 * @brief Initializes a lexer to scan null-terminated source text.
 * @param lexer State to initialize.
 * @param source Input buffer. Keep it alive while tokens refer to its text.
 *
 * The first token starts at line 1, column 1. The lexer does not copy the
 * source buffer.
 */
void lexer_init(Lexer* lexer, const char* source);

/**
 * @brief Scans and returns the next token.
 * @param lexer Lexer state to advance.
 * @return The next token, including its kind, text slice, and source location.
 *
 * Call this function again after each token. It returns @ref TOKEN_EOF after
 * the source ends. It returns @ref TOKEN_ERROR when the input contains a
 * malformed literal, and @ref TOKEN_INVALID for an unsupported character.
 */
Token lexer_next_token(Lexer* lexer);

#endif

/** @} */
