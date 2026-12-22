// call.h: call a script method with Max atoms, without calling Max (testable headless).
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

// Set self.inlet on the global `instance`, if it exists.
void pktpy_ext_set_inlet(const char* instance, long inlet);

#endif
