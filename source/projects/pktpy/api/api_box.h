// api_box.h
// Box wrapper - Wrapper for Max patcher box objects (t_jbox / t_object)

#ifndef API_BOX_H
#define API_BOX_H

#include "api_common.h"
#include "api_object.h"

// ----------------------------------------------------------------------------
// Box wrapper

typedef struct {
    t_object* box;
    bool owns_box;
} BoxObject;

static bool Box__new__(int argc, py_Ref argv) {
    py_Type cls = py_totype(argv);
    BoxObject* wrapper = py_newobject(py_retval(), cls, 0, sizeof(BoxObject));
    wrapper->box = NULL;
    wrapper->owns_box = false;
    return true;
}

static bool Box__init__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    py_newnone(py_retval());
    return true;
}

static void Box__del__(void* self) {
    BoxObject* wrapper = (BoxObject*)self;
    // Boxes are owned by the patcher, so we don't free them
    wrapper->box = NULL;
}

static bool Box__repr__(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BoxObject* self = py_touserdata(py_arg(0));

    char buf[256];
    if (self->box) {
        t_symbol* classname = object_classname(jbox_get_object(self->box));
        snprintf(buf, sizeof(buf), "Box(%s, %p)", classname->s_name, self->box);
    } else {
        snprintf(buf, sizeof(buf), "Box(null)");
    }
    py_newstr(py_retval(), buf);
    return true;
}

// Method: wrap(pointer)
static bool Box_wrap(int argc, py_Ref argv) {
    PY_CHECK_ARGC(2);
    BoxObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_int);

    py_i64 ptr = py_toint(py_arg(1));
    if (ptr == 0) {
        return ValueError("Cannot wrap null pointer");
    }

    self->box = (t_object*)ptr;
    self->owns_box = false;

    py_newnone(py_retval());
    return true;
}

// Method: is_null()
static bool Box_is_null(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BoxObject* self = py_touserdata(py_arg(0));
    py_newbool(py_retval(), self->box == NULL);
    return true;
}

// Method: classname()
static bool Box_classname(int argc, py_Ref argv) {
    API_MAIN_THREAD_ONLY();
    PY_CHECK_ARGC(1);
    BoxObject* self = py_touserdata(py_arg(0));

    if (!self->box) {
        return RuntimeError("Box is null");
    }

    t_object* obj = jbox_get_object(self->box);
    t_symbol* classname = object_classname(obj);
    py_newstr(py_retval(), classname->s_name);
    return true;
}

// Method: get_object() - Get underlying Max object
static bool Box_get_object(int argc, py_Ref argv) {
    API_MAIN_THREAD_ONLY();
    PY_CHECK_ARGC(1);
    BoxObject* self = py_touserdata(py_arg(0));

    if (!self->box) {
        return RuntimeError("Box is null");
    }

    t_object* obj = jbox_get_object(self->box);

    if (g_object_type < 0) {
        return RuntimeError("Object type not initialized");
    }

    MaxObject* wrapper = py_newobject(py_retval(), g_object_type, 0, sizeof(MaxObject));
    wrapper->obj = obj;
    wrapper->owns_obj = false;  // Box owns the object

    return true;
}

// Method: get_rect() - Get box rectangle in the patching view
static bool Box_get_rect(int argc, py_Ref argv) {
    API_MAIN_THREAD_ONLY();
    PY_CHECK_ARGC(1);
    BoxObject* self = py_touserdata(py_arg(0));

    if (!self->box) {
        return RuntimeError("Box is null");
    }

    t_rect rect;
    t_max_err err = jbox_get_patching_rect(self->box, &rect);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to get box rectangle");
    }

    // Return as dict: {x, y, width, height}
    py_Ref result = py_retval();
    py_newlistn(result, 4);
    py_newfloat(py_list_getitem(result, 0), rect.x);
    py_newfloat(py_list_getitem(result, 1), rect.y);
    py_newfloat(py_list_getitem(result, 2), rect.width);
    py_newfloat(py_list_getitem(result, 3), rect.height);

    return true;
}

// Method: set_rect(x, y, width, height)
static bool Box_set_rect(int argc, py_Ref argv) {
    API_MAIN_THREAD_ONLY();
    if (argc != 5) {
        return TypeError("set_rect() takes 4 arguments (x, y, width, height)");
    }

    BoxObject* self = py_touserdata(py_arg(0));

    if (!self->box) {
        return RuntimeError("Box is null");
    }

    API_ARG_FLOAT(1, x);
    API_ARG_FLOAT(2, y);
    API_ARG_FLOAT(3, width);
    API_ARG_FLOAT(4, height);

    t_rect rect;
    rect.x = x;
    rect.y = y;
    rect.width = width;
    rect.height = height;

    t_max_err err = jbox_set_patching_rect(self->box, &rect);

    if (err != MAX_ERR_NONE) {
        return RuntimeError("Failed to set box rectangle");
    }

    py_newnone(py_retval());
    return true;
}

// Property: varname, the scripting name; "" if it has none
static bool Box_get_varname(int argc, py_Ref argv) {
    API_MAIN_THREAD_ONLY();
    PY_CHECK_ARGC(1);
    BoxObject* self = py_touserdata(py_arg(0));
    if (!self->box) {
        return RuntimeError("Box is null");
    }
    t_symbol* name = jbox_get_varname(self->box);
    py_newstr(py_retval(), name ? name->s_name : "");
    return true;
}

// Max changes a name that another box has, e.g. to "a[1]".
static bool Box_set_varname(int argc, py_Ref argv) {
    API_MAIN_THREAD_ONLY();
    PY_CHECK_ARGC(2);
    BoxObject* self = py_touserdata(py_arg(0));
    PY_CHECK_ARG_TYPE(1, tp_str);
    if (!self->box) {
        return RuntimeError("Box is null");
    }
    if (jbox_set_varname(self->box, gensym(py_tostr(py_arg(1)))) != MAX_ERR_NONE) {
        return RuntimeError("Failed to set the scripting name");
    }
    py_newnone(py_retval());
    return true;
}

// Method: pointer()
static bool Box_pointer(int argc, py_Ref argv) {
    PY_CHECK_ARGC(1);
    BoxObject* self = py_touserdata(py_arg(0));

    py_i64 ptr = (py_i64)self->box;
    py_newint(py_retval(), ptr);
    return true;
}

#endif // API_BOX_H
