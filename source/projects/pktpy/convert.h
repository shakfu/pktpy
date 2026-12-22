// convert.h: pocketpy list/tuple to Max atoms, without calling Max (testable headless).
#ifndef PKTPY_CONVERT_H
#define PKTPY_CONVERT_H

#include "ext.h"
#include "pocketpy.h"

// Item count of a list or tuple; -1 for any other type.
int pktpy_seq_len(py_Ref seq);

// Write seq's int, bool, float and str items to atoms (at most n); return the
// count written. Other item types are skipped. `sym` is gensym in Max.
int pktpy_seq_to_atoms(py_Ref seq, t_atom* atoms, int n, t_symbol* (*sym)(const char*));

#endif
