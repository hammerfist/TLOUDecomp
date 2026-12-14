// Provisional declarations for the shared AI library (shared/src/ailib/, TUs 690-708):
// types used by more than one ailib TU or by the game AI (t1ps4/src/game/ai).
// NOT an original header.
//
// Owner: o55-ailib-1 (first author).  Others may append; do not reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_AILIB_H
#define UNK_AILIB_H

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // U8..U64, I32
#include "unk/game-object.h"   // Unk_CastJob, cast-job helpers
#include "unk/simd-vec.h"      // <x86intrin.h>
#include "unk/nav.h"           // Unk_MultiPathFindParams (Unk_PostPathfinder)

#include <string.h>

struct Unk_JobArray;           // corelib/job/job-system.h
struct Unk_JobHandle;          // unk/startup.h

// ---------------------------------------------------------------------------
// shared/src/ailib/posts/post-pathfinder.cpp (TU 701).  Object embedded in PostGenerator at
// +0x100 (0x8b0 bytes: PostGenerator's next member is at +0x9b0).  [V]
// ---------------------------------------------------------------------------
// Result of one kicked path read by GetResult (0x6dcea0).  0x1c bytes. [V]  Names placeholders.
struct Unk_PostPathResult
{
    struct Float4    // copied as one 16-byte block (trivially copyable 4 floats) [V]
    {
        float m_v[4];
    };
    float  m_00;     // +0x00 [V] results +0x444 (FLT_MAX without a path)
    Float4 m_04;     // +0x04 [V] results +0x430; without a path [0] = FLT_MAX, [2] = [3] = 0, [1] not written
    float  m_14;     // +0x14 [V] results +0x440 (FLT_MAX without a path)
    U32    m_flags;  // +0x18 [V] 0x10 path found; 0x40, 0x100000, 0x20, 0x40000, 0x08 from result bytes
};

// Typed layout of Unk_PostPathfinder (o55-ailib-2, TU 701).  Kept apart from the embedded
// storage type below because the project's Unk_Vec4 has a user default constructor: typing the
// member inside PostGenerator gives it a non-trivial (empty) constructor that changes the
// PostGenerator constructor's code (0x6d3e60).  The original class is one type.  UNRESOLVED.
struct Unk_PostPathfinderData
{
    Unk_MultiPathFindParams   m_params;           // +0x000 [V] (0x8a0 with tail padding)
    Unk_MultiPathFindResults* m_pResults;         // +0x8a0 [V] BeginMultiplePathFind result
    U32                       m_numKickedPaths;   // +0x8a8 [N] assert 'index < m_numKickedPaths'
    bool                      m_bInProgress;      // +0x8ac [N] assert '!m_bInProgress'

    void sub_06dbf40(const Unk_PathFindParams& params);   // [I] reset from search parameters
    void AddGoal(const Unk_Vec4& pos, Unk_NavId a, Unk_NavId b);   // 0x6dcd80 [N, inlined nav-mesh-util.h AddGoal]
    void sub_06dce30();                                   // [I] kick the path finds
    void GetResult(U32 index, Unk_PostPathResult* pOut) const;               // 0x6dcea0 [N]
    void GetResult(U32 index, const Unk_PathFindResults** ppOut) const;      // 0x6dd020 [N]
};
struct Unk_PostPathfinder
{
    U8 m_data[0x8b0];

    Unk_PostPathfinderData*       Data() { return (Unk_PostPathfinderData*)m_data; }
    const Unk_PostPathfinderData* Data() const { return (const Unk_PostPathfinderData*)m_data; }
};
void sub_06db220(Unk_PostPathfinder* p);   // constructor (ends by calling Clear) [V]
void sub_06db250(Unk_PostPathfinder* p);   // 'Clear' [N string-evidence, DB name]
void sub_06dce70(Unk_PostPathfinder* p);   // waits for the pending path find (+0x8a0), clears +0x8ac [I]

// ---------------------------------------------------------------------------
// shared/src/ailib/posts/post-generator.cpp (TU 696).  Abstract base of the post generators
// (cover-post-generator.cpp TU 258, search-post-generator.cpp TU 259).
// Class name [N]: assert message 'PostGenerator::KickBatch not allocated enough raycasts ...'.
// vtable 0x14d73c0 (18 slots, no RTTI); pure slots point at __cxa_pure_virtual.
// ---------------------------------------------------------------------------
class PostGenerator
{
public:
    // Job argument block (0x18 bytes, allocated with context 0xb by Kick). [V]
    struct JobArgs
    {
        PostGenerator* m_pGenerator;       // +0x00 [V]
        Unk_JobHandle* m_pProcessSignal;   // +0x08 [N] assert 'pJobArgs->m_pProcessSignal'
        U32            m_numRaycasts;      // +0x10 [V]
        bool           m_doPathfind;       // +0x14 [V]
    };

    explicit PostGenerator(I32 arg);       // 0x6d3e60
    ~PostGenerator();                      // 0x6d3ed0 (not in the vtable)

    virtual bool vf_00() = 0;              // +0x00 [V] called by Kick when not yet kicked; false aborts  [I] prepares for the kick
    virtual void vf_08() = 0;              // +0x08 [V] called by UpdateJob before posts are collected  [I] collects posts
    virtual U32  vf_10() = 0;              // +0x10 [V] raycasts wanted while posts are not collected
    virtual U32  NumRaycastsPerPost() = 0; // +0x18 [V] [I name] (assert local 'numRaycastsPerPost')
    virtual U32  NumPathfindsPerPost() = 0; // +0x20 [V] [N] assert '... < NumPathfindsPerPost()'
    virtual bool vf_28();   // +0x28 emitted at 0x22e5f0 (TU 258) [V]
    virtual void vf_30();                  // +0x30 0x6d4190 (empty)
    virtual U32  vf_38(U32 first, U32 count) = 0;  // +0x38 [V] kicks raycasts; returns the number kicked
    virtual void vf_40(U32 first, U32 count) = 0;  // +0x40 [V] consumes raycast results
    virtual bool vf_48(U32 index) = 0;     // +0x48 [V] kicks a path find; returns whether one is pending
    virtual void vf_50(U32 index) = 0;     // +0x50 [V] consumes a path-find result
    virtual void vf_58() = 0;              // +0x58 [V] called once all raycasts and path finds are done
    virtual bool vf_60(Process* pOwner) = 0; // +0x60 [V] debug selection test
    virtual bool vf_68(Process* pOwner) = 0; // +0x68 [V] debug selection test
    virtual void vf_70();   // +0x70 emitted at 0x22e600 (TU 258) [V]
    virtual void vf_78();                // +0x78 emitted at 0x22fb00 (TU 259)
    virtual void vf_80();                // +0x80 emitted at 0x22fb10 (TU 259)
    virtual void vf_88();                // +0x88 emitted at 0x22fb20 (TU 259)

    bool PreparedForKick() const { return m_bPreparedForKick; }   // [N] assert 'PreparedForKick()'
    bool Kicked() const { return m_bKicked; }                     // [N] assert 'Kicked()'
    bool CollectedPosts() const { return m_bCollectedPosts; }     // [N] assert 'CollectedPosts()'
    U32  GetNumRaycasts() { return m_numPosts * NumRaycastsPerPost(); }   // [N] assert text

    void UpdateJob(JobArgs* pJobArgs);                             // 0x6d3970
    void Reset();                                                  // 0x6d3ba0
    void KickBatch(U32 numRaycasts, bool doPathfind);              // 0x6d3bf0
    void sub_06d3d60();
    bool sub_06d3df0();
    void sub_06d3e40();
    void sub_06d3f10();
    void sub_06d3f30(U32 numPosts);
    U32  sub_06d3f40();
    bool Kick(Unk_JobArray* pJobArray, Unk_JobHandle* pCounter, Unk_JobHandle* pProcessSignal,
              I32 numAllowedRaycasts, bool allowPathfind, U32* pOutNumRaycasts, bool* pOutDoPathfind);   // 0x6d3f60

    // +0x00 vptr
    bool               m_bit0 : 1;              // +0x08 bit 0 [V] set by the constructor; Kick wants no raycasts while clear
    bool               m_bPreparedForKick : 1;  // +0x08 bit 1 [N] assert 'm_bPreparedForKick'
    bool               m_bKicked : 1;           // +0x08 bit 2 [V] set by Kick on success
    bool               m_bCollectedPosts : 1;   // +0x08 bit 3 [V] set by sub_06d3f30
    bool               m_bAbort;                // +0x09 [V] set by sub_06d3f10; UpdateJob then resets
    bool               m_0a;                    // +0x0a [V] zeroed by the constructor only
    U32                m_numPosts;              // +0x0c [V] set by sub_06d3f30
    U32                m_numPendingRaycasts;    // +0x10 [V] result of vf_38
    U32                m_nextRaycastIndex;      // +0x14 [N] assert 'm_nextRaycastIndex + numRaycasts <= ...'
    bool               m_bPathfindPending;      // +0x18 [V] result of vf_48
    U32                m_nextPathfindIndex;     // +0x1c [N] assert 'm_nextPathfindIndex < ...'
    I32                m_finishedTime;          // +0x20 [V] clock frame when the last batch finished; 0xc0000000 after an abort
    U8                 pad_24[0x30 - 0x24];
    U8                 m_castJob[0xd0];         // +0x30 [V] cast job (ctor sub_0935bc0, dtor sub_0927c10)
    Unk_PostPathfinder m_pathfinder;            // +0x100 [V]
    I32                m_9b0;                   // +0x9b0 [V] constructor argument
    U8                 pad_9b4[0x1a00 - 0x9b4];
    U8                 m_1a00;                  // +0x1a00 [V] read/written by the inline slots +0x28/+0x70
};

// Formats into a 32-byte buffer (vsnprintf(buf, 0x20, fmt, ...)); 0x6d42a0, emitted in TU 696 and
// called from four other TUs (likely an inline fixed-string helper).  UNRESOLVED: return type
// (void or the vsnprintf result; load-registry.cpp declares a private char* copy).
void sub_06d42a0(char* buf, const char* fmt, ...);

// ---------------------------------------------------------------------------
// shared/src/ailib/posts/analyzed-post-set.cpp (TU 708) / analyzed-post-set.h (assert path
// '.\ailib/posts/analyzed-post-set.h').  Used by TU 695 (0x6d2c80, 0x6d3810).
// ---------------------------------------------------------------------------
// Per-criterion score table: two float arrays of criteriaCount * postCount entries.  Member
// names from assert text [N]; class name placeholder.  0x1c bytes of data.
struct Unk_PostCriterionScores
{
    enum { kMaxNumPosts = 40 };          // [N] assert 'postCount <= kMaxNumPosts' (cmp 0x29)

    float* m_aCriterionNorm;             // +0x00 [N]
    float* m_aCriterionRaw;              // +0x08 [N]
    U32    m_size;                       // +0x10 [N]
    U32    m_postCount;                  // +0x14 [N]
    U32    m_criteriaCount;              // +0x18 [N]

    void Allocate(U32 postCount, U32 criteriaCount);          // 0x6e2120 [N]
    void sub_06e2310();
    void sub_06e2320();
    U32  GetCriterionScoreIndex(U32 iPost, U32 iCriterion);   // 0x6e2360 [N]
};

// Accumulated score per post and the posts sorted by it.  m_postCount [N] from the inline
// GetAccumScore in analyzed-post-set.h (0x6e26a0); other names placeholders.  0x100 bytes.
struct Unk_PostScoreSet
{
    float m_accumScore[40];   // +0x00 [V] cleared by sub_06e2480; read as GetAccumScore(iPost)
    U32   m_postCount;        // +0xa0 [N]
    U32   m_numSorted;        // +0xa4 [V]
    int8_t m_rank[40];        // +0xa8 [V] rank of each post (-1 none)
    int8_t m_sorted[40];       // +0xd0 [V] post indices, best score first (-1 none)
    U64   m_validBits;        // +0xf8 [V] one bit per post

    void sub_06e2440();
    void sub_06e2460(U32 postCount);
    void sub_06e2480();
    void sub_06e2530(const void* pLimitOwner);   // reads a byte at +0x1040 of the argument
};

// ---------------------------------------------------------------------------
// shared/src/ailib/simple/simple-grid-hash.cpp (TU 703).  SimpleGridHash [N] (assert message
// 'SimpleGridHash: Unable to allocate cell!'): a sparse grid of cells on the x/z plane; each
// cell holds a 512-bit member set.  Cells are found through a corelib hash table keyed by the
// Cantor pairing of the cell coordinates; colliding cells are chained.  Callers: TU 704
// (0x6df310..0x6dfda0) and the game (0xfd3e0, 0xfeca0, 0xfda30).
// ---------------------------------------------------------------------------
// Cell coordinates (x, z), passed and returned in one register. [V]
struct Unk_GridCellKey
{
    I32 m_x;   // +0x00
    I32 m_z;   // +0x04
};
static inline bool operator==(const Unk_GridCellKey& a, const Unk_GridCellKey& b)
{
    return a.m_x == b.m_x && a.m_z == b.m_z;
}

// Four floats, 4-byte aligned (copied with vmovups) and returned through a hidden pointer, so
// not trivially copyable.  UNRESOLVED: original vector class. [V]
struct Unk_GridVec
{
    float m_v[4];
    Unk_GridVec() {}
    Unk_GridVec(__m128 v) { _mm_storeu_ps(m_v, v); }
    Unk_GridVec(const Unk_GridVec& o) { _mm_storeu_ps(m_v, _mm_loadu_ps(o.m_v)); }
    Unk_GridVec& operator=(const Unk_GridVec& o) { _mm_storeu_ps(m_v, _mm_loadu_ps(o.m_v)); return *this; }
    __m128 Get() const { return _mm_loadu_ps(m_v); }
};

// 512-bit member set (cell contents and query results; ORed and cleared as two 32-byte
// halves). [V]  UNRESOLVED: original bit-array class.
struct Unk_GridMemberBits
{
    U64 m_words[8];

    void ClearAll() { __builtin_memset(m_words, 0, sizeof(m_words)); }   // [I] one 64-byte clear
    void SetBit(U64 i) { m_words[i >> 6] |= 1ull << (i & 63); }
    void ClearBit(U64 i) { m_words[i >> 6] &= ~(1ull << (i & 63)); }
    bool AreAllBitsClear() const
    {
        int numClear = 0;
        for (int i = 0; i < 8; i++)
            numClear += m_words[i] == 0;
        return numClear == 8;
    }
    void Or(const Unk_GridMemberBits& o)
    {
        for (int i = 0; i < 8; i++)
            m_words[i] |= o.m_words[i];
    }
};

// 0x50 bytes. [V]
struct Unk_GridCell
{
    Unk_GridMemberBits m_members;   // +0x00 one bit per member
    Unk_GridCellKey    m_key;       // +0x40
    Unk_GridCell*      m_pNext;     // +0x48 next cell with the same hash

    Unk_GridCell() { m_members.ClearAll(); }
};

// corelib hash table ('.\corelib/containers/hashtable.h', same layout and code as
// Unk_HashTable in unk/hashtable.h) instantiated with a U32 key whose hash is the key itself
// (no FNV call), so it cannot reuse that template.  0x48 bytes. [V]
struct Unk_GridCellTable
{
    struct Node
    {
        Node*         next;    // +0x00
        Node*         prev;    // +0x08
        U32           key;     // +0x10
        Unk_GridCell* value;   // +0x18
    };
    struct Iter
    {
        Node** bucket;
        Node*  node;
    };

    Node**   m_buckets;     // +0x00
    Node*    m_pDeadList;   // +0x08 [N]
    U32      m_nodeSize;    // +0x10
    I32      m_numNodes;    // +0x14
    Node*    m_pNodes;      // +0x18
    Node*    m_pNodesEnd;   // +0x20
    void*    m_pMemory;     // +0x28
    Node**   m_pBucketsEnd; // +0x30
    U32      pad_38;
    U32      m_numBuckets;  // +0x3c
    bool     m_initialized; // +0x40
    U8       pad_41[7];

    Node** BucketFor(U32 key) const { return &m_buckets[(I32)(key % m_numBuckets)]; }
    Node*  EndNode() const { return m_buckets[(I32)m_numBuckets]; }
    Iter End() const
    {
        Iter it = { &m_buckets[(I32)m_numBuckets], m_buckets[(I32)m_numBuckets] };
        return it;
    }
    Iter Begin() const
    {
        Node** b = m_buckets;
        while (b != m_pBucketsEnd && *b == NULL)
            ++b;
        Iter it = { b, *b };
        return it;
    }
    Iter Find(U32 key) const
    {
        Node** b = BucketFor(key);
        for (Node* n = *b; n; n = n->next)
            if (n->key == key) {
                Iter it = { b, n };
                return it;
            }
        return End();
    }
    static void Advance(Iter& it)
    {
        if (it.node && it.node->next) {
            it.node = it.node->next;
            return;
        }
        do
            it.node = *++it.bucket;
        while (!it.node);
    }
    void Erase(Iter it)
    {
        Iter next = it;
        Advance(next);
        (void)next;
        Node* node = it.node;
        Node* prev = node->prev;
        if (prev)
            prev->next = node->next;
        Node* nx = node->next;
        if (nx)
            nx->prev = prev;
        if (*it.bucket == node)
            *it.bucket = nx;
        node->next = m_pDeadList;
        m_pDeadList = node;
    }
    void RelinkPool()
    {
        Node* nodes = m_pNodes;
        m_pDeadList = nodes;
        const I32 n = m_numNodes;
        for (I32 i = 0; i < n; ++i) {
            nodes[i].next = &nodes[i + 1];
            nodes[i].prev = &nodes[i - 1];
        }
        nodes[0].prev = NULL;
        nodes[n - 1].next = NULL;
    }
    __attribute__((always_inline)) void Clear()
    {
        Iter it = Begin();
        Node* end = EndNode();
        while (it.node != end)
            Advance(it);
        RelinkPool();
        memset(m_buckets, 0, (size_t)(I64)(I32)m_numBuckets * 8);
    }
    void Init(I32 numNodes, const char* file, U32 line, const char* func);   // 0x6de2a0
    Iter Insert(U32 key, Unk_GridCell* const& value, int mode);           // 0x6df1d0 [N] 'Insert'
};

// Bit array of the used cells ('m_usedCells.GetMaxBitCount()' [N]). [V]
struct Unk_GridBitArray
{
    U64* m_pMemory;          // +0x00 (grid +0x50)
    U64* m_pWords;           // +0x08 (grid +0x58)
    U32  m_numWords;         // +0x10 (grid +0x60)
    U32  pad_14;
    U64  m_maxBitCount;      // +0x18 (grid +0x68)
    U64  m_roundedBitCount;  // +0x20 (grid +0x70) numWords * 64

    U32  GetMaxBitCount() const { return (U32)m_maxBitCount; }   // [N] (read as 32 bits)
    void SetBit(U64 i) { m_pWords[i >> 6] |= 1ull << (i & 63); }
    void ClearBit(U64 i) { m_pWords[i >> 6] &= ~(1ull << (i & 63)); }
    void ClearAll() { memset(m_pWords, 0, (U64)m_numWords * 8); }
    U64  FindFirstClearBit() const
    {
        for (U64 w = 0; w < m_numWords; w++) {
            U64 bits = m_pWords[w];
            U64 lowestClear = ~bits & (bits + 1);
            if (lowestClear)
                return ((w << 6) | 63) - (U64)__builtin_clzll(lowestClear);
        }
        return ~0ull;
    }
};

class SimpleGridHash
{
public:
    void          InitNoLock(U32 maxCells);                                   // 0x6de110 [N]
    Unk_GridCell* LookupCellInternalNoLock(Unk_GridCellKey key, bool create); // 0x6de420 [N]
    Unk_GridCell* AllocCellNoLock();                                          // 0x6de640
    Unk_GridCell* LookupCellNoLock(Unk_GridCellKey key);                      // 0x6de6c0
    Unk_GridCell* sub_06de760(Unk_GridCellKey key);
    void          FreeCellNoLock(Unk_GridCell* pCell);                        // 0x6de770 [N]
    bool          FindCell(Unk_GridCellKey key, I32* pIndex, Unk_GridCell** ppCell);   // 0x6dea40
    void          MoveMember(I32 member, const Unk_GridCellKey* pOldKey, Unk_GridCellKey newKey);   // 0x6deb10
    void          RemoveMember(I32 member, Unk_GridCellKey key);              // 0x6deca0
    void          ClearNoLock();                                              // 0x6dede0
    void          GetMembersAtPositionAccumulateNoLock(Unk_GridCellKey key, Unk_GridMemberBits* pResultBits);   // 0x6deec0 [N]
    void          GetMembersWithinRadiusWs(const Unk_GridVec& posWs, Unk_GridMemberBits* pResultBits, float radius);   // 0x6defd0 [N]

    Unk_GridCellTable m_table;               // +0x00
    Unk_GridCell*     m_cells;               // +0x48 [V] new[] of maxCells cells
    Unk_GridBitArray  m_usedCells;           // +0x50 [N]
    U32               m_numCellsAllocated;   // +0x78 [N]
};

U32             sub_06de3e0(Unk_GridCellKey key);   // hash: Cantor pairing of (x + 0x5a82, z + 0x5a82)
Unk_GridCellKey sub_06de950(const Unk_GridVec& posWs);
void            sub_06de9b0(Unk_GridCellKey key, Unk_GridVec* pMin, Unk_GridVec* pMax);
Unk_GridVec     sub_06dea20();

extern float       g_15204e4;   // .data, 8.0: grid cell size (broadcast into g_1615580 by InitNoLock)
extern Unk_GridVec g_1615580;   // .bss: cell size vector
extern volatile U64 g_161f5b0;  // .bss: reader count (bit 63: writer) guarding the grid. UNRESOLVED owner

// ---------------------------------------------------------------------------
// shared/src/ailib/util/potential-targets.cpp (TU 707, o55-ailib-2).  The list of game objects
// the AI may target: a character-manager listener (vtable 0x14d74a0, 2 slots) that keeps a
// handle and a cached record per registered character.  Singleton s_pAiPotentialTargets
// (g_161f5c0) [N assert 's_pAiPotentialTargets == NULL' in 'Init'].  Class name placeholder.
// ---------------------------------------------------------------------------
// Process handle {record, id}.  Copies are 12 bytes (+0x08 dword, +0x00 qword) that the compiler
// treats as aliasing everything: a trivially copyable but non-POD (user constructors) class, whose
// assignment copies only the data size.  UNRESOLVED: original handle class.  [V]
struct Unk_AiProcessHandle
{
    Unk_ProcessHandleRec* m_pRec;   // +0x00
    U32                   m_id;     // +0x08 Process +0x8c

    Unk_AiProcessHandle() : m_pRec(NULL), m_id(0) {}
    Unk_AiProcessHandle(Process* p) : m_pRec(p ? p->m_pHandle : NULL), m_id(p ? p->field_8c : 0) {}
    Unk_AiProcessHandle(Unk_ProcessHandleRec* pRec, U32 id) : m_pRec(pRec), m_id(id) {}
    bool operator==(const Unk_AiProcessHandle& o) const { return m_pRec == o.m_pRec && m_id == o.m_id; }
    Process* ToProcess() const { return Unk_ProcessFromHandle(m_pRec, m_id); }
};

// Vector as the potential-target code copies it: 16-byte aligned storage (the 0x70-byte record
// stride needs it) but every load and store unaligned (vmovups).  UNRESOLVED: original vector
// class (possibly the same as Unk_GridVec).  [V]
struct __attribute__((aligned(16))) Unk_AiVec4
{
    float m_v[4];
    Unk_AiVec4() {}
    Unk_AiVec4(__m128 v) { _mm_storeu_ps(m_v, v); }
    Unk_AiVec4(const Unk_AiVec4& o) { _mm_storeu_ps(m_v, _mm_loadu_ps(o.m_v)); }
    Unk_AiVec4& operator=(const Unk_AiVec4& o) { _mm_storeu_ps(m_v, _mm_loadu_ps(o.m_v)); return *this; }
    __m128 Get() const { return _mm_loadu_ps(m_v); }
};

// Cached state of one potential target, refreshed by sub_06e0de0.  0x70 bytes. [V]
struct Unk_PotentialTarget
{
    enum
    {
        kValid        = 0x01,   // [V] set once the handle resolved
        kFlag02       = 0x02,   // [V] Character slot +0x6c0 answer (dead [I])
        kCharacter    = 0x04,   // [V] the object is a Character
        kFlag08       = 0x08,   // [V] not a nav character and Process +0x30 == 0xa5a63e9b
        kNavCharacter = 0x10,   // [V] sub_06d1ed0 cast succeeded
        kFlag20       = 0x20,   // [V] Character +0x494 bit 1
    };

    Unk_AiVec4          m_sphere;      // +0x00 [V] centre xyz, radius w
    Unk_AiVec4          m_locPosWs;    // +0x10 [V] object world locator: position
    Unk_AiVec4          m_locRotWs;    // +0x20 [V] and rotation
    Unk_AiVec4          m_navPos;      // +0x30 [V] nav characters: parent space applied to sub_08695f0
    Unk_AiProcessHandle m_hTarget;     // +0x40 [V] process returned by nav-character slot +0xb90
    Unk_AiVec4          m_targetPos;   // +0x50 [V] its world position (zero without one)
    U32                 m_processId;   // +0x60 [V] Process +0x8c
    U8                  m_faction;     // +0x64 [V] NdGameObject +0x178 (0xff by default)
    union                              // +0x65 [V] k* bits above.  Written as bit-fields (separate
    {                                  //   read-modify-write stores that alias other byte loads),
        U8 m_flags;                    //   read as a whole byte by the queries.  [I] layout
        struct
        {
            U8 m_valid : 1;
            U8 m_flag02 : 1;
            U8 m_character : 1;
            U8 m_flag08 : 1;
            U8 m_navCharacter : 1;
            U8 m_flag20 : 1;
        } m_bits;
    };

    Unk_PotentialTarget() : m_faction(0xff), m_flags(0) {}
};

class Unk_PotentialTargets : public Unk_CharacterListener
{
public:
    explicit Unk_PotentialTargets(U32 maxTargets);                        // 0x6e09b0
    virtual void OnRegister(Process* pChar);                              // +0x00 0x6e2100 -> sub_06e0a90
    virtual void OnUnRegister(Process* pChar);                            // +0x08 0x6e2110 -> sub_06e0c20

    static void Init(U32 maxTargets);                                     // 0x6e1fa0 [N]
    void sub_06e0a90(Process* p);                                         // add
    void sub_06e0c20(Process* p);                                         // remove
    void sub_06e0de0(U32 index);                                          // refresh one record
    void sub_06e1110();                                                   // refresh all records
    U32  sub_06e1150(Process* p) const;                                   // index of p, m_maxTargets if absent
    U32  sub_06e11a0(const Unk_AiVec4& sphere, U8* pOut, U32 maxOut, U8 mask, U8 want) const;
    U32  sub_06e1260(const Unk_AiVec4& a, const Unk_AiVec4& b, U8* pOut, U32 maxOut, U8 mask, U8 want,
                     float radius) const;
    U32  sub_06e13f0(const U8* pIndices, U32 numIndices, Unk_AiProcessHandle* pOut, U32 maxOut, U8 faction) const;
    U32  sub_06e14f0(const U8* pIndices, U32 numIndices, Unk_AiProcessHandle* pOut, U32 maxOut, U8 faction) const;
    U32  sub_06e15f0(const Unk_AiVec4& sphere, Unk_AiProcessHandle* pOut, U32 maxOut, U8 faction) const;
    U32  sub_06e1800(const Unk_AiVec4& sphere, Unk_AiProcessHandle* pOut, U32 maxOut) const;
    U32  sub_06e1810(const Unk_AiVec4& sphere, Unk_AiProcessHandle* pOut, U32 maxOut, U8 faction) const;
    U32  sub_06e1a20(const Unk_AiVec4& a, const Unk_AiVec4& b, Unk_AiProcessHandle* pOut, U32 maxOut,
                     float radius) const;
    U32  sub_06e1a30(const Unk_AiVec4& a, const Unk_AiVec4& b, Unk_AiProcessHandle* pOut, U32 maxOut,
                     U8 faction, float radius) const;
    void sub_06e1d10();                                                   // drop dead handles, debug pass

    void RemoveAt(I32 i)   // [I] inlined in sub_06e0c20 and sub_06e1d10
    {
        m_numTargets--;
        m_pHandles[i] = m_pHandles[m_numTargets];
        m_pTargets[i] = m_pTargets[m_numTargets];
        m_pHandles[m_numTargets] = Unk_AiProcessHandle();
        m_pTargets[m_numTargets].m_flags = 0;
    }

    // +0x00 vptr, +0x08 m_pNext, +0x10 m_pPrev (Unk_CharacterListener)
    Unk_AiProcessHandle* m_pHandles;     // +0x18 [V] new[] of m_maxTargets
    Unk_PotentialTarget* m_pTargets;     // +0x20 [V] new[] of m_maxTargets
    U32                  m_numTargets;   // +0x28 [V]
    U32                  m_maxTargets;   // +0x2c [V] constructor argument
};
extern Unk_PotentialTargets* g_161f5c0;   // s_pAiPotentialTargets [N]
extern U8 g_1520460[];                    // .data debug switches; byte +0xb enables the sub_06e1d10 debug pass. UNRESOLVED owner

// TU 691 (ailib, no path): checked cast through type record g_1614ff0 (NULL-safe).  Callers treat
// the result as a nav character (sub_0870f40 / sub_08695f0, slot +0xb90).  [V] [I role]
Process* sub_06d1ed0(Process* p);

// TU 691 (src/unsorted/tu_0691.cpp; appended by o55-gunk-5): the AiCharacter type record
// (name "AiCharacter", parent "NavCharacter", built by the TU's static initialiser 0x6d2160) and
// the first of the two identical checked casts through it (caller 0x469eb0).  [V]
struct Unk_TypeRecord;                  // unk/ndlib-util.h
extern Unk_TypeRecord g_1614ff0;        // AiCharacter type record
Process* sub_06d1e90(Process* p);

// ---------------------------------------------------------------------------
// Appended by o55-gunk-6 (TU 702, src/unsorted/tu_0702.cpp: AI post debug menu).
// ---------------------------------------------------------------------------
// Post set copied by 0x6ddf00 and read by sub_06dabf0 (TU 699): structure of arrays of 40 posts
// (kMaxNumPosts, analyzed-post-set.h).  0x104c bytes at least.  Names placeholders. [V]
struct Unk_AiPostSet
{
    struct Float4   // copied as one 16-byte block [V]
    {
        float m_v[4];
    };
    Float4 m_000[40];   // +0x000 [V] copied with vmovups
    Float4 m_280[40];   // +0x280 [V]
    Float4 m_500[40];   // +0x500 [V]
    Float4 m_780[40];   // +0x780 [V]
    U32    m_a00[40];   // +0xa00 [V]
    float  m_aa0[40];   // +0xaa0 [V] float: see Unk_AiPostRef +0x18..+0x30 [I]
    float  m_b40[40];   // +0xb40 [V]
    float  m_be0[40];   // +0xbe0 [V]
    float  m_c80[40];   // +0xc80 [V]
    float  m_d20[40];   // +0xd20 [V]
    float  m_dc0[40];   // +0xdc0 [V]
    float  m_e60[40];   // +0xe60 [V]
    U32    m_f00[40];   // +0xf00 [V]
    U32    m_fa0[40];   // +0xfa0 [V]
    U8     m_count;     // +0x1040 [V] number of posts (also read by Unk_PostScoreSet::sub_06e2530)
    U32    m_1044;      // +0x1044 [V] copied as 32 bits; sub_06dabf0 reads the low 16 bits
    U8     m_1048;      // +0x1048 [V]
};

// One post taken out of an Unk_AiPostSet by sub_06dabf0 (TU 699).  0x40 bytes. [V]
// UNRESOLVED: 0x6ddf00 keeps its stack copy at a 16-byte aligned slot, yet every store to +0x00
// (here and in g_15204a0) is vmovups; declared 4-byte aligned, which matches the stores.
struct Unk_AiPostRef
{
    Unk_AiPostSet::Float4 m_00;   // +0x00 [V] from set +0x000[i]; compared by distance in sub_06dad20
    U32   m_10;                   // +0x10 [V] from set +0xa00[i]; -1 when reset
    float m_14;                   // +0x14 [V] float argument of sub_06dabf0 (vmovss)
    float m_18;                   // +0x18 [V] set +0xaa0[i].  +0x14..+0x33 are float: the TU 702 reset
    float m_1c;                   //   zeroes them in one 32-byte store apart from the integer +0x10 and
    float m_20;                   //   +0x34 stores (clang merges stores of one type only).  [I] types
    float m_24;                   // +0x24 [V] set +0xc80[i]
    float m_28;                   // +0x28 [V] set +0xd20[i]
    float m_2c;                   // +0x2c [V] set +0xdc0[i]
    float m_30;                   // +0x30 [V] set +0xe60[i]
    U32   m_34;                   // +0x34 [V] set +0xf00[i]
    I16   m_38;                   // +0x38 [V] kind (set +0x1044): -1 none, 0 compare position, 1 compare m_10
    I16   m_3a;                   // +0x3a [V] I16 argument of sub_06dabf0
    U32   m_3c;                   // +0x3c [V] set +0xfa0[i]
};
// TU 699 (no path, unreconstructed).  Prototypes from abi and the TU 702 call sites. [V] [I roles]
bool sub_06dab00(const Unk_AiPostRef* p);                    // valid (kind 1: sub_0898540 lookup of +0x10)
void sub_06dabf0(Unk_AiPostRef* pOut, const Unk_AiPostSet* pSet, I16 a, I32 index, float f);
bool sub_06dad20(const Unk_AiPostRef* a, const Unk_AiPostRef* b);   // same post

// AI post debug options in .data (0x1520474; also read by 0xd3b00 TU 109 and 0x6e26a0 TU 708).
// UNRESOLVED: owner and the other members.  [V]
struct Unk_AiPostDebug
{
    U8  pad_00[0x10];
    U32 m_selectorId;   // +0x10 [V] selector chosen in the TU 702 menu (AiPostAnalyzer::GetSelectorDef id)
    U32 m_14;           // +0x14 [V] criterion id chosen in that menu, 0 = none
};
extern Unk_AiPostDebug g_1520474;
extern Unk_AiPostRef   g_15204a0;   // [V] post selected for debugging (TU 702)

// Selector definition as TU 702 reads it (0x20-byte records, see post-analyzer.cpp's local
// Unk_PostDef, which leaves +0x10..+0x1f as padding).  [V 0x6ddcef]
struct Unk_PostSelectorEntry
{
    U8  pad_00[8];
    U32 m_id;           // +0x08 [V] stored as menu item data
};
struct Unk_PostSelectorList
{
    U32                     m_count;      // +0x00 [V]
    U32                     pad_04;
    Unk_PostSelectorEntry** m_ppEntries;  // +0x08 [V]
};
struct Unk_PostSelectorDef
{
    U32                   m_id;      // +0x00
    U32                   pad_04;
    const char*           m_name;    // +0x08
    U8                    pad_10[8];
    Unk_PostSelectorList* m_pList;   // +0x18 [V 0x6ddcef]
};
// post-analyzer.cpp (TU 700) declares this class locally with the same member; repeated here for
// TU 702.  The returned record is read there as Unk_PostDef (opaque here) and as
// Unk_PostSelectorDef by TU 702.
struct Unk_PostDef;
class AiPostAnalyzer
{
public:
    static const Unk_PostDef* GetSelectorDef(uint32_t id, bool allowInvalid);   // 0x6dafa0 [N]
};

// TU 699 (no path, unreconstructed), appended by o55-gai-11 for requests.cpp (TU 265).  [V abi]
// Fill a post: m_3a = a, m_14 = f; 0x6da7c0 from a position (kind 0, m_10 = empty ap handle),
// 0x6da760 from an action pack handle (kind 1, position = the pack's locator).
void sub_06da7c0(Unk_AiPostRef* p, const Unk_Vec4* pPos, I16 a, float f);
void sub_06da760(Unk_AiPostRef* p, U32 hAp, I16 a, float f);

// TU 699, appended by o55-gai-15 for flank-skill.cpp (TU 276).  [V bodies]
void sub_06da320(Unk_AiPostRef* pOut, const Unk_AiPostRef* pIn);   // copy (position refreshed from the pack, kind 1)
Unk_Vec4 sub_06da820(const Unk_AiPostRef* p);                     // position: the pack's locator (kind 1) or +0x00
const void* sub_06da880(const Unk_AiPostRef* p);                  // the action pack (sub_0898540 of +0x10), kind 1 only

// posts/post-criteria.cpp (TU 697): empty (1 byte), tail-called by tu_0690.cpp (o55-weap-1).
void sub_06d4360();   // 0x6d4360

#endif // UNK_AILIB_H
