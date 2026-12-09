// shared/src/ndlib/anim/snapshot-node-heap.cpp (TU 1073, 0x9bb1d0..0x9bb767, 11 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The snapshot node heap: animation snapshot nodes live in a relocatable heap (m_reloHeap,
// the first member, relocatable-heap.h); a node is addressed by its record index.  Node
// sizes and construction come from the anim node library (g_172a850, anim-node-library.cpp).
// 0x9bb1d0 / 0x9bb290 are the TU's copies of the static snprintf / assert-message helpers.
//
// Names with image evidence: GetNodeByIndex, ReleaseNode (assert function names),
// m_reloHeap, GetMaxRecordCount (assert text), 'Snapshot Heap' (print text).  The class name
// is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/msg.h"           // sub_0c84c70 (print on a channel)
#include "unk/startup.h"       // g_1524a70 (field_18: frame timing)
#include "../memory/relocatable-heap.h"

#define SNAPSHOT_NODE_HEAP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/snapshot-node-heap.cpp"

// @func 0x009bb1d0 sym=_ZL11sub_09bb1d0PcmPKcz
// @func 0x009bb290 sym=_ZL11sub_09bb290PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09bb1d0, sub_09bb290)

// Anim node library (anim-node-library.cpp).
struct Unk_AnimNodeLibrary;
extern Unk_AnimNodeLibrary g_172a850;
uint32_t sub_09f4e10(Unk_AnimNodeLibrary* pLib, uint32_t type);                       // node size
uint8_t* sub_09f4c70(Unk_AnimNodeLibrary* pLib, uint32_t type, void* pMem, uint32_t index);   // construct

extern uint8_t g_1725780[];    // returned for index -1  UNRESOLVED: what it is

class Unk_SnapshotNodeHeap
{
public:
    void      Init(void* pMem, uint64_t numBytes, uint32_t maxNumItems, uint32_t heapId);
    void      Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    void      sub_09bb400(void* a, void* b);
    void      Print(uint32_t channel) const;
    void      Update();
    void*     GetNodeByIndex(uint32_t idx) const;
    uint8_t*  AllocNode(uint32_t type, uint32_t* pIndex);
    void      ReleaseNode(uint32_t idx);
    uint32_t  GetMaxNodeCount() const;

    RelocatableHeap m_reloHeap;      // +0x000 (0xf8 bytes)
    uint8_t         pad_f8[8];
    uint32_t        m_numBytes;      // +0x100
    uint32_t        m_highRecords;   // +0x104 most records in use
    uint32_t        m_highUsed;      // +0x108 most bytes in use
    uint64_t        m_frame;         // +0x110 frame of the last update [I]
};

// @func 0x009bb3b0
// INFERRED: Init.  Callers sub_01768b0, sub_049e0c0, sub_087bfd0, sub_09631f0, sub_09cc200.
void Unk_SnapshotNodeHeap::Init(void* pMem, uint64_t numBytes, uint32_t maxNumItems, uint32_t heapId)
{
    m_reloHeap.Init(pMem, numBytes, maxNumItems, heapId, 0);
    m_numBytes = (uint32_t)numBytes;
    m_highRecords = 0;
    m_highUsed = 0;
    m_frame = 0;
}

// @func 0x009bb3f0
void Unk_SnapshotNodeHeap::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    m_reloHeap.sub_0987ac0(delta, lo, hi);
}

// @func 0x009bb400
// Forwards with the two arguments swapped (the heap's function is empty).
void Unk_SnapshotNodeHeap::sub_09bb400(void* a, void* b)
{
    m_reloHeap.sub_0989190(b, a);
}

// @func 0x009bb410
// Prints the heap statistics on a message channel.
void Unk_SnapshotNodeHeap::Print(uint32_t channel) const
{
    RelocatableHeap& heap = const_cast<RelocatableHeap&>(m_reloHeap);
    uint32_t active = m_reloHeap.m_activeRecordCount;
    uint32_t maxRecords = m_reloHeap.m_maxRecordCount;
    uint32_t heapId = m_reloHeap.field_b4;
    uint32_t total = heap.sub_09887c0();
    uint32_t free = heap.sub_0988840();
    uint32_t largestGap = heap.sub_09888e0();
    sub_0c84c70(channel,
                "  Snapshot Heap [0x%.8x] [Records: %d / %d (high: %d)] [Memory: %d / %d bytes used "
                "(largest gap: %d) (largest used: %d)]\n",
                heapId, active, maxRecords,
                m_highRecords, total - free, total, largestGap, m_highUsed);
}

// @func 0x009bb4b0
// INFERRED: per-step update (caller BeginStep): heap step, then the high-water marks.
void Unk_SnapshotNodeHeap::Update()
{
    m_reloHeap.field_ed = 0;
    m_reloHeap.field_ee = 0;
    m_reloHeap.RelocatableHeap::vf_00();
    m_frame = *(uint64_t*)((uint8_t*)g_1524a70.field_18 + 0x28);
    uint32_t records = m_reloHeap.m_activeRecordCount;
    m_highRecords = m_highRecords > records ? m_highRecords : records;
    uint32_t high = m_highUsed;
    uint32_t used = m_reloHeap.sub_09887c0() - m_reloHeap.sub_0988840();
    m_highUsed = high > used ? high : used;
}

// @func 0x009bb530
// Name: GetNodeByIndex [string-evidence: assert function name, expression
// 'idx < m_reloHeap.GetMaxRecordCount()'].
void* Unk_SnapshotNodeHeap::GetNodeByIndex(uint32_t idx) const
{
    if (idx == 0xffffffff)
        return g_1725780;
    RECON_ASSERT(idx < m_reloHeap.GetMaxRecordCount(), "idx < m_reloHeap.GetMaxRecordCount()",
                 SNAPSHOT_NODE_HEAP_FILE, "GetNodeByIndex", 0x53);
    const RelocatableHeapRecord* pRec = m_reloHeap.GetRecord(idx);
    return pRec ? pRec->m_pMem : NULL;
}

// @func 0x009bb5f0
// INFERRED: allocates and constructs a node of the given type; stores its index (or -1)
// through pIndex unless the type has no size.  Callers include Clone, SnapshotAnimNodeBlend,
// TransformState.
uint8_t* Unk_SnapshotNodeHeap::AllocNode(uint32_t type, uint32_t* pIndex)
{
    uint32_t size = sub_09f4e10(&g_172a850, type);
    if (!size)
        return NULL;
    uint8_t* pNode = NULL;
    uint32_t index = 0xffffffff;
    RelocatableHeapRecord* pRec = m_reloHeap.AllocBlock(size, false);
    if (pRec && pRec->m_pMem) {
        uint32_t recIndex = (uint32_t)(pRec - m_reloHeap.m_pRecords);
        pNode = sub_09f4c70(&g_172a850, type, pRec->m_pMem, recIndex);
        if (pNode) {
            *(RelocatableHeapRecord**)(pNode + 0x20) = pRec;
            pRec->m_pObject = (Unk_RelocatableObject*)pNode;
            index = recIndex;
        }
    }
    if (pIndex)
        *pIndex = index;
    return pNode;
}

// @func 0x009bb6b0
// Name: ReleaseNode [string-evidence: assert function name].
void Unk_SnapshotNodeHeap::ReleaseNode(uint32_t idx)
{
    RECON_ASSERT(idx < m_reloHeap.GetMaxRecordCount(), "idx < m_reloHeap.GetMaxRecordCount()",
                 SNAPSHOT_NODE_HEAP_FILE, "ReleaseNode", 0x7d);
    RelocatableHeapRecord* pRec = m_reloHeap.GetRecord(idx);
    if (pRec)
        m_reloHeap.sub_09881a0(pRec);
}

// @func 0x009bb760
uint32_t Unk_SnapshotNodeHeap::GetMaxNodeCount() const
{
    return m_reloHeap.GetMaxRecordCount();
}
