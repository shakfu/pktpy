// builtin_modules.c: see builtin_modules.h.

#include "builtin_modules.h"
#include "modules_c/cmod.h"

#include <string.h>

// <name>_source[], made from modules/<name>.py by CMake
#include "clocking_source.h"
#include "music_source.h"
#include "sequencer_source.h"

static const struct {
    const char* name;
    const char* filename;
    const unsigned char* source;
} MODULES[] = {
    {"clocking", "clocking.py", clocking_source},
    {"music", "music.py", music_source},
    {"sequencer", "sequencer.py", sequencer_source},
};

py_GlobalRef builtin_lazyimport(const char* path)
{
    for (size_t i = 0; i < sizeof(MODULES) / sizeof(MODULES[0]); i++) {
        if (strcmp(path, MODULES[i].name) != 0) {
            continue;
        }
        py_StackRef p0 = py_peek(0);
        py_GlobalRef mod = py_newmodule(path);
        if (!py_exec((const char*)MODULES[i].source, MODULES[i].filename, EXEC_MODE, mod)) {
            py_printexc();
            py_clearexc(p0);
        }
        return mod;
    }
    return cmod_lazyimport(path);
}
