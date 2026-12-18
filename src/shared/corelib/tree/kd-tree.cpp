// kd-tree.cpp
//
// TU 1532 (0xc86d80..0xc87303, 7 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/tree/kd-tree.cpp
//
// Ray cast through a kd-tree of element pairs (vtable 0x14f56c8).  Interior nodes split
// their box on one axis; leaves list (a, b) element pairs that an element source tests
// against the ray.  Each hit (all lanes of the hit value below 1) goes to a callback.
// CastRayInternalEx [N] is the virtual recursion; the outer cast times itself with the
// time-stamp counter and keeps running statistics.  Class, member and type names other
// than m_totalNodes [N] are placeholders.
#include <immintrin.h>
#include <stdint.h>

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef int32_t  I32;
typedef uint64_t U64;

#include "unk/assert.h"   // RECON_ASSERT

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/tree/kd-tree.cpp";

struct Unk_KdBox
{
    __m128 m_min;
    __m128 m_max;
};

struct Unk_KdRay
{
    __m128 m_origin;   // +0x00
    __m128 m_dir;      // +0x10
    __m128 m_length;   // +0x20 [I] end = origin + dir * length
};

// Per-cast statistics (0x14 bytes); also the running totals in g_1b768c4.
struct Unk_KdStats
{
    float m_timeMs;   // +0x00
    I32   m_nodes;    // +0x04 nodes visited
    I32   m_tests;    // +0x08 element tests
    I32   m_hits;     // +0x0c
    bool  m_reset;    // +0x10 (totals only) clear on the next cast
};

struct Unk_KdNode
{
    float m_split;   // +0x00
    U16   m_left;    // +0x04 0xffff: none
    U16   m_right;   // +0x06
    U32   m_first;   // +0x08 leaf: first element pair
    U16   m_count;   // +0x0c leaf: number of pairs
    U16   m_axis;    // +0x0e
};

struct Unk_KdElem
{
    U32 m_a;
    U32 m_b;
};

class Unk_KdElementSource
{
public:
    virtual void vf_00() = 0;
    virtual void vf_08() = 0;
    virtual void vf_10() = 0;
    virtual void vf_18() = 0;
    virtual void vf_20() = 0;
    virtual void vf_28() = 0;
    virtual void vf_30() = 0;
    virtual void vf_38() = 0;
    virtual void vf_40() = 0;
    virtual void vf_48() = 0;
    virtual void vf_50() = 0;
    virtual void vf_58() = 0;
    virtual void vf_60() = 0;
    // +0x68 ray against the pair (a, b); *pHit receives the hit fraction.
    virtual bool vf_68(U32 a, U32 b, const Unk_KdRay* pRay, __m128* pHit) = 0;
};

class Unk_KdTree;
typedef void (*Unk_KdHitFn)(Unk_KdTree* pTree, U32 a, U32 b, const Unk_KdRay* pRay,
                            const __m128* pHit, void* pUser);

// Box helpers (TU 1525).
void sub_0c6dc70(const Unk_KdBox* pBox, U32 axis, const __m128* pSplit, Unk_KdBox* pLeft,
                 Unk_KdBox* pRight, const __m128* pEpsilon);   // split a box on an axis
bool sub_0c6dbb0(const Unk_KdBox* pBox, const __m128* pStart, const __m128* pEnd,
                 __m128* pEnter, __m128* pExit);                // segment vs box
extern const __m128 g_1aa4940;   // [I] one
extern const __m128 g_1aa4930;   // [I] zero
extern uint64_t g_153d958;       // TSC frequency (startup.h)

__m128 g_1b768b0;        // split epsilon (1e-4)
// INFERRED: one object of two flags (+0 false, +1 true): the initialiser writes both with a
// single 16-bit store [V 0xc872f5].  No other reference in the source.
bool g_1b768c0[2];
Unk_KdStats g_1b768c4;   // running totals

class Unk_KdTree
{
public:
    virtual ~Unk_KdTree() {}
    virtual U32 GetTypeId() const;   // +0x10
    virtual I32 CastRay(const Unk_KdRay* pRay, Unk_KdHitFn fn, void* pUser);   // +0x18
    virtual I32 vf_20();             // +0x20
    virtual I32 CastRayInternalEx(I32 iNode, const Unk_KdBox* pBox, const Unk_KdRay* pRay,
                                  Unk_KdHitFn fn, void* pUser, Unk_KdStats* pStats);   // +0x28

    Unk_KdElementSource* m_pSource;   // +0x08
    Unk_KdBox   m_bounds;             // +0x10
    Unk_KdNode* m_pNodes;             // +0x30
    Unk_KdElem* m_pElems;             // +0x38
    U32         m_totalNodes;         // +0x40 [N]
};

// @func 0x00c86d90 sym=_ZN10Unk_KdTreeD1Ev
// @func 0x00c86da0 sym=_ZN10Unk_KdTreeD0Ev
// (destructors: the inline virtual destructor above)

// @func 0x00c86d80
// INFERRED: type id (hash constant).
U32 Unk_KdTree::GetTypeId() const
{
    return 0x45a928c6;
}

static inline bool Unk_AllLess(__m128 a, __m128 b)
{
    return _mm_movemask_ps(_mm_cmplt_ps(a, b)) == 0xf;
}

static inline bool Unk_AllLessEq(__m128 a, __m128 b)
{
    return _mm_movemask_ps(_mm_cmple_ps(a, b)) == 0xf;
}

static inline bool Unk_RayHitsBox(const Unk_KdBox* pBox, const Unk_KdRay* pRay)
{
    __m128 start = pRay->m_origin;
    __m128 end = _mm_add_ps(start, _mm_mul_ps(pRay->m_dir, pRay->m_length));
    __m128 tEnter, tExit;
    return sub_0c6dbb0(pBox, &start, &end, &tEnter, &tExit) && Unk_AllLessEq(tEnter, g_1aa4940) &&
           Unk_AllLessEq(g_1aa4930, tExit);
}

// @func 0x00c86db0
I32 Unk_KdTree::CastRayInternalEx(I32 iNode, const Unk_KdBox* pBox, const Unk_KdRay* pRay,
                                  Unk_KdHitFn fn, void* pUser, Unk_KdStats* pStats)
{
    RECON_ASSERT((U32)iNode < m_totalNodes, "iNode < m_totalNodes", s_file, "CastRayInternalEx", 0x25);
    pStats->m_nodes++;
    const Unk_KdNode* pNode = &m_pNodes[iNode];
    I32 hits = 0;
    if (pNode->m_right == 0xffff && pNode->m_left == 0xffff) {
        // Leaf.
        const Unk_KdElem* pElem = &m_pElems[pNode->m_first];
        for (U32 i = 0; i < pNode->m_count; i++, pElem++) {
            pStats->m_tests++;
            __m128 hit;
            if (m_pSource->vf_68(pElem->m_a, pElem->m_b, pRay, &hit) &&
                Unk_AllLess(hit, _mm_set1_ps(1.0f))) {
                pStats->m_hits++;
                fn(this, pElem->m_a, pElem->m_b, pRay, &hit, pUser);
                hits++;
            }
        }
        return hits;
    }
    Unk_KdBox left, right;
    left.m_min = right.m_min = _mm_set1_ps(3.4028234663852886e+38f);
    left.m_max = right.m_max = _mm_set1_ps(-3.4028234663852886e+38f);
    __m128 split = _mm_set1_ps(pNode->m_split);
    sub_0c6dc70(pBox, pNode->m_axis, &split, &left, &right, &g_1b768b0);
    const bool hitLeft = pNode->m_left != 0xffff && Unk_RayHitsBox(&left, pRay);
    const bool hitRight = pNode->m_right != 0xffff && Unk_RayHitsBox(&right, pRay);
    if (hitLeft)
        hits = CastRayInternalEx(pNode->m_left, &left, pRay, fn, pUser, pStats);
    if (hitRight)
        hits += CastRayInternalEx(pNode->m_right, &right, pRay, fn, pUser, pStats);
    return hits;
}

// @func 0x00c87160
// INFERRED: CastRay: cast from the root, time it and update the running statistics
// (maxima of the counters, exponential average of the time in ms).
I32 Unk_KdTree::CastRay(const Unk_KdRay* pRay, Unk_KdHitFn fn, void* pUser)
{
    Unk_KdStats stats;   // fields zeroed one by one: the padding after m_reset is not written [V 0xc8717e]
    stats.m_timeMs = 0.0f;
    stats.m_nodes = 0;
    stats.m_tests = 0;
    stats.m_hits = 0;
    stats.m_reset = false;
    const U64 start = __builtin_ia32_rdtsc();
    I32 hits = 0;
    if (m_totalNodes)
        hits = CastRayInternalEx(0, &m_bounds, pRay, fn, pUser, &stats);
    const U64 elapsed = __builtin_ia32_rdtsc() - start;
    const U64 freq = g_153d958;
    const U64 secs = elapsed / freq;
    stats.m_timeMs = ((float)secs + (float)(elapsed - secs * freq) / (float)freq) * 1000.0f;

    Unk_KdStats& totals = g_1b768c4;
    if (totals.m_reset) {
        totals.m_timeMs = 0.0f;
        totals.m_nodes = 0;
        totals.m_tests = 0;
        totals.m_hits = 0;
        totals.m_reset = false;
    } else {
        if (totals.m_nodes < stats.m_nodes)
            totals.m_nodes = stats.m_nodes;
        if (totals.m_tests < stats.m_tests)
            totals.m_tests = stats.m_tests;
        if (totals.m_hits < stats.m_hits)
            totals.m_hits = stats.m_hits;
        float t = stats.m_timeMs;
        if (totals.m_timeMs != 0.0f)
            t = t * 0.01f + totals.m_timeMs * 0.99f;
        totals.m_timeMs = t;
    }
    return hits;
}

// @func 0x00c872c0
I32 Unk_KdTree::vf_20()
{
    return 0;
}

// @func 0x00c872d0 sym=_GLOBAL__sub_I_kd_tree.cpp
static struct Unk_Init1532
{
    Unk_Init1532()
    {
        g_1b768b0 = _mm_set1_ps(1e-4f);
        g_1b768c0[0] = false;
        g_1b768c0[1] = true;
        g_1b768c4.m_timeMs = 0.0f;
        g_1b768c4.m_nodes = 0;
        g_1b768c4.m_tests = 0;
        g_1b768c4.m_hits = 0;
        g_1b768c4.m_reset = false;
        // A compiler-only fence keeps the startup stores from folding into static data.
        __atomic_signal_fence(__ATOMIC_RELEASE);
    }
} s_init1532;
