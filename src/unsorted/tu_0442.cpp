// TU 442, 0x414650..0x416135, 40 functions. No source path.
// Reconstructed by netlead.
// Between net-character-event-handler.cpp and net-info.cpp. Event names
// from g_14b1150, indices 47..49. Frame counters run at 300 ticks/s.
#include "unk/net-revive.h"

// @func 0x00414650
void sub_0414650(void* data,U32 config)
{
    auto* g = (Unk_ReviveGroup*)data;
    g->config = config;
    g->completed = 0;
    g->start = Unk_ReviveFrame();
    g->pause = 0;
    g->count = 0;
}

// @func 0x00414680
void sub_0414680(void* data)
{
    auto* g = (Unk_ReviveGroup*)data;
    g->start = Unk_ReviveFrame();
    g->pause = 0;
    g->count = 0;
}

// @func 0x004146a0
int sub_04146a0(const Unk_ReviveGroup* g,U32 id)
{
    // Q14: Use this loop form to match the index and address calculation.
    for (size_t i=0; i<g->count; ++i)
        if (g->members[i].id==id)
            return i;
    return -1;
}

// @func 0x004146d0
void sub_04146d0(Unk_ReviveGroup* g,U32 id)
{
    if (sub_04146a0(g,id)>=0)
        return;
    auto& member = g->members[g->count++];
    member.id = id;
    member.frame = Unk_ReviveFrame();
    if (g->start>g->pause)
        g->pause = Unk_ReviveFrame();
}

// @func 0x00414730
void sub_0414730(Unk_ReviveGroup* g,U32 id)
{
    int index = sub_04146a0(g,id);
    if (index>=0) {
        if (g->config)
            LookupPointer(g->config);
        for (U32 i=index; i<g->count-1; ++i)
            g->members[i] = g->members[i+1];
        --g->count;
    }
    if (!g->count && g->start<g->pause) {
        g->start = g->start-g->pause+Unk_ReviveFrame();
        g->pause = 0;
    }
}

// @func 0x004147f0
const void* sub_04147f0(const void* data)
{
    U32 id = ((const Unk_ReviveGroup*)data)->config;
    return id ? LookupPointer(id) : nullptr;
}

// @func 0x00414810
void sub_0414810(void* data)
{
    auto* g = (Unk_ReviveGroup*)data;
    for (U32 i=0; i<g->count; ++i) {
        if (auto* actor = Unk_ReviveActor(g->members[i].id)) {
            void* body = *(void**)((U8*)actor+0x210);
            if (body)
                sub_091dd60(body,7);
        }
    }
    g->count = 0;
    g->pause = 0;
}

// @func 0x00414900
void sub_0414900(void* data, Character* target)
{
    auto* g = (Unk_ReviveGroup*)data;
    auto* self = *(U32*)((U8*)target+0x30)==0xa5a63e9b ?
        sub_03f42e0(g_15d5d40,(Process*)target) : nullptr;
    U32 first = 0;
    for (U32 i=0; i<g->count; ++i) {
        auto* t = sub_03f1850(g_15d5d40,g->members[i].id);
        if (!t || (self && t->vf_00()==self->vf_00()))
            continue;
        U32 credit = first ? 0x7156fd68 : 0x5c21d694;
        if (!first)
            first = t->vf_00();
        sub_0414a80(g->members[i].id,credit,g->completed);
    }
    sub_0414b90((Process*)target,first);
    ++g->completed;
}

// @func 0x00414a80
void sub_0414a80(U32 id,U32 credit,U32 completed)
{
    auto* p = Unk_AllocRevive(0x28);
    sub_0415e50(p,id,credit,completed);
    if (sub_03f3780(g_15d5d40)) {
        sub_0415f50(p);
        p->local();
    } else {
        sub_03f7660(g_15d5d40,p);
    }
    p->release();
}

// @func 0x00414b90
void sub_0414b90(Process* actor,U32 member)
{
    auto* p = Unk_AllocRevive(0x28);
    sub_0415950(p);
    sub_0415d90(p,actor,member);
    sub_03f6e70(g_15d5d40,p);
    p->local();
    p->release();
}

// @func 0x00414cb0
float sub_0414cb0(void* data,U32 buff,float (*apply)(float,float),float base)
{
    auto* g = (Unk_ReviveGroup*)data;
    if (g->count) {
        auto* actor = Unk_ReviveActor(g->members[0].id);
        if (actor && g_151dbf8.sub_038d380(buff,Unk_NetHandleOf(actor),nullptr)) {
            float value = g_151dbf8.sub_038d490(buff,Unk_NetHandleOf(actor),base,nullptr);
            return apply(base,value);
        }
    }
    return base;
}

// @func 0x00414dd0
bool sub_0414dd0(void* data) { return sub_0414df0(data)>=1.0f; }

// @func 0x00414df0
float sub_0414df0(void* data)
{
    auto* g = (Unk_ReviveGroup*)data;
    const auto* config = (const float*)sub_04147f0(g);
    float elapsed = 0;
    for (U32 i=0; i<g->count; ++i) {
        float weight = 1-Unk_ReviveClamp(i*config[4],config[5]);
        elapsed += weight*((Unk_ReviveFrame()-g->members[i].frame)/300.0f);
    }
    float duration = config[2];
    float scale = sub_0414cb0(data,0x3158c28c,sub_0389560,1.0f);
    return Unk_ReviveClamp(elapsed/(duration*scale));
}

// @func 0x00414ff0
float sub_0414ff0(Unk_ReviveGroup* g)
{
    const auto* config = (const float*)LookupPointer(g->config);
    float factor = 1-Unk_ReviveClamp(g->completed*config[6],config[7]);
    float duration = config[1];
    return g_151dbf8.sub_038d6a0(0x9986f7ff,0,1.0f,nullptr)*duration*factor;
}

// @func 0x00415070
bool sub_0415070(void* data)
{
    auto* g = (Unk_ReviveGroup*)data;
    if (g_151f734[0xd6] || g->count)
        return false;
    float elapsed = (Unk_ReviveFrame()-g->start)/300.0f;
    return elapsed>sub_0414ff0(g);
}

// @func 0x00415140
bool sub_0415140(void* data)
{
    auto* g = (Unk_ReviveGroup*)data;
    if (g->count)
        return false;
    float elapsed = (Unk_ReviveFrame()-g->start)/300.0f;
    float duration = *(const float*)LookupPointer(g->config);
    return elapsed>g_151dbf8.sub_038d6a0(0x3590f728,0,0.0f,nullptr)*duration;
}

// @func 0x004151c0
float sub_04151c0(void* data)
{
    auto* g = (Unk_ReviveGroup*)data;
    const I32 now = Unk_ReviveFrame();   // read in both cases [V 0x4151dc]
    const I32 start = g->start;
    I32 end = g->pause>start ? g->pause : now;
    float elapsed = (end-start)/300.0f;
    return Unk_ReviveClamp(elapsed/sub_0414ff0(g));
}

// NetEventRevive
// @func 0x00415290
void sub_0415290(void* data)
{
    auto* p = (Unk_RevivePacket*)data;
    p->init(vt_14b2b28,47);
    p->state = {false,false};
    p->id=0;
    p->other=0;
}

// @func 0x004152d0
void sub_04152d0(Unk_RevivePacket* p,Process* actor,U32 member,bool remove)
{
    p->init(vt_14b2b28,47);
    p->id = 0;
    p->other = member;
    p->state.player = false;
    p->state.remove = remove;
    if (Unk_TypeRecordIsA(*(void**)((U8*)actor+0x38), g_156feb0)) {
        p->state.player = false;   // stored again [V 0x415336]
        p->id = *(U32*)((U8*)actor+0xa8);
    } else {
        p->state.player = true;
        if (auto* t = sub_03f4800(g_15d5d40,actor))
            p->id = t->vf_00();
    }
}

// @func 0x00415370
void sub_0415370(Unk_RevivePacket* p, Unk_BitStream* bs)
{
    // Q14: file-local view of the packet with the two flags as direct members, so each address is
    // formed from the packet itself [V 0x41537d, 0x4153b4].
    struct FlagPacket { void** table; U8 head[8]; U32 owner, id, other; bool player, remove; };
    auto* q = (FlagPacket*)p;
    bs->sub_0bff920(&q->player);
    p->id = bs->sub_0bfe560(q->player ? 13 : 32);
    p->other = bs->sub_0bfe560(13);
    bs->sub_0bff920(&q->remove);
}

// @func 0x004153d0
void sub_04153d0(Unk_RevivePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe6b0(p->state.player);
    bs->sub_0bfe4b0(p->id,p->state.player ? 13 : 32,true);
    bs->sub_0bfe4b0(p->other,13,true);
    bs->sub_0bfe6b0(p->state.remove);
}

// @func 0x00415820
void sub_0415820(void* actor,U32 member,bool remove)
{
    if (!actor)
        return;
    auto* p = Unk_AllocRevive(0x20);
    sub_04152d0(p,(Process*)actor,member,remove);
    sub_03f6e70(g_15d5d40,p);
    p->local();
    p->release();
}

// NetEventReviveFinished
// @func 0x00415950
void sub_0415950(void* data)
{
    auto* p = (Unk_RevivePacket*)data;
    p->init(vt_14b2b80,48);
    p->id=0;
    p->other=0;
    p->flag = false;
}

// @func 0x00415990
void sub_0415990(Unk_RevivePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bff920(&p->flag);
    p->id = bs->sub_0bfe560(p->flag ? 13 : 32);
    p->other = bs->sub_0bfe560(13);
    bs->sub_0bff9e0(&p->frame);
}

// @func 0x004159f0
void sub_04159f0(Unk_RevivePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe6b0(p->flag);
    bs->sub_0bfe4b0(p->id,p->flag ? 13 : 32,true);
    bs->sub_0bfe4b0(p->other,13,true);
    bs->sub_0bfedb0(p->frame);
}

// @func 0x00415d90
void sub_0415d90(Unk_RevivePacket* p,Process* actor,U32 member)
{
    if (auto* player = sub_049c990(actor)) {
        p->flag = true;
        if (auto* t = sub_03f4800(g_15d5d40,player))
            p->id = t->vf_00();
    } else {
        p->flag = false;
        p->id = *(U32*)((U8*)actor+0xa8);
    }
    p->other = member;
    int frame = sub_03f0470(g_15d5d40)-1;
    p->frame = frame<0 ? 0 : frame;
}

// NetEventReviveCredit
// @func 0x00415e10
void sub_0415e10(void* data)
{
    auto* p = (Unk_RevivePacket*)data;
    p->init(vt_14b2bd8,49);
    p->completed=0;
    p->id=0;
    p->other=0;
    p->frame = 0;
    p->flag = false;
}

// @func 0x00415e50
void sub_0415e50(Unk_RevivePacket* p,U32 id,U32 credit,U32 completed)
{
    p->init(vt_14b2bd8,49);
    p->id = id;
    p->other = credit;
    p->frame = 0;
    p->flag = false;
    p->completed = completed;
}

// @func 0x00415e90
void sub_0415e90(Unk_RevivePacket* p, Unk_BitStream* bs)
{
    p->id = bs->sub_0bfe560(13);
    bs->sub_0c00d50(&p->other);
    bs->sub_0bffb70((U32*)&p->frame);
    bs->sub_0bff920(&p->flag);
    bs->sub_0bff9c0(&p->completed);
}

// @func 0x00415ef0
void sub_0415ef0(Unk_RevivePacket* p, Unk_BitStream* bs)
{
    bs->sub_0bfe4b0(p->id,13,true);
    bs->sub_0c00d40(p->other);
    bs->sub_0bff910(&p->frame);
    bs->sub_0bfe6b0(p->flag);
    bs->sub_0bfeb40(p->completed);
}

// @func 0x00415f50
void sub_0415f50(Unk_RevivePacket* p)
{
    p->frame = Unk_ReviveFrame();
    if (auto* t = sub_03f1850(g_15d5d40,p->id))
        p->flag = ((bool*)t)[0xabe];
}

// Complete destructors are single ret instructions, deleting slots tail-call delete.
// @func 0x004160e0
void sub_04160e0(void*) {}

// @func 0x004160f0
void sub_04160f0(void* p) { ::operator delete(p); }

// @func 0x00416100
void sub_0416100(void*) {}

// @func 0x00416110
void sub_0416110(void* p) { ::operator delete(p); }

// @func 0x00416120
void sub_0416120(void*) {}

// @func 0x00416130
void sub_0416130(void* p) { ::operator delete(p); }


// @func 0x00415430
void sub_0415430(Unk_RevivePacket* p, Unk_NetEventConnection*)
{
    Process* actor;
    bool local = false;
    if (*reinterpret_cast<const U8*>(&p->state.player)) {
        auto* t = sub_03f1850(g_15d5d40,p->id);
        if (!t)
            return;
        actor = Unk_ProcessFromHandle(t->field_08,t->field_10);
        *(I32*)((U8*)t+0x26c) = *(I32*)((U8*)g_156a480+0x250);
        local = t->vf_18();
    } else {
        const auto* h = sub_03f5870(g_15d5d40,p->id);
        if (!h)
            return;
        actor = Unk_ProcessFromHandle(h->m_pRec,h->m_id);
    }
    if (!actor)
        return;
    auto* g = Unk_NetVSlot<Unk_ReviveGroup*(*)(Process*)>(actor,0x8b8)(actor);
    if (!g)
        return;
    bool remove = p->state.remove;
    if (remove)
        sub_0414730(g,p->other);
    else
        sub_04146d0(g,p->other);
    if (local) {
        if (Process* helper = Unk_ReviveActor(p->other)) {
            void* body = *(void**)((U8*)helper+0x210);
            if (body)
                sub_091dd60(body,remove ? 7 : 6);
        }
    }
}

// @func 0x00415a50
void sub_0415a50(Unk_RevivePacket* p, Unk_NetEventConnection*)
{
    Process* actor = nullptr;
    bool local = false;
    if (*reinterpret_cast<const U8*>(&p->flag)) {
        if (auto* t = sub_03f1850(g_15d5d40,p->id)) {
            actor = Unk_ProcessFromHandle(t->field_08,t->field_10);
            local = t->vf_18();
        }
    } else if (auto* h = sub_03f5870(g_15d5d40,p->id)) {
        actor = Unk_ProcessFromHandle(h->m_pRec,h->m_id);
    }
    Process* helper = nullptr;
    if (auto* t = sub_03f1850(g_15d5d40,p->other)) {
        helper = Unk_ProcessFromHandle(t->field_08,t->field_10);
        if (sub_049c950(helper))
            sub_04f4bd0(g_15eed78,1,0x67d38e04,0);
    }
    if (actor && helper && actor!=helper && local)
        sub_0017270(g_1565d90,0xb3e40280,(Character*)actor,nullptr,&g_16207d0,nullptr);
    *(I32*)(g_15d5d40+0x59d8) = p->frame;
    if (!sub_03eb200(g_15d5d40))
        return;
    U32 i = 0;
    do {
        if (GetMeNetPlayerTracker(g_15d5d40,i)) {
            char text[128];
            I32 n = sub_03f0470(g_15d5d40);
            sub_0be5380(&g_1a89460,text,128,0x28ae76fd,n<0 ? 0 : n,0);
            sub_0612780((Unk_GameHud*)(g_15ff120+i*0x5f0),text,~0u);
        }
        ++i;
    } while (i<(((U8*)g_156a488)[0x2ea1] ? 1u : 2u));
}

// @func 0x00415f90
void sub_0415f90(Unk_RevivePacket* p, Unk_NetEventConnection*)
{
    if (*(I32*)(g_15d5d40+0x57ac))
        return;
    if (sub_03f3780(g_15d5d40)) {
        sub_0415f50(p);
        sub_03f6e70(g_15d5d40,p);
    }
    auto* t = sub_03f1850(g_15d5d40,p->id);
    if (!t)
        return;
    if (p->other) {
        U32 member = p->id;
        I32 booster = sub_0403760(g_15dd368,0x19852be9);
        sub_0404fe0(g_15dd368,member,booster,p->completed,10);
        Unk_ProcessFrames frame;
        frame.m_value = p->frame;
        IncrementDcNetStat(g_15c3b60+0x68,t,nullptr,p->other,1,&frame,p->flag);
    }
    if (t->vf_18() && sub_0418450(g_15dee08)) {
        I32 slot = *(I32*)((U8*)t+0x1e4);
        void* stats = sub_03a6f50((U8*)g_15c1f80+slot*0xf170);
        ++*(U32*)((U8*)stats+0x380);
    }
}
