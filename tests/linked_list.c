#include "unity.h"
#include <rocky/adt/linked_list.h>

static LinkedList* list;

void setUp(void) {
    list = create_linked_list();
    TEST_ASSERT_NOT_NULL(list);
}

void tearDown(void) {
    free_linked_list(list);
}

static void test_insert_delete_and_pop_keep_order(void) {
    int first = 1, middle = 2, last = 3;
    linked_list_append(list, &last);
    linked_list_insert(list, &first, 0);
    linked_list_insert(list, &middle, 1);
    TEST_ASSERT_EQUAL_PTR(&first, linked_list_get(list, 0));
    TEST_ASSERT_EQUAL_PTR(&middle, linked_list_delete(list, 1));
    TEST_ASSERT_EQUAL_PTR(&last, linked_list_pop(list));
    TEST_ASSERT_EQUAL_PTR(&first, linked_list_pop(list));
    TEST_ASSERT_NULL(linked_list_pop(list));
    TEST_ASSERT_NULL(linked_list_get(list, 0));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_insert_delete_and_pop_keep_order);
    return UNITY_END();
}
