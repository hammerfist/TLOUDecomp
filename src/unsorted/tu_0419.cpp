// TU 419, 0x3e31c0..0x3e3471, 15 functions. No source path.
// Reconstructed by netlead.
// Follows net-event.cpp. Threshold data and net-stats calls identify this group.
#include "unk/net-tu419.h"

// Empty slots below are single ret instructions in the image.
// @func 0x003e31c0
void sub_03e31c0() {}

// @func 0x003e31d0
const Unk_NetThresholds* sub_03e31d0()
{
    return (const Unk_NetThresholds*)LookupPointer(0xc85e199d);
}

// @func 0x003e31e0
void sub_03e31e0() {}

// @func 0x003e31f0
void sub_03e31f0()
{
    if (!sub_03f0420(g_15d5d40))
        return;
    if (sub_03cc490(sub_03c9aa0(g_15c3b60),0) < 0)
        return;
    GetMeNetPlayerTracker(g_15d5d40,0);
    if (sub_03cc490(sub_03c9aa0(g_15c3b60),1) >= 0)
        GetMeNetPlayerTracker(g_15d5d40,1);
}

// @func 0x003e3260
I32 sub_03e3260(void*, I32 value)
{
    const auto* table = sub_03e31d0();
    if (!table)
        return 0;
    // The index is 64-bit in the image (inc rdx; cmp rdx, count-1 sign-extended).
    for (I64 i=0; i<table->count-1; ++i)
        if (table->values[i] <= value && table->values[i+1] > value)
            return (I32)i;
    return table->count-1;
}

// @func 0x003e32c0
I32 sub_03e32c0(void*, I32 index)
{
    const auto* table = sub_03e31d0();
    if (!table)
        return 0;
    // Q14: clamp as max-then-min with the upper bound computed first (an inlined
    // clamp helper in the original, probably); the if-form folds count-1 into the compare.
    I32 last = table->count-1;
    I32 clamped = index > 0 ? index : 0;
    return table->values[clamped < last ? clamped : last];
}

// @func 0x003e3300
I32 sub_03e3300(void* self, int)
{
    I32 option = *(I32*)(g_151f734+0x7c);
    return option ? option-1 : sub_03e3260(self,0);
}

// @func 0x003e3360
int sub_03e3360() { return 0; }

// @func 0x003e3370
I32 sub_03e3370(void* self)
{
    if (!Unk_NetIsNetGame())
        return 1;
    const I32* setting = (const I32*)LookupPointer(0x6426ff70);
    if (setting)
        return *setting;
    return sub_03e3300(self,0) <= 9 && sub_037d130(4) ? 2 : 1;
}

// @func 0x003e3420
bool sub_03e3420(void*, void*, int value) { return value == 0; }

// @func 0x003e3430
int sub_03e3430(void*, int) { return 0; }

// @func 0x003e3440
void sub_03e3440() {}

// @func 0x003e3450
int sub_03e3450() { return 0; }

// @func 0x003e3460
void sub_03e3460() {}

// @func 0x003e3470
void sub_03e3470() {}
