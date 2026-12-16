// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 305, 0x0275590..0x0275aa7, 23 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

bool HasDefendPoint(void*);
class BehaviorShootStationary : public BehaviorFsm {
public:
    class TurnToFace : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~TurnToFace() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
    class Idle : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    static void* TypeFactory(void*,void*);
    ~BehaviorShootStationary() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    struct Params {
        Params(I32,I32,I32,bool);
        U32 m_typeId;
        I32 mode,limit;
        bool field_0c,field_0d;
        U8 a : 3;
        U8 b : 5;
        U8 c : 4;
        U8 d : 4;
    };
    explicit BehaviorShootStationary(const void*);
    void sub_010a450();
    void sub_010a4b0(Unk_Npc*);
    bool sub_010a560(Unk_Npc*);
    U32 sub_010a610(Unk_Npc*);
    void sub_010a670();
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    Params params;
    U32 initial;
    I32 last;
};
static_assert(sizeof(BehaviorShootStationary)==0xb8,"registered size");

static void startDefend(Unk_Npc* n)
{
    runner(n)->sub_010df00(n);
    BehaviorShootStationary::Params params(1,1,-1,false);
    params.field_0d=true;
    auto b=new BehaviorShootStationary(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// Vtable 0x149b050
class DefendSkill : public Unk_Skill {
public:
    DefendSkill();
    ~DefendSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* pNpc, U32 key) override;
    Unk_ProcessHandleRec* rec;
    U32 id,pad;
    U8 flags;
};

// Vtable 0x149b120
class Unk_149b120 : public Unk_SkillState {
public:
    Unk_149b120(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149b120() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
};

extern Unk_SkillStateDesc g_1588560;   // DefendFromOpen

// @func 0x00275590
DefendSkill::DefendSkill() : Unk_Skill("DefendSkill")
{
    rec=nullptr;
    id=0;
    flags&=~1;
}

// @func 0x002755e0
const char* DefendSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00275610
bool sub_0275610(DefendSkill*,Unk_Npc* n) { return HasDefendPoint(at<void*>(n,0xf40)); }

// @func 0x00275620
bool DefendSkill::Think(Unk_Npc* n) { return HasDefendPoint(at<void*>(n,0xf40)); }

// @func 0x00275630
void DefendSkill::OnEnter(Unk_Npc* n)
{
    at<U8>(config(n),0)|=4;
    U32 level=sub_0649970();
    switch (level) {
    case 0: case 1: case 2: case 4:
        at<U32>(at<void*>(n,0xf18),0x840)=0;
        break;
    default:
        at<U32>(at<void*>(n,0xf18),0x840)=2;
        break;
    }
    transition(this,g_1588560);
    flags&=~1;
}

// @func 0x002756e0
void sub_02756e0(DefendSkill* skill) { transition(skill,g_1588560); }

// @func 0x00275700
bool DefendSkill::vf_30(Unk_Npc* n)
{
    sub_009c740(chr(n));
    auto knowledge=at<void*>(n,0xf40);
    if (knowledge) {
        auto e=sub_021a990(knowledge);
        auto end=sub_021a9a0(knowledge);
        Unk_AiEntity* point=nullptr;
        bool found=false;
        for (;e!=end;e=at<Unk_AiEntity*>(e,0)) {
            int kind=at<int>(e,0x48);
            if (kind==7) point=e;
            else if ((kind==3 || kind==4) && sub_020c870(e)==3 && !(at<U8>(e,0x1fd)&64))
                found=true;
        }
        if (point) {
            if (found) at<U32>(point,0x1fc)&=~0x8000000;
            else at<U32>(point,0x1fc)|=0x8000000;
        }
    }
    return !(flags&1) && HasDefendPoint(at<void*>(n,0xf40)) && sub_0253a80();
}

// @func 0x00275800
void DefendSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00275810
void DefendSkill::OnExit(Unk_Npc* n) { flags&=~1; }

// @func 0x00275820
void DefendSkill::vf_80() {}

// @func 0x00275830
Unk_SkillState* sub_0275830(const Unk_SkillStateDesc* d,void*) { return new Unk_149b120(d); }

// @func 0x00275870 sym=_ZN11DefendSkillD2Ev
// @func 0x00275890 sym=_ZN11DefendSkillD0Ev
DefendSkill::~DefendSkill() {}

// @func 0x002758c0
U32 DefendSkill::vf_70() { return 0xa0; }

// @func 0x002758d0
float DefendSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x002758e0 sym=_ZN11Unk_149b120D2Ev
// @func 0x002758f0 sym=_ZN11Unk_149b120D0Ev
Unk_149b120::~Unk_149b120() {}

// @func 0x00275900
void Unk_149b120::OnEnter() { startDefend(GetNpc()); }

// @func 0x00275980
void Unk_149b120::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x002759a0
bool Unk_149b120::Eval()
{
    Unk_Npc* n=GetNpc();
    auto b=child(n);
    if (!b || finished(b)) startDefend(n);
    return true;
}

// @func 0x00275a40
void Unk_149b120::vf_38() {}

// @func 0x00275a50
void Unk_149b120::vf_40() {}

// @func 0x00275a60 sym=_GLOBAL__sub_I_tu_0305.cpp
U32 g_1588550;
U32 g_1588554;
U32 g_1588558;
U32 g_158855c;
static struct Unk_Init1588550 {
    Unk_Init1588550() {
        g_1588550 = 0;
        g_1588554 = 150;
        g_1588558 = 300;
        g_158855c = 300;
    }
} s_init1588550;
Unk_SkillStateDesc g_1588560(sub_0275830,"DefendFromOpen",3);
