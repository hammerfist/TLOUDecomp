// Partial reconstruction of TU 1515.
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/memory/memory-new-malloc-ps4.cpp
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x00c812c0
// Allocation front end (143 callers): looks up the allocator for the given
// context and calls its virtual slot +0x48 with (size, align, "UNKNOWN", 0,
// "UNKNOWN").  Original name UNRESOLVED.
// The size arrives as a 64-bit register and is truncated to 32 bits for the
// virtual call ('mov r15, rdi' ... 'mov esi, r15d').
void *sub_0c812c0(uint64_t size, const Unk_AllocContext *context, uint32_t align)
{
    Unk_AllocContext ctx;                    // [rbp-0x20]: by-value copy of *context
    ctx.field_00 = context->field_00;
    Unk_Allocator *allocator = sub_0c7d170(&ctx);
    return allocator->vtbl->slot_48(allocator, (uint32_t)size, align, "UNKNOWN", 0, "UNKNOWN");
}
