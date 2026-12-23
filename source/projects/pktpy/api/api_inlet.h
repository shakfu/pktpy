// api_inlet.h
// Inlet and Proxy wrapper for pktpy API

#ifndef API_INLET_H
#define API_INLET_H

#include "api_common.h"

// ----------------------------------------------------------------------------
// Inlet wrapper - add inlets to a live Max object, on its right
//
// - proxy_new(): any message; proxy_getinlet() tells which inlet it came from
// - inlet_new(): any message, or only one
// - intin(), floatin(): a number arrives as the message in1-in9 or ft1-ft9
//
// SDK inlet_new, intin, floatin and proxy_new insert at index 1, which
// renumbers existing inlets. The *_append calls used here do not.

typedef struct {
    void* inlet;
    long inlet_num;  // For tracking inlet number with proxies
    bool is_proxy;
    bool owns_inlet;
} InletObject;

// Inlets made here. Max frees an owner's inlets but not its proxies.
typedef struct InletNode {
    void* owner;
    void* inlet;
    bool is_proxy;
    struct InletNode* next;
} InletNode;

static InletNode* g_inlets = NULL;

// Unlink the node for `inlet`, or any node of `owner` if inlet is NULL.
static InletNode* inlets_take(void* owner, void* inlet) {
    for (InletNode** p = &g_inlets; *p; p = &(*p)->next) {
        if (inlet ? (*p)->inlet == inlet : (*p)->owner == owner) {
            InletNode* node = *p;
            *p = node->next;
            return node;
        }
    }
    return NULL;
}

// Call when `owner` is freed.
static void inlets_release(void* owner) {
    InletNode* node;
    while ((node = inlets_take(owner, NULL))) {
        if (node->is_proxy) {
            object_free(node->inlet);
        }
        free(node);
    }
}

static bool Inlet__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    InletObject* wrapper = py_newobject(py_retval(), cls, 0, sizeof(InletObject));
    wrapper->inlet = NULL;
    wrapper->inlet_num = 0;
    wrapper->is_proxy = false;
    wrapper->owns_inlet = false;
    return true;
}

static bool Inlet__init__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    py_newnone(py_retval());
    return true;
}

static void Inlet__del__(void* self) {
    InletObject* wrapper = (InletObject*)self;
    // The inlet belongs to its Max object and stays when the wrapper is
    // collected; delete() removes it.
    wrapper->inlet = NULL;
}

static bool Inlet__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    InletObject* self = py_touserdata(py_arg(0));

    char buf[256];
    if (self->is_proxy) {
        snprintf(buf, sizeof(buf), "Inlet(proxy, num=%ld, ptr=%p)",
                 self->inlet_num, self->inlet);
    } else {
        snprintf(buf, sizeof(buf), "Inlet(ptr=%p)", self->inlet);
    }
    py_newstr(py_retval(), buf);
    return true;
}

// ----------------------------------------------------------------------------
// Module-level inlet creation functions

static bool inlet_owner_arg(py_Ref arg, void** owner) {
    API_MAIN_THREAD_ONLY();
    if (!py_checktype(arg, tp_int)) {
        return false;
    }
    *owner = (void*)py_toint(arg);
    return *owner ? true : ValueError("owner pointer is 0");
}

// Return an Inlet for a new inlet, or raise if inlet is NULL.
static bool inlet_added(void* owner, void* inlet, long num, bool is_proxy) {
    if (!inlet) {
        return RuntimeError("Failed to create inlet");
    }
    InletNode* node = malloc(sizeof(InletNode));
    if (!node) {
        return RuntimeError("out of memory");
    }
    *node = (InletNode){owner, inlet, is_proxy, g_inlets};
    g_inlets = node;

    InletObject* wrapper = py_newobject(py_retval(), g_inlet_type, 0, sizeof(InletObject));
    wrapper->inlet = inlet;
    wrapper->inlet_num = num;
    wrapper->is_proxy = is_proxy;
    wrapper->owns_inlet = true;
    return true;
}

// The inlet accepts message `in` and sends it to owner as `out`; NULL is any.
static bool inlet_add(void* owner, const char* in, const char* out, long num) {
    api_dynlet(owner, "dynlet_begin");
    void* inlet = inlet_append((t_object*)owner, owner, in ? gensym(in) : NULL, out ? gensym(out) : NULL);
    api_dynlet(owner, "dynlet_end");
    return inlet_added(owner, inlet, num, false);
}

// api.inlet_new(owner, message=None): accepts any message, or only `message`
static bool api_inlet_new(int argc, py_Ref argv) {
    void* owner;
    const char* msg = NULL;
    if (!inlet_owner_arg(py_arg(0), &owner)) {
        return false;
    }
    if (!py_isnone(py_arg(1))) {
        PY_CHECK_ARG_TYPE(1, tp_str);
        msg = py_tostr(py_arg(1));
    }
    return inlet_add(owner, msg, msg, inlet_count((t_object*)owner));
}

static bool inlet_add_number(int argc, py_Ref argv, const char* in, const char* prefix) {
    PY_CHECK_ARGC(2);
    PY_CHECK_ARG_TYPE(1, tp_int);
    void* owner;
    if (!inlet_owner_arg(py_arg(0), &owner)) {
        return false;
    }
    py_i64 n = py_toint(py_arg(1));
    if (n < 1 || n > 9) {
        return ValueError("Inlet number must be between 1 and 9");
    }
    char out[8];
    snprintf(out, sizeof(out), "%s%d", prefix, (int)n);
    return inlet_add(owner, in, out, (long)n);
}

// api.intin(owner, n): an int arrives as the message in<n>
static bool api_intin(int argc, py_Ref argv) {
    return inlet_add_number(argc, argv, "int", "in");
}

// api.floatin(owner, n): a float arrives as the message ft<n>
static bool api_floatin(int argc, py_Ref argv) {
    return inlet_add_number(argc, argv, "float", "ft");
}

// api.proxy_new(owner, id=None, stuffloc=0): id defaults to the inlet's index
static bool api_proxy_new(int argc, py_Ref argv) {
    void* owner;
    if (!inlet_owner_arg(py_arg(0), &owner)) {
        return false;
    }
    PY_CHECK_ARG_TYPE(2, tp_int);
    long id = inlet_count((t_object*)owner);
    if (!py_isnone(py_arg(1))) {
        PY_CHECK_ARG_TYPE(1, tp_int);
        id = (long)py_toint(py_arg(1));
    }
    api_dynlet(owner, "dynlet_begin");
    void* proxy = proxy_append((t_object*)owner, id, (long*)py_toint(py_arg(2)));
    api_dynlet(owner, "dynlet_end");
    return inlet_added(owner, proxy, id, true);
}

// api.proxy_getinlet(owner_ptr) -> int
// Get the inlet number where a message was received
static bool api_proxy_getinlet(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    PY_CHECK_ARG_TYPE(0, tp_int);

    py_i64 owner_ptr = py_toint(py_arg(0));
    long inlet_num = proxy_getinlet((t_object*)owner_ptr);

    py_newint(py_retval(), inlet_num);
    return true;
}

// api.inlet_count(owner_ptr) -> int
// Get the number of inlets for an object
static bool api_inlet_count(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    PY_CHECK_ARG_TYPE(0, tp_int);

    py_i64 owner_ptr = py_toint(py_arg(0));
    long count = inlet_count((t_object*)owner_ptr);

    py_newint(py_retval(), count);
    return true;
}

// api.inlet_nth(owner_ptr, index) -> Inlet or None
// Get the nth inlet (0-indexed)
static bool api_inlet_nth(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    PY_CHECK_ARG_TYPE(0, tp_int);
    PY_CHECK_ARG_TYPE(1, tp_int);

    py_i64 owner_ptr = py_toint(py_arg(0));
    long index = (long)py_toint(py_arg(1));

    void* inlet = inlet_nth((t_object*)owner_ptr, index);

    if (!inlet) {
        py_newnone(py_retval());
        return true;
    }

    InletObject* wrapper = py_newobject(py_retval(), g_inlet_type, 0, sizeof(InletObject));
    wrapper->inlet = inlet;
    wrapper->inlet_num = index;
    wrapper->is_proxy = false;
    wrapper->owns_inlet = false;  // We don't own it, just wrapping existing

    return true;
}

// ----------------------------------------------------------------------------
// Inlet object methods

// Method: delete()
// Delete this inlet (if we own it)
static bool Inlet_delete(int argc, py_Ref argv) {
    API_MAIN_THREAD_ONLY();
    PY_CHECK_ARGC(1);
    InletObject* self = py_touserdata(py_arg(0));

    if (!self->inlet) {
        return RuntimeError("Inlet is null");
    }

    if (!self->owns_inlet) {
        return RuntimeError("Cannot delete inlet we don't own");
    }

    InletNode* node = inlets_take(NULL, self->inlet);
    self->inlet = NULL;
    if (!node) {
        return RuntimeError("Inlet's object was deleted");
    }
    void* owner = node->owner;
    api_dynlet(owner, "dynlet_begin");
    if (node->is_proxy) {
        proxy_delete(node->inlet);
    } else {
        inlet_delete(node->inlet);
    }
    api_dynlet(owner, "dynlet_end");
    free(node);
    self->owns_inlet = false;

    py_newnone(py_retval());
    return true;
}

// Method: pointer() -> int
// Get pointer to inlet
static bool Inlet_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    InletObject* self = py_touserdata(py_arg(0));
    py_newint(py_retval(), (py_i64)self->inlet);
    return true;
}

// Method: get_num() -> int
// Get inlet number
static bool Inlet_get_num(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    InletObject* self = py_touserdata(py_arg(0));
    py_newint(py_retval(), self->inlet_num);
    return true;
}

// Method: is_proxy() -> bool
// Check if this is a proxy inlet
static bool Inlet_is_proxy(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    InletObject* self = py_touserdata(py_arg(0));
    py_newbool(py_retval(), self->is_proxy);
    return true;
}

// Method: is_null() -> bool
// Check if inlet pointer is null
static bool Inlet_is_null(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    InletObject* self = py_touserdata(py_arg(0));
    py_newbool(py_retval(), self->inlet == NULL);
    return true;
}

#endif // API_INLET_H
