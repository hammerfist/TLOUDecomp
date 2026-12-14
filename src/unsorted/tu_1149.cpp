// TU 1149, ndlib/anim/plugin. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a223d0 sym=_ZL11sub_0a223d0PcmPKcz


// @func 0x00a22490 sym=_ZL11sub_0a22490PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a223d0, sub_0a22490)

#include "unk/anim-layer.h"
#include <math.h>
#include <float.h>

float sub_1085fb0(float,int,int);
struct Unk_Pair1149 {
    uint8_t pad00[0x80];
    Unk_Vec4 poles[2];
    uint8_t padA0[0x60];
    int16_t joints[2][5];
    uint8_t pad114[0x2c];
    Unk_Vec4 basis[3];
};

namespace {
using Vec = __m128;
using Chain = Unk_JointChainBase;
Vec cross(Vec a,Vec b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}
Vec normalize(Vec a) { return a*UnkV_RsqrtNR(UnkV_Dot3(a,a)); }
float length(Vec a) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(a,a))); }
Vec safeUnit(Vec a)
{
    return _mm_cvtss_f32(UnkV_Dot3(a,a))>1e-30f ? normalize(a) : _mm_setzero_ps();
}
float angle(float cosine) { return acosf(cosine>1 ? 1 : (cosine>-1 ? cosine : -1)); }
float bend(float upper,float lower,float reach)
{
    // Use the cosine rule for the largest side, then recover the other two angles.
    int major=0, minor=1, rest=2;
    if (reach>upper && reach>lower) { major=2; minor=1; rest=0; }
    else if (lower>reach && lower>upper) { major=1; minor=2; rest=0; }
    float sides[] = {upper,lower,reach};
    float a=sides[major], b=sides[minor], c=sides[rest];
    float angles[3];
    angles[major] = angle((b*b+c*c-a*a)/(2*b*c));
    angles[minor] = asinf(sub_1085fb0(angles[major],0,0)*b/a);
    angles[rest] = 3.14159274f-angles[major]-angles[minor];
    return angles[2];
}
Locator joint(Chain* chain,int index) { return *(const Locator*)sub_0a176b0(chain,index); }
}
void sub_0a22840(unsigned,const Unk_Vec4*,Chain*,const Unk_Mat44*,const Unk_Pair1149*);

// @func 0x00a225b0
void sub_0a225b0(Chain* chain,const void* parent,const void* data)
{
    auto* p = (const Unk_Pair1149*)((const uint8_t*)data+0x120);
    Locator ends[2];
    Unk_Vec4 targets[2], corrections[2];
    for (unsigned i=0; i<2; ++i) {
        ends[i] = joint(chain,p->joints[i][2]);
        auto v = ends[i].m_pos.m;
        targets[i] = p->basis[0].m*UnkV_Splat0(v)+p->basis[1].m*UnkV_Splat1(v)+p->basis[2].m*UnkV_Splat2(v);
    }
    for (unsigned i=0; i<2; ++i) sub_0a22840(i,&targets[i],chain,(const Unk_Mat44*)parent,p);
    for (unsigned i=0; i<2; ++i) {
        auto q = joint(chain,p->joints[i][2]).m_rot.m;
        corrections[i] = UnkQ_Mul(ends[i].m_rot.m,UnkQ_Conj(q));
    }
    for (unsigned i=0; i<2; ++i) sub_0a189e0(chain,p->joints[i][2],corrections[i],true);
}

// @func 0x00a22840
void sub_0a22840(unsigned i,const Unk_Vec4* target,Chain* chain,const Unk_Mat44* parent,const Unk_Pair1149* p)
{
    auto* ids = p->joints[i];
    Locator root = joint(chain,ids[0]);
    auto mid = joint(chain,ids[1]).m_pos.m;
    auto tip = joint(chain,ids[2]).m_pos.m;
    Vec a = mid-root.m_pos.m, b = tip-mid, v = target->m-root.m_pos.m;
    float upper=length(a), lower=length(b), reach=length(v);
    if (reach>upper+lower) reach=upper+lower;
    Vec u=normalize(a), w=normalize(b), axis=safeUnit(tip-root.m_pos.m);
    auto pole = _mm_setzero_ps()-UnkQ_Rotate(root.m_rot.m,p->poles[i].m);
    Vec n = __builtin_fabsf(UnkV_Dot3(axis,pole)[0])<0.9f ? cross(axis,pole) : cross(w,u);
    n = normalize(n);
    Unk_Mat44 m = *parent;
    for (unsigned k=0; k<3; ++k) m.row[k].m = _mm_blend_ps(m.row[k].m,_mm_setzero_ps(),8);
    m.row[3].m = _mm_blend_ps(m.row[3].m,_mm_set1_ps(1),8);
    Unk_Vec4 rotation;
    sub_0cd1060(&rotation,m);
    float desired = bend(upper,lower,reach);
    if (!(length(n)>FLT_MIN)) return;
    float half = (desired-angle(-UnkV_Dot3(u,w)[0]))*0.5f;
    Vec q = n*_mm_set1_ps(sub_1085fb0(half,0,0));
    q = _mm_blend_ps(q,_mm_set1_ps(sub_1085fb0(half,1,0)),8);
    sub_0a189e0(chain,ids[1],q*UnkV_RsqrtNR(UnkV_Dot4(q,q)),true);
    Vec from = normalize(joint(chain,ids[2]).m_pos.m-root.m_pos.m), to = safeUnit(v);
    float d = UnkV_Dot3(from,to)[0];
    q = _mm_set_ps(1,0,0,0);
    if (d<0.999999f) {
        auto c = cross(from,to);
        float len = length(c);
        if (len>1e-5f) {
            q = c*_mm_set1_ps((d>=1 ? 0 : sqrtf((1-d)*0.5f))/len);
            q = _mm_blend_ps(q,_mm_set1_ps(d<=-1 ? 0 : sqrtf((1+d)*0.5f)),8);
        } else if (d<0) q = _mm_set_ps(0,0,1,0);
    }
    sub_0a189e0(chain,ids[0],q,true);
}
