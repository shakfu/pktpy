# pktpy API Reference

This document describes the Python API in the `api` module, for the `pktpy` and `pktpy_ext` Max externals.

The module is read-only: `api.x = 1` and `del api.post` raise `AttributeError`, because all objects in an interpreter share it.

## Core Types

### api.Symbol

Wrapper for Max's `t_symbol` type. Symbols are interned strings used throughout Max for efficient string handling.

#### Constructor

```python
Symbol()          # Create empty symbol
Symbol(str)       # Create symbol from string
```

#### Properties

- `name` (read-only): Returns the symbol's string value

#### Methods

- `__str__()`: Returns the symbol's string value
- `__repr__()`: Returns string representation like `Symbol('name')`
- `__eq__(other)`: Compare with another Symbol or string
- `wrap(pointer)`: Use an existing `t_symbol*`, e.g. an item of a `Linklist`
- `pointer()`: Returns the `t_symbol*` as an integer

#### Examples

```python
import api

# Create symbols
s1 = api.Symbol("hello")
s2 = api.Symbol("world")

# Access name
print(s1.name)  # "hello"

# Compare symbols
s3 = api.Symbol("hello")
print(s1 == s3)        # True (same interned symbol)
print(s1 == "hello")   # True (compare with string)
print(s1 == s2)        # False
```

---

### api.Atom

Wrapper for Max's `t_atom` type. Atoms are tagged unions that can hold int (long), float, or symbol values.

#### Constructor

```python
Atom()           # Create atom with long value 0
Atom(int)        # Create atom with long value
Atom(float)      # Create atom with float value
Atom(str)        # Create atom with symbol value
Atom(Symbol)     # Create atom with symbol value
```

#### Properties

- `type` (read-only): Returns `"long"`, `"float"`, or `"symbol"`
- `value` (read/write): Get or set the atom's value (type changes automatically)

#### Methods

- `is_long()`: Returns True if atom contains a long
- `is_float()`: Returns True if atom contains a float
- `is_symbol()`: Returns True if atom contains a symbol
- `getlong()`: Get value as long (truncates floats, returns 0 for symbols)
- `getfloat()`: Get value as float (converts longs, returns 0.0 for symbols)
- `getsym()`: Get value as Symbol (returns Symbol object)
- `__str__()`: `str(atom)` is `str(atom.value)`
- `__int__()`: `int(atom)` is `int(atom.value)`. A symbol is parsed (`"12"`) or raises `ValueError`.
- `__float__()`: `float(atom)` is `float(atom.value)`, likewise
- `__repr__()`: Returns string representation like `Atom(value)`

#### Examples

```python
import api

# Create atoms
a1 = api.Atom(42)
a2 = api.Atom(3.14)
a3 = api.Atom("test")

# Check types
print(a1.type)        # "long"
print(a1.is_long())   # True
print(a2.is_float())  # True
print(a3.is_symbol()) # True

# Get values
print(a1.value)  # 42
print(a2.value)  # 3.14
print(a3.value)  # "test"

# Modify values (type changes automatically)
a1.value = 2.5
print(a1.type)   # "float"
print(a1.value)  # 2.5

a1.value = "changed"
print(a1.type)   # "symbol"
print(a1.value)  # "changed"

# Conversion methods (Max atom_get* functions)
a = api.Atom(3.7)
print(a.getlong())   # 3 (truncated)
print(a.getfloat())  # 3.7

a = api.Atom("test")
sym = a.getsym()     # Returns Symbol object
print(sym.name)      # "test"

# Pythonic magic methods (preferred)
a = api.Atom(3.7)
print(int(a))        # 3 (calls __int__)
print(float(a))      # 3.7 (calls __float__)
print(str(a))        # "3.7" (calls __str__)

a = api.Atom("hello")
print(str(a))        # "hello"
s = a.getsym()       # Symbol('hello')

# Use in expressions
result = int(api.Atom(10)) * 2        # 20
total = float(api.Atom(3.5)) + 1.5    # 5.0
msg = "Value: " + str(api.Atom(42))   # "Value: 42"
```

#### Conversion Behavior

The `get` methods use Max's C functions, which never raise. `int()`, `float()` and `str()` use Python's rules:

| Python | Atom Method | C Function | Description |
|--------|-------------|------------|-------------|
| `int(a)` | `a.getlong()` | `atom_getlong()` | Extract as integer; `getlong()` gives 0 for a symbol |
| `float(a)` | `a.getfloat()` | `atom_getfloat()` | Extract as float; `getfloat()` gives 0.0 for a symbol |
| `str(a)` | - | - | Get string representation |
| - | `a.getsym()` | `atom_getsym()` | Get Symbol object |

**Conversion Rules:**

- **`getlong()`**:
  - Long atoms: returns the value
  - Float atoms: truncates to integer (3.7 → 3)
  - Symbol atoms: returns 0

- **`getfloat()`**:
  - Long atoms: converts to float (42 → 42.0)
  - Float atoms: returns the value
  - Symbol atoms: returns 0.0

- **`getsym()`**:
  - Long atoms: returns Symbol("0")
  - Float atoms: returns Symbol("0.")
  - Symbol atoms: returns the Symbol object
```

---

### api.AtomArray

Wrapper for Max's `t_atomarray` type. A dynamically resizable array of atoms.

#### Constructor

```python
AtomArray()              # Create empty array
AtomArray([...])         # Create from Python list
```

#### Properties

None (use methods to access data).

#### Methods

- `__len__()`: Returns length of array (enables `len(arr)`)
- `__getitem__(index)`: Get Atom at index (enables `arr[i]`)
- `__setitem__(index, value)`: Set value at index (enables `arr[i] = val`)
- `__repr__()`: Returns string representation
- `getsize()`: Returns length of array
- `append(value)`: Append value to end of array
- `clear()`: Remove all elements
- `to_list()`: Convert to Python list
- `duplicate()`: Create a copy of the array
- `from_parse(string)`: Class method - parse string into AtomArray

#### Examples

```python
import api

# Create empty array
arr = api.AtomArray()
arr.append(1)
arr.append(2)
arr.append(3)
print(len(arr))  # 3

# Create from list
arr = api.AtomArray([1, 2.5, "hello"])
print(arr[0])    # Atom(1)
print(arr[1])    # Atom(2.5)
print(arr[2])    # Atom('hello')

# Modify elements
arr[0] = 100
print(int(arr[0]))  # 100

# Negative indexing
print(arr[-1])   # Last element

# Convert to Python list
py_list = arr.to_list()
print(py_list)   # [100, 2.5, 'hello']

# Iterate
for i in range(len(arr)):
    print(f"arr[{i}] = {arr[i]}")

# Duplicate
arr2 = arr.duplicate()
arr2.append(42)  # Only affects arr2

# Clear
arr.clear()
print(len(arr))  # 0
```

#### Working with Atom Objects

```python
# Append Atom objects
a1 = api.Atom(42)
a2 = api.Atom(3.14)
arr = api.AtomArray()
arr.append(a1)
arr.append(a2)

# Get returns Atom objects
atom = arr[0]
print(int(atom))     # 42
print(float(atom))   # 42.0
```

#### Parsing Strings

```python
# Parse string into AtomArray (module-level function)
arr = api.parse("hello world 42 3.14")
print(len(arr))          # 4
print(arr[0])            # Atom('hello')
print(arr[1])            # Atom('world')
print(int(arr[2]))       # 42
print(float(arr[3]))     # 3.14

# Using class method
arr = api.AtomArray.from_parse("bang 100")
print(len(arr))          # 2
print(str(arr[0]))       # "bang"
print(int(arr[1]))       # 100

# Parse empty string
arr = api.parse("")
print(len(arr))          # 0

# Parse numbers
arr = api.parse("1 2 3 4.5 6.7")
for i in range(len(arr)):
    print(f"{i}: {arr[i].type} = {arr[i].value}")
# Output:
#   0: long = 1
#   1: long = 2
#   2: long = 3
#   3: float = 4.5
#   4: float = 6.7

# Parse symbols
arr = api.parse("metro sine list")
py_list = arr.to_list()
print(py_list)          # ['metro', 'sine', 'list']

# Modify parsed atoms
arr = api.parse("10 20 30")
arr[0] = 100
arr.append(40)
print(arr.to_list())    # [100, 20, 30, 40]
```

#### Memory Management

- AtomArray owns its internal atom storage
- Automatically freed when Python object is garbage collected
- `duplicate()` creates independent copy with separate storage
- `to_list()` creates Python list (atoms converted to Python types)

---

### api.Dictionary

Wrapper for Max's `t_dictionary` type. Dictionaries store key-value pairs where keys are strings and values can be any supported type (int, float, string, Atom, AtomArray, or nested Dictionary).

#### Constructor

```python
Dictionary()         # Create empty dictionary
Dictionary("foo")    # Share the dictionary of [dict foo]
```

`Dictionary(name)` creates the named dictionary if none exists, as `[dict foo]` does. It keeps the dictionary alive until Python frees the object.

#### Magic Methods

- `__len__()`: Returns number of entries (enables `len(dict)`)
- `__getitem__(key)`: Get value by key (enables `dict[key]`)
- `__setitem__(key, value)`: Set value by key (enables `dict[key] = value`)
- `__contains__(key)`: Check if key exists (enables `key in dict`)
- `__repr__()`: Returns string representation like `Dictionary(entries=N)`

#### Methods

**Key Operations:**
- `keys()`: Returns list of all keys
- `has_key(key)`: Returns True if key exists
- `get(key, default=None)`: Get value with optional default

**Typed Getters:**
- `getlong(key, default=0)`: Get value as long integer
- `getfloat(key, default=0.0)`: Get value as float
- `getstring(key, default="")`: Get value as string

**Modification:**
- `delete(key)`: Remove entry by key
- `clear()`: Remove all entries
- `update(dict)`: Set every entry of a Python dict. Nested dictionaries are replaced, not merged. Sets nothing if a value cannot be stored.

**Conversion:**
- `to_dict()`: Returns the contents as a Python dict, with nested dicts and lists

**Properties:**
- `name`: The name given to the constructor, or None

**File I/O:**
- `read(filename, path)`: Load dictionary from JSON file
- `write(filename, path)`: Save dictionary to JSON file

**Debug:**
- `dump(recurse=1, console=0)`: Print the contents to the Max console, or to the system console with `console=1`. Pass 0 or 1 by position; keywords raise `TypeError`.

#### Supported Value Types

Dictionary values can be:
- `int` → stored as long
- `float` → stored as float
- `str` → stored as string
- `None` → stored as JSON null
- `list`, `tuple` → stored as AtomArray; items can be any type listed here
- `dict` → stored as nested dictionary; keys must be str
- `api.Atom` → stored as atom
- `api.Symbol` → stored as symbol
- `api.AtomArray` → stored as atomarray (dictionary takes ownership)
- `api.Dictionary` → stored as nested dictionary (parent takes ownership)

#### Examples

**Basic Usage:**

```python
import api

# Create and populate
d = api.Dictionary()
d["name"] = "oscillator"
d["frequency"] = 440.0
d["amplitude"] = 0.5
d["enabled"] = 1

# Access values
print(d["frequency"])           # 440.0
print(len(d))                   # 4
print("name" in d)              # True

# With defaults
amp = d.get("amplitude", 1.0)   # 0.5
gain = d.get("gain", 0.8)       # 0.8 (not in dict)

# Typed getters
freq = d.getfloat("frequency")  # 440.0
enabled = d.getlong("enabled")  # 1
name = d.getstring("name")      # "oscillator"
```

**Nested Dictionaries:**

```python
# Create nested structure
config = api.Dictionary()

audio = api.Dictionary()
audio["sample_rate"] = 44100
audio["buffer_size"] = 512
config["audio"] = audio

midi = api.Dictionary()
midi["channel"] = 1
midi["velocity"] = 100
config["midi"] = midi

# Access nested values
sr = config["audio"]["sample_rate"]      # 44100
channel = config["midi"]["channel"]       # 1

# Iterate keys
for key in config.keys():
    api.post(f"Section: {key}\n")
```

**Lists and Arrays:**

```python
d = api.Dictionary()

# Store Python list (becomes AtomArray internally)
d["values"] = [1, 2, 3, 4, 5]
d["mixed"] = [10, 3.14, "text"]

# Store AtomArray explicitly
arr = api.AtomArray([10, 20, 30])
d["array"] = arr.duplicate()  # Duplicate first, as dict takes ownership
```

**Sharing with `[dict]`:**

```python
d = api.Dictionary("score")          # same data as [dict score]
d.update({"tempo": 120, "notes": [60, {"pitch": 62, "vel": 90}]})
d.to_dict()["notes"][1]["pitch"]     # 62
```

Patch cords carry dictionaries as `dictionary <name>`. In a `pktpy_ext` script:

```python
def dictionary(self, name):          # receives one
    d = api.Dictionary(name)
    d["seen"] = 1
    self._outlets[0].anything("dictionary", name)
```

**File Persistence:**

```python
# Create configuration
settings = api.Dictionary()
settings["theme"] = "dark"
settings["font_size"] = 12
settings["auto_save"] = 1

# Save to file (path=0 for default Max search path)
settings.write("my_settings.json", 0)

# Load from file
loaded = api.Dictionary()
loaded.read("my_settings.json", 0)

theme = loaded.getstring("theme")  # "dark"
```

**Iteration:**

```python
config = api.Dictionary()
config["a"] = 1
config["b"] = 2.5
config["c"] = "text"

# Iterate over keys
for key in config.keys():
    value = config[key]
    api.post(f"{key}: {value}\n")

# Check and delete
if config.has_key("b"):
    config.delete("b")

# Clear all
config.clear()
print(len(config))  # 0
```

**Debug Output:**

```python
d = api.Dictionary()
d["int"] = 42
d["float"] = 3.14
d["string"] = "hello"

# Print to Max console
d.dump()

# Print recursively to system console
d.dump(1, 1)
```

#### Ownership Notes

When storing AtomArray or nested Dictionary objects, the parent dictionary takes ownership:

```python
arr = api.AtomArray([1, 2, 3])
d = api.Dictionary()

# d now owns arr. arr still works and edits the entry.
d["data"] = arr
arr.append(4)

# To keep an independent copy, duplicate it first:
d["copy"] = arr.duplicate()
```

Once the entry is replaced, deleted or cleared, `arr` raises `RuntimeError`. The same applies to nested dictionaries. Storing an object that another entry already owns stores a copy. Storing a dictionary inside itself raises `ValueError`.

---

### api.Object

Wrapper for Max's `t_object*` type. Provides generic access to any Max object, allowing you to wrap existing objects, create new ones, access attributes, and call methods.

#### Constructor

```python
Object()     # Create empty wrapper (null object)
```

#### Methods

**Object Management:**
- `create(classname, *args)`: Create new Max object (takes ownership)
- `wrap(pointer)`: Wrap existing object pointer (no ownership)
- `free()`: Manually free owned object
- `is_null()`: Returns True if object pointer is null

**Object Information:**
- `classname()`: Returns class name as string
- `pointer()`: Returns raw pointer value as integer

**Attribute Access:**
- `getattr(name)`: Get attribute value (returns single value or list)
- `setattr(name, value)`: Set attribute value
- `attrnames()`: Returns list of all attribute names

**Method Calling:**
- `method(name, *args)`: Call object method with optional arguments

#### Ownership Rules

1. **Created objects** (via `create()`) → Owned, will be freed
2. **Wrapped objects** (via `wrap()`) → Not owned, won't be freed
3. **Destructor** → Automatically frees owned objects
4. **Manual free** → Use `free()` to free before destructor

#### Examples

**Wrapping Existing Objects:**

```python
import api

# Wrap an existing Max object (pointer from Max context)
obj = api.Object()
obj.wrap(max_object_pointer)

# Check if valid
if not obj.is_null():
    name = obj.classname()
    api.post(f"Wrapped {name} object\n")
```

**Attribute Access:**

```python
# Get object attributes
obj = api.Object()
obj.wrap(some_buffer_object)

# Single attribute
size = obj.getattr("size")
api.post(f"Buffer size: {size}\n")

# Set attribute
obj.setattr("size", 2048)

# List all attributes
attrs = obj.attrnames()
for attr in attrs:
    try:
        value = obj.getattr(attr)
        api.post(f"{attr}: {value}\n")
    except:
        pass
```

**Calling Methods:**

```python
# Call methods on Max objects
obj = api.Object()
obj.wrap(some_max_object)

# No arguments
obj.method("clear")

# With arguments
result = obj.method("getvalue", 100)

# With multiple arguments
obj.method("set", 10, 20, 30)
```

**Creating New Objects:**

```python
# Create new Max object (requires registered class)
obj = api.Object()

try:
    # Create with classname and arguments
    obj.create("buffer~", "mybuffer", 1000)
    api.post(f"Created: {obj.classname()}\n")
except Exception as e:
    api.error(f"Failed to create: {e}\n")
```

**Ownership Example:**

```python
# Owned object (will be freed)
obj1 = api.Object()
obj1.create("someclass")  # obj1 owns this

# Wrapped object (won't be freed)
obj2 = api.Object()
obj2.wrap(external_pointer)  # obj2 doesn't own this

# Manual cleanup
obj1.free()  # Explicitly free
# obj1 is now null

# obj2 won't be freed when it goes out of scope
```

**Pointer Management:**

```python
# Get pointer value
obj = api.Object()
obj.wrap(some_object)

ptr = obj.pointer()
api.post(f"Object pointer: 0x{ptr:x}\n")

# Pass pointer to another wrapper
obj2 = api.Object()
obj2.wrap(ptr)
```

**Working with Buffer Objects:**

```python
# Example: Working with buffer~ objects
# (Requires actual buffer~ object from Max context)

buffer_obj = api.Object()
buffer_obj.wrap(buffer_pointer)

# Get buffer properties
size_ms = buffer_obj.getattr("size_ms")
channels = buffer_obj.getattr("channels")

api.post(f"Buffer: {size_ms}ms, {channels} channels\n")

# Modify buffer
buffer_obj.setattr("size_ms", 500.0)
buffer_obj.method("clear")
```

**Patcher Object Example:**

```python
# Example: Accessing patcher objects
# (Requires patcher object from Max context)

patcher = api.Object()
patcher.wrap(patcher_pointer)

# Get patcher info
name = patcher.getattr("name")
api.post(f"Patcher: {name}\n")

# Query patcher
box_count = patcher.method("count")
api.post(f"Number of objects: {box_count}\n")
```

#### Error Handling

```python
obj = api.Object()

try:
    # Attempt to create object
    obj.create("unknown_class")
except RuntimeError as e:
    api.error(f"Creation failed: {e}\n")

try:
    # Attempt to access attribute
    value = obj.getattr("nonexistent_attr")
except RuntimeError as e:
    api.error(f"Attribute access failed: {e}\n")
```

#### Use Cases

1. **Dynamic Object Creation**: Create Max objects at runtime
2. **Object Introspection**: Query object properties and capabilities
3. **Attribute Manipulation**: Get/set object attributes programmatically
4. **Method Invocation**: Call object methods from Python
5. **Integration**: Bridge between Python scripts and Max objects

#### Limitations

- Objects must be registered with Max to use `create()`
- Method calling uses `object_method_typed()` (may not work for all methods)
- Attribute access requires proper Max attribute implementation
- Pointer management requires understanding of Max object lifetimes

---

### api.Hashtab

Wrapper for Max's `t_hashtab*` type. Hashtables provide fast key-value storage using symbol keys.

#### Constructor

```python
Hashtab()     # Create new empty hashtab
```

#### Magic Methods

- `__len__()`: Returns number of entries (enables `len(h)`)
- `__contains__(key)`: Check if key exists (enables `key in h`)
- `__getitem__(key)`: Get value by key (enables `h[key]`)
- `__setitem__(key, value)`: Set value by key (enables `h[key] = value`)
- `__repr__()`: Returns string representation like `Hashtab(entries=N)`

#### Methods

**Object Management:**
- `wrap(pointer, owned=False)`: Wrap existing hashtab pointer. With `owned=True`, Python frees it. Use that only when Max says the caller must free it, and only once per pointer.
- `is_null()`: Returns True if hashtab pointer is null
- `pointer()`: Returns raw pointer value as integer

**Key-Value Operations:**
- `store(key, value)`: Store value (int, float, or string) with key
- `lookup(key)`: Lookup value by key (returns value or None)
- `delete(key)`: Remove entry by key
- `clear()`: Remove all entries

**Query:**
- `keys()`: Returns list of all keys (as strings)
- `has_key(key)`: Returns True if key exists
- `getsize()`: Returns number of entries

**Conversion:**
- `to_dict(cls=None)`: Returns a Python dict. A hashtab keeps no types, so objects, and symbols stored by Max, come back as int pointers. With `cls`, every int value is wrapped: `cls()` then `.wrap(pointer)`. Use it only when every int is a pointer to that type.
- `update(dict)`: Store every entry of a dict. Stores nothing if a value has an unsupported type.

#### Supported Value Types

Hashtab values can be:
- `int` → stored as long
- `float` → stored as float
- `str` → returned as str
- `bool` → stored as 0 or 1
- `Object` → returned as its pointer (int)

#### Examples

**Basic Usage:**

```python
import api

# Create hashtab
h = api.Hashtab()

# Store values
h["count"] = 10
h["ratio"] = 0.5
h["name"] = "test"

# Access values
print(h["count"])       # 10
print(h["ratio"])       # 0.5
print(h["name"])        # "test"

# Check membership
print("count" in h)     # True
print("missing" in h)   # False

# Get size
print(len(h))           # 3
```

**Using Methods:**

```python
h = api.Hashtab()

# Store using method
h.store("value", 42)
h.store("pi", 3.14159)
h.store("label", "demo")

# Lookup using method
val = h.lookup("value")     # 42
pi = h.lookup("pi")          # 3.14159
missing = h.lookup("missing") # None

# Get all keys
all_keys = h.keys()
print(all_keys)  # ['value', 'pi', 'label']

# Iterate
for key in h.keys():
    print(f"{key}: {h[key]}")
```

**Deletion:**

```python
h = api.Hashtab()
h["a"] = 1
h["b"] = 2
h["c"] = 3

# Delete single entry
h.delete("b")
print(len(h))  # 2

# Clear all
h.clear()
print(len(h))  # 0
```

**Wrapping Existing Hashtabs:**

```python
# Wrap hashtab from Max context
h = api.Hashtab()
h.wrap(hashtab_pointer)

if not h.is_null():
    # Access existing hashtab data
    for key in h.keys():
        value = h[key]
        api.post(f"{key} = {value}\n")
```

#### Ownership Notes

- New hashtabs (via constructor) are owned and will be freed
- Wrapped hashtabs (via `wrap()`) are not owned

---

### api.Linklist

Wrapper for Max's `t_linklist*` type. Linklists are doubly-linked lists of object pointers.

#### Constructor

```python
Linklist()     # Create new empty linklist
```

#### Magic Methods

- `__len__()`: Returns number of items (enables `len(lst)`)
- `__getitem__(index)`: Get pointer at index (enables `lst[i]`)
- `__repr__()`: Returns string representation like `Linklist(size=N)`

#### Methods

**Object Management:**
- `wrap(pointer, owned=False)`: Wrap existing linklist pointer. With `owned=True`, Python frees it. Use that only when Max says the caller must free it, and only once per pointer.
- `is_null()`: Returns True if linklist pointer is null
- `pointer()`: Returns raw pointer value as integer

**Adding Items:**
- `append(pointer)`: Append object pointer to end
- `insertindex(pointer, index)`: Insert pointer at index
- `extend(items)`: Append every item of a list or tuple

An item is an int pointer, `Object`, `Box` or `Patchline`.

**Accessing Items:**
- `getindex(index)`: Get pointer at index (returns integer)
- `getsize()`: Returns number of items
- `to_list(cls=None)`: Returns a Python list of ints: pointers, or plain numbers if the list holds those, such as path ids. With `cls`, e.g. `api.Object` or `api.Symbol`, each item is wrapped: `cls()` then `.wrap(pointer)`.

```python
boxes = patcher.get_boxes().to_list(api.Box)

# A linklist returned by a Max function or message
lst = api.Linklist()
lst.wrap(pointer)
items = lst.to_list(api.Object)
```

**Removing Items:**
- `chuckindex(index)`: Remove item at index
- `deleteindex(index)`: Delete item at index (same as chuckindex)
- `clear()`: Remove all items

**Reordering:**
- `reverse()`: Reverse order of items
- `rotate(n)`: Rotate items by n positions
- `shuffle()`: Randomly shuffle items
- `swap(i, j)`: Swap items at indices i and j

#### Examples

**Basic Usage:**

```python
import api

# Create linklist
lst = api.Linklist()

# Add some object pointers
obj1_ptr = 0x1000  # Example pointer values
obj2_ptr = 0x2000
obj3_ptr = 0x3000

lst.append(obj1_ptr)
lst.append(obj2_ptr)
lst.append(obj3_ptr)

print(len(lst))  # 3
```

**Accessing Items:**

```python
# Get items by index
first = lst[0]
second = lst[1]
last = lst[-1]  # Negative indexing

# Or use method
ptr = lst.getindex(0)

# Iterate
for i in range(len(lst)):
    ptr = lst[i]
    api.post(f"Item {i}: 0x{ptr:x}\n")
```

**Inserting and Removing:**

```python
lst = api.Linklist()
lst.append(0x1000)
lst.append(0x2000)
lst.append(0x3000)

# Insert at position
lst.insertindex(1, 0x1500)  # Insert between first and second

# Remove by index
lst.chuckindex(2)  # Remove third item

# Clear all
lst.clear()
print(len(lst))  # 0
```

**Reordering:**

```python
lst = api.Linklist()
for i in range(5):
    lst.append(i * 0x1000)

# Reverse
lst.reverse()
print(lst[0])  # Last item now first

# Rotate
lst.rotate(2)  # Rotate 2 positions

# Shuffle
lst.shuffle()  # Random order

# Swap
lst.swap(0, 4)  # Swap first and last
```

**Working with Max Objects:**

```python
# Linklist stores object pointers
lst = api.Linklist()

# Add object pointers from Max context
lst.append(box1_pointer)
lst.append(box2_pointer)

# Wrap pointers with Object wrapper
for i in range(len(lst)):
    ptr = lst[i]
    obj = api.Object()
    obj.wrap(ptr)

    if not obj.is_null():
        name = obj.classname()
        api.post(f"Object {i}: {name}\n")
```

**Wrapping Existing Linklists:**

```python
# Wrap linklist from Max (e.g., patcher box list)
lst = api.Linklist()
lst.wrap(linklist_pointer)

if not lst.is_null():
    api.post(f"List has {len(lst)} items\n")

    for i in range(len(lst)):
        ptr = lst[i]
        api.post(f"  [{i}] 0x{ptr:x}\n")
```

#### Ownership Notes

- New linklists (via constructor) are owned and will be freed
- Wrapped linklists (via `wrap()`) are not owned
- Linklist does NOT own the objects it points to
- Only stores pointers, doesn't manage object lifetimes

---

### api.Patcher

Wrapper for Max's `t_object*` (patcher) type. Provides access to patcher objects for querying and manipulating patch structure.

#### Constructor

```python
Patcher()     # Create empty wrapper (null patcher)
```

#### Methods

**Object Management:**
- `wrap(pointer)`: Wrap existing patcher pointer (no ownership)
- `is_null()`: Returns True if patcher pointer is null
- `pointer()`: Returns raw pointer value as integer

**Navigation:**
- `get_firstobject()`, `get_lastobject()`: the first and last `api.Box`, or None
- `find(varname)`: the `api.Box` with that scripting name, or None
- `get_parentpatcher()`, `get_toppatcher()`: an `api.Patcher`, or None

**Object Management:**
- `newobject(text)`: Create an object from its box text, e.g. `"pack 0 0"`. Returns an `api.Box`. `@varname` in the text does not work; set `box.varname`.
- `deleteobj(box)`: Delete an `api.Box` from the patcher
- `count()`: Returns number of objects in patcher

**Patch Cords:**
- `connect(src, outlet, dst, inlet)`: Connect two boxes of this patcher. Outlets and inlets count from 0. Does nothing if the cord exists.
- `disconnect(src, outlet, dst, inlet)`: Remove a cord. Returns False if there was none.

Both raise `IndexError` for an outlet or inlet the box does not have, and `ValueError` for a box that is not in this patcher.

**Properties:**
- `get_title()`: Get patcher window title
- `set_title(title)`: Set patcher window title
- `get_rect()`: Get patcher window rect as [x, y, width, height]
- `set_rect(x, y, w, h)`: Set patcher window rect

**State:**
- `set_locked(locked)`: Lock (1) or unlock (0) patcher
- `set_dirty(dirty)`: Mark patcher as modified (1) or clean (0). Scripted changes do not mark it.

#### Examples

**Basic Usage:**

```python
import api

# Wrap patcher from Max context
p = api.Patcher()
p.wrap(patcher_pointer)

if not p.is_null():
    # Get patcher info
    title = p.get_title()
    count = p.count()
    api.post(f"Patcher '{title}' has {count} objects\n")
```

**Navigating Objects:**

```python
p = api.Patcher()
p.wrap(patcher_pointer)

# Get first box
box = p.get_firstobject()
if box is not None:
    name = box.classname()
    api.post(f"First object: {name}\n")

# Count objects
total = p.count()
api.post(f"Total objects: {total}\n")
```

**Creating and Connecting Objects:**

```python
me = api.this()                  # the object running this code
p = api.Patcher()
p.wrap(me.get_patcher())

metro = p.newobject("metro 500")
metro.set_rect(20, 300, 80, 22)
metro.varname = "clock"

p.connect(metro, 0, me.get_box(), 0)

# Later, find it by name
p.deleteobj(p.find("clock"))     # also removes its cords
```

**Patcher Hierarchy:**

```python
p = api.Patcher()
p.wrap(patcher_pointer)

# Get parent patcher
parent = p.get_parentpatcher()
if parent is not None:
    title = parent.get_title()
    api.post(f"Parent: {title}\n")

# Get top patcher
top = p.get_toppatcher()
if top is not None:
    title = top.get_title()
    api.post(f"Top: {title}\n")
```

**Window Management:**

```python
p = api.Patcher()
p.wrap(patcher_pointer)

# Get window rect
rect = p.get_rect()  # [x, y, width, height]
api.post(f"Position: ({rect[0]}, {rect[1]})\n")
api.post(f"Size: {rect[2]} x {rect[3]}\n")

# Set window position and size
p.set_rect(100, 100, 800, 600)

# Get/set title
old_title = p.get_title()
p.set_title("My Patcher")
api.post(f"Renamed '{old_title}' to 'My Patcher'\n")
```

**Lock and Dirty State:**

```python
p = api.Patcher()
p.wrap(patcher_pointer)

# Lock patcher
p.set_locked(1)
api.post("Patcher locked\n")

# Unlock patcher
p.set_locked(0)
api.post("Patcher unlocked\n")

# Mark as modified
p.set_dirty(1)
```

#### Use Cases

1. **Patcher Introspection**: Query patcher structure and contents
2. **Dynamic Object Creation**: Create objects programmatically
3. **Window Management**: Control patcher window size and position
4. **Navigation**: Traverse patcher hierarchy
5. **Automation**: Script patcher modifications

---

### api.Box

Wrapper for Max's `t_object*` (box) type. Represents UI boxes in a patcher.

#### Constructor

```python
Box()     # Create empty wrapper (null box)
```

#### Methods

**Object Management:**
- `wrap(pointer)`: Wrap existing box pointer (no ownership)
- `is_null()`: Returns True if box pointer is null
- `pointer()`: Returns raw pointer value as integer

**Box Information:**
- `classname()`: Returns box class name as string
- `get_object()`: Get the object in the box, as an `api.Object`
- `varname`: The scripting name, `""` if none. Can be set; Max changes a name already in use, e.g. to `osc[1]`.

**Position and Size:**
- `get_rect()`: Get box rect as [x, y, width, height]
- `set_rect(x, y, w, h)`: Set box position and size

#### Examples

**Basic Usage:**

```python
import api

# Wrap box from Max context
b = api.Box()
b.wrap(box_pointer)

if not b.is_null():
    # Get box info
    name = b.classname()
    api.post(f"Box class: {name}\n")
```

**Getting Object:**

```python
b = api.Box()
b.wrap(box_pointer)

# Get underlying object
obj = b.get_object()
if not obj.is_null():
    # Access object attributes
    attrs = obj.attrnames()
    api.post(f"Object has {len(attrs)} attributes\n")
```

**Position and Size:**

```python
b = api.Box()
b.wrap(box_pointer)

# Get current position
rect = b.get_rect()  # [x, y, width, height]
api.post(f"Box at ({rect[0]}, {rect[1]})\n")
api.post(f"Size: {rect[2]} x {rect[3]}\n")

# Move box
new_x = rect[0] + 50
new_y = rect[1] + 50
b.set_rect(new_x, new_y, rect[2], rect[3])

# Resize box
b.set_rect(rect[0], rect[1], 200, 100)
```

**Iterating Patcher Boxes:**

```python
# Get all boxes in patcher
p = api.Patcher()
p.wrap(patcher_pointer)

box_ptr = p.get_firstobject()
while box_ptr != 0:
    box = api.Box()
    box.wrap(box_ptr)

    if not box.is_null():
        name = box.classname()
        rect = box.get_rect()
        api.post(f"{name} at ({rect[0]}, {rect[1]})\n")

    # Note: To iterate properly, you'd need next_object()
    # which isn't currently wrapped
    break
```

**Working with Object:**

```python
# Box wrapper gives access to the visual box
b = api.Box()
b.wrap(box_pointer)

# Object wrapper gives access to the underlying Max object
obj_ptr = b.get_object()
obj = api.Object()
obj.wrap(obj_ptr)

# Access box properties
box_name = b.classname()
rect = b.get_rect()

# Access object properties
attrs = obj.attrnames()
for attr in attrs:
    try:
        value = obj.getattr(attr)
        api.post(f"  {attr}: {value}\n")
    except:
        pass
```

#### Use Cases

1. **Box Introspection**: Query box class and properties
2. **Layout Management**: Position and size boxes programmatically
3. **Visual Scripting**: Manipulate patch appearance
4. **Object Access**: Bridge between visual box and underlying object

#### Relationship to Object

- **Box** represents the visual UI element in the patcher
- **Object** represents the underlying Max object
- Use `box.get_object()` to get the object pointer from a box
- Use object wrapper for attributes/methods, box wrapper for position/size

---

### api.this()

The `pktpy` or `pktpy_ext` object that is running the code, as an `api.External`.

- `get_pointer()`: the object, for calls that take an owner pointer.
- `get_patcher()`: its patcher as a pointer, or `None`.
- `get_box()`: its `api.Box`, or `None`.

```python
me = api.this()
patcher = api.Patcher()
patcher.wrap(me.get_patcher())
```

It works while a message runs, and in a `pktpy_ext` script's top level and `__init__`. In an `api.Clock`, `api.Qelem` or `api.defer` callback it raises `RuntimeError`: save the result first. A saved result is invalid once its object is deleted.

---

### Inlets

Add inlets to a live object. `owner` is its pointer, e.g. `api.this().get_pointer()`. New inlets go on the right, so existing patch cords stay.

| Function | The inlet accepts | The object receives |
|-|-|-|
| `proxy_new(owner, id=None, stuffloc=0)` | any message | the same message; `proxy_getinlet(owner)` gives `id`, by default the inlet's index |
| `inlet_new(owner, message=None)` | any message, or only `message` | the same message; `proxy_getinlet` gives 0 |
| `intin(owner, n)` | a number | the message `in<n>`, n from 1 to 9 |
| `floatin(owner, n)` | a number | the message `ft<n>`, n from 1 to 9 |

- Each returns an [`api.Inlet`](api/Inlet.md). `delete()` removes the inlet; `get_num()` is its `id` or `n`.
- `inlet_count(owner)` and `inlet_nth(owner, index)` query any object. An `Inlet` from `inlet_nth` cannot be deleted.
- `pktpy` has no `in<n>` or `ft<n>` messages: use `proxy_new`. A `pktpy_ext` script defines methods `in1`, `ft1` and so on.
- In `pktpy_ext`, set `self.inlets` for inlets the script always has. Add others after `__init__`.
- Added inlets are not saved with the patch. Cords to them are lost when it reopens.
- Do not delete an inlet while handling a message that came through it.
- A proxy keeps its `id` when an inlet to its left is deleted. Delete from the right to keep `id` equal to the index.

```python
me = api.this().get_pointer()
right = api.proxy_new(me)
# later, in code sent to either inlet:
if api.proxy_getinlet(me) == right.get_num():
    api.post("from the right inlet")
```

---

### Presets

Save an object's state in Max's `[preset]`. Connect the left outlet of `[preset]` to the object. When a slot is stored, `[preset]` asks the object for its state, and the object answers with messages. Recalling the slot sends those messages back, in order.

| Function | Recall sends |
|-|-|
| `preset_store(owner, message, *args)` | `message` with `args`: int, float or str |
| `preset_int(owner, n)` | the int `n` |
| `preset_set(owner, n)` | `set n` |

`owner` is the object's pointer. In `pktpy_ext`, define a `preset` method:

```python
def preset(self):
    api.preset_store(self.me, "restore", self.count, self.label)   # self.me: api.this().get_pointer(), from __init__

def restore(self, count, label):
    self.count = count
    self.label = label
```

In `pktpy`, set `@onpreset` to the code to run. Recall can send `exec`, which also bangs the right outlet:

```python
# [pktpy @onpreset save()]
def save():
    api.preset_store(api.this().get_pointer(), "exec", f"x = {x}")
```

- Outside a store the three functions raise `RuntimeError`.
- An int must fit in 32 bits, and a message has at most 29 arguments; otherwise they raise `ValueError`. Floats are stored as 32-bit.
- `preset_get_data_symbol()` returns `"preset_data"`, the SDK's name for the preset buffer.

---

### pattr

A `pktpy_ext` script can give its object one value, which `[pattr]`, `[pattrstorage]` and `[autopattr]` read, set, store and interpolate. Define two methods:

```python
def getvalue(self):
    return [self.count, self.label]

def setvalue(self, count, label):
    self.count = count
    self.label = label
```

Give the object a scripting name, then use `[pattr @bindto <name>]` or `[autopattr]`.

- The value is an int, float, bool or str, or a list of up to 255 of them. For a dict, return `json.dumps(d)`.
- When the script itself changes the value, report it: `api.object_notify(self.me, "modified", 0)`. `self.me` is `api.this().get_pointer()`, saved in `__init__`. Otherwise `[pattr]` sees the change only when it next reads the value.
- Reloading the script resets the value to the one `__init__` sets, and `[pattr]` follows.
- With `@thread main`, a read from the scheduler thread gets the last value read on the main thread.
- `[pktpy]` has no value. Use `@onpreset`.

---

### api.Buffer

A reference to a `buffer~` by name. `ref_new(owner_ptr, name)` binds it; `owner_ptr` is the `pktpy` or `pktpy_ext` object that owns the reference, from `api.this().get_pointer()`; any other class raises `ValueError`. Once the `buffer~` or the owner is deleted, calls raise `RuntimeError`.

- `read(start=0, count=None, channel=0)`: one channel as a list of floats. `count=None` reads to the end.
- `write(values, start=0, channel=0)`: writes a list or tuple of numbers to one channel and marks the buffer changed.
- `peek(frame, channel)`, `poke(frame, channel, value)`: one sample.
- `getframecount()`, `getchannelcount()`, `getsamplerate()`, `exists()`

A range outside the buffer raises `IndexError`: `write` does not resize the buffer. A `write` that raises changes nothing.

```python
buf = api.Buffer()
buf.ref_new(api.this().get_pointer(), "mybuffer")
samples = buf.read(channel=0)
peak = max([abs(s) for s in samples])
if peak > 0:
    buf.write([s / peak for s in samples], channel=0)
```

Use `read` and `write` for ranges: `peek` and `poke` lock the buffer for each sample.

---

### Tables, Files and Databases

- [`api.Table`](api/Table.md): the values of a `[table]`
- [`api.Path` and file functions](api/Path.md): find, read and write files in Max's search path
- [`api.Database`, `api.DBResult`](api/Database.md): SQLite

---

## Sending by Name

### api.send(name, *args)

Sends to every `[receive name]`. Also reaches other objects bound to a name, such as `dsp`. Returns False if nothing has that name.

Arguments are read as a message box reads them:

```python
api.send("synth", 440)             # int
api.send("synth", 1, 2.5, "a")     # list
api.send("synth", "note", 60, 100) # message "note 60 100"
api.send("synth")                  # bang
api.send("dsp", "start")           # audio on, if the patch has signal objects
```

A single list, tuple or `AtomArray` gives its items.

---

## Timed Output

### api.schedule(time, outlet, message, *args)

Send a message out of an `api.Outlet` at a scheduler time in milliseconds. `api.clock_getftime()` is the current time. A time in the past sends at once. Events with the same time keep their order.

```python
now = api.clock_getftime()
out = self._outlets[0]
api.schedule(now, out, "list", 60, 100)
api.schedule(now + 250, out, "list", 60, 0)
```

`api.unschedule(outlet)` drops the pending events of an outlet and returns their number. They are also dropped when the object or the outlet is deleted.

No Python runs when an event is sent. With Overdrive on it is sent on the scheduler thread, so scripts and drawing do not delay it. With Overdrive off, anything that blocks Max delays it. `api.Clock` callbacks run on the main thread in both cases, except in `[pktpy_ext @thread scheduler]`.

To sequence, schedule events a little ahead. The built-in module `clocking` does this; see `examples/pktpy_ext/sequencer.py`. The lookahead must be longer than the main thread is ever blocked. It is also the delay before new input can change the output.

In `pktpy`, wrap an outlet first: `out = api.Outlet()`, then `out.wrap(api.this().get_outlet_left())`.

---

## Threads

Python runs on the main thread unless you choose one of these:

| Need | Use |
|-|-|
| Send computed events on time | `api.schedule` |
| Answer messages and clocks on time | `[pktpy_ext script.py @thread scheduler]` |
| Long computation without blocking Max | `api.Worker` |

Each option uses a separate interpreter, except `api.schedule`. Interpreters share no Python objects.

### @thread scheduler

`[pktpy_ext script.py @thread scheduler]` runs the script on the thread that delivers the message. With Overdrive on, a `metro` or MIDI message runs the script at once, on the scheduler thread. `api.Clock` callbacks also run there. The default, `@thread main`, defers such messages to the main thread. With Overdrive off, the attribute does not improve timing. See `examples/pktpy_ext/arpeggiator.py`.

- The attribute is fixed when the object is created.
- All scheduler objects share one interpreter. `@thread main` objects use another, so `@namespace` does not connect the two.
- One script runs at a time in that interpreter. A slow method, or loading a script, delays the others.
- Garbage collection also delays them: about 2 ms with a list of 200,000 rows. Keep large data out of these scripts.
- Calls for patchers, boxes, patch cords, files, databases and inlets raise `RuntimeError` on the scheduler thread. Use `api.defer`. The deferred function holds the interpreter while it runs, so keep it short.
- With Scheduler in Audio Interrupt on, the script runs on the audio thread, so a slow method can cause dropouts. Keep methods short, or leave the setting off.

### api.Worker(source)

Runs functions on a background thread. `source` is Python code that defines them. It is run on the thread at the first call.

```python
import api

SOURCE = """
def rms(samples):
    total = 0
    for x in samples:
        total += x * x
    return (total / len(samples)) ** 0.5
"""

worker = api.Worker(SOURCE)

def show(result):
    api.post(str(result))

worker.call("rms", [0.5] * 100000, done=show)
```

- `call(name, *args, done=None, error=None)` returns at once. `done(result)` or `error(traceback)` later runs on the main thread. Without `error`, the traceback goes to the Max console.
- `pending()` is the number of calls that have not finished. Check it to skip input that arrives faster than it is processed.

Calls to one worker run in order. Different workers run in parallel. Globals persist between calls.

Limits:

- Arguments and results are copied with `pickle`: numbers, strings, lists, dicts, and so on. `api` objects cannot be passed, and tuples are limited to about 16,000 items.
- Copying uses the calling thread: about 10 ms for 1 million floats, each way.
- The source cannot import `api`. Pass data in, and use the result in `done`.
- A call cannot be stopped, and `@timeout` does not apply to it. Quitting Max ends it.
- Create a worker on the main thread, and keep it for reuse. At most 14 exist at once.
- `pkpy.ComputeThread` cannot use the interpreters that workers have used, from 14 down, or number 15.

### @timeout

`[pktpy @timeout 500]` and `[pktpy_ext script.py @timeout 500]` stop code that runs longer than 500 ms, so that an endless loop does not hang Max. The code raises `TimeoutError`. The default, 0, sets no limit.

- It applies to each message, to loading a script, and to code from a linked `pktpy_repl`. `api.Clock`, `api.Qelem`, `api.defer` and `api.Worker` callbacks have the limit of the code that made them.
- Code that an object runs through its output counts towards the object's own limit.
- One built-in call, such as sorting a long list, is not interrupted. The code stops after it.
- `except Exception` also catches the `TimeoutError`. The code then goes on without a limit.
- `pkpy.watchdog_begin()` is a different limit. It makes code about 60 times slower.

### api.SysMutex()

A Max mutex, for sharing with another external through `pointer()`. Python data does not need one, because interpreters share no objects.

**Warning:** `lock()` can freeze Max. It waits without limit while other code holds the mutex; prefer `trylock()`. pocketpy has no `finally`, so an exception before `unlock()` leaves it locked. See `source/projects/pktpy/api/api_systhread_README.md` for the other hazards.

---

## Built-in Modules

These modules need no files or installation. `import` finds a built-in module before a file of the same name.

| Module | Use in Max |
|-|-|
| `clocking` | Steps in time, free or with the transport; see below |
| `sequencer` | Patterns of notes, Euclidean rhythm; see below |
| `music` | Scales, chords and note names; see below |
| `_clocking`, `_sequencer`, `_music` | The same three in C; see below |
| `easing` | 31 curves for ramps: `easing.InOutSine(0.25)` is 0.146 |
| `array2d` | Grids: step sequencers, cellular automata |
| `vmath` | Vectors, matrices and colours |
| `random` | `choice`, `choices`, `shuffle`, `uniform`, `seed` |
| `math`, `cmath` | Real and complex mathematics |
| `collections`, `heapq`, `bisect` | Queues, priority queues, search in sorted lists |
| `functools`, `operator`, `dataclasses`, `enum` | As in Python, with fewer functions |
| `json`, `pickle`, `base64` | Text and binary formats |
| `time`, `datetime` | Clocks and dates |

`re`, `itertools`, `copy`, `struct` and `statistics` are not available. The [pocketpy module reference](https://github.com/pocketpy/pocketpy/tree/main/docs/modules) describes all modules except `clocking`, `sequencer` and `music`.

**Warning:** `json.loads()` runs its text as Python code. Do not use it on files or messages you do not trust.

`examples/pktpy_ext/life.py` uses `array2d`, `easing` and `music`.

### C variants

`_clocking`, `_sequencer` and `_music` have the same functions and classes as the modules without the underscore, and give the same results. They are usually 3 to 20 times faster. The modules without the underscore are the default: they never use the C variants by themselves.

```python
import _clocking as clocking
from _sequencer import Pattern
```

- Use them for many `Metro` objects at once, or in `[pktpy_ext @thread scheduler]` with `lookahead=0`. With lookahead, both variants play equally on time.
- Objects of both variants work together.
- Each module has its own tables: a scale added to `music.SCALES` is not in `_music.SCALES`.
- `@timeout` also stops the C variants.

[`docs/dev/modules_in_c.md`](https://github.com/shakfu/pktpy/blob/main/docs/dev/modules_in_c.md) has the measurements.

### clocking

```python
import clocking

def step(n, time):
    metro.send(time, outlet, "list", 60, 100, 50)

metro = clocking.Metro(step, bpm=120, division='16n')
metro.start()
```

`Metro` calls `step(n, time)` for steps 0, 1, 2 and so on. Each call comes up to `lookahead` ms before the step's scheduler time, and `send` is `api.schedule` for that time.

| Name | Result |
|-|-|
| `Metro(step, bpm=120.0, division=4, swing=0.0, lookahead=100.0, transport=None)` | All arguments are also attributes that can be set while it runs |
| `metro.start(n=0)`, `metro.stop()` | `stop` drops what `metro.send` scheduled |
| `metro.send(time, outlet, message, *args)` | `api.schedule`, dropped by `stop` |
| `metro.running`, `metro.step_ms` | State, and the length of a step |
| `beats(value)` | `beats('8nd')` is 0.75 |
| `ms(value, bpm)` | `ms('8n', 120)` is 250.0 |

- `division` is the steps per beat, or a note value: `'16n'`, dotted `'8nd'`, triplet `'8nt'`.
- `swing` delays every second step, by 0 to 0.9 of a step.
- A change of tempo, division or swing applies after the steps already scheduled.
- `stop` and transport changes drop all pending events of the outlets that `send` used. Give each `Metro` its own outlet.
- If Max is blocked for longer than the lookahead, missed steps are skipped and the rest stay on the beat.
- An exception in `step` stops the `Metro`.
- Inside a function, `step` cannot see a `metro` that is assigned after its `def`. Use an attribute, such as `self.metro`.
- An `api.Worker` has no `api`, so `Metro` raises `RuntimeError` there. `beats` and `ms` work.

With `transport=api.ITM()`, the transport sets the tempo, start, stop and position, and `n` counts from its start. `Metro` looks at it every 20 ms. The first step after a start can therefore be up to 20 ms late, plus any time the main thread is busy. A beat is 480 ticks, a quarter note, in all time signatures. After a jump or a tempo change, scheduled events are dropped and `step` runs again for them.

### sequencer

```python
import music
import sequencer

pattern = sequencer.Pattern([60, None, 63, [67, 70]], velocity=[110, 80], gate=0.8)

def step(n, time):
    pattern.play(n, time, metro, outlet)
```

`play` sends pitch, velocity and duration lists for `[makenote]`, which ends each note.

| Name | Result |
|-|-|
| `Pattern(steps, velocity=100, gate=0.5, chance=1.0, repeat=1)` | A step is a pitch, a list of pitches or `None`, a rest |
| `pattern.play(n, time, metro, outlet)` | Send the notes of step `n` |
| `pattern.at(n)` | The notes of step `n`: `(offset, pitch, velocity, gate)`, with offset and gate in steps |
| `rotate(n=1)`, `reverse()`, `then(other)`, `transpose(semitones)`, `map(fn)` | A new `Pattern`; `fn` gets each pitch |
| `euclid(hits, steps, rotation=0)` | List of 1 and 0, with the hits spread evenly |
| `rhythm(hits, pitches, ...)` | A `Pattern` with the next pitch on each hit: `rhythm(euclid(3, 8), [60, 63])` |

- `velocity`, `gate`, `chance` and `repeat` are each a number, or a list that repeats at its own length.
- `chance` is the probability that a step plays. `repeat` plays it several times within the step.
- To stay in a scale: `pattern.map(lambda p: music.transpose(p, 2, "C"))`.

### music

```python
import music

music.scale("D3", "dorian")             # [62, 64, 65, 67, 69, 71, 72, 74]
music.snap(61.3, "C", "major")          # 62
music.symbol("F#m7")                    # [66, 69, 73, 76]
music.progression("ii7 V7 Imaj7", "C")  # three chords
music.identify([64, 67, 72])            # 'C/E'
```

- A pitch is a MIDI note number. Note names follow Max: `C3` is 60, middle C.
- `root` is a pitch or a note name. A name without an octave, such as `"Eb"`, is in octave 3.
- `scale` is a name in `music.SCALES`, or a list of semitones above the root. The default is `"major"`.
- Scale steps count from 0, the root. Negative steps go below it.
- An unknown name raises `ValueError`.

| Function | Result |
|-|-|
| `note(name, octave=3)` | Pitch of a note name |
| `name(pitch, flats=False, octave=True)` | Note name of a pitch |
| `mtof(pitch, a4=440.0)`, `ftom(freq, a4=440.0)` | Pitch to Hz and back; pitches can be floats |
| `interval(low, high)` | `"perfect 5th"` |
| `scale(root, scale, octaves=1)` | Pitches, up to and including the root above |
| `step(n, root, scale)` | Pitch `n` scale steps from the root |
| `in_scale(pitch, root, scale)` | Whether the scale has the pitch |
| `snap(pitch, root, scale)` | Nearest pitch of the scale; the lower of two |
| `transpose(pitch, n, root, scale)` | Pitch moved by `n` scale steps |
| `find_scales(pitches, names=None)` | `(root, scale)` pairs that contain all the pitches |
| `chord(root, kind="", inversion=0)` | Pitches of a chord; `kind` is a key of `music.CHORDS`, such as `"m7"`, or a list |
| `symbol(text, octave=3)` | Pitches of `"Cm7"`, `"Bbmaj9"` or `"C/E"` |
| `stack(n, root, scale, size=3)` | Chord on scale step `n`, made of every other step |
| `numeral(text, root, scale)` | Pitches of `"V7"`, `"ii"`, `"viio"` or `"bVII"`. Upper case is major, lower case minor |
| `progression(numerals, root, scale, smooth=False)` | List of chords. With `smooth`, each is voiced near the last |
| `invert(pitches, n=1)` | The lowest pitch moved up an octave, `n` times; the highest down if `n` is negative |
| `lead(previous, pitches)` | The inversion that moves least from the previous chord |
| `identify(pitches, flats=False)` | Chord symbol, or `None` |

`list(music.SCALES)` has 29 names: major, minor and their variants, the modes, pentatonic, blues, symmetric and others.

---

## Transport, Scheduler and Audio State

- `api.ITM().tempo`: tempo of the global transport in beats per minute. Can be set. `api.ITM(name)` is a named transport.
- `api.clock_getftime()`: scheduler time in milliseconds
- `api.sys_getsr()`: sample rate
- `api.sys_getblksize()`: signal vector size
- `api.sys_getdspstate()`: True if audio is on

---

## Parsing Functions

### api.parse(str)

Parse a string into an AtomArray. The string is parsed according to Max's atom syntax rules, automatically determining types (long, float, or symbol).

**Parameters:**
- `str`: String to parse

**Returns:** AtomArray containing the parsed atoms

**Type Detection Rules:**
- Integer numbers → long atoms (e.g., "42")
- Floating-point numbers → float atoms (e.g., "3.14")
- Everything else → symbol atoms (e.g., "hello")

```python
import api

# Parse mixed values
arr = api.parse("hello 42 3.14 world")
print(len(arr))              # 4
print(str(arr[0]))           # "hello" (symbol)
print(int(arr[1]))           # 42 (long)
print(float(arr[2]))         # 3.14 (float)
print(str(arr[3]))           # "world" (symbol)

# Parse numbers only
arr = api.parse("1 2 3 4 5")
total = sum(int(arr[i]) for i in range(len(arr)))
print(total)                 # 15

# Parse symbols only
arr = api.parse("bang float list")
for i in range(len(arr)):
    api.post(f"{str(arr[i])}\n")

# Empty string
arr = api.parse("")
print(len(arr))              # 0

# Single value
arr = api.parse("42")
print(len(arr))              # 1
print(int(arr[0]))           # 42
```

**Use Cases:**
- Converting user input strings to atoms
- Parsing message content
- Quick atom array creation
- Command parsing

**Note:** This function uses Max's `atom_setparse()` C function internally, which follows Max's standard parsing rules.

---

## Object Registration and Notification Functions

Max provides a registration system for objects to communicate with each other. Objects can register themselves in namespaces, and other objects can attach to them to receive notifications.

### api.object_register(namespace, name, pointer)

Register an object in a namespace.

**Parameters:**
- `namespace` (str): Namespace for registration (e.g., "global", "box", "nobox", or custom)
- `name` (str): Name of object in namespace
- `pointer` (int): Pointer to object to register

**Returns:** int - Pointer to registered object (may be different from input)

**Important:** The returned pointer may be different from the input pointer, as Max may duplicate the object. Always use the returned pointer for unregistration.

```python
import api

# Get object pointer (from Object wrapper or elsewhere)
obj = api.Object()
# ... wrap or create object ...
ptr = obj.pointer()

# Register in custom namespace
reg_ptr = api.object_register("myspace", "myobject", ptr)

# Store reg_ptr for later unregistration
```

---

### api.object_unregister(pointer)

Unregister an object from its namespace.

**Parameters:**
- `pointer` (int): Pointer returned from `object_register()`

**Returns:** None

```python
# Unregister using pointer from registration
api.object_unregister(reg_ptr)
```

---

### api.object_findregistered(namespace, name)

Find a registered object by its namespace and name.

**Parameters:**
- `namespace` (str): Namespace to search
- `name` (str): Name of object in namespace

**Returns:** int - Pointer to registered object, or None if not found

```python
# Find registered object
ptr = api.object_findregistered("myspace", "myobject")
if ptr:
    # Wrap and use it
    obj = api.Object()
    obj.wrap(ptr)
    api.post(f"Found: {obj.classname()}\n")
```

---

### api.object_findregisteredbyptr(pointer)

Find the namespace and name of a registered object given its pointer.

**Parameters:**
- `pointer` (int): Pointer to registered object

**Returns:** list - `[namespace, name]` or None if not registered

```python
# Get registration info from pointer
info = api.object_findregisteredbyptr(ptr)
if info:
    namespace, name = info
    api.post(f"Registered as {namespace}::{name}\n")
```

---

### api.object_attach(namespace, name, client_pointer)

Attach a client object to a registered object to receive notifications.

**Parameters:**
- `namespace` (str): Namespace of registered object
- `name` (str): Name of registered object
- `client_pointer` (int): Pointer to client object (the one attaching)

**Returns:** int - Pointer to registered object, or None if not found

```python
# Client attaches to registered object
client_ptr = my_client_obj.pointer()
registered = api.object_attach("myspace", "myobject", client_ptr)

if registered:
    api.post("Successfully attached\n")
```

---

### api.object_detach(namespace, name, client_pointer)

Detach a client object from a registered object.

**Parameters:**
- `namespace` (str): Namespace of registered object
- `name` (str): Name of registered object
- `client_pointer` (int): Pointer to client object to detach

**Returns:** None

```python
# Detach client from registered object
api.object_detach("myspace", "myobject", client_ptr)
```

---

### api.object_attach_byptr(client_pointer, registered_pointer)

Attach to a registered object using direct pointers.

**Parameters:**
- `client_pointer` (int): Pointer to client object
- `registered_pointer` (int): Pointer to registered object

**Returns:** None

```python
# Attach using pointers directly
api.object_attach_byptr(client_ptr, registered_ptr)
```

---

### api.object_detach_byptr(client_pointer, registered_pointer)

Detach from a registered object using direct pointers.

**Parameters:**
- `client_pointer` (int): Pointer to client object
- `registered_pointer` (int): Pointer to registered object

**Returns:** None

```python
# Detach using pointers directly
api.object_detach_byptr(client_ptr, registered_ptr)
```

---

### api.object_notify(object_pointer, message, data_pointer)

Send a notification from a registered object to all attached clients.

**Parameters:**
- `object_pointer` (int): Pointer to object sending notification
- `message` (str): Message/event name (e.g., "modified", "changed", "deleted")
- `data_pointer` (int): Optional pointer to data (use 0 for none)

**Returns:** None

```python
# Notify all attached clients
api.object_notify(reg_ptr, "modified", 0)

# Notify with data pointer
api.object_notify(reg_ptr, "changed", data_ptr)
```

---

### Complete Example

```python
import api

# === Provider Object ===
# Create and register a provider object
provider = api.Object()
# ... create or wrap provider object ...
provider_ptr = provider.pointer()

# Register it
reg_ptr = api.object_register("myapp", "datasource", provider_ptr)
api.post("Provider registered\n")

# === Client Objects ===
# Create client objects that want to listen
client1 = api.Object()
client2 = api.Object()
# ... create or wrap client objects ...

# Clients attach to provider
api.object_attach("myapp", "datasource", client1.pointer())
api.object_attach("myapp", "datasource", client2.pointer())
api.post("Clients attached\n")

# === Notification ===
# Provider notifies all clients of changes
api.object_notify(reg_ptr, "data_changed", 0)
api.post("Notification sent to all clients\n")

# === Cleanup ===
# Clients detach
api.object_detach("myapp", "datasource", client1.pointer())
api.object_detach("myapp", "datasource", client2.pointer())

# Unregister provider
api.object_unregister(reg_ptr)
api.post("Provider unregistered\n")
```

---

### Use Cases

**1. Shared Resources**
```python
# Register a shared buffer
buffer_ptr = api.object_register("buffers", "shared_audio", buf_ptr)

# Multiple processors can find and use it
processor1_accesses = api.object_findregistered("buffers", "shared_audio")
processor2_accesses = api.object_findregistered("buffers", "shared_audio")
```

**2. Event Broadcasting**
```python
# Register event broadcaster
broadcaster_ptr = api.object_register("events", "transport", obj_ptr)

# Listeners attach
api.object_attach("events", "transport", listener1_ptr)
api.object_attach("events", "transport", listener2_ptr)

# Broadcast events
api.object_notify(broadcaster_ptr, "play", 0)
api.object_notify(broadcaster_ptr, "stop", 0)
```

**3. State Synchronization**
```python
# Register state holder
state_ptr = api.object_register("state", "project", state_obj_ptr)

# UI elements attach to stay in sync
api.object_attach("state", "project", ui_slider_ptr)
api.object_attach("state", "project", ui_display_ptr)

# Notify on state changes
api.object_notify(state_ptr, "value_changed", value_ptr)
```

---

### Important Notes

**Pointer Lifetime:**
- Ensure objects exist before registering
- Unregister before freeing objects
- Don't use invalid pointers

**Return Value:**
- `object_register()` may return a different pointer than provided
- Always use the returned pointer for unregistration

**UI Objects:**
- Don't manually register UI objects (they auto-register)
- Don't attach UI objects to themselves

**Namespaces:**
- Common: "global", "box", "nobox"
- Use custom namespaces to avoid conflicts
- Choose meaningful names

**Notification:**
- Clients must implement a `notify` method to receive notifications
- Not all objects support notification
- Message names are arbitrary strings

---

## Console Functions

### api.post(str)

Print a message to the Max console (standard output).

```python
api.post("Hello from Python!\n")
api.post(f"Value: {42}\n")
```

### api.error(str)

Print an error message to the Max console (highlighted in red).

```python
api.error("Something went wrong!\n")
```

**Note:** Remember to include `\n` at the end of messages for proper line breaks.

---

## Symbol Functions

### api.gensym(str)

Create or retrieve an interned symbol. Equivalent to Max's `gensym()` function.

```python
sym = api.gensym("my_symbol")
print(sym.name)  # "my_symbol"

# gensym always returns the same object for the same string
s1 = api.gensym("test")
s2 = api.gensym("test")
print(s1 == s2)  # True
```

---

## Atom Conversion Functions

Module-level functions that mirror Max's C API for atom type conversions.

### api.atom_getlong(atom)

Extract long value from an Atom object. Equivalent to Max's `atom_getlong()`.

```python
a = api.Atom(42)
val = api.atom_getlong(a)  # 42

a = api.Atom(3.7)
val = api.atom_getlong(a)  # 3 (truncated)
```

### api.atom_getfloat(atom)

Extract float value from an Atom object. Equivalent to Max's `atom_getfloat()`.

```python
a = api.Atom(3.14)
val = api.atom_getfloat(a)  # 3.14

a = api.Atom(42)
val = api.atom_getfloat(a)  # 42.0 (converted)
```

### api.atom_getsym(atom)

Extract Symbol from an Atom object. Equivalent to Max's `atom_getsym()`.

```python
a = api.Atom("test")
sym = api.atom_getsym(a)  # Symbol object
print(sym.name)           # "test"
```

**Note**: These module-level functions are equivalent to calling the methods on Atom objects:
- `api.atom_getlong(a)` ≡ `a.getlong()`
- `api.atom_getfloat(a)` ≡ `a.getfloat()`
- `api.atom_getsym(a)` ≡ `a.getsym()`

---

## Utility Functions (Internal)

### py_to_atom(py_val, atom_ptr)

Internal C utility to convert Python value to Max atom. Not directly accessible from Python.

### atom_to_py(atom_ptr)

Internal C utility to convert Max atom to Python value. Not directly accessible from Python.

---

## Usage Examples

### Basic Console Output

```python
import api

api.post("Starting calculation...\n")
result = 42 * 2
api.post(f"Result: {result}\n")
```

### Working with Symbols

```python
import api

# Create symbols for message routing
bang_sym = api.Symbol("bang")
float_sym = api.Symbol("float")

# Check message types
if received_sym == bang_sym:
    api.post("Received bang\n")
elif received_sym == float_sym:
    api.post("Received float\n")
```

### Working with Atoms

```python
import api

# Process incoming atoms
def process_atom(atom):
    if atom.is_long():
        api.post(f"Integer: {atom.value}\n")
    elif atom.is_float():
        api.post(f"Float: {atom.value:.2f}\n")
    elif atom.is_symbol():
        api.post(f"Symbol: {atom.value}\n")

# Create atom list
atoms = [
    api.Atom(10),
    api.Atom(3.14),
    api.Atom("test")
]

for a in atoms:
    process_atom(a)
```

### Type Conversion

```python
import api

# Convert between types
a = api.Atom(42)
api.post(f"Start: {a} (type: {a.type})\n")

# Change to float
a.value = float(a.value) + 0.5
api.post(f"After: {a} (type: {a.type})\n")

# Create symbol from atom value
sym = api.Symbol(str(a.value))
api.post(f"Symbol: {sym}\n")
```

---

## Implementation Notes

### Memory Management

- **Symbols**: Max symbols are globally interned and never freed. The Python `Symbol` wrapper holds only a pointer to the Max symbol table entry.
- **Atoms**: The Python `Atom` wrapper contains an actual `t_atom` struct (16 bytes on most platforms). The atom's lifetime is managed by Python's garbage collector.

### Type Safety

All wrapper types perform type checking:
- `Symbol.__init__()` requires a string argument
- `Atom.value` setter accepts int, float, or string
- Methods validate argument counts and types

### Performance

- Symbol comparisons are pointer comparisons (O(1))
- Atom type checking is a simple enum comparison
- No dynamic memory allocation for individual atoms or symbols

### Integration with pocketpy

These wrappers follow pocketpy v2's Lua-like C API patterns:
- `__new__` allocates user data with `py_newobject()`
- `__init__` initializes the user data
- Properties use `py_bindproperty()` for getter/setter
- All functions return `bool` indicating success/failure
