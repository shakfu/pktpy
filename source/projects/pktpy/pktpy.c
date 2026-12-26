// pktpy.c

// ----------------------------------------------------------------------------
// includes

#include "pktpy.h"

#include "pktpy_api.h"
#include "editor.h"
#include "repl.h"
#include "convert.h"
#include "py_repl_abi.h"

// ----------------------------------------------------------------------------
// globals

t_class* pktpy_class = NULL; // global pointer to object class

#define PKTPY_DEBUG(x, ...) \
    do { if ((x)->debug) object_post((t_object*)(x), __VA_ARGS__); } while (0)

// ----------------------------------------------------------------------------
// datastructure

struct t_pktpy {
    t_object ob;
    py_GlobalRef module;        /// holds the globals of this object's code
    t_symbol* ns;               /// objects with the same @namespace share a module
    t_symbol* name;             /// name of external instance
    t_linklist* handle;         /// registered under name, for pktpy_repl
    bool created;               /// the arguments are read, so a new name is a rename
    char debug;                 /// post trace messages (@debug)
    long timeout;               /// stop code that runs longer, in ms; 0: never (@timeout)
    t_symbol* call;             /// function that receives numbers (@call)
    t_symbol* onpreset;         /// code to run when [preset] stores (@onpreset)

    // params
    float param0;               /// param-0
    float param1;               /// param-1
    float param2;               /// param-2

    // text editor attrs
    t_symbol* file;             /// @file: read into the editor when the patch opens
    t_editor p_editor;          /// editor window with a pktpy_code box
    t_qelem* p_run_qelem;       /// runs the code after the editor closes
    bool p_ran;                 /// Run has run the code in p_code
    t_object* p_code_editor;    /// jed, if pktpy_code is missing
    char** p_code;              /// handle to code buffer for code editor
    long p_code_size;           /// length of code buffer
    t_fourcc p_code_filetype;   /// filetype four char code of 'TEXT'
    t_fourcc p_code_outtype;    /// savetype four char code of 'TEXT'
    char p_code_filename[MAX_PATH_CHARS]; /// file name field
    char p_code_pathname[MAX_PATH_CHARS]; /// file path field
    short p_code_path;          /// short code for max file system
    long p_run_on_close;        /// evaluate/run code in editor on close

    t_symbol* p_code_filepath;  /// default python filepath to load into
                                /// the code editor and the object's globals
    t_bool p_autoload;          /// bool to autoload of p_code_filepath

    // outlet creation
    void* p_outlet_right;       /// right outlet to bang success
    void* p_outlet_middle;      /// middle outleet to bang error
    void* p_outlet_left;        /// left outleet for msg output
};


// For api.External: outlet i, 0 is the left. NULL if x is not a pktpy.
static void* pktpy_outlet(void* p, int i)
{
    if (object_classname(p) != gensym("pktpy")) {
        return NULL;
    }
    t_pktpy* x = (t_pktpy*)p;
    void* outlets[] = {x->p_outlet_left, x->p_outlet_middle, x->p_outlet_right};
    return i >= 0 && i < 3 ? outlets[i] : NULL;
}

// ----------------------------------------------------------------------------
// external methods

// pocketpy's VM pointer is thread-local and set only on the main thread, so a
// message from another thread (the scheduler, with Overdrive on) is re-sent
// from the main thread. Returns true when the message was deferred.
static void pktpy_resend(t_pktpy* x, t_symbol* s, short argc, t_atom* argv)
{
    typedmess((t_object*)x, s, argc, argv);
}

static bool pktpy_defer_off_main(t_pktpy* x, t_symbol* s, long argc, t_atom* argv)
{
    if (systhread_ismainthread()) {
        return false;
    }
    defer_low(x, (method)pktpy_resend, s, (short)argc, argv);
    return true;
}

// Free the handle that pktpy_repl finds x by.
static void pktpy_unlink(t_pktpy* x)
{
    if (x->handle) {
        object_unregister(x->handle);
        object_free(x->handle);
        x->handle = NULL;
    }
}

// Register a handle to x under its name. x itself cannot be registered again:
// that cuts its patch cords. If the name is taken, the first object keeps it.
static void pktpy_link(t_pktpy* x)
{
    pktpy_unlink(x);
    if (x->name == gensym("") || object_findregistered(gensym(PY_REPL_NAMESPACE), x->name)) {
        return;
    }
    x->handle = linklist_new();
    linklist_flags(x->handle, OBJ_FLAG_REF);    // freeing the handle leaves x alone
    linklist_append(x->handle, x);
    object_register(gensym(PY_REPL_NAMESPACE), x->name, x->handle);
}

// The pocketpy VM is process-wide and cannot be re-created after py_finalize,
// so it is set up once, shared by all instances, and finalized at Max quit.
static void pktpy_quit(void* arg)
{
    if (workers_quit()) {
        modules_quit();
        py_finalize();
    }
}

void pktpy_init(t_pktpy* x)
{
    static bool initialized = false;
    if (initialized) {
        return;
    }
    initialized = true;

    // Initialize pocketpy
    py_initialize();
    quittask_install((method)pktpy_quit, NULL);

    // redirect stdout
    py_Callbacks* callbacks = py_callbacks();
    callbacks->print = print_to_console;

    // bind native module 'api'
    g_pktpy_outlet = pktpy_outlet;
    api_module_initialize("pktpy");
}

// Max sends "name = 1" to the setter of @name. Runs it as code instead, and
// returns true. attr: may be an alias, so its own name is the first word.
static bool pktpy_attr_assignment(t_pktpy* x, t_object* attr, long argc, t_atom* argv)
{
    if (!x->created || !pktpy_starts_with_assignment(argc, argv)) {
        return false;
    }
    pktpy_anything(x, (t_symbol*)object_method(attr, gensym("getname")), argc, argv);
    return true;
}

static t_max_err pktpy_call_set(t_pktpy* x, t_object* attr, long argc, t_atom* argv)
{
    if (argc && !pktpy_attr_assignment(x, attr, argc, argv)) {
        x->call = atom_getsym(argv);
    }
    return MAX_ERR_NONE;
}

// @file. Reads the file, without running it. A file that is not found keeps its
// name, so that saving the patch does not lose it.
static t_max_err pktpy_file_set(t_pktpy* x, t_object* attr, long argc, t_atom* argv)
{
    if (pktpy_attr_assignment(x, attr, argc, argv)) {
        return MAX_ERR_NONE;
    }
    x->file = argc ? atom_getsym(argv) : gensym("");
    // Before x is created, pktpy_new reads it. An empty name would open a dialog.
    if (x->created && x->file != gensym("")) {
        pktpy_read(x, x->file);
    }
    return MAX_ERR_NONE;
}

static t_max_err pktpy_onpreset_set(t_pktpy* x, t_object* attr, long argc, t_atom* argv)
{
    if (argc && !pktpy_attr_assignment(x, attr, argc, argv)) {
        x->onpreset = atom_getsym(argv);
    }
    return MAX_ERR_NONE;
}

static t_max_err pktpy_debug_set(t_pktpy* x, t_object* attr, long argc, t_atom* argv)
{
    if (argc && !pktpy_attr_assignment(x, attr, argc, argv)) {
        x->debug = (char)atom_getlong(argv);
    }
    return MAX_ERR_NONE;
}

static t_max_err pktpy_timeout_set(t_pktpy* x, t_object* attr, long argc, t_atom* argv)
{
    if (argc && !pktpy_attr_assignment(x, attr, argc, argv)) {
        x->timeout = (long)CLAMP(atom_getlong(argv), 0, API_MAX_TIMEOUT);
    }
    return MAX_ERR_NONE;
}

// @namespace. Its functions hold their module, so an object cannot change it.
static t_max_err pktpy_namespace_set(t_pktpy* x, t_object* attr, long argc, t_atom* argv)
{
    if (pktpy_attr_assignment(x, attr, argc, argv)) {
        return MAX_ERR_NONE;
    }
    t_symbol* s = argc ? atom_getsym(argv) : gensym("");
    if (!x->created) {
        x->ns = s;
    } else if (s != x->ns) {
        object_error((t_object*)x, "set @namespace in the object box: it cannot change later");
    }
    return MAX_ERR_NONE;
}

py_GlobalRef pktpy_module(t_object* x)
{
    return ((t_pktpy*)x)->module;
}

// repl.c does not include the api, so set api.this() here.
static void* pktpy_repl_run_this(t_pktpy* x, const char* code, py_repl_sink* sink)
{
    ApiRun run;
    api_run_begin(&run, x, x->timeout);
    void* result = pktpy_repl_run((t_object*)x, code, sink);
    api_run_end(&run, true);    // the console shows the TimeoutError
    return result;
}

static void pktpy_assist(t_pktpy* x, void* b, long m, long a, char* s)
{
    static const char* outlets[] = {"expression value", "bang on error", "bang on success"};
    if (m == ASSIST_INLET) {
        snprintf(s, 256, "Python code, numbers for @call, or exec, eval, import, execfile, load, read, run");
    } else if (a >= 0 && a < 3) {
        snprintf(s, 256, "%s", outlets[a]);
    }
}

static bool pktpy_run_code(t_pktpy* x, const char* code, enum py_CompileMode mode);
static void pktpy_report_exc(py_StackRef p0);
static const char* pktpy_text(t_pktpy* x);
static bool pktpy_read_file(t_pktpy* x, t_symbol* s);
static long pktpy_editor_buttons(t_pktpy* x);
static void pktpy_on_editor(t_pktpy* x, long event, const char* text, const char* path);
static t_max_err pktpy_notify(t_pktpy* x, t_symbol* s, t_symbol* msg, void* sender, void* data);

// [preset] is storing: the @onpreset code answers with api.preset_store().
static void pktpy_preset(t_pktpy* x)
{
    if (x->onpreset == gensym("")) {
        return;
    }
    if (!systhread_ismainthread()) {
        object_error((t_object*)x, "preset: store from the main thread");
        return;
    }
    py_StackRef p0 = py_peek(0);
    bool prev = api_set_preset_storing(true);
    bool ok = pktpy_run_code(x, x->onpreset->s_name, EXEC_MODE);
    api_set_preset_storing(prev);
    if (!ok) {
        pktpy_report_exc(p0);
        pktpy_bang_failure(x);
    }
}

void ext_main(void* r)
{
    t_class* c = class_new("pktpy", (method)pktpy_new,
                           (method)pktpy_free, (long)sizeof(t_pktpy), 0L,
                           A_GIMME, 0);

    class_addmethod(c, (method)pktpy_bang,  "bang", 0);
    class_addmethod(c, (method)pktpy_int,   "int",   A_LONG, 0);
    class_addmethod(c, (method)pktpy_float, "float", A_FLOAT, 0);

    class_addmethod(c, (method)pktpy_import,     "import",     A_SYM,     0);
    class_addmethod(c, (method)pktpy_eval,       "eval",       A_GIMME,   0);
    class_addmethod(c, (method)pktpy_exec,       "exec",       A_GIMME,   0);
    class_addmethod(c, (method)pktpy_anything,   "list",       A_GIMME,   0);
    class_addmethod(c, (method)pktpy_anything,   "anything",   A_GIMME,   0);
    class_addmethod(c, (method)pktpy_execfile,   "execfile",   A_DEFSYM,  0);

    // code editor
    class_addmethod(c, (method)pktpy_read,       "read",       A_DEFSYM,  0);
    class_addmethod(c, (method)pktpy_dblclick,   "dblclick",   A_CANT,    0);
    class_addmethod(c, (method)pktpy_edclose,    "edclose",    A_CANT,    0);
    class_addmethod(c, (method)pktpy_edsave,     "edsave",     A_CANT,    0);
    class_addmethod(c, (method)pktpy_load,       "load",       A_DEFSYM,  0);
    class_addmethod(c, (method)pktpy_run,        "run",        A_NOTHING, 0);
    class_addmethod(c, (method)pktpy_okclose,    "okclose",    A_CANT,    0);
    class_addmethod(c, (method)pktpy_assist,     "assist",     A_CANT,    0);
    class_addmethod(c, (method)pktpy_notify,     "notify",     A_CANT,    0);
    class_addmethod(c, (method)pktpy_preset,     "preset",     0);

    // pktpy_repl interface: py_repl_abi.h
    class_addmethod(c, (method)pktpy_repl_abi,       "repl_abi",       A_CANT, 0);
    class_addmethod(c, (method)pktpy_repl_run_this,  "repl_run",       A_CANT, 0);
    class_addmethod(c, (method)pktpy_repl_complete,  "repl_complete",  A_CANT, 0);
    class_addmethod(c, (method)pktpy_repl_names,     "repl_names",     A_CANT, 0);
    class_addmethod(c, (method)pktpy_repl_interrupt, "repl_interrupt", A_CANT, 0);

    // attrs
    CLASS_ATTR_SYM(c,       "name", 0,  t_pktpy, name);
    CLASS_ATTR_LABEL(c,     "name", 0,  "patch-wide name");
    CLASS_ATTR_BASIC(c,     "name", 0);
    CLASS_ATTR_SAVE(c,      "name", 0);
    CLASS_ATTR_ACCESSORS(c, "name", pktpy_name_get, pktpy_name_set);

    CLASS_ATTR_SYM(c,       "namespace", 0, t_pktpy, ns);
    CLASS_ATTR_LABEL(c,     "namespace", 0, "share globals with objects of the same namespace");
    CLASS_ATTR_ACCESSORS(c, "namespace", NULL, pktpy_namespace_set);
    CLASS_ATTR_ALIAS(c,     "namespace", "ns");     // before SAVE, so that a patch stores one of them
    CLASS_ATTR_SAVE(c,      "namespace", 0);

    CLASS_ATTR_SYM(c,       "file", 0,  t_pktpy, file);
    CLASS_ATTR_LABEL(c,     "file", 0,  "file to read into the editor");
    CLASS_ATTR_SAVE(c,      "file", 0);
    CLASS_ATTR_ACCESSORS(c, "file", NULL, pktpy_file_set);

    CLASS_ATTR_SYM(c,       "call", 0,  t_pktpy, call);
    CLASS_ATTR_LABEL(c,     "call", 0,  "function to call with numbers");
    CLASS_ATTR_SAVE(c,      "call", 0);
    CLASS_ATTR_ACCESSORS(c, "call", NULL, pktpy_call_set);

    CLASS_ATTR_SYM(c,       "onpreset", 0, t_pktpy, onpreset);
    CLASS_ATTR_LABEL(c,     "onpreset", 0, "code to run when [preset] stores");
    CLASS_ATTR_SAVE(c,      "onpreset", 0);
    CLASS_ATTR_ACCESSORS(c, "onpreset", NULL, pktpy_onpreset_set);

    CLASS_ATTR_LONG(c,      "timeout", 0, t_pktpy, timeout);
    CLASS_ATTR_LABEL(c,     "timeout", 0, "stop code that runs longer (ms, 0 = never)");
    CLASS_ATTR_SAVE(c,      "timeout", 0);
    CLASS_ATTR_ACCESSORS(c, "timeout", NULL, pktpy_timeout_set);

    CLASS_ATTR_CHAR(c,      "debug", 0, t_pktpy, debug);
    CLASS_ATTR_STYLE_LABEL(c, "debug", 0, "onoff", "post trace messages");
    CLASS_ATTR_ACCESSORS(c, "debug", NULL, pktpy_debug_set);

    class_register(CLASS_BOX, c);
    pktpy_class = c;
}


void* pktpy_new(t_symbol* s, long argc, t_atom* argv)
{
    t_pktpy* x = (t_pktpy*)object_alloc(pktpy_class);

    if (x) {
        // text editor
        x->p_code = sysmem_newhandle(0);
        x->p_code_size = 0;
        x->p_code_editor = NULL;
        editor_init(&x->p_editor, x, (editor_handler)pktpy_on_editor);
        x->p_run_qelem = qelem_new(x, (method)pktpy_run);
        x->p_ran = false;
        x->p_code_filetype = FOUR_CHAR_CODE('TEXT');
        x->p_code_outtype = 0;
        x->p_code_filename[0] = 0;
        x->p_code_pathname[0] = 0;
        x->p_code_filepath = gensym("");
        x->p_autoload = 0;
        x->p_run_on_close = 1;

        // create outlet(s)
        x->p_outlet_right = bangout((t_object*)x);
        x->p_outlet_middle = bangout((t_object*)x);
        x->p_outlet_left = outlet_new(x, NULL);

        x->name = gensym("");
        x->onpreset = gensym("");
        x->call = gensym("");
        x->file = gensym("");
        x->timeout = 0;
        x->handle = NULL;
        x->module = NULL;
        x->ns = gensym("");
        x->created = false;

        // Otherwise object_post() and object_error() register x as "nobox", and
        // [preset] silently drops the state of such objects.
        object_register(CLASS_BOX, symbol_unique(), x);

        x->param0 = 7.0;
        x->param1 = 500.0;
        x->param2 = 250.0;

        attr_args_process(x, argc, argv);

        // pktpy_repl finds this object by @name; the first unnamed one is __main__
        if (x->name == gensym("") && !object_findregistered(gensym(PY_REPL_NAMESPACE), gensym("__main__"))) {
            x->name = gensym("__main__");
        }
        x->created = true;
        pktpy_init(x);
        x->module = modules_take(x->ns);
        pktpy_link(x);
        if (x->file != gensym("")) {
            pktpy_doread(x, x->file, 0, NULL);
        }
    }
    return (x);
}

void pktpy_free(t_pktpy* x) {
    editor_free(&x->p_editor);
    qelem_free(x->p_run_qelem);
    if (x->p_code_editor) {
        x->p_run_on_close = 0;  // jed may call edclose
        object_free(x->p_code_editor);
    }
    buffers_release(x);
    inlets_release(x);
    schedule_release(x);
    pktpy_unlink(x);
    modules_release(x->module);
    object_unregister(x);
    sysmem_freehandle(x->p_code);
}


/**
 * @brief Generic handler to output arbitrarily-typed pocketpy object as max object
 *
 * Outputs the value only; the caller bangs the success or error outlet.
 *
 * @param x pointer to object struct
 * @param retval pocketpy return value
 * @return t_max_err error code
 */
t_max_err pktpy_handle_output(t_pktpy* x, py_GlobalRef retval)
{
    if (retval == NULL) {
        object_error((t_object*)x, "cannot handle NULL value");
        return MAX_ERR_GENERIC;
    }

    if (py_isfloat(retval)) {
        return pktpy_handle_float_output(x, retval);
    }

    else if (py_isint(retval)) {
        return pktpy_handle_long_output(x, retval);
    }

    else if (py_isstr(retval)) {
        return pktpy_handle_string_output(x, retval);
    }

    else if(py_isbool(retval)) {
        return pktpy_handle_bool_output(x, retval);
    }

    else if(py_islist(retval)) {
        return pktpy_handle_list_output(x, retval);
    }

    else if(py_istuple(retval)) {
        return pktpy_handle_tuple_output(x, retval);
    }

    // else if (py_isdict(retval)) {
    //     return pktpy_handle_dict_output(x, retval);
    // }

    else if (py_isnone(retval)) {
        return MAX_ERR_NONE;  // a statement or side-effect call: nothing to output
    }

    else {
        object_warn((t_object*)x, "no Max form for a value of type %s; nothing output",
                    py_tpname(py_typeof(retval)));
        return MAX_ERR_NONE;
    }
}


/**
 * @brief Handler to output python float as max float
 *
 * @param x pointer to object struct
 * @param pfloat python float
 * @return t_max_err error code
 *
 */
t_max_err pktpy_handle_float_output(t_pktpy* x, py_GlobalRef pfloat)
{
    if (pfloat == NULL) {
        goto error;
    }

    if (py_checkfloat(pfloat)) {
        double float_result = py_tofloat(pfloat);
        outlet_float(x->p_outlet_left, float_result);
    }
    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_float_output failed");
    return MAX_ERR_GENERIC;
}


/**
 * @brief Handler to output python long as max int
 *
 * @param x pointer to object struct
 * @param plong python long
 * @return t_max_err error code
 */
t_max_err pktpy_handle_long_output(t_pktpy* x, py_GlobalRef plong)
{
    if (plong == NULL) {
        goto error;
    }

    if (py_checkint(plong)) {
        t_atom_long long_result = py_toint(plong);
        outlet_int(x->p_outlet_left, long_result);
    }

    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_long_output failed");
    return MAX_ERR_GENERIC;
}


/**
 * @brief Handler to output python string as max symbol
 *
 * @param x pointer to object struct
 * @param pstring python string
 * @return t_max_err error code
 */
t_max_err pktpy_handle_string_output(t_pktpy* x, py_GlobalRef pstring)
{
    if (pstring == NULL) {
        goto error;
    }

    if (py_checkstr(pstring)) {
        const char* unicode_result = py_tostr(pstring);
        if (unicode_result == NULL) {
            goto error;
        }
        outlet_anything(x->p_outlet_left, gensym(unicode_result), 0, NIL);
    }

    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_string_output failed");
    return MAX_ERR_GENERIC;
}


/**
 * @brief Handler to output python bool as max int
 *
 * @param x pointer to object struct
 * @param plong python bool
 * @return t_max_err error code
 */
t_max_err pktpy_handle_bool_output(t_pktpy* x, py_GlobalRef pbool)
{
    if (pbool == NULL) {
        goto error;
    }

    if (py_checkbool(pbool)) {
        bool bool_result = py_tobool(pbool);
        if (bool_result) {
            outlet_int(x->p_outlet_left, 1);
        } else {
            outlet_int(x->p_outlet_left, 0);
        }
    }

    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_bool_output failed");
    return MAX_ERR_GENERIC;
}


/**
 * @brief Output a python list or tuple as a max list
 *
 * @param x pointer to object struct
 * @param seq python list or tuple
 * @return t_max_err error code
 */
static t_max_err pktpy_handle_seq_output(t_pktpy* x, py_GlobalRef seq)
{
    int n = pktpy_seq_len(seq);
    if (n <= 0) {
        object_warn((t_object*)x, "empty list or tuple; nothing output");
        return MAX_ERR_NONE;
    }

    t_atom atoms_static[PY_MAX_ELEMS];
    t_atom* atoms = atoms_static;
    if (n > PY_MAX_ELEMS) {
        PKTPY_DEBUG(x, "dynamically increasing size of atom array to %d", n);
        atoms = atom_dynamic_start(atoms_static, PY_MAX_ELEMS, n);
    }

    int count = pktpy_seq_to_atoms(seq, atoms, n, gensym);
    PKTPY_DEBUG(x, "%d of %d items converted", count, n);
    outlet_list(x->p_outlet_left, NULL, count, atoms);

    if (atoms != atoms_static) {
        atom_dynamic_end(atoms_static, atoms);
    }
    return MAX_ERR_NONE;
}

t_max_err pktpy_handle_list_output(t_pktpy* x, py_GlobalRef plist)
{
    return pktpy_handle_seq_output(x, plist);
}

t_max_err pktpy_handle_tuple_output(t_pktpy* x, py_GlobalRef ptuple)
{
    return pktpy_handle_seq_output(x, ptuple);
}


/**
 * @brief Handler to output python dict as max list
 *
 * @param x pointer to object struct
 * @param pdict python dict
 * @return t_max_err error code
 */
// t_max_err pktpy_handle_dict_output(t_py* x, py_GlobalRef pdict)
// {
//     PyObject* pfun = NULL;
//     PyObject* pval = NULL;

//     if (pdict == NULL) {
//         goto error;
//     }

//     if (py_checkdict(pdict)) {

//         pfun = PyDict_GetItemString(x->p_globals, "out_dict");
//         if (pfun == NULL) {
//             py_error(x, "retrieving out_dict func from globals failed");
//             goto error;
//         }

//         pval = PyObject_CallFunctionObjArgs(pfun, pdict, NULL);
//         if (pval == NULL) {
//             py_error(x, "out_dict call failed to retrieve result");
//             goto error;
//         }

//         if (PyList_Check(pval)) {           // expecting a python list
//             py_handle_list_output(x, pval); // this decrefs pval
//             py_bang_success(x);
//             return MAX_ERR_NONE;
//         } else {
//             py_error(x, "expected list output got something else");
//             goto error;
//         }
//     }

// error:
//     object_error((t_object*)x, "pktpy_handle_dict_output failed");
//     py_bang_failure(x);
//     return MAX_ERR_GENERIC;
// }


// Print and clear a pending exception, and drop what the failed call left on
// the stack: py_raise asserts that no exception is pending.
static void pktpy_report_exc(py_StackRef p0)
{
    py_printexc();
    py_clearexc(p0);
}

// Run code in the module of x, with x as api.this().
static bool pktpy_run_code(t_pktpy* x, const char* code, enum py_CompileMode mode)
{
    ApiRun run;
    api_run_begin(&run, x, x->timeout);
    bool ok = py_exec(code, "<string>", mode, x->module);
    api_run_end(&run, ok);
    return ok;
}

// Whether code is one expression. Only compiles it, so nothing runs twice.
static bool pktpy_is_expression(const char* code)
{
    py_StackRef p0 = py_peek(0);
    bool ok = py_compile(code, "<string>", EVAL_MODE, false);
    if (!ok) {
        py_clearexc(p0);
    }
    return ok;
}

// After running code: report the exception, or output the value, and bang the result.
static t_max_err pktpy_finish(t_pktpy* x, bool ok, py_StackRef p0, bool output)
{
    if (!ok) {
        pktpy_report_exc(p0);
        pktpy_bang_failure(x);
        return MAX_ERR_GENERIC;
    }
    // Success means no exception. Only a failed conversion is an error.
    if (output && pktpy_handle_output(x, py_retval()) != MAX_ERR_NONE) {
        pktpy_bang_failure(x);
        return MAX_ERR_GENERIC;
    }
    pktpy_bang_success(x);
    return MAX_ERR_NONE;
}

// Run code, output its value if it is an expression, and bang the result.
static t_max_err pktpy_run_message(t_pktpy* x, const char* code, enum py_CompileMode mode)
{
    PKTPY_DEBUG(x, "%s %s", mode == EVAL_MODE ? "eval" : "exec", code);
    py_StackRef p0 = py_peek(0);
    bool ok = pktpy_run_code(x, code, mode);
    return pktpy_finish(x, ok, p0, mode == EVAL_MODE);
}

// Call the @call function with numbers.
static t_max_err pktpy_run_call(t_pktpy* x, long argc, t_atom* argv)
{
    PKTPY_DEBUG(x, "call %s with %ld numbers", x->call->s_name, argc);
    py_StackRef p0 = py_peek(0);
    ApiRun run;
    api_run_begin(&run, x, x->timeout);
    bool ok = pktpy_call_numbers(x->call->s_name, argc, argv, x->module);
    api_run_end(&run, ok);
    return pktpy_finish(x, ok, p0, true);
}

// exec and eval: run the arguments of message s.
static t_max_err pktpy_run_args(t_pktpy* x, t_symbol* s, long argc, t_atom* argv,
                                enum py_CompileMode mode)
{
    if (pktpy_defer_off_main(x, s, argc, argv)) {
        return MAX_ERR_NONE;
    }
    char* code = pktpy_atoms_to_code(argc, argv);
    if (code == NULL) {
        object_error((t_object*)x, "%s needs code, e.g. %s \"x = 1\"", s->s_name, s->s_name);
        pktpy_bang_failure(x);
        return MAX_ERR_GENERIC;
    }
    t_max_err err = pktpy_run_message(x, code, mode);
    py_free(code);
    return err;
}


/**
 * @brief Import a python module
 *
 * @param x pointer to object structure
 * @param s symbol of module to be imported
 * @return t_max_err error code
 */
t_max_err pktpy_import(t_pktpy* x, t_symbol* s)
{
    t_atom arg;
    atom_setsym(&arg, s);
    if (pktpy_defer_off_main(x, gensym("import"), 1, &arg)) {
        return MAX_ERR_NONE;
    }

    py_StackRef p0 = py_peek(0);
    if (s != gensym("")) {
        ApiRun run;
        api_run_begin(&run, x, x->timeout);
        int result = py_import(s->s_name);
        api_run_end(&run, result != -1);
        if (result == -1) {
            object_error((t_object*)x, "error importing '%s'", s->s_name);
            goto error;
        }

        if (result == 0) {
            object_error((t_object*)x, "module '%s' not found", s->s_name);
            goto error;
        }

        py_GlobalRef mod = py_retval();
        py_setdict(x->module, py_name(s->s_name), mod);

        pktpy_bang_success(x);
        PKTPY_DEBUG(x, "imported: %s", s->s_name);
    }
    return MAX_ERR_NONE;

error:
    pktpy_report_exc(p0);
    pktpy_bang_failure(x);
    return MAX_ERR_GENERIC;
}


/**
 * @brief Run the arguments as statements
 *
 * @param x pointer to object structure
 * @param s symbol
 * @param argc atom argument count
 * @param argv atom argument vector
 * @return t_max_err error code
 */
t_max_err pktpy_exec(t_pktpy* x, t_symbol* s, long argc, t_atom* argv)
{
    return pktpy_run_args(x, s, argc, argv, EXEC_MODE);
}


/**
 * @brief Evaluate the arguments as one expression and output its value
 *
 * @param x pointer to object structure
 * @param s symbol
 * @param argc atom argument count
 * @param argv atom argument vector
 * @return t_max_err error code
 */
t_max_err pktpy_eval(t_pktpy* x, t_symbol* s, long argc, t_atom* argv)
{
    return pktpy_run_args(x, s, argc, argv, EVAL_MODE);
}


/**
 * @brief Run a whole message as code: eval an expression, exec anything else
 *
 * @param x pointer to object structure
 * @param s first word, or "list" for a message that starts with a number
 * @param argc atom argument count
 * @param argv atom argument vector
 * @return t_max_err error code
 */
t_max_err pktpy_anything(t_pktpy* x, t_symbol* s, long argc, t_atom* argv)
{
    if (pktpy_defer_off_main(x, s, argc, argv)) {
        return MAX_ERR_NONE;
    }
    if (s == gensym("list") && x->call != gensym("") && pktpy_all_numbers(argc, argv)) {
        return pktpy_run_call(x, argc, argv);
    }
    t_atom* atoms = NULL;
    if (s != gensym("list") || argc == 0) {
        atoms = (t_atom*)sysmem_newptr((argc + 1) * sizeof(t_atom));
        if (atoms == NULL) {
            object_error((t_object*)x, "out of memory");
            pktpy_bang_failure(x);
            return MAX_ERR_OUT_OF_MEM;
        }
        atom_setsym(atoms, s);
        for (long i = 0; i < argc; i++) {
            atoms[i + 1] = argv[i];
        }
        argv = atoms;
        argc++;
    }

    t_max_err err = MAX_ERR_GENERIC;
    char* code = pktpy_atoms_to_code(argc, argv);
    if (code != NULL) {
        err = pktpy_run_message(x, code, pktpy_is_expression(code) ? EVAL_MODE : EXEC_MODE);
        py_free(code);
    } else {
        object_error((t_object*)x, "cannot convert the message to text");
        pktpy_bang_failure(x);
    }
    if (atoms) {
        sysmem_freeptr(atoms);
    }
    return err;
}


/**
 * @brief Read text file into code-editor.
 *
 * @param x pointer to object structure
 * @param s path to text file
 */
void pktpy_read(t_pktpy* x, t_symbol* s)
{
    defer((t_object*)x, (method)pktpy_doread, s, 0, NULL);
}

/**
 * @brief Read function callback
 *
 * @param x pointer to object structure
 * @param s symbol
 * @param argc atom argument count
 * @param argv atom argument vector
 */
void pktpy_doread(t_pktpy* x, t_symbol* s, long argc, t_atom* argv)
{
    pktpy_read_file(x, s);
}

// Read a file into the editor; "" asks for one. False if it was not read.
static bool pktpy_read_file(t_pktpy* x, t_symbol* s)
{
    t_filehandle fh;

    if (pktpy_locate_path_from_symbol(x, s) != MAX_ERR_NONE) {
        return false;
    }
    if (path_opensysfile(x->p_code_filename, x->p_code_path, &fh, READ_PERM) != MAX_ERR_NONE) {
        object_error((t_object*)x, "cannot read %s", x->p_code_filename);
        return false;
    }
    sysfile_readtextfile(fh, x->p_code, 0, TEXT_LB_UNIX | TEXT_NULL_TERMINATE);
    sysfile_close(fh);
    x->p_code_size = sysmem_handlesize(x->p_code);
    x->p_ran = false;
    editor_set_file(&x->p_editor, x->p_code_filename, x->p_code_path);
    editor_update(&x->p_editor, pktpy_editor_buttons(x), pktpy_text(x));
    return true;
}


/**
 * @brief Run python code stored in editor buffer
 *
 * @param x pointer to object structure
 */
void pktpy_run(t_pktpy* x)
{
    if (pktpy_defer_off_main(x, gensym("run"), 0, NULL)) {
        return;
    }
    py_StackRef p0 = py_peek(0);
    if (*pktpy_text(x) == '\0')
        // is empty string
        goto error;

    bool ok = pktpy_run_code(x, *x->p_code, EXEC_MODE);
    if(!ok) {
        goto error;
    }

    // success cleanup
    pktpy_bang_success(x);
    return;

error:
    pktpy_report_exc(p0);
    object_error((t_object*)x, "run x->p_code failed");
    pktpy_bang_failure(x);
}


/**
 * @brief Combo function of `pktpy_read <path> -> pktpy_execfile <path>`
 *
 * @param x pointer to object structure
 * @param s path as symbol
 */
void pktpy_load(t_pktpy* x, t_symbol* s)
{
    pktpy_read(x, s);
    pktpy_execfile(x, s);
}


/**
 * @brief Execute contents of a file (filename obtained from symbol) as python
 * code
 *
 * @param x pointer to object structure
 * @param s symbol
 * @return t_max_err error code
 */
t_max_err pktpy_execfile(t_pktpy* x, t_symbol* s)
{
    t_atom arg;
    atom_setsym(&arg, s);
    if (pktpy_defer_off_main(x, gensym("execfile"), 1, &arg)) {
        return MAX_ERR_NONE;
    }
    py_StackRef p0 = py_peek(0);
    t_max_err err;
    t_filehandle fh = NULL;
    t_handle p_code = sysmem_newhandle(0);
    int code_size = 0;

    if (s != gensym("")) {
        // set x->p_code_filepath
        err = pktpy_locate_path_from_symbol(x, s);
        if (err != MAX_ERR_NONE) {
            object_error((t_object*)x, "could not locate path from symbol");
            goto error;
        }
    }

    if (s == gensym("") || x->p_code_filepath == gensym("")) {
        object_error((t_object*)x, "could not set filepath");
        goto error;
    }

    // assume x->p_code_filepath has be been set without errors

    err = path_opensysfile(x->p_code_filename, x->p_code_path, &fh, READ_PERM);
    if (err != MAX_ERR_NONE) {
        object_error((t_object*)x, "can't open %s", s->s_name);
        goto error;
    }
    sysfile_readtextfile(fh, p_code, 0, TEXT_LB_UNIX | TEXT_NULL_TERMINATE);
    sysfile_close(fh);
    code_size = sysmem_handlesize(p_code);
    if (code_size == 0 || *p_code == NULL) {
        object_error((t_object*)x, "empty file: %s", s->s_name);
        goto error;
    }

    bool ok = pktpy_run_code(x, *p_code, EXEC_MODE);
    if(!ok) goto error;

    sysmem_freehandle(p_code);
    pktpy_bang_success(x);
    return MAX_ERR_NONE;

error:
    sysmem_freehandle(p_code);
    pktpy_report_exc(p0);
    pktpy_bang_failure(x);
    return MAX_ERR_GENERIC;
}


// The code in the editor buffer, "" if there is none.
static const char* pktpy_text(t_pktpy* x)
{
    return x->p_code_size > 0 && *x->p_code ? *x->p_code : "";
}

static void pktpy_set_text(t_pktpy* x, const char* text)
{
    long size = (long)strlen(text) + 1;
    if (strcmp(text, pktpy_text(x)) == 0) {
        return;
    }
    t_handle code = sysmem_newhandleclear(size);
    if (!code) {
        object_error((t_object*)x, "out of memory");
        return;
    }
    sysmem_copyptr(text, *code, size);
    sysmem_freehandle(x->p_code);
    x->p_code = code;
    x->p_code_size = size;
    x->p_ran = false;
}

static long pktpy_editor_buttons(t_pktpy* x)
{
    return EDITOR_LOAD | EDITOR_RUN | (x->p_editor.filename[0] ? EDITOR_SAVE | EDITOR_REVERT : EDITOR_SAVE_AS);
}

// Keep the text, and write it to the file it was read from, if any.
static void pktpy_save(t_pktpy* x, const char* text)
{
    pktpy_set_text(x, text);
    if (!x->p_editor.filename[0] || editor_write_file(&x->p_editor, pktpy_text(x)) == MAX_ERR_NONE) {
        editor_update(&x->p_editor, pktpy_editor_buttons(x), NULL);
    }
}

// Make the editor's file @file, and mark the patch as unsaved. Called for a file
// the user chose, not for `read`: a patch may read many files.
static void pktpy_keep_file(t_pktpy* x)
{
    char name[MAX_PATH_CHARS];
    char pathname[MAX_PATH_CHARS];
    short path;
    t_fourcc type = FOUR_CHAR_CODE('TEXT');
    t_fourcc outtype = 0;
    // The name alone if Max finds this file by it, so that the patch can be moved.
    strncpy_zero(name, x->p_editor.filename, MAX_PATH_CHARS);
    if (locatefile_extended(name, &path, &outtype, &type, 1) == 0 && path == x->p_editor.path) {
        strncpy_zero(pathname, x->p_editor.filename, MAX_PATH_CHARS);
    } else if (path_toabsolutesystempath(x->p_editor.path, x->p_editor.filename, name) != MAX_ERR_NONE
               // "/Volumes/<startup disk>/..." to "/..."
               || path_nameconform(name, pathname, PATH_STYLE_SLASH, PATH_TYPE_BOOT) != 0) {
        object_error((t_object*)x, "cannot set @file to %s", x->p_editor.filename);
        return;
    }
    if (x->file == gensym(pathname)) {
        return;
    }
    x->file = gensym(pathname);
    object_attr_touch((t_object*)x, gensym("file"));
    t_object* patcher = NULL;
    object_obex_lookup(x, gensym("#P"), &patcher);
    if (patcher) {
        jpatcher_set_dirty(patcher, 1);
    }
}

// Save text that has no file yet. The file becomes the editor's file.
static void pktpy_save_as(t_pktpy* x, const char* text, const char* pathname)
{
    char folder[MAX_PATH_CHARS];
    char unused[MAX_PATH_CHARS];
    short path;
    pktpy_set_text(x, text);
    // path_frompathname fails for a file that does not exist, so give it the folder.
    strncpy_zero(folder, pathname, MAX_PATH_CHARS);
    char* name = folder;
    for (char* p = folder; *p; p++) {
        if (*p == '/' || *p == '\\') {
            name = p + 1;
        }
    }
    if (name - folder > 1 && name[-2] != ':') {
        name[-1] = '\0';  // but keep the slash of "/" and "C:/"
    } else {
        *name = '\0';
    }
    const char* filename = pathname + (name - folder);
    if (path_frompathname(folder, &path, unused) != MAX_ERR_NONE) {
        object_error((t_object*)x, "cannot write %s", pathname);
        return;
    }
    editor_set_file(&x->p_editor, filename, path);
    if (editor_write_file(&x->p_editor, pktpy_text(x)) != MAX_ERR_NONE) {
        editor_set_file(&x->p_editor, "", 0);
        return;
    }
    pktpy_keep_file(x);
    editor_update(&x->p_editor, pktpy_editor_buttons(x), NULL);
}

// Read the editor's file again.
static void pktpy_revert(t_pktpy* x)
{
    t_filehandle fh;
    if (path_opensysfile(x->p_editor.filename, x->p_editor.path, &fh, READ_PERM) != MAX_ERR_NONE) {
        object_error((t_object*)x, "cannot read %s", x->p_editor.filename);
        return;
    }
    sysfile_readtextfile(fh, x->p_code, 0, TEXT_LB_UNIX | TEXT_NULL_TERMINATE);
    sysfile_close(fh);
    x->p_code_size = sysmem_handlesize(x->p_code);
    x->p_ran = false;
    editor_update(&x->p_editor, pktpy_editor_buttons(x), pktpy_text(x));
}

static void pktpy_on_editor(t_pktpy* x, long event, const char* text, const char* path)
{
    switch (event) {
    case EDITOR_SAVE:
        pktpy_save(x, text);
        break;
    case EDITOR_SAVE_AS:
        pktpy_save_as(x, text, path);
        break;
    case EDITOR_LOAD:
        if (pktpy_read_file(x, gensym(""))) {
            pktpy_keep_file(x);
        }
        break;
    case EDITOR_REVERT:
        pktpy_revert(x);
        break;
    case EDITOR_RUN:
        pktpy_set_text(x, text);
        x->p_ran = true;
        pktpy_run(x);
        break;
    case EDITOR_EVAL:
        pktpy_run_message(x, text, EVAL_MODE);
        break;
    case EDITOR_EXEC:
        pktpy_run_message(x, text, EXEC_MODE);
        break;
    case EDITOR_CLOSE:
        pktpy_set_text(x, text);
        // Python must not run while the window is being freed.
        if (x->p_run_on_close && !x->p_ran && *pktpy_text(x)) {
            qelem_set(x->p_run_qelem);
        }
        break;
    }
}

static t_max_err pktpy_notify(t_pktpy* x, t_symbol* s, t_symbol* msg, void* sender, void* data)
{
    if (editor_notify(&x->p_editor, msg, sender, data)) {
        return MAX_ERR_NONE;
    }
    return buffers_notify(x, s, msg, sender, data);
}


/**
 * @brief Event of double-clicking on external object launches code-editor UI
 *
 * @param x pointer to object structure
 *
 */
void pktpy_dblclick(t_pktpy* x)
{
    if (x->p_code_editor) {
        object_attr_setchar(x->p_code_editor, gensym("visible"), 1);
        return;
    }
    if (!x->p_editor.patcher) {
        x->p_ran = false;
    }
    const char* title = x->p_editor.filename[0] ? x->p_editor.filename : "pktpy";
    if (editor_open(&x->p_editor, title, pktpy_editor_buttons(x), pktpy_text(x))) {
        return;
    }
    x->p_code_editor = object_new(CLASS_NOBOX, gensym("jed"), x, 0);
    object_method(x->p_code_editor, gensym("settext"), pktpy_text(x), gensym("utf-8"));
    object_attr_setchar(x->p_code_editor, gensym("scratch"), 1);
    object_attr_setsym(x->p_code_editor, gensym("title"), gensym("py-editor"));
}


/**
 * @brief Event function to preserve text in buffer after editor is closed
 *
 * @param x pointer to object structure
 * @param text text to be saved to buffer
 * @param size size of text to be saved to buffer
 */
void pktpy_edclose(t_pktpy* x, char** text, long size)
{
    x->p_code_editor = NULL;
    pktpy_set_text(x, *text);
    if (x->p_run_on_close && size > 1) {
        pktpy_run(x);
    }
}


/**
 * @brief Cnfigures behavior of system responding to editor window close
 *
 * @param x       pointer to object structure
 * @param s       custom save text (optional)
 * @param result  set values [0-4] to adjust what happens
 *                     how the system responds when the editor
 *                     window is closed.
 */
void pktpy_okclose(t_pktpy* x, char* s, short* result)
{
    // see: https://cycling74.com/forums/text-editor-without-dirty-bit
    PKTPY_DEBUG(x, "okclose: called -- run-on-close: %d", x->p_run_on_close);
    *result = 3; // don't put up a dialog
    // const char *string = "custom save text";
    // memcpy(s, string, strlen(string)+1);
}


/**
 * @brief Save from the fallback editor
 *
 * @param x pointer to object structure
 * @param text text to be saved
 * @param size size of text to be saved
 * @return t_max_err error code
 */
t_max_err pktpy_edsave(t_pktpy* x, char** text, long size)
{
    pktpy_save(x, *text);
    return MAX_ERR_NONE;
}


// A number alone: for the @call function, or ignored without one.
static void pktpy_number(t_pktpy* x, t_symbol* s, t_atom* number)
{
    if (x->call != gensym("") && !pktpy_defer_off_main(x, s, 1, number)) {
        pktpy_run_call(x, 1, number);
    }
}

void pktpy_int(t_pktpy* x, t_atom_long n)
{
    t_atom a;
    atom_setlong(&a, n);
    pktpy_number(x, gensym("int"), &a);
}

void pktpy_float(t_pktpy* x, double f)
{
    t_atom a;
    atom_setfloat(&a, f);
    pktpy_number(x, gensym("float"), &a);
}


/*--------------------------------------------------------------------------*/
/* Side-effects */


/**
 * @brief Output bang from left outlet.
 *
 * @param x pointer to object struct.
 */
void pktpy_bang(t_pktpy* x) {
    if (pktpy_defer_off_main(x, gensym("bang"), 0, NULL)) {
        return;
    }
    t_max_err result = demo();

    outlet_bang(x->p_outlet_left);
}

/**
 * @brief Output bang from right outlet.
 *
 * @param x pointer to object struct.
 */
void pktpy_bang_success(t_pktpy* x) { outlet_bang(x->p_outlet_right); }

/**
 * @brief Output bang from middle outlet.
 *
 * @param x pointer to object struct.
 */
void pktpy_bang_failure(t_pktpy* x) { outlet_bang(x->p_outlet_middle); }



// ---- attr setting / getting



t_max_err pktpy_name_get(t_pktpy *x, t_object *attr, long *argc, t_atom **argv)
{
    char alloc;

    if (argc && argv) {
        if (atom_alloc(argc, argv, &alloc)) {
            return MAX_ERR_OUT_OF_MEM;
        }
        atom_setsym(*argv, x->name);
    }
    return MAX_ERR_NONE;
}

t_max_err pktpy_name_set(t_pktpy *x, t_object *attr, long argc, t_atom *argv)
{
    if (argc && argv && !pktpy_attr_assignment(x, attr, argc, argv)) {
        x->name = atom_getsym(argv);
        if (x->created) {
            pktpy_link(x);
        }
    }
    return MAX_ERR_NONE;
}


/**
 * @brief Searches the Max filesystem context for a file given by a symbol
 *
 * @param x pointer to object struct
 * @param s symbol to be searched
 * @return t_max_err
 *
 * If successful, this function will set `x->p_code_filepath` with
 * the Max readable path of the found file.
 */
t_max_err pktpy_locate_path_from_symbol(t_pktpy* x, t_symbol* s)
{
    t_max_err ret = MAX_ERR_NONE;

    if (s == gensym("")) {
        x->p_code_filename[0] = 0;

        if (open_dialog(x->p_code_filename, &x->p_code_path,
                        &x->p_code_outtype, &x->p_code_filetype, 1))
            /* non-zero: cancelled */
            ret = MAX_ERR_GENERIC;
        goto finally;

    } else {

        strncpy_zero(x->p_code_filename, s->s_name, MAX_PATH_CHARS);

        if (locatefile_extended(x->p_code_filename, &x->p_code_path,
                                &x->p_code_outtype, &x->p_code_filetype, 1)) {
            // nozero: not found
            object_error((t_object*)x, "can't find file %s", s->s_name);
            ret = MAX_ERR_GENERIC;
            goto finally;
        } else {
            x->p_code_pathname[0] = 0;
            ret = path_toabsolutesystempath(x->p_code_path, x->p_code_filename,
                                            x->p_code_pathname);
            if (ret != MAX_ERR_NONE) {
                object_error((t_object*)x, "can't convert %s to absolutepath", s->s_name);
                goto finally;
            }
        }

        // success: set attribute from pathname symbol
        x->p_code_filepath = gensym(x->p_code_pathname);
        assert(ret == MAX_ERR_NONE);
    }

finally:
    return ret;
}


