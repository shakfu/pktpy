// convert.c
// Items are read by index: iterating with py_iter overwrote the sequence when
// it was py_retval() (the result of eval), so no items came out.

#include "convert.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int pktpy_seq_len(py_Ref seq)
{
    if (py_islist(seq)) {
        return py_list_len(seq);
    }
    if (py_istuple(seq)) {
        return py_tuple_len(seq);
    }
    return -1;
}

int pktpy_seq_to_atoms(py_Ref seq, t_atom* atoms, int n, t_symbol* (*sym)(const char*))
{
    bool is_list = py_islist(seq);
    int len = pktpy_seq_len(seq);
    int count = 0;
    for (int i = 0; i < len && count < n; i++) {
        py_Ref item = is_list ? py_list_getitem(seq, i) : py_tuple_getitem(seq, i);
        t_atom* a = atoms + count;
        if (py_isint(item)) {
            a->a_type = A_LONG;
            a->a_w.w_long = (t_atom_long)py_toint(item);
        } else if (py_isbool(item)) {
            a->a_type = A_LONG;
            a->a_w.w_long = py_tobool(item);
        } else if (py_isfloat(item)) {
            a->a_type = A_FLOAT;
            a->a_w.w_float = (t_atom_float)py_tofloat(item);
        } else if (py_isstr(item)) {
            a->a_type = A_SYM;
            a->a_w.w_sym = sym(py_tostr(item));
        } else {
            continue;
        }
        count++;
    }
    return count;
}

// Write f so that Python reads the same float back; return the length.
static int float_to_code(double f, char* out)
{
    int n = snprintf(out, 32, "%.15g", f);
    if (strtod(out, NULL) != f) {
        n = snprintf(out, 32, "%.17g", f);
    }
    if (out[strspn(out, "-0123456789")] == '\0') {
        n += snprintf(out + n, 32 - n, ".0"); // a float, not an int
    }
    return n;
}

static char* string_to_code(const char* s, char* out)
{
    *out++ = '"';
    for (; *s; s++) {
        if (strchr("\"\\\n\r\t", *s)) {
            *out++ = '\\';
            *out++ = *s == '\n' ? 'n' : *s == '\r' ? 'r' : *s == '\t' ? 't' : *s;
        } else {
            *out++ = *s;
        }
    }
    *out++ = '"';
    return out;
}

bool pktpy_starts_with_assignment(long argc, const t_atom* argv)
{
    static const char* const ops[] = {"=", "+=", "-=", "*=", "/=", "//=", "%=",
                                      "**=", "&=", "|=", "^=", "<<=", ">>="};
    if (argc < 1 || argv[0].a_type != A_SYM) {
        return false;
    }
    for (size_t i = 0; i < sizeof(ops) / sizeof(ops[0]); i++) {
        if (strcmp(argv[0].a_w.w_sym->s_name, ops[i]) == 0) {
            return true;
        }
    }
    return false;
}

char* pktpy_atoms_to_code(long argc, const t_atom* argv)
{
    size_t size = 1;
    for (long i = 0; i < argc; i++) {
        // an escaped symbol needs at most 2 bytes per character, 2 quotes and a space
        size += argv[i].a_type == A_SYM ? 2 * strlen(argv[i].a_w.w_sym->s_name) + 3 : 33;
    }
    char* code = argc > 0 ? py_malloc(size) : NULL;
    if (code == NULL) {
        return NULL;
    }
    char* p = code;
    for (long i = 0; i < argc; i++) {
        if (i > 0) {
            *p++ = ' ';
        }
        if (argv[i].a_type == A_LONG) {
            p += snprintf(p, 32, "%lld", (long long)argv[i].a_w.w_long);
        } else if (argv[i].a_type == A_FLOAT) {
            p += float_to_code(argv[i].a_w.w_float, p);
        } else if (argv[i].a_type == A_SYM) {
            const char* s = argv[i].a_w.w_sym->s_name;
            if (argc > 1 && (*s == '\0' || strpbrk(s, " \t\r\n"))) {
                p = string_to_code(s, p);
            } else {
                size_t n = strlen(s);
                memcpy(p, s, n);
                p += n;
            }
        } else {
            py_free(code);
            return NULL;
        }
    }
    *p = '\0';
    return code;
}

bool pktpy_all_numbers(long argc, const t_atom* argv)
{
    for (long i = 0; i < argc; i++) {
        if (argv[i].a_type != A_LONG && argv[i].a_type != A_FLOAT) {
            return false;
        }
    }
    return argc > 0;
}

bool pktpy_call_numbers(const char* func, long argc, const t_atom* argv, py_Ref module)
{
    // py_push does not check for the end of the value stack
    if (argc > PKTPY_MAX_CALL_ARGS) {
        return ValueError("%s: %d numbers, the limit is %d", func, (int)argc, PKTPY_MAX_CALL_ARGS);
    }
    if (!py_eval(func, module)) {
        return false;
    }
    py_push(py_retval());
    py_pushnil();
    for (long i = 0; i < argc; i++) {
        py_StackRef arg = py_pushtmp();
        if (argv[i].a_type == A_LONG) {
            py_newint(arg, argv[i].a_w.w_long);
        } else {
            py_newfloat(arg, argv[i].a_w.w_float);
        }
    }
    return py_vectorcall((uint16_t)argc, 0);
}
