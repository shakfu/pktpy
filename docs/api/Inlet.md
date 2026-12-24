# api.Inlet

An inlet added to a live object. The functions that create inlets, and their limits, are in "Inlets" in [`api_reference.md`](../api_reference.md).

`api.Inlet()` alone is null. Get one from `proxy_new`, `inlet_new`, `intin`, `floatin` or `inlet_nth`.

| Method | Result |
|-|-|
| `delete()` | removes the inlet. Raises `RuntimeError` if it is null, came from `inlet_nth`, or its object was deleted |
| `get_num()` | the proxy's `id`, the `n` of `intin` or `floatin`, or the index otherwise |
| `is_proxy()` | whether `proxy_new` created it |
| `is_null()` | whether it is null, as after `delete()` |
| `pointer()` | address of the Max inlet; 0 if null |

- Adding and deleting work on the main thread only.
- The inlet stays when the `Inlet` is garbage collected. Keep the `Inlet` if you will delete it.
- Max removes the inlets when it deletes the object. No cleanup is needed.

## In pktpy

`exec` code can ask which inlet it came through:

```python
me = api.this().get_pointer()
right = api.proxy_new(me)

def which():
    if api.proxy_getinlet(me) == right.get_num():
        api.post("right inlet")
    else:
        api.post("another inlet")
```

Then send `exec which()` to either inlet.

## In pktpy_ext

Set `self.inlets` for inlets the script always has, and read `self.inlet` in a handler:

```python
import api

@api.external
class Scale:
    def __init__(self):
        self.inlets = 2
        self.outlets = 1
        self.factor = 1.0

    def float(self, value):
        if self.inlet == 1:
            self.factor = value
        else:
            self._outlets[0].float(value * self.factor)
```

Call `intin` and `floatin` after `__init__`, for example from a message. An `int` sent to the inlet `intin(owner, 1)` calls the method `in1`:

```python
import api

@api.external
class Extra:
    def add(self):
        self.extra = api.intin(api.this().get_pointer(), 1)

    def in1(self, value):
        api.post(f"in1: {value}")
```
