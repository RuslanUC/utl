#include "stb_ds.h"
#include "pyutl.h"
#include "tltype.h"

#include "string_pool.h"


static PyType_Slot Py_TLObject_slots[] = {
    {0, NULL}
};

PyType_Spec pyutl_TLTypeType_spec = {
    "_pyutl.TLType",
    sizeof(Py_TLType),
    0,
    Py_TPFLAGS_DEFAULT | Py_TPFLAGS_BASETYPE | Py_TPFLAGS_DISALLOW_INSTANTIATION,
    Py_TLObject_slots,
};

PyObject* Py_TLType_createType(utl_TypeDef* type_def, PyObject* module) {
    pyutl_ModuleState* state = PyModule_GetState(module);
    if(!state) {
        PyErr_SetString(PyExc_RuntimeError, "_pyutl module is not initialized");
        return NULL;
    }

    const ptrdiff_t cached_def_idx = hmgeti(state->defs_cache, (intptr_t)type_def);
    if(cached_def_idx >= 0)
        return (PyObject*)state->defs_cache[cached_def_idx].value->python_cls;

    const size_t alloc_size = 7 + type_def->name.size;
    utl_StringView name_view = utl_StringPool_alloc(alloc_size);
    memcpy(name_view.data, "_pyutl.", 7);
    memcpy(name_view.data + 7, type_def->name.data, type_def->name.size);

    PyType_Slot slots[] = {
        {Py_tp_base, state->tltype_type},
        {0, NULL}
    };

    PyType_Spec spec = {
        name_view.data,
        0,
        0,
        Py_TPFLAGS_DEFAULT | Py_TPFLAGS_DISALLOW_INSTANTIATION,
        slots,
    };

    PyObject* new_type = PyType_FromModuleAndSpec(module, &spec, NULL);
    utl_StringPool_free(name_view);
    if(!new_type) {
        return NULL;
    }

    PyObject* typedef_capsule = PyCapsule_New(type_def, NULL, NULL);
    if (!typedef_capsule) {
        goto failed;
    }

    if (PyObject_SetAttrString(new_type, "__type_def__", typedef_capsule) < 0) {
        goto failed;
    }

    Py_DECREF(typedef_capsule);

    pyutl_MessageDef* cached_def = utl_Arena_alloc(&state->c_def_pool->arena, sizeof(pyutl_MessageDef));
    cached_def->type = PYUTL_CACHED_TYPE;
    cached_def->python_cls = (PyTypeObject*)new_type;
    cached_def->field_names = NULL;
    cached_def->field_nums = NULL;
    hmput(state->defs_cache, (intptr_t)type_def, cached_def);

    return new_type;

failed:
    Py_XDECREF(typedef_capsule);
    Py_XDECREF(new_type);
    return NULL;
}
