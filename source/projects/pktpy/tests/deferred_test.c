// deferred_test.c: deferred.c against pocketpy, without Max.

#include "deferred.h"

#include <stdio.h>

static int failures = 0;

#define CHECK(cond)                                                           \
    do {                                                                      \
        if (!(cond)) {                                                        \
            fprintf(stderr, "%s:%d: CHECK(%s)\n", __FILE__, __LINE__, #cond); \
            failures++;                                                       \
        }                                                                     \
    } while (0)

// True if the Python expression evaluates to True.
static int py_true(const char* expr)
{
    if (!py_eval(expr, NULL)) {
        py_printexc();
        py_clearexc(NULL);
        return 0;
    }
    return py_tobool(py_retval());
}

// Store callback `name` from __main__ with the given Python argument values.
static py_i64 store(py_Ref mod, const char* name, const char* args_expr)
{
    py_StackRef p0 = py_peek(0);
    if (!py_eval(args_expr, NULL)) {  // a tuple
        py_printexc();
        py_clearexc(p0);
        return -2;
    }
    py_StackRef args = py_pushtmp();
    *args = *py_retval();
    py_StackRef cb = py_pushtmp();
    *cb = *py_getglobal(py_name(name));
    py_i64 id = pktpy_deferred_store(mod, cb, py_tuple_len(args), py_tuple_data(args));
    py_shrink(2);
    return id;
}

static const char* SCRIPT =
    "log = []\n"
    "def cb(*args):\n"
    "    log.append(args)\n"
    "def boom():\n"
    "    raise ValueError('boom')\n";

int main(void)
{
    py_initialize();
    if (!py_exec(SCRIPT, "<test>", EXEC_MODE, NULL)) {
        py_printexc();
        return 1;
    }
    py_GlobalRef mod = py_newmodule("api");
    py_StackRef sp = py_peek(0);

    // Arguments are kept and passed; each id runs once.
    py_i64 a = store(mod, "cb", "(1, 'x', [2])");
    py_i64 b = store(mod, "cb", "()");
    CHECK(a > 0 && b > a);
    CHECK(py_peek(0) == sp);
    CHECK(pktpy_deferred_pending(mod) == 2);

    // The stored callback survives a collection with no other reference.
    CHECK(py_exec("del cb\nimport gc\ngc.collect()", "<test>", EXEC_MODE, NULL));
    CHECK(pktpy_deferred_run(mod, b) == 1);
    CHECK(pktpy_deferred_run(mod, a) == 1);
    CHECK(py_true("log == [(), (1, 'x', [2])]"));
    CHECK(pktpy_deferred_run(mod, a) == 0);  // already ran
    CHECK(pktpy_deferred_pending(mod) == 0);
    CHECK(py_peek(0) == sp);

    // A raising callback: cleared, stack unchanged, entry removed.
    py_i64 c = store(mod, "boom", "()");
    CHECK(pktpy_deferred_run(mod, c) == -1);
    CHECK(!py_checkexc());
    CHECK(py_peek(0) == sp);
    CHECK(pktpy_deferred_pending(mod) == 0);

    // Unknown id.
    CHECK(pktpy_deferred_run(mod, 999999) == 0);
    CHECK(py_peek(0) == sp);

    py_finalize();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("deferred_test: ok\n");
    return 0;
}
