// TU 138, 0x0111500..0x0111a3d, 9 functions. No source path string. Module from neighboring behaviors.
// BehaviorTurnToFace [N] type registration, vtable 0x1481f50 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0xa3d17d9f;

#include "unk/ai-controller.h"
void sub_086adc0(Unk_NavCharacter*,U32);
static_assert(sizeof(BehaviorTurnToFace)==0x70,"registered size");


// @func 0x00111500 sym=_ZN18BehaviorTurnToFace6ParamsC2Ev
BehaviorTurnToFace::Params::Params() : m_typeId(kTypeId),field_04(0),field_10(_mm_setzero_ps()),field_20(1) {}


// @func 0x00111520
void* BehaviorTurnToFace::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorTurnToFace));
    return new(mem) BehaviorTurnToFace(raw);
}


// @func 0x001115e0 sym=_ZN18BehaviorTurnToFaceC2EPKv
BehaviorTurnToFace::BehaviorTurnToFace(const void* raw) : Behavior(kTypeId)
{
    auto params=new((U8*)this+0x40) Params;
    if (auto p=BehaviorPunOptional<Params>(raw,m_typeId)) {
        params->m_typeId=p->m_typeId;
        params->field_04=p->field_04;
        params->field_10=p->field_10;
        params->field_20=p->field_20;
    }
}


// @func 0x00111690
void BehaviorTurnToFace::vf_50(Unk_Npc* n)
{
    Behavior::vf_50(n);
    auto c=(Character*)n;
    auto nav=(Unk_NavCharacter*)n;
    auto& p=at<Params>(this,0x40);
    Unk_Vec4 dir;
    if (p.field_04==1) dir=p.field_10;
    else if (!p.field_04) {
        auto target=sub_009c740(c);
        if (!target) { sub_010dd90(0xcb3fe56f); return; }
        auto pos=sub_020b6c0(target,sub_020cc60(target));
        auto loc=at<BoundFrame>(n,0xd0).GetParentSpace();
        dir.m=UnkQ_InvRotate(loc->m_rot.m,pos.m-loc->m_pos.m);
    } else { sub_010dd90(0x88de7166); return; }
    auto dest=sub_00c0ea0(c,dir);
    auto pos=at<Unk_Vec4>(n,0x110);
    sub_086a680(nav,dest);
    {
        Unk_LookAimAtPoint mode(dest,false);
        sub_00ac0f0(c,"",0,"",&mode,2,-1.f);
    }
    if (sub_0867170(nav)) sub_0869fc0(c,-1.f);
    else {
        Unk_NavMoveParams params={};
        params.m_00=1.f;
        params.m_04=p.field_20;
        sub_0869710(c,&pos,&params);
    }
    if (!sub_086b7d0(nav) && !slot<bool>(n,0x9b0,0)) sub_010dae0();
}


// @func 0x00111890
void BehaviorTurnToFace::vf_58(Unk_Npc* n)
{
    Behavior::vf_58(n);
    sub_086adc0((Unk_NavCharacter*)n,0);
    if (m_status!=kStatusFailed) sub_00c0d00((Character*)n,"",0,"",2);
}


// @func 0x001118e0
void BehaviorTurnToFace::vf_60(Unk_Npc* n)
{
    if (sub_0649970()!=3)
        if (auto c=slot<void*>(at<void*>(n,0x610),0x40)) slot<void>(c,0x110);
    bool active=sub_086b7d0((Unk_NavCharacter*)n);
    bool blocked=slot<bool>(n,0x9b0,0);
    // Q14: the condition is held in a bool before the branch, as in the image.
    bool done=sub_086b8b0((Character*)n).m_value>300 || !(active || blocked);
    if (done)
        sub_010dae0();
}


// @func 0x00111970 sym=_ZN18BehaviorTurnToFaceD2Ev
BehaviorTurnToFace::~BehaviorTurnToFace() {}

// @func 0x00111980 sym=_ZN18BehaviorTurnToFaceD0Ev
// Compiler-generated deleting destructor.


U32 g_1576fe0[4];
Unk_TypeRecord g_1576ff0;


// @func 0x001119a0 sym=_GLOBAL__sub_I_tu_0138.cpp
static struct Unk_Init138 {
    Unk_Init138() {
        g_1576fe0[0]=0;
        g_1576fe0[1]=150;
        g_1576fe0[2]=300;
        g_1576fe0[3]=300;
        const char* name="BehaviorTurnToFace";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1576ff0,(void*)name,type,(Unk_TypeCreateFn)BehaviorTurnToFace::TypeFactory,
                    sizeof(BehaviorTurnToFace),StringToStringId("Behavior",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1576ff0,g_1520448);
    }
} s_init138;
