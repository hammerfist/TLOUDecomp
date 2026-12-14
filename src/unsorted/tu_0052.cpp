// TU 52. Bonuses menu and callbacks, labels from 0x108eb74.
#include "unk/game-object.h"
#include "unk/game-trophy.h"
#include "unk/level.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include <string.h>
extern U8* g_156abe0;
extern bool g_1569428,g_1569429,g_156942a;
extern I32 g_15195c0,g_15195c4,g_15195c8,g_15195cc,g_15195d0;
void sub_0068010(void*);
void sub_00683a0(void*);
void sub_0068e90(void*);
const void* sub_00690e0(void*);
void sub_03e31e0();
bool sub_0648c20(bool);
void sub_0a307a0(Unk_1568970*,U8*);
void sub_0798fb0(Level*);

// @func 0x00044350
bool sub_0044350(Unk_DMenuItem*,I32 msg) { if (msg==4) sub_00690e0(g_156abe0); return true; }

// @func 0x00044370
bool sub_0044370(Unk_DMenuItem*,I32 msg) { if (msg==4) sub_0068e90(g_156abe0); return true; }

// @func 0x00044390
bool sub_0044390(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) { sub_00683a0(g_156abe0); sub_0068010(g_156abe0); }
    return true;
}

// @func 0x000443c0
bool sub_00443c0(Unk_DMenuItem*,I32 msg) { if (msg==4) g_15686f0.sub_0031310(); return true; }

// @func 0x000443e0
bool sub_00443e0(Unk_DMenuItem*,I32 msg)
{
    if (msg==4) memset(g_15686f0.m_awarded,0,sizeof(g_15686f0.m_awarded));
    return true;
}

// @func 0x00044420
bool sub_0044420(Unk_DMenuItem*,I32 msg) { if (msg==4) g_15686f0.field_180=0; return true; }

// @func 0x00044440
bool sub_0044440(Unk_DMenuItem*,I32 msg)
{
    // Original passes g_15d1a00, zero and item+0x50. The TU419 callee is a single ret.
    if (msg==4) sub_03e31e0();
    return true;
}

// @func 0x00044460
bool sub_0044460(Unk_DMenuItem*,I32 msg)
{
    if (msg!=4) return true;
    memcpy(&g_156aad0.m_08,&g_15195c0,4);
    g_156aad0.m_0c=g_15195c4;
    memcpy(&g_156aad0.m_10,&g_15195c8,4);
    g_156aad0.m_14=g_15195cc;
    g_156aad0.m_18=g_15195d0;
    if (!sub_0648c20(true)) return true;
    auto menu=(Unk_1568970*)g_1524a70.field_20;
    sub_0a307a0(menu,0);
    sub_0a30870(menu,0);
    auto& mgr=g_1524a70.field_48;
    for (U32 i=0;i<mgr->m_numLevels;++i) {
        Level* level=mgr->m_ppLevels[i];
        if (sub_079bb70(level) && (*(U8*)level&1) && sub_079bb70(level) &&
            !strncmp(level->m_name,"char-level",10)) sub_0798fb0(level);
    }
    return true;
}

// @func 0x00044610 sym=_Z11sub_0044610P9Unk_DMenu
void sub_0044610(Unk_DMenu* parent)
{
    auto menu=(Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(menu,"Bonuses",0,0);
    auto item=[](size_t n=0xa0) { return (Unk_DMenuItem*)::operator new(n); };
    auto add=[&](const char* title,Unk_DMenuCallback fn,U64 value=0) {
        auto it=item();
        sub_0a2c830(it,title,fn,value,0);
        sub_0a2dcc0(menu,it);
    };
    auto separator=[&]() {
        auto it=item(0x90);
        sub_0a29510(it);
        sub_0a2dcc0(menu,it);
    };
    auto flag=[&](const char* title,bool* value) {
        auto it=item();
        sub_0a29830(it,title,value);
        sub_0a2dcc0(menu,it);
    };
    auto costume=[&](const char* title,I32* value,I32 last) {
        auto it=item(0xc8);
        Unk_DMenuIntPair range={-1,last},steps={0,0};
        sub_0a2aed0(it,title,value,&range,&steps);
        sub_0a2dcc0(menu,it);
    };
    add("MP Give $50",sub_0044440,50);
    add("MP Give $100",sub_0044440,100);
    add("MP Give $1,000",sub_0044440,1000);
    add("MP Give $10,000",sub_0044440,10000);
    add("MP Give $100,000",sub_0044440,100000);
    add("MP Give $1,000,000",sub_0044440,1000000);
    separator();
    add("Verify Treasures Names Unique",sub_0044350);
    separator();
    add("Give all Treasures",sub_0044370);
    separator();
    add("Remove all Treasures",sub_0044390);
    separator();
    add("Give all Medals",sub_00443c0);
    add("Remove all Medals",sub_00443e0);
    add("Remove all Medal Money",sub_0044420);
    separator();
    flag("Give All Movies",&g_1569428);
    flag("Give All Chapters",&g_1569429);
    flag("Give All Menu Features",&g_156942a);
    separator();
    flag("Enable Movie Commentary",(bool*)((U8*)g_156a488+0x33e4));
    separator();
    costume("Joel Outfit Index",&g_15195c0,7);
    costume("Joel Backpack Index",&g_15195c4,1);
    costume("Ellie Outfit Index",&g_15195c8,7);
    costume("Ellie Backpack Index",&g_15195cc,1);
    costume("Ellie Hat Index",&g_15195d0,0);
    add("Restart Task With Costumes",sub_0044460);
    auto link=item();
    sub_0a2cdc0(link,"Bonuses...",menu,nullptr,0);
    sub_0a2dcc0(parent,link);
}
