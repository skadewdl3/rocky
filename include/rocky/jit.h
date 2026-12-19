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

#include <llvm-c/Core.h>
#include <llvm-c/LLJIT.h>
#include <llvm-c/Orc.h>
#include <llvm-c/Target.h>
#include <llvm-c/TargetMachine.h>
#include <llvm-c/Types.h>

#include <rocky/parser/ast.h>
#include <stdbool.h>

/** A function with no arguments and no return value. */
typedef void VoidFunc(void);

/** One LLVM module managed by the JIT context. */
typedef struct JITModule JITModule;
/** @brief Mutable LLVM module tracked by the JIT context. */
struct JITModule {
    /** @brief Raw LLVM module handle. */
    LLVMModuleRef handle;
    /** @brief Thread-safe wrapped module handle for ORC submission. */
    LLVMOrcThreadSafeModuleRef threadsafe_handle;
};

/** State shared by module creation, submission, and symbol lookup. */
typedef struct JITContext JITContext;
/** @brief Global JIT state for one runtime session. */
struct JITContext {
    /** @brief Underlying LLVM context. */
    LLVMContextRef ctx;
    /** @brief ORC LLJIT engine handle. */
    LLVMOrcLLJITRef jit;
    /** @brief Main JIT dynamic library. */
    LLVMOrcJITDylibRef jit_dylib;
    /** @brief Thread-safe wrapper around @ref ctx. */
    LLVMOrcThreadSafeContextRef orc_threadsafe_ctx;
    /** @brief Number of created modules for unique module naming. */
    int created_module_count;
    /** @brief Most recent mutable module. */
    JITModule current_module;
    /** @brief Set when a new mutable module is required. */
    bool should_create_module;
};

/** @brief Initializes a JIT context and ORC engine. */
void jit_init(JITContext* ctx);
/** @brief Releases all JIT resources. */
void jit_free(JITContext* ctx);
/** @brief Adds temporary/demo functions to current mutable module. */
void jit_add_dummy_functions(JITContext* ctx);
/** @brief Finalizes and submits current module to the JIT. */
void jit_bake(JITContext* ctx);
/** @brief Resolves a JIT function by symbol name. */
VoidFunc* jit_lookup_function(JITContext* ctx, char* function_name);

#endif /* ROCKY_JIT_H */
