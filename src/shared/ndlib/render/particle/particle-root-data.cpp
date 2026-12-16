// shared/src/ndlib/render/particle/particle-root-data.cpp (TU 1331, 0xb7a7b0..0xb7af26, 19 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// Particle root data: per-effect records kept in a relocatable heap (0x100-byte object
// of a class derived from RelocatableHeap, vtable 0x14f1f18 with one slot), which is
// compacted a few blocks per call.
//
// Names with image evidence: GetRootData, 'prd' (assert text), GetRecord, iRec,
// m_maxRecordCount (assert in relocatable-heap.h).  RelocatableHeap::Init /
// ValidateInternal / AllocBlock are curated names.  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"

#define PARTICLE_ROOT_DATA_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/particle-root-data.cpp"

// @func 0x00b7a7b0 sym=_ZL11sub_0b7a7b0PcmPKcz
// @func 0x00b7a870 sym=_ZL11sub_0b7a870PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b7a7b0, sub_0b7a870)

void* sub_0c81090(size_t size, uint32_t align);   // aligned operator new
void* sub_0c810b0(size_t size, uint32_t align);   // aligned operator new[]

// Heap block record (0x28 bytes), other TU. [V]
struct Unk_RelocBlock
{
    uint8_t*        m_pData;   // +0x00
    uint64_t        field_08;
    Unk_RelocBlock* m_pNext;   // +0x10 address order
    Unk_RelocBlock* m_pPrev;   // +0x18
    uint64_t        field_20;
};
size_t sub_0989c10(const Unk_RelocBlock* pBlock);   // block size
size_t sub_0989c40(const Unk_RelocBlock* pBlock);   // free bytes after the block [I]

// RelocatableHeap (methods in another TU; layout as used here). [V]
class RelocatableHeap
{
public:
    RelocatableHeap();                                                         // 0x987260
    virtual void vf_00();
    void Init(void* pMem, size_t size, uint32_t maxRecords, uint32_t unk4, uint32_t unk5);  // 0x9872e0
    void ValidateInternal(uint32_t unk);                                       // 0x9875f0
    Unk_RelocBlock* AllocBlock(size_t size, uint32_t unk);                     // 0x987c60

    // relocatable-heap.h (line 0x39)
    Unk_RelocBlock* GetRecord(uint32_t iRec)
    {
        RECON_ASSERT(iRec < m_maxRecordCount, "iRec < m_maxRecordCount", ".\\ndlib/memory/relocatable-heap.h",
                     "GetRecord", 0x39);
        return &m_pRecords[iRec];
    }

    uint8_t          pad_08[0x30];
    Unk_RelocBlock   m_list;            // +0x38 block list sentinel
    uint8_t          pad_60[0x28];
    Unk_RelocBlock*  m_pCursor;         // +0x88 compaction position
    Unk_RelocBlock*  m_pRecords;        // +0x90
    uint32_t         pad_98;
    uint32_t         m_maxRecordCount;  // +0x9c
    uint64_t         field_a0;
    uint64_t         field_a8;
    int32_t          m_numMoves;        // +0xb0 blocks moved
    uint32_t         pad_b4;
    int32_t          m_movesPerStep;    // +0xb8
    uint32_t         pad_bc;
    int64_t          m_lock;            // +0xc0
    uint8_t          pad_c8[0x38];
};
void     sub_0987be0(RelocatableHeap* pHeap);
bool     sub_09880e0(RelocatableHeap* pHeap, size_t size);        // can allocate [I]
void     sub_09881a0(RelocatableHeap* pHeap, Unk_RelocBlock* pRec); // free
uint32_t sub_09887c0(RelocatableHeap* pHeap);
uint32_t sub_0988840(RelocatableHeap* pHeap);

class Unk_ParticleRootHeap : public RelocatableHeap
{
public:
    virtual void vf_00();
    void MoveBlock(Unk_RelocBlock* pBlock, uint8_t* pDest);
    void MoveBlockDown(Unk_RelocBlock* pBlock);
    void Compact(int32_t numMoves);
};

void* operator new(size_t size, uint32_t align) { return sub_0c81090(size, align); }   // INFERRED

// @func 0x00b7a990
void Unk_ParticleRootHeap::MoveBlock(Unk_RelocBlock* pBlock, uint8_t* pDest)
{
    size_t size = sub_0989c10(pBlock);
    __builtin_memmove(pDest, pBlock->m_pData, size);
    pBlock->m_pData = pDest;
    m_numMoves++;
}

// @func 0x00b7a9d0
// Moves a block down over the free space after its predecessor.
void Unk_ParticleRootHeap::MoveBlockDown(Unk_RelocBlock* pBlock)
{
    Unk_RelocBlock* pPrev = pBlock->m_pPrev;
    // Q14: the predecessor's free space is read before m_pData (0xb7a9e9), as from a local.
    size_t prevSize = sub_0989c40(pPrev);
    uint8_t* pDest = pBlock->m_pData - prevSize;
    size_t size = sub_0989c10(pBlock);
    __builtin_memmove(pDest, pBlock->m_pData, size);
    pBlock->m_pData = pDest;
    m_numMoves++;
    if (m_pCursor == pPrev)
        m_pCursor = pBlock;
}

// @func 0x00b7aa30
// Moves up to numMoves blocks after the cursor.
void Unk_ParticleRootHeap::Compact(int32_t numMoves)
{
    if (m_pCursor == &m_list)
        return;
    Unk_RelocBlock* pBlock = m_pCursor->m_pNext;
    if (pBlock == &m_list)
        return;
    numMoves += m_numMoves;
    do {
        if (sub_0989c40(pBlock->m_pPrev)) {
            MoveBlockDown(pBlock);
            if (m_numMoves == numMoves)
                return;
        }
        pBlock = pBlock->m_pNext;
    } while (pBlock != &m_list);
}

// @func 0x00b7aaf0
// Slot 0: one compaction step under the heap lock.
void Unk_ParticleRootHeap::vf_00()
{
    Unk_SpinLockAcquire(&m_lock);
    ValidateInternal(0);
    Compact(m_movesPerStep);
    ValidateInternal(0);
    Unk_SpinLockRelease(&m_lock);
}

class Unk_ParticleRootData
{
public:
    void Init(uint32_t maxRecords, uint32_t size);
    void sub_0b7aca0();
    void Step();
    int32_t Alloc(size_t count);
    void Free(uint32_t index);
    Unk_RelocBlock* GetRecord(uint32_t index);
    int32_t GetIndex(Unk_RelocBlock* pRec);
    size_t GetSize(uint32_t index);
    void* GetRootData(uint32_t index);
    uint64_t GetA0();
    uint64_t GetA8();
    size_t sub_0b7aef0();
    size_t sub_0b7af00();

    RelocatableHeap* m_pHeap;       // +0x00
    uint32_t         m_maxRecords;  // +0x08
};

// @func 0x00b7ac20
// Caller sub_08c5200.
void Unk_ParticleRootData::Init(uint32_t maxRecords, uint32_t size)
{
    m_maxRecords = maxRecords;
    m_pHeap = new (0x10) Unk_ParticleRootHeap;
    // Q14: m_pHeap is reloaded after the allocation (0xb7ac75), as when the memory is a local.
    void* pMem = sub_0c810b0(size, 0x10);
    m_pHeap->Init(pMem, size, maxRecords, 1, 0);
}

// @func 0x00b7aca0
void Unk_ParticleRootData::sub_0b7aca0()
{
    sub_0987be0(m_pHeap);
}

// @func 0x00b7acb0
// Caller sub_08c7180.
void Unk_ParticleRootData::Step()
{
    m_pHeap->vf_00();
}

// @func 0x00b7acc0
// Record of 0x150 + 4 * count bytes; its index, -1 when the heap is full.
int32_t Unk_ParticleRootData::Alloc(size_t count)
{
    size_t size = count * 4 + 0x150;
    if (sub_09880e0(m_pHeap, size)) {
        Unk_RelocBlock* pRec = m_pHeap->AllocBlock(size, 0);
        if (pRec)
            return (int32_t)(pRec - m_pHeap->m_pRecords);
    }
    return -1;
}

// @func 0x00b7ad20
void Unk_ParticleRootData::Free(uint32_t index)
{
    RelocatableHeap* pHeap = m_pHeap;
    if (index < pHeap->m_maxRecordCount && pHeap->m_pRecords[index].m_pData)
        sub_09881a0(pHeap, &pHeap->m_pRecords[index]);
}

// @func 0x00b7ad50
// 11 callers (script functions kill-particles, set-effect-*).
Unk_RelocBlock* Unk_ParticleRootData::GetRecord(uint32_t index)
{
    return m_pHeap->GetRecord(index);
}

// @func 0x00b7adb0
int32_t Unk_ParticleRootData::GetIndex(Unk_RelocBlock* pRec)
{
    return (int32_t)(pRec - m_pHeap->m_pRecords);
}

// @func 0x00b7add0
size_t Unk_ParticleRootData::GetSize(uint32_t index)
{
    RelocatableHeap* pHeap = m_pHeap;
    if (index < pHeap->m_maxRecordCount)
        return sub_0989c10(&pHeap->m_pRecords[index]);
    return 0;
}

// @func 0x00b7ae00
// Name: GetRootData [string-evidence: assert function name, expression 'prd',
// message 'Invalid root data index %d!' (0xbb)].
void* Unk_ParticleRootData::GetRootData(uint32_t index)
{
    void* prd = m_pHeap->GetRecord(index)->m_pData;
    RECON_ASSERTF(prd, "prd", PARTICLE_ROOT_DATA_FILE, "GetRootData", 0xbb, "Invalid root data index %d!", index);
    return prd;
}

// @func 0x00b7aed0
uint64_t Unk_ParticleRootData::GetA0()
{
    return m_pHeap->field_a0;
}

// @func 0x00b7aee0
uint64_t Unk_ParticleRootData::GetA8()
{
    return m_pHeap->field_a8;
}

// @func 0x00b7aef0
size_t Unk_ParticleRootData::sub_0b7aef0()
{
    return sub_09887c0(m_pHeap);
}

// @func 0x00b7af00
size_t Unk_ParticleRootData::sub_0b7af00()
{
    return sub_09887c0(m_pHeap) - sub_0988840(m_pHeap);
}
