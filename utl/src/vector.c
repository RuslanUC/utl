#include <stdlib.h>
#include <string.h>

#include "vector.h"
#include "message.h"
#include "builtins.h"
#include "string_pool.h"
#include "constants.h"
#include "logging.h"

utl_Vector* utl_Vector_new(utl_MessageDefVector* vector_def, const int32_t initial_size) {
    utl_Vector* vector = malloc(sizeof(utl_Vector));
    vector->ref_count = 1;
    vector->message_def = vector_def;
    vector->userdata = NULL;
    vector->size = 0;
    vector->capacity = initial_size;
    vector->data = calloc(initial_size, vector_def->element_size);
    return vector;
}

static utl_StringView utl_Vector_getBytes_internal(const utl_Vector* vector, int32_t index, utl_FieldType check_type);

void utl_Vector_free(utl_Vector* vector) {
    //_UTL_LOG("Freeing tlvector %p", vector);

    if(vector->message_def->type == TLOBJECT) {
        for(int i = 0; i < vector->size; i++) {
            utl_Message* msg = utl_Vector_getMessage(vector, i);
            UTL_MESSAGE_DECREF(msg);
        }
    } else if(vector->message_def->type == VECTOR) {
        for(int i = 0; i < vector->size; i++) {
            utl_Vector* vec = utl_Vector_getVector(vector, i);
            UTL_VECTOR_DECREF(vec);
        }
    } else if(vector->message_def->type == STRING || vector->message_def->type == BYTES) {
        for(int i = 0; i < vector->size; i++) {
            utl_StringView string = ((utl_StringView*)vector->data)[i];
            if(!string.data)
                continue;
            utl_StringPool_free(string);
        }
    }

    free(vector->data);
    free(vector);
}

int32_t utl_Vector_capacity(const utl_Vector* vector) {
    return vector->capacity;
}

static void utl_Vector_resize(utl_Vector* vector) {
    const int32_t capacity = utl_Vector_capacity(vector);

    if (vector->size >= capacity) {
        const size_t element_size = vector->message_def->element_size;
        const int32_t old_capacity = vector->capacity;
        vector->capacity = (int32_t)((double)capacity * 1.25) + 1;
        vector->data = realloc(vector->data, element_size * vector->capacity);
        memset(vector->data + old_capacity * element_size, 0, element_size * (vector->capacity - old_capacity));
    }
}

void utl_Vector_remove(utl_Vector* vector, const int32_t index) {
    if (index < 0 || index >= vector->size) {
        return;
    }

    const utl_MessageDefVector* def = vector->message_def;
    const size_t el_size = def->element_size;
    const size_t offset = el_size * index;

    if(vector->message_def->type == TLOBJECT) {
        utl_Message* msg = utl_Vector_getMessage(vector, index);
        UTL_MESSAGE_DECREF(msg);
    } else if(vector->message_def->type == VECTOR) {
        utl_Vector* vec = utl_Vector_getVector(vector, index);
        UTL_VECTOR_DECREF(vec);
    } else if (def->type == STRING || def->type == BYTES) {
        const utl_StringView* string = (utl_StringView*)(vector->data + offset);
        if (string->data != NULL) {
            utl_StringPool_free(*string);
        }
    }

    --vector->size;

    memmove(vector->data + offset, vector->data + offset + el_size, (vector->size - index) * el_size);
    memset(vector->data + el_size * vector->size, 0, el_size);
}

void* utl_Vector_rawValue(const utl_Vector* vector, const int32_t index) {
    if(index >= vector->size) {
        return 0;
    }

    return vector->data + vector->message_def->element_size * index;
}

inline int32_t utl_Vector_size(const utl_Vector* vector) {
    return vector->size;
}

bool utl_Vector_equals(const utl_Vector* a, const utl_Vector* b) {
    if (a == b) {
        return true;
    }
    if (a == NULL || b == NULL) {
        return false;
    }
    if (a->size != b->size) {
        return false;
    }
    if (a->message_def == NULL || b->message_def == NULL) {
        return false;
    }
    if (a->message_def->type != b->message_def->type) {
        return false;
    }
    if (a->message_def->type == TLOBJECT && a->message_def->sub.type_def != b->message_def->sub.type_def) {
        return false;
    }

    const size_t el_size = a->message_def->element_size;
    size_t offset = 0;
    for (int32_t i = 0; i < a->size; i++) {
        void* value_a = a->data + offset;
        void* value_b = b->data + offset;

        switch (a->message_def->type) {
            case FLAGS:
            case INT32:
            case INT64:
            case INT128:
            case INT256:
            case DOUBLE:
            case FULL_BOOL:
            case BIT_BOOL: {
                if (memcmp(value_a, value_b, el_size) != 0)
                    return false;
                break;
            }
            case BYTES:
            case STRING: {
                if (!utl_StringView_equals(*(utl_StringView*)value_a, *(utl_StringView*)value_b))
                    return false;
                break;
            }
            case TLOBJECT: {
                if (!utl_Message_equals(*(utl_Message**)value_a, *(utl_Message**)value_b))
                    return false;
                break;
            }
            case VECTOR: {
                if (!utl_Vector_equals(*(utl_Vector**)value_a, *(utl_Vector**)value_b))
                    return false;
                break;
            }

            case STATIC_FIELDS_END:
            case ALL_FIELDS_END:
                return false;
        }

        offset += el_size;
    }

    return true;
}


#define UTL_VECTOR_APPEND(NAME, TL_TYPE, INDEX, C_TYPE) void utl_Vector_append##NAME(utl_Vector* vector, C_TYPE value) { \
        if (vector->message_def->type != TL_TYPE) \
            return; \
        utl_Vector_resize(vector); \
        const size_t item_offset = vector->message_def->element_size * INDEX; \
        *(C_TYPE*)(vector->data + item_offset) = value; \
    }

UTL_VECTOR_APPEND(Int32, INT32, vector->size++, int32_t)
UTL_VECTOR_APPEND(Int64, INT64, vector->size++, int64_t)
UTL_VECTOR_APPEND(Double, DOUBLE, vector->size++, double)
UTL_VECTOR_APPEND(Message, TLOBJECT, vector->size++, utl_Message*)
UTL_VECTOR_APPEND(Vector, VECTOR, vector->size++, utl_Vector*)

void utl_Vector_appendInt128(utl_Vector* vector, utl_Int128 value) {
    if (vector->message_def->type != INT128)
        return;

    utl_Vector_resize(vector);
    const size_t item_offset = vector->message_def->element_size * vector->size++;
    memcpy(vector->data + item_offset, value.value, 16);
}

void utl_Vector_appendInt256(utl_Vector* vector, utl_Int256 value) {
    if (vector->message_def->type != INT256)
        return;

    utl_Vector_resize(vector);
    const size_t item_offset = vector->message_def->element_size * vector->size++;
    memcpy(vector->data + item_offset, value.value, 32);
}

void utl_Vector_setBytes_internal(utl_Vector* vector, const int32_t index, const utl_StringView value) {
    if(value.size > UTL_MAX_STRING_LENGTH)
        return;

    utl_Vector_resize(vector);
    utl_StringView* bytes = vector->data + vector->message_def->element_size * index;

    *bytes = utl_StringPool_realloc(*bytes, value.size);
    memcpy(bytes->data, value.data, value.size);
}

void utl_Vector_appendBytes(utl_Vector* vector, utl_StringView value) {
    if (vector->message_def->type != BYTES)
        return;

    utl_Vector_resize(vector);
    utl_Vector_setBytes_internal(vector, vector->size++, value);
}

void utl_Vector_appendString(utl_Vector* vector, utl_StringView value) {
    if (vector->message_def->type != STRING)
        return;

    utl_Vector_resize(vector);
    utl_Vector_setBytes_internal(vector, vector->size++, value);
}

void utl_Vector_appendBool(utl_Vector* vector, bool value) {
    if (vector->message_def->type != FULL_BOOL)
        return;

    utl_Vector_resize(vector);
    utl_Vector_setBool(vector, vector->size++, value);
}

#define UTL_VECTOR_SET(NAME, TL_TYPE, C_TYPE) void utl_Vector_set##NAME(const utl_Vector* vector, const int32_t index, C_TYPE value) { \
        if (vector->message_def->type != TL_TYPE || index >= vector->size) \
            return; \
        const size_t item_offset = vector->message_def->element_size * index; \
        *(C_TYPE*)(vector->data + item_offset) = value; \
    }

UTL_VECTOR_SET(Int32, INT32, int32_t)
UTL_VECTOR_SET(Int64, INT64, int64_t)
UTL_VECTOR_SET(Double, DOUBLE, double)

void utl_Vector_setMessage(const utl_Vector* vector, const int32_t index, utl_Message* value) {
    if(vector->message_def->type != TLOBJECT || index >= vector->size)
        return;
    const size_t item_offset = vector->message_def->element_size * index;
    UTL_MESSAGE_DECREF(*(utl_Message**)(vector->data + item_offset));
    *(utl_Message**)(vector->data + item_offset) = value;
}

void utl_Vector_setVector(const utl_Vector* vector, const int32_t index, utl_Vector* value) {
    if(vector->message_def->type != VECTOR || index >= vector->size)
        return;
    const size_t item_offset = vector->message_def->element_size * index;
    UTL_VECTOR_DECREF(*(utl_Vector**)(vector->data + item_offset));
    *(utl_Vector**)(vector->data + item_offset) = value;
}

void utl_Vector_setBool(const utl_Vector* vector, const int32_t index, bool value) {
    if(vector->message_def->type != FULL_BOOL || index >= vector->size)
        return;

    const size_t item_offset = vector->message_def->element_size * index;
    *(uint32_t*)(vector->data + item_offset) = utl_Bool_toFullBool(value);
}

void utl_Vector_setInt128(const utl_Vector* vector, const int32_t index, utl_Int128 value) {
    if (vector->message_def->type != INT128 || index >= vector->size)
        return;

    const size_t item_offset = vector->message_def->element_size * index;
    memcpy(vector->data + item_offset, value.value, 16);
}

void utl_Vector_setInt256(const utl_Vector* vector, const int32_t index, utl_Int256 value) {
    if (vector->message_def->type != INT256 || index >= vector->size)
        return;

    const size_t item_offset = vector->message_def->element_size * index;
    memcpy(vector->data + item_offset, value.value, 32);
}

void utl_Vector_setBytes(utl_Vector* vector, const int32_t index, utl_StringView value) {
    if (vector->message_def->type != BYTES || index >= vector->size)
        return;

    utl_Vector_setBytes_internal(vector, index, value);
}

void utl_Vector_setString(utl_Vector* vector, const int32_t index, utl_StringView value) {
    if (vector->message_def->type != STRING || index >= vector->size)
        return;

    utl_Vector_setBytes_internal(vector, index, value);
}

#define UTL_VECTOR_GET(NAME, TL_TYPE, C_TYPE) C_TYPE utl_Vector_get##NAME(const utl_Vector* vector, const int32_t index) { \
        if (vector->message_def->type != TL_TYPE || index >= vector->size) \
            return 0; \
        const size_t item_offset = vector->message_def->element_size * index; \
        return *(C_TYPE*)(vector->data + item_offset); \
    }

UTL_VECTOR_GET(Int32, INT32, int32_t)
UTL_VECTOR_GET(Int64, INT64, int64_t)
UTL_VECTOR_GET(Double, DOUBLE, double)

utl_Message* utl_Vector_getMessage(const utl_Vector* vector, const int32_t index) {
    if(vector->message_def->type != TLOBJECT || index >= vector->size) return 0;
    const size_t item_offset = vector->message_def->element_size * index;
    utl_Message* ret = *(utl_Message**)(vector->data + item_offset);
    UTL_INCREF(ret);
    return ret;
}

utl_Vector* utl_Vector_getVector(const utl_Vector* vector, const int32_t index) {
    if(vector->message_def->type != VECTOR || index >= vector->size) return 0;
    const size_t item_offset = vector->message_def->element_size * index;
    utl_Vector* ret = *(utl_Vector**)(vector->data + item_offset);
    UTL_INCREF(ret);
    return ret;
}

bool utl_Vector_getBool(const utl_Vector* vector, const int32_t index) {
    if(vector->message_def->type != FULL_BOOL || index >= vector->size)
        return 0;
    const size_t item_offset = vector->message_def->element_size * index;

    return utl_Bool_fromFullBool(*(uint32_t*)(vector->data + item_offset));
}

utl_Int128 utl_Vector_getInt128(const utl_Vector* vector, const int32_t index) {
    utl_Int128 result = {0};
    if (vector->message_def->type != INT128 || index >= vector->size) {
        return result;
    }

    memcpy(result.value, vector->data + vector->message_def->element_size * index, 16);
    return result;
}

utl_Int256 utl_Vector_getInt256(const utl_Vector* vector, const int32_t index) {
    utl_Int256 result = {0};
    if (vector->message_def->type != INT256 || index >= vector->size) {
        return result;
    }

    memcpy(result.value, vector->data + vector->message_def->element_size * index, 32);
    return result;
}

static utl_StringView utl_Vector_getBytes_internal(const utl_Vector* vector, const int32_t index, const utl_FieldType check_type) {
    const utl_StringView empty = {.size = 0, .data = NULL};
    if (vector->message_def->type != check_type || index >= vector->size)
        return empty;

    const utl_StringView* bytes = vector->data + vector->message_def->element_size * index;
    if (bytes->data == NULL) {
        return empty;
    }

    return *bytes;
}

utl_StringView utl_Vector_getBytes(const utl_Vector* vector, const int32_t index) {
    return utl_Vector_getBytes_internal(vector, index, BYTES);
}

utl_StringView utl_Vector_getString(const utl_Vector* vector, const int32_t index) {
    return utl_Vector_getBytes_internal(vector, index, STRING);
}
