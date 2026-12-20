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
                       "var won = x > 10; fn points(): i32 { return 1; }");
    TEST_ASSERT_EQUAL(TYPE_STRING, decl->defi.declaration_stmt.type->kind);
    decl = decl->next;
    TEST_ASSERT_EQUAL(TYPE_I32, decl->defi.declaration_stmt.type->kind);
    decl = decl->next;
    TEST_ASSERT_EQUAL(TYPE_F64, decl->defi.declaration_stmt.type->kind);
    TEST_ASSERT_EQUAL(EXPR_CAST, decl->defi.declaration_stmt.expr->as.binary.lhs->kind);
    TEST_ASSERT_EQUAL(TYPE_BOOL, decl->next->defi.declaration_stmt.type->kind);
}

static void test_shadowing_keeps_the_outer_binding(void) {
    Stmt* fn = check("fn f(p: i32*): i32* { var x = p; { var x = 2; x = 3; } return x; }");
    Stmt* outer = fn->defi.func_stmt.body->defi.block_stmt.body;
    TEST_ASSERT_EQUAL(TYPE_POINTER, outer->defi.declaration_stmt.type->kind);
    TEST_ASSERT_EQUAL(TYPE_I32, outer->defi.declaration_stmt.type->defi.pointer.base->kind);
    TEST_ASSERT_EQUAL_PTR(&outer->defi.declaration_stmt.name,
                          outer->next->next->defi.return_stmt.value->as.binding);
}

static void test_numeric_literals_use_the_selected_width(void) {
    Stmt* decl = check("var a: i8 = -128; var b: i16 = -32768; var c: i32 = 2147483647; "
                       "var d: i64 = -9223372036854775808; var e: u8 = 255; var f: u16 = 65535; "
                       "var g: u32 = 4294967295; var h: u64 = 18446744073709551615; "
                       "var j: f32 = 16777217.0; var k: f64 = 16777217.0; "
                       "fn inc(n: u8): u8 { return n + 1; }");
    const TypeKind expected[] = {TYPE_I8,  TYPE_I16, TYPE_I32, TYPE_I64, TYPE_U8,
                                 TYPE_U16, TYPE_U32, TYPE_U64, TYPE_F32, TYPE_F64};
    for (size_t i = 0; i < sizeof(expected) / sizeof(expected[0]); i++, decl = decl->next) {
        const Expr* value = decl->defi.declaration_stmt.expr;
        TEST_ASSERT_EQUAL(expected[i], value->type->kind);
        if (value->type->kind == TYPE_U64)
            TEST_ASSERT_EQUAL_UINT64(UINT64_MAX, value->as.integer.magnitude);
        if (value->type->kind == TYPE_F32)
            TEST_ASSERT_TRUE(value->as.fval == 16777216.0);
        if (value->type->kind == TYPE_F64)
            TEST_ASSERT_TRUE(value->as.fval == 16777217.0);
    }
    const Expr* sum = decl->defi.func_stmt.body->defi.block_stmt.body->defi.return_stmt.value;
    TEST_ASSERT_EQUAL(TYPE_U8, sum->type->kind);
    TEST_ASSERT_EQUAL(TYPE_U8, sum->as.binary.rhs->type->kind);
}

static void test_usize_is_an_unsigned_integer_type(void) {
    Stmt* decl = check("var index: usize = 12;");
    TEST_ASSERT_EQUAL(TYPE_USIZE, decl->defi.declaration_stmt.type->kind);
    TEST_ASSERT_EQUAL(TYPE_USIZE, decl->defi.declaration_stmt.expr->type->kind);
    TEST_ASSERT_EQUAL(sizeof(uintptr_t) * 8, integer_bits(TYPE_USIZE));
}

static void test_external_struct_preserves_nominal_type_and_field_order(void) {
    Stmt* make = check("extern fn make(): Pair; extern fn take(x: Pair); "
                       "extern struct Pair { flag: u8, count: u32 }; "
                       "fn use() { var pair: Pair = make(); take(pair); }");
    Stmt* record = make->next->next;
    const Param* field = record->defi.record_stmt.fields;
    TEST_ASSERT_EQUAL(TYPE_U8, field->type->kind);
    TEST_ASSERT_EQUAL(TYPE_U32, field->next->type->kind);
    TEST_ASSERT_NULL(field->next->next);
    Stmt* use_body = record->next->defi.func_stmt.body->defi.block_stmt.body;
    const Expr* make_call = use_body->defi.declaration_stmt.expr;
    const Expr* take_call = use_body->next->defi.expr_stmt.expr;
    TEST_ASSERT_EQUAL_PTR(record, make_call->type->defi.record.declaration);
    TEST_ASSERT_EQUAL_PTR(record, take_call->as.call.args->expr->type->defi.record.declaration);
}

static void test_compound_assignment_keeps_one_index_expression(void) {
    Stmt* fn = check("fn update(values: [i32; 2]*) { (*values)[next()] += 1; } "
                     "fn next(): usize { return 0; }");
    const Stmt* assignment = fn->defi.func_stmt.body->defi.block_stmt.body;
    const Expr* target = assignment->defi.assign_stmt.target;
    TEST_ASSERT_EQUAL(STMT_ASSIGN, assignment->kind);
    TEST_ASSERT_EQUAL(TOKEN_PLUS_EQUAL, assignment->defi.assign_stmt.op);
    TEST_ASSERT_EQUAL(EXPR_INDEX, target->kind);
    TEST_ASSERT_TRUE(target->is_place);
    TEST_ASSERT_EQUAL(EXPR_CALL, target->as.subscript.index->kind);
    TEST_ASSERT_EQUAL(EXPR_INT_LIT, assignment->defi.assign_stmt.value->kind);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_infer_from_calls_and_operators);
    RUN_TEST(test_shadowing_keeps_the_outer_binding);
    RUN_TEST(test_numeric_literals_use_the_selected_width);
    RUN_TEST(test_usize_is_an_unsigned_integer_type);
    RUN_TEST(test_external_struct_preserves_nominal_type_and_field_order);
    RUN_TEST(test_compound_assignment_keeps_one_index_expression);
    return UNITY_END();
}
