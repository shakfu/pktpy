// builtin_modules.h: import the Python files in modules/, which are embedded in the
// external, and their C variants in modules_c/, named with an underscore.
#ifndef PKTPY_BUILTIN_MODULES_H
#define PKTPY_BUILTIN_MODULES_H

#include "pocketpy.h"

// For py_callbacks()->lazyimport of each VM. NULL for any other module.
py_GlobalRef builtin_lazyimport(const char* path);

#endif
