// t1ps4/src/game/ai/behavior/behavior-throw-grenade.cpp (TU 127, 0x10b250..0x10bc85, 17 functions).
// Reconstruction by o55-gbeh-1.  Path from the assert file string; class names from the
// type records "BehaviorThrowGrenade" and "BehaviorDrawGrenade".
//
// BehaviorThrowGrenade (vtable vt_1481680, 0x70 bytes, type id 0x72913e52): turns the NPC
// (look/aim mode vt_1494eb0, yaw towards the target position in the parameters) and starts
// the throw either on the cover controller (npc +0x610 -> +8 -> +8, when the NPC's slot 0x850
// object has id 0xac710200, [I] "in cover") or on the controller returned by slot 0x40 of
// the npc +0x610 object.  The update triggers the release (cover controller sub_0197b60 or
// controller slot 0xe8) once the current anim state's phase passes a looked-up threshold,
// and completes when the controller in use is no longer busy (slot 0x60).
// BehaviorDrawGrenade (vtable vt_1481710, 0x40 bytes, type id 0x5186197e): plays dialog
// 0x4324ef10 and starts the draw the same two ways; completes when neither controller is busy.
// The factories inline the constructors (also emitted at 0x10b3a0 / 0x10b8a0).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"    // Unk_TypeRecord
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/simd-vec.h"      // Unk_Vec4, sub_0c6e0b0
#include "unk/anim-layer.h"    // Unk_AnimStateInstance, sub_09fbd30
#include "unk/game-object.h"   // NdLocatableObject, sub_07dcc00
#include "unk/common-audio.h"  // g_1565d90
#include "unk/sfx-process.h"   // g_16207d0
#include "unk/game-ai.h"
#include "unk/behavior.h"

#define BEHAVIOR_THROW_GRENADE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-throw-grenade.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorThrowGrenadeTypeId = 0x72913e52;
static const U32 kBehaviorDrawGrenadeTypeId  = 0x5186197e;

// The NPC's controller set (npc +0x610) [V]: slot 0x40 returns the throw controller used
// outside cover; +8 -> +8 is the cover controller.
static inline void* Unk_NpcControllers(Unk_Npc* pNpc) { return *(void**)((U8*)pNpc + 0x610); }
static inline void* Unk_NpcCoverController(void* pCtrls)
{
    U8* p = *(U8**)((U8*)pCtrls + 8);
    return *(void**)(p + 8);
}
static inline void* Unk_NpcControllerSlot40(void* pCtrls)
{
    typedef void* (*Fn)(void*);
    return Unk_VirtualSlot<Fn>(pCtrls, 0x40)(pCtrls);
}
// The NPC's slot 0x850 object: id 0xac710200 at +8 selects the cover controller [V].
static inline bool Unk_NpcUsesCover(void* pObj)
{
    return pObj && *(const U32*)((const U8*)pObj + 8) == 0xac710200;
}

class BehaviorThrowGrenade : public Behavior
{
public:
    struct Params   // 0x20 bytes
    {
        U32      m_typeId;   // +0x00 [V][N]
        U32      pad_04[3];
        Unk_Vec4 m_pos;      // +0x10 [V] position to throw at

        Params();
    };

    BehaviorThrowGrenade(const void* pRawParams);
    virtual ~BehaviorThrowGrenade();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);

    Params m_params;     // +0x40 [V]
    bool   m_released;   // +0x60 [V] release triggered [I name]
    bool   m_cover;      // +0x61 [V] started on the cover controller [I name]
    bool   m_moving;     // +0x62 [V] sub_08691d0 called (undone by sub_0869210 on stop) [I name]
};   // 0x70 [V]

class BehaviorDrawGrenade : public Behavior
{
public:
    struct Params   // 4 bytes
    {
        U32 m_typeId;   // +0x00 [V][N]

        Params();
    };

    BehaviorDrawGrenade(const void* pRawParams);
    virtual ~BehaviorDrawGrenade();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);

    Params m_params;   // +0x34 [V] (Behavior's tail padding)
    bool   m_moving;   // +0x38 [V] as BehaviorThrowGrenade::m_moving
};   // 0x40 [V]

extern Unk_TypeRecord g_15767f0;   // BehaviorThrowGrenade type record
extern Unk_TypeRecord g_1576880;   // BehaviorDrawGrenade type record

// @func 0x0010b250 sym=_ZN20BehaviorThrowGrenade6ParamsC2Ev
BehaviorThrowGrenade::Params::Params() : m_typeId(kBehaviorThrowGrenadeTypeId), m_pos(_mm_setzero_ps())
{
}

// @func 0x0010b260 sym=_ZN20BehaviorThrowGrenade11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorThrowGrenade::$TypeFactory); the constructor is inlined.
void* BehaviorThrowGrenade::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x70);
    return new (pMem) BehaviorThrowGrenade(pParams);
}

// @func 0x0010b3a0 sym=_ZN20BehaviorThrowGrenadeC2EPKv
BehaviorThrowGrenade::BehaviorThrowGrenade(const void* pRawParams) : Behavior(kBehaviorThrowGrenadeTypeId)
{
    m_params = *BehaviorPunRequired<Params>(pRawParams, m_typeId);
}

// @func 0x0010b460
// Start (assert function name 'Start').
void BehaviorThrowGrenade::vf_50(Unk_Npc* pNpc)
{
    RECON_ASSERT(pNpc, "pNpc", BEHAVIOR_THROW_GRENADE_FILE, "Start", 0x27);
    Behavior::vf_50(pNpc);
    m_released = false;
    m_moving = false;
    m_cover = false;
    {
        Unk_LookAimMode_1494eb0 mode = Unk_LookAimMode_1494eb0();
        sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", &mode, 1, -1.0f);
    }
    sub_00a3fb0(Unk_NpcAsCharacter(pNpc), &m_params.m_pos, true);

    NdLocatableObject* pSelf = (NdLocatableObject*)Unk_NpcAsProcess(pNpc);
    BoundFrame frame(pSelf->m_boundFrame);
    Locator loc = pSelf->m_boundFrame.GetLocatorWs();
    Unk_Vec4 dir = _mm_blend_ps(_mm_sub_ps(m_params.m_pos.m, loc.m_pos.m), _mm_setzero_ps(), 0xa);   // y = w = 0
    frame.sub_0a7c0a0(sub_0c6e0b0(dir));

    typedef void* (*FnObj)(Unk_Npc*);
    void* pObj = Unk_VirtualSlot<FnObj>(pNpc, 0x850)(pNpc);
    void* pCtrls = Unk_NpcControllers(pNpc);
    void* pCover = Unk_NpcCoverController(pCtrls);
    void* pCtrl = Unk_NpcControllerSlot40(pCtrls);
    if (Unk_NpcUsesCover(pObj)) {
        m_cover = true;
        sub_01979d0(pCover, &frame);
    } else {
        m_moving = true;
        sub_08691d0(Unk_NpcAsCharacter(pNpc), "", 0, "");
        typedef void (*FnStart)(void*, const BoundFrame*);
        Unk_VirtualSlot<FnStart>(pCtrl, 0xe0)(pCtrl, &frame);
    }
}

// @func 0x0010b620
void BehaviorThrowGrenade::vf_58(Unk_Npc* pNpc)
{
    Behavior::vf_58(pNpc);
    sub_00c0d00(Unk_NpcAsCharacter(pNpc), "", 0, "", 1);
    if (m_moving)
        sub_0869210(Unk_NpcAsCharacter(pNpc), "", 0, "");
}

// @func 0x0010b670
void BehaviorThrowGrenade::vf_60(Unk_Npc* pNpc)
{
    void* pCtrls = Unk_NpcControllers(pNpc);
    void* pCover = Unk_NpcCoverController(pCtrls);
    void* pCtrl = Unk_NpcControllerSlot40(pCtrls);
    const Unk_AnimStateInstance* pInst =
        sub_09fbd30((const Unk_AnimStateLayer*)sub_09fade0(sub_07dcc00((NdGameObject*)Unk_NpcAsProcess(pNpc))));
    if (!m_released) {
        if (void* pState = sub_09b6a30(pInst)) {
            const float* pThreshold = sub_016c130(pState);
            if (pThreshold && pInst->sub_09e2e50() > *pThreshold) {
                if (!sub_00a4510(Unk_NpcAsCharacter(pNpc))) {
                    if (m_cover) {
                        sub_0197b60(pCover);
                    } else {
                        typedef void (*FnRelease)(void*);
                        Unk_VirtualSlot<FnRelease>(pCtrl, 0xe8)(pCtrl);
                    }
                }
                m_released = true;
            }
        }
    }
    typedef bool (*FnBusy)(void*);
    void* pBusy = m_cover ? pCover : pCtrl;
    if (!Unk_VirtualSlot<FnBusy>(pBusy, 0x60)(pBusy))
        sub_010dae0();
}

// @func 0x0010b760 sym=_ZN19BehaviorDrawGrenade6ParamsC2Ev
BehaviorDrawGrenade::Params::Params() : m_typeId(kBehaviorDrawGrenadeTypeId)
{
}

// @func 0x0010b770 sym=_ZN19BehaviorDrawGrenade11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorDrawGrenade::$TypeFactory); the constructor is inlined.
void* BehaviorDrawGrenade::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x40);
    return new (pMem) BehaviorDrawGrenade(pParams);
}

// @func 0x0010b8a0 sym=_ZN19BehaviorDrawGrenadeC2EPKv
BehaviorDrawGrenade::BehaviorDrawGrenade(const void* pRawParams) : Behavior(kBehaviorDrawGrenadeTypeId)
{
    m_params = *BehaviorPunRequired<Params>(pRawParams, m_typeId);
    m_moving = false;
}

// @func 0x0010b950
// Start (assert function name 'Start').
void BehaviorDrawGrenade::vf_50(Unk_Npc* pNpc)
{
    RECON_ASSERT(pNpc, "pNpc", BEHAVIOR_THROW_GRENADE_FILE, "Start", 0x9a);
    m_moving = false;
    Behavior::vf_50(pNpc);
    sub_0017270(g_1565d90, 0x4324ef10, Unk_NpcAsCharacter(pNpc), NULL, &g_16207d0, NULL);
    {
        Unk_LookAimMode_1494eb0 mode = Unk_LookAimMode_1494eb0();
        sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", &mode, 1, -1.0f);
    }
    typedef void* (*FnObj)(Unk_Npc*);
    void* pObj = Unk_VirtualSlot<FnObj>(pNpc, 0x850)(pNpc);
    void* pCtrls = Unk_NpcControllers(pNpc);
    void* pCover = Unk_NpcCoverController(pCtrls);
    void* pCtrl = Unk_NpcControllerSlot40(pCtrls);
    if (Unk_NpcUsesCover(pObj)) {
        sub_01978b0(pCover);
    } else {
        sub_08691d0(Unk_NpcAsCharacter(pNpc), "", 0, "");
        typedef void (*FnStart)(void*);
        Unk_VirtualSlot<FnStart>(pCtrl, 0xd8)(pCtrl);
        m_moving = true;
    }
}

// @func 0x0010baa0
void BehaviorDrawGrenade::vf_58(Unk_Npc* pNpc)
{
    Behavior::vf_58(pNpc);
    sub_00c0d00(Unk_NpcAsCharacter(pNpc), "", 0, "", 1);
    if (m_moving)
        sub_0869210(Unk_NpcAsCharacter(pNpc), "", 0, "");
}

// @func 0x0010baf0
// Complete when neither the slot 0x40 controller nor the cover controller is busy.
void BehaviorDrawGrenade::vf_60(Unk_Npc* pNpc)
{
    void* pCtrls = Unk_NpcControllers(pNpc);
    void* pCover = Unk_NpcCoverController(pCtrls);
    void* pCtrl = Unk_NpcControllerSlot40(pCtrls);
    typedef bool (*FnBusy)(void*);
    if (Unk_VirtualSlot<FnBusy>(pCtrl, 0x60)(pCtrl) || Unk_VirtualSlot<FnBusy>(pCover, 0x60)(pCover))
        return;
    sub_010dae0();
}

// @func 0x0010bb40 sym=_ZN20BehaviorThrowGrenadeD2Ev
// @func 0x0010bb50 sym=_ZN20BehaviorThrowGrenadeD0Ev
BehaviorThrowGrenade::~BehaviorThrowGrenade()
{
}

// @func 0x0010bb70 sym=_ZN19BehaviorDrawGrenadeD2Ev
// @func 0x0010bb80 sym=_ZN19BehaviorDrawGrenadeD0Ev
BehaviorDrawGrenade::~BehaviorDrawGrenade()
{
}

// 0x15767e8: a dword zeroed by the static initialiser, not otherwise used here (UNRESOLVED).
static struct Unk_15767e8 { U32 m_value; Unk_15767e8() : m_value(0) {} } s_15767e8;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorThrowGrenade", true);
    sub_0beb8e0(&g_15767f0, (void*)"BehaviorThrowGrenade", id, (Unk_TypeCreateFn)BehaviorThrowGrenade::TypeFactory, 0x70,
                StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15767f0, g_1520448);
    id = StringToStringId("BehaviorDrawGrenade", true);
    sub_0beb8e0(&g_1576880, (void*)"BehaviorDrawGrenade", id, (Unk_TypeCreateFn)BehaviorDrawGrenade::TypeFactory, 0x40,
                StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1576880, g_1520448);
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x0010bba0 sym=_GLOBAL__sub_I_behavior_throw_grenade.cpp
// Static initialiser: s_15767e8 and the two type records (parent "Behavior").
struct Unk_Init127 { Unk_Init127() { RegisterTypes(); } } s_init127;
}  // namespace
