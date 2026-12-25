// import_c.h: a lazyimport that gives _music for `import music`, and so on, so that the
// same Python code can run with both variants.
#ifndef IMPORT_C_H
#define IMPORT_C_H

#include "builtin_modules.h"

#include <stdio.h>
#include <string.h>

static py_GlobalRef import_c(const char* path)
{
    if (strcmp(path, "clocking") && strcmp(path, "music") && strcmp(path, "sequencer")) return builtin_lazyimport(path);
    char name[16];
    snprintf(name, sizeof(name), "_%s", path);
    py_GlobalRef mod = py_getmodule(name);
    return mod ? mod : builtin_lazyimport(name);
}

#endif
