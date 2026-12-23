// api_dictionary.h
// Dictionary wrapper for pktpy API

#ifndef API_DICTIONARY_H
#define API_DICTIONARY_H

#include "api_common.h"

// ----------------------------------------------------------------------------
// Dictionary wrapper. If a parent Dictionary owns the dict, slot 0 holds the
// parent and `key` is the entry. The parent frees the dict when the entry is
// deleted or replaced, so methods get it from dictionary_live(), which checks.
//
// A named Dictionary shares its dict with [dict name]. It holds one reference to
// it, which keeps the dict and the name alive.

typedef struct {
    t_dictionary* dict;
    bool owns_dict;  // Whether we should free it
    t_symbol* key;   // Entry in the parent
    t_symbol* name;  // Name of a shared dict, else NULL
} DictionaryObject;

static bool Dictionary__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    DictionaryObject* obj = py_newobject(py_retval(), cls, 1, sizeof(DictionaryObject));
    obj->dict = dictionary_new();
    obj->owns_dict = true;
    obj->key = NULL;
    obj->name = NULL;
    return true;
}

// Dictionary(name=None)
static bool Dictionary__init__(int argc, py_Ref argv) {
    if (argc > 2) {
        return TypeError("Dictionary() takes 0 or 1 argument, got %d", argc - 1);
    }
    if (argc == 2) {
        DictionaryObject* self = py_touserdata(py_arg(0));
        t_symbol* name;
        if (py_isstr(py_arg(1))) {
            name = gensym(py_tostr(py_arg(1)));
        } else if (py_istype(py_arg(1), g_symbol_type)) {
            name = ((SymbolObject*)py_touserdata(py_arg(1)))->sym;
        } else {
            return TypeError("Dictionary(): name must be str or Symbol, got '%t'", py_typeof(py_arg(1)));
        }
        if (!name->s_name[0]) {
            return ValueError("Dictionary(): name is empty");
        }
        if (!self->owns_dict) {
            return RuntimeError("Dictionary is already initialized");
        }
        // Share the registered dict, or register the new one: either way this
        // object holds one reference.
        t_dictionary* shared = dictobj_findregistered_retain(name);
        if (shared) {
            object_free(self->dict);
            self->dict = shared;
        } else {
            dictobj_register(self->dict, &name);
        }
        self->owns_dict = false;
        self->name = name;
    }
    py_newnone(py_retval());
    return true;
}

static bool Dictionary_get_name(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    DictionaryObject* self = py_touserdata(py_arg(0));
    if (self->name) {
        py_newstr(py_retval(), self->name->s_name);
    } else {
        py_newnone(py_retval());
    }
    return true;
}

// The dict, or NULL if its parent no longer holds it.
static t_dictionary* dictionary_ptr(py_Ref ref) {
    DictionaryObject* obj = py_touserdata(ref);
    if (!obj->owns_dict && !obj->name
        && !dictionary_holds(py_getslot(ref, 0), obj->key, (t_object*)obj->dict)) {
        return NULL;
    }
    return obj->dict;
}

// True if `parent` is live and its entry `key` is still `child`. Compares
// pointers only: child may be freed.
static bool dictionary_holds(py_Ref parent, t_symbol* key, t_object* child) {
    t_dictionary* dict = dictionary_ptr(parent);
    t_object* value = NULL;
    if (!dict) {
        return false;
    }
    if (dictionary_entryisatomarray(dict, key)) {
        dictionary_getatomarray(dict, key, &value);
    } else if (dictionary_entryisdictionary(dict, key)) {
        dictionary_getdictionary(dict, key, &value);
    }
    return value == child;
}

// As dictionary_ptr, but raises when it returns NULL.
static t_dictionary* dictionary_live(py_Ref ref) {
    t_dictionary* dict = dictionary_ptr(ref);
    if (!dict) {
        RuntimeError("Dictionary was removed from its parent");
    }
    return dict;
}

// Destructor
static void Dictionary__del__(void* self) {
    DictionaryObject* obj = (DictionaryObject*)self;
    if (obj->name) {
        dictobj_release(obj->dict);
    } else if (obj->owns_dict && obj->dict) {
        object_free(obj->dict);
    }
    obj->dict = NULL;
}

static bool Dictionary__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }

    t_atom_long count = dictionary_getentrycount(dict);
    char buf[256];
    t_symbol* name = ((DictionaryObject*)py_touserdata(py_arg(0)))->name;
    if (name) {
        snprintf(buf, sizeof(buf), "Dictionary('%.200s', entries=%lld)", name->s_name, (long long)count);
    } else {
        snprintf(buf, sizeof(buf), "Dictionary(entries=%lld)", (long long)count);
    }
    py_newstr(py_retval(), buf);
    return true;
}

static bool Dictionary__len__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    t_atom_long count = dictionary_getentrycount(dict);
    py_newint(py_retval(), count);
    return true;
}

// ----------------------------------------------------------------------------
// Conversion to and from Python containers. DICT_MAX_DEPTH stops a Python list or
// dict that contains itself.

#define DICT_MAX_DEPTH 100

static bool dict_to_py(t_dictionary* dict, py_OutRef out, int depth);
static bool py_to_tree(py_Ref value, t_atom* atom, int depth);

static bool atoms_to_py(t_atomarray* aa, py_OutRef out, int depth) {
    long ac = 0;
    t_atom* av = NULL;
    if (atomarray_getatoms(aa, &ac, &av) != MAX_ERR_NONE) {
        return RuntimeError("Failed to get atoms from atomarray");
    }
    py_newlistn(out, (int)ac);
    for (long i = 0; i < ac; i++) {
        py_newnone(py_list_getitem(out, (int)i));
    }
    for (long i = 0; i < ac; i++) {
        if (!atom_to_tree(&av[i], py_list_getitem(out, (int)i), depth + 1)) {
            return false;
        }
    }
    return true;
}

// As atom_to_ref, and also null, strings, and nested lists and dictionaries.
static bool atom_to_tree(t_atom* atom, py_OutRef out, int depth) {
    if (depth > DICT_MAX_DEPTH) {
        return ValueError("Nested deeper than %d levels", DICT_MAX_DEPTH);
    }
    if (atom_to_ref(atom, out)) {
        return true;
    }
    if (atom_gettype(atom) == A_NOTHING) {  // JSON null
        py_newnone(out);
        return true;
    }
    if (atom_gettype(atom) == A_OBJ) {
        void* obj = atom_getobj(atom);
        if (object_classname_compare(obj, gensym("dictionary"))) {
            return dict_to_py((t_dictionary*)obj, out, depth);
        }
        if (object_classname_compare(obj, gensym("atomarray"))) {
            return atoms_to_py((t_atomarray*)obj, out, depth);
        }
        if (object_classname_compare(obj, gensym("string"))) {
            py_newstr(out, string_getptr((t_string*)obj));
            return true;
        }
    }
    return TypeError("A value has no Python form");
}

static bool entry_to_py(t_dictionary* dict, t_symbol* key, py_OutRef out, int depth) {
    // Object entries first, as in dictionary_value().
    t_object* value = NULL;
    const char* str = NULL;
    t_atom a;
    if (dictionary_entryisstring(dict, key) && dictionary_getstring(dict, key, &str) == MAX_ERR_NONE && str) {
        py_newstr(out, str);
        return true;
    }
    if (dictionary_entryisatomarray(dict, key) && dictionary_getatomarray(dict, key, &value) == MAX_ERR_NONE) {
        atom_setobj(&a, value);
    } else if (dictionary_entryisdictionary(dict, key)
               && dictionary_getdictionary(dict, key, &value) == MAX_ERR_NONE) {
        atom_setobj(&a, value);
    } else if (dictionary_getatom(dict, key, &a) != MAX_ERR_NONE) {
        return RuntimeError("Failed to get the value of '%s'", key->s_name);
    }
    return atom_to_tree(&a, out, depth);
}

static bool dict_to_py(t_dictionary* dict, py_OutRef out, int depth) {
    long count = 0;
    t_symbol** keys = NULL;
    if (dictionary_getkeys(dict, &count, &keys) != MAX_ERR_NONE) {
        return RuntimeError("Failed to get dictionary keys");
    }
    py_newdict(out);
    bool ok = true;
    py_StackRef value = py_pushtmp();
    for (long i = 0; ok && i < count; i++) {
        py_newnone(value);
        ok = entry_to_py(dict, keys[i], value, depth + 1) && py_dict_setitem_by_str(out, keys[i]->s_name, value);
    }
    py_pop();
    if (keys) {
        dictionary_freekeys(dict, count, keys);
    }
    return ok;
}

typedef struct {
    t_dictionary* dict;
    int depth;
} DictFill;

static bool dict_fill(py_Ref key, py_Ref value, void* ctx);

// A Max object holding a copy of `value`. Raises and returns NULL on failure.
static t_object* py_to_container(py_Ref value, int depth) {
    if (depth > DICT_MAX_DEPTH) {
        ValueError("Nested deeper than %d levels", DICT_MAX_DEPTH);
        return NULL;
    }
    if (py_istype(value, g_atomarray_type)) {
        t_atomarray* aa = atomarray_live(value);
        return aa ? (t_object*)atomarray_clone(aa) : NULL;
    }
    if (py_istype(value, g_dictionary_type)) {
        t_dictionary* dict = dictionary_live(value);
        return dict ? (t_object*)dictionary_clone(dict) : NULL;
    }
    if (py_isinstance(value, tp_dict)) {
        DictFill fill = {dictionary_new(), depth};
        if (!py_dict_apply(value, dict_fill, &fill)) {
            object_free(fill.dict);
            return NULL;
        }
        return (t_object*)fill.dict;
    }

    bool is_list = py_isinstance(value, tp_list);
    int count = is_list ? py_list_len(value) : py_tuple_len(value);
    py_Ref items = is_list ? py_list_data(value) : py_tuple_data(value);
    t_atom* atoms = api_new_atoms(count);
    if (!atoms) {
        RuntimeError("Failed to allocate memory");
        return NULL;
    }
    int done = 0;
    while (done < count && py_to_tree(&items[done], &atoms[done], depth + 1)) {
        done++;
    }
    t_atomarray* aa = atomarray_new(done, atoms);
    atomarray_flags(aa, ATOMARRAY_FLAG_FREECHILDREN);
    sysmem_freeptr(atoms);
    if (done < count) {
        object_free(aa);
        return NULL;
    }
    return (t_object*)aa;
}

// As py_to_atom, and also None and containers. An A_OBJ atom is the caller's.
static bool py_to_tree(py_Ref value, t_atom* atom, int depth) {
    if (py_to_atom(value, atom)) {
        return true;
    }
    if (py_isnone(value)) {
        atom->a_type = A_NOTHING;
        atom->a_w.w_obj = NULL;
        return true;
    }
    if (py_isinstance(value, tp_list) || py_isinstance(value, tp_tuple) || py_isinstance(value, tp_dict)
        || py_istype(value, g_atomarray_type) || py_istype(value, g_dictionary_type)) {
        t_object* obj = py_to_container(value, depth);
        if (!obj) {
            return false;
        }
        atom_setobj(atom, obj);
        return true;
    }
    return TypeError("Unsupported value type for dictionary: '%t'", py_typeof(value));
}

// Store a copy of `value` at key; stores nothing if it raises.
static bool dict_set(t_dictionary* dict, t_symbol* key, py_Ref value, int depth) {
    t_max_err err;
    t_atom a;
    if (py_isstr(value)) {
        err = dictionary_appendstring(dict, key, py_tostr(value));
    } else if (!py_to_tree(value, &a, depth)) {
        return false;
    } else if (atom_gettype(&a) != A_OBJ) {
        err = dictionary_appendatom(dict, key, &a);
    } else if (object_classname_compare(atom_getobj(&a), gensym("dictionary"))) {
        err = dictionary_appenddictionary(dict, key, atom_getobj(&a));
    } else {
        err = dictionary_appendatomarray(dict, key, atom_getobj(&a));
    }
    return err == MAX_ERR_NONE || RuntimeError("Failed to set '%s'", key->s_name);
}

static bool dict_fill(py_Ref key, py_Ref value, void* ctx) {
    DictFill* fill = ctx;
    if (!py_isstr(key)) {
        return TypeError("Dictionary keys must be str, got '%t'", py_typeof(key));
    }
    return dict_set(fill->dict, gensym(py_tostr(key)), value, fill->depth + 1);
}

// Method: to_dict()
static bool Dictionary_to_dict(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    py_StackRef out = py_pushtmp();
    py_newnone(out);
    bool ok = dict_to_py(dict, out, 0);
    if (ok) {
        py_assign(py_retval(), out);
    }
    py_pop();
    return ok;
}

// Method: update(dict)
static bool Dictionary_update(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    if (!py_isinstance(py_arg(1), tp_dict)) {
        return TypeError("update(): expected dict, got '%t'", py_typeof(py_arg(1)));
    }
    // Convert everything first, so an error leaves the entries unchanged.
    t_dictionary* src = (t_dictionary*)py_to_container(py_arg(1), 0);
    if (!src) {
        return false;
    }
    t_max_err err = dictionary_merge_to_existing(src, dict);
    object_free(src);
    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to update dictionary");
    }
    py_newnone(py_retval());
    return true;
}

// Value at key, into py_retval(); false if it has no Python form. A nested
// AtomArray or Dictionary keeps `self_ref`, which owns it, alive.
static bool dictionary_value(py_Ref self_ref, t_symbol* key) {
    t_dictionary* dict = dictionary_ptr(self_ref);

    // Object entries first: dictionary_getatom may return them as A_OBJ atoms.
    if (dictionary_entryisstring(dict, key)) {
        const char* value = NULL;
        if (dictionary_getstring(dict, key, &value) == MAX_ERR_NONE && value) {
            py_newstr(py_retval(), value);
            return true;
        }
    }
    if (dictionary_entryisatomarray(dict, key)) {
        t_object* value = NULL;
        if (dictionary_getatomarray(dict, key, &value) == MAX_ERR_NONE && value) {
            AtomArrayObject* obj = py_newobject(py_retval(), g_atomarray_type, 1, sizeof(AtomArrayObject));
            obj->atomarray = (t_atomarray*)value;
            obj->owns_atomarray = false;
            obj->key = key;
            py_setslot(py_retval(), 0, self_ref);
            return true;
        }
    }
    if (dictionary_entryisdictionary(dict, key)) {
        t_object* value = NULL;
        if (dictionary_getdictionary(dict, key, &value) == MAX_ERR_NONE && value) {
            DictionaryObject* obj = py_newobject(py_retval(), g_dictionary_type, 1, sizeof(DictionaryObject));
            obj->dict = (t_dictionary*)value;
            obj->owns_dict = false;
            obj->key = key;
            obj->name = NULL;
            py_setslot(py_retval(), 0, self_ref);
            return true;
        }
    }
    t_atom a;
    if (dictionary_getatom(dict, key, &a) != MAX_ERR_NONE) {
        return false;
    }
    if (atom_gettype(&a) == A_NOTHING) {  // JSON null
        py_newnone(py_retval());
        return true;
    }
    return atom_to_py(&a);
}

// __getitem__ - dict[key]
static bool Dictionary__getitem__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);
    t_symbol* key = gensym(py_tostr(py_arg(1)));

    if (!dictionary_hasentry(dict, key)) {
        return KeyError(py_arg(1));
    }
    if (!dictionary_value(py_arg(0), key)) {
        return RuntimeError("Failed to convert the value of '%s'", key->s_name);
    }
    return true;
}

// __setitem__ - dict[key] = value
static bool Dictionary__setitem__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);
    py_Ref value = py_arg(2);

    t_max_err err = MAX_ERR_GENERIC;

    if (py_istype(value, g_atomarray_type)) {
        // The dictionary takes ownership; an atomarray owned elsewhere is copied.
        AtomArrayObject* aa_obj = py_touserdata(value);
        t_atomarray* aa = atomarray_live(value);
        if (!aa) {
            return false;
        }
        bool owned = aa_obj->owns_atomarray;
        if (!owned && aa_obj->key == key && dictionary_ptr(py_getslot(value, 0)) == dict) {
            err = MAX_ERR_NONE;  // already this entry
        } else {
            t_object* child = owned ? (t_object*)aa : (t_object*)atomarray_clone(aa);
            err = dictionary_appendatomarray(dict, key, child);
        }
        if (err == MAX_ERR_NONE && owned) {
            aa_obj->owns_atomarray = false;
            aa_obj->key = key;
            py_setslot(value, 0, py_arg(0));
        }
    } else if (py_istype(value, g_dictionary_type)) {
        // As for AtomArray, but refuse a cycle: self may be inside value.
        DictionaryObject* dict_obj = py_touserdata(value);
        t_dictionary* sub = dictionary_live(value);
        if (!sub) {
            return false;
        }
        for (py_Ref r = py_arg(0); !py_isnil(r); r = py_getslot(r, 0)) {
            if (((DictionaryObject*)py_touserdata(r))->dict == sub) {
                return ValueError("Cannot store a dictionary in itself");
            }
        }
        bool owned = dict_obj->owns_dict;
        if (!owned && dict_obj->key == key && dictionary_ptr(py_getslot(value, 0)) == dict) {
            err = MAX_ERR_NONE;  // already this entry
        } else {
            t_object* child = owned ? (t_object*)sub : (t_object*)dictionary_clone(sub);
            err = dictionary_appenddictionary(dict, key, child);
        }
        if (err == MAX_ERR_NONE && owned) {
            dict_obj->owns_dict = false;
            dict_obj->key = key;
            py_setslot(value, 0, py_arg(0));
        }
    } else if (dict_set(dict, key, value, 0)) {
        err = MAX_ERR_NONE;
    } else {
        return false;
    }

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to set dictionary value");
    }

    py_newnone(py_retval());
    return true;
}

// __contains__ - key in dict
static bool Dictionary__contains__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    long has = dictionary_hasentry(dict, key);
    py_newbool(py_retval(), has != 0);
    return true;
}

// Method: get(key, default=None)
static bool Dictionary_get(int argc, py_Ref argv) {
    if (argc < 2 || argc > 3) {
        return TypeError("get() takes 1 or 2 arguments");
    }

    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    // Check if key exists
    if (!dictionary_hasentry(dict, key)) {
        if (argc == 3) {
            // Return default value
            py_assign(py_retval(), py_arg(2));
        } else {
            // Return None
            py_newnone(py_retval());
        }
        return true;
    }

    if (!dictionary_value(py_arg(0), key)) {
        return RuntimeError("Failed to convert the value of '%s'", key_str);
    }
    return true;
}

// Method: keys()
static bool Dictionary_keys(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }

    long numkeys = 0;
    t_symbol** keys = NULL;

    t_max_err err = dictionary_getkeys(dict, &numkeys, &keys);
    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to get dictionary keys");
    }

    // Create Python list
    py_newlistn(py_retval(), numkeys);

    for (long i = 0; i < numkeys; i++) {
        py_Ref item = py_list_getitem(py_retval(), i);
        py_newstr(item, keys[i]->s_name);
    }

    if (keys) {
        dictionary_freekeys(dict, numkeys, keys);
    }

    return true;
}

// Method: has_key(key)
static bool Dictionary_has_key(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    long has = dictionary_hasentry(dict, key);
    py_newbool(py_retval(), has != 0);
    return true;
}

// Method: clear()
static bool Dictionary_clear(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }

    t_max_err err = dictionary_clear(dict);
    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to clear dictionary");
    }

    py_newnone(py_retval());
    return true;
}

// Method: delete(key)
static bool Dictionary_delete(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    t_max_err err = dictionary_deleteentry(dict, key);
    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to delete key '%s'", key_str);
    }

    py_newnone(py_retval());
    return true;
}

// Method: getlong(key, default=0)
static bool Dictionary_getlong(int argc, py_Ref argv) {
    if (argc < 2 || argc > 3) {
        return TypeError("getlong() takes 1 or 2 arguments");
    }

    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    t_atom_long value = 0;
    t_max_err err;

    if (argc == 3) {
        PY_CHECK_ARG_TYPE(2, tp_int);
        t_atom_long def = py_toint(py_arg(2));
        err = dictionary_getdeflong(dict, key, &value, def);
    } else {
        err = dictionary_getlong(dict, key, &value);
    }

    if (err != MAX_ERR_NONE && argc < 3) {
        return KeyError(py_arg(1));
    }

    py_newint(py_retval(), value);
    return true;
}

// Method: getfloat(key, default=0.0)
static bool Dictionary_getfloat(int argc, py_Ref argv) {
    if (argc < 2 || argc > 3) {
        return TypeError("getfloat() takes 1 or 2 arguments");
    }

    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    double value = 0.0;
    t_max_err err;

    if (argc == 3) {
        API_ARG_FLOAT(2, def);
        err = dictionary_getdeffloat(dict, key, &value, def);
    } else {
        err = dictionary_getfloat(dict, key, &value);
    }

    if (err != MAX_ERR_NONE && argc < 3) {
        return KeyError(py_arg(1));
    }

    py_newfloat(py_retval(), value);
    return true;
}

// Method: getstring(key, default="")
static bool Dictionary_getstring(int argc, py_Ref argv) {
    if (argc < 2 || argc > 3) {
        return TypeError("getstring() takes 1 or 2 arguments");
    }

    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    const char* value = NULL;
    t_max_err err = dictionary_getstring(dict, key, &value);

    if (err != MAX_ERR_NONE) {
        if (argc == 3 && py_isstr(py_arg(2))) {
            value = py_tostr(py_arg(2));
        } else {
            return KeyError(py_arg(1));
        }
    }

    py_newstr(py_retval(), value ? value : "");
    return true;
}

// Method: read(filename, path)
static bool Dictionary_read(int argc, py_Ref argv) {
    if (argc != 3) {
        return TypeError("read() takes 2 arguments: filename and path");
    }

    DictionaryObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);
    PY_CHECK_ARG_TYPE(2, tp_int);

    const char* filename = py_tostr(py_arg(1));
    short path = (short)py_toint(py_arg(2));

    t_dictionary* new_dict = NULL;
    t_max_err err = dictionary_read(filename, path, &new_dict);

    if (err != MAX_ERR_NONE || !new_dict) {
        return RuntimeError("Failed to read dictionary from file '%s'", filename);
    }

    if (self->name) {  // shared: replace the contents
        err = dictionary_clone_to_existing(new_dict, self->dict);
        object_free(new_dict);
        if (err != MAX_ERR_NONE) {
            return RuntimeError("Failed to copy the file into dictionary '%s'", self->name->s_name);
        }
        py_newnone(py_retval());
        return true;
    }
    if (self->owns_dict && self->dict) {
        object_free(self->dict);
    }
    self->dict = new_dict;
    self->owns_dict = true;
    py_setslot(py_arg(0), 0, py_NIL());  // no longer the parent's

    py_newnone(py_retval());
    return true;
}

// Method: write(filename, path)
static bool Dictionary_write(int argc, py_Ref argv) {
    if (argc != 3) {
        return TypeError("write() takes 2 arguments: filename and path");
    }

    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }
    PY_CHECK_ARG_TYPE(1, tp_str);
    PY_CHECK_ARG_TYPE(2, tp_int);

    const char* filename = py_tostr(py_arg(1));
    short path = (short)py_toint(py_arg(2));

    t_max_err err = dictionary_write(dict, filename, path);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to write dictionary to file '%s'", filename);
    }

    py_newnone(py_retval());
    return true;
}

// Method: dump(recurse=True, console=False)
static bool Dictionary_dump(int argc, py_Ref argv) {
    if (argc < 1 || argc > 3) {
        return TypeError("dump() takes 0 to 2 arguments");
    }

    t_dictionary* dict = dictionary_live(py_arg(0));
    if (!dict) {
        return false;
    }

    long recurse = 1;
    long console = 0;

    if (argc >= 2) {
        recurse = py_isint(py_arg(1)) ? py_toint(py_arg(1)) : 1;
    }
    if (argc >= 3) {
        console = py_isint(py_arg(2)) ? py_toint(py_arg(2)) : 0;
    }

    t_max_err err = dictionary_dump(dict, recurse, console);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to dump dictionary");
    }

    py_newnone(py_retval());
    return true;
}

#endif // API_DICTIONARY_H