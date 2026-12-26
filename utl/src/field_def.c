#include "field_def.h"

const size_t UTL_SIZES[ALL_FIELDS_END] = {
    /* INT32 */ 4,
    /* FLAGS */ 4,
    /* INT64 */ 8,
    /* INT128 */ sizeof(utl_Int128),
    /* INT256 */ sizeof(utl_Int256),
    /* DOUBLE */ 8,
    /* FULL_BOOL */ 4,
    /* BIT_BOOL */ 0,
    /* _ */ 0,
    /* BYTES */ sizeof(utl_StringView),
    /* STRING */ sizeof(utl_StringView),
    /* TLOBJECT */ sizeof(void*),
    /* VECTOR */ sizeof(void*),
};

utl_FieldDef* utl_FieldDef_new(utl_Arena* arena) {
    return utl_Arena_alloc(arena, sizeof(utl_FieldDef));
}
