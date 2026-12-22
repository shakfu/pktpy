// call.c: see call.h.
//
// Arguments go on pocketpy's stack, not in registers: there are only 14
// (py_getreg does not check), and 8-13 are the VM's own temporaries.

#include "call.h"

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
