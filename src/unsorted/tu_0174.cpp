// TU 174, game/ai/characters, 0x13e090..0x13ed50, 11 functions. pending4.
// Henry, type record 0x157b0b0, parent Human (constructor 0x12e080).
#include "unk/ai-human-wet.h"
using namespace HumanAI;
extern void* vt_14904b8[];
U32 g_157a800;
Unk_TypeRecord g_157b0b0;

// @func 0x0013e090
void* sub_013e090(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_14904b8+2;
    at<void*>(n,0x44f0)=nullptr;
    return n;
}

// @func 0x0013e0e0
I32 sub_013e0e0(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"henry",0x8b378975);
    at<U16>(n,0x43a8)=0x101;
    if (void* p=slot<void*>(at<void*>(n,0x610),0x30))
        slot<void>(p,0x1f8,0x3bf8bc80,0x15a50cea);
    configure(n,0x5cb633a4);
    return result;
}

// @func 0x0013e1a0
void sub_013e1a0(Unk_Npc* n)
{
    sub_00bee00(n);
    static WetSetup wet;
    I32 flags[]={3};
    sub_0a35dd0(g_172e520,n,15,wet.points,5,wet.segments,11,g_1519ea0,
                6,wet.emitters,(U8*)n+0x44f0,1,flags,false,true,true,true,false);
}

// @func 0x0013ec90
void sub_013ec90(Unk_Npc* n,Unk_Event* ev) { event(n,ev); }

// @func 0x0013ecd0
void sub_013ecd0(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0013ece0
void sub_013ece0(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0013ed00
U32 sub_013ed00(Unk_Npc*) { return 0x8b378975; }

// @func 0x0013ed10
U32 sub_013ed10(Unk_Npc*) { return 0x4; }

// @func 0x0013ed20
U32 sub_013ed20(Unk_Npc*) { return 0x1; }

// @func 0x0013ed30
U32 sub_013ed30(Unk_Npc* n)
{
    return sub_0108c90("male-buddy","character","henry");
}

// @func 0x0013ed50
void sub_013ed50()
{
    g_157a800=0;
    static const char type[]="Henry";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_157b0b0,(void*)type,id,sub_013e090,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_157b0b0,g_1520448);
}
static struct Init174 { Init174() { sub_013ed50(); } } init174;
