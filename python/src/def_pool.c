#include "logging.h"
#include "stb_ds.h"
#include "pyutl.h"
#include "py_def_pool.h"
#include "tlfield.h"
#include "tlobject.h"
#include "tltype.h"
#include "utils.h"

static void Py_DefPool_dealloc(PyObject* self) {
    utl_DefPool_free(((Py_DefPool*)self)->pool);
    self->ob_type->tp_free(self);
}

static PyObject* Py_DefPool_new(PyTypeObject* cls, PyObject* Py_UNUSED(args), PyObject* Py_UNUSED(kwargs)) {
    PyObject* self = cls->tp_alloc(cls, 0);
    ((Py_DefPool*)self)->pool = utl_DefPool_new();

    return self;
}

// TODO: check that ->type is PYUTL_CACHED_OBJECT or PYUTL_CACHED_TYPE in callers of this function
pyutl_MessageDef* Py_DefPool_get_or_create_cached_def(const utl_MessageDef* message_def, PyObject* module) {
    pyutl_ModuleState* state = PyModule_GetState(module);
    if(!state) {
        PyErr_SetString(PyExc_RuntimeError, "_pyutl module is not initialized");
        return NULL;
    }

    const ptrdiff_t cached_def_idx = hmgeti(state->defs_cache, (intptr_t)message_def);

    if(cached_def_idx >= 0)
        return state->defs_cache[cached_def_idx].value;

    PyObject* type = Py_TLObject_createType(message_def, module);
    if(!type)
        return NULL;

    if(Py_TLObject_addFieldDescriptors((PyTypeObject*)type, message_def, state->tlfield_type) < 0) {
        Py_DECREF(type);
        return NULL;
    }

    const size_t struct_size = sizeof(pyutl_MessageDef);
    const size_t names_arr_size = sizeof(PyObject*) * message_def->fields_num;

    uint8_t* base_def_ptr = malloc(struct_size + names_arr_size);
    if(!base_def_ptr) {
        Py_DECREF(type);
        PyErr_NoMemory();
        return NULL;
    }

    pyutl_MessageDef* cached_def = (pyutl_MessageDef*)base_def_ptr;
    cached_def->type = PYUTL_CACHED_OBJECT;
    cached_def->python_cls = (PyTypeObject*)type;
    cached_def->field_index = PyDict_New();
    cached_def->field_names = (PyObject**)(base_def_ptr + struct_size);

    if(!cached_def->field_index)
        goto failed;

    for(size_t i = 0; i < message_def->fields_num; ++i) {
        const utl_StringView field_name = message_def->fields[i].name;
        PyObject* name_obj = PyUnicode_FromStringAndSize(field_name.data, (Py_ssize_t)field_name.size);
        if(!name_obj)
            goto failed;
        PyUnicode_InternInPlace(&name_obj);

        PyObject* num_obj = PyLong_FromSize_t(i);
        if(!num_obj) {
            Py_DECREF(name_obj);
            goto failed;
        }

        const int set_item_res = PyDict_SetItem(cached_def->field_index, name_obj, num_obj);
        Py_DECREF(num_obj);
        if(set_item_res < 0) {
            Py_DECREF(name_obj);
            goto failed;
        }

        cached_def->field_names[i] = name_obj;
        Py_DECREF(name_obj);
    }

    hmput(state->defs_cache, (intptr_t)message_def, cached_def);

    return cached_def;

failed:
    Py_DECREF(cached_def->python_cls);
    Py_XDECREF(cached_def->field_index);
    free(cached_def);
    return NULL;
}

PyObject* Py_DefPool_parse(const Py_DefPool* self, PyObject* args) {
    char* str;
    size_t str_len;
    int32_t layer;
    uint8_t section;

    if (!PyArg_ParseTuple(args, "s#ib", &str, &str_len, &layer, &section)) {
        return NULL;
    }

    if(section != TYPES && section != FUNCTIONS) {
        PyErr_SetString(PyExc_ValueError, "\"section\" argument can be either 0 or 1.");
        return NULL;
    }

    utl_Status status;
    utl_MessageDef* message_def = utl_parse_line(self->pool, str, str_len, &status);
    if(!status.ok) {
        PyErr_SetString(PyExc_ValueError, status.message);
        return NULL;
    }
    if(!message_def) {
        PyErr_SetString(PyExc_ValueError, "Status.ok is true, but utl_parse_line returned NULL.");
        return NULL;
    }

    message_def->layer = layer;
    message_def->section = (utl_MessageSection)section;

    // @formatter:off
    _UTL_LOG("Parsed tl constructor definition: \"%.*s\"", (int)str_len, str);
    _UTL_LOG_INCIND();
        _UTL_LOG("message_def->id = 0x%08x", message_def->id);
        _UTL_LOG("message_def->name = \"%.*s\"", (int)message_def->name.size, message_def->name.data);
        _UTL_LOG("message_def->namespace_ = \"%.*s\"", (int)message_def->namespace_.size, message_def->namespace_.data);
        _UTL_LOG("message_def->type = \"%.*s\"", (int)message_def->type->name.size, message_def->type->name.data);
        _UTL_LOG("message_def->section = %s", message_def->section == TYPES ? "types" : "functions");
        _UTL_LOG("message_def->layer = %d", message_def->layer);
        _UTL_LOG("message_def->fields_num = %d", message_def->fields_num);
        _UTL_LOG("message_def->fields = [");
        _UTL_LOG_INCIND();
            for(uint16_t i = 0; i < message_def->fields_num; ++i) {
                _UTL_LOG("message_def->fields[%hu].type = %d", i, message_def->fields[i].type);
                _UTL_LOG("message_def->fields[%hu].num = %hu", i, message_def->fields[i].num);
                _UTL_LOG("message_def->fields[%hu].offset = %hu", i, message_def->fields[i].offset);
                _UTL_LOG("message_def->fields[%hu].name = \"%.*s\"", i, (int)message_def->fields[i].name.size, message_def->fields[i].name.data);
                _UTL_LOG("message_def->fields[%hu].flag_info = %d", i, message_def->fields[i].flag_info);
                if(i < (message_def->fields_num - 1))
                    _UTL_LOG("---");
            }
        _UTL_LOG_DECIND();
        _UTL_LOG("]");
        _UTL_LOG("message_def->flags_num = %d", message_def->flags_num);
        _UTL_LOG("message_def->strings_num = %d", message_def->strings_num);
        _UTL_LOG("message_def->size = %u", message_def->size);
    _UTL_LOG_DECIND();
    // @formatter:on

    pyutl_MessageDef* cached_def = Py_DefPool_get_or_create_cached_def(message_def, PyType_GetModule(Py_TYPE(self)));
    if(!cached_def)
        return NULL;

    PyObject* type = (PyObject*)cached_def->python_cls;
    Py_INCREF(type);
    return type;
}

PyObject* Py_DefPool_has_type(const Py_DefPool* self, PyObject* args) {
    char* str;
    size_t str_len;

    if (!PyArg_ParseTuple(args, "s#", &str, &str_len)) {
        return NULL;
    }

    const utl_StringView name = {
        .size = str_len,
        .data = str,
    };
    return PyBool_FromLong(utl_DefPool_hasType(self->pool, name));
}

PyObject* Py_DefPool_has_constructor(const Py_DefPool* self, PyObject* args) {
    uint32_t tl_id;

    if (!PyArg_ParseTuple(args, "I", &tl_id)) {
        return NULL;
    }

    return PyBool_FromLong(utl_DefPool_hasMessage(self->pool, tl_id));
}

PyObject* Py_DefPool_get_constructor(const Py_DefPool* self, PyObject* args) {
    uint32_t tl_id;

    if (!PyArg_ParseTuple(args, "I", &tl_id)) {
        return NULL;
    }

    utl_MessageDef* message_def = utl_DefPool_getMessage(self->pool, tl_id);
    if(!message_def)
        Py_RETURN_NONE;

    pyutl_MessageDef* cached_def = Py_DefPool_get_or_create_cached_def(message_def, PyType_GetModule(Py_TYPE(self)));
    if(!cached_def)
        return NULL;

    PyObject* type = (PyObject*)cached_def->python_cls;
    Py_INCREF(type);
    return type;
}

PyObject* Py_DefPool_create_type(const Py_DefPool* self, PyObject* args) {
    char* str;
    size_t str_len;

    if (!PyArg_ParseTuple(args, "s#", &str, &str_len)) {
        return NULL;
    }

    const utl_StringView name = {
        .size = str_len,
        .data = str,
    };

    utl_TypeDef* type_def = utl_DefPool_getType(self->pool, name);
    if(!type_def) {
        type_def = utl_TypeDef_new(&self->pool->arena);
        type_def->name = utl_StringView_clone(&self->pool->arena, name);
        utl_DefPool_addType(self->pool, type_def);
    }

    PyObject* type = Py_TLType_createType(type_def, PyType_GetModule(Py_TYPE(self)));
    if(!type)
        return NULL;

    Py_INCREF(type);
    return type;
}

PyObject* Py_DefPool_get_type(const Py_DefPool* self, PyObject* args) {
    char* str;
    size_t str_len;

    if (!PyArg_ParseTuple(args, "s#", &str, &str_len)) {
        return NULL;
    }

    const utl_StringView name = {
        .size = str_len,
        .data = str,
    };

    utl_TypeDef* type_def = utl_DefPool_getType(self->pool, name);
    if(!type_def) {
        Py_RETURN_NONE;
    }

    PyObject* type = Py_TLType_createType(type_def, PyType_GetModule(Py_TYPE(self)));
    if(!type)
        return NULL;

    Py_INCREF(type);
    return type;
}

static PyMethodDef Py_DefPool_methods[] = {
    {"parse", (PyCFunction)Py_DefPool_parse, METH_VARARGS, 0,},
    {"has_type", (PyCFunction)Py_DefPool_has_type, METH_VARARGS, 0,},
    {"get_type", (PyCFunction)Py_DefPool_get_type, METH_VARARGS, 0,},
    {"create_type", (PyCFunction)Py_DefPool_create_type, METH_VARARGS, 0,},
    {"has_constructor", (PyCFunction)Py_DefPool_has_constructor, METH_VARARGS, 0,},
    {"get_constructor", (PyCFunction)Py_DefPool_get_constructor, METH_VARARGS, 0,},
    {NULL}
};

static PyType_Slot Py_DefPool_slots[] = {
    {Py_tp_dealloc, Py_DefPool_dealloc},
    {Py_tp_hash, PyObject_HashNotImplemented},
    {Py_tp_methods, Py_DefPool_methods},
    {Py_tp_new, Py_DefPool_new},
    {0, NULL}
};

PyType_Spec pyutl_DefPoolType_spec = {
    "_pyutl.DefPool",
    sizeof(Py_DefPool),
    0,
    Py_TPFLAGS_DEFAULT,
    Py_DefPool_slots,
};
