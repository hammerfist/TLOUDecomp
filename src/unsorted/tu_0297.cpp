// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 297, 0x026cde0..0x026eda7, 64 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include <float.h>
float sub_1085fb0(float,I32,I32);
U32 sub_0137de0(Character*,const Unk_Vec4*,U32,Unk_ActionPack**,U32,float);
bool sub_00c7c50(const Unk_ActionPack*,Unk_Npc*,I32);
bool sub_00c7320(const Unk_ActionPack*,Unk_Npc*,I32);
bool sub_0137cf0(Unk_Npc*,const Unk_NavPoly*);
void* sub_0898540(void*);
U32 sub_0c6f800();
static void restoreNav(Unk_Npc* n) {
    auto nav=sub_08681a0(chr(n));
    at<I32>(nav,0x2c)=slot<I32>(n,0xad0);
}
static void stopWandering(Unk_Npc* n) {
    slot<void>(sleepController(n),0xc8);
    sub_0138050(n,0,0);
    runner(n)->DestroyChildBehavior(n);
}
// Same private declaration as TU 140.
class BehaviorPatrol : public Behavior
{
public:
    struct Params {
        Params();
        U32 m_typeId,route;
    };
    explicit BehaviorPatrol(const void* raw);
    ~BehaviorPatrol() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void vf_48() override;
    Params params;
    alignas(8) U8 patrol[0x70];
};
// Vtable 0x149a230
class InfectedWanderSkill : public Unk_Skill {
public:
    InfectedWanderSkill();
    ~InfectedWanderSkill() override;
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
    U32 route;
    I32 duration,nextCheck;
    U32 handle;
    Unk_SMathVec4 point;
    U8 flags;
    void sub_026cf80();
    bool sub_026d270(const I32*);
    void sub_026d2c0(Unk_AiEntity*);
    void sub_026d2f0(Unk_AiEntity*);
    void sub_026d330();
    bool sub_026d380();
    const Unk_ActionPack* sub_026d470();
};

// Vtable 0x149a300
class Unk_149a300 : public Unk_SkillState {
public:
    Unk_149a300(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a300() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149a348
class Unk_149a348 : public Unk_SkillState {
public:
    Unk_149a348(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a348() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149a390
class Unk_149a390 : public Unk_SkillState {
public:
    Unk_149a390(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a390() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149a3d8
class Unk_149a3d8 : public Unk_SkillState {
public:
    Unk_149a3d8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a3d8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149a420
class Unk_149a420 : public Unk_SkillState {
public:
    Unk_149a420(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a420() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149a468
class Unk_149a468 : public Unk_SkillState {
public:
    Unk_149a468(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149a468() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1588218;   // PatrolWander
extern Unk_SkillStateDesc g_1588230;   // RandomWander
extern Unk_SkillStateDesc g_1588248;   // Scavenge
extern Unk_SkillStateDesc g_1588260;   // Stir
extern Unk_SkillStateDesc g_1588278;   // Listen
extern Unk_SkillStateDesc g_1588290;   // Agitated

// @func 0x0026cde0
InfectedWanderSkill::InfectedWanderSkill() : Unk_Skill("InfectedWanderSkill")
{
    route=duration=nextCheck=0;
    handle=-1;
    flags&=~7;
}

// @func 0x0026ce30
bool InfectedWanderSkill::Think(Unk_Npc* n) { return true; }

// @func 0x0026ce40
void InfectedWanderSkill::OnEnter(Unk_Npc* n)
{
    auto nav=(Unk_NavCharacter*)n;
    int current=sub_08682a0(nav);
    if (current!=sub_00993e0(chr(n))) sub_086a250(nav,sub_00993e0(chr(n)),-1);
    at<I32>(sub_08681a0(chr(n)),0x2c)=0;
    mode(n,0);
    at<U8>(config(n),0)|=4;
    slot<void>(n,0xe98,true);
    flags&=~1;
    sub_026cf80();
}

// @func 0x0026cf80
void InfectedWanderSkill::sub_026cf80()
{
    transition(this,at<U32>(config(m_pOwner),0x84)?g_1588218:g_1588230);
}

// @func 0x0026d010
bool InfectedWanderSkill::vf_30(Unk_Npc* n) { return !(flags&1) && sub_0253a80(); }

// @func 0x0026d030
void InfectedWanderSkill::OnExit(Unk_Npc* n)
{
    restoreNav(n);
    slot<void>(sleepController(n),0xc8);
    sub_086adc0((Unk_NavCharacter*)n,0);
    sub_0108a70(chr(n));
}

// @func 0x0026d090
void InfectedWanderSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    auto settings=(void*)sub_0133640(chr(n));
    if (event->m_message==0xc64ea670) {
        point=Unk_AsBoxed(event->m_numParams>0?event->m_params:&g_17697c0)->GetAsPoint();
        flags|=2;
        transition(this,g_1588278);
    } else if (event->m_message==0x7b16eafd) {
        float lo=at<float>(settings,0x104),hi=at<float>(settings,0x108);
        if (event->m_numParams>0) {
            U32 id=event->m_params[0].m_value;
            if (auto entry=sub_09f99e0(sub_07dcc00((NdGameObject*)n),id)) {
                float time=sub_09dc500(entry);
                lo+=time;
                hi+=time;
            }
        }
        sub_0138050(n,lo,hi);
    }
}

// @func 0x0026d1a0
void sub_026d1a0(InfectedWanderSkill* skill) { transition(skill,g_1588278); }

// @func 0x0026d1c0
I32 InfectedWanderSkill::vf_b8(void* a,void* b,void* c,void* d) { return 0x1; }

// @func 0x0026d1d0
void InfectedWanderSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x0026d1e0
const char* InfectedWanderSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x0026d210
void InfectedWanderSkill::vf_80() {}

// @func 0x0026d220
float sub_026d220(InfectedWanderSkill* s,void*,U32 key) { return sub_0135d10(chr(s->m_pOwner),key); }

// @func 0x0026d230
void sub_026d230(InfectedWanderSkill* skill) { transition(skill,g_1588218); }

// @func 0x0026d250
void sub_026d250(InfectedWanderSkill* skill) { transition(skill,g_1588230); }

// @func 0x0026d270
bool InfectedWanderSkill::sub_026d270(const I32* elapsed)
{
    auto owner=m_pOwner;
    bool expired=duration>=0 && *elapsed>duration;
    auto ctrl=slot<void*>(at<void*>(owner,0x610),0x30);
    return !slot<bool>(ctrl,0x1f0) && expired;
}

// @func 0x0026d2c0
void InfectedWanderSkill::sub_026d2c0(Unk_AiEntity* e)
{
    if (e) {
        auto owner=chr(m_pOwner);
        at<U32>(e,0x1fc)|=0x80000;
        sub_0132e00(0xa202f18e,owner,0x54b1a290);
    }
}

// @func 0x0026d2f0
void InfectedWanderSkill::sub_026d2f0(Unk_AiEntity* e)
{
    if (e) {
        auto n=m_pOwner;
        sub_020c1b0(e,false);
        sub_0132e00(0x32499343,chr(n),0x54b1a290);
    }
}

// @func 0x0026d330
void InfectedWanderSkill::sub_026d330()
{
    auto settings=(void*)sub_0133640(chr(m_pOwner));
    float delay=sub_0104ae0(at<float>(settings,0x40),at<float>(settings,0x44));
    nextCheck=ticks(m_pOwner)+I32(delay*300.f);
}

// @func 0x0026d380
bool InfectedWanderSkill::sub_026d380()
{
    auto n=m_pOwner;
    if (!at<U8>((void*)sub_0133640(chr(n)),0x9a) || !slot<bool>(n,0xe90) || ticks(m_pOwner)<=nextCheck)
        return false;
    if (!slot<bool>(n,0x868)) {
        if (auto pack=sub_026d470()) {
            handle=Unk_ApHandle(pack).m_value;
            transition(this,g_1588248);
            return true;
        }
    }
    sub_026d330();
    return false;
}

// @func 0x0026d470
const Unk_ActionPack* InfectedWanderSkill::sub_026d470()
{
    float limit=sub_1085fb0(0.5235988f,1,0);
    auto n=m_pOwner;
    Unk_ActionPack* choices[256]={};
    auto frame=sub_0860320(sub_00b8630(chr(n)));
    auto center=frame.GetLocatorWs().m_pos;
    float radius=at<U32>(config(n),0x84)?4.f:15.f;
    U32 count=sub_0137de0(chr(n),&center,0xac710202,choices,256,radius);
    auto zone=sub_00b8630(chr(n));
    auto nav=sub_08681a0(chr(n));
    float offset=at<float>(nav,0x24);
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    auto origin=at<Unk_Vec4>(n,0x110);
    if (!count) return nullptr;
    auto forward=UnkQ_Rotate(at<Unk_Vec4>(n,0x120).m,_mm_setr_ps(0,0,1,0));
    for (U32 i=0;i<count;) {
        auto pack=choices[i];
        auto pos=sub_0878610(pack,_mm_set1_ps(offset));
        if (sub_00c7c50(pack,n,0) && sub_00c7320(pack,n,0) &&
            !sub_0137cf0(n,sub_08991d0((const NavPolyHandle*)((const U8*)pack+0x90))) &&
            (at<float>(zone,0x80)>=FLT_MAX || sub_0860500(zone,&pos,nullptr,0.5f))) {
            Unk_Vec4 local=UnkQ_InvRotate(parent->m_rot.m,pos.m-parent->m_pos.m);
            auto d=local.m-origin.m;
            auto unit=d*UnkV_RsqrtNR(UnkV_Dot3(d,d));
            if (UnkV_Dot3(unit,forward)[0]>=limit && nav->sub_089f670(origin,local)) {
                ++i;
                continue;
            }
        }
        choices[i]=choices[--count];
    }
    return count?choices[sub_0c6f800()%count]:nullptr;
}

// @func 0x0026d8b0
void sub_026d8b0(InfectedWanderSkill* skill) { transition(skill,g_1588248); }

// @func 0x0026d8d0
Unk_SkillState* sub_026d8d0(const Unk_SkillStateDesc* d,void*) { return new Unk_149a300(d); }

// @func 0x0026d910
Unk_SkillState* sub_026d910(const Unk_SkillStateDesc* d,void*) { return new Unk_149a348(d); }

// @func 0x0026d950
Unk_SkillState* sub_026d950(const Unk_SkillStateDesc* d,void*) { return new Unk_149a390(d); }

// @func 0x0026d990
Unk_SkillState* sub_026d990(const Unk_SkillStateDesc* d,void*) { return new Unk_149a3d8(d); }

// @func 0x0026d9d0
void sub_026d9d0(InfectedWanderSkill* skill) { transition(skill,g_1588260); }

// @func 0x0026d9f0
Unk_SkillState* sub_026d9f0(const Unk_SkillStateDesc* d,void*) { return new Unk_149a420(d); }

// @func 0x0026da30
Unk_SkillState* sub_026da30(const Unk_SkillStateDesc* d,void*) { return new Unk_149a468(d); }

// @func 0x0026da70
void sub_026da70(InfectedWanderSkill* skill) { transition(skill,g_1588290); }

// @func 0x0026da90 sym=_ZN19InfectedWanderSkillD2Ev
// @func 0x0026dab0 sym=_ZN19InfectedWanderSkillD0Ev
InfectedWanderSkill::~InfectedWanderSkill() {}

// @func 0x0026dae0
bool InfectedWanderSkill::vf_58() { return 0; }

// @func 0x0026daf0 sym=_ZN11Unk_149a300D2Ev
// @func 0x0026db00 sym=_ZN11Unk_149a300D0Ev
Unk_149a300::~Unk_149a300() {}

// @func 0x0026db10
void Unk_149a300::OnEnter()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=GetNpc();
    auto& route=at<U32>(config(n),0x84);
    if (!sub_07824a0(&g_1643670,route,0)) {
        route=0;
        s->sub_026cf80();
        return;
    }
    auto settings=(void*)sub_0133640(chr(n));
    restoreNav(n);
    sub_0137310(n,false);
    {
        Unk_LookAimMode_1494ef8 look = Unk_LookAimMode_1494ef8();
        sub_00ac0f0(chr(n),"",0,"",&look,0,-1.f);
    }
    sub_0137fd0(n,0x3cf32b49,at<U32>((void*)sub_0133640(chr(n)),0x124));
    float time=at<float>(settings,0x108);
    sub_0138050(n,time,time);
    s->route=route;
    BehaviorPatrol::Params params;
    params.route=route;
    startChild<BehaviorPatrol>(n,params);
}

// @func 0x0026dd40
void Unk_149a300::OnExit()
{
    auto n=GetNpc();
    at<I32>(sub_08681a0(chr(n)),0x2c)=0;
    sub_00c0d00(chr(n),"",0,"",0);
    stopWandering(n);
}

// @func 0x0026ddc0
bool Unk_149a300::Eval()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=GetNpc();
    if (!silent(n)) sub_0132e00(0xb4a3a5bc,chr(n),0x54b1a290);
    auto b=child(n);
    if (b && !sub_0bebb00(at<void*>(b,0x18),0x30277238)) b=nullptr;
    auto cfg=config(n);
    if (!b || finished(b)) s->sub_026cf80();
    else if (s->route && s->route!=at<U32>(cfg,0x84)) transition(s,g_1588218);
    else if (sub_0136ea0(n,true)) transition(s,g_1588260);
    else {
        if (sub_0137fb0(n)) sub_0137fd0(n,0,0);
        at<I32>(sub_08681a0(chr(n)),0x2c)=0;
        s->sub_026d380();
        restoreNav(n);
    }
    return true;
}

// @func 0x0026df90 sym=_ZN11Unk_149a348D2Ev
// @func 0x0026dfa0 sym=_ZN11Unk_149a348D0Ev
Unk_149a348::~Unk_149a348() {}

// @func 0x0026dfb0
void Unk_149a348::OnEnter()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=GetNpc();
    Unk_Vec4 target;
    auto& frame=at<BoundFrame>(n,0xd0);
    if (!(at<float>(sub_00b8630(chr(n)),0x80)>=FLT_MAX)) {
        auto zone=sub_00b8630(chr(n));
        if (!sub_0374d10(&target,zone,frame.GetParentSpace(),20)) return;
    } else {
        auto origin=frame.GetLocatorWs().m_pos;
        Unk_Vec4 world;
        if (!sub_0137bf0(chr(n),&origin,&world,8.f,15.f)) return;
        auto parent=frame.GetParentSpace();
        target=UnkQ_InvRotate(parent->m_rot.m,world.m-parent->m_pos.m);
    }
    auto settings=(void*)sub_0133640(chr(n));
    s->duration=I32(sub_0104ae0(at<float>(settings,0x48),at<float>(settings,0x4c))*300.f);
    sub_0137310(n,false);
    sub_0137fd0(n,0x3cf32b49,at<U32>(settings,0x124));
    float time=at<float>(settings,0x108);
    sub_0138050(n,time,time);
    BehaviorMoveTo::Params params(0);
    params.m_pos=target;
    params.field_44=params.field_48=-1;
    params.field_4c=0;
    params.m_lookAim=Unk_LookAimMode_1494ef8();
    moveTo(n,params);
}

// @func 0x0026e210
void Unk_149a348::OnExit() { stopWandering(GetNpc()); }

// @func 0x0026e260
bool Unk_149a348::Eval()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=GetNpc();
    if (!silent(n)) sub_0132e00(0xb4a3a5bc,chr(n),0x54b1a290);
    if (!active(n,0xba209099)) transition(s,g_1588278);
    else if (sub_0136ea0(n,true)) transition(s,g_1588260);
    else {
        I32 elapsed=ticks(GetNpc())-field_18;
        if (s->sub_026d270(&elapsed)) transition(s,g_1588278);
        else {
            if (sub_0137fb0(n)) sub_0137fd0(n,0,0);
            s->sub_026d380();
        }
    }
    return true;
}

// @func 0x0026e390 sym=_ZN11Unk_149a390D2Ev
// @func 0x0026e3a0 sym=_ZN11Unk_149a390D0Ev
Unk_149a390::~Unk_149a390() {}

// @func 0x0026e3b0
void Unk_149a390::OnEnter()
{
    auto n=GetNpc();
    auto pack=(const Unk_ActionPack*)sub_0898540(&((InfectedWanderSkill*)m_pOwner)->handle);
    if (pack) {
        BehaviorUseCap::Params params(pack,0);
        params.m_lookAim=Unk_LookAimMode_1494ef8();
        startChild<BehaviorUseCap>(n,params);
    }
}

// @func 0x0026e490
void Unk_149a390::OnExit()
{
    auto n=GetNpc();
    ((InfectedWanderSkill*)m_pOwner)->sub_026d330();
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0026e4f0
bool Unk_149a390::Eval()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=s->m_pOwner;
    if (!active(n,0x4cda7455)) s->sub_026cf80();
    else if (sub_0136ea0(n,true)) transition(s,g_1588260);
    return true;
}

// @func 0x0026e5e0 sym=_ZN11Unk_149a3d8D2Ev
// @func 0x0026e5f0 sym=_ZN11Unk_149a3d8D0Ev
Unk_149a3d8::~Unk_149a3d8() {}

// @func 0x0026e600
void Unk_149a3d8::OnEnter()
{
    auto n=GetNpc();
    ((InfectedWanderSkill*)m_pOwner)->flags&=~4;
    {
        Unk_LookAimMode_1494e20 look = Unk_LookAimMode_1494e20();
        sub_00ac0f0(chr(n),"",0,"",&look,0,-1.f);
    }
    slot<void>(sleepController(n),0xa0);
}

// @func 0x0026e690
void Unk_149a3d8::OnExit() { at<U16>(GetNpc(),0x452c)&=~0x80; }

// @func 0x0026e6b0
bool Unk_149a3d8::Eval()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=GetNpc();
    auto settings=(void*)sub_0133640(chr(n));
    auto e=sub_0136ea0(n,true);
    if (slot<bool>(sleepController(n),0x60)) {
        if (e) {
            I32 elapsed=ticks(GetNpc())-field_18;
            I32 wait=I32(at<float>(settings,0x38)*300.f);
            I32 age=elapsed-wait;
            if (elapsed>wait && sub_020c9f0(e,at<Unk_AiFrame>(e,0x28)).m_value<age) {
                I32 arg=age;   // the image passes a stack copy; age itself stays in a register
                I32 code=sub_0137760(n,e,&arg);
                s->flags=(s->flags&~4)|((code|1)==3?4:0);
            }
        }
    } else {
        bool canvass=s->flags&4;
        s->sub_026d2c0(e);
        if (canvass) transition(s,g_1588290);
        else s->sub_026cf80();
    }
    return true;
}

// @func 0x0026e870 sym=_ZN11Unk_149a420D2Ev
// @func 0x0026e880 sym=_ZN11Unk_149a420D0Ev
Unk_149a420::~Unk_149a420() {}

// @func 0x0026e890
void Unk_149a420::OnEnter()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=GetNpc();
    mode(n,(at<U16>(n,0x452c)>>6)&1);
    BehaviorInfectedListen::Params params;
    params.field_29=s->flags&2;
    params.m_pos=s->point;
    params.field_24=sub_00993e0(chr(n));
    startChild<BehaviorInfectedListen>(n,params);
}

// @func 0x0026e940
void Unk_149a420::OnExit()
{
    auto n=GetNpc();
    ((InfectedWanderSkill*)m_pOwner)->flags&=~2;
    mode(n,0);
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0026e970
bool Unk_149a420::Eval()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=GetNpc();
    if (!active(n,0x21aed58)) {
        s->sub_026d2f0(sub_0136ea0(n,true));
        s->sub_026cf80();
    }
    return true;
}

// @func 0x0026ea70 sym=_ZN11Unk_149a468D2Ev
// @func 0x0026ea80 sym=_ZN11Unk_149a468D0Ev
Unk_149a468::~Unk_149a468() {}

// @func 0x0026ea90
void Unk_149a468::OnEnter()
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

// @func 0x0026eb40
void Unk_149a468::OnExit()
{
    auto n=GetNpc();
    mode(n,0);
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x0026eb70
bool Unk_149a468::Eval()
{
    auto s=(InfectedWanderSkill*)m_pOwner;
    auto n=GetNpc();
    if (!active(n,0xa11a0243)) {
        s->sub_026d2c0(sub_0136ea0(n,true));
        s->sub_026cf80();
    } else if (auto e=sub_0136ea0(n,true)) {
        I32 age=ticks(GetNpc())-field_18;
        if (sub_0137760(n,e,&age)==2) transition(s,g_1588278);
    }
    return true;
}

// @func 0x0026ecc0 sym=_GLOBAL__sub_I_tu_0297.cpp
U32 g_1588208;
U32 g_158820c;
U32 g_1588210;
U32 g_1588214;
static struct Unk_Init1588208 {
    Unk_Init1588208() {
        g_1588208 = 0;
        g_158820c = 150;
        g_1588210 = 300;
        g_1588214 = 300;
    }
} s_init1588208;
Unk_SkillStateDesc g_1588218(sub_026d8d0,"PatrolWander",3);
Unk_SkillStateDesc g_1588230(sub_026d910,"RandomWander",3);
Unk_SkillStateDesc g_1588248(sub_026d950,"Scavenge",3);
Unk_SkillStateDesc g_1588260(sub_026d990,"Stir",3);
Unk_SkillStateDesc g_1588278(sub_026d9f0,"Listen",3);
Unk_SkillStateDesc g_1588290(sub_026da30,"Agitated",3);
