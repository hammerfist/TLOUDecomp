// TU 175, game/ai/characters, 0x13edd0..0x13fb60, 13 functions. pending4.
// Tess, type record 0x157b9f0, parent Human (constructor 0x12e080).
#include "unk/ai-human-wet.h"
using namespace HumanAI;
extern void* vt_1491338[];
U32 g_157b140;
Unk_TypeRecord g_157b9f0;

// @func 0x0013edd0
void* sub_013edd0(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4500));
    sub_012e080(n);
    at<void**>(n,0)=vt_1491338+2;
    at<void*>(n,0x44f0)=nullptr;
    return n;
}

// @func 0x0013ee20
I32 sub_013ee20(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    I32 result=sub_012e200(n,info);
    if (result>0) return result;
    name(n,"tess",0x1537bd2d);
    sub_07c1f20((Character*)n,3);
    configure(n,0x1517e20f,true);
    at<U16>(n,0x43a8)=0x101;
    if (void* p=slot<void*>(at<void*>(n,0x610),0x30))
        slot<void>(p,0x1f8,0x3bf8bc80,0x9b1fc52c);
    return result;
}

// @func 0x0013ef00
void sub_013ef00(Unk_Npc* n)
{
    sub_00bee00(n);
    static WetSetup wet;
    I32 flags[]={3};
    sub_0a35dd0(g_172e520,n,15,wet.points,5,wet.segments,11,g_1519fe0,
                6,wet.emitters,(U8*)n+0x44f0,1,flags,false,true,true,true,false);
}

// @func 0x0013f9f0
void sub_013f9f0(Unk_Npc* n,Unk_Event* ev)
{
    auto dc=at<IDrawControl*>(n,0x148);
    switch (at<U32>(ev,0)) {
    case 0x993613bc:
        at<U8>(ev,0x18)=!sub_0ad00f0(dc,0xe5b4b486,-1);
        at<U32>(ev,0x24)=1;
        break;
    case 0x343e5810: sub_0acf9a0(dc,0xe5b4b486,-1); break;
    case 0x68c869ab: sub_0acfe00(dc,0xe5b4b486,-1); break;
    default: sub_0130d00(n,ev); break;
    }
}

// @func 0x0013faa0
bool sub_013faa0(Unk_Npc*)
{
    return sub_07a0370(at<Unk_LevelMgr*>(&g_1524a70,0x48),0x8c3e9f9f);
}

// @func 0x0013fac0
void sub_013fac0(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x0013fad0
void sub_013fad0(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x0013faf0
U32 sub_013faf0(Unk_Npc*) { return 0x1537bd2d; }

// @func 0x0013fb00
U32 sub_013fb00(Unk_Npc*) { return 0x3; }

// @func 0x0013fb10
U32 sub_013fb10(Unk_Npc*) { return 0x1; }

// @func 0x0013fb20
U32 sub_013fb20(Unk_Npc* n)
{
    return sub_0108c90(slot<const char*>(n,0xa80),"character","tess");
}

// @func 0x0013fb50
U32 sub_013fb50(Unk_Npc* n) { return sub_0094720((Character*)n)|0x1000; }

// @func 0x0013fb60
void sub_013fb60()
{
    g_157b140=0;
    static const char type[]="Tess";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_157b9f0,(void*)type,id,sub_013edd0,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_157b9f0,g_1520448);
}
static struct Init175 { Init175() { sub_013fb60(); } } init175;
