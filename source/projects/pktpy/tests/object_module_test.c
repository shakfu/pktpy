// object_module_test.c: object_module.c against pocketpy, without Max.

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

static bool run(const char* code, py_GlobalRef mod)
{
    if (py_exec(code, "<test>", EXEC_MODE, mod)) {
        return true;
    }
    py_clearexc(NULL);
    return false;
}

static int freed = 0;
static void on_free(void* ud) { freed++; }

int main(void)
{
    py_initialize();

    // separate globals, for functions too; imported modules are shared
    py_GlobalRef a = object_module_take(NULL);
    py_GlobalRef b = object_module_take(NULL);
    CHECK(a != b);
    CHECK(run("x = 1\ndef f(): return x", a));
    CHECK(run("x = 2\ndef f(): return x", b));
    CHECK(run("assert x == 1 and f() == 1", a));
    CHECK(run("assert x == 2 and f() == 2", b));
    CHECK(!run("x", NULL));
    CHECK(run("def g():\n    global y\n    y = 3\ng()\nexec('z = 4')", a));
    CHECK(run("assert y == 3 and z == 4", a));
    CHECK(run("assert 'y' not in globals() and 'z' not in globals()", b));
    CHECK(run("import math\nmath.shared = 5", a));
    CHECK(run("import math\nassert math.shared == 5", b));

    CHECK(run("assert __name__ == '__main__'", a));
    CHECK(run("class C: pass", a) && py_eval("C.__module__", a));
    CHECK(object_module_is_path(py_tostr(py_retval())));
    CHECK(object_module_is_path("__main__") && !object_module_is_path("math"));

    // retire leaves the names until collect, which drops the objects they hold
    py_Type type = py_newtype("Held", tp_object, NULL, on_free);
    py_newobject(py_emplacedict(a, py_name("held")), type, 0, 1);
    object_module_retire(a);
    CHECK(object_module_retired(0) && !object_module_retired(15));
    CHECK(run("assert f() == 1", a) && freed == 0);
    CHECK(object_module_take(NULL) != a);
    object_module_collect();
    CHECK(freed == 1 && !object_module_retired(0));
    CHECK(run("assert f() == 2", b));

    // reused, empty
    CHECK(object_module_take(NULL) == a);
    CHECK(run("assert __name__ == '__main__' and 'x' not in globals()", a));

    // each VM has its own
    object_module_retire(a);
    object_module_collect();
    py_switchvm(15);
    py_GlobalRef c = object_module_take(NULL);
    CHECK(c != a && run("x = 6", c));
    object_module_retire(c);
    CHECK(object_module_retired(15) && !object_module_retired(0));
    py_switchvm(0);
    CHECK(object_module_take(NULL) == a);

    // named: shared until the last user is gone, then empty again
    py_GlobalRef n1 = object_module_take("n");
    CHECK(object_module_take("n") == n1 && object_module_take("m") != n1);
    CHECK(object_module_take("") != n1 && run("x = 7", n1));
    object_module_retire(n1);
    CHECK(!object_module_retired(0) && object_module_take("n") == n1);
    object_module_retire(n1);
    object_module_retire(n1);
    CHECK(object_module_retired(0));
    CHECK(object_module_take("n") != n1);  // retired, not yet cleared
    object_module_collect();
    CHECK(!run("x", n1));
    py_switchvm(15);
    py_GlobalRef n15 = object_module_take("n");
    CHECK(run("x = 8", n15));
    py_switchvm(0);
    CHECK(!run("x", object_module_take("n")));

    // ignored
    object_module_retire(NULL);
    object_module_retire(py_getmodule("__main__"));
    CHECK(!object_module_retired(0));

    py_finalize();
    if (failures) {
        fprintf(stderr, "%d failure(s)\n", failures);
        return 1;
    }
    printf("object_module_test: ok\n");
    return 0;
}
