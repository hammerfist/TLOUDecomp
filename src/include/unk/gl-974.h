// gamelib TU 974. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/camera.h"
#include "unk/bound-frame.h"
#include "unk/anim-layer.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"
inline void* operator new(size_t, void* p) noexcept { return p; }
struct Pair { float x, y; };
struct Filter {
    Unk_PidController horizontal, vertical;
    Pair velocity, value, error, output;
    bool initialized;
};
struct Target {
    bool directional;
    BoundFrame frame;
    Unk_Vec4 direction;
    Unk_ProcessHandleRec* record;
    U32 id, pad;
    U8 attachment;
};
struct LookAt {
    Filter filter;
    Target target;
    Pair stick;
    float threshold, limit;
    I32 screen;
    bool active;
};
static_assert(offsetof(Target, record) == 0x80 && offsetof(LookAt, stick) == 0x100, "look-at layout");
void* sub_07e05f0(Process*);
void sub_0c84610(U32);
void sub_0c84640(const char*, ...);
bool sub_09564e0(LookAt*, const Pair*);
void sub_0956510(void*);
