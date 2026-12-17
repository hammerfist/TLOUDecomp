// TU 1188, 0xa5c6e0..0xa5ca88 (6 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x00a5c6e0 sym=_ZL11sub_0a5c6e0PcmPKcz
// @func 0x00a5c7a0 sym=_ZL11sub_0a5c7a0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a5c6e0, sub_0a5c7a0)

#include "unk/ndlib-io.h"
struct Entry1188 { uint32_t key; void** value; };
struct Table1188 {
    uint32_t count;
    Entry1188* sorted;
    uint8_t reserved[12];
    int32_t capacity;
    Entry1188* hash;
};

// @func 0x00a5c8c0
void* sub_0a5c8c0(const void* ptr,uint32_t id) {
    auto t=(const Table1188*)ptr;
    if (!t->capacity) return nullptr;
    auto end=t->hash+t->capacity;
    auto p=t->hash+id%t->capacity;
    for (int pass=0;pass<2;++pass,p=t->hash)
        for (;p<end;++p) {
            if (!p->key) return nullptr;
            if (p->key==id) return p->value?*p->value:nullptr;
        }
    return nullptr;
}

// @func 0x00a5c960
void* sub_0a5c960(const void* ptr,uint32_t i) {
    auto t=(const Table1188*)ptr;
    return i<t->count?*t->sorted[int32_t(i)].value:nullptr;
}

// @func 0x00a5c980
int32_t sub_0a5c980(void* ptr,uint32_t id) {
    auto t=(Table1188*)ptr;
    uint32_t lo=0,hi=t->count-1;
    while (lo<=hi) {
        uint32_t i=(lo+hi)/2;
        if (i>=t->count) break;
        uint32_t key=t->sorted[i].key;
        if (key==id) return i;
        if (key<id) lo=i+1;
        else hi=i-1;
    }
    return -1;
}

// @func 0x00a5c9e0
void* sub_0a5c9e0(void* ptr,uint32_t type,uint32_t id) {
    auto t=(Table1188*)ptr;
    struct Record { uint8_t pad[24]; uint32_t id,type; };
    Record* found=nullptr;
    for (int i=0;i<t->capacity;++i) {
        if (!t->hash[i].value) continue;
        auto rec=(Record*)*t->hash[i].value;
        if (rec->type && rec->type==type && (id?rec->id==id:!found)) found=rec;
    }
    return found;
}
