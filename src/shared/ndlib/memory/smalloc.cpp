// smalloc.cpp
//
// TU 1012, 13 functions, 0x00985f90 .. 0x0098676f.  Reconstructed by recon-mem.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/memory/smalloc.cpp
//
// What it is: small-object allocation.  Two structures, declared in
// src/include/unk/ndlib-memory.h:
//  * a free-element list over one caller block (Init 0x986190), and
//  * a pool allocator: a singly linked list of pools of poolSizeBytes, each
//    followed by a 0x78-byte header (count, use count, 512 free bits, magic).
//    Pools come from the hook g_1520b08 (default: aligned operator new[]) and
//    go back through g_1520b10 (default: delete[]).
// The element allocate/free routines themselves are not in this TU (callers
// in TU ~1003, 0x915030..0x917cd0, inline them).
//
// Names from strings: Init (twice), pBlock, elemCapacity, elemBytes,
// FreeElem, poolSizeBytes, align.GetValue().  Class names UNRESOLVED.
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-memory.h"
#include "../../corelib/corelib-pilot-externs.h"   // sub_0c81130 (new[] aligned), sub_0c81070 (delete[])

// @func 0x00985f90 sym=_ZL11sub_0985f90PcmPKcz
// @func 0x00986050 sym=_ZL11sub_0986050PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0985f90, sub_0986050)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/memory/smalloc.cpp";

enum
{
    kPoolMagic       = 0x8a41c408,   // INFERRED role
    kPoolFreedMarker = 0xaf1caf1c,   // INFERRED role
    kPoolHeaderBytes = 0x78,
};

// @func 0x00986170
// Default pool allocation hook: aligned operator new[].  The third argument
// (passed by the pool code) is not used.
void* sub_0986170(uint32_t size, uint32_t align, uint32_t arg)
{
    (void)arg;
    return sub_0c81130(size, align);
}

// @func 0x00986180
// Default pool free hook.
void sub_0986180(void* p)
{
    if (p)
        sub_0c81070(p);
}

Unk_SmallocAllocFn g_1520b08 = sub_0986170;
Unk_SmallocFreeFn  g_1520b10 = sub_0986180;

// @func 0x00986190
// Free-list Init (function name from its asserts).  Links every element of
// the block; the list starts at the last element.
void sub_0986190(Unk_SmallocFreeList* self, void* pBlock, uint32_t elemBytes, uint32_t elemCapacity)
{
    RECON_ASSERT(pBlock, "pBlock", s_file, "Init", 0x23);
    RECON_ASSERT(elemCapacity != 0 && elemCapacity <= 0xFFFFu, "elemCapacity != 0 && elemCapacity <= 0xFFFFu",
                 s_file, "Init", 0x24);
    RECON_ASSERT(elemBytes >= sizeof(Unk_SmallocFreeElem), "elemBytes >= sizeof(FreeElem)", s_file, "Init", 0x25);
    self->m_pBlock = pBlock;
    self->field_08 = NULL;
    self->field_18 = 0;
    RECON_ASSERT((elemBytes & 0xFu) == 0u, "(elemBytes & 0xFu) == 0u", s_file, "Init", 0x2b);
    self->field_10 = 0;
    uint8_t* p = (uint8_t*)pBlock;
    for (uint64_t remaining = elemCapacity * elemBytes; remaining != 0; remaining -= elemBytes) {
        Unk_SmallocFreeElem* e = (Unk_SmallocFreeElem*)p;
        e->m_pNext = self->field_08;
        self->field_08 = e;
        p += elemBytes;
    }
}

// @func 0x00986300
// Pool allocator Init (function name from its asserts).
void sub_0986300(Unk_SmallocAllocator* self, uint32_t elemBytes, uint32_t poolSizeBytes, uint32_t align)
{
    RECON_ASSERT(elemBytes <= 0xFFFFu, "elemBytes <= 0xFFFFu", s_file, "Init", 0x3e);
    RECON_ASSERT(poolSizeBytes <= 0xFFFFu, "poolSizeBytes <= 0xFFFFu", s_file, "Init", 0x3f);
    RECON_ASSERT(align <= 0xFFFFu, "align.GetValue() <= 0xFFFFu", s_file, "Init", 0x40);
    self->field_08 = (uint16_t)elemBytes;
    self->field_0a = (uint16_t)poolSizeBytes;
    self->field_0c = (uint16_t)align;
    self->m_pHead = NULL;
}

// @func 0x009863f0
// Allocates one pool (elements + header) through the hook and constructs its
// header; NULL when the hook fails.  Not linked into the list.
Unk_SmallocPool* sub_09863f0(Unk_SmallocAllocator* self, uint32_t arg)
{
    const uint16_t elemBytes = self->field_08;
    const uint16_t poolSize = self->field_0a;
    const uint16_t count = (uint16_t)(poolSize / elemBytes);
    uint8_t* mem = (uint8_t*)g_1520b08(poolSize + kPoolHeaderBytes, self->field_0c, arg);
    if (mem == NULL)
        return NULL;
    Unk_SmallocPool* pPool = (Unk_SmallocPool*)(mem + poolSize);
    pPool->m_pNext = NULL;
    pPool->field_08 = 0;
    pPool->field_0c = (count + 63u) >> 6;
    pPool->field_18 = mem;
    pPool->field_10 = count;
    pPool->field_14 = elemBytes <= 0x200 ? elemBytes : 0x200;
    pPool->field_34 = kPoolMagic;
    pPool->field_20 = 0;
    for (int i = 0; i < 8; ++i)
        pPool->field_38[i] = ~0ull;
    return pPool;
}

// @func 0x009864e0
// Elements per pool (16-bit division).
uint32_t sub_09864e0(const Unk_SmallocAllocator* self)
{
    return (uint16_t)(self->field_0a / self->field_08);
}

// @func 0x009864f0
// Frees a pool through the hook.  The header is written once more after the
// memory has been released (0xaf1caf1c), as in the image.
void sub_09864f0(Unk_SmallocAllocator* self, Unk_SmallocPool* pPool)
{
    pPool->field_34 = 0;
    pPool->field_20 = 1;
    // Q14: Recover the allocation base before loading the free hook.
    auto* base = (uint8_t*)pPool - self->field_0a;
    g_1520b10(base);
    pPool->field_20 = kPoolFreedMarker;
}

// @func 0x00986530
// Unlinks and frees every pool with no element in use; returns how many.
uint32_t sub_0986530(Unk_SmallocAllocator* self)
{
    uint32_t numFreed = 0;
    Unk_SmallocPool** ppLink = &self->m_pHead;
    Unk_SmallocPool* pPool = self->m_pHead;
    while (pPool) {
        if (pPool->field_08 == 0) {
            *ppLink = pPool->m_pNext;
            Unk_SmallocPool* pNext = pPool->m_pNext;
            sub_09864f0(self, pPool);
            ++numFreed;
            pPool = pNext;
        } else {
            ppLink = &pPool->m_pNext;
            pPool = pPool->m_pNext;
        }
    }
    return numFreed;
}

// @func 0x009865d0
Unk_SmallocPool* sub_09865d0(const Unk_SmallocAllocator* self)
{
    return self->m_pHead;
}

// @func 0x009865e0
Unk_SmallocPool* sub_09865e0(const Unk_SmallocAllocator* self, const Unk_SmallocPool* pPool)
{
    (void)self;
    return pPool ? pPool->m_pNext : NULL;
}

// @func 0x009865f0
// Returns a pool with a free element, moved to the head of the list: the
// fullest non-full pool, else a new pool pushed at the head.
// Faithful quirks:
//  * the search only runs when the list has at least two pools, so with one
//    pool a new pool is always allocated even if the first one has room;
//  * the "previous" pointer of the candidate starts as the head itself, so when
//    the head stays the best candidate the move-to-front makes head->m_pNext
//    point to the head (the rest of the list is lost).  UNRESOLVED whether the
//    callers ever reach this case.
Unk_SmallocPool* sub_09865f0(Unk_SmallocAllocator* self, uint32_t arg)
{
    Unk_SmallocPool* pHead = self->m_pHead;
    if (pHead && pHead->m_pNext) {
        Unk_SmallocPool* pBest = pHead;
        Unk_SmallocPool* pBestPrev = pHead;
        Unk_SmallocPool* pPrev = pHead;
        for (Unk_SmallocPool* p = pHead->m_pNext; p; pPrev = p, p = p->m_pNext) {
            if (p->m_pNext)
                __builtin_prefetch(p->m_pNext);
            if (p->field_08 != p->field_10 &&
                (pBest->field_08 == pBest->field_10 || pBest->field_08 < p->field_08)) {
                pBestPrev = pPrev;
                pBest = p;
            }
        }
        if (pBest && pBest->field_08 != pBest->field_10) {
            pBestPrev->m_pNext = pBest->m_pNext;
            pBest->m_pNext = self->m_pHead;
            self->m_pHead = pBest;
            return pBest;
        }
    }
    Unk_SmallocPool* pPool = sub_09863f0(self, arg);
    if (pPool) {
        pPool->m_pNext = self->m_pHead;
        self->m_pHead = pPool;
    }
    return pPool;
}
