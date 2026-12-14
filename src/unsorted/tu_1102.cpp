// TU 1102, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009e6320 sym=_ZL11sub_09e6320PcmPKcz


// @func 0x009e63e0 sym=_ZL11sub_09e63e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09e6320, sub_09e63e0)

#include "unk/anim-layer.h"

using Inst = Unk_AnimStateInstance;
using Simple = Unk_AnimSimpleInstance;
using V = Unk_Vec4;
bool sub_09e0310(const Simple*);
uint32_t sub_09e2d50(const Inst*);
const Simple* sub_09e1360(const Unk_AnimSimpleLayer*, uint32_t);

namespace {
Locator makeLocator(V a,V b) { return Locator(a.m,b.m); }
Locator identity() { return makeLocator(V(_mm_setzero_ps()), V(_mm_set_ps(1,0,0,0))); }
Locator compose(const Locator& a,const Locator& b)
{
    return makeLocator(V(a.m_pos.m + UnkQ_Rotate(a.m_rot.m,b.m_pos.m)), V(UnkQ_Mul(a.m_rot.m,b.m_rot.m)));
}
Locator relative(const Locator& a,const Locator& b)
{
    auto q = UnkQ_Conj(a.m_rot.m);
    return makeLocator(V(UnkQ_Rotate(q,b.m_pos.m-a.m_pos.m)), V(UnkQ_Mul(q,b.m_rot.m)));
}
Locator blend(const Locator& a,const Locator& b,float t)
{
    V w(_mm_set1_ps(t));
    return makeLocator(V(a.m_pos.m+(b.m_pos.m-a.m_pos.m)*w.m),sub_0cd19b0(a.m_rot,b.m_rot,w));
}
Locator evaluate(Inst* p,bool two)
{
    uint32_t ids[] = {0x76655cc5,two ? sub_09e2d50(p) : 0};
    Unk_AnimJointSqt v[2];
    auto mask = p->sub_09b6a50(ids,two ? 2 : 1,(Unk_AnimEvalResult*)v,false,nullptr,false);
    if (!(mask&1)) return identity();
    Locator loc(v[0].m_trans.m,v[0].m_rot.m);
    if (two && (mask&2))
        return relative(compose(loc,makeLocator(v[1].m_trans,v[1].m_rot)),loc);
    return loc;
}
Locator visit(Unk_AnimStateLayer* layer,const Locator& loc,float scale)
{
    Unk_14eb280 eval(scale,loc);
    Locator init = loc;
    return sub_00e8b30((Unk_AnimLayerLocatorVisitor*)&eval,layer,&init);
}
}

// @func 0x009e6500
Locator sub_09e6500(const Inst* p)
{
    return evaluate(const_cast<Inst*>(p),true);
}

// @func 0x009e6720
void sub_09e6720(Unk_AnimStateLayer* layer,const Locator* in,Locator* out,float scale)
{
    *out = *in;
    *out = visit(layer,*in,scale);
}

// @func 0x009e67a0 sym=_ZN11Unk_14eb280D1Ev


// @func 0x009e67b0
void sub_09e67b0(Unk_AnimStateLayer* layer,const Locator* in,float scale,Locator* out)
{
    *out = relative(*in,visit(layer,*in,scale));
}

// @func 0x009e68f0
bool sub_09e68f0(void* layer,const Locator* ap,Locator* out)
{
    auto* p = (const Unk_AnimSimpleLayer*)layer;
    Locator acc = identity(), sample;
    bool found = false;
    for (int i = p->m_numActive-1; i >= 0; --i) {
        auto* inst = sub_09e1360(p,i);
        float w = found ? sub_09e0370(inst) : 1;
        found |= sub_09e6a60(inst,ap,&sample);
        if (found) acc = blend(acc,sample,w);
    }
    if (found) *out = acc;
    return found;
}

// @func 0x009e6a60
bool sub_09e6a60(const Simple* p,const Locator* in,Locator* out)
{
    if (!sub_09e0310(p)) return false;
    float t = sub_09e0140(p);
    if (sub_09d0780(p)) {
        auto loc = const_cast<BoundFrame&>(sub_09d07a0(p)).GetLocatorWs();
        return sub_09dc800(Unk_AnimTableSkelId(p->m_pTable),p->m_pAnim,&loc,0xeb87513f,out,sub_09e03b0(p),t);
    }
    if (p->m_f5 || !sub_09dc5f0(Unk_AnimTableSkelId(p->m_pTable),p->m_pAnim,0x76655cc5,out,sub_09e03b0(p),false,0,t))
        return false;
    *out = compose(*in,*out);
    auto q = out->m_rot.m;
    out->m_rot = q * UnkV_RsqrtNR(UnkV_Dot4(q,q));
    return true;
}

// @func 0x009e6c80
bool Unk_14eb280::vf_18(Inst* p,Locator* out)
{
    auto flags = *(uint64_t*)((uint8_t*)p+0xf8);
    auto scale = _mm_set1_ps(vf_30()*m_08);
    Locator align = flags&32 ? evaluate(p,false) : sub_09e6500(p);
    auto m = p->GetSnapshot()->sub_09d00e0();
    if (flags&(1ull<<33)) {
        auto pos = align.m_pos.m;
        align.m_pos = UnkV_Splat0(pos)*m.row[0].m + UnkV_Splat1(pos)*m.row[1].m +
                      UnkV_Splat2(pos)*m.row[2].m + m.row[3].m;
    }
    auto delta = p->sub_09b6d40(0x76655cc5);
    delta.m_pos = _mm_permute_ps(delta.m_pos.m,0x64)*scale;
    float now = p->sub_09e2e50(), prev = sub_09e2e70(p);
    bool extend = flags&(1ull<<35);
    Locator result;
    if (flags&(1ull<<34)) result = m_10;
    else if ((flags&0x28) && !(extend && now==1) && !(flags&0x80)) {
        align.m_pos = _mm_permute_ps(align.m_pos.m,0x64)*scale;
        result = compose(vf_28(p),align);
    } else {
        if (extend && !(p->m_174&1) && now>prev) {
            float interval = (now-prev)/(*(float*)((uint8_t*)p+0x118));
            delta.m_pos.m *= _mm_set1_ps((interval+p->m_160)/interval);
        }
        result = compose(m_10,delta);
    }
    if (!(flags&0x800)) result = vf_38(result);
    *out = result;
    return true;
}

// @func 0x009e7340
Locator Unk_14eb280::vf_38(const Locator& loc)
{
    auto up = _mm_set_ps(0,0,1,0);
    auto forward = _mm_set_ps(0,1,0,0);
    auto dir = UnkQ_Rotate(loc.m_rot.m,forward);
    dir -= UnkV_Dot3(dir,up)*up;
    auto lengthSq = UnkV_Dot3(dir,dir);
    dir = _mm_cvtss_f32(lengthSq)>1e-30f ? dir*UnkV_RsqrtNR(lengthSq) : forward;
    return makeLocator(loc.m_pos,sub_0c6e230(V(dir),V(up),true));
}

// @func 0x009e7480
Locator Unk_14eb280::vf_28(Inst* p)
{
    return const_cast<BoundFrame&>(p->sub_09e2d40()).GetLocatorWs();
}

// @func 0x009e74b0
float Unk_14eb280::vf_30() { return 1; }

// @func 0x009e74c0
Locator Unk_14eb280::vf_20(const Locator& a,const Locator& b,float,float,float t)
{
    return blend(a,b,t);
}

// @func 0x009e7530 sym=_ZN11Unk_14eb280D0Ev
