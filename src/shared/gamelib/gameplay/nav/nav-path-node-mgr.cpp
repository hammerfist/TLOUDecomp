// shared/src/gamelib/gameplay/nav/nav-path-node-mgr.cpp (TU 908, 0x8aa700..0x8ab5e0, 19 functions).
// Reconstruction by o55-nav-2.  Path from the assert strings.
//
// Pools of nav path nodes (0x30 bytes) and links (0xc bytes), 0x2000 of each.  Nodes are
// tracked by a 0x2000-bit used mask (first clear bit = next free node); links form singly
// linked per-node lists through 16-bit indices, with link 0 heading the free list.  When a
// pool runs out the 'limit exceeded' message is printed once and an overflow counter
// counts the failures.
//
// Names with image evidence: AddLink (assert function name).  The type names are
// placeholders (unk/nav.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"         // PushAllocator, PopAllocator, Unk_AllocContext
#include "unk/ndlib-util.h"      // sub_0bedc00
#include "unk/gamelib-script.h"  // sub_0898520
#include "unk/nav.h"

typedef uint8_t  U8;
typedef uint16_t U16;
typedef int32_t  I32;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_PATH_NODE_MGR_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-path-node-mgr.cpp"

static const U32 kMaxNodeIndex = Unk_NavPathNodeMgr::kMaxNodes - 1;   // 0x1fff

// Inlined node constructor (pool allocation): null mesh handle, no owner.
inline Unk_NavPathNode::Unk_NavPathNode()
{
    m_hMesh.m_id.m_index = 0;
    m_hMesh.m_id.m_iPoly = 0;
    m_hMesh.m_id.m_unique = 0;
    field_20 = 0xffffffff;
}

// Float to half: exponent rebiased, mantissa truncated to 10 bits, 0 below the half range,
// infinity above it, sign kept.
static inline U16 FloatToHalf(float f)
{
    const U32 bits = (U32)_mm_cvtsi128_si32(_mm_castps_si128(_mm_set_ss(f)));
    const U32 exp = (bits >> 23) & 0xff;
    const U32 shifted = bits << 3;
    U32 half = ((shifted & 0xfc000000) + (shifted & 0x03ff0000) + 0x40000000) >> 16;
    half = exp > 0x70 ? half : 0;
    half = exp > 0x8e ? 0x7c00 : half;
    return (U16)(half | ((bits >> 16) & 0x8000));
}

// Index of the first clear bit of the 0x2000-bit mask, or -1.
static inline U32 FindFirstClear(const U64* pBits)
{
    for (U64 i = 0; i < 0x80; i++) {
        const U64 lowestClear = ~pBits[i] & (pBits[i] + 1);
        if (lowestClear)
            return (U32)(((i << 6) | 63) - __builtin_clzll(lowestClear));
    }
    return (U32)-1;
}

// nav-mesh.h (inlined): poly i of a mesh.
static inline Unk_NavPoly* GetPoly(Unk_NavMesh* pMesh, U64 i)
{
    RECON_ASSERT(i < pMesh->m_numPolys, "i < m_polyCount", ".\\gamelib/gameplay/nav/nav-mesh.h", "GetPoly", 0x124);
    return &pMesh->m_pPolys[i];
}

// The poly's path node index (u16 at +0x08 of the poly, inside Unk_NavPoly::pad_04). [V]
static inline U16& PolyPathNode(Unk_NavPoly* pPoly)
{
    return *(U16*)((U8*)pPoly + 8);
}

// @func 0x008aa700
// INFERRED: whether bit `index` is set in `mask` (an empty mask: false; a negative index:
// true).
bool sub_08aa700(I32 index, U32 mask)
{
    if (mask == 0)
        return false;
    if (index < 0)
        return true;
    return (mask >> index) & 1;
}

// @func 0x008aa720
// INFERRED: initialises a type-2 node (not tied to a poly).
void Unk_NavPathNode::sub_08aa720(const void* pOwner, const Unk_Vec4& pos, const Unk_NavMesh* pMesh,
                                  U8 a4, U8 a5, float size, U32 a7)
{
    Unk_NavMeshHandle hMesh;
    sub_08990b0(&hMesh, pMesh);
    m_hMesh = hMesh;
    m_type = 2;
    field_2d = a4;
    field_2e = a5;
    field_24 = a7;
    field_28 = 0xffffffff;
    m_flags &= ~1;
    U32 owner;
    sub_0898520(&owner, pOwner);
    field_20 = owner;
    m_pos = pos;
    m_halfSize = FloatToHalf(size);
}

// @func 0x008aa800
// INFERRED: initialises a node for a nav poly.
void Unk_NavPathNode::sub_08aa800(const Unk_NavPoly* pPoly, const Unk_Vec4& pos)
{
    // UNRESOLVED: a poly handle is constructed and not used (its constructor asserts that
    // the poly's mesh is logged in).
    Unk_NavMeshHandle hPolyMesh;
    NavPolyHandle hPoly(pPoly);
    (void)hPoly;
    hPolyMesh.m_id = pPoly->m_meshId;
    Unk_NavMeshHandle hMesh;
    sub_08990b0(&hMesh, sub_08990d0(&hPolyMesh));
    m_hMesh = hMesh;
    m_type = 1;
    field_28 = pPoly->m_iPoly;
    field_2d = 0;
    field_24 = 0;
    m_flags &= ~1;
    field_20 = 0xffffffff;
    m_pos = pos;
    m_halfSize = 0;
}

// @func 0x008aa880
// INFERRED: constructor.
Unk_NavPathNodeMgr::Unk_NavPathNodeMgr()
{
    memset(this, 0, sizeof(*this));
}

// @func 0x008aa8a0
// INFERRED: allocates and initialises both pools (allocator context 0x39).
void Unk_NavPathNodeMgr::sub_08aa8a0()
{
    Unk_AllocContext ctx = { 0x39 };
    PushAllocator(&ctx, "", 0, "");
    m_maxNodes = kMaxNodes;
    m_maxLinks = 0x2000;
    m_pNodes = new Unk_NavPathNode[kMaxNodes];
    m_pLinks = new Unk_NavPathLink[0x2000];
    memset(m_usedNodes, 0, sizeof(m_usedNodes));
    for (U64 i = 0; i < m_maxLinks; i++) {
        m_pLinks[i].m_target = 0xffff;
        m_pLinks[i].m_next = (U16)(i + 1);
    }
    memset(m_pNodes, 0, sizeof(Unk_NavPathNode) * kMaxNodes);
    for (U64 i = 0; i < m_maxNodes; i++)
        m_pNodes[i].m_index = (U16)i;
    m_pLinks[m_maxLinks - 1].m_next = 0;
    m_nodeOverflows = 0;
    m_linkOverflows = 0;
    PopAllocator();
}

// @func 0x008aa9e0
// Empty.
void sub_08aa9e0()
{
}

// @func 0x008aa9f0
// Empty.
void sub_08aa9f0()
{
}

// @func 0x008aaa00
// INFERRED: resets the overflow counters (the limit messages print again).
void Unk_NavPathNodeMgr::sub_08aaa00()
{
    m_nodeOverflows = 0;
    m_linkOverflows = 0;
}

// @func 0x008aaa10
// INFERRED: allocates a node; 0xffff when the pool is full.
U32 Unk_NavPathNodeMgr::sub_08aaa10()
{
    const U32 index = FindFirstClear(m_usedNodes);
    if (index <= kMaxNodeIndex) {
        m_numNodes++;
        m_usedNodes[index >> 6] |= 1ull << (index & 63);
        m_peakNodes = m_peakNodes > m_numNodes ? m_peakNodes : m_numNodes;
        return index;
    }
    if (m_nodeOverflows == 0) {
        sub_0bedc00("NavPathNode limit exceeded! Npcs may not navigate properly.\n"
                    "Nodes allocated %d/%d; Links allocated %d/%d\n",
                    m_peakNodes, m_maxNodes, m_peakLinks, m_maxLinks);
    }
    m_nodeOverflows++;
    return 0xffff;
}

// @func 0x008aaad0
// INFERRED: allocates a link from the free list; 0 when the pool is full.
U16 Unk_NavPathNodeMgr::sub_08aaad0()
{
    const U16 index = m_pLinks[0].m_next;
    if (index) {
        m_numLinks++;
        m_peakLinks = m_peakLinks > m_numLinks ? m_peakLinks : m_numLinks;
        m_pLinks[0].m_next = m_pLinks[index].m_next;
        m_pLinks[index].m_next = 0;
        m_pLinks[index].m_target = 0xffff;
    } else {
        if (m_linkOverflows == 0) {
            sub_0bedc00("NavPathLink limit exceeded! Npcs may not navigate properly.\n"
                        "Nodes allocated %d/%d; Links allocated %d/%d\n",
                        m_peakNodes, m_maxNodes, m_peakLinks, m_maxLinks);
        }
        m_linkOverflows++;
    }
    return index;
}

// @func 0x008aab50
// INFERRED: clears a node's used bit.
void Unk_NavPathNodeMgr::sub_08aab50(U32 iNode)
{
    if (iNode <= kMaxNodeIndex) {
        const U64 i = iNode;   // 64-bit word index: (i >> 3) & 0x1ffffff8 [V]
        m_usedNodes[i >> 6] &= ~(1ull << (i & 63));
        m_numNodes--;
    }
}

// @func 0x008aab80
// INFERRED: returns a link to the free list.
void Unk_NavPathNodeMgr::sub_08aab80(Unk_NavPathLink* pLink)
{
    m_numLinks--;
    pLink->m_target = 0xffff;
    pLink->m_next = m_pLinks[0].m_next;
    m_pLinks[0].m_next = (U16)(pLink - m_pLinks);
}

// @func 0x008aabb0
// INFERRED: frees a node and all its links.
void Unk_NavPathNodeMgr::sub_08aabb0(U32 iNode)
{
    if (iNode > kMaxNodeIndex)
        return;
    Unk_NavPathNode& node = m_pNodes[iNode];
    for (U16 iLink = node.m_firstLink; iLink;) {
        const U16 next = m_pLinks[iLink].m_next;
        sub_08aab80(&m_pLinks[iLink]);
        iLink = next;
    }
    node.m_firstLink = 0;
    node.m_type = 0;
    sub_08aab50(iNode);
}

// @func 0x008aac70
// Name: AddLink [string-evidence: assert function name].  True also when a node index is
// out of range; false when no link is left.
bool Unk_NavPathNodeMgr::AddLink(U32 iFrom, U32 iTo, U32 iEdge, U32 data)
{
    RECON_ASSERTF(iEdge < 4, "iEdge<4", NAV_PATH_NODE_MGR_FILE, "AddLink", 0x182,
                  "Trying to add a link with an edge index of %d", iEdge);
    if ((iFrom | iTo) > kMaxNodeIndex)
        return true;
    const U16 iLink = sub_08aaad0();
    if (iLink == 0 || iLink > kMaxNodeIndex)
        return false;
    Unk_NavPathLink& link = m_pLinks[iLink];
    Unk_NavPathNode& from = m_pNodes[iFrom];
    link.m_target = (U16)iTo;
    link.m_next = from.m_firstLink;
    link.m_edge = (U8)iEdge;
    link.m_data = data;
    from.m_firstLink = iLink;
    return true;
}

// @func 0x008aadf0
// INFERRED: adds the link unless one to the same node with the same data exists.
void Unk_NavPathNodeMgr::sub_08aadf0(U32 iFrom, U32 iTo, U8 iEdge, U32 data)
{
    if ((iFrom | iTo) > kMaxNodeIndex)
        return;
    for (U16 iLink = m_pNodes[iFrom].m_firstLink; iLink; iLink = m_pLinks[iLink].m_next) {
        if (m_pLinks[iLink].m_target == iTo && m_pLinks[iLink].m_data == data)
            return;
    }
    AddLink(iFrom, iTo, iEdge, data);
}

// @func 0x008aae50
// INFERRED: removes the first link from iFrom to iTo.
void Unk_NavPathNodeMgr::sub_08aae50(U32 iFrom, U32 iTo)
{
    if (iFrom > kMaxNodeIndex)
        return;
    U16* pPrev = &m_pNodes[iFrom].m_firstLink;
    for (U16 iLink = *pPrev; iLink; iLink = *pPrev) {
        Unk_NavPathLink& link = m_pLinks[iLink];
        if (link.m_target == iTo) {
            *pPrev = link.m_next;
            sub_08aab80(&link);
            return;
        }
        pPrev = &link.m_next;
    }
}

// @func 0x008ab480
// INFERRED: frees the path node of every poly of a mesh.
void Unk_NavPathNodeMgr::sub_08ab480(Unk_NavMesh* pMesh)
{
    const U32 numPolys = pMesh->m_numPolys;
    for (U64 i = 0; (U32)i != numPolys; i++) {
        Unk_NavPoly* pPoly = GetPoly(pMesh, i);
        const U16 iNode = PolyPathNode(pPoly);
        if (iNode <= kMaxNodeIndex) {
            sub_08aabb0(iNode);
            PolyPathNode(pPoly) = 0xffff;
        }
    }
}

// @func 0x008ab5e0
// Empty, no callers.
void sub_08ab5e0()
{
}

// Reconstruction by player8.

// @func 0x0008aaec0
bool Unk_NavPathNodeMgr::sub_08aaec0(Unk_NavMesh* mesh)
{
    const U32 count = mesh->m_numPolys;
    for (U32 i=0; i<count; ++i) {
        auto* poly = GetPoly(mesh,i);
        U32 node = sub_08aaa10();
        if (node>=m_maxNodes) {
            for (I32 j=i; j>=0; --j) {
                auto* p = GetPoly(mesh,j);
                sub_08aab50(p->m_iPathNode);
                p->m_iPathNode = 0xffff;
            }
            return false;
        }
        poly->m_iPathNode = node;
        auto center = _mm_add_ps(sub_089b430(poly).m,mesh->m_50.m);
        m_pNodes[node].sub_08aa800(poly,center);
    }
    for (U32 i=0; i<count; ++i) {
        auto* poly = GetPoly(mesh,i);
        U32 node = poly->m_iPathNode;
        if (node>=m_maxNodes) continue;
        for (U32 edge=0; edge<poly->m_numAdjacent; ++edge) {
            U32 adjacent = poly->m_adjacent[edge];
            if (adjacent==0xffffffff) continue;
            U32 target = GetPoly(mesh,adjacent)->m_iPathNode;
            if (AddLink(node,target,edge,0)) continue;
            // The failure path only rolls back through the current poly.
            for (I32 j=i; j>=0; --j) {
                auto* p = GetPoly(mesh,j);
                sub_08aabb0(p->m_iPathNode);
                p->m_iPathNode = 0xffff;
            }
            return false;
        }
    }
    return true;
}
