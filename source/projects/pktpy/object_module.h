// object_module.h: the module that holds a Max object's globals, without calling
// Max (testable headless). Objects with the same @namespace share one.
//
// pocketpy never frees a module, so the module of a freed object is reused.
// Clearing it runs the garbage collector, which must not run inside a
// destructor: retire the module at once, and collect later. Main thread only.
#ifndef PKTPY_OBJECT_MODULE_H
#define PKTPY_OBJECT_MODULE_H

#include "pocketpy.h"

// A module of the current VM, with __name__ "__main__". If `name` is NULL or "",
// or no object of this VM uses `name`, it is empty. Overwrites py_retval().
// Returns __main__ itself if out of memory.
py_GlobalRef object_module_take(const char* name);

// An object that took `mod` is gone; the last one retires it. Calls no Python. Ignores __main__ and NULL.
void object_module_retire(py_GlobalRef mod);

// Whether VM `vm` has retired modules.
bool object_module_retired(int vm);

// Clear the current VM's retired modules and make them reusable.
void object_module_collect(void);

// Whether a class's __module__ is __main__ or an object's module, so the class
// was not imported.
bool object_module_is_path(const char* path);

#endif
