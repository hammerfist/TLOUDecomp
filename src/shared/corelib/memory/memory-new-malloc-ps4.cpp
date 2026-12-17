// Reconstruction of TU 1515 (0xc80b60..0xc8171c, 53 functions).
// Original path (string in the image, used as __FILE__ by the asserts below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-new-malloc-ps4.cpp
//
// Contents:
//  * the libc replacement callbacks registered through _sceLibcParam
//    (SceLibcMallocReplace 0x14d66d0, SceLibcMallocReplaceForTls 0x14d67b0,
//    SceLibcNewReplace 0x14d6740; see docs/toolchain.md 2.2).  malloc/free go
//    to the allocator of context 9; before that allocator exists, malloc falls
//    back to a 0x18000-byte static bump buffer.  Every other malloc-family
//    entry asserts 'false' and returns 0.
//  * the game's global operator new / delete family (thunks into the memory.cpp
//    allocate / free front ends sub_0c7d290 / sub_0c7d370, or into an explicit
//    allocator context or memory-map id).
//
// Naming:
//  * user_calloc ... user_posix_memalign_for_tls, NewExceptionHandler,
//    'operator new' / 'operator new[]' (0xc81430 / 0xc814f0): function-name
//    strings of their asserts.
//  * user_malloc_init, user_malloc_finalize, user_malloc, user_free and the
//    *_for_tls entries without asserts: INFERRED from their slot in the libc
//    replacement tables, whose layout is the public SDK one (the asserted
//    entries confirm the slot order: calloc, realloc, memalign, reallocalign,
//    posix_memalign, malloc_stats, malloc_stats_fast, malloc_usable_size).
//  * operator new / new[] / delete / delete[] (0xc81010..0xc81070): INFERRED
//    (first thunk group, default alignment 0x10, 1556 / 470 / 1675 / 251
//    callers; there are no _Znwm / _ZdlPv imports).
//  * The other thunks keep sub_ names: they are further operator new / delete
//    overloads (pairs new / new[] / delete / delete[] in address order), but
//    their extra parameter types are not in the image.

#include "unk/corelib-memory.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-new-malloc-ps4.cpp";

namespace std {
typedef void (*new_handler)();
new_handler set_new_handler(new_handler handler) throw();   // libc import (nid-hash)
}
extern "C" void *memset(void *dst, int c, size_t n);

// Static fallback heap used before the context-9 allocator exists.
extern uint8_t          g_1b5e400[0x18000];
extern uint64_t         g_1b76400;      // bytes used (end of the last block)
extern uint64_t         g_1b76408;      // number of blocks handed out
extern volatile int64_t g_1b76410;      // spin lock

void NewExceptionHandler(void);
void *sub_0c80c10(size_t size);

// The allocator objects are reached through the C view of startup.h.
static inline void *AllocVirt(Unk_Allocator *a, uint32_t size, uint32_t align, const char *file,
                              uint32_t line, const char *func)
{
    return a->vtbl->slot_48(a, size, align, file, line, func);
}
typedef void (*Unk_FreeSlot)(Unk_Allocator *self, void *p, const char *file, int line,
                             const char *func);
static inline void FreeVirt(Unk_Allocator *a, void *p, const char *file, int line, const char *func)
{
    ((Unk_FreeSlot)a->vtbl->slot_50[1])(a, p, file, line, func);   // vtable +0x58
}

// @func 0x00c80b60
// SceLibcMallocReplace slot 'malloc_init': fills the fallback buffer with
// 0xcc, resets its counters and installs NewExceptionHandler as the
// new-handler.  Returns 0.
int user_malloc_init(void)
{
    memset(g_1b5e400, 0xcc, 0x18000);
    g_1b76400 = 0;
    g_1b76408 = 0;
    g_1b76410 = 0;
    std::set_new_handler(NewExceptionHandler);
    return 0;
}

// @func 0x00c80bb0
// Name evidence: assert function-name string 'NewExceptionHandler'; the
// expression text is "0" (unconditional assert, line 0x118).
void NewExceptionHandler(void)
{
    RECON_ASSERT_FAIL("0", kThisFile, "NewExceptionHandler", "", 0x118);
}

// @func 0x00c80bf0
// SceLibcMallocReplace slot 'malloc_finalize'.
int user_malloc_finalize(void)
{
    return 0;
}

// @func 0x00c80c00
// SceLibcMallocReplace slot 'malloc' (tail call).
void *user_malloc(size_t size)
{
    return sub_0c80c10(size);
}

// @func 0x00c80c10
// malloc body shared by user_malloc and user_malloc_for_tls.  With an
// allocator registered for context 9: allocate 'size' (truncated to 32 bits)
// with alignment 0x40 and empty source strings.  Otherwise carve a 64-byte
// aligned block from the static buffer under its spin lock; NULL when
// 'used + size' (unaligned 'used') reaches 0x18000.
void *sub_0c80c10(size_t size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 9;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    if (allocator)
        return AllocVirt(allocator, (uint32_t)size, 0x40, "", 0, "");

    Unk_SpinLockAcquire(&g_1b76410);
    void *result;
    uint64_t used = g_1b76400;
    if (used + size >= 0x18000) {
        result = NULL;
    } else {
        uint64_t start = (used + 0x3f) & ~(uint64_t)0x3f;
        g_1b76400 = size + start;
        ++g_1b76408;
        result = g_1b5e400 + start;
    }
    Unk_SpinLockRelease(&g_1b76410);
    return result;
}

// @func 0x00c80d00
// SceLibcMallocReplace slot 'free': frees through the context-9 allocator
// (vtable +0x58) when it exists; blocks of the static buffer are never freed.
void user_free(void *p)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 9;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    if (allocator)
        FreeVirt(allocator, p, "", 0, "");
}

// @func 0x00c80d50
// Name evidence: assert function-name string.  Unsupported: asserts, returns 0.
void *user_calloc(size_t nelem, size_t size)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_calloc", "", 0x143);
    return NULL;
}

// @func 0x00c80d90
void *user_realloc(void *ptr, size_t size)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_realloc", "", 0x149);
    return NULL;
}

// @func 0x00c80dd0
void *user_memalign(size_t boundary, size_t size)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_memalign", "", 0x14f);
    return NULL;
}

// @func 0x00c80e10
int user_posix_memalign(void **ptr, size_t boundary, size_t size)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_posix_memalign", "", 0x155);
    return 0;
}

// @func 0x00c80e50
void *user_reallocalign(void *ptr, size_t size, size_t boundary)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_reallocalign", "", 0x15b);
    return NULL;
}

// @func 0x00c80e90
int user_malloc_stats(void *mmsize)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_malloc_stats", "", 0x161);
    return 0;
}

// @func 0x00c80ed0
int user_malloc_stats_fast(void *mmsize)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_malloc_stats_fast", "", 0x167);
    return 0;
}

// @func 0x00c80f10
size_t user_malloc_usable_size(void *ptr)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_malloc_usable_size", "", 0x16d);
    return 0;
}

// @func 0x00c80f50
// SceLibcMallocReplaceForTls slot 'malloc_init_for_tls'.
int user_malloc_init_for_tls(void)
{
    return 0;
}

// @func 0x00c80f60
// SceLibcMallocReplaceForTls slot 'malloc_fini_for_tls'.
int user_malloc_fini_for_tls(void)
{
    return 0;
}

// @func 0x00c80f70
// SceLibcMallocReplaceForTls slot 'malloc_for_tls' (tail call).
void *user_malloc_for_tls(size_t size)
{
    return sub_0c80c10(size);
}

// @func 0x00c80f80
// SceLibcMallocReplaceForTls slot 'free_for_tls' (same body as user_free).
void user_free_for_tls(void *p)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 9;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    if (allocator)
        FreeVirt(allocator, p, "", 0, "");
}

// @func 0x00c80fd0
int user_posix_memalign_for_tls(void **ptr, size_t boundary, size_t size)
{
    RECON_ASSERT_FAIL("false", kThisFile, "user_posix_memalign_for_tls", "", 0x18a);
    return 0;
}

// @func 0x00c81010
void *operator new(size_t size)
{
    return sub_0c7d290(size, 0x10, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81030
void *operator new[](size_t size)
{
    return sub_0c7d290(size, 0x10, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81050
void operator delete(void *p) throw()
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81070
void operator delete[](void *p) throw()
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81090
// (size, align) overload group A: new, new[], delete, delete[].
void *sub_0c81090(size_t size, uint32_t align)
{
    return sub_0c7d290(size, align, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c810b0 sym=_Znamj
// operator new[] (size, align); called as sub_0c810b0 elsewhere.
void *operator new[](size_t size, uint32_t align)
{
    return sub_0c7d290(size, align, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c810d0
void sub_0c810d0(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c810f0
void sub_0c810f0(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81110
// (size, align) overload group B (parameter type differs from group A in the
// original; UNRESOLVED).
void *sub_0c81110(size_t size, uint32_t align)
{
    return sub_0c7d290(size, align, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81130
void *sub_0c81130(size_t size, uint32_t align)
{
    return sub_0c7d290(size, align, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81150
void sub_0c81150(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81170
void sub_0c81170(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81190 sym=_ZnwmPK16Unk_AllocContext
// operator new (size, context); called as sub_0c81190 elsewhere.
// (size, context) overload: allocator of the context (passed by value), default
// alignment 0x10, size truncated to 32 bits.  No NULL check on the allocator.
void *operator new(size_t size, const Unk_AllocContext *context)
{
    Unk_AllocContext ctx;
    ctx.field_00 = context->field_00;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    return AllocVirt(allocator, (uint32_t)size, 0x10, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c811e0 sym=_ZnamPK16Unk_AllocContext
// operator new[] (size, context); called as sub_0c811e0 elsewhere.
void *operator new[](size_t size, const Unk_AllocContext *context)
{
    Unk_AllocContext ctx;
    ctx.field_00 = context->field_00;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    return AllocVirt(allocator, (uint32_t)size, 0x10, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81230
void sub_0c81230(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81250
void sub_0c81250(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81270 sym=_ZnwmPK16Unk_AllocContextj
// operator new (size, context, align); called as sub_0c81270 elsewhere.
// (size, context, align) overload group A.
void *operator new(size_t size, const Unk_AllocContext *context, uint32_t align)
{
    Unk_AllocContext ctx;
    ctx.field_00 = context->field_00;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    return AllocVirt(allocator, (uint32_t)size, align, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c812c0 sym=_ZnamPK16Unk_AllocContextj
// operator new[] (size, context, align); called as sub_0c812c0 elsewhere.
// Allocation front end (143 callers): looks up the allocator for the given
// context and calls its virtual slot +0x48 with (size, align, "UNKNOWN", 0,
// "UNKNOWN").  Original name UNRESOLVED.
// The size arrives as a 64-bit register and is truncated to 32 bits for the
// virtual call ('mov r15, rdi' ... 'mov esi, r15d').  (startup pilot, recon-a)
void *operator new[](size_t size, const Unk_AllocContext *context, uint32_t align)
{
    Unk_AllocContext ctx;                    // [rbp-0x20]: by-value copy of *context
    ctx.field_00 = context->field_00;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    return allocator->vtbl->slot_48(allocator, (uint32_t)size, align, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81310
void sub_0c81310(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81330
void sub_0c81330(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81350
// (size, context, align) overload group B.
void *sub_0c81350(uint64_t size, const Unk_AllocContext *context, uint32_t align)
{
    Unk_AllocContext ctx;
    ctx.field_00 = context->field_00;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    return AllocVirt(allocator, (uint32_t)size, align, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c813a0
// Used by sub_0c7cf50 (memory.cpp) to allocate memory-map entries.
void *sub_0c813a0(uint64_t size, const Unk_AllocContext *context, uint32_t align)
{
    Unk_AllocContext ctx;
    ctx.field_00 = context->field_00;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    return AllocVirt(allocator, (uint32_t)size, align, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c813f0
void sub_0c813f0(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81410
void sub_0c81410(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81430
// Name evidence: assert function-name string 'operator new' (lines 0x1d4 /
// 0x1d5); 'bytes', 'pEntry' and 'm_size' (memory-map entry field_08) are from
// the assert texts.  The (size, memory-map id) overload: allocates the WHOLE
// entry (its size and alignment) from the entry's context; 'bytes' is only
// checked against it.  The id parameter type is UNRESOLVED (uint32_t here).
void *sub_0c81430(size_t bytes, uint32_t id)
{
    Unk_MemoryMapEntry *pEntry = sub_0c7cf10(id);
    RECON_ASSERT(pEntry, "pEntry", kThisFile, "operator new", 0x1d4);
    RECON_ASSERT(bytes <= pEntry->field_08, "bytes <= pEntry->m_size", kThisFile, "operator new", 0x1d5);
    Unk_AllocContext ctx;
    ctx.field_00 = pEntry->field_04;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    // Q14: the slot is read before the arguments, as for a virtual call (vtable load first).
    void *(*alloc)(Unk_Allocator *, uint32_t, uint32_t, const char *, uint32_t, const char *) =
        allocator->vtbl->slot_48;
    return alloc(allocator, (uint32_t)pEntry->field_08, (uint32_t)pEntry->field_10, "UNKNOWN", 0,
                 "UNKNOWN");
}

// @func 0x00c814f0
// Name evidence: assert function-name string 'operator new[]' (lines 0x1e5 /
// 0x1e6).  Array form of sub_0c81430.
void *sub_0c814f0(size_t bytes, uint32_t id)
{
    Unk_MemoryMapEntry *pEntry = sub_0c7cf10(id);
    RECON_ASSERT(pEntry, "pEntry", kThisFile, "operator new[]", 0x1e5);
    RECON_ASSERT(bytes <= pEntry->field_08, "bytes <= pEntry->m_size", kThisFile, "operator new[]", 0x1e6);
    Unk_AllocContext ctx;
    ctx.field_00 = pEntry->field_04;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    // Q14: the slot is read before the arguments, as for a virtual call (vtable load first).
    void *(*alloc)(Unk_Allocator *, uint32_t, uint32_t, const char *, uint32_t, const char *) =
        allocator->vtbl->slot_48;
    return alloc(allocator, (uint32_t)pEntry->field_08, (uint32_t)pEntry->field_10, "UNKNOWN", 0,
                 "UNKNOWN");
}

// @func 0x00c815b0
// (pointer, memory-map id) delete: frees through the entry's context (no NULL
// check on the entry).
void sub_0c815b0(void *p, uint32_t id)
{
    Unk_AllocContext ctx;
    ctx.field_00 = sub_0c7cf10(id)->field_04;
    sub_0c7d4f0(p, &ctx, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c815f0
void sub_0c815f0(void *p, uint32_t id)
{
    Unk_AllocContext ctx;
    ctx.field_00 = sub_0c7cf10(id)->field_04;
    sub_0c7d4f0(p, &ctx, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81630
// SceLibcNewReplace slots (INFERRED from the public table layout:
// new, new(nothrow), new[], new[](nothrow), delete, delete(nothrow),
// delete[], delete[](nothrow)).  All allocate with alignment 0x40; the
// nothrow variants are identical (no NULL handling).
void *user_new(size_t size)
{
    return sub_0c7d290(size, 0x40, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81650
void *user_new_nothrow(size_t size, const void *nothrowTag)
{
    return sub_0c7d290(size, 0x40, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81670
void *user_new_array(size_t size)
{
    return sub_0c7d290(size, 0x40, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81690
void *user_new_array_nothrow(size_t size, const void *nothrowTag)
{
    return sub_0c7d290(size, 0x40, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c816b0
void user_delete(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c816d0
void user_delete_nothrow(void *p, const void *nothrowTag)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c816f0
void user_delete_array(void *p)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}

// @func 0x00c81710
void user_delete_array_nothrow(void *p, const void *nothrowTag)
{
    sub_0c7d370(p, "UNKNOWN", 0, "UNKNOWN");
}
