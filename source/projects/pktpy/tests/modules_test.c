// modules_test.c: run the test functions of a test_<module>.py in pocketpy, with
// the embedded modules. argv[1]: its path. argv[2]: "c" for the modules in modules_c/.

#include "import_c.h"

#include <stdio.h>
#include <stdlib.h>

static const char* RUN =
    "ran = 0\n"
    "for name in [k for k, v in globals().items()]:\n"
    "    if name.startswith('test_'):\n"
    "        globals()[name]()\n"
    "        ran += 1\n"
    "assert ran >= 5, ran\n"
    "print('modules_test: ' + str(ran) + ' ok')\n";

int main(int argc, char** argv)
{
    FILE* f = argc > 1 ? fopen(argv[1], "rb") : NULL;
    if (f == NULL) {
        fprintf(stderr, "usage: modules_test test_<module>.py [c]\n");
        return 1;
    }
    static char code[65536];
    size_t n = fread(code, 1, sizeof(code) - 1, f);
    fclose(f);
    code[n] = 0;

    py_GlobalRef (*import)(const char*) = argc > 2 ? import_c : builtin_lazyimport;
    py_initialize();
    py_callbacks()->lazyimport = import;
    py_newmodule("api");    // empty: test_clocking.py replaces it
    bool ok = n < sizeof(code) - 1 && py_exec(code, argv[1], EXEC_MODE, NULL)
        && py_exec(RUN, "<run>", EXEC_MODE, NULL);
    if (!ok) {
        py_printexc();
    }

    // Each VM gets its own copy. This one has no api, as in an api.Worker.
    py_switchvm(3);
    py_callbacks()->lazyimport = import;
    ok = ok && py_exec("import music\nassert music.note('C3') == 60\n"
        "import clocking\nassert clocking.ms('8n', 120) == 250.0\n"
        "import _music, _clocking, _sequencer, sequencer\n"      // both variants together
        "music.SCALES['mine'] = [0, 5]\nassert 'mine' not in _music.SCALES or music is _music\n"
        "assert _music.note('C3') == 60 and _clocking.ms('8n', 120) == 250.0\n"
        "a, b = _sequencer.Pattern([60]), sequencer.Pattern([62])\n"
        "assert a.then(b).steps == [60, 62] and b.then(a).steps == [62, 60]", "<vm>", EXEC_MODE, NULL);
    if (!ok && py_checkexc()) {
        py_printexc();
    }
    py_switchvm(0);
    py_finalize();
    return ok ? 0 : 1;
}
