#include "tlfield.h"

#include "tlobject.h"

static PyObject* Py_TLFieldDescriptor_get(Py_TLFieldDescriptor* self, PyObject* obj, PyObject* Py_UNUSED(type)) {
    if(obj == NULL) {
        Py_INCREF(self);
        return (PyObject*)self;
    }

    Py_TLObject* tlobj = (Py_TLObject*)obj;
    const utl_FieldDef* field = self->field;

    if(self->flag_bit != 0) {
        const uint32_t flag = tlobj->readonly
                                  ? *(uint32_t*)(tlobj->ro_message->data + tlobj->ro_message->field_positions[self->flags_position])
                                  : *(uint32_t*)((uint8_t*)tlobj->message->data + self->flags_offset);
        if((flag & self->flag_bit) != self->flag_bit) {
            if(field->type == BIT_BOOL)
                Py_RETURN_FALSE;
            Py_RETURN_NONE;
        }
    }

    return Py_TLObject_getitem(tlobj, field);
}

static int Py_TLFieldDescriptor_set(Py_TLFieldDescriptor* self, PyObject* obj, PyObject* value) {
    if(!value) {
        // TODO: what attribute and what object
        PyErr_SetString(PyExc_AttributeError, "Cannot delete attribute of TLObject");
        return -1;
    }

    Py_TLObject* tlobj = (Py_TLObject*)obj;

    if(tlobj->readonly) {
        PyErr_SetString(PyExc_AttributeError, "Object is read-only");
        return -1;
    }

    return Py_TLObject_setitem(tlobj, self->field, value) ? 0 : -1;
}

static void Py_TLFieldDescriptor_dealloc(Py_TLFieldDescriptor* self) {
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static PyType_Slot Py_TLFieldDescriptor_slots[] = {
    {Py_tp_descr_get, Py_TLFieldDescriptor_get},
    {Py_tp_descr_set, Py_TLFieldDescriptor_set},
    {Py_tp_dealloc, Py_TLFieldDescriptor_dealloc},
    {0, NULL}
};

PyType_Spec pyutl_TLFieldDescriptorType_spec = {
    .name = "_pyutl.TLFieldDescriptor",
    .basicsize = sizeof(Py_TLFieldDescriptor),
    .itemsize = 0,
    .flags = Py_TPFLAGS_DEFAULT,
    .slots = Py_TLFieldDescriptor_slots,
};

int Py_TLObject_addFieldDescriptors(PyTypeObject* cls, const utl_MessageDef* def, PyTypeObject* descr_type) {
    for(uint16_t i = 0; i < def->fields_num; ++i) {
        const utl_FieldDef* field = def->fields + i;

        Py_TLFieldDescriptor* descr = (Py_TLFieldDescriptor*)descr_type->tp_alloc(descr_type, 0);
        if(descr == NULL)
            return -1;

        descr->field = field;
        descr->field_num = field->num;
        if(field->flag_num != 0) {
            const utl_FieldDef* flags_field = def->flags_fields[field->flag_num - 1];
            descr->flag_bit = 1u << field->flag_info;
            descr->flags_offset = flags_field->offset;
            descr->flags_position = flags_field->num;
        } else {
            descr->flag_bit = 0;
            descr->flags_offset = 0;
            descr->flags_position = 0;
        }

        PyObject* name = PyUnicode_FromStringAndSize(field->name.data, (Py_ssize_t)field->name.size);
        if(name == NULL) {
            Py_DECREF(descr);
            return -1;
        }
        const int ret = PyObject_SetAttr((PyObject*)cls, name, (PyObject*)descr);
        Py_DECREF(name);
        Py_DECREF(descr);
        if(ret < 0)
            return -1;
    }

    return 0;
}
