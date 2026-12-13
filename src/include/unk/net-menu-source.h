#pragma once
#include "unk/net-menu.h"
extern void* vt_014b2cf0[];
const char* sub_031e350(Unk_MenuDataSource*);
void operator delete(void*) noexcept;
struct Unk_NetMenuSource {
    void** table;
    uint32_t id, cleared;
    int key, a, b;
    void init(Unk_NetMenuEvent& ev, uint32_t code) const {
        sub_0409f90(&ev, key, a, b, code, this);
    }
};
static_assert(sizeof(Unk_NetMenuSource)==0x20, "network menu source");
