#pragma once
#include "unk/assert.h"
#include "unk/ailib.h"
#include "unk/text.h"
#include "unk/ndphys.h"
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/msg.h"

extern U8 g_1520754[];
struct Unk_NavCharacter;
Unk_NavControl* sub_08693c0(const Unk_NavCharacter*);
void openCastPost(Unk_CastJob*,U32,U32,U32,U32,void*,int) asm("_ZN13Unk_958RayJob4OpenEjjjjPvi");

namespace PostUtil {
using V=Unk_Vec4;
template<class T> inline T& at(const void* p,I32 off) {
    return *(T*)((U8*)p+off);
}
template<class R,class... Args> inline R slot(const void* p,I32 off,Args... args) {
    return ((R(*)(const void*,Args...))at<void**>(p,0)[off/8])(p,args...);
}
inline bool selected(Process* actor,I32 flag) {
    if(!g_15761d0[flag]) return false;
    auto selection=sub_0a73e90();
    if(!actor) return false;
    auto rec=at<Unk_ProcessHandleRec*>(actor,0x78);
    U32 id=at<U32>(actor,0x8c);
    if(!rec || !id) return false;
    auto p=at<Process*>(rec,8);
    if(!p || at<U32>(p,0x8c)!=id) return false;
    auto snap=at<ProcessSnapshot*>(p,0x80);
    if(!snap || !sub_0a73a90(snap)) return false;
    auto type=sub_0a73930();
    snap=at<ProcessSnapshot*>(p,0x80);
    return snap && Unk_TypeRecordIsA(at<void*>(snap,8),type) && selection->sub_0bead10(at<U32>(snap,0x20));
}
inline bool finite(V v) {
    return __builtin_isfinite(v.m[0]) && __builtin_isfinite(v.m[1]) && __builtin_isfinite(v.m[2]);
}
inline V local(const Locator& parent,V pos) {
    return UnkQ_InvRotate(parent.m_rot.m,pos.m-parent.m_pos.m);
}
inline Character* owner(const Unk_AiProcessHandle& h) {
    return (Character*)Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
}
}
