// Reconstruction of TU 1435 (0xc213b0..0xc21653, 11 functions) by o55-weap-1.
// No source-path string; module ndlib (tu_modules.csv, neighbour interpolation).  The ndlib
// per-TU helper pair, two initialisers of one record (with and without its +0x68 pointer;
// the first is called by sub_0a84e10 / sub_0a84fe0 in replay-mgr.cpp), and stubs returning true,
// nothing or false (no recorded references: parameters UNRESOLVED).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"

// File-local overlay.  [V 0xc21590]
struct Unk_c21590_Rec
{
    uint64_t field_00[2];   // +0x00 (one 16-byte clear)
    uint32_t pad_10;
    uint32_t field_14;      // +0x14
    uint32_t pad_18;
    uint32_t field_1c;      // +0x1c
    uint8_t  pad_20[0x40];
    bool     field_60;      // +0x60
    uint8_t  pad_61[7];
    void*    field_68;      // +0x68 set by sub_0c21590 only
    uint64_t field_70;      // +0x70
    uint32_t field_78;      // +0x78
};

// @func 0x00c213b0 sym=_ZL11sub_0c213b0PcmPKcz
// @func 0x00c21470 sym=_ZL11sub_0c21470PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c213b0, sub_0c21470)

// @func 0x00c21590
void sub_0c21590(Unk_c21590_Rec* p, void* p68)
{
    p->field_68 = p68;
    p->field_14 = 0;
    p->field_1c = 0;
    p->field_60 = false;
    p->field_70 = 0;
    p->field_78 = 0;
    p->field_00[0] = 0;
    p->field_00[1] = 0;
}

// @func 0x00c215c0
void sub_0c215c0(Unk_c21590_Rec* p)
{
    p->field_14 = 0;
    p->field_1c = 0;
    p->field_60 = false;
    p->field_70 = 0;
    p->field_78 = 0;
    p->field_00[0] = 0;
    p->field_00[1] = 0;
}

// @func 0x00c215f0
bool sub_0c215f0() { return true; }

// @func 0x00c21600
void sub_0c21600() {}

// @func 0x00c21610
void sub_0c21610() {}

// @func 0x00c21620
void sub_0c21620() {}

// @func 0x00c21630
bool sub_0c21630() { return true; }

// @func 0x00c21640
bool sub_0c21640() { return true; }

// @func 0x00c21650
bool sub_0c21650() { return false; }
