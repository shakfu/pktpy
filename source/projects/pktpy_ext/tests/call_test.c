// call_test.c: call.c against pocketpy, without Max.

#include "call.h"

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

static t_symbol sym_a = {"a", NULL};

static void set_long(t_atom* a, long v) { a->a_type = A_LONG; a->a_w.w_long = v; }
static void set_float(t_atom* a, double v) { a->a_type = A_FLOAT; a->a_w.w_float = v; }
static void set_sym(t_atom* a, t_symbol* s) { a->a_type = A_SYM; a->a_w.w_sym = s; }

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

static const char* SCRIPT =
    "class T:\n"
    "    def __init__(self):\n"
    "        self.log = []\n"
    "    def f(self, *args):\n"
    "        self.log.append((self.inlet, args))\n"
    "    def boom(self):\n"
    "        raise ValueError('boom')\n"
    "t = T()\n";

int main(void)
{
    py_initialize();
    if (!py_exec(SCRIPT, "<test>", EXEC_MODE, NULL)) {
        py_printexc();
        return 1;
    }

    // Mixed atom types; self.inlet is the given inlet during the call.
    t_atom av[3];
    set_long(av, 1);
    set_float(av + 1, 2.5);
    set_sym(av + 2, &sym_a);
    CHECK(pktpy_ext_call("t", "f", 2, 0, 3, av) == PKTPY_EXT_CALLED);
    CHECK(py_true("t.log == [(2, (1, 2.5, 'a'))]"));
    CHECK(py_true("t.inlet == 0"));  // restored

    // More arguments than registers: the old code wrote past reg[14].
    t_atom many[40];
    for (int i = 0; i < 40; i++) {
        set_long(many + i, i);
    }
    CHECK(pktpy_ext_call("t", "f", 1, 3, 40, many) == PKTPY_EXT_CALLED);
    CHECK(py_true("t.log[-1] == (1, tuple(range(40)))"));
    CHECK(py_true("t.inlet == 3"));
    CHECK(py_true("sum(range(5)) == 10"));  // VM still sound

    // Missing method: nothing runs, the stack is unchanged.
    py_StackRef sp = py_peek(0);
    CHECK(pktpy_ext_call("t", "nosuch", 0, 0, 0, NULL) == PKTPY_EXT_MISSING);
    CHECK(py_peek(0) == sp);
    CHECK(!py_checkexc());

    // A raising method: exception cleared, stack restored, inlet restored.
    CHECK(pktpy_ext_call("t", "boom", 1, 0, 0, NULL) == PKTPY_EXT_FAILED);
    CHECK(py_peek(0) == sp);
    CHECK(!py_checkexc());
    CHECK(py_true("t.inlet == 0"));

    // Unknown instance, too many arguments.
    CHECK(pktpy_ext_call("nobody", "f", 0, 0, 0, NULL) == PKTPY_EXT_FAILED);
    CHECK(pktpy_ext_call("t", "f", 0, 0, PKTPY_EXT_MAX_ARGS + 1, many) == PKTPY_EXT_FAILED);

    py_finalize();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("call_test: ok\n");
    return 0;
}
