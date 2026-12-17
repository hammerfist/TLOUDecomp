// relocatable-heap.h
//
// Provisional declarations shared by relocatable-heap.cpp (TU 1015) and
// relocatable-heap-rec.cpp (TU 1016).  NOT the original header; written by
// recon-mem.  Tags: [V] access verified in the machine code, [I] inferred role,
// [N] name evidenced by assert / message text.
//
// RelocatableHeap [N] ('RelocatableHeap::AllocBlock()' etc.) hands out blocks
// that may be moved later to close gaps.  Every block is described by a
// RelocatableHeapRecord [N] ('sizeof(RelocatableHeapRecord)') taken from a
// fixed array that sits in front of the heap memory.  Records are kept in two
// circular lists with sentinel records embedded in the heap: the active list
// (m_head .. m_tail, in address order) and the dead (free record) list.  The
// object living in a block (record +0x08) is polymorphic: slot +0x20 says
// whether it may be moved, slot +0x10 fixes its pointers after a move.
//
// Other agents' files use their own local views of these types
// (src/shared/ndlib/process/process-heap.cpp, process-mgr.cpp, process.cpp,
// src/unsorted/tu_1206.cpp); they do not include this header.
#ifndef RECON_NDLIB_MEMORY_RELOCATABLE_HEAP_H
#define RECON_NDLIB_MEMORY_RELOCATABLE_HEAP_H

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"    // RECON_ASSERT (inline GetRecord)
#include "unk/memory.h"    // Unk_SpinLock, Unk_SpinLockAcquire/Release, sub_0c76d00

// Object stored in a relocatable block (type UNRESOLVED; slots +0x00/+0x08/+0x18 unknown).
class Unk_RelocatableObject
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10(int64_t delta, uintptr_t lo, uintptr_t hi);   // +0x10 [V] called after a move: fix pointers in [lo, hi) by delta [I]
    virtual void vf_18();
    virtual bool vf_20();                                            // +0x20 [V] true when the block may be moved [I]
};

// Pointer fix-up used by every Relocate function of both TUs: a pointer inside
// [lo, hi) (and not NULL) is moved by delta.  INFERRED: an inline template
// helper of the original headers.
template <typename T>
static inline void Unk_RelocatePointer(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    // Q14: compared as char* rather than uintptr_t; same result, original test order [V 0x989df0].
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// 0x28 bytes (sizeof from 'maxNumItems * sizeof(RelocatableHeapRecord)' = count * 0x28).
struct RelocatableHeapRecord
{
    uint8_t*               m_pMem;            // +0x00 [V][N 'm_pMem']
    Unk_RelocatableObject* m_pObject;         // +0x08 [V] object at the block start; set equal to m_pMem after a move
    RelocatableHeapRecord* m_pNext;           // +0x10 [V][N 'm_pNext']
    RelocatableHeapRecord* m_pPrev;           // +0x18 [V][N 'm_pPrev']
    uint32_t               m_allocatedSize;   // +0x20 [V] ('allocatedSize' in the Validate assert) [I member name]
    uint8_t                field_24;          // +0x24 [V] only read by the debug draw (selects the colour set)
    uint8_t                pad_25[3];

    void      sub_0989bc0(RelocatableHeapRecord* pPrev, RelocatableHeapRecord* pNext);  // clear + link
    void      sub_0989bf0(RelocatableHeapRecord* pPrev, RelocatableHeapRecord* pNext);  // link between
    uint64_t  sub_0989c10() const;   // size aligned to the heap alignment
    uint64_t  sub_0989c40() const;   // gap after this block (next->m_pMem - end)
    uint8_t*  sub_0989c80() const;   // end of the block (aligned)
    void      sub_0989cb0();         // unlink
    bool      Validate() const;      // [N 'Validate']
    void      sub_0989df0(int64_t delta, uintptr_t lo, uintptr_t hi);   // relocate the four pointers
};

uint32_t sub_0988990();   // 0x988990: block alignment, 0x80 (also declared in unk/process.h)
uint32_t sub_09889a0();   // 0x9889a0: free-memory fill pattern, 0x7fbbeeee

// Parameters of the debug draw (0x1c bytes, constructed by 0x987220).
struct Unk_RelocHeapDrawParams
{
    Unk_RelocHeapDrawParams();   // 0x987220
    int32_t field_00;   // +0x00 [V] x origin (screen value +0x3c)
    int32_t field_04;   // +0x04 [V] y origin (screen value +0x40)
    int32_t field_08;   // +0x08 [V] x offset, 0x14
    int32_t field_0c;   // +0x0c [V] y offset, 5
    int32_t field_10;   // +0x10 [V] bar height, 8
    int32_t field_14;   // +0x14 [V] bar width in pixels (screen value +0x34 - 0x28)
    uint8_t field_18;   // +0x18 [V] 1; not read here
};

class RelocatableHeap
{
public:
    typedef void (*RelocCallback)(RelocatableHeapRecord* pRec, uint64_t size, int64_t delta);

    RelocatableHeap();                                   // 0x987260
    virtual void vf_00();                                // 0x987560 (only virtual slot)

    void Init(void* pMem, uint64_t numBytes, uint32_t maxNumItems, uint32_t a4, uint32_t a5);  // 0x9872e0 [N 'Init']
    void sub_0987440();                                  // (re)build the lists, fill the memory
    bool ValidateInternal(bool force);                   // 0x9875f0 [N]
    void sub_0987870();                                  // per-update relocation step
    void sub_0987ac0(int64_t delta, uintptr_t lo, uintptr_t hi);   // the heap itself moved
    void sub_0987be0();                                  // locked sub_0987440
    RelocatableHeapRecord* AllocBlock(uint64_t size, bool bLargest);  // 0x987c60 [N]
    RelocatableHeapRecord* sub_0987f10();                // record before the largest gap
    RelocatableHeapRecord* sub_0987f90(uint64_t size);   // first gap >= size from m_pFirstGap
    uint32_t sub_0987fe0();                              // total free bytes
    RelocatableHeapRecord* NewRecord();                  // 0x988030 [N]
    RelocatableHeapRecord* sub_0988090(uint64_t size, RelocatableHeapRecord* pStart);
    bool     sub_09880e0(uint64_t size);                 // locked: a gap and a record are available
    void     sub_09881a0(RelocatableHeapRecord* pRec);   // free a block
    void     sub_09882a0(RelocatableHeapRecord* pRec);   // put a record on the dead list
    void     sub_09882c0(RelocatableHeapRecord* pRec, uint64_t newSize);  // shrink a block
    void     sub_0988360();                              // fill every gap with the pattern
    RelocatableHeapRecord* sub_09883e0(uint64_t size, RelocatableHeapRecord* pStart);  // backwards gap search
    bool     sub_0988440(bool force);                    // locked ValidateInternal
    void     sub_09884d0(uint32_t numRelocs);            // shift blocks down by single steps
    void     sub_0988550(uint32_t numRelocs);            // move blocks down into gaps
    uint32_t sub_09887c0();                              // locked: bytes from the record array to the heap end
    uint32_t sub_0988840();                              // locked sub_0987fe0
    uint32_t sub_09888e0();                              // locked: largest gap
    void     CollapseGap(RelocatableHeapRecord* pRec);   // 0x9889b0 [N]
    void     ShiftRecordDown(RelocatableHeapRecord* pRec);   // 0x9889e0 [N]
    void     ShiftRecordUp(RelocatableHeapRecord* pRec);     // 0x988af0 [N]
    void     sub_0988bf0(RelocatableHeapRecord* pRec, uint8_t* pDest);  // move one block
    void     sub_0988c90(uint32_t numRelocs);            // move blocks up into gaps
    void     sub_0988f20();                              // alternate up / down step
    void     sub_0988fd0(RelocatableHeapRecord* pRec);   // move one block into the first gap that fits
    void     sub_0989190(void* a1, void* a2);            // empty (compiled-out debug output)
    void     sub_09891a0(void* pCtx, const Unk_RelocHeapDrawParams* pParams);  // debug draw
    void     sub_09899c0();                              // empty
    void     sub_09899d0(void* pMsgOutput, int a2, int a3);   // empty (compiled-out dump)

    // Inline accessors of the original header, seen through snapshot-node-heap.cpp (TU 1073):
    // assert 'iRec < m_maxRecordCount' in function 'GetRecord' of '.\ndlib/memory/relocatable-heap.h',
    // line 0x39 in the non-const and 0x3a in the const variant [I which is which];
    // 'm_reloHeap.GetMaxRecordCount()' names the count accessor.
    uint32_t GetMaxRecordCount() const { return m_maxRecordCount; }
    RelocatableHeapRecord* GetRecord(uint32_t iRec)
    {
        RECON_ASSERT(iRec < m_maxRecordCount, "iRec < m_maxRecordCount",
                     ".\\ndlib/memory/relocatable-heap.h", "GetRecord", 0x39);
        return &m_pRecords[iRec];
    }
    const RelocatableHeapRecord* GetRecord(uint32_t iRec) const
    {
        RECON_ASSERT(iRec < m_maxRecordCount, "iRec < m_maxRecordCount",
                     ".\\ndlib/memory/relocatable-heap.h", "GetRecord", 0x3a);
        return &m_pRecords[iRec];
    }

    RelocCallback          field_08;              // +0x08 [V] called before every move
    RelocatableHeapRecord  m_head;                // +0x10 [V] sentinel at the heap start [I name]
    RelocatableHeapRecord  m_tail;                // +0x38 [V] sentinel at the heap end [I name]
    RelocatableHeapRecord  m_deadList;            // +0x60 [V] sentinel of the free records [I name]
    RelocatableHeapRecord* m_pFirstGap;           // +0x88 [V][N]
    RelocatableHeapRecord* m_pRecords;            // +0x90 [V] record array (start of the Init memory) [I name]
    uint32_t               m_activeRecordCount;   // +0x98 [V][N]
    uint32_t               m_maxRecordCount;      // +0x9c [V][N]
    uint8_t*               m_pHeapStart;          // +0xa0 [V] after the records, 128-aligned [I name]
    uint8_t*               m_pHeapEnd;            // +0xa8 [V] 128-aligned down [I name]
    uint32_t               field_b0;              // +0xb0 [V] number of moves so far
    uint32_t               field_b4;              // +0xb4 [V] Init argument 4, not read in this TU
    uint32_t               field_b8;              // +0xb8 [V] moves per update, 10
    uint32_t               field_bc;              // +0xbc [V] Init argument 5: gap size to keep free (bytes)
    Unk_SpinLock           m_lock;                // +0xc0 [V] (+0xd0 cleared by the constructor)
    int32_t                field_e0;              // +0xe0 [V] debug draw: blocks per pixel column in zoom mode, 0x10
    int32_t                field_e4;              // +0xe4 [V] debug draw: index of the highlighted record, -1
    uint8_t                field_e8;              // +0xe8 .. +0xef cleared together by the constructor
    uint8_t                field_e9;
    uint8_t                field_ea;              // +0xea [V] debug draw zoom / scroll mode
    uint8_t                field_eb;              // +0xeb [V] gaps are filled with the pattern
    uint8_t                field_ec;              // +0xec [V] relocate by single shifts (sub_09884d0)
    uint8_t                field_ed;              // +0xed (read by process-heap.cpp)
    uint8_t                field_ee;
    uint8_t                field_ef;
    uint16_t               field_f0;              // +0xf0 [V] 0
    uint8_t                field_f2;              // +0xf2 [V] sub_0988f20 direction toggle
    uint8_t                field_f3;              // +0xf3 [V] vf_00 relocates when set, 1

private:
    RelocatableHeapRecord* FindGapFrom(RelocatableHeapRecord* p);   // inline helper, no address of its own
};

#endif // RECON_NDLIB_MEMORY_RELOCATABLE_HEAP_H
