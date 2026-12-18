// scoped-temp-allocator.cpp
//
// TU 1504, 9 functions, 0x00c78e00 .. 0x00c7a679.  Reconstructed by recon-mem.
// Original path (assert file string, tus.path_evidence = unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/scoped-temp-allocator.cpp
//
// What it is: per-job temporary memory.  InitializeScopedTempAllocSystem cuts a
// block of memory into a hash table (64 nodes, 0xa30 bytes, from the front) and
// up to 64 equal blocks (size rounded down to 1 KiB).  A ScopedTempAllocator on
// the stack looks up the block owned by the current job (or by the current
// native thread, key = handle | 1 << 62, outside jobs); if there is none it
// takes a free block, points one of 64 static AllocatorHeap objects at it and
// records the creating site.  It then pushes that allocator and remembers its
// top; the destructor pops it, rewinds it to the remembered top and, when this
// scope created the block, releases the block again.  Nested scopes in one job
// therefore share one block.
//
// Names with evidence (assert/message text in this TU): ScopedTempAllocator,
// ~ScopedTempAllocator, InitializeScopedTempAllocSystem, s_numBlocks,
// s_guardedBlock.m_blockUsageMask.IsBitSet, requiredHashTableBytes, kMaxBlocks,
// memSize, numBlocks, blockIndex.  Everything else is a placeholder.
//
// Data (all owned by this TU; addresses in .bss):
//   0x1aa4ee0 AllocatorHeap[64] (0x100 stride)        g_1aa4ee0
//   0x1aa8ee0 64 creation records of 0x38 bytes        g_1aa8ee0
//   0x1aa9ce0 s_guardedBlock (guard, usage mask, guard)
//   0x1aa9d08 hash table job key -> AllocatorHeap*     g_1aa9d08 (hashtable.h)
//   0x1aa9d50 spin lock                                g_1aa9d50
//   0x1aa9d70 s_numBlocks, 0x1aa9d78 memory base, 0x1aa9d80 block size
// The guard words (0x12348888, 0x56789999, 0xc0dec0de, 0xaabbaabb, rodata
// 0x11996a0) surround each record and the usage mask; nothing in this TU
// checks them.
#include "allocator-heap.h"
#include "unk/corelib-memory.h"
#include "unk/hashtable.h"
#include "unk/msg.h"
#include "../job/job-system.h"   // GetActiveJobId, GetCurrent, sub_0c823a0

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/scoped-temp-allocator.cpp";

enum { kMaxBlocks = 64 };   // 'numBlocks <= kMaxBlocks' (value from the compare, 0x41)

// 16-byte guard pattern (INFERRED role; u32[4], since the record's second guard
// sits at the 4-aligned offset +0x24).
struct Unk_MemGuard
{
    uint32_t m_words[4];
    Unk_MemGuard()
    {
        m_words[0] = 0x12348888;
        m_words[1] = 0x56789999;
        m_words[2] = 0xc0dec0de;
        m_words[3] = 0xaabbaabb;
    }
};

// Creation site of an allocated block (dumped when the blocks run out).
struct Unk_ScopedTempRecord        // 0x38 bytes
{
    Unk_MemGuard m_guard0;   // +0x00
    const char*  m_file;     // +0x10
    const char*  m_func;     // +0x18
    int32_t      m_line;     // +0x20
    Unk_MemGuard m_guard1;   // +0x24
};

// 64-bit bit array ('m_blockUsageMask.IsBitSet').  Bit operations index the
// word with i >> 6 as a general bit-array class would.
struct Unk_BlockUsageMask
{
    uint64_t m_words[1];
    bool IsBitSet(uint64_t i) const { return (m_words[i >> 6] >> (i & 63)) & 1; }
    void SetBit(uint64_t i) { m_words[i >> 6] |= 1ull << i; }
    void ClearBit(uint64_t i) { m_words[i >> 6] &= ~(1ull << i); }
};

struct Unk_GuardedBlock            // 0x28 bytes, 's_guardedBlock'
{
    Unk_MemGuard       m_guard0;            // +0x00
    Unk_BlockUsageMask m_blockUsageMask;    // +0x10
    Unk_MemGuard       m_guard1;            // +0x18
    Unk_GuardedBlock() { m_blockUsageMask.m_words[0] = 0; }
};

// The lock is constructed at static-init time like the other spin locks
// (xchg 0, +0x10 = 0).
struct Unk_ScopedTempLock
{
    Unk_SpinLock m;
    Unk_ScopedTempLock()
    {
        __sync_lock_test_and_set(&m.m_word, (int64_t)0);
        m.field_10 = 0;
    }
};

typedef Unk_HashTable<int64_t, AllocatorHeap*> Unk_ScopedTempTable;

// Static objects, in the order the static initialiser 0xc7a1e0 builds them.
// @func 0x00c7a1e0 sym=_GLOBAL__sub_I_scoped_temp_allocator.cpp
// (static initialiser: 64 AllocatorHeap(NULL), __cxa_atexit of the array
// destructor, record guards, s_guardedBlock, hash table fields, lock.  The
// original also stores zero into the hash table's buckets / dead list /
// bucket count / initialized flag (a constructor in hashtable.h, INFERRED);
// the shared template has none, so those zero stores are absent here.)
// @func 0x00c78e00 sym=__cxx_global_array_dtor
// (array destructor: ~AllocatorHeap on the 64 elements, last to first.)
static AllocatorHeap        g_1aa4ee0[kMaxBlocks];   // AllocatorHeap(NULL) each (default argument, INFERRED)
static Unk_ScopedTempRecord g_1aa8ee0[kMaxBlocks];
static Unk_GuardedBlock     s_guardedBlock;
static Unk_ScopedTempTable  g_1aa9d08;
static Unk_ScopedTempLock   g_1aa9d50;
static uint64_t             s_numBlocks;   // 0x1aa9d70
static uint8_t*             g_1aa9d78;     // 0x1aa9d78 first block
static uint64_t             g_1aa9d80;     // 0x1aa9d80 block size

// Explicit instantiation keeps the out-of-line Insert (0xc7a040) in this TU.
// @func 0x00c7a040 sym=_ZN13Unk_HashTableIlP13AllocatorHeapE6InsertElRKS1_i
// hashtable.h Insert(key, value, mode) instantiated for this table (assert
// 'm_pDeadList != NULL', '.\corelib/containers/hashtable.h' line 0x1b4).
template struct Unk_HashTable<int64_t, AllocatorHeap*>;

// Key of the current execution context: the job id, or outside a job the
// native thread handle with bit 62 set (same idiom as job-mutex.cpp).
static inline int64_t CurrentKey()
{
    int64_t id = GetActiveJobId();
    if (id < 0) {
        Unk_Thread current = GetCurrent();
        id = (int64_t)((uint64_t)sub_0c823a0(&current) | 0x4000000000000000ull);
    }
    return id;
}

static inline AllocatorHeap* Lookup(int64_t key)
{
    Unk_ScopedTempTable::Iter it = g_1aa9d08.Find(key);
    if (it.node == g_1aa9d08.EndNode())
        return NULL;
    return it.node->value;
}

// @func 0x00c79110
// Finds or creates the block of the current job and pushes its allocator.
ScopedTempAllocator::ScopedTempAllocator(const char* file, int line, const char* func)
    : m_pMark(NULL)
{
    const int64_t key = CurrentKey();
    bool created = false;

    Unk_SpinLockAcquire(&g_1aa9d50.m.m_word);
    AllocatorHeap* pAllocator = Lookup(key);
    if (pAllocator == NULL) {
        // Lowest clear bit of the usage mask, -1 when every bit is set.
        const uint64_t mask = s_guardedBlock.m_blockUsageMask.m_words[0];
        const uint64_t lowestFree = ~mask & (mask + 1);
        const uint64_t blockIndex = lowestFree ? 63 - (uint64_t)__builtin_clzll(lowestFree) : ~0ull;

        if (blockIndex >= s_numBlocks) {
            for (uint64_t i = 0; i < kMaxBlocks; ++i) {
                char fileBuf[0x100];
                char funcBuf[0x80];
                sub_0c84610(6);
                const Unk_ScopedTempRecord& rec = g_1aa8ee0[i];
                const char* recFile = rec.m_file ? sub_0c86b50(rec.m_file, fileBuf, sizeof(fileBuf)) : "<null>";
                const char* recFunc = rec.m_func ? sub_0c84080(rec.m_func, funcBuf, sizeof(funcBuf)) : "<null>";
                sub_0c84a70("%.2d %s:%d %s\n", (int)i, recFile, rec.m_line, recFunc);
            }
            char fileBuf[0x100];
            char funcBuf[0x80];
            // UNRESOLVED: original macro; the expression text is NULL (edi = 0).
            RECON_ASSERTF(false, NULL, s_file, "ScopedTempAllocator", 0x9b,
                          "Ran out of scoped temp allocators trying to create a new one at %s:%d %s. "
                          "Mask 0x%.16x (%d) see TTY for dump of current allocators",
                          sub_0c86b50(file, fileBuf, sizeof(fileBuf)), line,
                          sub_0c84080(func, funcBuf, sizeof(funcBuf)),
                          s_guardedBlock.m_blockUsageMask.m_words[0],
                          (int)__builtin_popcountll(s_guardedBlock.m_blockUsageMask.m_words[0]));
            // Execution continues after the trap with the invalid index, as in the image.
        }

        s_guardedBlock.m_blockUsageMask.SetBit(blockIndex);
        g_1aa8ee0[blockIndex].m_file = file;
        g_1aa8ee0[blockIndex].m_line = line;
        g_1aa8ee0[blockIndex].m_func = func;
        pAllocator = &g_1aa4ee0[blockIndex];
        pAllocator->sub_0c7ec20(g_1aa9d78 + blockIndex * g_1aa9d80, g_1aa9d80);
        pAllocator->sub_0c7ebb0()->field_18 |= 2;   // UNRESOLVED: meaning of HeapArena flag bit 1
        g_1aa9d08.Insert(key, pAllocator, 1);
        created = true;
    }
    Unk_SpinLockRelease(&g_1aa9d50.m.m_word);

    // INFERRED: AllocatorHeap is pushed through the allocator-stack API, whose
    // shared declaration takes the C view Unk_Allocator*.
    PushAllocator((Unk_Allocator*)pAllocator, file, line, func);
    m_pAllocator = pAllocator;
    m_pMark = pAllocator->vf_30();
    m_created = created;
}

// @func 0x00c79540
// Block of a job / thread key, or NULL.  No lock (callers: TU 1130).
AllocatorHeap* sub_0c79540(int64_t jobId)
{
    // Q14: capture the end sentinel before hashing and compare the same key used for the bucket.
    auto** buckets = g_1aa9d08.m_buckets;
    int count = g_1aa9d08.m_numBuckets;
    auto* end = buckets[count];
    int64_t key = jobId;
    uint32_t hash = sub_0c685e0(&key, sizeof(key), 0x811c9dc5u);
    int32_t bucket = (int32_t)(hash % (uint32_t)g_1aa9d08.m_numBuckets);
    auto* node = g_1aa9d08.m_buckets[bucket];
    for (; node; node = node->next)
        if (node->key == key)
            break;
    if (!node)
        node = g_1aa9d08.EndNode();
    return node == end ? NULL : node->value;
}

// @func 0x00c795d0
// Pops the allocator, rewinds it to the mark and frees the block if this scope
// created it.
ScopedTempAllocator::~ScopedTempAllocator()
{
    const int64_t key = CurrentKey();
    AllocatorHeap* pAllocator = m_pAllocator;
    PopAllocator();
    pAllocator->vf_20(&m_pMark);
    if (!m_created)
        return;

    Unk_SpinLockAcquire(&g_1aa9d50.m.m_word);
    g_1aa9d08.Erase(g_1aa9d08.Find(key));   // no end() check, as in the image

    const uint64_t blockIndex = (uint64_t)(pAllocator - g_1aa4ee0);
    RECON_ASSERT(blockIndex < s_numBlocks, "blockIndex < s_numBlocks", s_file, "~ScopedTempAllocator", 0xdf);
    RECON_ASSERT(s_guardedBlock.m_blockUsageMask.IsBitSet(blockIndex),
                 "s_guardedBlock.m_blockUsageMask.IsBitSet(blockIndex)", s_file,
                 "~ScopedTempAllocator", 0xe0);
    s_guardedBlock.m_blockUsageMask.ClearBit(blockIndex);
    g_1aa8ee0[blockIndex].m_file = NULL;
    g_1aa8ee0[blockIndex].m_func = NULL;
    g_1aa8ee0[blockIndex].m_line = 0;
    Unk_SpinLockRelease(&g_1aa9d50.m.m_word);
}

// @func 0x00c79830
// Free bytes left in the scope's block (allocator slot +0x98), 0 without one.
// Callers: msg-mem.cpp (0xc854e0, Dump), 0xbb0f80.
uint32_t sub_0c79830(const ScopedTempAllocator* self)
{
    AllocatorHeap* pAllocator = self->m_pAllocator;
    return pAllocator ? pAllocator->vf_98() : 0;
}

// @func 0x00c79850
// Name: assert function-name string.  The hash table is built in temp memory
// (a stack AllocatorHeap over the whole block, pushed for the duration), so it
// occupies the first requiredHashTableBytes; the rest is cut into numBlocks
// blocks.  Takes no lock.
void InitializeScopedTempAllocSystem(void* mem, uint64_t memSize, uint64_t numBlocks)
{
    // INFERRED: computed by hashtable.h for 64 nodes (0x210 bucket bytes + 65 nodes).
    const uint64_t requiredHashTableBytes = 0xa30;
    RECON_ASSERT(memSize > requiredHashTableBytes, "memSize > requiredHashTableBytes", s_file,
                 "InitializeScopedTempAllocSystem", 0xfc);

    AllocatorHeap tempHeap(NULL);   // esi = 0 like the static array
    tempHeap.sub_0c7ec20(mem, memSize);
    PushAllocator((Unk_Allocator*)&tempHeap, "", 0, "");
    g_1aa9d08.Init(kMaxBlocks, "", 0, "");

    RECON_ASSERT(numBlocks <= kMaxBlocks, "numBlocks <= kMaxBlocks", s_file,
                 "InitializeScopedTempAllocSystem", 0x101);
    g_1aa9d78 = (uint8_t*)mem + requiredHashTableBytes;
    s_numBlocks = numBlocks;
    s_guardedBlock.m_blockUsageMask.m_words[0] = 0;
    g_1aa9d80 = ((memSize - requiredHashTableBytes) / numBlocks) & ~(uint64_t)0x3ff;
    for (int i = 0; i < kMaxBlocks; ++i) {
        g_1aa8ee0[i].m_file = NULL;
        g_1aa8ee0[i].m_func = NULL;
        g_1aa8ee0[i].m_line = 0;
    }
    PopAllocator();
}

// @func 0x00c7a010
// INFERRED role: shutdown (no callers): forget the memory and mark every block
// as used so that no scope can take one.
void sub_0c7a010(void)
{
    g_1aa9d78 = NULL;
    g_1aa9d80 = 0;
    s_numBlocks = 0;
    s_guardedBlock.m_blockUsageMask.m_words[0] = ~0ull;
}
