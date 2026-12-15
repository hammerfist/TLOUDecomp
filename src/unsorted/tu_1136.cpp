// TU 1136, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x00a1b980 sym=_ZL11sub_0a1b980PcmPKcz


// @func 0x00a1ba40 sym=_ZL11sub_0a1ba40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a1b980, sub_0a1ba40)

#include <stdint.h>

namespace {
struct Buffer {
    uint32_t* words;
    uint32_t capacity, used, high;
};

void addRange(Buffer* b,int first,int last)
{
    uint32_t end = uint32_t(first>=last ? first : last)+1;
    auto* out = b->words+b->used;
    out[0] = 0x3000f;
    out[1] = first;
    out[2] = end;
    b->used += 3;
    if (b->high < uint32_t(first)) b->high = first;
    if (b->high <= end) b->high = end;
}

void addPlugin(Buffer* b,int first,int last,uint32_t offset,uint32_t id)
{
    auto* out = b->words+b->used;
    out[0] = 0x80016;
    out[1] = 0x653ae09b;
    out[2] = out[3] = 0;
    out[5] = offset;
    out[6] = uint32_t(first>=last ? first : last)+1;
    out[7] = id;
    b->used += 8;
}
}

// @func 0x00a1bb60
void sub_0a1bb60(void* buffer,int first,int last)
{
    addRange((Buffer*)buffer,first,last);
}

// @func 0x00a1bbb0
void sub_0a1bbb0(void* buffer,int first,int last,uint32_t offset,uint32_t id)
{
    addPlugin((Buffer*)buffer,first,last,offset,id);
}

// @func 0x00a1bc10
void sub_0a1bc10(void*,void* buffer,const void* flags,int first,int last)
{
    if (((const uint8_t*)flags)[0x30]&8)
        addRange((Buffer*)buffer,first,last);
}

// Older registration sites only take callback addresses and use partial prototypes.
void sub_0a1bc60(void*,void*,const void*,int,int,uint32_t) asm("_Z11sub_0a1bc60PvS_PKvii");
void sub_0a1bcc0(void*,uint32_t,int,int) asm("_Z11sub_0a1bcc0v");
void sub_0a1bd10(void*,uint32_t,int,int,uint32_t) asm("_Z11sub_0a1bd10v");

// @func 0x00a1bc60
void sub_0a1bc60(void* layer,void* buffer,const void* flags,int first,int last,uint32_t offset)
{
    if (((const uint8_t*)flags)[0x30]&8) {
        auto* skel = *(uint8_t**)((uint8_t*)layer+0x20);
        addPlugin((Buffer*)buffer,first,last,offset,*(uint32_t*)(skel+0x50));
    }
}

// @func 0x00a1bcc0
void sub_0a1bcc0(void* buffer,uint32_t,int first,int last)
{
    addRange((Buffer*)buffer,first,last);
}

// @func 0x00a1bd10
void sub_0a1bd10(void* buffer,uint32_t id,int first,int last,uint32_t offset)
{
    addPlugin((Buffer*)buffer,first,last,offset,id);
}
