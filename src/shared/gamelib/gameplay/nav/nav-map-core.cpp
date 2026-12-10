// shared/src/gamelib/gameplay/nav/nav-map-core.cpp (TU 909, 0x8ab5f0..0x8b2c59, 42 functions).
// Reconstruction by o55-nav-6 (partial: 18 of 42 functions).  Path from the TU's
// unique-cpp-path string.
//
// The NavMap local grid (170 x 170 cells; local = (world - m_origin) * m_invCellSize) that
// TU 887 (nav-map.cpp) fills and path-searches on a job: cell-size / origin set-up, world
// to cell conversions (the bitmap-2d.h GetCellIndex asserts are inlined here), neighbour
// steps, a two-bitmap cell cost, and a u16 open list of cells.
//
// Not reconstructed here (left for a later pass):
//   0x8ab8f0, 0x8aba30, 0x8abd20, 0x8abe00, 0x8abe60, 0x8abf70, 0x8abfd0, 0x8ac3a0, 0x8ac420:
//     wrappers of the TU 1395 bitmap-2d routines (sub_0bf6f30, sub_0bf2e90, sub_0bf34e0,
//     sub_0bf6370, sub_0bf47c0, MakeQuadLs, sub_0bf5120), whose prototypes are not declared yet;
//   ProbeReentrantPs 0x8abb10 and 0x8ac4d0, 0x8ac710, 0x8acaa0, 0x8acc40, 0x8ace10, 0x8ada10,
//     0x8adb90, 0x8ade50, 0x8ae920, 0x8ae970, 0x8ae9d0, 0x8b0390 (job body), 0x8b1220,
//     0x8b2150: the grid build and the path search (large).
//
// Names: none added; all placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/ndlib-util.h"   // kBitmap2dXDim / kBitmap2dZDim / kBitmap2dCellCount
#include "unk/nav.h"
#include "unk/simd-vec.h"

#define BITMAP_2D_H ".\\ndlib/util/bitmap-2d.h"

static inline float Lane0(__m128 v) { return _mm_cvtss_f32(v); }
static inline float Lane1(__m128 v) { return _mm_cvtss_f32(_mm_shuffle_ps(v, v, 0x55)); }
static inline float Lane2(__m128 v) { return _mm_cvtss_f32(_mm_movehl_ps(v, v)); }

// Local-space (cell unit) position of a world point.
static inline __m128 ToLocal(const NavMap* pMap, const Unk_Vec4& pos)
{
    return _mm_mul_ps(_mm_sub_ps(pos.m, pMap->m_origin.m), _mm_set1_ps(pMap->m_invCellSize));
}

// @func 0x008ab5f0
// Empty function (a single ret; 0 callers).  Signature [I].
void sub_08ab5f0()
{
}

// @func 0x008ab600
// Cell index of a world point; the inlined bitmap-2d.h GetCellIndex asserts the range.
int32_t NavMap::sub_08ab600(const Unk_Vec4& pos) const
{
    const __m128 l = ToLocal(this, pos);
    const int32_t iX = (int32_t)Lane0(l);
    const int32_t iZ = (int32_t)Lane2(l);
    RECON_ASSERT(iX >= 0 && iX < kBitmap2dXDim, "iX >= 0 && iX < kXDim", BITMAP_2D_H, "GetCellIndex", 0xd4);
    RECON_ASSERT(iZ >= 0 && iZ < kBitmap2dZDim, "iZ >= 0 && iZ < kZDim", BITMAP_2D_H, "GetCellIndex", 0xd5);
    return iZ * kBitmap2dXDim + iX;
}

// @func 0x008ab6c0
// Grid spans 2 * size: m_cellSize = 2 * size / 170.
void NavMap::sub_08ab6c0(float size)
{
    m_cellSize = (size + size) / 170.0f;
    m_invCellSize = 1.0f / m_cellSize;
}

// @func 0x008ab6f0
// Origin = center minus half the grid extent, snapped (rounded) to whole cells in x and z;
// the w lane takes y.
void NavMap::sub_08ab6f0(const Unk_Vec4& center)
{
    const float cs = m_cellSize;
    const float inv = m_invCellSize;
    const __m128 corner = _mm_sub_ps(center.m,
        _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(cs), _mm_setr_ps(170.0f, 0.0f, 170.0f, 0.0f)),
                   _mm_set1_ps(0.5f)));
    const int32_t ix = (int32_t)(inv * Lane0(corner) + 0.5f);
    const int32_t iz = (int32_t)(inv * Lane2(corner) + 0.5f);
    const float y = Lane1(corner);
    m_origin.m = _mm_setr_ps(cs * (float)ix, y, cs * (float)iz, y);
}

// @func 0x008ab780
// UNRESOLVED: roles of the two blocks (+0x0000 0x1c40 bytes set to 0xff, +0x1c40 0xe20
// bytes cleared).
void NavMap::sub_08ab780()
{
    memset(pad_0000, 0xff, 0x1c40);
    memset(pad_0000 + 0x1c40, 0, 0xe20);
}

// @func 0x008ab7c0
// Cell coordinates of a world point; false (outputs untouched) outside the grid.
bool NavMap::sub_08ab7c0(const Unk_Vec4& pos, int32_t* pX, int32_t* pZ) const
{
    const __m128 l = ToLocal(this, pos);
    bool ok = false;
    const int32_t iZ = (int32_t)Lane2(l);
    if ((uint32_t)iZ <= 169) {
        const int32_t iX = (int32_t)Lane0(l);
        if ((uint32_t)iX <= 169) {
            ok = true;
            *pX = iX;
            *pZ = iZ;
        }
    }
    return ok;
}

// @func 0x008ab800
bool NavMap::sub_08ab800(const Unk_Vec4& posLs) const
{
    const int32_t iX = (int32_t)Lane0(posLs.m);
    const int32_t iZ = (int32_t)Lane2(posLs.m);
    return (uint32_t)iX < kBitmap2dXDim && (uint32_t)iZ < kBitmap2dZDim;
}

// @func 0x008ab830
// Cell one step in direction dir (m_dirOffsets), or -1 when that leaves the grid
// (row wrap at column 0 / 169 or out of the index range).
int32_t NavMap::sub_08ab830(uint32_t cell, uint32_t dir) const
{
    const uint32_t col = cell % kBitmap2dXDim;
    const int32_t off = m_dirOffsets[dir];
    const int32_t n = off + (int32_t)cell;
    if ((col == 0 && off == -1) || n < 0 || (col == kBitmap2dXDim - 1 && off == 1) ||
        n >= kBitmap2dCellCount)
        return -1;
    return n;
}

// @func 0x008ab8a0
// Cell index of a world point; false (output untouched) outside the grid.
bool NavMap::sub_08ab8a0(const Unk_Vec4& pos, int32_t* pCell) const
{
    const __m128 l = ToLocal(this, pos);
    const int32_t iZ = (int32_t)Lane2(l);
    bool ok = false;
    if ((uint32_t)iZ <= 169) {
        const int32_t iX = (int32_t)Lane0(l);
        if ((uint32_t)iX <= 169) {
            *pCell = iZ * kBitmap2dXDim + iX;
            ok = true;
        }
    }
    return ok;
}

// @func 0x008ab9d0
// Cell cost from two optional bit grids: +10 when the cell is set in A, +100 when it is
// clear in B.
uint16_t NavMap::sub_08ab9d0(const uint64_t* pBitsA, const uint64_t* pBitsB, int32_t cell) const
{
    const bool a = pBitsA ? ((pBitsA[(uint64_t)(int64_t)cell >> 6] >> (cell & 63)) & 1) != 0 : false;
    const bool b = pBitsB ? ((pBitsB[(uint64_t)(int64_t)cell >> 6] >> (cell & 63)) & 1) == 0 : false;
    return a && b ? 110 : a ? 10 : b ? 100 : 0;
}

// Open list of grid cells (u16 cell numbers) with a float cost per slot and a cell -> slot
// map.  File-local overlay.  Offsets [V 0x8ac0e0..0x8ac340], roles [I].  Two instances of
// the same code exist; they differ only in the width of Pop's result variable (16-bit at
// 0x8ac190, 32-bit at 0x8ac280), hence the template parameter [I].
template <typename R>
struct Unk_CellOpenList
{
    uint16_t  m_count;     // +0x00
    uint16_t  field_02;    // +0x02 [V] set by Init, not read here
    uint8_t   pad_04[4];
    uint16_t* m_pSlotOf;   // +0x08 cell -> slot
    uint16_t  m_max;       // +0x10
    uint8_t   pad_12[6];
    uint16_t* m_pCells;    // +0x18 slot -> cell
    float*    m_pCosts;    // +0x20
    uint8_t   field_28;    // +0x28 [V] cleared by Init

    void Init(uint16_t* pCells, float* pCosts, uint16_t max, uint16_t* pSlotOf, uint16_t f02);
    int32_t Pop();
    void Push(int16_t cell, float cost);
    void Update(int32_t cell, float cost);
};

// @func 0x008ac0e0 sym=_ZN16Unk_CellOpenListIsE4InitEPtPftS1_t
// The capacity is rounded down to a multiple of 8; every cost starts at FLT_MAX.
template <typename R>
void Unk_CellOpenList<R>::Init(uint16_t* pCells, float* pCosts, uint16_t max, uint16_t* pSlotOf,
                               uint16_t f02)
{
    m_pCells = pCells;
    m_pCosts = pCosts;
    m_count = 0;
    m_max = max & 0xfff8;
    field_02 = f02;
    m_pSlotOf = pSlotOf;
    field_28 = 0;
    for (uint64_t i = 0; i < m_max; i++)
        pCosts[i] = 3.40282347e+38f;
}

// @func 0x008ac190 sym=_ZN16Unk_CellOpenListIsE3PopEv
// @func 0x008ac280 sym=_ZN16Unk_CellOpenListIiE3PopEv
// Cheapest cell (searched from the back), or -1; the last slot fills its place.  Both
// copies return a sign-extended 32-bit value; the result is held as R [I].
template <typename R>
int32_t Unk_CellOpenList<R>::Pop()
{
    R result = -1;
    if (m_count == 0)
        return result;
    float best = 3.40282347e+38f;
    int32_t iBest = -1;
    for (int64_t k = (int64_t)m_count - 1; k >= 0; k--) {
        if (m_pCosts[k] < best) {
            best = m_pCosts[k];
            iBest = (int32_t)k;
        }
    }
    if (iBest < 0)
        return result;
    const uint32_t last = m_count - 1u;
    const uint16_t lastCell = m_pCells[last];
    result = (int16_t)m_pCells[iBest];
    m_pCells[iBest] = lastCell;
    m_pCosts[iBest] = m_pCosts[last];
    m_pSlotOf[lastCell] = (uint16_t)iBest;
    m_pCosts[last] = 3.40282347e+38f;
    m_count--;
    return result;
}

// @func 0x008ac230 sym=_ZN16Unk_CellOpenListIsE4PushEsf
// @func 0x008ac310 sym=_ZN16Unk_CellOpenListIiE4PushEsf
template <typename R>
void Unk_CellOpenList<R>::Push(int16_t cell, float cost)
{
    const uint32_t i = m_count;
    if (i < m_max) {
        m_count = (uint16_t)(i + 1);
        m_pSlotOf[cell] = (uint16_t)i;
        m_pCells[i] = (uint16_t)cell;
        m_pCosts[i] = cost;
    }
}

// @func 0x008ac260 sym=_ZN16Unk_CellOpenListIsE6UpdateEif
// @func 0x008ac340 sym=_ZN16Unk_CellOpenListIiE6UpdateEif
template <typename R>
void Unk_CellOpenList<R>::Update(int32_t cell, float cost)
{
    m_pCosts[m_pSlotOf[cell]] = cost;
}

// The image has these out-of-line copies with no callers.  INFERRED: the order of the two
// instances (16-bit first, by address).
template struct Unk_CellOpenList<int16_t>;
template void Unk_CellOpenList<int32_t>::Push(int16_t, float);
template void Unk_CellOpenList<int32_t>::Update(int32_t, float);
template int32_t Unk_CellOpenList<int32_t>::Pop();

// @func 0x008ac360
// True when the pointer at *pKey (non-NULL) is among the first count entries of pList.
// Signature [I] (0 callers): the first argument is only dereferenced once.
bool sub_08ac360(void* const* pKey, void* const* pList, uint32_t count)
{
    if (!pList || !count)
        return false;
    void* const key = *pKey;
    if (!key)
        return false;
    for (uint32_t i = 0; i < count; i++) {
        if (pList[i] == key)
            return true;
    }
    return false;
}
