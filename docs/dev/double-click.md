# Opening `pktpy_code` on Double-click

Status: proposed for 0.4.0, not implemented. The technique was tested on 2026-12-26 in Max 9 on macOS, with a throwaway external.

## Problem

Double-clicking `pktpy` or `pktpy_ext` opens `jed`, Max's text editor, without syntax highlighting. Max's binary contains tokenisers for JS, JSON, C++, Lua, coll and expr. None was found for Python. `jed` has an undocumented `syntax` attribute, but none of 12 values tried changed it, including `python` and `py`.

`pktpy_code` highlights Python, but it is a UI object: it needs a patcher to draw in.

## Technique

The object creates a patcher window that holds one `pktpy_code` box. It uses only Max calls, so the C externals do not link to the C++ editor.

Create the window and the box:

```c
t_atom a, rect[4];
t_dictionary* d = dictionary_sprintf(
    "@rect 200 200 560 420 @defrect 200 200 560 420 @title my_script.py "
    "@enablehscroll 0 @enablevscroll 0 @toolbarvisible 0 @statusbarvisible 0 @noedit 1");
atom_setobj(&a, d);
t_object* patcher = object_new_typed(CLASS_NOBOX, gensym("jpatcher"), 1, &a);
object_free(d);
object_attach_byptr_register(x, patcher, CLASS_NOBOX);

atom_setfloat(rect, 0);
atom_setfloat(rect + 1, 0);
atom_setfloat(rect + 2, 560);
atom_setfloat(rect + 3, 420);
d = dictionary_new();
dictionary_appendsym(d, gensym("maxclass"), gensym("pktpy_code"));
dictionary_appendstring(d, gensym("pktpy_code_text"), text);
dictionary_appendatoms(d, gensym("patching_rect"), 4, rect);
t_object* box = newobject_fromdictionary(patcher, d);
object_free(d);
object_attach_byptr_register(x, box, CLASS_BOX);

object_method(patcher, gensym("vis"));
t_object* view = jpatcher_get_firstview(patcher);  // NULL before "vis"
object_attach_byptr_register(x, view, CLASS_NOBOX);
patcherview_set_locked(view, 1);
```

Read the text back through the box's own save method:

```c
const char* s = NULL;
t_dictionary* d = dictionary_new();
object_method(box, gensym("jsave"), d);
dictionary_getstring(d, gensym("pktpy_code_text"), &s);  // valid until d is freed
```

`pktpy_code_text` is the key `pktpy_code` uses to save its text in a patcher. Leave `@file` unset: the owner loads and saves the file, as it does now.

The owner's `notify` method handles the rest:

| Sender | Message | Action |
|-|-|-|
| view | `attr_modified`, `rect` | set the box's `patching_rect` to the view's size |
| patcher | `attr_modified`, `dirty` | set `dirty` to 0, with a guard against recursion |
| patcher | `free` | read the text, then do what `edclose` does; forget the pointers |

On `free`, the patcher arrives before the box, and the box's text is still readable.

## Tested

- `pktpy_code` opens in the window.
- Text returns unchanged: tabs, quotes, backslashes, `%`, `$1`, UTF-8, trailing newlines.
- The box follows a resize of the window made from code.
- `dirty` stays 0 after typed keys.
- `wclose` and `object_free` on the patcher both deliver the edited text, without a crash.
- A missing class gives a box of class `juibogus`, not NULL.

## Not tested

- **Cmd-S.** `pktpy_code` does not handle it. Max probably tries to save the helper patcher.
- **The close button.** A `dirty` of 0 should prevent the "save changes" dialog. Only closing from code was tested.
- **Appearance.** No screenshot was possible.
- **Windows.**

Test the first two before writing the feature. If Max takes Cmd-S before the box receives it, the editor has no usual way to save.

## Work needed

1. One C file shared by both externals: open, bring to front, read, close.
2. `notify`: both classes already register `buffers_notify`. Add a method that handles the editor's senders and passes the rest on.
3. Fallback to `jed` when the box's class is not `pktpy_code`. Free the helper patcher first.
4. Cmd-S: override `Language::key` in `pktpy_code.cpp`, and tell the owner with `object_notify`. The owner then does what `edsave` does.
5. "Save to .py" in the context menu writes the file itself, so `pktpy_ext` would not know. `mx-code` needs a virtual save method that `pktpy_code` can override.
6. Deleting the owner while the editor is open: detach, then free the patcher, before releasing the Python state. Otherwise `free` runs the script in an object that is being deleted.

Items 4 and 5 must leave a `pktpy_code` placed in a patcher by the user as it is now.

## Open questions

- Shift-Return and Cmd-Return send `eval` and `exec` from an outlet that is not connected. In `pktpy` they could run in the owner. `pktpy_ext` has no equivalent.
- Deleting the owner with unsaved edits: discard them, or write them to the file?

## Existing bug

`pktpy_free` and `pktpy_ext_free` do not free the `jed` window. Closing it after the object is deleted may call the freed object. This was found by reading the code, not reproduced. The fix does not depend on this proposal.

## Alternatives

- **An external editor**, with `@autowatch` to reload. Less code, but it needs a file, and the code in `pktpy` often has none.
- **`mx-code` in its own native window.** It draws through `jbox` and `jgraphics`, so both would need replacing.
