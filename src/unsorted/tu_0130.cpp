// TU 130, 0x010d460..0x010d9ad, 9 functions. No source path string. Module from neighboring behaviors.
// BehaviorCoverShoot [N] type registration, vtable 0x1481978 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0x317c91bc;

class BehaviorCoverShoot : public Behavior
{
public:
    struct Params {
        Params();
        Unk_BehaviorId m_typeId;
        U8 field_04,field_05;
        Unk_ShootFlagsB flagsB;
    };
    explicit BehaviorCoverShoot(const void* raw);
    ~BehaviorCoverShoot() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_60(Unk_Npc*) override;
    Params params;

};
static_assert(sizeof(BehaviorCoverShoot)==0x40,"registered size");


// @func 0x0010d460 sym=_ZN18BehaviorCoverShoot6ParamsC2Ev
BehaviorCoverShoot::Params::Params() : m_typeId(kTypeId),field_04(1),field_05(1) {}


// @func 0x0010d480
void* BehaviorCoverShoot::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorCoverShoot));
    return new(mem) BehaviorCoverShoot(raw);
}


// @func 0x0010d590 sym=_ZN18BehaviorCoverShootC2EPKv
BehaviorCoverShoot::BehaviorCoverShoot(const void* raw) : Behavior(kTypeId)
{
    if (auto p=BehaviorPunOptional<Params>(raw,m_typeId)) params=*p;
}


// @func 0x0010d640
void BehaviorCoverShoot::vf_50(Unk_Npc* n)
{
    Behavior::vf_50(n);
    U32 frames=300;
    Unk_Vec4 color(_mm_set1_ps(1));
    sub_0037890(n,"Shoot!",&frames,&color);
    sub_00c19f0((Character*)n,1.f);
    auto c=ctrl(n,8);
    auto point=slot<void*>(n,0x850);
    if (!point) return;
    auto target=sub_009c740((Character*)n);
    auto pos=sub_020b6c0(target,sub_020cc60(target));
    auto& frame=at<BoundFrame>(n,0xd0);
    Unk_Vec4 dir=pos.m-frame.GetLocatorWs().m_pos.m;
    auto q=sub_0c6e230(dir,Unk_Vec4(_mm_setr_ps(0,1,0,0)),true);
    BoundFrame a(frame),b(frame);
    auto loc=at<BoundFrame>(point,0x20).GetLocatorWs();
    a.SetLocatorWs(loc);
    b.SetLocatorWs(Locator(loc.m_pos.m,q.m));
    U32 bits=(params.field_05&0xeb)|(params.field_04?2:0)|0x14;
    sub_01d2cc0(at<void*>(n,0xf60),at<U16>(this,0x3a));
    if (!sub_01991c0(c,&b,bits)) sub_010dd90(0xa40164e8);
}


// @func 0x0010d820
void BehaviorCoverShoot::vf_60(Unk_Npc* n)
{
    auto c=ctrl(n,8);
    if (slot<bool>(at<void*>(n,0xf60),0x68)) sub_01991d0(c);
    if (slot<bool>(c,0x60)) return;
    auto target=sub_009c740((Character*)n);
    if (target && !sub_020d100(target)) sub_010dd90(0x6c7d190);
    else sub_010dae0();
}


// @func 0x0010d8c0
void BehaviorCoverShoot::vf_30(Unk_BehaviorRunner* n,void* e)
{
    if (*(U32*)e==0x693a259d) sub_019d970(ctrl((Unk_Npc*)n,8));
}


// @func 0x0010d8e0 sym=_ZN18BehaviorCoverShootD2Ev
BehaviorCoverShoot::~BehaviorCoverShoot() {}

// @func 0x0010d8f0 sym=_ZN18BehaviorCoverShootD0Ev
// Compiler-generated deleting destructor.


static Unk_StaticWord g_1576ab8(0);
static Unk_StaticWord g_1576abc(150);
static Unk_StaticWord g_1576ac0(300);
static Unk_StaticWord g_1576ac4(300);
Unk_TypeRecord g_1576ac8;


// @func 0x0010d910 sym=_GLOBAL__sub_I_tu_0130.cpp
static struct Unk_Init130 {
    Unk_Init130() {
        const char* name="BehaviorCoverShoot";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1576ac8,(void*)name,type,(Unk_TypeCreateFn)BehaviorCoverShoot::TypeFactory,
                    sizeof(BehaviorCoverShoot),StringToStringId("Behavior",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1576ac8,g_1520448);
    }
} s_init130;
