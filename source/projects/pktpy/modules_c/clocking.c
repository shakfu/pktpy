// clocking.c: _clocking, the C variant of modules/clocking.py, with the same algorithms.
//
// Public attributes are in the object's __dict__, so scripts can set them. stop() and
// step_ms are looked up, so that a subclass can override them.

#include "cmod.h"

#define POLL 20.0
#define TOLERANCE 10.0
#define TICKS_PER_BEAT 480

typedef struct {
    double next;            // time of step n, without swing
    bool anchored;          // transport: next is based on the four values below
    double time, ticks, bpm, length;
    bool parked;            // the transport was last seen stopped at parked_ticks
    double parked_ticks;
} Metro;

static py_Name N_api, N_step, N_bpm, N_division, N_swing, N_lookahead, N_transport, N_running, N_n,
    N_outlets, N_clock, N_refill, N_Clock, N_getftime, N_schedule, N_unschedule, N_fdelay, N_unset,
    N_pointer, N_getstate, N_getticks, N_tempo, N_stop, N_own_stop, N_step_ms, N_own_step_ms;

static bool attr(py_Ref self, py_Name name, py_TValue* out)
{
    py_ItemRef v = py_getdict(self, name);
    if (!v) return AttributeError(self, name);
    *out = *v;
    return true;
}

static bool attr_float(py_Ref self, py_Name name, double* out)
{
    py_TValue v;
    return attr(self, name, &v) && py_castfloat(&v, out);
}

static bool running(py_Ref self)
{
    py_ItemRef v = py_getdict(self, N_running);
    return v && py_isbool(v) && py_tobool(v);
}

static void set_running(py_Ref self, bool on)
{
    py_TValue v;
    py_newbool(&v, on);
    py_setdict(self, N_running, &v);
}

static bool call_method(py_Ref obj, py_Name name, int argc, py_Ref argv)
{
    if (!py_getattr(obj, name)) return false;
    py_TValue f = *py_retval();
    return py_call(&f, argc, argv);
}

static bool call_api(py_Name name, int argc, py_Ref argv)
{
    return call_method(py_getdict(py_getmodule("_clocking"), N_api), name, argc, argv);
}

static bool time_now(double* out)
{
    return call_api(N_getftime, 0, NULL) && py_castfloat(py_retval(), out);
}

// ----------------------------------------------------------------------------
// Note values

static bool beats_value(py_Ref value, double* out)
{
    if (!py_isstr(value)) return py_castfloat(value, out);
    static const char* const NOTES[] = {"1", "2", "4", "8", "16", "32", "64", "128"};
    c11_sv text = py_tosv(value);
    const char* n = memchr(text.data, 'n', text.size);
    if (n) {
        int digits = (int)(n - text.data), rest = text.size - digits - 1;
        for (int i = 0; i < 8; i++) {
            if ((int)strlen(NOTES[i]) != digits || memcmp(NOTES[i], text.data, digits)) continue;
            double length = 4.0 / (1 << i);
            if (rest == 0) {
                *out = length;
                return true;
            }
            if (rest == 1 && (n[1] == 'd' || n[1] == 't')) {
                *out = n[1] == 'd' ? length * 1.5 : length * 2 / 3;
                return true;
            }
        }
    }
    return ValueError("not a note value: %q", text);
}

static bool clocking_beats(int argc, py_Ref argv)
{
    if (!py_isstr(py_arg(0))) {
        py_assign(py_retval(), py_arg(0));
        return true;
    }
    double beats;
    if (!beats_value(py_arg(0), &beats)) return false;
    py_newfloat(py_retval(), beats);
    return true;
}

static bool clocking_ms(int argc, py_Ref argv)
{
    double beats, bpm;
    if (!beats_value(py_arg(0), &beats) || !py_castfloat(py_arg(1), &bpm)) return false;
    if (bpm == 0.0) return ZeroDivisionError("float division by zero");
    py_newfloat(py_retval(), beats * 60000.0 / bpm);
    return true;
}

// ----------------------------------------------------------------------------
// Metro

static bool step_ms(py_Ref self, double* out)
{
    py_TValue division;
    double length, bpm;
    if (!attr(self, N_division, &division) || !attr_float(self, N_bpm, &bpm)) return false;
    if (!beats_value(&division, &length)) return false;
    if (!py_isstr(&division)) {
        if (length == 0.0) return ZeroDivisionError("float division by zero");
        length = 1.0 / length;
    }
    if (!(length > 0 && bpm > 0)) return ValueError("bpm and division must be above 0");
    *out = fmax(length * 60000.0 / bpm, 1.0);
    return true;
}

// self.step_ms
static bool self_step_ms(py_Ref self, double* out)
{
    if (own_method(self, "_clocking", N_step_ms, N_own_step_ms)) return step_ms(self, out);
    return py_getattr(self, N_step_ms) && py_castfloat(py_retval(), out);
}

static bool swing_ms(py_Ref self, py_i64 n, double* out)
{
    *out = 0.0;
    if (n % 2 == 0) return true;
    double swing, length;
    if (!attr_float(self, N_swing, &swing) || !self_step_ms(self, &length)) return false;
    *out = length * fmin(fmax(swing, 0.0), 0.9);
    return true;
}

static bool drop(py_Ref self)
{
    py_TValue outlets;
    if (!attr(self, N_outlets, &outlets)) return false;
    for (int i = 0; i < py_list_len(&outlets); i++) {
        py_TValue outlet = *py_list_getitem(&outlets, i);
        if (!call_method(&outlet, N_pointer, 0, NULL)) return false;
        int alive = py_bool(py_retval());
        if (alive < 0 || (alive && !call_api(N_unschedule, 1, &outlet))) return false;
    }
    py_TValue empty;
    py_newlist(&empty);
    py_setdict(self, N_outlets, &empty);
    return true;
}

static bool stop(py_Ref self)
{
    set_running(self, false);
    py_TValue clock;
    return attr(self, N_clock, &clock) && call_method(&clock, N_unset, 0, NULL) && drop(self);
}

// self.stop()
static bool self_stop(py_Ref self)
{
    return own_method(self, "_clocking", N_stop, N_own_stop) ? stop(self) : call_method(self, N_stop, 0, NULL);
}

static bool clock_delay(py_Ref self, double ms)
{
    py_TValue clock, delay;
    py_newfloat(&delay, ms);
    return attr(self, N_clock, &clock) && call_method(&clock, N_fdelay, 1, &delay);
}

// Set n and next from the transport if it moved. *plays: whether it is running
static bool follow(py_Ref self, Metro* m, py_Ref transport, double now, bool* plays)
{
    double ticks, bpm, length;
    if (!call_method(transport, N_getstate, 0, NULL)) return false;
    int state = py_bool(py_retval());
    if (state < 0) return false;
    *plays = state;
    if (!state) {
        if (m->anchored) {
            m->anchored = false;
            if (!drop(self)) return false;
        }
        m->parked = true;
        return call_method(transport, N_getticks, 0, NULL) && py_castfloat(py_retval(), &m->parked_ticks);
    }
    if (!py_getattr(transport, N_tempo)) return false;
    py_TValue tempo = *py_retval();
    py_setdict(self, N_bpm, &tempo);
    if (!py_castfloat(&tempo, &bpm)) return false;
    if (!call_method(transport, N_getticks, 0, NULL) || !py_castfloat(py_retval(), &ticks)) return false;
    if (!self_step_ms(self, &length)) return false;
    double ticks_per_ms = bpm * TICKS_PER_BEAT / 60000.0, earliest = now;
    if (!m->anchored) {
        // It started up to POLL ago: play the steps since then late, not never.
        double moved = ticks - m->parked_ticks;
        if (m->parked && moved >= 0 && moved <= 2 * POLL * ticks_per_ms) {
            earliest -= moved / ticks_per_ms;
        }
    } else {
        double expected = m->ticks + (now - m->time) * ticks_per_ms;
        if (m->bpm == bpm && m->length == length && fabs(ticks - expected) < TOLERANCE * ticks_per_ms) {
            return true;
        }
        if (!drop(self)) return false;
    }
    m->anchored = true;
    m->time = now;
    m->ticks = ticks;
    m->bpm = bpm;
    m->length = length;
    double zero = now - ticks / ticks_per_ms, swing;
    py_i64 n = (py_i64)fmax(floor((earliest - zero) / length), 0.0);
    for (;; n++) {
        if (!vm_timeout_check() || !swing_ms(self, n, &swing)) return false;
        if (zero + n * length + swing >= earliest - 0.001) break;
    }
    py_TValue value;
    py_newint(&value, n);
    py_setdict(self, N_n, &value);
    m->next = zero + n * length;
    return true;
}

// Run the steps due before the lookahead ends
static bool refill(py_Ref self, Metro* m)
{
    double now, lookahead;
    py_TValue transport;
    if (!time_now(&now) || !attr(self, N_transport, &transport)) return false;
    bool follows = !py_isnone(&transport);
    if (follows) {
        bool plays;
        if (!follow(self, m, &transport, now, &plays)) return false;
        if (!plays) return clock_delay(self, POLL);
    }
    while (running(self)) {
        if (!vm_timeout_check() || !attr_float(self, N_lookahead, &lookahead)) return false;
        if (!(m->next < now + lookahead + 0.5)) break;
        double time = m->next, length, swing;
        py_TValue n, value, step;
        if (!attr(self, N_n, &n) || !py_checkint(&n) || !self_step_ms(self, &length)) return false;
        py_newint(&value, py_toint(&n) + 1);
        py_setdict(self, N_n, &value);
        m->next += length;
        if (time + length < now) continue;      // Max was blocked for longer than the lookahead
        if (!swing_ms(self, py_toint(&n), &swing) || !attr(self, N_step, &step)) return false;
        py_TValue args[2] = {n};
        py_newfloat(&args[1], time + swing);
        if (!py_call(&step, 2, args)) return false;
    }
    if (!running(self)) return true;
    if (!time_now(&now) || !attr_float(self, N_lookahead, &lookahead)) return false;
    double delay = fmax(m->next - lookahead - now, 0.0);
    return clock_delay(self, follows ? fmin(delay, POLL) : delay);
}

static bool Metro_refill(int argc, py_Ref argv)
{
    PY_CHECK_ARGC(1);
    py_Ref self = py_arg(0);
    py_TValue outlets;
    if (!attr(self, N_outlets, &outlets)) return false;
    for (int i = 0; i < py_list_len(&outlets); i++) {
        py_TValue outlet = *py_list_getitem(&outlets, i);
        if (!call_method(&outlet, N_pointer, 0, NULL)) return false;
        int alive = py_bool(py_retval());
        if (alive < 0) return false;
        if (!alive) {           // the object was deleted, or its script reloaded
            if (!self_stop(self)) return false;
            py_newnone(py_retval());
            return true;
        }
    }
    py_StackRef p0 = py_peek(0);
    if (refill(self, py_touserdata(self))) {
        py_newnone(py_retval());
        return true;
    }
    if (!py_matchexc(tp_Exception)) return false;
    py_TValue exc = *py_retval();
    py_clearexc(p0);
    py_push(&exc);
    if (!self_stop(self)) return false;
    exc = *py_peek(-1);
    py_pop();
    return py_raise(&exc);
}

// __new__(cls, *args, **kwargs)
static bool Metro__new__(int argc, py_Ref argv)
{
    memset(py_newobject(py_retval(), py_totype(py_arg(0)), -1, sizeof(Metro)), 0, sizeof(Metro));
    return true;
}

// __init__(self, step, bpm=120.0, division=4, swing=0.0, lookahead=100.0, transport=None)
static bool Metro__init__(int argc, py_Ref argv)
{
    py_Ref self = py_arg(0);
    if (py_isnone(py_getdict(py_getmodule("_clocking"), N_api))) {
        return RuntimeError("Metro needs api, which a Worker does not have");
    }
    const py_Name names[] = {N_step, N_bpm, N_division, N_swing, N_lookahead, N_transport};
    for (int i = 0; i < 6; i++) {
        py_setdict(self, names[i], py_arg(i + 1));
    }
    set_running(self, false);
    py_TValue value, args[2];
    py_newint(&value, 0);
    py_setdict(self, N_n, &value);
    py_newlist(&value);
    py_setdict(self, N_outlets, &value);
    py_newint(&args[0], 0);
    if (!py_getattr(self, N_refill)) return false;
    py_push(py_retval());       // the new bound method
    args[1] = *py_retval();
    if (!call_api(N_Clock, 2, args)) return false;
    py_pop();
    value = *py_retval();
    py_setdict(self, N_clock, &value);
    py_newnone(py_retval());
    return true;
}

// start(self, n=0)
static bool Metro_start(int argc, py_Ref argv)
{
    py_Ref self = py_arg(0);
    Metro* m = py_touserdata(self);
    double length;
    if (!self_stop(self) || !self_step_ms(self, &length)) return false;
    set_running(self, true);
    py_setdict(self, N_n, py_arg(1));
    if (!time_now(&m->next)) return false;
    m->anchored = m->parked = false;
    return Metro_refill(1, argv);
}

static bool Metro_stop(int argc, py_Ref argv)
{
    PY_CHECK_ARGC(1);
    if (!stop(py_arg(0))) return false;
    py_newnone(py_retval());
    return true;
}

// send(self, time, outlet, message, *args)
static bool Metro_send(int argc, py_Ref argv)
{
    py_TValue outlets;
    if (!attr(py_arg(0), N_outlets, &outlets)) return false;
    int i = 0, n = py_list_len(&outlets);
    while (i < n && !py_isidentical(py_list_getitem(&outlets, i), py_arg(2))) i++;
    if (i == n) py_list_append(&outlets, py_arg(2));
    if (!py_getattr(py_getdict(py_getmodule("_clocking"), N_api), N_schedule)) return false;
    py_push(py_retval());
    py_pushnil();
    int extra = py_tuple_len(py_arg(4));
    for (i = 1; i < 4; i++) py_push(py_arg(i));
    for (i = 0; i < extra; i++) py_push(py_tuple_getitem(py_arg(4), i));
    if (!py_vectorcall((uint16_t)(3 + extra), 0)) return false;
    py_newnone(py_retval());
    return true;
}

static bool Metro_step_ms(int argc, py_Ref argv)
{
    double length;
    if (!step_ms(py_arg(0), &length)) return false;
    py_newfloat(py_retval(), length);
    return true;
}

void cmod_init_clocking(py_GlobalRef mod)
{
    N_api = py_name("api");
    N_step = py_name("step");
    N_bpm = py_name("bpm");
    N_division = py_name("division");
    N_swing = py_name("swing");
    N_lookahead = py_name("lookahead");
    N_transport = py_name("transport");
    N_running = py_name("running");
    N_n = py_name("n");
    N_outlets = py_name("_outlets");
    N_clock = py_name("_clock");
    N_refill = py_name("_refill");
    N_Clock = py_name("Clock");
    N_getftime = py_name("clock_getftime");
    N_schedule = py_name("schedule");
    N_unschedule = py_name("unschedule");
    N_fdelay = py_name("fdelay");
    N_unset = py_name("unset");
    N_pointer = py_name("pointer");
    N_getstate = py_name("getstate");
    N_getticks = py_name("getticks");
    N_tempo = py_name("tempo");
    N_stop = py_name("stop");
    N_own_stop = py_name("_stop");
    N_step_ms = py_name("step_ms");
    N_own_step_ms = py_name("_step_ms");

    py_TValue none;
    py_newnone(&none);
    py_GlobalRef api = py_getmodule("api");     // none in an api.Worker
    py_setdict(mod, N_api, api ? api : &none);

    py_Type type = py_newtype("Metro", tp_object, mod, NULL);
    py_setdict(mod, py_name("Metro"), py_tpobject(type));
    py_bind(py_tpobject(type), "__new__(cls, *args, **kwargs)", Metro__new__);
    py_bind(py_tpobject(type), "__init__(self, step, bpm=120.0, division=4, swing=0.0, lookahead=100.0, transport=None)",
            Metro__init__);
    py_bindproperty(type, "step_ms", Metro_step_ms, NULL);
    py_bind(py_tpobject(type), "start(self, n=0)", Metro_start);
    py_bindmethod(type, "stop", Metro_stop);
    py_bind(py_tpobject(type), "send(self, time, outlet, message, *args)", Metro_send);
    py_bindmethod(type, "_refill", Metro_refill);
    own_save(mod, type, N_stop, N_own_stop);
    own_save(mod, type, N_step_ms, N_own_step_ms);
    py_bind(mod, "beats(value)", clocking_beats);
    py_bind(mod, "ms(value, bpm)", clocking_ms);
}
