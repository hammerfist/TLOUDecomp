// t1ps4/src/game/ai/knowledge/search-path-criterion.cpp (TU 249, 0x212ba0..0x214b16, 84 functions;
// 83 here).  Reconstruction by o55-gai-9.  Path from the assert in the 'coor-vst-node' CalcCost
// ('c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/search-path-criterion.cpp').
//
// Criteria that the search path planner (search-path-planner.cpp, TU 254) uses to rate search
// posts: 16 small classes, each with the six-slot vtable described in unk/game-ai.h
// (Unk_SpCriterion): a parameter copy, CalcCost, an empty slot, the weight, the name and the
// index in its family.  Two families, each built by one factory at the end of the TU:
//   node criteria (sub_02145a0): dist-to-npc, last-visited-time;
//   path criteria (sub_0214600): path-len, path-x, path-f, rough-d, los, coor-vst-node,
//     indi-vst-node, sm-area-prob, sm-point-prob, p-tgt-dist, d-tgt-dist, use-ap, in-zone,
//     j-random.
// The parameter blocks are copied at +0x0c: a word (also stored at +0x08), the weight (+0x10) and
// either a point curve (+0x14, 0x44 bytes, evaluated by sub_0866810), one or two floats, or a
// curve and a scale (+0x58).  Object sizes from the factories' allocations. [V]
//
// Names: CalcCost from the assert function name of 0x213460 [string-evidence]; the class names
// Unk_Spc<Name> are [inferred] from the strings their name slot returns.  The other slots keep
// placeholders.  The empty slot +0x10 and the weight/name/index slots are inline virtuals the
// compiler emitted at the end of the TU (0x214800..0x214b10); they are defined here in address
// order after the factories.
//
// UNRESOLVED: the types of the path context members +0x10 / +0x18 / +0x20 (built by the planner),
// what sub_02253c0 computes for 'path-x', the role of the empty slot +0x10.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/process.h"          // Process, Clock, GetContextProcess, Unk_ProcessFromHandle
#include "unk/game-object.h"      // Character, NdGameObject, sub_0866810
#include "unk/nav.h"              // Unk_PathWaypoints, NavPolyHandle, sub_08991d0, sub_084bc10
#include "unk/region.h"           // Unk_Zone, sub_0860500
#include "unk/search-map.h"       // Unk_SearchMap
#include "unk/gamelib-script.h"   // sub_0898540
#include "unk/ai-coordinator.h"   // Unk_SearchCoordGroup, sub_01f5320, sub_01d79b0
#include "unk/game-ai.h"          // criteria, contexts, search post, planner accessors, sub_0104ae0
#include "unk/search-graph.h"     // Unk_SearchGraph, Unk_SearchNode, region accessors

#define SEARCH_PATH_CRITERION_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/search-path-criterion.cpp"
#define PATH_WAYPOINTS_H_FILE "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h"

// path-waypoints.h GetWaypointCount (inlined, this TU's copy of the file string).
static inline I32 GetWaypointCount(const Unk_PathWaypoints* p)
{
    RECON_ASSERT(p->m_count >= 0 && p->m_count <= Unk_PathWaypoints::kMaxCount,
                 "m_count >= 0 && m_count <= kMaxCount", PATH_WAYPOINTS_H_FILE, "GetWaypointCount", 0x26);
    return (p->m_count < 0 || p->m_count > Unk_PathWaypoints::kMaxCount) ? 0 : p->m_count;
}

// Current clock frame of the context process (1/300 s ticks).
static inline I32 Unk_CurrentFrame()
{
    return GetContextProcess()->field_b0->m_frame;
}

// Z axis of a rotation quaternion (vector library, inlined).
static inline __m128 QuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// Angle in degrees between two unit vectors (dot clamped to [-1, 1], acosf).
static inline float Unk_AngleDeg(__m128 a, __m128 b)
{
    __m128 c = _mm_max_ps(_mm_min_ps(UnkV_Dot3(a, b), _mm_set1_ps(1.0f)), _mm_set1_ps(-1.0f));
    return acosf(_mm_cvtss_f32(c)) * 57.29578f;
}

static inline float Unk_Length(__m128 d)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

static inline float Unk_HSum3f(__m128 m)
{
    return _mm_cvtss_f32(UnkV_HSum3(m));
}

// Q14: the same two helpers with the swapped-pair add order, for the callers whose final vaddps
// has its operands commuted.
static inline float Unk_LengthP(__m128 d)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d)));
}

static inline float Unk_HSum3fP(__m128 m)
{
    return _mm_cvtss_f32(UnkV_HSum3P(m));
}

static inline float Unk_AngleDegP(__m128 a, __m128 b)
{
    __m128 c = _mm_max_ps(_mm_min_ps(UnkV_Dot3P(a, b), _mm_set1_ps(1.0f)), _mm_set1_ps(-1.0f));
    return acosf(_mm_cvtss_f32(c)) * 57.29578f;
}

// The flags byte at +0 of the path context's +0x20 object.
static inline U8 Unk_CtxFlags(const Unk_SpPathCtx* ctx)
{
    return *(const U8*)ctx->field_20;
}

// The target process of the NPC's current target entity (sub_009c740), resolved with the access
// hooks; NULL without one.
static inline Process* Unk_TargetProcess(Character* pNpc)
{
    Unk_AiEntity* pEntity = sub_009c740(pNpc);
    if (pEntity == NULL)
        return NULL;
    return Unk_ProcessFromHandle(pEntity->field_38.m_pRec, pEntity->field_38.m_id);
}

// ---------------------------------------------------------------------------
// Parameter blocks (copied at +0x0c).  [V the copies 0x212ba0, 0x213390, 0x213b70, 0x214450]
// ---------------------------------------------------------------------------
struct Unk_SpCurveParams           // 0x4c bytes
{
    I32   m_00;                    // +0x00 also stored at object +0x08
    float m_weight;                // +0x04 (object +0x10)
    U8    m_curve[0x44];           // +0x08 (object +0x14) a point curve, layout in point-curve.cpp
};
struct Unk_SpScaledCurveParams     // 0x50 bytes
{
    I32   m_00;
    float m_weight;
    U8    m_curve[0x44];
    float m_scale;                 // +0x4c (object +0x58) [V 0x213de8]
};
struct Unk_SpValueParams           // 0x0c bytes
{
    I32   m_00;
    float m_weight;
    float m_value;                 // +0x08 (object +0x14)
};
struct Unk_SpZoneParams            // 0x10 bytes
{
    I32   m_00;
    float m_weight;
    float m_value[2];              // +0x08 / +0x0c (object +0x14 / +0x18), chosen by ctx +0x2c
};

// One class per criterion.  File-local (only this TU touches them); the planner sees them
// through Unk_SpCriterion.
#define UNK_SP_CRITERION(Name, Base, Params)                                    \
    class Name : public Base                                                    \
    {                                                                           \
    public:                                                                     \
        virtual void        vf_00(const void* pParams);                         \
        virtual float       CalcCost(const Unk_SearchPost* pPost, void* pCtx);  \
        virtual float       vf_18() const;                                      \
        virtual const char* vf_20() const;                                      \
        virtual I32         vf_28() const;                                      \
        const Unk_PointCurve* Curve() const;                                    \
        Params m_params;   /* +0x0c */                                          \
    }

UNK_SP_CRITERION(Unk_SpcDistToNpc, Unk_SpNodeCriterion, Unk_SpCurveParams);            // vt 0x1495cd8, 0x58
UNK_SP_CRITERION(Unk_SpcLastVisitedTime, Unk_SpNodeCriterion, Unk_SpCurveParams);      // vt 0x1495d18, 0x58
UNK_SP_CRITERION(Unk_SpcPathLen, Unk_SpPathCriterion, Unk_SpCurveParams);              // vt 0x1495d58, 0x58
UNK_SP_CRITERION(Unk_SpcPathX, Unk_SpPathCriterion, Unk_SpCurveParams);                // vt 0x1495d98, 0x58
UNK_SP_CRITERION(Unk_SpcPathF, Unk_SpPathCriterion, Unk_SpCurveParams);                // vt 0x1495dd8, 0x58
UNK_SP_CRITERION(Unk_SpcRoughD, Unk_SpPathCriterion, Unk_SpCurveParams);               // vt 0x1495e18, 0x58
UNK_SP_CRITERION(Unk_SpcLos, Unk_SpPathCriterion, Unk_SpValueParams);                  // vt 0x1495e58, 0x18
UNK_SP_CRITERION(Unk_SpcCoorVstNode, Unk_SpPathCriterion, Unk_SpCurveParams);          // vt 0x1495e98, 0x58
UNK_SP_CRITERION(Unk_SpcIndiVstNode, Unk_SpPathCriterion, Unk_SpCurveParams);          // vt 0x1495ed8, 0x58
UNK_SP_CRITERION(Unk_SpcSmAreaProb, Unk_SpPathCriterion, Unk_SpScaledCurveParams);     // vt 0x1495f18, 0x60
UNK_SP_CRITERION(Unk_SpcSmPointProb, Unk_SpPathCriterion, Unk_SpScaledCurveParams);    // vt 0x1495f58, 0x60
UNK_SP_CRITERION(Unk_SpcPTgtDist, Unk_SpPathCriterion, Unk_SpCurveParams);             // vt 0x1495f98, 0x58
UNK_SP_CRITERION(Unk_SpcDTgtDist, Unk_SpPathCriterion, Unk_SpCurveParams);             // vt 0x1495fd8, 0x58
UNK_SP_CRITERION(Unk_SpcUseAp, Unk_SpPathCriterion, Unk_SpValueParams);                // vt 0x1496018, 0x18
UNK_SP_CRITERION(Unk_SpcInZone, Unk_SpPathCriterion, Unk_SpZoneParams);                // vt 0x1496058, 0x20
UNK_SP_CRITERION(Unk_SpcJRandom, Unk_SpPathCriterion, Unk_SpValueParams);              // vt 0x1496098, 0x18

static_assert(sizeof(Unk_SpcDistToNpc) == 0x58, "size");
static_assert(sizeof(Unk_SpcLos) == 0x18, "size");
static_assert(sizeof(Unk_SpcSmAreaProb) == 0x60, "size");
static_assert(sizeof(Unk_SpcInZone) == 0x20, "size");

#define UNK_SP_CURVE(Name) \
    inline const Unk_PointCurve* Name::Curve() const { return (const Unk_PointCurve*)m_params.m_curve; }
#define UNK_SP_NO_CURVE(Name) \
    inline const Unk_PointCurve* Name::Curve() const { return NULL; }
UNK_SP_CURVE(Unk_SpcDistToNpc)
UNK_SP_CURVE(Unk_SpcLastVisitedTime)
UNK_SP_CURVE(Unk_SpcPathLen)
UNK_SP_CURVE(Unk_SpcPathX)
UNK_SP_CURVE(Unk_SpcPathF)
UNK_SP_CURVE(Unk_SpcRoughD)
UNK_SP_NO_CURVE(Unk_SpcLos)
UNK_SP_CURVE(Unk_SpcCoorVstNode)
UNK_SP_CURVE(Unk_SpcIndiVstNode)
UNK_SP_CURVE(Unk_SpcSmAreaProb)
UNK_SP_CURVE(Unk_SpcSmPointProb)
UNK_SP_CURVE(Unk_SpcPTgtDist)
UNK_SP_CURVE(Unk_SpcDTgtDist)
UNK_SP_NO_CURVE(Unk_SpcUseAp)
UNK_SP_NO_CURVE(Unk_SpcInZone)
UNK_SP_NO_CURVE(Unk_SpcJRandom)

// ---------------------------------------------------------------------------
// dist-to-npc
// ---------------------------------------------------------------------------

// @func 0x00212ba0
void Unk_SpcDistToNpc::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00212bd0
// Curve of the distance between the NPC and the post.
float Unk_SpcDistToNpc::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpNodeCtx* ctx = (const Unk_SpNodeCtx*)pCtx;
    Locator loc = ctx->m_pNpc->m_boundFrame.GetLocatorWs();
    return sub_0866810(Curve(), Unk_LengthP(_mm_sub_ps(loc.m_pos.m, pPost->m_pos.m)));
}

// ---------------------------------------------------------------------------
// last-visited-time
// ---------------------------------------------------------------------------

// @func 0x00212c80
void Unk_SpcLastVisitedTime::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00212cb0
// Curve of the seconds since the post's graph node was last visited (10000 when never).
float Unk_SpcLastVisitedTime::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpNodeCtx* ctx = (const Unk_SpNodeCtx*)pCtx;
    const Unk_SearchNode& node = ctx->m_pGraph->GetSearchNode(Unk_SearchPostNodeIndex(pPost));
    if (node.m_lastVisitTime >= 0) {
        float t = (float)(Unk_CurrentFrame() - node.m_lastVisitTime) / 300.0f;
        return sub_0866810(Curve(), t);
    }
    return sub_0866810(Curve(), 10000.0f);
}

// ---------------------------------------------------------------------------
// path-len
// ---------------------------------------------------------------------------

// @func 0x00212d70
void Unk_SpcPathLen::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00212da0
// Curve of the path length (1000 for an empty path), plus 20 when the post is within 1 m of the
// planner's last search post and that one is less than 30 s old.
float Unk_SpcPathLen::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    float len = ctx->m_pPath->sub_08975f0();
    if (len <= 0.0f)
        return 1000.0f;
    float cost = sub_0866810(Curve(), len);
    const Unk_SearchPathPlanner* pPlanner = Unk_NpcSearchPathPlanner(ctx->m_pNpc);
    float bonus = 0.0f;
    if (pPlanner != NULL) {
        I32 frame = Unk_PlannerLastPostFrame(pPlanner);
        if (frame > 0 && Unk_CurrentFrame() - frame <= 0x2327) {
            __m128 d = _mm_sub_ps(Unk_PlannerLastPost(pPlanner)->m_pos.m, pPost->m_pos.m);
            bonus = Unk_HSum3fP(_mm_mul_ps(d, d)) < 1.0f ? 20.0f : 0.0f;
        }
    }
    return cost + bonus;
}

// ---------------------------------------------------------------------------
// path-x
// ---------------------------------------------------------------------------

// @func 0x00212e90
void Unk_SpcPathX::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00212ec0
// Computed by the planner (sub_02253c0) with this curve.
float Unk_SpcPathX::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    return sub_02253c0(ctx->m_pNpc, ctx->field_10, ctx->field_18, Curve(), ctx->field_2d);
}

// ---------------------------------------------------------------------------
// path-f
// ---------------------------------------------------------------------------

// @func 0x00212ee0
void Unk_SpcPathF::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00212f10
// While the search knowledge's +0x40 stamp is set and at most 30 s old: curve of the angle (in
// degrees) between the context rotation's Z axis and the path's first segment (10000 for a path
// of fewer than two points); 0 otherwise.
float Unk_SpcPathF::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    const Unk_SearchKnowledge* pSk = Unk_NpcSearchKnowledge(ctx->m_pNpc);
    if (pSk->field_40 < 0)
        return 0.0f;
    if (Unk_CurrentFrame() - pSk->field_40 > 0x2328)
        return 0.0f;
    __m128 rot = ((const Unk_Vec4*)((const U8*)ctx->field_20 + 0x20))->m;
    const Unk_PathWaypoints* pPath = (const Unk_PathWaypoints*)((const U8*)ctx->field_10 + 0x20);
    if (GetWaypointCount(pPath) < 2)
        return 10000.0f;
    __m128 fwd = QuatAxisZ(rot);
    __m128 seg = _mm_sub_ps(pPath->m_points[1].m, pPath->m_points[0].m);
    __m128 dir = UnkV_NormalizeOr(seg, UnkV_Dot3(seg, seg), fwd);
    float angle = Unk_AngleDeg(fwd, dir);
    return sub_0866810(Curve(), angle);
}

// ---------------------------------------------------------------------------
// rough-d
// ---------------------------------------------------------------------------

// @func 0x00213110
void Unk_SpcRoughD::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00213140
// Curve of the angle (degrees) between the search knowledge's movement (+0x10 -> +0x30, when at
// least sqrt(5) long and at most 10 s old) and the path's overall direction (first -> last
// point); 10000 for a path of fewer than two points, 0 without a recent movement.
float Unk_SpcRoughD::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    const Unk_PathWaypoints* pPath = (const Unk_PathWaypoints*)((const U8*)ctx->field_10 + 0x20);
    if (GetWaypointCount(pPath) < 2)
        return 10000.0f;
    const Unk_SearchKnowledge* pSk = Unk_NpcSearchKnowledge(ctx->m_pNpc);
    if (pSk->field_40 < 0)
        return 0.0f;
    if (Unk_CurrentFrame() - pSk->field_40 > 0xbb8)
        return 0.0f;
    __m128 move = _mm_sub_ps(pSk->field_30.m, pSk->field_10.m);
    __m128 lenSq = UnkV_HSum3P(_mm_mul_ps(move, move));   // Q14: swapped-pair add order (all three sums)
    if (_mm_cvtss_f32(lenSq) < 5.0f)
        return 0.0f;
    __m128 dirA = UnkV_NormalizeOr(move, UnkV_Splat0(lenSq), _mm_setzero_ps());
    __m128 span = _mm_sub_ps(pPath->m_points[(U32)(GetWaypointCount(pPath) - 1)].m, pPath->m_points[0].m);
    __m128 dirB = UnkV_NormalizeOr(span, UnkV_Dot3P(span, span), _mm_setzero_ps());
    float angle = Unk_AngleDegP(dirA, dirB);
    return sub_0866810(Curve(), angle);
}

// ---------------------------------------------------------------------------
// los
// ---------------------------------------------------------------------------

// @func 0x00213390
void Unk_SpcLos::vf_00(const void* pParams)
{
    const Unk_SpValueParams* p = (const Unk_SpValueParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x002133b0
// Posts with bit 0 of +0x6c: the value, plus 20 within 4 m of the NPC; 0 for the others.
float Unk_SpcLos::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    if (!Unk_SearchPostField6c(pPost))
        return 0.0f;
    Locator loc = ctx->m_pNpc->m_boundFrame.GetLocatorWs();
    __m128 d = _mm_sub_ps(pPost->m_pos.m, loc.m_pos.m);
    return (Unk_HSum3fP(_mm_mul_ps(d, d)) < 16.0f ? 20.0f : 0.0f) + m_params.m_value;
}

// ---------------------------------------------------------------------------
// coor-vst-node
// ---------------------------------------------------------------------------

// @func 0x00213430
void Unk_SpcCoorVstNode::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00213460
// With context flag bit 1: on the coordinator group's graph, the curve of the seconds since the
// post's node was last visited (0 when never), plus 5 when the node has a single link, to the
// node of the planner's last search post (same graph and region), shorter than 5 (link
// distances are in 1/16).
float Unk_SpcCoorVstNode::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    if (!(Unk_CtxFlags(ctx) & 2))
        return 0.0f;
    Character* pNpc = ctx->m_pNpc;
    Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(pNpc);
    if (pGroup == NULL)
        return 0.0f;
    const Unk_SearchPathPlanner* pPlanner = Unk_NpcSearchPathPlanner(pNpc);
    if (pPlanner == NULL)
        return 0.0f;
    const Unk_SearchGraph* pGraph = Unk_SearchCoordGroupGraph(pGroup);
    if (pPost->field_44.m_graphId == g_151a1c8 || pPost->field_44.m_graphId != pGraph->m_graphId ||
        pGraph->m_graphId == g_151a1c8)
        return 0.0f;
    Unk_SearchRegion* pRegion = sub_01f5320(pGroup, pPost->field_44.m_regionNameId);
    if (pRegion == NULL)
        return 0.0f;
    if (pPost->field_44.m_graphId == g_151a1c8 || pPost->field_44.m_graphId != Unk_SearchRegionGraphId(pRegion) ||
        Unk_SearchRegionGraphId(pRegion) == g_151a1c8)
        return 0.0f;
    U8 nodeIndex = Unk_SearchRegionGetNodeIndex(pRegion, Unk_SearchPostSubGraphNode(pPost));
    const Unk_SearchNode& node = pGraph->GetSearchNode(nodeIndex);
    I32 lastVisit = pGraph->GetLastVisitTime(nodeIndex);
    float cost = 0.0f;
    if (lastVisit > 0) {
        float t = (float)(Unk_CurrentFrame() - lastVisit) / 300.0f;
        cost = sub_0866810(Curve(), t);
    }
    float bonus = 0.0f;
    if (node.GetNumLinkNodes() == 1 && Unk_PlannerLastPostFrame(pPlanner) > 0) {
        const Unk_SearchPost* pLast = Unk_PlannerLastPost(pPlanner);
        if (pPost->field_44.m_graphId != g_151a1c8 && pLast->field_44.m_graphId != g_151a1c8 &&
            pPost->field_44.m_graphId == pLast->field_44.m_graphId &&
            pPost->field_44.m_regionNameId == pLast->field_44.m_regionNameId) {
            Unk_SearchRegion* pLastRegion = sub_01f5320(pGroup, pLast->field_44.m_regionNameId);
            RECON_ASSERT(pRegion == pLastRegion,
                         "searchRegionInfo == pSearchCoordinator->GET_SEARCH_REGION_INFO_BY_NAME_SAFE(lastSearchPost.m_searchSubGraphIndex.m_searchRegionNameId)",
                         SEARCH_PATH_CRITERION_FILE, "CalcCost", 0x12a);
            I32 link = node.FindLink(Unk_SearchRegionGetNodeIndex(pRegion, Unk_SearchPostSubGraphNode(pLast)));
            if (link != -1 && (float)node.GetLinkDist(link) * 0.0625f < 5.0f)
                bonus = 5.0f;
        }
    }
    return cost + bonus;
}

// ---------------------------------------------------------------------------
// indi-vst-node
// ---------------------------------------------------------------------------

// @func 0x00213890
void Unk_SpcIndiVstNode::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x002138c0
// The same as coor-vst-node on the planner's own graph (context flag bit 0; the post's node
// index +0x50).
float Unk_SpcIndiVstNode::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    if (!(Unk_CtxFlags(ctx) & 1))
        return 0.0f;
    const Unk_SearchPathPlanner* pPlanner = Unk_NpcSearchPathPlanner(ctx->m_pNpc);
    if (pPlanner == NULL)
        return 0.0f;
    const Unk_SearchGraph* pGraph = Unk_PlannerSearchGraph(pPlanner);
    if (pGraph->m_graphId == g_151a1c8)
        return 0.0f;
    if (pGraph->GetNumSearchNodes() < 0)
        return 0.0f;
    if (pPost->field_44.m_graphId == g_151a1c8 || pPost->field_44.m_graphId != pGraph->m_graphId ||
        pGraph->m_graphId == g_151a1c8)
        return 0.0f;
    U8 nodeIndex = Unk_SearchPostNodeIndex(pPost);
    const Unk_SearchNode& node = pGraph->GetSearchNode(nodeIndex);
    I32 lastVisit = pGraph->GetLastVisitTime(nodeIndex);
    float cost = 0.0f;
    if (lastVisit > 0) {
        float t = (float)(Unk_CurrentFrame() - lastVisit) / 300.0f;
        cost = sub_0866810(Curve(), t);
    }
    float bonus = 0.0f;
    if (node.GetNumLinkNodes() == 1 && Unk_PlannerLastPostFrame(pPlanner) > 0) {
        const Unk_SearchPost* pLast = Unk_PlannerLastPost(pPlanner);
        if (pPost->field_44.m_graphId != g_151a1c8 && pLast->field_44.m_graphId != g_151a1c8 &&
            pPost->field_44.m_graphId == pLast->field_44.m_graphId) {
            I32 link = node.FindLink(Unk_SearchPostNodeIndex(pLast));
            if (link != -1 && (float)node.GetLinkDist(link) * 0.0625f < 5.0f)
                bonus = 5.0f;
        }
    }
    return cost + bonus;
}

// ---------------------------------------------------------------------------
// sm-area-prob
// ---------------------------------------------------------------------------

// @func 0x00213b70
void Unk_SpcSmAreaProb::vf_00(const void* pParams)
{
    const Unk_SpScaledCurveParams* p = (const Unk_SpScaledCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

bool sub_084ccd0(Unk_SearchMap*,NavPolyHandle,Unk_SearchMapRegionBasicInfo**,Unk_SearchMapRegionSpuInfo**);
// TU 266. Additional neighbor arrays and their element types are inferred.
bool sub_02392e0(const Unk_NavPoly*,bool,bool,bool,Unk_NavPoly**,I32*,I32,
                 void*,I32*,I32,void*,I32*,I32);


// @func 0x00213ba0
float Unk_SpcSmAreaProb::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    if (sub_084bc10())
        return 1.0f;
    const auto& handle = *(const NavPolyHandle*)&pPost->m_hPoly;
    Unk_NavPoly* poly = sub_08991d0(&handle);
    if (!poly)
        return 1.0f;
    auto group = Unk_NpcSearchCoordGroup(((const Unk_SpPathCtx*)pCtx)->m_pNpc);
    if (!group)
        return 1.0f;
    auto map = sub_01d79b0(group);
    if (!map || !sub_085c610(map))
        return 1.0f;
    Unk_SearchMapRegionBasicInfo* basic = nullptr;
    Unk_SearchMapRegionSpuInfo* info = nullptr;
    if (!sub_084ccd0(map,handle,&basic,&info) || !basic || !info)
        return 1.0f;

    float center = info->field_04;
    I32 samples = info->field_08;
    Unk_NavPoly* neighbors[16];
    I32 count = 0;
    sub_02392e0(poly,false,false,false,neighbors,&count,16,nullptr,nullptr,0,nullptr,nullptr,0);
    float adjacent = 0.0f;
    for (I32 i = 0; i < count; ++i) {
        basic = nullptr;
        info = nullptr;
        if (sub_084ccd0(map,NavPolyHandle(neighbors[i]),&basic,&info)) {
            adjacent += info->field_04;
            samples += info->field_08;
        }
    }
    return samples > 0 ? sub_0866810(Curve(),(adjacent+center)/samples)*m_params.m_scale : 0.0f;
}

// ---------------------------------------------------------------------------
// sm-point-prob
// ---------------------------------------------------------------------------

// @func 0x00213e10
void Unk_SpcSmPointProb::vf_00(const void* pParams)
{
    const Unk_SpScaledCurveParams* p = (const Unk_SpScaledCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00213e40
// 1 when sub_084bc10 holds or the post has no nav poly.  Otherwise, while the group's search map
// has a point influence (+0x20 stamp) at most 10 s old: curve of the distance from the post to
// it, times the scale, times the remaining fraction of the 10 s; else 0.
float Unk_SpcSmPointProb::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    float result = 1.0f;
    if (!sub_084bc10() && sub_08991d0((const NavPolyHandle*)&pPost->m_hPoly) != NULL) {
        Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(ctx->m_pNpc);
        if (pGroup == NULL)
            return 0.0f;
        result = 0.0f;
        Unk_SearchMap* pMap = sub_01d79b0(pGroup);
        if (pMap != NULL) {
            I32 frame = pMap->field_20;
            if (frame > 0) {
                float age = (float)(Unk_CurrentFrame() - frame) / 300.0f;
                if (age <= 10.0f) {
                    result = (10.0f - age) / 10.0f;
                    float dist = Unk_LengthP(_mm_sub_ps(pPost->m_pos.m, pMap->field_10.m));
                    result = sub_0866810(Curve(), dist) * m_params.m_scale * result;
                }
            }
        }
    }
    return result;
}

// ---------------------------------------------------------------------------
// p-tgt-dist
// ---------------------------------------------------------------------------

// @func 0x00213fa0
void Unk_SpcPTgtDist::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00213fd0
// Curve of the smallest distance from the NPC's target to the path's segments (lines through
// consecutive points); 0 without a target or with bit 1 of the target's byte +0x144.
float Unk_SpcPTgtDist::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    Process* pTarget = Unk_TargetProcess(ctx->m_pNpc);
    if (pTarget == NULL)
        return 0.0f;
    NdGameObject* pObj = (NdGameObject*)pTarget;
    if (pObj->field_144b[0] & 2)
        return 0.0f;
    Locator loc = pObj->m_boundFrame.GetLocatorWs();
    const Unk_PathWaypoints* pPath = (const Unk_PathWaypoints*)((const U8*)ctx->field_10 + 0x20);
    __m128 target = loc.m_pos.m;
    float best = 3.4028235e38f;
    for (U32 i = 0; i < (U32)(GetWaypointCount(pPath) - 1);) {
        __m128 a = pPath->m_points[i].m;
        i++;
        __m128 seg = _mm_sub_ps(pPath->m_points[i].m, a);
        __m128 rel = _mm_sub_ps(a, target);
        __m128 dir = UnkV_NormalizeOr(seg, UnkV_Dot3(seg, seg), _mm_setzero_ps());
        float proj = Unk_HSum3f(_mm_mul_ps(rel, dir));
        float distSq = Unk_HSum3f(_mm_mul_ps(rel, rel)) - proj * proj;
        distSq = distSq > 0.0f ? distSq : 0.0f;
        best = distSq < best ? distSq : best;
    }
    return sub_0866810(Curve(), sqrtf(best));
}

// ---------------------------------------------------------------------------
// d-tgt-dist
// ---------------------------------------------------------------------------

// @func 0x00214220
void Unk_SpcDTgtDist::vf_00(const void* pParams)
{
    const Unk_SpCurveParams* p = (const Unk_SpCurveParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00214250
// Curve of the distance from the NPC's target to the end of the path (same target tests as
// p-tgt-dist).
float Unk_SpcDTgtDist::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    Process* pTarget = Unk_TargetProcess(ctx->m_pNpc);
    if (pTarget == NULL)
        return 0.0f;
    NdGameObject* pObj = (NdGameObject*)pTarget;
    if (pObj->field_144b[0] & 2)
        return 0.0f;
    Locator loc = pObj->m_boundFrame.GetLocatorWs();
    const Unk_PathWaypoints* pPath = ctx->m_pPath;
    __m128 target = loc.m_pos.m;
    __m128 d = _mm_sub_ps(pPath->m_points[(U32)(GetWaypointCount(pPath) - 1)].m, target);
    return sub_0866810(Curve(), Unk_LengthP(d));
}

// ---------------------------------------------------------------------------
// use-ap
// ---------------------------------------------------------------------------

// @func 0x00214400
void Unk_SpcUseAp::vf_00(const void* pParams)
{
    const Unk_SpValueParams* p = (const Unk_SpValueParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00214420
// The value when the context's action pack handle resolves, else 0.
float Unk_SpcUseAp::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    Unk_SpPathCtx* ctx = (Unk_SpPathCtx*)pCtx;
    if (sub_0898540(&ctx->field_28) == NULL)
        return 0.0f;
    return m_params.m_value;
}

// ---------------------------------------------------------------------------
// in-zone
// ---------------------------------------------------------------------------

// @func 0x00214450
void Unk_SpcInZone::vf_00(const void* pParams)
{
    const Unk_SpZoneParams* p = (const Unk_SpZoneParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00214460
// With context flag bit 1: for a post of the coordinator's graph whose position is outside its
// region's zone (sub_0860500 with 0.5), the first or second value (context +0x2c); else 0.
float Unk_SpcInZone::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    const Unk_SpPathCtx* ctx = (const Unk_SpPathCtx*)pCtx;
    if (!(Unk_CtxFlags(ctx) & 2))
        return 0.0f;
    Unk_SearchCoordGroup* pGroup = Unk_NpcSearchCoordGroup(ctx->m_pNpc);
    if (pGroup == NULL)
        return 0.0f;
    const Unk_SearchGraph* pGraph = Unk_SearchCoordGroupGraph(pGroup);
    if (pPost->field_44.m_graphId == g_151a1c8 || pPost->field_44.m_graphId != pGraph->m_graphId ||
        pGraph->m_graphId == g_151a1c8)
        return 0.0f;
    Unk_SearchRegion* pRegion = sub_01f5320(pGroup, pPost->field_44.m_regionNameId);
    if (pRegion == NULL)
        return 0.0f;
    if (pPost->field_44.m_graphId == g_151a1c8 || pPost->field_44.m_graphId != Unk_SearchRegionGraphId(pRegion) ||
        Unk_SearchRegionGraphId(pRegion) == g_151a1c8)
        return 0.0f;
    if (sub_0860500(Unk_SearchRegionZone(pRegion), &pPost->m_pos, NULL, 0.5f))
        return 0.0f;
    return ctx->field_2c ? m_params.m_value[1] : m_params.m_value[0];
}

// ---------------------------------------------------------------------------
// j-random
// ---------------------------------------------------------------------------

// @func 0x00214540
void Unk_SpcJRandom::vf_00(const void* pParams)
{
    const Unk_SpValueParams* p = (const Unk_SpValueParams*)pParams;
    field_08 = p->m_00;
    m_params = *p;
}

// @func 0x00214560
// A random fraction (sub_0104ae0(0, 1)) of the value; 0 when the value is not positive.
float Unk_SpcJRandom::CalcCost(const Unk_SearchPost* pPost, void* pCtx)
{
    if (m_params.m_value <= 0.0f)
        return 0.0f;
    return sub_0104ae0(0.0f, 1.0f) * m_params.m_value;
}

// ---------------------------------------------------------------------------
// Factories
// ---------------------------------------------------------------------------

// @func 0x002145a0
void sub_02145a0(Unk_SpNodeCriteria* p)
{
    p->m_criteria[0] = new Unk_SpcDistToNpc;
    // Q14: the last criterion goes through a local so that the count store precedes its
    // pointer store, as in the original (same stores, same values).
    Unk_SpNodeCriterion* pLast = new Unk_SpcLastVisitedTime;
    p->m_count = 2;
    p->m_criteria[1] = pLast;
}

// @func 0x00214600
void sub_0214600(Unk_SpPathCriteria* p)
{
    p->m_criteria[0] = new Unk_SpcPathLen;
    p->m_criteria[1] = new Unk_SpcPathX;
    p->m_criteria[2] = new Unk_SpcPathF;
    p->m_criteria[3] = new Unk_SpcRoughD;
    p->m_criteria[4] = new Unk_SpcLos;
    p->m_criteria[5] = new Unk_SpcCoorVstNode;
    p->m_criteria[6] = new Unk_SpcIndiVstNode;
    p->m_criteria[7] = new Unk_SpcSmAreaProb;
    p->m_criteria[8] = new Unk_SpcSmPointProb;
    p->m_criteria[9] = new Unk_SpcPTgtDist;
    p->m_criteria[10] = new Unk_SpcDTgtDist;
    p->m_criteria[11] = new Unk_SpcUseAp;
    p->m_criteria[12] = new Unk_SpcInZone;
    // Q14: as in sub_02145a0, the count is stored before the last pointer.
    Unk_SpPathCriterion* pLast = new Unk_SpcJRandom;
    p->m_count = 14;
    p->m_criteria[13] = pLast;
}

// ---------------------------------------------------------------------------
// Inline virtuals emitted at the end of the TU.
// ---------------------------------------------------------------------------

// @func 0x00214800
void Unk_SpNodeCriterion::vf_10()
{
}

// @func 0x00214810
float Unk_SpcDistToNpc::vf_18() const { return m_params.m_weight; }
// @func 0x00214820
const char* Unk_SpcDistToNpc::vf_20() const { return "dist-to-npc"; }
// @func 0x00214830
I32 Unk_SpcDistToNpc::vf_28() const { return 0; }

// @func 0x00214840
float Unk_SpcLastVisitedTime::vf_18() const { return m_params.m_weight; }
// @func 0x00214850
const char* Unk_SpcLastVisitedTime::vf_20() const { return "last-visited-time"; }
// @func 0x00214860
I32 Unk_SpcLastVisitedTime::vf_28() const { return 1; }

// @func 0x00214870
void Unk_SpPathCriterion::vf_10()
{
}

// @func 0x00214880
float Unk_SpcPathLen::vf_18() const { return m_params.m_weight; }
// @func 0x00214890
const char* Unk_SpcPathLen::vf_20() const { return "path-len"; }
// @func 0x002148a0
I32 Unk_SpcPathLen::vf_28() const { return 0; }

// @func 0x002148b0
float Unk_SpcPathX::vf_18() const { return m_params.m_weight; }
// @func 0x002148c0
const char* Unk_SpcPathX::vf_20() const { return "path-x"; }
// @func 0x002148d0
I32 Unk_SpcPathX::vf_28() const { return 1; }

// @func 0x002148e0
float Unk_SpcPathF::vf_18() const { return m_params.m_weight; }
// @func 0x002148f0
const char* Unk_SpcPathF::vf_20() const { return "path-f"; }
// @func 0x00214900
I32 Unk_SpcPathF::vf_28() const { return 2; }

// @func 0x00214910
float Unk_SpcRoughD::vf_18() const { return m_params.m_weight; }
// @func 0x00214920
const char* Unk_SpcRoughD::vf_20() const { return "rough-d"; }
// @func 0x00214930
I32 Unk_SpcRoughD::vf_28() const { return 3; }

// @func 0x00214940
float Unk_SpcLos::vf_18() const { return m_params.m_weight; }
// @func 0x00214950
const char* Unk_SpcLos::vf_20() const { return "los"; }
// @func 0x00214960
I32 Unk_SpcLos::vf_28() const { return 4; }

// @func 0x00214970
float Unk_SpcCoorVstNode::vf_18() const { return m_params.m_weight; }
// @func 0x00214980
const char* Unk_SpcCoorVstNode::vf_20() const { return "coor-vst-node"; }
// @func 0x00214990
I32 Unk_SpcCoorVstNode::vf_28() const { return 5; }

// @func 0x002149a0
float Unk_SpcIndiVstNode::vf_18() const { return m_params.m_weight; }
// @func 0x002149b0
const char* Unk_SpcIndiVstNode::vf_20() const { return "indi-vst-node"; }
// @func 0x002149c0
I32 Unk_SpcIndiVstNode::vf_28() const { return 6; }

// @func 0x002149d0
float Unk_SpcSmAreaProb::vf_18() const { return m_params.m_weight; }
// @func 0x002149e0
const char* Unk_SpcSmAreaProb::vf_20() const { return "sm-area-prob"; }
// @func 0x002149f0
I32 Unk_SpcSmAreaProb::vf_28() const { return 7; }

// @func 0x00214a00
float Unk_SpcSmPointProb::vf_18() const { return m_params.m_weight; }
// @func 0x00214a10
const char* Unk_SpcSmPointProb::vf_20() const { return "sm-point-prob"; }
// @func 0x00214a20
I32 Unk_SpcSmPointProb::vf_28() const { return 8; }

// @func 0x00214a30
float Unk_SpcPTgtDist::vf_18() const { return m_params.m_weight; }
// @func 0x00214a40
const char* Unk_SpcPTgtDist::vf_20() const { return "p-tgt-dist"; }
// @func 0x00214a50
I32 Unk_SpcPTgtDist::vf_28() const { return 9; }

// @func 0x00214a60
float Unk_SpcDTgtDist::vf_18() const { return m_params.m_weight; }
// @func 0x00214a70
const char* Unk_SpcDTgtDist::vf_20() const { return "d-tgt-dist"; }
// @func 0x00214a80
I32 Unk_SpcDTgtDist::vf_28() const { return 10; }

// @func 0x00214a90
float Unk_SpcUseAp::vf_18() const { return m_params.m_weight; }
// @func 0x00214aa0
const char* Unk_SpcUseAp::vf_20() const { return "use-ap"; }
// @func 0x00214ab0
I32 Unk_SpcUseAp::vf_28() const { return 11; }

// @func 0x00214ac0
float Unk_SpcInZone::vf_18() const { return m_params.m_weight; }
// @func 0x00214ad0
const char* Unk_SpcInZone::vf_20() const { return "in-zone"; }
// @func 0x00214ae0
I32 Unk_SpcInZone::vf_28() const { return 12; }

// @func 0x00214af0
float Unk_SpcJRandom::vf_18() const { return m_params.m_weight; }
// @func 0x00214b00
const char* Unk_SpcJRandom::vf_20() const { return "j-random"; }
// @func 0x00214b10
I32 Unk_SpcJRandom::vf_28() const { return 13; }
