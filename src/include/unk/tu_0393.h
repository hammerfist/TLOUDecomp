// TU393 party session. Layout extends the session base at +0x1af0.
#pragma once
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/startup.h"
#include "unk/script.h"
#include "unk/state-script.h"
#include "unk/corelib-memory.h"
#include "unk/text.h"
#include "unk/assert.h"
#include <string.h>

extern void* vt_14ea2c0[];
extern void* vt_14afe28[];
extern void* vt_14afeb8[];
extern U8 g_1598280;
extern Unk_NetUpdateHandler* g_1598288[];
extern struct Unk_NetReservations g_15c2b44;
bool sub_038c990(Unk_NetReservations*,U32,const char*);
void sub_0c84ff0(U32,I32);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_09a2760(uint64_t*);
void sub_03e71a0();
I32 sub_03fb380(void*);
void sub_030f3a0(int);
bool sub_0309890(void*,U32,U32,U32,U32,U32,U32);
void* sub_03b2ae0(I32);
void sub_03a4460(const char*,U64(*)(I32),I32);
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);

namespace Unk_Party {
using Session=Unk_NetSession;
using Member=Unk_NetSessionMember;
using Members=Unk_NetSessionMemberList;
template<class T> inline T& at(const void* p,I64 offset)
{
    return *(T*)((U8*)p+offset);
}
template<class F> inline F vslot(void* p,int offset)
{
    return at<F>(at<void*>(p,0),offset);
}
inline void trace()
{
    sub_0c84ff0(22,1);
    sub_0c84ff0(22,0);
}
inline I32& state(Session* s) { return at<I32>(s,0x1af4); }
inline U64& pending(Session* s) { return at<U64>(s,0x1af8); }
inline U8& leave(Session* s) { return at<U8>(s,0x1af0); }
inline void broadcast(U32 id)
{
    Unk_BoxedValue args[4]={};
    sub_0777390(&g_1642b90,id,args,args+1,args+2,args+3);
}
inline bool notifyEnabled()
{
    return !g_1598280 && at<I32>(g_15d5d40,0x57a8)!=3;
}
}
