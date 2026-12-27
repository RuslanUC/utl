#pragma once

#include <Python.h>
#include "vector.h"
#include "vector_ro.h"

typedef struct Py_TLVector {
    PyObject_HEAD;
    union {
        utl_VectorHeader* vector_hdr;
        utl_Vector* vector;
        utl_RoVector* ro_vector;
    };
    // If object is read-only, then actual out_refs size is <elements_count>+1,
    //  extra one for "bytes" object from which vector was created
    PyObject** out_refs;
    int32_t refs_capacity;
    bool readonly;
} Py_TLVector;

typedef struct Py_TLVectorIter {
    PyObject_HEAD;
    Py_TLVector* vector;
    int32_t index;
} Py_TLVectorIter;

extern PyType_Spec pyutl_TLVectorType_spec;
extern PyType_Spec pyutl_TLVectorIterType_spec;

PyObject* Py_TLVector_getitem(const Py_TLVector* self, int32_t index);
bool Py_TLVector_item_set(PyTypeObject* cls, utl_Vector* vector, PyObject* item, int32_t index);
void Py_TLVector_init_message(Py_TLVector* self, utl_Vector* vector);
void Py_TLVector_init_message_ro(Py_TLVector* self, utl_RoVector* vector);
PyObject* Py_TLVector_createType(utl_MessageDefVector* message_def);
void Py_TLVector_cache_refs(Py_TLVector* self);

void pyutl_internal_tlvector_free_recursive(utl_VectorHeader* obj, bool is_readonly);
PyObject* pyutl_tlvector_wrap(utl_VectorHeader* vector, bool readonly, PyObject* bytes, PyTypeObject* cls);