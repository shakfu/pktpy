# int() and float() ignore __int__ and __float__

`int(x)` and `float(x)` raise `TypeError` for an object that defines `__int__` or `__float__`. CPython calls these methods.

**Version:** 2.2.1, and `main` at 98bfac4.

### Reproduce

```python
class A:
    def __int__(self): return 7
    def __float__(self): return 1.5

print(int(A()))    # CPython: 7
print(float(A()))  # CPython: 1.5
```

pocketpy raises:

```
TypeError: int() argument must be a string, number or boolean
TypeError: float() argument must be a string or a real number
```

If this is intended, a line in `docs/features/differences.md` would help.

### Suggested fix

In `int__new__` and `float__new__`, the `default` case looks up the method on the type and calls it. It raises `TypeError` if the method is missing or returns another type. It does not add CPython's fallback to `__index__`.

With this patch on `main`, the example works and `tests/*.py` pass.

<details>
<summary>Patch</summary>

```diff
--- a/src/bindings/py_number.c
+++ b/src/bindings/py_number.c
@@ -391,6 +391,19 @@
     return true;
 }
 
+// Call `val.__int__()` or `val.__float__()`, which must return a `type`.
+static bool number_from_method(py_Ref val, const char* name, py_Type type) {
+    py_Ref method = py_tpfindname(val->type, py_name(name));
+    if(!method) {
+        return TypeError("%t() argument must be a string or a number, not '%t'", type, val->type);
+    }
+    if(!py_call(method, 1, val)) return false;
+    if(py_retval()->type != type) {
+        return TypeError("%s returned non-%t (type %t)", name, type, py_retval()->type);
+    }
+    return true;
+}
+
 static bool int__new__(int argc, py_Ref argv) {
     if(argc == 1 + 0) {
         // int() == 0
@@ -416,7 +429,7 @@
                 return true;
             }
             case tp_str: break;  // leave to the next block
-            default: return TypeError("int() argument must be a string, number or boolean");
+            default: return number_from_method(&argv[1], "__int__", tp_int);
         }
     }
     // 2+ args -> error
@@ -492,7 +505,7 @@
             py_newfloat(py_retval(), float_out);
             return true;
         }
-        default: return TypeError("float() argument must be a string or a real number");
+        default: return number_from_method(&argv[1], "__float__", tp_float);
     }
 }
```

</details>
