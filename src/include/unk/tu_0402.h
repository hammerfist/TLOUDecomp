// TU402, RespawnFinder. The process owns the navigation control, map and
// ray job at +0xd0, +0x160 and +0x3b60 as seen at 0x38dd00.
#pragma once
#include "unk/game-net.h"
#include "unk/game-object.h"
#include "unk/nav.h"
#include "unk/ndphys.h"
#include "unk/ndlib-io.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"

void* operator new(size_t);
inline void* operator new(size_t,void* p) noexcept { return p; }
void sub_0a7d550(void*) __asm__("_ZN7ProcessC2Ev");
extern void* vt_14b0088[];
extern U32 g_159a130;
extern Unk_TypeRecord g_159a138;
struct Unk_GameHud;
void sub_06127f0(Unk_GameHud*,I32);
void sub_0612820(Unk_GameHud*,I32,I32);
int sub_08147f0(int);
Locator sub_074a020(I32);
bool sub_03919c0(void*,BoundFrame*,float*);
void* sub_03f2950(void*);
bool sub_03fca10(void*);
bool sub_03f6d80(void*,I32);
void sub_04343a0(Unk_NetPlayerTracker*,const BoundFrame*);

namespace Unk_Respawn {
template<class T> inline T& at(const void* p,I64 offset)
{
    return *(T*)((U8*)p+offset);
}
using Tracker=Unk_NetPlayerTracker;
inline Unk_NavControl& nav(void* p) { return at<Unk_NavControl>(p,0xd0); }
inline NavMap& map(void* p) { return at<NavMap>(p,0x160); }
inline Unk_CastJob* job(void* p) { return (Unk_CastJob*)((U8*)p+0x3b60); }
inline U8& flags(void* p) { return at<U8>(p,0x3c50); }
inline I32 ticks() { return at<I32>(g_156a480,0x250); }
inline float remaining(void* p) { return (at<I32>(p,0x3c48)-ticks())/300.0f; }
inline Tracker* owner(void* p) { return sub_03f1850(g_15d5d40,at<U32>(p,0x3c40)); }
inline bool enabled(void* p,Tracker* t)
{
    return (flags(p)&4) || sub_0381fb0(t,0x68393e87,nullptr);
}
inline Process* player(Tracker* t)
{
    return Unk_ProcessFromHandle(t->field_08,t->field_10);
}
inline BoundFrame& frame(Process* p) { return at<BoundFrame>(p,0xd0); }
}
