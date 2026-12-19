#include "unk/cylinder.h"
#include "unk/bound-frame.h"
#include "unk/process.h"
struct Unk_ActionPack;
struct Unk_CoverActionPack;
class Character;
void sub_0898590(Unk_Vec4*,const float*,U32);
Unk_Vec4 sub_0898c70(const Unk_CoverActionPack*);
Unk_Vec4 sub_0898fe0(const Unk_CoverActionPack*);
static __m128 unit706(__m128 v) {
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());
}

// @func 0x006e0110
bool sub_06e0110(const Unk_Vec4& a,const Unk_Vec4& b,const Unk_Vec4& eps) {
    auto d=_mm_sub_ps(b.m,a.m);
    // Q14: swapped-pair dot form (vaddps operand order, 0x6e012c).
    auto mask=_mm_cmplt_ps(UnkV_Dot3P(d,d),_mm_mul_ps(eps.m,eps.m));
    return _mm_movemask_ps(mask)==15;
}

// @func 0x006e0150
bool sub_06e0150(const Unk_Vec4& a,const Unk_Vec4& b,const Unk_Vec4& threshold) {
    auto dot=UnkV_Dot3(unit706(a.m),unit706(b.m));
    return _mm_movemask_ps(_mm_cmple_ps(threshold.m,dot))==15;
}

// @func 0x006e0250
bool sub_06e0250(const Unk_Cylinder& c,const Unk_Vec4* bounds) {
    const __m128 center=c.center.m, low=bounds[0].m;
    const __m128 r=_mm_setr_ps(c.radius,c.halfHeight,c.radius,c.halfHeight);
    if ((_mm_movemask_ps(_mm_cmple_ps(low,_mm_add_ps(center,r)))&7)!=7) return false;
    return (_mm_movemask_ps(_mm_cmple_ps(_mm_sub_ps(center,r),bounds[1].m))&7)==7;
}
static bool planes706(__m128 direction,const Unk_Vec4* planes,const Unk_Vec4& limit) {
    auto distance=[&](int i) {
        return _mm_xor_ps(UnkV_Dot3(direction,planes[i].m),_mm_set1_ps(-0.f));
    };
    auto largest=distance(0);
    for(int i=1;i<4;i++) largest=_mm_max_ps(largest,distance(i));
    return _mm_movemask_ps(_mm_cmplt_ps(largest,limit.m))==15;
}
static bool cached706(const Unk_CoverActionPack* pack,const Unk_Vec4& point,const Unk_Vec4& limit) {
    auto d=unit706(_mm_sub_ps(point.m,sub_0898c70(pack).m));
    return planes706(d,(const Unk_Vec4*)((const U8*)pack+0x110),limit);
}
static __m128 direction706(BoundFrame* frame,const Locator* parent,const Unk_Vec4& base,const Unk_Vec4& point) {
    auto world=_mm_add_ps(UnkQ_Rotate(parent->m_rot.m,base.m),parent->m_pos.m);
    auto d=unit706(_mm_sub_ps(point.m,world));
    return UnkQ_InvRotate(frame->GetLocatorWs().m_rot.m,d);
}

// @func 0x006e02b0
bool sub_06e02b0(Character* n,const Unk_CoverActionPack* pack,const Unk_Vec4* point,const Unk_Vec4* limit) {
    auto p=(const U8*)pack;
    if(p[0x100]) return cached706(pack,*point,*limit);
    Unk_Vec4 planes[5];
    sub_0898590(planes,(float*)((U8*)n+0x3cc),*(const U32*)(p+0xc4));
    auto frame=(BoundFrame*)(p+0x20);
    auto parent=frame->GetParentSpace();
    auto fn=(Unk_Vec4(*)(const Unk_CoverActionPack*))(*(void***)pack)[0x70/8];
    return planes706(direction706(frame,parent,fn(pack),*point),planes,*limit);
}

// @func 0x006e0630
bool sub_06e0630(const Unk_ActionPack* pack,const Unk_Vec4* point,void* samples,Unk_Vec4* limit) {
    auto cover=(const Unk_CoverActionPack*)pack;
    auto p=(const U8*)pack;
    if(p[0x100]) return cached706(cover,*point,*limit);
    U32 kind=*(const U32*)(p+0xc4);
    auto frame=(BoundFrame*)(p+0x20);
    auto parent=frame->GetParentSpace();
    auto d=direction706(frame,parent,sub_0898fe0(cover),*point);
    return planes706(d,(Unk_Vec4*)samples+5*kind,*limit);
}

// @func 0x006e09a0
void sub_06e09a0() {} // bare ret
