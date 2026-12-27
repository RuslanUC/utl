#pragma once

#include <Python.h>
#include "encoder.h"

int binary_search_str(char** arr, int arr_length, const char* key, int key_length);
void pyutl_encodebuf_append_repr(utl_EncodeBuf* repr_buf, PyObject* value, const utl_FieldDef* field, bool is_last);

static inline int pyutl_long_as_bytes(PyObject* obj, uint8_t* buf, const size_t size) {
#if PY_VERSION_HEX < 0x030D0000
    return _PyLong_AsByteArray((PyLongObject*)obj, buf, size, true, true);
#else
    return _PyLong_AsByteArray((PyLongObject*)obj, buf, size, true, true, true);
#endif
}

static inline PyObject* pyutl_long_from_bytes(const uint8_t* buf, const size_t size) {
    return _PyLong_FromByteArray(buf, size, true, true);
}

utl_StringView pyutl_type_name(utl_StringView namespace, utl_StringView name);
