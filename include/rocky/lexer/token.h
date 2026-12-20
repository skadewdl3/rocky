/**
 * @file
 * @brief Token kinds, source text, and source locations.
 * @ingroup Lexer
 */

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
    TOKEN_TYPE_I8, /**< Type keyword i8. */
    TOKEN_TYPE_I16, /**< Type keyword i16. */
    TOKEN_TYPE_I32, /**< Type keyword i32. */
    TOKEN_TYPE_I64, /**< Type keyword i64. */
    TOKEN_TYPE_U8, /**< Type keyword u8. */
    TOKEN_TYPE_U16, /**< Type keyword u16. */
    TOKEN_TYPE_U32, /**< Type keyword u32. */
    TOKEN_TYPE_U64, /**< Type keyword u64. */
    TOKEN_TYPE_USIZE, /**< Type keyword usize. */
    TOKEN_TYPE_F32, /**< Type keyword f32. */
    TOKEN_TYPE_F64, /**< Type keyword f64. */
    TOKEN_TYPE_BOOL, /**< Type keyword bool. */
    TOKEN_TYPE_STRING, /**< Type keyword string. */

    /** @} */

    /** @name Literal values
     * These tokens contain source text for a number, floating-point number,
     * or string. Boolean values use the @ref TOKEN_TRUE and @ref TOKEN_FALSE
     * keywords below.
     * @{ */
    TOKEN_INT, /**< Decimal integer literal. */
    TOKEN_FLOAT, /**< Floating-point literal. */
    TOKEN_STRING, /**< Quoted string literal. */
    /** @} */

    /** @name Names and keywords
     * An identifier is a user-defined name. The other values are reserved
     * words with a fixed meaning in the language.
     * @{ */
    TOKEN_IDENTIFIER, /**< User-defined name. */
    TOKEN_VAR, /**< Keyword var. */
    TOKEN_AS, /**< Keyword as. */
    TOKEN_EXTERN, /**< Keyword extern. */
    TOKEN_STRUCT, /**< Keyword struct. */
    TOKEN_ELSE, /**< Keyword else. */
    TOKEN_IF, /**< Keyword if. */
    TOKEN_RETURN, /**< Keyword return. */
    TOKEN_WHILE, /**< Keyword while. */
    TOKEN_FALSE, /**< Keyword false. */
    TOKEN_TRUE, /**< Keyword true. */
    TOKEN_FOR, /**< Keyword for. */
    TOKEN_BREAK, /**< Keyword break. */
    TOKEN_CONTINUE, /**< Keyword continue. */
    TOKEN_FUNCTION, /**< Function keyword fn. */
    /** @} */

    /** @name Operators
     * Each operator token represents one complete operator spelling, such as
     * `<<` or `&&`.
     * @{ */
    TOKEN_PLUS, /**< Source token `+`. */
    TOKEN_MINUS, /**< Source token `-`. */
    TOKEN_STAR, /**< Source token `*`. */
    TOKEN_SLASH, /**< Source token `/`. */
    TOKEN_PERCENT, /**< Source token `%`. */
    TOKEN_EQUAL, /**< Source token `=`. */
    TOKEN_CARET, /**< Source token `^`. */
    TOKEN_PIPE, /**< Source token `|`. */
    TOKEN_AMP, /**< Source token `&`. */
    TOKEN_BANG, /**< Source token `!`. */
    TOKEN_EQEQ, /**< Source token `==`. */
    TOKEN_BANGEQ, /**< Source token `!=`. */
    TOKEN_LT, /**< Source token `<`. */
    TOKEN_GT, /**< Source token `>`. */
    TOKEN_LTEQ, /**< Source token `<=`. */
    TOKEN_GTEQ, /**< Source token `>=`. */
    TOKEN_AMPAMP, /**< Source token `&&`. */
    TOKEN_PIPEPIPE, /**< Source token `||`. */
    TOKEN_LSHIFT, /**< Source token `<<`. */
    TOKEN_RSHIFT, /**< Source token `>>`. */
    TOKEN_TILDE, /**< Source token `~`. */
    TOKEN_PLUS_PLUS, /**< Source token `++`. */
    TOKEN_MINUS_MINUS, /**< Source token `--`. */
    TOKEN_PLUS_EQUAL, /**< Source token `+=`. */
    TOKEN_MINUS_EQUAL, /**< Source token `-=`. */
    /** @} */

    /** @name Punctuation and grouping
     * These tokens mark list separators, field access, array syntax, and
     * grouped expressions or blocks.
     * @{ */
    TOKEN_COMMA, /**< Source token `,`. */
    TOKEN_DOT, /**< Source token `.`. */
    TOKEN_LBRACKET, /**< Source token `[`. */
    TOKEN_RBRACKET, /**< Source token `]`. */
    TOKEN_LPAREN, /**< Source token `(`. */
    TOKEN_RPAREN, /**< Source token `)`. */
    TOKEN_LBRACE, /**< Source token `{`. */
    TOKEN_RBRACE, /**< Source token `}`. */
    /** @} */

    /** @name Lexer control and error results
     * @ref TOKEN_EOF marks the end of input. @ref TOKEN_INVALID is an
     * unsupported source character. @ref TOKEN_ERROR carries a lexer error.
     * @{ */
    TOKEN_COLON, /**< Source token `:`. */
    TOKEN_SEMICOLON, /**< Source token `;`. */
    TOKEN_EOF, /**< End of source input. */
    TOKEN_INVALID, /**< Unsupported source character. */
    TOKEN_ERROR /**< Lexer error with a message instead of source text. */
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
