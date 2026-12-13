#pragma once
// Shared inferred field and virtual access for game/interactable. Offsets in bytes.
// The callers supply the concrete types seen at each instruction. Owner gp2.
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/assert.h"
namespace Unk_Interaction {
using V=__m128;
template<class T> inline T& at(const void* p,I64 offset=0)
{
    return *(T*)((U8*)p+offset);
}
inline void* ptr(const void* p,I64 offset) { return at<void*>(p,offset); }
template<class R,class...A> inline R slot(const void* p,int offset,A... args)
{
    return at<R(*)(const void*,A...)>(ptr(p,0),offset)(p,args...);
}
inline Process* valid(const void* base,int offset)
{
    auto& h=at<Unk_ProcessHandle>(base,offset);
    auto* p=h.m_pRec && h.m_id ? h.m_pRec->m_pProcess : nullptr;
    return p && p->field_8c==h.m_id ? p : nullptr;
}
inline Process* resolve(const void* base,int offset)
{
    auto& h=at<Unk_ProcessHandle>(base,offset);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
}
