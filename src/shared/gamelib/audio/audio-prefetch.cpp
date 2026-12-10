// audio-prefetch.cpp
//
// TU 721 (0x6fb9e0..0x6fc4e5, 6 functions).  Reconstruction by o55-caudio-4.
// Original path (assert file string, 0x6fbb67):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/audio-prefetch.cpp
//
// The state-script audio prefetch list (ss-manager.cpp owns the one instance g_163f640 and reads
// "ss-audio-precache.txt" into it under a temporary heap).  'Load' (assert function name) builds
// "<root>/<file>" for the two data roots of the game interface (+0x1598, +0x1998), stats both,
// picks one by the root mode at +0x2e38, reads the file into scoped temp memory and parses lines
//   <region>:<id>,<id>,...        (an id prefixed with '@' also sets its bit in m_pBits)
// The ids of all regions go into one array sized from the free space of the current heap
// ('ValidateCapacity': 4 bytes per id plus one bit); each region becomes a hash-table entry
// {first id, count}.  The table template is unk/hashtable.h; its Init and Insert are emitted out of
// line here.  Types and declarations: unk/sfx-process.h.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"        // RECON_ASSERT
#include "unk/hashtable.h"     // Unk_HashTable
#include "unk/startup.h"       // g_1524a70
#include "unk/ndlib-io.h"      // Unk_FileSystem, Unk_FileStat, sub_037d320
#include "unk/ndlib-util.h"    // sub_0c810b0, sub_0bedc00
#include "unk/corelib-memory.h"   // sub_0c7d340
#include "unk/memory.h"        // HeapArena
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/script.h"        // StringToStringId
#include "unk/sfx-process.h"   // Unk_SsAudioPrefetch, Unk_SsAudioRegion
#include "../../corelib/memory/allocator-heap.h"   // AllocatorHeap

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/audio-prefetch.cpp";

static const char kEndOfLine = '\n';   // name from the assert text at 0x6fbf54 [N]

typedef Unk_HashTable<U32, Unk_SsAudioRegion> Unk_SsAudioPrefetchTable;

// Game interface bytes (g_1524a70.field_00) used here [V 0x6fbad6, 0x6fbaf2, 0x6fbb25].
static inline const char* Unk_PrefetchRootA() { return (const char*)g_1524a70.field_00 + 0x1598; }
static inline const char* Unk_PrefetchRootB() { return (const char*)g_1524a70.field_00 + 0x1998; }
static inline U32 Unk_PrefetchRootMode() { return *(const U32*)((const char*)g_1524a70.field_00 + 0x2e38); }

// INFERRED helpers for the inlined text scans.
static inline char* Unk_FindEndOfLine(char* s)
{
    char* e = strchr(s, kEndOfLine);
    if (e == NULL)
        e = s + strlen(s);
    return e;
}
static inline char* Unk_NextLine(char* s)
{
    char* e = Unk_FindEndOfLine(s);
    if (*e == kEndOfLine)
        ++e;
    return e;
}
static inline char* Unk_FindSeparator(char* s, char sep)
{
    while (*s != '\0' && *s != sep && *s != kEndOfLine)
        ++s;
    return s;
}

// 'ValidateCapacity' [N assert function name, line 0x54], inlined into Load.
static inline void ValidateCapacity(U64 capAligned, U64 baAligned, U64 freeBytes)
{
    RECON_ASSERT(capAligned + baAligned <= freeBytes, "capAligned + baAligned <= freeBytes", s_file,
                 "ValidateCapacity", 0x54);
}

// @func 0x006fb9e0
// INFERRED: reset the id array (pointer and count).
void sub_06fb9e0(Unk_SsAudioPrefetch* p)
{
    p->m_numIds = 0;
    p->m_pIds = NULL;
}

// @func 0x006fb9f0
// 'Load' [N assert function name].  False when the heap has fewer than 0x30 free bytes or the
// file does not open.  The chosen path is copied to errOut (0x400 bytes) for the caller's message.
bool sub_06fb9f0(Unk_SsAudioPrefetch* p, const char* file, int maxEntries, char* errOut)
{
    p->m_table.Init(maxEntries, "", 0, "");

    HeapArena* arena = ((AllocatorHeap*)sub_0c7d340())->sub_0c7ebb0();
    // inlined HeapArena::GetFreeSize ('.\corelib/memory/heaparena.h')
    RECON_ASSERT(arena->field_08 >= arena->m_pTop, "GetStackCurrent() >= GetHeapCurrent()",
                 ".\\corelib/memory/heaparena.h", "GetFreeSize", 0xbd);
    const U64 freeBytes = (U32)(arena->field_08 - arena->m_pTop);
    if (freeBytes < 0x30)
        return false;

    p->m_numIds = 0;

    Unk_FileStat statA;
    Unk_FileStat statB;
    int32_t fh = 0;
    char pathA[0x400];
    char pathB[0x400];
    sub_037d320(pathA, "%s/%s", Unk_PrefetchRootA(), file);
    sub_037d320(pathB, "%s/%s", Unk_PrefetchRootB(), file);
    const int resA = g_1524a70.field_28->sub_0a488c0(pathA, &statA);
    const int resB = g_1524a70.field_28->sub_0a488c0(pathB, &statB);

    // A result <= 0 is success (level-def.cpp asserts '!openRes.Failed()' as res <= 0).
    char* path = pathA;
    Unk_FileStat* pStat = NULL;
    switch (Unk_PrefetchRootMode()) {
    case 0:
    case 1:
        if (resA <= 0) {
            pStat = &statA;
            break;
        }
        // fall through
    case 2:
        // NOTE: when root B fails here, root A is opened with no stat (pStat NULL is dereferenced
        // below if the open succeeds): kept as compiled.
        if (resB <= 0) {
            path = pathB;
            pStat = &statB;
        }
        break;
    default:
        RECON_ASSERT(0, "0", s_file, "Load", 0x92);
        break;
    }

    if (errOut != NULL && path != errOut) {
        strncpy(errOut, path, 0x3ff);
        errOut[0x3ff] = '\0';
    }

    g_1524a70.field_28->sub_0a489b0(path, &fh, 0, 0);
    if (fh == 0)
        return false;

    ScopedTempAllocator temp("", 0, "");
    char* pText = (char*)sub_0c810b0(pStat->field_00 + 1, 0x10);
    int64_t numRead;
    g_1524a70.field_28->sub_0a48c00(fh, pText, pStat->field_00, &numRead, 0, 0);
    pText[numRead] = '\0';
    g_1524a70.field_28->sub_0a48ab0(fh);

    // 4 bytes per id plus one bit: 64 ids take 264 bytes.  10 bytes of slack.
    const U64 capacity = (U64)((float)(freeBytes - 10) * 64.0f / 264.0f);
    const U64 capAligned = capacity * sizeof(U32);
    const U32 numBitWords = (U32)((capacity + 63) >> 6);
    const size_t baAligned = numBitWords * sizeof(U64);
    ValidateCapacity(capAligned, baAligned, freeBytes);

    void* pOldStack = NULL;
    U64* pBits = (U64*)arena->sub_0c7c520(&pOldStack, (U32)baAligned, 8);
    p->m_numBits = capacity;
    p->m_numBitWords = numBitWords;
    p->m_pBits = pBits;
    p->m_numBitsAligned = (U32)(numBitWords * 64);
    memset(pBits, 0, baAligned);
    memset(p->m_pBits, 0, p->m_numBitWords * sizeof(U64));
    p->m_pIds = (U32*)arena->Allocate((U32)capAligned, 4, "", 0, "");

    char* pLine = pText;
    while (pLine != NULL && *pLine != '\0') {
        char* pColon = Unk_FindSeparator(pLine, ':');
        if (*pColon != ':') {
            pLine = Unk_NextLine(pLine);
            continue;
        }
        *pColon = '\0';
        const U32 regionId = StringToStringId(pLine, true);
        char* pCur = pColon + 1;
        if (regionId == 0) {
            pLine = Unk_NextLine(pCur);
            continue;
        }

        Unk_SsAudioRegion region;
        region.m_pIds = p->m_pIds + p->m_numIds;
        region.m_count = 0;
        bool bLastLine = false;
        while (!bLastLine && pCur != NULL && *pCur != '\0') {
            char* pEnd = Unk_FindSeparator(pCur, ',');
            if (pEnd == NULL || *pEnd != ',') {
                pEnd = Unk_FindEndOfLine(pCur);
                bLastLine = true;
            }
            RECON_ASSERT(pEnd && (*pEnd == ',' || *pEnd == kEndOfLine || *pEnd == '\0'),
                         "pEnd && (*pEnd == ',' || *pEnd == kEndOfLine || *pEnd == '\\0')", s_file,
                         "Load", 0xe3);
            const char c = *pEnd;
            *pEnd = '\0';
            const int advance = c != '\0';
            if (*pCur == '@') {
                const U32 i = p->m_numIds;
                p->m_pBits[i >> 6] |= 1ull << (i & 63);
                ++pCur;
            }
            const U32 id = StringToStringId(pCur, true);
            if (p->m_numIds < capacity) {
                p->m_pIds[p->m_numIds] = id;
                p->m_numIds++;
                region.m_count++;
            } else {
                sub_0bedc00("Out of audio prefetch cue slots (capacity = %u) - please increase memory "
                            "map reservation\n",
                            capacity);
            }
            pCur = pEnd + advance;
        }
        pLine = pCur;

        // Replace an existing entry; skip the region when the table is full.
        Unk_SsAudioPrefetchTable::Iter it = p->m_table.Find(regionId);
        if (it.node != p->m_table.EndNode())
            p->m_table.Erase(it);
        if (p->m_table.m_pDeadList != NULL)
            p->m_table.Insert(regionId, region, 0);
    }
    return true;
}

// @func 0x006fc170 sym=_ZN13Unk_HashTableIj17Unk_SsAudioRegionE4InitEiPKcjS3_
template void Unk_HashTable<U32, Unk_SsAudioRegion>::Init(int32_t, const char*, uint32_t, const char*);

// @func 0x006fc2a0
// INFERRED: the region entry of a region id; NULL before the table is initialised or when absent.
Unk_SsAudioRegion* sub_06fc2a0(Unk_SsAudioPrefetch* p, U32 id)
{
    if (!p->m_table.m_initialized)
        return NULL;
    Unk_SsAudioPrefetchTable::Iter it = p->m_table.Find(id);
    return it.node != p->m_table.EndNode() ? &it.node->value : NULL;
}

// @func 0x006fc320
// INFERRED: the bit of an id slot (pId points into m_pIds); false outside the used ids.
bool sub_06fc320(Unk_SsAudioPrefetch* p, const U32* pId)
{
    if (pId < p->m_pIds)
        return false;
    if (pId >= p->m_pIds + p->m_numIds)
        return false;
    const U64 i = (U64)(pId - p->m_pIds);
    return (p->m_pBits[i >> 6] & (1ull << (i & 63))) != 0;
}

// @func 0x006fc360 sym=_ZN13Unk_HashTableIj17Unk_SsAudioRegionE6InsertEjRKS0_i
template Unk_HashTable<U32, Unk_SsAudioRegion>::Iter
Unk_HashTable<U32, Unk_SsAudioRegion>::Insert(U32, const Unk_SsAudioRegion&, int);
