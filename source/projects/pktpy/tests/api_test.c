// api_test.c: the api module (pktpy_api.h) against pocketpy and fake Max
// functions, without Max. The fakes record what api asks of Max; they do not
// show that Max behaves as its SDK headers say. Max functions that no test
// needs abort by name: see api_test_stubs.c.
//
// pocketpy is built with assertions on, so a binding that returns the wrong
// status, no value, or leaves an exception pending aborts the test.

#include "pktpy_api.h"

#include <stdarg.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ----------------------------------------------------------------------------
// fakes

static char fake_log[8192];  // calls since the last fake.log(), separated by ';'
static int balance = 0;      // live allocations that api must free

static void logf_(const char* fmt, ...)
{
    size_t n = strlen(fake_log);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(fake_log + n, sizeof(fake_log) - n, fmt, ap);
    va_end(ap);
    strncat(fake_log, ";", sizeof(fake_log) - strlen(fake_log) - 1);
}

static void log_atoms(const char* what, t_symbol* s, long ac, t_atom* av)
{
    char buf[512];
    snprintf(buf, sizeof(buf), "%s %s", what, s ? s->s_name : "-");
    for (long i = 0; i < ac; i++) {
        size_t n = strlen(buf);
        if (av[i].a_type == A_SYM) {
            snprintf(buf + n, sizeof(buf) - n, " %s", av[i].a_w.w_sym->s_name);
        } else {
            snprintf(buf + n, sizeof(buf) - n, " %g", (double)atom_getfloat(av + i));
        }
    }
    logf_("%s", buf);
}

t_symbol* gensym(const char* s)
{
    static t_symbol symbols[1024];
    static int count = 0;
    for (int i = 0; i < count; i++) {
        if (strcmp(symbols[i].s_name, s) == 0) return symbols + i;
    }
    if (count == 1024) abort();
    char* name = malloc(strlen(s) + 1);
    strcpy(name, s);
    symbols[count].s_name = name;
    return symbols + count++;
}

void post(const char* fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    logf_("post %s", buf);
}

void error(const char* fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    logf_("error %s", buf);
}

// atoms and memory
t_max_err atom_setlong(t_atom* a, t_atom_long v) { a->a_type = A_LONG; a->a_w.w_long = v; return 0; }
t_max_err atom_setfloat(t_atom* a, double v) { a->a_type = A_FLOAT; a->a_w.w_float = v; return 0; }
t_max_err atom_setsym(t_atom* a, t_symbol* v) { a->a_type = A_SYM; a->a_w.w_sym = v; return 0; }
long atom_gettype(const t_atom* a) { return a->a_type; }
t_atom_long atom_getlong(const t_atom* a)
{
    return a->a_type == A_LONG ? a->a_w.w_long : a->a_type == A_FLOAT ? (t_atom_long)a->a_w.w_float : 0;
}
t_atom_float atom_getfloat(const t_atom* a)
{
    return a->a_type == A_FLOAT ? a->a_w.w_float : a->a_type == A_LONG ? (t_atom_float)a->a_w.w_long : 0;
}
t_symbol* atom_getsym(const t_atom* a) { return a->a_type == A_SYM ? a->a_w.w_sym : gensym(""); }
t_max_err atom_getlong_array(long ac, t_atom* av, long n, t_atom_long* v)
{
    for (long i = 0; i < ac && i < n; i++) v[i] = atom_getlong(av + i);
    return 0;
}
t_max_err atom_getdouble_array(long ac, t_atom* av, long n, double* v)
{
    for (long i = 0; i < ac && i < n; i++) v[i] = atom_getfloat(av + i);
    return 0;
}
t_max_err atom_getsym_array(long ac, t_atom* av, long n, t_symbol** v)
{
    for (long i = 0; i < ac && i < n; i++) v[i] = atom_getsym(av + i);
    return 0;
}
t_ptr sysmem_newptr(t_ptr_size n) { if (n == 0) return NULL; balance++; return malloc(n); }
void sysmem_freeptr(void* p) { if (p) balance--; free(p); }
t_max_err atom_gettext(long ac, t_atom* av, long* size, char** text, long flags)
{
    *text = sysmem_newptr(256);
    (*text)[0] = 0;
    for (long i = 0; i < ac; i++) {
        size_t n = strlen(*text);
        snprintf(*text + n, 256 - n, i ? " %ld" : "%ld", (long)atom_getlong(av + i));
    }
    *size = (long)strlen(*text);
    return 0;
}
t_max_err atom_setparse(long* ac, t_atom** av, const char* s)  // fails on "bad"
{
    if (strcmp(s, "bad") == 0) return MAX_ERR_GENERIC;
    *ac = 1;
    *av = sysmem_newptr(sizeof(t_atom));
    return atom_setsym(*av, gensym(s));
}

t_max_err atom_setobj(t_atom* a, void* o) { a->a_type = A_OBJ; a->a_w.w_obj = o; return 0; }
void* atom_getobj(const t_atom* a) { return a->a_w.w_obj; }

// database: logs its queries
t_max_err db_open(t_symbol* name, const char* path, t_database** db)
{
    static t_object fake;
    *db = &fake;
    return 0;
}
t_max_err db_close(t_database** db) { *db = NULL; return 0; }
t_max_err db_query_direct(t_database* db, t_db_result** result, const char* sql)
{
    logf_("%s", sql);
    return 0;
}

// files: one, in memory. Like Max, creating it keeps its contents, and reading
// more than remains is an error.
static struct { char data[256]; t_ptr_size eof, pos; } file;
short path_opensysfile(const char* name, const short path, t_filehandle* fh, short perm)
{
    file.pos = 0;
    *fh = (t_filehandle)&file;
    return 0;
}
short path_createsysfile(const char* name, short path, t_fourcc type, t_filehandle* fh)
{
    return path_opensysfile(name, path, fh, 0);
}
t_max_err sysfile_close(t_filehandle f) { return 0; }
t_max_err sysfile_geteof(t_filehandle f, t_ptr_size* n) { *n = file.eof; return 0; }
t_max_err sysfile_seteof(t_filehandle f, t_ptr_size n) { file.eof = n; return 0; }
t_max_err sysfile_getpos(t_filehandle f, t_ptr_size* n) { *n = file.pos; return 0; }
t_max_err sysfile_setpos(t_filehandle f, t_sysfile_pos_mode mode, t_ptr_int n) { file.pos = n; return 0; }
t_max_err sysfile_read(t_filehandle f, t_ptr_size* n, void* p)
{
    if (*n > file.eof - file.pos) return MAX_ERR_GENERIC;
    memcpy(p, file.data + file.pos, *n);
    file.pos += *n;
    return 0;
}
t_max_err sysfile_write(t_filehandle f, t_ptr_size* n, const void* p)
{
    if (file.pos + *n > sizeof(file.data)) return MAX_ERR_GENERIC;
    memcpy(file.data + file.pos, p, *n);
    file.pos += *n;
    if (file.pos > file.eof) file.eof = file.pos;
    return 0;
}

// objects: every fake starts with its kind, so object_free can free it
enum { K_ATOMARRAY = 1, K_DICT, K_HASHTAB, K_LINKLIST, K_BUFFER_REF, K_BOX };
typedef struct { int kind; long n; t_atom* v; long flags; } FAtoms;
typedef struct { t_symbol* key; int type; t_atom atom; void* obj; long flags; } FEntry;
typedef struct { int kind; long n; FEntry e[16]; } FMap;
typedef struct { int kind; long n; void* v[16]; long flags; } FList;
typedef struct FBox {
    int kind;
    struct FBox* next;
    t_rect rect;
    t_symbol* name;                  // a box
    void *src, *dst;                 // a line
    long outlet, inlet;
} FBox;
static int boxes_freed = 0;

static void entry_free(FEntry* e)
{
    if (e->type == A_OBJ && e->obj) object_free(e->obj);
}

t_max_err object_free(void* p)
{
    switch (*(int*)p) {
        case K_ATOMARRAY:
            for (long i = 0; ((FAtoms*)p)->flags && i < ((FAtoms*)p)->n; i++) {
                if (((FAtoms*)p)->v[i].a_type == A_OBJ) object_free(((FAtoms*)p)->v[i].a_w.w_obj);
            }
            free(((FAtoms*)p)->v);
            break;
        case K_DICT:
            for (long i = 0; i < ((FMap*)p)->n; i++) entry_free(((FMap*)p)->e + i);
            break;
        case K_HASHTAB:
            for (long i = 0; i < ((FMap*)p)->n; i++) {
                FEntry* e = ((FMap*)p)->e + i;
                if (e->flags & OBJ_FLAG_MEMORY) sysmem_freeptr(e->obj);
                else if (!(e->flags & (OBJ_FLAG_DATA | OBJ_FLAG_REF))) object_free(e->obj);
            }
            break;
        case K_LINKLIST:
            for (long i = 0; i < ((FList*)p)->n; i++) {
                if (((FList*)p)->flags == OBJ_FLAG_OBJ) object_free(((FList*)p)->v[i]);
            }
            break;
        case K_BUFFER_REF: break;
        case K_BOX: boxes_freed++; return 0;  // static storage
        default: abort();
    }
    balance--;
    free(p);
    return 0;
}

t_atomarray* atomarray_new(long n, t_atom* v)
{
    FAtoms* x = calloc(1, sizeof(FAtoms));
    balance++;
    x->kind = K_ATOMARRAY;
    atomarray_setatoms((t_atomarray*)x, n, v);
    return (t_atomarray*)x;
}
t_max_err atomarray_setatoms(t_atomarray* a, long n, t_atom* v)
{
    FAtoms* x = (FAtoms*)a;
    t_atom* old = x->v;
    x->v = malloc((n + 1) * sizeof(t_atom));
    if (n) memcpy(x->v, v, n * sizeof(t_atom));
    x->n = n;
    free(old);
    return 0;
}
t_max_err atomarray_getatoms(t_atomarray* a, long* n, t_atom** v)
{
    *n = ((FAtoms*)a)->n;
    *v = ((FAtoms*)a)->v;
    return 0;
}
t_atom_long atomarray_getsize(t_atomarray* a) { return ((FAtoms*)a)->n; }
t_max_err atomarray_getindex(t_atomarray* a, long i, t_atom* v) { *v = ((FAtoms*)a)->v[i]; return 0; }
void atomarray_appendatom(t_atomarray* a, t_atom* v)
{
    FAtoms* x = (FAtoms*)a;
    x->v = realloc(x->v, (x->n + 2) * sizeof(t_atom));
    x->v[x->n++] = *v;
}
void atomarray_flags(t_atomarray* a, long flags) { ((FAtoms*)a)->flags = flags; }
static void* clone_obj(void* o)
{
    if (*(int*)o == K_DICT) return dictionary_clone(o);
    if (*(int*)o == K_ATOMARRAY) return atomarray_clone(o);
    abort();
}
void* atomarray_clone(t_atomarray* a)
{
    FAtoms* c = (FAtoms*)atomarray_new(((FAtoms*)a)->n, ((FAtoms*)a)->v);
    c->flags = ((FAtoms*)a)->flags;
    for (long i = 0; i < c->n; i++) {
        if (c->v[i].a_type == A_OBJ) c->v[i].a_w.w_obj = clone_obj(c->v[i].a_w.w_obj);
    }
    return c;
}
long object_classname_compare(void* x, t_symbol* name)
{
    return name == gensym(*(int*)x == K_DICT ? "dictionary" : *(int*)x == K_ATOMARRAY ? "atomarray" : "?");
}

// dictionary: scalars as atoms, the rest as A_OBJ, which getatom returns as is
static FEntry* map_find(void* m, t_symbol* key)
{
    for (long i = 0; i < ((FMap*)m)->n; i++) {
        if (((FMap*)m)->e[i].key == key) return ((FMap*)m)->e + i;
    }
    return NULL;
}
static FEntry* map_slot(void* m, t_symbol* key)
{
    FEntry* e = map_find(m, key);
    if (e == NULL) {
        if (((FMap*)m)->n == 16) abort();
        e = ((FMap*)m)->e + ((FMap*)m)->n++;
    } else if (((FMap*)m)->kind == K_DICT) {
        entry_free(e);
    } else if (e->flags & OBJ_FLAG_MEMORY) {
        sysmem_freeptr(e->obj);
    }
    memset(e, 0, sizeof(*e));
    e->key = key;
    return e;
}
static void* map_new(int kind) { FMap* m = calloc(1, sizeof(FMap)); balance++; m->kind = kind; return m; }
t_dictionary* dictionary_new(void) { return map_new(K_DICT); }
t_max_err dictionary_appendatom(t_dictionary* d, t_symbol* k, t_atom* a)
{
    FEntry* e = map_slot(d, k);
    e->atom = *a;
    e->type = (int)a->a_type;
    return 0;
}
t_max_err dictionary_appendlong(t_dictionary* d, t_symbol* k, t_atom_long v)
{
    t_atom a;
    atom_setlong(&a, v);
    return dictionary_appendatom(d, k, &a);
}
t_max_err dictionary_appendfloat(t_dictionary* d, t_symbol* k, double v)
{
    t_atom a;
    atom_setfloat(&a, v);
    return dictionary_appendatom(d, k, &a);
}
t_max_err dictionary_appendstring(t_dictionary* d, t_symbol* k, const char* v)
{
    t_atom a;
    atom_setsym(&a, gensym(v));
    return dictionary_appendatom(d, k, &a);
}
static t_max_err dict_obj(t_dictionary* d, t_symbol* k, void* o)
{
    FEntry* e = map_slot(d, k);
    e->type = A_OBJ;
    e->obj = o;
    return 0;
}
t_max_err dictionary_appendatomarray(t_dictionary* d, t_symbol* k, t_object* v) { return dict_obj(d, k, v); }
t_max_err dictionary_appenddictionary(t_dictionary* d, t_symbol* k, t_object* v) { return dict_obj(d, k, v); }
t_max_err dictionary_appendatoms(t_dictionary* d, t_symbol* k, long n, t_atom* v)
{
    return dict_obj(d, k, atomarray_new(n, v));
}
long dictionary_hasentry(const t_dictionary* d, t_symbol* k) { return map_find((void*)d, k) != NULL; }
t_max_err dictionary_getatom(const t_dictionary* d, t_symbol* k, t_atom* v)
{
    FEntry* e = map_find((void*)d, k);
    if (e == NULL) return MAX_ERR_GENERIC;
    *v = e->atom;
    if (e->type == A_OBJ) { v->a_type = A_OBJ; v->a_w.w_obj = e->obj; }
    return 0;
}
static long is_kind(const t_dictionary* d, t_symbol* k, int kind)
{
    FEntry* e = map_find((void*)d, k);
    return e && e->type == A_OBJ && *(int*)e->obj == kind;
}
long dictionary_entryisstring(const t_dictionary* d, t_symbol* k) { return 0; }
long dictionary_entryisatomarray(const t_dictionary* d, t_symbol* k) { return is_kind(d, k, K_ATOMARRAY); }
long dictionary_entryisdictionary(const t_dictionary* d, t_symbol* k) { return is_kind(d, k, K_DICT); }
t_max_err dictionary_getatomarray(const t_dictionary* d, t_symbol* k, t_object** v)
{
    *v = map_find((void*)d, k)->obj;
    return 0;
}
t_max_err dictionary_getdictionary(const t_dictionary* d, t_symbol* k, t_object** v)
{
    *v = map_find((void*)d, k)->obj;
    return 0;
}
t_max_err dictionary_getdeffloat(const t_dictionary* d, t_symbol* k, double* v, double def)
{
    FEntry* e = map_find((void*)d, k);
    *v = e ? atom_getfloat(&e->atom) : def;
    return 0;
}
long dictionary_getentrycount(const t_dictionary* d) { return ((FMap*)d)->n; }
t_max_err dictionary_deleteentry(t_dictionary* d, t_symbol* k)
{
    FEntry* e = map_find(d, k);
    if (e == NULL) return MAX_ERR_GENERIC;
    entry_free(e);
    *e = ((FMap*)d)->e[--((FMap*)d)->n];
    return 0;
}
t_max_err dictionary_clear(t_dictionary* d)
{
    while (((FMap*)d)->n) dictionary_deleteentry(d, ((FMap*)d)->e[0].key);
    return 0;
}
t_max_err dictionary_merge_to_existing(const t_dictionary* from, t_dictionary* to)
{
    for (long i = 0; i < ((FMap*)from)->n; i++) {
        FEntry* src = ((FMap*)from)->e + i;
        void* obj = src->type == A_OBJ ? clone_obj(src->obj) : NULL;
        FEntry* e = map_slot(to, src->key);
        *e = *src;
        e->obj = obj;
    }
    return 0;
}
t_dictionary* dictionary_clone(t_dictionary* d)
{
    t_dictionary* c = dictionary_new();
    dictionary_merge_to_existing(d, c);
    return c;
}
t_max_err dictionary_clone_to_existing(const t_dictionary* from, t_dictionary* to)
{
    dictionary_clear(to);
    return dictionary_merge_to_existing(from, to);
}
t_max_err dictionary_getkeys(const t_dictionary* d, long* n, t_symbol*** keys)
{
    *n = ((FMap*)d)->n;
    *keys = sysmem_newptr((*n ? *n : 1) * sizeof(t_symbol*));
    for (long i = 0; i < *n; i++) (*keys)[i] = ((FMap*)d)->e[i].key;
    return 0;
}
void dictionary_freekeys(t_dictionary* d, long n, t_symbol** keys) { sysmem_freeptr(keys); }
t_max_err dictionary_read(const char* name, short path, t_dictionary** d)
{
    if (strcmp(name, "ok.json") != 0) return MAX_ERR_GENERIC;
    *d = dictionary_new();
    return dictionary_appendlong(*d, gensym("file"), 1);
}

// dictobj: named dictionaries with reference counts, as measured in Max 9.2.2
static struct { t_symbol* name; t_dictionary* dict; long refs; } registry[4];
t_dictionary* dictobj_register(t_dictionary* d, t_symbol** name)
{
    for (int i = 0; i < 4; i++) {
        if (registry[i].name == *name) abort();
        if (registry[i].name) continue;
        registry[i].name = *name;
        registry[i].dict = d;
        registry[i].refs = 1;
        return d;
    }
    abort();
}
t_dictionary* dictobj_findregistered_retain(t_symbol* name)
{
    for (int i = 0; i < 4; i++) {
        if (registry[i].name == name) {
            registry[i].refs++;
            return registry[i].dict;
        }
    }
    return NULL;
}
t_max_err dictobj_release(t_dictionary* d)
{
    for (int i = 0; i < 4; i++) {
        if (registry[i].dict != d) continue;
        if (--registry[i].refs == 0) {
            object_free(d);
            memset(&registry[i], 0, sizeof(registry[i]));
        }
        return 0;
    }
    abort();
}

// hashtab
t_hashtab* hashtab_new(long n) { return map_new(K_HASHTAB); }
t_max_err hashtab_storeflags(t_hashtab* h, t_symbol* k, t_object* v, long flags)
{
    FEntry* e = map_slot(h, k);
    e->obj = v;
    e->flags = flags;
    return 0;
}
t_max_err hashtab_storelong(t_hashtab* h, t_symbol* k, t_atom_long v)
{
    return hashtab_storeflags(h, k, (t_object*)v, OBJ_FLAG_DATA);
}
t_max_err hashtab_lookupflags(t_hashtab* h, t_symbol* k, t_object** v, long* flags)
{
    FEntry* e = map_find(h, k);
    if (e == NULL) return MAX_ERR_GENERIC;
    *v = e->obj;
    *flags = e->flags;
    return 0;
}
t_max_err hashtab_lookuplong(t_hashtab* h, t_symbol* k, t_atom_long* v)
{
    long flags;
    return hashtab_lookupflags(h, k, (t_object**)v, &flags);
}
t_atom_long hashtab_getsize(t_hashtab* h) { return ((FMap*)h)->n; }
t_max_err hashtab_clear(t_hashtab* h)
{
    FMap* m = (FMap*)h;
    for (long i = 0; i < m->n; i++) {
        FEntry* e = &m->e[i];
        if (e->flags & OBJ_FLAG_MEMORY) sysmem_freeptr(e->obj);
    }
    m->n = 0;
    return 1;  // as Max 9.2 does
}
t_max_err hashtab_getkeys(t_hashtab* h, long* n, t_symbol*** keys)
{
    *n = ((FMap*)h)->n;
    *keys = sysmem_newptr(16 * sizeof(t_symbol*));
    for (long i = 0; i < *n; i++) (*keys)[i] = ((FMap*)h)->e[i].key;
    return 0;
}

// linklist
t_linklist* linklist_new(void)
{
    FList* l = calloc(1, sizeof(FList));
    balance++;
    l->kind = K_LINKLIST;
    return (t_linklist*)l;
}
void linklist_flags(t_linklist* l, long flags) { ((FList*)l)->flags = flags; }
t_atom_long linklist_append(t_linklist* l, void* v)
{
    FList* x = (FList*)l;
    if (x->n == 16) abort();
    x->v[x->n] = v;
    return x->n++;
}
void* linklist_getindex(t_linklist* l, long i) { return ((FList*)l)->v[i]; }
t_atom_long linklist_getsize(t_linklist* l) { return ((FList*)l)->n; }

// patcher: three boxes, two lines
static FBox boxes[3] = {{K_BOX, boxes + 1}, {K_BOX, boxes + 2}, {K_BOX, NULL}};
static FBox lines[2] = {{K_BOX, lines + 1}, {K_BOX, NULL}};
static bool cords_refused = false;
t_object* jpatchline_get_box1(t_object* l) { return ((FBox*)l)->src; }
t_object* jpatchline_get_box2(t_object* l) { return ((FBox*)l)->dst; }
long jpatchline_get_outletnum(t_object* l) { return ((FBox*)l)->outlet; }
long jpatchline_get_inletnum(t_object* l) { return ((FBox*)l)->inlet; }
t_symbol* jbox_get_varname(t_object* b) { return ((FBox*)b)->name; }
t_max_err jbox_set_varname(t_object* b, t_symbol* s) { ((FBox*)b)->name = s; return 0; }
t_atom_long object_attr_getlong(void* x, t_symbol* s) { return s == gensym("numinlets") ? 2 : 1; }
// connect, disconnect: always succeeds, as Max does, and lines[1] is the only new cord
t_max_err object_method_typed(void* x, t_symbol* s, long ac, t_atom* av, t_atom* rv)
{
    if (cords_refused) return 0;
    FBox line = {K_BOX, NULL};
    if (s == gensym("connect")) {
        line.src = av[0].a_w.w_obj;
        line.outlet = (long)av[1].a_w.w_long;
        line.dst = av[2].a_w.w_obj;
        line.inlet = (long)av[3].a_w.w_long;
    }
    lines[1] = line;
    return 0;
}
t_object* jpatcher_get_firstobject(t_object* p) { return (t_object*)boxes; }
t_object* jpatcher_get_firstline(t_object* p) { return (t_object*)lines; }
t_object* jbox_get_nextobject(t_object* b) { return (t_object*)((FBox*)b)->next; }
t_object* jpatchline_get_nextline(t_object* b) { return (t_object*)((FBox*)b)->next; }
t_max_err jbox_set_patching_rect(t_object* b, t_rect* r) { ((FBox*)b)->rect = *r; return 0; }
t_max_err jbox_get_patching_rect(t_object* b, t_rect* r) { *r = ((FBox*)b)->rect; return 0; }
t_max_err jpatcher_set_rect(t_object* p, t_rect* r)
{
    logf_("rect %g %g %g %g", r->x, r->y, r->width, r->height);
    return 0;
}

t_max_err object_attr_getvalueof(void* x, t_symbol* s, long* ac, t_atom** av)
{
    *ac = 4;
    *av = sysmem_newptr(4 * sizeof(t_atom));
    for (int i = 0; i < 4; i++) atom_setfloat(*av + i, i + 0.5);
    return 0;
}
t_max_err object_obex_lookup(void* x, t_symbol* key, t_object** val)
{
    if (key != gensym("#P") && key != gensym("#B")) abort();
    *val = key == gensym("#B") ? (t_object*)boxes : (t_object*)0x500;
    return 0;
}
t_symbol* object_attr_getsym(void* x, t_symbol* s) { return gensym(""); }
t_symbol* object_classname(void* x) { return gensym(x == (void*)3 ? "other" : "pktpy"); }  // 3: another class
t_max_err object_unregister(void* x) { return MAX_ERR_GENERIC; }

// outlets, messages, inlets
void* object_method_imp(void* x, void* s, void* p1, void* p2, void* p3, void* p4, void* p5, void* p6, void* p7, void* p8) { logf_("%s", ((t_symbol*)s)->s_name); return NULL; }
void* outlet_append(t_object* x, t_symbol* s, t_symbol* s2) { logf_("outlet_append %s", s ? s->s_name : "NULL"); return boxes; }
void* outlet_bang(t_outlet* o) { logf_("bang"); return NULL; }
void* outlet_int(t_outlet* o, t_atom_long n) { logf_("int %ld", (long)n); return NULL; }
void* outlet_float(t_outlet* o, double f) { logf_("float %g", f); return NULL; }
void* outlet_list(t_outlet* o, t_symbol* s, short ac, t_atom* av) { log_atoms("list", s, ac, av); return NULL; }
void* outlet_anything(t_outlet* o, t_symbol* s, short ac, t_atom* av) { log_atoms("any", s, ac, av); return NULL; }
void* typedmess(t_object* o, t_symbol* s, short ac, t_atom* av) { log_atoms("mess", s, ac, av); return NULL; }
long inlet_count(t_object* x) { return 2; }
void* inlet_append(t_object* x, void* who, t_symbol* in, t_symbol* out)
{
    logf_("inlet %s>%s", in ? in->s_name : "NULL", out ? out->s_name : "NULL");
    return boxes;
}
void inlet_delete(void* x) { logf_("inlet_delete"); }
void* proxy_append(t_object* x, long id, long* stuffloc) { logf_("proxy %ld", id); return map_new(K_DICT); }
void proxy_delete(void* x) { logf_("proxy_delete"); object_free(x); }

void preset_int(t_object* x, t_atom_long n) { logf_("preset_int %ld", (long)n); }
void preset_set(t_object* x, t_atom_long n) { logf_("preset_set %ld", (long)n); }
void preset_store(char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    char text[1024] = "";
    for (char* p = fmt; *p; p++) {
        size_t n = strlen(text);
        if (*p == 'f') snprintf(text + n, sizeof(text) - n, " %g", va_arg(ap, double));
        else if (*p == 'l') snprintf(text + n, sizeof(text) - n, " %d", va_arg(ap, int));
        else if (*p == 's') snprintf(text + n, sizeof(text) - n, " %s", va_arg(ap, t_symbol*)->s_name);
        else snprintf(text + n, sizeof(text) - n, " %ld", (long)va_arg(ap, void*));
    }
    va_end(ap);
    logf_("%s%s", fmt, text);
}

// qelem: one at a time
static method qelem_fn;
static void* qelem_arg;
void* qelem_new(void* x, method fn) { qelem_arg = x; qelem_fn = fn; return boxes; }
void qelem_set(t_qelem* q) { logf_("qelem_set"); }
void qelem_unset(t_qelem* q) {}
void qelem_free(t_qelem* q) {}

static short on_main = 1;
short systhread_ismainthread(void) { return on_main; }
t_max_err systhread_mutex_new(t_systhread_mutex* m, long flags) { *m = (t_systhread_mutex)boxes; return 0; }
long systhread_mutex_lock(t_systhread_mutex m) { balance++; return 0; }
long systhread_mutex_unlock(t_systhread_mutex m) { balance--; return 0; }
// Threads run to their end at once.
long systhread_create(method fn, void* arg, long stack, long priority, long flags, t_systhread* out)
{
    pthread_t thread;
    if (pthread_create(&thread, NULL, (void* (*)(void*))fn, arg)) return 1;
    pthread_join(thread, NULL);
    logf_("thread");
    return 0;
}
long systhread_detach(t_systhread thread) { return 0; }
void systhread_exit(long status) {}
t_max_err systhread_mutex_free(t_systhread_mutex m) { return 0; }

// buffer~: 2 frames, 2 channels
static float samples[4] = {0, 1, 2, 3};
t_buffer_ref* buffer_ref_new(t_object* x, t_symbol* name)
{
    int* r = calloc(1, sizeof(FBox));
    balance++;
    *r = K_BUFFER_REF;
    return (t_buffer_ref*)r;
}
// "deleted" makes the buffer~ unreachable through this ref. The flag is in the
// ref, so notifying a freed one is a use-after-free.
t_max_err buffer_ref_notify(t_buffer_ref* r, t_symbol* s, t_symbol* msg, void* sender, void* data)
{
    logf_("notify");
    if (msg == gensym("deleted")) ((int*)r)[1] = 1;
    return 0;
}
t_buffer_obj* buffer_ref_getobject(t_buffer_ref* r) { return ((int*)r)[1] ? NULL : (t_buffer_obj*)r; }
t_max_err buffer_getinfo(t_buffer_obj* b, t_buffer_info* i)
{
    memset(i, 0, sizeof(*i));
    i->b_name = gensym("buf");
    i->b_samples = samples;
    i->b_frames = 2;
    i->b_nchans = 2;
    i->b_size = 4;
    i->b_sr = 48000;
    return 0;
}
float* buffer_locksamples(t_buffer_obj* b) { balance++; return samples; }
void buffer_unlocksamples(t_buffer_obj* b) { balance--; }
t_max_err buffer_setdirty(t_buffer_obj* b) { logf_("dirty"); return 0; }

// table: storage that moves when fake.table(n) resizes it
static long* table_data = NULL;
static long table_size = 0;
short table_get(t_symbol* s, long*** h, long* n) { *h = &table_data; *n = table_size; return table_data == NULL; }
short table_dirty(t_symbol* s) { return 0; }

// files: every text file holds "text"
t_handle sysmem_newhandle(t_ptr_size n) { balance++; t_handle h = malloc(sizeof(char*)); *h = NULL; return h; }
void sysmem_freehandle(t_handle h) { balance--; free(*h); free(h); }
t_ptr_size sysmem_handlesize(t_handle h) { return *h ? 5 : 0; }
t_max_err sysfile_readtextfile(t_filehandle f, t_handle h, t_ptr_size max, t_sysfile_text_flags flags)
{
    if (!(flags & TEXT_NULL_TERMINATE)) abort();
    *h = malloc(5);
    memcpy(*h, "text", 5);
    return 0;
}

// transport
void* itm_getglobal(void) { return boxes; }
static double tempo = 120;
double itm_gettempo(t_itm* x) { return tempo; }
t_max_err object_attr_setfloat(void* x, t_symbol* s, t_atom_float v) { if (s != gensym("tempo")) abort(); tempo = v; return 0; }
static double fake_now = 12.5;
static double clock_at = -1;  // when the last clock set is due; -1: unset
typedef struct { int kind; method fn; void* arg; } FClock;
static FClock clocks[64];
static int nclocks = 0;       // the last is clocks[nclocks - 1]
static FClock* clock_due;     // the last clock set
void clock_getftime(double* t) { *t = fake_now; }
t_clock* clock_new(void* x, method fn) { clocks[nclocks] = (FClock){K_BOX, fn, x}; return (t_clock*)&clocks[nclocks++]; }
void clock_fdelay(t_clock* c, double ms) { clock_at = fake_now + ms; clock_due = (FClock*)c; }
void clock_unset(t_clock* c) { if (clock_due == (FClock*)c) clock_at = -1; }
void freeobject(void* x) {}  // clocks: static storage
long outlet_count(t_object* x) { return 2; }
void* outlet_nth(t_object* x, long i) { return (char*)x + i; }
float sys_getsr(void) { return 48000; }
int sys_getblksize(void) { return 64; }
int sys_getdspstate(void) { return 1; }
double itm_tickstoms(t_itm* x, double ticks) { return ticks * 2; }
void itm_seek(t_itm* x, double from, double to, long chase) { logf_("seek %g %g %ld", from, to, chase); }
void itm_tickstobarbeatunits(t_itm* x, double t, long* bars, long* beats, double* units, char pos)
{
    *bars = 1;
    *beats = 2;
    *units = t;
}
void itm_gettimesignature(t_itm* x, long* num, long* denom) { *num = 3; *denom = 4; }

// ----------------------------------------------------------------------------
// `fake` module: what the tests use to see and drive the fakes

static bool fake_log_(int argc, py_Ref argv)  // log and clear
{
    py_newstr(py_retval(), fake_log);
    fake_log[0] = 0;
    return true;
}
static bool fake_fire(int argc, py_Ref argv)  // run the last qelem
{
    ((void (*)(void*))qelem_fn)(qelem_arg);
    py_newnone(py_retval());
    return true;
}
static bool fake_box(int argc, py_Ref argv) { py_newint(py_retval(), (py_i64)boxes); return true; }
static bool fake_refuse_cords(int argc, py_Ref argv) { cords_refused = py_tobool(py_arg(0)); py_newnone(py_retval()); return true; }
static bool fake_bind(int argc, py_Ref argv)  // name, bound or not
{
    static t_object receiver;
    receiver.o_magic = MAGIC;
    gensym(py_tostr(py_arg(0)))->s_thing = py_tobool(py_arg(1)) ? &receiver : NULL;
    py_newnone(py_retval());
    return true;
}
static bool fake_new_hashtab(int argc, py_Ref argv)  // as Max makes them: a number and other code's memory
{
    t_hashtab* h = hashtab_new(0);
    hashtab_storelong(h, gensym("n"), 5);
    hashtab_storeflags(h, gensym("mem"), (t_object*)sysmem_newptr(4), OBJ_FLAG_MEMORY);
    py_newint(py_retval(), (py_i64)h);
    return true;
}
static bool fake_new_linklist(int argc, py_Ref argv)
{
    t_linklist* l = linklist_new();
    linklist_flags(l, OBJ_FLAG_DATA);
    py_newint(py_retval(), (py_i64)l);
    return true;
}
static bool fake_boxes_freed(int argc, py_Ref argv) { py_newint(py_retval(), boxes_freed); return true; }
static bool fake_table(int argc, py_Ref argv)  // resize the table; 0 deletes it
{
    PY_CHECK_ARG_TYPE(0, tp_int);
    free(table_data);
    table_size = (long)py_toint(py_arg(0));
    table_data = table_size ? calloc(table_size, sizeof(long)) : NULL;
    py_newnone(py_retval());
    return true;
}

static bool fake_outlets(int argc, py_Ref argv)
{
    void* outlets[] = {boxes, boxes + 1};
    outlets_new(py_retval(), outlets, 2);
    return true;
}
static bool fake_detach(int argc, py_Ref argv)
{
    outlets_detach(py_arg(0));
    py_newnone(py_retval());
    return true;
}

static bool fake_notify(int argc, py_Ref argv)  // (owner, message)
{
    PY_CHECK_ARG_TYPE(0, tp_int);
    PY_CHECK_ARG_TYPE(1, tp_str);
    buffers_notify((void*)py_toint(py_arg(0)), gensym("buf"), gensym(py_tostr(py_arg(1))), NULL, NULL);
    py_newnone(py_retval());
    return true;
}
static bool fake_main(int argc, py_Ref argv)  // on the main thread or not
{
    on_main = py_tobool(py_arg(0));
    py_newnone(py_retval());
    return true;
}
static bool fake_tick(int argc, py_Ref argv)  // fire the last clock made, freed or not
{
    ((void (*)(void*))clocks[nclocks - 1].fn)(clocks[nclocks - 1].arg);
    py_newnone(py_retval());
    return true;
}
static bool fake_advance(int argc, py_Ref argv)  // to a time, firing the clock when due
{
    double end = py_tofloat(py_arg(0));
    while (clock_at >= 0 && clock_at <= end) {
        fake_now = clock_at;
        clock_at = -1;
        ((void (*)(void*))clock_due->fn)(clock_due->arg);
    }
    fake_now = end;
    py_newbool(py_retval(), clock_at >= 0);
    return true;
}
static bool fake_preset(int argc, py_Ref argv)  // storing or not
{
    api_set_preset_storing(py_tobool(py_arg(0)));
    py_newnone(py_retval());
    return true;
}
static bool fake_free_owner(int argc, py_Ref argv)
{
    PY_CHECK_ARG_TYPE(0, tp_int);
    buffers_release((void*)py_toint(py_arg(0)));
    inlets_release((void*)py_toint(py_arg(0)));
    schedule_release((void*)py_toint(py_arg(0)));
    py_newnone(py_retval());
    return true;
}
static bool fake_set_this(int argc, py_Ref argv)  // returns the previous pointer
{
    PY_CHECK_ARG_TYPE(0, tp_int);
    py_newint(py_retval(), (py_i64)api_set_this((void*)py_toint(py_arg(0))));
    return true;
}

static void* fake_outlet(void* x, int i) { return (char*)0x100 + i; }

// ----------------------------------------------------------------------------
// tests: each is Python run in __main__, with raises(exc, fn, *args) defined

static const char* PRELUDE =
    "import api, fake, gc\n"
    "def raises(exc, fn, *args):\n"
    "    try:\n"
    "        fn(*args)\n"
    "    except exc:\n"
    "        return True\n"
    "    return False\n";

static const struct { const char* name; const char* code; } TESTS[] = {
{"post_percent",
 "assert api.post('100% %s%n') is None\n"
 "assert fake.log() == 'post 100% %s%n;'\n"
 "assert api.error('%s') is None\n"
 "assert fake.log() == 'error %s;'\n"
 "print('50% %s')\n"
 "assert '50% %s' in fake.log()\n"
 "api.External(1).post('%s%n')\n"
 "assert fake.log() == 'post %s%n;'\n"},
{"api_read_only",
 "def assign(): api.foo = 1\n"
 "def replace(): api.post = None\n"
 "def delete(): del api.post\n"
 "post = api.post\n"
 "for fn in (assign, replace, delete):\n"
 "    assert raises(AttributeError, fn)\n"
 "assert raises(AttributeError, setattr, api, 'foo', 1)\n"
 "assert raises(AttributeError, delattr, api, 'post')\n"
 "assert not hasattr(api, 'foo') and api.post is post\n"
 "try:\n"
 "    api.foo = 1\n"
 "except AttributeError as e:\n"
 "    assert str(e) == \"module 'api' is read-only: cannot change 'foo'\", str(e)\n"
 // other modules, and objects of the api, are as before
 "import math\n"
 "math.foo = 1\n"
 "assert math.foo == 1\n"
 "del math.foo\n"
 "assert raises(AttributeError, delattr, math, 'foo')\n"
 "assert raises(TypeError, setattr, math, '__dict__', {})\n"
 "a = api.Atom(1)\n"
 "a.value = 2\n"
 "assert a.value == 2\n"},
{"symbol_eq",
 "s = api.Symbol('a')\n"
 "assert s == api.Symbol('a')\n"
 "assert s == 'a'\n"
 "assert not (s == api.Symbol('b'))\n"
 "assert not (s == 1)\n"},
{"atom_values",
 "assert api.Atom(True).value == 1\n"
 "assert api.Atom(api.Symbol('x')).value == 'x'\n"
 "assert api.Atom(api.Atom(2.5)).value == 2.5\n"
 "assert raises(TypeError, api.Atom, None)\n"
 "a = api.Atom()\n"
 "a.value = False\n"
 "assert a.value == 0\n"
 "assert api.atom_getlong(api.Atom(3)) == 3\n"
 "assert raises(TypeError, api.atom_getlong, 3)\n"},
{"atomarray",
 "a = api.AtomArray()\n"
 "assert len(a) == 0 and a.to_list() == [] and a.to_ints() == []\n"
 "assert len(api.AtomArray([])) == 0\n"
 "a.append(1)\n"
 "a.append(2.5)\n"
 "a.append('s')\n"
 "a.append(api.Atom(4))\n"
 "assert a.to_list() == [1, 2.5, 's', 4]\n"
 "assert api.AtomArray([7]).to_list() == [7]\n"
 "a[1] = 9\n"
 "assert a[1].value == 9 and len(a) == 4\n"
 "assert raises(TypeError, a.append, None)\n"},
{"atomarray_convert",
 "a = api.AtomArray([1, 2.5])\n"
 "assert a.to_ints() == [1, 2]\n"
 "assert a.to_floats() == [1.0, 2.5]\n"
 "assert api.AtomArray(['x', 'y']).to_symbols() == ['x', 'y']\n"
 "assert a.to_text() == '1 2'\n"
 "assert api.atom_gettext(a) == '1 2'\n"},
{"errors_raise",
 "assert raises(TypeError, api.atom_gettext, 'x')\n"
 "assert raises(RuntimeError, api.parse, 'bad')\n"
 "assert raises(RuntimeError, api.AtomArray.from_parse, 'bad')\n"
 "assert raises(RuntimeError, api.object_unregister, 1)\n"
 "assert raises(RuntimeError, api.Outlet().bang)\n"
 "assert api.parse('ok').to_list() == ['ok']\n"},
{"outlet",
 "o = api.Outlet(1, '')\n"
 "assert fake.log() == 'dynlet_begin;outlet_append NULL;dynlet_end;'\n"
 "o.bang()\n"
 "o.int(5)\n"
 "o.float(3)\n"
 "o.float(1.5)\n"
 "o.list(api.AtomArray([1, 2]))\n"
 "o.anything('note', api.AtomArray([60]))\n"
 "o.anything(api.Symbol('note'), api.AtomArray([60]))\n"
 "assert fake.log() == 'bang;int 5;float 3;float 1.5;list - 1 2;any note 60;any note 60;'\n"
 "assert raises(TypeError, o.int, 1.5)\n"
 "assert raises(TypeError, o.list, 1)\n"
 "assert raises(TypeError, o.list, [1, None])\n"
 "assert raises(TypeError, o.anything)\n"
 "assert raises(TypeError, o.anything, 'x', [1], 2)\n"
 "assert raises(ValueError, o.list, [0] * 32768)\n"
 "assert fake.log() == ''\n"
 "o.list([1, 2.5, 'a', True, api.Symbol('s'), api.Atom(7)])\n"
 "o.list((1, 2))\n"
 "o.anything('note', 60, 0.5, 'on')\n"
 "o.anything('note', [60, 100])\n"
 "assert fake.log() == 'list - 1 2.5 a 1 s 7;list - 1 2;any note 60 0.5 on;any note 60 100;'\n"
 "o.list([])\n"
 "o.anything('play')\n"
 "assert fake.log().count(';') == 2\n"
 "assert raises(TypeError, o.anything, 1, api.AtomArray())\n"
 "w = api.Outlet()\n"
 "assert w.pointer() == 0\n"
 "w.wrap(o.pointer())\n"
 "assert w.pointer() == o.pointer()\n"
 "assert raises(ValueError, w.wrap, 0)\n"
 "assert raises(ValueError, api.Outlet, 0, '')\n"},
{"outlets_detach",              // pktpy_ext's self._outlets
 "a, b = t = fake.outlets()\n"
 "b.anything('play', 1)\n"
 "assert fake.log() == 'any play 1;'\n"
 "fake.detach(t)\n"
 "assert raises(RuntimeError, a.bang) and raises(RuntimeError, b.list, [1])\n"
 "assert fake.log() == ''\n"},
{"int_as_float",
 "b = api.Box()\n"
 "b.wrap(fake.box())\n"
 "b.set_rect(10, 20, 100.5, 50)\n"
 "assert b.get_rect() == [10.0, 20.0, 100.5, 50.0]\n"
 "p = api.Patcher()\n"
 "p.wrap(1)\n"
 "p.set_rect(1, 2, 3, 4)\n"
 "api.send_float(1, 3)\n"
 "assert fake.log() == 'rect 1 2 3 4;mess float 3;'\n"
 "assert raises(TypeError, b.set_rect, 'x', 0, 0, 0)\n"},
{"itm",
 "t = api.ITM()\n"
 "assert t.tickstoms(480) == 960.0\n"
 "assert t.tickstobbu(480) == (1, 2, 480.0)\n"
 "assert t.gettimesignature() == (3, 4)\n"
 "t.seek(0, 10)\n"
 "t.seek(0, 10, 0)\n"
 "assert fake.log() == 'seek 0 10 1;seek 0 10 0;'\n"
 "assert api.ITM(fake.box()).is_valid()\n"
 "assert raises(TypeError, t.settimesignature, 3.0, 4)\n"},
{"tempo_and_audio_state",
 "t = api.ITM()\n"
 "assert t.tempo == 120.0\n"
 "t.tempo = 90\n"
 "assert t.tempo == 90.0\n"
 "def set_tempo(v): t.tempo = v\n"
 "assert raises(ValueError, set_tempo, 0) and raises(ValueError, set_tempo, float('nan'))\n"
 "assert raises(TypeError, set_tempo, 'x') and t.tempo == 90.0\n"
 "assert api.clock_getftime() == 12.5 and api.sys_getsr() == 48000.0\n"
 "assert api.sys_getblksize() == 64 and api.sys_getdspstate() is True\n"},
{"send",
 "assert api.send('r', 1) is False and fake.log() == ''\n"
 "fake.bind('r', True)\n"
 "sent = []\n"
 "for args in ((), (5,), (2.5,), (1, 'a'), ('note', 60, 0.5), ('go',), ([5],), (['x', 1],), ([],),\n"
 "             (api.AtomArray([1, 2]),), (True,), (api.Symbol('s'),)):\n"
 "    assert api.send(api.Symbol('r'), *args) is True\n"
 "assert raises(TypeError, api.send, 'r', None) and raises(TypeError, api.send, 1)\n"
 "assert raises(TypeError, api.send)\n"
 "fake.bind('r', False)\n"
 "assert raises(TypeError, api.send, 'r', None)\n"
 "log = fake.log()\n"
 "assert log == ('mess bang;mess int 5;mess float 2.5;mess list 1 a;mess note 60 0.5;mess go;mess list 5;' +\n"
 "               'mess x 1;mess bang;mess list 1 2;mess int 1;mess s;'), log\n"},
{"qelem",
 "got = []\n"
 "def cb(): got.append('ran')\n"
 "q = api.Qelem(cb)\n"
 "del cb\n"
 "gc.collect()\n"
 "q.set()\n"
 "assert q.is_set()\n"
 "fake.fire()\n"
 "assert got == ['ran'] and not q.is_set()\n"
 "q2 = api.Qelem(lambda d: got.append(d), {'k': 1})\n"
 "gc.collect()\n"
 "fake.fire()\n"
 "assert got[1] == {'k': 1}\n"
 "def again(): q3.set()\n"
 "q3 = api.Qelem(again)\n"
 "fake.fire()\n"
 "assert q3.is_set()\n"
 "q4 = api.Qelem(lambda: 1 // 0)\n"
 "fake.fire()\n"
 "assert 'ZeroDivisionError' in fake.log()\n"
 "assert raises(TypeError, api.Qelem, 3)\n"},
{"sysmutex",
 "m = api.SysMutex()\n"
 "assert raises(RuntimeError, m.__init__)\n"
 "m.lock()\n"
 "assert raises(RuntimeError, m.lock) and m.is_locked()\n"
 "m.unlock()\n"
 "assert raises(ValueError, m.unlock)\n"},
{"dictionary",
 "d = api.Dictionary()\n"
 "d['i'] = 1\n"
 "d['f'] = 1.5\n"
 "d['s'] = 'str'\n"
 "d['b'] = True\n"
 "d['a'] = api.Atom(4)\n"
 "d['y'] = api.Symbol('sym')\n"
 "assert [d[k] for k in ('i', 'f', 's', 'b', 'a', 'y')] == [1, 1.5, 'str', 1, 4, 'sym']\n"
 "d['l'] = [1, 2]\n"
 "d['e'] = []\n"
 "assert d['l'].to_list() == [1, 2] and d.get('l').to_list() == [1, 2]\n"
 "assert len(d['e']) == 0\n"
 "assert raises(KeyError, lambda: d['none'])\n"
 "assert d.get('none') is None and d.get('none', 5) == 5\n"
 "assert d.getfloat('none', 2) == 2.0\n"
 "d['null'] = None\n"
 "assert d['null'] is None and 'null' in d\n"
 "assert raises(TypeError, d.__setitem__, 'x', api)\n"
 "assert 'x' not in d\n"},
{"dictionary_convert",
 "v = {'i': 1, 'f': 0.5, 's': 'a b', 'z': None, 'l': [1, 'x', None, [2, []], {'k': [3]}],\n"
 "     'one': [1], 'e': [], 'd': {'d': {'d': {}}}}\n"
 "d = api.Dictionary()\n"
 "d['v'] = v\n"
 "assert d.to_dict() == {'v': v}\n"
 "assert d['v']['l'].to_list() == v['l'] and d['v']['d'].to_dict() == {'d': {'d': {}}}\n"
 "d['t'] = (1, (2, True))\n"
 "assert d['t'].to_list() == [1, [2, 1]]\n"
 "copy = d['t'].duplicate()\n"
 "e = api.Dictionary()\n"
 "e.update({'sub': d, 'arr': [d['t'], d['v']]})\n"
 "d.clear()\n"
 "assert e['sub']['v'].to_dict() == v and e['arr'].to_list() == [[1, [2, 1]], v]\n"
 "assert copy.to_list() == [1, [2, 1]]\n"},
{"dictionary_update",
 "d = api.Dictionary()\n"
 "d.update({'a': 1, 'b': {'x': 1}})\n"
 "d.update({'b': {'y': 2}, 'c': 3})\n"
 "assert d.to_dict() == {'a': 1, 'b': {'y': 2}, 'c': 3}\n"
 "d.update({})\n"
 "loop = [1]\n"
 "loop.append(loop)\n"
 "ring = {}\n"
 "ring['r'] = ring\n"
 "for bad, exc in (({'a': 9, 'z': api}, TypeError), ({'a': 9, 1: 2}, TypeError), (ring, ValueError),\n"
 "                 ({'a': [[1], loop]}, ValueError), ([1], TypeError), ({'a': [{'k': [api]}]}, TypeError)):\n"
 "    assert raises(exc, d.update, bad)\n"
 "assert raises(ValueError, d.__setitem__, 'a', loop)\n"
 "assert raises(TypeError, d.__setitem__, 'a', {'k': api})\n"
 "assert d.to_dict() == {'a': 1, 'b': {'y': 2}, 'c': 3}\n"
 "loop.clear()\n"
 "ring.clear()\n"},
{"dictionary_named",
 "a = api.Dictionary('shared')\n"
 "b = api.Dictionary(api.Symbol('shared'))\n"
 "assert a.name == 'shared' and api.Dictionary().name is None\n"
 "a['x'] = {'y': 1}\n"
 "assert b['x']['y'] == 1 and repr(b) == \"Dictionary('shared', entries=1)\"\n"
 "sub = b['x']\n"
 "del a, b\n"
 "gc.collect()\n"
 "sub['y'] = 2\n"          // sub keeps the shared dict alive
 "assert api.Dictionary('shared')['x']['y'] == 2\n"
 "c = api.Dictionary('shared')\n"
 "c.read('ok.json', 0)\n"  // the contents change for every holder
 "assert api.Dictionary('shared').to_dict() == {'file': 1}\n"
 "assert raises(RuntimeError, sub.keys)\n"
 "d = api.Dictionary()\n"
 "d['copy'] = c\n"
 "c['file'] = 2\n"
 "assert d['copy']['file'] == 1\n"
 "assert raises(ValueError, c.__setitem__, 'me', api.Dictionary('shared'))\n"
 "own = api.Dictionary()\n"
 "c['own'] = own\n"
 "own['z'] = 3\n"
 "assert c['own']['z'] == 3\n"
 "del c, sub, own\n"
 "gc.collect()\n"
 "assert len(api.Dictionary('shared')) == 0\n"
 "assert raises(ValueError, api.Dictionary, '') and raises(TypeError, api.Dictionary, 1)\n"
 "assert raises(TypeError, api.Dictionary, 'a', 'b')\n"
 "assert raises(RuntimeError, d['copy'].__init__, 'n')\n"},
{"dictionary_ownership",
 "d = api.Dictionary()\n"
 "sub = api.Dictionary()\n"
 "sub['x'] = 1\n"
 "d['sub'] = sub\n"
 "sub['y'] = 2\n"
 "assert d['sub']['y'] == 2\n"
 "arr = api.AtomArray([1])\n"
 "d['arr'] = arr\n"
 "e = api.Dictionary()\n"
 "e['sub'] = sub\n"          // owned by d: copied by dictionary_clone
 "e['arr'] = arr\n"
 "nested = d['sub']\n"
 "del d, e, sub\n"
 "gc.collect()\n"
 "assert nested['x'] == 1 and arr.to_list() == [1]\n"
 "assert raises(ValueError, nested.__setitem__, 'me', nested)\n"},
{"dictionary_stale_child",
 "def make():\n"
 "    d = api.Dictionary()\n"
 "    d['sub'] = api.Dictionary()\n"
 "    d['sub']['in'] = api.Dictionary()\n"
 "    d['arr'] = [1, 2]\n"
 "    return d, d['sub'], d['sub']['in'], d['arr']\n"
 "def stale(sub, inner, arr):\n"
 "    for fn in (sub.keys, inner.keys, arr.to_list, arr.clear, sub.clear):\n"
 "        assert raises(RuntimeError, fn)\n"
 "    assert raises(RuntimeError, repr, sub) and raises(RuntimeError, len, arr)\n"
 "    assert raises(RuntimeError, api.atom_gettext, arr)\n"
 "    assert raises(RuntimeError, api.send_message, 1, 'x', arr)\n"
 "    o = api.Outlet(1, '')\n"
 "    assert raises(RuntimeError, o.list, arr)\n"
 "    assert raises(RuntimeError, o.anything, 'x', arr)\n"
 "    e = api.Dictionary()\n"
 "    assert raises(RuntimeError, e.__setitem__, 'k', sub)\n"
 "    assert raises(RuntimeError, e.__setitem__, 'k', arr)\n"
 "d, sub, inner, arr = make()\n"
 "assert len(inner) == 0 and len(arr) == 2\n"
 "d.clear()\n"
 "stale(sub, inner, arr)\n"
 "d, sub, inner, arr = make()\n"
 "d.delete('sub')\n"
 "d.delete('arr')\n"
 "stale(sub, inner, arr)\n"
 "d, sub, inner, arr = make()\n"
 "d['sub'] = 1\n"
 "d['arr'] = [3]\n"
 "stale(sub, inner, arr)\n"
 "assert d['arr'].to_list() == [3]\n"},
{"dictionary_store_again",
 "d = api.Dictionary()\n"
 "sub = api.Dictionary()\n"
 "arr = api.AtomArray([1])\n"
 "d['sub'] = sub\n"
 "d['arr'] = arr\n"
 "d['sub'] = sub\n"          // the same entry: a no-op
 "d['arr'] = arr\n"
 "sub['x'] = 1\n"
 "arr.append(2)\n"
 "assert d['sub']['x'] == 1 and d['arr'].to_list() == [1, 2]\n"
 "assert raises(ValueError, sub.__setitem__, 'up', d)\n"},
{"exit_raises",
 "assert raises(SystemExit, exit)\n"
 "assert raises(SystemExit, exit, 2)\n"
 "assert raises(TypeError, exit, 'x')\n"},
{"dictionary_read_fails",
 "d = api.Dictionary()\n"
 "d['x'] = 1\n"
 "assert raises(RuntimeError, d.read, 'missing', 0)\n"
 "assert d['x'] == 1\n"},
{"unpack_many_args",  // pocketpy 2.2.1 overflowed a 64-slot buffer
 "def f(*a, **k): return a, k\n"
 "def g(a, *b, c=0): return a, b, c\n"
 "class C:\n"
 "    def __init__(self, *a, **k): self.a = a; self.k = k\n"
 "    def m(self, *a): return a\n"
 "def gen(*a):\n"
 "    for i in a: yield i\n"
 "for n in [0, 1, 62, 63, 64, 65, 200, 5000]:\n"
 "    x = list(range(n))\n"
 "    t = tuple(x)\n"
 "    kw = {'k' + str(i): i for i in x}\n"
 "    assert f(*x) == (t, {}) and (n == 5000 or f(*t, **kw) == (t, kw))\n"
 "    assert f(*x, 'end') == (t + ('end',), {})\n"
 "    assert g('a', *x, c=3) == ('a', t, 3)\n"
 "    assert C(*x).a == t and (n == 5000 or C(**kw).k == kw)\n"
 "    assert C().m(*x, *[1, 2]) == t + (1, 2)\n"
 "    assert list(gen(*x)) == x\n"
 "    if n > 1: assert max(*x) == n - 1\n"
 "def fails(fn):\n"
 "    try:\n"
 "        fn()\n"
 "    except RecursionError:\n"
 "        return True\n"
 "    return False\n"
 "big = list(range(20000))\n"
 "bigkw = {str(i): i for i in range(20000)}\n"
 "mid = list(range(8000))\n"
 "assert fails(lambda: f(*big)) and fails(lambda: f(*big, *big))\n"
 "assert fails(lambda: f(**bigkw)) and fails(lambda: C(*big))\n"
 "assert len(f(*mid)[0]) == 8000\n"
 "def deep(n, fn):\n"
 "    if n == 0: return fn()\n"
 "    return deep(n - 1, fn)\n"
 "some = list(range(100))\n"
 "def at_depth(fn):\n"  // fill the stack to every level, then call
 "    for n in range(0, 900, 7):\n"
 "        try:\n"
 "            deep(n, fn)\n"
 "        except RecursionError:\n"
 "            pass\n"
 "at_depth(lambda: f(*mid))\n"
 "at_depth(lambda: C(*mid))\n"
 "at_depth(lambda: C(*some))\n"},
{"int_and_float_methods",  // pocketpy 2.2.1 ignored __int__ and __float__
 "A = api.Atom\n"
 "assert int(A(42)) == 42 and int(A(3.7)) == 3 and int(A(-3.7)) == -3 and int(A('12')) == 12\n"
 "assert type(int(A(3.7))) is int and type(float(A(2))) is float\n"
 "assert float(A(2)) == 2.0 and float(A(0.5)) == 0.5 and float(A('1.5')) == 1.5\n"
 "assert int(A(2 ** 40)) == 2 ** 40 and int(A(True)) == 1\n"
 "assert raises(ValueError, int, A('abc')) and raises(ValueError, float, A('abc'))\n"
 "class N:\n"
 "    def __init__(self, v): self.v = v\n"
 "    def __int__(self): return self.v\n"
 "    def __float__(self): return self.v\n"
 "class M(N): pass\n"
 "assert int(M(7)) == 7 and float(M(0.5)) == 0.5\n"
 "assert raises(TypeError, int, N('x')) and raises(TypeError, float, N(1))\n"
 "class E:\n"
 "    def __int__(self): raise KeyError('e')\n"
 "assert raises(KeyError, int, E()) and raises(TypeError, float, E())\n"
 "for bad in (None, [], object()):\n"
 "    assert raises(TypeError, int, bad) and raises(TypeError, float, bad)\n"
 "assert raises(TypeError, int, N(7), 10)\n"
 "assert int('ff', 16) == 255 and int(2.9) == 2 and float('2') == 2.0 and int() == 0\n"},
{"atom_str",
 "assert str(api.Atom(42)) == '42' and str(api.Atom(2.5)) == '2.5'\n"
 "assert str(api.Atom('a')) == 'a'\n"},
{"hashtab_convert",
 "v = {'i': 1, 'z': 0, 'f': 0.5, 's': 'text'}\n"
 "h = api.Hashtab()\n"
 "assert h.to_dict() == {}\n"
 "h.update(v)\n"
 "assert h.to_dict() == v and h.to_dict(None) == v\n"
 "for bad in ({'i': 9, 'x': None}, {'i': 9, 'x': [1]}, {'i': 9, 1: 2}, [1]):\n"
 "    assert raises(TypeError, h.update, bad)\n"
 "assert h.to_dict() == v\n"
 "o = api.Object()\n"
 "o.wrap(fake.box())\n"
 "h.clear()\n"
 "h.update({'o': o, 'null': 0, 's': 'text'})\n"
 "assert h.to_dict() == {'o': fake.box(), 'null': 0, 's': 'text'}\n"
 "d = h.to_dict(api.Object)\n"
 "assert type(d['o']) is api.Object and d['o'].pointer() == fake.box()\n"
 "assert d['null'] is None and d['s'] == 'text'\n"
 "assert raises(TypeError, h.to_dict, 1) and raises(AttributeError, h.to_dict, dict)\n"
 "assert raises(TypeError, h.to_dict, api.Object, 1)\n"},
{"wrap_owned",  // the runner checks that everything is freed once
 "h = api.Hashtab()\n"
 "h.wrap(fake.new_hashtab(), owned=True)\n"
 "assert isinstance(h['mem'], int) and h.to_dict()['n'] == 5\n"
 "h.wrap(h.pointer())\n"       // its own pointer: still owned, still valid
 "assert h['n'] == 5\n"
 "h.wrap(fake.new_hashtab(), True)\n"   // frees the first
 "borrowed = api.Hashtab()\n"
 "borrowed.wrap(h.pointer())\n"
 "own = api.Hashtab()\n"
 "own['f'] = 0.5\n"
 "own.wrap(own.pointer())\n"
 "assert own['f'] == 0.5\n"
 "l = api.Linklist()\n"
 "l.wrap(fake.new_linklist(), owned=True)\n"
 "l.wrap(l.pointer(), owned=False)\n"
 "l.append(16)\n"
 "assert l.to_list() == [16]\n"
 "l.wrap(fake.new_linklist(), owned=True)\n"
 "assert raises(ValueError, l.wrap, 0) and raises(TypeError, l.wrap, 16, 1)\n"
 "assert raises(TypeError, h.wrap, 'x') and raises(ValueError, h.wrap, 0)\n"},
{"linklist_convert",
 "p = api.Patcher()\n"
 "p.wrap(1)\n"
 "boxes = p.get_boxes()\n"
 "ptrs = boxes.to_list()\n"
 "assert ptrs == [boxes[0], boxes[1], boxes[2]]\n"
 "wrapped = boxes.to_list(api.Box)\n"
 "assert [type(b) for b in wrapped] == [api.Box] * 3 and [b.pointer() for b in wrapped] == ptrs\n"
 "l = api.Linklist()\n"
 "assert l.to_list() == []\n"
 "o = api.Object()\n"
 "o.wrap(ptrs[2])\n"
 "l.extend([ptrs[0], wrapped[1]])\n"
 "l.extend((o,))\n"
 "assert l.to_list() == ptrs\n"
 "assert raises(TypeError, l.extend, [ptrs[0], 'x']) and raises(TypeError, l.extend, 5)\n"
 "assert len(l) == 3\n"
 "class Bad:\n"
 "    def wrap(self, ptr): raise KeyError('no')\n"
 "assert raises(KeyError, l.to_list, Bad) and raises(AttributeError, l.to_list, int)\n"
 "class Mine:\n"
 "    def wrap(self, ptr):\n"
 "        gc.collect()\n"      // the results so far must survive
 "        self.ptr = [ptr]\n"
 "assert [m.ptr[0] for m in l.to_list(Mine)] == ptrs\n"
 "l.append(0)\n"
 "assert l.to_list(api.Box)[3] is None\n"
 "names = api.Linklist()\n"
 "names.extend([api.Symbol('a').pointer(), api.Symbol('b').pointer()])\n"
 "assert [s.name for s in names.to_list(api.Symbol)] == ['a', 'b']\n"
 "assert raises(ValueError, api.Symbol().wrap, 0)\n"},
{"hashtab_clear",
 "h = api.Hashtab()\n"
 "h['a'] = 1\n"
 "h['b'] = 'text'\n"
 "h.clear()\n"
 "assert len(h) == 0 and h.keys() == []\n"},
{"hashtab",
 "h = api.Hashtab()\n"
 "h['zero'] = 0\n"
 "h['f'] = 1.9\n"
 "h['s'] = 'str'\n"
 "h['b'] = True\n"
 "assert [h[k] for k in ('zero', 'f', 's', 'b')] == [0, 1.9, 'str', 1]\n"
 "assert h.lookup('f') == 1.9 and h.lookup('none', 3) == 3\n"
 "h['f'] = 2\n"
 "assert h['f'] == 2\n"
 "assert h.keys() == ['zero', 'f', 's', 'b']\n"
 "o = api.Object()\n"
 "o.wrap(fake.box())\n"
 "h['o'] = o\n"
 "assert h['o'] == fake.box()\n"
 "assert raises(KeyError, lambda: h['none'])\n"
 "del h\n"
 "gc.collect()\n"
 "assert fake.boxes_freed() == 0\n"},
{"patcher_traversal",
 "p = api.Patcher()\n"
 "p.wrap(1)\n"
 "assert p.count() == 3\n"
 "b = p.get_boxes()\n"
 "assert len(b) == 3 and b[0] == fake.box()\n"
 "n = p.get_lines()\n"
 "assert len(n) == 2\n"
 "l = api.Linklist()\n"
 "l.append(fake.box())\n"
 "assert raises(TypeError, l.append, 'x')\n"
 "assert raises(TypeError, p.deleteobj, 'x')\n"
 "del b, n, l\n"
 "gc.collect()\n"
 "assert fake.boxes_freed() == 0\n"},
{"patcher_connect",
 "p = api.Patcher()\n"
 "assert raises(RuntimeError, p.connect, 1, 0, 1, 0) and raises(RuntimeError, p.find, 'a')\n"
 "p.wrap(1)\n"
 "ptrs = p.get_boxes()\n"
 "a = api.Box()\n"
 "b = api.Box()\n"
 "a.wrap(ptrs[0])\n"
 "b.wrap(ptrs[1])\n"
 "p.connect(a, 0, b, 1)\n"
 "p.connect(a, 0, b, 1)\n"
 "for args in ((a, 1, b, 0), (a, -1, b, 0), (a, 0, b, 2), (a, 0, b, -1), (a, 2 ** 32, b, 0)):\n"
 "    assert raises(IndexError, p.connect, *args)\n"
 "for args in ((1, 0, b, 0), (a, 0, 1, 0), (a, 0.0, b, 0), (a, 0, b, 'x')):\n"
 "    assert raises(TypeError, p.connect, *args)\n"
 "gone = api.Box()\n"
 "assert raises(ValueError, p.connect, a, 0, gone, 0)\n"
 "gone.wrap(64)\n"            // never read: a stale pointer
 "assert raises(ValueError, p.connect, gone, 0, b, 0)\n"
 "assert p.disconnect(a, 0, b, 1) is True and p.disconnect(a, 0, b, 1) is False\n"
 "fake.refuse_cords(True)\n"
 "refused = raises(RuntimeError, p.connect, a, 0, b, 1)\n"
 "fake.refuse_cords(False)\n"
 "assert refused\n"},
{"box_varname",
 "p = api.Patcher()\n"
 "p.wrap(1)\n"
 "b = api.Box()\n"
 "assert raises(RuntimeError, lambda: b.varname)\n"
 "b.wrap(p.get_boxes()[1])\n"
 "assert b.varname == ''\n"
 "b.varname = 'osc'\n"
 "assert b.varname == 'osc' and p.find('osc').pointer() == b.pointer()\n"
 "assert p.find('nope') is None and raises(ValueError, p.find, '')\n"
 "b.varname = ''\n"
 "e = api.External(1)\n"
 "assert e.get_box().pointer() == p.get_boxes()[0]\n"},
{"object_getattr",
 "o = api.Object()\n"
 "o.wrap(fake.box())\n"
 "assert o.getattr('patching_rect') == [0.5, 1.5, 2.5, 3.5]\n"},
{"constants",
 "assert api.PATH_READ_PERM == 1 and api.PATH_RW_PERM == 3\n"
 "assert api.SYSFILE_FROMSTART != api.SYSFILE_FROMLEOF\n"
 "assert 'PATH_READ_PERM' not in globals()\n"},
{"readtextfile",
 "assert api.sysfile_readtextfile(1) == 'text'\n"},
{"database_params",
 "db = api.Database()\n"
 "db.open('x')\n"
 "fake.log()\n"
 "def sql(*args):\n"
 "    db.query(*args)\n"
 "    return fake.log()\n"
 "Q = chr(39)\n"
 "assert sql('SELECT ?') == 'SELECT ?;'\n"
 "assert sql('SELECT ?', None) == 'SELECT ?;'\n"
 "assert sql('a=?AND b=?', [1, None]) == 'a= 1 AND b= NULL ;'\n"
 "assert sql('a-?', (-1,)) == 'a- -1 ;'\n"
 "assert sql('?', [True]) == ' 1 ;'\n"
 "assert float(sql('?', [2.0])[:-1]) == 2.0 and 'e' in sql('?', [2.0])\n"
 "assert float(sql('?', [0.1])[:-1]) == 0.1\n"
 "assert sql('?', ['it' + Q + 's ?']) == ' ' + Q + 'it' + Q + Q + 's ?' + Q + ' ;'\n"
 "assert sql('?', [bytes([0, 255])]) == ' x' + Q + '00ff' + Q + ' ;'\n"
 "quoted = Q + '?' + Q + Q + '?' + Q + ' \"?\" `?` [?] /* ? */ -- ?\\n'\n"
 "assert sql(quoted + '?', [5]) == quoted + ' 5 ;'\n"
 "assert sql(quoted, []) == quoted + ';'\n"
 "assert sql(Q + '?', []) == Q + '?;'\n"
 "assert raises(ValueError, db.query, '?', [])\n"
 "assert raises(ValueError, db.query, '?', [1, 2])\n"
 "assert raises(ValueError, db.query, '?1', [1])\n"
 "assert raises(ValueError, db.query, '?', [float('inf')])\n"
 "assert raises(ValueError, db.query, '?', ['a' + chr(0)])\n"
 "assert raises(TypeError, db.query, '?', [[1]])\n"
 "assert raises(TypeError, db.query, '?', 'a')\n"
 "assert fake.log() == ''\n"},
{"sysfile_data",
 "fh = api.path_createsysfile('f', 1, 'TEXT')\n"
 "assert api.sysfile_write(fh, 'a longer text') == 13\n"
 "fh = api.path_createsysfile('f', 1, 'TEXT')\n"
 "assert api.sysfile_geteof(fh) == 0\n"
 "data = bytes([97, 0, 195, 169, 255])\n"
 "assert api.sysfile_write(fh, data) == 5\n"
 "assert api.sysfile_write(fh, '') == 0\n"
 "assert raises(TypeError, api.sysfile_write, fh, 1)\n"
 "api.sysfile_setpos(fh, 0, api.SYSFILE_FROMSTART)\n"
 "assert api.sysfile_readbytes(fh, 1000) == data\n"
 "assert api.sysfile_readbytes(fh, 1) == b''\n"
 "assert api.sysfile_read(fh, 1) == ''\n"
 "api.sysfile_setpos(fh, 0, api.SYSFILE_FROMSTART)\n"
 "assert raises(ValueError, api.sysfile_read, fh, 3)\n"
 "assert raises(ValueError, api.sysfile_read, fh, 5)\n"
 "assert raises(ValueError, api.sysfile_read, fh, -1)\n"
 "assert api.sysfile_getpos(fh) == 0\n"
 "s = api.sysfile_read(fh, 4)\n"
 "assert len(s) == 3 and s[1] == chr(0) and s[2] == chr(233)\n"
 "assert raises(ValueError, api.sysfile_read, fh, 1)\n"},
{"external",
 "e = api.External(fake.box())\n"
 "assert e.get_outlet_middle() == 0x101 and e.get_outlet_right() == 0x102\n"
 "assert e.get_name() == 'pktpy'\n"},
{"this",
 "assert raises(RuntimeError, api.this)\n"
 "assert fake.set_this(fake.box()) == 0\n"
 "me = api.this()\n"
 "assert type(me) is api.External and me.get_pointer() == fake.box()\n"
 "p = api.Patcher()\n"
 "p.wrap(me.get_patcher())\n"
 "assert p.pointer() == 0x500\n"
 "assert fake.set_this(0) == fake.box()\n"
 "assert raises(RuntimeError, api.this) and me.is_valid()\n"},
{"buffer",
 "b = api.Buffer()\n"
 "b.ref_new(1, 'buf')\n"
 "b.poke(1, 0, 5)\n"
 "assert b.peek(1, 0) == 5.0\n"
 "i = b.getinfo()\n"
 "assert len(i) == 7 and i[0] == 'buf' and i[2:6] == [2, 2, 4, 48000.0]\n"
 "assert raises(IndexError, b.peek, 2, 0)\n"},
{"buffer_owner",
 "def new(owner):\n"
 "    b = api.Buffer()\n"
 "    b.ref_new(owner, 'buf')\n"
 "    return b\n"
 "a, b, c = new(1), new(1), new(2)\n"
 "fake.notify(1, 'other')\n"
 "assert fake.log() == 'notify;notify;' and len(a.read()) == 2\n"
 "fake.notify(1, 'deleted')\n"      // the buffer~ is gone
 "assert raises(RuntimeError, a.read) and raises(RuntimeError, b.peek, 0, 0)\n"
 "assert len(c.read()) == 2\n"
 "fake.log()\n"
 "b.ref_new(2, 'buf')\n"           // b moves to owner 2
 "fake.notify(1, 'x')\n"
 "assert fake.log() == 'notify;' and len(b.read()) == 2\n"
 "del c\n"
 "gc.collect()\n"                  // a collected Buffer is not notified
 "fake.notify(2, 'x')\n"
 "assert fake.log() == 'notify;'\n"
 "fake.free_owner(2)\n"
 "assert b.is_null() and raises(RuntimeError, b.read)\n"
 "fake.notify(2, 'x')\n"
 "assert fake.log() == ''\n"
 "fake.free_owner(1)\n"
 "assert a.is_null()\n"
 "assert raises(ValueError, new, 0) and raises(ValueError, new, 3)\n"},
{"buffer_bulk",
 "b = api.Buffer()\n"
 "assert raises(RuntimeError, b.read) and raises(RuntimeError, b.write, [1])\n"
 "b.ref_new(1, 'buf')\n"
 "b.write([1, 0.5])\n"
 "b.write((3, 4), channel=1)\n"
 "assert fake.log() == 'dirty;dirty;'\n"
 "assert b.read() == [1.0, 0.5] and b.read(channel=1) == [3.0, 4.0]\n"
 "assert b.read(1) == [0.5] and b.read(0, 1, 1) == [3.0]\n"
 "assert b.read(2) == [] and b.read(count=0) == []\n"
 "assert type(b.read()[0]) is float\n"
 "b.write([9], start=1)\n"
 "b.write([], start=2)\n"
 "assert b.read() == [1.0, 9.0] and b.read(channel=1) == [3.0, 4.0]\n"
 "fake.log()\n"
 "for args in ((3,), (-1,), (0, 3), (1, 2), (0, -1), (0, 1, 2), (0, 1, -1), (1, 2**63 - 1)):\n"
 "    assert raises(IndexError, b.read, *args)\n"
 "for args in (([1, 2, 3],), ([1, 2], 1), ([1], -1), ([1], 3), ([1], 0, 2)):\n"
 "    assert raises(IndexError, b.write, *args)\n"
 "assert raises(TypeError, b.write, [7, 'x']) and raises(TypeError, b.write, 7)\n"
 "assert raises(TypeError, b.read, 0.5) and raises(TypeError, b.read, 0, 'x')\n"
 "assert b.read() == [1.0, 9.0] and fake.log() == ''\n"},   // a failed write writes nothing
{"table_resized",
 "fake.table(1000)\n"
 "t = api.Table()\n"
 "assert t.bind('t')\n"
 "t[999] = 7\n"
 "assert t[999] == 7\n"
 "fake.table(10)\n"
 "assert raises(IndexError, t.get, 999)\n"
 "assert len(t) == 10 and t[9] == 0\n"
 "fake.table(0)\n"
 "assert raises(RuntimeError, t.get, 0)\n"},
{"inlet_outlives_wrapper",
 "i = api.inlet_new(1)\n"
 "del i\n"
 "gc.collect()\n"
 "assert fake.log() == 'dynlet_begin;inlet NULL>NULL;dynlet_end;'\n"
 "i = api.inlet_new(1)\n"
 "i.delete()\n"
 "assert fake.log() == 'dynlet_begin;inlet NULL>NULL;dynlet_end;dynlet_begin;inlet_delete;dynlet_end;'\n"},
{"clock_threads",
 "from pkpy import currentvm\n"
 "got = []\n"
 "c = api.Clock(1, lambda: got.append(currentvm()))\n"
 "fake.main(False)\n"
 "fake.tick()\n"
 "fake.main(True)\n"
 "if currentvm() == 0:\n"                  // VM_MAIN: waits for the main thread
 "    assert got == [] and fake.log() == 'qelem_set;'\n"
 "    fake.fire()\n"
 "assert got == [currentvm()]\n"
 "del c\n"
 "gc.collect()\n"
 "fake.tick()\n"                           // both were on their way when it was freed
 "fake.fire()\n"
 "assert len(got) == 1\n"},
{"off_main_thread",
 "p = api.Patcher()\n"
 "p.wrap(1)\n"
 "b = api.Box()\n"
 "fake.main(False)\n"
 "for args in ((p.count,), (p.newobject, 'x'), (b.get_rect,), (api.proxy_new, 1), (api.inlet_new, 1),\n"
 "             (api.Outlet, 1, ''), (api.locatefile_extended, 'x'), (api.Database().open, 'x')):\n"
 "    assert raises(RuntimeError, *args)\n"
 "assert api.gensym('a') == 'a' and not p.is_null()\n"
 "fake.main(True)\n"
 "assert fake.log() == ''\n"},
{"worker",
 "import pickle, pkpy\n"
 "got = []\n"
 "w = api.Worker('n = 0\\ndef f(xs, k=1):\\n  global n\\n  n += k\\n  return [sum(xs), n]')\n"
 "assert w.pending() == 0 and repr(w) == 'Worker(vm=14, pending=0)'\n"
 "w.call('f', [1, 2], done=got.append)\n"
 "w.call('f', [0.5] * 40000, 4, done=got.append, error=print)\n"
 "w.call('sorted', [3, 1])\n"
 "assert w.pending() == 3 and got == []\n"
 "fake.log()\n"
 "fake.fire()\n"
 "assert got == [[3, 1], [20000.0, 5]] and w.pending() == 0 and fake.log() == '', str(got) + fake.log()\n"
 "fake.fire()\n"                             // set again while it ran
 "xs = [1]\n"                                // copies
 "w.call('list', xs, done=got.append)\n"
 "xs.append(2)\n"
 "fake.fire()\n"
 "assert got[-1] == [1]\n"
 "assert raises(ValueError, pkpy.ComputeThread, 14) and raises(ValueError, pkpy.ComputeThread, 15)\n"
 "for args in ((), (1,)):\n"
 "    assert raises(TypeError, api.Worker, *args) and raises(TypeError, w.call, *args)\n"
 "assert raises(TypeError, lambda: w.call('f', done=3)) and raises(TypeError, w.call, 'f', w)\n"
 "fake.main(False)\n"
 "assert raises(RuntimeError, api.Worker, '')\n"
 "fake.main(True)\n"
 "assert w.pending() == 0\n"},
{"worker_errors",
 "got = []\n"
 "w = api.Worker('def f(): return 1 // 0')\n"
 "w.call('f', done=print, error=got.append)\n"
 "w.call('nope', error=got.append)\n"
 "w.call('lambda: print', error=got.append)\n"
 "w.call('exit', 3, error=got.append)\n"
 "w.call('len', 'ab', done=got.append)\n"
 "fake.fire()\n"
 "for i, s in enumerate(('ZeroDivisionError', 'NameError', 'picklable', 'SystemExit')):\n"
 "    assert s in got[i] or s == 'picklable' and 'pickle' in got[i], got[i]\n"
 "assert got[4:] == [2]\n"
 "fake.log()\n"
 "w.call('f')\n"
 "fake.fire()\n"
 "assert 'f() failed' in fake.log()\n"
 "w.call('len', '', done=lambda n: 1 // n)\n"
 "w.call('len', 'abc', done=got.append)\n"
 "fake.fire()\n"
 "assert 'ZeroDivisionError' in fake.log() and got[-1] == 3 and w.pending() == 0\n"
 "bad = api.Worker('def f(:')\n"
 "bad.call('len', '', done=print, error=got.append)\n"
 "bad.call('len', '', done=print, error=got.append)\n"
 "fake.fire()\n"
 "assert 'SyntaxError' in got[-1] and got[-1] == got[-2]\n"},
{"worker_lifetime",
 "got = []\n"
 "api.Worker('leak = 1').call('len', 'abcd', done=got.append)\n"
 "gc.collect()\n"
 "fake.fire()\n"
 "assert got == [4]\n"
 "gc.collect()\n"
 "w = api.Worker('')\n"                      // the same VM, cleared
 "assert 'vm=14' in repr(w)\n"
 "w.call('leak', error=got.append)\n"
 "fake.fire()\n"
 "assert 'NameError' in got[-1]\n"
 "def chain(n):\n"
 "    got.append(n)\n"
 "    if n < 3: w.call('int', n + 1, done=chain)\n"
 "w.call('int', 0, done=chain)\n"
 "for i in range(4): fake.fire()\n"
 "assert got[-4:] == [0, 1, 2, 3] and w.pending() == 0\n"
 "more = [api.Worker('') for i in range(13)]\n"
 "assert raises(RuntimeError, api.Worker, '')\n"
 "del more\n"
 "gc.collect()\n"
 "assert 'vm=13' in repr(api.Worker(''))\n"},
{"pickle_long",
 "import pickle\n"
 "for n in (0, 1, 255, 256, 257, 40000):\n"
 "    xs = [i for i in range(n)]\n"
 "    d = {i: [i] for i in range(n)}\n"
 "    assert pickle.loads(pickle.dumps(xs)) == xs and pickle.loads(pickle.dumps(d)) == d\n"
 "    d = xs = None\n"
 "a = []\n"
 "for i in range(600): a.append(a)\n"
 "b = pickle.loads(pickle.dumps(a))\n"
 "assert len(b) == 600 and b[599] is b\n"
 "b.clear()\n"
 "a.clear()\n"
 "assert raises(ValueError, pickle.loads, pickle.dumps(tuple(range(20000))))\n"},
{"schedule",
 "o = api.Outlet()\n"
 "o.wrap(0x100)\n"
 "p = api.Outlet()\n"
 "p.wrap(0x101)\n"
 "api.schedule(40, o, 'list', 1, 2.5)\n"
 "api.schedule(20.5, o, 'int', 7)\n"
 "api.schedule(20.5, p, 'float', 7)\n"
 "api.schedule(30, p, api.Symbol('note'), 'a', 60)\n"
 "api.schedule(5, o, 'bang')\n"            // past: at once
 "api.schedule(41, o, 'list', [3, 4])\n"
 "assert fake.log() == ''\n"
 "assert fake.advance(20.0) and fake.log() == 'bang;'\n"
 "assert fake.advance(20.6) and fake.log() == 'int 7;float 7;'\n"
 "assert api.unschedule(p) == 1 and api.unschedule(p) == 0\n"
 "assert fake.advance(40.5) and fake.log() == 'list - 1 2.5;'\n"
 "fake.free_owner(0x100)\n"
 "assert not fake.advance(100.0) and fake.log() == ''\n"
 "for args in (('x', o, 'a'), (1, 2, 'a'), (1, o, 3), (1, o), (1, o, 'a', None)):\n"
 "    assert raises(TypeError, api.schedule, *args)\n"
 "for t in (float('nan'), float('inf')):\n"
 "    assert raises(ValueError, api.schedule, t, o, 'a')\n"
 "assert raises(RuntimeError, api.schedule, 1, api.Outlet(), 'a')\n"
 "assert raises(RuntimeError, api.unschedule, api.Outlet()) and raises(TypeError, api.unschedule, 1)\n"
 "assert not fake.advance(200.0)\n"
 "fake.advance(12.5)\n"},
{"preset",
 "for args in ((api.preset_store, 1, 'x'), (api.preset_int, 1, 2), (api.preset_set, 1, 2)):\n"
 "    assert raises(RuntimeError, *args)\n"
 "assert fake.log() == ''\n"
 "fake.preset(True)\n"
 "api.preset_store(1, 'foo', 7, 1.5, 'a b', True)\n"
 "assert fake.log() == 'osslfsl 1 pktpy foo 7 1.5 a b 1;'\n"
 "api.preset_store(1, api.Symbol('bang'))\n"
 "assert fake.log() == 'oss 1 pktpy bang;'\n"
 "api.preset_store(1, 'list', list(range(29)))\n"
 "assert fake.log() == 'oss' + 'l' * 29 + ' 1 pktpy list ' + ' '.join([str(i) for i in range(29)]) + ';'\n"
 "api.preset_int(1, -2 ** 31)\n"
 "api.preset_set(1, 5)\n"
 "assert fake.log() == 'preset_int -2147483648;preset_set 5;'\n"
 "assert raises(ValueError, api.preset_store, 1, 'list', list(range(30)))\n"
 "for n in (2 ** 31, -2 ** 31 - 1):\n"
 "    assert raises(ValueError, api.preset_store, 1, 'x', n) and raises(ValueError, api.preset_int, 1, n)\n"
 "assert raises(ValueError, api.preset_store, 0, 'x') and raises(TypeError, api.preset_store, 1)\n"
 "assert raises(TypeError, api.preset_store, 1, 2) and raises(TypeError, api.preset_store, 1, 'x', None)\n"
 "assert raises(TypeError, api.preset_int, 1, 1.5)\n"
 "fake.preset(False)\n"
 "assert fake.log() == ''\n"},
{"inlet_messages",
 "def added(fn, *args):\n"
 "    i = fn(*args)\n"
 "    log = fake.log()\n"
 "    assert log.startswith('dynlet_begin;') and log.endswith('dynlet_end;')\n"
 "    return log.split(';')[1], i.get_num(), i.is_proxy()\n"
 "assert added(api.inlet_new, 1) == ('inlet NULL>NULL', 2, False)\n"
 "assert added(api.inlet_new, 1, 'foo') == ('inlet foo>foo', 2, False)\n"
 "assert added(api.intin, 1, 9) == ('inlet int>in9', 9, False)\n"
 "assert added(api.floatin, 1, 1) == ('inlet float>ft1', 1, False)\n"
 "assert added(api.proxy_new, 1) == ('proxy 2', 2, True)\n"
 "assert added(api.proxy_new, 1, 7, 0) == ('proxy 7', 7, True)\n"
 "for fn in (api.inlet_new, api.proxy_new):\n"
 "    assert raises(ValueError, fn, 0) and raises(TypeError, fn, 'x') and raises(TypeError, fn, 1, 1.5)\n"
 "assert raises(ValueError, api.intin, 0, 1) and raises(ValueError, api.floatin, 1, 2 ** 32 + 1)\n"
 "assert fake.log() == ''\n"
 "fake.free_owner(1)\n"},
{"inlet_owner_freed",
 "a = api.proxy_new(1)\n"
 "b = api.proxy_new(1)\n"
 "c = api.proxy_new(2)\n"
 "a.delete()\n"
 "assert a.is_null() and raises(RuntimeError, a.delete)\n"
 "assert 'proxy_delete;' in fake.log()\n"
 "fake.free_owner(1)\n"
 "assert raises(RuntimeError, b.delete) and fake.log() == ''\n"
 "c.delete()\n"},
};

// Python objects live between tests: __main__'s names are dropped after each.
static const char* CLEANUP =
    "for _k in [kv[0] for kv in globals().items()]:\n"
    "    if not _k.startswith('__') and _k not in ('api', 'fake', 'gc', 'raises', '_k'):\n"
    "        del globals()[_k]\n"
    "kv = None\n";

static bool run(const char* code)
{
    py_StackRef p0 = py_peek(0);
    if (py_exec(code, "<test>", EXEC_MODE, NULL) && !py_checkexc()) return true;
    char* s = py_formatexc();
    fprintf(stderr, "%s\n", s ? s : "exception left pending");
    py_free(s);
    py_clearexc(p0);
    return false;
}

static bool cleanup(void)
{
    bool ok = run(CLEANUP);
    for (int i = 0; i < 12; i++) {  // registers also keep values alive
        py_newnil(py_getreg(i));
    }
    return run("gc.collect()") && ok;
}

// Run the tests, or only one, in the current VM.
static bool run_tests(const char* only)
{
    int failures = 0;
    int count = 0;
    tempo = 120;
    py_callbacks()->print = print_to_console;
    if (!api_module_initialize("pktpy")) {
        fprintf(stderr, "type numbers differ between VMs\n");
        return false;
    }
    g_pktpy_outlet = fake_outlet;

    py_GlobalRef mod = py_newmodule("fake");
    py_bindfunc(mod, "log", fake_log_);
    py_bindfunc(mod, "fire", fake_fire);
    py_bindfunc(mod, "box", fake_box);
    py_bindfunc(mod, "refuse_cords", fake_refuse_cords);
    py_bindfunc(mod, "bind", fake_bind);
    py_bindfunc(mod, "new_hashtab", fake_new_hashtab);
    py_bindfunc(mod, "new_linklist", fake_new_linklist);
    py_bindfunc(mod, "boxes_freed", fake_boxes_freed);
    py_bindfunc(mod, "table", fake_table);
    py_bindfunc(mod, "outlets", fake_outlets);
    py_bindfunc(mod, "detach", fake_detach);
    py_bindfunc(mod, "set_this", fake_set_this);
    py_bindfunc(mod, "notify", fake_notify);
    py_bindfunc(mod, "free_owner", fake_free_owner);
    py_bindfunc(mod, "preset", fake_preset);
    py_bindfunc(mod, "tick", fake_tick);
    py_bindfunc(mod, "main", fake_main);
    py_bindfunc(mod, "advance", fake_advance);
    if (!run(PRELUDE)) return false;

    for (size_t i = 0; i < sizeof(TESTS) / sizeof(TESTS[0]); i++) {
        if (only && strcmp(only, TESTS[i].name) != 0) continue;
        count++;
        fake_log[0] = 0;
        bool ok = run(TESTS[i].code);
        if (!cleanup()) ok = false;
        if (balance != 0) {
            fprintf(stderr, "%d allocations not freed (or freed twice)\n", balance);
            balance = 0;
            ok = false;
        }
        if (!ok) {
            fprintf(stderr, "FAIL %s\n", TESTS[i].name);
            failures++;
        }
    }
    printf("VM %d: %d of %d api tests failed\n", py_currentvm(), failures, count);
    return failures == 0 && count > 0;
}

int main(int argc, char** argv)  // api_test [test name]
{
    const char* only = argc > 1 ? argv[1] : NULL;
    py_initialize();
    bool ok = run_tests(only);
    py_switchvm(VM_SCHEDULER);
    return !run_tests(only) || !ok;
}
