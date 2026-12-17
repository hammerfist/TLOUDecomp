// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 286, 0x0256900..0x02577eb, 32 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;


// Vtable 0x1498760
class PanicSkill : public Unk_Skill {
public:
    PanicSkill();
    ~PanicSkill() override;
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
    virtual I32 vf_c0(Unk_Npc*);
};

// Vtable 0x1498838
class Unk_1498838 : public Unk_SkillState {
public:
    Unk_1498838(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498838() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    bool started;
    bool sub_02572d0();
};

// Vtable 0x1498890
class Unk_1498890 : public Unk_SkillState {
public:
    Unk_1498890(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498890() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    int start=0;
};

extern Unk_SkillStateDesc g_1587b80;   // Enter
extern Unk_SkillStateDesc g_1587b98;   // Cover

// @func 0x00256900
PanicSkill::PanicSkill() : Unk_Skill("PanicSkill") { flags&=~1; }

// @func 0x00256940
const char* PanicSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00256970
bool sub_0256970(PanicSkill*,Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (!e) return false;
    if (slot<bool>(g_156a488,0x50) && specialTarget(e)) return true;
    return specialCombat(n) || !sub_024ec50(n);
}

// @func 0x00256ae0
bool PanicSkill::Think(Unk_Npc* n)
{
    auto t=sub_021de90(at<void*>(n,0xf40));
    if (!t->sub_01ffc60() || t->sub_0200350()) return false;
    if (controlAge(n)>1499) return false;
    auto g=at<Coordinator*>(n,0xec0);
    return !g || sub_01df0c0(g,chr(n));
}

// @func 0x00256b80
I32 PanicSkill::vf_c0(Unk_Npc* n)
{
    if (!slot<bool>(g_156a488,0x50) || !n) return 1;
    if (specialCombat(n)) return 18;
    auto e=sub_009c740(chr(n));
    return e && specialTarget(e)?19:1;
}

// @func 0x00256d00
void PanicSkill::OnEnter(Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    sub_00c0d00(chr(n),"",0,"",3);
    sub_00c0e20(chr(n));
    at<U8>(config(n),0)|=4;
    auto& mode=at<I32>(at<void*>(n,0xf18),0x840);
    previous=mode;
    mode=2;
    if (e) at<U8>(e,0x1ff)|=4;
    flags&=~1;
    auto current=slot<void*>(n,0x850);
    Unk_AiPostRef post;
    sub_06da320(&post,sub_00c2720(n));
    if (vf_c0(n)==19) {
        NpcAndNearestAlly selector(0,chr(n),false,0,0);
        sub_00173a0(g_1565d90,0x9acfb86b,&selector,nullptr,nullptr);
    }
    bool inCover=current && at<U32>(current,8)==0xac710200 &&
        at<U8>(n,0x2a18+vf_c0(n)) && sub_06daae0(&post)==current;
    transition(this,inCover?g_1587b98:g_1587b80);
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) {
        sub_0869fc0(chr(n),-1.f);
        sub_086a1d0(chr(n),1,-1);
    }
}

// @func 0x00256ed0
void sub_0256ed0(PanicSkill* skill) { transition(skill,g_1587b98); }

// @func 0x00256ef0
void sub_0256ef0(PanicSkill* skill) { transition(skill,g_1587b80); }

// @func 0x00256f10
void PanicSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00256f20
void PanicSkill::OnExit(Unk_Npc* n)
{
    // Q14: the slot is formed before the value is read (controller load first).
    I32& slot=at<I32>(at<void*>(n,0xf18),0x840);
    slot=previous;
    sub_00c0e30(chr(n));
    flags&=~1;
}

// @func 0x00256f60
bool PanicSkill::vf_30(Unk_Npc* n)
{
    if (!sub_0256970(this,n) || (flags&1) || sub_021de90(at<void*>(n,0xf40))->sub_0200350())
        return false;
    if (controlAge(n)<=299) sub_009e330(n);
    float params[]={-45,20,85,45,-15};
    slot<void>(n,0x778,params);
    return sub_0253a80();
}

// @func 0x00257020
void PanicSkill::vf_80() {}

// @func 0x00257030
Unk_SkillState* sub_0257030(const Unk_SkillStateDesc* d,void*) { return new Unk_1498838(d); }

// @func 0x00257070
Unk_SkillState* sub_0257070(const Unk_SkillStateDesc* d,void*) { return new Unk_1498890(d); }

// @func 0x002570b0 sym=_ZN10PanicSkillD2Ev
// @func 0x002570d0 sym=_ZN10PanicSkillD0Ev
PanicSkill::~PanicSkill() {}

// @func 0x00257100
U32 PanicSkill::vf_70() { return 0xa0; }

// @func 0x00257110
float PanicSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x00257120 sym=_ZN11Unk_1498838D2Ev
// @func 0x00257130 sym=_ZN11Unk_1498838D0Ev
Unk_1498838::~Unk_1498838() {}

// @func 0x00257140
void Unk_1498838::OnEnter() { started=false; }

// @func 0x00257150
void Unk_1498838::OnExit()
{
    auto n=GetNpc();
    sub_086a1d0(chr(n),1,-1);
    sub_021ef50(at<void*>(n,0xf40));
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x002571a0
bool Unk_1498838::Eval()
{
    if (!started) return sub_02572d0();
    auto n=GetNpc();
    if (finished(child(n))) transition(m_pOwner,g_1587b98);
    else if (!sub_00c2730(chr(n))) {
        if (slot<bool>(n,0x740)) {
            auto group=at<Coordinator*>(n,0xec0);
            if (assignRole7(n,group,sub_009c740(chr(n)))) return false;
        }
        started=false;
    }
    return true;
}

// @func 0x002572b0
void Unk_1498838::vf_38() {}

// @func 0x002572c0
void Unk_1498838::vf_40() {}

// @func 0x002572d0
bool Unk_1498838::sub_02572d0()
{
    auto n=GetNpc();
    auto s=(PanicSkill*)m_pOwner;
    if (!sub_00c2390(chr(n),s->vf_c0(n))) return true;
    auto post=GetAssignedPost(chr(n),s->vf_c0(n));
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    BehaviorMoveTo::Params params(0);
    params.m_hAp=Unk_ApHandle(sub_06da880(&post));
    params.field_94=0;
    params.field_4c=2;
    params.m_lookAim=Unk_LookAimMode_1494f88();
    params.field_44=params.field_48=-1;
    moveTo(n,params);
    started=true;
    sub_00c25d0(n);
    return true;
}

// @func 0x00257470 sym=_ZN11Unk_1498890D2Ev
// @func 0x00257480 sym=_ZN11Unk_1498890D0Ev
Unk_1498890::~Unk_1498890() {}

// @func 0x00257490
void Unk_1498890::OnEnter()
{
    auto n=GetNpc();
    Unk_BoxedValue id={at<U32>(n,0xa8),0,3},nil={};
    sub_0777390(&g_1642b90,0xcd34300f,&id,&nil,&nil,&nil);
    start=ticks(n);
    BehaviorCover::Params params;
    runner(n)->sub_010df00(n);
    auto b=new BehaviorCover(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00257570
void Unk_1498890::OnExit()
{
    auto n=GetNpc();
    auto b=child(n);
    if (b && !finished(b)) {
        Unk_BoxedValue nil={};
        sub_010e330(b,(Unk_BehaviorRunner*)n,0x693a259d,&nil,&nil,&nil,&nil);
    }
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00257620
bool Unk_1498890::Eval()
{
    auto s=(PanicSkill*)m_pOwner;
    auto n=GetNpc();
    auto e=sub_009c740(chr(n));
    if (!sub_00c2730(chr(n)) && sub_00c2390(chr(n),s->vf_c0(n))) {
        if (assignRole7(n,at<Coordinator*>(n,0xec0),e)) return false;
        transition(s,g_1587b80);
        return true;
    }
    if (!sub_00ba380(chr(n))) {
        auto knowledge=at<void*>(n,0xf40);
        auto pos=sub_020b6c0(e,sub_020cc60(e));
        if (!sub_021c6b0(knowledge,&pos) && ticks(n)-start>1500) return false;
    }
    auto b=child(n);
    return b && !finished(b);
}

// @func 0x00257780 sym=_GLOBAL__sub_I_tu_0286.cpp
U32 g_1587b70;
U32 g_1587b74;
U32 g_1587b78;
U32 g_1587b7c;
static struct Unk_Init1587b70 {
    Unk_Init1587b70() {
        g_1587b70 = 0;
        g_1587b74 = 150;
        g_1587b78 = 300;
        g_1587b7c = 300;
    }
} s_init1587b70;
Unk_SkillStateDesc g_1587b80(sub_0257030,"Enter",3);
Unk_SkillStateDesc g_1587b98(sub_0257070,"Cover",3);
