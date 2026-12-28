#include "ro.h"

#include <stdio.h>
#include <string.h>

#include "encoder.h"
#include "constants.h"

#if defined(UTL_HAVE_SIMDUTF) && UTL_ENABLE_UTF_CHECKING
#include "simdutf_c.h"
#endif

static bool skip_bytes(utl_DecodeBuf* buffer, const utl_FieldType field_type, utl_Status* status) {
    const int32_t remaining = buffer->size - buffer->pos;
    if (remaining < 4) {
        utl_Status_set_error(status, "Unexpected end of buffer");
        return false;
    }

    const utl_BytesHeader header = utl_bytes_header(buffer->data + buffer->pos);
    const int32_t total = (int32_t)header.header + (int32_t)header.count + header.padding;
    if (remaining < total) {
        utl_Status_set_error(status, "Unexpected end of buffer");
        return false;
    }

#if defined(UTL_HAVE_SIMDUTF) && UTL_ENABLE_UTF_CHECKING
    if(field_type == STRING) {
        const simdutf_result utf_check = simdutf_validate_utf8_with_errors((char*)(buffer->data + buffer->pos + header.header), header.count);
        if(utf_check.error != SIMDUTF_ERROR_SUCCESS) {
            utl_Status_format_error(status, "Invalid utf8 at position %zu: error %d", utf_check.count, utf_check.error);
            return false;
        }
    }
#endif

    buffer->pos += total;

    return true;
}

static bool skip_tlobject(utl_DecodeBuf* buffer, utl_DefPool* def_pool, utl_TypeDef* type, utl_Status* status) {
    const uint8_t* ptr = utl_DecodeBuf_read_with_oef_check(buffer, 4);
    if (!ptr) {
        utl_Status_set_error(status, "Unexpected end of buffer");
        return false;
    }

    uint32_t tl_id;
    memcpy(&tl_id, ptr, sizeof(tl_id));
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

    if(!utl_RoMessage_get_positions(new_def, def_pool, buffer, NULL, status))
        return false;

    return true;
}

static bool skip_vector(utl_DecodeBuf* buffer, utl_DefPool* def_pool, utl_MessageDefVector* vector_def, utl_Status* status) {
    const uint8_t* ptr = utl_DecodeBuf_read_with_oef_check(buffer, 8);
    if (!ptr) {
        utl_Status_set_error(status, "Unexpected end of buffer");
        return false;
    }

    uint32_t constr;
    int32_t size;
    memcpy(&constr, ptr, sizeof(constr));
    memcpy(&size, ptr + 4, sizeof(size));
    if (constr != VECTOR_CONSTR) {
        utl_Status_set_error(status, "Expected vector id");
        return false;
    }
    if (!utl_RoVector_get_positions(vector_def, def_pool, buffer, size, NULL, status))
        return false;

    return true;
}

static bool skip_value(utl_DecodeBuf* buffer, utl_DefPool* def_pool, const utl_FieldDef* field, uint32_t* flags, utl_Status* status) {
    switch (field->type) {
        case FLAGS: {
            const uint8_t* ptr = utl_DecodeBuf_read_with_oef_check(buffer, 4);
            if (!ptr)
                return false;
            if (flags)
                memcpy(flags, ptr, sizeof(*flags));
            return true;
        }

        case INT32:
        case FULL_BOOL:
            return utl_DecodeBuf_read_with_oef_check(buffer, 4) != NULL;
        case INT64:
        case DOUBLE:
            return utl_DecodeBuf_read_with_oef_check(buffer, 8) != NULL;
        case INT128:
            return utl_DecodeBuf_read_with_oef_check(buffer, 16) != NULL;
        case INT256:
            return utl_DecodeBuf_read_with_oef_check(buffer, 32) != NULL;
        case BIT_BOOL:
            return true;
        case BYTES:
        case STRING:
            return skip_bytes(buffer, field->type, status);
        case TLOBJECT:
            return skip_tlobject(buffer, def_pool, field->sub.type_def, status);
        case VECTOR:
            return skip_vector(buffer, def_pool, field->sub.vector_def, status);

        case STATIC_FIELDS_END:
        case ALL_FIELDS_END:
        default: {
            utl_Status_format_error(status, "Reached unreachable branch at " __FILE__ ":%d", __LINE__);
            return false;
        }
    }
}

bool utl_RoVector_get_positions(utl_MessageDefVector* def, utl_DefPool* def_pool, utl_DecodeBuf* buffer, int32_t elements_count, int32_t* positions, utl_Status* status) {
    const int32_t buffer_start = buffer->pos;

    if (def->type < STATIC_FIELDS_END) {
        if (elements_count < 0) {
            utl_Status_set_error(status, "Invalid vector size");
            return false;
        }

        const int64_t total_size = (int64_t)elements_count * def->element_size;
        if (total_size > buffer->size - buffer->pos) {
            utl_Status_set_error(status, "Unexpected end of buffer");
            return false;
        }

        if (positions) {
            for (int32_t i = 0; i < elements_count; i++)
                positions[i] = def->element_size * i;
        }

        buffer->pos += (int32_t)total_size;
        return true;
    }

    for(int32_t i = 0; i < elements_count; i++) {
        if(positions)
            positions[i] = buffer->pos - buffer_start;

        if (!skip_value(buffer, def_pool, (const utl_FieldDef*)def, NULL, status)) {
            if(status && status->ok)
                utl_Status_set_error(status, "Unexpected end of buffer");
            return false;
        }
    }

    return true;
}

bool utl_RoMessage_get_positions(utl_MessageDef* def, utl_DefPool* def_pool, utl_DecodeBuf* buffer, int32_t* positions, utl_Status* status) {
    if (def->fully_static) {
        if (!utl_DecodeBuf_read_with_oef_check(buffer, (int32_t)def->size)) {
            utl_Status_set_error(status, "Unexpected end of buffer");
            return false;
        }

        if (positions) {
            for (int i = 0; i < def->fields_num; i++)
                positions[i] = def->fields[i].offset;
        }

        return true;
    }

    const int32_t buffer_start = buffer->pos;
    uint32_t flags_fields[4] = {0};
    size_t flags_num = 0;

    for (int i = 0; i < def->fields_num; i++) {
        const utl_FieldDef* field = def->fields + i;
        uint32_t flags = 0;

        if (field->flag_num && field->type != FLAGS) {
            const uint8_t flag_bit = field->flag_info;
            const uint32_t flags_value = flags_fields[field->flag_num - 1];
            const bool field_present = (flags_value & (1 << flag_bit)) != 0;
            if (field->type == BIT_BOOL && positions != NULL)
                positions[i] = -1;
            if (!field_present) {
                if (positions != NULL)
                    positions[i] = -1;
                continue;
            }
        }

        if (positions != NULL)
            positions[i] = buffer->pos - buffer_start;

        if (!skip_value(buffer, def_pool, field, field->type == FLAGS ? &flags : NULL, status)) {
            if(status && status->ok)
                utl_Status_set_error(status, "Unexpected end of buffer");
            return false;
        }
        if (field->type == FLAGS)
            flags_fields[flags_num++] = flags;
    }

    return true;
}