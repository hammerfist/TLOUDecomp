// heaparena.cpp
//
// TU 1508, 18 functions, 0x00c7c060 .. 0x00c7cb39.
//
// File-name evidence: the __FILE__ string
//   'c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/heaparena.cpp'
// is the file argument of every assertion here (tus.path_evidence =
// unique-cpp-path-string).
//
// What it is: class HeapArena (name from its own messages), a two-ended
// linear arena.  Layout and member list: src/include/unk/memory.h.
// The allocator wrapper of allocator-heap.cpp (TU 1510) embeds one at +0x50.
//
// Names from strings: HeapArena, Allocate, AllocateTempStackMem,
// ReallocTempStackMem, FreeTempStackMem, m_pTop, pNewTop.
#include <stdio.h>
#include <string.h>

#include "unk/memory.h"
#include "unk/startup.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/heaparena.cpp";

enum { kStackHeaderMagic = 0xfeedfeed };

// Used bytes at both ends, in 32-bit arithmetic as in the original
// (sub ecx,esi ; add edi,esi ; sub ecx,edx ; add ecx,edi).
static inline uint32_t UsedBytes(const HeapArena* pArena)
{
    return (uint32_t)(pArena->m_pTop - pArena->field_10) + (uint32_t)(pArena->field_10 + pArena->field_18_size - pArena->field_08);
}

static inline void UpdateHighWater(HeapArena* pArena)
{
    const uint64_t used = UsedBytes(pArena);
    if (used > pArena->field_20)
        pArena->field_20 = used;
}

// @func 0x00c7c060
// INFERRED: constructor.  Resets the lock word with a plain xchg, then clears
// +0x00..+0x27 and +0x50..+0x5f under the lock.
HeapArena::HeapArena()
{
    __sync_lock_test_and_set(&field_30.m_word, (int64_t)0);
    field_30.field_10 = 0;
    Unk_SpinLockAcquire(&field_30.m_word);
    m_pTop        = NULL;
    field_08      = NULL;
    field_10      = NULL;
    field_18      = 0;
    field_18_size = 0;
    field_20      = 0;
    field_50      = 0;
    field_58      = 0;
    Unk_SpinLockRelease(&field_30.m_word);
}

// @func 0x00c7c0f0
// INFERRED role: clear (same stores as the constructor, under the lock).
void HeapArena::sub_0c7c0f0()
{
    Unk_SpinLockAcquire(&field_30.m_word);
    m_pTop        = NULL;
    field_08      = NULL;
    field_10      = NULL;
    field_18      = 0;
    field_18_size = 0;
    field_20      = 0;
    field_50      = 0;
    field_58      = 0;
    Unk_SpinLockRelease(&field_30.m_word);
}

// @func 0x00c7c170
// INFERRED role: reset, i.e. release everything at both ends.
void HeapArena::sub_0c7c170()
{
    Unk_SpinLockAcquire(&field_30.m_word);
    m_pTop   = field_10;
    field_08 = field_10 + field_18_size;
    field_20 = 0;
    field_58 = 0;
    Unk_SpinLockRelease(&field_30.m_word);
}

// @func 0x00c7c200
// INFERRED role: Init(mem, size).  The two flag bits of +0x18 are preserved.
void HeapArena::sub_0c7c200(void* mem, uint32_t size)
{
    Unk_SpinLockAcquire(&field_30.m_word);
    field_10      = (uint8_t*)mem;
    field_18_size = size;
    m_pTop        = (uint8_t*)mem;
    field_08      = (uint8_t*)mem + size;
    field_50      = 0;
    field_58      = 0;
    Unk_SpinLockRelease(&field_30.m_word);
}

// @func 0x00c7c2b0
// Empty body, no callers.  UNRESOLVED identity (destructor?).
void HeapArena::sub_0c7c2b0()
{
}

// @func 0x00c7c2c0
// INFERRED role: would Allocate(size, align) succeed?  No lock.  Unlike
// Allocate, size 0 is not bumped to 1.
bool HeapArena::sub_0c7c2c0(uint32_t size, uint32_t align) const
{
    const uint64_t a = align;   // Q14: widened before the test, as the original's early mov eax,edx
    if (field_10 == NULL)
        return false;
    const uint64_t aligned = (a + (uintptr_t)m_pTop - 1) & ((uint64_t)0 - a);
    return aligned + size <= (uintptr_t)field_08;
}

// @func 0x00c7c2f0
// Name evidence: 'HeapArena::Allocate: out of memory' (this function's message).
// Bottom-up allocation.  On failure the high-water mark is set to the block
// size and, unless flag bit 0 is set, a report is formatted into a 256-byte
// buffer and printed (through printf, as the format string).
void* HeapArena::Allocate(uint32_t size, uint32_t align, const char* /*file*/, int /*line*/,
                          const char* /*func*/)
{
    const uint64_t reqSize = size == 0 ? 1 : size;
    Unk_SpinLockAcquire(&field_30.m_word);

    uint8_t* const pTop   = m_pTop;
    uint8_t* const pStack = field_08;
    const uint64_t aligned = ((uintptr_t)pTop + align - 1) & ((uint64_t)0 - align);

    if (aligned + reqSize <= (uintptr_t)pStack) {
        m_pTop = (uint8_t*)(aligned + reqSize);
        UpdateHighWater(this);
        Unk_SpinLockRelease(&field_30.m_word);
        return (void*)aligned;
    }

    const uint64_t totalSize = field_18_size;
    field_20 = totalSize;
    if ((field_18 & 1) == 0) {
        char buf[0x100];
        snprintf(buf, 0x100,
                 "HeapArena::Allocate: out of memory\n"
                 "   memory          = 0x%010llX,\n"
                 "   top             = 0x%010llX,\n"
                 "   stack           = 0x%010llX,\n"
                 "   requested size  = %llu,\n"
                 "   remaining       = %llu,\n"
                 "   total size      = %llu\n\n",
                 (unsigned long long)(uintptr_t)field_10, (unsigned long long)(uintptr_t)pTop,
                 (unsigned long long)(uintptr_t)pStack, (unsigned long long)reqSize,
                 (unsigned long long)((uintptr_t)pStack - aligned), (unsigned long long)totalSize);
        buf[0xff] = 0;
        printf(buf);
    }
    Unk_SpinLockRelease(&field_30.m_word);
    return NULL;
}

// @func 0x00c7c440
// Empty body.  Reached from slot +0x40 of the allocator-heap vtable (the slot
// that validates the heap in the pool allocator).
void HeapArena::sub_0c7c440()
{
}

// @func 0x00c7c450
// INFERRED role: p inside the bottom-up part [field_10, m_pTop).
bool HeapArena::sub_0c7c450(const void* p) const
{
    if ((const uint8_t*)p < field_10)
        return false;
    return (const uint8_t*)p < m_pTop;
}

// @func 0x00c7c460
// INFERRED role: p inside the temp stack [field_08, end).
bool HeapArena::sub_0c7c460(const void* p) const
{
    if ((const uint8_t*)p < field_08)
        return false;
    return (const uint8_t*)p < field_10 + field_18_size;
}

// @func 0x00c7c480
// INFERRED role: p inside the block [field_10, end).
bool HeapArena::sub_0c7c480(const void* p) const
{
    if ((const uint8_t*)p < field_10)
        return false;
    return (const uint8_t*)p < field_10 + field_18_size;
}

// @func 0x00c7c4a0
// INFERRED role: restore the temp-stack pointer (e.g. to a saved marker).
void HeapArena::sub_0c7c4a0(void* pStack)
{
    Unk_SpinLockAcquire(&field_30.m_word);
    field_08 = (uint8_t*)pStack;
    Unk_SpinLockRelease(&field_30.m_word);
}

// @func 0x00c7c520
// INFERRED role: allocate from the temp stack without a header; the previous
// stack pointer is returned through pOldStack.  The high-water mark is not updated.
void* HeapArena::sub_0c7c520(void** pOldStack, uint32_t size, uint32_t align)
{
    Unk_SpinLockAcquire(&field_30.m_word);
    uint8_t* const pStack = field_08;
    const uint64_t newStack = ((uintptr_t)pStack - size) & ((uint64_t)0 - align);
    void* result = NULL;
    if (newStack >= (uintptr_t)m_pTop) {
        *pOldStack = pStack;
        result     = (void*)newStack;
        field_08   = (uint8_t*)newStack;
    }
    Unk_SpinLockRelease(&field_30.m_word);
    return result;
}

// @func 0x00c7c5d0
// INFERRED role: would AllocateTempStackMem(size, align) succeed?  No lock.
bool HeapArena::sub_0c7c5d0(uint32_t size, uint32_t align) const
{
    if (field_10 == NULL)
        return false;
    const uint64_t p = ((uintptr_t)field_08 - size) & ((uint64_t)0 - align);
    return p - sizeof(Unk_HeapArenaStackHeader) >= (uintptr_t)m_pTop;
}

// @func 0x00c7c600
// Name evidence: assert function string 'AllocateTempStackMem' (line 0x13a).
void* HeapArena::AllocateTempStackMem(uint32_t size, uint32_t align, const char* file, int line)
{
    Unk_SpinLockAcquire(&field_30.m_word);

    uint8_t* const pStack = field_08;
    const uint64_t aligned = ((uintptr_t)pStack - size) & ((uint64_t)0 - align);
    Unk_HeapArenaStackHeader* pNewTop = (Unk_HeapArenaStackHeader*)(aligned - sizeof(Unk_HeapArenaStackHeader));

    if ((uint8_t*)pNewTop < m_pTop) {
        field_20 = field_18_size;
        RECON_ASSERT_FAIL("m_pTop <= pNewTop", s_file, "AllocateTempStackMem", "", 0x13a);
        Unk_SpinLockRelease(&field_30.m_word);
        return NULL;
    }

    pNewTop->field_00 = kStackHeaderMagic;
    pNewTop->field_08 = pStack;
    pNewTop->field_10 = file;
    pNewTop->field_18 = line;
    field_08 = (uint8_t*)pNewTop;
    UpdateHighWater(this);
    Unk_SpinLockRelease(&field_30.m_word);
    return (void*)aligned;
}

// @func 0x00c7c730
// Name evidence: assert function string 'ReallocTempStackMem' (lines 0x179, 0x184).
// Only the most recent temp-stack block can be reallocated; it is moved (with
// its header, `size` payload bytes) so that it ends where it began.
// NOTE (faithful to the image): after a header mismatch the lock is released,
// the error printed and asserted, and execution then CONTINUES with the realloc
// without holding the lock, releasing it once more at the end.
void* HeapArena::ReallocTempStackMem(void* p, uint32_t size, uint32_t align, const char* file, int line)
{
    Unk_SpinLockAcquire(&field_30.m_word);

    Unk_HeapArenaStackHeader* pHeader = (Unk_HeapArenaStackHeader*)field_08;
    if (!((void*)(pHeader + 1) == p && pHeader->field_00 == kStackHeaderMagic)) {
        Unk_SpinLockRelease(&field_30.m_word);
        const uint32_t magic = pHeader->field_00;
        sub_0c84610(6);                              // MsgSetThreadChannel
        if (magic == kStackHeaderMagic)
            sub_0c84a70("HeapArena::ReallocTempStackMem:  attempting to realloc stack memory in the wrong order "
                        "(must be most recent allocation).  Last allocation was at file '%s', line %d, "
                        "Reallocation was at file '%s', line %d\n",
                        pHeader->field_10, pHeader->field_18, file, line);
        else if ((void*)(pHeader + 1) != p)
            sub_0c84a70("HeapArena::ReallocTempStackMem:  attempting to realloc stack memory without allocating "
                        "it first.  source file '%s', line %d\n", file, line);
        else
            sub_0c84a70("HeapArena::ReallocTempStackMem:  stack header was corrupted.  source file '%s', line %d\n",
                        file, line);
        RECON_ASSERT_FAIL("0", s_file, "ReallocTempStackMem", "", 0x179);
    }

    const uint64_t aligned = ((uintptr_t)pHeader->field_08 - size) & ((uint64_t)0 - align);
    Unk_HeapArenaStackHeader* pNewTop = (Unk_HeapArenaStackHeader*)(aligned - sizeof(Unk_HeapArenaStackHeader));

    if ((uint8_t*)pNewTop < m_pTop) {
        field_20 = field_18_size;
        RECON_ASSERT_FAIL("m_pTop <= pNewTop", s_file, "ReallocTempStackMem", "", 0x184);
        Unk_SpinLockRelease(&field_30.m_word);
        return NULL;
    }

    if (pNewTop != pHeader)
        memmove(pNewTop, pHeader, (size_t)size + sizeof(Unk_HeapArenaStackHeader));
    field_08 = (uint8_t*)pNewTop;
    UpdateHighWater(this);
    Unk_SpinLockRelease(&field_30.m_word);
    return (void*)aligned;
}

// @func 0x00c7c920
// Name evidence: assert function string 'FreeTempStackMem' (line 0x1d7).
// Pops the most recent temp-stack block.  On mismatch nothing is freed.
// NOTE (faithful to the image): the message choice is the reverse of
// ReallocTempStackMem: a bad magic prints "wrong order" (with the header's
// file/line), a good magic prints "without allocating it first" when p does
// not match (the "corrupted" message is unreachable).
void HeapArena::FreeTempStackMem(void* p, const char* file, int line)
{
    Unk_SpinLockAcquire(&field_30.m_word);

    Unk_HeapArenaStackHeader* pHeader = (Unk_HeapArenaStackHeader*)field_08;
    const uint32_t magic = pHeader->field_00;
    if (magic == kStackHeaderMagic && (void*)(pHeader + 1) == p) {
        field_08 = pHeader->field_08;
        Unk_SpinLockRelease(&field_30.m_word);
        return;
    }

    const char* const lastFile = pHeader->field_10;
    const int         lastLine = pHeader->field_18;
    Unk_SpinLockRelease(&field_30.m_word);
    sub_0c84610(6);                                  // MsgSetThreadChannel
    if (magic != kStackHeaderMagic)
        sub_0c84a70("HeapArena::FreeTempStackMem:  attempting to free stack memory in the wrong order "
                    "(must be in LIFO order).  Last allocation was at file '%s', line %d, "
                    "Deallocation was at file '%s', line %d\n",
                    lastFile, lastLine, file, line);
    else if ((void*)(pHeader + 1) != p)
        sub_0c84a70("HeapArena::FreeTempStackMem:  attempting to free stack memory without allocating it first."
                    "  source file '%s', line %d\n", file, line);
    else
        sub_0c84a70("HeapArena::FreeTempStackMem:  stack header was corrupted.  source file '%s', line %d\n",
                    file, line);
    RECON_ASSERT_FAIL("0", s_file, "FreeTempStackMem", "", 0x1d7);
}

// @func 0x00c7ca60
// INFERRED role: relocation fix-up: m_pTop, field_08 and field_10 are moved by
// `delta` when they are non-null and inside [lo, hi).
void HeapArena::sub_0c7ca60(intptr_t delta, const void* lo, const void* hi)
{
    Unk_SpinLockAcquire(&field_30.m_word);
    uint8_t* q = m_pTop;
    if (q < (const uint8_t*)hi && q >= (const uint8_t*)lo && q)
        m_pTop = q + delta;
    q = field_08;
    if (q < (const uint8_t*)hi && q >= (const uint8_t*)lo && q)
        field_08 = q + delta;
    q = field_10;
    if (q < (const uint8_t*)hi && q >= (const uint8_t*)lo && q)
        field_10 = q + delta;
    Unk_SpinLockRelease(&field_30.m_word);
}
