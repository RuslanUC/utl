#pragma once

#include "message_def.h"
#include <stdatomic.h>

#define UTL_VECTOR_HEADER struct { \
        atomic_int_least32_t ref_count; \
        utl_MessageDefVector* message_def; \
        void* userdata; \
    }

typedef struct utl_VectorHeader {
    UTL_VECTOR_HEADER;
} utl_VectorHeader;

#define UTL_VECTOR_DECREF(VECTOR) do { \
        typeof((VECTOR)) _tmp_vector = (VECTOR);\
        if(--_tmp_vector->ref_count <= 0) \
            utl_Vector_free(_tmp_vector);\
    } while(0)

#define UTL_RO_VECTOR_DECREF(VECTOR) do { \
        typeof((VECTOR)) _tmp_vector = (VECTOR);\
        if(--_tmp_vector->ref_count <= 0) \
            utl_RoVector_free(_tmp_vector);\
    } while(0)
