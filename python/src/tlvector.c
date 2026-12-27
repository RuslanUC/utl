#include "pyutl.h"
#include "tlvector.h"
#include "builtins.h"

#include <encoder.h>

#include "tlobject.h"
#include "constants.h"
#include "py_def_pool.h"
#include "utils.h"

static inline bool utl_tlvector_internal_is_bool(const Py_TLVector* self) {
    return (self->readonly ? self->ro_vector->message_def->type : self->vector->message_def->type) == FULL_BOOL;
}

PyObject* pyutl_tlvector_wrap(utl_VectorHeader* vector, const bool readonly, PyObject* bytes, PyTypeObject* cls) {
    if(vector->userdata != NULL) {
        Py_INCREF(vector->userdata);
        return vector->userdata;
    }

    Py_TLVector* result = (Py_TLVector*)cls->tp_alloc(cls, 0);
    if(result == NULL)
        return NULL;

    if(readonly) {
        utl_RoVector* ro_vector = (utl_RoVector*)vector;
        Py_TLVector_init_message_ro(result, ro_vector);
        assert(bytes != NULL);
        result->out_refs[ro_vector->elements_count] = bytes;
        Py_INCREF(bytes);
    } else {
        Py_TLVector_init_message(result, (utl_Vector*)vector);
    }

    return (PyObject*)result;
}

void Py_TLVector_cache_refs(Py_TLVector* self) {
    if(self->readonly)
        return;

    PyTypeObject* tlvector_type = Py_TYPE(self);
    utl_Vector* vector = self->vector;
    const utl_MessageDefVector def = *vector->message_def;
    if(def.type != TLOBJECT && def.type != VECTOR)
        return;

    const int32_t size = utl_Vector_size(vector);
    for(int32_t i = 0; i < size; ++i) {
        if(self->out_refs[i] != NULL)
            continue;

        if(def.type == TLOBJECT) {
            utl_Message* message = utl_Vector_getMessage(vector, i);
            if(message == NULL || message->userdata == NULL)
                continue;

            Py_INCREF(message->userdata);
            self->out_refs[i] = message->userdata;
        } else {
            utl_Vector* inner = utl_Vector_getVector(vector, i);
            if(inner == NULL)
                continue;

            PyObject* wrapper = pyutl_tlvector_wrap((utl_VectorHeader*)inner, false, NULL, tlvector_type);
            if(wrapper == NULL)
                continue;

            self->out_refs[i] = wrapper;
            Py_TLVector_cache_refs((Py_TLVector*)wrapper);
        }
    }
}

#define PYUTL_TLVECTOR_GET(SELF, NAME, ...) \
    ((SELF)->readonly ? utl_RoVector_##NAME((SELF)->ro_vector, __VA_ARGS__) : utl_Vector_##NAME((SELF)->vector, __VA_ARGS__))

static PyObject* Py_TLVector_getitem_impl(const Py_TLVector* self, const int32_t index) {
    switch (self->vector->message_def->type) {
        case FLAGS:
        case INT32: {
            return PyLong_FromLong(PYUTL_TLVECTOR_GET(self, getInt32, index));
        }
        case INT64: {
            return PyLong_FromLongLong(PYUTL_TLVECTOR_GET(self, getInt64, index));
        }
        case INT128: {
            const utl_Int128 value = PYUTL_TLVECTOR_GET(self, getInt128, index);
            return pyutl_long_from_bytes((uint8_t*)value.value, 16);
        }
        case INT256: {
            const utl_Int256 value = PYUTL_TLVECTOR_GET(self, getInt256, index);
            return pyutl_long_from_bytes((uint8_t*)value.value, 32);
        }
        case DOUBLE: {
            return PyFloat_FromDouble(PYUTL_TLVECTOR_GET(self, getDouble, index));
        }
        case FULL_BOOL:
        case BIT_BOOL: {
            const bool res = PYUTL_TLVECTOR_GET(self, getBool, index);
            if(res)
                Py_RETURN_TRUE;
            Py_RETURN_FALSE;
        }
        case BYTES: {
            const utl_StringView bytes = PYUTL_TLVECTOR_GET(self, getBytes, index);
            return PyBytes_FromStringAndSize(bytes.data, (ssize_t)bytes.size);
        }
        case STRING: {
            const utl_StringView bytes = PYUTL_TLVECTOR_GET(self, getString, index);
            return PyUnicode_FromStringAndSize(bytes.data, (ssize_t)bytes.size);
        }
        case TLOBJECT: {
            utl_MessageHeader* message = self->readonly
                ? (utl_MessageHeader*)utl_RoVector_getMessage(self->ro_vector, index)
                : (utl_MessageHeader*)utl_Vector_getMessage(self->vector, index);
            PyObject* ro_bytes = self->readonly ? self->out_refs[self->ro_vector->elements_count] : NULL;
            return pyutl_tlobject_wrap(message, self->readonly, ro_bytes, Py_TYPE(self));
        }
        case VECTOR: {
            utl_VectorHeader* vector = self->readonly
                ? (utl_VectorHeader*)utl_RoVector_getVector(self->ro_vector, index)
                : (utl_VectorHeader*)utl_Vector_getVector(self->vector, index);
            PyObject* ro_bytes = self->readonly ? self->out_refs[self->ro_vector->elements_count] : NULL;
            return pyutl_tlvector_wrap(vector, self->readonly, ro_bytes, Py_TYPE(self));
        }

        case STATIC_FIELDS_END:
        case ALL_FIELDS_END: return NULL;
    }

    return NULL;
}

PyObject* Py_TLVector_getitem(const Py_TLVector* self, const int32_t index) {
    const bool is_bool = utl_tlvector_internal_is_bool(self);

    if(!is_bool && self->out_refs[index] != NULL) {
        PyObject* obj = self->out_refs[index];
        Py_INCREF(obj);
        return obj;
    }

    PyObject* result_obj = Py_TLVector_getitem_impl(self, index);
    if(result_obj != NULL) {
        if(!is_bool) {
            Py_INCREF(result_obj);
            self->out_refs[index] = result_obj;
        }
        return result_obj;
    }

    Py_RETURN_NONE;
}

bool Py_TLVector_item_set(PyTypeObject* cls, utl_Vector* vector, PyObject* item, const int32_t index) {
    switch (vector->message_def->type) {
        case FLAGS:
        case INT32: {
            if(!PyLong_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"int\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            int overflow = 0;
            const long long value = PyLong_AsLongLongAndOverflow(item, &overflow);
            if(value == -1 && PyErr_Occurred())
                return false;
            if(overflow != 0 || value > INT32_MAX || value < INT32_MIN) {
                PyErr_SetString(PyExc_TypeError, "number size exceeds 32 bits");
                return false;
            }
            index >= 0 ? utl_Vector_setInt32(vector, index, (int32_t)value) : utl_Vector_appendInt32(vector, (int32_t)value);
            return true;
        }
        case INT64: {
            if(!PyLong_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"int\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            const long long value = PyLong_AsLongLong(item);
            if(value == -1 && PyErr_Occurred())
                return false;
            index >= 0 ? utl_Vector_setInt64(vector, index, (int64_t)value) : utl_Vector_appendInt64(vector, (int64_t)value);
            return true;
        }
        case INT128: {
            if(!PyLong_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"int\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            utl_Int128 result;
            if(pyutl_long_as_bytes(item, (uint8_t*)result.value, 16) < 0)
                return false;
            index >= 0 ? utl_Vector_setInt128(vector, index, result) : utl_Vector_appendInt128(vector, result);
            return true;
        }
        case INT256: {
            if(!PyLong_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"int\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            utl_Int256 result;
            if(pyutl_long_as_bytes(item, (uint8_t*)result.value, 32) < 0)
                return false;
            index >= 0 ? utl_Vector_setInt256(vector, index, result) : utl_Vector_appendInt256(vector, result);
            return true;
        }
        case DOUBLE: {
            if(!PyFloat_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"float\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            const double value = PyFloat_AsDouble(item);
            index >= 0 ? utl_Vector_setDouble(vector, index, value) : utl_Vector_appendDouble(vector, value);
            return true;
        }
        case FULL_BOOL:
        case BIT_BOOL: {
            if(!PyBool_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"bool\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            index >= 0 ? utl_Vector_setBool(vector, index, item == Py_True) : utl_Vector_appendBool(vector, item == Py_True);
            return true;
        }
        case BYTES: {
            if(!PyBytes_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"bytes\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            char* buf;
            ssize_t len;
            if(PyBytes_AsStringAndSize(item, &buf, &len)) {
                return false;
            }
            if(len > UTL_MAX_STRING_LENGTH) {
                PyErr_Format(PyExc_ValueError, "bytes object is too big, maximum allowed length is %zu", UTL_MAX_STRING_LENGTH);
                return false;
            }
            const utl_StringView bytes = {.size = len, .data = buf};
            index >= 0 ? utl_Vector_setBytes(vector, index, bytes) : utl_Vector_appendBytes(vector, bytes);
            return true;
        }
        case STRING: {
            if(!PyUnicode_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"str\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            ssize_t len;
            const char *buf = PyUnicode_AsUTF8AndSize(item, &len);
            if(!buf) {
                return false;
            }
            if(len > UTL_MAX_STRING_LENGTH) {
                PyErr_Format(PyExc_ValueError, "string object is too big, maximum allowed length is %zu", UTL_MAX_STRING_LENGTH);
                return false;
            }
            const utl_StringView bytes = {.size = len, .data = (char*)buf};
            index >= 0 ? utl_Vector_setString(vector, index, bytes) : utl_Vector_appendString(vector, bytes);
            return true;
        }
        case TLOBJECT: {
            const pyutl_ModuleState* state = PyType_GetModuleState(cls);
            if(!PyObject_TypeCheck(item, state->tlobject_type)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"TLObject\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            utl_Message* message = ((Py_TLObject*)item)->message;
            if(vector->message_def->sub.type_def != NULL && vector->message_def->sub.type_def != message->message_def->type) {
                PyErr_SetString(PyExc_TypeError, "expected object of type \"TLObject\" (TODO: show exact type)");
                return false;
            }
            if(((Py_TLObject*)item)->readonly) {
                PyErr_SetString(PyExc_TypeError, "setting read-only object in regular object is not allowed");
                return false;
            }

            if(index >= 0) {
                utl_Message* old = utl_Vector_getMessage(vector, index);
                // TODO: do a decref if userdata is not null?
                if(old != NULL && old->userdata == NULL) {
                    pyutl_internal_tlobject_free_recursive((utl_MessageHeader*)old, false);
                }
                utl_Vector_setMessage(vector, index, message);
            } else {
                utl_Vector_appendMessage(vector, message);
            }

            return true;
        }
        case VECTOR: {
            if(!PyList_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"list\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }

            const ssize_t len_ssize = PyList_Size(item);
            if(len_ssize > INT32_MAX || len_ssize < INT32_MIN) {
                PyErr_SetString(PyExc_TypeError, "invalid index, expected 32-bit number");
                return false;
            }

            const int32_t len = (int32_t)len_ssize;
            utl_Vector* new_vector = utl_Vector_new(vector->message_def->sub.vector_def, len);

            for(int32_t i = 0; i < len; i++) {
                if(!Py_TLVector_item_set(cls, new_vector, PyList_GetItem(item, i), -1)) {
                    pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)new_vector, false);
                    return false;
                }
            }

            if(index >= 0) {
                utl_Vector* old = utl_Vector_getVector(vector, index);
                // TODO: do a decref if userdata is not null?
                if(old != NULL && old->userdata == NULL) {
                    pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)old, false);
                }
                utl_Vector_setVector(vector, index, new_vector);
            } else {
                utl_Vector_appendVector(vector, new_vector);
            }

            return true;
        }

        case STATIC_FIELDS_END:
        case ALL_FIELDS_END: return false;
    }

    return false;
}

void pyutl_internal_tlvector_free_recursive(utl_VectorHeader* obj, const bool is_readonly) {
    if(obj == NULL || obj->userdata != NULL)
        return;

    const utl_FieldType def_type = obj->message_def->type;
    if(is_readonly) {
        utl_RoVector* tlvec = (utl_RoVector*)obj;
        const int32_t size = utl_RoVector_size(tlvec);
        if(def_type == TLOBJECT) {
            for(int32_t i = 0; i < size; ++i) {
                pyutl_internal_tlobject_free_recursive((utl_MessageHeader*)utl_RoVector_getMessage(tlvec, i), true);
            }
        } else if(def_type == VECTOR) {
            for(int32_t i = 0; i < size; ++i) {
                pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)utl_RoVector_getVector(tlvec, i), true);
            }
        }
        utl_RoVector_free(tlvec);
    } else {
        utl_Vector* tlvec = (utl_Vector*)obj;
        const int32_t size = utl_Vector_size(tlvec);
        if(def_type == TLOBJECT) {
            for(int32_t i = 0; i < size; ++i) {
                pyutl_internal_tlobject_free_recursive((utl_MessageHeader*)utl_Vector_getMessage(tlvec, i), false);
            }
        } else if(def_type == VECTOR) {
            for(int32_t i = 0; i < size; ++i) {
                pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)utl_Vector_getVector(tlvec, i), false);
            }
        }
        utl_Vector_free(tlvec);
    }
}

static void Py_TLVector_dealloc(Py_TLVector* self) {
    const bool is_readonly = self->readonly;
    const bool is_bool = utl_tlvector_internal_is_bool(self);

    if(!is_bool) {
        const utl_FieldType def_type = self->vector_hdr->message_def->type;
        const int32_t fields_count = is_readonly ? self->ro_vector->elements_count : self->vector->size;

        for(int32_t i = 0; i < fields_count + is_readonly; ++i) {
            Py_XDECREF(self->out_refs[i]);

            if(self->out_refs[i] == NULL) {
                if(def_type == TLOBJECT) {
                    utl_MessageHeader* hdr = is_readonly
                                                 ? (utl_MessageHeader*)utl_RoVector_getMessage(self->ro_vector, i)
                                                 : (utl_MessageHeader*)utl_Vector_getMessage(self->vector, i);
                    pyutl_internal_tlobject_free_recursive(hdr, is_readonly);
                } else if(def_type == VECTOR) {
                    utl_VectorHeader* hdr = is_readonly
                                                 ? (utl_VectorHeader*)utl_RoVector_getVector(self->ro_vector, i)
                                                 : (utl_VectorHeader*)utl_Vector_getVector(self->vector, i);
                    pyutl_internal_tlvector_free_recursive(hdr, is_readonly);
                }
            }
        }
    }

    self->vector_hdr->userdata = NULL;

    if(is_readonly) {
        utl_RoVector_free(self->ro_vector);
    } else {
        utl_Vector_free(self->vector);
    }

    if(!is_bool)
        PyMem_Free(self->out_refs);
    ((PyObject*)self)->ob_type->tp_free(self);
}

void Py_TLVector_init_message(Py_TLVector* self, utl_Vector* vector) {
    self->readonly = 0;
    self->vector = vector;
    vector->userdata = self;

    if(utl_tlvector_internal_is_bool(self)) {
        self->out_refs = NULL;
        self->refs_capacity = 0;
    } else {
        const int32_t refs_capacity = utl_Vector_capacity(vector) + 1;
        self->out_refs = PyMem_Calloc(refs_capacity, sizeof(void*));
        self->refs_capacity = (int32_t)refs_capacity;
    }
}

void Py_TLVector_init_message_ro(Py_TLVector* self, utl_RoVector* vector) {
    self->readonly = 1;
    self->ro_vector = vector;
    vector->userdata = self;

    if(utl_tlvector_internal_is_bool(self)) {
        self->out_refs = NULL;
        self->refs_capacity = 0;
    } else {
        const size_t vec_size = utl_RoVector_size(vector);
        self->out_refs = PyMem_Calloc(vec_size + 1, sizeof(void*));
        self->refs_capacity = (int32_t)(vec_size + 1);
    }
}

static PyObject* Py_TLVector_new(PyTypeObject* Py_UNUSED(cls), PyObject* Py_UNUSED(args), PyObject* Py_UNUSED(kwargs)) {
    PyErr_SetString(PyExc_RuntimeError, "Type TLVector cannot be created directly.");

    return NULL;
}

static PyObject* Py_TLVector_sq_item(const Py_TLVector* self, const ssize_t index_ssize) {
    if(index_ssize > INT32_MAX || index_ssize < INT32_MIN) {
        PyErr_SetString(PyExc_IndexError, "invalid index, expected 32-bit number");
        return NULL;
    }

    const int32_t index = (int32_t)index_ssize;
    const int32_t vector_size = self->readonly ? utl_RoVector_size(self->ro_vector) : utl_Vector_size(self->vector);
    if(index < 0 || index >= vector_size) {
        PyErr_SetString(PyExc_IndexError, "vector index out of range");
        return NULL;
    }

    return Py_TLVector_getitem(self, index);
}

static void Py_TLVector_remove_at_index(const Py_TLVector* self, const int32_t index, const bool self_is_bool) {
    const PyObject* old_ref = self_is_bool ? NULL : self->out_refs[index];

    utl_Message* old_message = NULL;
    utl_Vector* old_vector = NULL;
    if(old_ref == NULL) {
        if(self->vector->message_def->type == TLOBJECT)
            old_message = utl_Vector_getMessage(self->vector, index);
        else if(self->vector->message_def->type == VECTOR)
            old_vector = utl_Vector_getVector(self->vector, index);
    }

    utl_Vector_remove(self->vector, index);

    if(!self_is_bool) {
        const int32_t new_size = utl_Vector_size(self->vector);
        memcpy(self->out_refs + index, self->out_refs + index + 1, (new_size - index) * sizeof(void*));
        self->out_refs[new_size] = NULL;
    }

    if(old_message != NULL)
        pyutl_internal_tlobject_free_recursive((utl_MessageHeader*)old_message, false);
    else if(old_vector != NULL)
        pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)old_vector, false);

    Py_XDECREF((PyObject*)old_ref);
}

static int Py_TLVector_sq_setitem(const Py_TLVector* self, const ssize_t index_ssize, PyObject* value) {
    if(self->readonly) {
        PyErr_SetString(PyExc_AttributeError, "Vector is read-only");
        return -1;
    }

    if(index_ssize > INT32_MAX || index_ssize < INT32_MIN) {
        PyErr_SetString(PyExc_IndexError, "invalid index, expected 32-bit number");
        return -1;
    }

    const int32_t index = (int32_t)index_ssize;
    const int32_t vector_size = utl_Vector_size(self->vector);
    if(index < 0 || index >= vector_size) {
        PyErr_SetString(PyExc_IndexError, "list index out of range");
        return -1;
    }

    const bool is_bool = utl_tlvector_internal_is_bool(self);

    if(value == NULL) {
        Py_TLVector_remove_at_index(self, index, is_bool);
        return 0;
    }

    if(!Py_TLVector_item_set(Py_TYPE(self), self->vector, value, index)) {
        return -1;
    }

    if(!is_bool) {
        Py_XDECREF(self->out_refs[index]);

        if(value != Py_True && value != Py_False) {
            self->out_refs[index] = value;
            Py_INCREF(value);
        } else {
            self->out_refs[index] = NULL;
        }
    }

    return 0;
}

static Py_ssize_t Py_TLVector_sq_length(const Py_TLVector* self) {
    return self->readonly ? utl_RoVector_size(self->ro_vector) : utl_Vector_size(self->vector);
}

static PyObject* Py_TLVector_repr(const Py_TLVector* self) {
    const int32_t size = self->readonly ? utl_RoVector_size(self->ro_vector) : utl_Vector_size(self->vector);
    const int32_t alloc_size = size * 8;

    utl_EncodeBuf repr_buf = {
        .data = malloc(alloc_size),
        .pos = 0,
        .size = alloc_size,
    };

    char* tmp = utl_EncodeBuf_alloc(&repr_buf, 1);
    *tmp = '[';

    for(int32_t i = 0; i < size; i++) {
        PyObject* value = Py_TLVector_getitem(self, i);
        pyutl_encodebuf_append_repr(&repr_buf, value, NULL, i >= size - 1);
        Py_XDECREF(value);
    }

    tmp = utl_EncodeBuf_alloc(&repr_buf, 1);
    *tmp = ']';

    PyObject* result = PyUnicode_FromStringAndSize(repr_buf.data, (ssize_t)repr_buf.pos);
    free(repr_buf.data);

    return result;
}

static PyObject* Py_TLVector_compare(const Py_TLVector* self, PyObject* other_, const int op) {
    if(op != Py_EQ && op != Py_NE) {
        return Py_NotImplemented;
    }

    if(!PyObject_TypeCheck(other_, Py_TYPE(self))) {
        return Py_False;
    }

    const Py_TLVector* other = (Py_TLVector*)other_;
    const bool this_ro = self->readonly;
    const bool other_ro = other->readonly;

    bool eq;
    if (this_ro != other_ro)
        eq = false;
    else
        eq = this_ro
                 ? utl_RoVector_equals(self->ro_vector, other->ro_vector)
                 : utl_Vector_equals(self->vector, other->vector);

    if(op == Py_NE)
        eq = !eq;

    if(eq)
        Py_RETURN_TRUE;
    Py_RETURN_FALSE;
}

static PyObject* Py_TLVector_iter(Py_TLVector* self) {
    const pyutl_ModuleState* state = PyType_GetModuleState(Py_TYPE(self));
    PyTypeObject* iter_type = state->tlvector_iter_type;

    Py_TLVectorIter* iter = (Py_TLVectorIter*)iter_type->tp_alloc(iter_type, 0);
    if(iter == NULL)
        return NULL;

    Py_INCREF(self);
    iter->vector = self;
    iter->index = 0;
    return (PyObject*)iter;
}

static PyObject* Py_TLVector_append(Py_TLVector* self, PyObject* args) {
    if(self->readonly) {
        PyErr_SetString(PyExc_AttributeError, "Vector is read-only");
        return NULL;
    }

    PyObject* obj;
    if (!PyArg_ParseTuple(args, "O", &obj)) {
        return NULL;
    }

    if(!Py_TLVector_item_set(Py_TYPE(self), self->vector, obj, -1)) {
        return NULL;
    }

    if(utl_tlvector_internal_is_bool(self))
        Py_RETURN_NONE;

    const ssize_t size = utl_Vector_size(self->vector);
    const ssize_t index = size - 1;

    if(size > self->refs_capacity) {
        const ssize_t refs_capacity = size * 2;
        PyObject** out_refs = PyMem_Realloc(self->out_refs, refs_capacity * sizeof(void*));
        if(out_refs == NULL) {
            utl_Vector_remove(self->vector, (int32_t)index);
            PyErr_NoMemory();
            return NULL;
        }

        memset(out_refs + self->refs_capacity, 0, (refs_capacity - self->refs_capacity) * sizeof(void*));
        self->out_refs = out_refs;
        self->refs_capacity = (int32_t)refs_capacity;
    }

    if(obj == Py_True || obj == Py_False || self->vector->message_def->type == VECTOR) {
        self->out_refs[index] = NULL;
    } else {
        self->out_refs[index] = obj;
        Py_INCREF(obj);
    }

    Py_RETURN_NONE;
}

static PyMethodDef Py_TLVector_methods[] = {
    {"append", (PyCFunction)Py_TLVector_append, METH_VARARGS, 0,},
    {NULL}
};

static PyType_Slot Py_TLVector_slots[] = {
    {Py_tp_dealloc, Py_TLVector_dealloc},
    {Py_tp_hash, PyObject_HashNotImplemented},
    {Py_tp_methods, Py_TLVector_methods},
    {Py_tp_new, Py_TLVector_new},
    {Py_sq_length, Py_TLVector_sq_length},
    {Py_sq_item, Py_TLVector_sq_item},
    {Py_sq_ass_item, Py_TLVector_sq_setitem},
    {Py_tp_repr, Py_TLVector_repr},
    {Py_tp_str, Py_TLVector_repr},
    {Py_tp_richcompare, Py_TLVector_compare},
    {Py_tp_iter, Py_TLVector_iter},
    {0, NULL}
};

PyType_Spec pyutl_TLVectorType_spec = {
    .name = "_pyutl.TLVector",
    .basicsize = sizeof(Py_TLVector),
    .itemsize = 0,
    .flags = Py_TPFLAGS_DEFAULT,
    .slots = Py_TLVector_slots,
};
