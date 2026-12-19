// TU 139, 0x0111a40..0x0111e5f, 9 functions. No source path string. Module from neighboring behaviors.
// BehaviorRileyTaunt [N] type registration, vtable 0x1481fe0 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0x9dc3be33;

class BehaviorRileyTaunt : public Behavior
{
public:
    struct Params {
        Params();
        U32 m_typeId;
    };
    explicit BehaviorRileyTaunt(const void* raw);
    ~BehaviorRileyTaunt() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    Params params;
    AnimAction action;
    bool done;
};
static_assert(sizeof(BehaviorRileyTaunt)==0x60,"registered size");


// @func 0x00111a40 sym=_ZN18BehaviorRileyTaunt6ParamsC2Ev
BehaviorRileyTaunt::Params::Params() : m_typeId(kTypeId) {}


// @func 0x00111a50
void* BehaviorRileyTaunt::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorRileyTaunt));
    return new(mem) BehaviorRileyTaunt(raw);
}


// @func 0x00111b90 sym=_ZN18BehaviorRileyTauntC2EPKv
BehaviorRileyTaunt::BehaviorRileyTaunt(const void* raw) : Behavior(kTypeId)
{
    params=*BehaviorPunRequired<Params>(raw,m_typeId);
}


// @func 0x00111c50
void BehaviorRileyTaunt::vf_50(Unk_Npc* n)
{
    action.Reset();
    done=false;
    Behavior::vf_50(n);
    sub_08691d0((Character*)n,"",0,"");
    action.sub_09c80f0(anim(n),0x1c25c073,0,nullptr,false,false,.4f,.4f,1,2,0);
}


// @func 0x00111cf0
void BehaviorRileyTaunt::vf_58(Unk_Npc* n)
{
    Behavior::vf_58(n);
    if (sub_0869230((Character*)n)) sub_0869210((Character*)n,"",0,"");
    if (!done) {
        action.Request(anim(n),0x39513371,0,nullptr,-1.f);
        done=true;
    }
}


// @func 0x00111d70
void BehaviorRileyTaunt::vf_60(Unk_Npc* n)
{
    action.Update(anim(n));
    if (action.m_1c!=1) {
        sub_010dae0();
        done=true;
    }
}


// @func 0x00111db0 sym=_ZN18BehaviorRileyTauntD2Ev
BehaviorRileyTaunt::~BehaviorRileyTaunt() {}

// @func 0x00111dc0 sym=_ZN18BehaviorRileyTauntD0Ev
// Compiler-generated deleting destructor.


static Unk_StaticWord g_1577080(0);
Unk_TypeRecord g_1577088;


// @func 0x00111de0 sym=_GLOBAL__sub_I_tu_0139.cpp
static struct Unk_Init139 {
    Unk_Init139() {

        const char* name="BehaviorRileyTaunt";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1577088,(void*)name,type,(Unk_TypeCreateFn)BehaviorRileyTaunt::TypeFactory,
                    sizeof(BehaviorRileyTaunt),StringToStringId("Behavior",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1577088,g_1520448);
    }
} s_init139;
