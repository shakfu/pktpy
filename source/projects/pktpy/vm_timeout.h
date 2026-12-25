// vm_timeout.h: stop Python code that runs too long, without calling Max.
//
// A thread makes pocketpy's watchdog expire at the deadline, so the code raises
// TimeoutError at its next bytecode. The watchdog's own deadline is not used: it
// calls clock() for each bytecode (60 times slower), and on macOS clock() counts
// the CPU time of every thread.
//
// One native call is not interrupted unless it calls vm_timeout_check(), and code that catches Exception goes on.
#ifndef PKTPY_VM_TIMEOUT_H
#define PKTPY_VM_TIMEOUT_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool set;
    int vm;
    long ms;            // the enclosing run's
    int64_t deadline;
} vm_timeout;

// Around code run in the current VM. ms <= 0: no limit but that of an enclosing
// run, which always applies. Pair the calls on one thread, innermost first.
void vm_timeout_begin(vm_timeout* t, long ms);

// True if this run was stopped.
bool vm_timeout_end(vm_timeout* t);

// For long loops in C. False with TimeoutError if the running code is past its limit.
bool vm_timeout_check(void);

// The limit of the running code in the current VM, for callbacks it makes. 0: none.
long vm_timeout_current(void);

#endif
