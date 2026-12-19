// TU 129, 0x010cdb0..0x010d45b, 24 functions. No source path, grouped by adjacent AI behaviors.
// Reconstructed by pending3. BehaviorPerch [N], vt 0x1481848 [V]. Field roles inferred.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;

class BehaviorPerch : public BehaviorFsm {
public:
    class Idle : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Idle() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
    class Shooting : public Unk_BehaviorFsmState {
    public:
        using Unk_BehaviorFsmState::Unk_BehaviorFsmState;
        ~Shooting() override;
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc*,void*);
        void OnEnter() override;

        bool vf_30() override;

    };
    static void* TypeFactory(void*,void*);
    ~BehaviorPerch() override;
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    BehaviorPerch();
    bool sub_010cf00(Unk_Npc*);
    void sub_010cf30();
    void sub_010d0a0();
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_48() override;
    U32 vf_80() override;
    bool done;
};
static_assert(sizeof(BehaviorPerch)==0xa8,"registered size");
Unk_FsmStateDesc g_1576a88;
Unk_FsmStateDesc g_1576aa0;

// @func 0x0010cdb0
void* BehaviorPerch::TypeFactory(void*,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorPerch));
    return new(mem) BehaviorPerch;
}

// @func 0x0010ce30 sym=_ZN13BehaviorPerchC2Ev
BehaviorPerch::BehaviorPerch() : BehaviorFsm(0x425f0c99),done(false) {}

// @func 0x0010cea0
void BehaviorPerch::vf_50(Unk_Npc* n)
{
    done=false;
    Behavior::vf_50(n);
    if (sub_010cf00(n)) m_fsm.SetupNextState(&g_1576a88,nullptr,0);
    else sub_010dd90(0xccb402f6);
}

// @func 0x0010cf00
bool BehaviorPerch::sub_010cf00(Unk_Npc* n)
{
    auto pack=slot<void*>(n,0x850);
    return pack && at<U32>(pack,8)==0xac710204;
}

// @func 0x0010cf30
void BehaviorPerch::sub_010cf30() { m_fsm.SetupNextState(&g_1576a88,nullptr,0); }

// @func 0x0010cf50
void BehaviorPerch::vf_58(Unk_Npc* n)
{
    sub_086adc0((Unk_NavCharacter*)n,0);
    sub_086b570((Unk_NavCharacter*)n,0);
    Behavior::vf_58(n);
}

// @func 0x0010cf80
void BehaviorPerch::vf_60(Unk_Npc* n)
{
    if (!sub_010cf00(n)) sub_010dd90(0xccb402f6);
    else if (done) sub_010dae0();
    else {
        m_fsm.sub_0c02960();
        if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
    }
}

// @func 0x0010d000
void BehaviorPerch::vf_30(Unk_BehaviorRunner*,void* e)
{
    if (*(U32*)e==0x693a259d) done=true;
}

// @func 0x0010d010
void BehaviorPerch::vf_48() {}

// @func 0x0010d0a0
void BehaviorPerch::sub_010d0a0() { m_fsm.SetupNextState(&g_1576aa0,nullptr,0); }

// @func 0x0010d0c0 sym=_ZN13BehaviorPerchD2Ev
BehaviorPerch::~BehaviorPerch() {}

// @func 0x0010d0f0 sym=_ZN13BehaviorPerchD0Ev
// Compiler-generated deleting destructor

// @func 0x0010d130
U32 BehaviorPerch::vf_80() { return 0xa0; }

// @func 0x0010d160
void BehaviorPerch::Idle::OnEnter() {}

// @func 0x0010d170
bool BehaviorPerch::Idle::vf_30()
{
    if (sub_00add70((Character*)m_pSelf->m_pNpc))
        m_pSelf->m_fsm.SetupNextState(&g_1576aa0,nullptr,0);
    return true;
}

// @func 0x0010d1b0
void BehaviorPerch::Shooting::OnEnter() {}

// @func 0x0010d1e0
bool BehaviorPerch::Shooting::vf_30()
{
    auto n=(Character*)m_pSelf->m_pNpc;
    if (!sub_00add70(n)) {
        m_pSelf->m_fsm.SetupNextState(&g_1576a88,nullptr,0);
        return true;
    }
    auto target=sub_009c740(n);
    if (target && (at<U8>(target,0x1fd)&1)) {
        const auto* loc=at<BoundFrame>(n,0xd0).GetParentSpace();
        auto pos=sub_02118a0(target,sub_020b6c0(target,sub_020cc60(target)));
        Unk_Vec4 local=UnkQ_InvRotate(loc->m_rot.m,pos.m-loc->m_pos.m);
        sub_086b390(n,"",0,"",&local,0);
        sub_086a680((Unk_NavCharacter*)n,local);
        sub_086a930((Unk_NavCharacter*)n,&local,0);
    }
    auto state=at<void*>(n,0xf60);
    auto c=slot<void*>(at<void*>(n,0x610),0x40);
    auto mode=slot<U32>(state,0x28,12);
    if (mode==5) slot<void>(c,0xb0);
    else if (mode==3) slot<void>(c,0xc8);
    return true;
}


// @func 0x0010d020
Unk_BehaviorFsmState* BehaviorPerch::Idle::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Idle* s = new Idle;
    s->m_pDesc = d;
    return s;
}

// @func 0x0010d140 sym=_ZN13BehaviorPerch4IdleD2Ev
BehaviorPerch::Idle::~Idle() {}

// @func 0x0010d150 sym=_ZN13BehaviorPerch4IdleD0Ev
// Compiler-generated deleting destructor


// @func 0x0010d060
Unk_BehaviorFsmState* BehaviorPerch::Shooting::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Shooting* s = new Shooting;
    s->m_pDesc = d;
    return s;
}

// @func 0x0010d1c0 sym=_ZN13BehaviorPerch8ShootingD2Ev
BehaviorPerch::Shooting::~Shooting() {}

// @func 0x0010d1d0 sym=_ZN13BehaviorPerch8ShootingD0Ev
// Compiler-generated deleting destructor

Unk_TypeRecord g_15769f8;
static Unk_StaticWord g_15769e8(0);
static Unk_StaticWord g_15769ec(150);
static Unk_StaticWord g_15769f0(300);
static Unk_StaticWord g_15769f4(300);

// @func 0x0010d380 sym=_GLOBAL__sub_I_tu_0129.cpp
static struct Unk_Init129 {
    Unk_Init129() {
        const char* name="BehaviorPerch";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_15769f8,(void*)name,type,(Unk_TypeCreateFn)BehaviorPerch::TypeFactory,
                    sizeof(BehaviorPerch),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15769f8,g_1520448);
        sub_00e9700(&g_1576a88,BehaviorPerch::Idle::StateFactory,"Idle",3);
        sub_00e9700(&g_1576aa0,BehaviorPerch::Shooting::StateFactory,"Shooting",3);
    }
} s_init129;
