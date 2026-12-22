// deferred.c: see deferred.h.

#include "deferred.h"

static py_i64 next_id = 1;

// module._deferred, created on first use.
static py_ItemRef registry(py_Ref module)
{
    py_Name name = py_name("_deferred");
    py_ItemRef reg = py_getdict(module, name);
    if (reg == NULL) {
        py_StackRef d = py_pushtmp();
        py_newnil(d);
        py_newdict(d);
        py_setdict(module, name, d);
        py_pop();
        reg = py_getdict(module, name);
    }
    return reg;
}

py_i64 pktpy_deferred_store(py_Ref module, py_Ref callback, int argc, py_Ref argv)
{
    py_StackRef p0 = py_peek(0);
    py_StackRef key = py_pushtmp();
    py_newint(key, next_id);

    // entry = (callback, args). Each tuple is filled before the next
    // allocation, and each slot is nil until then, so the GC never sees garbage.
    py_StackRef args = py_pushtmp();
    py_newnil(args);
    py_ObjectRef items = py_newtuple(args, argc);
    for (int i = 0; i < argc; i++) {
        items[i] = argv[i];
    }
    py_StackRef entry = py_pushtmp();
    py_newnil(entry);
    items = py_newtuple(entry, 2);
    items[0] = *callback;
    items[1] = *args;

    if (!py_dict_setitem(registry(module), key, entry)) {
        py_clearexc(p0);
        return -1;
    }
    py_shrink(3);
    return next_id++;
}

int pktpy_deferred_run(py_Ref module, py_i64 id)
{
    py_StackRef p0 = py_peek(0);
    py_ItemRef reg = registry(module);
    py_StackRef key = py_pushtmp();
    py_newint(key, id);

    int found = py_dict_getitem(reg, key);
    if (found != 1) {
        py_clearexc(p0);
        return found == 0 ? 0 : -1;
    }
    // Held on the stack, so it outlives its removal from the dict.
    py_StackRef entry = py_pushtmp();
    *entry = *py_retval();
    if (py_dict_delitem(reg, key) < 0) {
        py_printexc();
        py_clearexc(p0);
        return -1;
    }

    py_Ref args = py_tuple_getitem(entry, 1);
    int argc = py_tuple_len(args);
    py_push(py_tuple_getitem(entry, 0));
    py_pushnil();
    for (int i = 0; i < argc; i++) {
        py_push(py_tuple_getitem(args, i));
    }
    bool ok = py_vectorcall((uint16_t)argc, 0);
    if (!ok) {
        py_printexc();
    }
    py_clearexc(p0);  // also drops key and entry
    return ok ? 1 : -1;
}

int pktpy_deferred_pending(py_Ref module)
{
    py_ItemRef reg = py_getdict(module, py_name("_deferred"));
    return reg ? py_dict_len(reg) : 0;
}
