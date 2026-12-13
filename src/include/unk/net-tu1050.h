#pragma once
#include <stdint.h>
#include <string.h>

struct Unk_BlockCipher {
    uint32_t rounds[18];
    uint32_t pad[238];
    uint32_t boxes[4][256];
};
static_assert(sizeof(Unk_BlockCipher)==0x1400,"state layout");
extern const uint32_t g_1151bc0[4][256];
extern const uint32_t g_1152bc0[18];

namespace Unk_Feistel {
inline uint32_t mix(const Unk_BlockCipher* p,uint32_t x) {
    auto& s=p->boxes;
    return ((s[0][x>>24]+s[1][(x>>16)&255])^s[2][(x>>8)&255])+s[3][x&255];
}
inline void transform(Unk_BlockCipher* p,uint32_t* left,uint32_t* right,int start,int stride) {
    int index=start;
    for (int i=0;i<16;++i,index+=stride) {
        *left^=p->rounds[index];
        *right^=mix(p,*left);
        uint32_t saved=*left;
        *left=*right;
        *right=saved;
    }
    uint32_t saved=*left;
    *left=*right;
    *right=saved^p->rounds[index];
    *left^=p->rounds[index+stride];
}
}
