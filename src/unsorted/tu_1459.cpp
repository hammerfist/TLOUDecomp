// tu_1459.cpp
//
// Reconstruction of TU 1459 (0xc50e20..0xc52c3c, 36 functions).  Reconstruction by render-51:
// 22 of 36.  Module label ndlib/render/particle (db/curated/tu_modules.csv, neighbour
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
// NOT reconstructed (released): 0xc51210 (370), 0xc514e0 (638), 0xc51900 (344), 0xc51ab0,
// 0xc51b40 (buffer creation), 0xc51d30, 0xc51f00, 0xc51fd0, 0xc520b0, 0xc521e0, 0xc522b0,
// 0xc523c0, 0xc52690 (926), 0xc52af0: GPU command code (compute dispatches, constant buffers,
// shader tables) through render calls whose argument layouts are not established.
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
    uint8_t  m_1c[0x0c];  // +0x1c cleared with +0x28..+0x3f on a size change
    float    m_28;        // +0x28 x origin
    float    m_2c;
    float    m_30;        // +0x30 z origin
    float    m_34[3];     // +0x34 corner (m_28 - m_54, 0, m_30 - m_54)
    uint8_t  pad_40[0x0c];
    int32_t  m_4c;        // +0x4c mode (1: no corner offset)
    float    m_50;        // +0x50 size
    float    m_54;        // +0x54 size / 2
    float    m_58;        // +0x58 cell size = size / n
    uint32_t m_5c;        // +0x5c n (cells per side)
    uint32_t m_60;        // +0x60 n / 2
    uint32_t m_64;        // +0x64 n * n
    uint64_t m_68;        // +0x68 copied out by 0xc52a30 as two words
    float    m_70;        // +0x70 water time of the last update
    bool     m_74;        // +0x74 resources created
    bool     m_75;        // +0x75 needs an update
    uint8_t  pad_76[2];
    uint8_t  m_78[8];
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

void sub_0c51b40(Unk_T1459RippleGrid* p);   // this TU, not reconstructed (creates the ripple buffers)
void sub_0c51900(Unk_T1459RippleGrid* p);   // this TU, not reconstructed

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
void sub_0c51800() {}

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
    _mm_storeu_ps((float*)(pOut + 0x820), T1459_Corner(p));
    *(uint32_t*)(pOut + 0x10) = (uint32_t)p->m_68;
    *(uint32_t*)(pOut + 0x14) = (uint32_t)(p->m_68 >> 32);
    *(uint32_t*)(pOut + 0x18) = p->m_5c;
    *(uint32_t*)(pOut + 0x1c) = p->m_64;
    p->m_75 = false;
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
