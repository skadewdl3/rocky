/**
 * @file lexer.c
 * @brief Unit tests for lexical tokenization.
 * @ingroup Tests
 */

#include "unity.h"
#include <rocky/lexer/token.h>
#include <rocky/lexer/lexer.h>
#include <string.h>

/** @brief Unity setup hook. */
void setUp(void) {}
/** @brief Unity teardown hook. */
void tearDown(void) {}

Lexer lexer;

/**
 * @brief Parses one token and validates type and lexeme.
 * @param source Input source text.
 * @param expected_type Expected token kind.
 * @param expected_lexeme Expected lexeme bytes.
 */
static void assert_token(const char *source, TokenKind expected_type, const char *expected_lexeme) {
    lexer_init(&lexer, source);
    Token token = lexer_next_token(&lexer);
    TEST_ASSERT_EQUAL_INT_MESSAGE(expected_type, token.type, source);
    if (expected_lexeme) {
        TEST_ASSERT_EQUAL_INT_MESSAGE(strlen(expected_lexeme), token.length, "Lexeme length mismatch");
        TEST_ASSERT_EQUAL_MEMORY_MESSAGE(expected_lexeme, token.start, strlen(expected_lexeme), "Lexeme content mismatch");
    }
}

/** @brief Verifies operator and delimiter single-character tokens. */
void test_lexer_single_char_operators(void) {
    assert_token("+", TOKEN_PLUS, "+");
    assert_token("-", TOKEN_MINUS, "-");
    assert_token("*", TOKEN_STAR, "*");
    assert_token("/", TOKEN_SLASH, "/");
    assert_token("=", TOKEN_EQUAL, "=");
    assert_token("^", TOKEN_CARET, "^");
    assert_token("(", TOKEN_LPAREN, "(");
    assert_token(")", TOKEN_RPAREN, ")");
}

/** @brief Verifies operator tokenization. */
void test_lexer_multi_char_operators(void) {
    assert_token("==", TOKEN_EQEQ, "==");
    assert_token("!=", TOKEN_BANGEQ, "!=");
    assert_token("<=", TOKEN_LTEQ, "<=");
    assert_token(">=", TOKEN_GTEQ, ">=");
    assert_token("++", TOKEN_PLUS_PLUS, "++");
    assert_token("--", TOKEN_MINUS_MINUS, "--");
    assert_token("+=", TOKEN_PLUS_EQUAL, "+=");
    assert_token("-=", TOKEN_MINUS_EQUAL, "-=");
    assert_token("<<", TOKEN_LSHIFT, "<<");
    assert_token(">>", TOKEN_RSHIFT, ">>");
    assert_token("&&", TOKEN_AMPAMP, "&&");
    assert_token("||", TOKEN_PIPEPIPE, "||");
}

/** @brief Verifies integer literal tokenization. */
void test_lexer_integers(void) {
    assert_token("123", TOKEN_INT, "123");
    assert_token("0", TOKEN_INT, "0");
    assert_token("42", TOKEN_INT, "42");
}

/** @brief Verifies floating literal tokenization. */
void test_lexer_floats(void) {
    assert_token("123.", TOKEN_FLOAT, "123.");
    assert_token("123.456", TOKEN_FLOAT, "123.456");
    assert_token("0.1", TOKEN_FLOAT, "0.1");
}

/** @brief Verifies whitespace trimming. */
void test_lexer_whitespace(void) {
    assert_token("   +", TOKEN_PLUS, "+");
    assert_token("\t\n*", TOKEN_STAR, "*");
    assert_token("  \t  \n  /", TOKEN_SLASH, "/");
}

/** @brief Verifies EOF behavior for empty/blank input. */
void test_lexer_eof(void) {
    lexer_init(&lexer, "");
    Token token = lexer_next_token(&lexer);
    TEST_ASSERT_EQUAL(TOKEN_EOF, token.type);
    TEST_ASSERT_EQUAL(0, token.length);

    lexer_init(&lexer, "   ");
    token = lexer_next_token(&lexer);
    TEST_ASSERT_EQUAL(TOKEN_EOF, token.type);
}

/** @brief Verifies invalid-token fallback classification. */
void test_lexer_invalid_token(void) {
    assert_token("@", TOKEN_INVALID, "@");
    assert_token("`", TOKEN_INVALID, "`");
}

void test_lexer_keywords(void) {
    assert_token("if", TOKEN_IF, "if");
    assert_token("i32", TOKEN_TYPE_I32, "i32");
    assert_token("u64", TOKEN_TYPE_U64, "u64");
    assert_token("usize", TOKEN_TYPE_USIZE, "usize");
    assert_token("f32", TOKEN_TYPE_F32, "f32");
    assert_token("extern", TOKEN_EXTERN, "extern");
    assert_token("as", TOKEN_AS, "as");
    assert_token("else", TOKEN_ELSE, "else");
    assert_token("while", TOKEN_WHILE, "while");
    assert_token("for", TOKEN_FOR, "for");
    assert_token("fn", TOKEN_FUNCTION, "fn");
    assert_token("true", TOKEN_TRUE, "true");
    assert_token("false", TOKEN_FALSE, "false");
    assert_token("return", TOKEN_RETURN, "return");
}

void test_lexer_identifiers(void) {
    assert_token("foo", TOKEN_IDENTIFIER, "foo");
    assert_token("frue", TOKEN_IDENTIFIER, "frue");
    assert_token("itring", TOKEN_IDENTIFIER, "itring");
    assert_token("_foo", TOKEN_IDENTIFIER, "_foo");
    assert_token("foo_bar", TOKEN_IDENTIFIER, "foo_bar");
    assert_token("iffy", TOKEN_IDENTIFIER, "iffy");
    assert_token("form", TOKEN_IDENTIFIER, "form");
    assert_token("var_11", TOKEN_IDENTIFIER, "var_11");
}

void test_lexer_strings(void) {
    assert_token("\"hello\"", TOKEN_STRING, "\"hello\"");
    assert_token("\"\"", TOKEN_STRING, "\"\"");  //empty string check
    assert_token("\"quote: \\\" slash: \\\\ newline: \\n return: \\r tab: \\t nul: \\0\"", TOKEN_STRING,
                 "\"quote: \\\" slash: \\\\ newline: \\n return: \\r tab: \\t nul: \\0\"");

    lexer_init(&lexer, "\"bad\\q\"");
    TEST_ASSERT_EQUAL(TOKEN_ERROR, lexer_next_token(&lexer).type);

    lexer_init(&lexer, "\"line one\nline two\"");
    TEST_ASSERT_EQUAL(TOKEN_ERROR, lexer_next_token(&lexer).type);
}

void test_lexer_line_tracking(void) {
    lexer_init(&lexer, "1==\"a\\nb\"\n  ");
    lexer_next_token(&lexer);
    Token op = lexer_next_token(&lexer);
    Token string = lexer_next_token(&lexer);
    Token eof = lexer_next_token(&lexer);
    TEST_ASSERT_EQUAL(2, op.column);
    TEST_ASSERT_EQUAL(1, string.line);
    TEST_ASSERT_EQUAL(4, string.column);
    TEST_ASSERT_EQUAL(TOKEN_EOF, eof.type);
    TEST_ASSERT_EQUAL(0, eof.length);
    TEST_ASSERT_EQUAL(2, eof.line);
    TEST_ASSERT_EQUAL(3, eof.column);
}

void test_lexer_edge_cases(void) {
    assert_token("// comment\n+", TOKEN_PLUS, "+");  //comment skipping

    lexer_init(&lexer, "42+");                      //num followed by operator
    Token t1 = lexer_next_token(&lexer);
    Token t2 = lexer_next_token(&lexer);
    TEST_ASSERT_EQUAL(TOKEN_INT, t1.type);
    TEST_ASSERT_EQUAL(TOKEN_PLUS, t2.type);

    lexer_init(&lexer, "\"hello");                  //unterminated string
    Token t = lexer_next_token(&lexer);
    TEST_ASSERT_EQUAL(TOKEN_ERROR, t.type);
}

/** @brief Test runner entry point. */
int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_lexer_single_char_operators);
    RUN_TEST(test_lexer_integers);
    RUN_TEST(test_lexer_floats);
    RUN_TEST(test_lexer_whitespace);
    RUN_TEST(test_lexer_eof);
    RUN_TEST(test_lexer_invalid_token);
    RUN_TEST(test_lexer_keywords);
    RUN_TEST(test_lexer_multi_char_operators);
    RUN_TEST(test_lexer_identifiers);
    RUN_TEST(test_lexer_strings);
    RUN_TEST(test_lexer_line_tracking);
    RUN_TEST(test_lexer_edge_cases);
    return UNITY_END();
}
