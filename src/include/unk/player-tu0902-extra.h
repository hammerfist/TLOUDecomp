#pragma once

#include "unk/nav.h"
#include "unk/text.h"
#include "unk/ai-controller.h"
#include "unk/corelib-memory.h"
#include <float.h>
#include <string.h>

namespace ControlDetail {
template<class T> inline T& at(void* p, ptrdiff_t offset) {
    return *reinterpret_cast<T*>(static_cast<U8*>(p)+offset);
}
template<class R, class... A> inline R callNav(Process* p, unsigned slot, A... args) {
    using Fn = R(*)(Process*,A...);
    return at<Fn*>(p,0)[slot/8](p,args...);
}
inline U32 floatBits(float v) {
    U32 bits;
    memcpy(&bits,&v,4);
    return bits;
}
inline U16 half(float v) {
    auto u = floatBits(v);
    unsigned exp = (u>>23)&255;
    U16 magnitude = exp<=112 ? 0 : exp>142 ? 0x7c00 : ((u>>13)+0x4000)&0x7fff;
    return ((u>>16)&0x8000)|magnitude;
}
inline U32 liveId(Unk_ProcessHandleRec* rec, U32 id) {
    return rec && id && rec->m_pProcess && rec->m_pProcess->field_8c==id ? id : 0;
}
inline bool selected(StringIdSelection* selection, Process* p) {
    if (!p || !liveId(p->m_pHandle,p->field_8c)) return false;
    auto* snapshot = static_cast<ProcessSnapshot*>(p->m_pHandle->m_pProcess->field_80);
    return snapshot && sub_0a73a90(snapshot) && sub_0a73940(snapshot) && selection->sub_0bead10(snapshot->field_20);
}
}
void sub_089e6d0(Unk_NavControl* control, const Unk_Vec4* pos, Unk_NavCharacter* character);
Unk_089faf0 sub_089faf0(const Unk_NavControl* ctrl, const Locator& parentSpace, Process* character, const Unk_Vec4& pos, const Unk_Vec4& pos2, NavPolyHandle poly, NavPolyHandle poly2);
Unk_PathFindResults* sub_089fd80(Unk_NavControl* ctrl, const Locator& parentSpace, Process* character, const Unk_Vec4& pos, const Unk_Vec4& goal, Unk_NavId poly, Unk_NavId end, U32 mask, const char* file, U32 line, const char* func, U32 index);
bool sub_089ffa0(Unk_NavControl* ctrl, const Locator& parentSpace, Process* character, const Unk_Vec4& pos, const Unk_Vec4& goal, Unk_NavId poly, Unk_NavId end, Unk_PathFindResults* out);
