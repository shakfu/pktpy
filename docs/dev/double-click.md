# Opening `pktpy_code` on Double-click

Status: implemented for 0.4.0 in `source/projects/pktpy/editor.c`, used by both externals. Tested in Max 9 on macOS, 2026-12-27.

## Problem

Double-clicking `pktpy` or `pktpy_ext` opened `jed`, Max's text editor, without syntax highlighting. Max's binary contains tokenisers for JS, JSON, C++, Lua, coll and expr. None was found for Python. `jed` has an undocumented `syntax` attribute, but none of 12 values tried changed it, including `python` and `py`.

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

`pktpy_code` has two methods for its owner, `editor_set` and `editor_get`, and sends it the notification `editor_event`. `editor_abi.h` describes them. Leave `@file` unset: the owner loads and saves the file.

The owner's `notify` method handles the rest:

| Sender | Message | Action |
|-|-|-|
| box | `editor_event` | a button, Cmd-S, Shift-Return or Cmd-Return |
| view | `attr_modified`, `rect` | set the box's `patching_rect` to the view's size |
| patcher | `attr_modified`, `dirty` | set `dirty` to 0, with a guard against recursion |
| patcher | `free` | read the text and forget the pointers; the owner keeps or saves the text |

On `free`, the patcher arrives before the box, and the box's text is still readable.

## Decisions

- **Buttons are in `mx-code`**, as `Language::actions()`. They also replace Save and Load in the context menu. Adapters without actions look as before. Max `textbutton` boxes above the editor would not match its theme.
- **The editor remembers its text's file.** `execfile` in `pktpy` and `load` in `pktpy_ext` change the object's current file, so a Save there would overwrite the wrong one.
- **Python does not run while the window is being freed.** Closing sets a qelem, a function that Max calls later on the main thread.
- **Shift-Return and Cmd-Return** run code in `pktpy`. In `pktpy_ext` they do nothing: loose code in a loaded script is harder to define.
- **Deleting the owner discards unsaved edits**, with a warning. Deleting an object should not change a file.
- **Without a file, Save is Save As**, also for Cmd-S. The text in the object is lost when the patch closes, so it stays marked as unsaved.
- **Load and Save As set `@file`**, so the patch finds the text again. `read` does not: a patch may read many files, and each would mark it as unsaved.
- **Revert and Load can be undone**, so they do not ask first.

## Tested

In Max on macOS, by calling the box's key and mouse handlers:

- Each button, Cmd-S, Shift-Return, undo after Revert, and a cancelled Load.
- Save after `execfile` or `load` of another file: that file is unchanged.
- How often the code runs or the script reloads after Save, Run and close.
- Deleting each owner with its editor open.
- `pktpy` without a file: Save As, then Save. The test answered the file dialogs itself.
- Load of a chosen file.
- The `jed` fallback, with `pktpy_code` removed. A missing class gives a box of class `juibogus`, not NULL.

An earlier test sent events to the window: the box receives Cmd-S before Max does, and the close button and Cmd-W close the window without a dialog while `dirty` is 0.

## Not tested

- **Windows**, including Ctrl-S.
- Real clicks on the buttons, and typing right after the window opens.
- Choosing a file by hand in the Load and Save As dialogs.

## Alternatives

- **An external editor**, with `@autowatch` to reload. Less code, but it needs a file, and the code in `pktpy` often has none.
- **`mx-code` in its own native window.** It draws through `jbox` and `jgraphics`, so both would need replacing.
