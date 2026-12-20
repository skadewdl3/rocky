/**
 * @file
 * @brief Store the syntax tree in the pass context after a successful parse.
 * @ingroup Core
 */

#include <rocky/pass/parser.h>

#include <rocky/pass/lexer.h>
#include <rocky/pass/manager.h>
#include <rocky/parser/parser.h>

#include <argparse/argparse.h>

void parser_pass_register_cli_flags(RockyCliParser* cli_parser, RockyCliOptions* options) {
    struct argparse_option option =
        OPT_BOOLEAN(0, "dump-ast", &options->dump_ast, "Print parser AST", NULL, 0, 0);
    rocky_cli_parser_add_option(cli_parser, &option);
}

void parser_pass(PassManager* pm) {
    LexerPassResult* tokens = hashmap_get(pm->context, ROCKY_CONTEXT_TOKENS);
    if (!tokens || tokens->failed) {
        return;
    }

    Parser parser;
    parser_init(&parser, tokens->tokens, &pm->arena);
    Stmt* ast = parse_program(&parser);
    if (!parser.failed)
        hashmap_set(pm->context, ROCKY_CONTEXT_AST, ast);
}
