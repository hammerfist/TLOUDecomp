// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 303, 0x0272eb0..0x0273e4e, 23 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include <stdio.h>
float sub_1085fb0(float,I32,I32);
static char g_1588420[128];
// Original vf_b0 takes n in rsi, kept separately from the no-argument base slot.
// The original GetStateName similarly receives n. Use the skill owner for this override.

// Vtable 0x149ad00
class IdleSkill : public Unk_Skill {
public:
    IdleSkill();
    ~IdleSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    const char* GetStateName() override;
    I32 state,start;
    float delay;
    bool stopped;
    void vf_b0(Unk_Npc* n) override;
    void sub_0273030(Unk_Npc*);
    bool sub_0273320(Unk_Npc*);
    bool sub_02735c0(Unk_Npc*);
    bool sub_0273610(Unk_Npc*);
    bool sub_0273640(Unk_Npc*);
    const char* sub_0273750(Unk_Npc*);
    void sub_02738b0(Unk_Npc*,I32);
    void sub_02738d0(Unk_Npc*);
    void sub_02739a0(Unk_Npc*);
    bool sub_0273d10(Unk_Npc*);
    void sub_0273d50(Unk_Npc*,const Unk_Vec4*);
    void sub_0273dd0(Unk_Npc*);
};


// @func 0x00272eb0
IdleSkill::IdleSkill() : Unk_Skill("IdleSkill")
{
    state=1;
    start=0;
    delay=0;
    stopped=false;
}

// @func 0x00272f00
bool IdleSkill::Think(Unk_Npc* n) { return true; }

// @func 0x00272f10
void IdleSkill::OnEnter(Unk_Npc* n)
{
    state=1;
    stopped=false;
    if (at<U8>(n,0x494)&2) {
        Unk_BuddyLookAimMode look;
        sub_00ac0f0(chr(n),"",0,"",&look,0,-1.f);
    } else {
        Unk_LookAimMode_1494eb0 look{};   // value-initialized: the object is zeroed before the constructor runs
        sub_00ac0f0(chr(n),"",0,"",&look,0,-1.f);
    }
    at<U8>(config(n),0)|=4;
    if (!sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850))) sub_0869fc0(chr(n),-1.f);
}

// @func 0x00273020
void IdleSkill::vf_b0(Unk_Npc* n) { sub_0273030(n); }

// @func 0x00273030
void IdleSkill::sub_0273030(Unk_Npc* n)
{
    at<U8>(config(n),0)|=4;
    if (sub_009f880(chr(n))) {
        auto zone=sub_00b8630(chr(n));
        auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
        auto local=sub_08695f0((Process*)n);
        Unk_Vec4 world=UnkQ_Rotate(parent->m_rot.m,local.m)+parent->m_pos.m;
        if (sub_0860500(zone,&world,nullptr,0.5f)) {
            sub_02739a0(n);
            return;
        }
    }
    sub_02738d0(n);
}

// @func 0x00273200
bool IdleSkill::vf_30(Unk_Npc* n)
{
    mode(n,2*slot<U8>(n,0xc48));
    if (stopped) return false;
    if (U32(sub_0649970())<=1) {
        auto buddy=at<void*>(n,0xf78);
        if (buddy && at<void*>(buddy,0)) sub_01b7180(at<void*>(buddy,0),chr(n));
    }
    switch (state) {
    case 1: return sub_0273320(n);
    case 2: return sub_0273610(n);
    case 3: return sub_02735c0(n);
    case 4: return sub_0273640(n);
    default: return false;
    }
}

// @func 0x00273320
bool IdleSkill::sub_0273320(Unk_Npc* n)
{
    if (!sub_009f880(chr(n)) || (sub_0273d10(n) && !slot<bool>(n,0x9b0,0))) {
        start=ticks(n);
        sub_0273030(n);
        return true;
    }
    if (state!=1) return true;
    auto e=sub_009c740(chr(n));
    if (!e || sub_020d100(e)) return true;
    auto target=sub_020b6c0(e,sub_020cc60(e));
    auto d=target.m-position(n).m;
    auto axis=_mm_setr_ps(0,0,1,0);
    auto direction=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),axis);
    auto rot=at<BoundFrame>(n,0xd0).GetLocatorWs().m_rot;
    if (UnkV_Dot3(UnkQ_Rotate(rot.m,axis),direction)[0]<0.9f) {
        auto pos=sub_020b6c0(e,sub_020cc60(e));
        sub_0273d50(n,&pos);
    }
    return true;
}

// @func 0x002735c0
bool IdleSkill::sub_02735c0(Unk_Npc* n)
{
    auto ctrl=at<void*>(at<void*>(n,0x610),8);
    if (!slot<bool>(at<void*>(ctrl,0x20),0x60) && !sub_086b7d0((Unk_NavCharacter*)n)) sub_0273030(n);
    return true;
}

// @func 0x00273610
bool IdleSkill::sub_0273610(Unk_Npc* n)
{
    if (!sub_086b7d0((Unk_NavCharacter*)n)) sub_0273030(n);
    return true;
}

// @func 0x00273640
bool IdleSkill::sub_0273640(Unk_Npc* n)
{
    auto b=child(n);
    if (!b || finished(b)) sub_0273030(n);
    return true;
}

// @func 0x00273670
void IdleSkill::OnExit(Unk_Npc* n)
{
    runner(n)->DestroyChildBehavior(n);
    sub_086adc0((Unk_NavCharacter*)n,0);
}

// @func 0x002736a0
void IdleSkill::vf_48(Unk_Npc* n)
{
    if (auto b=child(n)) {
        // Q14: each argument occupies a separate slot with only type and payload cleared.
        Unk_BoxedValue param0, param1, param2, param3;
        param0.m_type = 0;
        param0.m_value = 0;
        param1.m_type = 0;
        param1.m_value = 0;
        param2.m_type = 0;
        param2.m_value = 0;
        param3.m_type = 0;
        param3.m_value = 0;
        sub_010e2b0(b, (Unk_BehaviorRunner*)n, 0x693a259d,
                    &param0, &param1, &param2, &param3);
    }
    stopped=true;
}

// @func 0x00273740
void IdleSkill::vf_50(Unk_Npc* n,Unk_Event* event) {}

// @func 0x00273750
const char* IdleSkill::sub_0273750(Unk_Npc* n)
{
    switch (state) {
    case 0: return "kStateInvalid";
    case 1: return "kStateIdle";
    case 2: return "kStateMove";
    case 3: return "kStateTurn";
    case 4: {
        auto b=child(n);
        if (!b) return "BehaviorUseCap - <unknown>";
        auto st=at<void*>(b,0x48);
        auto name=st?at<const char*>(at<void*>(st,0x10),8):nullptr;
        snprintf(g_1588420,128,"BehaviorUseCap - %s",name?name:"<unknown>");
        return g_1588420;
    }
    default: return "<unknown>";
    }
}

// @func 0x00273800
const char* IdleSkill::GetStateName() { return sub_0273750(m_pOwner); }

// @func 0x002738b0
void IdleSkill::sub_02738b0(Unk_Npc* n,I32 next)
{
    if (state!=next) {
        state=next;
        start=ticks(n);
    }
}

// @func 0x002738d0
void IdleSkill::sub_02738d0(Unk_Npc* n)
{
    sub_02738b0(n,2);
    auto target=at<Unk_Vec4>(n,0x110);
    auto zone=sub_00b8630(chr(n));
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    if (sub_0374d10(&target,zone,parent,1)) {
        Unk_NavMoveParams params={1.f,1};
        sub_08699c0(chr(n),&target,&params);
    } else sub_02739a0(n);
}

// @func 0x002739a0
void IdleSkill::sub_02739a0(Unk_Npc* n)
{
    sub_02738b0(n,1);
    delay=sub_0104ae0(0.5f,2.f);
    Unk_Vec4 normal=_mm_setr_ps(0,1,0,0);
    auto& frame=at<BoundFrame>(n,0xd0);
    auto direction=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    auto nav=sub_08681a0(chr(n));
    if (nav) {
        auto poly=sub_08991d0(&at<NavPolyHandle>(nav,8));
        if (poly) {
            Unk_Vec4 closest;
            auto point=at<Unk_Vec4>(n,0x110);
            sub_089c360(poly,&closest,&normal,point);
            auto right=UnkQ_Rotate(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(1,0,0,0));
            direction=_mm_permute_ps(right*_mm_permute_ps(normal.m,9)-normal.m*_mm_permute_ps(right,9),9);
        }
    }
    // The two or three random draws are observable. The original clears xmm0 before both trig calls.
    sub_0104ae0(0,6.2831853f);
    if (sub_0104ae0(0,1)<0.8f) sub_0104ae0(0,2.0734513f);
    auto axis=normal.m*_mm_set1_ps(sub_1085fb0(0,0,0));
    axis[3]=sub_1085fb0(0,1,0);
    axis*=UnkV_RsqrtNR(UnkV_Dot4(axis,axis));
    direction=UnkQ_Rotate(axis,direction);
    Unk_Vec4 target=slot<Unk_Vec4>(n,0x7f0).m+direction*_mm_set1_ps(10.f);
    sub_086aa70((Unk_NavCharacter*)n,&target,0);
}

// @func 0x00273d10
bool IdleSkill::sub_0273d10(Unk_Npc* n) { return delay>=0 && ticks(n)-start>=I32(delay*300.f); }

// @func 0x00273d50
void IdleSkill::sub_0273d50(Unk_Npc* n,const Unk_Vec4* pos)
{
    sub_02738b0(n,3);
    sub_086a6b0(chr(n),pos);
    auto here=at<Unk_Vec4>(n,0x110);
    Unk_NavMoveParams params={1.f,1};
    sub_0869710(chr(n),&here,&params);
}

// @func 0x00273dd0
void IdleSkill::sub_0273dd0(Unk_Npc* n) { sub_02738b0(n,4); }

// @func 0x00273e00 sym=_ZN9IdleSkillD2Ev
// @func 0x00273e20 sym=_ZN9IdleSkillD0Ev
IdleSkill::~IdleSkill() {}
