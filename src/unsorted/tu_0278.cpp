// Original path absent. game/ai/skill from neighbouring files and skill descriptors.
// TU 278, 0x024ea60..0x025062b, 36 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/startup.h"
#include "unk/memory.h"
// Same private declaration as TU 124.
class BehaviorShootStationary : public BehaviorFsm {
public:
    class TurnToFace : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~TurnToFace() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
    class Idle : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    static void* TypeFactory(void*,void*);
    ~BehaviorShootStationary() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    struct Params {
        Params(I32,I32,I32,bool);
        U32 m_typeId;
        I32 mode,limit;
        bool field_0c,field_0d;
        U8 a : 3;
        U8 b : 5;
        U8 c : 4;
        U8 d : 4;
    };
    explicit BehaviorShootStationary(const void*);
    void sub_010a450();
    void sub_010a4b0(Unk_Npc*);
    bool sub_010a560(Unk_Npc*);
    U32 sub_010a610(Unk_Npc*);
    void sub_010a670();
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    Params params;
    U32 initial;
    I32 last;
};

// Same private declaration as TU 137.
class BehaviorShootMoving : public BehaviorMoveTo
{
public:
    struct Params {
        Params();
        U32 m_typeId;
        BehaviorMoveTo::Params move;
        U8 a : 3;
        U8 b : 5;
        U8 c : 4;
        U8 d : 4;
        U8 field_e2;
    };
    explicit BehaviorShootMoving(const void* raw);
    ~BehaviorShootMoving() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void vf_30(Unk_BehaviorRunner*,void*) override;
    U8 a : 3;
    U8 b : 5;
    U8 c : 4;
    U8 d : 4;
    I32 frame;
    U8 field_140;
};


static void startStationary(Unk_Npc* n) {
    runner(n)->sub_010df00(n);
    BehaviorShootStationary::Params params(1,1,-1,false);
    params.field_0d=true;
    auto b=new BehaviorShootStationary(&params);
    runner(n)->ChangeChildBehavior(n,b);
}
static bool activateController(Unk_Npc* n) {
    if (!combatByte(n,0x18)) return false;
    auto ctrl=at<void*>(n,0x610);
    if (!ctrl) return false;
    auto part=slot<void*>(ctrl,0x40);
    if (!part || slot<bool>(part,0x60)) return false;
    bool need=!slot<void*>(n,0x720);
    if (need) sub_01be290(at<void*>(n,0xf28),0xa8677ca8);
    slot<void>(part,0x90,need);
    return true;
}

// Vtable 0x1497b88
class CombatSkill : public Unk_Skill {
public:
    CombatSkill();
    ~CombatSkill() override;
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
    bool stopped;
    I32 start;
    // The binary passes a second argument to slot +0x28 in rdx.
    // The current base class prototype lacks this output pointer.
    bool Think(Unk_Npc*,void**);
    bool eligible(Unk_Npc*,Unk_AiEntity*,Coordinator*);
    // Compatibility entry for callers with no output channel.
    bool Think(Unk_Npc* n) override {
        threats(n);
        auto e=sub_009c740(chr(n));
        return eligible(n,e,groupOf(n));
    }
};

// Vtable 0x1497c58
class Unk_1497c58 : public Unk_SkillState {
public:
    Unk_1497c58(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497c58() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    void vf_40() override;
    void sub_024fd30(Unk_Npc*);
};

// Vtable 0x1497cb0
class Unk_1497cb0 : public Unk_SkillState {
public:
    Unk_1497cb0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1497cb0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool started;
    U8 pad[16];
    bool sub_02503c0();
};

extern Unk_SkillStateDesc g_1587968;   // Combat
extern Unk_SkillStateDesc g_1587980;   // BackAway

// @func 0x0024ea60
CombatSkill::CombatSkill() : Unk_Skill("CombatSkill")
{
    start=0;
    stopped=false;
}

// @func 0x0024eaa0
const char* CombatSkill::GetStateName() { return stateName(this,"<no state>"); }

// @func 0x0024ead0
bool sub_024ead0(CombatSkill*,Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (!e || (!slot<bool>(n,0x740) && !combatByte(n,0x18)) || at<void*>(n,0x1000)) return false;
    if (combatByte(n,0x15)) {
        if (auto player=GetPlayer(0)) {
            if (slot<bool>(at<void*>(player,0x1088),0x2f8)) return false;
            if (slot<void*>(player,0x720) && slot<I32>(slot<void*>(player,0x720),0x6b8)<=49 &&
                !slot<bool>(player,0x750)) return false;
        }
    }
    if (specialCombat(n) && (at<U8>(e,0x1e4)&0x78)==0x78) return true;
    if (sub_024ec50(n)) return true;
    Unk_AiFrame limit;
    limit.m_value=I32(sub_00bb0f0(n)*300.f);
    if (sub_020d0c0(e,-1,limit)) return true;
    return sub_00a07a0(chr(n))==27 && sub_020c9f0(e,at<Unk_AiFrame>(e,0x78)).m_value<limit.m_value;
}

// @func 0x0024ec50
bool sub_024ec50(Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    if (!(at<U8>(config(n),0x20)&17)) return true;
    if (!e) return false;
    Unk_AiFrame limit;
    limit.m_value=I32(sub_00bb0f0(n)*300.f);
    if (!sub_020d0c0(e,-1,limit)) return false;
    auto player=sub_049c950(resolve(e,0x38));
    if (player && sub_0a7f180(player,0xc6766de4)) return true;
    auto post=GetAssignedPost(chr(n),7);
    if (!sub_06dab00(&post)) return false;
    auto dest=sub_06da820(&post);
    auto a=dest.m-predicted(e).m;
    auto postDistance=lengthFromSq(UnkV_Dot3(a,a)[0]);
    auto point=predicted(e);
    auto b=point.m-position(n).m;
    auto distance=lengthFromSq(UnkV_Dot3(b,b)[0]);
    float threshold=sub_00a07a0(chr(n))==23?4.5f:4.f;
    return postDistance>1.f && distance<threshold;
}

// @func 0x0024ef80
void sub_024ef80(CombatSkill*,Unk_Npc* n)
{
    auto g=groupOf(n);
    if (g->sub_01e2480(chr(n),7)) g->sub_01e3100(chr(n),7);
}

// @func 0x0024efc0 sym=_ZN11CombatSkill5ThinkEP7Unk_NpcPPv
bool CombatSkill::Think(Unk_Npc* n,void** out)
{
    threats(n);
    auto e=sub_009c740(chr(n));
    auto g=groupOf(n);
    Unk_AllocContext ctx={11};
    *out=sub_0c81190(1,&ctx);
    return eligible(n,e,g);
}

bool CombatSkill::eligible(Unk_Npc* n,Unk_AiEntity* e,Coordinator* g)
{
    if (sub_024ead0(this,n)) {
        if (!g) {
            if (sub_024ec50(n)) return true;
        } else if (!g->sub_01e2480(chr(n),1) || sub_00c14a0(chr(n)) || sub_024ec50(n)) {
            if ((g->sub_01e2480(chr(n),2) || g->sub_01e2480(chr(n),7)) && !combatByte(n,0x15))
                return true;
            if (!slot<void*>(n,0x850) && !sub_00a0760(n)) {
                if (request(g,n,7)) {
                    g->sub_01e3080(chr(n),7);
                    return true;
                }
                if (!sub_020c010(e,(Process*)n)) return true;
            }
            if (sub_024ec50(n)) return true;
        }
    }
    sub_024ef80(this,n);
    return false;
}

// @func 0x0024f150
void CombatSkill::OnEnter(Unk_Npc* n)
{
    auto e=sub_009c740(chr(n));
    threats(n);
    sub_00c0d00(chr(n),"",0,"",3);
    mode(n,2);
    sub_00c0e20(chr(n));
    at<U8>(config(n),0)|=4;
    previous=at<I32>(at<void*>(n,0xf18),0x840);
    mode(n,2);
    at<U8>(e,0x1ff)|=4;
    stopped=false;
    start=ticks(n);
    auto pack=slot<void*>(n,0x850);
    if (pack && at<U32>(pack,8)==0xac710204) transition(this,g_1587968);
    else if (at<I32>(e,0x48)==4) transition(this,g_1587968);
    else transition(this,g_1587980);
    if (sub_08682a0((Unk_NavCharacter*)n)!=1) {
        sub_0869fc0(chr(n),-1.f);
        sub_086a1d0(chr(n),1,-1);
    }
}

// @func 0x0024f2d0
void sub_024f2d0(CombatSkill* skill) { transition(skill,g_1587968); }

// @func 0x0024f2f0
void sub_024f2f0(CombatSkill* skill) { transition(skill,g_1587980); }

// @func 0x0024f310
void CombatSkill::vf_48(Unk_Npc* n) { stopped=true; }

// @func 0x0024f320
void CombatSkill::OnExit(Unk_Npc* n)
{
    // Q14: the slot is formed before the value is read (controller load first).
    U32& slot=at<U32>(at<void*>(n,0xf18),0x840);
    slot=previous;
    sub_00c0e30(chr(n));
    if (auto g=groupOf(n)) {
        g->sub_01e3170(chr(n),7);
        g->sub_01e3100(chr(n),10);
    }
    stopped=false;
}

// @func 0x0024f390
bool CombatSkill::vf_30(Unk_Npc* n)
{
    if (slot<bool>(g_156a488,0x50) && sub_00ade70(n) &&
        (combatByte(n,0x16) || combatByte(n,0x15)) && slot<void*>(n,0x718))
        slot<void>(slot<void*>(n,0x718),0x6d8,0);
    if (!sub_024ead0(this,n) || stopped) return false;
    auto e=sub_009c740(chr(n));
    auto list=threats(n);
    auto g=groupOf(n);
    if (specialCombat(n) && slot<bool>(slot<void*>(at<void*>(n,0x610),0x60),0x110)) {
        auto ctrl=slot<void*>(at<void*>(n,0x610),0x60);
        if (!ctrl || ticks(n)-slot<Unk_AiFrame>(ctrl,0xf0).m_value>1500)
            sub_00af940(chr(n),false,true);
    }
    if (slot<bool>(g_156a488,0x50) && e && specialTarget(e) && sub_020ec20(e)) {
        auto post=GetAssignedPost(chr(n),19);
        if (sub_06dab00(&post)) {
            sub_00b19d0((Process*)n,18);
            return false;
        }
    }
    if (g) {
        if (request(g,n,7)) g->sub_01e3080(chr(n),7);
        if (sub_00a1120(n) && !list->sub_0200350()) {
            if (!sub_01df0c0(g,chr(n))) {
                if (!slot<void*>(n,0x850)) sub_00af940(chr(n),false,false);
            } else if (sub_01df0c0(g,chr(n)) && at<I32>(n,0x5b0)>start && !sub_024ec50(n)) {
                auto post=GetAssignedPost(chr(n),1);
                if (sub_06dab00(&post)) {
                    sub_00b19d0((Process*)n,18);
                    return false;
                }
            }
        }
        if (sub_01df0c0(g,chr(n))) {
            int kind=combatInt(n,12);
            auto post=GetAssignedPost(chr(n),1);
            if (!sub_024ec50(n) && !list->sub_0200350() && sub_020c010(e,(Process*)n)) {
                bool valid=sub_06dab00(&post);
                if (sub_00b19d0((Process*)n,kind==1 || !valid?17:18)) return false;
            }
        }
    }
    if (controlAge(n)<=299) sub_009e330(n);
    return sub_0253a80();
}

// @func 0x0024f820
void CombatSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    forward(n,event);
    if (auto state=m_fsm.m_pState) slot<void>(state,0x38,n,this,event);
}

// @func 0x0024f880
void CombatSkill::vf_80() {}

// @func 0x0024f890
bool sub_024f890(Unk_Skill* s,Unk_Npc* n)
{
    auto nav=sub_08693c0((Unk_NavCharacter*)n);
    if (!sub_08991d0(&at<NavPolyHandle>(nav,8))) return false;
    auto pack=slot<void*>(n,0x850);
    if (pack && at<U32>(pack,8)==0xac710204) return false;
    auto e=sub_009c740(chr(n));
    if ((e && at<I32>(e,0x48)==4) || at<U8>(n,0x2a1f)) return false;
    auto post=GetAssignedPost(chr(n),7);
    if (!sub_06dab00(&post)) return false;
    transition(s,g_1587980);
    return true;
}

// @func 0x0024f950
Unk_SkillState* sub_024f950(const Unk_SkillStateDesc* d,void*) { return new Unk_1497c58(d); }

// @func 0x0024f990
Unk_SkillState* sub_024f990(const Unk_SkillStateDesc* d,void*) { return new Unk_1497cb0(d); }

// @func 0x0024f9d0 sym=_ZN11CombatSkillD2Ev
// @func 0x0024f9f0 sym=_ZN11CombatSkillD0Ev
CombatSkill::~CombatSkill() {}

// @func 0x0024fa20
U32 CombatSkill::vf_70() { return 0xa0; }

// @func 0x0024fa30
float CombatSkill::vf_90(Unk_Npc* pNpc, U32 key) { return 1.0f; }

// @func 0x0024fa40 sym=_ZN11Unk_1497c58D2Ev
// @func 0x0024fa50 sym=_ZN11Unk_1497c58D0Ev
Unk_1497c58::~Unk_1497c58() {}

// @func 0x0024fa60
void Unk_1497c58::OnEnter() { startStationary(GetNpc()); }

// @func 0x0024fae0
void Unk_1497c58::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x0024fb00
bool Unk_1497c58::Eval()
{
    auto n=GetNpc();
    auto e=sub_009c740(chr(n));
    if (slot<bool>(n,0x748)) {
        if (child(n)) sub_024fd30(n);
    } else activateController(n);
    if (lengthFromSq(horizontalSq(e))<4.f && !slot<void*>(n,0x850)) sub_00af940(chr(n),true,false);
    sub_024f890(m_pOwner,n);
    return true;
}

// @func 0x0024fd10
void Unk_1497c58::vf_38() {}

// @func 0x0024fd20
void Unk_1497c58::vf_40() {}

// @func 0x0024fd30
void Unk_1497c58::sub_024fd30(Unk_Npc* n)
{
    auto b=child(n);
    if (b && !finished(b)) return;
    if (b && g_15761d0[0x26b]) {
        const char* text;
        auto color=_mm_set1_ps(1.f);
        switch (at<U32>(b,12)) {
        case 0x9bd16fb9: text="Dammit, my fire failed..."; break;
        case 0xf0905fc8: text="Where'd he go?"; break;
        case 0x9923f56d: text="I'm out of ammo!"; break;
        case 0x1abfd9b7: text="Dammit, gotta get a better shot..."; break;
        default: text="That's odd..."; color=_mm_setr_ps(1,.5f,0,1); break;
        }
        I32 duration=300;
        sub_0037890(n,text,&duration,&color);
    }
    runner(n)->DestroyChildBehavior(n);
    startStationary(n);
}

// @func 0x0024ff60 sym=_ZN11Unk_1497cb0D2Ev
// @func 0x0024ff70 sym=_ZN11Unk_1497cb0D0Ev
Unk_1497cb0::~Unk_1497cb0() {}

// @func 0x0024ff80
void Unk_1497cb0::OnEnter()
{
    started=false;
    sub_02503c0();
}

// @func 0x0024ff90
void Unk_1497cb0::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x0024ffb0
bool Unk_1497cb0::Eval()
{
    auto s=m_pOwner;
    auto n=GetNpc();
    auto list=threats(n);
    auto e=sub_009c740(chr(n));
    if (!slot<bool>(n,0x748) && activateController(n)) return true;
    if (lengthFromSq(horizontalSq(e))<4.f && !slot<void*>(n,0x850)) sub_00af940(chr(n),true,false);
    if (!started) {
        if (!sub_02503c0()) transition(s,g_1587968);
        return true;
    }
    auto b=child(n);
    if (b && sub_0bebb00(at<void*>(b,0x18),0xba209099) && !finished(b)) {
        auto post=GetAssignedPost(chr(n),7);
        if (sub_06dab00(&post)) {
            auto pos=localPost(n,post);
            ((BehaviorMoveTo*)b)->sub_010c9c0(n,&pos,0);
            assignPost(n,post);
        }
        return true;
    }
    auto g=groupOf(n);
    if (list->sub_01ffc60() && !list->sub_0200350() && !sub_024ec50(n) &&
        (!g || sub_01df0c0(g,chr(n))) && e && sub_020c010(e,(Process*)n)) {
        sub_00b19d0((Process*)n,18);
        return false;
    }
    transition(s,g_1587968);
    return true;
}

// @func 0x002503c0
bool Unk_1497cb0::sub_02503c0()
{
    auto n=GetNpc();
    if (!sub_00c2390(chr(n),7)) return true;
    auto post=GetAssignedPost(chr(n),7);
    if (!sub_06dab00(&post)) return false;
    assignPost(n,post);
    BehaviorShootMoving::Params params;
    params.move.m_pos=localPost(n,post);
    params.move.field_94=2;
    params.move.field_4c=0;
    params.move.m_lookAim=Unk_LookAimMode_1494eb0();
    params.move.field_9c=1.f;
    params.move.field_44=params.move.field_48=-1.f;
    params.field_e2=1;
    startChild<BehaviorShootMoving>(n,params);
    started=true;
    return true;
}

// @func 0x002505c0 sym=_GLOBAL__sub_I_tu_0278.cpp
U32 g_1587958;
U32 g_158795c;
U32 g_1587960;
U32 g_1587964;
static struct Unk_Init1587958 {
    Unk_Init1587958() {
        g_1587958 = 0;
        g_158795c = 150;
        g_1587960 = 300;
        g_1587964 = 300;
    }
} s_init1587958;
Unk_SkillStateDesc g_1587968(sub_024f950,"Combat",3);
Unk_SkillStateDesc g_1587980(sub_024f990,"BackAway",3);

static_assert(!__is_abstract(CombatSkill) && sizeof(CombatSkill)==0x90,"TU306 skill factory");
