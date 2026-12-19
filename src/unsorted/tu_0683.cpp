// tu_0683.cpp
//
// TU 683 (0x6be460..0x6be86f, 9 functions, all reconstructed).  No source path: the TU has no
// assert.  Reconstruction by play-3.  It lies between projectile-throwable.cpp (TU 682) and
// process-weapon-base.cpp, in the range of t1ps4/src/game/weapon/ [I].
//
// FireExtinguisher: a simple object that bursts once when it is shot.  Name [N]: type record
// 'FireExtinguisher' (parent 'NdSimpleObject') registered by the static initialiser.
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"      // Unk_TypeRecord, StringToStringId
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/script.h"          // LookupPointer
#include "unk/game-object.h"     // NdSimpleObject, sub_091dd60
#include "unk/ndphys.h"          // sub_0947cb0
#include "unk/game-ai.h"         // sub_0104b10
#include "unk/game-net.h"        // Unk_NetAttack, sub_003dd90
#include "unk/game-weapon.h"     // sub_06ba550

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static Unk_StaticWord g_16102a8(0);   // [V] 0; no use found
Unk_TypeRecord g_16102b0;   // type "FireExtinguisher"

// vtable 0x14d3f58 (208 slots), 0x420 bytes.  File-local: no other TU uses the class.
class FireExtinguisher : public NdSimpleObject
{
public:
    virtual ~FireExtinguisher();                      // +0x000 0x6be7c0, +0x008 D0 0x6be7d0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 0x6be540
    virtual void vf_78(Unk_Event* pEvent);            // +0x078 0x6be5b0

    void sub_06be610();                               // 0x6be610 the burst

    // The flag at +0x40c is the first member of the original class; game-object.h declares +0x40c in
    // the base (field_40c, used by two other subclasses), so it is reached through it.
    U8& Burst() { return *(U8*)&field_40c; }

    U8 pad_410[0x10];
};
static_assert(sizeof(FireExtinguisher) == 0x420, "FireExtinguisher");

// @func 0x006be460
// Name: DB 'FireExtinguisher::$TypeFactory' [string-evidence: type record].
static void* FireExtinguisher_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(FireExtinguisher));
    return new (b) FireExtinguisher;
}

// @func 0x006be4c0
// Checked downcast.
const FireExtinguisher* sub_06be4c0(const Process* p)
{
    return p != NULL && Unk_TypeRecordIsA(p->field_38, &g_16102b0) ? (const FireExtinguisher*)p : NULL;
}

// @func 0x006be500
// Checked downcast, same code as 0x6be4c0.  INFERRED: the const and the non-const form; which is
// which is unknown.
FireExtinguisher* sub_06be500(Process* p)
{
    return p != NULL && Unk_TypeRecordIsA(p->field_38, &g_16102b0) ? (FireExtinguisher*)p : NULL;
}

// @func 0x006be540
// Init: the body gets layer 11 with the spawn key 0xc6cc3582 set, else 4 (roles [I]).
I32 FireExtinguisher::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    Burst() = 0;
    const I32 r = NdSimpleObject::vf_60(pInfo);
    if (field_210 != NULL) {
        const bool def = false;
        const bool b = pInfo->vf_08(0xc6cc3582, &def);   // UNRESOLVED: key
        // Q14: two calls (tail-merged), not one call with a selected argument [V 0x6be588].
        if (b) sub_091dd60(field_210, 0xb);
        else sub_091dd60(field_210, 4);
    }
    return r;
}

// @func 0x006be5b0
// Attack event with damage: burst once.
void FireExtinguisher::vf_78(Unk_Event* pEvent)
{
    if (*(const StringId32*)pEvent == 0x0539335e && !Burst()) {
        const Unk_NetAttack* pAttack = sub_003dd90(pEvent);
        if (pAttack != NULL && pAttack->m_damage != 0) {
            Burst() = 1;
            sub_06be610();
        }
    }
    NdDrawableObject::vf_78(pEvent);
}

// @func 0x006be610
// Blast (sub_06ba550, effect ids from the script record 0xb57a47bd) and a push of the first body at
// a point up to 0.55 off the object's position in each axis.
void FireExtinguisher::sub_06be610()
{
    BoundFrame frame(m_boundFrame);
    const Unk_Vec4 dir(_mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    frame.sub_0a7c0a0(sub_0c6e230(dir, up, true));

    const U32* pDef = (const U32*)LookupPointer(0xb57a47bd);
    sub_06ba550(&frame, pDef[0x98 / 4], pDef[0x9c / 4], this, false);

    if (field_210 == NULL || *(const U32*)((const U8*)field_210 + 0x10) == 0)
        return;
    const float x = (sub_0104b10() + -0.5f) * 1.1f;
    const float y = (sub_0104b10() + -0.5f) * 1.1f;
    const float z = (sub_0104b10() + -0.5f) * 1.1f;
    Unk_RigidBodyData* pBody = *(Unk_RigidBodyData* const*)((const U8*)field_210 + 0x48);
    const __m128 offset = _mm_setr_ps(x, y, z, y);
    const Unk_Vec4 point(_mm_add_ps(offset, m_boundFrame.GetLocatorWs().m_pos.m));
    const Unk_Vec4 impulse(_mm_set1_ps(50.0f));
    sub_0947cb0(pBody, &point, &impulse);
    sub_091dd60(field_210, 9);
}

// @func 0x006be7c0
// @func 0x006be7d0 sym=_ZN16FireExtinguisherD0Ev
FireExtinguisher::~FireExtinguisher()
{
}

// @func 0x006be7f0 sym=_GLOBAL__sub_I_tu_0683.cpp
static void RegisterTypes()
{
    static const char kName[] = "FireExtinguisher";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_16102b0, (void*)kName, id, FireExtinguisher_Factory, 0x10000, StringToStringId("NdSimpleObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16102b0, g_1520448);
}
static struct Unk_Init683 { Unk_Init683() { RegisterTypes(); } } s_init683;
