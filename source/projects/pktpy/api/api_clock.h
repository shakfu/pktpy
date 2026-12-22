// api_clock.h
// Clock wrapper for pktpy API
//
// The callback always runs on the main thread: pocketpy's VM pointer is
// thread-local and set only there. A tick on the scheduler thread (Overdrive
// on) sets a qelem instead, so the callback runs at the next main-thread pass,
// later than the clock time. Freeing the Clock frees the qelem, which cancels
// a pending callback.

#ifndef API_CLOCK_H
#define API_CLOCK_H

#include "api_common.h"


// ----------------------------------------------------------------------------
// Clock wrapper

typedef struct {
    t_clock* clock;
    t_qelem* qelem;
    py_TValue self;   // the Python object; slot 0 holds the callback
} ClockObject;

// Run the Python callback. Main thread only.
static void clock_run(ClockObject* clock_obj) {
    py_StackRef p0 = py_peek(0);
    py_push(py_getslot(&clock_obj->self, 0));
    py_pushnil();
    if (!py_vectorcall(0, 0)) {
        py_printexc();
        py_clearexc(p0);
    }
}

// Clock tick: main thread, or the scheduler thread with Overdrive on.
static void clock_tick(ClockObject* clock_obj) {
    if (systhread_ismainthread()) {
        clock_run(clock_obj);
    } else {
        qelem_set(clock_obj->qelem);
    }
}

// Clock.__new__
static bool Clock__new__(int argc, py_Ref argv) {
    ClockObject* self = py_newobject(py_retval(), g_clock_type, 1, sizeof(ClockObject));
    self->clock = NULL;
    self->qelem = NULL;
    return true;
}

// Clock.__init__(owner_ptr, callback); owner_ptr is unused, kept for compatibility
static bool Clock__init__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    PY_CHECK_ARG_TYPE(1, tp_int);
    if (!py_callable(py_arg(2))) {
        return TypeError("Clock: callback must be callable");
    }
    ClockObject* self = (ClockObject*)py_touserdata(py_arg(0));
    if (self->clock) {
        return RuntimeError("Clock: already initialized");
    }
    self->self = *py_arg(0);
    py_setslot(py_arg(0), 0, py_arg(2));
    self->clock = (t_clock*)clock_new(self, (method)clock_tick);
    self->qelem = (t_qelem*)qelem_new(self, (method)clock_run);

    py_newnone(py_retval());
    return true;
}

// Clock dtor: receives the userdata
static void Clock__del__(void* ud) {
    ClockObject* clock_obj = (ClockObject*)ud;
    if (clock_obj->clock) {
        clock_unset(clock_obj->clock);
        freeobject((t_object*)clock_obj->clock);
        clock_obj->clock = NULL;
    }
    if (clock_obj->qelem) {
        qelem_free(clock_obj->qelem);
        clock_obj->qelem = NULL;
    }
}

static ClockObject* clock_checked(py_Ref self) {
    ClockObject* clock_obj = (ClockObject*)py_touserdata(self);
    if (clock_obj->clock == NULL) {
        RuntimeError("Clock: not initialized");
        return NULL;
    }
    return clock_obj;
}

// Clock.__repr__
static bool Clock__repr__(int argc, py_Ref argv) {
    ClockObject* self = (ClockObject*)py_touserdata(py_arg(0));
    char buf[128];
    snprintf(buf, sizeof(buf), "Clock(active=%s)",
             self->clock ? "True" : "False");
    py_newstr(py_retval(), buf);
    return true;
}

// Clock.delay(milliseconds)
static bool Clock_delay(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    PY_CHECK_ARG_TYPE(1, tp_int);
    ClockObject* self = clock_checked(py_arg(0));
    if (self == NULL) {
        return false;
    }
    clock_delay(self->clock, (long)py_toint(py_arg(1)));
    py_newnone(py_retval());
    return true;
}

// Clock.fdelay(milliseconds)
static bool Clock_fdelay(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    py_f64 ms;
    if (!py_castfloat(py_arg(1), &ms)) {
        return false;
    }
    ClockObject* self = clock_checked(py_arg(0));
    if (self == NULL) {
        return false;
    }
    clock_fdelay(self->clock, ms);
    py_newnone(py_retval());
    return true;
}

// Clock.unset(): also drops a callback deferred from the scheduler thread
static bool Clock_unset(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    ClockObject* self = clock_checked(py_arg(0));
    if (self == NULL) {
        return false;
    }
    clock_unset(self->clock);
    qelem_unset(self->qelem);
    py_newnone(py_retval());
    return true;
}

// Clock.pointer()
static bool Clock_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    ClockObject* self = (ClockObject*)py_touserdata(py_arg(0));
    py_newint(py_retval(), (py_i64)self->clock);
    return true;
}


#endif // API_CLOCK_H
