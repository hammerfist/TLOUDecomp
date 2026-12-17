// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 304, 0x0273e50..0x0275585, 63 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

extern U32 g_15884b4,g_15884b8;
void sub_0898590(Unk_Vec4*,const float*,U32);
bool sub_06e0630(const Unk_ActionPack*,const Unk_Vec4*,void*,Unk_Vec4*);

// Vtable 0x149add0
class InfectedAmbushSkill : public Unk_Skill {
public:
    InfectedAmbushSkill();
    ~InfectedAmbushSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    bool vf_58() override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    float vf_90(Unk_Npc* n,U32 key) override;
    I32 vf_b8(void* a,void* b,void* c,void* d) override;
    I32 selector,delay;
    float threshold;
    U8 flags;
    bool sub_0274360();
    bool sub_02743a0();
    bool sub_0274530();
};

// Q14: the leaf state constructors use the default Unk_SkillState() base and assign m_pDesc
// in the body; the image stores the vtable before m_pDesc.
// Vtable 0x149aea0
class Unk_149aea0 : public Unk_SkillState {
public:
    Unk_149aea0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149aea0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool sub_0274a10();
};

// Vtable 0x149aee8
class Unk_149aee8 : public Unk_SkillState {
public:
    Unk_149aee8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149aee8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149af30
class Unk_149af30 : public Unk_SkillState {
public:
    Unk_149af30(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149af30() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149af78
class Unk_149af78 : public Unk_SkillState {
public:
    Unk_149af78(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149af78() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool restart : 1;   // +0x1c bit 0 [V 0x2750e7 and/or, 0x27514b test 1]
};

// Vtable 0x149afc0
class Unk_149afc0 : public Unk_SkillState {
public:
    Unk_149afc0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149afc0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x149b008
class Unk_149b008 : public Unk_SkillState {
public:
    Unk_149b008(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_149b008() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1588508;   // Move
extern Unk_SkillStateDesc g_15884c0;   // Lurk
extern Unk_SkillStateDesc g_15884d8;   // PeekStart
extern Unk_SkillStateDesc g_15884f0;   // PeekEnd
extern Unk_SkillStateDesc g_1588520;   // MeleeCharge
extern Unk_SkillStateDesc g_1588538;   // Exit

// @func 0x00273e50
InfectedAmbushSkill::InfectedAmbushSkill() : Unk_Skill("InfectedAmbushSkill")
{
    selector=-1;
    delay=0xc0000000;
    threshold=0.9f;
    flags&=~1;
}

// @func 0x00273ea0
bool InfectedAmbushSkill::Think(Unk_Npc* n) { return sub_0136ea0(m_pOwner,false)!=nullptr; }

// @func 0x00273ec0
Unk_AiEntity* sub_0273ec0(InfectedAmbushSkill* s) { return sub_0136ea0(s->m_pOwner,false); }

// @func 0x00273ed0
void InfectedAmbushSkill::OnEnter(Unk_Npc* n)
{
    sub_0869fc0(chr(n),-1.f);
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) sub_086a250((Unk_NavCharacter*)n,1,-1);
    mode(n,2);
    at<U8>(config(n),0)|=4;
    at<I32>(n,0x450c)=0x70000000;
    flags&=~1;
    transition(this,g_1588508);
}

// @func 0x00273fa0
void sub_0273fa0(InfectedAmbushSkill* skill) { transition(skill,g_1588508); }

// @func 0x00273fc0
bool InfectedAmbushSkill::vf_30(Unk_Npc* n)
{
    if ((flags&1) && !inState(this,0xe5fee850)) transition(this,g_1588538);
    return sub_0253a80();
}

// @func 0x00274010
void sub_0274010(InfectedAmbushSkill* skill) { transition(skill,g_1588538); }

// @func 0x00274030
void InfectedAmbushSkill::OnExit(Unk_Npc* n) { slot<void>(sleepController(n),0xc8); }

// @func 0x00274050
void InfectedAmbushSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00274060
void InfectedAmbushSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    switch (event->m_message) {
    case 0x7b16eafd: {
        auto params=(void*)sub_0133640(chr(n));
        float lo=at<float>(params,0x10c),hi=at<float>(params,0x110);
        if (event->m_numParams>0) {
            U32 id=event->m_params[0].m_value;
            if (auto entry=sub_09f99e0(sub_07dcc00((NdGameObject*)n),id)) {
                float duration=sub_09dc500(entry);
                lo+=duration;
                hi+=duration;
            }
        }
        sub_0138050(n,lo,hi);
        return;
    }
    case 0xa6542646: {
        auto e=sub_0136ea0(m_pOwner,false);
        void* other=e?sub_07be670(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(e,0x38))):nullptr;
        answer(event,!slot<bool>(n,0xd68,other));
        return;
    }
    case 0x6c256e5e: {
        auto state=m_fsm.m_pState;
        auto d=state?(const Unk_SkillStateDesc*)state->field_10:nullptr;
        answer(event,d==&g_15884c0 || d==&g_15884d8 || d==&g_15884f0);
        return;
    }
    case 0x6d4cc5bb:
        at<U32>(&event->m_response,0)=0x395e63f1;
        event->m_response.m_type=3;
        return;
    case 0x8445aef4: {
        auto p=slot<void*>(n,0xb90);
        if (p!=Unk_AsBoxed(event->m_numParams>0?event->m_params:&g_17697c0)->GetPointer()) return;
        at<void*>(n,0x1000)=nullptr;
        break;
    }
    }
    forward(n,event);
}

// @func 0x002742e0
bool InfectedAmbushSkill::vf_58() { return true; }

// @func 0x002742f0
I32 InfectedAmbushSkill::vf_b8(void* a,void* b,void* c,void* d) { return -1; }

// @func 0x00274300
float InfectedAmbushSkill::vf_90(Unk_Npc* n,U32 key) { return sub_0135d10(chr(n),key); }

// @func 0x00274310
const char* InfectedAmbushSkill::GetStateName() { return stateName(this,"<no-state>"); }

// @func 0x00274340
void InfectedAmbushSkill::vf_80() {}

// @func 0x00274350
Unk_AiEntity* sub_0274350(InfectedAmbushSkill* s) { return sub_0136ea0(s->m_pOwner,false); }

// @func 0x00274360
bool InfectedAmbushSkill::sub_0274360()
{
    auto n=m_pOwner;
    return slot<void*>(n,0x850) && at<U32>(slot<void*>(n,0x850),8)==0xac710200;
}

// @func 0x002743a0
bool InfectedAmbushSkill::sub_02743a0()
{
    auto n=m_pOwner;
    if (now()-at<I32>(n,0x4504)<I32(g_15884b8) || now()-at<I32>(n,0x4508)<I32(g_15884b4))
        return true;
    auto post=sub_00c2720(n);
    if (!sub_06dab00(post) || !at<U8>(n,0x2a18+selector)) return true;
    auto pack=sub_06daae0(post);
    if (!pack) return true;
    auto e=sub_0136ea0(m_pOwner,false);
    if (!e) return false;
    auto point=sub_020b6c0(e,sub_020cc60(e));
    alignas(16) U8 samples[5][0x50];
    for (U32 i=0;i<5;++i) sub_0898590((Unk_Vec4*)samples[i],&at<float>(n,0x3cc),i);
    Unk_Vec4 result=_mm_setzero_ps();
    return !sub_06e0630(pack,&point,samples,&result);
}

// @func 0x00274530
bool InfectedAmbushSkill::sub_0274530() { return at<void*>(m_pOwner,0x1000)!=nullptr; }

// @func 0x00274540
Unk_SkillState* sub_0274540(const Unk_SkillStateDesc* d,void*) { return new Unk_149aea0(d); }

// @func 0x00274580
Unk_SkillState* sub_0274580(const Unk_SkillStateDesc* d,void*) { return new Unk_149aee8(d); }

// @func 0x002745c0
void sub_02745c0(InfectedAmbushSkill* skill) { transition(skill,g_15884c0); }

// @func 0x002745e0
Unk_SkillState* sub_02745e0(const Unk_SkillStateDesc* d,void*) { return new Unk_149af30(d); }

// @func 0x00274620
void sub_0274620(InfectedAmbushSkill* skill) { transition(skill,g_15884d8); }

// @func 0x00274640
Unk_SkillState* sub_0274640(const Unk_SkillStateDesc* d,void*) { return new Unk_149af78(d); }

// @func 0x00274680
void sub_0274680(InfectedAmbushSkill* skill) { transition(skill,g_15884f0); }

// @func 0x002746a0
Unk_SkillState* sub_02746a0(const Unk_SkillStateDesc* d,void*) { return new Unk_149afc0(d); }

// @func 0x002746e0
void sub_02746e0(InfectedAmbushSkill* skill) { transition(skill,g_1588520); }

// @func 0x00274700
Unk_SkillState* sub_0274700(const Unk_SkillStateDesc* d,void*) { return new Unk_149b008(d); }

// @func 0x00274740 sym=_ZN19InfectedAmbushSkillD2Ev
// @func 0x00274760 sym=_ZN19InfectedAmbushSkillD0Ev
InfectedAmbushSkill::~InfectedAmbushSkill() {}

// @func 0x00274790
U32 InfectedAmbushSkill::vf_70() { return 0x21; }

// @func 0x002747a0 sym=_ZN11Unk_149aea0D2Ev
// @func 0x002747b0 sym=_ZN11Unk_149aea0D0Ev
Unk_149aea0::~Unk_149aea0() {}

// @func 0x002747c0
void Unk_149aea0::OnEnter()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    auto n=GetNpc();
    s->selector=17;
    ResetSelector(chr(n),17,true);
    sub_00c0e30(chr(n));
    if (auto p=slot<void*>(n,0xb80,0)) at<U8>(p,10)=1;
}

// @func 0x00274810
void Unk_149aea0::OnExit()
{
    auto n=GetNpc();
    sub_00c0e20(chr(n));
    sub_0138050(n,0,0);
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00274850
bool Unk_149aea0::Eval()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=(BehaviorMoveTo*)child(n);
    if (b && !sub_0bebb00(at<void*>(b,0x18),0xba209099)) b=nullptr;
    if (s->sub_0274530()) {
        transition(s,g_1588520);
        if (!b) sub_0274a10();
    } else if (!b) sub_0274a10();
    else {
        auto post=sub_00c2720(n);
        auto e=sub_0274350(s);
        if (!sub_06dab00(post) || !at<U8>(n,0x2a18+s->selector)) sub_0274a10();
        else if (finished(b)) transition(s,s->sub_0274360()?g_15884c0:g_1588508);
        else if (e) {
            if (!silent(n)) sub_0132e00(0x2302da0b,chr(n),0xd64c5ad9);
            if (sub_0137fb0(n)) sub_0137fd0(n,0,0);
            auto pos=sub_020cc60(e);
            b->sub_010cba0(n,&pos);
        }
    }
    return true;
}

// @func 0x00274a10
bool Unk_149aea0::sub_0274a10()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    auto n=GetNpc();
    auto e=sub_0136ea0(n,false);
    if (!e || !sub_00c2390(chr(n),s->selector)) return false;
    auto post=GetAssignedPost(chr(n),s->selector);
    if (!sub_06dab00(&post)) {
        s->selector=16;
        ResetSelector(chr(n),16,true);
        return false;
    }
    auto settings=(void*)sub_0133640(chr(n));
    sub_08682c0((Unk_NavCharacter*)n);
    auto id=at<U32>(settings,0x134);
    sub_00c0e20(chr(n));
    sub_0137fd0(n,0xbe0ed300,id);
    float duration=at<float>(settings,0x110);
    sub_0138050(n,duration,duration);
    auto pack=sub_06daae0(&post);
    Unk_Vec4 offset=_mm_set1_ps(at<float>(sub_08681a0(chr(n)),0x24));
    auto target=pack?sub_0878740(pack,offset):sub_06da8a0(&post);
    // Q14: the image passes a fresh copy of target to each call (INFERRED: by-value point
    // parameters of the original callees).
    if (sub_08681a0(chr(n))->sub_089f960(Unk_Vec4(target))) {
        const Unk_Vec4 copy=target;
        sub_06d1f90(n,&copy,2.f);
        return false;
    }
    assignPost(n,post);
    BehaviorMoveTo::Params params(0);
    params.m_hAp=Unk_ApHandle(pack);
    params.field_44=-1;
    params.field_4c=2;
    params.m_lookAim=Unk_LookAimMode_1494ef8();
    params.field_94=0;
    params.field_98=0;
    params.field_b0=sub_020cc60(e);
    params.field_c0=params.field_c1=1;
    moveTo(n,params);
    return true;
}

// @func 0x00274cc0 sym=_ZN11Unk_149aee8D2Ev
// @func 0x00274cd0 sym=_ZN11Unk_149aee8D0Ev
Unk_149aee8::~Unk_149aee8() {}

// @func 0x00274ce0
void Unk_149aee8::OnEnter()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    slot<void>(s->m_pOwner,0xe70,false);
    s->delay=I32(sub_0104ae0(5.f,7.f)*300.f);
}

// @func 0x00274d30
void Unk_149aee8::OnExit() { slot<void>(GetNpc(),0xe70,true); }

// @func 0x00274d50
bool Unk_149aee8::Eval()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    auto n=GetNpc();
    if (s->sub_0274530()) {
        auto e=sub_0136ea0(n,false);
        if (e) {
            const Unk_Vec4 pos=sub_020cc60(e);
            const Unk_Vec4 bpos=position(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(e,0x10)));
            const __m128 d=_mm_sub_ps(pos.m,bpos.m);
            const __m128 d2=_mm_mul_ps(d,d);
            if (_mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(d2),UnkV_Splat2(d2)))<25.f) {
                transition(s,g_1588520);
                return true;
            }
        }
        transition(s,g_15884d8);
    } else if (s->sub_02743a0() || ticks(GetNpc())-field_18>=s->delay) {
        auto post=GetAssignedPost(chr(n),s->selector);
        if (!sub_06dad20(sub_00c2720(n),&post)) transition(s,g_1588508);
    }
    return true;
}

// @func 0x00274ee0 sym=_ZN11Unk_149af30D2Ev
// @func 0x00274ef0 sym=_ZN11Unk_149af30D0Ev
Unk_149af30::~Unk_149af30() {}

// @func 0x00274f00
void Unk_149af30::OnEnter()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    sub_01985d0(ctrl8(s->m_pOwner));
    s->threshold=sub_0104ae0(0.3f,0.3f);
}

// @func 0x00274f50
void Unk_149af30::OnExit()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    auto n=s->m_pOwner;
    slot<void>(n,0xe70,true);
    if (s->sub_02743a0()) slot<void>(ctrl8(n),0x78);
}

// @func 0x00274fa0
bool Unk_149af30::Eval()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    if (s->sub_02743a0()) transition(s,g_1588508);
    else {
        auto n=GetNpc();
        auto player=GetPlayer(0);
        auto self=(InfectedAmbushSkill*)m_pOwner;
        slot<void>(n,0xe70,false);
        float amount=sub_019f670(ctrl8(n));
        // The player's slot 0xbb8 is loaded before the sphere is built: the sphere is a
        // temporary of the call.
        if (amount<0 || amount>=self->threshold ||
            (player && at<bool(*)(void*,const Unk_Vec4&)>(*(void**)player,0xbb8)(player,sub_07dcbe0((NdGameObject*)n))))
            transition(s,g_15884f0);
    }
    return true;
}

// @func 0x00275080 sym=_ZN11Unk_149af78D2Ev
// @func 0x00275090 sym=_ZN11Unk_149af78D0Ev
Unk_149af78::~Unk_149af78() {}

// @func 0x002750a0
void Unk_149af78::OnEnter()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    auto n=s->m_pOwner;
    slot<void>(n,0xe70,false);
    sub_019d870(ctrl8(n),0.9f);
    restart=s->sub_02743a0();
}

// @func 0x00275100
void Unk_149af78::OnExit() { slot<void>(GetNpc(),0xe70,true); }

// @func 0x00275120
bool Unk_149af78::Eval()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    // Q14: two transition calls; one call on a nested conditional computes &m_fsm once instead of
    // per branch as the image does.
    if (!slot<bool>(ctrl8(GetNpc()),0x60)) {
        if (restart) transition(s,g_1588508);
        else transition(s,s->sub_0274530()?g_1588520:g_15884c0);
    }
    return true;
}

// @func 0x002751a0 sym=_ZN11Unk_149afc0D2Ev
// @func 0x002751b0 sym=_ZN11Unk_149afc0D0Ev
Unk_149afc0::~Unk_149afc0() {}

// @func 0x002751c0
void Unk_149afc0::OnEnter()
{
    auto n=GetNpc();
    auto e=sub_0136ea0(n,false);
    if (!e || !at<void*>(n,0x1000)) return;
    Unk_MeleeAdvanceConfig params;
    params.m_pSettings=at<const Unk_MeleeAdvanceSettings*>(n,0x1000);
    // Q14: the handle is built in a local and stored once (the image stores both words after the
    // branches), and pos is copied before the call (as in sub_0274a10).
    Unk_ProcessHandle h;
    h.m_pRec=NULL;
    h.m_id=0;
    if (auto p=resolve(e,0x38)) {
        h.m_pRec=p->m_pHandle;
        h.m_id=p->field_8c;
    }
    params.m_hTarget=h;
    auto pos=position(n);
    const Unk_Vec4 copy=pos;
    sub_06d1f90(n,&copy,4.f);
    runner(n)->sub_010df00(n);
    auto b=CreateMeleeAdvanceBehavior(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00275320
void Unk_149afc0::OnExit()
{
    auto n=GetNpc();
    at<void*>(n,0x1000)=nullptr;
    runner(n)->DestroyChildBehavior(n);
    auto layer=sub_09fad80(sub_07dcc00((NdGameObject*)n));
    if (sub_09ccfd0(layer,0xddd0db46)) sub_09cd8e0(layer,0xddd0db46,nullptr,-1.f);
}

// @func 0x00275390
bool Unk_149afc0::Eval()
{
    auto s=(InfectedAmbushSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    if (!silent(n)) sub_0132e00(0x9bc159ad,chr(n),0xd64c5ad9);
    if (!b || finished(b)) transition(s,g_1588508);
    if (!s->sub_0274530()) transition(s,g_1588508);
    return true;
}

// @func 0x00275440 sym=_ZN11Unk_149b008D2Ev
// @func 0x00275450 sym=_ZN11Unk_149b008D0Ev
Unk_149b008::~Unk_149b008() {}

// @func 0x00275460
void Unk_149b008::OnEnter() {}

// @func 0x00275470
bool Unk_149b008::Eval() { return 0; }

// @func 0x00275480 sym=_GLOBAL__sub_I_tu_0304.cpp
U32 g_15884a0;
U32 g_15884a4;
U32 g_15884a8;
U32 g_15884ac;
U32 g_15884b0;
U32 g_15884b4;
U32 g_15884b8;
static struct Unk_Init15884a0 {
    Unk_Init15884a0() {
        g_15884a0 = 0;
        g_15884a4 = 150;
        g_15884a8 = 300;
        g_15884ac = 300;
        g_15884b0 = 600;
        g_15884b4 = 300;
        g_15884b8 = 300;
    }
} s_init15884a0;
Unk_SkillStateDesc g_1588508(sub_0274540,"Move",3);
Unk_SkillStateDesc g_15884c0(sub_0274580,"Lurk",3);
Unk_SkillStateDesc g_15884d8(sub_02745e0,"PeekStart",3);
Unk_SkillStateDesc g_15884f0(sub_0274640,"PeekEnd",3);
Unk_SkillStateDesc g_1588520(sub_02746a0,"MeleeCharge",3);
Unk_SkillStateDesc g_1588538(sub_0274700,"Exit",3);
