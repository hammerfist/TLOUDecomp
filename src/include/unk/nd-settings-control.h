#pragma once
#include "unk/process.h"
#include "unk/startup.h"
#include "unk/ndlib-io.h"
#include "unk/corelib-memory.h"

using SettingBlend1377=void(*)(void*,const void*,U32,float);
struct Unk_Setting1377 {
    Unk_ProcessHandleRec* handle;
    U32 processId;
    U32 pad;
    I32 expiry;
    float blend;
    SettingBlend1377 apply;
    void* addr;
    I32 priority;
    U32 serial;
    U8 data[32];
    const void* value;
    U8 size,flags;
    U32 name;
};
struct Unk_SettingLink {
    Unk_SettingLink *next,*prev;
    Unk_Setting1377 *key,*value;
};
struct Unk_SettingHash {
    Unk_SettingLink **heads,*dead;
    U32 stride,capacity;
    Unk_SettingLink *begin,*end;
    Unk_SettingLink **array,**limit;
    U32 pad,count;
    bool ready;
};
struct Unk_SettingsControl {
    U64 live[25][128];
    void* memory;
    Unk_Setting1377* settings[25];
    I32 priorities[25];
    U32 used,max,pad;
    U64 field_6540;
    Unk_SettingHash hash;
    bool clearTimed;
    I32 highWater;
    U32 serial;
};
static_assert(sizeof(Unk_Setting1377)==0x60,"setting stride");
static_assert(__builtin_offsetof(Unk_SettingsControl,serial)==0x6598,"settings layout");
extern Unk_SettingsControl g_1a7f8a0;
extern I32 g_1a85e40;
