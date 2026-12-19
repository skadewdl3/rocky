#ifndef ROCKY_LEXER_TOKEN_H
#define ROCKY_LEXER_TOKEN_H

#include <stddef.h>

/**
 * @brief Lexical categories returned by the lexer.
 *
 * The parser uses these categories to tell names, keywords, literals, and
 * punctuation apart. For example, `var` becomes @ref TOKEN_VAR, while `score`
 * becomes @ref TOKEN_IDENTIFIER.
 */
typedef enum {
    /** @name Built-in type keywords
     * The spelling of each keyword selects a distinct source-language type.
     * @{ */
    TOKEN_TYPE_I8,
    TOKEN_TYPE_I16,
    TOKEN_TYPE_I32,
    TOKEN_TYPE_I64,
    TOKEN_TYPE_U8,
    TOKEN_TYPE_U16,
    TOKEN_TYPE_U32,
    TOKEN_TYPE_U64,
    TOKEN_TYPE_USIZE,
    TOKEN_TYPE_F32,
    TOKEN_TYPE_F64,
    TOKEN_TYPE_BOOL,
    TOKEN_TYPE_STRING,

    /* Temporary names for the parser in the next stack layer. */
    TOKEN_TYPE_INT,
    TOKEN_TYPE_FLOAT,
    TOKEN_TYPE_SIZE_T,
    /** @} */

    /** @name Literal values
     * These tokens contain source text for a number, floating-point number,
     * or string. Boolean values use the @ref TOKEN_TRUE and @ref TOKEN_FALSE
     * keywords below.
     * @{ */
    TOKEN_INT,
    TOKEN_FLOAT,
    TOKEN_STRING,
    /** @} */

    /** @name Names and keywords
     * An identifier is a user-defined name. The other values are reserved
     * words with a fixed meaning in the language.
     * @{ */
    TOKEN_IDENTIFIER,
    TOKEN_VAR,
    TOKEN_AS,
    TOKEN_EXTERN,
    TOKEN_STRUCT,
    TOKEN_ELSE,
    TOKEN_IF,
    TOKEN_RETURN,
    TOKEN_WHILE,
    TOKEN_FALSE,
    TOKEN_TRUE,
    TOKEN_FOR,
    TOKEN_BREAK,
    TOKEN_CONTINUE,
    TOKEN_FUNCTION,
    /** @} */

    /** @name Operators
     * Each operator token represents one complete operator spelling, such as
     * `<<` or `&&`.
     * @{ */
    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_STAR,
    TOKEN_SLASH,
    TOKEN_PERCENT,
    TOKEN_EQUAL,
    TOKEN_CARET,
    TOKEN_PIPE,
    TOKEN_AMP,
    TOKEN_BANG,
    TOKEN_EQEQ,
    TOKEN_BANGEQ,
    TOKEN_LT,
    TOKEN_GT,
    TOKEN_LTEQ,
    TOKEN_GTEQ,
    TOKEN_AMPAMP,
    TOKEN_PIPEPIPE,
    TOKEN_LSHIFT,
    TOKEN_RSHIFT,
    TOKEN_TILDE,
    TOKEN_PLUS_PLUS,
    TOKEN_MINUS_MINUS,
    TOKEN_PLUS_EQUAL,
    TOKEN_MINUS_EQUAL,
    /** @} */

    /** @name Punctuation and grouping
     * These tokens mark list separators, field access, array syntax, and
     * grouped expressions or blocks.
     * @{ */
    TOKEN_COMMA,
    TOKEN_DOT,
    TOKEN_LBRACKET,
    TOKEN_RBRACKET,
    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    /** @} */

    /** @name Lexer control and error results
     * @ref TOKEN_EOF marks the end of input. @ref TOKEN_INVALID is an
     * unsupported source character. @ref TOKEN_ERROR carries a lexer error.
     * @{ */
    TOKEN_COLON,
    TOKEN_SEMICOLON,
    TOKEN_EOF,
    TOKEN_INVALID,
    TOKEN_ERROR
    /** @} */

} TokenKind;

/**
 * @brief One token and its location in source text.
 *
 * Most tokens point to a slice of the original source. The slice is not
 * null-terminated; use @ref length when reading it. Error tokens point to an
 * error message instead of the source text.
 */
typedef struct {
    /** Category of this token. */
    TokenKind type;

    /** First character of the token spelling, or the error message. */
    const char* start;
    /** Number of bytes in the token spelling or error message. */
    size_t length;

    /** 1-based source line where this token starts. */
    int line;
    /** 1-based source column where this token starts. */
    int column;

} Token;

#endif
