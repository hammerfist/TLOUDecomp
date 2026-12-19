// TU 132, 0x010e640..0x010f21c, 17 functions. No source path, between Behavior and TU 133.
// BehaviorShoot [N] type record 0x1576c10. Vtables 0x1481ac0 and 0x1481b60.
// Reconstructed by pending3. Private combat flag roles and external calls inferred.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;
static_assert(sizeof(BehaviorShoot)==0xa8,"registered size");
Unk_FsmStateDesc g_1576ca0;


// @func 0x0010e640
void* BehaviorShoot::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorShoot));
    return new(mem) BehaviorShoot(raw);
}

// @func 0x0010e7e0 sym=_ZN13BehaviorShoot6ParamsC2Ev
BehaviorShoot::Params::Params() : m_typeId(0x63be7a8a),field_06(0) {}

// @func 0x0010e800 sym=_ZN13BehaviorShootC2EPKv
BehaviorShoot::BehaviorShoot(const void* raw) : BehaviorFsm(0x63be7a8a)
{
    if (auto p=BehaviorPunOptional<Params>(raw,m_typeId)) params=*p;
}

// @func 0x0010e8f0
void BehaviorShoot::vf_50(Unk_Npc* n)
{
    Behavior::vf_50(n);
    {
        Unk_LookAimMode_1494eb0 mode{};   // value-initialized: the object is zeroed before the constructor runs
        sub_00ac0f0((Character*)n,"",0,"",&mode,2,-1.f);
    }
    sub_00b4de0((Character*)n);
    m_fsm.SetupNextState(&g_1576ca0,nullptr,0);
}

// @func 0x0010e990
void BehaviorShoot::sub_010e990()
{
    m_fsm.SetupNextState(&g_1576ca0,nullptr,0);
}

// @func 0x0010e9b0
void BehaviorShoot::vf_58(Unk_Npc* n)
{
    Behavior::vf_58(n);
    slot<void>(at<void*>(n,0xf60),0x60);
    sub_00c0d00((Character*)n,"",0,"",2);
}

// @func 0x0010e9f0
void BehaviorShoot::vf_60(Unk_Npc*)
{
    m_fsm.sub_0c02960();
    if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
}

// @func 0x0010ea20
Unk_BehaviorFsmState* BehaviorShoot::Active::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    Active* s = new Active;
    s->m_pDesc = d;
    return s;
}

// @func 0x0010ea60 sym=_ZN13BehaviorShootD2Ev
BehaviorShoot::~BehaviorShoot() {}

// @func 0x0010ea90 sym=_ZN13BehaviorShootD0Ev
// Compiler-generated deleting destructor

// @func 0x0010ead0 sym=_ZN13BehaviorShoot6ActiveD2Ev
BehaviorShoot::Active::~Active() {}

// @func 0x0010eae0 sym=_ZN13BehaviorShoot6ActiveD0Ev
// Compiler-generated deleting destructor

// @func 0x0010eaf0
void BehaviorShoot::Active::OnExit() {}

// @func 0x0010eb00
bool BehaviorShoot::Active::vf_30()
{
    auto n=m_pSelf->m_pNpc;
    auto c=slot<void*>(at<void*>(n,0x610),0x40);
    bool allowed=sub_010ec10();
    sub_086b570((Unk_NavCharacter*)n,2);
    if ((allowed && !slot<bool>(c,0x118)) || ((BehaviorShoot*)m_pSelf)->params.field_06)
        slot<void>(c,0x108);
    else if (!allowed && slot<bool>(c,0x118))
        slot<void>(c,0x110);
    auto state=at<void*>(n,0xf60);
    if (allowed && sub_010ef80()) {
        if (!slot<bool>(state,0x48)) slot<void>(state,0x58,1,-1.f);
    } else if (slot<bool>(state,0x48)) slot<void>(state,0x60);
    return true;
}

static bool combatFlag(Character* n)
{
    return GetCombatParams(n)->pad_00[0x15] || GetCombatParams(n)->pad_00[0x16];
}

// @func 0x0010ec10
bool BehaviorShoot::Active::sub_010ec10()
{
    auto n=(Character*)m_pSelf->m_pNpc;
    auto target=sub_009c740(n);
    if (!target) return false;
    if (sub_00a07a0(n)==27) {
        if (sub_020c9f0(target,sub_020b3c0(target,-1)).m_value>=901 &&
            (sub_020c9f0(target,target->field_78).m_value>149 ||
             sub_020c9f0(target,at<Unk_AiFrame>(target,0x54)).m_value>1500)) return false;
    } else if (!combatFlag(n) && !sub_020d100(target)) return false;
    if (!slot<void*>(n,0x850) && !sub_00b1200(n,sub_086b5d0(n)) && !combatFlag(n)) return false;
    if (combatFlag(n)) {
        auto aim=sub_020b6c0(target,sub_020cc60(target));
        auto delta=aim.m-at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
        auto forward=UnkQ_Rotate(sub_074a020(0).m_rot.m,_mm_setr_ps(0,0,1,0));
        if (_mm_cvtss_f32(UnkV_Dot3(forward,delta))>0.f) {
            auto pos=sub_020cc60(target);
            auto& handle=target->field_10;
            auto p=Unk_ProcessFromHandle(handle);
            auto diff=pos.m-at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m;
            if (__builtin_sqrtf(diff[0]*diff[0]+diff[2]*diff[2])>8.f) return false;
        }
    }
    auto block=at<void**>(n,0xf78);
    return block && *block ? sub_01b3c00(*block,n) : !sub_00b0c10(n);
}

// @func 0x0010ef80
bool BehaviorShoot::Active::sub_010ef80()
{
    auto n=(Character*)m_pSelf->m_pNpc;
    if (!slot<void*>(n,0x718)) return false;
    auto state=at<void*>(n,0xf60);
    auto c=slot<void*>(at<void*>(n,0x610),0x40);
    if (!(sub_00ba380(n) && slot<bool>(c,0x118))) {
        if (!combatFlag(n) || !sub_00b1c20(n,sub_086b5d0(n),45.f)) return false;
    }
    if (!sub_00c81c0(slot<const Unk_ActionPack*>(n,0x850))) {
        if (!slot<bool>(c,0x118) || !slot<bool>(c,0x128)) return false;
        auto info=at<void*>(at<void*>(n,0x600),0x10);
        if (info && (at<U64>(info,0x10)==g_1512b58 || at<U64>(info,0x10)==g_1512b60)) return false;
    }
    U32 mode=slot<U32>(state,0x20,U32(at<U8>(m_pSelf,0xa4)));
    if (mode-2<2) {
        Unk_NpcManagerAccessB access;
        return sub_00d3900(access.m_pMgr,n);
    }
    if (mode==5) slot<void>(n,0xa08);
    return false;
}
Unk_TypeRecord g_1576c10;
static Unk_StaticWord g_1576c00(0);
static Unk_StaticWord g_1576c04(150);
static Unk_StaticWord g_1576c08(300);
static Unk_StaticWord g_1576c0c(300);

// @func 0x0010f160 sym=_GLOBAL__sub_I_tu_0132.cpp
static struct Unk_Init132 {
    Unk_Init132() {
        const char* name="BehaviorShoot";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1576c10,(void*)name,type,(Unk_TypeCreateFn)BehaviorShoot::TypeFactory,
                    sizeof(BehaviorShoot),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1576c10,g_1520448);
        sub_00e9700(&g_1576ca0,BehaviorShoot::Active::StateFactory,"Active",3);
    }
} s_init132;
