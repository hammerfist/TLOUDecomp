// TU 577 (no source path; 0x5b2ff0..0x5b3b9e, 27 functions).  Reconstruction by o55-gunk-2.
//
// Why the path is unknown: no __FILE__ or other path string in the TU.  It sits between
// t1ps4/src/game/player/melee/melee-magnet.cpp (TU 576) and melee-improv-weapon-search.cpp
// (TU 578): the base class of the melee controls of that directory [I].
//
// Contents: the melee control base Unk_14c4430 (unk/game-player.h; vtable 0x14c4440, 31 slots):
// the factory by character type (0x5b30f0, inlined into 0x5b3050 which also calls Init), its
// non-pure slots, its destructors (inline in the class, emitted here with the vtable) and helper
// members used by the derived controls of TUs 579, 582 and 596.  Roles [I].
//
// Member storage at +0x108 follows the TU 1126 API in unk/cutscene.h. [I]
#include "unk/cutscene.h"
#include "unk/ndphys.h"
#include <stddef.h>
#include <stdint.h>

#include "unk/anim-layer.h"       // Unk_AnimStateLayer, Unk_AnimStateInstance, Unk_AnimData, g_1156a40, ...
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/game-ai.h"          // g_156feb0
#include "unk/game-object.h"      // NdGameObject, sub_07e2eb0
#include "unk/game-player.h"      // Unk_14c4430, sub_05d4110, sub_05d57b0, sub_05d23c0, sub_0a0cac0
#include "unk/gamelib-script.h"   // sub_07dcc00, sub_07dea90
#include "unk/joint-modifiers.h"  // Unk_JmObjVf6c0
#include "unk/process.h"          // Process, Unk_TypeRecordIsA, Unk_BoxedValue, sub_0a71ca0, GetProcessDeltaTime
#include "unk/simd-vec.h"

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// @func 0x005b2ff0 sym=_ZN11Unk_14c4430C2Ev
Unk_14c4430::Unk_14c4430()
{
    sub_0936f00((Unk_CastJob*)field_20.m_job);
    auto* array = (Unk_Tu1126Array*)field_108;
    sub_0a0cbe0(array);
    field_105 = 0;
    sub_0a0cbf0(array, 16);
    field_120 = 0;
}

// @func 0x005b3050
Unk_14c4430* sub_05b3050(uint32_t animId, bool flag, Process* pChar, Process* pAction)
{
    Unk_14c4430* pCtrl = sub_05b30f0(pChar);
    if (pCtrl)
        pCtrl->Init(animId, flag, pChar, pAction);
    return pCtrl;
}

// @func 0x005b30f0
// The control for the character's type: 0xa5a63e9b (TU 579), an NPC (TU 582), 0xf2c86c22 (TU 596).
Unk_14c4430* sub_05b30f0(Process* pChar)
{
    if (pChar->field_30 == 0xa5a63e9b)
        return sub_05b6470();
    if (Unk_TypeRecordIsA(pChar->field_38, g_156feb0))
        return sub_05c1ef0();
    if (pChar->field_30 == 0xf2c86c22)
        return sub_05faa20();
    return NULL;
}

// @func 0x005b3140
void Unk_14c4430::vf_98(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pAction;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pAction = (Process*)(q + delta);
}

// @func 0x005b3160
const uint8_t* Unk_14c4430::sub_05b3160()
{
    const bool flag = field_104;
    const uint8_t* pRec = sub_05d4110(m_pAction);
    return flag ? UNK_AT(const uint8_t*, pRec, 0x20) : UNK_AT(const uint8_t*, pRec, 0x28);
}

// @func 0x005b3190
void Unk_14c4430::sub_05b3190(Process* p)
{
    Unk_ProcessHandleRec* pRec = NULL;
    uint32_t id = 0;
    if (p) {
        pRec = p->m_pHandle;
        id = p->field_8c;
    }
    field_10.m_pRec = pRec;
    field_10.m_id = id;
}

// @func 0x005b31b0
// Event 0xdd6fcd47 to the field_10 process, with the float 0.001 (box type 6) as first parameter.
void Unk_14c4430::sub_05b31b0()
{
    Unk_BoxedValue p0, p1, p2, p3, ret;
    *(float*)&p0.m_value = 0.001f;
    p0.m_type = 6;
    p1.m_value = 0;
    p1.m_type = 0;
    p2.m_value = 0;
    p2.m_type = 0;
    p3.m_value = 0;
    p3.m_type = 0;
    sub_0a71ca0(&ret, NULL, 0, 0xdd6fcd47, field_10.m_pRec, field_10.m_id, &p0, &p1, &p2, &p3);
}

// @func 0x005b3240
// As 0x5b31b0 with the event 0x98d727ce.
void Unk_14c4430::sub_05b3240()
{
    Unk_BoxedValue p0, p1, p2, p3, ret;
    *(float*)&p0.m_value = 0.001f;
    p0.m_type = 6;
    p1.m_value = 0;
    p1.m_type = 0;
    p2.m_value = 0;
    p2.m_type = 0;
    p3.m_value = 0;
    p3.m_type = 0;
    sub_0a71ca0(&ret, NULL, 0, 0x98d727ce, field_10.m_pRec, field_10.m_id, &p0, &p1, &p2, &p3);
}

// @func 0x005b32d0
// With a character (vf_60): t = vf_48(), end = sub_05b3490() (minus 1 when the character's slot
// +0x6c0 holds and the action's byte +0x224 is set); true when t < end, where t >= 0 is replaced
// by end unless bit 0x40 of the current anim instance's byte +0xfb is set.
bool Unk_14c4430::vf_b0()
{
    Process* pChar = vf_60();
    if (!pChar)
        return false;
    const float t = vf_48();
    float end = sub_05b3490();
    if (Unk_JmObjVf6c0(pChar) && UNK_AT(uint8_t, m_pAction, 0x224))
        end += -1.0f;
    float x = t;
    if (t >= 0.0f) {
        Unk_AnimStateInstance* pInst = sub_09fbd50(sub_09fad80(sub_07dcc00(pChar)));
        x = end;
        if (UNK_AT(uint8_t, pInst, 0xfb) & 0x40)
            x = t;
    }
    return !(x >= end);   // setb: also true when unordered
}

// @func 0x005b33e0
bool Unk_14c4430::sub_05b33e0(float dt)
{
    const float end = sub_05b3490();
    const float t = vf_48();
    return vf_88() * 30.0f * dt + t > end;
}

// @func 0x005b3490
// vf_50, clamped by sub_05d23c0 of the record object's +0x10 when there is one.
float Unk_14c4430::sub_05b3490()
{
    float end = vf_50();
    const uint8_t* pObj = sub_05b3160();
    if (pObj && UNK_AT(void*, pObj, 0x10)) {
        const float f = sub_05d23c0(UNK_AT(void*, pObj, 0x10), end);
        end = end < f ? end : f;
    }
    return end;
}

// @func 0x005b3510
// { sub_05b33e0(dt) ? end : vf_48(), vf_f0(), end }.
Unk_Float3 Unk_14c4430::sub_05b3510()
{
    const float y = vf_f0();
    const float t = vf_48();
    const float end = sub_05b3490();
    Unk_Float3 r;
    r.x = sub_05b33e0(GetProcessDeltaTime()) ? end : t;
    r.y = y;
    r.z = end;
    return r;
}

// @func 0x005b3650
uint8_t Unk_14c4430::sub_05b3650()
{
    if (field_105)
        return 3;
    return *sub_05b3160();
}

// @func 0x005b3690
void Unk_14c4430::sub_05b3690(const Unk_9f99e0_Entry* pEntry, bool flag, float f0, float f1)
{
    const Unk_9f99e0_Clip* pClip = pEntry->field_28;
    sub_0a0cac0(UNK_AT(void*, pEntry, 0x48), true, false, flag, true, field_108, f0, f1,
                ((float)pClip->field_22 + -1.0f) * (pClip->field_2c * 30.0f));
}

// @func 0x005b36e0
// sub_05b3690 (inlined) for the animation animId of the character (from 0 to f), then, when b
// is set, for the current instance of the layer sub_09fade0 (from its frame to its last frame).
void Unk_14c4430::sub_05b36e0(Process* pChar, uint32_t animId, bool flag, bool b, float f)
{
    void* pAnimCtrl = sub_07dcc00(pChar);
    const Unk_9f99e0_Entry* pEntry = sub_09f99e0(pAnimCtrl, animId);
    if (pEntry)
        sub_05b3690(pEntry, flag, 0.0f, f);
    if (b) {
        const Unk_AnimStateInstance* pInst = sub_09fbd30((const Unk_AnimStateLayer*)sub_09fade0(pAnimCtrl));
        const Unk_9f99e0_Entry* pCur = (const Unk_9f99e0_Entry*)sub_09b6a30(pInst);
        if (pCur) {
            const float frame = sub_09b6bb0(pInst);
            const float maxFrame = sub_09b6c50(pInst);
            sub_05b3690(pCur, pInst->m_12c & 1, frame, maxFrame);
        }
    }
}

// @func 0x005b3820
void Unk_14c4430::sub_05b3820()
{
    Process* pChar = vf_60();
    if (pChar) {
        sub_07e2eb0(static_cast<NdGameObject*>(pChar), field_108);
        field_114 = 0;
    }
}

// @func 0x005b3860
void Unk_14c4430::sub_05b3860()
{
    field_120 = 1;
}

// @func 0x005b3870
// While the melee action runs (sub_05d57b0): move the current anim state's apReference and the
// character's bound frame by the offset from the apReference to the action's frame (+0x100),
// copy the character's new locator into its anim data as a matrix, and set the apReference.
void Unk_14c4430::sub_05b3870()
{
    if (!m_pAction || !sub_05d57b0(m_pAction))
        return;
    Process* pChar = vf_60();
    if (!pChar)
        return;
    Unk_AnimStateLayer* pLayer = sub_09fad80(sub_07dcc00(pChar));
    if (!pLayer)
        return;

    BoundFrame apRef;
    sub_09ce530(pLayer, &apRef);
    __m128 delta = UNK_AT(BoundFrame, m_pAction, 0x100).GetLocatorWs().m_pos.m;
    delta = _mm_sub_ps(delta, apRef.GetLocatorWs().m_pos.m);
    apRef.sub_0a7c000(Unk_Vec4(_mm_add_ps(delta, apRef.GetLocatorWs().m_pos.m)));

    NdGameObject* pObj = static_cast<NdGameObject*>(pChar);
    BoundFrame frame(pObj->m_boundFrame);
    frame.sub_0a7c000(Unk_Vec4(_mm_add_ps(delta, frame.GetLocatorWs().m_pos.m)));
    pObj->sub_07cddc0(frame);
    Unk_AnimData* pAnim = (Unk_AnimData*)sub_07dea90(pChar);

    // Matrix of the new locator: rotation rows from the quaternion (as in
    // Unk_AnimData::SetLocator), translation row with w = 1.
    const Locator loc = frame.GetLocatorWs();
    const __m128 q = loc.m_rot.m;
    const __m128 zero = _mm_setzero_ps();
    __m128 q2 = _mm_add_ps(q, q);
    __m128 qyzx = _mm_permute_ps(q, 0x09);
    __m128 qzxy = _mm_permute_ps(q, 0x12);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 sum = _mm_add_ps(_mm_mul_ps(qzxy, q2), _mm_mul_ps(qyzx, w2));
    __m128 dif = _mm_sub_ps(_mm_mul_ps(qyzx, q2), _mm_mul_ps(qzxy, w2));
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 0x09)), _mm_permute_ps(sq, 0x12));
    sum = _mm_blend_ps(sum, zero, 8);
    dif = _mm_blend_ps(dif, zero, 8);
    diag = _mm_blend_ps(diag, zero, 8);
    Unk_Mat44 m;
    m.row[0].m = _mm_blend_ps(_mm_blend_ps(sum, diag, 1), dif, 4);
    m.row[1].m = _mm_blend_ps(_mm_blend_ps(diag, dif, 1), sum, 4);
    m.row[2].m = _mm_blend_ps(_mm_blend_ps(dif, sum, 1), diag, 4);
    m.row[3].m = _mm_blend_ps(loc.m_pos.m, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    pAnim->SetTransform(m);

    SetApRefOnCurrentState(pLayer, apRef);
}

// @func 0x005b3ac0 sym=_ZN11Unk_14c4430D1Ev
// @func 0x005b3ae0 sym=_ZN11Unk_14c4430D0Ev
// (inline in the class: the base vtable, then the +0x20 member's destructor 0x5c6da0)

// @func 0x005b3b10
void Unk_14c4430::vf_18()
{
}

// @func 0x005b3b20
void Unk_14c4430::vf_30()
{
}

// @func 0x005b3b30
bool Unk_14c4430::vf_40()
{
    return false;
}

// @func 0x005b3b40
bool Unk_14c4430::vf_68()
{
    return false;
}

// @func 0x005b3b50
void Unk_14c4430::vf_b8()
{
}

// @func 0x005b3b60
uint32_t Unk_14c4430::vf_c0()
{
    return g_1156a40;
}

// @func 0x005b3b70
void Unk_14c4430::vf_c8(const Locator& loc)
{
    field_20.sub_05c73f0(loc);
}
