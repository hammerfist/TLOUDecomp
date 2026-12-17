// relocatable-heap-rec.cpp
//
// TU 1016, 10 functions, 0x009899e0 .. 0x00989e56.  Reconstructed by recon-mem.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/memory/relocatable-heap-rec.cpp
//
// What it is: the members of RelocatableHeapRecord (one block of a
// RelocatableHeap, see relocatable-heap.h): list links, size / end / gap
// queries, validation and pointer relocation.
// Names from strings: Validate, m_pPrev, m_pNext, m_pMem, allocatedSize.
#include "unk/assert.h"
#include "unk/nd-tu-statics.h"
#include "relocatable-heap.h"

// @func 0x009899e0 sym=_ZL11sub_09899e0PcmPKcz
// @func 0x00989aa0 sym=_ZL11sub_0989aa0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09899e0, sub_0989aa0)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/memory/relocatable-heap-rec.cpp";

// @func 0x00989bc0
// Clears the record, then links it between pPrev and pNext (either may be NULL).
void RelocatableHeapRecord::sub_0989bc0(RelocatableHeapRecord* pPrev, RelocatableHeapRecord* pNext)
{
    m_pMem = NULL;
    m_allocatedSize = 0;
    field_24 = 0;
    m_pPrev = pPrev;
    m_pNext = pNext;
    if (pPrev)
        pPrev->m_pNext = this;
    if (pNext)
        pNext->m_pPrev = this;
}

// @func 0x00989bf0
// Links the record between pPrev and pNext (either may be NULL).
void RelocatableHeapRecord::sub_0989bf0(RelocatableHeapRecord* pPrev, RelocatableHeapRecord* pNext)
{
    m_pPrev = pPrev;
    m_pNext = pNext;
    if (pPrev)
        pPrev->m_pNext = this;
    if (pNext)
        pNext->m_pPrev = this;
}

// @func 0x00989c10
// Allocated size rounded up to the heap alignment (sub_0988990, 0x80).
uint64_t RelocatableHeapRecord::sub_0989c10() const
{
    const uint64_t size = m_allocatedSize;
    const uint64_t align = sub_0988990();
    return (size + align - 1) & ~(align - 1);
}

// @func 0x00989c40
// Free bytes between the end of this block and the next block.
uint64_t RelocatableHeapRecord::sub_0989c40() const
{
    return m_pNext->m_pMem - (m_pMem + sub_0989c10());
}

// @func 0x00989c80
uint8_t* RelocatableHeapRecord::sub_0989c80() const
{
    return m_pMem + sub_0989c10();
}

// @func 0x00989cb0
// Unlinks the record from its list and clears both links.
void RelocatableHeapRecord::sub_0989cb0()
{
    RelocatableHeapRecord* pPrev = m_pPrev;
    RelocatableHeapRecord* pNext = m_pNext;
    if (pPrev)
        pPrev->m_pNext = pNext;
    if (pNext)
        pNext->m_pPrev = pPrev;
    m_pNext = NULL;
    m_pPrev = NULL;
}

// @func 0x00989ce0
// Function name and texts from its asserts.
bool RelocatableHeapRecord::Validate() const
{
    const uint32_t allocatedSize = m_allocatedSize;
    RECON_ASSERT(m_pPrev, "m_pPrev", s_file, "Validate", 0x51);
    RECON_ASSERT(m_pPrev->m_pNext == this, "m_pPrev->m_pNext == this", s_file, "Validate", 0x52);
    RECON_ASSERT(((m_pMem == NULL) && (allocatedSize == 0)) || ((m_pMem != NULL) && (allocatedSize > 0)),
                 "((m_pMem == NULL) && (allocatedSize == 0)) || ((m_pMem != NULL) && (allocatedSize > 0))",
                 s_file, "Validate", 0x54);
    return m_pPrev && m_pPrev->m_pNext == this &&
           (((m_pMem == NULL) && (allocatedSize == 0)) || ((m_pMem != NULL) && (allocatedSize > 0)));
}

// @func 0x00989df0
// The memory holding this record moved: fix the four pointers that point
// into [lo, hi).
void RelocatableHeapRecord::sub_0989df0(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocatePointer(m_pMem, delta, lo, hi);
    Unk_RelocatePointer(m_pObject, delta, lo, hi);
    Unk_RelocatePointer(m_pNext, delta, lo, hi);
    Unk_RelocatePointer(m_pPrev, delta, lo, hi);
}
