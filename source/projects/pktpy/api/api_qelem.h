// api_qelem.h
// Qelem wrapper for pktpy API
//
// Queue-based defer alternative for UI updates and deferred execution

#ifndef API_QELEM_H
#define API_QELEM_H

#include "api_common.h"

// ----------------------------------------------------------------------------
// Qelem wrapper

typedef struct {
    t_qelem* qelem;
    Callback* callback;
    py_TValue self;     // the Python object; slot 0: callback, slot 1: user data
    bool has_user_data;
    bool is_set;
} QelemObject;

// ----------------------------------------------------------------------------
// Callback function

static void qelem_run(QelemObject* obj) {
    // Cleared first: the callback may set() the qelem again.
    obj->is_set = false;

    py_StackRef p0 = py_peek(0);
    int argc = obj->has_user_data ? 1 : 0;
    py_push(py_getslot(&obj->self, 0));
    py_pushnil();
    if (argc) {
        py_push(py_getslot(&obj->self, 1));
    }
    if (!py_vectorcall((uint16_t)argc, 0)) {
        py_printexc();
        py_clearexc(p0);
    }
}

static void qelem_callback_wrapper(Callback* cb) {
    int vm = cb->vm;
    int prev = api_vm_enter(vm);
    if (cb->obj) {
        vm_timeout timeout;
        vm_timeout_begin(&timeout, cb->timeout);
        qelem_run(cb->obj);
        vm_timeout_end(&timeout);
    }
    api_vm_leave(vm, prev);
}

// ----------------------------------------------------------------------------
// Destructor

static void Qelem__del__(void* self) {
    QelemObject* obj = (QelemObject*)self;

    if (obj->callback) {
        callback_retire(obj->callback);
        obj->callback = NULL;
    }
    if (obj->qelem) {
        qelem_unset(obj->qelem);
        qelem_free(obj->qelem);
        obj->qelem = NULL;
    }
}

// ----------------------------------------------------------------------------
// Constructor

static bool Qelem__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    QelemObject* obj = py_newobject(py_retval(), cls, 2, sizeof(QelemObject));
    obj->qelem = NULL;
    obj->callback = NULL;
    obj->has_user_data = false;
    obj->is_set = false;
    return true;
}

static bool Qelem__init__(int argc, py_Ref argv) {
    QelemObject* self = py_touserdata(py_arg(0));

    if (argc < 2 || argc > 3) {
        return TypeError("Qelem() takes 1 or 2 arguments (callback, user_data), got %d", argc - 1);
    }
    if (self->qelem) {
        return RuntimeError("Qelem: already initialized");
    }

    // First argument is the callback function
    py_Ref callback = py_arg(1);
    if (!py_callable(callback)) {
        return TypeError("Qelem(): callback must be callable");
    }

    // Create qelem
    if (!self->callback && !(self->callback = callback_new(self))) {
        return RuntimeError("out of memory");
    }
    self->qelem = qelem_new(self->callback, (method)qelem_callback_wrapper);
    if (self->qelem == NULL) {
        return ValueError("Failed to create qelem");
    }

    self->self = *py_arg(0);
    py_setslot(py_arg(0), 0, callback);
    if (argc == 3) {
        py_setslot(py_arg(0), 1, py_arg(2));
        self->has_user_data = true;
    }
    self->is_set = false;

    py_newnone(py_retval());
    return true;
}

// ----------------------------------------------------------------------------
// String representation

static bool Qelem__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    QelemObject* self = py_touserdata(py_arg(0));

    char buf[256];
    if (self->qelem) {
        snprintf(buf, sizeof(buf), "Qelem(%p, set=%s)",
                 (void*)self->qelem, self->is_set ? "True" : "False");
    } else {
        snprintf(buf, sizeof(buf), "Qelem(None)");
    }

    py_newstr(py_retval(), buf);
    return true;
}

// ----------------------------------------------------------------------------
// Methods

// Set qelem (schedule for execution)
static bool Qelem_set(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    QelemObject* self = py_touserdata(py_arg(0));

    if (self->qelem == NULL) {
        return ValueError("Qelem: qelem is NULL");
    }

    qelem_set(self->qelem);
    self->is_set = true;

    py_newnone(py_retval());
    return true;
}

// Unset qelem (cancel scheduled execution)
static bool Qelem_unset(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    QelemObject* self = py_touserdata(py_arg(0));

    if (self->qelem == NULL) {
        return ValueError("Qelem: qelem is NULL");
    }

    qelem_unset(self->qelem);
    self->is_set = false;

    py_newnone(py_retval());
    return true;
}

// Check if qelem is set
static bool Qelem_is_set(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    QelemObject* self = py_touserdata(py_arg(0));

    py_newbool(py_retval(), self->is_set);
    return true;
}

// Check if qelem is null
static bool Qelem_is_null(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    QelemObject* self = py_touserdata(py_arg(0));

    py_newbool(py_retval(), self->qelem == NULL);
    return true;
}

// Get pointer (for advanced use)
static bool Qelem_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    QelemObject* self = py_touserdata(py_arg(0));

    py_newint(py_retval(), (py_i64)self->qelem);
    return true;
}

// Front - execute qelem in front of queue
static bool Qelem_front(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    QelemObject* self = py_touserdata(py_arg(0));

    if (self->qelem == NULL) {
        return ValueError("Qelem: qelem is NULL");
    }

    qelem_front(self->qelem);
    self->is_set = true;

    py_newnone(py_retval());
    return true;
}

#endif // API_QELEM_H
