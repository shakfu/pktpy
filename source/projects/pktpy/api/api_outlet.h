// api_outlet.h
// Outlet wrapper for pktpy API

#ifndef API_OUTLET_H
#define API_OUTLET_H

#include <limits.h>

#include "api_common.h"
#include "api_atomarray.h"


// ----------------------------------------------------------------------------
// Outlet wrapper

typedef struct {
    void* outlet;
    bool owns_outlet;
} OutletObject;

// Outlet.__new__
static bool Outlet__new__(int argc, py_Ref argv) {
    OutletObject* self = py_newobject(py_retval(), g_outlet_type, 0, sizeof(OutletObject));
    self->outlet = NULL;
    self->owns_outlet = false;
    return true;
}

// Outlet() is null until wrap(). Outlet(owner_ptr, type) adds an outlet on the
// owner's right; type "" makes an untyped one.
static bool Outlet__init__(int argc, py_Ref argv) {
    if (argc != 1 && argc != 3) {
        return TypeError("Outlet() takes 0 or 2 arguments (owner_ptr, type), got %d", argc - 1);
    }
    if (argc == 3) {
        API_MAIN_THREAD_ONLY();
        PY_CHECK_ARG_TYPE(1, tp_int);   // owner pointer
        PY_CHECK_ARG_TYPE(2, tp_str);   // outlet type
        py_i64 owner_ptr = py_toint(py_arg(1));
        if (owner_ptr == 0) {
            return ValueError("Outlet: owner_ptr is 0");
        }
        const char* type_str = py_tostr(py_arg(2));
        OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));
        api_dynlet((void*)owner_ptr, "dynlet_begin");
        self->outlet = outlet_append((t_object*)owner_ptr, type_str[0] ? gensym(type_str) : NULL, NULL);
        api_dynlet((void*)owner_ptr, "dynlet_end");
        self->owns_outlet = true;
    }

    py_newnone(py_retval());
    return true;
}

// Outlet.wrap(outlet_ptr)
static bool Outlet_wrap(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    PY_CHECK_ARG_TYPE(1, tp_int);
    if (py_toint(py_arg(1)) == 0) {
        return ValueError("Cannot wrap null pointer");
    }
    OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));
    self->outlet = (void*)py_toint(py_arg(1));
    self->owns_outlet = false;
    py_newnone(py_retval());
    return true;
}

// Outlet.__del__
static void Outlet__del__(void* ud) {
    OutletObject* outlet_obj = (OutletObject*)ud;
    // Note: Outlets are typically freed by Max when object is freed
    // We don't manually free them
    outlet_obj->outlet = NULL;
}

// Outlet.__repr__
static bool Outlet__repr__(int argc, py_Ref argv) {
    OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));
    char buf[128];
    snprintf(buf, sizeof(buf), "Outlet(ptr=0x%llx)", (unsigned long long)self->outlet);
    py_newstr(py_retval(), buf);
    return true;
}

// Outlet.bang()
static bool Outlet_bang(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));

    if (self->outlet == NULL) {
        return RuntimeError("Outlet is null");
    }

    outlet_bang((t_outlet*)self->outlet);

    py_newnone(py_retval());
    return true;
}

// Outlet.int(value)
static bool Outlet_int(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    PY_CHECK_ARG_TYPE(1, tp_int);
    OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));

    if (self->outlet == NULL) {
        return RuntimeError("Outlet is null");
    }

    py_i64 value = py_toint(py_arg(1));
    outlet_int((t_outlet*)self->outlet, (t_atom_long)value);

    py_newnone(py_retval());
    return true;
}

// Outlet.float(value)
static bool Outlet_float(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));

    if (self->outlet == NULL) {
        return RuntimeError("Outlet is null");
    }

    API_ARG_FLOAT(1, value);
    outlet_float((t_outlet*)self->outlet, value);

    py_newnone(py_retval());
    return true;
}

// New atoms from n values, or NULL with an exception set. A single AtomArray,
// list or tuple gives its items. Copied: the output can re-enter Python and
// change the source.
static t_atom* outlet_new_atoms(int n, py_Ref values, short* ac) {
    t_atom* av = NULL;
    long count = n;

    if (n == 1 && py_istype(values, g_atomarray_type)) {
        t_atomarray* aa = atomarray_live(values);
        if (!aa) {
            return NULL;
        }
        atomarray_getatoms(aa, &count, &av);
    } else if (n == 1 && py_islist(values)) {
        count = py_list_len(values);
        values = py_list_data(values);
    } else if (n == 1 && py_istuple(values)) {
        count = py_tuple_len(values);
        values = py_tuple_data(values);
    }

    if (count > SHRT_MAX) {
        ValueError("cannot output more than %d atoms", SHRT_MAX);
        return NULL;
    }
    t_atom* atoms = api_new_atoms((int)count);
    if (!atoms) {
        RuntimeError("out of memory");
        return NULL;
    }
    for (long i = 0; i < count; i++) {
        if (av) {
            atoms[i] = av[i];
        } else if (!py_to_atom(&values[i], atoms + i)) {
            TypeError("cannot output '%t': expected int, float, bool, str, Symbol or Atom",
                      py_typeof(&values[i]));
            sysmem_freeptr(atoms);
            return NULL;
        }
    }
    *ac = (short)count;
    return atoms;
}

// Outlet.list(values): an AtomArray, list or tuple
static bool Outlet_list(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));

    if (self->outlet == NULL) {
        return RuntimeError("Outlet is null");
    }
    if (!py_istype(py_arg(1), g_atomarray_type) && !py_islist(py_arg(1)) && !py_istuple(py_arg(1))) {
        return TypeError("list(): expected AtomArray, list or tuple, got '%t'", py_typeof(py_arg(1)));
    }

    short ac;
    t_atom* av = outlet_new_atoms(1, py_arg(1), &ac);
    if (!av) {
        return false;
    }
    outlet_list((t_outlet*)self->outlet, NULL, ac, av);
    sysmem_freeptr(av);

    py_newnone(py_retval());
    return true;
}

// Outlet.anything(selector, *args), or (selector, values) as for list()
static bool Outlet_anything(int argc, py_Ref argv) {
    if (argc < 2) {
        return TypeError("anything() needs a selector");
    }
    OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));

    if (self->outlet == NULL) {
        return RuntimeError("Outlet is null");
    }

    // selector: str or Symbol
    t_symbol* sym;
    if (py_isstr(py_arg(1))) {
        sym = gensym(py_tostr(py_arg(1)));
    } else if (py_istype(py_arg(1), g_symbol_type)) {
        sym = ((SymbolObject*)py_touserdata(py_arg(1)))->sym;
    } else {
        return TypeError("anything(): selector must be str or Symbol");
    }

    short ac;
    t_atom* av = outlet_new_atoms(argc - 2, py_arg(2), &ac);
    if (!av) {
        return false;
    }
    outlet_anything((t_outlet*)self->outlet, sym, ac, av);
    sysmem_freeptr(av);

    py_newnone(py_retval());
    return true;
}

// Outlet.pointer()
static bool Outlet_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    OutletObject* self = (OutletObject*)py_touserdata(py_arg(0));
    py_newint(py_retval(), (py_i64)self->outlet);
    return true;
}

// ----------------------------------------------------------------------------
// For pktpy_ext: a script's `_outlets`

// A tuple of Outlets for n Max outlets.
static inline void outlets_new(py_OutRef out, void** outlets, int n) {
    py_newtuple(out, n);
    for (int i = 0; i < n; i++) {
        OutletObject* obj = py_newobject(py_tuple_getitem(out, i), g_outlet_type, 0, sizeof(OutletObject));
        obj->outlet = outlets[i];
        obj->owns_outlet = false;
    }
}

// Make each Outlet null, so a script still running raises instead of using a
// freed outlet.
static inline void outlets_detach(py_Ref tuple) {
    for (int i = 0; i < py_tuple_len(tuple); i++) {
        ((OutletObject*)py_touserdata(py_tuple_getitem(tuple, i)))->outlet = NULL;
    }
}

#endif // API_OUTLET_H