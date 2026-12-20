/**
 * @file
 * @brief Semantic pass options and context keys for the checker and symbol table.
 * @ingroup Core
 */

#ifndef ROCKY_PASS_SEMA_H
#define ROCKY_PASS_SEMA_H

#include <rocky/cli.h>
#include <rocky/pass/pass.h>

/** Context key for semantic-analysis results. */
#define ROCKY_CONTEXT_SEMA "sema"
/** Context key for the symbol table built during semantic analysis. */
#define ROCKY_CONTEXT_SYMBOL_TABLE "symbol-table"

/** @brief Registers command-line options used by the semantic pass. */
void sema_pass_register_cli_flags(RockyCliParser* parser, RockyCliOptions* options);

/** @brief Checks the syntax tree and stores semantic results in the context. */
void sema_pass(PassManager* pm);

#endif /* ROCKY_PASS_SEMA_H */
