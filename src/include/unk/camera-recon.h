#pragma once
// Camera reconstruction helpers. Offsets and roles inferred from the indicated TUs.
#include "unk/camera.h"
#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/ndlib-io.h"
#include <math.h>
#include <string.h>

namespace Unk_Cam {
template<typename T> inline T& at(void* p,int offset) { return *(T*)((U8*)p+offset); }
template<typename T> inline const T& at(const void* p,int offset) { return *(const T*)((const U8*)p+offset); }
inline float& fl(void* p,int off) { return at<float>(p,off); }
inline float fl(const void* p,int off) { return at<float>(p,off); }
inline float clamp(float x,float low=0,float high=1) { return x>low ? x<high ? x : high : low; }
inline U8* game() { return (U8*)g_1524a70.field_00; }
inline float vertical(float x,float y) {
    float z=clamp((fabsf(x)-0.3f)/0.3f)*0.3f;
    float sign=y<0?-1.0f:y==0?0.0f:1.0f;
    return sign*clamp((fabsf(y)-z)/(1.0f-z));
}
}
bool sub_07bd8a0();
void sub_07534c0(void*,Unk_Joypad*);
float sub_0753620(const void*,U32);
float sub_0753650(const void*,U32);
float sub_0753680(const void*);
float sub_0753690(const void*);
float sub_07536a0(const void*,U32);
float sub_0753770(const void*);
void* sub_0753810(void*,const void*,const void*,float);

namespace Unk_Cam {
inline __m128 X() { return _mm_setr_ps(1,0,0,0); }
inline __m128 Y() { return _mm_setr_ps(0,1,0,0); }
inline __m128 Z() { return _mm_setr_ps(0,0,1,0); }
inline __m128 W() { return _mm_setr_ps(0,0,0,1); }
inline __m128 norm4(__m128 v) { return v*UnkV_RsqrtNR(UnkV_Dot4(v,v)); }
inline __m128 halfAngle(__m128 axis,float h) {
    auto xyz=axis*_mm_set1_ps(_FSin(h,0));
    return norm4(_mm_blend_ps(_mm_set1_ps(_FSin(h,1)),xyz,7));
}
struct Spring {
    float x,change,speed;
    Unk_Vec2f dir;
    float velocity;
};
struct Springs {
    Spring items[16];
    int count;
    float limit,peak;
    Unk_Vec2f delta,pos;
};
static_assert(sizeof(Springs)==sizeof(Unk_1639e60),"camera spring layout");
inline float length2(Unk_Vec2f v) { return sqrtf(v.x*v.x+v.y*v.y); }
}
float sub_0738e40(const Unk_1639e60*);

#include "unk/level.h"
#include "unk/script.h"
#include "unk/ndlib-util.h"

void* operator new(size_t size);
void operator delete(void*) noexcept;
inline void* operator new(size_t,void* p) noexcept { return p; }
Process* sub_07eaa10(StringId32);
void sub_0749f00(Unk_CameraManager*);
Process* sub_0749f90(Unk_CameraManager*);
namespace Unk_Cam {
inline Process* resolve(const Unk_ProcessHandle& h) {
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
inline void assign(Unk_ProcessHandle& h,Process* p) {
    h.m_pRec=p?p->m_pHandle:nullptr;
    h.m_id=p?p->field_8c:0;
}
inline Unk_Vec4 targetPoint(Process* p) {
    return at<Unk_Vec4(*)(Process*,U32)>(*(void**)p,0x258)(p,0xb7483642);
}
inline RigidBody* getBody(Process* p) {
    return p?at<RigidBody*(*)(Process*,int)>(*(void**)p,0x418)(p,0):nullptr;
}
inline __m128 norm3(__m128 v,__m128 fallback) {
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);
}
inline __m128& vec(void* p,int offset) { return at<__m128>(p,offset); }
inline __m128 vec(const void* p,int offset) { return at<__m128>(p,offset); }
inline const void* dc(U32 id) {
    const char* file=".\\gamelib/camera/camera-control.h";
    RECON_ASSERT(id,"dcSettingsId != INVALID_STRING_ID && \"A camera must always have some kind of valid DC settings id! Make a default if you don't have one.\"",file,"ReadSettingsFromDcAndSpawner",0x89);
    const void* settings=LookupPointer(id);
    RECON_ASSERT(settings,"pSettings",file,"ReadSettingsFromDcAndSpawner",0x8b);
    return settings;
}
}
