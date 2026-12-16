// allocator-heap.h
//
// Class declarations of allocator-heap.cpp (TU 1510), moved out of the .cpp by
// recon-mem so that scoped-temp-allocator.cpp (TU 1504) can use AllocatorHeap
// (it owns a static array of 64 of them).  The image proves that an original
// header '.\corelib/memory/allocator-heap.h' existed (inline
// 'ClearAllocationsBefore', line 0x84); its contents are not known, so this
// file only carries the reconstructed declarations.  See allocator-heap.cpp for
// the analysis (recon-e).
#ifndef RECON_CORELIB_MEMORY_ALLOCATOR_HEAP_H
#define RECON_CORELIB_MEMORY_ALLOCATOR_HEAP_H

#include "allocator-pool.h"

// sizeof 0x100: the static array at 0x1aa4ee0 has a 0x100 stride and every embedding leaves
// 8 bytes after +0xf8.  Alignment stays 8: MoveActionController (heap at +0x10) is 0x128.
class AllocatorHeap : public Unk_Allocator_14f44d8
{
public:
    AllocatorHeap(const char* name = NULL);           // 0xc7e9d0 (default argument: recon-mem, TU 1504 arrays pass NULL)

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
    U64       field_f8;         // +0xf8 UNRESOLVED: never touched by TU 1510
};
static_assert(sizeof(AllocatorHeap) == 0x100, "AllocatorHeap size");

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

#endif // RECON_CORELIB_MEMORY_ALLOCATOR_HEAP_H
