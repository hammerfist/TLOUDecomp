// t1ps4/src/game/interactable/push-object.cpp (TU 363, 0x2d9ea0..0x2e03c5, 67 functions).
// Reconstruction by o55-gint-4 (partial: the small accessors, the Active state and two interact
// control slots).  Path from the assert strings ('pSelf' in the interact control's +0x38 slot).
//
// PushObject (type record g_158bae8 "PushObject", parent NdSimpleObject, vtable 0x14a3ab0,
// 0xd20 bytes; unk/game-interactable.h): an object the player pushes or pulls.  Its settings
// record is LookupPointer(+0x5a8) (Unk_PushObjectDef) and further DC records are looked up by
// +0x5ac..+0x5b8.  Its interact control is embedded at +0x4c8 (vtable 0x14a3118).  The vtable
// itself is emitted with push-object-physics-driven.cpp (TU 365).
//
// Not reconstructed (left out, see the report): the type factory 0x2d9ea0 and the static
// initialiser 0x2e0310 (it registers the factory), the large update / movement functions
// (0x2da090, 0x2da760, 0x2dae70, 0x2db0f0, 0x2db940, 0x2dd0f0.., 0x2dff30 Active::Update, ...),
// and the remaining control slots.  o55-gint-5 added the PushObject slot overrides +0x10, +0x158,
// +0x340, +0x510, +0x518, +0x520, +0x618 (0x2ddc00, Locator vf_618() in unk/game-object.h),
// sub_02de3a0 and the control's OnNetInteract (+0x38).
//
// Names with image evidence: PushObject, PushObject::Active (type / state records).  Everything
// else stays sub_ / vf_.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/ndlib-util.h"         // Unk_TypeRecord
#include "unk/script.h"             // LookupPointer
#include "unk/bound-frame.h"
#include "unk/game-object.h"
#include "unk/gamelib-script.h"     // sub_07dcc00, sub_07e00e0, sub_09f6a80
#include "unk/anim-layer.h"         // sub_09f88d0
#include "unk/nd-interactable.h"
#include "unk/game-interactable.h"  // PushObject
#include "unk/game-ai.h"            // sub_0649970
#include "unk/ndphys.h"             // sub_090b000, sub_0909b90, Unk_FloatCtrl
#include "unk/game-net.h"           // Unk_NetIsNetGame, g_15deb40
#include "unk/simd-vec.h"           // UnkV_Dot3
#include "unk/assert.h"

#define PUSH_OBJECT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/interactable/push-object.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;

Unk_TypeRecord  g_158bae8;   // type record "PushObject" (registered by 0x2e0310)
Unk_StateRecord g_158bb78;   // PushObject "Active", priority 6 (registered by 0x2e0310)

// @func 0x002da010
PushObject* sub_02da010(Process* p)
{
    if (!p)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_158bae8) ? (PushObject*)p : NULL;
}

// @func 0x002da050
const PushObject* sub_02da050(const Process* p)
{
    if (!p)
        return NULL;
    return Unk_TypeRecordIsA(p->field_38, &g_158bae8) ? (const PushObject*)p : NULL;
}

// @func 0x002da720
const Unk_PushObjectDef* PushObject::sub_02da720() const
{
    return (const Unk_PushObjectDef*)LookupPointer(field_5a8);
}

// @func 0x002da730
// a: +0xd08 = 2.0; otherwise +0xd08 = -1.0 and the low byte of NdSimpleObject +0x400 cleared
// (a byte store [V 0x2da74e]).  Roles UNRESOLVED.
void PushObject::sub_02da730(bool a)
{
    if (a) {
        field_d08 = 2.0f;
    } else {
        *(U8*)&field_400 = 0;
        field_d08 = -1.0f;
    }
}

// @func 0x002dad40
// The object has a joint cache and the joint jointId.
bool PushObject::sub_02dad40(StringId32 jointId)
{
    if (!sub_09f88d0(sub_07dcc00(this)))
        return false;
    return sub_07e00e0(this, jointId) >= 0;
}

// @func 0x002dad80
// Locator of joint jointId.  The result is left unwritten when there is no joint cache or no
// such joint (as compiled [V 0x2dadaa, 0x2dadb9]).
Locator PushObject::sub_02dad80(StringId32 jointId)
{
    Locator loc;
    void* pJoints = sub_09f88d0(sub_07dcc00(this));
    if (pJoints) {
        const I32 index = sub_07e00e0(this, jointId);
        if (index >= 0)
            loc = *sub_09f6a80(pJoints, index);
    }
    return loc;
}

// @func 0x002dadf0
// Relocate: the interact control (a virtual call), then the +0x6e8 object (sub_08f3fe0 relocates a
// float controller, so +0x6e8 is one [I]) and the pointer itself.
void PushObject::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    m_interactCtrl.vf_18(delta, lo, hi);
    if (field_6e8)
        sub_08f3fe0((Unk_FloatCtrl*)field_6e8, delta, lo, hi);
    char* q = (char*)field_6e8;
    if (q < (char*)hi && q >= (char*)lo && q)
        field_6e8 = q + delta;
    NdSimpleObject::vf_10(delta, lo, hi);
}

// @func 0x002dc890
Unk_Vec4 PushObject::sub_02dc890()
{
    const Locator loc = m_boundFrame.GetLocatorWs();
    return Unk_Vec4(_mm_sub_ps(loc.m_pos.m, field_420.m));
}

// @func 0x002dced0
// Base slot, then (when the +0x2c8 object exists) sub_07fe830 with the previous position +0x5c0
// and the current world position, which becomes the new +0x5c0.  Roles UNRESOLVED.
void PushObject::vf_340()
{
    NdSimpleObject::vf_340();
    void* p = sub_07e29c0(this);
    if (p) {
        Locator loc = m_boundFrame.GetLocatorWs();
        Unk_Vec4 pos = loc.m_pos;
        sub_07fe830(p, &field_5c0, &pos, this, 0, 0.0f, 0.01f);
        field_5c0 = pos;
    }
}

// @func 0x002dcf50
// In network games the object is removed from the net interactable manager (no kill).
void PushObject::vf_158()
{
    sub_02e9220();
    sub_02e15b0();
    if (Unk_NetIsNetGame())
        g_15deb40.RemoveNetInteractable(field_a8, false);
    NdSimpleObject::vf_158();
    sub_02d6180();
}

// @func 0x002ddbc0
Unk_ProcessStateObj* PushObject::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x002ddbf0
void PushObject::vf_58()
{
    sub_0a802a0(this, &g_158bb78);
}

// @func 0x002ddc00
Locator PushObject::vf_618()
{
    Locator loc = m_boundFrame.GetLocatorWs();
    if (RigidBody* pBody = sub_02e1220(false))
        loc = sub_090b000(pBody);
    return loc;
}

// @func 0x002de130
// a1: the world locator to move to (copied into +0x530; +0x550 = 3).  Roles UNRESOLVED.
void PushObject::vf_510(U64 a1)
{
    field_550 = 3;
    field_530 = *(const Locator*)a1;
    sub_02e16d0();
    sub_07cdd90(field_530);
    sub_02da730(false);
    vf_248();
}

// @func 0x002de1a0
// a1: a locator (copied into +0x560); the current world locator goes to +0x580.  Roles UNRESOLVED.
void PushObject::vf_518(U64 a1, float f1, float f2)
{
    field_5a0 = f2;
    field_5a4 = f1;
    field_560 = *(const Locator*)a1;
    field_580 = m_boundFrame.GetLocatorWs();
    sub_02da730(false);
    vf_248();
}

// @func 0x002de230
// Both vectors longer than 0.1 (squared xyz length > 0.01): pass them to the root body.  The
// body is fetched twice (as compiled).
void PushObject::vf_520(U64 a1, U64 a2)
{
    const Unk_Vec4* pA = (const Unk_Vec4*)a1;
    const Unk_Vec4* pB = (const Unk_Vec4*)a2;
    if (_mm_cvtss_f32(UnkV_Dot3(pA->m, pA->m)) > 0.01f &&
        _mm_cvtss_f32(UnkV_Dot3(pB->m, pB->m)) > 0.01f && sub_02e1220(false))
        sub_0909b90(sub_02e1220(false), pA, pB);
}

// @func 0x002de2d0
U32 PushObject::vf_460()
{
    return 0xe78389b9;
}

// @func 0x002de2e0
// Callers: DoLinearCollisionCheck (0x517520).
void PushObject::sub_02de2e0(U32* pA, U32* pB)
{
    const Unk_PushObjectDef* pDef = (const Unk_PushObjectDef*)LookupPointer(field_5a8);
    *pA = pDef->field_a4;
    *pB = pDef->field_a8;
}

// @func 0x002de310
// Callers: DoRotationCollisionCheck (0x517630).
void PushObject::sub_02de310(U32* pA, U32* pB)
{
    const Unk_PushObjectDef* pDef = (const Unk_PushObjectDef*)LookupPointer(field_5a8);
    *pA = pDef->field_ac;
    *pB = pDef->field_b0;
}

// @func 0x002de340
float PushObject::sub_02de340()
{
    return ((const Unk_PushObjectDef*)LookupPointer(field_5a8))->field_a0;
}

// @func 0x002de360
// +0x67c when sub_0649970() (difficulty [I], game-ai.h) is 3 or 4 (called twice), else +0x678.
U32 PushObject::sub_02de360()
{
    if (sub_0649970() == 3 || sub_0649970() == 4)
        return field_67c;
    return field_678;
}

// @func 0x002de3a0
// No callers or table references in the image.  conj(+0x430) * (world rotation).
Unk_Vec4 PushObject::sub_02de3a0()
{
    const Locator loc = m_boundFrame.GetLocatorWs();
    return Unk_Vec4(UnkQ_Mul(UnkQ_Conj(field_430.m), loc.m_rot.m));
}

// @func 0x002de450
const void* PushObject::sub_02de450()
{
    return LookupPointer(field_5ac);
}

// @func 0x002de460
// Record of at least three floats: sub_02e4510 reads [1] and [2] as a range [V 0x2e451e].
const float* PushObject::sub_02de460()
{
    return (const float*)LookupPointer(field_5b0);
}

// @func 0x002de470
const void* PushObject::sub_02de470()
{
    if (!field_5b4)
        return NULL;
    return LookupPointer(field_5b4);
}

// @func 0x002de490
const void* PushObject::sub_02de490()
{
    if (!field_5b8)
        return NULL;
    return LookupPointer(field_5b8);
}

// @func 0x002de4b0
I32 PushObject::sub_02de4b0()
{
    const Unk_PushObjectDef* pDef = (const Unk_PushObjectDef*)LookupPointer(field_5a8);
    if (!pDef)
        return -1;
    return pDef->field_b8;
}

// @func 0x002df500
bool PushObject::sub_02df500()
{
    const Unk_PushObjectDef* pDef = (const Unk_PushObjectDef*)LookupPointer(field_5a8);
    if (!pDef)
        return false;
    const I32* pCount = pDef->field_c0;
    if (!pCount)
        return false;
    return *pCount > 0;
}

// @func 0x002df830
void Unk_PushInteractControl::vf_20(Process* pObj)
{
    vf_00(pObj);
}

// @func 0x002df9e0
// Base radii, then m_a = -1.5 (alt) or -1.0 and m_b = 1.5.
void Unk_PushInteractControl::vf_50(Unk_InteractRadii* pOut, const void* a, const void* b, bool alt)
{
    NdInteractControl::vf_50(pOut, a, b, alt);
    pOut->m_a = alt ? -1.5f : -1.0f;
    pOut->m_b = 1.5f;
}

// @func 0x002dfe50
// Name: OnNetInteract [string-evidence: assert function name].  Remove (kill) the object from the
// net interactable manager.  a, b are not read.
void Unk_PushInteractControl::vf_38(Process* pObj, U32 a, float b)
{
    PushObject* pSelf = sub_02da010(pObj);
    RECON_ASSERT(pSelf, "pSelf", PUSH_OBJECT_FILE, "OnNetInteract", 0x76f);
    g_15deb40.RemoveNetInteractable(pSelf->field_a8, true);
}

// Destructors of the interact control: inline in unk/game-interactable.h, emitted here with its
// vtable (key function vf_20).
// @func 0x002dfee0 sym=_ZN23Unk_PushInteractControlD0Ev
// @func 0x002dfed0 sym=_ZN23Unk_PushInteractControlD1Ev

// @func 0x002dff10 sym=_ZN10PushObject6ActiveD0Ev

// @func 0x002dff00 sym=_ZN10PushObject6ActiveD1Ev
PushObject::Active::~Active()
{
}
