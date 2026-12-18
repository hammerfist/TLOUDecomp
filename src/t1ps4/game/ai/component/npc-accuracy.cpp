// t1ps4/src/game/ai/component/npc-accuracy.cpp (TU 228, 0x1d1b30..0x1d240f, 8 functions; 8 reconstructed).
// Reconstruction by opus55-speech-1 and pending2.  Path from the assert strings.
//
// An NPC accuracy component (0x60 bytes [I], embedded in the NPC; set up by sub_00969d0
// in npc.cpp): a handle to the owning NPC, the id of an accuracy point curve (DC module
// 0x24cb07f6, default 0x7713eab6, refreshed from the weapon skill +0x40), a smoothed aim
// direction (+0x20, with its rate at +0x40) and a smoothed scalar (+0x34, rate +0x50).
//
// Names with image evidence: Update, pOwner->GetWeaponSkill() (assert in 0x1d1c10).
// The class name is INFERRED from the file name.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"
#include "unk/simd-vec.h"

// gamelib/gameplay/ai/point-curve.cpp (TU 872): evaluate a point curve (first word =
// point count). [I]
struct Unk_PointCurve
{
    U32 m_count;   // +0x00 [V] 0 = empty
};
float sub_0866810(const Unk_PointCurve* pCurve, float x);
const void* sub_0bc4d50(uint32_t sid, uint32_t moduleId, const void* def);   // DC lookup (unk/script.h)

static const StringId32 kPointCurveModule = 0x24cb07f6;   // [I] DC type of the curve

class Unk_NpcAccuracy
{
public:
    Unk_NpcAccuracy();
    void Update();
    void sub_01d1b80(Process* pOwner);
    float sub_01d21d0(const Unk_Vec4* pTargetPos);
    bool  sub_01d2300(const float* pIn, float* pOut);
    const Unk_PointCurve* sub_01d2400() const;
    float sub_01d2350() const;

    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x00 [V]
    U32                   m_ownerId;     // +0x08 [V]
    U32                   pad_0c;
    StringId32            m_curveId;     // +0x10 [V]
    U8                    pad_14[0x0c];
    Unk_Vec4              m_dir;         // +0x20 [V] smoothed aim direction
    float                 field_30;      // +0x30 [V]
    float                 field_34;      // +0x34 [V] smoothed scalar
    U8                    pad_38[8];
    Unk_Vec4              m_dirRate;     // +0x40 [V]
    float                 field_50;      // +0x50 [V] rate of field_34
};

// Owner lookup with the access hooks but without the +0x46 marker (as inlined here).
static inline Process* Unk_OwnerOf(Unk_ProcessHandleRec* const& pRec, const U32& id)
{
    if (pRec == NULL || id == 0)
        return NULL;
    Process* p = pRec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return NULL;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    return p;
}

// Z axis of a rotation quaternion (x, y, z, w), as nd-interactable.cpp computes it.
static inline __m128 Unk_QuatLocalZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 qq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// ===========================================================================

// @func 0x001d1b30
// Constructor (inlined body, no vtable).  Caller sub_00969d0 (npc.cpp).
Unk_NpcAccuracy::Unk_NpcAccuracy()
{
    m_ownerId = 0;
    m_pOwnerRec = NULL;
    _mm_storeu_ps((float*)&m_dirRate, _mm_setzero_ps());
    field_50 = 0.0f;
    _mm_storeu_ps((float*)&m_dir, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    field_30 = 0.0f;
    field_34 = 0.0f;
    m_curveId = 0x7713eab6;
}

// @func 0x001d1b80
// Binds the owner and starts the aim direction at its z axis (owner rotation +0x120).
// Nothing for NULL.  Caller sub_00969d0.
void Unk_NpcAccuracy::sub_01d1b80(Process* pOwner)
{
    if (pOwner == NULL)
        return;
    Unk_ProcessHandleRec* const pRec = pOwner->m_pHandle;
    const U32 id = pOwner->field_8c;
    m_pOwnerRec = pRec;
    m_ownerId = id;
    __m128 q = _mm_loadu_ps((const float*)((const U8*)pOwner + 0x120));
    _mm_storeu_ps((float*)&m_dir, Unk_QuatLocalZ(q));
}

// @func 0x001d21d0
// The curve evaluated at the distance from the owner's position (slot 0x9a8) to
// *pTargetPos; 0 without a curve or points.  The owner is not checked for NULL.
// Caller sub_00b9cc0.
float Unk_NpcAccuracy::sub_01d21d0(const Unk_Vec4* pTargetPos)
{
    Process* pOwner = Unk_OwnerOf(m_pOwnerRec, m_ownerId);
    Unk_Vec4 pos;
    typedef void (*GetPosFn)(Unk_Vec4*, Process*);
    ((GetPosFn)(*(void***)pOwner)[0x9a8 / 8])(&pos, pOwner);
    __m128 d = _mm_sub_ps(_mm_loadu_ps((const float*)&pos), _mm_loadu_ps((const float*)pTargetPos));
    const Unk_PointCurve* pCurve = (const Unk_PointCurve*)sub_0bc4d50(m_curveId, kPointCurveModule, NULL);
    if (pCurve == NULL || pCurve->m_count == 0)
        return 0.0f;
    // Q14: swapped-pair add order of the horizontal sum [V 0x1d22a4]
    __m128 dist = UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3P(_mm_mul_ps(d, d))));
    return sub_0866810(pCurve, _mm_cvtss_f32(dist));
}

// @func 0x001d2300
// *pOut = curve(*pIn); false without a curve or points.  No direct callers.
bool Unk_NpcAccuracy::sub_01d2300(const float* pIn, float* pOut)
{
    const Unk_PointCurve* pCurve = sub_01d2400();
    if (pCurve == NULL || pCurve->m_count == 0)
        return false;
    *pOut = sub_0866810(pCurve, *pIn);
    return true;
}

// @func 0x001d23f0
// Empty function (a lone `ret`); no callers found.  UNRESOLVED role.
void sub_01d23f0()
{
}

// @func 0x001d2400
// The accuracy curve (DC lookup of m_curveId).  No direct callers.
const Unk_PointCurve* Unk_NpcAccuracy::sub_01d2400() const
{
    return (const Unk_PointCurve*)sub_0bc4d50(m_curveId, kPointCurveModule, NULL);
}

// npc.cpp (TU 105): the NPC's combat parameters (name: string-evidence).
struct Unk_CombatParams
{
    float field_00;
    float field_04;   // +0x04 [V] read by sub_01d2350
};
const Unk_CombatParams* GetCombatParams(Process* pNpc);

// @func 0x001d2350
// The owner's combat parameter +4 when its slot-0xd30 object exists, else FLT_MAX.
// No direct callers (reached through a table [I]).
float Unk_NpcAccuracy::sub_01d2350() const
{
    Process* pOwner = Unk_OwnerOf(m_pOwnerRec, m_ownerId);
    if (pOwner == NULL)
        return 3.402823466e+38f;
    // INFERRED: an NPC virtual at vtable +0xd30 (beyond the Process slots declared here).
    typedef void* (*Unk_SlotD30Fn)(Process*);
    Unk_SlotD30Fn pfn = (*(Unk_SlotD30Fn**)pOwner)[0xd30 / 8];
    if (pfn(pOwner) == NULL)
        return 3.402823466e+38f;
    return GetCombatParams(pOwner)->field_04;
}


#include "unk/bound-frame.h"
#include "unk/assert.h"

static float accuracyDecay(float x)
{
    return 1/(1+x+x*(x*.48f)+x*(x*(x*.235f)));
}

// @func 0x001d1c10
void Unk_NpcAccuracy::Update()
{
    auto owner=Unk_OwnerOf(m_pOwnerRec,m_ownerId);
    if (!owner) return;
    auto frame=(BoundFrame*)((U8*)owner+0xd0);
    auto parent=frame->GetParentSpace();
    auto rotation=*(Unk_Vec4*)((U8*)owner+0x120);
    float dt=*(float*)(*(U8**)((U8*)owner+0xb0)+0x18);
    auto vt=*(void***)owner;
    auto item=((void*(*)(Process*))vt[0x718/8])(owner);
    auto skill=[&] { return ((U8*(*)(Process*))(*(void***)owner)[0xd30/8])(owner); };
    auto refresh=[&] { if (skill()) m_curveId=*(U32*)(skill()+0x40); };
    auto smooth=[&](__m128 target) {
        auto error=m_dir.m-target;
        auto delta=_mm_set1_ps(dt)*(m_dirRate.m+error*_mm_set1_ps(10.f));
        auto decay=_mm_set1_ps(accuracyDecay(dt*10));
        m_dirRate.m=decay*(m_dirRate.m-delta*_mm_set1_ps(10.f));
        m_dir.m=target+decay*(error+delta);
    };
    if (item && ((bool(*)(Process*))(*(void***)owner)[0x748/8])(owner)) {
        auto loc=((Locator(*)(void*))(*(void***)item)[0x728/8])(item);
        auto dir=UnkQ_InvRotate(parent->m_rot.m,Unk_QuatLocalZ(loc.m_rot.m));
        float alignment=_mm_cvtss_f32(UnkV_Dot3(dir,m_dir.m));
        RECON_ASSERTF(skill(),"pOwner->GetWeaponSkill()",
                     "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/npc-accuracy.cpp",
                     "Update",0x3c,"NPC %s has a weapon but no weapon skill",owner->vf_30());
        refresh();
        float speed=alignment<.95f?5:4;
        float offset=alignment<.95f?field_34:field_34-1;
        float step=dt*(field_50+speed*offset);
        field_50=accuracyDecay(dt*speed)*(field_50-speed*step);
        field_34=1;
        smooth(dir);
    } else {
        smooth(Unk_QuatLocalZ(rotation.m));
        float step=dt*(field_50+5*field_34);
        auto decay=accuracyDecay(dt*5);
        field_50=decay*(field_50-5*step);
        field_34=decay*(field_34+step);
    }
    refresh();
}
