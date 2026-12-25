// music.c: _music, the C variant of modules/music.py, with the same algorithms.
//
// SCALES, CHORDS and CHORD_ALIASES are read from the module, so scripts can add to them.

#include "cmod.h"

#include "pocketpy/common/dmath.h"     // the results of pocketpy's own math

typedef struct {
    const char* name;
    int n;
    signed char steps[12];
} Table;

static const Table SCALES[] = {
    {"major", 7, {0, 2, 4, 5, 7, 9, 11}},
    {"minor", 7, {0, 2, 3, 5, 7, 8, 10}},
    {"harmonic_minor", 7, {0, 2, 3, 5, 7, 8, 11}},
    {"melodic_minor", 7, {0, 2, 3, 5, 7, 9, 11}},
    {"harmonic_major", 7, {0, 2, 4, 5, 7, 8, 11}},
    {"ionian", 7, {0, 2, 4, 5, 7, 9, 11}},
    {"dorian", 7, {0, 2, 3, 5, 7, 9, 10}},
    {"phrygian", 7, {0, 1, 3, 5, 7, 8, 10}},
    {"lydian", 7, {0, 2, 4, 6, 7, 9, 11}},
    {"mixolydian", 7, {0, 2, 4, 5, 7, 9, 10}},
    {"aeolian", 7, {0, 2, 3, 5, 7, 8, 10}},
    {"locrian", 7, {0, 1, 3, 5, 6, 8, 10}},
    {"lydian_dominant", 7, {0, 2, 4, 6, 7, 9, 10}},
    {"phrygian_dominant", 7, {0, 1, 4, 5, 7, 8, 10}},
    {"altered", 7, {0, 1, 3, 4, 6, 8, 10}},
    {"major_pentatonic", 5, {0, 2, 4, 7, 9}},
    {"minor_pentatonic", 5, {0, 3, 5, 7, 10}},
    {"blues", 6, {0, 3, 5, 6, 7, 10}},
    {"hirajoshi", 5, {0, 2, 3, 7, 8}},
    {"in_sen", 5, {0, 1, 5, 7, 10}},
    {"iwato", 5, {0, 1, 5, 6, 10}},
    {"whole_tone", 6, {0, 2, 4, 6, 8, 10}},
    {"augmented", 6, {0, 3, 4, 7, 8, 11}},
    {"whole_half", 8, {0, 2, 3, 5, 6, 8, 9, 11}},
    {"half_whole", 8, {0, 1, 3, 4, 6, 7, 9, 10}},
    {"chromatic", 12, {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
    {"bebop_dominant", 8, {0, 2, 4, 5, 7, 9, 10, 11}},
    {"double_harmonic", 7, {0, 1, 4, 5, 7, 8, 11}},
    {"hungarian_minor", 7, {0, 2, 3, 6, 7, 8, 11}},
};

static const Table CHORDS[] = {
    {"", 3, {0, 4, 7}},
    {"m", 3, {0, 3, 7}},
    {"dim", 3, {0, 3, 6}},
    {"aug", 3, {0, 4, 8}},
    {"sus2", 3, {0, 2, 7}},
    {"sus4", 3, {0, 5, 7}},
    {"5", 2, {0, 7}},
    {"6", 4, {0, 4, 7, 9}},
    {"m6", 4, {0, 3, 7, 9}},
    {"7", 4, {0, 4, 7, 10}},
    {"maj7", 4, {0, 4, 7, 11}},
    {"m7", 4, {0, 3, 7, 10}},
    {"mmaj7", 4, {0, 3, 7, 11}},
    {"dim7", 4, {0, 3, 6, 9}},
    {"m7b5", 4, {0, 3, 6, 10}},
    {"aug7", 4, {0, 4, 8, 10}},
    {"7sus4", 4, {0, 5, 7, 10}},
    {"7b9", 5, {0, 4, 7, 10, 13}},
    {"7#9", 5, {0, 4, 7, 10, 15}},
    {"add9", 4, {0, 4, 7, 14}},
    {"madd9", 4, {0, 3, 7, 14}},
    {"9", 5, {0, 4, 7, 10, 14}},
    {"maj9", 5, {0, 4, 7, 11, 14}},
    {"m9", 5, {0, 3, 7, 10, 14}},
    {"11", 6, {0, 4, 7, 10, 14, 17}},
    {"m11", 6, {0, 3, 7, 10, 14, 17}},
    {"13", 6, {0, 4, 7, 10, 14, 21}},
};

static const char* const ALIASES[][2] = {
    {"maj", ""},
    {"major", ""},
    {"min", "m"},
    {"minor", "m"},
    {"min7", "m7"},
    {"o", "dim"},
    {"o7", "dim7"},
    {"+", "aug"},
    {"sus", "sus4"},
};

static const char* const SHARPS[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static const char* const FLATS[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
static const char* const INTERVALS[] = {"unison", "minor 2nd", "major 2nd", "minor 3rd", "major 3rd", "perfect 4th", "tritone", "perfect 5th", "minor 6th", "major 6th", "minor 7th", "major 7th", "octave"};
static const char* const NUMERALS[] = {"i", "ii", "iii", "iv", "v", "vi", "vii"};

#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

static py_Name N_SCALES, N_CHORDS, N_ALIASES;

static py_ItemRef table(py_Name name) { return py_getdict(py_getmodule("_music"), name); }

// ----------------------------------------------------------------------------
// Lists of numbers

typedef struct {
    Num small[32];
    Num* p;
    py_i64 n;
} Nums;

static void nums_new(Nums* a, py_i64 n)
{
    a->p = n <= COUNT(a->small) ? a->small : py_malloc((size_t)n * sizeof(Num));
    a->n = n;
}

static void nums_free(Nums* a)
{
    if (a->p != a->small) {
        py_free(a->p);
    }
}

// From any iterable
static bool nums_get(Nums* a, py_Ref seq)
{
    py_Ref items;
    py_TValue list = *seq;
    if (!seq_make(&list)) return false;     // no Python runs until the numbers are copied
    int n = seq_get(&list, &items);
    if (n < 0) return false;
    nums_new(a, n);
    for (int i = 0; i < n; i++) {
        if (!num_get(&items[i], &a->p[i])) {
            nums_free(a);
            return false;
        }
    }
    return true;
}

static void nums_put(py_OutRef out, const Nums* a)
{
    py_newlistn(out, (int)a->n);
    for (int i = 0; i < a->n; i++) {
        num_put(py_list_getitem(out, i), a->p[i]);
    }
}

// Merge sort: runs of `width` sorted numbers become runs of twice that
static void nums_sort(Nums* a)
{
    Nums tmp;
    nums_new(&tmp, a->n);
    for (py_i64 width = 1; width < a->n; width *= 2) {
        for (py_i64 start = 0; start < a->n; start += 2 * width) {
            py_i64 i = start, mid = start + width < a->n ? start + width : a->n;
            py_i64 j = mid, end = mid + width < a->n ? mid + width : a->n;
            for (py_i64 k = start; k < end; k++) {
                tmp.p[k] = i < mid && (j == end || a->p[i].v <= a->p[j].v) ? a->p[i++] : a->p[j++];
            }
        }
        memcpy(a->p, tmp.p, a->n * sizeof(Num));
    }
    nums_free(&tmp);
}

static bool nums_has(const Nums* a, double v)
{
    for (int i = 0; i < a->n; i++) {
        if (a->p[i].v == v) return true;
    }
    return false;
}

// ----------------------------------------------------------------------------
// Notes

static bool split_note(c11_sv text, int* semitone, c11_sv* rest)
{
    static const int LETTERS[] = {9, 11, 0, 2, 4, 5, 7};    // A to G
    char c = text.size ? text.data[0] & ~0x20 : 0;
    if (c < 'A' || c > 'G' || (text.data[0] & 0x80)) {
        return ValueError("not a note name: %q", text);
    }
    *semitone = LETTERS[c - 'A'];
    int i = 1;
    for (; i < text.size && (text.data[i] == '#' || text.data[i] == 'b'); i++) {
        *semitone += text.data[i] == '#' ? 1 : -1;
    }
    *rest = (c11_sv){text.data + i, text.size - i};
    return true;
}

static bool note_value(c11_sv name, py_i64 octave, Num* out)
{
    int semitone;
    c11_sv rest;
    if (!split_note(name, &semitone, &rest)) return false;
    if (rest.size) {
        int i = rest.data[0] == '-';
        bool ok = i < rest.size && rest.size - i <= 18;     // fits an int
        octave = 0;
        for (; i < rest.size; i++) {
            ok = ok && rest.data[i] >= '0' && rest.data[i] <= '9';
            octave = octave * 10 + rest.data[i] - '0';
        }
        if (!ok) return ValueError("not a note name: %q", name);
        if (rest.data[0] == '-') octave = -octave;
    }
    *out = num_int(((double)octave + 2) * 12 + semitone);
    return true;
}

static bool root_value(py_Ref root, Num* out)
{
    return py_isstr(root) ? note_value(py_tosv(root), 3, out) : num_get(root, out);
}

// note(name, octave=3)
static bool music_note(int argc, py_Ref argv)
{
    Num p;
    if (!py_checkstr(py_arg(0)) || !py_checkint(py_arg(1))) return false;
    if (!note_value(py_tosv(py_arg(0)), py_toint(py_arg(1)), &p)) return false;
    num_put(py_retval(), p);
    return true;
}

// name(pitch, flats=False, octave=True)
static bool music_name(int argc, py_Ref argv)
{
    if (!py_checkint(py_arg(0))) return false;
    int flats = py_bool(py_arg(1)), octave = py_bool(py_arg(2));
    if (flats < 0 || octave < 0) return false;
    py_i64 pitch = py_toint(py_arg(0));
    const char* text = (flats ? FLATS : SHARPS)[int_mod(pitch, 12)];
    if (octave) {
        py_newfstr(py_retval(), "%s%i", text, (int64_t)(int_div(pitch, 12) - 2));
    } else {
        py_newstr(py_retval(), text);
    }
    return true;
}

// mtof(pitch, a4=440.0)
static bool music_mtof(int argc, py_Ref argv)
{
    double pitch, a4;
    if (!py_castfloat(py_arg(0), &pitch) || !py_castfloat(py_arg(1), &a4)) return false;
    py_newfloat(py_retval(), a4 * dmath_pow(2.0, (pitch - 69) / 12));
    return true;
}

// ftom(freq, a4=440.0)
static bool music_ftom(int argc, py_Ref argv)
{
    double freq, a4;
    if (!py_castfloat(py_arg(0), &freq) || !py_castfloat(py_arg(1), &a4)) return false;
    if (a4 == 0.0) return ZeroDivisionError("float division by zero");
    py_newfloat(py_retval(), 69 + 12 * dmath_log2(freq / a4));
    return true;
}

// interval(low, high)
static bool music_interval(int argc, py_Ref argv)
{
    Num low, high;
    if (!root_value(py_arg(1), &high) || !root_value(py_arg(0), &low)) return false;
    if (low.f || high.f) return TypeError("interval() needs whole pitches");
    py_i64 n = (py_i64)fabs(high.v - low.v);
    py_newstr(py_retval(), INTERVALS[n <= 12 ? n : (n - 1) % 12 + 1]);
    return true;
}

// ----------------------------------------------------------------------------
// Scales

static bool scale_get(py_Ref scale, Nums* out)
{
    if (!py_isstr(scale)) return nums_get(out, scale);
    int found = py_dict_getitem(table(N_SCALES), scale);
    if (found < 0) return false;
    if (!found) return ValueError("unknown scale %q: see _music.SCALES", py_tosv(scale));
    return nums_get(out, py_retval());
}

static bool step_value(py_i64 n, Num root, const Nums* steps, Num* out)
{
    if (steps->n == 0) return ZeroDivisionError("integer division by zero");
    *out = num_add(num_add(root, num_int(12.0 * int_div(n, steps->n))), steps->p[int_mod(n, steps->n)]);
    return true;
}

// `count` steps from n, `by` apart, as a list
static bool step_list(py_i64 n, int by, py_i64 count, Num root, Nums* steps)
{
    py_newlist(py_retval());
    for (py_i64 i = 0; i < count; i++) {
        Num p;
        if (!loop_check(i) || !step_value(n + i * by, root, steps, &p)) return false;
        num_put(py_list_emplace(py_retval()), p);
    }
    return true;
}

// scale(root, scale='major', octaves=1)
static bool music_scale(int argc, py_Ref argv)
{
    Num root;
    Nums steps;
    if (!py_checkint(py_arg(2)) || !root_value(py_arg(0), &root) || !scale_get(py_arg(1), &steps)) return false;
    bool ok = step_list(0, 1, py_toint(py_arg(2)) * steps.n + 1, root, &steps);
    nums_free(&steps);
    return ok;
}

// step(n, root, scale='major')
static bool music_step(int argc, py_Ref argv)
{
    Num root, out;
    Nums steps;
    if (!py_checkint(py_arg(0)) || !scale_get(py_arg(2), &steps)) return false;
    bool ok = root_value(py_arg(1), &root) && step_value(py_toint(py_arg(0)), root, &steps, &out);
    nums_free(&steps);
    if (ok) num_put(py_retval(), out);
    return ok;
}

// in_scale(pitch, root, scale='major')
static bool music_in_scale(int argc, py_Ref argv)
{
    Num pitch, root;
    Nums steps;
    if (!num_get(py_arg(0), &pitch) || !root_value(py_arg(1), &root) || !scale_get(py_arg(2), &steps)) return false;
    py_newbool(py_retval(), nums_has(&steps, mod12(pitch.v - root.v)));
    nums_free(&steps);
    return true;
}

// False if no pitch is found
static bool snap_value(double pitch, double root, const Nums* steps, double* best)
{
    bool found = false;
    double below = floor(pitch);
    for (int i = -12; i < 13; i++) {
        double p = below + i;
        if (nums_has(steps, mod12(p - root)) && (!found || fabs(p - pitch) < fabs(*best - pitch))) {
            *best = p;
            found = true;
        }
    }
    return found;
}

// snap(pitch, root, scale='major')
static bool music_snap(int argc, py_Ref argv)
{
    Num pitch, root;
    Nums steps;
    double best;
    if (!num_get(py_arg(0), &pitch) || !root_value(py_arg(1), &root) || !scale_get(py_arg(2), &steps)) return false;
    if (snap_value(pitch.v, root.v, &steps, &best)) {
        py_newint(py_retval(), (py_i64)best);
    } else {
        py_newnone(py_retval());
    }
    nums_free(&steps);
    return true;
}

// transpose(pitch, n, root, scale='major')
static bool music_transpose(int argc, py_Ref argv)
{
    Num pitch, root, out;
    Nums steps;
    double best;
    if (!num_get(py_arg(0), &pitch) || !py_checkint(py_arg(1)) || !root_value(py_arg(2), &root)
        || !scale_get(py_arg(3), &steps)) return false;
    bool ok = snap_value(pitch.v, root.v, &steps, &best);
    if (!ok) {
        TypeError("transpose() needs a scale with pitches");
    } else if (root.f) {
        ok = TypeError("transpose() needs a whole root");
    } else {
        double offset = best - root.v;
        int i = 0;
        while (steps.p[i].v != mod12(offset)) i++;      // snap_value() found it
        ok = step_value((py_i64)floor(offset / 12) * steps.n + i + py_toint(py_arg(1)), root, &steps, &out);
    }
    nums_free(&steps);
    if (ok) num_put(py_retval(), out);
    return ok;
}

typedef struct {
    Nums classes;           // the pitch classes to find, each once
    py_StackRef found;
} FindScales;

static bool find_in_scale(py_Ref key, py_Ref val, void* ctx)
{
    FindScales* self = ctx;
    Nums steps;
    if (!scale_get(key, &steps)) return false;
    for (int root = 0; root < 12; root++) {
        int i = 0;
        while (i < self->classes.n && nums_has(&steps, mod12(self->classes.p[i].v - root))) i++;
        if (i == self->classes.n) {
            py_Ref pair = py_newtuple(py_list_emplace(self->found), 2);
            py_newstr(&pair[0], SHARPS[root]);
            pair[1] = *key;
        }
    }
    nums_free(&steps);
    return true;
}

// find_scales(pitches, names=None)
static bool music_find_scales(int argc, py_Ref argv)
{
    FindScales self;
    int given = py_bool(py_arg(1));
    if (given < 0 || !nums_get(&self.classes, py_arg(0))) return false;
    int n_pitches = self.classes.n;
    self.classes.n = 0;
    for (int i = 0; i < n_pitches; i++) {
        double c = mod12(self.classes.p[i].v);
        if (!loop_check(i)) {
            nums_free(&self.classes);
            return false;
        }
        if (!nums_has(&self.classes, c)) self.classes.p[self.classes.n++] = num_int(c);
    }
    self.found = py_pushtmp();
    py_newlist(self.found);
    bool ok = true;
    if (given) {
        py_Ref items;
        int n = seq_make(py_arg(1)) ? seq_get(py_arg(1), &items) : -1;
        ok = n >= 0;
        for (int i = 0; ok && i < n; i++) {
            ok = find_in_scale(&items[i], NULL, &self);
        }
    } else {
        ok = py_dict_apply(table(N_SCALES), find_in_scale, &self);
    }
    nums_free(&self.classes);
    if (!ok) return false;
    py_assign(py_retval(), self.found);
    py_pop();
    return true;
}

// ----------------------------------------------------------------------------
// Chords

static bool chord_get(py_Ref kind, Nums* out)
{
    if (!py_isstr(kind)) return nums_get(out, kind);
    py_TValue key = *kind;
    int found = py_dict_getitem(table(N_ALIASES), &key);
    if (found < 0) return false;
    if (found) key = *py_retval();
    found = py_dict_getitem(table(N_CHORDS), &key);
    if (found < 0) return false;
    if (!found) return ValueError("unknown chord %q: see _music.CHORDS", py_tosv(&key));
    return nums_get(out, py_retval());
}

// Sorts, then moves the lowest pitch above the others n times, or the highest below them.
// False with TimeoutError
static bool nums_invert(Nums* a, py_i64 n)
{
    nums_sort(a);
    if (a->n == 0) return true;
    size_t rest = (a->n - 1) * sizeof(Num);
    py_i64 i = 0;
    for (; n > 0; n--) {
        Num p = a->p[0];
        do {
            p.v += 12;
            if (!loop_check(i++)) return false;
        } while (p.v <= a->p[a->n - 1].v);
        memmove(a->p, a->p + 1, rest);
        a->p[a->n - 1] = p;
    }
    for (; n < 0; n++) {
        Num p = a->p[a->n - 1];
        do {
            p.v -= 12;
            if (!loop_check(i++)) return false;
        } while (p.v >= a->p[0].v);
        memmove(a->p + 1, a->p, rest);
        a->p[0] = p;
    }
    return true;
}

static bool chord_value(Num root, py_Ref kind, py_i64 inversion, Nums* out)
{
    if (!chord_get(kind, out)) return false;
    if (out->n == 0 && inversion != 0) return IndexError("a chord without notes has no inversions");
    for (int i = 0; i < out->n; i++) {
        out->p[i] = num_add(root, out->p[i]);
    }
    if (nums_invert(out, inversion)) return true;
    nums_free(out);
    return false;
}

// chord(root, kind='', inversion=0)
static bool music_chord(int argc, py_Ref argv)
{
    Num root;
    Nums out;
    if (!py_checkint(py_arg(2)) || !root_value(py_arg(0), &root)
        || !chord_value(root, py_arg(1), py_toint(py_arg(2)), &out)) return false;
    nums_put(py_retval(), &out);
    nums_free(&out);
    return true;
}

// symbol(text, octave=3)
static bool music_symbol(int argc, py_Ref argv)
{
    if (!py_checkstr(py_arg(0)) || !py_checkint(py_arg(1))) return false;
    c11_sv text = py_tosv(py_arg(0)), rest, low = {NULL, 0};
    const char* slash = memchr(text.data, '/', text.size);
    if (slash) {
        low = (c11_sv){slash + 1, (int)(text.data + text.size - slash - 1)};
        text.size = (int)(slash - text.data);
        const char* second = memchr(low.data, '/', low.size);
        if (second) low.size = (int)(second - low.data);
    }
    int semitone;
    if (!split_note(text, &semitone, &rest)) return false;
    py_TValue kind;
    py_newstrv(&kind, rest);
    Nums out, all;
    if (!chord_value(num_int(((double)py_toint(py_arg(1)) + 2) * 12 + semitone), &kind, 0, &out)) return false;
    if (slash) {
        Num bass;
        if (!note_value(low, 3, &bass)) {
            nums_free(&out);
            return false;
        }
        nums_new(&all, out.n + 1);
        all.p[0] = (Num){out.p[0].v - mod12(out.p[0].v - bass.v), out.p[0].f};
        all.n = 1;
        for (int i = 0; i < out.n; i++) {
            if (mod12(out.p[i].v - all.p[0].v) != 0) all.p[all.n++] = out.p[i];
        }
        nums_put(py_retval(), &all);
        nums_free(&all);
    } else {
        nums_put(py_retval(), &out);
    }
    nums_free(&out);
    return true;
}

// invert(pitches, n=1)
static bool music_invert(int argc, py_Ref argv)
{
    Nums a;
    if (!py_checkint(py_arg(1)) || !nums_get(&a, py_arg(0))) return false;
    if (a.n == 0 && py_toint(py_arg(1)) != 0) return IndexError("a chord without notes has no inversions");
    bool ok = nums_invert(&a, py_toint(py_arg(1)));
    if (ok) nums_put(py_retval(), &a);
    nums_free(&a);
    return ok;
}

// stack(n, root, scale='major', size=3)
static bool music_stack(int argc, py_Ref argv)
{
    Num root;
    Nums steps;
    if (!py_checkint(py_arg(0)) || !py_checkint(py_arg(3)) || !root_value(py_arg(1), &root)
        || !scale_get(py_arg(2), &steps)) return false;
    bool ok = step_list(py_toint(py_arg(0)), 2, py_toint(py_arg(3)), root, &steps);
    nums_free(&steps);
    return ok;
}

static bool numeral_value(c11_sv text, Num root, const Nums* steps, Nums* out)
{
    int shift = 0;
    while (text.size && (text.data[0] == '#' || text.data[0] == 'b')) {
        shift += text.data[0] == '#' ? 1 : -1;
        text = (c11_sv){text.data + 1, text.size - 1};
    }
    char lower[4] = "";
    int n = 0, uppers = 0;
    for (; n < text.size && memchr("ivIV", text.data[n], 4); n++) {
        uppers += text.data[n] < 'a';
        if (n < 3) lower[n] = text.data[n] | 0x20;
    }
    int degree = 0;
    while (degree < 7 && strcmp(lower, NUMERALS[degree])) degree++;
    if (degree == 7 || n > 3 || (uppers && uppers != n)) {
        return ValueError("not a roman numeral: %q", text);
    }
    py_TValue kind;
    py_newstrv(&kind, (c11_sv){text.data + n, text.size - n});
    if (!uppers) {
        py_TValue minor;
        py_newfstr(&minor, "m%v", (c11_sv){text.data + n, text.size - n});
        int found = py_dict_getitem(table(N_CHORDS), &minor);
        if (found < 0) return false;
        if (found) kind = minor;
    }
    Num p;
    if (!step_value(degree, root, steps, &p)) return false;
    return chord_value(num_add(p, num_int(shift)), &kind, 0, out);
}

// numeral(text, root, scale='major')
static bool music_numeral(int argc, py_Ref argv)
{
    Num root;
    Nums steps, out;
    if (!py_checkstr(py_arg(0)) || !root_value(py_arg(1), &root) || !scale_get(py_arg(2), &steps)) return false;
    bool ok = numeral_value(py_tosv(py_arg(0)), root, &steps, &out);
    nums_free(&steps);
    if (!ok) return false;
    nums_put(py_retval(), &out);
    nums_free(&out);
    return true;
}

static double movement(const Nums* a, const Nums* b)
{
    double sum = 0;
    for (int i = 0; i < b->n; i++) {
        double least = fabs(a->p[a->n == b->n ? i : 0].v - b->p[i].v);
        for (int j = 1; a->n != b->n && j < a->n; j++) {
            least = fmin(least, fabs(b->p[i].v - a->p[j].v));
        }
        sum += least;
    }
    return sum;
}

// Sorts previous. False with IndexError if it is empty, or TimeoutError.
static bool lead_value(Nums* previous, const Nums* pitches, Nums* best)
{
    int n = pitches->n;
    if (n && previous->n == 0) return IndexError("lead() needs a previous chord");
    nums_new(best, n);
    if (n == 0) return true;
    nums_sort(previous);
    Nums voicings, v;       // the n inversions, one after another
    nums_new(&voicings, (py_i64)n * n);
    nums_new(&v, n);
    bool ok = true;
    for (int i = 0; ok && i < n; i++) {
        memcpy(v.p, pitches->p, n * sizeof(Num));
        ok = nums_invert(&v, i) && vm_timeout_check();
        memcpy(voicings.p + (py_i64)i * n, v.p, n * sizeof(Num));
    }
    // Beyond an octave from the previous chord, every voice only moves further.
    double low = floor((previous->p[0].v - 12 - voicings.p[(py_i64)n * n - 1].v) / 12);
    double high = floor((previous->p[previous->n - 1].v + 12 - voicings.p[0].v) / 12) + 1;
    double best_cost = INFINITY;
    for (double octave = low; ok && octave <= high; octave++) {
        for (int i = 0; ok && i < n; i++) {
            ok = vm_timeout_check();
            for (int j = 0; j < n; j++) {
                v.p[j] = num_add(voicings.p[(py_i64)i * n + j], num_int(12 * octave));
            }
            double cost = movement(previous, &v);
            if (cost < best_cost) {
                best_cost = cost;
                memcpy(best->p, v.p, n * sizeof(Num));
            }
        }
    }
    nums_free(&v);
    nums_free(&voicings);
    if (!ok) nums_free(best);
    return ok;
}

// lead(previous, pitches)
static bool music_lead(int argc, py_Ref argv)
{
    Nums previous, pitches, best;
    if (!nums_get(&previous, py_arg(0))) return false;
    bool ok = nums_get(&pitches, py_arg(1));
    if (ok) {
        ok = lead_value(&previous, &pitches, &best);
        if (ok) {
            if (pitches.n) {
                nums_put(py_retval(), &best);
            } else {
                py_newnone(py_retval());
            }
            nums_free(&best);
        }
        nums_free(&pitches);
    }
    nums_free(&previous);
    return ok;
}

// Append a chord to the list, led from the last one if smooth
static bool progression_add(py_StackRef chords, c11_sv text, Num root, const Nums* steps, bool smooth)
{
    Nums pitches, previous, best;
    if (!numeral_value(text, root, steps, &pitches)) return false;
    bool ok = true;
    int n = py_list_len(chords);
    if (smooth && n > 0) {
        ok = nums_get(&previous, py_list_getitem(chords, n - 1));
        if (ok) {
            ok = lead_value(&previous, &pitches, &best);
            nums_free(&previous);
        }
        if (ok) {
            nums_put(py_list_emplace(chords), &best);
            nums_free(&best);
        }
    } else {
        nums_put(py_list_emplace(chords), &pitches);
    }
    nums_free(&pitches);
    return ok;
}

// progression(numerals, root, scale='major', smooth=False)
static bool music_progression(int argc, py_Ref argv)
{
    Num root;
    Nums steps;
    int smooth = py_bool(py_arg(3));
    if (smooth < 0 || !root_value(py_arg(1), &root) || !scale_get(py_arg(2), &steps)) return false;
    py_StackRef chords = py_pushtmp();
    py_newlist(chords);
    bool ok = true;
    if (py_isstr(py_arg(0))) {
        c11_sv text = py_tosv(py_arg(0));
        for (int i = 0; ok && i < text.size;) {
            int start = i;
            while (i < text.size && !strchr(" \t\r\n", text.data[i])) i++;
            if (i > start) {
                ok = vm_timeout_check() && progression_add(chords, (c11_sv){text.data + start, i - start}, root, &steps, smooth);
            }
            i++;
        }
    } else {
        py_Ref items;
        int n = seq_make(py_arg(0)) ? seq_get(py_arg(0), &items) : -1;
        ok = n >= 0;
        for (int i = 0; ok && i < n; i++) {
            ok = vm_timeout_check() && py_checkstr(&items[i]) && progression_add(chords, py_tosv(&items[i]), root, &steps, smooth);
        }
    }
    nums_free(&steps);
    if (!ok) return false;
    py_assign(py_retval(), chords);
    py_pop();
    return true;
}

typedef struct {
    Nums shape;
    c11_sv kind;
    bool found;
} Identify;

static bool identify_kind(py_Ref key, py_Ref val, void* ctx)
{
    Identify* self = ctx;
    Nums steps;
    if (!nums_get(&steps, val)) return false;
    bool same = steps.n == self->shape.n;
    if (same) {
        for (int i = 0; i < steps.n; i++) steps.p[i].v = mod12(steps.p[i].v);
        nums_sort(&steps);
        for (int i = 0; same && i < steps.n; i++) same = steps.p[i].v == self->shape.p[i].v;
    }
    nums_free(&steps);
    if (same) {
        self->kind = py_tosv(key);
        self->found = true;
    }
    return !same;       // stop at the first match
}

// identify(pitches, flats=False)
static bool music_identify(int argc, py_Ref argv)
{
    Nums pitches, classes;
    int flats = py_bool(py_arg(1));
    if (flats < 0 || !nums_get(&pitches, py_arg(0))) return false;
    py_newnone(py_retval());
    if (pitches.n == 0) return true;
    const char* const* names = flats ? FLATS : SHARPS;
    nums_sort(&pitches);
    Num bass = {mod12(pitches.p[0].v), pitches.p[0].f};
    nums_new(&classes, pitches.n);
    classes.n = 0;
    for (int i = 0; i < pitches.n; i++) {
        double c = mod12(pitches.p[i].v);
        if (!loop_check(i)) {
            nums_free(&pitches);
            nums_free(&classes);
            return false;
        }
        if (!nums_has(&classes, c)) classes.p[classes.n++] = (Num){c, pitches.p[i].f};
    }
    nums_free(&pitches);
    nums_sort(&classes);

    Identify self = {.found = false};
    nums_new(&self.shape, classes.n);
    bool ok = true;
    for (int i = -1; ok && !self.found && i < classes.n; i++) {     // the bass first
        Num root = i < 0 ? bass : classes.p[i];
        if (i >= 0 && root.v == bass.v) continue;
        for (int j = 0; j < classes.n; j++) self.shape.p[j] = num_int(mod12(classes.p[j].v - root.v));
        nums_sort(&self.shape);
        ok = py_dict_apply(table(N_CHORDS), identify_kind, &self) || self.found;
        if (self.found) {
            if (root.f || bass.f) {
                ok = TypeError("identify() needs whole pitches");
            } else if (root.v == bass.v) {
                py_newfstr(py_retval(), "%s%v", names[(int)root.v], self.kind);
            } else {
                py_newfstr(py_retval(), "%s%v/%s", names[(int)root.v], self.kind, names[(int)bass.v]);
            }
        }
    }
    nums_free(&self.shape);
    nums_free(&classes);
    return ok;
}

// ----------------------------------------------------------------------------

static void set_strings(py_GlobalRef mod, const char* name, const char* const* items, int n, bool list)
{
    py_StackRef tmp = py_pushtmp();
    if (list) {
        py_newlistn(tmp, n);
    } else {
        py_newtuple(tmp, n);
    }
    for (int i = 0; i < n; i++) {
        py_newstr(list ? py_list_getitem(tmp, i) : py_tuple_getitem(tmp, i), items[i]);
    }
    py_setdict(mod, py_name(name), tmp);
    py_pop();
}

static void set_table(py_GlobalRef mod, py_Name name, const Table* items, int n)
{
    py_StackRef dict = py_pushtmp();
    py_newdict(dict);
    py_StackRef steps = py_pushtmp();
    for (int i = 0; i < n; i++) {
        py_Ref data = py_newtuple(steps, items[i].n);
        for (int j = 0; j < items[i].n; j++) py_newint(&data[j], items[i].steps[j]);
        py_dict_setitem_by_str(dict, items[i].name, steps);
    }
    py_setdict(mod, name, dict);
    py_shrink(2);
}

void cmod_init_music(py_GlobalRef mod)
{
    N_SCALES = py_name("SCALES");
    N_CHORDS = py_name("CHORDS");
    N_ALIASES = py_name("CHORD_ALIASES");
    set_strings(mod, "SHARPS", SHARPS, COUNT(SHARPS), false);
    set_strings(mod, "FLATS", FLATS, COUNT(FLATS), false);
    set_strings(mod, "INTERVALS", INTERVALS, COUNT(INTERVALS), false);
    set_strings(mod, "NUMERALS", NUMERALS, COUNT(NUMERALS), true);
    set_table(mod, N_SCALES, SCALES, COUNT(SCALES));
    set_table(mod, N_CHORDS, CHORDS, COUNT(CHORDS));
    py_StackRef tmp = py_pushtmp();
    py_newdict(tmp);
    for (int i = 0; i < COUNT(ALIASES); i++) {
        py_TValue kind;
        py_newstr(&kind, ALIASES[i][1]);
        py_dict_setitem_by_str(tmp, ALIASES[i][0], &kind);
    }
    py_setdict(mod, N_ALIASES, tmp);
    py_newdict(tmp);
    for (const char* c = "CDEFGAB"; *c; c++) {
        int semitone;
        c11_sv rest;
        py_TValue value;
        split_note((c11_sv){c, 1}, &semitone, &rest);
        py_newint(&value, semitone);
        char key[2] = {*c, 0};
        py_dict_setitem_by_str(tmp, key, &value);
    }
    py_setdict(mod, py_name("LETTERS"), tmp);
    py_pop();

    py_bind(mod, "note(name, octave=3)", music_note);
    py_bind(mod, "name(pitch, flats=False, octave=True)", music_name);
    py_bind(mod, "mtof(pitch, a4=440.0)", music_mtof);
    py_bind(mod, "ftom(freq, a4=440.0)", music_ftom);
    py_bind(mod, "interval(low, high)", music_interval);
    py_bind(mod, "scale(root, scale='major', octaves=1)", music_scale);
    py_bind(mod, "step(n, root, scale='major')", music_step);
    py_bind(mod, "in_scale(pitch, root, scale='major')", music_in_scale);
    py_bind(mod, "snap(pitch, root, scale='major')", music_snap);
    py_bind(mod, "transpose(pitch, n, root, scale='major')", music_transpose);
    py_bind(mod, "find_scales(pitches, names=None)", music_find_scales);
    py_bind(mod, "chord(root, kind='', inversion=0)", music_chord);
    py_bind(mod, "symbol(text, octave=3)", music_symbol);
    py_bind(mod, "invert(pitches, n=1)", music_invert);
    py_bind(mod, "stack(n, root, scale='major', size=3)", music_stack);
    py_bind(mod, "numeral(text, root, scale='major')", music_numeral);
    py_bind(mod, "progression(numerals, root, scale='major', smooth=False)", music_progression);
    py_bind(mod, "lead(previous, pitches)", music_lead);
    py_bind(mod, "identify(pitches, flats=False)", music_identify);
}
