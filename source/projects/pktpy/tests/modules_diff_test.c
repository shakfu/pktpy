// modules_diff_test.c: evaluate the expressions of modules_diff.py with modules/ and with
// modules_c/, and compare the results and the types of the exceptions. argv[1]: its path

#include "import_c.h"

#include <stdio.h>
#include <stdlib.h>

static char* run(int vm, py_GlobalRef (*import)(const char*), const char* code, const char* filename)
{
    py_switchvm(vm);
    py_callbacks()->lazyimport = import;
    py_newmodule("api");
    if (!py_exec(code, filename, EXEC_MODE, NULL) || !py_eval("'\\n'.join(results)", NULL)) {
        py_printexc();
        exit(1);
    }
    return strdup(py_tostr(py_retval()));
}

int main(int argc, char** argv)
{
    static char code[65536];
    FILE* f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if (f == NULL) return 1;
    code[fread(code, 1, sizeof(code) - 1, f)] = 0;
    fclose(f);

    py_initialize();
    char *a = run(1, builtin_lazyimport, code, argv[1]), *b = run(2, import_c, code, argv[1]);
    int n = 0, different = 0, more = 0;
    while (*a && *b) {
        size_t la = strcspn(a, "\n"), lb = strcspn(b, "\n");
        if (!strncmp(a, "iter", 4) && la > 9 && !memcmp(a + la - 9, "TypeError", 9)
            && memcmp(b + lb - 5, "Error", 5)) {
            more++;     // only C takes this iterable
        } else if (la != lb || memcmp(a, b, la)) {
            if (different++ < 20) printf("python: %.*s\n     c: %.*s\n", (int)la, a, (int)lb, b);
        }
        a += la + (a[la] != 0);
        b += lb + (b[lb] != 0);
        n++;
    }
    printf("modules_diff_test: %d results, %d different, %d only in C\n", n, different, more);
    return different || *a || *b || n < 5000;
}
