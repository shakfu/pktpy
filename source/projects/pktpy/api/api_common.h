// api_common.h
// Common infrastructure for pktpy API wrappers

#ifndef API_COMMON_H
#define API_COMMON_H

// ----------------------------------------------------------------------------
// Max and MSP includes

#include "api_vm.h"
#include "ext.h"
#include "ext_obex.h"
#include "ext_atomarray.h"
#include "ext_dictionary.h"
#include "ext_dictobj.h"
#include "ext_obstring.h"
#include "jpatcher_api.h"
#include "ext_hashtab.h"
#include "ext_linklist.h"
#include "ext_buffer.h"

// ----------------------------------------------------------------------------
// PocketPy include

#include "pocketpy.h"

// ----------------------------------------------------------------------------
// Global type declarations

// Note: These are declared here as extern, but defined in the main pktpy_api.h
// without 'static' so they have external linkage
extern py_Type g_symbol_type;
extern py_Type g_atom_type;
extern py_Type g_atomarray_type;
extern py_Type g_dictionary_type;
extern py_Type g_object_type;
extern py_Type g_patcher_type;
extern py_Type g_box_type;
extern py_Type g_hashtab_type;
extern py_Type g_linklist_type;
extern py_Type g_buffer_type;
extern py_Type g_clock_type;
extern py_Type g_outlet_type;
extern py_Type g_inlet_type;
extern py_Type g_patchline_type;
extern py_Type g_table_type;
extern py_Type g_path_type;
extern py_Type g_database_type;
extern py_Type g_dbresult_type;
extern py_Type g_pyexternal_type;
extern py_Type g_qelem_type;
extern py_Type g_worker_type;
extern py_Type g_sysmutex_type;
extern py_Type g_itm_type;

// ----------------------------------------------------------------------------
// Argument helpers
//
// TypeError() etc. use pocketpy's formatter: %i is int64_t, and %ld or %lld abort.

// Declare py_f64 `var` from argument i. py_tofloat() alone misreads an int:
// it returns the raw bits.
#define API_ARG_FLOAT(i, var)                                                  \
    py_f64 var;                                                                \
    if (!py_castfloat(py_arg(i), &var)) return false

// Python value <-> atom; defined in pktpy_api.h.
static bool py_to_atom(py_Ref py_val, t_atom* atom);
static bool atom_to_ref(t_atom* atom, py_OutRef out);
static bool atom_to_py(t_atom* atom);

// Items for n atoms; never a zero-byte request.
static t_atom* api_new_atoms(int n) {
    return (t_atom*)sysmem_newptr((n > 0 ? n : 1) * sizeof(t_atom));
}

// An optional class argument, for api_wrap_pointer(): None or absent gives NULL.
static bool api_class_arg(int argc, py_Ref argv, py_Ref* cls) {
    *cls = NULL;
    if (argc > 2) {
        return TypeError("expected at most 1 argument, got %d", argc - 1);
    }
    if (argc == 2 && !py_isnone(py_arg(1))) {
        PY_CHECK_ARG_TYPE(1, tp_type);
        *cls = py_arg(1);
    }
    return true;
}

// Set `out`, a rooted value, to cls() wrapping ptr: `x = cls(); x.wrap(ptr)`.
// None for a null pointer, and the int if cls is NULL.
static bool api_wrap_pointer(py_Ref cls, void* ptr, py_OutRef out) {
    if (!cls) {
        py_newint(out, (py_i64)ptr);
        return true;
    }
    if (!ptr) {
        py_newnone(out);
        return true;
    }
    if (!py_call(cls, 0, NULL)) {
        return false;
    }
    py_assign(out, py_retval());
    if (!py_getattr(out, py_name("wrap"))) {
        return false;
    }
    py_push(py_retval());
    py_StackRef arg = py_pushtmp();
    py_newint(arg, (py_i64)ptr);
    bool ok = py_call(py_peek(-2), 1, arg);
    py_shrink(2);
    return ok;
}

// Bracket inlet and outlet changes on a live object with "dynlet_begin" and
// "dynlet_end": without them the box does not show or connect the change.
static void api_dynlet(void* owner, const char* message) {
    t_object* box = NULL;
    object_obex_lookup(owner, gensym("#B"), &box);
    if (box) {
        object_method(box, gensym(message));
    }
}

#endif // API_COMMON_H
