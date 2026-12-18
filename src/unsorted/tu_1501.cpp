// TU 1501 (0xc758d0..0xc76cf4, 18 functions): AllocationTracker.
//
// No source-path string is attributed to this TU, so it stays in src/unsorted.
// The class name is string evidence: the TU's own messages say
// 'AllocationTracker::TrackAllocation() - No more room!!! ...' (0x1198fe1, in
// sub_0c76090) and 'Bad address passed to AllocationTracker::TrackDeallocation()
// %s line %d' (0x1199040, in sub_0c76260).  A file name such as
// allocation-tracker.cpp is plausible but not evidenced.
//
// What it is: a fixed-capacity table of live allocations (one 0x38-byte record per
// allocation: pointer, size, alignment, file, line, function) with a bit array of
// used records and an intrusive hash table (pointer -> record) instantiated from
// '.\corelib/containers/hashtable.h' (assert in 'Insert', line 0x1b4).  Running
// byte / record counts with peaks.  All mutating entry points take a spin lock at
// +0xb0.  vtable vt_14f4360 (15 slots, +0x00..+0x70); no RTTI.  The constructor
// (sub_0c758d0) has no caller in the image.
//
// Names: AllocationTracker, TrackAllocation, TrackDeallocation and the hash table's
// Insert / m_pDeadList are string evidence; everything else is a placeholder.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/corelib-memory.h"   // startup.h (PushAllocator, PopAllocator, sub_0c812c0,
                                  // sub_0c84610, sub_0c84a70, asserts), spin lock, g_1b5e3d0
#include "unk/hash.h"             // sub_0c685e0 (FNV-1a)
#include "../shared/corelib/corelib-pilot-externs.h"   // sub_0c81050 / sub_0c81070

// ---------------------------------------------------------------------------
// Allocation record (0x38 bytes, array at AllocationTracker+0x28).  INFERRED
// field roles from TrackAllocation's parameter order and from the getters.
// ---------------------------------------------------------------------------
struct Unk_AllocRecord {
    void       *ptr;      // +0x00  hash key
    uint32_t    size;     // +0x08  added to / subtracted from the byte count
    uint32_t    align;    // +0x0c
    uint64_t    pad_10;
    const char *file;     // +0x18  returned by vf_30
    int32_t     line;     // +0x20  returned by vf_38
    uint32_t    pad_24;
    const char *func;     // +0x28
    uint16_t    field_30; // +0x30  cleared on insert, never read here
    uint8_t     pad_32[6];
};

// ---------------------------------------------------------------------------
// Hash table instance from hashtable.h (embedded at AllocationTracker+0x30,
// 0x48 bytes).  Chained buckets of doubly linked nodes taken from a fixed node
// pool; free nodes form m_pDeadList.  The bucket array has one extra slot that
// holds the end marker: a sentinel node placed after the pool whose links point
// to itself.  Key hash: FNV-1a of the 8 key bytes, modulo the bucket count.
// ---------------------------------------------------------------------------
struct Unk_HashNode {
    Unk_HashNode    *next;   // +0x00
    Unk_HashNode    *prev;   // +0x08
    void            *key;    // +0x10
    Unk_AllocRecord *value;  // +0x18
};

struct Unk_HashIter {
    Unk_HashNode **bucket;
    Unk_HashNode  *node;
};

struct Unk_HashTable_1501 {
    Unk_HashNode **m_buckets;     // +0x00
    Unk_HashNode  *m_pDeadList;   // +0x08  name from assert text 'm_pDeadList != NULL'
    uint32_t       m_nodeSize;    // +0x10  0x20
    int32_t        m_numNodes;    // +0x14
    Unk_HashNode  *m_pNodes;      // +0x18
    Unk_HashNode  *m_pNodesEnd;   // +0x20  == sentinel node
    void          *m_pMemory;     // +0x28  single block: buckets, then nodes
    Unk_HashNode **m_pBucketsEnd; // +0x30  &m_buckets[m_numBuckets]
    uint32_t       pad_38;
    int32_t        m_numBuckets;  // +0x3c  node count rounded up to 16
    bool           m_initialized; // +0x40
    uint8_t        pad_41[7];

    uint32_t Bucket(void *key) const
    {
        return sub_0c685e0(&key, 8, 0x811c9dc5u) % (uint32_t)m_numBuckets;
    }
    Unk_HashIter End() const
    {
        Unk_HashIter it = { &m_buckets[m_numBuckets], m_buckets[m_numBuckets] };
        return it;
    }
    Unk_HashIter Find(void *key) const
    {
        Unk_HashNode **b = &m_buckets[(int32_t)Bucket(key)];
        for (Unk_HashNode *n = *b; n; n = n->next)
            if (n->key == key) {
                Unk_HashIter it = { b, n };
                return it;
            }
        return End();
    }
    // Iterator increment.  Every use in this TU discards the result, so the walk
    // has no observable effect (kept because the machine code performs it).
    static void Advance(Unk_HashIter &it)
    {
        if (it.node && it.node->next) {
            it.node = it.node->next;
            return;
        }
        do
            it.node = *++it.bucket;
        while (!it.node);
    }
    // Unlinks the node and returns it to the dead list.  No end() check.
    void Erase(Unk_HashIter it)
    {
        Unk_HashIter next = it;
        Advance(next);                       // INFERRED: erase() returns the next iterator
        (void)next;
        Unk_HashNode *node = it.node;
        Unk_HashNode *prev = node->prev;
        if (prev)
            prev->next = node->next;
        Unk_HashNode *nx = node->next;
        if (nx)
            nx->prev = prev;
        if (*it.bucket == node)
            *it.bucket = nx;
        node->next = m_pDeadList;
        m_pDeadList = node;
    }
    void RelinkPool()
    {
        Unk_HashNode *nodes = m_pNodes;
        m_pDeadList = nodes;
        const int32_t n = m_numNodes;
        for (int32_t i = 0; i < n; ++i) {
            nodes[i].next = &nodes[i + 1];
            nodes[i].prev = &nodes[i - 1];
        }
        nodes[0].prev = NULL;
        nodes[n - 1].next = NULL;            // n == 0 writes nodes[-1] as in the original
    }
    // Inlined clear: walk all entries (no effect), rebuild the dead list, empty
    // the buckets.
    void Clear()
    {
        Unk_HashIter it;
        it.bucket = m_buckets;
        while (it.bucket != m_pBucketsEnd && *it.bucket == NULL)
            ++it.bucket;
        it.node = *it.bucket;
        for (Unk_HashNode *end = m_buckets[m_numBuckets]; it.node != end;)
            Advance(it);
        RelinkPool();
        memset(m_buckets, 0, (size_t)m_numBuckets * 8);
    }

    void Init(int32_t numNodes, const char *file, uint32_t line, const char *func);
    Unk_HashIter Insert(void *key, Unk_AllocRecord *const &value, int32_t mode);
};

// @func 0x00c75b00
// Hash table Init(numNodes, file, line, func).  One block from the global allocator
// (sub_0c7d290, alignment 16): bucket array of round_up(numNodes, 16) + 1 slots,
// aligned to 16, then numNodes + 1 nodes of 0x20 bytes.  The last bucket slot holds
// the sentinel node (the extra node, linked to itself).  Leaves m_initialized false
// when the allocation fails.  Name INFERRED (no assert in this function).
void Unk_HashTable_1501::Init(int32_t numNodes, const char *file, uint32_t line, const char *func)
{
    m_initialized = false;
    const int64_t numBuckets = ((int64_t)numNodes + 15) & ~(int64_t)15;
    const int64_t bucketBytes = (int64_t)(int32_t)numBuckets * 8;
    const int64_t nodesOffset = (bucketBytes + 8 + 15) & ~(int64_t)15;

    uint8_t *mem = (uint8_t *)sub_0c7d290((uint32_t)numNodes * 0x20 + (uint32_t)nodesOffset + 0x20,
                                          0x10, file, line, func);
    if (!mem)
        return;

    m_buckets = (Unk_HashNode **)mem;
    Unk_HashNode *nodes = (Unk_HashNode *)(mem + (int32_t)nodesOffset);
    m_pDeadList = nodes;
    m_nodeSize = 0x20;
    m_numNodes = numNodes;
    m_pNodes = nodes;
    m_pNodesEnd = nodes + numNodes;
    m_pMemory = mem;
    m_pBucketsEnd = (Unk_HashNode **)(mem + bucketBytes);
    m_numBuckets = (int32_t)numBuckets;

    *(Unk_HashNode **)(mem + bucketBytes) = m_pNodesEnd;
    Unk_HashNode *sentinel = m_buckets[m_numBuckets];
    m_pDeadList[numNodes].prev = sentinel;
    m_pDeadList[numNodes].next = sentinel;

    RelinkPool();
    memset(m_buckets, 0, (size_t)(int64_t)(int32_t)numBuckets * 8);
    m_initialized = true;
}

// @func 0x00c76b60
// Hash table Insert(key, value, mode) (function name from its assert).  When the key
// exists: mode 1 returns end() without change, otherwise the node's key and value
// are overwritten.  A new node comes from m_pDeadList (assert 'm_pDeadList != NULL',
// message 'Hash table overflow', hashtable.h line 0x1b4; execution continues after
// the trap) and is pushed at the head of its bucket.  Returns {bucket, node} in
// rax:rdx.
Unk_HashIter Unk_HashTable_1501::Insert(void *key, Unk_AllocRecord *const &value, int32_t mode)
{
    Unk_HashIter it = Find(key);
    if (it.node != End().node) {
        if (mode == 1)
            return End();
        if (it.node) {
            it.node->key = key;
            it.node->value = value;
            return it;
        }
    }

    Unk_HashNode **b = &m_buckets[(int32_t)Bucket(key)];
    RECON_ASSERTF(m_pDeadList != NULL, "m_pDeadList != NULL", ".\\corelib/containers/hashtable.h",
                  "Insert", 0x1b4, "Hash table overflow");
    Unk_HashNode *node = m_pDeadList;
    m_pDeadList = node->next;
    node->key = key;
    node->value = value;
    if (node == it.node) {                   // UNRESOLVED: only reachable with a corrupt pool
        Unk_HashIter r = { b, it.node };
        return r;
    }
    node->prev = NULL;
    if (*b) {
        node->next = *b;
        (*b)->prev = node;
        *b = node;
    } else {
        *b = node;
        node->next = NULL;
    }
    Unk_HashIter r = { b, node };
    return r;
}

// ---------------------------------------------------------------------------
// The object at +0x20 (set by vf_18).  Only its vtable slot +0x30 is used here, as
// the exclusive upper bound of RemoveRange.  INFERRED: an allocator.
// ---------------------------------------------------------------------------
struct Unk_TrackerOwner;
struct Unk_TrackerOwner_vtbl {
    void *slot_00[6];
    void *(*slot_30)(Unk_TrackerOwner *self, const void *arg);  // UNRESOLVED: whether arg is passed
};
struct Unk_TrackerOwner {
    const Unk_TrackerOwner_vtbl *vtbl;
};

// ---------------------------------------------------------------------------
// AllocationTracker (vt_14f4360).  Size >= 0xc8.
// ---------------------------------------------------------------------------
class AllocationTracker {
public:
    AllocationTracker(const char *name, uint32_t maxEntries);
    virtual ~AllocationTracker();                                         // +0x00 / +0x08
    virtual void vf_10();                                                 // +0x10 reset
    virtual void vf_18(Unk_TrackerOwner *owner);                          // +0x18
    virtual Unk_AllocRecord *vf_20(void *p) const;                        // +0x20 find (const)
    virtual Unk_AllocRecord *vf_28(void *p);                              // +0x28 find
    virtual const char *vf_30(void *p);                                   // +0x30 file of p
    virtual int32_t vf_38(void *p);                                       // +0x38 line of p
    virtual uint32_t vf_40();                                             // +0x40 record count
    virtual void vf_48();                                                 // +0x48 report (sub_0c766d0, recon-mem)
    virtual void TrackAllocation(const char *file, int32_t line, const char *func,
                                 uint32_t size, uint32_t align, void *ptr); // +0x50
    virtual void TrackDeallocation(const char *file, int32_t line, const char *func,
                                   void *ptr);                            // +0x58
    virtual void vf_60(void *const *pLow);                                // +0x60 drop records in range
    virtual void vf_68();                                                 // +0x68 empty
    virtual const char *vf_70();                                          // +0x70 name

    uint32_t            m_bytes;        // +0x08  sum of record sizes
    uint32_t            m_peakBytes;    // +0x0c
    uint32_t            m_count;        // +0x10  live records
    uint32_t            m_peakCount;    // +0x14
    const char         *m_name;         // +0x18  printed by the overflow message
    Unk_TrackerOwner   *m_owner;        // +0x20
    Unk_AllocRecord    *m_records;      // +0x28  maxEntries records
    Unk_HashTable_1501  m_table;        // +0x30
    uint64_t           *m_usedWords;    // +0x78  bit array: record in use
    uint32_t            m_numWords;     // +0x80
    uint32_t            pad_84;
    uint64_t            m_numBits;      // +0x88
    uint64_t            m_capacityBits; // +0x90  numBits rounded up to 64
    void               *m_usedAlloc;    // +0x98  same block as +0x78
    bool                m_overflowed;   // +0xa0  set when a record could not be stored
    bool                m_reporting;    // +0xa1  re-entrancy guard of vf_48
    uint8_t             pad_a2[2];
    uint32_t            m_maxEntries;   // +0xa4
    uint64_t            pad_a8;
    volatile int64_t    m_lock;         // +0xb0  spin lock (unk/memory.h idiom)
    uint64_t            pad_b8;
    uint64_t            field_c0;       // +0xc0  zeroed by the constructor only

private:
    void ClearRecords();
};

static void ReleaseRecord(AllocationTracker *t, Unk_HashIter it, Unk_AllocRecord *rec)
{
    t->m_table.Erase(it);
    t->m_bytes -= rec->size;
    t->m_count--;
}

static inline uint64_t BitIndex(uint32_t word, uint64_t isolatedBit)
{
    return (((uint64_t)word << 6) | 0x3f) - (uint64_t)__builtin_clzll(isolatedBit);
}

// Inlined into the constructor and vf_10: clear the bit array and the hash table.
void AllocationTracker::ClearRecords()
{
    memset(m_usedWords, 0, (size_t)m_numWords * 8);
    m_table.Clear();
}

// @func 0x00c758d0
// Constructor(name, maxEntries).  Allocations go through allocator context 8 pushed
// for the duration: the record array (maxEntries * 0x38, align 0x10), the hash table
// (maxEntries nodes, through the global allocator) and the bit array.  The bit array
// requests round_up(round_up(maxEntries, 64), 128) BYTES with alignment 0x80 although
// it uses one bit per record (same pattern as FixedSizeHeap::Init).  No caller found.
AllocationTracker::AllocationTracker(const char *name, uint32_t maxEntries)
{
    m_name = name;
    m_table.m_numBuckets = 0;
    m_table.m_initialized = false;
    m_table.m_buckets = NULL;
    m_table.m_pDeadList = NULL;
    m_usedWords = NULL;
    m_numWords = 0;
    m_numBits = 0;
    m_capacityBits = 0;
    m_usedAlloc = NULL;
    __sync_lock_test_and_set(&m_lock, (int64_t)0);
    field_c0 = 0;

    Unk_AllocContext ctx = { 8 };
    PushAllocator(&ctx, "", 0, "");
    m_owner = NULL;
    m_maxEntries = maxEntries;
    Unk_AllocContext ctxRecords = { 8 };
    m_records = (Unk_AllocRecord *)sub_0c812c0((uint64_t)maxEntries * 0x38, &ctxRecords, 0x10);
    m_table.Init((int32_t)maxEntries, "", 0, "");

    const uint32_t capacityBits = (maxEntries + 0x3f) & ~0x3fu;
    Unk_AllocContext ctxBits = { 8 };
    uint64_t *words = (uint64_t *)sub_0c812c0(((uint64_t)capacityBits + 0x7f) & ~(uint64_t)0x7f,
                                              &ctxBits, 0x80);
    const uint32_t numWords = (uint32_t)(((uint64_t)maxEntries + 0x3f) >> 6);
    m_usedAlloc = words;
    m_numBits = maxEntries;
    m_numWords = numWords;
    m_usedWords = words;
    m_capacityBits = capacityBits;
    memset(words, 0, (size_t)numWords * 8);

    m_bytes = 0;
    m_peakBytes = 0;
    m_count = 0;
    m_peakCount = 0;
    ClearRecords();
    m_overflowed = false;
    m_reporting = false;
    PopAllocator();
}

// @func 0x00c75c40 sym=_ZN17AllocationTrackerD1Ev
// Destructor (D1): frees the record array and the bit array with operator delete[]
// (sub_0c81070) under allocator context 8.  The hash table block is not freed.
AllocationTracker::~AllocationTracker()
{
    Unk_AllocContext ctx = { 8 };
    PushAllocator(&ctx, "", 0, "");
    if (m_records)
        sub_0c81070(m_records);
    if (m_usedAlloc)
        sub_0c81070(m_usedAlloc);
    PopAllocator();
}

// @func 0x00c75ca0
// Deleting destructor (D0) of vt_14f4360: the D1 body, then sub_0c81050(this)
// (operator delete).  Compiler-generated; recorded as a stub.
void sub_0c75ca0(AllocationTracker *pThis)
{
    pThis->~AllocationTracker();
    sub_0c81050(pThis);
}

// @func 0x00c75d10
// vtable +0x10, under the lock: when records exist, clears the bit array and the
// hash table, zeroes the byte and record counts (peaks are kept) and the overflow
// flag.
void AllocationTracker::vf_10()
{
    Unk_SpinLockAcquire(&m_lock);
    if (m_count != 0) {
        ClearRecords();
        m_bytes = 0;
        m_count = 0;
        m_overflowed = false;
    }
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x00c76b30
// vtable +0x18: stores the owner object (+0x20).
void AllocationTracker::vf_18(Unk_TrackerOwner *owner)
{
    m_owner = owner;
}

// @func 0x00c75e80
// vtable +0x20: record of p, or NULL.  No lock.  Same code as vf_28 (const and
// non-const overloads, INFERRED).
Unk_AllocRecord *AllocationTracker::vf_20(void *p) const
{
    Unk_HashIter it = m_table.Find(p);
    return it.node != m_table.End().node ? it.node->value : NULL;
}

// @func 0x00c75ef0
// vtable +0x28: record of p, or NULL.  No lock.
Unk_AllocRecord *AllocationTracker::vf_28(void *p)
{
    Unk_HashIter it = m_table.Find(p);
    return it.node != m_table.End().node ? it.node->value : NULL;
}

// @func 0x00c75f60
// vtable +0x30, under the lock: file of p's record (virtual vf_28 lookup), or NULL.
const char *AllocationTracker::vf_30(void *p)
{
    Unk_SpinLockAcquire(&m_lock);
    Unk_AllocRecord *rec = vf_28(p);
    const char *file = rec ? rec->file : NULL;
    Unk_SpinLockRelease(&m_lock);
    return file;
}

// @func 0x00c75ff0
// vtable +0x38, under the lock: line of p's record, or -1.
int32_t AllocationTracker::vf_38(void *p)
{
    Unk_SpinLockAcquire(&m_lock);
    Unk_AllocRecord *rec = vf_28(p);
    const int32_t line = rec ? rec->line : -1;
    Unk_SpinLockRelease(&m_lock);
    return line;
}

// @func 0x00c76b40
// vtable +0x40: number of live records.
uint32_t AllocationTracker::vf_40()
{
    return m_count;
}

// @func 0x00c76090
// TrackAllocation(file, line, func, size, align, ptr) (name from its message).
// Ignored when g_1b5e3d0.field_05 is clear or the tracker has overflowed.  Under the
// lock: takes the first free record (first clear bit), fills it, inserts ptr ->
// record (Insert mode 1) and updates the byte / record counts and their peaks.
// When no record or hash node is free: sets the overflow flag and prints, on
// message channel 6, '... More than %u allocations made by %s.' (maxEntries, name).
void AllocationTracker::TrackAllocation(const char *file, int32_t line, const char *func,
                                        uint32_t size, uint32_t align, void *ptr)
{
    if (!g_1b5e3d0.field_05 || m_overflowed)
        return;
    Unk_SpinLockAcquire(&m_lock);

    const uint32_t numWords = m_numWords;
    uint32_t w = 0;
    uint64_t bit = 0;
    for (; w < numWords; ++w) {
        const uint64_t word = m_usedWords[w];
        bit = ~word & (word + 1);
        if (bit)
            break;
    }
    if (w < numWords) {
        const uint64_t idx = BitIndex(w, bit);
        if (idx < m_maxEntries && m_table.m_pDeadList != NULL) {
            Unk_AllocRecord *rec = &m_records[idx];
            m_usedWords[idx >> 6] |= (uint64_t)1 << (idx & 63);
            rec->ptr = ptr;
            rec->size = size;
            rec->align = align;
            rec->file = file;
            rec->func = func;
            rec->line = line;
            rec->field_30 = 0;
            m_table.Insert(ptr, rec, 1);

            m_bytes += size;
            m_peakBytes = m_bytes > m_peakBytes ? m_bytes : m_peakBytes;
            m_count += 1;
            m_peakCount = m_count > m_peakCount ? m_count : m_peakCount;
            Unk_SpinLockRelease(&m_lock);
            return;
        }
    }
    m_overflowed = true;
    sub_0c84610(6);
    sub_0c84a70("AllocationTracker::TrackAllocation() - No more room!!! - More than %u allocations made by %s.\n",
                m_maxEntries, m_name);
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x00c76260
// TrackDeallocation(file, line, func, ptr) (name from its message).  Under the lock
// (taken before the g_1b5e3d0 / overflow checks): finds ptr's record, clears its bit,
// unlinks the hash node and subtracts the size and one record.  An unknown pointer
// prints 'Bad address passed to AllocationTracker::TrackDeallocation() %s line %d'
// (file, line) on channel 6.  `func` is unused.
void AllocationTracker::TrackDeallocation(const char *file, int32_t line, const char *func,
                                          void *ptr)
{
    (void)func;
    Unk_SpinLockAcquire(&m_lock);
    if (g_1b5e3d0.field_05 && !m_overflowed) {
        Unk_HashIter it = m_table.Find(ptr);
        if (it.node == m_table.End().node) {
            sub_0c84610(6);
            sub_0c84a70("Bad address passed to AllocationTracker::TrackDeallocation() %s line %d\n",
                        file, line);
        } else {
            Unk_AllocRecord *rec = it.node->value;
            const uint64_t idx = (uint64_t)(rec - m_records);
            m_usedWords[idx >> 6] &= ~((uint64_t)1 << (idx & 63));
            ReleaseRecord(this, it, rec);
        }
    }
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x00c76420
// vtable +0x60, under the lock: when an owner is set, drops every record whose
// pointer lies in [*pLow, owner->slot_30()) (bit cleared, hash node erased, size and
// count subtracted).  The erase has no end() check: a record whose pointer is
// missing from the hash table makes the original erase the sentinel.  INFERRED role:
// forget allocations released in bulk (e.g. a stack allocator rewinding to a mark).
void AllocationTracker::vf_60(void *const *pLow)
{
    Unk_SpinLockAcquire(&m_lock);
    if (m_owner) {
        uint8_t *high = (uint8_t *)m_owner->vtbl->slot_30(m_owner, pLow);
        const uint32_t numWords = m_numWords;
        if (numWords) {
            uint8_t *low = (uint8_t *)*pLow;
            uint32_t w = 0;
            while (m_usedWords[w] == 0)
                if (++w >= numWords)
                    goto done;
            {
                uint64_t word = m_usedWords[w];
                uint64_t bit = word & (0 - word);
                for (;;) {
                    const uint64_t idx = BitIndex(w, bit);
                    if (idx >= m_maxEntries)
                        break;
                    Unk_AllocRecord *rec = &m_records[idx];
                    uint8_t *p = (uint8_t *)rec->ptr;
                    const uint64_t mask = (uint64_t)1 << (idx & 63);
                    if (p >= low && p < high) {
                        m_usedWords[idx >> 6] &= ~mask;
                        ReleaseRecord(this, m_table.Find(p), rec);
                    }
                    // next set bit above idx in the same word, then in later words
                    const uint64_t rest = m_usedWords[w] & ~((mask - 1) | mask);
                    bit = rest & (0 - rest);
                    if (bit)
                        continue;
                    do {
                        if (++w >= m_numWords)
                            goto done;
                        word = m_usedWords[w];
                        bit = word & (0 - word);
                    } while (!bit);
                }
            }
        }
    }
done:
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x00c766c0
// vtable +0x68: empty.
void AllocationTracker::vf_68()
{
}

// @func 0x00c766d0
// vtable +0x48 (recon-mem): per-call-site summary.  Under the lock and a
// re-entrancy guard (+0xa1): when allocator context 8 can take 12 bytes per
// live record, group the live records by the string "%.50s:%d - %s"
// (short file, line, function) using its CRC-32 (sub_0c68770, seed 0); up to
// 128 distinct sites get a copy of the string (new[] in context 8) and a
// count.  Then the copies are freed again (free context 8 set first).
// UNRESOLVED: nothing is printed: the output of the summary (names[], counts[])
// was evidently compiled out of this build; only its side effects remain.
// The record walk ends at the bit array's end index (+0x88) like the other
// walks in this file.
void AllocationTracker::vf_48()
{
    if (m_reporting)
        return;
    Unk_SpinLockAcquire(&m_lock);

    uint64_t numUsed = 0;
    for (uint32_t w = 0; w < m_numWords; ++w)
        numUsed += (uint64_t)__builtin_popcountll(m_usedWords[w]);

    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    Unk_Allocator *pAllocator = sub_0c7d170(&ctx);
    // Allocator slot +0x80 = can-allocate(size, align); reached through the C view.
    typedef bool (*CanAllocateFn)(Unk_Allocator *self, uint32_t size, uint32_t align);
    if (pAllocator != NULL &&
        ((CanAllocateFn)pAllocator->vtbl->slot_50[6])(pAllocator, (uint32_t)numUsed * 12, 4)) {
        m_reporting = true;
        if ((uint32_t)numUsed != 0) {
            uint64_t    counts[128];
            uint32_t    hashes[128] = { 0 };
            char       *names[128];
            uint32_t    numSites = 0;
            char        line[300];
            memset(counts, 0, sizeof(counts));

            const uint32_t numWords = m_numWords;
            uint32_t w = 0;
            if (numWords != 0) {
                while (m_usedWords[w] == 0)
                    if (++w >= numWords)
                        goto walked;
                uint64_t rest = m_usedWords[w];
                uint64_t bit = rest & (0 - rest);
                rest ^= bit;
                uint64_t idx = BitIndex(w, bit);
                while (idx < m_maxEntries) {
                    const Unk_AllocRecord *rec = &m_records[idx];
                    const char *file = sub_0c86bc0(rec->file);
                    snprintf(line, sizeof(line), "%.50s:%d - %s", file, rec->line, sub_0c840c0(rec->func));
                    line[sizeof(line) - 1] = 0;
                    const uint32_t hash = sub_0c68770(line, 0);
                    uint32_t i;
                    for (i = 0; i < numSites; ++i)
                        if (hashes[i] == hash)
                            break;
                    if (i < numSites) {
                        counts[i]++;
                    } else if (numSites < 0x80) {
                        const uint32_t slot = numSites++;
                        const uint32_t len = (uint32_t)strlen(line) + 1;
                        Unk_AllocContext ctxNew;
                        ctxNew.field_00 = 8;
                        char *copy = (char *)sub_0c811e0(len, &ctxNew);
                        strncpy(copy, line, len);
                        names[slot] = copy;
                        hashes[slot] = hash;
                        counts[slot] = 1;
                    }
                    // Next set bit: rest of this word, then the next non-empty word,
                    // else the end index.
                    if (rest) {
                        bit = rest & (0 - rest);
                        rest ^= bit;
                        idx = BitIndex(w, bit);
                        continue;
                    }
                    for (;;) {
                        if (++w >= numWords) {
                            idx = m_numBits;
                            rest = 0;
                            break;
                        }
                        if (m_usedWords[w]) {
                            rest = m_usedWords[w];
                            bit = rest & (0 - rest);
                            rest ^= bit;
                            idx = BitIndex(w, bit);
                            break;
                        }
                    }
                }
            }
walked:
            (void)counts;
            for (uint32_t i = 0; i < numSites; ++i) {
                sub_0c7cfe0("", 0, "");
                Unk_AllocContext ctxFree;
                ctxFree.field_00 = 8;
                sub_0c7e290(&ctxFree);
                if (names[i])
                    sub_0c81070(names[i]);
            }
        }
        m_reporting = false;
    }
    Unk_SpinLockRelease(&m_lock);
}

// @func 0x00c76b50
// vtable +0x70: the tracker's name (+0x18).
const char *AllocationTracker::vf_70()
{
    return m_name;
}
