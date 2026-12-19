#include "unity.h"
#include <rocky/parser/sema/sema.h>
#include <rocky/pass/input.h>
#include <rocky/pass/lexer.h>
#include <rocky/pass/manager.h>
#include <rocky/pass/parser.h>
#include <rocky/pass/sema.h>

static PassManager* pm;
static RockyCliOptions options;

void setUp(void) {
    pm = create_pass_manager();
    rocky_cli_options_init(&options);
    hashmap_set(pm->context, ROCKY_CONTEXT_CLI_OPTIONS, &options);
    add_pass(pm, input_pass);
    add_pass(pm, lexer_pass);
    add_pass(pm, parser_pass);
    add_pass(pm, sema_pass);
}

void tearDown(void) {
    free_sema(hashmap_get(pm->context, ROCKY_CONTEXT_SEMA));
    LexerPassResult* tokens = hashmap_get(pm->context, ROCKY_CONTEXT_TOKENS);
    free(tokens->tokens);
    free_pass_manager(pm);
}

static Stmt* check(const char* source) {
    options.inline_code = source;
    run_passes(pm);
    Sema* sema = hashmap_get(pm->context, ROCKY_CONTEXT_SEMA);
    TEST_ASSERT_NOT_NULL(sema);
    TEST_ASSERT_EQUAL_INT(0, sema->errors);
    return hashmap_get(pm->context, ROCKY_CONTEXT_AST);
}

static void test_infer_from_calls_and_operators(void) {
    Stmt* decl = check("var title = \"Pong\"; var score = points(); var x = score + 0.5;"
                       "var won = x > 10; fn points(): int { return 1; }");
    TEST_ASSERT_EQUAL(TYPE_STRING, decl->defi.declaration_stmt.type->kind);
    decl = decl->next;
    TEST_ASSERT_EQUAL(TYPE_INT, decl->defi.declaration_stmt.type->kind);
    decl = decl->next;
    TEST_ASSERT_EQUAL(TYPE_FLOAT, decl->defi.declaration_stmt.type->kind);
    TEST_ASSERT_EQUAL(EXPR_CAST, decl->defi.declaration_stmt.expr->as.binary.lhs->kind);
    TEST_ASSERT_EQUAL(TYPE_BOOL, decl->next->defi.declaration_stmt.type->kind);
}

static void test_shadowing_keeps_the_outer_binding(void) {
    Stmt* fn = check("fn f(p: int*): int* { var x = p; { var x = 2; x = 3; } return x; }");
    Stmt* outer = fn->defi.func_stmt.body->defi.block_stmt.body;
    TEST_ASSERT_EQUAL(TYPE_POINTER, outer->defi.declaration_stmt.type->kind);
    TEST_ASSERT_EQUAL(TYPE_INT, outer->defi.declaration_stmt.type->defi.pointer.base->kind);
    TEST_ASSERT_EQUAL_PTR(&outer->defi.declaration_stmt.name,
                          outer->next->next->defi.return_stmt.value->as.binding);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_infer_from_calls_and_operators);
    RUN_TEST(test_shadowing_keeps_the_outer_binding);
    return UNITY_END();
}
