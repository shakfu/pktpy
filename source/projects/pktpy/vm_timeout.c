// vm_timeout.c: see vm_timeout.h. Build it with pocketpy's definitions: they
// decide how pk_current_vm is declared.

#include "vm_timeout.h"

#include "pocketpy/interpreter/vm.h"
#include "pocketpy/pocketpy.h"

#if !PK_ENABLE_WATCHDOG
    #error "pocketpy must be built with PK_ENABLE_WATCHDOG=1"
#endif

#include <time.h>

#define MAX_VMS 16

// Only the thread that runs the VM changes ms and deadline, under the lock.
typedef struct {
    VM* vm;
    long ms;            // 0: no limit
    int64_t deadline;
    bool expired;
} Run;

static Run runs[MAX_VMS];
static bool started = false;
static int64_t wake_at = 0;     // when the thread looks again; 0: when signalled

// ----------------------------------------------------------------------------
// Threads. now() is in milliseconds.

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

static SRWLOCK lock = SRWLOCK_INIT;
static CONDITION_VARIABLE cond = CONDITION_VARIABLE_INIT;

static void lock_runs(void) { AcquireSRWLockExclusive(&lock); }
static void unlock_runs(void) { ReleaseSRWLockExclusive(&lock); }
static void wake_thread(void) { WakeConditionVariable(&cond); }
static int64_t now(void) { return (int64_t)GetTickCount64(); }

static void wait_ms(int64_t ms)
{
    DWORD t = ms < 0 ? INFINITE : ms < 60000 ? (DWORD)ms : 60000;
    SleepConditionVariableSRW(&cond, &lock, t, 0);
}

static void watch(void);
static DWORD WINAPI thread_main(LPVOID unused) { watch(); return 0; }

static bool start_thread(void)
{
    HANDLE h = CreateThread(NULL, 0, thread_main, NULL, 0, NULL);
    if (h == NULL) {
        return false;
    }
    CloseHandle(h);
    return true;
}

#else

#include <pthread.h>
#include <time.h>

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond = PTHREAD_COND_INITIALIZER;

static void lock_runs(void) { pthread_mutex_lock(&lock); }
static void unlock_runs(void) { pthread_mutex_unlock(&lock); }
static void wake_thread(void) { pthread_cond_signal(&cond); }

static int64_t now(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void wait_ms(int64_t ms)
{
    if (ms < 0) {
        pthread_cond_wait(&cond, &lock);
        return;
    }
    if (ms > 60000) {
        ms = 60000;
    }
    struct timespec t;
    clock_gettime(CLOCK_REALTIME, &t);
    int64_t ns = t.tv_nsec + ms % 1000 * 1000000;
    t.tv_sec += (time_t)(ms / 1000 + ns / 1000000000);
    t.tv_nsec = (long)(ns % 1000000000);
    pthread_cond_timedwait(&cond, &lock, &t);
}

static void watch(void);
static void* thread_main(void* unused) { watch(); return NULL; }

static bool start_thread(void)
{
    pthread_t t;
    if (pthread_create(&t, NULL, thread_main, NULL) != 0) {
        return false;
    }
    pthread_detach(t);
    return true;
}

#endif

// ----------------------------------------------------------------------------

static void set_watchdog(VM* vm, clock_t t)
{
    // The VM reads it for each bytecode, on another thread.
    *(volatile clock_t*)&vm->watchdog_info.max_reset_time = t;
}

static void watch(void)
{
    lock_runs();
    for (;;) {
        int64_t t = now();
        int64_t next = 0;
        for (int i = 0; i < MAX_VMS; i++) {
            Run* run = &runs[i];
            if (run->ms == 0 || run->expired) {
                continue;
            }
            if (run->deadline <= t) {
                run->expired = true;
                set_watchdog(run->vm, 1);   // long past
            } else if (next == 0 || run->deadline < next) {
                next = run->deadline;
            }
        }
        wake_at = next;
        wait_ms(next ? next - t : -1);
    }
}

// Under the lock. The thread is left asleep if it wakes early enough.
static void set_run(Run* run, long ms, int64_t deadline)
{
    run->ms = ms;
    run->deadline = deadline;
    run->expired = false;
    set_watchdog(run->vm, 0);
    if (ms && (wake_at == 0 || deadline < wake_at)) {
        wake_at = deadline;
        wake_thread();
    }
}

void vm_timeout_begin(vm_timeout* t, long ms)
{
    t->set = false;
    t->vm = py_currentvm();
    Run* run = &runs[t->vm];
    if (ms <= 0 && run->ms == 0) {
        return;
    }
    lock_runs();
    if (!started) {
        started = start_thread();
    }
    if (started) {
        t->set = true;
        t->ms = run->ms;
        t->deadline = run->deadline;
        int64_t deadline = ms > 0 ? now() + ms : run->deadline;
        if (run->ms && run->deadline < deadline) {
            deadline = run->deadline;
        }
        run->vm = pk_current_vm;
        set_run(run, ms > 0 ? ms : run->ms, deadline);
    }
    unlock_runs();
}

bool vm_timeout_end(vm_timeout* t)
{
    if (!t->set) {
        return false;
    }
    lock_runs();
    Run* run = &runs[t->vm];
    bool expired = run->expired;
    // An enclosing run whose deadline has passed expires again.
    set_run(run, t->ms, t->deadline);
    unlock_runs();
    return expired;
}

// As pocketpy does for each bytecode
bool vm_timeout_check(void)
{
    volatile clock_t* expired = (volatile clock_t*)&pk_current_vm->watchdog_info.max_reset_time;
    if (*expired > 0 && clock() > *expired) {
        *expired = 0;
        return TimeoutError("watchdog timeout");
    }
    return true;
}

long vm_timeout_current(void)
{
    return runs[py_currentvm()].ms;
}
