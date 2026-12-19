#include "unity.h"

#include <rocky/parser/sema/type.h>

void setUp(void) {
}

void tearDown(void) {
}

void test_int_to_float_is_allowed(void) {
    TypeExpr* int_type = primitive_type(TYPE_INT);
    TypeExpr* float_type = primitive_type(TYPE_FLOAT);

    TEST_ASSERT_TRUE(
        sema_type_assignable(float_type, int_type)
    );

}

void test_float_to_int_is_not_allowed(void) {
    TypeExpr* int_type = primitive_type(TYPE_INT);
    TypeExpr* float_type = primitive_type(TYPE_FLOAT);

    TEST_ASSERT_FALSE(
        sema_type_assignable(int_type, float_type)
    );

}

void test_same_types_are_assignable(void) {
    TypeExpr* left = primitive_type(TYPE_BOOL);
    TypeExpr* right = primitive_type(TYPE_BOOL);

    TEST_ASSERT_TRUE(
        sema_type_assignable(left, right)
    );

}

void test_different_non_numeric_types_are_not_assignable(void) {
    TypeExpr* bool_type = primitive_type(TYPE_BOOL);
    TypeExpr* string_type = primitive_type(TYPE_STRING);

    TEST_ASSERT_FALSE(
        sema_type_assignable(bool_type, string_type)
    );

}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_int_to_float_is_allowed);
    RUN_TEST(test_float_to_int_is_not_allowed);
    RUN_TEST(test_same_types_are_assignable);
    RUN_TEST(test_different_non_numeric_types_are_not_assignable);
    return UNITY_END();
}
