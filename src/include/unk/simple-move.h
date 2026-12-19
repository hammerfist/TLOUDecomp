// SimpleNpc locomotion, TU 114. The FSM owner class is private to TU 186.
// These declarations refer to its original method names without defining
// a second copy of the class here.
#pragma once
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/ndlib-util.h"
#include "unk/behavior.h"
#include "unk/facts.h"
#include "unk/state-script.h"
#include "unk/assert.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

inline void* operator new(size_t,void* p) noexcept {return p;}
extern void* vt_1480680[],*vt_1480608[],*vt_14806f8[],*vt_1480750[],*vt_14807a8[],*vt_1480800[],*vt_1480858[];
float sub_1085fb0(float,I32,I32);
U32 sub_00f09d0(Character*);
bool sub_00f2d90(Character*);
bool sub_00f0370(Character*,const Unk_AiFrame*);
void* sub_09fa7c0(void*);
void* sub_09fa7a0(void*);
void* sub_09f9630(void*);
float sub_0c6f700();
U32 sub_0c6f800();

namespace SimpleMove {
using V=Unk_Vec4;
using State=Unk_BehaviorFsmState;
using Desc=Unk_FsmStateDesc;
struct Polar {float heading,speed;};
template<class T> inline T& at(void* p,int off) {return *(T*)((U8*)p+off);}
template<class R,class... Args> inline R slot(void* p,int offset,Args... args) {
    return ((R(*)(void*,Args...))(*(void***)p)[offset/8])(p,args...);
}
inline float length(__m128 v) {
    auto sq=UnkV_Dot3(v,v);
    return sq[0]>=__FLT_MIN__?(sq*UnkV_RsqrtNR(sq))[0]:0;
}
inline __m128 norm(__m128 v) {return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());}
// Quaternion Z basis in vector form (lane splats, squares, two unpacks), as 0xed970 computes it.
inline __m128 forward(__m128 q) {
    __m128 x=UnkV_Splat0(q),y=UnkV_Splat1(q),z=UnkV_Splat2(q),w=UnkV_Splat3(q);
    __m128 squares=_mm_mul_ps(q,q);
    __m128 xz=_mm_add_ps(_mm_mul_ps(x,z),_mm_mul_ps(w,y));
    __m128 yz=_mm_sub_ps(_mm_mul_ps(y,z),_mm_mul_ps(w,x));
    __m128 zz=_mm_sub_ps(_mm_setzero_ps(),_mm_add_ps(UnkV_Splat0(squares),UnkV_Splat1(squares)));
    __m128 axis=_mm_unpackhi_ps(_mm_unpackhi_ps(xz,zz),yz);
    return _mm_add_ps(_mm_add_ps(axis,axis),_mm_setr_ps(0,0,1,0));
}
inline AnimAction& action(void* p) {return at<AnimAction>(p,0xb0);}
inline Unk_Fsm_14f2948& machine(void* p) {return at<Unk_Fsm_14f2948>(p,8);}
inline U32 stateId(void* p) {
    auto current=machine(p).m_pState;
    return current?at<U32>((void*)current->field_10,0x10):0;
}
void init(void*,Character*) __asm__("_ZN20Unk_FsmOwner_1492a284InitEP18Unk_FsmOwnerTarget");
void clear(void*) __asm__("_ZN20Unk_FsmOwner_1492a2810ClearOwnerEv");
void reset(void*) __asm__("_ZN20Unk_FsmOwner_1492a285vf_20Ev");
void stop(void*) __asm__("_ZN20Unk_FsmOwner_1492a285vf_28Ev");
void relocate(void*,intptr_t,uintptr_t,uintptr_t) __asm__("_ZN20Unk_FsmOwner_1492a288RelocateElmm");
void update(void*) __asm__("_ZN20Unk_FsmOwner_1492a2811UpdateStateEv");
void update2(void*) __asm__("_ZN20Unk_FsmOwner_1492a2812UpdateState2Ev");
Character* owner(void*) __asm__("_ZNK20Unk_FsmOwner_1492a288GetOwnerEv");
Clock* clockOf(void*) __asm__("_ZNK20Unk_FsmOwner_1492a2811sub_016bea0Ev");
void destroy(void*) __asm__("_ZN20Unk_FsmOwner_1492a28D1Ev");
inline void* control(void* p) {return sub_07dcc00((NdGameObject*)owner(p));}
}
