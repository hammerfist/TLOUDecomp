// TU 168, game/ai/characters, 0x13a230..0x13a330, 7 functions. pending4.
// Robert, type record 0x15792b8, parent Human (constructor 0x12e080).
#include "unk/ai-human.h"
using namespace HumanAI;
extern void* vt_148abc0[];
U32 g_15792b0;
Unk_TypeRecord g_15792b8;

// @func 0x0013a230
void* sub_013a230(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_148abc0+2;
    return n;
}

// @func 0x0013a270
I32 sub_013a270(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"robert",0x69e101c4);
    return result;
}

// @func 0x0013a2d0
void sub_013a2d0(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0013a2e0
void sub_013a2e0(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0013a300
U32 sub_013a300(Unk_Npc*) { return 0x69e101c4; }

// @func 0x0013a310
U32 sub_013a310(Unk_Npc* n)
{
    return sub_0108c90("male-buddy","character","robert");
}

// @func 0x0013a330
void sub_013a330()
{
    g_15792b0=0;
    static const char type[]="Robert";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_15792b8,(void*)type,id,sub_013a230,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15792b8,g_1520448);
}
static struct Init168 { Init168() { sub_013a330(); } } init168;
