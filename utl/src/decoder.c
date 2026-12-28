#include <string.h>

#include "decoder.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "encoder.h"
#include "builtins.h"
#include "string_pool.h"
#include "constants.h"

#if defined(UTL_HAVE_SIMDUTF) && UTL_ENABLE_UTF_CHECKING
#include "simdutf_c.h"
#endif

uint8_t* utl_DecodeBuf_read(utl_DecodeBuf* buf, const int32_t n) {
    if(buf->pos + n > buf->size)
        return NULL;
    uint8_t* ptr = buf->data + buf->pos;
    buf->pos += n;
    return ptr;
}

static bool check_not_eof(const utl_DecodeBuf* buf, utl_Status* status, const int32_t need_bytes) {
    if(buf->size - buf->pos >= need_bytes)
        return true;
    utl_Status_set_error(status, "Unexpected end of buffer");
    return false;
}

uint8_t* utl_DecodeBuf_read_with_oef_check(utl_DecodeBuf* buf, const int32_t n) {
    if(!check_not_eof(buf, NULL, n))
        return NULL;
    return utl_DecodeBuf_read(buf, n);
}

void utl_decode_intX(char* value, utl_DecodeBuf* buffer, const uint8_t bytes_size) {
    const uint8_t* buf = utl_DecodeBuf_read(buffer, bytes_size);
    memcpy(value, buf, bytes_size);
}

int32_t utl_decode_int32(utl_DecodeBuf* buffer) {
    int32_t result;
    utl_decode_intX((char*)&result, buffer, 4);
    return result;
}

uint32_t utl_decode_uint32(utl_DecodeBuf* buffer) {
    uint32_t result;
    utl_decode_intX((char*)&result, buffer, 4);
    return result;
}

int64_t utl_decode_int64(utl_DecodeBuf* buffer) {
    int64_t result;
    utl_decode_intX((char*)&result, buffer, 8);
    return result;
}

void utl_decode_int128(char* out, utl_DecodeBuf* buffer) {
    const uint8_t* buf = utl_DecodeBuf_read(buffer, 16);
    memcpy(out, buf, 16);
}

void utl_decode_int256(char* out, utl_DecodeBuf* buffer) {
    const uint8_t* buf = utl_DecodeBuf_read(buffer, 32);
    memcpy(out, buf, 32);
}

double utl_decode_double(utl_DecodeBuf* buffer) {
    int64_t tmp = utl_decode_int64(buffer);
    return *(double*)&tmp;
}

bool utl_decode_bool(utl_DecodeBuf* buffer) {
    const uint8_t* buf = utl_DecodeBuf_read(buffer, 4);
    return !memcmp(buf, BOOL_TRUE, 4);
}

static utl_StringView emptyStringView = {
    .size = 0,
    .data = NULL,
};

utl_StringView utl_decode_bytes(utl_DecodeBuf* buffer, utl_Status* status) {
    if(!check_not_eof(buffer, status, 4)) {
        return emptyStringView;
    }

    const utl_BytesHeader header = utl_bytes_header(buffer->data + buffer->pos);
    buffer->pos += header.header;

    const uint32_t payload_size = header.count + header.padding;
    if(!check_not_eof(buffer, status, (int32_t)payload_size)) {
        return emptyStringView;
    }

    return (utl_StringView){
        .size = header.count,
        .data = (char*)utl_DecodeBuf_read(buffer, (int32_t)payload_size),
    };
}

static size_t min_vector_element_size(const utl_MessageDefVector* vector_def) {
    switch(vector_def->type) {
        case FLAGS:
        case INT32:
        case FULL_BOOL:
        case BYTES:
        case STRING:
        case TLOBJECT:
            return 4;
        case INT64:
        case DOUBLE:
            return 8;
        case INT128:
            return 16;
        case INT256:
            return 32;
        case VECTOR:
            return 8;
        case BIT_BOOL:
        case STATIC_FIELDS_END:
        case ALL_FIELDS_END:
            return 0;
    }
    return 0;
}

static bool check_vector_size(const int32_t size, const utl_MessageDefVector* vector_def, const utl_DecodeBuf* buf, utl_Status* status) {
    const char* error = NULL;
    if(size < 0) {
        error = "Invalid vector size";
    } else {
        const size_t min_size = min_vector_element_size(vector_def);
        const int32_t remaining = buf->size - buf->pos;
        if(min_size != 0 && remaining >= 0 && (size_t)size > (size_t)remaining / min_size)
            error = "Unexpected end of buffer";
    }

    if(error == NULL)
        return true;

    utl_Status_set_error(status, error);
    return false;
}

static bool utl_decode_vector(utl_Vector* vector, utl_DefPool* def_pool, const utl_MessageDefVector* field, utl_DecodeBuf* buf, const int32_t size, utl_Status* status) {
    if(field->type < STATIC_FIELDS_END) {
        if(!check_not_eof(buf, status, size * vector->message_def->element_size))
            return false;

        const uint8_t* src = utl_DecodeBuf_read(buf, size * field->element_size);
        if(src == NULL) {
            utl_Status_set_error(status, "Unexpected end of buffer");
            return 0;
        }
        if (size > 0)
            memcpy(vector->data, src, size * field->element_size);
        vector->size = size;
        return true;
    }

    for(int32_t i = 0; i < size; i++) {
        if(!check_not_eof(buf, status, vector->message_def->element_size))
            return false;

        switch (field->type) {
            case FLAGS:
            case BIT_BOOL: {
                break;
            }
            case INT32: {
                utl_Vector_appendInt32(vector, utl_decode_int32(buf));
                break;
            }
            case INT64: {
                utl_Vector_appendInt64(vector, utl_decode_int64(buf));
                break;
            }
            case INT128: {
                utl_Int128 bytes;
                utl_decode_int128(bytes.value, buf);
                utl_Vector_appendInt128(vector, bytes);
                break;
            }
            case INT256: {
                utl_Int256 bytes;
                utl_decode_int256(bytes.value, buf);
                utl_Vector_appendInt256(vector, bytes);
                break;
            }
            case DOUBLE: {
                utl_Vector_appendDouble(vector, utl_decode_double(buf));
                break;
            }
            case FULL_BOOL: {
                if(!check_not_eof(buf, status, 4))
                    return false;
                utl_Vector_appendBool(vector, utl_decode_bool(buf));
                break;
            }
            case BYTES:
            case STRING: {
                utl_Status tmp_status = { .ok = true };
                const utl_StringView bytes = utl_decode_bytes(buf, &tmp_status);
                if(!tmp_status.ok) {
                    if (status)
                        *status = tmp_status;
                    return false;
                }

#if defined(UTL_HAVE_SIMDUTF) && UTL_ENABLE_UTF_CHECKING
                if(field->type == STRING) {
                    const simdutf_result utf_check = simdutf_validate_utf8_with_errors(bytes.data, bytes.size);
                    if(utf_check.error != SIMDUTF_ERROR_SUCCESS) {
                        utl_Status_format_error(status, "Invalid utf8 at position %zu: error %d", utf_check.count, utf_check.error);
                        return false;
                    }
                }
#endif

                field->type == BYTES ? utl_Vector_appendBytes(vector, bytes) : utl_Vector_appendString(vector, bytes);
                break;
            }
            case TLOBJECT: {
                const uint32_t tl_id = utl_decode_uint32(buf);
                utl_MessageDef* new_def = utl_DefPool_getMessage(def_pool, tl_id);
                if (!new_def) {
                    utl_Status_set_error(status, "Unknown object id");
                    return false;
                }

#if UTL_STRICT_TYPES
                const utl_TypeDef* type = field->sub.type_def;
                if (type && new_def->type != type) {
                    utl_Status_set_error(status, "Invalid object id");
                    return false;
                }
#endif

                utl_Message* new_message = utl_Message_new(new_def);
                utl_Status tmp_status = { .ok = true };
                buf->pos += utl_decode(new_message, def_pool, buf->data + buf->pos, buf->size - buf->pos, &tmp_status);
                if(!tmp_status.ok) {
                    utl_Message_free(new_message);
                    if (status)
                        *status = tmp_status;
                    return false;
                }
                utl_Vector_appendMessage(vector, new_message);
                break;
            }
            case VECTOR: {
                if (utl_decode_uint32(buf) != VECTOR_CONSTR) {
                    utl_Status_set_error(status, "Expected vector id");
                    return false;
                }
                const int32_t new_size = utl_decode_int32(buf);
                if(!check_vector_size(new_size, field->sub.vector_def, buf, status))
                    return false;
                utl_Vector* new_vector = utl_Vector_new(field->sub.vector_def, new_size);
                if(!utl_decode_vector(new_vector, def_pool, field->sub.vector_def, buf, new_size, status)) {
                    utl_Vector_free(new_vector);
                    return false;
                }
                utl_Vector_appendVector(vector, new_vector);
                break;
            }
            case STATIC_FIELDS_END:
            case ALL_FIELDS_END: {
                if(status) {
                    status->ok = false;
                    snprintf(status->message, UTL_STATUS_MAX_MESSAGE_SIZE, "Internal error: tried to serialize field type %d", field->type);
                }
                return false;
            }
        }

        /*if(value == NULL) {
            utl_Status_set_error(status, "Expected vector value");
            return false;
        }*/
    }

    return true;
}

bool utl_decode_field(const utl_Message* message, utl_DefPool* def_pool, const utl_FieldDef* field, utl_DecodeBuf* buf, utl_Status* status) {
    if(field->flag_num && field->type != FLAGS) {
        const uint8_t flag_bit = field->flag_info;
        const utl_FieldDef* flags_field = message->message_def->flags_fields[field->flag_num - 1];
        const uint32_t flags = utl_Message_getInt32(message, flags_field);
        const bool field_present = (flags & (1 << flag_bit)) != 0;
        if(field->type == BIT_BOOL)
            utl_Message_setBool(message, field, field_present);
        if(!field_present)
            return true;
    }

    switch (field->type) {
        case FLAGS:
        case INT32: {
            if(!check_not_eof(buf, status, 4))
                return false;
            utl_Message_setInt32(message, field, utl_decode_int32(buf));
            break;
        }
        case INT64: {
            if(!check_not_eof(buf, status, 8))
                return false;
            utl_Message_setInt64(message, field, utl_decode_int64(buf));
            break;
        }
        case INT128: {
            if(!check_not_eof(buf, status, 16))
                return false;
            utl_Int128 tmp;
            utl_decode_int128(tmp.value, buf);
            utl_Message_setInt128(message, field, tmp);
            break;
        }
        case INT256: {
            if(!check_not_eof(buf, status, 32))
                return false;
            utl_Int256 tmp;
            utl_decode_int256(tmp.value, buf);
            utl_Message_setInt256(message, field, tmp);
            break;
        }
        case DOUBLE: {
            if(!check_not_eof(buf, status, 8))
                return false;
            utl_Message_setDouble(message, field, utl_decode_double(buf));
            break;
        }
        case FULL_BOOL: {
            if(!check_not_eof(buf, status, 4))
                return false;
            utl_Message_setBool(message, field, utl_decode_bool(buf));
            break;
        }
        case BIT_BOOL: {
            break;
        }
        case BYTES:
        case STRING: {
            utl_Status tmp_status = { .ok = true };
            // TODO: check that string/bytes does not exceed max string length
            const utl_StringView string = utl_decode_bytes(buf, &tmp_status);
            if(!tmp_status.ok) {
                if (status)
                    *status = tmp_status;
                return false;
            }

#if defined(UTL_HAVE_SIMDUTF) && UTL_ENABLE_UTF_CHECKING
            if(field->type == STRING) {
                const simdutf_result utf_check = simdutf_validate_utf8_with_errors(string.data, string.size);
                if(utf_check.error != SIMDUTF_ERROR_SUCCESS) {
                    utl_Status_format_error(status, "Invalid utf8 at position %zu: error %d", utf_check.count, utf_check.error);
                    return false;
                }
            }
#endif

            if(field->type == BYTES)
                utl_Message_setBytes(message, field, string);
            else
                utl_Message_setString(message, field, string);
            break;
        }
        case TLOBJECT: {
            if(!check_not_eof(buf, status, 4))
                return false;
            const uint32_t tl_id = utl_decode_uint32(buf);
            utl_MessageDef* new_def = utl_DefPool_getMessage(def_pool, tl_id);
            if (!new_def) {
                utl_Status_set_error(status, "Unknown object id");
                return false;
            }

#if UTL_STRICT_TYPES
            const utl_TypeDef* type = field->sub.type_def;
            if (type && new_def->type != type) {
                utl_Status_set_error(status, "Invalid object id");
                return false;
            }
#endif

            utl_Message* new_message = utl_Message_new(new_def);
            utl_Status tmp_status = { .ok = true };
            buf->pos += utl_decode(new_message, def_pool, buf->data + buf->pos, buf->size - buf->pos, &tmp_status);
            if(!tmp_status.ok) {
                utl_Message_free(new_message);
                if (status)
                    *status = tmp_status;
                return false;
            }
            utl_Message_setMessage(message, field, new_message);
            break;
        }
        case VECTOR: {
            if(!check_not_eof(buf, status, 8))
                return false;
            if(utl_decode_uint32(buf) != VECTOR_CONSTR) {
                utl_Status_set_error(status, "Expected vector id");
                return false;
            }
            const int32_t size = utl_decode_int32(buf);
            if(!check_vector_size(size, field->sub.vector_def, buf, status))
                return false;
            utl_Vector* vector = utl_Vector_new(field->sub.vector_def, size);
            if(!utl_decode_vector(vector, def_pool, field->sub.vector_def, buf, size, status)) {
                utl_Vector_free(vector);
                return false;
            }
            utl_Message_setVector(message, field, vector);
            break;
        }
        case STATIC_FIELDS_END:
        case ALL_FIELDS_END: {
            if(status) {
                status->ok = false;
                snprintf(status->message, UTL_STATUS_MAX_MESSAGE_SIZE, "Internal error: tried to serialize field type %d", field->type);
            }
            return false;
        }
    }

    return true;
}

int32_t utl_decode(utl_Message* out_message, utl_DefPool* def_pool, uint8_t* buf, const int32_t size, utl_Status* status) {
    if (status)
        status->ok = true;

    utl_DecodeBuf buffer = {
        .data = buf,
        .pos = 0,
        .size = size,
    };

    const utl_MessageDef def = *out_message->message_def;

    if(def.fully_static) {
        const uint8_t* src = utl_DecodeBuf_read(&buffer, (int32_t)def.size);
        if(src == NULL) {
            utl_Status_set_error(status, "Unexpected end of buffer");
            return 0;
        }
        memcpy(out_message->data, src, def.size);
        return (int32_t)def.size;
    }

    const utl_FieldDef* fields = def.fields;
    for(int i = 0; i < def.fields_num; i++) {
        utl_FieldDef field = fields[i];
        if(!utl_decode_field(out_message, def_pool, &field, &buffer, status))
            return 0;
    }

    return buffer.pos;
}