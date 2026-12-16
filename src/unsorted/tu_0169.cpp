// TU 169, game/ai/characters, 0x13a3b0..0x13a580, 8 functions. pending4.
// David, type record 0x1579350, parent Human (constructor 0x12e080).
#include "unk/ai-human.h"
using namespace HumanAI;
extern void* vt_148ba40[];
U32 g_1579348;
Unk_TypeRecord g_1579350;

// @func 0x0013a3b0
void* sub_013a3b0(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_148ba40+2;
    return n;
}

// @func 0x0013a3f0
I32 sub_013a3f0(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"david",0x10be378c);
    configure(n,0x9c1f8803);
    void* p=slot<void*>(at<void*>(n,0x610),0x30);
    if (g_1645f10.sub_07ce520(at<U8>(n,0x178),sub_0062a50()) && p)
        slot<void>(p,0x1f8,0x3bf8bc80,0x15a50cea);
    return result;
}

// @func 0x0013a4e0
void sub_013a4e0(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0013a4f0
void sub_013a4f0(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0013a510
U32 sub_013a510(Unk_Npc*) { return 0x10be378c; }

// @func 0x0013a520
U32 sub_013a520(Unk_Npc* n)
{
    if (g_1645f10.sub_07ce550(at<U8>(n,0x178),sub_0062a50()))
        return sub_0108c90("male-buddy","character","david-boss");
    return sub_0108c90("male-buddy","character","david");
}

// @func 0x0013a570
bool sub_013a570(Unk_Npc*) { return true; }   // 8-bit return (mov al, 1) [V]

// @func 0x0013a580
void sub_013a580()
{
    g_1579348=0;
    static const char type[]="David";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_1579350,(void*)type,id,sub_013a3b0,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1579350,g_1520448);
}
static struct Init169 { Init169() { sub_013a580(); } } init169;
