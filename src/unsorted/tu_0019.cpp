#include "unk/process.h"
struct Entry19 {
    U32 stamp,pad;
    U64 links[3];
    U8 rest[0x68-32];
};
struct Table19 { Entry19 items[16]; I32 count; };
static_assert(sizeof(Entry19)==0x68,"vox stride");
extern U32 g_1568000;
extern Table19 g_1568008;
void sub_001f170(void*,U32);
// Retail callback is a single ret. Keep the existing vox call-site declaration.

// @func 0x00030100
void sub_0030100(...) {}

// @func 0x00030110
void sub_0030110(void* records,U32 delta) {
    auto t=(Table19*)records;
    for(int i=0;i<t->count;i++) if(t->items[i].stamp) t->items[i].stamp+=delta;
}

// @func 0x00030160
void sub_0030160(void* records,I64 delta,U64 low,U64 high) {
    auto t=(Table19*)records;
    for(int i=0;i<t->count;i++) {
        auto fix=[&](U64& value){ if(value && value>=low && value<high) value+=delta; };
        auto& e=t->items[i];
        fix(e.links[2]);
        fix(e.links[0]);
        fix(e.links[1]);
    }
}

// @func 0x000301d0
void sub_00301d0(void* records,U32 character) {
    auto t=(Table19*)records;
    for(int i=0;i<t->count;i++) sub_001f170(t->items[i].links,character);
}

// @func 0x00030230
void sub_0030230(void*) {} // bare ret

// @func 0x00030240
void sub_0030240() {
    g_1568000=0;
    for(auto& e:g_1568008.items) {
        auto p=(U8*)&e;
        // Q14: one store per statement, in the image's order +0x40, +0x48, +0x58, +0x60.
        *(U64*)(p+0x40)=0;
        *(U32*)(p+0x48)=0;
        *(U64*)(p+0x58)=0;
        *(U32*)(p+0x60)=0;
    }
    g_1568008.count=0;
}
