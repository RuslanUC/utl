#include "message.h"

#include <constants.h>
#include <stdio.h>
#include <stdlib.h>

#include "string.h"
#include "vector.h"
#include "builtins.h"
#include "string_pool.h"

utl_Message* utl_Message_new(utl_MessageDef* message_def) {
    utl_Message* message = malloc(sizeof(utl_Message) + message_def->size);

    message->ref_count = 1;
    message->message_def = message_def;
    message->userdata = NULL;
    message->data = (void*)(message + 1);
    memset(message->data, 0, message_def->size);
    return message;
}

static inline void utl_Message_decref_message(const utl_Message* message, const utl_FieldDef* field) {
    utl_Message* msg = utl_Message_getMessage(message, field);
    if(msg != NULL)
        UTL_MESSAGE_DECREF(msg);
}

static inline void utl_Message_decref_vector(const utl_Message* message, const utl_FieldDef* field) {
    utl_Vector* vec = utl_Message_getVector(message, field);
    if(vec != NULL)
        UTL_VECTOR_DECREF(vec);
}

static inline void utl_Message_decref_field(const utl_Message* message, const utl_FieldDef* field) {
    if(field->type == TLOBJECT)
        utl_Message_decref_message(message, field);
    else if(field->type == VECTOR)
        utl_Message_decref_vector(message, field);
}

void utl_Message_free(utl_Message* message) {
    //_UTL_LOG("Freeing tlobject %p", message);

    for(int i = 0; i < message->message_def->objects_num; ++i) {
        const utl_FieldDef* field = message->message_def->object_fields[i];
        utl_Message_decref_message(message, field);
    }

    for(int i = 0; i < message->message_def->vectors_num; ++i) {
        const utl_FieldDef* field = message->message_def->vector_fields[i];
        utl_Message_decref_vector(message, field);
    }

    // TODO: decref strings/bytes

    for(int i = 0; i < message->message_def->strings_num; ++i) {
        const utl_FieldDef* field = message->message_def->string_fields[i];
        const utl_StringView string = field->type == STRING ? utl_Message_getString(message, field) : utl_Message_getBytes(message, field);
        if(!string.data)
            continue;
        utl_StringPool_free(string);
    }

    free(message);
}

bool utl_Message_hasField(const utl_Message* message, const utl_FieldDef* field) {
    if (field->flag_num == 0)
        return true;

    const utl_FieldDef* flags_field = message->message_def->flags_fields[field->flag_num - 1];
    const uint32_t flag = *(uint32_t*)(message->data + flags_field->offset);
    const uint32_t flag_bit = 1 << field->flag_info;

    return (flag & flag_bit) == flag_bit;
}

void utl_Message_clearField(const utl_Message* message, const utl_FieldDef* field, const bool flag_only) {
    if (field->flag_num == 0)
        return;

    const utl_MessageDef* def = message->message_def;

    const utl_FieldDef* flags_field = def->flags_fields[field->flag_num - 1];
    const uint32_t flag_bit = 1 << field->flag_info;
    *(uint32_t*)(message->data + flags_field->offset) &= ~flag_bit;

    if(!flag_only) {
        utl_Message_decref_field(message, field);
        const size_t field_size = UTL_SIZES[field->type];
        if(field_size <= 0)
            return;
        memset((uint8_t*)message->data + field->offset, 0, field_size);
    }
}

void utl_Message_setFlag(const utl_Message* message, const utl_FieldDef* field) {
    if (field->flag_num == 0)
        return;

    const utl_FieldDef* flags_field = message->message_def->flags_fields[field->flag_num - 1];
    const uint32_t flag_bit = 1 << field->flag_info;
    *(uint32_t*)(message->data + flags_field->offset) |= flag_bit;
}

bool utl_Message_equals(const utl_Message* a, const utl_Message* b) {
    if (a == b)
        return true;
    if(a == NULL || b == NULL)
        return false;
    const utl_MessageDef* def = a->message_def;
    if (def != b->message_def)
        return false;

    if (def->strings_num == 0 && def->objects_num == 0 && def->vectors_num == 0)
        return memcmp(a->data, b->data, def->size) == 0;

    uint32_t flags_a[UTL_MAX_FLAGS_FIELDS];
    uint32_t flags_b[UTL_MAX_FLAGS_FIELDS];
    for (uint8_t i = 0; i < def->flags_num; i++) {
        const utl_FieldDef* flags_field = def->flags_fields[i];
        flags_a[i] = *(const uint32_t*)(a->data + flags_field->offset);
        flags_b[i] = *(const uint32_t*)(b->data + flags_field->offset);

        if (flags_a[i] != flags_b[i])
            return false;
    }

    for (uint16_t i = 0; i < def->fields_num; i++) {
        const utl_FieldDef* field = &def->fields[i];

        if (field->flag_num != 0 && field->type != FLAGS) {
            const uint32_t flag_bit = 1u << field->flag_info;
            const bool has_a = (flags_a[field->flag_num - 1] & flag_bit) != 0;
            const bool has_b = (flags_b[field->flag_num - 1] & flag_bit) != 0;

            if (has_a != has_b)
                return false;
            if(!has_a)
                continue;
        }

        switch (field->type) {
            case FLAGS:
            case INT32:
            case INT64:
            case INT128:
            case INT256:
            case DOUBLE:
            case FULL_BOOL: {
                const size_t item_size = UTL_SIZES[field->type];
                const void* value_a = a->data + field->offset;
                const void* value_b = b->data + field->offset;

                if (memcmp(value_a, value_b, item_size) != 0)
                    return false;
                break;
            }
            case BIT_BOOL: {
                break;
            }
            case BYTES:
            case STRING: {
                if (!utl_StringView_equals(*(utl_StringView*)(a->data + field->offset), *(utl_StringView*)(b->data + field->offset)))
                    return false;
                break;
            }
            case TLOBJECT: {
                if (!utl_Message_equals(utl_Message_getMessage(a, field), utl_Message_getMessage(b, field)))
                    return false;
                break;
            }
            case VECTOR: {
                if (!utl_Vector_equals(utl_Message_getVector(a, field), utl_Message_getVector(b, field)))
                    return false;
                break;
            }
            default: return false;
        }
    }

    return true;
}

void utl_Message_setInt32(const utl_Message* message, const utl_FieldDef* field, const int32_t value) {
    if (field->type != INT32 && field->type != FLAGS) {
        return;
    }

    utl_Message_setFlag(message, field);
    *(int32_t*)(message->data + field->offset) = value;
}

void utl_Message_setInt64(const utl_Message* message, const utl_FieldDef* field, const int64_t value) {
    if (field->type != INT64) {
        return;
    }

    utl_Message_setFlag(message, field);
    *(int64_t*)(message->data + field->offset) = value;
}

void utl_Message_setInt128(const utl_Message* message, const utl_FieldDef* field, const utl_Int128 value) {
    if (field->type != INT128) {
        return;
    }

    utl_Message_setFlag(message, field);
    memcpy(message->data + field->offset, value.value, 16);
}

void utl_Message_setInt256(const utl_Message* message, const utl_FieldDef* field, const utl_Int256 value) {
    if (field->type != INT256) {
        return;
    }

    utl_Message_setFlag(message, field);
    memcpy(message->data + field->offset, value.value, 32);
}

void utl_Message_setDouble(const utl_Message* message, const utl_FieldDef* field, const double value) {
    if (field->type != DOUBLE) {
        return;
    }

    utl_Message_setFlag(message, field);
    *(double*)(message->data + field->offset) = value;
}

void utl_Message_setBool(const utl_Message* message, const utl_FieldDef* field, const bool value) {
    if(field->type == FULL_BOOL) {
        utl_Message_setFlag(message, field);
        *(uint32_t*)(message->data + field->offset) = utl_Bool_toFullBool(value);
    } else if (field->type == BIT_BOOL) {
        if(value)
            utl_Message_setFlag(message, field);
        else
            utl_Message_clearField(message, field, false);
    }
}

static void utl_Message_setBytes_internal(const utl_Message* message, const utl_FieldDef* field, const utl_StringView value, const utl_FieldType check_type) {
    if (field->type != check_type || value.size > UTL_MAX_STRING_LENGTH) {
        return;
    }

    utl_StringView* bytes = message->data + field->offset;
    *bytes = utl_StringPool_realloc(*bytes, value.size);
    memcpy(bytes->data, value.data, value.size);

    utl_Message_setFlag(message, field);
}

void utl_Message_setBytes(const utl_Message* message, const utl_FieldDef* field, const utl_StringView value) {
    utl_Message_setBytes_internal(message, field, value, BYTES);
}

void utl_Message_setString(const utl_Message* message, const utl_FieldDef* field, const utl_StringView value) {
    utl_Message_setBytes_internal(message, field, value, STRING);
}

void utl_Message_setMessage(const utl_Message* message, const utl_FieldDef* field, utl_Message* value) {
    if (field->type != TLOBJECT) {
        return;
    }

    utl_Message_decref_message(message, field);
    utl_Message_setFlag(message, field);
    *(utl_Message**)(message->data + field->offset) = value;
}

utl_Message* utl_Message_swapMessage(const utl_Message* message, const utl_FieldDef* field, utl_Message* value) {
    if (field->type != TLOBJECT) {
        return NULL;
    }

    utl_Message* old = utl_Message_getMessage(message, field);

    utl_Message_setFlag(message, field);
    *(utl_Message**)(message->data + field->offset) = value;

    return old;
}

void utl_Message_setVector(const utl_Message* message, const utl_FieldDef* field, utl_Vector* value) {
    if (field->type != VECTOR) {
        return;
    }

    utl_Message_decref_vector(message, field);
    utl_Message_setFlag(message, field);
    *(utl_Vector**)(message->data + field->offset) = value;
}

utl_Vector* utl_Message_swapVector(const utl_Message* message, const utl_FieldDef* field, utl_Vector* value) {
    if (field->type != VECTOR) {
        return NULL;
    }

    utl_Vector* old = utl_Message_getVector(message, field);

    utl_Message_setFlag(message, field);
    *(utl_Vector**)(message->data + field->offset) = value;

    return old;
}

int32_t utl_Message_getInt32(const utl_Message* message, const utl_FieldDef* field) {
    if (field->type != INT32 && field->type != FLAGS) {
        return 0;
    }

    return *(int32_t*)(message->data + field->offset);
}

int64_t utl_Message_getInt64(const utl_Message* message, const utl_FieldDef* field) {
    if (field->type != INT64) {
        return 0;
    }

    return *(int64_t*)(message->data + field->offset);
}

utl_Int128 utl_Message_getInt128(const utl_Message* message, const utl_FieldDef* field) {
    utl_Int128 result = {0};
    if (field->type != INT128) {
        return result;
    }

    memcpy(result.value, message->data + field->offset, 16);
    return result;
}

utl_Int256 utl_Message_getInt256(const utl_Message* message, const utl_FieldDef* field) {
    utl_Int256 result = {0};
    if (field->type != INT256) {
        return result;
    }

    memcpy(result.value, message->data + field->offset, 32);
    return result;
}

double utl_Message_getDouble(const utl_Message* message, const utl_FieldDef* field) {
    if (field->type != DOUBLE) {
        return 0;
    }

    return *(double*)(message->data + field->offset);
}

bool utl_Message_getBool(const utl_Message* message, const utl_FieldDef* field) {
    if(field->type == FULL_BOOL) {
        return utl_Bool_fromFullBool(*(uint32_t*)(message->data + field->offset));
    }
    if (field->type == BIT_BOOL) {
        return utl_Message_hasField(message, field);
    }
    return false;
}

static utl_StringView utl_Message_getBytes_internal(const utl_Message* message, const utl_FieldDef* field, const utl_FieldType check_type) {
    const utl_StringView empty = {.size = 0, .data = NULL};

    if (field->type != check_type) {
        return empty;
    }

    const utl_StringView* bytes = message->data + field->offset;
    if (bytes->data == NULL) {
        return empty;
    }

    return *bytes;
}

utl_StringView utl_Message_getBytes(const utl_Message* message, const utl_FieldDef* field) {
    return utl_Message_getBytes_internal(message, field, BYTES);
}

utl_StringView utl_Message_getString(const utl_Message* message, const utl_FieldDef* field) {
    return utl_Message_getBytes_internal(message, field, STRING);
}

utl_Message* utl_Message_getMessage(const utl_Message* message, const utl_FieldDef* field) {
    if (field->type != TLOBJECT) {
        return 0;
    }

    utl_Message* ret = *(utl_Message**)(message->data + field->offset);
    if(ret)
        UTL_INCREF(ret);

    return ret;
}

utl_Vector* utl_Message_getVector(const utl_Message* message, const utl_FieldDef* field) {
    if (field->type != VECTOR) {
        return 0;
    }

    utl_Vector* ret = *(utl_Vector**)(message->data + field->offset);
    if(ret)
        UTL_INCREF(ret);

    return ret;
}
