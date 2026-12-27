#pragma once

#include <Python.h>
#include "def_pool.h"

typedef struct pyutl_MessageDef {
    enum {
        PYUTL_CACHED_OBJECT,
        PYUTL_CACHED_TYPE,
    } type;

    PyTypeObject* python_cls;

    PyObject* field_index;
    PyObject** field_names;
} pyutl_MessageDef;

typedef struct {
    intptr_t key;
    pyutl_MessageDef* value;
} PyMessageDefPair;

typedef struct pyutl_ModuleState {
    utl_DefPool* c_def_pool;
    PyObject* py_def_pool;
    PyMessageDefPair* defs_cache;
    PyObject* message_def_key;

    PyTypeObject* tlobject_type;
    PyTypeObject* tlvector_type;
    PyTypeObject* tlvector_iter_type;
    PyTypeObject* tltype_type;
    PyTypeObject* tlfield_type;
    PyObject* bytesio_type;
} pyutl_ModuleState;

PyMODINIT_FUNC PyInit__pyutl(void);
