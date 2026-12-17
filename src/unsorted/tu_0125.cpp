// TU 125, 0x010aac0..0x010ad6d, 9 functions. No source path string. Module from neighboring behaviors.
// BehaviorCoverPeek [N] type registration, vtable 0x1481570 [V]. Member roles inferred.
// Reconstructed by pending3.
#include "unk/behavior-controller.h"
using namespace Unk_BehaviorCtrl;

static const U32 kTypeId = 0x836cb6c6;

class BehaviorCoverPeek : public Behavior
{
public:
    struct Params {
        Params();
        U32 m_typeId,side;
    };
    explicit BehaviorCoverPeek(const void* raw);
    ~BehaviorCoverPeek() override;
    static void* TypeFactory(void*,void*);
    void vf_50(Unk_Npc*) override;
    void vf_30(Unk_BehaviorRunner*,void*) override;
    void vf_60(Unk_Npc*) override;
    Params params;

};
static_assert(sizeof(BehaviorCoverPeek)==0x40,"registered size");


// @func 0x0010aac0 sym=_ZN17BehaviorCoverPeek6ParamsC2Ev
BehaviorCoverPeek::Params::Params() : m_typeId(kTypeId),side(0) {}


// @func 0x0010aad0
void* BehaviorCoverPeek::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorCoverPeek));
    return new(mem) BehaviorCoverPeek(raw);
}


// @func 0x0010ab70 sym=_ZN17BehaviorCoverPeekC2EPKv
BehaviorCoverPeek::BehaviorCoverPeek(const void* raw) : Behavior(kTypeId)
{
    // Q14: copied member by member (two dword moves, not one qword).
    if (auto p=BehaviorPunOptional<Params>(raw,m_typeId)) {
        params.m_typeId=p->m_typeId;
        params.side=p->side;
    }
}


// @func 0x0010abf0
void BehaviorCoverPeek::vf_50(Unk_Npc* n)
{
    Behavior::vf_50(n);
    auto c=ctrl(n,8);
    if (params.side==1) sub_01987c0(c);
    else sub_01985d0(c);
}


// @func 0x0010ac30
void BehaviorCoverPeek::vf_60(Unk_Npc* n)
{
    if (!slot<void*>(n,0x850)) sub_010dd90(0x935ec8a5);
    else if (!slot<bool>(ctrl(n,8),0x60)) sub_010dae0();
}


// @func 0x0010ac90
void BehaviorCoverPeek::vf_30(Unk_BehaviorRunner*,void* e)
{
    if (*(U32*)e==0x693a259d) sub_010dae0();
}


// @func 0x0010aca0 sym=_ZN17BehaviorCoverPeekD2Ev
BehaviorCoverPeek::~BehaviorCoverPeek() {}

// @func 0x0010acb0 sym=_ZN17BehaviorCoverPeekD0Ev
// Compiler-generated deleting destructor.


U32 g_15766b0[4];
Unk_TypeRecord g_15766c0;


// @func 0x0010acd0 sym=_GLOBAL__sub_I_tu_0125.cpp
static struct Unk_Init125 {
    Unk_Init125() {
        g_15766b0[0]=0;
        g_15766b0[1]=150;
        g_15766b0[2]=300;
        g_15766b0[3]=300;
        const char* name="BehaviorCoverPeek";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_15766c0,(void*)name,type,(Unk_TypeCreateFn)BehaviorCoverPeek::TypeFactory,
                    sizeof(BehaviorCoverPeek),StringToStringId("Behavior",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15766c0,g_1520448);
    }
} s_init125;
