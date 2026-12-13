// Network statistic records. The field types and roles are inferred from the
// stride arithmetic, bitstream access widths and lookup sites in game/net.
#pragma once
#include "unk/game-net.h"
#include "unk/startup.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"
#include <string.h>
#include <math.h>

extern U8 g_15c3840[0xd4];
extern U8 g_15c3914[0x24c];
extern I32 g_15c3838;
extern float g_15c383c;
const void* LookupPointer(U32);
const void* LookupPointerOrDefault(U32,const void*);
const void* sub_03ff1a0();
const void* sub_03ff280();
void sub_03cbfd0(void*);
void sub_03c96f0(void*);
void sub_03c9ae0(void*);
void sub_03d0ca0(void*);

namespace Unk_Stats {
struct Table { I32 count; U8* entries; };
template<class T> inline T& at(void* p,I64 offset)
{
    return *(T*)((U8*)p+offset);
}
inline U8* row(void* list,I64 i) { return (U8*)list+0x5e8+i*0xd4; }
inline U8* score(void* list,I64 i) { return (U8*)list+0xc88+i*0x24c; }
inline U8* team(void* list,I64 i) { return (U8*)list+0x1ee8+i*0x24c; }
inline U8* total(void* list,I64 i) { return (U8*)list+0x2380+i*0x24c; }
inline void log()
{
    sub_0c84ff0(0x16,1);
    sub_0c84ff0(0x16,0);
}
inline float now()
{
    U64 elapsed=__builtin_ia32_rdtsc()-g_1b76778;
    U64 freq=g_153d958;
    return (float)(elapsed/freq)+(float)(elapsed%freq)/(float)freq;
}
inline I32 mode(I32 i)
{
    return i==-1 ? at<I32>(g_15d5d40,0x578c) : i;
}
}

#include "unk/render.h"
class Unk_GameHud;
void sub_06106a0(Unk_GameHud*, const Unk_HudPrioRec*);
extern U8 g_15d1a00[];
I32 sub_03e3430(void*,I32);
I32 sub_03e3260(void*,I32);
I32 sub_03feeb0(void*);
I32 sub_03fef10(void*,U32);
U32 sub_03eb320(void*,U32);
namespace Unk_Stats {
struct Event {
    U8 kind,pad;
    U16 source,target;
    int8_t a,b;
    I32 time;
    U8 index,other[7];
};
static_assert(sizeof(Event)==20,"history stride");
inline Event& event(void* p,U32 i)
{
    return at<Event>(p,0xe4+20ll*i);
}
inline U32 count(void* p) { return at<U32>(p,0x5e4); }
template<class T> inline T setting(U32 id,T fallback)
{
    const auto* value=(const T*)LookupPointer(id);
    return value ? *value : fallback;
}
inline void award(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b,U32 id)
{
    IncrementDcNetStat(p,a,b,id,1,nullptr,0);
}
}

#include "unk/sce-net.h"
#include "unk/ndlib-io.h"
#include <stdio.h>
extern const char g_1512a58[];
void sub_0c84610(U32);
I32 sub_09a28e0(const I32*);
I32 sub_03f8dc0(void*);
U64 sub_03fd900(void*);
I32 sub_03fbe90();
Unk_NetPlayerTracker* sub_03ecb60(void*,I32);
bool sub_03fbdd0(void*);
int sub_09900f0(const char*,const char*,const char*,int);
void sub_03ca650(U8*,Unk_BitStream*);

extern I32 g_15c3814;
bool sub_03fbe50();
I32 sub_03fb380(void*);
struct Unk_NetFactor;
float sub_0380ad0(Unk_NetFactor*);
void sub_0380ae0(Unk_NetFactor*,float);
extern U8* const g_1512a10;
void sub_06129a0(Unk_GameHud*,I32,U16,U16,U16);
void sub_07033f0(void*,U32,U32);
bool GiveInGameStoreCurrency(void*,U32,I32);

#include "unk/facts.h"
#include "unk/game-trophy.h"
class Character;
class ConversationHandle;
extern ConversationHandle g_16207d0;
extern U8 g_1565d90[];
extern U8 g_15dd210[];
const void* sub_03ff1b0(void*);
const void* sub_03ff290(void*,bool);
U32 sub_03eb250(void*,U32);
void sub_039b740(void*,U32,I32);
void sub_0400a50(void*,I32,I32,I32);
void sub_0612c60(Unk_GameHud*,I32);
void sub_0612c80(Unk_GameHud*,I32);
void sub_0017270(void*,StringId32,Character*,const void*,const ConversationHandle*,const void*);
