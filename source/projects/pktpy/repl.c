// repl.c: the py_repl_abi.h interface of pktpy (see repl.h).

#include "repl.h"

#include "pocketpy.h"

#include <stdint.h>
#include <string.h>

#define REPL_RET(v) ((void*)(intptr_t)(v))

static const char* REPL_FILENAME = "<pktpy_repl>";

// Name completion, run inside pocketpy as module `_pktpy_repl`.
// pocketpy's str has no rfind, rpartition or isidentifier.
static const char* REPL_SUPPORT_MODULE =
    "import builtins\n"
    "\n"
    "MAX_NAMES = 200\n"
    "\n"
    "def _lookup(ns, parts):\n"
    "    for p in parts:  # pktpy_repl passes only word characters and dots\n"
    "        if not p or p[0] in '0123456789':\n"
    "            return None, False\n"
    "    if hasattr(ns, parts[0]):\n"
    "        obj = getattr(ns, parts[0])\n"
    "    elif hasattr(builtins, parts[0]):\n"
    "        obj = getattr(builtins, parts[0])\n"
    "    else:\n"
    "        return None, False\n"
    "    for p in parts[1:]:\n"
    "        if not hasattr(obj, p):\n"
    "            return None, False\n"
    "        obj = getattr(obj, p)\n"
    "    return obj, True\n"
    "\n"
    "def names(text, ns):\n"
    "    if not text.strip():\n"
    "        return []\n"
    "    parts = text.split('.')\n"
    "    part = parts[-1]\n"
    "    if len(parts) == 1:\n"
    "        prefix = ''\n"
    "        pool = dir(ns) + dir(builtins)\n"
    "    else:\n"
    "        prefix = '.'.join(parts[:-1]) + '.'\n"
    "        obj, ok = _lookup(ns, parts[:-1])\n"
    "        if not ok:\n"
    "            return []\n"
    "        pool = dir(obj)\n"
    "    hidden = not part.startswith('_')\n"
    "    found = []\n"
    "    for n in sorted(pool):\n"
    "        if n.startswith(part) and not (hidden and n.startswith('_')) and prefix + n not in found:\n"
    "            found.append(prefix + n)\n"
    "            if len(found) >= MAX_NAMES:\n"
    "                break\n"
    "    return found\n";

// The sink of the active repl_run; NULL outside one.
static py_repl_sink* s_sink = NULL;

// The module it runs in.
static py_GlobalRef s_module = NULL;

static void repl_say(py_repl_sink* sink, long kind, const char* text)
{
    sink->emit(sink->ctx, kind, text, (long)strlen(text));
}

// True when the sink is usable: callers pass it across a bundle boundary.
static int repl_sink_ok(py_repl_sink* sink)
{
    return sink && sink->size >= (long)sizeof(py_repl_sink) && sink->emit;
}

static void repl_print(const char* text)
{
    if (s_sink) {
        repl_say(s_sink, PY_REPL_OUT, text);
    }
}

// SINGLE_MODE calls this for each top-level expression statement.
static bool repl_display(py_Ref val)
{
    if (py_isnone(val)) {
        return true;
    }
    py_setdict(s_module, py_name("_"), val);
    if (!py_repr(val)) {
        return false;
    }
    int len = 0;
    const char* text = py_tostrn(py_retval(), &len);
    if (s_sink) {
        s_sink->emit(s_sink->ctx, PY_REPL_RESULT, text, (long)len);
        repl_say(s_sink, PY_REPL_RESULT, "\n");
    }
    return true;
}

// Take the pending exception as a formatted traceback; the caller py_frees it.
static char* repl_takeexc(py_StackRef p0)
{
    char* msg = py_formatexc();
    py_clearexc(p0);
    return msg;
}

/** @brief A_CANT repl_abi: the interface version, PY_REPL_ABI. */
void* pktpy_repl_abi(t_object* x)
{
    return REPL_RET(PY_REPL_ABI);
}

/**
 * @brief A_CANT repl_run: run `code` in the module of x; echo expression values.
 *
 * @return PY_REPL_OK, _EXCEPTION, _BUSY or _REFUSED
 */
void* pktpy_repl_run(t_object* x, const char* code, py_repl_sink* sink)
{
    if (!repl_sink_ok(sink) || code == NULL) {
        return REPL_RET(PY_REPL_REFUSED);
    }
    if (s_sink) {
        return REPL_RET(PY_REPL_BUSY); // re-entered through an outlet
    }
    py_Callbacks* cb = py_callbacks();
    void (*saved_print)(const char*) = cb->print;
    bool (*saved_display)(py_Ref) = cb->displayhook;
    cb->print = repl_print;
    cb->displayhook = repl_display;
    s_sink = sink;
    s_module = pktpy_module(x);

    long status = PY_REPL_OK;
    py_StackRef p0 = py_peek(0);
    if (!py_exec(code, REPL_FILENAME, SINGLE_MODE, s_module)) {
        char* msg = repl_takeexc(p0);
        if (msg) {
            repl_say(sink, PY_REPL_TRACEBACK, msg);
            repl_say(sink, PY_REPL_TRACEBACK, "\n");
            py_free(msg);
        }
        status = PY_REPL_EXCEPTION;
    }

    s_sink = NULL;
    s_module = NULL;
    cb->print = saved_print;
    cb->displayhook = saved_display;
    return REPL_RET(status);
}

// The last line of `code` holding non-whitespace, as [*start, *end).
static void repl_last_line(const char* code, const char** start, const char** end)
{
    const char* e = code + strlen(code);
    while (e > code && strchr(" \t\r\n", e[-1])) {
        e--;
    }
    const char* s = e;
    while (s > code && s[-1] != '\n') {
        s--;
    }
    *start = s;
    *end = e;
}

static int repl_count(const char* code, const char* needle)
{
    int n = 0;
    for (const char* p = strstr(code, needle); p; p = strstr(p + strlen(needle), needle)) {
        n++;
    }
    return n;
}

// Whether a SyntaxError `msg` would go away with more lines. pocketpy reports
// running out of input in these messages; probed against pocketpy 2.2.1.
static int repl_wants_more(const char* code, const char* msg)
{
    const char *ls, *le;
    repl_last_line(code, &ls, &le);
    if (strstr(msg, "@eof")) {
        return 1; // open bracket, or an operator without its operand
    }
    if (strstr(msg, "expected a new line after ':'")) {
        return le > ls && le[-1] == ':';
    }
    if (strstr(msg, "expected a newline after '@'")) {
        while (ls < le && (*ls == ' ' || *ls == '\t')) {
            ls++;
        }
        return ls < le && *ls == '@';
    }
    if (strstr(msg, "EOL while scanning string literal")) {
        return repl_count(code, "'''") % 2 || repl_count(code, "\"\"\"") % 2;
    }
    if (strstr(msg, "expected newline after line continuation character")) {
        return le > ls && le[-1] == '\\';
    }
    return 0;
}

/**
 * @brief A_CANT repl_complete: whether Return should submit `code`.
 *
 * A blank last line submits anything, as in pocketpy's own REPL.
 *
 * @return PY_REPL_COMPLETE, _INCOMPLETE or _INVALID
 */
void* pktpy_repl_complete(t_object* x, const char* code)
{
    if (code == NULL) {
        return REPL_RET(PY_REPL_INVALID);
    }
    const char *ls, *le;
    repl_last_line(code, &ls, &le);
    if (ls == le) {
        return REPL_RET(PY_REPL_COMPLETE); // blank input
    }
    const char* tail = strrchr(code, '\n');
    tail = tail ? tail + 1 : code;
    const int blank_tail = strspn(tail, " \t\r") == strlen(tail);

    py_StackRef p0 = py_peek(0);
    if (py_compile(code, REPL_FILENAME, EXEC_MODE, false)) {
        // an indented block continues until a blank line, as in the CPython REPL
        if (!blank_tail && (*ls == ' ' || *ls == '\t')) {
            return REPL_RET(PY_REPL_INCOMPLETE);
        }
        return REPL_RET(PY_REPL_COMPLETE);
    }
    char* msg = repl_takeexc(p0);
    const int more = msg && !blank_tail && repl_wants_more(code, msg);
    py_free(msg);
    return REPL_RET(more ? PY_REPL_INCOMPLETE : PY_REPL_INVALID);
}

/**
 * @brief A_CANT repl_names: emit completions of `text` in the module of x as PY_REPL_NAME.
 *
 * @return the number of names emitted
 */
void* pktpy_repl_names(t_object* x, const char* text, py_repl_sink* sink)
{
    if (!repl_sink_ok(sink) || text == NULL) {
        return REPL_RET(0);
    }
    py_StackRef p0 = py_peek(0);
    py_GlobalRef mod = py_getmodule("_pktpy_repl");
    if (mod == NULL) {
        mod = py_newmodule("_pktpy_repl");
        if (!py_exec(REPL_SUPPORT_MODULE, "<pktpy_repl_support>", EXEC_MODE, mod)) {
            py_printexc();
            py_clearexc(p0);
            return REPL_RET(0);
        }
    }
    py_newstr(py_emplacedict(mod, py_name("_text")), text);
    py_setdict(mod, py_name("_ns"), pktpy_module(x));
    if (!py_eval("names(_text, _ns)", mod)) {
        py_printexc();
        py_clearexc(p0);
        return REPL_RET(0);
    }
    long count = 0;
    py_Ref found = py_retval();
    if (py_islist(found)) {
        const int n = py_list_len(found);
        for (int i = 0; i < n; i++) {
            py_Ref name = py_list_getitem(found, i);
            if (!py_isstr(name)) {
                continue;
            }
            int len = 0;
            const char* s = py_tostrn(name, &len);
            sink->emit(sink->ctx, PY_REPL_NAME, s, (long)len);
            count++;
        }
    }
    return REPL_RET(count);
}

/**
 * @brief A_CANT repl_interrupt: unsupported.
 *
 * pocketpy has no asynchronous interrupt: its VM pointer is thread-local.
 *
 * @return -1
 */
void* pktpy_repl_interrupt(t_object* x)
{
    return REPL_RET(-1);
}
