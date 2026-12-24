# pktpy Quick Reference

A summary of the `api` module, for `pktpy` and `pktpy_ext`. Details are in `api_reference.md`.

## Import

```python
import api
```

## Console Output

```python
api.post("message")           # Print to console
api.error("error message")    # Print error (red)
```

## Symbols

```python
# Create
s = api.Symbol("name")
s = api.gensym("name")

# Properties
s.name                          # Get string value

# Compare
s1 == s2                        # Compare symbols
s == "string"                   # Compare with string
```

## Atoms

```python
# Create
a = api.Atom()                  # long(0)
a = api.Atom(42)                # long
a = api.Atom(3.14)              # float
a = api.Atom("text")            # symbol
a = api.Atom(sym)               # symbol

# Properties
a.type                          # "long", "float", "symbol"
a.value                         # Get value
a.value = 100                   # Set value (auto-converts)

# Type checks
a.is_long()
a.is_float()
a.is_symbol()

# Pythonic conversions (recommended)
int(a)                          # Like int(a.value): a non-numeric symbol raises
float(a)                        # Like float(a.value)
str(a)                          # Convert to string (__str__)

# Explicit Max conversion methods
a.getlong()                     # Get as long (truncates float; 0 for a symbol)
a.getfloat()                    # Get as float (0.0 for a symbol)
a.getsym()                      # Get as Symbol object

# Module-level conversions
api.atom_getlong(a)
api.atom_getfloat(a)
api.atom_getsym(a)

# Representation
repr(a)                         # Atom(value) format
```

## AtomArrays

```python
# Create
arr = api.AtomArray()               # Empty
arr = api.AtomArray([1, 2, 3])      # From list
arr = api.parse("foo 42 3.14")      # Parse string
arr = api.AtomArray.from_parse("a b c")  # Class method

# Access
arr[0]                              # Get Atom at index
arr[-1]                             # Negative indexing
len(arr)                            # Length

# Modify
arr[0] = 100                        # Set value
arr.append(42)                      # Append
arr.clear()                         # Clear all

# Convert
py_list = arr.to_list()             # To Python list
arr2 = arr.duplicate()              # Copy

# Iterate
for i in range(len(arr)):
    print(arr[i])
```

## Dictionaries

```python
# Create
d = api.Dictionary()                # Empty dictionary

# Access (keys must be strings)
d["key"] = 100                      # Set value
value = d["key"]                    # Get value
value = d.get("key", default)       # Get with default

# Length and membership
len(d)                              # Number of entries
"key" in d                          # Check if key exists
d.has_key("key")                    # Alternative check

# Keys
keys = d.keys()                     # Get all keys as list

# Typed getters (with optional defaults)
d.getlong("key", 0)                 # Get as long
d.getfloat("key", 0.0)              # Get as float
d.getstring("key", "")              # Get as string

# Modify
d["key"] = value                    # Set/update
d.delete("key")                     # Remove entry
d.clear()                           # Remove all

# File I/O (JSON)
d.read(filename, path)              # Load from file
d.write(filename, path)             # Save to file

# Debug
d.dump()                            # Print to console
d.dump(1, 0)                        # recurse, console (positional only)

# Nested structures
d["sub"] = api.Dictionary()         # Nested dict
d["arr"] = [1, 2, 3]                # Stored as AtomArray
```

## Objects

```python
# Create wrapper
obj = api.Object()

# Wrap existing Max object pointer
obj.wrap(pointer)                   # Takes ownership: False

# Create new Max object (if class registered)
obj.create("classname", arg1, arg2) # Takes ownership: True

# Query
obj.is_null()                       # Check if null
obj.classname()                     # Get class name
obj.pointer()                       # Get raw pointer

# Attributes
value = obj.getattr("name")         # Get attribute
obj.setattr("name", value)          # Set attribute
names = obj.attrnames()             # List all attributes

# Methods
result = obj.method("methodname")   # Call method
result = obj.method("method", arg1) # With arguments

# Cleanup
obj.free()                          # Free owned object
```

## Hashtabs

```python
# Create new hashtab
h = api.Hashtab()

# Wrap existing hashtab pointer
h.wrap(pointer)                     # Takes ownership: False

# Access
h["key"] = 100                      # Store integer
h["key"] = 1.5                      # Store float
h["key"] = "value"                  # Store symbol
value = h["key"]                    # Lookup

# Length and membership
len(h)                              # Number of entries
"key" in h                          # Check if key exists

# Keys
keys = h.keys()                     # Get all keys

# Typed methods
h.store("key", 42)                  # Store long
h.store("key", 3.14)                # Store float
h.store("key", "sym")               # Store symbol
val = h.lookup("key")               # Lookup

# Modify
h.delete("key")                     # Remove entry
h.clear()                           # Remove all
size = h.getsize()                  # Get size

# Query
h.is_null()                         # Check if null
h.pointer()                         # Get raw pointer
```

## Linklists

```python
# Create new linklist
lst = api.Linklist()

# Wrap existing linklist pointer
lst.wrap(pointer)                   # Takes ownership: False

# Access
len(lst)                            # Number of items
lst[0]                              # Get item at index (as int pointer)
lst[-1]                             # Negative indexing

# Add items
lst.append(obj_pointer)             # Append object pointer
lst.insertindex(obj_pointer, index) # Insert at index

# Query
ptr = lst.getindex(index)           # Get pointer at index
size = lst.getsize()                # Get size

# Remove
lst.chuckindex(index)               # Remove by index
lst.deleteindex(index)              # Delete by index (same)
lst.clear()                         # Remove all

# Reorder
lst.reverse()                       # Reverse order
lst.rotate(n)                       # Rotate by n positions
lst.shuffle()                       # Random shuffle
lst.swap(i, j)                      # Swap two indices

# Query
lst.is_null()                       # Check if null
lst.pointer()                       # Get raw pointer
```

## Patcher & Box

```python
# Patcher wrapper
p = api.Patcher()
p.wrap(api.this().get_patcher())    # The patcher of this object

# Navigation
first = p.get_firstobject()         # Box, or None
last = p.get_lastobject()           # Box, or None
box = p.find("varname")             # Box with that scripting name, or None
parent = p.get_parentpatcher()      # Patcher, or None
top = p.get_toppatcher()            # Patcher, or None

# Object management
box = p.newobject("gate 4")         # Create object; returns a Box
p.deleteobj(box)                    # Delete object
count = p.count()                   # Object count
p.connect(src_box, 0, dst_box, 0)   # Outlet 0 to inlet 0
p.disconnect(src_box, 0, dst_box, 0)

# Properties
title = p.get_title()               # Get title
p.set_title("New Title")            # Set title
rect = p.get_rect()                 # [x, y, w, h]
p.set_rect(0, 0, 600, 400)          # Set rect

# State
p.set_locked(1)                     # 1 locks, 0 unlocks
p.set_dirty(1)                      # Mark dirty

# Query
p.is_null()                         # Check if null
p.pointer()                         # Get raw pointer

# Box wrapper
b = api.Box()
b.wrap(box_pointer)

# Properties
b.classname()                       # Get class name
obj = b.get_object()                # The Object in the box
b.varname = "name"                  # Scripting name
rect = b.get_rect()                 # [x, y, w, h]
b.set_rect(10, 10, 100, 50)         # Set rect

# Query
b.is_null()                         # Check if null
b.pointer()                         # Get raw pointer
```

## This Object, Sending and Timing

```python
me = api.this().get_pointer()       # This object's pointer. Raises in callbacks: save it

api.send("name", 1, 2.5)            # To every [receive name]
api.send_int(pointer, 5)            # To one object; also send_bang, send_float, ...

clock = api.Clock(0, callback)      # Keep a reference
clock.delay(100)                    # ms; clock.unset() cancels
api.defer(me, callback, arg)        # Run later on the main thread

out = self._outlets[0]              # In pktpy_ext
now = api.clock_getftime()
api.schedule(now + 250, out, "list", 60, 0)     # Exact time, with Overdrive on
```

## Buffers

```python
b = api.Buffer()
b.ref_new(me, "name")               # [buffer~ name]
samples = b.read(0, 512)            # start, count, channel=0
b.write(samples, 0)                 # values, start, channel=0
```

## Background Work

```python
w = api.Worker("def total(xs): return sum(xs)")     # Source code: no api inside
w.call("total", [1, 2, 3], done=on_result, error=on_error)
```

## State (pktpy_ext)

```python
def preset(self):                   # [preset] stores
    api.preset_store(self.me, "restore", self.count)

def getvalue(self):                 # [pattr] reads
    return [self.count]

def setvalue(self, count):          # [pattr] sets
    self.count = count

api.object_notify(self.me, "modified", 0)   # Tell [pattr] about a change
```

## Common Patterns

### Message Router

```python
msg_type = api.Symbol(message)

if msg_type == api.Symbol("bang"):
    handle_bang()
elif msg_type == api.Symbol("float"):
    handle_float(value)
```

### Atom Processor

```python
def process(atom):
    if atom.is_long():
        return atom.value * 2
    elif atom.is_float():
        return atom.value + 0.5
    elif atom.is_symbol():
        return f"Symbol: {atom.value}"
```

### Type Conversion

```python
# Pythonic conversions (recommended)
a = api.Atom(3.7)
i = int(a)                      # 3 (truncated)
f = float(a)                    # 3.7
s = str(a)                      # "3.7"

# Use in expressions
result = int(api.Atom(10)) * 2  # 20
total = float(api.Atom(5)) + 1.5  # 6.5

# Symbol extraction
a = api.Atom("test")
sym = a.getsym()                # Symbol object
print(sym.name)                 # "test"
print(str(a))                   # "test" (string)
```

### Working with Lists

```python
atoms = [api.Atom(x) for x in [1, 2, 3]]

for a in atoms:
    api.post(f"{a.type}: {a.value}\n")
```

### Dictionary Configuration

```python
# Create configuration dictionary
config = api.Dictionary()
config["sample_rate"] = 44100
config["buffer_size"] = 512
config["enabled"] = 1

# Nested settings
audio = api.Dictionary()
audio["device"] = "Built-in"
audio["channels"] = 2
config["audio"] = audio

# Access nested
device = config["audio"]["device"]

# Save/load
config.write("settings.json", 0)
config.read("settings.json", 0)
```

## Full Example

```python
import api

def main():
    # Create symbol
    sym = api.gensym("my_message")
    api.post(f"Created: {sym}\n")

    # Create atoms
    atoms = [
        api.Atom(42),
        api.Atom(3.14),
        api.Atom("test")
    ]

    # Process
    for i, atom in enumerate(atoms):
        api.post(f"[{i}] {atom} - type: {atom.type}\n")

    # Convert types
    atoms[0].value = 100.5  # Now float
    api.post(f"Converted: {atoms[0]}\n")

if __name__ == "__main__":
    main()
```
