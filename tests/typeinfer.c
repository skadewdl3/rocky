
#include "unity.h"
#include <rocky/parser/type/typeinfer.h>
#include <rocky/parser/sema/symtable.h>
#include <rocky/parser/nodes.h>
#include <rocky/arena.h>
#include <string.h>

Arena arena;
SymbolTable symtable;
TypeInfer typeinfer;

void setUp(void) {
    arena_init(&arena, 65536);
    init_sym_table(&symtable);
    typeinfer_init(&typeinfer, &symtable, &arena);
}

void tearDown(void) {
    free_sym_table(&symtable);
    arena_free(&arena);
}

static void* alloc_zero(size_t size) {
    void* ptr = arena_alloc(&arena, size);
    memset(ptr, 0, size);
    return ptr;
}

static Token make_token(TokenKind kind, const char* text) {
    Token token = {0};
    token.type = kind;
    token.start = text;
    token.length = strlen(text);
    return token;
}

static Expr* make_int(int64_t value) {
    Expr* expr = alloc_zero(sizeof(Expr));
    expr->kind = EXPR_INT_LIT;
    expr->as.ival = value;
    return expr;
}

static Expr* make_float(double value) {
    Expr* expr = alloc_zero(sizeof(Expr));
    expr->kind = EXPR_FLOAT_LIT;
    expr->as.fval = value;
    return expr;
}

static Expr* make_bool(int value) {
    Expr* expr = alloc_zero(sizeof(Expr));
    expr->kind = EXPR_BOOL_LIT;
    expr->as.bval = value;
    return expr;
}

static Expr* make_ident(const char* name) {
    Expr* expr = alloc_zero(sizeof(Expr));
    expr->kind = EXPR_IDENT;
    expr->as.ident.name = name;
    expr->as.ident.len = (int)strlen(name);
    return expr;
}

static Expr* make_binary(BinaryOp op, Expr* lhs, Expr* rhs) {
    Expr* expr = alloc_zero(sizeof(Expr));
    expr->kind = EXPR_BINARY;
    expr->as.binary.op = op;
    expr->as.binary.lhs = lhs;
    expr->as.binary.rhs = rhs;
    return expr;
}

static Stmt* make_decl(const char* name, Expr* initializer) {
    Stmt* stmt = alloc_zero(sizeof(Stmt));
    stmt->kind = STMT_DECLARATION;
    stmt->defi.declaration_stmt.name = make_token(TOKEN_IDENTIFIER, name);
    stmt->defi.declaration_stmt.expr = initializer;
    stmt->defi.declaration_stmt.type = NULL;
    return stmt;
}

static Stmt* make_block(Stmt* body) {
    Stmt* stmt = alloc_zero(sizeof(Stmt));
    stmt->kind = STMT_BLOCK;
    stmt->defi.block_stmt.body = body;
    return stmt;
}

static void assert_decl_type(Stmt* stmt, TokenKind expected) {
    TypeExpr* type = stmt->defi.declaration_stmt.type;

    TEST_ASSERT_NOT_NULL(type);
    TEST_ASSERT_EQUAL(TYPE_PRIMITIVE, type->kind);
    TEST_ASSERT_EQUAL_INT(expected, type->defi.primitive.primitive);
}

static void append_stmt(Stmt* first, Stmt* next) {
    while (first->next != NULL) {
        first = first->next;
    }

    first->next = next;
}

void test_typeinfer_integer_declaration(void) {
    Stmt* declaration = make_decl("x", make_int(10));

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, declaration));
    assert_decl_type(declaration, TOKEN_TYPE_INT);
}

void test_typeinfer_float_declaration(void) {
    Stmt* declaration = make_decl("x", make_float(3.14));

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, declaration));
    assert_decl_type(declaration, TOKEN_TYPE_FLOAT);
}

void test_typeinfer_bool_declaration(void) {
    Stmt* declaration = make_decl("x", make_bool(1));

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, declaration));
    assert_decl_type(declaration, TOKEN_TYPE_BOOL);
}

void test_typeinfer_binary_integer_inference(void) {
    Stmt* declaration = make_decl(
        "result",
        make_binary(BINOP_ADD, make_int(10), make_int(20))
    );

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, declaration));
    assert_decl_type(declaration, TOKEN_TYPE_INT);
}

void test_typeinfer_binary_float_inference(void) {
    Stmt* declaration = make_decl(
        "result",
        make_binary(BINOP_ADD, make_float(1.5), make_float(2.5))
    );

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, declaration));
    assert_decl_type(declaration, TOKEN_TYPE_FLOAT);
}

void test_typeinfer_mixed_numeric_inference(void) {
    Stmt* declaration = make_decl(
        "result",
        make_binary(BINOP_ADD, make_int(10), make_float(2.5))
    );

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, declaration));
    assert_decl_type(declaration, TOKEN_TYPE_FLOAT);
}

void test_typeinfer_invalid_binary_types(void) {
    Stmt* declaration = make_decl(
        "result",
        make_binary(BINOP_ADD, make_int(10), make_bool(1))
    );

    TEST_ASSERT_FALSE(typeinfer_program(&typeinfer, declaration));
    TEST_ASSERT_GREATER_THAN(0, typeinfer.errors);
}

void test_typeinfer_outer_variable_access(void) {
    Stmt* outer = make_decl("x", make_int(10));
    Stmt* inner = make_decl("y", make_ident("x"));
    Stmt* block = make_block(inner);
    Stmt* after_block = make_decl("z", make_ident("x"));

    append_stmt(outer, block);
    append_stmt(outer, after_block);

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, outer));

    assert_decl_type(outer, TOKEN_TYPE_INT);
    assert_decl_type(inner, TOKEN_TYPE_INT);
    assert_decl_type(after_block, TOKEN_TYPE_INT);
}

void test_typeinfer_shadowing(void) {
    Stmt* outer = make_decl("x", make_int(10));
    Stmt* inner = make_decl("x", make_float(3.14));
    Stmt* block = make_block(inner);
    Stmt* after_block = make_decl("y", make_ident("x"));

    append_stmt(outer, block);
    append_stmt(outer, after_block);

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, outer));

    assert_decl_type(outer, TOKEN_TYPE_INT);
    assert_decl_type(inner, TOKEN_TYPE_FLOAT);
    assert_decl_type(after_block, TOKEN_TYPE_INT);
}

void test_typeinfer_nested_shadowing(void) {
    Stmt* outer = make_decl("x", make_int(10));

    Stmt* middle = make_decl("x", make_float(3.14));
    Stmt* inner = make_decl("x", make_bool(1));

    Stmt* inner_block = make_block(inner);
    append_stmt(middle, inner_block);

    Stmt* middle_after = make_decl("y", make_ident("x"));
    append_stmt(middle, middle_after);

    Stmt* middle_block = make_block(middle);
    append_stmt(outer, middle_block);

    Stmt* outer_after = make_decl("z", make_ident("x"));
    append_stmt(outer, outer_after);

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, outer));

    assert_decl_type(outer, TOKEN_TYPE_INT);
    assert_decl_type(middle, TOKEN_TYPE_FLOAT);
    assert_decl_type(inner, TOKEN_TYPE_BOOL);
    assert_decl_type(middle_after, TOKEN_TYPE_FLOAT);
    assert_decl_type(outer_after, TOKEN_TYPE_INT);
}

void test_typeinfer_sibling_scopes(void) {
    Stmt* first = make_decl("x", make_int(10));
    Stmt* second = make_decl("x", make_float(3.14));

    Stmt* first_block = make_block(first);
    Stmt* second_block = make_block(second);

    append_stmt(first_block, second_block);

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, first_block));

    assert_decl_type(first, TOKEN_TYPE_INT);
    assert_decl_type(second, TOKEN_TYPE_FLOAT);
}

void test_typeinfer_use_before_declaration(void) {
    Stmt* first = make_decl("a", make_ident("b"));
    Stmt* second = make_decl("b", make_int(10));

    append_stmt(first, second);

    TEST_ASSERT_FALSE(typeinfer_program(&typeinfer, first));
    TEST_ASSERT_GREATER_THAN(0, typeinfer.errors);
}

void test_typeinfer_self_reference(void) {
    Stmt* declaration = make_decl("x", make_ident("x"));

    TEST_ASSERT_FALSE(typeinfer_program(&typeinfer, declaration));
    TEST_ASSERT_GREATER_THAN(0, typeinfer.errors);
}

void test_typeinfer_out_of_scope_variable(void) {
    Stmt* inner = make_decl("x", make_int(10));
    Stmt* block = make_block(inner);
    Stmt* outside = make_decl("y", make_ident("x"));

    append_stmt(block, outside);

    TEST_ASSERT_FALSE(typeinfer_program(&typeinfer, block));
    TEST_ASSERT_GREATER_THAN(0, typeinfer.errors);
}

void test_typeinfer_scope_cleanup(void) {
    Stmt* first = make_decl("x", make_int(10));
    Stmt* first_block = make_block(first);

    Stmt* second = make_decl("x", make_float(3.14));
    Stmt* second_block = make_block(second);

    Stmt* outside = make_decl("y", make_int(20));

    append_stmt(first_block, second_block);
    append_stmt(first_block, outside);

    TEST_ASSERT_TRUE(typeinfer_program(&typeinfer, first_block));

    assert_decl_type(first, TOKEN_TYPE_INT);
    assert_decl_type(second, TOKEN_TYPE_FLOAT);
    assert_decl_type(outside, TOKEN_TYPE_INT);
}

int main(void) {
    UNITY_BEGIN();

    RUN_TEST(test_typeinfer_integer_declaration);
    RUN_TEST(test_typeinfer_float_declaration);
    RUN_TEST(test_typeinfer_bool_declaration);

    RUN_TEST(test_typeinfer_binary_integer_inference);
    RUN_TEST(test_typeinfer_binary_float_inference);
    RUN_TEST(test_typeinfer_mixed_numeric_inference);
    RUN_TEST(test_typeinfer_invalid_binary_types);

    RUN_TEST(test_typeinfer_outer_variable_access);
    RUN_TEST(test_typeinfer_shadowing);
    RUN_TEST(test_typeinfer_nested_shadowing);
    RUN_TEST(test_typeinfer_sibling_scopes);

    RUN_TEST(test_typeinfer_use_before_declaration);
    RUN_TEST(test_typeinfer_self_reference);
    RUN_TEST(test_typeinfer_out_of_scope_variable);
    RUN_TEST(test_typeinfer_scope_cleanup);

    return UNITY_END();
}
