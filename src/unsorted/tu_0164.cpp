// TU 164, game/ai/characters, 0x1320a0..0x132d80, 11 functions. pending4.

// Sam, type record 0x1578ff0, parent Human.
#include "unk/ai-human-wet.h"
using namespace HumanAI;

extern void* vt_1487140[];
extern U8 g_1519ae0[];
U32 g_1578740;
Unk_TypeRecord g_1578ff0;


// @func 0x001320a0
void* sub_01320a0(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_1487140+2;
    at<U64>(n,0x44f0)=0;
    return n;
}

// @func 0x001320f0
I32 sub_01320f0(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"sam",0x7c49572b);
    configure(n,0xfd95c911);
    if (auto ctrl=slot<void*>(at<void*>(n,0x610),0x30))
        slot<void>(ctrl,0x1f8,0x3bf8bc80u,0xb891fdccu);
    at<U16>(n,0x43a8)=0x101;
    return result;
}

// @func 0x001321c0
void sub_01321c0(Unk_Npc* n)
{
    sub_00bee00(n);
    static WetSetup wet;
    I32 flags[]={3};
    sub_0a35dd0(g_172e520,n,15,wet.points,5,wet.segments,11,g_1519ae0,
                6,wet.emitters,(U8*)n+0x44f0,1,flags,false,true,true,true,false);
}

// @func 0x00132cb0
void sub_0132cb0(Unk_Npc* n,Unk_Event* ev) {event(n,ev);}

// @func 0x00132cf0
void sub_0132cf0(Unk_Npc* n) {sub_012e0c0(n);}

// @func 0x00132d00
void sub_0132d00(Unk_Npc* n) {sub_012e0c0(n); ::operator delete(n);}

// @func 0x00132d20
U32 sub_0132d20(Unk_Npc*) {return 0x7c49572b;}

// @func 0x00132d30
U32 sub_0132d30(Unk_Npc*) {return 5;}

// @func 0x00132d40
U32 sub_0132d40(Unk_Npc*) {return 1;}

// @func 0x00132d50
U32 sub_0132d50(Unk_Npc* n)
{
    return sub_0108c90(slot<const char*>(n,0xa80),"character","sam");
}

// @func 0x00132d80
void sub_0132d80()
{
    g_1578740=0;
    static const char type[]="Sam";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_1578ff0,(void*)type,id,sub_01320a0,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1578ff0,g_1520448);
}
static struct Init164 { Init164() {sub_0132d80();} } init164;
