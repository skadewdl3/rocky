#include <llvm-c/Target.h>
#include <rocky/jit.h>
#include <stdio.h>

static bool report_llvm_error(LLVMErrorRef error) {
    if (!error)
        return true;
    char* message = LLVMGetErrorMessage(error);
    fprintf(stderr, "JIT error: %s\n", message);
    LLVMDisposeErrorMessage(message);
    return false;
}

static void jit_error_report(void* ctx, LLVMErrorRef error) {
    (void)ctx;
    report_llvm_error(error);
}

bool jit_init(JITContext* ctx) {
    *ctx = (JITContext){0};
    if (LLVMInitializeNativeTarget() || LLVMInitializeNativeAsmPrinter() ||
        LLVMInitializeNativeAsmParser()) {
        fprintf(stderr, "JIT error: native target is unavailable\n");
        return false;
    }

    if (!report_llvm_error(LLVMOrcCreateLLJIT(&ctx->jit, NULL)))
        return false;

    ctx->context = LLVMContextCreate();
    ctx->orc_context = LLVMOrcCreateNewThreadSafeContextFromLLVMContext(ctx->context);
    LLVMOrcExecutionSessionRef session = LLVMOrcLLJITGetExecutionSession(ctx->jit);
    LLVMOrcExecutionSessionSetErrorReporter(session, jit_error_report, NULL);
    return true;
}

LLVMModuleRef jit_new_module(JITContext* ctx, const char* name) {
    LLVMModuleRef module = LLVMModuleCreateWithNameInContext(name, ctx->context);
    LLVMSetTarget(module, LLVMOrcLLJITGetTripleString(ctx->jit));
    LLVMSetDataLayout(module, LLVMOrcLLJITGetDataLayoutStr(ctx->jit));
    return module;
}

bool jit_bake(JITContext* ctx, LLVMModuleRef module) {
    if (LLVMGetModuleContext(module) != ctx->context) {
        fprintf(stderr, "JIT error: module must use this JIT's LLVM context\n");
        LLVMDisposeModule(module);
        return false;
    }

    LLVMOrcThreadSafeModuleRef ts_module =
        LLVMOrcCreateNewThreadSafeModule(module, ctx->orc_context);
    LLVMOrcJITDylibRef library = LLVMOrcLLJITGetMainJITDylib(ctx->jit);
    return report_llvm_error(LLVMOrcLLJITAddLLVMIRModule(ctx->jit, library, ts_module));
}

LLVMOrcExecutorAddress jit_lookup_function(JITContext* ctx, const char* name) {
    LLVMOrcExecutorAddress address = 0;
    if (!report_llvm_error(LLVMOrcLLJITLookup(ctx->jit, &address, name)))
        return 0;
    return address;
}

void jit_free(JITContext* ctx) {
    if (ctx->jit)
        report_llvm_error(LLVMOrcDisposeLLJIT(ctx->jit));
    if (ctx->orc_context)
        LLVMOrcDisposeThreadSafeContext(ctx->orc_context);
    *ctx = (JITContext){0};
}
