// shared/src/ndlib/anim/anim-commands.cpp (TU 1125, 0xa0aab0..0xa0c0b0, 10 functions).
// Reconstruction by o55-ndanim-5.  Path from the assert strings of ProcessAnimCmdList
// (0xa0b1a0), which pass this file name.
//
// Contents:
//   * sub_0a0ac90: cached build of a joint retarget entry (Unk_RetargetEntry, unk/ndphys.h)
//     between two skeletons.  A local static hash table keyed by the two hierarchy ids,
//     guarded by a local static spin lock, caches the entries.  No direct callers in the image.
//   * the out-of-line Insert of that table (corelib hashtable.h template, 0xa0bee0);
//   * the out-of-line virtuals of Unk_14eb570 (vt_14eb570, unk/anim-layer.h).
//
// Not reconstructed: ProcessAnimCmdList (0xa0b1a0, 3287 bytes, the anim command interpreter).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/memory.h"           // Unk_SpinLock, Unk_SpinLockAcquire / Release
#include "unk/hash.h"             // sub_0c685e0 (FNV-1a)
#include "unk/hashtable.h"        // Unk_HashTable
#include "unk/corelib-memory.h"   // sub_0c81090
#include "unk/ndlib-util.h"       // sub_0c810b0
#include "unk/ndphys.h"           // Unk_ArtSkel, Unk_RsxSkel, Unk_RetargetEntry
#include "unk/bound-frame.h"      // Locator
#include "unk/anim-layer.h"       // sub_09d3f00, Unk_14eb570

// @func 0x00a0aab0 sym=_ZL11sub_0a0aab0PcmPKcz
// @func 0x00a0ab70 sym=_ZL11sub_0a0ab70PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a0aab0, sub_0a0ab70)

// ---------------------------------------------------------------------------
// Retarget entry cache
// ---------------------------------------------------------------------------

// Key: {source hierarchy id, destination hierarchy id}, passed in one register.  [V 0xa0aec7]
struct Unk_RetargetKey
{
    uint32_t m_srcId;   // +0x00
    uint32_t m_dstId;   // +0x04
};

static inline bool operator==(const Unk_RetargetKey& a, const Unk_RetargetKey& b)
{
    return a.m_srcId == b.m_srcId && a.m_dstId == b.m_dstId;
}

// This table hashes the two words separately and xors the results.  [V 0xa0aed2..0xa0aef3,
// 0xa0bf14..0xa0bf32]
template <>
inline uint32_t Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>::Hash(Unk_RetargetKey key) const
{
    uint32_t h = sub_0c685e0(&key.m_srcId, 4, 0x811c9dc5u);
    return sub_0c685e0(&key.m_dstId, 4, 0x811c9dc5u) ^ h;
}

// One retarget record (0x2a bytes; array of 0x400 at Unk_RetargetEntry::m_pTable).
// File-local overlay: read by ApplyJointRetargets (0xa21660, not reconstructed).  [V 0xa0b049..0xa0b0a2]
struct Unk_JointRetargetRec
{
    uint8_t  m_00[0xe];   // +0x00 packed locator (sub_09d3f00)
    uint8_t  m_0e[0xe];   // +0x0e packed locator (sub_09d3f00)
    uint16_t m_22;        // +0x22 half 1.0 (0x3c00)
    uint16_t m_24;        // +0x24 source joint index
    uint16_t m_26;        // +0x26 destination joint index
    uint8_t  m_28;        // +0x28 0
    uint8_t  pad_29;
};

// Local static table (bss 0x172d870, guard 0x172d8b8): its constructor clears buckets,
// dead list, bucket count and the initialized flag.  [V 0xa0ace3..0xa0acf4]
struct Unk_RetargetCache : Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>
{
    Unk_RetargetCache()
    {
        m_buckets = NULL;
        m_pDeadList = NULL;
        m_numBuckets = 0;
        m_initialized = false;
    }
};

// Local static lock (bss 0x172d8c0, guard 0x172d8e0).  [V 0xa0ad24..0xa0ad2b]
struct Unk_RetargetCacheLock : Unk_SpinLock
{
    Unk_RetargetCacheLock()
    {
        __sync_lock_test_and_set(&m_word, (int64_t)0);
        field_10 = 0;
    }
};

// Returns in *ppOut the retarget entry from pSrc to pDst, building and caching it when it does
// not exist yet.  pSrcJointIds holds one joint id per source joint.  No callers in the image.
// @func 0x00a0ac90
void sub_0a0ac90(const Unk_ArtSkel* pSrc, const uint32_t* pSrcJointIds, const Unk_ArtSkel* pDst,
                 Unk_RetargetEntry** ppOut)
{
    static Unk_RetargetCache s_table;
    static Unk_RetargetCacheLock s_lock;

    if (!s_table.m_initialized)
        s_table.Init(0x80, "", 0, "");

    Unk_SpinLockAcquire(&s_lock.m_word);
    Unk_RetargetKey key = { pSrc->m_pRsxSkel->m_hierarchyId, pDst->m_pRsxSkel->m_hierarchyId };
    Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>::Iter it = s_table.Find(key);
    if (it.node != s_table.EndNode()) {
        *ppOut = it.node->value;
        Unk_SpinLockRelease(&s_lock.m_word);
        return;
    }
    Unk_SpinLockRelease(&s_lock.m_word);

    Unk_RetargetEntry* pEntry = (Unk_RetargetEntry*)sub_0c81090(0x28, 0x10);
    memset(pEntry, 0, 0x28);
    const Unk_RsxSkel* pSrcSkel = pSrc->m_pRsxSkel;
    const Unk_RsxSkel* pDstSkel = pDst->m_pRsxSkel;
    const uint32_t numSrc = pSrcSkel->m_numJoints;
    const uint32_t numDst = pDstSkel->m_numJoints;
    pEntry->m_srcId = pSrc->field_50;
    pEntry->m_dstId = pDst->field_50;
    pEntry->field_10 = pSrcSkel->m_hierarchyId;
    pEntry->field_14 = pDstSkel->m_hierarchyId;
    Unk_JointRetargetRec* pRecs = (Unk_JointRetargetRec*)sub_0c810b0(0xa800, 0x10);
    pEntry->m_pTable = pRecs;

    uint32_t count = 0;
    for (uint32_t i = 0; i < numSrc; ++i) {
        const uint32_t jointId = pSrcJointIds[i];
        uint32_t j = 0;
        for (; j < numDst; ++j)
            if (jointId == *(const uint32_t*)(pDst->field_38 + (uint64_t)j * 16))
                break;
        if (j == numDst)
            continue;
        Unk_JointRetargetRec* pRec = &pRecs[count];
        pRec->m_24 = (uint16_t)i;
        pRec->m_26 = (uint16_t)j;
        pRec->m_28 = 0;
        Locator a(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        sub_09d3f00(pRec->m_0e, &a);
        Locator b(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
        sub_09d3f00(pRec->m_00, &b);
        pRec->m_22 = 0x3c00;
        ++count;
    }
    pEntry->field_20 = (uint16_t)count;
    pEntry->field_24 = 1.0f;
    *ppOut = pEntry;

    if (s_table.m_pDeadList) {
        Unk_SpinLockAcquire(&s_lock.m_word);
        Unk_RetargetKey newKey = { pSrc->m_pRsxSkel->m_hierarchyId, pDst->m_pRsxSkel->m_hierarchyId };
        s_table.Insert(newKey, pEntry, 1);
        Unk_SpinLockRelease(&s_lock.m_word);
    }
}

// ---------------------------------------------------------------------------
// Unk_14eb570 (vt_14eb570)
// ---------------------------------------------------------------------------

// @func 0x00a0be80
Locator Unk_14eb570::vf_18() const
{
    return Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x00a0bea0 sym=_ZN11Unk_14eb570D2Ev
// @func 0x00a0beb0 sym=_ZN11Unk_14eb570D0Ev
Unk_14eb570::~Unk_14eb570()
{
}

// @func 0x00a0bec0
void Unk_14eb570::vf_28()
{
}

// @func 0x00a0bed0
void Unk_14eb570::vf_30()
{
}

// Out-of-line Insert of the cache table (instantiated from unk/hashtable.h).
// @func 0x00a0bee0 sym=_ZN13Unk_HashTableI15Unk_RetargetKeyP17Unk_RetargetEntryE6InsertES0_RKS2_i
template Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>::Iter
Unk_HashTable<Unk_RetargetKey, Unk_RetargetEntry*>::Insert(Unk_RetargetKey key,
                                                           Unk_RetargetEntry* const& value, int mode);
