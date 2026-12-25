// convert.h: pocketpy list/tuple to Max atoms, and atoms to code, without calling
// Max (testable headless).
#ifndef PKTPY_CONVERT_H
#define PKTPY_CONVERT_H

#include "ext.h"
#include "pocketpy.h"

// Item count of a list or tuple; -1 for any other type.
int pktpy_seq_len(py_Ref seq);

// Write seq's int, bool, float and str items to atoms (at most n); return the
// count written. Other item types are skipped. `sym` is gensym in Max.
int pktpy_seq_to_atoms(py_Ref seq, t_atom* atoms, int n, t_symbol* (*sym)(const char*));

// Python source for atoms, joined by spaces; free with py_free. Floats keep their
// full precision, which atom_gettext rounds. In a message of several atoms, an
// empty symbol or one with whitespace is a string literal: Max removed its quotes.
// NULL if argc is 0 or an atom is not an int, float or symbol.
char* pktpy_atoms_to_code(long argc, const t_atom* argv);

// Whether the first atom is an assignment operator, such as = or +=.
bool pktpy_starts_with_assignment(long argc, const t_atom* argv);

// Whether there are atoms and all are ints or floats.
bool pktpy_all_numbers(long argc, const t_atom* argv);

// Call the function that the expression `func` names in `module` (NULL:
// __main__), with one argument per atom: ints and floats, at most PKTPY_MAX_CALL_ARGS. Returns false
// with an exception set; the result is in py_retval().
#define PKTPY_MAX_CALL_ARGS 1024
bool pktpy_call_numbers(const char* func, long argc, const t_atom* argv, py_Ref module);

#endif
