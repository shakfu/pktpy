// repl_test.c: the py_repl_abi.h methods of repl.c against pocketpy, without Max.

#include "repl.h"

#include "pocketpy.h"

#include <stdint.h>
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

static py_GlobalRef module = NULL;
py_GlobalRef pktpy_module(t_object* x) { return module; }

// Output of one call, per kind.
typedef struct {
    char text[5][4096];
    int names;
} capture;

static void capture_emit(void* ctx, long kind, const char* text, long len)
{
    capture* c = (capture*)ctx;
    if (kind == PY_REPL_NAME) {
        c->names++;
    }
    strncat(c->text[kind], text, (size_t)len);
    if (kind == PY_REPL_NAME) {
        strcat(c->text[kind], " ");
    }
}

static long run(const char* code, capture* c)
{
    memset(c, 0, sizeof(*c));
    py_repl_sink sink = {(long)sizeof(py_repl_sink), c, capture_emit};
    return (long)(intptr_t)pktpy_repl_run(NULL, code, &sink);
}

static long complete(const char* code)
{
    return (long)(intptr_t)pktpy_repl_complete(NULL, code);
}

static long names(const char* text, capture* c)
{
    memset(c, 0, sizeof(*c));
    py_repl_sink sink = {(long)sizeof(py_repl_sink), c, capture_emit};
    return (long)(intptr_t)pktpy_repl_names(NULL, text, &sink);
}

static int printed = 0;
static void host_print(const char* text) { printed++; }

int main(void)
{
    py_initialize();
    py_callbacks()->print = host_print;
    capture c;
    module = py_newmodule("a");

    CHECK((long)(intptr_t)pktpy_repl_abi(NULL) == PY_REPL_ABI);
    CHECK((long)(intptr_t)pktpy_repl_interrupt(NULL) == -1);

    // run: results, output, tracebacks, callbacks restored
    CHECK(run("x = 5\nx", &c) == PY_REPL_OK);
    CHECK(strcmp(c.text[PY_REPL_RESULT], "5\n") == 0);
    CHECK(run("None", &c) == PY_REPL_OK);
    CHECK(c.text[PY_REPL_RESULT][0] == 0);
    CHECK(run("print('hi')", &c) == PY_REPL_OK);
    CHECK(strcmp(c.text[PY_REPL_OUT], "hi\n") == 0);
    CHECK(run("x + 1\n_", &c) == PY_REPL_OK);
    CHECK(strcmp(c.text[PY_REPL_RESULT], "6\n6\n") == 0);
    CHECK(run("1/0", &c) == PY_REPL_EXCEPTION);
    CHECK(strstr(c.text[PY_REPL_TRACEBACK], "ZeroDivisionError") != NULL);
    CHECK(run("def f(:", &c) == PY_REPL_EXCEPTION);
    CHECK(strstr(c.text[PY_REPL_TRACEBACK], "SyntaxError") != NULL);
    CHECK(run("x", &c) == PY_REPL_OK); // the VM is usable after an exception
    CHECK(py_callbacks()->print == host_print);
    CHECK(py_callbacks()->displayhook == NULL);
    printed = 0;
    py_exec("print('host')", "<t>", EXEC_MODE, NULL);
    CHECK(printed > 0);

    py_repl_sink undersized = {(long)sizeof(py_repl_sink) - 1, &c, capture_emit};
    CHECK((long)(intptr_t)pktpy_repl_run(NULL, "1", &undersized) == PY_REPL_REFUSED);
    CHECK((long)(intptr_t)pktpy_repl_run(NULL, NULL, NULL) == PY_REPL_REFUSED);

    // complete
    CHECK(complete("") == PY_REPL_COMPLETE);
    CHECK(complete("   \n") == PY_REPL_COMPLETE);
    CHECK(complete("x = 1") == PY_REPL_COMPLETE);
    CHECK(complete("def f():") == PY_REPL_INCOMPLETE);
    CHECK(complete("def f():\n    return 1") == PY_REPL_INCOMPLETE);
    CHECK(complete("def f():\n    return 1\n") == PY_REPL_COMPLETE);
    CHECK(complete("if x:\n    pass\nelse:") == PY_REPL_INCOMPLETE);
    CHECK(complete("(1,") == PY_REPL_INCOMPLETE);
    CHECK(complete("[1,\n2") == PY_REPL_INCOMPLETE);
    CHECK(complete("x = '''a") == PY_REPL_INCOMPLETE);
    CHECK(complete("@dec") == PY_REPL_INCOMPLETE);
    CHECK(complete("x = \\") == PY_REPL_INCOMPLETE);
    CHECK(complete("x = 1)") == PY_REPL_INVALID);
    CHECK(complete("x = $") == PY_REPL_INVALID);
    CHECK(complete("\"abc") == PY_REPL_INVALID);
    CHECK(complete("if 1:\npass") == PY_REPL_INVALID);
    CHECK(complete("(1,\n") == PY_REPL_INVALID); // a blank last line submits
    CHECK(complete(NULL) == PY_REPL_INVALID);

    // names
    CHECK(run("import math\nclass K:\n    val = 3\nk = K()\nmy_var = 1", &c) == PY_REPL_OK);
    CHECK(names("my", &c) == 1);
    CHECK(strcmp(c.text[PY_REPL_NAME], "my_var ") == 0);
    CHECK(names("math.fl", &c) == 1);
    CHECK(strcmp(c.text[PY_REPL_NAME], "math.floor ") == 0);
    CHECK(names("k.v", &c) == 1);
    CHECK(names("pr", &c) >= 1);
    CHECK(strstr(c.text[PY_REPL_NAME], "print ") != NULL);
    CHECK(names("math._", &c) >= 1); // a leading _ shows private names
    CHECK(names("math.", &c) >= 1);
    CHECK(strstr(c.text[PY_REPL_NAME], "math._") == NULL);
    CHECK(names("nope.x", &c) == 0);
    CHECK(names("1.x", &c) == 0);
    CHECK(names("", &c) == 0);
    CHECK(names("ma", &c) >= 2); // the support module loads once
    CHECK(strstr(c.text[PY_REPL_NAME], "math ") != NULL);

    // another object: neither its names nor its last value are shared
    CHECK(run("7", &c) == PY_REPL_OK);
    module = py_newmodule("b");
    CHECK(names("my", &c) == 0);
    CHECK(run("my_var", &c) == PY_REPL_EXCEPTION);
    CHECK(strstr(c.text[PY_REPL_TRACEBACK], "NameError") != NULL);
    CHECK(run("_", &c) == PY_REPL_EXCEPTION);

    py_finalize();
    if (failures) {
        fprintf(stderr, "repl_test: %d failed\n", failures);
        return 1;
    }
    printf("repl_test: ok\n");
    return 0;
}
