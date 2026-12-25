// api_object_module.h
// The module of each Max object, cleared after the last object that uses it is freed

#ifndef API_OBJECT_MODULE_H
#define API_OBJECT_MODULE_H

#include "api_vm.h"
#include "object_module.h"

static t_qelem* g_modules_qelem = NULL;  // NULL before the first object and after quit

static void modules_collect(void* unused) {
    static const int vms[] = {VM_MAIN, VM_SCHEDULER};
    for (int i = 0; i < 2; i++) {
        if (object_module_retired(vms[i])) {
            int prev = api_vm_enter(vms[i]);
            object_module_collect();
            api_vm_leave(vms[i], prev);
        }
    }
}

// The module of a new object, in the current VM. name: its @namespace.
static py_GlobalRef modules_take(t_symbol* name) {
    if (!g_modules_qelem) {
        g_modules_qelem = (t_qelem*)qelem_new(NULL, (method)modules_collect);
    }
    return object_module_take(name->s_name);
}

// Call when the object is freed.
static void modules_release(py_GlobalRef mod) {
    object_module_retire(mod);
    if (g_modules_qelem) {
        qelem_set(g_modules_qelem);
    }
}

// Call before py_finalize().
static void modules_quit(void) {
    if (g_modules_qelem) {
        qelem_free(g_modules_qelem);
        g_modules_qelem = NULL;
    }
}

#endif // API_OBJECT_MODULE_H
