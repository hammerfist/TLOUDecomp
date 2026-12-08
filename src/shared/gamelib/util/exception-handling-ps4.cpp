// Partial reconstruction of TU 852 (0x839660..0x83a5fe, 9 functions).
// Original path (string in the image, used as __FILE__ by the assert below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/util/exception-handling-ps4.cpp
// Only InitExceptionHandler, called directly by main, is here.
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/util/exception-handling-ps4.cpp";

// @func 0x0083a430
// Name evidence: the function-name argument of the assert is the string
// 'InitExceptionHandler'.  The local name 'retval' is from the assert text.
// Registers sub_08399f0 (2461 bytes, not reconstructed) as the system coredump
// handler with a 0x200000-byte handler stack.
void InitExceptionHandler(void)
{
    int retval = sceCoredumpRegisterCoredumpHandler(&sub_08399f0, 0x200000, 0);
    if (!(retval == 0)) {   // SCE_OK == 0
        RECON_ASSERT_FAIL("retval == SCE_OK", kThisFile, "InitExceptionHandler", "", 0x217);
    }
}
