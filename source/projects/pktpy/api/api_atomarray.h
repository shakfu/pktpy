// api_atomarray.h
// AtomArray wrapper for pktpy API

#ifndef API_ATOMARRAY_H
#define API_ATOMARRAY_H

#include "api_common.h"
#include "api_atom.h"

// ----------------------------------------------------------------------------
// AtomArray wrapper. If a Dictionary owns the atomarray, slot 0 holds it and
// `key` is the entry; methods get the atomarray from atomarray_live().

typedef struct {
    t_atomarray* atomarray;
    bool owns_atomarray;  // Whether we should free it
    t_symbol* key;        // Entry in the Dictionary
} AtomArrayObject;

// api_dictionary.h
static bool dictionary_holds(py_Ref parent, t_symbol* key, t_object* child);
static bool atoms_to_py(t_atomarray* aa, py_OutRef out, int depth);
static bool atom_to_tree(t_atom* atom, py_OutRef out, int depth);

// The atomarray. Raises and returns NULL if its Dictionary no longer holds it.
static t_atomarray* atomarray_live(py_Ref ref) {
    AtomArrayObject* obj = py_touserdata(ref);
    if (!obj->owns_atomarray
        && !dictionary_holds(py_getslot(ref, 0), obj->key, (t_object*)obj->atomarray)) {
        RuntimeError("AtomArray was removed from its Dictionary");
        return NULL;
    }
    return obj->atomarray;
}

static bool AtomArray__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    AtomArrayObject* obj = py_newobject(py_retval(), cls, 1, sizeof(AtomArrayObject));
    obj->atomarray = atomarray_new(0, NULL);  // Empty array
    obj->owns_atomarray = true;
    return true;
}

static bool AtomArray__init__(int argc, py_Ref argv) {
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    if (argc == 1) {
        // AtomArray() - empty array (already created in __new__)
    } else if (argc == 2 && py_isinstance(py_arg(1), tp_list)) {
        // AtomArray([...]) - from Python list
        py_Ref list = py_arg(1);
        int list_len = py_list_len(list);

        // Allocate temporary atom array
        t_atom* atoms = api_new_atoms(list_len);
        if (!atoms) {
            return RuntimeError("Failed to allocate memory for atoms");
        }

        // Convert Python list to atoms
        for (int i = 0; i < list_len; i++) {
            py_Ref item = py_list_getitem(list, i);
            if (!py_to_atom(item, &atoms[i])) {
                sysmem_freeptr(atoms);
                return TypeError("List item %d cannot be converted to atom", i);
            }
        }

        // Set atoms in atomarray
        atomarray_setatoms(aa, list_len, atoms);
        sysmem_freeptr(atoms);

    } else {
        return TypeError("AtomArray() takes 0 or 1 argument (list)");
    }

    py_newnone(py_retval());
    return true;
}

// Destructor
static void AtomArray__del__(void* self) {
    AtomArrayObject* obj = (AtomArrayObject*)self;
    if (obj->owns_atomarray && obj->atomarray) {
        object_free(obj->atomarray);
        obj->atomarray = NULL;
    }
}

static bool AtomArray__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    long ac = atomarray_getsize(aa);
    char buf[256];
    snprintf(buf, sizeof(buf), "AtomArray(size=%ld)", ac);
    py_newstr(py_retval(), buf);
    return true;
}

static bool AtomArray__len__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }
    t_atom_long size = atomarray_getsize(aa);
    py_newint(py_retval(), size);
    return true;
}

static bool AtomArray__getitem__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_int);

    py_i64 index = py_toint(py_arg(1));
    long size = atomarray_getsize(aa);

    // Handle negative indices
    if (index < 0) {
        index += size;
    }

    if (index < 0 || index >= size) {
        return IndexError("AtomArray index out of range");
    }

    // Get atom at index
    t_atom a;
    t_max_err err = atomarray_getindex(aa, index, &a);
    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to get atom at index %i", index);
    }

    // Create Atom object wrapper
    if (g_atom_type < 0) {
        return RuntimeError("Atom type not initialized");
    }

    AtomObject* atom_obj = py_newobject(py_retval(), g_atom_type, 0, sizeof(AtomObject));
    atom_obj->atom = a;

    return true;
}

static bool AtomArray__setitem__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_int);

    py_i64 index = py_toint(py_arg(1));
    long size = atomarray_getsize(aa);

    // Handle negative indices
    if (index < 0) {
        index += size;
    }

    if (index < 0 || index >= size) {
        return IndexError("AtomArray index out of range");
    }

    // Convert value to atom
    t_atom a;
    if (!py_to_atom(py_arg(2), &a)) {
        return TypeError("Value cannot be converted to atom");
    }

    // getatoms returns the internal array, so this writes in place.
    long ac = 0;
    t_atom* av = NULL;
    t_max_err err = atomarray_getatoms(aa, &ac, &av);
    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to get atoms");
    }
    av[index] = a;

    py_newnone(py_retval());
    return true;
}

// Method: getsize()
static bool AtomArray_getsize(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }
    t_atom_long size = atomarray_getsize(aa);
    py_newint(py_retval(), size);
    return true;
}

// Method: append(atom or value)
static bool AtomArray_append(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    t_atom a;
    py_Ref value = py_arg(1);

    if (!py_to_atom(value, &a)) {
        return TypeError("Value cannot be converted to atom");
    }

    atomarray_appendatom(aa, &a);
    py_newnone(py_retval());
    return true;
}

// Method: clear()
static bool AtomArray_clear(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }
    atomarray_clear(aa);
    py_newnone(py_retval());
    return true;
}

// Method: to_list() - Convert to Python list
static bool AtomArray_to_list(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    py_StackRef out = py_pushtmp();
    py_newnone(out);
    bool ok = atoms_to_py(aa, out, 0);
    if (ok) {
        py_assign(py_retval(), out);
    }
    py_pop();
    return ok;
}

// Method: duplicate() - Create a copy
static bool AtomArray_duplicate(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    t_atomarray* dup = (t_atomarray*)atomarray_clone(aa);
    if (!dup) {
        return RuntimeError("Failed to duplicate atomarray");
    }

    // Create new AtomArrayObject wrapper
    if (g_atomarray_type < 0) {
        return RuntimeError("AtomArray type not initialized");
    }

    AtomArrayObject* new_obj = py_newobject(py_retval(), g_atomarray_type, 1, sizeof(AtomArrayObject));
    new_obj->atomarray = dup;
    new_obj->owns_atomarray = true;

    return true;
}


// AtomArray.to_ints() - Convert to Python list of integers
static bool AtomArray_to_ints(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    long ac;
    t_atom* av;
    atomarray_getatoms(aa, &ac, &av);

    // Create Python list
    py_newlistn(py_retval(), ac);

    // Extract longs
    t_atom_long* vals = (t_atom_long*)sysmem_newptr((ac ? ac : 1) * sizeof(t_atom_long));
    atom_getlong_array(ac, av, ac, vals);

    for (long i = 0; i < ac; i++) {
        py_Ref item = py_list_getitem(py_retval(), i);
        py_newint(item, (py_i64)vals[i]);
    }

    sysmem_freeptr(vals);
    return true;
}

// AtomArray.to_floats() - Convert to Python list of floats
static bool AtomArray_to_floats(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    long ac;
    t_atom* av;
    atomarray_getatoms(aa, &ac, &av);

    // Create Python list
    py_newlistn(py_retval(), ac);

    // Extract doubles
    double* vals = (double*)sysmem_newptr((ac ? ac : 1) * sizeof(double));
    atom_getdouble_array(ac, av, ac, vals);

    for (long i = 0; i < ac; i++) {
        py_Ref item = py_list_getitem(py_retval(), i);
        py_newfloat(item, vals[i]);
    }

    sysmem_freeptr(vals);
    return true;
}

// AtomArray.to_symbols() - Convert to Python list of symbol strings
static bool AtomArray_to_symbols(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    long ac;
    t_atom* av;
    atomarray_getatoms(aa, &ac, &av);

    // Create Python list
    py_newlistn(py_retval(), ac);

    // Extract symbols
    t_symbol** vals = (t_symbol**)sysmem_newptr((ac ? ac : 1) * sizeof(t_symbol*));
    atom_getsym_array(ac, av, ac, vals);

    for (long i = 0; i < ac; i++) {
        py_Ref item = py_list_getitem(py_retval(), i);
        if (vals[i] != NULL) {
            py_newstr(item, vals[i]->s_name);
        } else {
            py_newstr(item, "");
        }
    }

    sysmem_freeptr(vals);
    return true;
}

// AtomArray.to_text() - Convert to text string
static bool AtomArray_to_text(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_atomarray* aa = atomarray_live(py_arg(0));
    if (!aa) {
        return false;
    }

    long ac;
    t_atom* av;
    atomarray_getatoms(aa, &ac, &av);

    // Convert to text
    long textsize = 0;
    char* text = NULL;
    t_max_err err = atom_gettext(ac, av, &textsize, &text, 0);

    if (err != MAX_ERR_NONE || text == NULL) {
        py_newstr(py_retval(), "");
        return true;
    }

    py_newstr(py_retval(), text);

    // Free text allocated by atom_gettext
    if (text) sysmem_freeptr(text);

    return true;
}



#endif // API_ATOMARRAY_H
