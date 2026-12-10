// t1ps4/src/game/character-hand-ik.cpp (TU 71, 0x66cb0..0x67f92, 12 functions; 11 here).
// Reconstruction by o55-gply-3.  Path from the __FILE__ string KickRaycasts passes to the ray
// job's kick function (line 0x127).
//
// Unk_147b9b8 (named after its vtable; class name UNRESOLVED): a character's hand IK, 0x270
// bytes.  Two arm IK chains (left +0x10, right +0x60), a ray-cast job (+0xb0) with one probe per
// hand along the owner's forward axis, and a blend value (+0x250) moving towards +0x258 at the
// rate +0x25c per second.  Layout file-local (no other TU touches its members).
//
// Names with evidence: KickRaycasts (__FUNCTION__ string passed with this file's path).
//
// Not reconstructed: 0x67390 (3074 bytes, the IK solve called by the update).
#include <stddef.h>
#include <stdint.h>
#include <xmmintrin.h>

#include "unk/simd-vec.h"
#include "unk/process.h"         // Process, Clock, GetProcessDeltaTime
#include "unk/bound-frame.h"     // BoundFrame, Locator
#include "unk/game-object.h"     // NdLocatableObject, Unk_CastJob, sub_0935bc0, sub_0927c10, sub_0927f80, ...
#include "unk/gamelib-script.h"  // sub_07dcc00
#include "unk/anim-layer.h"      // Unk_ArmIkChain, sub_0a17480, sub_0a17d80, sub_0a180d0, sub_09f88d0
#include "unk/ndphys.h"          // sub_0935c70, sub_0935e50, sub_0936090, sub_0936310, sub_0936800, ...
#include "unk/msg.h"             // ScopedTempAllocator

void* operator new(size_t size);

#define CHARACTER_HAND_IK_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/character-hand-ik.cpp"

class Unk_147b9b8
{
public:
    Unk_147b9b8()
    {
        sub_0935bc0((Unk_CastJob*)m_job);
        field_180 = 0;
    }
    virtual ~Unk_147b9b8();                                       // +0x00 / +0x08
    virtual bool Init(Process* pOwner);                           // +0x10
    virtual void Update();                                        // +0x18
    virtual bool IsActive();                                      // +0x20 blend > 0
    virtual void FadeIn(float a, float time);                     // +0x28 [I name]
    virtual void FadeOut(float time);                             // +0x30 [I name]
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi); // +0x38

    void UpdateResults();   // 0x67070 [I name]
    void KickRaycasts();    // 0x671e0 [N]

    Process*       m_pOwner;       // +0x08 [V]
    Unk_ArmIkChain m_chain[2];     // +0x10, +0x60 [V] left, right (arm index 0 / 1)
    U8             m_job[0xd0];    // +0xb0 [V] ray-cast job (ctor sub_0935bc0, dtor sub_0927c10)
    U32            field_180;      // +0x180 [V] owner clock frame when faded in from inactive
    U8             pad_184[0x4c];
    Unk_Vec4       field_1d0;      // +0x1d0 [V] hit point of probe 0
    Unk_Vec4       field_1e0;      // +0x1e0 [V] rotation from the hit normal of probe 0
    Unk_Vec4       field_1f0;      // +0x1f0 [V] hit point of probe 1
    Unk_Vec4       field_200;      // +0x200 [V] rotation from the hit normal of probe 1
    U8             pad_210[0x40];
    float          field_250;      // +0x250 [V] blend
    float          field_254;      // +0x254 [V] FadeIn argument
    float          field_258;      // +0x258 [V] blend target
    float          field_25c;      // +0x25c [V] blend rate (1 / time)
    U8             field_260;      // +0x260 [V] probe 0 hit
    U8             field_261;      // +0x261 [V] probe 1 hit
    U8             pad_262[0xe];
};

// 0x67390 (3074 bytes): the IK solve.  UNRESOLVED: not reconstructed.
void sub_0067390(Unk_147b9b8* pIk);

// @func 0x00066cb0
Unk_147b9b8* sub_0066cb0()
{
    return new Unk_147b9b8;
}

// @func 0x00066d50 sym=_ZN11Unk_147b9b8D0Ev

// @func 0x00066d10 sym=_ZN11Unk_147b9b8D2Ev
Unk_147b9b8::~Unk_147b9b8()
{
    sub_0927c10((Unk_CastJob*)m_job);
}

// @func 0x00066da0
bool Unk_147b9b8::Init(Process* pOwner)
{
    m_pOwner = pOwner;
    field_250 = 0.0f;
    field_258 = 0.0f;
    field_25c = 1.0f;
    field_180 = 0;
    m_chain[0].Init(pOwner, 0, false, false);
    return m_chain[1].Init(pOwner, 1, false, false);
}

// @func 0x00066e10
// Moves the blend towards its target; while active, updates both chains, reads last frame's
// ray results, kicks new rays and runs the solve.
void Unk_147b9b8::Update()
{
    const float target = field_258;
    const float rate = field_25c;
    float step = GetProcessDeltaTime() * rate;
    step = step > 0.0f ? step : 0.0f;
    const float diff = target - field_250;
    float d;
    if (0.0f > diff) {
        const float lo = -step;
        d = diff > lo ? diff : lo;
    } else {
        d = diff < step ? diff : step;
    }
    field_250 = field_250 + d;
    if (IsActive()) {
        ScopedTempAllocator alloc("", 0, "");
        sub_0a17d80(&m_chain[0]);
        sub_0a17d80(&m_chain[1]);
        UpdateResults();
        KickRaycasts();
        sub_0067390(this);
        sub_0a180d0(&m_chain[0], true);
        sub_0a180d0(&m_chain[1], true);
    }
}

// @func 0x00066f10
bool Unk_147b9b8::IsActive()
{
    return field_250 > 0.0f;
}

// @func 0x00066f30
void Unk_147b9b8::FadeIn(float a, float time)
{
    if (!IsActive()) {
        field_180 = m_pOwner->field_b0->m_frame;
        field_260 = 0;
        field_261 = 0;
    }
    field_258 = 1.0f;
    field_254 = a;
    if (time == 0.0f)
        field_250 = 1.0f;
    else
        field_25c = 1.0f / time;
}

// @func 0x00066fc0
void Unk_147b9b8::FadeOut(float time)
{
    field_180 = 0;
    field_258 = 0.0f;
    if (time == 0.0f)
        field_250 = 0.0f;
    else
        field_25c = 1.0f / time;
}

// @func 0x00067000
void Unk_147b9b8::Relocate(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pOwner;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pOwner = (Process*)(q + delta);
    Unk_JointChainBase* pChain0 = &m_chain[0];
    pChain0->vf_18(delta, lo, hi);
    Unk_JointChainBase* pChain1 = &m_chain[1];
    pChain1->vf_18(delta, lo, hi);
}

// Ray results of one hand: hit point and a rotation from the reversed normal with up (0, 1, 0).
static inline void Unk_ReadHandHit(Unk_CastJob* job, int32_t i, Unk_Vec4* pPoint, Unk_Vec4* pRot, U8* pHit)
{
    if (sub_0936800(job, i, 0)) {
        const Unk_Vec4 normal = sub_0936ab0(job, i, 0);
        const Unk_Vec4 point = sub_0936a50(job, i, 0);
        *pPoint = point;
        const Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        const Unk_Vec4 dir(_mm_sub_ps(_mm_setzero_ps(), normal.m));
        *pRot = sub_0c6e230(dir, up, true);
        *pHit = 1;
    }
}

// @func 0x00067070
// Waits for the ray job and stores the hits of both probes.
void Unk_147b9b8::UpdateResults()
{
    Unk_CastJob* job = (Unk_CastJob*)m_job;
    sub_0927f80(job);
    if (!sub_0935fa0(job))
        return;
    Unk_ReadHandHit(job, 0, &field_1d0, &field_1e0, &field_260);
    Unk_ReadHandHit(job, 1, &field_1f0, &field_200, &field_261);
    sub_0935fc0(job);
}

// @func 0x000671e0
// Two probes of length 1.5 along the owner's forward (local z) axis, from the joints
// m_joints[3] of the left and right chains.
void Unk_147b9b8::KickRaycasts()
{
    Unk_CastJob* job = (Unk_CastJob*)m_job;
    sub_0935c70(job, 2, 1, 0x20, 7, 0, 0);
    sub_09f88d0(sub_07dcc00(m_pOwner));   // result unused
    const Locator loc = ((NdLocatableObject*)m_pOwner)->m_boundFrame.GetLocatorWs();
    const __m128 q = loc.m_rot.m;
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));    // xz + wy
    const __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));    // yz - wx
    const __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    const Unk_Vec4 dir(_mm_add_ps(_mm_add_ps(axis, axis), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)));
    const Unk_Vec4 start0 = *sub_0a17480(&m_chain[0], m_chain[0].m_joints[3]);
    const Unk_Vec4 start1 = *sub_0a17480(&m_chain[1], m_chain[1].m_joints[3]);
    sub_0936090(job, 0, &start0, &dir, 1.5f);
    Unk_ProcessHandle none0;
    none0.m_pRec = NULL;
    none0.m_id = 0;
    sub_0936310(job, 0, 0x10001a, 0, &none0);
    sub_0936090(job, 1, &start1, &dir, 1.5f);
    Unk_ProcessHandle none1;
    none1.m_pRec = NULL;
    none1.m_id = 0;
    sub_0936310(job, 1, 0x10001a, 0, &none1);
    sub_0935e50(job, CHARACTER_HAND_IK_FILE, 0x127, "KickRaycasts", 2);
}
