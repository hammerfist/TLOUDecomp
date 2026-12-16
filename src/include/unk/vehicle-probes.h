#pragma once
// Shared layouts inferred for the vehicle probes and steering controllers.
// Owner gplead. Offsets refer to object starts in the original executable.
#include "unk/game-object.h"
#include "unk/ndphys.h"
#include "unk/anim-layer.h"
#include "unk/corelib-memory.h"
#include <math.h>
#include <string.h>


Unk_Vec4 sub_09379b0(Unk_CastJob*,int,int);
namespace Unk_Vehicle {
template<class T> inline T& at(void* p,int n) { return *(T*)((U8*)p+n); }
template<class R,class... A> inline R slot(void* p,int n,A... args) {
    return at<R(*)(void*,A...)>(*(void**)p,n)(p,args...);
}
inline Unk_CastJob* job(void* p,int n) { return (Unk_CastJob*)((U8*)p+n); }
inline void relocate(void*& ptr,I64 delta,uintptr_t lo,uintptr_t hi) {
    // Order hi, lo, NULL with pointer compares, as the original tests it [V 0x666b30].
    char* q=(char*)ptr;
    if (q<(char*)hi && q>=(char*)lo && q) ptr=q+delta;
}
inline __m128 forward(__m128 q) {
    auto x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    auto v=_mm_unpackhi_ps(_mm_unpackhi_ps(x*z+w*y,_mm_setzero_ps()-(x*x+y*y)),y*z-w*x);
    return v+v+_mm_setr_ps(0,0,1,0);
}
inline __m128 cycle(__m128 v) { return _mm_permute_ps(v,9); }
inline __m128 rotate(__m128 q,__m128 v) {
    auto cross=q*cycle(v)-v*cycle(q);
    auto c=cycle(cross);
    auto d=UnkV_Splat3(q)*c+cycle(q*cycle(c)-cycle(q*cross));
    return v+(d+d);
}
inline Unk_Vec4 point(const Locator& f,__m128 v) {
    return f.m_pos.m+rotate(f.m_rot.m,v);
}
inline void sphere(Unk_CastJob* j,int i,Unk_Vec4 a,Unk_Vec4 b,float radius,U32 mask) {
    sub_0937240(j,i,&a,&b);
    sub_09372b0(j,i,radius);
    Unk_ProcessHandle ignore={};
    sub_09373f0(j,i,mask,0,&ignore);
}
inline void begin(Unk_CastJob* j,int count) {
    sub_0936fc0(j,count,1,0,7,nullptr,0);
}
}

#include "unk/spline.h"
namespace Unk_Vehicle {
struct Nearest {
    Unk_CatmullRom* spline;
    Unk_Vec4 point;
    float squared,param;
};
inline float wrap(float x) {
    x=fmodf(x,360);
    return x<-180 ? x+360 : x>180 ? x-360 : x;
}
inline __m128 inverseRotate(__m128 q,__m128 v) {
    return rotate(_mm_xor_ps(q,_mm_setr_ps(0,0,0,-0.0f)),v);
}
}
// The call at 0x6653de passes the spline parameter in xmm0.
Unk_CatmullRomParam sub_0786e20(const Unk_CatmullRom*,float);
Unk_Vehicle::Nearest sub_0671010(const Unk_Vec4*,bool);

#ifdef UNK_HORSE_CONTROLLERS
// [I] Dependencies of the Horse movement and rider controllers.
extern U8 g_156feb0[],g_164a780[];
extern float g_1520678;
extern void* vt_014ca758[],*vt_014cadc8[],*vt_014edf70[],*vt_014caee0[],*vt_014caf78[],*vt_014cafd8[];
void* operator new(size_t);
inline void* operator new(size_t,void* p) { return p; }
bool sub_08359e0(void*,StringId32);
Unk_EntityDbValue* sub_079ea80(const Unk_EntityDbTable*,StringId32);
StringId32 sub_079eba0(const Unk_EntityDbValue*,const StringId32*);
void sub_0bee180(Unk_NdGameObject*);
bool sub_07e65a0(NdGameObject*,U32,U64);
U32 sub_07e1a90(NdGameObject*);
I16 sub_09c78a0(void*,StringId32);
void* sub_09f9630(void*);
void sub_09f7830(Unk_AnimDataSub28*,int,const Unk_Vec4*);
void sub_09e6720(Unk_AnimStateLayer*,const Locator*,Locator*,float);
U32 sub_09f8fa0(void*, U32);
void sub_09f8b50(void*, U32, const Unk_AnimStateLayerParams*);
U32 sub_09f9160(void*, U32);
void* sub_07e05f0(Process*);
Clock* sub_0a74fc0();
bool sub_0bebb00(const Unk_TypeRecord*,U32);
void sub_07612c0(Unk_Event*,Unk_SsAnimateController*);
const void* sub_0a0c330(const void*,U32);
void sub_01d0bb0(U32,const Unk_Vec4*,Process*,I32,float);
Process* sub_049c950(Process*);
struct Composite939;
void sub_091e0a0(Composite939*,U64);
void sub_07ada70(void*) __asm__("_ZN17NdInteractControlC2Ev");
void sub_075d510(void*,Process*,U32) __asm__("_ZN9SsAnimateC2EP7Processj");
extern void* vt_014caf98[];
void* sub_0becb50(const Unk_BoxedValue*);
extern U8 g_15f5110[],g_15dee08[];
#endif
