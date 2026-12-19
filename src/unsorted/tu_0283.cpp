// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 283, 0x0253d80..0x025444c, 29 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/static-init.h"
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

// Vtable 0x14982d8
class PrototypeSkill : public Unk_Skill {
public:
    PrototypeSkill();
    ~PrototypeSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    const char* GetStateName() override;
    void vf_80() override;
};

// Vtable 0x14983a8
class Unk_14983a8 : public Unk_SkillState {
public:
    Unk_14983a8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14983a8() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x14983f0
class Unk_14983f0 : public Unk_SkillState {
public:
    Unk_14983f0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14983f0() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1498438
class Unk_1498438 : public Unk_SkillState {
public:
    Unk_1498438(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498438() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1587a88;   // DebugAnim1
extern Unk_SkillStateDesc g_1587aa0;   // DebugAnim2
extern Unk_SkillStateDesc g_1587ab8;   // DebugAnim3

// @func 0x00253d80
PrototypeSkill::PrototypeSkill() : Unk_Skill("PrototypeSkill") {}

// @func 0x00253db0
bool PrototypeSkill::Think(Unk_Npc* n) { return true; }

// @func 0x00253dc0
void PrototypeSkill::OnEnter(Unk_Npc* n)
{
    sub_08691d0(chr(n),"",0,"");
    transition(this,g_1587a88);
}

// @func 0x00253e00
void sub_0253e00(PrototypeSkill* skill) { transition(skill,g_1587a88); }

// @func 0x00253e20
bool PrototypeSkill::vf_30(Unk_Npc* n)
{
    auto data=sub_09fa7b0(sub_07dcc00((NdGameObject*)n));
    at<U32>(data,0x30)=0;
    return sub_0253a80();
}

// @func 0x00253e50
void PrototypeSkill::vf_48(Unk_Npc* n) {}

// @func 0x00253e60
void PrototypeSkill::OnExit(Unk_Npc* n)
{
    sub_0869210(chr(n),"",0,"");
    DisableLookAt((Unk_NavCharacter*)n,0);
}

// @func 0x00253e90
const char* PrototypeSkill::GetStateName() { return stateName(this,"<invalid>"); }

// @func 0x00253ec0
void PrototypeSkill::vf_80() {}

// @func 0x00253ed0
Unk_SkillState* sub_0253ed0(const Unk_SkillStateDesc* d,void*) { return new Unk_14983a8(d); }

// @func 0x00253f10
Unk_SkillState* sub_0253f10(const Unk_SkillStateDesc* d,void*) { return new Unk_14983f0(d); }

// @func 0x00253f50
void sub_0253f50(PrototypeSkill* skill) { transition(skill,g_1587aa0); }

// @func 0x00253f70
Unk_SkillState* sub_0253f70(const Unk_SkillStateDesc* d,void*) { return new Unk_1498438(d); }

// @func 0x00253fb0
void sub_0253fb0(PrototypeSkill* skill) { transition(skill,g_1587ab8); }

// @func 0x00253fd0 sym=_ZN14PrototypeSkillD2Ev
// @func 0x00253ff0 sym=_ZN14PrototypeSkillD0Ev
PrototypeSkill::~PrototypeSkill() {}

// @func 0x00254020 sym=_ZN11Unk_14983a8D2Ev
// @func 0x00254030 sym=_ZN11Unk_14983a8D0Ev
Unk_14983a8::~Unk_14983a8() {}

// @func 0x00254040
// The overlay and fade setup is written out in both OnEnter: the original has it in place in
// each (368 and 378 bytes), not as a shared call.
void Unk_14983a8::OnEnter()
{
    Unk_Npc* n=GetNpc();
    auto overlays=at<Unk_AnimOverlays*>(sub_07dcc00((NdGameObject*)n),0x48);
    auto layer=sub_09fad80(sub_07dcc00((NdGameObject*)n));
    auto prefix=slot<const char*>(n,0xa80);
    overlays->sub_09ee180(sub_0108c90(prefix,"idle^move","idle^move-fw"),false);
    overlays->sub_09ee180(sub_0108c90(prefix,"move","run"),false);
    overlays->sub_09ee180(sub_0108c90(prefix,"demeanor","aggressive"),false);
    Unk_AnimFadeParams params;
    params.m_a0=0;
    params.m_a4=.2f;
    params.m_a8=.2f;
    params.m_c8=1;
    params.m_mode=0;
    params.m_apRef=at<BoundFrame>(n,0xd0);
    params.m_hasApRef=1;
    params.m_c9_9=0;
    sub_09cd0d0(layer,0x3daee117,&params);
}

// @func 0x002541b0
bool Unk_14983a8::Eval()
{
    if (ticks(GetNpc())-field_18>=10) transition(m_pOwner,g_1587aa0);
    return true;
}

// @func 0x002541f0 sym=_ZN11Unk_14983f0D2Ev
// @func 0x00254200 sym=_ZN11Unk_14983f0D0Ev
Unk_14983f0::~Unk_14983f0() {}

// @func 0x00254210
void Unk_14983f0::OnEnter()
{
    Unk_Npc* n=GetNpc();
    auto overlays=at<Unk_AnimOverlays*>(sub_07dcc00((NdGameObject*)n),0x48);
    auto layer=sub_09fad80(sub_07dcc00((NdGameObject*)n));
    auto prefix=slot<const char*>(n,0xa80);
    overlays->sub_09ee180(sub_0108c90(prefix,"idle^move","idle^move-fw"),false);
    overlays->sub_09ee180(sub_0108c90(prefix,"move","walk"),false);
    overlays->sub_09ee180(sub_0108c90(prefix,"demeanor","aggressive"),false);
    Unk_AnimFadeParams params;
    params.m_a0=0;
    params.m_a4=2.f;
    params.m_a8=2.f;
    params.m_c8=1;
    params.m_mode=1;
    params.m_apRef=at<BoundFrame>(n,0xd0);
    params.m_hasApRef=1;
    params.m_c9_9=0;
    sub_09cd0d0(layer,0x3daee117,&params);
}

// @func 0x00254390
bool Unk_14983f0::Eval() { return true; }

// @func 0x002543a0 sym=_ZN11Unk_1498438D2Ev
// @func 0x002543b0 sym=_ZN11Unk_1498438D0Ev
Unk_1498438::~Unk_1498438() {}

// @func 0x002543c0
void Unk_1498438::OnEnter() {}

// @func 0x002543d0
bool Unk_1498438::Eval() { return true; }

// @func 0x002543e0 sym=_GLOBAL__sub_I_tu_0283.cpp
static Unk_StaticWord g_1587a80(0);
static struct Unk_Init1587a80 {
    Unk_Init1587a80() {
    }
} s_init1587a80;
Unk_SkillStateDesc g_1587a88(sub_0253ed0,"DebugAnim1",3);
Unk_SkillStateDesc g_1587aa0(sub_0253f10,"DebugAnim2",3);
Unk_SkillStateDesc g_1587ab8(sub_0253f70,"DebugAnim3",3);
