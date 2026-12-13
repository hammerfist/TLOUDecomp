// TU 634, 0x0657eb0..0x065862d, 9 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

extern void* vt_014c9c38[];
namespace Unk_Vehicle634 {
struct Motion {
    Unk_Vec4 dir;
    U64 field10;
    U32 field18;
};
inline float& fraction(void* p,int i) { return at<float>(p,0xe8+8*i); }
}


using namespace Unk_Vehicle634;

// @func 0x00657eb0
void* sub_0657eb0()
{
    auto* p=::operator new(0x1e0);
    at<void**>(p,0)=vt_014c9c38+2;
    sub_0936f00(job(p,0x10));
    at<void*>(p,0xe0)=nullptr;
    for (int i=0;i<4;++i) {
        fraction(p,i)=-1;
        at<float>(p,0xec+8*i)=1;
        memset((U8*)p+0x110+0x30*i,0,0x24);
    }
    at<float>(p,0x1d0)=1;
    return p;
}


// @func 0x00657f60
void sub_0657f60(void* p)
{
    at<void**>(p,0)=vt_014c9c38+2;
    sub_0927c10(job(p,0x10));
}


// @func 0x00657f80
void sub_0657f80(void* p)
{
    sub_0657f60(p);
    ::operator delete(p);
}


// @func 0x00657fb0
void sub_0657fb0(void* p,Process* owner) { at<Process*>(p,0xe0)=owner; }


// @func 0x00657fc0
void sub_0657fc0(void* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    relocate(at<void*>(p,0xe0),delta,lo,hi);
}


// @func 0x00657ff0
void sub_0657ff0(void* p)
{
    const float x[]={-6.5f,-2.5f,2.5f,6.5f};
    const float z[]={8.5f,12.5f,12.5f,8.5f};
    auto f=at<BoundFrame>(at<void*>(p,0xe0),0xd0).GetLocatorWs();
    auto origin=_mm_setr_ps(0,2.25f,1,2.25f);
    auto start=point(f,origin);
    auto* j=job(p,0x10);
    begin(j,4);
    for (int i=0;i<4;++i) {
        auto end=point(f,origin+_mm_setr_ps(x[i],0,z[i],0));
        sub_09372b0(j,i,0.5f);
        sub_0937240(j,i,&start,&end);
        auto* owner=at<Process*>(p,0xe0);
        Unk_ProcessHandle skip={owner ? owner->m_pHandle : nullptr,owner ? owner->field_8c : 0,0};
        sub_09373f0(j,i,0x1000da,0,&skip);
        at<Unk_Vec4>(p,0x110+i*0x30)=start;
        at<Unk_Vec4>(p,0x120+i*0x30)=end;
        at<float>(p,0x130+i*0x30)=0.5f;
    }
    sub_09370e0(j,"",0,"",4);
}


// @func 0x00658210
void sub_0658210(void* p)
{
    auto* j=job(p,0x10);
    if (!sub_0937210(j)) return;
    sub_0927f80(j);
    for (int i=0;i<4;++i) {
        float a=-1,b=1;
        if (sub_0937810(j,i,0)) {
            auto n=sub_0937ab0(j,i,0).m;
            float y=_mm_cvtss_f32(UnkV_Dot3(n,_mm_setr_ps(0,1,0,0)));
            float f=_mm_cvtss_f32(sub_0937970(j,i,0).m);
            if (y>0.7071f) b=f;
            else a=f;
        }
        fraction(p,i)=a;
        at<float>(p,0xec+8*i)=b;
    }
}


// @func 0x00658320
void sub_0658320(void* p,float weight) { at<float>(p,0x1d0)=weight<0 ? 0 : weight; }


// @func 0x00658340
Motion sub_0658340(void* p,const Motion& input)
{
    int left=(fraction(p,0)>=0)+(fraction(p,1)>=0);
    int right=(fraction(p,2)>=0)+(fraction(p,3)>=0);
    Motion out=input;
    if (left==right) return out;
    int index=left>right ? (fraction(p,0)>=0 ? 0 : 1) : (fraction(p,3)>=0 ? 3 : 2);
    auto* owner=at<void*>(p,0xe0);
    int mode=at<I32>(owner,0x3e8);
    float minimum=mode>2 ? 0.5f : mode>0 ? 0.25f : 0;
    auto q=at<BoundFrame>(owner,0xd0).GetLocatorWs().m_rot.m;
    auto v=input.dir.m;
    auto speed=_mm_max_ps(UnkV_SafeSqrt(UnkV_Dot3(v,v)),_mm_set1_ps(minimum));
    auto x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    auto r=_mm_unpackhi_ps(_mm_setzero_ps()-(y*y+z*z),x*z-w*y);
    r=_mm_blend_ps(r+r+_mm_setr_ps(1,0,0,0),_mm_setzero_ps(),10);
    r=UnkV_NormalizeOr(r,UnkV_Dot3(r,r),_mm_setzero_ps());
    if (!left) r=_mm_setzero_ps()-r;
    auto target=r*(speed*_mm_set1_ps(at<float>(p,0x1d0)));
    float t=1-fraction(p,index);
    t=t<0 ? 0 : t>1 ? 1 : t;
    auto d=v+(v+(target-v)*_mm_set1_ps(t));
    out.dir=speed*UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps());
    return out;
}
