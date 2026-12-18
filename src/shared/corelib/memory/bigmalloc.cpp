// bigmalloc.cpp
//
// TU 1503, 27 functions, 0x00c77780 .. 0x00c78df2.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/bigmalloc.cpp'
// is the file argument of every assertion here (tus.path_evidence =
// unique-cpp-path-string).
//
// What it is: a boundary-tag heap over one caller-supplied block, with an
// intrusive doubly linked free list (first fit, inserts at the front) and a
// spin lock.  Layout: src/include/unk/memory.h.  The pool allocator
// (allocator-pool.cpp, TU 1511) embeds one at +0x50.
//
// The class name is not in the image (assert strings carry unqualified function
// names), so methods are written as free functions taking the heap pointer;
// the ABI is the same as for member functions.
//
// Names from assert strings: Init, IsValidPtr, SetUserDataForAllocation,
// GetUserDataForAllocation, VisitAllNodes, Node, kSentinel, m_freeList, m_pNext,
// m_memSize, m_header, m_magic, pCallback; from the validation messages:
// m_allocSize, m_freeSize, m_overheadSize.
#include <string.h>

#include "unk/memory.h"
#include "unk/startup.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/bigmalloc.cpp";

typedef Unk_BigMallocNode Node;

// Inlined helpers (no out-of-line copy is used by the functions below).
static inline int32_t AbsSize(int32_t v)
{
    return v > 0 ? v : -v;                           // neg; cmovl here, test; cmovg at 0xc77a1c (v > 0 form)
}

static inline Node* NextNode(Node* pNode)
{
    return (Node*)((uint8_t*)pNode + AbsSize(pNode->m_header.field_04));
}

static inline Node* PrevNode(Node* pNode)
{
    return (Node*)((uint8_t*)pNode + -AbsSize(pNode->m_header.field_00));  // Q14: 32-bit negate, then movsxd + add
}

static inline Node* NodeFromPtr(void* p)
{
    return (Node*)((uint8_t*)p - sizeof(Unk_BigMallocNodeHeader));
}

// INFERRED: debug hook inlined at the start and end of allocate / free / resize.
// When g_1aa4ed8 names an allocator context whose allocator embeds this heap at
// +0x50 (the pool allocator layout), the whole heap is validated.
static inline void MaybeValidate(Unk_BigMallocHeap* pHeap)
{
    uint32_t ctxId = g_1aa4ed8;
    if (ctxId != 0) {
        Unk_AllocContext ctx;
        ctx.field_00 = ctxId;
        if ((uint8_t*)sub_0c7d170(&ctx) + 0x50 == (uint8_t*)pHeap)
            sub_0c77f60(pHeap);
    }
}

// Field-wise clear shared by the constructor and sub_0c77810.  m_overheadSize
// (+0x34) is NOT cleared (the 32-byte stores cover +0x00..+0x33 and the 16-byte
// store +0x38..+0x47).
static inline void ClearFields(Unk_BigMallocHeap* pHeap)
{
    pHeap->m_freeList.m_header.field_00 = 0;
    pHeap->m_freeList.m_header.field_04 = 0;
    pHeap->m_freeList.m_header.m_magic  = 0;
    pHeap->m_freeList.m_header.field_0c = 0;
    pHeap->m_freeList.m_pNext           = NULL;
    pHeap->m_freeList.field_18          = NULL;
    pHeap->field_20                     = NULL;
    pHeap->m_memSize                    = 0;
    pHeap->m_freeSize                   = 0;
    pHeap->m_allocSize                  = 0;
    pHeap->field_38                     = 0;
    pHeap->field_3c                     = 0;
    pHeap->field_40                     = 0;
    pHeap->m_magic                      = 0;
}

// @func 0x00c77780
// INFERRED: constructor.  The lock word is reset with a plain xchg (no sfence)
// before the first acquisition.
void sub_0c77780(Unk_BigMallocHeap* pHeap)
{
    __sync_lock_test_and_set(&pHeap->field_50.m_word, (int64_t)0);   // xchg [rdi+0x50], 0
    pHeap->field_50.field_10 = 0;
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    ClearFields(pHeap);
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
}

// @func 0x00c77810
// INFERRED: Clear / reset to the uninitialised state, under the lock.
void sub_0c77810(Unk_BigMallocHeap* pHeap)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    ClearFields(pHeap);
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
}

// @func 0x00c77890
// INFERRED: destructor.  Clears +0x20..+0x33 and +0x38..+0x47, no lock.
void sub_0c77890(Unk_BigMallocHeap* pHeap)
{
    pHeap->field_20    = NULL;
    pHeap->m_memSize   = 0;
    pHeap->m_freeSize  = 0;
    pHeap->m_allocSize = 0;
    pHeap->field_38    = 0;
    pHeap->field_3c    = 0;
    pHeap->field_40    = 0;
    pHeap->m_magic     = 0;
}

// @func 0x00c778b0
// Re-initialise over the remembered block (tail call to Init).  No callers.
void sub_0c778b0(Unk_BigMallocHeap* pHeap)
{
    if (pHeap->field_20 != NULL && pHeap->m_memSize != 0)
        sub_0c778d0(pHeap, pHeap->field_20, pHeap->m_memSize);
}

// @func 0x00c778d0
// Name evidence: assert function string 'Init' (lines 0x75 and 0x8c).
void sub_0c778d0(Unk_BigMallocHeap* pHeap, void* mem, uint32_t size)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);

    if (!(size < 0x7FFFFFFF))                        // unsigned compare (jb)
        RECON_ASSERT_FAIL("size < 0x7FFFFFFF", s_file, "Init", "", 0x75);

    pHeap->field_20  = mem;
    pHeap->m_memSize = size;
    pHeap->m_magic   = sub_0c6f800();

    pHeap->m_freeList.m_header.field_00 = kBigMallocSentinel;
    pHeap->m_freeList.m_header.field_04 = kBigMallocSentinel;
    pHeap->m_freeList.m_header.m_magic  = pHeap->m_magic;
    pHeap->m_freeList.m_pNext           = NULL;
    pHeap->m_freeList.field_18          = NULL;

    // 'm_memSize - sizeof(Node) <= -(kSentinel + 1)': size_t arithmetic,
    // the right side sign-extends to 0xffffffffb5454110.
    if (!(pHeap->m_memSize - sizeof(Node) <= (size_t)(int64_t)-(kBigMallocSentinel + 1)))
        RECON_ASSERT_FAIL("m_memSize - sizeof(Node) <= -(kSentinel + 1)", s_file, "Init", "", 0x8c);

    Node* pNode = (Node*)mem;
    pNode->m_header.m_magic  = pHeap->m_magic;
    pNode->m_header.field_00 = kBigMallocSentinel;
    pNode->m_header.field_04 = (int32_t)(pHeap->m_memSize - sizeof(Node));
    pHeap->m_freeList.m_pNext = pNode;
    pNode->field_18           = &pHeap->m_freeList;

    Node* pEnd = NextNode(pNode);
    pEnd->m_header.field_00 = pNode->m_header.field_04;
    pEnd->m_header.field_04 = kBigMallocSentinel;
    pEnd->m_header.m_magic  = pHeap->m_magic;
    pEnd->m_pNext           = NULL;
    pEnd->field_18          = pNode;
    pNode->m_pNext          = pEnd;

    pHeap->field_40       = 1;
    pHeap->m_freeSize     = pNode->m_header.field_04;
    // One 16-byte store of the rodata constant {0, 0x40, 0, 1} at 0x11991e0.
    pHeap->m_allocSize    = 0;
    pHeap->m_overheadSize = 0x40;
    pHeap->field_38       = 0;
    pHeap->field_3c       = 1;

    Unk_SpinLockRelease(&pHeap->field_50.m_word);
}

// @func 0x00c77a80
// Out-of-line copy of the "next physical node" accessor.  No callers; `this`
// unused.  INFERRED: an inline member emitted once in this TU.
Node* sub_0c77a80(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    (void)pHeap;
    return NextNode(pNode);
}

// @func 0x00c77aa0
// Name evidence: assert function string 'IsValidPtr' (line 0xc4).
// True when p lies in the managed block, carries the heap magic and is allocated.
bool IsValidPtr(Unk_BigMallocHeap* pHeap, void* p)
{
    if (p == NULL)
        return false;
    if ((uint8_t*)p < (uint8_t*)pHeap->field_20)
        return false;
    if ((uint8_t*)p >= (uint8_t*)pHeap->field_20 + pHeap->m_memSize)
        return false;

    if (!(pHeap->m_freeList.m_pNext != 0))
        RECON_ASSERT_FAIL("m_freeList.m_pNext != 0", s_file, "IsValidPtr", "", 0xc4);

    Node* pNode = NodeFromPtr(p);
    if (pNode->m_header.m_magic != pHeap->m_magic)
        return false;
    return pNode->m_header.field_04 < 0;             // shr eax, 0x1f
}

// INFERRED: both bounds are computed before either compare.
static inline bool InRange(void* p, uint8_t* pLo, uint8_t* pHi)
{
    return (uint8_t*)p >= pLo && (uint8_t*)p < pHi;
}

// @func 0x00c77b30
// INFERRED role: p inside [field_20, field_20 + m_memSize).
bool sub_0c77b30(Unk_BigMallocHeap* pHeap, void* p)
{
    uint8_t* pMem = (uint8_t*)pHeap->field_20;
    return InRange(p, pMem, pMem + pHeap->m_memSize);
}

// @func 0x00c77b50
// Name evidence: assert function string 'SetUserDataForAllocation' (line 0xdf).
void SetUserDataForAllocation(Unk_BigMallocHeap* pHeap, void* p, uint32_t userData)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    Node* pNode = NodeFromPtr(p);
    if (!(pNode->m_header.m_magic == pHeap->m_magic))
        RECON_ASSERT_FAIL("pNode->m_header.m_magic == m_magic", s_file, "SetUserDataForAllocation", "", 0xdf);
    pNode->m_header.field_0c = userData;
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
}

// @func 0x00c77c10
// Name evidence: assert function string 'GetUserDataForAllocation' (line 0xed).
uint32_t GetUserDataForAllocation(Unk_BigMallocHeap* pHeap, void* p)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    Node* pNode = NodeFromPtr(p);
    if (!(pNode->m_header.m_magic == pHeap->m_magic))
        RECON_ASSERT_FAIL("pNode->m_header.m_magic == m_magic", s_file, "GetUserDataForAllocation", "", 0xed);
    uint32_t userData = pNode->m_header.field_0c;
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
    return userData;
}

// @func 0x00c77cd0
// INFERRED role: allocate (first fit).  Returns NULL when no free node fits.
// A free node is split when more than 0x3f bytes would remain; the allocated
// part is carved from the END of the free node so that the user pointer is
// aligned.  Otherwise the node is taken whole if node + 0x10 is already aligned.
void* sub_0c77cd0(Unk_BigMallocHeap* pHeap, int32_t size, uint32_t align, uint32_t userData)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    MaybeValidate(pHeap);

    const int64_t  reqSize  = size > 0 ? size : 1;
    const int64_t  minSize  = (uint64_t)(reqSize + 0x10) >= 0x20 ? reqSize : 0x10;  // INFERRED: room for the free-list links
    const uint64_t alignMask = (uint64_t)0 - (uint64_t)align;

    for (Node* pNode = pHeap->m_freeList.m_pNext;
         pNode->m_header.field_04 != kBigMallocSentinel;
         pNode = pNode->m_pNext)
    {
        // 32-bit address arithmetic as in the original (lea esi,[rax+rbx]).
        const int32_t  nodeSize = pNode->m_header.field_04;
        const uint32_t nodeEnd  = (uint32_t)(uintptr_t)pNode + (uint32_t)nodeSize;
        const uint32_t userPtr  = (nodeEnd - (uint32_t)minSize) & (uint32_t)alignMask;
        const int32_t  needed   = (int32_t)(nodeEnd + 0x10 - userPtr);
        const int32_t  remain   = nodeSize - needed;
        if (remain < 0)
            continue;

        if (remain > 0x3f) {
            // Split: shrink the free node, the tail becomes the allocation.
            Node* pNext = NextNode(pNode);
            pNode->m_header.field_04 = remain;
            Node* pAlloc = (Node*)((uint8_t*)pNode + remain);
            pAlloc->m_header.field_00 = remain;
            pAlloc->m_header.field_04 = -needed;
            pAlloc->m_header.m_magic  = pHeap->m_magic;
            pAlloc->m_header.field_0c = userData;
            pNext->m_header.field_00  = -needed;

            pHeap->m_allocSize += needed;
            if (pHeap->field_38 < pHeap->m_allocSize)
                pHeap->field_38 = pHeap->m_allocSize;
            pHeap->m_freeSize     -= needed;
            pHeap->m_overheadSize += 0x10;
            pHeap->field_3c       += 1;

            MaybeValidate(pHeap);
            Unk_SpinLockRelease(&pHeap->field_50.m_word);
            return (uint8_t*)pAlloc + sizeof(Unk_BigMallocNodeHeader);
        }

        uint8_t* pUser = (uint8_t*)pNode + sizeof(Unk_BigMallocNodeHeader);
        if (((uintptr_t)pUser & alignMask) == (uintptr_t)pUser) {
            // Take the whole node.
            pNode->field_18->m_pNext = pNode->m_pNext;
            pNode->m_pNext->field_18 = pNode->field_18;
            pNode->m_header.field_04 = -nodeSize;
            pNode->m_header.m_magic  = pHeap->m_magic;
            pNode->m_header.field_0c = userData;
            NextNode(pNode)->m_header.field_00 = pNode->m_header.field_04;

            pHeap->m_allocSize += nodeSize;
            if (pHeap->field_38 < pHeap->m_allocSize)
                pHeap->field_38 = pHeap->m_allocSize;
            pHeap->m_overheadSize -= 0x10;
            pHeap->m_freeSize     -= nodeSize;
            pHeap->field_3c       += 1;
            pHeap->field_40       -= 1;

            MaybeValidate(pHeap);
            Unk_SpinLockRelease(&pHeap->field_50.m_word);
            return pUser;
        }
    }

    MaybeValidate(pHeap);
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
    return NULL;
}

// @func 0x00c77f60
// INFERRED role: full consistency check of the heap (caller holds the lock).
// Every check goes through sub_0c78c40(condition, message, node); the message
// strings are the original ones.
void sub_0c77f60(Unk_BigMallocHeap* pHeap)
{
    uint8_t* const pEnd = (uint8_t*)pHeap->field_20 + pHeap->m_memSize;

    uint32_t allocSize    = 0;
    uint32_t freeSize     = 0;
    uint32_t overheadSize = 0x20;
    uint32_t numFree      = 0;
    uint32_t numAlloc     = 0;

    Node* pNode = (Node*)pHeap->field_20;
    Node* pPrev = pNode;
    while (pNode->m_header.field_04 != kBigMallocSentinel) {
        sub_0c78c40((uint8_t*)pNode >= (uint8_t*)pHeap->field_20, "pNode is before memory range", pNode);
        sub_0c78c40((uint8_t*)pNode < pEnd, "pNode is outside of memory range", pNode);
        sub_0c78c40(pNode->m_header.m_magic == pHeap->m_magic, "Magic corrupted", pNode);
        if (pNode->m_header.field_00 != kBigMallocSentinel)
            sub_0c78c40(pNode->m_header.field_00 == pPrev->m_header.field_04, "PrevSize != PrevNode->Size", pNode);

        Node* pNext = NextNode(pNode);
        sub_0c78c40(pNext != NULL, "NextNode is NULL", pNode);
        sub_0c78c40(pNext->m_header.m_magic == pHeap->m_magic, "NextNode Magic is corrupted", pNext);
        sub_0c78c40(pNode->m_header.field_04 != 0, "Size is 0", pNode);

        const int32_t nodeSize = pNode->m_header.field_04;
        if (nodeSize > 0) {
            ++numFree;
            overheadSize += 0x20;
            freeSize     += nodeSize;
            const int32_t nextSize = pNext->m_header.field_04;
            sub_0c78c40(nextSize == kBigMallocSentinel || nextSize < 0,
                        "A free block must be followed by an allocated block", pNext);
        } else {
            ++numAlloc;
            allocSize    -= nodeSize;
            overheadSize += 0x10;
        }
        pPrev = pNode;
        pNode = pNext;
    }

    sub_0c78c40(allocSize == pHeap->m_allocSize, "AllocSize != m_allocSize", NULL);
    sub_0c78c40(freeSize == pHeap->m_freeSize, "FreeSize != m_freeSize", NULL);
    sub_0c78c40(overheadSize == pHeap->m_overheadSize, "overheadSize != m_overheadSize", NULL);
    sub_0c78c40((uint32_t)(pHeap->m_freeSize + pHeap->m_allocSize) + sizeof(Node) == pHeap->m_memSize,
                "Sizes don't add up", NULL);
    sub_0c78c40((uint64_t)numFree * sizeof(Node) + (uint64_t)numAlloc * sizeof(Unk_BigMallocNodeHeader)
                        + sizeof(Node) == overheadSize,
                "Overhead size is not correct", NULL);
    sub_0c78c40(numAlloc + 1 == pHeap->field_3c, "Alloc node count is not correct", NULL);
    sub_0c78c40(numFree == pHeap->field_40, "Free alloc node count is not correct", NULL);

    // Forward walk over the free list (ends at the end node).
    uint32_t numTraversed = 0;
    pNode = pHeap->m_freeList.m_pNext;
    while (pNode->m_header.field_04 != kBigMallocSentinel) {
        sub_0c78c40(pNode->m_header.m_magic == pHeap->m_magic, "Magic is corrupted", pNode);
        sub_0c78c40(pNode->m_header.field_04 > 0, "Free node did not have positive size", pNode);
        sub_0c78c40((uint8_t*)pNode >= (uint8_t*)pHeap->field_20, "(Free) pNode is before memory range", pNode);
        sub_0c78c40((uint8_t*)pNode < pEnd, "(Free) pNode is outside of memory range", pNode);
        if (pNode->m_header.field_00 != kBigMallocSentinel)
            sub_0c78c40(pNode->m_header.field_00 == PrevNode(pNode)->m_header.field_04,
                        "prevSize != prevNode->size", pNode);
        if (pNode->m_header.field_04 != kBigMallocSentinel)
            sub_0c78c40(NextNode(pNode)->m_header.field_00 == pNode->m_header.field_04,
                        "size != nextNode->prevSize", pNode);
        pNode = pNode->m_pNext;
        ++numTraversed;
    }
    sub_0c78c40(numTraversed == numFree, "(Trav) FreeNodes != FreeNodesTraversed", NULL);

    // Backward walk from the end node (ends at m_freeList).
    numTraversed = 0;
    pNode = pNode->field_18;
    while (pNode->m_header.field_04 != kBigMallocSentinel) {
        sub_0c78c40(pNode->m_header.m_magic == pHeap->m_magic, "(Trav) Magic is corrupted", pNode);
        sub_0c78c40(pNode->m_header.field_04 > 0, "All free list objects sizes need to be positive", pNode);
        sub_0c78c40((uint8_t*)pNode >= (uint8_t*)pHeap->field_20, "(Free) pNode is before memory range", pNode);
        sub_0c78c40((uint8_t*)pNode < pEnd, "(Free) pNode is outside of memory range", pNode);
        if (pNode->m_header.field_00 != kBigMallocSentinel)
            sub_0c78c40(pNode->m_header.field_00 == PrevNode(pNode)->m_header.field_04,
                        "(Trav) prevSize != prevNode->size", pNode);
        if (pNode->m_header.field_04 != kBigMallocSentinel)
            sub_0c78c40(NextNode(pNode)->m_header.field_00 == pNode->m_header.field_04,
                        "(Trav) size != nextNode->prevSize", pNode);
        pNode = pNode->field_18;
        ++numTraversed;
    }
    sub_0c78c40(numTraversed == numFree, "Not all free nodes are accounted for", pNode);   // tail call
}

// @func 0x00c78450
// Second out-of-line "next physical node" accessor (identical body).  No callers.
Node* sub_0c78450(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    (void)pHeap;
    return NextNode(pNode);
}

// @func 0x00c78470
// INFERRED role: free.  Merges with a free previous node (the freed header's
// magic is zeroed) or pushes the node at the front of the free list, then
// merges a free next node into it.  No magic / range check on p.
void sub_0c78470(Unk_BigMallocHeap* pHeap, void* p)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    MaybeValidate(pHeap);

    Node* pNode = NodeFromPtr(p);
    const int32_t size = pNode->m_header.field_04;   // negative: allocated
    pHeap->m_allocSize += size;
    pHeap->m_freeSize  -= size;
    pHeap->field_3c    -= 1;

    const int32_t prevSize = pNode->m_header.field_00;
    if (prevSize != kBigMallocSentinel && prevSize > 0) {
        // Absorb into the previous free node.
        Node* pPrev = (Node*)((uint8_t*)pNode - prevSize);
        pPrev->m_header.field_04 -= size;
        NextNode(pPrev)->m_header.field_00 = pPrev->m_header.field_04;
        pNode->m_header.m_magic = 0;
        pHeap->m_overheadSize -= 0x10;
        pNode = pPrev;
    } else {
        pNode->m_header.field_04 = -size;
        NextNode(pNode)->m_header.field_00 = pNode->m_header.field_04;
        pNode->m_pNext  = pHeap->m_freeList.m_pNext;
        pNode->field_18 = &pHeap->m_freeList;
        pHeap->m_freeList.m_pNext->field_18 = pNode;
        pHeap->m_freeList.m_pNext = pNode;
        pHeap->m_overheadSize += 0x10;
        pHeap->field_40 += 1;
    }

    Node* pNext = NextNode(pNode);
    const int32_t nextSize = pNext->m_header.field_04;
    if (nextSize != kBigMallocSentinel && nextSize > 0) {
        // Absorb the following free node.
        pNext->field_18->m_pNext = pNext->m_pNext;
        pNext->m_pNext->field_18 = pNext->field_18;
        pNode->m_header.field_04 = nextSize + pNode->m_header.field_04;
        NextNode(pNode)->m_header.field_00 = pNode->m_header.field_04;
        pHeap->m_overheadSize -= 0x20;
        pHeap->field_40 -= 1;
    }

    MaybeValidate(pHeap);
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
}

// @func 0x00c78620
// Out-of-line "previous physical node" accessor.  No callers.
Node* sub_0c78620(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    (void)pHeap;
    return PrevNode(pNode);
}

// Pushes a new free node at the front of the free list.
static inline void PushFree(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    pNode->m_pNext  = pHeap->m_freeList.m_pNext;
    pNode->field_18 = &pHeap->m_freeList;
    pHeap->m_freeList.m_pNext->field_18 = pNode;
    pHeap->m_freeList.m_pNext = pNode;
}

static inline void Unlink(Node* pNode)
{
    pNode->field_18->m_pNext = pNode->m_pNext;
    pNode->m_pNext->field_18 = pNode->field_18;
}

// @func 0x00c78640
// INFERRED role: resize an allocation in place.  Returns false only when
// growing is impossible (the next node is not free or too small).
// New node size = 0x20 for newSize < 0x10, else align4(newSize) + 0x10.
// Shrinking by less than 0x40 bytes keeps the block unchanged (returns true).
bool sub_0c78640(Unk_BigMallocHeap* pHeap, void* p, int32_t newSize)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    MaybeValidate(pHeap);

    bool result = true;
    Node* pNode = NodeFromPtr(p);
    const int32_t oldSize = pNode->m_header.field_04;         // negative
    const int32_t curSize = -oldSize;
    const int32_t needed  = (uint64_t)((int64_t)newSize + 0x10) >= 0x20
                                ? (int32_t)((newSize + 0x13) & ~3u) : 0x20;
    Node* pNext = (Node*)((uint8_t*)pNode + AbsSize(oldSize));

    if (oldSize + needed != 0) {
        if (needed < curSize) {
            // Shrink: split off the tail as a free node.
            int32_t diff = curSize - needed;
            if (diff >= 0x40) {
                pHeap->m_freeSize  += diff;
                pHeap->m_allocSize -= diff;
                pNode->m_header.field_04 = -needed;
                const int32_t nextSize = pNext->m_header.field_04;
                if (nextSize > 0 && nextSize != kBigMallocSentinel) {
                    diff += nextSize;
                    Unlink(pNext);
                    pHeap->m_overheadSize -= 0x20;
                    pHeap->field_40 -= 1;
                }
                Node* pFree = (Node*)((uint8_t*)pNode + AbsSize(pNode->m_header.field_04));
                pFree->m_header.field_00 = pNode->m_header.field_04;
                pFree->m_header.field_04 = diff;
                pFree->m_header.m_magic  = pHeap->m_magic;
                PushFree(pHeap, pFree);
                pHeap->m_overheadSize += 0x20;
                pHeap->field_40 += 1;
                NextNode(pFree)->m_header.field_00 = diff;
            }
        } else {
            // Grow into the next node.
            const int32_t growBy   = oldSize + needed;
            const int32_t nextSize = pNext->m_header.field_04;
            const int32_t rest     = nextSize - growBy;
            if (rest < 0 || nextSize <= 0 || nextSize == kBigMallocSentinel) {
                result = false;
            } else {
                Unlink(pNext);
                pHeap->m_overheadSize -= 0x20;
                pHeap->field_40 -= 1;
                if (rest > 0x3f) {
                    pHeap->m_freeSize  -= growBy;
                    pHeap->m_allocSize += growBy;
                    pNode->m_header.field_04 = -needed;
                    Node* pFree = (Node*)((uint8_t*)pNode + AbsSize(pNode->m_header.field_04));
                    pFree->m_header.m_magic  = pHeap->m_magic;
                    pFree->m_header.field_00 = pNode->m_header.field_04;
                    pFree->m_header.field_04 = rest;
                    PushFree(pHeap, pFree);
                    pHeap->m_overheadSize += 0x20;
                    pHeap->field_40 += 1;
                    NextNode(pFree)->m_header.field_00 = rest;
                } else {
                    pHeap->m_freeSize  -= nextSize;
                    pHeap->m_allocSize += nextSize;
                    pNode->m_header.field_04 = oldSize - nextSize;
                    NextNode(pNode)->m_header.field_00 = pNode->m_header.field_04;
                }
            }
        }
    }

    MaybeValidate(pHeap);
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
    return result;
}

// @func 0x00c78920
// INFERRED role: realloc.  Only for pointers aligned to `align`; tries an
// in-place resize, else allocates (user data 0), copies min(old payload,
// newSize) bytes and frees the old block.  Returns NULL on failure (the old
// block then stays valid).
void* sub_0c78920(Unk_BigMallocHeap* pHeap, void* p, int32_t newSize, uint32_t align)
{
    if ((((uint64_t)align - 1) & (uintptr_t)p) != 0)
        return NULL;
    if (sub_0c78640(pHeap, p, newSize))
        return p;

    void* pNew = sub_0c77cd0(pHeap, newSize, align, 0);
    if (pNew == NULL)
        return NULL;

    int32_t oldPayload = (int32_t)(0xfffffff0u - (uint32_t)NodeFromPtr(p)->m_header.field_04);
    int32_t n = oldPayload > newSize ? newSize : oldPayload;
    memcpy(pNew, p, (size_t)(int64_t)n);
    sub_0c78470(pHeap, p);
    return pNew;
}

// @func 0x00c789c0
// INFERRED role: payload-inclusive node size of an allocated block, 0 for
// anything else.  No lock.
uint32_t sub_0c789c0(Unk_BigMallocHeap* pHeap, void* p)
{
    if (p == NULL)
        return 0;
    if ((uint8_t*)pHeap->field_20 > (uint8_t*)p)
        return 0;
    if ((uint8_t*)pHeap->field_20 + pHeap->m_memSize <= (uint8_t*)p)
        return 0;
    if (pHeap->m_freeList.m_pNext == NULL)
        return 0;
    Node* pNode = NodeFromPtr(p);
    if (pNode->m_header.m_magic != pHeap->m_magic)
        return 0;
    const int32_t size = pNode->m_header.field_04;
    return size < 0 ? (uint32_t)AbsSize(size) : 0;
}

// @func 0x00c78a00
// INFERRED role: total size of the free nodes (headers included).
uint32_t sub_0c78a00(Unk_BigMallocHeap* pHeap)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    uint32_t total = 0;
    for (Node* pNode = pHeap->m_freeList.m_pNext;
         pNode != NULL && pNode->m_header.field_04 != kBigMallocSentinel;
         pNode = pNode->m_pNext)
        total += pNode->m_header.field_04;
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
    return total;
}

// @func 0x00c78a90
// Name evidence: assert function string 'VisitAllNodes', expression 'pCallback'
// (line 0x34b).  Counts the nodes first, then calls pCallback for each physical
// node in address order.
void VisitAllNodes(Unk_BigMallocHeap* pHeap, Unk_BigMallocVisitFn pCallback, void* pUserData)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);

    if (!pCallback)
        RECON_ASSERT_FAIL("pCallback", s_file, "VisitAllNodes", "", 0x34b);

    Node* pFirst = (Node*)pHeap->field_20;
    if (pFirst->m_header.field_04 != kBigMallocSentinel) {
        uint32_t numFree = 0;
        uint32_t numUsed = 0;
        for (Node* pNode = pFirst; pNode->m_header.field_04 != kBigMallocSentinel; pNode = NextNode(pNode)) {
            const bool isFree = pNode->m_header.field_04 > 0;
            numFree += isFree;
            numUsed += !isFree;
        }
        for (Node* pNode = pFirst; pNode->m_header.field_04 != kBigMallocSentinel; pNode = NextNode(pNode)) {
            const int32_t size = pNode->m_header.field_04;
            pCallback(pNode, (uint32_t)AbsSize(size), 0x20, 0x10, size > 0, numFree, numUsed, pUserData);
        }
    }

    Unk_SpinLockRelease(&pHeap->field_50.m_word);
}

// @func 0x00c78c20
// Third out-of-line "next physical node" accessor.  No callers.
Node* sub_0c78c20(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    (void)pHeap;
    return NextNode(pNode);
}

// @func 0x00c78c40
// INFERRED role: validation check.  When `ok` is false: disable the
// validation hook (g_1aa4ed8) while calling slot +0x48 of the field_38 object of
// the allocators for contexts 5, 5 and 0xe (sic: 5 twice), restore the hook,
// switch to message channel 6, print the node and message, and trap.
void sub_0c78c40(bool ok, const char* msg, const void* pNode)
{
    if (ok)
        return;

    // Three context locals (three stack slots in the original).
    Unk_AllocContext ctx, ctx2, ctx3;
    const uint32_t savedHook = g_1aa4ed8;
    g_1aa4ed8 = 0;

    // INFERRED: the allocator base layout of allocator-pool.h (field_38 at +0x38,
    // its slot +0x48 called with no further argument).
    ctx.field_00 = 5;
    Unk_Allocator* a = sub_0c7d170(&ctx);
    if (a != NULL) {
        Unk_AllocatorDebugHook* h = *(Unk_AllocatorDebugHook**)((uint8_t*)a + 0x38);
        if (h != NULL)
            h->vtbl->slot_48(h);
    }
    ctx2.field_00 = 5;
    a = sub_0c7d170(&ctx2);
    if (a != NULL) {
        Unk_AllocatorDebugHook* h = *(Unk_AllocatorDebugHook**)((uint8_t*)a + 0x38);
        if (h != NULL)
            h->vtbl->slot_48(h);
    }
    ctx3.field_00 = 0xe;
    a = sub_0c7d170(&ctx3);
    if (a != NULL) {
        Unk_AllocatorDebugHook* h = *(Unk_AllocatorDebugHook**)((uint8_t*)a + 0x38);
        if (h != NULL)
            h->vtbl->slot_48(h);
    }

    g_1aa4ed8 = savedHook;
    sub_0c84610(6);                                  // MsgSetThreadChannel
    sub_0c84a70("###### ERROR WHEN VALIDATING MEMORY POOL NODE @ %010llX (%s)######", pNode, msg);
    RECON_TRAP();
}

// @func 0x00c78d10
// Out-of-line "previous physical node" accessor.  No callers.
Node* sub_0c78d10(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    (void)pHeap;
    return PrevNode(pNode);
}

// @func 0x00c78d30
// INFERRED role: public validate (lock + sub_0c77f60).  Pool allocator slot +0x40.
void sub_0c78d30(Unk_BigMallocHeap* pHeap)
{
    Unk_SpinLockAcquire(&pHeap->field_50.m_word);
    sub_0c77f60(pHeap);
    Unk_SpinLockRelease(&pHeap->field_50.m_word);
}

// @func 0x00c78da0
// Out-of-line "previous physical node" accessor.  No callers.
Node* sub_0c78da0(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    (void)pHeap;
    return PrevNode(pNode);
}

// @func 0x00c78dc0
// Out-of-line "next physical node" accessor.  No callers.
Node* sub_0c78dc0(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    (void)pHeap;
    return NextNode(pNode);
}

// @func 0x00c78de0
// Out-of-line "previous physical node" accessor.  No callers.
Node* sub_0c78de0(Unk_BigMallocHeap* pHeap, Node* pNode)
{
    (void)pHeap;
    return PrevNode(pNode);
}
