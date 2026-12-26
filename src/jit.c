/**
 * @file jit.c
 * @brief LLVM ORC JIT implementation.
 * @ingroup JIT
 */

#include <rocky/jit.h>

#include <llvm-c/Core.h>
#include <llvm-c/Target.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief Prints an ORC error to standard error and releases its message.
 * @param[in] ctx User data supplied by ORC.
 * @param[in] err Owned error. This call consumes it.
 */
static void jit_error_report(void* ctx, LLVMErrorRef err) {
    (void)ctx;
    char* message = LLVMGetErrorMessage(err);
    fprintf(stderr, "JIT Error Report: %s\n", message);
    LLVMDisposeErrorMessage(message);
}

/**
 * @brief Starts an ORC session for native code execution.
 * @ingroup JIT
 * @param[out] ctx Storage for a new JIT session.
 * @details On failure, this function prints an error and leaves @c ctx->jit
 * set to NULL. Use @ref jit_free to release the session.
 */
void jit_init(JITContext* ctx) {
    memset(ctx, 0, sizeof(JITContext));

    LLVMInitializeNativeTarget();
    LLVMInitializeNativeAsmPrinter();
    LLVMInitializeNativeAsmParser();

    LLVMErrorRef err = LLVMOrcCreateLLJIT(&ctx->jit, NULL);
    if (err) {
        jit_error_report(NULL, err);
        return;
    }

    LLVMOrcExecutionSessionRef session = LLVMOrcLLJITGetExecutionSession(ctx->jit);
    LLVMOrcExecutionSessionSetErrorReporter(session, jit_error_report, NULL);

    ctx->jit_dylib = LLVMOrcLLJITGetMainJITDylib(ctx->jit);
}

/**
 * @brief Verifies a module and transfers it to the JIT session.
 * @ingroup JIT
 * @param[in] ctx Session initialized by @ref jit_init.
 * @param[in,out] module Address of the caller's owned module. This call consumes
 *                       the module and clears @c *module on success or failure.
 *                       Borrowed IR handles expire at this point.
 * @return @c LLVMErrorSuccess or an error owned by the caller.
 * @details Consume an error with @c LLVMConsumeError, or get its message with
 * @c LLVMGetErrorMessage and release the message with @c LLVMDisposeErrorMessage.
 *
 * @par Example
 * The caller owns @c input, a @c Module* with an @c entry function of type
 * @c VoidFunc. See @ref module_ir for how to build that function.
 * @code{.c}
 * JITContext jit;
 * jit_init(&jit);
 * LLVMErrorRef error = jit_submit_module(&jit, &input);
 * if (error != LLVMErrorSuccess) {
 *     char* message = LLVMGetErrorMessage(error);
 *     fprintf(stderr, "%s\n", message);
 *     LLVMDisposeErrorMessage(message);
 * } else {
 *     VoidFunc* entry = jit_lookup_function(&jit, "entry");
 *     if (entry != NULL) {
 *         entry();
 *     }
 * }
 * jit_free(&jit);
 * @endcode
 */
LLVMErrorRef jit_submit_module(JITContext* ctx, Module** module) {
    Module* owned = *module;
    *module = NULL;
    if (owned == NULL) {
        return LLVMCreateStringError("No module to submit");
    }

    LLVMErrorRef error = ctx->jit == NULL ? LLVMCreateStringError("The JIT session is unavailable")
                                          : module_verify(owned);
    if (error != LLVMErrorSuccess) {
        module_dispose(owned);
        return error;
    }

    LLVMModuleRef ir = module_take_ir(owned);
    LLVMOrcThreadSafeContextRef context =
        LLVMOrcCreateNewThreadSafeContextFromLLVMContext(LLVMGetModuleContext(ir));
    LLVMOrcThreadSafeModuleRef submitted = LLVMOrcCreateNewThreadSafeModule(ir, context);
    LLVMOrcDisposeThreadSafeContext(context);
    return LLVMOrcLLJITAddLLVMIRModule(ctx->jit, ctx->jit_dylib, submitted);
}

/**
 * @brief Gets a callable function by its symbol name.
 * @ingroup JIT
 * @param[in] ctx Active JIT session.
 * @param[in] function_name Name of a function with no arguments or return value.
 * @return The function address, or NULL if lookup fails. The address is valid
 *         until @ref jit_free releases the session.
 */
VoidFunc* jit_lookup_function(JITContext* ctx, char* function_name) {
    LLVMOrcJITTargetAddress ret = 0;
    LLVMOrcLLJITLookup(ctx->jit, &ret, function_name);
    return (VoidFunc*)ret;
}

/**
 * @brief Releases the ORC session and the code it owns.
 * @ingroup JIT
 * @param[in,out] ctx Session initialized by @ref jit_init.
 */
void jit_free(JITContext* ctx) {
    if (ctx->jit != NULL) {
        LLVMErrorRef error = LLVMOrcDisposeLLJIT(ctx->jit);
        if (error != LLVMErrorSuccess) {
            jit_error_report(NULL, error);
        }
        ctx->jit = NULL;
        ctx->jit_dylib = NULL;
    }
}
