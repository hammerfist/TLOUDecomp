// TU 1089, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009d4410 sym=_ZL11sub_09d4410PcmPKcz


// @func 0x009d44d0 sym=_ZL11sub_09d44d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09d4410, sub_09d44d0)
#include <stdlib.h>
#include <string.h>
#include "unk/ndlib-util.h"

// Effect tag variant. The value holds the bits of a signed integer, float or string id.
struct Unk_EffTag {
    uint32_t id;
    union { int32_t i; float f; uint32_t u; } value;
};

// @func 0x009d45f0
void sub_09d45f0(Unk_EffTag* p) { *p = {}; }

// @func 0x009d4600
uint32_t sub_09d4600(void* p) { return ((Unk_EffTag*)p)->id; }

// @func 0x009d4610
int32_t sub_09d4610(const void* p) { return ((const Unk_EffTag*)p)->value.i; }

// @func 0x009d4620
int32_t sub_09d4620(const Unk_EffTag* p) { return p->value.i; }

// @func 0x009d4630
float sub_09d4630(const void* p) { return ((const Unk_EffTag*)p)->value.f; }

// @func 0x009d4640
uint32_t sub_09d4640(const void* p) { return ((const Unk_EffTag*)p)->value.u; }

// @func 0x009d4650
void sub_09d4650(Unk_EffTag* p,uint32_t id,const char* text)
{
    p->id=id;
    uint32_t n=strlen(text);
    if (!n) { p->value.u=0; return; }
    const char* last=text+n;   // Q14: end pointer formed before the strtol call, as in the original
    char* end=nullptr;
    long integer=strtol(text,&end,10);
    if (end==last) { p->value.i=integer; return; }
    double real=strtod(text,&end);
    if (end==last) p->value.f=float(real);
    else p->value.u=StringToStringId(text,true);
}

// @func 0x009d46e0
void sub_09d46e0(Unk_EffTag*) {}

// @func 0x009d46f0
void sub_09d46f0(Unk_EffTag* p,float f) { p->value.f=f; }
