// Partial reconstruction of TU 1509 (0xc7cb40..0xc7e9c9, 66 functions).
// Original path (string in the image, used as __FILE__ by the asserts below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory.cpp
// Only the eight functions used by the startup path are here.
//
// Namespace / class qualification of these functions is UNRESOLVED: the assert
// macro stores the unqualified function name only.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory.cpp";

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

// @func 0x00c7d170
// Maps an allocator context to its allocator object (82 callers).  Contexts
// 0x44 and 0x45 are virtual: they resolve to one of two table slots depending
// on sub_0c6acc0 (job-system.cpp) and the sign of byte +0x38 of the block it
// fills.  Original name UNRESOLVED.
Unk_Allocator *sub_0c7d170(const Unk_AllocContext *context)
{
    uint64_t        id = context->field_00;
    Unk_Allocator **slot;

    if (id == 0x45) {
        Unk_c6acc0_out info;                         // [rsp+0x00]
        bool ok = sub_0c6acc0(&info);
        slot = (info.field_38 < 0 && ok) ? &g_1ae6150[0x32] : &g_1ae6150[0x31];
    } else if ((uint32_t)id == 0x44) {
        Unk_c6acc0_out info;                         // [rsp+0x00]
        bool ok = sub_0c6acc0(&info);
        slot = (info.field_38 < 0 && ok) ? &g_1ae6150[0x34] : &g_1ae6150[0x0b];
    } else {
        slot = &g_1ae6150[id];                       // table address read from relro slot 0x1512c28
    }
    return *slot;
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

// @func 0x00c7dd30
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

    if (id == 0x45) {
        Unk_c6acc0_out info;                         // [rsp+0x40]
        bool ok = sub_0c6acc0(&info);
        slot = (info.field_38 < 0 && ok) ? &g_1ae6150[0x32] : &g_1ae6150[0x31];
    } else if ((uint32_t)id == 0x44) {
        Unk_c6acc0_out info;                         // [rsp+0x40]
        bool ok = sub_0c6acc0(&info);
        slot = (info.field_38 < 0 && ok) ? &g_1ae6150[0x34] : &g_1ae6150[0x0b];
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
