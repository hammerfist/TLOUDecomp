// TU 142, 0x01129a0..0x0112dbf, 9 functions. No source path string. Module from neighboring behaviors.
// BehaviorInvestigate [N] type registration, vtable 0x1482190 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0x6f150faf;

class BehaviorInvestigate : public Behavior
{
public:
    struct Params {
        Params();
        U32 m_typeId;
    };
    explicit BehaviorInvestigate(const void* raw);
    ~BehaviorInvestigate() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_58(Unk_Npc*) override;
    void vf_60(Unk_Npc*) override;
    Params params;
    AnimAction action;
    bool done;
};
static_assert(sizeof(BehaviorInvestigate)==0x60,"registered size");


// @func 0x001129a0 sym=_ZN19BehaviorInvestigate6ParamsC2Ev
BehaviorInvestigate::Params::Params() : m_typeId(kTypeId) {}


// @func 0x001129b0
void* BehaviorInvestigate::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorInvestigate));
    return new(mem) BehaviorInvestigate(raw);
}


// @func 0x00112af0 sym=_ZN19BehaviorInvestigateC2EPKv
BehaviorInvestigate::BehaviorInvestigate(const void* raw) : Behavior(kTypeId)
{
    params=*BehaviorPunRequired<Params>(raw,m_typeId);
}


// @func 0x00112bb0
void BehaviorInvestigate::vf_50(Unk_Npc* n)
{
    action.Reset();
    done=false;
    Behavior::vf_50(n);
    sub_08691d0((Character*)n,"",0,"");
    action.sub_09c80f0(anim(n),0x55dd5b63,0,nullptr,false,false,.4f,.4f,1,2,0);
}


// @func 0x00112c50
void BehaviorInvestigate::vf_58(Unk_Npc* n)
{
    Behavior::vf_58(n);
    if (sub_0869230((Character*)n)) sub_0869210((Character*)n,"",0,"");
    if (!done) {
        action.Request(anim(n),0x39513371,0,nullptr,-1.f);
        done=true;
    }
}


// @func 0x00112cd0
void BehaviorInvestigate::vf_60(Unk_Npc* n)
{
    action.Update(anim(n));
    if (action.m_1c!=1) {
        sub_010dae0();
        done=true;
    }
}


// @func 0x00112d10 sym=_ZN19BehaviorInvestigateD2Ev
BehaviorInvestigate::~BehaviorInvestigate() {}

// @func 0x00112d20 sym=_ZN19BehaviorInvestigateD0Ev
// Compiler-generated deleting destructor.


static Unk_StaticWord g_1577258(0);
Unk_TypeRecord g_1577260;


// @func 0x00112d40 sym=_GLOBAL__sub_I_tu_0142.cpp
static struct Unk_Init142 {
    Unk_Init142() {

        const char* name="BehaviorInvestigate";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1577260,(void*)name,type,(Unk_TypeCreateFn)BehaviorInvestigate::TypeFactory,
                    sizeof(BehaviorInvestigate),StringToStringId("Behavior",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1577260,g_1520448);
    }
} s_init142;
