// TU 643, 0x06642b0..0x0664d68, 10 functions. No source path string.
// game/vehicle inferred from neighbouring units. Reconstructed by gplead.
#include "unk/vehicle-probes.h"
using namespace Unk_Vehicle;

extern void* vt_014ca600[];
float sub_1085fb0(float,I32,I32);
namespace Unk_VehicleTurn {
using Layer=Unk_AnimStateLayer;
using V=Unk_Vec4;
struct Phase { float value; U8 active; };   // active read as a byte, tested != 0 [V 0x664330]
inline __m128 identity() { return _mm_setr_ps(0,0,0,1); }
inline __m128 axis() { return _mm_setr_ps(1,0,0,0); }
inline __m128 horizontal(__m128 v) {
    auto xz=_mm_blend_ps(v,_mm_setzero_ps(),10);
    return UnkV_NormalizeOr(xz,UnkV_Dot3(xz,xz),axis());
}
inline __m128 product(__m128 a,__m128 b) {
    auto n=_mm_setzero_ps()-b;
    auto q=b*UnkV_Splat3(a);
    q+=_mm_shuffle_ps(b,n,0x1b)*UnkV_Splat0(a);
    q+=_mm_permute_ps(_mm_blend_ps(n,b,9),0x4e)*UnkV_Splat1(a);
    return q+_mm_permute_ps(_mm_blend_ps(n,b,10),0xb1)*UnkV_Splat2(a);
}
inline __m128 turn(__m128 axis,float half) {
    auto xyz=axis*_mm_set1_ps(sub_1085fb0(half,0,0));
    auto q=_mm_blend_ps(xyz,_mm_set1_ps(sub_1085fb0(half,1,0)),8);
    return q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
}
inline float weight(float t) { return t<.5f ? t+t : 1; }
}
using namespace Unk_VehicleTurn;
Phase sub_0664cb0(Layer*);


// @func 0x006642b0
void* sub_06642b0() {
    void* p=::operator new(0x50);
    at<void**>(p,0)=vt_014ca600+2;
    at<__m128>(p,16)=at<__m128>(p,32)=_mm_setzero_ps();
    at<float>(p,48)=0;
    at<__m128>(p,64)=identity();
    return p;
}

// @func 0x006642f0
void sub_06642f0(void*) {}

// @func 0x00664300
void sub_0664300(void* p) { ::operator delete(p); }

// @func 0x00664310
void sub_0664310(void*) {}

// @func 0x00664320
bool sub_0664320(void*,Layer* layer) { return sub_0664cb0(layer).active; }

// @func 0x00664340
void sub_0664340(void* p,const V* rot,const V* desired,Layer* layer,float z,float x,float strength) {
    if (!(strength>.95f && (fabsf(x)>.99f || z<0))) return;
    bool quarter=fabsf(atan2f(x,z))<2.35619449f;
    U32 id=quarter ? (x>=0 ? 0x16a0d91e : 0x663fa264)
                   : (x>=0 ? 0x5e1e49e3 : 0x2e813299);
    float scale=quarter ? .5f : 1;
    auto q=turn(_mm_setr_ps(0,1,0,0),(x>=0 ? -scale : scale)*3.14159265f*.5f);
    if (!sub_09fbd50(layer) || !sub_09ccfd0(layer,id) || slot<bool>(p,24,layer)) return;
    sub_09ce110(layer,255);
    sub_09cd8e0(layer,id,nullptr,-1);
    at<__m128>(p,16)=horizontal(desired->m);
    at<__m128>(p,32)=horizontal(forward(product(rot->m,q)));
    at<__m128>(p,64)=identity();
    at<float>(p,48)=0;
}

// @func 0x00664700
void sub_0664700(void* p,const V*,const V* desired,Layer* layer,const I32* ticks) {
    Phase phase=sub_0664cb0(layer);
    if (!phase.active) return;
    auto& dir=at<__m128>(p,16);
    V a=_mm_blend_ps(dir,_mm_setzero_ps(),8);
    V b=_mm_blend_ps(desired->m,_mm_setzero_ps(),8);
    auto q=sub_0cd1ad0(a,b).m;
    float limit=(1-phase.value)*90*.01745329252f*(*ticks/300.f);
    auto d=UnkV_Dot3(q,q);
    float angle=2*atan2f(UnkV_SafeSqrt(d)[0],q[3]);
    auto normal=UnkV_NormalizeOr(q,d,axis());
    angle=angle>limit ? limit : angle < -limit ? -limit : angle;
    dir=horizontal(rotate(turn(normal,angle*.5f),dir));
}

// @func 0x00664a10
V sub_0664a10(void* p,Layer* layer) {
    Phase phase=sub_0664cb0(layer);
    if (!phase.active) return identity();
    float now=phase.value<=1 ? (phase.value>=0 ? phase.value : 0) : 1;
    float old=weight(at<float>(p,48));
    float t=old>.99f ? 1 : (weight(now)-old)/(1-old);
    V a=_mm_blend_ps(at<__m128>(p,32),_mm_setzero_ps(),8);
    V b=_mm_blend_ps(at<__m128>(p,16),_mm_setzero_ps(),8);
    auto delta=sub_0cd1ad0(a,b);
    auto& accumulated=at<__m128>(p,64);
    auto inv=_mm_xor_ps(accumulated,_mm_setr_ps(-0.f,-0.f,-0.f,0));
    auto remaining=product(inv,delta.m);
    at<float>(p,48)=now;
    auto step=sub_0cd19b0(identity(),remaining,_mm_set1_ps(t));
    auto q=product(accumulated,step.m);
    accumulated=UnkV_NormalizeOr(q,UnkV_Dot4(q,q),accumulated);
    return step;
}

// @func 0x00664ca0
void sub_0664ca0(void*) {}

// @func 0x00664cb0
Phase sub_0664cb0(Layer* layer) {
    // Search order from the guarded four-entry array at 0x1601520.
    static const U32 ids[]={0x5e1e49e3,0x2e813299,0x16a0d91e,0x663fa264};
    for (U32 id:ids) {
        if (auto inst=sub_09fbcb0(layer,id)) return {inst->sub_09e2e50(),true};
    }
    return {0,false};
}
