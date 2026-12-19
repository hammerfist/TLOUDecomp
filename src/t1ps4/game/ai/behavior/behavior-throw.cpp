// t1ps4/src/game/ai/behavior/behavior-throw.cpp (TU 141, 0x1121d0..0x11299d, 10 functions).
// Reconstruction by o55-gbeh-1.  Path from the assert file string; the class name from the
// type record "BehaviorThrow" and the constructor's assert function name.
//
// BehaviorThrow (vtable vt_14820f0, 0x150 bytes, type id 0x80ebc594, parent "Behavior"):
// throws at a target object (handle in the parameters, else the NPC's slot 0xb90 object).
// On start it resolves the target's knowledge entity, probes the throw (throw-probe.cpp)
// into the controller parameter block at +0x60, points look/aim at the probed position,
// turns towards it, and starts the NPC's throw controller (npc +0x610 -> +8 -> +0x98, the
// same controller BehaviorPickUp drives).  Completes when the controller is no longer busy.
// Without a target object (and with g_156a488 slot 0x50 true) it aims at the target's
// locator, or its first attach point, instead of probing.
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"    // Unk_TypeRecord
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/simd-vec.h"      // Unk_Vec4
#include "unk/anim-layer.h"    // GetAttachPosition, Unk_AttachSystem
#include "unk/gamelib-script.h"   // sub_07e05f0
#include "unk/game-object.h"   // NdLocatableObject
#include "unk/startup.h"       // g_156a488
#include "unk/game-ai.h"       // npc.cpp / throw-probe / look-aim declarations, GetEntityAssociatedWithGameObject
#include "unk/behavior.h"

#define BEHAVIOR_THROW_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-throw.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorThrowTypeId = 0x80ebc594;

// Throw target description handed to sub_00b7a30 (the frame) and throw-probe (all of it);
// file-local overlay [I]: only this TU builds it.  The fields after the frame are set here
// and never read here except +0x6c.
struct Unk_ThrowTarget
{
    BoundFrame m_frame;   // +0x00
    bool  m_60;           // +0x60 false
    float m_64;           // +0x64 0 (types of +0x64..+0x70 UNRESOLVED: one 16-byte zero store)
    float m_68;           // +0x68 0
    U32   m_6c;           // +0x6c 0 [V] passed to the controller (slot 0xc0)
    float m_70;           // +0x70 0
    float m_74;           // +0x74 4.0f
    float m_78;           // +0x78 16.0f
    bool  m_7c;           // +0x7c false

    Unk_ThrowTarget() : m_60(false), m_64(0), m_68(0), m_6c(0), m_70(0), m_74(4.0f), m_78(16.0f), m_7c(false) {}
};

// Throw-probe output (0x40 bytes on the stack): +0x10 target position [V].  File-local [I].
struct Unk_ThrowProbeResult
{
    Unk_Vec4 m_00;
    Unk_Vec4 m_pos;    // +0x10 [V]
    U8       pad_20[0x20];
};

// The NPC's throw / pick-up controller (npc +0x610 -> +8 -> +0x98) [V].
static inline void* Unk_NpcThrowController(Unk_Npc* pNpc)
{
    U8* p = *(U8**)((U8*)pNpc + 0x610);
    p = *(U8**)(p + 8);
    return *(void**)(p + 0x98);
}

// g_156a488 slot 0x50 (role UNRESOLVED).
static inline bool Unk_GameInfoSlot50()
{
    typedef bool (*Fn)(Unk_156a488_target*);
    return Unk_VirtualSlot<Fn>(g_156a488, 0x50)(g_156a488);
}

class BehaviorThrow : public Behavior
{
public:
    struct Params   // 0x20 bytes
    {
        U32                   m_typeId;   // +0x00 [V][N]
        U32                   pad_04;
        Unk_ProcessHandleRec* m_hRec;     // +0x08 [V] target object handle
        U32                   m_hId;      // +0x10 [V]
        U32                   pad_14;
        U32                   field_18;   // +0x18 [V] passed (by address) to the controller
        U32                   pad_1c;

        Params();
    };

    BehaviorThrow(const void* pRawParams);
    virtual ~BehaviorThrow();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    Unk_AiEntity* sub_0112740(Unk_Npc* pNpc);

    Params m_params;                                         // +0x38 [V]
    __attribute__((aligned(16))) U8 m_ctrlParams[0xe0];     // +0x60 [V] sub_016c170; filled by throw-probe
    Unk_Vec4 m_targetPos;                                    // +0x140 [V] aimed position (no-probe path)
};   // 0x150 [V]

extern Unk_TypeRecord g_15771c8;   // BehaviorThrow type record

// @func 0x001121d0 sym=_ZN13BehaviorThrow6ParamsC2Ev
// Callers sub_0119df0, sub_0256c40.
BehaviorThrow::Params::Params() : m_typeId(kBehaviorThrowTypeId), m_hRec(NULL), m_hId(0), field_18(0)
{
}

// @func 0x001121f0 sym=_ZN13BehaviorThrow11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorThrow::$TypeFactory).
void* BehaviorThrow::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x150);
    new (pMem) BehaviorThrow(pParams);
    return pMem;
}

// @func 0x00112230 sym=_ZN13BehaviorThrowC2EPKv
BehaviorThrow::BehaviorThrow(const void* pRawParams) : Behavior(kBehaviorThrowTypeId)
{
    sub_016c170(m_ctrlParams);
    const Params* pParams = BehaviorPunRequired<Params>(pRawParams, m_typeId);
    RECON_ASSERT(pParams, "pParams", BEHAVIOR_THROW_FILE, "BehaviorThrow", 0x1e);
    m_params = *pParams;
}

// @func 0x00112350
// Start: see the file header.  Fail reasons: 0x1db62009 no target frame, 0x13c10cf9 probe
// failed, 0x428c13be (g_156a488 slot 0x50 false, unless already failed/completed),
// 0x1ad1a5d5 no controller.
void BehaviorThrow::vf_50(Unk_Npc* pNpc)
{
    Behavior::vf_50(pNpc);
    if (Unk_ProcessFromHandle(m_params.m_hRec, m_params.m_hId) == NULL) {
        typedef Process* (*FnTarget)(Unk_Npc*);
        Process* p = Unk_VirtualSlot<FnTarget>(pNpc, 0xb90)(pNpc);
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (p) {
            pRec = p->m_pHandle;
            id = p->field_8c;
        }
        m_params.m_hRec = pRec;
        m_params.m_hId = id;
    }

    Unk_AiEntity* pEntity = sub_0112740(pNpc);
    Unk_ThrowTarget target;
    if (pEntity) {
        if (!sub_00b7a30(Unk_NpcAsCharacter(pNpc), pEntity, &target.m_frame)) {
            sub_010dd90(0x1db62009);
            return;
        }
        Unk_ThrowProbeResult probe;
        if (!sub_0230d70(Unk_NpcAsCharacter(pNpc), pEntity, &target, &probe, m_ctrlParams)) {
            sub_010dd90(0x13c10cf9);
            return;
        }
        {
            Unk_LookAimAtPoint mode(probe.m_pos, false);
            sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", &mode, 1, -1.0f);
        }
        sub_086a6b0(Unk_NpcAsCharacter(pNpc), &probe.m_pos);
    } else {
        if (!Unk_GameInfoSlot50()) {
            U32 status = m_status;   // read once: whole-dword test ((s & 2) | 1) == 3 [V 0x112705]
            if (!(status == kStatusFailed || status == kStatusCompleted))
                sub_010dd90(0x428c13be);
            return;
        }
        if (Unk_GameInfoSlot50()) {
            // The target is not checked for NULL before its locator is read (as compiled).
            NdLocatableObject* pTarget =
                (NdLocatableObject*)Unk_ProcessFromHandle(m_params.m_hRec, m_params.m_hId);
            Unk_Vec4 pos = pTarget->m_boundFrame.GetLocatorWs().m_pos;
            const Unk_AttachSystem* pSys = (const Unk_AttachSystem*)sub_07e05f0(pTarget);
            if (pSys && pSys->m_pointCount != 0)
                pos = GetAttachPosition(pSys, 0);
            {
                Unk_LookAimAtPoint mode(pos, false);
                sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", &mode, 1, -1.0f);
            }
            sub_086a6b0(Unk_NpcAsCharacter(pNpc), &pos);
            m_targetPos = pos;
        }
    }

    void* pCtrl = Unk_NpcThrowController(pNpc);
    if (pCtrl == NULL) {
        sub_010dd90(0x1ad1a5d5);
        return;
    }
    typedef void (*FnStart)(void* pCtrl, void* pParams, Process* pTarget, U32 a, const U32* pB);
    FnStart pfnStart = Unk_VirtualSlot<FnStart>(pCtrl, 0xc0);
    Process* pTarget = Unk_ProcessFromHandle(m_params.m_hRec, m_params.m_hId);
    U32 b = m_params.field_18;
    pfnStart(pCtrl, m_ctrlParams, pTarget, target.m_6c, &b);
}

// @func 0x00112740
// Knowledge entity of the target object; fails (0xbf6a6c1) without a valid target,
// (0x428c13be) without an entity, (0xbbef689e) when sub_01067c0 rejects it.  NULL (no
// fail) while g_156a488 slot 0x50 is true.
Unk_AiEntity* BehaviorThrow::sub_0112740(Unk_Npc* pNpc)
{
    if (Process* p = Unk_ProcessFromHandle(m_params.m_hRec, m_params.m_hId)) {
        Unk_ProcessHandleRec* pRec = p->m_pHandle;
        U32 id;
        if (pRec && (id = p->field_8c) != 0 && pRec->m_pProcess && pRec->m_pProcess->field_8c == id) {
            Unk_ProcessHandle h;
            h.m_pRec = pRec;
            h.m_id = id;
            if (Unk_GameInfoSlot50())
                return NULL;
            Unk_AiEntity* pEntity = GetEntityAssociatedWithGameObject(Unk_NpcKnowledge(Unk_NpcAsCharacter(pNpc)), h);
            if (pEntity == NULL) {
                sub_010dd90(0x428c13be);
                return NULL;
            }
            if (!sub_01067c0(pEntity))
                return pEntity;
            sub_010dd90(0xbbef689e);
            return NULL;
        }
    }
    sub_010dd90(0xbf6a6c1);
    return NULL;
}

// @func 0x00112870
// Stop: reset the look/aim mode (priority 1).  No base call.
void BehaviorThrow::vf_58(Unk_Npc* pNpc)
{
    sub_00c0d00(Unk_NpcAsCharacter(pNpc), "", 0, "", 1);
}

// @func 0x00112890
// Complete once the controller is gone or no longer busy (slot 0x60).
void BehaviorThrow::vf_60(Unk_Npc* pNpc)
{
    void* pCtrl = Unk_NpcThrowController(pNpc);
    typedef bool (*FnBusy)(void*);
    if (pCtrl && Unk_VirtualSlot<FnBusy>(pCtrl, 0x60)(pCtrl))
        return;
    sub_010dae0();
}

// @func 0x001128d0 sym=_ZN13BehaviorThrowD2Ev
// @func 0x001128e0 sym=_ZN13BehaviorThrowD0Ev
BehaviorThrow::~BehaviorThrow()
{
}

// Static data (0x15771b8): the four AI times also found in other AI TUs (header-level
// object, INFERRED); no readers here.
static Unk_StaticWord g_15771b8(0);
static Unk_StaticWord g_15771bc(150);
static Unk_StaticWord g_15771c0(300);
static Unk_StaticWord g_15771c4(300);

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorThrow", true);
    sub_0beb8e0(&g_15771c8, (void*)"BehaviorThrow", id, (Unk_TypeCreateFn)BehaviorThrow::TypeFactory, 0x150,
                StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15771c8, g_1520448);
}

// @func 0x00112900 sym=_GLOBAL__sub_I_behavior_throw.cpp
// Static initialiser: g_15771b8 and the BehaviorThrow type record (parent "Behavior").
static struct Unk_Init141 { Unk_Init141() { RegisterTypes(); } } s_init141;
