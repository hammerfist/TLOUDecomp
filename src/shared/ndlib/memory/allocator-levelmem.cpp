// allocator-levelmem.cpp
//
// TU 1014, 23 functions, 0x009869c0 .. 0x00987030.  Reconstructed by recon-mem.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/memory/allocator-levelmem.cpp
//
// What it is: an allocator (base class vt_14f44d8, see
// src/shared/corelib/memory/allocator-pool.h) that allocates "level login"
// memory for one package from the package manager (package-mgr.cpp) inside
// the loading heap (loadingheap.cpp); vtable 0x14e97c8.  Individual frees are
// ignored.  A small stack wrapper (0x986f20 / 0x986fb0) constructs one named
// "LevelMemAlloc" for a package and pushes it on the allocator stack for its
// lifetime.
//
// Also in this TU: five inline virtual functions of the allocator BASE class
// (the copies referenced by the base vtable vt_14f44d8: slots +0x80, +0x98,
// +0xb8, +0xd0, +0xd8).  INFERRED: defined inline in corelib/memory/memory.h
// and emitted here first; reconstructed below as out-of-line definitions.
//
// Names from strings: Allocate, LevelMemAlloc, LoadingHeap::s_PageSize, pData,
// PostAllocate (memory.h).  The class names are UNRESOLVED.
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-memory.h"
#include "../../corelib/memory/allocator-pool.h"

// @func 0x009869c0 sym=_ZL11sub_09869c0PcmPKcz
// @func 0x00986a80 sym=_ZL11sub_0986a80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09869c0, sub_0986a80)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/memory/allocator-levelmem.cpp";

class Unk_AllocatorLevelMem_14e97c8 : public Unk_Allocator_14f44d8
{
public:
    Unk_AllocatorLevelMem_14e97c8(const char* name);                // 0x986ba0
    virtual ~Unk_AllocatorLevelMem_14e97c8();                       // +0x00 0x986be0, +0x08 0x986c10
    virtual void  vf_10();                                          // +0x10 0x986c50
    virtual void  vf_38(bool a1, U64 a2);                           // +0x38 0x986e90
    virtual void  vf_40();                                          // +0x40 0x986f10
    virtual void* vf_48(U32 size, U32 align, const char* file, int line, const char* func);  // +0x48 0x986c70 'Allocate'
    virtual void  vf_58(void* p, const char* file, int line, const char* func);              // +0x58 0x986e80
    virtual bool  vf_60();                                          // +0x60 0x986ec0
    virtual bool  vf_68(void* p);                                   // +0x68 0x986ed0
    virtual bool  vf_70(void* p);                                   // +0x70 0x986ef0
    virtual void* vf_88();                                          // +0x88 0x986ea0
    virtual U32   vf_90();                                          // +0x90 0x986eb0

    void sub_0986c60(Unk_PackageMgr* pMgr, Unk_LoadingHeap* pHeap, Unk_Package* pPackage);

    Unk_PackageMgr*  m_pPackageMgr;   // +0x50 [V] (g_1754d68 in the wrapper) [I name]
    Unk_LoadingHeap* m_pLoadingHeap;  // +0x58 [V] (g_1754c10) [I name]
    Unk_Package*     m_pPackage;      // +0x60 [V] passed as 'pPackage' to package-mgr.cpp
};

// Stack wrapper (non-polymorphic; the allocator is its first member).
struct Unk_ScopedLevelMemAlloc
{
    Unk_ScopedLevelMemAlloc(Unk_Package* pPackage, const char* file, int line, const char* func);  // 0x986f20
    ~Unk_ScopedLevelMemAlloc();                                     // 0x986fb0
    Unk_AllocatorLevelMem_14e97c8 m_alloc;
};

// @func 0x00986ba0
Unk_AllocatorLevelMem_14e97c8::Unk_AllocatorLevelMem_14e97c8(const char* name)
    : Unk_Allocator_14f44d8(name), m_pPackageMgr(NULL), m_pLoadingHeap(NULL)
{
    vf_10();
}

// @func 0x00986c10 sym=_ZN29Unk_AllocatorLevelMem_14e97c8D0Ev
// @func 0x00986be0
Unk_AllocatorLevelMem_14e97c8::~Unk_AllocatorLevelMem_14e97c8()
{
    vf_10();
}

// @func 0x00986c50
// Slot +0x10: nothing beyond the base reset.
void Unk_AllocatorLevelMem_14e97c8::vf_10()
{
    Unk_Allocator_14f44d8::vf_10();
}

// @func 0x00986c60
// INFERRED role: Init (sets the package manager, the loading heap, the package).
void Unk_AllocatorLevelMem_14e97c8::sub_0986c60(Unk_PackageMgr* pMgr, Unk_LoadingHeap* pHeap,
                                                Unk_Package* pPackage)
{
    m_pPackageMgr = pMgr;
    m_pLoadingHeap = pHeap;
    m_pPackage = pPackage;
}

// @func 0x00986c70
// Slot +0x48, name evidence 'Allocate': one allocation must fit in a loading
// heap page; allocates for the package under the allocator lock.  On failure
// (and when the assert-on-failure flag +0x40 is set) the memory.h PostAllocate
// assertion fires, then this file's own 'Level login allocation has failed'.
void* Unk_AllocatorLevelMem_14e97c8::vf_48(U32 size, U32 align, const char* file, int line,
                                           const char* func)
{
    RECON_ASSERTF(size < g_1754d18, "numBytes < LoadingHeap::s_PageSize", s_file, "Allocate", 0x34,
                  "Allocation of %d bytes exceeds page size", size);
    sub_0c7e520();
    void* const pData = sub_0a58530(m_pPackageMgr, m_pPackage, size, align, file, line, func);
    sub_0c7e5e0();
    if (pData == NULL && field_40 != 0) {
        RECON_ASSERTF(false, "pData", ".\\corelib/memory/memory.h", "PostAllocate", 0xdc,
                      "Allocation failed: %llu bytes %d aligned in %s:%d.\n%s [F:%llu T:%llu]",
                      (U64)size, align, sub_0c86bc0(file), line, sub_0c7d630(),
                      (U64)vf_98(), (U64)vf_90());
    }
    RECON_ASSERTF(pData != NULL || field_40 == 0, "pData", s_file, "Allocate", 0x3f,
                  "Level login allocation has failed.\n");
    return pData;
}

// @func 0x00986e80
// Slot +0x58: frees are ignored (the level memory goes away with the package).
void Unk_AllocatorLevelMem_14e97c8::vf_58(void* p, const char* file, int line, const char* func)
{
    (void)p; (void)file; (void)line; (void)func;
}

// @func 0x00986e90
void Unk_AllocatorLevelMem_14e97c8::vf_38(bool a1, U64 a2)
{
    (void)a1; (void)a2;
}

// @func 0x00986ea0
// Slot +0x88: base address = start of the loading heap.
void* Unk_AllocatorLevelMem_14e97c8::vf_88()
{
    return m_pLoadingHeap->m_mainHeap.m_pData;
}

// @func 0x00986eb0
// Slot +0x90: size = page count * page stride of the standard heap (32-bit).
U32 Unk_AllocatorLevelMem_14e97c8::vf_90()
{
    return (U32)m_pLoadingHeap->m_mainHeap.m_numElements * (U32)m_pLoadingHeap->m_mainHeap.field_30;
}

// @func 0x00986ec0
// Slot +0x60: valid once a loading heap is set.
bool Unk_AllocatorLevelMem_14e97c8::vf_60()
{
    return m_pLoadingHeap != NULL;
}

// @func 0x00986ed0
// Slot +0x68: p belongs to some package.
bool Unk_AllocatorLevelMem_14e97c8::vf_68(void* p)
{
    return sub_0a583b0(m_pPackageMgr, p) != NULL;
}

// @func 0x00986ef0
// Slot +0x70: p lies in the loading heap.
bool Unk_AllocatorLevelMem_14e97c8::vf_70(void* p)
{
    if (m_pLoadingHeap == NULL)
        return false;
    return sub_0a501f0(m_pLoadingHeap, p);
}

// @func 0x00986f10
void Unk_AllocatorLevelMem_14e97c8::vf_40()
{
}

// @func 0x00986f20
// The allocator is named "LevelMemAlloc", bound to the global package manager
// and loading heap, and pushed with the caller's file / line / function.
Unk_ScopedLevelMemAlloc::Unk_ScopedLevelMemAlloc(Unk_Package* pPackage, const char* file, int line,
                                                 const char* func)
    : m_alloc("LevelMemAlloc")
{
    m_alloc.sub_0986c60(&g_1754d68, &g_1754c10, pPackage);
    // INFERRED: pushed through the C view of the allocator-stack API.
    PushAllocator((Unk_Allocator*)&m_alloc, file, line, func);
}

// @func 0x00986fb0
Unk_ScopedLevelMemAlloc::~Unk_ScopedLevelMemAlloc()
{
    PopAllocator();
}

// ---------------------------------------------------------------------------
// Inline virtuals of the allocator base class (vt_14f44d8), emitted here.
// ---------------------------------------------------------------------------

// @func 0x00986ff0
// Base slot +0x80 (can allocate size/align): whatever slot +0x60 says.
bool Unk_Allocator_14f44d8::vf_80(U32 size, U32 align)
{
    (void)size; (void)align;
    return vf_60();
}

// @func 0x00987000
// Base slot +0x98 (free bytes): 0.
U32 Unk_Allocator_14f44d8::vf_98()
{
    return 0;
}

// @func 0x00987010
// Base slot +0xb8: 0.
U32 Unk_Allocator_14f44d8::vf_b8(void* p)
{
    (void)p;
    return 0;
}

// @func 0x00987020
// Base slot +0xd0: clears the flag at +0x08.
void Unk_Allocator_14f44d8::vf_d0()
{
    field_08 = 0;
}

// @func 0x00987030
// Base slot +0xd8: empty.
void Unk_Allocator_14f44d8::vf_d8()
{
}
