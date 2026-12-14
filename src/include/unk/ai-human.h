// Game AI human characters, TUs 160, 162-175. Shared offset views for
// Npc and Human until the complete Npc hierarchy is available.
#pragma once
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/game-ai.h"
#include "unk/corelib-memory.h"
#include "unk/save.h"
#include "unk/simd-vec.h"

void sub_012e080(Unk_Npc*);
void sub_012e0c0(Unk_Npc*);
I32 sub_012e200(Unk_Npc*,Unk_ProcessSpawnInfo*);
void sub_0130d00(Unk_Npc*,Unk_Event*);
void sub_012f8b0(Unk_Npc*,void*);
void sub_0131a00(Unk_ProcessStateObj*);
U32 sub_00be8d0(Unk_Npc*);
void sub_0414650(void*,U32);
const void* LookupPointer(U32);
extern U8 g_156cba1,g_156cba0;
namespace HumanAI {
template<class T> inline T& at(void* p,int offset) { return *(T*)((U8*)p+offset); }
template<class R,class... Args> inline R slot(void* p,int offset,Args... args) {
    return ((R(*)(void*,Args...))(*(void***)p)[offset/8])(p,args...);
}
inline void name(Unk_Npc* n,const char* text,U32 id)
{
    if (!g_156cba1 || !g_156cba0) {
        sub_0a6ef30((Process*)n,text);
        sub_0a802f0((Process*)n,id);
    }
}
inline void configure(Unk_Npc* n,U32 id,bool reset=false)
{
    if (void* p=slot<void*>(at<void*>(n,0x610),0x40)) {
        slot<void>(p,0x140,id);
        slot<void>(p,0x150);
        if (reset) slot<void>(p,0x100,0);
    }
}
inline void event(Unk_Npc* n,Unk_Event* ev)
{
    if (at<U32>(ev,0)==0x993613bc) {
        // Original also copies eleven indeterminate bytes into response padding.
        at<U8>(ev,0x18)=1;
        at<U32>(ev,0x24)=1;
    } else sub_0130d00(n,ev);
}
}
