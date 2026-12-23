// pktpy.c

// ----------------------------------------------------------------------------
// includes

#include "pktpy.h"

#include "pktpy_api.h"
#include "repl.h"
#include "convert.h"

// ----------------------------------------------------------------------------
// globals

t_class* pktpy_class = NULL; // global pointer to object class

#define PKTPY_DEBUG(x, ...) \
    do { if ((x)->debug) object_post((t_object*)(x), __VA_ARGS__); } while (0)

// ----------------------------------------------------------------------------
// datastructure

struct t_pktpy {
    t_object ob;
    t_symbol* name;             /// name of external instance
    t_bool registered;          /// registered under name, for pktpy_repl
    char debug;                 /// post trace messages (@debug)
    t_symbol* onpreset;         /// code to run when [preset] stores (@onpreset)

    // params
    float param0;               /// param-0
    float param1;               /// param-1
    float param2;               /// param-2

    // text editor attrs
    t_object* p_code_editor;    /// code editor object
    char** p_code;              /// handle to code buffer for code editor
    long p_code_size;           /// length of code buffer
    t_fourcc p_code_filetype;   /// filetype four char code of 'TEXT'
    t_fourcc p_code_outtype;    /// savetype four char code of 'TEXT'
    char p_code_filename[MAX_PATH_CHARS]; /// file name field
    char p_code_pathname[MAX_PATH_CHARS]; /// file path field
    short p_code_path;          /// short code for max file system
    long p_run_on_save;         /// evaluate/run code in editor on save
    long p_run_on_close;        /// evaluate/run code in editor on close

    t_symbol* p_code_filepath;  /// default python filepath to load into
                                /// the code editor and 'globals' namespace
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

// Register x under its name or a unique one, replacing an earlier registration.
// Otherwise object_post() and object_error() register it as "nobox", and
// [preset] silently drops the state of such objects.
static void pktpy_register(t_pktpy* x)
{
    if (x->registered) {
        object_unregister(x);
        x->registered = 0;
    }
    object_register(CLASS_BOX, x->name != gensym("") ? x->name : symbol_unique(), x);
    x->registered = 1;
}

// The pocketpy VM is process-wide and cannot be re-created after py_finalize,
// so it is set up once, shared by all instances, and finalized at Max quit.
static void pktpy_quit(void* arg)
{
    if (workers_quit()) {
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

    // Bind native `int_add` as a global variable
    py_Ref r0 = py_getreg(0);
    py_newnativefunc(r0, int_add);
    py_setglobal(py_name("add"), r0);

    // bind native module 'api'
    g_pktpy_outlet = pktpy_outlet;
    api_module_initialize("pktpy");
}

// repl.c does not include the api, so set api.this() here.
static void* pktpy_repl_run_this(t_pktpy* x, const char* code, py_repl_sink* sink)
{
    void* prev = api_set_this(x);
    void* result = pktpy_repl_run((t_object*)x, code, sink);
    api_set_this(prev);
    return result;
}

static void pktpy_assist(t_pktpy* x, void* b, long m, long a, char* s)
{
    static const char* outlets[] = {"eval result", "bang on error", "bang on success"};
    if (m == ASSIST_INLET) {
        snprintf(s, 256, "exec, eval, import, execfile, load, read, run");
    } else if (a >= 0 && a < 3) {
        snprintf(s, 256, "%s", outlets[a]);
    }
}

static bool pktpy_run_code(t_pktpy* x, const char* code, enum py_CompileMode mode);
static void pktpy_report_exc(py_StackRef p0);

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
    class_addmethod(c, (method)pktpy_float, "float", A_FLOAT, 0);

    class_addmethod(c, (method)pktpy_import,     "import",     A_SYM,     0);
    class_addmethod(c, (method)pktpy_eval,       "eval",       A_GIMME,   0);
    class_addmethod(c, (method)pktpy_exec,       "exec",       A_GIMME,   0);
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
    class_addmethod(c, (method)buffers_notify,   "notify",     A_CANT,    0);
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

    CLASS_ATTR_SYM(c,       "onpreset", 0, t_pktpy, onpreset);
    CLASS_ATTR_LABEL(c,     "onpreset", 0, "code to run when [preset] stores");
    CLASS_ATTR_SAVE(c,      "onpreset", 0);

    CLASS_ATTR_CHAR(c,      "debug", 0, t_pktpy, debug);
    CLASS_ATTR_STYLE_LABEL(c, "debug", 0, "onoff", "post trace messages");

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
        x->p_code_filetype = FOUR_CHAR_CODE('TEXT');
        x->p_code_outtype = 0;
        x->p_code_filename[0] = 0;
        x->p_code_pathname[0] = 0;
        x->p_code_filepath = gensym("");
        x->p_autoload = 0;
        x->p_run_on_save = 0;
        x->p_run_on_close = 1;

        // create outlet(s)
        x->p_outlet_right = bangout((t_object*)x);
        x->p_outlet_middle = bangout((t_object*)x);
        x->p_outlet_left = outlet_new(x, NULL);

        x->name = gensym("");
        x->onpreset = gensym("");
        pktpy_register(x);

        x->param0 = 7.0;
        x->param1 = 500.0;
        x->param2 = 250.0;

        attr_args_process(x, argc, argv);

        // pktpy_repl finds this object by @name; the first unnamed one is __main__
        if (x->name == gensym("") && !object_findregistered(CLASS_BOX, gensym("__main__"))) {
            x->name = gensym("__main__");
        }
        pktpy_register(x);

        pktpy_init(x);

    }
    return (x);
}

void pktpy_free(t_pktpy* x) {
    buffers_release(x);
    inlets_release(x);
    schedule_release(x);
    if (x->registered) {
        object_unregister(x);
    }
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

// Run code in __main__, with x as api.this().
static bool pktpy_run_code(t_pktpy* x, const char* code, enum py_CompileMode mode)
{
    void* prev = api_set_this(x);
    bool ok = py_exec(code, "<string>", mode, NULL);
    api_set_this(prev);
    return ok;
}

// The code argument of exec and eval: one symbol. NULL, after posting why, if
// there is none; quote code that has spaces, so Max keeps it one symbol.
static const char* pktpy_code_arg(t_pktpy* x, t_symbol* s, long argc, t_atom* argv)
{
    if (argc < 1 || atom_gettype(argv) != A_SYM) {
        object_error((t_object*)x, "%s needs code as one symbol, e.g. %s \"x = 1\"",
                     s->s_name, s->s_name);
        return NULL;
    }
    if (argc > 1) {
        object_warn((t_object*)x, "%s: only the first atom is run; quote the code", s->s_name);
    }
    return atom_getsym(argv)->s_name;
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
        void* prev = api_set_this(x);
        int result = py_import(s->s_name);
        api_set_this(prev);
        if (result == -1) {
            object_error((t_object*)x, "error importing '%s'", s->s_name);
            goto error;
        }

        if (result == 0) {
            object_error((t_object*)x, "module '%s' not found", s->s_name);
            goto error;
        }

        py_GlobalRef mod = py_retval();
        py_setglobal(py_name(s->s_name), mod);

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
 * @brief Execute a max symbol as one to many lines of pktpy code
 *
 * @param x pointer to object structure
 * @param s symbol
 * @param argc atom argument count
 * @param argv atom argument vector
 * @return t_max_err error code
 */
t_max_err pktpy_exec(t_pktpy* x, t_symbol* s, long argc, t_atom* argv)
{
    if (pktpy_defer_off_main(x, s, argc, argv)) {
        return MAX_ERR_NONE;
    }
    py_StackRef p0 = py_peek(0);
    const char* py_argv = pktpy_code_arg(x, s, argc, argv);
    if (py_argv == NULL) {
        goto error;
    }

    bool ok = pktpy_run_code(x, py_argv, EXEC_MODE);
    if(!ok) goto error;

    pktpy_bang_success(x);
    PKTPY_DEBUG(x, "exec %s", py_argv);
    return MAX_ERR_NONE;

error:
    pktpy_report_exc(p0);
    pktpy_bang_failure(x);
    return MAX_ERR_GENERIC;
}


/**
 * @brief Evaluate a max symbol as a python expression
 *
 * @param x pointer to object structure
 * @param s symbol of object to be evaluated
 * @param argc atom argument count
 * @param argv atom argument vector
 * @return t_max_err error code
 */
t_max_err pktpy_eval(t_pktpy* x, t_symbol* s, long argc, t_atom* argv)
{
    if (pktpy_defer_off_main(x, s, argc, argv)) {
        return MAX_ERR_NONE;
    }
    py_StackRef p0 = py_peek(0);
    const char* py_argv = pktpy_code_arg(x, s, argc, argv);
    if (py_argv == NULL) {
        pktpy_bang_failure(x);
        return MAX_ERR_GENERIC;
    }
    PKTPY_DEBUG(x, "%s %s", s->s_name, py_argv);

    bool ok = pktpy_run_code(x, py_argv, EVAL_MODE);

    if (ok) {
        // Success means no exception. Only a failed conversion is an error.
        if (pktpy_handle_output(x, py_retval()) != MAX_ERR_NONE) {
            pktpy_bang_failure(x);
            return MAX_ERR_GENERIC;
        }
        pktpy_bang_success(x);
        return MAX_ERR_NONE;
    } else {
        pktpy_report_exc(p0);
        pktpy_bang_failure(x);
        return MAX_ERR_GENERIC;
    }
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
    t_max_err err;
    t_filehandle fh;

    pktpy_locate_path_from_symbol(x, s);
    err = path_opensysfile(x->p_code_filename, x->p_code_path, &fh, READ_PERM);
    if (!err) {
        sysfile_readtextfile(fh, x->p_code, 0,
                             TEXT_LB_UNIX | TEXT_NULL_TERMINATE);
        sysfile_close(fh);
        x->p_code_size = sysmem_handlesize(x->p_code);
    }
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
    if ((*(x->p_code) != NULL) && (*(x->p_code)[0] == '\0'))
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


/**
 * @brief Event of double-clicking on external object launches code-editor UI
 *
 * @param x pointer to object structure
 *
 */
void pktpy_dblclick(t_pktpy* x)
{
    if (x->p_code_editor)
        object_attr_setchar(x->p_code_editor, gensym("visible"), 1);
    else {
        x->p_code_editor = object_new(CLASS_NOBOX, gensym("jed"), x, 0);
        object_method(x->p_code_editor, gensym("settext"), *x->p_code, gensym("utf-8"));
        object_attr_setchar(x->p_code_editor, gensym("scratch"), 1);
        object_attr_setsym(x->p_code_editor, gensym("title"), gensym("py-editor"));
    }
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
    if (x->p_code)
        sysmem_freehandle(x->p_code);

    x->p_code = sysmem_newhandleclear(size + 1);
    sysmem_copyptr((char*)*text, *x->p_code, size);
    x->p_code_size = size + 1;
    x->p_code_editor = NULL;
    if (x->p_run_on_close && x->p_code_size > 2) {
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
 * @brief Provides run-code-on-save functionality to code-editor
 *
 * @param x pointer to object structure
 * @param text text to be run and saved
 * @param size size of text to be run and saved
 * @return t_max_err error code
 */
t_max_err pktpy_edsave(t_pktpy* x, char** text, long size)
{
    if (x->p_run_on_save) {

        PKTPY_DEBUG(x, "run-on-save activated");
        py_StackRef p0 = py_peek(0);

        bool ok = pktpy_run_code(x, *text, EXEC_MODE);
        if(!ok) {
            pktpy_report_exc(p0);
            goto error;
        }
    }
    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "py_edsave with execution failed");
    return MAX_ERR_GENERIC;
}




void pktpy_float(t_pktpy *x, double f)
{
    PKTPY_DEBUG(x, "float: %f", f);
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
    if (argc && argv) {
        x->name = atom_getsym(argv);
        if (x->registered) {
            pktpy_register(x);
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


