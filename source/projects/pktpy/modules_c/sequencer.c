// sequencer.c: C variant of modules/sequencer.py, with the same algorithms.
//
// Attributes are in the object's __dict__, so scripts can set them. play() does not
// call at(), so a subclass that overrides at() must override play() too.

#include "cmod.h"

static py_Name N_steps, N_velocity, N_gate, N_chance, N_repeat, N_step_ms, N_send, N_random, N_Pattern;

static bool attr(py_Ref self, py_Name name, py_TValue* out)
{
    py_ItemRef v = py_getdict(self, name);
    if (!v) return AttributeError(self, name);
    *out = *v;
    return true;
}

// A value, or the item of a list that repeats at its own length
static bool cycle(py_Ref value, py_i64 n, py_TValue* out)
{
    *out = *value;
    if (!py_islist(value) && !py_istuple(value)) return true;
    py_Ref items;
    int len = seq_get(value, &items);
    if (len == 0) return ZeroDivisionError("integer modulo by zero");
    *out = items[int_mod(n, len)];
    return true;
}

static bool cycle_attr(py_Ref self, py_Name name, py_i64 n, py_TValue* out)
{
    py_TValue value;
    return attr(self, name, &value) && cycle(&value, n, out);
}

typedef struct {
    py_TValue pitches;      // the step: a pitch, a list or a tuple
    py_TValue velocity;
    double gate;
    py_i64 repeat;          // 0: a rest
} Step;

static bool step_get(py_Ref self, py_i64 n, Step* out)
{
    py_TValue steps, value;
    out->repeat = 0;
    if (!attr(self, N_steps, &steps)) return false;
    py_Ref items;
    int len = seq_get(&steps, &items);
    if (len < 0) return false;
    if (len == 0) return true;
    out->pitches = items[int_mod(n, len)];
    if (py_isnone(&out->pitches)) return true;
    double chance;
    if (!cycle_attr(self, N_chance, n, &value) || !py_castfloat(&value, &chance)) return false;
    if (chance < 1) {
        // the random module's own generator, so that random.seed() applies
        if (!py_getattr(py_getmodule("random"), N_random)) return false;
        py_TValue f = *py_retval();
        if (!py_call(&f, 0, NULL)) return false;
        if (py_tofloat(py_retval()) >= chance) return true;
    }
    if (!cycle_attr(self, N_velocity, n, &out->velocity)) return false;
    if (!cycle_attr(self, N_gate, n, &value) || !py_castfloat(&value, &out->gate)) return false;
    if (!cycle_attr(self, N_repeat, n, &value) || !py_checkint(&value)) return false;
    out->repeat = py_toint(&value);
    return true;
}

static int step_pitches(Step* s, py_Ref* items)
{
    if (py_islist(&s->pitches) || py_istuple(&s->pitches)) return seq_get(&s->pitches, items);
    *items = &s->pitches;
    return 1;
}

static void pattern_set(py_Ref self, py_Ref steps, py_Ref velocity, py_Ref gate, py_Ref chance, py_Ref repeat)
{
    py_setdict(self, N_steps, steps);
    py_setdict(self, N_velocity, velocity);
    py_setdict(self, N_gate, gate);
    py_setdict(self, N_chance, chance);
    py_setdict(self, N_repeat, repeat);
}

// __new__(cls, *args, **kwargs)
static bool Pattern__new__(int argc, py_Ref argv)
{
    py_newobject(py_retval(), py_totype(py_arg(0)), -1, 0);
    return true;
}

// __init__(self, steps, velocity=100, gate=0.5, chance=1.0, repeat=1)
static bool Pattern__init__(int argc, py_Ref argv)
{
    if (!py_tpcall(tp_list, 1, py_arg(1))) return false;
    py_TValue steps = *py_retval();
    pattern_set(py_arg(0), &steps, py_arg(2), py_arg(3), py_arg(4), py_arg(5));
    py_newnone(py_retval());
    return true;
}

static bool Pattern__len__(int argc, py_Ref argv)
{
    py_TValue steps;
    return attr(py_arg(0), N_steps, &steps) && py_len(&steps);
}

// at(self, n)
static bool Pattern_at(int argc, py_Ref argv)
{
    PY_CHECK_ARGC(2);
    PY_CHECK_ARG_TYPE(1, tp_int);
    Step s;
    if (!step_get(py_arg(0), py_toint(py_arg(1)), &s)) return false;
    py_Ref pitches;
    int n = step_pitches(&s, &pitches);
    py_newlist(py_retval());
    for (py_i64 i = 0; i < s.repeat; i++) {
        for (int j = 0; j < n; j++) {
            py_Ref note = py_newtuple(py_list_emplace(py_retval()), 4);
            py_newfloat(&note[0], (double)i / s.repeat);
            note[1] = pitches[j];
            note[2] = s.velocity;
            py_newfloat(&note[3], s.gate / s.repeat);
        }
    }
    return true;
}

// play(self, n, time, metro, outlet)
static bool Pattern_play(int argc, py_Ref argv)
{
    PY_CHECK_ARGC(5);
    PY_CHECK_ARG_TYPE(1, tp_int);
    double time, length;
    if (!py_castfloat(py_arg(2), &time)) return false;
    if (!py_getattr(py_arg(3), N_step_ms) || !py_castfloat(py_retval(), &length)) return false;
    Step s;
    if (!step_get(py_arg(0), py_toint(py_arg(1)), &s)) return false;
    if (s.repeat > 0) py_push(&s.pitches);      // send() may run Python: keep them alive
    if (s.repeat > 0) py_push(&s.velocity);
    for (py_i64 i = 0; i < s.repeat; i++) {
        py_Ref pitches;
        int n = step_pitches(&s, &pitches);     // again: send() may change the list
        for (int j = 0; j < n; j++) {
            py_TValue pitch = pitches[j];
            py_push(py_arg(3));
            if (!py_pushmethod(N_send)) {
                if (!py_getattr(py_arg(3), N_send)) return false;
                py_pop();
                py_push(py_retval());
                py_pushnil();
            }
            py_newfloat(py_pushtmp(), time + (double)i / s.repeat * length);
            py_push(py_arg(4));
            py_newstr(py_pushtmp(), "list");
            py_push(&pitch);
            py_push(&s.velocity);
            py_newfloat(py_pushtmp(), s.gate / s.repeat * length);
            if (!py_vectorcall(6, 0)) return false;
            n = step_pitches(&s, &pitches);
        }
    }
    if (s.repeat > 0) py_shrink(2);
    py_newnone(py_retval());
    return true;
}

// ----------------------------------------------------------------------------
// Each returns a new Pattern

// A Pattern with the list on top of the stack, and the other values of self. Pops the list.
static bool pattern_with(py_Ref self)
{
    py_TValue v[4];
    if (!attr(self, N_velocity, &v[0]) || !attr(self, N_gate, &v[1]) || !attr(self, N_chance, &v[2])
        || !attr(self, N_repeat, &v[3])) return false;
    py_newobject(py_retval(), py_gettype("sequencer", N_Pattern), -1, 0);
    pattern_set(py_retval(), py_peek(-1), &v[0], &v[1], &v[2], &v[3]);
    py_pop();
    return true;
}

static int steps_get(py_Ref self, py_Ref* items)
{
    py_TValue steps;
    return attr(self, N_steps, &steps) ? seq_get(&steps, items) : -1;
}

// rotate(self, n=1)
static bool Pattern_rotate(int argc, py_Ref argv)
{
    py_Ref items;
    int len = steps_get(py_arg(0), &items);
    if (len < 0 || !py_checkint(py_arg(1))) return false;
    py_StackRef out = py_pushtmp();
    py_newlistn(out, len);
    for (int i = 0; i < len; i++) {
        py_list_setitem(out, i, &items[int_mod(i + py_toint(py_arg(1)), len)]);
    }
    return pattern_with(py_arg(0));
}

// reverse(self)
static bool Pattern_reverse(int argc, py_Ref argv)
{
    PY_CHECK_ARGC(1);
    py_Ref items;
    int len = steps_get(py_arg(0), &items);
    if (len < 0) return false;
    py_StackRef out = py_pushtmp();
    py_newlistn(out, len);
    for (int i = 0; i < len; i++) {
        py_list_setitem(out, i, &items[len - 1 - i]);
    }
    return pattern_with(py_arg(0));
}

// then(self, other)
static bool Pattern_then(int argc, py_Ref argv)
{
    PY_CHECK_ARGC(2);
    py_Ref a, b;
    if (!py_checkinstance(py_arg(1), py_gettype("sequencer", N_Pattern))) return false;
    int na = steps_get(py_arg(0), &a), nb = steps_get(py_arg(1), &b);
    if (na < 0 || nb < 0) return false;
    py_StackRef out = py_pushtmp();
    py_newlistn(out, na + nb);
    for (int i = 0; i < na + nb; i++) {
        py_list_setitem(out, i, i < na ? &a[i] : &b[i - na]);
    }
    return pattern_with(py_arg(0));
}

// fn(pitch), or pitch + by if fn is NULL
static bool map_pitch(py_Ref fn, py_Ref by, py_TValue pitch)
{
    return fn ? py_call(fn, 1, &pitch) : py_binaryadd(&pitch, by);
}

static bool map_steps(py_Ref self, py_Ref fn, py_Ref by)
{
    py_TValue value;
    if (!attr(self, N_steps, &value)) return false;
    py_push(&value);                    // fn can run Python: keep both lists on the stack
    py_StackRef steps = py_peek(-1);
    py_StackRef out = py_pushtmp();
    py_newlist(out);
    py_Ref items;
    int n = seq_get(steps, &items);
    if (n < 0) return false;
    for (int i = 0; i < n && i < seq_get(steps, &items); i++) {
        py_TValue step = items[i];
        if (py_isnone(&step)) {
            py_list_append(out, &step);
        } else if (py_islist(&step) || py_istuple(&step)) {
            py_push(&step);
            py_StackRef chord = py_pushtmp();
            py_newlist(chord);
            py_Ref pitches;
            for (int j = 0; j < seq_get(&step, &pitches); j++) {
                if (!map_pitch(fn, by, pitches[j])) return false;
                py_list_append(chord, py_retval());
            }
            py_list_append(out, chord);
            py_shrink(2);
        } else {
            if (!map_pitch(fn, by, step)) return false;
            py_list_append(out, py_retval());
        }
    }
    *steps = *out;
    py_pop();
    return pattern_with(self);
}

static bool Pattern_map(int argc, py_Ref argv)
{
    PY_CHECK_ARGC(2);
    return map_steps(py_arg(0), py_arg(1), NULL);
}

static bool Pattern_transpose(int argc, py_Ref argv)
{
    PY_CHECK_ARGC(2);
    return map_steps(py_arg(0), NULL, py_arg(1));
}

// ----------------------------------------------------------------------------

// euclid(hits, steps, rotation=0)
static bool sequencer_euclid(int argc, py_Ref argv)
{
    for (int i = 0; i < 3; i++) {
        if (!py_checkint(py_arg(i))) return false;
    }
    py_i64 hits = py_toint(py_arg(0)), steps = py_toint(py_arg(1)), rotation = py_toint(py_arg(2));
    if (steps < 0) steps = 0;
    py_newlistn(py_retval(), (int)steps);
    for (py_i64 i = 0; i < steps; i++) {
        py_newint(py_list_getitem(py_retval(), (int)i), int_mod((i + rotation) * hits, steps) < hits);
    }
    return true;
}

// rhythm(hits, pitches, velocity=100, gate=0.5, chance=1.0, repeat=1)
static bool sequencer_rhythm(int argc, py_Ref argv)
{
    py_Ref hits;
    int n = seq_get(py_arg(0), &hits);
    if (n < 0) return false;
    py_StackRef out = py_pushtmp();
    py_newlist(out);
    py_i64 count = 0;
    for (int i = 0; i < n; i++) {
        int hit = py_bool(&hits[i]);
        if (hit < 0) return false;
        py_TValue pitch;
        py_newnone(&pitch);
        if (hit && !cycle(py_arg(1), count++, &pitch)) return false;
        py_list_append(out, &pitch);
    }
    py_newobject(py_retval(), py_gettype("sequencer", N_Pattern), -1, 0);
    pattern_set(py_retval(), out, py_arg(2), py_arg(3), py_arg(4), py_arg(5));
    py_pop();
    return true;
}

void cmod_init_sequencer(py_GlobalRef mod)
{
    N_steps = py_name("steps");
    N_velocity = py_name("velocity");
    N_gate = py_name("gate");
    N_chance = py_name("chance");
    N_repeat = py_name("repeat");
    N_step_ms = py_name("step_ms");
    N_send = py_name("send");
    N_random = py_name("random");
    N_Pattern = py_name("Pattern");

    py_Type type = py_newtype("Pattern", tp_object, mod, NULL);
    py_setdict(mod, N_Pattern, py_tpobject(type));
    py_bind(py_tpobject(type), "__new__(cls, *args, **kwargs)", Pattern__new__);
    py_bind(py_tpobject(type), "__init__(self, steps, velocity=100, gate=0.5, chance=1.0, repeat=1)", Pattern__init__);
    py_bindmethod(type, "__len__", Pattern__len__);
    py_bindmethod(type, "at", Pattern_at);
    py_bindmethod(type, "play", Pattern_play);
    py_bind(py_tpobject(type), "rotate(self, n=1)", Pattern_rotate);
    py_bindmethod(type, "reverse", Pattern_reverse);
    py_bindmethod(type, "then", Pattern_then);
    py_bindmethod(type, "map", Pattern_map);
    py_bindmethod(type, "transpose", Pattern_transpose);
    py_bind(mod, "euclid(hits, steps, rotation=0)", sequencer_euclid);
    py_bind(mod, "rhythm(hits, pitches, velocity=100, gate=0.5, chance=1.0, repeat=1)", sequencer_rhythm);
}
