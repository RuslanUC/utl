#include <stdlib.h>
#include <string.h>
#include <unity.h>

#include "constants.h"
#include "string_pool.h"

void setUp() {
}

void tearDown() {
}

void test_alloc_and_free() {
    utl_StringView string = utl_StringPool_alloc(10);

    TEST_ASSERT_EQUAL(10, string.size);
    memcpy(string.data, "0123456789", 10);

    utl_StringPool_free(string);
}

void test_realloc_same_size_type() {
    utl_StringView string = utl_StringPool_alloc(10);

    TEST_ASSERT_EQUAL(10, string.size);
    memcpy(string.data, "0123456789", 10);

#if UTL_USE_STRING_POOL
    char* old_ptr = string.data;
#endif

    string = utl_StringPool_realloc(string, 100);
    TEST_ASSERT_EQUAL(100, string.size);
#if UTL_USE_STRING_POOL
    TEST_ASSERT_EQUAL(old_ptr, string.data);
#endif
    TEST_ASSERT_EQUAL_STRING("0123456789", string.data);

    utl_StringPool_free(string);
}

void test_realloc_same_size_type_medium() {
    utl_StringView string = utl_StringPool_alloc(1000);

    TEST_ASSERT_EQUAL(1000, string.size);
    memcpy(string.data, "0123456789", 10);

    char* old_ptr = string.data;

    string = utl_StringPool_realloc(string, 60000);
    TEST_ASSERT_EQUAL(60000, string.size);
    TEST_ASSERT_EQUAL(old_ptr, string.data);
    TEST_ASSERT_EQUAL_STRING("0123456789", string.data);

    utl_StringPool_free(string);
}

void test_realloc_same_size_type_big() {
    utl_StringView string = utl_StringPool_alloc(100000);

    TEST_ASSERT_EQUAL(100000, string.size);
    memcpy(string.data, "0123456789", 10);

#if UTL_USE_STRING_POOL
    char* old_ptr = string.data;
#endif

    string = utl_StringPool_realloc(string, UTL_MAX_STRING_LENGTH - 1);
    TEST_ASSERT_EQUAL(UTL_MAX_STRING_LENGTH - 1, string.size);
#if UTL_USE_STRING_POOL
    TEST_ASSERT_EQUAL(old_ptr, string.data);
#endif
    TEST_ASSERT_EQUAL_STRING("0123456789", string.data);

    utl_StringPool_free(string);
}

void test_realloc_bigger_size_type() {
    utl_StringView string = utl_StringPool_alloc(10);

    TEST_ASSERT_EQUAL(10, string.size);
    memcpy(string.data, "0123456789", 10);

    char* old_ptr = string.data;

    // Small -> Medium
    string = utl_StringPool_realloc(string, 1000);
    TEST_ASSERT_EQUAL(1000, string.size);
    TEST_ASSERT_NOT_EQUAL(old_ptr, string.data);
    TEST_ASSERT_EQUAL_STRING("0123456789", string.data);

    // Medium -> Big
    string = utl_StringPool_realloc(string, UTL_MAX_STRING_LENGTH - 123);
    TEST_ASSERT_EQUAL(UTL_MAX_STRING_LENGTH - 123, string.size);
    TEST_ASSERT_NOT_EQUAL(old_ptr, string.data);
    TEST_ASSERT_EQUAL_STRING("0123456789", string.data);

    utl_StringPool_free(string);
}

void test_alloc_bigger_than_max() {
    utl_StringView string = utl_StringPool_alloc(20 * UTL_MAX_STRING_LENGTH);

    TEST_ASSERT_EQUAL(0, string.size);
    TEST_ASSERT_EQUAL(NULL, string.data);
}

void test_alloc_max_length_boundary() {
    utl_StringView string = utl_StringPool_alloc(UTL_MAX_STRING_LENGTH);

    TEST_ASSERT_EQUAL(UTL_MAX_STRING_LENGTH, string.size);
    TEST_ASSERT_NOT_NULL(string.data);
    memcpy(string.data, "0123456789", 10);

    utl_StringPool_free(string);

    string = utl_StringPool_alloc(UTL_MAX_STRING_LENGTH + 1);
    TEST_ASSERT_EQUAL(0, string.size);
    TEST_ASSERT_EQUAL(NULL, string.data);
}


int main() {
    UNITY_BEGIN();

    RUN_TEST(test_alloc_and_free);
    RUN_TEST(test_realloc_same_size_type);
    RUN_TEST(test_realloc_same_size_type_medium);
    RUN_TEST(test_realloc_same_size_type_big);
    RUN_TEST(test_realloc_bigger_size_type);
    RUN_TEST(test_alloc_bigger_than_max);
    RUN_TEST(test_alloc_max_length_boundary);

    return UNITY_END();
}
