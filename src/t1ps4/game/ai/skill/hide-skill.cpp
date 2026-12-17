// t1ps4/src/game/ai/skill/hide-skill.cpp
// TU 281, 0x0251d40..0x025377b, 35 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

extern U32 g_1587a48;
static bool tracked(Unk_AiEntity* e) {
    Unk_AiFrame limit;
    limit.m_value=g_1587a48;
    return sub_020d0c0(e,-1,limit);
}
static bool coverPack(Unk_Npc* n) {
    return sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850))!=nullptr;
}
static bool playerOffMesh() {
    return GetPlayer(0) && !sub_08991b0(&at<NavPolyHandle>(GetPlayer(0),0x6b8));
}
static void startCover(Unk_Npc* n) {
    runner(n)->sub_010df00(n);
    BehaviorCover::Params params;
    auto b=new BehaviorCover(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// Vtable 0x1498058
class HideSkill : public Unk_Skill {
public:
    HideSkill();
    ~HideSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    I32 last;
    void InferTargetPosition(Unk_Npc*);
    virtual bool vf_c0();
};

// Vtable 0x1498130
class Unk_1498130 : public Unk_SkillState {
public:
    Unk_1498130(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498130() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    bool started;
    bool sub_0252fb0(Unk_Npc*);
};

// Vtable 0x1498188
class Unk_1498188 : public Unk_SkillState {
public:
    Unk_1498188(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498188() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_40() override;
    I32 start=0;
    // Slot 0x38 takes event arguments unlike the current base declaration.
    void sub_02535e0(Unk_Npc*,HideSkill*,Unk_Event*);
};

extern Unk_SkillStateDesc g_1587a50;   // Move
extern Unk_SkillStateDesc g_1587a68;   // Ambush

// @func 0x00251d40
HideSkill::HideSkill() : Unk_Skill("HideSkill")
{
    last=0;
    at<U8>(this,0x7f)&=~1;
}

// @func 0x00251d80
const char* HideSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00251db0
bool sub_0251db0(HideSkill*,Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (!e || !resolve(e,0x38)) return false;
    auto g=groupOf(n);
    if (combatByte(n,0x17)) {
        if (ticks(n)-at<I32>(n,0xfac)<1500) return false;
        if (sub_020c9f0(e,sub_020b3c0(e,-1)).m_value/300.f<3.f &&
            sub_020c9f0(e,sub_020ca10(e,-1)).m_value<600) return false;
    }
    if (combatByte(n,0x16)) {
        if (lengthFromSq(horizontalSq(e))>13.f || !tracked(e)) return true;
        if (lengthFromSq(horizontalSq(e))<8.f && tracked(e) && !coverPack(n)) return false;
        if (coverPack(n)) return true;
    }
    if ((g && g->sub_01e2480(chr(n),10)) || at<void*>(n,0x1000)) return false;
    if (combatInt(n,12)==2) return true;
    if (slot<bool>(n,0x740) || sub_00b74e0(chr(n))) return false;
    return playerOffMesh() || !g || !at<AiNpcGroup>(g,8).sub_01d66b0();
}

// @func 0x00252220
bool HideSkill::Think(Unk_Npc* n)
{
    if (!sub_0251db0(this,n)) return false;
    auto post=GetAssignedPost(chr(n),10);
    if (!sub_06dab00(&post)) return false;
    if (playerOffMesh()) return true;
    if (!threats(n)->sub_01ffc60() && combatInt(n,12)!=2 && !combatByte(n,0x16)) return false;
    return combatInt(n,12)==2 || at<U8>(sub_00c4330(),8) || combatByte(n,0x16);
}

// @func 0x002522f0
void HideSkill::OnEnter(Unk_Npc* n)
{
    at<I32>(sub_08681a0(chr(n)),0x38)=1;
    sub_00c0e20(chr(n));
    at<U8>(config(n),0)|=4;
    mode(n,2);
    auto e=sub_009c740(chr(n));
    auto& flags=at<U8>(this,0x7f);
    flags=(flags&~4)|(combatByte(n,0x17)<<2);
    at<U8>(e,0x1ff)|=4;
    InferTargetPosition(n);
    flags&=~2;
    last=now();
    if (combatInt(n,12)!=2 && sub_020d100(e)) {
        FactEntry entries[16];
        FactDictionary dict={entries,16,0};
        NpcAndNearestAlly selector(chr(n),0,0,0);
        sub_00173a0(g_1565d90,0x633e387f,&selector,&dict,nullptr);
    }
    auto pack=slot<void*>(n,0x850);
    transition(this,pack && at<U32>(pack,8)==0xac710200?g_1587a68:g_1587a50);
}

// @func 0x002525d0
void HideSkill::InferTargetPosition(Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (!e) return;
    if (!resolve(e,0x38)) {
        RECON_ASSERTF(false,"false","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/hide-skill.cpp",
                      "InferTargetPosition",0x123,"Trying to infer position of non existant target object");
        return;
    }
    auto knowledge=at<void*>(n,0xf40);
    if (!knowledge) return;
    auto pos=predicted(e);
    if (sub_021c6b0(knowledge,&pos)) return;
    Unk_AiInferredStimulus stim;
    stim.field_70.m_pRec=at<Unk_ProcessHandleRec*>(n,0x78);
    stim.field_70.m_id=at<U32>(n,0x8c);
    auto target=resolve(e,0x38);
    stim.field_10.m_pRec=target?target->m_pHandle:nullptr;
    stim.field_10.m_id=target?target->field_8c:0;
    stim.field_20=at<I32>(e,0x48);
    stim.field_58=ticks(n);
    stim.field_30=position(resolve(e,0x38));
    sub_021aeb0(knowledge,&stim);
}

// @func 0x002528a0
void sub_02528a0(HideSkill* skill) { transition(skill,g_1587a68); }

// @func 0x002528c0
void sub_02528c0(HideSkill* skill) { transition(skill,g_1587a50); }

// @func 0x002528e0
bool HideSkill::vf_30(Unk_Npc* n)
{
    auto& flags=at<U8>(this,0x7f);
    if (flags&1) return false;
    if (slot<bool>(g_156a488,0x50) && sub_00ade70(n) &&
        (combatByte(n,0x16) || combatByte(n,0x15)) && slot<void*>(n,0x718))
        slot<void>(slot<void*>(n,0x718),0x6d8,0);
    if (!sub_0251db0(this,n)) return false;
    auto list=threats(n);
    if (!combatByte(n,0x16) && !list->sub_01ffc60() && combatInt(n,12)!=2) return false;
    updateController(n);
    auto e=sub_009c740(chr(n));
    auto g=groupOf(n);
    if (((g && at<AiNpcGroup>(g,8).sub_01d66b0()) || (at<U8>(e,0x1e4)&0x78) || sub_020d100(e)) &&
        !combatByte(n,0x17)) last=now();
    if (g) {
        int elapsed=now()-last;
        float seconds=at<float>((void*)GetCombatParams(chr(n)),0x1c);
        if (elapsed>I32(seconds*300.f) && !combatByte(n,0x17) && request(g,n,10)) {
            InferTargetPosition(n);
            g->sub_01e3080(chr(n),10);
            return false;
        }
    }
    if (combatByte(n,0x17)) {
        flags|=2;
        if (now()-last>6000 && request(g,n,10)) {
            g->sub_01e3080(chr(n),10);
            return false;
        }
    }
    if (now()-last>4500 || (sub_020c9f0(e,sub_020ca10(e,-1)).m_value>1500 &&
                            inState(this,0xbe0ed300))) flags|=2;
    if (!(flags&2) && (!combatByte(n,0x17) || (at<U8>(e,0x1e4)&0x78))) InferTargetPosition(n);
    return sub_0253a80();
}

// @func 0x00252c20
void HideSkill::vf_48(Unk_Npc* n) { at<U8>(this,0x7f)|=1; }

// @func 0x00252c30
void HideSkill::OnExit(Unk_Npc* n)
{
    at<I32>(sub_08681a0(chr(n)),0x38)=0;
    sub_00c0e30(chr(n));
    at<U8>(this,0x7f)&=~1;
}

// @func 0x00252c60
void HideSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    forward(n,event);
    auto state=m_fsm.m_pState;
    if (!state) return;
    slot<void>(state,0x38,n,this,event);   // virtual call only (0x252ca4), no type test
}

// @func 0x00252cc0
void HideSkill::vf_80() {}

// @func 0x00252cd0
Unk_SkillState* sub_0252cd0(const Unk_SkillStateDesc* d,void*) { return new Unk_1498130(d); }

// @func 0x00252d10
Unk_SkillState* sub_0252d10(const Unk_SkillStateDesc* d,void*) { return new Unk_1498188(d); }

// @func 0x00252d50 sym=_ZN9HideSkillD2Ev
// @func 0x00252d70 sym=_ZN9HideSkillD0Ev
HideSkill::~HideSkill() {}

// @func 0x00252da0
U32 HideSkill::vf_70() { return 0xa0; }

// @func 0x00252db0
bool HideSkill::vf_c0() { return at<U8>(this,0x7f)&2; }

// @func 0x00252dc0 sym=_ZN11Unk_1498130D2Ev
// @func 0x00252dd0 sym=_ZN11Unk_1498130D0Ev
Unk_1498130::~Unk_1498130() {}

// @func 0x00252de0
void Unk_1498130::OnEnter()
{
    ResetSelector(chr(GetNpc()),10,true);
    started=false;
}

// @func 0x00252e10
void Unk_1498130::OnExit()
{
    auto skill=m_pOwner;   // read once: not reloaded after the calls (0x252e40)
    auto n=skill->m_pOwner;
    runner(n)->DestroyChildBehavior(n);
    sub_086a1d0(chr(n),1,-1);
    at<U8>(skill,0x7f)&=~4;
}

// @func 0x00252e50
bool Unk_1498130::Eval()
{
    auto n=GetNpc();
    Unk_AiPostRef post;
    sub_06da320(&post,sub_00c2720(n));
    sub_009c740(chr(n));
    auto here=position(n);
    if (!sub_00ba7e0(chr(n),here) || combatByte(n,0x17)) {
        at<U8>(m_pOwner,0x7f)&=~4;
        sub_086a1d0(chr(n),2,-1);
    } else sub_086a1d0(chr(n),1,-1);
    if (!sub_06dab00(&post) || !at<U8>(n,0x2a22)) started=false;
    if (!started) return sub_0252fb0(n) || !sub_00b19d0((Process*)n,18);
    if (finished(child(n))) transition(m_pOwner,g_1587a68);
    return true;
}

// @func 0x00252f80
void Unk_1498130::vf_38() {}

// @func 0x00252f90
void Unk_1498130::vf_40() {}

// @func 0x00252fa0
void Unk_1498188::vf_40() {}

// @func 0x00252fb0
bool Unk_1498130::sub_0252fb0(Unk_Npc* n)
{
    if (!sub_00c2390(chr(n),10)) return true;
    auto post=GetAssignedPost(chr(n),10);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    BehaviorMoveTo::Params params(0);
    params.m_hAp=Unk_ApHandle(sub_06da880(&post));
    params.m_pos=localPost(n,post);
    params.field_94=0;
    params.field_4c=!(at<U8>(m_pOwner,0x7f)&4);
    params.field_44=params.field_48=-1;
    params.m_lookAim=Unk_LookAimMode_1494ef8();
    moveTo(n,params);
    started=true;
    return true;
}

// @func 0x002531d0 sym=_ZN11Unk_1498188D2Ev
// @func 0x002531e0 sym=_ZN11Unk_1498188D0Ev
Unk_1498188::~Unk_1498188() {}

// @func 0x002531f0
void Unk_1498188::OnEnter()
{
    auto n=GetNpc();
    startCover(n);
    start=ticks(n);
}

// @func 0x00253270
void Unk_1498188::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00253290
bool Unk_1498188::Eval()
{
    auto s=(HideSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    if (!b || finished(b)) {
        runner(n)->DestroyChildBehavior(n);
        startCover(n);
    }
    if (sub_00b1630(n).m_value<=299) {
        if (sub_00b19d0((Process*)n,18)) return false;
        transition(s,g_1587a50);
        return true;
    }
    if (slot<bool>(n,0x750) && slot<bool>(g_156a488,0x50) && slot<void*>(n,0x718))
        slot<void>(slot<void*>(n,0x718),0x6c8);
    if (!at<U8>(n,0x2a22) && !slot<bool>(g_156a488,0x50)) {
        transition(s,g_1587a50);
        return true;
    }
    Unk_AiPostRef post;
    sub_06da320(&post,sub_00c2720(n));
    auto e=sub_009c740(chr(n));
    if (combatByte(n,0x17)) return true;
    if (sub_06dab00(&post)) {
        bool check=!(combatByte(n,0x16) && !sub_009f640(chr(n)) && sub_00c2730(chr(n)));
        if (check) check=!at<U8>(n,0x2a22) || (!s->vf_c0() && (at<U8>(e,0x1e4)&0x78));
        if (!check) {
            if (!sub_009f640(chr(n)) || ticks(n)-start<2100) return true;
            auto next=GetAssignedPost(chr(n),10);
            auto here=position(n);
            auto d=here.m-sub_06da820(&next).m;
            if (!(lengthFromSq(UnkV_Dot3(d,d)[0])>2.f && at<float>(&next,0x30)>at<float>(&post,0x30)))
                return true;
        }
    }
    auto next=GetAssignedPost(chr(n),10);
    auto here=position(n);
    sub_06d1f90(n,&here,4.f);
    if (sub_06dab00(&next)) transition(s,g_1587a50);
    return true;
}

// @func 0x002535e0
void Unk_1498188::sub_02535e0(Unk_Npc* n,HideSkill*,Unk_Event* event)
{
    if (event->m_message!=0xa6542646) return;
    auto e=sub_009c740(chr(n));
    auto flags=at<U8>(e,0x1e4);
    if (!(flags&0x78) && (flags&7)!=2 && horizontalSq(e)>16.f) answer(event,true);
}

// @func 0x00253710 sym=_GLOBAL__sub_I_hide_skill.cpp
U32 g_1587a40;
U32 g_1587a44;
U32 g_1587a48;
U32 g_1587a4c;
static struct Unk_Init1587a40 {
    Unk_Init1587a40() {
        g_1587a40 = 0;
        g_1587a44 = 150;
        g_1587a48 = 300;
        g_1587a4c = 300;
    }
} s_init1587a40;
Unk_SkillStateDesc g_1587a50(sub_0252cd0,"Move",3);
Unk_SkillStateDesc g_1587a68(sub_0252d10,"Ambush",3);
