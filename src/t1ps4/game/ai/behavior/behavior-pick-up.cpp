// t1ps4/src/game/ai/behavior/behavior-pick-up.cpp (TU 146, 0x118500..0x1189dd, 10 functions).
// Reconstruction by opus55-speech-1.  Path and BehaviorPickUp (type name, constructor
// assert function) from the strings; BehaviorPunRequired and its asserts come from
// '.\game/ai/behavior/behavior.h'.
//
// BehaviorPickUp (vtable 0x1482838, 0x60 bytes, type id 0xeb9a9645): drives the NPC's
// pick-up animation controller (npc +0x610 -> +8 -> +0x98) once, on an object and
// optionally on the item held by the NPC's +0xf40 component.  The Behavior base class
// (behavior.cpp, TU 131) is declared locally until that TU is reconstructed.
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"   // Process, Unk_ProcessFromHandle, type registration helpers
#include "unk/ndlib-util.h"   // Unk_TypeRecord
#include "unk/behavior.h"     // Behavior
#include "unk/game-ai.h"      // sub_021ce40

#define BEHAVIOR_PICK_UP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-pick-up.cpp"

inline void* operator new(size_t, void* p) throw() { return p; }   // placement new (no <new> here)

static const U32 kBehaviorPickUpTypeId = 0xeb9a9645;

template <typename Fn>
static inline Fn Unk_Slot(const void* p, size_t offset)
{
    return (*(Fn* const*)p)[offset / sizeof(void*)];
}

// The NPC's pick-up animation controller [I].
class Unk_PickUpCtrl;
struct Unk_AnimCtrlInner { U8 pad_00[0x98]; Unk_PickUpCtrl* m_pPickUp; };   // +0x98 [V]
struct Unk_AnimCtrls     { U8 pad_00[8]; Unk_AnimCtrlInner* m_p08; };       // +0x08 [V]
struct Unk_HeldItem
{
    U8                    pad_00[0x38];
    Unk_ProcessHandleRec* m_hRec;   // +0x38 [V]
    U32                   m_hId;    // +0x40 [V]
};
// sub_021ce40: unk/game-ai.h (returns Unk_AiEntity*; +0x38/+0x40 read here as Unk_HeldItem).

struct Unk_Npc
{
    U8             pad_000[0x610];
    Unk_AnimCtrls* m_pAnimCtrls;   // +0x610 [V]
    U8             pad_618[0xf40 - 0x618];
    void*          m_pF40;         // +0xf40 [V]
};

// BehaviorPunRequired: unk/behavior.h.

// Behavior base: unk/behavior.h.

#include "unk/behavior-cover-children.h"

extern Unk_TypeRecord g_1577640;   // BehaviorPickUp type record

// @func 0x00118500 sym=_ZN14BehaviorPickUp6ParamsC2Ev
// Callers sub_0115080, sub_0256680.
BehaviorPickUp::Params::Params() : m_typeId(kBehaviorPickUpTypeId), m_hObjRec(NULL), m_hObjId(0), m_heldItem(false)
{
}

// @func 0x00118520 sym=_ZN14BehaviorPickUp11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorPickUp::$TypeFactory).
void* BehaviorPickUp::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x60);
    new (pMem) BehaviorPickUp(pParams);
    return pMem;
}

// @func 0x00118560 sym=_ZN14BehaviorPickUpC2EPKv
BehaviorPickUp::BehaviorPickUp(const void* pRawParams) : Behavior(kBehaviorPickUpTypeId), m_done(false)
{
    const Params* pParams = BehaviorPunRequired<Params>(pRawParams, m_typeId);
    RECON_ASSERT(pParams, "pParams", BEHAVIOR_PICK_UP_FILE, "BehaviorPickUp", 0x1e);
    m_params = *pParams;
}

// @func 0x00118670
void BehaviorPickUp::vf_50(Unk_Npc* pNpc)
{
    Behavior::vf_50(pNpc);
    sub_01186a0(pNpc);   // Behavior::vf_50 returns void (o55-gbeh-1, TU 131)
}

// @func 0x001186a0
// Start the pick-up once: fails (reason 0xf0392019) without a pick-up controller; gives
// it the NPC's slot 0x718 value, the target object and, when asked, the held item.
bool BehaviorPickUp::sub_01186a0(Unk_Npc* pNpc)
{
    if (m_done)
        return true;
    Unk_PickUpCtrl* pCtrl = pNpc->m_pAnimCtrls->m_p08->m_pPickUp;
    if (pCtrl == NULL) {
        sub_010dd90(0xf0392019);
        return false;
    }
    typedef void* (*FnGet)(Unk_Npc*);
    typedef void (*FnSet)(Unk_PickUpCtrl*, void*);
    FnSet pfnSet = Unk_Slot<FnSet>(pCtrl, 0xc8);
    pfnSet(pCtrl, Unk_Slot<FnGet>(pNpc, 0x718)(pNpc));
    typedef bool (*FnBusy)(Unk_Npc*, int);
    if (Unk_Slot<FnBusy>(pNpc, 0x9b0)(pNpc, 0))
        return false;
    if (Process* pObj = Unk_ProcessFromHandle(m_params.m_hObjRec, m_params.m_hObjId)) {
        typedef void (*FnObj)(Unk_PickUpCtrl*, Process*);
        Unk_Slot<FnObj>(pCtrl, 0x90)(pCtrl, pObj);
    }
    if (m_params.m_heldItem) {
        if (Unk_HeldItem* pItem = (Unk_HeldItem*)sub_021ce40(pNpc->m_pF40)) {
            if (Process* pHeld = Unk_ProcessFromHandle(pItem->m_hRec, pItem->m_hId)) {
                // INFERRED: the last argument is an id class passed by reference; the temporary is
                // built after the slot is loaded [V 0x11882c].
                struct Id { U32 m_value; Id(U32 value) : m_value(value) {} };
                typedef void (*FnHeld)(Unk_PickUpCtrl*, Process*, int, const Id&);
                Unk_Slot<FnHeld>(pCtrl, 0xa8)(pCtrl, pHeld, 0, Id(0));
            }
        }
    }
    m_done = true;
    return true;
}

// @func 0x00118860
// Succeeds once the controller reports it is no longer busy (slot 0x60).
void BehaviorPickUp::vf_60(Unk_Npc* pNpc)
{
    if (!m_done) {
        sub_01186a0(pNpc);
        if (!m_done)
            return;
    }
    Unk_PickUpCtrl* pCtrl = pNpc->m_pAnimCtrls->m_p08->m_pPickUp;
    if (pCtrl == NULL) {
        sub_010dd90(0xf0392019);
        return;
    }
    typedef bool (*FnBusy)(Unk_PickUpCtrl*);
    if (!Unk_Slot<FnBusy>(pCtrl, 0x60)(pCtrl))
        sub_010dae0();
}

// Four floats [I].
struct Unk_Float4 { float x, y, z, w; };
Process* sub_0105cb0(void* p, const Unk_Float4* pScale, const U32* pId, int n);

// File-local: the id sits in an 8-byte slot (rbp-8) of the original frame.
// The placement of a class object: INFERRED a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_PickUpIdSlot
{
    U32 m_id;
};

// @func 0x001188d0
// Calls sub_0105cb0 with (1.5, 1.5, 1.5, 1.5) and id 0x31826fe5.  Callers sub_0113b30,
// sub_0113b70, sub_01143c0.
Process* sub_01188d0(void* p)
{
    Unk_PickUpIdSlot id;
    id.m_id = 0x31826fe5;
    Unk_Float4 scale = { 1.5f, 1.5f, 1.5f, 1.5f };
    return sub_0105cb0(p, &scale, &id.m_id, 1);
}

// @func 0x00118910 sym=_ZN14BehaviorPickUpD2Ev
BehaviorPickUp::~BehaviorPickUp()
{
}

// @func 0x00118920 sym=_ZN14BehaviorPickUpD0Ev

// Static data (g_1577630): the same four integers as in other AI TUs (a header-level
// object, INFERRED); no readers here.
static Unk_StaticWord g_1577630(0);
static Unk_StaticWord g_1577634(150);
static Unk_StaticWord g_1577638(300);
static Unk_StaticWord g_157763c(300);

static void RegisterTypes()
{
    static const char kName[] = "BehaviorPickUp";
    StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_1577640, (void*)kName, id, (Unk_TypeCreateFn)BehaviorPickUp::TypeFactory, 0x60,
                StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1577640, g_1520448);
}

// @func 0x00118940 sym=_GLOBAL__sub_I_behavior_pick_up.cpp
// Static initialiser: g_1577630..g_157763c and the BehaviorPickUp type record (parent "Behavior").
static struct Unk_Init146 { Unk_Init146() { RegisterTypes(); } } s_init146;
