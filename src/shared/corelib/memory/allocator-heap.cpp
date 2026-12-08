// Reconstruction of TU 1510 (0xc7e9d0..0xc7f32d, 46 functions).
// Original path (string in the image, __FILE__ of the asserts below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/allocator-heap.cpp
// A header '.\corelib/memory/allocator-heap.h' also exists (inline function
// 'ClearAllocationsBefore', line 0x84, emitted here).
//
// Two classes:
//  * AllocatorHeap (vtable 0x14f45c8): an allocator (base vt_14f44d8) that
//    owns a HeapArena at +0x50 working on one of up to three caller-supplied
//    buffers.  Reset() (slot +0x38) re-initialises the arena according to a
//    mode (+0xf4): mode 1/2 rewind the first buffer, mode 3/4 rotate through the
//    buffers (double/triple buffering); modes 2 and 4 skip the reset when the
//    argument is true.  Class name INFERRED from the file name.
//  * Unk_AllocatorHeapStack_14f46c0 (vtable 0x14f46c0): an allocator view of
//    the *top-down temp stack* of another AllocatorHeap (pointer at +0x50).
//    No constructor is in this TU (no other reference to the vtable found).
//    Class name UNRESOLVED.
//
// Slot assignments come from the vtables (0x14f45d8 and 0x14f46d0).  The base
// class vtable has 28 slots (+0x00..+0xd8); slot +0xe0 is new in AllocatorHeap.
// Function-name strings: 'SetHeapCurrent' (heaparena.h, inlined in slot +0x20),
// 'ClearAllocationsBefore' (slot +0x28), 'Reset' (slot +0x38), 'PostAllocate'
// (memory.h, inlined in slot +0x48).  The mode values' names are UNRESOLVED.

#include "allocator-pool.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/allocator-heap.cpp";

class AllocatorHeap : public Unk_Allocator_14f44d8
{
public:
    AllocatorHeap(const char* name);                  // 0xc7e9d0

    virtual ~AllocatorHeap();                         // +0x00 0xc7ea10, +0x08 0xc7ea20
    virtual void  vf_10();                            // +0x10 0xc7ea40
    virtual void  vf_18();                            // +0x18 0xc7ea90
    virtual void  vf_20(void* const* pCur);           // +0x20 0xc7ead0
    virtual void  vf_28();                            // +0x28 0xc7ebc0 'ClearAllocationsBefore'
    virtual void* vf_30();                            // +0x30 0xc7ec00
    virtual void  vf_38(bool keep, U64 a2);           // +0x38 0xc7ef20 'Reset'
    virtual void  vf_40();                            // +0x40 0xc7f100
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func);  // +0x48 0xc7edd0
    virtual void  vf_58(void* p, const char* file, int line, const char* func);              // +0x58 0xc7ef10
    virtual bool  vf_60();                            // +0x60 0xc7f030
    virtual bool  vf_68(void* p);                     // +0x68 0xc7f040
    virtual bool  vf_70(void* p);                     // +0x70 0xc7f050
    virtual bool  vf_78(const void* p);               // +0x78 0xc7f060
    virtual bool  vf_80(U32 size, U32 align);         // +0x80 0xc7f0f0
    virtual void* vf_88();                            // +0x88 0xc7eff0
    virtual U32   vf_90();                            // +0x90 0xc7f000
    virtual U32   vf_98();                            // +0x98 0xc7f010
    virtual void  vf_c0();                            // +0xc0 0xc7f1a0
    virtual void  vf_c8();                            // +0xc8 0xc7f1b0
    virtual void  vf_d0();                            // +0xd0 0xc7f1c0
    virtual bool  vf_e0(const void* p);               // +0xe0 0xc7f0a0 (new in this class)

    HeapArena*    sub_0c7ebb0();
    HeapArena*    sub_0c7ec10();
    void          sub_0c7ec20(void* mem, U64 size);
    void          sub_0c7ec80(void* mem, U64 size, U32 mode);
    void          sub_0c7ece0(void* mem0, void* mem1, U64 size, U32 mode);
    void          sub_0c7ed50(void* mem0, void* mem1, void* mem2, U64 size, U32 mode);
    void          sub_0c7f110(intptr_t delta, const void* lo, const void* hi);

    HeapArena m_arena;          // +0x50
    U8*       m_buffers[3];     // +0xb0 .. +0xc0
    U64       m_bufferSize;     // +0xc8 (read back as 32 bits)
    U8        m_numBuffers;     // +0xd0
    U8        m_curBuffer;      // +0xd1
    U8        pad_d2[0x1e];
    U8        field_f0;         // +0xf0 only cleared here
    U32       m_mode;           // +0xf4 0..4
};

// +0x50 is a pointer to the AllocatorHeap whose temp stack this object serves.
class Unk_AllocatorHeapStack_14f46c0 : public Unk_Allocator_14f44d8
{
public:
    virtual ~Unk_AllocatorHeapStack_14f46c0();        // +0x00 0xc7f210, +0x08 0xc7f220
    virtual void  vf_10();                            // +0x10 0xc7f240
    virtual void  vf_20(void* const* pCur);           // +0x20 0xc7f260
    virtual void  vf_28();                            // +0x28 0xc7f270 'ClearAllocationsBefore'
    virtual void* vf_30();                            // +0x30 0xc7f2b0
    virtual void  vf_38(bool keep, U64 a2);           // +0x38 0xc7f2c0
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func);  // +0x48 0xc7f1f0
    virtual void  vf_58(void* p, const char* file, int line, const char* func);              // +0x58 0xc7f200
    virtual bool  vf_60();                            // +0x60 0xc7f2d0
    virtual bool  vf_68(void* p);                     // +0x68 0xc7f2e0
    virtual bool  vf_70(void* p);                     // +0x70 0xc7f2f0
    virtual bool  vf_80(U32 size, U32 align);         // +0x80 0xc7f300
    virtual U32   vf_90();                            // +0x90 0xc7f310
    virtual U32   vf_98();                            // +0x98 0xc7f320

    AllocatorHeap* m_pHeap;     // +0x50
};

// ---------------------------------------------------------------------------
// AllocatorHeap
// ---------------------------------------------------------------------------

// @func 0x00c7e9d0
// Constructor: base constructor, arena constructor, then the (virtual) reset
// slot +0x10 as a tail call.
AllocatorHeap::AllocatorHeap(const char* name)
    : Unk_Allocator_14f44d8(name)
{
    this->vf_10();
}

// @func 0x00c7ea10
// Destructor: nothing of its own (the arena has a trivial destructor).
AllocatorHeap::~AllocatorHeap()
{
}

// @func 0x00c7ea40
// Slot +0x10: base reset, clear the arena, forget the buffers and the mode.
void AllocatorHeap::vf_10()
{
    Unk_Allocator_14f44d8::vf_10();
    m_arena.sub_0c7c0f0();
    m_mode = 0;
    field_f0 = 0;
    m_buffers[0] = NULL;
    m_buffers[1] = NULL;
    m_buffers[2] = NULL;
    m_bufferSize = 0;
    m_numBuffers = 0;
    m_curBuffer = 0;
}

// @func 0x00c7ea90
// Slot +0x18: base slot, then restart on the first buffer.
void AllocatorHeap::vf_18()
{
    Unk_Allocator_14f44d8::vf_18();
    m_curBuffer = 0;
    m_arena.sub_0c7c200(m_buffers[0], (U32)m_bufferSize);
}

// @func 0x00c7ead0
// Slot +0x20: base slot (tracker notification), then the inlined
// HeapArena::SetHeapCurrent(*pCur) from heaparena.h (lines 0xab, 0xac).
void AllocatorHeap::vf_20(void* const* pCur)
{
    Unk_Allocator_14f44d8::vf_20(pCur);
    U8* const newCurrent = (U8*)*pCur;
    RECON_ASSERTF((m_arena.field_18 & 2) != 0, "IsExternalModificationAllowed()",
                  ".\\corelib/memory/heaparena.h", "SetHeapCurrent", 0xab,
                  "You may not call SetHeapCurrent() on a HeapArena that has not been flagged to "
                  "allow external modification.");  // UNRESOLVED: message tail truncated in the dump
    RECON_ASSERT(m_arena.field_10 <= newCurrent && newCurrent <= m_arena.field_08 &&
                     m_arena.field_08 <= m_arena.field_10 + m_arena.field_18_size,
                 "m_pMemory <= newCurrent && newCurrent <= m_pStack && m_pStack <= m_pMemory + m_info.m_size",
                 ".\\corelib/memory/heaparena.h", "SetHeapCurrent", 0xac);
    m_arena.m_pTop = newCurrent;
}

// @func 0x00c7ebb0
// Address of the arena (a second, identical getter follows at 0xc7ec10;
// INFERRED: const / non-const pair).
HeapArena* AllocatorHeap::sub_0c7ebb0()
{
    return &m_arena;
}

// @func 0x00c7ebc0
// Slot +0x28: not supported by this allocator.
void AllocatorHeap::vf_28()
{
    RECON_ASSERT(false, "false", kThisFile, "ClearAllocationsBefore", 0x41);
}

// @func 0x00c7ec00
// Slot +0x30: current bottom-up allocation pointer.
void* AllocatorHeap::vf_30()
{
    return m_arena.m_pTop;
}

// @func 0x00c7ec10
HeapArena* AllocatorHeap::sub_0c7ec10()
{
    return &m_arena;
}

// @func 0x00c7ec20
// INFERRED 'Init' (single buffer, mode 0).  Note the base slot +0x18 is
// called non-virtually first.
void AllocatorHeap::sub_0c7ec20(void* mem, U64 size)
{
    Unk_Allocator_14f44d8::vf_18();
    m_mode = 0;
    m_numBuffers = 1;
    m_curBuffer = 0;
    m_buffers[0] = (U8*)mem;
    m_bufferSize = size;
    m_arena.sub_0c7c200(mem, (U32)size);
}

// @func 0x00c7ec80
// INFERRED 'Init' (single buffer, explicit mode).
void AllocatorHeap::sub_0c7ec80(void* mem, U64 size, U32 mode)
{
    Unk_Allocator_14f44d8::vf_18();
    m_mode = mode;
    m_numBuffers = 1;
    m_curBuffer = 0;
    m_buffers[0] = (U8*)mem;
    m_bufferSize = size;
    m_arena.sub_0c7c200(mem, (U32)size);
}

// @func 0x00c7ece0
// INFERRED 'Init' (two buffers).
void AllocatorHeap::sub_0c7ece0(void* mem0, void* mem1, U64 size, U32 mode)
{
    Unk_Allocator_14f44d8::vf_18();
    m_mode = mode;
    m_numBuffers = 2;
    m_curBuffer = 0;
    m_buffers[0] = (U8*)mem0;
    m_buffers[1] = (U8*)mem1;
    m_bufferSize = size;
    m_arena.sub_0c7c200(mem0, (U32)size);
}

// @func 0x00c7ed50
// INFERRED 'Init' (three buffers).
void AllocatorHeap::sub_0c7ed50(void* mem0, void* mem1, void* mem2, U64 size, U32 mode)
{
    Unk_Allocator_14f44d8::vf_18();
    m_mode = mode;
    m_numBuffers = 3;
    m_curBuffer = 0;
    m_buffers[0] = (U8*)mem0;
    m_buffers[1] = (U8*)mem1;
    m_buffers[2] = (U8*)mem2;
    m_bufferSize = size;
    m_arena.sub_0c7c200(mem0, (U32)size);
}

// @func 0x00c7edd0
// Slot +0x48: allocate from the arena under the allocator lock; inlined
// PostAllocate assertion on failure (same shape as the pool allocator's).
// UNRESOLVED: the image passes file, line and func on to HeapArena::Allocate
// (rcx, r8d, r9 are loaded for the call); the shared HeapArena declaration
// takes (size, align) only, so they are not passed here.
void* AllocatorHeap::vf_48(U32 size, U32 align, const char* file, int line, const char* func)
{
    (void)func;
    sub_0c7e520();
    const U32 allocSize = (size != 0) ? size : 1;
    void* const pData = m_arena.Allocate(allocSize, align);
    if (pData == NULL && field_40 != 0)
    {
        RECON_ASSERTF(false, "pData", ".\\corelib/memory/memory.h", "PostAllocate", 0xdc,
                      "Allocation failed: %llu bytes %d aligned in %s:%d.\n%s [F:%llu T:%llu]",
                      (U64)allocSize, align, sub_0c86bc0(file), line, sub_0c7d630(),
                      (U64)vf_98(), (U64)vf_90());
    }
    sub_0c7e5e0();
    return pData;
}

// @func 0x00c7ef10
// Slot +0x58: individual frees are ignored.
void AllocatorHeap::vf_58(void* p, const char* file, int line, const char* func)
{
    (void)p; (void)file; (void)line; (void)func;
}

// @func 0x00c7ef20
// Slot +0x38, name evidence 'Reset'.  Jump table at 0x119a87c:
//   mode 0: nothing; 1: rewind the first buffer; 2: same unless `keep`;
//   3: advance to the next buffer; 4: same unless `keep`; other: assert "0".
// After a rewind the tracker's slot +0x10 is notified (tail call).
void AllocatorHeap::vf_38(bool keep, U64 a2)
{
    (void)a2;
    U8* mem;
    switch (m_mode)
    {
    case 0:
        return;
    case 2:
        if (keep)
            return;
        // fall through
    case 1:
        mem = m_buffers[0];
        break;
    case 4:
        if (keep)
            return;
        // fall through
    case 3:
        m_curBuffer = (U8)((U32)(m_curBuffer + 1) % (U32)m_numBuffers);
        mem = m_buffers[m_curBuffer];
        break;
    default:
        RECON_ASSERT_FAIL("0", kThisFile, "Reset", "", 0xe1);
        return;
    }
    m_arena.sub_0c7c200(mem, (U32)m_bufferSize);
    if (field_38)
        field_38->vf_10();
}

// @func 0x00c7eff0
// Slot +0x88: first buffer.
void* AllocatorHeap::vf_88()
{
    return m_buffers[0];
}

// @func 0x00c7f000
// Slot +0x90: buffer size.
U32 AllocatorHeap::vf_90()
{
    return (U32)m_bufferSize;
}

// @func 0x00c7f010
// Slot +0x98: free bytes = size - (top - base) - (base + size - stack), in
// 32-bit arithmetic.
U32 AllocatorHeap::vf_98()
{
    const U32 size = (U32)m_arena.field_18_size;
    const U32 base = (U32)(uintptr_t)m_arena.field_10;
    const U32 usedBottom = (U32)(uintptr_t)m_arena.m_pTop - base;
    const U32 usedTop = base + size - (U32)(uintptr_t)m_arena.field_08;
    return size - usedBottom - usedTop;
}

// @func 0x00c7f030
// Slot +0x60: has a buffer.
bool AllocatorHeap::vf_60()
{
    return m_buffers[0] != NULL;
}

// @func 0x00c7f040
// Slot +0x68: p in [base, top).
bool AllocatorHeap::vf_68(void* p)
{
    return m_arena.sub_0c7c450(p);
}

// @func 0x00c7f050
// Slot +0x70: p in [base, end).
bool AllocatorHeap::vf_70(void* p)
{
    return m_arena.sub_0c7c480(p);
}

// @func 0x00c7f060
// Slot +0x78 (base: 'IsPtrInDoubleFrameRange'): p in buffer 0 or buffer 1.
bool AllocatorHeap::vf_78(const void* p)
{
    const U8* q = (const U8*)p;
    if (q >= m_buffers[0] && q < m_buffers[0] + m_bufferSize)
        return true;
    return q >= m_buffers[1] && q < m_buffers[1] + m_bufferSize;
}

// @func 0x00c7f0a0
// Slot +0xe0: p in buffer 0, 1 or 2 (triple-buffer variant of +0x78).
bool AllocatorHeap::vf_e0(const void* p)
{
    const U8* q = (const U8*)p;
    if (q >= m_buffers[0] && q < m_buffers[0] + m_bufferSize)
        return true;
    if (q >= m_buffers[1] && q < m_buffers[1] + m_bufferSize)
        return true;
    return q >= m_buffers[2] && q < m_buffers[2] + m_bufferSize;
}

// @func 0x00c7f0f0
// Slot +0x80: can an allocation of (size, align) succeed.
bool AllocatorHeap::vf_80(U32 size, U32 align)
{
    return m_arena.sub_0c7c2c0(size, align);
}

// @func 0x00c7f100
// Slot +0x40: forwards to the arena's empty hook.
void AllocatorHeap::vf_40()
{
    m_arena.sub_0c7c440();
}

// @func 0x00c7f110
// Relocation after the memory moved by `delta`: the arena's pointers, then each
// non-NULL buffer pointer in [lo, hi).
void AllocatorHeap::sub_0c7f110(intptr_t delta, const void* lo, const void* hi)
{
    m_arena.sub_0c7ca60(delta, lo, hi);
    for (int i = 0; i < 3; ++i)
    {
        U8* b = m_buffers[i];
        if (b < (const U8*)hi && b >= (const U8*)lo && b != NULL)
            m_buffers[i] = b + delta;
    }
}

// @func 0x00c7f1a0
// Slot +0xc0: empty.
void AllocatorHeap::vf_c0()
{
}

// @func 0x00c7f1b0
// Slot +0xc8: empty.
void AllocatorHeap::vf_c8()
{
}

// @func 0x00c7f1c0
// Slot +0xd0: when field_08 is set, notify the tracker (slot +0x48); clear it.
void AllocatorHeap::vf_d0()
{
    if (field_08 && field_38)
        field_38->vf_48();
    field_08 = 0;
}

// ---------------------------------------------------------------------------
// Unk_AllocatorHeapStack_14f46c0
// ---------------------------------------------------------------------------

// @func 0x00c7f1f0
// Slot +0x48: allocate from the target heap's temp stack.  func is unused.
void* Unk_AllocatorHeapStack_14f46c0::vf_48(U32 size, U32 align, const char* file, int line,
                                            const char* func)
{
    (void)func;
    return m_pHeap->m_arena.AllocateTempStackMem(size, align, file, line);
}

// @func 0x00c7f200
// Slot +0x58: individual frees are ignored.
void Unk_AllocatorHeapStack_14f46c0::vf_58(void* p, const char* file, int line, const char* func)
{
    (void)p; (void)file; (void)line; (void)func;
}

// @func 0x00c7f210
Unk_AllocatorHeapStack_14f46c0::~Unk_AllocatorHeapStack_14f46c0()
{
}

// @func 0x00c7f240
// Slot +0x10: empty the target's temp stack (stack pointer = end of block).
void Unk_AllocatorHeapStack_14f46c0::vf_10()
{
    HeapArena& a = m_pHeap->m_arena;
    a.sub_0c7c4a0(a.field_10 + a.field_18_size);
}

// @func 0x00c7f260
// Slot +0x20: set the target's stack pointer to *pCur.
void Unk_AllocatorHeapStack_14f46c0::vf_20(void* const* pCur)
{
    m_pHeap->m_arena.sub_0c7c4a0(*pCur);
}

// @func 0x00c7f270
// Slot +0x28: inline from allocator-heap.h, not supported.
void Unk_AllocatorHeapStack_14f46c0::vf_28()
{
    RECON_ASSERT(false, "false", ".\\corelib/memory/allocator-heap.h", "ClearAllocationsBefore",
                 0x84);
}

// @func 0x00c7f2b0
// Slot +0x30: the target's stack pointer.
void* Unk_AllocatorHeapStack_14f46c0::vf_30()
{
    return m_pHeap->m_arena.field_08;
}

// @func 0x00c7f2c0
// Slot +0x38: empty.
void Unk_AllocatorHeapStack_14f46c0::vf_38(bool keep, U64 a2)
{
    (void)keep; (void)a2;
}

// @func 0x00c7f2d0
bool Unk_AllocatorHeapStack_14f46c0::vf_60()
{
    return m_pHeap->vf_60();
}

// @func 0x00c7f2e0
// Slot +0x68: p in the target's temp-stack range.
bool Unk_AllocatorHeapStack_14f46c0::vf_68(void* p)
{
    return m_pHeap->m_arena.sub_0c7c460(p);
}

// @func 0x00c7f2f0
bool Unk_AllocatorHeapStack_14f46c0::vf_70(void* p)
{
    return m_pHeap->vf_70(p);
}

// @func 0x00c7f300
bool Unk_AllocatorHeapStack_14f46c0::vf_80(U32 size, U32 align)
{
    return m_pHeap->m_arena.sub_0c7c5d0(size, align);
}

// @func 0x00c7f310
U32 Unk_AllocatorHeapStack_14f46c0::vf_90()
{
    return m_pHeap->vf_90();
}

// @func 0x00c7f320
U32 Unk_AllocatorHeapStack_14f46c0::vf_98()
{
    return m_pHeap->vf_98();
}
