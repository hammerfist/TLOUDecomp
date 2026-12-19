// TU 76. Quick Menu and switch callbacks. The observer retains two
// parallel menu tables (+0x1030 and +0x1230), terminated by a zero entry.
#include "unk/game-object.h"
#include "unk/dmenu.h"
#include "unk/level.h"
#include "unk/ndlib-util.h"
#include "unk/corelib-memory.h"
#include "unk/script.h"

extern U8 g_15f5110[],g_15f90b8[],g_1525030[],g_1526120[],g_16982c0[],g_15ff120[];
extern void* const g_147baa0[];
void sub_0c84640(const char*,...);
void sub_0a28a30(Unk_172e1b0*,I64);
void sub_0a2f440(void*,const char*,U32,U32);
void sub_0a2f5e0(void*,Unk_DMenu*);
void sub_0bcb980(U8*,const U8*);
void sub_0ae52f0();
void sub_0ae3480(Unk_DMenu*);
void sub_06f8b40();
void sub_051abd0(Unk_DMenu*);
Unk_DMenu* sub_0009af0();
Unk_DMenuItem* sub_05190f0();
Unk_DMenuItem* sub_0519690();
Unk_DMenuItem* sub_0519c90(const char*);
bool sub_0041a20(Unk_DMenuItem*,I32);
bool sub_0041a90(Unk_DMenuItem*,I32);
struct Unk_TaskNode;
Unk_TaskNode* sub_0646f90();
void sub_0836c10(Unk_TaskNode*);
struct Unk_Joypad;
void sub_0a44510(Unk_Joypad*,U32);
struct Scheme76 {const char* name;U32 id;};
struct Unk_6f760 {
    void* const* table;
    void* next;
    void* prev;
    U32 key;
    const char* file;
    U32 line;
    char names[32][128];
    U32 count;
    Scheme76 entries[2][32];
    U8 dirty;
};
static_assert(__builtin_offsetof(Unk_6f760,dirty)==0x1430,"observer flags");
Unk_6f760 g_156aee8;
U8 g_156c320[9];
bool g_156aee1;
namespace {
template<class T> T& field76(void* p,int n) {return *(T*)((U8*)p+n);}
void refresh76(int offset)
{
    auto flag=g_15f5110+offset;
    sub_0bcb980(flag,flag);
}
void reset76(Unk_6f760* p)
{
    __builtin_memset(p->names,0,sizeof(p->names));
    p->count=0;
    for(auto& bank:p->entries)
        for(auto& entry:bank) {
            entry.name=nullptr;
            entry.id=0;
        }
    p->dirty=false;
}
}

// @func 0x0006ef80
static bool sub_006ef80(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) {
        bool on=g_156aee1=!g_156aee1;
        g_15f5110[0x38]=g_15f5110[0x74]=!on;
        g_15f5110[0x71]=g_15f5110[0x39]=on;
        refresh76(0x71);
        refresh76(0x39);
        auto cfg=(U8*)g_156a488;
        cfg[0x2e85]=cfg[0x2e87]=cfg[0x2ecc]=on;
        g_1525030[0x32]=on;
        g_15f90b8[1]=g_15f90b8[5]=!on;
        g_181a770[0x408]=on;
    }
    return g_156aee1;
}

// @func 0x0006f030
void sub_006f030(Unk_6f760*) {} // observer non-deleting destructor, ret

// @func 0x0006f040
void sub_006f040() {sub_0bba720((Unk_ScriptObserver*)&g_156aee8);}

// @func 0x0006f050
static bool sub_006f050(Unk_DMenuItem*,I32 msg)
{
    auto& on=g_181a770[0x74b];
    if(msg==4) on^=1;
    else if(msg==7) sub_0a28a30(&g_172e1b0,on);
    else if(msg==6) {
        if(sub_0be7470(g_172e3b8)) on=sub_0be7bb0(g_172e3b8)!=0;
    } else return on;
    g_181a770[0x20c]=g_181a770[0x153]=!on;
    g_181a770[0x6ea]=0;
    if(on) sub_0ae52f0();
    g_181a770[0x30]=g_181a770[0x3a8]=on;
    g_181a770[0xed]=!on;
    g_1526120[0xa6]=g_16982c0[0x5da]=g_15f5110[0x68]=on;
    return on;
}

// @func 0x0006f760
void sub_006f760(Unk_6f760* p)
{
    p->table=g_147baa0+2;
    p->next=p->prev=nullptr;
    p->key=0xcb2e8080;
    p->file="";
    p->line=0;
    reset76(p);
}

// @func 0x0006fd50
void sub_006fd50(Unk_6f760* p) {operator delete(p);}

// @func 0x0006fd60
void sub_006fd60(Unk_6f760* p,U32,U32 id)
{
    if(p->dirty) reset76(p);
    if(p->count<31) {
        U32 i=p->count;
        p->names[i][0]=0;
        for(auto& bank:p->entries) {
            bank[i].name=p->names[i];
            bank[i].id=id;
        }
        ++p->count;
    } else {
        sub_0c84610(3);
        sub_0c84640("Too many joypad schemes! Ask a programmer to increase kMaxSchemes in quickmenu.cpp.\n");
    }
}

// @func 0x0006fe50
void sub_006fe50(Unk_6f760* p,U32 id)
{
    if(id==0x5df26eaf) {
        p->dirty=true;
        if(g_172e1a0) g_172e1a0->vf_20();
    }
}

// @func 0x0006fe80
static bool sub_006fe80(Unk_DMenuItem*,I32 msg)
{
    auto saved=g_156c320;
    if(msg!=4) return *saved!=0;
    auto flags=g_15f5110;
    auto& hud=field76<U32>(g_15ff120,0x18);
    auto& setting=field76<U32>(g_156a488,0x2eb0);
    if(*saved) {
        flags[0x71]=saved[1];flags[0x39]=saved[2];flags[0x3a]=saved[3];
        setting=saved[7];
        flags[0xba]=saved[8];
        hud=(hud&~0x484u)|(saved[4]<<7)|(saved[5]<<2)|(saved[6]<<10);
    } else {
        saved[1]=flags[0x71];saved[2]=flags[0x39];saved[3]=flags[0x3a];
        saved[4]=(hud>>7)&1;saved[5]=(hud>>2)&1;saved[6]=(hud>>10)&1;
        saved[7]=setting!=0;saved[8]=flags[0xba];
        flags[0xba]=setting=0;
        flags[0x71]=flags[0x39]=flags[0x3a]=1;
        hud&=~0x484u;
    }
    refresh76(0x71);refresh76(0x39);refresh76(0x3a);
    *saved^=1;
    return true;
}

// @func 0x00070020
static U32 sub_0070020(Unk_DMenuItem*,I32 msg,U32 id)
{
    if(msg==4)
        for(int i=0;i<3;i++) sub_0a44510((Unk_Joypad*)((U8*)g_156a480+0x830+0x620*i),id);
    return field76<U32>(g_156a480,0xfd0);
}

// @func 0x00070080
static U32 sub_0070080(Unk_DMenuItem*,I32 msg,U32 id)
{
    if(msg==4)
        for(int i=0;i<3;i++) sub_0a44510((Unk_Joypad*)((U8*)g_156a480+0xb40+0x620*i),id);
    return field76<U32>(g_156a480,0x12e0);
}

// @func 0x000700e0
static bool sub_00700e0(Unk_DMenuItem*,I32 msg)
{
    if(msg==4) if(auto node=sub_0646f90()) sub_0836c10(node);
    return false;
}

// @func 0x00070100
void sub_0070100() {sub_006f760(&g_156aee8);g_156c320[0]=0;}

// @func 0x0006f220
static void sub_006f220(Unk_DMenu* m)
{
    sub_051abd0(m);
    auto make=[](int size) {return (Unk_DMenuItem*)operator new(size);};
    auto append=[m](Unk_DMenuItem* item) {sub_0a2dcc0(m,item);};
    auto toggle=[&](const char* title,Unk_DMenuCallback fn,void* data) {
        auto item=make(0xa0);
        sub_0a29930(item,title,fn,(U64)data,0);
        append(item);
    };
    auto option=[&](const char* title,int offset) {
        auto item=make(0xa0);
        sub_0a29830(item,title,(bool*)((U8*)g_156a488+offset));
        append(item);
    };
    auto sep=[&]() {auto item=make(0x90);sub_0a29510(item);append(item);};
    auto memory=sub_0009af0();
    auto link=make(0xa0);
    sub_0a2cdc0(link,"Memory...",memory,nullptr,0);
    append(link);
    toggle("Reset Actors",sub_0041a20,nullptr);
    toggle("Reload Actors",sub_0041a90,nullptr);
    toggle("Invincible Player",sub_0a31880,g_15f5110+0x71);
    toggle("  No Hit Reactions When Invincible",sub_0a298a0,g_15f5110+0x72);
    toggle("  No Splatter When Invincible",sub_0a298a0,g_15f5110+0x73);
    toggle("Infinite Ammo",sub_0a31880,g_15f5110+0x39);
    toggle("No Reload",sub_0a31880,g_15f5110+0x3a);
    toggle("Screenshot Mode",sub_006ef80,nullptr);
    append(sub_05190f0());
    append(sub_0519c90("Player Weapon Upgrades..."));
    append(sub_0519690());
    toggle("Targeting Flip X",sub_0a317e0,(U8*)g_156a488+0x33e8);
    toggle("Targeting Flip Y",sub_0a317e0,(U8*)g_156a488+0x33f0);
    toggle("Camera Flip X",sub_0a317e0,(U8*)g_156a488+0x2f38);
    toggle("Camera Flip Y",sub_0a317e0,(U8*)g_156a488+0x2f40);
    option("Super Pause",0x33da);
    toggle("Designer Mode",sub_006f050,nullptr);
    toggle("Enable Demo Mode",sub_006fe80,nullptr);
    option("Enable Japan Mode",0x33db);
    option("Enable Europe Mode",0x33dc);
    for(int i=0;i<2;i++) {
        auto item=make(0xc0);
        sub_0a29d30(item,i?"Joypad Scheme 2":"Joypad Scheme 1",g_156aee8.entries[i],
                    (Unk_DMenuCallback)(i?sub_0070080:sub_0070020),0,0,0);
        append(item);
    }
    sep();
    auto exit=make(0xa0);
    sub_0a2c830(exit,"Exit to Main Menu",sub_00700e0,0,0);
    append(exit);
    sub_06f8b40();
    sep();
    sub_0ae3480(m);
}

// @func 0x0006f180
void sub_006f180()
{
    Unk_AllocContext ctx={0x3b};
    PushAllocator(&ctx,"",0,"");
    auto controller=operator new(0x2d8);
    sub_0a2f440(controller,"Quick Menu",0,0);
    g_172e1a0=(Unk_DMenuNode*)controller;
    auto menu=(Unk_DMenu*)operator new(0xb0);
    sub_0a2d900(menu,"Quick Menu",0,0);
    sub_006f220(menu);
    field76<void(*)(Unk_DMenu*)>(menu,0x68)=sub_006f220;
    sub_0a2f5e0(g_172e1a0,menu);
    PopAllocator();
}
