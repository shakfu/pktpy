// cmod.c: import _clocking, _music and _sequencer

#include "cmod.h"

py_GlobalRef cmod_lazyimport(const char* path)
{
    static const struct {
        const char* name;
        void (*init)(py_GlobalRef);
    } MODULES[] = {
        {"_clocking", cmod_init_clocking},
        {"_music", cmod_init_music},
        {"_sequencer", cmod_init_sequencer},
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
