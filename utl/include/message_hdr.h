#pragma once

#include "message_def.h"
#include <stdatomic.h>

#define UTL_MESSAGE_HEADER struct { \
        atomic_int_least32_t ref_count; \
        utl_MessageDef* message_def; \
        void* userdata; \
    }

typedef struct utl_MessageHeader {
    UTL_MESSAGE_HEADER;
} utl_MessageHeader;

#define UTL_MESSAGE_DECREF(MESSAGE) do { \
        typeof((MESSAGE)) _tmp_message = (MESSAGE);\
        if(--_tmp_message->ref_count <= 0) \
            utl_Message_free(_tmp_message);\
    } while(0)

#define UTL_RO_MESSAGE_DECREF(MESSAGE) do { \
        typeof((MESSAGE)) _tmp_message = (MESSAGE);\
        if(--_tmp_message->ref_count <= 0) \
            utl_RoMessage_free(_tmp_message);\
    } while(0)
