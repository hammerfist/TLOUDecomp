// TU 1581 (0xcd01f0..0xcd03c9, 9 functions).  Source path unknown (no path string in the TU).
// Reconstruction by opus-fin-1.
//
// Library reflection records of havokGraphicsShape and its nested JointLinkData: two hkClass
// objects (0x1b87bf0, 0x1b87c70) and two type records (0x1b87c40, 0x1b87cc0), built by the static
// initialiser, plus their accessors and in-place load callbacks.  The class names are the
// strings passed to the records [N].  Built without the stack protector like the game code, so
// treated as Naughty Dog code (docs/subsystems/overview.md section 9); the classes are
// implemented in TU 1582 (tu_1582.cpp).
#include <stddef.h>
#include <stdint.h>

#include "unk/ndphys.h"

inline void* operator new(size_t, void* p) noexcept { return p; }

extern Unk_HkClass g_1b87bf0;
extern Unk_HkClass g_1b87c70;

// @func 0x00cd01f0
const Unk_HkClass* sub_0cd01f0()
{
    return &g_1b87bf0;
}

// The JointLinkData record's load callbacks: nothing to do for a plain struct.
// @func 0x00cd0200
void sub_0cd0200(void* p, int32_t finishing)
{
}

// @func 0x00cd0210
void sub_0cd0210(void* p)
{
}

// Kept out of line in the original (called from the initialiser) [V 0xcd031c, 0xcd03be].
// @func 0x00cd0220 sym=_ZN14Unk_HkTypeInfoC2EPKcS1_PFvPviEPFvS2_EPKvm
__attribute__((noinline)) Unk_HkTypeInfo::Unk_HkTypeInfo(const char* name, const char* scopedName,
                                                         void (*finish)(void*, int32_t), void (*cleanup)(void*),
                                                         const void* vtable, size_t size)
{
    m_name = name;
    m_scopedName = scopedName;
    m_finish = finish;
    m_cleanup = cleanup;
    m_vtable = vtable;
    m_size = size;
}

// @func 0x00cd0240
const Unk_HkClass* sub_0cd0240()
{
    return &g_1b87c70;
}

// Finish callback: rebuilds the vtable of a shape loaded in place.
// @func 0x00cd0250
void sub_0cd0250(void* p, int32_t finishing)
{
    Unk_HkFinishLoadedObjectFlag f;
    f.m_finishing = finishing;
    ::new (p) havokGraphicsShape(f);
}

// Cleanup callback: virtual destructor (slot 0).
// @func 0x00cd0260
void sub_0cd0260(void* p)
{
    static_cast<havokGraphicsShape*>(p)->~havokGraphicsShape();
}

// The class's vtable for the type record: the address point of vtable 0x14f5a98 (lea + add 0x10;
// no object is constructed).  It runs during static initialisation, before Havok's per-thread
// memory router exists, so it must not build or destroy an object.
// @func 0x00cd0270 sym=_Z11sub_0cd0270v
__attribute__((noinline)) const void* sub_0cd0270()
{
    return vt_014f5a98 + 2;
}

Unk_HkClass g_1b87bf0("havokGraphicsShapeJointLinkData", NULL, 0x30, NULL, 0, NULL, 0, g_14f59f0, 3,
                      NULL, NULL, 0, 0);
Unk_HkTypeInfo g_1b87c40("havokGraphicsShapeJointLinkData", "!havokGraphicsShape::JointLinkData",
                         sub_0cd0200, sub_0cd0210, NULL, 0x30);
Unk_HkClass g_1b87c70("havokGraphicsShape", &g_1c08110, 0x28, NULL, 0, NULL, 0, g_14f5a70, 1,
                      NULL, NULL, 0, 0);
Unk_HkTypeInfo g_1b87cc0("havokGraphicsShape", "!havokGraphicsShape", sub_0cd0250, sub_0cd0260,
                         sub_0cd0270(), 0x28);

// @func 0x00cd0280 sym=_GLOBAL__sub_I_tu_1581.cpp
