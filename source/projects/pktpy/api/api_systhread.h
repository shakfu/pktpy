// api_systhread.h
// SysMutex: a Max mutex, for C code that takes one by pointer. Python data needs
// none: interpreters share no objects. For background work see api_worker.h.

#ifndef API_SYSTHREAD_H
#define API_SYSTHREAD_H

#include "api_common.h"
#include "ext_systhread.h"

// ----------------------------------------------------------------------------
// SysMutex wrapper

typedef struct {
    t_systhread_mutex mutex;
    bool is_locked;
} SysMutexObject;

// ----------------------------------------------------------------------------
// SysMutex destructor

static void SysMutex__del__(void* self) {
    SysMutexObject* obj = (SysMutexObject*)self;

    if (obj->mutex) {
        // Unlock if locked
        if (obj->is_locked) {
            systhread_mutex_unlock(obj->mutex);
        }
        systhread_mutex_free(obj->mutex);
        obj->mutex = NULL;
    }
}

// ----------------------------------------------------------------------------
// SysMutex constructor

static bool SysMutex__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    SysMutexObject* obj = py_newobject(py_retval(), cls, 0, sizeof(SysMutexObject));
    obj->mutex = NULL;
    obj->is_locked = false;
    return true;
}

static bool SysMutex__init__(int argc, py_Ref argv) {
    SysMutexObject* self = py_touserdata(py_arg(0));

    if (self->mutex) {
        return RuntimeError("SysMutex: already initialized");
    }

    // Create mutex
    t_max_err err = systhread_mutex_new(&self->mutex, 0);
    if (err != MAX_ERR_NONE || self->mutex == NULL) {
        return ValueError("Failed to create mutex");
    }

    self->is_locked = false;

    py_newnone(py_retval());
    return true;
}

// ----------------------------------------------------------------------------
// SysMutex string representation

static bool SysMutex__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    SysMutexObject* self = py_touserdata(py_arg(0));

    char buf[256];
    snprintf(buf, sizeof(buf), "SysMutex(%p, locked=%s)",
             (void*)self->mutex, self->is_locked ? "True" : "False");

    py_newstr(py_retval(), buf);
    return true;
}

// ----------------------------------------------------------------------------
// SysMutex methods

// Lock mutex
static bool SysMutex_lock(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    SysMutexObject* self = py_touserdata(py_arg(0));

    if (self->mutex == NULL) {
        return ValueError("SysMutex: mutex is NULL");
    }

    // Not recursive: waiting for our own lock would freeze Max.
    if (self->is_locked) {
        return RuntimeError("SysMutex: already locked by this script");
    }

    t_max_err err = systhread_mutex_lock(self->mutex);
    if (err != MAX_ERR_NONE) {
        return ValueError("Failed to lock mutex");
    }

    self->is_locked = true;
    py_newnone(py_retval());
    return true;
}

// Unlock mutex
static bool SysMutex_unlock(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    SysMutexObject* self = py_touserdata(py_arg(0));

    if (self->mutex == NULL) {
        return ValueError("SysMutex: mutex is NULL");
    }

    if (!self->is_locked) {
        return ValueError("SysMutex: mutex is not locked");
    }

    t_max_err err = systhread_mutex_unlock(self->mutex);
    if (err != MAX_ERR_NONE) {
        return ValueError("Failed to unlock mutex");
    }

    self->is_locked = false;
    py_newnone(py_retval());
    return true;
}

// Try lock (non-blocking)
static bool SysMutex_trylock(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    SysMutexObject* self = py_touserdata(py_arg(0));

    if (self->mutex == NULL) {
        return ValueError("SysMutex: mutex is NULL");
    }

    t_max_err err = systhread_mutex_trylock(self->mutex);
    bool success = (err == MAX_ERR_NONE);

    if (success) {
        self->is_locked = true;
    }

    py_newbool(py_retval(), success);
    return true;
}

// Check if mutex is locked
static bool SysMutex_is_locked(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    SysMutexObject* self = py_touserdata(py_arg(0));

    py_newbool(py_retval(), self->is_locked);
    return true;
}

// Get pointer (for advanced use)
static bool SysMutex_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    SysMutexObject* self = py_touserdata(py_arg(0));

    py_newint(py_retval(), (py_i64)self->mutex);
    return true;
}

#endif // API_SYSTHREAD_H
