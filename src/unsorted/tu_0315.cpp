// Original path absent. game/anim from string-content
// TU 315, 0x027b5d0..0x027ba35, 8 pending functions. Reconstructed by pending9.
// INFERRED field roles, external prototypes and class layouts unless noted.
#include "unk/anim-state-slots.h"

struct Pair315 { float x,y; };
struct Option315 { Pair315 value; bool valid; };
struct Vector315 { Unk_Vec4 value; bool valid; };
struct Slot315 { U32 key,mode; Option315 pair; Vector315 dir; };
static_assert(sizeof(Slot315)==64,"animation slot stride");
struct Cache315 {
    Slot315 slots[6];
    int index(U32 key) {
        for (int i=0;i<6;i++) if (slots[i].key==key) return i;
        return -1;
    }
    Slot315* find(U32 key) {
        for (auto& s:slots) if (s.key==key) return &s;
        return nullptr;
    }
};

// @func 0x0027b5d0
void sub_027b5d0(Cache315* cache) {
    // Q14: two passes, as in the image (all valid flags are cleared before any key/mode store).
    for (auto& s:cache->slots) {
        s.pair.valid=false;
        s.dir.valid=false;
    }
    for (auto& s:cache->slots) {
        s.key=~0u;
        s.mode=0;
    }
}

// @func 0x0027b680
void sub_027b680(Cache315* cache,Unk_AnimStateLayer* layer) {
    for (auto& s:cache->slots) if (s.key!=~0u && !sub_09cdf30(layer,s.key)) {
        s.key=~0u;
        s.mode=0;
    }
}

// @func 0x0027b760
bool sub_027b760(Cache315* cache,U32 key,U32 mode) {
    int i=cache->index(key);
    if (i>=0) {
        cache->slots[i].mode=mode;
        return true;
    }
    for (i=0;i<6;i++) {
        if (cache->slots[i].key==~0u) {
            cache->slots[i].key=key;
            break;
        }
    }
    if (i==6) return false;
    cache->slots[i].mode=mode;
    cache->slots[i].pair.valid=cache->slots[i].dir.valid=false;
    return true;
}

// @func 0x0027b860
bool sub_027b860(Cache315* cache,U32 key,const Pair315& pair) {
    int i=cache->index(key);
    if (i<0) return false;
    cache->slots[i].pair.value=pair;
    cache->slots[i].pair.valid=true;
    return true;
}

// @func 0x0027b8c0
bool sub_027b8c0(Cache315* cache,U32 key,const Unk_Vec4& dir) {
    int i=cache->index(key);
    if (i<0) return false;
    cache->slots[i].dir.value=dir;
    cache->slots[i].dir.valid=true;
    return true;
}

// @func 0x0027b920
U32 sub_027b920(Cache315* cache,U32 key) {
    int i=cache->index(key);
    return i<0?0:cache->slots[i].mode;
}

// @func 0x0027b970
Option315 sub_027b970(Cache315* cache,U32 key) {
    int i=cache->index(key);
    if (i>=0) return cache->slots[i].pair;
    Option315 none;   // value left unset, as in the image (only the flag is written)
    none.valid=false;
    return none;
}

// @func 0x0027b9d0
Vector315* sub_027b9d0(Vector315* result,Cache315* cache,U32 key) {
    int i=cache->index(key);
    if (i>=0) *result=cache->slots[i].dir;
    else result->valid=false;
    return result;
}
