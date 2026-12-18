// shared/src/gamelib/gameplay/nav/nav-control.cpp (TU 902, 0x89df80..0x8a0071, 48 functions;
// all 48 reconstructed here).  Reconstruction by o55-nav-8 (0x89e040, 0x89f300, 0x89ff00 by
// o55-nav-9).
// Path from the assert file string (SetPathYThreshold).
//
// Unk_NavControl (unk/nav.h): the 0x90-byte navigation state NavCharacter allocates
// (0x867c0b).  It holds the current nav mesh handle (the mesh's +0x10c use count is raised
// while it is selected), the current poly, the path search settings (y threshold, bind
// spawner id, radius class) and the character's NavMap (+0x80), whose four bit grids
// (+0x0000, +0x0e20, +0x1c40, +0x2a60) are ray-cast or sampled here.
//
// Radius classes: a .data table g_1520870[g_1520898] of radii in map cells; the class of a
// radius is the last entry not above it (8 when none).  The path radius stored at +0x24 is
// the class radius plus half a cell diagonal (0.707105 cells).
//
// Names with image evidence: SetPathYThreshold (assert function name).
//
// Added mesh selection, nav-map job setup and static path search. Uses
// the parameter view shared with NPC snapshots (Unk_089faf0 in nav.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/nav.h"
#include "unk/ndlib-util.h"   // Unk_Bitmap2dRay
#include "unk/simd-vec.h"

typedef uint8_t  U8;
typedef uint16_t U16;
typedef int32_t  I32;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_CONTROL_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-control.cpp"

// One of the NavMap's four bit grids (0xe20 bytes each from +0x0000; nav.h keeps the region
// as pad_0000).
static inline const U64* MapBits(const NavMap* pMap, U32 index)
{
    return (const U64*)(pMap->pad_0000 + index * 0xe20);
}

// Radius class of a radius in cells: the last table entry not above it, 8 when none.
static inline U32 RadiusClass(float cells)
{
    U32 result = 8;
    for (int64_t i = 1; i < g_1520898; i++) {
        if (g_1520870[i] > cells) {
            result = (U32)(i - 1);
            break;
        }
    }
    return result;
}

// Mesh use count (+0x10c, capped by +0x10e).
static inline void ReleaseMesh(Unk_NavMesh* pMesh)
{
    if (pMesh->field_10c)
        pMesh->field_10c--;
}

static inline void AddRefMesh(Unk_NavMesh* pMesh)
{
    if (pMesh->field_10c < pMesh->field_10e)
        pMesh->field_10c++;
}

// @func 0x0089df80
// INFERRED: constructor.
Unk_NavControl::Unk_NavControl()
{
    m_hPoly.m_index = 0;
    const Unk_NavId kNullId = { 0, 0, 0 };
    m_hMesh.m_id = kNullId;
    m_hPoly.m_iPoly = 0;
    m_hPoly.m_unique = 0;
    field_60 = 0;
    field_68 = 0;
    field_70 = 0;
    field_78 = 0;
    m_pNavMap = NULL;
    m_meshLevelNameId = 0;
    m_pathYThreshold = 2.0f;
    field_1c = 3.0f;
    field_20 = 0.0f;
    field_24 = 0.0f;
    field_35_0 = 1;
    field_28 = g_1133080;
    field_58 = 0.0f;
    field_54 = 0;
    field_2c = 0xffffffff;
    field_30 = 0xffffffff;
    field_34 = 0;
    field_35_1 = 1;
    field_35_2 = 0;
    field_38 = 0;
    field_40 = Unk_Vec4(_mm_setzero_ps());
    const Unk_NavControlFlags kZero = { 0, 0, 0 };
    m_flags = kZero;
    m_flags.m_bits = 0x71;
    m_flags.field_2 = 0;
}

// @func 0x0089e040
// INFERRED: relocation: lets the NavMap relocate itself (0x886c90, empty), then moves the
// NavMap pointer when it lies in [lo, hi).
void Unk_NavControl::sub_089e040(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pNavMap)
        sub_0886c90(m_pNavMap, delta, lo, hi);
    char* q = (char*)m_pNavMap;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pNavMap = (NavMap*)(q + delta);
}

// @func 0x0089e0a0
// INFERRED: selects a mesh: releases the old mesh's use count, takes one on the new mesh and
// copies its name ids.
void Unk_NavControl::sub_089e0a0(Unk_NavMesh* pMesh)
{
    if (Unk_NavMesh* pOld = sub_08990d0(&m_hMesh))
        ReleaseMesh(pOld);
    Unk_NavMeshHandle h;
    sub_08990b0(&h, pMesh);
    m_hMesh = h;
    if (pMesh) {
        AddRefMesh(pMesh);
        m_meshLevelNameId = pMesh->m_levelNameId;
        m_meshNameId = pMesh->m_nameId;
    } else {
        m_meshNameId = 0;
        m_meshLevelNameId = 0;
    }
}

// @func 0x0089e130
// Empty, no callers.
void sub_089e130()
{
}

// @func 0x0089e140
// INFERRED: true when the segment from-to crosses map grid 3 without a hit (ray result 4).
bool Unk_NavControl::sub_089e140(const Unk_Vec4& from, const Unk_Vec4& to) const
{
    // Q14: the map pointer is read before the ray is filled, as in the original
    const NavMap* pMap = m_pNavMap;
    Unk_Bitmap2dRay ray;
    _mm_storeu_ps(ray.origin, from.m);
    _mm_storeu_ps(ray.dir, _mm_sub_ps(to.m, from.m));
    pMap->sub_08aba30(MapBits(pMap, 3), &ray, false);
    return (ray.result & 0x7f) == 4;
}

// @func 0x0089e190
// INFERRED: no mesh selected but a mesh name is still recorded.
bool Unk_NavControl::sub_089e190() const
{
    if (sub_08990d0(&m_hMesh))
        return false;
    return m_meshNameId != 0;
}

// @func 0x0089e1c0
void Unk_NavControl::sub_089e1c0(NavMap* pMap)
{
    m_pNavMap = pMap;
}

// @func 0x0089e1d0
// INFERRED: selects a mesh (sub_089e0a0, inlined) and clears the poly.
void Unk_NavControl::sub_089e1d0(Unk_NavMesh* pMesh)
{
    sub_089e0a0(pMesh);
    m_hPoly = NavPolyHandle(NULL).m_id;
}

// @func 0x0089e270
// INFERRED: selects a poly and its mesh.
void Unk_NavControl::sub_089e270(const Unk_NavPoly* pPoly)
{
    m_hPoly = NavPolyHandle(pPoly).m_id;
    // UNRESOLVED: +0x14 is cleared here before the mesh is selected (it is rewritten below).
    m_meshLevelNameId = 0;
    Unk_NavMesh* pMesh = NULL;
    if (pPoly) {
        Unk_NavMeshHandle h;
        h.m_id = pPoly->m_meshId;
        pMesh = sub_08990d0(&h);
    }
    sub_089e0a0(pMesh);
}

// @func 0x0089e340
// Name: SetPathYThreshold [string-evidence: assert function name].
void Unk_NavControl::SetPathYThreshold(float thresh)
{
    RECON_ASSERT(thresh > 0.f, "thresh > 0.f", NAV_CONTROL_FILE, "SetPathYThreshold", 0xa7);
    m_pathYThreshold = thresh;
}

// @func 0x0089e3a0
void Unk_NavControl::sub_089e3a0(float f)
{
    field_1c = f;
}

// @func 0x0089e3b0
void Unk_NavControl::sub_089e3b0(float f)
{
    field_20 = f;
}

// @func 0x0089e3c0
// INFERRED: radius class of a world radius.
I32 Unk_NavControl::sub_089e3c0(float radius) const
{
    return RadiusClass(radius / m_pNavMap->m_cellSize);
}

// @func 0x0089e410
// INFERRED: the radius `down` classes below the first class above `radius` (clamped at class
// 0); the radius itself when no class is above it.
float Unk_NavControl::sub_089e410(float radius, I32 down) const
{
    const float cellSize = m_pNavMap->m_cellSize;
    const float cells = radius / cellSize;
    float result = radius;
    for (I32 i = 1; i < g_1520898; i++) {
        if (g_1520870[i] > cells) {
            I32 j = i - down;
            if (j < 0)
                j = 0;
            result = cellSize * g_1520870[j];
            break;
        }
    }
    return result;
}

// @func 0x0089e470
// INFERRED: class radius plus half a cell diagonal.
float Unk_NavControl::sub_089e470(float radius) const
{
    const float cellSize = m_pNavMap->m_cellSize;
    const U32 index = RadiusClass(radius / cellSize);
    const float r = cellSize * g_1520870[index];
    return (float)(cellSize * 0.707105) + (r + 0.0f);
}

// @func 0x0089e500
// INFERRED: sets the radius, its class and the path radius (needs a NavMap).
void Unk_NavControl::sub_089e500(float radius)
{
    if (!m_pNavMap)
        return;
    field_58 = radius;
    field_54 = sub_089e3c0(radius);
    field_24 = sub_089e470(radius);
}

// @func 0x0089e5e0
// INFERRED: sets the radius of a class (clamped to the last class).
void Unk_NavControl::sub_089e5e0(I32 index)
{
    if (!m_pNavMap)
        return;
    const I32 last = g_1520898 - 1;
    sub_089e500(m_pNavMap->m_cellSize * g_1520870[last > index ? index : last]);
}

// @func 0x0089ebc0
void Unk_NavControl::sub_089ebc0(const Unk_NavControlFlags& flags)
{
    m_flags = flags;
}

// @func 0x0089f110
// INFERRED: polys reachable from pos within radius (at most 255), synchronous search on the
// current mesh with this control's settings.
U32 Unk_NavControl::sub_089f110(const Unk_Vec4& pos, NavPolyHandle* pOut, U32 maxOut, float radius) const
{
    Unk_ReachablePolysParams params;
    Unk_NavMeshHandle h;
    Unk_Vec4 positions[255];        // 255 entries: frame 0x1060 [V 0x89f11b], count clamped to 0xff
    sub_08990b0(&h, sub_08990d0(&m_hMesh));
    params.field_00 = pos;
    params.m_radius = radius;
    params.field_18 = 1000.0f;
    params.field_20[0] = h.m_id;
    params.field_20[1].m_index = 0;
    params.field_20[1].m_iPoly = 0;
    params.field_20[1].m_unique = 0;
    params.field_40 = 0;
    params.field_44 = 0xffbbbbbb;
    params.m_yThreshold = m_pathYThreshold;
    params.field_30 = field_28;
    params.field_34 = field_2c;
    params.field_38 = field_30;
    params.field_3c = 1u << field_34;
    return sub_088dd00(pOut, positions, maxOut > 0xff ? 0xff : maxOut, &params);
}

// @func 0x0089f1f0
// INFERRED: runs sub_089ebd0 with bit 14 of the flags cleared (restored afterwards), then
// waits for the NavMap job.
void Unk_NavControl::sub_089f1f0(void* p1)
{
    if (!m_pNavMap)
        return;
    const U16 saved = m_flags.m_bits;
    m_flags.m_bits = saved & 0xbfff;
    Unk_NavMeshHandle h;
    sub_08990b0(&h, NULL);
    sub_089ebd0(p1, NULL, NULL, NULL, 0, &h);
    m_flags.m_bits = (saved & 0x4000) | (m_flags.m_bits & 0xbfff);
    m_pNavMap->sub_0886c60();
}

// @func 0x0089f280
// INFERRED: sub_089f1f0 without restoring bit 14 or waiting.
void Unk_NavControl::sub_089f280(void* p1)
{
    if (!m_pNavMap)
        return;
    m_flags.m_bits &= 0xbfff;
    Unk_NavMeshHandle h;
    sub_08990b0(&h, NULL);
    sub_089ebd0(p1, NULL, NULL, NULL, 0, &h);
}

// @func 0x0089f2e0
// INFERRED: waits for the NavMap job.
void Unk_NavControl::sub_089f2e0()
{
    if (m_pNavMap)
        m_pNavMap->sub_0886c60();
}

// @func 0x0089f300
// INFERRED: waits for the NavMap job and copies its result path; false without a NavMap.
bool Unk_NavControl::sub_089f300(Unk_NavMapPath* pOut)
{
    if (!m_pNavMap)
        return false;
    return m_pNavMap->sub_0886e10(pOut);
}

// @func 0x0089f320
// INFERRED: the nearest point of the current mesh within 1.0 of pos (pos itself without a
// mesh or poly).
Unk_Vec4 Unk_NavControl::sub_089f320(const Unk_Vec4& pos) const
{
    Unk_Vec4 result = pos;
    if (const Unk_NavMesh* pMesh = sub_08990d0(&m_hMesh)) {
        Unk_NavMeshProbe probe;
        probe.m_pos = pos;
        probe.m_radius = 1.0f;
        sub_089da70(pMesh, &probe);
        if (probe.m_pPoly)
            result = probe.m_nearest;
    }
    return result;
}

// Action-pack search parameters around pos with this control's settings.
// The mesh handle is a local of each caller, below params in the frame [V 0x89f4a5].
static inline void InitApSearch(Unk_ApSearchParams& params, Unk_NavMeshHandle& h, const Unk_NavControl* self,
                                const Unk_Vec4& pos, float radius)
{
    sub_08990b0(&h, sub_08990d0(&self->m_hMesh));
    params.m_pos = pos;
    params.m_radius = radius;
    params.field_18 = 1000.0f;
    params.m_hMesh = h;
    params.field_28.m_index = 0;
    params.field_28.m_iPoly = 0;
    params.field_28.m_unique = 0;
    params.field_40 = 0;
    params.field_44 = 0xffbbbbbb;
    params.m_yThreshold = self->m_pathYThreshold;
    params.field_30 = self->field_28;
    params.field_34 = self->field_2c;
    params.field_38 = self->field_30;
    params.field_3c = 1u << self->field_34;
}

// @func 0x0089f3a0
// INFERRED: reachable action packs of the types in typeMask.
U32 Unk_NavControl::sub_089f3a0(const Unk_Vec4& pos, U32 typeMask, Unk_ActionPack** pOut, U32 maxOut,
                                float radius) const
{
    Unk_ApSearchParams params;
    Unk_NavMeshHandle h;
    InitApSearch(params, h, this, pos, radius);
    params.m_typeMask = typeMask;
    params.m_offsetY = field_24;
    return sub_0885ef0(pOut, maxOut, &params);
}

// @func 0x0089f480
// INFERRED: reachable action packs of any type.
U32 Unk_NavControl::sub_089f480(const Unk_Vec4& pos, Unk_ActionPack** pOut, U32 maxOut, float radius) const
{
    Unk_ApSearchParams params;
    Unk_NavMeshHandle h;
    InitApSearch(params, h, this, pos, radius);
    params.m_typeMask = 0xffffffff;
    params.m_offsetY = field_24;
    return sub_0885ef0(pOut, maxOut, &params);
}

// @func 0x0089f550
// INFERRED: reachable action packs of one type.
U32 Unk_NavControl::sub_089f550(const Unk_Vec4& pos, U32 type, Unk_ActionPack** pOut, U32 maxOut,
                                float radius) const
{
    const U32 typeMask = 1u << type;
    Unk_ApSearchParams params;
    Unk_NavMeshHandle h;
    InitApSearch(params, h, this, pos, radius);
    params.m_typeMask = typeMask;
    params.m_offsetY = field_24;
    return sub_0885ef0(pOut, maxOut, &params);
}

// @func 0x0089f640
// Empty, no callers.
void sub_089f640()
{
}

// @func 0x0089f650
// Empty, no callers.
void sub_089f650()
{
}

// @func 0x0089f660
// Empty, no callers.
void sub_089f660()
{
}

// @func 0x0089f670
// INFERRED: true when the segment crosses map grid 1 without a hit.
bool Unk_NavControl::sub_089f670(const Unk_Vec4& from, const Unk_Vec4& to) const
{
    // Q14: the map pointer is read before the ray is filled, as in the original
    const NavMap* pMap = m_pNavMap;
    Unk_Bitmap2dRay ray;
    _mm_storeu_ps(ray.origin, from.m);
    _mm_storeu_ps(ray.dir, _mm_sub_ps(to.m, from.m));
    pMap->sub_08aba30(MapBits(pMap, 1), &ray, false);
    return (ray.result & 0x7f) == 4;
}

// @func 0x0089f6c0
// INFERRED: true when the segment crosses map grid 0 without a hit.
bool Unk_NavControl::sub_089f6c0(const Unk_Vec4& from, const Unk_Vec4& to) const
{
    // Q14: the map pointer is read before the ray is filled, as in the original
    const NavMap* pMap = m_pNavMap;
    Unk_Bitmap2dRay ray;
    _mm_storeu_ps(ray.origin, from.m);
    _mm_storeu_ps(ray.dir, _mm_sub_ps(to.m, from.m));
    pMap->sub_08aba30(MapBits(pMap, 0), &ray, false);
    return (ray.result & 0x7f) == 4;
}

// @func 0x0089f710
// INFERRED: true when the segment crosses (~grid 0 & grid 1) without a hit.
bool Unk_NavControl::sub_089f710(const Unk_Vec4& from, const Unk_Vec4& to) const
{
    const NavMap* pMap = m_pNavMap;
    U64 bits[0x1c4];
    const U64* pBits0 = MapBits(pMap, 0);
    for (U32 i = 0; i < 0x1c4; i++)
        bits[i] = ~pBits0[i];
    const U64* pBits1 = MapBits(pMap, 1);
    for (U32 i = 0; i < 0x1c4; i++)
        bits[i] &= pBits1[i];
    Unk_Bitmap2dRay ray;
    _mm_storeu_ps(ray.origin, from.m);
    _mm_storeu_ps(ray.dir, _mm_sub_ps(to.m, from.m));
    pMap->sub_08aba30(bits, &ray, false);
    return (ray.result & 0x7f) == 4;
}

// @func 0x0089f8f0
// No callers.  UNRESOLVED: return type (eax cleared).
U32 sub_089f8f0()
{
    return 0;
}

// @func 0x0089f900
// INFERRED: the grid 1 bit of the cell at pos (false outside the map).
bool Unk_NavControl::sub_089f900(const Unk_Vec4& pos) const
{
    I32 cell = -1;
    if (!m_pNavMap)
        return false;
    if (!m_pNavMap->sub_08ab8a0(pos, &cell))
        return false;
    const U64* pBits = MapBits(m_pNavMap, 1);   // Q14: grid first, matching the register order
    const U64 c = (U32)cell;
    return (pBits[c >> 6] >> (c & 63)) & 1;
}

// @func 0x0089f960
// INFERRED: the grid 0 bit of the cell at pos (false outside the map).
bool Unk_NavControl::sub_089f960(const Unk_Vec4& pos) const
{
    I32 cell = -1;
    if (!m_pNavMap)
        return false;
    if (!m_pNavMap->sub_08ab8a0(pos, &cell))
        return false;
    const U64* pBits = MapBits(m_pNavMap, 0);   // Q14: grid first, matching the register order
    const U64 c = (U32)cell;
    return (pBits[c >> 6] >> (c & 63)) & 1;
}

// @func 0x0089f9c0
// INFERRED: nearest point of map grid 1 to pos within radius; keeps pos's y.
bool Unk_NavControl::sub_089f9c0(const Unk_Vec4& pos, Unk_Vec4* pOut, float radius) const
{
    if (!m_pNavMap)
        return false;
    if (!m_pNavMap->sub_08abe60(MapBits(m_pNavMap, 1), pos, pOut, radius))
        return false;
    pOut->m = _mm_blend_ps(pOut->m, pos.m, 2);
    return true;
}

// @func 0x0089fa10
// INFERRED: nearest point of map grid 0 to pos within radius; keeps pos's y.
bool Unk_NavControl::sub_089fa10(const Unk_Vec4& pos, Unk_Vec4* pOut, float radius) const
{
    if (!m_pNavMap)
        return false;
    if (!m_pNavMap->sub_08abe60(MapBits(m_pNavMap, 0), pos, pOut, radius))
        return false;
    pOut->m = _mm_blend_ps(pOut->m, pos.m, 2);
    return true;
}

// @func 0x0089fa60
void Unk_NavControl::sub_089fa60(Unk_Bitmap2dRay* pRay) const
{
    if (m_pNavMap)
        m_pNavMap->sub_08aba30(MapBits(m_pNavMap, 1), pRay, false);
}

// @func 0x0089fa90
void Unk_NavControl::sub_089fa90(Unk_Bitmap2dRay* pRay) const
{
    if (m_pNavMap)
        m_pNavMap->sub_08aba30(MapBits(m_pNavMap, 0), pRay, false);
}

// @func 0x0089fab0
void Unk_NavControl::sub_089fab0(Unk_Bitmap2dRay* pRay) const
{
    if (m_pNavMap)
        m_pNavMap->ProbeReentrantPs(MapBits(m_pNavMap, 0), pRay);
}

// @func 0x0089fad0
void Unk_NavControl::sub_089fad0(Unk_Bitmap2dRay* pRay) const
{
    if (m_pNavMap)
        m_pNavMap->ProbeReentrantPs(MapBits(m_pNavMap, 1), pRay);
}

// @func 0x0089ff00
// INFERRED: waits for a static path search and copies its results out; returns the copied
// +0x421 flag (false when there is no search).  `this` is not read.
bool Unk_NavControl::sub_089ff00(Unk_PathFindResults* pResults, Unk_PathFindResults* pOut) const
{
    if (!pResults)
        return false;
    sub_0899850(pResults);
    *pOut = *pResults;
    return pOut->field_421 != 0;
}

// Reconstruction by player8.
#include "unk/player-tu0902-extra.h"

using namespace ControlDetail;

// @func 0x00089e6d0
void sub_089e6d0(Unk_NavControl* control, const Unk_Vec4* pos, Unk_NavCharacter* character)
{
    auto* owner = Unk_NavCharLocatable(character);
    auto parent = *owner->m_boundFrame.GetParentSpace();
    auto* mesh = sub_08990d0(&control->m_hMesh);
    auto* poly = sub_08991d0(reinterpret_cast<NavPolyHandle*>(&control->m_hPoly));
    auto bind = owner->m_bindSpawnerId;
    bool refresh = !mesh || (poly && mesh->m_bindSpawnerId!=bind);
    if (!refresh) {
        bool reached = false;
        if (poly && sub_089bef0(poly,_mm_sub_ps(control->field_40.m,mesh->m_50.m))) {
            Unk_NavMeshMove move{};
            move.m_start = control->field_40;
            for (;;) {
                move.m_move = _mm_sub_ps(pos->m,move.m_start.m);
                move.m_pStartPoly = poly;
                sub_089d550(mesh,&move);
                poly = const_cast<Unk_NavPoly*>(move.m_pPoly);
                bool crossed = false;
                if (poly->m_flags61&0x20) {
                    if (auto* linked = sub_089bdc0(poly)) {
                        poly = linked;
                        Unk_NavMeshHandle h{linked->m_meshId};
                        mesh = sub_08990d0(&h);
                        crossed = true;
                    }
                }
                reached = !move.m_hit;
                if (reached || !crossed) break;
                move.m_start = move.m_end;
            }
        }
        if (mesh && !reached && (!poly || !sub_089bef0(poly,_mm_sub_ps(pos->m,mesh->m_50.m)))) {
            Unk_NavMeshProbe probe;
            probe.m_pos = *pos;
            probe.m_radius = .5f;
            sub_089da70(mesh,&probe);
            poly = probe.m_pPoly;
        }
        refresh = !mesh;
        if (control->field_35_2) {
            if (!poly) refresh = true;
            else {
                Unk_Vec4 nearest;
                sub_089c660(poly,&nearest,*pos);
                auto d = _mm_sub_ps(nearest.m,pos->m);
                if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d,d)))>1) refresh = true;
            }
        }
    }
    if (refresh) {
        Unk_FindNavMeshParams query{};
        query.m_pos = _mm_add_ps(parent.m_pos.m,UnkQ_Rotate(parent.m_rot.m,pos->m));
        query.m_radius = .5f;
        query.m_yThreshold = 2;
        query.m_bindSpawnerId = bind;
        sub_089a6e0(g_1520860,&query);
        mesh = query.m_pMesh;
        poly = query.m_pPoly;
    }
    if (mesh) control->sub_089e0a0(mesh);
    control->m_hPoly = NavPolyHandle(poly).m_id;
    control->field_40 = *pos;
    if (at<U8>(character,0x2f0)&0x20) {
        if (auto* blocker = at<U8*>(character,0x260)) {
            sub_08990b0(&at<Unk_NavMeshHandle>(blocker,0x10),mesh);
            if (poly) blocker[0x24] = (blocker[0x24]&~0x40)|(poly->m_flags61&0x40);
        }
    }
}

// @func 0x00089ebd0
void Unk_NavControl::sub_089ebd0(void* position, void* owner, void* path, void* polys, U32 count, const Unk_NavMeshHandle* mesh)
{
    if (!sub_08990d0(&m_hMesh) || !m_pNavMap) return;
    Unk_AllocContext context{11};
    auto* job = new(&context,128) Unk_NavMapJob;
    auto* character = static_cast<NdGameObject*>(owner);
    auto& pos = *static_cast<const Unk_Vec4*>(position);
    auto& flags = at<Unk_NavControlFlags>(job,0);
    flags = m_flags;
    flags.m_bits = (flags.m_bits&~1) | (path!=nullptr);
    if (!(m_flags.m_bits&0x8000)) {
        auto* selection = sub_0a73e90();
        if (selected(selection,GetContextProcess())) flags.m_bits |= 0x8000;
    }
    memcpy(job->pad_000+4,&pos,12);
    at<U16>(job,0x10) = half(field_58);
    job->pad_000[0x12] = field_54;
    job->pad_000[0x13] = character ? at<U8>(owner,0x178) : 0;
    at<U32>(job,0x14) = character ? character->field_8c : 0;
    at<Unk_NavMeshHandle>(job,0x18) = m_hMesh;
    at<Unk_NavMeshHandle>(job,0x20) = *mesh;
    at<Unk_NavId>(job,0x28) = m_hPoly;
    at<U32>(job,0x30) = path ? at<U32>(path,0) : 0;
    if (path) memcpy(job->pad_000+0x40,static_cast<U8*>(path)+0x10,0x400);
    auto identity = _mm_setr_ps(0,0,0,1);
    at<Locator>(job,0xc50) = character ? *character->m_boundFrame.GetParentSpace() : Locator(identity,identity);
    at<U32>(job,0x444) = liveId(reinterpret_cast<Unk_ProcessHandleRec*>(field_60),field_68);
    at<U32>(job,0x448) = liveId(reinterpret_cast<Unk_ProcessHandleRec*>(field_70),field_78);
    at<U16>(job,0x440) = half(3.5f<field_20 ? 3.5f : field_20);
    auto* dest = reinterpret_cast<NavPolyHandle*>(job->pad_000+0x450);
    if (polys) {
        if (count>255) count=255;
        job->pad_000[0xc48] = count;
        memcpy(dest,polys,count*sizeof(*dest));
    } else {
        float range = m_pNavMap->m_cellSize*.5f*170*1.41421356f;
        job->pad_000[0xc48] = sub_089f110(pos,dest,255,range);
    }
    m_pNavMap->BeginBuildAndPathFind(job);
}

// @func 0x00089faf0
Unk_089faf0 sub_089faf0(const Unk_NavControl* ctrl, const Locator& parentSpace, Process* character, const Unk_Vec4& pos, const Unk_Vec4& pos2, NavPolyHandle poly, NavPolyHandle poly2)
{
    Unk_089faf0 params;
    params.m_magic = 0xdeadbea7;
    params.m_parentSpace = parentSpace;
    params.m_pos = pos;
    params.m_hPoly = poly.m_id;
    params.field_290 = pos2;
    params.field_2a0 = poly2.m_id;
    params.field_280 = params.field_281 = 1;
    params.field_288 = FLT_MAX;
    params.field_1b0 = params.field_284 = 0;
    params.field_282 = 0;
    params.field_1d8 = nullptr;
    params.field_283 = g_15207a0[0x5c];
    if (character) {
        Unk_089faf0Sub extra;
        if (callNav<bool>(character,0x9c8,&extra)) {
            params.field_282 |= 0x10;
            params.field_200 = extra;
            if (ctrl->field_38==2) params.field_284 = 2;
        }
        if (callNav<void*>(character,0x9d0,0)) {
            params.field_1d8 = callNav<void*>(character,0x9d0,1);
            params.field_50 = callNav<Unk_Vec4>(character,0x9d8,1);
            params.field_1e0 = callNav<float>(character,0x9e0,1);
            if (ctrl->field_38==1) params.field_284 = 1;
        }
    }
    params.field_1e4 = floatBits(ctrl->field_58);
    params.field_1e8 = floatBits(ctrl->m_pathYThreshold);
    params.field_1ec = floatBits(ctrl->field_1c);
    params.field_1f0 = floatBits(ctrl->field_24);
    params.field_270 = ctrl->field_28;
    params.field_274 = ctrl->field_2c;
    params.field_278 = ctrl->field_30;
    params.field_27c = 1u<<(ctrl->field_34&31);
    params.field_282 |= ctrl->field_35_1 | (ctrl->field_35_0<<1);
    params.m_hMesh = ctrl->m_hMesh.m_id;
    return params;
}

// @func 0x00089fd80
Unk_PathFindResults* sub_089fd80(Unk_NavControl* ctrl, const Locator& parentSpace, Process* character, const Unk_Vec4& pos, const Unk_Vec4& goal, Unk_NavId poly, Unk_NavId end, U32 mask, const char* file, U32 line, const char* func, U32 index)
{
    auto params = sub_089faf0(ctrl,parentSpace,character,pos,goal,
                            reinterpret_cast<NavPolyHandle&>(poly),reinterpret_cast<NavPolyHandle&>(end));
    params.field_274 = mask;
    params.field_278 = ctrl->field_30;
    params.field_27c = 1u<<(ctrl->field_34&31);
    bool debug = selected(sub_0a73e90(),character);
    params.field_282 = (params.field_282&~8) | ((debug && g_15207a0[0x52]) ? 8 : 0);
    params.field_1f4 = index;
    static_assert(sizeof(params)==sizeof(Unk_StaticPathFindParams),"static path parameter view");
    return BeginStaticPathFind(reinterpret_cast<const Unk_StaticPathFindParams&>(params),file,line,func,3);
}

// @func 0x00089ffa0
bool sub_089ffa0(Unk_NavControl* ctrl, const Locator& parentSpace, Process* character, const Unk_Vec4& pos, const Unk_Vec4& goal, Unk_NavId poly, Unk_NavId end, Unk_PathFindResults* out)
{
    auto* result = sub_089fd80(ctrl,parentSpace,character,pos,goal,poly,end,ctrl->field_2c,"",0,"",~0u);
    return ctrl->sub_089ff00(result,out);
}
