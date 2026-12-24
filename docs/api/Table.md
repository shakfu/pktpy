# api.Table

Reads and writes the values of a `[table]`, a named array of integers. The table must exist in Max: `api.Table` cannot create or resize one.

Arguments are positional only.

| Method | Result |
|-|-|
| `bind(name)` | `True`, or `False` if no such table exists |
| `refresh()` | looks the table up again by name: `True` if it exists. Raises `RuntimeError` before the first `bind()` |
| `is_bound()` | whether the last lookup found the table |
| `name()` | the name given to `bind()`, or `None` |
| `size()` | number of values; 0 if not bound |
| `len(t)` | number of values; raises `RuntimeError` if not bound |
| `get(index)`, `t[index]` | one value |
| `set(index, value)`, `t[index] = value` | sets one value, an `int` |
| `to_list()` | all values |
| `from_list(values)` | writes a list from index 0; returns how many list items were used |
| `fill(value)` | sets every value to an `int` |
| `copy_from(source, src_offset=0, dst_offset=0, count=-1)` | copies from another `Table`; returns the number copied. -1 copies as many as fit |
| `pointer()` | address of Max's table handle; 0 if not bound |

- Each access looks the table up again, so resizing it is safe. If the table was deleted, the call raises `RuntimeError` and `is_bound()` becomes `False`. Call `refresh()` or `bind()` if it is created again.
- An index outside the table raises `IndexError`. Negative indexes do too.
- `from_list` drops values that do not fit, truncates floats, and skips items that are not numbers.
- Values are not limited to the `@range` of the `[table]`.
- A `Table` is not iterable: use `to_list()`.

```python
t = api.Table()
if t.bind("mytable"):               # needs a [table mytable]
    n = len(t)
    t.from_list([i * 127 // n for i in range(n)])
    t[0] = 64
    api.post(str(t.to_list()))
```

For audio samples use `api.Buffer`.
