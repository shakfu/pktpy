// api_hashtab.h
// Hashtab wrapper for pktpy API

#ifndef API_HASHTAB_H
#define API_HASHTAB_H

#include "api_common.h"


// ----------------------------------------------------------------------------
// Hashtab wrapper - Wrapper for Max hashtable objects

typedef struct {
    t_hashtab* hashtab;
    bool owns_hashtab;  // Whether we should free it
    bool has_atoms;     // Created here, so memory entries are t_atoms: hashtab_value()
} HashtabObject;

static bool Hashtab__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    HashtabObject* wrapper = py_newobject(py_retval(), cls, 0, sizeof(HashtabObject));

    // Create new hashtab with default size (or custom size if provided)
    long slotcount = 0;  // 0 = use default
    if (argc > 1 && py_isint(py_arg(1))) {
        slotcount = py_toint(py_arg(1));
    }

    wrapper->hashtab = hashtab_new(slotcount);
    wrapper->owns_hashtab = true;
    wrapper->has_atoms = true;

    return true;
}

static bool Hashtab__init__(int argc, py_Ref argv) {
    // Already created in __new__
    py_newnone(py_retval());
    return true;
}

static void Hashtab__del__(void* self) {
    HashtabObject* wrapper = (HashtabObject*)self;
    if (wrapper->owns_hashtab && wrapper->hashtab) {
        object_free(wrapper->hashtab);
        wrapper->hashtab = NULL;
    }
}

static bool Hashtab__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    HashtabObject* self = py_touserdata(py_arg(0));

    char buf[256];
    if (self->hashtab) {
        t_atom_long size = hashtab_getsize(self->hashtab);
        snprintf(buf, sizeof(buf), "Hashtab(size=%lld)", (long long)size);
    } else {
        snprintf(buf, sizeof(buf), "Hashtab(null)");
    }
    py_newstr(py_retval(), buf);
    return true;
}

// __len__ - Get hashtab size
static bool Hashtab__len__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    HashtabObject* self = py_touserdata(py_arg(0));

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    t_atom_long size = hashtab_getsize(self->hashtab);
    py_newint(py_retval(), size);
    return true;
}

// __contains__ - Check if key exists
static bool Hashtab__contains__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    HashtabObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    t_object* val = NULL;
    t_max_err err = hashtab_lookup(self->hashtab, key, &val);

    py_newbool(py_retval(), err == MAX_ERR_NONE);
    return true;
}

// Value of an entry, into py_retval(). A hashtab stores a pointer-sized value and
// flags, not a type, so str and float values are stored as t_atoms marked
// OBJ_FLAG_MEMORY (the hashtab frees them). In a wrapped hashtab, memory entries
// belong to other code and come back as an int pointer. So do symbols: Max marks
// them as it marks integers.
static bool hashtab_value(HashtabObject* self, t_object* val, long flags) {
    if (self->has_atoms && (flags & OBJ_FLAG_MEMORY)) {
        return atom_to_py((t_atom*)val);
    }
    py_newint(py_retval(), (py_i64)val);
    return true;
}

// __getitem__ - Get value by key
static bool Hashtab__getitem__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    HashtabObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    t_object* val = NULL;
    long flags = 0;
    if (hashtab_lookupflags(self->hashtab, key, &val, &flags) == MAX_ERR_NONE) {
        return hashtab_value(self, val, flags);
    }

    // Key not found
    py_Ref key_ref = py_getreg(0);
    py_newstr(key_ref, key_str);
    return KeyError(key_ref);
}

// __setitem__ - Set value by key
static bool Hashtab__setitem__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    HashtabObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);
    py_Ref value = py_arg(2);

    t_max_err err = MAX_ERR_GENERIC;

    if (py_isint(value)) {
        err = hashtab_storelong(self->hashtab, key, py_toint(value));
    } else if (py_isbool(value)) {
        err = hashtab_storelong(self->hashtab, key, py_tobool(value));
    } else if (py_istype(value, g_object_type)) {
        MaxObject* obj_wrapper = py_touserdata(value);
        err = hashtab_storeflags(self->hashtab, key, obj_wrapper->obj, OBJ_FLAG_DATA);
    } else if (!self->has_atoms && py_isstr(value)) {
        err = hashtab_storesym(self->hashtab, key, gensym(py_tostr(value)));
    } else if (self->has_atoms && (py_isstr(value) || py_isfloat(value))) {
        t_atom* a = api_new_atoms(1);
        if (!a) {
            return RuntimeError("Failed to allocate memory");
        }
        py_to_atom(value, a);
        err = hashtab_storeflags(self->hashtab, key, (t_object*)a, OBJ_FLAG_MEMORY);
        if (err != MAX_ERR_NONE) {
            sysmem_freeptr(a);
        }
    } else {
        return TypeError("Unsupported value type for hashtab");
    }

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to store value in hashtab");
    }

    py_newnone(py_retval());
    return true;
}

// Method: wrap(pointer, owned=False). If owned, the hashtab is freed with this object;
// its own flags decide whether that frees the items.
static bool Hashtab_wrap(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    HashtabObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);
    PY_CHECK_ARG_TYPE(2, tp_bool);

    t_hashtab* ptr = (t_hashtab*)py_toint(py_arg(1));
    if (!ptr) {
        return ValueError("Cannot wrap null pointer");
    }

    if (ptr != self->hashtab) {
        if (self->owns_hashtab && self->hashtab) {
            object_free(self->hashtab);
        }
        self->hashtab = ptr;
        self->owns_hashtab = false;
        self->has_atoms = false;
    }
    // Wrapping its own pointer cannot give up ownership: that would leak it.
    self->owns_hashtab = self->owns_hashtab || py_tobool(py_arg(2));

    py_newnone(py_retval());
    return true;
}

// Method: is_null()
static bool Hashtab_is_null(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    HashtabObject* self = py_touserdata(py_arg(0));
    py_newbool(py_retval(), self->hashtab == NULL);
    return true;
}

// Method: store(key, value)
static bool Hashtab_store(int argc, py_Ref argv) {
    // Same as __setitem__
    return Hashtab__setitem__(argc, argv);
}

// Method: lookup(key, default=None)
static bool Hashtab_lookup(int argc, py_Ref argv) {
    if (argc < 2 || argc > 3) {
        return TypeError("lookup() takes 1 or 2 arguments");
    }

    HashtabObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    t_object* val = NULL;
    long flags = 0;
    t_max_err err = hashtab_lookupflags(self->hashtab, key, &val, &flags);

    if (err != MAX_ERR_NONE) {
        // Key not found, return default
        if (argc == 3) {
            py_assign(py_retval(), py_arg(2));
        } else {
            py_newnone(py_retval());
        }
        return true;
    }

    return hashtab_value(self, val, flags);
}

// Method: delete(key)
static bool Hashtab_delete(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    HashtabObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    t_max_err err = hashtab_delete(self->hashtab, key);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to delete key '%s'", key_str);
    }

    py_newnone(py_retval());
    return true;
}

// Method: clear()
static bool Hashtab_clear(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    HashtabObject* self = py_touserdata(py_arg(0));

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    // Max 9.2 returns non-zero after clearing, so check the size instead.
    hashtab_clear(self->hashtab);
    if (hashtab_getsize(self->hashtab) != 0) {
        return RuntimeError("Failed to clear hashtab");
    }

    py_newnone(py_retval());
    return true;
}

// Method: keys()
static bool Hashtab_keys(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    HashtabObject* self = py_touserdata(py_arg(0));

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    long keycount = 0;
    t_symbol** keys = NULL;

    t_max_err err = hashtab_getkeys(self->hashtab, &keycount, &keys);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to get hashtab keys");
    }

    // Create Python list
    py_newlistn(py_retval(), keycount);

    for (long i = 0; i < keycount; i++) {
        py_Ref item = py_list_getitem(py_retval(), i);
        if (keys[i]) {
            py_newstr(item, keys[i]->s_name);
        } else {
            py_newstr(item, "");
        }
    }

    if (keys) {
        sysmem_freeptr(keys);  // allocated by hashtab_getkeys
    }

    return true;
}

// Method: has_key(key)
static bool Hashtab_has_key(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    HashtabObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    const char* key_str = py_tostr(py_arg(1));
    t_symbol* key = gensym(key_str);

    t_object* val = NULL;
    t_max_err err = hashtab_lookup(self->hashtab, key, &val);

    py_newbool(py_retval(), err == MAX_ERR_NONE);
    return true;
}

// Method: getsize()
static bool Hashtab_getsize(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    HashtabObject* self = py_touserdata(py_arg(0));

    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    t_atom_long size = hashtab_getsize(self->hashtab);
    py_newint(py_retval(), size);
    return true;
}

// Method: pointer()
static bool Hashtab_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    HashtabObject* self = py_touserdata(py_arg(0));

    py_i64 ptr = (py_i64)self->hashtab;
    py_newint(py_retval(), ptr);
    return true;
}

// Method: to_dict(cls=None). With cls, pointer values are wrapped: cls().wrap(ptr).
static bool Hashtab_to_dict(int argc, py_Ref argv) {
    py_Ref cls;
    if (!api_class_arg(argc, argv, &cls)) {
        return false;
    }
    HashtabObject* self = py_touserdata(py_arg(0));
    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }

    long count = 0;
    t_symbol** keys = NULL;
    if (hashtab_getkeys(self->hashtab, &count, &keys) != MAX_ERR_NONE) {
        return RuntimeError("Failed to get hashtab keys");
    }

    py_StackRef dict = py_pushtmp();
    py_newdict(dict);
    py_StackRef value = py_pushtmp();
    bool ok = true;
    for (long i = 0; ok && i < count; i++) {
        t_object* val = NULL;
        long flags = 0;
        if (hashtab_lookupflags(self->hashtab, keys[i], &val, &flags) != MAX_ERR_NONE) {
            continue;
        }
        ok = hashtab_value(self, val, flags);
        if (ok) {
            py_assign(value, py_retval());
            if (cls && py_isint(value) && !(flags & OBJ_FLAG_MEMORY)) {
                ok = api_wrap_pointer(cls, (void*)val, value);
            }
        }
        ok = ok && py_dict_setitem_by_str(dict, keys[i]->s_name, value);
    }
    if (keys) {
        sysmem_freeptr(keys);
    }
    if (ok) {
        py_assign(py_retval(), dict);
    }
    py_shrink(2);
    return ok;
}

static bool hashtab_check_entry(py_Ref key, py_Ref value, void* ctx) {
    HashtabObject* self = ctx;
    if (!py_isstr(key)) {
        return TypeError("Hashtab keys must be str, got '%t'", py_typeof(key));
    }
    if (py_isint(value) || py_isbool(value) || py_isstr(value) || py_istype(value, g_object_type)
        || (self->has_atoms && py_isfloat(value))) {
        return true;
    }
    return TypeError("Unsupported value type for hashtab: '%t'", py_typeof(value));
}

static bool hashtab_store_entry(py_Ref key, py_Ref value, void* ctx) {
    py_push((py_Ref)ctx);
    py_push(key);
    py_push(value);
    bool ok = Hashtab__setitem__(3, py_peek(-3));
    py_shrink(3);
    return ok;
}

// Method: update(dict). Checks every entry first, so a wrong type stores nothing.
static bool Hashtab_update(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    HashtabObject* self = py_touserdata(py_arg(0));
    if (!self->hashtab) {
        return RuntimeError("Hashtab is null");
    }
    if (!py_isinstance(py_arg(1), tp_dict)) {
        return TypeError("update(): expected dict, got '%t'", py_typeof(py_arg(1)));
    }
    if (!py_dict_apply(py_arg(1), hashtab_check_entry, self)
        || !py_dict_apply(py_arg(1), hashtab_store_entry, py_arg(0))) {
        return false;
    }
    py_newnone(py_retval());
    return true;
}

#endif // API_HASHTAB_H
