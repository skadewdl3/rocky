/** @defgroup Core Compiler core
 * @brief Run compiler passes and share state between them.
 */

/**
 * @file pass.h
 * @brief Compiler pass definition.
 * @ingroup Core
 */

#ifndef ROCKY_PASS_PASS_H
#define ROCKY_PASS_PASS_H

/** Shared pipeline state passed to every compiler pass. */
typedef struct PassManager PassManager;

/** Function called by the pass manager to run one compiler stage. */
typedef void (*Pass)(PassManager* pm);

/** Key used to retrieve parsed command-line options from pass context. */
#define ROCKY_CONTEXT_CLI_OPTIONS "cli-options"

/* TODO: Add pass dependencies if the compiler pipeline needs them. */

#endif /* ROCKY_PASS_PASS_H */
