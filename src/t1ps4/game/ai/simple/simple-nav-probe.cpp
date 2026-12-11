// t1ps4/src/game/ai/simple/simple-nav-probe.cpp (TU 116, 0xfba90..0xfccb6, 12 functions).
// Reconstruction by o55-gai-7.  Path from the assert in GetNavGroupMaskFromSid
// ('c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/simple/simple-nav-probe.cpp').
//
// Nav probing for simple NPCs (SNPC).  A global list of at most 20 blocking XZ segments
// (g_1575a50, the "nav group splines" that simple-npc-manager.cpp adds and removes), each with
// a nav group mask, is tested together with the nav mesh: sub_00fc2f0 moves along the mesh
// (crossing link polys, sub_00fc1c0) and then keeps the nearest segment the move crosses.
// sub_00fc5b0 casts seven such moves around an SNPC (three when a manager flag is set).
//
// Names with image evidence: GetNavGroupMaskFromSid (assert function name).  Everything else is
// a placeholder; layouts and roles are in unk/game-ai.h.  The nav-group string ids are not
// resolved to their texts.
//
// UNRESOLVED: the 4-byte bss object g_1575a30 that the static initialiser clears (no other
// reference); the roles of the SNPC settings floats +0x6c / +0x78 (lengths of the side and
// forward rays); what the angle at locomotion +0xf8 is.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // BoundFrame, Locator, UnkQ_Rotate, UnkQ_InvRotate
#include "unk/process.h"         // Process
#include "unk/nav.h"             // Unk_NavMeshMoveEx, Unk_NavPoly, Unk_NavMesh, sub_08990d0, ...
#include "unk/state-script.h"    // Unk_ScriptPointer, Unk_ScriptPointerGet
#include "unk/game-object.h"     // g_1645f10, sub_0062a50, sub_0062a70
#include "unk/game-faction.h"    // sub_0062aa0
#include "unk/game-ai.h"         // Unk_SnpcNavSegments, g_1575e50, sub_0c6ff60 (simd-vec.h)

#define SIMPLE_NAV_PROBE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/simple/simple-nav-probe.cpp"

// One probe ray of sub_00fc5b0, in nav-mesh space relative to the SNPC: start = pos + x * side +
// z * forward, direction = forward rotated by `angle` degrees about +Y.  The y word is never
// read.  [V rodata 0x109c9f0, 7 entries of 0x10 bytes]
struct Unk_SnpcProbeRay
{
    float x;
    float y;
    float z;
    float angle;
};
static const Unk_SnpcProbeRay s_probeRays[7] = {
    { 0.0f, 0.0f, 0.0f,  15.0f },
    { 0.0f, 0.0f, 0.0f,   0.0f },
    { 0.0f, 0.0f, 0.0f, -15.0f },
    { 0.0f, 0.0f, 0.0f,  90.0f },
    {-1.0f, 0.0f, 3.0f,  90.0f },
    { 0.0f, 0.0f, 0.0f, -90.0f },
    { 1.0f, 0.0f, 3.0f, -90.0f },
};

// Statics (rip-relative access: internal).  g_1575a40 is a zero vector set by the static
// initialiser and read by every segment test.
static U32      s_1575a30;     // UNRESOLVED: cleared by the static initialiser, never read
static Unk_Vec4 s_1575a40;     // zero

// @func 0x00fba90
// Nav group string id -> mask bit.  The assert message formats the id's text, which the release
// build replaces with "" (the formatter receives an empty literal).
U32 GetNavGroupMaskFromSid(StringId32 sid)
{
    switch (sid) {
    case 0xeb9c1025u: return 1;
    case 0x2d591c30u: return 2;
    case 0x819c2f33u: return 3;
    case 0x57237549u: return 4;
    }
    RECON_ASSERTF(false, "false", SIMPLE_NAV_PROBE_FILE, "GetNavGroupMaskFromSid", 0x3f,
                  "Unknown nav group id '%s'", "");
    return 0;
}

// @func 0x00fbb50
// Nav group mask of a faction: 1 for the faction of sub_0062aa0, 2 for that of sub_0062a70,
// otherwise 4 when the faction table relates it (sub_07ce520) to the faction of sub_0062a50,
// else 1.  INFERRED role.
U32 sub_00fbb50(U8 factionId)
{
    if (sub_0062aa0() == factionId)
        return 1;
    if (sub_0062a70() == factionId)
        return 2;
    return g_1645f10.sub_07ce520(factionId, sub_0062a50()) ? 4 : 1;
}

// @func 0x00fbbb0
bool Unk_SnpcNavSegments::sub_00fbbb0(const Unk_Vec4& p0, const Unk_Vec4& p1, U8 mask)
{
    U32 i = m_count;
    if (i >= kMaxSegments)
        return false;
    m_segs[i].m_p0 = p0;
    m_segs[i].m_p1 = p1;
    // XZ direction crossed with +Y (the cross product reduced by the compiler), normalised.
    const __m128 zero = _mm_setzero_ps();
    __m128 d = _mm_blend_ps(_mm_sub_ps(p1.m, p0.m), zero, 0xa);
    __m128 t = _mm_sub_ps(_mm_mul_ps(d, _mm_set_ps(0.0f, 0.0f, 0.0f, 1.0f)),
                          _mm_mul_ps(_mm_permute_ps(d, 9), _mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f)));
    __m128 n = _mm_permute_ps(t, 9);
    m_segs[i].m_normal = UnkV_NormalizeOr(n, UnkV_Dot3(n, n), zero);
    m_masks[i] = mask;
    m_count = i + 1;
    return true;
}

// @func 0x00fbc90
// Removes the first segment with this mask whose ends are both within 0.1 of p0 / p1 (squared
// distance minus 0.01 tested through its sign bits); the last segment moves into its slot.
bool Unk_SnpcNavSegments::sub_00fbc90(const Unk_Vec4& p0, const Unk_Vec4& p1, U8 mask)
{
    U32 count = m_count;
    for (U32 i = 0; i < count; i++) {
        if (m_masks[i] != mask)
            continue;
        __m128 d0 = _mm_sub_ps(p0.m, m_segs[i].m_p0.m);
        if (_mm_movemask_ps(_mm_sub_ps(UnkV_Dot3(d0, d0), _mm_set1_ps(0.01f))) == 0)
            continue;
        __m128 d1 = _mm_sub_ps(p1.m, m_segs[i].m_p1.m);
        if (_mm_movemask_ps(_mm_sub_ps(UnkV_Dot3(d1, d1), _mm_set1_ps(0.01f))) == 0)
            continue;
        m_count = --count;
        if (i != count) {
            m_segs[i] = m_segs[count];
            m_masks[i] = m_masks[count];
        }
        return true;
    }
    return false;
}

// @func 0x00fbd80
// Does the move `move` from `pos` cross the segment from its front side?  The plane distance
// along the normal must be in [0, n.move) and the hit point must project inside [0, 1) of the
// segment.  On success *pOutMove (optional) is the move shortened to the hit.
bool sub_00fbd80(const Unk_SnpcNavSegment* pSeg, const Unk_Vec4& pos, const Unk_Vec4& move,
                 Unk_Vec4* pOutMove)
{
    __m128 n = pSeg->m_normal.m;
    __m128 m = move.m;
    __m128 denom = UnkV_Dot3(n, m);
    if (!UnkV_AllTrue(_mm_cmplt_ps(s_1575a40.m, denom)))
        return false;
    __m128 p0 = pSeg->m_p0.m;
    __m128 o = pos.m;
    __m128 num = UnkV_Dot3(n, _mm_sub_ps(p0, o));
    if (!UnkV_AllTrue(_mm_cmplt_ps(num, denom)))
        return false;
    if (!UnkV_AllTrue(_mm_cmple_ps(s_1575a40.m, num)))
        return false;
    __m128 t = _mm_max_ps(s_1575a40.m, _mm_mul_ps(num, UnkV_RecipNR(denom)));
    __m128 delta = _mm_mul_ps(m, t);
    __m128 hit = _mm_add_ps(o, delta);
    __m128 edge = _mm_sub_ps(pSeg->m_p1.m, p0);
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3(edge, edge));
    __m128 u = _mm_mul_ps(UnkV_Dot3(edge, _mm_sub_ps(hit, p0)), UnkV_RecipNR(_mm_mul_ps(len, len)));
    if (!UnkV_AllTrue(_mm_cmple_ps(_mm_setzero_ps(), u)))
        return false;
    if (!UnkV_AllTrue(_mm_cmplt_ps(u, _mm_set1_ps(1.0f))))
        return false;
    if (pOutMove)
        *pOutMove = delta;
    return true;
}

// @func 0x00fbf30
// XZ move against the segments of the mask only (no nav mesh): the nearest crossed segment
// stops the move.
void Unk_SnpcNavSegments::sub_00fbf30(Unk_NavMeshMoveEx* pMove, U32 mask) const
{
    pMove->m_pPoly = NULL;
    pMove->m_hit = 0;
    pMove->m_iEdge = -1;
    pMove->m_edge0 = _mm_setzero_ps();
    pMove->m_edge1 = _mm_setzero_ps();
    pMove->m_normal = _mm_setzero_ps();
    const __m128 moveXz = _mm_blend_ps(_mm_setzero_ps(), pMove->m_move.m, 5);
    const Unk_Vec4 pos = pMove->m_start;
    Unk_Vec4 move = moveXz;
    I32 best = -1;
    for (U64 i = 0; i < m_count; i++) {
        if ((m_masks[i] & mask) && sub_00fbd80(&m_segs[i], pos, move, &move))
            best = (I32)i;
    }
    if (best != -1) {
        pMove->m_end = _mm_add_ps(move.m, pos.m);
        pMove->m_normal = _mm_sub_ps(_mm_setzero_ps(), m_segs[best].m_normal.m);
        pMove->m_hit = 1;
        pMove->m_iEdge = best;
        pMove->m_edge0 = m_segs[best].m_p0;
        pMove->m_edge1 = m_segs[best].m_p1;
        return;
    }
    pMove->m_end = _mm_add_ps(pos.m, moveXz);
}

// @func 0x00fc1a0
// Empty (called on g_1575a50 by simple-npc-manager.cpp 0xfda30 when a debug flag is set).
void Unk_SnpcNavSegments::sub_00fc1a0() const
{
}

// @func 0x00fc1b0
void sub_00fc1b0(Unk_NavMeshMoveEx* pMove, const Unk_NavMesh* pMesh)
{
    sub_00fc1c0(pMove, pMesh);
}

// @func 0x00fc1c0
// Nav move in parent space; when it stops on a link poly (flag 0x20) the rest of the move
// continues from the linked poly in its mesh, and that result replaces this one.
void sub_00fc1c0(Unk_NavMeshMoveEx* pMove, const Unk_NavMesh* pMesh)
{
    pMove->m_pPoly = NULL;
    sub_089d9d0(pMesh, pMove);
    if (pMove->m_hit && pMove->m_pPoly && (pMove->m_pPoly->m_flags61 & 0x20)) {
        const Unk_NavPoly* pLinked = sub_089bdc0(pMove->m_pPoly);
        if (pLinked) {
            Unk_NavMeshMoveEx next = *pMove;
            next.m_start = pMove->m_end;
            next.m_move = _mm_sub_ps(_mm_add_ps(pMove->m_start.m, pMove->m_move.m), pMove->m_end.m);
            next.m_pStartPoly = pLinked;
            next.m_pPoly = NULL;
            Unk_NavMeshHandle hMesh;
            hMesh.m_id = pLinked->m_meshId;
            sub_00fc1c0(&next, sub_08990d0(&hMesh));
            pMove->m_end = next.m_end;
            pMove->m_hit = next.m_hit;
            pMove->m_normal = next.m_normal;
            pMove->m_pPoly = next.m_pPoly;
            pMove->m_iEdge = next.m_iEdge;
            pMove->m_edge0 = next.m_edge0;
            pMove->m_edge1 = next.m_edge1;
        }
    }
}

// @func 0x00fc2f0
// Nav move (sub_00fc1c0), then the global segments of the mask: the nearest crossed segment
// replaces the result when there was no nav hit or when it is nearer than the nav hit.
void sub_00fc2f0(Unk_NavMeshMoveEx* pMove, const Unk_NavMesh* pMesh, U32 mask)
{
    sub_00fc1c0(pMove, pMesh);
    Unk_SnpcNavSegments* pList = &g_1575a50;
    U64 count = pList->m_count;
    if (count == 0)
        return;
    const Unk_Vec4 pos = pMove->m_start;
    Unk_Vec4 move = _mm_blend_ps(_mm_setzero_ps(), pMove->m_move.m, 5);
    I32 best = -1;
    for (U64 i = 0; i != count; i++) {
        if ((pList->m_masks[i] & mask) && sub_00fbd80(&pList->m_segs[i], pos, move, &move))
            best = (I32)i;
    }
    if (best == -1)
        return;
    const __m128 end = _mm_add_ps(pos.m, move.m);
    const __m128 normal = _mm_sub_ps(_mm_setzero_ps(), pList->m_segs[best].m_normal.m);
    const Unk_Vec4 edge0 = pList->m_segs[best].m_p0;
    const Unk_Vec4 edge1 = pList->m_segs[best].m_p1;
    if (pMove->m_hit) {
        __m128 dOld = _mm_sub_ps(pos.m, pMove->m_end.m);
        __m128 dNew = _mm_sub_ps(pos.m, end);
        if (!UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(dNew, dNew), UnkV_Dot3(dOld, dOld))))
            return;
    }
    pMove->m_end = end;
    pMove->m_hit = 1;
    pMove->m_normal = normal;
    pMove->m_pPoly = NULL;
    pMove->m_iEdge = best;
    pMove->m_edge0 = edge0;
    pMove->m_edge1 = edge1;
}

// @func 0x00fc5b0
// Seven probe moves around a simple NPC (three when byte +0x33 of g_1575e50 is set), cast in the
// space of the mesh of the SNPC's poly (+0x868) and returned in world space.  Rays 0..2 use the
// settings length +0x78, the others +0x6c; rays 4 and 6 start without a poly.  False when the
// SNPC has no poly.  The settings are the script symbol at +0x3e0; the nav group mask is +0x420.
bool sub_00fc5b0(Process* pSnpc, Unk_SnpcProbeResult* pOut, bool debugDraw)
{
    U8* const pBase = (U8*)pSnpc;
    for (int i = 0; i < 7; i++)
        pOut[i].m_hit = false;
    const Unk_NavPoly* pPoly = sub_08991d0((const NavPolyHandle*)(pBase + 0x868));
    if (!pPoly)
        return false;
    const U8* pSettings = (const U8*)Unk_ScriptPointerGet((Unk_ScriptPointer*)(pBase + 0x3e0));
    const Unk_Vec4 posWs = ((BoundFrame*)(pBase + 0xd0))->GetLocatorWs().m_pos;
    void* pLoco = sub_00eda50(pSnpc);
    const Unk_Vec4 rot = sub_00e5180((const float*)((U8*)pLoco + 0xf8));
    Unk_NavMeshHandle hMesh;
    hMesh.m_id = pPoly->m_meshId;
    const Unk_NavMesh* pMesh = sub_08990d0(&hMesh);

    const __m128 meshRot = pMesh->m_locator.m_rot.m;
    const __m128 posLs = UnkQ_InvRotate(meshRot, _mm_sub_ps(posWs.m, pMesh->m_locator.m_pos.m));
    const __m128 fwd = UnkQ_InvRotate(meshRot, rot.m);
    const __m128 negX = _mm_sub_ps(_mm_setzero_ps(), UnkV_Splat0(fwd));
    if (!g_167b408[0] && debugDraw) {
        const Unk_Vec4 colour0 = _mm_set_ps(1.0f, 1.0f, 1.0f, 0.0f);
        const Unk_Vec4 colour1 = _mm_set_ps(1.0f, 1.0f, 0.0f, 0.0f);
        sub_08841c0(pPoly, colour0, colour1, 0.0f);
    }
    const __m128 lenFwd = _mm_set1_ps(*(const float*)(pSettings + 0x78));
    const __m128 lenSide = _mm_set1_ps(*(const float*)(pSettings + 0x6c));
    const __m128 side = _mm_unpackhi_ps(_mm_blend_ps(fwd, negX, 8), _mm_permute_ps(fwd, 0x54));
    const __m128 base = _mm_sub_ps(posLs, _mm_mul_ps(fwd, _mm_set1_ps(0.1f)));

    Unk_NavMeshMoveEx move;
    move.m_start = _mm_setzero_ps();
    move.m_move = _mm_setzero_ps();
    move.m_pStartPoly = NULL;
    move.m_iEdge = -1;
    const U32 count = g_1575e50[0x33] ? 3 : 7;

    Unk_SnpcProbeResult* pRes = pOut;
    for (U64 i = 0; i != count; i++, pRes++) {
        const Unk_SnpcProbeRay& ray = s_probeRays[i];
        move.m_start = _mm_add_ps(_mm_add_ps(_mm_mul_ps(fwd, _mm_set1_ps(ray.z)),
                                             _mm_mul_ps(_mm_set1_ps(ray.x), side)), base);
        const Unk_Vec4 v = _mm_mul_ps(fwd, i < 3 ? lenFwd : lenSide);
        const Unk_Vec4 up = _mm_set_ps(0.0f, 0.0f, 1.0f, 0.0f);
        const Unk_Vec4 angle = _mm_mul_ps(_mm_set1_ps(ray.angle), _mm_set1_ps(0.0174532924f));
        // sub_0c6ff60 reads the first lane of the splatted angle vector.
        move.m_move = sub_0c6ff60(v, up, *(const float*)&angle);
        move.m_pStartPoly = (i == 4 || i == 6) ? NULL : pPoly;
        pRes->m_start = _mm_add_ps(UnkQ_Rotate(pMesh->m_locator.m_rot.m, move.m_start.m),
                                   pMesh->m_locator.m_pos.m);
        pRes->m_move = UnkQ_Rotate(pMesh->m_locator.m_rot.m, move.m_move.m);
        sub_00fc2f0(&move, pMesh, *(const U32*)(pBase + 0x420));
        if (move.m_hit) {
            pRes->m_hit = true;
            const __m128 q = pMesh->m_locator.m_rot.m;
            pRes->m_normal = UnkQ_Rotate(q, move.m_normal.m);
            pRes->m_end = _mm_add_ps(UnkQ_Rotate(q, move.m_end.m), pMesh->m_locator.m_pos.m);
            pRes->m_pPoly = move.m_pPoly;
            pRes->m_iEdge = move.m_iEdge;
            pRes->m_edge0 = _mm_add_ps(UnkQ_Rotate(q, move.m_edge0.m), pMesh->m_locator.m_pos.m);
            pRes->m_edge1 = _mm_add_ps(UnkQ_Rotate(q, move.m_edge1.m), pMesh->m_locator.m_pos.m);
            if (debugDraw && move.m_pPoly && !g_167b408[0]) {
                const Unk_Vec4 colour0 = _mm_set_ps(1.0f, 1.0f, 0.0f, 1.0f);
                const Unk_Vec4 colour1 = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                sub_08841c0(move.m_pPoly, colour0, colour1, 0.0f);
            }
        } else {
            pRes->m_hit = false;
        }
    }
    return true;
}

// @func 0x00fcc80 sym=_GLOBAL__sub_I_simple_nav_probe.cpp
// Static initialiser: clears s_1575a30 and the zero vector s_1575a40, then constructs the
// segment list (count 0, masks cleared).  The helper struct reproduces the first two stores;
// the original declarations of those two objects are UNRESOLVED.
static struct Unk_Init116
{
    Unk_Init116()
    {
        s_1575a30 = 0;
        s_1575a40 = _mm_setzero_ps();
    }
} s_init116;

Unk_SnpcNavSegments::Unk_SnpcNavSegments()
{
    m_count = 0;
    memset(m_masks, 0, sizeof(m_masks));
}

Unk_SnpcNavSegments g_1575a50;
