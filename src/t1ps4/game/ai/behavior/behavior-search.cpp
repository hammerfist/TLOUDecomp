// t1ps4/src/game/ai/behavior/behavior-search.cpp (TU 144, 0x115500..0x1170d7, 55 functions; all
// reconstructed here).  Reconstruction by o55-gbeh-6.  Path from the assert file string in
// GenerateTargetParams ('DistSqr(params.m_regroupCenter, kOrigin) > 0.01f'); class and state names
// from the type record "BehaviorSearch" (parent "BehaviorFsm") and the state records
// "WaitForToken", "GenerateGraph", "PathPlanning", "PrepareMove", "SearchMove", "SolveTrafficJam".
//
// BehaviorSearch (vtable 0x14824b8, 0x1b0 bytes, type id 0xb64f0905; declared in
// unk/behavior-params.h): the NPC searches with its search path planner (knowledge +0x120,
// search-path-planner.cpp).  WaitForToken waits for the planner token (sub_0225bb0) and registers
// the NPC; GenerateGraph builds the search graph of the parameter region when asked
// (sub_0225d30 / params bit 0); PathPlanning requests the search points for target parameters
// built by GenerateTargetParams and waits for the best post; PrepareMove may stop the NPC for 450
// frames (turn towards the path); SearchMove moves to the best post (BehaviorMoveTo or
// BehaviorInteractWithEnvMove child) and completes there; SolveTrafficJam runs a
// BehaviorSolveTrafficJam child against a blocking NPC found by the search coordinator.
//
// Every state's enter/exit sets/clears a bit of +0x160.  Start and stop write the NPC's search
// knowledge (+0xf40 -> +0x118) and two NPC fields (+0xcd5 bit 5, +0x12e0 = 2.0 / 4.0; roles
// UNRESOLVED).
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"       // BoundFrame, Locator, UnkQ_InvRotate
#include "unk/game-object.h"       // NdLocatableObject
#include "unk/nav.h"               // NavPolyHandle, sub_08991d0, Unk_PathWaypoints, Unk_NavControl
#include "unk/ndlib-util.h"        // Unk_TypeRecord
#include "unk/ai-controller.h"     // Unk_NavCharacter, sub_08729f0, sub_0869260, g_167b288, g_167b300
#include "unk/ai-coordinator.h"    // Unk_SearchCoordGroup, sub_01f5110, sub_01f5050, sub_01db9a0
#include "unk/game-ai.h"           // search knowledge / path planner, Unk_LookAimMode_1494ef8
#include "unk/behavior.h"
#include "unk/behavior-params.h"   // BehaviorSearch, BehaviorMoveTo, BehaviorSolveTrafficJam

#define BEHAVIOR_SEARCH_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-search.cpp"
#define PATH_WAYPOINTS_H_FILE "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorSearchTypeId = 0xb64f0905;

static inline I32 Unk_ContextFrame() { return GetContextProcess()->field_b0->m_frame; }
static inline Unk_AiFrame Unk_ContextAiFrame()
{
    Unk_AiFrame f;
    f.m_value = Unk_ContextFrame();
    return f;
}
static inline NdLocatableObject* Unk_NpcLocatable(Unk_Npc* pNpc) { return (NdLocatableObject*)(void*)pNpc; }
static inline Unk_SearchKnowledge* Unk_SearchKnowledgeOf(Unk_Npc* pNpc)
{
    return Unk_NpcSearchKnowledge(Unk_NpcAsCharacter(pNpc));
}
static inline Unk_SearchPathPlanner* Unk_PlannerOf(Unk_Npc* pNpc)
{
    return Unk_NpcSearchPathPlanner(Unk_NpcAsCharacter(pNpc));
}
static inline Unk_NavCharacter* Unk_NpcNav(Unk_Npc* pNpc) { return (Unk_NavCharacter*)(void*)pNpc; }

// NPC fields (npc.cpp layout, TU 105); roles UNRESOLVED. [V 0x115864, 0x11586c]
static inline U8&    Unk_NpcByteCd5(Unk_Npc* pNpc) { return *((U8*)pNpc + 0xcd5); }
static inline float& Unk_NpcFloat12e0(Unk_Npc* pNpc) { return *(float*)((U8*)pNpc + 0x12e0); }
// The NPC's +0x600 object (nav state machine [I]): +0x10 its current state, whose +0x10 is
// compared with g_167b288 / g_167b300; +0x2dc an action-pack handle. [V]
static inline U8* Unk_NpcNav600(Unk_Npc* pNpc) { return *(U8**)((U8*)pNpc + 0x600); }
static inline const U8* Unk_Nav600State(const U8* pNav) { return *(U8* const*)(pNav + 0x10); }
static inline const void* Unk_StateRecord(const U8* pState) { return *(void* const*)(pState + 0x10); }

// Planner members (search-path-planner.cpp). [V]
static inline I32&  Unk_PlannerState1324(Unk_SearchPathPlanner* p) { return *(I32*)((U8*)p + 0x1324); }
static inline U8&   Unk_PlannerByte1740(Unk_SearchPathPlanner* p) { return *((U8*)p + 0x1740); }
static inline NavPolyHandle& Unk_PlannerPoly17b0(Unk_SearchPathPlanner* p) { return *(NavPolyHandle*)((U8*)p + 0x17b0); }
static inline const NavPolyHandle* Unk_PostPolyHandle(const Unk_SearchPost* pPost)
{
    return (const NavPolyHandle*)(const void*)&pPost->m_hPoly;
}

// Handle {own handle record, unique id} of a process; {NULL, 0} for NULL.  Inlined. [V 0x115a11]
static inline Unk_ProcessHandle Unk_HandleOf(const Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = NULL;
    h.m_id = 0;
    if (p) {
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
    }
    return h;
}

// path-waypoints.h (inlined; this TU's copy names the header '../../shared/src\\gamelib/...').
static inline U32 GetWaypointCount(const Unk_PathWaypoints* self)
{
    RECON_ASSERT(self->m_count >= 0 && self->m_count <= Unk_PathWaypoints::kMaxCount,
                 "m_count >= 0 && m_count <= kMaxCount", PATH_WAYPOINTS_H_FILE, "GetWaypointCount", 0x26);
    return (self->m_count >= 0 && self->m_count <= Unk_PathWaypoints::kMaxCount) ? self->m_count : 0;
}

// World position into the parent space of a frame (bound-frame quaternion sequence).
static inline __m128 ToParentSpace(const Locator* pPs, __m128 posWs)
{
    return UnkQ_InvRotate(pPs->m_rot.m, _mm_sub_ps(posWs, pPs->m_pos.m));
}

// Local z axis of a rotation quaternion (x, y, z, w), as the image builds it (same sequence as
// npc-action-pack-util.cpp's helper).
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

static inline float HSum3f(__m128 m) { return _mm_cvtss_f32(UnkV_HSum3(m)); }

// DistSqr (assert text) of two points: x, y, z of (b - a) squared.
static inline float DistSqr(const Unk_Vec4& a, const Unk_Vec4& b)
{
    __m128 d = _mm_sub_ps(b.m, a.m);
    return _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(d, d)));   // Q14: swapped-pair add order
}

class BehaviorSearch::WaitForToken : public Unk_BehaviorFsmState
{
public:
    WaitForToken(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~WaitForToken();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    BehaviorSearch* Self() const { return (BehaviorSearch*)m_pSelf; }
};

class BehaviorSearch::GenerateGraph : public Unk_BehaviorFsmState
{
public:
    GenerateGraph(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~GenerateGraph();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    BehaviorSearch* Self() const { return (BehaviorSearch*)m_pSelf; }
};

class BehaviorSearch::PathPlanning : public Unk_BehaviorFsmState
{
public:
    PathPlanning(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~PathPlanning();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    void GenerateTargetParams(Unk_SearchTargetParams* pParams);
    BehaviorSearch* Self() const { return (BehaviorSearch*)m_pSelf; }
};

class BehaviorSearch::PrepareMove : public Unk_BehaviorFsmState
{
public:
    PrepareMove(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~PrepareMove();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    BehaviorSearch* Self() const { return (BehaviorSearch*)m_pSelf; }
};

class BehaviorSearch::SearchMove : public Unk_BehaviorFsmState
{
public:
    SearchMove(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~SearchMove();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    BehaviorSearch* Self() const { return (BehaviorSearch*)m_pSelf; }
};

class BehaviorSearch::SolveTrafficJam : public Unk_BehaviorFsmState
{
public:
    SolveTrafficJam(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
    virtual ~SolveTrafficJam();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool vf_30();
    static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
    BehaviorSearch* Self() const { return (BehaviorSearch*)m_pSelf; }
};

extern Unk_TypeRecord   g_1577448;   // BehaviorSearch type record
extern Unk_FsmStateDesc g_15774d8;   // "WaitForToken"
extern Unk_FsmStateDesc g_15774f0;   // "GenerateGraph"
extern Unk_FsmStateDesc g_1577508;   // "PathPlanning"
extern Unk_FsmStateDesc g_1577520;   // "PrepareMove"
extern Unk_FsmStateDesc g_1577538;   // "SearchMove"
extern Unk_FsmStateDesc g_1577550;   // "SolveTrafficJam"

// @func 0x00115500 sym=_ZN14BehaviorSearch6ParamsC2Ev
// 9 callers (search skills and BehaviorSearchClearGraph).  The look/aim mode 0x1494ef8 is assigned
// through a value-initialised temporary.
BehaviorSearch::Params::Params()
    : m_typeId(kBehaviorSearchTypeId), field_04_0(0), field_04_1(0), field_04_2(0), field_04_3(0),
      field_04_4(1), field_04_5(0), field_04_6(1), field_04_7(0), field_08(0), field_54(0),
      field_58(0xffffffff), field_60(_mm_setzero_ps()), field_70(-1.0f)
{
    m_lookAim = Unk_LookAimMode_1494ef8();
    field_50 = 0x3d3afcac;
}

// @func 0x001155a0 sym=_ZN14BehaviorSearch11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorSearch::$TypeFactory).
void* BehaviorSearch::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x1b0);
    new (pMem) BehaviorSearch(pParams);
    return pMem;
}

// @func 0x001155e0 sym=_ZN14BehaviorSearchC2EPKv
BehaviorSearch::BehaviorSearch(const void* pRawParams) : BehaviorFsm(kBehaviorSearchTypeId)
{
    m_inWaitForToken = 0;
    m_inPathPlanning = 0;
    m_inPrepareMove = 0;
    m_inSearchMove = 0;
    m_inSolveTrafficJam = 0;
    field_160_6 = 0;
    field_16c = 0;
    field_170 = 0;
    m_hJam.m_pRec = NULL;
    m_hJam.m_id = 0;
    field_1a0 = 0;
    m_params = *BehaviorPunRequired<Params>(pRawParams, m_typeId);
}

// @func 0x00115840
// Start: base start; clear the state bits; NPC +0xcd5 bit 5 and +0x12e0 = 2.0; the parameter
// look/aim mode (priority 1); mark the search knowledge (bit 1 set, bit 11 cleared); remember the
// NPC position and the frame; WaitForToken.
void BehaviorSearch::vf_50(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_50(pNpc);
    m_inWaitForToken = 0;
    m_inPathPlanning = 0;
    m_inPrepareMove = 0;
    m_inSearchMove = 0;
    m_inSolveTrafficJam = 0;
    field_160_6 = 0;
    Unk_NpcByteCd5(pNpc) |= 0x20;
    Unk_NpcFloat12e0(pNpc) = 2.0f;
    sub_00ac0f0(Unk_NpcAsCharacter(pNpc), "", 0, "", m_params.m_lookAim.Get(), 1, -1.0f);
    field_164 = 0.0f;
    field_168 = 0;
    Unk_SearchKnowledge* pSk = Unk_SearchKnowledgeOf(pNpc);
    pSk->field_04_11 = 0;
    pSk->field_04_1 = 1;
    field_190 = Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs().m_pos;
    field_1a0 = Unk_ContextFrame();
    m_hJam.m_pRec = NULL;
    m_hJam.m_id = 0;
    m_fsm.SetupNextState(&g_15774d8, NULL, 0);
}

// @func 0x00115950
// No callers (inlined elsewhere).
bool BehaviorSearch::GoWaitForToken()
{
    return m_fsm.SetupNextState(&g_15774d8, NULL, 0);
}

// @func 0x00115970
// Stop: base stop; restore the search knowledge (bits 1 and 11 cleared, the start position and
// frame, the current position and frame); NPC +0xcd5 bit 5 cleared, +0x12e0 = 4.0; release the
// planner token; sub_0115a50; sub_0223970 on the planner.
void BehaviorSearch::vf_58(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_58(pNpc);
    Unk_SearchKnowledge* pSk = Unk_SearchKnowledgeOf(pNpc);
    pSk->field_04_1 = 0;
    pSk->field_04_11 = 0;
    pSk->field_10 = field_190;
    pSk->field_20 = field_1a0;
    pSk->field_30 = Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs().m_pos;
    pSk->field_40 = Unk_ContextFrame();
    Unk_NpcByteCd5(pNpc) &= ~0x20;
    Unk_NpcFloat12e0(pNpc) = 4.0f;
    Unk_SearchPathPlanner* pPlanner = Unk_PlannerOf(pNpc);
    sub_0225d10(Unk_HandleOf(Unk_NpcAsProcess(pNpc)));
    sub_0115a50(pNpc);
    sub_0223970(pPlanner);
}

// @func 0x00115a50
// With a planner and a search group: when the planner state (+0x1324) is 2 and there is a best
// post, tell the group about the post's region (unless its graph id is invalid) and the planner
// about the post's poly.  Without a group: only the planner, when there is a best post.  The
// object pointer is not used (the caller leaves rdi undefined).
void BehaviorSearch::sub_0115a50(Unk_Npc* pNpc)
{
    Unk_SearchPathPlanner* pPlanner = Unk_PlannerOf(pNpc);
    Unk_SearchCoordGroup* pGroup;
    if (pPlanner && (pGroup = Unk_NpcSearchCoordGroup(pNpc)) != NULL) {
        if (Unk_PlannerState1324(pPlanner) == 2 && sub_0220ad0(pPlanner)) {
            Unk_SearchPost* pPost = GetBestSearchPost(pPlanner);
            const Unk_NavPoly* pPoly = sub_08991d0(Unk_PostPolyHandle(pPost));
            if (pPost->field_44.m_graphId != g_151a1c8)
                sub_01f5110(pGroup, &pPost->field_44, Unk_ContextAiFrame());
            if (pPoly)
                sub_0226ab0(pPlanner, pPoly, Unk_ContextAiFrame());
        }
    } else if (pPlanner && sub_0220ad0(pPlanner)) {
        Unk_SearchPost* pPost = GetBestSearchPost(pPlanner);
        const Unk_NavPoly* pPoly = sub_08991d0(Unk_PostPolyHandle(pPost));
        if (pPoly)
            sub_0226ab0(pPlanner, pPoly, Unk_ContextAiFrame());
    }
}

// @func 0x00115b70
// Update: apply a pending state switch, update the current state, then sub_0115bb0.
void BehaviorSearch::vf_60(Unk_Npc* pNpc)
{
    m_fsm.sub_0c02960();
    if (Unk_BehaviorFsmState* pState = (Unk_BehaviorFsmState*)(void*)m_fsm.m_pState)
        pState->vf_30();
    sub_0115bb0(pNpc);
}

// @func 0x00115bb0
// The poly of the NPC's nav control (+8): to the search group when there are a planner and a
// group, else to the planner.  The object pointer is not used (the caller leaves rdi undefined).
void BehaviorSearch::sub_0115bb0(Unk_Npc* pNpc)
{
    Unk_SearchPathPlanner* pPlanner = Unk_PlannerOf(pNpc);
    Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc);
    const Unk_NavPoly* pPoly =
        sub_08991d0((const NavPolyHandle*)(const void*)&sub_08681a0(Unk_NpcAsCharacter(pNpc))->m_hPoly);
    if (pPoly == NULL)
        return;
    if (pPlanner && pGroup)
        sub_01f5050(pGroup, pPoly, Unk_ContextAiFrame());
    else if (pPlanner)
        sub_0226ab0(pPlanner, pPoly, Unk_ContextAiFrame());
}

// @func 0x00115c50
// In SearchMove with a BehaviorInteractWithEnvMove child (type id test; the child is not tested
// for NULL): that child's sub_011f6d0.  Else false.
bool BehaviorSearch::sub_0115c50(Unk_Npc* pNpc, float f)
{
    if (!m_inSearchMove)
        return false;
    Behavior* pChild = m_pChildBehavior;
    if (pChild->m_typeId != 0xab5d9505)
        return false;
    return ((BehaviorInteractWithEnvMove*)pChild)->sub_011f6d0(pNpc, f);
}

// @func 0x00115c80 sym=_ZN14BehaviorSearch12WaitForToken12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorSearch::WaitForToken::$StateFactory).  The state constructors
// assign the descriptor after the vptr store (0x115ca8).
Unk_BehaviorFsmState* BehaviorSearch::WaitForToken::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new WaitForToken(pDesc);
}

// @func 0x00115cc0 sym=_ZN14BehaviorSearch13GenerateGraph12StateFactoryEPK16Unk_FsmStateDescPv
Unk_BehaviorFsmState* BehaviorSearch::GenerateGraph::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new GenerateGraph(pDesc);
}

// @func 0x00115d00
// No callers (inlined elsewhere).
bool BehaviorSearch::GoGenerateGraph()
{
    return m_fsm.SetupNextState(&g_15774f0, NULL, 0);
}

// @func 0x00115d20 sym=_ZN14BehaviorSearch12PathPlanning12StateFactoryEPK16Unk_FsmStateDescPv
Unk_BehaviorFsmState* BehaviorSearch::PathPlanning::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new PathPlanning(pDesc);
}

// @func 0x00115d60
// No callers (inlined elsewhere).
bool BehaviorSearch::GoPathPlanning()
{
    return m_fsm.SetupNextState(&g_1577508, NULL, 0);
}

// @func 0x00115d80 sym=_ZN14BehaviorSearch11PrepareMove12StateFactoryEPK16Unk_FsmStateDescPv
Unk_BehaviorFsmState* BehaviorSearch::PrepareMove::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new PrepareMove(pDesc);
}

// @func 0x00115dc0
// No callers (inlined elsewhere).
bool BehaviorSearch::GoPrepareMove()
{
    return m_fsm.SetupNextState(&g_1577520, NULL, 0);
}

// @func 0x00115de0 sym=_ZN14BehaviorSearch10SearchMove12StateFactoryEPK16Unk_FsmStateDescPv
Unk_BehaviorFsmState* BehaviorSearch::SearchMove::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new SearchMove(pDesc);
}

// @func 0x00115e20
// No callers (inlined elsewhere).
bool BehaviorSearch::GoSearchMove()
{
    return m_fsm.SetupNextState(&g_1577538, NULL, 0);
}

// @func 0x00115e40 sym=_ZN14BehaviorSearch15SolveTrafficJam12StateFactoryEPK16Unk_FsmStateDescPv
Unk_BehaviorFsmState* BehaviorSearch::SolveTrafficJam::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new SolveTrafficJam(pDesc);
}

// @func 0x00115e80
// No callers (inlined elsewhere).
bool BehaviorSearch::GoSolveTrafficJam()
{
    return m_fsm.SetupNextState(&g_1577550, NULL, 0);
}

// @func 0x00115ea0 sym=_ZN14BehaviorSearchD2Ev
// @func 0x00115ef0 sym=_ZN14BehaviorSearchD0Ev
BehaviorSearch::~BehaviorSearch()
{
}

// @func 0x00115f40 sym=_ZN14BehaviorSearch12WaitForTokenD2Ev
// @func 0x00115f50 sym=_ZN14BehaviorSearch12WaitForTokenD0Ev
BehaviorSearch::WaitForToken::~WaitForToken()
{
}

// @func 0x00115f60
void BehaviorSearch::WaitForToken::OnEnter()
{
    BehaviorSearch* pSelf = Self();
    pSelf->m_inWaitForToken = 1;
    pSelf->field_16c = Unk_ContextFrame();
}

// @func 0x00115f90
void BehaviorSearch::WaitForToken::OnExit()
{
    Self()->m_inWaitForToken = 0;
}

// @func 0x00115fa0
// Once a planner token is free: register the NPC and generate the graph.
bool BehaviorSearch::WaitForToken::vf_30()
{
    BehaviorSearch* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (sub_0225bb0()) {
        RegisterSearchPathPlannerToken(Unk_HandleOf(Unk_NpcAsProcess(pNpc)));
        pSelf->m_fsm.SetupNextState(&g_15774f0, NULL, 0);
    }
    return true;
}

// @func 0x00116000 sym=_ZN14BehaviorSearch13GenerateGraphD2Ev
// @func 0x00116010 sym=_ZN14BehaviorSearch13GenerateGraphD0Ev
BehaviorSearch::GenerateGraph::~GenerateGraph()
{
}

// @func 0x00116020
void BehaviorSearch::GenerateGraph::OnEnter()
{
    Self()->field_160_6 = 0;
}

// @func 0x00116030
void BehaviorSearch::GenerateGraph::OnExit()
{
}

// @func 0x00116040
// Generate the search graph (sub_0226070 with params bit 1) when sub_0225d30 asks for it (unless
// params bit 5) or params bit 0 forces it; failure fails the behaviour (0xe154d0c0), success sets
// +0x160 bit 6.  Then PathPlanning.
bool BehaviorSearch::GenerateGraph::vf_30()
{
    BehaviorSearch* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if ((!pSelf->m_params.field_04_5 &&
         sub_0225d30(Unk_PlannerOf(pNpc), pSelf->m_params.field_54, &pSelf->m_params.field_58)) ||
        pSelf->m_params.field_04_0) {
        if (!sub_0226070(Unk_PlannerOf(pNpc), pSelf->m_params.field_04_1)) {
            pSelf->sub_010dd90(0xe154d0c0);
            return true;
        }
        pSelf->field_160_6 = 1;
    }
    pSelf->m_fsm.SetupNextState(&g_1577508, NULL, 0);
    return true;
}

// @func 0x001160f0 sym=_ZN14BehaviorSearch12PathPlanningD2Ev
// @func 0x00116100 sym=_ZN14BehaviorSearch12PathPlanningD0Ev
BehaviorSearch::PathPlanning::~PathPlanning()
{
}

// @func 0x00116110
// Enter: request the search points for the target parameters.
void BehaviorSearch::PathPlanning::OnEnter()
{
    BehaviorSearch* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    pSelf->m_inPathPlanning = 1;
    Unk_SearchTargetParams params;
    GenerateTargetParams(&params);
    RequestLockedSearchPoints(Unk_PlannerOf(pNpc), &pSelf->m_params.field_80, &params);
}

// @func 0x001161b0
// Exit: clear the planner's +0x1740 byte and release the token.
void BehaviorSearch::PathPlanning::OnExit()
{
    Self()->m_inPathPlanning = 0;
    Unk_Npc* pNpc = Self()->m_pNpc;
    Unk_PlannerByte1740(Unk_PlannerOf(pNpc)) = 0;
    sub_0225d10(Unk_HandleOf(Unk_NpcAsProcess(pNpc)));
}

// @func 0x00116200
// Fail (0x6f80c63) when the possible spots cannot be processed; PrepareMove once a best post exists.
bool BehaviorSearch::PathPlanning::vf_30()
{
    BehaviorSearch* pSelf = Self();
    Unk_SearchPathPlanner* pPlanner = Unk_PlannerOf(pSelf->m_pNpc);
    if (!ProcessPossibleSpots(pPlanner, pSelf->m_pNpc))
        pSelf->sub_010dd90(0x6f80c63);
    else if (sub_0220ad0(pPlanner))
        pSelf->m_fsm.SetupNextState(&g_1577520, NULL, 0);
    return true;
}

// @func 0x00116270 sym=_ZN14BehaviorSearch12PathPlanning20GenerateTargetParamsEP22Unk_SearchTargetParams
// [N assert function 'GenerateTargetParams'].  Mode 1 when the request's +0x30 count is positive;
// regroup (mode 2) with params bit 3; the generated graph (bit 0); else the parameter region and
// graph.  Always the parameter +0x50 value and the NPC's world locator.
void BehaviorSearch::PathPlanning::GenerateTargetParams(Unk_SearchTargetParams* pParams)
{
    BehaviorSearch* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_SearchTargetParams& params = *pParams;
    if (pSelf->m_params.field_80.field_30 > 0) {
        params.m_b0 = 0;
        params.m_b1 = 0;
        params.m_mode = 1;
        params.field_04 = 0;
        params.field_08 = g_151a1c8;
    } else if (pSelf->m_params.field_04_3) {
        params.m_b1 = 0;
        params.m_mode = 2;
        params.field_04 = 0;
        params.m_regroupCenter = pSelf->m_params.field_60;
        params.m_regroupRadius = pSelf->m_params.field_70;
        params.field_08 = pSelf->m_params.field_58;
        const Unk_Vec4 kOrigin(_mm_setzero_ps());
        RECON_ASSERT(DistSqr(params.m_regroupCenter, kOrigin) > 0.01f,
                     "DistSqr(params.m_regroupCenter, kOrigin) > 0.01f", BEHAVIOR_SEARCH_FILE,
                     "GenerateTargetParams", 0x166);
        RECON_ASSERT(params.m_regroupRadius > 0.f, "params.m_regroupRadius > 0.f", BEHAVIOR_SEARCH_FILE,
                     "GenerateTargetParams", 0x167);
    } else if (pSelf->field_160_6) {
        params.m_b0 = 1;
        params.m_b1 = 0;
        params.m_mode = 0;
        params.field_04 = 0;
        params.field_08 = g_151a1c8;
    } else {
        params.m_b0 = 0;
        params.m_mode = 0;
        params.m_b1 = pSelf->m_params.field_04_2;
        params.field_04 = pSelf->m_params.field_54;
        params.field_08 = pSelf->m_params.field_58;
    }
    params.field_0c = pSelf->m_params.field_50;
    Locator loc = Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs();
    params.field_10 = loc.m_pos;
    params.field_20 = loc.m_rot;
}

// @func 0x00116420 sym=_ZN14BehaviorSearch11PrepareMoveD2Ev
// @func 0x00116430 sym=_ZN14BehaviorSearch11PrepareMoveD0Ev
BehaviorSearch::PrepareMove::~PrepareMove()
{
}

// @func 0x00116440
// Enter: no wait (+0x170 = 0xc0000000).  Unless sub_08729f0 holds, or the path's first segment
// points more than ~75 degrees away from the NPC's facing (dot < 0.25) while the nav state record
// is g_167b288, nothing more.  Otherwise (and unless params bit 7) wait 450 frames, sub_0869fc0
// (-1) and record (1, now) in the search knowledge.  The +0x610 object's slot 0x38 is called and
// its result ignored.
void BehaviorSearch::PrepareMove::OnEnter()
{
    BehaviorSearch* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    pSelf->m_inPrepareMove = 1;
    pSelf->field_170 = (I32)0xc0000000;
    U8* pNav = Unk_NpcNav600(pNpc);
    const Unk_PathWaypoints* pPath = GetBestSearchPostWaypointPath(Unk_PlannerOf(pNpc));
    void* pCtrls = *(void**)((U8*)pNpc + 0x610);   // npc +0x610 [V]
    typedef void (*FnSlot38)(void*);
    Unk_VirtualSlot<FnSlot38>(pCtrls, 0x38)(pCtrls);
    bool b = true;
    if (GetWaypointCount(pPath) >= 2) {
        Locator loc = Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs();
        __m128 fwd = QuatZAxis(loc.m_rot.m);
        __m128 d = _mm_sub_ps(pPath->m_points[1].m, pPath->m_points[0].m);
        __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setzero_ps());
        if (0.25f > HSum3f(_mm_mul_ps(dir, fwd))) {
            if (const U8* pState = Unk_Nav600State(pNav))
                b = Unk_StateRecord(pState) != g_167b288;
        }
    }
    if (!sub_08729f0(Unk_NpcNav(pNpc)) && b)
        return;
    if (pSelf->m_params.field_04_7)
        return;
    pSelf->field_170 = Unk_ContextFrame() + 450;
    sub_0869fc0(Unk_NpcAsCharacter(pNpc), -1.0f);
    sub_0229e70(Unk_SearchKnowledgeOf(pNpc), 1, Unk_ContextAiFrame());
}

// @func 0x001166a0
void BehaviorSearch::PrepareMove::OnExit()
{
    Self()->m_inPrepareMove = 0;
}

// @func 0x001166b0
// SearchMove, unless the nav state record is g_167b300 or the wait (+0x170) is not over.
bool BehaviorSearch::PrepareMove::vf_30()
{
    BehaviorSearch* pSelf = Self();
    const U8* pState = Unk_Nav600State(Unk_NpcNav600(pSelf->m_pNpc));
    if (pState && Unk_StateRecord(pState) == g_167b300)
        return true;
    if (pSelf->field_170 > 0 && Unk_ContextFrame() < pSelf->field_170)
        return true;
    pSelf->m_fsm.SetupNextState(&g_1577538, NULL, 0);
    return true;
}

// @func 0x00116720 sym=_ZN14BehaviorSearch10SearchMoveD2Ev
// @func 0x00116730 sym=_ZN14BehaviorSearch10SearchMoveD0Ev
BehaviorSearch::SearchMove::~SearchMove()
{
}

// Inlined into SearchMove::OnEnter (it re-reads the owner and the NPC): move to the post with
// BehaviorInteractWithEnvMove (params bit 4) or with BehaviorMoveTo and the parameter look/aim
// mode, which is then replaced by the 0x1494ef8 mode (as compiled).  INFERRED helper.
static inline void Unk_SearchMoveToPost(BehaviorSearch::SearchMove* pState, const Unk_SearchPost* pPost,
                                        bool useInteract)
{
    BehaviorSearch* pOwner = pState->Self();
    Unk_Npc* pNpc = pOwner->m_pNpc;
    if (useInteract) {
        BehaviorInteractWithEnvMove::Params params;
        params.field_20 = pOwner->m_params.field_08;
        params.field_10 = ToParentSpace(Unk_NpcLocatable(pNpc)->m_boundFrame.GetParentSpace(), pPost->m_pos.m);
        params.m_lookAim = pOwner->m_params.m_lookAim;
        params.field_71_1 = 1;
        pOwner->sub_010df00(pNpc);
        pOwner->ChangeChildBehavior(pNpc, new BehaviorInteractWithEnvMove(&params));
    } else {
        BehaviorMoveTo::Params params(0);
        params.m_lookAim = pOwner->m_params.m_lookAim;
        params.m_pos = ToParentSpace(Unk_NpcLocatable(pNpc)->m_boundFrame.GetParentSpace(), pPost->m_pos.m);
        params.field_94 = 0;
        params.field_4c = 0;
        params.field_9c = 2.0f;
        params.field_48 = -1.0f;
        params.field_44 = -1.0f;
        params.m_lookAim = Unk_LookAimMode_1494ef8();
        pOwner->sub_010df00(pNpc);
        pOwner->ChangeChildBehavior(pNpc, new BehaviorMoveTo(&params));
    }
}

// @func 0x00116740
// Enter: release the planner token; move to the best post.  When the post has no radius test,
// sub_009f880 holds or the path is at most 20 m long (or too short to measure), and params bit 5
// is clear: Unk_SearchMoveToPost.  Otherwise a BehaviorMoveTo with move mode 1.
void BehaviorSearch::SearchMove::OnEnter()
{
    BehaviorSearch* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    pSelf->m_inSearchMove = 1;
    sub_0225d10(Unk_HandleOf(Unk_NpcAsProcess(pNpc)));
    Unk_SearchPathPlanner* pPlanner = Unk_PlannerOf(pNpc);
    const Unk_SearchPost* pPost = GetBestSearchPost(pPlanner);
    const Unk_PathWaypoints* pPath = GetBestSearchPostWaypointPath(pPlanner);
    bool flag = sub_009f880(Unk_NpcAsCharacter(pNpc));
    bool shortPath = true;
    if (!flag && GetWaypointCount(pPath) >= 2)
        shortPath = !(pPath->sub_08975f0() > 20.0f);
    if (!pPost->field_3c && (flag || shortPath) && !pSelf->m_params.field_04_5) {
        Unk_SearchMoveToPost(this, pPost, pSelf->m_params.field_04_4);
        return;
    }
    BehaviorMoveTo::Params params(0);
    params.m_pos = ToParentSpace(Unk_NpcLocatable(pNpc)->m_boundFrame.GetParentSpace(), pPost->m_pos.m);
    params.field_94 = 0;
    params.field_4c = 1;
    params.field_9c = 2.0f;
    params.field_48 = -1.0f;
    params.field_44 = -1.0f;
    params.m_lookAim = Unk_LookAimMode_1494ef8();
    pSelf->sub_010df00(pNpc);
    pSelf->ChangeChildBehavior(pNpc, new BehaviorMoveTo(&params));
}

// @func 0x00116be0
void BehaviorSearch::SearchMove::OnExit()
{
    Self()->m_inSearchMove = 0;
}

// @func 0x00116bf0
// With a child: a failed child fails the behaviour with its reason (first storing the best
// post's poly in the planner +0x17b0 when the request count is 0); a completed child clears
// +0x17b0 and completes.  Then, inside the best post's radius, complete.  With params bit 6 the
// traffic-jam timer runs: past 0.2 s a blocking NPC from the search group starts SolveTrafficJam,
// else the timer restarts.  Last, a newly found action pack of the nav handle (+0x600)+0x2dc goes
// to the search knowledge (sub_022a6a0) and knowledge bit 11 follows sub_0869260.
bool BehaviorSearch::SearchMove::vf_30()
{
    BehaviorSearch* pSelf = Self();
    Behavior* pChild = pSelf->m_pChildBehavior;
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (pChild) {
        Unk_SearchPathPlanner* pPlanner = Unk_PlannerOf(pNpc);
        if (pChild->m_status == kStatusCompleted) {
            Unk_PlannerPoly17b0(pPlanner) = NavPolyHandle(NULL);
            pSelf->sub_010dae0();
        } else if (pChild->m_status == kStatusFailed) {
            if (pSelf->m_params.field_80.field_30 == 0) {
                const NavPolyHandle* pHandle = Unk_PostPolyHandle(GetBestSearchPost(pPlanner));
                if (sub_08991d0(pHandle))
                    Unk_PlannerPoly17b0(pPlanner) = NavPolyHandle(sub_08991d0(pHandle));
            }
            pSelf->sub_010dd90(pChild->field_0c);
        }
        pPlanner = Unk_PlannerOf(pNpc);
        if (pPlanner && sub_0220ad0(pPlanner)) {
            const Unk_SearchPost* pPost = GetBestSearchPost(pPlanner);
            if (pPost->field_3c && pPost->field_40 > 0.0f) {
                __m128 d = _mm_sub_ps(Unk_NpcLocatable(pNpc)->m_boundFrame.GetLocatorWs().m_pos.m, pPost->m_pos.m);
                if (pPost->field_40 * pPost->field_40 > HSum3f(_mm_mul_ps(d, d)))
                    pSelf->sub_010dae0();
            }
        }
    }
    if (pSelf->m_params.field_04_6) {
        BehaviorSearch* pOwner = Self();
        pOwner->field_164 = GetProcessDeltaTime() + pOwner->field_164;
        if (pOwner->field_164 > 0.2f) {
            Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc);
            Process* pJam;
            if (pGroup && (pJam = sub_01db9a0(pGroup, Unk_NpcAsCharacter(pNpc))) != NULL) {
                pSelf->m_hJam.m_pRec = pJam->m_pHandle;
                pSelf->m_hJam.m_id = pJam->field_8c;
                pSelf->m_fsm.SetupNextState(&g_1577550, NULL, 0);
                return true;
            }
            pOwner->field_164 = 0.0f;
        }
    }
    Unk_SearchKnowledge* pSk = Unk_SearchKnowledgeOf(pNpc);
    U8* pNav = Unk_NpcNav600(pNpc);
    if (pNav && !pSk->field_04_11 && sub_0869260(Unk_NpcNav(pNpc))) {
        if (Unk_ActionPack* pAp = (Unk_ActionPack*)sub_0898540(pNav + 0x2dc))
            sub_022a6a0(pSk, Unk_NpcAsCharacter(pNpc), pAp);
    }
    pSk->field_04_11 = sub_0869260(Unk_NpcNav(pNpc));
    return true;
}

// @func 0x00116e60 sym=_ZN14BehaviorSearch15SolveTrafficJamD2Ev
// @func 0x00116e70 sym=_ZN14BehaviorSearch15SolveTrafficJamD0Ev
BehaviorSearch::SolveTrafficJam::~SolveTrafficJam()
{
}

// @func 0x00116e80
// Enter: replace the child with a BehaviorSolveTrafficJam against m_hJam (parameter look/aim mode).
void BehaviorSearch::SolveTrafficJam::OnEnter()
{
    BehaviorSearch* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    pSelf->m_inSolveTrafficJam = 1;
    BehaviorSolveTrafficJam::Params params;
    params.m_hObj.m_id = pSelf->m_hJam.m_id;
    params.m_hObj.m_pRec = pSelf->m_hJam.m_pRec;
    params.m_lookAim = pSelf->m_params.m_lookAim;
    pSelf->sub_010df00(pNpc);
    pSelf->ChangeChildBehavior(pNpc, new BehaviorSolveTrafficJam(&params));
}

// @func 0x00116f30
void BehaviorSearch::SolveTrafficJam::OnExit()
{
    Self()->m_inSolveTrafficJam = 0;
}

// @func 0x00116f40
// Back to SearchMove once the child has failed or completed.
bool BehaviorSearch::SolveTrafficJam::vf_30()
{
    BehaviorSearch* pSelf = Self();
    Behavior* pChild = pSelf->m_pChildBehavior;
    // Q14: the child's status read into a local (0 without a child) keeps the 32-bit
    // 'and 2; or 1; cmp 3' test of 0x116f4d; the direct test folds to a byte bit test.
    U32 status = pChild ? pChild->m_status : 0;
    if (status == kStatusFailed || status == kStatusCompleted)
        pSelf->m_fsm.SetupNextState(&g_1577538, NULL, 0);
    return true;
}

// Static data (0x1577438): the same four integers as in other AI TUs (a header-level object,
// INFERRED); no readers here.
static Unk_StaticWord g_1577438(0);
static Unk_StaticWord g_157743c(150);
static Unk_StaticWord g_1577440(300);
static Unk_StaticWord g_1577444(300);

Unk_FsmStateDesc g_15774d8;
Unk_FsmStateDesc g_15774f0;
Unk_FsmStateDesc g_1577508;
Unk_FsmStateDesc g_1577520;
Unk_FsmStateDesc g_1577538;
Unk_FsmStateDesc g_1577550;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorSearch", true);
    sub_0beb8e0(&g_1577448, (void*)"BehaviorSearch", id, (Unk_TypeCreateFn)BehaviorSearch::TypeFactory, 0x1b0,
                StringToStringId("BehaviorFsm", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1577448, g_1520448);
    sub_00e9700(&g_15774d8, BehaviorSearch::WaitForToken::StateFactory, "WaitForToken", 3);
    sub_00e9700(&g_15774f0, BehaviorSearch::GenerateGraph::StateFactory, "GenerateGraph", 3);
    sub_00e9700(&g_1577508, BehaviorSearch::PathPlanning::StateFactory, "PathPlanning", 3);
    sub_00e9700(&g_1577520, BehaviorSearch::PrepareMove::StateFactory, "PrepareMove", 3);
    sub_00e9700(&g_1577538, BehaviorSearch::SearchMove::StateFactory, "SearchMove", 3);
    sub_00e9700(&g_1577550, BehaviorSearch::SolveTrafficJam::StateFactory, "SolveTrafficJam", 3);
}

// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x00116f80 sym=_GLOBAL__sub_I_behavior_search.cpp
// Static initialiser: the four integers, the type record (parent "BehaviorFsm") and the six state
// records (priority 3).
struct Unk_Init144 { Unk_Init144() { RegisterTypes(); } } s_init144;
}  // namespace

// Layout checks against the offsets the code uses.
static_assert(offsetof(BehaviorSearch, m_params) == 0xa0, "BehaviorSearch::m_params");
static_assert(offsetof(BehaviorSearch, field_164) == 0x164, "BehaviorSearch::field_164");
static_assert(offsetof(BehaviorSearch, m_hJam) == 0x178, "BehaviorSearch::m_hJam");
static_assert(offsetof(BehaviorSearch, field_1a0) == 0x1a0 && sizeof(BehaviorSearch) == 0x1b0, "BehaviorSearch size");
static_assert(offsetof(BehaviorSearch::Params, field_80) == 0x80 && sizeof(BehaviorSearch::Params) == 0xc0, "Params");
static_assert(offsetof(BehaviorInteractWithEnvMove::Params, m_lookAim) == 0x30, "InteractWithEnvMove::Params");
static_assert(offsetof(BehaviorInteractWithEnvMove::Params, field_70) == 0x70, "InteractWithEnvMove::Params");
static_assert(offsetof(BehaviorSolveTrafficJam::Params, m_lookAim) == 0x10, "SolveTrafficJam::Params");
static_assert(offsetof(BehaviorSolveTrafficJam::Params, m_hObj) == 0x50, "SolveTrafficJam::Params");
static_assert(sizeof(BehaviorSolveTrafficJam) == 0x150, "BehaviorSolveTrafficJam size");
static_assert(offsetof(Unk_SearchTargetParams, m_regroupRadius) == 0x40, "Unk_SearchTargetParams");
static_assert(offsetof(Unk_SearchPost, field_44) == 0x44, "Unk_SearchPost");
static_assert(offsetof(Unk_SearchKnowledge, field_40) == 0x40, "Unk_SearchKnowledge");
