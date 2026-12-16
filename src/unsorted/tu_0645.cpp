// TU 645, 0x06652d0..0x0665975, 13 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

extern void* vt_014ca6a0[];


// @func 0x006652d0
void* sub_06652d0()
{
    auto* p=::operator new(0x70);
    at<void**>(p,0)=vt_014ca6a0+2;
    at<bool>(p,8)=false;
    at<void*>(p,16)=nullptr;
    at<float>(p,0x18)=1;
    at<bool>(p,0x1c)=false;   // Q14: two statements; a chained assignment stores +0x50 first
    at<bool>(p,0x50)=false;
    return p;
}


// @func 0x00665310
void sub_0665310(void*) {}


// @func 0x00665320
void sub_0665320(void* p) { ::operator delete(p); }


// @func 0x00665330
void sub_0665330(void* p,Process* owner) { at<Process*>(p,16)=owner; }


// @func 0x00665340
void sub_0665340(void* p,I64 delta,uintptr_t lo,uintptr_t hi)
{
    relocate(at<void*>(p,16),delta,lo,hi);
}


// @func 0x00665360
void sub_0665360(void* p)
{
    bool valid=at<U8>(p,0x1c)!=0;
    const Unk_Vec4 dir=at<Unk_Vec4>(p,0x40);   // read before the flags are cleared [V 0x665377]
    at<bool>(p,0x1c)=false;
    at<bool>(p,0x50)=false;
    if (!at<U8>(p,8)) return;
    auto loc=at<BoundFrame>(at<void*>(p,16),0xd0).GetLocatorWs();
    // Q14: the image passes a fresh copy of the position [V 0x6653bc].
    const Unk_Vec4 pos=loc.m_pos;
    auto near=sub_0671010(&pos,false);
    const auto spline=near.spline;
    if (!spline) return;
    auto param=sub_0786e20(spline,near.param);
    auto v=sub_0786720(spline,param.m_segment,param.m_t).m;
    Unk_Vec4 tangent=UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setr_ps(1,0,0,0));
    if (valid) {
        auto a=_mm_blend_ps(dir.m,_mm_setzero_ps(),8);
        auto b=_mm_blend_ps(tangent.m,_mm_setzero_ps(),8);
        at<Unk_Vec4>(p,0x60)=sub_0cd1ad0(a,b);
        at<bool>(p,0x50)=true;
    }
    // Q14: the frame is computed first and stored +0x20, +0x30, +0x40 after the call [V 0x66550e].
    const Unk_Vec4 frame=sub_0c6e230(tangent,_mm_setr_ps(0,1,0,0),true);
    at<Unk_Vec4>(p,0x20)=loc.m_pos;
    at<Unk_Vec4>(p,0x30)=frame;
    at<Unk_Vec4>(p,0x40)=tangent;
    at<bool>(p,0x1c)=true;
}


// @func 0x00665540
Unk_Vec4 sub_0665540(void* p,const Unk_Vec4& input,float* reverse)
{
    if (!at<U8>(p,8) || !at<U8>(p,0x1c)) return input;
    auto q=at<Unk_Vec4>(p,0x30).m;
    // Keep the inverse cross products in their original order.
    auto cross=input.m*cycle(q)-q*cycle(input.m);
    auto c=cycle(cross);
    auto d=UnkV_Splat3(q)*c+cycle(cycle(q*cross)-q*cycle(c));
    auto v=input.m+(d+d);
    float z=_mm_cvtss_f32(UnkV_Splat2(v));
    auto result=rotate(q,_mm_setr_ps(_mm_cvtss_f32(v),0,0.0f>z ? 0.0f : z,0));
    if (reverse) *reverse=0.0f>-z ? 0.0f : -z;   // maxss(0, -z) [V 0x66562a]
    return result;
}


// @func 0x00665640
Unk_Vec4 sub_0665640(void* p,const Unk_Vec4& input)
{
    if (!at<U8>(p,8) || !at<U8>(p,0x1c)) return input;
    auto q=at<Unk_Vec4>(p,0x30).m;
    auto d=inverseRotate(q,input.m);
    float a=wrap(atan2f(_mm_cvtss_f32(d),_mm_cvtss_f32(UnkV_Splat2(d)))*57.29578f);
    float limit=at<float>(p,12)*at<float>(p,0x18);
    if (a < -limit) a=-limit;
    else if (a>limit) a=limit;
    else return input;
    auto horizontal=_mm_blend_ps(d,_mm_setzero_ps(),10);
    auto len=UnkV_SafeSqrt(UnkV_Dot3(horizontal,horizontal));
    float theta=wrap(a)*0.01745329252f;
    auto result=rotate(q,_mm_setr_ps(sinf(theta),0,cosf(theta),0)*len);
    result=_mm_blend_ps(result,_mm_setzero_ps(),10);
    return UnkV_NormalizeOr(result,UnkV_Dot3(result,result),_mm_setzero_ps());
}


// @func 0x00665920
void sub_0665920(void* p,float,float limit)
{
    at<bool>(p,8)=true;
    at<float>(p,12)=limit;
}


// @func 0x00665930
void sub_0665930(void*) {}


// @func 0x00665940
void sub_0665940(void* p) { at<bool>(p,8)=false; }


// @func 0x00665950
void sub_0665950(void* p,float scale) { at<float>(p,0x18)=scale; }


// @func 0x00665960
bool sub_0665960(void* p,Unk_Vec4* out)
{
    if (!at<U8>(p,0x50)) return false;
    *out=at<Unk_Vec4>(p,0x60);
    return true;
}
