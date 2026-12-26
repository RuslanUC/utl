#include "pyutl.h"
#include "tlobject.h"
#include "tlvector.h"
#include "encoder.h"
#include "decoder.h"
#include "constants.h"
#include "logging.h"
#include "py_def_pool.h"
#include "string_pool.h"


static PyObject* Py_TLObject_getitem_regular(Py_TLObject* self, const utl_FieldDef* field) {
    switch (field->type) {
        case FLAGS:
        case INT32: {
            const int32_t value = utl_Message_getInt32(self->message, field);
            _UTL_LOG("Get int32 field %d (%.*s) of object %p: %d", (int)field->num, (int)field->name.size, field->name.data, self, value);
            return PyLong_FromLong(value);
        }
        case INT64: {
            const int64_t value = utl_Message_getInt64(self->message, field);
            _UTL_LOG("Get int64 field %d (%.*s) of object %p: %ld", (int)field->num, (int)field->name.size, field->name.data, self, value);
            return PyLong_FromLongLong(value);
        }
        case INT128: {
            const utl_Int128 bytes = utl_Message_getInt128(self->message, field);
            _UTL_LOG("Get int128 field %d (%.*s) of object %p: %08lx%08lx", (int)field->num, (int)field->name.size, field->name.data, self,
                ((uint64_t*)bytes.value)[1], ((uint64_t*)bytes.value)[0]);
            return pyutl_long_from_bytes((uint8_t*)bytes.value, 16);
        }
        case INT256: {
            const utl_Int256 bytes = utl_Message_getInt256(self->message, field);
            _UTL_LOG("Get int256 field %d (%.*s) of object %p: %08lx%08lx%08lx%08lx", (int)field->num, (int)field->name.size, field->name.data, self,
                ((uint64_t*)bytes.value)[3], ((uint64_t*)bytes.value)[2], ((uint64_t*)bytes.value)[1], ((uint64_t*)bytes.value)[0]);
            return pyutl_long_from_bytes((uint8_t*)bytes.value, 32);
        }
        case DOUBLE: {
            const double value = utl_Message_getDouble(self->message, field);
            _UTL_LOG("Get double field %d (%.*s) of object %p: %f", (int)field->num, (int)field->name.size, field->name.data, self, value);
            return PyFloat_FromDouble(value);
        }
        case FULL_BOOL:
        case BIT_BOOL: {
            const bool value = utl_Message_getBool(self->message, field);
            _UTL_LOG("Get bool field %d (%.*s) of object %p: %d", (int)field->num, (int)field->name.size, field->name.data, self, value);
            if(value)
                Py_RETURN_TRUE;
            Py_RETURN_FALSE;
        }
        case BYTES: {
            const utl_StringView bytes = utl_Message_getBytes(self->message, field);
            _UTL_LOG("Get bytes field %d (%.*s) of object %p: <bytes of size %zu>", (int)field->num, (int)field->name.size, field->name.data, self, bytes.size);
            return PyBytes_FromStringAndSize(bytes.data, (ssize_t)bytes.size);
        }
        case STRING: {
            const utl_StringView bytes = utl_Message_getString(self->message, field);
            _UTL_LOG("Get string field %d (%.*s) of object %p: \"%.*s\"", (int)field->num, (int)field->name.size, field->name.data, self, (int)bytes.size, bytes.data);
            return PyUnicode_FromStringAndSize(bytes.data, (ssize_t)bytes.size);
        }
        case TLOBJECT: {
            utl_Message* message = utl_Message_getMessage(self->message, field);
            if(message->userdata != NULL) {
                Py_INCREF(message->userdata);
                return message->userdata;
            }

            const utl_MessageDef* message_def = message->message_def;

            pyutl_MessageDef* cached_def = Py_DefPool_get_or_create_cached_def(message_def, PyType_GetModule(Py_TYPE(self)));
            if(!cached_def)
                return NULL;

            PyObject* result_obj = cached_def->python_cls->tp_alloc(cached_def->python_cls, 0);
            Py_TLObject_init_message((Py_TLObject*)result_obj, NULL, message);

            _UTL_LOG("Get object field %d (%.*s) of object %p: %p", (int)field->num, (int)field->name.size, field->name.data, self, message);

            return result_obj;
        }
        case VECTOR: {
            utl_Vector* vector = utl_Message_getVector(self->message, field);
            if(vector->userdata != NULL) {
                Py_INCREF(vector->userdata);
                return vector->userdata;
            }

            const pyutl_ModuleState* state = PyType_GetModuleState(Py_TYPE(self));
            PyObject* result_obj = state->tlvector_type->tp_alloc(state->tlvector_type, 0);
            Py_TLVector_init_message((Py_TLVector*)result_obj, vector);

            _UTL_LOG("Get vector field %d (%.*s) of object %p: %p", (int)field->num, (int)field->name.size, field->name.data, self, vector);

            return result_obj;
        }

        case STATIC_FIELDS_END:
        case ALL_FIELDS_END: return NULL;
    }

    return NULL;
}

static PyObject* Py_TLObject_getitem_readonly(Py_TLObject* self, const utl_FieldDef* field) {
    switch (field->type) {
        case FLAGS:
        case INT32: {
            const int32_t value = utl_RoMessage_getInt32(self->ro_message, field);
            _UTL_LOG("Get int32 field %d (%.*s) of object %p: %d", (int)field->num, (int)field->name.size, field->name.data, self, value);
            return PyLong_FromLong(value);
        }
        case INT64: {
            const int64_t value = utl_RoMessage_getInt64(self->ro_message, field);
            _UTL_LOG("Get int64 field %d (%.*s) of object %p: %ld", (int)field->num, (int)field->name.size, field->name.data, self, value);
            return PyLong_FromLongLong(value);
        }
        case INT128: {
            const utl_Int128 bytes = utl_RoMessage_getInt128(self->ro_message, field);
            _UTL_LOG("Get int128 field %d (%.*s) of object %p: %08lx%08lx", (int)field->num, (int)field->name.size, field->name.data, self,
                ((uint64_t*)bytes.value)[1], ((uint64_t*)bytes.value)[0]);
            return pyutl_long_from_bytes((uint8_t*)bytes.value, 16);
        }
        case INT256: {
            const utl_Int256 bytes = utl_RoMessage_getInt256(self->ro_message, field);
            _UTL_LOG("Get int256 field %d (%.*s) of object %p: %08lx%08lx%08lx%08lx", (int)field->num, (int)field->name.size, field->name.data, self,
                ((uint64_t*)bytes.value)[3], ((uint64_t*)bytes.value)[2], ((uint64_t*)bytes.value)[1], ((uint64_t*)bytes.value)[0]);
            return pyutl_long_from_bytes((uint8_t*)bytes.value, 32);
        }
        case DOUBLE: {
            const double value = utl_RoMessage_getDouble(self->ro_message, field);
            _UTL_LOG("Get double field %d (%.*s) of object %p: %f", (int)field->num, (int)field->name.size, field->name.data, self, value);
            return PyFloat_FromDouble(value);
        }
        case FULL_BOOL:
        case BIT_BOOL: {
            const bool res = utl_RoMessage_getBool(self->ro_message, field);
            _UTL_LOG("Get bool field %d (%.*s) of object %p: %d", (int)field->num, (int)field->name.size, field->name.data, self, res);
            if(res)
                Py_RETURN_TRUE;
            Py_RETURN_FALSE;
        }
        case BYTES: {
            const utl_StringView bytes = utl_RoMessage_getBytes(self->ro_message, field);
            _UTL_LOG("Get bytes field %d (%.*s) of object %p: <bytes of size %zu>", (int)field->num, (int)field->name.size, field->name.data, self, bytes.size);
            return PyBytes_FromStringAndSize(bytes.data, (ssize_t)bytes.size);
        }
        case STRING: {
            const utl_StringView bytes = utl_RoMessage_getString(self->ro_message, field);
            _UTL_LOG("Get string field %d (%.*s) of object %p: \"%.*s\"", (int)field->num, (int)field->name.size, field->name.data, self, (int)bytes.size, bytes.data);
            return PyUnicode_FromStringAndSize(bytes.data, (ssize_t)bytes.size);
        }
        case TLOBJECT: {
            utl_RoMessage* message = utl_RoMessage_getMessage(self->ro_message, field);
            if(message->userdata != NULL) {
                Py_INCREF(message->userdata);
                return message->userdata;
            }

            const utl_MessageDef* message_def = message->message_def;

            pyutl_MessageDef* cached_def = Py_DefPool_get_or_create_cached_def(message_def, PyType_GetModule(Py_TYPE(self)));
            if(!cached_def)
                return NULL;

            PyObject* result_obj = cached_def->python_cls->tp_alloc(cached_def->python_cls, 0);
            Py_TLObject_init_message_ro((Py_TLObject*)result_obj, message);

            PyObject* bytes = self->out_refs[self->ro_message->message_def->fields_num];
            ((Py_TLObject*)result_obj)->out_refs[message_def->fields_num] = bytes;
            assert(bytes != NULL);
            Py_INCREF(bytes);

            _UTL_LOG("Get object field %d (%.*s) of object %p: %p", (int)field->num, (int)field->name.size, field->name.data, self, message);

            return result_obj;
        }
        case VECTOR: {
            utl_RoVector* vector = utl_RoMessage_getVector(self->ro_message, field);
            if(vector->userdata != NULL) {
                Py_INCREF(vector->userdata);
                return vector->userdata;
            }

            const pyutl_ModuleState* state = PyType_GetModuleState(Py_TYPE(self));
            PyObject* result_obj = state->tlvector_type->tp_alloc(state->tlvector_type, 0);
            Py_TLVector_init_message_ro((Py_TLVector*)result_obj, vector);

            PyObject* bytes = self->out_refs[self->ro_message->message_def->fields_num];
            ((Py_TLObject*)result_obj)->out_refs[vector->elements_count] = bytes;
            assert(bytes != NULL);
            Py_INCREF(bytes);

            _UTL_LOG("Get vector field %d (%.*s) of object %p: %p", (int)field->num, (int)field->name.size, field->name.data, self, vector);

            return result_obj;
        }

        case STATIC_FIELDS_END:
        case ALL_FIELDS_END: return NULL;
    }

    return NULL;
}

static PyObject* Py_TLObject_getitem(Py_TLObject* self, const utl_FieldDef* field) {
    if(self->out_refs[field->num] != NULL) {
        PyObject* obj = self->out_refs[field->num];
        _UTL_LOG("Found field %d (%.*s) in refs cache: %p", (int)field->num, (int)field->name.size, field->name.data, obj);
        Py_INCREF(obj);
        return obj;
    }

    PyObject* result_obj;
    if(self->readonly) {
        result_obj = Py_TLObject_getitem_readonly(self, field);
    } else {
        result_obj = Py_TLObject_getitem_regular(self, field);
    }

    if(result_obj != NULL) {
        Py_INCREF(result_obj);
        _UTL_LOG("Insert field %d (%.*s) in refs cache: %p", (int)field->num, (int)field->name.size, field->name.data, result_obj);
        self->out_refs[field->num] = result_obj;
        return result_obj;
    }

    Py_RETURN_NONE;
}

static bool Py_TLObject_setitem(Py_TLObject* self, const utl_FieldDef* field, PyObject* item) {
    switch (field->type) {
        case FLAGS:
        case INT32: {
            if(!PyLong_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"int\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            int overflow = 0;
            const long long num = PyLong_AsLongLongAndOverflow(item, &overflow);
            if(num == -1 && PyErr_Occurred())
                return false;
            if(overflow != 0 || num > INT32_MAX || num < INT32_MIN) {
                PyErr_SetString(PyExc_TypeError, "number size exceeds 32 bits");
                return false;
            }
            utl_Message_setInt32(self->message, field, (int32_t)num);
            _UTL_LOG("Set field %d (%.*s) of object %p to int32 %d", (int)field->num, (int)field->name.size, field->name.data, self, (int32_t)num);
            break;
        }
        case INT64: {
            if(!PyLong_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"int\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            const long long num = PyLong_AsLongLong(item);
            if(num == -1 && PyErr_Occurred())
                return false;
            utl_Message_setInt64(self->message, field, (int64_t)num);
            _UTL_LOG("Set field %d (%.*s) of object %p to int64 %lld", (int)field->num, (int)field->name.size, field->name.data, self, num);
            break;
        }
        case INT128: {
            if(!PyLong_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"int\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            const utl_Int128 bytes = {{0}};
            if(pyutl_long_as_bytes(item, (uint8_t*)bytes.value, 16) < 0)
                return false;
            utl_Message_setInt128(self->message, field, bytes);
            _UTL_LOG("Set field %d (%.*s) of object %p to int128 %08lx%08lx", (int)field->num, (int)field->name.size, field->name.data, self,
                ((uint64_t*)bytes.value)[1], ((uint64_t*)bytes.value)[0]);
            break;
        }
        case INT256: {
            if(!PyLong_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"int\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            const utl_Int256 bytes = {{0}};
            if(pyutl_long_as_bytes(item, (uint8_t*)bytes.value, 32) < 0)
                return false;
            utl_Message_setInt256(self->message, field, bytes);
            _UTL_LOG("Set field %d (%.*s) of object %p to int256 %08lx%08lx%08lx%08lx", (int)field->num, (int)field->name.size, field->name.data, self,
                ((uint64_t*)bytes.value)[3], ((uint64_t*)bytes.value)[2], ((uint64_t*)bytes.value)[1], ((uint64_t*)bytes.value)[0]);
            break;
        }
        case DOUBLE: {
            if(!PyFloat_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"float\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            utl_Message_setDouble(self->message, field, PyFloat_AsDouble(item));
            _UTL_LOG("Set field %d (%.*s) of object %p to double %f", (int)field->num, (int)field->name.size, field->name.data, self, PyFloat_AsDouble(item));
            break;
        }
        case FULL_BOOL:
        case BIT_BOOL: {
            if(!PyBool_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"bool\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            utl_Message_setBool(self->message, field, item == Py_True);
            _UTL_LOG("Set field %d (%.*s) of object %p to bool %d", (int)field->num, (int)field->name.size, field->name.data, self, item == Py_True);
            break;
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
            const utl_StringView bytes = {
                .size = len,
                .data = buf,
            };
            utl_Message_setBytes(self->message, field, bytes);
            _UTL_LOG("Set field %d (%.*s) of object %p to bytes of len %zu", (int)field->num, (int)field->name.size, field->name.data, self, len);
            break;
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
            const utl_StringView bytes = {
                .size = len,
                .data = (char*)buf,
            };
            utl_Message_setString(self->message, field, bytes);
            _UTL_LOG("Set field %d (%.*s) of object %p to string \"%.*s\"", (int)field->num, (int)field->name.size, field->name.data, self, (int)len, buf);
            break;
        }
        case TLOBJECT: {
            const pyutl_ModuleState* state = PyType_GetModuleState(Py_TYPE(self));
            if(!PyObject_TypeCheck(item, state->tlobject_type)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"TLObject\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }
            utl_Message* message = ((Py_TLObject*)item)->message;
            if(field->sub.type_def != NULL && field->sub.type_def != message->message_def->type) {
                PyErr_SetString(PyExc_TypeError, "expected object of type \"TLObject\" (TODO: show exact type)");
                return false;
            }
            if(((Py_TLObject*)item)->readonly) {
                PyErr_SetString(PyExc_TypeError, "setting read-only object in regular object is not allowed");
                return false;
            }

            utl_Message* old = utl_Message_swapMessage(self->message, field, message);
            // TODO: do a decref if userdata is not null?
            if(old != NULL && old->userdata == NULL) {
                pyutl_internal_tlobject_free_recursive((utl_MessageHeader*)old, false);
            }

            _UTL_LOG("Set field %d (%.*s) of object %p to object %p", (int)field->num, (int)field->name.size, field->name.data, self, message);
            break;
        }
        case VECTOR: {
            if(!PyList_Check(item)) {
                PyErr_Format(PyExc_TypeError, "expected object of type \"list\", got \"%s\"", Py_TYPE(item)->tp_name);
                return false;
            }

            const ssize_t len_ssize = PyList_Size(item);
            if(len_ssize >= INT32_MAX) {
                PyErr_SetString(PyExc_ValueError, "number of vector elements must fit in int32 number");
                return false;
            }

            utl_MessageDefVector* def = field->sub.vector_def;
            const pyutl_ModuleState* state = PyType_GetModuleState(Py_TYPE(self));

            const int32_t len = (int32_t)len_ssize;
            utl_Vector* vector = utl_Vector_new(def, len);
            for(ssize_t i = 0; i < len; i++) {
                if(!Py_TLVector_item_set(state->tlvector_type, vector, PyList_GetItem(item, i), -1)) {
                    pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)vector, false);
                    return false;
                }
            }

            PyObject* result_obj = state->tlvector_type->tp_alloc(state->tlvector_type, 0);
            Py_TLVector* result_vec = (Py_TLVector*)result_obj;
            Py_TLVector_init_message(result_vec, vector);

            if(def->type == TLOBJECT) {
                for(int32_t i = 0; i < len; i++) {
                    const utl_Message* vec_item = utl_Vector_getMessage(vector, i);
                    if(vec_item != NULL) {
                        Py_XINCREF(vec_item->userdata);
                        result_vec->out_refs[i] = vec_item->userdata;
                    }
                }
            } else if(def->type == VECTOR) {
                for(int32_t i = 0; i < len; i++) {
                    const utl_Vector* vec_item = utl_Vector_getVector(vector, i);
                    if(vec_item != NULL) {
                        Py_XINCREF(vec_item->userdata);
                        result_vec->out_refs[i] = vec_item->userdata;
                    }
                }
            }

            utl_Vector* old = utl_Message_swapVector(self->message, field, vector);
            // TODO: do a decref if userdata is not null?
            if(old != NULL && old->userdata == NULL) {
                pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)old, false);
            }

            _UTL_LOG("Set field %d (%.*s) of object %p to vector %p", (int)field->num, (int)field->name.size, field->name.data, self, vector);

            item = result_obj;
            break;
        }

        case STATIC_FIELDS_END:
        case ALL_FIELDS_END: return false;
    }

    if(item == Py_True || item == Py_False)
        return true;

    PyObject* old_ref = self->out_refs[field->num];

    if(item == Py_None) {
        self->out_refs[field->num] = NULL;
    } else {
        self->out_refs[field->num] = item;
        if(field->type != VECTOR)
            // Vectors are only accepted as lists.
            // New pyutl.Vector object is always created when list is assigned to vector field.
            // So doing incref here is leaking memory.
            Py_INCREF(item);
    }

    Py_XDECREF(old_ref);

    return true;
}

void pyutl_internal_tlobject_free_recursive(utl_MessageHeader* obj, const bool is_readonly) {
    if(obj == NULL || obj->userdata != NULL)
        return;

    const utl_MessageDef* def = obj->message_def;
    const uint16_t obj_fields_num = def->objects_num;
    const uint16_t vec_fields_num = def->vectors_num;
    utl_FieldDef** obj_fields = def->object_fields;
    utl_FieldDef** vec_fields = def->vector_fields;

    if(is_readonly) {
        utl_RoMessage* tlobj = (utl_RoMessage*)obj;
        for(uint16_t i = 0; i < obj_fields_num; ++i)
            pyutl_internal_tlobject_free_recursive((utl_MessageHeader*)utl_RoMessage_getMessage(tlobj, obj_fields[i]), true);
        for(uint16_t i = 0; i < vec_fields_num; ++i)
            pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)utl_RoMessage_getVector(tlobj, vec_fields[i]), true);
        utl_RoMessage_free(tlobj);
    } else {
        utl_Message* tlobj = (utl_Message*)obj;
        for(uint16_t i = 0; i < obj_fields_num; ++i)
            pyutl_internal_tlobject_free_recursive((utl_MessageHeader*)utl_Message_getMessage(tlobj, obj_fields[i]), false);
        for(uint16_t i = 0; i < vec_fields_num; ++i)
            pyutl_internal_tlvector_free_recursive((utl_VectorHeader*)utl_Message_getVector(tlobj, vec_fields[i]), false);
        utl_Message_free(tlobj);
    }
}

static void Py_TLObject_dealloc(Py_TLObject* self) {
    if(self->message == NULL) {
        ((PyObject*)self)->ob_type->tp_free(self);
        return;
    }

    const utl_MessageDef* def = self->message_hdr->message_def;
    const size_t fields_count = def->fields_num;
    const bool is_readonly = self->readonly;

    for (size_t i = 0; i < fields_count + is_readonly; ++i) {
        Py_XDECREF(self->out_refs[i]);

        if(i < fields_count && self->out_refs[i] == NULL) {
            const utl_FieldDef* field = def->fields +i;
            if(field->type == TLOBJECT) {
                utl_MessageHeader* hdr = is_readonly
                                             ? (utl_MessageHeader*)utl_RoMessage_getMessage(self->ro_message, field)
                                             : (utl_MessageHeader*)utl_Message_getMessage(self->message, field);
                pyutl_internal_tlobject_free_recursive(hdr, is_readonly);
            } else if(field->type == VECTOR) {
                utl_VectorHeader* hdr = is_readonly
                                             ? (utl_VectorHeader*)utl_RoMessage_getVector(self->ro_message, field)
                                             : (utl_VectorHeader*)utl_Message_getVector(self->message, field);
                pyutl_internal_tlvector_free_recursive(hdr, is_readonly);
            }
        }
    }

    self->message_hdr->userdata = NULL;

    if(is_readonly) {
        utl_RoMessage_free(self->ro_message);
    } else {
        utl_Message_free(self->message);
    }

    free(self->out_refs);
    ((PyObject*)self)->ob_type->tp_free(self);
}

void Py_TLObject_init_message(Py_TLObject* self, utl_MessageDef* def, utl_Message* message) {
    self->readonly = false;

    if(message != NULL)
        self->message = message;
    else
        self->message = utl_Message_new(def);

    self->message->userdata = self;

    self->out_refs = calloc(self->message->message_def->fields_num, sizeof(void*));
}

void Py_TLObject_init_message_ro(Py_TLObject* self, utl_RoMessage* message) {
    self->readonly = true;
    self->ro_message = message;
    self->ro_message->userdata = self;

    self->out_refs = calloc(self->ro_message->message_def->fields_num + 1, sizeof(void*));
}

static PyObject* Py_TLObject_new(PyTypeObject* cls, PyObject* Py_UNUSED(args), PyObject* Py_UNUSED(kwargs)) {
    PyObject* result = PyObject_GetAttrString((PyObject*)cls, "__message_def__");
    if(!result) {
        PyErr_SetString(PyExc_NotImplementedError, "Object of type \"TLObject\" cannot be instantiated.");
        return NULL;
    }

    PyObject* self = cls->tp_alloc(cls, 0);
    utl_MessageDef* def = PyCapsule_GetPointer(result, NULL);
    Py_TLObject_init_message((Py_TLObject*)self, def, NULL);

    Py_XDECREF(result);

    return self;
}

static int Py_TLObject_init(Py_TLObject* self, PyObject* Py_UNUSED(args), PyObject* kwargs) {
    for(size_t i = 0; i < self->message->message_def->fields_num; ++i) {
        utl_FieldDef field = self->message->message_def->fields[i];
        if(field.type == FLAGS) {
            continue;
        }

        PyObject* item = kwargs ? PyDict_GetItemString(kwargs, field.name.data) : kwargs;

        if(!item) {
            if(!field.flag_num) {
                PyErr_SetString(PyExc_TypeError, "missing required keyword-only argument");
                return -1;
            }
            continue;
        }
        if(Py_IsNone(item)) {
            if(!field.flag_num) {
                PyErr_SetString(PyExc_TypeError, "field is not optional");
                return -1;
            }
            utl_Message_clearField(self->message, &field, false);
            continue;
        }

        if(!Py_TLObject_setitem(self, &field, item)) {
            return -1;
        }
    }

    return 0;
}

static PyObject* Py_TLObject_getattro(Py_TLObject* self, PyObject* attr) {
    const utl_MessageDef* def = ((utl_MessageHeader*)self->message)->message_def;

    pyutl_MessageDef* cached = Py_DefPool_get_or_create_cached_def(def, PyType_GetModule(Py_TYPE(self)));
    if(!cached)
        return NULL;

    ssize_t len;
    char *buf = (char*)PyUnicode_AsUTF8AndSize(attr, &len);
    if(!buf) {
        return NULL;
    }

    const int field_index = binary_search_str(cached->field_names, def->fields_num, buf, len);
    if(field_index < 0) {
        _UTL_LOG("Failed to find field \"%.*s\" wtf", (int)len, buf);
        return PyObject_GenericGetAttr((PyObject*)self, attr);
    }

    const utl_FieldDef* field = def->fields + cached->field_nums[field_index];

    if(!(self->readonly ? utl_RoMessage_hasField(self->ro_message, field) : utl_Message_hasField(self->message, field))) {
        if(field->type == BIT_BOOL)
            Py_RETURN_FALSE;
        Py_RETURN_NONE;
    }

    return Py_TLObject_getitem(self, field);
}

static int Py_TLObject_setattro(Py_TLObject* self, PyObject* attr, PyObject* value) {
    if(self->readonly) {
        PyErr_SetString(PyExc_AttributeError, "Object is read-only");
        return -1;
    }

    const utl_MessageDef* def = self->message->message_def;
    pyutl_MessageDef* cached = Py_DefPool_get_or_create_cached_def(def, PyType_GetModule(Py_TYPE(self)));
    if(!cached)
        return -1;

    ssize_t len;
    char *buf = (char*)PyUnicode_AsUTF8AndSize(attr, &len);
    if(!buf) {
        return -1;
    }

    const int field_index = binary_search_str(cached->field_names, def->fields_num, buf, len);
    if(field_index < 0) {
        PyErr_Format(PyExc_AttributeError, "'%s' object has no attribute '%.*s'", Py_TYPE(self)->tp_name, (int)len, buf);
        return -1;
    }

    const utl_FieldDef* field = def->fields + cached->field_nums[field_index];

    return Py_TLObject_setitem(self, field, value) ? 0 : -1;
}

static PyObject* Py_TLObject_repr(Py_TLObject* self) {
    const bool readonly = self->readonly;
    const utl_MessageDef* def = ((utl_MessageHeader*)self->message)->message_def;

    const size_t alloc_size = def->name.size + def->fields_num * 16;
    utl_EncodeBuf repr_buf = {
        .data = malloc(alloc_size),
        .pos = 0,
        .size = alloc_size,
    };
    char* tmp;

    if(def->namespace_.size) {
        tmp = utl_EncodeBuf_alloc(&repr_buf, def->namespace_.size);
        memcpy(tmp, def->namespace_.data, def->namespace_.size);
        tmp = utl_EncodeBuf_alloc(&repr_buf, 1);
        *tmp = '.';
    }

    tmp = utl_EncodeBuf_alloc(&repr_buf, def->name.size);
    memcpy(tmp, def->name.data, def->name.size);
    tmp = utl_EncodeBuf_alloc(&repr_buf, 1);
    *tmp = '(';

    for(uint16_t i = 0; i < def->fields_num; i++) {
        const utl_FieldDef* field = def->fields + i;
        const bool has_field = readonly ? utl_RoMessage_hasField(self->ro_message, field) : utl_Message_hasField(self->message, field);
        PyObject* value = has_field ? Py_TLObject_getitem(self, field) : Py_None;

        pyutl_encodebuf_append_repr(&repr_buf, value, field, i >= def->fields_num - 1);

        if(has_field)
            Py_XDECREF(value);
    }

    tmp = utl_EncodeBuf_alloc(&repr_buf, 1);
    *tmp = ')';

    PyObject* result = PyUnicode_FromStringAndSize(repr_buf.data, repr_buf.pos);
    free(repr_buf.data);
    return result;
}

static PyObject* Py_TLObject_compare(const Py_TLObject* self, PyObject* other_, const int op) {
    if(op != Py_EQ && op != Py_NE) {
        return Py_NotImplemented;
    }

    const pyutl_ModuleState* state = PyType_GetModuleState(Py_TYPE(self));
    if(!PyObject_TypeCheck(other_, state->tlobject_type)) {
        return Py_False;
    }

    const Py_TLObject* other = (Py_TLObject*)other_;
    const bool this_ro = self->readonly;
    const bool other_ro = other->readonly;

    bool eq;
    if (this_ro != other_ro)
        eq = false;
    else
        eq = this_ro
                 ? utl_RoMessage_equals(self->ro_message, other->ro_message)
                 : utl_Message_equals(self->message, other->message);

    if (op == Py_NE)
        eq = !eq;

    if(eq)
        Py_RETURN_TRUE;
    Py_RETURN_FALSE;
}

static PyObject* Py_TLObject_read(PyTypeObject* cls, uint8_t* buf, int32_t buf_len, size_t* bytes_read, const bool read_only, const bool deserialize) {
    const pyutl_ModuleState* state = PyType_GetModuleState(cls);
    if(!state) {
        PyErr_SetString(PyExc_RuntimeError, "_pyutl module is not initialized");
        return NULL;
    }

    utl_MessageDef* def;
    PyObject* result = PyObject_GetAttrString((PyObject*)cls, "__message_def__");
    if(result) {
        def = PyCapsule_GetPointer(result, NULL);
        Py_XDECREF(result);
    } else {
        PyObject* exc = PyErr_Occurred();
        if(!exc) {
            PyErr_SetString(PyExc_RuntimeError, "Getting __message_def__ from class failed, but exception is not set");
            return NULL;
        }

        if(!PyErr_ExceptionMatches(PyExc_AttributeError)) {
            PyErr_SetString(PyExc_RuntimeError, "Getting __message_def__ from class failed, but exception is not a \"AttributeError\"");
            return NULL;
        }

        PyErr_Clear();

        if(deserialize) {
            PyErr_SetString(PyExc_NotImplementedError, "TLObject.deserialize and TLObject.deserialize_bytes are not implemented");
            return NULL;
        }

        if(buf_len < 4) {
            PyErr_SetString(PyExc_ValueError, "Unexpected EOF when reading object id");
            return NULL;
        }
        utl_DecodeBuf dbuf = { .data = buf, .pos = 0, .size = 4 };
        const uint32_t tl_id = utl_decode_uint32(&dbuf);
        def = utl_DefPool_getMessage(state->c_def_pool, tl_id);
        if (!def) {
            PyErr_Format(PyExc_ValueError, "Unknown object id: %u", tl_id);
            return NULL;
        }

        pyutl_MessageDef* cached_def = Py_DefPool_get_or_create_cached_def(def, PyType_GetModule(cls));
        if(!cached_def)
            return NULL;

        cls = cached_def->python_cls;
    }

    if(!deserialize) {
        if(buf_len < 4) {
            PyErr_SetString(PyExc_ValueError, "Unexpected EOF when reading object id");
            return NULL;
        }

        utl_DecodeBuf dbuf = { .data = buf, .pos = 0, .size = 4 };
        const uint32_t tl_id = utl_decode_uint32(&dbuf);
        if(tl_id != def->id) {
            PyErr_Format(PyExc_ValueError, "Invalid object id: expected %u, got %u", def->id, tl_id);
            return NULL;
        }

        buf += 4;
        buf_len -= 4;
    }

    if(read_only) {
        utl_RoMessage* message = utl_RoMessage_new(def, state->c_def_pool, buf, buf_len, bytes_read);
        if(!message) {
            PyErr_SetString(PyExc_TypeError, "Failed to read object (TODO: exact error)"); // TODO
            return NULL;
        }

        Py_TLObject* obj = (Py_TLObject*)cls->tp_alloc(cls, 0);
        Py_TLObject_init_message_ro(obj, message);

        if(!deserialize && bytes_read)
            *bytes_read += 4;

        return (PyObject*)obj;
    } else {
        Py_TLObject* obj = (Py_TLObject*)cls->tp_alloc(cls, 0);
        if(!obj)
            return NULL;
        Py_TLObject_init_message(obj, def, NULL);

        utl_Status status;
        const size_t read = utl_decode(obj->message, state->c_def_pool, buf, buf_len, &status);
        if(!status.ok) {
            Py_DECREF(obj);
            PyErr_Format(PyExc_ValueError, "Failed to read object: %s", status.message);
            return NULL;
        }
        if(bytes_read)
            *bytes_read = read;
        if(!deserialize && bytes_read)
            *bytes_read += 4;

        return (PyObject*)obj;
    }
}

static PyObject* pyutl_internal_tlobject_read_bytesio(PyTypeObject* cls, PyObject* args, PyObject* kwargs, const bool deserialize) {
    const pyutl_ModuleState* state = PyType_GetModuleState(cls);

    PyObject* bio;
    int read_only = false;

    static char *kwlist[] = {"buf", "read_only", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwargs, "O!|p", kwlist, state->bytesio_type, &bio, &read_only)) {
        return NULL;
    }

    PyObject* memoryview = PyObject_CallMethod(bio, "getbuffer", NULL);
    if(!memoryview) {
        return NULL;
    }

    const Py_buffer* view = PyMemoryView_GET_BUFFER(memoryview);

    size_t bytesio_position = 0;
    PyObject* bytesio_position_obj = PyObject_CallMethod(bio, "tell", NULL);
    if(!bytesio_position_obj) {
        Py_XDECREF(memoryview);
        return NULL;
    }

    bytesio_position = PyLong_AsSize_t(bytesio_position_obj);
    Py_DECREF(bytesio_position_obj);

    if(bytesio_position == (size_t)-1 && PyErr_Occurred()) {
        Py_XDECREF(memoryview);
        return NULL;
    }

    const size_t buf_len = view->len - bytesio_position;
    // TODO: truncate to INT32_MAX instead?
    if(buf_len > INT32_MAX) {
        PyErr_Format(PyExc_ValueError, "Buffer length (%zu) is bigger than %zu", buf_len, INT32_MAX);
        Py_XDECREF(memoryview);
        return NULL;
    }

    size_t read = 0;
    PyObject* result = Py_TLObject_read(cls, view->buf + bytesio_position, (int32_t)buf_len, &read, read_only, deserialize);
    if(!result) {
        Py_XDECREF(memoryview);
        return NULL;
    }

    if(read_only) {
        const Py_TLObject* tl_result = (Py_TLObject*)result;
        tl_result->out_refs[tl_result->ro_message->message_def->fields_num] = memoryview;
    } else {
        Py_XDECREF(memoryview);
    }

    Py_XDECREF(PyObject_CallMethod(bio, "seek", "ki", read, 1)); // SEEK_CUR
    return result;
}

static PyObject* Py_TLObject_read_bytesio(PyTypeObject* cls, PyObject* args, PyObject* kwargs) {
    return pyutl_internal_tlobject_read_bytesio(cls, args, kwargs, false);
}

static PyObject* Py_TLObject_deserialize_bytesio(PyTypeObject* cls, PyObject* args, PyObject* kwargs) {
    return pyutl_internal_tlobject_read_bytesio(cls, args, kwargs, true);
}

static PyObject* pyutl_internal_tlobject_read_bytes(PyTypeObject* cls, PyObject* args, PyObject* kwargs, const bool deserialize) {
    uint8_t* buf;
    size_t buf_len;
    int read_only = 0;

    static char *kwlist[] = {"buf", "read_only", NULL};

    if (!PyArg_ParseTupleAndKeywords(args, kwargs, "y#|p", kwlist, &buf, &buf_len, &read_only)) {
        return NULL;
    }

    // TODO: truncate to INT32_MAX instead?
    if(buf_len > INT32_MAX) {
        PyErr_Format(PyExc_ValueError, "Buffer length (%zu) is bigger than %zu", buf_len, INT32_MAX);
        return NULL;
    }

    PyObject* result = Py_TLObject_read(cls, buf, (int32_t)buf_len, NULL, read_only, deserialize);
    if(result && read_only) {
        PyObject* bytes;
        if (!PyArg_ParseTupleAndKeywords(args, kwargs, "O!|p", kwlist, &PyBytes_Type, &bytes, &read_only)) {
            Py_DECREF(result);
            return NULL;
        }

        const Py_TLObject* tl_result = (Py_TLObject*)result;
        tl_result->out_refs[tl_result->ro_message->message_def->fields_num] = bytes;
        Py_INCREF(bytes);
    }

    return result;
}

static PyObject* Py_TLObject_read_bytes(PyTypeObject* cls, PyObject* args, PyObject* kwargs) {
    return pyutl_internal_tlobject_read_bytes(cls, args, kwargs, false);
}

static PyObject* Py_TLObject_deserialize_bytes(PyTypeObject* cls, PyObject* args, PyObject* kwargs) {
    return pyutl_internal_tlobject_read_bytes(cls, args, kwargs, true);
}

static PyObject* Py_TLObject_write(const Py_TLObject* self, PyObject* Py_UNUSED(args)) {
    PyObject* result;

    if(self->readonly) {
        result = PyBytes_FromStringAndSize(NULL, (ssize_t)self->ro_message->size + 4);
        char* result_buf = PyBytes_AsString(result);
        memcpy(result_buf, &self->ro_message->message_def->id, 4);
        memcpy(result_buf + 4, self->ro_message->data, self->ro_message->size);
    } else {
        size_t written_bytes;
        char* bytes = utl_encode(self->message, &written_bytes);
        result = PyBytes_FromStringAndSize(bytes, (ssize_t)written_bytes);
        free(bytes);
    }

    return result;
}

static PyMethodDef Py_TLObject_methods[] = {
    {"read", (PyCFunction)Py_TLObject_read_bytesio, METH_VARARGS | METH_KEYWORDS | METH_CLASS, 0,},
    {"read_bytes", (PyCFunction)Py_TLObject_read_bytes, METH_VARARGS | METH_KEYWORDS | METH_CLASS, 0,},
    {"deserialize", (PyCFunction)Py_TLObject_deserialize_bytesio, METH_VARARGS | METH_KEYWORDS | METH_CLASS, 0,},
    {"deserialize_bytes", (PyCFunction)Py_TLObject_deserialize_bytes, METH_VARARGS | METH_KEYWORDS | METH_CLASS, 0,},
    {"write", (PyCFunction)Py_TLObject_write, METH_NOARGS, 0,},
    {NULL}
};

static PyType_Slot Py_TLObject_slots[] = {
    {Py_tp_dealloc, Py_TLObject_dealloc},
    {Py_tp_hash, PyObject_HashNotImplemented},
    {Py_tp_methods, Py_TLObject_methods},
    {Py_tp_init, Py_TLObject_init},
    {Py_tp_getattro, Py_TLObject_getattro},
    {Py_tp_setattro, Py_TLObject_setattro},
    {Py_tp_repr, Py_TLObject_repr},
    {Py_tp_str, Py_TLObject_repr},
    {Py_tp_richcompare, Py_TLObject_compare},
    {0, NULL}
};

PyType_Spec pyutl_TLObjectType_spec = {
    "_pyutl.TLObject",
    sizeof(Py_TLObject),
    0,
    Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE | Py_TPFLAGS_IS_ABSTRACT,
    Py_TLObject_slots,
};

PyObject* Py_TLObject_createType(const utl_MessageDef* message_def, PyObject* module) {
    const pyutl_ModuleState* state = PyModule_GetState(module);
    const utl_MessageDef* def = message_def;

    const size_t ns_size = def->namespace_.size ? def->namespace_.size + 1 : 0;
    
    const size_t alloc_size = 7 + ns_size + def->name.size;
    const utl_StringView name_view = utl_StringPool_alloc(alloc_size);
    memcpy(name_view.data, "_pyutl.", 7);
    if(def->namespace_.size) {
        memcpy(name_view.data + 7, def->namespace_.data, def->namespace_.size);
        name_view.data[7 + def->namespace_.size] = '.';
    }
    memcpy(name_view.data + 7 + ns_size, def->name.data, def->name.size);

    PyType_Slot slots[] = {
        {Py_tp_base, state->tlobject_type},
        {Py_tp_new, Py_TLObject_new},
        {0, NULL}
    };

    PyType_Spec spec = {
        name_view.data,
        0,
        0,
        Py_TPFLAGS_DEFAULT,
        slots,
    };

    PyObject* new_type = PyType_FromModuleAndSpec(module, &spec, NULL);
    utl_StringPool_free(name_view);
    if(!new_type) {
        return 0;
    }

    PyObject* msgdef_capsule = PyCapsule_New((void*)message_def, NULL, NULL);
    if (!msgdef_capsule) {
        goto failed;
    }

    PyObject* tl_id = PyLong_FromUnsignedLong(def->id);
    PyObject* layer = PyLong_FromUnsignedLong(def->layer);
    PyObject* section = PyLong_FromUnsignedLong(def->section);
    if(!tl_id || !layer || !section) {
        Py_XDECREF(tl_id);
        Py_XDECREF(layer);
        Py_XDECREF(section);
        goto failed;
    }

    const bool attrs_set =
        PyObject_SetAttrString(new_type, "__message_def__", msgdef_capsule) == 0 &&
        PyObject_SetAttrString(new_type, "__tl_id__", tl_id) == 0 &&
        PyObject_SetAttrString(new_type, "__layer__", layer) == 0 &&
        PyObject_SetAttrString(new_type, "__section__", section) == 0 &&
        PyObject_SetAttrString(new_type, "__tl__", Py_None) == 0;

    Py_DECREF(tl_id);
    Py_DECREF(layer);
    Py_DECREF(section);

    if(!attrs_set) {
        goto failed;
    }

    Py_DECREF(msgdef_capsule);

    return new_type;

failed:
    Py_XDECREF(msgdef_capsule);
    Py_XDECREF(new_type);
    return NULL;
}