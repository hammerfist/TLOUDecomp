// Reconstruction of TU 149 (0x11d6b0..0x11d85f, 7 functions) by o55-weap-1.
// No source-path string; the TU follows ai/behavior/behavior-melee-approach.cpp (TU 148).  Class
// name from the type record "BehaviorStopAndStand" (parent "Behavior") registered by the static
// initialiser 0x11d7e0, and from the curated names of the factory and destructors.  Module:
// game/ai/behavior.
//
// BehaviorStopAndStand (vtable 0x1482de8, 16 slots, 0x38 bytes: no members past Behavior, type id
// 0x94c1caba).  Start (vf_50, slot +0x50): base start, then if the NPC is already stopped
// (sub_086b7d0) or its slot +0x850 is non-NULL, stop it (sub_0869fc0 with -1); otherwise the
// behaviour completes at once.  Update (vf_60): complete once neither holds.  Roles of the two
// tests UNRESOLVED.  0x11d6f0 is an unreferenced out-of-line copy of the constructor.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"        // StringToStringId, sub_0beb8e0, sub_0bebaa0, g_1520448, __cxa_atexit
#include "unk/ndlib-util.h"     // Unk_TypeRecord
#include "unk/game-object.h"    // Character
#include "unk/ai-controller.h"  // Unk_NavCharacter, sub_086b7d0
#include "unk/game-ai.h"        // sub_0869fc0
#include "unk/behavior.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorStopAndStandTypeId = 0x94c1caba;

class BehaviorStopAndStand : public Behavior
{
public:
    BehaviorStopAndStand() : Behavior(kBehaviorStopAndStandTypeId) {}
    virtual ~BehaviorStopAndStand();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
};   // 0x38 [V 0x11d6be]

// The NPC's slot +0x850, tested as a 64-bit value here [V 0x11d74a].
static inline void* Unk_NpcSlot850(Unk_Npc* pNpc)
{
    typedef void* (*Fn)(Unk_Npc*);
    return (*(Fn*)(*(uint8_t**)pNpc + 0x850))(pNpc);
}
static inline bool Unk_StopAndStandHolds(Unk_Npc* pNpc)
{
    return sub_086b7d0((Unk_NavCharacter*)(void*)pNpc) || Unk_NpcSlot850(pNpc) != NULL;
}

// @func 0x0011d6b0 sym=_ZN20BehaviorStopAndStand11TypeFactoryEPvS0_
void* BehaviorStopAndStand::TypeFactory(void*, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x38);
    new (pMem) BehaviorStopAndStand();
    return pMem;
}

// @func 0x0011d6f0
// Out-of-line constructor body (no references).
void sub_011d6f0(BehaviorStopAndStand* p)
{
    new (p) BehaviorStopAndStand();
}

// @func 0x0011d720 sym=_ZN20BehaviorStopAndStand5vf_50EP7Unk_Npc
void BehaviorStopAndStand::vf_50(Unk_Npc* pNpc)
{
    Behavior::vf_50(pNpc);
    if (Unk_StopAndStandHolds(pNpc))
        sub_0869fc0((Character*)(void*)pNpc, -1.0f);
    else
        sub_010dae0();
}

// @func 0x0011d770 sym=_ZN20BehaviorStopAndStand5vf_60EP7Unk_Npc
void BehaviorStopAndStand::vf_60(Unk_Npc* pNpc)
{
    if (!Unk_StopAndStandHolds(pNpc))
        sub_010dae0();
}

// @func 0x0011d7b0 sym=_ZN20BehaviorStopAndStandD2Ev
BehaviorStopAndStand::~BehaviorStopAndStand()
{
}

// @func 0x0011d7c0 sym=_ZN20BehaviorStopAndStandD0Ev
// (deleting destructor)

// 0x1577b40: a dword zeroed by the static initialiser, not otherwise used here (UNRESOLVED).
struct Unk_1577b40 { U32 m_value; Unk_1577b40() : m_value(0) {} };
static Unk_1577b40 g_1577b40;
extern Unk_TypeRecord g_1577b48;   // BehaviorStopAndStand type record

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorStopAndStand", true);
    sub_0beb8e0(&g_1577b48, (void*)"BehaviorStopAndStand", id, (Unk_TypeCreateFn)BehaviorStopAndStand::TypeFactory,
                0x38, StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1577b48, g_1520448);
}

// @func 0x0011d7e0 sym=_GLOBAL__sub_I_tu_0149.cpp
// Static initialiser: g_1577b40 and the BehaviorStopAndStand type record.
static struct Unk_Init149 { Unk_Init149() { RegisterTypes(); } } s_init149;
