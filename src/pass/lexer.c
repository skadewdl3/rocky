/**
 * @file
 * @brief Collect tokens and report lexical errors before parsing.
 * @ingroup Core
 */

#include <rocky/pass/lexer.h>

#include <rocky/arena.h>
#include <rocky/debug.h>
#include <rocky/lexer/lexer.h>
#include <rocky/pass/input.h>
#include <rocky/pass/manager.h>

#include <argparse/argparse.h>
#include <stdio.h>

void lexer_pass_register_cli_flags(RockyCliParser* parser, RockyCliOptions* options) {
    struct argparse_option option =
        OPT_BOOLEAN(0, "dump-tokens", &options->dump_tokens, "Print lexer tokens", NULL, 0, 0);
    rocky_cli_parser_add_option(parser, &option);
}

void lexer_pass(PassManager* pm) {
    InputPassResult* input = hashmap_get(pm->context, ROCKY_CONTEXT_INPUT);
    if (!input || input->failed) {
        return;
    }

    const RockyCliOptions* options = hashmap_get(pm->context, ROCKY_CONTEXT_CLI_OPTIONS);
    const char* source = hashmap_get(pm->context, ROCKY_CONTEXT_SOURCE);
    if (!source)
        return;
    LexerPassResult* result = arena_alloc(&pm->arena, sizeof(*result));
    *result = (LexerPassResult){0};
    hashmap_set(pm->context, ROCKY_CONTEXT_TOKENS, result);

    Lexer lexer;
    lexer_init(&lexer, source);
    size_t capacity = 0;
    for (;;) {
        if (result->count == capacity) {
            if (capacity > SIZE_MAX / sizeof(Token) / 2) {
                fprintf(stderr, "error: token buffer is too large\n");
                result->failed = 1;
                return;
            }
            capacity = capacity ? capacity * 2 : 64;
            Token* tokens = realloc(result->tokens, capacity * sizeof(*tokens));
            if (!tokens) {
                fprintf(stderr, "error: out of memory while reading tokens\n");
                result->failed = 1;
                return;
            }
            result->tokens = tokens;
        }
        Token token = lexer_next_token(&lexer);
        result->tokens[result->count++] = token;
        if (options && options->dump_tokens)
            print_token(&token, TOK_PRINT_ALL);
        if (token.type == TOKEN_INVALID || token.type == TOKEN_ERROR) {
            fprintf(stderr, "lex error at line %d col %d: %s%.*s\n", token.line, token.column,
                    token.type == TOKEN_INVALID ? "unexpected character " : "", (int)token.length,
                    token.start);
            result->failed = 1;
        }
        if (token.type == TOKEN_EOF)
            return;
    }
}
