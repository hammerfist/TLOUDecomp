// TU 170, game/ai/characters, 0x13a600..0x13a750, 7 functions. pending4.
// Marlene, type record 0x15793e8, parent Human (constructor 0x12e080).
#include "unk/ai-human.h"
using namespace HumanAI;
extern void* vt_148c8c0[];
U32 g_15793e0;
Unk_TypeRecord g_15793e8;

// @func 0x0013a600
void* sub_013a600(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_148c8c0+2;
    return n;
}

// @func 0x0013a640
I32 sub_013a640(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"marlene",0xaeac5744);
    at<U16>(n,0x43a8)=0x101;
    configure(n,0x1517e20f,true);
    return result;
}

// @func 0x0013a6e0
void sub_013a6e0(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0013a6f0
void sub_013a6f0(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0013a710
U32 sub_013a710(Unk_Npc*) { return 0xaeac5744; }

// @func 0x0013a720
U32 sub_013a720(Unk_Npc* n)
{
    return sub_0108c90(slot<const char*>(n,0xa80),"character","marlene");
}

// @func 0x0013a750
void sub_013a750()
{
    g_15793e0=0;
    static const char type[]="Marlene";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_15793e8,(void*)type,id,sub_013a600,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15793e8,g_1520448);
}
static struct Init170 { Init170() { sub_013a750(); } } init170;
