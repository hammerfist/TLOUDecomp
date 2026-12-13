#pragma once
#include "unk/game-net.h"
#include "unk/ndlib-util.h"
#include "unk/corelib-memory.h"
class Character;
extern U8 g_156feb0[];
void sub_091dd60(void*,U32);
const void* LookupPointer(U32);
float sub_0389560(float,float);
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
extern void* vt_14b2b28[];
extern void* vt_14b2b80[];
extern void* vt_14b2bd8[];
void operator delete(void*) noexcept;
struct Unk_ReviveGroup {
    struct Member { U32 id; I32 frame; } members[8];
    U32 count, config;
    I32 start, pause;
    U32 completed;
};
static_assert(offsetof(Unk_ReviveGroup,completed)==0x50, "revive count");
inline I32 Unk_ReviveFrame() { return *(I32*)(g_15c2aa0+0x10); }
inline float Unk_ReviveClamp(float x,float upper=1.0f)
{
    float capped = x < upper ? x : upper;
    return capped > 0 ? capped : 0;
}
inline Process* Unk_ReviveActor(U32 member)
{
    auto* t = sub_03f1850(g_15d5d40,member);
    return t ? Unk_ProcessFromHandle(t->field_08,t->field_10) : nullptr;
}
struct Unk_RevivePacket {
    void** table;
    U8 type, delivery, refs, flagB, flagC, owned;
    U32 owner;
    U32 id, other;
    union { I32 frame; struct { bool player, remove; } state; };
    bool flag;
    U32 completed;
    void init(void** vt, U8 kind) {
        table = vt+2;
        type = kind;
        delivery = 0;
        refs = flagB = 1;
        flagC = kind==47;
        owned = 0;
    }
    void local() {
        Unk_NetVSlot<void(*)(void*,void*)>(this,0x20)(this,nullptr);
    }
    void release() {
        if (--refs==0) {
            sub_0c7cfe0("",0,"");
            Unk_AllocContext ctx = {0x14};
            sub_0c7e290(&ctx);
            Unk_NetVSlot<void(*)(void*)>(this,8)(this);
        }
    }
};
static_assert(offsetof(Unk_RevivePacket,id)==0x14, "payload");
inline Unk_RevivePacket* Unk_AllocRevive(U32 bytes)
{
    Unk_AllocContext ctx = {0x14};
    return (Unk_RevivePacket*)sub_0c81270(bytes,&ctx,8);
}
void sub_0414a80(U32,U32,U32);
void sub_0414b90(Process*,U32);
float sub_0414df0(void*);
void sub_0415950(void*);
void sub_0415d90(Unk_RevivePacket*,Process*,U32);
void sub_0415e50(Unk_RevivePacket*,U32,U32,U32);
void sub_0415f50(Unk_RevivePacket*);
#include "unk/text.h"
struct ConversationHandle;
class Unk_GameHud;
extern U8 g_15eed78[],g_1565d90[];
extern ConversationHandle g_16207d0;
Process* sub_049c950(Process*);
int32_t sub_04f4bd0(void*,int32_t,uint32_t,int32_t);
void sub_0017270(void*,StringId32,Character*,const void*,const ConversationHandle*,const void*);
void sub_0612780(Unk_GameHud*,void*,uint32_t);
I32 sub_0403760(void*,U32);
