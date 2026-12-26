#pragma once

#include "message.h"
#include "def_pool.h"
#include "status.h"

typedef struct utl_DecodeBuf {
    uint8_t* data;
    int32_t pos;
    int32_t size;
} utl_DecodeBuf;

typedef struct utl_BytesHeader {
    uint32_t count;
    uint8_t header;
    uint8_t padding;
} utl_BytesHeader;

static inline utl_BytesHeader utl_bytes_header(const uint8_t* data) {
    if (data[0] < 254) {
        const int padding = (data[0] + 1) % 4;
        return (utl_BytesHeader){ .count = data[0], .header = 1, .padding = padding ? 4 - padding : 0 };
    }

    const uint32_t count = (uint32_t)data[1] | ((uint32_t)data[2] << 8) | ((uint32_t)data[3] << 16);
    const uint8_t padding = (uint8_t)(count % 4);
    return (utl_BytesHeader){
        .count = count,
        .header = 4,
        .padding = padding ? 4 - padding : 0,
    };
}

uint8_t* utl_DecodeBuf_read(utl_DecodeBuf* buf, int32_t n);
uint8_t* utl_DecodeBuf_read_with_oef_check(utl_DecodeBuf* buf, int32_t n);

int32_t utl_decode_int32(utl_DecodeBuf* buffer);
uint32_t utl_decode_uint32(utl_DecodeBuf* buffer);
int64_t utl_decode_int64(utl_DecodeBuf* buffer);
void utl_decode_int128(char* out, utl_DecodeBuf* buffer);
void utl_decode_int256(char* out, utl_DecodeBuf* buffer);
double utl_decode_double(utl_DecodeBuf* buffer);
bool utl_decode_bool(utl_DecodeBuf* buffer);
utl_StringView utl_decode_bytes(utl_DecodeBuf* buffer, utl_Status* status);

int32_t utl_decode(utl_Message* out_message, utl_DefPool* def_pool, uint8_t* buf, int32_t size, utl_Status* status);