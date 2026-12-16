// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 268, 0x0242320..0x0242bfb, 33 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;


// Vtable 0x1496be8
class EscapeSkill : public Unk_Skill {
public:
    EscapeSkill();
    ~EscapeSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* pNpc, U32 key) override;
};

// Vtable 0x1496cb8
class Unk_1496cb8 : public Unk_SkillState {
public:
    Unk_1496cb8(const Unk_SkillStateDesc* d) { m_pDesc = d; }   // descriptor stored after the vptr [V]
    ~Unk_1496cb8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    bool started;
    bool sub_0242800();
};

// Vtable 0x1496d10
class Unk_1496d10 : public Unk_SkillState {
public:
    Unk_1496d10(const Unk_SkillStateDesc* d) { m_pDesc = d; }   // descriptor stored after the vptr [V]
    ~Unk_1496d10() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    I32 start=0;
};

extern Unk_SkillStateDesc g_1587530;   // MoveToSafePosition
extern Unk_SkillStateDesc g_1587548;   // React

// @func 0x00242320
EscapeSkill::EscapeSkill() : Unk_Skill("EscapeSkill") { at<U8>(this,0x7f)&=~1; }

// @func 0x00242350
const char* EscapeSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00242380
bool sub_0242380(EscapeSkill*) { return false; }

// @func 0x00242390
bool EscapeSkill::Think(Unk_Npc* n) { return 0; }

// @func 0x002423a0
void EscapeSkill::OnEnter(Unk_Npc* n)
{
    sub_00c0e20(chr(n));
    at<U8>(config(n),0)|=4;
    at<U32>(at<void*>(n,0xf18),0x840)=2;
    sub_086a1d0(chr(n),0,-1);
    ResetSelector(chr(n),9,true);
    if (auto c=slot<void*>(n,0xb80,1)) sub_02326e0(c,4);
    overlay(n,"smoke","in-smoke");
    transition(this,g_1587548);
    at<U8>(this,0x7f)&=~1;
}

// @func 0x002424c0
void sub_02424c0(EscapeSkill* skill) { transition(skill,g_1587548); }

// @func 0x002424e0
bool EscapeSkill::vf_30(Unk_Npc* n) { return 0; }

// @func 0x002424f0
void EscapeSkill::vf_48(Unk_Npc* n) { at<U8>(this,0x7f)|=1; }

// @func 0x00242500
void EscapeSkill::OnExit(Unk_Npc* n)
{
    sub_00c0e30(chr(n));
    overlay(n,"smoke","default");
    if (auto c=slot<void*>(n,0xb80,1)) sub_02326e0(c,0);
    if (!sub_009c740(chr(n))) {
        if (auto q=at<void*>(n,0xeb8)) sub_01d90c0(q);
    }
    at<U8>(this,0x7f)&=~1;
}

// @func 0x002425b0
void EscapeSkill::vf_80() {}

// @func 0x002425c0
Unk_SkillState* sub_02425c0(const Unk_SkillStateDesc* d,void*) { return new Unk_1496cb8(d); }

// @func 0x00242600
void sub_0242600(EscapeSkill* skill) { transition(skill,g_1587530); }

// @func 0x00242620
Unk_SkillState* sub_0242620(const Unk_SkillStateDesc* d,void*) { return new Unk_1496d10(d); }

// @func 0x00242660 sym=_ZN11EscapeSkillD2Ev
// @func 0x00242680 sym=_ZN11EscapeSkillD0Ev
EscapeSkill::~EscapeSkill() {}

// @func 0x002426b0 sym=_ZN9Unk_Skill5vf_50EP7Unk_NpcP9Unk_Event
// @func 0x002426c0 sym=_ZN9Unk_Skill5vf_58Ev
// Unk_Skill's inline default virtuals (unk/game-skill.h), emitted here with this TU's skill vtable;
// the base vtable 0x14981e0 holds the same addresses.

// @func 0x002426d0
U32 EscapeSkill::vf_70() { return 0xa0; }

// @func 0x002426e0
float EscapeSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x002426f0 sym=_ZN11Unk_1496cb8D2Ev
// @func 0x00242700 sym=_ZN11Unk_1496cb8D0Ev
Unk_1496cb8::~Unk_1496cb8() {}

// @func 0x00242710
void Unk_1496cb8::OnEnter()
{
    overlay(GetNpc(),"smoke","in-smoke");
    started=false;
}

// @func 0x00242770
void Unk_1496cb8::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00242790
bool Unk_1496cb8::Eval()
{
    if (!at<U8>(GetNpc(),0x2a21)) started=false;
    if (started) return !finished(child(GetNpc()));
    return sub_0242800();
}

// @func 0x002427e0
void Unk_1496cb8::vf_38() {}

// @func 0x002427f0
void Unk_1496cb8::vf_40() {}

// @func 0x00242800
bool Unk_1496cb8::sub_0242800()
{
    auto n=GetNpc();
    if (!sub_00c2390(chr(n),9)) return true;
    auto post=GetAssignedPost(chr(n),9);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    BehaviorMoveTo::Params params(0);
    auto frame=at<BoundFrame>(n,0xd0).GetParentSpace();
    params.m_pos.m=UnkQ_InvRotate(frame->m_rot.m,sub_06da820(&post).m-frame->m_pos.m);
    params.field_94=0;
    params.field_4c=0;
    params.field_44=params.field_48=-1;
    params.m_lookAim=Unk_LookAimMode_1494ef8();
    moveTo(n,params);
    started=true;
    return true;
}

// @func 0x002429f0 sym=_ZN11Unk_1496d10D2Ev
// @func 0x00242a00 sym=_ZN11Unk_1496d10D0Ev
Unk_1496d10::~Unk_1496d10() {}

// @func 0x00242a10
void Unk_1496d10::OnEnter()
{
    auto n=GetNpc();
    start=ticks(n);
    sub_0869fc0(chr(n),-1.f);
    auto layer=sub_09fad80(sub_07dcc00((NdGameObject*)n));
    if (sub_09cd890(layer)==0x5d2424dc && !sub_09cd840(layer)) {
        Unk_AnimFadeParams params;
        params.m_a0=0;
        params.m_a4=params.m_a8=.2f;
        params.m_c8=1;
        sub_09cd0d0(layer,0x5d2424dc,&params);
    }
}

// @func 0x00242b20
void Unk_1496d10::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00242b40
bool Unk_1496d10::Eval()
{
    if ((ticks(GetNpc())-start)/300.f>5.f)
        transition(m_pOwner,g_1587530);
    return true;
}

// @func 0x00242b90 sym=_GLOBAL__sub_I_tu_0268.cpp
U32 g_1587520;
U32 g_1587524;
U32 g_1587528;
U32 g_158752c;
static struct Unk_Init1587520 {
    Unk_Init1587520() {
        g_1587520 = 0;
        g_1587524 = 150;
        g_1587528 = 300;
        g_158752c = 300;
    }
} s_init1587520;
Unk_SkillStateDesc g_1587530(sub_02425c0,"MoveToSafePosition",3);
Unk_SkillStateDesc g_1587548(sub_0242620,"React",3);
