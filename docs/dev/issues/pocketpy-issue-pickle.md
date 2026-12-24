# [BUG] pickle.loads overflows the value stack on long lists and dicts

`pickle.loads` crashes on valid data that `pickle.dumps` produced, if a list has more than about 16,400 items or a dict more than about 8,200. Long tuples have the same problem.

This differs from #541, which covers malformed input.

**Version:** 2.2.1, and `main` at 98bfac4.
**Platform:** macOS arm64, clang.

### Reproduce

```python
import pickle
data = pickle.dumps([0] * 100000)
print(len(pickle.loads(data)))
```

Expected: `100000`. A release build dies with SIGSEGV. With AddressSanitizer:

```
ERROR: AddressSanitizer: global-buffer-overflow
WRITE of size 2
    #0 py_newint ValueCreation.c:11
    #1 py_pickle_loads_body pickle.c:582
    #2 py_pickle_loads pickle.c:535
    #3 pickle_loads pickle.c:156
```

`pickle.dumps({i: 0 for i in range(100000)})` crashes the same way.

### Cause

`py_pickle_loads_body` pushes every item of a container onto the value stack before `PKL_FILL_LIST`, `PKL_FILL_DICT` or `PKL_BUILD_TUPLE` consumes them. No push checks `stack.end`. The stack has 16384 slots (`PK_VM_STACK_SIZE`), and a dict uses two per entry.

`ComputeThread` is affected too, because it pickles arguments and results.

### Related

A list literal with 20,000 items overflows the same stack, in `VM__run_top_frame` (`ceval.c`). The patch below does not fix that.

### Suggested fix

1. `dumps` emits `PKL_FILL_LIST` or `PKL_FILL_DICT` after every 256 items. `loads` already appends on these ops, so the format does not change: old and new versions read each other's data.
2. `loads` raises `ValueError` when the stack is full. This covers long tuples, which are built in one step, and data written by older versions.

With this patch on `main`, both examples work and `tests/*.py` pass under AddressSanitizer and UBSan.

<details>
<summary>Patch</summary>

```diff
--- a/src/modules/pickle.c
+++ b/src/modules/pickle.c
@@ -170,6 +170,9 @@
 
 static bool pkl__write_object(PickleObject* buf, py_TValue* obj);
 
+// `loads` holds unflushed items on the value stack, so flush long containers in parts
+#define PKL_FILL_BATCH 256
+
 static bool pkl__write_array(PickleObject* buf, PickleOp op, py_TValue* arr, int length) {
     for(int i = 0; i < length; i++) {
         bool ok = pkl__write_object(buf, arr + i);
@@ -190,6 +193,11 @@
     if(!pkl__write_object(self->buf, k)) return false;
     if(!pkl__write_object(self->buf, v)) return false;
     self->length++;
+    if(self->length == PKL_FILL_BATCH) {
+        pkl__emit_op(self->buf, PKL_FILL_DICT);
+        pkl__emit_int(self->buf, self->length);
+        self->length = 0;
+    }
     return true;
 }
 
@@ -286,9 +294,13 @@
                 // (e.g. `__reduce__`) which can reallocate the list
                 if(i >= py_list_len(obj)) return ValueError("list changed size during pickling");
                 if(!pkl__write_object(buf, py_list_data(obj) + i)) return false;
+                if((i + 1) % PKL_FILL_BATCH == 0) {
+                    pkl__emit_op(buf, PKL_FILL_LIST);
+                    pkl__emit_int(buf, PKL_FILL_BATCH);
+                }
             }
             pkl__emit_op(buf, PKL_FILL_LIST);
-            pkl__emit_int(buf, length);
+            pkl__emit_int(buf, length % PKL_FILL_BATCH);
             return true;
         }
         case tp_tuple: {
@@ -547,6 +559,10 @@
     py_StackRef p0 = py_peek(0);
     py_Ref p_memo = py_newtuple(py_pushtmp(), memo_length);
     while(true) {
+        // each op pushes at most one value
+        if(py_peek(0) >= pk_current_vm->stack.end) {
+            return ValueError("pickle data is too deep, or has a tuple that is too long");
+        }
         PickleOp op = (PickleOp)*p;
         p++;
         switch(op) {
```

</details>
