// repl.h: the py_repl_abi.h interface of pktpy, for pktpy_repl.
// All methods run on the main thread, in pocketpy's shared __main__.
#ifndef PKTPY_REPL_H
#define PKTPY_REPL_H

#include "ext.h"
#include "py_repl_abi.h"

void* pktpy_repl_abi(t_object* x);
void* pktpy_repl_run(t_object* x, const char* code, py_repl_sink* sink);
void* pktpy_repl_complete(t_object* x, const char* code);
void* pktpy_repl_names(t_object* x, const char* text, py_repl_sink* sink);
void* pktpy_repl_interrupt(t_object* x);

#endif
