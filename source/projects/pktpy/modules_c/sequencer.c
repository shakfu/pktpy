// sequencer.c: _sequencer, the C variant of modules/sequencer.py, with the same algorithms.
//
// Attributes are in the object's __dict__, so scripts can set them. play() and
// transpose() call at() and map() only if a script has overridden them.

#include "cmod.h"

static py_Name N_steps, N_velocity, N_gate, N_chance, N_repeat, N_step_ms, N_send, N_random, N_Pattern, N_at, N_own_at,
    N_map, N_own_map;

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

// The steps, as a list or tuple: a script can set another iterable
static bool steps_attr(py_Ref self, py_TValue* out)
{
    if (!attr(self, N_steps, out)) return false;
    if (py_islist(out) || py_istuple(out)) return true;
    if (!seq_make(out)) return false;
    py_setdict(self, N_steps, out);
    return true;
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
    if (!steps_attr(self, &steps)) return false;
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
    PY_CHECK_ARG_TYPE(1, tp_int);
    Step s;
    if (!step_get(py_arg(0), py_toint(py_arg(1)), &s)) return false;
    py_Ref pitches;
    int n = step_pitches(&s, &pitches);
    py_newlist(py_retval());
    for (py_i64 i = 0; i < s.repeat; i++) {
        if (!loop_check(i)) return false;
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

// Push metro.send; then push its arguments, and call it with py_vectorcall()
static bool push_send(py_Ref metro)
{
    py_push(metro);
    if (py_pushmethod(N_send)) return true;
    if (!py_getattr(metro, N_send)) return false;
    py_pop();
    py_push(py_retval());
    py_pushnil();
    return true;
}

// play() with the notes of an overridden at()
static bool play_notes(py_Ref argv, py_Ref step_ms)
{
    py_push(step_ms);
    py_StackRef length = py_peek(-1);
    if (!py_getattr(py_arg(0), N_at)) return false;
    py_TValue at = *py_retval();
    if (!py_call(&at, 1, py_arg(1))) return false;
    py_push(py_retval());
    py_StackRef notes = py_peek(-1);
    if (!seq_make(notes)) return false;
    py_Ref items, note;
    for (int i = 0; i < seq_get(notes, &items); i++) {
        if (!loop_check(i)) return false;
        py_push(&items[i]);
        py_StackRef item = py_peek(-1);
        if (!seq_make(item)) return false;
        if (seq_get(item, &note) != 4) {
            return ValueError("at() must give (offset, pitch, velocity, gate) for each note");
        }
        if (!push_send(py_arg(3))) return false;
        if (!py_binarymul(&note[0], length)) return false;
        py_push(py_retval());
        if (!py_binaryadd(py_arg(2), py_peek(-1))) return false;
        *py_peek(-1) = *py_retval();
        py_push(py_arg(4));
        py_newstr(py_pushtmp(), "list");
        py_push(&note[1]);
        py_push(&note[2]);
        if (!py_binarymul(&note[3], length)) return false;
        py_push(py_retval());
        if (!py_vectorcall(6, 0)) return false;
        py_pop();
    }
    py_shrink(2);
    py_newnone(py_retval());
    return true;
}

// play(self, n, time, metro, outlet)
static bool Pattern_play(int argc, py_Ref argv)
{
    if (!py_getattr(py_arg(3), N_step_ms)) return false;
    if (!own_method(py_arg(0), "_sequencer", N_at, N_own_at)) {
        py_TValue step_ms = *py_retval();
        return play_notes(argv, &step_ms);
    }
    double time, length;
    if (!py_castfloat(py_retval(), &length)) return false;
    PY_CHECK_ARG_TYPE(1, tp_int);
    if (!py_castfloat(py_arg(2), &time)) return false;
    Step s;
    if (!step_get(py_arg(0), py_toint(py_arg(1)), &s)) return false;
    py_push(s.repeat > 0 ? &s.pitches : py_None());     // send() may run Python: keep them alive
    py_push(s.repeat > 0 ? &s.velocity : py_None());
    for (py_i64 i = 0; i < s.repeat; i++) {
        py_Ref pitches;
        if (!loop_check(i)) return false;
        for (int j = 0; j < step_pitches(&s, &pitches); j++) {      // send() may change the list
            py_TValue pitch = pitches[j];
            if (!push_send(py_arg(3))) return false;
            py_newfloat(py_pushtmp(), time + (double)i / s.repeat * length);
            py_push(py_arg(4));
            py_newstr(py_pushtmp(), "list");
            py_push(&pitch);
            py_push(&s.velocity);
            py_newfloat(py_pushtmp(), s.gate / s.repeat * length);
            if (!py_vectorcall(6, 0)) return false;
        }
    }
    py_shrink(2);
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
    py_newobject(py_retval(), py_gettype("_sequencer", N_Pattern), -1, 0);
    pattern_set(py_retval(), py_peek(-1), &v[0], &v[1], &v[2], &v[3]);
    py_pop();
    return true;
}

static int steps_get(py_Ref self, py_Ref* items)
{
    py_TValue steps;
    return steps_attr(self, &steps) ? seq_get(&steps, items) : -1;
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
    py_Ref a, b;
    if (!py_getattr(py_arg(1), N_steps)) return false;      // also a sequencer.Pattern
    py_TValue other = *py_retval();
    int na = steps_get(py_arg(0), &a), nb = seq_get(&other, &b);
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
    if (!steps_attr(self, &value)) return false;
    py_push(&value);                    // fn can run Python: keep both lists on the stack
    py_StackRef steps = py_peek(-1);
    py_StackRef out = py_pushtmp();
    py_newlist(out);
    py_Ref items;
    int n = seq_get(steps, &items);
    if (n < 0) return false;
    for (int i = 0; i < n && i < seq_get(steps, &items); i++) {
        if (!loop_check(i)) return false;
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
    return map_steps(py_arg(0), py_arg(1), NULL);
}

static bool Pattern_transpose(int argc, py_Ref argv)
{
    if (own_method(py_arg(0), "_sequencer", N_map, N_own_map)) return map_steps(py_arg(0), NULL, py_arg(1));
    // self.map(add), where add(pitch) is pitch + semitones
    if (!py_eval("lambda semitones: lambda pitch: pitch + semitones", NULL)) return false;
    py_TValue make = *py_retval();
    if (!py_call(&make, 1, py_arg(1))) return false;
    py_push(py_retval());
    if (!py_getattr(py_arg(0), N_map)) return false;
    py_TValue map = *py_retval();
    if (!py_call(&map, 1, py_peek(-1))) return false;
    py_pop();
    return true;
}

// ----------------------------------------------------------------------------

// euclid(hits, steps, rotation=0)
static bool sequencer_euclid(int argc, py_Ref argv)
{
    for (int i = 0; i < 3; i++) {
        if (!py_checkint(py_arg(i))) return false;
    }
    py_i64 hits = py_toint(py_arg(0)), steps = py_toint(py_arg(1)), rotation = py_toint(py_arg(2));
    py_newlist(py_retval());
    for (py_i64 i = 0; i < steps; i++) {
        if (!loop_check(i)) return false;
        py_newint(py_list_emplace(py_retval()), int_mod((i + rotation) * hits, steps) < hits);
    }
    return true;
}

// rhythm(hits, pitches, velocity=100, gate=0.5, chance=1.0, repeat=1)
static bool sequencer_rhythm(int argc, py_Ref argv)
{
    py_Ref hits;
    int n = seq_make(py_arg(0)) ? seq_get(py_arg(0), &hits) : -1;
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
    py_newobject(py_retval(), py_gettype("_sequencer", N_Pattern), -1, 0);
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
    N_at = py_name("at");
    N_own_at = py_name("_at");
    N_map = py_name("map");
    N_own_map = py_name("_map");

    py_Type type = py_newtype("Pattern", tp_object, mod, NULL);
    py_setdict(mod, N_Pattern, py_tpobject(type));
    py_bind(py_tpobject(type), "__new__(cls, *args, **kwargs)", Pattern__new__);
    py_bind(py_tpobject(type), "__init__(self, steps, velocity=100, gate=0.5, chance=1.0, repeat=1)", Pattern__init__);
    py_bindmethod(type, "__len__", Pattern__len__);
    py_bind(py_tpobject(type), "at(self, n)", Pattern_at);
    py_bind(py_tpobject(type), "play(self, n, time, metro, outlet)", Pattern_play);
    py_bind(py_tpobject(type), "rotate(self, n=1)", Pattern_rotate);
    py_bindmethod(type, "reverse", Pattern_reverse);
    py_bind(py_tpobject(type), "then(self, other)", Pattern_then);
    py_bind(py_tpobject(type), "map(self, fn)", Pattern_map);
    py_bind(py_tpobject(type), "transpose(self, semitones)", Pattern_transpose);
    own_save(mod, type, N_at, N_own_at);
    own_save(mod, type, N_map, N_own_map);
    py_bind(mod, "euclid(hits, steps, rotation=0)", sequencer_euclid);
    py_bind(mod, "rhythm(hits, pitches, velocity=100, gate=0.5, chance=1.0, repeat=1)", sequencer_rhythm);
}
