// TU 150, 0x011d860..0x011e15d, 23 functions. No source path, grouped by adjacent AI behaviors.
// Reconstructed by pending3. BehaviorInfectedCanvass [N], vt 0x1482e88 [V]. Field roles inferred.
#include "unk/behavior-controller.h"
#include "unk/ai-controller.h"
using namespace Unk_BehaviorCtrl;
// InitBitMap in canvass-map.cpp takes a private bitmap type.
bool initMap(void*,const void*,const Unk_Vec4&,float)
    __asm__("_ZN14Unk_CanvassMap10InitBitMapEPK12Unk_Bitmap2dRK8Unk_Vec4f");

static_assert(sizeof(BehaviorInfectedCanvass)==0xf0,"registered size");
Unk_FsmStateDesc g_1577c70;
Unk_FsmStateDesc g_1577c88;

// @func 0x0011d860 sym=_ZN23BehaviorInfectedCanvass6ParamsC2Ev
BehaviorInfectedCanvass::Params::Params()
    : m_typeId(0xa11a0243),point(_mm_setzero_ps()),other(_mm_setzero_ps()),radius(5),duration(22),flags(4) {}

// @func 0x0011d890
void* BehaviorInfectedCanvass::TypeFactory(void* raw,void* mem)
{
    if (!mem) mem=operator new(sizeof(BehaviorInfectedCanvass));
    return new(mem) BehaviorInfectedCanvass(raw);
}

// @func 0x0011d8d0 sym=_ZN23BehaviorInfectedCanvassC2EPKv
BehaviorInfectedCanvass::BehaviorInfectedCanvass(const void* raw) : BehaviorFsm(0xa11a0243),nearAttempts(0),farAttempts(0),started(0)
{
    params=*BehaviorPunRequired<Params>(raw,m_typeId);
}

// @func 0x0011da40
void BehaviorInfectedCanvass::vf_48() {}

// @func 0x0011da50
void BehaviorInfectedCanvass::vf_50(Unk_Npc* n)
{
    Behavior::vf_50(n);
    started=at<I32>(at<void*>(n,0xb0),0x10);
    if (!(params.flags&2)) {
        auto nav=sub_08681a0((Character*)n);
        if (!nav) { sub_010dd90(0x8067df4b); return; }
        auto grid=at<void*>(nav,0x80);
        if (!grid) { sub_010dd90(0x4e13ab60); return; }
        auto map=at<void*>(n,0x44c0);
        if (!map) { sub_010dd90(0x325d8aac); return; }
        Unk_Vec4 offset(_mm_setzero_ps());
        if (params.flags&1) {
            auto d=params.point.m-at<Unk_Vec4>(n,0x110).m;
            offset.m=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps())
                     *_mm_set1_ps(params.radius)*UnkV_RecipNR(_mm_set1_ps(2.f));
        }
        float radius=params.radius;   // Q14: read before the map copies below, as the original loads it first
        at<Unk_Vec4>(map,0xe40)=at<Unk_Vec4>(grid,0x3880);
        at<float>(map,0xe50)=at<float>(grid,0x3890);
        if (!initMap(map,(U8*)grid+0xe20,offset,radius)) {
            sub_010dd90(0xbc8ec956);
            return;
        }
    }
    m_fsm.SetupNextState(&g_1577c70,nullptr,0);
}

// @func 0x0011dc00
void BehaviorInfectedCanvass::sub_011dc00() { m_fsm.SetupNextState(&g_1577c70,nullptr,0); }

// @func 0x0011dc20
void BehaviorInfectedCanvass::vf_58(Unk_Npc* n)
{
    Behavior::vf_58(n);
    if (auto c=ctrl(n,0xa0)) slot<void>(c,0xc8);
}

// @func 0x0011dc60
void BehaviorInfectedCanvass::vf_60(Unk_Npc* n)
{
    m_fsm.sub_0c02960();
    if (m_fsm.m_pState) slot<bool>(m_fsm.m_pState,0x30);
    if (at<I32>(at<void*>(n,0xb0),0x10)>=started+I32(params.duration*300.f))
        sub_010dae0();
}

// @func 0x0011dcc0
I32 BehaviorInfectedCanvass::sub_011dcc0(Unk_Npc* n)
{
    I32 r=0;
    if ((params.flags&4) && (at<I32>(at<void*>(n,0xb0),0x10)-started)/300.f<params.duration*.7f) r=1;
    return r;
}

// @func 0x0011dd90
void BehaviorInfectedCanvass::sub_011dd90() { m_fsm.SetupNextState(&g_1577c88,nullptr,0); }

// @func 0x0011ddb0 sym=_ZN23BehaviorInfectedCanvassD2Ev
BehaviorInfectedCanvass::~BehaviorInfectedCanvass() {}

// @func 0x0011dde0 sym=_ZN23BehaviorInfectedCanvassD0Ev
// Compiler-generated deleting destructor

// @func 0x0011de40
void BehaviorInfectedCanvass::CanvassNear::OnEnter() { ((BehaviorInfectedCanvass*)m_pSelf)->nearAttempts=0; }

// @func 0x0011de50
bool BehaviorInfectedCanvass::CanvassNear::vf_30()
{
    auto p=(BehaviorInfectedCanvass*)m_pSelf;
    auto n=p->m_pNpc;
    if (!at<void*>(n,0x610)) { p->sub_010dd90(0x8d8655cb); return false; }
    auto c=ctrl(n,0xa0);
    if (!c) { p->sub_010dd90(0x210ed45c); return false; }
    if (!slot<bool>(c,0x60)) {
        // Q14: the slot is read before its arguments are computed, as a virtual call evaluates its
        // callee first; the flags byte is read before the attempt count is stored.
        const Unk_Vec4* other=(p->params.flags&2)?&p->params.other:nullptr;
        if (!(++p->nearAttempts<5)) p->m_fsm.SetupNextState(&g_1577c88,nullptr,0);
        else {
            auto update=at<bool(*)(void*,I32,const Unk_Vec4*)>(*(void**)c,0xb0);
            if (!update(c,p->sub_011dcc0(n),other)) p->m_fsm.SetupNextState(&g_1577c88,nullptr,0);
        }
    }
    return true;
}

// @func 0x0011df80
void BehaviorInfectedCanvass::CanvassFar::OnEnter() { ((BehaviorInfectedCanvass*)m_pSelf)->farAttempts=0; }

// @func 0x0011df90
bool BehaviorInfectedCanvass::CanvassFar::vf_30()
{
    auto p=(BehaviorInfectedCanvass*)m_pSelf;
    auto n=p->m_pNpc;
    if (!at<void*>(n,0x610)) { p->sub_010dd90(0x8d8655cb); return false; }
    auto c=ctrl(n,0xa0);
    if (!c) { p->sub_010dd90(0x210ed45c); return false; }
    if (!slot<bool>(c,0x60)) {
        // Q14: as in CanvassNear::vf_30 (callee read before the arguments, flags before the store).
        const Unk_Vec4* other=(p->params.flags&2)?&p->params.other:nullptr;
        if (++p->farAttempts>=3) p->m_fsm.SetupNextState(&g_1577c70,nullptr,0);
        else {
            auto update=at<bool(*)(void*,I32,const Unk_Vec4*)>(*(void**)c,0xb8);
            if (!update(c,p->sub_011dcc0(n),other)) p->sub_010dae0();
        }
    }
    return true;
}


// @func 0x0011dd10
Unk_BehaviorFsmState* BehaviorInfectedCanvass::CanvassNear::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    CanvassNear* s = new CanvassNear;
    s->m_pDesc = d;
    return s;
}

// @func 0x0011de20 sym=_ZN23BehaviorInfectedCanvass11CanvassNearD2Ev
BehaviorInfectedCanvass::CanvassNear::~CanvassNear() {}

// @func 0x0011de30 sym=_ZN23BehaviorInfectedCanvass11CanvassNearD0Ev
// Compiler-generated deleting destructor


// @func 0x0011dd50
Unk_BehaviorFsmState* BehaviorInfectedCanvass::CanvassFar::StateFactory(const Unk_FsmStateDesc* d,void*)
{
    // Q14: default-constructed, the descriptor stored after the vptr as the original orders it.
    CanvassFar* s = new CanvassFar;
    s->m_pDesc = d;
    return s;
}

// @func 0x0011df60 sym=_ZN23BehaviorInfectedCanvass10CanvassFarD2Ev
BehaviorInfectedCanvass::CanvassFar::~CanvassFar() {}

// @func 0x0011df70 sym=_ZN23BehaviorInfectedCanvass10CanvassFarD0Ev
// Compiler-generated deleting destructor

Unk_TypeRecord g_1577be0;
U32 g_1577bd8;

// @func 0x0011e0a0 sym=_GLOBAL__sub_I_tu_0150.cpp
static struct Unk_Init150 {
    Unk_Init150() {
        g_1577bd8=0;
        const char* name="BehaviorInfectedCanvass";
        U32 type=StringToStringId(name,true);
        sub_0beb8e0(&g_1577be0,(void*)name,type,(Unk_TypeCreateFn)BehaviorInfectedCanvass::TypeFactory,
                    sizeof(BehaviorInfectedCanvass),StringToStringId("BehaviorFsm",true));
        __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1577be0,g_1520448);
        sub_00e9700(&g_1577c70,BehaviorInfectedCanvass::CanvassNear::StateFactory,"CanvassNear",3);
        sub_00e9700(&g_1577c88,BehaviorInfectedCanvass::CanvassFar::StateFactory,"CanvassFar",3);
    }
} s_init150;
