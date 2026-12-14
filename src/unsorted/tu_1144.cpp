// TU 1144, ndlib/anim/plugin. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1f6f0 sym=_ZL11sub_0a1f6f0PcmPKcz


// @func 0x00a1f7b0 sym=_ZL11sub_0a1f7b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1f6f0, sub_0a1f7b0)

#include "unk/anim-layer.h"
#include <float.h>

void sub_0c74340(Unk_Vec4*,const Unk_Vec4&);
struct Unk_Bounds1144 {
    Unk_Vec4 low,high,sphere;
};

namespace {
using Bounds = Unk_Bounds1144;
using Vec = __m128;
struct Box {
    Vec lo,hi;
    Box() : lo(_mm_set1_ps(FLT_MAX)),hi(_mm_set1_ps(-FLT_MAX)) {}
    explicit Box(Vec p) : lo(p),hi(p) {}
    void extend(Vec p) { lo=_mm_min_ps(lo,p); hi=_mm_max_ps(hi,p); }
    Vec center() const { return (hi+lo)*_mm_set1_ps(0.5f); }
    Vec radius() const { auto d=hi-lo; return UnkV_SafeSqrt(UnkV_Dot3(d,d))*_mm_set1_ps(0.5f); }
};

Vec point(Vec p) { return _mm_blend_ps(p,_mm_set1_ps(1),8); }
Vec offset(Vec p) { return _mm_blend_ps(p,_mm_setzero_ps(),8); }
Vec apply(const Unk_Mat44& m,Vec pos)
{
    return m.row[0].m*UnkV_Splat0(pos)+m.row[1].m*UnkV_Splat1(pos)+m.row[2].m*UnkV_Splat2(pos)+m.row[3].m;
}

void sphereBounds(Bounds& out,Vec center,Vec sphere)
{
    auto radius = offset(UnkV_Splat3(sphere));
    out.low = center-radius;
    out.high = center+radius;
    out.sphere = sphere;
}

void axisBounds(Bounds& out,const Unk_Mat44& m,Vec extent)
{
    Box box(m.row[3].m);
    for (int i=0; i<3; ++i) {
        auto delta = m.row[i].m*_mm_set1_ps(extent[i]);
        box.extend(m.row[3].m+delta);
        if (__builtin_signbit(extent[i])) box.extend(m.row[3].m-delta);
    }
    out.low = box.lo-UnkV_Splat3(extent);
    out.high = box.hi+UnkV_Splat3(extent);
    box.lo = out.low.m;
    box.hi = out.high.m;
    out.sphere = _mm_blend_ps(box.center(),box.radius(),8);
}

void groupBounds(Bounds& out,Box local,Box world,Vec margin,bool merge)
{
    Unk_Vec4 sphere = _mm_blend_ps(world.center(),world.radius()+margin,8);
    if (merge) {
        sub_0c74340(&out.sphere,sphere);
        out.low = _mm_min_ps(out.low.m,local.lo-margin);
        out.high = _mm_max_ps(out.high.m,local.hi+margin);
    } else {
        out.sphere = sphere;
        out.low = local.lo-margin;
        out.high = local.hi+margin;
    }
}

void expand(Bounds& out,int code)
{
    if (code > -1000) return;
    Box box;
    box.lo = out.low.m;
    box.hi = out.high.m;
    auto c=box.center(), r=box.radius();
    box.extend(c+r);
    box.extend(c-r);
    out.low=box.lo;
    out.high=box.hi;
}

Unk_Mat44 unpack(const Unk_Mat44& joint)
{
    auto scale = point(joint.row[3].m);
    Unk_Mat44 m;
    auto a = scale*joint.row[0].m, b = scale*joint.row[1].m;
    auto c = scale*joint.row[2].m, d = _mm_set_ps(1,0,0,0);
    _MM_TRANSPOSE4_PS(a,b,c,d);
    m.row[0]=a;
    m.row[1]=b;
    m.row[2]=c;
    m.row[3]=d;
    return m;
}
}

// @func 0x00a1f8d0
void sub_0a1f8d0(Bounds* out,const Locator* base,const Locator* joints,unsigned count,
                    int code,const Unk_Vec4* params,const int16_t* skip)
{
    int j = code<=-1000 ? code+1000 : code;
    auto local = [base](Vec v) { return UnkQ_InvRotate(base->m_rot.m,v-base->m_pos.m); };
    auto world = [base](Vec v) {
        return _mm_blend_ps(base->m_pos.m+UnkQ_Rotate(base->m_rot.m,v),v,8);
    };
    if (j>=0) {
        if ((unsigned)j<count) {
            Vec pos = local(joints[j].m_pos.m)+params->m;
            sphereBounds(*out,pos,_mm_blend_ps(world(pos),params->m,8));
        }
    } else if (j==-2) {
        sphereBounds(*out,params->m,params->m);
    } else if (j==-3) {
        auto q = UnkQ_Mul(UnkQ_Conj(base->m_rot.m),joints->m_rot.m);
        Unk_Mat44 m;
        m.row[0] = UnkQ_Rotate(q,_mm_set_ps(0,0,0,1));
        m.row[1] = UnkQ_Rotate(q,_mm_set_ps(0,0,1,0));
        m.row[2] = UnkQ_Rotate(q,_mm_set_ps(0,1,0,0));
        m.row[3] = point(local(joints->m_pos.m));
        axisBounds(*out,m,params->m);
        out->sphere = world(out->sphere.m);
    } else {
        Box a,b;
        for (unsigned i=0; i<count; ++i) {
            if (i==(unsigned)skip[0] || i==(unsigned)skip[1]) continue;
            auto p = joints[i].m_pos.m;
            a.extend(point(local(p)));
            b.extend(point(p));
        }
        groupBounds(*out,a,b,j==-4 ? UnkV_Splat3(params->m) : _mm_set1_ps(0.25f),false);
    }
    expand(*out,code);
}

// @func 0x00a1ff90
void sub_0a1ff90(Bounds* out,Unk_AnimPluginRoot* root,const Unk_Mat44* base,void*,
                    const Unk_Mat44* joints,int code,const Unk_Vec4* params,const int16_t* skip,float scale)
{
    int j = code<=-1000 ? code+1000 : code;
    int count = *(uint16_t*)(root->m_30->pad_02+8);
    if (j>=0) {
        int first = root->m_30->m_00;
        if (j>=first && j<first+count) {
            auto pos = apply(unpack(joints[j]),params->m);
            sphereBounds(*out,pos,_mm_blend_ps(apply(*base,pos),params->m,8));
        }
    } else if (j==-2) {
        if (!root->m_40) sphereBounds(*out,params->m,params->m);
    } else if (j==-3) {
        if (!root->m_40) {
            axisBounds(*out,unpack(*joints),params->m);
            out->sphere = _mm_blend_ps(apply(*base,out->sphere.m),out->sphere.m,8);
        }
    } else {
        Box a,b;
        for (int i=0; i<count; ++i) {
            if (i==skip[0] || i==skip[1]) continue;
            auto pos = unpack(joints[i]).row[3].m;
            a.extend(pos);
            b.extend(point(apply(*base,pos)));
        }
        if (scale!=1) {
            auto mid = a.center(), half = offset((a.hi-a.lo)*_mm_set1_ps(0.5f*scale));
            a.lo=mid-half;
            a.hi=mid+half;
        }
        groupBounds(*out,a,b,j==-4 ? UnkV_Splat3(params->m) : _mm_set1_ps(0.25f),root->m_40);
    }
    expand(*out,code);
}

// @func 0x00a205d0
Unk_AnimPluginStatus sub_0a205d0(void*,void*,Unk_AnimPluginRoot* root,const void* params)
{
    struct Params {
        const Unk_Mat44* base;
        uint8_t pad08[16];
        int16_t code;
        const Unk_Vec4* extent;
        Bounds* out;
        int16_t skip[2];
        float scale;
    };
    auto* p = (const Params*)params;
    sub_0a1ff90(p->out,root,p->base,root->m_50,(const Unk_Mat44*)(root->m_50+0x40),
                p->code,p->extent,p->skip,p->scale);
    Unk_AnimPluginStatus result;
    result.m_status = 0;
    return result;
}
