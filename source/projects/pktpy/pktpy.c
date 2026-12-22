// pktpy.c

// ----------------------------------------------------------------------------
// includes

#include "pktpy.h"

#include "pktpy_api.h"
#include "repl.h"

// ----------------------------------------------------------------------------
// globals

t_class* pktpy_class = NULL; // global pointer to object class

// ----------------------------------------------------------------------------
// datastructure

struct t_pktpy {
    t_object ob;
    t_symbol* name;             /// name of external instance
    t_bool registered;          /// registered under name, for pktpy_repl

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

// pocketpy's builtin exit() calls C exit(), which would quit Max.
static bool pktpy_exit(int argc, py_Ref argv)
{
    if (argc > 1) {
        return TypeError("exit() takes at most 1 argument");
    }
    int code = 0;
    if (argc == 1) {
        PY_CHECK_ARG_TYPE(0, tp_int);
        code = (int)py_toint(py_arg(0));
    }
    return py_exception(tp_SystemExit, "%d", code);
}

// Register x under its name, replacing an earlier registration.
static void pktpy_register(t_pktpy* x)
{
    if (x->registered) {
        object_unregister(x);
        x->registered = 0;
    }
    if (x->name != gensym("")) {
        object_register(CLASS_BOX, x->name, x);
        x->registered = 1;
    }
}

// The pocketpy VM is process-wide and cannot be re-created after py_finalize,
// so it is set up once, shared by all instances, and finalized at Max quit.
static void pktpy_quit(void* arg)
{
    py_finalize();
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
    api_module_initialize();

    // replace builtins.exit: SystemExit instead of quitting Max
    py_bindfunc(py_getmodule("builtins"), "exit", pktpy_exit);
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

    // pktpy_repl interface: py_repl_abi.h
    class_addmethod(c, (method)pktpy_repl_abi,       "repl_abi",       A_CANT, 0);
    class_addmethod(c, (method)pktpy_repl_run,       "repl_run",       A_CANT, 0);
    class_addmethod(c, (method)pktpy_repl_complete,  "repl_complete",  A_CANT, 0);
    class_addmethod(c, (method)pktpy_repl_names,     "repl_names",     A_CANT, 0);
    class_addmethod(c, (method)pktpy_repl_interrupt, "repl_interrupt", A_CANT, 0);

    // attrs
    CLASS_ATTR_LABEL(c,     "name", 0,  "patch-wide name");
    CLASS_ATTR_SYM(c,       "name", 0,  t_pktpy, name);
    CLASS_ATTR_BASIC(c,     "name", 0);
    CLASS_ATTR_SAVE(c,      "name", 0);
    CLASS_ATTR_ACCESSORS(c, "name", pktpy_name_get, pktpy_name_set);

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

        x->param0 = 7.0;
        x->param1 = 500.0;
        x->param2 = 250.0;

        attr_args_process(x, argc, argv);

        // pktpy_repl finds this object by @name; the first unnamed one is __main__
        if (x->name == gensym("") && !object_findregistered(CLASS_BOX, gensym("__main__"))) {
            x->name = gensym("__main__");
        }
        pktpy_register(x);

        post("x->param0: %f", x->param0);
        post("x->param1: %f", x->param1);
        post("x->param2: %f", x->param2);

        post("x->name: %s", x->name->s_name);

        pktpy_init(x);

    }
    return (x);
}

void pktpy_free(t_pktpy* x) {
    if (x->registered) {
        object_unregister(x);
    }
}


/**
 * @brief Generic handler to output arbitrarily-typed pocketpy object as max object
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
        object_error((t_object*)x, "cannot handle a None type value");
        return MAX_ERR_GENERIC;
    }

    else {
        object_error((t_object*)x, "cannot handle his type of value");
        return MAX_ERR_GENERIC;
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
        pktpy_bang_success(x);
    }
    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_float_output failed");
    pktpy_bang_failure(x);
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
        long long_result = py_toint(plong);
        outlet_int(x->p_outlet_left, long_result);
        pktpy_bang_success(x);
    }

    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_long_output failed");
    pktpy_bang_failure(x);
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
        pktpy_bang_success(x);
    }

    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_string_output failed");
    pktpy_bang_failure(x);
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
        pktpy_bang_success(x);
    }

    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_bool_output failed");
    pktpy_bang_failure(x);
    return MAX_ERR_GENERIC;
}


/**
 * @brief Handler to output python list as max list
 *
 * @param x pointer to object struct
 * @param plist python list
 * @return t_max_err error code
 */
t_max_err pktpy_handle_list_output(t_pktpy* x, py_GlobalRef plist)
{
    if (plist == NULL) {
        goto error;
    }

    if (py_checklist(plist)) {
        int i = 0;

        t_atom atoms_static[PY_MAX_ELEMS];
        t_atom* atoms = NULL;
        int is_dynamic = 0;

        int seq_size = py_list_len(plist);
        object_post((t_object*)x, "seq_size: %d", seq_size);

        if (seq_size == 0) {
            object_error((t_object*)x, "cannot convert py list of length 0 to atoms");
            goto error;
        }

        if (seq_size > PY_MAX_ELEMS) {
            object_post((t_object*)x, "dynamically increasing size of atom array");
            atoms = atom_dynamic_start(atoms_static, PY_MAX_ELEMS, seq_size + 1);
            is_dynamic = 1;

        } else {
            atoms = atoms_static;
        }

        bool ok = py_iter(plist);
        if (!ok) {
            goto error;
        }

        // use register here
        py_GlobalRef iter = py_retval();
        py_setreg(0, iter);

        while (true) {
            int res = py_next(py_getreg(0));
            if (res == ITER_FAILURE) {
                object_error((t_object*)x, "pktpy_handle_list_output iter failed");
                goto error;
            }

            if (res == ITER_STOP)
                break;

            py_GlobalRef item = py_retval();

            if (py_isint(item)) {
                long long_item = py_toint(item);
                atom_setlong(atoms + i, long_item);
                object_post((t_object*)x, "%d long: %ld\n", i, long_item);
                i++;
            }

            if (py_isfloat(item)) {
                double float_item = py_isfloat(item);
                atom_setfloat(atoms + i, float_item);
                object_post((t_object*)x, "%d float: %f\n", i, float_item);
                i++;
            }

            if (py_isstr(item)) {
                const char* unicode_item = py_tostr(item);
                if (unicode_item == NULL) {
                    goto error;
                }
                atom_setsym(atoms + i, gensym(unicode_item));
                object_post((t_object*)x, "%d unicode: %s\n", i, unicode_item);
                i++;
            }
        }

        outlet_list(x->p_outlet_left, NULL, i, atoms);
        pktpy_bang_success(x);
        object_post((t_object*)x, "end iter op: %d", i);

        if (is_dynamic) {
            object_post((t_object*)x, "restoring to static atom array");
            atom_dynamic_end(atoms_static, atoms);
        }
    }

    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_list_output failed");
    pktpy_bang_failure(x);
    return MAX_ERR_GENERIC;
}


/**
 * @brief Handler to output python tuple as max list
 *
 * @param x pointer to object struct
 * @param ptuple python tuple
 * @return t_max_err error code
 */
t_max_err pktpy_handle_tuple_output(t_pktpy* x, py_GlobalRef ptuple)
{
    if (ptuple == NULL) {
        goto error;
    }

    if (py_checktuple(ptuple)) {
        int i = 0;

        t_atom atoms_static[PY_MAX_ELEMS];
        t_atom* atoms = NULL;
        int is_dynamic = 0;

        int seq_size = py_tuple_len(ptuple);
        object_post((t_object*)x, "seq_size: %d", seq_size);

        if (seq_size == 0) {
            object_error((t_object*)x, "cannot convert py tuple of length 0 to atoms");
            goto error;
        }

        if (seq_size > PY_MAX_ELEMS) {
            object_post((t_object*)x, "dynamically increasing size of atom array");
            atoms = atom_dynamic_start(atoms_static, PY_MAX_ELEMS, seq_size + 1);
            is_dynamic = 1;

        } else {
            atoms = atoms_static;
        }

        bool ok = py_iter(ptuple);
        if (!ok) {
            goto error;
        }

        // use register here
        py_GlobalRef iter = py_retval();
        py_setreg(0, iter);

        while (true) {
            int res = py_next(py_getreg(0));
            if (res == ITER_FAILURE) {
                object_error((t_object*)x, "pktpy_handle_tuple_output iter failed");
                goto error;
            }

            if (res == ITER_STOP)
                break;

            py_GlobalRef item = py_retval();

            if (py_isint(item)) {
                long long_item = py_toint(item);
                atom_setlong(atoms + i, long_item);
                object_post((t_object*)x, "%d long: %ld\n", i, long_item);
                i++;
            }

            if (py_isfloat(item)) {
                double float_item = py_isfloat(item);
                atom_setfloat(atoms + i, float_item);
                object_post((t_object*)x, "%d float: %f\n", i, float_item);
                i++;
            }

            if (py_isstr(item)) {
                const char* unicode_item = py_tostr(item);
                if (unicode_item == NULL) {
                    goto error;
                }
                atom_setsym(atoms + i, gensym(unicode_item));
                object_post((t_object*)x, "%d unicode: %s\n", i, unicode_item);
                i++;
            }
        }

        outlet_list(x->p_outlet_left, NULL, i, atoms);
        pktpy_bang_success(x);
        object_post((t_object*)x, "end iter op: %d", i);

        if (is_dynamic) {
            object_post((t_object*)x, "restoring to static atom array");
            atom_dynamic_end(atoms_static, atoms);
        }
    }

    return MAX_ERR_NONE;

error:
    object_error((t_object*)x, "pktpy_handle_tuple_output failed");
    pktpy_bang_failure(x);
    return MAX_ERR_GENERIC;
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

    if (s != gensym("")) {
        int result = py_import(s->s_name);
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
        object_post((t_object*)x, "imported: %s", s->s_name);
    }
    return MAX_ERR_NONE;

error:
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
    const char* py_argv = NULL;

    py_argv = atom_getsym(argv)->s_name;
    if (py_argv == NULL) {
        goto error;
    }

    bool ok = py_exec(py_argv, "<string>", EXEC_MODE, NULL);
    if(!ok) goto error;

    pktpy_bang_success(x);
    object_post((t_object*)x, "exec %s", py_argv);
    return MAX_ERR_NONE;

error:
    py_printexc();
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
    char* py_argv = atom_getsym(argv)->s_name;
    object_post((t_object*)x, "%s %s", s->s_name, py_argv);

    bool ok = py_eval(py_argv, NULL);

    if (ok) {
        py_GlobalRef retval = py_retval();
        pktpy_handle_output(x, retval);
        pktpy_bang_success(x);
        return MAX_ERR_NONE;
    } else {
        py_printexc();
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
    if ((*(x->p_code) != NULL) && (*(x->p_code)[0] == '\0'))
        // is empty string
        goto error;

    bool ok = py_exec(*x->p_code, "<string>", EXEC_MODE, NULL);
    if(!ok) {
        goto error;
    }

    // success cleanup
    pktpy_bang_success(x);
    return;

error:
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
    if (err == MAX_ERR_NONE) {
        sysfile_readtextfile(fh, p_code, 0, TEXT_LB_UNIX | TEXT_NULL_TERMINATE);
        sysfile_close(fh);
        code_size = sysmem_handlesize(p_code);
    }

    bool ok = py_exec(*p_code, "<string>", EXEC_MODE, NULL);
    if(!ok) goto error;

    // success cleanup
    pktpy_bang_success(x);
    return MAX_ERR_NONE;

error:
    py_printexc();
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
    object_post((t_object*)x, "okclose: called -- run-on-close: %d", x->p_run_on_close);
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

        object_post((t_object*)x, "run-on-save activated");

        bool ok = py_exec(*text, "<string>", EXEC_MODE, NULL);
        if(!ok) {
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
    post("param0 f: %f", f);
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
            if (alloc) {
                atom_setsym(*argv, x->name);
                post("pktpy_name_get: %s", x->name->s_name);
        }
    }
    return MAX_ERR_NONE;
}

t_max_err pktpy_name_set(t_pktpy *x, t_object *attr, long argc, t_atom *argv)
{
    if (argc && argv) {
        x->name = atom_getsym(argv);
        post("pktpy_name_set: %s", x->name->s_name);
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


