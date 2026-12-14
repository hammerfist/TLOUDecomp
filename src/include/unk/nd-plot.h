#pragma once
#include "unk/ndlib-util.h"
#include "unk/ndlib-io.h"
#include "unk/render.h"
#include "unk/ai-coordinator.h"
#include "unk/startup.h"
#include <stdio.h>
#include <string.h>
extern void* g_1a7bc10[];
void sub_0ba5500(void*);
namespace Plot1404 {
struct CountRing {
    int start,write,count,pad;
    uint32_t* data;
    int capacity;
};
inline float lineHeight(float scale) {
    if (!g_1a7bc10[0]) {
        Unk_AllocContext c;
        c.field_00=19;
        PushAllocator(&c,"",0,"");
        void* obj=::operator new(48);
        sub_0ba5500(obj);
        g_1a7bc10[0]=obj;
        PopAllocator();
    }
    auto size=(uint16_t*)((uint8_t*)g_1a7bc10[0]+28);
    return (size[0]+size[1])*scale;
}
inline Unk_TextLinePrinter printer(float x,float y,float scale) {
    Unk_TextLinePrinter p={};
    p.m_enabled=1;
    __builtin_memcpy(p.pad_08+4,&x,sizeof(x));
    p.field_10=y;
    p.field_18=scale;
    return p;
}
}
