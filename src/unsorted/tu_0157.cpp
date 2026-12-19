// TU 157, 0x012ac10..0x012b47b, 25 functions. No source path, grouped by adjacent AI behaviors.
// Reconstructed by pending3. BehaviorSearchAutonomous [N], vt 0x14838d0 [V]. Field roles inferred.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;
#include "unk/behavior-params.h"
class BehaviorSearchAutonomous : public BehaviorFsm {
public:
    class Idle : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;

    };
    class SearchMove : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~SearchMove() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;
        void OnExit() override;
        bool vf_30() override;
        void sub_012b2b0(Unk_Npc*);
    };
    static void* TypeFactory(void*,void*);
    ~BehaviorSearchAutonomous() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    struct Params {
        Params();
        Unk_BehaviorId m_typeId;
        struct Flags { U8 value : 2; Flags() { value=0; } } flags;   // copied as a whole byte [V 0x12ae10]
        Unk_BehaviorId field_08;
    };
    explicit BehaviorSearchAutonomous(const void*);
    void sub_012aea0();
    void sub_012aec0();
    void vf_48() override;
    Params params;
    bool idle,moving,first;
    I32 endFrame,attempts;
    float elapsed;
};
static_assert(sizeof(BehaviorSearchAutonomous)==0xc0,"registered size");
Unk_FsmStateDesc g_15782b8;
Unk_FsmStateDesc g_15782d0;

// @func 0x0012ac10 sym=_ZN24BehaviorSearchAutonomous6ParamsC2Ev
BehaviorSearchAutonomous::Params::Params() : m_typeId(0xcaeb8f70),field_08(0x3d3afcac) {}

// @func 0x0012ac30
void* BehaviorSearchAutonomous::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorSearchAutonomous));
    return new(mem) BehaviorSearchAutonomous(raw);
}

// @func 0x0012ad40 sym=_ZN24BehaviorSearchAutonomousC2EPKv
BehaviorSearchAutonomous::BehaviorSearchAutonomous(const void* raw) : BehaviorFsm(0xcaeb8f70),idle(false),moving(false),endFrame(0)
{
    // The original dereferences the result unconditionally. +0xb8 is not initialized here.
    params=*BehaviorPunOptional<Params>(raw,m_typeId);
}

// @func 0x0012ae30
void BehaviorSearchAutonomous::vf_50(Unk_Npc* n)
{
    Behavior::vf_50(n);
    idle=false;
    moving=false;
    first=false;
    attempts=0;
    elapsed=0;
    if (params.flags.value&1) {
        first=true;
        sub_012aea0();
    } else sub_012aec0();
}

// @func 0x0012aea0
void BehaviorSearchAutonomous::sub_012aea0() { m_fsm.SetupNextState(&g_15782d0,nullptr,0); }

// @func 0x0012aec0
void BehaviorSearchAutonomous::sub_012aec0() { m_fsm.SetupNextState(&g_15782b8,nullptr,0); }

// @func 0x0012aee0
void BehaviorSearchAutonomous::vf_58(Unk_Npc* n) { Behavior::vf_58(n); }

// @func 0x0012aef0
void BehaviorSearchAutonomous::vf_60(Unk_Npc*)
{
    m_fsm.sub_0c02960();
    if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
}

// @func 0x0012af20
void BehaviorSearchAutonomous::vf_48() {}

// @func 0x0012afb0 sym=_ZN24BehaviorSearchAutonomousD2Ev
BehaviorSearchAutonomous::~BehaviorSearchAutonomous() {}

// @func 0x0012afe0 sym=_ZN24BehaviorSearchAutonomousD0Ev
// Compiler-generated deleting destructor

static I32 contextFrame() { return at<I32>(at<void*>(GetContextProcess(),0xb0),0x10); }
static Unk_SearchKnowledge* knowledge(Unk_Npc* n)
{
    return at<Unk_SearchKnowledge*>(at<void*>(n,0xf40),0x118);
}

// @func 0x0012b040
void BehaviorSearchAutonomous::Idle::OnEnter()
{
    auto p=(BehaviorSearchAutonomous*)m_pSelf;
    p->idle=true;
    auto k=knowledge(p->m_pNpc);
    bool wait=sub_022adc0(k,3.f);
    p->endFrame=contextFrame()+(wait?1500:60);
    Unk_AiFrame time;
    time.m_value=contextFrame();
    sub_0229e70(k,3,time);
}

// @func 0x0012b0d0
void BehaviorSearchAutonomous::Idle::OnExit() { ((BehaviorSearchAutonomous*)m_pSelf)->idle=false; }

// @func 0x0012b0e0
bool BehaviorSearchAutonomous::Idle::vf_30()
{
    auto p=(BehaviorSearchAutonomous*)m_pSelf;
    if (contextFrame()>p->endFrame) {
        p->first=true;
        p->sub_012aea0();
    }
    return true;
}

// @func 0x0012b150
void BehaviorSearchAutonomous::SearchMove::OnEnter()
{
    auto p=(BehaviorSearchAutonomous*)m_pSelf;
    auto n=p->m_pNpc;
    p->moving=true;
    p->attempts=10000;
    sub_012b2b0(n);
    p->first=false;
}

// @func 0x0012b190
void BehaviorSearchAutonomous::SearchMove::OnExit() { ((BehaviorSearchAutonomous*)m_pSelf)->moving=false; }

// @func 0x0012b1a0
bool BehaviorSearchAutonomous::SearchMove::vf_30()
{
    auto p=(BehaviorSearchAutonomous*)m_pSelf;
    auto n=p->m_pNpc;
    if (p->m_pChildBehavior && (p->m_pChildBehavior->m_status&2)) p->sub_012aec0();
    else if (!g_15761d0[0x1c3] && p->attempts>0 && !sub_08729f0((Unk_NavCharacter*)n) &&
             !sub_022adc0(knowledge(n),3.f)) {
        p->elapsed+=GetProcessDeltaTime();
        if (p->elapsed>.1f) {
            auto child=p->m_pChildBehavior;
            if (child && child->m_typeId==0xb64f0905 && ((BehaviorSearch*)child)->sub_0115c50(n,3.f)) {
                sub_012b2b0(n);
                --p->attempts;
            } else p->elapsed=0;
        }
    }
    return true;
}

// @func 0x0012b2b0
void BehaviorSearchAutonomous::SearchMove::sub_012b2b0(Unk_Npc* n)
{
    auto p=(BehaviorSearchAutonomous*)m_pSelf;
    BehaviorSearch::Params args;
    args.field_04_0=1;
    args.m_lookAim=Unk_SearchLookAimMode();
    args.field_04_7=p->first;
    args.field_04_1=(p->params.flags.value>>1)&1;
    args.field_50=p->params.field_08;
    p->sub_010df00(n);
    p->ChangeChildBehavior(n,new BehaviorSearch(&args));
}


// @func 0x0012af30
Unk_BehaviorFsmState* BehaviorSearchAutonomous::Idle::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Idle* s = new Idle;
    s->m_pDesc = d;
    return s;
}

// @func 0x0012b020 sym=_ZN24BehaviorSearchAutonomous4IdleD2Ev
BehaviorSearchAutonomous::Idle::~Idle() {}

// @func 0x0012b030 sym=_ZN24BehaviorSearchAutonomous4IdleD0Ev
// Compiler-generated deleting destructor


// @func 0x0012af70
Unk_BehaviorFsmState* BehaviorSearchAutonomous::SearchMove::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    SearchMove* s = new SearchMove;
    s->m_pDesc = d;
    return s;
}

// @func 0x0012b130 sym=_ZN24BehaviorSearchAutonomous10SearchMoveD2Ev
BehaviorSearchAutonomous::SearchMove::~SearchMove() {}

// @func 0x0012b140 sym=_ZN24BehaviorSearchAutonomous10SearchMoveD0Ev
// Compiler-generated deleting destructor

Unk_TypeRecord g_1578228;
static Unk_StaticWord g_1578218(0);
static Unk_StaticWord g_157821c(150);
static Unk_StaticWord g_1578220(300);
static Unk_StaticWord g_1578224(300);

// @func 0x0012b3a0 sym=_GLOBAL__sub_I_tu_0157.cpp
static struct Unk_Init157 {
    Unk_Init157() {
        const char* name="BehaviorSearchAutonomous";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1578228,(void*)name,type,(Unk_TypeCreateFn)BehaviorSearchAutonomous::TypeFactory,
                    sizeof(BehaviorSearchAutonomous),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1578228,g_1520448);
        sub_00e9700(&g_15782b8,BehaviorSearchAutonomous::Idle::StateFactory,"Idle",3);
        sub_00e9700(&g_15782d0,BehaviorSearchAutonomous::SearchMove::StateFactory,"SearchMove",3);
    }
} s_init157;
