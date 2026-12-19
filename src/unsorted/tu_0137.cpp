// TU 137, 0x0111000..0x01114fd, 10 functions. No source path string. Module from neighboring behaviors.
// BehaviorShootMoving [N] type registration, vtable 0x1481eb8 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
#include "unk/behavior-params.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0xb0f44240;

class BehaviorShootMoving : public BehaviorMoveTo
{
public:
    struct Params {
        Params();
        U32 m_typeId;
        BehaviorMoveTo::Params move;
        Unk_ShootFlagsA flagsA;          // +0xe0
        Unk_ShootFlagsB flagsB;          // +0xe1
        U8 field_e2;
    };
    explicit BehaviorShootMoving(const void* raw);
    ~BehaviorShootMoving() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    void vf_30(Unk_BehaviorRunner*,void*) override;
    Unk_ShootFlagsA flagsA;    // +0x13a
    Unk_ShootFlagsB flagsB;    // +0x13b
    I32 frame;
    U8 field_140;
};
static_assert(offsetof(BehaviorShootMoving,frame)==0x13c,"clock frame");
static_assert(sizeof(BehaviorShootMoving)==0x150,"registered size");


// @func 0x00111000 sym=_ZN19BehaviorShootMoving6ParamsC2Ev
BehaviorShootMoving::Params::Params() : m_typeId(kTypeId),move(0),field_e2(0) {}


// @func 0x00111040
void* BehaviorShootMoving::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorShootMoving));
    return new(mem) BehaviorShootMoving(raw);
}


// @func 0x00111080 sym=_ZN19BehaviorShootMovingC2EPKv
BehaviorShootMoving::BehaviorShootMoving(const void* raw) : BehaviorMoveTo(kTypeId),frame(-3000000)
{
    auto p=BehaviorPunRequired<Params>(raw,m_typeId);
    flagsA=p->flagsA;
    flagsB=p->flagsB;
    m_params=p->move;
    field_140=p->field_e2;
}


// @func 0x00111210
void BehaviorShootMoving::vf_50(Unk_Npc* n)
{
    {
        Unk_LookAimMode_1494eb0 mode{};   // value-initialized: the object is zeroed before the constructor runs
        sub_00ac0f0((Character*)n,"",0,"",&mode,1,-1.f);
    }
    sub_00c0b60((Character*)n,0xace80b52,1);
    sub_08721b0((Character*)n,2,2);
    BehaviorShoot::Params p;
    p.field_06=field_140;
    sub_010df00(n);
    ChangeChildBehavior(n,new BehaviorShoot(&p));
    BehaviorMoveTo::vf_50(n);
}

// @func 0x00111300
void BehaviorShootMoving::vf_58(Unk_Npc* n)
{
    BehaviorMoveTo::vf_58(n);
    sub_00c0bf0((Character*)n,1);
    sub_00c0d00((Character*)n,"",0,"",1);
    sub_0872260((Character*)n,2);
    DestroyChildBehavior(n);
}

// @func 0x00111360
void BehaviorShootMoving::vf_60(Unk_Npc* n) { BehaviorMoveTo::vf_60(n); }

// @func 0x00111370
void BehaviorShootMoving::vf_30(Unk_BehaviorRunner* n,void* event)
{
    BehaviorMoveTo::vf_30(n,event);
    if (*(U32*)event==0x5ff3b8cf) {
        // Only the low response byte and the value type are meaningful.
        at<U8>(event,0x18)=at<I32>(at<void*>(n,0xb0),0x10)-frame<300;
        at<U32>(event,0x24)=1;
    }
}


// @func 0x001113e0 sym=_ZN19BehaviorShootMovingD2Ev
BehaviorShootMoving::~BehaviorShootMoving() {}

// @func 0x00111420 sym=_ZN19BehaviorShootMovingD0Ev
// Compiler-generated deleting destructor.


static Unk_StaticWord g_1576f40(0);
static Unk_StaticWord g_1576f44(150);
static Unk_StaticWord g_1576f48(300);
static Unk_StaticWord g_1576f4c(300);
Unk_TypeRecord g_1576f50;


// @func 0x00111460 sym=_GLOBAL__sub_I_tu_0137.cpp
static struct Unk_Init137 {
    Unk_Init137() {
        const char* name="BehaviorShootMoving";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1576f50,(void*)name,type,(Unk_TypeCreateFn)BehaviorShootMoving::TypeFactory,
                    sizeof(BehaviorShootMoving),StringToStringId("BehaviorMoveTo",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1576f50,g_1520448);
    }
} s_init137;
