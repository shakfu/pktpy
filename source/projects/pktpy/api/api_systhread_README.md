# SysMutex API Wrapper

`api.SysMutex` wraps a Max mutex (`t_systhread_mutex`), in `api_systhread.h`. For background computation use `api.Worker`; see "Threads" in `docs/API_REFERENCE.md`.

## Warnings

- **You probably do not need it.** An interpreter runs on one thread at a time, and interpreters share no objects. The only use is a mutex shared with another external, through `pointer()`.
- **It can freeze Max.** `lock()` waits without limit. If the other external holds the mutex, the main thread stops. Prefer `trylock()`.
- **An exception leaves it locked.** pocketpy has no `finally`. Catch exceptions between `lock()` and `unlock()`, then unlock.
- **Unlock in the same call that locked.** Do not return to Max, or wait for a callback, while holding it. A later call can run on another thread, which must not unlock it.
- **Never lock a mutex that the audio thread uses.** Waiting causes dropouts.
- **`pointer()` is valid only while the `SysMutex` exists.** Its deletion frees the mutex, even if another external still uses it.

## Usage

### Basic Locking

```python
import api

mutex = api.SysMutex()

mutex.lock()
shared_data += 1
mutex.unlock()
```

### Try-Lock Pattern

```python
mutex = api.SysMutex()

if mutex.trylock():
    process_shared_data()
    mutex.unlock()
else:
    api.post("Could not acquire lock")
```

## SysMutex Methods

### Constructor

#### `SysMutex()`

Creates a new mutex object.

**Example:**
```python
mutex = api.SysMutex()
```

### Methods

#### `lock()`

Acquire the mutex. Blocks while other code holds it.

**Raises:**
- RuntimeError if this script already holds it
- ValueError if mutex is NULL

**Example:**
```python
mutex.lock()
```

#### `unlock()`

Release the mutex.

**Raises:**
- ValueError if mutex is NULL
- ValueError if mutex is not locked

**Example:**
```python
mutex.unlock()
```

#### `trylock() -> bool`

Try to acquire the mutex without blocking.

**Returns:** True if lock acquired, False otherwise

**Example:**
```python
if mutex.trylock():
    # Got lock
    mutex.unlock()
```

#### `is_locked() -> bool`

Check if mutex is currently locked.

**Returns:** Boolean indicating lock state

**Example:**
```python
if mutex.is_locked():
    api.post("Mutex is locked")
```

#### `pointer() -> int`

Get raw pointer to mutex (for advanced use).

**Returns:** Integer representation of pointer

**Example:**
```python
ptr = mutex.pointer()
```
