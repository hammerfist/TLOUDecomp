// fixedsizeheap.cpp
//
// TU 1474, 13 functions, 0x00c648c0 .. 0x00c64dd0.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/containers/fixedsizeheap.cpp'
// (0x119660e) is passed as the file argument of every assertion in Free() and
// Init(); it is the only .cpp path this TU references (tus.path_evidence =
// unique-cpp-path-string).
//
// What it is: a pool of `m_numElements` equally sized elements carved out of one
// block, with a bit set (`m_usage`) holding one "in use" bit per element.
//
// Status: every function below was written from the disassembly and re-read
// against it instruction by instruction (verification = asm-reviewed).  Nothing
// here has been compiled.
//
// Naming: `Free`, `Init`, `GetHeapBlockPointer`, `m_pData`, `m_usage`,
// `IsBitSet`, `m_numElements`, `dataIn`, `entryIndex`, `elemSize`, `alignment`
// and `ValidElementAlignment` come from assertion strings.  Everything else is
// a placeholder.
#include "fixedsizeheap.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/containers/fixedsizeheap.cpp";

// Name is string-evidence ('ValidElementAlignment(alignment)', 0x119669f); the
// body is the inlined test at 0xc64b21..0xc64b31: alignment >= 4 and power of two.
// INFERRED: free function vs. static member, and the parameter type.
static inline bool ValidElementAlignment(U32 alignment)
{
    // cmp r14d,4 / jb ; lea ecx,[r14-1] / test rcx,rax (both zero-extended)
    return alignment >= 4 && (((U64)(U32)(alignment - 1)) & (U64)alignment) == 0;
}

// @func 0x00c648c0
FixedSizeHeap::FixedSizeHeap()
{
    // vxorps ymm0 ; two 32-byte stores covering +0x00..+0x3f
    m_pData          = NULL;
    m_usage.field_00 = NULL;
    m_usage.field_08 = 0;
    m_usage.pad_0c   = 0;
    m_usage.field_10 = 0;
    m_usage.field_18 = 0;
    m_numElements    = 0;
    field_30         = 0;
    field_38         = 0;
    field_40         = 0x1000;
    field_48         = 0;
    // pad_44 is left untouched.
}

// @func 0x00c648e0
// INFERRED role: allocate one element; returns NULL when no free bit is found
// below m_numElements.  The original name is not evidenced.
void* FixedSizeHeap::sub_0c648e0()
{
    const U64 numBlocks = m_usage.field_08;          // mov r9d,[rdi+0x10]
    if (numBlocks == 0)
        return NULL;

    U64* const pBlocks = m_usage.field_00;
    U64 iBlock = 0;
    U64 lowestClear;
    for (;;)
    {
        const U64 block = pBlocks[iBlock];
        lowestClear = ~block & (block + 1);          // lea rsi,[rdx+1] ; andn rdx,rdx,rsi
        if (lowestClear != 0)
            break;
        ++iBlock;
        if (!(iBlock < numBlocks))                   // jb (unsigned)
            return NULL;
    }

    // shl rcx,6 ; lzcnt rax,rdx ; or rcx,0x3f ; sub rcx,rax
    const U64 index = ((iBlock << 6) | 0x3f) - (U64)__builtin_clzll(lowestClear);

    // INFERRED: the loop above is an inlined "find first clear bit" of m_usage
    // whose failure value is ~0; the comparison survives although the inlined
    // code cannot produce it on this path.
    if (index == ~(U64)0)                            // cmp rcx,-1
        return NULL;
    if (index >= (U64)m_numElements)                 // jae (unsigned)
        return NULL;

    void* const pElement = m_pData + field_30 * index;   // imul rax,rcx ; add rax,[rdi]
    ++field_38;
    pBlocks[index >> 6] |= (U64)1 << (index & 0x3f); // shl rdx,cl ; or [r8+rsi*8],rdx
    field_48 = (I64)index;
    return pElement;
}

// @func 0x00c64960
// UNRESOLVED: a single `ret`.  No callers, no pointer slots; 3576 other
// functions share the code hash.  Identity and signature unknown (an empty
// out-of-line member, e.g. a destructor or a debug-only hook, would look like this).
void FixedSizeHeap::sub_0c64960()
{
}

// @func 0x00c64970
// Name: assert function-name string 'Free' (0x1196664).
void FixedSizeHeap::Free(void* dataIn)
{
    // GetHeapBlockPointer() is inlined here (0xc64980..0xc649b0); its body is
    // identical to the out-of-line copy at 0xc64a80.
    RECON_ASSERT(dataIn == GetHeapBlockPointer(dataIn),
                 "dataIn == GetHeapBlockPointer(dataIn)", s_file, "Free", 0x38);

    --field_38;                                      // reloaded after the assert, then dec + store

    // sub r14,[r15] ; cqo ; idiv [r15+0x30]  (signed)
    const I64 entryIndex = ((U8*)dataIn - m_pData) / field_30;

    RECON_ASSERT(m_usage.IsBitSet((U64)entryIndex),
                 "m_usage.IsBitSet(entryIndex)", s_file, "Free", 0x3b);

    // andn rax,r14,rsi ; mov [rdx+rbx*8],rax   (block index uses shr, i.e. unsigned)
    m_usage.field_00[(U64)entryIndex >> 6] &= ~((U64)1 << (entryIndex & 0x3f));
    // Note: field_48 is not updated here.
}

// @func 0x00c64a80
// Name: the expression 'dataIn == GetHeapBlockPointer(dataIn)' asserted in
// Free(), where exactly this body is inlined (including the field_38 test).
// Returns the start address of the element containing `p`, or NULL when the
// heap has no live allocations or `p` lies outside the element range.
// INFERRED: parameter name/type and return type (pointer-sized, compared with
// the argument).
void* FixedSizeHeap::GetHeapBlockPointer(void* p)
{
    if (field_38 == 0)
        return NULL;

    U8* const pData = m_pData;
    const I64 offset = (U8*)p - pData;
    if (offset < 0)                                  // js
        return NULL;

    const I64 stride = field_30;
    const I64 index = offset / stride;               // cqo ; idiv r9
    if (index >= m_numElements)                      // jge (signed)
        return NULL;

    return pData + index * stride;
}

// @func 0x00c64ac0
// UNRESOLVED: a single `ret`; same remarks as sub_0c64960.
void FixedSizeHeap::sub_0c64ac0()
{
}

// @func 0x00c64ad0
// Name: assert function-name string 'Init' (0x119669a).  `elemSize` and
// `alignment` are spelled in the assert expressions; `numElements` is INFERRED
// from the member it initialises.
void FixedSizeHeap::Init(I64 numElements, U64 elemSize, U32 alignment)
{
    RECON_ASSERT(m_numElements == 0, "m_numElements == 0", s_file, "Init", 0x4f);
    RECON_ASSERT(ValidElementAlignment(alignment),
                 "ValidElementAlignment(alignment)", s_file, "Init", 0x50);
    RECON_ASSERT(elemSize >= sizeof(U8*), "elemSize >= sizeof(U8*)", s_file, "Init", 0x51);

    m_numElements = numElements;
    field_40 = alignment;
    // lea rcx,[r12+rax-1] ; neg rax ; and rax,rcx
    field_30 = (I64)((elemSize + (U64)alignment - 1) & (0 - (U64)alignment));

    // imul rax,r15 ; cmp rax,-2 ; cmovg rdi,rax  (rdi preset to -1)
    // INFERRED: this clamp is what clang emits for an array new-expression with
    // a signed element count, i.e. something like `new (alignment) U8[stride * numElements]`.
    const I64 dataSize = field_30 * numElements;
    m_pData = (U8*)sub_0c81130((dataSize > -2) ? (size_t)dataSize : ~(size_t)0, alignment);

    RECON_ASSERT(m_pData != 0, "m_pData != 0", s_file, "Init", 0x5c);

    // Storage for the usage bits.  The requested size is the element count
    // rounded up to a multiple of 64, computed in 32 bits and passed as a byte
    // count with alignment 0x80.  Only (count+63)/64*8 bytes are used below.
    // UNRESOLVED: whether the 8x over-allocation is intended.
    // INFERRED: 0xc64c22..0xc64c5b is an inlined initialisation of m_usage.
    U64* const pBlocks =
        (U64*)sub_0c810b0((U32)(((U32)m_numElements + 0x3f) & 0xffffffc0), 0x80);

    U64 numBits = (U64)m_numElements;
    m_usage.field_10 = numBits;
    numBits += 0x3f;
    m_usage.field_08 = (U32)(numBits >> 6);
    m_usage.field_00 = pBlocks;
    m_usage.field_18 = (U64)((U32)numBits & 0xffffffc0);
    // shr rcx,3 ; and with 0x7fffffff8  ==  (U64)(U32)(numBits >> 6) * 8
    memset(pBlocks, 0, (numBits >> 3) & 0x7fffffff8ULL);

    // 0xc64c60..0xc64c81: same code as sub_0c64c90 (inlined).
    field_38 = 0;
    memset(m_usage.field_00, 0, (U64)m_usage.field_08 << 3);
    field_48 = m_numElements - 1;
}

// @func 0x00c64c90
// INFERRED role: mark every element free without releasing memory.
void FixedSizeHeap::sub_0c64c90()
{
    field_38 = 0;
    memset(m_usage.field_00, 0, (U64)m_usage.field_08 << 3);
    field_48 = m_numElements - 1;
}

// @func 0x00c64cd0
// INFERRED role: true when `p` lies inside [m_pData, m_pData + stride * count).
// The size is computed in 32 bits (imul eax,[rdi+0x28] ; cdqe) and then
// compared as a signed 64-bit value.
bool FixedSizeHeap::sub_0c64cd0(void* p)
{
    const I64 offset = (U8*)p - m_pData;
    if (offset < 0)                                  // js
        return false;
    const I32 dataSize = (I32)((U32)field_30 * (U32)m_numElements);
    return offset < (I64)dataSize;                   // setl
}

// @func 0x00c64cf0
// INFERRED role: release the element block.  The `test rdi,rdi` guard in front
// of the call is the shape of a `delete[] m_pData` expression (sub_0c81070 is
// proposed as operator delete[]).  The usage-bit storage (m_usage.field_00) is
// NOT released or cleared here.
void FixedSizeHeap::sub_0c64cf0()
{
    if (m_numElements != 0)
    {
        if (m_pData != NULL)
            sub_0c81070(m_pData);
        m_numElements = 0;
        m_pData = NULL;
    }
}

// @func 0x00c64d30
// Same as GetHeapBlockPointer() but without the `field_38 == 0` early-out.
// UNRESOLVED: original name (no callers, no strings).
void* FixedSizeHeap::sub_0c64d30(void* p)
{
    U8* const pData = m_pData;
    const I64 offset = (U8*)p - pData;
    if (offset < 0)                                  // js
        return NULL;

    const I64 stride = field_30;
    const I64 index = offset / stride;               // cqo ; idiv r9
    if (index >= m_numElements)                      // jge (signed)
        return NULL;

    return pData + index * stride;
}

// @func 0x00c64d60
// INFERRED role: element index of an address (signed division, no range check).
I64 FixedSizeHeap::sub_0c64d60(void* p)
{
    return ((U8*)p - m_pData) / field_30;            // cqo ; idiv [rdi+0x30]
}

// @func 0x00c64d70
// INFERRED role: call `fn` once per element slot, in index order, telling it
// whether the slot is free.
void FixedSizeHeap::sub_0c64d70(Unk_FixedSizeHeapVisitFn fn, void* pUserData)
{
    for (I64 i = 0; i < m_numElements; ++i)          // jle on entry, jl at the bottom (signed)
    {
        // Loads are repeated every iteration (the callback may change the heap).
        const U64 block = m_usage.field_00[(U64)i >> 6];
        void* const pElement = m_pData + field_30 * i;
        const U32 isFree = ((block >> (i & 0x3f)) & 1) == 0 ? 1u : 0u;   // bt ; setae ; movzx
        fn(pElement, pUserData, isFree);
    }
}
