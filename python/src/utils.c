#include "utils.h"

#include "string_pool.h"

static inline int strncmp_l(const char* s1, const size_t l1, const char* s2) {
    size_t i = 0;
    for(; i < l1 && s2[i]; ++i)
        if(s1[i] != s2[i])
            return (unsigned char)s1[i] - (unsigned char)s2[i];

    if(i < l1 && !s2[i])
        return (unsigned char)s1[i];

    if(i == l1 && s2[i])
        return -(unsigned char)s2[i];

    return 0;
}

int binary_search_str(char** arr, const int arr_length, const char* key, const int key_length) {
    int hi = arr_length -1;
    int lo = 0;

    while(lo <= hi) {
        const int mid = (hi - lo) / 2 + lo;
        const char* el = arr[mid];
        const int cmp_res = strncmp_l(key, key_length, el);
        if(cmp_res > 0)
            lo = mid + 1;
        else if(cmp_res < 0)
            hi = mid - 1;
        else
            return mid;
    }

    return -1;
}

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
