// cmod.h: helpers for _clocking, _music and _sequencer, the C variants of modules/*.py. See docs/dev/modules_in_c.md.
#ifndef PKTPY_CMOD_H
#define PKTPY_CMOD_H

#include "pocketpy.h"
#include "vm_timeout.h"

#include <math.h>
#include <string.h>

void cmod_init_clocking(py_GlobalRef mod);
void cmod_init_music(py_GlobalRef mod);
void cmod_init_sequencer(py_GlobalRef mod);

// For builtin_lazyimport(): _clocking, _music and _sequencer; NULL for others
py_GlobalRef cmod_lazyimport(const char* path);

// An int or a float. Ints are exact up to 2^53.
typedef struct {
    double v;
    bool f;
} Num;

static inline Num num_int(double v) { return (Num){v, false}; }
static inline Num num_add(Num a, Num b) { return (Num){a.v + b.v, a.f || b.f}; }

static inline bool num_get(py_Ref v, Num* out)
{
    if (py_isint(v)) {
        *out = num_int((double)py_toint(v));
        return true;
    }
    out->f = true;
    return py_castfloat(v, &out->v);
}

static inline void num_put(py_OutRef out, Num n)
{
    if (n.f) {
        py_newfloat(out, n.v);
    } else {
        py_newint(out, (py_i64)n.v);
    }
}

static inline py_i64 int_mod(py_i64 a, py_i64 b)
{
    py_i64 m = a % b;
    return m != 0 && (m < 0) != (b < 0) ? m + b : m;
}

static inline py_i64 int_div(py_i64 a, py_i64 b) { return (a - int_mod(a, b)) / b; }

static inline double mod12(double a)
{
    double m = fmod(a, 12.0);
    return m < 0 ? m + 12.0 : m;
}

// A method that C code may call directly: false if a subclass or the class has been
// given another. An object's own attribute does not count: pocketpy's method calls
// ignore it. `original` is the module's name for the one from own_save().
static inline bool own_method(py_Ref self, const char* module, py_Name name, py_Name original)
{
    py_Ref found = py_tpfindname(py_typeof(self), name);
    return found && py_isidentical(found, py_getdict(py_getmodule(module), original));
}

static inline void own_save(py_GlobalRef mod, py_Type type, py_Name name, py_Name original)
{
    py_TValue method = *py_getdict(py_tpobject(type), name);
    py_setdict(mod, original, &method);
}

// In loops whose length depends on the arguments: false with TimeoutError after @timeout
static inline bool loop_check(py_i64 i) { return (i & 63) != 63 || vm_timeout_check(); }

// Make *v a list if it is another iterable. v must be on the stack or in py_retval().
static inline bool seq_make(py_Ref v)
{
    if (py_islist(v) || py_istuple(v)) return true;
    py_TValue items = *v;
    if (!py_tpcall(tp_list, 1, &items)) return false;
    *v = *py_retval();
    return true;
}

// Items of a list or tuple. -1 and TypeError for anything else.
static inline int seq_get(py_Ref v, py_Ref* items)
{
    if (py_islist(v)) {
        *items = py_list_data(v);
        return py_list_len(v);
    }
    if (py_istuple(v)) {
        *items = py_tuple_data(v);
        return py_tuple_len(v);
    }
    TypeError("expected a list or tuple, got %t", py_typeof(v));
    return -1;
}

#endif
