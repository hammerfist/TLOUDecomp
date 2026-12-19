// TU 126, 0x010ad70..0x010b24f, 9 functions. No source path string. Module from neighboring behaviors.
// BehaviorSurprise [N] type registration, vtable 0x1481600 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/static-init.h"
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0x2fabca6d;


static_assert(sizeof(BehaviorSurprise)==0x70,"registered size");


// @func 0x0010ad70 sym=_ZN16BehaviorSurprise6ParamsC2Ev
BehaviorSurprise::Params::Params() : m_typeId(kTypeId),point(_mm_setzero_ps()),mode(1),field_24(1),field_28(false) {}


// @func 0x0010ada0
void* BehaviorSurprise::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorSurprise));
    return new(mem) BehaviorSurprise(raw);
}


// @func 0x0010af30 sym=_ZN16BehaviorSurpriseC2EPKv
BehaviorSurprise::BehaviorSurprise(const void* raw) : Behavior(kTypeId)
{
    params=*BehaviorPunRequired<Params>(raw,m_typeId);
}


// @func 0x0010b020
void BehaviorSurprise::vf_50(Unk_Npc* n)
{
    Behavior::vf_50(n);
    sub_0869fc0((Character*)n,-1.f);
    {
        Unk_LookAimAtPoint mode(params.point,false);
        sub_00ac0f0((Character*)n,"",0,"",&mode,1,-1.f);
    }
    if (params.mode==-1) params.mode=1;
    auto c=slot<void*>(at<void*>(n,0x610),0x60);
    if (slot<bool>(c,0xd0,&params.point,params.mode,params.field_24,params.field_28))
        sub_08691d0((Character*)n,"",0,"");
    else sub_010dd90(0xfe9323b1);
}


// @func 0x0010b100
void BehaviorSurprise::vf_58(Unk_Npc* n)
{
    Behavior::vf_58(n);
    sub_00c0d00((Character*)n,"",0,"",1);
    if (m_status!=kStatusFailed) sub_0869210((Character*)n,"",0,"");
}


// @func 0x0010b160
void BehaviorSurprise::vf_60(Unk_Npc* n)
{
    auto c=slot<void*>(at<void*>(n,0x610),0x60);
    if (!slot<bool>(c,0x108)) sub_010dae0();
}


// @func 0x0010b1a0 sym=_ZN16BehaviorSurpriseD2Ev
BehaviorSurprise::~BehaviorSurprise() {}

// @func 0x0010b1b0 sym=_ZN16BehaviorSurpriseD0Ev
// Compiler-generated deleting destructor.


static Unk_StaticWord g_1576750(0);
Unk_TypeRecord g_1576758;


// @func 0x0010b1d0 sym=_GLOBAL__sub_I_tu_0126.cpp
static struct Unk_Init126 {
    Unk_Init126() {

        const char* name="BehaviorSurprise";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1576758,(void*)name,type,(Unk_TypeCreateFn)BehaviorSurprise::TypeFactory,
                    sizeof(BehaviorSurprise),StringToStringId("Behavior",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1576758,g_1520448);
    }
} s_init126;
