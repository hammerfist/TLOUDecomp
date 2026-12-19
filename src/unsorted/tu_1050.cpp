// TU 1050, 0x9acf50..0x9ad63c, 6 functions. No source path string.
// Module inferred from neighbouring ndlib/net units.
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1050.h"

// @func 0x009acf50 sym=_ZL11sub_09acf50PcmPKcz
// @func 0x009ad010 sym=_ZL11sub_09ad010PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09acf50,sub_09ad010)

// The block layout, round count and word order follow the two paths at
// 0x9ad130 and 0x9ad1b0. Initial tables remain external data references.

// @func 0x009ad130
void sub_09ad130(Unk_BlockCipher* p,uint32_t* left,uint32_t* right)
{
    // The 64-bit round index is the loop counter (cmp rax, 0x10).
    for (int64_t i=0;i<16;++i)
        Unk_Feistel::round(p,left,right,i);
    Unk_Feistel::finish(p,left,right,16,17);
}

// @func 0x009ad1b0
void sub_09ad1b0(Unk_BlockCipher* p,uint32_t* left,uint32_t* right)
{
    // The 64-bit round index is the loop counter, counting down (cmp rax, 1; jg).
    for (int64_t i=17;i>1;--i)
        Unk_Feistel::round(p,left,right,i);
    Unk_Feistel::finish(p,left,right,1,0);
}

// The caller in net-drm.cpp discards the status returned in eax.
// @func 0x009ad230
int sub_09ad230(Unk_BlockCipher* p,const char* key,uint32_t length)
{
    if (int32_t(length)>56) return -1;
    for (int i=0;i<4;++i)
        memcpy(p->boxes[i],g_1151bc0[i],sizeof(p->boxes[i]));
    memcpy(p->rounds,g_1152bc0,sizeof(p->rounds));
    if (length) {
        uint32_t index=0;
        for (auto& round:p->rounds) {
            uint32_t word=0;
            for (int i=0;i<4;++i) {
                word=(word<<8)|uint8_t(key[index]);
                if (++index==length) index=0;
            }
            round^=word;
        }
    }
    uint32_t left=0,right=0;
    for (int i=0;i<18;i+=2) {
        sub_09ad130(p,&left,&right);
        p->rounds[i]=left;
        p->rounds[i+1]=right;
    }
    for (auto& box:p->boxes) {
        for (int i=0;i<256;i+=2) {
            sub_09ad130(p,&left,&right);
            box[i]=left;
            box[i+1]=right;
        }
    }
    return 0;
}

// @func 0x009ad630
void sub_09ad630(Unk_BlockCipher* p)
{
    memset(p,0,sizeof(*p));
}
