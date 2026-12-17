// allocator-tagged-heap.cpp
//
// TU 1506, 23 functions, 0x00c7aa70 .. 0x00c7b847.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/allocator-tagged-heap.cpp'
// (assertions in Init and Allocate).
//
// Class 'TaggedHeapAllocator' (assert text 'TaggedHeapAllocator was already
// initialized'), vtable vt_14f43e8 (28 slots, derived from the allocator base
// class of memory.cpp, see allocator-pool.h).  A linear allocator that carves
// small allocations out of blocks taken from a TaggedHeap (containers/tagged-heap.cpp).
// Each of the 6 job workers has a private cursor (no lock); every other thread
// uses a 7th, locked cursor (index from sub_0c69540: worker index or 6).
// The allocator owns `numSubTags` consecutive tags (tagBase << 32 | i) and
// rotates through them: vf_38 advances to the next tag and frees its blocks.
// Names from assert texts: m_pTaggedHeap, pTaggedHeap, numSubTags, maxSize,
// tagRegistered, pBlockMem, pPerThreadData->m_pCur / m_pBuffer / m_size.
#include "allocator-pool.h"
#include "unk/memory.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/allocator-tagged-heap.cpp";

U64 sub_0c69540(void);   // job-system: current worker index, 6 when not a worker (same prototype as job-system.h)

// Per-thread cursor, 0x80 bytes (stride of the 7 entries at +0x80).
struct alignas(0x80) Unk_TaggedHeapPerThreadData
{
    U8*          m_pBuffer;    // +0x00 current block                         [V][N]
    U8*          m_pCur;       // +0x08 next free byte                        [V][N]
    U64          m_size;       // +0x10 size of the current block             [V][N]
    U64          field_18;     // +0x18 bytes requested                       [V][I]
    U64          field_20;     // +0x20 bytes consumed (padding + waste incl.) [V][I]
    U64          pad_28;
    Unk_SpinLock field_30;     // +0x30 lock, used for entry 6 only           [V]
};

class TaggedHeapAllocator : public Unk_Allocator_14f44d8
{
public:
    TaggedHeapAllocator();                                // 0xc7aa70

    void Init(Unk_TaggedHeap* pTaggedHeap, I64 maxSize, U64 tagBase, U64 numSubTags);  // 0xc7abc0
    void sub_0c7b010();                                   // reset the cursors (inlined in vf_18 / vf_38)
    Unk_TaggedHeapPerThreadData* sub_0c7b610(bool* pIsShared);

    virtual void  vf_10();                                // +0x10 0xc7ae90
    virtual void  vf_18();                                // +0x18 0xc7aec0
    virtual void  vf_20(void* const* pCur);               // +0x20 0xc7b780
    virtual void  vf_28();                                // +0x28 0xc7b790
    virtual void* vf_30();                                // +0x30 0xc7b7a0
    virtual void  vf_38(bool a1, U64 a2);                 // +0x38 0xc7b120
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func);  // +0x48 0xc7b280
    virtual void  vf_58(void* p, const char* file, int line, const char* func);              // +0x58 0xc7b7b0
    virtual bool  vf_60();                                // +0x60 0xc7b7c0
    virtual bool  vf_68(void* p);                         // +0x68 0xc7b650
    virtual bool  vf_70(void* p);                         // +0x70 0xc7b680
    virtual bool  vf_80(U32 size, U32 align);             // +0x80 0xc7b6b0
    virtual void* vf_88();                                // +0x88 0xc7b7d0
    virtual U32   vf_90();                                // +0x90 0xc7b7e0
    virtual U32   vf_98();                                // +0x98 0xc7b7f0
    virtual U32   vf_a0();                                // +0xa0 0xc7b830
    virtual bool  vf_a8(void* p, U32 subTag);             // +0xa8 0xc7b690
    virtual U64   vf_b0();                                // +0xb0 0xc7b840

    U64 CurrentTag() const { return (field_418 << 32) | field_428; }
    U64 SumConsumed() const
    {
        U64 n = 0;
        for (int i = 0; i < 7; ++i)
            n += m_perThread[i].field_20;
        return n;
    }

    Unk_TaggedHeapPerThreadData m_perThread[7];           // +0x080 .. +0x400
    Unk_TaggedHeap*             m_pTaggedHeap;            // +0x400 [V][N]
    I64                         field_408;                // +0x408 maxSize (Init)                [V][N: maxSize]
    I64                         field_410;                // +0x410 peak of the consumed bytes    [V][I]
    U64                         field_418;                // +0x418 tag base (upper 32 bits of each tag) [V][I]
    U64                         field_420;                // +0x420 numSubTags                    [V][N]
    U64                         field_428;                // +0x428 current sub-tag index         [V][I]
};

static inline void ClearCursor(Unk_TaggedHeapPerThreadData* d)
{
    d->m_pBuffer = NULL;
    d->m_pCur = NULL;
    d->m_size = 0;
    d->field_18 = 0;
    d->field_20 = 0;
}

static inline U8* AlignUp(U8* p, U32 align)
{
    return (U8*)(((uintptr_t)p + (U64)align - 1) & (0 - (U64)align));
}

// @func 0x00c7aa70
// Constructor (C1/C2 folded): base constructor with a NULL name, then the
// cursor locks and all members are cleared.
TaggedHeapAllocator::TaggedHeapAllocator()
    : Unk_Allocator_14f44d8(NULL)
{
    for (int i = 0; i < 7; ++i) {
        __sync_lock_test_and_set(&m_perThread[i].field_30.m_word, (int64_t)0);
        m_perThread[i].field_30.field_10 = 0;
    }
    for (int i = 0; i < 7; ++i)
        ClearCursor(&m_perThread[i]);
    m_pTaggedHeap = NULL;
    field_408 = 0;
    field_410 = 0;
    field_418 = 0;
    field_420 = 0;
    field_428 = 0;
}

// @func 0x00c7abc0
// Name evidence: assert function string 'Init' (lines 0x25..0x28, 0x3a).
// Registers the tags tagBase << 32 | 0 .. numSubTags-1 with the heap.
void TaggedHeapAllocator::Init(Unk_TaggedHeap* pTaggedHeap, I64 maxSize, U64 tagBase, U64 numSubTags)
{
    RECON_ASSERTF(!m_pTaggedHeap, "!m_pTaggedHeap", s_file, "Init", 0x25,
                  "TaggedHeapAllocator was already initialized");
    RECON_ASSERTF(pTaggedHeap, "pTaggedHeap", s_file, "Init", 0x26, "Must provide a valid TaggedHeap");
    RECON_ASSERTF(numSubTags >= 1 && numSubTags <= 16, "numSubTags >= 1 && numSubTags <= 16", s_file, "Init",
                  0x27, "You must provide the number of tags/buffers this allocator should track");
    if (!(maxSize <= pTaggedHeap->field_28 * pTaggedHeap->field_30))
        RECON_ASSERT_FAIL("maxSize <= pTaggedHeap->GetBlockSize() * pTaggedHeap->GetBlockCount()", s_file,
                          "Init", "", 0x28);

    field_408 = maxSize;
    field_410 = 0;
    m_pTaggedHeap = pTaggedHeap;
    field_418 = tagBase;
    field_420 = numSubTags;
    field_428 = 0;
    for (int i = 0; i < 7; ++i)
        ClearCursor(&m_perThread[i]);

    for (U64 i = 0; i < numSubTags; ++i) {
        const bool tagRegistered = sub_0c67790(pTaggedHeap, (tagBase << 32) | i);
        if (!tagRegistered)
            RECON_ASSERT_FAIL("tagRegistered", s_file, "Init", "", 0x3a);
    }
}

// @func 0x00c7ae90
// vtable +0x10: vf_38 (virtual call, arguments false / 0), then the base slot.
void TaggedHeapAllocator::vf_10()
{
    vf_38(false, 0);
    Unk_Allocator_14f44d8::vf_10();                  // tail call sub_0c7e340
}

// @func 0x00c7aec0
// vtable +0x18: base slot, reset the cursors, free the blocks of every sub-tag.
void TaggedHeapAllocator::vf_18()
{
    Unk_Allocator_14f44d8::vf_18();                  // direct call sub_0c7e360
    sub_0c7b010();
    for (U64 i = 0; i < field_420; ++i)
        sub_0c67a80(m_pTaggedHeap, (field_418 << 32) | i);
}

// @func 0x00c7b010
// Records the peak of the consumed bytes, then clears all 7 cursors (the
// shared one under its lock).  Name UNRESOLVED.
void TaggedHeapAllocator::sub_0c7b010()
{
    const I64 consumed = (I64)SumConsumed();
    if (consumed > field_410)
        field_410 = consumed;
    for (int i = 0; i < 7; ++i) {
        Unk_TaggedHeapPerThreadData* d = &m_perThread[i];
        if (i == 6) {
            Unk_SpinLockAcquire(&m_perThread[6].field_30.m_word);
            // Q14: Clear the cursor as bytes for the unaligned store.
            __builtin_memset((U8*)d, 0, __builtin_offsetof(Unk_TaggedHeapPerThreadData, pad_28));
            Unk_SpinLockRelease(&m_perThread[6].field_30.m_word);
        } else {
            // Q14: Clear the cursor as bytes for the unaligned store.
            __builtin_memset((U8*)d, 0, __builtin_offsetof(Unk_TaggedHeapPerThreadData, pad_28));
        }
    }
}

// @func 0x00c7b120
// vtable +0x38: advance to the next sub-tag (round robin), free its blocks,
// reset the cursors and notify the tracker (field_38 slot +0x10, tail call).
// The two arguments are not read.
void TaggedHeapAllocator::vf_38(bool a1, U64 a2)
{
    (void)a1;
    (void)a2;
    field_428 = (field_428 + 1) % field_420;
    sub_0c67a80(m_pTaggedHeap, CurrentTag());
    sub_0c7b010();
    if (field_38 != NULL)
        field_38->vf_10();
}

// @func 0x00c7b610
// Cursor of the calling thread; *pIsShared = true for the locked 7th entry.
// INFERRED name role; inlined in vf_48 / vf_80.
Unk_TaggedHeapPerThreadData* TaggedHeapAllocator::sub_0c7b610(bool* pIsShared)
{
    const U64 idx = sub_0c69540();
    Unk_TaggedHeapPerThreadData* d = (idx < 6) ? &m_perThread[idx] : &m_perThread[6];
    *pIsShared = idx > 5;
    return d;
}

// @func 0x00c7b280
// vtable +0x48.  Name evidence: assert function string 'Allocate' (lines 0x93,
// 0x9d).  Requests below the block size are bumped from the cursor; when the
// cursor's block is exhausted the remainder is counted as consumed and a new
// block is allocated from the heap under the current tag.  Larger requests go
// straight to the heap (consumed = size rounded up to the block size).
// `func` is not read.  The PostAllocate block is the inlined base helper (as in
// allocator-pool.cpp).
void* TaggedHeapAllocator::vf_48(U32 size, U32 align, const char* file, int line, const char* func)
{
    (void)func;
    const I64 blockSize = m_pTaggedHeap->field_28;
    bool shared;
    Unk_TaggedHeapPerThreadData* d = sub_0c7b610(&shared);
    if (shared)
        Unk_SpinLockAcquire(&d->field_30.m_word);

    U8* result;
    if ((I64)(U64)size < blockSize) {
        bool done = false;
        if (d->m_pCur != NULL) {
            U8* aligned = AlignUp(d->m_pCur, align);
            if (aligned != NULL && aligned + size <= d->m_pBuffer + d->m_size) {
                U8* old = d->m_pCur;
                d->m_pCur = aligned + size;
                d->field_18 += size;
                d->field_20 += (U64)(d->m_pCur - old);
                result = aligned;
                done = true;
            } else {
                d->field_20 += (U64)((d->m_pBuffer + d->m_size) - d->m_pCur);   // rest of the block is lost
            }
        }
        if (!done) {
            U8* pBlockMem = (U8*)sub_0c67f10(m_pTaggedHeap, blockSize, align, CurrentTag());
            if (!pBlockMem)
                RECON_ASSERT_FAIL("pBlockMem", s_file, "Allocate", "", 0x93);
            d->m_pBuffer = pBlockMem;
            d->m_size = (U64)blockSize;
            result = AlignUp(pBlockMem, align);
            d->m_pCur = result + size;
            if (!(d->m_pCur < d->m_pBuffer + d->m_size))
                RECON_ASSERT_FAIL("pPerThreadData->m_pCur < pPerThreadData->m_pBuffer + pPerThreadData->m_size",
                                  s_file, "Allocate", "", 0x9d);
            d->field_18 += size;
            d->field_20 += (U64)(d->m_pCur - d->m_pBuffer);
        }
    } else {
        result = (U8*)sub_0c67f10(m_pTaggedHeap, (I64)(U64)size, align, CurrentTag());
        const U64 bs = (U32)blockSize;
        d->field_18 += size;
        d->field_20 += ((U64)size + bs - 1) & (0 - bs);
    }

    if (shared)
        Unk_SpinLockRelease(&d->field_30.m_word);

    if (result == NULL && field_40 != 0) {
        RECON_ASSERTF(false, "pData", ".\\corelib/memory/memory.h", "PostAllocate", 0xdc,
                      "Allocation failed: %llu bytes %d aligned in %s:%d.\n%s [F:%llu T:%llu]",
                      (U64)size, align, sub_0c86bc0(file), line, sub_0c7d630(),
                      (U64)vf_98(), (U64)vf_90());
    }
    return result;
}

// @func 0x00c7b650
// vtable +0x68: is p in a block of the current sub-tag?
bool TaggedHeapAllocator::vf_68(void* p)
{
    return sub_0c683c0(m_pTaggedHeap, p, CurrentTag());
}

// @func 0x00c7b680
// vtable +0x70: is p in any allocated block of the heap?
bool TaggedHeapAllocator::vf_70(void* p)
{
    return sub_0c68370(m_pTaggedHeap, p);
}

// @func 0x00c7b690
// vtable +0xa8: is p in a block of sub-tag `subTag`?
bool TaggedHeapAllocator::vf_a8(void* p, U32 subTag)
{
    return sub_0c683c0(m_pTaggedHeap, p, (field_418 << 32) | subTag);
}

// @func 0x00c7b6b0
// vtable +0x80: can `size` bytes be allocated?  True when the cursor fits it
// (no lock taken), otherwise when both the heap's free bytes and vf_98 are
// >= size (both evaluated).
bool TaggedHeapAllocator::vf_80(U32 size, U32 align)
{
    if ((I64)(U64)size < m_pTaggedHeap->field_28) {
        bool shared;
        Unk_TaggedHeapPerThreadData* d = sub_0c7b610(&shared);
        if (d->m_pCur != NULL) {
            U8* aligned = AlignUp(d->m_pCur, align);
            if (aligned != NULL && aligned + size <= d->m_pBuffer + d->m_size)
                return true;
        }
    }
    const U64 heapFree = (U64)sub_0c67ee0(m_pTaggedHeap);
    const U32 avail = vf_98();
    return (heapFree >= size) & (avail >= size);
}

// @func 0x00c7b760
// Deleting destructor (D0): base destructor sub_0c7e2e0, then operator delete
// (sub_0c81050).  The class has no destructor body of its own; this stub records
// the behaviour.  UNRESOLVED: vtable slot +0x00 (complete destructor) holds 0x80f0.
void sub_0c7b760(TaggedHeapAllocator* pThis)   // external linkage so the unreferenced stub is emitted
{
    pThis->TaggedHeapAllocator::~TaggedHeapAllocator();
    sub_0c81050(pThis);
}

// @func 0x00c7b780
// vtable +0x20: unsupported (bare int 0x41, no handler call).
void TaggedHeapAllocator::vf_20(void* const* pCur)
{
    (void)pCur;
    RECON_INT41();
}

// @func 0x00c7b790
// vtable +0x28: unsupported (bare int 0x41).
void TaggedHeapAllocator::vf_28()
{
    RECON_INT41();
}

// @func 0x00c7b7a0
// vtable +0x30: unsupported (bare int 0x41), returns NULL.
void* TaggedHeapAllocator::vf_30()
{
    RECON_INT41();
    return NULL;
}

// @func 0x00c7b7b0
// vtable +0x58: free is a no-op (memory is released per tag).
void TaggedHeapAllocator::vf_58(void* p, const char* file, int line, const char* func)
{
    (void)p;
    (void)file;
    (void)line;
    (void)func;
}

// @func 0x00c7b7c0
// vtable +0x60: initialised?
bool TaggedHeapAllocator::vf_60()
{
    return m_pTaggedHeap != NULL;
}

// @func 0x00c7b7d0
// vtable +0x88: NULL.
void* TaggedHeapAllocator::vf_88()
{
    return NULL;
}

// @func 0x00c7b7e0
// vtable +0x90: maxSize (32 bits).
U32 TaggedHeapAllocator::vf_90()
{
    return (U32)field_408;
}

// @func 0x00c7b7f0
// vtable +0x98: maxSize - consumed bytes of all cursors (32-bit arithmetic).
U32 TaggedHeapAllocator::vf_98()
{
    U32 consumed = 0;
    for (int i = 0; i < 7; ++i)
        consumed += (U32)m_perThread[i].field_20;
    return (U32)field_408 - consumed;
}

// @func 0x00c7b830
// vtable +0xa0: peak consumed bytes (32 bits).
U32 TaggedHeapAllocator::vf_a0()
{
    return (U32)field_410;
}

// @func 0x00c7b840
// vtable +0xb0: current sub-tag index.
U64 TaggedHeapAllocator::vf_b0()
{
    return field_428;
}
