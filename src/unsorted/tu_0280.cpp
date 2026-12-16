// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 280, 0x0250c10..0x0251d39, 45 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/behavior-controller.h"

// Vtable 0x1497e68
class InfectedSearchSkill : public Unk_Skill {
public:
    InfectedSearchSkill();
    ~InfectedSearchSkill() override;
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
    U32 count;
    I32 start;
    alignas(16) Unk_SMathVec4 point;
    U8 flags;
    float sub_0250f50(void*,U32);
};

// Vtable 0x1497f38
class Unk_1497f38 : public Unk_SkillState {
public:
    Unk_1497f38(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497f38() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1497f80
class Unk_1497f80 : public Unk_SkillState {
public:
    Unk_1497f80(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497f80() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1497fc8
class Unk_1497fc8 : public Unk_SkillState {
public:
    Unk_1497fc8(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497fc8() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1498010
class Unk_1498010 : public Unk_SkillState {
public:
    Unk_1498010(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498010() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_15879e0;   // StartSearch
extern Unk_SkillStateDesc g_15879f8;   // SearchCanvass
extern Unk_SkillStateDesc g_1587a10;   // SearchMove
extern Unk_SkillStateDesc g_1587a28;   // Listen

// @func 0x00250c10
InfectedSearchSkill::InfectedSearchSkill() : Unk_Skill("InfectedSearchSkill")
{
    count=0;
    start=0;
    flags&=~3;
}

// @func 0x00250c50
bool InfectedSearchSkill::Think(Unk_Npc* n)
{
    auto e=UpdateCurrentEntity(n,true);
    return e && (at<U8>(e,0x1fd)&0x40);
}

// @func 0x00250c80
void InfectedSearchSkill::OnEnter(Unk_Npc* n)
{
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) sub_086a250((Unk_NavCharacter*)n,1,-1);
    auto ctrl=at<void*>(m_pOwner,0xf18);
    at<U32>(ctrl,0x840)=(at<U16>(m_pOwner,0x452c)>>6)&1;
    at<U8>(config(n),0)|=4;
    slot<void>(n,0xe98,1);
    count=0;
    start=ticks(n);
    flags&=~1;
    transition(this,g_15879e0);
}

// @func 0x00250d70
void sub_0250d70(InfectedSearchSkill* s,I32 mode)
{
    auto n=s->m_pOwner;
    auto ctrl=at<void*>(n,0xf18);
    at<I32>(ctrl,0x840)=(at<U16>(n,0x452c)&0x40)?1:mode;
}

// @func 0x00250da0
void sub_0250da0(InfectedSearchSkill* skill) { transition(skill,g_15879e0); }

// @func 0x00250dc0
bool InfectedSearchSkill::vf_30(Unk_Npc* n) { return !(flags&1) && sub_0253a80(); }

// @func 0x00250de0
void InfectedSearchSkill::OnExit(Unk_Npc* n)
{
    auto& bits=at<U16>(m_pOwner,0x452c);
    if (bits&0x40) bits&=~0x40;
}

// @func 0x00250e00
void InfectedSearchSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00250e10
void InfectedSearchSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    auto def=(void*)sub_0133640(chr(n));
    if (event->m_message==0xc64ea670) {
        auto value=event->m_numParams>0?event->m_params:&g_17697c0;
        point=Unk_AsBoxed(value)->GetAsPoint();
        flags|=2;
        transition(this,g_1587a28);
    } else if (event->m_message==0x7b16eafd) {
        float a=at<float>(def,0x104),b=at<float>(def,0x108);
        if (event->m_numParams>0) {
            auto anim=sub_07dcc00((NdGameObject*)n);
            if (auto entry=sub_09f99e0(anim,event->m_params[0].m_value)) {
                float t=sub_09dc500(entry);
                a+=t;
                b+=t;
            }
        }
        sub_0138050(n,a,b);
    }
}

// @func 0x00250f20
void sub_0250f20(InfectedSearchSkill* skill) { transition(skill,g_1587a28); }

// @func 0x00250f40
I32 InfectedSearchSkill::vf_b8(void* a,void* b,void* c,void* d) { return 0x1; }

// @func 0x00250f50
float InfectedSearchSkill::sub_0250f50(void*,U32 mode)
{
    // Slot +0x90 consumes edx. Kept separate as in InfectedFollowSkill.
    auto n=m_pOwner;
    float v=sub_0135d10(chr(n),mode);
    float scale=(at<U8>(n,0x452c)&0x40)?at<float>((void*)sub_0133640(chr(n)),0x24):1.0f;
    return v*scale;
}

// @func 0x00250fa0
const char* InfectedSearchSkill::GetStateName() { return stateName(this,"<no-state>"); }

// @func 0x00250fd0
void InfectedSearchSkill::vf_80() {}

// @func 0x00250fe0
bool sub_0250fe0(Unk_Skill* s,const I32* interval)
{
    auto n=s->m_pOwner;
    auto e=UpdateCurrentEntity(n,true);
    if (!e) return false;
    Unk_AiFrame stamp;
    stamp.m_value=at<I32>(e,0x54);
    return sub_020c9f0(e,stamp).m_value<=*interval && !slot<bool>(slot<void*>(at<void*>(n,0x610),0x30),0x1f0);
}

// @func 0x00251050
void sub_0251050(Unk_Skill* s,Unk_AiEntity* e)
{
    auto n=s->m_pOwner;
    if (e) at<U8>(e,0x1fe)|=8;
    sub_0132e00(0xa202f18e,chr(n),0x6299e3f0);
}

// @func 0x00251080
Unk_SkillState* sub_0251080(const Unk_SkillStateDesc* d,void*) { return new Unk_1497f38(d); }

// @func 0x002510c0
Unk_SkillState* sub_02510c0(const Unk_SkillStateDesc* d,void*) { return new Unk_1497f80(d); }

// @func 0x00251100
void sub_0251100(InfectedSearchSkill* skill) { transition(skill,g_15879f8); }

// @func 0x00251120
Unk_SkillState* sub_0251120(const Unk_SkillStateDesc* d,void*) { return new Unk_1497fc8(d); }

// @func 0x00251160
void sub_0251160(InfectedSearchSkill* skill) { transition(skill,g_1587a10); }

// @func 0x00251180
Unk_SkillState* sub_0251180(const Unk_SkillStateDesc* d,void*) { return new Unk_1498010(d); }

// @func 0x002511c0 sym=_ZN19InfectedSearchSkillD2Ev
// @func 0x002511e0 sym=_ZN19InfectedSearchSkillD0Ev
InfectedSearchSkill::~InfectedSearchSkill() {}

// @func 0x00251210
bool InfectedSearchSkill::vf_58() { return 0; }

// @func 0x00251220 sym=_ZN11Unk_1497f38D2Ev
// @func 0x00251230 sym=_ZN11Unk_1497f38D0Ev
Unk_1497f38::~Unk_1497f38() {}

// @func 0x00251240
void Unk_1497f38::OnEnter()
{
    auto n=GetNpc();
    sub_0137310(n,false);
    sub_0869fc0(chr(n),-1);
}

// @func 0x00251270
bool Unk_1497f38::Eval()
{
    auto s=m_pOwner;
    auto n=s->m_pOwner;
    if (sub_086b810((Unk_NavCharacter*)n)) {
        Unk_AiProcessHandle targets[8];
        auto pos=position(n);
        Unk_AiVec4 sphere(_mm_blend_ps(pos.m,_mm_set1_ps(15),8));
        RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
        U32 count=g_161f5c0->sub_06e1810(sphere,targets,8,at<U8>(n,0x178));
        bool canvass=at<float>((void*)sub_0133640(chr(n)),0xe4)>0;
        for (U32 i=0;canvass && i<count;++i) {
            auto npc=sub_0095ba0(resolve(targets+i,0));
            if (npc && sub_00a07a0(npc)==8) {
                auto skill=(Unk_Skill*)sub_00ac0e0((Process*)npc);
                auto state=skill->m_fsm.m_pState;
                if (state && state->field_10==(void*)&g_15879f8) canvass=false;
            }
        }
        transition(s,canvass?g_15879f8:g_1587a10);
    } else {
        I32 elapsed=ticks(n)-field_18;
        if (sub_0250fe0(s,&elapsed)) transition(s,g_1587a28);
    }
    return true;
}

// @func 0x002515c0 sym=_ZN11Unk_1497f80D2Ev
// @func 0x002515d0 sym=_ZN11Unk_1497f80D0Ev
Unk_1497f80::~Unk_1497f80() {}

// @func 0x002515e0
void Unk_1497f80::OnEnter()
{
    auto n=GetNpc();
    auto e=UpdateCurrentEntity(n,true);
    auto def=(void*)sub_0133640(chr(n));
    sub_0137310(n,false);
    at<U32>(at<void*>(n,0xf18),0x840)=1;
    BehaviorInfectedCanvass::Params params;
    params.point=e?sub_020cc60(e):Unk_Vec4(_mm_setzero_ps());
    // Q14: the image updates bit 0 of the flags byte as a 1-bit field (and 0xfe, or); the
    // header's 3-bit `flags` field would mask all three bits, so the byte is written here.
    at<U8>(&params,0x38)=(at<U8>(&params,0x38)&~1)|(e!=nullptr);
    params.radius=at<float>(def,0xe8);
    params.duration=at<float>(def,0xe4);
    startChild<BehaviorInfectedCanvass>(n,params);
}

// @func 0x002516d0
void Unk_1497f80::OnExit()
{
    auto n=GetNpc();
    auto ctrl=at<void*>(n,0xf18);
    at<U32>(ctrl,0x840)=(at<U16>(n,0x452c)>>6)&1;
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00251710
bool Unk_1497f80::Eval()
{
    auto s=m_pOwner;
    if (!active(s->m_pOwner,0xa11a0243)) transition(s,g_1587a10);
    else {
        I32 start=field_18;   // Q14: read before the clock, as the image orders the two loads
        I32 elapsed=ticks(GetNpc())-start;
        if (sub_0250fe0(s,&elapsed)) transition(s,g_1587a28);
    }
    return true;
}

// @func 0x00251800 sym=_ZN11Unk_1497fc8D2Ev
// @func 0x00251810 sym=_ZN11Unk_1497fc8D0Ev
Unk_1497fc8::~Unk_1497fc8() {}

// @func 0x00251820
void Unk_1497fc8::OnEnter()
{
    auto n=GetNpc();
    auto def=(void*)sub_0133640(chr(n));
    sub_0137310(n,false);
    sub_0135bc0(n,"search");
    sub_0137fd0(n,0xadb6a29,at<U32>(def,0x128));
    float t=at<float>(def,0x108);
    sub_0138050(n,t,t);
    BehaviorSearch::Params params;
    params.field_04_4=0;
    params.field_08=1;
    params.field_04_0=1;
    startChild<BehaviorSearch>(n,params);
}

// @func 0x00251910
void Unk_1497fc8::OnExit()
{
    auto n=GetNpc();
    sub_0135bc0(n,"no-change");
    sub_0138050(n,0,0);
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00251960
bool Unk_1497fc8::Eval()
{
    auto s=(InfectedSearchSkill*)m_pOwner;
    auto n=GetNpc();
    if (active(n,0xb64f0905)) {
        I32 start=field_18;   // Q14: read before the clock, as the image orders the two loads
        I32 elapsed=ticks(GetNpc())-start;
        if (sub_0250fe0(s,&elapsed)) transition(s,g_1587a28);
    } else {
        if (!silent(n)) sub_0132e00(0x83efef50,chr(n),0x6299e3f0);
        if (sub_0137fb0(n)) sub_0137fd0(n,0,0);
        ++s->count;
        auto skill=(InfectedSearchSkill*)m_pOwner;
        auto npc=skill->m_pOwner;
        auto def=(void*)sub_0133640(chr(npc));
        float limit=at<float>(def,0xe0);
        bool stop;
        if (limit==0) stop=true;
        else if (limit<0) stop=false;
        else {
            // Q14: the values are read into locals in the image's load order.
            float minTime=at<float>(def,0xdc);
            I32 start=skill->start;
            U32 count=skill->count;
            int now=ticks(npc);
            U32 minCount=at<U32>(def,0xec);
            stop=(now>=start+int(minTime*300.f) && count>=minCount) ||
                (now>=start+int(limit*300.f) && count>=minCount);
        }
        if (stop) {
            sub_0251050(s,UpdateCurrentEntity(n,true));
            s->vf_48(n);
        } else transition(s,g_15879e0);
    }
    return true;
}

// @func 0x00251b60 sym=_ZN11Unk_1498010D2Ev
// @func 0x00251b70 sym=_ZN11Unk_1498010D0Ev
Unk_1498010::~Unk_1498010() {}

// @func 0x00251b80
void Unk_1498010::OnEnter()
{
    auto s=(InfectedSearchSkill*)m_pOwner;
    auto n=s->m_pOwner;
    BehaviorInfectedListen::Params params;
    params.field_29=(s->flags&2)!=0;
    params.m_pos=s->point;
    params.field_24=1;
    startChild<BehaviorInfectedListen>(n,params);
}

// @func 0x00251c10
void Unk_1498010::OnExit()
{
    auto s=(InfectedSearchSkill*)m_pOwner;
    auto n=GetNpc();
    s->flags&=~2;
    runner(n)->DestroyChildBehavior(n);
}

// @func 0x00251c30
bool Unk_1498010::Eval()
{
    auto s=m_pOwner;
    if (!active(s->m_pOwner,0x21aed58)) transition(s,g_15879e0);
    return true;
}

// @func 0x00251c90 sym=_GLOBAL__sub_I_tu_0280.cpp
U32 g_15879d0;
U32 g_15879d4;
U32 g_15879d8;
U32 g_15879dc;
static struct Unk_Init15879d0 {
    Unk_Init15879d0() {
        g_15879d0 = 0;
        g_15879d4 = 150;
        g_15879d8 = 300;
        g_15879dc = 300;
    }
} s_init15879d0;
Unk_SkillStateDesc g_15879e0(sub_0251080,"StartSearch",3);
Unk_SkillStateDesc g_15879f8(sub_02510c0,"SearchCanvass",3);
Unk_SkillStateDesc g_1587a10(sub_0251120,"SearchMove",3);
Unk_SkillStateDesc g_1587a28(sub_0251180,"Listen",3);
