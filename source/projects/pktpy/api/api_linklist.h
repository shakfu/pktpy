// api_linklist.h
// Linklist wrapper for pktpy API

#ifndef API_LINKLIST_H
#define API_LINKLIST_H

#include "api_common.h"

// ----------------------------------------------------------------------------
// Linklist wrapper - Wrapper for Max linked list objects


typedef struct {
    t_linklist* linklist;
    bool owns_linklist;
} LinklistObject;

static bool Linklist__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    LinklistObject* wrapper = py_newobject(py_retval(), cls, 0, sizeof(LinklistObject));
    wrapper->linklist = linklist_new();
    // By default a linklist frees its items; these belong to Max or to other wrappers.
    linklist_flags(wrapper->linklist, OBJ_FLAG_DATA);
    wrapper->owns_linklist = true;
    return true;
}

static bool Linklist__init__(int argc, py_Ref argv) {
    // Already created in __new__
    py_newnone(py_retval());
    return true;
}

static void Linklist__del__(void* self) {
    LinklistObject* wrapper = (LinklistObject*)self;
    if (wrapper->owns_linklist && wrapper->linklist) {
        object_free(wrapper->linklist);
        wrapper->linklist = NULL;
    }
}

static bool Linklist__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    LinklistObject* self = py_touserdata(py_arg(0));

    char buf[256];
    if (self->linklist) {
        t_atom_long size = linklist_getsize(self->linklist);
        snprintf(buf, sizeof(buf), "Linklist(size=%lld)", (long long)size);
    } else {
        snprintf(buf, sizeof(buf), "Linklist(null)");
    }
    py_newstr(py_retval(), buf);
    return true;
}

// __len__ - Get linklist size
static bool Linklist__len__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    LinklistObject* self = py_touserdata(py_arg(0));

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    t_atom_long size = linklist_getsize(self->linklist);
    py_newint(py_retval(), size);
    return true;
}

// __getitem__ - Get item by index
static bool Linklist__getitem__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    LinklistObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    py_i64 index = py_toint(py_arg(1));
    t_atom_long size = linklist_getsize(self->linklist);

    // Handle negative indices
    if (index < 0) {
        index = size + index;
    }

    if (index < 0 || index >= size) {
        return IndexError("List index out of range");
    }

    void* item = linklist_getindex(self->linklist, (long)index);

    if (!item) {
        py_newnone(py_retval());
        return true;
    }

    // Return as integer pointer (user can wrap with Object if needed)
    py_newint(py_retval(), (py_i64)item);
    return true;
}

// Method: wrap(pointer, owned=False). If owned, the linklist is freed with this object;
// its own flags decide whether that frees the items.
static bool Linklist_wrap(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    LinklistObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);
    PY_CHECK_ARG_TYPE(2, tp_bool);

    t_linklist* ptr = (t_linklist*)py_toint(py_arg(1));
    if (!ptr) {
        return ValueError("Cannot wrap null pointer");
    }

    if (ptr != self->linklist) {
        if (self->owns_linklist && self->linklist) {
            object_free(self->linklist);
        }
        self->linklist = ptr;
        self->owns_linklist = false;
    }
    // Wrapping its own pointer cannot give up ownership: that would leak it.
    self->owns_linklist = self->owns_linklist || py_tobool(py_arg(2));

    py_newnone(py_retval());
    return true;
}

// Method: is_null()
static bool Linklist_is_null(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    LinklistObject* self = py_touserdata(py_arg(0));
    py_newbool(py_retval(), self->linklist == NULL);
    return true;
}

// The pointer to store for a Python item
static bool linklist_item(py_Ref value, void** item) {
    if (py_isint(value)) {
        *item = (void*)py_toint(value);
    } else if (py_istype(value, g_object_type)) {
        *item = ((MaxObject*)py_touserdata(value))->obj;
    } else if (py_istype(value, g_box_type)) {
        *item = ((BoxObject*)py_touserdata(value))->box;
    } else if (py_istype(value, g_patchline_type)) {
        *item = ((PatchlineObject*)py_touserdata(value))->patchline;
    } else {
        return TypeError("Linklist items must be Object, Box, Patchline or an int pointer, got '%t'",
                         py_typeof(value));
    }
    return true;
}

// Method: append(item)
static bool Linklist_append(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    LinklistObject* self = py_touserdata(py_arg(0));

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    void* item = NULL;
    if (!linklist_item(py_arg(1), &item)) {
        return false;
    }

    t_atom_long index = linklist_append(self->linklist, item);
    py_newint(py_retval(), index);
    return true;
}

// Method: insertindex(item, index)
static bool Linklist_insertindex(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    LinklistObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(2, tp_int);

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    void* item = NULL;
    if (!linklist_item(py_arg(1), &item)) {
        return false;
    }

    long index = (long)py_toint(py_arg(2));
    t_atom_long result_index = linklist_insertindex(self->linklist, item, index);
    py_newint(py_retval(), result_index);
    return true;
}

// Method: getindex(index)
static bool Linklist_getindex(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    LinklistObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    long index = (long)py_toint(py_arg(1));
    void* item = linklist_getindex(self->linklist, index);

    if (!item) {
        py_newnone(py_retval());
        return true;
    }

    py_newint(py_retval(), (py_i64)item);
    return true;
}

// Method: chuckindex(index)
static bool Linklist_chuckindex(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    LinklistObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    long index = (long)py_toint(py_arg(1));
    long result = linklist_chuckindex(self->linklist, index);
    py_newint(py_retval(), result);
    return true;
}

// Method: deleteindex(index)
static bool Linklist_deleteindex(int argc, py_Ref argv) {
    // Alias for chuckindex
    return Linklist_chuckindex(argc, argv);
}

// Method: clear()
static bool Linklist_clear(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    LinklistObject* self = py_touserdata(py_arg(0));

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    linklist_clear(self->linklist);
    py_newnone(py_retval());
    return true;
}

// Method: getsize()
static bool Linklist_getsize(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    LinklistObject* self = py_touserdata(py_arg(0));

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    t_atom_long size = linklist_getsize(self->linklist);
    py_newint(py_retval(), size);
    return true;
}

// Method: reverse()
static bool Linklist_reverse(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    LinklistObject* self = py_touserdata(py_arg(0));

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    linklist_reverse(self->linklist);
    py_newnone(py_retval());
    return true;
}

// Method: rotate(n)
static bool Linklist_rotate(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    LinklistObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    long n = (long)py_toint(py_arg(1));
    linklist_rotate(self->linklist, n);
    py_newnone(py_retval());
    return true;
}

// Method: shuffle()
static bool Linklist_shuffle(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    LinklistObject* self = py_touserdata(py_arg(0));

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    linklist_shuffle(self->linklist);
    py_newnone(py_retval());
    return true;
}

// Method: swap(a, b)
static bool Linklist_swap(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    LinklistObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);
    PY_CHECK_ARG_TYPE(2, tp_int);

    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    long a = (long)py_toint(py_arg(1));
    long b = (long)py_toint(py_arg(2));
    linklist_swap(self->linklist, a, b);
    py_newnone(py_retval());
    return true;
}

// Method: pointer()
static bool Linklist_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    LinklistObject* self = py_touserdata(py_arg(0));

    py_i64 ptr = (py_i64)self->linklist;
    py_newint(py_retval(), ptr);
    return true;
}


// Method: to_list(cls=None): int pointers, or with cls each item as cls().wrap(ptr)
static bool Linklist_to_list(int argc, py_Ref argv) {
    py_Ref cls;
    if (!api_class_arg(argc, argv, &cls)) {
        return false;
    }
    LinklistObject* self = py_touserdata(py_arg(0));
    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }

    int count = (int)linklist_getsize(self->linklist);
    py_StackRef list = py_pushtmp();
    py_newlist(list);
    py_StackRef value = py_pushtmp();
    bool ok = true;
    for (int i = 0; ok && i < count; i++) {
        ok = api_wrap_pointer(cls, linklist_getindex(self->linklist, i), value);
        if (ok) {
            py_list_append(list, value);
        }
    }
    if (ok) {
        py_assign(py_retval(), list);
    }
    py_shrink(2);
    return ok;
}

// Method: extend(items): a list or tuple; appends nothing if an item is wrong
static bool Linklist_extend(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    LinklistObject* self = py_touserdata(py_arg(0));
    if (!self->linklist) {
        return RuntimeError("Linklist is null");
    }
    bool is_list = py_isinstance(py_arg(1), tp_list);
    if (!is_list && !py_isinstance(py_arg(1), tp_tuple)) {
        return TypeError("extend(): expected list or tuple, got '%t'", py_typeof(py_arg(1)));
    }
    int count = is_list ? py_list_len(py_arg(1)) : py_tuple_len(py_arg(1));
    py_Ref items = is_list ? py_list_data(py_arg(1)) : py_tuple_data(py_arg(1));
    void* item = NULL;
    for (int i = 0; i < count; i++) {
        if (!linklist_item(&items[i], &item)) {
            return false;
        }
    }
    for (int i = 0; i < count; i++) {
        linklist_item(&items[i], &item);
        linklist_append(self->linklist, item);
    }
    py_newnone(py_retval());
    return true;
}

#endif // API_LINKLIST_H