#include "pyutl.h"
#include "tlvector.h"
#include "tlobject.h"

static void Py_TLVectorIter_dealloc(Py_TLVectorIter* self) {
    Py_XDECREF((PyObject*)self->vector);
    Py_TYPE(self)->tp_free((PyObject*)self);
}

static PyObject* Py_TLVectorIter_next(Py_TLVectorIter* self) {
    const Py_TLVector* vector = self->vector;
    const int32_t index = self->index;
    const int32_t size = vector->readonly ? utl_RoVector_size(vector->ro_vector) : utl_Vector_size(vector->vector);
    if(index >= size)
        return NULL;

    self->index = index + 1;
    return Py_TLVector_getitem(vector, index);
}

static PyType_Slot Py_TLVectorIter_slots[] = {
    {Py_tp_dealloc, Py_TLVectorIter_dealloc},
    {Py_tp_iter, PyObject_SelfIter},
    {Py_tp_iternext, Py_TLVectorIter_next},
    {0, NULL}
};

PyType_Spec pyutl_TLVectorIterType_spec = {
    .name = "_pyutl.TLVectorIter",
    .basicsize = sizeof(Py_TLVectorIter),
    .itemsize = 0,
    .flags = Py_TPFLAGS_DEFAULT,
    .slots = Py_TLVectorIter_slots,
};
