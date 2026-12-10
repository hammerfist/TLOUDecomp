// shared/src/ndlib/anim/anim-snapshot-node.cpp (TU 1076, 0x9c5340..0x9c5895, 24 functions).
// Reconstruction by o55-ndanim-5.  Path from the assert strings ('pNewNode' in Clone passes
// this file name).
//
// AnimSnapshotNode [N: type record 0x1716358 'AnimSnapshotNode', null factory, size 0x40], the
// abstract base of the nodes of an anim state snapshot (declared as Unk_AnimSnapshotNode in
// unk/anim-layer.h, vt_14ea9d8, 33 slots).  This file holds the constructor, the default slot
// implementations and the type registration.  Slots 0x18 and 0x28 point to TU 10 (inline
// virtuals emitted once there); slots 0x50..0x78, 0x90, 0x98, 0xa8..0xb8, 0xd8, 0xe0 and 0x100
// are __cxa_pure_virtual in the image.
//
// Names with image evidence: Clone (assert function name), AnimSnapshotNode (type record).
// Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/process.h"        // sub_0bebb70, sub_0beb8e0, Unk_TypeRecordIsA, sub_0988990, __cxa_atexit
#include "unk/ndlib-util.h"     // TypeFactory, Unk_TypeRecord, g_1a89ce8
#include "unk/gamelib-script.h" // sub_0bebb00
#include "unk/anim-layer.h"

#define ANIM_SNAPSHOT_NODE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-snapshot-node.cpp"

static_assert(offsetof(Unk_AnimSnapshotNode, m_typeId) == 0x08, "layout");
static_assert(offsetof(Unk_AnimSnapshotNode, m_pType) == 0x10, "layout");
static_assert(offsetof(Unk_AnimSnapshotNode, m_index) == 0x18, "layout");
static_assert(offsetof(Unk_AnimSnapshotNode, m_20) == 0x20, "layout");

// @func 0x009c5340 sym=_ZL11sub_09c5340PcmPKcz
// @func 0x009c5400 sym=_ZL11sub_09c5400PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09c5340, sub_09c5400)

// @func 0x009c5520 sym=_ZL28AnimSnapshotNode_TypeFactoryPvS_
// Name: DB 'AnimSnapshotNode::$TypeFactory' [string-evidence].  Abstract type: creates nothing.
__attribute__((used)) static void* AnimSnapshotNode_TypeFactory(void* a, void* pMem)
{
    (void)a;
    (void)pMem;
    return NULL;
}

// @func 0x009c5530 sym=_ZN20Unk_AnimSnapshotNodeC2Ejjj
// The type record is looked up after the other members are stored [V 0x9c555f].
Unk_AnimSnapshotNode::Unk_AnimSnapshotNode(uint32_t typeId, uint32_t dcType, uint32_t index)
    : m_typeId(typeId), m_dcType(dcType), m_index(index), m_20(NULL)
{
    m_pType = sub_0bebb70(&g_1a89ce8, typeId);
}

// @func 0x009c5570
// Gives the node's record back to the heap.
void Unk_AnimSnapshotNode::vf_80(Unk_SnapshotNodeHeap* pHeap)
{
    pHeap->ReleaseNode(m_index);
}

// @func 0x009c5580
void Unk_AnimSnapshotNode::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_20;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_20 = q + delta;
}

// @func 0x009c55a0
// Returns the empty string 0x1155e2f (a debug name compiled out in this build [I]).
const char* Unk_AnimSnapshotNode::vf_30()
{
    return "";
}

// @func 0x009c55b0
// This node when it has the requested type, else NULL.
Unk_AnimSnapshotNode* Unk_AnimSnapshotNode::vf_e8(Unk_AnimStateSnapshot* pSnap, uint32_t typeId)
{
    (void)pSnap;
    return m_typeId == typeId ? this : NULL;
}

// @func 0x009c55c0
// Starts the const walk (slot 0xf0) with weight 1.  b is the callback, c its context.
void Unk_AnimSnapshotNode::sub_09c55c0(Unk_AnimStateSnapshot* pSnap, uint32_t a, void* b, void* c)
{
    vf_f0(pSnap, a, (Unk_AnimNodeVisitFn)b, c, 1.0f);
}

// @func 0x009c55e0
// Calls fn for this node when its type is (derived from) typeId.
void Unk_AnimSnapshotNode::vf_f0(const Unk_AnimStateSnapshot* pSnap, uint32_t typeId, Unk_AnimNodeVisitFn fn,
                                 void* pCtx, float weight) const
{
    if (sub_0bebb00(m_pType, typeId) && fn)
        fn(pSnap, this, pCtx, weight);
}

// @func 0x009c5650
// Starts the non-const walk (slot 0xf8) with weight 1.
void Unk_AnimSnapshotNode::sub_09c5650(Unk_AnimStateSnapshot* pSnap, uint32_t a, void* b, void* c)
{
    vf_f8(pSnap, a, (Unk_AnimNodeVisitMutFn)b, c, 1.0f);
}

// @func 0x009c5670
void Unk_AnimSnapshotNode::vf_f8(Unk_AnimStateSnapshot* pSnap, uint32_t typeId, Unk_AnimNodeVisitMutFn fn,
                                 void* pCtx, float weight)
{
    if (sub_0bebb00(m_pType, typeId) && fn)
        fn(pSnap, this, pCtx, weight);
}

// @func 0x009c56e0
// Copies the node (its registered size) into a new record of pDst; returns the new index.
uint32_t Unk_AnimSnapshotNode::Clone(Unk_SnapshotNodeHeap* pDst, Unk_SnapshotNodeHeap* pSrc)
{
    (void)pSrc;
    uint32_t index;
    uint8_t* pNewNode = pDst->AllocNode(m_typeId, &index);
    RECON_ASSERT(pNewNode, "pNewNode", ANIM_SNAPSHOT_NODE_FILE, "Clone", 0x54);
    memcpy(pNewNode, this, g_172a850.GetNodeSize(m_typeId));
    return index;
}

// @func 0x009c5770
// Counts the node in *pB and adds its size, rounded up to the heap alignment, to *pA.
void Unk_AnimSnapshotNode::vf_d0(Unk_SnapshotNodeHeap* pHeap, uint32_t* pA, uint32_t* pB)
{
    (void)pHeap;
    ++*pB;
    uint32_t size = g_172a850.GetNodeSize(m_typeId);
    uint32_t align = sub_0988990();
    *pA += (size + align - 1) & -align;
}

// @func 0x009c57b0
void* Unk_AnimSnapshotNode::vf_c8(void* pArg, Unk_AnimStateSnapshot* pSnap)
{
    (void)pArg;
    (void)pSnap;
    return NULL;
}

// @func 0x009c57c0 sym=_ZN20Unk_AnimSnapshotNodeD2Ev
// @func 0x009c57d0 sym=_ZN20Unk_AnimSnapshotNodeD0Ev
// The destructor is inline (unk/anim-layer.h): these copies are emitted here with the vtable
// (key function Relocate).

// @func 0x009c57e0
bool Unk_AnimSnapshotNode::vf_20()
{
    return true;
}

// @func 0x009c57f0
void* Unk_AnimSnapshotNode::vf_38()
{
    return m_20;
}

// @func 0x009c5800
void Unk_AnimSnapshotNode::vf_40()
{
}

// @func 0x009c5810
void Unk_AnimSnapshotNode::vf_48()
{
}

// @func 0x009c5820
bool Unk_AnimSnapshotNode::vf_a0(Unk_AnimStateSnapshot* pSnap)
{
    (void)pSnap;
    return true;
}

// @func 0x009c5830
bool Unk_AnimSnapshotNode::vf_c0(Unk_AnimStateSnapshot* pSnap, Unk_AnimEvalResult* pResult, Unk_AnimEvalCtx* pCtx,
                                 bool b)
{
    (void)pSnap;
    (void)pResult;
    (void)pCtx;
    (void)b;
    return false;
}

// ===========================================================================
// Static initialiser (0x9c5840): type "AnimSnapshotNode", size 0x40, no parent.
// ===========================================================================
static const char kAnimSnapshotNodeName[] = "AnimSnapshotNode";

// @func 0x009c5840 sym=_GLOBAL__sub_I_anim_snapshot_node.cpp
static void RegisterAnimSnapshotNodeType()
{
    uint32_t id = StringToStringId(kAnimSnapshotNodeName, true);
    sub_0beb8e0(&g_1716358, (void*)kAnimSnapshotNodeName, id, AnimSnapshotNode_TypeFactory, 0x40, 0);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1716358, g_1520448);
}
static struct Unk_Init1076 { Unk_Init1076() { RegisterAnimSnapshotNodeType(); } } s_init1076;

Unk_TypeRecord g_1716358;
