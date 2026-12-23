// api_preset.h
// Save an object's state in Max's [preset]
//
// When [preset] stores a slot it sends "preset" to each object connected to its
// left outlet. The object answers with messages, which [preset] sends back to
// it on recall. Outside that exchange Max ignores these calls, so they raise.

#ifndef API_PRESET_H
#define API_PRESET_H

#include "api_common.h"
#include "api_message.h"
#include "../preset_call.h"

static API_THREAD_LOCAL bool g_preset_storing = false;

// Set while an external handles "preset". Returns the previous value to restore.
static bool api_set_preset_storing(bool storing) {
    bool prev = g_preset_storing;
    g_preset_storing = storing;
    return prev;
}

static bool preset_owner_arg(py_Ref arg, t_object** owner) {
    if (!py_checktype(arg, tp_int)) {
        return false;
    }
    *owner = (t_object*)py_toint(arg);
    if (!*owner) {
        return ValueError("owner pointer is 0");
    }
    if (!g_preset_storing) {
        return RuntimeError("only valid while [preset] stores: call it from the preset handler");
    }
    return true;
}

// Max reads preset integers as 32-bit and would cut larger ones.
static bool preset_check_int(py_i64 n) {
    if (n < INT32_MIN || n > INT32_MAX) {
        return ValueError("[preset] stores 32-bit integers, got %i", n);
    }
    return true;
}

// preset_store(owner, message, *args): recall sends the message with args
static bool preset_store_func(int argc, py_Ref argv) {
    if (argc < 2) {
        return TypeError("preset_store() takes an owner, a message and its arguments");
    }
    t_object* owner;
    if (!preset_owner_arg(py_arg(0), &owner)) {
        return false;
    }
    t_symbol* message;
    if (py_isstr(py_arg(1))) {
        message = gensym(py_tostr(py_arg(1)));
    } else if (py_istype(py_arg(1), g_symbol_type)) {
        message = ((SymbolObject*)py_touserdata(py_arg(1)))->sym;
    } else {
        return TypeError("preset_store(): message must be str or Symbol");
    }

    short ac;
    t_atom* av = outlet_new_atoms(argc - 2, py_arg(2), &ac);
    if (!av) {
        return false;
    }
    char fmt[PRESET_MAX_ATOMS + 1] = "oss";
    int64_t slots[PRESET_MAX_ATOMS] = {(int64_t)owner, (int64_t)object_classname(owner),
                                       (int64_t)message};
    bool ok = ac <= PRESET_MAX_ATOMS - 3 ||
              ValueError("[preset] stores at most %d arguments, got %d", PRESET_MAX_ATOMS - 3, ac);
    for (int i = 0; ok && i < ac; i++) {
        char* letter = &fmt[i + 3];
        int64_t* slot = &slots[i + 3];
        double f;
        switch (atom_gettype(av + i)) {
            case A_LONG:
                *letter = 'l';
                *slot = atom_getlong(av + i);
                ok = preset_check_int(*slot);
                break;
            case A_FLOAT:
                *letter = 'f';
                f = atom_getfloat(av + i);
                memcpy(slot, &f, sizeof(f));
                break;
            case A_SYM:
                *letter = 's';
                *slot = (int64_t)atom_getsym(av + i);
                break;
            default:
                ok = TypeError("[preset] stores int, float and str arguments");
        }
    }
    sysmem_freeptr(av);
    if (!ok) {
        return false;
    }
    preset_call((preset_store_fn)preset_store, fmt, slots);
    py_newnone(py_retval());
    return true;
}

static bool preset_store_number(int argc, py_Ref argv, void (*store)(t_object*, t_atom_long)) {
    PY_CHECK_ARGC(2);
    PY_CHECK_ARG_TYPE(1, tp_int);
    t_object* owner;
    if (!preset_owner_arg(py_arg(0), &owner) || !preset_check_int(py_toint(py_arg(1)))) {
        return false;
    }
    store(owner, (t_atom_long)py_toint(py_arg(1)));
    py_newnone(py_retval());
    return true;
}

// preset_set(owner, n): recall sends "set n"
static bool preset_set_func(int argc, py_Ref argv) {
    return preset_store_number(argc, argv, preset_set);
}

// preset_int(owner, n): recall sends the int n
static bool preset_int_func(int argc, py_Ref argv) {
    return preset_store_number(argc, argv, preset_int);
}

// Get preset data symbol
static bool preset_get_data_symbol(int argc, py_Ref argv) {
    PY_CHECK_ARGC(0);

    // Return the preset_data symbol name
    py_newstr(py_retval(), "preset_data");
    return true;
}

#endif // API_PRESET_H
