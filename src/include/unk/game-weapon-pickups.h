// Game pickup objects (TUs 660, 667) and common game weapon event helpers.
// Reconstruction by gp5. [V] observed offsets, [I] inferred argument types.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"
#include "unk/ndlib-util.h"
#include "unk/text.h"
#include "unk/state-script.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/game-weapon.h"
#include "unk/game-interactable.h"
#include "unk/ndphys.h"
#include "unk/anim-layer.h"

inline void* operator new(size_t,void* p) noexcept { return p; }
void* operator new(size_t);
void* operator new[](size_t);
void sub_09f8750(void*,U32);
void sub_0becb40(void**,void*);
Process* sub_049c950(Process*);
void* sub_0bc4c30(U32);
U32 sub_06c0f30(const void*);
extern Unk_TypeRecord g_160f4f8;
extern Unk_StateRecord g_160f590,g_160f5b0,g_160f5d0;
extern U32 g_160f4f0,g_160f588;

namespace Unk_Pickup {
using V=Unk_Vec4;
template<typename T> inline T& at(const void* p,int n=0) { return *(T*)((U8*)p+n); }
template<typename R,class...A> inline R slot(void* p,int n,A... args) {
    return at<R(*)(void*,A...)>(at<void*>(p),n)(p,args...);
}
inline Process* resolve(const void* p,int n) {
    auto& h=at<Unk_ProcessHandle>(p,n);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
inline void assign(Unk_ProcessHandle& h,Process* obj) {
    h.m_pRec=obj ? obj->m_pHandle : nullptr;
    h.m_id=obj ? obj->field_8c : 0;
}
inline I32 ticks(Process* p) { return at<I32>(at<void*>(p,0xb0),0x10); }
inline float speed(RigidBody* b) {
    auto v=sub_0909b20(b).m;
    return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0];
}
inline __m128 axisZ() { return _mm_setr_ps(0,0,1,0); }
inline __m128 unit(__m128 v,__m128 fallback=_mm_setzero_ps()) {
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);
}
inline void relocate(void*& ptr,I64 d,uintptr_t lo,uintptr_t hi) {
    if (ptr && (uintptr_t)ptr>=lo && (uintptr_t)ptr<hi) ptr=(U8*)ptr+d;
}
}
