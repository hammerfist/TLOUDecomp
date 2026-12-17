// TU 447, 0x4199c0..0x41c564, 63 functions. No source path.
// Reconstructed by netlead.
// Between net-info.cpp and net-event-pickup.cpp. The event names and
// virtual slots below follow the net-event factory and vtables.
#include "unk/net-melee-packet.h"

// NetEventSetMeleeHistory
// @func 0x0041a4c0
void sub_041a4c0(void* data)
{
    auto* p = (Unk_MeleePacket*)data;
    p->init(vt_14b2f00,0x50,false);
    p->at<bool>(0x14) = false;
    p->at<U32>(0x18) = 0;
}

// @func 0x0041a500
void sub_041a500(Unk_MeleePacket* p, Process* source, U32 key, U32 value)
{
    sub_041a4c0(p);
    p->at<U32>(0x1c) = key;
    p->at<U32>(0x20) = value;
    p->setSource(source);
}

// @func 0x0041a580
void sub_041a580(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bff920(&p->at<bool>(0x14));
    p->at<U32>(0x18) = bs->sub_0bfe560(p->at<bool>(0x14) ? 13 : 32);
    bs->sub_0c00d50(&p->at<U32>(0x1c));
    bs->sub_0bff9e0(&p->at<I32>(0x20));
}

// @func 0x0041a5e0
void sub_041a5e0(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe6b0(p->at<bool>(0x14));
    bs->sub_0bfe4b0(p->at<U32>(0x18),p->at<bool>(0x14) ? 13 : 32,true);
    bs->sub_0c00d40(p->at<U32>(0x1c));
    bs->sub_0bfedb0(p->at<I32>(0x20));
}

// @func 0x0041a640
void sub_041a640(Unk_MeleePacket* p, Unk_NetEventConnection*)
{
    if (Process* actor = Unk_MeleeResolve(p->at<U32>(0x18))) {
        void* history = Unk_NetVSlot<void*(*)(Process*)>(actor,0x818)(actor);
        sub_05c1e90(history,p->at<U32>(0x1c),p->at<U32>(0x20),actor,false);
    }
}

// @func 0x0041a730
void sub_041a730(void* source, U32 key, U32 value)
{
    auto* p = Unk_NewMeleePacket(0x28);
    sub_041a500(p,(Process*)source,key,value);
    sub_03f6e70(g_15d5d40,p);
    Unk_ReleaseMeleePacket(p);
}

// NetEventResetMeleeHistory
// @func 0x0041a850
void sub_041a850(void* data)
{
    auto* p = (Unk_MeleePacket*)data;
    p->init(vt_14b2f58,0x51,false);
    p->at<bool>(0x14) = false;
    p->at<U32>(0x18) = 0;
}

// @func 0x0041a890
void sub_041a890(Unk_MeleePacket* p, Process* source)
{
    sub_041a850(p);
    p->setSource(source);
}

// @func 0x0041a910
void sub_041a910(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bff920(&p->at<bool>(0x14));
    p->at<U32>(0x18) = bs->sub_0bfe560(p->at<bool>(0x14) ? 13 : 32);
}

// @func 0x0041a950
void sub_041a950(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe6b0(p->at<bool>(0x14));
    bs->sub_0bfe4b0(p->at<U32>(0x18),p->at<bool>(0x14) ? 13 : 32,true);
}

// @func 0x0041a990
void sub_041a990(Unk_MeleePacket* p, Unk_NetEventConnection*)
{
    if (Process* actor = Unk_MeleeResolve(p->at<U32>(0x18))) {
        void* history = Unk_NetVSlot<void*(*)(Process*)>(actor,0x818)(actor);
        sub_05c1dc0(history,actor,false);
    }
}

// @func 0x0041aa70
void sub_041aa70(void* source)
{
    auto* p = Unk_NewMeleePacket(0x20);
    sub_041a890(p,(Process*)source);
    sub_03f6e70(g_15d5d40,p);
    Unk_ReleaseMeleePacket(p);
}

// NetEventMeleeAssist
// @func 0x0041bd20
void sub_041bd20(void* data)
{
    auto* p = (Unk_MeleePacket*)data;
    p->init(vt_14b3060,0x52,true);
    p->at<U32>(0x14)=0;
    p->at<U32>(0x18)=0;
    p->at<U32>(0x1c)=0;
}

// @func 0x0041bd60
void sub_041bd60(Unk_MeleePacket* p, U32 a, U32 b, const U32* frame)
{
    p->init(vt_14b3060,0x52,true);
    p->at<U32>(0x14) = a;
    p->at<U32>(0x18) = b;
    p->at<U32>(0x1c) = *frame;
}

// @func 0x0041bda0
void sub_041bda0(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(13);
    p->at<U32>(0x18) = bs->sub_0bfe560(13);
    bs->sub_0bffb70(&p->at<U32>(0x1c));
}

// @func 0x0041bde0
void sub_041bde0(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),13,true);
    bs->sub_0bfe4b0(p->at<U32>(0x18),13,true);
    bs->sub_0bff910(&p->at<I32>(0x1c));
}

// @func 0x0041be30
void sub_041be30(Unk_MeleePacket* p, Unk_NetEventConnection*)
{
    auto* a = sub_03f1850(g_15d5d40,p->at<U32>(0x14));
    auto* b = sub_03f1850(g_15d5d40,p->at<U32>(0x18));
    if (a && b) {
        // The tracker's handle is resolved by reference [V 0x41be85].
        Process* actor = sub_049c950(Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&a->field_08));
        if (actor) {
            U32 index = *(U32*)((U8*)actor+0x27d4);
            ((U32*)((U8*)b+0x6c4))[index] = p->at<U32>(0x1c);
        }
    }
    if (g_151f734[0x22])
        Unk_MeleeTrace(6);
}

// @func 0x0041bf50
void sub_041bf50(Unk_NetPlayerTracker* a, Unk_NetPlayerTracker* b)
{
    if (!a || !b)
        return;
    if (g_151f734[0x22])
        Unk_MeleeTrace(2);
    auto* p = Unk_NewMeleePacket(0x20);
    U32 first = a->vf_00();
    U32 second = b->vf_00();
    U32 frame = *(U32*)(g_15c2aa0+0x10)+300;
    sub_041bd60(p,first,second,&frame);
    sub_03f72e0(g_15d5d40,p,a->vf_00());
    Unk_ReleaseMeleePacket(p);
}

// @func 0x0041c090
void sub_041c090(Unk_NetPlayerTracker* a, Unk_NetPlayerTracker* b)
{
    if (!a || !b)
        return;
    if (g_151f734[0x22])
        Unk_MeleeTrace(2);
    auto* p = Unk_NewMeleePacket(0x20);
    U32 first = a->vf_00();
    U32 second = b->vf_00();
    U32 frame = 0;
    sub_041bd60(p,first,second,&frame);
    sub_03f72e0(g_15d5d40,p,a->vf_00());
    Unk_ReleaseMeleePacket(p);
}

// NetEventMeleeBlock
// @func 0x0041c1c0
void sub_041c1c0(void* data)
{
    auto* p = (Unk_MeleePacket*)data;
    p->init(vt_14b30b8,0x53,true);
    p->at<U32>(0x14) = 0;
    p->at<U32>(0x18) = 0;
}

// @func 0x0041c1f0
void sub_041c1f0(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(13);
    bs->sub_0bffb70(&p->at<U32>(0x18));
}

// @func 0x0041c220
void sub_041c220(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),13,true);
    bs->sub_0bff910(&p->at<I32>(0x18));
}

// @func 0x0041c260
void sub_041c260(Unk_MeleePacket* p, Unk_NetEventConnection*)
{
    auto* t = sub_03f1850(g_15d5d40,p->at<U32>(0x14));
    if (!t || g_151f734[0x22])
        Unk_MeleeTrace(6);
    if (t)
        *(I32*)((U8*)t+0x6c0) = p->at<I32>(0x18);
}

// @func 0x0041c2e0
void sub_041c2e0(Unk_MeleePacket* p, U32 id, const I32* frame)
{
    p->at<U32>(0x14) = id;
    p->at<I32>(0x18) = *frame;
}

// @func 0x0041c2f0
void sub_041c2f0(Unk_NetPlayerTracker* t, const I32* frame)
{
    if (!t)
        return;
    if (g_151f734[0x22])
        Unk_MeleeTrace(2);
    auto* p = Unk_NewMeleePacket(0x20);
    sub_041c1c0(p);
    // Q14: *frame is read before the id is stored (0x41c3a3), so this is not sub_041c2e0 inlined.
    U32 id = t->vf_00();
    I32 value = *frame;
    p->at<U32>(0x14) = id;
    p->at<I32>(0x18) = value;
    *(I32*)((U8*)t+0x6c0) = *frame;
    sub_03f6e70(g_15d5d40,p);
    Unk_ReleaseMeleePacket(p);
}

// Paired destructor slots. Each complete destructor is a single ret.
// Each deleting destructor is a tail jump to operator delete.
// @func 0x0041c410
void sub_041c410(void*) {}

// @func 0x0041c420
void sub_041c420(void* p) { ::operator delete(p); }

// @func 0x0041c430
void sub_041c430(void*) {}

// @func 0x0041c440
void sub_041c440(void* p) { ::operator delete(p); }

// @func 0x0041c450
void sub_041c450(void*) {}

// @func 0x0041c460
void sub_041c460(void* p) { ::operator delete(p); }

// @func 0x0041c470
void sub_041c470(void*) {}

// @func 0x0041c480
void sub_041c480(void* p) { ::operator delete(p); }

// @func 0x0041c490
void sub_041c490(void*) {}

// @func 0x0041c4a0
void sub_041c4a0(void* p) { ::operator delete(p); }

// @func 0x0041c4b0
void sub_041c4b0(void*) {}

// @func 0x0041c4c0
void sub_041c4c0(void* p) { ::operator delete(p); }

// @func 0x0041c4d0
void sub_041c4d0(void*) {}

// @func 0x0041c4e0
void sub_041c4e0(void* p) { ::operator delete(p); }

// @func 0x0041a230
void sub_041a230(Unk_MeleePacket* p)
{
    if (p->at<U32>(0x14) & 1)
        sub_03f1850(g_15d5d40,p->at<U32>(0x18));
    if (p->at<U32>(0x14) & 2)
        sub_03f1850(g_15d5d40,p->at<U32>(0x1c));
    if (g_151f734[0x22]) {
        sub_03eb320(g_15d5d40,p->at<U32>(0x20));
        Unk_MeleeTrace(1);
    }
}

// @func 0x0041a2b0
void sub_041a2b0(Unk_NetAttack* p) { sub_003c7e0(p); }

// @func 0x0041b7c0
bool sub_041b7c0(Unk_MeleePacket* p)
{
    return (I32)(*(U32*)((U8*)g_156a480+0x250)-p->at<U32>(0x104)) > 1499;
}

// NetEventAbortMelee
// @func 0x0041b910
void sub_041b910(void* data)
{
    auto* p = (Unk_MeleePacket*)data;
    p->init(vt_14b3008,0x4e,true);
    p->at<bool>(0x14) = false;
    p->at<U32>(0x18) = 0;
    sub_05e2ff0(&p->at<U32>(0x1c));
}

// @func 0x0041b950
void sub_041b950(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bff920(&p->at<bool>(0x14));
    p->at<U32>(0x18) = bs->sub_0bfe560(p->at<bool>(0x14) ? 13 : 32);
    Unk_ReadActionPair(bs,&p->at<U32>(0x1c));
}

// @func 0x0041b9d0
void sub_041b9d0(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe6b0(p->at<bool>(0x14));
    bs->sub_0bfe4b0(p->at<U32>(0x18),p->at<bool>(0x14) ? 13 : 32,true);
    bs->sub_0bfedb0(p->at<I32>(0x1c));
    bs->sub_0bfeb40(p->at<U32>(0x20));
}

// @func 0x0041ba30
void sub_041ba30(Unk_MeleePacket* p, Unk_NetEventConnection*)
{
    U32 id = p->at<U32>(0x18);
    Process* actor = nullptr;
    bool found = false;
    if (p->at<U8>(0x14)) {
        if (auto* t = sub_03f1850(g_15d5d40,id)) {
            found = true;
            actor = Unk_ProcessFromHandle(t->field_08,t->field_10);
        }
    } else if (auto* h = sub_03f5870(g_15d5d40,id)) {
        found = true;
        actor = Unk_ProcessFromHandle(*h);
    }
    if (found && g_151f734[0x22])
        Unk_MeleeTrace(6);
    if (actor) {
        auto* sync = Unk_NetVSlot<ProcessCharacterSyncNew*(*)(Process*)>(actor,0x7f8)(actor);
        if (sync) {
            U32* pair = (U32*)((U8*)sync+0x3b0);
            if (sub_05d4220(pair) && sub_05e3010(pair,&p->at<U32>(0x1c)))
                sub_04b9c70(sync,actor);
        }
    }
    Unk_MeleeTrace(6);
}

// @func 0x0041bb90
void sub_041bb90(Unk_MeleePacket* p, Process* actor, const void* pair)
{
    // Q14: one constant store of +0x14 per branch, as in the image (0x41bbca, 0x41bbe2).
    bool player = Unk_IsNetPlayerBase(actor);
    decltype(sub_03f4800(g_15d5d40,actor)) t = nullptr;
    if (player) {
        p->at<bool>(0x14) = true;
        t = sub_03f4800(g_15d5d40,actor);
    } else {
        p->at<bool>(0x14) = false;
    }
    if (!player || t) {
        p->at<U32>(0x18) = player ? t->vf_00() : *(U32*)((U8*)actor+0xa8);
        if (g_151f734[0x22])
            Unk_MeleeTrace(2);
    }
    __builtin_memcpy(&p->at<U32>(0x1c),pair,8);
}

// @func 0x0041bc30
void sub_041bc30(Character* actor, void* pair)
{
    if (!actor)
        return;
    auto* p = Unk_NewMeleePacket(0x28);
    sub_041b910(p);
    sub_041bb90(p,(Process*)actor,pair);
    sub_03f6e70(g_15d5d40,p);
    Unk_ReleaseMeleePacket(p);
}

// @func 0x0041c4f0
void sub_041c4f0(Unk_NetAttack* p)
{
    sub_003c7e0(p);
    ::operator delete(p);
}

// @func 0x0041c510
void* sub_041c510(const U8* source)
{
    U8* copy = (U8*)::operator new(0x890);
    sub_0032b70(copy,source);
    *(void***)copy = vt_14b3110+2;
    __builtin_memcpy(copy+0x87c,source+0x87c,14);
    return copy;
}

// NetEventAttackMeleeDamage. The explicit constructor clears flag C,
// whereas the factory constructor sets it.
// @func 0x004199c0
void sub_04199c0(void* data)
{
    auto* p = (Unk_MeleePacket*)data;
    p->init(vt_14b2ea8,0x4f,true);
    p->at<U32>(0x14)=0;
    p->at<U32>(0x28)=0;
    sub_05e2ff0(&p->at<U32>(0x34));
}

// @func 0x00419a00
void sub_0419a00(Unk_MeleePacket* p, Unk_NetAttack* info, Process* a, Process* b)
{
    p->init(vt_14b2ea8,0x4f,true);
    p->flagC = false;
    p->at<U32>(0x14)=0;
    p->at<U32>(0x28)=0;
    sub_05e2ff0(&p->at<U32>(0x34));
    if (auto* t = sub_03f4800(g_15d5d40,a)) {
        p->at<U32>(0x14) |= 1;
        p->at<U32>(0x18) = t->vf_00();
    } else {
        p->at<U32>(0x18) = *(U32*)((U8*)a+0xa8);
    }
    if (info->field_878 & 1)
        p->at<U32>(0x14) |= 16;
    U8* data = (U8*)info;
    if (auto* t = sub_03f4800(g_15d5d40,b)) {
        p->at<U32>(0x14) |= 2;
        p->at<U32>(0x1c) = t->vf_00();
        *(U32*)((U8*)t+0x23c) = *(U32*)(data+0x854);
        p->at<U8>(0x30) = sub_03809a0((U8*)t+0x5b4);
    } else {
        p->at<U32>(0x1c) = *(U32*)((U8*)b+0xa8);
    }
    p->at<U32>(0x20) = sub_03eb250(g_15d5d40,info->m_sourceWeaponId);
    p->at<U32>(0x24) = info->m_damage;
    p->at<U32>(0x28) = *(U32*)(data+0x854);
    p->at<U32>(0x2c) = *(U32*)(data+0x87c);
    __builtin_memcpy(&p->at<U32>(0x34),data+0x880,8);
    p->at<U8>(0x3c) = data[0x888];
    p->at<bool>(0x3d) = (info->field_878 & 8) != 0;
    p->at<bool>(0x3e) = (info->field_878 & 16) != 0;
}

// @func 0x00419b60
void sub_0419b60(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    p->at<U32>(0x14) = bs->sub_0bfe560(7);
    p->at<U32>(0x18) = bs->sub_0bfe560(p->at<U32>(0x14)&1 ? 13 : 32);
    p->at<U32>(0x1c) = bs->sub_0bfe560(p->at<U32>(0x14)&2 ? 13 : 32);
    p->at<U32>(0x20) = bs->sub_0bfe560(7);
    bs->sub_0bff9c0(&p->at<U32>(0x24));
    bs->sub_0bffb70(&p->at<U32>(0x28));
    bs->sub_0bff940(&p->at<U8>(0x30));
    bs->sub_0c00d50(&p->at<U32>(0x2c));
    Unk_ReadActionPair(bs,&p->at<U32>(0x34));
    bs->sub_0bff940(&p->at<U8>(0x3c));
    bs->sub_0bff920(&p->at<bool>(0x3d));
    bs->sub_0bff920(&p->at<bool>(0x3e));
}

// @func 0x00419c70
void sub_0419c70(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->at<U32>(0x14),7,true);
    bs->sub_0bfe4b0(p->at<U32>(0x18),p->at<U32>(0x14)&1 ? 13 : 32,true);
    bs->sub_0bfe4b0(p->at<U32>(0x1c),p->at<U32>(0x14)&2 ? 13 : 32,true);
    bs->sub_0bfe4b0(p->at<U32>(0x20),7,true);
    bs->sub_0bfeb40(p->at<U32>(0x24));
    bs->sub_0bff910(&p->at<I32>(0x28));
    bs->sub_0bfe770(p->at<U8>(0x30));
    bs->sub_0c00d40(p->at<U32>(0x2c));
    bs->sub_0bfedb0(p->at<I32>(0x34));
    bs->sub_0bfeb40(p->at<U32>(0x38));
    bs->sub_0bfe770(p->at<U8>(0x3c));
    bs->sub_0bfe6b0(p->at<bool>(0x3d));
    bs->sub_0bfe6b0(p->at<bool>(0x3e));
}

// @func 0x00419d70
void sub_0419d70(Unk_MeleePacket* p, Unk_NetEventConnection*)
{
    auto* victim = sub_03f1850(g_15d5d40,p->at<U32>(0x1c));
    U32 weapon = sub_03eb320(g_15d5d40,p->at<U32>(0x20));
    if ((p->at<U32>(0x14)&3)==3 && victim && victim->vf_18()) {
        if (auto* t = sub_03f1850(g_15d5d40,p->at<U32>(0x18))) {
            U32& slot = *(U32*)((U8*)victim+0x1e4);
            ((U32*)((U8*)t+0x21c))[slot] += p->at<U32>(0x24);
            ((U32*)((U8*)t+0x224))[slot] = weapon;
            ((U32*)((U8*)t+0x22c))[slot] = p->at<U32>(0x28);
            if (*(U32*)((U8*)t+0x1e4)==1)
                t = sub_03f02f0(g_15d5d40,t);
            ((U8*)t)[0x638+slot] = p->at<U8>(0x30);
        }
    }
    if (g_151f734[0x20])
        sub_041a230(p);
    alignas(16) U8 data[0x890];
    auto* info = (Unk_NetAttack*)data;
    sub_003c350(info,1);
    *(void***)data = vt_14b3110+2;
    *(U32*)(data+0x87c) = 0;
    sub_05e2ff0(data+0x880);
    data[0x889] &= 0xc0;
    info->m_sourceWeaponId = weapon;
    *(U32*)(data+0x854) = p->at<U32>(0x28);
    *(U32*)(data+0x87c) = p->at<U32>(0x2c);
    info->m_damage = p->at<U32>(0x24);
    *(U32*)(data+0xb4) = 1;
    *(U32*)(data+0x108) = info->m_damage;
    __builtin_memcpy(data+0x880,&p->at<U32>(0x34),8);
    data[0x888] = p->at<U8>(0x3c);
    info->field_878 = (info->field_878 & 0xe3) |
        (p->at<bool>(0x3d) ? 8 : 0) | (p->at<bool>(0x3e) ? 16 : 0);

    Process* attacker = nullptr;
    if (p->at<U32>(0x14) & 1) {
        *(U32*)(data+0x850) = p->at<U32>(0x18);
        if (auto* t = sub_03f1850(g_15d5d40,p->at<U32>(0x18)))
            attacker = Unk_ProcessFromHandle(t->field_08,t->field_10);
        else
            Unk_MeleeTrace(6);
    } else {
        attacker = Unk_MeleeObject(p->at<U32>(0x18));
    }
    auto handle = Unk_NetHandleOf(attacker);
    info->m_attackerRec = handle.m_pRec;
    info->m_attackerId = handle.m_id;
    Process* target = nullptr;
    if (p->at<U32>(0x14) & 2) {
        if (auto* t = sub_03f1850(g_15d5d40,p->at<U32>(0x1c))) {
            sub_0388940(t);
            target = Unk_ProcessFromHandle(t->field_08,t->field_10);
            *(U32*)((U8*)t+0x240) = p->at<U32>(0x28);
        }
    } else {
        target = Unk_MeleeObject(p->at<U32>(0x1c));
    }
    if (p->at<U32>(0x14) & 16)
        info->field_878 |= 1;
    if (target)
        sub_003c800(info,target->m_pHandle,target->field_8c);
    sub_003c7e0(info);
}

// @func 0x0041a2c0
void sub_041a2c0(Unk_NetAttack* info, NetCharacter* target)
{
    Process* actor = Unk_ProcessFromHandle(info->m_attackerRec,info->m_attackerId);
    if (!actor || !target)
        return;
    auto* p = Unk_NewMeleePacket(0x40,16);
    sub_0419a00(p,info,actor,(Process*)target);
    U32 bit = *(U32*)(g_156feb0+0x14);
    U8* type = *(U8**)((U8*)target+0x38);
    if ((((U64*)(type+0x20))[bit >> 6] >> (bit & 63)) & 1) {
        if (Unk_NetVSlot<bool(*)(NetCharacter*)>(target,0x6c0)(target))
            p->at<U32>(0x24) = 100000;
        else if (sub_03f3780(g_15d5d40))
            p->at<U32>(0x24) = 0;
    }
    sub_03f6e70(g_15d5d40,p);
    if (g_151f734[0x20])
        sub_041a230(p);
    Unk_ReleaseMeleePacket(p);
}

// NetEventStartMelee
// @func 0x0041ab70
void sub_041ab70(void* data)
{
    auto* p = (Unk_MeleePacket*)data;
    p->init(vt_14b2fb0,0x4d,true);
    new ((U8*)p+0x20) BoundFrame;
    new ((U8*)p+0x80) BoundFrame;
    p->at<U32>(0x104) = 0;
    sub_05e2ff0(&p->at<U32>(0x10c));
    p->at<bool>(0xed)=false;
    p->at<bool>(0xf4)=false;
    p->at<U32>(0xe4) = 0;
}

// @func 0x0041abf0
void sub_041abf0(Unk_MeleePacket* p, Unk_Action598* action)
{
    U8* data = (U8*)action;
    for (int i=0; i<3; ++i) {
        auto* actor = *(Process**)(data+0xc8+8*i);
        U32 type = actor ? *(U32*)((U8*)actor+0x30) : 0;
        bool player = type==0xa5a63e9b || type==0xf2c86c22;
        p->at<bool>(i ? 0xec+8*i : 0xed) = player;
        U32 id = 0;
        if (player) {
            if (auto* t = sub_03f4800(g_15d5d40,actor))
                id = t->vf_00();
        } else if (actor) {
            id = *(U32*)((U8*)actor+0xa8);
        }
        p->at<U32>(0xf0+8*i) = id;
    }
    p->at<BoundFrame>(0x20) = *(BoundFrame*)data;
    p->at<BoundFrame>(0x80) = *(BoundFrame*)(data+0x60);
    p->at<U8>(0xec) = data[0xc0];
    p->at<U32>(0xe0) = *action->record;
    p->at<U32>(0xe4) = *(U32*)(data+0xe8);
    p->at<float>(0xe8) = *(float*)(data+0xec);
    p->at<U32>(0x104) = *(U32*)((U8*)g_156a480+0x250);
    __builtin_memcpy(&p->at<U32>(0x10c),data+0x128,8);
    if (auto* t = GetMeNetPlayerTracker(g_15d5d40,0))
        p->at<U32>(0x108) = t->vf_00();
}

// @func 0x0041ade0
void sub_041ade0(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    for (int i=0; i<3; ++i) {
        bool& player = p->at<bool>(i ? 0xec+8*i : 0xed);
        bs->sub_0bff920(&player);
        p->at<U32>(0xf0+8*i) = bs->sub_0bfe560(player ? 13 : 32);
    }
    sub_037cf60(bs,&p->at<BoundFrame>(0x20));
    sub_037cf60(bs,&p->at<BoundFrame>(0x80));
    bs->sub_0c00d50(&p->at<U32>(0xe0));
    bs->sub_0c00d50(&p->at<U32>(0xe4));
    bs->sub_0bffa00(&p->at<float>(0xe8));
    bs->sub_0bff920(&p->at<bool>(0xec));
    bs->sub_0bffb70(&p->at<U32>(0x104));
    bs->sub_0bff9c0(&p->at<U32>(0x108));
    Unk_ReadActionPair(bs,&p->at<U32>(0x10c));
}

// @func 0x0041af50
void sub_041af50(Unk_MeleePacket* p, Unk_BitStream* bs)
{
    for (int i=0; i<3; ++i) {
        bool& player = p->at<bool>(i ? 0xec+8*i : 0xed);
        bs->sub_0bfe6b0(player);
        bs->sub_0bfe4b0(p->at<U32>(0xf0+8*i),player ? 13 : 32,true);
    }
    sub_037cdc0(bs,&p->at<BoundFrame>(0x20));
    sub_037cdc0(bs,&p->at<BoundFrame>(0x80));
    bs->sub_0c00d40(p->at<U32>(0xe0));
    bs->sub_0c00d40(p->at<U32>(0xe4));
    bs->sub_0bff020(p->at<float>(0xe8));
    bs->sub_0bfe6b0(p->at<bool>(0xec));
    bs->sub_0bff910(&p->at<I32>(0x104));
    bs->sub_0bfeb40(p->at<U32>(0x108));
    bs->sub_0bfedb0(p->at<I32>(0x10c));
    bs->sub_0bfeb40(p->at<U32>(0x110));
}

// @func 0x0041b0a0
// INFERRED: returns void* like the checked downcast it tail-calls [V 0x41b1eb].
void* sub_041b0a0(Unk_MeleePacket*, bool player, U32 id)
{
    if (player) {
        if (auto* t = sub_03f1850(g_15d5d40,id)) {
            // field_08/field_10 form the tracker's handle; resolved by reference [V 0x41b0dd].
            return Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&t->field_08);
        }
    } else if (id) {
        if (auto* h = sub_03f5870(g_15d5d40,id))
            return sub_07be670(Unk_ProcessFromHandle(*h));
    }
    return nullptr;
}

// @func 0x0041b200
void sub_041b200(Unk_MeleePacket* p, Unk_NetEventConnection*)
{
    if (Unk_NetVSlot<bool(*)(void*)>(p,0x38)(p))
        return;
    Unk_Action598 action;
    sub_05e38e0(&action);
    auto* data = (U8*)&action;
    data[0x110] = 1;
    data[0xc0] = p->at<U8>(0xec);
    auto* frames = (BoundFrame*)data;
    frames[0].SetLocatorWs(p->at<BoundFrame>(0x20).GetLocatorWs());
    frames[1].SetLocatorWs(p->at<BoundFrame>(0x80).GetLocatorWs());
    float& time = *(float*)(data+0xec);
    time = p->at<float>(0xe8);
    auto* record = (U8*)LookupPointer(p->at<U32>(0xe0));
    action.record = (U32*)record;
    *(U32*)(data+0x11c) = p->at<U32>(0x104);
    *(U32*)(data+0x120) = p->at<U32>(0x108);
    auto** actors = (Process**)(data+0xc8);
    for (int i=0; i<3; ++i)
        actors[i] = (Process*)sub_041b0a0(p,p->at<bool>(i ? 0xec+8*i : 0xed),p->at<U32>(0xf0+8*i));
    Unk_NormalizeNetFrame(frames);
    Unk_NormalizeNetFrame(frames+1);
    __builtin_memcpy(data+0x128,&p->at<U32>(0x10c),8);
    if (g_151f734[0x22])
        Unk_MeleeTrace(6);
    bool valid = true;
    for (int i=0; i<3; ++i)
        if (p->at<U32>(0xf0+8*i) && !actors[i])
            valid = false;
    if (valid) {
        for (int i=0; i<2; ++i) {
            if (!actors[i] || !*(void**)(record+0x20+8*i))
                continue;
            // Both branches check the NPC state of the first participant.
            if (Unk_NpcBeforeFrame(actors[0],p->at<I32>(0x104)))
                valid = false;
            if (valid)
                valid = Unk_CheckSyncAction(actors[i],p,actors[2]!=nullptr,i!=0);
        }
    }
    if (!valid) {
        if (g_151f734[0x22])
            Unk_MeleeTrace(6);
        return;
    }
    if (record[0x1a]&2) {
        I32 elapsed = (I32)(*(U32*)(g_15c2aa0+0x10)-p->at<U32>(0x104));
        time += (elapsed/300.0f*30.0f)*sub_05d2300(record);
        Unk_MeleeTrace(1);
    }
    if (p->at<U32>(0xe4) && sub_0418770(g_15dee08)) {
        if (auto* npc = sub_0095ba0(actors[0]))
            if (auto* magnet = sub_05b1b60(actors[1]))
                sub_05b2d60(magnet,p->at<U32>(0xe4),(Process*)npc);
    }
    sub_05dfc70(&action);
}

// @func 0x0041b7e0
void sub_041b7e0(Unk_Action598* action)
{
    auto* p = Unk_NewMeleePacket(0x120,16);
    sub_041ab70(p);
    sub_041abf0(p,action);
    sub_03f6e70(g_15d5d40,p);
    Unk_ReleaseMeleePacket(p,false);
    if (g_151f734[0x22])
        Unk_MeleeTrace(2);
    PopAllocator();
}
