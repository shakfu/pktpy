// pktpy_ext.c
// Python external - write Max externals in Python

#include "pktpy_ext.h"
#include "call.h"
#include "pktpy_api.h"

// ----------------------------------------------------------------------------
// globals

t_class* pktpy_ext_class = NULL;
static bool pktpy_ext_scheduler_vm_ready = false;

// ----------------------------------------------------------------------------
// ext_main - external setup

static t_max_err pktpy_ext_thread_set(t_pktpy_ext* x, t_object* attr, long argc, t_atom* argv);
static t_max_err pktpy_ext_namespace_set(t_pktpy_ext* x, t_object* attr, long argc, t_atom* argv);
static t_max_err pktpy_ext_autowatch_set(t_pktpy_ext* x, t_object* attr, long argc, t_atom* argv);
static void pktpy_ext_filechanged(t_pktpy_ext* x, char* filename, short path);
static void pktpy_ext_editor_event(t_pktpy_ext* x, long event, const char* text, const char* path);
static t_max_err pktpy_ext_notify(t_pktpy_ext* x, t_symbol* s, t_symbol* msg, void* sender, void* data);

static void pktpy_ext_assist(t_pktpy_ext* x, void* b, long m, long a, char* s)
{
    if (m == ASSIST_INLET) {
        if (a == 0) {
            snprintf(s, 256, "messages to the script; reload, load, read");
        } else {
            snprintf(s, 256, "messages to the script, with self.inlet == %ld", a);
        }
    } else {
        snprintf(s, 256, "self._outlets[%ld]", a);
    }
}

// [preset] is storing: the script's preset() answers with api.preset_store().
static void pktpy_ext_preset(t_pktpy_ext* x)
{
    if (!systhread_ismainthread()) {
        object_error((t_object*)x, "preset: store from the main thread");
        return;
    }
    bool prev = api_set_preset_storing(true);
    pktpy_ext_call_method(x, 0, "preset", 0, NULL);
    api_set_preset_storing(prev);
}

// in1-in9 and ft1-ft9. Max passes these a bare number and no selector, so each
// needs its own function; A_GIMME would read the number as a symbol pointer.
#define PKTPY_EXT_NUMBERED(X) X(1) X(2) X(3) X(4) X(5) X(6) X(7) X(8) X(9)
#define X(n) \
    static void pktpy_ext_in##n(t_pktpy_ext* x, t_atom_long v) \
    { t_atom a; atom_setlong(&a, v); pktpy_ext_anything(x, gensym("in" #n), 1, &a); } \
    static void pktpy_ext_ft##n(t_pktpy_ext* x, double v) \
    { t_atom a; atom_setfloat(&a, v); pktpy_ext_anything(x, gensym("ft" #n), 1, &a); }
PKTPY_EXT_NUMBERED(X)
#undef X

void ext_main(void* r)
{
    t_class* c = class_new("pktpy_ext", (method)pktpy_ext_new, (method)pktpy_ext_free,
                           (long)sizeof(t_pktpy_ext), 0L, A_GIMME, 0);

    // Standard message handlers
    class_addmethod(c, (method)pktpy_ext_bang,     "bang",     0);
    class_addmethod(c, (method)pktpy_ext_int,      "int",      A_LONG,   0);
    class_addmethod(c, (method)pktpy_ext_float,    "float",    A_FLOAT,  0);
    class_addmethod(c, (method)pktpy_ext_list,     "list",     A_GIMME,  0);
    class_addmethod(c, (method)pktpy_ext_anything, "anything", A_GIMME,  0);

    // Inlets from api.intin and api.floatin
#define X(n) \
    class_addmethod(c, (method)pktpy_ext_in##n, "in" #n, A_LONG,  0); \
    class_addmethod(c, (method)pktpy_ext_ft##n, "ft" #n, A_FLOAT, 0);
    PKTPY_EXT_NUMBERED(X)
#undef X

    // Text editor
    class_addmethod(c, (method)pktpy_ext_dblclick, "dblclick", A_CANT,   0);
    class_addmethod(c, (method)pktpy_ext_edclose,  "edclose",  A_CANT,   0);
    class_addmethod(c, (method)pktpy_ext_edsave,   "edsave",   A_CANT,   0);
    class_addmethod(c, (method)pktpy_ext_okclose,  "okclose",  A_CANT,   0);
    class_addmethod(c, (method)pktpy_ext_read,     "read",     A_DEFSYM, 0);

    // Script management
    class_addmethod(c, (method)pktpy_ext_reload,   "reload",   0);
    class_addmethod(c, (method)pktpy_ext_load,     "load",     A_DEFSYM, 0);
    class_addmethod(c, (method)pktpy_ext_assist,   "assist",   A_CANT,   0);
    class_addmethod(c, (method)pktpy_ext_preset,   "preset",   0);
    class_addmethod(c, (method)pktpy_ext_notify,   "notify",   A_CANT,   0);
    class_addmethod(c, (method)pktpy_ext_getvalueof, "getvalueof", A_CANT, 0);
    class_addmethod(c, (method)pktpy_ext_setvalueof, "setvalueof", A_CANT, 0);

    CLASS_ATTR_SYM(c,          "thread", 0, t_pktpy_ext, thread);
    CLASS_ATTR_LABEL(c,        "thread", 0, "thread that runs the script");
    CLASS_ATTR_ENUM(c,         "thread", 0, "main scheduler");
    CLASS_ATTR_ACCESSORS(c,    "thread", NULL, pktpy_ext_thread_set);

    CLASS_ATTR_SYM(c,          "namespace", 0, t_pktpy_ext, ns);
    CLASS_ATTR_LABEL(c,        "namespace", 0, "share globals with objects of the same namespace");
    CLASS_ATTR_ACCESSORS(c,    "namespace", NULL, pktpy_ext_namespace_set);
    CLASS_ATTR_ALIAS(c,        "namespace", "ns");

    CLASS_ATTR_LONG(c,         "timeout", 0, t_pktpy_ext, timeout);
    CLASS_ATTR_LABEL(c,        "timeout", 0, "stop code that runs longer (ms, 0 = never)");
    CLASS_ATTR_SAVE(c,         "timeout", 0);
    CLASS_ATTR_FILTER_CLIP(c,  "timeout", 0, API_MAX_TIMEOUT);

    CLASS_ATTR_LONG(c,         "autowatch", 0, t_pktpy_ext, autowatch);
    CLASS_ATTR_STYLE_LABEL(c,  "autowatch", 0, "onoff", "reload when the script's file changes");
    CLASS_ATTR_ACCESSORS(c,    "autowatch", NULL, pktpy_ext_autowatch_set);
    class_addmethod(c, (method)pktpy_ext_filechanged, "filechanged", A_CANT, 0);

    class_register(CLASS_BOX, c);
    pktpy_ext_class = c;

    post("pktpy_ext: Python external object loaded");
}

// ----------------------------------------------------------------------------
// pktpy_ext_init - prepare the VM of x: once per VM, main thread only

static bool pktpy_ext_init_vm(void)
{
    // Redirect stdout to Max console
    py_callbacks()->print = print_to_console;
    return api_module_initialize("pktpy_ext");
}

static void pktpy_ext_quit(void* arg)
{
    workers_quit();
}

t_max_err pktpy_ext_init(t_pktpy_ext* x)
{
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        py_initialize();
        pktpy_ext_init_vm();
        quittask_install((method)pktpy_ext_quit, NULL);
        post("pktpy_ext: pocketpy initialized");
    }
    if (x->vm == VM_SCHEDULER && !pktpy_ext_scheduler_vm_ready) {
        int prev = api_vm_enter(VM_SCHEDULER);
        pktpy_ext_scheduler_vm_ready = pktpy_ext_init_vm();
        api_vm_leave(VM_SCHEDULER, prev);
        if (!pktpy_ext_scheduler_vm_ready) {
            object_error((t_object*)x, "@thread scheduler is not available: using main");
            x->vm = VM_MAIN;
            return MAX_ERR_GENERIC;
        }
    }
    return MAX_ERR_NONE;
}

// ----------------------------------------------------------------------------
// @thread main or scheduler. An object cannot move to another VM.

static t_max_err pktpy_ext_thread_set(t_pktpy_ext* x, t_object* attr, long argc, t_atom* argv)
{
    t_symbol* s = argc ? atom_getsym(argv) : gensym("");
    if (s != gensym("main") && s != gensym("scheduler")) {
        object_error((t_object*)x, "@thread must be main or scheduler");
        return MAX_ERR_GENERIC;
    }
    if (x->vm_fixed) {
        if (s != x->thread) {
            object_error((t_object*)x, "set @thread in the object box: it cannot change later");
        }
        return MAX_ERR_NONE;
    }
    x->thread = s;
    x->vm = s == gensym("scheduler") ? VM_SCHEDULER : VM_MAIN;
    return MAX_ERR_NONE;
}

// @namespace. Functions hold their module, so an object cannot change it.

static t_max_err pktpy_ext_namespace_set(t_pktpy_ext* x, t_object* attr, long argc, t_atom* argv)
{
    t_symbol* s = argc ? atom_getsym(argv) : gensym("");
    if (!x->vm_fixed) {
        x->ns = s;
    } else if (s != x->ns) {
        object_error((t_object*)x, "set @namespace in the object box: it cannot change later");
    }
    return MAX_ERR_NONE;
}

// ----------------------------------------------------------------------------
// @autowatch - reload when the script's file changes

// Watch the current script's file, or nothing if @autowatch is 0. Main thread only.
static void pktpy_ext_watch(t_pktpy_ext* x)
{
    if (x->watcher) {
        object_free(x->watcher);
        x->watcher = NULL;
    }
    if (x->autowatch && x->script_pathname[0] != 0) {
        x->watcher = filewatcher_new((t_object*)x, x->script_path, x->script_filename);
        if (x->watcher) {
            filewatcher_start(x->watcher);
        }
    }
}

static t_max_err pktpy_ext_autowatch_set(t_pktpy_ext* x, t_object* attr, long argc, t_atom* argv)
{
    x->autowatch = argc && atom_getlong(argv) != 0;
    if (systhread_ismainthread()) {
        pktpy_ext_watch(x);
    } else {
        defer_low(x, (method)pktpy_ext_watch, NULL, 0, NULL);
    }
    return MAX_ERR_NONE;
}

// The reload can replace the watcher, so it must not run inside its callback.
static void pktpy_ext_filechanged(t_pktpy_ext* x, char* filename, short path)
{
    qelem_set(x->watch_qelem);
}

// ----------------------------------------------------------------------------
// pktpy_ext_new - object instantiation

void* pktpy_ext_new(t_symbol* s, long argc, t_atom* argv)
{
    t_pktpy_ext* x = (t_pktpy_ext*)object_alloc(pktpy_ext_class);

    if (x) {
        // Before any object_post(), which would register x as "nobox":
        // [preset] silently drops the state of such objects.
        object_register(CLASS_BOX, symbol_unique(), x);

        x->thread = gensym("main");
        x->ns = gensym("");
        x->timeout = 0;
        x->vm = VM_MAIN;
        x->vm_fixed = false;
        attr_args_process(x, argc, argv);
        pktpy_ext_init(x);
        x->thread = gensym(x->vm == VM_SCHEDULER ? "scheduler" : "main");
        x->vm_fixed = true;
        int prev_vm = api_vm_enter(x->vm);

        x->module = modules_take(x->ns);

        // Initialize instance variables
        snprintf(x->py_instance_name, sizeof(x->py_instance_name),
                "_pktpy_ext_inst_%p", (void*)x);
        x->py_class_type = -1;
        x->script_name = gensym("");
        x->script_filename[0] = 0;
        x->script_pathname[0] = 0;
        x->script_path = 0;
        x->script_filetype = FOUR_CHAR_CODE('TEXT');
        x->script_outtype = 0;
        x->num_inlets = 1;
        x->num_outlets = 1;
        x->inlet_num = 0;
        x->inlet_current = 0;
        x->value_count = 0;

        x->watch_qelem = qelem_new(x, (method)pktpy_ext_reload);

        // Initialize text editor
        x->code = sysmem_newhandle(0);
        x->code_size = 0;
        x->code_editor = NULL;
        editor_init(&x->editor, x, (editor_handler)pktpy_ext_editor_event);
        x->run_on_close = 1;

        // Initialize arrays
        for (int i = 0; i < PKTPY_EXT_MAX_INLETS; i++) {
            x->inlets[i] = NULL;
        }
        for (int i = 0; i < PKTPY_EXT_MAX_OUTLETS; i++) {
            x->outlets[i] = NULL;
        }

        // Parse arguments - expect script name as first argument
        if (attr_args_offset((short)argc, argv) > 0 && atom_gettype(argv) == A_SYM) {
            x->script_name = atom_getsym(argv);

            // Try to load the script
            if (pktpy_ext_load_script(x, x->script_name) != MAX_ERR_NONE) {
                object_error((t_object*)x, "failed to load script: %s",
                           x->script_name->s_name);
                // Don't fail - allow object to be created
            }
        } else {
            object_warn((t_object*)x, "no script specified");
        }

        // Setup inlets and outlets based on Python object configuration
        pktpy_ext_setup_inlets_outlets(x);

        // Inject outlet wrappers into Python instance
        if (x->py_instance_name[0] != '\0') {
            pktpy_ext_inject_outlets(x);
        }
        api_vm_leave(x->vm, prev_vm);
        pktpy_ext_watch(x);
    }

    return (x);
}

// ----------------------------------------------------------------------------
// pktpy_ext_detach_outlets - null the script's Outlets
//
// A Clock or another script can keep the instance alive after its outlets are
// freed. The tuple is also a global: the script may rebind self._outlets.

static py_Name pktpy_ext_outlets_name(t_pktpy_ext* x)
{
    char name[sizeof(x->py_instance_name) + 16];
    snprintf(name, sizeof(name), "%s_outlets", x->py_instance_name);
    return py_name(name);
}

static void pktpy_ext_detach_outlets(t_pktpy_ext* x)
{
    if (x->py_instance_name[0] == '\0') {
        return;
    }
    py_GlobalRef outlets = py_getglobal(pktpy_ext_outlets_name(x));
    if (outlets != NULL && py_istuple(outlets)) {
        outlets_detach(outlets);
        py_newnone(outlets);
    }
}

// ----------------------------------------------------------------------------
// pktpy_ext_free - cleanup

void pktpy_ext_free(t_pktpy_ext* x)
{
    editor_free(&x->editor);
    if (x->code_editor) {
        x->run_on_close = 0;  // jed may call edclose
        object_free(x->code_editor);
    }
    object_unregister(x);
    if (x->watcher) {
        object_free(x->watcher);
    }
    qelem_free(x->watch_qelem);
    int prev_vm = api_vm_enter(x->vm);
    pktpy_ext_detach_outlets(x);
    buffers_release(x);
    inlets_release(x);
    schedule_release(x);

    // Remove Python instance from __main__
    if (x->py_instance_name[0] != '\0') {
        py_Ref r0 = py_getreg(0);
        py_newnone(r0);
        py_setglobal(py_name(x->py_instance_name), r0);
    }
    modules_release(x->module);
    api_vm_leave(x->vm, prev_vm);

    // Free text editor code buffer
    if (x->code) {
        sysmem_freehandle(x->code);
    }

    // Free inlet proxies
    for (int i = 1; i < x->num_inlets; i++) {
        if (x->inlets[i] != NULL) {
            object_free(x->inlets[i]);
        }
    }
}

// ----------------------------------------------------------------------------
// pktpy_ext_load_script - load and instantiate Python script

t_max_err pktpy_ext_load_script(t_pktpy_ext* x, t_symbol* script_name)
{
    t_max_err err;
    t_filehandle fh = NULL;
    t_handle code_handle = sysmem_newhandle(0);
    long code_size = 0;

    if (script_name == gensym("")) {
        object_error((t_object*)x, "empty script name");
        goto error;
    }

    // Locate the file
    strncpy_zero(x->script_filename, script_name->s_name, MAX_PATH_CHARS);

    if (locatefile_extended(x->script_filename, &x->script_path,
                           &x->script_outtype, &x->script_filetype, 1)) {
        object_error((t_object*)x, "can't find script: %s",
                   script_name->s_name);
        goto error;
    }

    // Get absolute path
    err = path_toabsolutesystempath(x->script_path, x->script_filename,
                                   x->script_pathname);
    if (err != MAX_ERR_NONE) {
        object_error((t_object*)x, "can't get absolute path for: %s",
                   script_name->s_name);
        goto error;
    }

    // Read the script file
    err = path_opensysfile(x->script_filename, x->script_path, &fh, READ_PERM);
    if (err != MAX_ERR_NONE) {
        object_error((t_object*)x, "can't open script: %s",
                   script_name->s_name);
        goto error;
    }

    sysfile_readtextfile(fh, code_handle, 0, TEXT_LB_UNIX | TEXT_NULL_TERMINATE);
    sysfile_close(fh);
    code_size = sysmem_handlesize(code_handle);

    if (code_size == 0) {
        object_error((t_object*)x, "empty script file: %s",
                   script_name->s_name);
        goto error;
    }

    // Execute the script to define the class
    py_StackRef p0 = py_peek(0);
    ApiRun run;
    api_run_begin(&run, x, x->timeout);
    bool ok = pktpy_ext_exec(*code_handle, x->script_pathname, x->module);
    api_run_end(&run, ok);
    if (!ok) {
        object_error((t_object*)x, "error executing script: %s",
                   script_name->s_name);
        goto error;
    }

    if (py_isnil(py_retval())) {
        object_error((t_object*)x,
                   "script must define an external class:\n"
                   "  1. Use @api.external decorator on any class, OR\n"
                   "  2. Name your class 'External' (legacy)");
        goto error;
    }

    // Create instance of the class
    py_push(py_retval());
    py_pushnil();
    api_run_begin(&run, x, x->timeout);
    ok = py_vectorcall(0, 0);
    api_run_end(&run, ok);
    if (!ok) {
        py_printexc();
        py_clearexc(p0);
        object_error((t_object*)x, "error creating instance of External class");
        goto error;
    }

    // Store instance in __main__ with unique name
    py_setglobal(py_name(x->py_instance_name), py_retval());
    x->py_class_type = py_typeof(py_retval());
    pktpy_ext_set_inlet(x->py_instance_name, x->inlet_current);

    object_post((t_object*)x, "stored instance as '%s', type=%d",
                x->py_instance_name, x->py_class_type);

    // Query for inlets and outlets count using py_getdict (direct __dict__ access)
    // This bypasses property lookups and gets the actual instance variable
    py_GlobalRef instance = py_getglobal(py_name(x->py_instance_name));

    // Defaults for a script that sets neither count.
    x->num_inlets = 1;
    x->num_outlets = 1;

    // Try to get 'inlets' from instance __dict__
    py_ItemRef inlets_item = py_getdict(instance, py_name("inlets"));
    if (inlets_item != NULL && py_isint(inlets_item)) {
        x->num_inlets = py_toint(inlets_item);
        object_post((t_object*)x, "read inlets from __dict__ = %ld", x->num_inlets);
        if (x->num_inlets < 1) x->num_inlets = 1;
        if (x->num_inlets > PKTPY_EXT_MAX_INLETS) x->num_inlets = PKTPY_EXT_MAX_INLETS;
    }

    // Try to get 'outlets' from instance __dict__
    py_ItemRef outlets_item = py_getdict(instance, py_name("outlets"));
    if (outlets_item != NULL && py_isint(outlets_item)) {
        py_i64 raw_outlets = py_toint(outlets_item);
        x->num_outlets = raw_outlets;
        object_post((t_object*)x, "read outlets from __dict__ = %lld", raw_outlets);
        if (x->num_outlets < 1) x->num_outlets = 1;
        if (x->num_outlets > PKTPY_EXT_MAX_OUTLETS) x->num_outlets = PKTPY_EXT_MAX_OUTLETS;
    }

    sysmem_freehandle(code_handle);
    object_post((t_object*)x, "loaded script: %s", script_name->s_name);
    object_post((t_object*)x, "inlets: %ld, outlets: %ld",
               x->num_inlets, x->num_outlets);

    // Note: Outlets will be created in pktpy_ext_setup_inlets_outlets() after this returns
    // We'll inject outlet wrappers after that in pktpy_ext_new()

    return MAX_ERR_NONE;

error:
    if (code_handle) sysmem_freehandle(code_handle);
    return MAX_ERR_GENERIC;
}

// ----------------------------------------------------------------------------
// pktpy_ext_resize_io - match inlet/outlet counts to the loaded script
//
// Adds or removes only the difference, from the right, with Max's dynamic
// inlet/outlet calls. Unchanged inlets/outlets keep their patch cords.

static void pktpy_ext_resize_io(t_pktpy_ext* x, long old_inlets, long old_outlets)
{
    if (x->num_inlets == old_inlets && x->num_outlets == old_outlets) {
        return;
    }
    api_dynlet(x, "dynlet_begin");
    for (long i = old_outlets; i < x->num_outlets; i++) {
        x->outlets[i] = outlet_append((t_object*)x, NULL, NULL);
    }
    for (long i = old_outlets - 1; i >= x->num_outlets; i--) {
        schedule_cancel(x->outlets[i]);
        outlet_delete(x->outlets[i]);
        x->outlets[i] = NULL;
    }

    for (long i = old_inlets; i < x->num_inlets; i++) {
        x->inlets[i] = proxy_append((t_object*)x, i, &x->inlet_num);
    }
    for (long i = old_inlets - 1; i >= x->num_inlets && i >= 1; i--) {
        proxy_delete(x->inlets[i]);
        x->inlets[i] = NULL;
    }
    api_dynlet(x, "dynlet_end");
}

// ----------------------------------------------------------------------------
// pktpy_ext_swap_script - load a script, then resize inlets/outlets on success
//
// On failure the previous instance, file, inlets and outlets stay in place.

static t_max_err pktpy_ext_swap_script(t_pktpy_ext* x, t_symbol* s)
{
    long old_inlets = x->num_inlets;
    long old_outlets = x->num_outlets;
    short old_path = x->script_path;
    char old_filename[MAX_PATH_CHARS];
    char old_pathname[MAX_PATH_CHARS];
    strncpy_zero(old_filename, x->script_filename, MAX_PATH_CHARS);
    strncpy_zero(old_pathname, x->script_pathname, MAX_PATH_CHARS);

    int prev_vm = api_vm_enter(x->vm);
    t_max_err err = pktpy_ext_load_script(x, s);
    if (err == MAX_ERR_NONE) {
        x->script_name = s;
        pktpy_ext_detach_outlets(x);  // the replaced instance's
        pktpy_ext_resize_io(x, old_inlets, old_outlets);
        pktpy_ext_inject_outlets(x);
    } else {
        // The editor saves to this file.
        x->script_path = old_path;
        strncpy_zero(x->script_filename, old_filename, MAX_PATH_CHARS);
        strncpy_zero(x->script_pathname, old_pathname, MAX_PATH_CHARS);
    }
    api_vm_leave(x->vm, prev_vm);
    if (strcmp(x->script_pathname, old_pathname) != 0) {
        pktpy_ext_watch(x);
    }
    if (err == MAX_ERR_NONE) {
        object_notify(x, gensym("modified"), NULL);  // the new instance's value
    }
    return err;
}

// ----------------------------------------------------------------------------
// pktpy_ext_reload - reload the Python script

t_max_err pktpy_ext_reload(t_pktpy_ext* x)
{
    if (!systhread_ismainthread()) {
        defer_low(x, (method)pktpy_ext_reload, NULL, 0, NULL);
        return MAX_ERR_NONE;
    }
    if (x->script_name == gensym("")) {
        object_error((t_object*)x, "no script to reload");
        return MAX_ERR_GENERIC;
    }

    object_post((t_object*)x, "reloading script: %s", x->script_name->s_name);
    t_max_err err = pktpy_ext_swap_script(x, x->script_name);
    if (err == MAX_ERR_NONE) {
        object_post((t_object*)x, "script reloaded successfully");
    }
    return err;
}

// ----------------------------------------------------------------------------
// pktpy_ext_load - load a new Python script

t_max_err pktpy_ext_load(t_pktpy_ext* x, t_symbol* s)
{
    if (!systhread_ismainthread()) {
        defer_low(x, (method)pktpy_ext_load, s, 0, NULL);
        return MAX_ERR_NONE;
    }
    if (s == gensym("") || s == NULL) {
        object_error((t_object*)x, "load requires a filename argument");
        return MAX_ERR_GENERIC;
    }

    object_post((t_object*)x, "loading script: %s", s->s_name);
    t_max_err err = pktpy_ext_swap_script(x, s);
    if (err == MAX_ERR_NONE) {
        object_post((t_object*)x, "script loaded successfully");
    }
    return err;
}

// ----------------------------------------------------------------------------
// pktpy_ext_setup_inlets_outlets - create inlets and outlets

t_max_err pktpy_ext_setup_inlets_outlets(t_pktpy_ext* x)
{
    // Create outlets (right to left)
    for (long i = x->num_outlets - 1; i >= 0; i--) {
        x->outlets[i] = outlet_new((t_object*)x, NULL);
    }

    // Create inlet proxies (right to left, skip first inlet)
    for (long i = x->num_inlets - 1; i >= 1; i--) {
        x->inlets[i] = proxy_new((t_object*)x, i, &x->inlet_num);
    }

    return MAX_ERR_NONE;
}

// ----------------------------------------------------------------------------
// pktpy_ext_inject_outlets - inject outlet wrapper objects into Python instance

t_max_err pktpy_ext_inject_outlets(t_pktpy_ext* x)
{
    if (x->py_instance_name[0] == '\0') {
        return MAX_ERR_GENERIC;
    }

    // Get the instance from globals
    py_GlobalRef instance = py_getglobal(py_name(x->py_instance_name));
    if (instance == NULL) {
        object_error((t_object*)x, "instance not found in globals");
        return MAX_ERR_GENERIC;
    }

    py_StackRef outlets = py_pushtmp();
    outlets_new(outlets, x->outlets, (int)x->num_outlets);
    py_setglobal(pktpy_ext_outlets_name(x), outlets);
    // setglobal can move the globals, so look the instance up again.
    instance = py_getglobal(py_name(x->py_instance_name));
    if (!py_setattr(instance, py_name("_outlets"), outlets)) {
        py_printexc();
        py_clearexc(outlets);
        return MAX_ERR_GENERIC;
    }
    py_pop();

    object_post((t_object*)x, "injected %ld outlet(s) into Python instance", x->num_outlets);

    return MAX_ERR_NONE;
}

// ----------------------------------------------------------------------------
// pktpy_ext_call_method - call a script method, with self.inlet set
//
// self.inlet is restored afterwards: a method's output can re-enter this
// object through another inlet. A method the class lacks is ignored.

t_max_err pktpy_ext_call_method(t_pktpy_ext* x, long inlet, const char* method_name,
                                long argc, t_atom* argv)
{
    if (argc > PKTPY_EXT_MAX_ARGS) {
        object_error((t_object*)x, "too many arguments (max %d)", PKTPY_EXT_MAX_ARGS);
        return MAX_ERR_GENERIC;
    }

    int prev_vm = api_vm_enter(x->vm);
    long prev = x->inlet_current;
    x->inlet_current = inlet;
    ApiRun run;
    api_run_begin(&run, x, x->timeout);
    t_pktpy_ext_call r = pktpy_ext_call(x->py_instance_name, method_name, inlet, prev, argc, argv);
    api_run_end(&run, r != PKTPY_EXT_FAILED);
    x->inlet_current = prev;
    api_vm_leave(x->vm, prev_vm);

    if (r == PKTPY_EXT_FAILED) {
        object_error((t_object*)x, "error calling method: %s", method_name);
        return MAX_ERR_GENERIC;
    }
    return MAX_ERR_NONE;
}

// ----------------------------------------------------------------------------
// Message handlers

// A deferred message carries its inlet as a leading int atom:
// by the time it runs, proxy_getinlet reports the latest message's inlet.
static void pktpy_ext_deferred(t_pktpy_ext* x, t_symbol* s, short argc, t_atom* argv)
{
    pktpy_ext_call_method(x, atom_getlong(argv), s->s_name, argc - 1, argv + 1);
}

// In VM_MAIN, a message from the scheduler thread (Overdrive on) waits for the
// main thread.
static void pktpy_ext_dispatch_from(t_pktpy_ext* x, long inlet, t_symbol* s, long argc, t_atom* argv)
{
    if (api_vm_allowed(x->vm)) {
        pktpy_ext_call_method(x, inlet, s->s_name, argc, argv);
        return;
    }
    if (argc > PKTPY_EXT_MAX_ARGS) {
        object_error((t_object*)x, "too many arguments (max %d)", PKTPY_EXT_MAX_ARGS);
        return;
    }
    t_atom av[PKTPY_EXT_MAX_ARGS + 1];
    atom_setlong(av, inlet);
    for (long i = 0; i < argc; i++) {
        av[i + 1] = argv[i];
    }
    defer_low(x, (method)pktpy_ext_deferred, s, (short)(argc + 1), av);
}

static void pktpy_ext_dispatch(t_pktpy_ext* x, t_symbol* s, long argc, t_atom* argv)
{
    pktpy_ext_dispatch_from(x, proxy_getinlet((t_object*)x), s, argc, argv);
}

// ----------------------------------------------------------------------------
// pattr: the object's value is what the script's getvalue() returns

// Ask the script and keep the answer. False if there is no value.
static bool pktpy_ext_refresh_value(t_pktpy_ext* x)
{
    t_atom value[PKTPY_EXT_MAX_ARGS];
    long count = 0;
    int prev_vm = api_vm_enter(x->vm);
    ApiRun run;
    api_run_begin(&run, x, x->timeout);
    t_pktpy_ext_call r = pktpy_ext_getvalue(x->py_instance_name, x->inlet_current, value, &count,
                                            (t_symbol* (*)(const char*))gensym);
    api_run_end(&run, r != PKTPY_EXT_FAILED);
    api_vm_leave(x->vm, prev_vm);

    if (r == PKTPY_EXT_FAILED) {
        object_error((t_object*)x, "error calling method: getvalue");
    }
    critical_enter(0);
    x->value_count = count;
    memcpy(x->value, value, count * sizeof(t_atom));
    critical_exit(0);
    return count > 0;
}

t_max_err pktpy_ext_getvalueof(t_pktpy_ext* x, long* argc, t_atom** argv)
{
    if (!argc || !argv) {
        return MAX_ERR_GENERIC;
    }
    if (api_vm_allowed(x->vm)) {
        pktpy_ext_refresh_value(x);
    }
    t_atom value[PKTPY_EXT_MAX_ARGS];
    critical_enter(0);
    long count = x->value_count;
    memcpy(value, x->value, count * sizeof(t_atom));
    critical_exit(0);

    if (count == 0) {
        *argc = 0;
        return MAX_ERR_GENERIC;
    }
    // The caller may pass its own memory; it frees ours with sysmem_freeptr.
    if (!*argv || *argc < count) {
        *argv = (t_atom*)sysmem_newptr(count * sizeof(t_atom));
        if (!*argv) {
            *argc = 0;
            return MAX_ERR_OUT_OF_MEM;
        }
    }
    memcpy(*argv, value, count * sizeof(t_atom));
    *argc = count;
    return MAX_ERR_NONE;
}

t_max_err pktpy_ext_setvalueof(t_pktpy_ext* x, long argc, t_atom* argv)
{
    pktpy_ext_dispatch_from(x, 0, gensym("setvalue"), argc, argv);
    return MAX_ERR_NONE;
}

void pktpy_ext_bang(t_pktpy_ext* x)
{
    pktpy_ext_dispatch(x, gensym("bang"), 0, NULL);
}

void pktpy_ext_int(t_pktpy_ext* x, long n)
{
    t_atom a;
    atom_setlong(&a, n);
    pktpy_ext_dispatch(x, gensym("int"), 1, &a);
}

void pktpy_ext_float(t_pktpy_ext* x, double f)
{
    t_atom a;
    atom_setfloat(&a, f);
    pktpy_ext_dispatch(x, gensym("float"), 1, &a);
}

void pktpy_ext_list(t_pktpy_ext* x, t_symbol* s, long argc, t_atom* argv)
{
    pktpy_ext_dispatch(x, gensym("list"), argc, argv);
}

// Any other message calls the script method it names.
void pktpy_ext_anything(t_pktpy_ext* x, t_symbol* s, long argc, t_atom* argv)
{
    pktpy_ext_dispatch(x, s, argc, argv);
}

// ----------------------------------------------------------------------------
// Text Editor Methods

static const char* pktpy_ext_text(t_pktpy_ext* x)
{
    return x->code_size > 0 && *x->code ? *x->code : "";
}

static long pktpy_ext_editor_buttons(t_pktpy_ext* x)
{
    return EDITOR_SAVE | (x->editor.filename[0] ? EDITOR_REVERT : 0);
}

// Write the text to the file it was read from. True if the object still runs that
// file and so has to reload it.
static bool pktpy_ext_save(t_pktpy_ext* x, const char* text)
{
    if (!x->editor.filename[0]) {
        object_error((t_object*)x, "no script file: not saved");
        return false;
    }
    if (editor_write_file(&x->editor, text) != MAX_ERR_NONE) {
        return false;
    }
    editor_update(&x->editor, pktpy_ext_editor_buttons(x), NULL);
    if (x->editor.path != x->script_path || strcmp(x->editor.filename, x->script_filename) != 0) {
        object_post((t_object*)x, "saved %s; this object now runs %s", x->editor.filename, x->script_filename);
        return false;
    }
    pktpy_ext_watch(x);  // a new watcher ignores this change
    return true;
}

static void pktpy_ext_editor_event(t_pktpy_ext* x, long event, const char* text, const char* path)
{
    t_filehandle fh;
    switch (event) {
    case EDITOR_SAVE:
        if (pktpy_ext_save(x, text)) {
            pktpy_ext_reload(x);
        }
        break;
    case EDITOR_REVERT:
        if (path_opensysfile(x->editor.filename, x->editor.path, &fh, READ_PERM) != MAX_ERR_NONE) {
            object_error((t_object*)x, "cannot read %s", x->editor.filename);
            break;
        }
        sysfile_readtextfile(fh, x->code, 0, TEXT_LB_UNIX | TEXT_NULL_TERMINATE);
        sysfile_close(fh);
        x->code_size = sysmem_handlesize(x->code);
        editor_update(&x->editor, pktpy_ext_editor_buttons(x), pktpy_ext_text(x));
        break;
    case EDITOR_CLOSE:
        // A reload resets the script's state, so not without an edit. Python must
        // not run while the window is being freed.
        if (x->editor.modified && x->run_on_close && *text && pktpy_ext_save(x, text)) {
            qelem_set(x->watch_qelem);
        }
        break;
    }
}

static t_max_err pktpy_ext_notify(t_pktpy_ext* x, t_symbol* s, t_symbol* msg, void* sender, void* data)
{
    if (editor_notify(&x->editor, msg, sender, data)) {
        return MAX_ERR_NONE;
    }
    return buffers_notify(x, s, msg, sender, data);
}

/**
 * @brief Double-click handler - opens code editor
 */
void pktpy_ext_dblclick(t_pktpy_ext* x)
{
    if (x->code_editor) {
        object_attr_setchar(x->code_editor, gensym("visible"), 1);
        return;
    }
    if (!x->editor.patcher && x->script_pathname[0] != 0) {
        pktpy_ext_doread(x, gensym(""), 0, NULL);
        editor_set_file(&x->editor, x->script_filename, x->script_path);
    }
    if (!x->editor.patcher) {
        x->editor.modified = false;  // the text of a closed window is not kept
    }
    char title[MAX_PATH_CHARS + 16];
    snprintf(title, sizeof(title), "pktpy_ext: %s", x->script_name->s_name);
    if (editor_open(&x->editor, title, pktpy_ext_editor_buttons(x), pktpy_ext_text(x))) {
        return;
    }
    x->code_editor = object_new(CLASS_NOBOX, gensym("jed"), x, 0);
    object_method(x->code_editor, gensym("settext"), pktpy_ext_text(x), gensym("utf-8"));
    object_attr_setchar(x->code_editor, gensym("scratch"), 1);
    object_attr_setsym(x->code_editor, gensym("title"), gensym(title));
}

/**
 * @brief Fallback editor close handler - saves and reloads the script
 */
void pktpy_ext_edclose(t_pktpy_ext* x, char** text, long size)
{
    x->code_editor = NULL;
    if (x->run_on_close && size > 1 && pktpy_ext_save(x, *text)) {
        pktpy_ext_reload(x);
    }
}

/**
 * @brief Fallback editor save handler
 */
t_max_err pktpy_ext_edsave(t_pktpy_ext* x, char** text, long size)
{
    if (pktpy_ext_save(x, *text)) {
        pktpy_ext_reload(x);
    }
    return MAX_ERR_NONE;
}

/**
 * @brief Configure editor close behavior
 */
void pktpy_ext_okclose(t_pktpy_ext* x, char* s, short* result)
{
    *result = 3; // Don't put up a dialog
}

/**
 * @brief Read script file into editor
 */
void pktpy_ext_read(t_pktpy_ext* x, t_symbol* s)
{
    defer((t_object*)x, (method)pktpy_ext_doread, s, 0, NULL);
}

/**
 * @brief Deferred read function
 */
void pktpy_ext_doread(t_pktpy_ext* x, t_symbol* s, long argc, t_atom* argv)
{
    t_max_err err;
    t_filehandle fh;
    char filename[MAX_PATH_CHARS];
    short path;

    // Use provided symbol or current script
    if (s == gensym("") || s == NULL) {
        if (x->script_pathname[0] == 0) {
            object_error((t_object*)x, "no script loaded");
            return;
        }
        strncpy_zero(filename, x->script_filename, MAX_PATH_CHARS);
        path = x->script_path;
    } else {
        t_fourcc filetype = FOUR_CHAR_CODE('TEXT');
        t_fourcc outtype = 0;
        strncpy_zero(filename, s->s_name, MAX_PATH_CHARS);
        if (locatefile_extended(filename, &path, &outtype, &filetype, 1)) {
            object_error((t_object*)x, "can't find file: %s", s->s_name);
            return;
        }
    }

    // Read the file
    err = path_opensysfile(filename, path, &fh, READ_PERM);
    if (err == MAX_ERR_NONE) {
        sysfile_readtextfile(fh, x->code, 0, TEXT_LB_UNIX | TEXT_NULL_TERMINATE);
        sysfile_close(fh);
        x->code_size = sysmem_handlesize(x->code);
    } else {
        object_error((t_object*)x, "error reading file: %s", filename);
    }
}

// ----------------------------------------------------------------------------
// pktpy_ext_error - formatted error message

void pktpy_ext_error(t_pktpy_ext* x, const char* fmt, ...)
{
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    object_error((t_object*)x, "%s", buf);
}
