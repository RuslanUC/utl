#pragma once

#include <arena.h>
#include <stdint.h>

#include "builtins.h"
#include "string_view.h"
#include "enums.h"

extern const size_t UTL_SIZES[ALL_FIELDS_END];

// NOTE: If refactoring this structure, keep in mind, that .type and .sub should have same offsets as ones in utl_MessageDefVector
typedef struct utl_FieldDef {
    utl_FieldType type;
    // Vectors and TLObjects
    union {
        struct utl_TypeDef* type_def;
        struct utl_MessageDefVector* vector_def;
    } sub;

    utl_StringView name;
    uint16_t num;
    uint16_t offset;
    uint8_t flag_num : 3;
    uint8_t flag_info : 5;
} utl_FieldDef;

utl_FieldDef* utl_FieldDef_new(utl_Arena* arena);
