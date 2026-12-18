// Reconstruction of TU 1509 (0xc7cb40..0xc7e9c9, 66 functions).
// Original path (string in the image, used as __FILE__ by the asserts below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory.cpp
//
// Contents: the memory map (g_pMemoryMap), the allocator table indexed by
// allocator context (g_1ae6150), the per-thread allocator stack (AllocStack,
// pooled in g_1b5e380), the global allocate / free front ends, the allocator
// base class (vtable vt_14f44d8, view in allocator-pool.h) and the file's
// static initialiser.
//
// Namespace / class qualification of the free functions is UNRESOLVED: the
// assert macro stores the unqualified function name only.
//
// The first eight functions (SetMemoryMap ... MakeThreadSafe) were written by
// the startup pilot (recon-a); the rest by recon-e.

#include <x86intrin.h>

#include "unk/corelib-memory.h"
#include "allocator-pool.h"

Unk_MemoryMapEntry *g_pMemoryMap;   // .bss 0x1ae6138, assigned by SetMemoryMap

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory.cpp";

extern "C" int __cxa_atexit(void (*fn)(void *), void *arg, void *dso);
extern uint8_t g_1520448;                    // __dso_handle (INFERRED: third __cxa_atexit argument)

// The allocator table / stack store the C view Unk_Allocator (startup.h); the
// virtual calls go through the class view of allocator-pool.h.
static inline Unk_Allocator_14f44d8 *AsBase(Unk_Allocator *a)
{
    return reinterpret_cast<Unk_Allocator_14f44d8 *>(a);
}

// Context -> table slot resolution, inlined into every user (see sub_0c7d170).
// Q14: the id tests (distinct constants, no side effects) are written 0x44 first because
// clang emits them in reverse (cmp 0x45 first) [V]; the same in the inline copies below.
static inline Unk_Allocator **ResolveAllocatorSlot(const Unk_AllocContext *context)
{
    uint64_t id = context->field_00;
    if ((uint32_t)id == 0x44) {
        Unk_c6acc0_out info;
        bool ok = sub_0c6acc0(&info);
        return (info.field_38 < 0 && ok) ? &g_1ae6150[0x34] : &g_1ae6150[0x0b];
    }
    if (id == 0x45) {
        Unk_c6acc0_out info;
        bool ok = sub_0c6acc0(&info);
        return (info.field_38 < 0 && ok) ? &g_1ae6150[0x32] : &g_1ae6150[0x31];
    }
    return &g_1ae6150[id];
}

// Entry lookup in g_pMemoryMap, inlined into several functions below.
static inline Unk_MemoryMapEntry *FindMemoryMapEntry(uint32_t id)
{
    Unk_MemoryMapEntry *entry = g_pMemoryMap;
    if (!entry)
        return NULL;
    for (; entry->field_00 != 0; ++entry) {
        if (entry->field_00 == id)
            return entry;
    }
    return NULL;
}

// Top-of-stack allocator, or table slot 0 when the stack is missing / empty
// (body of sub_0c7d340, also inlined into sub_0c7d290).
static inline Unk_Allocator *CurrentAllocator(void)
{
    Unk_AllocStack *stack = sub_0c89e90();
    if (stack && stack->m_allocatorStackSize != 0)
        return stack->field_000[stack->m_allocatorStackSize - 1].field_00;
    return g_1ae6150[0];
}

// INFERRED: vf_70 = "address inside this allocator", vf_68 = "valid block"
// (pool allocator overrides call bigmalloc IsValidPtr / range test).
static inline bool OwnsPointer(Unk_Allocator *a, void *p)
{
    return a && AsBase(a)->vf_70(p) && AsBase(a)->vf_68(p);
}

// @func 0x00c7cb40
// Registered with __cxa_atexit for g_1b5e380 by the static initialiser:
// destructor of the AllocStack pool.  Walks the set "in use" bits in index
// order (blsi + lzcnt per 64-bit word, indices < 0x100) without doing anything
// per element (INFERRED: trivially destroyed elements), then clears the bits.
// clang 23 may drop the empty walk; behaviour is identical.
void sub_0c7cb40(Unk_1b5e380 *pool)
{
    for (uint32_t i = 0; i < 0x100; ++i) {
        if (pool->field_20[i >> 6] & ((uint64_t)1 << (i & 63))) {
            // element i would be destroyed here (no code)
        }
    }
    pool->field_20[0] = 0;
    pool->field_20[1] = 0;
    pool->field_20[2] = 0;
    pool->field_20[3] = 0;
}

// @func 0x00c7cc00
// Creates the five thread-local slots used by this file (alloc stack, free
// context, source file / function / line), in that order.
void sub_0c7cc00(void)
{
    sub_0c89e40();
    sub_0c89ee0();
    sub_0c89f80();
    sub_0c8a020();
    sub_0c8a0c0();
}

// @func 0x00c7cc20
// Destroys the same slots in reverse order.
void sub_0c7cc20(void)
{
    sub_0c8a0f0();
    sub_0c8a050();
    sub_0c89fb0();
    sub_0c89f10();
    sub_0c89e70();
}

// @func 0x00c7cc40
// Returns the flag byte g_1ae6141 (written by sub_0c7ff10, memory-ps4.cpp).
bool sub_0c7cc40(void)
{
    return g_1ae6141;
}

// @func 0x00c7cc50
// Returns the address of g_1aaa028 (object used by memory-ps4.cpp).
Unk_1aaa028 *sub_0c7cc50(void)
{
    return &g_1aaa028;
}

// @func 0x00c7cc60
// Name evidence: assert function-name string 'SetMemoryMap'; the global name
// 'g_pMemoryMap' is from the assert text.
void SetMemoryMap(Unk_MemoryMapEntry *map)
{
    if (!(g_pMemoryMap == 0)) {
        RECON_ASSERT_FAIL("g_pMemoryMap == 0", kThisFile, "SetMemoryMap", "", 0x65);
    }
    g_pMemoryMap = map;
}

// @func 0x00c7ccc0
// Name evidence: assert function-name string 'ModifyMemoryMap'; 'newSizeForId'
// and 'modifiedCount' are from the assert texts.  Sets the size of every map
// entry with the given id (there may be several) and asserts that at least
// one was changed.
void ModifyMemoryMap(uint32_t id, uint64_t newSizeForId)
{
    RECON_ASSERTF((newSizeForId >> 33) == 0, "newSizeForId < 8ULL * (1024 * 1024 * 1024)",
                  kThisFile, "ModifyMemoryMap", 0x6d,
                  "Attempting to set size for allocation ID %d to either huge or negative! 0x%016X (%d)",
                  id, newSizeForId, newSizeForId);

    uint32_t modifiedCount = 0;
    Unk_MemoryMapEntry *entry = g_pMemoryMap;
    if (entry) {
        for (; entry->field_00 != 0; ++entry) {
            if (entry->field_00 == id) {
                ++modifiedCount;
                entry->field_08 = newSizeForId;
            }
        }
    }
    RECON_ASSERT(modifiedCount != 0, "modifiedCount != 0", kThisFile, "ModifyMemoryMap", 0x7d);
}

// @func 0x00c7cdc0
// Name evidence: assert function-name string 'ReallocMemoryMap' (0 callers;
// nothing reaches it in this build).  Moves 'size' bytes from all entries with
// id 'fromId' to all entries with id 'toId', split evenly over the entries of
// each id.  The parameter names are INFERRED.
// The assert has a NULL expression text (message-only assert macro).
// The per-entry underflow check is a bare 'int 0x41' with no handler call.
void ReallocMemoryMap(uint32_t toId, uint32_t fromId, uint64_t size)
{
    Unk_MemoryMapEntry *entry = g_pMemoryMap;
    if (!entry)
        return;

    uint32_t numTo = 0, numFrom = 0;
    for (Unk_MemoryMapEntry *e = entry; e->field_00 != 0; ++e) {
        numFrom += (e->field_00 == fromId);
        numTo += (e->field_00 == toId);
    }
    if (numTo == 0 || numFrom == 0)
        return;

    uint64_t perFrom = size / numFrom;
    uint64_t perTo   = size / numTo;
    // 32-bit products (imul r32) in the original.
    if (numFrom * (uint32_t)perFrom != numTo * (uint32_t)perTo) {
        RECON_ASSERTF(false, NULL, kThisFile, "ReallocMemoryMap", 0xa3,
                      "Attempting to move an uneven amount of memory!");
        entry = g_pMemoryMap;                        // reloaded after the trap
        if (!entry)
            return;
    }

    for (; entry->field_00 != 0; ++entry) {
        if (entry->field_00 == fromId) {
            if (entry->field_08 < perFrom)
                RECON_TRAP();
            entry->field_08 -= perFrom;
        }
        if (entry->field_00 == toId)
            entry->field_08 += perTo;
    }
}

// @func 0x00c7cf10
// Returns the g_pMemoryMap entry with the given id, or NULL.
Unk_MemoryMapEntry *sub_0c7cf10(uint32_t id)
{
    return FindMemoryMapEntry(id);
}

// @func 0x00c7cf50
// Allocates the memory-map entry 'id': records the source location in the
// thread-local slots (inlined sub_0c7cfe0), then allocates entry size bytes
// with the entry's alignment from the entry's allocator context (by-value
// copy).  Returns NULL when there is no such entry.  11 callers.
void *sub_0c7cf50(uint32_t id, const char *file, uint32_t line, const char *func)
{
    Unk_MemoryMapEntry *entry = FindMemoryMapEntry(id);
    if (!entry)
        return NULL;
    sub_0c89ff0(file);
    sub_0c8a090(line);
    sub_0c8a130(func);
    const uint32_t context = entry->field_04;
    const uint64_t size = entry->field_08;
    Unk_AllocContext ctx;
    ctx.field_00 = context;
    return sub_0c813a0(size, &ctx, (uint32_t)entry->field_10);
}

// @func 0x00c7cfe0
// Records an allocation source location in three thread-local slots
// (INFERRED: file / line / function; 201 callers).
void sub_0c7cfe0(const char *file, uint32_t line, const char *func)
{
    sub_0c89ff0(file);
    sub_0c8a090(line);
    sub_0c8a130(func);
}

// @func 0x00c7d010
// Returns the size (field_08) of the g_pMemoryMap entry whose id (field_00)
// equals 'id', or 0 when there is no map / no such entry (54 callers).
// The table ends at the first entry whose id is 0.  Original name UNRESOLVED.
uint64_t sub_0c7d010(uint32_t id)
{
    Unk_MemoryMapEntry *entry = g_pMemoryMap;
    if (!entry)
        return 0;

    uint32_t cur = entry->field_00;
    while (cur != 0) {
        if (cur == id) {
            // The original re-tests the entry pointer for null here (always
            // non-null); INFERRED: residue of an inlined 'find entry' helper.
            if (!entry)
                return 0;
            return entry->field_08;
        }
        ++entry;
        cur = entry->field_00;
    }
    return 0;
}

// @func 0x00c7d050
// Alignment (low dword of field_10) of the map entry 'id'; 1 when there is no
// map or no such entry.
uint32_t sub_0c7d050(uint32_t id)
{
    Unk_MemoryMapEntry *entry = FindMemoryMapEntry(id);
    if (!entry)
        return 1;
    return (uint32_t)entry->field_10;
}

// @func 0x00c7d090
// Allocator context (field_04) of the map entry 'id', or context 0.  Returned
// through a hidden result pointer: the context class is not trivially
// copyable in the original (INFERRED from this sret and from the by-value
// copies at every call that passes one).
Unk_AllocContext *sub_0c7d090(Unk_AllocContext *ret, uint32_t id)
{
    Unk_MemoryMapEntry *entry = FindMemoryMapEntry(id);
    ret->field_00 = entry ? entry->field_04 : 0;
    return ret;
}

// @func 0x00c7d0e0
// Calls virtual slot +0x38 of the allocator of 'context' with (flag, 0) when
// there is one.  Meaning UNRESOLVED (the pool allocator's slot is a bare ret).
void sub_0c7d0e0(const Unk_AllocContext *context, bool flag)
{
    Unk_Allocator *allocator = *ResolveAllocatorSlot(context);
    if (allocator)
        AsBase(allocator)->vf_38(flag, 0);
}

// @func 0x00c7d170
// Maps an allocator context to its allocator object (82 callers).  Contexts
// 0x44 and 0x45 are virtual: they resolve to one of two table slots depending
// on sub_0c6acc0 (job-system.cpp) and the sign of byte +0x38 of the block it
// fills.  Original name UNRESOLVED.
Unk_Allocator *sub_0c7d170(const Unk_AllocContext *context)
{
    uint64_t        id = context->field_00;
    Unk_Allocator **slot;

    if ((uint32_t)id == 0x44) {
        Unk_c6acc0_out info;                         // [rsp+0x00]
        bool ok = sub_0c6acc0(&info);
        slot = (info.field_38 < 0 && ok) ? &g_1ae6150[0x34] : &g_1ae6150[0x0b];
    } else if (id == 0x45) {
        Unk_c6acc0_out info;                         // [rsp+0x00]
        bool ok = sub_0c6acc0(&info);
        slot = (info.field_38 < 0 && ok) ? &g_1ae6150[0x32] : &g_1ae6150[0x31];
    } else {
        slot = &g_1ae6150[id];                       // table address read from relro slot 0x1512c28
    }
    return *slot;
}

// @func 0x00c7d1f0
void sub_0c7d1f0(void *p)
{
    g_1aaa048 = p;
}

// @func 0x00c7d200
void sub_0c7d200(void *p)
{
    g_1aaa050 = p;
}

// @func 0x00c7d210
void *sub_0c7d210(void)
{
    return g_1aaa048;
}

// @func 0x00c7d220
void *sub_0c7d220(void)
{
    return g_1aaa050;
}

// @func 0x00c7d230
// Accessors for five of the seven 0x8018-byte memory-area objects built by the
// static initialiser (and for the linearizer object below).
Unk_MemoryArea_8018 *sub_0c7d230(void)
{
    return &g_1aaa058;
}

// @func 0x00c7d240
Unk_MemoryArea_8018 *sub_0c7d240(void)
{
    return &g_1ab2070;
}

// @func 0x00c7d250
Unk_MemoryArea_8018 *sub_0c7d250(void)
{
    return &g_1aba088;
}

// @func 0x00c7d260
Unk_MemoryArea_8018 *sub_0c7d260(void)
{
    return &g_1ac20a0;
}

// @func 0x00c7d270
Unk_MemoryArea_8018 *sub_0c7d270(void)
{
    return &g_1aca0b8;
}

// @func 0x00c7d280
Unk_MemoryLinearizer *sub_0c7d280(void)
{
    return &g_1ae2100;
}

// @func 0x00c7d290
// Global allocate (target of the operator new thunks; 51 direct callers):
// allocates from the allocator on top of the calling thread's allocator stack.
// A size of 0 is turned into 1.  Returns NULL when the thread has no stack or
// the stack is empty.  The size is a 32-bit value ('test edi, edi').
void *sub_0c7d290(uint32_t size, uint32_t align, const char *file, uint32_t line,
                  const char *func)
{
    uint32_t n = size ? size : 1;
    Unk_AllocStack *stack = sub_0c89e90();
    if (!stack || stack->m_allocatorStackSize == 0)
        return NULL;
    return AsBase(CurrentAllocator())->vf_48(n, align, file, (int)line, func);
}

// @func 0x00c7d330
// Returns the calling thread's allocator stack (tail call).
Unk_AllocStack *sub_0c7d330(void)
{
    return sub_0c89e90();
}

// @func 0x00c7d340
// Current allocator: top of the thread's stack, else table slot 0.
Unk_Allocator *sub_0c7d340(void)
{
    return CurrentAllocator();
}

// @func 0x00c7d370
// Global free (target of the operator delete thunks).  A thread-local "free
// context" (read and reset to 0 here) selects the allocator directly;
// otherwise the owner is searched on the thread's allocator stack (top down)
// and then in the whole allocator table (slot 0x42 down to 0).  Unknown
// pointers are reported on message channel 6.
void sub_0c7d370(void *p, const char *file, uint32_t line, const char *func)
{
    if (!p)
        return;

    Unk_AllocContext ctx;
    ctx.field_00 = sub_0c89f30();
    sub_0c89f50(0);
    if (ctx.field_00 != 0) {
        sub_0c7d4f0(p, &ctx, file, line, func);
        return;
    }

    Unk_Allocator *owner = NULL;
    Unk_AllocStack *stack = sub_0c89e90();
    if (stack && stack->m_allocatorStackSize != 0) {
        for (int32_t i = (int32_t)stack->m_allocatorStackSize - 1; i >= 0; --i) {
            Unk_Allocator *a = stack->field_000[i].field_00;
            if (OwnsPointer(a, p)) {
                owner = a;
                break;
            }
        }
    }
    if (!owner) {
        for (int64_t i = 0x43; i > 0; --i) {
            Unk_Allocator *a = g_1ae6150[i - 1];
            if (OwnsPointer(a, p)) {
                owner = a;
                break;
            }
        }
    }
    if (owner) {
        AsBase(owner)->vf_58(p, file, (int)line, func);
        return;
    }
    sub_0c84610(6);
    sub_0c84a70("Trying to delete an invalid pointer %p from %s, line %d.\n", p, file, line);
}

// @func 0x00c7d4f0
// Free through an explicit allocator context: ignored when p is NULL, when
// the context has no allocator or when the pointer is outside it; a pointer
// inside but not valid is reported (channel 6) with the allocator name and
// the shortened source path.
void sub_0c7d4f0(void *p, const Unk_AllocContext *context, const char *file, uint32_t line,
                 const char *func)
{
    if (!p)
        return;
    Unk_Allocator *allocator = *ResolveAllocatorSlot(context);
    if (!allocator)
        return;
    Unk_Allocator_14f44d8 *a = AsBase(allocator);
    if (!a->vf_70(p))
        return;
    if (a->vf_68(p)) {
        a->vf_58(p, file, (int)line, func);
        return;
    }
    sub_0c84610(6);
    const char *name = a->sub_0c7d630();             // inlined
    sub_0c84a70("Trying to delete an invalid pointer %010llX from %s allocator; %s, line %d.\n",
                p, name, sub_0c86bc0(file), line);
}

// @func 0x00c7d630
// Allocator name: field_48 (constructor argument), else the tracker's slot
// +0x70, else "Unnamed".
const char *Unk_Allocator_14f44d8::sub_0c7d630()
{
    if (field_48)
        return field_48;
    if (field_38)
        return field_38->vf_70();
    return "Unnamed";
}

// @func 0x00c7d650
// Name evidence: assert function-name string 'RegisterAllocator'; 'context',
// 'GetValue', 'kMaxAllocators' (0x43) and 'kAllocCustom' (0x2a) are from the
// assert texts.  Passing a null allocator clears the slot (see sub_0010730).
void RegisterAllocator(const Unk_AllocContext *context, Unk_Allocator *allocator)
{
    uint32_t value = context->field_00;
    if (!(value < 0x43)) {
        RECON_ASSERT_FAIL("context.GetValue() < kMaxAllocators", kThisFile, "RegisterAllocator", "", 0x1c2);
        value = context->field_00;                   // reloaded after the trap
    }
    if (!(value != 0x2a)) {
        RECON_ASSERT_FAIL("context != kAllocCustom", kThisFile, "RegisterAllocator", "", 0x1c4);
        value = context->field_00;                   // reloaded after the trap
    }
    g_1ae6150[value] = allocator;
}

// @func 0x00c7d6f0
// Name evidence: assert function-name string 'AllocateAllocStack' with
// expression 'pAllocStack' (line 0x1cd); also inlined into
// InitializeThreadAllocStack.
Unk_AllocStack *AllocateAllocStack(void)
{
    Unk_AllocStack *pAllocStack = sub_0c7d750(&g_1b5e380);
    RECON_ASSERT(pAllocStack, "pAllocStack", kThisFile, "AllocateAllocStack", 0x1cd);
    return pAllocStack;
}

// @func 0x00c7d750
// Allocates one AllocStack from the pool under its spin lock: first clear
// "in use" bit (andn x,x+1 + lzcnt per word), marks it, constructs the element
// (every entry's context and the depth set to 0).  NULL when all 256 bits are
// set or the index is not below the element count (+0x48).
Unk_AllocStack *sub_0c7d750(Unk_1b5e380 *pool)
{
    Unk_SpinLockAcquire(&pool->field_00);

    Unk_AllocStack *result = NULL;
    uint64_t index = 0;
    int word = 0;
    for (; word < 4; ++word) {
        uint64_t bits = pool->field_20[word];
        uint64_t freeBit = ~bits & (bits + 1);
        if (freeBit) {
            index = (uint64_t)word * 64 + (63 - __builtin_clzll(freeBit));
            break;
        }
    }
    if (word < 4) {
        if (index < pool->field_48)
            pool->field_20[index >> 6] |= (uint64_t)1 << (index & 63);
        if (index < pool->field_48) {
            Unk_AllocStack *stack = &pool->field_40[index];
            for (int i = 0; i < 0x2e; ++i)
                stack->field_000[i].field_20 = 0;
            stack->m_allocatorStackSize = 0;
            result = stack;
        }
    }

    Unk_SpinLockRelease(&pool->field_00);
    return result;
}

// @func 0x00c7da50
// Name evidence: assert function-name string 'FreeAllocStack', expression
// 'pAllocStack' (line 0x1d4).  Returns the element to the pool: clears its
// bit (index = pointer difference / 0x780) under the spin lock.
void FreeAllocStack(Unk_AllocStack *pAllocStack)
{
    RECON_ASSERT(pAllocStack, "pAllocStack", kThisFile, "FreeAllocStack", 0x1d4);
    Unk_1b5e380 *pool = &g_1b5e380;
    Unk_AllocStack *base = pool->field_40;
    Unk_SpinLockAcquire(&pool->field_00);
    uint64_t index = (uint64_t)(pAllocStack - base);
    pool->field_20[index >> 6] &= ~((uint64_t)1 << (index & 63));
    Unk_SpinLockRelease(&pool->field_00);
}

// @func 0x00c7db30
// Copies the depth and the used entries (0x24 bytes each: allocator, the two
// pointers, the int and the context) of one AllocStack into another.
// INFERRED: assignment operator of AllocStack (1 caller, sub_0c89380).
void sub_0c7db30(Unk_AllocStack *dst, const Unk_AllocStack *src)
{
    uint32_t n = src->m_allocatorStackSize;
    dst->m_allocatorStackSize = n;
    for (uint32_t i = 0; i < n; ++i) {
        dst->field_000[i].field_00 = src->field_000[i].field_00;
        dst->field_000[i].field_08 = src->field_000[i].field_08;
        dst->field_000[i].field_10 = src->field_000[i].field_10;
        dst->field_000[i].pad_14   = src->field_000[i].pad_14;
        dst->field_000[i].field_18 = src->field_000[i].field_18;
        dst->field_000[i].field_20 = src->field_000[i].field_20;
    }
}

// @func 0x00c7db60
// Sets the calling thread's allocator stack (tail call).
void sub_0c7db60(Unk_AllocStack *stack)
{
    sub_0c89eb0(stack);
}

// @func 0x00c7db70
// Name evidence: the first assert's function-name string is
// 'InitializeThreadAllocStack'.  The second assert carries the function name
// 'AllocateAllocStack' (line 0x1cd): INFERRED to be a small helper in the same
// file that was inlined here; it wraps sub_0c7d750(&g_1b5e380).
void InitializeThreadAllocStack(void)
{
    if (!(sub_0c89e90() == 0)) {
        RECON_ASSERT_FAIL("pAllocStack == 0", kThisFile, "InitializeThreadAllocStack", "", 0x1f4);
    }

    // --- inlined 'AllocateAllocStack' ---
    Unk_AllocStack *pAllocStack = sub_0c7d750(&g_1b5e380);
    if (!pAllocStack) {
        RECON_ASSERT_FAIL("pAllocStack", kThisFile, "AllocateAllocStack", "", 0x1cd);
    }
    // ------------------------------------

    sub_0c89eb0(pAllocStack);                        // tail call
}

// @func 0x00c7dc10
// Name evidence: assert function-name string 'FreeThreadAllocStack' (line
// 0x201); FreeAllocStack is inlined (its assert, line 0x1d4, follows).
// Returns the thread's stack to the pool and clears the thread-local slot.
void FreeThreadAllocStack(void)
{
    Unk_AllocStack *pAllocStack = sub_0c89e90();
    RECON_ASSERT(pAllocStack, "pAllocStack", kThisFile, "FreeThreadAllocStack", 0x201);

    // --- inlined FreeAllocStack ---
    RECON_ASSERT(pAllocStack, "pAllocStack", kThisFile, "FreeAllocStack", 0x1d4);
    Unk_1b5e380 *pool = &g_1b5e380;
    Unk_AllocStack *base = pool->field_40;
    Unk_SpinLockAcquire(&pool->field_00);
    uint64_t index = (uint64_t)(pAllocStack - base);
    pool->field_20[index >> 6] &= ~((uint64_t)1 << (index & 63));
    Unk_SpinLockRelease(&pool->field_00);
    // ------------------------------

    sub_0c89eb0(NULL);
}

// @func 0x00c7dd30 sym=_Z13PushAllocatorPK16Unk_AllocContextPKciS3_
// Name evidence: assert function-name string 'PushAllocator'; 'pAllocStack',
// 'm_allocatorStackSize' and 'AllocStack::kMaxAllocatorStackDepth' (0x2e) are
// from the assert texts.  348 callers.
// UNRESOLVED: meaning of a1/a2/a3 (stored at entry +0x08/+0x10/+0x18; the
// startup callers pass "", 0, "").  INFERRED: file / line / function of the
// push site.
void PushAllocator(const Unk_AllocContext *context, const char *a1, int a2, const char *a3)
{
    // Same context -> slot resolution as sub_0c7d170, inlined.
    uint64_t        id = context->field_00;
    Unk_Allocator **slot;

    if ((uint32_t)id == 0x44) {
        Unk_c6acc0_out info;                         // [rsp+0x40]
        bool ok = sub_0c6acc0(&info);
        slot = (info.field_38 < 0 && ok) ? &g_1ae6150[0x34] : &g_1ae6150[0x0b];
    } else if (id == 0x45) {
        Unk_c6acc0_out info;                         // [rsp+0x40]
        bool ok = sub_0c6acc0(&info);
        slot = (info.field_38 < 0 && ok) ? &g_1ae6150[0x32] : &g_1ae6150[0x31];
    } else {
        slot = &g_1ae6150[id];
    }
    Unk_Allocator *allocator = *slot;                // r14
    uint32_t       value     = context->field_00;    // r13d (read again)

    Unk_AllocStack *pAllocStack = sub_0c89e90();
    if (!pAllocStack) {
        RECON_ASSERT_FAIL("pAllocStack", kThisFile, "PushAllocator", "", 0x214);
    }

    uint32_t depth = pAllocStack->m_allocatorStackSize;
    if (!(depth < 0x2e)) {
        RECON_ASSERT_FAIL("pAllocStack->m_allocatorStackSize < AllocStack::kMaxAllocatorStackDepth",
                          kThisFile, "PushAllocator", "", 0x215);
        depth = pAllocStack->m_allocatorStackSize;   // reloaded after the trap
    }

    pAllocStack->m_allocatorStackSize = depth + 1;
    Unk_AllocStackEntry *entry = &pAllocStack->field_000[depth];
    entry->field_00 = allocator;
    entry->field_08 = a1;
    entry->field_10 = a2;
    entry->field_18 = a3;
    entry->field_20 = value;
}

// @func 0x00c7de90 sym=_Z13PushAllocatorP13Unk_AllocatorPKciS2_
// Name evidence: assert function-name string 'PushAllocator' (lines 0x22a /
// 0x22b): the overload that pushes an allocator object directly.  The entry's
// context is set to 1.  INFERRED: file / line / function of the push site.
void PushAllocator(Unk_Allocator *allocator, const char *file, int line, const char *func)
{
    Unk_AllocStack *pAllocStack = sub_0c89e90();
    RECON_ASSERT(pAllocStack, "pAllocStack", kThisFile, "PushAllocator", 0x22a);

    uint32_t depth = pAllocStack->m_allocatorStackSize;
    if (!(depth < 0x2e)) {
        RECON_ASSERT_FAIL("pAllocStack->m_allocatorStackSize < AllocStack::kMaxAllocatorStackDepth",
                          kThisFile, "PushAllocator", "", 0x22b);
        depth = pAllocStack->m_allocatorStackSize;   // reloaded after the trap
    }
    pAllocStack->m_allocatorStackSize = depth + 1;
    Unk_AllocStackEntry *entry = &pAllocStack->field_000[depth];
    entry->field_00 = allocator;
    entry->field_08 = file;
    entry->field_10 = line;
    entry->field_18 = func;
    entry->field_20 = 1;
}

// @func 0x00c7df70
// Asks the trackers (m_pTracker, slot +0x30) of the allocators that hold 'p'
// (slot +0x68) for a non-NULL answer: first the thread's allocator stack
// bottom up, then the allocator table 0..0x42.  NULL when the thread has no
// stack or nothing answers.  Meaning of the answer UNRESOLVED.
void *sub_0c7df70(void *p)
{
    Unk_AllocStack *stack = sub_0c89e90();
    if (!stack)
        return NULL;
    for (uint64_t i = 0; i < stack->m_allocatorStackSize; ++i) {
        Unk_Allocator_14f44d8 *a = AsBase(stack->field_000[i].field_00);
        if (a && a->vf_68(p) && a->field_38) {
            void *r = a->field_38->vf_30(p);
            if (r)
                return r;
        }
    }
    for (int64_t i = 0; i < 0x43; ++i) {
        Unk_Allocator_14f44d8 *a = AsBase(g_1ae6150[i]);
        if (a && a->vf_68(p) && a->field_38) {
            void *r = a->field_38->vf_30(p);
            if (r)
                return r;
        }
    }
    return NULL;
}

// @func 0x00c7e070
// Same search as sub_0c7df70 with tracker slot +0x38, which answers -1 for
// "not found".  Returns -1 when nothing answers, but 0 when the thread has no
// allocator stack.
int32_t sub_0c7e070(void *p)
{
    Unk_AllocStack *stack = sub_0c89e90();
    if (!stack)
        return 0;
    for (uint64_t i = 0; i < stack->m_allocatorStackSize; ++i) {
        Unk_Allocator_14f44d8 *a = AsBase(stack->field_000[i].field_00);
        if (a && a->vf_68(p) && a->field_38) {
            int32_t r = a->field_38->vf_38(p);
            if (r != -1)
                return r;
        }
    }
    for (int64_t i = 0; i < 0x43; ++i) {
        Unk_Allocator_14f44d8 *a = AsBase(g_1ae6150[i]);
        if (a && a->vf_68(p) && a->field_38) {
            int32_t r = a->field_38->vf_38(p);
            if (r != -1)
                return r;
        }
    }
    return -1;
}

// @func 0x00c7e170
// Name evidence: assert function-name string 'PopAllocator'.  402 callers.
// Returns the allocator pointer of the popped entry (loaded into rax before
// the entry is cleared and never used otherwise).
Unk_Allocator *PopAllocator(void)
{
    Unk_AllocStack *pAllocStack = sub_0c89e90();
    if (!pAllocStack) {
        RECON_ASSERT_FAIL("pAllocStack", kThisFile, "PopAllocator", "", 0x28f);
    }

    uint32_t depth = pAllocStack->m_allocatorStackSize;
    if (!(depth != 0)) {
        RECON_ASSERT_FAIL("pAllocStack->m_allocatorStackSize > 0", kThisFile, "PopAllocator", "", 0x290);
        depth = pAllocStack->m_allocatorStackSize;   // reloaded after the trap
    }

    Unk_AllocStackEntry *entry = &pAllocStack->field_000[depth - 1];
    Unk_Allocator *popped = entry->field_00;
    // Clears all 0x28 bytes of the entry (32-byte vector store + one qword).
    entry->field_00 = 0;
    entry->field_08 = 0;
    entry->field_10 = 0;
    entry->pad_14   = 0;
    entry->field_18 = 0;
    entry->field_20 = 0;
    entry->pad_24   = 0;
    --pAllocStack->m_allocatorStackSize;
    return popped;
}

// @func 0x00c7e230
// Name evidence: assert function-name string 'GetAllocatorStackDepth'
// (expression 'pAllocStack', line 0x2cf).
uint32_t GetAllocatorStackDepth(void)
{
    Unk_AllocStack *pAllocStack = sub_0c89e90();
    RECON_ASSERT(pAllocStack, "pAllocStack", kThisFile, "GetAllocatorStackDepth", 0x2cf);
    return pAllocStack->m_allocatorStackSize;
}

// @func 0x00c7e290
// Stores a context id in the thread-local "free context" slot read by the
// global free sub_0c7d370 (context passed by value: pointer to a copy).
void sub_0c7e290(const Unk_AllocContext *context)
{
    sub_0c89f50(context->field_00);
}

// @func 0x00c7e2a0
// Allocator base constructor (C1/C2), vtable vt_14f44d8.
Unk_Allocator_14f44d8::Unk_Allocator_14f44d8(const char *name)
{
    field_08 = 0;
    field_09 = 0;
    __atomic_store_n(&field_10, (U64)0, __ATOMIC_SEQ_CST);   // xchg: lock word init
    field_20 = 0;
    m_isThreadSafe = 0;
    field_38 = NULL;
    field_40 = 1;
    field_48 = name;
}

// @func 0x00c7e2e0 sym=_ZN21Unk_Allocator_14f44d8D2Ev
// @func 0x00c7e310 sym=_ZN21Unk_Allocator_14f44d8D0Ev
// Allocator base destructor (D1/D2, vtable slot +0x00; D0 at slot +0x08 is the compiler's deleting
// destructor: the body without the dead m_isThreadSafe store, then operator delete): same stores as the
// base slot +0x10 (sub_0c7e340), INFERRED to be that function inlined.
Unk_Allocator_14f44d8::~Unk_Allocator_14f44d8()
{
    field_38 = NULL;
    __atomic_store_n(&field_10, (U64)0, __ATOMIC_SEQ_CST);
    m_isThreadSafe = 0;
}

// @func 0x00c7e340
// Base slot +0x10.  INFERRED role: reset (drop the tracker, free the lock,
// leave thread-safe mode).
void Unk_Allocator_14f44d8::vf_10()
{
    field_38 = NULL;
    __atomic_store_n(&field_10, (U64)0, __ATOMIC_SEQ_CST);
    m_isThreadSafe = 0;
}

// @func 0x00c7e360
// Base slot +0x18: forwards to the tracker's slot +0x10.
void Unk_Allocator_14f44d8::vf_18()
{
    if (field_38)
        field_38->vf_10();
}

// @func 0x00c7e370
// Base slot +0x28: forwards to the tracker's slot +0x68.
void Unk_Allocator_14f44d8::vf_28()
{
    if (field_38)
        field_38->vf_68();
}

// @func 0x00c7e390
// Base slot +0x20: forwards to the tracker's slot +0x60.
void Unk_Allocator_14f44d8::vf_20(void* const* pCur)
{
    if (field_38)
        field_38->vf_60(pCur);
}

// @func 0x00c7e3b0
// Base slot +0x30: returns 0.
void* Unk_Allocator_14f44d8::vf_30()
{
    return NULL;
}

// @func 0x00c7e3c0
// Called by derived allocators after a block operation (pool allocator: from
// its free slot).  When g_1b5e3d0 names a context whose allocator is this
// one, queries slots +0xb8 (p) and +0x98 (results unused) and maps line -1 to
// 0; then reports (file, line, func, p, size) to the tracker's slot +0x58.
void Unk_Allocator_14f44d8::sub_0c7e3c0(void *p, const char *file, int line, const char *func,
                                         U64 size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = g_1b5e3d0.field_00;
    if (ctx.field_00 != 0) {
        if (AsBase(*ResolveAllocatorSlot(&ctx)) == this) {
            vf_b8(p);
            vf_98();
            if (line == -1)
                line = 0;
        }
    }
    if (field_38)
        field_38->vf_58(file, line, func, p, size);
}

// @func 0x00c7e4c0
// Name evidence: assert function-name string 'MakeThreadSafe'; the member name
// 'm_isThreadSafe' is from the assert text.  INFERRED: a non-static member
// function in the original (the assert names a member and rdi is 'this'); the
// class name is not in the image.  9 callers.
void MakeThreadSafe(Unk_c7e4c0_this *self)
{
    if (!(!self->m_isThreadSafe)) {
        RECON_ASSERT_FAIL("!m_isThreadSafe", kThisFile, "MakeThreadSafe", "", 0x386);
    }
    __sync_lock_test_and_set(&self->field_10, 0);    // xchg [self+0x10], 0 (old value discarded)
    self->m_isThreadSafe = 1;
}

// @func 0x00c7e520
// Takes the spin lock at +0x10 when m_isThreadSafe is set.
void Unk_Allocator_14f44d8::sub_0c7e520()
{
    if (m_isThreadSafe)
        Unk_SpinLockAcquire((volatile int64_t *)&field_10);
}

// @func 0x00c7e590
// Try-lock: true when the allocator is not thread safe or the lock was taken
// in one attempt.  On failure it executes 'pause' and reads the TSC again.
// INFERRED: an inlined timed try-lock with a zero timeout.
bool Unk_Allocator_14f44d8::sub_0c7e590()
{
    if (!m_isThreadSafe)
        return true;
    volatile int64_t *pLock = (volatile int64_t *)&field_10;
    (void)__rdtsc();
    bool acquired = (*pLock == 0) && __sync_bool_compare_and_swap(pLock, 0, (int64_t)-1);
    if (!acquired) {
        __builtin_ia32_pause();
        (void)__rdtsc();
    }
    __builtin_ia32_lfence();
    return acquired;
}

// @func 0x00c7e5e0
// Releases the spin lock at +0x10 when m_isThreadSafe is set.
void Unk_Allocator_14f44d8::sub_0c7e5e0()
{
    if (m_isThreadSafe)
        Unk_SpinLockRelease((volatile int64_t *)&field_10);
}

// @func 0x00c7e5f0
// Stores a new value in field_40 and returns the previous one.
bool Unk_Allocator_14f44d8::sub_0c7e5f0(bool value)
{
    bool old = field_40;
    field_40 = value;
    return old;
}

// @func 0x00c7e600
// Name evidence: assert function-name string 'SetTracker'; 'pNewTracker' and
// 'm_pTracker' (the member at +0x38, field_38 here) are from the assert text.
// A new tracker is told about this allocator through its slot +0x18.
void Unk_Allocator_14f44d8::SetTracker(Unk_AllocatorField38 *pNewTracker)
{
    RECON_ASSERT(pNewTracker == NULL || field_38 == NULL,
                 "pNewTracker == NULL || m_pTracker == NULL", kThisFile, "SetTracker", 0x3b7);
    field_38 = pNewTracker;
    if (pNewTracker)
        pNewTracker->vf_18(this);
}

// @func 0x00c7e680
// Detaches the tracker (its slot +0x18 with NULL) and clears m_pTracker.
// 0 callers (INFERRED: reached only through a pointer not yet found).
void Unk_Allocator_14f44d8::sub_0c7e680()
{
    if (field_38)
        field_38->vf_18(NULL);
    field_38 = NULL;
}

// @func 0x00c7e6b0
// Constructor of the object at g_1b5e3d0 (context 0, flags 0 / 1).
void sub_0c7e6b0(Unk_1b5e3d0 *self)
{
    self->field_00 = 0;
    self->field_04 = 0;
    self->field_05 = 1;
}

// @func 0x00c7e6c0
// Base slot +0x90: returns 0.
U32 Unk_Allocator_14f44d8::vf_90()
{
    return 0;
}

// @func 0x00c7e6d0
// Static initialiser of memory.cpp (last function of the TU, listed in
// .ctors).  INFERRED: generated by the compiler from the definitions of the
// globals below; written out explicitly because they are only declared here.
void sub_0c7e6d0(void)
{
    g_1aa9d88 = 0x10;

    sub_0c7b900(&g_1aaa058);
    sub_0c7b900(&g_1ab2070);
    sub_0c7b900(&g_1aba088);
    sub_0c7b900(&g_1ac20a0);
    sub_0c7b900(&g_1aca0b8);
    sub_0c7b900(&g_1ad20d0);
    sub_0c7b900(&g_1ada0e8);

    sub_0c80520(&g_1ae2100);
    __cxa_atexit((void (*)(void *))sub_0c80540, &g_1ae2100, &g_1520448);

    // AllocStack g_1ae6380[0x100]: element constructors (contexts and depth = 0).
    for (int s = 0; s < 0x100; ++s) {
        for (int i = 0; i < 0x2e; ++i)
            g_1ae6380[s].field_000[i].field_20 = 0;
        g_1ae6380[s].m_allocatorStackSize = 0;
    }

    // Pool g_1b5e380 constructor.
    __atomic_store_n(&g_1b5e380.field_00, (int64_t)0, __ATOMIC_SEQ_CST);
    g_1b5e380.field_10 = 0;
    g_1b5e380.field_20[0] = 0;
    g_1b5e380.field_20[1] = 0;
    g_1b5e380.field_20[2] = 0;
    g_1b5e380.field_20[3] = 0;
    g_1b5e380.field_40 = NULL;
    __cxa_atexit((void (*)(void *))sub_0c7cb40, &g_1b5e380, &g_1520448);

    sub_0c7e6b0(&g_1b5e3d0);                          // inlined in the original
}
