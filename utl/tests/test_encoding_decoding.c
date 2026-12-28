#include <stdlib.h>
#include <string.h>
#include <unity.h>
#include "parser.h"
#include "encoder.h"
#include "decoder.h"
#include "message_ro.h"

void setUp() {
}

void tearDown() {
}

void test_MessageWithoutFields() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "inputPeerEmpty#7f3b18ea = InputPeer;", 36, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    utl_Message* message = utl_Message_new(message_def);
    size_t written_bytes;
    char* data = utl_encode(message, &written_bytes);
    TEST_ASSERT_EQUAL(4, written_bytes);
    const char expected[4] = {0xea, 0x18, 0x3b, 0x7f};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, data, 4);

    utl_Message_free(message);
    utl_DefPool_free(pool);
    free(data);
}

void test_MessageSimpleEncode() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;", 65, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    utl_Message* message = utl_Message_new(message_def);
    utl_Message_setInt64(message, &message_def->fields[0], 123456789123);
    utl_Message_setInt64(message, &message_def->fields[1], 987654321321);

    size_t written_bytes;
    char* data = utl_encode(message, &written_bytes);
    TEST_ASSERT_EQUAL(20, written_bytes);
    const char expected[20] = {0x4c, 0xa5, 0xe8, 0xdd, 0x83, 0x1a, 0x99, 0xbe, 0x1c, 0x00, 0x00, 0x00, 0xa9, 0xf4, 0xc8, 0xf4, 0xe5, 0x00, 0x00, 0x00};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, data, 20);

    utl_Message_free(message);
    utl_DefPool_free(pool);
    free(data);
}

void test_MessageSimpleDecode() {
    utl_Status status;
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;", 65, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    uint8_t bytes[20] = {0x4c, 0xa5, 0xe8, 0xdd, 0x83, 0x1a, 0x99, 0xbe, 0x1c, 0x00, 0x00, 0x00, 0xa9, 0xf4, 0xc8, 0xf4, 0xe5, 0x00, 0x00, 0x00};
    utl_Message* message = utl_Message_new(message_def);
    utl_decode(message, pool, bytes+4, 20-4, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_EQUAL(123456789123, utl_Message_getInt64(message, &message_def->fields[0]));
    TEST_ASSERT_EQUAL(987654321321, utl_Message_getInt64(message, &message_def->fields[1]));

    utl_RoMessage* ro_message = utl_RoMessage_new(message_def, pool, bytes + 4, 20 - 4, NULL, NULL);
    TEST_ASSERT_NOT_NULL(ro_message);
    TEST_ASSERT_EQUAL(123456789123, utl_RoMessage_getInt64(ro_message, &message_def->fields[0]));
    TEST_ASSERT_EQUAL(987654321321, utl_RoMessage_getInt64(ro_message, &message_def->fields[1]));
    utl_RoMessage_free(ro_message);

    utl_Message_free(message);
    utl_DefPool_free(pool);
}

static const utl_StringView test_small_string = {
    .size = 21,
    .data = "some string 123456789"
};
static const utl_StringView test_big_string = {
    .size = 269,
    .data = "some long string 123456789 some long string 123456789 some long string 123456789 some long string 123456789 some long string 123456789 some long string 123456789 some long string 123456789 some long string 123456789 some long string 123456789 some long string 123456789"
};

void test_MessageWithStringEncode() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "inputFile#f52ff27f id:long parts:int name:string md5_checksum:string = InputFile;", 81, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    utl_Message* message = utl_Message_new(message_def);
    utl_Message_setInt64(message, &message_def->fields[0], 123456789123);
    utl_Message_setInt32(message, &message_def->fields[1], 123123);
    utl_Message_setString(message, &message_def->fields[2], test_small_string);
    utl_Message_setString(message, &message_def->fields[3], test_big_string);

    size_t written_bytes;
    char* data = utl_encode(message, &written_bytes);
    TEST_ASSERT_EQUAL(316, written_bytes);
    char expected[316] = {0x7f, 0xf2, 0x2f, 0xf5, 0x83, 0x1a, 0x99, 0xbe, 0x1c, 0x0, 0x0, 0x0, 0xf3, 0xe0, 0x1, 0x0, 0x15, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x0, 0x0, 0xfe, 0xd, 0x1, 0x0, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x0, 0x0, 0x0};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, data, 316);

    utl_Message_free(message);
    utl_DefPool_free(pool);
    free(data);
}

void test_MessageWithStringDecode() {
    utl_Status status;
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "inputFile#f52ff27f id:long parts:int name:string md5_checksum:string = InputFile;", 81, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    uint8_t bytes[316] = {0x7f, 0xf2, 0x2f, 0xf5, 0x83, 0x1a, 0x99, 0xbe, 0x1c, 0x0, 0x0, 0x0, 0xf3, 0xe0, 0x1, 0x0, 0x15, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x0, 0x0, 0xfe, 0xd, 0x1, 0x0, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x20, 0x73, 0x6f, 0x6d, 0x65, 0x20, 0x6c, 0x6f, 0x6e, 0x67, 0x20, 0x73, 0x74, 0x72, 0x69, 0x6e, 0x67, 0x20, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x0, 0x0, 0x0};
    utl_Message* message = utl_Message_new(message_def);
    utl_decode(message, pool, bytes + 4, 316 - 4, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_EQUAL_INT64(123456789123, utl_Message_getInt64(message, &message_def->fields[0]));
    TEST_ASSERT_EQUAL_INT32(123123, utl_Message_getInt32(message, &message_def->fields[1]));
    TEST_ASSERT_EQUAL(test_small_string.size, utl_Message_getString(message, &message_def->fields[2]).size);
    TEST_ASSERT_EQUAL_STRING_LEN(test_small_string.data, utl_Message_getString(message, &message_def->fields[2]).data, test_small_string.size);
    TEST_ASSERT_EQUAL(test_big_string.size, utl_Message_getString(message, &message_def->fields[3]).size);
    TEST_ASSERT_EQUAL_STRING_LEN(test_big_string.data, utl_Message_getString(message, &message_def->fields[3]).data, test_big_string.size);

    utl_RoMessage* ro_message = utl_RoMessage_new(message_def, pool, bytes + 4, 316 - 4, NULL, NULL);
    TEST_ASSERT_NOT_NULL(ro_message);
    TEST_ASSERT_EQUAL_INT64(123456789123, utl_RoMessage_getInt64(ro_message, &message_def->fields[0]));
    TEST_ASSERT_EQUAL_INT32(123123, utl_RoMessage_getInt32(ro_message, &message_def->fields[1]));
    TEST_ASSERT_EQUAL(test_small_string.size, utl_RoMessage_getString(ro_message, &message_def->fields[2]).size);
    TEST_ASSERT_EQUAL_STRING_LEN(test_small_string.data, utl_RoMessage_getString(ro_message, &message_def->fields[2]).data, test_small_string.size);
    TEST_ASSERT_EQUAL(test_big_string.size, utl_RoMessage_getString(ro_message, &message_def->fields[3]).size);
    TEST_ASSERT_EQUAL_STRING_LEN(test_big_string.data, utl_RoMessage_getString(ro_message, &message_def->fields[3]).data, test_big_string.size);
    utl_RoMessage_free(ro_message);

    utl_Message_free(message);
    utl_DefPool_free(pool);
}

void test_MessageWithFlagsEncode() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "inputGeoPoint#48222faf flags:# lat:double long:double accuracy_radius:flags.0?int = InputGeoPoint;", 98, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    utl_Message* message = utl_Message_new(message_def);
    utl_Message_setDouble(message, &message_def->fields[1], 42.24);
    utl_Message_setDouble(message, &message_def->fields[2], 24.42);

    size_t written_bytes;
    char* data = utl_encode(message, &written_bytes);
    TEST_ASSERT_EQUAL(24, written_bytes);
    char expected1[24] = {0xaf, 0x2f, 0x22, 0x48, 0x0, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected1, data, 24);
    free(data);

    utl_Message_setInt32(message, &message_def->fields[3], 456123);
    data = utl_encode(message, &written_bytes);
    TEST_ASSERT_EQUAL(28, written_bytes);
    char expected2[28] = {0xaf, 0x2f, 0x22, 0x48, 0x01, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40, 0xbb, 0xf5, 0x06, 0x00};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected2, data, 28);
    free(data);

    utl_Message_free(message);
    utl_DefPool_free(pool);
}

void test_MessageWithFlagsDecode() {
    utl_Status status;
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "inputGeoPoint#48222faf flags:# lat:double long:double accuracy_radius:flags.0?int = InputGeoPoint;", 98, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    uint8_t bytes1[24] = {0xaf, 0x2f, 0x22, 0x48, 0x0, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40};
    utl_Message* message = utl_Message_new(message_def);
    utl_decode(message, pool, bytes1+4, 24-4, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_EQUAL_DOUBLE(42.24, utl_Message_getDouble(message, &message_def->fields[1]));
    TEST_ASSERT_EQUAL_DOUBLE(24.42, utl_Message_getDouble(message, &message_def->fields[2]));
    TEST_ASSERT_FALSE(utl_Message_hasField(message, &message_def->fields[3]));

    utl_RoMessage* ro_message = utl_RoMessage_new(message_def, pool, bytes1 + 4, 24 - 4, NULL, NULL);
    TEST_ASSERT_NOT_NULL(ro_message);
    TEST_ASSERT_EQUAL_DOUBLE(42.24, utl_RoMessage_getDouble(ro_message, &message_def->fields[1]));
    TEST_ASSERT_EQUAL_DOUBLE(24.42, utl_RoMessage_getDouble(ro_message, &message_def->fields[2]));
    TEST_ASSERT_FALSE(utl_RoMessage_hasField(ro_message, &message_def->fields[3]));
    utl_RoMessage_free(ro_message);

    uint8_t bytes2[28] = {0xaf, 0x2f, 0x22, 0x48, 0x01, 0x0, 0x0, 0x0, 0x1f, 0x85, 0xeb, 0x51, 0xb8, 0x1e, 0x45, 0x40, 0xec, 0x51, 0xb8, 0x1e, 0x85, 0x6b, 0x38, 0x40, 0xbb, 0xf5, 0x06, 0x00};
    utl_decode(message, pool, bytes2+4, 28-4, &status);
    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_EQUAL_DOUBLE(42.24, utl_Message_getDouble(message, &message_def->fields[1]));
    TEST_ASSERT_EQUAL_DOUBLE(24.42, utl_Message_getDouble(message, &message_def->fields[2]));
    TEST_ASSERT_TRUE(utl_Message_hasField(message, &message_def->fields[3]));
    TEST_ASSERT_EQUAL(456123, utl_Message_getInt32(message, &message_def->fields[3]));

    ro_message = utl_RoMessage_new(message_def, pool, bytes2 + 4, 28 - 4, NULL, NULL);
    TEST_ASSERT_NOT_NULL(ro_message);
    TEST_ASSERT_EQUAL_DOUBLE(42.24, utl_RoMessage_getDouble(ro_message, &message_def->fields[1]));
    TEST_ASSERT_EQUAL_DOUBLE(24.42, utl_RoMessage_getDouble(ro_message, &message_def->fields[2]));
    TEST_ASSERT_TRUE(utl_RoMessage_hasField(ro_message, &message_def->fields[3]));
    TEST_ASSERT_EQUAL(456123, utl_RoMessage_getInt32(ro_message, &message_def->fields[3]));
    utl_RoMessage_free(ro_message);

    utl_Message_free(message);
    utl_DefPool_free(pool);
}

void test_MessageWithBitBoolEncode() {
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "userStatusRecently#7b197dc8 flags:# by_me:flags.0?true = UserStatus;", 68, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    utl_Message* message = utl_Message_new(message_def);
    utl_Message_setBool(message, &message_def->fields[1], false);

    size_t written_bytes;
    char* data = utl_encode(message, &written_bytes);
    TEST_ASSERT_EQUAL(8, written_bytes);
    char expected1[8] = {0xc8, 0x7d, 0x19, 0x7b, 0x0, 0x0, 0x0, 0x0};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected1, data, 8);
    free(data);

    utl_Message_setBool(message, &message_def->fields[1], true);
    data = utl_encode(message, &written_bytes);
    TEST_ASSERT_EQUAL(8, written_bytes);
    char expected2[8] = {0xc8, 0x7d, 0x19, 0x7b, 0x01, 0x0, 0x0, 0x0};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected2, data, 8);
    free(data);

    utl_Message_free(message);
    utl_DefPool_free(pool);
}

void test_MessageWithBitBoolDecode() {
    utl_Status status;
    utl_DefPool* pool = utl_DefPool_new();
    utl_MessageDef* message_def = utl_parse_line(pool, "userStatusRecently#7b197dc8 flags:# by_me:flags.0?true = UserStatus;", 68, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    uint8_t bytes1[8] = {0xc8, 0x7d, 0x19, 0x7b, 0x0, 0x0, 0x0, 0x0};
    utl_Message* message = utl_Message_new(message_def);
    utl_decode(message, pool, bytes1+4, 8-4, &status);

    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_FALSE(utl_Message_hasField(message, &message_def->fields[1]));
    TEST_ASSERT_FALSE(utl_Message_getBool(message, &message_def->fields[1]));

    utl_RoMessage* ro_message = utl_RoMessage_new(message_def, pool, bytes1 + 4, 24 - 4, NULL, NULL);
    TEST_ASSERT_NOT_NULL(ro_message);
    TEST_ASSERT_FALSE(utl_RoMessage_hasField(ro_message, &message_def->fields[1]));
    TEST_ASSERT_FALSE(utl_RoMessage_getBool(ro_message, &message_def->fields[1]));
    utl_RoMessage_free(ro_message);

    uint8_t bytes2[8] = {0xc8, 0x7d, 0x19, 0x7b, 0x01, 0x0, 0x0, 0x0};
    utl_decode(message, pool, bytes2+4, 8-4, &status);
    TEST_ASSERT_TRUE(status.ok);
    TEST_ASSERT_TRUE(utl_Message_hasField(message, &message_def->fields[1]));
    TEST_ASSERT_TRUE(utl_Message_getBool(message, &message_def->fields[1]));

    ro_message = utl_RoMessage_new(message_def, pool, bytes1 + 4, 24 - 4, NULL, NULL);
    TEST_ASSERT_NOT_NULL(ro_message);
    TEST_ASSERT_FALSE(utl_RoMessage_hasField(ro_message, &message_def->fields[1]));
    TEST_ASSERT_FALSE(utl_RoMessage_getBool(ro_message, &message_def->fields[1]));
    utl_RoMessage_free(ro_message);

    utl_Message_free(message);
    utl_DefPool_free(pool);
}

void test_VectorBoolAppend() {
    utl_DefPool* pool = utl_DefPool_new();
    static const char tl[] = "boolvec#00000032 v:vector<Bool> = BoolVec;";
    utl_MessageDef* message_def = utl_parse_line(pool, tl, sizeof(tl) - 1, NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    utl_Vector* vector = utl_Vector_new(message_def->fields[0].sub.vector_def, 0);
    TEST_ASSERT_NOT_NULL(vector);

    utl_Vector_appendBool(vector, false);
    utl_Vector_appendBool(vector, true);
    utl_Vector_appendBool(vector, false);

    TEST_ASSERT_EQUAL_INT32(3, utl_Vector_size(vector));
    TEST_ASSERT_FALSE(utl_Vector_getBool(vector, 0));
    TEST_ASSERT_TRUE(utl_Vector_getBool(vector, 1));
    TEST_ASSERT_FALSE(utl_Vector_getBool(vector, 2));

    utl_Vector_setBool(vector, 0, true);
    TEST_ASSERT_TRUE(utl_Vector_getBool(vector, 0));

    utl_Vector_free(vector);
    utl_DefPool_free(pool);
}

void test_RoVectorStaticAccess() {
    utl_DefPool* pool = utl_DefPool_new();
    char line[] = "testRoStaticVec#00000001 values:Vector<int> tail:long = TestRoStaticVec;";
    utl_MessageDef* message_def = utl_parse_line(pool, line, (uint32_t)strlen(line), NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    utl_Message* message = utl_Message_new(message_def);
    utl_Vector* vector = utl_Vector_new(message_def->fields[0].sub.vector_def, 0);
    utl_Vector_appendInt32(vector, 10);
    utl_Vector_appendInt32(vector, 20);
    utl_Vector_appendInt32(vector, 30);
    utl_Message_setVector(message, &message_def->fields[0], vector);
    utl_Message_setInt64(message, &message_def->fields[1], 123456789123);

    size_t written_bytes;
    char* data = utl_encode(message, &written_bytes);

    utl_RoMessage* ro_message = utl_RoMessage_new(message_def, pool, (uint8_t*)data + 4, (int32_t)written_bytes - 4, NULL, NULL);
    TEST_ASSERT_NOT_NULL(ro_message);

    utl_RoVector* ro_vector = utl_RoMessage_getVector(ro_message, &message_def->fields[0]);
    TEST_ASSERT_NOT_NULL(ro_vector);
    TEST_ASSERT_EQUAL_INT32(3, utl_RoVector_size(ro_vector));
    TEST_ASSERT_EQUAL_INT32(10, utl_RoVector_getInt32(ro_vector, 0));
    TEST_ASSERT_EQUAL_INT32(20, utl_RoVector_getInt32(ro_vector, 1));
    TEST_ASSERT_EQUAL_INT32(30, utl_RoVector_getInt32(ro_vector, 2));
    TEST_ASSERT_EQUAL_PTR(ro_vector->data, utl_RoVector_rawValue(ro_vector, 0));
    TEST_ASSERT_EQUAL_PTR(ro_vector->data + 4, utl_RoVector_rawValue(ro_vector, 1));
    TEST_ASSERT_EQUAL_PTR(ro_vector->data + 8, utl_RoVector_rawValue(ro_vector, 2));
    TEST_ASSERT_NULL(utl_RoVector_rawValue(ro_vector, 3));

    TEST_ASSERT_EQUAL_INT64(123456789123, utl_RoMessage_getInt64(ro_message, &message_def->fields[1]));

    utl_RoVector_free(ro_vector);
    utl_RoMessage_free(ro_message);
    utl_Vector_free(vector);
    utl_Message_free(message);
    utl_DefPool_free(pool);
    free(data);
}

void test_RoVectorVariableRawValue() {
    utl_DefPool* pool = utl_DefPool_new();
    char line[] = "testRoVarVec#00000002 values:Vector<string> tail:int = TestRoVarVec;";
    utl_MessageDef* message_def = utl_parse_line(pool, line, (uint32_t)strlen(line), NULL);
    TEST_ASSERT_NOT_NULL(message_def);

    utl_Message* message = utl_Message_new(message_def);
    utl_Vector* vector = utl_Vector_new(message_def->fields[0].sub.vector_def, 0);
    utl_Vector_appendString(vector, test_small_string);
    utl_Vector_appendString(vector, test_big_string);
    utl_Message_setVector(message, &message_def->fields[0], vector);
    utl_Message_setInt32(message, &message_def->fields[1], 42);

    size_t written_bytes;
    char* data = utl_encode(message, &written_bytes);

    utl_RoMessage* ro_message = utl_RoMessage_new(message_def, pool, (uint8_t*)data + 4, (int32_t)written_bytes - 4, NULL, NULL);
    TEST_ASSERT_NOT_NULL(ro_message);

    utl_RoVector* ro_vector = utl_RoMessage_getVector(ro_message, &message_def->fields[0]);
    TEST_ASSERT_NOT_NULL(ro_vector);

    void* raw0 = utl_RoVector_rawValue(ro_vector, 0);
    void* raw1 = utl_RoVector_rawValue(ro_vector, 1);
    TEST_ASSERT_NOT_NULL(raw0);
    TEST_ASSERT_NOT_NULL(raw1);
    TEST_ASSERT_EQUAL_PTR(ro_vector->data, raw0);
    TEST_ASSERT_TRUE((const uint8_t*)raw1 > (const uint8_t*)raw0);

    const utl_StringView string0 = utl_RoVector_getString(ro_vector, 0);
    const utl_StringView string1 = utl_RoVector_getString(ro_vector, 1);
    TEST_ASSERT_EQUAL(test_small_string.size, string0.size);
    TEST_ASSERT_EQUAL_STRING_LEN(test_small_string.data, string0.data, test_small_string.size);
    TEST_ASSERT_EQUAL(test_big_string.size, string1.size);
    TEST_ASSERT_EQUAL_STRING_LEN(test_big_string.data, string1.data, test_big_string.size);

    TEST_ASSERT_EQUAL_INT32(42, utl_RoMessage_getInt32(ro_message, &message_def->fields[1]));

    utl_RoVector_free(ro_vector);
    utl_RoMessage_free(ro_message);
    utl_Vector_free(vector);
    utl_Message_free(message);
    utl_DefPool_free(pool);
    free(data);
}

void test_MessageEquals() {
    utl_DefPool* pool = utl_DefPool_new();

    static const char peer_line[] = "inputPeerUser#dde8a54c user_id:long access_hash:long = InputPeer;";
    utl_MessageDef* peer_def = utl_parse_line(pool, peer_line, sizeof(peer_line) - 1, NULL);
    TEST_ASSERT_NOT_NULL(peer_def);

    static const char wrap_line[] = "testWrap#22334455 peer:InputPeer values:Vector<int> name:string = TestWrap;";
    utl_MessageDef* wrap_def = utl_parse_line(pool, wrap_line, sizeof(wrap_line) - 1, NULL);
    TEST_ASSERT_NOT_NULL(wrap_def);

    static const char geo_line[] = "inputGeoPoint#48222faf flags:# lat:double long:double accuracy_radius:flags.0?int = InputGeoPoint;";
    utl_MessageDef* geo_def = utl_parse_line(pool, geo_line, sizeof(geo_line) - 1, NULL);
    TEST_ASSERT_NOT_NULL(geo_def);

    static const char status_line[] = "userStatusRecently#7b197dc8 flags:# by_me:flags.0?true = UserStatus;";
    utl_MessageDef* status_def = utl_parse_line(pool, status_line, sizeof(status_line) - 1, NULL);
    TEST_ASSERT_NOT_NULL(status_def);

    utl_Message* a = utl_Message_new(geo_def);
    utl_Message* b = utl_Message_new(geo_def);
    TEST_ASSERT_TRUE(utl_Message_equals(a, a));
    TEST_ASSERT_TRUE(utl_Message_equals(a, b));
    TEST_ASSERT_TRUE(utl_Message_equals(NULL, NULL));
    TEST_ASSERT_FALSE(utl_Message_equals(a, NULL));
    TEST_ASSERT_FALSE(utl_Message_equals(NULL, b));

    utl_Message_setDouble(a, &geo_def->fields[1], 1.5);
    TEST_ASSERT_FALSE(utl_Message_equals(a, b));
    utl_Message_setDouble(b, &geo_def->fields[1], 1.5);
    TEST_ASSERT_TRUE(utl_Message_equals(a, b));

    utl_Message_setInt32(a, &geo_def->fields[3], 7);
    TEST_ASSERT_FALSE(utl_Message_equals(a, b));
    utl_Message_setInt32(b, &geo_def->fields[3], 7);
    TEST_ASSERT_TRUE(utl_Message_equals(a, b));
    utl_Message_setInt32(b, &geo_def->fields[3], 8);
    TEST_ASSERT_FALSE(utl_Message_equals(a, b));

    utl_Message* c = utl_Message_new(status_def);
    TEST_ASSERT_FALSE(utl_Message_equals(a, c));
    utl_Message_free(c);

    utl_Message_free(a);
    utl_Message_free(b);

    utl_Message* sa = utl_Message_new(status_def);
    utl_Message* sb = utl_Message_new(status_def);
    utl_Message_setBool(sa, &status_def->fields[1], true);
    TEST_ASSERT_FALSE(utl_Message_equals(sa, sb));
    utl_Message_setBool(sb, &status_def->fields[1], true);
    TEST_ASSERT_TRUE(utl_Message_equals(sa, sb));
    utl_Message_free(sa);
    utl_Message_free(sb);

    utl_Message* wa = utl_Message_new(wrap_def);
    utl_Message* wb = utl_Message_new(wrap_def);
    utl_Message* pa = utl_Message_new(peer_def);
    utl_Message* pb = utl_Message_new(peer_def);
    utl_Message_setInt64(pa, &peer_def->fields[0], 1);
    utl_Message_setInt64(pb, &peer_def->fields[0], 1);
    utl_Message_setMessage(wa, &wrap_def->fields[0], pa);
    utl_Message_setMessage(wb, &wrap_def->fields[0], pb);

    utl_Vector* va = utl_Vector_new(wrap_def->fields[1].sub.vector_def, 0);
    utl_Vector* vb = utl_Vector_new(wrap_def->fields[1].sub.vector_def, 0);
    utl_Vector_appendInt32(va, 1);
    utl_Vector_appendInt32(vb, 1);
    utl_Message_setVector(wa, &wrap_def->fields[1], va);
    utl_Message_setVector(wb, &wrap_def->fields[1], vb);

    TEST_ASSERT_TRUE(utl_Message_equals(wa, wb));
    utl_Vector_appendInt32(vb, 2);
    TEST_ASSERT_FALSE(utl_Message_equals(wa, wb));
    utl_Vector_appendInt32(va, 2);
    TEST_ASSERT_TRUE(utl_Message_equals(wa, wb));
    utl_Vector_appendInt32(va, 3);
    utl_Vector_appendInt32(vb, 4);
    TEST_ASSERT_FALSE(utl_Message_equals(wa, wb));
    utl_Vector_setInt32(va, 2, 4);
    TEST_ASSERT_TRUE(utl_Message_equals(wa, wb));

    utl_Message_setInt64(pb, &peer_def->fields[0], 2);
    TEST_ASSERT_FALSE(utl_Message_equals(wa, wb));
    utl_Message_setInt64(pb, &peer_def->fields[0], 1);

    utl_Message_setString(wa, &wrap_def->fields[2], test_small_string);
    TEST_ASSERT_FALSE(utl_Message_equals(wa, wb));
    utl_Message_setString(wb, &wrap_def->fields[2], test_big_string);
    TEST_ASSERT_FALSE(utl_Message_equals(wa, wb));
    utl_Message_setString(wb, &wrap_def->fields[2], test_small_string);
    TEST_ASSERT_TRUE(utl_Message_equals(wa, wb));

    utl_Message_free(wa);
    utl_Message_free(wb);
    utl_Message_free(pa);
    utl_Message_free(pb);
    utl_Vector_free(va);
    utl_Vector_free(vb);
    utl_DefPool_free(pool);
}

int main() {
    UNITY_BEGIN();

    RUN_TEST(test_MessageWithoutFields);
    RUN_TEST(test_MessageSimpleEncode);
    RUN_TEST(test_MessageSimpleDecode);
    RUN_TEST(test_MessageWithStringEncode);
    RUN_TEST(test_MessageWithStringDecode);
    RUN_TEST(test_MessageWithFlagsEncode);
    RUN_TEST(test_MessageWithFlagsDecode);
    RUN_TEST(test_MessageWithBitBoolEncode);
    RUN_TEST(test_MessageWithBitBoolDecode);
    RUN_TEST(test_VectorBoolAppend);
    RUN_TEST(test_RoVectorStaticAccess);
    RUN_TEST(test_RoVectorVariableRawValue);
    RUN_TEST(test_MessageEquals);
    // TODO: tests with vectors and nested objects

    return UNITY_END();
}
