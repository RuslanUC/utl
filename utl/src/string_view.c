#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#include "string_view.h"

utl_StringView utl_StringView_new(utl_Arena* arena, const size_t size)  {
    const utl_StringView string = {
        .size = size,
        .data = utl_Arena_alloc(arena, size + 1),
    };

    string.data[size] = '\0';
    return string;
}

utl_StringView utl_StringView_clone(utl_Arena* arena, const utl_StringView src) {
    const utl_StringView string = {
        .size = src.size,
        .data = utl_Arena_alloc(arena, src.size + 1),
    };

    memcpy(string.data, src.data, src.size);
    string.data[src.size] = '\0';
    return string;
}

utl_StringView utl_StringView_clone_buf(char* buf, const size_t buf_len, const utl_StringView src) {
    if(src.size >= buf_len)
        return (utl_StringView) {
            .data = NULL,
            .size = 0,
        };

    const utl_StringView string = {
        .size = src.size,
        .data = buf,
    };

    memcpy(string.data, src.data, src.size);
    string.data[src.size] = '\0';
    return string;
}

bool utl_StringView_equals(const utl_StringView a, const utl_StringView b) {
    if(a.data == b.data) {
        return true;
    }
    if(a.size != b.size) {
        return false;
    }
    if(a.size == 0) {
        return true;
    }
    if(a.data == NULL || b.data == NULL) {
        return a.data == b.data;
    }

    return !memcmp(a.data, b.data, a.size);
}