// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 274, 0x0249d60..0x024b3bb, 34 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

// Same declaration as TU 137.
class BehaviorShootMoving : public BehaviorMoveTo
{
public:
    struct Params {
        Params();
        U32 m_typeId;
        BehaviorMoveTo::Params move;
        U8 a : 3;
        U8 b : 5;
        U8 c : 4;
        U8 d : 4;
        U8 field_e2;
    };
    explicit BehaviorShootMoving(const void* raw);
    ~BehaviorShootMoving() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void vf_30(Unk_BehaviorRunner*,void*) override;
    U8 a : 3;
    U8 b : 5;
    U8 c : 4;
    U8 d : 4;
    I32 frame;
    U8 field_140;
};
// Vtable 0x1497530
class ApproachSkill : public Unk_Skill {
public:
    ApproachSkill();
    ~ApproachSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* pNpc, U32 key) override;
    I32 previous;
    U8 flags;
};

// Vtable 0x1497600
class Unk_1497600 : public Unk_SkillState {
public:
    Unk_1497600(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497600() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    bool started;
    bool sub_024abe0();
};

// Vtable 0x1497658
class Unk_1497658 : public Unk_SkillState {
public:
    Unk_1497658(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497658() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool started;
    bool sub_024b110();
};

extern Unk_SkillStateDesc g_1587860;   // Approach
extern Unk_SkillStateDesc g_1587878;   // Uncover

// @func 0x00249d60
ApproachSkill::ApproachSkill() : Unk_Skill("ApproachSkill") { flags&=~3; }

// @func 0x00249da0
const char* ApproachSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00249dd0
bool sub_0249dd0(ApproachSkill*,Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (!e || !groupOf(n) || (at<U8>(e,0x1fd)&64)) return false;
    if (U32(at<I32>(e,0x48)-3)>1) return false;
    if (combatByte(n,0x15) && sub_00ade70(n)) return false;
    auto point=predicted(e);
    if (!sub_0860500(sub_00b8630(chr(n)),&point,nullptr,0.5f)) {
        bool missing=missingPost(n,2) && missingPost(n,3);
        int mode=combatInt(n,12);
        if (!missing && mode!=1) return false;
    }
    if (missingPost(n,5) && missingPost(n,6)) return false;
    if (at<void*>(n,0x1000)) return false;
    auto knowledge=at<void*>(n,0xf40);
    point=predicted(e);
    return !sub_021c6b0(knowledge,&point);
}

// @func 0x00249ff0
bool sub_0249ff0(ApproachSkill*,Unk_Npc* n)
{
    auto g=groupOf(n);
    auto list=threats(n);
    auto e=sub_009c740(chr(n));
    auto a=GetAssignedPost(chr(n),5);
    auto b=GetAssignedPost(chr(n),6);
    if (!sub_06dab00(&b)) return false;
    if (!sub_06dab00(&a)) return true;
    if (list->sub_01ffc60() && !list->sub_0200350()) return true;
    if (combatByte(n,0x17)) return true;
    if (!g || !e) return false;
    if (sub_01de680(g,at<Unk_ProcessHandle>(e,0x38))) return true;
    return !list->sub_01ffc60() && !sub_01df730(g);
}

// @func 0x0024a0f0
void sub_024a0f0(ApproachSkill*,Unk_Npc* n)
{
    auto g=groupOf(n);
    if (g->sub_01e2480(chr(n),2)) g->sub_01e3100(chr(n),2);
}

// @func 0x0024a130
bool ApproachSkill::Think(Unk_Npc* n)
{
    auto g=groupOf(n);
    auto list=threats(n);
    auto e=sub_009c740(chr(n));
    if (!sub_0249dd0(this,n)) {
        sub_024a0f0(this,n);
        return false;
    }
    bool missing=missingPost(n,2) && missingPost(n,3);
    if (combatByte(n,0x15) && sub_020d100(e)) return false;
    if (combatInt(n,12)==1 || missing) return true;
    if (sub_020d100(e) && (at<U8>(e,0x1e4)&0x78)) {
        sub_024a0f0(this,n);
        return false;
    }
    if (g->sub_01e2480(chr(n),2)) return true;
    if (!at<AiNpcGroup>(g,8).sub_01d66b0() || list->sub_01ffc60()) return false;
    if (sub_01ded80(g,at<Unk_ProcessHandle>(e,0x38)).m_value<61 || !request(g,n,2)) return false;
    flags|=2;
    return true;
}

// @func 0x0024a390
void ApproachSkill::OnEnter(Unk_Npc* n)
{
    auto g=groupOf(n);
    if (request(g,n,2)) g->sub_01e3080(chr(n),2);
    auto e=sub_009c740(chr(n));
    sub_00c0d00(chr(n),"",0,"",3);
    sub_00c0e20(chr(n));
    at<U8>(config(n),0)|=4;
    previous=at<I32>(at<void*>(n,0xf18),0x840);
    mode(n,2);
    if (e) at<U8>(e,0x1ff)|=4;
    flags&=~1;
    NpcAndNearestAlly selector(chr(n),2,0,0);
    sub_00173a0(g_1565d90,0xea8cfc05,&selector,nullptr,nullptr);
    transition(this,sub_0249ff0(this,n)?g_1587878:g_1587860);
    int target=combatByte(n,0x17) && combatInt(n,12)==2 ? 2 : 1;
    if (sub_08682a0((Unk_NavCharacter*)n)!=target) {
        sub_0869fc0(chr(n),-1.f);
        sub_086a1d0(chr(n),target,-1);
    }
}

// @func 0x0024a560
void sub_024a560(ApproachSkill* skill) { transition(skill,g_1587878); }

// @func 0x0024a580
void sub_024a580(ApproachSkill* skill) { transition(skill,g_1587860); }

// @func 0x0024a5a0
void ApproachSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x0024a5b0
void ApproachSkill::OnExit(Unk_Npc* n)
{
    auto g=groupOf(n);
    mode(n,previous);
    sub_00c0e30(chr(n));
    if (g) g->sub_01e3170(chr(n),2);
    flags&=~3;
}

// @func 0x0024a610
bool ApproachSkill::vf_30(Unk_Npc* n)
{
    if (!sub_0249dd0(this,n) || (flags&1)) return false;
    if (slot<bool>(n,0x748) && combatByte(n,0x18)) {
        auto ctrl=at<void*>(n,0x610);
        if (ctrl) {
            if (auto sub=slot<void*>(ctrl,0x40)) {
                slot<void>(sub,0xa8,0,0,1);
                sub_01be290(at<void*>(n,0xf28),0x226d348e);
                slot<void>(sub,0x90,1);
            }
        }
    }
    threats(n);
    auto e=sub_009c740(chr(n));
    auto g=groupOf(n);
    if (sub_020d100(e) && g && slot<bool>(n,0x740) && !sub_00a1120(n) && request(g,n,7)) {
        g->sub_01e3080(chr(n),7);
        return false;
    }
    if (controlAge(n)<=299) sub_009e330(n);
    resetView(n);
    return sub_0253a80();
}

// @func 0x0024a7b0
void ApproachSkill::vf_80() {}

// @func 0x0024a7c0
Unk_SkillState* sub_024a7c0(const Unk_SkillStateDesc* d,void*) { return new Unk_1497600(d); }

// @func 0x0024a800
Unk_SkillState* sub_024a800(const Unk_SkillStateDesc* d,void*) { return new Unk_1497658(d); }

// @func 0x0024a840 sym=_ZN13ApproachSkillD2Ev
// @func 0x0024a860 sym=_ZN13ApproachSkillD0Ev
ApproachSkill::~ApproachSkill() {}

// @func 0x0024a890
U32 ApproachSkill::vf_70() { return 0xa0; }

// @func 0x0024a8a0
float ApproachSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x0024a8b0 sym=_ZN11Unk_1497600D2Ev
// @func 0x0024a8c0 sym=_ZN11Unk_1497600D0Ev
Unk_1497600::~Unk_1497600() {}

// @func 0x0024a8d0
void Unk_1497600::OnEnter()
{
    auto n=GetNpc();
    auto g=groupOf(n);
    // File-local: here the request time is an 8-byte temporary built after the slot is loaded,
    // unlike request() [V 0x24a903, 0x24a907].
    struct Time { I32 time; I32 unk; Time(I32 t) { time=t; } };   // UNRESOLVED: second word never written
    if (g && at<I32(*)(void*,Unk_Npc*,I32,const Time&)>(*(void**)g,0x70)(g,n,5,Time(0xc0000000))==1)
        g->sub_01e3080(chr(n),5);
    ResetSelector(chr(n),5,true);
    started=false;
}

// @func 0x0024a950
void Unk_1497600::OnExit() { endRole(GetNpc(),5); }

// @func 0x0024a9a0
bool Unk_1497600::Eval()
{
    if (!started) return sub_024abe0();
    auto s=m_pOwner;
    auto n=GetNpc();
    auto g=groupOf(n);
    auto e=sub_009c740(chr(n));
    if (g && sub_01de680(g,at<Unk_ProcessHandle>(e,0x38))) {
        transition(s,g_1587878);
        return true;
    }
    auto b=child(n);
    if (!b) return true;
    if ((at<U32>(b,8)&3)==2) {
        started=false;
        return true;
    }
    if (!finished(b)) return true;
    if (sub_00c2390(chr(n),5)) {
        auto post=GetAssignedPost(chr(n),5);
        auto dest=sub_06da820(&post);
        auto here=position(n);
        if (sub_06dab00(&post) && at<float>(&post,0x14)>0.1f) {
            auto d=dest.m-here.m;
            auto sq=UnkV_Dot3(d,d);
            if ((sq*UnkV_RsqrtNR(sq))[0]>2.f) started=false;
        }
    }
    if (g && started && request(g,n,6)) {
        g->sub_01e3080(chr(n),6);
        transition(s,g_1587878);
    }
    return true;
}

// @func 0x0024abc0
void Unk_1497600::vf_38() {}

// @func 0x0024abd0
void Unk_1497600::vf_40() {}

// @func 0x0024abe0
bool Unk_1497600::sub_024abe0()
{
    auto n=GetNpc();
    if (!sub_00c2390(chr(n),5)) return true;
    auto post=GetAssignedPost(chr(n),5);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    BehaviorShootMoving::Params params;
    auto& move=params.move;
    move.m_pos=localPost(n,post);
    move.field_94=2;
    I32 choice=combatInt(n,0x10);
    if (choice==0) move.field_4c=0;
    else if (choice==1) move.field_4c=combatByte(n,0x15) || !(((ApproachSkill*)m_pOwner)->flags&2);
    move.m_lookAim=Unk_LookAimMode_1494eb0();
    move.field_44=combatByte(n,0x15)?-1.f:4.f;
    move.field_48=-1.f;
    startChild<BehaviorShootMoving>(n,params);
    started=true;
    return true;
}

// @func 0x0024ae30 sym=_ZN11Unk_1497658D2Ev
// @func 0x0024ae40 sym=_ZN11Unk_1497658D0Ev
Unk_1497658::~Unk_1497658() {}

// @func 0x0024ae50
void Unk_1497658::OnEnter()
{
    auto n=GetNpc();
    started=false;
    if (combatByte(n,0x15)) at<I32>(sub_08681a0(chr(n)),0x38)=2;
}

// @func 0x0024ae90
void Unk_1497658::OnExit()
{
    auto n=GetNpc();
    at<I32>(sub_08681a0(chr(n)),0x38)=0;
    endRole(n,6);
}

// @func 0x0024aef0
bool Unk_1497658::Eval()
{
    auto n=GetNpc();
    auto e=sub_009c740(chr(n));
    if (started && !sub_00c2730(chr(n))) started=false;
    if (!started) return sub_024b110();
    auto b=child(n);
    if (!b) return true;
    if ((at<U32>(b,8)&3)==2) {
        started=false;
        return true;
    }
    if (!finished(b)) return true;
    auto g=groupOf(n);
    g->sub_01e3170(chr(n),6);
    sub_0869fc0(chr(n),-1.f);
    if (sub_020c9f0(e,at<Unk_AiFrame>(e,0x78)).m_value>=150 ||
        (g && sub_01de680(g,at<Unk_ProcessHandle>(e,0x38)))) {
        started=false;
        ResetSelector(chr(n),6,true);
        auto here=position(n);
        sub_06d1f90(n,&here,4.f);
        return true;
    }
    if (combatByte(n,0x17) && !slot<bool>(n,0x740) && combatInt(n,12)!=1) {
        if (g) g->sub_01e3100(chr(n),10);
    } else {
        auto list=threats(n);
        for (int i=0;i<list->sub_01ffbd0();++i)
            if (auto entity=list->GetThreat(i)) sub_020c1b0(entity,true);
    }
    return false;
}

// @func 0x0024b110
bool Unk_1497658::sub_024b110()
{
    auto n=GetNpc();
    if (!sub_00c2390(chr(n),6)) return true;
    auto post=GetAssignedPost(chr(n),6);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    BehaviorMoveTo::Params params(0);
    params.m_pos=localPost(n,post);
    bool special=combatByte(n,0x15);
    bool hold=!special && (((ApproachSkill*)m_pOwner)->flags&2);
    params.field_4c=hold?0:1;
    params.field_44=special || hold?-1.f:4.f;
    params.field_48=-1;
    params.field_94=2;
    params.m_lookAim=Unk_LookAimMode_1494eb0();
    sub_009c740(chr(n));
    moveTo(n,params);
    started=true;
    return true;
}

// @func 0x0024b350 sym=_GLOBAL__sub_I_tu_0274.cpp
U32 g_1587850;
U32 g_1587854;
U32 g_1587858;
U32 g_158785c;
static struct Unk_Init1587850 {
    Unk_Init1587850() {
        g_1587850 = 0;
        g_1587854 = 150;
        g_1587858 = 300;
        g_158785c = 300;
    }
} s_init1587850;
Unk_SkillStateDesc g_1587860(sub_024a7c0,"Approach",3);
Unk_SkillStateDesc g_1587878(sub_024a800,"Uncover",3);
