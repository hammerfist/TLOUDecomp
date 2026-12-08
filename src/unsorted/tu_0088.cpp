// Partial reconstruction of TU 88 (0x77680..0x779b2, 3 functions).
// No source-path string is attributed to this TU.
// Only GameClose, reached directly from main, is here.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x000778d0
// Name evidence: main prints 'GameClose() returned failure!' when this
// function returns > 0 (sixth step).  The name does not occur inside the
// function.
int GameClose(void)
{
    int32_t result;                  // [rsp+0xa8]; written only by the job (via its argument)

    Unk_JobHandle *handle = 0;       // [rsp+0x38]
    Unk_JobDesc    desc;             // [rsp+0x40]
    desc.field_00 = &sub_0077680;
    desc.field_08 = (uint64_t)&result;
    desc.field_10[0] = 0;
    desc.field_10[1] = 0;
    desc.field_10[2] = 0;
    desc.field_10[3] = 0;
    desc.field_10[4] = 0;
    desc.field_38 = 0;
    sub_0c6ad30(&desc, 1, &handle, "", 0, "", 3, 0x3f);   // "" literal at 0x10931fd
    sub_0c6b090(handle, 0, 0);

    sub_0c6a0f0();
    sub_0c80490();
    return result;
}
