// convert_test.c: convert.c against pocketpy, without Max.

#include "convert.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            fprintf(stderr, "%s:%d: CHECK(%s)\n", __FILE__, __LINE__, #cond); \
            failures++;                                                   \
        }                                                                 \
    } while (0)

// Stands in for gensym: one static symbol per distinct name is not needed here.
static t_symbol syms[16];
static int nsyms = 0;
static t_symbol* fake_gensym(const char* s)
{
    syms[nsyms].s_name = (char*)s;
    return &syms[nsyms++];
}

// Evaluate expr; the result stays in py_retval(), as in pktpy_eval.
static int convert(const char* expr, t_atom* atoms, int n)
{
    nsyms = 0;
    if (!py_eval(expr, NULL)) {
        py_printexc();
        return -100;
    }
    return pktpy_seq_to_atoms(py_retval(), atoms, n, fake_gensym);
}

static t_atom sym_atom(const char* s)
{
    t_atom a = {.a_type = A_SYM};
    a.a_w.w_sym = fake_gensym(s);
    return a;
}

static t_atom float_atom(double f)
{
    t_atom a = {.a_type = A_FLOAT};
    a.a_w.w_float = f;
    return a;
}

static t_atom long_atom(t_atom_long n)
{
    t_atom a = {.a_type = A_LONG};
    a.a_w.w_long = n;
    return a;
}

static int code_is(long argc, const t_atom* argv, const char* expected)
{
    char* code = pktpy_atoms_to_code(argc, argv);
    int same = code && strcmp(code, expected) == 0;
    if (!same) {
        fprintf(stderr, "got: %s\n", code ? code : "NULL");
    }
    py_free(code);
    return same;
}

static void test_atoms_to_code(void)
{
    nsyms = 0;
    t_atom a[3] = {sym_atom("x"), sym_atom("="), long_atom(-((t_atom_long)1 << 40))};
    CHECK(code_is(3, a, "x = -1099511627776"));
    a[2] = sym_atom("a \"b\"\\\n");
    CHECK(code_is(3, a, "x = \"a \\\"b\\\"\\\\\\n\""));
    a[2] = sym_atom("");
    CHECK(code_is(3, a, "x = \"\""));

    // One symbol is the code itself.
    a[0] = sym_atom("x = 1\ny = 2");
    CHECK(code_is(1, a, "x = 1\ny = 2"));

    a[0] = float_atom(0.1);
    CHECK(code_is(1, a, "0.1"));
    a[0] = float_atom(-3.0);
    CHECK(code_is(1, a, "-3.0"));
    const double floats[] = {0.1 + 0.2, 1.0 / 3, 1.23456789012345e-12, 1e20, -1.7976931348623157e308, 5e-324};
    for (int i = 0; i < 6; i++) {
        a[0] = float_atom(floats[i]);
        char* code = pktpy_atoms_to_code(1, a);
        CHECK(strtod(code, NULL) == floats[i] && strpbrk(code, ".e"));
        py_free(code);
    }

    CHECK(pktpy_atoms_to_code(0, NULL) == NULL);
    a[1].a_type = A_OBJ;
    CHECK(pktpy_atoms_to_code(2, a) == NULL);
}

static void test_starts_with_assignment(void)
{
    nsyms = 0;
    t_atom a[2] = {sym_atom("="), long_atom(1)};
    CHECK(pktpy_starts_with_assignment(2, a) && pktpy_starts_with_assignment(1, a));
    CHECK(!pktpy_starts_with_assignment(0, NULL));
    CHECK(!pktpy_starts_with_assignment(1, a + 1));
    const char* yes[] = {"+=", "//=", "**=", ">>="};
    const char* no[] = {"", "==", "<=", "!=", "+", "=x", "soften"};
    for (size_t i = 0; i < sizeof(yes) / sizeof(yes[0]); i++) {
        a[0] = sym_atom(yes[i]);
        CHECK(pktpy_starts_with_assignment(2, a));
    }
    for (size_t i = 0; i < sizeof(no) / sizeof(no[0]); i++) {
        a[0] = sym_atom(no[i]);
        CHECK(!pktpy_starts_with_assignment(2, a));
    }
}

static int call_gives(const char* func, long argc, const t_atom* argv, const char* expected)
{
    py_StackRef p0 = py_peek(0);
    int same = 0;
    if (!pktpy_call_numbers(func, argc, argv, NULL)) {
        same = expected == NULL;
        if (!same) {
            py_printexc();
        }
        py_clearexc(p0);
    } else if (expected) {
        py_push(py_retval()); // py_repr overwrites py_retval()
        same = py_repr(py_peek(-1)) && strcmp(py_tostr(py_retval()), expected) == 0;
        py_pop();
    }
    return same && py_peek(0) == p0;
}

static void test_call_numbers(void)
{
    nsyms = 0;
    t_atom a[2] = {long_atom(60), float_atom(0.5)};
    CHECK(pktpy_all_numbers(2, a));
    CHECK(!pktpy_all_numbers(0, a));

    CHECK(py_exec("def args(*n): return n\n"
                  "def two(a, b): return a + b\n"
                  "class C:\n"
                  "    def m(self, a): return a * 2\n"
                  "c = C()\n", "<test>", EXEC_MODE, NULL));
    CHECK(call_gives("args", 1, a, "(60,)"));       // an int stays an int
    CHECK(call_gives("args", 2, a, "(60, 0.5)"));
    CHECK(call_gives("two", 2, a, "60.5"));
    CHECK(call_gives("c.m", 1, a, "120"));
    CHECK(call_gives("float", 1, a, "60.0"));
    CHECK(call_gives("two", 1, a, NULL));            // wrong argument count
    CHECK(call_gives("missing", 1, a, NULL));
    CHECK(call_gives("c", 1, a, NULL));              // not callable

    static t_atom many[PKTPY_MAX_CALL_ARGS + 1];
    for (int i = 0; i <= PKTPY_MAX_CALL_ARGS; i++) {
        many[i] = long_atom(1);
    }
    CHECK(call_gives("lambda *n: sum(n)", PKTPY_MAX_CALL_ARGS, many, "1024"));
    CHECK(call_gives("args", PKTPY_MAX_CALL_ARGS + 1, many, NULL));

    a[1] = sym_atom("x");
    CHECK(!pktpy_all_numbers(2, a));
}

int main(void)
{
    py_initialize();
    t_atom a[8];

    // The eval result is converted in place: py_retval() must not be clobbered.
    CHECK(convert("[1.5, 2.5]", a, 8) == 2);
    CHECK(a[0].a_type == A_FLOAT && a[0].a_w.w_float == 1.5);
    CHECK(a[1].a_type == A_FLOAT && a[1].a_w.w_float == 2.5);

    CHECK(convert("(1, 'a', 2.0, True)", a, 8) == 4);
    CHECK(a[0].a_type == A_LONG && a[0].a_w.w_long == 1);
    CHECK(a[1].a_type == A_SYM && strcmp(a[1].a_w.w_sym->s_name, "a") == 0);
    CHECK(a[2].a_type == A_FLOAT && a[2].a_w.w_float == 2.0);
    CHECK(a[3].a_type == A_LONG && a[3].a_w.w_long == 1);

    // 64-bit ints survive (t_atom_long is 64-bit on both platforms).
    CHECK(convert("[2**40]", a, 8) == 1);
    CHECK(a[0].a_type == A_LONG && a[0].a_w.w_long == ((t_atom_long)1 << 40));

    // Unsupported items are skipped; n caps the count.
    CHECK(convert("[None, 1, [2], 3]", a, 8) == 2);
    CHECK(a[0].a_w.w_long == 1 && a[1].a_w.w_long == 3);
    CHECK(convert("[1, 2, 3, 4]", a, 3) == 3);

    CHECK(py_eval("[]", NULL) && pktpy_seq_len(py_retval()) == 0);
    CHECK(py_eval("(1, 2)", NULL) && pktpy_seq_len(py_retval()) == 2);
    CHECK(py_eval("{1: 2}", NULL) && pktpy_seq_len(py_retval()) == -1);

    test_atoms_to_code();
    test_starts_with_assignment();
    test_call_numbers();

    // the function is looked up in the given module only
    t_atom one = long_atom(1);
    py_StackRef p0 = py_peek(0);
    py_GlobalRef mod = py_newmodule("m");
    CHECK(py_exec("def only_m(n): return n + 1", "<m>", EXEC_MODE, mod));
    CHECK(pktpy_call_numbers("only_m", 1, &one, mod) && py_toint(py_retval()) == 2);
    CHECK(!pktpy_call_numbers("only_m", 1, &one, NULL));
    py_clearexc(p0);

    py_finalize();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("convert_test: ok\n");
    return 0;
}
