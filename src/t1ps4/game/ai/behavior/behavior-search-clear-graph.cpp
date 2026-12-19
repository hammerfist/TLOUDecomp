// t1ps4/src/game/ai/behavior/behavior-search-clear-graph.cpp (TU 158, 0x12b480..0x12c08b,
// 27 functions; all reconstructed here).  Reconstruction by o55-gbeh-3.  Path from the assert file
// string in Start ('m_params.m_searchRegionNameId != INVALID_STRING_ID') and PrepareAndDoMove;
// class and state names from the type record "BehaviorSearchClearGraph" (parent "BehaviorFsm") and
// the state records "Idle" and "SearchMove".
//
// BehaviorSearchClearGraph (vtable 0x14839f0, 0xc8 bytes, type id 0x205eab83): searches a region
// (m_searchRegionNameId) of the NPC's search coordinator group (npc +0xeb8) while that group and
// the region still belong to the parameter search graph.  Idle waits (field_bc seconds, else 60
// frames) and then SearchMove runs BehaviorSearch children (at most 10000) until the child ends;
// a search knowledge flag (0x400) completes the behaviour.
//
// The class is a file-local overlay: its other user (GoSearchSubGraph 0x2650f0, constructor and
// Params) is not reconstructed; move it to unk/behavior.h when it is.
#include <stddef.h>
#include <stdint.h>

#include "unk/static-init.h"
#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"        // Unk_TypeRecord
#include "unk/ai-controller.h"     // Unk_NavCharacter, sub_08729f0
#include "unk/ai-coordinator.h"    // Unk_SearchCoordGroup, sub_01f5320
#include "unk/game-ai.h"           // Unk_SearchKnowledge, g_151a1c8, g_15761d0
#include "unk/behavior.h"
#include "unk/behavior-params.h"   // BehaviorSearch

#define BEHAVIOR_SEARCH_CLEAR_GRAPH_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/behavior/behavior-search-clear-graph.cpp"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const U32 kBehaviorSearchClearGraphTypeId = 0x205eab83;

static inline Unk_SearchKnowledge* Unk_SearchKnowledgeOf(Unk_Npc* pNpc)
{
    return Unk_NpcSearchKnowledge(Unk_NpcAsCharacter(pNpc));
}
static inline I32 Unk_ContextFrame() { return GetContextProcess()->field_b0->m_frame; }

// Region record fields (unk/ai-coordinator.h). [V]
static inline I32 Unk_SearchRegionCount74(const Unk_SearchRegion* p) { return *(const I32*)((const U8*)p + 0x74); }
static inline U32 Unk_SearchRegionGraph(const Unk_SearchRegion* p) { return *(const U32*)((const U8*)p + 0x78); }
static inline U32 Unk_SearchGroupGraph(const Unk_SearchCoordGroup* p) { return *(const U32*)((const U8*)p + 0x51e8); }

// Search-graph id equality as inlined everywhere here: both valid (not g_151a1c8) and equal.
// INFERRED helper. [V 0x12b732..0x12b74b]
static inline bool Unk_SameGraph(U32 a, U32 b)
{
    return a != g_151a1c8 && a == b && b != g_151a1c8;
}

class BehaviorSearchClearGraph : public BehaviorFsm
{
public:
    struct Params   // 0x10 bytes
    {
        Unk_BehaviorId m_typeId;            // +0x00 [V][N]
        Unk_BehaviorId m_searchRegionNameId;   // +0x04 [V][N assert text]
        U32        field_08;                // +0x08 [V] search graph id (0xffffffff by default)
        Unk_BehaviorId field_0c;            // +0x0c [V] passed to BehaviorSearch +0x50; integer word [V 0x12b480
                                            //       stores all four as one vector]

        Params();
    };

    class Idle : public Unk_BehaviorFsmState
    {
    public:
        Idle(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~Idle();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        BehaviorSearchClearGraph* Self() const { return (BehaviorSearchClearGraph*)m_pSelf; }
    };

    class SearchMove : public Unk_BehaviorFsmState
    {
    public:
        SearchMove(const Unk_FsmStateDesc* pDesc) { m_pDesc = pDesc; }
        virtual ~SearchMove();
        virtual void OnEnter();
        virtual void OnExit();
        virtual bool vf_30();
        static Unk_BehaviorFsmState* StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem);
        void PrepareAndDoMove(Unk_Npc* pNpc);
        bool sub_012bed0(Unk_Npc* pNpc);
        BehaviorSearchClearGraph* Self() const { return (BehaviorSearchClearGraph*)m_pSelf; }
    };

    BehaviorSearchClearGraph(const void* pRawParams);
    virtual ~BehaviorSearchClearGraph();
    virtual void vf_48();
    virtual void vf_50(Unk_Npc* pNpc);
    virtual void vf_58(Unk_Npc* pNpc);
    virtual void vf_60(Unk_Npc* pNpc);

    static void* TypeFactory(void* pParams, void* pMem);
    bool sub_012b7d0(Unk_Npc* pNpc, bool skipCount, U32* pResult, U32* pFailReason);
    bool GoIdle();
    bool GoSearchMove();

    Params m_params;     // +0xa0 [V]
    bool   field_b0;     // +0xb0 [V] in Idle
    bool   field_b1;     // +0xb1 [V] in SearchMove
    bool   field_b2;     // +0xb2 [V] Idle timed out: passed to BehaviorSearch (+0x04 bit 7)
    U8     pad_b3;
    U32    field_b4;     // +0xb4 [V] result of sub_012b7d0 (0 ok, 1 no group, 2 region/graph, 3 count)
    I32    field_b8;     // +0xb8 [V] context clock frame at which Idle ends
    float  field_bc;     // +0xbc [V] Idle duration in seconds (<= 0: 60 frames); -1 after use
    I32    field_c0;     // +0xc0 [V] remaining BehaviorSearch starts (10000 on SearchMove entry)
    float  field_c4;     // +0xc4 [V] seconds accumulated by sub_012bed0
};   // 0xc8 [V]

extern Unk_TypeRecord   g_15782f8;   // BehaviorSearchClearGraph type record
extern Unk_FsmStateDesc g_1578388;   // "Idle"
extern Unk_FsmStateDesc g_15783a0;   // "SearchMove"

// @func 0x0012b480 sym=_ZN24BehaviorSearchClearGraph6ParamsC2Ev
// Caller GoSearchSubGraph (0x2650f0).
BehaviorSearchClearGraph::Params::Params()
    : m_typeId(kBehaviorSearchClearGraphTypeId), m_searchRegionNameId(0), field_08(0xffffffff),
      field_0c(0x3d3afcac)
{
}

// @func 0x0012b490 sym=_ZN24BehaviorSearchClearGraph11TypeFactoryEPvS0_
// Type factory (the image names it BehaviorSearchClearGraph::$TypeFactory); the constructor is
// inlined.
void* BehaviorSearchClearGraph::TypeFactory(void* pParams, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0xc8);
    new (pMem) BehaviorSearchClearGraph(pParams);
    return pMem;
}

// @func 0x0012b5a0 sym=_ZN24BehaviorSearchClearGraphC2EPKv
// The parameters are dereferenced unconditionally, so the NULL test of BehaviorPunOptional is
// gone from the image (a NULL block would be undefined behaviour).
BehaviorSearchClearGraph::BehaviorSearchClearGraph(const void* pRawParams)
    : BehaviorFsm(kBehaviorSearchClearGraphTypeId), field_b0(false), field_b1(false), field_b4(0), field_b8(0)
{
    m_params = *BehaviorPunOptional<Params>(pRawParams, m_typeId);
}

// @func 0x0012b690
// Start: base start; reset the state; the region must be usable (sub_012b7d0 without the count
// test), else fail with its reason; Idle for 0.1 s.
void BehaviorSearchClearGraph::vf_50(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_50(pNpc);
    RECON_ASSERT(m_params.m_searchRegionNameId != 0, "m_params.m_searchRegionNameId != INVALID_STRING_ID",
                 BEHAVIOR_SEARCH_CLEAR_GRAPH_FILE, "Start", 0x35);
    field_b0 = false;
    field_b1 = false;
    field_b2 = false;
    field_c0 = 0;
    field_c4 = 0.0f;
    field_bc = -1.0f;
    U32 failReason;
    if (sub_012b7d0(pNpc, true, &field_b4, &failReason)) {
        sub_010dd90(failReason);
        return;
    }
    field_bc = 0.1f;
    m_fsm.SetupNextState(&g_1578388, NULL, 0);
}

// @func 0x0012b7d0
// True (with *pResult and *pFailReason) when the search cannot go on: no group (1, 0x940cfe42),
// the group or the region not on the parameter graph or no such region (2, 0x57805c69), or unless
// skipCount the region's +0x74 count at most 2 (3, 0xd3eeb583).  No callers (inlined).
bool BehaviorSearchClearGraph::sub_012b7d0(Unk_Npc* pNpc, bool skipCount, U32* pResult, U32* pFailReason)
{
    *pResult = 0;
    Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc);
    if (pGroup == NULL) {
        *pResult = 1;
        *pFailReason = 0x940cfe42;
        return true;
    }
    Unk_SearchRegion* pRegion;
    if (!Unk_SameGraph(m_params.field_08, Unk_SearchGroupGraph(pGroup)) ||
        (pRegion = sub_01f5320(pGroup, m_params.m_searchRegionNameId)) == NULL ||
        !Unk_SameGraph(m_params.field_08, Unk_SearchRegionGraph(pRegion))) {
        *pResult = 2;
        *pFailReason = 0x57805c69;
        return true;
    }
    if (skipCount)
        return false;
    if (Unk_SearchRegionCount74(pRegion) <= 2) {
        *pResult = 3;
        *pFailReason = 0xd3eeb583;
        return true;
    }
    return false;
}

// @func 0x0012b8a0
// No callers (inlined elsewhere).
bool BehaviorSearchClearGraph::GoIdle()
{
    return m_fsm.SetupNextState(&g_1578388, NULL, 0);
}

// @func 0x0012b8c0
// Stop: the base stop only.
void BehaviorSearchClearGraph::vf_58(Unk_Npc* pNpc)
{
    BehaviorFsm::vf_58(pNpc);
}

// @func 0x0012b8d0
// Update: apply a pending state switch, then update the current state.
void BehaviorSearchClearGraph::vf_60(Unk_Npc* pNpc)
{
    m_fsm.sub_0c02960();
    if (Unk_BehaviorFsmState* pState = (Unk_BehaviorFsmState*)(void*)m_fsm.m_pState)
        pState->vf_30();
}

// @func 0x0012b900
// Vtable slot +0x48: empty.
void BehaviorSearchClearGraph::vf_48()
{
}

// @func 0x0012b910 sym=_ZN24BehaviorSearchClearGraph4Idle12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorSearchClearGraph::Idle::$StateFactory).
Unk_BehaviorFsmState* BehaviorSearchClearGraph::Idle::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new Idle(pDesc);
}

// @func 0x0012b950 sym=_ZN24BehaviorSearchClearGraph10SearchMove12StateFactoryEPK16Unk_FsmStateDescPv
// (the image names it BehaviorSearchClearGraph::SearchMove::$StateFactory).
Unk_BehaviorFsmState* BehaviorSearchClearGraph::SearchMove::StateFactory(const Unk_FsmStateDesc* pDesc, void* pMem)
{
    return new SearchMove(pDesc);
}

// @func 0x0012b990
// No callers (inlined elsewhere).
bool BehaviorSearchClearGraph::GoSearchMove()
{
    return m_fsm.SetupNextState(&g_15783a0, NULL, 0);
}

// @func 0x0012b9b0 sym=_ZN24BehaviorSearchClearGraphD2Ev
// @func 0x0012b9e0 sym=_ZN24BehaviorSearchClearGraphD0Ev
BehaviorSearchClearGraph::~BehaviorSearchClearGraph()
{
}

// @func 0x0012ba20 sym=_ZN24BehaviorSearchClearGraph4IdleD2Ev
// @func 0x0012ba30 sym=_ZN24BehaviorSearchClearGraph4IdleD0Ev
BehaviorSearchClearGraph::Idle::~Idle()
{
}

// @func 0x0012ba40
// Enter: record (4, now) in the search knowledge (sub_0229e70); Idle ends field_bc seconds from now
// (300 frames per second), or 60 frames from now; sub_0869fc0(-1); field_bc spent.
void BehaviorSearchClearGraph::Idle::OnEnter()
{
    BehaviorSearchClearGraph* pSelf = Self();
    pSelf->field_b0 = true;
    Unk_Npc* pNpc = pSelf->m_pNpc;
    Unk_SearchKnowledge* pSk = Unk_SearchKnowledgeOf(pNpc);
    Unk_AiFrame now;
    now.m_value = Unk_ContextFrame();
    sub_0229e70(pSk, 4, now);
    float delay = pSelf->field_bc;
    I32 frame = Unk_ContextFrame();
    pSelf->field_b8 = (delay > 0.0f) ? (I32)(pSelf->field_bc * 300.0f) + frame : frame + 0x3c;
    sub_0869fc0(Unk_NpcAsCharacter(pNpc), -1.0f);
    pSelf->field_bc = -1.0f;
}

// @func 0x0012bb10
void BehaviorSearchClearGraph::Idle::OnExit()
{
    Self()->field_b0 = false;
}

// @func 0x0012bb20
// Fail when the region is no longer usable; otherwise SearchMove (with field_b2) once the Idle time
// has passed.
bool BehaviorSearchClearGraph::Idle::vf_30()
{
    BehaviorSearchClearGraph* pSelf = Self();
    U32 failReason;
    if (pSelf->sub_012b7d0(pSelf->m_pNpc, true, &pSelf->field_b4, &failReason)) {
        pSelf->sub_010dd90(failReason);
    } else if (Unk_ContextFrame() > pSelf->field_b8) {
        pSelf->field_b2 = true;
        pSelf->m_fsm.SetupNextState(&g_15783a0, NULL, 0);
    }
    return true;
}

// @func 0x0012bc00 sym=_ZN24BehaviorSearchClearGraph10SearchMoveD2Ev
// @func 0x0012bc10 sym=_ZN24BehaviorSearchClearGraph10SearchMoveD0Ev
BehaviorSearchClearGraph::SearchMove::~SearchMove()
{
}

// @func 0x0012bc20
// Enter: allow 10000 searches and start the first; field_b2 is consumed by it.
void BehaviorSearchClearGraph::SearchMove::OnEnter()
{
    BehaviorSearchClearGraph* pSelf = Self();
    Unk_Npc* pNpc = pSelf->m_pNpc;
    pSelf->field_b1 = true;
    pSelf->field_c0 = 10000;
    PrepareAndDoMove(pNpc);
    pSelf->field_b2 = false;
}

// @func 0x0012bc60
void BehaviorSearchClearGraph::SearchMove::OnExit()
{
    Self()->field_b1 = false;
}

// @func 0x0012bc70
// When the child behaviour is over: complete if the search knowledge flag 0x400 is set, else back
// to Idle.  Otherwise, while the region is usable (count > 2), start another search when
// sub_012bed0 says so (one less allowed); when it is not, only sub_012bed0 runs.
bool BehaviorSearchClearGraph::SearchMove::vf_30()
{
    BehaviorSearchClearGraph* pSelf = Self();
    Behavior* pChild = pSelf->m_pChildBehavior;
    Unk_Npc* pNpc = pSelf->m_pNpc;
    if (pChild && (pChild->m_status == kStatusFailed || pChild->m_status == kStatusCompleted)) {
        if (Unk_SearchKnowledgeFlags(Unk_SearchKnowledgeOf(pNpc)) & 0x400) {
            pSelf->sub_010dae0();
            return true;
        }
        if (pChild->m_status == kStatusFailed || pChild->m_status == kStatusCompleted) {
            pSelf->m_fsm.SetupNextState(&g_1578388, NULL, 0);
            return true;
        }
    }
    U32 result, failReason;
    if (pSelf->sub_012b7d0(pNpc, false, &result, &failReason)) {
        sub_012bed0(pNpc);
    } else if (sub_012bed0(pNpc)) {
        PrepareAndDoMove(pNpc);
        pSelf->field_c0--;
    }
    return true;
}

// @func 0x0012bd90 sym=_ZN24BehaviorSearchClearGraph10SearchMove16PrepareAndDoMoveEP7Unk_Npc
// Replace the child with a BehaviorSearch of the region (search look/aim mode, the graph id, the
// parameter +0x0c and field_b2).  Name from the assert's function string.
void BehaviorSearchClearGraph::SearchMove::PrepareAndDoMove(Unk_Npc* pNpc)
{
    BehaviorSearchClearGraph* pOwner = Self();
    BehaviorSearch::Params params;
    params.field_04_0 = 0;
    params.m_lookAim = Unk_SearchLookAimMode();
    params.field_04_2 = 1;
    RECON_ASSERT(pOwner->m_params.m_searchRegionNameId != 0,
                 "pOwner->m_params.m_searchRegionNameId != INVALID_STRING_ID",
                 BEHAVIOR_SEARCH_CLEAR_GRAPH_FILE, "PrepareAndDoMove", 0x108);
    params.field_54 = pOwner->m_params.m_searchRegionNameId;
    params.field_58 = pOwner->m_params.field_08;
    params.field_04_7 = pOwner->field_b2;
    params.field_50 = pOwner->m_params.field_0c;
    pOwner->sub_010df00(pNpc);
    pOwner->ChangeChildBehavior(pNpc, new BehaviorSearch(&params));
}

// @func 0x0012bed0
// Time to start another search: not with the debug switch g_15761d0[0x1c3], without searches
// left, when sub_08729f0 holds, when the search knowledge's +0xd00 exceeds 3 or its flag 0x400 is
// set.  Then accumulate the frame time; past 0.1 s a BehaviorSearch child (type id test) is asked
// (sub_0115c50 with 2.0): true when it agrees, else the timer restarts.
bool BehaviorSearchClearGraph::SearchMove::sub_012bed0(Unk_Npc* pNpc)
{
    if (g_15761d0[0x1c3])
        return false;
    BehaviorSearchClearGraph* pSelf = Self();
    if (pSelf->field_c0 <= 0)
        return false;
    if (sub_08729f0((Unk_NavCharacter*)(void*)pNpc))
        return false;
    Unk_SearchKnowledge* pSk = Unk_SearchKnowledgeOf(pNpc);
    if (sub_022adc0(pSk, 3.0f))
        return false;
    if (Unk_SearchKnowledgeFlags(pSk) & 0x400)
        return false;
    pSelf->field_c4 = GetProcessDeltaTime() + pSelf->field_c4;
    if (pSelf->field_c4 > 0.1f) {
        Behavior* pChild = pSelf->m_pChildBehavior;
        if (pChild && pChild->m_typeId == 0xb64f0905 && ((BehaviorSearch*)pChild)->sub_0115c50(pNpc, 2.0f))
            return true;
        pSelf->field_c4 = 0.0f;
    }
    return false;
}

// Static data (0x15782e8): the same four integers as in other AI TUs (a header-level object,
// INFERRED); no readers here.
static Unk_StaticWord g_15782e8(0);
static Unk_StaticWord g_15782ec(150);
static Unk_StaticWord g_15782f0(300);
static Unk_StaticWord g_15782f4(300);

Unk_FsmStateDesc g_1578388;
Unk_FsmStateDesc g_15783a0;

static void RegisterTypes()
{
    StringId32 id = StringToStringId("BehaviorSearchClearGraph", true);
    sub_0beb8e0(&g_15782f8, (void*)"BehaviorSearchClearGraph", id,
                (Unk_TypeCreateFn)BehaviorSearchClearGraph::TypeFactory, 0xc8, StringToStringId("BehaviorFsm", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_15782f8, g_1520448);
    sub_00e9700(&g_1578388, BehaviorSearchClearGraph::Idle::StateFactory, "Idle", 3);
    sub_00e9700(&g_15783a0, BehaviorSearchClearGraph::SearchMove::StateFactory, "SearchMove", 3);
}

// @func 0x0012bfb0 sym=_GLOBAL__sub_I_behavior_search_clear_graph.cpp
// Static initialiser: the four integers, the type record (parent "BehaviorFsm") and the two state
// records (priority 3).
static struct Unk_Init158 { Unk_Init158() { RegisterTypes(); } } s_init158;
