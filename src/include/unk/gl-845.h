// gamelib TU 845. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include "unk/dmenu-components.h"
#include "unk/gamelib-tasks.h"
#include "unk/gamelib-script.h"
#include "unk/save.h"
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"
#include <stdio.h>
#include <string.h>

using Menu = Unk_DMenu;
using Item = Unk_DMenuItem;
using Node = Unk_TaskNode;
using Def = Unk_TaskNodeDef;
using Vec = Unk_Vec4;

extern bool g_164aa00, g_1600bf0, g_1600bf1;
extern U8 g_14e3c38[], g_14e3cd8[], g_172db10[];
extern SaveManager g_16477d0;
void sub_0a28820(int a, int b);   // empty; callers pass (0, 1) in edi/esi [V 0x830804]
void sub_0a28c60(Item*);
const char* sub_0a28cd0(const Item*);
void sub_0a29040(Item*, const char*, U64);
void sub_0a29600(Item*, const char*(*)(const Item*), U32, const char*);
void sub_0a2ce30(Item*);
Item* sub_0a2de60(Menu*, const char*, int);
I32 sub_0a2e5c0(Menu*, Item*);
void sub_0a2f2a0(Menu*, U32);
Item* sub_0a2f3e0(Menu*);
Menu* sub_0a2f410(Menu*);
void sub_0a307a0(Unk_1568970*, U8*);
void sub_0a30870(Unk_1568970*, U32);
void sub_03b4b70();
void sub_0648940();
void sub_0a501e0(Unk_LoadingHeap*);
void sub_0c84610(U32);
void sub_0c84a70(const char*, ...);
void sub_0bedc00(const char*, ...);
I32 sub_0bacdb0(U32, const char*, float);
void sub_0badcd0(Unk_WindowContext*, U32, U32, const char*, float, float, ...);
struct Unk_c6acc0_out;
bool sub_0c6acc0(Unk_c6acc0_out*);
Vec sub_0c6e230(const Vec&, const Vec&, bool);
Vec sub_0c73ed0(const Vec&, U32);
bool sub_0831680(void*, U32, void*);
bool sub_0831770(void*, U32, void*);
bool sub_0831930(void*, U32, void*);
bool sub_0832670(void*, U32, void*);
bool sub_0832700(Item*, I32);
const char* sub_0832730(const Item*);
bool sub_0832740(void*, U32, void*);
void sub_08314e0(Menu*, Def*, Node*);
