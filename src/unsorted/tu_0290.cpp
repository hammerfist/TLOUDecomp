// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 290, 0x0261e10..0x0262daa, 40 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

void* sub_0898540(void*);
void sub_0869e40(Character*,void*);
static void* controller48(Unk_Npc* n) {
    return at<void*>(at<void*>(at<void*>(n,0x610),8),0x48);
}

// Vtable 0x1499510
class TurretSkill : public Unk_Skill {
public:
    TurretSkill();
    ~TurretSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    Unk_SMathVec4 point,direction;
    Unk_SsAction action;
    U8 flags;
};

// Vtable 0x14995e0
class Unk_14995e0 : public Unk_SkillState {
public:
    Unk_14995e0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14995e0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
};

// Vtable 0x1499638
class Unk_1499638 : public Unk_SkillState {
public:
    Unk_1499638(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499638() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1499690
class Unk_1499690 : public Unk_SkillState {
public:
    Unk_1499690(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499690() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1587ef8;   // Idle
extern Unk_SkillStateDesc g_1587f10;   // Shoot
extern Unk_SkillStateDesc g_1587f28;   // Script

// @func 0x00261e10
TurretSkill::TurretSkill() : Unk_Skill("TurretSkill")
{
    sub_076e9c0(&action);
    memset(&point,0,sizeof point);
    memset(&direction,0,sizeof direction);
    flags&=~7;
}

// @func 0x00261e60
const char* TurretSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x00261e90
bool sub_0261e90(TurretSkill*,Unk_Npc* n)
{
    if (!at<void*>(n,0x1070) || !at<U32>(n,0x1078)) return false;
    resolve(n,0x1070);
    if (!Unk_ProcessFromHandle(at<Unk_ProcessHandle>(n,0x1070))) return false;
    return sub_0898540((U8*)Unk_ProcessFromHandle(at<Unk_ProcessHandle>(n,0x1070))+0xa04)!=nullptr;
}

// @func 0x00262040
bool TurretSkill::Think(Unk_Npc* n) { return sub_0261e90(this,n); }

// @func 0x00262050
void TurretSkill::OnEnter(Unk_Npc* n)
{
    runner(n)->DestroyChildBehavior(n);
    auto p=Unk_ProcessFromHandle(at<Unk_ProcessHandle>(n,0x1070));
    {
        Unk_LookAimMode_1494eb0 look{};   // value-initialized: the object is zeroed before the constructor runs
        sub_00ac0f0(chr(n),"",0,"",&look,0,-1.f);
    }
    alignas(16) U8 params[0xc0]={};
    sub_0a7b8e0((BoundFrame*)params);
    at<float>(params,0x7c)=1;
    at<U32>(params,0xa4)=1;
    at<float>(params,0xac)=0.2f;
    at<U8>(params,0xb4)=8;
    auto handle=(U8*)p+0xa04;
    sub_0869e40(chr(n),sub_0898540(handle));
    auto controller=controller48(n);
    slot<void>(controller,0xa8,sub_0898540(handle),params);
    transition(this,g_1587ef8);
}

// @func 0x00262220
void sub_0262220(TurretSkill* skill) { transition(skill,g_1587ef8); }

// @func 0x00262240
void TurretSkill::vf_48(Unk_Npc* n) { flags|=1; }

// @func 0x00262250
void TurretSkill::OnExit(Unk_Npc* n) { flags&=~5; }

// @func 0x00262260
bool TurretSkill::vf_30(Unk_Npc* n) { return !(flags&1) && sub_0261e90(this,n) && sub_0253a80(); }

// @func 0x002622a0
void TurretSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    if (auto b=child(n)) slot<void>(b,0x20,n,event);
    auto args=event->m_params;
    switch (event->m_message) {
    case 0xed6ecf97: flags|=2; break;
    case 0xb9592b59: flags&=~2; break;
    case 0xd0fd75b5: sub_076ec60(&action); break;
    case 0xd394ceba:
        if (event->m_numParams<=0) break;
        sub_076ec60(&action);
        at<U8>(&event->m_response,0)=1;
        event->m_response.m_type=1;
        point=Unk_AsBoxed(event->m_numParams>0?args:&g_17697c0)->GetAsPoint();
        if (event->m_numParams>=2) direction=Unk_AsBoxed(args+1)->GetAsVector();
        else memset(&direction,0,sizeof direction);
        flags|=4;
        if (event->m_numParams>=3)
            sub_076ea40(&action,event->m_senderRec,event->m_senderPid,sub_0becfa0(Unk_AsBoxed(args+2),0));
        break;
    case 0x9d792b5d: {
        at<U8>(&event->m_response,0)=0;
        event->m_response.m_type=1;
        if (event->m_numParams<3) break;
        auto pos=_mm_loadu_ps((float*)args[0].m_value);
        U32 value=args[1].m_value,kind=args[2].m_value;
        auto object=slot<void*>(n,0x718);
        if (!object) break;
        auto origin=slot<Unk_Vec4>(object,0x728);
        alignas(16) U8 data[0xa0]={};
        at<__m128>(data,0x10)=pos-origin.m;
        at<Unk_ProcessHandleRec*>(data,0x20)=at<Unk_ProcessHandleRec*>(n,0x78);
        at<U32>(data,0x28)=at<U32>(n,0x8c);
        at<U32>(data,0x40)=at<U32>(data,0x44)=value;
        _mm_storeu_ps((float*)(data+0x48),_mm_setr_ps(0,1,100,1));
        at<U16>(data,0x58)=kind==2?0x2024:0x24;
        at<float>(data,0x7c)=1;
        slot<void>(object,0x6d0,0,data);
        slot<void>(controller48(n),0x100);
        at<U8>(&event->m_response,0)=1;
        event->m_response.m_type=1;
        break;
    }
    }
    if (auto state=m_fsm.m_pState) slot<void>(state,0x38,n,this,event);
}

// @func 0x002625e0
void TurretSkill::vf_80() {}

// @func 0x002625f0
void sub_02625f0(void*,Unk_Npc* n,const void* pos,const void* dir,bool flag)
{
    auto p=Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(n,0x1070));
    slot<void>(p,0x7a0,pos,dir,flag);
    auto controller=controller48(n);
    slot<void>(controller,0x120,Unk_ProcessFromHandle(at<Unk_ProcessHandle>(n,0x1070)));
}

// @func 0x00262730
void sub_0262730(void*,Unk_Npc* n)
{
    auto p=Unk_ProcessFromHandleNoCheck(at<Unk_ProcessHandleRec*>(n,0x1070));
    at<U8>(p,0x9f8)&=~0x20;
}

// @func 0x002627a0
bool sub_02627a0(void*,Unk_Npc* n,bool force)
{
    auto ctrl=slot<void*>(at<void*>(n,0x610),0x40);
    auto state=at<void*>(n,0xf60);
    if (!force) {
        I32 code=slot<I32>(state,0x20,0);
        if (code!=3) {
            if (code==5 && !slot<bool>(ctrl,0xb8)) slot<void>(n,0xa08);
            return false;
        }
    }
    bool allowed;
    {
        Unk_NpcManagerAccessB access;
        allowed=sub_00d3900(access.m_pMgr,chr(n));
    }
    if (!allowed) return false;
    // Q14: the mode is narrowed to U8 (12 and 15 fit) to get the original's byte select and movzx.
    if (slot<I32>(state,0x28,(U8)(force?15:12))==3) slot<void>(controller48(n),0x100);
    return true;
}

// @func 0x002628d0
Unk_SkillState* sub_02628d0(const Unk_SkillStateDesc* d,void*) { return new Unk_14995e0(d); }

// @func 0x00262910
Unk_SkillState* sub_0262910(const Unk_SkillStateDesc* d,void*) { return new Unk_1499638(d); }

// @func 0x00262950
void sub_0262950(TurretSkill* skill) { transition(skill,g_1587f10); }

// @func 0x00262970
Unk_SkillState* sub_0262970(const Unk_SkillStateDesc* d,void*) { return new Unk_1499690(d); }

// @func 0x002629b0
void sub_02629b0(TurretSkill* skill) { transition(skill,g_1587f28); }

// @func 0x002629d0 sym=_ZN11TurretSkillD2Ev
// @func 0x002629f0 sym=_ZN11TurretSkillD0Ev
TurretSkill::~TurretSkill() {}

// @func 0x00262a20
U32 TurretSkill::vf_70() { return 0xa0; }

// @func 0x00262a30 sym=_ZN11Unk_14995e0D2Ev
// @func 0x00262a40 sym=_ZN11Unk_14995e0D0Ev
Unk_14995e0::~Unk_14995e0() {}

// @func 0x00262a50
void Unk_14995e0::OnEnter() { sub_0262730(m_pOwner,GetNpc()); }

// @func 0x00262ac0
void Unk_14995e0::OnExit() {}

// @func 0x00262ad0
bool Unk_14995e0::Eval()
{
    auto s=(TurretSkill*)m_pOwner;
    auto n=GetNpc();
    auto e=sub_009c740(chr(n));
    if ((at<U16>(n,0xcd8)&16) && (s->flags&4)) transition(s,g_1587f28);
    else if (e && sub_020d100(e)) transition(s,g_1587f10);
    return true;
}

// @func 0x00262b40
void Unk_14995e0::vf_38() {}

// @func 0x00262b50
void Unk_14995e0::vf_40() {}

// @func 0x00262b60 sym=_ZN11Unk_1499638D2Ev
// @func 0x00262b70 sym=_ZN11Unk_1499638D0Ev
Unk_1499638::~Unk_1499638() {}

// @func 0x00262b80
void Unk_1499638::OnEnter() {}

// @func 0x00262b90
void Unk_1499638::OnExit() {}

// @func 0x00262ba0
bool Unk_1499638::Eval()
{
    auto s=(TurretSkill*)m_pOwner;
    auto n=GetNpc();
    auto e=sub_009c740(chr(n));
    if ((at<U16>(n,0xcd8)&16) && (s->flags&4)) transition(s,g_1587f28);
    else if (e && sub_020d100(e)) {
        auto pos=sub_086b5d0(chr(n));
        Unk_Vec4 zero=_mm_setzero_ps();
        sub_02625f0(s,n,&pos,&zero,false);
        sub_02627a0(s,n,false);
    } else transition(s,g_1587ef8);
    return true;
}

// @func 0x00262c50 sym=_ZN11Unk_1499690D2Ev
// @func 0x00262c60 sym=_ZN11Unk_1499690D0Ev
Unk_1499690::~Unk_1499690() {}

// @func 0x00262c70
void Unk_1499690::OnEnter() {}

// @func 0x00262c80
void Unk_1499690::OnExit() { sub_076ec60(&((TurretSkill*)m_pOwner)->action); }

// @func 0x00262ca0
bool Unk_1499690::Eval()
{
    auto s=(TurretSkill*)m_pOwner;
    auto n=GetNpc();
    if (!(at<U16>(n,0xcd8)&16)) transition(s,g_1587ef8);
    else {
        sub_02625f0(s,n,&s->point,&s->direction,at<U8>(s,0xc4)&2);
        if (s->flags&2) sub_02627a0(s,n,true);
    }
    return true;
}

// @func 0x00262d20 sym=_GLOBAL__sub_I_tu_0290.cpp
U32 g_1587ee8;
U32 g_1587eec;
U32 g_1587ef0;
U32 g_1587ef4;
static struct Unk_Init1587ee8 {
    Unk_Init1587ee8() {
        g_1587ee8 = 0;
        g_1587eec = 150;
        g_1587ef0 = 300;
        g_1587ef4 = 300;
    }
} s_init1587ee8;
Unk_SkillStateDesc g_1587ef8(sub_02628d0,"Idle",3);
Unk_SkillStateDesc g_1587f10(sub_0262910,"Shoot",3);
Unk_SkillStateDesc g_1587f28(sub_0262970,"Script",3);
