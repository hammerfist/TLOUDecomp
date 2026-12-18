// process-heap.cpp
//
// TU 1214, 5 functions, 0x00a75c50 .. 0x00a75fed.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-heap.cpp
//
// What it is: ProcessHeap, the relocatable heap (ndlib/memory/relocatable-heap.cpp,
// TU 1015) that holds the processes (g_1769bb0.field_1c0, 0x100 bytes).  It adds
// three members and a check that scans every block for a bad signature (left-over
// "droppings" after a process was freed); sub_0a75f90 makes every process validate
// its pointers and relocate in place (delta 0), then runs the scan.
// Names from strings: ProcessHeap::ScanForProcessDroppings (message and assert
// function name).  The base class name is from the TU 1015 path.  Rest INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/memory.h"          // ScanAlignedMemoryForBadSignature
#include "unk/msg.h"             // sub_0c845c0
#include "unk/nd-tu-statics.h"
#include "unk/process.h"
#include "unk/startup.h"         // sub_0c84610, sub_0c84a70

// Relocatable heap block record (as seen from here; tu_1206.cpp has a view too).
struct Unk_RelocHeapBlock
{
    uintptr_t           m_base;     // +0x00
    Process*            m_pObject;  // +0x08 [V] object living in the block (a Process here)
    Unk_RelocHeapBlock* m_pNext;    // +0x10 [V]
    U64                 field_18;
    U32                 m_size;     // +0x20 [V] relocation range size
};
U64   sub_0989c40(Unk_RelocHeapBlock* pBlock);   // 0x989c40 block size [I] (returns 64 bits: RelocatableHeapRecord::sub_0989c40)
void* sub_0989c80(Unk_RelocHeapBlock* pBlock);   // 0x989c80 block memory [I]
U32   sub_09889a0();                             // 0x9889a0 signature value [I]
void  sub_0a72cb0(void* heap, void* msgOutput, int mode, int flags);   // tu_1206.cpp (empty dump)

// Relocatable heap (TU 1015, not reconstructed).  One virtual slot (0x987560).
// dsize 0xf4: ProcessHeap places its members in the tail padding.
class RelocatableHeap
{
public:
    RelocatableHeap();               // 0x987260
    virtual void vf_00();            // 0x987560
    void sub_0988440(int a);         // 0x988440 called after a bad signature [I dump]

    U64                field_08;
    Unk_RelocHeapBlock m_head;       // +0x10 [V] list head (its m_pNext at +0x20 is the first block)
    Unk_RelocHeapBlock m_sentinel;   // +0x38 [V] address ends the walk
    U8                 pad_60[0xeb - 0x60];
    U8                 field_eb;     // +0xeb [V] scan requires it
    U8                 pad_ec;
    U8                 field_ed;     // +0xed [V] scan requires it
    U8                 pad_ee[5];
    U8                 field_f3;     // +0xf3 [V] scan requires it
};

class ProcessHeap : public RelocatableHeap
{
public:
    ProcessHeap();
    void ScanForProcessDroppings();

    U16 field_f4;   // +0xf4 [V] 0
    U8  field_f6;   // +0xf6 [V] 0
    U8  pad_f7[2];
    U8  field_f9;   // +0xf9 [V] 0
};

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/process/process-heap.cpp";

// @func 0x00a75c50 sym=_ZL11sub_0a75c50PcmPKcz
// @func 0x00a75d10 sym=_ZL11sub_0a75d10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a75c50, sub_0a75d10)

// @func 0x00a75e30 sym=_ZN11ProcessHeapC2Ev
// INFERRED: constructor (vtable vt_14ed5e0).
ProcessHeap::ProcessHeap()
{
    field_f4 = 0;
    field_f6 = 0;
    field_f9 = 0;
}

// @func 0x00a75e70
// Name: message 'ProcessHeap::ScanForProcessDroppings' and assert function name
// (expr 'false', line 0x165).  The walk starts at the list head itself.
void ProcessHeap::ScanForProcessDroppings()
{
    if (!field_ed || !field_f3 || !field_eb)
        return;
    Unk_RelocHeapBlock* pBlock = &m_head;
    do {
        const U32 size = (U32)sub_0989c40(pBlock);
        if (size) {
            void* pMem = sub_0989c80(pBlock);
            void* pBad = ScanAlignedMemoryForBadSignature(pMem, size, sub_09889a0());
            if (pBad) {
                sub_0a72cb0(this, sub_0c845c0(6), 2, 0);
                sub_0c84610(6);
                sub_0c84a70(" ProcessHeap::ScanForProcessDroppings: ERROR: found bad signature at "
                            "address 0x%010llX.\n", pBad);
                sub_0988440(0);
                RECON_ASSERT_FAIL("false", s_file, "ScanForProcessDroppings", "", 0x165);
            }
        }
        pBlock = pBlock->m_pNext;
    } while (pBlock != &m_sentinel);
}

// @func 0x00a75f90
// INFERRED: every process validates its pointers (slot +0xb8) and relocates by 0
// within its own block (slot +0x10), then the heap is scanned.
void sub_0a75f90(ProcessHeap* pHeap)
{
    for (Unk_RelocHeapBlock* pBlock = pHeap->m_head.m_pNext; pBlock != &pHeap->m_sentinel;
         pBlock = pBlock->m_pNext) {
        Process* p = pBlock->m_pObject;
        p->vf_b8();
        p->vf_10(0, (uintptr_t)p, (uintptr_t)p + pBlock->m_size);
    }
    pHeap->ScanForProcessDroppings();
}
