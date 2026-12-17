// TU 1013 (0x00986770..0x009869b3, 3 functions).  Reconstructed by recon-mem.
//
// No source-path string; tu_modules.csv places it in ndlib/memory by its
// neighbours (smalloc.cpp before, allocator-levelmem.cpp after).  It starts
// with the two per-TU header helpers like every ndlib object.  Content: the
// address range of an allocator context (one caller, sub_0008420 in
// common-allocator.cpp).  File name UNRESOLVED.
#include "unk/nd-tu-statics.h"
#include "unk/ndlib-memory.h"

// @func 0x00986770 sym=_ZL11sub_0986770PcmPKcz
// @func 0x00986830 sym=_ZL11sub_0986830PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0986770, sub_0986830)

// Allocator slots used through the C view: +0x88 base, +0x90 size.
typedef uint8_t* (*Unk_AllocBaseFn)(Unk_Allocator* self);
typedef uint32_t (*Unk_AllocSizeFn)(Unk_Allocator* self);

// @func 0x00986950
// INFERRED role: constructor of a {begin, end, context} range.  The context
// is copied (it is a 4-byte class passed by address).
void sub_0986950(Unk_AllocContextRange* self, const Unk_AllocContext* context)
{
    // Q14: copied twice so the field store precedes the stack copy [V 0x986963].
    const Unk_AllocContext copy = *context;
    self->field_10 = copy.field_00;
    Unk_AllocContext ctx = copy;
    Unk_Allocator* pAllocator = sub_0c7d170(&ctx);
    if (pAllocator) {
        uint8_t* base = ((Unk_AllocBaseFn)pAllocator->vtbl->slot_50[7])(pAllocator);
        self->field_00 = base;
        self->field_08 = base + ((Unk_AllocSizeFn)pAllocator->vtbl->slot_50[8])(pAllocator);
    } else {
        self->field_00 = NULL;
        self->field_08 = NULL;
    }
}
