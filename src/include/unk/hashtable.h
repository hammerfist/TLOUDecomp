// Provisional template for the corelib hash table (original header
// '.\corelib/containers/hashtable.h', named by the assert in Insert, line 0x1b4).
// NOT an original header.  Owner: recon-script (layout taken from recon-f's
// Unk_HashTable_1501 in src/unsorted/tu_1501.cpp, which is the same container
// with an 8-byte key; that file keeps its own non-template copy).
//
// Layout (0x48 bytes) [V on TUs 1372 and 1501]:
//   +0x00 buckets (numBuckets + 1 slots; the extra slot holds the end sentinel)
//   +0x08 m_pDeadList (free node list)                                  [N]
//   +0x10 node size, +0x14 node count, +0x18 nodes, +0x20 nodes end,
//   +0x28 memory block, +0x30 &buckets[numBuckets], +0x3c numBuckets, +0x40 initialized
// Nodes: {next, prev, key, value}.  Hash: FNV-1a (sub_0c685e0, basis 0x811c9dc5)
// over sizeof(Key) bytes of the key, modulo numBuckets (unsigned).
#ifndef UNK_HASHTABLE_H
#define UNK_HASHTABLE_H

#include <stddef.h>
#include <stdint.h>

#include <string.h>

#include "unk/assert.h"
#include "unk/hash.h"
#include "unk/corelib-memory.h"   // sub_0c7d290

// Assert file string of the inlined Insert.  It depends on the directory the including TU
// was compiled from: '.\corelib/...' for shared/src TUs, '../../shared/src\corelib/...'
// for common/audio (vox-action.cpp 0x1cf73, vox-remap.cpp 0x2f773).  A TU defines
// UNK_HASHTABLE_H_FILE before including this header to select it (o55-caudio-1).
#ifndef UNK_HASHTABLE_H_FILE
#define UNK_HASHTABLE_H_FILE ".\\corelib/containers/hashtable.h"
#endif

template <typename T> struct Unk_IsStruct
{
    template <typename U> static char  Test(int U::*);
    template <typename U> static short Test(...);
    static const bool value = sizeof(Test<T>(0)) == sizeof(char);
};

// Q14: the key of a lookup sits in a one-member struct.  An integer key is hashed at its own
// address and compared through the same slot after the call, as in the original code
// [V 0x5edfa8, 0x5edfdd]; a struct key goes through the table's Hash, which some files replace.
template <typename Table, typename Key, bool IsStruct> struct Unk_HashKeySlot
{
    Key value;
    uint32_t Hash(const Table &) const { return sub_0c685e0(this, sizeof(Key), 0x811c9dc5u); }
};
template <typename Table, typename Key> struct Unk_HashKeySlot<Table, Key, true>
{
    Key value;
    uint32_t Hash(const Table &table) const { return table.Hash(value); }
};

template <typename Key, typename Value>
struct Unk_HashTable
{
    struct Node
    {
        Node *next;    // +0x00
        Node *prev;    // +0x08
        Key   key;     // +0x10
        Value value;   // +0x18 (for 4/8-byte keys)
    };
    struct Iter
    {
        Node **bucket;
        Node  *node;
    };

    Node   **m_buckets;     // +0x00
    Node    *m_pDeadList;   // +0x08
    uint32_t m_nodeSize;    // +0x10
    int32_t  m_numNodes;    // +0x14
    Node    *m_pNodes;      // +0x18
    Node    *m_pNodesEnd;   // +0x20
    void    *m_pMemory;     // +0x28
    Node   **m_pBucketsEnd; // +0x30
    uint32_t pad_38;
    uint32_t m_numBuckets;  // +0x3c
    bool     m_initialized; // +0x40 (IsInitialized)
    uint8_t  pad_41[7];

    uint32_t Hash(Key key) const { return sub_0c685e0(&key, sizeof(Key), 0x811c9dc5u); }
    Node **BucketFor(Key key) const { return &m_buckets[(int32_t)(Hash(key) % m_numBuckets)]; }
    Node *EndNode() const { return m_buckets[(int32_t)m_numBuckets]; }
    Iter End() const
    {
        Iter it = { &m_buckets[(int32_t)m_numBuckets], m_buckets[(int32_t)m_numBuckets] };
        return it;
    }
    // First element: the first non-empty bucket up to the end slot (inlined walks in
    // task-graph-mgr.cpp 0x834390, vox-action.cpp 0x1cd80).  INFERRED helper (o55-gspl-2).
    Iter Begin() const
    {
        Node **b = m_buckets;
        while (b != m_pBucketsEnd && *b == NULL)
            ++b;
        Iter it = { b, *b };
        return it;
    }
    Iter Find(Key key) const
    {
        const Unk_HashKeySlot<Unk_HashTable, Key, Unk_IsStruct<Key>::value> slot = { key };
        // Q14: the key is read back from the slot between the hash call and the bucket lookup.
        const uint32_t hash = slot.Hash(*this);
        const Key slotKey = slot.value;
        Node **b = &m_buckets[(int32_t)(hash % m_numBuckets)];
        for (Node *n = *b; n; n = n->next)
            if (n->key == slotKey) {
                Iter it = { b, n };
                return it;
            }
        return End();
    }
    // Iterator increment (erase() computes the next iterator; callers that drop
    // it still perform the bucket walk).
    static void Advance(Iter &it)
    {
        if (it.node && it.node->next) {
            it.node = it.node->next;
            return;
        }
        do
            it.node = *++it.bucket;
        while (!it.node);
    }
    // Unlink a node and return it to the dead list.
    void Erase(Iter it)
    {
        Iter next = it;
        Advance(next);
        (void)next;
        Node *node = it.node;
        Node *prev = node->prev;
        if (prev)
            prev->next = node->next;
        Node *nx = node->next;
        if (nx)
            nx->prev = prev;
        if (*it.bucket == node)
            *it.bucket = nx;
        node->next = m_pDeadList;
        m_pDeadList = node;
    }
    static int64_t RoundUp16(int64_t value) { return (value + 15) & ~(int64_t)15; }
    void RelinkPool()
    {
        Node *nodes = m_pNodes;
        m_pDeadList = nodes;
        const int32_t n = m_numNodes;
        for (int32_t i = 0; i < n; ++i) {
            nodes[i].next = &nodes[i + 1];
            nodes[i].prev = &nodes[i - 1];
        }
        nodes[0].prev = NULL;
        nodes[n - 1].next = NULL;
    }
    // Init(numNodes, file, line, func): one block (sub_0c7d290, align 16) holding
    // round_up(numNodes, 16) + 1 bucket slots, then numNodes + 1 nodes; the extra
    // node is the end sentinel (stored in the last bucket slot, linked to itself).
    void Init(int32_t numNodes, const char *file, uint32_t line, const char *func)
    {
        m_initialized = false;
        const int64_t numBuckets = RoundUp16(numNodes);
        const int64_t bucketBytes = (int64_t)(int32_t)numBuckets * 8;
        const int64_t nodesOffset = RoundUp16(bucketBytes + 8);
        uint8_t *mem = (uint8_t *)sub_0c7d290((uint32_t)numNodes * (uint32_t)sizeof(Node) +
                                              (uint32_t)nodesOffset + (uint32_t)sizeof(Node),
                                              0x10, file, line, func);
        if (!mem)
            return;
        m_buckets = (Node **)mem;
        Node *nodes = (Node *)(mem + (int32_t)nodesOffset);
        m_pDeadList = nodes;
        m_nodeSize = sizeof(Node);
        m_numNodes = numNodes;
        m_pNodes = nodes;
        m_pNodesEnd = nodes + numNodes;
        m_pMemory = mem;
        m_pBucketsEnd = (Node **)(mem + bucketBytes);
        m_numBuckets = (uint32_t)numBuckets;
        *(Node **)(mem + bucketBytes) = m_pNodesEnd;
        Node *sentinel = m_buckets[(int32_t)numBuckets];
        m_pDeadList[numNodes].prev = sentinel;
        m_pDeadList[numNodes].next = sentinel;
        // Q14: pointer walk plus a separate last index (-1 for an empty pool), as the original
        // computes them; RelinkPool's index loop gives the same list.
        Node *const pool = m_pNodes;
        m_pDeadList = pool;
        int32_t last = -1;
        if (numNodes != 0) {
            for (Node *n = pool; n != pool + numNodes; ++n) {
                n->next = n + 1;
                n->prev = n - 1;
            }
            last = numNodes - 1;
        }
        pool[0].prev = NULL;
        pool[last].next = NULL;
        memset(m_buckets, 0, (size_t)(int64_t)(int32_t)m_numBuckets * 8);
        m_initialized = true;
    }
    // Size of the block Init allocates for numNodes (same arithmetic as Init).  Used by the
    // memory-size queries of vox-action.cpp (0x1c5b0) and vox-remap.cpp (0x2ec00, folded to
    // a constant there).  INFERRED helper (o55-caudio-1).
    static int32_t AllocSize(int32_t numNodes)
    {
        const int64_t numBuckets = ((int64_t)numNodes + 15) & ~(int64_t)15;
        const int64_t bucketBytes = (int64_t)(int32_t)numBuckets * 8;
        const int64_t nodesOffset = (bucketBytes + 8 + 15) & ~(int64_t)15;
        return (int32_t)((uint32_t)numNodes * (uint32_t)sizeof(Node) + (uint32_t)nodesOffset +
                         (uint32_t)sizeof(Node));
    }
    // Insert(key, value, mode): existing key -> mode 1 returns end(), otherwise
    // overwrites.  A new node is pushed at the head of its bucket.
    Iter Insert(Key key, const Value &value, int mode)
    {
        const Unk_HashKeySlot<Unk_HashTable, Key, Unk_IsStruct<Key>::value> slot = { key };
        // A found node is reused; only a missing key takes a node from the dead list.  Both cases
        // share the stores below, and only a new node is linked [V 0x5f3ac4, 0x5f3b68].
        Iter it = Find(key);
        Node **b = it.bucket;
        Node *node = NULL;
        if (it.node != EndNode()) {
            if (mode == 1)
                return End();
            node = it.node;
        }
        if (!node) {
            b = &m_buckets[(int32_t)(slot.Hash(*this) % m_numBuckets)];
            RECON_ASSERTF(m_pDeadList != NULL, "m_pDeadList != NULL", UNK_HASHTABLE_H_FILE,
                          "Insert", 0x1b4, "Hash table overflow");
            node = m_pDeadList;
            m_pDeadList = node->next;
        }
        node->key = slot.value;
        node->value = value;
        if (node != it.node) {
            node->prev = NULL;
            if (Node *head = *b) {
                node->next = head;
                head->prev = node;
                *b = node;
            } else {
                *b = node;
                node->next = NULL;
            }
        }
        Iter r = { b, node };
        return r;
    }
    // Relocate(delta, lo, hi): shift every pointer inside [lo, hi) by delta (NULL stays NULL):
    // the links of all nodes (sentinel included), the bucket slots (walked from m_pMemory up to
    // and including the end slot), then the table's own pointers.  Out-of-line copy at 0x7f3a20
    // (movesequencer.cpp, <int32_t, void*>).  Name INFERRED (o55-gspl-2).
    template <typename T>
    static void RelocatePtr(T *&p, intptr_t delta, uintptr_t lo, uintptr_t hi)
    {
        char *q = (char *)p;
        if (q < (char *)hi && q >= (char *)lo && q)
            p = (T *)(q + delta);
    }
    void Relocate(intptr_t delta, uintptr_t lo, uintptr_t hi)
    {
        for (Node *n = m_pNodes; n <= m_pNodesEnd; ++n) {
            RelocatePtr(n->prev, delta, lo, hi);
            RelocatePtr(n->next, delta, lo, hi);
        }
        for (Node **b = (Node **)m_pMemory; b <= m_pBucketsEnd; ++b)
            RelocatePtr(*b, delta, lo, hi);
        RelocatePtr(m_buckets, delta, lo, hi);
        RelocatePtr(m_pDeadList, delta, lo, hi);
        RelocatePtr(m_pNodes, delta, lo, hi);
        RelocatePtr(m_pNodesEnd, delta, lo, hi);
        RelocatePtr(m_pMemory, delta, lo, hi);
        RelocatePtr(m_pBucketsEnd, delta, lo, hi);
    }
};

#endif // UNK_HASHTABLE_H
