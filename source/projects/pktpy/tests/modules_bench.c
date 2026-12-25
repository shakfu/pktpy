// modules_bench.c: time modules/ and modules_c/. See docs/dev/modules_in_c.md.
//
// Prints the CPU time of a call: the least of many short runs, without the cost of the
// loop. The runs of both variants alternate. The api module is a stub in C, as in Max;
// Metro's time does not include Max's own work. argv[1]: runs

#include "builtin_modules.h"
#include "modules_c/cmod.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static double seconds(void)
{
    struct timespec t;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t);
    return t.tv_sec + t.tv_nsec * 1e-9;
}

static double g_now[3];     // of each VM
static long g_sent;

static bool api_none(int argc, py_Ref argv) { py_newnone(py_retval()); return true; }
static bool api_getftime(int argc, py_Ref argv) { py_newfloat(py_retval(), g_now[py_currentvm()]); return true; }
static bool api_advance(int argc, py_Ref argv) { g_now[py_currentvm()] += 125.0; py_newnone(py_retval()); return true; }
static bool api_schedule(int argc, py_Ref argv) { g_sent++; py_newnone(py_retval()); return true; }
static bool api_one(int argc, py_Ref argv) { py_newint(py_retval(), 1); return true; }
static bool api_new(int argc, py_Ref argv) { py_newobject(py_retval(), py_gettype("api", py_name("Stub")), -1, 0); return true; }

static void api_init(void)
{
    py_GlobalRef mod = py_newmodule("api");
    py_Type type = py_newtype("Stub", tp_object, mod, NULL);    // a Clock or an Outlet
    py_setdict(mod, py_name("Stub"), py_tpobject(type));
    py_bindmethod(type, "fdelay", api_none);
    py_bindmethod(type, "unset", api_none);
    py_bindmethod(type, "pointer", api_one);
    py_bindfunc(mod, "Clock", api_new);
    py_bindfunc(mod, "Outlet", api_new);
    py_bindfunc(mod, "clock_getftime", api_getftime);
    py_bindfunc(mod, "schedule", api_schedule);
    py_bindfunc(mod, "unschedule", api_none);
    py_bindfunc(mod, "advance", api_advance);
}

static void check(bool ok)
{
    if (!ok) {
        py_printexc();
        exit(1);
    }
}

static const char* SETUP =
    "import api, clocking, music, sequencer\n"
    "from sequencer import Pattern\n"
    "class PyMetro:\n"
    "    step_ms = 125.0\n"
    "    def send(self, *args): pass\n"
    "pymetro = PyMetro()\n"
    "outlet = api.Outlet()\n"
    "chord = [60, 64, 67, 71]\n"
    "one = Pattern([60, 63, 67, 70], velocity=[110, 80, 80, 80], gate=0.8)\n"
    "rich = Pattern([[60, 64, 67], 63, 67, [70, 74]], velocity=[110, 80, 80], repeat=[1, 2], chance=0.9)\n"
    "tune = Pattern([60, 62, 64, 65, 67, 69, 71, 72])\n"
    "empty = clocking.Metro(lambda n, time: None)\n"
    "plain = clocking.Metro(lambda n, time: one.play(n, time, plain, outlet))\n"
    "swung = clocking.Metro(lambda n, time: rich.play(n, time, swung, outlet), swing=0.2, division='16n')\n"
    "for m in (empty, plain, swung): m.start()\n"
    "def tick(m):\n"
    "    api.advance()\n"
    "    m._refill()\n";

static const struct {
    const char* name;
    const char* code;
} CASES[] = {
    {"(loop only)", "pass"},
    {"music.note('F#3')", "music.note('F#3')"},
    {"music.name(61)", "music.name(61)"},
    {"music.mtof(60)", "music.mtof(60)"},
    {"music.step(9, 60)", "music.step(9, 60)"},
    {"music.scale('C3', 'dorian')", "music.scale('C3', 'dorian')"},
    {"music.in_scale(61, 60)", "music.in_scale(61, 60)"},
    {"music.snap(61.3, 'C')", "music.snap(61.3, 'C')"},
    {"music.transpose(64, 2, 'C')", "music.transpose(64, 2, 'C')"},
    {"music.chord(60, 'm7', 1)", "music.chord(60, 'm7', 1)"},
    {"music.symbol('F#m7/E')", "music.symbol('F#m7/E')"},
    {"music.numeral('V7', 'C')", "music.numeral('V7', 'C')"},
    {"music.lead(4 notes, 4 notes)", "music.lead(chord, [62, 65, 69, 72])"},
    {"music.progression(4, smooth)", "music.progression('ii7 V7 Imaj7 vi7', 'C', 'major', True)"},
    {"music.identify(4 notes)", "music.identify([62, 65, 69, 72])"},
    {"music.identify(unknown)", "music.identify([60, 61, 62, 63])"},
    {"music.find_scales(4 notes)", "music.find_scales(chord)"},
    {"sequencer.euclid(5, 16)", "sequencer.euclid(5, 16)"},
    {"Pattern(8 steps)", "Pattern([60, 62, 64, 65, 67, 69, 71, 72])"},
    {"pattern.at(n), 1 note", "one.at(5)"},
    {"pattern.at(n), chords", "rich.at(5)"},
    {"pattern.play(n), 1 note", "one.play(5, 0.0, pymetro, outlet)"},
    {"pattern.transpose(12)", "tune.transpose(12)"},
    {"pattern.map(snap)", "tune.map(lambda p: music.snap(p, 'D'))"},
    {"clocking.ms('8nt', 120)", "clocking.ms('8nt', 120)"},
    {"Metro step, empty", "tick(empty)"},
    {"Metro step, 1 note", "tick(plain)"},
    {"Metro step, chords + swing", "tick(swung)"},
};
#define COUNT ((int)(sizeof(CASES) / sizeof(CASES[0])))

static double run_case(int vm, int i, int n)
{
    char name[16];
    snprintf(name, sizeof(name), "case_%d", i);
    py_switchvm(vm);
    py_TValue f = *py_getglobal(py_name(name)), arg;
    py_newint(&arg, n);
    double t = seconds();
    check(py_call(&f, 1, &arg));
    return seconds() - t;
}

int main(int argc, char** argv)
{
    py_GlobalRef (*imports[])(const char*) = {builtin_lazyimport, cmod_lazyimport};
    double load[2][3], best[2][COUNT];
    const char* names[] = {"clocking", "music", "sequencer"};
    int runs = argc > 1 ? atoi(argv[1]) : 100;
    py_initialize();
    for (int v = 0; v < 2; v++) {
        for (int m = 0; m < 3; m++) load[v][m] = 1e9;
        for (int r = 0; r < 20; r++) {
            py_switchvm(v + 1);
            py_resetvm();
            py_callbacks()->lazyimport = imports[v];
            api_init();
            check(py_exec("import math, random", "<bench>", EXEC_MODE, NULL));
            for (int m = 0; m < 3; m++) {
                double t = seconds();
                check(py_import(names[m]) == 1);
                t = seconds() - t;
                if (t < load[v][m]) load[v][m] = t;
            }
        }
        check(py_exec(SETUP, "<setup>", EXEC_MODE, NULL));
        for (int i = 0; i < COUNT; i++) {
            char code[512];
            snprintf(code, sizeof(code), "def case_%d(n):\n    for _ in range(n):\n        %s\n", i, CASES[i].code);
            check(py_exec(code, "<case>", EXEC_MODE, NULL));
        }
    }
    for (int i = 0; i < COUNT; i++) {
        int n[2];
        for (int v = 0; v < 2; v++) {
            run_case(v + 1, i, 10);     // a Metro catches up with the time of earlier cases
            best[v][i] = 1e9;
            n[v] = 10;
            while (run_case(v + 1, i, n[v]) < 0.001) n[v] *= 2;
        }
        for (int r = 0; r < runs * 2; r++) {
            int v = r % 2;
            double t = run_case(v + 1, i, n[v]) / n[v];
            if (t < best[v][i]) best[v][i] = t;
        }
    }
    printf("| Call | Python, us | C, us | Python / C |\n|-|-|-|-|\n");
    for (int i = 1; i < COUNT; i++) {
        double a = best[0][i] - best[0][0], b = best[1][i] - best[1][0];
        printf("| `%s` | %.2f | %.2f | %.1f |\n", CASES[i].name, a * 1e6, b * 1e6, a / b);
    }
    for (int m = 0; m < 3; m++) {
        printf("| `import %s` | %.0f | %.0f | %.1f |\n", names[m], load[0][m] * 1e6, load[1][m] * 1e6, load[0][m] / load[1][m]);
    }
    // Both must send the same for each step
    for (int v = 0; v < 2; v++) {
        g_sent = 0;
        run_case(v + 1, COUNT - 2, 1000);
        run_case(v + 1, COUNT - 2, 1000);
        printf("%s: %ld messages for 2000 steps, loop %.3f us\n", v ? "C" : "Python", g_sent, best[v][0] * 1e6);
    }
    return 0;
}
