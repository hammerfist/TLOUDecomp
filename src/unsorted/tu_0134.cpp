// Reconstruction of TU 134 (0x110770..0x11095f, 7 functions) by o55-weap-1.
// No source-path string; module game/ai/behavior by its neighbours.  Class name from the type
// record "BehaviorCoverReload" (parent "Behavior") registered by the static initialiser 0x1108e0
// and the curated names of the factory and destructors.
//
// BehaviorCoverReload (vtable 0x1481d10, 0x38 bytes, type id 0xc7e05b14).  Start (vf_50): base
// start, a compiled-out debug print ("Reload.", 300, white), then the object from NPC slot +0x718
// (when there is one) gets slot +0x6d8 with 0, and the behaviour completes at once unless the
// cover controller's test sub_019dbc0 holds.  Update (vf_60): complete once the cover
// controller's slot +0x60 answers false.  Roles of the slots UNRESOLVED.  0x1107b0 is an
// out-of-line copy of the constructor.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"        // StringToStringId, sub_0beb8e0, sub_0bebaa0, __cxa_atexit
#include "unk/ndlib-util.h"     // Unk_TypeRecord
#include "unk/simd-vec.h"       // Unk_Vec4
#include "unk/game-object.h"    // sub_0037890
#include "unk/game-ai.h"        // sub_019dbc0
#include "unk/behavior.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#include "unk/behavior-cover-children.h"

// The cover controller: npc +0x610 -> +8 -> +8 (see unk/game-ai.h).
static inline void* Unk_NpcCoverController(Unk_Npc* pNpc)
{
    return *(void**)(*(U8**)(*(U8**)((U8*)pNpc + 0x610) + 8) + 8);
}

// @func 0x00110770 sym=_ZN19BehaviorCoverReload11TypeFactoryEPvS0_
void* BehaviorCoverReload::TypeFactory(void*, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x38);
    new (pMem) BehaviorCoverReload();
    return pMem;
}

// @func 0x001107b0
// Out-of-line constructor body (no references).
void sub_01107b0(BehaviorCoverReload* p)
{
    new (p) BehaviorCoverReload();
}

// @func 0x001107e0 sym=_ZN19BehaviorCoverReload5vf_50EP7Unk_Npc
void BehaviorCoverReload::vf_50(Unk_Npc* pNpc)
{
    Behavior::vf_50(pNpc);
    I32 duration = 300;
    Unk_Vec4 color(_mm_set1_ps(1.0f));
    // The image sets no vector-count in al before this call: the original prototype was not
    // variadic (shared declaration in unk/game-object.h is `(...)`; 2-byte difference).
    sub_0037890(pNpc, "Reload.", &duration, &color);

    typedef void* (*GetFn)(Unk_Npc*);
    void* pObj = (*(GetFn*)(*(U8**)pNpc + 0x718))(pNpc);
    if (pObj)
    {
        typedef void (*SetFn)(void*, U32);
        (*(SetFn*)(*(U8**)pObj + 0x6d8))(pObj, 0);
    }
    if (!sub_019dbc0(Unk_NpcCoverController(pNpc)))
        sub_010dae0();
}

// @func 0x00110870 sym=_ZN19BehaviorCoverReload5vf_60EP7Unk_Npc
void BehaviorCoverReload::vf_60(Unk_Npc* pNpc)
{
    void* pCtrl = Unk_NpcCoverController(pNpc);
    typedef bool (*Fn)(void*);
    if (!(*(Fn*)(*(U8**)pCtrl + 0x60))(pCtrl))
        sub_010dae0();
}

// @func 0x001108b0 sym=_ZN19BehaviorCoverReloadD2Ev
BehaviorCoverReload::~BehaviorCoverReload()
{
}

// @func 0x001108c0 sym=_ZN19BehaviorCoverReloadD0Ev
// (deleting destructor)

// 0x1576da0: a dword zeroed by the static initialiser, not otherwise used here (UNRESOLVED).
struct Unk_1576da0 { U32 m_value; Unk_1576da0() : m_value(0) {} };
static Unk_1576da0 g_1576da0;
extern Unk_TypeRecord g_1576da8;   // BehaviorCoverReload type record

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorCoverReload", true);
    sub_0beb8e0(&g_1576da8, (void*)"BehaviorCoverReload", id, (Unk_TypeCreateFn)BehaviorCoverReload::TypeFactory,
                0x38, StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1576da8, g_1520448);
}

// @func 0x001108e0 sym=_GLOBAL__sub_I_tu_0134.cpp
// Static initialiser: g_1576da0 and the BehaviorCoverReload type record.
static struct Unk_Init134 { Unk_Init134() { RegisterTypes(); } } s_init134;
