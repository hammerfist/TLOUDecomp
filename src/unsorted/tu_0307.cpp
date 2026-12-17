// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 307, 0x0276710..0x0276d47, 23 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/behavior-controller.h"
float sub_0c6f700();

// Vtable 0x149b198
class SurpriseSkill : public Unk_Skill {
public:
    SurpriseSkill();
    ~SurpriseSkill() override;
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

// Vtable 0x149b268
class Unk_149b268 : public Unk_SkillState {
public:
    Unk_149b268(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149b268() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    virtual void vf_48();
    I32 deadline=0;
    bool started;
};

extern Unk_SkillStateDesc g_1588588;   // Surprise

// @func 0x00276710
SurpriseSkill::SurpriseSkill() : Unk_Skill("SurpriseSkill") {}

// @func 0x00276740
const char* SurpriseSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00276770
bool SurpriseSkill::Think(Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    auto current=slot<void*>(n,0x850);
    if (!e || (current && at<U32>(current,8)==0xac710204)) return false;
    if (at<U32>(e,0x48)==1 || sub_0869260((Unk_NavCharacter*)n)) return false;
    return controlAge(n)>=1500 && sub_021de90(at<void*>(n,0xf40))->sub_0200760()!=-1;
}

// @func 0x00276830
void SurpriseSkill::OnEnter(Unk_Npc* n)
{
    at<U32>(at<void*>(n,0xf18),0x840)=2;
    transition(this,g_1588588);
}

// @func 0x00276860
void sub_0276860(SurpriseSkill* skill) { transition(skill,g_1588588); }

// @func 0x00276880
bool SurpriseSkill::vf_30(Unk_Npc* n) { return sub_0253a80(); }

// @func 0x00276890
void SurpriseSkill::vf_80() {}

// @func 0x002768a0
Unk_SkillState* sub_02768a0(const Unk_SkillStateDesc* d,void*) { return new Unk_149b268(d); }

// @func 0x002768e0 sym=_ZN13SurpriseSkillD2Ev
// @func 0x00276900 sym=_ZN13SurpriseSkillD0Ev
SurpriseSkill::~SurpriseSkill() {}

// @func 0x00276930
void SurpriseSkill::OnExit(Unk_Npc* n) {}

// @func 0x00276940
void SurpriseSkill::vf_48(Unk_Npc* n) {}

// @func 0x00276950
U32 SurpriseSkill::vf_70() { return 0xa0; }

// @func 0x00276960
float SurpriseSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x00276970 sym=_ZN11Unk_149b268D2Ev
// @func 0x00276980 sym=_ZN11Unk_149b268D0Ev
Unk_149b268::~Unk_149b268() {}

// @func 0x00276990
void Unk_149b268::OnEnter()
{
    auto n=GetNpc();
    sub_0869fc0(chr(n),-1.f);
    started=false;
    auto t=ticks(n);
    deadline=t+I32((0.f+sub_0c6f700()*0.5f)*300.f);   // a random value in [0, 0.5): the +0 is kept [V 0x2769d2]
}

// @func 0x002769f0
void Unk_149b268::OnExit()
{
    auto n=GetNpc();
    sub_009e330(n);
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00276a20
bool Unk_149b268::Eval()
{
    auto n=GetNpc();
    auto b=child(n);
    if (!started) {
        if (ticks(n)<=deadline) return true;
        if (!sub_009c740(chr(n))) return false;
        vf_48();
        started=true;
    }
    return b && !finished(b);
}

// @func 0x00276a90
void Unk_149b268::vf_38() {}

// @func 0x00276aa0
void Unk_149b268::vf_40() {}

// @func 0x00276ab0
void Unk_149b268::vf_48()
{
    auto n=GetNpc();
    auto e=sub_009c740(chr(n));
    BehaviorSurprise::Params params;
    params.point=sub_020b6c0(e,sub_020cc60(e));
    Unk_AiFrame limit;
    limit.m_value=300;
    params.mode=sub_020d080(e,limit);
    params.field_24=1;
    startChild<BehaviorSurprise>(n,params);
    at<AiThreatGroup>(at<void*>(n,0xf40),0x130).sub_0200390();
    unsigned mode=at<U8>(e,0x1fc)&15;
    if (mode && mode<8) {
        auto from=n?at<Unk_ProcessHandleRec*>(n,0x78):nullptr;
        U32 id=n?at<U32>(n,0x8c):0;
        auto target=resolve(e,0x38);
        Unk_BoxedValue out,args[4]={};
        sub_0a71ca0(&out,from,id,0xa289dc1c,target?target->m_pHandle:nullptr,
                    target?target->field_8c:0,args,args+1,args+2,args+3);
    }
}

// @func 0x00276d00 sym=_GLOBAL__sub_I_tu_0307.cpp
U32 g_1588578;
U32 g_158857c;
U32 g_1588580;
U32 g_1588584;
static struct Unk_Init1588578 {
    Unk_Init1588578() {
        g_1588578 = 0;
        g_158857c = 150;
        g_1588580 = 300;
        g_1588584 = 300;
    }
} s_init1588578;
Unk_SkillStateDesc g_1588588(sub_02768a0,"Surprise",3);
