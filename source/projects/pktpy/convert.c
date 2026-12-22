// convert.c
// Items are read by index: iterating with py_iter overwrote the sequence when
// it was py_retval() (the result of eval), so no items came out.

#include "convert.h"

int pktpy_seq_len(py_Ref seq)
{
    if (py_islist(seq)) {
        return py_list_len(seq);
    }
    if (py_istuple(seq)) {
        return py_tuple_len(seq);
    }
    return -1;
}

int pktpy_seq_to_atoms(py_Ref seq, t_atom* atoms, int n, t_symbol* (*sym)(const char*))
{
    bool is_list = py_islist(seq);
    int len = pktpy_seq_len(seq);
    int count = 0;
    for (int i = 0; i < len && count < n; i++) {
        py_Ref item = is_list ? py_list_getitem(seq, i) : py_tuple_getitem(seq, i);
        t_atom* a = atoms + count;
        if (py_isint(item)) {
            a->a_type = A_LONG;
            a->a_w.w_long = (t_atom_long)py_toint(item);
        } else if (py_isbool(item)) {
            a->a_type = A_LONG;
            a->a_w.w_long = py_tobool(item);
        } else if (py_isfloat(item)) {
            a->a_type = A_FLOAT;
            a->a_w.w_float = (t_atom_float)py_tofloat(item);
        } else if (py_isstr(item)) {
            a->a_type = A_SYM;
            a->a_w.w_sym = sym(py_tostr(item));
        } else {
            continue;
        }
        count++;
    }
    return count;
}
