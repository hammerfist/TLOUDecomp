#pragma once
#include "unk/camera-recon.h"
void sub_0c6eb80(Unk_Vec4*,const Unk_Vec4&);
Unk_Vec4 sub_0cd19b0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
namespace Unk_Cam {
inline __m128 cross3(__m128 a,__m128 b) {
    return _mm_permute_ps(_mm_permute_ps(a,9)*b-a*_mm_permute_ps(b,9),9);
}
inline __m128 rotate3(__m128 q,__m128 v) {
    __m128 u=cross3(q,v),t=u*UnkV_Splat3(q)+cross3(q,u);
    return v+t+t;
}
inline __m128 conjugate(__m128 q) {
    return _mm_xor_ps(q,_mm_setr_ps(-0.f,-0.f,-0.f,0.f));
}
inline __m128 multiply(__m128 a,__m128 b) {
    __m128 xyz=UnkV_Splat3(a)*b+UnkV_Splat3(b)*a+cross3(a,b);
    return _mm_blend_ps(xyz,UnkV_Splat3(a)*UnkV_Splat3(b)-UnkV_Dot3(a,b),8);
}
inline Locator relative(const Locator& a,const Locator& parent) {
    Locator loc;
    __m128 inv=conjugate(vec(&parent,16));
    vec(&loc,0)=rotate3(inv,vec(&a,0)-vec(&parent,0));
    vec(&loc,16)=multiply(inv,vec(&a,16));
    return loc;
}
inline Locator world(const Locator& a,const Locator& parent) {
    Locator loc;
    vec(&loc,0)=vec(&parent,0)+rotate3(vec(&parent,16),vec(&a,0));
    vec(&loc,16)=multiply(vec(&parent,16),vec(&a,16));
    return loc;
}
inline Locator identity() {
    Locator loc;
    vec(&loc,0)=_mm_setzero_ps();
    vec(&loc,16)=W();
    return loc;
}
inline float length3(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v))); }
inline void store3(void* dst,int offset,__m128 v) { memcpy((U8*)dst+offset,&v,12); }
inline __m128 read3(const void* src,int offset) {
    return _mm_setr_ps(fl(src,offset),fl(src,offset+4),fl(src,offset+8),fl(src,offset+4));
}
}

extern U8 g_1a85e50[];
void sub_0bca190(float*,const float*,U32,void*,float);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
bool sub_0c6e5d0(const Unk_Vec4&);
Locator sub_073bab0(Unk_Camera1d0*,const void*,const Locator*,const Unk_Vec4*,const Unk_Vec4*,float,float,bool,bool);
namespace Unk_Cam {
inline float dot3(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
inline float low(float a,float b) { return a<b?a:b; }
inline float high(float a,float b) { return a>b?a:b; }
inline float decay(float x) { return 1/(1+x+0.48f*x*x+0.235f*x*x*x); }
inline void damp(float& value,float& velocity,float target,float rate,float dt) {
    float diff=value-target;
    float step=(velocity+rate*diff)*dt;
    float d=decay(dt*rate);
    velocity=(velocity-step*rate)*d;
    value=target+(diff+step)*d;
}
inline float dofFalloff(float x) {
    float t=clamp((x-5)/5);
    return 1-t+t*(1-clamp((x-20)/70))*0.5f;
}
}
