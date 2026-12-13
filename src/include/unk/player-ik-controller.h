#pragma once
#include "unk/move-leg-ik-new.h"
#include "unk/ndphys.h"
#include "unk/msg.h"
#include <float.h>

void* operator new(size_t,void*);
extern U8 g_15206d0, g_15206d1;
void sub_0964c60(Unk_14e9008*);
void sub_07bb040(Unk_LegRaycaster*);
void sub_07bb1f0(Unk_LegRaycaster*);
void sub_07bb580(Unk_LegRaycaster*);
void sub_07bb740(Unk_LegRaycaster*, const Unk_Vec4*, const Unk_Vec4*);
void sub_07bb8b0(Unk_LegRaycaster*, bool);
void sub_07bc360(Unk_LegRaycaster*, Character*, bool);
void sub_07ef350(Unk_14e36d0*);

// These classes are private to the solver and raycaster TUs. Bind the
// existing member functions with explicit receivers for their byte arrays.
void setRayCharacter(Unk_LegRaycaster*, Process*) __asm__("_ZN16Unk_LegRaycaster12SetCharacterEP7Process");
extern void* vt_14e8ea0[] __asm__("_ZTV13ScriptedLegIk");
void sub_095f530(void*, void*, Unk_LegIkChain*, Unk_ArmIkChain*)
    __asm__("_ZN13ScriptedLegIk9InitLegIkEPvP14Unk_LegIkChainP14Unk_ArmIkChain");
void sub_095f560(void*, ptrdiff_t, uintptr_t, uintptr_t)
    __asm__("_ZN13ScriptedLegIk8RelocateElmm");
extern void* vt_14e9140[] __asm__("_ZTV17ScriptedMoveLegIk");
void sub_0965f50(void*, void*, Unk_LegIkChain*, Unk_ArmIkChain*)
    __asm__("_ZN17ScriptedMoveLegIk9InitLegIkEPvP14Unk_LegIkChainP14Unk_ArmIkChain");
void sub_0965f80(void*, ptrdiff_t, uintptr_t, uintptr_t)
    __asm__("_ZN17ScriptedMoveLegIk8RelocateElmm");
extern void* vt_14e91f8[] __asm__("_ZTV11GlobeHandIk");
void sub_0966620(void*, void*, Unk_LegIkChain*, Unk_ArmIkChain*)
    __asm__("_ZN11GlobeHandIk9InitLegIkEPvP14Unk_LegIkChainP14Unk_ArmIkChain");
void sub_0966650(void*, ptrdiff_t, uintptr_t, uintptr_t)
    __asm__("_ZN11GlobeHandIk8RelocateElmm");

namespace PlayerIkDetail {
template<class T> inline T& at(void* p, ptrdiff_t offset) {
    return *reinterpret_cast<T*>(static_cast<U8*>(p)+offset);
}
template<class T> inline void fix(T*& p, ptrdiff_t delta, uintptr_t lo, uintptr_t hi) {
    auto addr = reinterpret_cast<uintptr_t>(p);
    if (p && addr>=lo && addr<hi) p = reinterpret_cast<T*>(addr+delta);
}
// ILegIk slots 4, 6, 7 and 17 have argument-less declarations in
// leg-ik.h. Use the extra arguments observed at these indirect calls.
template<class R, class T, class... A> inline R slot(T* p, unsigned offset, A... args) {
    using Fn = R(*)(T*,A...);
    return at<Fn*>(p,0)[offset/8](p,args...);
}
inline ILegIk* solver(void* data) { return reinterpret_cast<ILegIk*>(data); }
inline float scale(Unk_14e36d0* self) {
    return self->m_pCurrent->vf_48(reinterpret_cast<Unk_LegIkScaleSource*>(self));
}
inline void change(Unk_14e36d0* self, ILegIk* next) {
    float blend = 0;
    if (self->m_pCurrent) {
        blend = scale(self);
        slot<void>(self->m_pCurrent,0x38,self->m_pCharacter);
    }
    self->m_pCurrent = next;
    slot<void>(next,0x20,self->m_pCharacter);
    self->m_pCurrent->sub_095ffc0(blend);
}
inline float approach(float value, float target, float step) {
    float diff = target-value;
    if (diff>step) diff=step;
    if (diff< -step) diff= -step;
    return value+diff;
}
inline float magnitude(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v,v))); }
inline bool finiteVec(__m128 v, int mask) {
    auto exponent = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v,exponent),exponent)) & mask);
}
}
