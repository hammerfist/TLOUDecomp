// shared/src/gamelib/gameplay/nav/nav-path-find.cpp (TU 889, 0x887e30..0x88e54a, 29 functions).
// Reconstruction by o55-nav-6 (partial: 13 of 29 functions).  Path from the TU's assert strings.
//
// The nav-mesh searches (static, multiple and reachable-poly searches) and their open list.
// The open list keeps search nodes with a cost each; a debug option (g_15207a0 +0xbc) selects
// a linear list (0) or a binary min-heap (1).  Its member functions are emitted out of line
// although every use in the searches is inlined (no callers in the image).
//
// Not reconstructed here (left for a later pass; too large or not yet understood):
//   0x887e30, 0x887f80 (edge / segment geometry helpers), 0x888120 (waypoint post-processing,
//   path-waypoints.h asserts), 0x888770, 0x889030 (5.6 KB search), 0x88a610 (search cost
//   callback), 0x88a8a0, FindGoalPoly 0x88ab60, 0x88ad60 (static search), 0x88c0a0,
//   FindMultiplePaths 0x88c990, 0x88ce50 (reachable search), 0x88dde0, 0x88e070, 0x88e0a0,
//   0x88e4a0 (search cost callback).
//
// Names: none with image evidence among the functions here; all placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/msg.h"        // ScopedTempAllocator
#include "unk/nav.h"
#include "unk/simd-vec.h"

// Search node as seen by the open list: its first halfword is its slot in the list.
// File-local overlay (only this TU's searches use it).  [V]
struct Unk_PathSearchNode
{
    uint16_t m_listIndex;   // +0x00 [V] slot in the open list
};

// Open list (0x18 bytes).  File-local overlay.  Offsets [V], roles [I].
struct Unk_PathOpenList
{
    uint32_t             m_count;     // +0x00
    uint32_t             m_max;       // +0x04 (read with m_count as one qword)
    Unk_PathSearchNode** m_ppNodes;   // +0x08
    float*               m_pCosts;    // +0x10

    void                Swap(uint32_t i, uint32_t j);
    void                SiftUp(int32_t i, float cost);
    void                HeapPush(Unk_PathSearchNode* pNode, float cost);
    void                HeapUpdate(Unk_PathSearchNode* pNode, float cost);
    Unk_PathSearchNode* HeapPop();
    void                ListPush(Unk_PathSearchNode* pNode, float cost);
    void                ListUpdate(Unk_PathSearchNode* pNode, float cost);
    Unk_PathSearchNode* ListPop();
    void                Push(Unk_PathSearchNode* pNode, float cost);
    void                Update(Unk_PathSearchNode* pNode, float cost);
    Unk_PathSearchNode* Pop();
};

// Open-list kind (debug option, a 32-bit value at g_15207a0 +0xbc).
static inline int32_t OpenListMode()
{
    return *(const int32_t*)(g_15207a0 + 0xbc);
}

// @func 0x008889c0
void Unk_PathOpenList::Swap(uint32_t i, uint32_t j)
{
    const float c = m_pCosts[i];
    m_pCosts[i] = m_pCosts[j];
    m_pCosts[j] = c;
    Unk_PathSearchNode* p = m_ppNodes[i];
    m_ppNodes[i] = m_ppNodes[j];
    m_ppNodes[j] = p;
    m_ppNodes[i]->m_listIndex = (uint16_t)i;
    m_ppNodes[j]->m_listIndex = (uint16_t)j;
}

// @func 0x00888a10
// Moves slot i up while its cost is below its parent's.
void Unk_PathOpenList::SiftUp(int32_t i, float cost)
{
    while (i > 0) {
        const int32_t parent = ((i + 1) >> 1) - 1;
        if (cost >= m_pCosts[parent])
            break;
        Swap(i, parent);
        i = parent;
    }
}

// @func 0x00888a90
// Appends the node (when there is room) and sifts it up.
void Unk_PathOpenList::HeapPush(Unk_PathSearchNode* pNode, float cost)
{
    if (m_count < m_max) {
        const uint32_t i = m_count;
        m_count = i + 1;
        pNode->m_listIndex = (uint16_t)i;
        m_ppNodes[i] = pNode;
        m_pCosts[i] = cost;
        SiftUp(i, cost);
    }
}

// @func 0x00888b50
// New (lower) cost for a node already in the heap.
void Unk_PathOpenList::HeapUpdate(Unk_PathSearchNode* pNode, float cost)
{
    const uint32_t i = pNode->m_listIndex;
    m_pCosts[i] = cost;
    SiftUp(i, cost);
}

// @func 0x00888bf0
// Removes the cheapest node.  Original behaviour kept: slot 0 is cleared first, and with two
// nodes left the cost of slot 2 (one past the end) is still compared.
Unk_PathSearchNode* Unk_PathOpenList::HeapPop()
{
    Unk_PathSearchNode* pTop = m_ppNodes[0];
    m_ppNodes[0] = NULL;
    const uint32_t n = --m_count;
    if (n == 0)
        return pTop;
    const float cost = m_pCosts[(int32_t)n];
    m_ppNodes[0] = m_ppNodes[(int32_t)n];
    m_ppNodes[0]->m_listIndex = 0;
    m_pCosts[0] = cost;
    if (n < 2)
        return pTop;
    uint32_t child = m_pCosts[1] > m_pCosts[2] ? 2 : 1;
    uint32_t i = 0;
    while (!(m_pCosts[child] >= cost)) {
        Swap(i, child);
        const int32_t left = 2 * child + 1;
        if ((uint32_t)left >= n)
            break;
        const int32_t right = 2 * child + 2;
        const int32_t next = m_pCosts[left] > m_pCosts[right] ? right : left;
        i = child;
        child = next;
    }
    return pTop;
}

// @func 0x00888cf0
void Unk_PathOpenList::ListPush(Unk_PathSearchNode* pNode, float cost)
{
    if (m_count < m_max) {
        const uint32_t i = m_count;
        m_count = i + 1;
        pNode->m_listIndex = (uint16_t)i;
        m_ppNodes[i] = pNode;
        m_pCosts[i] = cost;
    }
}

// @func 0x00888d20
void Unk_PathOpenList::ListUpdate(Unk_PathSearchNode* pNode, float cost)
{
    m_pCosts[pNode->m_listIndex] = cost;
}

// @func 0x00888d30
// Linear search for the cheapest node; the last node takes its slot.
Unk_PathSearchNode* Unk_PathOpenList::ListPop()
{
    if (!m_count)
        return NULL;
    float best = 3.40282347e+38f;
    int32_t iBest = -1;
    for (uint32_t k = 0; k < m_count; k++) {
        if (m_pCosts[k] < best) {
            best = m_pCosts[k];
            iBest = k;
        }
    }
    if (iBest < 0)
        return NULL;
    const uint32_t last = m_count - 1;
    Unk_PathSearchNode* p = m_ppNodes[iBest];
    m_ppNodes[iBest] = m_ppNodes[last];
    m_pCosts[iBest] = m_pCosts[last];
    m_ppNodes[iBest]->m_listIndex = (uint16_t)iBest;
    m_count = last;
    return p;
}

// @func 0x00888db0
void Unk_PathOpenList::Push(Unk_PathSearchNode* pNode, float cost)
{
    switch (OpenListMode()) {
    case 0: ListPush(pNode, cost); break;
    case 1: HeapPush(pNode, cost); break;
    }
}

// @func 0x00888ec0
void Unk_PathOpenList::Update(Unk_PathSearchNode* pNode, float cost)
{
    switch (OpenListMode()) {
    case 0: ListUpdate(pNode, cost); break;
    case 1: HeapUpdate(pNode, cost); break;
    }
}

// @func 0x00888f90
Unk_PathSearchNode* Unk_PathOpenList::Pop()
{
    switch (OpenListMode()) {
    case 0: return ListPop();
    case 1: return HeapPop();
    }
    return NULL;
}

// @func 0x0088dd00
// INFERRED: runs the reachable-poly search synchronously in a scoped temp allocation and
// copies at most maxOut polys and their positions out; returns the number copied.  The
// results block is never deleted (the scoped allocator rewinds it).
uint32_t sub_088dd00(NavPolyHandle* pOutPolys, Unk_Vec4* pOutPos, uint32_t maxOut,
                     const Unk_ReachablePolysParams* pParams)
{
    ScopedTempAllocator temp("", 0, "");
    Unk_ReachablePolysResults* pResults = (Unk_ReachablePolysResults*)operator new(sizeof(Unk_ReachablePolysResults));
    for (uint32_t i = 0; i < 0x400; i++) {
        pResults->m_polys[i].m_index = 0;
        pResults->m_polys[i].m_iPoly = 0;
        pResults->m_polys[i].m_unique = 0;
    }
    memset(pResults, 0, sizeof(Unk_ReachablePolysResults));
    sub_088ce50(pParams, pResults);
    uint32_t count = pResults->m_count;
    if (count > maxOut)
        count = maxOut;
    for (uint64_t i = 0; i < count; i++) {
        pOutPolys[i].m_id = pResults->m_polys[i];
        pOutPos[i] = pResults->m_pos[i];
    }
    return count;
}

// @func 0x0088e430
// Search cost callback: straight-line distance from a to b (0 below FLT_MIN squared).
float sub_088e430(const void* pCtx, const Unk_Vec4& a, const Unk_Vec4& b)
{
    (void)pCtx;
    const __m128 d = _mm_sub_ps(b.m, a.m);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}
