// pktpy_ext.h
// Python external - write Max externals in Python

#ifndef PKTPY_EXT_H
#define PKTPY_EXT_H

// ----------------------------------------------------------------------------
// includes

// max api
#include "ext.h"
#include "ext_obex.h"
#include "ext_path.h"
#include "ext_critical.h"

// pocketpy
#include "pocketpy.h"

#include "call.h"
#include "editor.h"

// ----------------------------------------------------------------------------
// constants

#define PKTPY_EXT_MAX_INLETS 16
#define PKTPY_EXT_MAX_OUTLETS 16

// ----------------------------------------------------------------------------
// data structure

typedef struct t_pktpy_ext {
    t_object ob;                              // Max object header

    // Python instance
    py_GlobalRef module;                      // Holds the script's globals
    t_symbol* ns;                             // Objects with the same @namespace share it
    char py_instance_name[128];               // Unique name in __main__
    py_Type py_class_type;                    // Python class type

    // Script info
    t_symbol* script_name;                    // Script filename
    char script_filename[MAX_PATH_CHARS];     // Resolved filename
    char script_pathname[MAX_PATH_CHARS];     // Full path
    short script_path;                        // Max path ID
    t_fourcc script_filetype;                 // File type four char code
    t_fourcc script_outtype;                  // Output type four char code

    long timeout;                             // @timeout: stop code that runs longer, in ms

    // Reload when the script's file changes
    long autowatch;                           // @autowatch
    void* watcher;                            // filewatcher, or NULL
    void* watch_qelem;                        // runs the reload

    // Text editor
    t_editor editor;                          // Editor window with a pktpy_code box
    t_object* code_editor;                    // jed, if pktpy_code is missing
    char** code;                              // Handle to code buffer
    long code_size;                           // Length of code buffer
    long run_on_close;                        // Reload script on editor close

    // Inlets and outlets
    long num_inlets;                          // Number of inlets
    long num_outlets;                         // Number of outlets
    void* inlets[PKTPY_EXT_MAX_INLETS];           // Inlet proxies
    void* outlets[PKTPY_EXT_MAX_OUTLETS];         // Outlet pointers
    long inlet_num;                           // Current inlet number (proxy stuffloc)
    long inlet_current;                       // self.inlet during a script call

    // Interpreter
    t_symbol* thread;                         // @thread: main or scheduler
    int vm;                                   // VM_MAIN or VM_SCHEDULER
    bool vm_fixed;                            // set once the script has loaded

    // Last value from getvalue(), for threads that cannot run it. Guarded by
    // the global critical region.
    long value_count;
    t_atom value[PKTPY_EXT_MAX_ARGS];

} t_pktpy_ext;

// ----------------------------------------------------------------------------
// function declarations

// lifecycle
void ext_main(void* r);
void* pktpy_ext_new(t_symbol* s, long argc, t_atom* argv);
void pktpy_ext_free(t_pktpy_ext* x);
t_max_err pktpy_ext_init(t_pktpy_ext* x);

// message handlers
void pktpy_ext_bang(t_pktpy_ext* x);
void pktpy_ext_int(t_pktpy_ext* x, long n);
void pktpy_ext_float(t_pktpy_ext* x, double f);
void pktpy_ext_list(t_pktpy_ext* x, t_symbol* s, long argc, t_atom* argv);
void pktpy_ext_anything(t_pktpy_ext* x, t_symbol* s, long argc, t_atom* argv);

// text editor
void pktpy_ext_dblclick(t_pktpy_ext* x);
void pktpy_ext_edclose(t_pktpy_ext* x, char** text, long size);
t_max_err pktpy_ext_edsave(t_pktpy_ext* x, char** text, long size);
void pktpy_ext_okclose(t_pktpy_ext* x, char* s, short* result);
void pktpy_ext_read(t_pktpy_ext* x, t_symbol* s);
void pktpy_ext_doread(t_pktpy_ext* x, t_symbol* s, long argc, t_atom* argv);

// script management
t_max_err pktpy_ext_load_script(t_pktpy_ext* x, t_symbol* script_name);
t_max_err pktpy_ext_reload(t_pktpy_ext* x);
t_max_err pktpy_ext_load(t_pktpy_ext* x, t_symbol* s);
t_max_err pktpy_ext_inject_outlets(t_pktpy_ext* x);

// Python method routing
t_max_err pktpy_ext_call_method(t_pktpy_ext* x, long inlet, const char* method_name,
                                long argc, t_atom* argv);

// pattr
t_max_err pktpy_ext_getvalueof(t_pktpy_ext* x, long* argc, t_atom** argv);
t_max_err pktpy_ext_setvalueof(t_pktpy_ext* x, long argc, t_atom* argv);

// utility
t_max_err pktpy_ext_setup_inlets_outlets(t_pktpy_ext* x);
void pktpy_ext_error(t_pktpy_ext* x, const char* fmt, ...);

#endif // PKTPY_EXT_H
