#include <stdlib.h>
#include <string.h>
#include <unity.h>
#include "parser.h"

static utl_MessageDef* parse_exact_length(utl_DefPool* pool, const char* source, utl_Status* status) {
    const size_t size = strlen(source);
    char* line = (char*)malloc(size);
    TEST_ASSERT_NOT_NULL(line);
    memcpy(line, source, size);

    utl_MessageDef* message_def = utl_parse_line(pool, line, (uint32_t)size, status);

    free(line);
    return message_def;
}

void setUp() {
}

void tearDown() {
}

void test_MessageWithoutFields() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#12345678 = Test;", 21, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_NOT_NULL(message_def);
    TEST_ASSERT_EQUAL_HEX16(0x12345678, message_def->id);
    TEST_ASSERT_EQUAL(0, message_def->fields_num);
    TEST_ASSERT_EQUAL_STRING("test", message_def->name.data);
    TEST_ASSERT_NULL(message_def->namespace_.data);
    TEST_ASSERT_NOT_NULL(message_def->type);
    TEST_ASSERT_EQUAL_STRING("Test", message_def->type->name.data);

    utl_DefPool_free(pool);
}

void test_MessageWithoutId_MustReturnNULL() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test12345678 = Test;", 20, &status);

    TEST_ASSERT_FALSE(status.ok);
    TEST_ASSERT_NULL(message_def);

    utl_DefPool_free(pool);
}

void test_MessageIdInvalidHex_MustReturnNULL() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#g2345678 = Test;", 21, &status);

    TEST_ASSERT_FALSE(status.ok);
    TEST_ASSERT_NULL(message_def);

    utl_DefPool_free(pool);
}

void test_MessageWithoutName_MustReturnNULL() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "#12345678 = Test;", 17, &status);

    TEST_ASSERT_FALSE(status.ok);
    TEST_ASSERT_NULL(message_def);

    utl_DefPool_free(pool);
}

void test_MessageWithoutEqualsSign_MustReturnNULL() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#12345678 Test;", 19, &status);

    TEST_ASSERT_FALSE(status.ok);
    TEST_ASSERT_NULL(message_def);

    utl_DefPool_free(pool);
}

void test_MessageWithoutType_MustReturnNULL() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#12345678 = ;", 17, &status);

    TEST_ASSERT_FALSE(status.ok);
    TEST_ASSERT_NULL(message_def);

    utl_DefPool_free(pool);
}

void test_MessageWithoutSemicolon_MustReturnNULL() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#12345678 = Test", 20, &status);

    TEST_ASSERT_FALSE(status.ok);
    TEST_ASSERT_NULL(message_def);

    utl_DefPool_free(pool);
}

void test_MessageEmpty_MustReturnNULL() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "", 0, &status);

    TEST_ASSERT_FALSE(status.ok);
    TEST_ASSERT_NULL(message_def);

    utl_DefPool_free(pool);
}

void test_MessageWithFields() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#12345678 a:int b:long c:int128 d:int256 e:double f:string g:bytes h:Bool = Test;", 85, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_NOT_NULL(message_def);
    TEST_ASSERT_EQUAL_HEX16(0x12345678, message_def->id);
    TEST_ASSERT_EQUAL(8, message_def->fields_num);
    TEST_ASSERT_EQUAL(0, message_def->fields[0].num);
    TEST_ASSERT_EQUAL(INT32, message_def->fields[0].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[0].flag_info);

    TEST_ASSERT_EQUAL(1, message_def->fields[1].num);
    TEST_ASSERT_EQUAL(INT64, message_def->fields[1].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[1].flag_info);

    TEST_ASSERT_EQUAL(2, message_def->fields[2].num);
    TEST_ASSERT_EQUAL(INT128, message_def->fields[2].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[2].flag_info);

    TEST_ASSERT_EQUAL(3, message_def->fields[3].num);
    TEST_ASSERT_EQUAL(INT256, message_def->fields[3].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[3].flag_info);

    TEST_ASSERT_EQUAL(4, message_def->fields[4].num);
    TEST_ASSERT_EQUAL(DOUBLE, message_def->fields[4].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[4].flag_info);

    TEST_ASSERT_EQUAL(5, message_def->fields[5].num);
    TEST_ASSERT_EQUAL(STRING, message_def->fields[5].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[5].flag_info);

    TEST_ASSERT_EQUAL(6, message_def->fields[6].num);
    TEST_ASSERT_EQUAL(BYTES, message_def->fields[6].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[6].flag_info);

    TEST_ASSERT_EQUAL(7, message_def->fields[7].num);
    TEST_ASSERT_EQUAL(FULL_BOOL, message_def->fields[7].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[7].flag_info);

    utl_DefPool_free(pool);
}

void test_MessageWithFlags() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#12345678 flags:# a:flags.0?int b:flags.15?long flags2:# c:flags2.3?int128 h:flags2.4?true = Test;", 102, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_NOT_NULL(message_def);
    TEST_ASSERT_EQUAL_HEX16(0x12345678, message_def->id);
    TEST_ASSERT_EQUAL(6, message_def->fields_num);

    TEST_ASSERT_EQUAL(0, message_def->fields[0].num);
    TEST_ASSERT_EQUAL(FLAGS, message_def->fields[0].type);
    TEST_ASSERT_EQUAL(1, message_def->fields[0].flag_num);
    TEST_ASSERT_EQUAL(0, message_def->fields[0].flag_info);

    TEST_ASSERT_EQUAL(1, message_def->fields[1].num);
    TEST_ASSERT_EQUAL(INT32, message_def->fields[1].type);
    TEST_ASSERT_EQUAL(1, message_def->fields[1].flag_num);
    TEST_ASSERT_EQUAL(0, message_def->fields[1].flag_info);

    TEST_ASSERT_EQUAL(2, message_def->fields[2].num);
    TEST_ASSERT_EQUAL(INT64, message_def->fields[2].type);
    TEST_ASSERT_EQUAL(1, message_def->fields[2].flag_num);
    TEST_ASSERT_EQUAL(15, message_def->fields[2].flag_info);

    TEST_ASSERT_EQUAL(3, message_def->fields[3].num);
    TEST_ASSERT_EQUAL(FLAGS, message_def->fields[3].type);
    TEST_ASSERT_EQUAL(2, message_def->fields[3].flag_num);
    TEST_ASSERT_EQUAL(0, message_def->fields[3].flag_info);

    TEST_ASSERT_EQUAL(4, message_def->fields[4].num);
    TEST_ASSERT_EQUAL(INT128, message_def->fields[4].type);
    TEST_ASSERT_EQUAL(2, message_def->fields[4].flag_num);
    TEST_ASSERT_EQUAL(3, message_def->fields[4].flag_info);

    TEST_ASSERT_EQUAL(5, message_def->fields[5].num);
    TEST_ASSERT_EQUAL(BIT_BOOL, message_def->fields[5].type);
    TEST_ASSERT_EQUAL(2, message_def->fields[5].flag_num);
    TEST_ASSERT_EQUAL(4, message_def->fields[5].flag_info);

    utl_DefPool_free(pool);
}

void test_MessageVectorField() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#12345678 vec:vector<int> = Test;", 37, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_NOT_NULL(message_def);
    TEST_ASSERT_EQUAL_HEX16(0x12345678, message_def->id);
    TEST_ASSERT_EQUAL(1, message_def->fields_num);

    TEST_ASSERT_EQUAL(0, message_def->fields[0].num);
    TEST_ASSERT_EQUAL(VECTOR, message_def->fields[0].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[0].flag_info);
    TEST_ASSERT_EQUAL(INT32, message_def->fields[0].sub.vector_def->type);
    TEST_ASSERT_NULL(message_def->fields[0].sub.vector_def->sub.type_def);

    utl_DefPool_free(pool);
}

void test_MessageVectorFieldNested3d() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(pool, "test#12345678 vec:vector<vector<vector<int>>> = Test;", 53, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_NOT_NULL(message_def);
    TEST_ASSERT_EQUAL_HEX16(0x12345678, message_def->id);
    TEST_ASSERT_EQUAL(1, message_def->fields_num);

    TEST_ASSERT_EQUAL(0, message_def->fields[0].num);
    TEST_ASSERT_EQUAL(VECTOR, message_def->fields[0].type);
    TEST_ASSERT_EQUAL(0, message_def->fields[0].flag_info);

    utl_MessageDefVector* vector_1st = message_def->fields[0].sub.vector_def;
    TEST_ASSERT_NOT_NULL(vector_1st);
    TEST_ASSERT_EQUAL(VECTOR, vector_1st->type);
    TEST_ASSERT_NOT_NULL(vector_1st->sub.vector_def);

    utl_MessageDefVector* vector_2nd = vector_1st->sub.vector_def;
    TEST_ASSERT_NOT_NULL(vector_2nd);
    TEST_ASSERT_EQUAL(VECTOR, vector_2nd->type);
    TEST_ASSERT_NOT_NULL(vector_2nd->sub.vector_def);

    utl_MessageDefVector* vector_3rd = vector_2nd->sub.vector_def;
    TEST_ASSERT_NOT_NULL(vector_3rd);
    TEST_ASSERT_EQUAL(INT32, vector_3rd->type);
    TEST_ASSERT_NULL(vector_3rd->sub.vector_def);

    utl_DefPool_free(pool);
}

void test_MessageNotNulTerminated_Valid() {
    utl_DefPool* pool = utl_DefPool_new();

    utl_Status status;
    utl_MessageDef* message_def = parse_exact_length(pool, "test#12345678 a:int b:vector<int> = Test;", &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_NOT_NULL(message_def);
    TEST_ASSERT_EQUAL_HEX16(0x12345678, message_def->id);
    TEST_ASSERT_EQUAL(2, message_def->fields_num);
    TEST_ASSERT_EQUAL(INT32, message_def->fields[0].type);
    TEST_ASSERT_EQUAL(VECTOR, message_def->fields[1].type);

    utl_DefPool_free(pool);
}

void test_MessageNotNulTerminated_Truncated_MustReturnNULL() {
    utl_DefPool* pool = utl_DefPool_new();

    const char* truncated[] = {
        "abc",
        "abc.",
        "abc.def",
        "a#1",
        "a#1 = T",
        "a#1 b:",
        "a#1 b:int",
    };

    for(size_t i = 0; i < sizeof(truncated) / sizeof(truncated[0]); i++) {
        utl_Status status;
        utl_MessageDef* message_def = parse_exact_length(pool, truncated[i], &status);

        TEST_ASSERT_FALSE(status.ok);
        TEST_ASSERT_NULL(message_def);
    }

    utl_DefPool_free(pool);
}

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_MessageWithoutFields);
    RUN_TEST(test_MessageWithoutId_MustReturnNULL);
    RUN_TEST(test_MessageIdInvalidHex_MustReturnNULL);
    RUN_TEST(test_MessageWithoutName_MustReturnNULL);
    RUN_TEST(test_MessageWithoutEqualsSign_MustReturnNULL);
    RUN_TEST(test_MessageWithoutType_MustReturnNULL);
    RUN_TEST(test_MessageWithoutSemicolon_MustReturnNULL);
    RUN_TEST(test_MessageEmpty_MustReturnNULL);
    RUN_TEST(test_MessageWithFields);
    RUN_TEST(test_MessageWithFlags);
    RUN_TEST(test_MessageVectorField);
    RUN_TEST(test_MessageVectorFieldNested3d);
    RUN_TEST(test_MessageNotNulTerminated_Valid);
    RUN_TEST(test_MessageNotNulTerminated_Truncated_MustReturnNULL);

    return UNITY_END();
}
