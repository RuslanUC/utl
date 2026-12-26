#include "pyutl.h"

#include "logging.h"
#include "py_def_pool.h"
#include "tlobject.h"
#include "tlvector.h"
#include "tltype.h"
#include "stb_ds.h"

PyTypeObject* def_pool_type;
PyTypeObject* tlobject_type;
PyTypeObject* tlvector_type;
PyTypeObject* tltype_type;
PyObject* bytesio_type;

static PyObject* pyutl_parse_tl(PyObject* Py_UNUSED(self), PyObject* args) {
    const pyutl_ModuleState* state = pyutl_ModuleState_get();
    if(!state)
        return NULL;
    return Py_DefPool_parse((const Py_DefPool*)state->py_def_pool, args);
}

static PyObject* pyutl_has_type(PyObject* Py_UNUSED(self), PyObject* args) {
    const pyutl_ModuleState* state = pyutl_ModuleState_get();
    if(!state)
        return NULL;
    return Py_DefPool_has_type((const Py_DefPool*)state->py_def_pool, args);
}

static PyObject* pyutl_get_type(PyObject* Py_UNUSED(self), PyObject* args) {
    const pyutl_ModuleState* state = pyutl_ModuleState_get();
    if(!state)
        return NULL;
    return Py_DefPool_get_type((const Py_DefPool*)state->py_def_pool, args);
}

static PyObject* pyutl_create_type(PyObject* Py_UNUSED(self), PyObject* args) {
    const pyutl_ModuleState* state = pyutl_ModuleState_get();
    if(!state)
        return NULL;
    return Py_DefPool_create_type((const Py_DefPool*)state->py_def_pool, args);
}

static PyObject* pyutl_has_constructor(PyObject* Py_UNUSED(self), PyObject* args) {
    const pyutl_ModuleState* state = pyutl_ModuleState_get();
    if(!state)
        return NULL;
    return Py_DefPool_has_constructor((const Py_DefPool*)state->py_def_pool, args);
}

static PyObject* pyutl_get_constructor(PyObject* Py_UNUSED(self), PyObject* args) {
    const pyutl_ModuleState* state = pyutl_ModuleState_get();
    if(!state)
        return NULL;
    return Py_DefPool_get_constructor((const Py_DefPool*)state->py_def_pool, args);
}

static PyMethodDef method_table[] = {
    {"parse_tl", (PyCFunction)pyutl_parse_tl, METH_VARARGS, 0,},
    {"has_type", (PyCFunction)pyutl_has_type, METH_VARARGS, 0,},
    {"get_type", (PyCFunction)pyutl_get_type, METH_VARARGS, 0,},
    {"create_type", (PyCFunction)pyutl_create_type, METH_VARARGS, 0,},
    {"has_constructor", (PyCFunction)pyutl_has_constructor, METH_VARARGS, 0,},
    {"get_constructor", (PyCFunction)pyutl_get_constructor, METH_VARARGS, 0,},
    {NULL, NULL, 0, NULL}
};

static void pyutl_module_free(void* module) {
    const pyutl_ModuleState* state = PyModule_GetState(module);

    PyMessageDefPair* cache = state->defs_cache;
    const ptrdiff_t len = hmlen(cache);

    for(ptrdiff_t i = 0; i < len; ++i) {
        pyutl_MessageDef* def = cache[i].value;
        if(PYUTL_CACHED_OBJECT == def->type) {
            Py_DECREF(def->python_cls);
            free(def);
        } else if(PYUTL_CACHED_TYPE == def->type) {
            Py_DECREF(def->python_cls);
        }
    }

    hmfree(cache);
    Py_XDECREF(state->py_def_pool);
    Py_CLEAR(bytesio_type);
}

static PyModuleDef pyutl_module = {
    .m_base = PyModuleDef_HEAD_INIT,
    .m_name = "_pyutl",
    .m_doc = 0,
    .m_size = sizeof(pyutl_ModuleState),
    .m_methods = method_table,
    .m_free = pyutl_module_free,
};

pyutl_ModuleState* pyutl_ModuleState_get() {
    PyObject* module = PyState_FindModule(&pyutl_module);
    if(!module) {
        PyErr_SetString(PyExc_RuntimeError, "_pyutl module is not initialized");
        return NULL;
    }
    return PyModule_GetState(module);
}

#if !defined(NDEBUG) && defined(__linux__)
#define GDB_CHECK_AVAILABLE

#include <sys/ptrace.h>
#include <sys/wait.h>

// https://stackoverflow.com/a/3599394
int gdb_check() {
    const int pid = fork();
    int status;
    int res;

    if (pid == -1) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        const int ppid = getppid();

        if (ptrace(PTRACE_ATTACH, ppid, NULL, NULL) == 0) {
            waitpid(ppid, NULL, 0);
            ptrace(PTRACE_CONT, NULL, NULL);

            ptrace(PTRACE_DETACH, getppid(), NULL, NULL);

            res = 0;
        } else {
            res = 1;
        }
        exit(res);
    } else {
        waitpid(pid, &status, 0);
        res = WEXITSTATUS(status);
    }

    return res;
}
#endif

PyMODINIT_FUNC PyInit__pyutl(void) {
#ifdef GDB_CHECK_AVAILABLE
    {
        const char* wait_for_debugger = getenv("WAIT_FOR_DEBUGGER");
        if(wait_for_debugger != NULL && !strcmp(wait_for_debugger, "early")) {
            printf("Waiting for debugger...\n");
            while(!gdb_check())
                sleep(1);
        }
    }
#endif

#ifndef NDEBUG
    {
        utl_debug_logging = false;
        const char* debug_logging_enabled = getenv("UTL_DEBUG_ENABLE_LOGGING");
        if(debug_logging_enabled != NULL && !strcmp(debug_logging_enabled, "true"))
            utl_debug_logging = true;
    }
#endif

    PyObject* pyutl_DefPoolType = NULL;
    PyObject* pyutl_TLObjectType = NULL;
    PyObject* pyutl_TLVectorType = NULL;
    PyObject* pyutl_TLTypeType = NULL;
    PyObject* collections = NULL;
    PyObject* seq = NULL;
    PyObject* seq_ret = NULL;
    PyObject* io = NULL;

    PyObject* m = PyModule_Create(&pyutl_module);
    if(!m) {
        goto failed;
    }

    pyutl_ModuleState* state = PyModule_GetState(m);
    bytesio_type = NULL;

    pyutl_DefPoolType = PyType_FromSpec(&pyutl_DefPoolType_spec);
    if(!pyutl_DefPoolType) {
        goto failed;
    }
    pyutl_TLObjectType = PyType_FromSpec(&pyutl_TLObjectType_spec);
    if(!pyutl_TLObjectType) {
        goto failed;
    }
    pyutl_TLVectorType = PyType_FromSpec(&pyutl_TLVectorType_spec);
    if(!pyutl_TLVectorType) {
        goto failed;
    }
    pyutl_TLTypeType = PyType_FromSpec(&pyutl_TLTypeType_spec);
    if(!pyutl_TLTypeType) {
        goto failed;
    }

    if(PyModule_AddObjectRef(m, "TLObject", pyutl_TLObjectType)) {
        goto failed;
    }
    if(PyModule_AddObjectRef(m, "TLVector", pyutl_TLVectorType)) {
        goto failed;
    }
    if(PyModule_AddObjectRef(m, "TLType", pyutl_TLTypeType)) {
        goto failed;
    }

    io = PyImport_ImportModule("io");
    if(!io) {
        goto failed;
    }
    bytesio_type = PyObject_GetAttrString(io, "BytesIO");
    Py_CLEAR(io);
    if(!bytesio_type) {
        goto failed;
    }

    collections = PyImport_ImportModule("collections.abc");
    if(!collections) {
        goto failed;
    }
    seq = PyObject_GetAttrString(collections, "MutableSequence");
    if(!seq) {
        goto failed;
    }
    seq_ret = PyObject_CallMethod(seq, "register", "O", pyutl_TLVectorType);
    if(!seq_ret) {
        goto failed;
    }
    Py_XDECREF(collections);
    Py_XDECREF(seq);
    Py_XDECREF(seq_ret);

    def_pool_type = (PyTypeObject*)pyutl_DefPoolType;
    tlobject_type = (PyTypeObject*)pyutl_TLObjectType;
    tlvector_type = (PyTypeObject*)pyutl_TLVectorType;
    tltype_type = (PyTypeObject*)pyutl_TLTypeType;

    Py_CLEAR(pyutl_TLObjectType);
    Py_CLEAR(pyutl_TLVectorType);
    Py_CLEAR(pyutl_TLTypeType);

    state->py_def_pool = PyObject_CallObject(pyutl_DefPoolType, 0);
    if(!state->py_def_pool || PyModule_AddObjectRef(m, "def_pool", state->py_def_pool))
        goto failed;
    state->c_def_pool = ((Py_DefPool*)state->py_def_pool)->pool;
    state->defs_cache = NULL;
    Py_CLEAR(pyutl_DefPoolType);

#ifdef GDB_CHECK_AVAILABLE
    {
        const char* wait_for_debugger = getenv("WAIT_FOR_DEBUGGER");
        if(wait_for_debugger != NULL && !strcmp(wait_for_debugger, "true")) {
            printf("Waiting for debugger...\n");
            while(!gdb_check())
                sleep(1);
        }
    }
#endif

    return m;

failed:
    Py_CLEAR(bytesio_type);
    Py_XDECREF(io);
    Py_XDECREF(collections);
    Py_XDECREF(seq);
    Py_XDECREF(seq_ret);
    Py_XDECREF(pyutl_DefPoolType);
    Py_XDECREF(pyutl_TLObjectType);
    Py_XDECREF(pyutl_TLVectorType);
    Py_XDECREF(pyutl_TLTypeType);
    Py_XDECREF(m);
    return NULL;
}

static inline int strncmp_l(const char* s1, const size_t l1, const char* s2) {
    size_t i = 0;
    for(; i < l1 && s2[i]; ++i)
        if(s1[i] != s2[i])
            return (unsigned char)s1[i] - (unsigned char)s2[i];

    if(i < l1 && !s2[i])
        return (unsigned char)s1[i];

    if(i == l1 && s2[i])
        return -(unsigned char)s2[i];

    return 0;
}

int binary_search_str(char** arr, const int arr_length, const char* key, const int key_length) {
    int hi = arr_length -1;
    int lo = 0;

    while(lo <= hi) {
        const int mid = (hi - lo) / 2 + lo;
        const char* el = arr[mid];
        const int cmp_res = strncmp_l(key, key_length, el);
        if(cmp_res > 0)
            lo = mid + 1;
        else if(cmp_res < 0)
            hi = mid - 1;
        else
            return mid;
    }

    return -1;
}

void pyutl_encodebuf_append_repr(utl_EncodeBuf* repr_buf, PyObject* value, const utl_FieldDef* field, const bool is_last) {
    char* tmp;

    if(field) {
        tmp = utl_EncodeBuf_alloc(repr_buf, field->name.size);
        memcpy(tmp, field->name.data, field->name.size);
        tmp = utl_EncodeBuf_alloc(repr_buf, 1);
        *tmp = '=';
    }

    PyObject* repr = PyObject_Repr(value);
    if(repr) {
        ssize_t len;
        const char *buf = PyUnicode_AsUTF8AndSize(repr, &len);
        if(buf) {
            tmp = utl_EncodeBuf_alloc(repr_buf, len);
            memcpy(tmp, buf, len);
        } else {
            Py_XDECREF(repr);
            repr = NULL;
        }
    }

    if(!repr) {
        tmp = utl_EncodeBuf_alloc(repr_buf, 6);
        tmp[0] = '<';
        tmp[1] = 'N';
        tmp[2] = 'U';
        tmp[3] = 'L';
        tmp[4] = 'L';
        tmp[5] = '>';
    }

    Py_XDECREF(repr);

    if(!is_last) {
        tmp = utl_EncodeBuf_alloc(repr_buf, 2);
        tmp[0] = ',';
        tmp[1] = ' ';
    }
}
