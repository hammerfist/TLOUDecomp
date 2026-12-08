// Partial reconstruction of TU 1520.
// Original path (string in the image, used as __FILE__ by the assert below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/socket-ps4.cpp
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/system/platform/socket-ps4.cpp";

// @func 0x00c83c60
// Name evidence: the function-name argument of the assert is the string
// 'InitializeNetwork'.  The local name 'ret' is from the assert text.
void InitializeNetwork(void)
{
    int ret = sceNetInit();
    if (!(ret == 0)) {   // SCE_OK == 0
        RECON_ASSERT_FAIL("ret == SCE_OK", kThisFile, "InitializeNetwork", "", 0x357);
    }
}
