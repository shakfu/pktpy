// convert_test.c: convert.c against pocketpy, without Max.

#include "convert.h"

#include <stdio.h>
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

    py_finalize();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("convert_test: ok\n");
    return 0;
}
