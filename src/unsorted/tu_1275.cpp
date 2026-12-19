// Reconstruction of TU 1275 (0xae1870..0xae1d71, 6 functions) by render-44.
// No source-path string: the TU has no strings besides the two per-TU helper copies.  It follows
// TU 1274 (path unknown); tu_modules.csv labels it ndlib/render by neighbour interpolation, so the
// file lives in src/unsorted/.
//
// Visibility-region queries used by vis-probe.cpp and background.cpp: point-in-region (box plus
// convex planes), any-region-contains, and a walk of a region's split tree to its leaf block.
// The shared Unk_VisRegion (unk/render.h) leaves these offsets as padding, so this file reads the
// record through a local layout (Unk_VisRegionView).  Proposal: fold these fields into Unk_VisRegion.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/render.h"

// @func 0x00ae1870 sym=_ZL11sub_0ae1870PcmPKcz
// @func 0x00ae1930 sym=_ZL11sub_0ae1930PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ae1870, sub_0ae1930)

// Split-tree node, stride 0x18 [V 0xae1c63].
struct Unk_VisSplitNode
{
    int32_t m_00;   // +0x00 bits 0-1 axis (x, y, z, w); bits 2.. (arithmetic) child taken above the split
    int32_t m_04;   // +0x04 child taken at or below the split
    float   m_08;   // +0x08 split value
    uint8_t pad_0c[4];
    void*   m_10;   // +0x10 non-NULL on a leaf (the node is returned as Unk_VisBlock)
};

// Layout of a visibility region as this TU reads it (stride 0x48, see Unk_VisRegion).
struct Unk_VisRegionView
{
    uint32_t          m_numPlanes;   // +0x00 [V 0xae1aa1]
    uint8_t           pad_04[4];     // +0x04 Unk_VisRegion::m_04 (priority)
    const Unk_Vec4f*  m_planes;      // +0x08 [V 0xae1aab]
    Unk_VisSplitNode* m_nodes;       // +0x10 Unk_VisRegion::m_10 [V 0xae1c53]
    float             m_min[3];      // +0x18 [V]
    float             m_max[3];      // +0x24 [V]
    uint8_t           pad_30[0x18];
};

static inline bool Unk_InsidePlanes(const Unk_VisRegionView* r, const Unk_Vec4f* pPos)
{
    // [V] w forced to 1 (blend with 0x116f840 = {0, 0, 0, 1}); a point is outside when a plane's dot
    // product is positive.
    __m128 p = _mm_blend_ps(_mm_loadu_ps((const float*)pPos), _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f), 8);
    uint32_t i = 0;
    for (const Unk_Vec4f* pPlane = r->m_planes; i < r->m_numPlanes; i++, pPlane++)
    {
        __m128 d = _mm_mul_ps(p, _mm_loadu_ps((const float*)pPlane));
        d = _mm_add_ps(d, _mm_permute_ps(d, 0x39));
        d = _mm_add_ps(d, _mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(d), 1)));
        d = _mm_permute_ps(d, 0);
        if (_mm_movemask_ps(_mm_sub_ps(_mm_setzero_ps(), d)))
            break;
    }
    return i == r->m_numPlanes;
}

// @func 0x00ae1a50
// [V] NULL counts as inside.  A box that is flat on any axis contains nothing; otherwise the point
// is inside when it is behind every plane.  The box itself is never tested against the point.
bool sub_0ae1a50(const Unk_VisRegion* pRegion, const Unk_Vec4f* pPos)
{
    const Unk_VisRegionView* r = (const Unk_VisRegionView*)pRegion;
    if (r == NULL)
        return true;
    if (r->m_max[0] - r->m_min[0] == 0.0f)
        return false;
    if (r->m_max[1] - r->m_min[1] == 0.0f)
        return false;
    if (r->m_max[2] - r->m_min[2] == 0.0f)
        return false;
    return Unk_InsidePlanes(r, pPos);
}

// @func 0x00ae1b00
// [V] True when pVisInfo is NULL or any of its regions contains the point (sub_0ae1a50 inlined).
bool sub_0ae1b00(const Unk_VisInfo* pVisInfo, const Unk_Vec4f* pLocalPos)
{
    if (pVisInfo == NULL)
        return true;
    for (uint32_t i = 0; i < pVisInfo->m_04; i++)
    {
        if (sub_0ae1a50(&pVisInfo->m_08[i], pLocalPos))
            return true;
    }
    return false;
}

// @func 0x00ae1c10
// [V] Writes the region box to pProbe (+0x00, 3 floats) and pProbe10 (3 floats), then walks the split
// tree from node 0, narrowing the box at each split, until a leaf (returned) or child -1 (NULL).
// The two out pointers are float[3] min / max boxes; the shared prototype types them as the probe
// and its +0x10 member (the only caller, vis-probe.cpp, passes those).
Unk_VisBlock* sub_0ae1c10(const Unk_VisRegion* pRegion, const Unk_Vec4f* pPos, Unk_VisProbe* pProbe,
                          void* pProbe10)
{
    const Unk_VisRegionView* r = (const Unk_VisRegionView*)pRegion;
    float* pMin = (float*)pProbe;
    float* pMax = (float*)pProbe10;
    const float* pos = (const float*)pPos;
    pMin[0] = r->m_min[0];
    pMax[0] = r->m_max[0];
    pMin[1] = r->m_min[1];
    pMax[1] = r->m_max[1];
    pMin[2] = r->m_min[2];
    pMax[2] = r->m_max[2];
    // UNRESOLVED: axis 3 selects w, and pMin / pMax [3] are then written past the 3-float boxes
    // (no instance seen).
    int32_t idx = 0;
    do
    {
        Unk_VisSplitNode* pNode = &r->m_nodes[(uint32_t)idx];
        if (pNode->m_10 != NULL)
            return (Unk_VisBlock*)pNode;
        int32_t  above = pNode->m_00 >> 2;
        uint32_t axis = (uint32_t)pNode->m_00 & 3;
        idx = pNode->m_04;
        float split = pNode->m_08;
        if (pos[axis] > split)
        {
            if (split > pMin[axis])
                pMin[axis] = split;
            if (above >= 0)
                idx = above;
        }
        else
        {
            if (pMax[axis] > split)
                pMax[axis] = split;
            if (idx < 0)
                idx = above;
        }
    } while (idx != -1);
    return NULL;
}

// Sorted (key, value) entry, stride 0x10 [V 0xae1d37].
struct Unk_KeyedPtr
{
    uint32_t m_key;
    uint8_t  pad_04[4];
    void*    m_value;
};

// @func 0x00ae1d00
// [V] No callers or data references found.  Binary search (lower bound) of the sorted array at
// +0x30 (count at +0x38) for key; returns the entry's value or NULL.  Object type UNRESOLVED.
// Original bug kept: when every key is smaller, entry [count] (one past the end) is read before
// the comparison with the end.
void* sub_0ae1d00(const uint8_t* p, uint32_t key)
{
    const Unk_KeyedPtr* pEntries = *(const Unk_KeyedPtr* const*)(p + 0x30);
    int32_t count = *(const int32_t*)(p + 0x38);
    int32_t lo = 0;
    int32_t n = count;
    while (n > 0)
    {
        int32_t half = n / 2;
        int32_t mid = lo + half;
        if (pEntries[mid].m_key < key)
        {
            lo = mid + 1;
            n = n - half - 1;
        }
        else
        {
            n = half;
        }
    }
    const Unk_KeyedPtr* pEnd = pEntries + count;
    const Unk_KeyedPtr* pIt = (pEntries[lo].m_key == key) ? &pEntries[lo] : pEnd;
    return (pIt == pEnd) ? NULL : pIt->m_value;
}
