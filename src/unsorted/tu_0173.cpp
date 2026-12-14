// TU 173, game/ai/characters, 0x13d2f0..0x13e010, 12 functions. pending4.
// Riley, type record 0x157a770, parent Human (constructor 0x12e080).
#include "unk/ai-human-wet.h"
using namespace HumanAI;
extern void* vt_148f638[];
U32 g_1579ec0;
Unk_TypeRecord g_157a770;

// @func 0x0013d2f0
void* sub_013d2f0(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_148f638+2;
    at<void*>(n,0x44f0)=nullptr;
    return n;
}

// @func 0x0013d340
const U32* sub_013d340(Unk_Npc*,U32* count)
{
    static const U32 indices[]={0,1,19,2,3,4,7,5,6,9,8,10,18};
    *count=13;
    return indices;
}

// @func 0x0013d350
I32 sub_013d350(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"riley",0x7a26270d);
    configure(n,0xfd95c911);
    if (void* p=slot<void*>(at<void*>(n,0x610),0x30))
        slot<void>(p,0x1f8,0x3bf8bc80,0xb891fdcc);
    const char* def=nullptr;
    auto value=slot<const char*>(info,0x28,0xfd77d45d,&def);
    if (StringToStringId(value,true)!=0x77b664ff) at<U16>(n,0x43a8)=0x101;
    return result;
}

// @func 0x0013d450
void sub_013d450(Unk_Npc* n)
{
    sub_00bee00(n);
    static WetSetup wet;
    I32 flags[]={3,-1};
    sub_0a35dd0(g_172e520,n,15,wet.points,5,wet.segments,11,g_1519d60,
                6,wet.emitters,(U8*)n+0x44f0,2,flags,false,true,true,true,false);
}

// @func 0x0013df40
void sub_013df40(Unk_Npc* n,Unk_Event* ev) { event(n,ev); }

// @func 0x0013df80
void sub_013df80(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0013df90
void sub_013df90(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0013dfb0
U32 sub_013dfb0(Unk_Npc*) { return 0x7a26270d; }

// @func 0x0013dfc0
U32 sub_013dfc0(Unk_Npc*) { return 0x3; }

// @func 0x0013dfd0
U32 sub_013dfd0(Unk_Npc*) { return 0x1; }

// @func 0x0013dfe0
U32 sub_013dfe0(Unk_Npc* n)
{
    return sub_0108c90(slot<const char*>(n,0xa80),"character","riley");
}

// @func 0x0013e010
void sub_013e010()
{
    g_1579ec0=0;
    static const char type[]="Riley";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_157a770,(void*)type,id,sub_013d2f0,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_157a770,g_1520448);
}
static struct Init173 { Init173() { sub_013e010(); } } init173;
