#include "unity.h"
#include <rocky/jit.h>
#include <stdint.h>

static JITContext jit;

void setUp(void) {
    TEST_ASSERT_TRUE(jit_init(&jit));
}

void tearDown(void) {
    jit_free(&jit);
}

static LLVMModuleRef constant_module(void) {
    // This fixture exercises the runtime without using the Rocky front end.
    LLVMModuleRef module = jit_new_module(&jit, "smoke");
    LLVMTypeRef i32 = LLVMInt32TypeInContext(jit.context);
    LLVMTypeRef signature = LLVMFunctionType(i32, NULL, 0, 0);
    LLVMValueRef fn = LLVMAddFunction(module, "answer", signature);
    LLVMBasicBlockRef block = LLVMAppendBasicBlockInContext(jit.context, fn, "entry");
    LLVMBuilderRef builder = LLVMCreateBuilderInContext(jit.context);
    LLVMPositionBuilderAtEnd(builder, block);
    LLVMBuildRet(builder, LLVMConstInt(i32, 42, 0));
    LLVMDisposeBuilder(builder);
    return module;
}

static void test_submit_lookup_and_call(void) {
    LLVMModuleRef module = constant_module();
    // Exercise the native assembly parser without adding any machine instructions.
    LLVMSetModuleInlineAsm2(module, ".text\n", sizeof(".text\n") - 1);
    TEST_ASSERT_TRUE(jit_bake(&jit, module));
    LLVMOrcExecutorAddress address = jit_lookup_function(&jit, "answer");
    TEST_ASSERT_TRUE(address != 0);
    int32_t (*answer)(void) = (int32_t (*)(void))(uintptr_t)address;
    TEST_ASSERT_EQUAL_INT32(42, answer());
}

static void test_duplicate_and_missing_symbols_fail(void) {
    TEST_ASSERT_TRUE(jit_bake(&jit, constant_module()));
    TEST_ASSERT_FALSE(jit_bake(&jit, constant_module()));

    LLVMModuleRef module = jit_new_module(&jit, "external");
    LLVMTypeRef i32 = LLVMInt32TypeInContext(jit.context);
    LLVMTypeRef signature = LLVMFunctionType(i32, NULL, 0, 0);
    LLVMValueRef host = LLVMAddFunction(module, "rocky_missing_host_function", signature);
    LLVMValueRef fn = LLVMAddFunction(module, "call_host", signature);
    LLVMBasicBlockRef block = LLVMAppendBasicBlockInContext(jit.context, fn, "entry");
    LLVMBuilderRef builder = LLVMCreateBuilderInContext(jit.context);
    LLVMPositionBuilderAtEnd(builder, block);
    LLVMValueRef result = LLVMBuildCall2(builder, signature, host, NULL, 0, "result");
    LLVMBuildRet(builder, result);
    LLVMDisposeBuilder(builder);
    TEST_ASSERT_TRUE(jit_bake(&jit, module));
    TEST_ASSERT_EQUAL_UINT64(0, jit_lookup_function(&jit, "call_host"));
}

static void test_reject_module_from_another_context(void) {
    LLVMContextRef other_context = LLVMContextCreate();
    LLVMModuleRef module = LLVMModuleCreateWithNameInContext("other", other_context);

    TEST_ASSERT_FALSE(jit_bake(&jit, module));
    LLVMContextDispose(other_context);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_submit_lookup_and_call);
    RUN_TEST(test_duplicate_and_missing_symbols_fail);
    RUN_TEST(test_reject_module_from_another_context);
    return UNITY_END();
}
