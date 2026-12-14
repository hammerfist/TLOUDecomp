// TU 167, game/ai/characters, 0x13a020..0x13a1b0, 9 functions. pending4.
// Bill, type record 0x1579220, parent Human (constructor 0x12e080).
#include "unk/ai-human.h"
using namespace HumanAI;
extern void* vt_1489d40[];
U32 g_1579218;
Unk_TypeRecord g_1579220;

// @func 0x0013a020
void* sub_013a020(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_1489d40+2;
    return n;
}

// @func 0x0013a060
I32 sub_013a060(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"bill",0xf2e3e280);
    configure(n,0xe40d52a2);
    at<U16>(n,0x43a8)=0x101;
    return result;
}

// @func 0x0013a100
void sub_013a100(Unk_Npc* n,Unk_Event* ev) { event(n,ev); }

// @func 0x0013a140
void sub_013a140(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0013a150
void sub_013a150(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0013a170
U32 sub_013a170(Unk_Npc*) { return 0xf2e3e280; }

// @func 0x0013a180
U32 sub_013a180(Unk_Npc* n)
{
    return sub_0108c90("male-buddy","character","bill");
}

// @func 0x0013a1a0
U32 sub_013a1a0(Unk_Npc* n) { return sub_0094720((Character*)n)|0x1000; }

// @func 0x0013a1b0
void sub_013a1b0()
{
    g_1579218=0;
    static const char type[]="Bill";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_1579220,(void*)type,id,sub_013a020,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1579220,g_1520448);
}
static struct Init167 { Init167() { sub_013a1b0(); } } init167;
