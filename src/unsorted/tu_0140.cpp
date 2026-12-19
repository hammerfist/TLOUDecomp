// TU 140, 0x0111e60..0x01121cd, 10 functions. No source path string. Module from neighboring behaviors.
// BehaviorPatrol [N] type registration, vtable 0x1482070 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0x30277238;
// TU 225 keeps its controller class private. Bind its three member symbols.
void patrolCtor(void*) __asm__("_ZN10Unk_PatrolC2Ev");
void patrolStop(void*,Character*) __asm__("_ZN10Unk_Patrol11sub_01c9620EP9Character");
bool patrolUpdate(void*,Character*) __asm__("_ZN10Unk_Patrol11sub_01c9720EP9Character");
void sub_01c88a0(void*,Character*,const U32*);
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
static_assert(sizeof(BehaviorPatrol)==0xb0,"registered size");


// @func 0x00111e60 sym=_ZN14BehaviorPatrol6ParamsC2Ev
BehaviorPatrol::Params::Params() : m_typeId(kTypeId), route(0) {}


// @func 0x00111e70
void* BehaviorPatrol::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorPatrol));
    return new(mem) BehaviorPatrol(raw);
}


// @func 0x00111eb0 sym=_ZN14BehaviorPatrolC2EPKv
BehaviorPatrol::BehaviorPatrol(const void* raw) : Behavior(kTypeId)
{
    patrolCtor(patrol);
    params=*BehaviorPunRequired<Params>(raw,m_typeId);
}


// @func 0x00111f70
void BehaviorPatrol::vf_50(Unk_Npc* n)
{
    at<U32>(at<void*>(n,0xf18),0x840)=0;
    RECON_ASSERT(at<void*>(n,0xf30),"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",0x303);
    at<U8>(at<void*>(n,0xf30),0)|=4;
    auto c=(Character*)n;
    sub_086a1d0(c,sub_00993e0(c),-1);
    {
        Unk_LookAimMode_1494f88 mode = Unk_LookAimMode_1494f88();
        sub_00ac0f0(c,"",0,"",&mode,1,-1.f);
    }
    U32 args[]={params.route,0,0xffffffff};
    sub_01c88a0(patrol,c,args);
}


// @func 0x00112080
void BehaviorPatrol::vf_60(Unk_Npc* n)
{
    if (patrolUpdate(patrol,(Character*)n) && at<I32>(patrol,0)==4)
        sub_010dae0();
}


// @func 0x001120b0
void BehaviorPatrol::vf_58(Unk_Npc* n)
{
    patrolStop(patrol,(Character*)n);
    if (auto info=sub_09f9630(anim(n))) at<float>(info,0xa0)=1.f;
}


// @func 0x001120f0
void BehaviorPatrol::vf_48() {}


// @func 0x00112100 sym=_ZN14BehaviorPatrolD2Ev
BehaviorPatrol::~BehaviorPatrol() {}

// @func 0x00112110 sym=_ZN14BehaviorPatrolD0Ev
// Compiler-generated deleting destructor.


static Unk_StaticWord g_1577118(0);
static Unk_StaticWord g_157711c(150);
static Unk_StaticWord g_1577120(300);
static Unk_StaticWord g_1577124(300);
Unk_TypeRecord g_1577128;


// @func 0x00112130 sym=_GLOBAL__sub_I_tu_0140.cpp
static struct Unk_Init140 {
    Unk_Init140() {
        const char* name="BehaviorPatrol";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1577128,(void*)name,type,(Unk_TypeCreateFn)BehaviorPatrol::TypeFactory,
                    sizeof(BehaviorPatrol),StringToStringId("Behavior",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1577128,g_1520448);
    }
} s_init140;
