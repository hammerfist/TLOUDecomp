// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 301, 0x0271550..0x02723b8, 52 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;


// Vtable 0x149a940
class InfectedSleepSkill : public Unk_Skill {
public:
    InfectedSleepSkill();
    ~InfectedSleepSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    bool vf_58() override;
    const char* GetStateName() override;
    void vf_80() override;
    I32 vf_b8(void* a,void* b,void* c,void* d) override;
    Unk_SMathVec4 point;
    U8 flags;
    bool sub_0271850();
    // Original slot 0x90 uses edx. Kept separate from the no-argument base declaration.
    float vf_90(Unk_Npc* pNpc,U32 key) override;
    void sub_02719b0(Unk_AiEntity*);
    void sub_02719e0(Unk_AiEntity*);
};

// Vtable 0x149aa10
class Unk_149aa10 : public Unk_SkillState {
public:
    Unk_149aa10(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149aa10() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x149aa58
class Unk_149aa58 : public Unk_SkillState {
public:
    Unk_149aa58(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149aa58() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149aaa0
class Unk_149aaa0 : public Unk_SkillState {
public:
    Unk_149aaa0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149aaa0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149aae8
class Unk_149aae8 : public Unk_SkillState {
public:
    Unk_149aae8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149aae8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149ab30
class Unk_149ab30 : public Unk_SkillState {
public:
    Unk_149ab30(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149ab30() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1588368;   // Sleep
extern Unk_SkillStateDesc g_1588380;   // Stir
extern Unk_SkillStateDesc g_1588398;   // Listen
extern Unk_SkillStateDesc g_15883b0;   // Agitated
extern Unk_SkillStateDesc g_15883c8;   // Exit

// @func 0x00271550
InfectedSleepSkill::InfectedSleepSkill() : Unk_Skill("InfectedSleepSkill") { flags&=0xf0; }

// @func 0x00271590
bool InfectedSleepSkill::Think(Unk_Npc* n) { return slot<bool>(n,0xe80); }

// @func 0x002715a0
void InfectedSleepSkill::OnEnter(Unk_Npc* n)
{
    at<I32>(sub_08681a0(chr(n)),0x2c)=0;
    mode(n,0);
    sub_00b18f0(n,0);
    at<U8>(config(n),0)|=4;
    slot<void>(sleepController(n),0x90);
    slot<void>(n,0xe98,true);
    sub_0135c20(n,"sleep");
    flags&=~1;
    transition(this,g_1588368);
}

// @func 0x00271680
void sub_0271680(InfectedSleepSkill* skill) { transition(skill,g_1588368); }

// @func 0x002716a0
bool InfectedSleepSkill::vf_30(Unk_Npc* n)
{
    if ((flags&1) && !inState(this,0xe5fee850)) transition(this,g_15883c8);
    return sub_0253a80();
}

// @func 0x002716f0
void sub_02716f0(InfectedSleepSkill* skill) { transition(skill,g_15883c8); }

// @func 0x00271710
void InfectedSleepSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00271720
void InfectedSleepSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    switch (event->m_message) {
    case 0xc64ea670:
        point=Unk_AsBoxed(event->m_numParams>0?event->m_params:&g_17697c0)->GetAsPoint();
        flags|=8;
        transition(this,g_1588398);
        break;
    case 0x2871dfd1:
    case 0x3b6cde52:
        at<U8>(&event->m_response,0)=sub_0271850();
        event->m_response.m_type=1;
        break;
    }
}

// @func 0x00271830
void sub_0271830(InfectedSleepSkill* skill) { transition(skill,g_1588398); }

// @func 0x00271850
bool InfectedSleepSkill::sub_0271850()
{
    auto state=m_fsm.m_pState;
    if (!state) return false;
    auto d=(const Unk_SkillStateDesc*)state->field_10;
    return d==&g_1588368 || d==&g_1588380;
}

// @func 0x00271880
I32 InfectedSleepSkill::vf_b8(void* a,void* b,void* c,void* d) { return 0x1; }

// @func 0x00271890
void InfectedSleepSkill::OnExit(Unk_Npc* n)
{
    n=m_pOwner;
    auto nav=sub_08681a0(chr(n));
    at<I32>(nav,0x2c)=slot<I32>(n,0xad0);
    slot<void>(sleepController(n),0xc8);
    sub_0135c20(n,"no-change");
    slot<void>(n,0xe78,false);
}

// @func 0x00271900
const char* InfectedSleepSkill::GetStateName() { return stateName(this,"<no-state>"); }

// @func 0x00271930
void InfectedSleepSkill::vf_80() {}

// @func 0x00271940
float InfectedSleepSkill::vf_90(Unk_Npc* pNpc,U32 key)
{
    auto actor=chr(m_pOwner);
    float value=sub_0135d10(actor,key);
    return value*(sub_0271850()?at<float>((void*)sub_0133640(actor),0x20):1.f);
}

// @func 0x002719b0
void InfectedSleepSkill::sub_02719b0(Unk_AiEntity* e)
{
    if (e) {
        auto owner=chr(m_pOwner);
        at<U32>(e,0x1fc)|=0x80000;
        sub_0132e00(0xa202f18e,owner,0xbe67ae82);
    }
}

// @func 0x002719e0
void InfectedSleepSkill::sub_02719e0(Unk_AiEntity* e)
{
    if (e) {
        auto n=m_pOwner;
        sub_020c1b0(e,false);
        sub_0132e00(0x32499343,chr(n),0xbe67ae82);
    }
}

// @func 0x00271a20
Unk_SkillState* sub_0271a20(const Unk_SkillStateDesc* d,void*) { return new Unk_149aa10(d); }

// @func 0x00271a60
Unk_SkillState* sub_0271a60(const Unk_SkillStateDesc* d,void*) { return new Unk_149aa58(d); }

// @func 0x00271aa0
void sub_0271aa0(InfectedSleepSkill* skill) { transition(skill,g_1588380); }

// @func 0x00271ac0
Unk_SkillState* sub_0271ac0(const Unk_SkillStateDesc* d,void*) { return new Unk_149aaa0(d); }

// @func 0x00271b00
Unk_SkillState* sub_0271b00(const Unk_SkillStateDesc* d,void*) { return new Unk_149aae8(d); }

// @func 0x00271b40
void sub_0271b40(InfectedSleepSkill* skill) { transition(skill,g_15883b0); }

// @func 0x00271b60
Unk_SkillState* sub_0271b60(const Unk_SkillStateDesc* d,void*) { return new Unk_149ab30(d); }

// @func 0x00271ba0 sym=_ZN18InfectedSleepSkillD2Ev
// @func 0x00271bc0 sym=_ZN18InfectedSleepSkillD0Ev
InfectedSleepSkill::~InfectedSleepSkill() {}

// @func 0x00271bf0
bool InfectedSleepSkill::vf_58() { return 0; }

// @func 0x00271c00 sym=_ZN11Unk_149aa10D2Ev
// @func 0x00271c10 sym=_ZN11Unk_149aa10D0Ev
Unk_149aa10::~Unk_149aa10() {}

// @func 0x00271c20
void Unk_149aa10::OnEnter() { sub_0137310(GetNpc(),false); }

// @func 0x00271c30
bool Unk_149aa10::Eval()
{
    auto s=(InfectedSleepSkill*)m_pOwner;
    auto n=GetNpc();
    auto e=sub_0136ea0(n,true);
    if (e) {
        I32 age=ticks(GetNpc())-field_18;
        int result=sub_0137760(n,e,&age);
        // Q14: the new bit is the left operand (flags loaded after the compare).
        s->flags=(result==2?2:0)|(s->flags&~2);
        if (result!=1) transition(s,g_1588380);
    }
    return true;
}

// @func 0x00271cd0 sym=_ZN11Unk_149aa58D2Ev
// @func 0x00271ce0 sym=_ZN11Unk_149aa58D0Ev
Unk_149aa58::~Unk_149aa58() {}

// @func 0x00271cf0
void Unk_149aa58::OnEnter()
{
    auto n=GetNpc();
    ((InfectedSleepSkill*)m_pOwner)->flags&=~4;
    at<U8>(n,0x452c)|=0x80;
    slot<void>(sleepController(n),0x98);
}

// @func 0x00271d30
void Unk_149aa58::OnExit() { at<U16>(GetNpc(),0x452c)&=~0x80; }

// @func 0x00271d50
bool Unk_149aa58::Eval()
{
    auto s=(InfectedSleepSkill*)m_pOwner;
    auto n=GetNpc();
    auto settings=(void*)sub_0133640(chr(n));
    auto e=sub_0136ea0(n,true);
    if (slot<bool>(sleepController(n),0x60)) {
        if (e && ticks(GetNpc())-field_18>I32(at<float>(settings,0x38)*300.f)) {
            auto age=sub_020c9f0(e,at<Unk_AiFrame>(e,0x28));
            if (age.m_value<ticks(GetNpc())-field_18-I32(at<float>(settings,0x38)*300.f))
                s->flags|=4;
        }
    } else if (!(s->flags&4)) {
        s->sub_02719b0(e);
        transition(s,g_1588368);
    } else transition(s,(s->flags&2)?g_1588398:g_15883b0);
    return true;
}

// @func 0x00271eb0 sym=_ZN11Unk_149aaa0D2Ev
// @func 0x00271ec0 sym=_ZN11Unk_149aaa0D0Ev
Unk_149aaa0::~Unk_149aaa0() {}

// @func 0x00271ed0
void Unk_149aaa0::OnEnter()
{
    auto s=(InfectedSleepSkill*)m_pOwner;
    auto n=GetNpc();
    mode(n,(at<U16>(n,0x452c)>>6)&1);
    BehaviorInfectedListen::Params params;
    params.field_29=s->flags&8;
    params.m_pos=s->point;
    startChild<BehaviorInfectedListen>(n,params);
}

// @func 0x00271f70
void Unk_149aaa0::OnExit()
{
    auto n=GetNpc();
    ((InfectedSleepSkill*)m_pOwner)->flags&=~8;
    mode(n,0);
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00271fa0
bool Unk_149aaa0::Eval()
{
    auto s=(InfectedSleepSkill*)m_pOwner;
    auto n=GetNpc();
    if (!active(n,0x21aed58)) {
        s->sub_02719e0(sub_0136ea0(n,true));
        transition(s,g_1588368);
    }
    return true;
}

// @func 0x00272040 sym=_ZN11Unk_149aae8D2Ev
// @func 0x00272050 sym=_ZN11Unk_149aae8D0Ev
Unk_149aae8::~Unk_149aae8() {}

// @func 0x00272060
void Unk_149aae8::OnEnter()
{
    auto n=GetNpc();
    auto settings=(void*)sub_0133640(chr(n));
    sub_0137310(n,false);
    mode(n,1);
    BehaviorInfectedCanvass::Params params;
    at<U8>(&params,0x38)&=~4;
    at<U32>(&params,0x30)=at<U32>(settings,0xd4);
    at<U32>(&params,0x34)=at<U32>(settings,0xd0);
    startChild<BehaviorInfectedCanvass>(n,params);
}

// @func 0x00272110
void Unk_149aae8::OnExit()
{
    auto n=GetNpc();
    mode(n,0);
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00272140
bool Unk_149aae8::Eval()
{
    auto s=(InfectedSleepSkill*)m_pOwner;
    auto n=GetNpc();
    // Q14: !active(n,0xa11a0243) spelled out; with the helper the two sub_0136ea0 calls are
    // hoisted into one, the original branches straight on the status test.
    auto b=child(n);
    if (!b || !sub_0bebb00(at<void*>(b,0x18),0xa11a0243) || finished(b)) {
        s->sub_02719b0(sub_0136ea0(n,true));
        transition(s,g_1588368);
    } else if (auto e=sub_0136ea0(n,true)) {
        I32 age=ticks(GetNpc())-field_18;
        if (sub_0137760(n,e,&age)==2) transition(s,g_1588398);
    }
    return true;
}

// @func 0x00272230 sym=_ZN11Unk_149ab30D2Ev
// @func 0x00272240 sym=_ZN11Unk_149ab30D0Ev
Unk_149ab30::~Unk_149ab30() {}

// @func 0x00272250
void Unk_149ab30::OnEnter() {}

// @func 0x00272260
void Unk_149ab30::OnExit() { notify(GetNpc(),0xf20e96a0); }

// @func 0x002722e0
bool Unk_149ab30::Eval() { return 0; }

// @func 0x002722f0 sym=_GLOBAL__sub_I_tu_0301.cpp
U32 g_1588358;
U32 g_158835c;
U32 g_1588360;
U32 g_1588364;
static struct Unk_Init1588358 {
    Unk_Init1588358() {
        g_1588358 = 0;
        g_158835c = 150;
        g_1588360 = 300;
        g_1588364 = 300;
    }
} s_init1588358;
Unk_SkillStateDesc g_1588368(sub_0271a20,"Sleep",3);
Unk_SkillStateDesc g_1588380(sub_0271a60,"Stir",3);
Unk_SkillStateDesc g_1588398(sub_0271ac0,"Listen",3);
Unk_SkillStateDesc g_15883b0(sub_0271b00,"Agitated",3);
Unk_SkillStateDesc g_15883c8(sub_0271b60,"Exit",3);
