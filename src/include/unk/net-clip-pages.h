// TU 406. Inferred clip-page data types for net8. Offsets verified from CUSA00552.
#pragma once
#include "unk/game-menu.h"
#include "unk/net-player-tracker.h"
#include "unk/script.h"
#include "unk/text.h"
#include "unk/assert.h"

#define CLIP_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-clip-pages.cpp"
extern U8 g_15d1a01;
extern I32 g_1590210,g_15d1a04,g_15d1a08,g_15d1a0c,g_15d1a10,g_15d1a14;
extern I32 g_159b680;
I32 GetBoosterInventory(void*,U32);
I32 sub_038a870(U32);
const Unk_NetSelectionTable* sub_038a840(I32);
namespace Unk_Clip {
template<class T> inline T& at(void* p,size_t offset)
{
    return *(T*)((U8*)p+offset);
}
template<class T> inline const T& at(const void* p,size_t offset)
{
    return *(const T*)((const U8*)p+offset);
}
struct List { I32 count; U8* data; };
inline I32 clampIndex(I32 index,I32 count)
{
    if (index<0)
        index = 0;
    return index<count ? index : count-1;
}
inline void* lookup(U32 key)
{
    return (void*)sub_0bc4d50(key,0x4240ef2e,nullptr);
}
inline void* booster(U32 key)
{
    return sub_04034a0(g_15dd368,key);
}
inline void* player(I32 index)
{
    return (U8*)g_15c1f80+index*0xf170;
}
inline void fade(Unk_MenuDrawItem* item,float alpha)
{
    Unk_MenuColorXform text;
    text.m[4] = alpha;
    sub_031ac90(&item->m_textColor,&text);
    Unk_MenuColorXform color;
    color.m[4] = alpha;
    sub_031ac90(&item->m_color,&color);
}
}
struct Unk_NetPlayerData;
void sub_03a7210(Unk_NetPlayerData*,I32,U32,I32);
bool sub_0406d00(void*,I32,U32,I32);
bool sub_0406e30(void*,I32,U32);
bool sub_04061b0(void*,I32,void*);
void sub_0406b90(void*,I32,U32);
#include <math.h>
#include "unk/sce-net.h"
#include <string.h>
namespace Unk_Matchmaking { struct Vote; }
void sub_03c8360(Unk_Matchmaking::Vote*,I32);
extern U8 g_15c34c8[];
Unk_MenuRect sub_0304310(const Unk_MenuRect&,const Unk_MenuRect&,float);
using Unk_NotificationCallback = U64 (*)(I32);
struct Unk_Notification {
    Unk_NotificationCallback getIcon;
    I32 index;
    char text[128];
};
static_assert(sizeof(Unk_Notification)==0x90,"notification stride");
extern Unk_Notification g_159b6d0[8];
extern I32 g_159b6c0,g_159b6c4,g_151dc10;
namespace Unk_Clip {
inline I32 frame() { return at<I32>(g_156a480,0x130); }
inline float saturate(float t) { return t<=1.0f ? (t<0 ? 0 : t) : 1.0f; }
inline void* setting(U32 id)
{
    return LookupPointerOrDefault(id,(void*)nullptr);
}
}
// Shared class declaration from TU 421, net-menu-host.cpp.
struct Unk_NetMenuMapInfo   // 0x18 bytes
{
    const U32* m_pMap;               // +0x00 [V]
    U8         m_numVariations;      // +0x08 [V]
    U8         m_variations[0xf];    // +0x09 [V] rows of the game table, at most 8 used

    void Set(U32 gameType, U32 mapId);
};

struct Unk_NetMenuGameTypeInfo   // 0x308 bytes
{
    U32                m_gameType;        // +0x00 [V]
    U8                 m_numMapInfos;     // +0x04 [V]
    Unk_NetMenuMapInfo m_mapInfos[0x20];  // +0x08 [V]

    Unk_NetMenuGameTypeInfo() : m_numMapInfos(0) {}
    void Set(U32 gameType);
};

struct Unk_NetMenuHost
{
    enum { kMaxGameTypeInfos = 10, kMaxMapsPerGameType = 0x20, kMaxVariationsPerMap = 8 };

    U32                     m_numGameTypeInfos;   // +0x00 [V] byte accesses; the initialiser clears a dword
    Unk_NetMenuGameTypeInfo m_gameTypeInfos[kMaxGameTypeInfos];   // +0x08 [V]

    Unk_NetMenuHost() : m_numGameTypeInfos(0) {}
    U8& Num() { return *(U8*)&m_numGameTypeInfos; }

    void Refresh();
    I32  GetGameTypeIndex();
    I32  GetMapIndex();
    I32  sub_03e6a00();
    void SelectGameType(I32 index);
    void SelectMap(I32 index);
    void SelectVariation(I32 index);
};

extern U8 g_15d1a58[];
extern Unk_NetMenuHost* g_1512dd0;
extern float g_15c37a8,g_15c37ac;
extern I32 g_159bb50,g_15c3814;
struct Unk_NetTip;
struct Unk_NetTipFrame;
Unk_NetTipFrame* sub_040e750(Unk_NetTip**);
float sub_040e720();
void sub_040ee00(const I32*);
void sub_03bbcc0(void*,I32);
U32 sub_03bbdf0(void*);
float sub_03c6410();
struct Unk_ProductConfig* sub_09b0ec0(Unk_GameIface*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
bool sub_039f070(void*,Unk_MenuDrawItem*,I32,I32);
namespace Unk_Clip {
inline const char* text(U32 id)
{
    return sub_0be50f0(&g_1a89460,id);
}
inline bool hasFlag()
{
    return (at<U8>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8)!=0;
}
inline void selectMap(const U32* map,I32 index)
{
    sub_03bbcc0(g_15c3398,0);
    if (map[8] && (sub_03bbdf0(g_15c3398)&map[8])!=map[8] && !hasFlag()) {
        if (I32(g_151c030.sub_09a0c60())>1 || sub_03c1860() || map[8]!=8)
            return;
        if (!hasFlag()) {
            char product[] = "THELASTOFUSDLC04";
            if (!sub_09958b0(&g_1520b80,product,0))
                sub_030f5f0(g_158d680,0x310c1d9f,sub_040ee00,nullptr);
            return;
        }
    }
    ((Unk_NetMenuHost*)g_15d1a58)->SelectMap(index);
    sub_030fcc0(g_158d680,false);
}
inline void image(Unk_MenuDrawItem* item,const char* path)
{
    item->m_30 = U64(g_16e6300.sub_0994640(path));
    if (item->m_30)
        item->m_tex = sub_0af54e0(0xf518a1aa,0);
}
inline const U32* currentMap()
{
    I32 state = at<I32>(g_15dee08,0x4a8);
    if (state==2 || (state==1 && at<I32>(g_15dee08,0x138)>=2))
        return sub_03fafe0(g_15d5d40);
    return nullptr;
}
}
const char* sub_04052b0(void*,void*,U32);
void sub_0403530(void*,U32,U32,U32,I32,I32);
void sub_0405470(void*,U32);
namespace Unk_Clip {
inline void tint(Unk_MenuDrawItem* item,float r,float g,float b)
{
    item->m_color.m[1] = r;
    item->m_color.m[2] = g;
    item->m_color.m[3] = b;
}
}
#include <stdio.h>
void* sub_0309370(const void*);
const char* sub_040c0f0(const char*);
namespace Unk_Clip {
inline Unk_HudTexRef icon(void* entry,U32 level)
{
    auto ref = sub_0403820(g_15dd368,entry,level);
    return {{U64(ref.m_pIcon)},U32(ref.m_index)};
}
inline void pageAction(U32 id)
{
    void* page = sub_0309370(g_158d680);
    at<void(*)(void*,U32)>(at<void*>(page,0),0xa0)(page,id);
}
}
class Control;
Control* sub_0304270();
namespace Unk_Clip {
inline void red(Unk_MenuDrawItem* item)
{
    item->m_textColor.m[1] = 1;
    item->m_textColor.m[2] = item->m_textColor.m[3] = 0;
}
inline void pulse(Unk_MenuDrawItem* item,I32 index)
{
    item->m_text = "!";
    auto copy = item->m_textColor;
    item->m_textColor = sub_039ef00(&copy,float(index),1.1f);
    Unk_MenuColorXform x;
    x.m[0] = 2;
    x.m[9] = 8;
    sub_031ac90(&item->m_textColor,&x);
}
}
U32 sub_02f6c20(const void*);
void* sub_0407390(void*,I32,U32,I32);
namespace Unk_Clip {
inline void dim(Unk_MenuDrawItem* item)
{
    for (I32 i=1; i<=3; ++i)
        item->m_color.m[i] *= 0.5f;
}
inline void lockedIcon(Unk_MenuDrawItem* item)
{
    if (void* material=(void*)LookupPointer(0xb2861d7e))
        item->m_tex = sub_0af6800(material);
}
inline const char* number(U32 id,I32 a,I32 b)
{
    char label[128];
    sub_0be5380(&g_1a89460,label,sizeof label,id,a,b);
    return sub_031e190("%s",label);
}
}
extern U8 g_15c3823;
bool sub_0309890(void*,U32,U32,U32,U32,U32,U32);
void sub_0406a30(void*,I32,U32,I32);
namespace Unk_Clip {
inline void lockedChoice(U32 id)
{
    void* data = sub_0405e90(g_15dd3b0,id,0);
    if (data) {
        I32 productId = -1;
        auto* list = at<List*>(data,0x18);
        for (I32 i=0; i<list->count; ++i) {
            if (at<I32>(list->data,i*12)==4) {
                productId = at<I32>(list->data,i*12+8);
                break;
            }
        }
        auto* product = sub_03bbe80(g_15c3398,productId);
        if (product) {
            if (I32(g_151c030.sub_09a0c60())>1 || sub_03c1860())
                return;
            if (sub_03b42a0())
                sub_0309890(g_158d680,0x10ed00db,0xc6467f2d,0,0,0,0);
            else if (!sub_09958b0(&g_1520b80,product,0))
                sub_030f5f0(g_158d680,0x310c1d9f,sub_040ee00,nullptr);
            return;
        }
    }
    sub_030f3a0(9);
}
}

void* sub_039ccf0();
U32 sub_039cd50(void* row,I32 slot);
I32 sub_039cd70(void* row,I32 slot);
Unk_HudTexRef sub_039cd90(U32 key);
float sub_039ce20(U32 key);
void* sub_039cea0(U32 id,U32 variant);
void sub_039cf20(U32 message,Unk_MenuDrawItem* item,I32 slot);
U32 sub_039d170(I32 screen,I32 loadout,I32 slot);
U32 sub_039d190(I32 slot);
void* sub_039d230(I32 screen,I32 loadout,U32 kind);
void* sub_039d280(U32 kind);
bool sub_039d350(U32 slot,I32* kind);
I32 sub_039d380(U32 slot);
I32 sub_039d3e0();
void* sub_039d460(U32 slot,I32 index,I32* kind);
void* sub_039d4c0(I32 choice,I32* inventory);
const Unk_NetSelectionTable::Row* sub_039d570(U32 slot,I32 index);
const Unk_NetWeaponDef* sub_039d630(U32 slot,I32 index,I32 level,U32* id);
I32 sub_039d740(U32 slot,U32 id);
I32 sub_039d830(U32 slot,I32 index,I32 level);
I32 sub_039d9a0(I32 screen,I32 loadout,U32 slot);
I32 sub_039da30(U32 slot);
I32 sub_039db30(I32 screen,I32 loadout,U32 slot);
I32 sub_039dca0(U32 slot,I32 index);
bool sub_039dda0(I32 screen,U32 slot,I32 index,I32 level);
bool sub_039df40(I32 screen,U32 slot,I32 index,I32 level);
bool sub_039e0b0(I32 screen,U32 slot,I32 index,I32 level);
bool sub_039e210(I32 screen,U32 slot,I32 index);
void sub_039e340();
I32 sub_039e4e0();
I32 sub_039e710(I32 screen);
void sub_039e840(I32 screen);
I32 sub_039e860(I32 screen,I32 loadout);
bool sub_039e920(I32 screen,I32 loadout,U32 slot,I32 cost);
bool sub_039ea00(U32 id,I32 screen,I32 loadout,I32 except);
U32 sub_039eb80(U32 slot,I32 index,I32 level);
void sub_039ec10();
void* sub_039ed00();
I32 sub_039ee40();
const char* sub_039ee60(I32 index);
I32 sub_039eec0(I32 index);
Unk_MenuColorXform sub_039ef00(const Unk_MenuColorXform* src,float offset,float scale);
bool sub_039f070(void* event,Unk_MenuDrawItem* item,I32 index,I32 action);
void sub_03a40a0(U32 event,Unk_MenuDrawItem* item,I32 index,I32 action,I64* result);
void sub_03a4450();
void sub_03a4460(const char* text,Unk_NotificationCallback callback,I32 index);
float sub_03a4520();
Unk_HudVec2 sub_03a4600();
const char* sub_03a4730();
U64 sub_03a4760();
void sub_03a47a0();
bool sub_03a4810(void* event,Unk_MenuDrawItem* item);
I32 sub_03a4d10();
const U32* sub_03a4d50(I32 index);
void sub_03a4dc0(void* event);
namespace Unk_Clip {
inline const U32* choice(U32 slot,I32 index,I32 level)
{
    if (level<0)
        return nullptr;
    I32 kind;
    if (auto* data=sub_039d460(slot,index,&kind))
        return U32(level)<at<U32>(data,8) ? (const U32*)data : nullptr;
    auto* row = sub_039d570(slot,index);
    return row && level<row->count ? (const U32*)(row->data+level*0x2c) : nullptr;
}
}
