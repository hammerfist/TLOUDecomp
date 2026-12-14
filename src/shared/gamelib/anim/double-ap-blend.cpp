// shared/src/gamelib/anim/double-ap-blend.cpp (TU 719, 0x6fa590..0x6fb799, 8 functions).
// Reconstruction by o55-gik-1.  Path: the TU's unique .cpp path string (database `tus`).
//
// Parameters of a blend between two action-pack reference frames.  The three constructors write
// the whole record (unk/gamelib-anim.h); the `this` stores before the first BoundFrame call show
// +0x18 is initialised ahead of the two BoundFrame members, the rest in the body.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/anim-layer.h"     // sub_09b4c20, Unk_AnimTreeKeySource / Record
#include "unk/bound-frame.h"
#include "unk/game-object.h"    // sub_07dcc00
#include "unk/gamelib-anim.h"

// @func 0x006fa590 sym=_ZN17Unk_DoubleApBlendC2EjRK10BoundFrameS2_ffffbb
Unk_DoubleApBlend::Unk_DoubleApBlend(U32 animId, const BoundFrame& apRef0, const BoundFrame& apRef1, float f0,
                                     float f1, float f2, float f3, bool b4, bool b5)
    : m_18(g_1156a40)
{
    m_00 = animId;
    m_apRef0 = apRef0;
    m_apRef1 = apRef1;
    m_e8 = true;
    m_08 = f0;
    m_0c = f1;
    m_10 = f2;
    m_14 = f3;
    m_ec = 0;
    m_04 = 0;
    m_f0 = false;
    m_f1 = false;
    m_f3 = false;
    m_f4 = b4;
    m_f5 = b5;
    m_f8 = 0;
    m_120 = 0.0f;
    m_124 = false;
    m_f2 = false;
    m_125 = false;
    m_e0 = 0;
}

// @func 0x006fa6c0 sym=_ZN17Unk_DoubleApBlendC2EjjRK10BoundFrameffffbb
// Only the second frame is given; +0x20 stays default-constructed.
Unk_DoubleApBlend::Unk_DoubleApBlend(U32 animId, U32 ec, const BoundFrame& apRef1, float f0, float f1, float f2,
                                     float f3, bool b4, bool b5)
    : m_18(g_1156a40)
{
    m_00 = animId;
    m_apRef1 = apRef1;
    m_e8 = false;
    m_08 = f0;
    m_0c = f1;
    m_10 = f2;
    m_14 = f3;
    m_ec = ec;
    m_04 = 0;
    m_f0 = false;
    m_f1 = false;
    m_f3 = false;
    m_f4 = b4;
    m_f5 = b5;
    m_f8 = 0;
    m_120 = 0.0f;
    m_124 = false;
    m_f2 = false;
    m_125 = false;
    m_e0 = 0;
}

// @func 0x006fa7e0 sym=_ZN17Unk_DoubleApBlendC2EjjRK7LocatorRK10BoundFramefffffbb
// The second frame plus a locator (+0x100) and its float (+0x120); m_e8 is set although +0x20
// stays default-constructed (as compiled).
Unk_DoubleApBlend::Unk_DoubleApBlend(U32 animId, U32 f8, const Locator& loc, const BoundFrame& apRef1, float f0,
                                     float f1, float f2, float f3, float f120, bool b4, bool b5)
    : m_18(g_1156a40)
{
    m_00 = animId;
    m_apRef1 = apRef1;
    m_e8 = true;
    m_08 = f0;
    m_0c = f1;
    m_10 = f2;
    m_14 = f3;
    m_ec = 0;
    m_04 = 0;
    m_f0 = false;
    m_f1 = false;
    m_f3 = false;
    m_f4 = b4;
    m_f5 = b5;
    m_f8 = f8;
    m_100 = loc;
    m_120 = f120;
    m_124 = false;
    m_f2 = false;
    m_125 = false;
    m_e0 = 0;
}

// @func 0x006fb760
// Field +0x20 of the object's anim tree record for m_00, or 0 when the record's +0x60 is set.
// The record pointer is not checked for NULL.
U32 Unk_DoubleApBlend::sub_06fb760(NdGameObject* pObj) const
{
    void* pTree = sub_09fa7c0(sub_07dcc00(pObj));
    const U8* pRec = (const U8*)sub_09b4c20((const Unk_AnimTreeKeySource*)pTree, m_00);
    if (*(void* const*)(pRec + 0x60) != NULL)
        return 0;
    return *(const U32*)(pRec + 0x20);
}


// Remaining animation-control paths. Names and virtual slot prototype inferred.
class Character;
bool sub_0c6e5d0(const Unk_Vec4&);
namespace {
using Blend = Unk_DoubleApBlend;
U32 skeleton719(Character* actor)
{
    return (*reinterpret_cast<U32(***)(Character*,U32)>(actor))[0x2c0/8](actor,0);
}
BoundFrame& frame719(Character* actor)
{
    return *reinterpret_cast<BoundFrame*>((U8*)actor+0xd0);
}
Unk_Vec4 heading719(const Locator& root,const Locator& target)
{
    __m128 d = _mm_blend_ps(_mm_sub_ps(target.m_pos.m,root.m_pos.m),_mm_setzero_ps(),10);
    __m128 forward = UnkQ_Rotate(root.m_rot.m,_mm_setr_ps(0,0,1,0));
    return UnkV_NormalizeOr(d,UnkV_Dot3(d,d),forward);
}
Unk_Vec4 turn719(Unk_Vec4 from,Unk_Vec4 to)
{
    __m128 a = from.m, b = to.m;
    float d = _mm_cvtss_f32(UnkV_Dot3(a,b));
    __m128 identity = _mm_setr_ps(0,0,0,1);
    if (!(d < .999999f)) return identity;
    __m128 axis = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(a,_mm_permute_ps(b,9)),
                                            _mm_mul_ps(b,_mm_permute_ps(a,9))),9);
    float n = __builtin_sqrtf(_mm_cvtss_f32(UnkV_Dot3(axis,axis)));
    if (!(n > .00001f)) return d<0?_mm_setr_ps(0,1,0,0):identity;
    axis = _mm_mul_ps(axis,_mm_set1_ps(__builtin_sqrtf(.5f-.5f*d)/n));
    return _mm_blend_ps(axis,_mm_set1_ps(d>-1?__builtin_sqrtf(.5f+.5f*d):0),8);
}
void second719(Blend* p,Unk_AnimStateLayer* layer,float start)
{
    Unk_AnimFadeParams f;
    f.m_a0 = start;
    f.m_a4 = f.m_a8 = p->m_10;
    f.m_c8 = p->m_f5;
    f.m_mode = 2;
    f.m_c9_3 = p->m_f1;
    f.m_c9_4 = p->m_f3?4:0;
    f.m_apRef = p->m_apRef1;
    f.m_hasApRef = 1;
    f.m_c9_9 = 0;
    f.m_ac = U32(p->m_e0>>32);
    p->m_18 = sub_09cd0d0(layer,p->m_00,&f);
    p->m_124 = true;
}
}
// CalculateFirstApRef [N]. Mode 1 adjusts heading, 2 uses the sampled
// locator, 3 translates the second frame to preserve the local offset.

// @func 0x006fac90
void sub_06fac90(Blend* p,Character* actor)
{
    auto obj = (NdGameObject*)actor;
    void* control = sub_07dcc00(obj);
    auto anim = sub_09f99e0(control,p->m_04?p->m_04:p->sub_06fb760(obj));
    Locator root = frame719(actor).GetLocatorWs(), sample;
    BoundFrame& first = p->m_apRef0;
    BoundFrame& last = p->m_apRef1;
    if (!sub_09dce40(skeleton719(actor),anim,&root,&sample,p->m_f2,p->m_14)) {
        if (p->m_ec) first = last;
    } else if (p->m_ec==1) {
        Unk_Vec4 delta = turn719(heading719(root,sample),heading719(root,last.GetLocatorWs()));
        if (!sub_0c6e5d0(delta)) __asm__ volatile("int $0x41");
        __m128 rot = UnkQ_Mul(root.m_rot.m,delta.m);
        __m128 pos = UnkQ_InvRotate(root.m_rot.m,_mm_sub_ps(sample.m_pos.m,root.m_pos.m));
        __m128 local = UnkQ_Mul(UnkQ_Conj(root.m_rot.m),sample.m_rot.m);
        __m128 q = UnkQ_Mul(rot,local);
        Locator adjusted(_mm_add_ps(root.m_pos.m,UnkQ_Rotate(rot,pos)),
                         UnkV_NormalizeOr(q,UnkV_Dot4(q,q),_mm_setr_ps(0,0,0,1)));
        first.sub_0a7c150(last);
        first.SetLocatorWs(adjusted);
    } else if (p->m_ec==2) {
        first.sub_0a7c150(last);
        first.SetLocatorWs(sample);
    } else if (p->m_ec==3) {
        __m128 local = UnkQ_InvRotate(sample.m_rot.m,_mm_sub_ps(root.m_pos.m,sample.m_pos.m));
        Locator end = last.GetLocatorWs();
        __m128 shift = _mm_sub_ps(root.m_pos.m,_mm_add_ps(end.m_pos.m,UnkQ_Rotate(end.m_rot.m,local)));
        first = last;
        first.sub_0a7c000(_mm_add_ps(first.GetLocatorWs().m_pos.m,shift));
    }
    p->m_e8 = true;
}

// @func 0x006fb490
Locator sub_06fb490(Blend* p,Character* actor)
{
    auto obj = (NdGameObject*)actor;
    void* control = sub_07dcc00(obj);
    if (!p->m_04) p->m_04 = p->sub_06fb760(obj);
    auto anim = sub_09f99e0(control,p->m_04);
    Locator start,result;
    if (!sub_09dc800(skeleton719(actor),anim,&p->m_100,p->m_f8,&start,p->m_f2,0))
        start = frame719(actor).GetLocatorWs();
    if (!sub_09dce40(skeleton719(actor),anim,&start,&result,p->m_f2,0))
        result = frame719(actor).GetLocatorWs();
    return result;
}

// @func 0x006fa920
void sub_06fa920(Blend* p,Character* actor)
{
    auto layer = sub_09fad80(sub_07dcc00((NdGameObject*)actor));
    if (!p->m_e8) sub_06fac90(p,actor);
    sub_09ce110(layer,0xff);
    if (p->m_f8) {
        p->m_apRef0.SetLocatorWs(sub_06fb490(p,actor));
        p->m_apRef0.sub_0a7c150(p->m_apRef1);
    }
    Unk_AnimFadeParams f;
    f.m_a0 = p->m_14;
    f.m_a4 = p->m_08;
    f.m_a8 = p->m_0c;
    f.m_c8 = p->m_f4;
    f.m_mode = p->m_125;
    f.m_c9_2 = p->m_f0;
    f.m_c9_3 = p->m_f1;
    f.m_c9_4 = p->m_f3?4:0;
    f.m_apRef = p->m_apRef0;
    f.m_hasApRef = 1;
    f.m_c9_9 = 0;
    f.m_ac = U32(p->m_e0);
    sub_09cd0d0(layer,p->m_00,&f);
    if (p->m_120<=0) second719(p,layer,p->m_14);
}

// @func 0x006fb5c0
void sub_06fb5c0(Blend* p,Character* actor)
{
    if (!(p->m_120>0) || p->m_124) return;
    auto layer = sub_09fad80(sub_07dcc00((NdGameObject*)actor));
    if (sub_09fbd50(layer)->sub_09e2e50()>=p->m_120)
        second719(p,layer,p->m_120);
}
