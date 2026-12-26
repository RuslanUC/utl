#pragma once

#include <stdbool.h>
#include <stdint.h>

#define BOOL_TRUE_CONSTR 0x997275b5u
#define BOOL_FALSE_CONSTR 0xbc799737u

typedef struct utl_Int128 {
    char value[16];
} utl_Int128;

typedef struct utl_Int256 {
    char value[32];
} utl_Int256;

static inline uint32_t utl_Bool_toFullBool(const bool value) {
    return value ? BOOL_TRUE_CONSTR : BOOL_FALSE_CONSTR;
}

static inline bool utl_Bool_fromFullBool(const uint32_t value) {
    return (value & 0b10) == 0;
}
