// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 296, 0x026af40..0x026cdda, 41 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/startup.h"
#include "unk/melee-magnet.h"
Unk_05b12c0 sub_05b12c0(Unk_05afd30*,Process*);
void* sub_0bc4cb0(U32,bool);

// Q14: inline, so it is expanded into both callers as in the original.
static inline float approachDistance(Unk_Npc* n,Unk_AiEntity* e) {
    float distance=lengthFromSq(horizontalSq(e));
    auto magnet=(Unk_05afd30*)sub_00a0930(chr(n));
    if (magnet && sub_05afd30(magnet)) {
        auto result=sub_05b12c0(magnet,(Process*)n);
        if (U8(result.valid)) distance=result.distance;
    }
    return distance;
}

// Vtable 0x149a050
class MeleeSkill : public Unk_Skill {
public:
    MeleeSkill();
    ~MeleeSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* pNpc, U32 key) override;
    I32 previous;
    U8 pad[28];
    U8 flags;
    U8 tail[15];
    virtual bool vf_c0();
};

// Vtable 0x149a128
class Unk_149a128 : public Unk_SkillState {
public:
    Unk_149a128(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a128() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    bool spoken;
};

// Vtable 0x149a180
class Unk_149a180 : public Unk_SkillState {
public:
    Unk_149a180(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a180() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool started,hurry;
    bool sub_026c6f0(Unk_Npc*,bool);
};

// Vtable 0x149a1d8
class Unk_149a1d8 : public Unk_SkillState {
public:
    Unk_149a1d8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a1d8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_15881c0;   // Engage
extern Unk_SkillStateDesc g_15881d8;   // Approach
extern Unk_SkillStateDesc g_15881f0;   // Circle

// @func 0x0026af40
MeleeSkill::MeleeSkill() : Unk_Skill("MeleeSkill") { flags&=~1; }

// @func 0x0026af80
const char* MeleeSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x0026afb0
bool sub_026afb0(MeleeSkill*,Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    threats(n);
    if (!e || U32(at<I32>(e,0x48)-3)>1) return false;
    if (at<void*>(n,0x1000)) return true;
    if (slot<bool>(n,0x740) || sub_00b74e0(chr(n)) || (at<U8>(n,0x494)&2)) return false;
    float distance=approachDistance(n,e);
    if (GetPlayer(0) && !sub_08991b0(&at<NavPolyHandle>(GetPlayer(0),0x6b8)) &&
        lengthFromSq(horizontalSq(e))>2.f) return false;
    auto settings=sub_0bc4cb0(0x6765a8db,false);
    return sub_020d100(e) && distance<at<float>(settings,4);
}

// @func 0x0026b2d0
void* sub_026b2d0() { return sub_0bc4cb0(0x6765a8db,false); }

// @func 0x0026b2e0
bool MeleeSkill::vf_c0()
{
    auto n=m_pOwner;
    auto e=sub_009c740(chr(n));
    if (e && resolve(e,0x38)) {
        auto record=at<Unk_ProcessHandleRec*>(e,0x38);
        auto p=Unk_ProcessFromHandleNoCheck(record);
        if (sub_0bebb00(at<void*>(p,0x38),0xf7eda26f) &&
            !(at<U8>(Unk_ProcessFromHandleNoCheck(record),0x5f0)&4)) return false;
    }
    return at<void*>(n,0x1000)!=nullptr;
}

// @func 0x0026b450
bool MeleeSkill::Think(Unk_Npc* n)
{
    sub_009c740(chr(n));
    threats(n);
    auto& settings=at<void*>(n,0x1000);
    if (sub_026afb0(this,n)) return settings || !(at<U8>(n,0x494)&2);
    if (settings) settings=nullptr;
    return false;
}

// @func 0x0026b4c0
void MeleeSkill::OnEnter(Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (e) at<U8>(e,0x1ff)|=4;
    overlay(n,"melee-movement","in-melee");
    sub_00c0e20(chr(n));
    at<U8>(config(n),0)|=4;
    at<I32>(sub_08681a0(chr(n)),0x38)=0;
    previous=at<I32>(at<void*>(n,0xf18),0x840);
    mode(n,2);
    flags&=~1;
    auto settings=sub_026b2d0();
    float distance=approachDistance(n,e);
    if (vf_c0()) transition(this,g_15881c0);
    else if (e && (((at<U8>(e,0x1fd)&1) && distance<at<float>(settings,4)+at<float>(settings,12)) ||
             at<U8>(Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(e,0x38)),0x178)==sub_0062a70()))
        transition(this,g_15881f0);
    else transition(this,g_15881d8);
    sub_086a1d0(chr(n),1,-1);
}

// @func 0x0026b7f0
void sub_026b7f0(MeleeSkill* skill) { transition(skill,g_15881c0); }

// @func 0x0026b810
void sub_026b810(MeleeSkill* skill) { transition(skill,g_15881f0); }

// @func 0x0026b830
void sub_026b830(MeleeSkill* skill) { transition(skill,g_15881d8); }

// @func 0x0026b850
void MeleeSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x0026b860
void MeleeSkill::OnExit(Unk_Npc* n)
{
    void* modes=at<void*>(n,0xf18);
    at<U32>(modes,0x840)=previous;
    sub_00c0e30(chr(n));
    at<void*>(n,0x1000)=nullptr;
    // The overlay set is fetched before the id here (unlike overlay()) [V 0x26b89a].
    auto overlays=at<Unk_AnimOverlays*>(sub_07dcc00((NdGameObject*)n),0x48);
    overlays->sub_09ee180(sub_0108c90(slot<const char*>(n,0xa80),"melee-movement","no-change"),false);
    flags&=~1;
    if (auto g=groupOf(n)) g->sub_01e3100(chr(n),10);
}

// @func 0x0026b910
bool MeleeSkill::vf_30(Unk_Npc* n)
{
    if ((flags&1) || !sub_026afb0(this,n)) return false;
    auto e=sub_009c740(chr(n));
    if (!e) return false;
    float distance=approachDistance(n,e);
    if (slot<bool>(g_156a488,0x50) && specialTarget(e) && sub_020ec20(e)) {
        auto post=GetAssignedPost(chr(n),19);
        if (sub_06dab00(&post)) {
            sub_00b19d0((Process*)n,18);
            return false;
        }
    }
    auto settings=sub_026b2d0();
    if (!at<void*>(n,0x1000) && distance>at<float>(settings,4)+at<float>(settings,12)) return false;
    auto list=threats(n);
    auto g=groupOf(n);
    if (controlAge(n)<=299) sub_009e330(n);
    if (slot<bool>(n,0x748) && combatByte(n,0x18) && !slot<bool>(n,0x750)) {
        auto c=at<void*>(n,0x610);
        if (c) if (auto part=slot<void*>(c,0x40)) {
            slot<void>(part,0xa8,0,0,1);
            sub_01be290(at<void*>(n,0xf28),0x226d348e);
            slot<void>(part,0x90,1);
        }
    }
    if (list->sub_01ffc60() && !list->sub_0200350() && g && !at<void*>(n,0x1000) &&
        !g->sub_01e2480(chr(n),2) && !sub_024ec50(n) && lengthFromSq(horizontalSq(e))>8.f &&
        (at<U8>(e,0x1e4)&0x78)) {
        sub_00b19d0((Process*)n,18);
        return false;
    }
    return sub_0253a80();
}

// @func 0x0026be90
void MeleeSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    forward(n,event);
    if (auto state=m_fsm.m_pState) slot<void>(state,0x38,n,this,event);
}

// @func 0x0026bef0
void MeleeSkill::vf_80() {}

// @func 0x0026bf00
Unk_SkillState* sub_026bf00(const Unk_SkillStateDesc* d,void*) { return new Unk_149a128(d); }

// @func 0x0026bf40
Unk_SkillState* sub_026bf40(const Unk_SkillStateDesc* d,void*) { return new Unk_149a180(d); }

// @func 0x0026bf80
Unk_SkillState* sub_026bf80(const Unk_SkillStateDesc* d,void*) { return new Unk_149a1d8(d); }

// @func 0x0026bfc0 sym=_ZN10MeleeSkillD2Ev
// @func 0x0026bfe0 sym=_ZN10MeleeSkillD0Ev
MeleeSkill::~MeleeSkill() {}

// @func 0x0026c010
U32 MeleeSkill::vf_70() { return 0xa0; }

// @func 0x0026c020
float MeleeSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x0026c030 sym=_ZN11Unk_149a128D2Ev
// @func 0x0026c040 sym=_ZN11Unk_149a128D0Ev
Unk_149a128::~Unk_149a128() {}

// @func 0x0026c050
void Unk_149a128::OnEnter()
{
    auto n=GetNpc();
    Unk_MeleeAdvanceConfig params;
    params.m_pSettings=at<const Unk_MeleeAdvanceSettings*>(n,0x1000);
    // Q14: the target handle is gathered in a local (null by default) and stored once [V 0x26c093].
    Unk_ProcessHandle hTarget;
    hTarget.m_pRec=nullptr;
    hTarget.m_id=0;
    if (auto target=slot<void*>(n,0xb90)) {
        hTarget.m_pRec=at<Unk_ProcessHandleRec*>(target,0x78);
        hTarget.m_id=at<U32>(target,0x8c);
    }
    params.m_hTarget.m_pRec=hTarget.m_pRec;
    params.m_hTarget.m_id=hTarget.m_id;
    runner(n)->sub_010df00(n);
    auto b=CreateMeleeAdvanceBehavior(&params);
    runner(n)->ChangeChildBehavior(n,b);
    sub_086a1d0(chr(n),1,-1);
    sub_009c740(chr(n));
    spoken=false;
    overlay(n,"charge","enabled");
}

// @func 0x0026c140
void Unk_149a128::OnExit()
{
    auto n=GetNpc();
    at<void*>(n,0x1000)=nullptr;
    runner(n)->DestroyChildBehavior(n);
    overlay(n,"charge","disabled");
}

// @func 0x0026c1b0
bool Unk_149a128::Eval()
{
    auto n=GetNpc();
    if (at<void*>(n,0x1000)) {
        auto e=sub_009c740(chr(n));
        if (e && !spoken && lengthFromSq(horizontalSq(e))<7.f) {
            spoken=true;
            auto age=sub_020c9f0(e,sub_020ca10(e,-1));
            dialogue(n,age.m_value<=1499?0x9f0d63b1:0xc9a95744);
        }
        if (child(n) && !finished(child(n))) return true;
        at<void*>(n,0x1000)=nullptr;
    }
    transition(m_pOwner,g_15881f0);
    return true;
}

// @func 0x0026c3f0
void Unk_149a128::vf_38() {}

// @func 0x0026c400
void Unk_149a128::vf_40() {}

// @func 0x0026c410 sym=_ZN11Unk_149a180D2Ev
// @func 0x0026c420 sym=_ZN11Unk_149a180D0Ev
Unk_149a180::~Unk_149a180() {}

// @func 0x0026c430
void Unk_149a180::OnEnter()
{
    auto n=GetNpc();
    started=hurry=false;
    sub_026c6f0(n,true);
    sub_086a1d0(chr(n),1,-1);
}

// @func 0x0026c470
void Unk_149a180::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x0026c490
bool Unk_149a180::Eval()
{
    auto n=GetNpc();
    auto e=sub_009c740(chr(n));
    if (((MeleeSkill*)m_pOwner)->vf_c0()) transition(m_pOwner,g_15881c0);
    else {
        if (!started) return sub_026c6f0(n,true);
        if (!(at<U8>(e,0x1fd)&1)) return false;
        auto settings=sub_026b2d0();
        if ((approachDistance(n,e)<at<float>(settings,4) && sub_020d100(e)) || !child(n) || finished(child(n)))
            transition(m_pOwner,g_15881f0);
        else if (at<U8>(sub_009c740(chr(n)),0x1fd)&1) sub_026c6f0(n,true);
    }
    return true;
}

// @func 0x0026c6f0
bool Unk_149a180::sub_026c6f0(Unk_Npc* n,bool fast)
{
    auto e=sub_009c740(chr(n));
    if (!(at<U8>(e,0x1fd)&1)) return false;
    BehaviorMoveTo::Params params(0);
    params.m_pos=sub_020cc60(e);
    params.field_94=0;
    params.m_lookAim=Unk_LookAimMode_1494eb0();
    params.field_98=1;
    params.field_4c=fast?2:0;
    if (fast) hurry=true;
    params.field_44=fast?3.f:-1.f;
    params.field_48=-1.f;
    moveTo(n,params);
    started=true;
    return true;
}

// @func 0x0026c850 sym=_ZN11Unk_149a1d8D2Ev
// @func 0x0026c860 sym=_ZN11Unk_149a1d8D0Ev
Unk_149a1d8::~Unk_149a1d8() {}

// @func 0x0026c870
void Unk_149a1d8::OnEnter() { sub_086a1d0(chr(GetNpc()),1,-1); }

// @func 0x0026c890
void Unk_149a1d8::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x0026c8b0
bool Unk_149a1d8::Eval()
{
    auto n=GetNpc();
    if (((MeleeSkill*)m_pOwner)->vf_c0()) {
        transition(m_pOwner,g_15881c0);
        return true;
    }
    auto e=sub_009c740(chr(n));
    auto p=resolve(e,0x38);
    if (!e || !(at<U8>(e,0x1fd)&1)) return false;
    if (sub_020d100(e)) {
        auto settings=sub_026b2d0();
        if (!(approachDistance(n,e)>at<float>(settings,4)+at<float>(settings,12)) ||
            at<U32>(p,0x30)==0x72294e11) {
            predicted(e);
            BehaviorAvoid::Params params;
            params.m_hObjRec=p?at<Unk_ProcessHandleRec*>(p,0x78):nullptr;
            params.m_hObjId=p?at<U32>(p,0x8c):0;
            params.field_48_2=at<U32>(p,0x30)!=0x72294e11;
            params.field_48_0=true;
            params.field_40=at<float>(settings,0);
            params.field_44=at<float>(settings,8);
            params.field_a0=2;
            params.field_4c=params.field_50=-1.f;
            params.m_lookAim=Unk_LookAimMode_1494eb0();
            if (active(n,0x15a00e3f)) at<BehaviorAvoid::Params>(child(n),0xa0)=params;
            else startChild<BehaviorAvoid>(n,params);
            return true;
        }
    }
    transition(m_pOwner,g_15881d8);
    return true;
}

// @func 0x0026cd50 sym=_GLOBAL__sub_I_tu_0296.cpp
U32 g_15881b0;
U32 g_15881b4;
U32 g_15881b8;
U32 g_15881bc;
static struct Unk_Init15881b0 {
    Unk_Init15881b0() {
        g_15881b0 = 0;
        g_15881b4 = 150;
        g_15881b8 = 300;
        g_15881bc = 300;
    }
} s_init15881b0;
Unk_SkillStateDesc g_15881c0(sub_026bf00,"Engage",3);
Unk_SkillStateDesc g_15881d8(sub_026bf40,"Approach",3);
Unk_SkillStateDesc g_15881f0(sub_026bf80,"Circle",3);
