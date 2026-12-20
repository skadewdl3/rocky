/**
 * @file
 * @brief Parser pass options and the context key for the syntax tree.
 * @ingroup Core
 */

#ifndef ROCKY_PASS_PARSER_H
#define ROCKY_PASS_PARSER_H

#include <rocky/cli.h>
#include <rocky/pass/pass.h>

/** Context key for the syntax tree produced by the parser pass. */
#define ROCKY_CONTEXT_AST "ast"

/** @brief Registers command-line options used by the parser pass. */
void parser_pass_register_cli_flags(RockyCliParser* parser, RockyCliOptions* options);

/** @brief Parses tokens from the pass context and stores the syntax tree. */
void parser_pass(PassManager* pm);

#endif /* ROCKY_PASS_PARSER_H */
