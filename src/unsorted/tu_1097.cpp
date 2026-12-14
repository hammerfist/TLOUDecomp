// TU 1097, ndlib/anim. Reconstruction by pending5. Names and types inferred unless noted.
#include "unk/nd-tu-statics.h"

// @func 0x009e0760 sym=_ZL11sub_09e0760PcmPKcz


// @func 0x009e0820 sym=_ZL11sub_09e0820PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09e0760, sub_09e0820)
#include <string.h>
#include "unk/startup.h"

// Defaults for the 0x110-byte options block. Offsets verified at 0x9e0940.

// @func 0x009e0940
void sub_09e0940(uint8_t* p)
{
    memset(p,0,0x110);
    *(uint32_t*)(p+4)=0x401b053a;
    *(float*)(p+8)=1;
    *(uint32_t*)(p+0xc)=10;
    *(uint32_t*)(p+0x34)=~0u;
    *(uint32_t*)(p+0x44)=1;
    *(float*)(p+0x4c)=1;
    *(float*)(p+0x74)=1;
    p[0x89]=p[0x88]=p[0x8c]=1;
    *(float*)(p+0xc4)=50;
    p[0xd0]=1;
    *(uint32_t*)(p+0xd8)=~0u;
    p[0xe5]=1;
    p[0xe9]=p[0xea]=((const uint8_t*)&g_1524a70)[0xd8]^1;
    *(float*)(p+0xfc)=1;
    p[0xe4]=1;
}

// @func 0x009e0a80
void sub_09e0a80(uint8_t* p)
{
    *(float*)(p+0)=0;
    *(float*)(p+4)=1;
    *(float*)(p+8)=0;
    p[12]=p[13]=p[14]=0;
}
