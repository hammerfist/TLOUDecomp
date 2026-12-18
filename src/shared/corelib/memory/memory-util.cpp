// memory-util.cpp
//
// TU 1502, 6 functions, 0x00c76d00 .. 0x00c77775.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-util.cpp'
// (assertions in ScanAlignedMemoryForBadSignature).
//
// Contents: a 128-byte-block pattern fill, a signature scan, a memory test
// over 16-byte units and helpers that walk the memory areas of memory-ps4.cpp.
// Names from assert strings: ScanAlignedMemoryForBadSignature, AlignPointer,
// AlignSize, kAlign16, kAlign128, pMem, inBlockSize.
#include <x86intrin.h>

#include "unk/corelib-memory.h"
#include "unk/memory.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-util.cpp";

// @func 0x00c76d00
// INFERRED role: fill memory with a repeated 64-bit pattern.  Bytes up to the
// next 128-byte boundary are written one at a time (pattern bytes in memory
// order), then whole 128-byte blocks.  NOTE (faithful): a tail of less than
// 128 bytes after the last whole block is NOT written.
void sub_0c76d00(void* pMem, uint64_t pattern, uint64_t size)
{
    uint8_t* p = (uint8_t*)pMem;
    const uint64_t misalign = (uintptr_t)p & 0x7f;
    if (misalign != 0) {
        uint64_t n = 0x80 - misalign;
        if (n > size)
            n = size;
        const uint8_t* pat = (const uint8_t*)&pattern;   // spilled to [rsp-8]
        uint32_t j = 0;
        for (uint64_t i = 0; i < n; ++i) {
            p[i] = pat[j];
            j = (j + 1) & 7;
        }
        p += n;
        size -= n;
    }
    for (uint64_t blocks = size >> 7; blocks != 0; --blocks) {
        uint64_t* q = (uint64_t*)p;
        for (int k = 0; k < 16; ++k)
            q[k] = pattern;                          // four 32-byte vmovupd
        p += 0x80;
    }
}

// Last bad block found by ScanAlignedMemoryForBadSignature; written rip-relative [V 0xc76f17].
static void* g_1aa4e50;

// @func 0x00c76d90
// Name evidence: assert function string 'ScanAlignedMemoryForBadSignature'
// (lines 0x54, 0x55).  Returns the first 128-byte block containing a qword
// other than signature:signature (also stored in g_1aa4e50), or NULL.
void* ScanAlignedMemoryForBadSignature(void* pMem, uint32_t inBlockSize, uint32_t signature)
{
    if (!((void*)(((uintptr_t)pMem + 15) & ~(uintptr_t)15) == pMem))
        RECON_ASSERT_FAIL("AlignPointer( pMem, kAlign16 ) == pMem", s_file, "ScanAlignedMemoryForBadSignature", "", 0x54);
    if (!((((uint64_t)inBlockSize + 0x7f) & ~(uint64_t)0x7f) == inBlockSize))
        RECON_ASSERT_FAIL("AlignSize( inBlockSize, kAlign128 ) == inBlockSize", s_file,
                          "ScanAlignedMemoryForBadSignature", "", 0x55);

    const uint64_t sig = ((uint64_t)signature << 32) | signature;
    const uint64_t* p = (const uint64_t*)pMem;
    for (uint64_t blocks = ((uint64_t)inBlockSize + 0x7f) >> 7; blocks != 0; --blocks) {
        __builtin_prefetch((const uint8_t*)p + 0x80);
        uint64_t diff = 0;
        for (int k = 0; k < 16; ++k)
            diff |= p[k] ^ sig;
        if (diff != 0) {
            g_1aa4e50 = (void*)p;
            return (void*)p;
        }
        p += 16;
    }
    return NULL;
}

// Inlined loop: queries every per-MB physical page id of an area.  The results
// are discarded (INFERRED: logging compiled out).
static inline void TouchPageIds(Unk_MemoryArea_8018* area)
{
    const uint32_t sizeMB = sub_0c7bfc0(area);
    sub_0c7ba60(area);                               // result unused
    for (uint32_t i = 0; i != sizeMB; ++i)
        GetPhysicalPageId(area, i);
}

// @func 0x00c76f30
// Out-of-line copy of the loop above.  No callers.
void sub_0c76f30(Unk_MemoryArea_8018* area)
{
    TouchPageIds(area);
}

// @func 0x00c76f80
// INFERRED role: is p inside one of the areas sub_0c7d230..sub_0c7d260 or the
// active range of the memory linearizer?  NULL counts as inside.
bool sub_0c76f80(const void* p)
{
    if (p == NULL)
        return true;

    Unk_MemoryArea_8018* a0 = sub_0c7d230();
    Unk_MemoryArea_8018* a1 = sub_0c7d240();
    Unk_MemoryArea_8018* a2 = sub_0c7d250();
    Unk_MemoryArea_8018* a3 = sub_0c7d260();
    Unk_MemoryLinearizer* lin = sub_0c7d280();

    const uint8_t* s0 = sub_0c7ba60(a0);
    const uint8_t* s1 = sub_0c7ba60(a1);
    const uint8_t* s2 = sub_0c7ba60(a2);
    const uint8_t* s3 = sub_0c7ba60(a3);
    const uint64_t n0 = sub_0c7bfc0(a0);
    const uint64_t n1 = sub_0c7bfc0(a1);
    const uint64_t n2 = sub_0c7bfc0(a2);
    const uint64_t n3 = sub_0c7bfc0(a3);

    const uint8_t* q = (const uint8_t*)p;
    if (s0 <= q && q < s0 + (n0 << 20))
        return true;
    if (s1 <= q && q < s1 + (n1 << 20))
        return true;
    if (s2 <= q && q < s2 + (n2 << 20))
        return true;
    if (s3 <= q && q < s3 + (n3 << 20))
        return true;

    if (lin->field_30 == 0)
        return false;
    if (sub_0c80b30(lin) > q)
        return false;
    return q < sub_0c80b30(lin) + sub_0c80b40(lin);
}

// @func 0x00c770d0
// INFERRED role: walk the page ids of areas sub_0c7d230, sub_0c7d240,
// sub_0c7d260 and sub_0c7d270 (not sub_0c7d250).  Called when the memory
// test below fails.
void sub_0c770d0(void)
{
    TouchPageIds(sub_0c7d230());
    TouchPageIds(sub_0c7d240());
    TouchPageIds(sub_0c7d260());
    TouchPageIds(sub_0c7d270());
}

static inline void ReadTsc(void)
{
    (void)__rdtsc();                                 // timing only; values discarded
}

static inline __m128i MakePattern(int32_t v)
{
    return _mm_set1_epi32(v);
}

static inline void WritePattern(__m128i* p, uint64_t count, __m128i v)
{
    for (uint32_t i = 0; i < count; i += 8) {        // unrolled by 8 in the source (32-bit index)
        p[i + 0] = v; p[i + 1] = v; p[i + 2] = v; p[i + 3] = v;
        p[i + 4] = v; p[i + 5] = v; p[i + 6] = v; p[i + 7] = v;
    }
}

static inline bool Matches(const __m128i* p, __m128i v)
{
    return _mm_movemask_ps(_mm_castsi128_ps(_mm_cmpeq_epi32(v, *p))) == 0xf;
}

static inline bool CheckPattern(const __m128i* p, uint64_t count, __m128i v)
{
    bool ok = true;
    for (uint32_t i = 0; i < count; i += 8) {
        _mm_prefetch((const char*)&p[i] + 0x280, _MM_HINT_T0);
        ok = Matches(&p[i + 0], v) & Matches(&p[i + 1], v) & Matches(&p[i + 2], v) & Matches(&p[i + 3], v)
           & Matches(&p[i + 4], v) & Matches(&p[i + 5], v) & Matches(&p[i + 6], v) & Matches(&p[i + 7], v)
           & ok;
    }
    return ok;
}

// @func 0x00c771e0
// INFERRED role: memory test over `count` 16-byte units (processed in groups
// of 8): write/verify zeros, all ones, zeros again.  On a mismatch
// sub_0c770d0() is called and false returned.  Four guarded static patterns
// exist (0, ~0, 0xdeadbeef, 0x3eebcdf1); the last two are initialised but
// never used.  Each write/verify is bracketed by rdtsc reads whose values are
// discarded.
// UNRESOLVED: with count == 0 the original executes 12 rdtsc, this source 14
// (timing only, no other observable difference).
bool sub_0c771e0(void* pMem, uint64_t count)
{
    static const __m128i s_zero  = MakePattern(0);                 // g_1aa4e60
    static const __m128i s_ones  = MakePattern(-1);                // g_1aa4e80
    static const __m128i s_dead  = MakePattern((int32_t)0xdeadbeef);   // g_1aa4ea0, unused
    static const __m128i s_other = MakePattern(0x3eebcdf1);        // g_1aa4ec0, unused
    (void)s_dead;
    (void)s_other;

    __m128i* p = (__m128i*)pMem;

    ReadTsc(); ReadTsc();
    WritePattern(p, count, s_zero);
    ReadTsc(); ReadTsc();
    bool ok = CheckPattern(p, count, s_zero);
    ReadTsc();
    if (!ok) {
        sub_0c770d0();
        return false;
    }

    ReadTsc();
    WritePattern(p, count, s_ones);
    ReadTsc(); ReadTsc();
    ok = CheckPattern(p, count, s_ones);
    ReadTsc();
    if (!ok) {
        sub_0c770d0();
        return false;
    }

    ReadTsc();
    WritePattern(p, count, s_zero);
    ReadTsc(); ReadTsc();
    ok = CheckPattern(p, count, s_zero);
    ReadTsc(); ReadTsc();
    return ok;
}
