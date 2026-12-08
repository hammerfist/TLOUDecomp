// Reconstruction of TU 1206 (0xa72a40..0xa72d49, 10 functions).
// No source-path string; the TU sits between the event code (TU 1205) and
// deferred-event.cpp (TU 1207) in the ndlib/process block.
//
// What it is (INFERRED): helpers of a heap-like object whose blocks are kept in
// an intrusive list (first node at +0x20, sentinel at +0x38, next link at
// node+0x10) and sized by sub_0989c10 (relocatable-heap-rec.cpp).  Several
// members compiled to empty bodies (debug dumps or validation compiled out in
// this build).  Class and function names UNRESOLVED.
#include "unk/nd-tu-statics.h"
#include "unk/process.h"

// @func 0x00a72a40 sym=_ZL11sub_0a72a40PcmPKcz
// @func 0x00a72b00 sym=_ZL11sub_0a72b00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a72a40, sub_0a72b00)

struct Unk_RelocBlock;
U64 sub_0989c10(const Unk_RelocBlock* block);   // relocatable-heap-rec.cpp: aligned block size

// Block record: +0x00 base address, +0x10 next.  [V]
struct Unk_RelocBlock
{
    uintptr_t       m_base;    // +0x00 [V]
    U64             field_08;
    Unk_RelocBlock* m_pNext;   // +0x10 [V]
};

// Owner view: +0x20 first block, +0x38 list sentinel (its address ends the walk),
// +0xe4 index used by sub_0a72c30.  [V]
struct Unk_RelocBlockList
{
    U8              pad_00[0x20];
    Unk_RelocBlock* m_pFirst;      // +0x20 [V]
    U8              pad_28[0x10];
    Unk_RelocBlock  m_sentinel;    // +0x38 [V] address only
    U8              pad_50[0xe4 - 0x50];
    U32             field_e4;      // +0xe4 [V]
};

// @func 0x00a72c20
// Empty body.  Arguments UNRESOLVED (no callers).
void sub_0a72c20(void)
{
}

// @func 0x00a72c30
// Returns the block at position field_e4 of the list, NULL when the list is
// shorter.  Role INFERRED (no direct callers).
Unk_RelocBlock* sub_0a72c30(Unk_RelocBlockList* self)
{
    Unk_RelocBlock* end = &self->m_sentinel;
    U32 i = self->field_e4;
    for (Unk_RelocBlock* b = self->m_pFirst; b != end; b = b->m_pNext) {
        if (i == 0)
            return b;
        --i;
    }
    return NULL;
}

// @func 0x00a72c70
// Empty body; arguments UNRESOLVED.
void sub_0a72c70(void)
{
}

// @func 0x00a72c80
// Empty body; one caller (sub_0042d90).  Arguments UNRESOLVED.
void sub_0a72c80(void)
{
}

// @func 0x00a72c90
// Empty body; arguments UNRESOLVED.
void sub_0a72c90(void)
{
}

// @func 0x00a72ca0
// Empty body; arguments UNRESOLVED.
void sub_0a72ca0(void)
{
}

// @func 0x00a72cb0
// Empty body.  Callers (ScanForProcessDroppings 0xa75f10, sub_0a80bb0 0xa80dd8)
// pass (heap, sub_0c845c0(6) = message output of channel 6, mode 2/0, 0):
// INFERRED a debug dump compiled out of this build.
void sub_0a72cb0(void* heap, void* msgOutput, int mode, int flags)
{
    (void)heap; (void)msgOutput; (void)mode; (void)flags;
}

// @func 0x00a72cc0
// Finds the block containing `addr`: on success stores the block and the offset
// into it and returns false; returns true when no block contains it (the
// inverted sense is as compiled; INFERRED "error" result).
bool sub_0a72cc0(Unk_RelocBlockList* self, uintptr_t addr, Unk_RelocBlock** outBlock, U64* outOffset)
{
    Unk_RelocBlock* end = &self->m_sentinel;
    for (Unk_RelocBlock* b = self->m_pFirst; b != end; b = b->m_pNext) {
        uintptr_t base = b->m_base;
        U64 size = sub_0989c10(b);
        if (base <= addr && addr < base + size) {
            *outBlock = b;
            *outOffset = addr - base;
            return false;
        }
    }
    return true;
}
