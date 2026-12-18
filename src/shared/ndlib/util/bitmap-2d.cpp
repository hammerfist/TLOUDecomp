// Reconstruction of TU 1395 (0xbf2c10..0xbf7216, 32 functions).
// Original path (assert strings in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/bitmap-2d.cpp
// with inline code from .\ndlib/util/bitmap-2d.h (GetCellIndex, GetGridCoords).
//
// A 170 x 170 bit grid (Unk_Bitmap2d, unk/ndlib-util.h) used by the AI/nav code:
// cell lookup, row extraction/insertion (RowBitArray), neighbour classification,
// morphological dilation kernels (Convolve), row-sweep flood fill, row-extent
// rasterisers (disc, quad, segment) and span set/clear/count/test, and the ray queries
// (grid DDA ray cast with result codes, corner chamfering, nearest free cell).
//
// Names with evidence: GetRow, SetRow, Convolve, MakeQuadLs (own __func__ strings);
// GetCellIndex (header inline's assert name; 0xbf2df0 is an out-of-line overload).

#include <stdint.h>
#include <stddef.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"
#include "unk/simd-vec.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/bitmap-2d.cpp";
static const char kHeaderFile[] = ".\\ndlib/util/bitmap-2d.h";

static const uint64_t kRowTopMask = 0x3ffffffffffull;   // 170 - 128 = 42 bits in words[2]

// bitmap-2d.h, GetCellIndex(iX, iZ) (assert lines 0xd4 / 0xd5).
static inline int GetCellIndexXZ(int iX, int iZ)
{
    RECON_ASSERT(iX >= 0 && iX < kBitmap2dXDim, "iX >= 0 && iX < kXDim", kHeaderFile,
                 "GetCellIndex", 0xd4);
    RECON_ASSERT(iZ >= 0 && iZ < kBitmap2dZDim, "iZ >= 0 && iZ < kZDim", kHeaderFile,
                 "GetCellIndex", 0xd5);
    return iZ * kBitmap2dXDim + iX;
}

static inline bool TestBit(const Unk_Bitmap2d *bm, int cell)
{
    return (bm->words[(uint32_t)cell >> 6] >> (cell & 63)) & 1;
}

static inline bool RowAreUnusedBitsClear(const RowBitArray &r)
{
    return (r.words[2] >> 42) == 0;
}

static inline bool RowIsEqual(const RowBitArray &a, const RowBitArray &b)
{
    return ((a.words[0] ^ b.words[0]) | (a.words[1] ^ b.words[1]) |
            ((a.words[2] ^ b.words[2]) & kRowTopMask)) == 0;
}

// r | r << 1 | r >> 1 over the 170-bit row (bits shifted past bit 169 are dropped).
static inline RowBitArray RowSpread(const RowBitArray &r)
{
    RowBitArray o;
    o.words[0] = r.words[0] | (r.words[0] << 1) | (r.words[0] >> 1) | (r.words[1] << 63);
    o.words[1] = r.words[1] | (r.words[1] << 1) | (r.words[0] >> 63) |
                 (r.words[1] >> 1) | (r.words[2] << 63);
    o.words[2] = r.words[2] | ((r.words[2] << 1) & kRowTopMask) | (r.words[1] >> 63) |
                 (r.words[2] >> 1);
    return o;
}

// @func 0x00bf2c10 sym=_ZL11sub_0bf2c10PcmPKcz

// @func 0x00bf2cd0 sym=_ZL11sub_0bf2cd0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bf2c10, sub_0bf2cd0)

// @func 0x00bf2df0
// Cell index of a point already expressed in cell units (x = p[0], z = p[2], both
// truncated).  No callers.
int GetCellIndex(const float *p)
{
    // Q14: load the complete unaligned point before truncating X and Z.
    const __m128 point = _mm_loadu_ps(p);
    int iX = _mm_cvttss_si32(point);
    int iZ = _mm_cvttss_si32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(point), 1)));
    return GetCellIndexXZ(iX, iZ);
}

// @func 0x00bf3250
// True when point p (cell units, x = p[0], z = p[2]) is blocked: outside the grid, in a
// set cell, or in a corner of a clear cell that the neighbour classification marks as
// blocked.  The cell is split along both diagonals into four triangles
// (fz > fx, fx + fz > 1); the triangle (2 bits) and the 4-bit neighbour mask (-z, +x,
// -x, +z as in sub_0bf3430) index the 64-bit table 0x7c0070a04c8828a8.
// 7 callers in the nav-map code (e.g. AdjustDestinationToNavMap).
// UNRESOLVED: which corners the table treats as blocked (not decoded geometrically).
bool sub_0bf3250(const Unk_Bitmap2d *bm, const float *p)
{
    float x = p[0];
    float z = p[2];
    int iZ = (int)z;
    if ((uint32_t)iZ > kBitmap2dZDim - 1)
        return true;
    int iX = (int)x;
    if ((uint32_t)iX > kBitmap2dXDim - 1)
        return true;
    int cell = GetCellIndexXZ(iX, iZ);
    if (TestBit(bm, cell))
        return true;
    float fx = x - (float)iX;
    float fz = z - (float)iZ;
    uint32_t tri = (uint32_t)(fz > fx) * 2 + (uint32_t)(fx + fz > 1.0f);
    uint32_t mask = 0;
    uint32_t i = (uint32_t)(cell - kBitmap2dXDim);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask = 1;
    i = (uint32_t)(cell + 1);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 2;
    i = (uint32_t)(cell - 1);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 4;
    i = (uint32_t)(cell + kBitmap2dXDim);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 8;
    return (0x7c0070a04c8828a8ull >> ((tri << 4 | mask) & 63)) & 1;
}

// @func 0x00bf3430
// Classifies a cell by its four neighbours (-z, +x, -x, +z = bits 0..3; a neighbour
// outside the bit range counts as set) through the 16-entry nibble table
// 0x0a32c80050104000.  No callers.  UNRESOLVED: meaning of the result codes.
uint32_t sub_0bf3430(const Unk_Bitmap2d *bm, int cell)
{
    uint32_t mask = 0;
    uint32_t i = (uint32_t)(cell - kBitmap2dXDim);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask = 1;
    i = (uint32_t)(cell + 1);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 2;
    i = (uint32_t)(cell - 1);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 4;
    i = (uint32_t)(cell + kBitmap2dXDim);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 8;
    return (uint32_t)(0x0a32c80050104000ull >> (mask * 4)) & 0xf;
}

// @func 0x00bf2e90
// Grid ray cast (2D DDA in x/z, cell units) of ray->origin + t * ray->dir, t in [0, 1].
// A cell "hits" when its bit XOR invert is 1.  Results (low 7 bits of ray->result, bit
// 7 preserved):
//   0 origin outside the grid: hitPos = origin, hitNormal = 0 (cells untouched);
//   1 origin cell hits; 4 |dir|^2 < 1e-6: hitPos = origin, normal 0, both cells = it;
//   2 hit: hitPos = origin + max(t, 0) * dir at the entry boundary, hitNormal = minus
//     the axis step taken, hitCell = hit cell, lastCell = the cell before it;
//   3 / 4 no hit, the segment leaves the grid (exit plane at the centre of the border
//     cells, 0.5 / 169.5) before / not before t = 1: hitPos = origin + dir,
//     lastCell = last cell visited (hitCell and hitNormal untouched).
// 1/dir is vrcpps plus one Newton step; an axis with |d| < FLT_MIN never steps.
void sub_0bf2e90(const Unk_Bitmap2d *bm, Unk_Bitmap2dRay *ray, bool invert)
{
    __m128 o = _mm_loadu_ps(ray->origin);
    int iZ = (int)_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(o), 1)));
    int iX;
    if ((uint32_t)iZ > kBitmap2dZDim - 1 ||
        (uint32_t)(iX = (int)_mm_cvtss_f32(o)) >= kBitmap2dXDim) {
        ray->result &= 0x80;
        _mm_storeu_ps(ray->hitPos, o);
        _mm_storeu_ps(ray->hitNormal, _mm_setzero_ps());
        return;
    }
    __m128 d = _mm_loadu_ps(ray->dir);
    int iZc = iZ < 0 ? 0 : iZ;                       // INFERRED: inlined clamp
    iZc = iZc < kBitmap2dZDim ? iZc : kBitmap2dZDim - 1;
    int cell = GetCellIndexXZ(iX, iZc);
    bool startHit = TestBit(bm, cell) != invert;
    if (startHit || UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), _mm_set1_ps(1e-6f)))) {
        uint8_t code = startHit ? 1 : 4;
        ray->result = (uint8_t)((ray->result & 0x80) | code);
        _mm_storeu_ps(ray->hitPos, _mm_loadu_ps(ray->origin));
        _mm_storeu_ps(ray->hitNormal, _mm_setzero_ps());
        ray->hitCell = cell;
        ray->lastCell = cell;
        return;
    }
    const float kMin = 1.17549435e-38f;              // FLT_MIN
    __m128 inv = UnkV_RecipNR(d);
    __m128 t0 = _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), o), inv);
    __m128 dx = UnkV_Splat0(d);
    if (_mm_cvtss_f32(UnkV_Abs(dx)) < kMin) {
        inv = _mm_blend_ps(inv, _mm_setzero_ps(), 1);
        t0 = _mm_blend_ps(t0, _mm_set_ss(2.0f), 1);
    }
    __m128 dz = UnkV_Splat2(d);
    if (_mm_cvtss_f32(UnkV_Abs(dz)) < kMin) {
        t0 = _mm_blend_ps(t0, _mm_setr_ps(0.0f, 0.0f, 2.0f, 0.0f), 4);
        inv = _mm_blend_ps(inv, _mm_setzero_ps(), 4);
    }
    __m128 corner = _mm_setr_ps((float)iX, 0.0f, (float)iZc, 0.0f);
    __m128 stepX, stepZ, exitPt;
    int cellStepX, cellStepZ;
    if (UnkV_AllTrue(_mm_cmplt_ps(dx, _mm_setzero_ps()))) {
        exitPt = _mm_setr_ps(0.5f, 0.0f, 0.5f, 0.0f);
        stepX = _mm_set_ss(-1.0f);
        cellStepX = -1;
    } else {
        exitPt = _mm_setr_ps(169.5f, 0.0f, 0.5f, 0.0f);
        stepX = _mm_set_ss(1.0f);
        corner = _mm_add_ps(corner, stepX);
        cellStepX = 1;
    }
    if (UnkV_AllTrue(_mm_cmplt_ps(dz, _mm_setzero_ps()))) {
        stepZ = _mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f);
        cellStepZ = -kBitmap2dXDim;
    } else {
        stepZ = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        exitPt = _mm_add_ps(exitPt, _mm_setr_ps(0.0f, 0.0f, 169.0f, 0.0f));
        cellStepZ = kBitmap2dXDim;
        corner = _mm_add_ps(corner, stepZ);
    }
    __m128 te = _mm_add_ps(t0, _mm_mul_ps(inv, exitPt));
    __m128 tExit = _mm_min_ps(UnkV_Splat0(te), UnkV_Splat2(te));
    const __m128 one = _mm_set1_ps(1.0f);
    uint8_t keep = ray->result & 0x80;
    bool exitsEarly = UnkV_AllTrue(_mm_cmplt_ps(tExit, one));
    __m128 tEnd = _mm_min_ps(exitsEarly ? tExit : one, one);
    ray->result = (uint8_t)(keep | (exitsEarly ? 3 : 4));
    for (;;) {
        __m128 tv = _mm_add_ps(t0, _mm_mul_ps(inv, corner));
        __m128 tx = UnkV_Splat0(tv);
        __m128 tz = UnkV_Splat2(tv);
        bool xMin = UnkV_AllTrue(_mm_cmplt_ps(tx, tz));
        __m128 t = xMin ? tx : tz;
        int prev = cell;
        if (UnkV_AllTrue(_mm_cmplt_ps(tEnd, t))) {
            ray->lastCell = prev;
            _mm_storeu_ps(ray->hitPos,
                          _mm_add_ps(_mm_loadu_ps(ray->origin), _mm_loadu_ps(ray->dir)));
            return;
        }
        cell = prev + (xMin ? cellStepX : cellStepZ);
        corner = _mm_add_ps(corner, xMin ? stepX : stepZ);
        if (TestBit(bm, cell) != invert) {
            ray->result = (uint8_t)(keep | 2);
            __m128 p = _mm_mul_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_loadu_ps(ray->dir));
            _mm_storeu_ps(ray->hitPos, _mm_add_ps(p, _mm_loadu_ps(ray->origin)));
            ray->hitCell = cell;
            ray->lastCell = prev;
            _mm_storeu_ps(ray->hitNormal,
                          _mm_sub_ps(_mm_setzero_ps(), xMin ? stepX : stepZ));
            return;
        }
    }
}

// bitmap-2d.h, GetGridCoords (assert line 0xdb).
static inline void GetGridCoords(int iCell, int *iX, int *iZ)
{
    RECON_ASSERT((uint32_t)iCell < kBitmap2dCellCount, "iCell<kCellCount", kHeaderFile,
                 "GetGridCoords", 0xdb);
    *iZ = (int)((uint32_t)iCell / kBitmap2dXDim);
    *iX = (int)((uint32_t)iCell - (uint32_t)*iZ * kBitmap2dXDim);
}

// xz length with the SafeSqrt mask (lanes 0 and 2 only).
static inline __m128 LengthXZ(__m128 v)
{
    __m128 sq = _mm_mul_ps(v, v);
    return UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
}

// @func 0x00bf34e0
// Ray cast (sub_0bf2e90) with chamfered corners: when not inverted and the cast ends
// with result 2 or 4, the last cell's neighbour code (table 0x0a32c80050104000, as
// sub_0bf3430) selects up to four diagonal planes through the cell centre (normals
// (+-0.7071, 0, +-0.7071)); the nearest front-facing plane crossing at a ray fraction
// t >= 0 below the current hit fraction becomes the hit (result 2, hit position,
// normal, hitCell = lastCell).  4 x 4 bits of the table: UNRESOLVED meaning.
void sub_0bf34e0(const Unk_Bitmap2d *bm, Unk_Bitmap2dRay *ray, bool invert)
{
    sub_0bf2e90(bm, ray, invert);
    if (invert)
        return;
    uint32_t res = ray->result & 0x7f;
    int cell = ray->lastCell;
    if (res != 4 && res != 2)
        return;
    uint32_t mask = 0;
    uint32_t i = (uint32_t)(cell - kBitmap2dXDim);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask = 1;
    i = (uint32_t)(cell + 1);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 2;
    i = (uint32_t)(cell - 1);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 4;
    i = (uint32_t)(cell + kBitmap2dXDim);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 8;
    uint32_t planes = (uint32_t)(0x0a32c80050104000ull >> (mask * 4)) & 0xf;
    if (planes == 0)
        return;
    int iX, iZ;
    GetGridCoords(cell, &iX, &iZ);
    const float kH = 0.707107f;
    float normals[4][4] = {
        { kH, 0.0f, kH, 0.0f }, { kH, 0.0f, -kH, 0.0f },
        { -kH, 0.0f, kH, 0.0f }, { -kH, 0.0f, -kH, 0.0f },
    };
    const __m128 zero = _mm_setzero_ps();
    __m128 center = _mm_add_ps(_mm_setr_ps((float)iX, 0.0f, (float)iZ, 0.0f),
                               _mm_set1_ps(0.5f));
    __m128 origin = _mm_loadu_ps(ray->origin);
    __m128 dir = _mm_loadu_ps(ray->dir);
    __m128 bestNormal = _mm_loadu_ps(ray->hitNormal);
    __m128 hitT = _mm_mul_ps(LengthXZ(_mm_sub_ps(_mm_loadu_ps(ray->hitPos), origin)),
                             UnkV_RecipNR(LengthXZ(dir)));
    __m128 best = hitT;
    for (int k = 0; k < 4; ++k) {
        if (!((planes >> k) & 1))
            continue;
        __m128 n = _mm_loadu_ps(normals[k]);
        __m128 dn = UnkV_Dot3(dir, n);
        if (!UnkV_AllTrue(_mm_cmplt_ps(dn, zero)))
            continue;
        __m128 negC = _mm_sub_ps(zero, UnkV_Dot3(center, n));
        __m128 num = _mm_sub_ps(zero, _mm_add_ps(UnkV_Dot3(origin, n), negC));
        __m128 t = _mm_mul_ps(num, UnkV_RecipNR(dn));
        if (!UnkV_AllTrue(_mm_cmple_ps(zero, t)))
            continue;
        if (UnkV_AllTrue(_mm_cmplt_ps(t, best))) {
            best = t;
            bestNormal = n;
        }
    }
    if (UnkV_AllTrue(_mm_cmplt_ps(best, hitT))) {
        ray->result = (uint8_t)((ray->result & 0x80) | 2);
        _mm_storeu_ps(ray->hitPos, _mm_add_ps(origin, _mm_mul_ps(dir, best)));
        _mm_storeu_ps(ray->hitNormal, bestNormal);
        ray->hitCell = cell;
    }
}

// @func 0x00bf3b00
// Copies grid row iRow into *pRowArray (bit x of the row = cell (x, iRow)).
// iRow is unsigned: the original checks it with one unsigned compare (cmp ebx, 0xaa; jb) [V 0xbf3b12].
void GetRow(const Unk_Bitmap2d *bm, uint32_t iRow, RowBitArray *pRowArray)
{
    RECON_ASSERT(iRow < kBitmap2dZDim, "iRow<kZDim", kThisFile, "GetRow", 0x1ed);
    RECON_ASSERT(pRowArray, "pRowArray", kThisFile, "GetRow", 0x1ee);
    uint32_t first = (uint32_t)GetCellIndexXZ(0, iRow);
    uint32_t last = (uint32_t)GetCellIndexXZ(kBitmap2dXDim - 1, iRow);
    pRowArray->words[0] = 0;
    pRowArray->words[1] = 0;
    pRowArray->words[2] = 0;
    uint32_t w = first >> 6;
    uint32_t lastWord = last >> 6;
    uint32_t shift = first - (w << 6);
    if (shift == 0) {
        pRowArray->words[0] = bm->words[w];
        pRowArray->words[1] = bm->words[w + 1];
        pRowArray->words[2] = bm->words[w + 2] & kRowTopMask;
    } else {
        for (uint32_t k = 0; k < 3; ++k) {
            uint64_t v = bm->words[w + k] >> shift;
            if (w + k < lastWord)
                v |= bm->words[w + k + 1] << (64 - shift);
            pRowArray->words[k] = v;
        }
        pRowArray->words[2] &= kRowTopMask;
    }
}

// @func 0x00bf3cf0
// Writes rowArray into grid row iZ, keeping the bits of the neighbouring rows that
// share the boundary qwords, then reads the row back and asserts it round-trips.
void SetRow(Unk_Bitmap2d *bm, int iZ, const RowBitArray &rowArray)
{
    int first = GetCellIndexXZ(0, iZ);
    int last = GetCellIndexXZ(kBitmap2dXDim - 1, iZ);
    RECON_ASSERT(RowAreUnusedBitsClear(rowArray), "rowArray.AreUnusedBitsClear()", kThisFile,
                 "SetRow", 0x21b);
    uint32_t firstWord = (uint32_t)first >> 6;
    uint32_t lastWord = (uint32_t)last >> 6;
    if (firstWord <= lastWord) {
        uint32_t shift = (uint32_t)first - (firstWord << 6);
        uint32_t n = lastWord - firstWord + 1;
        for (uint32_t k = 0; k < n; ++k) {
            int64_t base = (int64_t)(uint32_t)(((firstWord + k) << 6) & ~63u);
            int64_t lo = (int64_t)first - base;
            int64_t hi = (int64_t)last - base;
            int64_t loBit = lo > 0 ? lo : 0;
            int64_t hiBit = hi > 0 ? hi : 0;
            if (loBit > 63)
                loBit = 63;
            if (hiBit > 63)
                hiBit = 63;
            uint64_t mask = (~0ull << loBit) & (~0ull >> (63 - hiBit));
            uint64_t v = k < 3 ? rowArray.words[k] << shift : 0;
            if (shift != 0 && k > 0)
                v |= rowArray.words[k - 1] >> (64 - shift);
            uint64_t *dst = &bm->words[firstWord + k];
            *dst = (*dst | mask) & (~mask | v);
        }
    }
    RowBitArray testRow;
    GetRow(bm, iZ, &testRow);
    RECON_ASSERT(RowAreUnusedBitsClear(testRow), "testRow.AreUnusedBitsClear()", kThisFile,
                 "SetRow", 0x23a);
    RECON_ASSERT(RowIsEqual(rowArray, testRow), "RowBitArray::IsEqual(rowArray, testRow)",
                 kThisFile, "SetRow", 0x23b);
}

// @func 0x00bf3910
// One flood-fill sweep over rows zFrom..zTo (inclusive, either direction): each row is
// (its bits | the previous swept row's result) minus `blocker`, then spread
// horizontally inside the row until stable (never into blocker cells).  Returns true
// when any row changed.
bool sub_0bf3910(Unk_Bitmap2d *bm, const Unk_Bitmap2d *blocker, int zFrom, int zTo)
{
    int step = (zTo - zFrom > 0) ? 1 : -1;
    int n = zTo - zFrom;
    n = n < 0 ? -n : n;
    if (n < 0)
        return false;
    bool changed = false;
    RowBitArray carry = { { 0, 0, 0 } };
    int z = zFrom;
    for (int left = n + 1; left > 0; --left) {
        RowBitArray a, b;
        GetRow(bm, z, &a);
        GetRow(blocker, z, &b);
        RowBitArray cur;
        cur.words[0] = (carry.words[0] | a.words[0]) & ~b.words[0];
        cur.words[1] = (carry.words[1] | a.words[1]) & ~b.words[1];
        cur.words[2] = (carry.words[2] | a.words[2]) & ~b.words[2];
        uint64_t nb2 = b.words[2] ^ kRowTopMask;
        for (;;) {
            RowBitArray s = RowSpread(cur);
            RowBitArray next;
            next.words[0] = s.words[0] & ~b.words[0];
            next.words[1] = s.words[1] & ~b.words[1];
            next.words[2] = s.words[2] & nb2;
            if (RowIsEqual(next, cur))
                break;
            cur = next;
            cur.words[2] &= kRowTopMask;
        }
        SetRow(bm, z, cur);
        if (!RowIsEqual(a, cur))
            changed = true;
        carry = cur;
        z += step;
    }
    return changed;
}

// @func 0x00bf38a0
// Flood fill from row zStart: sweep up and down from it, then full down/up sweeps until
// neither changes anything.
void sub_0bf38a0(Unk_Bitmap2d *bm, const Unk_Bitmap2d *blocker, int zStart)
{
    sub_0bf3910(bm, blocker, zStart, kBitmap2dZDim - 1);
    sub_0bf3910(bm, blocker, zStart, 0);
    bool down, up;
    do {
        down = sub_0bf3910(bm, blocker, 0, kBitmap2dZDim - 1);
        up = sub_0bf3910(bm, blocker, kBitmap2dZDim - 1, 0);
    } while (down || up);
}

void sub_0bf4280(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src);
void sub_0bf4400(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src);

// @func 0x00bf4070
// Applies dilation kernel `convKernel` (0..8) of src into dst: 0 copy; otherwise a
// sequence of 4-neighbour (sub_0bf4280) and 8-neighbour (sub_0bf4400) dilations.
// An out-of-range kernel asserts and copies.
void Convolve(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src, uint32_t convKernel)
{
    switch (convKernel) {
    case 1:
        sub_0bf4280(dst, src);
        return;
    case 2:
        sub_0bf4400(dst, src);
        return;
    case 3:
        sub_0bf4280(dst, src);
        sub_0bf4280(dst, dst);
        return;
    case 4:
        sub_0bf4280(dst, src);
        sub_0bf4400(dst, dst);
        return;
    case 5:
        sub_0bf4400(dst, src);
        sub_0bf4400(dst, dst);
        return;
    case 6:
        sub_0bf4280(dst, src);
        sub_0bf4280(dst, dst);
        sub_0bf4400(dst, dst);
        return;
    case 7:
        sub_0bf4280(dst, src);
        sub_0bf4400(dst, dst);
        sub_0bf4400(dst, dst);
        return;
    case 8:
        sub_0bf4280(dst, src);
        sub_0bf4280(dst, dst);
        sub_0bf4280(dst, dst);
        sub_0bf4400(dst, dst);
        return;
    case 0:
        *dst = *src;
        return;
    default:
        RECON_ASSERT((int)convKernel < kBitmap2dConvKernelCount,
                     "convKernel < kConvKernelCount", kThisFile, "Convolve", 0x2a1);
        *dst = *src;
        return;
    }
}

// @func 0x00bf4280
// 4-neighbour dilation: row z of dst = spread(row z) | row z-1 | row z+1 of src.
// dst may equal src (rows are read one ahead).
void sub_0bf4280(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src)
{
    RowBitArray prev = { { 0, 0, 0 } };
    RowBitArray cur;
    cur.words[0] = src->words[0];      // INFERRED: GetRow(src, 0) inlined
    cur.words[1] = src->words[1];
    cur.words[2] = src->words[2] & kRowTopMask;
    for (int z = 0; z != kBitmap2dZDim; ++z) {
        RowBitArray next;
        if (z + 1 < kBitmap2dZDim) {
            GetRow(src, z + 1, &next);
        } else {
            next.words[0] = next.words[1] = next.words[2] = 0;
        }
        RowBitArray s = RowSpread(cur);
        RowBitArray out;
        for (int k = 0; k < 3; ++k)
            out.words[k] = s.words[k] | prev.words[k] | next.words[k];
        SetRow(dst, z, out);
        prev = cur;
        cur = next;
    }
}

// @func 0x00bf4400
// 8-neighbour (3 x 3) dilation: row z of dst = spread(z-1) | spread(z) | spread(z+1).
void sub_0bf4400(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src)
{
    RowBitArray prev = { { 0, 0, 0 } };
    RowBitArray first;
    first.words[0] = src->words[0];    // INFERRED: GetRow(src, 0) inlined
    first.words[1] = src->words[1];
    first.words[2] = src->words[2] & kRowTopMask;
    RowBitArray cur = RowSpread(first);
    for (int z = 0; z != kBitmap2dZDim; ++z) {
        RowBitArray next;
        if (z + 1 < kBitmap2dZDim) {
            RowBitArray raw;
            GetRow(src, z + 1, &raw);
            next = RowSpread(raw);
        } else {
            next.words[0] = next.words[1] = next.words[2] = 0;
        }
        RowBitArray out;
        for (int k = 0; k < 3; ++k)
            out.words[k] = prev.words[k] | cur.words[k] | next.words[k];
        SetRow(dst, z, out);
        prev = cur;
        cur = next;
    }
}

// Out-of-line copies of Convolve kernels 3..8 (no callers).

// @func 0x00bf4600
void sub_0bf4600(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src)
{
    sub_0bf4280(dst, src);
    sub_0bf4280(dst, dst);
}

// @func 0x00bf4620
void sub_0bf4620(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src)
{
    sub_0bf4280(dst, src);
    sub_0bf4400(dst, dst);
}

// @func 0x00bf4640
void sub_0bf4640(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src)
{
    sub_0bf4400(dst, src);
    sub_0bf4400(dst, dst);
}

// @func 0x00bf4660
void sub_0bf4660(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src)
{
    sub_0bf4280(dst, src);
    sub_0bf4280(dst, dst);
    sub_0bf4400(dst, dst);
}

// @func 0x00bf4690
void sub_0bf4690(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src)
{
    sub_0bf4280(dst, src);
    sub_0bf4400(dst, dst);
    sub_0bf4400(dst, dst);
}

// @func 0x00bf46c0
void sub_0bf46c0(Unk_Bitmap2d *dst, const Unk_Bitmap2d *src)
{
    sub_0bf4280(dst, src);
    sub_0bf4280(dst, dst);
    sub_0bf4280(dst, dst);
    sub_0bf4400(dst, dst);
}

// @func 0x00bf4700
// Resets the per-row extents of rows lo..hi (inclusive) and the overall extent.
// No callers.
void sub_0bf4700(Unk_0bf4700 *e, int lo, int hi)
{
    for (int i = lo; i <= hi; ++i) {
        e->rowMin[i] = kBitmap2dXDim;
        e->rowMax[i] = -1;
    }
    e->minValue = kBitmap2dXDim;
    e->maxValue = -1;
}

// @func 0x00bf47c0
// Rasterises a disc (centre x/z, radius in every lane of `radius`) into the row extents:
// rows lo..hi = clamp((int)(cz -+ r + 0.5)) to [0, 169] (hi = that - 1); per row z the
// columns (cx + 0.5) -+ sqrt(r^2 - (z + 0.5 - cz)^2), truncated to int16, rowMin clamped
// at 0 and rowMax at 169.  minValue/maxValue end as lo/hi even when lo > hi.
// 4 callers (nav code).  Same algorithm as TU 1398's 0xbfa1b0, which lacks the clamps.
void sub_0bf47c0(Unk_0bf4700 *e, const Unk_Vec4 &center, const Unk_Vec4 &radius)
{
    __m128 c = _mm_add_ps(_mm_set_ss(0.5f), center.m);
    __m128 r = radius.m;
    __m128 cz = _mm_permute_ps(c, 0xaa);
    int z0 = (int)(_mm_cvtss_f32(_mm_sub_ps(cz, r)) + 0.5f);
    int z1 = (int)(_mm_cvtss_f32(_mm_add_ps(r, cz)) + 0.5f);
    int lo = z0 >= 0 ? z0 : 0;
    int hi = (z1 - 1 < kBitmap2dZDim) ? z1 - 1 : kBitmap2dZDim - 1;
    sub_0bf4700(e, lo, hi);
    if (lo <= hi) {
        __m128 r2 = _mm_mul_ps(r, r);
        float czf = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(c), 1)));
        for (long z = lo; z <= hi; ++z) {
            float dz = ((float)(int)z + 0.5f) - czf;
            __m128 w = UnkV_SafeSqrt(_mm_sub_ps(r2, _mm_set1_ps(dz * dz)));
            int16_t mn = (int16_t)(int)_mm_cvtss_f32(_mm_sub_ps(c, w));
            e->rowMin[z] = mn < 0 ? 0 : mn;
            int16_t mx = (int16_t)(int)_mm_cvtss_f32(_mm_add_ps(c, w));
            e->rowMax[z] = mx >= kBitmap2dXDim ? kBitmap2dXDim - 1 : mx;
        }
    }
    e->minValue = lo;
    e->maxValue = hi;
}

// @func 0x00bf4a10
// Name [N]: own __func__ 'MakeQuadLs' (assert 'z1 >= z0', line 0x43a).
// Rasterises the quadrilateral quad[0..3] (cell units, x/z lanes) into the row extents.
// Empty (min 170, max -1) when it lies wholly below 0 or above 170 on x or z.  Rows
// zLo = max((int)(minZ + 0.5), 0) .. min((int)(maxZ + 0.5) - 1, 169) are reset; each
// edge (lower-z end first) with upper z > 0 and lower z < 170 widens rows
// [(int)(z0 + 0.5) clamped >= 0, (int)(z1 + 0.5) clamped <= 170) with the edge's x at
// the row centre (slope FLT_MAX when |dz| < FLT_MIN).  Finally minValue/maxValue are
// the first/last rows with a usable span, scanning from zLo up and from
// min((int)(maxZ + 0.5), 170) - 1 down.  Edges can write rows outside the reset range
// (when that range is empty) and the scans read rowMax[170]; reproduced as compiled.
void MakeQuadLs(Unk_0bf4700 *e, const Unk_Vec4 *quad)
{
    __m128 mx = _mm_set1_ps(-3.40282347e+38f);
    __m128 mn = _mm_set1_ps(3.40282347e+38f);
    for (int i = 0; i < 4; ++i)
        mx = _mm_max_ps(mx, quad[i].m);
    float mxX = _mm_cvtss_f32(mx);
    float mxZ = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(mx), 1)));
    if (0.0f > mxX || 0.0f > mxZ) {
        e->minValue = kBitmap2dXDim;
        e->maxValue = -1;
        return;
    }
    for (int i = 0; i < 4; ++i)
        mn = _mm_min_ps(mn, quad[i].m);
    const __m128 k170 = _mm_set1_ps(170.0f);
    if (UnkV_AllTrue(_mm_cmplt_ps(k170, UnkV_Splat0(mn))) ||
        UnkV_AllTrue(_mm_cmplt_ps(k170, UnkV_Splat2(mn)))) {
        e->minValue = kBitmap2dXDim;
        e->maxValue = -1;
        return;
    }
    float mnZ = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(mn), 1)));
    int z0i = (int)(mnZ + 0.5f);
    int z1i = (int)(mxZ + 0.5f);
    int zLo = z0i >= 0 ? z0i : 0;
    int zHi = (z1i - 1 < kBitmap2dZDim) ? z1i - 1 : kBitmap2dZDim - 1;
    for (long z = zLo; z <= zHi; ++z) {
        e->rowMin[z] = kBitmap2dXDim;
        e->rowMax[z] = -1;
    }
    e->minValue = kBitmap2dXDim;
    e->maxValue = -1;
    for (int i = 0; i < 4; ++i) {
        __m128 p0 = quad[i].m;
        __m128 p1 = quad[(i + 1) & 3].m;
        if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat2(p1), UnkV_Splat2(p0)))) {
            __m128 t = p0;
            p0 = p1;
            p1 = t;
        }
        __m128 z0 = UnkV_Splat2(p0);
        RECON_ASSERT(UnkV_AllTrue(_mm_cmple_ps(z0, UnkV_Splat2(p1))), "z1 >= z0",
                     kThisFile, "MakeQuadLs", 0x43a);
        float z1f = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(p1), 1)));
        if (!(z1f > 0.0f) || !UnkV_AllTrue(_mm_cmplt_ps(z0, k170)))
            continue;
        __m128 d = _mm_sub_ps(p1, p0);
        __m128 dz = UnkV_Splat2(d);
        __m128 slope = _mm_set1_ps(3.40282347e+38f);
        if (!(1.17549435e-38f > _mm_cvtss_f32(UnkV_Abs(dz))))
            slope = _mm_mul_ps(UnkV_Splat0(d), UnkV_RecipNR(dz));
        float z0f = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(p0), 1)));
        int rs = (int)(z0f + 0.5f);
        int re = (int)(z1f + 0.5f);
        rs = rs < 0 ? 0 : rs;
        re = re >= kBitmap2dZDim + 1 ? kBitmap2dZDim : re;
        if (rs >= re)
            continue;
        float s = _mm_cvtss_f32(slope);
        float c = s * 0.5f + _mm_cvtss_f32(_mm_sub_ps(UnkV_Splat0(p0), _mm_mul_ps(z0, slope)));
        c += 0.5f;
        float fz = (float)rs;
        for (long z = rs; z < re; ++z) {
            float x = c + s * fz;
            fz += 1.0f;
            int16_t xi = (int16_t)(int)x;
            e->rowMin[z] = e->rowMin[z] <= xi ? e->rowMin[z] : xi;
            e->rowMax[z] = e->rowMax[z] < xi ? xi : e->rowMax[z];
        }
    }
    long lo = zLo;
    for (;;) {
        if (e->rowMax[lo] < 0) {
            if (lo >= kBitmap2dZDim)
                break;
        } else if (lo > kBitmap2dZDim - 1 || e->rowMin[lo] <= kBitmap2dXDim - 1) {
            break;
        }
        ++lo;
    }
    long hi = z1i < kBitmap2dZDim + 1 ? z1i : kBitmap2dZDim;
    for (;;) {
        --hi;
        if (e->rowMax[hi] < 0) {
            if (hi <= 0)
                break;
        } else if (hi <= 0 || e->rowMin[hi] < kBitmap2dXDim) {
            break;
        }
    }
    e->minValue = (int)lo;
    e->maxValue = (int)hi;
}

// @func 0x00bf4ef0
// Sets (set = true) or clears every cell crossed by the segment a -> b (cell units, x/z
// lanes): grid DDA (Amanatides-Woo) with t = (corner - a) / (b - a) per axis, where 1/d
// is vrcpps plus one Newton step, an axis with |d| < FLT_MIN never steps (t = 2), and
// the walk ends once the boundary t taken exceeds 1.  Cells outside the grid are
// skipped, not clipped.  2 callers (nav code).
void sub_0bf4ef0(Unk_Bitmap2d *bm, const Unk_Vec4 &a, const Unk_Vec4 &b, bool set)
{
    const float kMin = 1.17549435e-38f;              // FLT_MIN (0x00800000)
    __m128 pa = a.m;
    __m128 d = _mm_sub_ps(b.m, pa);
    __m128 inv = UnkV_RecipNR(d);
    __m128 t0 = _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), pa), inv);
    __m128 dx = UnkV_Splat0(d);
    __m128 dz = UnkV_Splat2(d);
    if (_mm_cvtss_f32(UnkV_Abs(dx)) < kMin) {
        inv = _mm_blend_ps(inv, _mm_setzero_ps(), 1);
        t0 = _mm_blend_ps(t0, _mm_set_ss(2.0f), 1);
    }
    int iX = (int)_mm_cvtss_f32(pa);
    int iZ = (int)_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(pa), 1)));
    if (_mm_cvtss_f32(UnkV_Abs(dz)) < kMin) {
        t0 = _mm_blend_ps(t0, _mm_setr_ps(0.0f, 0.0f, 2.0f, 0.0f), 4);
        inv = _mm_blend_ps(inv, _mm_setzero_ps(), 4);
    }
    __m128 corner = _mm_setr_ps((float)iX, 0.0f, (float)iZ, 0.0f);
    __m128 stepX;
    int sx;
    if (UnkV_AllTrue(_mm_cmplt_ps(dx, _mm_setzero_ps()))) {
        stepX = _mm_set_ss(-1.0f);
        sx = -1;
    } else {
        stepX = _mm_set_ss(1.0f);
        corner = _mm_add_ps(corner, stepX);
        sx = 1;
    }
    __m128 stepZ;
    int sz;
    if (UnkV_AllTrue(_mm_cmplt_ps(dz, _mm_setzero_ps()))) {
        stepZ = _mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f);
        sz = -1;
    } else {
        stepZ = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        corner = _mm_add_ps(corner, stepZ);
        sz = 1;
    }
    const __m128 one = _mm_set1_ps(1.0f);
    __m128 t;
    do {
        if ((uint32_t)iX <= kBitmap2dXDim - 1 && (uint32_t)iZ <= kBitmap2dZDim - 1) {
            long cell = iZ * kBitmap2dXDim + iX;
            if (set)
                bm->words[(uint64_t)cell >> 6] |= 1ull << (cell & 63);
            else
                bm->words[(uint64_t)cell >> 6] &= ~(1ull << (cell & 63));
        }
        __m128 tv = _mm_add_ps(t0, _mm_mul_ps(inv, corner));
        __m128 tx = UnkV_Splat0(tv);
        __m128 tz = UnkV_Splat2(tv);
        if (UnkV_AllTrue(_mm_cmplt_ps(tx, tz))) {
            iX += sx;
            corner = _mm_add_ps(corner, stepX);
            t = tx;
        } else {
            iZ += sz;
            corner = _mm_add_ps(corner, stepZ);
            t = tz;
        }
    } while (!UnkV_AllTrue(_mm_cmplt_ps(one, t)));
}

// @func 0x00bf6970
// Clamps p (x, z lanes) into cell (iX, iZ) = [iX, iX + 1] x [iZ, iZ + 1], pulled in by
// 0.01 on each side whose neighbour cell is set (or outside the bit range).  The y/w
// lanes are clamped to [0, 0].  No callers.  Neighbour tests do not stop at row ends
// (cell - 1 / cell + 1 wrap to the adjacent row), as in the image.
Unk_Vec4 sub_0bf6970(const Unk_Bitmap2d *bm, int iX, int iZ, const Unk_Vec4 &p)
{
    float fx = (float)iX;
    float fz = (float)iZ;
    int cell = GetCellIndexXZ(iX, iZ);
    __m128 base = _mm_setr_ps(fx, 0.0f, fz, 0.0f);
    __m128 lo = base;
    __m128 hi = _mm_add_ps(base, _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f));
    uint32_t n = (uint32_t)(cell - 1);
    if (n > kBitmap2dCellCount - 1 || ((bm->words[n >> 6] >> (n & 63)) & 1))
        lo = _mm_add_ps(base, _mm_setr_ps(0.01f, 0.0f, 0.0f, 0.0f));
    n = (uint32_t)(cell + 1);
    if (n > kBitmap2dCellCount - 1 || ((bm->words[n >> 6] >> (n & 63)) & 1))
        hi = _mm_add_ps(hi, _mm_setr_ps(-0.01f, -0.0f, -0.0f, -0.0f));
    n = (uint32_t)(cell - kBitmap2dXDim);
    if (n > kBitmap2dCellCount - 1 || ((bm->words[n >> 6] >> (n & 63)) & 1))
        lo = _mm_add_ps(lo, _mm_setr_ps(0.0f, 0.0f, 0.01f, 0.0f));
    n = (uint32_t)(cell + kBitmap2dXDim);
    if (n > kBitmap2dCellCount - 1 || ((bm->words[n >> 6] >> (n & 63)) & 1))
        hi = _mm_add_ps(hi, _mm_setr_ps(-0.0f, -0.0f, -0.01f, -0.0f));
    return Unk_Vec4(_mm_max_ps(_mm_min_ps(p.m, hi), lo));
}

// @func 0x00bf5120
// Sets (set = true) or clears every cell inside the row extents (span rules and word
// masks as sub_0bf5a20).  The image has two copies of the row loop (one per value of
// `set`, the word loop vectorised two qwords at a time).  7 callers (nav code).
void sub_0bf5120(Unk_Bitmap2d *bm, const Unk_0bf4700 *e, bool set)
{
    for (long z = e->minValue; z <= e->maxValue; ++z) {
        int lo = e->rowMin[z];
        int hi = e->rowMax[z];
        if (hi <= lo || lo > kBitmap2dXDim - 1 || hi <= 0)
            continue;
        hi -= 1;
        if (lo < 0)
            lo = 0;
        if (hi >= kBitmap2dXDim)
            hi = kBitmap2dXDim - 1;
        uint32_t start = (uint32_t)GetCellIndexXZ(lo, (int)z);
        uint32_t end = (uint32_t)((int)z * kBitmap2dXDim + hi);
        uint32_t firstWord = start >> 6;
        uint32_t lastWord = end >> 6;
        if (firstWord > 0x1c3)
            firstWord = 0x1c3;
        if (lastWord > 0x1c3)
            lastWord = 0x1c3;
        for (uint32_t w = firstWord; w <= lastWord; ++w) {
            int64_t base = (int64_t)(w << 6);
            int64_t l = (int64_t)start - base;
            int64_t h = (int64_t)end - base;
            int64_t loBit = l > 0 ? l : 0;
            int64_t hiBit = h > 0 ? h : 0;
            if (loBit > 63)
                loBit = 63;
            if (hiBit > 63)
                hiBit = 63;
            uint64_t mask = (~0ull << loBit) & (~0ull >> (63 - hiBit));
            if (set)
                bm->words[w] |= mask;
            else
                bm->words[w] &= ~mask;
        }
    }
}

// @func 0x00bf5a20
// True when every cell inside the extents is set: rows e->minValue..e->maxValue, and in
// each row the columns rowMin[z] .. rowMax[z] - 1 (clamped to the grid; rows with an
// empty span are skipped).  All rows are visited.  No callers.
bool sub_0bf5a20(const Unk_Bitmap2d *bm, const Unk_0bf4700 *e)
{
    bool all = true;
    for (int z = e->minValue; z <= e->maxValue; ++z) {
        int lo = e->rowMin[z];
        int hi = e->rowMax[z];
        if (hi <= lo || lo > kBitmap2dXDim - 1 || hi <= 0)
            continue;
        hi -= 1;
        if (lo < 0)
            lo = 0;
        if (hi >= kBitmap2dXDim)
            hi = kBitmap2dXDim - 1;
        int start = GetCellIndexXZ(lo, z);
        int end = z * kBitmap2dXDim + hi;
        uint32_t firstWord = (uint32_t)start >> 6;
        uint32_t lastWord = (uint32_t)end >> 6;
        if (firstWord > 0x1c3)
            firstWord = 0x1c3;
        if (lastWord > 0x1c3)
            lastWord = 0x1c3;
        bool rowSet = true;
        for (uint32_t w = firstWord; w <= lastWord; ++w) {
            int64_t base = (int64_t)(uint32_t)((w << 6) & ~63u);
            int64_t l = (int64_t)start - base;
            int64_t h = (int64_t)end - base;
            int64_t loBit = l > 0 ? l : 0;
            int64_t hiBit = h > 0 ? h : 0;
            if (loBit > 63)
                loBit = 63;
            if (hiBit > 63)
                hiBit = 63;
            uint64_t mask = (~0ull << loBit) & (~0ull >> (63 - hiBit));
            if ((bm->words[w] & mask) != mask) {
                rowSet = false;
                break;
            }
        }
        all = all && rowSet;
    }
    return all;
}

// @func 0x00bf5c80
// Number of set cells inside the row extents (same span rules and word masks as
// sub_0bf5a20; per word popcount).  1 caller (0x1be830).
int sub_0bf5c80(const Unk_Bitmap2d *bm, const Unk_0bf4700 *e)
{
    int total = 0;
    for (long z = e->minValue; z <= e->maxValue; ++z) {
        int lo = e->rowMin[z];
        int hi = e->rowMax[z];
        if (hi <= lo || lo > kBitmap2dXDim - 1 || hi <= 0)
            continue;
        hi -= 1;
        if (lo < 0)
            lo = 0;
        if (hi >= kBitmap2dXDim)
            hi = kBitmap2dXDim - 1;
        uint32_t start = (uint32_t)GetCellIndexXZ(lo, (int)z);
        uint32_t end = (uint32_t)((int)z * kBitmap2dXDim + hi);
        uint32_t firstWord = start >> 6;
        uint32_t lastWord = end >> 6;
        if (firstWord > 0x1c3)
            firstWord = 0x1c3;
        if (lastWord > 0x1c3)
            lastWord = 0x1c3;
        uint64_t count = 0;
        for (uint32_t w = firstWord; w <= lastWord; ++w) {
            int64_t base = (int64_t)(w << 6);
            int64_t l = (int64_t)start - base;
            int64_t h = (int64_t)end - base;
            int64_t loBit = l > 0 ? l : 0;
            int64_t hiBit = h > 0 ? h : 0;
            if (loBit > 63)
                loBit = 63;
            if (hiBit > 63)
                hiBit = 63;
            uint64_t mask = (~0ull << loBit) & (~0ull >> (63 - hiBit));
            count += (uint64_t)__builtin_popcountll(bm->words[w] & mask);
        }
        total += (int)count;
    }
    return total;
}

// @func 0x00bf6f30
// Average of a per-cell value along the segment a -> b (cell units, x/z lanes): walks
// the major axis (|dz| > |dx| -> z) one cell per step from (int)min to
// (int)min(max, 169), the minor coordinate clamped to [0, 169], adding *setValue for
// set cells and *clearValue for clear ones; the sum is scaled by |b - a| (3D length,
// SafeSqrt) / (major extent + 1).  Zero when the major extent < FLT_EPSILON.
// 2 callers (nav code).  The major-axis index is not clamped below 0 (asserts fire).
Unk_Vec4 sub_0bf6f30(const Unk_Bitmap2d *bm, const Unk_Vec4 &a, const Unk_Vec4 &b,
                     const Unk_Vec4 &clearValue, const Unk_Vec4 &setValue)
{
    float ax = _mm_cvtss_f32(a.m);
    float az = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(a.m), 1)));
    float bx = _mm_cvtss_f32(b.m);
    float bz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(b.m), 1)));
    __m128 ad = UnkV_Abs(_mm_permute_ps(_mm_sub_ps(b.m, a.m), 0xe2));
    float adz = _mm_cvtss_f32(ad);
    float adx = _mm_cvtss_f32(_mm_movehdup_ps(ad));
    bool zMajor = adz > adx;
    float aMin = zMajor ? ax : az;
    float bMaj = zMajor ? bz : bx;
    float aMaj = zMajor ? az : ax;
    float bMin = zMajor ? bx : bz;
    float lo = bMaj < aMaj ? bMaj : aMaj;
    float hi = aMaj > bMaj ? aMaj : bMaj;
    float len = hi - lo;
    if (len < 1.1920929e-07f)                      // FLT_EPSILON
        return Unk_Vec4(_mm_setzero_ps());
    int i = (int)lo;
    int last = (int)(hi < 169.0f ? hi : 169.0f);
    __m128 acc = _mm_setzero_ps();
    if (i <= last) {
        bool bFirst = bMaj < aMaj;
        float minor = bFirst ? bMin : aMin;
        float slope = ((bFirst ? aMin : bMin) - minor) / len;
        for (;; ++i) {
            float m = minor > 0.0f ? minor : 0.0f;
            m = m < 169.0f ? m : 169.0f;
            int iMinor = (int)m;
            int iX = zMajor ? iMinor : i;
            int iZ = zMajor ? i : iMinor;
            int cell = GetCellIndexXZ(iX, iZ);
            minor += slope;
            acc = _mm_add_ps(acc, TestBit(bm, cell) ? setValue.m : clearValue.m);
            if (i >= last)
                break;
        }
    }
    __m128 d = _mm_sub_ps(b.m, a.m);
    __m128 dist = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    __m128 r = UnkV_RecipNR(_mm_set1_ps(len + 1.0f));
    return Unk_Vec4(_mm_mul_ps(r, _mm_mul_ps(acc, dist)));
}

// @func 0x00bf61c0
// Casts four axis rays (+x, -x, +z, -z, each scaled by `range`) from `origin` and
// returns, per lane, `range` reduced to the nearest hit distance (xz length from origin
// to the hit position + 0.70711); a ray whose start cell already counts as a hit
// (result 1) sets every lane to 0.70711.  The ray test is sub_0bf2e90 with !flag.
// No callers.  UNRESOLVED: why the per-lane minimum mixes the four rays.
Unk_Vec4 sub_0bf61c0(const Unk_Bitmap2d *bm, bool flag, const Unk_Vec4 &origin,
                     const Unk_Vec4 &range)
{
    static const float kDirs[4][4] = {
        { 1.0f, 0.0f, 0.0f, 0.0f }, { -1.0f, 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, -1.0f, 0.0f },
    };
    __m128 out = range.m;
    Unk_Bitmap2dRay ray;
    _mm_storeu_ps(ray.origin, origin.m);
    for (int i = 0; i < 4; ++i) {
        _mm_storeu_ps(ray.dir, _mm_mul_ps(_mm_loadu_ps(kDirs[i]), range.m));
        sub_0bf2e90(bm, &ray, !flag);
        uint32_t r = ray.result & 0x7f;
        if (r == 1) {
            out = _mm_set1_ps(0.70711f);
        } else if (r == 2) {
            __m128 d = _mm_sub_ps(origin.m, _mm_loadu_ps(ray.hitPos));
            d = _mm_mul_ps(d, d);
            __m128 d2 = _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d));
            out = _mm_min_ps(out, _mm_add_ps(UnkV_SafeSqrt(d2), _mm_set1_ps(0.70711f)));
        }
    }
    return Unk_Vec4(out);
}

// @func 0x00bf6370
// Nearest cell whose bit equals `flag` around pos: the search radius r is the four-ray
// probe of sub_0bf61c0 (inlined in the image: rays +x, -x, +z, -z scaled by `range`,
// cast with !flag); then every cell centre in the clamped square pos -+ r (x/z) whose
// bit == flag and whose squared xz distance to pos is below the best so far (initially
// r^2) is taken.  Returns false (out untouched) when none qualifies.  7 callers.
bool sub_0bf6370(const Unk_Bitmap2d *bm, bool flag, const Unk_Vec4 &pos,
                 const Unk_Vec4 &range, int *outCell)
{
    __m128 r = sub_0bf61c0(bm, flag, pos, range).m;
    const __m128 kXZ = _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f);
    __m128 p = _mm_mul_ps(kXZ, pos.m);
    __m128 ext = _mm_mul_ps(r, kXZ);
    __m128 lo = _mm_sub_ps(p, ext);
    __m128 hi = _mm_add_ps(p, ext);
    int x0 = (int)_mm_cvtss_f32(lo);
    int x1 = (int)_mm_cvtss_f32(hi);
    int z0 = (int)_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(lo), 1)));
    int z1 = (int)_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(hi), 1)));
    int xLo = x0 < 0 ? 0 : (x0 >= kBitmap2dXDim ? kBitmap2dXDim - 1 : x0);
    int zLo = z0 < 0 ? 0 : (z0 >= kBitmap2dZDim ? kBitmap2dZDim - 1 : z0);
    int xHi = x1 < 0 ? 0 : (x1 >= kBitmap2dXDim ? kBitmap2dXDim - 1 : x1);
    int zHi = z1 < 0 ? 0 : (z1 >= kBitmap2dZDim ? kBitmap2dZDim - 1 : z1);
    if (zLo > zHi)
        return false;
    __m128 best = _mm_mul_ps(r, r);
    bool found = false;
    int bestCell = -1;
    __m128 rowStart = _mm_add_ps(_mm_setr_ps((float)xLo, 0.0f, (float)zLo, 0.0f),
                                 _mm_setr_ps(0.5f, 0.0f, 0.5f, 0.0f));
    for (int z = zLo; z <= zHi; ++z) {
        __m128 c = rowStart;
        for (int x = xLo; x <= xHi; ++x) {
            int cell = GetCellIndexXZ(x, z);
            if (TestBit(bm, cell) == flag) {
                __m128 d = _mm_sub_ps(p, c);
                d = _mm_mul_ps(d, d);
                __m128 d2 = _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d));
                if (UnkV_AllTrue(_mm_cmplt_ps(d2, best))) {
                    best = d2;
                    bestCell = cell;
                    found = true;
                }
            }
            c = _mm_add_ps(c, _mm_set_ss(1.0f));
        }
        rowStart = _mm_add_ps(rowStart, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    }
    if (!found)
        return false;
    *outCell = bestCell;
    return true;
}

// @func 0x00bf6b30
// Moves pos to the nearest cell whose bit is clear (sub_0bf6370 with flag false): the
// point is clamped into that cell 0.01 inside every blocked side (the sub_0bf6970 clamp,
// inlined in the image), then pushed 0.01 behind each diagonal plane through the cell
// centre selected by the neighbour-code table 0x0a32c80050104000 (normals as in
// sub_0bf34e0).  Writes *out and returns true when a cell was found.  1 caller.
bool sub_0bf6b30(const Unk_Bitmap2d *bm, const Unk_Vec4 &pos, const Unk_Vec4 &range,
                 Unk_Vec4 *out)
{
    int cell;
    if (!sub_0bf6370(bm, false, pos, range, &cell))
        return false;
    int iX, iZ;
    GetGridCoords(cell, &iX, &iZ);
    __m128 p = sub_0bf6970(bm, iX, iZ, pos).m;
    uint32_t mask = 0;
    uint32_t i = (uint32_t)(cell - kBitmap2dXDim);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask = 1;
    i = (uint32_t)(cell + 1);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 2;
    i = (uint32_t)(cell - 1);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 4;
    i = (uint32_t)(cell + kBitmap2dXDim);
    if (i > kBitmap2dCellCount - 1 || ((bm->words[i >> 6] >> (i & 63)) & 1))
        mask |= 8;
    uint32_t planes = (uint32_t)(0x0a32c80050104000ull >> (mask * 4)) & 0xf;
    if (planes != 0) {
        const float kH = 0.707107f;
        const float normals[4][4] = {
            { kH, 0.0f, kH, 0.0f }, { kH, 0.0f, -kH, 0.0f },
            { -kH, 0.0f, kH, 0.0f }, { -kH, 0.0f, -kH, 0.0f },
        };
        __m128 center = _mm_add_ps(_mm_setr_ps((float)iX, 0.0f, (float)iZ, 0.0f),
                                   _mm_setr_ps(0.5f, 0.0f, 0.5f, 0.0f));
        for (int k = 0; k < 4; ++k) {
            if (!((planes >> k) & 1))
                continue;
            __m128 n = _mm_loadu_ps(normals[k]);
            __m128 s = UnkV_Dot3(_mm_sub_ps(p, center), n);
            if (UnkV_AllTrue(_mm_cmple_ps(s, _mm_set1_ps(0.01f))))
                p = _mm_sub_ps(p, _mm_mul_ps(_mm_add_ps(s, _mm_set1_ps(-0.01f)), n));
        }
    }
    *out = Unk_Vec4(p);
    return true;
}
