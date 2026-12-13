#pragma once
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/startup.h"
#include "unk/save.h"
const void* LookupPointer(U32);
extern char g_15c33b0[17];
struct Unk_NetContent {
    const char* label;
    const char* display;
    const char* variant2;
    const char* variant4;
    int id;
    U8 unknown[0x14];
};
static_assert(sizeof(Unk_NetContent)==0x38, "content record stride");
struct Unk_NetContentTable {
    int count;
    const Unk_NetContent* entries;
};
inline const Unk_NetContentTable* Unk_GetContentTable()
{
    return (const Unk_NetContentTable*)LookupPointer(0x9186fdec);
}
inline int Unk_NetContentVariant()
{
    return *(int*)((U8*)sub_09b0ec0(g_1524a70.field_00)+0x1b4);
}
