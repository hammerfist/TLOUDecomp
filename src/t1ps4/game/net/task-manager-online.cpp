// t1ps4/src/game/net/task-manager-online.cpp, TU 392, 0x376190..0x37ac91.
// 95 functions, net7. Path and GoInitialState from the assertion at 0x37671d.
// State and type names from registration at 0x37a9c0. Inferred state roles
// follow the Unk_ProcessStateObj slot order. Time units are 300 ticks/s.
#include "unk/task-manager-online.h"

#define ONLINE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/task-manager-online.cpp"

// @func 0x00376190
float sub_0376190() { return sub_03c1420(0x49ee3054,30.0f); }

// TaskManagerOnline type factory
// @func 0x003761b0
void* sub_03761b0(void*,void* memory)
{
    void* p = memory ? memory : ::operator new(0x120);
    sub_0a7d550(p);
    // +0xdc and +0xec are set before the vtable store, as by an intermediate base constructor.
    Unk_OnlineField<I32>(p,0xdc) = 0;
    Unk_OnlineField<I32>(p,0xec) = 0;
    *(void***)p = vt_14af8a8+2;
    Unk_OnlineField<I32>(p,0xfc) = 0;
    return p;
}

// Active
// @func 0x00376210
Unk_ProcessStateObj* sub_0376210(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineState(0x20,vt_14afb10,record);
    return p;
}

// @func 0x00376240
bool sub_0376240(Process* p) { return sub_0a802a0(p,&g_1598110); }

// EstablishConnection
// @func 0x00376250
Unk_ProcessStateObj* sub_0376250(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineAlloc(0x28,vt_14afb58);
    Unk_OnlineField<I32>(p,0x20) = 0;
    p->m_pRecord = record;
    return p;
}

// @func 0x00376290
bool sub_0376290(Process* p) { return sub_0a802a0(p,&g_1598130); }

// LoadLevels
// @func 0x003762a0
Unk_ProcessStateObj* sub_03762a0(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineState(0x20,vt_14afba0,record);
    return p;
}

// @func 0x003762d0
bool sub_03762d0(Process* p) { return sub_0a802a0(p,&g_1598158); }

// WaitReady
// @func 0x003762e0
Unk_ProcessStateObj* sub_03762e0(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineAlloc(0x20,vt_14afbe8);
    Unk_OnlineField<I32>(p,0x1c) = 0;
    p->m_pRecord = record;
    return p;
}

// @func 0x00376320
bool sub_0376320(Process* p) { return sub_0a802a0(p,&g_1598178); }

// Playing
// @func 0x00376330
Unk_ProcessStateObj* sub_0376330(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineAlloc(0x28,vt_14afc30);
    Unk_OnlineField<I32>(p,0x1c) = 0;
    Unk_OnlineField<I32>(p,0x24) = 0;
    p->m_pRecord = record;
    return p;
}

// @func 0x00376370
bool sub_0376370(Process* p) { return sub_0a802a0(p,&g_1598198); }

// PreResetting
// @func 0x00376380
Unk_ProcessStateObj* sub_0376380(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineState(0x20,vt_14afc78,record);
    return p;
}

// @func 0x003763b0
bool sub_03763b0(Process* p) { return sub_0a802a0(p,&g_15981b8); }

// Resetting
// @func 0x003763c0
Unk_ProcessStateObj* sub_03763c0(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineAlloc(0x28,vt_14afcc0);
    Unk_OnlineField<I32>(p,0x20) = 0;
    p->m_pRecord = record;
    return p;
}

// @func 0x00376400
bool sub_0376400(Process* p) { return sub_0a802a0(p,&g_15981d8); }

// ResettingReady
// @func 0x00376410
Unk_ProcessStateObj* sub_0376410(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineState(0x20,vt_14afd08,record);
    return p;
}

// @func 0x00376440
bool sub_0376440(Process* p) { return sub_0a802a0(p,&g_15981f8); }

// ShowResults
// @func 0x00376450
Unk_ProcessStateObj* sub_0376450(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineState(0x20,vt_14afd50,record);
    return p;
}

// @func 0x00376480
bool sub_0376480(Process* p) { return sub_0a802a0(p,&g_1598218); }

// ShowRoundResults
// @func 0x00376490
Unk_ProcessStateObj* sub_0376490(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineAlloc(0x20,vt_14afd98);
    Unk_OnlineField<I32>(p,0x1c) = 0;
    p->m_pRecord = record;
    return p;
}

// @func 0x003764d0
bool sub_03764d0(Process* p) { return sub_0a802a0(p,&g_1598238); }

// Leave
// @func 0x003764e0
Unk_ProcessStateObj* sub_03764e0(const Unk_StateRecord* record,void*)
{
    auto* p = Unk_OnlineAlloc(0x28,vt_14afde0);
    Unk_OnlineField<I32>(p,0x1c) = 0;
    p->m_pRecord = record;
    return p;
}

// @func 0x00376520
bool sub_0376520(Process* p) { return sub_0a802a0(p,&g_1598260); }

// @func 0x00376530
void sub_0376530(void* p) { sub_08383b0(p); }

// @func 0x00376540
void sub_0376540(void* p)
{
    sub_08383b0(p);
    ::operator delete(p);
}

// @func 0x00376560
I32 sub_0376560(Process* p,void* arg)
{
    I32 result = sub_0654080(p,arg);
    if (result>0)
        return result;
    const auto handle = Unk_NetHandleOf(p);
    g_164a9c8.m_pRec = handle.m_pRec;
    g_164a9c8.m_id = handle.m_id;
    return 0;
}

// @func 0x003765b0
void sub_03765b0(Process* p)
{
    g_15c3822 = 0;
    g_15c2b39 = 0;
    Unk_OnlineField<U32>(p,0x108) = 0;
    Unk_OnlineField<U32>(g_15d5d40,0x57b0) = 0;
    sub_03f37d0(g_15d5d40);
    p->m_flags = (p->m_flags & ~0x60000u) | 0x40000;
    Unk_OnlineField<I32>(p,0xfc) = 0;
    Unk_OnlineField<float>(p,0x100) = 1;
    Unk_OnlineField<float>(p,0x104) = 1;
    Unk_OnlineField<U8>(p,0xf8) = 0;
    Unk_OnlineField<U32>(p,0x108) = 0;
    Unk_OnlineField<U8>(p,0x10c) = 0;
    Unk_OnlineField<U8>(p,0x10d) = 0;
    Unk_OnlineField<U64>(p,0x110) = 0;
    if (sub_09a0b70(&g_151dc30)) {
        g_15c2a94 = 0;
        g_15c2a98 = 0;
        Unk_OnlineTransition(p,0x208);
    } else {
        sub_03afca0();
        Unk_OnlineTransition(p,0x210);
    }
    Unk_OnlineField<U32>(sub_03a6f50(g_15c1f80),0x1bd0) = 1;
    const auto* list = sub_04036a0(g_15dd368,7);
    if (list) {
        for (I32 i=0; i<list->count; ++i) {
            if (list->ids[i]!=Unk_OnlineField<U32>(g_15dd368,0x3c))
                continue;
            RECON_ASSERT(i<64,"i<64",ONLINE_FILE,"GoInitialState",215);
            --Unk_OnlineField<U32>(sub_03a6f50(g_15c1f80),0x1cf4+4*i);
        }
    }
    g_1598074 = Unk_OnlineField<U32>(sub_03a6f50(g_15c1f80),0x1bcc);
    if (sub_0418450(g_15dee08))
        sub_03a5e30(g_15c1f80);
}

// @func 0x003767c0
void sub_03767c0(Process* p,Unk_Event* event)
{
    switch (event->m_message) {
    case 0xbcc3b05b:
        Unk_OnlineField<U8>(p,0x10d) = 1;
        break;
    case 0x6ba8328a:
        Unk_OnlineField<U16>(p,0x10c) = 1;
        Unk_OnlineField<U32>(p,0x110) = *(U32*)(event->m_numParams>0 ? event->m_params : &g_17697c0);
        break;
    case 0x15f1cf05: {
        U32 value = *(U32*)(event->m_numParams>0 ? event->m_params : &g_17697c0);
        Unk_OnlineField<U32>(p,0x108) = value;
        Unk_OnlineField<U32>(g_15d5d40,0x57b0) = value;
        for (U32 i=0; i<8; ++i) {
            auto* t = sub_03ec900(g_15d5d40,i);
            if (Unk_OnlineField<U8>(t,0xe0)) {
                bool unset = !Unk_OnlineField<bool>(t,0x504);
                if (!t->vf_18() && unset)
                    Unk_OnlineField<U8>(t,0x50d) = 0;
            }
        }
        Unk_OnlineField<U32>(p,0x114) = 0;
        if (event->m_numParams>1)
            Unk_OnlineField<U32>(p,0x114) = *(U32*)&event->m_params[1];
        break;
    }
    default:
        sub_0838a40(p,event);
    }
}

// @func 0x00376900
void sub_0376900(Process* p)
{
    sub_0655e00(p);
    sub_03c8da0();
    U32 amount = sub_0a7f180(p,0x9f514949) ? 32000 : 150;
    float result = Unk_OnlineFade(p);
    I32 frames = 60;
    sub_0bc8410(0,amount,&frames,1,result);
    frames = 60;
    sub_0bc8410(1,amount,&frames,1,result);
}

// Single ret slot in the image.
// @func 0x00376a40
void sub_0376a40() {}

// Active complete and deleting destructors, followed by OnEvent.
// @func 0x00376a50
void sub_0376a50(void* state) { sub_0a7d4a0(state); }

// @func 0x00376a60
void sub_0376a60(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// @func 0x00376a80
void sub_0376a80(Unk_ProcessStateObj* state,Unk_Event* event)
{
    sub_0656620(state,event);
}

// EstablishConnection complete and deleting destructors, followed by OnEvent.
// @func 0x00376aa0
void sub_0376aa0(void* state) { sub_0a7d4a0(state); }

// @func 0x00376ab0
void sub_0376ab0(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// @func 0x00376ad0
void sub_0376ad0(Unk_ProcessStateObj* state,Unk_Event* event)
{
    sub_0656620(state,event);
}

// LoadLevels complete and deleting destructors, followed by OnEvent.
// @func 0x00376f70
void sub_0376f70(void* state) { sub_0a7d4a0(state); }

// @func 0x00376f80
void sub_0376f80(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// @func 0x00376fa0
void sub_0376fa0(Unk_ProcessStateObj* state,Unk_Event* event)
{
    sub_0656620(state,event);
}

// WaitReady complete and deleting destructors, followed by OnEvent.
// @func 0x003773d0
void sub_03773d0(void* state) { sub_0a7d4a0(state); }

// @func 0x003773e0
void sub_03773e0(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// @func 0x00377400
void sub_0377400(Unk_ProcessStateObj* state,Unk_Event* event)
{
    sub_0656620(state,event);
}

// Playing complete and deleting destructors.
// @func 0x003777d0
void sub_03777d0(void* state) { sub_0a7d4a0(state); }

// @func 0x003777e0
void sub_03777e0(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// PreResetting complete and deleting destructors, followed by OnEvent.
// @func 0x003786c0
void sub_03786c0(void* state) { sub_0a7d4a0(state); }

// @func 0x003786d0
void sub_03786d0(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// @func 0x003786f0
void sub_03786f0(Unk_ProcessStateObj* state,Unk_Event* event)
{
    sub_0656620(state,event);
}

// Resetting complete and deleting destructors, followed by OnEvent.
// @func 0x003788f0
void sub_03788f0(void* state) { sub_0a7d4a0(state); }

// @func 0x00378900
void sub_0378900(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// @func 0x00378920
void sub_0378920(Unk_ProcessStateObj* state,Unk_Event* event)
{
    sub_0656620(state,event);
}

// ResettingReady complete and deleting destructors.
// @func 0x00378c00
void sub_0378c00(void* state) { sub_0a7d4a0(state); }

// @func 0x00378c10
void sub_0378c10(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// ShowResults complete and deleting destructors.
// @func 0x00378d60
void sub_0378d60(void* state) { sub_0a7d4a0(state); }

// @func 0x00378d70
void sub_0378d70(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// ShowRoundResults complete and deleting destructors, followed by OnEvent.
// @func 0x003791d0
void sub_03791d0(void* state) { sub_0a7d4a0(state); }

// @func 0x003791e0
void sub_03791e0(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// @func 0x00379200
void sub_0379200(Unk_ProcessStateObj* state,Unk_Event* event)
{
    sub_0656620(state,event);
}

// Leave complete and deleting destructors, followed by OnEvent.
// @func 0x00379370
void sub_0379370(void* state) { sub_0a7d4a0(state); }

// @func 0x00379380
void sub_0379380(void* state)
{
    sub_0a7d4a0(state);
    ::operator delete(state);
}

// @func 0x003793a0
void sub_03793a0(Unk_ProcessStateObj* state,Unk_Event* event)
{
    sub_0656620(state,event);
}

// @func 0x00376a90
void sub_0376a90(Unk_ProcessStateObj* state) { sub_0656330(state); }

// @func 0x00378c30
void sub_0378c30(Unk_ProcessStateObj* state)
{
    sub_03d7930(false);
    Unk_OnlineField<U8>(state->m_pOwner,0x10c) = 0;
}

// @func 0x003791b0
void* sub_03791b0(void*)
{
    sub_03ca420(g_15c3b60);
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x00378f20
void sub_0378f20(Unk_ProcessStateObj* state)
{
    auto* p = state->m_pOwner;
    Unk_OnlineField<float>(p,0x100) = 1;
    Unk_OnlineField<float>(p,0x104) = 1;
    Unk_OnlineField<I32>(p,0xfc) = Unk_OnlineField<I32>(g_156a480,0x58);
    sub_030ff20(g_158d680);
}

// @func 0x003792b0
void sub_03792b0(Unk_ProcessStateObj* state)
{
    auto* p = state->m_pOwner;
    Unk_OnlineField<float>(p,0x100) = 1;
    Unk_OnlineField<float>(p,0x104) = 1;
    Unk_OnlineField<I32>(p,0xfc) = Unk_OnlineField<I32>(g_156a480,0x58);
    sub_030ff20(g_158d680);
}

// @func 0x0037a9c0
void sub_037a9c0()
{
    g_1598058 = 0;
    const char* name = "TaskManagerOnline";
    U32 id = StringToStringId(name,true);
    U32 parent = StringToStringId("TaskManager",true);
    sub_0beb8e0(&g_1598080,(void*)name,id,sub_03761b0,0x10000,parent);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1598080,g_1520448);
    sub_001b9a0(&g_1598110,name,"Active",sub_0376210,StringToStringId("Active",true),6);
    sub_001b9a0(&g_1598130,name,"EstablishConnection",sub_0376250,StringToStringId("EstablishConnection",true),6);
    sub_001b9a0(&g_1598158,name,"LoadLevels",sub_03762a0,StringToStringId("LoadLevels",true),6);
    sub_001b9a0(&g_1598178,name,"WaitReady",sub_03762e0,StringToStringId("WaitReady",true),6);
    sub_001b9a0(&g_1598198,name,"Playing",sub_0376330,StringToStringId("Playing",true),6);
    sub_001b9a0(&g_15981b8,name,"PreResetting",sub_0376380,StringToStringId("PreResetting",true),6);
    sub_001b9a0(&g_15981d8,name,"Resetting",sub_03763c0,StringToStringId("Resetting",true),6);
    sub_001b9a0(&g_15981f8,name,"ResettingReady",sub_0376410,StringToStringId("ResettingReady",true),6);
    sub_001b9a0(&g_1598218,name,"ShowResults",sub_0376450,StringToStringId("ShowResults",true),6);
    sub_001b9a0(&g_1598238,name,"ShowRoundResults",sub_0376490,StringToStringId("ShowRoundResults",true),6);
    sub_001b9a0(&g_1598260,name,"Leave",sub_03764e0,StringToStringId("Leave",true),6);
}

// EstablishConnection
// @func 0x00376ae0
void sub_0376ae0(Unk_ProcessStateObj* s)
{
    Unk_OnlineField<I32>(s,0x20) = Unk_OnlineFrame();
    sub_038b780();
    Unk_OnlineField<U8>(s,0x1c) = 0;
    Unk_NetSessionMemberList list;
    list.m_count = 0;
    g_151dc30.sub_09a0cf0(&list,false);
    for (U32 i=0; i<list.m_count; ++i) {
        auto* t = sub_03f4190(g_15d5d40,(const char*)list.m_members[i],false);
        Unk_OnlineField<U8>(t,0x50e) = 0;
    }
    Unk_OnlinePrune();
}

// @func 0x00376c00
void sub_0376c00(Unk_ProcessStateObj* s)
{
    if (Unk_OnlineFrame()-Unk_OnlineField<I32>(s,0x20)>9000)
        g_151dc18 = 1;
    if (sub_0376e40(s->m_pOwner))
        return sub_0656330(s);

    Unk_NetPlayerTracker* peers[8];
    I32 count = 0;
    bool ready = true;
    for (U32 i=0; i<8; ++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (t->vf_18() || !Unk_OnlineField<U8>(t,0xe0) || !t->vf_00() ||
            Unk_OnlineField<U8>(t,0x504) || Unk_OnlineField<U8>(t,0x1e8))
            continue;
        peers[count++] = t;
        if (!Unk_OnlineField<U8>(t,0x50e) || !t->field_239)
            ready = false;
    }
    if (ready) {
        sub_0c84610(2);
        sub_0c84640("Connections done\n");
        if (!Unk_OnlineField<U8>(s,0x1c)) {
            sub_03d7620();
            Unk_OnlineField<U8>(s,0x1c) = 1;
        }
        // Stable ordering, trackers with +0x50f set come first.
        bool swapped;
        do {
            swapped = false;
            for (int i=1; i<count; ++i) {
                if (!Unk_OnlineField<U8>(peers[i-1],0x50f) && Unk_OnlineField<U8>(peers[i],0x50f)) {
                    auto* tmp = peers[i-1];
                    peers[i-1] = peers[i];
                    peers[i] = tmp;
                    swapped = true;
                }
            }
        } while (swapped);
        U16 ids[8];
        for (int i=0; i<count; ++i)
            ids[i] = peers[i]->vf_00();
        g_151dc30.sub_09a1310(ids,count);
    }
    if (Unk_MatchSession1af4()) {
        Unk_MatchSession1af4() = 0;
        Unk_OnlineTransition(s->m_pOwner,0x210);
    }
    if (sub_03f4a70(g_15d5d40) && Unk_OnlineField<U8>(sub_03f4a70(g_15d5d40),0x504))
        Unk_OnlineEnd(s);
    sub_0656330(s);
}

// @func 0x00376e40
bool sub_0376e40(Process* owner)
{
    // Frame order index, id, tag, size [V 0x376e4c..0x376e73]; size is set just before its call.
    U32 index, id;
    I32 tag;
    U32 size;
    bool received = false;
    if (sub_0996470(0x117,&index,false)==0) {
        size = 4;
        received = sub_0996500(index,&tag,&id,&size)==0 && id==Unk_NetInfo160();
    }
    if (received) {
        Unk_OnlineTrace(1);
        Unk_OnlineField<U8>(owner,0xf8) = 1;
        g_151dc18 = 1;
        // UNRESOLVED: the type of the second word; the frame sits in an 8-byte slot [V 0x376edf].
        struct { I32 value; U32 unk; } frame;
        frame.value = Unk_OnlineFrame();
        sub_03fbe00(g_15d5d40,2,&frame.value);
    } else {
        if (g_1a92110.sub_0c0a7b0()) {
            g_151dc30.sub_099f420();
            g_151dc18 = 1;
        }
        if (!(g_151dc18 | g_15c2e40) && g_151dc30.field_c8 &&
            g_151dc30.field_18 && !sub_0418720(g_15dee08))
            return false;
    }
    Unk_OnlineTransition(owner,0x250);
    return true;
}

// LoadLevels
// @func 0x00376fb0
void sub_0376fb0(Unk_ProcessStateObj* s)
{
    Unk_OnlineField<U8>(s,0x1c) = 0;
    g_181a770[0x6df] = 0;
    sub_03f1970(g_15d5d40,s->m_pOwner);
    sub_04f6ae0(g_15eed78);
    sub_06490e0(2);
    Unk_OnlineHide(s);
    Unk_OnlinePrune();
}

// @func 0x00377100
void sub_0377100(Unk_ProcessStateObj* s)
{
    g_181a770[0x6df] = 1;
    Unk_OnlineField<U32>(g_181a770,0x2c) = Unk_OnlineField<U32>(g_181a770,0x28);
    g_1598150 = 0;
    Unk_OnlineShow(s);
}

// @func 0x00377170
void sub_0377170(Unk_ProcessStateObj* s)
{
    if (sub_0376e40(s->m_pOwner))
        return sub_0656330(s);
    bool transitioned;
    if (!sub_0377300(s->m_pOwner,&transitioned)) {
        if (Unk_OnlineField<U8>(s,0x1c) && sub_03fd5c0(g_15d5d40)) {
            if (g_15c2e40)
                Unk_OnlineTransition(s->m_pOwner,0x250);
            else if (Unk_OnlineMissingPlayer())
                Unk_OnlineEnd(s);
            else if (g_15c2b30==8 || sub_09a0b70(&g_151dc30)) {
                if (!sub_09a0b70(&g_151dc30) && IsMeLateJoining())
                    Unk_OnlineTransition(s->m_pOwner,0x220);
                else {
                    sub_03d7930(false);
                    Unk_OnlineTransition(s->m_pOwner,0x218);
                }
            }
        } else if (!Unk_OnlineField<U8>(s,0x1c) && sub_03fd520(g_15d5d40)) {
            Unk_OnlineField<U8>(s,0x1c) = 1;
            Unk_OnlineShow(s);
        }
    }
    Unk_OnlineRefresh();
    sub_0656330(s);
}

// @func 0x00377300
bool sub_0377300(Process* owner,bool* result)
{
    if (result)
        *result = false;
    if (Unk_OnlineField<U8>(owner,0x10d)) {
        Unk_OnlineField<U8>(owner,0x10d) = 0;
        if (Unk_OnlineField<U32>(g_15d5d40,0x57ac)==3)
            sub_03cbd30(g_15c3b60+0x68);
        if (result)
            *result = true;
        Unk_OnlineTransition(owner,0x240);
        return true;
    }
    if (!Unk_OnlineField<U32>(owner,0x108))
        return false;
    if (Unk_OnlineField<U32>(g_15d5d40,0x57b0)==3) {
        for (int i=0; i<2; ++i)
            if (auto* p = GetPlayer(i))
                sub_0380b20(p);
        Unk_OnlineTransition(owner,0x248);
    } else {
        Unk_OnlineTransition(owner,0x228);
    }
    return true;
}

// WaitReady
// @func 0x00377410
void sub_0377410(Unk_ProcessStateObj* s)
{
    Unk_OnlineField<I32>(s,0x1c) = Unk_OnlineFrame();
    g_1598150 = 1;
    Unk_OnlinePrune();
}

// @func 0x003774e0
void sub_03774e0(Unk_ProcessStateObj*)
{
    g_1598150 = 0;
    auto* settings = (U32*)sub_03ee260(g_15d5d40);
    auto* level = sub_03ee650(g_15d5d40,settings[1]);
    const char* a = sub_0be50f0(&g_1a89460,level[1]);
    auto* rules = sub_03fc230(g_15d5d40,settings[3]);
    const char* b = sub_0be50f0(&g_1a89460,*(U32*)rules);
    const char* c = sub_0be50f0(&g_1a89460,settings[2]);
    char text[512];
    sprintf(text,"%s - %s %s",a,b,c);
}

// @func 0x00377590
void sub_0377590(Unk_ProcessStateObj* s)
{
    if (Unk_OnlineFrame()-Unk_OnlineField<I32>(s,0x1c)>9000)
        g_151dc18 = 1;
    if (sub_0376e40(s->m_pOwner))
        return sub_0656330(s);
    auto* p = s->m_pOwner;
    if (!Unk_OnlineField<U8>(p,0x10c) && sub_03ec850(g_15d5d40)) {
        U32 frame = Unk_OnlineFrame()+300;
        sub_03d7a50(&frame);
    }
    p = s->m_pOwner;
    if (Unk_OnlineField<U8>(p,0x10c) && Unk_OnlineFrame()>=Unk_OnlineField<I32>(p,0x110)) {
        I32 frame = Unk_OnlineField<I32>(p,0x110);
        Unk_OnlineField<I32>(g_15c3b60,0x130) = sub_09a28e0(&frame);
        bool host = sub_09a0b70(&g_151dc30);
        if (Unk_NetInfo4a8()!=2 && host)
            g_151dc30.sub_09a12d0(sub_03fb270());
        g_1598070 = 0;
        int value = sub_03fb690(g_15d5d40);
        if (value) {
            if (!sub_03e3420(g_15d1a00,nullptr,value) ||
                (sub_0411e40(&g_1520050) && !sub_03e3420(g_15d1a00,(void*)1,value))) {
                Unk_OnlineTransition(s->m_pOwner,0x250);
                Unk_OnlineField<U8>(s->m_pOwner,0x10c) = 0;
                return;
            }
            sub_03e3440();
            if (sub_0411e40(&g_1520050))
                sub_03e3440();
        }
        Unk_OnlineTransition(s->m_pOwner,0x220);
        Unk_OnlineField<U8>(s->m_pOwner,0x10c) = 0;
    }
    if (Unk_OnlineMissingPlayer())
        Unk_OnlineEnd(s);
    Unk_OnlineRefresh();
    sub_0656330(s);
}

// @func 0x00377800
void sub_0377800(Unk_ProcessStateObj* s, Unk_Event* event)
{
    if (event->m_message!=0xa1a13050)
        return sub_0656620(s,event);
    const auto* param = event->m_numParams>0 ? event->m_params : &g_17697c0;
    const auto* immediate = event->m_numParams>1 ? event->m_params+1 : &g_17697c0;
    float target = *(const float*)param;
    auto* p = s->m_pOwner;
    Unk_OnlineField<float>(p,0x100) = (U8)immediate->m_value ? target : Unk_OnlineFade(p);
    Unk_OnlineField<float>(p,0x104) = target;
    Unk_OnlineField<I32>(p,0xfc) = Unk_OnlineField<I32>(g_156a480,0x58);
}

// PreResetting
// @func 0x00378700
void sub_0378700(Unk_ProcessStateObj* s)
{
    Unk_OnlineTrace(1);
    sub_03afcc0(0x20,"NET_SM_RESET");
    sub_030ff20(g_158d680);
    if (Unk_OnlineField<I32>(g_15d5d40,0x5a2c)) {
        auto sender = Unk_NetHandleOf(GetContextProcess());
        auto target = Unk_NetHandleOf(sub_0a7a3d0(&g_1769bb0,0xc8092d22));
        Unk_BoxedValue p0, p1, p2, p3, result;
        p0.m_type = 3;
        p1.m_type = 0;
        p2.m_type = 0;
        p3.m_type = 0;
        p1.m_value = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        *(U32*)&p0.m_value = Unk_OnlineField<U32>(g_15d5d40,0x5a2c);
        sub_0a71ca0(&result,sender.m_pRec,sender.m_id,0x13011b9c,
                    target.m_pRec,target.m_id,&p0,&p1,&p2,&p3);
    }
    Unk_OnlineSetFade(s->m_pOwner,1);
}

// @func 0x00378860
void sub_0378860(Unk_ProcessStateObj* s)
{
    if (sub_0376e40(s->m_pOwner)) {
        sub_0656330(s);
        return;
    }
    sub_03ee6c0(g_15d5d40);
    Process* owner = s->m_pOwner;
    if (!Unk_OnlineField<U32>(g_15d5d40,0x5a2c))
        Unk_OnlineTransition(owner,0x230);
    else if (owner->vf_b0().m_value>300)
        Unk_OnlineTransition(s->m_pOwner,0x230);
    sub_0656330(s);
}

// Resetting
// @func 0x00378930
void sub_0378930(Unk_ProcessStateObj* s)
{
    Unk_OnlineField<U8>(s,0x1d) = 0;
    sub_030ff20(g_158d680);
    sub_03f2ab0(g_15d5d40,s->m_pOwner);
    g_15dee08[0x134] = Unk_OnlineField<I32>(g_15d5d40,0x57b0)==1;
    sub_06490e0(2);
    Unk_OnlineHide(s);
    Unk_OnlineField<U8>(s,0x1c) = 1;
    Unk_OnlineField<I32>(s,0x20) = Unk_OnlineOwnerFrame(s);
    U32 kind = Unk_OnlineField<U32>(g_15d5d40,0x57b0);
    if (kind==6) {
        Unk_OnlineField<U8>(s,0x1c) = 0;
        sub_03f1eb0(g_15d5d40,0,0,2,0,0);
    } else if (kind==3 || kind==4) {
        sub_03f1eb0(g_15d5d40,0,0,2,0,0);
        sub_03f1eb0(g_15d5d40,1,0,3,0,0);
    }
}

// @func 0x00378a70
void sub_0378a70(Unk_ProcessStateObj* s)
{
    g_15dee08[0x134] = 0;
    Unk_OnlineShow(s);
}

// File-local view of the two flag bytes of the state object.
struct Unk_OnlineFlagView { U64 field_00; U8 pad[0x14]; U8 field_1c, field_1d; };

// @func 0x00378ad0
void sub_0378ad0(Unk_ProcessStateObj* s)
{
    if (!sub_0376e40(s->m_pOwner)) {
        auto* flags = (Unk_OnlineFlagView*)s;
        if (flags->field_1c) {
            if (flags->field_1d && sub_03fd5c0(g_15d5d40))
                Unk_OnlineTransition(s->m_pOwner,0x238);
            else if (!flags->field_1d && sub_03fd520(g_15d5d40)) {
                Unk_OnlineField<U8>(s,0x1d) = 1;
                Unk_OnlineShow(s);
            }
        } else if (!sub_0794e60(g_1524a70.field_40,0) ||
                   Unk_OnlineField<U64>(g_1524a70.field_48,0x85150) || sub_0bc0080()) {
            Unk_OnlineField<I32>(s,0x20) = Unk_OnlineOwnerFrame(s);
        } else if (Unk_OnlineOwnerFrame(s)-Unk_OnlineField<I32>(s,0x20)>=300) {
            Unk_OnlineField<U8>(s,0x1c) = 1;
            sub_03f1eb0(g_15d5d40,1,0,3,0,0);
        }
    }
    sub_0656330(s);
}

// ResettingReady
// @func 0x00378c60
void sub_0378c60(Unk_ProcessStateObj* s)
{
    if (sub_0376e40(s->m_pOwner))
        return sub_0656330(s);
    if (!Unk_OnlineField<U8>(s->m_pOwner,0x10c) && sub_03ec850(g_15d5d40)) {
        U32 kind = Unk_OnlineField<U32>(g_15d5d40,0x57b0);
        U32 frame = Unk_OnlineFrame() + (kind-4<3 ? 300 : 900);
        sub_03d7a50(&frame);
    } else {
        auto* p = s->m_pOwner;
        if (Unk_OnlineField<U8>(p,0x10c)) {
            if (Unk_OnlineFrame()>=Unk_OnlineField<I32>(p,0x110)) {
                Unk_OnlineField<U8>(p,0x10c) = 0;
                Unk_OnlineTransition(p,0x220);
            }
        } else if (p->vf_b0().m_value>4500) {
            sub_0418730(g_15dee08,true);
        }
    }
    sub_0656330(s);
}

// ShowResults
// @func 0x00378d90
void sub_0378d90(Unk_ProcessStateObj* s)
{
    Unk_OnlineSetFade(s->m_pOwner,0);
    sub_030ff20(g_158d680);
    if (sub_09a0b70(&g_151dc30)) {
        Unk_ThreadAttr attr;
        attr.field_00 = 0x10000;
        attr.field_08 = 700;
        attr.m_cpuAffinity = 0xf0;
        attr.field_10 = 0;
        __builtin_memcpy(attr.field_14,"NdSaveNetGameStatsThread",25);
        CreateThread(&attr,sub_03791b0,nullptr);
    }
    sub_03e71a0();
    g_15c2e44 = Unk_OnlineFrame()/300.0f+10.0f;
    Unk_OnlineTrace(1);
    sub_03afcc0(0x22,"NET_SM_RESULTS");
    for (U32 i=0; i<8; ++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (!t->vf_18() && t->vf_00() && t->field_4d0!=~0u)
            if (auto* connection = g_1524840->vf_48(t->field_4d0))
                connection->vf_60()->sub_09a3c00(1.0f);
    }
}

// @func 0x00378f60
void sub_0378f60(Unk_ProcessStateObj* s)
{
    if (sub_0376e40(s->m_pOwner))
        return sub_0656330(s);
    sub_03ee6c0(g_15d5d40);
    float remaining = g_15c2e44+Unk_OnlineFrame()/-300.0f;
    sub_0c84610(2);
    sub_0c84640("time left %i\n",(I32)remaining);
    bool leave = remaining<0;
    if (sub_09a0b70(&g_151dc30)) {
        struct { U32 member, pad; U64 session; } msg;
        U32 index, size = 16;
        I32 tag;
        if (sub_0996470(0x105,&index,false)==0 &&
            sub_0996500(index,&tag,&msg,&size)==0 && msg.session==Unk_NetInfo160()) {
            if (auto* t = sub_03f1850(g_15d5d40,msg.member)) {
                Unk_OnlineField<U8>(t,0x505) = 1;
                if (sub_03f02f0(g_15d5d40,t))
                    Unk_OnlineField<U8>(sub_03f02f0(g_15d5d40,t),0x505) = 1;
            }
        }
        bool ready = true;
        int count = 0;
        for (U32 i=0; i<8; ++i) {
            auto* t = sub_03ec900(g_15d5d40,i);
            if (!Unk_OnlineField<U8>(t,0xe0) || Unk_OnlineField<U8>(t,0x504))
                continue;
            if (!Unk_OnlineField<U8>(t,0x1e8))
                count += Unk_OnlineField<U8>(t,0x510)^1;
            if (!Unk_OnlineField<U8>(t,0x505) && !t->vf_18() &&
                !Unk_OnlineField<U8>(t,0x1e8) && !Unk_OnlineField<U8>(t,0x510))
                ready = false;
        }
        if (g_151f734[0xcb]) {
            Unk_OnlineSetFade(s->m_pOwner,0);
            leave = (Unk_OnlineField<U64>(g_156a480,0x900)&0x300)==0x300;
        } else if (count>1) {
            leave = ready;
        }
    }
    if (leave)
        Unk_OnlineTransition(s->m_pOwner,0x250);
    sub_0656330(s);
}

// ShowRoundResults
// @func 0x00379210
void sub_0379210(Unk_ProcessStateObj* s)
{
    Unk_OnlineSetFade(s->m_pOwner,0);
    Unk_OnlineTrace(1);
    sub_03afcc0(0x23,"NET_SM_ROUND_RESULTS");
    Unk_OnlineField<I32>(s,0x1c) = Unk_OnlineFrame();
    Unk_OnlineField<U32>(g_15d5d40,0x57a8) = 5;
    sub_030ff20(g_158d680);
}

// @func 0x003792f0
void sub_03792f0(Unk_ProcessStateObj* s)
{
    if (!sub_0376e40(s->m_pOwner)) {
        sub_03ee6c0(g_15d5d40);
        if (!g_151f734[0xcb] && (Unk_OnlineFrame()-Unk_OnlineField<I32>(s,0x1c))/300.0f>10)
            Unk_OnlineTransition(s->m_pOwner,0x228);
    }
    sub_0656330(s);
}

// Leave
// @func 0x0037a5f0
void sub_037a5f0(Unk_ProcessStateObj* s)
{
    g_151dc18 = 0;
    sub_03fb090(g_15d5d40,s->m_pOwner);
    float a = 1.0f;
    sub_0bca190((float*)((U8*)g_156a480+0x90),&a,230,GetContextProcess(),1.0f);
    float b = 1.0f;
    sub_0bca190((float*)((U8*)g_156a480+0x48),&b,230,GetContextProcess(),1.0f);
    if (g_151f734[0xca] && Unk_OnlineField<I32>(Unk_OnlineStats(0),0x360)%3==0) {
        sub_037a8b0(s,0);
        sub_037a8b0(s,1);
    }
    Unk_NetInfo4cc() = 0;
}

// @func 0x0037a700
void sub_037a700(Unk_ProcessStateObj* s)
{
    Unk_OnlineSetFade(s->m_pOwner,1);
    sub_08cd610(g_16970f0,false);
    if (Unk_OnlineField<U64>(g_1524a70.field_48,0x85150))
        Unk_OnlineField<I32>(s,0x1c) = Unk_OnlineField<I32>(g_156a480,0x130);
    sub_03ecb50();
    if (Unk_OnlineField<I32>(g_156a480,0x130)-Unk_OnlineField<I32>(s,0x1c)>150 &&
        !Unk_OnlineField<U64>(g_1524a70.field_48,0x85150)) {
        float limit = Unk_OnlineField<float>(g_15dee08,0x4b8);
        U64 ticks = __builtin_ia32_rdtsc()-g_1b76778;
        U64 freq = g_153d958;
        float elapsed = (float)(ticks/freq)+(float)(ticks%freq)/(float)freq;
        if (elapsed>limit) {
            g_151dc18 = 0;
            sub_0648930();
            sub_03f1eb0(g_15d5d40,0,1,2,0,0);
            return;
        }
    }
    sub_0656330(s);
}

// @func 0x0037a8b0
void sub_037a8b0(Unk_ProcessStateObj*,I32 slot)
{
    for (int i=0; i<9; ++i)
        Unk_OnlineField<U32>(Unk_OnlineStats(slot),0x2d4+4*i) = 0;
    for (int i=0; i<64; ++i)
        Unk_OnlineField<U32>(Unk_OnlineStats(slot),0x81c+4*i) = 0;
}

// Playing
// @func 0x00377930
void sub_0377930(Unk_ProcessStateObj* s)
{
    auto* p = s->m_pOwner;
    Unk_OnlineTrace(1);
    sub_03afcc0(0x1f,"NET_SM_UPDATE");
    g_151dc30.sub_09a11b0(1);
    sub_0be03b0();
    Unk_OnlineField<float>(p,0x100) = Unk_OnlineFade(p);
    Unk_OnlineField<float>(p,0x104) = 0;
    Unk_OnlineField<I32>(p,0xfc) = Unk_OnlineField<I32>(g_156a480,0x58);
    Unk_OnlineField<bool>(s,0x21) = IsMeLateJoining();
    if ((!sub_09a0b70(&g_151dc30) && IsMeLateJoining()) || !g_15d5d40[8])
        Unk_OnlineField<float>(p,0x104) = 1;
    Unk_NetVSlot<void(*)(void*)>(g_15ff120,0x30)(g_15ff120);
    if (!Unk_OnlineField<U8>(g_1524a70.field_00,0x2ea1))
        Unk_NetVSlot<void(*)(void*)>(g_15ff120+0x5f0,0x30)(g_15ff120+0x5f0);
    sub_00746f0(g_1519a60,false);
    U32 kind = Unk_OnlineField<U32>(p,0x108);
    if (Unk_OnlineField<bool>(s,0x21)) {
        I32 frame = Unk_OnlineField<I32>(g_15d5d40,0x10);
        sub_03f98d0(g_15d5d40,p,kind,&frame);
        float seconds = *(const float*)LookupPointer(0xc0f9b3e4);
        Unk_OnlineField<bool>(p,0xf9) = Unk_OnlineField<I32>(g_15d5d40,0x5794)<(I32)(seconds*300);
    } else {
        I32 frame = Unk_OnlineFrame()-Unk_OnlineField<I32>(p,0x114);
        sub_03f98d0(g_15d5d40,p,kind,&frame);
        Unk_OnlineField<I32>(p,0x114) = 0;
        Unk_OnlineField<bool>(p,0xf9) = true;
    }
    Unk_NpId ids[8];
    I32 count = 0;
    for (U32 i=0; i<8; ++i) {
        auto* t = sub_03ec900(g_15d5d40,i);
        if (!t->vf_18())
            ids[count++] = Unk_OnlineField<Unk_NpId>(t,0x4d8);
    }
    auto* rules = sub_03fc230(g_15d5d40,sub_03ed940(g_15d5d40));
    const char* text = sub_0be50f0(&g_1a89460,*(U32*)rules);
    g_1a92210.sub_0c0c410();
    sub_0c0c8e0(&g_1a92210,ids,count,1,text);
    if (!Unk_OnlineField<U32>(p,0x108))
        Unk_OnlineField<I32>(s,0x1c) = Unk_OnlineField<I32>(g_156a480,0x250);
    if (Unk_OnlineField<U8>(g_156a488,0x34c5))
        Unk_OnlineField<U8>(g_156a480,0x1c88) = 1;
    Unk_OnlineField<U8>(p,0xf8) = 0;
    Unk_OnlineField<U32>(p,0x108) = 0;
    Unk_OnlineField<U32>(g_15d5d40,0x57b0) = 0;
    Unk_OnlineField<U8>(s,0x20) = 0;
    Unk_OnlineField<I32>(s,0x24) = 0;
    Unk_OnlinePrune();
}

// @func 0x00377f40
void sub_0377f40(Unk_ProcessStateObj* s)
{
    g_15dee08[0x4d0] = 0;
    Unk_OnlineField<U8>(g_156a480,0x1c88) = 0;
    if (Unk_OnlineField<U32>(s->m_pOwner,0x108))
        sub_03fafc0(g_15d5d40);
    else {
        g_15d1278.Unk_NetEventStats::vf_10();
        g_15d1278.Unk_NetEventStats::vf_00();
        sub_03fadb0(g_15d5d40);
    }
    g_151dc30.sub_09a10f0(true);
}

// @func 0x00377fc0
void sub_0377fc0(Unk_ProcessStateObj* s)
{
    auto* game = g_156a480;
    auto* pad = (Unk_Joypad*)((U8*)game+0xe50);
    Unk_JoypadVec2 left,right;
    sub_0a457c0(pad,&left,0,.005f,.05f);
    sub_0a457c0(pad,&right,1,.005f,.05f);
    if (auto* t = GetMeNetPlayerTracker(g_15d5d40,0)) {
        U8 enabled = Unk_OnlineField<U8>(g_156a488,0x2e3d);
        if (!sub_0384e30(t) && enabled)
            g_1598070 += Unk_OnlineField<float>(g_156a480,0x60);
    }
    if (left.x*g_1598060.x<0 || left.y*g_1598060.y<0 ||
        right.x*g_1598068.x<0 || right.y*g_1598068.y<0)
        g_1598070 = 0;
    if (__builtin_sqrtf(left.x*left.x+left.y*left.y)>0)
        g_1598060 = left;
    if (__builtin_sqrtf(right.x*right.x+right.y*right.y)>0)
        g_1598068 = right;
    if ((Unk_OnlineField<U64>(game,0xf20)&0x5f0) || IsMeLateJoining())
        g_1598070 = 0;
    g_151c024 = !(g_1598070>60.0f) || g_151f734[0xb0];
    if (!g_151c024 && sub_0418450(g_15dee08)) {
        g_151c024 = 1;
        g_1598078 = 1;
        sub_03b7560();
    }
    sub_03ee860(g_15d5d40,s->m_pOwner);
    sub_04115b0(&g_15deb40);
    bool full = Unk_NetVSlot<bool(*)(Unk_1524840*,U32)>(g_1524840,0x88)(
        g_1524840,Unk_OnlineField<U32>(g_15dee08,0x158));
    if (full) {
        sub_0c84610(2);
        sub_0c84640("***** Windows Full *****\n");
        Unk_OnlineTrace(1);
    }
    if (Unk_OnlineField<U8>(g_156a488,0x2e3d))
        Unk_OnlinePrune();
    if (!sub_09a0b70(&g_151dc30) && Unk_OnlineField<U8>(s,0x21)) {
        if (!Unk_OnlineField<U8>(s,0x20) && s->m_pOwner->vf_b0().m_value>=600) {
            Unk_OnlineField<U8>(s,0x20) = 1;
            sub_03d7930(false);
        }
        if (Unk_OnlineField<U8>(s->m_pOwner,0x10c) && sub_03f4a80(g_15d5d40,0)) {
            I32 frame = Unk_OnlineField<I32>(s->m_pOwner,0x110);
            Unk_OnlineField<I32>(g_15c3b60,0x130) = sub_09a28e0(&frame);
            Unk_OnlineField<U8>(s->m_pOwner,0x10c) = 0;
        }
    }
    g_15dee08[0x4d0] = full;
    if (full && s->m_pOwner->vf_b0().m_value>3000 && sub_0418450(g_15dee08) &&
        (Unk_OnlineField<U8>(g_156a488,0x2e3d) || (I32)sub_03ee2b0(g_15d5d40)>=4)) {
        if (sub_09a0b70(&g_151dc30) && !g_151f734[0xb0]) {
            Unk_OnlineTrace(1);
            g_151dc18 = 1;
        } else {
            for (int i=0; i<2; ++i) {
                sub_0c84610(2);
                sub_0c84640("***** Connection Error *****\n");
            }
            Unk_OnlineField<I32>(s,0x24) = Unk_OnlineField<I32>(g_156a480,0x250)+600;
        }
    }
    if (Unk_OnlineField<I32>(g_156a480,0x250)<Unk_OnlineField<I32>(s,0x24) || !g_15d5d40[8]) {
        U32 command = 0x89335b6e;
        DisableCommands((Unk_Joypad*)((U8*)g_156a480+0xe50),2,1,1,&command,1);
    }
    if (sub_0376e40(s->m_pOwner)) {
        Unk_OnlineTrace(1);
        Unk_OnlineField<U32>(g_15dee08,0x4b8) = 0;
        __builtin_memset((U8*)g_15dee08+0x4bc,0,8);
        I32 frame = Unk_OnlineFrame();
        sub_03fbe00(g_15d5d40,2,&frame);
    } else if (sub_0377300(s->m_pOwner,nullptr)) {
        Unk_OnlineTrace(1);
    } else {
        if (sub_03f3780(g_15d5d40)) {
            bool allow = false;
            if (!sub_038b600(true) && !sub_03fb690(g_15d5d40)) {
                U32 count = g_151dc30.sub_09a0910();
                if (count<sub_03fb280(g_15d5d40) && sub_03fdea0(g_15d5d40)) {
                    bool belowLimit = true;
                    if (sub_0418450(g_15dee08)) {
                        count = g_151dc30.sub_09a0910();
                        belowLimit = count<sub_03f3420(g_15d5d40);
                    }
                    allow = belowLimit && (Unk_NetInfo4a8()!=2 || !Unk_OnlineField<U8>(g_156a488,0x2e3d));
                }
            }
            g_151c030.sub_09a10f0(true);
            g_151dc30.sub_09a10f0(!allow);
            Callback_LateJoin_Host();
        } else if (sub_09a0b70(&g_151c030)) {
            g_151c030.sub_09a10f0(true);
        }
        sub_03c6c00();
    }
    sub_0656330(s);
}

// Leave::Enter. Session teardown and end-of-game reporting use separate
// menu paths. The original visits both local slots even in single-screen play.
// @func 0x003793b0
void sub_03793b0(Unk_ProcessStateObj* s)
{
    Unk_OnlineField<U32>(g_15dee08,0x4c8) = 0;
    Unk_OnlineField<U32>(s,0x20) = 0;
    sub_038b780();
    Unk_OnlineSetFade(s->m_pOwner,1);
    Unk_OnlineField<I32>(s,0x1c) = Unk_OnlineField<I32>(g_156a480,0x130);
    sub_030ff20(g_158d680);
    g_15d38c0[0x2410] = 0;
    if (Unk_OnlineSessionFlag()) {
        sub_037adf0(&g_151c030);
        g_151dc18 = 1;
    }
    Unk_OnlineField<U32>(g_15d5d40,0x57a8) = 0;
    g_1598258 = 0;
    auto* host = sub_03f4a70(g_15d5d40);
    auto* local = GetMeNetPlayerTracker(g_15d5d40,0);
    if (host && local) {
        struct { U32 member,pad; U64 session; } msg;
        msg.member = local->vf_00();
        msg.session = Unk_NetInfo160();
        sub_03d8760(host->field_4d0,0x105,&msg,16);
    }

    if (g_151dc18 || Unk_OnlineSessionFlag() || sub_0418720(g_15dee08)) {
        if (sub_0418450(g_15dee08) && g_15c2b39) {
            Unk_OnlineRestore(s->m_pOwner);
            sub_03a5e30(g_15c1f80);
        }
        sub_03a4450();
        sub_0310640(g_158d680);
        sub_0310ad0(g_158d680,0x37656388);
        sub_0310ad0(g_158d680,0x53cbb5f2);
        if (!g_1a92110.sub_0c0a7b0() && !sub_0418450(g_15dee08))
            sub_0310ad0(g_158d680,0xb99a3235);
        sub_0310ad0(g_158d680,0xb808d03c);
        if (sub_09a0b70(&g_151c030)) {
            if (!sub_0418450(g_15dee08)) {
                U32 id = (U32)Unk_NetInfo160();
                sub_037c130(0x117,&id,4);
            } else {
                sub_037adf0(&g_151c030);
            }
        } else if (!Unk_OnlineField<U8>(s->m_pOwner,0xf8)) {
            sub_037adf0(&g_151c030);
        }
        sub_03c17d0(g_151dc30.field_c8 ? g_151dc30.field_18 : 0);
        g_151dc30.sub_099f420();
        g_1598258 = 1;
        sub_0418460(g_15dee08,0);
        Unk_OnlineTrace(1);
        sub_03afcc0(0x28,"NET_SM_LEAVE_GAME");
        return;
    }

    g_151dc30.sub_09a11b0(0);
    void* list = g_15c3b60+0x68;
    for (I32 slot=0; slot<2; ++slot) {
        auto* t = GetMeNetPlayerTracker(g_15d5d40,slot);
        if (!t)
            continue;
        void* player = (U8*)g_15c1f80+slot*0xf170;
        void* record = sub_03cdaf0(list,t);
        void* details = sub_03d0490(list,t);
        // The three counts have no later use in this build. The eight
        // tracker lookups and indexed increments are present at 0x379741.
        U32 team[3] = {};
        for (U32 i=0; i<8; ++i) {
            auto* peer = sub_03ec900(g_15d5d40,i);
            if (Unk_OnlineField<U8>(peer,0xe0))
                ++team[peer->field_214];
        }
        for (I32 i=0; i<2; ++i) {
            U32 index = sub_04037d0(g_15dd368,slot,i,-1)+0x245;
            ++Unk_OnlineCounter(slot,8+index*4);
        }
        if (sub_0418450(g_15dee08)) {
            if (!Unk_OnlineSessionFlag()) {
                size_t played = 0, won = 0;
                if (sub_03ed940(g_15d5d40)==2) {
                    played = 0x1e34;
                    won = 0x1e4c;
                } else if (sub_03ed940(g_15d5d40)==3) {
                    played = 0x1e38;
                    won = 0x1e50;
                } else if (sub_03ed940(g_15d5d40)==4) {
                    played = 0x1e5c;
                    won = 0x1e60;
                }
                if (played) {
                    ++Unk_OnlineCounter(slot,played);
                    if (Unk_OnlineField<U32>(g_15d5d40,0x5750)==Unk_OnlineField<U8>(details,7) &&
                        Unk_OnlineField<U32>(g_15d5d40,0x57ac)==3)
                        ++Unk_OnlineCounter(slot,won);
                }
                ++Unk_OnlineCounter(slot,0xa1c);
                if (Unk_OnlineField<U32>(g_15d5d40,0x57ac)==3)
                    ++Unk_OnlineCounter(slot,0xa20);
            }
            if (g_15c2b39) {
                Unk_OnlineRestore(s->m_pOwner);
            } else {
                if (!Unk_OnlineField<U32>(record,4) && !GetDcNetStat(list,0xb4c27ec3) &&
                    !GetDcNetStat(list,0x230015b3))
                    Unk_OnlineField<float>(g_15d5d40,0x28) = 2.0f;
                if (Unk_OnlineField<U8>(s->m_pOwner,0xf9)) {
                    I32 value = GetDcNetStat(list,0xb4c27ec3);
                    ProcessClanDay(g_159b218,value,Unk_OnlineField<I32>(record,4));
                }
            }
            Unk_OnlineModeStats(player,record,details);
        }
        sub_03a5e30(player);
    }

    if (!sub_0418450(g_15dee08)) {
        g_151c024 = 1;
        g_151dc30.sub_099f420();
        sub_03a4450();
        sub_0310640(g_158d680);
        sub_0310ad0(g_158d680,0x37656388);
        sub_0310ad0(g_158d680,0x966f9777);
        auto story = sub_0810ac0();
        bool saved = g_saveMgr.sub_080b200(1u << (story.m_value & 31));
        sub_0310ad0(g_158d680,g_156942a || saved ? 0x82d5c00b : 0x11fefb39);
        sub_0310ad0(g_158d680,0x53cbb5f2);
        sub_0310ad0(g_158d680,0xb99a3235);
        Unk_OnlineTrace(1);
        sub_03afcc0(sub_09a0b70(&g_151dc30) ? 4 : 0x12,
                    "g_matchSession.IsHost() ? NET_SM_CREATE_GAME_WAIT : NET_SM_CLIENT_LOBBY");
        return;
    }

    U64 ticks = __builtin_ia32_rdtsc()-g_1b76778;
    U64 freq = g_153d958;
    float elapsed = (float)(ticks/freq)+(float)(ticks%freq)/(float)freq;
    sub_03c1610(sub_0376190()+elapsed);
    sub_03a4450();
    sub_0310640(g_158d680);
    sub_0310ad0(g_158d680,0x37656388);
    sub_0310ad0(g_158d680,0x53cbb5f2);
    bool show = (Unk_OnlineField<U32>(g_15d5d40,0x57ac)|2)!=2 &&
                !Unk_OnlineSessionFlag() && Unk_OnlineField<U8>(s->m_pOwner,0xf9);
    sub_0310ad0(g_158d680,show ? 0xeea24795 : 0xe35f0f1a);
    if (sub_09a0b70(&g_151dc30)) {
        g_151dc30.sub_09a12d0(false);
        g_151dc30.sub_09a10f0(false);
    }
    sub_03c1950();
    sub_0418460(g_15dee08,1);
    if (sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40)) &&
        sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40))[0x5d]) {
        Unk_OnlineTrace(1);
        sub_03afcc0(0x14,"NET_SM_START_MATCHMAKING");
    } else {
        Unk_OnlineTrace(1);
        sub_03afcc0(sub_09a0b70(&g_151dc30) ? 0x11 : 0x12,
                    "g_matchSession.IsHost() ? NET_SM_SERVER_LOBBY : NET_SM_CLIENT_LOBBY");
    }
    if (Unk_OnlineCounter(0,0x1e4c) && Unk_OnlineCounter(0,0x1e50))
        g_15686f0.sub_0030ea0(0x12524dd6,1);
}
