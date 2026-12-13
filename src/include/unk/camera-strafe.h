// TU 338 camera-strafe.cpp. Inferred private camera layouts, gp1.
#pragma once
#include "unk/camera.h"
#include "unk/game-player.h"
#include "unk/ndphys.h"
#include "unk/render.h"
#include "unk/region.h"
#include "unk/ndlib-util.h"
#include "unk/gamelib-script.h"
#include "unk/assert.h"
#include "unk/ndlib-io.h"
#include <math.h>
#include <string.h>
#include <float.h>

void* operator new(size_t size);
inline void* operator new(size_t,void* p) noexcept { return p; }
// The slot at 0x220 writes to an additional output argument. Retain the actual
// table instead of overriding CameraControl's provisional no-argument signature.
extern void* vt_149c658[];
void sub_07426b0(CameraControl*) __asm__("_ZN13CameraControlC2Ev");
Character* GetPlayer(I32);
Process* sub_049c950(Process*);
Locator sub_04a08f0(Character*);
extern U8 g_1589d80[];
void sub_02f01a0(void*);
void sub_02f0b50(void*,bool,bool,bool);
void sub_0754e50(void*);
void sub_029a8d0(void*);
void sub_029af80(void*);
namespace Unk_Strafe {
using V=Unk_Vec4;
using Vec=__m128;
template<class T> inline T& at(const void* p,I64 offset=0) { return *(T*)((U8*)p+offset); }
inline float& scalar(const void* p,I64 offset=0) { return at<float>(p,offset); }
inline Vec& value(const void* p,I64 offset=0) { return at<V>(p,offset).m; }
inline U8* ptr(const void* p,I64 offset=0) { return (U8*)p+offset; }
inline U8*& ref(const void* p,I64 offset=0) { return at<U8*>(p,offset); }
inline U32& word(const void* p,I64 offset=0) { return at<U32>(p,offset); }
inline I32& indexAt(const void* p,I64 offset=0) { return at<I32>(p,offset); }
inline U8& flag(const void* p,I64 offset=0) { return at<U8>(p,offset); }
template<class R,class...A> inline R slot(void* p,int offset,A... args) {
    return at<R(*)(void*,A...)>(ref(p),offset)(p,args...);
}
inline Process* resolve(const void* p,int offset=0) {
    auto& h=at<Unk_ProcessHandle>(p,offset);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
inline void assign(void* p,int offset,Process* obj) {
    auto& h=at<Unk_ProcessHandle>(p,offset);
    h.m_pRec=obj ? obj->m_pHandle : nullptr;
    h.m_id=obj ? obj->field_8c : 0;
}
inline Vec splat(float f) { return _mm_set1_ps(f); }
inline Vec zero() { return _mm_setzero_ps(); }
inline Vec axisZ() { return _mm_setr_ps(0,0,1,0); }
inline Vec axisY() { return _mm_setr_ps(0,1,0,0); }
inline Vec axisX() { return _mm_setr_ps(1,0,0,0); }
inline Vec identity() { return _mm_setr_ps(0,0,0,1); }
inline Vec norm(Vec d,Vec fallback=zero()) { return UnkV_NormalizeOr(d,UnkV_Dot3(d,d),fallback); }
inline Vec length3(Vec d) { return UnkV_SafeSqrt(UnkV_Dot3(d,d)); }
inline Vec clamp(Vec x) { return _mm_min_ps(_mm_max_ps(x,zero()),splat(1)); }
inline float limited(float t) { return clamp(splat(t))[0]; }
inline Vec lerp(Vec a,Vec b,float t) { return a+(b-a)*splat(t); }
inline Vec horizontal(Vec a) { return _mm_blend_ps(a,zero(),2); }
inline I32 tick() { return indexAt(g_156a480,0x1c0); }
inline float deltaTime() { return scalar(g_156a480,0x1c8); }
inline Vec safe(void* p) { return value(p,0x1c00)+value(p,0x1c10); }
inline Vec world(void* p,int offset=0xd0) { return at<BoundFrame>(p,offset).GetLocatorWs().m_pos.m; }
inline V curve(void* p,float t) { return at<Unk_Camera8440>(p,0x220).sub_0754a00(t); }
inline U8* control(void* p) { return p ? (U8*)((NdLocatableObject*)p)->sub_07cdfc0() : nullptr; }
}
#include "unk/anim-layer.h"
void sub_0753990(void*,EntitySpawner*);
void* sub_0bc4c30(U32);
Unk_Vec4 sub_0754c20(void*,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,float);
namespace Unk_Strafe {
struct ProbeFilter { U64 mask,flags; Unk_ProcessHandle handle; U64 extra; };
inline U8* activeControl(void* p) {
    auto* c=control(p);
    return c && flag(c,0x147)&2 ? c : nullptr;
}
}
extern U32 g_158a9a4[];
void* sub_0bc4cb0(U32,bool);
void sub_02f40b0(void*,Unk_Vec4*);
void sub_0298470(void*,const Locator*,void*,void*);
void* sub_07e05f0(Process*);
Unk_Vec4 sub_0754de0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
namespace Unk_Strafe {
inline bool finite3(Vec v) {
    Vec mask=splat(__builtin_inff());
    return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,mask),mask))&7);
}
inline float maximum(float a,float b) { return a>b ? a : b; }
inline float minimum(float a,float b) { return a<b ? a : b; }
inline Vec rotation(Vec axis,float angle) {
    Vec q=_mm_blend_ps(splat(_FSin(angle*0.5f,1)),axis*splat(_FSin(angle*0.5f,0)),7);
    return q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
}
inline void probe(void* probes,int i,Vec pos,Vec dir,float r) {
    auto* p=ptr(probes,i*0x90);
    value(p)=pos;
    value(p,0x10)=dir;
    scalar(p,0x20)=r;
}
}
#include <stdio.h>
extern char g_158a7b0[];
namespace Unk_Strafe {
inline float wrap(float x) {
    float a=fmodf(x,360);
    return a<-180 ? a+360 : a>180 ? a-360 : a;
}
inline float yaw(Vec v) { return wrap(atan2f(v[0],v[2])*57.29578f); }
inline Vec heading(float degrees) {
    float t=degrees*0.017453292f;
    return _mm_setr_ps(_FSin(t,0),0,_FSin(t,1),0);
}
inline float damping(float t) { return 1/(1+t+t*(t*0.48f)+t*(t*(t*0.235f))); }
inline float stepSpring(float d,float& velocity,float dt,float rate) {
    float k=damping(rate*dt),step=(velocity+d*rate)*dt;
    velocity=k*(velocity-step*rate);
    return k*(d+step);
}
}

bool sub_0659b40(Unk_Vec4*);
extern U8 g_158a680;
void* sub_074df10(Unk_CameraManager*,U32);
float sub_028fd30(void*,bool,float,float,float);
float GetProcessDeltaTime();
struct Unk_GameHud;
class ProcessWeaponBase;
extern U8* const g_1512a10;
void sub_0610e40(Unk_GameHud*,float,float);
void sub_029bf40(I32,bool,bool,ProcessWeaponBase*,float);
void* sub_05d5620(Process*);

extern U8 g_151a428;
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
Unk_Vec4 sub_049fbf0(Process*,const Unk_Vec4&);
namespace Unk_Strafe {
inline Vec flat(Vec d) { return norm(_mm_blend_ps(d,zero(),10)); }
inline Vec yawRotation(Vec q) {
    q=_mm_blend_ps(zero(),q,10);
    Vec d=UnkV_Dot4(q,q);
    return d[0]>1.e-30f ? q*UnkV_RsqrtNR(d) : identity();
}
inline Vec cross(Vec a,Vec b) { return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9); }
inline Vec between(Vec a,Vec b) {
    float dot=UnkV_Dot3(a,b)[0];
    if (!(dot<0.999999f)) return identity();
    Vec axis=cross(a,b);
    float length=length3(axis)[0];
    if (length<=0.00001f) return dot<0 ? axisY() : identity();
    float sinHalf=sqrtf(maximum(0,0.5f-0.5f*dot));
    float cosHalf=sqrtf(maximum(0,0.5f+0.5f*dot));
    return _mm_blend_ps(axis*splat(sinHalf/length),splat(cosHalf),8);
}
}
namespace Unk_Strafe {
struct CurveTarget { void* camera; V point; };
inline bool differentSign(float a,float b) { return (a<0)!=(b<0) || (a==0)!=(b==0); }
}
bool sub_02f3f80(void*,Unk_Vec4*);
namespace Unk_Strafe {
inline float directedSpring(float x,float target,void* state,float dt,float rate,bool positive) {
    I16 sign=positive ? 1 : -1;
    if (at<I16>(state,4)!=sign) scalar(state)=0;
    at<I16>(state,4)=at<I16>(state,6);
    at<I16>(state,6)=sign;
    return target+stepSpring(x-target,scalar(state),dt,rate);
}
}
#include "unk/game-interactable.h"
#include "unk/gamelib-player.h"
float sub_0753620(const void*,U32);
float sub_0753650(const void*,U32);
float sub_0754610(void*,float,float);
void sub_02f01b0(void*,float);
void sub_02f01d0(void*,void*,float,float,float);
void sub_02f0200(void*,void*,float);
extern float g_158a684;
Unk_Vec4 sub_0bf7c90(Unk_Vec4*,const Unk_Vec4&,const Unk_Vec4&,float,float);
void sub_0753e70(void*,void*,void*);
extern void* const g_1512b40;
extern const Unk_CameraConfig* const g_1512d20;
extern const Unk_CameraConfig* const g_1512d58;
