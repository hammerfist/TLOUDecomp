// Reconstruction of TU 1243 (0xaaf060..0xab00af, 10 functions): the level's run-length encoded
// voxel occupancy grid (one logged-in slot, g_179f608), its point query and two sampling helpers.
// Reconstruction by render-45.
//
// Path UNRESOLVED: no path string (only the per-TU helper pair's assert format).
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, medium).  The file name
// stays tu_1243.cpp (src/unsorted/AGENTS.md).
// Render evidence is weak: the only outside callers are gamelib/level/data-loading.cpp
// (PackageLoginResItem, resource item type 0x36, tail calls 0x7a5af7 / 0x7a5d4d) logging the item
// data (+0x20) in and out of g_179f608 [V].  sub_0aaf7a0 and sub_0aaf920 have no code or data
// references in the image (UNRESOLVED: dead code, or reached through a table not in xrefs).
// sub_0aaf920 records its samples in a 32-entry debug point list (g_179f610 / g_179f620) that
// nothing else in the image reads [V xrefs]; its consumer is UNRESOLVED.
//
// Grid data (file-local overlay, only this TU reads it) [V 0xaaf270]:
//   +0x00 int32 type: 1 = no origin, 2 = origin at +0x30 (layout below shifts by 0x10)
//   +0x04 / +0x08 min / max cell x, +0x0c / +0x10 y, +0x14 / +0x18 z (int32, max exclusive)
//   +0x1c, +0x1d, +0x1e: axis indices (0..2) of the slice row axis, the slice column axis and the
//        slice axis
//   +0x20 / +0x24 / +0x28 cells per unit in x / y / z (float)
//   type 1: +0x30 run table, +0x40 slice pointers; type 2: +0x30 origin xyz, +0x40 run table,
//   +0x50 slice pointers.
// A slice is { uint16 count; uint16 code[count] }: code & 0x3fff selects run list (run table
// entry 1 + index), code >> 14 is a repeat count minus one.  A run list is { uint8 first value;
// uint8 lengths... }: after each run the value flips between 0 and 0xff, except after a run of
// length 0xff (continuation); a row ends when the lengths sum to the row width.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

#include "unk/render.h"     // Unk_179f608, g_179f608, sub_0aaf240 / 250 / 260 (render-45 section)
#include "unk/msg.h"        // ScopedTempAllocator
#include "unk/nd-tu-statics.h"

// @func 0x00aaf060 sym=_ZL11sub_0aaf060PcmPKcz
// @func 0x00aaf120 sym=_ZL11sub_0aaf120PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aaf060, sub_0aaf120)

Unk_179f608 g_179f608;

// Debug point list filled by sub_0aaf920 (file-local; `mov [rip+g]` access) [V].
struct Unk_GridDebugPoint
{
    float   m_pos[3];   // +0x00 grid-local position
    int32_t m_value;    // +0x0c sample result, 1 for the query point itself
};
static uint32_t           g_179f610;                                   // count
static Unk_GridDebugPoint g_179f620[32] __attribute__((aligned(16)));

static inline void GridDebugPush(float x, float y, float z, int32_t value)
{
    if (g_179f610 == 32)
        return;
    Unk_GridDebugPoint& p = g_179f620[g_179f610++];
    p.m_pos[0] = x;
    p.m_pos[1] = y;
    p.m_pos[2] = z;
    p.m_value = value;
}

// @func 0x00aaf240
void sub_0aaf240(Unk_179f608* pSlot)
{
    pSlot->m_pData = NULL;
}

// @func 0x00aaf250
// [V] Login: takes the data only when the slot is empty.
void sub_0aaf250(Unk_179f608* pSlot, const void* pData)
{
    if (pSlot->m_pData == NULL)
        pSlot->m_pData = (const uint8_t*)pData;
}

// @func 0x00aaf260
// [V] Logout: clears the slot only when it holds this data.
void sub_0aaf260(Unk_179f608* pSlot, const void* pData)
{
    if (pSlot->m_pData == (const uint8_t*)pData)
        pSlot->m_pData = NULL;
}

// Shared body of both grid types (the image has two inlined copies that differ only in the
// offsets of the run table and the slice pointers).
static inline uint32_t GridQuery(const uint8_t* g, float fx, float fy, float fz, const uint8_t* pRunTable,
                                 const uint16_t* const* ppSlices)
{
    const int32_t* bounds = (const int32_t*)(g + 4);
    int32_t ix = (int32_t)(fx * *(const float*)(g + 0x20));
    int32_t local[3];
    int32_t dims[3];
    local[0] = ix - bounds[0];
    if (local[0] < 0 || ix >= bounds[1])
        return 2;
    int32_t iy = (int32_t)(fy * *(const float*)(g + 0x24));
    local[1] = iy - bounds[2];
    if (local[1] < 0 || iy >= bounds[3])
        return 2;
    int32_t iz = (int32_t)(fz * *(const float*)(g + 0x28));
    local[2] = iz - bounds[4];
    if (local[2] < 0 || iz >= bounds[5])
        return 2;
    dims[0] = bounds[1] - bounds[0];
    dims[1] = bounds[3] - bounds[2];
    dims[2] = bounds[5] - bounds[4];

    const int64_t col = local[g[0x1c]];
    const int64_t row = local[g[0x1d]];
    const uint16_t* pSlice = ppSlices[local[g[0x1e]]];
    const uint8_t* const* ppRuns = (const uint8_t* const*)pRunTable;

    ScopedTempAllocator temp("", 0, "");
    // Never deleted: the buffer lives in the scoped temp allocator [V no delete call].
    uint8_t* pBuf = new uint8_t[(int64_t)dims[g[0x1c]] * (int64_t)dims[g[0x1d]]];
    const int32_t width = dims[g[0x1c]];
    uint8_t* pDst = pBuf;
    for (uint32_t i = 0; i < pSlice[0]; ++i) {
        uint32_t code = pSlice[1 + i];
        const uint8_t* pRuns = ppRuns[1 + (code & 0x3fff)];
        uint16_t repeat = (uint16_t)(((code & 0xc000) >> 14) + 1);
        do {
            uint8_t value = pRuns[0];
            const uint8_t* pLen = pRuns + 1;
            uint32_t len;
            for (int32_t x = 0; x != width; x += (int32_t)len) {
                len = *pLen++;
                uint8_t flip = (len == 0xff) ? 0 : 0xff;   // a 0xff run continues the value
                if (len != 0) {
                    memset(pDst, value, len);
                    pDst += len;
                }
                value ^= flip;
            }
        } while (--repeat != 0);
    }
    return pBuf[(int64_t)width * row + col] == 0;
}

// @func 0x00aaf270
// [V] 2 when there is no grid, the type is unknown or the point is outside the cell bounds;
// otherwise 1 when the decoded cell byte is 0, else 0.  Type 2 subtracts the origin first.
uint32_t sub_0aaf270(const Unk_179f608* pSlot, float x, float y, float z)
{
    const uint8_t* g = pSlot->m_pData;
    if (g == NULL)
        return 2;
    int32_t type = *(const int32_t*)g;
    if (type == 2) {
        const float* origin = (const float*)(g + 0x30);
        return GridQuery(g, x - origin[0], y - origin[1], z - origin[2], *(const uint8_t* const*)(g + 0x40),
                         (const uint16_t* const*)(g + 0x50));
    }
    if (type != 1)
        return 2;
    return GridQuery(g, x, y, z, *(const uint8_t* const*)(g + 0x30), (const uint16_t* const*)(g + 0x40));
}

// @func 0x00aaf7a0
// [V] Type 1 grids only: the 3 x 3 x 3 cells around the point's cell, out[(dz + 1) * 9 +
// (dy + 1) * 3 + (dx + 1)] = sub_0aaf270 at cell / cells-per-unit.  Nothing is written otherwise.
void sub_0aaf7a0(const Unk_179f608* pSlot, int32_t* pOut, float x, float y, float z)
{
    const uint8_t* g = pSlot->m_pData;
    if (g == NULL || *(const int32_t*)g != 1)
        return;
    const float* scale = (const float*)(g + 0x20);
    int32_t ix = (int32_t)(x * scale[0]);
    int32_t iy = (int32_t)(y * scale[1]);
    int32_t iz = (int32_t)(z * scale[2]);
    float x0 = (float)(ix - 1);
    float x1 = (float)ix;
    float x2 = (float)(ix + 1);
    int32_t* pPlane = pOut;
    for (int64_t dz = -1; dz != 2; ++dz) {
        float cz = (float)(int32_t)(dz + iz);
        int32_t* pRow = pPlane;
        for (int64_t dy = 0; dy != 3; ++dy) {
            float cy = (float)(int32_t)(iy - 1 + dy);
            pRow[0] = (int32_t)sub_0aaf270(pSlot, x0 / scale[0], cy / scale[1], cz / scale[2]);
            pRow[1] = (int32_t)sub_0aaf270(pSlot, x1 / scale[0], cy / scale[1], cz / scale[2]);
            pRow[2] = (int32_t)sub_0aaf270(pSlot, x2 / scale[0], cy / scale[1], cz / scale[2]);
            pRow += 3;
        }
        pPlane += 9;
    }
}

// @func 0x00aaf920
// [V] out[0..7] = 2 (rodata 0x116be80), then for a type 1 or 2 grid the eight corners of the
// point's cell (floor / ceil of position * cells-per-unit, divided back) are sampled in the order
// (lo,lo,lo) (hi,lo,lo) (hi,hi,lo) (lo,hi,lo) (lo,lo,hi) (hi,lo,hi) (hi,hi,hi) (lo,hi,hi) and pushed
// to the debug list with their result, followed by the grid-local query point with value 1.
// Type 2 samples at origin + corner and pushes (origin + corner) - origin.
void sub_0aaf920(const Unk_179f608* pSlot, int32_t* pOut, float x, float y, float z)
{
    for (int i = 0; i < 8; ++i)
        pOut[i] = 2;
    const uint8_t* g = pSlot->m_pData;
    if (g == NULL)
        return;
    int32_t type = *(const int32_t*)g;
    const float* scale = (const float*)(g + 0x20);
    float lx, ly, lz;
    float ox = 0.0f, oy = 0.0f, oz = 0.0f;
    if (type == 2) {
        const float* origin = (const float*)(g + 0x30);
        ox = origin[0];
        oy = origin[1];
        oz = origin[2];
        lx = x - ox;
        ly = y - oy;
        lz = z - oz;
    } else if (type == 1) {
        lx = x;
        ly = y;
        lz = z;
    } else {
        return;
    }
    float c[2][3];   // floor = vroundss 9, ceil = vroundss 0xa (compat/math.h has no ceilf)
    c[0][0] = floorf(lx * scale[0]) / scale[0];
    c[0][1] = floorf(ly * scale[1]) / scale[1];
    c[0][2] = floorf(lz * scale[2]) / scale[2];
    c[1][0] = __builtin_ceilf(lx * scale[0]) / scale[0];
    c[1][1] = __builtin_ceilf(ly * scale[1]) / scale[1];
    c[1][2] = __builtin_ceilf(lz * scale[2]) / scale[2];
    if (type == 2) {
        for (int k = 0; k < 3; ++k) {
            c[0][k] += (k == 0) ? ox : (k == 1) ? oy : oz;
            c[1][k] += (k == 0) ? ox : (k == 1) ? oy : oz;
        }
    }
    // Corner order (x hi?, y hi?, z hi?) [V call order].
    static const uint8_t kCorner[8][3] = {
        { 0, 0, 0 }, { 1, 0, 0 }, { 1, 1, 0 }, { 0, 1, 0 },
        { 0, 0, 1 }, { 1, 0, 1 }, { 1, 1, 1 }, { 0, 1, 1 },
    };
    for (int i = 0; i < 8; ++i)
        pOut[i] = (int32_t)sub_0aaf270(pSlot, c[kCorner[i][0]][0], c[kCorner[i][1]][1], c[kCorner[i][2]][2]);
    for (int i = 0; i < 8; ++i) {
        float px = c[kCorner[i][0]][0];
        float py = c[kCorner[i][1]][1];
        float pz = c[kCorner[i][2]][2];
        if (type == 2) {
            px -= ox;
            py -= oy;
            pz -= oz;
        }
        GridDebugPush(px, py, pz, pOut[i]);
    }
    GridDebugPush(lx, ly, lz, 1);
}

// @func 0x00ab0090
// [V] Empty (a single ret, no references).
void sub_0ab0090()
{
}

// @func 0x00ab00a0 sym=_ZL11sub_0ab00a0v
// Startup slot 0x15553c8 clears the active occupancy grid pointer.
static void __attribute__((constructor, used)) sub_0ab00a0()
{
    g_179f608.m_pData = NULL;
    // A compiler-only fence keeps the startup slot as well as the function.
    __atomic_signal_fence(__ATOMIC_RELEASE);
}
