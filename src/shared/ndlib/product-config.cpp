// Partial reconstruction of TU 1058 (0x9b13d0..0x9b1711, 4 functions).
// Original path (string in the image, used as __FILE__ by the assert below):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/product-config.cpp
//
// Status: decompiled / asm-reviewed (not compiled).

#include "unk/startup.h"

static const char kThisFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/product-config.cpp";

// @func 0x009b15b0
// Name evidence: the function-name argument of the assert is the string
// 'RegisterProductConfig'; the parameter name 'pProdCfg' and the accessor name
// 'IsMediaBluRay' are from the assert text (the accessor is inlined: bit 0 of
// the byte at +0x1c8).  Appends the pointer to g_1700bb0 with no bounds check.
void RegisterProductConfig(Unk_ProductConfig *pProdCfg)
{
    if (!(pProdCfg && (pProdCfg->field_1c8 & 1))) {
        RECON_ASSERT_FAIL("pProdCfg && (pProdCfg->IsMediaBluRay())", kThisFile,
                          "RegisterProductConfig", "", 0xe);
    }
    uint32_t index = g_1700ba0;
    g_1700bb0[index] = pProdCfg;
    g_1700ba0 = index + 1;
}
