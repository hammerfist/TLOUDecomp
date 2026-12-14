// TU 1137, ndlib/anim/ik. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1bd70 sym=_ZL11sub_0a1bd70PcmPKcz


// @func 0x00a1be30 sym=_ZL11sub_0a1be30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1bd70, sub_0a1be30)

#include "unk/anim-layer.h"
#include "unk/assert.h"
#include <math.h>
#include <float.h>

float sub_1085fb0(float,int,int);
void sub_0a1da40(void*,const int32_t*,const Unk_AnimJointXform*);
void sub_0a1d6f0(void*,int,const Unk_Vec4&);

namespace {
using Vec = __m128;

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

struct IkChain {
    const int32_t* setup;
    Unk_AnimJointXform local[16];
    Locator world[16];
    const Locator& get(int index) const {
        RECON_ASSERT(index<setup[0],"jointIndex < m_pChainSetup->m_numIndices",
                     ".\\ndlib/anim/ik/ik-chain.h","GetObjectSpaceLocator",0xa9);
        return world[index];
    }
    void update(int last) {
        for (int j=last; j>=0; --j) {
            Vec pos = local[j].m_trans.m, rot = local[j].m_rot.m;
            if (j!=setup[0]-1) {
                auto& parent = world[j+1];
                pos = parent.m_pos.m+UnkQ_Rotate(parent.m_rot.m,pos);
                rot = UnkQ_Mul(parent.m_rot.m,rot);
            }
            world[j] = Locator(pos,rot);
        }
    }
};
static_assert(sizeof(IkChain)==0x510,"IK chain");
struct Limb {
    int first,middle,last;
    Unk_Vec4 pole;
};
struct Cmd {
    Unk_AnimJointXform* output;
    const Unk_AnimJointXform* reference;
    const int32_t* setup[2];
    const Limb* limbs[2];
};

Vec rotation(Vec from,Vec to)
{
    float cosine = UnkV_Dot3(from,to)[0];
    Vec q = _mm_set_ps(1,0,0,0);
    if (cosine<0.999999f) {
        auto c = cross(from,to);
        float len = length(c);
        if (len>1e-5f) {
            q = c*_mm_set1_ps(sqrtf((1-cosine)*0.5f)/len);
            q = _mm_blend_ps(q,_mm_set1_ps(cosine<=-1 ? 0 : sqrtf((1+cosine)*0.5f)),8);
        } else if (cosine<0) q = _mm_set_ps(0,0,1,0);
    }
    return q;
}
Vec projected(const Locator& loc,Vec axis)
{
    auto v = UnkQ_Rotate(loc.m_rot.m,_mm_set_ps(0,0,0,1));
    v -= axis*UnkV_Dot3(axis,v);
    return UnkV_Dot3(v,v)[0]>1e-30f ? normalize(v) : _mm_set_ps(0,1,0,0);
}
}

// @func 0x00a1bf50
void sub_0a1bf50(void* data)
{
    auto& chain = *(IkChain*)data;
    // In this build only the index validation of consecutive joint pairs remains.
    for (int i=0; i<chain.setup[0]-1; ++i) {
        chain.get(i);
        chain.get(i+1);
    }
}

// @func 0x00a1c010
Unk_AnimPluginStatus sub_0a1c010(const void* params)
{
    auto* p = (const Cmd*)params;
    IkChain output[2],ref[2];
    for (int i=0; i<2; ++i) sub_0a1da40(&output[i],p->setup[i],p->output);
    for (int i=0; i<2; ++i) sub_0a1da40(&ref[i],p->setup[i],p->reference);
    for (int i=0; i<2; ++i) {
        auto& dst = output[i];
        auto& src = ref[i];
        auto& limb = *p->limbs[i];
        auto rootRef = src.get(limb.first).m_pos.m;
        auto midRef = src.get(limb.middle).m_pos.m;
        auto tipRef = src.get(limb.last);
        auto uRef = safeUnit(rootRef-midRef), vRef = safeUnit(tipRef.m_pos.m-midRef);
        float maxBend = angle(UnkV_Dot3(uRef,vRef)[0]);
        if (maxBend<2.87979317f) maxBend=2.87979317f;

        Locator root=dst.get(limb.first);
        auto mid=dst.get(limb.middle).m_pos.m;
        auto tip=dst.get(limb.last).m_pos.m;
        auto a=mid-root.m_pos.m, b=tip-mid, target=tipRef.m_pos.m-root.m_pos.m;
        auto u=normalize(a), v=normalize(b);
        auto upper=length(a), lower=length(b), reach=length(target);
        if (reach>upper+lower) reach=upper+lower;
        auto axis=safeUnit(tip-root.m_pos.m);
        auto pole=_mm_setzero_ps()-UnkQ_Rotate(root.m_rot.m,limb.pole.m);
        auto n=normalize(__builtin_fabsf(UnkV_Dot3(axis,pole)[0])<0.9f ? cross(axis,pole) : cross(v,u));
        float desired=bend(upper,lower,reach);
        if (length(n)>FLT_MIN) {
            desired = desired>maxBend ? maxBend : (desired>0 ? desired : 0);
            float half=(desired-angle(-UnkV_Dot3(u,v)[0]))*0.5f;
            Vec q=n*_mm_set1_ps(sub_1085fb0(half,0,0));
            q=_mm_blend_ps(q,_mm_set1_ps(sub_1085fb0(half,1,0)),8);
            sub_0a1d6f0(&dst,limb.middle,q*UnkV_RsqrtNR(UnkV_Dot4(q,q)));
            Vec dir=normalize(dst.get(limb.last).m_pos.m-root.m_pos.m);
            sub_0a1d6f0(&dst,limb.first,rotation(dir,safeUnit(target)));
        }

        // Match the projected middle-joint axis before restoring the terminal orientation.
        auto line=dst.get(limb.last).m_pos.m-dst.get(limb.first).m_pos.m;
        axis=UnkV_Dot3(line,line)[0]>1e-30f ? normalize(line) : _mm_set_ps(0,0,1,0);
        auto from=projected(dst.get(limb.middle),axis);
        auto to=projected(src.get(limb.middle),axis);
        auto correction=sub_0cd19b0(_mm_set_ps(1,0,0,0),rotation(from,to),_mm_set1_ps(0.6f));
        sub_0a1d6f0(&dst,limb.first,correction);
        auto now=dst.get(limb.last).m_rot.m;
        sub_0a1d6f0(&dst,limb.last,UnkQ_Mul(tipRef.m_rot.m,UnkQ_Conj(now)));
    }
    for (auto& chain: output) {
        for (int j=0; j<chain.setup[0]; ++j) {
            auto& out=p->output[chain.setup[j+1]];
            auto& in=chain.local[j];
            auto weight=_mm_set1_ps(1);
            out.m_trans.m+=(in.m_trans.m-out.m_trans.m)*weight;
            out.m_rot=sub_0cd19b0(out.m_rot,in.m_rot,weight);
            out.m_scale.m+=(in.m_scale.m-out.m_scale.m)*weight;
        }
    }
    Unk_AnimPluginStatus result;
    result.m_status=0;
    return result;
}

// @func 0x00a1d6f0
void sub_0a1d6f0(void* data,int i,const Unk_Vec4& delta)
{
    auto& chain=*(IkChain*)data;
    int start=i+1;
    Vec q=delta.m;
    if (start<chain.setup[0]) {
        auto parent=chain.world[start].m_rot.m;
        q=UnkQ_Mul(UnkQ_Mul(UnkQ_Conj(parent),q),parent);
    } else start=chain.setup[0]-1;
    q=UnkQ_Mul(q,chain.local[i].m_rot.m);
    chain.local[i].m_rot=q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
    chain.update(start);
}

// @func 0x00a1da40
void sub_0a1da40(void* data,const int32_t* setup,const Unk_AnimJointXform* joints)
{
    auto& chain=*(IkChain*)data;
    chain.setup=setup;
    for (int i=0; i<16; ++i) {
        auto& local=chain.local[i];
        local.m_scale=_mm_set1_ps(1);
        local.m_rot=_mm_set_ps(1,0,0,0);
        local.m_trans=_mm_setzero_ps();
        chain.world[i]=Locator(local.m_trans.m,local.m_rot.m);
    }
    RECON_ASSERT((unsigned)setup[0]<16,"m_pChainSetup->m_numIndices < kMaxJoints",
                 ".\\ndlib/anim/ik/ik-chain.h","IkChain",0x67);
    for (int i=0; i<setup[0]; ++i) chain.local[i]=joints[setup[i+1]];
    chain.update(setup[0]-1);
}
