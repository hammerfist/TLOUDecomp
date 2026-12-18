// tu_1459.cpp
//
// Reconstruction of TU 1459 (0xc50e20..0xc52c3c, 36 functions).  Reconstruction by render-51
// (22 of 36) and render-75 (the remaining 14; all 36 now present).  Module label ndlib/render/particle (db/curated/tu_modules.csv, neighbour
// interpolation).
//
// Path UNRESOLVED: no path string besides the per-TU helper pair.  The content is WATER code
// (water ripples), not particle code [N strings]: render-buffer names "ripples-grid-t0/t1/t2-
// buffer" / "-texture" (0xc51b40) and the GPU work labels "RipplesWork" and "WaterBump Work"
// (0xc52af0).  Every caller is in the water TUs 1415 (0xc10ce0, 0xc10d70, 0xc10d90, 0xc10df0,
// 0xc115d0, 0xc119a0, 0xc11ac0, 0xc12010, 0xc12200..0xc12480, no path) and all timing reads the
// water manager g_1a999a0 (+0x5e8 + +0x5f0, the water time printed by tu_1461.cpp).
//
// The object is a ripple grid (file-local overlay Unk_T1459RippleGrid below; TU 1415 also holds
// pointers to it, so the overlay is provisional: only the offsets used here are declared, roles
// INFERRED from the arithmetic).  Ripple sources are queued into a per-frame block at
// (sub_09b1f00() +0x180): up to 40 points at +0x60 with values at +0x560 (count +0x40) and up to
// 40 segments at +0x2e0 with values at +0x564 (count +0x44).
//
// render-75: the GPU half.  0xc52af0 (tail-called by 0xc12200) opens a graphics context
// "RipplesWork" and runs 0xc52690, which uploads the frame block as a 0x810-byte constant buffer
// (0xc51d30, allocator at +0x78) and records compute passes on the three ripple buffers (t0 +0xc0,
// t1 +0xa0, t2 +0x80; created by 0xc51b40): clear (shader g_1a75f30 +0x220, 0xc51fd0), point /
// segment splat (+0x210, 0xc521e0), scroll (+0x218, 0xc51f00, or two buffer copies in mode 1),
// simulate (+0x1f8 / +0x200 / +0x208 by the block's mode, 0xc520b0), output (+0x228 into the UAV
// m_e8, 0xc522b0), then 0xc523c0 draws seven mip passes of render-target set 0x6d.  Every
// dispatch is 4 x 4 x 1.  0xc51900 recentres the grid on m_10 in whole cells (shift in m_68 /
// m_6c), 0xc51210 queues random ripple points (byte cursor g_1aa07a0 into the rodata table
// g_11946e0), 0xc514e0 is a Cohen-Sutherland clip using 0xc514a0's out-codes.  The shader slots
// of g_1a75f30 and the frame block fields are named by offset only; roles INFERRED.
//
// The first two functions are the per-TU ndlib helper pair (src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"      // Unk_Vec4
#include "unk/ndlib-util.h"    // sub_09b1f00
#include "unk/render.h"        // Unk_RwBuffer, sub_0b3fbf0, sub_0b421e0, sub_0b41620, g_1a39230
#include "unk/ndlib-fx.h"      // g_1a75f30, g_17a1290, sub_0b436b0, sub_0b437d0, sub_0b90ea0, sub_0b309c0
#include "unk/ndlib-gui.h"     // sub_0b32ad0, sub_0b32ae0
#include "unk/startup.h"       // Unk_AllocContext
#include "unk/ndphys.h"        // g_1a999a0

// @func 0x00c50e20 sym=_ZL11sub_0c50e20PcmPKcz
// @func 0x00c50ee0 sym=_ZL11sub_0c50ee0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c50e20, sub_0c50ee0)

// File-local overlay of the ripple grid (see the header).  [V] offsets, INFERRED roles.
struct Unk_T1459RippleGrid
{
    float    m_00[3];     // +0x00 position (copy of the argument of 0xc518b0)
    bool     m_0c;        // +0x0c set when the size changes
    uint8_t  pad_0d[3];
    float    m_10[3];     // +0x10 position (second copy)
    float    m_1c[3];     // +0x1c copy of m_10 at the last recentre (0xc51900); cleared on a size change
    float    m_28;        // +0x28 x origin
    float    m_2c;
    float    m_30;        // +0x30 z origin
    float    m_34[3];     // +0x34 corner (m_28 - m_54, 0, m_30 - m_54)
    float    m_40[3];     // +0x40 origin before the last recentre (0xc51900)
    int32_t  m_4c;        // +0x4c mode (1: no corner offset)
    float    m_50;        // +0x50 size
    float    m_54;        // +0x54 size / 2
    float    m_58;        // +0x58 cell size = size / n
    uint32_t m_5c;        // +0x5c n (cells per side)
    uint32_t m_60;        // +0x60 n / 2
    uint32_t m_64;        // +0x64 n * n
    uint64_t m_68;        // +0x68 copied out by 0xc52a30 as two words: int32 cell shift x / z (0xc51900)
    float    m_70;        // +0x70 water time of the last update
    bool     m_74;        // +0x74 resources created
    bool     m_75;        // +0x75 needs an update
    uint8_t  pad_76[2];
    uint8_t  m_78[8];     // +0x78 constant-buffer allocator (0xc51b40, 0xc51d30)
    uint8_t  m_80[0x20];  // +0x80 read/write buffer (Unk_RwBuffer)
    uint8_t  m_a0[0x20];  // +0xa0 read/write buffer
    uint8_t  m_c0[0x20];  // +0xc0 read/write buffer
    void*    m_e0;        // +0xe0 texture
    void*    m_e8;        // +0xe8 UAV
    void*    m_f0;        // +0xf0 view (returned by 0xc52ba0)
    uint8_t  pad_f8[0x0c];
    uint8_t  m_104[0x1c]; // +0x104 cleared by 0xc51000
    float    m_120[3];    // +0x120 1.0 each
    uint8_t  pad_12c[0x0c];
    uint64_t m_138;       // +0x138
};

// Rodata of this TU (file-local extern, values not reproduced).
extern const float g_11946e0[256];   // random table indexed by the byte cursor g_1aa07a0 [V 0xc5126e]
extern const float g_1194bc0[7];     // per-mip scale of 0xc523c0 (1, 2, 2, 2, 2, 2, 2)
static uint8_t g_1aa07a0;            // byte cursor into g_11946e0 (`mov [rip+...]` form: static)

static inline Unk_RwBuffer* T1459_Buf(uint8_t* b) { return (Unk_RwBuffer*)b; }
static inline void* T1459_View(uint8_t* b) { return (void*)T1459_Buf(b)->m_view.m_00; }
static inline void* T1459_Uav(uint8_t* b) { return (void*)T1459_Buf(b)->m_rwView.m_00; }
static inline void* T1459_Shader(uint32_t off) { return *(void**)(g_1a75f30 + off); }

static inline float T1459_WaterTime()
{
    return *(const float*)(g_1a999a0 + 0x5e8) + *(const float*)(g_1a999a0 + 0x5f0);
}

// Shared tail of the size setters: mark changed and clear +0x1c..+0x3f.
static inline void T1459_MarkChanged(Unk_T1459RippleGrid* p)
{
    p->m_0c = true;
    memset((uint8_t*)p + 0x1c, 0, 0x20);
    p->m_34[2] = 0.0f;
}

// Corner vector with the size in w ((0, 0, 0, size) in mode 1).
static inline __m128 T1459_Corner(const Unk_T1459RippleGrid* p)
{
    if (p->m_4c == 1)
        return _mm_setr_ps(0.0f, 0.0f, 0.0f, p->m_50);
    return _mm_setr_ps(p->m_34[0], p->m_34[1], p->m_34[2], p->m_50);
}

// @func 0x00c51000
// Constructor-like clear (called by 0xc10ce0 and 0xc12480).
void sub_0c51000(Unk_T1459RippleGrid* p)
{
    uint8_t* b = (uint8_t*)p;
    *(uint32_t*)(b + 0x70) = 0;
    *(uint16_t*)(b + 0x74) = 0;
    memset(b + 0xa0, 0, 0x18);
    memset(b + 0xc0, 0, 0x18);
    memset(b + 0x104, 0, 0x1c);
    memset(b + 0x78, 0, 0x20);
    memset(b + 0xe0, 0, 0x20);
    p->m_120[0] = 1.0f;
    p->m_120[1] = 1.0f;
    p->m_120[2] = 1.0f;
    p->m_138 = 0;
}

// @func 0x00c51090
// Sets n cells of `size` (mode 0) and marks the grid changed.
void sub_0c51090(Unk_T1459RippleGrid* p, uint32_t n, float size)
{
    p->m_5c = n;
    p->m_60 = n >> 1;
    p->m_64 = n * n;
    p->m_4c = 0;
    p->m_50 = size;
    p->m_58 = size / (float)(uint64_t)n;
    p->m_54 = size * 0.5f;
    T1459_MarkChanged(p);
}

// @func 0x00c510e0
// Sets the size and marks the grid changed.
void sub_0c510e0(Unk_T1459RippleGrid* p, float size)
{
    p->m_50 = size;
    p->m_58 = size / (float)(uint64_t)p->m_5c;
    p->m_54 = size * 0.5f;
    T1459_MarkChanged(p);
}

// @func 0x00c51120
// Sets the size only.  No caller found.
void sub_0c51120(Unk_T1459RippleGrid* p, float size)
{
    p->m_50 = size;
    p->m_58 = size / (float)(uint64_t)p->m_5c;
    p->m_54 = size * 0.5f;
}

// @func 0x00c51150
void sub_0c51150(Unk_T1459RippleGrid* p)
{
    p->m_75 = true;
}

// @func 0x00c51160
// Releases the three buffers, the texture, UAV and view; clears m_74.
void sub_0c51160(Unk_T1459RippleGrid* p)
{
    ((Unk_RwBuffer*)p->m_a0)->Destroy();
    ((Unk_RwBuffer*)p->m_80)->Destroy();
    ((Unk_RwBuffer*)p->m_c0)->Destroy();
    sub_0b3fbf0(&p->m_e0);
    sub_0b421e0(&p->m_e8);
    sub_0b41620(&p->m_f0);
    p->m_74 = false;
}

// @func 0x00c511c0
// Empty (no caller found).
void sub_0c511c0() {}

// @func 0x00c511d0
// False when the last update is more than 50 (water time units) old; marks the grid for update
// when it is more than 30 old.  No caller found.
bool sub_0c511d0(Unk_T1459RippleGrid* p)
{
    const float age = T1459_WaterTime() - p->m_70;
    if (age > 50.0f)
        return false;
    if (age > 30.0f)
        p->m_75 = true;
    return true;
}

// @func 0x00c51210
// Stamps m_70, then queues `count` random ripple points into the frame block (while it has room,
// value 1.0): each record holds four cell indices x + y * n drawn from g_11946e0 with the byte
// cursor g_1aa07a0 (entries r, r+1 / r+3, r+4 / r+6, r+7 / r+9, r+10; the cursor advances by 12).
// Called by 0xc11ac0 and 0xc12010.
void sub_0c51210(Unk_T1459RippleGrid* p, uint32_t count, uint8_t* pBlock)
{
    p->m_70 = T1459_WaterTime();
    if (pBlock == NULL || count == 0)
        return;
    do {
        const uint32_t n = *(const uint32_t*)(pBlock + 0x40);
        if (n <= 0x27) {
            const uint32_t size = p->m_5c;
            const float    fSize = (float)size;
            const uint8_t  r = g_1aa07a0;
            const int32_t c0 = (int32_t)((uint32_t)(fSize * g_11946e0[(uint8_t)(r + 1)]) * size
                                         + (uint32_t)(fSize * g_11946e0[r]));
            const int32_t c1 = (int32_t)((uint32_t)(fSize * g_11946e0[(uint8_t)(r + 4)]) * size
                                         + (uint32_t)(fSize * g_11946e0[(uint8_t)(r + 3)]));
            const int32_t c2 = (int32_t)((uint32_t)(fSize * g_11946e0[(uint8_t)(r + 7)]) * size
                                         + (uint32_t)(fSize * g_11946e0[(uint8_t)(r + 6)]));
            const int32_t c3 = (int32_t)((uint32_t)(fSize * g_11946e0[(uint8_t)(r + 10)]) * size
                                         + (uint32_t)(fSize * g_11946e0[(uint8_t)(r + 9)]));
            g_1aa07a0 = (uint8_t)(r + 12);
            float* rec = (float*)(pBlock + 0x60 + n * 0x10);
            rec[0] = (float)c0;
            rec[1] = (float)c1;
            rec[2] = (float)c2;
            rec[3] = (float)c3;
            *(float*)(pBlock + 0x560 + n * 0x10) = 1.0f;
            *(uint32_t*)(pBlock + 0x40) = n + 1;
        }
    } while (--count != 0);
}

// @func 0x00c51390
// Queues a ripple point at pos (x, z) with `value` in the frame block, when pos falls inside the
// grid and `skip` is false.  Stamps m_70 on entry and again when queued.  `unused` (xmm0) is not
// read [V abi].
void sub_0c51390(Unk_T1459RippleGrid* p, const float* pos, bool skip, float unused, float value)
{
    (void)unused;
    p->m_70 = T1459_WaterTime();
    uint8_t* pBlock = *(uint8_t**)(sub_09b1f00() + 0x180);
    if (pBlock == NULL)
        return;
    const float x = pos[0];
    const int32_t ix = (int32_t)((x - p->m_28) / p->m_58) + (int32_t)p->m_60;
    if (ix < 0)
        return;
    const float z = pos[2];
    const int32_t iz = (int32_t)((z - p->m_30) / p->m_58) + (int32_t)p->m_60;
    if (skip || iz < 0 || (uint32_t)ix >= p->m_5c || (uint32_t)iz >= p->m_5c)
        return;
    p->m_70 = T1459_WaterTime();
    const uint32_t n = *(const uint32_t*)(pBlock + 0x40);
    if (n > 0x27)
        return;
    float* r = (float*)(pBlock + 0x60 + n * 0x10);
    r[0] = x;
    r[1] = z;
    r[2] = -1.0f;
    r[3] = -1.0f;
    *(float*)(pBlock + 0x560 + n * 0x10) = value;
    *(uint32_t*)(pBlock + 0x40) = n + 1;
}

// @func 0x00c514a0
// Out-code of (x, y) against [x0, x1] x [y0, y1]: bit 0 x < x0, bit 4 x > x1, bit 12 y < y0,
// bit 8 y > y1.  No caller found.
uint32_t sub_0c514a0(float x, float y, float x0, float x1, float y0, float y1)
{
    return (uint32_t)(x0 > x) | ((uint32_t)(x > x1) << 4) | ((uint32_t)(y0 > y) << 12) | ((uint32_t)(y > y1) << 8);
}

// @func 0x00c514e0
// Cohen-Sutherland clip of the segment (x0, y0)-(x1, y1) against [xmin, xmax] x [ymin, ymax]
// with 0xc514a0's out-codes (inlined); the end points are moved in place.  False when the
// segment is outside.  No caller found.
bool sub_0c514e0(float* x0, float* y0, float* x1, float* y1, float xmin, float xmax, float ymin,
                 float ymax)
{
    uint32_t code0 = sub_0c514a0(*x0, *y0, xmin, xmax, ymin, ymax);
    uint32_t code1 = sub_0c514a0(*x1, *y1, xmin, xmax, ymin, ymax);
    while ((code0 | code1) != 0) {
        if ((code0 & code1) != 0)
            return false;
        float x = *x0;
        float y = *y0;
        const uint32_t code = code0 != 0 ? code0 : code1;
        if (code & 0x100) {
            x = x + (ymax - y) * (*x1 - x) / (*y1 - y);
            y = ymax;
        } else if (code & 0x1000) {
            x = x + (ymin - y) * (*x1 - x) / (*y1 - y);
            y = ymin;
        } else if (code & 0x10) {
            y = y + (xmax - x) * (*y1 - y) / (*x1 - x);
            x = xmax;
        } else if (code & 0x1) {
            y = y + (xmin - x) * (*y1 - y) / (*x1 - x);
            x = xmin;
        }
        if (code == code0) {
            *x0 = x;
            *y0 = y;
            code0 = sub_0c514a0(*x0, *y0, xmin, xmax, ymin, ymax);
        } else {
            *x1 = x;
            *y1 = y;
            code1 = sub_0c514a0(*x1, *y1, xmin, xmax, ymin, ymax);
        }
    }
    return true;
}

// @func 0x00c51760
// Queues a ripple segment from a to b ((x, z) of each) with `value` in the frame block (up to 40),
// stamping m_70.
void sub_0c51760(Unk_T1459RippleGrid* p, const float* a, const float* b, float value)
{
    uint8_t* pBlock = *(uint8_t**)(sub_09b1f00() + 0x180);
    if (pBlock == NULL)
        return;
    const uint32_t n = *(const uint32_t*)(pBlock + 0x44);
    if (n > 0x27)
        return;
    p->m_70 = T1459_WaterTime();
    uint32_t* r = (uint32_t*)(pBlock + 0x2e0 + n * 0x10);
    r[0] = *(const uint32_t*)&a[0];
    r[1] = *(const uint32_t*)&a[2];
    r[2] = *(const uint32_t*)&b[0];
    r[3] = *(const uint32_t*)&b[2];
    *(float*)(pBlock + 0x564 + n * 0x10) = value;
    *(uint32_t*)(pBlock + 0x44) = n + 1;
}

// @func 0x00c51800
// Empty (called by 0xc122c0).
void sub_0c51800(Unk_T1459RippleGrid* /*p*/) {}

// @func 0x00c51810
// The frame block's corner vector (+0x820), or (0, 0, 0, 15) without a block.
Unk_Vec4 sub_0c51810()
{
    const uint8_t* pFrame = sub_09b1f00();
    if (pFrame != NULL) {
        const uint8_t* pBlock = *(uint8_t* const*)(pFrame + 0x180);
        if (pBlock != NULL)
            return Unk_Vec4(_mm_loadu_ps((const float*)(pBlock + 0x820)));
    }
    return Unk_Vec4(_mm_setr_ps(0.0f, 0.0f, 0.0f, 15.0f));   // rodata 0x11946a0
}

// @func 0x00c51850
// Corner vector (size in w); with `withOffset` the corner offset is used even in mode 1.  No
// caller found.
Unk_Vec4 sub_0c51850(const Unk_T1459RippleGrid* p, bool withOffset)
{
    Unk_Vec4 r(_mm_setzero_ps());
    r = Unk_Vec4(T1459_Corner(p));
    if (withOffset)
        r = Unk_Vec4(_mm_setr_ps(p->m_34[0], p->m_34[1], p->m_34[2], p->m_50));
    return r;
}

// @func 0x00c518b0
// Moves the grid to pos: both position copies and the corner (origin - size / 2, 0, ...).
void sub_0c518b0(Unk_T1459RippleGrid* p, const float* pos)
{
    p->m_10[2] = pos[2];
    p->m_10[0] = pos[0];
    p->m_10[1] = pos[1];
    const float half = p->m_54;
    p->m_34[0] = p->m_28 - half;
    p->m_34[1] = 0.0f;
    p->m_34[2] = p->m_30 - half;
    p->m_00[2] = pos[2];
    p->m_00[0] = pos[0];
    p->m_00[1] = pos[1];
}

// @func 0x00c51900
// Recentres the grid on m_10 in whole cells.  The cell shift (x, z) goes to m_68 / m_6c; when it
// exceeds n cells in either axis the origin snaps to m_10's cell, the shift is cleared and the
// grid is marked for update; otherwise the origin moves by the shift and the negated shift is
// stored.  Both paths save the old origin (m_40) and m_10 (m_1c) and rebuild the corner.
// Called by 0xc52a30.
void sub_0c51900(Unk_T1459RippleGrid* p)
{
    const float cell = p->m_58;
    const int32_t dx = (int32_t)((p->m_10[0] - p->m_28) / cell);
    const int32_t dz = (int32_t)((p->m_10[2] - p->m_30) / cell);
    int32_t* pShift = (int32_t*)&p->m_68;
    pShift[0] = dx;
    pShift[1] = dz;
    if ((dx | dz) == 0)
        return;
    const uint32_t n = p->m_5c;
    const uint32_t adx = (uint32_t)(dx < 0 ? -dx : dx);
    const uint32_t adz = (uint32_t)(dz < 0 ? -dz : dz);
    if (adx > n || adz > n) {
        p->m_40[0] = p->m_28;
        p->m_40[1] = p->m_2c;
        p->m_40[2] = p->m_30;
        const int32_t ix = (int32_t)(p->m_10[0] / cell);
        const int32_t iz = (int32_t)(p->m_10[2] / cell);
        p->m_28 = cell * (float)ix;
        p->m_2c = 0.0f;
        p->m_30 = cell * (float)iz;
        p->m_1c[0] = p->m_10[0];
        p->m_1c[1] = p->m_10[1];
        p->m_1c[2] = p->m_10[2];
        p->m_68 = 0;
        const float half = p->m_54;
        p->m_34[0] = p->m_28 - half;
        p->m_34[1] = 0.0f;
        p->m_34[2] = p->m_30 - half;
        p->m_75 = true;
        return;
    }
    p->m_40[0] = p->m_28;
    p->m_40[1] = p->m_2c;
    p->m_40[2] = p->m_30;
    const float x = (float)dx * cell + p->m_28;
    const float y = 0.0f + p->m_2c;
    const float z = cell * (float)dz + p->m_30;
    p->m_28 = x;
    p->m_2c = y;
    p->m_30 = z;
    p->m_1c[0] = p->m_10[0];
    p->m_1c[1] = p->m_10[1];
    p->m_1c[2] = p->m_10[2];
    const float half = p->m_54;
    p->m_34[0] = x - half;
    p->m_34[1] = 0.0f;
    p->m_34[2] = z - half;
    pShift[0] = -dx;
    pShift[1] = -dz;
}

// @func 0x00c51a60
// Empty (no caller found).
void sub_0c51a60() {}

// @func 0x00c51a70
// Marks the grid for update when the last update is between 30 and 50 old.  No caller found.
void sub_0c51a70(Unk_T1459RippleGrid* p)
{
    const float age = T1459_WaterTime() - p->m_70;
    if (age > 50.0f)
        return;
    if (age > 30.0f)
        p->m_75 = true;
}

// @func 0x00c51ab0
// Creates one read/write buffer and names it and its two views; p is not read.  Same code as
// 0xa39ed0 (wetfx.cpp).  Inlined three times into 0xc51b40; no caller.
void sub_0c51ab0(Unk_T1459RippleGrid* p, Unk_RwBuffer* pBuf, Unk_GpuFormat fmt, uint32_t a, uint32_t b,
                 const char* bufName, const char* viewName)
{
    (void)p;
    pBuf->Create(sub_0b3a610(), fmt, a, b, 0, 0, 0);
    sub_0b2db90(pBuf, bufName);
    sub_0b2ddd0(&pBuf->m_view, viewName);
    sub_0b2ddd0(&pBuf->m_rwView, viewName);
}

// @func 0x00c51b40
// Creates the GPU resources once (m_74): the 0x810-byte constant buffer at +0x78, the three ripple
// buffers of n * n elements (t1 +0xa0, t2 +0x80, t0 +0xc0) and takes the output UAV / view from
// the render-target manager (g_17a1290 +0x20d8, *(g_17a1290 +0x20b8)).  Called by 0xc52a30.
void sub_0c51b40(Unk_T1459RippleGrid* p)
{
    if (p->m_74)
        return;
    void* pDevice = sub_0b3a610();
    if (pDevice == NULL)
        return;
    const uint32_t memType = 0x10;
    sub_0b49500(p->m_78, pDevice, &memType, 0x810, 7, NULL);
    sub_0c51ab0(p, T1459_Buf(p->m_a0), Unk_GpuFormat(0x10), 4, p->m_64, "ripples-grid-t1-buffer",
                "ripples-grid-t1-texture");
    sub_0c51ab0(p, T1459_Buf(p->m_80), Unk_GpuFormat(0x10), 4, p->m_64, "ripples-grid-t2-buffer",
                "ripples-grid-t2-texture");
    sub_0c51ab0(p, T1459_Buf(p->m_c0), Unk_GpuFormat(0x10), 4, p->m_64, "ripples-grid-t0-buffer",
                "ripples-grid-t0-texture");
    p->m_e8 = *(void**)(g_17a1290 + 0x20d8);
    p->m_f0 = **(void***)(g_17a1290 + 0x20b8);
    p->m_74 = true;
}

// @func 0x00c51d30
// Uploads the frame block pSrc as the 0x810-byte constant buffer (allocator +0x78; ppGpu receives
// the GPU address from sub_0b436b0): header words, the grid's cell size / n / 2 / half size /
// origin, the point and segment counts, all 40 point and segment records reset to -1 before the
// used ones are copied, and all 40 values.  Called by 0xc52690.
void sub_0c51d30(Unk_T1459RippleGrid* p, Unk_GfxContext* pCtx, void** ppGpu, const uint8_t* pSrc)
{
    uint8_t* b = (uint8_t*)sub_0b436b0((void**)p->m_78, 0x810, ppGpu);
    memset(b, 0, 0x810);
    *(uint32_t*)(b + 0x00) = 1;
    *(uint32_t*)(b + 0x04) = *(const uint32_t*)(pSrc + 0x04);
    memcpy(b + 0x10, pSrc + 0x10, 0x20);
    *(uint32_t*)(b + 0x30) = *(const uint32_t*)(pSrc + 0x30);
    *(uint32_t*)(b + 0x0c) = 0;
    const float cell = p->m_58;
    *(float*)(b + 0x48) = cell + cell;
    *(float*)(b + 0x34) = (float)p->m_60;
    *(float*)(b + 0x38) = p->m_54;
    *(float*)(b + 0x3c) = cell;
    *(float*)(b + 0x50) = p->m_28;
    *(float*)(b + 0x54) = p->m_30;
    *(float*)(b + 0x7e8) = p->m_30;
    *(float*)(b + 0x7e0) = p->m_28;
    *(float*)(b + 0x7e4) = p->m_2c;
    *(uint32_t*)(b + 0x58) = *(const uint32_t*)(pSrc + 0x58);
    *(uint32_t*)(b + 0x5c) = *(const uint32_t*)(pSrc + 0x5c);
    *(uint32_t*)(b + 0x40) = *(const uint32_t*)(pSrc + 0x40);
    *(uint32_t*)(b + 0x44) = *(const uint32_t*)(pSrc + 0x44);
    for (uint32_t i = 0; i < 40; i++) {
        _mm_storeu_ps((float*)(b + 0x60 + i * 0x10), _mm_set1_ps(-1.0f));    // rodata 0x11946b0
        _mm_storeu_ps((float*)(b + 0x2e0 + i * 0x10), _mm_set1_ps(-1.0f));
        _mm_storeu_ps((float*)(b + 0x560 + i * 0x10), _mm_setzero_ps());
    }
    const uint64_t nPoints = *(const uint32_t*)(pSrc + 0x40);
    for (uint64_t i = 0; i < nPoints; i++)
        _mm_storeu_ps((float*)(b + 0x60 + i * 0x10), _mm_loadu_ps((const float*)(pSrc + 0x60 + i * 0x10)));
    const uint64_t nSegments = *(const uint32_t*)(pSrc + 0x44);
    for (uint64_t i = 0; i < nSegments; i++)
        _mm_storeu_ps((float*)(b + 0x2e0 + i * 0x10), _mm_loadu_ps((const float*)(pSrc + 0x2e0 + i * 0x10)));
    for (uint32_t off = 0x560; off != 0x7e0; off += 0x10)
        _mm_storeu_ps((float*)(b + off), _mm_loadu_ps((const float*)(pSrc + off)));
    sub_0b437d0((void**)p->m_78, pCtx, b, 0x810);
}

// @func 0x00c51f00
// Compute pass: shader g_1a75f30 +0x218 with UAVs (*pB, *pA); p is not read.  Inlined twice into
// 0xc52690; no caller.
void sub_0c51f00(Unk_T1459RippleGrid* p, Unk_GfxContext* pCtx, void* const* ppCb, const Unk_BufferRwView* pA,
                 const Unk_BufferRwView* pB)
{
    (void)p;
    sub_0b30860(pCtx);
    sub_0b327b0(pCtx, T1459_Shader(0x218));
    sub_0b31df0(pCtx, 0, 1, ppCb);
    void* uavs[2] = { (void*)pB->m_00, (void*)pA->m_00 };
    sub_0b32230(pCtx, 0, 2, uavs);
    void* pLabel = NULL;
    sub_0b30340(pCtx, 4, 4, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    void* none[2] = { NULL, NULL };
    sub_0b32230(pCtx, 0, 2, none);
    sub_0b30870(pCtx);
}

// @func 0x00c51fd0
// Compute pass: shader g_1a75f30 +0x220 with the three buffers' UAVs (t0, t1, t2).  Inlined into
// 0xc52690; no caller.
void sub_0c51fd0(Unk_T1459RippleGrid* p, Unk_GfxContext* pCtx, void* const* ppCb)
{
    sub_0b30860(pCtx);
    sub_0b327b0(pCtx, T1459_Shader(0x220));
    sub_0b31df0(pCtx, 0, 1, ppCb);
    void* uavs[3] = { T1459_Uav(p->m_c0), T1459_Uav(p->m_a0), T1459_Uav(p->m_80) };
    sub_0b32230(pCtx, 0, 3, uavs);
    void* pLabel = NULL;
    sub_0b30340(pCtx, 4, 4, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    void* none[3] = { NULL, NULL, NULL };
    sub_0b32230(pCtx, 0, 3, none);
    sub_0b30870(pCtx);
}

// @func 0x00c520b0
// Compute pass: shader g_1a75f30 +0x200 (mode 1), +0x208 (mode 2) or +0x1f8, reading t1 and t2,
// writing t0.  Called by 0xc52690 with the frame block's +0x04.
void sub_0c520b0(Unk_T1459RippleGrid* p, Unk_GfxContext* pCtx, void* const* ppCb, int32_t mode)
{
    sub_0b30860(pCtx);
    void* pShader;
    if (mode == 1)
        pShader = T1459_Shader(0x200);
    else if (mode == 2)
        pShader = T1459_Shader(0x208);
    else
        pShader = T1459_Shader(0x1f8);
    sub_0b327b0(pCtx, pShader);
    sub_0b31df0(pCtx, 0, 1, ppCb);
    void* views[2] = { T1459_View(p->m_a0), T1459_View(p->m_80) };
    sub_0b32210(pCtx, 0, 2, views);
    void* uav[1] = { T1459_Uav(p->m_c0) };
    sub_0b32230(pCtx, 0, 1, uav);
    void* pLabel = NULL;
    sub_0b30340(pCtx, 4, 4, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    void* noViews[2] = { NULL, NULL };
    sub_0b32210(pCtx, 0, 2, noViews);
    void* noUav[1] = { NULL };
    sub_0b32230(pCtx, 0, 1, noUav);
    sub_0b30870(pCtx);
}

// @func 0x00c521e0
// Compute pass: shader g_1a75f30 +0x210 writing t0.  Inlined into 0xc52690; no caller.
void sub_0c521e0(Unk_T1459RippleGrid* p, Unk_GfxContext* pCtx, void* const* ppCb)
{
    sub_0b30860(pCtx);
    sub_0b327b0(pCtx, T1459_Shader(0x210));
    sub_0b31df0(pCtx, 0, 1, ppCb);
    void* uav[1] = { T1459_Uav(p->m_c0) };
    sub_0b32230(pCtx, 0, 1, uav);
    void* pLabel = NULL;
    sub_0b30340(pCtx, 4, 4, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    void* noUav[1] = { NULL };
    sub_0b32230(pCtx, 0, 1, noUav);
    sub_0b30870(pCtx);
}

// @func 0x00c522b0
// Compute pass: shader g_1a75f30 +0x228 reading t0, writing the output UAV m_e8; then
// sub_0b30590.  Called by 0xc52690.
void sub_0c522b0(Unk_T1459RippleGrid* p, Unk_GfxContext* pCtx, void* const* ppCb)
{
    sub_0b30860(pCtx);
    sub_0b327b0(pCtx, T1459_Shader(0x228));
    sub_0b31df0(pCtx, 0, 1, ppCb);
    void* view[1] = { T1459_View(p->m_c0) };
    sub_0b32210(pCtx, 0, 1, view);
    void* uav[1] = { p->m_e8 };
    sub_0b32230(pCtx, 0, 1, uav);
    void* pLabel = NULL;
    sub_0b30340(pCtx, 4, 4, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    void* noView[1] = { NULL };
    sub_0b32210(pCtx, 0, 1, noView);
    void* noUav[1] = { NULL };
    sub_0b32230(pCtx, 0, 1, noUav);
    sub_0b30870(pCtx);
    sub_0b30590(pCtx);
}

// @func 0x00c523c0
// Draws seven passes (mips 0..6) of render-target set 0x6d with a full-screen quad (shader 0x69 of
// g_1a79368): texture *(g_17a1290 +0x20b0), constant (s / w, s / h, mip - 1, 0) with s from
// g_1194bc0 and w / h the u16 size at g_17a1290 +0x20ee / +0x20f0 shifted down by mip - 1
// (unshifted for mip 0, at least 1); each pass also calls sub_0b309c0 for every non-NULL entry of
// the table at g_17a1290 +0x6a68 (count +0x6a60) with that entry's +0x20 array [mip].  p is not
// read.  Called by 0xc52690.
void sub_0c523c0(Unk_T1459RippleGrid* p, Unk_GfxContext* pCtx)
{
    (void)p;
    void* noTex[3] = { NULL, NULL, NULL };   // only [0] is passed [V 0xc52666]
    void* pTex = NULL;
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    void* samplers[2] = { g_179fb98.m_000[2], g_179fb98.m_000[0] };
    SetPsSamplers(pCtx, 0, 2, samplers);
    for (uint64_t mip = 0; mip != 7; mip++) {
        sub_0abd6e0(g_17a1290, pCtx, 0x6d, 0, (uint32_t)mip, false);
        pTex = *(void**)(g_17a1290 + 0x20b0);
        const int32_t level = (int32_t)mip - 1;
        uint16_t w = *(const uint16_t*)(g_17a1290 + 0x20ee);
        uint16_t h = *(const uint16_t*)(g_17a1290 + 0x20f0);
        if (mip != 0) {
            w = (uint16_t)((uint32_t)w >> level);
            h = (uint16_t)((uint32_t)h >> level);
        }
        if (w == 0)
            w = 1;
        if (h == 0)
            h = 1;
        const float fw = (float)w;
        const float fh = (float)h;
        void* pAlloc = *(void**)(g_1a75f30 + 0x688);
        void* pGpu = NULL;
        float* c = (float*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
        const float s = g_1194bc0[(int32_t)mip];
        _mm_storeu_ps(c, _mm_setr_ps(s / fw, s / fh, (float)level, 0.0f));
        void* pAlloc2 = *(void**)(g_1a75f30 + 0x688);
        sub_0b437d0(&pAlloc2, pCtx, c, 0x10);
        void* cbs[1] = { pGpu };
        SetVsConstantBuffers(pCtx, 2, 1, cbs);
        SetPsConstantBuffers(pCtx, 2, 1, cbs);
        SetPsTextures(pCtx, 0, 1, &pTex);
        sub_0b90ea0(g_1a79368, pCtx, 0x69, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        for (uint32_t i = 0; i < *(const uint32_t*)(g_17a1290 + 0x6a60); i++) {
            uint8_t* pEntry = *(uint8_t**)(g_17a1290 + 0x6a68 + (uint64_t)i * 8);
            if (pEntry != NULL)
                sub_0b309c0(pCtx, (void*)(*(void***)(pEntry + 0x20) + mip), i, 0);
        }
        SetPsTextures(pCtx, 0, 1, noTex);
    }
}

// @func 0x00c52690
// Records the ripple work into pCtx for the frame block pBlock: uploads the constants (0xc51d30),
// then either clears the buffers (forced by the water manager's byte +0x274, which is reset, or by
// the block's +0x0c), or with a zero +0x58 splats the queued points / segments (when any), or
// scrolls (two buffer copies in mode 1, else two 0xc51f00 passes) and simulates (0xc520b0); always
// ends with the output pass (0xc522b0) and the mip passes (0xc523c0).  Called by 0xc52af0.
void sub_0c52690(Unk_T1459RippleGrid* p, Unk_GfxContext* pCtx, const uint8_t* pBlock)
{
    void* pCb = NULL;
    sub_0c51d30(p, pCtx, &pCb, pBlock);
    if (g_1a999a0[0x274] != 0 || *(const uint32_t*)(pBlock + 0x0c) != 0) {
        g_1a999a0[0x274] = 0;
        sub_0c51fd0(p, pCtx, &pCb);
    } else if (*(const float*)(pBlock + 0x58) == 0.0f) {
        if (*(const uint32_t*)(pBlock + 0x40) != 0 || *(const uint32_t*)(pBlock + 0x44) != 0)
            sub_0c521e0(p, pCtx, &pCb);
    } else {
        if (p->m_4c == 1) {
            sub_0b2ffa0(pCtx, T1459_Buf(p->m_80)->m_pMemory, T1459_Buf(p->m_a0)->m_pMemory);
            sub_0b2ffa0(pCtx, T1459_Buf(p->m_a0)->m_pMemory, T1459_Buf(p->m_c0)->m_pMemory);
        } else {
            sub_0c51f00(p, pCtx, &pCb, &T1459_Buf(p->m_80)->m_rwView, &T1459_Buf(p->m_a0)->m_rwView);
            sub_0c51f00(p, pCtx, &pCb, &T1459_Buf(p->m_a0)->m_rwView, &T1459_Buf(p->m_c0)->m_rwView);
        }
        sub_0c520b0(p, pCtx, &pCb, *(const int32_t*)(pBlock + 0x04));
    }
    sub_0c522b0(p, pCtx, &pCb);
    sub_0c523c0(p, pCtx);
}

// @func 0x00c52a30
// Per-frame update into the frame block pOut: when older than 50 and not flagged, writes 0 to
// pOut[0] and returns; otherwise (flagging it when older than 30) runs 0xc51b40 and 0xc51900 and
// publishes the corner (+0x820), m_68 (+0x10 / +0x14), n (+0x18) and n*n (+0x1c); clears m_75.
void sub_0c52a30(Unk_T1459RippleGrid* p, uint8_t* pOut)
{
    const float age = T1459_WaterTime() - p->m_70;
    if (age > 50.0f) {
        if (!p->m_75) {
            *(uint32_t*)pOut = 0;
            return;
        }
    } else if (age > 30.0f) {
        p->m_75 = true;
    }
    sub_0c51b40(p);
    sub_0c51900(p);
    const __m128 corner = T1459_Corner(p);
    _mm_storeu_ps((float*)(pOut + 0x820), corner);
    *(uint32_t*)(pOut + 0x10) = (uint32_t)p->m_68;
    *(uint32_t*)(pOut + 0x14) = (uint32_t)(p->m_68 >> 32);
    *(uint32_t*)(pOut + 0x18) = p->m_5c;
    *(uint32_t*)(pOut + 0x1c) = p->m_64;
    p->m_75 = false;
}

// @func 0x00c52af0
// Opens the graphics context "RipplesWork" (stored at the frame block's +0x810) and records the
// ripple work ("WaterBump Work" marker) when the block exists and its +0x00 is set; a pending
// update (m_75) sets the block's +0x0c first.  Tail-called by 0xc12200.
void sub_0c52af0(Unk_T1459RippleGrid* p, uint8_t* pBlock)
{
    if (pBlock == NULL || *(const uint32_t*)pBlock == 0)
        return;
    if (p->m_75)
        *(uint32_t*)(pBlock + 0x0c) = 1;
    void* frame = (void*)*(const uint64_t*)sub_09b1f00();
    Unk_AllocContext allocCtx = { 0x32 };
    Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)"RipplesWork", 0xffffffff, frame, &allocCtx);
    *(Unk_GfxContext**)(pBlock + 0x810) = pCtx;
    sub_0b2b930(pCtx, 0);
    sub_0b32ad0(pCtx, "WaterBump Work");
    sub_0c52690(p, pCtx, pBlock);
    sub_0b32ae0(pCtx);
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, NULL);
}

// @func 0x00c52ba0
// The ripple view, or the fallback texture g_1a39230 before the resources exist.
void* sub_0c52ba0(const Unk_T1459RippleGrid* p)
{
    return p->m_74 ? p->m_f0 : g_1a39230;
}

// @func 0x00c52bc0
// Sets mode and size: a mode change also resets as 0xc510e0 does; the size fields are written
// again in either case.
void sub_0c52bc0(Unk_T1459RippleGrid* p, int32_t mode, float size)
{
    if (p->m_4c != mode) {
        p->m_4c = mode;
        sub_0c510e0(p, size);
    }
    p->m_50 = size;
    p->m_58 = size / (float)(uint64_t)p->m_5c;
    p->m_54 = size * 0.5f;
}
