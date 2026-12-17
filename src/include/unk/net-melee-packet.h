#pragma once
#include "unk/game-net.h"
#include "unk/ndlib-util.h"
#include "unk/corelib-memory.h"
#include "unk/msg.h"

void operator delete(void*) noexcept;
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
Process* sub_049c950(Process*);
void sub_05c1e90(void*,U32,U32,void*,bool) __asm__("_ZN16Unk_MeleeHistory3SetEjjPvb");
void sub_05c1dc0(void*,void*,bool) __asm__("_ZN16Unk_MeleeHistory7RestoreEP15Unk_TypedObjectb");
extern void* vt_14b2ea8[];
extern void* vt_14b2f00[];
extern void* vt_14b2f58[];
extern void* vt_14b2fb0[];
extern void* vt_14b3008[];
extern void* vt_14b3060[];
extern void* vt_14b30b8[];
extern void* vt_14b3110[];

// Raw view, including the first four bytes of payload in base tail padding.
// Names from g_14b1150, mapped by the type byte at +8.
struct Unk_MeleePacket {
    void** table;
    U8 type, delivery, refs, flagB, flagC, owned;
    U32 owner;
    template<class T> T& at(size_t n) { return *(T*)((U8*)this+n); }
    void init(void** vt, U8 kind, bool flags) {
        // Q14: store order of the image (0x41a4c0): delivery, type, refs, flags, owned, then the vptr.
        delivery = 0;
        type = kind;
        refs = 1;
        flagB = flags;
        flagC = flags;
        owned = 0;
        table = vt+2;
    }
    void setSource(Process* p) {
        // Q14: one constant store of +0x14 per branch, as in the image (0x41a550, 0x41a568).
        if (*(U32*)((U8*)p+0x30)==0xa5a63e9b) {
            at<bool>(0x14) = true;
            if (auto* t = sub_03f4800(g_15d5d40,p))
                at<U32>(0x18) = t->vf_00();
        } else {
            at<bool>(0x14) = false;
            at<U32>(0x18) = *(U32*)((U8*)p+0xa8);
        }
    }
};
static_assert(offsetof(Unk_MeleePacket,owner)==0x10, "event header");
inline Process* Unk_MeleeResolve(U32 id)
{
    if (auto* t = sub_03f1850(g_15d5d40,id))
        return Unk_ProcessFromHandle(t->field_08,t->field_10);
    auto* h = sub_03f5870(g_15d5d40,id);
    return h ? Unk_ProcessFromHandle(h->m_pRec,h->m_id) : nullptr;
}
inline Unk_MeleePacket* Unk_NewMeleePacket(U32 size, U32 align=8)
{
    Unk_AllocContext context = {0x14};
    PushAllocator(&context,"",0,"");
    Unk_AllocContext allocContext = {0x14};   // a second context object for the allocation [V 0x41a772]
    return (Unk_MeleePacket*)sub_0c81270(size,&allocContext,align);
}
inline void Unk_ReleaseMeleePacket(Unk_MeleePacket* p, bool pop=true)
{
    if (--p->refs == 0) {
        sub_0c7cfe0("",0,"");
        Unk_AllocContext context = {0x14};
        sub_0c7e290(&context);
        Unk_NetVSlot<void(*)(void*)>(p,8)(p);
    }
    if (pop) PopAllocator();
}
inline void Unk_MeleeTrace(int kind)
{
    sub_0c84ff0(0x16,kind);
    sub_0c84ff0(0x16,0);
}
extern U8 g_15dfea8[];
class Character;
class ProcessCharacterSyncNew;
void sub_04b9c70(ProcessCharacterSyncNew*, Process*);
void sub_05e2ff0(void*);
void sub_05e3000(U32*,U32,U32);
bool sub_05e3010(const U32*,const U32*);
bool sub_05d4220(void*);
U32 sub_03eb320(void*,U32);
void sub_0032b70(void*,const void*);
void* operator new(size_t);
inline void Unk_ReadActionPair(Unk_BitStream* bs, U32* data)
{
    I32 first=0;
    U32 second=0;
    bs->sub_0bff9e0(&first);
    bs->sub_0bff9c0(&second);
    U32 pair[2];
    sub_05e3000(pair,first,second);
    __builtin_memcpy(data,pair,8);
}
inline bool Unk_IsNetPlayerBase(Process* actor)
{
    U64 bit = *(U32*)(g_15dfea8+0x14);   // used as a 64-bit index (shr rdx,3 at 0x41bbae) [V]
    U8* type = *(U8**)((U8*)actor+0x38);
    return (((U64*)(type+0x20))[bit >> 6] >> (bit & 63)) & 1;
}
extern U8 g_156feb0[];
U8 sub_03809a0(void*);
U32 sub_03eb250(void*,U32);
Unk_NetPlayerTracker* sub_03f02f0(void*,Unk_NetPlayerTracker*);
bool sub_0388940(Unk_NetPlayerTracker*);
Process* sub_07eaa10(StringId32);
inline Process* Unk_MeleeObject(U32 id)
{
    if (auto* h = sub_03f5870(g_15d5d40,id))
        return Unk_ProcessFromHandle(h->m_pRec,h->m_id);
    return sub_07eaa10(id);
}
#include "unk/bound-frame.h"
#include "unk/player-melee-action.h"
inline void* operator new(size_t,void* p) noexcept { return p; }
void* sub_07be670(Process*);
void sub_05e38e0(void*);
const void* LookupPointer(U32);
Character* sub_0095ba0(Process*);
void* sub_05d5290(Process*,Character*);
float sub_05d2300(void*);
bool sub_0418770(void*);
void* sub_05b1b60(Process*);
void sub_05b2d60(void*,U32,Process*);
inline void Unk_NormalizeNetFrame(BoundFrame* f)
{
    __m128 q = f->GetLocatorWs().m_rot.m;
    __m128 v = q*q;
    float sum = (v[0]+v[1])+(v[2]+v[3]);
    __m128 d = {sum,sum,sum,sum};
    __m128 r = __builtin_ia32_rsqrtps(d);
    Unk_Vec4 rot;
    __m128 half = {.5f,.5f,.5f,.5f};
    __m128 one = {1,1,1,1};
    rot.m = q*(r+(r*half)*(one-r*r*d));
    f->sub_0a7c0a0(rot);
}
inline bool Unk_NpcBeforeFrame(Process* source,I32 frame)
{
    auto* npc = sub_0095ba0(source);
    if (!npc)
        return false;
    void* state = *(void**)((U8*)npc+0x610);
    void* action = Unk_NetVSlot<void*(*)(void*)>(state,0x60)(state);
    if (!action || !Unk_NetVSlot<bool(*)(void*)>(action,0x60)(action))
        return false;
    I32 stamp;
    Unk_NetVSlot<void(*)(I32*,void*)>(action,0x160)(&stamp,action);
    return stamp <= frame;
}
inline bool Unk_CheckSyncAction(Process* actor,Unk_MeleePacket* p,bool third,bool target)
{
    auto* sync = Unk_NetVSlot<ProcessCharacterSyncNew*(*)(Process*)>(actor,0x7f8)(actor);
    if (!sync)
        return true;
    U8* s = (U8*)sync;
    if (*(I32*)(s+0x374)>p->at<I32>(0x104) || third || (s[0x290]&16)) {
        auto* current = sub_05d5290((Process*)sync,(Character*)actor);
        if (current)
            Unk_NetVSlot<void(*)(void*)>(current,0xe0)(current);
        sub_04b9c70(sync,actor);
        return true;
    }
    return *(U32*)(s+0x370)==p->at<U32>(0x108) || (target && !sub_05d4220(s+0x3b0));
}
