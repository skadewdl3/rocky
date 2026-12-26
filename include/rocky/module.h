/**
 * @defgroup Modules LLVM modules
 * @brief Create and verify the LLVM IR for a compilation unit.
 */

/**
 * @file
 * @brief LLVM module creation, verification, and cleanup.
 * @ingroup Modules
 */

#ifndef ROCKY_MODULE_H
#define ROCKY_MODULE_H

#include <llvm-c/Error.h>
#include <llvm-c/Types.h>

/** @brief Owns the LLVM module and context for one compilation unit. */
typedef struct Module Module;

Module* module_create(const char* name);
LLVMModuleRef module_ir(Module* module);
LLVMModuleRef module_take_ir(Module* module);
void module_add_demo_functions(Module* module);
LLVMErrorRef module_verify(const Module* module);
void module_dispose(Module* module);

#endif /* ROCKY_MODULE_H */
