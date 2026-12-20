/**
 * @file
 * @brief Source input options and the source buffer for later passes.
 * @ingroup Core
 */

#ifndef ROCKY_PASS_INPUT_H
#define ROCKY_PASS_INPUT_H

#include <rocky/cli.h>
#include <rocky/pass/pass.h>

/** Result of the input pass, stored in the pass manager context. */
typedef struct {
    char* owned_source; /**< Null-terminated source owned by the input pass. */
    int failed;          /**< Non-zero when input could not be loaded. */
} InputPassResult;

/** Context key for the input pass result. */
#define ROCKY_CONTEXT_INPUT "input"
/** Context key for source text shared with later passes. */
#define ROCKY_CONTEXT_SOURCE "source"

/** @brief Registers command-line options used to select source input. */
void input_pass_register_cli_flags(RockyCliParser* parser, RockyCliOptions* options);

/** @brief Loads source text and stores it in the pass manager context. */
void input_pass(PassManager* pm);

#endif /* ROCKY_PASS_INPUT_H */
