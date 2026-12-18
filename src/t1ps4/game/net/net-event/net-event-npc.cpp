// TU 452, 0x426cb0..0x429365, 74 functions. Reconstructed by net5.
// t1ps4/src/game/net/net-event/net-event-npc.cpp [V] assert path.
// Event names from g_14b1150, payload layouts from the paired stream slots.
#include "unk/net-world-event.h"

#define NPC_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-event/net-event-npc.cpp"

// NetEventNpcKill, type 39, vtable 0x14b3960.
// @func 0x00426cb0
void sub_0426cb0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3960, 39, true, true);
}

// @func 0x00426ce0
void sub_0426ce0(Unk_NetWorldEvent* p, U32 id, U32 object)
{
    p->init(vt_14b3960, 39, true, true);
    p->at<U32>(0x14) = id;
    p->at<U32>(0x18) = object;
}

// @func 0x00426d10
void sub_0426d10(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(32);
    bs->sub_0c00d50(&p->at<U32>(0x18));
}

// @func 0x00426d40
void sub_0426d40(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),32,true);
    bs->sub_0c00d40(p->at<U32>(0x18));
}

// @func 0x00426d80
void sub_0426d80(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
    Process* actor = Unk_FindWorldActor(p->at<U32>(0x14));
    if (!actor)
        return;
    using Get = U8*(*)(Process*);
    if (Unk_NetVSlot<Get>(actor,0x138)(actor)) {
        U8* info = Unk_NetVSlot<Get>(actor,0x138)(actor);
        if (*(U32*)(info+0x28)!=p->at<U32>(0x18)) {
            RECON_ASSERT_FAIL("false",NPC_FILE,"Execute","",71);
            return;
        }
    }
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
    sub_0a7f5b0(actor);
}

// @func 0x00426ee0
void sub_0426ee0(U32 id, U32 object)
{
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
    auto* p = Unk_AllocWorldEvent(0x20,8,true);
    sub_0426ce0(p,id,object);
    sub_03f6e70(g_15d5d40,p);
    p->release();
    PopAllocator();
}

// NetEventNpcPiecewiseHealthDepleted, type 53, vtable 0x14b39b8.
// @func 0x00426fd0
void sub_0426fd0(void* storage, Process* actor, I32 part)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b39b8, 53, true, true);
    p->at<U32>(0x14) = actor ? Unk_WorldObjectId(actor) : ~0u;
    p->at<I32>(0x18) = part;
}

// @func 0x00427010
void sub_0427010(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&p->at<U32>(0x14));
    p->at<U32>(0x18) = bs->sub_0bfe560(5);
}

// @func 0x00427040
void sub_0427040(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfeb40(p->at<U32>(0x14));
    bs->sub_0bfe4b0(p->at<U32>(0x18),5,true);
}

// @func 0x00427080
void sub_0427080(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    if (auto* actor = Unk_FindWorldActor(p->at<U32>(0x14)))
        sub_003b910(actor,p->at<I32>(0x18));
}

// @func 0x00427120
void sub_0427120(Process* actor, I32 part)
{
    auto* p = Unk_AllocWorldEvent(0x20,8);
    sub_0426fd0(p,actor,part);
    sub_03f6e70(g_15d5d40,p);
    p->release();
}

// NetEventNpcSpawn, type 38, vtable 0x14b3a10.
// @func 0x004271e0
void sub_04271e0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3a10, 38, true, true);
}

// @func 0x00427210
void sub_0427210(Unk_NetWorldEvent* p, Process* actor)
{
    p->init(vt_14b3a10, 38, true, true);
    p->at<U32>(0x14) = Unk_WorldObjectId(actor);
    p->at<I32>(0x1c) = *(I32*)((U8*)actor+0xac);
    auto*& info = *(U8**)((U8*)actor+0xec8);
    RECON_ASSERT(info,"m_pSpawnInfo",".\\game/ai/agent/npc.h","GetSpawnInfo",768);
    p->at<U32>(0x20) = *(U32*)info;
    p->at<U32>(0x24) = *(U32*)(info+0x3c);
    auto* spawner = (U8*)actor->vf_138();
    if (spawner)
        p->at<U32>(0x18) = *(U32*)(spawner+0x28);
    else
        RECON_ASSERT_FAIL("pSpawner",NPC_FILE,"NetEventNpcSpawn","",153);
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
    p->at<Locator>(0x30) = ((BoundFrame*)((U8*)actor+0xd0))->GetLocatorWs();
}

// @func 0x00427350
void sub_0427350(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(32);
    bs->sub_0c00d50(&p->at<U32>(0x18));
    bs->sub_0bff9e0(&p->at<I32>(0x1c));
    bs->sub_0c00d50(&p->at<U32>(0x20));
    bs->sub_0c00d50(&p->at<U32>(0x24));
    bs->sub_0c008c0(&p->at<Unk_PosRot>(0x30));
}

// @func 0x004273b0
void sub_04273b0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),32,true);
    bs->sub_0c00d40(p->at<U32>(0x18));
    bs->sub_0bfedb0(p->at<I32>(0x1c));
    bs->sub_0c00d40(p->at<U32>(0x20));
    bs->sub_0c00d40(p->at<U32>(0x24));
    bs->sub_0bffb90(&p->at<Unk_PosRot>(0x30));
}

// @func 0x00427410
void sub_0427410(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
    if (sub_0a7a3d0(&g_1769bb0,p->at<U32>(0x14))) {
        RECON_ASSERTF(false,"false",NPC_FILE,"Execute",197,
                      "NetEventNpcSpawn: trying to spawn NPC '%s' that already exists!","");
        return;
    }
    auto* spawner = sub_07a0730(g_1524a70.field_48,p->at<U32>(0x18));
    auto* other = p->at<U32>(0x20) ? sub_07a0730(g_1524a70.field_48,p->at<U32>(0x20)) : nullptr;
    if (!spawner) {
        RECON_ASSERTF(false,"pSpawner != NULL",NPC_FILE,"Execute",203,
                      "NetEventNpcSpawn: can't find spawner '%s'!!","");
        Unk_LogWorldEvent(1);
    } else {
        Unk_SpawnInfo_14ed1f0 spawn(spawner);
        U32 id = p->at<U32>(0x20);
        // NpcSpawnInfo layout is TU-local in npc-spawn-info.cpp (TU 207).
        alignas(16) U8 info[0x9e0];
        sub_0bee270((ResolvedLook*)(info+0x98));
        *(U32*)(info+0x770) = 0;
        *(U32*)(info+0x774) = 0;
        *(U32*)(info+0x778) = ~0u;
        info[0x77c] = sub_0062b40();
        *(U32*)(info+0x780) = 0;
        *(Unk_PosRot*)(info+0x790) = {{0,0,0,0},{0,0,0,1}};
        *(U64*)(info+0x7b0) = 0;
        sub_085ffe0((Unk_Zone*)(info+0x7c0));
        *(U64*)(info+0x858) = 0;
        *(U32*)(info+0x860) = 0;
        new (info+0x870) BoundFrame;
        *(U64*)(info+0x8d0) = 0;
        *(U32*)(info+0x8d8) = 0;
        for (U32 i=0; i<4; ++i)
            info[0x910+0x40*i] &= ~1;
        sub_01a88e0(info,&spawn,id);
        *(U32*)(info+0x3c) = p->at<U32>(0x24);
        info[0x89] |= 8;
        Locator loc;
        if (other)
            loc = sub_0795d20(other);
        auto* actor = sub_0796530(spawner,info,other ? &loc : &p->at<Locator>(0x30),0,
                                  p->at<U32>(0x14),p->at<U32>(0x1c));
        if (actor) {
            bool added = sub_03f76e0(g_15d5d40,actor,*(U32*)((U8*)actor+0x1038));
            RECON_ASSERTF(added,"added",NPC_FILE,"Execute",226,
                          "NetEventNpcSpawn - failed to add to NetGameManager\n");
        } else {
            RECON_ASSERTF(false,"pNpc != NULL",NPC_FILE,"Execute",222,
                          "Unable to spawn NPC from spawner '%s' check TTY for errors!!","");
        }
    }
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
}

// @func 0x00427800
bool CanExecute(Unk_NetWorldEvent* p)
{
    auto* spawner = sub_07a0730(g_1524a70.field_48,p->at<U32>(0x18));
    if (!spawner) {
        RECON_ASSERTF(false,"pSpawner",NPC_FILE,"CanExecute",243,
                      "NetEventNpcSpawn - can't find NPC spawner %s\n","");
        return true;
    }
    Unk_SpawnInfo_14ed1f0 spawn(spawner);
    auto* heap = (RelocatableHeap*)spawn.m_pHeap;
    if (!heap) {
        RECON_ASSERT_FAIL("pHeap",NPC_FILE,"CanExecute","",248);
        return true;
    }
    bool ready = heap->sub_09880e0(spawn.field_40);
    if (!ready && g_151f734[0x1d])
        Unk_LogWorldEvent(1);
    return ready;
}

// @func 0x00427930
void sub_0427930(Process* npc)
{
    auto* p = Unk_AllocWorldEvent(0x50,16,true);
    sub_0427210(p,npc);
    sub_03f6e70(g_15d5d40,p);
    p->release();
    sub_03f76e0(g_15d5d40,npc,*(U32*)((U8*)npc+0x1038));
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
    PopAllocator();
}

// @func 0x00427a10
void sub_0427a10(U32 member)
{
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_e0,sub_0427a90,(void*)(uintptr_t)member);
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(1);
}

// @func 0x00427a90
bool sub_0427a90(Process* actor, void* member)
{
    if (auto* npc = sub_0095ba0(actor)) {
        auto* p = Unk_AllocWorldEvent(0x50,16,true);
        sub_0427210(p,(Process*)npc);
        sub_03f72e0(g_15d5d40,p,(U32)(uintptr_t)member);
        p->release();
        if (g_151f734[0x1d])
            Unk_LogWorldEvent(1);
        PopAllocator();
    }
    return true;
}

// NetEventNpcHitReaction, type 94, vtable 0x14b3a68.
// @func 0x00427b70
void sub_0427b70(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3a68, 94, false, false);
    __builtin_memset((U8*)p+0x14,0,0x18);
    p->at<Unk_PosRot>(0x30) = {{0,0,0,0},{0,0,0,1}};
}

// @func 0x00427bc0
void sub_0427bc0(Unk_NetWorldEvent* p, U32 actor, U32 a, U32 b, U32 c, float x, float y, const Locator* loc)
{
    p->init(vt_14b3a68, 94, false, false);
    p->at<U32>(0x14) = actor;
    p->at<U32>(0x18) = a;
    p->at<U32>(0x1c) = b;
    p->at<U32>(0x20) = c;
    p->at<U16>(0x24) = Unk_NetReactionPack(x);
    p->at<U16>(0x26) = Unk_NetReactionPack(y);
    p->at<I32>(0x28) = 0;
    p->at<Locator>(0x30) = *loc;
    p->at<I32>(0x28) = g_156a480->field_250;
}

// @func 0x00427cc0
void sub_0427cc0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(32);
    bs->sub_0c00d50(&p->at<U32>(0x18));
    bs->sub_0c00d50(&p->at<U32>(0x1c));
    bs->sub_0bff9c0(&p->at<U32>(0x20));
    bs->sub_0bff9a0(&p->at<int16_t>(0x24));
    bs->sub_0bff9a0(&p->at<int16_t>(0x26));
    bs->sub_0bffb70(&p->at<U32>(0x28));
    bs->sub_0c008c0(&p->at<Unk_PosRot>(0x30));
}

// @func 0x00427d40
void sub_0427d40(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),32,true);
    bs->sub_0c00d40(p->at<U32>(0x18));
    bs->sub_0c00d40(p->at<U32>(0x1c));
    bs->sub_0bfeb40(p->at<U32>(0x20));
    bs->sub_0bfe9f0(p->at<int16_t>(0x24));
    bs->sub_0bfe9f0(p->at<int16_t>(0x26));
    bs->sub_0bff910(&p->at<I32>(0x28));
    bs->sub_0bffb90(&p->at<Unk_PosRot>(0x30));
}

// @func 0x00427dc0
void sub_0427dc0(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(6);
    Process* actor = Unk_FindWorldActor(p->at<U32>(0x14));
    if (!actor)
        return;
    void* agent = *(void**)((U8*)actor+0x610);
    void* controller = Unk_NetVSlot<void*(*)(void*)>(agent,0x60)(agent);
    if (!controller)
        return;
    Unk_Binding binding;
    BoundFrame frame(p->at<Locator>(0x30),binding);
    float x = Unk_NetReactionUnpack(p->at<U16>(0x24));
    float y = Unk_NetReactionUnpack(p->at<U16>(0x26));
    I32 stamp = p->at<I32>(0x28);
    using Apply = void(*)(void*,U32,U32,U32,float,float,I32*,BoundFrame*);
    Unk_NetVSlot<Apply>(controller,0x150)(controller,p->at<U32>(0x18),p->at<U32>(0x1c),
                                         p->at<U32>(0x20),x,y,&stamp,&frame);
}

// @func 0x00427fb0
void sub_0427fb0(U32 actor, U32 a, U32 b, U32 c, float x, float y, const Locator* loc)
{
    auto* p = Unk_AllocWorldEvent(0x50,16);
    sub_0427bc0(p,actor,a,b,c,x,y,loc);
    sub_03f6e70(g_15d5d40,p);
    p->release();
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(2);
}

// NetEventNpcDeathReaction, type 95, vtable 0x14b3ac0.
// @func 0x00428180
void sub_0428180(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3ac0, 95, false, false);
    __builtin_memset((U8*)p+0x14,0,0x13);
    p->at<Unk_PosRot>(0x30) = {{0,0,0,0},{0,0,0,1}};
}

// @func 0x004281d0
void sub_04281d0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(32);
    bs->sub_0c00d50(&p->at<U32>(0x18));
    bs->sub_0c00d50(&p->at<U32>(0x1c));
    bs->sub_0bff9c0(&p->at<U32>(0x20));
    bs->sub_0bff9a0(&p->at<int16_t>(0x24));
    bs->sub_0bff920(&p->at<bool>(0x26));
    bs->sub_0c008c0(&p->at<Unk_PosRot>(0x30));
}

// @func 0x00428240
void sub_0428240(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),32,true);
    bs->sub_0c00d40(p->at<U32>(0x18));
    bs->sub_0c00d40(p->at<U32>(0x1c));
    bs->sub_0bfeb40(p->at<U32>(0x20));
    bs->sub_0bfe9f0(p->at<int16_t>(0x24));
    bs->sub_0bfe6b0(p->at<bool>(0x26));
    bs->sub_0bffb90(&p->at<Unk_PosRot>(0x30));
}

// @func 0x004282b0
void sub_04282b0(Unk_NetWorldEvent* p, U32 actor, U32 a, U32 b, U32 c, float x, const Locator* loc, bool flag)
{
    p->at<U32>(0x14) = actor;
    p->at<U32>(0x18) = a;
    p->at<U32>(0x1c) = b;
    p->at<U32>(0x20) = c;
    p->at<U16>(0x24) = Unk_NetReactionPack(x);
    p->at<bool>(0x26) = flag;
    p->at<Locator>(0x30) = *loc;
}

// @func 0x00428330
void sub_0428330(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(6);
    Process* actor = Unk_FindWorldActor(p->at<U32>(0x14));
    if (!actor)
        return;
    void* agent = *(void**)((U8*)actor+0x610);
    void* controller = Unk_NetVSlot<void*(*)(void*)>(agent,0x60)(agent);
    if (!controller)
        return;
    Unk_Binding binding;
    BoundFrame frame(p->at<Locator>(0x30),binding);
    float x = Unk_NetReactionUnpack(p->at<U16>(0x24));
    using Apply = void(*)(void*,U32,U32,U32,float,BoundFrame*,bool);
    Unk_NetVSlot<Apply>(controller,0x158)(controller,p->at<U32>(0x18),p->at<U32>(0x1c),
                                         p->at<U32>(0x20),x,&frame,p->at<bool>(0x26));
}

// @func 0x004284d0
void sub_04284d0(U32 actor, U32 a, U32 b, U32 c, float x, const Locator* loc, bool flag)
{
    auto* p = Unk_AllocWorldEvent(0x50,16);
    sub_0428180(p);
    sub_04282b0(p,actor,a,b,c,x,loc,flag);
    sub_03f6e70(g_15d5d40,p);
    p->release();
    if (g_151f734[0x1d])
        Unk_LogWorldEvent(2);
}

// NetEventNpcSetHost, type 96, vtable 0x14b3b18.
// @func 0x00428660
void sub_0428660(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3b18, 96, false, false);
    p->at<U32>(0x14) = 0;
    p->at<U32>(0x18) = 0;
    p->at<bool>(0x1c) = false;
}

// @func 0x004286a0
void sub_04286a0(Unk_NetWorldEvent* p, U32 member, U32 actor, bool flag)
{
    p->init(vt_14b3b18, 96, false, false);
    p->at<U32>(0x14) = member;
    p->at<U32>(0x18) = actor;
    p->at<bool>(0x1c) = flag;
}

// @func 0x004286d0
void sub_04286d0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(13);
    p->at<U32>(0x18) = bs->sub_0bfe560(32);
    bs->sub_0bff920(&p->at<bool>(0x1c));
}

// @func 0x00428710
void sub_0428710(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),13,true);
    bs->sub_0bfe4b0(p->at<U32>(0x18),32,true);
    bs->sub_0bfe6b0(p->at<bool>(0x1c));
}

// @func 0x00428760
void sub_0428760(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    bool local = false;
    for (U32 i=0; i<2; ++i) {
        auto* t = GetMeNetPlayerTracker(g_15d5d40,i);
        if (t && t->vf_00()==p->at<U32>(0x14)) {
            local = true;
            break;
        }
    }
    if (Process* actor = Unk_FindWorldActor(p->at<U32>(0x18))) {
        sub_009a590(actor,local);
        sub_00c0830(actor,p->at<bool>(0x1c));
    }
}

// @func 0x00428870
void sub_0428870(Process* actor, bool useLocal, bool flag)
{
    auto* local = GetMeNetPlayerTracker(g_15d5d40,0);
    auto* target = useLocal ? local : sub_03f4a70(g_15d5d40);
    if (!local || !target)
        return;
    U32 id = target->vf_00();
    sub_009a590(actor,id==local->vf_00());
    auto* p = Unk_AllocWorldEvent(0x20,8);
    id = target->vf_00();
    sub_04286a0(p,id,Unk_WorldObjectId(actor),flag);
    sub_03f6e70(g_15d5d40,p);
    p->release();
}

// NetEventNpcOnScreen, type 97, vtable 0x14b3b70.
// @func 0x004289a0
void sub_04289a0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3b70, 97, true, false);
    __builtin_memset((U8*)p+0x14,0,0x48);
}

// @func 0x004289e0
void sub_04289e0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(13);
    bs->sub_0bff9c0(&p->at<U32>(0x18));
    for (U32 i=0; i<p->at<U32>(0x18); ++i) {
        // Q14: Scale both 32-bit array offsets at pointer width.
        bs->sub_0c00d50(&p->at<U32>(0x1c+i*sizeof(U32)));
        bs->sub_0bffb70(&p->at<U32>(0x3c+i*sizeof(U32)));
    }
}

// @func 0x00428a50
void sub_0428a50(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),13,true);
    bs->sub_0bfeb40(p->at<U32>(0x18));
    for (U32 i=0; i<p->at<U32>(0x18); ++i) {
        // Q14: Scale both 32-bit array offsets at pointer width.
        bs->sub_0c00d40(p->at<U32>(0x1c+i*sizeof(U32)));
        bs->sub_0bff910(&p->at<I32>(0x3c+i*sizeof(U32)));
    }
}

// @func 0x00428ac0
void sub_0428ac0(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    I32 slot = sub_03f4080(g_15d5d40,p->at<U32>(0x14));
    if (slot==-1)
        return;
    for (U32 i=0; i<p->at<U32>(0x18); ++i) {
        // Q14: Scale both 32-bit array offsets at pointer width.
        U32 id = p->at<U32>(0x1c+i*sizeof(U32));
        if (id) {
            auto* npc = sub_0095ba0(sub_0a7a3d0(&g_1769bb0,id));
            if (npc)
                ((I32*)((U8*)npc+0x4288))[slot] = p->at<I32>(0x3c+i*sizeof(U32));
        }
    }
}

// @func 0x00428b40
void sub_0428b40(Unk_NetWorldEvent* p, U32 member)
{
    p->at<U32>(0x14) = member;
    I32 slot = sub_03f4080(g_15d5d40,member);
    if (slot==-1)
        return;
    U32& count = p->at<U32>(0x18);
    count = 0;
    Unk_NpcManagerAccess access;
    U32 n = access.m_pMgr->m_numNpc;
    for (U32 i=0; i<n; ++i) {
        if (auto* npc = sub_00c9250(access.m_pMgr,i)) {
            p->at<U32>(0x1c+4*count) = Unk_WorldObjectId(npc);
            p->at<I32>(0x3c+4*count) = ((I32*)((U8*)npc+0x4288))[slot];
            ++count;
        }
    }
}

// @func 0x00428c30
void sub_0428c30(U32 member)
{
    auto* p = Unk_AllocWorldEvent(0x60,8);
    sub_04289a0(p);
    sub_0428b40(p,member);
    sub_03f7660(g_15d5d40,p);
    p->release();
}

// NetEventAudioGameplayEvent, type 99, vtable 0x14b3bc8.
// @func 0x00428cf0
void sub_0428cf0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3bc8, 99, true, false);
    p->at<U32>(0x14) = 0;
    p->at<U32>(0x18) = 0;
    p->at<U32>(0x1c) = 0;
    p->at<float>(0x20) = 1.0f;
    p->at<Unk_Vec4>(0x30).m = (__m128){0,0,0,0};
}

// @func 0x00428d40
void sub_0428d40(Unk_NetWorldEvent* p, U32 noiseId, const Unk_Vec4* pos, Process* source, Process* other, float scale)
{
    p->init(vt_14b3bc8, 99, true, false);
    p->at<U32>(0x14) = noiseId;
    p->at<U32>(0x18) = 0;
    p->at<U32>(0x1c) = 0;
    p->at<float>(0x20) = scale;
    p->at<Unk_Vec4>(0x30) = *pos;
    // One id variable serves both fields: with no other object, +0x1c receives the
    // source's id (or 0), not the zero written above (store at 0x428da1 is unconditional).
    U32 id = source ? Unk_WorldObjectId(source) : 0;
    p->at<U32>(0x18) = id;
    if (other)
        id = Unk_WorldObjectId(other);
    p->at<U32>(0x1c) = id;
}

// @func 0x00428db0
void sub_0428db0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0c00d50(&p->at<U32>(0x14));
    bs->sub_0c00d50(&p->at<U32>(0x18));
    bs->sub_0c00d50(&p->at<U32>(0x1c));
    bs->sub_0bffa00(&p->at<float>(0x20));
    bs->sub_0c00b40(&p->at<Unk_Vec4>(0x30));
}

// @func 0x00428e00
void sub_0428e00(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0c00d40(p->at<U32>(0x14));
    bs->sub_0c00d40(p->at<U32>(0x18));
    bs->sub_0c00d40(p->at<U32>(0x1c));
    bs->sub_0bff020(p->at<float>(0x20));
    bs->sub_0c00250(p->at<Unk_Vec4>(0x30));
}

// @func 0x00428e50
void sub_0428e50(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    auto* source = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,p->at<U32>(0x18)));
    auto* owner = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,p->at<U32>(0x1c)));
    sub_01d0dd0(p->at<U32>(0x14),&p->at<Unk_Vec4>(0x30),(Process*)source,
                (Process*)owner,p->at<float>(0x20));
}

// @func 0x00428eb0
void sub_0428eb0(U32 noiseId, const Unk_Vec4* pos, Process* source, Process* other, float scale)
{
    auto* p = Unk_AllocWorldEvent(0x40,16);
    sub_0428d40(p,noiseId,pos,source,other,scale);
    sub_03f7660(g_15d5d40,p);
    p->release();
}

// NetEventDismember, type 107, vtable 0x14b3c20.
// @func 0x00428fb0
void sub_0428fb0(void* storage)
{
    auto* p = (Unk_NetWorldEvent*)storage;
    p->init(vt_14b3c20, 107, true, false);
    p->at<U32>(0x14) = 0;
    __builtin_memset((U8*)p+0x20,0,0x31);
}

// @func 0x00428ff0
void sub_0428ff0(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0c00d50(&p->at<U32>(0x14));
    bs->sub_0c00d50(&p->at<U32>(0x20));
    bs->sub_0c00d50(&p->at<U32>(0x24));
    bs->sub_0c00cb0(&p->at<Unk_Vec4>(0x30));
    bs->sub_0bff920(&p->at<bool>(0x40));
    bs->sub_0bff920(&p->at<bool>(0x50));
}

// @func 0x00429050
void sub_0429050(Unk_NetWorldEvent* p, Unk_BitStream* bs)
{
    bs->sub_0c00d40(p->at<U32>(0x14));
    bs->sub_0c00d40(p->at<U32>(0x20));
    bs->sub_0c00d40(p->at<U32>(0x24));
    bs->sub_0c00c40(p->at<Unk_Vec4>(0x30));
    bs->sub_0bfe6b0(p->at<bool>(0x40));
    bs->sub_0bfe6b0(p->at<bool>(0x50));
}

// @func 0x004290b0
void sub_04290b0(Unk_NetWorldEvent* p, Unk_NetEventConnection*)
{
    void* actor = sub_07c99c0(g_1645d10,p->at<U32>(0x14));
    if (!actor)
        return;
    using Get = Unk_PlayerDismemberment*(*)(void*);
    auto* component = Unk_NetVSlot<Get>(actor,0x780)(actor);
    if (!component)
        return;
    auto* hit = &p->at<Unk_DismembermentHit>(0x20);
    hit->field_21 = hit->field_22 = 1;
    if (p->at<bool>(0x50))
        component->sub_01ad100(hit);
    else
        component->sub_01adc90(hit);
}

// @func 0x00429120
void sub_0429120(Unk_NetWorldEvent* p, Process* actor, const Unk_DismembermentHit* hit, bool mode)
{
    p->at<U32>(0x14) = Unk_WorldObjectId(actor);
    auto& result = p->at<Unk_DismembermentHit>(0x20);
    result.m_limbId = hit->m_limbId;
    result.m_kind = hit->m_kind;
    result.m_impulse = hit->m_impulse;
    result.field_22 = hit->field_22;
    result.field_20 = hit->field_20;
    result.field_21 = hit->field_21;
    p->at<bool>(0x50) = mode;
}

// @func 0x00429150
void sub_0429150(Process* actor, const Unk_DismembermentHit* hit, bool mode)
{
    if (!actor)
        return;
    auto* p = Unk_AllocWorldEvent(0x60,16);
    sub_0428fb0(p);
    sub_0429120(p,actor,hit,mode);
    sub_03f6e70(g_15d5d40,p);
    p->release();
}

// @func 0x00429250
void sub_0429250(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventNpcKill
}

// @func 0x00429260
void sub_0429260(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x00429270
void sub_0429270(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventNpcPiecewiseHealthDepleted
}

// @func 0x00429280
void sub_0429280(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x00429290
void sub_0429290(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventNpcSpawn
}

// @func 0x004292a0
void sub_04292a0(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x004292b0
void sub_04292b0(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventNpcHitReaction
}

// @func 0x004292c0
void sub_04292c0(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x004292d0
void sub_04292d0(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventNpcDeathReaction
}

// @func 0x004292e0
void sub_04292e0(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x004292f0
void sub_04292f0(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventNpcSetHost
}

// @func 0x00429300
void sub_0429300(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x00429310
void sub_0429310(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventNpcOnScreen
}

// @func 0x00429320
void sub_0429320(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x00429330
void sub_0429330(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventAudioGameplayEvent
}

// @func 0x00429340
void sub_0429340(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}

// @func 0x00429350
void sub_0429350(Unk_NetWorldEvent*)
{
    // Single ret in the image. No payload destructor. NetEventDismember
}

// @func 0x00429360
void sub_0429360(Unk_NetWorldEvent* p)
{
    ::operator delete(p);
}
