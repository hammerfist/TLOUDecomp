// shared/src/ailib/posts/post-pathfinder.cpp (TU 701, 0x6db220..0x6ddb91, 9 functions).
// Reconstruction by o55-ailib-2.  Path from the assert strings.
//
// The path finder of a post generator: one multiple-path-find request (nav-path-find-job.cpp)
// with up to kMaxGoals goals, kicked as a job, then read back per goal.  The parameter block
// and its inline AddGoal come from gamelib/gameplay/nav/nav-mesh-util.h (assert path).
//
// Names with image evidence: Clear, AddGoal, GetResult (assert function names); the members
// m_numKickedPaths, m_bInProgress, m_numGoals, kMaxGoals (assert text).  The class name is a
// placeholder.  Roles of the other functions are INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/ailib.h"
#include "unk/assert.h"
#include "unk/gamelib-script.h"   // sub_0898540
#include "unk/nav.h"

#define POST_PATHFINDER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/posts/post-pathfinder.cpp"
#define NAV_MESH_UTIL_H_FILE ".\\gamelib/gameplay/nav/nav-mesh-util.h"

// Null poly handle, member by member as the inlined handle constructor stores it (+0, +4, +2). [V]
static inline void SetNullHandle(Unk_NavId& id)
{
    id.m_index = 0;
    id.m_iPoly = 0;
    id.m_unique = 0;
}

// Result bytes and floats the image reads at offsets that Unk_PathFindResults (unk/nav.h) does
// not type.  UNRESOLVED: member types of the path-find result. [V offsets]
static inline U8 ResultByte(const Unk_PathFindResults& r, U32 offset)
{
    return ((const U8*)&r)[offset];
}
static inline float ResultFloat(const Unk_PathFindResults& r, U32 offset)
{
    return *(const float*)((const U8*)&r + offset);
}

// @func 0x006db220
// INFERRED: constructor (called by the PostGenerator constructor).
void sub_06db220(Unk_PostPathfinder* pPathfinder)
{
    Unk_PostPathfinderData* p = pPathfinder->Data();
    sub_06dd0e0(&p->m_params);
    p->m_bInProgress = false;
    sub_06db250(pPathfinder);
}

// @func 0x006db250
// Name: 'Clear' [string-evidence: assert function name].  Drops the results and resets the
// parameters to a freshly constructed block (inlined constructor; members it does not set are
// copied from the uninitialised temporary, as in the image).
void sub_06db250(Unk_PostPathfinder* pPathfinder)
{
    Unk_PostPathfinderData* p = pPathfinder->Data();
    p->m_pResults = NULL;
    p->m_numKickedPaths = 0;
    Unk_MultiPathFindParams params;
    sub_06dd0e0(&params);
    params.m_numGoals = 0;
    params.field_894 = 0;
    p->m_params = params;
    RECON_ASSERT(!p->m_bInProgress, "!m_bInProgress", POST_PATHFINDER_FILE, "Clear", 0x1f);
}

// @func 0x006dbf40
// INFERRED: reset the parameters from the caller's search parameters (common part copied, goal
// handles null, no goals), then force +0x288 to 200.0.
void Unk_PostPathfinderData::sub_06dbf40(const Unk_PathFindParams& base)
{
    Unk_MultiPathFindParams params;
    (Unk_PathFindParams&)params = base;
    for (U32 i = 0; i < Unk_MultiPathFindParams::kMaxGoals; i++)
        SetNullHandle(params.field_590[i]);
    for (U32 i = 0; i < Unk_MultiPathFindParams::kMaxGoals; i++)
        SetNullHandle(params.field_710[i]);
    params.m_numGoals = 0;
    params.field_894 = 0;
    // 0x6dbf40 copies the individual runs of fields, skipping alignment gaps in
    // the base class. The goals and the two handle lists are separate block copies.
    m_params.field_000 = params.field_000;
    memcpy(m_params.field_010, params.field_010, sizeof(params.field_010));
    memcpy(m_params.field_040, params.field_040, sizeof(params.field_040));
    memcpy(m_params.field_050, params.field_050, sizeof(params.field_050));
    memcpy(m_params.field_0f0, params.field_0f0, sizeof(params.field_0f0));
    m_params.field_1c0 = params.field_1c0;
    memcpy(m_params.field_1d0, params.field_1d0, sizeof(params.field_1d0));
    m_params.field_1f4 = params.field_1f4;
    memcpy(m_params.field_200, params.field_200, sizeof(params.field_200));
    memcpy(m_params.field_220, params.field_220, sizeof(params.field_220));
    m_params.field_270 = params.field_270;
    memcpy(m_params.field_274, params.field_274, 5 * sizeof(params.field_274[0]));
    memcpy(m_params.field_290, params.field_290, sizeof(params.field_290));
    memcpy((uint8_t*)&m_params + 0x590, (const uint8_t*)&params + 0x590, 0x305);
    // UNRESOLVED: +0x288 lies in Unk_PathFindParams::field_274 (untyped); the image stores 200.0f.
    *(float*)&m_params.field_274[5] = 200.0f;
}

// @func 0x006dcd80
// Name: 'AddGoal' [string-evidence: assert function name of the inlined nav-mesh-util.h
// AddGoal]; also counts the goal as a kicked path.
void Unk_PostPathfinderData::AddGoal(const Unk_Vec4& pos, Unk_NavId a, Unk_NavId b)
{
    RECON_ASSERT(m_params.m_numGoals < Unk_MultiPathFindParams::kMaxGoals, "m_numGoals < kMaxGoals",
                 NAV_MESH_UTIL_H_FILE, "AddGoal", 0x18d);
    m_params.field_290[m_params.m_numGoals] = pos;
    m_params.field_590[m_params.m_numGoals] = a;
    m_params.field_710[m_params.m_numGoals] = b;
    m_params.m_numGoals++;
    m_numKickedPaths++;
}

// @func 0x006dce30
// INFERRED: kick the path finds (priority 4).
void Unk_PostPathfinderData::sub_06dce30()
{
    m_pResults = BeginMultiplePathFind(m_params, "", 0, "", 4);
    m_bInProgress = true;
}

// @func 0x006dce70
// INFERRED: wait for the path finds.
void sub_06dce70(Unk_PostPathfinder* pPathfinder)
{
    Unk_PostPathfinderData* p = pPathfinder->Data();
    sub_0899cb0(p->m_pResults);
    p->m_bInProgress = false;
}

// @func 0x006dcea0 sym=_ZNK22Unk_PostPathfinderData9GetResultEjP18Unk_PostPathResult
// Name: 'GetResult' [string-evidence: assert function name].  Summary of path `index`.
void Unk_PostPathfinderData::GetResult(U32 index, Unk_PostPathResult* pOut) const
{
    RECON_ASSERT(index < m_numKickedPaths, "index < m_numKickedPaths", POST_PATHFINDER_FILE, "GetResult", 0x3d);
    RECON_ASSERT(!m_bInProgress, "!m_bInProgress", POST_PATHFINDER_FILE, "GetResult", 0x3e);
    pOut->m_flags = 0;
    const Unk_PathFindResults& r = m_pResults->m_results[index];
    if (r.field_421) {
        pOut->m_flags |= 0x10;
        pOut->m_00 = r.field_444;
        pOut->m_04 = *(const Unk_PostPathResult::Float4*)((const U8*)&r + 0x430);
        pOut->m_14 = ResultFloat(r, 0x440);
        if (ResultByte(r, 0x423))
            pOut->m_flags |= 0x40;
        if (ResultByte(r, 0x426))
            pOut->m_flags |= 0x100000;
        if (ResultByte(r, 0x424))
            pOut->m_flags |= 0x20;
        if (ResultByte(r, 0x425))
            pOut->m_flags |= 0x40000;
        if (sub_0898540((void*)&r.field_410) != NULL)
            pOut->m_flags |= 0x08;
    } else {
        pOut->m_00 = 3.40282347e+38f;   // FLT_MAX
        pOut->m_04.m_v[0] = 3.40282347e+38f;
        pOut->m_04.m_v[2] = 0.0f;
        pOut->m_04.m_v[3] = 0.0f;
        pOut->m_14 = 3.40282347e+38f;
    }
}

// @func 0x006dd020 sym=_ZNK22Unk_PostPathfinderData9GetResultEjPPK19Unk_PathFindResults
// Name: 'GetResult' [string-evidence: assert function name].  The raw result of path `index`.
void Unk_PostPathfinderData::GetResult(U32 index, const Unk_PathFindResults** ppOut) const
{
    RECON_ASSERT(index < m_numKickedPaths, "index < m_numKickedPaths", POST_PATHFINDER_FILE, "GetResult", 0x7b);
    RECON_ASSERT(!m_bInProgress, "!m_bInProgress", POST_PATHFINDER_FILE, "GetResult", 0x7c);
    *ppOut = &m_pResults->m_results[index];
}

// @func 0x006dd0e0
// INFERRED: constructor of the parameter block (nav-mesh-util.h, emitted here; also called by
// BeginMultiplePathFind): null poly handles, +0x1f4 = -1.
void sub_06dd0e0(Unk_MultiPathFindParams* self)
{
    SetNullHandle(self->field_040[0]);
    SetNullHandle(self->field_040[1]);
    self->field_1f4 = -1;
    for (U32 i = 0; i < Unk_MultiPathFindParams::kMaxGoals; i++)
        SetNullHandle(self->field_590[i]);
    for (U32 i = 0; i < Unk_MultiPathFindParams::kMaxGoals; i++)
        SetNullHandle(self->field_710[i]);
}
