// api_vm.h
// Which pocketpy interpreter (VM) runs, and on which thread
//
// VM_MAIN runs only on the main thread. VM_SCHEDULER runs the pktpy_ext objects
// made with @thread scheduler, on the scheduler thread or the main thread, one
// at a time under a mutex. The two share no Python objects.
//
// The scheduler thread never enters VM_MAIN, so it never waits for a script
// that blocks the main thread.

#ifndef API_VM_H
#define API_VM_H

#include "ext.h"
#include "ext_systhread.h"
#include "pocketpy.h"
#include "vm_timeout.h"

#define VM_MAIN      0
#define VM_SCHEDULER 15  // the last: pkpy.ComputeThread users start from 1

#ifdef _MSC_VER
    #define API_THREAD_LOCAL __declspec(thread)
#else
    #define API_THREAD_LOCAL _Thread_local
#endif

static t_systhread_mutex g_vm_mutex = NULL;       // guards VM_SCHEDULER
static t_systhread_mutex g_callback_mutex = NULL; // guards g_retired and Callback.obj

// The VM entered on this thread, or -1. Not py_currentvm(): on a thread without
// a VM that returns the first unused index.
static API_THREAD_LOCAL int g_vm_current = -1;

// Enter a VM before any py_ call. Returns the value for api_vm_leave().
static int api_vm_enter(int vm) {
    int prev = g_vm_current;
    if (vm == VM_SCHEDULER) {
        systhread_mutex_lock(g_vm_mutex);
    }
    py_switchvm(vm);
    g_vm_current = vm;
    return prev;
}

static void api_vm_leave(int vm, int prev) {
    if (prev >= 0) {
        py_switchvm(prev);
    }
    g_vm_current = prev;
    if (vm == VM_SCHEDULER) {
        systhread_mutex_unlock(g_vm_mutex);
    }
}

// Whether this thread may enter a VM now.
static bool api_vm_allowed(int vm) {
    return vm == VM_SCHEDULER || systhread_ismainthread();
}

// For functions that Max allows only on the main thread.
#define API_MAIN_THREAD_ONLY()                                                            \
    if (!systhread_ismainthread()) {                                                      \
        return RuntimeError("only allowed on the main thread; use api.defer()");          \
    }

// ----------------------------------------------------------------------------
// Callbacks from Max to a Python object
//
// One thread can free the object while its callback, on another, waits for the
// VM. So Max holds a Callback, whose `obj` is NULL once the object is gone.
// Retired Callbacks are reused only after RETIRED_MIN others.

#define RETIRED_MIN 1024

typedef struct Callback {
    void* obj;
    int vm;
    long timeout;       // of the code that made the object, in ms; 0: none
    struct Callback* next;
} Callback;

static Callback* g_retired = NULL;
static Callback* g_retired_last = NULL;
static int g_retired_count = 0;

// For an object of the current VM. NULL if out of memory.
static Callback* callback_new(void* obj) {
    Callback* cb = NULL;
    systhread_mutex_lock(g_callback_mutex);
    if (g_retired_count > RETIRED_MIN) {
        cb = g_retired;
        g_retired = cb->next;
        g_retired_count--;
    }
    systhread_mutex_unlock(g_callback_mutex);
    if (!cb && !(cb = malloc(sizeof(Callback)))) {
        return NULL;
    }
    *cb = (Callback){obj, py_currentvm(), vm_timeout_current(), NULL};
    return cb;
}

// Call first in the object's destructor.
static void callback_retire(Callback* cb) {
    systhread_mutex_lock(g_callback_mutex);
    cb->obj = NULL;
    cb->next = NULL;
    if (g_retired) {
        g_retired_last->next = cb;
    } else {
        g_retired = cb;
    }
    g_retired_last = cb;
    g_retired_count++;
    systhread_mutex_unlock(g_callback_mutex);
}

#endif // API_VM_H
