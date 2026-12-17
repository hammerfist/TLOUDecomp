// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 267, 0x02408f0..0x024231a, 66 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

class InfectedLightReactSkill;
bool sub_0240d60(InfectedLightReactSkill*,NdGameObject*);
extern U32 g_1587490,g_1587494,g_1587498,g_158749c,g_15874a0;



// Vtable 0x14969b0
class InfectedLightReactSkill : public Unk_Skill {
public:
    InfectedLightReactSkill();
    ~InfectedLightReactSkill() override;
    void vf_10(Unk_Npc* n) override;
    void vf_18() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    bool vf_58() override;
    bool vf_60() override;
    bool vf_68(Unk_Npc* n,Unk_FollowSettings* out) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    void vf_88() override;
    float vf_90() override;
    U32 vf_98() override;
    void vf_a0() override;
    void vf_a8() override;
    void vf_b0() override;
    I32 vf_b8(void* a,void* b,void* c,void* d) override;
    I32 deadline,selector;
    U8 flags;
};

// Vtable 0x1496a80
class Unk_1496a80 : public Unk_SkillState {
public:
    Unk_1496a80(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1496a80() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1496ac8
class Unk_1496ac8 : public Unk_SkillState {
public:
    Unk_1496ac8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1496ac8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool sub_02418c0(Unk_AiEntity*);
};

// Vtable 0x1496b10
class Unk_1496b10 : public Unk_SkillState {
public:
    Unk_1496b10(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1496b10() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool sub_0241e60(Unk_AiEntity*);
};

// Vtable 0x1496b58
class Unk_1496b58 : public Unk_SkillState {
public:
    Unk_1496b58(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1496b58() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1496ba0
class Unk_1496ba0 : public Unk_SkillState {
public:
    Unk_1496ba0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1496ba0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_15874d8;   // React
extern Unk_SkillStateDesc g_15874f0;   // MeleeApproach
extern Unk_SkillStateDesc g_1587508;   // Avoid
extern Unk_SkillStateDesc g_15874a8;   // Pause
extern Unk_SkillStateDesc g_15874c0;   // Lurk

// @func 0x002408f0
InfectedLightReactSkill::InfectedLightReactSkill() : Unk_Skill("InfectedLightReactSkill")
{
    deadline=0x70000000;
    flags&=~1;
}

// @func 0x00240930
bool InfectedLightReactSkill::Think(Unk_Npc* n) { return recent(m_pOwner,g_1587494); }

// @func 0x00240960
bool sub_0240960(InfectedLightReactSkill* s,const int* duration)
{
    if (at<U8>(s->m_pOwner,0x452d)&2) return true;
    int t=*duration;
    return sub_01373f0(s->m_pOwner,&t);
}

// @func 0x00240990
void InfectedLightReactSkill::OnEnter(Unk_Npc* n)
{
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) sub_086a250((Unk_NavCharacter*)n,1,-1);
    at<I32>(at<void*>(n,0xf18),0x840)=2;
    at<U8>(config(n),0)|=4;
    slot<void>(n,0xe98,0);
    flags&=~1;
    transition(this,g_15874d8);
}

// @func 0x00240a50
void sub_0240a50(InfectedLightReactSkill* skill) { transition(skill,g_15874d8); }

// @func 0x00240a70
bool InfectedLightReactSkill::vf_30(Unk_Npc* n) { return !(flags&1) && sub_0253a80(); }

// @func 0x00240a90
void InfectedLightReactSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00240aa0
void InfectedLightReactSkill::OnExit(Unk_Npc* n)
{
    n=m_pOwner;
    auto controllers=at<void*>(at<void*>(n,0x610),8);
    slot<void>(at<void*>(controllers,0xa0),0xc8);
    sub_0135bc0(n,"no-change");
    at<U8>(n,0x452d)&=~1;
}

// @func 0x00240af0
void InfectedLightReactSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    switch (event->m_message) {
    case 0xc6c29e22: {
        auto obj=sub_07dbfd0(Unk_ProcessFromHandle(event->m_senderRec,event->m_senderPid));
        if (!obj) return;
        auto pos=obj->m_boundFrame.GetLocatorWs().m_pos;
        bool seen=(at<U8>(n,0x578)&1) && slot<bool>(n,0x7d0,&pos);
        auto& bits=at<U16>(n,0x452c);
        bits=(bits&0xfeff)|(U16(seen)<<8);
        if (!seen) sub_0240d60(this,obj);
        return;
    }
    case 0x8445aef4: {
        auto current=slot<void*>(n,0xb90);
        auto param=event->m_numParams>0?event->m_params:&g_17697c0;
        if (current!=Unk_AsBoxed(param)->GetPointer()) return;
        at<void*>(n,0x1000)=nullptr;
        break;
    }
    case 0xa6542646: {
        auto e=UpdateCurrentEntity(n,true);
        auto c=e?sub_07be670(resolve(e,0x38)):nullptr;
        // The Boolean reply occupies only the low byte. Other value bytes are indeterminate.
        at<U8>(&event->m_response,0)=!slot<bool>(n,0xd68,c);
        event->m_response.m_type=1;
        return;
    }
    }
    if (auto b=child(n)) slot<void>(b,0x20,n,event);
}

// @func 0x00240d60
bool sub_0240d60(InfectedLightReactSkill* s,NdGameObject* obj)
{
    if (!obj) return false;
    Unk_AiInferredStimulus stim;
    stim.field_70=stim.field_10={obj->m_pHandle,obj->field_8c};
    at<U8>(&stim,0x81)=at<U8>(&stim,0x82)=0;
    stim.field_20=3;
    stim.field_24=now();
    stim.field_28=1;
    stim.field_2c=now();
    stim.field_30=obj->m_boundFrame.GetLocatorWs().m_pos;
    stim.field_58=now();
    stim.field_40.m=_mm_setzero_ps();
    stim.field_50=now();
    stim.field_54=now();
    stim.field_5c=now();
    stim.field_60=2;
    sub_021aeb0(at<void*>(s->m_pOwner,0xf40),&stim);
    return true;
}

// @func 0x00240ea0
bool InfectedLightReactSkill::vf_58()
{
    auto st=m_fsm.m_pState;
    return !st || (st->field_10!=(void*)&g_15874c0 && st->field_10!=(void*)&g_15874a8);
}

// @func 0x00240ed0
I32 InfectedLightReactSkill::vf_b8(void* a,void* b,void* c,void* d) { return -1; }

// @func 0x00240ee0
const char* InfectedLightReactSkill::GetStateName() { return stateName(this,"<no-state>"); }

// @func 0x00240f10
void InfectedLightReactSkill::vf_80() {}

// @func 0x00240f20
bool sub_0240f20(Unk_Skill* s)
{
    auto n=s->m_pOwner;
    if (!at<void*>(n,0x1000)) return false;
    auto e=UpdateCurrentEntity(n,false);
    if (!e) return false;
    // Q14: the handle tests return directly (0x240f61..0x240f87), as in sub_02418c0.
    auto rec=at<Unk_ProcessHandleRec*>(e,0x38);
    if (!rec) return false;
    U32 id=at<U32>(e,0x40);
    if (!id) return false;
    if (!rec->m_pProcess || rec->m_pProcess->field_8c!=id) return false;
    if (!Unk_ProcessFromHandle(rec,id)) return false;
    return distanceSq(n,sub_020cc60(e))<25.f;
}

// @func 0x00241040
Unk_SkillState* sub_0241040(const Unk_SkillStateDesc* d,void*) { return new Unk_1496a80(d); }

// @func 0x00241080
Unk_SkillState* sub_0241080(const Unk_SkillStateDesc* d,void*) { return new Unk_1496ac8(d); }

// @func 0x002410c0
void sub_02410c0(InfectedLightReactSkill* skill) { transition(skill,g_15874f0); }

// @func 0x002410e0
Unk_SkillState* sub_02410e0(const Unk_SkillStateDesc* d,void*) { return new Unk_1496b10(d); }

// @func 0x00241120
void sub_0241120(InfectedLightReactSkill* skill) { transition(skill,g_1587508); }

// @func 0x00241140
Unk_SkillState* sub_0241140(const Unk_SkillStateDesc* d,void*) { return new Unk_1496b58(d); }

// @func 0x00241180
void sub_0241180(InfectedLightReactSkill* skill) { transition(skill,g_15874a8); }

// @func 0x002411a0
Unk_SkillState* sub_02411a0(const Unk_SkillStateDesc* d,void*) { return new Unk_1496ba0(d); }

// @func 0x002411e0
void sub_02411e0(InfectedLightReactSkill* skill) { transition(skill,g_15874c0); }

// @func 0x00241200 sym=_ZN23InfectedLightReactSkillD2Ev
// @func 0x00241220 sym=_ZN23InfectedLightReactSkillD0Ev
InfectedLightReactSkill::~InfectedLightReactSkill() {}

// @func 0x00241250
void InfectedLightReactSkill::vf_10(Unk_Npc* n) {}

// @func 0x00241260
void InfectedLightReactSkill::vf_18() {}

// @func 0x00241270
bool InfectedLightReactSkill::vf_60() { return true; }

// @func 0x00241280
bool InfectedLightReactSkill::vf_68(Unk_Npc* n,Unk_FollowSettings* out) { return 0; }

// @func 0x00241290
U32 InfectedLightReactSkill::vf_70() { return 0x20; }

// @func 0x002412a0
void InfectedLightReactSkill::vf_88() {}

// @func 0x002412b0
float InfectedLightReactSkill::vf_90() { return 1.0f; }

// @func 0x002412c0
U32 InfectedLightReactSkill::vf_98() { return 0; }

// @func 0x002412d0
void InfectedLightReactSkill::vf_a0() {}

// @func 0x002412e0
void InfectedLightReactSkill::vf_a8() {}

// @func 0x002412f0
void InfectedLightReactSkill::vf_b0() {}

// @func 0x00241300 sym=_ZN11Unk_1496a80D2Ev
// @func 0x00241310 sym=_ZN11Unk_1496a80D0Ev
Unk_1496a80::~Unk_1496a80() {}

// @func 0x00241320
void Unk_1496a80::OnEnter()
{
    auto n=GetNpc();
    sub_0135bc0(n,"light-react");
    auto& frame=at<BoundFrame>(n,0xd0);
    auto pos=frame.GetLocatorWs().m_pos;
    auto q=frame.GetLocatorWs().m_rot;
    auto e=UpdateCurrentEntity(n,true);
    if (e) pos=sub_020b6c0(e,sub_020cc60(e));
    else pos.m+=UnkQ_Rotate(q.m,_mm_setr_ps(0,0,1,0));
    BehaviorSurprise::Params params;
    params.point=pos;
    params.mode=0;
    params.field_24=sub_08682a0((Unk_NavCharacter*)n);
    params.field_28=true;
    runner(n)->sub_010df00(n);
    auto b=new BehaviorSurprise(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00241490
void Unk_1496a80::OnExit()
{
    auto n=GetNpc();
    sub_0135bc0(n,"no-change");
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x002414d0
void Unk_SkillState::LatchStartTime()
{
    const char* path="../../shared/src\\ndlib/util/finite-state-machine.h";
    RECON_ASSERT(m_pOwner,"pSelf",path,"LatchStartTime",0x61);
    auto clock=at<void*>(GetNpc(),0xb0);
    RECON_ASSERT(clock,"pClock",path,"LatchStartTime",0x63);
    field_18=at<I32>(clock,0x10);
}

// @func 0x00241570
bool Unk_1496a80::Eval()
{
    // Q14: two calls (merged by the compiler) keep the separate address loads of 0x241674/0x24166e.
    auto s=m_pOwner;
    if (sub_0240f20(s)) transition(s,g_15874f0);
    else transition(s,g_1587508);
    return true;
}

// @func 0x002416a0 sym=_ZN11Unk_1496ac8D2Ev
// @func 0x002416b0 sym=_ZN11Unk_1496ac8D0Ev
Unk_1496ac8::~Unk_1496ac8() {}

// @func 0x002416c0
void Unk_1496ac8::OnEnter() {}

// @func 0x002416d0
void Unk_1496ac8::OnExit()
{
    auto n=GetNpc();
    at<void*>(n,0x1000)=nullptr;
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x002416f0
bool Unk_1496ac8::Eval()
{
    auto n=GetNpc();
    if (!slot<bool>(slot<void*>(n,0x370),0xd8))
        sub_0132e00(0x9bc159ad,chr(n),0x5a086253);
    auto b=child(n);
    auto e=UpdateCurrentEntity(n,false);
    if (!e) m_pOwner->vf_48(n);
    else if (!sub_0240f20(m_pOwner)) transition(m_pOwner,g_1587508);
    else if (!b) sub_02418c0(e);
    else if (finished(b)) transition(m_pOwner,g_15874a8);
    return true;
}

// @func 0x002418c0
bool Unk_1496ac8::sub_02418c0(Unk_AiEntity* e)
{
    if (!e) return false;
    // Q14: the handle tests return directly (0x2418db..0x2418ff), as when written out here; the
    // process test repeats the one in Unk_ProcessFromHandle, which then folds away.
    auto rec=at<Unk_ProcessHandleRec*>(e,0x38);
    if (!rec) return false;
    U32 id=at<U32>(e,0x40);
    if (!id) return false;
    if (!rec->m_pProcess || rec->m_pProcess->field_8c!=id) return false;
    auto n=GetNpc();
    auto target=Unk_ProcessFromHandle(rec,id);
    Unk_MeleeAdvanceConfig params;
    params.m_pSettings=at<Unk_MeleeAdvanceSettings*>(n,0x1000);
    // Q14: a handle copied whole leaves its padding unwritten (no store at +0x1c of the config).
    Unk_ProcessHandle h;
    h.m_pRec=target->m_pHandle;
    h.m_id=target->field_8c;
    params.m_hTarget=h;
    runner(n)->sub_010df00(n);
    auto b=CreateMeleeAdvanceBehavior(&params);
    runner(n)->ChangeChildBehavior(n,b);
    return true;
}

// @func 0x002419d0 sym=_ZN11Unk_1496b10D2Ev
// @func 0x002419e0 sym=_ZN11Unk_1496b10D0Ev
Unk_1496b10::~Unk_1496b10() {}

// @func 0x002419f0
void Unk_1496b10::OnEnter()
{
    auto s=(InfectedLightReactSkill*)m_pOwner;
    auto n=GetNpc();
    sub_0135bc0(n,"light-react");
    s->deadline=0x70000000;
    s->selector=15;
    ResetSelector(chr(n),15,true);
    sub_00c0e30(chr(n));
}

// @func 0x00241a40
void Unk_1496b10::OnExit()
{
    auto n=GetNpc();
    sub_0135bc0(n,"no-change");
    sub_00c0e20(chr(n));
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00241a80
bool Unk_1496b10::Eval()
{
    auto s=(InfectedLightReactSkill*)m_pOwner;
    auto n=GetNpc();
    auto e=UpdateCurrentEntity(n,false);
    auto active=[&]() -> BehaviorMoveTo* {
        auto b=(BehaviorMoveTo*)child(n);
        if (!b || !sub_0bebb00(at<void*>(b,0x18),0xba209099)) return nullptr;
        Unk_AiPostRef copy;
        sub_06da320(&copy,sub_00c2720(n));
        if (!sub_06dab00(&copy) || !at<U8>(n,0x2a18+s->selector)) return nullptr;
        if (finished(b)) transition(s,g_15874c0);
        else if (e) {
            auto pos=sub_020cc60(e);
            b->sub_010cba0(n,&pos);
            if (!sub_020d100(e) && ticks(n)-field_18>=int(g_158749c)) {
                auto post=GetAssignedPost(chr(n),s->selector);
                if (!sub_06dad20(&copy,&post)) return nullptr;
            }
        }
        return b;
    };
    auto b=active();
    if (sub_0240f20(s)) transition(s,g_15874f0);
    else if (!recent(n,g_1587498)) transition(s,g_15874a8);
    else if (!b) sub_0241e60(e);
    else if (e) {
        auto pos=sub_02118a0(e,sub_020cc60(e));
        if (distanceSq(n,pos)>49) {
            if (b->m_params.field_94==2) {
                if (now()>s->deadline) b->sub_010cb20(0);
                else if (s->deadline==0x70000000) s->deadline=now()+g_15874a0;
            }
        } else {
            s->deadline=0x70000000;
            if (b->m_params.field_94==0) b->sub_010cb20(2);
        }
    }
    return true;
}

// @func 0x00241e60
bool Unk_1496b10::sub_0241e60(Unk_AiEntity* e)
{
    if (!e) return false;
    auto s=(InfectedLightReactSkill*)m_pOwner;
    auto n=GetNpc();
    if (!sub_00c2390(chr(n),s->selector)) return false;
    auto post=GetAssignedPost(chr(n),s->selector);
    if (!sub_06dab00(&post)) {
        s->selector=16;
        ResetSelector(chr(n),16,true);
        return false;
    }
    auto pack=sub_06daae0(&post);
    Unk_Vec4 offset=_mm_set1_ps(at<float>(sub_08681a0(chr(n)),0x24));
    // The original computes this point and never consumes it.
    if (pack) sub_0878740(pack,offset);
    else sub_06da8a0(&post);
    assignPost(n,post);
    BehaviorMoveTo::Params params(0);
    params.m_hAp=Unk_ApHandle(pack);
    params.field_44=-1;
    params.field_4c=1;
    params.m_lookAim=Unk_LookAimMode_1494ef8();
    params.field_94=2;
    params.field_98=0;
    params.field_b0=sub_020cc60(e);
    params.field_c0=params.field_c1=1;
    moveTo(n,params);
    return true;
}

// @func 0x00242070 sym=_ZN11Unk_1496b58D2Ev
// @func 0x00242080 sym=_ZN11Unk_1496b58D0Ev
Unk_1496b58::~Unk_1496b58() {}

// @func 0x00242090
void Unk_1496b58::OnEnter() { sub_0869fc0(chr(GetNpc()),-1.f); }

// @func 0x002420b0
void Unk_1496b58::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x002420d0
bool Unk_1496b58::Eval()
{
    auto n=GetNpc();
    if (ticks(n)-field_18>=I32(g_1587490)) m_pOwner->vf_48(n);
    else if (recent(n,g_1587494)) transition(m_pOwner,g_15874d8);
    return true;
}

// @func 0x00242150 sym=_ZN11Unk_1496ba0D2Ev
// @func 0x00242160 sym=_ZN11Unk_1496ba0D0Ev
Unk_1496ba0::~Unk_1496ba0() {}

// @func 0x00242170
void Unk_1496ba0::OnEnter() {}

// @func 0x00242180
void Unk_1496ba0::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x002421a0
bool Unk_1496ba0::Eval()
{
    auto n=GetNpc();
    if (ticks(n)-field_18>=3000) m_pOwner->vf_48(n);
    else if (recent(n,g_1587494)) transition(m_pOwner,g_15874d8);
    return true;
}

// @func 0x00242220 sym=_GLOBAL__sub_I_tu_0267.cpp
U32 g_1587480;
U32 g_1587484;
U32 g_1587488;
U32 g_158748c;
U32 g_1587490;
U32 g_1587494;
U32 g_1587498;
U32 g_158749c;
U32 g_15874a0;
static struct Unk_Init1587480 {
    Unk_Init1587480() {
        g_1587480 = 0;
        g_1587484 = 150;
        g_1587488 = 300;
        g_158748c = 300;
        g_1587490 = 300;
        g_1587494 = 300;
        g_1587498 = 900;
        g_158749c = 600;
        g_15874a0 = 900;
    }
} s_init1587480;
Unk_SkillStateDesc g_15874d8(sub_0241040,"React",3);
Unk_SkillStateDesc g_15874f0(sub_0241080,"MeleeApproach",3);
Unk_SkillStateDesc g_1587508(sub_02410e0,"Avoid",3);
Unk_SkillStateDesc g_15874a8(sub_0241140,"Pause",3);
Unk_SkillStateDesc g_15874c0(sub_02411a0,"Lurk",3);
