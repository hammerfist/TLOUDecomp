// Reconstruction of TU 1398 (0xbf8680..0xbfd758, 49 functions): a 128 x 128 instance of
// the bit-grid template from ndlib/util/bitmap-2d.h.
//
// Path evidence: the only file-path string the TU references is '.\ndlib/util/bitmap-2d.h'
// (43 references, all as the __FILE__ of inlined asserts).  That proves the TU includes
// the header and instantiates its code; it does NOT name the TU's own .cpp, so the file
// stays in src/unsorted/.  TU 1395 (bitmap-2d.cpp) is a 170 x 170 instance of the same
// header (see unk/ndlib-util.h); this TU's grid is 128 x 128 (bounds 0x80 / 0x4000).
//
// Names [N] from assert texts in bitmap-2d.h: GetCellIndex (lines 0xd4/0xd5,
// "iX >= 0 && iX < kXDim", "iZ >= 0 && iZ < kZDim"), GetGridCoords (0xdb,
// "iCell<kCellCount"), SetBit (0x19b), ClearBit (0x1a4), IsBitSet (0x1ad, "i<kMaxBits").
// Only 0xbfc8c0 is an out-of-line copy of one of them (GetCellIndex); the others are
// inlined and every other function keeps its sub_ name.
//
// Bit order: bit i lives in words[i >> 6] under mask 0x8000000000000000 >> (i & 63)
// (MSB first); cell index = iZ * 128 + iX, so a grid row is two qwords.
//
// All 49 functions are reconstructed.  Bit-exactness of the float paths (vrcpps /
// vrsqrtps with one Newton step) holds only on Jaguar-class CPUs.

#include <stdint.h>
#include <stddef.h>

#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"
#include "unk/simd-vec.h"

enum {
    kXDim = 128,
    kZDim = 128,
    kMaxBits = kXDim * kZDim,      // 0x4000
    kNumWords = kMaxBits / 64,     // 0x100
};

static const char kBitmapHeader[] = ".\\ndlib/util/bitmap-2d.h";

// Ray state of the grid ray march sub_0bf9060 (0x60 bytes: frame slot in 0xbfb260).
struct Unk_GridRay128 {
    __m128   origin;       // +0x00 [V 0xbf907a] start (x, z used)
    __m128   delta;        // +0x10 [V 0xbf90b4] full ray vector
    __m128   field_20;     // +0x20 UNRESOLVED (not touched by sub_0bf9060)
    __m128   hitPos;       // +0x30 [V 0xbf9554] origin + t * delta at the hit
    __m128   field_40;     // +0x40 [V 0xbf958e] face normal of the hit (0 if none)
    uint8_t  flags;        // +0x50 [V] bits 0..6 result (0 origin outside, 1 start cell
                           //       differs, 2 hit, 3 left the grid, 4 no hit / tiny
                           //       delta; see sub_0bf9060), bit 7 preserved
    uint8_t  pad_51[3];
    uint32_t hitCell;      // +0x54 [V 0xbf9559]
    uint32_t lastCell;     // +0x58 [V 0xbf955c]
    uint32_t pad_5c;
};

void sub_0bf9060(const Unk_Bitmap2d128 *b, Unk_GridRay128 *ray, bool flag);

static const uint64_t kTopBit = 0x8000000000000000ull;

// ---- inlined header helpers -------------------------------------------------------

static inline int CellIndex(const Unk_Vec4 &pos, int &iX, int &iZ)
{
    float fx = _mm_cvtss_f32(pos.m);
    iX = (int)fx;
    float fz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(pos.m), 1)));
    iZ = (int)fz;
    RECON_ASSERT(iX >= 0 && iX < kXDim, "iX >= 0 && iX < kXDim", kBitmapHeader, "GetCellIndex", 0xd4);
    RECON_ASSERT(iZ >= 0 && iZ < kZDim, "iZ >= 0 && iZ < kZDim", kBitmapHeader, "GetCellIndex", 0xd5);
    return iZ * kXDim + iX;
}

static inline uint64_t BitMask(uint32_t i)
{
    return kTopBit >> (i & 63);
}

// Lane 2 (z) of a vector as a scalar.
static inline float Lane2(__m128 v)
{
    return _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1)));
}

static inline int Clamp127(int v)
{
    if (v < 0)
        v = 0;
    if (v >= kXDim)
        v = kXDim - 1;
    return v;
}

// GetCellIndex(iX, iZ) of bitmap-2d.h (asserts both coordinates).
static inline uint32_t CellIndexXZ(int iX, int iZ)
{
    RECON_ASSERT((uint32_t)iX < kXDim, "iX >= 0 && iX < kXDim", kBitmapHeader, "GetCellIndex", 0xd4);
    RECON_ASSERT((uint32_t)iZ < kZDim, "iZ >= 0 && iZ < kZDim", kBitmapHeader, "GetCellIndex", 0xd5);
    return (uint32_t)(iZ * kXDim + iX);
}

static inline bool IsBitSet(const Unk_Bitmap2d128 *b, uint32_t i)
{
    RECON_ASSERT(i < kMaxBits, "i<kMaxBits", kBitmapHeader, "IsBitSet", 0x1ad);
    return (b->words[i >> 6] & BitMask(i)) != 0;
}

// Unchecked neighbour test: an index outside the grid counts as set.
static inline bool IsSetOrOutside(const Unk_Bitmap2d128 *b, uint32_t i)
{
    if (i > kMaxBits - 1)
        return true;
    return (b->words[i >> 6] & BitMask(i)) != 0;
}

// 4-bit code of the set/outside neighbours: 1 = -Z row, 2 = +X, 4 = -X, 8 = +Z row.
// No X wrap check: the +-1 neighbours of an edge cell are in the adjacent row.
static inline uint32_t NeighbourCode(const Unk_Bitmap2d128 *b, uint32_t i)
{
    uint32_t code = 0;
    if (IsSetOrOutside(b, i - kXDim))
        code = 1;
    if (IsSetOrOutside(b, i + 1))
        code |= 2;
    if (IsSetOrOutside(b, i - 1))
        code |= 4;
    if (IsSetOrOutside(b, i + kXDim))
        code |= 8;
    return code;
}

// Row dilation by one cell in X (both directions), on the 128-bit row {w0, w1}.
static inline void DilateRowX(uint64_t w0, uint64_t w1, uint64_t &o0, uint64_t &o1)
{
    o0 = (w0 >> 1) | (w1 >> 63) | ((w0 << 1) | w0);
    o1 = (w1 >> 1) | (w1 << 1) | ((w0 << 63) | w1);
}

// ---- functions ---------------------------------------------------------------------

// @func 0x00bf8680 sym=_ZL11sub_0bf8680PcmPKcz

// @func 0x00bf8740 sym=_ZL11sub_0bf8740PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bf8680, sub_0bf8740)

// @func 0x00bf8860
// Returns grid row `row` (two qwords, by value in rax:rdx).  No bounds check.
Unk_Bitmap2d128Row sub_0bf8860(const Unk_Bitmap2d128 *b, uint32_t row)
{
    Unk_Bitmap2d128Row r;
    r.w[0] = b->words[row * 2];
    r.w[1] = b->words[row * 2 + 1];
    return r;
}

// @func 0x00bf8870
// Stores grid row `row`.  No bounds check.
void sub_0bf8870(Unk_Bitmap2d128 *b, uint32_t row, const Unk_Bitmap2d128Row *src)
{
    // Q14: the first slot address is formed before the word is loaded (register order).
    uint64_t *dst = &b->words[row * 2];
    dst[0] = src->w[0];
    b->words[row * 2 + 1] = src->w[1];
}

// @func 0x00bf8890
// Clears every bit.
void sub_0bf8890(Unk_Bitmap2d128 *b)
{
    // Q14: Write one 128-bit bitmap row at a time.
    auto word = b->words;
    for (int remaining = kNumWords; remaining > 0; remaining -= 2) {
        *word++ = 0;
        *word++ = 0;
    }
}

// @func 0x00bf88c0
// Sets every bit.
void sub_0bf88c0(Unk_Bitmap2d128 *b)
{
    // Q14: Write one 128-bit bitmap row at a time.
    auto word = b->words;
    for (int remaining = kNumWords; remaining > 0; remaining -= 2) {
        *word++ = ~0ull;
        *word++ = ~0ull;
    }
}

// @func 0x00bf88f0
// Number of set bits (popcnt per word).
uint64_t sub_0bf88f0(const Unk_Bitmap2d128 *b)
{
    uint64_t n = 0;
    for (long i = 0; i < kNumWords; ++i)
        n += (uint64_t)__builtin_popcountll(b->words[i]);
    return n;
}

// Index of the first set bit of a non-zero word, MSB first.  The image isolates the top
// set bit (1 << (63 - lzcnt)) and takes lzcnt of that; written the same way.
static inline int FirstBitOfWord(uint64_t v)
{
    int top = 63 - (int)_lzcnt_u64(v);
    return (int)_lzcnt_u64(1ull << top);
}

// @func 0x00bf8920
// Index of the first set bit, -1 when none.
int sub_0bf8920(const Unk_Bitmap2d128 *b)
{
    for (long w = 0; w < kNumWords; ++w) {
        uint64_t v = b->words[w];
        if (v != 0)
            return FirstBitOfWord(v) + ((int)w << 6);
    }
    return -1;
}

// @func 0x00bf8970
// Index of the first clear bit, -1 when none.
int sub_0bf8970(const Unk_Bitmap2d128 *b)
{
    for (long w = 0; w < kNumWords; ++w) {
        uint64_t v = b->words[w];
        if (v != ~0ull)
            return FirstBitOfWord(~v) + ((int)w << 6);
    }
    return -1;
}

// @func 0x00bf89c0
// Index of the first set bit after `start` (exclusive), -1 when none.  No bounds check
// on start.
int sub_0bf89c0(const Unk_Bitmap2d128 *b, int start)
{
    int w = start >> 6;
    uint64_t v = b->words[w] & ((kTopBit >> (start & 63)) - 1);
    if (v != 0)
        return FirstBitOfWord(v) + (w << 6);
    for (long i = (long)w + 1; i <= kNumWords - 1; ++i) {
        v = b->words[i];
        if (v != 0)
            return FirstBitOfWord(v) + ((int)i << 6);
    }
    return -1;
}

// @func 0x00bf8a50
// Index of the first clear bit after `start` (exclusive), -1 when none.
int sub_0bf8a50(const Unk_Bitmap2d128 *b, int start)
{
    int w = start >> 6;
    uint64_t v = ~b->words[w] & ((kTopBit >> (start & 63)) - 1);
    if (v != 0)
        return FirstBitOfWord(v) + (w << 6);
    for (long i = (long)w + 1; i <= kNumWords - 1; ++i) {
        v = b->words[i];
        if (v != ~0ull)
            return FirstBitOfWord(~v) + ((int)i << 6);
    }
    return -1;
}

// @func 0x00bf8af0
// Each pass handles one 128-bit row as two consecutive 64-bit words.
// dst = a | b.
void sub_0bf8af0(Unk_Bitmap2d128 *dst, const Unk_Bitmap2d128 *a, const Unk_Bitmap2d128 *b)
{
    // Q14: Use this loop form to match the index and address calculation.
    auto out = dst->words;
    auto left = a->words;
    auto right = b->words;
    for (int remaining = kNumWords; remaining > 0; remaining -= 2) {
        *out++ = *left++ | *right++;
        *out++ = *left++ | *right++;
    }
}

// @func 0x00bf8b30
// dst = a & b.
void sub_0bf8b30(Unk_Bitmap2d128 *dst, const Unk_Bitmap2d128 *a, const Unk_Bitmap2d128 *b)
{
    // Q14: Use this loop form to match the index and address calculation.
    auto out = dst->words;
    auto left = a->words;
    auto right = b->words;
    for (int remaining = kNumWords; remaining > 0; remaining -= 2) {
        *out++ = *left++ & *right++;
        *out++ = *left++ & *right++;
    }
}

// @func 0x00bf8b70
// dst = a & ~b.
void sub_0bf8b70(Unk_Bitmap2d128 *dst, const Unk_Bitmap2d128 *a, const Unk_Bitmap2d128 *b)
{
    // Q14: Use this loop form to match the index and address calculation.
    auto out = dst->words;
    auto left = a->words;
    auto right = b->words;
    for (int remaining = kNumWords; remaining > 0; remaining -= 2) {
        *out++ = *left++ & ~*right++;
        *out++ = *left++ & ~*right++;
    }
}

// @func 0x00bf8bb0
// dst = ~src.
void sub_0bf8bb0(Unk_Bitmap2d128 *dst, const Unk_Bitmap2d128 *src)
{
    // Q14: Use this loop form to match the index and address calculation.
    auto out = dst->words;
    auto in = src->words;
    for (int remaining = kNumWords; remaining > 0; remaining -= 2) {
        *out++ = ~*in++;
        *out++ = ~*in++;
    }
}

// @func 0x00bf8bf0
// dst = src.
void sub_0bf8bf0(Unk_Bitmap2d128 *dst, const Unk_Bitmap2d128 *src)
{
    // Q14: Use this loop form to match the index and address calculation.
    auto out = dst->words;
    auto in = src->words;
    for (int remaining = kNumWords; remaining > 0; remaining -= 2) {
        *out++ = *in++;
        *out++ = *in++;
    }
}

// @func 0x00bf8c20
// dst = (b & mask) | (a & ~mask).
void sub_0bf8c20(Unk_Bitmap2d128 *dst, const Unk_Bitmap2d128 *a, const Unk_Bitmap2d128 *b,
                 const Unk_Bitmap2d128 *mask)
{
    // Q14: Use this loop form to match the index and address calculation.
    auto out = dst->words;
    auto left = a->words;
    auto right = b->words;
    auto select = mask->words;
    for (int remaining = kNumWords; remaining > 0; remaining -= 2) {
        const auto bits0 = *select++;
        *out++ = (*left++ & ~bits0) | (*right++ & bits0);
        const auto bits1 = *select++;
        *out++ = (*left++ & ~bits1) | (*right++ & bits1);
    }
}

// Mask of the bits [start, end] inside one grid row (row = start >> 7; only bits 0..6
// of `end` are used).  Built like the image: two 128-bit shifts of all-ones whose
// whole-qword part comes from a small table.  The in-word shifts use the hardware's
// count masking (a count of 64 acts as 0), which here never changes the result.
static inline void RowRangeMask(uint32_t start, uint32_t end, uint64_t &m0, uint64_t &m1)
{
    const uint64_t kLow[3] = {0, ~0ull, ~0ull};
    const uint64_t kHigh[3] = {~0ull, ~0ull, 0};
    uint32_t h = (start >> 6) & 1;
    uint32_t s = start & 63;
    uint64_t a0 = kLow[h ^ 1];
    uint64_t a1 = kLow[2 - h];
    uint64_t lo1 = (a0 << ((64 - s) & 63)) | (a1 >> s);
    uint64_t lo0 = a0 >> s;
    uint32_t g = (~end & 0x40) >> 6;
    uint32_t r = ~end & 0x3f;
    uint64_t b0 = kHigh[g];
    uint64_t b1 = kHigh[g + 1];
    uint64_t hi0 = (b1 >> ((64 - r) & 63)) | (b0 << r);
    uint64_t hi1 = b1 << r;
    m0 = hi0 & lo0;
    m1 = hi1 & lo1;
}

// @func 0x00bf8c80
// Sets the bits [start, end] of the row containing `start`.
void sub_0bf8c80(Unk_Bitmap2d128 *b, uint32_t start, uint32_t end)
{
    uint32_t row = start >> 7;
    uint64_t m0, m1;
    RowRangeMask(start, end, m0, m1);
    b->words[row * 2] |= m0;
    b->words[row * 2 + 1] |= m1;
}

// @func 0x00bf8d80
// Clears the bits [start, end] of the row containing `start`.
void sub_0bf8d80(Unk_Bitmap2d128 *b, uint32_t start, uint32_t end)
{
    uint32_t row = start >> 7;
    uint64_t m0, m1;
    RowRangeMask(start, end, m0, m1);
    b->words[row * 2] &= ~m0;
    b->words[row * 2 + 1] &= ~m1;
}

// @func 0x00bf8e80
// True when every bit [start, end] of the row containing `start` is set.
bool sub_0bf8e80(const Unk_Bitmap2d128 *b, uint32_t start, uint32_t end)
{
    uint32_t row = start >> 7;
    uint64_t m0, m1;
    RowRangeMask(start, end, m0, m1);
    return (b->words[row * 2] & m0) == m0 && (b->words[row * 2 + 1] & m1) == m1;
}

// @func 0x00bf8f70
// True when every bit [start, end] of the row containing `start` is clear.
bool sub_0bf8f70(const Unk_Bitmap2d128 *b, uint32_t start, uint32_t end)
{
    uint32_t row = start >> 7;
    uint64_t m0, m1;
    RowRangeMask(start, end, m0, m1);
    return (~b->words[row * 2] & m0) == m0 && (~b->words[row * 2 + 1] & m1) == m1;
}

// @func 0x00bf95a0
// True when the point (x, z of `pos`) is blocked: outside the grid, in a set cell, or in
// a corner triangle of a free cell that the neighbour pattern closes off.  The cell is
// split by its two diagonals' half-planes (fz > fx, fx + fz > 1); the 64-bit constant is
// a 4 x 16 truth table indexed by (quadrant, NeighbourCode).
bool sub_0bf95a0(const Unk_Bitmap2d128 *b, const Unk_Vec4 &pos)
{
    float fx = _mm_cvtss_f32(pos.m);
    float fz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(pos.m), 1)));
    int ix = (int)fx;
    int iz = (int)fz;
    if ((uint32_t)(iz | ix) > kXDim - 1)
        return true;
    int cx, cz;
    uint32_t i = (uint32_t)CellIndex(pos, cx, cz);
    if (IsBitSet(b, i))
        return true;
    float dx = fx - (float)ix;
    float dz = fz - (float)iz;
    uint32_t above = dz > dx;
    uint32_t far = dx + dz > 1.0f;
    uint32_t code = NeighbourCode(b, i);
    return ((0x7c0070a04c8828a8ull >> (((far + above * 2) << 4) | code)) & 1) != 0;
}

// @func 0x00bf97c0
// Maps the neighbour pattern of cell i (NeighbourCode) through the 16-entry nibble table
// 0x0a32c80050104000.  INFERRED: a marching-squares style edge/shape code.
uint32_t sub_0bf97c0(const Unk_Bitmap2d128 *b, uint32_t i)
{
    uint32_t code = NeighbourCode(b, i);
    return (uint32_t)(0x0a32c80050104000ull >> (code << 2)) & 0xf;
}

// @func 0x00bf9060
// Grid ray march (x/z) from ray->origin along ray->delta (t in [0, 1]), cell by cell,
// until a cell whose bit differs from `flag`.  Result in ray->flags bits 0..6 (bit 7
// kept):
//   0  origin outside the grid: hitPos = origin, field_40 = 0 (cells untouched);
//   1  the start cell already differs: hitPos = origin, field_40 = 0, hitCell = lastCell
//      = start cell;
//   4  |delta|^2 < 1e-6 (no march), same outputs as 1; also the value kept when the
//      march ends inside the grid without a hit;
//   3  kept when the ray leaves the grid (the far-boundary t at 0.5 / 127.5 is < 1)
//      without a hit; for 3 / 4 without a hit: lastCell = last cell, hitPos =
//      origin + delta;
//   2  hit: hitPos = origin + max(t, 0) * delta at the entry boundary, field_40 = the
//      face normal (minus the step direction), hitCell = hit cell, lastCell = the cell
//      before it.
// The start z is clamped into the grid (it is already inside), x is not.  An axis with
// |delta| < FLT_MIN gets t = 2.  Callers: sub_0bf9870, sub_0bfb260, sub_0bfb410.
void sub_0bf9060(const Unk_Bitmap2d128 *b, Unk_GridRay128 *ray, bool flag)
{
    __m128 origin = ray->origin;
    int ix = (int)_mm_cvtss_f32(origin);
    int iz = (int)Lane2(origin);
    if ((uint32_t)(iz | ix) >= kXDim) {
        ray->flags &= 0x80;
        ray->hitPos = origin;
        ray->field_40 = _mm_setzero_ps();
        return;
    }
    __m128 d = ray->delta;
    int izc = iz < 0 ? 0 : iz;
    if (izc >= kZDim)
        izc = kZDim - 1;
    uint32_t cell = CellIndexXZ(ix, izc);
    uint32_t result;
    if ((int)(IsBitSet(b, cell) ^ flag) == 1) {
        result = 1;
    } else if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), _mm_set1_ps(1e-6f)))) {
        result = 4;
    } else {
        __m128 invD = UnkV_RecipNR(d);
        __m128 tBase = _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), origin), invD);
        const __m128 absMask = _mm_castsi128_ps(_mm_cvtsi32_si128(0x7fffffff));
        __m128 dx = UnkV_Splat0(d);
        if (1.17549435e-38f > _mm_cvtss_f32(_mm_and_ps(dx, absMask))) {
            invD = _mm_blend_ps(invD, _mm_setzero_ps(), 1);
            tBase = _mm_blend_ps(tBase, _mm_set_ss(2.0f), 1);
        }
        __m128 dz = UnkV_Splat2(d);
        if (1.17549435e-38f > _mm_cvtss_f32(_mm_and_ps(dz, absMask))) {
            tBase = _mm_blend_ps(tBase, _mm_setr_ps(0.0f, 0.0f, 2.0f, 0.0f), 4);
            invD = _mm_blend_ps(invD, _mm_setzero_ps(), 4);
        }
        __m128 cellF = _mm_setr_ps((float)ix, 0.0f, (float)izc, 0.0f);
        __m128 xinc = _mm_set_ss(1.0f);
        __m128 farEdge;
        int stepX;
        if (UnkV_AllTrue(_mm_cmplt_ps(dx, _mm_setzero_ps()))) {
            farEdge = _mm_setr_ps(0.5f, 0.0f, 0.5f, 0.0f);
            xinc = _mm_set_ss(-1.0f);
            stepX = -1;
        } else {
            farEdge = _mm_setr_ps(127.5f, 0.0f, 0.5f, 0.0f);
            cellF = _mm_add_ps(cellF, xinc);
            stepX = 1;
        }
        __m128 zinc;
        int stepZ;
        if (UnkV_AllTrue(_mm_cmplt_ps(dz, _mm_setzero_ps()))) {
            zinc = _mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f);
            stepZ = -kXDim;
        } else {
            zinc = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
            farEdge = _mm_add_ps(farEdge, _mm_setr_ps(0.0f, 0.0f, 127.0f, 0.0f));
            stepZ = kXDim;
            cellF = _mm_add_ps(cellF, zinc);
        }
        __m128 te = _mm_add_ps(tBase, _mm_mul_ps(invD, farEdge));
        __m128 tExit = _mm_min_ps(UnkV_Splat0(te), UnkV_Splat2(te));
        const __m128 one = _mm_set1_ps(1.0f);
        bool leaves = UnkV_AllTrue(_mm_cmplt_ps(tExit, one));
        if (!leaves)
            tExit = one;
        ray->flags = (uint8_t)((ray->flags & 0x80) | (leaves ? 3 : 4));
        __m128 tLimit = _mm_min_ps(tExit, one);
        for (;;) {
            uint32_t prev = cell;
            __m128 t = _mm_add_ps(tBase, _mm_mul_ps(invD, cellF));
            __m128 tz = UnkV_Splat2(t);
            __m128 tt = UnkV_Splat0(t);
            bool alongX = UnkV_AllTrue(_mm_cmplt_ps(tt, tz));
            __m128 inc = xinc;
            if (!alongX) {
                inc = zinc;
                tt = tz;
            }
            if (UnkV_AllTrue(_mm_cmplt_ps(tLimit, tt))) {
                ray->lastCell = prev;
                ray->hitPos = _mm_add_ps(ray->origin, ray->delta);
                return;
            }
            cell = prev + (alongX ? stepX : stepZ);
            bool set = IsBitSet(b, cell);
            cellF = _mm_add_ps(cellF, inc);
            if ((int)(set ^ flag) == 1) {
                ray->flags = (uint8_t)((ray->flags & 0x80) | 2);
                ray->hitPos = _mm_add_ps(_mm_mul_ps(_mm_max_ps(tt, _mm_setzero_ps()), ray->delta),
                                         ray->origin);
                ray->hitCell = cell;
                ray->lastCell = prev;
                ray->field_40 = _mm_sub_ps(_mm_setzero_ps(), alongX ? xinc : zinc);
                return;
            }
        }
    }
    ray->flags = (uint8_t)((ray->flags & 0x80) | result);
    ray->hitPos = ray->origin;
    ray->field_40 = _mm_setzero_ps();
    ray->hitCell = cell;
    ray->lastCell = cell;
}

// Corner-cut directions of a cell (the 45-degree chamfers), indexed by the bits of the
// sub_0bf97c0 nibble (table 0x118cf50..0x118cf8f).
static const float kCornerNormals[4][4] = {
    { 0.70710677f, 0.0f,  0.70710677f, 0.0f},
    { 0.70710677f, 0.0f, -0.70710677f, 0.0f},
    {-0.70710677f, 0.0f,  0.70710677f, 0.0f},
    {-0.70710677f, 0.0f, -0.70710677f, 0.0f},
};

static inline __m128 SplatHSum3(__m128 a, __m128 b)
{
    return UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(a, b)));
}

// sqrt(x^2 + z^2) splatted (SafeSqrt form).
static inline __m128 LengthXZ(__m128 v)
{
    __m128 sq = _mm_mul_ps(v, v);
    return UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
}

// @func 0x00bf9870
// Ray march (sub_0bf9060) with chamfered cell corners: when `flag` is false and the march
// ended with result 2 or 4, the cell ray->lastCell's neighbour pattern (sub_0bf97c0
// nibble) selects which 45-degree corner planes of that cell exist.  Each plane through
// the cell centre with normal kCornerNormals[k] that the ray enters (delta.n < 0) at a
// parameter 0 <= t below the current hit parameter (|hit - origin| / |delta| in X/Z)
// becomes the new hit: result 2 (bit 7 kept), hitPos = origin + t * delta, field_40 =
// the plane normal, hitCell = lastCell.  No callers.
// UNRESOLVED: meaning of result 4; the centre vector also has 0.5 in y and w (the dot
// products are 3-component, so only y matters and the normals' y is 0).
void sub_0bf9870(const Unk_Bitmap2d128 *b, Unk_GridRay128 *ray, bool flag)
{
    sub_0bf9060(b, ray, flag);
    if (flag)
        return;
    uint32_t res = ray->flags & 0x7f;
    if (res != 4 && res != 2)
        return;
    uint32_t cell = ray->lastCell;
    uint32_t corners = (uint32_t)(0x0a32c80050104000ull >> (NeighbourCode(b, cell) << 2)) & 0xf;
    if (corners == 0)
        return;
    RECON_ASSERT(cell < kMaxBits, "iCell<kCellCount", kBitmapHeader, "GetGridCoords", 0xdb);
    __m128 center = _mm_add_ps(_mm_setr_ps((float)(int)(cell & 0x7f), 0.0f,
                                           (float)(int)(cell >> 7), 0.0f),
                               _mm_set1_ps(0.5f));
    __m128 origin = ray->origin;
    __m128 delta = ray->delta;
    __m128 normal = ray->field_40;
    __m128 hitDist = LengthXZ(_mm_sub_ps(ray->hitPos, origin));
    __m128 tHit = _mm_mul_ps(hitDist, UnkV_RecipNR(LengthXZ(delta)));
    __m128 best = tHit;
    for (long k = 0; k < 4; ++k) {
        if (!((corners >> k) & 1))
            continue;
        __m128 n = _mm_loadu_ps(kCornerNormals[k]);
        __m128 dn = SplatHSum3(delta, n);
        if (!UnkV_AllTrue(_mm_cmplt_ps(dn, _mm_setzero_ps())))
            continue;
        __m128 c = _mm_sub_ps(_mm_setzero_ps(), SplatHSum3(center, n));
        __m128 o = _mm_add_ps(SplatHSum3(origin, n), c);
        __m128 t = _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), o), UnkV_RecipNR(dn));
        if (!UnkV_AllTrue(_mm_cmple_ps(_mm_setzero_ps(), t)))
            continue;
        if (UnkV_AllTrue(_mm_cmplt_ps(t, best))) {
            normal = n;
            best = t;
        }
    }
    if (UnkV_AllTrue(_mm_cmplt_ps(best, tHit))) {
        ray->flags = (uint8_t)((ray->flags & 0x80) | 2);
        ray->hitPos = _mm_add_ps(origin, _mm_mul_ps(delta, best));
        ray->field_40 = normal;
        ray->hitCell = cell;
    }
}

// @func 0x00bf9fe0
// Row-by-row flood from row z0 to row z1 (either direction, inclusive): each row's
// cells become the X-connected spread, inside the free cells of `walls`, of the row's
// own bits plus the previous result row.  Returns true when any row changed.
bool sub_0bf9fe0(Unk_Bitmap2d128 *fill, const Unk_Bitmap2d128 *walls, int z0, int z1)
{
    int d = z1 - z0;
    int step = d > 0 ? 1 : -1;
    int n = d < 0 ? -d : d;
    if (n < 0)
        return false;
    bool changed = false;
    uint64_t c0 = 0, c1 = 0;
    for (int left = n + 1; ; --left) {
        uint32_t w0i = (uint32_t)z0 * 2;
        uint32_t w1i = (uint32_t)z0 * 2 + 1;
        uint64_t f0 = fill->words[w0i];
        uint64_t f1 = fill->words[w1i];
        uint64_t free0 = ~walls->words[w0i];
        uint64_t free1 = ~walls->words[w1i];
        c0 |= f0;
        c1 |= f1;
        uint64_t n0 = free0 & c0;
        uint64_t n1 = free1 & c1;
        do {
            c0 = n0;
            c1 = n1;
            uint64_t d0, d1;
            DilateRowX(c0, c1, d0, d1);
            n0 = d0 & free0;
            n1 = d1 & free1;
        } while (c0 != n0 || c1 != n1);
        fill->words[w0i] = c0;
        fill->words[w1i] = c1;
        if (f1 != c1)
            changed = true;
        if (f0 != c0)
            changed = true;
        z0 += step;
        if (left <= 1)
            break;
    }
    return changed;
}

// @func 0x00bf9c10
// Flood fill of `fill` inside the free cells of `walls`, seeded at row `startRow`: one
// sweep from startRow up to row 127 and one down to row 0, then full up/down sweep pairs
// until neither changes anything (both sweeps always run).  sub_0bf9fe0 is inlined all
// four times in the image.  No callers.
void sub_0bf9c10(Unk_Bitmap2d128 *fill, const Unk_Bitmap2d128 *walls, int startRow)
{
    sub_0bf9fe0(fill, walls, startRow, kZDim - 1);
    sub_0bf9fe0(fill, walls, startRow, 0);
    bool changed;
    do {
        bool up = sub_0bf9fe0(fill, walls, 0, kZDim - 1);
        bool down = sub_0bf9fe0(fill, walls, kZDim - 1, 0);
        changed = up | down;
    } while (changed);
}

static inline void SetBit(Unk_Bitmap2d128 *b, uint32_t i)
{
    RECON_ASSERT(i < kMaxBits, "i<kMaxBits", kBitmapHeader, "SetBit", 0x19b);
    b->words[i >> 6] |= BitMask(i);
}

static inline void ClearBit(Unk_Bitmap2d128 *b, uint32_t i)
{
    RECON_ASSERT(i < kMaxBits, "i<kMaxBits", kBitmapHeader, "ClearBit", 0x1a4);
    b->words[i >> 6] &= ~BitMask(i);
}

// @func 0x00bfa740
// Sets (`set` true) or clears every grid cell the segment from x/z of `from` to `to`
// passes through (cell-boundary walk: t = (boundary - from) / (to - from) per axis, step
// the axis with the smaller t until both exceed 1).  Cells outside the grid are skipped;
// the walk itself is not clipped.  An axis with |delta| < FLT_MIN gets t = 2 (never
// stepped).  The image has the loop duplicated for the two modes.  One caller
// (0x8bde0).  vrcpps + one Newton step (Jaguar-exact only).
void sub_0bfa740(Unk_Bitmap2d128 *b, const Unk_Vec4 &from, const Unk_Vec4 &to, bool set)
{
    __m128 p = from.m;
    __m128 d = _mm_sub_ps(to.m, p);
    __m128 invD = UnkV_RecipNR(d);
    __m128 tBase = _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), p), invD);
    const __m128 absMask = _mm_castsi128_ps(_mm_cvtsi32_si128(0x7fffffff));
    __m128 dx = UnkV_Splat0(d);
    if (1.17549435e-38f > _mm_cvtss_f32(_mm_and_ps(dx, absMask))) {
        invD = _mm_blend_ps(invD, _mm_setzero_ps(), 1);
        tBase = _mm_blend_ps(tBase, _mm_set_ss(2.0f), 1);
    }
    int ix = (int)_mm_cvtss_f32(p);
    int iz = (int)Lane2(p);
    __m128 dz = UnkV_Splat2(d);
    if (1.17549435e-38f > _mm_cvtss_f32(_mm_and_ps(dz, absMask))) {
        tBase = _mm_blend_ps(tBase, _mm_setr_ps(0.0f, 0.0f, 2.0f, 0.0f), 4);
        invD = _mm_blend_ps(invD, _mm_setzero_ps(), 4);
    }
    __m128 cell = _mm_setr_ps((float)ix, 0.0f, (float)iz, 0.0f);
    __m128 xinc = _mm_set_ss(1.0f);
    int stepX = 1;
    if (UnkV_AllTrue(_mm_cmplt_ps(dx, _mm_setzero_ps()))) {
        xinc = _mm_set_ss(-1.0f);
        stepX = -1;
    } else {
        cell = _mm_add_ps(cell, xinc);
    }
    __m128 zinc = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    int stepZ = 1;
    if (UnkV_AllTrue(_mm_cmplt_ps(dz, _mm_setzero_ps()))) {
        zinc = _mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f);
        stepZ = -1;
    } else {
        cell = _mm_add_ps(cell, zinc);
    }
    __m128 tmin;
    do {
        if ((uint32_t)(iz | ix) <= kXDim - 1) {
            uint32_t i = CellIndexXZ(ix, iz);
            if (set)
                SetBit(b, i);
            else
                ClearBit(b, i);
        }
        __m128 t = _mm_add_ps(tBase, _mm_mul_ps(invD, cell));
        __m128 tx = UnkV_Splat0(t);
        __m128 tz = UnkV_Splat2(t);
        if (UnkV_AllTrue(_mm_cmplt_ps(tx, tz))) {
            ix += stepX;
            tmin = tx;
            cell = _mm_add_ps(cell, xinc);
        } else {
            iz += stepZ;
            tmin = tz;
            cell = _mm_add_ps(cell, zinc);
        }
    } while (!UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(1.0f), tmin)));
}

// @func 0x00bfa0f0
// Resets the row spans lo..hi (inclusive) to empty (rowMin 128, rowMax -1) and the
// overall range to (128, -1).
void sub_0bfa0f0(Unk_RowSpans128 *s, int lo, int hi)
{
    for (long z = lo; z <= hi; ++z) {
        s->rowMin[z] = kXDim;
        s->rowMax[z] = -1;
    }
    s->minRow = kXDim;
    s->maxRow = -1;
}

// @func 0x00bfa1b0
// Rasterises a disc (centre x/z, radius in lane 0 of `radius`) into row spans: rows
// lo..hi = clamp((int)(cz -+ r + 0.5)) and, per row z, x from (cx + 0.5) -+
// sqrt(r^2 - (z + 0.5 - cz)^2) truncated to int16.  minRow/maxRow end as lo/hi even when
// lo > hi (the reset values are overwritten).
void sub_0bfa1b0(Unk_RowSpans128 *s, const Unk_Vec4 &center, const Unk_Vec4 &radius)
{
    __m128 c = _mm_add_ps(_mm_set_ss(0.5f), center.m);
    __m128 r = radius.m;
    __m128 cz = _mm_permute_ps(c, 0xaa);
    int z0 = (int)(_mm_cvtss_f32(_mm_sub_ps(cz, r)) + 0.5f);
    int z1 = (int)(_mm_cvtss_f32(_mm_add_ps(r, cz)) + 0.5f);
    int lo = z0 >= 0 ? z0 : 0;
    int hi = (z1 - 1 < kZDim) ? z1 - 1 : kZDim - 1;
    sub_0bfa0f0(s, lo, hi);
    if (lo <= hi) {
        __m128 r2 = _mm_mul_ps(r, r);
        float czf = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(c), 1)));
        for (long z = lo; z <= hi; ++z) {
            float dz = ((float)(int)z + 0.5f) - czf;
            __m128 w = UnkV_SafeSqrt(_mm_sub_ps(r2, _mm_set1_ps(dz * dz)));
            s->rowMin[z] = (int16_t)(int)_mm_cvtss_f32(_mm_sub_ps(c, w));
            s->rowMax[z] = (int16_t)(int)_mm_cvtss_f32(_mm_add_ps(c, w));
        }
    }
    s->minRow = lo;
    s->maxRow = hi;
}

// @func 0x00bfa3e0
// Rasterises the convex quad pts[0..3] (x/z) into row spans.  Empty spans (128, -1) when
// the quad's bounds miss [0, 128] in x or z.  Rows lo..hi = clamp((int)(minZ + 0.5)),
// clamp((int)(maxZ + 0.5) - 1) are reset (inlined sub_0bfa0f0); then each edge
// (pts[k], pts[(k+1)&3]), ordered by z, widens rowMin/rowMax of the rows whose centre it
// crosses with x = x(z + 0.5) + 0.5 truncated to int16.  No callers; no asserts (the
// 170 x 170 instance with asserts is MakeQuadLs 0xbf4a10).
void sub_0bfa3e0(Unk_RowSpans128 *s, const Unk_Vec4 *pts)
{
    __m128 p0 = pts[0].m;
    __m128 mn = _mm_min_ps(_mm_min_ps(_mm_min_ps(_mm_min_ps(_mm_set1_ps(3.40282347e+38f), p0),
                                                 pts[1].m), pts[2].m), pts[3].m);
    if (Lane2(mn) > 128.0f)
        goto empty;
    {
        __m128 mx = _mm_max_ps(_mm_max_ps(_mm_max_ps(_mm_max_ps(_mm_set1_ps(-3.40282347e+38f), p0),
                                                     pts[1].m), pts[2].m), pts[3].m);
        if (0.0f > Lane2(mx) || 0.0f > _mm_cvtss_f32(mx) || _mm_cvtss_f32(mn) > 128.0f)
            goto empty;
        int z0 = (int)(Lane2(mn) + 0.5f);
        int z1 = (int)(Lane2(mx) + 0.5f);
        int lo = z0 >= 0 ? z0 : 0;
        int hi = (z1 - 1 < kZDim) ? z1 - 1 : kZDim - 1;
        sub_0bfa0f0(s, lo, hi);
        __m128 a = p0;
        for (long k = 1; k <= 4; ++k) {
            __m128 b = pts[k & 3].m;
            __m128 low, high;
            if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat2(b), UnkV_Splat2(a)))) {
                high = a;
                low = b;
            } else {
                high = b;
                low = a;
            }
            if (Lane2(high) > 0.0f && 128.0f > Lane2(low)) {
                int r0 = (int)(Lane2(low) + 0.5f);
                int r1 = (int)(Lane2(high) + 0.5f);
                if (r0 < 0)
                    r0 = 0;
                if (r1 >= 0x81)
                    r1 = 0x80;
                if (r0 < r1) {
                    __m128 d = _mm_sub_ps(high, low);
                    __m128 slope = _mm_mul_ps(UnkV_Splat0(d), UnkV_RecipNR(UnkV_Splat2(d)));
                    float sl = _mm_cvtss_f32(slope);
                    float base = _mm_cvtss_f32(_mm_sub_ps(UnkV_Splat0(low),
                                                          _mm_mul_ps(UnkV_Splat2(low), slope)));
                    float c = (sl * 0.5f + base) + 0.5f;
                    float zf = (float)r0;
                    for (long z = (uint32_t)r0; z < r1; ++z) {
                        int16_t x = (int16_t)(int)(c + sl * zf);
                        zf += 1.0f;
                        if (!(s->rowMin[z] <= x))
                            s->rowMin[z] = x;
                        if (s->rowMax[z] < x)
                            s->rowMax[z] = x;
                    }
                }
            }
            a = b;
        }
        s->minRow = lo;
        s->maxRow = hi;
        return;
    }
empty:
    s->minRow = kXDim;
    s->maxRow = -1;
}

// Row span z of `s` as a cell range [start, end] (both in row z), false when the span is
// empty or entirely outside the grid.  GetCellIndex asserts on (x0, z) are inlined.
static inline bool SpanRange(const Unk_RowSpans128 *s, long z, uint32_t &start, uint32_t &end)
{
    int xmin = s->rowMin[z];
    if (xmin > kXDim - 1)
        return false;
    int16_t xmax = s->rowMax[z];
    if (xmax <= 0)
        return false;
    int x0 = xmin < 0 ? 0 : xmin;
    RECON_ASSERT((uint32_t)x0 < kXDim, "iX >= 0 && iX < kXDim", kBitmapHeader, "GetCellIndex", 0xd4);
    RECON_ASSERT((uint32_t)z < kZDim, "iZ >= 0 && iZ < kZDim", kBitmapHeader, "GetCellIndex", 0xd5);
    int x1 = xmax > kXDim ? kXDim : xmax;
    start = (uint32_t)z * kXDim + x0;
    end = (uint32_t)z * kXDim - 1 + x1;
    return true;
}

// @func 0x00bfabc0
// Sets (`set` true) or clears the cells covered by the row spans: per row minRow..maxRow,
// cells [max(rowMin, 0), min(rowMax, 128)) (row-range mask of sub_0bf8c80 / sub_0bf8d80,
// inlined).  One caller (0x8bde0).
void sub_0bfabc0(Unk_Bitmap2d128 *b, const Unk_RowSpans128 *s, bool set)
{
    for (long z = s->minRow; z <= s->maxRow; ++z) {
        uint32_t start, end;
        if (!SpanRange(s, z, start, end))
            continue;
        uint32_t row = start >> 7;
        uint64_t m0, m1;
        RowRangeMask(start, end, m0, m1);
        if (set) {
            b->words[row * 2] |= m0;
            b->words[row * 2 + 1] |= m1;
        } else {
            b->words[row * 2] &= ~m0;
            b->words[row * 2 + 1] &= ~m1;
        }
    }
}

// @func 0x00bfb010
// True when every cell covered by the row spans is set: for each row minRow..maxRow with
// rowMin <= 127 and rowMax > 0, cells [max(rowMin, 0), min(rowMax, 128)) are tested with
// the row-range mask (inlined sub_0bf8e80).  No early exit.  GetCellIndex asserts on
// (x0, z) are inlined.  No callers.
bool sub_0bfb010(const Unk_Bitmap2d128 *b, const Unk_RowSpans128 *s)
{
    bool all = true;
    for (long z = s->minRow; z <= s->maxRow; ++z) {
        int xmin = s->rowMin[z];
        if (xmin > kXDim - 1)
            continue;
        int16_t xmax = s->rowMax[z];
        if (xmax <= 0)
            continue;
        int x0 = xmin < 0 ? 0 : xmin;
        RECON_ASSERT((uint32_t)x0 < kXDim, "iX >= 0 && iX < kXDim", kBitmapHeader, "GetCellIndex", 0xd4);
        RECON_ASSERT((uint32_t)z < kZDim, "iZ >= 0 && iZ < kZDim", kBitmapHeader, "GetCellIndex", 0xd5);
        int x1 = xmax > kXDim ? kXDim : xmax;
        uint32_t start = (uint32_t)z * kXDim + x0;
        uint32_t end = (uint32_t)z * kXDim - 1 + x1;
        uint32_t row = start >> 7;
        uint64_t m0, m1;
        RowRangeMask(start, end, m0, m1);
        bool rowSet = (b->words[row * 2] & m0) == m0 && (b->words[row * 2 + 1] & m1) == m1;
        all = all & rowSet;
    }
    return all;
}

// @func 0x00bfb260
// Casts four rays (+X, -X, +Z, -Z, each scaled by `range`) from `origin` with
// sub_0bf9060 and returns the smallest hit distance in X/Z plus 0.70711, splatted
// (initially `range`).  A ray that starts blocked (result 1) sets the result to
// 0.70711 outright.  `flag` is passed inverted to the ray march.
// INFERRED: 0.70711 = half a cell diagonal.
Unk_Vec4 sub_0bfb260(const Unk_Bitmap2d128 *b, bool flag, const Unk_Vec4 &origin,
                     const Unk_Vec4 &range)
{
    const __m128 kHalfDiag = _mm_set1_ps(0.70711f);
    __m128 dirs[4] = {
        _mm_set_ss(1.0f),
        _mm_set_ss(-1.0f),
        _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f),
        _mm_setr_ps(0.0f, 0.0f, -1.0f, 0.0f),
    };
    Unk_Vec4 result = range;
    Unk_GridRay128 ray;
    ray.origin = origin.m;
    for (int k = 0; k < 4; ++k) {
        ray.delta = _mm_mul_ps(dirs[k], range.m);
        sub_0bf9060(b, &ray, !flag);
        uint32_t res = ray.flags & 0x7f;
        if (res == 1) {
            result.m = kHalfDiag;
        } else if (res == 2) {
            __m128 d = _mm_sub_ps(origin.m, ray.hitPos);
            d = _mm_mul_ps(d, d);
            __m128 len = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d)));
            result.m = _mm_min_ps(result.m, _mm_add_ps(len, kHalfDiag));
        }
    }
    return result;
}

// @func 0x00bfba90
// Clamps `pos` into cell (x, z), keeping 0.01 away from each side whose neighbour is set
// (or outside the grid): result = max(min(pos, hi), lo) with lo = (x, 0, z, 0) and
// hi = lo + (1, 0, 1, 0).
Unk_Vec4 sub_0bfba90(const Unk_Bitmap2d128 *b, int x, int z, const Unk_Vec4 &pos)
{
    RECON_ASSERT(x >= 0 && x < kXDim, "iX >= 0 && iX < kXDim", kBitmapHeader, "GetCellIndex", 0xd4);
    RECON_ASSERT(z >= 0 && z < kZDim, "iZ >= 0 && iZ < kZDim", kBitmapHeader, "GetCellIndex", 0xd5);
    uint32_t i = (uint32_t)(z * kXDim + x);
    __m128 base = _mm_setr_ps((float)x, 0.0f, (float)z, 0.0f);
    __m128 lo = base;
    if (IsSetOrOutside(b, i - 1))
        lo = _mm_add_ps(base, _mm_set_ss(0.01f));
    __m128 hi = _mm_add_ps(base, _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f));
    if (IsSetOrOutside(b, i + 1))
        hi = _mm_add_ps(hi, _mm_setr_ps(-0.01f, -0.0f, -0.0f, -0.0f));
    if (IsSetOrOutside(b, i - kXDim))
        lo = _mm_add_ps(lo, _mm_setr_ps(0.0f, 0.0f, 0.01f, 0.0f));
    if (IsSetOrOutside(b, i + kXDim))
        hi = _mm_add_ps(hi, _mm_setr_ps(-0.0f, -0.0f, -0.01f, -0.0f));
    return Unk_Vec4(_mm_max_ps(_mm_min_ps(pos.m, hi), lo));
}

// @func 0x00bfb410
// Nearest cell to `pos` (x/z) whose bit equals `flag`: the search radius r is the
// four-ray clearance sub_0bfb260(b, flag, pos, range) (inlined in the image); every cell
// of the clamped square [pos - r, pos + r] with bit == flag whose centre is strictly
// closer (squared x/z distance) than the best so far, starting from r^2, wins.  On
// success *outCell = that cell and true; false (outCell untouched) otherwise, including
// an empty z range.  Only caller sub_0bfbc40.
bool sub_0bfb410(const Unk_Bitmap2d128 *b, bool flag, const Unk_Vec4 &pos, const Unk_Vec4 &range,
                 uint32_t *outCell)
{
    __m128 r = sub_0bfb260(b, flag, pos, range).m;
    const __m128 maskXZ = _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f);
    __m128 p = _mm_mul_ps(maskXZ, pos.m);
    __m128 rr = _mm_mul_ps(r, maskXZ);
    __m128 lo = _mm_sub_ps(p, rr);
    __m128 hi = _mm_add_ps(p, rr);
    int x0 = Clamp127((int)_mm_cvtss_f32(lo));
    int z0 = Clamp127((int)Lane2(lo));
    int x1 = Clamp127((int)_mm_cvtss_f32(hi));
    int z1 = Clamp127((int)Lane2(hi));
    if (z0 > z1)
        return false;
    __m128 best = _mm_mul_ps(r, r);
    bool found = false;
    uint32_t bestCell = 0xffffffffu;
    __m128 rowStart = _mm_add_ps(_mm_setr_ps((float)x0, 0.0f, (float)z0, 0.0f),
                                 _mm_setr_ps(0.5f, 0.0f, 0.5f, 0.0f));
    for (int z = z0; ; ++z) {
        __m128 c = rowStart;
        for (int x = x0; x <= x1; ++x) {
            uint32_t i = CellIndexXZ(x, z);
            if (IsBitSet(b, i) == flag) {
                __m128 d = _mm_sub_ps(p, c);
                d = _mm_mul_ps(d, d);
                __m128 d2 = _mm_add_ps(UnkV_Splat0(d), UnkV_Splat2(d));
                if (UnkV_AllTrue(_mm_cmplt_ps(d2, best))) {
                    best = d2;
                    bestCell = i;
                    found = true;
                }
            }
            c = _mm_add_ps(c, _mm_set_ss(1.0f));
        }
        rowStart = _mm_add_ps(rowStart, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
        if (z >= z1)
            break;
    }
    if (!found)
        return false;
    *outCell = bestCell;
    return true;
}

// @func 0x00bfbc40
// Finds the nearest clear cell with sub_0bfb410 (flag false) and, when found, writes to
// *out the position `pos` clamped into that cell (0.01 inset on sides whose neighbour is
// set or outside, as sub_0bfba90) and then pushed 0.01 inside each 45-degree corner
// chamfer that the cell's neighbour pattern (sub_0bf97c0 nibble) selects.  Returns the
// search result; *out is untouched when nothing was found.  No callers.
bool sub_0bfbc40(const Unk_Bitmap2d128 *b, const Unk_Vec4 &pos, const Unk_Vec4 &range,
                 Unk_Vec4 *out)
{
    uint32_t cell;
    bool found = sub_0bfb410(b, false, pos, range, &cell);
    if (!found)
        return found;
    RECON_ASSERT(cell < kMaxBits, "iCell<kCellCount", kBitmapHeader, "GetGridCoords", 0xdb);
    int x = (int)(cell & 0x7f);
    int z = (int)(cell >> 7);
    uint32_t i = CellIndexXZ(x, z);
    __m128 base = _mm_setr_ps((float)x, 0.0f, (float)z, 0.0f);
    __m128 lo = base;
    if (IsSetOrOutside(b, i - 1))
        lo = _mm_add_ps(base, _mm_set_ss(0.01f));
    __m128 hi = _mm_add_ps(base, _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f));
    if (IsSetOrOutside(b, i + 1))
        hi = _mm_add_ps(hi, _mm_setr_ps(-0.01f, -0.0f, -0.0f, -0.0f));
    if (IsSetOrOutside(b, i - kXDim))
        lo = _mm_add_ps(lo, _mm_setr_ps(0.0f, 0.0f, 0.01f, 0.0f));
    if (IsSetOrOutside(b, i + kXDim))
        hi = _mm_add_ps(hi, _mm_setr_ps(-0.0f, -0.0f, -0.01f, -0.0f));
    __m128 r = _mm_max_ps(_mm_min_ps(pos.m, hi), lo);
    uint32_t corners = (uint32_t)(0x0a32c80050104000ull >> (NeighbourCode(b, cell) << 2));
    if (corners & 0xf) {
        __m128 center = _mm_add_ps(base, _mm_setr_ps(0.5f, 0.0f, 0.5f, 0.0f));
        for (int k = 0; k < 4; ++k) {
            if (!((corners >> k) & 1))
                continue;
            __m128 n = _mm_loadu_ps(kCornerNormals[k]);
            __m128 dd = SplatHSum3(_mm_sub_ps(r, center), n);
            if (UnkV_AllTrue(_mm_cmple_ps(dd, _mm_set1_ps(0.01f))))
                r = _mm_sub_ps(r, _mm_mul_ps(_mm_add_ps(dd, _mm_set1_ps(-0.01f)), n));
        }
    }
    out->m = r;
    return found;
}

// @func 0x00bfc010
// Walks the grid cells from (int)from.x/z to (int)to.x/z with Bresenham steps (cell
// coordinates clamped into the grid for the lookups), summing *ifSet or *ifClear per
// visited cell (both end cells included), and returns sum * |to - from| (3D length,
// SafeSqrt form) / (max(|dx|, |dz|) + 1): the mean cell value times the segment length.
// Callers 0x88c0a0, 0x88e4a0.  vrsqrt/vrcp with one Newton step (Jaguar-exact only).
Unk_Vec4 sub_0bfc010(const Unk_Bitmap2d128 *b, const Unk_Vec4 &from, const Unk_Vec4 &to,
                     const Unk_Vec4 &ifClear, const Unk_Vec4 &ifSet)
{
    int x0 = (int)_mm_cvtss_f32(from.m);
    int z0 = (int)Lane2(from.m);
    int x1 = (int)_mm_cvtss_f32(to.m);
    int z1 = (int)Lane2(to.m);
    int sz = z1 - z0 > 0 ? 1 : -1;
    int sx = x1 - x0 > 0 ? 1 : -1;
    int adx = x1 - x0 < 0 ? -(x1 - x0) : x1 - x0;
    int adz = z1 - z0 < 0 ? -(z1 - z0) : z1 - z0;
    uint32_t i = CellIndexXZ(Clamp127(x0), Clamp127(z0));
    __m128 acc = (IsBitSet(b, i) ? ifSet : ifClear).m;
    if (z1 != z0 || x1 != x0) {
        int err = adx - adz;
        int x = x0, z = z0;
        do {
            int e2 = 2 * err;
            int xs = 0, ex = 0;
            if (e2 > -adz) {
                xs = sx;
                ex = -adz;
            }
            int nx = x + xs;
            int zs = 0, ez = 0;
            if (e2 < adx) {
                zs = sz;
                ez = adx;
            }
            int nz = z + zs;
            uint32_t c = CellIndexXZ(Clamp127(nx), Clamp127(nz));
            err = ex + err + ez;
            acc = _mm_add_ps(acc, (IsBitSet(b, c) ? ifSet : ifClear).m);
            x = nx;
            z = nz;
        } while (z != z1 || x != x1);
    }
    int steps = (adx >= adz ? adx : adz) + 1;
    __m128 d = _mm_sub_ps(to.m, from.m);
    __m128 len = UnkV_SafeSqrt(UnkV_Dot3(d, d));
    __m128 n = _mm_cvtepi32_ps(_mm_set1_epi32(steps));
    return Unk_Vec4(_mm_mul_ps(UnkV_RecipNR(n), _mm_mul_ps(len, acc)));
}

// @func 0x00bfc450
// Same Bresenham cell walk as sub_0bfc010 from `from` to `to`, tracking the length of the
// current run of set cells and of clear cells (a set cell zeroes *clearAcc and the clear
// run; a clear cell zeroes *setAcc and the set run).  Afterwards, with L = |from - to|
// (3D, SafeSqrt form) * scale and n = number of visited cells (1.0 when start == end):
//   *setAcc += setRun / n * L;   *clearAcc += clearRun / n * L.
// I.e. the trailing run's share of the segment length is added to its accumulator.
// One caller (0x889030).  UNRESOLVED: the purpose of zeroing the other accumulator.
void sub_0bfc450(const Unk_Bitmap2d128 *b, const Unk_Vec4 &from, const Unk_Vec4 &to,
                 float *setAcc, float *clearAcc, float scale)
{
    int x0 = (int)_mm_cvtss_f32(from.m);
    int z0 = (int)Lane2(from.m);
    int x1 = (int)_mm_cvtss_f32(to.m);
    int z1 = (int)Lane2(to.m);
    int sz = z1 - z0 > 0 ? 1 : -1;
    int sx = x1 - x0 > 0 ? 1 : -1;
    int adx = x1 - x0 < 0 ? -(x1 - x0) : x1 - x0;
    int adz = z1 - z0 < 0 ? -(z1 - z0) : z1 - z0;
    int setRun, clearRun;
    if (IsBitSet(b, CellIndexXZ(Clamp127(x0), Clamp127(z0)))) {
        *clearAcc = 0;
        clearRun = 0;
        setRun = 1;
    } else {
        *setAcc = 0;
        clearRun = 1;
        setRun = 0;
    }
    float n;
    if (z1 == z0 && x1 == x0) {
        n = 1.0f;
    } else {
        int err = adx - adz;
        int x = x0, z = z0;
        int count = 1;
        do {
            int e2 = 2 * err;
            int xs = 0, ex = 0;
            if (e2 > -adz) {
                xs = sx;
                ex = adz;
            }
            int nx = x + xs;
            int zs = 0, ez = 0;
            if (e2 < adx) {
                zs = sz;
                ez = adx;
            }
            int nz = z + zs;
            uint32_t c = CellIndexXZ(Clamp127(nx), Clamp127(nz));
            err = err - ex;
            if (IsBitSet(b, c)) {
                ++setRun;
                clearRun = 0;
                *clearAcc = 0;
            } else {
                ++clearRun;
                setRun = 0;
                *setAcc = 0;
            }
            err += ez;
            ++count;
            x = nx;
            z = nz;
        } while (z != z1 || x != x1);
        n = (float)count;
    }
    __m128 d = _mm_sub_ps(from.m, to.m);
    float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))) * scale;
    *setAcc = ((float)setRun / n) * len + *setAcc;
    *clearAcc = ((float)clearRun / n) * len + *clearAcc;
}

// @func 0x00bfc8c0
// Assert function name GetCellIndex (bitmap-2d.h 0xd4/0xd5); not used as the DB name
// because 0xbf2df0 (170x170 instance, TU 1395) already carries it (names are unique).
// Cell index of the x/z position (truncated); asserts both coordinates are in range but
// returns the index regardless.
int sub_0bfc8c0(const Unk_Vec4 &pos)
{
    int iX, iZ;
    return CellIndex(pos, iX, iZ);
}

// @func 0x00bfcc60
// Cross-shaped (4-neighbour) dilation: out[z] = in[z] spread by one cell in X, plus
// in[z-1] and in[z+1].  Rows 0..126 are written; row 127 is left untouched.  Works in
// place (out == in): each row is read before the previous one is written.
void sub_0bfcc60(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in)
{
    uint64_t p0 = 0, p1 = 0;
    uint64_t c0 = in->words[0], c1 = in->words[1];
    for (int z = 0; z < kZDim - 1; ++z) {
        uint64_t n0 = in->words[z * 2 + 2];
        uint64_t n1 = in->words[z * 2 + 3];
        uint64_t d0, d1;
        DilateRowX(c0, c1, d0, d1);
        out->words[z * 2] = d0 | p0 | n0;
        out->words[z * 2 + 1] = d1 | p1 | n1;
        p0 = c0;
        p1 = c1;
        c0 = n0;
        c1 = n1;
    }
}

// @func 0x00bfccf0
// Square (8-neighbour) dilation: out[z] = X-spread of in[z-1] | in[z] | in[z+1].  Rows
// 0..126 written; row 127 untouched; works in place.
void sub_0bfccf0(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in)
{
    uint64_t p0 = 0, p1 = 0;
    uint64_t c0, c1;
    DilateRowX(in->words[0], in->words[1], c0, c1);
    for (int z = 0; z < kZDim - 1; ++z) {
        uint64_t n0, n1;
        DilateRowX(in->words[z * 2 + 2], in->words[z * 2 + 3], n0, n1);
        out->words[z * 2] = p0 | c0 | n0;
        out->words[z * 2 + 1] = p1 | c1 | n1;
        p0 = c0;
        p1 = c1;
        c0 = n0;
        c1 = n1;
    }
}

// @func 0x00bfcdb0
// Kernel 3: cross dilation twice.
void sub_0bfcdb0(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in)
{
    sub_0bfcc60(out, in);
    sub_0bfcc60(out, out);
}

// @func 0x00bfcec0
// Kernel 4: cross, then square.
void sub_0bfcec0(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in)
{
    sub_0bfcc60(out, in);
    sub_0bfccf0(out, out);
}

// @func 0x00bfd000
// Kernel 5: square twice.
void sub_0bfd000(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in)
{
    sub_0bfccf0(out, in);
    sub_0bfccf0(out, out);
}

// @func 0x00bfd170
// Kernel 6: cross, cross, square.
void sub_0bfd170(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in)
{
    sub_0bfcc60(out, in);
    sub_0bfcc60(out, out);
    sub_0bfccf0(out, out);
}

// @func 0x00bfd330
// Kernel 7: cross, square, square.
void sub_0bfd330(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in)
{
    sub_0bfcc60(out, in);
    sub_0bfccf0(out, out);
    sub_0bfccf0(out, out);
}

// @func 0x00bfd520
// Kernel 8: cross, cross, cross, square.
void sub_0bfd520(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in)
{
    sub_0bfcc60(out, in);
    sub_0bfcc60(out, out);
    sub_0bfcc60(out, out);
    sub_0bfccf0(out, out);
}

// @func 0x00bfc960
// Dilates `in` into `out` with kernel 0..8 (0 and out-of-range values copy).  The
// kernels grow a disc-like shape by alternating cross and square steps.  Kernel count 9
// matches kConvKernelCount of the 170 x 170 instance (TU 1395); no assert here.
void sub_0bfc960(Unk_Bitmap2d128 *out, const Unk_Bitmap2d128 *in, uint32_t kernel)
{
    switch (kernel) {
    case 1: sub_0bfcc60(out, in); return;
    case 2: sub_0bfccf0(out, in); return;
    case 3: sub_0bfcdb0(out, in); return;
    case 4: sub_0bfcec0(out, in); return;
    case 5: sub_0bfd000(out, in); return;
    case 6: sub_0bfd170(out, in); return;
    case 7: sub_0bfd330(out, in); return;
    case 8: sub_0bfd520(out, in); return;
    default:
        sub_0bf8bf0(out, in);
        return;
    }
}
