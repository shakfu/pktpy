// call_test.c: call.c against pocketpy, without Max.

#include "call.h"
#include "object_module.h"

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
    "    def getvalue(self):\n"
    "        return self.value\n"
    "t = T()\n";

static t_symbol* fake_sym(const char* s) { return strcmp(s, "a") == 0 ? &sym_a : NULL; }

// getvalue() returns `expr`: the number of atoms, or -1 if it failed.
static long value_of(const char* expr, t_atom* out)
{
    char code[128];
    snprintf(code, sizeof(code), "t.value = %s", expr);
    long count = 99;
    py_StackRef sp = py_peek(0);
    CHECK(py_exec(code, "<value>", EXEC_MODE, NULL));
    t_pktpy_ext_call r = pktpy_ext_getvalue("t", 0, out, &count, fake_sym);
    CHECK(py_peek(0) == sp && !py_checkexc());
    CHECK(r == PKTPY_EXT_CALLED || count == 0);
    return r == PKTPY_EXT_CALLED ? count : -1;
}

static void test_getvalue(void)
{
    t_atom v[PKTPY_EXT_MAX_ARGS];
    CHECK(value_of("7", v) == 1 && v[0].a_type == A_LONG && v[0].a_w.w_long == 7);
    CHECK(value_of("'a'", v) == 1 && v[0].a_type == A_SYM && v[0].a_w.w_sym == &sym_a);
    CHECK(value_of("(True, 0.5, 'a')", v) == 3 && v[0].a_w.w_long == 1 && v[1].a_w.w_float == 0.5);
    CHECK(value_of("[1] * 255", v) == 255 && v[254].a_w.w_long == 1);
    CHECK(value_of("None", v) == 0 && value_of("[]", v) == 0);
    CHECK(value_of("[1] * 256", v) == -1);
    CHECK(value_of("{'a': 1}", v) == -1 && value_of("[1, [2]]", v) == -1);
    long count = 99;
    CHECK(py_exec("class N: pass\nn = N()", "<n>", EXEC_MODE, NULL));
    CHECK(pktpy_ext_getvalue("n", 0, v, &count, fake_sym) == PKTPY_EXT_MISSING && count == 0);
}

// True if the script ran in `mod` and its class is named `name` (NULL: it has none).
static int loads_in(py_GlobalRef mod, const char* code, const char* name)
{
    py_StackRef sp = py_peek(0);
    if (!pktpy_ext_exec(code, "<script>", mod) || py_peek(0) != sp || py_checkexc()) {
        return 0;
    }
    if (py_isnil(py_retval())) {
        return name == NULL;
    }
    return name != NULL && strcmp(py_tpname(py_totype(py_retval())), name) == 0;
}

// True if the Python expression evaluates to True in `mod`.
static int true_in(py_GlobalRef mod, const char* expr)
{
    if (!py_eval(expr, mod)) {
        py_printexc();
        py_clearexc(NULL);
        return 0;
    }
    return py_tobool(py_retval());
}

static char* import_marked(const char* path, int* size)
{
    if (strcmp(path, "marked.py") != 0) {
        return NULL;
    }
    static const char SRC[] = "import __main__\n"
                              "class Imported: pass\n"
                              "__main__.external(Imported)\n";
    char* p = py_malloc(sizeof(SRC));
    memcpy(p, SRC, sizeof(SRC));
    if (size) {
        *size = (int)sizeof(SRC) - 1;
    }
    return p;
}

static void test_exec(void)
{
    // As api.external, which every script can reach and which sets a name in
    // __main__, not in the caller's module.
    CHECK(py_exec("def external(cls):\n"
                  "    global __pktpy_ext_external_class__\n"
                  "    __pktpy_ext_external_class__ = cls\n"
                  "    return cls\n"
                  "import builtins\n"
                  "builtins.external = external\n", "<test>", EXEC_MODE, NULL));
    const char* a = "@external\nclass A: pass\n";
    const char* named = "class External:\n    tag = 1\n";
    py_GlobalRef one = object_module_take(NULL);
    py_GlobalRef two = object_module_take(NULL);

    CHECK(loads_in(one, "x = 1\n", NULL));
    CHECK(loads_in(one, a, "A"));
    CHECK(loads_in(one, named, "External"));  // was A
    CHECK(loads_in(one, "x = 1\n", NULL));    // was A
    CHECK(loads_in(one, a, "A"));             // not the older External
    CHECK(true_in(one, "External.tag == 1"));  // the script's globals are kept

    // A script that raises: cleared, globals restored.
    py_StackRef sp = py_peek(0);
    CHECK(!pktpy_ext_exec("1 / 0\n", "<script>", one));
    CHECK(py_peek(0) == sp && !py_checkexc());
    CHECK(true_in(one, "External.tag == 1"));
    CHECK(py_true("__pktpy_ext_external_class__.__name__ == 'A'"));

    // Another object: same names, neither script changes the other's.
    CHECK(loads_in(two, "def helper(): return 'two'\n"
                        "class External:\n"
                        "    def f(self): return helper()\n", "External"));
    CHECK(loads_in(one, "def helper(): return 'one'\n", NULL));
    CHECK(true_in(two, "External().f() == 'two'"));
    CHECK(true_in(one, "External.tag == 1 and helper() == 'one'"));
    CHECK(true_in(two, "'x' not in globals() and 'A' not in globals()"));

    // A class marked in a module, which runs only on the first import.
    py_callbacks()->importfile = import_marked;
    CHECK(loads_in(one, "from marked import Imported\n", "Imported"));
    CHECK(loads_in(one, "from marked import Imported\n", "Imported"));
    CHECK(loads_in(two, "from marked import Imported\n", "Imported"));
    CHECK(loads_in(one, named, "External"));
    CHECK(loads_in(one, "from marked import Imported\n", "Imported"));
}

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

    test_getvalue();
    test_exec();

    py_finalize();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("call_test: ok\n");
    return 0;
}
