#pragma once
#include "unk/game-net.h"
#include "unk/nd-tu-statics.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-io.h"
#include "unk/sce-net.h"
#include <string.h>
extern "C" int sprintf(char*,const char*,...);
void sub_09a2760(uint64_t*);
int sub_0991000(const char*,char*,uint64_t,bool,bool*);   // capacity is passed as 64 bits [V 0x98ea88, 0x99103d]

struct Unk_HttpCacheEntry {
    U64 key[2], digest[2];
    I32 length;
    U64 expiry;
};
struct Unk_16e5ee8 {
    char path[512];
    int capacity, count;
    Unk_HttpCacheEntry* entries;
};
static_assert(sizeof(Unk_HttpCacheEntry)==0x30, "on-disk entry");
static_assert(offsetof(Unk_16e5ee8,entries)==0x208, "cache table");
