// t1ps4/src/game/ai/behavior/behavior-interact-env-move.cpp (TU 154, 0x1262d0..0x12837f, 58
// functions).  Reconstruction by o55-gbeh-7.  Path from the assert file string in the start
// functions ('pCornerController', 'pNpc->GetAnimationControllers()'); class and state names from
// the type records "BehaviorCornerCheck" (parent "Behavior") and "BehaviorInteractWithEnvMove"
// (parent "BehaviorFsm") and the state records "MovingToCorner", "CheckCorner", "CornerCheckMove",
// "IdlePerformance" and "FindNextInteractable".
//
// BehaviorCornerCheck (vtable 0x1483298, 0x1d0 bytes, type id 0x42d0857): on start the NPC's
// corner controller (animation controllers +0x610, +0x08 table, +0x80) computes an entry
// definition for the parameter action pack (sub_0195b40 / sub_0196010); MovingToCorner walks to
// the entry point and reserves the pack, CheckCorner plays the corner animation (controller slot
// +0x90, or +0x98 for both sides) and, when it ends, sends event 0xb1afc8fc with the entry locator
// to the NPC and completes.
//
// BehaviorInteractWithEnvMove (vtable 0x1483338, 0x180 bytes, type id 0xab5d9505; declared in
// unk/behavior.h, parameters in unk/behavior-params.h; event handler and helpers in
// behavior-interact-env-utils.cpp, TU 151): FindNextInteractable moves to the parameter position
// with a BehaviorMoveTo child and every 0.4 s (while the path ends near the target) asks
// sub_011fbb0 for an interactable along the path; CornerCheckMove runs a BehaviorCornerCheck on it;
// IdlePerformance waits field_174 * 300 frames when the path turned back.  Bits of +0x168 mark the
// current state.  vf_60 feeds the search knowledge with the player's approach every 0.1 s
// (parameter bit +0x71.1).
//
// The class is declared in unk/behavior.h, which cannot see Unk_LookAimStorage, so its parameter
// copy at +0xa0 (members m_paramsTypeId..field_111 there) is reached as a Params here
// (EnvMoveParams).  BehaviorCornerCheck is a file-local overlay: no other TU touches its layout
// (TU 151 only calls sub_0126600).
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/game-object.h"      // NdLocatableObject
#include "unk/ndlib-util.h"       // Unk_TypeRecord, sub_0becb40
#include "unk/nav.h"              // Unk_ActionPack, Unk_PathWaypoints
#include "unk/ai-controller.h"    // Unk_CornerController, Unk_CinematicParams, g_167b288
#include "unk/ai-coordinator.h"   // Unk_SearchCoordGroup
#include "unk/game-ai.h"
#include "unk/behavior.h"
#include "unk/behavior-params.h"  // BehaviorInteractWithEnvMove::Params, BehaviorMoveTo, Unk_ApHandle

#define BEHAVIOR_INTERACT_ENV_MOVE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-interact-env-move.cpp"
#define PATH_WAYPOINTS_H_FILE "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorCornerCheckTypeId = 0x42d0857;
static const U32 kBehaviorInteractWithEnvMoveTypeId = 0xab5d9505;

static inline NdLocatableObject* Unk_NpcLocatable(Unk_Npc* pNpc) { return (NdLocatableObject*)(void*)pNpc; }
static inline Character* Unk_NpcChar(Unk_Npc* pNpc) { return Unk_NpcAsCharacter(pNpc); }
static inline I32 Unk_ContextFrame() { return GetContextProcess()->field_b0->m_frame; }
static inline Unk_AiFrame Unk_ContextAiFrame()
{
    Unk_AiFrame f;
    f.m_value = Unk_ContextFrame();
    return f;
}
static inline Unk_SearchKnowledge* Unk_SearchKnowledgeOf(Unk_Npc* pNpc)
{
    return Unk_NpcSearchKnowledge(Unk_NpcChar(pNpc));
}
static inline U32& Unk_NpcField668(Unk_Npc* pNpc) { return *(U32*)((U8*)pNpc + 0x668); }   // npc +0x668 [V]

// The NPC's animation controllers (+0x610; assert text 'pNpc->GetAnimationControllers()') and the
// corner controller in their +0x08 table at +0x80 ('GetCornerController()'). [V]
static inline U8* Unk_NpcAnimControllers(Unk_Npc* pNpc) { return *(U8**)((U8*)pNpc + 0x610); }
static inline Unk_CornerController* Unk_CornerControllerOf(U8* pControllers)
{
    return *(Unk_CornerController**)(*(U8**)(pControllers + 8) + 0x80);
}
static inline Unk_CornerController* Unk_NpcCornerController(Unk_Npc* pNpc)
{
    return Unk_NpcAnimControllers(pNpc) ? Unk_CornerControllerOf(Unk_NpcAnimControllers(pNpc)) : NULL;
}

// The NPC's +0x600 object (nav state machine [I]): +0x10 its current state, whose +0x10 is the
// state record (compared with g_167b288); the path at +0x440; flags +0x3d0; a point +0x410. [V]
static inline U8* Unk_NpcNav600(Unk_Npc* pNpc) { return *(U8**)((U8*)pNpc + 0x600); }
static inline bool Unk_NavInState(const U8* pNav, const void* pRecord)
{
    const U8* pState = *(U8* const*)(pNav + 0x10);
    return pState && *(void* const*)(pState + 0x10) == pRecord;
}

static inline void* Unk_ApOf(const Unk_ApHandle* pHandle) { return sub_0898540((void*)pHandle); }
static inline Unk_ActionPack* Unk_ApOf(U32* pHandle) { return (Unk_ActionPack*)sub_0898540(pHandle); }

// path-waypoints.h (inlined; this TU's copy names the header '../../shared/src\\gamelib/...').
// The count is signed (jl), the index unsigned (zero-extended).  [V 0x127efc..0x127fd1]
static inline I32 GetWaypointCount(const Unk_PathWaypoints* self)
{
    RECON_ASSERT(self->m_count >= 0 && self->m_count <= Unk_PathWaypoints::kMaxCount,
                 "m_count >= 0 && m_count <= kMaxCount", PATH_WAYPOINTS_H_FILE, "GetWaypointCount", 0x26);
    return (self->m_count >= 0 && self->m_count <= Unk_PathWaypoints::kMaxCount) ? self->m_count : 0;
}
static inline const Unk_Vec4& GetWaypoint(const Unk_PathWaypoints* self, U32 i) { return self->m_points[i]; }

static inline float HSum3f(__m128 m) { return _mm_cvtss_f32(UnkV_HSum3(m)); }
static inline __m128 SafeNormalize(__m128 v) { return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setzero_ps()); }
// Local z axis of a rotation quaternion (x, y, z, w), as the image builds it.
static inline __m128 QuatZAxis(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// ---------------------------------------------------------------------------
// BehaviorCornerCheck (file-local overlay; see the header comment).
// ---------------------------------------------------------------------------
class BehaviorCornerCheck : public BehaviorFsm
{
public:
    struct Params   // 0x60 bytes
    {
        Params();                                 // 0x1262d0
        U32                m_typeId;              // +0x00 [V] 0x42d0857
        Unk_ApHandle       m_hAp;                 // +0x04 [V] the corner action pack ('pAp')
        I32                field_08;              // +0x08 [V] 0; NavMoveParams +0x04 and npc +0x668
        alignas(16) Unk_LookAimStorage m_lookAim; // +0x10 [V] 0x1494ef8 mode by default (alignas [I])
        U8                 m_checkBothSides : 1;  // +0x50 bit 0 [V][N '!m_params.m_checkBothSides']
    };

    class MovingToCorner : public Unk_BehaviorFsmState
    {
    public:
        MovingToCorner(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~MovingToCorner();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        void sub_01275a0();
        BehaviorCornerCheck* Self() const { return (BehaviorCornerCheck*)m_pSelf; }
    };

    class CheckCorner : public Unk_BehaviorFsmState
    {
    public:
        CheckCorner(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~CheckCorner();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorCornerCheck* Self() const { return (BehaviorCornerCheck*)m_pSelf; }
    };

    BehaviorCornerCheck(const void* pRawParams);   // 0x126390
    virtual ~BehaviorCornerCheck();                // 0x126f40 / 0x126f90
    virtual void vf_50(Unk_Npc* pNpc);             // +0x50 0x126630 Start [N assert]
    virtual void vf_58(Unk_Npc* pNpc);             // +0x58 0x126800 stop
    virtual void vf_60(Unk_Npc* pNpc);             // +0x60 0x1265a0 update

    static void* TypeFactory(void* pParams, void* pMem);   // 0x126350
    bool GoMovingToCorner();                               // 0x1267e0
    bool GoCheckCorner();                                  // 0x126950

    Params              m_params;     // +0x0a0 [V]
    bool                field_100;    // +0x100 [V] the entry is reachable (MovingToCorner) [I]
    bool                field_101;    // +0x101 [V] CheckCorner's exit work done
    // +0x110 [V] entry definition filled by the corner controller (Unk_CornerEntryDef view); the
    // constructor inlined here is Unk_CinematicParams's, store for store.
    Unk_CinematicParams m_entryDef;
};   // 0x1d0 [V type registration]

static inline Unk_CornerEntryDef* Unk_EntryDef(BehaviorCornerCheck* p)
{
    return (Unk_CornerEntryDef*)(void*)&p->m_entryDef;
}

// The parameter copy of a BehaviorInteractWithEnvMove (+0xa0; see the header comment). [V]
static inline BehaviorInteractWithEnvMove::Params& EnvMoveParams(BehaviorInteractWithEnvMove* p)
{
    return *(BehaviorInteractWithEnvMove::Params*)(void*)&p->m_paramsTypeId;
}

class BehaviorInteractWithEnvMove::CornerCheckMove : public Unk_BehaviorFsmState
{
public:
    CornerCheckMove(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~CornerCheckMove();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    BehaviorInteractWithEnvMove* Self() const { return (BehaviorInteractWithEnvMove*)m_pSelf; }
};

class BehaviorInteractWithEnvMove::IdlePerformance : public Unk_BehaviorFsmState
{
public:
    IdlePerformance(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~IdlePerformance();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    BehaviorInteractWithEnvMove* Self() const { return (BehaviorInteractWithEnvMove*)m_pSelf; }
};

class BehaviorInteractWithEnvMove::FindNextInteractable : public Unk_BehaviorFsmState
{
public:
    FindNextInteractable(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~FindNextInteractable();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    bool sub_0127e70();
    void sub_0128030();
    BehaviorInteractWithEnvMove* Self() const { return (BehaviorInteractWithEnvMove*)m_pSelf; }
};

extern Unk_TypeRecord   g_1577e90;   // BehaviorCornerCheck type record
extern Unk_TypeRecord   g_1577f50;   // BehaviorInteractWithEnvMove type record
extern Unk_FsmStateDesc g_1577f20;   // "CheckCorner"
extern Unk_FsmStateDesc g_1577f38;   // "MovingToCorner"
extern Unk_FsmStateDesc g_1577fe0;   // "CornerCheckMove"
extern Unk_FsmStateDesc g_1577ff8;   // "IdlePerformance"
extern Unk_FsmStateDesc g_1578010;   // "FindNextInteractable"

// 0x1577e80: four dwords set by the static initialiser (0, 150, 300, 300), not otherwise used in
// the image (UNRESOLVED).
static Unk_StaticWord g_1577e80(0);
static Unk_StaticWord g_1577e84(150);
static Unk_StaticWord g_1577e88(300);
static Unk_StaticWord g_1577e8c(300);

// @func 0x001262d0 sym=_ZN19BehaviorCornerCheck6ParamsC2Ev
// No callers (inlined in the constructor and in CornerCheckMove's enter).
BehaviorCornerCheck::Params::Params()
    : m_typeId(kBehaviorCornerCheckTypeId), m_hAp(NULL), field_08(0), m_checkBothSides(0)
{
    m_lookAim = Unk_LookAimMode_1494ef8();
}

// @func 0x00126350 sym=_ZN19BehaviorCornerCheck11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorCornerCheck::$TypeFactory).
void* BehaviorCornerCheck::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x1d0);
    new (pMem) BehaviorCornerCheck(pParams);
    return pMem;
}

// @func 0x00126390 sym=_ZN19BehaviorCornerCheckC2EPKv
BehaviorCornerCheck::BehaviorCornerCheck(const void* pRawParams)
    : BehaviorFsm(kBehaviorCornerCheckTypeId), field_100(false)
{
    m_params = *BehaviorPunRequired<Params>(pRawParams, m_typeId);
}

// @func 0x001265a0
// Update: fail (0xfe721cf7) once the action pack is gone; otherwise apply a pending state switch
// and update the current state.
void BehaviorCornerCheck::vf_60(Unk_Npc* pNpc)
{
    if (!Unk_ApOf(&m_params.m_hAp)) {
        sub_010dd90(0xfe721cf7);
        return;
    }
    m_fsm.sub_0c02960();
    if (Unk_BehaviorFsmState* pState = (Unk_BehaviorFsmState*)(void*)m_fsm.m_pState)
        pState->vf_30();
}

// @func 0x00126600
// Running and in CheckCorner.  Caller sub_011e170 (TU 151).
bool sub_0126600(const BehaviorCornerCheck* pBehavior)
{
    if (pBehavior->m_status != Behavior::kStatusRunning)
        return false;
    const Unk_BehaviorFsmState* pState = (const Unk_BehaviorFsmState*)(const void*)pBehavior->m_fsm.m_pState;
    if (pState == NULL)
        return false;
    return pState->m_pDesc == &g_1577f20;
}

// @func 0x00126630
// Start: base start; the corner controller and the action pack must exist and only one side be
// checked (asserts); the controller computes the entry (sub_0195b40, sub_0196010) from the NPC's
// move record: MovingToCorner, else fail 0xcf4545d5.
void BehaviorCornerCheck::vf_50(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_50(pNpc);
    Unk_CornerController* pCornerController = Unk_NpcCornerController(pNpc);
    RECON_ASSERT(pCornerController, "pCornerController", BEHAVIOR_INTERACT_ENV_MOVE_FILE, "Start", 0x64);
    const Unk_ActionPack* pAp = (const Unk_ActionPack*)Unk_ApOf(&m_params.m_hAp);
    RECON_ASSERT(pAp, "pAp", BEHAVIOR_INTERACT_ENV_MOVE_FILE, "Start", 0x67);
    RECON_ASSERT(!m_params.m_checkBothSides, "!m_params.m_checkBothSides", BEHAVIOR_INTERACT_ENV_MOVE_FILE,
                 "Start", 0x69);
    field_101 = false;
    Unk_NavCharMoveRecord rec;
    pCornerController->sub_0195970(&rec);
    alignas(16) U8 candBuf[0x100];   // INFERRED storage of the 0x100-byte candidate record
    Unk_MoveCandidate* pCand = (Unk_MoveCandidate*)(void*)candBuf;
    sub_07d37c0(pCand);
    if (sub_0195b40(pCornerController, &rec, pAp, m_params.m_checkBothSides, pCand, Unk_EntryDef(this)) &&
        sub_0196010(pCornerController, &rec, pAp, pCand))
        m_fsm.SetupNextState(&g_1577f38, NULL, 0);
    else
        sub_010dd90(0xcf4545d5);
}

// @func 0x001267e0
// No callers (inlined elsewhere).
bool BehaviorCornerCheck::GoMovingToCorner()
{
    return m_fsm.SetupNextState(&g_1577f38, NULL, 0);
}

// @func 0x00126800
// Stop: base stop; stop the corner controller if it is active (no NULL test here); release the
// NPC's sub_0869230 state; release the action pack if this NPC reserved it.
void BehaviorCornerCheck::vf_58(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_58(pNpc);
    Unk_CornerController* pCornerController = Unk_NpcCornerController(pNpc);
    if (pCornerController->CtrlVf60())
        pCornerController->sub_0195820();
    if (sub_0869230(Unk_NpcChar(pNpc)))
        sub_0869210(Unk_NpcChar(pNpc), "", 0, "");
    if (Unk_ActionPack* pAp = (Unk_ActionPack*)Unk_ApOf(&m_params.m_hAp)) {
        if (pAp->vf_b0(pNpc)) {
            // Slot +0xc0 is called with the NPC as a second argument (unk/nav.h declares vf_c0()
            // without one; the callee 0x878550 does not read it). [V 0x126893]
            typedef void (*Fn)(Unk_ActionPack*, Unk_Npc*);
            Unk_VirtualSlot<Fn>(pAp, 0xc0)(pAp, pNpc);
        }
    }
}

// @func 0x001268c0
// Returns the vector at p + 0x60; the first argument is not read.  No callers or references:
// role and types UNRESOLVED (an entry definition's or an action pack frame's +0x60 [I]).
Unk_Vec4 sub_01268c0(const void* pUnused, const U8* p)
{
    return *(const Unk_Vec4*)(p + 0x60);
}

// @func 0x001268d0 sym=_ZN19BehaviorCornerCheck14MovingToCorner12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorCornerCheck::MovingToCorner::$StateFactory).
Unk_BehaviorFsmState* BehaviorCornerCheck::MovingToCorner::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new MovingToCorner(pDesc);
}

// @func 0x00126910 sym=_ZN19BehaviorCornerCheck11CheckCorner12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorCornerCheck::CheckCorner::$StateFactory).
Unk_BehaviorFsmState* BehaviorCornerCheck::CheckCorner::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new CheckCorner(pDesc);
}

// @func 0x00126950
// Callers: none direct (inlined in MovingToCorner's helper 0x1275a0).
bool BehaviorCornerCheck::GoCheckCorner()
{
    return m_fsm.SetupNextState(&g_1577f20, NULL, 0);
}

// @func 0x00126970 sym=_ZN27BehaviorInteractWithEnvMove6ParamsC2Ev
// Callers 0x116740 (behavior-search.cpp) and 0x260700; inlined in the constructor.
BehaviorInteractWithEnvMove::Params::Params()
    : m_typeId(kBehaviorInteractWithEnvMoveTypeId), field_10(_mm_setzero_ps()), field_20(0), field_70(1),
      field_71_0(0), field_71_1(0)
{
    m_lookAim = Unk_LookAimMode_1494ef8();
}

// @func 0x001269f0 sym=_ZN27BehaviorInteractWithEnvMove11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorInteractWithEnvMove::$TypeFactory).
void* BehaviorInteractWithEnvMove::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x180);
    new (pMem) BehaviorInteractWithEnvMove(pParams);
    return pMem;
}

// @func 0x00126a30 sym=_ZN27BehaviorInteractWithEnvMoveC2EPKv
// The parameter copy at +0xa0 is default-constructed in place (EnvMoveParams; INFERRED form: the
// original holds a Params member there), then assigned from the raw parameters.
BehaviorInteractWithEnvMove::BehaviorInteractWithEnvMove(const void* pRawParams)
    : BehaviorFsm(kBehaviorInteractWithEnvMoveTypeId)
{
    new (&m_paramsTypeId) Params();
    sub_0898520(&field_130, NULL);
    field_160 = 0;
    field_164 = 0;
    field_168_0 = 0;
    field_168_1 = 0;
    field_168_2 = 0;
    field_168_3 = 0;
    field_168_4 = 0;
    field_168_5 = 0;
    field_168_6 = 0;
    field_168_7 = 0;
    field_168_8 = 0;
    field_174 = -1.0f;
    EnvMoveParams(this) = *BehaviorPunRequired<Params>(pRawParams, m_typeId);
}

// @func 0x00126bf0
// Update: apply a pending state switch and update the state; with parameter bit +0x71.1, every
// 0.1 s give the search knowledge the NPC's facing while the player approaches (sub_011e2c0),
// else clear it.
void BehaviorInteractWithEnvMove::vf_60(Unk_Npc* pNpc)
{
    m_fsm.sub_0c02960();
    if (Unk_BehaviorFsmState* pState = (Unk_BehaviorFsmState*)(void*)m_fsm.m_pState)
        pState->vf_30();
    if (EnvMoveParams(this).field_71_1) {
        field_170 += GetProcessDeltaTime();
        if (field_170 > 0.1f) {
            field_170 = 0.0f;
            Unk_Vec4 dir(_mm_setzero_ps());
            Unk_SearchKnowledge* pSk = Unk_SearchKnowledgeOf(pNpc);
            if (sub_011e2c0(&dir))
                sub_022add0(pSk, &dir, 0.1f);
            else
                sub_022ada0(pSk);
        }
    }
}

// @func 0x00126ca0
// Returns 0.  No callers or references; signature UNRESOLVED.
U32 sub_0126ca0()
{
    return 0;
}

// @func 0x00126cb0
// Start: base start; the animation controllers and the corner controller must exist (asserts);
// state bits: 0 set, 1, 2, 5, 6 cleared; no candidates (+0x120, +0x128); clear the search
// knowledge's approach; sub_011f460; FindNextInteractable.
void BehaviorInteractWithEnvMove::vf_50(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_50(pNpc);
    RECON_ASSERT(Unk_NpcAnimControllers(pNpc), "pNpc->GetAnimationControllers()", BEHAVIOR_INTERACT_ENV_MOVE_FILE,
                 "Start", 0x326);
    RECON_ASSERT(Unk_CornerControllerOf(Unk_NpcAnimControllers(pNpc)),
                 "pNpc->GetAnimationControllers()->GetCornerController()", BEHAVIOR_INTERACT_ENV_MOVE_FILE, "Start",
                 0x327);
    Unk_SearchKnowledge* pSk = Unk_SearchKnowledgeOf(pNpc);
    field_168_0 = 1;
    field_168_1 = 0;
    field_168_2 = 0;
    field_168_5 = 0;
    field_168_6 = 0;
    field_120 = NULL;
    field_128 = NULL;
    sub_022ada0(pSk);
    sub_011f460();
    m_fsm.SetupNextState(&g_1578010, NULL, 0);
}

// @func 0x00126db0
// No callers (inlined elsewhere).
bool BehaviorInteractWithEnvMove::GoFindNextInteractable()
{
    return m_fsm.SetupNextState(&g_1578010, NULL, 0);
}

// @func 0x00126dd0
// Stop: base stop; forget the action pack; free the candidates (+0x120) and +0x128.
void BehaviorInteractWithEnvMove::vf_58(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_58(pNpc);
    field_130 = Unk_ApHandle(NULL).m_value;
    if (field_120) {
        operator delete(field_120);
        field_120 = NULL;
    }
    if (field_128) {
        operator delete(field_128);
        field_128 = NULL;
    }
}

// @func 0x00126e40 sym=_ZN27BehaviorInteractWithEnvMove15CornerCheckMove12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorInteractWithEnvMove::CornerCheckMove::$StateFactory).
Unk_BehaviorFsmState* BehaviorInteractWithEnvMove::CornerCheckMove::StateFactory(const Unk_FsmStateDesc* pDesc,
                                                                                 void* pMem)
{
    return new CornerCheckMove(pDesc);
}

// @func 0x00126e80
// No callers (inlined elsewhere).
bool BehaviorInteractWithEnvMove::GoCornerCheckMove()
{
    return m_fsm.SetupNextState(&g_1577fe0, NULL, 0);
}

// @func 0x00126ea0 sym=_ZN27BehaviorInteractWithEnvMove15IdlePerformance12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorInteractWithEnvMove::IdlePerformance::$StateFactory).
Unk_BehaviorFsmState* BehaviorInteractWithEnvMove::IdlePerformance::StateFactory(const Unk_FsmStateDesc* pDesc,
                                                                                 void* pMem)
{
    return new IdlePerformance(pDesc);
}

// @func 0x00126ee0
// No callers (inlined elsewhere).
bool BehaviorInteractWithEnvMove::GoIdlePerformance()
{
    return m_fsm.SetupNextState(&g_1577ff8, NULL, 0);
}

// @func 0x00126f00 sym=_ZN27BehaviorInteractWithEnvMove20FindNextInteractable12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorInteractWithEnvMove::FindNextInteractable::$StateFactory).
Unk_BehaviorFsmState* BehaviorInteractWithEnvMove::FindNextInteractable::StateFactory(const Unk_FsmStateDesc* pDesc,
                                                                                      void* pMem)
{
    return new FindNextInteractable(pDesc);
}

// @func 0x00126f40 sym=_ZN19BehaviorCornerCheckD2Ev
// @func 0x00126f90 sym=_ZN19BehaviorCornerCheckD0Ev
BehaviorCornerCheck::~BehaviorCornerCheck()
{
}

// @func 0x00126fe0 sym=_ZN27BehaviorInteractWithEnvMoveD2Ev
// @func 0x00127030 sym=_ZN27BehaviorInteractWithEnvMoveD0Ev
// Destroys the parameter copy's look/aim storage (+0xd0; see the constructor).
BehaviorInteractWithEnvMove::~BehaviorInteractWithEnvMove()
{
    EnvMoveParams(this).m_lookAim.~Unk_LookAimStorage();
}

// @func 0x00127080 sym=_ZN19BehaviorCornerCheck14MovingToCornerD2Ev
// @func 0x00127090 sym=_ZN19BehaviorCornerCheck14MovingToCornerD0Ev
BehaviorCornerCheck::MovingToCorner::~MovingToCorner()
{
}

// @func 0x001270a0
// Walk to the entry point (NavMoveParams 0.1, parameter +0x08) with the parameter look/aim mode
// (priority 2).  The entry counts as reachable (field_100) unless the NPC is already within 1 m
// and faces more than ~73 degrees away from the entry rotation (z axes' dot < 0.3).
void BehaviorCornerCheck::MovingToCorner::OnEnter()
{
    BehaviorCornerCheck* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    __m128 entryRot = pSelf->m_entryDef.field_70.m;
    const Locator& npcLoc = Unk_NpcLocatable(pNpc)->m_boundFrame.m_loc;
    __m128 npcPos = npcLoc.m_pos.m;
    __m128 npcRot = npcLoc.m_rot.m;
    pSelf->field_100 = true;
    Unk_Vec4 target = pSelf->m_entryDef.field_60;
    __m128 d = _mm_sub_ps(npcPos, target.m);
    if (HSum3f(_mm_mul_ps(d, d)) < 1.0f) {
        if (HSum3f(_mm_mul_ps(QuatZAxis(entryRot), QuatZAxis(npcRot))) < 0.3f)
            pSelf->field_100 = false;
    }
    Unk_NavMoveParams params;
    params.m_00 = 0.1f;
    params.m_04 = pSelf->m_params.field_08;
    params.m_08 = 0;
    params.m_0c = 1;
    params.m_10 = 0;
    for (int i = 0; i < 5; i++)
        params.m_18[i] = 0;
    sub_0869710(Unk_NpcChar(pNpc), &target, &params);
    sub_08721b0(Unk_NpcChar(pNpc), 0, 0);
    sub_00ac0f0(Unk_NpcChar(pNpc), "", 0, "", pSelf->m_params.m_lookAim.Get(), 2, -1.0f);
}

// @func 0x00127290
// MovingToCorner's exit: empty.
void BehaviorCornerCheck::MovingToCorner::OnExit()
{
}

// @func 0x001272a0
// Drive the walk by the NPC's move state (sub_086b7c0): 0 and 2 (moving): fail 0x3e82d92d after
// more than 120 frames of the current move (and go on); in nav state g_167b288, once the corner
// controller confirms the entry (sub_0196120): unreachable entries become reachable and finish;
// within sqrt(0.02) in XZ, or when the entry is not nearer the pack than the NPC and lies ahead
// of the NPC on the way to the pack, finish; otherwise move to the entry again (npc +0x668 =
// parameter +0x08).  3 (arrived): finish.  4: fail 0xb840f19e.  Finish: sub_01275a0.
bool BehaviorCornerCheck::MovingToCorner::vf_30()
{
    BehaviorCornerCheck* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    switch (sub_086b7c0(Unk_NpcChar(pNpc))) {
    case 0:
    case 2: {
        if (sub_086b8b0(Unk_NpcChar(pNpc)).m_value > 0x78)
            pSelf->sub_010dd90(0x3e82d92d);
        U8* pNav = Unk_NpcNav600(pNpc);
        Unk_CornerController* pCornerController = Unk_NpcCornerController(pNpc);
        if (!Unk_NavInState(pNav, g_167b288))
            break;
        const Unk_ActionPack* pAp = (const Unk_ActionPack*)Unk_ApOf(&pSelf->m_params.m_hAp);
        if (!sub_0196120(pCornerController, pAp, pSelf->m_params.m_checkBothSides, Unk_EntryDef(pSelf)))
            break;
        if (!pSelf->field_100) {
            pSelf->field_100 = true;
            sub_01275a0();
            break;
        }
        Unk_Vec4 entryPos = pSelf->m_entryDef.field_60;
        __m128 d = _mm_sub_ps(entryPos.m, Unk_NpcLocatable(pNpc)->m_boundFrame.m_loc.m_pos.m);
        d = _mm_mul_ps(d, d);
        __m128 distSq = _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d));
        const Unk_ActionPack* pAp2 = (const Unk_ActionPack*)Unk_ApOf(&pSelf->m_params.m_hAp);
        if ((double)_mm_cvtss_f32(distSq) < 0.02) {
            sub_01275a0();
            break;
        }
        __m128 apPos = pAp2->m_frame.m_loc.m_pos.m;
        __m128 npcPos = Unk_NpcLocatable(pNpc)->m_boundFrame.m_loc.m_pos.m;
        __m128 toAp = _mm_sub_ps(apPos, npcPos);
        __m128 b = _mm_sub_ps(entryPos.m, apPos);
        b = _mm_mul_ps(b, b);
        __m128 a = _mm_mul_ps(toAp, toAp);
        if (_mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(b), UnkV_Splat2(b))) >=
            _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(a), UnkV_Splat2(a)))) {
            __m128 toEntry = SafeNormalize(_mm_sub_ps(entryPos.m, npcPos));
            if (HSum3f(_mm_mul_ps(toEntry, SafeNormalize(toAp))) > 0.0f) {
                sub_01275a0();
                break;
            }
        }
        BehaviorCornerCheck* pOwner = Self();
        Unk_Npc* pMover = pOwner->m_pNpc;
        sub_08693d0(Unk_NpcChar(pMover), &entryPos);
        Unk_NpcField668(pMover) = pOwner->m_params.field_08;
        sub_08721b0(Unk_NpcChar(pMover), 0, 0);
        break;
    }
    case 3:
        sub_01275a0();
        break;
    case 4:
        pSelf->sub_010dd90(0xb840f19e);
        break;
    }
    // Debug draw left out of the build: the locator is fetched twice and not used. [V 0x127559]
    if (g_15761d0[0x25b]) {
        Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs();
        Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs();
    }
    return true;
}

// @func 0x001275a0
// Finish the walk: with a reachable entry, reserve the action pack for the NPC; when the search
// coordinator group (if any) does not object to its position (sub_01dcf80), CheckCorner;
// otherwise complete.
void BehaviorCornerCheck::MovingToCorner::sub_01275a0()
{
    BehaviorCornerCheck* pSelf = Self();
    if (pSelf->field_100) {
        Unk_Npc* pNpc = pSelf->m_pNpc;
        Unk_ActionPack* pAp = (Unk_ActionPack*)Unk_ApOf(&pSelf->m_params.m_hAp);
        if (pAp && pAp->vf_b8(Unk_NpcAsProcess(pNpc))) {
            Unk_Vec4 posDir[2] = {Unk_Vec4(_mm_setzero_ps()), Unk_Vec4(_mm_setzero_ps())};
            sub_011f3c0(pAp, posDir);
            Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc);
            if (pGroup == NULL || !sub_01dcf80(pGroup, Unk_NpcChar(pNpc), posDir)) {
                pSelf->m_fsm.SetupNextState(&g_1577f20, NULL, 0);
                return;
            }
        }
    }
    pSelf->sub_010dae0();
}

// @func 0x00127650 sym=_ZN19BehaviorCornerCheck11CheckCornerD2Ev
// @func 0x00127660 sym=_ZN19BehaviorCornerCheck11CheckCornerD0Ev
BehaviorCornerCheck::CheckCorner::~CheckCorner()
{
}

// @func 0x00127670
// Enter: sub_0872af0 and sub_08691d0 on the NPC; start the corner animation (controller slot +0x90,
// or +0x98 when both sides are checked) with the entry definition; mark the search look/aim
// (sub_01c19f0); tell the search coordinator group.
void BehaviorCornerCheck::CheckCorner::OnEnter()
{
    BehaviorCornerCheck* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    sub_0872af0(Unk_NpcChar(pNpc));
    sub_08691d0(Unk_NpcChar(pNpc), "", 0, "");
    pSelf->field_101 = false;
    if (Unk_CornerController* pCornerController = Unk_NpcCornerController(pNpc)) {
        if (const Unk_ActionPack* pAp = (const Unk_ActionPack*)Unk_ApOf(&pSelf->m_params.m_hAp)) {
            if (!pSelf->m_params.m_checkBothSides)
                pCornerController->vf_90(pAp, Unk_EntryDef(pSelf));
            else
                pCornerController->vf_98(pAp, Unk_EntryDef(pSelf));
        }
    }
    sub_01c19f0(sub_00c2b20(Unk_NpcChar(pNpc)), Unk_NpcChar(pNpc));
    if (Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc))
        sub_01d8270(pGroup, Unk_NpcChar(pNpc));
}

// @func 0x00127750
// Exit: undo the search look/aim mark; once, sub_0869fc0(-1).
void BehaviorCornerCheck::CheckCorner::OnExit()
{
    BehaviorCornerCheck* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    sub_01c1a00(sub_00c2b20(Unk_NpcChar(pNpc)), Unk_NpcChar(pNpc));
    if (!pSelf->field_101) {
        sub_0869fc0(Unk_NpcChar(pNpc), -1.0f);
        pSelf->field_101 = true;
    }
}

// @func 0x001277a0
// Once the corner controller is idle (slot +0x60 false; no NULL tests): tell the search coordinator
// group, send event 0xb1afc8fc with the entry locator (boxed type 12) to the NPC, and complete.
bool BehaviorCornerCheck::CheckCorner::vf_30()
{
    BehaviorCornerCheck* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (!Unk_CornerControllerOf(Unk_NpcAnimControllers(pNpc))->CtrlVf60()) {
        if (Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc))
            sub_01d8280(pGroup, Unk_NpcChar(pNpc));
        Process* pProcess = Unk_NpcAsProcess(pNpc);
        Unk_ProcessHandleRec* pRec = pProcess->m_pHandle;
        U32 pid = pProcess->field_8c;
        Unk_BoxedValue p0, p1, p2, p3, ret;
        p0.m_type = 12;
        sub_0becb40((void**)&p0.m_value, &pSelf->m_entryDef.field_60);
        p1.m_type = 0; p2.m_type = 0; p3.m_type = 0;   // Q14: tags stored before the values, as in the original
        p1.m_value = 0; p2.m_value = 0; p3.m_value = 0;
        sub_0a71ca0(&ret, NULL, 0, 0xb1afc8fc, pRec, pid, &p0, &p1, &p2, &p3);
        pSelf->field_101 = true;
        pSelf->sub_010dae0();
    }
    return true;
}

// @func 0x001278a0 sym=_ZN27BehaviorInteractWithEnvMove15CornerCheckMoveD2Ev
// @func 0x001278b0 sym=_ZN27BehaviorInteractWithEnvMove15CornerCheckMoveD0Ev
BehaviorInteractWithEnvMove::CornerCheckMove::~CornerCheckMove()
{
}

// @func 0x001278c0
// Enter: with a live action pack (+0x130), report it to the search knowledge (sub_011f330) and
// replace the child with a BehaviorCornerCheck on it (both sides from bit 4, the parameter
// look/aim mode).  State bits: 0 cleared, 5 set.
void BehaviorInteractWithEnvMove::CornerCheckMove::OnEnter()
{
    BehaviorInteractWithEnvMove* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (Unk_ApOf(&pSelf->field_130)) {
        BehaviorCornerCheck::Params params;
        params.m_hAp.m_value = pSelf->field_130;
        params.m_checkBothSides = pSelf->field_168_4;
        params.m_lookAim = EnvMoveParams(pSelf).m_lookAim;
        pSelf->sub_011f330(pNpc, (const Unk_ActionPack*)Unk_ApOf(&params.m_hAp));
        pSelf->sub_010df00(pNpc);
        pSelf->ChangeChildBehavior(pNpc, new BehaviorCornerCheck(&params));
    }
    pSelf->field_168_0 = 0;
    pSelf->field_168_5 = 1;
}

// @func 0x00127a10
void BehaviorInteractWithEnvMove::CornerCheckMove::OnExit()
{
    Self()->field_168_5 = 0;
}

// @func 0x00127a20
// A reversed path (bit 8) that is not in a running corner check goes to IdlePerformance (bit 8
// cleared).  Otherwise follow the child: failed fails with its reason, completed goes to
// FindNextInteractable.
bool BehaviorInteractWithEnvMove::CornerCheckMove::vf_30()
{
    BehaviorInteractWithEnvMove* pSelf = Self();
    if (pSelf->field_168_8 && !pSelf->sub_011e170()) {
        pSelf->m_fsm.SetupNextState(&g_1577ff8, NULL, 0);
        pSelf->field_168_8 = 0;
    } else if (Behavior* pChild = pSelf->m_pChildBehavior) {
        if (pChild->m_status == kStatusCompleted)
            pSelf->m_fsm.SetupNextState(&g_1578010, NULL, 0);
        else if (pChild->m_status == kStatusFailed)
            pSelf->sub_010dd90(pChild->field_0c);
    }
    return true;
}

// @func 0x00127ab0 sym=_ZN27BehaviorInteractWithEnvMove15IdlePerformanceD2Ev
// @func 0x00127ac0 sym=_ZN27BehaviorInteractWithEnvMove15IdlePerformanceD0Ev
BehaviorInteractWithEnvMove::IdlePerformance::~IdlePerformance()
{
}

// @func 0x00127ad0
// Enter: bit 3; end frame = now + field_174 * 300; search knowledge history entry 5 at this frame
// (sub_0229e70); sub_0869fc0(-1).
void BehaviorInteractWithEnvMove::IdlePerformance::OnEnter()
{
    BehaviorInteractWithEnvMove* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_SearchKnowledge* pSk = Unk_SearchKnowledgeOf(pNpc);
    pSelf->field_168_3 = 1;
    pSelf->field_164 = Unk_ContextFrame() + (I32)(pSelf->field_174 * 300.0f);
    sub_0229e70(pSk, 5, Unk_ContextAiFrame());
    sub_0869fc0(Unk_NpcChar(pNpc), -1.0f);
}

// @func 0x00127b70
void BehaviorInteractWithEnvMove::IdlePerformance::OnExit()
{
    Self()->field_168_3 = 0;
}

// @func 0x00127b80
// FindNextInteractable when the end frame is negative or reached.
bool BehaviorInteractWithEnvMove::IdlePerformance::vf_30()
{
    BehaviorInteractWithEnvMove* pSelf = Self();
    if (pSelf->field_164 < 0 || !(Unk_ContextFrame() < pSelf->field_164))
        pSelf->m_fsm.SetupNextState(&g_1578010, NULL, 0);
    return true;
}

// @func 0x00127bd0 sym=_ZN27BehaviorInteractWithEnvMove20FindNextInteractableD2Ev
// @func 0x00127be0 sym=_ZN27BehaviorInteractWithEnvMove20FindNextInteractableD0Ev
BehaviorInteractWithEnvMove::FindNextInteractable::~FindNextInteractable()
{
}

// @func 0x00127bf0
// Enter: replace the child with a BehaviorMoveTo to the parameter position (no action pack,
// mode parameter +0x20, distances -1, the parameter look/aim mode); timer 0.4 s; bit 6; vf_60's
// timer 0; search knowledge +0xd30 = 0.
void BehaviorInteractWithEnvMove::FindNextInteractable::OnEnter()
{
    BehaviorInteractWithEnvMove* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    BehaviorInteractWithEnvMove::Params& params = EnvMoveParams(pSelf);
    BehaviorMoveTo::Params move(0);
    move.m_hAp = Unk_ApHandle(NULL);
    move.m_pos = params.field_10;
    move.field_4c = params.field_20;
    move.field_94 = 0;
    move.field_44 = -1.0f;
    move.field_48 = -1.0f;
    move.m_lookAim = params.m_lookAim;
    move.field_98 = 0;
    pSelf->sub_010df00(pNpc);
    pSelf->ChangeChildBehavior(pNpc, new BehaviorMoveTo(&move));
    pSelf->field_16c = 0.4f;
    pSelf->field_168_6 = 1;
    pSelf->field_170 = 0.0f;
    *(U32*)((U8*)Unk_SearchKnowledgeOf(pNpc) + 0xd30) = 0;   // search knowledge +0xd30 [V]
}

// @func 0x00127d10
void BehaviorInteractWithEnvMove::FindNextInteractable::OnExit()
{
    Self()->field_168_6 = 0;
}

// @func 0x00127d20
// A reversed path (bit 8) goes to IdlePerformance (bit 8 cleared).  Otherwise, while the path ends
// near the target (sub_0127e70), count the timer down (not while the search coordinator group's
// sub_01dd360 holds); when it runs out, look for an interactable (sub_0128030), tell the group and
// restart it at 0.4 s.  Then follow the child: failed fails with its reason, completed completes.
bool BehaviorInteractWithEnvMove::FindNextInteractable::vf_30()
{
    BehaviorInteractWithEnvMove* pSelf = Self();
    if (pSelf->field_168_8) {
        pSelf->m_fsm.SetupNextState(&g_1577ff8, NULL, 0);
        pSelf->field_168_8 = 0;
        return true;
    }
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (sub_0127e70()) {
        Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc);
        if (!(pGroup && sub_01dd360(pGroup, Unk_NpcChar(pNpc), Unk_ContextAiFrame(), 0.1f)))
            pSelf->field_16c -= GetProcessDeltaTime();
        if (pSelf->field_16c <= 0.0f) {
            sub_0128030();
            if (pGroup)
                sub_01dd320(pGroup, Unk_NpcChar(pNpc), Unk_ContextAiFrame());
            pSelf->field_16c = 0.4f;
        }
    }
    if (Behavior* pChild = pSelf->m_pChildBehavior) {
        if (pChild->m_status == kStatusCompleted)
            pSelf->sub_010dae0();
        else if (pChild->m_status == kStatusFailed)
            pSelf->sub_010dd90(pChild->field_0c);
    }
    return true;
}

// @func 0x00127e70
// With parameter +0x70 set, the search coordinator group (if any) allowing it (sub_01dd350), the
// nav state g_167b288 and a path of at least two waypoints: the path's last waypoint (flag 0x40 of
// +0x3d0) or the point +0x410 (flag 2) is near the parameter position (sub_011f670).
bool BehaviorInteractWithEnvMove::FindNextInteractable::sub_0127e70()
{
    BehaviorInteractWithEnvMove* pSelf = Self();
    BehaviorInteractWithEnvMove::Params& params = EnvMoveParams(pSelf);
    if (!params.field_70)
        return false;
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc)) {
        if (!sub_01dd350(pGroup, Unk_NpcChar(pNpc), Unk_ContextAiFrame()))
            return false;
    }
    U8* pNav = Unk_NpcNav600(pNpc);
    if (!Unk_NavInState(pNav, g_167b288))
        return false;
    const Unk_PathWaypoints* pPath = (const Unk_PathWaypoints*)(pNav + 0x440);
    if (GetWaypointCount(pPath) < 2)
        return false;
    Unk_Vec4 target = params.field_10;
    bool nearLast = false;
    if (pNav[0x3d0] & 0x40) {
        Unk_Vec4 last = GetWaypoint(pPath, GetWaypointCount(pPath) - 1);
        nearLast = pSelf->sub_011f670(&last, &target);
    }
    bool nearPoint = false;
    if (pNav[0x3d0] & 2) {
        Unk_Vec4 p = *(const Unk_Vec4*)(pNav + 0x410);
        nearPoint = pSelf->sub_011f670(&p, &target);
    }
    return nearLast | nearPoint;
}

// @func 0x00128030
// Search the path for interactables (sub_011fbb0, at most 8, into +0x120 or a local list; only
// with parameter +0x70): bit 1 = found; with a candidate, take the first one's action pack
// (+0x130), latch parameter bit +0x71.0 into bit 4 and go to CornerCheckMove.
void BehaviorInteractWithEnvMove::FindNextInteractable::sub_0128030()
{
    BehaviorInteractWithEnvMove* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    U8* pNav = Unk_NpcNav600(pNpc);
    Unk_EnvMoveCandidates local;
    Unk_EnvMoveCandidates* pList = pSelf->field_120 ? (Unk_EnvMoveCandidates*)(void*)pSelf->field_120 : &local;
    GetContextProcess();   // result unused [V 0x1280fb]
    bool found = EnvMoveParams(pSelf).field_70
                     ? sub_011fbb0(pNpc, (const Unk_PathWaypoints*)(pNav + 0x440), pList, &pList->m_count, 8,
                                   pSelf->field_128, 0, 0)
                     : false;
    pSelf->field_168_1 = found;
    if (found && pList->m_count > 0) {
        pSelf->field_130 = Unk_ApHandle(Unk_ApOf(&pList->m_entries[0].m_hAp)).m_value;
        pSelf->field_168_4 = EnvMoveParams(pSelf).field_71_0;
        pSelf->m_fsm.SetupNextState(&g_1577fe0, NULL, 0);
    }
}

Unk_FsmStateDesc g_1577f20;
Unk_FsmStateDesc g_1577f38;
Unk_FsmStateDesc g_1577fe0;
Unk_FsmStateDesc g_1577ff8;
Unk_FsmStateDesc g_1578010;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorCornerCheck", true);
    sub_0beb8e0(&g_1577e90, (void*)"BehaviorCornerCheck", id, (Unk_TypeCreateFn)BehaviorCornerCheck::TypeFactory, 0x1d0,
                StringToStringId("Behavior", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1577e90, g_1520448);
    sub_00e9700(&g_1577f38, BehaviorCornerCheck::MovingToCorner::StateFactory, "MovingToCorner", 3);
    sub_00e9700(&g_1577f20, BehaviorCornerCheck::CheckCorner::StateFactory, "CheckCorner", 3);
    id = StringToStringId("BehaviorInteractWithEnvMove", true);
    sub_0beb8e0(&g_1577f50, (void*)"BehaviorInteractWithEnvMove", id,
                (Unk_TypeCreateFn)BehaviorInteractWithEnvMove::TypeFactory, 0x180, StringToStringId("BehaviorFsm", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1577f50, g_1520448);
    sub_00e9700(&g_1577fe0, BehaviorInteractWithEnvMove::CornerCheckMove::StateFactory, "CornerCheckMove", 3);
    sub_00e9700(&g_1577ff8, BehaviorInteractWithEnvMove::IdlePerformance::StateFactory, "IdlePerformance", 3);
    sub_00e9700(&g_1578010, BehaviorInteractWithEnvMove::FindNextInteractable::StateFactory, "FindNextInteractable",
                3);
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x001281e0 sym=_GLOBAL__sub_I_behavior_interact_env_move.cpp
// Static initialiser: g_1577e80, the two type records (parents "Behavior" and "BehaviorFsm") and
// the five state records (priority 3).
struct Unk_Init154 { Unk_Init154() { RegisterTypes(); } } s_init154;
}  // namespace
