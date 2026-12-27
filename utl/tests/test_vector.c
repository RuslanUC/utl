#include <string.h>

#include <unity.h>

#include "vector.h"
#include "message_def.h"
#include "enums.h"
#include "constants.h"

void setUp() {
}

void tearDown() {
}

static utl_StringView string_view(const char* value) {
    return (utl_StringView){.size = strlen(value), .data = (char*)value};
}

static void init_int32_def(utl_MessageDefVector* def) {
    memset(def, 0, sizeof(*def));
    def->type = INT32;
    def->element_size = sizeof(int32_t);
}

static void init_string_def(utl_MessageDefVector* def) {
    memset(def, 0, sizeof(*def));
    def->type = STRING;
    def->element_size = sizeof(utl_StringView);
}

static void init_vector_def(utl_MessageDefVector* def) {
    memset(def, 0, sizeof(*def));
    def->type = VECTOR;
    def->element_size = sizeof(utl_Vector*);
}

void test_remove_negative_index_is_noop() {
    utl_MessageDefVector def;
    init_int32_def(&def);
    utl_Vector* vector = utl_Vector_new(&def, 4);
    utl_Vector_appendInt32(vector, 10);
    utl_Vector_appendInt32(vector, 20);
    utl_Vector_appendInt32(vector, 30);

    utl_Vector_remove(vector, -1);

    TEST_ASSERT_EQUAL_INT32(3, utl_Vector_size(vector));
    TEST_ASSERT_EQUAL_INT32(10, utl_Vector_getInt32(vector, 0));
    TEST_ASSERT_EQUAL_INT32(20, utl_Vector_getInt32(vector, 1));
    TEST_ASSERT_EQUAL_INT32(30, utl_Vector_getInt32(vector, 2));

    utl_Vector_free(vector);
}

void test_remove_out_of_range_index_is_noop() {
    utl_MessageDefVector def;
    init_int32_def(&def);
    utl_Vector* vector = utl_Vector_new(&def, 4);
    utl_Vector_appendInt32(vector, 10);
    utl_Vector_appendInt32(vector, 20);

    utl_Vector_remove(vector, 2);

    TEST_ASSERT_EQUAL_INT32(2, utl_Vector_size(vector));
    TEST_ASSERT_EQUAL_INT32(10, utl_Vector_getInt32(vector, 0));
    TEST_ASSERT_EQUAL_INT32(20, utl_Vector_getInt32(vector, 1));

    utl_Vector_free(vector);
}

void test_remove_shifts_elements_and_clears_tail() {
    utl_MessageDefVector def;
    init_int32_def(&def);
    utl_Vector* vector = utl_Vector_new(&def, 8);
    for(int32_t i = 0; i < 5; ++i)
        utl_Vector_appendInt32(vector, 10 + i);

    utl_Vector_remove(vector, 1);

    TEST_ASSERT_EQUAL_INT32(4, utl_Vector_size(vector));
    TEST_ASSERT_EQUAL_INT32(10, utl_Vector_getInt32(vector, 0));
    TEST_ASSERT_EQUAL_INT32(12, utl_Vector_getInt32(vector, 1));
    TEST_ASSERT_EQUAL_INT32(13, utl_Vector_getInt32(vector, 2));
    TEST_ASSERT_EQUAL_INT32(14, utl_Vector_getInt32(vector, 3));
    TEST_ASSERT_EQUAL_INT32(0, ((int32_t*)vector->data)[4]);

    utl_Vector_free(vector);
}

void test_remove_last_element_clears_tail() {
    utl_MessageDefVector def;
    init_int32_def(&def);
    utl_Vector* vector = utl_Vector_new(&def, 4);
    utl_Vector_appendInt32(vector, 10);
    utl_Vector_appendInt32(vector, 11);
    utl_Vector_appendInt32(vector, 12);

    utl_Vector_remove(vector, 2);

    TEST_ASSERT_EQUAL_INT32(2, utl_Vector_size(vector));
    TEST_ASSERT_EQUAL_INT32(10, utl_Vector_getInt32(vector, 0));
    TEST_ASSERT_EQUAL_INT32(11, utl_Vector_getInt32(vector, 1));
    TEST_ASSERT_EQUAL_INT32(0, ((int32_t*)vector->data)[2]);

    utl_Vector_free(vector);
}

void test_remove_string_releases_element_and_clears_tail() {
    utl_MessageDefVector def;
    init_string_def(&def);
    utl_Vector* vector = utl_Vector_new(&def, 8);
    utl_Vector_appendString(vector, string_view("a"));
    utl_Vector_appendString(vector, string_view("b"));
    utl_Vector_appendString(vector, string_view("c"));
    utl_Vector_appendString(vector, string_view("d"));

    char* removed_data = utl_Vector_getString(vector, 1).data;

    utl_Vector_remove(vector, 1);

    TEST_ASSERT_EQUAL_INT32(3, utl_Vector_size(vector));
    TEST_ASSERT_EQUAL_STRING("a", utl_Vector_getString(vector, 0).data);
    TEST_ASSERT_EQUAL_STRING("c", utl_Vector_getString(vector, 1).data);
    TEST_ASSERT_EQUAL_STRING("d", utl_Vector_getString(vector, 2).data);

    utl_StringView* slots = (utl_StringView*)vector->data;
    TEST_ASSERT_NULL(slots[3].data);
    TEST_ASSERT_EQUAL(0, slots[3].size);

#if UTL_USE_STRING_POOL
    utl_Vector_appendString(vector, string_view("e"));
    TEST_ASSERT_EQUAL_PTR(removed_data, utl_Vector_getString(vector, 3).data);
#else
    (void)removed_data;
    utl_Vector_appendString(vector, string_view("e"));
#endif

    TEST_ASSERT_EQUAL_STRING("a", utl_Vector_getString(vector, 0).data);
    TEST_ASSERT_EQUAL_STRING("c", utl_Vector_getString(vector, 1).data);
    TEST_ASSERT_EQUAL_STRING("d", utl_Vector_getString(vector, 2).data);
    TEST_ASSERT_EQUAL_STRING("e", utl_Vector_getString(vector, 3).data);

    utl_Vector_free(vector);
}

void test_remove_vector_clears_tail() {
    utl_MessageDefVector inner_def;
    init_int32_def(&inner_def);
    utl_MessageDefVector def;
    init_vector_def(&def);

    utl_Vector* vector = utl_Vector_new(&def, 4);
    utl_Vector* first = utl_Vector_new(&inner_def, 2);
    utl_Vector* second = utl_Vector_new(&inner_def, 2);
    utl_Vector_appendVector(vector, first);
    utl_Vector_appendVector(vector, second);

    utl_Vector_remove(vector, 0);

    TEST_ASSERT_EQUAL_INT32(1, utl_Vector_size(vector));
    TEST_ASSERT_EQUAL_PTR(second, utl_Vector_getVector(vector, 0));
    TEST_ASSERT_NULL(((utl_Vector**)vector->data)[1]);

    utl_Vector_free(first);
    utl_Vector_free(second);
    utl_Vector_free(vector);
}

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_remove_negative_index_is_noop);
    RUN_TEST(test_remove_out_of_range_index_is_noop);
    RUN_TEST(test_remove_shifts_elements_and_clears_tail);
    RUN_TEST(test_remove_last_element_clears_tail);
    RUN_TEST(test_remove_string_releases_element_and_clears_tail);
    RUN_TEST(test_remove_vector_clears_tail);

    return UNITY_END();
}