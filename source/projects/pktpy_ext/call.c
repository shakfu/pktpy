// call.c: see call.h.
//
// Arguments go on pocketpy's stack, not in registers: there are only 14
// (py_getreg does not check), and 8-13 are the VM's own temporaries.

#include "call.h"
#include "convert.h"
#include "object_module.h"

#include <string.h>

void pktpy_ext_set_inlet(const char* instance, long inlet)
{
    // Looked up each time: the script may rebind globals during a call.
    py_GlobalRef self = py_getglobal(py_name(instance));
    if (self == NULL) {
        return;
    }
    py_StackRef v = py_pushtmp();
    py_newint(v, inlet);
    py_setdict(self, py_name("inlet"), v);
    py_pop();
}

static void push_atom(const t_atom* a)
{
    py_StackRef arg = py_pushtmp();
    switch (a->a_type) {
        case A_LONG:
            py_newint(arg, a->a_w.w_long);
            break;
        case A_FLOAT:
            py_newfloat(arg, a->a_w.w_float);
            break;
        case A_SYM:
            py_newstr(arg, a->a_w.w_sym->s_name);
            break;
        default:
            py_newnone(arg);
            break;
    }
}

t_pktpy_ext_call pktpy_ext_call(const char* instance, const char* name, long inlet,
                                long restore, long argc, const t_atom* argv)
{
    py_GlobalRef self = py_getglobal(py_name(instance));
    if (self == NULL || argc < 0 || argc > PKTPY_EXT_MAX_ARGS) {
        return PKTPY_EXT_FAILED;
    }

    py_StackRef p0 = py_peek(0);
    py_push(self);
    if (!py_pushmethod(py_name(name))) {
        py_pop();
        return PKTPY_EXT_MISSING;
    }
    for (long i = 0; i < argc; i++) {
        push_atom(argv + i);
    }

    pktpy_ext_set_inlet(instance, inlet);
    bool ok = py_vectorcall((uint16_t)argc, 0);
    pktpy_ext_set_inlet(instance, restore);

    if (!ok) {
        py_printexc();
        py_clearexc(p0);
        return PKTPY_EXT_FAILED;
    }
    return PKTPY_EXT_CALLED;
}

// The value to atoms; raises if it does not fit.
static bool value_to_atoms(py_Ref value, t_atom* out, long* count, t_symbol* (*sym)(const char*))
{
    if (py_isnone(value)) {
        return true;
    }
    int len = pktpy_seq_len(value);
    if (len < 0) {
        py_StackRef one = py_pushtmp();
        *py_newtuple(one, 1) = *value;
        len = 1;
        value = one;
    }
    if (len > PKTPY_EXT_MAX_ARGS) {
        return ValueError("getvalue: at most %d items, got %d", PKTPY_EXT_MAX_ARGS, len);
    }
    if (pktpy_seq_to_atoms(value, out, len, sym) != len) {
        return TypeError("getvalue: return int, float, bool or str, or a list of them");
    }
    *count = len;
    return true;
}

t_pktpy_ext_call pktpy_ext_getvalue(const char* instance, long inlet, t_atom* out, long* count,
                                    t_symbol* (*sym)(const char*))
{
    *count = 0;
    t_pktpy_ext_call r = pktpy_ext_call(instance, "getvalue", inlet, inlet, 0, NULL);
    if (r != PKTPY_EXT_CALLED) {
        return r;
    }
    py_StackRef p0 = py_peek(0);
    py_push(py_retval());
    bool ok = value_to_atoms(py_peek(-1), out, count, sym);
    if (!ok) {
        py_printexc();
    }
    py_clearexc(p0);
    return ok ? PKTPY_EXT_CALLED : PKTPY_EXT_FAILED;
}

// ----------------------------------------------------------------------------
// pktpy_ext_exec

#define MARKED "__pktpy_ext_external_class__"  // set by @api.external
#define NAMED  "External"

// @api.external sets MARKED in __main__, since a native function does not know
// which script called it. NAMED is in the script's module.

// Push `name` of `mod` (nil if unset) and delete it.
static void take_name(py_GlobalRef mod, const char* name)
{
    py_Ref v = py_getdict(mod, py_name(name));
    if (v == NULL) {
        py_pushnil();
        return;
    }
    py_push(v);
    py_deldict(mod, py_name(name));
}

// Put `old` back if the script did not set `name`.
static void restore_name(py_GlobalRef mod, const char* name, py_StackRef old)
{
    if (!py_isnil(old) && py_getdict(mod, py_name(name)) == NULL) {
        py_setdict(mod, py_name(name), old);
    }
}

static bool is_imported_class(py_StackRef cls)
{
    if (py_isnil(cls)) {
        return false;
    }
    py_StackRef p0 = py_peek(0);
    if (!py_getattr(cls, py_name("__module__"))) {
        py_clearexc(p0);
        return false;
    }
    return py_isstr(py_retval()) && !object_module_is_path(py_tostr(py_retval()));
}

bool pktpy_ext_exec(const char* code, const char* filename, py_GlobalRef module)
{
    py_GlobalRef main = py_getmodule("__main__");
    take_name(main, MARKED);
    take_name(module, NAMED);
    py_StackRef old_named = py_peek(-1);
    py_StackRef old_marked = py_peek(-2);

    bool ok = py_exec(code, filename, EXEC_MODE, module);
    if (!ok) {
        py_printexc();
        py_clearexc(old_named + 1);
    } else {
        bool imported = is_imported_class(old_marked);
        py_Ref cls = py_getdict(main, py_name(MARKED));
        if (cls == NULL) {
            cls = py_getdict(module, py_name(NAMED));
        }
        if (cls == NULL && imported) {
            cls = old_marked;
        }
        if (cls != NULL) {
            py_assign(py_retval(), cls);
        } else {
            py_newnil(py_retval());
        }
    }

    restore_name(main, MARKED, old_marked);
    restore_name(module, NAMED, old_named);
    py_shrink(2);
    return ok;
}
