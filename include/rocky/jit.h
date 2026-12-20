/** @defgroup JIT Just-in-time execution
 * @brief Link caller-built LLVM modules and run their functions on the host.
 */

/**
 * @file jit.h
 * @brief Run LLVM modules with the host's native code engine.
 * @ingroup JIT
 *
 * This API accepts LLVM modules that a caller has already built. It does not
 * compile Rocky source code into LLVM IR.
 */

#ifndef ROCKY_JIT_H
#define ROCKY_JIT_H

#include <llvm-c/Core.h>
#include <llvm-c/LLJIT.h>
#include <stdbool.h>

/** Owns the ORC JIT and the LLVM context used by its modules. */
typedef struct {
    /** The ORC JIT instance that links submitted modules. */
    LLVMOrcLLJITRef jit;
    /** Shared context that keeps submitted modules' LLVM values alive. */
    LLVMOrcThreadSafeContextRef orc_context;
    /** LLVM context used to create modules for this JIT. */
    LLVMContextRef context;
} JITContext;

/**
 * @brief Initializes the native target and creates an ORC JIT.
 * @param ctx Context to initialize.
 * @return true when the JIT is ready; false when LLVM setup fails.
 *
 * The context starts empty. Call @ref jit_free after this function, including
 * after a failed initialization, to release any resources created so far.
 */
bool jit_init(JITContext* ctx);

/** @brief Releases the JIT and resets its context to an empty state. */
void jit_free(JITContext* ctx);

/**
 * @brief Creates an empty module configured for the JIT's host target.
 * @param ctx Initialized JIT context.
 * @param name Name to give the LLVM module.
 * @return New module, or NULL if allocation fails.
 *
 * The caller owns the module. Ownership transfers to @ref jit_bake when the
 * caller submits it.
 */
LLVMModuleRef jit_new_module(JITContext* ctx, const char* name);

/**
 * @brief Adds a completed LLVM module to the JIT.
 * @param ctx Initialized JIT context.
 * @param module Module built in the initialized JIT's LLVM context.
 * @return true when LLVM accepts the module; false when submission fails.
 *
 * This function takes ownership of @p module, including when submission
 * fails. Do not use or dispose of the module after this call. The JIT rejects
 * modules from other contexts. The caller still owns the context of a rejected
 * module.
 */
bool jit_bake(JITContext* ctx, LLVMModuleRef module);

/**
 * @brief Finds a compiled function by its exported symbol name.
 * @param ctx Initialized JIT context containing the function's module.
 * @param name Exact symbol name to find.
 * @return The function's address, or zero if lookup fails.
 *
 * Convert the returned address to a function pointer with the exact signature
 * used by the LLVM function. A wrong signature can cause undefined behavior.
 */
LLVMOrcExecutorAddress jit_lookup_function(JITContext* ctx, const char* name);

#endif
