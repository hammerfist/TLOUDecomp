#pragma once
// TU 427 inferred field layouts and declarations.
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/level.h"
#include "unk/startup.h"
#include "unk/dmenu.h"
#include <stdio.h>
#include <string.h>
extern U8 g_15dd368[],g_15debb0[],g_15d38c0[];
extern U32 g_15dd2c0;
extern Unk_DMenu* g_15dd2c8;
extern bool g_16f12d0;
extern const U32 g_10d5f80[];
extern const char g_10d5fcd[];
struct Unk_1568970;
extern Unk_1568970 g_1568970;
struct Unk_NetPlayerData;
void sub_09b01b0();
bool sub_09b01c0();
void sub_0394d90(void*,I32);
void sub_0395680(void*);
void* sub_0395590(void*);
void sub_039b740(void*,U32,I32);
void ProcessClanDay(void*,I32,I32);
bool sub_03c1860();
void sub_03c1950();
void sub_0310640(void*);
void sub_0310ad0(void*,U32);
void sub_030ffa0(void*);
void sub_0a30650(Unk_1568970*,U32);
void sub_03a6060(Unk_NetPlayerData*,bool);
void sub_03a7360(Unk_NetPlayerData*);
bool GiveInGameStoreCurrency(void*,U32,I32);
bool SpendInGameStoreCurrency(void*,U32,I32);
I32 GetInGameStoreCurrencyAvailable(void*,U32);
Unk_NetPlayerTracker* sub_03ecb60(void*,I32);
void sub_03cbd90(void*,Unk_NetPlayerTracker*);
I32 sub_0416760(void*,U32,U64,const U32*);
void sub_03eab30(void*,U32);
void sub_03ea8d0(void*);
void sub_03ea4c0(void*,I32,U32);
void sub_03ea9a0(void*);
void* sub_03e8200(void*,void*,U32,U32);
void sub_03bbf60(U32,bool);
bool sub_03bbf70(U32);
const char* sub_03bbf80(U32);
Unk_DMenuItem* sub_0a2d410(Unk_DMenu*,I32);
const void* LookupPointer(U32);
namespace Unk_Menu427 {
template<class T> inline T& at(void* p,int offset) { return *(T*)((U8*)p+offset); }
inline U32 id(Unk_NetPlayerTracker* t) { return (**(U32(***)(void*))t)(t); }
inline Unk_DMenuItem* item(size_t bytes=0xa0) { return (Unk_DMenuItem*)::operator new(bytes); }
inline void toggle(Unk_DMenu* menu,const char* name,int offset)
{
    auto* p=item();
    sub_0a29830(p,name,(bool*)(g_151f734+offset));
    sub_0a2dcc0(menu,p);
}
inline void command(Unk_DMenu* menu,const char* name,Unk_DMenuCallback fn,U64 data=0)
{
    auto* p=item();
    sub_0a2c830(p,name,fn,data,0);
    sub_0a2dcc0(menu,p);
}
inline Unk_DMenu* makeMenu(const char* name)
{
    auto* m=(Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(m,name,0,0);
    return m;
}
inline void attach(Unk_DMenu* menu,const char* label,Unk_DMenu* child)
{
    auto* p=item();
    sub_0a2cdc0(p,label,child,nullptr,0);
    sub_0a2dcc0(menu,p);
}
inline void separator(Unk_DMenu* menu)
{
    auto* p=item(0x90);
    sub_0a29510(p);
    sub_0a2dcc0(menu,p);
}
inline void number(Unk_DMenu* menu,const char* name,void* value,I32 high,I32 step=0,I32 fast=0,I32 low=0)
{
    auto* p=item(0xc8);
    Unk_DMenuIntPair range={low,high},steps={step,fast};
    sub_0a2aed0(p,name,(I32*)value,&range,&steps);
    sub_0a2dcc0(menu,p);
}
struct List { I32 count; const U8* rows; };
}

bool sub_0be7470(const Unk_ParserNode*);
I64 sub_0be7bb0(const Unk_ParserNode*);
void sub_0a28a30(Unk_172e1b0*,I64);

void sub_04343a0(Unk_NetPlayerTracker*,const BoundFrame*);
void sub_0438520(U32,I32);
void sub_04393f0(U32,const Unk_NetPlRecord28*);
const void* LookupPointerOrDefault(U32,const void*);
