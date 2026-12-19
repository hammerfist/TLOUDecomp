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
// One round with subkey `index`, then the halves are swapped.
inline void round(Unk_BlockCipher* p,uint32_t* left,uint32_t* right,int64_t index) {
    *left^=p->rounds[index];
    *right^=mix(p,*left);
    uint32_t saved=*left;
    *left=*right;
    *right=saved;
}
// Undo the last swap and whiten with the two remaining subkeys.
inline void finish(Unk_BlockCipher* p,uint32_t* left,uint32_t* right,int64_t rightKey,int64_t leftKey) {
    uint32_t saved=*left;
    *left=*right;
    *right=saved;
    *right^=p->rounds[rightKey];
    *left^=p->rounds[leftKey];
}
}
