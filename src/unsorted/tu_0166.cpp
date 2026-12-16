// TU 166, game/ai/characters, 0x139d40..0x139f60, 12 functions. pending4.
// NetAlly, type record 0x1579168, parent Human (constructor 0x12e080).
#include "unk/ai-human.h"
using namespace HumanAI;
extern void* vt_1488e78[];
U32 g_1579160;
Unk_TypeRecord g_1579168;
Unk_StateRecord g_15791f8;

// @func 0x00139d40
void* sub_0139d40(void*,void* memory)
{
    auto n=(Unk_Npc*)(memory?memory: ::operator new(0x4560));
    sub_012e080(n);
    at<void**>(n,0)=vt_1488e78+2;
    for (int i=0;i<8;i++) at<U32>(n,0x44f4+i*8)=0;
    at<U32>(n,0x4538)=0;
    at<U32>(n,0x453c)=0;
    return n;
}

// @func 0x00139de0
I32 sub_0139de0(Unk_Npc* n,Unk_ProcessSpawnInfo* info)
{
    if (!g_15dee08[0x32]) return 0xcf10003;
    I32 result=sub_012e200(n,info);
    if (result<=0) sub_0414650((U8*)n+0x44f0,0x261766b8);
    return result;
}

// @func 0x00139e30
Unk_ProcessStateObj* sub_0139e30(const Unk_StateRecord* rec,void*)
{
    extern void* vt_1489cf8[];
    auto state=(Unk_ProcessStateObj*)::operator new(0x18);
    at<void**>(state,0)=vt_1489cf8+2;
    state->m_pRecord=rec;
    return state;
}

// @func 0x00139e60
void sub_0139e60(Unk_Npc* n) { sub_0a802a0((Process*)n,&g_15791f8); }

// @func 0x00139e70
void sub_0139e70(Unk_Npc* n) { sub_012e0c0(n); }

// @func 0x00139e80
void sub_0139e80(Unk_Npc* n) { sub_012e0c0(n); ::operator delete(n); }

// @func 0x00139ea0
U32 sub_0139ea0(Unk_Npc*) { return 0x44d75b07; }

// @func 0x00139eb0
void* sub_0139eb0(Unk_Npc* n) { return (U8*)n+0x44f0; }

// @func 0x00139ec0
void sub_0139ec0(Unk_ProcessStateObj* s) { s->Unk_ProcessStateObj::~Unk_ProcessStateObj(); }

// @func 0x00139ed0
void sub_0139ed0(Unk_ProcessStateObj* s) { sub_0139ec0(s); ::operator delete(s); }

// @func 0x00139ef0
void sub_0139ef0(Unk_ProcessStateObj* s)
{
    sub_0131a00(s);
    auto n=s->m_pOwner;
    if (slot<bool>(n,0x6c0)) return;
    Unk_Vec4 color(_mm_set1_ps(1.0f));
    if (void* cfg=(void*)LookupPointer(0x9353ed16))
        color=at<Unk_Vec4>(at<void*>(cfg,0x78),0x78);
    slot<void>(n,0x298,&color,2);
}

// @func 0x00139f60
void sub_0139f60()
{
    g_1579160=0;
    static const char type[]="NetAlly";
    U32 id=StringToStringId(type,true);
    sub_0beb8e0(&g_1579168,(void*)type,id,sub_0139d40,0x80000,StringToStringId("Human",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_1579168,g_1520448);
    sub_001b9a0(&g_15791f8,type,"Active",sub_0139e30,StringToStringId("Active",true),6);
}
static struct Init166 { Init166() { sub_0139f60(); } } init166;
