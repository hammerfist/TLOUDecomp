// t1ps4/src/game/ai/skill/scripted-skill.cpp
// TU 289, 0x025c8c0..0x0261e10, 176 functions. Reconstructed by pending1.
// INFERRED private field roles and call signatures. Class names from constructor strings.
#include "unk/skill-fsm.h"
using namespace Unk_SkillDetail;

#include "unk/startup.h"
#include "unk/level.h"
#include "unk/render.h"
#include "unk/behavior-controller.h"
#include <stdio.h>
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

// Same private declaration as TU 292.
class BehaviorThrow : public Behavior
{
public:
    struct Params   // 0x20 bytes
    {
        U32                   m_typeId;   // +0x00 [V][N]
        U32                   pad_04;
        Unk_ProcessHandleRec* m_hRec;     // +0x08 [V] target object handle
        U32                   m_hId;      // +0x10 [V]
        U32                   pad_14;
        U32                   field_18;   // +0x18 [V] passed (by address) to the controller
        U32                   pad_1c;

        Params();
    };

    BehaviorThrow(const void* pRawParams);
    virtual ~BehaviorThrow();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    Unk_AiEntity* sub_0112740(Unk_Npc* pNpc);

    Params m_params;                                         // +0x38 [V]
    __attribute__((aligned(16))) U8 m_ctrlParams[0xe0];     // +0x60 [V] sub_016c170; filled by throw-probe
    Unk_Vec4 m_targetPos;                                    // +0x140 [V] aimed position (no-probe path)
};


void* sub_0bc4c30(U32);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_0c84a70(const char*,...);
void sub_086a140(Unk_NavCharacter*,const U32*);
Unk_Vec4 sub_086a770(const Unk_NavCharacter*);
void sub_08696c0(Unk_NavCharacter*,const void*);
void sub_0869c30(Unk_NavCharacter*,U32,const Unk_NavMoveParams*);
bool sub_086b7f0(const Unk_NavCharacter*);
Process* sub_0105e80(Character*);
void sub_0105910(Character*,U32);
extern Unk_TypeRecord g_160f4f8;
Process* sub_00d24c0(Unk_NpcManager*,U32);
void sub_00a4880(Character*,Character*);
bool sub_01fcad0(void*,Unk_Npc*,bool*);
void* sub_00c2b50(Character*);
void sub_01c1770(void*,I32);
void sub_01c1910(void*);
void sub_0198130(void*);
void MoveToActionPack(Character*,const Unk_ActionPack*,const Unk_NavMoveParams*);
void enableAnalyzer(void*) asm("_ZN15Unk_EnvAnalyzer11sub_0217de0Ev");
void disableAnalyzer(void*) asm("_ZN15Unk_EnvAnalyzer11sub_0217e10Ev");
SsAnimate* getScriptController(void*,U32) asm("_ZN24Unk_AnimationControllers19GetScriptControllerEj");
void* getSimpleController(void*,U32) asm("_ZN24Unk_AnimationControllers25GetScriptControllerSimpleEj");

// Clang 3.8 ignores asm labels on complete constructors. Label the call instead.
void initScriptGive(void*) asm("_ZN12BehaviorGive6ParamsC2Ev");
struct ScriptGive {
    U32 type,item,arg,mode;
    U8 flags,pad[7];
    ScriptGive() { initScriptGive(this); }
};
void constructGive(Behavior*,const void*) asm("_ZN12BehaviorGiveC2EPKv");

struct DynamicMove {
    float fast,walk,slow,stop;
    bool ignoreEnd,allowWait,turn,continuous;
};
struct ScriptMove {
    U32 kind;
    // Embedded at +4, unlike a standalone Unk_NavMoveParams whose
    // U64 member gives it 8-byte alignment.
    struct Motion {
        float m_00;
        U32 m_04,m_08,m_0c,m_10;
        float m_14;
        U32 m_18;
        U8 m_1c;
    } params;
    BoundFrame frame;
    Unk_ApHandle pack;
    I32 field_94;
    ScriptMove() : kind(0),params{},pack(nullptr) { reset(); }
    void reset() {
        kind=0;
        params={};
        BoundFrame temp;
        sub_0a7b8e0(&temp);
        frame=temp;
        pack=Unk_ApHandle(nullptr);
        field_94=0;
    }
    void stop() { reset(); kind=1; params.m_00=1.f; }
};
static_assert(offsetof(ScriptMove,params)==4 && offsetof(ScriptMove,frame)==0x30,"move request");
static Unk_NavCharacter* nav(Unk_Npc* n) { return (Unk_NavCharacter*)n; }
static Unk_NpcScriptCommand* command(Unk_Npc* n) { return Unk_NpcScriptCmd(chr(n)); }
static Unk_SsAction* action(Unk_Npc* n) { return (Unk_SsAction*)command(n)->m_action; }
static void cancelChild(Unk_Npc* n) {
    if (auto b=child(n)) {
        Unk_BoxedValue empty={};
        sub_010e2b0(b,(Unk_BehaviorRunner*)n,0x693a259d,&empty,&empty,&empty,&empty);
    }
}
static Unk_Vec4 aimPoint(Unk_Npc* n) {
    auto c=command(n);
    if (resolve(n,0x1180)) {
        auto target=Unk_ProcessFromHandleNoCheck(c->m_hTarget.m_pRec);
        return slot<Locator>(target,0x258,0x3664cf97).m_pos;
    }
    return c->m_frame.GetLocatorWs().m_pos;
}
static void sendCommand(Unk_Npc* n,U32 id) {
    Unk_BoxedValue actor={at<U32>(n,0xa8),0,3},empty={};
    sub_0777390(&g_1642b90,id,&actor,&empty,&empty,&empty);
}
template<class T> static void lookMode(Unk_Npc* n) {
    T mode = T();
    sub_00ac0f0(chr(n),"",0,"",&mode,0,-1.f);
}
static Locator toLocal(const Locator* parent,const Locator& target) {
    return Locator(UnkQ_InvRotate(parent->m_rot.m,target.m_pos.m-parent->m_pos.m),
                   UnkQ_Mul(UnkQ_Conj(parent->m_rot.m),target.m_rot.m));
}
static __m128 forward10(const Locator& loc) {
    return UnkQ_Rotate(loc.m_rot.m,_mm_setr_ps(0,0,10,0));
}
static void buddyLook(Unk_Npc* n) {
    if (auto look=Unk_NpcBuddyLookAim(chr(n))) {
        Unk_AiFrame time;
        time.m_value=300;
        look->sub_01d3510(chr(n),time,1);
    }
}

// Vtable 0x1498d10
class ScriptSkill : public Unk_Skill {
public:
    ScriptSkill();
    ~ScriptSkill() override;
    bool Think(Unk_Npc* n) override;
    bool vf_30(Unk_Npc* n) override;
    void OnEnter(Unk_Npc* n) override;
    void OnExit(Unk_Npc* n) override;
    void vf_48(Unk_Npc* n) override;
    void vf_50(Unk_Npc* n,Unk_Event* event) override;
    bool vf_68(Unk_Npc* n,Unk_FollowSettings* out) override;
    U32 vf_70() override;
    const char* GetStateName() override;
    void vf_80() override;
    void vf_88() override;
    I32 index;
    U8 flags;
    BoundFrame frame;
    Unk_Vec4 point;
    bool hasPoint;
    float distance,angle;
    U32 pad;
    char label[128];
    void complete(Unk_Npc*);
    void chooseIdle(Unk_Npc*);
    void interrupt(Unk_Npc*,bool);
    bool busy(Unk_Npc*);
    void startSearch(Unk_Npc* n) {
        BehaviorSearch::Params params;
        params.m_lookAim=Unk_SearchLookAimMode();
        params.field_80.field_10=point;
        params.field_80.field_30=1;
        params.field_80.field_00_0=hasPoint;
        at<float>(&params.field_80,4)=distance;
        startChild<BehaviorSearch>(n,params);
    }
};

// Vtable 0x1498de0
static_assert(sizeof(ScriptSkill)==0x190,"TU306 skill factory");
class Unk_1498de0 : public Unk_SkillState {
public:
    Unk_1498de0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498de0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
};

// Vtable 0x1498e30
class Unk_1498e30 : public Unk_SkillState {
public:
    Unk_1498e30(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498e30() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1498e80
class Unk_1498e80 : public Unk_SkillState {
public:
    Unk_1498e80(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498e80() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1498ed0
class Unk_1498ed0 : public Unk_SkillState {
public:
    Unk_1498ed0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498ed0() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1498f20
class Unk_1498f20 : public Unk_SkillState {
public:
    Unk_1498f20(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498f20() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1498f70
class Unk_1498f70 : public Unk_SkillState {
public:
    Unk_1498f70(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498f70() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1498fc0
class Unk_1498fc0 : public Unk_SkillState {
public:
    Unk_1498fc0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1498fc0() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1499010
class Unk_1499010 : public Unk_SkillState {
public:
    Unk_1499010(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499010() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1499060
class Unk_1499060 : public Unk_SkillState {
public:
    Unk_1499060(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499060() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x14990b0
class Unk_14990b0 : public Unk_SkillState {
public:
    Unk_14990b0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14990b0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1499100
class Unk_1499100 : public Unk_SkillState {
public:
    Unk_1499100(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499100() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
    I32 GetDesiredMotionType(Unk_Npc*,bool*,float*);
};

// Vtable 0x1499150
class Unk_1499150 : public Unk_SkillState {
public:
    Unk_1499150(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499150() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x14991a0
class Unk_14991a0 : public Unk_SkillState {
public:
    Unk_14991a0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14991a0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x14991f0
class Unk_14991f0 : public Unk_SkillState {
public:
    Unk_14991f0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14991f0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    void vf_38() override;
};

// Vtable 0x1499240
class Unk_1499240 : public Unk_SkillState {
public:
    Unk_1499240(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499240() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool moving;
};

// Vtable 0x1499290
class Unk_1499290 : public Unk_SkillState {
public:
    Unk_1499290(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499290() override;
    void OnEnter() override;
    void OnExit() override {}
    bool Eval() override;
    void vf_38() override;
};

// Vtable 0x14992e0
class Unk_14992e0 : public Unk_SkillState {
public:
    Unk_14992e0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14992e0() override;
    void OnEnter() override {}
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1499330
class Unk_1499330 : public Unk_SkillState {
public:
    Unk_1499330(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499330() override;
    void OnEnter() override {}
    void OnExit() override {}
    bool Eval() override;
};

// Vtable 0x1499380
class Unk_1499380 : public Unk_SkillState {
public:
    Unk_1499380(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499380() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
    bool playing();
};

// Vtable 0x14993d0
class Unk_14993d0 : public Unk_SkillState {
public:
    Unk_14993d0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14993d0() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1499420
class Unk_1499420 : public Unk_SkillState {
public:
    Unk_1499420(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499420() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x1499470
class Unk_1499470 : public Unk_SkillState {
public:
    Unk_1499470(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_1499470() override;
    void OnEnter() override;
    void OnExit() override;
    bool Eval() override;
};

// Vtable 0x14994c0
class Unk_14994c0 : public Unk_SkillState {
public:
    Unk_14994c0(const Unk_SkillStateDesc* d) { m_pDesc = d; }
    ~Unk_14994c0() override;
    void OnEnter() override {}
    void OnExit() override {}
    bool Eval() override;
};

extern Unk_SkillStateDesc g_1587cd8;   // CoverIdle
extern Unk_SkillStateDesc g_1587cf0;   // PerchIdle
extern Unk_SkillStateDesc g_1587d08;   // Throw
extern Unk_SkillStateDesc g_1587d20;   // Idle
extern Unk_SkillStateDesc g_1587d38;   // Stop
extern Unk_SkillStateDesc g_1587d50;   // WaitForFriend
extern Unk_SkillStateDesc g_1587d68;   // Surprise
extern Unk_SkillStateDesc g_1587d80;   // StandAndShoot
extern Unk_SkillStateDesc g_1587d98;   // MoveToPlayer
extern Unk_SkillStateDesc g_1587db0;   // Give
extern Unk_SkillStateDesc g_1587dc8;   // MoveToPos
extern Unk_SkillStateDesc g_1587de0;   // Search
extern Unk_SkillStateDesc g_1587df8;   // MoveToPosInSearch
extern Unk_SkillStateDesc g_1587e10;   // Patrol
extern Unk_SkillStateDesc g_1587e28;   // MoveToClosestAp
extern Unk_SkillStateDesc g_1587e40;   // Turn
extern Unk_SkillStateDesc g_1587e58;   // WaitForNotBusy
extern Unk_SkillStateDesc g_1587e70;   // Wait
extern Unk_SkillStateDesc g_1587e88;   // PlayAnimation
extern Unk_SkillStateDesc g_1587cc0;   // WaitForBehavior
extern Unk_SkillStateDesc g_1587ea0;   // UseCap
extern Unk_SkillStateDesc g_1587eb8;   // Scavenge
extern Unk_SkillStateDesc g_1587ed0;   // Done

// @func 0x0025c8c0
ScriptSkill::ScriptSkill() : Unk_Skill("ScriptSkill")
{
    index=0;
    flags&=0xf1;
    point.m=_mm_setzero_ps();
    hasPoint=false;
    distance=angle=-1.f;
    at<U8>(this,0x7e)|=2;
}

// @func 0x0025c930
bool ScriptSkill::Think(Unk_Npc* n)
{
    U8 status=at<U8>(n,0x1290);
    return !(status&16) && (status&7);
}

// @func 0x0025c950
void sub_025c950(Unk_SkillState*,Unk_Npc* n,ScriptSkill* s)
{
    if ((at<U8>(n,0x1290)&2) && command(n)->m_type==16 &&
        sub_00b1c20(chr(n),aimPoint(n),command(n)->field_11a8)) s->complete(n);
}

// @func 0x0025cac0
void ScriptSkill::complete(Unk_Npc* n)
{
    sub_076ec60(action(n));
    at<U8>(n,0x1290)&=~18;
    chooseIdle(n);
}

// @func 0x0025cb40
void ScriptSkill::OnEnter(Unk_Npc* n)
{
    U32 zero=0;
    sub_086a140(nav(n),&zero);
    flags&=0xc3;
    sub_086adc0(nav(n),0);
    if (at<U8>(this,0x7e)&1) sub_086a760(nav(n));
    U8 status=at<U8>(n,0x1290);
    if (status&2) flags|=32;
    else if (!(status&1)) chooseIdle(n);
    at<U8>(n,0xcd9)|=16;
}

// @func 0x0025cc10
void ScriptSkill::chooseIdle(Unk_Npc* n)
{
    auto pack=slot<void*>(n,0x850);
    switch (pack?at<U32>(pack,8):0) {
    case 0xac710200: transition(this,g_1587cd8); break;
    case 0xac710204: transition(this,g_1587cf0); break;
    default: transition(this,g_1587d20); break;
    }
}

// @func 0x0025cc80
bool ScriptSkill::vf_30(Unk_Npc* n)
{
    auto& status=at<U8>(n,0x1290);
    if ((status&1) || (flags&32)) {
        if (flags&4) flags&=~12;
        status=(status&~3)|2;
        switch (command(n)->m_type) {
        case 1: transition(this,g_1587e88); break;
        case 2: case 4: case 9: transition(this,g_1587dc8); break;
        case 3: transition(this,g_1587e70); break;
        case 5: transition(this,g_1587d98); break;
        case 6: transition(this,g_1587db0); break;
        case 7: transition(this,g_1587de0); break;
        case 8: case 10: transition(this,g_1587df8); break;
        case 11: transition(this,g_1587e28); break;
        case 12: transition(this,g_1587d38); break;
        case 13: transition(this,g_1587e40); break;
        case 14: transition(this,g_1587e58); break;
        case 15:
            if (m_fsm.m_pState && m_fsm.m_pState->field_10==(const Unk_FsmStateDesc*)&g_1587cc0) flags&=~2;
            transition(this,g_1587cc0);
            break;
        case 16:
            if ((flags&32) && !m_fsm.m_pState) chooseIdle(n);
            flags|=16;
            break;
        case 17:
            if ((flags&32) && !m_fsm.m_pState) chooseIdle(n);
            flags&=~16;
            break;
        case 18: frame=command(n)->m_frame; transition(this,g_1587d68); break;
        case 19: transition(this,g_1587d80); break;
        case 20: transition(this,g_1587d50); break;
        case 21: transition(this,g_1587e10); break;
        case 22: transition(this,g_1587eb8); break;
        case 23: transition(this,g_1587ea0); break;
        case 24: transition(this,g_1587d08); break;
        default:
            RECON_ASSERTF(false,"false","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/scripted-skill.cpp","Eval",0xf2,"no dispatch for command %d",command(n)->m_type);
            chooseIdle(n);
        }
    }
    auto part=at<void*>(at<void*>(at<void*>(n,0x610),8),0xa8);
    if (!part || !slot<bool>(part,0xc0) || (at<U8>(n,0xcd9)&1)) {
        at<U8>(n,0x5f1)|=16;
        at<U8>(n,0xcd9)|=16;
    }
    bool ok=sub_0253a80();
    flags&=~32;
    auto ctrl=slot<void*>(at<void*>(n,0x610),0x40);
    U8 before=status;
    bool interruptible=sub_0870fc0((Process*)n) || slot<bool>(ctrl,0x60) ||
                       ((before&8) && !(at<U8>(this,0x7e)&1));
    if (ok && (!(flags&4) || (interruptible && !(flags&8)))) return true;
    if (status&2) complete(n);
    transition(this,g_1587ed0);
    return false;
}

// @func 0x0025d140
void sub_025d140(ScriptSkill* skill) { transition(skill,g_1587e28); }

// @func 0x0025d160
void sub_025d160(ScriptSkill* skill) { transition(skill,g_1587dc8); }

// @func 0x0025d180
void sub_025d180(ScriptSkill* skill) { transition(skill,g_1587e10); }

// @func 0x0025d1a0
void sub_025d1a0(ScriptSkill* skill) { transition(skill,g_1587d98); }

// @func 0x0025d1c0
void sub_025d1c0(ScriptSkill* skill) { transition(skill,g_1587db0); }

// @func 0x0025d1e0
void sub_025d1e0(ScriptSkill* skill) { transition(skill,g_1587d80); }

// @func 0x0025d200
void sub_025d200(ScriptSkill* skill) { transition(skill,g_1587de0); }

// @func 0x0025d220
void sub_025d220(ScriptSkill* skill) { transition(skill,g_1587d50); }

// @func 0x0025d240
void sub_025d240(ScriptSkill* skill) { transition(skill,g_1587df8); }

// @func 0x0025d260
void sub_025d260(ScriptSkill* skill) { transition(skill,g_1587d38); }

// @func 0x0025d280
void sub_025d280(ScriptSkill* skill) { transition(skill,g_1587d08); }

// @func 0x0025d2a0
void sub_025d2a0(ScriptSkill* skill) { transition(skill,g_1587d68); }

// @func 0x0025d2c0
void sub_025d2c0(ScriptSkill* skill) { transition(skill,g_1587e70); }

// @func 0x0025d2e0
void sub_025d2e0(ScriptSkill* skill) { transition(skill,g_1587e40); }

// @func 0x0025d300
void sub_025d300(ScriptSkill* skill) { transition(skill,g_1587e58); }

// @func 0x0025d320
void sub_025d320(ScriptSkill* skill) { transition(skill,g_1587e88); }

// @func 0x0025d340
void sub_025d340(ScriptSkill* skill) { transition(skill,g_1587cc0); }

// @func 0x0025d360
void sub_025d360(ScriptSkill* skill) { transition(skill,g_1587eb8); }

// @func 0x0025d380
void sub_025d380(ScriptSkill* skill) { transition(skill,g_1587ea0); }

// @func 0x0025d3a0
void sub_025d3a0(ScriptSkill* skill) { transition(skill,g_1587ed0); }

// @func 0x0025d3c0
void ScriptSkill::OnExit(Unk_Npc* n)
{
    sub_086adc0(nav(n),0);
    sub_086b570(nav(n),0);
    sub_086b570(nav(n),2);
    flags&=~32;
    at<U8>(n,0xcd9)&=~16;
}

// @func 0x0025d410
void ScriptSkill::interrupt(Unk_Npc* n,bool force)
{
    vf_48(n);
    flags=(flags&~8)|(force?8:0);
}

// @func 0x0025d440
void ScriptSkill::vf_48(Unk_Npc* n)
{
    if (flags&4) return;
    flags|=4;
    auto investigate=sub_0276670(at<void*>(n,0xf10),21);
    if (investigate && at<U32>(n,0x1018)==21) {
        at<I32>(investigate,0xa8)=2;
        at<U8>(n,0x1290)&=~2;
    } else Notify(action(n),0x5dc8957c);
    cancelChild(n);
}

// @func 0x0025d530
void ScriptSkill::vf_50(Unk_Npc* n,Unk_Event* event)
{
    switch (at<U32>(event,0)) {
    case 0x7f97a31c: flags|=16; break;
    case 0x0efcd8d3: flags&=~16; break;
    case 0xc10c134c: forward(n,event); break;
    }
}

// @func 0x0025d570
const char* ScriptSkill::GetStateName()
{
    auto status=at<U8>(m_pOwner,0x1290);
    const char* description;
    if (at<U8>(this,0x7e)&1)
        description=status&4?"ai-mode-off (hi-pri,locked)":"ai-mode-default (hi-pri,unlocked)";
    else if (status&4)
        description=status&8?"ai-mode-interrupt-resume-on-event (low-pri,locked,roe)":"ai-mode-interrupt (low-pri,locked,immediate)";
    else
        description=status&8?"ai-mode-default-interrupt-resume-on-event (low-pri,unlocked,roe)":"ai-mode-default-interrupt (low-pri,unlocked,immediate)";
    snprintf(label,sizeof label,"%s : %s",stateName(this,"<no state>"),description);
    return label;
}

// @func 0x0025d620
void ScriptSkill::vf_80() {}

// @func 0x0025d630
void ScriptSkill::vf_88()
{
    auto state=stateName(this,"<no state>");
    sub_0c84610(2);
    sub_0c84640("State %s\n",state);
    auto st=(Unk_SkillState*)m_fsm.m_pState;
    float time=st?(ticks(st->GetNpc())-st->field_18)/300.f:0.f;
    sub_0c84610(2);
    sub_0c84640("State Time Passed %f\n",time);
    if (busy(m_pOwner)) {
        sub_0c84610(2);
        sub_0c84640("Controllers Are BUSY\n");
    }
}

// @func 0x0025d740
bool ScriptSkill::busy(Unk_Npc* n)
{
    auto a=slot<void*>(at<void*>(n,0x610),0x48);
    auto b=at<void*>(at<void*>(at<void*>(n,0x610),8),0x30);
    bool first=slot<bool>(a,0x60);
    return slot<bool>(b,0x118) || first;
}

// @func 0x0025d790
void sub_025d790(ScriptSkill* skill) { transition(skill,g_1587cd8); }

// @func 0x0025d7b0
void sub_025d7b0(ScriptSkill* skill) { transition(skill,g_1587cf0); }

// @func 0x0025d7d0
void sub_025d7d0(ScriptSkill* skill) { transition(skill,g_1587d20); }

// @func 0x0025d7f0
bool ScriptSkill::vf_68(Unk_Npc* n,Unk_FollowSettings* out)
{
    if (command(n)->m_type!=5) return false;
    out->m_hLeader=sub_04aac00(0);
    out->m_pDcSettings=sub_0bc4c30(0x363db703);
    return true;
}

// @func 0x0025d830
Unk_SkillState* sub_025d830(const Unk_SkillStateDesc* d,void*) { return new Unk_1498de0(d); }

// @func 0x0025d870
Unk_SkillState* sub_025d870(const Unk_SkillStateDesc* d,void*) { return new Unk_1498e30(d); }

// @func 0x0025d8b0
Unk_SkillState* sub_025d8b0(const Unk_SkillStateDesc* d,void*) { return new Unk_1498e80(d); }

// @func 0x0025d8f0
Unk_SkillState* sub_025d8f0(const Unk_SkillStateDesc* d,void*) { return new Unk_1498ed0(d); }

// @func 0x0025d930
Unk_SkillState* sub_025d930(const Unk_SkillStateDesc* d,void*) { return new Unk_1498f20(d); }

// @func 0x0025d970
Unk_SkillState* sub_025d970(const Unk_SkillStateDesc* d,void*) { return new Unk_1498f70(d); }

// @func 0x0025d9b0
Unk_SkillState* sub_025d9b0(const Unk_SkillStateDesc* d,void*) { return new Unk_1498fc0(d); }

// @func 0x0025d9f0
Unk_SkillState* sub_025d9f0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499010(d); }

// @func 0x0025da30
Unk_SkillState* sub_025da30(const Unk_SkillStateDesc* d,void*) { return new Unk_1499060(d); }

// @func 0x0025da70
Unk_SkillState* sub_025da70(const Unk_SkillStateDesc* d,void*) { return new Unk_14990b0(d); }

// @func 0x0025dab0
Unk_SkillState* sub_025dab0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499100(d); }

// @func 0x0025daf0
Unk_SkillState* sub_025daf0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499150(d); }

// @func 0x0025db30
Unk_SkillState* sub_025db30(const Unk_SkillStateDesc* d,void*) { return new Unk_14991a0(d); }

// @func 0x0025db70
Unk_SkillState* sub_025db70(const Unk_SkillStateDesc* d,void*) { return new Unk_14991f0(d); }

// @func 0x0025dbb0
Unk_SkillState* sub_025dbb0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499240(d); }

// @func 0x0025dbf0
Unk_SkillState* sub_025dbf0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499290(d); }

// @func 0x0025dc30
Unk_SkillState* sub_025dc30(const Unk_SkillStateDesc* d,void*) { return new Unk_14992e0(d); }

// @func 0x0025dc70
Unk_SkillState* sub_025dc70(const Unk_SkillStateDesc* d,void*) { return new Unk_1499330(d); }

// @func 0x0025dcb0
Unk_SkillState* sub_025dcb0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499380(d); }

// @func 0x0025dcf0
Unk_SkillState* sub_025dcf0(const Unk_SkillStateDesc* d,void*) { return new Unk_14993d0(d); }

// @func 0x0025dd30
void* sub_025dd30(U32 id)
{
    auto sp=sub_07a0730(g_1524a70.field_48,id);
    if (!sp || !sub_079ea80(at<Unk_EntityDbTable*>(sp,0x68),0x7dbc3381)) return nullptr;
    auto pack=at<void*>(sp,0x70);
    return pack && at<U32>(pack,8)==0xac710202?pack:nullptr;
}

// @func 0x0025dd80
Unk_SkillState* sub_025dd80(const Unk_SkillStateDesc* d,void*) { return new Unk_1499420(d); }

// @func 0x0025ddc0
Unk_SkillState* sub_025ddc0(const Unk_SkillStateDesc* d,void*) { return new Unk_1499470(d); }

// @func 0x0025de00
Unk_SkillState* sub_025de00(const Unk_SkillStateDesc* d,void*) { return new Unk_14994c0(d); }

// @func 0x0025de40 sym=_ZN11ScriptSkillD2Ev
// @func 0x0025de60 sym=_ZN11ScriptSkillD0Ev
ScriptSkill::~ScriptSkill() {}

// @func 0x0025de90
U32 ScriptSkill::vf_70() { return 0x24; }

// @func 0x0025dea0 sym=_ZN11Unk_1498de0D2Ev
// @func 0x0025deb0 sym=_ZN11Unk_1498de0D0Ev
Unk_1498de0::~Unk_1498de0() {}

// @func 0x0025dec0
void Unk_1498de0::OnEnter()
{
    auto n=GetNpc();
    sendCommand(n,0xcd34300f);
    runner(n)->sub_010df00(n);
    BehaviorCover::Params params;
    params.field_04[2]=1;
    auto b=new BehaviorCover(&params);
    slot<void>(b,(at<U8>(m_pOwner,0x84)&16)?0x90:0x98);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x0025dfb0
void Unk_1498de0::OnExit() { cancelChild(GetNpc()); }

// @func 0x0025e040
bool Unk_1498de0::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=(BehaviorCover*)child(n);
    if (!(s->flags&16)) {
        if (at<U8>(b,0xe1)) slot<void>(b,0x98);
    } else {
        if (!at<U8>(b,0xe1)) slot<void>(b,0x90);
        if (command(n)->m_type==16 && b->sub_0113a80()) sub_025c950(this,n,s);
        else if (command(n)->m_type==17 && !b->sub_0113a80()) s->complete(n);
    }
    if (!b || finished(b)) {
        runner(n)->DestroyChildBehavior(n);
        runner(n)->sub_010df00(n);
        BehaviorCover::Params params;
        auto next=new BehaviorCover(&params);
        // 0x25e140 dispatches on the earlier child retained in r15.
        slot<void>(b,(s->flags&16)?0x90:0x98);
        runner(n)->ChangeChildBehavior(n,next);
    }
    auto status=at<U8>(n,0x1290);
    if ((status&4) || ((status&2) && (s->flags&16)) || !b) return true;
    return (at<U32>(b,8)&3)==3;
}

// @func 0x0025e1c0
void Unk_1498de0::vf_38() {}

// @func 0x0025e1d0
bool Unk_14994c0::Eval() { return true; }

// @func 0x0025e1e0 sym=_ZN11Unk_1498e30D2Ev
// @func 0x0025e1f0 sym=_ZN11Unk_1498e30D0Ev
Unk_1498e30::~Unk_1498e30() {}

// @func 0x0025e200
void Unk_1498e30::OnEnter() {}

// @func 0x0025e210
void Unk_1498e30::OnExit() {}

// @func 0x0025e220
bool Unk_1498e30::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    if (s->flags&16) {
        auto n=GetNpc();
        if (command(n)->m_type==16) {
            auto p=aimPoint(n);
            sub_086b4c0(chr(n),"",0,"",&p,2);
            sub_025c950(this,n,s);
        } else if (command(n)->m_type==17) {
            sub_086b570(nav(n),2);
            s->complete(n);
        }
    }
    return true;
}

// @func 0x0025e3c0 sym=_ZN11Unk_1498e80D2Ev
// @func 0x0025e3d0 sym=_ZN11Unk_1498e80D0Ev
Unk_1498e80::~Unk_1498e80() {}

// @func 0x0025e3e0
void Unk_1498e80::OnEnter()
{
    auto n=GetNpc();
    auto item=sub_0105e80(chr(n));
    if (!item) {
        sub_0105910(chr(n),0x31826fe5);
        item=sub_0105e80(chr(n));
        if (!item) {
            runner(n)->DestroyChildBehavior(n);
            return;
        }
    }
    if (Unk_TypeRecordIsA(item->field_38,&g_160f4f8)) at<I32>(item,0x824)=0;
    BehaviorThrow::Params params;
    params.m_hId=command(n)->m_hTarget.m_id;
    params.m_hRec=command(n)->m_hTarget.m_pRec;
    startChild<BehaviorThrow>(n,params);
    sendCommand(n,0x5ccc8172);
    if (auto look=Unk_NpcBuddyLookAim(chr(n))) {
        auto pos=position(Unk_ProcessFromHandle(params.m_hRec,params.m_hId));
        Unk_AiFrame time;
        time.m_value=300;
        look->sub_01d3450(chr(n),pos,time,2);
    }
    Unk_BoxedValue out,empty={};
    auto p=(Process*)n;
    sub_0a71ca0(&out,nullptr,0,0x1b7cc6e7,p?p->m_pHandle:nullptr,p?p->field_8c:0,&empty,&empty,&empty,&empty);
}

// @func 0x0025e6f0
void Unk_1498e80::OnExit()
{
    auto n=GetNpc();
    bool success=child(n) && (at<U32>(child(n),8)&3)==3;
    auto item=sub_0105e80(chr(n));
    if (item && Unk_TypeRecordIsA(item->field_38,&g_160f4f8)) at<I32>(item,0x824)=-1;
    runner(n)->DestroyChildBehavior(n);
    if (success) at<I32>(n,0x10d0)=ticks(n);
}

// @func 0x0025e790
bool Unk_1498e80::Eval() { return child(GetNpc()) && !finished(child(GetNpc())); }

// @func 0x0025e7c0 sym=_ZN11Unk_1498ed0D2Ev
// @func 0x0025e7d0 sym=_ZN11Unk_1498ed0D0Ev
Unk_1498ed0::~Unk_1498ed0() {}

// @func 0x0025e7e0
void Unk_1498ed0::OnEnter()
{
    auto n=GetNpc();
    if (at<U8>(n,0x494)&2) lookMode<Unk_BuddyLookAimMode>(n);
}

// @func 0x0025e840
bool Unk_1498ed0::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    sub_025c950(this,n,s);
    auto status=at<U8>(n,0x1290);
    return (status&4) || ((status&2) && (s->flags&16));
}

// @func 0x0025e890 sym=_ZN11Unk_1498f20D2Ev
// @func 0x0025e8a0 sym=_ZN11Unk_1498f20D0Ev
Unk_1498f20::~Unk_1498f20() {}

// @func 0x0025e8b0
void Unk_1498f20::OnEnter() { sub_0869fc0(chr(GetNpc()),-1.f); }

// @func 0x0025e8d0
bool Unk_1498f20::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    switch (sub_086b7c0(chr(n))) {
    case 0: case 4:
        sub_0c84610(6);
        sub_0c84a70("Stop command failed?!");
        return false;
    case 1: case 2: return true;
    case 3: s->complete(n); return true;
    default: return false;
    }
}

// @func 0x0025e940 sym=_ZN11Unk_1498f70D2Ev
// @func 0x0025e950 sym=_ZN11Unk_1498f70D0Ev
Unk_1498f70::~Unk_1498f70() {}

// @func 0x0025e960
void Unk_1498f70::OnEnter() { sub_0869fc0(chr(GetNpc()),-1.f); }

// @func 0x0025e980
bool Unk_1498f70::Eval()
{
    auto n=GetNpc();
    Character* other;
    {
        Unk_NpcManagerAccess access;
        other=(Character*)sub_00d24c0(access.m_pMgr,command(n)->field_11f0);
    }
    if (!other) return false;
    auto pos=position(other);
    auto d=pos.m-command(n)->m_frame.GetLocatorWs().m_pos.m;
    auto distance=lengthFromSq(UnkV_Dot3(d,d)[0]);
    bool blocked=slot<bool>(other,0x6c0);
    if (distance<5.f) {
        if (!blocked && !sub_009cde0(other)) ((ScriptSkill*)m_pOwner)->complete(n);
        return false;
    }
    if (blocked || sub_009cde0(other)) sub_00a4880(chr(n),other);
    return true;
}

// @func 0x0025eb20 sym=_ZN11Unk_1498fc0D2Ev
// @func 0x0025eb30 sym=_ZN11Unk_1498fc0D0Ev
Unk_1498fc0::~Unk_1498fc0() {}

// @func 0x0025eb40
void Unk_1498fc0::OnEnter()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    BehaviorSurprise::Params params;
    params.point=((ScriptSkill*)m_pOwner)->frame.GetLocatorWs().m_pos;
    params.mode=1;
    startChild<BehaviorSurprise>(n,params);
}

// @func 0x0025ebe0
bool Unk_1498fc0::Eval()
{
    auto n=GetNpc();
    if (child(n) && !finished(child(n))) return true;
    lookMode<Unk_LookAimMode_1494eb0>(n);
    ((ScriptSkill*)m_pOwner)->complete(n);
    return false;
}

// @func 0x0025ec90 sym=_ZN11Unk_1499010D2Ev
// @func 0x0025eca0 sym=_ZN11Unk_1499010D0Ev
Unk_1499010::~Unk_1499010() {}

// @func 0x0025ecb0
void Unk_1499010::OnEnter()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    runner(n)->sub_010df00(n);
    auto b=new BehaviorShootStationary(nullptr);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x0025ed10
bool Unk_1499010::Eval() { return true; }

// @func 0x0025ed20 sym=_ZN11Unk_1499060D2Ev
// @func 0x0025ed30 sym=_ZN11Unk_1499060D0Ev
Unk_1499060::~Unk_1499060() {}

// @func 0x0025ed40
void Unk_1499060::OnEnter()
{
    auto n=GetNpc();
    sub_086a760(nav(n));
    lookMode<Unk_LookAimMode_1494ef8>(n);
    BehaviorFollow::Params params;
    params.field_04=1;
    startChild<BehaviorFollow>(n,params);
    at<U8>(n,0xcd9)&=~16;
}

// @func 0x0025ee10
void Unk_1499060::OnExit()
{
    auto n=GetNpc();
    sub_00c0d00(chr(n),"",0,"",0);
    auto pos=sub_086a770(nav(n));
    sub_086a930(nav(n),&pos,0);
    sub_086b390(chr(n),"",0,"",&pos,0);
    at<U8>(n,0xcd9)|=16;
}

// @func 0x0025ee90
bool Unk_1499060::Eval()
{
    auto n=GetNpc();
    if (!active(n,0x51a93e62) || !(at<U8>(n,0xcd8)&128)) {
        sub_0869fc0(chr(n),-1.f);
        ((ScriptSkill*)m_pOwner)->complete(n);
    }
    return true;
}

// @func 0x0025ef10 sym=_ZN11Unk_14990b0D2Ev
// @func 0x0025ef20 sym=_ZN11Unk_14990b0D0Ev
Unk_14990b0::~Unk_14990b0() {}

// @func 0x0025ef30
void Unk_14990b0::OnEnter()
{
    auto n=GetNpc();
    ScriptGive params;
    params.item=command(n)->field_11f4;
    params.arg=command(n)->field_11f8;
    params.flags=(params.flags&~1)|command(n)->m_flag0;
    runner(n)->sub_010df00(n);
    auto b=(Behavior*)::operator new(0xd8);
    constructGive(b,&params);
    runner(n)->ChangeChildBehavior(n,b);
    if (at<U8>(n,0x494)&2) {
        lookMode<Unk_BuddyLookAimMode>(n);
        if (auto look=Unk_NpcBuddyLookAim(chr(n))) {
            Unk_AiFrame time;
            time.m_value=600;
            look->sub_01d3510(chr(n),time,2);
        }
    }
}

// @func 0x0025f030
void Unk_14990b0::OnExit()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    sub_00c0d00(chr(n),"",0,"",0);
}

// @func 0x0025f070
bool Unk_14990b0::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    if (!child(n) || finished(child(n))) {
        sub_0869fc0(chr(n),-1.f);
        s->complete(n);
    }
    return true;
}

// @func 0x0025f0c0 sym=_ZN11Unk_1499100D2Ev
// @func 0x0025f0d0 sym=_ZN11Unk_1499100D0Ev
Unk_1499100::~Unk_1499100() {}

// @func 0x0025f0e0
void Unk_1499100::OnEnter()
{
    auto n=GetNpc();
    auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
    bool wait=false;
    float speed=1.f;
    auto motion=GetDesiredMotionType(n,&wait,&speed);
    if (!sub_0867170(nav(n))) buddyLook(n);
    auto c=command(n);
    Locator local(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    if (c->m_type==2 || c->m_type==9) {
        ScriptMove move;
        if (wait) move.stop();
        else {
            move.reset();
            move.kind=2;
            move.frame=c->m_frame;
            move.params.m_00=c->field_11a4;
            move.params.m_04=motion;
            move.params.m_0c=c->field_11b8;
            move.params.m_10=c->field_11bc;
            move.params.m_14=c->field_11c0;
        }
        sub_08696c0(nav(n),&move);
        sub_01089a0(chr(n),speed);
        local=toLocal(parent,c->m_frame.GetLocatorWs());
    } else if (c->m_type==4) {
        auto sp=sub_07a0730(g_1524a70.field_48,c->field_119c);
        if (!sp) {
            const char* text="Scripted pathfind to unknown spawner %s.\n";
            sub_0bedd70(text,"");
            sub_0c84610(6);
            sub_0c84a70(text,"");
        } else {
            Unk_NavMoveParams params={};
            params.m_00=c->field_11a4;
            params.m_04=motion;
            params.m_0c=c->field_11b8;
            sub_0869c30(nav(n),c->field_119c,&params);
            parent=at<BoundFrame>(n,0xd0).GetParentSpace();
            local=toLocal(parent,sub_0796fb0(sp).GetLocatorWs());
        }
    }
    if (!c->m_flag2) sub_086a760(nav(n));
    else sub_086a680(nav(n),Unk_Vec4(local.m_pos.m+forward10(local)));
    if (at<U8>(n,0x494)&2) lookMode<Unk_BuddyLookAimMode>(n);
    else lookMode<Unk_LookAimMode_1494ef8>(n);
    runner(n)->DestroyChildBehavior(n);
    at<U8>(n,0xcd9)&=~16;
}

// @func 0x0025f710
void Unk_1499100::OnExit()
{
    auto n=GetNpc();
    sub_00c0d00(chr(n),"",0,"",0);
    auto pos=sub_086a770(nav(n));
    sub_086a930(nav(n),&pos,0);
    sub_086b390(chr(n),"",0,"",&pos,0);
    at<U8>(n,0xcd9)|=16;
    sub_01089a0(chr(n),1.f);
}

// @func 0x0025f7a0
bool Unk_1499100::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    bool wait=false;
    float speed=1.f;
    U32 motion=GetDesiredMotionType(n,&wait,&speed);
    auto state=sub_086b7c0(chr(n));
    auto c=command(n);
    auto here=position(n);
    auto delta=here.m-c->m_frame.GetLocatorWs().m_pos.m;
    if (lengthFromSq(delta[0]*delta[0]+delta[2]*delta[2])<5.f) {
        at<U8>(n,0xcd9)|=16;
        at<U8>(n,0x5f1)|=16;
    } else at<U8>(n,0xcd9)&=~16;
    switch (state) {
    case 0: transition(s,g_1587dc8); break;
    case 1: break;
    case 2: {
        bool stopped=sub_086b7f0(nav(n));
        if (wait) {
            if (stopped) break;
            ScriptMove move;
            move.stop();
            sub_08696c0(nav(n),&move);
            buddyLook(n);
            if (c->m_hasFrame2 && at<U8>(sub_0bc4c30(c->field_1200),0x12)) {
                auto direction=forward10(c->field_1220.GetLocatorWs());
                Unk_Vec4 target(position(n).m-direction);
                sub_086a6b0(chr(n),&target);
                runner(n)->DestroyChildBehavior(n);
                runner(n)->sub_010df00(n);
                auto b=new BehaviorShoot(nullptr);
                runner(n)->ChangeChildBehavior(n,b);
            }
        } else {
            if (stopped) {
                transition(s,g_1587dc8);
                buddyLook(n);
            } else if (at<U32>(n,0x668)!=motion) {
                at<U32>(n,0x668)=motion;
                buddyLook(n);
            }
            sub_01089a0(chr(n),speed);
        }
        break;
    }
    case 3:
        if (!sub_086b7f0(nav(n))) s->complete(n);
        else if (!wait) transition(s,g_1587dc8);
        break;
    case 4: {
        const char* text="Scripted pathfind call failed; retrying.\n";
        sub_0bedd70(text);
        sub_0c84610(6);
        sub_0c84a70(text);
        transition(s,g_1587dc8);
        break;
    }
    default: return false;
    }
    return true;
}

// @func 0x0025fc80
void Unk_1499100::vf_38() {}

// @func 0x0025fc90
I32 Unk_1499100::GetDesiredMotionType(Unk_Npc* n,bool* wait,float* speed)
{
    auto c=command(n);
    auto here=position(n);
    auto dest=c->m_frame.GetLocatorWs().m_pos;
    auto delta=here.m-dest.m;
    float distance=lengthFromSq(delta[0]*delta[0]+delta[2]*delta[2]);
    float limit=at<float>(n,0x11a0);
    *wait=false;
    *speed=1.f;
    if (c->m_type!=9) return distance<limit+.5f?c->field_11b0:c->field_11ac;
    auto other=resolve(n,0x1208);
    if (!other) {
        ((ScriptSkill*)m_pOwner)->complete(n);
        sub_0869fc0(chr(n),-1.f);
        sub_0c84610(6);
        sub_0c84a70("Dynamic move to: follower has disappeared");
        return 0;
    }
    auto config=(DynamicMove*)sub_0bc4c30(c->field_1200);
    RECON_ASSERT(config,"pDcSettings","c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/skill/scripted-skill.cpp","GetDesiredMotionType",0x452);
    auto follower=position(other);
    if (!config->ignoreEnd && !(distance>at<float>(n,0x11a0)+4.f))
        return distance<limit+.5f?c->field_11b0:at<U32>(n,0x668);
    float gap;
    auto diff=follower.m-here.m;
    if (c->m_hasFrame2) {
        auto dir=UnkQ_Rotate(c->field_1220.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,-1,0));
        gap=diff[0]*dir[0]+diff[2]*dir[2];
    } else if (c->m_flag5) {
        auto d=follower.m-dest.m;
        gap=lengthFromSq(UnkV_Dot3(d,d)[0])-lengthFromSq(UnkV_Dot3(delta,delta)[0]);
    } else gap=lengthFromSq(UnkV_Dot3(diff,diff)[0]);
    if (config->allowWait && gap>config->stop) {
        *wait=true;
        return 0;
    }
    bool stopped=sub_086b7f0(nav(n));
    if (!stopped && gap>config->slow && !config->continuous) return 0;
    if (gap<config->fast) {
        *speed=1.2f;
        return 2;
    }
    int motion=at<I32>(n,0x668);
    if (gap<config->walk) motion=1;
    else if (stopped && gap<config->slow && !config->continuous) motion=0;
    else if (motion==3 && !config->ignoreEnd && distance<limit+.5f) return c->field_11b0;
    if (motion!=0 && motion!=1) return motion;
    float low=motion?config->fast:config->walk;
    float high=motion?config->slow:config->slow+5.f;
    float width=high-low;
    if (width<100.f && width>0.f) {
        auto curve=(Unk_PointCurve*)sub_0bc4c30(0xedef0370);
        if (curve) *speed=sub_0866810(curve,1.f-(gap-low)/width);
    }
    return motion;
}

// @func 0x00260310 sym=_ZN11Unk_1499150D2Ev
// @func 0x00260320 sym=_ZN11Unk_1499150D0Ev
Unk_1499150::~Unk_1499150() {}

// @func 0x00260330
void Unk_1499150::OnEnter()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    auto c=command(n);
    Unk_Vec4 center(_mm_setzero_ps());
    if (c->m_type==7) center=c->m_frame.GetLocatorWs().m_pos;
    if (!at<void*>(n,0x610)) return;
    s->point=center;
    s->hasPoint=c->m_flag6;
    s->distance=c->field_1280;
    s->angle=-1.f;
    if (auto info=at<void*>(at<void*>(n,0xf40),0x118)) at<U8>(info,4)|=16;
    s->startSearch(n);
}

// @func 0x00260490
void Unk_1499150::OnExit()
{
    if (auto info=at<void*>(at<void*>(GetNpc(),0xf40),0x118)) at<U8>(info,4)&=~16;
}

// @func 0x002604b0
bool Unk_1499150::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    if (!b || (at<U32>(b,8)&3)==3) s->complete(n);
    else if (finished(b)) {
        auto d=position(n).m-s->point.m;
        if (UnkV_Dot3(d,d)[0]<400.f) s->complete(n);
        else if (s->angle<0) s->angle=1.f;
        else if (s->angle>0) {
            s->angle-=GetProcessDeltaTime();
            if (s->angle<=0) {
                s->angle=-1.f;
                s->startSearch(n);
            }
        }
    }
    auto e=sub_009c740(chr(n));
    if (e && (sub_020d100(e) || !(at<U8>(e,0x1fd)&64))) s->complete(n);
    if (auto ctx=at<void*>(n,0xeb8)) {
        bool option=false;
        if (sub_01fcad0(ctx,n,&option)) s->complete(n);
    }
    return true;
}

// @func 0x002606e0 sym=_ZN11Unk_14991a0D2Ev
// @func 0x002606f0 sym=_ZN11Unk_14991a0D0Ev
Unk_14991a0::~Unk_14991a0() {}

// @func 0x00260700
void Unk_14991a0::OnEnter()
{
    auto n=GetNpc();
    auto c=command(n);
    Locator local(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
    if (c->m_type==8) local=c->m_frame.m_loc;
    else if (c->m_type==10) {
        auto sp=sub_07a0730(g_1524a70.field_48,c->field_119c);
        if (sp) {
            auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
            local=toLocal(parent,sub_0796fb0(sp).GetLocatorWs());
        } else {
            const char* text="Scripted pathfind to unknown spawner %s.\n";
            sub_0bedd70(text,"");
            sub_0c84610(6);
            sub_0c84a70(text,"");
        }
    }
    auto ctrl=at<void*>(n,0x610);
    if (!ctrl || !at<void*>(at<void*>(ctrl,8),0x80)) return;
    BehaviorInteractWithEnvMove::Params params;
    params.field_10=local.m_pos;
    params.m_lookAim=Unk_SearchLookAimMode();
    startChild<BehaviorInteractWithEnvMove>(n,params);
    auto search=sub_00c2b20(chr(n));
    if (search && !at<U8>(search,0x344)) sub_01c1770(search,1);
    auto env=sub_00c2b50(chr(n));
    if (env && !at<U8>(env,0x2f0)) enableAnalyzer(env);
    if (!c->m_flag2) sub_086a760(nav(n));
    else sub_086a680(nav(n),Unk_Vec4(local.m_pos.m+forward10(local)));
}

// @func 0x00260a80
void Unk_14991a0::OnExit()
{
    auto n=GetNpc();
    if (auto search=sub_00c2b20(chr(n))) sub_01c1910(search);
    if (auto env=sub_00c2b50(chr(n))) disableAnalyzer(env);
}

// @func 0x00260ad0
bool Unk_14991a0::Eval()
{
    auto n=GetNpc();
    if (!child(n) || finished(child(n))) ((ScriptSkill*)m_pOwner)->complete(n);
    return true;
}

// @func 0x00260b10 sym=_ZN11Unk_14991f0D2Ev
// @func 0x00260b20 sym=_ZN11Unk_14991f0D0Ev
Unk_14991f0::~Unk_14991f0() {}

// @func 0x00260b30
void Unk_14991f0::OnEnter()
{
    auto n=GetNpc();
    BehaviorPatrol::Params params;
    params.route=command(n)->field_11c4;
    startChild<BehaviorPatrol>(n,params);
}

// @func 0x00260ba0
void Unk_14991f0::OnExit() { runner(GetNpc())->DestroyChildBehavior(GetNpc()); }

// @func 0x00260bc0
bool Unk_14991f0::Eval()
{
    auto n=GetNpc();
    auto b=child(n);
    at<U16>(n,0x5f0)|=0x1000;   // 16-bit flags word in the image (or word ptr [+0x5f0])
    if (!b || finished(b)) ((ScriptSkill*)m_pOwner)->complete(n);
    return true;
}

// @func 0x00260c00
void Unk_14991f0::vf_38()
{
    auto n=GetNpc();
    auto b=child(n);
    if (!b) return;
    auto pos=position(n);
    struct View { bool visible; I32 line; float x,y,z,scale; } view;
    view.line=0;
    view.z=0;
    view.scale=1;
    auto cam=(Unk_RenderCamera*)sub_0aa82a0(0);
    auto d=pos.m-at<Unk_Vec4>(cam,0x230).m;
    auto t=(lengthFromSq(UnkV_Dot3(d,d)[0])-4.f)/26.f;
    Unk_Vec4 sphere=pos;
    sphere.m[3]=t>1.f?2.f:t>0.f?2.f*t:0.f;
    view.visible=sub_0aaa8a0(cam,(Unk_Vec4f*)&sphere);
    if (view.visible) sub_0aad820(cam,&view.x,&view.y,(Unk_Vec4f*)&pos);
    slot<void>(b,0x48,n,&view);
}

// @func 0x00260d70 sym=_ZN11Unk_1499240D2Ev
// @func 0x00260d80 sym=_ZN11Unk_1499240D0Ev
Unk_1499240::~Unk_1499240() {}

// @func 0x00260d90
void Unk_1499240::OnEnter()
{
    auto n=GetNpc();
    auto c=command(n);
    auto pos=c->m_frame.GetLocatorWs().m_pos;
    auto pack=sub_03759a0((Process*)n,c->field_11b4,&pos,true);
    moving=false;
    if (pack) {
        Unk_NavMoveParams params={};
        params.m_04=c->field_11ac;
        MoveToActionPack(chr(n),pack,&params);
        moving=true;
    } else {
        c->m_type=2;
        transition(m_pOwner,g_1587dc8);
    }
    at<U8>(n,0xcd9)&=~16;
}

// @func 0x00260e60
void Unk_1499240::OnExit() { at<U8>(GetNpc(),0xcd9)|=16; }

// @func 0x00260e90
bool Unk_1499240::Eval()
{
    auto n=GetNpc();
    auto s=(ScriptSkill*)m_pOwner;
    auto c=command(n);
    switch (sub_086b7c0(chr(n))) {
    case 0: case 4: transition(s,g_1587e28); break;
    case 2:
        if (sub_086b8b0(chr(n)).m_value>300) transition(s,g_1587e28);
        break;
    case 3:
        if (moving) {
            if (c->m_type==11) s->complete(n);
            else {
                if (c->m_type==16) sub_0198130(at<void*>(at<void*>(at<void*>(n,0x610),8),8));
                transition(s,g_1587cd8);
            }
        }
        break;
    }
    auto here=position(n);
    auto d=here.m-c->m_frame.GetLocatorWs().m_pos.m;
    if (lengthFromSq(d[0]*d[0]+d[2]*d[2])<5.f) {
        at<U8>(n,0xcd9)|=16;
        at<U8>(n,0x5f1)|=16;
    } else at<U8>(n,0xcd9)&=~16;
    return true;
}

// @func 0x00261030 sym=_ZN11Unk_1499290D2Ev
// @func 0x00261040 sym=_ZN11Unk_1499290D0Ev
Unk_1499290::~Unk_1499290() {}

// @func 0x00261050
void Unk_1499290::OnEnter()
{
    auto n=GetNpc();
    auto point=command(n)->m_frame.GetLocatorWs().m_pos;
    sub_086a6b0(chr(n),&point);
    if (sub_086b7d0(nav(n))) sub_0869fc0(chr(n),-1.f);
    else {
        auto pos=at<Unk_Vec4>(n,0x110);
        Unk_NavMoveParams params={};
        params.m_00=1.f;
        sub_0869710(chr(n),&pos,&params);
    }
}

// @func 0x002610e0
bool Unk_1499290::Eval()
{
    auto n=GetNpc();
    auto s=(ScriptSkill*)m_pOwner;
    if (U32(sub_086b7c0(chr(n))-3)<=1) s->complete(n);
    return true;
}

// @func 0x00261120
void Unk_1499290::vf_38() {}

// @func 0x00261130 sym=_ZN11Unk_14992e0D2Ev
// @func 0x00261140 sym=_ZN11Unk_14992e0D0Ev
Unk_14992e0::~Unk_14992e0() {}

// @func 0x00261150
bool Unk_14992e0::Eval()
{
    auto n=GetNpc();
    auto s=(ScriptSkill*)m_pOwner;
    if (!slot<bool>(n,0x9b0,0) && !s->busy(n)) s->complete(n);
    return true;
}

// @func 0x002611d0 sym=_ZN11Unk_1499330D2Ev
// @func 0x002611e0 sym=_ZN11Unk_1499330D0Ev
Unk_1499330::~Unk_1499330() {}

// @func 0x002611f0
bool Unk_1499330::Eval()
{
    auto n=GetNpc();
    if (ticks(n)>I32(command(n)->field_1198)) ((ScriptSkill*)m_pOwner)->complete(n);
    return true;
}

// @func 0x00261220 sym=_ZN11Unk_1499380D2Ev
// @func 0x00261230 sym=_ZN11Unk_1499380D0Ev
Unk_1499380::~Unk_1499380() {}

// @func 0x00261240
void Unk_1499380::OnEnter()
{
    auto n=GetNpc();
    auto s=(ScriptSkill*)m_pOwner;
    auto c=command(n);
    if (!c->m_flag3) {
        auto p=resolve(n,0x11e0);
        if (p) {
            auto event=&at<Unk_Event>(p,0xc8);
            auto ctrl=(Unk_SsAnimateController*)c->pad_11c8;
            HandleEventAnimate(event,ctrl);
            if (!at<U8>(event,0x18)) TryHandleEvent(event,ctrl);
            if (at<U8>(event,0x18)) c->m_flag3=true;
            else s->complete(n);
            sub_0a7f5b0(p);
        } else s->complete(n);
    }
    s->flags=(s->flags&~1)|playing();
    lookMode<Unk_LookAimMode_1494e20>(n);
    sub_086a760(nav(n));
}

// @func 0x002613e0
void Unk_1499380::OnExit() { sub_00c0d00(chr(GetNpc()),"",0,"",0); }

// @func 0x00261400
bool Unk_1499380::Eval()
{
    auto n=GetNpc();
    auto s=(ScriptSkill*)m_pOwner;
    if (playing()) s->flags|=1;
    else if (s->flags&1) s->complete(n);
    at<U8>(n,0x5f1)|=16;
    return true;
}

// @func 0x00261450
bool Unk_1499380::playing()
{
    auto n=GetNpc();
    if (sub_0870fc0((Process*)n)) return true;
    auto ctrl=at<void*>(n,0x610);
    if (!ctrl) return false;
    for (U32 i=24;i<=28;++i) {
        auto anim=getScriptController(ctrl,i);
        if (anim && anim->sub_075daa0()) return true;
        auto simple=getSimpleController(ctrl,i);
        if (simple && (at<U8>(simple,0x34)&2)) return true;
    }
    return false;
}

// @func 0x002615b0 sym=_ZN11Unk_14993d0D2Ev
// @func 0x002615c0 sym=_ZN11Unk_14993d0D0Ev
Unk_14993d0::~Unk_14993d0() {}

// @func 0x002615d0
void Unk_14993d0::OnEnter()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    if (!child(n) || finished(child(n))) s->complete(n);
    else s->flags|=2;
}

// @func 0x00261610
void Unk_14993d0::OnExit()
{
    auto s=(ScriptSkill*)m_pOwner;
    if (s->flags&2) {
        runner(GetNpc())->DestroyChildBehavior(GetNpc());
        s->flags&=~2;
    }
}

// @func 0x00261650
bool Unk_14993d0::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    if (!child(n) || finished(child(n)) || !(s->flags&2)) s->complete(n);
    return true;
}

// @func 0x00261690 sym=_ZN11Unk_1499420D2Ev
// @func 0x002616a0 sym=_ZN11Unk_1499420D0Ev
Unk_1499420::~Unk_1499420() {}

// @func 0x002616b0
void Unk_1499420::OnEnter()
{
    auto n=GetNpc();
    auto c=command(n);
    if (auto pack=(const Unk_ActionPack*)sub_025dd30(c->field_11f0)) {
        BehaviorUseCap::Params params(pack,c->field_11ac);
        startChild<BehaviorUseCap>(n,params);
    }
    if (at<U8>(n,0x494)&2) lookMode<Unk_BuddyLookAimMode>(n);
}

// @func 0x002617b0
void Unk_1499420::OnExit()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    at<U32>(config(n),0x90)=0;
}

// @func 0x00261830
bool Unk_1499420::Eval()
{
    auto s=(ScriptSkill*)m_pOwner;
    auto n=GetNpc();
    auto b=child(n);
    if (!b || finished(b)) {
        if (b && (at<U32>(b,8)&3)==2) {
            sub_076ec60(action(n));
            s->complete(n);
            auto name=slot<const char*>(n,0x30);
            config(n);
            sub_0776d40(&g_1642b90,"npc %s can't enter requested cap %s\n",name,"");
            return false;
        }
        s->complete(n);
        transition(s,g_1587d20);
    }
    at<U8>(n,0x5f1)|=16;
    return true;
}

// @func 0x00261940 sym=_ZN11Unk_1499470D2Ev
// @func 0x00261950 sym=_ZN11Unk_1499470D0Ev
Unk_1499470::~Unk_1499470() {}

// @func 0x00261960
void Unk_1499470::OnEnter()
{
    auto n=GetNpc();
    auto c=command(n);
    BehaviorScavengeParams params(n,c->m_frame.GetLocatorWs().m_pos,c->field_11ac,1.f);
    params.field_50=c->field_1284;
    runner(n)->sub_010df00(n);
    auto b=new BehaviorScavenge(&params);
    runner(n)->ChangeChildBehavior(n,b);
}

// @func 0x00261a20
void Unk_1499470::OnExit()
{
    auto n=GetNpc();
    runner(n)->DestroyChildBehavior(n);
    ((ScriptSkill*)m_pOwner)->complete(n);
}

// @func 0x00261a60
bool Unk_1499470::Eval()
{
    auto n=GetNpc();
    auto b=child(n);
    if (b && !finished(b)) return true;
    if (b && (at<U32>(b,8)&3)==2) {
        sub_0776d40(&g_1642b90,"npc %s failed to scavenge (%s)\n",slot<const char*>(n,0x30),"");
        return false;
    }
    transition(m_pOwner,g_1587d20);
    return true;
}

// @func 0x00261af0 sym=_ZN11Unk_14994c0D2Ev
// @func 0x00261b00 sym=_ZN11Unk_14994c0D0Ev
Unk_14994c0::~Unk_14994c0() {}

// @func 0x00261b10 sym=_GLOBAL__sub_I_scripted_skill.cpp
U32 g_1587ca8;
U32 g_1587cac;
U32 g_1587cb0;
U32 g_1587cb4;
U32 g_1587cb8;
static struct Unk_Init1587ca8 {
    Unk_Init1587ca8() {
        g_1587ca8 = 0;
        g_1587cac = 150;
        g_1587cb0 = 300;
        g_1587cb4 = 300;
        g_1587cb8 = 0xc0000000;
    }
} s_init1587ca8;
Unk_SkillStateDesc g_1587cd8(sub_025d830,"CoverIdle",3);
Unk_SkillStateDesc g_1587cf0(sub_025d870,"PerchIdle",3);
Unk_SkillStateDesc g_1587d08(sub_025d8b0,"Throw",3);
Unk_SkillStateDesc g_1587d20(sub_025d8f0,"Idle",6);
Unk_SkillStateDesc g_1587d38(sub_025d930,"Stop",3);
Unk_SkillStateDesc g_1587d50(sub_025d970,"WaitForFriend",3);
Unk_SkillStateDesc g_1587d68(sub_025d9b0,"Surprise",3);
Unk_SkillStateDesc g_1587d80(sub_025d9f0,"StandAndShoot",3);
Unk_SkillStateDesc g_1587d98(sub_025da30,"MoveToPlayer",3);
Unk_SkillStateDesc g_1587db0(sub_025da70,"Give",3);
Unk_SkillStateDesc g_1587dc8(sub_025dab0,"MoveToPos",3);
Unk_SkillStateDesc g_1587de0(sub_025daf0,"Search",3);
Unk_SkillStateDesc g_1587df8(sub_025db30,"MoveToPosInSearch",3);
Unk_SkillStateDesc g_1587e10(sub_025db70,"Patrol",3);
Unk_SkillStateDesc g_1587e28(sub_025dbb0,"MoveToClosestAp",3);
Unk_SkillStateDesc g_1587e40(sub_025dbf0,"Turn",3);
Unk_SkillStateDesc g_1587e58(sub_025dc30,"WaitForNotBusy",3);
Unk_SkillStateDesc g_1587e70(sub_025dc70,"Wait",3);
Unk_SkillStateDesc g_1587e88(sub_025dcb0,"PlayAnimation",3);
Unk_SkillStateDesc g_1587cc0(sub_025dcf0,"WaitForBehavior",3);
Unk_SkillStateDesc g_1587ea0(sub_025dd80,"UseCap",3);
Unk_SkillStateDesc g_1587eb8(sub_025ddc0,"Scavenge",3);
Unk_SkillStateDesc g_1587ed0(sub_025de00,"Done",3);
