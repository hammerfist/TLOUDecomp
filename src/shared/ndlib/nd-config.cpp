// shared/src/ndlib/nd-config.cpp (TU 1063, 0x9b33f0..0x9b36e3, 4 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The engine configuration record (0xe8 bytes): the game fills one (default constructor
// 0x9b35d0: all zero, +0xc4 = -1) and hands it to Initialize, which copies it into the
// global g_1524a70 and registers the boxed value types (boxedvalue.cpp).
// 0x9b33f0 / 0x9b34b0 are the TU's copies of the static snprintf / assert-message helpers.
//
// Names with image evidence: Initialize (assert function name, expression 'pConfig').
// The record type is Unk_1524a70 (unk/startup.h), a placeholder name.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"   // Unk_1524a70 (the configuration record), g_1524a70

#include <stdint.h>

#define ND_CONFIG_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/nd-config.cpp"

// @func 0x009b33f0 sym=_ZL11sub_09b33f0PcmPKcz
// @func 0x009b34b0 sym=_ZL11sub_09b34b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b33f0, sub_09b34b0)


struct Unk_BoxableType;
void Register(Unk_BoxableType* type);   // 0xbec560 (boxedvalue.cpp)
void sub_0bec5d0();                     // 0xbec5d0 (boxedvalue.cpp)

extern Unk_BoxableType g_1525d60;

// @func 0x009b35d0
// Default constructor: everything zero, +0xc4 = -1.
Unk_1524a70::Unk_1524a70()
{
    __builtin_memset(this, 0, sizeof(*this));
    field_c4 = -1;
}

// @func 0x009b3620
// Name: DB-free; 'Initialize' [string-evidence: assert function name, expression 'pConfig'].
void Initialize(const Unk_1524a70* pConfig)
{
    RECON_ASSERT(pConfig, "pConfig", ND_CONFIG_FILE, "Initialize", 0x18);
    g_1524a70 = *pConfig;
    sub_0bec5d0();
    Register(&g_1525d60);
}
