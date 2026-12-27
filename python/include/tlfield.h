#pragma once

#include <Python.h>

#include "field_def.h"
#include "message_def.h"

typedef struct {
    PyObject_HEAD
    const utl_FieldDef* field;
    uint32_t field_num;
    uint32_t flag_bit;
    uint32_t flags_offset;
    int32_t flags_position;
} Py_TLFieldDescriptor;

extern PyType_Spec pyutl_TLFieldDescriptorType_spec;

int Py_TLObject_addFieldDescriptors(PyTypeObject* cls, const utl_MessageDef* def, PyTypeObject* descr_type);
