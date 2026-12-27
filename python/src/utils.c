#include "utils.h"

#include "string_pool.h"

void pyutl_encodebuf_append_repr(utl_EncodeBuf* repr_buf, PyObject* value, const utl_FieldDef* field, const bool is_last) {
    char* tmp;

    if(field) {
        tmp = utl_EncodeBuf_alloc(repr_buf, field->name.size);
        memcpy(tmp, field->name.data, field->name.size);
        tmp = utl_EncodeBuf_alloc(repr_buf, 1);
        *tmp = '=';
    }

    PyObject* repr = PyObject_Repr(value);
    if(repr) {
        ssize_t len;
        const char *buf = PyUnicode_AsUTF8AndSize(repr, &len);
        if(buf) {
            tmp = utl_EncodeBuf_alloc(repr_buf, len);
            memcpy(tmp, buf, len);
        } else {
            Py_XDECREF(repr);
            repr = NULL;
        }
    }

    if(!repr) {
        tmp = utl_EncodeBuf_alloc(repr_buf, 6);
        tmp[0] = '<';
        tmp[1] = 'N';
        tmp[2] = 'U';
        tmp[3] = 'L';
        tmp[4] = 'L';
        tmp[5] = '>';
    }

    Py_XDECREF(repr);

    if(!is_last) {
        tmp = utl_EncodeBuf_alloc(repr_buf, 2);
        tmp[0] = ',';
        tmp[1] = ' ';
    }
}

utl_StringView pyutl_type_name(const utl_StringView namespace, const utl_StringView name) {
    const size_t ns_size = namespace.size ? namespace.size + 1 : 0;
    const size_t alloc_size = 7 + ns_size + name.size;
    utl_StringView result = utl_StringPool_alloc(alloc_size);
    if(!result.data)
        return result;

    memcpy(result.data, "_pyutl.", 7);
    if(namespace.size) {
        memcpy(result.data + 7, namespace.data, namespace.size);
        result.data[7 + namespace.size] = '.';
    }
    memcpy(result.data + 7 + ns_size, name.data, name.size);

    return result;
}
