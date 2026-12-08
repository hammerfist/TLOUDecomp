// Partial reconstruction of TU 1 (0x24d0..0x7e8f, 32 functions).
// No source-path string is attributed to this TU.
// Only GameLoop, reached directly from main, is here.
//
// Status: decompiled / asm-reviewed (not compiled).

#include <x86intrin.h>

#include "unk/startup.h"

// @func 0x00007370
// Name evidence: main prints 'GameLoop() returned failure!' when this function
// returns > 0 (fifth step).  The name does not occur inside the function, and
// the function always returns 0.
int GameLoop(void)
{
    if (sub_09b32f0())
        return 0;

    g_1556118 = __rdtsc();

    Unk_AllocContext ctx;            // [rsp+0x40] (the slot is reused by 'desc' below)
    ctx.field_00 = 0;
    PushAllocator(&ctx, "", 0, "");  // both strings are the "" literal at 0x10894b5

    sub_0a30870(&g_1568970, (uint32_t)g_156a488->field_33e7);

    Unk_JobHandle *handle = 0;       // [rsp+0x38]
    Unk_JobDesc    desc;             // [rsp+0x40]
    desc.field_00 = &sub_0007280;
    desc.field_08 = 0;
    desc.field_10[0] = 0;
    desc.field_10[1] = 0;
    desc.field_10[2] = 0;
    desc.field_10[3] = 0;
    desc.field_10[4] = 0;
    desc.field_38 = 0;
    g_1555f10 = g_156a480->field_130;
    sub_0c6ad30(&desc, 1, &handle, "", 0, "", 3, 1);

    // Poll every 10 units (sub_0c823f0 multiplies by 1000 and tail-calls
    // sceKernelUsleep) until the job handle's field_20 becomes 0.
    do {
        sub_0c823f0(0xa);
    } while (handle->field_20 != 0);

    sub_0c6b090(handle, 0, 0);
    PopAllocator();
    return 0;
}
