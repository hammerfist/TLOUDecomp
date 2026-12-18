// t1ps4/src/game/character-wall-touch-hand-ik.cpp (TU 65, 0x5e810..0x61c44, 17 functions; 17
// reconstructed).  Reconstruction by o55-gply-5.  Path from the TU's path string in the image
// (unique-cpp-path-string in the database; the string sits next to the empty string passed to
// ScopedTempAllocator and to the 'Couldn't find wall anim %s' message).
//
// Unk_147b138 (named after its vtable; class name UNRESOLVED): a character's wall-touch hand IK,
// 0x390 bytes, allocated by the factory 0x5e810 (caller 0x49d6b0 in player.cpp).  The same
// leading layout as the hand IK of character-hand-ik.cpp (owner +0x08, two arm IK chains
// +0x10 / +0x60, ray-cast job +0xb0; blend moving towards a target at a rate per second), plus
// four bound frames, per-hand weights and two anim tracks (+0x350 / +0x370) that play the wall
// anims on four simple layers.  Layout file-local (no other TU touches its members).
//
// Vtable 0x147b138 (11 slots): D1 0x5e8d0, D0 0x5e910, Init 0x5e960, Update 0x5ea40, 0x5ebf0,
// IsActive 0x5ec00, FadeIn 0x5ec20, FadeOut 0x5eca0, Relocate 0x5ece0, PlayWallAnims 0x5ed50,
// StopWallAnims 0x5f0f0 (slot names [I]).
//
// Update reads the previous probes, kicks the next batch and blends both hand targets.
//
// Names with evidence: none.
#include <stddef.h>
#include <stdint.h>
#include <xmmintrin.h>

#include "unk/simd-vec.h"
#include "unk/process.h"         // Process, GetProcessDeltaTime
#include "unk/bound-frame.h"     // BoundFrame
#include "unk/game-object.h"     // Unk_CastJob, sub_0935bc0, sub_0927c10
#include "unk/gamelib-script.h"  // sub_07dcc00
#include "unk/anim-layer.h"      // Unk_ArmIkChain, Unk_AnimTrack, simple layers, sub_0a17d80, sub_0a180d0
#include "unk/state-script.h"    // g_1642b90, sub_0776d40
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/game-player.h"     // g_15f5110

void* operator new(size_t size);

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

class Unk_147b138
{
public:
    Unk_147b138()
        : m_264(0.0f), m_268(0.0f), m_33c(0), m_340(0), m_344(0), m_348(0), m_34c(0)
    {
        sub_0935bc0((Unk_CastJob*)m_job);
    }
    virtual ~Unk_147b138();                                         // +0x00 / +0x08
    virtual bool Init(Process* pOwner);                             // +0x10
    virtual void Update(float f, bool b);                           // +0x18
    virtual void vf_20(float f);                                    // +0x20 sets +0x260
    virtual bool IsActive();                                        // +0x28 target > 0
    virtual void FadeIn(float a, float time);                       // +0x30
    virtual void FadeOut(float time);                               // +0x38
    virtual void Relocate(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x40
    virtual void PlayWallAnims(StringId32 animA, StringId32 animB); // +0x48
    virtual void StopWallAnims();                                   // +0x50

    Process*       m_pOwner;       // +0x08 [V]
    Unk_ArmIkChain m_chain[2];     // +0x10, +0x60 [V] left, right (arm index 0 / 1)
    U8             m_job[0xd0];    // +0xb0 [V] ray-cast job (ctor sub_0935bc0, dtor sub_0927c10)
    BoundFrame     m_180;          // +0x180 [V] default-constructed
    BoundFrame     m_1e0;          // +0x1e0 [V]
    float          m_240;          // +0x240 [V] 1.0 (Init)
    float          m_244;          // +0x244 [V] 1.0 (Init)
    float          m_blend;        // +0x248 [V]
    float          m_24c;          // +0x24c [V] FadeIn argument
    float          m_target;       // +0x250 [V] blend target
    float          m_rate;         // +0x254 [V] blend rate (1 / time)
    float          m_258;          // +0x258 [V] per-hand weight [I] (left)
    float          m_25c;          // +0x25c [V] per-hand weight [I] (right)
    float          m_260;          // +0x260 [V] 1.4 (Init), set by slot 0x20
    float          m_264;          // +0x264 [V]
    float          m_268;          // +0x268 [V]
    U32            pad_26c;
    BoundFrame     m_270;          // +0x270 [V]
    BoundFrame     m_2d0;          // +0x2d0 [V]
    U8             m_330;          // +0x330 [V]
    U8             m_331;          // +0x331 [V]
    U16            pad_332;
    float          m_334;          // +0x334 [V] -1.0 (Init)
    float          m_338;          // +0x338 [V] -1.0 (Init)
    U32            m_33c;          // +0x33c [V] 0 (16-byte clear with +0x340..+0x348)
    U32            m_340;
    U32            m_344;
    U32            m_348;
    U32            m_34c;          // +0x34c [V] 0
    Unk_AnimTrack  m_trackB;       // +0x350 [V] anim of the second argument of PlayWallAnims
    Unk_AnimTrack  m_trackA;       // +0x370 [V] anim of the first argument
};

// The four update steps.
void sub_005f1c0(Unk_147b138* pIk, bool b, float f);   // 0x5f1c0 (esi, xmm0 [V 0x5eb50])
void sub_005fdd0(Unk_147b138* pIk);                     // 0x5fdd0
void sub_00602b0(Unk_147b138* pIk);                     // 0x602b0
void sub_0060860(Unk_147b138* pIk);                     // 0x60860

// @func 0x0005e810
Unk_147b138* sub_005e810()
{
    return new Unk_147b138;
}

// @func 0x0005e8d0 sym=_ZN11Unk_147b138D2Ev
// @func 0x0005e910 sym=_ZN11Unk_147b138D0Ev
Unk_147b138::~Unk_147b138()
{
    sub_0927c10((Unk_CastJob*)m_job);
}

// @func 0x0005e960
bool Unk_147b138::Init(Process* pOwner)
{
    m_pOwner = pOwner;
    m_blend = 0.0f;
    m_target = 0.0f;
    m_rate = 1.0f;
    m_330 = 0;
    m_331 = 0;
    m_268 = 0.0f;
    m_264 = 0.0f;
    m_258 = 0.0f;
    m_25c = 0.0f;
    m_33c = 0;
    m_340 = 0;
    m_344 = 0;
    m_348 = 0;
    m_34c = 0;
    m_334 = -1.0f;
    m_338 = -1.0f;
    m_240 = 1.0f;
    m_244 = 1.0f;
    m_260 = 1.4f;
    m_chain[0].Init(pOwner, 0, false, false);
    return m_chain[1].Init(pOwner, 1, false, false);
}

// @func 0x0005ea40
// Moves the blend towards its target and fades out when the owner's flag +0x578 bit 0 is set;
// with f >= 0, the global switch g_15f5110 +0x52 and an active blend, plays the wall anims and
// runs the four steps, then finishes the chains (reset both when both hand weights are below
// 0.01); otherwise stops the anims.
void Unk_147b138::Update(float f, bool b)
{
    const float target = m_target;
    const float rate = m_rate;
    float step = GetProcessDeltaTime() * rate;
    step = step > 0.0f ? step : 0.0f;
    const float diff = target - m_blend;
    float d;
    if (0.0f > diff) {
        const float lo = -step;
        d = diff > lo ? diff : lo;
    } else {
        d = diff < step ? diff : step;
    }
    m_blend = m_blend + d;
    if (UNK_AT(U8, m_pOwner, 0x578) & 1)
        FadeOut(0.0f);
    if (f >= 0.0f && g_15f5110[0x52] && IsActive()) {
        ScopedTempAllocator alloc("", 0, "");
        sub_0a17d80(&m_chain[0]);
        sub_0a17d80(&m_chain[1]);
        PlayWallAnims(0x381e5567, 0x9d1e1fa1);
        sub_005f1c0(this, b, f);
        sub_005fdd0(this);
        sub_00602b0(this);
        sub_0060860(this);
        if (0.01f > m_258 && 0.01f > m_25c) {
            Unk_JointChainBase* pChain0 = &m_chain[0];
            pChain0->vf_28();
            Unk_JointChainBase* pChain1 = &m_chain[1];
            pChain1->vf_28();
        } else {
            sub_0a180d0(&m_chain[0], true);
            sub_0a180d0(&m_chain[1], true);
        }
    } else {
        StopWallAnims();
        m_330 = 0;
        m_331 = 0;
    }
}

// @func 0x0005ebf0
void Unk_147b138::vf_20(float f)
{
    m_260 = f;
}

// @func 0x0005ec00
// Tests the target, not the current blend [V 0x5ec00].
bool Unk_147b138::IsActive()
{
    return m_target > 0.0f;
}

// @func 0x0005ec20
// While the process of the handle at g_15f5110 +0x18 exists, fades out over 0.2 s instead.
void Unk_147b138::FadeIn(float a, float time)
{
    // Handle check without the process access hooks (as compiled [V 0x5ec20..0x5ec46]).
    Unk_ProcessHandleRec* pRec = UNK_AT(Unk_ProcessHandleRec*, g_15f5110, 0x18);
    U32 id = UNK_AT(U32, g_15f5110, 0x20);
    if (pRec && id && pRec->m_pProcess && pRec->m_pProcess->field_8c == id) {
        FadeOut(0.2f);
        return;
    }
    m_target = 1.0f;
    m_24c = a;
    if (time == 0.0f)
        m_blend = 1.0f;
    else
        m_rate = 1.0f / time;
}

// @func 0x0005eca0
void Unk_147b138::FadeOut(float time)
{
    m_target = 0.0f;
    if (time == 0.0f)
        m_blend = 0.0f;
    else
        m_rate = 1.0f / time;
}

// @func 0x0005ece0
void Unk_147b138::Relocate(I64 delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pOwner;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pOwner = (Process*)(q + delta);
    Unk_JointChainBase* pChain0 = &m_chain[0];
    pChain0->vf_18(delta, lo, hi);
    Unk_JointChainBase* pChain1 = &m_chain[1];
    pChain1->vf_18(delta, lo, hi);
}

// Plays the track's anim on a simple layer (created with the given kind and priority 0xf when
// missing) and fades the layer in fully at once.
static inline void PlayWallAnim(void* pAc, Unk_AnimSimpleLayer* pLayer, StringId32 layerId, uint32_t kind,
                                const Unk_AnimTrack& track, const Unk_AnimSimplePlayParams& params)
{
    if (!pLayer)
        pLayer = (Unk_AnimSimpleLayer*)sub_09f9460(pAc, layerId, kind, 0xf);
    if (!sub_09e10a0(pLayer, (Unk_9f99e0_Entry*)track.m_10, &params))
        sub_0776d40(&g_1642b90, "Couldn't find wall anim %s\n", "");
    sub_09f5120(pLayer, 0.01f, 0.0f, 1);
}

// @func 0x0005ed50
// Refreshes both anim tracks, then plays anim A on layers 0xd8376565 / 0xf4a46d3 and anim B
// on layers 0xcc6cf18 / 0xa4c69580 (the second pair with params m_17 cleared).
void Unk_147b138::PlayWallAnims(StringId32 animA, StringId32 animB)
{
    void* pAc = sub_07dcc00(m_pOwner);
    m_trackB.Set(animB);
    m_trackA.Set(animA);
    m_trackA = sub_09f9790(pAc, m_trackA);
    m_trackB = sub_09f9790(pAc, m_trackB);

    Unk_AnimSimpleLayer* pLayer0 = sub_09f9d20(pAc, 0xd8376565);
    Unk_AnimSimpleLayer* pLayer1 = sub_09f9d20(pAc, 0xcc6cf18);
    Unk_AnimSimplePlayParams params;
    params.m_17 = 1;
    PlayWallAnim(pAc, pLayer0, 0xd8376565, 1, m_trackA, params);
    PlayWallAnim(pAc, pLayer1, 0xcc6cf18, 2, m_trackB, params);

    Unk_AnimSimpleLayer* pLayer2 = sub_09f9d20(pAc, 0xf4a46d3);
    Unk_AnimSimpleLayer* pLayer3 = sub_09f9d20(pAc, 0xa4c69580);
    params.m_17 = 0;
    PlayWallAnim(pAc, pLayer2, 0xf4a46d3, 1, m_trackA, params);
    PlayWallAnim(pAc, pLayer3, 0xa4c69580, 2, m_trackB, params);
}

// @func 0x0005f0f0
// Fades the four wall-anim layers out over 0.2 s and clears the hand weights.
void Unk_147b138::StopWallAnims()
{
    sub_09fb640(sub_07dcc00(m_pOwner), 0xd8376565, 1, 0.2f);
    sub_09fb640(sub_07dcc00(m_pOwner), 0xcc6cf18, 1, 0.2f);
    sub_09fb640(sub_07dcc00(m_pOwner), 0xf4a46d3, 1, 0.2f);
    sub_09fb640(sub_07dcc00(m_pOwner), 0xa4c69580, 1, 0.2f);
    // Q14: Clear the first hand weight independently before the other three stores.
    memset(&m_25c, 0, sizeof(m_25c));
    m_268 = 0.0f;
    m_258 = 0.0f;
    m_264 = 0.0f;
}

#include "unk/ndphys.h"
bool sub_09df520(Unk_AnimStateLayer*,U32,void*,void*,void*,U32,bool);
float sub_1085fb0(float,I32,I32);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);

namespace wall65 {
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

inline __m128 right(__m128 q)
{
    float x=q[0],y=q[1],z=q[2],w=q[3];
    return _mm_setr_ps(1-2*(y*y+z*z),2*(x*y+w*z),2*(x*z-w*y),2*(x*y+w*z));
}
inline __m128 up(__m128 q)
{
    float x=q[0],y=q[1],z=q[2],w=q[3];
    return _mm_setr_ps(2*(x*y-w*z),1-2*(x*x+z*z),2*(y*z+w*x),-2*(x*x+z*z));
}
inline float dot(__m128 a,__m128 b) { return _mm_dp_ps(a,b,0x71)[0]; }
inline float length(__m128 v)
{
    auto n=length2(v);
    return n[0]>=1.17549435e-38f?(n*reciprocalRoot(n))[0]:0.f;
}
inline float clamp(float x) { return !(x>0)?0:x<1?x:1; }
inline float approach(float x,float goal,float step)
{
    float d=goal-x;
    if (!(step>0)) step=0;
    return x+(d<0?(d>-step?d:-step):(d<step?d:step));
}
inline BoundFrame& root(Unk_147b138* ik) { return *(BoundFrame*)((U8*)ik->m_pOwner+0xd0); }
inline float scale(Unk_147b138* ik)
{
    using F=float(*)(Process*);
    return ((F**)ik->m_pOwner)[0][0x1a0/8](ik->m_pOwner);
}
inline float speed(Unk_147b138* ik)
{
    using F=Unk_Vec4(*)(Process*);
    return length(((F**)ik->m_pOwner)[0][0x660/8](ik->m_pOwner).m);
}
inline const Unk_Vec4* joint(Unk_147b138* ik,int i,int j=3)
{
    auto& arm=ik->m_chain[i];
    return sub_0a17480(&arm,arm.m_joints[j]);
}
}
using namespace wall65;

// Two casts from the body and one shorter cast per wrist.

// @func 0x0005fdd0
void sub_005fdd0(Unk_147b138* ik)
{
    auto* job=(Unk_CastJob*)ik->m_job;
    sub_0935c70(job,4,1,32,7,nullptr,0);
    for (int i=0;i<2;++i) {
        float s=scale(ik);
        auto p=root(ik).GetLocatorWs().m_pos.m;
        auto side=right(root(ik).GetLocatorWs().m_rot.m);
        auto dir=forward(root(ik).GetLocatorWs().m_rot.m);
        float h=s*ik->m_260;
        Unk_Vec4 start(p+_mm_setr_ps(0,h,0,h)*_mm_set1_ps(s)+dir*_mm_set1_ps(1.3f*s));
        Unk_Vec4 end(start.m+side*_mm_set1_ps((i?-.6f:.6f)*s));
        sub_0935fd0(job,i,&start,&end);
    }
    auto shift=right(root(ik).GetLocatorWs().m_rot.m)*_mm_set1_ps(.4f);
    for (int i=0;i<2;++i) {
        auto start=*joint(ik,i);
        Unk_Vec4 end(i?start.m-shift:start.m+shift);
        sub_0935fd0(job,i+2,&start,&end);
    }
    U64 ignore[2]={};
    sub_0936160(job,0x10001f,0x1000000,ignore);
    sub_0935e50(job,"c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/character-wall-touch-hand-ik.cpp",
                771,"KickRaycasts",4);
}


// @func 0x00061550
bool sub_0061550(Unk_147b138* ik,BoundFrame* surface,const Unk_Vec4& shoulder,
                 const Unk_Vec4& elbow,const Unk_Vec4& wrist,bool second,float* weight,float* phase)
{
    float reach=length(shoulder.m-elbow.m)+length(elbow.m-wrist.m);
    auto normal=up(surface->GetLocatorWs().m_rot.m);
    auto contact=project(surface->GetLocatorWs().m_pos.m,wrist.m,normal);
    float distance=length(contact-shoulder.m);
    auto origin=root(ik).GetLocatorWs().m_pos.m+_mm_setr_ps(0,1.4f,0,1.4f);
    auto dir=forward(root(ik).GetLocatorWs().m_rot.m);
    auto side=right(root(ik).GetLocatorWs().m_rot.m);
    scale(ik);
    for (int i=0;i<3;i++) root(ik).GetLocatorWs();
    auto delta=_mm_blend_ps(surface->GetLocatorWs().m_pos.m-origin,_mm_setzero_ps(),2);
    float depth=dot(delta,dir);
    auto n=length2(delta);
    float lateral=n[0]>1.e-30f?dot(side,delta*reciprocalRoot(n)):0;
    float facing=dot(side,normal);
    *phase=clamp((depth-1.f)/-2.5f);
    float t=clamp((speed(ik)-1.5f)/1.5f);
    float farLimit=(1-t)*1.5f+2*t;
    float fade=clamp((depth-farLimit)/(.5f-farLimit));
    fade*=1-clamp((depth+.75f)*-4);
    float stretch=clamp((distance/reach-.95f)/.25000006f);
    fade*=1-stretch+.8f*stretch;
    *weight=fade*clamp((__builtin_fabsf(facing)-.5f)/.3f);
    if ((second?lateral>-.2f:lateral<.2f)||depth< -1.5f||__builtin_fabsf(dot(side,delta))>1.5f) {
        *weight=0;
        return false;
    }
    return second?ik->m_331:ik->m_330;
}

// @func 0x000602b0
void sub_00602b0(Unk_147b138* ik)
{
    for (int i=1;i>=0;--i) {
        auto a=*joint(ik,i,1),b=*joint(ik,i,2),c=*joint(ik,i);
        float amount,goal;
        (i?ik->m_331:ik->m_330)=sub_0061550(ik,i?&ik->m_2d0:&ik->m_270,a,b,c,i,&amount,&goal);
        float& phase=i?ik->m_338:ik->m_334;
        phase=approach(phase,goal,2*GetProcessDeltaTime());
        if (phase<0) phase=i?0:goal;
        float& weight=i?ik->m_25c:ik->m_258;
        float& velocity=i?ik->m_268:ik->m_264;
        float target=amount*(i?ik->m_244:ik->m_240);
        float dt=*(float*)((U8*)ik->m_pOwner->field_b0+0x18);
        float x=20*dt,decay=1/(1+x+x*(x*.48f)+x*(x*(x*.235f)));
        float delta=weight-target;
        float step=dt*(velocity+20*delta);
        velocity=decay*(velocity-20*step);
        weight=target+decay*(delta+step);
        auto layer=[&](U32 id){ return sub_09f9d20(sub_07dcc00((NdGameObject*)ik->m_pOwner),id); };
        Unk_AnimSimpleLayer* layers[]={layer(i?0xd8376565:0xf4a46d3),layer(i?0xcc6cf18:0xa4c69580)};
        float blend=weight<.01f?.01f:weight;
        for (int j=0;j<2;++j) {
            if (!layers[j]) continue;
            if (!j&&g_15f5110[0x51]) {
                sub_0c84610(2);
                sub_0c84640("layer fade = %f\n",blend);
            }
            sub_09f5120((AnimLayer*)layers[j], blend, 0, 1);
            if (auto* instance=sub_09b5ef0(layers[j])) sub_09e01f0(instance,phase,false);
        }
    }
}


// @func 0x0005f1c0
void sub_005f1c0(Unk_147b138* ik,bool skipSecond,float delay)
{
    auto* job=(Unk_CastJob*)ik->m_job;
    sub_0927f80(job);
    if (sub_0935fa0(job)) {
        auto facing=forward(root(ik).GetLocatorWs().m_rot.m);
        U32 frame=ik->m_pOwner->field_b0->m_frame;
        float age=__builtin_fminf(I32(frame-ik->m_340)/300.f,I32(frame-ik->m_348)/300.f);
        for (int i=0;i<2;i++) {
            U8& active=i?ik->m_331:ik->m_330;
            if (!sub_0936800(job,i,0)||(sub_0936970(job,i,0)&0x1000000))
                (i?ik->m_34c:ik->m_344)=frame;
            if (!sub_0936800(job,i,0)||(!(speed(ik)>.1f)&&!active)) continue;
            U64 flags=sub_0936970(job,i,0);
            auto hit=sub_0936bc0(job,i,0);
            auto* p=Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_rec,hit.m_pid);
            if ((flags&0x1000000)||active||
                (p&&Unk_TypeRecordIsA(*(void**)((U8*)p+0x38),&g_1645530))) continue;
            auto dir=forward(root(ik).GetLocatorWs().m_rot.m);
            root(ik).GetLocatorWs();
            auto normal=sub_0936ab0(job,i,0);
            auto point=sub_0936a50(job,i,0);
            auto tangent=_mm_setr_ps(-normal.m[2],0,normal.m[0],0);
            if (dot(tangent,dir)<0) tangent=_mm_setzero_ps()-tangent;
            if (i&&(!(age>delay)||skipSecond)) continue;
            if (!(__builtin_fabsf(dot(normal.m,facing))<.7f)) continue;
            active=1;
            if (!(age>delay)) continue;
            (i?ik->m_348:ik->m_340)=frame;
            auto& target=i?ik->m_2d0:ik->m_270;
            target.sub_0a7c000(point.m+normal.m*_mm_set1_ps(.01f));
            target.sub_0a7c0a0(sub_0c6e230(tangent,normal,true));
            target.sub_0a7c150(root(ik));
            (i?ik->m_244:ik->m_240)=1;
            (i?ik->m_338:ik->m_334)=0;
            if (!i) age=0;
        }
        bool moving=speed(ik)>.1f;
        for (int i=0;i<2;++i) {
            float& weight=i?ik->m_244:ik->m_240;
            if (moving) {
                bool lose=!sub_0936800(job,i+2,0)&&(i?ik->m_338:ik->m_334)>0;
                weight=approach(weight,lose?0:1,GetProcessDeltaTime());
            } else if (weight<1) weight=approach(weight,0,GetProcessDeltaTime());
        }
        if (delay>age) {
            if (!ik->m_330) ik->m_240=0;
            if (!ik->m_331) ik->m_244=0;
        }
        sub_0935fc0(job);
    }
    if (ik->m_330&&g_15f5110[0x51]) ik->m_270.GetLocatorWs();
    if (ik->m_331&&g_15f5110[0x51]) ik->m_2d0.GetLocatorWs();
}


// @func 0x00060860
void sub_0060860(Unk_147b138* ik)
{
    if (ik->m_258<.01f&&ik->m_25c<.01f) return;
    if (g_15f5110[0x51]) {
        ik->m_270.GetLocatorWs();
        ik->m_2d0.GetLocatorWs();
    }
    Unk_ArmIkRequest requests[2];
    bool held=false;
    for (int i=0;i<2;i++) {
        if (!g_15f5110[0x50]) continue;
        BoundFrame& wall=i?ik->m_2d0:ik->m_270;
        BoundFrame& base=i?ik->m_1e0:ik->m_180;
        auto point=wall.GetLocatorWs().m_pos.m;
        auto normal=up(wall.GetLocatorWs().m_rot.m);
        float weight=i?ik->m_25c:ik->m_258;
        float phase=i?ik->m_338:ik->m_334;
        U32 frame=ik->m_pOwner->field_b0->m_frame;
        if (speed(ik)>.1f) ik->m_33c=frame;
        if (I32(frame-ik->m_33c)<150) {
            auto a=joint(ik,0)->m;
            auto b=joint(ik,1)->m;
            base.sub_0a7c000(project(point,i?b:a,normal));
            base.sub_0a7c0a0(sub_0c6e230(i?normal:_mm_setzero_ps()-normal,_mm_setr_ps(0,1,0,0),true));
            base.sub_0a7c150(root(ik));
        } else if (!held&&weight>=.99f) held=true;
        else if (weight<.99f||phase<.4f||phase>.8f) {
            float& fade=i?ik->m_244:ik->m_240;
            fade=approach(fade,0,GetProcessDeltaTime()*2);
        }
        struct Sample { Unk_Vec4 unused,rot,pos; } ref,hand;
        auto sample=[&](U32 key,Sample& out) {
            auto* ctrl=sub_07dcc00((NdGameObject*)ik->m_pOwner);
            auto* layer=sub_09fa9e0(ctrl,i?0xd8376565:0xf4a46d3);
            return sub_09df520((Unk_AnimStateLayer*)layer,key,&out,(void*)1,nullptr,0,true);
        };
        if (!sample(0xeb87513f,ref)||!sample(0xf007061,hand)) continue;
        auto offset=hand.pos.m-project(ref.pos.m,hand.pos.m,forward(ref.rot.m));
        auto local=rotate(inverse(ref.rot.m),offset);
        auto rotation=compose(inverse(ref.rot.m),hand.rot.m);
        BoundFrame goal(base);
        auto world=base.GetLocatorWs();
        goal.SetLocatorWs(Locator(world.m_pos.m+rotate(world.m_rot.m,local),compose(world.m_rot.m,rotation)));
        if (i) goal.sub_0a7c0a0(compose(goal.GetLocatorWs().m_rot.m,turn(true)));
        auto& req=requests[i];
        req.m_pChain=&ik->m_chain[i];
        req.m_target=goal.GetLocatorWs().m_pos;
        req.m_blend=weight;
        if (g_15f5110[0x51]) {
            sub_0c84610(2);
            sub_0c84640("ik fade = %f\n",weight);
        }
        SolveArmIk(&req);
        auto target=goal.GetLocatorWs().m_rot.m;
        auto delta=compose(target,inverse(joint(ik,i)[1].m));
        auto rot=sub_0cd19b0(_mm_setr_ps(0,0,0,1),delta,_mm_set1_ps(req.m_blend));
        sub_0a186c0(req.m_pChain,ik->m_chain[i].m_joints[3],unit(rot.m),true);
    }
}
