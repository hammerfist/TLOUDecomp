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
// Heap object from bigmalloc.cpp (TU 1503).  Type name UNRESOLVED.
// Size 0x70 is INFERRED from the pool allocator layout (+0x50 .. +0xc0).
// ---------------------------------------------------------------------------
struct Unk_BigMallocHeap
{
    U8    pad_00[0x20];
    void* field_20;       // +0x20  INFERRED: start of the managed memory (NULL until Init)
    U8    pad_28[0x48];
};

// Node visitor used by sub_0c78a90.  Signature INFERRED from the call at
// 0xc78bd0 (six register arguments, two stack arguments):
//   pNode      rdi   node header address
//   size       esi   |signed size word of the node|
//   unk3       edx   constant 0x20 at the only call site
//   unk4       ecx   constant 0x10 at the only call site
//   isFree     r8d   1 when the node's signed size word is > 0 (setg ; movzx).
//                    The only known callee tests r8b alone (xor r8b,1 ; jne), hence `bool`.
//   numFree    r9d   number of nodes with size word > 0 (counted before the walk)
//   numUsed    [rsp] number of the other nodes
//   pUserData  [rsp+8]
typedef void (*Unk_BigMallocVisitFn)(void* pNode, U32 size, U32 unk3, U32 unk4, bool isFree,
                                     U32 numFree, U32 numUsed, void* pUserData);

void  sub_0c77780(Unk_BigMallocHeap* pHeap);                        // INFERRED: constructor
void  sub_0c77810(Unk_BigMallocHeap* pHeap);                        // INFERRED: clear all fields under the heap lock
void  sub_0c77890(Unk_BigMallocHeap* pHeap);                        // INFERRED: destructor (clears +0x20..+0x47)
void  sub_0c778d0(Unk_BigMallocHeap* pHeap, void* mem, U32 size);   // 'Init' (assert string in bigmalloc.cpp)
bool  sub_0c77aa0(Unk_BigMallocHeap* pHeap, void* p);               // 'IsValidPtr' (assert string in bigmalloc.cpp)
bool  sub_0c77b30(Unk_BigMallocHeap* pHeap, void* p);               // INFERRED: p inside [mem, mem + size)
void* sub_0c77cd0(Unk_BigMallocHeap* pHeap, U32 size, U32 align, U32 unk4);  // INFERRED: allocate
void  sub_0c78470(Unk_BigMallocHeap* pHeap, void* p);               // INFERRED: free
U32   sub_0c789c0(Unk_BigMallocHeap* pHeap, void* p);               // INFERRED: size of an allocated block, 0 if not one
U32   sub_0c78a00(Unk_BigMallocHeap* pHeap);                        // INFERRED: sum of the free-list node sizes
void  sub_0c78a90(Unk_BigMallocHeap* pHeap, Unk_BigMallocVisitFn fn, void* pUserData);  // 'VisitAllNodes' (assert string)
void  sub_0c78d30(Unk_BigMallocHeap* pHeap);                        // UNRESOLVED: calls sub_0c77f60 under the heap lock

// ---------------------------------------------------------------------------
// Object referenced by the allocator base class at +0x38.  Type UNRESOLVED.
// memory.cpp calls its slots +0x10, +0x60, +0x68 and +0x70; TU 1511 calls only
// slot +0x48, with no argument besides `this` (0xc7f75b).  Whether this is the
// allocator interface itself is not established, so it gets its own view.
// ---------------------------------------------------------------------------
class Unk_AllocatorField38
{
public:
    virtual void vf_00();   // UNRESOLVED
    virtual void vf_08();   // UNRESOLVED
    virtual void vf_10();   // UNRESOLVED
    virtual void vf_18();   // UNRESOLVED
    virtual void vf_20();   // UNRESOLVED
    virtual void vf_28();   // UNRESOLVED
    virtual void vf_30();   // UNRESOLVED
    virtual void vf_38();   // UNRESOLVED
    virtual void vf_40();   // UNRESOLVED
    virtual void vf_48();   // called from Unk_AllocatorPool_14f47b0::vf_d0; result unused
};

// ---------------------------------------------------------------------------
// Allocator base class from memory.cpp / memory.h (TU 1509), vtable vt_14f44d8.
// Class name UNRESOLVED.  30 virtual slots (+0x00 .. +0xe8).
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
    virtual void  vf_20();                            // +0x20 sub_0c7e390
    virtual void  vf_28();                            // +0x28 sub_0c7e370
    virtual void  vf_30();                            // +0x30 sub_0c7e3b0
    virtual void  vf_38();                            // +0x38 (pool vtable: sub_09b2770, a bare `ret`)
    virtual void  vf_40();                            // +0x40
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func);  // +0x48
    virtual void  vf_50();                            // +0x50 sub_000a5c0
    virtual void  vf_58(void* p, const char* file, int line, const char* func);              // +0x58
    virtual bool  vf_60();                            // +0x60
    virtual bool  vf_68(void* p);                     // +0x68
    virtual bool  vf_70(void* p);                     // +0x70
    virtual void  vf_78();                            // +0x78 sub_000a6f0 asserts with function name 'IsPtrInDoubleFrameRange'
    virtual bool  vf_80(U32 size, U32 align);         // +0x80
    virtual void* vf_88();                            // +0x88
    virtual U32   vf_90();                            // +0x90
    virtual U32   vf_98();                            // +0x98
    virtual void  vf_a0();                            // +0xa0 sub_000a730
    virtual void  vf_a8();                            // +0xa8 sub_000a740
    virtual void  vf_b0();                            // +0xb0 sub_000a750
    virtual U32   vf_b8(void* p);                     // +0xb8
    virtual void  vf_c0();                            // +0xc0 sub_000a760
    virtual void  vf_c8();                            // +0xc8 sub_000a770
    virtual void  vf_d0();                            // +0xd0
    virtual void  vf_d8();                            // +0xd8
    virtual void  vf_e0(void* mem, U64 size);         // +0xe0
    virtual void  vf_e8();                            // +0xe8 (pool vtable: sub_000a780)

    // Non-virtual helpers defined in memory.cpp, used by the pool allocator.
    void        sub_0c7e520();   // INFERRED: take the spin lock at +0x10 when m_isThreadSafe
    void        sub_0c7e5e0();   // INFERRED: release that lock when m_isThreadSafe
    const char* sub_0c7d630();   // INFERRED: field_48, else field_38->vtbl[+0x70](), else "Unnamed"
    void        sub_0c7e3c0(void* p, const char* file, int line, const char* func, U64 size);  // UNRESOLVED: post-free bookkeeping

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
    virtual void  vf_e0(void* mem, U64 size);         // +0xe0 0xc7f440  ('Init')

    Unk_BigMallocHeap field_50;   // +0x50
    void*             field_c0;   // +0xc0  `mem` argument of Init
    U64               field_c8;   // +0xc8  `size` argument of Init (stored as 64 bits, read back as 32)
};

#endif // RECON_CORELIB_MEMORY_ALLOCATOR_POOL_H
