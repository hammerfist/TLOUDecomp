// TU423. Character tables and appearance selection used by the network lobby.
#pragma once
#include "unk/game-net.h"
#include "unk/game-player.h"
#include "unk/startup.h"
#include "unk/script.h"
#include "unk/assert.h"
#include "unk/level.h"
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
extern I32 g_1590210;
extern U32 g_15d38bc;
U32 sub_0c6f800();
U32 sub_09d1470(U32);
bool sub_07a0260(const Unk_LevelMgr*,U32);
int PrefetchFile(Unk_Prefetcher*,const char*,int,U8,bool);
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);

namespace Unk_Custom {
template<class T> inline T& at(const void* p,I64 offset)
{
    return *(T*)((U8*)p+offset);
}
template<class F> inline F vslot(void* p,int offset)
{
    return at<F>(at<void*>(p,0),offset);
}
struct Entry {
    U32 id,unlock;
    I32 team;
    U32 pad0c;
    const Unk_DcList<U32>* groups[5];
    U8 pad38[24];
    Unk_CustomPartMesh skeleton;
    U8 pad60[16];
};
static_assert(sizeof(Entry)==0x70,"type stride");
static_assert(sizeof(Unk_CustomPart)==0x50,"part stride");
using Parts=Unk_DcList<Unk_CustomPart>;
using Types=Unk_DcList<Entry>;
struct Desc {
    U8 index[8];
    U32 tint[8];
};
inline const Types* types()
{
    return (const Types*)LookupPointerOrDefault(0xbd3bb3b9,nullptr);
}
inline const Entry& entry(I32 type) { return types()->m_items[type]; }
inline const Parts* parts(U32 id) { return (const Parts*)LookupPointer(id); }
inline void* save(I32 screen=0)
{
    return sub_03a6f50((U8*)g_15c1f80+screen*0xf170LL);
}
inline I32 teamId() { return at<I32>(save(),0x1adc); }
inline PlayerBase* actor(void* p)
{
    return (PlayerBase*)Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0x22f0),at<U32>(p,0x22f8));
}
}
