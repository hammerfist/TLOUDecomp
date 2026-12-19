// shared/src/gamelib/ndphys/havok-alloc-base.cpp (TU 937, 0x914bd0..0x917add).
// Reconstructed by phys9. Path from the allocator assertions. 96 game functions.
// Omitted: 0x9178f0..0x917970 and 0x9179f0 are shared with library vtables
// (0x14f9610, 0x14f9290 etc.). Other entries implement the game adapters.
// HavokMem starts at g_havok+0x40. Offset access below keeps that overlapping
// view distinct from the main configuration. The pool allocator uses 512 size
// classes and 8192-byte pools. Free bits are consumed from the high end.
#include "unk/assert.h"
#include "unk/ndphys.h"
#include "unk/ndlib-memory.h"
#include "../../corelib/job/job-system.h"
#include "../../corelib/memory/allocator-heap.h"

#define MEM_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-alloc-base.cpp"
#define ALLOC_HEADER ".\\gamelib/ndphys/havok-alloc.h"
#define SMALL_HEADER ".\\ndlib/memory/smalloc.h"

template<class T> static inline T& Field(void* base, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + offset);
}
template<class T> static inline T& HavokField(size_t offset)
{
    return Field<T>(&g_16982c0, offset);
}
template<class Fn> static inline Fn Slot(void* object, size_t offset)
{
    return Field<Fn*>(object, 0)[offset / 8];
}

struct Unk_937Heap {
    void** vtable;                     // +0x00
    Unk_SmallocAllocator* m_buckets;    // +0x08
    uint32_t context;                  // +0x10
    uint8_t pad_14[12];
    Unk_SpinLock lock;                  // +0x20
};
struct Unk_937Adapter {
    void** vtable;
    uint32_t context;
    uint32_t field_0c;   // +0x0c cleared by sub_0917160 [V]
    Unk_SpinLock lock;
};
static_assert(sizeof(Unk_937Heap) == 0x40, "game heap");
static_assert(sizeof(Unk_HkMemoryRouter) == 0x80, "worker router");
static_assert(sizeof(Unk_SmallocAllocator) == 16, "bucket");
static_assert(offsetof(Unk_Havok, field_70) == 0x70, "warning times");
static_assert(offsetof(Unk_Havok, field_ac8) == 0xac8, "owner label ends here");

static inline Unk_Allocator* Allocator(uint32_t context)
{
    Unk_AllocContext c = {context};
    return sub_0c7d170(&c);
}
static inline Unk_Allocator_14f44d8* BaseAllocator(uint32_t context)
{
    return reinterpret_cast<Unk_Allocator_14f44d8*>(Allocator(context));
}
static inline uint32_t Context() { return HavokField<uint32_t>(0x40); }
static inline Unk_AllocContext MemContext()
{
    Unk_AllocContext c = {Context()};
    return c;
}
static inline Unk_Allocator_14f44d8* GetAllocator(const Unk_AllocContext& c)
{
    return reinterpret_cast<Unk_Allocator_14f44d8*>(sub_0c7d170(&c));
}
static inline Unk_HkHeapAllocator*& Heap() { return HavokField<Unk_HkHeapAllocator*>(0xd0); }
static inline Unk_HkHeapAllocator*& OtherHeap() { return HavokField<Unk_HkHeapAllocator*>(0xd8); }
static inline void*& System() { return HavokField<void*>(0xc0); }
static inline uint32_t Allocated(void* a) { return Field<uint32_t>(a, 0x80); }

static inline void Defaults(void* mem)
{
    Field<uint32_t>(mem, 8) = uint32_t(sub_0c7d010(0x54));
    Field<uint32_t>(mem, 0xc) = 0;
    Field<uint32_t>(mem, 0x10) = 512;
    Field<float>(mem, 0x1c) = 0.944444418f;
    Field<float>(mem, 0x20) = 0.05f;
    Field<uint32_t>(mem, 0x28) = 0;
    Field<uint32_t>(mem, 0x2c) = 0;
    for (unsigned i = 0; i < 5; ++i)
        Field<float>(mem, 0x30 + 4*i) = -__FLT_MAX__;
    Field<uint8_t>(mem, 0x44) = 0;
    Field<uint8_t>(mem, 0x45) = 0;
    Field<uint8_t>(mem, 0x52) = 0;
    memset(static_cast<uint8_t*>(mem) + 0x47, 0, 4);
    Field<uint32_t>(mem, 0x4c) = 0;
    Field<int32_t>(mem, 0x64) = -1;
    Field<void*>(mem, 0x78) = NULL;
    Field<uint8_t>(mem, 0x51) = 1;
    Field<uint32_t>(mem, 0x60) = 1;
    Field<uint32_t>(mem, 0x390) = 0;
    Field<uint8_t>(mem, 0x394) = 0;
    Field<uint8_t>(mem, 0x50) = 0;
    Field<uint32_t>(mem, 0x3a0) = 0;
    Field<uint8_t>(mem, 0x3a4) = 0;
    Field<uint8_t>(mem, 0x3a5) = 0;
    Field<uint32_t>(mem, 0x3a8) = 0;
    Field<uint32_t>(mem, 0x3ac) = 1;
}

// @func 0x00914bd0
void sub_0914bd0(void* mem)
{
    Field<uint64_t>(mem, 0) = 0;
    Field<uint32_t>(mem, 0x2c) = 0;
    for (unsigned i = 0; i < 5; ++i)
        sub_0e25f50(&Field<Unk_HkMemoryRouter>(mem, 0xa8 + i*0x80));
    Field<uint32_t>(mem, 0x3ac) = 1;
    Field<void*>(mem, 0x3b8) = NULL;
    Defaults(mem);
    Field<void*>(mem, 0x90) = NULL;
    Field<uint8_t>(mem, 0x46) = 0;
    Field<uint32_t>(mem, 0x24) = 0;
    memset(static_cast<uint8_t*>(mem) + 0x3b0, 0, 16);
    Field<void*>(mem, 0x3c0) = NULL;
}

// @func 0x00914d30
void sub_0914d30(void* mem)
{
    Defaults(mem);
    memset(static_cast<uint8_t*>(mem) + 0x3b0, 0, 16);
    Field<uint32_t>(mem, 0x3c0) = 0;
}

// @func 0x00914e20
Unk_HkHeapAllocator* sub_0914e20()
{
    return tls_m018->m_pHeap;
}

// @func 0x00914e40
uint32_t sub_0914e40()
{
    return 0x2080;
}

static inline void* SystemMalloc(uint32_t size, int32_t alignment)
{
    if (HavokField<uint8_t>(0x84)) {
        uint32_t full = size + 12;
        uint32_t pages = full / 0x2080 + (full % 0x2080 != 0);
        size = pages * 0x2080 - 12;
        // Q14: written as a max (cmp 0x7f; cmovle), same result as "if (alignment < 128)".
        alignment = alignment > 128 ? alignment : 128;
    }
    Unk_AllocContext context = {Context()};
    void* p = sub_0c813a0(size, &context, alignment);
    if (!p) {
        sub_0918a80();
        HavokField<uint8_t>(0x3e5) = 1;
        RECON_ASSERT_FAIL("!\"*** HAVOK IS OUT OF MEMORY! ***\"", MEM_FILE, "HavokSystemMallocEx", "", 0xdd);
    }
    return p;
}

// @func 0x00914e50
void* HavokSystemMallocEx(uint32_t size, int32_t alignment)
{
    return SystemMalloc(size, alignment);
}

// @func 0x00914f10
void HavokSystemFree(void* p)
{
    if (!p)
        return;
    // INFERRED: the three context copies are this function's own temporaries, in source order in the
    // frame (rbp-0x18, -0x20, -0x28), as the assert text's Memory::GetAllocator(mem.m_context)
    // implies.
    if (GetAllocator(MemContext())->vf_70(p)) {
        RECON_ASSERT(GetAllocator(MemContext())->vf_68(p),
                     "Memory::GetAllocator(mem.m_context)->IsValidPtr(pActual)", MEM_FILE, "HavokSystemFree", 0x128);
        GetAllocator(MemContext())->vf_58(p, "", 0, "");
    } else {
        RECON_ASSERTF(false, "false", MEM_FILE, "HavokSystemFree", 0x133,
                      "Trying to free havok memory that is not in physics allocator");
    }
}

static inline void InitHeap(Unk_937Heap* heap, bool buckets)
{
    heap->vtable = vt_14e7ee0 + 2;
    heap->m_buckets = NULL;
    __sync_lock_test_and_set(&heap->lock.m_word, int64_t(0));
    heap->lock.field_10 = 0;
    __sync_lock_test_and_set(&heap->lock.m_word, int64_t(0));
    heap->context = 0;
    if (buckets) {
        heap->context = Context();
        Unk_AllocContext c = {0x1e};
        heap->m_buckets = static_cast<Unk_SmallocAllocator*>(sub_0c812c0(0x2000, &c, 4));
        RECON_ASSERT(heap->m_buckets, "m_buckets", MEM_FILE, "HavokHeapAllocator", 0x4f4);
        for (uint32_t i = 0; i < 512; ++i) {
            // Q14: element size computed before the bucket address (load order).
            uint32_t elemBytes = (8192 / (i + 1)) & ~15u;
            sub_0986300(&heap->m_buckets[i], elemBytes, 8192, 128);
        }
    }
}

// @func 0x00915030
void HavokAllocInitFirstTime()
{
    RECON_ASSERT(!Heap(), "mem.m_pHeapAllocator == NULL", MEM_FILE, "HavokAllocInitFirstTime", 0x178);
    Unk_AllocContext c = {0x1e};
    Unk_937Heap* heap = static_cast<Unk_937Heap*>(sub_0c812c0(0x40, &c, 16));
    InitHeap(heap, true);
    Heap() = reinterpret_cast<Unk_HkHeapAllocator*>(heap);
    OtherHeap() = reinterpret_cast<Unk_HkHeapAllocator*>(heap);

    RECON_ASSERT(!System(), "!mem.m_pSystem", MEM_FILE, "HavokAllocInitFirstTime", 0x193);
    Unk_AllocContext sys = {0x1e};
    void* system = sub_0c812c0(0x540, &sys, 16);
    sub_0e26270(system);
    Field<void**>(system, 0) = vt_14e80e0 + 2;
    System() = system;
    RECON_ASSERT(system, "mem.m_pSystem", MEM_FILE, "HavokAllocInitFirstTime", 0x198);
}

void sub_0917a00(const char*, void*);

// @func 0x00915250
static void HavokInitMainThread(uint64_t)
{
    tls_m008 = 0;
    sub_0e2bb00(HavokField<Unk_HkMemoryRouter*>(0xe0), sub_0917a00, NULL);
    HavokField<void*>(0x368) = tls_m010;
}

// @func 0x009152b0
static void HavokInitWorkerThread(uint64_t worker)
{
    tls_m008 = uint32_t(worker);
    Unk_HkMemoryRouter* router = &HavokField<Unk_HkMemoryRouter>(0xe8 + uint32_t(worker-1) * size_t(0x80));
    typedef void (*Init)(void*, Unk_HkMemoryRouter*, const char*, uint32_t);
    Slot<Init>(System(), 0x20)(System(), router, NULL, 3);
    sub_0e2bc10(router);
    HavokField<void*>(0x368 + uint32_t(worker) * size_t(8)) = tls_m010;
}

static inline void RunMain(void (*entry)(uint64_t))
{
    Unk_JobDesc desc = {};
    desc.field_00 = entry;
    Unk_JobHandle* handle;
    sub_0c6ad30(&desc, 1, &handle, "", 0, "", 3, 1);
    sub_0c6b090(handle, 0, 0);
}

static inline void RunWorkers(void (*entry)(uint64_t), bool init)
{
    uint64_t n = sub_0c6b4a0()->field_0000.field_30;
    uint32_t count = uint32_t(n <= 6 ? n : 6) - 1;
    Unk_JobHandle* counter = sub_0c6a5e0("", 0, "", count);
    for (uint32_t i = 0; i < count; ++i) {
        Unk_JobArray* jobs = sub_0c6aa30(1, 3, int32_t(2u << (i & 31)));
        Unk_JobDesc desc = {};
        desc.field_00 = entry;
        desc.field_08 = init ? i + 1 : 0;
        desc.field_10[0] = reinterpret_cast<uintptr_t>(counter);
        sub_0c6abd0(jobs, &desc, 1);
        sub_0c6ab40(jobs);
    }
    sub_0c6b090(counter, 0, 0);
}

static inline void* AllocateBuffer(uint32_t size)
{
    Unk_AllocContext c = {Context()};
    return sub_0c812c0(size, &c, 16);
}

// File-local overlay: the four pointers sub_0e262e0 writes (+0x00..+0x18) and
// sub_0e26320 copies into the system. An 8-aligned record (frame slot at
// 0x915c60), not a 16-aligned array.
struct Unk_937SystemSettings {
    void* field_00;
    Unk_HkHeapAllocator* field_08;
    Unk_HkHeapAllocator* field_10;
    void* field_18;
};

static inline Unk_HkMemoryRouter* InitSystem(void* system)
{
    sub_0e26100(system);
    memset(&Field<uint8_t>(system, 0x4f8), 0, 0x44);
    void* solver = &Field<uint8_t>(system, 0x90);
    sub_0e258a0(solver, HavokField<void*>(0x3a0), HavokField<uint32_t>(0x398) << 10);
    Unk_937SystemSettings settings;
    sub_0e262e0(&settings, Field<void*>(system, 0x4f8), Heap(), OtherHeap(), solver);
    sub_0e26320(system, &settings);
    uint64_t frame;
    sub_0e260f0(&frame, 0);
    typedef Unk_HkMemoryRouter* (*Init)(void*, const void*, uint32_t);
    return Slot<Init>(system, 0x10)(system, &frame, 3);
}

void* sub_0915b40(uint32_t, uint32_t, uint32_t);
void sub_0915be0(void*);

// @func 0x00915330
void sub_0915330()
{
    if (!Heap())
        HavokAllocInitFirstTime();
    Unk_Havok& h = g_16982c0;
    HavokField<uint8_t>(0x84) = 0;
    h.field_70 = h.field_74 = h.field_78 = h.field_7c = h.field_80 = -__FLT_MAX__;
    if (h.field_39 | h.field_00)
        HavokField<uint8_t>(1) = 1;
    HavokField<void*>(0x3b0) = NULL;
    HavokField<void*>(0x3c0) = NULL;
    h.field_88 = 0;
    HavokField<uint32_t>(0x48) = uint32_t(sub_0c7d010(0x54));
    HavokField<uint8_t>(0x89) = HavokField<uint8_t>(3);
    HavokField<uint32_t>(0x400) = HavokField<uint32_t>(0x20);
    HavokField<uint32_t>(0x4c) = HavokField<uint32_t>(0x1c);
    HavokField<uint32_t>(0x40) = 0x1d;
    HavokField<uint8_t>(0x92) = 0;
    RECON_ASSERT(!HavokField<uint16_t>(0x8e),
                 "\"These features don't work unless you compile with ENABLE_MEMORY_TRACKING\" && !mem.m_echoAllocsToTty && !mem.m_echoSmallocPoolsToTty",
                 MEM_FILE, "HavokAllocInit", 0x203);
    HavokField<uint32_t>(0x44) = 0;
    Unk_Allocator* a = Allocator(Context());
    uint32_t& leaked = HavokField<uint32_t>(0x404);
    if (!g_17152a0) {
        RECON_ASSERTF(leaked >= Allocated(a), "mem.m_leakedAlloc >= pAllocInst->m_pool.GetAllocatedSize()",
                      MEM_FILE, "HavokAllocInit", 0x22c, "Physics memory not freed for physics. %iB stolen\n",
                      Allocated(a) - leaked);
    }
    leaked = Allocated(a);
    Field<uint32_t>(a, 0x88) = leaked;
    g_1520b08 = sub_0915b40;
    g_1520b10 = sub_0915be0;
    RECON_ASSERT(!HavokField<void*>(0x3f0), "mem.m_aBgRigidBodyBlock == NULL", MEM_FILE, "HavokAllocInit", 0x244);
    HavokField<uint64_t>(0x3f8) = 0;
    h.field_b8 = "BgRigidBodies";
    HavokField<void*>(0x3f0) = SystemMalloc(0x4800, 16);

    uint32_t solver = HavokField<uint32_t>(8);
    HavokField<uint32_t>(0x398) = solver;
    if (solver) {
        h.field_b8 = "solver memory";
        HavokField<void*>(0x3a0) = AllocateBuffer(solver << 10);
        RECON_ASSERT(HavokField<void*>(0x3a0), "mem.m_pSolverMemory", MEM_FILE, "HavokAllocInit", 0x24f);
    }
    uint32_t single = HavokField<uint32_t>(0xc);
    HavokField<uint32_t>(0x3a8) = single;
    HavokField<uint32_t>(0x3b8) = HavokField<uint32_t>(0x10);
    if (single) {
        h.field_b8 = "single frame heap";
        single <<= 10;
        HavokField<void*>(0x3b0) = AllocateBuffer(single);
        RECON_ASSERT(HavokField<void*>(0x3b0), "mem.m_pSingleFrameMemory", MEM_FILE, "HavokAllocInit", 0x259);
        AllocatorHeap* heap = reinterpret_cast<AllocatorHeap*>(Allocator(0x20));
        heap->sub_0c7ec80(HavokField<void*>(0x3b0), single, 2);
        if (!heap->m_isThreadSafe)
            MakeThreadSafe(reinterpret_cast<Unk_c7e4c0_this*>(heap));
    }
    uint32_t dbl = HavokField<uint32_t>(0x3b8);
    if (dbl) {
        h.field_b8 = "double buffer heap";
        HavokField<void*>(0x3c0) = AllocateBuffer(dbl << 11);
        RECON_ASSERT(HavokField<void*>(0x3c0), "mem.m_pDoubleBufferMemory", MEM_FILE, "HavokAllocInit", 0x26d);
        AllocatorHeap* heap = reinterpret_cast<AllocatorHeap*>(Allocator(0x21));
        uint8_t* mem = HavokField<uint8_t*>(0x3c0);
        heap->sub_0c7ece0(mem, mem + (dbl << 10), dbl << 10, 4);
        if (!heap->m_isThreadSafe)
            MakeThreadSafe(reinterpret_cast<Unk_c7e4c0_this*>(heap));
    }
    h.field_b8 = "contact callback queue buffer";
    HavokField<void*>(0x3c8) = AllocateBuffer(HavokField<uint32_t>(0x14) << 10);
    RECON_ASSERT(HavokField<void*>(0x3c8), "mem.m_pContactCallbackQueueBuffer", MEM_FILE, "HavokAllocInit", 0x280);
    h.field_b8 = "hkBaseSystem";
    HavokField<Unk_HkMemoryRouter*>(0xe0) = NULL;
    RECON_ASSERT(System(), "mem.m_pSystem", MEM_FILE, "HavokAllocInit", 0x290);
    HavokField<Unk_HkMemoryRouter*>(0xe0) = InitSystem(System());
    RunMain(HavokInitMainThread);
    RunWorkers(HavokInitWorkerThread, true);
    typedef void (*Set)(void*, uint32_t, bool);
    const uint32_t ids[] = {0xf0ff0080, 0xad67fa3a, 0xad56daaa, 0x0f0f0083};
    for (uint32_t id : ids)
        Slot<Set>(g_1c06a18, 0x28)(g_1c06a18, id, false);
    h.field_b8 = NULL;
}

// @func 0x00915b40
void* sub_0915b40(uint32_t size, uint32_t alignment, uint32_t)
{
    HavokField<uint8_t>(0x85) = HavokField<uint8_t>(0x84);
    HavokField<uint8_t>(0x84) = 0;
    void* p = SystemMalloc(size, alignment);
    HavokField<uint8_t>(0x84) = HavokField<uint8_t>(0x85);
    return p;
}

// @func 0x00915be0
void sub_0915be0(void* p)
{
    HavokField<uint8_t>(0x85) = HavokField<uint8_t>(0x84);
    HavokField<uint8_t>(0x84) = 0;
    HavokSystemFree(p);
    HavokField<uint8_t>(0x84) = HavokField<uint8_t>(0x85);
}

// @func 0x00915c20
Unk_Allocator* sub_0915c20()
{
    return Allocator(0x20);
}

// @func 0x00915c40
Unk_Allocator* sub_0915c40()
{
    return Allocator(0x21);
}

// @func 0x00915c60
Unk_HkMemoryRouter* sub_0915c60(void* system)
{
    return InitSystem(system);
}

// @func 0x00915d20
void sub_0915d20()
{
    if (Heap() && Field<void*>(Heap(), 8))
        HavokField<uint8_t>(0x84) = 1;
}

// @func 0x00915d50
bool sub_0915d50()
{
    return g_16982c0.field_54 < 5 && HavokField<uint8_t>(0x8d);
}

static inline uint32_t Limit(float factor)
{
    return uint32_t(int64_t(float(HavokField<uint32_t>(0x48)) * factor));
}

// @func 0x00915d70
bool sub_0915d70()
{
    if (HavokField<uint8_t>(1))
        return false;
    uint32_t threshold = Limit(HavokField<float>(0x5c));
    return threshold < Allocated(Allocator(Context()));
}

// @func 0x00915dc0
bool sub_0915dc0()
{
    if (HavokField<uint8_t>(1))
        return false;
    uint32_t threshold = Limit((HavokField<float>(0x60) + 1.0f) * HavokField<float>(0x5c));
    return threshold < Allocated(Allocator(Context()));
}

// @func 0x00915e20
void sub_0915e20()
{
    if (Context() != 0x1d)
        return;
    uint32_t threshold = Limit(HavokField<float>(0x5c));
    uint32_t warning = threshold - 0x4b000;
    uint32_t used = Allocated(Allocator(0x1d));
    Unk_Havok& h = g_16982c0;
    h.field_58 = used > warning ? h.field_58 + 1 : 0;
    if (used > threshold) {
        if (!sub_08e2a40(&h))
            ++h.field_54;
    } else {
        h.field_54 = 0;
    }
}

// @func 0x00915eb0
static void HavokDoneMainThread(uint64_t)
{
    sub_0e2bc80();
}

// @func 0x00915ec0
static void HavokDoneWorkerThread(uint64_t)
{
    Unk_HkMemoryRouter* router = tls_m018;
    sub_0e2bc30();
    if (router) {
        typedef void (*Done)(void*, Unk_HkMemoryRouter*, uint32_t);
        Slot<Done>(System(), 0x28)(System(), router, 3);
    }
}

static inline void CloseSystem(void* system)
{
    sub_0e258a0(&Field<uint8_t>(system, 0x90), NULL, 0);
    typedef void (*Shut)(void*, uint32_t);
    Slot<Shut>(system, 0x18)(system, 3);
    for (uint32_t offset = 0x4f8; offset <= 0x500; offset += 8) {
        void*& p = Field<void*>(system, offset);
        if (p) {
            Heap()->BlockFree(p, 16);
            p = NULL;
        }
    }
    sub_0e26100(NULL);
    memset(&Field<uint8_t>(system, 0x508), 0, 0x34);
}

// @func 0x00915f10
void HavokAllocClose(bool final)
{
    Unk_Havok& h = g_16982c0;
    RECON_ASSERT(Heap(), "mem.m_pHeapAllocator != NULL", MEM_FILE, "HavokAllocClose", 0x325);
    h.field_b8 = "contact callback queue buffer";
    BaseAllocator(Context())->vf_58(HavokField<void*>(0x3c8), NULL, 0, NULL);
    HavokField<void*>(0x3c8) = NULL;
    if (HavokField<void*>(0x3a0)) {
        h.field_b8 = "solver memory";
        BaseAllocator(Context())->vf_58(HavokField<void*>(0x3a0), NULL, 0, NULL);
    }
    HavokField<void*>(0x3a0) = NULL;
    HavokField<uint32_t>(0x398) = 0;
    if (HavokField<void*>(0x3b0)) {
        h.field_b8 = "single frame heap";
        BaseAllocator(Context())->vf_58(HavokField<void*>(0x3b0), NULL, 0, NULL);
    }
    HavokField<void*>(0x3b0) = NULL;
    HavokField<uint32_t>(0x3a8) = 0;
    if (HavokField<void*>(0x3c0)) {
        h.field_b8 = "double buffer heap";
        BaseAllocator(Context())->vf_58(HavokField<void*>(0x3c0), NULL, 0, NULL);
    }
    HavokField<void*>(0x3c0) = NULL;
    HavokField<uint32_t>(0x3b8) = 0;
    h.field_b8 = "hkBaseSystem";
    RunWorkers(HavokDoneWorkerThread, false);
    RunMain(HavokDoneMainThread);
    h.field_b8 = "hkMemory";
    CloseSystem(System());
    HavokField<uint64_t>(0x3f8) = 0;
    if (HavokField<void*>(0x3f0)) {
        HavokSystemFree(HavokField<void*>(0x3f0));
        HavokField<void*>(0x3f0) = NULL;
    }
    HavokField<uint32_t>(0x400) = 0;
    if (final) {
        if (Heap())
            Heap()->vf_00();
        if (OtherHeap() && OtherHeap() != Heap())
            OtherHeap()->vf_00();
    }
    HavokField<uint32_t>(0x404) = Allocated(Allocator(Context()));
    h.field_b8 = NULL;
}

// @func 0x00916340
void sub_0916340(void* system)
{
    CloseSystem(system);
}

// @func 0x009163f0
void sub_09163f0(void*, const Unk_AllocContext* context, const char* file, int line, const char* func)
{
    Unk_AllocContext copy = *context;
    PushAllocator(&copy, file, line, func);
}

// @func 0x00916420
void sub_0916420()
{
    PopAllocator();
}

// @func 0x00916430
void sub_0916430(Unk_HkHeapAllocator** saved, Unk_HkHeapAllocator* heap, const char*, int32_t, const char*)
{
    *saved = tls_m018->m_pHeap;
    tls_m018->m_pHeap = heap;
}

// @func 0x00916470
void sub_0916470(Unk_HkHeapAllocator** saved)
{
    tls_m018->m_pHeap = *saved;
}

// @func 0x009164a0
void sub_09164a0(void* system)
{
    memset(&Field<uint8_t>(system, 0x508), 0, 0x34);
}

// @func 0x009164c0
void sub_09164c0(void* system, Unk_HkMemoryRouter* router, const char*, uint32_t flags)
{
    if (flags & 1) {
        router->field_50 = NULL;
        // Both allocators are read before either is stored (one 16-byte copy).
        Unk_HkHeapAllocator* heap = Field<Unk_HkHeapAllocator*>(system, 0x4e0);
        Unk_HkHeapAllocator* debug = Field<Unk_HkHeapAllocator*>(system, 0x4e8);
        router->m_pHeap = heap;
        router->field_60 = debug;
        router->field_68 = NULL;
    }
    if (flags & 2) {
        void* a = Field<void*>(system, 0x500);
        if (!a)
            a = Field<void*>(system, 0x4e0);
        sub_0e24f30(router, a, a, a);
        router->field_50 = router;
        void* solver = Field<void*>(system, 0x4f0);
        // Two stores on separate branches, as in the original.
        if (solver)
            router->field_68 = solver;
        else
            router->field_68 = &Field<uint8_t>(system, 0x90);
    }
}

// @func 0x00916540
void sub_0916540(void*, Unk_HkMemoryRouter* router, uint32_t flags)
{
    if (flags & 2) {
        router->field_68 = NULL;
        router->field_50 = NULL;
        sub_0e24fc0(router);
    }
    if (flags & 1)
        router->m_pHeap = router->field_60 = NULL;
}

// @func 0x00916580
void sub_0916580() {}

// @func 0x00916590
void sub_0916590() {}

// @func 0x009165a0
void sub_09165a0(Unk_937Heap* heap, bool buckets)
{
    InitHeap(heap, buckets);
}

static inline void FreeBuckets(Unk_937Heap* heap)
{
    if (heap->m_buckets) {
        sub_0c81070(heap->m_buckets);
        heap->m_buckets = NULL;
    }
}

// @func 0x009166b0
void sub_09166b0(Unk_937Heap* heap)
{
    heap->vtable = vt_14e7ee0 + 2;
    FreeBuckets(heap);
    sub_0e24d90(heap);
}

// @func 0x009166f0
void sub_09166f0(Unk_937Heap* heap)
{
    FreeBuckets(heap);
}

// @func 0x00916720
void sub_0916720(Unk_937Heap* heap)
{
    heap->vtable = vt_14e7ee0 + 2;
    FreeBuckets(heap);
    sub_0e24d90(heap);
}

// @func 0x00916760
bool sub_0916760(const Unk_937Heap* heap)
{
    for (unsigned i = 0; i < 512; ++i) {
        if (heap->m_buckets[i].m_pHead)
            return false;
    }
    return true;
}

static inline Unk_SmallocAllocator* Bucket(Unk_937Heap* heap, uint32_t size)
{
    uint32_t stride = (size + 15) & ~15u;
    return &heap->m_buckets[8192 / stride - 1];
}

// @func 0x00916790
void* sub_0916790(Unk_937Heap* heap, uint32_t size)
{
    Unk_SmallocAllocator* bucket = Bucket(heap, size);
    uint32_t stride = bucket->field_08;
    sub_09864e0(bucket);
    Unk_SmallocPool* pool = bucket->m_pHead;
    if (!pool || pool->field_08 == pool->field_10)
        pool = sub_09865f0(bucket, 0);
    uint32_t word = 0;
    uint64_t bits;
    do {
        bits = pool->field_38[word];
        if (bits)
            break;
        ++word;
    } while (word < pool->field_0c);
    uint32_t index = 64 * word + (bits ? __builtin_clzll(bits) : 64);
    uint64_t& used = pool->field_38[index >> 6];
    used &= ~(0x8000000000000000ull >> (index & 63));
    uint8_t* p = pool->field_18 + index * stride;
    // The aligned case does the same iteration but has no prefetch (the
    // original has the test unswitched into two loops).
    for (uint32_t off = 0; off < pool->field_14; off += 128) {
        if (stride & 127)
            __builtin_prefetch(p + off);
    }
    ++pool->field_08;
    return p;
}

inline void sub_09168c0(Unk_SmallocAllocator*, void*, uint32_t);

// @func 0x00916890
void sub_0916890(Unk_937Heap* heap, void* p, uint32_t size)
{
    sub_09168c0(Bucket(heap, size), p, 0);
}

// @func 0x009168c0
// Defined in smalloc.h (its assert strings): an inline function, so callers pass the unused third
// argument instead of dropping it.
inline void sub_09168c0(Unk_SmallocAllocator* bucket, void* p, uint32_t)
{
    uint32_t stride = bucket->field_08;
    uint32_t capacity = sub_09864e0(bucket);
    Unk_SmallocPool** link = &bucket->m_pHead;
    while (*link) {
        Unk_SmallocPool* pool = *link;
        // The pointer difference is truncated to 32 bits.
        uint32_t offset = uint32_t(static_cast<uint8_t*>(p) - pool->field_18);
        uint32_t index = offset / stride;
        if (index < capacity) {
            RECON_ASSERT(index * stride == offset, "elemNum * elemBytes == blockOffset", SMALL_HEADER, "Free", 0x144);
            uint64_t& word = pool->field_38[index >> 6];
            uint64_t bit = 0x8000000000000000ull >> (index & 63);
            RECON_ASSERT(!(word & bit), "IsUsed(elemNum)", SMALL_HEADER, "Free", 0x145);
            word |= bit;
            if (--pool->field_08 == 0) {
                *link = pool->m_pNext;
                sub_09864f0(bucket, pool);
            }
            return;
        }
        link = &pool->m_pNext;
    }
    RECON_ASSERTF(false, "false", SMALL_HEADER, "Free", 0x180,
                  "SmallMemoryBucket: Attempt to free an element (0x%p) that is not a member of this allocator!", p);
}

static inline void* AllocateInner(Unk_937Heap* heap, uint32_t size)
{
    return size <= 8192 ? sub_0916790(heap, size) : SystemMalloc(size, 16);
}

static inline void FreeInner(Unk_937Heap* heap, void* p, uint32_t size)
{
    if (size <= 8192)
        sub_09168c0(Bucket(heap, size), p, 0);
    else
        HavokSystemFree(p);
}

// @func 0x00916a60
void* sub_0916a60(Unk_937Heap* heap, uint32_t size)
{
    return AllocateInner(heap, size);
}

// @func 0x00916b30
void sub_0916b30(Unk_937Heap* heap, void* p, uint32_t size)
{
    FreeInner(heap, p, size);
}

// @func 0x00916b70
void* sub_0916b70(Unk_937Heap* heap, uint32_t size)
{
    if (!size)
        return NULL;
    Unk_SpinLockAcquire(&heap->lock.m_word);
    void* p = AllocateInner(heap, size);
    Unk_SpinLockRelease(&heap->lock.m_word);
    return p;
}

// @func 0x00916cc0
void sub_0916cc0(Unk_937Heap* heap, void* p, uint32_t size)
{
    if (p) {
        Unk_SpinLockAcquire(&heap->lock.m_word);
        FreeInner(heap, p, size);
        Unk_SpinLockRelease(&heap->lock.m_word);
    }
}

// @func 0x00916d90
void sub_0916d90(Unk_937Heap* heap, void** out, int32_t count, uint32_t size)
{
    Unk_SpinLockAcquire(&heap->lock.m_word);
    for (int32_t i = 0; i < count; ++i)
        out[i] = AllocateInner(heap, size);
    Unk_SpinLockRelease(&heap->lock.m_word);
}

// @func 0x00916f20
void sub_0916f20(Unk_937Heap* heap, void** blocks, int32_t count, uint32_t size)
{
    if (!blocks || !count)
        return;
    Unk_SpinLockAcquire(&heap->lock.m_word);
    for (int32_t i = 0; i < count; ++i) {
        if (blocks[i])
            FreeInner(heap, blocks[i], size);
    }
    Unk_SpinLockRelease(&heap->lock.m_word);
}

// @func 0x00917020
void* sub_0917020(void*, int32_t size)
{
    return Heap()->BlockAlloc(size);
}

// @func 0x00917040
void sub_0917040(void*, void* p, int32_t size)
{
    Heap()->BlockFree(p, size);
}

// @func 0x00917060
void sub_0917060(Unk_937Adapter* self, const Unk_AllocContext* ctx)
{
    self->vtable = vt_14e7f50 + 2;
    self->context = ctx->field_00;
}

static inline void* AdapterAlloc(Unk_937Adapter* self, int32_t size)
{
    // Q14: the clamped size is computed before the context copy (register order).
    uint64_t bytes = size < 0 ? uint64_t(-1) : uint64_t(size);
    Unk_AllocContext ctx = {self->context};
    void* p = sub_0c813a0(bytes, &ctx, 16);
    RECON_ASSERT(p, "false", ALLOC_HEADER, "blockAllocInner", 0x1ab);
    return p;
}

// @func 0x00917080
void* sub_0917080(Unk_937Adapter* self, int32_t size)
{
    return AdapterAlloc(self, size);
}

// @func 0x00917100
void sub_0917100(Unk_937Adapter* self, void* p, int32_t)
{
    if (p)
        BaseAllocator(self->context)->vf_58(p, "", 0, "");
}

// Allocator slots +0x48 and +0x58 are empty for this adapter.
// @func 0x00917140
void sub_0917140(void*) {}

// @func 0x00917150
void sub_0917150(void*) {}

// @func 0x00917160
void sub_0917160(Unk_937Adapter* self)
{
    self->vtable = vt_14e7fc0 + 2;
    self->context = 0;
    self->field_0c = 0;
}

// @func 0x00917180
void* sub_0917180(void*, uint32_t size)
{
    return BaseAllocator(5)->vf_48(size, 16, "", 0, "");
}

// @func 0x009171d0
void* sub_09171d0(void*, const void* src, int32_t size, const uint32_t* newSize)
{
    Unk_Allocator_14f44d8* allocator = BaseAllocator(5);
    void* p = allocator->vf_48(*newSize, 16, "", 0, "");
    if (src)
        memcpy(p, src, size);
    return p;
}

// @func 0x00917240
void sub_0917240(void*, void* p, int32_t)
{
    if (p)
        BaseAllocator(5)->vf_58(p, "", 0, "");
}

// @func 0x00917280
void sub_0917280(void*) {}

// @func 0x00917290
void sub_0917290(void*) {}

// @func 0x009172a0
void sub_09172a0(Unk_937Adapter* self, const Unk_AllocContext* ctx)
{
    self->context = ctx->field_00;
    self->vtable = vt_14e8030 + 2;
    __sync_lock_test_and_set(&self->lock.m_word, int64_t(0));
    self->lock.field_10 = 0;
    __sync_lock_test_and_set(&self->lock.m_word, int64_t(0));
}

// @func 0x009172d0
void sub_09172d0(Unk_937Adapter* self) { sub_0e24d90(self); }

// @func 0x009172e0
void sub_09172e0(Unk_937Adapter* self) { sub_0e24d90(self); }

// @func 0x009172f0
void* sub_09172f0(Unk_937Adapter* self, int32_t size)
{
    Unk_SpinLockAcquire(&self->lock.m_word);
    void* p = AdapterAlloc(self, size);
    Unk_SpinLockRelease(&self->lock.m_word);
    return p;
}

// @func 0x009173d0
void sub_09173d0(Unk_937Adapter* self, void* p, int32_t)
{
    if (!p)
        return;
    Unk_SpinLockAcquire(&self->lock.m_word);
    BaseAllocator(self->context)->vf_58(p, "", 0, "");
    Unk_SpinLockRelease(&self->lock.m_word);
}

// @func 0x00917470
void sub_0917470(Unk_937Adapter* self, void** out, int32_t count, int32_t size)
{
    Unk_SpinLockAcquire(&self->lock.m_word);
    for (int32_t i = 0; i < count; ++i)
        out[i] = AdapterAlloc(self, size);
    Unk_SpinLockRelease(&self->lock.m_word);
}

// @func 0x00917570
void sub_0917570(Unk_937Adapter* self, void** blocks, int32_t count, int32_t)
{
    Unk_SpinLockAcquire(&self->lock.m_word);
    for (int32_t i = 0; i < count; ++i) {
        void* p = blocks[i];
        BaseAllocator(self->context)->vf_58(p, "", 0, "");
    }
    Unk_SpinLockRelease(&self->lock.m_word);
}

// @func 0x00917640
void sub_0917640()
{
    if (sub_08e4250())
        sub_08e4210();
}

// @func 0x00917660
void sub_0917660()
{
    if (sub_08e4250())
        sub_08e4210();
}

// @func 0x00917680
void sub_0917680(int32_t) {}

// @func 0x00917690
void sub_0917690() {}

// @func 0x009176a0
int32_t HavokGetTopAllocationSource()
{
    int32_t& index = HavokField<int32_t>(0xa4);
    if (index < 0)
        return 7;
    // The bound is unsigned (jb after the sign test), as an unsigned constant would make it.
    RECON_ASSERT(index < 4u, "mem.m_iAllocSource < HavokMem::kMaxAllocSourceStack",
                 MEM_FILE, "HavokGetTopAllocationSource", 0x6e8);
    return HavokField<int32_t>(0xa8 + ptrdiff_t(index) * 4);
}

// @func 0x00917710
const char* sub_0917710(int32_t index)
{
    return index <= 7 ? g_14e80a0[uint32_t(index)] : "???";
}

// @func 0x00917730
void sub_0917730() {}

// @func 0x00917740
void sub_0917740() {}

// @func 0x00917750
Unk_Allocator* sub_0917750(uint16_t flags)
{
    if (flags & 3)
        return Allocator(0xb);
    return Allocator(0xc);
}

// @func 0x00917790
bool sub_0917790()
{
    return HavokField<void*>(0x3c0) != NULL;
}

// @func 0x009177b0
uint32_t sub_09177b0()
{
    uint32_t bytes = Allocated(Allocator(Context()));
    if (HavokField<uint32_t>(0x44) == 0x1f)
        bytes += Allocated(Allocator(0x1f));
    return bytes;
}

// @func 0x00917800
bool sub_0917800()
{
    return HavokField<bool>(0x3e5);
}

// Game allocator adapters, virtual slots 0, 1, 9, 10 and 11.
// UNRESOLVED: unused arguments in empty slots and identity functions.
// @func 0x00917810
void sub_0917810(Unk_937Adapter* self) { sub_0e24d90(self); }

// @func 0x00917820
void sub_0917820(Unk_937Adapter* self) { sub_0e24d90(self); }

// @func 0x00917830
int32_t sub_0917830(void*, const void*, int32_t size) { return size; }

// @func 0x00917840
void sub_0917840(Unk_937Adapter* self) { sub_0e24d90(self); }

// @func 0x00917850
void sub_0917850(Unk_937Adapter* self) { sub_0e24d90(self); }

// @func 0x00917860
int32_t sub_0917860(void*, const void*, int32_t size) { return size; }

static inline void DestroySystem(void* self)
{
    Field<void**>(self, 0) = vt_14f9610 + 2;
    sub_0e25830(&Field<uint8_t>(self, 0x90));
    sub_0e24d90(&Field<uint8_t>(self, 0x10));
    sub_0e26140(self);
}

// @func 0x00917870
void sub_0917870(void* self) { DestroySystem(self); }

// @func 0x009178b0
void sub_09178b0(void* self) { DestroySystem(self); }

// Constant and empty slots at 0x14e8158..0x14e81b0, also held by the library
// vtables at 0x14f95c8../0x14f9688.. (no direct callers). They are
// emitted in this TU, so they are kept here with an unused receiver.
// UNRESOLVED: slot roles and any further (unused) arguments.
// @func 0x009178f0
uint32_t sub_09178f0(void*) { return 1; }

// @func 0x00917900
void sub_0917900(void*) {}

// @func 0x00917910
uint32_t sub_0917910(void*) { return 0; }

// @func 0x00917920
uint32_t sub_0917920(void*) { return 1; }

// @func 0x00917930
void sub_0917930(void*) {}

// @func 0x00917940
void sub_0917940(void*) {}

// @func 0x00917950
void sub_0917950(void*) {}

// @func 0x00917960
uint32_t sub_0917960(void*) { return 1; }

// @func 0x00917970
uint32_t sub_0917970(void*) { return 1; }

// @func 0x00917980
void sub_0917980(Unk_937Heap*) {}

// @func 0x00917990
int32_t sub_0917990(Unk_937Heap*, const void*, int32_t size) { return size; }

// @func 0x009179a0
void sub_09179a0(Unk_937Heap*) {}

// @func 0x009179b0
void sub_09179b0(void* self) { sub_0e24d90(self); }

// @func 0x009179c0
void sub_09179c0(void* self) { sub_0e24d90(self); }

// @func 0x009179d0
void sub_09179d0(void*) {}

// @func 0x009179e0
int32_t sub_09179e0(void*, const void*, int32_t size) { return size; }

// Empty slot at 0x14e8220, also held by five library vtables (0x14f92f8..).
// @func 0x009179f0
void sub_09179f0(void*) {}

// @func 0x00917a00
void sub_0917a00(const char* message, void*)
{
    sub_0c84c70(0x14, "\x1b[0;34;47m");
    sub_0c84c70(0x16, message);
    const char* owner = HavokField<const char*>(0xac0);
    if (owner)
        sub_0c84c70(0x16, "Rigid Body Owner: %s\n", owner);
    sub_0c84c70(0x16, "\x1b[0;30;47m");
}

// Job-name records of the four thread jobs (.bss 0x16ce968..0x16ce9c8); only
// sub_0917a70 references them (lea_bss xrefs).
static Unk_JobNameRecord g_16ce968, g_16ce980, g_16ce998, g_16ce9b0;

// @func 0x00917a70
void sub_0917a70()
{
    sub_0002570(&g_16ce968, "HavokInitMainThread", HavokInitMainThread);
    sub_0002570(&g_16ce980, "HavokInitWorkerThread", HavokInitWorkerThread);
    sub_0002570(&g_16ce998, "HavokDoneMainThread", HavokDoneMainThread);
    sub_0002570(&g_16ce9b0, "HavokDoneWorkerThread", HavokDoneWorkerThread);
}
