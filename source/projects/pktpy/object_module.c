// object_module.c: see object_module.h.

#include "object_module.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PREFIX "_pktpy_object_"

typedef enum { IN_USE, RETIRED, UNUSED } t_state;

typedef struct t_entry {
    py_GlobalRef mod;
    int vm;
    t_state state;
    char* name;  // NULL if not shared
    int users;
    struct t_entry* next;
} t_entry;

static t_entry* s_entries = NULL;
static int s_count = 0;

static py_GlobalRef use(t_entry* e, char* name)
{
    e->state = IN_USE;
    e->name = name;
    e->users = 1;
    py_newstr(py_emplacedict(e->mod, py_name("__name__")), "__main__");
    return e->mod;
}

py_GlobalRef object_module_take(const char* name)
{
    int vm = py_currentvm();
    char* copy = NULL;
    if (name && *name) {
        for (t_entry* e = s_entries; e; e = e->next) {
            if (e->vm == vm && e->state == IN_USE && e->name && strcmp(e->name, name) == 0) {
                e->users++;
                return e->mod;
            }
        }
        copy = malloc(strlen(name) + 1);
        if (copy == NULL) {
            return py_getmodule("__main__");
        }
        strcpy(copy, name);
    }
    for (t_entry* e = s_entries; e; e = e->next) {
        if (e->vm == vm && e->state == UNUSED) {
            return use(e, copy);
        }
    }
    t_entry* e = malloc(sizeof(t_entry));
    if (e == NULL) {
        free(copy);
        return py_getmodule("__main__");
    }
    char path[64];
    snprintf(path, sizeof(path), PREFIX "%d", s_count++);
    *e = (t_entry){py_newmodule(path), vm, UNUSED, NULL, 0, s_entries};
    s_entries = e;
    return use(e, copy);
}

void object_module_retire(py_GlobalRef mod)
{
    for (t_entry* e = s_entries; e; e = e->next) {
        if (e->mod == mod) {
            if (--e->users == 0) {
                e->state = RETIRED;
                free(e->name);
                e->name = NULL;
            }
            return;
        }
    }
}

bool object_module_retired(int vm)
{
    for (t_entry* e = s_entries; e; e = e->next) {
        if (e->vm == vm && e->state == RETIRED) {
            return true;
        }
    }
    return false;
}

void object_module_collect(void)
{
    int vm = py_currentvm();
    for (t_entry* e = s_entries; e; e = e->next) {
        if (e->vm == vm && e->state == RETIRED) {
            py_cleardict(e->mod);
            e->state = UNUSED;
        }
    }
    py_gc_collect();  // stops the Clocks that only these modules held
}

bool object_module_is_path(const char* path)
{
    return strcmp(path, "__main__") == 0 || strncmp(path, PREFIX, strlen(PREFIX)) == 0;
}
