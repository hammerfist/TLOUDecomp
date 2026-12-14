// TU 163, game/ai/characters, 0x131e50..0x132020, 9 functions. pending4.
// Joel, type record 0x15786b0, parent Human (constructor 0x12e080).
#include "unk/ai-human.h"
using namespace HumanAI;
extern void* vt_14862c0[];
U32 g_15786a8;
Unk_TypeRecord g_15786b0;

// @func 0x00131e50
void* sub_0131e50(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_14862c0+2;
    return n;
}

// @func 0x00131e90
I32 sub_0131e90(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"joel",0x578b1316);
    return result;
}

// @func 0x00131ef0
void sub_0131ef0(Unk_Npc* n,void* p) { sub_012f8b0(n,p); }

// @func 0x00131f00
U32 sub_0131f00(Unk_Npc* n)
{
    U32 base=sub_00be8d0(n);
    if (at<I32>(&g_156aad0,8)<0 || sub_0810ac0().m_value==g_1647ac4.m_value) return base;
    struct List { I32 count; U32* data; };
    const U32 ids[]={0x1703d4d8,0x711936af};
    for (U32 id:ids) {
        auto row=(void*)LookupPointer(id);
        auto list=at<List*>(row,0x18);
        for (I32 i=0;i<list->count;++i)
            if (list->data[i]==base) return at<List*>(row,0x28)->data[at<I32>(&g_156aad0,8)];
    }
    return base;
}

// @func 0x00131fc0
void sub_0131fc0(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x00131fd0
void sub_0131fd0(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x00131ff0
U32 sub_0131ff0(Unk_Npc*) { return 0x578b1316; }

// @func 0x00132000
U32 sub_0132000(Unk_Npc* n)
{
    return sub_0108c90("male-buddy","character","joel");
}

// @func 0x00132020
void sub_0132020()
{
    g_15786a8=0;
    static const char type[]="Joel";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_15786b0,(void*)type,id,sub_0131e50,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_15786b0,g_1520448);
}
static struct Init163 { Init163() { sub_0132020(); } } init163;
