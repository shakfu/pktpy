// deferred.h: Python calls kept alive until Max runs them, without calling Max
// (testable headless).
//
// Each call is stored in the dict `_deferred` of `module`, keyed by an int id,
// so pocketpy's GC sees it. Max's defer carries only the id.
#ifndef PKTPY_DEFERRED_H
#define PKTPY_DEFERRED_H

#include "pocketpy.h"

// Store callback(*argv[0:argc]); return its id, or -1 if storing raised.
py_i64 pktpy_deferred_store(py_Ref module, py_Ref callback, int argc, py_Ref argv);

// Remove call `id` and run it. 1: ran; 0: no such id; -1: it raised (printed
// and cleared). The stack is left as it was.
int pktpy_deferred_run(py_Ref module, py_i64 id);

// Number of calls stored and not yet run.
int pktpy_deferred_pending(py_Ref module);

#endif
