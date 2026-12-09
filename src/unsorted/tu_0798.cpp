// tu_0798.cpp
//
// TU 798, 5 functions, 0x007bcae0 .. 0x007bccb5.  No source path in the image.
//
// What it is: SimplePhysicsObject, an NdRigidBodyObject whose Init gives the body a
// fixed setup (small downward offset, motion type 9).  Name from its type record
// [string-evidence]; class declaration in src/include/unk/game-object.h.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

void sub_0909b90(void* pBody, const Unk_Vec4* a, const Unk_Vec4* b);   // gamephys.cpp [I]
void sub_0908d70(void* pBody, I32 a2);
void sub_0909670(void* pBody, I32 motionType);

Unk_TypeRecord g_16453a8;

// @func 0x007bcae0 sym=_ZL27SimplePhysicsObject_FactoryPvS_
// Name: DB 'SimplePhysicsObject::$TypeFactory' [string-evidence: type record].
static void* SimplePhysicsObject_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(0x520);
    return new (b) SimplePhysicsObject();
}

// @func 0x007bcb40
I32 SimplePhysicsObject::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 rc = NdRigidBodyObject::vf_60(pInfo);
    if (rc <= 0) {
        Unk_Vec4 a = _mm_setr_ps(0.0f, -0.1f, 0.0f, -0.1f);
        Unk_Vec4 b = _mm_setzero_ps();
        sub_0909b90(m_body, &a, &b);
        sub_0908d70(m_body, 3);
        sub_0909670(m_body, 9);
        m_flags |= 0x2000000;
    }
    return rc;
}

// @func 0x007bcbc0
// @func 0x007bcc00 sym=_ZN19SimplePhysicsObjectD0Ev
SimplePhysicsObject::~SimplePhysicsObject()
{
}

// @func 0x007bcc40 sym=_GLOBAL__sub_I_tu_0798.cpp
// Static initialiser: type "SimplePhysicsObject" (parent NdRigidBodyObject, 0x10000).
static void RegisterTypes()
{
    static const char kName[] = "SimplePhysicsObject";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16453a8, (void*)kName, id, SimplePhysicsObject_Factory, 0x10000,
                StringToStringId("NdRigidBodyObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16453a8, g_1520448);
}
static struct Unk_Init798 { Unk_Init798() { RegisterTypes(); } } s_init798;
