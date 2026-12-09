// shared/src/ailib/simple/simple-grid-hash.cpp (TU 703, 0x6de110..0x6df309, 24 functions).
// Reconstruction by o55-ailib-1.  Path from the assert strings.
//
// SimpleGridHash (class in unk/ailib.h): sparse grid on the x/z plane.  The cell size is the
// broadcast float g_15204e4 (8.0).  Cells come from a fixed pool (bit array m_usedCells) and
// are found through a corelib hash table (template code from '.\corelib/containers/hashtable.h',
// instantiated here with an identity hash) keyed by the Cantor pairing of the cell coordinates;
// cells with the same hash are chained through m_pNext.  Each cell holds a 512-bit member set.
// Queries OR the member sets of the cells overlapped by a circle into a caller bit set under a
// reader count (g_161f5b0).
//
// Names with image evidence (assert function names): InitNoLock, LookupCellInternalNoLock,
// FreeCellNoLock, GetMembersAtPositionAccumulateNoLock, GetMembersWithinRadiusWs, Insert
// (hashtable.h).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/startup.h"          // Unk_Allocator
#include "unk/corelib-memory.h"   // sub_0c7d290, sub_0c7d340
#include "unk/simd-vec.h"
#include "unk/ailib.h"

#define SIMPLE_GRID_HASH_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/simple/simple-grid-hash.cpp"
#define HASHTABLE_FILE        ".\\corelib/containers/hashtable.h"

// Table sizes: the first 160 primes (.rodata 0x110b450).
static const U32 s_primes[160] = {
    2,   3,   5,   7,   11,  13,  17,  19,  23,  29,  31,  37,  41,  43,  47,  53,  59,  61,  67,  71,
    73,  79,  83,  89,  97,  101, 103, 107, 109, 113, 127, 131, 137, 139, 149, 151, 157, 163, 167, 173,
    179, 181, 191, 193, 197, 199, 211, 223, 227, 229, 233, 239, 241, 251, 257, 263, 269, 271, 277, 281,
    283, 293, 307, 311, 313, 317, 331, 337, 347, 349, 353, 359, 367, 373, 379, 383, 389, 397, 401, 409,
    419, 421, 431, 433, 439, 443, 449, 457, 461, 463, 467, 479, 487, 491, 499, 503, 509, 521, 523, 541,
    547, 557, 563, 569, 571, 577, 587, 593, 599, 601, 607, 613, 617, 619, 631, 641, 643, 647, 653, 659,
    661, 673, 677, 683, 691, 701, 709, 719, 727, 733, 739, 743, 751, 757, 761, 769, 773, 787, 797, 809,
    811, 821, 823, 827, 829, 839, 853, 857, 859, 863, 877, 881, 883, 887, 907, 911, 919, 929, 937, 941,
};

Unk_GridVec g_1615580;   // cell size, set by InitNoLock

// floorf of lane 0 (roundss, mode 9 as the compiler lowers floorf).
static inline float FloorLane0(__m128 v)
{
    return _mm_cvtss_f32(_mm_round_ss(v, v, 9));
}

typedef uint32_t (*Unk_AllocatorQueryFn)(Unk_Allocator* self);   // vtable slot +0x90 (result unused)

// @func 0x006de110
// Name: 'InitNoLock' [string-evidence: assert function name].  The allocator queries around
// the allocations have unused results (compiled-out memory report).
void SimpleGridHash::InitNoLock(U32 maxCells)
{
    g_1615580 = Unk_GridVec(_mm_broadcast_ss(&g_15204e4));
    Unk_Allocator* pAlloc = sub_0c7d340();
    pAlloc->vtbl->slot_98(pAlloc);

    U32 target = (U32)(float)maxCells;
    U32 iPrime;
    for (iPrime = 0; iPrime < 160; iPrime++)
        if (s_primes[iPrime] >= target)
            break;
    RECON_ASSERT(iPrime < 160, "iPrime < ARRAY_ELEMENT_COUNT(s_primes)", SIMPLE_GRID_HASH_FILE, "InitNoLock", 0x3f);
    m_table.Init((I32)s_primes[iPrime], "", 0, "");

    U64 numBits = maxCells;
    U64 numWords = (numBits + 63) >> 6;
    U64* pWords = new U64[numWords];
    m_usedCells.m_pMemory = pWords;
    m_usedCells.m_maxBitCount = numBits;
    m_usedCells.m_numWords = (U32)numWords;
    m_usedCells.m_pWords = pWords;
    m_usedCells.m_roundedBitCount = (U32)numWords * 64;
    memset(pWords, 0, numWords * 8);

    m_cells = new Unk_GridCell[maxCells];
    m_numCellsAllocated = maxCells;

    pAlloc->vtbl->slot_98(pAlloc);
    ((Unk_AllocatorQueryFn)pAlloc->vtbl->slot_50[8])(pAlloc);
}

// @func 0x006de2a0 sym=_ZN17Unk_GridCellTable4InitEiPKcjS1_
// hashtable.h Init(numNodes, file, line, func): one block (align 16) holding round_up(numNodes,
// 16) + 1 bucket slots, then numNodes + 1 nodes; the extra node is the end sentinel.
void Unk_GridCellTable::Init(I32 numNodes, const char* file, U32 line, const char* func)
{
    m_initialized = false;
    const I64 numBuckets = ((I64)numNodes + 15) & ~(I64)15;
    const I64 bucketBytes = (I64)(I32)numBuckets * 8;
    const I64 nodesOffset = (bucketBytes + 8 + 15) & ~(I64)15;
    U8* mem = (U8*)sub_0c7d290((U32)numNodes * (U32)sizeof(Node) + (U32)nodesOffset + (U32)sizeof(Node),
                               0x10, file, line, func);
    if (!mem)
        return;
    m_buckets = (Node**)mem;
    Node* nodes = (Node*)(mem + (I32)nodesOffset);
    m_pDeadList = nodes;
    m_nodeSize = sizeof(Node);
    m_numNodes = numNodes;
    m_pNodes = nodes;
    m_pNodesEnd = nodes + numNodes;
    m_pMemory = mem;
    m_pBucketsEnd = (Node**)(mem + bucketBytes);
    m_numBuckets = (U32)numBuckets;
    *(Node**)(mem + bucketBytes) = m_pNodesEnd;
    Node* sentinel = m_buckets[(I32)m_numBuckets];
    m_pDeadList[numNodes].prev = sentinel;
    m_pDeadList[numNodes].next = sentinel;
    RelinkPool();
    memset(m_buckets, 0, (size_t)(I64)(I32)numBuckets * 8);
    m_initialized = true;
}

// @func 0x006de3e0
// Cell hash: Cantor pairing of the coordinates shifted by 0x5a82 (23170).
U32 sub_06de3e0(Unk_GridCellKey key)
{
    I64 x = (I64)key.m_x + 0x5a82;
    I64 z = (I64)key.m_z + 0x5a82;
    return (U32)((x + z) * (x + z + 1) / 2 + z);
}

// @func 0x006de420
// Name: 'LookupCellInternalNoLock' [string-evidence: assert function name].  Returns the cell
// of the key; with create, allocates and links a new one when absent.
Unk_GridCell* SimpleGridHash::LookupCellInternalNoLock(Unk_GridCellKey key, bool create)
{
    Unk_GridCell* pCell = NULL;
    Unk_GridCell* pPrev = NULL;
    U32 hash = sub_06de3e0(key);
    Unk_GridCellTable::Iter it = m_table.Find(hash);
    if (it.node != m_table.EndNode()) {
        pCell = it.node->value;
        while (pCell && !(pCell->m_key == key)) {
            pPrev = pCell;
            pCell = pCell->m_pNext;
        }
    }
    if (pCell == NULL && create) {
        pCell = AllocCellNoLock();
        if (pCell) {
            pCell->m_key = key;
            pCell->m_members.ClearAll();
            pCell->m_pNext = NULL;
            if (pPrev)
                pPrev->m_pNext = pCell;
            else
                m_table.Insert(hash, pCell, 1);
            return pCell;
        }
        RECON_ASSERTF(pCell, "pCell", SIMPLE_GRID_HASH_FILE, "LookupCellInternalNoLock", 0x9d,
                      "SimpleGridHash: Unable to allocate cell!");
        return NULL;
    }
    return pCell;
}

// @func 0x006de640
// INFERRED: takes the first free cell of the pool (NULL when full).
Unk_GridCell* SimpleGridHash::AllocCellNoLock()
{
    U64 iCell = m_usedCells.FindFirstClearBit();
    if (iCell == ~0ull)
        return NULL;
    m_usedCells.SetBit(iCell);
    return &m_cells[iCell];
}

// @func 0x006de6c0
// INFERRED: the cell of the key, NULL when absent.
Unk_GridCell* SimpleGridHash::LookupCellNoLock(Unk_GridCellKey key)
{
    Unk_GridCellTable::Iter it = m_table.Find(sub_06de3e0(key));
    if (it.node == m_table.EndNode())
        return NULL;
    Unk_GridCell* pCell = it.node->value;
    while (pCell) {
        if (pCell->m_key.m_x == key.m_x && pCell->m_key.m_z == key.m_z)
            break;
        pCell = pCell->m_pNext;
    }
    return pCell;
}

// @func 0x006de760
Unk_GridCell* SimpleGridHash::sub_06de760(Unk_GridCellKey key)
{
    return LookupCellInternalNoLock(key, true);
}

// @func 0x006de770
// Name: 'FreeCellNoLock' [string-evidence: assert function name].  Unlinks the cell from its
// hash chain (re-pointing or erasing the table entry) and returns it to the pool.
void SimpleGridHash::FreeCellNoLock(Unk_GridCell* pCell)
{
    if (!pCell)
        return;
    U32 hash = sub_06de3e0(pCell->m_key);
    Unk_GridCellTable::Iter it = m_table.Find(hash);
    Unk_GridCell* pPrev = NULL;
    for (Unk_GridCell* p = it.node->value; p && p != pCell; p = p->m_pNext)
        pPrev = p;
    if (pPrev)
        pPrev->m_pNext = pCell->m_pNext;
    else if (pCell->m_pNext)
        m_table.Insert(hash, pCell->m_pNext, 0);
    else
        m_table.Erase(it);
    pCell->m_pNext = NULL;

    I64 iCell = pCell - m_cells;
    RECON_ASSERT(m_numCellsAllocated == m_usedCells.GetMaxBitCount(),
                 "m_numCellsAllocated == m_usedCells.GetMaxBitCount()", SIMPLE_GRID_HASH_FILE, "FreeCellNoLock", 0xf9);
    RECON_ASSERT(iCell >= 0 && iCell < m_usedCells.GetMaxBitCount(),
                 "iCell >= 0 && iCell < m_usedCells.GetMaxBitCount()", SIMPLE_GRID_HASH_FILE, "FreeCellNoLock", 0xfa);
    m_usedCells.ClearBit(iCell);
}

// @func 0x006de950
// Cell of a world-space position: floor(x / size), floor(z / size).
Unk_GridCellKey sub_06de950(const Unk_GridVec& posWs)
{
    __m128 inv = UnkV_RecipNR(g_1615580.Get());
    __m128 p = posWs.Get();
    __m128 x = _mm_mul_ps(UnkV_Splat0(p), inv);
    __m128 z = _mm_mul_ps(UnkV_Splat2(p), inv);
    Unk_GridCellKey key;
    key.m_x = (I32)FloorLane0((x));
    key.m_z = (I32)FloorLane0((z));
    return key;
}

// @func 0x006de9b0
// World-space bounds of a cell: min = (x, 0, z, 0) * size, max = min + size.  INFERRED: the
// lane moves are written as the unpack operations the image performs.
void sub_06de9b0(Unk_GridCellKey key, Unk_GridVec* pMin, Unk_GridVec* pMax)
{
    __m128 size = g_1615580.Get();
    __m128 x = _mm_mul_ps(_mm_cvtepi32_ps(_mm_set1_epi32(key.m_x)), size);
    __m128 z = _mm_mul_ps(_mm_cvtepi32_ps(_mm_set1_epi32(key.m_z)), size);
    if (pMin)
        *pMin = Unk_GridVec(_mm_unpackhi_ps(_mm_unpackhi_ps(x, z), _mm_setzero_ps()));
    if (pMax)
        *pMax = Unk_GridVec(_mm_unpackhi_ps(_mm_unpackhi_ps(_mm_add_ps(x, size), _mm_add_ps(z, size)),
                                            _mm_setzero_ps()));
}

// @func 0x006dea20
// Cell size vector.
Unk_GridVec sub_06dea20()
{
    return g_1615580;
}

// @func 0x006dea40
// INFERRED: finds the cell of the key; optionally returns its pool index and pointer.
bool SimpleGridHash::FindCell(Unk_GridCellKey key, I32* pIndex, Unk_GridCell** ppCell)
{
    Unk_GridCell* pCell = LookupCellNoLock(key);
    if (!pCell)
        return false;
    if (pIndex)
        *pIndex = (I32)(pCell - m_cells);
    if (ppCell)
        *ppCell = pCell;
    return true;
}

// @func 0x006deb10
// INFERRED: moves a member from the cell of *pOldKey (if any) to the cell of newKey, freeing
// the old cell when it becomes empty.
void SimpleGridHash::MoveMember(I32 member, const Unk_GridCellKey* pOldKey, Unk_GridCellKey newKey)
{
    Unk_GridCell* pOld = NULL;
    if (pOldKey)
        pOld = LookupCellNoLock(*pOldKey);
    Unk_GridCell* pNew = LookupCellInternalNoLock(newKey, true);
    if (pOld && pOld == pNew)
        return;
    if (pOld) {
        pOld->m_members.ClearBit(member);
        if (pOld->m_members.AreAllBitsClear())
            FreeCellNoLock(pOld);
    }
    if (pNew)
        pNew->m_members.SetBit(member);
}

// @func 0x006deca0
// INFERRED: removes a member from the cell of the key, freeing the cell when it becomes empty.
void SimpleGridHash::RemoveMember(I32 member, Unk_GridCellKey key)
{
    Unk_GridCell* pCell = LookupCellNoLock(key);
    if (pCell) {
        pCell->m_members.ClearBit(member);
        if (pCell->m_members.AreAllBitsClear())
            FreeCellNoLock(pCell);
    }
}

// @func 0x006dede0
// INFERRED: frees every cell and empties the table.
void SimpleGridHash::ClearNoLock()
{
    m_usedCells.ClearAll();
    m_table.Clear();
}

// @func 0x006deec0
// Name: 'GetMembersAtPositionAccumulateNoLock' [string-evidence: assert function name].
void SimpleGridHash::GetMembersAtPositionAccumulateNoLock(Unk_GridCellKey key, Unk_GridMemberBits* pResultBits)
{
    RECON_ASSERT(pResultBits, "pResultBits", SIMPLE_GRID_HASH_FILE, "GetMembersAtPositionAccumulateNoLock", 0x162);
    Unk_GridCell* pCell = LookupCellNoLock(key);
    if (pCell)
        pResultBits->Or(pCell->m_members);
}

// Reader count: bit 63 is held by a writer.  INFERRED helpers (inlined).
static inline U64 Unk_AtomicCas(volatile U64* p, U64 expected, U64 desired)
{
    __atomic_compare_exchange_n(p, &expected, desired, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
    return expected;
}

static inline void Unk_GridReadLock(volatile U64* p)
{
    for (;;) {
        U64 v = *p & 0x7fffffffffffffffull;
        if (Unk_AtomicCas(p, v, v + 1) == v)
            break;
    }
    __builtin_ia32_lfence();
}

static inline void Unk_GridReadUnlock(volatile U64* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, 1);
}

// @func 0x006defd0
// Name: 'GetMembersWithinRadiusWs' [string-evidence: assert function name].  Members of every
// cell overlapped by the square of half-size radius around posWs (x/z plane).
void SimpleGridHash::GetMembersWithinRadiusWs(const Unk_GridVec& posWs, Unk_GridMemberBits* pResultBits, float radius)
{
    Unk_GridReadLock(&g_161f5b0);
    RECON_ASSERT(pResultBits, "pResultBits", SIMPLE_GRID_HASH_FILE, "GetMembersWithinRadiusWs", 0x170);
    pResultBits->ClearAll();

    __m128 r = _mm_set_ps(0.0f, radius, 0.0f, radius);
    __m128 p = posWs.Get();
    __m128 lo = _mm_sub_ps(p, r);
    __m128 hi = _mm_add_ps(r, p);
    __m128 inv = UnkV_RecipNR(g_1615580.Get());
    I32 z0 = (I32)FloorLane0((_mm_mul_ps(UnkV_Splat2(lo), inv)));
    I32 z1 = (I32)FloorLane0((_mm_mul_ps(UnkV_Splat2(hi), inv)));
    for (I32 z = z0; z <= z1; z++) {
        I32 x0 = (I32)FloorLane0((_mm_mul_ps(UnkV_Splat0(lo), inv)));
        I32 x1 = (I32)FloorLane0((_mm_mul_ps(UnkV_Splat0(hi), inv)));
        for (I32 x = x0; x <= x1; x++) {
            Unk_GridCellKey key = { x, z };
            GetMembersAtPositionAccumulateNoLock(key, pResultBits);
        }
    }
    Unk_GridReadUnlock(&g_161f5b0);
}

// @func 0x006df170
// Empty (called from 0xfda30).  UNRESOLVED: signature; likely compiled-out lock helpers.
void sub_06df170(void)
{
}

// @func 0x006df180
void sub_06df180(void)
{
}

// @func 0x006df190
void sub_06df190(void)
{
}

// @func 0x006df1a0
void sub_06df1a0(void)
{
}

// @func 0x006df1b0
void sub_06df1b0(void)
{
}

// @func 0x006df1c0
void sub_06df1c0(void)
{
}

// @func 0x006df1d0 sym=_ZN17Unk_GridCellTable6InsertEjRKP12Unk_GridCelli
// Name: 'Insert' [string-evidence: hashtable.h assert function name].  Existing key: mode 1
// returns end(), otherwise overwrites; a new node is pushed at the head of its bucket.
Unk_GridCellTable::Iter Unk_GridCellTable::Insert(U32 key, Unk_GridCell* const& value, int mode)
{
    Iter it = Find(key);
    if (it.node != EndNode()) {
        if (mode == 1)
            return End();
        it.node->key = key;
        it.node->value = value;
        return it;
    }
    Node** b = BucketFor(key);
    RECON_ASSERTF(m_pDeadList != NULL, "m_pDeadList != NULL", HASHTABLE_FILE, "Insert", 0x1b4, "Hash table overflow");
    Node* node = m_pDeadList;
    m_pDeadList = node->next;
    node->key = key;
    node->value = value;
    if (node != it.node) {
        node->prev = NULL;
        if (*b) {
            node->next = *b;
            (*b)->prev = node;
            *b = node;
        } else {
            *b = node;
            node->next = NULL;
        }
    }
    Iter r = { b, node };
    return r;
}
