// t1ps4/src/game/ai/component/canvass-map.cpp (TU 220, 0x1be400..0x1be911, 5 functions).
// Reconstruction by opus55-speech-1.  Path from the assert strings.
//
// A canvass map: a 170 x 170 bit grid (Unk_Bitmap2d, ndlib/util/bitmap-2d.cpp) centred
// on a world-space origin, with a cell size.  World positions map to cells as
// (p - origin) / cellSize + (85, -, 85, -) (the +85 is applied by InitBitMap, whose
// caller sub_011da50 passes a position already relative to the origin).
//
// Layout [V]: +0x000 the grid (0xe20 bytes), +0xe40 origin (16 bytes), +0xe50 cell size.
//
// Names with image evidence: InitBitMap (assert function name, 'm_cellSize > 0.0f'),
// m_cellSize (same assert).  The class name is INFERRED from the file name.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/ndlib-util.h"
#include "unk/simd-vec.h"

#define CANVASS_MAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/component/canvass-map.cpp"
#define BITMAP_2D_H "../../shared/src\\ndlib/util/bitmap-2d.h"

// bitmap-2d.cpp (TU 1395); signatures as reconstructed there.
void sub_0bf38a0(Unk_Bitmap2d* bm, const Unk_Bitmap2d* blocker, int zStart);   // flood fill
void sub_0bf47c0(Unk_0bf4700* e, const Unk_Vec4& center, const Unk_Vec4& radius);   // disc extents
void MakeQuadLs(Unk_0bf4700* e, const Unk_Vec4* quad);                            // quad extents
void sub_0bf5120(Unk_Bitmap2d* bm, const Unk_0bf4700* e, bool set);               // set/clear span
int  sub_0bf5c80(const Unk_Bitmap2d* bm, const Unk_0bf4700* e);                   // count span [I]

class Unk_CanvassMap
{
public:
    bool InitBitMap(const Unk_Bitmap2d* pBlocker, const Unk_Vec4& posLs, float radius);
    void sub_01be6b0(const Unk_Vec4* quadWs);
    void sub_01be790(const Unk_Vec4* quadWs, Unk_Vec4* quadCells) const;
    int  sub_01be830(const Unk_Vec4* quadWs) const;

    Unk_Bitmap2d m_bits;          // +0x000 [V]
    uint8_t      pad_e20[0x20];
    Unk_Vec4     m_origin;        // +0xe40 [V] [I name]
    float        m_cellSize;      // +0xe50 [N]
};

// bitmap-2d.h GetCellIndex (assert lines 0xd4 / 0xd5).
static inline int GetCellIndexXZ(int iX, int iZ)
{
    RECON_ASSERT(iX >= 0 && iX < kBitmap2dXDim, "iX >= 0 && iX < kXDim", BITMAP_2D_H,
                 "GetCellIndex", 0xd4);
    RECON_ASSERT(iZ >= 0 && iZ < kBitmap2dZDim, "iZ >= 0 && iZ < kZDim", BITMAP_2D_H,
                 "GetCellIndex", 0xd5);
    return iZ * kBitmap2dXDim + iX;
}

// RecipNR with the product written r*d, as this TU's code shows (simd-vec.h has d*r).
static inline __m128 UnkV_RecipNRrd(__m128 d)
{
    __m128 r = _mm_rcp_ps(d);
    __m128 t = _mm_add_ps(_mm_mul_ps(r, d), _mm_set1_ps(-1.0f));
    t = _mm_sub_ps(_mm_setzero_ps(), t);
    return _mm_add_ps(r, _mm_mul_ps(r, t));
}

// The quad points are read and written unaligned (vmovups).
static inline __m128 UnkV_LoadU(const Unk_Vec4* p) { return _mm_loadu_ps((const float*)p); }

static inline float UnkV_Z(__m128 v)
{
    return _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1)));
}

// ===========================================================================

// @func 0x001be400
// Name: InitBitMap [string-evidence: assert function name, 'm_cellSize > 0.0f' line 0xc].
// Marks the cells reachable from posLs (relative to the origin) without leaving the
// disc of `radius` around it or crossing a cell set in pBlocker: the reachable set is
// flood-filled from the start cell.  False when radius <= 0 or the start lies outside
// the grid.  Caller sub_011da50.
bool Unk_CanvassMap::InitBitMap(const Unk_Bitmap2d* pBlocker, const Unk_Vec4& posLs, float radius)
{
    RECON_ASSERT(m_cellSize > 0.0f, "m_cellSize > 0.0f", CANVASS_MAP_FILE, "InitBitMap", 0xc);
    if (radius <= 0.0f)
        return false;
    __m128 inv = UnkV_RecipNRrd(_mm_set1_ps(m_cellSize));
    Unk_Vec4 cell(_mm_add_ps(_mm_mul_ps(inv, UnkV_LoadU(&posLs)), _mm_setr_ps(85.0f, 0.0f, 85.0f, 0.0f)));
    float cz = UnkV_Z(cell.m);
    float cx = _mm_cvtss_f32(cell.m);
    if (!(cz >= 0.0f && cz < 170.0f && cx < 170.0f && cx >= 0.0f))
        return false;
    int startCell = GetCellIndexXZ((int)cx, (int)cz);

    Unk_Vec4 r(_mm_set1_ps(radius / m_cellSize));
    Unk_Bitmap2d blocked;
    memset(&blocked, 0xff, sizeof(blocked));
    Unk_0bf4700 disc;
    sub_0bf47c0(&disc, cell, r);
    sub_0bf5120(&blocked, &disc, false);
    for (int i = 0; i < 452; ++i)
        blocked.words[i] |= pBlocker->words[i];

    memset(&m_bits, 0, sizeof(m_bits));
    m_bits.words[(uint32_t)startCell >> 6] |= 1ull << (startCell & 63);
    sub_0bf38a0(&m_bits, &blocked, (int)UnkV_Z(cell.m));
    return true;
}

// @func 0x001be6b0
// Clears the cells covered by the world-space quad quadWs[0..3] (as sub_01be790, then
// MakeQuadLs and sub_0bf5120).  Nothing when the cell size is 0.  Caller sub_01387c0.
void Unk_CanvassMap::sub_01be6b0(const Unk_Vec4* quadWs)
{
    if (m_cellSize == 0.0f)
        return;
    Unk_0bf4700 e;
    Unk_Vec4 quad[4];
    sub_01be790(quadWs, quad);
    MakeQuadLs(&e, quad);
    sub_0bf5120(&m_bits, &e, false);
}

// @func 0x001be790
// World-space quad to grid space: (p - origin) / cellSize, without the +85 offset
// (INFERRED: MakeQuadLs callers here use the origin as the grid corner).  quadCells is
// left untouched when the cell size is 0.  No callers (inlined into both neighbours).
void Unk_CanvassMap::sub_01be790(const Unk_Vec4* quadWs, Unk_Vec4* quadCells) const
{
    if (m_cellSize == 0.0f)
        return;
    __m128 inv = UnkV_RecipNRrd(_mm_set1_ps(m_cellSize));
    for (int i = 0; i < 4; ++i)
        _mm_storeu_ps((float*)&quadCells[i], _mm_mul_ps(_mm_sub_ps(UnkV_LoadU(&quadWs[i]), UnkV_LoadU(&m_origin)), inv));
}

// @func 0x001be830
// sub_0bf5c80 over the quad's cells (0 when the cell size is 0).  Caller sub_0170070.
int Unk_CanvassMap::sub_01be830(const Unk_Vec4* quadWs) const
{
    if (m_cellSize == 0.0f)
        return 0;
    Unk_0bf4700 e;
    Unk_Vec4 quad[4];
    sub_01be790(quadWs, quad);
    MakeQuadLs(&e, quad);
    return sub_0bf5c80(&m_bits, &e);
}

// @func 0x001be910
// Empty function (a lone `ret`); no callers or pointer slots found.  UNRESOLVED role.
void sub_01be910()
{
}
