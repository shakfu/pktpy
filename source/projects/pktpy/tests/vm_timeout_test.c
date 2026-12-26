// vm_timeout_test.c: vm_timeout.c against pocketpy, without Max.

#include "vm_timeout.h"
#include "builtin_modules.h"
#include "pocketpy.h"

#include <stdio.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond)                                                           \
    do {                                                                      \
        if (!(cond)) {                                                        \
            fprintf(stderr, "%s:%d: CHECK(%s)\n", __FILE__, __LINE__, #cond); \
            failures++;                                                       \
        }                                                                     \
    } while (0)

#define FOREVER "while True: pass"

static int64_t started;

static double elapsed(void) { return (double)(time_monotonic_ns() - started) / 1e6; }

typedef enum { RAN, STOPPED, RAISED } Result;

static Result run_limited(const char* code, long ms)
{
    py_StackRef p0 = py_peek(0);
    vm_timeout t;
    started = time_monotonic_ns();
    vm_timeout_begin(&t, ms);
    bool ok = py_exec(code, "<test>", EXEC_MODE, NULL);
    bool stopped = vm_timeout_end(&t);
    if (ok) {
        return RAN;
    }
    bool is_timeout = py_matchexc(tp_TimeoutError);
    py_clearexc(p0);
    return stopped && is_timeout ? STOPPED : RAISED;
}

static Result nested_result;

// nested(code, ms): like a message sent to another object. Returns "STOPPED" etc.
static bool nested(int argc, py_Ref argv)
{
    Result r = run_limited(py_tostr(py_arg(0)), (long)py_toint(py_arg(1)));
    nested_result = r;
    py_newstr(py_retval(), r == RAN ? "RAN" : r == STOPPED ? "STOPPED" : "RAISED");
    return true;
}

int main(void)
{
    py_initialize();
    py_bindfunc(py_getmodule("builtins"), "nested", nested);

    CHECK(run_limited("x = 1", 50) == RAN);
    CHECK(run_limited("1 / 0", 50) == RAISED);
    CHECK(run_limited(FOREVER, 100) == STOPPED);
    CHECK(elapsed() >= 99 && elapsed() < 1000);
    CHECK(vm_timeout_current() == 0);

    // a run that ended leaves nothing behind for the next, limited or not
    const char* busy = "import time\nt = time.time()\nwhile time.time() - t < 0.15: pass";
    CHECK(run_limited("x = 1", 50) == RAN && run_limited(busy, 0) == RAN);
    CHECK(run_limited("x = 1", 50) == RAN && run_limited(busy, 5000) == RAN);
    // the thread sleeps until 5 s from now, but a shorter limit wakes it
    CHECK(run_limited(FOREVER, 50) == STOPPED && elapsed() < 1000);

    // A nested run without a limit has the outer one; both stop. Python may not
    // see the result: the outer run can stop before it is assigned.
    nested_result = RAN;
    CHECK(run_limited("nested('" FOREVER "', 0)\n" FOREVER, 100) == STOPPED);
    CHECK(elapsed() < 1000);
    CHECK(nested_result == STOPPED);
    // a nested run cannot extend it
    nested_result = RAN;
    CHECK(run_limited("nested('" FOREVER "', 60000)\n" FOREVER, 100) == STOPPED);
    CHECK(elapsed() < 1000);
    CHECK(nested_result == STOPPED);
    // a shorter nested limit stops only the nested run
    CHECK(run_limited("r = nested('" FOREVER "', 50)\ndone = 1", 5000) == RAN);
    CHECK(py_exec("assert r == 'STOPPED' and done == 1", "<test>", EXEC_MODE, NULL));
    CHECK(run_limited("r = nested('" FOREVER "', 50)", 0) == RAN);

    // code that catches it goes on; time spent in one native call counts
    CHECK(run_limited("try:\n    while True: pass\nexcept TimeoutError:\n    x = 2", 50) == RAN);
    CHECK(run_limited("import time\ntime.sleep(0.2)\nx = 3\nx = 4", 50) == STOPPED);

    // each VM has its own limit
    py_switchvm(15);
    CHECK(run_limited(FOREVER, 50) == STOPPED);
    py_switchvm(0);

    // short runs, as for a stream of numbers
    int bad = 0;
    for (int i = 0; i < 20000; i++) {
        bad += run_limited("x = 1", 1000) != RAN;
    }
    CHECK(bad == 0);

    // Loops in the C modules stop too
    py_callbacks()->lazyimport = builtin_lazyimport;
    CHECK(run_limited("import _music, _sequencer\n"
                      "class M:\n"
                      "    step_ms = 100.0\n"
                      "    def send(self, *args): pass\n"
                      "p = _sequencer.Pattern([60], repeat=10**10)\n", 0) == RAN);
    const char* const LONG[] = {
        "_sequencer.euclid(1, 10**10)",
        "p.at(0)",
        "p.play(0, 0.0, M(), None)",
        "_music.scale(60, 'major', 10**10)",
        "_music.stack(0, 60, 'major', 10**10)",
        "_music.chord(60, '', 10**12)",
        "_music.invert([60, 64], -10**12)",
        "_music.invert([0, 1e300])",
        "_music.lead([1e300], [60])",
        "_music.lead([60], range(3000))",
        "_music.progression('I ' * 10**6, 60, 'major', True)",
        "_music.identify([i / 9973 for i in range(100000)])",
    };
    for (int i = 0; i < (int)(sizeof(LONG) / sizeof(LONG[0])); i++) {
        Result r = run_limited(LONG[i], 60);
        if (r != STOPPED || elapsed() > 1000) {
            fprintf(stderr, "%s: result %d after %.0f ms\n", LONG[i], r, elapsed());
            failures++;
        }
    }

    py_finalize();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("vm_timeout_test: ok\n");
    return 0;
}
