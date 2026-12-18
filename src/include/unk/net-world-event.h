// Event layouts for TUs 450, 452, 454. Reconstructed by net5.
// [V] Event type and virtual slots from the factory and g_14b1150.
// [I] Types and field roles, using offset views for overlapping payloads.
#pragma once
#include "unk/game-net.h"
#include "unk/ndlib-util.h"
#include "unk/bound-frame.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"
#include "unk/msg.h"

void operator delete(void*) noexcept;
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
struct Unk_NetWorldEvent {
    void** table;
    U8 type, delivery, refs;
    bool flagB, flagC, owned;
    U32 owner;
    template<class T> T& at(size_t offset) { return *(T*)((U8*)this+offset); }
    void init(void** vt, U8 kind, bool b, bool c) {
        // Q14: store order of the image (0x426ce0), as in Unk_MeleePacket::init: delivery, type,
        // refs, flags, owned, then the vptr.
        delivery = 0;
        type = kind;
        refs = 1;
        flagB = b;
        flagC = c;
        owned = false;
        table = vt+2;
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
static_assert(offsetof(Unk_NetWorldEvent,owner)==0x10, "event header");
inline Unk_NetWorldEvent* Unk_AllocWorldEvent(U32 size,U32 alignment,bool push=false)
{
    Unk_AllocContext ctx = {0x14};
    if (push)
        PushAllocator(&ctx,"",0,"");
    return (Unk_NetWorldEvent*)sub_0c81270(size,&ctx,alignment);
}
inline void Unk_LogWorldEvent(int kind)
{
    sub_0c84ff0(0x16,kind);
    sub_0c84ff0(0x16,0);
}
inline Process* Unk_FindWorldActor(U32 id)
{
    auto* handle = sub_03f5870(g_15d5d40,id);
    return handle ? Unk_ProcessFromHandle(handle->m_pRec,handle->m_id) : nullptr;
}
inline U32 Unk_WorldObjectId(const void* actor)
{
    return *(const U32*)((const U8*)actor+0xa8);
}
struct Unk_BreakableSync {
    bool field_00;
    U8 m_numBrokenJoints;
    U8 joints[64];
};

extern void* vt_14b3778[]; // NetEventGiveItem
extern void* vt_14b37d0[]; // NetEventItemReceived
extern void* vt_14b3960[]; // NetEventNpcKill
extern void* vt_14b39b8[]; // NetEventNpcPiecewiseHealthDepleted
extern void* vt_14b3a10[]; // NetEventNpcSpawn
extern void* vt_14b3a68[]; // NetEventNpcHitReaction
extern void* vt_14b3ac0[]; // NetEventNpcDeathReaction
extern void* vt_14b3b18[]; // NetEventNpcSetHost
extern void* vt_14b3b70[]; // NetEventNpcOnScreen
extern void* vt_14b3bc8[]; // NetEventAudioGameplayEvent
extern void* vt_14b3c20[]; // NetEventDismember
extern void* vt_14b41f8[]; // NetEventBreakableAttackProjectile
extern void* vt_14b4250[]; // NetEventBreakableAttackProjectileWithResults
extern void* vt_14b42a8[]; // NetEventBreakableAttackExplosion
extern void* vt_14b4300[]; // NetEventBreakableAttackExplosionWithResults
extern void* vt_14b4358[]; // NetEventSyncBreakable
#include "unk/game-ai.h"
void sub_003b910(Process*,I32);
void sub_01d0dd0(StringId32,const Unk_Vec4*,Process*,Process*,float);
bool sub_02bb4b0(const NdGameObject*);
U32 GetBrokenJoints(const NdGameObject*,U8*,U32);
void sub_04229d0(Process*,Unk_NetPlayerTracker*,bool);
void sub_0422c20(void*);
void sub_0422cd0(Unk_NetWorldEvent*,U32,U32,bool);


#include "unk/text.h"
#include "unk/render.h"
#include "unk/state-script.h"
extern U8* const g_1512a10;
extern U8 g_1565d90[];
extern ConversationHandle g_16207d0;
void* sub_045a0d0(U32);
I32 sub_045a070(U32);
bool sub_0381160(I32);
const char* sub_038ae20(Unk_NetPlayerTracker*,Unk_NetPlayerTracker*);
U64 sub_038a010(Unk_NetPlayerTracker*);
U64 sub_038a050(Unk_NetPlayerTracker*);
void sub_038a7e0(Unk_NetPlayerTracker*,bool);
bool sub_0612d50(struct Unk_GameHud*,I32,void*,void*,I32,const I32*);
inline U32 Unk_ItemPlayerIndex(const Unk_NetPlayerTracker* t)
{
    return *(const U32*)((const U8*)t+0x1e4);
}


#include "../../shared/ndlib/memory/relocatable-heap.h"
EntitySpawner* sub_07a0730(const Unk_LevelMgr*,StringId32);
Process* sub_0796530(EntitySpawner*,void*,const Locator*,I16,U32,U32);
Locator sub_0795d20(const EntitySpawner*);
void sub_0bee270(ResolvedLook*);
struct Unk_Zone;
void sub_085ffe0(Unk_Zone*);
void sub_01a88e0(void*,Unk_SpawnInfo_14ed1f0*,StringId32)
    __asm__("_ZN12NpcSpawnInfo11sub_01a88e0EP21Unk_SpawnInfo_14ed1f0j");
bool sub_03f76e0(void*,Process*,U32);
void sub_009a590(Process*,bool);
void sub_00c0830(Process*,bool);
bool sub_0427a90(Process*,void*);

// [V] Truncated mantissa, signed zero below exponent 113, infinity above 142.
// Conversions from 0x427bc0 and 0x427dc0, including nonstandard tiny inputs.
inline U16 Unk_NetReactionPack(float v)
{
    U32 bits;
    __builtin_memcpy(&bits,&v,4);
    U32 exponent = (bits>>23)&255;
    U32 magnitude = ((bits<<3)+0x40000000u)>>16;
    if (exponent<=112)
        magnitude = 0;
    if (exponent>142)
        magnitude = 0x7c00;
    return ((bits>>16)&0x8000) | magnitude;
}
inline float Unk_NetReactionUnpack(U16 v)
{
    U32 magnitude = v&0x7fff;
    U32 bits = (v&0x8000u)<<16;
    if (magnitude)
        bits |= (magnitude<<13)+0x38000000u;
    if (magnitude>0x7bff)
        bits |= 0x7f800000;
    float result;
    __builtin_memcpy(&result,&bits,4);
    return result;
}

inline void* operator new(size_t,void* p) noexcept { return p; }

// Breakable event integration. [V] The wrapper at 0x7eaa60 tail-calls
// sub_0a7a540, returning the process handle in RAX:EDX (0x432230).
Unk_ProcessHandle sub_07eaa60(StringId32);
NdGameObject* sub_07eaa10(StringId32);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
Unk_TypeRecord* sub_02b96f0();
struct Unk_RigidBodyData;
Unk_RigidBodyData* sub_02b98c0(const NdGameObject*);
bool sub_02bb530(const NdGameObject*);
U32 sub_03eb250(void*,U32);
U32 sub_03eb320(void*,U32);
void* sub_06bf0a0(U32);
const void* LookupPointer(U32);
extern void* vt_1476240[];
extern void* vt_147a168[];
bool sub_0433950(Process*,void*);

inline void Unk_SendBreakableResult(Unk_ProcessHandleRec* rec, U32 id,
                                    Unk_NetAttack* info, Unk_BreakableSync* sync)
{
    Unk_BoxedValue args[4], result;
    U32 i=0;
    if (info) {
        args[i].m_type = 16;
        sub_0becb40((void**)&args[i].m_value,info);
        ++i;
    }
    args[i].m_type = 9;
    sub_0becb40((void**)&args[i].m_value,sync);
    for (++i; i<4; ++i) {
        args[i].m_type = 0;
        args[i].m_value = 0;
    }
    sub_0a71ca0(&result,nullptr,0,info ? 0x4c2ce302 : 0x2524f878,
                rec,id,args,args+1,args+2,args+3);
}
inline void Unk_InitBreakableInfo(Unk_NetAttack* info, bool explosion)
{
    U8* data = (U8*)info;
    sub_003c350(info,explosion ? 2 : 0);
    if (explosion) {
        *(void***)data = vt_147a168+2;
        __builtin_memset(data+0x87c,0,0x14);
        sub_0a7b8e0((BoundFrame*)(data+0x890));
        *(U32*)(data+0x8f0) = 1;
        *(U32*)(data+0x8f4) = 0;
        *(float*)(data+0x8f8) = 1.0f;
        *(I32*)(data+0x8fc) = -1;
        *(U64*)(data+0x900) = 0;
    } else {
        *(void***)data = vt_1476240+2;
        sub_0a7b8e0((BoundFrame*)(data+0x880));
        *(U32*)(data+0x8e0) = 1;
        __builtin_memset(data+0x8f0,0,0xc4);
        info->field_9b4 &= 0xfc00;
    }
}
inline void Unk_BreakableBodyPoint(U8* dst, const RigidBodyHandle& h, RigidBody* body)
{
    *(RigidBody**)(dst+0x30) = h.m_pBody;
    *(U32*)(dst+0x38) = h.m_id;
    *(void**)(dst+0x40) = *(void**)((U8*)body+0x40);
}
