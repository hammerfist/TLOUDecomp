#pragma once
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/bound-frame.h"
#include "unk/sce-net.h"
#include "unk/anim-layer.h"
#include "unk/sfx-process.h"

// Slot +0x20 in sce-net.h omits the second argument. TU 1406 passes
// the controller object in RSI. Keep the existing vtable symbol.
void sub_0c058c0(Unk_NetSimpleSnapshot*,NdGameObject*)
    __asm__("_ZN21Unk_NetSimpleSnapshot5vf_20Ev");
namespace Unk_SnapshotUpdate {
inline __m128 permute(__m128 v) { return _mm_permute_ps(v,9); }
inline __m128 relative(const Locator& parent,const float* point) {
    auto offset=_mm_loadu_ps(point)-parent.m_pos.m;
    auto q=parent.m_rot.m;
    auto cross=offset*permute(q)-q*permute(offset);
    auto projected=permute(cross);
    auto correction=UnkV_Splat3(q)*projected+
        permute(permute(q*cross)-q*permute(projected));
    return offset+(correction+correction);
}
inline NdGameObject* resolve(const Unk_ProcessHandle& h) {
    return (NdGameObject*)Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
inline Unk_ProcessHandle handle(Process* p) {
    return {p?p->m_pHandle:nullptr,p?p->field_8c:0,0};
}
inline void notify(Unk_ProcessHandle h,U32 id,Unk_BoxedValue* args) {
    Unk_BoxedValue result;
    sub_0a71ca0(&result,nullptr,0,id,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
}
}
