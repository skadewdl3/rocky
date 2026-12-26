/**
 * @file
 * @brief LLVM module ownership, IR generation, and verification.
 * @ingroup Modules
 */

#include <rocky/module.h>

#include <llvm-c/Analysis.h>
#include <llvm-c/Core.h>
#include <stdlib.h>

/** @brief Owns the two LLVM handles for a compilation unit. */
struct Module {
    LLVMContextRef context; /**< Context used to create the IR. */
    LLVMModuleRef ir;       /**< LLVM module that holds the IR. */
};

/**
 * @brief Creates an empty LLVM module and its context.
 * @ingroup Modules
 * @param[in] name Module label, such as a source path or @c repl:3.
 * @return The owned module, or NULL if memory allocation fails.
 * @see module_dispose
 */
Module* module_create(const char* name) {
    Module* module = malloc(sizeof(*module));
    if (module == NULL) {
        return NULL;
    }

    module->context = LLVMContextCreate();
    module->ir = LLVMModuleCreateWithNameInContext(name, module->context);
    return module;
}

/**
 * @brief Gets the LLVM handle for IR generation or inspection.
 * @ingroup Modules
 * @param[in] module Module created by @ref module_create.
 * @return A borrowed handle valid until disposal or ownership transfer.
 *
 * @par Example
 * Add an @c entry function that returns void, then verify the module.
 * @code{.c}
 * #include <llvm-c/Core.h>
 * #include <rocky/module.h>
 *
 * static LLVMErrorRef add_entry(Module* module) {
 *     LLVMModuleRef ir = module_ir(module);
 *     LLVMContextRef context = LLVMGetModuleContext(ir);
 *     LLVMTypeRef type = LLVMFunctionType(LLVMVoidTypeInContext(context), NULL, 0, 0);
 *     LLVMValueRef function = LLVMAddFunction(ir, "entry", type);
 *     LLVMBasicBlockRef block = LLVMAppendBasicBlockInContext(context, function, "entry");
 *     LLVMBuilderRef builder = LLVMCreateBuilderInContext(context);
 *     LLVMPositionBuilderAtEnd(builder, block);
 *     LLVMBuildRetVoid(builder);
 *     LLVMDisposeBuilder(builder);
 *     return module_verify(module);
 * }
 * @endcode
 */
LLVMModuleRef module_ir(Module* module) {
    return module->ir;
}

/**
 * @brief Transfers ownership of the LLVM module and its context.
 * @ingroup Modules
 * @param[in] module Owned Rocky module. This call releases its wrapper.
 * @return The owned LLVM module.
 * @details Get the context with @c LLVMGetModuleContext. Dispose of the LLVM
 * module before the context, or transfer both handles to another owner.
 */
LLVMModuleRef module_take_ir(Module* module) {
    LLVMModuleRef ir = module->ir;
    free(module);
    return ir;
}

/**
 * @brief Adds the demo function @c printnum, which prints a 32-bit integer.
 * @ingroup Modules
 * @param[in,out] module Module to receive the demo IR.
 * @pre Use a module without existing @c printnum or @c printf symbols.
 * @details The generated function calls the C library function @c printf.
 */
void module_add_demo_functions(Module* module) {
    LLVMModuleRef ir = module->ir;
    LLVMContextRef context = module->context;
    LLVMBuilderRef builder = LLVMCreateBuilderInContext(context);

    LLVMTypeRef printf_args[] = {LLVMPointerType(LLVMInt8TypeInContext(context), 0)};
    LLVMTypeRef printf_type = LLVMFunctionType(LLVMInt32TypeInContext(context), printf_args, 1, 1);
    LLVMValueRef printf_fn = LLVMAddFunction(ir, "printf", printf_type);

    LLVMTypeRef printnum_args[] = {LLVMInt32TypeInContext(context)};
    LLVMTypeRef printnum_type =
        LLVMFunctionType(LLVMVoidTypeInContext(context), printnum_args, 1, 0);
    LLVMValueRef printnum = LLVMAddFunction(ir, "printnum", printnum_type);

    LLVMBasicBlockRef entry = LLVMAppendBasicBlockInContext(context, printnum, "entry");
    LLVMPositionBuilderAtEnd(builder, entry);
    LLVMValueRef format = LLVMBuildGlobalStringPtr(builder, "Hello %d\n", "str");
    LLVMValueRef args[] = {format, LLVMGetParam(printnum, 0)};
    LLVMBuildCall2(builder, printf_type, printf_fn, args, 2, "printf_call");
    LLVMBuildRetVoid(builder);
    LLVMDisposeBuilder(builder);
}

/**
 * @brief Checks the module with the LLVM verifier.
 * @ingroup Modules
 * @param[in] module Module created by @ref module_create.
 * @return @c LLVMErrorSuccess if the IR is valid, or an error owned by the caller.
 * @details Consume an error with @c LLVMConsumeError, or get its message with
 * @c LLVMGetErrorMessage and release the message with @c LLVMDisposeErrorMessage.
 */
LLVMErrorRef module_verify(const Module* module) {
    char* message = NULL;
    LLVMErrorRef error = LLVMErrorSuccess;
    if (LLVMVerifyModule(module->ir, LLVMReturnStatusAction, &message)) {
        error = LLVMCreateStringError(message);
    }
    LLVMDisposeMessage(message);
    return error;
}

/**
 * @brief Releases an owned module and its LLVM context.
 * @ingroup Modules
 * @param[in] module Module to release. NULL is accepted.
 */
void module_dispose(Module* module) {
    if (module == NULL) {
        return;
    }

    LLVMDisposeModule(module->ir);
    LLVMContextDispose(module->context);
    free(module);
}
