// api_worker.h
// Run Python functions on a background thread
//
// Each Worker has its own interpreter (VM). Arguments and results are pickled
// copies, so no Python object is ever used by two threads. A thread runs while
// calls are queued; a qelem then delivers the results on the main thread.
//
// While it has calls the Worker is stored in the api module: neither the object
// nor its VM can be freed under a running thread. Python code cannot be
// interrupted, so a call always runs to its end.

#ifndef API_WORKER_H
#define API_WORKER_H

#include "api_common.h"
#include "ext_systhread.h"
#include "builtin_modules.h"

// Secondary threads get 512 KB by default on macOS; the main thread has 8 MB.
#define WORKER_STACK_SIZE (8 * 1024 * 1024)

typedef struct WorkerJob {
    char* name;
    void* data;         // pickled arguments, then the pickled result
    int size;
    char* error;        // traceback, or NULL
    struct WorkerJob* next;
} WorkerJob;

typedef struct {
    WorkerJob* first;
    WorkerJob* last;
} WorkerQueue;

typedef struct {
    int vm;             // 0 until initialized
    char* source;
    bool loaded;        // used only by the thread
    bool running;
    int pending;        // calls whose callback has not run; used only by the owner VM
    WorkerQueue todo;
    WorkerQueue finished;
    Callback* callback;
    t_qelem* qelem;
} WorkerObject;         // slot 0: list of (done, error), oldest first

// Guards the queues, `running` and the globals below.
static t_systhread_mutex g_worker_mutex = NULL;
static bool g_worker_vm_used[VM_SCHEDULER];
static bool g_worker_vm_reserved[VM_SCHEDULER + 1];  // main thread only
static int g_workers_running = 0;
static bool g_workers_quit = false;

static bool api_exit(int argc, py_Ref argv);

static void worker_push(WorkerQueue* q, WorkerJob* job) {
    job->next = NULL;
    if (q->first) {
        q->last->next = job;
    } else {
        q->first = job;
    }
    q->last = job;
}

static WorkerJob* worker_pop(WorkerQueue* q) {
    WorkerJob* job = q->first;
    if (job) {
        q->first = job->next;
    }
    return job;
}

static void worker_job_free(WorkerJob* job) {
    free(job->name);
    free(job->data);
    py_free(job->error);
    free(job);
}

// Copy the pickled value in py_retval() to the job.
static bool worker_job_store(WorkerJob* job) {
    int size;
    unsigned char* data = py_tobytes(py_retval(), &size);
    free(job->data);
    job->data = malloc(size);
    if (!job->data) {
        return RuntimeError("out of memory");
    }
    memcpy(job->data, data, size);
    job->size = size;
    return true;
}

// ----------------------------------------------------------------------------
// On the worker thread

static void worker_print(const char* text) {
    if (!g_workers_quit) {
        post("%s", text);
    }
}

static bool worker_load(WorkerObject* self) {
    py_resetvm();       // an earlier Worker may have used this VM
    py_callbacks()->print = worker_print;
    py_callbacks()->lazyimport = builtin_lazyimport;
    py_bindfunc(py_getmodule("builtins"), "exit", api_exit);
    self->loaded = py_exec(self->source, "<worker>", EXEC_MODE, NULL);
    return self->loaded;
}

static bool worker_call(WorkerJob* job) {
    if (!py_pusheval(job->name, NULL)) return false;
    py_pushnil();
    if (!py_pickle_loads(job->data, job->size)) return false;
    py_TValue args = *py_retval();
    py_push(&args);     // keeps the arguments alive
    int argc = py_tuple_len(&args);
    py_StackRef f = py_peek(-3);
    py_push(f);
    py_pushnil();
    for (int i = 0; i < argc; i++) {
        py_push(py_tuple_getitem(&args, i));
    }
    if (!py_vectorcall((uint16_t)argc, 0)) return false;
    py_shrink(3);
    return py_pickle_dumps(py_retval()) && worker_job_store(job);
}

static void* worker_thread(WorkerObject* self) {
    py_switchvm(self->vm);
    systhread_mutex_lock(g_worker_mutex);
    WorkerJob* job;
    while (!g_workers_quit && (job = worker_pop(&self->todo))) {
        systhread_mutex_unlock(g_worker_mutex);
        py_StackRef p0 = py_peek(0);
        if (!(self->loaded || worker_load(self)) || !worker_call(job)) {
            job->error = py_formatexc();
            py_clearexc(self->loaded ? p0 : NULL);
        }
        systhread_mutex_lock(g_worker_mutex);
        worker_push(&self->finished, job);
        if (!g_workers_quit) {
            qelem_set(self->qelem);
        }
    }
    // Once unlocked, the main thread may free self.
    self->running = false;
    g_workers_running--;
    systhread_mutex_unlock(g_worker_mutex);
    systhread_exit(0);
    return NULL;
}

// Call at Max quit. False if a call still runs: its VM must not be finalized.
static bool workers_quit(void) {
    if (!g_worker_mutex) {
        return true;
    }
    systhread_mutex_lock(g_worker_mutex);
    g_workers_quit = true;
    bool idle = g_workers_running == 0;
    systhread_mutex_unlock(g_worker_mutex);
    return idle;
}

// ----------------------------------------------------------------------------
// In the VM that made the Worker

// Name of the api attribute that keeps a busy Worker alive.
static py_Name worker_key(int vm) {
    char key[32];
    snprintf(key, sizeof(key), "_worker%d", vm);
    return py_name(key);
}

// Run done(result) or error(traceback).
static bool worker_deliver(WorkerObject* self, WorkerJob* job, py_Ref owner) {
    py_Ref callbacks = py_getslot(owner, 0);
    py_push(py_list_getitem(callbacks, 0));
    py_list_delitem(callbacks, 0);
    py_Ref f = py_tuple_getitem(py_peek(-1), job->error ? 1 : 0);
    if (py_isnone(f)) {
        if (job->error) {
            error("api.Worker: %s() failed\n%s", job->name, job->error);
        }
        py_pop();
        return true;
    }
    py_push(f);
    py_pushnil();
    if (job->error) {
        py_newstr(py_pushtmp(), job->error);
    } else {
        if (!py_pickle_loads(job->data, job->size)) return false;
        py_push(py_retval());
    }
    if (!py_vectorcall(1, 0)) return false;
    py_pop();
    return true;
}

static void worker_finish(WorkerObject* self) {
    if (self->pending == 0) {
        return;     // the qelem was set again while the last results were delivered
    }
    py_GlobalRef mod = py_getmodule("api");
    py_Name key = worker_key(self->vm);
    py_StackRef p0 = py_peek(0);
    py_push(py_getdict(mod, key));  // self, also after the last call

    // Only the jobs finished by now: a callback may queue more.
    systhread_mutex_lock(g_worker_mutex);
    WorkerQueue finished = self->finished;
    self->finished.first = NULL;
    systhread_mutex_unlock(g_worker_mutex);

    WorkerJob* job;
    while ((job = worker_pop(&finished))) {
        self->pending--;
        vm_timeout timeout;
        vm_timeout_begin(&timeout, self->callback->timeout);
        bool ok = worker_deliver(self, job, p0);
        vm_timeout_end(&timeout);
        if (!ok) {
            py_printexc();
            py_clearexc(p0 + 1);
        }
        worker_job_free(job);
    }
    if (self->pending == 0) {
        py_deldict(mod, key);
    }
    py_pop();
}

static void worker_qelem(Callback* cb) {
    int vm = cb->vm;
    int prev = api_vm_enter(vm);
    if (cb->obj) {
        worker_finish(cb->obj);
    }
    api_vm_leave(vm, prev);
}

static void Worker__del__(void* ud) {
    WorkerObject* self = ud;
    if (self->callback) {
        callback_retire(self->callback);
    }
    if (self->qelem) {
        qelem_unset(self->qelem);
        qelem_free(self->qelem);
    }
    free(self->source);
    if (self->vm) {
        systhread_mutex_lock(g_worker_mutex);
        g_worker_vm_used[self->vm] = false;
        systhread_mutex_unlock(g_worker_mutex);
    }
}

static bool Worker__new__(int argc, py_Ref argv) {
    WorkerObject* self = py_newobject(py_retval(), py_totype(argv), 1, sizeof(WorkerObject));
    memset(self, 0, sizeof(WorkerObject));
    return true;
}

// Reserve a VM: pkpy.ComputeThread(vm) then raises. The reservation is kept,
// because freeing a ComputeThread allows its VM to others.
static bool api_vm_reserve(int vm) {
    if (g_worker_vm_reserved[vm]) {
        return true;
    }
    py_StackRef p0 = py_peek(0);
    py_TValue index;
    py_newint(&index, vm);
    if (py_import("pkpy") != 1
        || !py_call(py_getdict(py_getmodule("pkpy"), py_name("ComputeThread")), 1, &index)) {
        py_clearexc(p0);
        return false;
    }
    char key[32];
    snprintf(key, sizeof(key), "_vm%d", vm);
    py_setdict(py_getmodule("api"), py_name(key), py_retval());
    g_worker_vm_reserved[vm] = true;
    return true;
}

// Worker(source)
static bool Worker__init__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    PY_CHECK_ARG_TYPE(1, tp_str);
    API_MAIN_THREAD_ONLY();
    WorkerObject* self = py_touserdata(py_arg(0));
    if (self->vm) {
        return RuntimeError("Worker: already initialized");
    }

    // From the highest down: ComputeThread users start from 1.
    for (int vm = VM_SCHEDULER - 1; vm > VM_MAIN && !self->vm; vm--) {
        if (!api_vm_reserve(vm)) {
            continue;
        }
        systhread_mutex_lock(g_worker_mutex);
        if (!g_worker_vm_used[vm]) {
            g_worker_vm_used[vm] = true;
            self->vm = vm;
        }
        systhread_mutex_unlock(g_worker_mutex);
    }
    if (!self->vm) {
        return RuntimeError("Worker: all %d interpreters are in use", VM_SCHEDULER - 1);
    }
    self->source = strdup(py_tostr(py_arg(1)));
    self->callback = callback_new(self);
    if (!self->source || !self->callback) {
        return RuntimeError("out of memory");
    }
    self->qelem = qelem_new(self->callback, (method)worker_qelem);
    py_newlist(py_getslot(py_arg(0), 0));
    py_newnone(py_retval());
    return true;
}

static bool worker_check_callback(py_Ref f, const char* name) {
    return py_isnone(f) || py_callable(f) || TypeError("Worker.call: %s must be callable", name);
}

// call(self, name, *args, done=None, error=None)
static bool Worker_call(int argc, py_Ref argv) {
    WorkerObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);
    if (!self->qelem) {
        return RuntimeError("Worker: not initialized");
    }
    if (!worker_check_callback(py_arg(3), "done") || !worker_check_callback(py_arg(4), "error")) {
        return false;
    }
    if (!py_pickle_dumps(py_arg(2))) return false;

    WorkerJob* job = calloc(1, sizeof(WorkerJob));
    if (!job) {
        return RuntimeError("out of memory");
    }
    job->name = strdup(py_tostr(py_arg(1)));
    if (!worker_job_store(job)) {
        worker_job_free(job);
        return false;
    }

    systhread_mutex_lock(g_worker_mutex);
    worker_push(&self->todo, job);
    bool start = !self->running;
    if (start) {
        self->running = true;
        g_workers_running++;
        t_systhread thread = NULL;
        if (systhread_create((method)worker_thread, self, WORKER_STACK_SIZE, 0, 0, &thread) != MAX_ERR_NONE) {
            self->running = false;
            g_workers_running--;
            self->todo.first = NULL;
            systhread_mutex_unlock(g_worker_mutex);
            worker_job_free(job);
            return RuntimeError("Worker: cannot start a thread");
        }
        systhread_detach(thread);
    }
    systhread_mutex_unlock(g_worker_mutex);

    py_Ref pair = py_pushtmp();
    py_Ref items = py_newtuple(pair, 2);
    items[0] = *py_arg(3);
    items[1] = *py_arg(4);
    py_list_append(py_getslot(py_arg(0), 0), pair);
    py_pop();
    self->pending++;
    py_setdict(py_getmodule("api"), worker_key(self->vm), py_arg(0));
    py_newnone(py_retval());
    return true;
}

// Number of calls that have not finished
static bool Worker_pending(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    py_newint(py_retval(), ((WorkerObject*)py_touserdata(argv))->pending);
    return true;
}

static bool Worker__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    WorkerObject* self = py_touserdata(argv);
    char buf[64];
    snprintf(buf, sizeof(buf), "Worker(vm=%d, pending=%d)", self->vm, self->pending);
    py_newstr(py_retval(), buf);
    return true;
}

#endif // API_WORKER_H
