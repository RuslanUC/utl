#include <string.h>
#include <unity.h>
#include "def_pool.h"
#include "type_def.h"

void setUp() {
}

void tearDown() {
}

static utl_TypeDef* add_type(utl_DefPool* pool, utl_Arena* arena, const char* name, size_t size) {
    utl_TypeDef* type = utl_TypeDef_new(arena);
    type->name = (utl_StringView){ .size = size, .data = (char*)name };
    utl_DefPool_addType(pool, type);
    return type;
}

void test_GetTypeWithSharedPrefixes() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_Arena arena = utl_Arena_new(4096);

    utl_TypeDef* foo = add_type(pool, &arena, "Foo", 3);
    utl_TypeDef* foobar = add_type(pool, &arena, "Foobar", 6);
    utl_TypeDef* foo2 = add_type(pool, &arena, "Foo2", 4);

    TEST_ASSERT_TRUE(utl_DefPool_hasType(pool, (utl_StringView){ .size = 3, .data = "Foo" }));
    TEST_ASSERT_TRUE(utl_DefPool_hasType(pool, (utl_StringView){ .size = 6, .data = "Foobar" }));
    TEST_ASSERT_TRUE(utl_DefPool_hasType(pool, (utl_StringView){ .size = 4, .data = "Foo2" }));

    TEST_ASSERT_EQUAL_PTR(foo, utl_DefPool_getType(pool, (utl_StringView){ .size = 3, .data = "Foo" }));
    TEST_ASSERT_EQUAL_PTR(foobar, utl_DefPool_getType(pool, (utl_StringView){ .size = 6, .data = "Foobar" }));
    TEST_ASSERT_EQUAL_PTR(foo2, utl_DefPool_getType(pool, (utl_StringView){ .size = 4, .data = "Foo2" }));

    TEST_ASSERT_FALSE(utl_DefPool_hasType(pool, (utl_StringView){ .size = 2, .data = "Fo" }));
    TEST_ASSERT_NULL(utl_DefPool_getType(pool, (utl_StringView){ .size = 2, .data = "Fo" }));

    utl_DefPool_free(pool);
    utl_Arena_free(&arena);
}

void test_LookupDoesNotRequireNulTerminator() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_Arena arena = utl_Arena_new(4096);

    utl_TypeDef* foo = add_type(pool, &arena, "Foo", 3);

    char buffer[] = "FooBarBaz";
    const utl_StringView view = { .size = 3, .data = buffer };
    TEST_ASSERT_EQUAL_PTR(foo, utl_DefPool_getType(pool, view));
    TEST_ASSERT_TRUE(utl_DefPool_hasType(pool, view));

    TEST_ASSERT_NULL(utl_DefPool_getType(pool, (utl_StringView){ .size = 6, .data = buffer }));

    utl_DefPool_free(pool);
    utl_Arena_free(&arena);
}

void test_EmbeddedNulTruncatesKey() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_Arena arena = utl_Arena_new(4096);

    const char a0b[] = { 'a', '\0', 'b' };
    const char a[] = { 'a' };

    utl_TypeDef* type_a0b = add_type(pool, &arena, a0b, sizeof(a0b));

    TEST_ASSERT_EQUAL_PTR(type_a0b, utl_DefPool_getType(pool, (utl_StringView){ .size = sizeof(a0b), .data = (char*)a0b }));
    TEST_ASSERT_EQUAL_PTR(type_a0b, utl_DefPool_getType(pool, (utl_StringView){ .size = sizeof(a), .data = (char*)a }));

    utl_DefPool_free(pool);
    utl_Arena_free(&arena);
}

void test_AddTypeSameNameRebinds() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_Arena arena = utl_Arena_new(4096);

    utl_TypeDef* first = add_type(pool, &arena, "Foo", 3);
    utl_TypeDef* second = add_type(pool, &arena, "Foo", 3);
    TEST_ASSERT_NOT_EQUAL(first, second);

    TEST_ASSERT_EQUAL_PTR(second, utl_DefPool_getType(pool, (utl_StringView){ .size = 3, .data = "Foo" }));

    utl_DefPool_free(pool);
    utl_Arena_free(&arena);
}

void test_RemoveType() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_Arena arena = utl_Arena_new(4096);

    add_type(pool, &arena, "Foo", 3);
    utl_TypeDef* foobar = add_type(pool, &arena, "Foobar", 6);

    char buffer[] = "FooXYZ";
    utl_DefPool_removeType(pool, (utl_StringView){ .size = 3, .data = buffer });

    TEST_ASSERT_FALSE(utl_DefPool_hasType(pool, (utl_StringView){ .size = 3, .data = "Foo" }));
    TEST_ASSERT_NULL(utl_DefPool_getType(pool, (utl_StringView){ .size = 3, .data = "Foo" }));

    TEST_ASSERT_TRUE(utl_DefPool_hasType(pool, (utl_StringView){ .size = 6, .data = "Foobar" }));
    TEST_ASSERT_EQUAL_PTR(foobar, utl_DefPool_getType(pool, (utl_StringView){ .size = 6, .data = "Foobar" }));

    utl_DefPool_removeType(pool, (utl_StringView){ .size = 3, .data = "Baz" });
    TEST_ASSERT_TRUE(utl_DefPool_hasType(pool, (utl_StringView){ .size = 6, .data = "Foobar" }));

    utl_DefPool_free(pool);
    utl_Arena_free(&arena);
}

void test_EmptyPool() {
    utl_DefPool* pool = utl_DefPool_new();

    TEST_ASSERT_FALSE(utl_DefPool_hasType(pool, (utl_StringView){ .size = 3, .data = "Foo" }));
    TEST_ASSERT_NULL(utl_DefPool_getType(pool, (utl_StringView){ .size = 3, .data = "Foo" }));
    utl_DefPool_removeType(pool, (utl_StringView){ .size = 3, .data = "Foo" });

    utl_DefPool_free(pool);
}

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_GetTypeWithSharedPrefixes);
    RUN_TEST(test_LookupDoesNotRequireNulTerminator);
    RUN_TEST(test_EmbeddedNulTruncatesKey);
    RUN_TEST(test_AddTypeSameNameRebinds);
    RUN_TEST(test_RemoveType);
    RUN_TEST(test_EmptyPool);

    return UNITY_END();
}