// api_buffer.h
// Buffer wrapper for pktpy API

#ifndef API_BUFFER_H
#define API_BUFFER_H

#include <limits.h>

#include "api_common.h"


// ----------------------------------------------------------------------------
// Buffer wrapper - Wrapper for MSP buffer~ objects

typedef struct BufferObject {
    t_buffer_ref* buffer_ref;
    t_object* owner;
    struct BufferObject* next;  // in g_buffers, while buffer_ref is set
} BufferObject;

// A buffer_ref learns that its buffer~ was deleted or replaced only through its
// owner's notify method, so each external forwards notifications to
// buffers_notify() and calls buffers_release() when freed. The mutex is needed
// because a buffer~ can notify from another thread. It is not held while a ref
// is created or freed: those may take the buffer's own lock.
static BufferObject* g_buffers = NULL;
static t_systhread_mutex g_buffers_mutex = NULL;
static t_symbol* g_owner_class = NULL;  // the external's class; set at init

static void buffer_link(BufferObject* buf) {
    systhread_mutex_lock(g_buffers_mutex);
    buf->next = g_buffers;
    g_buffers = buf;
    systhread_mutex_unlock(g_buffers_mutex);
}

// Free the ref, if any.
static void buffer_unref(BufferObject* buf) {
    if (!buf->buffer_ref) {
        return;
    }
    systhread_mutex_lock(g_buffers_mutex);
    for (BufferObject** p = &g_buffers; *p; p = &(*p)->next) {
        if (*p == buf) {
            *p = buf->next;
            break;
        }
    }
    systhread_mutex_unlock(g_buffers_mutex);
    object_free(buf->buffer_ref);
    buf->buffer_ref = NULL;
}

// The external's notify method: pass it on to the refs `owner` owns.
static t_max_err buffers_notify(void* owner, t_symbol* s, t_symbol* msg, void* sender, void* data) {
    if (!g_buffers_mutex) {
        return MAX_ERR_NONE;
    }
    systhread_mutex_lock(g_buffers_mutex);
    for (BufferObject* buf = g_buffers; buf; buf = buf->next) {
        if (buf->owner == owner) {
            buffer_ref_notify(buf->buffer_ref, s, msg, sender, data);
        }
    }
    systhread_mutex_unlock(g_buffers_mutex);
    return MAX_ERR_NONE;
}

// Free the refs `owner` owns; their Buffers then raise. Call in the owner's VM,
// so that its Buffers are not collected meanwhile.
static void buffers_release(void* owner) {
    BufferObject* buf;
    do {
        systhread_mutex_lock(g_buffers_mutex);
        buf = g_buffers;
        while (buf && buf->owner != owner) {
            buf = buf->next;
        }
        systhread_mutex_unlock(g_buffers_mutex);
        if (buf) {
            buffer_unref(buf);
        }
    } while (buf);
}

static bool Buffer__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    BufferObject* wrapper = py_newobject(py_retval(), cls, 0, sizeof(BufferObject));
    wrapper->buffer_ref = NULL;
    wrapper->owner = NULL;
    wrapper->next = NULL;
    return true;
}

static bool Buffer__init__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    py_newnone(py_retval());
    return true;
}

static void Buffer__del__(void* self) {
    buffer_unref((BufferObject*)self);
}

static bool Buffer__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    char buf[256];
    if (self->buffer_ref) {
        t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
        if (obj) {
            t_buffer_info info;
            buffer_getinfo(obj, &info);
            snprintf(buf, sizeof(buf), "Buffer(name='%s', frames=%ld, channels=%ld)",
                     info.b_name ? info.b_name->s_name : "unknown",
                     info.b_frames, info.b_nchans);
        } else {
            snprintf(buf, sizeof(buf), "Buffer(no object)");
        }
    } else {
        snprintf(buf, sizeof(buf), "Buffer(null)");
    }
    py_newstr(py_retval(), buf);
    return true;
}

// Method: ref_new(owner_ptr, name)
// Create a new buffer reference. The owner must be one of this external's
// objects: no other class forwards notifications to it.
static bool Buffer_ref_new(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    BufferObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);   // owner pointer
    PY_CHECK_ARG_TYPE(2, tp_str);   // buffer name

    py_i64 owner_ptr = py_toint(py_arg(1));
    const char* name_str = py_tostr(py_arg(2));

    t_object* owner = (t_object*)owner_ptr;
    t_symbol* name = gensym(name_str);

    if (!owner || object_classname(owner) != g_owner_class) {
        return ValueError("ref_new(): owner must be a %s object, e.g. api.this().get_pointer()",
                          g_owner_class->s_name);
    }

    buffer_unref(self);
    self->buffer_ref = buffer_ref_new(owner, name);
    if (!self->buffer_ref) {
        return RuntimeError("Failed to create buffer reference");
    }
    self->owner = owner;
    buffer_link(self);

    py_newnone(py_retval());
    return true;
}

// Method: ref_set(name)
// Change buffer reference to different buffer
static bool Buffer_ref_set(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    BufferObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null - call ref_new() first");
    }

    const char* name_str = py_tostr(py_arg(1));
    t_symbol* name = gensym(name_str);

    buffer_ref_set(self->buffer_ref, name);

    py_newnone(py_retval());
    return true;
}

// Method: exists()
// Check if buffer exists
static bool Buffer_exists(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        py_newbool(py_retval(), false);
        return true;
    }

    t_atom_long exists = buffer_ref_exists(self->buffer_ref);
    py_newbool(py_retval(), exists != 0);
    return true;
}

// Method: getobject()
// Get buffer object pointer
static bool Buffer_getobject(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);

    if (!obj) {
        py_newnone(py_retval());
        return true;
    }

    py_newint(py_retval(), (py_i64)obj);
    return true;
}

// Method: getinfo()
// Returns [name, samples_ptr, frames, channels, size, samplerate, modtime]
static bool Buffer_getinfo(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    t_buffer_info info;
    t_max_err err = buffer_getinfo(obj, &info);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to get buffer info");
    }

    py_newlistn(py_retval(), 7);

    py_Ref item0 = py_list_getitem(py_retval(), 0);
    py_newstr(item0, info.b_name ? info.b_name->s_name : "");

    py_Ref item1 = py_list_getitem(py_retval(), 1);
    py_newint(item1, (py_i64)info.b_samples);

    py_Ref item2 = py_list_getitem(py_retval(), 2);
    py_newint(item2, info.b_frames);

    py_Ref item3 = py_list_getitem(py_retval(), 3);
    py_newint(item3, info.b_nchans);

    py_Ref item4 = py_list_getitem(py_retval(), 4);
    py_newint(item4, info.b_size);

    py_Ref item5 = py_list_getitem(py_retval(), 5);
    py_newfloat(item5, info.b_sr);

    py_Ref item6 = py_list_getitem(py_retval(), 6);
    py_newint(item6, info.b_modtime);

    return true;
}

// Method: lock()
// Lock buffer for safe access
static bool Buffer_lock(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    t_max_err err = buffer_lock(obj);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to lock buffer");
    }

    py_newnone(py_retval());
    return true;
}

// Method: unlock()
// Unlock buffer
static bool Buffer_unlock(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    t_max_err err = buffer_unlock(obj);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to unlock buffer");
    }

    py_newnone(py_retval());
    return true;
}

// Method: locksamples()
// Lock and get pointer to samples
static bool Buffer_locksamples(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    float* samples = buffer_locksamples(obj);

    if (!samples) {
        py_newnone(py_retval());
        return true;
    }

    py_newint(py_retval(), (py_i64)samples);
    return true;
}

// Method: unlocksamples()
// Unlock samples
static bool Buffer_unlocksamples(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    buffer_unlocksamples(obj);

    py_newnone(py_retval());
    return true;
}

// Method: getchannelcount()
static bool Buffer_getchannelcount(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    t_atom_long count = buffer_getchannelcount(obj);
    py_newint(py_retval(), count);
    return true;
}

// Method: getframecount()
static bool Buffer_getframecount(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    t_atom_long count = buffer_getframecount(obj);
    py_newint(py_retval(), count);
    return true;
}

// Method: getsamplerate()
static bool Buffer_getsamplerate(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    t_atom_float sr = buffer_getsamplerate(obj);
    py_newfloat(py_retval(), sr);
    return true;
}

// Method: setdirty()
static bool Buffer_setdirty(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    t_max_err err = buffer_setdirty(obj);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to set dirty flag");
    }

    py_newnone(py_retval());
    return true;
}

// Method: getfilename()
static bool Buffer_getfilename(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));

    if (!self->buffer_ref) {
        return RuntimeError("Buffer reference is null");
    }

    t_buffer_obj* obj = buffer_ref_getobject(self->buffer_ref);
    if (!obj) {
        return RuntimeError("Buffer object does not exist");
    }

    t_symbol* filename = buffer_getfilename(obj);

    if (!filename || filename == gensym("")) {
        py_newnone(py_retval());
        return true;
    }

    py_newstr(py_retval(), filename->s_name);
    return true;
}

// Lock the samples for `channel`; NULL with an exception set on failure. The
// info is read under the lock, so the buffer cannot be resized in between.
// Release with buffer_unlocksamples(*obj).
static float* buffer_open(py_Ref ref, py_i64 channel, t_buffer_obj** obj, t_buffer_info* info) {
    BufferObject* self = py_touserdata(ref);
    if (!self->buffer_ref) {
        RuntimeError("Buffer reference is null");
        return NULL;
    }
    *obj = buffer_ref_getobject(self->buffer_ref);
    if (!*obj) {
        RuntimeError("Buffer object does not exist");
        return NULL;
    }
    float* samples = buffer_locksamples(*obj);
    if (!samples) {
        RuntimeError("Failed to lock buffer samples");
        return NULL;
    }
    if (buffer_getinfo(*obj, info) != MAX_ERR_NONE) {
        buffer_unlocksamples(*obj);
        RuntimeError("Failed to get buffer info");
        return NULL;
    }
    if (channel < 0 || channel >= info->b_nchans) {
        buffer_unlocksamples(*obj);
        IndexError("Channel index out of range");
        return NULL;
    }
    return samples;
}

// Method: peek(frame, channel)
// Read a single sample value
static bool Buffer_peek(int argc, py_Ref argv) {
    PY_CHECK_ARGC(3);
    PY_CHECK_ARG_TYPE(1, tp_int);  // frame
    PY_CHECK_ARG_TYPE(2, tp_int);  // channel
    py_i64 frame = py_toint(py_arg(1));
    py_i64 channel = py_toint(py_arg(2));

    t_buffer_obj* obj;
    t_buffer_info info;
    float* samples = buffer_open(py_arg(0), channel, &obj, &info);
    if (!samples) {
        return false;
    }
    bool ok = frame >= 0 && frame < info.b_frames;
    float value = ok ? samples[frame * info.b_nchans + channel] : 0;
    buffer_unlocksamples(obj);
    if (!ok) {
        return IndexError("Frame index out of range");
    }

    py_newfloat(py_retval(), value);
    return true;
}

// Method: poke(frame, channel, value)
// Write a single sample value
static bool Buffer_poke(int argc, py_Ref argv) {
    PY_CHECK_ARGC(4);
    PY_CHECK_ARG_TYPE(1, tp_int);    // frame
    PY_CHECK_ARG_TYPE(2, tp_int);    // channel
    API_ARG_FLOAT(3, sample);
    py_i64 frame = py_toint(py_arg(1));
    py_i64 channel = py_toint(py_arg(2));

    t_buffer_obj* obj;
    t_buffer_info info;
    float* samples = buffer_open(py_arg(0), channel, &obj, &info);
    if (!samples) {
        return false;
    }
    bool ok = frame >= 0 && frame < info.b_frames;
    if (ok) {
        samples[frame * info.b_nchans + channel] = (float)sample;
    }
    buffer_unlocksamples(obj);
    if (!ok) {
        return IndexError("Frame index out of range");
    }
    buffer_setdirty(obj);

    py_newnone(py_retval());
    return true;
}

// Method: read(start=0, count=None, channel=0)
// One channel as a list of floats; count None reads to the end
static bool Buffer_read(int argc, py_Ref argv) {
    PY_CHECK_ARG_TYPE(1, tp_int);  // start
    if (!py_isnone(py_arg(2))) {
        PY_CHECK_ARG_TYPE(2, tp_int);  // count
    }
    PY_CHECK_ARG_TYPE(3, tp_int);  // channel
    py_i64 start = py_toint(py_arg(1));
    py_i64 channel = py_toint(py_arg(3));

    t_buffer_obj* obj;
    t_buffer_info info;
    float* samples = buffer_open(py_arg(0), channel, &obj, &info);
    if (!samples) {
        return false;
    }
    py_i64 count = py_isnone(py_arg(2)) ? info.b_frames - start : py_toint(py_arg(2));
    if (start < 0 || start > info.b_frames || count < 0 || count > info.b_frames - start
        || count > INT_MAX) {
        buffer_unlocksamples(obj);
        return IndexError("Frame range out of range");
    }

    py_newlistn(py_retval(), (int)count);
    py_Ref items = py_list_data(py_retval());
    const float* src = samples + start * info.b_nchans + channel;
    for (py_i64 i = 0; i < count; i++) {
        py_newfloat(&items[i], src[i * info.b_nchans]);
    }
    buffer_unlocksamples(obj);
    return true;
}

// Method: write(values, start=0, channel=0)
// Write a list or tuple to one channel; writes nothing if it raises
static bool Buffer_write(int argc, py_Ref argv) {
    py_Ref values = py_arg(1);
    PY_CHECK_ARG_TYPE(2, tp_int);  // start
    PY_CHECK_ARG_TYPE(3, tp_int);  // channel
    py_i64 start = py_toint(py_arg(2));
    py_i64 channel = py_toint(py_arg(3));

    int count;
    py_Ref items;
    if (py_islist(values)) {
        count = py_list_len(values);
        items = py_list_data(values);
    } else if (py_istuple(values)) {
        count = py_tuple_len(values);
        items = py_tuple_data(values);
    } else {
        return TypeError("write(): expected list or tuple, got '%t'", py_typeof(values));
    }
    for (int i = 0; i < count; i++) {
        if (!py_isfloat(&items[i]) && !py_isint(&items[i])) {
            return TypeError("write(): expected int or float, got '%t'", py_typeof(&items[i]));
        }
    }

    t_buffer_obj* obj;
    t_buffer_info info;
    float* samples = buffer_open(py_arg(0), channel, &obj, &info);
    if (!samples) {
        return false;
    }
    if (start < 0 || start > info.b_frames || count > info.b_frames - start) {
        buffer_unlocksamples(obj);
        return IndexError("Frame range out of range");
    }
    float* dst = samples + start * info.b_nchans + channel;
    for (py_i64 i = 0; i < count; i++) {
        py_Ref v = &items[i];
        dst[i * info.b_nchans] = (float)(py_isint(v) ? (double)py_toint(v) : py_tofloat(v));
    }
    buffer_unlocksamples(obj);
    buffer_setdirty(obj);

    py_newnone(py_retval());
    return true;
}

// Method: is_null()
static bool Buffer_is_null(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));
    py_newbool(py_retval(), self->buffer_ref == NULL);
    return true;
}

// Method: pointer()
static bool Buffer_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BufferObject* self = py_touserdata(py_arg(0));
    py_newint(py_retval(), (py_i64)self->buffer_ref);
    return true;
}



#endif // API_BUFFER_H
