// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 273, 0x0246d30..0x0249d58, 59 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/behavior-controller.h"
#include "unk/facts.h"
#include "unk/bound-frame.h"
// Same private declaration as TU 142.
class BehaviorInvestigate : public Behavior
{
public:
    struct Params {
        Params();
        U32 m_typeId;
    };
    explicit BehaviorInvestigate(const void* raw);
    ~BehaviorInvestigate() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    Params params;
    AnimAction action;
    bool done;
};


Locator sub_00a4850(Unk_Npc*);
bool sub_00a48e0(Unk_Npc*);
void sub_00a4900(Unk_Npc*);
void sub_00b26d0(Unk_Npc*);
void sub_00b2940(Unk_Npc*);
void sub_00959d0(void*,Process*);
void* sub_0bc4cb0(U32,bool);
void sub_021e240(void*);
void sub_021eef0(void*,AiThreatGroup*);
void sub_021e600(void*,AiThreatGroup*);
void GetCurrentVisibleDeadBodiesGroup(void*,AiThreatGroup*,I32,Unk_AiFrame,float);
void sub_01de620(Coordinator*,Unk_AiEntity*);
void sub_01e0810(Coordinator*,Unk_AiEntity*);
U32 sub_020b920(const Unk_AiEntity*);
Unk_Vec4 sub_0874130(Character*,Unk_NavMesh*,Unk_NavPoly*,const Unk_Vec4*,float);
Unk_AiEntity* sub_0246f60(Unk_Skill*,Unk_Npc*);
void sub_0248de0(U32,Unk_Npc*,Unk_AiEntity*);
extern Unk_TypeRecord g_160f460,g_160fad0;
struct NpcSearchParams {
    float radius=5;
    bool field_04=false;
    I32 field_08=-1,mode=-1;
    bool option=false;
    float duration=-1;
};
bool sub_00d10e0(Unk_NpcManager*,Character*,U32,Process*,const Unk_Vec4*,I32,bool,const void*);

// First 0x170 bytes of Unk_NpcScriptCommand, before active flags and action.
struct CommandData {
    BoundFrame target;
    U8 settings[0xa0];
    BoundFrame secondary;
    float distance=0;
    I32 time=0;
    CommandData() {
        memset(settings,0,12);
        memset(settings+0x10,0,16);
        at<float>(settings,0x20)=5.f;
        memset(settings+0x24,0,16);
        memset(settings+0x3c,0,8);
        sub_00959d0(settings+0x48,nullptr);
        memset(settings+0x60,0,0x1c);
        settings[0x7c]&=0xa0;
        at<U32>(settings,0x80)=0;
        memset(settings+0x88,0,12);
    }
};
static_assert(sizeof(CommandData)==0x170,"saved command");
static void copyCommand(void* dst,void* src) {
    at<BoundFrame>(dst,0)=at<BoundFrame>(src,0);
    auto copy=[&](int offset,int size) { memcpy((char*)dst+offset,(char*)src+offset,size); };
    copy(0x60,0x48);
    copy(0xb0,0xc);
    copy(0xc0,0x1d);
    copy(0xe0,4);
    copy(0xe8,12);
    at<BoundFrame>(dst,0x100)=at<BoundFrame>(src,0x100);
    copy(0x160,8);
}
static bool alerted(Unk_Npc* n) {
    auto context=at<void*>(n,0xeb8);
    return context && (at<U8>(context,0x6ce8)&1);
}
static void sendInvestigation(Unk_Npc* n,U32 id) {
    Unk_BoxedValue actor={at<U32>(n,0xa8),0,3},empty={};
    sub_0777390(&g_1642b90,id,&actor,&empty,&empty,&empty);
}
static void markInvestigated(Unk_Skill* s,Unk_Npc* n) {
    auto e=sub_0246f60(s,n);
    if (!e || !groupOf(n)) return;
    at<U8>(e,0x1ff)|=8;
    at<I32>(at<void*>(n,0xf48),0x24)=0;
}
static bool hasType(Unk_AiEntity* e,Unk_TypeRecord* record) {
    if (!resolve(e,0x38)) return false;
    auto p=Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(e,0x38));
    return Unk_TypeRecordIsA(p->field_38,record);
}
static void investigatePost(Unk_Npc* n,const Unk_AiPostRef& post,const Unk_Vec4& point) {
    BehaviorMoveTo::Params params(0);
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    params.m_pos=UnkQ_InvRotate(parent->m_rot.m,point.m-parent->m_pos.m);
    params.field_94=2;
    params.field_4c=1;
    params.m_lookAim=Unk_LookAimMode_1494f88();
    params.field_9c=1.f;
    params.field_44=slot<bool>(n,0xc48)?3.f:7.f;
    params.field_48=-1.f;
    moveTo(n,params);
    assignPost(n,post);
}

// Vtable 0x14972c0
class InvestigateSkill : public Unk_Skill {
public:
    InvestigateSkill();
    ~InvestigateSkill() override;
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
    I32 start;
    Unk_Vec4 origin;
    I32 oldMode,oldIndex,saved;
    CommandData backup;
    Unk_SsAction action;
    bool expired(Unk_Npc*);
    void updateMode(Unk_Npc* n) {
        if (expired(n)) mode(n,2);
        U32 level=sub_0649970();
        if (level>4 || level==3) sub_086a1d0(chr(n),1,-1);
        else sub_086a1d0(chr(n),4,-1);
    }
};

// Vtable 0x1497390
class Unk_1497390 : public Unk_SkillState {
public:
    Unk_1497390(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497390() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    I32 start=0;
    void face(Unk_Npc*,Unk_Skill*,const Unk_Vec4&);
};

// Vtable 0x14973e8
class Unk_14973e8 : public Unk_SkillState {
public:
    Unk_14973e8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14973e8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool moving;
    I32 retries;
    bool checked;
    bool startMove();
};

// Vtable 0x1497438
class Unk_1497438 : public Unk_SkillState {
public:
    Unk_1497438(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497438() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool moving;
    bool startMove();
};

// Vtable 0x1497488
class Unk_1497488 : public Unk_SkillState {
public:
    Unk_1497488(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497488() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool started;
    I32 start=0;
    Unk_Vec4 point;
    bool tryStart();
};

// Vtable 0x14974d8
class Unk_14974d8 : public Unk_SkillState {
public:
    Unk_14974d8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14974d8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void returnTo(Unk_Npc*,Unk_Skill*,const Unk_Vec4&);
};

extern Unk_SkillStateDesc g_15877d8;   // LookToDistraction
extern Unk_SkillStateDesc g_15877f0;   // UncoverDistraction
extern Unk_SkillStateDesc g_1587808;   // UncoverMissingFriend
extern Unk_SkillStateDesc g_1587820;   // Surprise
extern Unk_SkillStateDesc g_1587838;   // GiveUpAndReturn

// @func 0x00246d30
InvestigateSkill::InvestigateSkill() : Unk_Skill("InvestigateSkill")
{
    start=0;
    oldIndex=0;
    sub_076e9c0(&action);
    at<U8>(this,0x7f)&=~1;
    saved=0;
}

// @func 0x00246e60
const char* InvestigateSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00246e90
bool InvestigateSkill::expired(Unk_Npc* n)
{
    auto settings=sub_0bc4cb0(0x5bfca00e,false);
    return ticks(n)-start>I32(at<float>(settings,0x30)*300.f);
}

// @func 0x00246ee0
bool sub_0246ee0(InvestigateSkill* s,Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (sub_00a48e0(n)) return true;
    if (e && at<I32>(e,0x48)!=1 && sub_020d100(e)) return false;
    auto candidate=sub_0246f60(s,n);
    if (candidate && groupOf(n) && (at<U8>(candidate,0x1fd)&1) && combatByte(n,0x20)) return true;
    return false;
}

// @func 0x00246f60
Unk_AiEntity* sub_0246f60(Unk_Skill*,Unk_Npc* n)
{
    AiThreatGroup group;
    group.sub_01ffa00();
    sub_021eef0(at<void*>(n,0xf40),&group);
    if (group.sub_01ffbd0()>0 && sub_0649970()!=3) return group.sub_01ffb10();
    AiThreatGroup secondary;
    secondary.sub_01ffa00();
    sub_021e600(at<void*>(n,0xf40),&secondary);
    if (sub_0649970()!=3 && sub_0649970()!=4 &&
        (!secondary.sub_01ffbd0() || sub_00a48e0(n))) {
        Unk_AiFrame time;
        time.m_value=300;
        GetCurrentVisibleDeadBodiesGroup(at<void*>(n,0xf40),&secondary,0,time,15.f);
        if (!secondary.sub_01ffbd0()) {
            if (!sub_009c740(chr(n)) || !(at<U8>(sub_009c740(chr(n)),0x1fd)&1) ||
                at<I32>(sub_009c740(chr(n)),0x48)!=9) return nullptr;
            return sub_009c740(chr(n));
        }
    }
    return secondary.sub_01ffb10();
}

// @func 0x002470a0
bool InvestigateSkill::Think(Unk_Npc* n)
{
    if (!g_1645f10.sub_07ce550(at<U8>(n,0x178),sub_0062a50())) return false;
    if (!sub_0246f60(this,n) && !sub_00a48e0(n)) return false;
    auto e=sub_009c740(chr(n));
    if (e && groupOf(n) && sub_01ded80(groupOf(n),at<Unk_ProcessHandle>(e,0x38)).m_value<600) return false;
    return sub_0246ee0(this,n);
}

// @func 0x002471a0
void InvestigateSkill::OnEnter(Unk_Npc* n)
{
    auto e=sub_0246f60(this,n);
    sub_00c0e20(chr(n));
    if (auto g=groupOf(n)) sub_01de620(g,e);
    if (auto ctrl=slot<void*>(at<void*>(n,0x610),0x40)) slot<void>(ctrl,0x110);
    auto target=sub_009c740(chr(n));
    if (e && (!target || !(at<U32>(target,0x1fc)&0x4000)) &&
        sub_020c9f0(e,at<Unk_AiFrame>(e,0x78)).m_value<150 &&
        lengthFromSq(horizontalSq(e))<4.f && U32(sub_0649970())<=2) {
        dialogue(n,0x4ab7c900);
        if (auto context=at<void*>(n,0xeb8)) sub_01d90c0(context);
    }
    auto& flags=at<U8>(this,0x7f);
    flags=alerted(n)?flags|8:flags&~8;
    flags=sub_0649970()==3?flags|16:flags&~16;
    transition(this,sub_00a48e0(n)?g_1587808:g_1587820);
    oldMode=at<I32>(at<void*>(n,0xf18),0x840);
    oldIndex=sub_086a2e0((Unk_NavCharacter*)n);
    if (saved==1 || saved==2) {
        auto cmd=Unk_NpcScriptCmd(chr(n));
        memcpy(&action,cmd->m_action,sizeof action);
        copyCommand(&backup,cmd);
        sub_076e9f0((Unk_SsAction*)cmd->m_action);
    }
    origin=position(n);
}

// @func 0x002475f0
void sub_02475f0(InvestigateSkill* skill) { transition(skill,g_1587808); }

// @func 0x00247610
void sub_0247610(InvestigateSkill* skill) { transition(skill,g_1587820); }

// @func 0x00247630
void InvestigateSkill::vf_48(Unk_Npc* n) { at<U8>(this,0x7f)|=1; }

// @func 0x00247640
void InvestigateSkill::vf_50(Unk_Npc* n,Unk_Event* event) {}

// @func 0x00247650
void InvestigateSkill::OnExit(Unk_Npc* n)
{
    resetView(n);
    sub_00a4900(n);
    at<U8>(this,0x7f)&=~1;
    if (auto g=groupOf(n)) {
        g->sub_01e3170(chr(n),3);
        g->sub_01e3170(chr(n),4);
        sub_01de620(g,nullptr);
        auto e=sub_0246f60(this,n);
        if (e && U32(at<I32>(e,0x48))<=9 && (0x206&(1<<at<I32>(e,0x48)))) {
            if (auto k=at<void*>(n,0xf40)) sub_021b5b0(k,e);
            sub_01e0810(g,e);
        }
    }
    sub_00c0e30(chr(n));
    if (saved==1 || saved==2) {
        auto cmd=Unk_NpcScriptCmd(chr(n));
        copyCommand(cmd,&backup);
        cmd->m_active=at<U32>(&backup,0x70)!=0;
        memcpy(cmd->m_action,&action,sizeof action);
        CommandData clean;
        copyCommand(&backup,&clean);
        sub_076e9f0(&action);
        saved=0;
    }
}

// @func 0x00247b20
bool InvestigateSkill::vf_30(Unk_Npc* n)
{
    at<I32>(n,0xf9c)=ticks(n);
    auto st=m_fsm.m_pState;
    if ((!st || at<U32>((void*)st->field_10,0x10)!=0x78c9079) && !sub_0246ee0(this,n)) return false;
    auto group=threats(n);
    for (I32 i=0;i<group->sub_01ffbd0();++i)
        if (auto e=group->GetThreat(i)) if (sub_020d100(e)) return false;
    auto flags=at<U8>(this,0x7f);
    if ((flags&1) || (!(flags&16) && sub_0649970()==3) || !sub_0253a80()) return false;
    m_fsm.sub_0c02960();
    return true;
}

// @func 0x00247c80
void InvestigateSkill::vf_80() {}

// @func 0x00247c90
Unk_SkillState* sub_0247c90(const Unk_SkillStateDesc* d,void*) { return new Unk_1497390(d); }

// @func 0x00247cd0
void sub_0247cd0(InvestigateSkill* skill) { transition(skill,g_15877d8); }

// @func 0x00247cf0
Unk_SkillState* sub_0247cf0(const Unk_SkillStateDesc* d,void*) { return new Unk_14973e8(d); }

// @func 0x00247d30
void sub_0247d30(InvestigateSkill* skill) { transition(skill,g_15877f0); }

// @func 0x00247d50
Unk_SkillState* sub_0247d50(const Unk_SkillStateDesc* d,void*) { return new Unk_1497438(d); }

// @func 0x00247d90
Unk_SkillState* sub_0247d90(const Unk_SkillStateDesc* d,void*) { return new Unk_1497488(d); }

// @func 0x00247dd0
Unk_SkillState* sub_0247dd0(const Unk_SkillStateDesc* d,void*) { return new Unk_14974d8(d); }

// @func 0x00247e10
void sub_0247e10(InvestigateSkill* skill) { transition(skill,g_1587838); }

// @func 0x00247e30 sym=_ZN16InvestigateSkillD2Ev
// @func 0x00247e50 sym=_ZN16InvestigateSkillD0Ev
InvestigateSkill::~InvestigateSkill() {}

// @func 0x00247e80
U32 InvestigateSkill::vf_70() { return 0xa0; }

// @func 0x00247e90
float InvestigateSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x00247ea0 sym=_ZN11Unk_1497390D2Ev
// @func 0x00247eb0 sym=_ZN11Unk_1497390D0Ev
Unk_1497390::~Unk_1497390() {}

// @func 0x00247ec0
void Unk_1497390::OnEnter()
{
    auto n=GetNpc();
    auto e=sub_0246f60(m_pOwner,n);
    start=ticks(n);
    sub_00b26d0(n);
    if (e) face(n,m_pOwner,predicted(e));
}

// @func 0x00247f50
void Unk_1497390::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00247f70
bool Unk_1497390::Eval()
{
    auto n=GetNpc();
    auto s=(InvestigateSkill*)m_pOwner;
    if (s->expired(n)) mode(n,2);
    if (!sub_0246f60(s,n)) return false;
    auto g=groupOf(n);
    if (sub_00a48e0(n)) transition(s,g_1587808);
    else if (ticks(n)-start>600 && (!g || !g->sub_01e31f0(3))) return false;
    return true;
}

// @func 0x00248040
void Unk_1497390::vf_38() {}

// @func 0x00248050
void Unk_1497390::face(Unk_Npc* n,Unk_Skill*,const Unk_Vec4& point)
{
    runner(n)->sub_010df00(n);
    BehaviorTurnToFace::Params params;
    params.field_04=1;
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    params.field_10=UnkQ_InvRotate(parent->m_rot.m,point.m-parent->m_pos.m);
    auto b=new BehaviorTurnToFace(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00248130 sym=_ZN11Unk_14973e8D2Ev
// @func 0x00248140 sym=_ZN11Unk_14973e8D0Ev
Unk_14973e8::~Unk_14973e8() {}

// @func 0x00248150
void Unk_14973e8::OnEnter()
{
    auto n=GetNpc();
    moving=false;
    retries=2;
    runner(n)->DestroyChildBehavior(n);
    at<I32>(sub_08681a0(chr(n)),0x38)=1;
    sub_00b26d0(n);
    sendInvestigation(n,0xf2a784f8);
    markInvestigated(m_pOwner,n);
    checked=false;
}

// @func 0x00248240
void Unk_14973e8::OnExit()
{
    auto n=GetNpc();
    if (n) {
        if (combatByte(n,0x17)) dialogue(n,0x26f57778);
        sendInvestigation(n,0xe6b3da47);
        sub_021e240(at<void*>(n,0xf40));
    }
    runner(n)->DestroyChildBehavior(n);
    at<I32>(sub_08681a0(chr(n)),0x38)=0;
}

// @func 0x00248330
bool Unk_14973e8::Eval()
{
    auto s=(InvestigateSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    s->updateMode(n);
    auto e=sub_0246f60(s,n);
    bool failed=false;
    if (!moving) {
        if (retries) {
            ResetSelector(chr(n),6,true);
            --retries;
            return true;
        }
        if (startMove()) return true;
        failed=true;
    } else if (e && !checked) {
        auto next=GetAssignedPost(chr(n),6);
        Unk_AiPostRef prev;
        sub_06da320(&prev,sub_00c2720(n));
        auto d=sub_06da820(&next).m-position(n).m;
        float distance=lengthFromSq(UnkV_Dot3(d,d)[0]);
        d=sub_06da820(&prev).m-position(n).m;
        if (lengthFromSq(UnkV_Dot3(d,d)[0])>distance && !sub_06dad20(sub_00c2720(n),&next))
            failed=!startMove();
    }
    AiThreatGroup list;
    list.sub_01ffa00();
    sub_021e600(at<void*>(n,0xf40),&list);
    if (list.sub_01ffbd0()>=2 && U32(sub_0649970())<=2 && !alerted(n)) {
        if (auto context=at<void*>(n,0xeb8)) sub_01d90c0(context);
        transition(s,g_1587820);
    }
    if (b && !failed && !finished(b)) return true;
    if (!checked) {
        checked=true;
        runner(n)->sub_010df00(n);
        BehaviorInvestigate::Params params;
        auto next=new BehaviorInvestigate(&params);
        runner(n)->ChangeChildBehavior(n,next);
        return true;
    }
    if (e && (at<I32>(e,0x48)==9 || hasType(e,&g_160f460))) {
        auto point=predicted(e);
        if (at<I32>(e,0x48)==9) sub_0248de0(0x92536637,n,e);
        NpcSearchParams params;
        params.field_04=true;
        params.field_08=0;
        {
            Unk_NpcManagerAccessB access;
            sub_00d10e0(access.m_pMgr,chr(n),0,(Process*)GetPlayer(0),&point,0,0,&params);
        }
        if (U32(sub_0649970())<=2)
            if (auto context=at<void*>(n,0xeb8)) sub_01d90c0(context);
    }
    if (slot<bool>(n,0xc48)) return false;
    if (alerted(n)) {
        sub_00b2940(n);
        return false;
    }
    transition(s,g_1587838);
    return true;
}

// @func 0x002489b0
bool Unk_14973e8::startMove()
{
    auto n=GetNpc();
    if (!sub_00c2390(chr(n),6)) return true;
    auto e=sub_0246f60(m_pOwner,n);
    auto post=GetAssignedPost(chr(n),6);
    if (!sub_06dab00(&post)) return false;
    auto point=sub_06da820(&post);
    if (e && hasType(e,&g_160fad0)) {
        point=position(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(e,0x38)));
        Unk_FindNavMeshParams q;
        q.m_pos=point;
        q.m_radius=.5f;
        q.m_yThreshold=2.5f;
        q.m_bindSpawnerId=0;
        q.field_1c=0;
        q.m_pMesh=nullptr;
        q.m_pPoly=nullptr;
        sub_089a6e0(g_1520860,&q);
        if (q.m_pMesh) point=sub_0874130(chr(n),q.m_pMesh,q.m_pPoly,&point,.5f);
    }
    investigatePost(n,post,point);
    moving=true;
    return true;
}

// @func 0x00248de0
void sub_0248de0(U32 id,Unk_Npc* n,Unk_AiEntity* e)
{
    FactEntry entries[16];
    FactDictionary facts={entries,16,0};
    Unk_BoxedValue value={sub_020b920(e),0,3};
    FactEntry entry(0xc6fe7863,value);
    sub_0007480(&facts,&entry);
    NpcAndNearestAlly selector(chr(n),0,0,0);
    sub_00173a0(g_1565d90,id,&selector,&facts,nullptr);
}

// @func 0x00248fe0 sym=_ZN11Unk_1497438D2Ev
// @func 0x00248ff0 sym=_ZN11Unk_1497438D0Ev
Unk_1497438::~Unk_1497438() {}

// @func 0x00249000
void Unk_1497438::OnEnter()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    moving=false;
    dialogue(n,0x47ba1c09);
    markInvestigated(m_pOwner,n);
}

// @func 0x002490a0
void Unk_1497438::OnExit()
{
    auto n=GetNpc();
    if (n) sub_021e240(at<void*>(n,0xf40));
    sub_00a4900(n);
    runner(n)->DestroyChildBehavior(n);
    at<I32>(sub_08681a0(chr(n)),0x38)=0;
}

// @func 0x002490f0
bool Unk_1497438::Eval()
{
    auto n=GetNpc();
    ((InvestigateSkill*)m_pOwner)->updateMode(n);
    if (!moving) {
        if (!startMove()) return true;
        moving=true;
    }
    if (child(n) && !finished(child(n))) return true;
    auto context=at<void*>(n,0xeb8);
    if (context && !alerted(n)) sub_01d90c0(context);
    dialogue(n,0x92536637);
    return false;
}

// @func 0x00249210
bool Unk_1497438::startMove()
{
    auto n=GetNpc();
    if (!sub_00c2390(chr(n),6)) return false;
    auto post=GetAssignedPost(chr(n),6);
    if (!sub_06dab00(&post)) return false;
    investigatePost(n,post,sub_06da820(&post));
    return true;
}

// @func 0x00249420 sym=_ZN11Unk_1497488D2Ev
// @func 0x00249430 sym=_ZN11Unk_1497488D0Ev
Unk_1497488::~Unk_1497488() {}

// @func 0x00249440
void Unk_1497488::OnEnter()
{
    auto s=(InvestigateSkill*)m_pOwner;
    auto n=GetNpc();
    auto e=sub_0246f60(s,n);
    s->start=ticks(n);
    sub_0869fc0(chr(n),-1.f);
    mode(n,0);
    point=e?predicted(e):sub_00a48e0(n)?sub_00a4850(n).m_pos:position(n);
    start=ticks(n);
    if (auto g=groupOf(n)) {
        slot<void>(g,0x68,4);
        if (request(g,n,4)) {
            g->sub_01e3080(chr(n),4);
            if (e) {
                bool alert=alerted(n) || sub_0649970()==3;
                bool recent=sub_020c9f0(e,sub_020b3c0(e,-1)).m_value<1500;
                sub_0248de0(alert?(recent?0xc366e871:0x36b919a8):(recent?0x489f5dad:0x8d4bee27),n,e);
            }
        }
    }
    started=false;
    at<AiThreatGroup>(at<void*>(n,0xf40),0x130).sub_0200390();
}

// @func 0x00249660
void Unk_1497488::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00249680
bool Unk_1497488::Eval()
{
    auto s=(InvestigateSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    auto e=sub_0246f60(s,n);
    if (!started) {
        started=tryStart();
        return true;
    }
    if (b && !finished(b)) return true;
    if (alerted(n) && !(at<U8>(s,0x7f)&8)) return false;
    if (auto g=groupOf(n)) {
        slot<void>(g,0x68,3);
        if (request(g,n,3)) {
            if (!e) return false;
            predicted(e);
            position(n);
            g->sub_01e3080(chr(n),3);
            transition(s,g_15877f0);
            return true;
        }
    }
    if (slot<bool>(n,0xc48) || !e) return false;
    transition(s,g_15877d8);
    return sub_0246ee0(s,n);
}

// @func 0x00249860
bool Unk_1497488::tryStart()
{
    auto s=(InvestigateSkill*)m_pOwner;
    auto n=GetNpc();
    if (ticks(n)<=start) return false;
    BehaviorSurprise::Params params;
    params.point=point;
    if (alerted(n)) {
        params.mode=0;
        params.field_24=0;
    } else {
        if (slot<bool>(n,0xc48)) params.mode=1;
        else params.mode=0;
        params.field_24=s->oldIndex;
    }
    started=true;
    startChild<BehaviorSurprise>(n,params);
    return true;
}

// @func 0x00249940 sym=_ZN11Unk_14974d8D2Ev
// @func 0x00249950 sym=_ZN11Unk_14974d8D0Ev
Unk_14974d8::~Unk_14974d8() {}

// @func 0x00249960
void Unk_14974d8::OnEnter()
{
    auto s=(InvestigateSkill*)m_pOwner;
    auto n=GetNpc();
    if (sub_08682a0((Unk_NavCharacter*)n)) sub_086a250((Unk_NavCharacter*)n,0,-1);
    dialogue(n,0x26f57778);
    returnTo(n,s,s->origin);
}

// @func 0x00249a00
void Unk_14974d8::OnExit()
{
    auto n=GetNpc();
    sendInvestigation(n,0x4eeb2031);
    runner(n)->DestroyChildBehavior(n);
    auto e=sub_0246f60(m_pOwner,n);
    if (e && at<I32>(e,0x48)==1) sub_021b5b0(at<void*>(n,0xf40),e);
}

// @func 0x00249ab0
bool Unk_14974d8::Eval()
{
    auto owner=m_pOwner;
    auto n=GetNpc();
    sub_0246f60(owner,n);
    AiThreatGroup list;
    list.sub_01ffa00();
    sub_021e600(at<void*>(n,0xf40),&list);
    if (list.sub_01ffbd0()>=2) {
        if (auto context=at<void*>(n,0xeb8)) sub_01d90c0(context);
        transition(owner,g_1587820);
    }
    if (sub_00a48e0(n)) transition(owner,g_1587808);
    else if (!child(n) || finished(child(n))) {
        sub_00b2940(n);
        return false;
    }
    return true;
}

// @func 0x00249b80
void Unk_14974d8::returnTo(Unk_Npc* n,Unk_Skill*,const Unk_Vec4& point)
{
    BehaviorMoveTo::Params params(0);
    params.m_pos=point;
    params.field_94=0;
    params.field_4c=1;
    params.field_44=3.f;
    params.field_48=-1.f;
    params.m_lookAim=Unk_LookAimMode_1494ef8();
    runner(n)->DestroyChildBehavior(n);
    moveTo(n,params);
}

// @func 0x00249c90 sym=_GLOBAL__sub_I_tu_0273.cpp
U32 g_15877c8;
U32 g_15877cc;
U32 g_15877d0;
U32 g_15877d4;
static struct Unk_Init15877c8 {
    Unk_Init15877c8() {
        g_15877c8 = 0;
        g_15877cc = 150;
        g_15877d0 = 300;
        g_15877d4 = 300;
    }
} s_init15877c8;
Unk_SkillStateDesc g_15877d8(sub_0247c90,"LookToDistraction",3);
Unk_SkillStateDesc g_15877f0(sub_0247cf0,"UncoverDistraction",3);
Unk_SkillStateDesc g_1587808(sub_0247d50,"UncoverMissingFriend",3);
Unk_SkillStateDesc g_1587820(sub_0247d90,"Surprise",3);
Unk_SkillStateDesc g_1587838(sub_0247dd0,"GiveUpAndReturn",3);
