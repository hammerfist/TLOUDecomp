// TU 159, 0x012c090..0x012cb6d, 11 functions. No source path string. Module from neighboring behaviors.
// BehaviorFollow [N] type registration, vtable 0x1483b30 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0x51a93e62;

#include "unk/nav.h"
#include "unk/ai-controller.h"
static_assert(sizeof(BehaviorFollow)==0x70,"registered size");


// @func 0x0012c1d0 sym=_ZN14BehaviorFollow6ParamsC2Ev
BehaviorFollow::Params::Params() : m_typeId(kTypeId),field_04(0) {}


// @func 0x0012c090
void* BehaviorFollow::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorFollow));
    return new(mem) BehaviorFollow(raw);
}


// @func 0x0012c1e0 sym=_ZN14BehaviorFollowC2EPKv
BehaviorFollow::BehaviorFollow(const void* raw) : Behavior(kTypeId)
{
    auto params=new((U8*)this+0x34) Params;
    at<I32>(this,0x60)=0;
    auto p=BehaviorPunRequired<Params>(raw,m_typeId);
    if (p) {
        params->m_typeId=p->m_typeId;
        at<U8>(this,0x38)=((const U8*)p)[4];
    }
}


// @func 0x0012c2a0
void BehaviorFollow::sub_012c2a0(Unk_Npc* n,Unk_FollowSettings* s)
{
    auto c=(Character*)n;
    auto nav=(Unk_NavCharacter*)n;
    auto dc=(void*)s->m_pDcSettings;
    auto p=Unk_ProcessFromHandleUnchecked(s->m_hLeader);
    ProcessSnapshot* leader=nullptr;
    if (p) {
        auto snap=at<ProcessSnapshot*>(p,0x80);
        if (snap && sub_0a73a90(snap)) {
            auto record=sub_07dc960();
            snap=at<ProcessSnapshot*>(p,0x80);
            if (Unk_TypeRecordIsA(at<void*>(snap,8),record)) leader=snap;
        }
    }
    auto& frame=at<BoundFrame>(n,0xd0);
    auto& tick=at<I32>(this,0x60);
    auto& last=at<Unk_Vec4>(this,0x50);
    if (auto pack=(TraversalActionPack*)sub_0868880(nav)) {
        last=pack->sub_0891040();
        tick=at<I32>(at<void*>(n,0xb0),0x10);
        return;
    }
    if (!(at<U16>(n,0xcd8)&0x80)) return;
    if ((at<U8>(this,0x38)&1) && at<I32>(at<void*>(n,0xb0),0x10)-tick<1500) {
        auto d=last.m-frame.GetLocatorWs().m_pos.m;
        auto r=at<float>(dc,0x1c);
        if (r*r>d[0]*d[0]+d[2]*d[2]) s->field_20|=3;
    }
    Unk_FollowEval eval;
    EvaluateFollowPosition(c,s,(U8*)n+0x2bb0,&eval);
    sub_01089a0(c,at<float>(&eval,8));
    if (eval.m_result!=6) { sub_010dae0(); return; }
    auto dest=at<Unk_Vec4>(n,0x2bc0);
    U32 mode=eval.pad_04[0];
    if ((at<U16>(n,0xcd8)&0x40) && !sub_086b810(nav)) {
        auto flags=at<U8>(n,0x2bb0);
        auto d=at<Unk_Vec4>(n,0x2c60).m-dest.m;
        if (!((flags^at<U8>(n,0x2c50))&2) && _mm_cvtss_f32(UnkV_Dot3(d,d))<.04f &&
            ((flags&2) || mode==at<U32>(n,0x668))) {
            UpdateCurrentFollowEval(c);
            return;
        }
    }
    UseNextFollowEval(c);
    // As in the original, successful evaluation assumes a valid leader snapshot.
    auto parent=frame.GetParentSpace();
    auto& ref=at<BoundFrame>(leader,0x60);
    Unk_Vec4 aim=UnkQ_InvRotate(parent->m_rot.m,ref.GetLocatorWs().m_pos.m-parent->m_pos.m);
    bool targeted=false;
    if (at<U8>(this,0x38)&2) {
        parent=frame.GetParentSpace();
        auto q=ref.GetLocatorWs().m_rot;
        auto target=sub_009c740(c);
        sub_07c27c0(leader);
        if (target && (at<U8>(this,0x38)&4)) {
            parent=frame.GetParentSpace();
            auto pt=sub_020b6c0(target,sub_020cc60(target));
            aim.m=UnkQ_InvRotate(parent->m_rot.m,pt.m-parent->m_pos.m);
            targeted=true;
        } else {
            auto fwd=UnkQ_Rotate(q.m,_mm_setr_ps(0,0,1,0))*_mm_set1_ps(100);
            aim.m=dest.m+UnkQ_InvRotate(parent->m_rot.m,fwd);
        }
    }
    sub_08682c0(nav);
    bool moving=sub_086a5b0(nav,mode);
    if (targeted && !moving) {
        sub_08721b0(c,2,1);
        sub_086a680(nav,aim);
    } else sub_086a760(nav);
    auto pack=(at<U8>(n,0x2c50)&2)?CreateFollowCoverAp(c,s):nullptr;
    Unk_NavMoveParams args={};
    if (pack) {
        args.m_04=mode?mode:1;
        MoveToActionPack(c,(const Unk_ActionPack*)pack,&args);
    } else {
        args.m_00=.2f;
        args.m_04=mode;
        args.m_0c=1;
        sub_0869710(c,&dest,&args);
    }
    at<Unk_Vec4>(this,0x40)=dest;
}

// @func 0x0012c890
void BehaviorFollow::vf_50(Unk_Npc* n)
{
    at<I32>(this,0x60)=0x70000000;
    at<Unk_Vec4>(this,0x40)=at<Unk_Vec4>(n,0x110);
    Unk_FollowSettings settings;
    if (!sub_00de9f0((Character*)n,&settings)) { sub_010dd90(0xa04f66e6); return; }
    if (at<U8>(this,0x38)&4) {
        BehaviorShoot::Params args;
        sub_010df00(n);
        ChangeChildBehavior(n,new BehaviorShoot(&args));
        if (auto c=slot<void*>(at<void*>(n,0x610),0x40)) slot<void>(c,0x90,1);
    }
    sub_012c2a0(n,&settings);
    Behavior::vf_50(n);
}

// @func 0x0012c9a0
void BehaviorFollow::vf_58(Unk_Npc* n)
{
    Behavior::vf_58(n);
    DestroyChildBehavior(n);
    sub_01089a0((Character*)n,1.f);
}

// @func 0x0012c9e0
void BehaviorFollow::vf_60(Unk_Npc* n)
{
    Unk_FollowSettings settings;
    if (!sub_00de9f0((Character*)n,&settings)) { sub_010dd90(0xa04f66e6); return; }
    sub_012c2a0(n,&settings);
    auto mode=sub_086b7c0((Character*)n);
    if (mode==4) sub_010dd90(0xb840f19e);
    else if ((mode==0 || mode==2) && sub_086b8b0((Character*)n).m_value>=301)
        sub_010dd90(0x3e82d92d);
}

// @func 0x0012ca90
void BehaviorFollow::vf_30(Unk_BehaviorRunner*,void*) {}


// @func 0x0012caa0 sym=_ZN14BehaviorFollowD2Ev
BehaviorFollow::~BehaviorFollow() {}

// @func 0x0012cab0 sym=_ZN14BehaviorFollowD0Ev
// Compiler-generated deleting destructor.


static Unk_StaticWord g_15783b8(0);
static Unk_StaticWord g_15783bc(150);
static Unk_StaticWord g_15783c0(300);
static Unk_StaticWord g_15783c4(300);
Unk_TypeRecord g_15783c8;


// @func 0x0012cad0 sym=_GLOBAL__sub_I_tu_0159.cpp
static struct Unk_Init159 {
    Unk_Init159() {
        const char* name="BehaviorFollow";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_15783c8,(void*)name,type,(Unk_TypeCreateFn)BehaviorFollow::TypeFactory,
                    sizeof(BehaviorFollow),StringToStringId("Behavior",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15783c8,g_1520448);
    }
} s_init159;
