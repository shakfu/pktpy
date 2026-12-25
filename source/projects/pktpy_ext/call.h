// call.h: run a script and call its methods, without calling Max (testable headless).
#ifndef PKTPY_EXT_CALL_H
#define PKTPY_EXT_CALL_H

#include "ext.h"
#include "pocketpy.h"

#define PKTPY_EXT_MAX_ARGS 255

typedef enum {
    PKTPY_EXT_CALLED,   // the method ran
    PKTPY_EXT_MISSING,  // the class has no such method: nothing ran
    PKTPY_EXT_FAILED,   // the method raised: printed and cleared
} t_pktpy_ext_call;

// Call method `name` of the global `instance` with argv (at most
// PKTPY_EXT_MAX_ARGS). self.inlet is `inlet` during the call and `restore`
// after it. Atoms other than int, float and symbol become None.
t_pktpy_ext_call pktpy_ext_call(const char* instance, const char* name, long inlet,
                                long restore, long argc, const t_atom* argv);

// Call getvalue() of the global `instance` and write its result to `out`
// (PKTPY_EXT_MAX_ARGS atoms): one int, float, bool or str, or a list or tuple of
// them. *count is 0 if it returned None or did not run. `sym` is gensym in Max.
t_pktpy_ext_call pktpy_ext_getvalue(const char* instance, long inlet, t_atom* out, long* count,
                                    t_symbol* (*sym)(const char*));

// Set self.inlet on the global `instance`, if it exists.
void pktpy_ext_set_inlet(const char* instance, long inlet);

// Run a script in `module`. True if it ran: py_retval() is its external class,
// or nil if it has none. False if it raised: printed and cleared.
//
// The class is the one marked @api.external, else the one named External. Only
// names this run set count: a reload runs in the same module. The exception is a
// marked class from an imported module: a module runs once, so a later run
// does not mark it again.
bool pktpy_ext_exec(const char* code, const char* filename, py_GlobalRef module);

#endif
