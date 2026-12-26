/**
 * @file
 * @brief Tests for LLVM module verification and JIT submission.
 * @ingroup Tests
 */

#include "unity.h"

#include <llvm-c/Core.h>
#include <rocky/jit.h>
#include <rocky/module.h>
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

/** @brief Adds an empty entry block to a function with no return value. */
static LLVMBasicBlockRef add_entry(Module* module, const char* function_name) {
    LLVMModuleRef ir = module_ir(module);
    LLVMContextRef context = LLVMGetModuleContext(ir);
    LLVMTypeRef type = LLVMFunctionType(LLVMVoidTypeInContext(context), NULL, 0, 0);
    LLVMValueRef function = LLVMAddFunction(ir, function_name, type);
    return LLVMAppendBasicBlockInContext(context, function, "entry");
}

static void test_empty_module_verifies_and_can_be_disposed(void) {
    Module* module = module_create("<repl:3>");
    TEST_ASSERT_NOT_NULL(module);

    LLVMModuleRef ir = module_ir(module);
    size_t name_length;
    const char* name = LLVMGetModuleIdentifier(ir, &name_length);
    TEST_ASSERT_EQUAL_UINT(strlen("<repl:3>"), name_length);
    TEST_ASSERT_EQUAL_STRING_LEN("<repl:3>", name, name_length);
    TEST_ASSERT_NULL(LLVMGetFirstFunction(ir));
    TEST_ASSERT_NULL(LLVMGetFirstGlobal(ir));
    TEST_ASSERT_NULL(module_verify(module));

    module_dispose(module);
}

static void test_invalid_module_returns_a_diagnostic(void) {
    Module* module = module_create("invalid.rocky");
    TEST_ASSERT_NOT_NULL(module);
    add_entry(module, "missing_return");

    LLVMErrorRef error = module_verify(module);
    TEST_ASSERT_NOT_NULL(error);
    char* message = LLVMGetErrorMessage(error);
    TEST_ASSERT_NOT_NULL(strstr(message, "missing_return"));
    TEST_ASSERT_NOT_NULL(strstr(message, "terminator"));
    LLVMDisposeErrorMessage(message);
    module_dispose(module);
}

static void test_demo_functions_generate_valid_ir(void) {
    Module* module = module_create("demo");
    TEST_ASSERT_NOT_NULL(module);
    module_add_demo_functions(module);

    LLVMModuleRef ir = module_ir(module);
    TEST_ASSERT_NOT_NULL(LLVMGetNamedFunction(ir, "printf"));
    TEST_ASSERT_NOT_NULL(LLVMGetNamedFunction(ir, "printnum"));
    TEST_ASSERT_NULL(module_verify(module));
    module_dispose(module);
}

static void test_jit_consumes_and_runs_a_valid_module(void) {
    JITContext jit;
    jit_init(&jit);
    TEST_ASSERT_NOT_NULL(jit.jit);

    Module* module = module_create("<repl:1>");
    TEST_ASSERT_NOT_NULL(module);
    LLVMBasicBlockRef entry = add_entry(module, "rocky_test_entry");
    LLVMBuilderRef builder = LLVMCreateBuilderInContext(LLVMGetModuleContext(module_ir(module)));
    LLVMPositionBuilderAtEnd(builder, entry);
    LLVMBuildRetVoid(builder);
    LLVMDisposeBuilder(builder);

    LLVMErrorRef error = jit_submit_module(&jit, &module);
    if (error != LLVMErrorSuccess) {
        char* message = LLVMGetErrorMessage(error);
        TEST_MESSAGE(message);
        LLVMDisposeErrorMessage(message);
        TEST_FAIL_MESSAGE("JIT module submission failed");
    }
    TEST_ASSERT_NULL(module);
    VoidFunc* run = jit_lookup_function(&jit, "rocky_test_entry");
    TEST_ASSERT_TRUE(run != NULL);
    run();
    jit_free(&jit);
}

static void test_jit_consumes_an_invalid_module_and_returns_the_error(void) {
    JITContext jit;
    jit_init(&jit);
    TEST_ASSERT_NOT_NULL(jit.jit);

    Module* module = module_create("invalid.rocky");
    TEST_ASSERT_NOT_NULL(module);
    add_entry(module, "missing_return");

    LLVMErrorRef error = jit_submit_module(&jit, &module);
    TEST_ASSERT_NULL(module);
    TEST_ASSERT_NOT_NULL(error);
    char* message = LLVMGetErrorMessage(error);
    TEST_ASSERT_NOT_NULL(strstr(message, "terminator"));
    LLVMDisposeErrorMessage(message);
    jit_free(&jit);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_empty_module_verifies_and_can_be_disposed);
    RUN_TEST(test_invalid_module_returns_a_diagnostic);
    RUN_TEST(test_demo_functions_generate_valid_ir);
    RUN_TEST(test_jit_consumes_and_runs_a_valid_module);
    RUN_TEST(test_jit_consumes_an_invalid_module_and_returns_the_error);
    return UNITY_END();
}
