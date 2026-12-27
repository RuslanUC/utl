#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifndef UTL_STATUS_MAX_MESSAGE_SIZE
#define UTL_STATUS_MAX_MESSAGE_SIZE 124
#endif

typedef struct utl_Status {
    bool ok : 1;
    uint32_t pos : 31;
    char message[UTL_STATUS_MAX_MESSAGE_SIZE];
} utl_Status;

#define utl_Status_set_error(STATUS, MESSAGE) do { \
        utl_Status* _status = (STATUS); \
        if(_status) { \
            _status->ok = false; \
            strncpy(_status->message, (MESSAGE), UTL_STATUS_MAX_MESSAGE_SIZE); \
        } \
    } while(0)

#define utl_Status_format_error(STATUS, MESSAGE, ...) do { \
        utl_Status* _status = (STATUS); \
        if(_status) { \
            _status->ok = false; \
            snprintf(_status->message, UTL_STATUS_MAX_MESSAGE_SIZE, (MESSAGE), __VA_ARGS__); \
        } \
    } while(0)
