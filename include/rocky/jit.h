/** @defgroup JIT Just-in-time execution
 * @brief Link caller-built LLVM modules and run their functions on the host.
 */

/**
 * @file jit.h
 * @brief LLVM ORC JIT context and API.
 * @ingroup JIT
 */

#ifndef ROCKY_JIT_H
#define ROCKY_JIT_H

#include <llvm-c/LLJIT.h>
#include <rocky/module.h>

/** A function with no arguments and no return value. */
typedef void VoidFunc(void);

/** State shared by module submission and symbol lookup. */
typedef struct JITContext JITContext;
/** @brief Global JIT state for one runtime session. */
struct JITContext {
    /** @brief ORC LLJIT engine handle. */
    LLVMOrcLLJITRef jit;
    /** @brief Main JIT dynamic library. */
    LLVMOrcJITDylibRef jit_dylib;
};

void jit_init(JITContext* ctx);
void jit_free(JITContext* ctx);
LLVMErrorRef jit_submit_module(JITContext* ctx, Module** module);
VoidFunc* jit_lookup_function(JITContext* ctx, char* function_name);

#endif /* ROCKY_JIT_H */
