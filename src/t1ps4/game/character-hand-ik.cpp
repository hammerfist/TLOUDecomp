// t1ps4/src/game/character-hand-ik.cpp (TU 71, 0x66cb0..0x67f92, 12 functions).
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
    U8             pad_184[12];
    Locator        contacts[2];   // +0x190 cached projection and orientation
    Unk_Vec4       field_1d0;      // +0x1d0 [V] hit point of probe 0
    Unk_Vec4       field_1e0;      // +0x1e0 [V] rotation from the hit normal of probe 0
    Unk_Vec4       field_1f0;      // +0x1f0 [V] hit point of probe 1
    Unk_Vec4       field_200;      // +0x200 [V] rotation from the hit normal of probe 1
    Locator        targets[2];    // +0x210 world-space hand goals
    float          field_250;      // +0x250 [V] blend
    float          field_254;      // +0x254 [V] FadeIn argument
    float          field_258;      // +0x258 [V] blend target
    float          field_25c;      // +0x25c [V] blend rate (1 / time)
    U8             field_260;      // +0x260 [V] probe 0 hit
    U8             field_261;      // +0x261 [V] probe 1 hit
    U8             pad_262[0xe];
};

// 0x67390 (3074 bytes): the IK solve.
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
    float cur = field_250;
    if (0.0f > diff) {
        const float lo = -step;
        cur += diff > lo ? diff : lo;
    } else {
        cur += diff < step ? diff : step;
    }
    field_250 = cur;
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

extern U8 g_15f5110[];
bool sub_09df520(Unk_AnimStateLayer*,U32,void*,void*,void*,U32,bool);
float sub_1085fb0(float,I32,I32);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);

namespace hand71 {
inline __m128 length2(__m128 v)
{
    return _mm_dp_ps(v,v,0x7f);
}
inline __m128 reciprocalRoot(__m128 n)
{
    auto r=_mm_rsqrt_ps(n);
    return r+r*_mm_set1_ps(.5f)*(_mm_set1_ps(1)-(r*r)*n);
}
inline __m128 unit(__m128 v) { return v*reciprocalRoot(_mm_dp_ps(v,v,0xff)); }
inline __m128 forward(__m128 q)
{
    float x=q[0],y=q[1],z=q[2],w=q[3];
    return _mm_setr_ps(2*(x*z+w*y),2*(y*z-w*x),1-2*(x*x+y*y),2*(y*z-w*x));
}
inline __m128 project(__m128 point,__m128 base,__m128 axis)
{
    return base+axis*_mm_dp_ps(axis,point-base,0x7f);
}
inline __m128 inverse(__m128 q) { return _mm_xor_ps(q,_mm_setr_ps(-0.f,-0.f,-0.f,0)); }
inline __m128 rotate(__m128 q,__m128 v)
{
    auto p=[](__m128 a){ return _mm_permute_ps(a,9); };
    auto c=q*p(v)-p(q)*v;
    auto d=UnkV_Splat3(q)*p(c)+p(q*p(p(c))-p(q*c));
    return v+(d+d);
}
inline __m128 compose(__m128 q,__m128 r)
{
    auto n=_mm_setzero_ps()-q;
    auto x=_mm_shuffle_ps(q,n,0x1b);
    auto y=_mm_permute_ps(_mm_blend_ps(n,q,9),0x4e);
    auto z=_mm_permute_ps(_mm_blend_ps(n,q,10),0xb1);
    return ((UnkV_Splat3(r)*q+UnkV_Splat0(r)*x)+UnkV_Splat1(r)*y)+UnkV_Splat2(r)*z;
}
inline __m128 turn(bool aroundX)
{
    float s=sub_1085fb0(1.57079637f,0,0);
    float c=sub_1085fb0(1.57079637f,1,0);
    return unit(aroundX?_mm_setr_ps(s,0,0,c):_mm_setr_ps(0,0,s,c));
}
}


// @func 0x00067390
void sub_0067390(Unk_147b9b8* ik)
{
    using namespace hand71;
    if (!g_15f5110[0x50]||!ik->IsActive()) return;
    Unk_ArmIkRequest requests[2];
    auto control=[&]() { return sub_07dcc00((NdGameObject*)ik->m_pOwner); };
    auto layer=[&]() { return sub_09fad80(control()); };
    auto joint=[&](int side) {
        auto& arm=ik->m_chain[side];
        return sub_0a17480(&arm,arm.m_joints[3]);
    };
    for (int side=0;side<2;side++) {
        if (!(side?ik->field_261:ik->field_260)) continue;
        Process* owner=ik->m_pOwner;
        U32 frame=owner->field_b0->m_frame;
        using Motion=Unk_Vec4(*)(Process*);
        auto motion=((Motion**)owner)[0][0x660/8](owner);
        auto n=length2(motion.m);
        if (n[0]>=1.17549435e-38f && (n*reciprocalRoot(n))[0]>0) ik->field_180=frame;
        Locator& contact=ik->contacts[side];
        if (I32(frame-ik->field_180)<30 || sub_09cd890(layer())!=0x41c84248 || ik->field_250<1) {
            auto axis=forward(side?ik->field_200.m:ik->field_1e0.m);
            sub_09f88d0(control());
            auto left=joint(0)->m;
            auto right=joint(1)->m;
            auto hit=side?ik->field_1f0.m:ik->field_1d0.m;
            contact.m_pos=project(hit,side?right:left,_mm_setzero_ps()-axis);
            contact.m_rot=unit(sub_0c6e230(axis,_mm_setr_ps(0,1,0,0),true).m);
        }

        bool mirrored=((U8*)sub_09fbd50(layer()))[0x12c]&1;
        U32 handId=side==int(mirrored)?0x0f007061:0x7f9f0b1b;
        struct Sample { Unk_Vec4 unused,rotation,position; } ref,hand;
        if (!sub_09df520(layer(),0xeb87513f,&ref,(void*)1,nullptr,0,true) ||
            !sub_09df520(layer(),handId,&hand,(void*)1,nullptr,0,true)) continue;
        auto axis=forward(ref.rotation.m);
        auto offset=hand.position.m-project(ref.position.m,hand.position.m,axis);
        auto inv=inverse(ref.rotation.m);
        Locator& goal=ik->targets[side];
        goal.m_pos=contact.m_pos.m+rotate(contact.m_rot.m,rotate(inv,offset));
        goal.m_rot=compose(contact.m_rot.m,compose(inv,hand.rotation.m));
        if (mirrored||side) goal.m_rot=compose(goal.m_rot.m,turn(side!=0));
        if (!mirrored&&side) goal.m_rot=compose(goal.m_rot.m,turn(false));

        auto& req=requests[side];
        req.m_pChain=&ik->m_chain[side];
        req.m_target=goal.m_pos;
        req.m_blend=ik->field_250*ik->field_254;
        sub_0c84610(2);
        sub_0c84640("blend = %f\n",req.m_blend);
        SolveArmIk(&req);
        auto delta=compose(goal.m_rot.m,inverse(joint(side)[1].m));
        auto identity=_mm_setr_ps(0,0,0,1);
        Unk_Vec4 blended(identity+_mm_set1_ps(req.m_blend)*(delta-identity));
        sub_0a186c0(req.m_pChain,ik->m_chain[side].m_joints[3],blended,true);
    }
}
