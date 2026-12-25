// cmod.c: import the C variants

#include "cmod.h"

py_GlobalRef cmod_lazyimport(const char* path)
{
    static const struct {
        const char* name;
        void (*init)(py_GlobalRef);
    } MODULES[] = {
        {"clocking", cmod_init_clocking},
        {"music", cmod_init_music},
        {"sequencer", cmod_init_sequencer},
    };
    for (int i = 0; i < 3; i++) {
        if (strcmp(path, MODULES[i].name) == 0) {
            py_GlobalRef mod = py_newmodule(path);
            MODULES[i].init(mod);
            return mod;
        }
    }
    return NULL;
}
