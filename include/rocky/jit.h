#ifndef ROCKY_JIT_H
#define ROCKY_JIT_H

#include <llvm-c/Core.h>
#include <llvm-c/LLJIT.h>
#include <stdbool.h>

typedef struct {
    LLVMOrcLLJITRef jit;
    LLVMOrcThreadSafeContextRef orc_context;
    LLVMContextRef context;
} JITContext;

bool jit_init(JITContext* ctx);
void jit_free(JITContext* ctx);

/** Creates an empty module for the host target. The caller owns the module until submission. */
LLVMModuleRef jit_new_module(JITContext* ctx, const char* name);

/** Takes ownership of the module on success or failure. */
bool jit_bake(JITContext* ctx, LLVMModuleRef module);

/** Returns zero on failure. The caller must use the function's actual signature. */
LLVMOrcExecutorAddress jit_lookup_function(JITContext* ctx, const char* name);

#endif
