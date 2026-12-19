// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 279, 0x0250630..0x0250c0d, 25 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/static-init.h"
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/game-weapon.h"

// Vtable 0x1497d08
class InfectedOnFireSkill : public Unk_Skill {
public:
    InfectedOnFireSkill();
    ~InfectedOnFireSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    bool vf_58() override;
    const char* GetStateName() override;
    void vf_80() override;
    I32 vf_b8(void* a,void* b,void* c,void* d) override;
};

// Vtable 0x1497dd8
class Unk_1497dd8 : public Unk_SkillState {
public:
    Unk_1497dd8(const Unk_SkillStateDesc* d) { m_pDesc = d; }   // descriptor stored after the vptr [V]
    ~Unk_1497dd8() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1497e20
class Unk_1497e20 : public Unk_SkillState {
public:
    Unk_1497e20(const Unk_SkillStateDesc* d) { m_pDesc = d; }   // descriptor stored after the vptr [V]
    ~Unk_1497e20() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

extern Unk_SkillStateDesc g_15879a0;   // OnFire
extern Unk_SkillStateDesc g_15879b8;   // Exit

// @func 0x00250630
InfectedOnFireSkill::InfectedOnFireSkill() : Unk_Skill("InfectedOnFireSkill") { at<U8>(this,0x7f)&=~1; }

// @func 0x00250660
bool InfectedOnFireSkill::Think(Unk_Npc* n) { return sub_0135870(n); }

// @func 0x00250670
void InfectedOnFireSkill::OnEnter(Unk_Npc* n)
{
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) sub_086a250((Unk_NavCharacter*)n,1,-1);
    at<U32>(at<void*>(n,0xf18),0x840)=2;
    at<U8>(config(n),0)|=4;
    slot<void>(n,0xe98,0);
    at<U8>(this,0x7f)&=~1;
    transition(this,g_15879a0);
}

// @func 0x00250730
void sub_0250730(InfectedOnFireSkill* skill) { transition(skill,g_15879a0); }

// @func 0x00250750
bool InfectedOnFireSkill::vf_30(Unk_Npc* n)
{
    if (at<U8>(this,0x7f)&1) {
        auto st=m_fsm.m_pState;
        if (!st || at<U32>((void*)st->field_10,0x10)!=0xe5fee850)
            transition(this,g_15879b8);
    }
    return sub_0253a80();
}

// @func 0x002507a0
void sub_02507a0(InfectedOnFireSkill* skill) { transition(skill,g_15879b8); }

// @func 0x002507c0
void InfectedOnFireSkill::vf_48(Unk_Npc* n) { at<U8>(this,0x7f)|=1; }

// @func 0x002507d0
void InfectedOnFireSkill::OnExit(Unk_Npc* n) {}

// @func 0x002507e0
I32 InfectedOnFireSkill::vf_b8(void* a,void* b,void* c,void* d) { return -1; }

// @func 0x002507f0
const char* InfectedOnFireSkill::GetStateName() { return stateName(this,"<no-state>"); }

// @func 0x00250820
void InfectedOnFireSkill::vf_80() {}

// @func 0x00250830
Unk_SkillState* sub_0250830(const Unk_SkillStateDesc* d,void*) { return new Unk_1497dd8(d); }

// @func 0x00250870
Unk_SkillState* sub_0250870(const Unk_SkillStateDesc* d,void*) { return new Unk_1497e20(d); }

// @func 0x002508b0 sym=_ZN19InfectedOnFireSkillD2Ev
// @func 0x002508d0 sym=_ZN19InfectedOnFireSkillD0Ev
InfectedOnFireSkill::~InfectedOnFireSkill() {}

// @func 0x00250900
bool InfectedOnFireSkill::vf_58() { return 0; }

// @func 0x00250910 sym=_ZN11Unk_1497dd8D2Ev
// @func 0x00250920 sym=_ZN11Unk_1497dd8D0Ev
Unk_1497dd8::~Unk_1497dd8() {}

// @func 0x00250930
void Unk_1497dd8::OnEnter() {}

// @func 0x00250940
bool Unk_1497dd8::Eval()
{
    Unk_Skill* owner=m_pOwner;   // read once; the final call goes through this copy [V 0x25094b]
    auto n=owner->m_pOwner;
    auto controls=at<void*>(at<void*>(n,0x610),8);
    int elapsed=ticks(n)-field_18;
    auto c=at<void*>(controls,0xa0);
    int limit=int(at<float>((void*)sub_0133640(chr(n)),0xfc)*300.f);
    if (elapsed>=limit || (!slot<bool>(c,0x60) && !slot<bool>(c,0xc0,0)))
        owner->vf_48(n);
    return true;
}

// @func 0x002509d0 sym=_ZN11Unk_1497e20D2Ev
// @func 0x002509e0 sym=_ZN11Unk_1497e20D0Ev
Unk_1497e20::~Unk_1497e20() {}

// @func 0x002509f0
void Unk_1497e20::OnEnter()
{
    auto n=GetNpc();
    auto amount=at<U32>((void*)sub_0133640(chr(n)),0xf4);
    if (amount) {
        auto sphere=sub_07dcbe0((NdGameObject*)n);
        BoundFrame frame(at<BoundFrame>(n,0xd0));
        frame.sub_0a7c000(sphere);
        alignas(16) U8 storage[sizeof(Unk_BlastAttack)];
        auto msg=(Unk_BlastAttack*)storage;
        sub_003c350((Unk_NetAttack*)msg,2);
        msg->m_vptr=(void*)(g_147a168+2);
        msg->m_87c=0;
        msg->m_880.m=_mm_setzero_ps();
        sub_0a7b8e0(&msg->m_frame);
        msg->m_8f0=1;
        msg->m_8f4=0;
        msg->m_radius=1;
        msg->m_8fc=-1;
        msg->m_900=0;
        msg->m_87c=0x5154ca0f;
        msg->m_frame=frame;
        msg->m_damage=amount;
        msg->m_8f4=amount>=slot<U32>(at<void*>(n,0x3e8),0xb0)?4:2;
        msg->m_radius=sphere.m[3];
        msg->m_weaponId=at<U32>(n,0x44f0);
        msg->m_hAttacker=at<Unk_ProcessHandle>(n,0x44e0);
        auto p=(Process*)n;
        sub_003c800((Unk_NetAttack*)msg,p?p->m_pHandle:nullptr,p?p->field_8c:0);
        sub_003c7e0((Unk_NetAttack*)msg);
    }
    sub_0137210(n);
}

// @func 0x00250bb0
bool Unk_1497e20::Eval() { return 0; }

// @func 0x00250bc0 sym=_GLOBAL__sub_I_tu_0279.cpp
static Unk_StaticWord g_1587998(0);
static struct Unk_Init1587998 {
    Unk_Init1587998() {
    }
} s_init1587998;
Unk_SkillStateDesc g_15879a0(sub_0250830,"OnFire",3);
Unk_SkillStateDesc g_15879b8(sub_0250870,"Exit",3);
