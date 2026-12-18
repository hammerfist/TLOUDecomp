// Reconstruction of TU 1399 (0xbfd760..0xbfdf9d, 13 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/string-cache.cpp
//
// A string cache (vtable vt_14f2928): strings are copied once into a private buffer
// and found again by their 32-bit string id (StringToStringId(str, false), i.e. the
// StringId32 CRC, docs/structures/type-system.md section 3).  The id -> offset map is
// a corelib/containers/hashtable.h instance whose Init and Insert are emitted here.
// One global instance is reached through g_1524a70 + 0x50 by sub_0bfdd60, which
// duplicates strings into the cache when the current allocator is the one of
// allocator context 5, and onto the heap otherwise.
//
// Names with evidence: Cache (assert function name), Insert (hashtable.h assert),
// m_offset / m_cacheSize / m_pDeadList (assert expressions).  Everything else keeps
// placeholders; see src/include/unk/ndlib-util.h (TU 1399 section) for the layout.

#include <stdint.h>
#include <stddef.h>
#include <string.h>

#include "unk/corelib-memory.h"
#include "unk/hash.h"
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/util/string-cache.cpp";
static const char kHashTableFile[] = ".\\corelib/containers/hashtable.h";

// @func 0x00bfd760 sym=_ZL11sub_0bfd760PcmPKcz

// @func 0x00bfd820 sym=_ZL11sub_0bfd820PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bfd760, sub_0bfd820)

static inline uint32_t StringCacheBucket(uint32_t key, int32_t numBuckets)
{
    return sub_0c685e0(&key, 4, 0x811c9dc5u) % (uint32_t)numBuckets;
}

// This file-local lookup key represents the ID passed to the cache's hash function.
struct Unk_StringCacheKey {
    uint32_t id;
    Unk_StringCacheKey(uint32_t value) : id(value) {}
};

// Q14: hash and compare the same key object, reading the bucket count after hashing.
static inline Unk_StringCacheNode *FindCacheKey(const Unk_StringCacheTable& table, Unk_StringCacheKey key)
{
    uint32_t hash = sub_0c685e0(&key, sizeof(key), 0x811c9dc5u);
    int32_t bucket = (int32_t)(hash % (uint32_t)table.m_numBuckets);
    Unk_StringCacheNode *n = table.m_buckets[bucket];
    for (; n; n = n->next)
        if (n->key == key.id)
            return n;
    return table.m_buckets[table.m_numBuckets];
}

// Inlined hashtable find: the matching node, or the end (sentinel) node.
inline Unk_StringCacheNode *Unk_StringCacheTable::FindNode(uint32_t key) const
{
    Unk_StringCacheNode *n = m_buckets[(int32_t)StringCacheBucket(key, m_numBuckets)];
    for (; n; n = n->next)
        if (n->key == key)
            return n;
    return m_buckets[m_numBuckets];
}

// @func 0x00bfd940
// Constructor: empty table (bucket/dead-list pointers, bucket count and the
// initialised flag cleared) and no buffer.  m_cacheSize is not written.
Unk_StringCache::Unk_StringCache()
{
    m_table.m_numBuckets = 0;
    m_table.m_initialized = false;
    m_table.m_buckets = NULL;
    m_table.m_pDeadList = NULL;
    m_buffer = NULL;
    m_offset = 0;
    m_count = 0;
}

// @func 0x00bfd9a0 sym=_ZN15Unk_StringCacheD0Ev
// @func 0x00bfd970 sym=_ZN15Unk_StringCacheD2Ev
// Destructor (D1 0xbfd970, deleting D0 0xbfd9a0): frees the string buffer only;
// the table memory is not released (as in the image).
Unk_StringCache::~Unk_StringCache()
{
    if (m_buffer)
        delete[] m_buffer;
}

// @func 0x00bfd990
// Frees the string buffer without clearing the pointer (caller 0x7a5e00).
void Unk_StringCache::sub_0bfd990()
{
    if (m_buffer)
        delete[] m_buffer;
}

// @func 0x00bfd9e0
// Init: `totalBytes` is the budget for the table and the strings together.  The
// string buffer gets what remains after an estimate of the table size, rounded down
// to 16, minus 0x100 (INFERRED reading of the arithmetic), allocated with alignment
// 4.  The table is then initialised with the caller's file/line/function.
void Unk_StringCache::sub_0bfd9e0(int32_t numEntries, int32_t totalBytes,
                                  const char *file, uint32_t line, const char *func)
{
    uint32_t bucketBytes = ((uint32_t)numEntries * 8 + 0x78) & ~0x7fu;   // round_up(n,16)*8
    uint32_t rest = ((uint32_t)totalBytes - (uint32_t)numEntries * 0x18 - (bucketBytes | 8)) & ~0xfu;
    m_cacheSize = (int32_t)(rest - 0x100);
    m_offset = 0;
    m_buffer = (char *)sub_0c810b0((uint32_t)m_cacheSize, 4);
    m_table.Init(numEntries, file, line, func);
}

// @func 0x00bfda60
// hashtable.h Init(numNodes, file, line, func): one block (alignment 16) holding the
// bucket array (round_up(numNodes, 16) slots plus the end slot) and numNodes + 1
// nodes of 0x18 bytes; the extra node is the end sentinel linked to itself.  Name
// INFERRED (same code as tu_1501.cpp's Init, other node size).
void Unk_StringCacheTable::Init(int32_t numNodes, const char *file, uint32_t line, const char *func)
{
    m_initialized = false;
    const int64_t numBuckets = ((int64_t)numNodes + 15) & ~(int64_t)15;
    const int64_t bucketBytes = (int64_t)(int32_t)numBuckets * 8;
    const int64_t nodesOffset = (bucketBytes + 8 + 15) & ~(int64_t)15;

    uint8_t *mem = (uint8_t *)sub_0c7d290((uint32_t)numNodes * 0x18 + (uint32_t)nodesOffset + 0x18,
                                          0x10, file, line, func);
    if (!mem)
        return;

    m_buckets = (Unk_StringCacheNode **)mem;
    Unk_StringCacheNode *nodes = (Unk_StringCacheNode *)(mem + (int32_t)nodesOffset);
    m_pDeadList = nodes;
    m_nodeSize = 0x18;
    m_numNodes = numNodes;
    m_pNodes = nodes;
    m_pNodesEnd = nodes + numNodes;
    m_pMemory = mem;
    m_pBucketsEnd = (Unk_StringCacheNode **)(mem + bucketBytes);
    m_numBuckets = (int32_t)numBuckets;

    *(Unk_StringCacheNode **)(mem + bucketBytes) = m_pNodesEnd;
    Unk_StringCacheNode *sentinel = m_buckets[m_numBuckets];
    m_pDeadList[numNodes].prev = sentinel;
    m_pDeadList[numNodes].next = sentinel;

    nodes = m_pNodes;
    m_pDeadList = nodes;
    for (int32_t i = 0; i < numNodes; ++i) {
        nodes[i].next = &nodes[i + 1];
        nodes[i].prev = &nodes[i - 1];
    }
    nodes[0].prev = NULL;
    nodes[numNodes - 1].next = NULL;          // numNodes == 0 writes nodes[-1] as in the image
    memset(m_buckets, 0, (size_t)(int64_t)(int32_t)numBuckets * 8);
    m_initialized = true;
}

// @func 0x00bfdb90
// Lookup by string id: the cached string, or NULL.  No callers.
const char *Unk_StringCache::sub_0bfdb90(uint32_t sid) const
{
    Unk_StringCacheNode *n = FindCacheKey(m_table, sid);
    if (n == m_table.m_buckets[m_table.m_numBuckets])
        return NULL;
    return m_buffer + (uint32_t)n->value;
}

// @func 0x00bfdc00
// Cache(str): returns the cached copy of `str` (looked up by its string id), copying
// it into the buffer the first time.  Asserts when the buffer is full and then
// returns NULL.  14 callers ($cmd::loadlevel, $cmd::wantload, $cmd::loadactor ...).
char *Unk_StringCache::Cache(const char *str)
{
    uint32_t sid = StringToStringId(str, false);
    Unk_StringCacheNode *n = FindCacheKey(m_table, sid);
    if (n != m_table.m_buckets[m_table.m_numBuckets]) {
        char *p = m_buffer + (uint32_t)n->value;
        if (p)
            return p;
    }

    int32_t len = (int32_t)strlen(str) + 1;
    RECON_ASSERTF(m_offset + len < m_cacheSize, "m_offset + len < m_cacheSize", kThisFile,
                  "Cache", 0x43, "Ran out of space in the string cache with string '%s'!", str);
    if (m_offset + len >= m_cacheSize)
        return NULL;

    int32_t offset = m_offset;
    m_table.Insert(sid, offset, 0);
    char *p = m_buffer + m_offset;
    strcpy(p, str);
    m_offset += len;
    m_count++;
    return p;
}

// @func 0x00bfdd60
// Duplicates a string: into the global string cache (g_1524a70 + 0x50) when the
// current allocator is the allocator of context 5, otherwise onto the heap
// (operator new[]) after recording file/line/function via sub_0c7cfe0.  NULL for a
// NULL string or a full cache.  The cached copy is strcpy'd onto itself (as compiled).
// UNRESOLVED: what context 5 is.
char *sub_0bfdd60(const char *str, const char *file, uint32_t line, const char *func)
{
    if (str == NULL)
        return NULL;
    size_t len = strlen(str);
    char *p;
    Unk_Allocator *cur = sub_0c7d340();
    Unk_AllocContext ctx = { 5 };
    if (cur == sub_0c7d170(&ctx)) {
        Unk_StringCache *cache = *(Unk_StringCache **)((uint8_t *)&g_1524a70 + 0x50);
        p = cache->Cache(str);
        if (p == NULL)
            return NULL;
    } else {
        sub_0c7cfe0(file, line, func);
        p = new char[len + 1];
    }
    strcpy(p, str);
    return p;
}

// @func 0x00bfde10
// Returns 0 (no callers).  UNRESOLVED: return type.
int sub_0bfde10(void)
{
    return 0;
}

// @func 0x00bfde20
// hashtable.h Insert(key, value, mode) (function name from its assert).  When the
// key exists: mode 1 returns end() without change, otherwise the node's key and
// value are overwritten.  A new node comes from m_pDeadList (assert, message
// 'Hash table overflow', line 0x1b4; execution continues after the trap) and is
// pushed at the head of its bucket.
Unk_StringCacheIter Unk_StringCacheTable::Insert(uint32_t key, const int32_t &value, int32_t mode)
{
    Unk_StringCacheNode **b = &m_buckets[(int32_t)StringCacheBucket(key, m_numBuckets)];
    Unk_StringCacheNode *found = *b;
    for (; found; found = found->next)
        if (found->key == key)
            break;
    Unk_StringCacheNode *end = m_buckets[m_numBuckets];
    if (found && found != end) {
        if (mode == 1) {
            Unk_StringCacheIter r = { &m_buckets[m_numBuckets], end };
            return r;
        }
        found->key = key;
        found->value = value;
        Unk_StringCacheIter r = { b, found };
        return r;
    }

    b = &m_buckets[(int32_t)StringCacheBucket(key, m_numBuckets)];
    RECON_ASSERTF(m_pDeadList != NULL, "m_pDeadList != NULL", kHashTableFile,
                  "Insert", 0x1b4, "Hash table overflow");
    Unk_StringCacheNode *node = m_pDeadList;
    m_pDeadList = node->next;
    node->key = key;
    node->value = value;
    if (node == end) {                        // UNRESOLVED: only reachable with a corrupt pool
        Unk_StringCacheIter r = { b, end };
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
    Unk_StringCacheIter r = { b, node };
    return r;
}
