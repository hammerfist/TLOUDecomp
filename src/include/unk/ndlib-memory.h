// Provisional declarations for the ndlib/memory translation units
// (TU 1012 smalloc.cpp, 1013 unsorted, 1014 allocator-levelmem.cpp,
//  1015 relocatable-heap.cpp, 1016 relocatable-heap-rec.cpp).
// NOT an original header.  Owner: recon-mem; others may append.
// Tags: [V] access verified in the machine code, [I] inferred role,
// [N] name evidenced by assert text.
#ifndef UNK_NDLIB_MEMORY_H
#define UNK_NDLIB_MEMORY_H

#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"   // Unk_AllocContext, Unk_Allocator, sub_0c7d170

// ---------------------------------------------------------------------------
// smalloc.cpp (TU 1012): small-object pools.
// ---------------------------------------------------------------------------

// Free-element list over one caller block ('Init' asserts: pBlock,
// elemCapacity <= 0xFFFF, elemBytes >= sizeof(FreeElem), (elemBytes & 0xF) == 0).
struct Unk_SmallocFreeElem            // original 'FreeElem' [N]
{
    Unk_SmallocFreeElem* m_pNext;     // +0x00 [V]
};
struct Unk_SmallocFreeList
{
    void*                m_pBlock;    // +0x00 [V] ('pBlock')
    Unk_SmallocFreeElem* field_08;    // +0x08 [V] free list head (last element first)
    uint64_t             field_10;    // +0x10 [V] zeroed by Init
    uint32_t             field_18;    // +0x18 [V] zeroed by Init
    uint32_t             pad_1c;
};
void sub_0986190(Unk_SmallocFreeList* self, void* pBlock, uint32_t elemBytes, uint32_t elemCapacity);  // 'Init'

// Pool header, 0x78 bytes placed right after the pool's poolSizeBytes of elements.
struct Unk_SmallocPool
{
    Unk_SmallocPool* m_pNext;         // +0x00 [V]
    uint32_t         field_08;        // +0x08 [V] elements in use [I]
    uint32_t         field_0c;        // +0x0c [V] bit-array words, (count + 63) / 64
    uint32_t         field_10;        // +0x10 [V] element count (full when field_08 == field_10)
    uint32_t         field_14;        // +0x14 [V] min(elemBytes, 0x200)
    uint8_t*         field_18;        // +0x18 [V] start of the elements
    uint32_t         field_20;        // +0x20 [V] 0 live, 1 while being freed, 0xaf1caf1c freed
    uint8_t          pad_24[0x10];
    uint32_t         field_34;        // +0x34 [V] 0x8a41c408 while live (INFERRED: magic), 0 when freed
    uint64_t         field_38[8];     // +0x38 [V] free bits, all set by the constructor
};

// Pool allocator: a list of pools of one element size ('Init' asserts on
// elemBytes, poolSizeBytes, align.GetValue() <= 0xFFFF).
struct Unk_SmallocAllocator
{
    Unk_SmallocPool* m_pHead;         // +0x00 [V] pool list
    uint16_t         field_08;        // +0x08 [V] elemBytes
    uint16_t         field_0a;        // +0x0a [V] poolSizeBytes
    uint16_t         field_0c;        // +0x0c [V] align
    uint16_t         pad_0e;
};
void             sub_0986300(Unk_SmallocAllocator* self, uint32_t elemBytes, uint32_t poolSizeBytes, uint32_t align);  // 'Init'
Unk_SmallocPool* sub_09863f0(Unk_SmallocAllocator* self, uint32_t arg);   // allocate and construct a pool
uint32_t         sub_09864e0(const Unk_SmallocAllocator* self);           // elements per pool
void             sub_09864f0(Unk_SmallocAllocator* self, Unk_SmallocPool* pPool);   // free a pool
uint32_t         sub_0986530(Unk_SmallocAllocator* self);                 // free every empty pool, returns the count
Unk_SmallocPool* sub_09865d0(const Unk_SmallocAllocator* self);           // first pool
Unk_SmallocPool* sub_09865e0(const Unk_SmallocAllocator* self, const Unk_SmallocPool* pPool);  // next pool
Unk_SmallocPool* sub_09865f0(Unk_SmallocAllocator* self, uint32_t arg);   // pool with space (moved to front) or a new one

// Memory hooks of the pools (.data, initialised to the two functions below).
typedef void* (*Unk_SmallocAllocFn)(uint32_t size, uint32_t align, uint32_t arg);
typedef void  (*Unk_SmallocFreeFn)(void* p);
extern Unk_SmallocAllocFn g_1520b08;
extern Unk_SmallocFreeFn  g_1520b10;
void* sub_0986170(uint32_t size, uint32_t align, uint32_t arg);   // operator new[] with alignment; arg unused
void  sub_0986180(void* p);                                       // delete[] unless NULL

// ---------------------------------------------------------------------------
// TU 1013 (no path): address range of an allocator context.
// ---------------------------------------------------------------------------
struct Unk_AllocContextRange
{
    uint8_t* field_00;   // +0x00 [V] allocator base (slot +0x88), NULL without allocator
    uint8_t* field_08;   // +0x08 [V] base + size (slot +0x90)
    uint32_t field_10;   // +0x10 [V] context id
};
void sub_0986950(Unk_AllocContextRange* self, const Unk_AllocContext* context);

// ---------------------------------------------------------------------------
// ndlib/io types used by allocator-levelmem.cpp (not reconstructed; opaque).
// ---------------------------------------------------------------------------
struct Unk_Package;                  // package-mgr.cpp: 0x2a8-byte package records ('pPackage')
struct Unk_PackageMgr;               // g_1754d68 [I]
struct Unk_LoadingHeap               // loadingheap.cpp, g_1754c10 [I]
{
    uint8_t* field_00;               // +0x00 [V] base (levelmem slot +0x88)
    uint8_t  pad_08[0x20];
    uint32_t field_28;               // +0x28 [V] page size [I]
    uint32_t pad_2c;
    uint32_t field_30;               // +0x30 [V] page count [I]
};
extern Unk_PackageMgr  g_1754d68;
extern Unk_LoadingHeap g_1754c10;
extern uint32_t        g_1754d18;    // LoadingHeap::s_PageSize [N] (assert text)
void*        sub_0a58530(Unk_PackageMgr* mgr, Unk_Package* pPackage, uint32_t size, uint32_t align,
                         const char* file, int line, const char* func);   // package-mgr.cpp: allocate for a package
Unk_Package* sub_0a583b0(Unk_PackageMgr* mgr, const void* p);           // package-mgr.cpp: package owning p, or NULL
bool         sub_0a501f0(Unk_LoadingHeap* heap, const void* p);         // loadingheap.cpp: p inside the heap

#endif // UNK_NDLIB_MEMORY_H
