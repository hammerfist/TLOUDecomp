#pragma once
// TU 425 inferred field layouts and declarations.
#include "unk/game-net.h"
#include "unk/net-tu1037.h"
#include <stdio.h>
struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
extern U8 g_15c3240[],g_16f12f8[];
extern Unk_ArchiveMount g_1643d40;
struct Unk_LanguageManager;
extern Unk_LanguageManager g_1a89630;
struct Unk_GameData;
extern Unk_GameData g_1647420;
char* sub_0809680(Unk_GameData*);
const void* LookupPointer(U32);
I32 sub_037d860(const char*,const char*,bool,char*,void*);
I32 sub_037d3c0(const char*,const char*,const char*,void*);
void sub_0c84610(U32);
const char* sub_0c86840(const I32*);
void sub_0c84a70(const char*,...);
int sub_09a2b00(Unk_NetConfig::Config*,const char*);
struct Unk_425List { I32 count; const U8* rows; };
