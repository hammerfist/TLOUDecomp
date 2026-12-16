// TU 160, game/ai/characters, 0x12cb70..0x12cd60, 13 functions. pending4.
// Tommy, type record 0x1578460, parent Human (constructor 0x12e080).
#include "unk/ai-human.h"
using namespace HumanAI;
extern void* vt_1483bb0[];
U32 g_1578458;
Unk_TypeRecord g_1578460;

// @func 0x0012cb70
void* sub_012cb70(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_1483bb0+2;
    return n;
}

// @func 0x0012cbb0
I32 sub_012cbb0(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"tommy",0x83b7e09d);
    at<U16>(n,0x43a8)=0x101;
    if (void* p=slot<void*>(at<void*>(n,0x610),0x30))
        slot<void>(p,0x1f8,0x3bf8bc80,0x15a50cea);
    configure(n,0x3e12a9ed);
    return result;
}

// @func 0x0012cc70
void sub_012cc70(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0012cc80
void sub_012cc80(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0012cca0
U32 sub_012cca0(Unk_Npc*) { return 0x83b7e09d; }

// @func 0x0012ccb0
U32 sub_012ccb0(Unk_Npc*) { return 0x1; }

// @func 0x0012ccc0
U32 sub_012ccc0(Unk_Npc*) { return 0; }

// @func 0x0012ccd0
U32 sub_012ccd0(Unk_Npc* n)
{
    if (sub_0bee150(slot<U32>(n,0x260))==0x855d0054)
        return sub_0108c90("male-buddy","character","young-tommy");
    return sub_0108c90("male-buddy","character","tommy");
}

// @func 0x0012cd20
U32 sub_012cd20(Unk_Npc* n) { return sub_0094720((Character*)n)|0x1000; }

// @func 0x0012cd30
U32 sub_012cd30(Unk_Npc*) { return 0x5; }

// @func 0x0012cd40
U32 sub_012cd40(Unk_Npc*) { return 0x2; }

// @func 0x0012cd50
bool sub_012cd50(Unk_Npc* n) { return !(at<U8>(n,0x494)&2); }

// @func 0x0012cd60
void sub_012cd60()
{
    g_1578458=0;
    static const char type[]="Tommy";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_1578460,(void*)type,id,sub_012cb70,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1578460,g_1520448);
}
static struct Init160 { Init160() { sub_012cd60(); } } init160;
