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
    Slot315* find(U32 key) {
        for (auto& s:slots) if (s.key==key) return &s;
        return nullptr;
    }
};

// @func 0x0027b5d0
void sub_027b5d0(Cache315* cache) {
    for (auto& s:cache->slots) {
        s.key=~0u;
        s.mode=0;
        s.pair.valid=s.dir.valid=false;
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
    if (auto slot=cache->find(key)) {
        slot->mode=mode;
        return true;
    }
    auto slot=cache->find(~0u);
    if (!slot) return false;
    slot->key=key;
    slot->mode=mode;
    slot->pair.valid=slot->dir.valid=false;
    return true;
}

// @func 0x0027b860
bool sub_027b860(Cache315* cache,U32 key,const Pair315& pair) {
    auto slot=cache->find(key);
    if (!slot) return false;
    slot->pair.value=pair;
    slot->pair.valid=true;
    return true;
}

// @func 0x0027b8c0
bool sub_027b8c0(Cache315* cache,U32 key,const Unk_Vec4& dir) {
    auto slot=cache->find(key);
    if (!slot) return false;
    slot->dir.value=dir;
    slot->dir.valid=true;
    return true;
}

// @func 0x0027b920
U32 sub_027b920(Cache315* cache,U32 key) {
    auto slot=cache->find(key);
    return slot?slot->mode:0;
}

// @func 0x0027b970
Option315 sub_027b970(Cache315* cache,U32 key) {
    auto slot=cache->find(key);
    return slot?slot->pair:Option315{};
}

// @func 0x0027b9d0
Vector315* sub_027b9d0(Vector315* result,Cache315* cache,U32 key) {
    if (auto slot=cache->find(key)) *result=slot->dir;
    else result->valid=false;
    return result;
}
