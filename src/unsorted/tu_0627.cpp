// Original path absent. game/tasks from neighbour-interpolation
// TU 627, 0x06490d0..0x06498d5, 16 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/task-reload.h"

I32 g_16005e0;
I32 g_16005e4;   // not static: the original loads its address first (0x6490d0)
static Unk_TypeRecord g_16005e8;
static Unk_StateRecord g_1600678;
bool g_1600698;


// @func 0x006490d0
bool sub_06490d0() { return g_16005e4>0; }

// @func 0x00649410
bool sub_0649410(Process* p,void* mode) {
    if (p->vf_e8((U32)(uintptr_t)mode)) {
        if (Unk_TypeRecordIsA(p->field_38,g_1622050)) {
            // Q14: read the recipient before setting up four separate invalid arguments.
            // PushParam skips these, so only type and payload are initialized.
            auto* receiver = p->m_pHandle;
            const U32 receiverId = p->field_8c;
            Unk_BoxedValue param0, param1, param2, param3, out;
            param0.m_type = 0;
            param0.m_value = 0;
            param1.m_type = 0;
            param1.m_value = 0;
            param2.m_type = 0;
            param2.m_value = 0;
            param3.m_type = 0;
            param3.m_value = 0;
            sub_0a71ca0(&out, nullptr, 0, 0xc3564d6e, receiver, receiverId,
                        &param0, &param1, &param2, &param3);
        }
        sub_0a7f5b0(p);
    }
    return true;
}

// @func 0x006490e0
void sub_06490e0(int mode) {
    if (g_16005e4>0) return;
    ++g_16005e4;
    if (mode) {
        auto& serial=at<U32>(g_1524a70.field_00,0x2eac);
        serial+=1+(serial==~0u);
    }
    sub_02f4140(g_158bf10,mode);
    sub_07b4430();
    sub_0af3300(&g_181dd64);
    ResetFactionStatusMatrix();
    sub_0649ac0();
    sub_0736440();
    sub_070bb00(&g_1622210,mode);
    vf<void>(at<void*>(&g_1524a70,0x90),0x18,mode);
    g_1520720->sub_083c910();
    g_1520720->sub_083caf0();
    sub_030ff20(g_158d680);
    sub_031bfc0(g_158d680+0x10);
    sub_09b9fb0();
    vf<void>(g_15ff120,0x30);
    if (!at<U8>(g_156a488,0x2ea1)) vf<void>(g_15ff120+0x5f0,0x30);
    sub_00216a0();
    sub_06ed440();
    sub_0649ac0();
    sub_007ca90();
    sub_07c4000()->sub_07c4220();
    if (g_15198f8.sub_00727f0()==5) {
        Unk_NpcManagerAccessB access;
        at<U32>(access.m_pMgr,0x5350)=0;
    }
    sub_0842020(at<Unk_NdMessageManager*>(&g_1524a70,0x78),mode==2);
    if (mode==2) sub_0831870();
    sub_0775950(&g_1642b90);
    sub_0a7a750(&g_1769bb0,g_1769bb0.field_a0,sub_0649410,(void*)(intptr_t)mode);
    if (g_15dee08[0x32]) sub_03f8340(g_15d5d40);
    sub_084b400();
    I32 frames=30;
    sub_07a2d20(g_1524a70.field_48,mode,&frames);
    sub_08cd610(g_16970f0,false);
    sub_0c187e0((Unk_FxWaterMgr*)g_1a999a0);
    sub_0a345e0(g_172e520);
    ((Unk_WaterMgr*)g_1a999a0)->sub_0c18d70();
    sub_0c12240(&g_1a93220);
    sub_004ac30(sub_004abc0());
    sub_074da30(sub_0748060(0));
    sub_074da30(sub_0748060(1));
    sub_0be03b0();
    sub_008ab50();
    at<U32>(g_15f8988,0x60)=0;
    sub_0015060();
    sub_074f850(0);
    sub_074f850(1);
    sub_0a79cd0(&g_1769bb0);
    --g_16005e4;
    sub_00839e0();
    sub_06d06b0(&g_16107e8);
    sub_00d8a60(&g_1575558);
    if (g_1622008[0x10]) {
        sub_06fdfe0();
        g_1622008[0x10]=0;
    }
    sub_089adf0(g_1520860);
}

class ProcessReloadActors : public Process {
public:
    ~ProcessReloadActors() override;
    U32 vf_80() override;
    void vf_58() override;
    I32 vf_60(Unk_ProcessSpawnInfo*) override;
    class Active : public Unk_ProcessStateObj {
    public:
        ~Active() override;
        void Enter() override;
        void Update() override;
        I32 frame=0;
        bool hadPlayer;
        Unk_TaskNode* task;
    };
};

// @func 0x006494f0
U32 ProcessReloadActors::vf_80() { return 0x28; }

// @func 0x00649500
void* sub_0649500(void*,void* memory) {
    if (!memory) memory=operator new(0xe0);
    return new(memory) ProcessReloadActors;
}

// @func 0x00649540
Unk_ProcessStateObj* sub_0649540(const Unk_StateRecord* rec,void*) {
    auto state=new ProcessReloadActors::Active;
    state->m_pRecord=rec;
    return state;
}

// @func 0x00649580
void ProcessReloadActors::vf_58() { sub_0a802a0(this,&g_1600678); }

// @func 0x00649590
void sub_0649590() {
    g_1721c50.sub_09d66e0();
    g_1600698=true;
    Unk_SpawnInfo_14ed1f0 info(0x9ac21204,g_1769bb0.field_f8);
    sub_0a80bb0(&info,nullptr);
    auto menu=(Unk_1568970*)g_1524a70.field_20;
    sub_0a307a0(menu,nullptr);
    sub_0a30870(menu,0);
}

// @func 0x00649630 sym=_ZN19ProcessReloadActorsD2Ev


// @func 0x00649640 sym=_ZN19ProcessReloadActorsD0Ev
ProcessReloadActors::~ProcessReloadActors() {}

// @func 0x00649660
I32 ProcessReloadActors::vf_60(Unk_ProcessSpawnInfo* info) {
    m_flags|=0x40000;
    return Process::vf_60(info);
}

// @func 0x00649670 sym=_ZN19ProcessReloadActors6ActiveD2Ev


// @func 0x00649680 sym=_ZN19ProcessReloadActors6ActiveD0Ev
ProcessReloadActors::Active::~Active() {}

// @func 0x006496a0
void ProcessReloadActors::Active::Enter() {
    frame=at<I32>(at<void*>(m_pOwner,0xb0),16);
    hadPlayer=GetPlayer(0)!=nullptr;
    task=sub_0835960(g_164a780,false);
    sub_049c6d0(0);
    U8 setting=0;
    sub_0bc9f30((U8*)g_1524a70.field_48+0x85260,&setting,1,m_pOwner,1.f);
    if (task) {
        sub_0834390(g_164a780,2);
        sub_0794cd0(g_1524a70.field_40);
    } else sub_07a2da0(g_1524a70.field_48,2);
}

// @func 0x00649750
void ProcessReloadActors::Active::Update() {
    auto now=at<I32>(at<void*>(m_pOwner,0xb0),16);
    if (!sub_0794e60(g_1524a70.field_40,false) || at<I32>(g_1524a70.field_48,0x85150) || sub_0bc0080()) {
        frame=now;
        return;
    }
    if (now-frame<300) return;
    if (task) {
        I32 frames=30;
        sub_0836bb0(task,sub_0836450(task),&frames);
    } else if (hadPlayer && !GetPlayer(0)) sub_049c760(0);
    sub_0a7f5b0(m_pOwner);
}

// @func 0x00649820
void sub_0649820() {
    g_16005e0=0;
    const char* name="ProcessReloadActors";
    auto id=StringToStringId(name,true);
    auto base=StringToStringId("Process",true);
    sub_0beb8e0(&g_16005e8,(void*)name,id,sub_0649500,0x10000,base);
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_16005e8,g_1520448);
    sub_001b9a0(&g_1600678,name,"Active",sub_0649540,StringToStringId("Active",true),6);
}
