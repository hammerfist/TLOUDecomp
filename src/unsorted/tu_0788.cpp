// tu_0788.cpp
//
// TU 788 (no source path in the image), 11 functions, 0x007b1070 .. 0x007b1f26.
//
// What it is: a cache of sampled animation-channel curves.  For each key (an owner id)
// an entry lists up to 64 items; each item belongs to a curve description (0x48 bytes:
// animation id at +0, phase range at +0x0c / +0x10) and holds up to 128 half-float
// samples of the horizontal (x/z) length of channel 0xeb87513f read through
// ReadCachedChannel [N, DB name] over that range.  sub_07b1570 inverts a curve: it
// returns the phase at which the sampled value is closest to a requested value.
// Items come from a 256-slot pool with a 4 x 64-bit occupancy mask.  The cache is
// created by GameInitInternal (0xc880) and used by TU 812 (0x7cf4b0 ..), 0x18b320,
// 0x1a0a70.  All type and member names are placeholders; roles [I].
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <float.h>
#include <immintrin.h>

#include "unk/process.h"
#include "unk/bound-frame.h"   // Locator
#include "unk/simd-vec.h"

void* operator new[](size_t size);

// Generation stamp: equal to the two global counters g_1724d04 / g_1721c04 while valid
// (TU 1072, outside the batch).
struct Unk_CacheStamp
{
    U32 m_a;
    U32 m_b;
    Unk_CacheStamp();                  // 0x9baf60 clears both
};
bool sub_09baf70(const Unk_CacheStamp* p);   // still current
void sub_09baf90(Unk_CacheStamp* p);         // take the current generation

extern U8 g_1721c50[];   // animation channel cache (TU 1090)
bool  sub_09d4a00(void* pCache, void* pAnim, StringId32 channel, float start, float end);   // channel available over the range [I]
void  ReadCachedChannel(void* pCache, U32 a2, void* pAnim, StringId32 channel, Locator* pOut, float phase);
void* sub_09f99e0(void* pAnimTable, U32 animId);   // animation by id

// Curve description (0x48 bytes; only the members read here).
struct Unk_CurveDesc
{
    U32   m_animId;    // +0x00
    U8    pad_04[8];
    float m_start;     // +0x0c phase range
    float m_end;       // +0x10
    U8    pad_14[0x48 - 0x14];
};
struct Unk_CurveDescArray
{
    const Unk_CurveDesc* m_data;   // +0x00
    U32                  m_count;  // +0x08
};

struct Unk_CurveItem   // 0x120 bytes
{
    U32                  m_owner;         // +0x000 key of the entry that added it
    U32                  pad_04;
    const Unk_CurveDesc* m_pDesc;         // +0x008
    void*                m_pAnim;         // +0x010 animation found for m_pDesc->m_animId
    U32                  m_numSamples;    // +0x018
    I16                  m_samples[128];  // +0x01c IEEE half floats
    U8                   pad_11c[4];
};

struct Unk_CurveEntry   // 0x218 bytes
{
    Unk_CacheStamp m_stamp;          // +0x000
    U32            m_key;            // +0x008
    U32            pad_0c;
    Unk_CurveItem* m_items[64];      // +0x010
    U32            m_numItems;       // +0x210
    U32            pad_214;

    Unk_CurveEntry() : m_key(0) { memset(m_items, 0, 0x204); }
};

class Unk_CurveCache
{
public:
    bool           sub_07b1070(U32 numEntries, U32 numItems);
    U32            sub_07b1140(U32 key, const Unk_CurveDescArray* pDescs, U32 owner);
    Unk_CurveEntry* sub_07b13d0(U32 key);
    Unk_CurveItem* sub_07b14d0();
    float          sub_07b1570(U32 key, void* pAnimTable, const Unk_CurveDesc* pDesc, float value);
    Unk_CurveEntry* sub_07b1840(U32 key);
    void           sub_07b1890(Unk_CurveEntry* pEntry, void* pAnimTable);
    void           sub_07b18f0(U32 owner, I64 delta, uintptr_t lo, uintptr_t hi);
    void           sub_07b19f0(U32 owner);
    void*          sub_07b1bd0(U32 key, void* pAnimTable, const Unk_CurveDesc* pDesc);
    void           sub_07b1cf0(Unk_CurveItem* pItem, void* pAnimTable);

    Unk_CurveEntry* m_entries;      // +0x00
    U32            m_numEntries;    // +0x08
    U32            m_maxEntries;    // +0x0c
    Unk_CurveItem* m_pool;          // +0x10 numItems items (the mask limits use to 256)
    U64            m_used[4];       // +0x18 occupancy bits of the pool
};

// ---- inlined helpers (bit array of 256 bits) [I] ----
static inline I64 Unk_FirstClear(const U64* w)
{
    for (I64 k = 0; k < 4; k++) {
        const U64 b = ~w[k] & (w[k] + 1);
        if (b)
            return (k * 64 + 63) - (I64)__builtin_clzll(b);
    }
    return -1;
}
static inline U64 Unk_FirstSet(const U64* w)
{
    for (U64 k = 0; k < 4; k++) {
        if (w[k])
            return (k * 64 + 63) - (U64)__builtin_clzll(w[k] & (0 - w[k]));
    }
    return 0x100;
}
static inline U64 Unk_NextSet(const U64* w, U64 i)
{
    U64 k = i >> 6;
    const U64 bit = 1ull << (i & 63);
    U64 x = w[k] & ~((bit - 1) | bit);
    while (!(x & (0 - x))) {
        if (++k > 3)
            return 0x100;
        x = w[k];
    }
    return ((k << 6) | 63) - (U64)__builtin_clzll(x & (0 - x));
}
static inline Unk_CurveItem* Unk_AllocItem(Unk_CurveCache* c)
{
    if (!c->m_pool)
        return NULL;
    const I64 i = Unk_FirstClear(c->m_used);
    if (i == -1)
        return NULL;
    c->m_used[(U64)i >> 6] |= 1ull << (i & 63);
    return &c->m_pool[i];
}
static inline float Unk_HalfToFloat(I16 h16)
{
    const U32 h = (U32)(I32)h16;
    const U32 em = h & 0x7fff;
    const U32 mag = em ? (em << 13) + 0x38000000u : 0;
    const U32 inf = em > 0x7bff ? 0x7f800000u : 0;
    const U32 u = ((h << 16) & 0x80000000u) | inf | mag;
    float f;
    memcpy(&f, &u, 4);
    return f;
}
static inline I16 Unk_FloatToHalf(float v)
{
    U32 x;
    memcpy(&x, &v, 4);
    const U32 e = (x >> 23) & 0xff;
    const U32 sign = (x >> 16) & 0x8000;
    U32 h = (e > 0x70) ? (((x << 3) & 0xffff0000u) + 0x40000000u) >> 16 : 0;
    if (e > 0x8e)
        h = 0x7c00;
    return (I16)(h | sign);
}
static inline Unk_CurveEntry* Unk_FindEntry(Unk_CurveCache* c, U32 key)
{
    if (!c->m_entries)
        return NULL;
    for (U32 i = 0; i < c->m_numEntries; i++)
        if (c->m_entries[i].m_key == key)
            return &c->m_entries[i];
    return NULL;
}
static inline Unk_CurveEntry* Unk_FindOrAddEntry(Unk_CurveCache* c, U32 key)
{
    for (U32 i = 0; i < c->m_numEntries; i++)
        if (c->m_entries[i].m_key == key)
            return &c->m_entries[i];
    if (c->m_numEntries >= c->m_maxEntries)
        return NULL;
    Unk_CurveEntry* e = &c->m_entries[c->m_numEntries];
    *e = Unk_CurveEntry();
    e->m_key = key;
    c->m_numEntries++;
    return e;
}
static inline void Unk_Refresh(Unk_CurveCache* c, Unk_CurveEntry* e, void* pAnimTable)
{
    sub_09baf90(&e->m_stamp);
    for (U32 i = 0; i < e->m_numItems; i++)
        if (e->m_items[i])
            c->sub_07b1cf0(e->m_items[i], pAnimTable);
}

// @func 0x007b1070
// Allocate numEntries entries and numItems pool items; false when numItems is 0.
bool Unk_CurveCache::sub_07b1070(U32 numEntries, U32 numItems)
{
    if (numItems == 0)
        return false;
    m_entries = new Unk_CurveEntry[numEntries];
    m_pool = (Unk_CurveItem*)operator new[](numItems * sizeof(Unk_CurveItem));
    m_numEntries = 0;
    m_maxEntries = numEntries;
    m_used[0] = m_used[1] = m_used[2] = m_used[3] = 0;
    return true;
}

// @func 0x007b1140
// Add one item per description of pDescs (at most 64 per entry) to the entry of key,
// creating the entry when needed.  Returns the number added.
U32 Unk_CurveCache::sub_07b1140(U32 key, const Unk_CurveDescArray* pDescs, U32 owner)
{
    if (!pDescs || !m_entries)
        return 0;
    Unk_CurveEntry* e = Unk_FindOrAddEntry(this, key);
    if (!e)
        return 0;
    I32 n = 64 - (I32)e->m_numItems;
    if ((I32)pDescs->m_count <= n)
        n = (I32)pDescs->m_count;
    U32 added = 0;
    for (U32 i = 0; i < (U32)n; i++) {
        const Unk_CurveDesc* d = &pDescs->m_data[i];
        bool dup = false;
        for (U32 j = 0; j < e->m_numItems; j++) {
            // UNRESOLVED: original bug kept: tests m_items[i] (the description index),
            // not m_items[j].
            Unk_CurveItem* it = e->m_items[i];
            if (it && it->m_pDesc && it->m_pDesc == d) {
                dup = true;
                break;
            }
        }
        if (dup)
            continue;
        Unk_CurveItem* it = Unk_AllocItem(this);
        if (!it)
            continue;
        it->m_owner = owner;
        it->m_pDesc = d;
        e->m_items[(I32)(e->m_numItems + added)] = it;
        added++;
    }
    e->m_numItems += added;
    return added;
}

// @func 0x007b13d0
Unk_CurveEntry* Unk_CurveCache::sub_07b13d0(U32 key)
{
    if (!m_entries)
        return NULL;
    return Unk_FindOrAddEntry(this, key);
}

// @func 0x007b14d0
Unk_CurveItem* Unk_CurveCache::sub_07b14d0()
{
    if (!m_pool)
        return NULL;
    // Q14: scan the inverted words with a leading-zero count and retain the invalid-slot check.
    I64 i = -1;
    for (I64 k = 0; k < 4; ++k) {
        const U64 x = ~m_used[k];
        const U64 b = x & (0 - x);
        if (b) {
            i = (k * 64 + 63) - (I64)_lzcnt_u64(b);
            break;
        }
    }
    if (i == -1)
        return NULL;
    m_used[(U64)i >> 6] |= 1ull << (i & 63);
    return &m_pool[i];
}

// @func 0x007b1570
// Phase of pDesc's curve at which the sampled value is closest to `value`
// (piecewise-linear search; -1.0 when the curve is not cached).
float Unk_CurveCache::sub_07b1570(U32 key, void* pAnimTable, const Unk_CurveDesc* pDesc, float value)
{
    Unk_CurveEntry* e = Unk_FindEntry(this, key);
    if (!e)
        return -1.0f;
    if (!sub_09baf70(&e->m_stamp))
        Unk_Refresh(this, e, pAnimTable);
    Unk_CurveItem* it = NULL;
    for (U32 i = 0; i < e->m_numItems; i++) {
        Unk_CurveItem* p = e->m_items[i];
        if (p && p->m_pDesc && p->m_pDesc == pDesc) {
            it = p;
            break;
        }
    }
    if (!it)
        return -1.0f;
    const float start = pDesc->m_start;
    const U32 n = it->m_numSamples;
    if (n < 2)
        return start;
    const float end = pDesc->m_end;
    const float step = 1.0f / (float)(n - 1);
    float h0 = Unk_HalfToFloat(it->m_samples[0]);
    float best = FLT_MAX;
    float prev = start;
    float result = start;
    for (U32 i = 0; i < n - 1; i++) {
        const float h1 = Unk_HalfToFloat(it->m_samples[i + 1]);
        const float t = step * (float)(i + 1);
        const float phase = (1.0f - t) * start + t * end;
        const float lo = h0 < h1 ? h0 : h1;
        const float hi = h0 > h1 ? h0 : h1;
        float c = lo <= value ? value : lo;
        if (value > hi)
            c = hi;
        const float d = __builtin_fabsf(c - value);
        if (best >= d) {
            best = d;
            float f = (c - h0) / (h1 - h0);
            f = f > 0.0f ? f : 0.0f;
            f = f < 1.0f ? f : 1.0f;
            result = phase * f + prev * (1.0f - f);
        }
        prev = phase;
        h0 = h1;
    }
    return result;
}

// @func 0x007b1840
Unk_CurveEntry* Unk_CurveCache::sub_07b1840(U32 key)
{
    return Unk_FindEntry(this, key);
}

// @func 0x007b1890
void Unk_CurveCache::sub_07b1890(Unk_CurveEntry* pEntry, void* pAnimTable)
{
    if (pEntry)
        Unk_Refresh(this, pEntry, pAnimTable);
}

// @func 0x007b18f0
// Relocate the description pointers of owner's items inside [lo, hi) by delta.
void Unk_CurveCache::sub_07b18f0(U32 owner, I64 delta, uintptr_t lo, uintptr_t hi)
{
    for (U64 i = Unk_FirstSet(m_used); i < 0x100; i = Unk_NextSet(m_used, i)) {
        Unk_CurveItem* it = &m_pool[i];
        if (it->m_owner == owner) {
            const uintptr_t p = (uintptr_t)it->m_pDesc;
            if (p < hi && p >= lo && p)
                it->m_pDesc = (const Unk_CurveDesc*)(p + delta);
        }
    }
}

// @func 0x007b19f0
// Free every item of owner: remove it from all entries (swap with the last), clear it
// and release its pool slot.
void Unk_CurveCache::sub_07b19f0(U32 owner)
{
    for (U64 i = Unk_FirstSet(m_used); i < 0x100; i = Unk_NextSet(m_used, i)) {
        Unk_CurveItem* it = &m_pool[i];
        if (it->m_owner != owner)
            continue;
        for (U64 k = 0; k < m_numEntries; k++) {
            Unk_CurveEntry* e = &m_entries[k];
            for (I32 j = (I32)e->m_numItems - 1; j >= 0; j--) {
                if (e->m_items[j] == it) {
                    e->m_items[j] = e->m_items[e->m_numItems - 1];
                    e->m_numItems--;
                }
            }
        }
        memset(it, 0, sizeof(*it));
        m_used[i >> 6] &= ~(1ull << (i & 63));
    }
}

// @func 0x007b1bd0
// Animation of pDesc's item in the entry of key (refreshing the entry when stale).
void* Unk_CurveCache::sub_07b1bd0(U32 key, void* pAnimTable, const Unk_CurveDesc* pDesc)
{
    Unk_CurveEntry* e = Unk_FindEntry(this, key);
    if (!e)
        return NULL;
    if (!sub_09baf70(&e->m_stamp))
        Unk_Refresh(this, e, pAnimTable);
    for (U32 i = 0; i < e->m_numItems; i++) {
        Unk_CurveItem* p = e->m_items[i];
        if (p && p->m_pDesc && p->m_pDesc == pDesc)
            return p->m_pAnim;
    }
    return NULL;
}

// @func 0x007b1cf0
// Sample the item's curve: up to 128 samples over [start, end], one per
// 1/anim+0x28 (rounded), each the x/z length of channel 0xeb87513f, stored as halves.
void Unk_CurveCache::sub_07b1cf0(Unk_CurveItem* pItem, void* pAnimTable)
{
    const Unk_CurveDesc* d = pItem->m_pDesc;
    if (!d)
        return;
    U8* anim = (U8*)sub_09f99e0(pAnimTable, d->m_animId);
    pItem->m_pAnim = anim;
    pItem->m_numSamples = 0;
    if (!anim)
        return;
    if (!sub_09d4a00(g_1721c50, anim, 0xeb87513f, d->m_start, d->m_end))
        return;
    const U32 a40 = *(U32*)(anim + 0x40);
    U32 n = (U32)(I64)((d->m_end - d->m_start) * *(const float*)(*(U8**)(anim + 0x28) + 0x28) + 0.5f) + 1;
    n = n <= 0x80 ? n : 0x80;
    float step;
    if (n >= 2)
        step = 1.0f / (float)(n - 1);
    else
        step = 0.0f;
    for (U64 i = 0; i < n; i++) {
        const float t = (float)(U32)i * step;
        const float phase = (1.0f - t) * d->m_start + t * d->m_end;
        Locator loc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        ReadCachedChannel(g_1721c50, a40, anim, 0xeb87513f, &loc, phase);
        const __m128 sq = _mm_mul_ps(loc.m_pos.m, loc.m_pos.m);
        const __m128 len = UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
        pItem->m_samples[i] = Unk_FloatToHalf(_mm_cvtss_f32(len));
    }
    pItem->m_numSamples = n;
}
