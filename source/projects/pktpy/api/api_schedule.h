// api_schedule.h
// Send messages out of outlets at a given scheduler time
//
// Python fills the queue. A C clock sends each message, on
// the scheduler thread with Overdrive on, so no Python runs at that moment.

#ifndef API_SCHEDULE_H
#define API_SCHEDULE_H

#include <math.h>

#include "api_common.h"
#include "api_outlet.h"

typedef struct ScheduleEvent {
    double at;       // scheduler time in ms
    uint64_t serial;
    void* outlet;
    t_symbol* message;
    short ac;
    t_atom* av;
    struct ScheduleEvent* next;
} ScheduleEvent;

static ScheduleEvent* g_schedule = NULL;  // by time, then by order of schedule()
static uint64_t g_schedule_serial = 0;
static t_systhread_mutex g_schedule_mutex = NULL;
static t_clock* g_schedule_clock = NULL;

static void schedule_free(ScheduleEvent* e) {
    sysmem_freeptr(e->av);
    free(e);
}

// Set the clock for the first event. Call with the mutex held.
static void schedule_arm(void) {
    if (g_schedule) {
        double now;
        clock_getftime(&now);
        clock_fdelay(g_schedule_clock, fmax(g_schedule->at - now, 0));
    } else {
        clock_unset(g_schedule_clock);
    }
}

static void schedule_send(const ScheduleEvent* e) {
    t_outlet* outlet = (t_outlet*)e->outlet;
    long type = e->ac == 1 ? atom_gettype(e->av) : A_NOTHING;
    bool number = type == A_LONG || type == A_FLOAT;

    if (e->message == gensym("bang") && e->ac == 0) {
        outlet_bang(outlet);
    } else if (e->message == gensym("int") && number) {
        outlet_int(outlet, atom_getlong(e->av));
    } else if (e->message == gensym("float") && number) {
        outlet_float(outlet, atom_getfloat(e->av));
    } else if (e->message == gensym("list")) {
        outlet_list(outlet, NULL, e->ac, e->av);
    } else {
        outlet_anything(outlet, e->message, e->ac, e->av);
    }
}

// Clock: send what is due. The mutex is not held during output, which can
// re-enter schedule(). Events added meanwhile wait for the next tick, so an
// event that schedules itself for now cannot loop here.
static void schedule_tick(void* unused) {
    systhread_mutex_lock(g_schedule_mutex);
    uint64_t last = g_schedule_serial;
    double now;
    clock_getftime(&now);
    // The clock can round to just before the event.
    while (g_schedule && g_schedule->at <= now + 0.001 && g_schedule->serial <= last) {
        ScheduleEvent* e = g_schedule;
        g_schedule = e->next;
        systhread_mutex_unlock(g_schedule_mutex);
        schedule_send(e);
        schedule_free(e);
        systhread_mutex_lock(g_schedule_mutex);
    }
    schedule_arm();
    systhread_mutex_unlock(g_schedule_mutex);
}

// Drop the events of an outlet. Call before deleting it. Returns the count.
static int schedule_cancel(void* outlet) {
    int n = 0;
    systhread_mutex_lock(g_schedule_mutex);
    for (ScheduleEvent** p = &g_schedule; *p;) {
        ScheduleEvent* e = *p;
        if (e->outlet == outlet) {
            *p = e->next;
            schedule_free(e);
            n++;
        } else {
            p = &e->next;
        }
    }
    if (n) {
        schedule_arm();
    }
    systhread_mutex_unlock(g_schedule_mutex);
    return n;
}

// Call when `owner` is freed, while it still has its outlets.
static void schedule_release(void* owner) {
    long n = outlet_count((t_object*)owner);
    for (long i = 0; i < n; i++) {
        schedule_cancel(outlet_nth((t_object*)owner, i));
    }
}

static bool schedule_outlet_arg(py_Ref arg, void** outlet) {
    if (!py_checktype(arg, g_outlet_type)) {
        return false;
    }
    *outlet = ((OutletObject*)py_touserdata(arg))->outlet;
    return *outlet ? true : RuntimeError("Outlet is null");
}

// api.schedule(time, outlet, message, *args)
static bool api_schedule(int argc, py_Ref argv) {
    if (argc < 3) {
        return TypeError("schedule() takes a time, an Outlet, a message and its arguments");
    }
    py_f64 at;
    void* outlet;
    if (!py_castfloat(py_arg(0), &at) || !schedule_outlet_arg(py_arg(1), &outlet)) {
        return false;
    }
    if (!isfinite(at)) {
        return ValueError("schedule(): time must be finite");
    }
    t_symbol* message;
    if (py_isstr(py_arg(2))) {
        message = gensym(py_tostr(py_arg(2)));
    } else if (py_istype(py_arg(2), g_symbol_type)) {
        message = ((SymbolObject*)py_touserdata(py_arg(2)))->sym;
    } else {
        return TypeError("schedule(): message must be str or Symbol");
    }
    short ac;
    t_atom* av = outlet_new_atoms(argc - 3, py_arg(3), &ac);
    if (!av) {
        return false;
    }
    ScheduleEvent* e = malloc(sizeof(ScheduleEvent));
    if (!e) {
        sysmem_freeptr(av);
        return RuntimeError("out of memory");
    }

    systhread_mutex_lock(g_schedule_mutex);
    *e = (ScheduleEvent){at, ++g_schedule_serial, outlet, message, ac, av, NULL};
    ScheduleEvent** p = &g_schedule;
    while (*p && (*p)->at <= at) {
        p = &(*p)->next;
    }
    e->next = *p;
    *p = e;
    if (g_schedule == e) {
        schedule_arm();
    }
    systhread_mutex_unlock(g_schedule_mutex);

    py_newnone(py_retval());
    return true;
}

// api.unschedule(outlet): drop its pending events. Returns how many.
static bool api_unschedule(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    void* outlet;
    if (!schedule_outlet_arg(py_arg(0), &outlet)) {
        return false;
    }
    py_newint(py_retval(), schedule_cancel(outlet));
    return true;
}

#endif // API_SCHEDULE_H
