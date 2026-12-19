// allocator-pool.h
//
// Declarations needed by src/shared/corelib/memory/allocator-pool.cpp (TU 1511).
// The existence and name of an original header are NOT evidenced; this file is
// named after the .cpp per docs/WORKFLOW.md.
//
// It also carries provisional views of two types that belong to other,
// not yet reconstructed translation units:
//   * the allocator base class       (memory.cpp, TU 1509, vtable vt_14f44d8)
//   * the heap embedded at +0x50     (bigmalloc.cpp, TU 1503)
// Only what TU 1511 touches is described.  Move them when their TUs are done.
#ifndef RECON_CORELIB_MEMORY_ALLOCATOR_POOL_H
#define RECON_CORELIB_MEMORY_ALLOCATOR_POOL_H

#include "../corelib-pilot-externs.h"

// ---------------------------------------------------------------------------
// Heap object from bigmalloc.cpp (TU 1503): Unk_BigMallocHeap, its node visitor
// type and the heap functions are declared in the shared header (recon-d,
// TU 1503 reconstructed in src/shared/corelib/memory/bigmalloc.cpp).
// ---------------------------------------------------------------------------
#include "unk/memory.h"

// ---------------------------------------------------------------------------
// Object referenced by the allocator base class at +0x38.  Type UNRESOLVED.
// memory.cpp calls its slots +0x10, +0x60, +0x68 and +0x70; TU 1511 calls only
// slot +0x48, with no argument besides `this` (0xc7f75b).  Whether this is the
// allocator interface itself is not established, so it gets its own view.
// ---------------------------------------------------------------------------
class Unk_Allocator_14f44d8;
class Unk_AllocatorField38
{
public:
    // Slot signatures below +0x48 were refined by recon-e from memory.cpp (TU 1509),
    // which names this member 'm_pTracker' (assert text in 'SetTracker').
    virtual void        vf_00();   // UNRESOLVED
    virtual void        vf_08();   // UNRESOLVED
    virtual void        vf_10();   // forwarded by base vf_18 (sub_0c7e360)
    virtual void        vf_18(Unk_Allocator_14f44d8* pAllocator);  // SetTracker: this allocator / NULL on detach
    virtual void        vf_20();   // UNRESOLVED
    virtual void        vf_28();   // UNRESOLVED
    virtual void*       vf_30(void* p);  // sub_0c7df70: non-NULL ends the search
    virtual I32         vf_38(void* p);  // sub_0c7e070: -1 = not found
    virtual void        vf_40();   // UNRESOLVED
    virtual void        vf_48();   // called from Unk_AllocatorPool_14f47b0::vf_d0; result unused
    virtual void        vf_50();   // UNRESOLVED
    virtual void        vf_58(const char* file, int line, const char* func, void* p, U64 size); // sub_0c7e3c0
    virtual void        vf_60(void* const* pLow);  // forwarded by base vf_20 (sub_0c7e390); arg type from tu_1501 AllocationTracker
    virtual void        vf_68();   // forwarded by base vf_28 (sub_0c7e370)
    virtual const char* vf_70();   // allocator name fallback (sub_0c7d630)
};

// ---------------------------------------------------------------------------
// Allocator base class from memory.cpp / memory.h (TU 1509), vtable vt_14f44d8.
// Class name UNRESOLVED.  28 virtual slots (+0x00 .. +0xd8): vt_14f44d8+0x10 holds 28
// entries (recon-e); slots +0xe0/+0xe8 are introduced by the derived classes.
// Slots not overridden by the pool allocator keep `void vf_XX()` placeholders:
// their signatures are UNRESOLVED.
// ---------------------------------------------------------------------------
class Unk_Allocator_14f44d8
{
public:
    Unk_Allocator_14f44d8(const char* name);          // sub_0c7e2a0

    virtual ~Unk_Allocator_14f44d8();                 // +0x00 sub_0c7e2e0, +0x08 sub_0c7e310
    virtual void  vf_10();                            // +0x10 base: sub_0c7e340
    virtual void  vf_18();                            // +0x18 base: sub_0c7e360
    virtual void  vf_20(void* const* pCur);           // +0x20 sub_0c7e390 (heap override: SetHeapCurrent(*pCur))
    virtual void  vf_28();                            // +0x28 sub_0c7e370
    virtual void* vf_30();                            // +0x30 sub_0c7e3b0 (returns 0; heap override returns its current top)
    virtual void  vf_38(bool a1, U64 a2);             // +0x38 (pool vtable: sub_09b2770, a bare `ret`); args from sub_0c7d0e0
    virtual void  vf_40();                            // +0x40
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func);  // +0x48
    // +0x50: AllocateImp with the try flag in the page allocators (0xb440a0 / 0xb466b0 pass 1 as
    // the 7th argument); the base sub_000a5c0 returns 0.  render-1: was `void vf_50()`, contradicted
    // by those overrides; no caller or other override of this slot exists in src.
    virtual void* vf_50(U32 size, U32 align, const char* file, int line, const char* func);
    virtual void  vf_58(void* p, const char* file, int line, const char* func);              // +0x58
    virtual bool  vf_60();                            // +0x60
    virtual bool  vf_68(void* p);                     // +0x68
    virtual bool  vf_70(void* p);                     // +0x70
    virtual bool  vf_78(const void* p);               // +0x78 sub_000a6f0 asserts with function name 'IsPtrInDoubleFrameRange'; args from the heap override 0xc7f060
    virtual bool  vf_80(U32 size, U32 align);         // +0x80
    virtual void* vf_88();                            // +0x88
    virtual U32   vf_90();                            // +0x90
    virtual U32   vf_98();                            // +0x98
    virtual U32   vf_a0();                            // +0xa0 sub_000a730; U32 from the tagged-heap override 0xc7b830 (recon-d)
    virtual bool  vf_a8(void* p, U32 subTag);         // +0xa8 sub_000a740; args/result from the tagged-heap override 0xc7b690 (recon-d)
    virtual U64   vf_b0();                            // +0xb0 sub_000a750; U64 from the tagged-heap override 0xc7b840 (recon-d)
    virtual U32   vf_b8(void* p);                     // +0xb8
    virtual void  vf_c0();                            // +0xc0 sub_000a760
    virtual void  vf_c8();                            // +0xc8 sub_000a770
    virtual void  vf_d0();                            // +0xd0
    virtual void  vf_d8();                            // +0xd8

    // Non-virtual helpers defined in memory.cpp, used by the pool allocator.
    void        sub_0c7e520();   // INFERRED: take the spin lock at +0x10 when m_isThreadSafe
    void        sub_0c7e5e0();   // INFERRED: release that lock when m_isThreadSafe
    const char* sub_0c7d630();   // INFERRED: field_48, else field_38->vtbl[+0x70](), else "Unnamed"
    void        sub_0c7e3c0(void* p, const char* file, int line, const char* func, U64 size);  // UNRESOLVED: post-free bookkeeping
    // Added by recon-e (memory.cpp, TU 1509):
    bool        sub_0c7e590();   // INFERRED: single try-lock; true when acquired or not thread safe
    bool        sub_0c7e5f0(bool value);                 // swaps field_40, returns the old value
    void        SetTracker(Unk_AllocatorField38* pNewTracker);  // string-evidence 'SetTracker'
    void        sub_0c7e680();   // detach m_pTracker (vf_18(NULL)), clear it

    // +0x00 vptr
    U8                     field_08;         // +0x08  flag tested/cleared by vf_d0
    U8                     field_09;         // +0x09  cleared together with field_08 by the constructor
    U8                     pad_0a[6];
    U64                    field_10;         // +0x10  INFERRED: spin-lock word (0 free, ~0 held)
    U64                    pad_18;           // +0x18  not accessed
    U64                    field_20;         // +0x20  zeroed by the constructor
    U64                    pad_28;           // +0x28  not accessed
    U8                     m_isThreadSafe;   // +0x30  string-evidence: '!m_isThreadSafe' in sub_0c7e4c0 ('MakeThreadSafe')
    U8                     pad_31[7];
    Unk_AllocatorField38*  field_38;         // +0x38  polymorphic object, NULL after construction; type UNRESOLVED
    U8                     field_40;         // +0x40  INFERRED: "assert when an allocation fails"; 1 after construction
    U8                     pad_41[7];
    const char*            field_48;         // +0x48  INFERRED: allocator name (constructor argument)
};

// ---------------------------------------------------------------------------
// The pool allocator, vtable vt_14f47b0.  Class name UNRESOLVED; the tag is
// taken from the file name allocator-pool.cpp.  sizeof >= 0xd0.
// Two further vtables (slot block at 0x1474058 and 0x14ea6e8) reuse the
// functions of this TU, i.e. there are at least two derived classes.
// ---------------------------------------------------------------------------
class Unk_AllocatorPool_14f47b0 : public Unk_Allocator_14f44d8
{
public:
    Unk_AllocatorPool_14f47b0(const char* name);      // 0xc7f330

    virtual ~Unk_AllocatorPool_14f47b0();             // +0x00 0xc7f370, +0x08 0xc7f3a0
    virtual void  vf_10();                            // +0x10 0xc7f3e0
    virtual void  vf_18();                            // +0x18 0xc7f410
    virtual void  vf_40();                            // +0x40 0xc7f7f0
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func);  // +0x48 0xc7f4f0
    virtual void  vf_58(void* p, const char* file, int line, const char* func);              // +0x58 0xc7f620
    virtual bool  vf_60();                            // +0x60 0xc7f7b0
    virtual bool  vf_68(void* p);                     // +0x68 0xc7f7c0
    virtual bool  vf_70(void* p);                     // +0x70 0xc7f7e0
    virtual bool  vf_80(U32 size, U32 align);         // +0x80 0xc7f6a0
    virtual void* vf_88();                            // +0x88 0xc7f780
    virtual U32   vf_90();                            // +0x90 0xc7f790
    virtual U32   vf_98();                            // +0x98 0xc7f7a0
    virtual U32   vf_b8(void* p);                     // +0xb8 0xc7f7d0
    virtual void  vf_d0();                            // +0xd0 0xc7f740
    virtual void  vf_d8();                            // +0xd8 0xc7f770
    virtual void  vf_e0(void* mem, U64 size);         // +0xe0 0xc7f440  ('Init'); new in this class
    virtual void  vf_e8();                            // +0xe8 sub_000a780; new in this class

    Unk_BigMallocHeap field_50;   // +0x50
    void*             field_c0;   // +0xc0  `mem` argument of Init
    U64               field_c8;   // +0xc8  `size` argument of Init (stored as 64 bits, read back as 32)
};

// The 'Network' and 'Network Process' pools of common-allocator.cpp [V 0x9356, 0x9986].
extern Unk_AllocatorPool_14f47b0 g_1564980, g_15651c0;

#endif // RECON_CORELIB_MEMORY_ALLOCATOR_POOL_H
