// TU 172, game/ai/characters, 0x13d160..0x13d270, 7 functions. pending4.
// Maria, type record 0x1579e28, parent Human (constructor 0x12e080).
#include "unk/ai-human.h"
using namespace HumanAI;
extern void* vt_148e7b8[];
U32 g_1579e20;
Unk_TypeRecord g_1579e28;

// @func 0x0013d160
void* sub_013d160(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_148e7b8+2;
    return n;
}

// @func 0x0013d1a0
I32 sub_013d1a0(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"maria",0x8fd8e70);
    return result;
}

// @func 0x0013d200
void sub_013d200(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0013d210
void sub_013d210(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0013d230
U32 sub_013d230(Unk_Npc*) { return 0x8fd8e70; }

// @func 0x0013d240
U32 sub_013d240(Unk_Npc* n)
{
    return sub_0108c90(slot<const char*>(n,0xa80),"character","maria");
}

// @func 0x0013d270
void sub_013d270()
{
    g_1579e20=0;
    static const char type[]="Maria";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_1579e28,(void*)type,id,sub_013d160,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1579e28,g_1520448);
}
static struct Init172 { Init172() { sub_013d270(); } } init172;
