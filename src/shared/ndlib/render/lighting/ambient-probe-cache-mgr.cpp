// shared/src/ndlib/render/lighting/ambient-probe-cache-mgr.cpp (TU 1305, 0xb1e8c0..0xb1f78a,
// 11 functions).  Reconstruction by o55-rnd-3.  Path from the assert strings
// (unique-cpp-path-string).
//
// Ambient probe cache: 0x400 cached ambient cubes (0x10 bytes, 0..0x37f persistent, 0x380..0x3ff
// temporary) with a 1024-bit in-use mask, and a 0x620-slot open-addressing hash table from a
// quantised position key to the cube index (AddIdToHashTable, lookup sub_0b1ec00).
// sub_0b1ee90 ages and compacts the cubes and rebuilds the table; sub_0b1f3f0 finds or
// allocates the cube for a position.  sub_0b1eaa0 / sub_0b1eb40 convert nine SH vectors into
// the ten irradiance-matrix vectors and evaluate them for a direction (constants 0.429043,
// 0.743125, 0.511664, 0.886227, 0.247708 [I: Ramamoorthi-Hanrahan]).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/render.h"
#include "unk/job.h"            // sub_0b1f270
#include "unk/startup.h"        // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/ndlib-util.h"     // sub_0c810b0

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/ambient-probe-cache-mgr.cpp";

static const uint32_t kNumHashSlots = 0x620;
static const uint64_t kAmbientCubeInvalidHash = 1;   // [N assert text; V 0xb1ed90]

// @func 0x00b1e8c0 sym=_ZL11sub_0b1e8c0PcmPKcz
// @func 0x00b1e980 sym=_ZL11sub_0b1e980PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b1e8c0, sub_0b1e980)

// @func 0x00b1eaa0
void sub_0b1eaa0(Unk_Vec4f* pOut, const Unk_Vec4f* pSh)
{
    const __m128 c1 = _mm_set1_ps(0.429042995f);
    const __m128 a  = _mm_mul_ps(c1, UnkR_Load(pSh[8]));
    UnkR_Store(pOut[0], a);
    UnkR_Store(pOut[1], _mm_mul_ps(c1, UnkR_Load(pSh[4])));
    UnkR_Store(pOut[2], _mm_sub_ps(_mm_setzero_ps(), a));
    UnkR_Store(pOut[3], _mm_mul_ps(c1, UnkR_Load(pSh[7])));
    UnkR_Store(pOut[4], _mm_mul_ps(c1, UnkR_Load(pSh[5])));
    UnkR_Store(pOut[5], _mm_mul_ps(UnkR_Load(pSh[6]), _mm_set1_ps(0.743125021f)));
    const __m128 c2 = _mm_set1_ps(0.511663973f);
    UnkR_Store(pOut[6], _mm_mul_ps(c2, UnkR_Load(pSh[3])));
    UnkR_Store(pOut[7], _mm_mul_ps(c2, UnkR_Load(pSh[1])));
    UnkR_Store(pOut[8], _mm_mul_ps(c2, UnkR_Load(pSh[2])));
    UnkR_Store(pOut[9], _mm_sub_ps(_mm_mul_ps(UnkR_Load(pSh[0]), _mm_set1_ps(0.886227012f)),
                                   _mm_mul_ps(UnkR_Load(pSh[6]), _mm_set1_ps(0.247707993f))));
}

// @func 0x00b1eb40
// n^T M n with n = (x, y, z, 1) and M the symmetric matrix of the ten vectors
// (rows c0 c1 c3 c6 / c1 c2 c4 c7 / c3 c4 c5 c8 / c6 c7 c8 c9), per lane.
// UNRESOLVED: the original returns the vector through a hidden pointer (rax = rdi), i.e. its
// return type is not a plain 16-byte struct; written here with an explicit out pointer.
void sub_0b1eb40(Unk_Vec4f* pOut, const Unk_Vec4f* pDir, const Unk_Vec4f* c)
{
    const __m128 d = UnkR_Load(*pDir);
    const __m128 x = _mm_permute_ps(d, 0x00);
    const __m128 y = _mm_permute_ps(d, 0x55);
    const __m128 z = _mm_permute_ps(d, 0xaa);

    const __m128 a = _mm_add_ps(UnkR_Load(c[6]),
                                _mm_add_ps(_mm_add_ps(_mm_mul_ps(x, UnkR_Load(c[0])), _mm_mul_ps(y, UnkR_Load(c[1]))),
                                           _mm_mul_ps(z, UnkR_Load(c[3]))));
    const __m128 b = _mm_add_ps(UnkR_Load(c[7]),
                                _mm_add_ps(_mm_add_ps(_mm_mul_ps(x, UnkR_Load(c[1])), _mm_mul_ps(y, UnkR_Load(c[2]))),
                                           _mm_mul_ps(z, UnkR_Load(c[4]))));
    const __m128 e = _mm_add_ps(UnkR_Load(c[8]),
                                _mm_add_ps(_mm_add_ps(_mm_mul_ps(x, UnkR_Load(c[3])), _mm_mul_ps(y, UnkR_Load(c[4]))),
                                           _mm_mul_ps(z, UnkR_Load(c[5]))));
    const __m128 w = _mm_add_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(x, UnkR_Load(c[6])), _mm_mul_ps(y, UnkR_Load(c[7]))),
                                           _mm_mul_ps(z, UnkR_Load(c[8]))),
                                UnkR_Load(c[9]));
    UnkR_Store(*pOut, _mm_add_ps(w, _mm_add_ps(_mm_add_ps(_mm_mul_ps(x, a), _mm_mul_ps(y, b)), _mm_mul_ps(z, e))));
}

static inline uint32_t AmbientKeyHash(uint64_t key)
{
    return ((uint32_t)(key >> 32) + (uint32_t)key) * 0x38c5;
}

// Linear probing from hash % 0x620 until the key or an invalid slot is found.
static inline uint32_t FindIdInHashTable(const Unk_AmbientProbeCacheMgr* pMgr, uint64_t key)
{
    key &= ~1ull;
    const Unk_AmbientHashSlot* pTable = pMgr->m_pHashTable;
    const uint32_t start = AmbientKeyHash(key) % kNumHashSlots;
    uint32_t index = start;
    for (uint32_t i = 0; i < kNumHashSlots; i++) {
        const uint64_t subHash = pTable[index].m_subHash;
        if (subHash == key || (subHash & 1))
            break;
        index = (start + 1 + i) % kNumHashSlots;
    }
    if (pTable[index].m_subHash == key)
        return pTable[index].m_id;
    return 0xffff;
}

// @func 0x00b1ec00
uint32_t sub_0b1ec00(const Unk_AmbientProbeCacheMgr* pMgr, uint64_t key)
{
    return FindIdInHashTable(pMgr, key);
}

// @func 0x00b1eca0
void AddIdToHashTable(Unk_AmbientProbeCacheMgr* pMgr, uint64_t key, uint16_t id)
{
    const uint32_t start = AmbientKeyHash(key) % kNumHashSlots;
    uint32_t index = start;
    for (uint32_t i = 0; i < kNumHashSlots; i++) {
        if (pMgr->m_pHashTable[index].m_subHash == kAmbientCubeInvalidHash)
            break;
        index = (start + 1 + i) % kNumHashSlots;
    }
    RECON_ASSERT(pMgr->m_pHashTable[index].m_subHash == kAmbientCubeInvalidHash,
                 "m_pHashTable[index].m_subHash == kAmbientCubeInvalidHash", kFile, "AddIdToHashTable", 0x75);
    pMgr->m_pHashTable[index].m_subHash = key;
    pMgr->m_pHashTable[index].m_id      = id;
}

// @func 0x00b1ed80
void sub_0b1ed80(Unk_AmbientProbeCacheMgr* pMgr)
{
    for (uint32_t i = 0; i < kNumHashSlots; i++) {
        pMgr->m_pHashTable[i].m_subHash = kAmbientCubeInvalidHash;
        pMgr->m_pHashTable[i].m_id      = 0xffff;
    }
}

// @func 0x00b1edb0
// Allocation context 0x36; the file / function texts passed to PushAllocator are "".
void sub_0b1edb0(Unk_AmbientProbeCacheMgr* pMgr)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x36;
    PushAllocator(&ctx, "", 0, "");

    Unk_AmbientCube* pCubes = (Unk_AmbientCube*)sub_0c810b0(0x4000, 0x10);
    pMgr->m_cubes = pCubes;
    for (uint64_t i = 0; i < 0x400; i++) {
        pCubes[i].m_0a = 0;
        pCubes[i].m_0b = (i > 0x37f) + 3;
        pMgr->m_used[i >> 6] &= ~(1ull << (i & 63));
    }

    pMgr->m_pHashTable = (Unk_AmbientHashSlot*)sub_0c810b0(0x3d40, 0x10);
    sub_0b1ed80(pMgr);
    PopAllocator();
}

// Next set bit after bit c of the 1024-bit mask, or ~0.
static inline uint64_t FindNextSetBit(const uint64_t* pBits, uint32_t c)
{
    uint64_t       w    = c >> 6;
    const uint64_t bit  = 1ull << (c & 63);
    const uint64_t v    = pBits[w] & ~((bit - 1) | bit);
    uint64_t       low  = v & (0 - v);
    if (low)
        return ((uint64_t)c | 63) - __builtin_clzll(low);
    for (;;) {
        w++;
        if (w > 15)
            return ~0ull;
        low = pBits[w] & (0 - pBits[w]);
        if (low)
            return ((w << 6) | 63) - __builtin_clzll(low);
    }
}

// Next clear bit after bit c of the 1024-bit mask, or ~0.
static inline uint64_t FindNextClearBit(const uint64_t* pBits, uint32_t c)
{
    uint64_t       w    = c >> 6;
    const uint64_t bit  = 1ull << (c & 63);
    const uint64_t v    = pBits[w] | ((bit - 1) | bit);
    uint64_t       low  = ~v & (v + 1);
    if (low)
        return ((uint64_t)c | 63) - __builtin_clzll(low);
    for (;;) {
        w++;
        if (w > 15)
            return ~0ull;
        low = ~pBits[w] & (pBits[w] + 1);
        if (low)
            return ((w << 6) | 63) - __builtin_clzll(low);
    }
}

// @func 0x00b1ee90
// Ages the used cubes (freed once the age reaches 2), moves the used persistent cubes to the
// front of the array, records the first free index (at most 0x400) in m_4090 and rebuilds the
// hash table from the cubes below 0x380.
void sub_0b1ee90(Unk_AmbientProbeCacheMgr* pMgr)
{
    for (uint64_t i = 0; i < 0x400; i++) {
        const uint64_t bit  = 1ull << (i & 63);
        const uint64_t word = pMgr->m_used[i >> 6];
        if (word & bit) {
            Unk_AmbientCube* pCube = &pMgr->m_cubes[i];
            if (pCube->m_0a >= 2)
                pMgr->m_used[i >> 6] = word & ~bit;
            else
                pCube->m_0a++;
        }
    }

    uint32_t freeIdx = (uint32_t)sub_0b1f270(pMgr->m_used);
    uint32_t usedIdx = (uint32_t)FindNextSetBit(pMgr->m_used, freeIdx);
    while (usedIdx < 0x380) {
        Unk_AmbientCube tmp      = pMgr->m_cubes[usedIdx];
        pMgr->m_cubes[usedIdx]   = pMgr->m_cubes[freeIdx];
        pMgr->m_cubes[freeIdx]   = tmp;
        pMgr->m_used[freeIdx >> 6] |= 1ull << (freeIdx & 63);
        pMgr->m_used[usedIdx >> 6] &= ~(1ull << (usedIdx & 63));
        freeIdx = (uint32_t)FindNextClearBit(pMgr->m_used, freeIdx);
        usedIdx = (uint32_t)FindNextSetBit(pMgr->m_used, freeIdx);
    }
    pMgr->m_4090 = freeIdx <= 0x400 ? freeIdx : 0x400;

    sub_0b1ed80(pMgr);
    for (uint64_t i = 0; i < 0x380; i++) {
        if (pMgr->m_used[i >> 6] & (1ull << (i & 63)))
            AddIdToHashTable(pMgr, pMgr->m_cubes[i].m_key & ~1ull, (uint16_t)i);
    }
}

// @func 0x00b1f270
// First clear bit of a 1024-bit mask, or ~0 (also used by the job system: 0xc6a910, 0xc87b00).
uint64_t sub_0b1f270(const uint64_t* pBits)
{
    for (uint64_t w = 0; w < 16; w++) {
        const uint64_t low = ~pBits[w] & (pBits[w] + 1);
        if (low)
            return ((w << 6) | 63) - __builtin_clzll(low);
    }
    return ~0ull;
}

// @func 0x00b1f3f0
// Key: position (+10000) * 100 truncated to 21 bits per axis (x bits 0-20, y 21-41, z 42-62),
// bit 63 set when w > 1.5.  alloc: take a temporary cube (first free above 0x380, else the next
// persistent one); otherwise return true with the cached cube when the key is in the table,
// else take the next persistent cube and add it to the table.  *ppOut is NULL when no cube is
// left.
bool sub_0b1f3f0(Unk_AmbientProbeCacheMgr* pMgr, void* pUnused, const Unk_Vec4f* pPos,
                 Unk_AmbientCube** ppOut, bool alloc)
{
    const __m128 pos  = UnkR_Load(*pPos);
    const __m128 q    = _mm_mul_ps(_mm_add_ps(pos, _mm_set1_ps(10000.0f)), _mm_set1_ps(100.0f));
    const bool   flag = _mm_movemask_ps(_mm_cmplt_ps(_mm_set1_ps(1.5f), _mm_permute_ps(pos, 0xff))) == 0xf;
    const uint64_t x  = (uint64_t)_mm_cvtss_f32(q);
    const uint64_t y  = (uint64_t)_mm_cvtss_f32(_mm_movehdup_ps(q));
    const uint64_t z  = (uint64_t)_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(q), 1)));
    const uint64_t key = ((uint64_t)flag << 63) | (x & 0x1fffff) | ((y & 0x1fffff) << 21) | ((z & 0x1fffff) << 42);

    if (alloc) {
        uint32_t index = (uint32_t)FindNextClearBit(pMgr->m_used, 0x380);
        if (index >= 0x400) {
            index = pMgr->m_4090;
            if (index > 0x37f) {
                *ppOut = NULL;
                return false;
            }
            pMgr->m_4090 = index + 1;
        }
        pMgr->m_used[index >> 6] |= 1ull << (index & 63);
        Unk_AmbientCube* pCube = &pMgr->m_cubes[index];
        *ppOut = pCube;
        pCube->m_key = key;
        return false;
    }

    const uint32_t id = FindIdInHashTable(pMgr, key);
    if (id <= 0x37f) {
        Unk_AmbientCube* pCube = &pMgr->m_cubes[id];
        if (pCube) {
            *ppOut = pCube;
            return true;
        }
    }

    const uint32_t index = pMgr->m_4090;
    if (index >= 0x380) {
        *ppOut = NULL;
        return false;
    }
    pMgr->m_used[index >> 6] |= 1ull << (index & 63);
    Unk_AmbientCube* pCube = &pMgr->m_cubes[index];
    *ppOut = pCube;
    pCube->m_key = key;
    // Original behaviour kept: the key added to the table is the low 16 bits of the x term with
    // bit 0 cleared (and r14d, 0xfffe at 0xb1f674), not the full key that the look-up above
    // and the rebuild in sub_0b1ee90 use.
    AddIdToHashTable(pMgr, (uint16_t)(x & 0xfffe), (uint16_t)pMgr->m_4090);
    pMgr->m_4090++;
    return false;
}
