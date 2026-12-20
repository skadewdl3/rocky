/**
 * @file
 * @brief Scan source text and track the start position of each token.
 * @ingroup Lexer
 */

#include <rocky/lexer/lexer.h>
#include <rocky/lexer/token.h>
#include <stdbool.h>
#include <string.h>

// initialize lexer with source code
void lexer_init(Lexer* lexer, const char* source) {

    lexer->start = source;
    lexer->current = source;

    lexer->line = 1;
    lexer->column = 1;
}

/** Returns whether the lexer cursor reached the source terminator. */
static bool is_at_end(Lexer* lexer) {
    return *lexer->current == '\0';
}

/** Consumes and returns one character while updating the source position. */
static char lexer_advance(Lexer* lexer) {
    if (*lexer->current == '\n') {
        lexer->line++;
        lexer->column = 1;
    } else {
        lexer->column++;
    }
    lexer->current++;
    return lexer->current[-1];
}

/** Returns the character at the lexer cursor without consuming it. */
static char peek(Lexer* lexer) {
    return *lexer->current;
}

/** Returns the character after the cursor, or the source terminator. */
static char peek_next(Lexer* lexer) {
    if (is_at_end(lexer))
        return '\0';
    return lexer->current[1]; // ptr[N]=*(ptr + N)
}

/** Consumes spaces, line breaks, and line comments. */
static void skip_whitespace(Lexer* lexer) {

    for (;;) {

        char c = peek(lexer);

        switch (c) {
        case ' ':
        case '\r':
        case '\t':
            lexer_advance(lexer);
            break;
        case '\n':
            lexer_advance(lexer);
            break;
        case '/':
            if (peek_next(lexer) == '/') {
                while (peek(lexer) != '\n' && !is_at_end(lexer)) {
                    lexer_advance(lexer);
                }
            } else {
                return;
            }
            break;
        default:
            return;
        }
    }
}

/** Builds a token from the current source slice and start position. */
static Token make_token(Lexer* lexer, TokenKind type) {

    Token token;
    token.type = type;
    token.start = lexer->start;
    token.length = (size_t)(lexer->current - lexer->start);
    token.line = lexer->start_line;
    token.column = lexer->start_column;
    return token;
}

/** Builds an error token whose text is the supplied message. */
static Token error_token(Lexer* lexer, const char* message) {
    Token token;
    token.type = TOKEN_ERROR;
    token.start = message;
    token.length = (int)strlen(message);
    token.line = lexer->start_line;
    token.column = lexer->start_column;
    return token;
}

/** Consumes the expected character when it is next in the source. */
static bool match(Lexer* lexer, char expected) {
    if (is_at_end(lexer))
        return false;
    if (*lexer->current != expected)
        return false;
    lexer_advance(lexer);
    return true;
}

/** Scans a quoted string and checks its escape sequences. */
static Token string(Lexer* lexer) {
    while (!is_at_end(lexer) && peek(lexer) != '"' && peek(lexer) != '\n' &&
           peek(lexer) != '\r') {
        if (lexer_advance(lexer) != '\\')
            continue;

        char escape = peek(lexer);
        if (escape == '\0' || escape == '\n' || escape == '\r')
            return error_token(lexer, "Unterminated string!");
        lexer_advance(lexer);
        if (escape != '\\' && escape != '"' && escape != 'n' && escape != 'r' &&
            escape != 't' && escape != '0') {
            while (!is_at_end(lexer) && peek(lexer) != '"' && peek(lexer) != '\n' &&
                   peek(lexer) != '\r') {
                if (lexer_advance(lexer) == '\\' && !is_at_end(lexer))
                    lexer_advance(lexer);
            }
            if (peek(lexer) == '"')
                lexer_advance(lexer);
            return error_token(lexer, "invalid string escape");
        }
    }

    if (peek(lexer) != '"')
        return error_token(lexer, "Unterminated string!");
    lexer_advance(lexer);
    return make_token(lexer, TOKEN_STRING);
}

/** Returns whether a character is an ASCII decimal digit. */
static bool digit(char c) {
    return c >= '0' && c <= '9';
}

/** Returns whether a character can start an identifier. */
static bool letter(char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '_';
}

/** Scans an integer or floating-point literal. */
static Token number(Lexer* lexer) {

    while (digit(peek(lexer)))
        lexer_advance(lexer);

    bool floating = false;
    if (peek(lexer) == '.') {
        floating = true;
        lexer_advance(lexer);
        while (digit(peek(lexer)))
            lexer_advance(lexer);
    }
    if (peek(lexer) == 'e' || peek(lexer) == 'E') {
        floating = true;
        lexer_advance(lexer);
        if (peek(lexer) == '+' || peek(lexer) == '-')
            lexer_advance(lexer);
        if (!digit(peek(lexer)))
            return error_token(lexer, "expected an exponent digit");
        while (digit(peek(lexer)))
            lexer_advance(lexer);
    }
    return make_token(lexer, floating ? TOKEN_FLOAT : TOKEN_INT);
}

/** Returns the keyword kind for the scanned identifier, if any. */
static TokenKind identifier_type(Lexer* lexer) {
    static const struct {
        const char* name;
        TokenKind kind;
    } keywords[] = {
        {"i8", TOKEN_TYPE_I8},
        {"i16", TOKEN_TYPE_I16},
        {"i32", TOKEN_TYPE_I32},
        {"i64", TOKEN_TYPE_I64},
        {"u8", TOKEN_TYPE_U8},
        {"u16", TOKEN_TYPE_U16},
        {"u32", TOKEN_TYPE_U32},
        {"u64", TOKEN_TYPE_U64},
        {"usize", TOKEN_TYPE_USIZE},
        {"f32", TOKEN_TYPE_F32},
        {"f64", TOKEN_TYPE_F64},
        {"bool", TOKEN_TYPE_BOOL},
        {"break", TOKEN_BREAK},
        {"as", TOKEN_AS},
        {"continue", TOKEN_CONTINUE},
        {"else", TOKEN_ELSE},
        {"extern", TOKEN_EXTERN},
        {"false", TOKEN_FALSE},
        {"fn", TOKEN_FUNCTION},
        {"for", TOKEN_FOR},
        {"if", TOKEN_IF},
        {"return", TOKEN_RETURN},
        {"string", TOKEN_TYPE_STRING},
        {"struct", TOKEN_STRUCT},
        {"true", TOKEN_TRUE},
        {"var", TOKEN_VAR},
        {"while", TOKEN_WHILE},
    };
    size_t length = (size_t)(lexer->current - lexer->start);
    for (size_t i = 0; i < sizeof(keywords) / sizeof(keywords[0]); i++) {
        if (strlen(keywords[i].name) == length &&
            memcmp(lexer->start, keywords[i].name, length) == 0)
            return keywords[i].kind;
    }
    return TOKEN_IDENTIFIER;
}

/** Scans an identifier and maps reserved words to token kinds. */
static Token identifier(Lexer* lexer) {
    while (letter(peek(lexer)) || digit(peek(lexer)))
        lexer_advance(lexer);


    return make_token(lexer, identifier_type(lexer));
}

Token lexer_next_token(Lexer* lexer) {

    // skip whitespace
    skip_whitespace(lexer);

    lexer->start = lexer->current;
    lexer->start_line = lexer->line;
    lexer->start_column = lexer->column;
    if (is_at_end(lexer))
        return make_token(lexer, TOKEN_EOF);

    char c = *lexer->current;
    lexer_advance(lexer);

    if (letter(c)) {
        return identifier(lexer);
    }

    if (digit(c))
        return number(lexer);

    switch (c) {

    case ':':
        return make_token(lexer, TOKEN_COLON);

    case '+':
        return make_token(lexer, match(lexer, '+')   ? TOKEN_PLUS_PLUS
                                 : match(lexer, '=') ? TOKEN_PLUS_EQUAL
                                                     : TOKEN_PLUS);

    case '-':
        return make_token(lexer, match(lexer, '-')   ? TOKEN_MINUS_MINUS
                                 : match(lexer, '=') ? TOKEN_MINUS_EQUAL
                                                     : TOKEN_MINUS);

    case '*':
        return make_token(lexer, TOKEN_STAR);

    case '/':
        return make_token(lexer, TOKEN_SLASH);

    case '%':
        return make_token(lexer, TOKEN_PERCENT);

    case '^':
        return make_token(lexer, TOKEN_CARET);

    case '(':
        return make_token(lexer, TOKEN_LPAREN);

    case ')':
        return make_token(lexer, TOKEN_RPAREN);

    case '{':
        return make_token(lexer, TOKEN_LBRACE);

    case '}':
        return make_token(lexer, TOKEN_RBRACE);

    case '.':
        return make_token(lexer, TOKEN_DOT);

    case '[':
        return make_token(lexer, TOKEN_LBRACKET);

    case ']':
        return make_token(lexer, TOKEN_RBRACKET);

    case ',':
        return make_token(lexer, TOKEN_COMMA);

    case ';':
        return make_token(lexer, TOKEN_SEMICOLON);

    case '=':
        return make_token(lexer, match(lexer, '=') ? TOKEN_EQEQ : TOKEN_EQUAL);

    case '!':
        return make_token(lexer, match(lexer, '=') ? TOKEN_BANGEQ : TOKEN_BANG);

    case '<':
        return make_token(lexer, match(lexer, '=')   ? TOKEN_LTEQ
                                 : match(lexer, '<') ? TOKEN_LSHIFT
                                                     : TOKEN_LT);

    case '>':
        return make_token(lexer, match(lexer, '=')   ? TOKEN_GTEQ
                                 : match(lexer, '>') ? TOKEN_RSHIFT
                                                     : TOKEN_GT);

    case '&':
        return make_token(lexer, match(lexer, '&') ? TOKEN_AMPAMP : TOKEN_AMP);

    case '|':
        return make_token(lexer, match(lexer, '|') ? TOKEN_PIPEPIPE : TOKEN_PIPE);

    case '~':
        return make_token(lexer, TOKEN_TILDE);

    case '"':
        return string(lexer);

    default:
        return make_token(lexer, TOKEN_INVALID);
    }

}
