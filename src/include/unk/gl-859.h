// gamelib TU 859. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/level.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include <stdio.h>
extern U8 g_14e4470[];
extern bool g_1520750;
struct RumbleMenu {
    void* vptr;
    void* links[2];
    U32 id;
    const char* name;
    U32 flags;
    struct Entry { const char* group; const char* name; U32 id; } entries[128];
    U32 count;
    bool registered;
};
struct Unk_ScriptObserver;
void sub_0bba720(Unk_ScriptObserver*);
void sub_084b110(I32, U32, bool, float, float);
void sub_084b4c0();
I32 sub_1085e40(const char*, const char*);
I32 sub_1085e50(const char*, const char*);
void sub_0a29830(Unk_DMenuItem*, const char*, bool*);
void sub_0849fa0(RumbleMenu*, Unk_DMenu*);
