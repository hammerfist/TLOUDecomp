// Partial reconstruction of TU 3 (0xb700..0xdf05, 22 functions).
// Original path (string in the image):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/common-game-init.cpp
// Only the two functions reached directly from the startup path are here.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

// @func 0x0000db90
// Name evidence: main prints 'GameInit() failed to initialize!' when this
// function returns > 0 (fourth step).  The name does not occur inside the
// function itself.
int GameInit(void)
{
    int32_t result;                 // [rsp+0x110]; written only by the jobs below

    // Runs sub_000bf00(&result) through the job system and (INFERRED) waits
    // for it: 'result' is read immediately afterwards.
    sub_0c6af50(&sub_000bf00, &result, 1, "", 0, "");
    if (result != 0)
        return result;

    sub_0790e80();

    Unk_JobHandle *handle1 = 0;     // [rsp+0xb8]
    Unk_JobDesc    desc1;           // [rsp+0xc0]
    desc1.field_00 = &sub_000db10;
    desc1.field_08 = (uint64_t)&result;
    desc1.field_10[0] = 0;
    desc1.field_10[1] = 0;
    desc1.field_10[2] = 0;
    desc1.field_10[3] = 0;
    desc1.field_10[4] = 0;
    desc1.field_38 = 0x10;
    g_17aaa20 = 1;
    sub_0c6ad30(&desc1, 1, &handle1, "", 0, "", 3, 0x3f);

    Unk_JobHandle *handle2 = 0;     // [rsp+0x38]
    Unk_JobDesc    desc2;           // [rsp+0x40]
    desc2.field_00 = &sub_000c880;
    desc2.field_08 = (uint64_t)&result;
    desc2.field_10[0] = 0;
    desc2.field_10[1] = 0;
    desc2.field_10[2] = 0;
    desc2.field_10[3] = 0;
    desc2.field_10[4] = 0;
    desc2.field_38 = 0x50;
    sub_0c6ad30(&desc2, 1, &handle2, "", 0, "", 3, 0x3f);

    sub_0c6b090(handle1, 0, 0);
    sub_0c6b090(handle2, 0, 0);

    sub_0a86c60(&g_177f750);
    sub_069f840(sub_0b3a610());
    sub_09b1f40(sub_09b1a60(0));

    g_17aaa20 = 0;
    g_17aaa21 = 1;
    g_156a488->field_2e9b = 1;
    g_1524a70.field_e0 = (void *)&sub_0002a80;
    return result;
}

// @func 0x0000ddb0
// Returns constant true ('mov al, 1; ret').  315 other functions share this
// code hash; original name UNRESOLVED.
bool sub_000ddb0(void)
{
    return true;
}
