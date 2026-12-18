#include <math.h>
// TU 105, t1ps4/src/game/ai/agent/npc.cpp
#include "unk/game-ai.h"
#include "unk/facts.h"
#include "unk/startup.h"
#include "unk/assert.h"

void* sub_04d6c80();

namespace {
template<typename T> T& field(void* p,int offset)
{
    return *(T*)((U8*)p+offset);
}
inline bool isSpotTarget(Character* npc)
{
    auto* knowledge=field<void*>(npc,0xf40);
    auto* target=knowledge ? sub_021ce40(knowledge) : nullptr;
    if (!target) return false;
    auto h=target->field_38;
    auto* p=h.m_pRec && h.m_id ? h.m_pRec->m_pProcess : nullptr;
    if (!p || p->field_8c!=h.m_id) return false;
    auto* snapshot=field<ProcessSnapshot*>(p,0x80);
    if (!snapshot || !sub_0a73a90(snapshot)) return false;
    U32 bit=field<U32>(sub_04d6c80(),0x14);
    snapshot=field<ProcessSnapshot*>(p,0x80);
    if (!snapshot) return false;
    auto* type=field<void*>(snapshot,8);
    return field<U64>(type,0x20+8*(bit>>6)) & (1ull<<(bit&63));
}
}

// @func 0x0009dc30
void MarkAsSpotPlayer(void* self,Character* npc,const Unk_Vec4& pos)
{
    field<U32>(self,0x28)=field<U32>(field<void*>(npc,0xb0),0x10);
    auto enabled=field<bool(*)(void*)>(*(void**)g_156a488,0x50);
    if (!enabled(g_156a488) || isSpotTarget(npc))
        field<U32>(self,0x20)=0;
    else
        field<U32>(self,0x24)=0;
    field<Unk_Vec4>(self,0x10)=pos;
    auto* pEnemyFacts=GetDictionary(g_1643645,0x80d1477e);
    RECON_ASSERT(pEnemyFacts,"pEnemyFacts",
        "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/npc.cpp",
        "MarkAsSpotPlayer",0x5fa);
    Unk_BoxedValue value;
    value.m_type=2;
    *(U32*)&value.m_value=1;
    FactEntry first(0xfc15f38b,value);
    sub_0007480(pEnemyFacts,&first);
    Unk_BoxedValue secondValue;
    secondValue.m_type=2;
    *(U32*)&secondValue.m_value=1;
    FactEntry second(0x4e6a56b0,secondValue);
    sub_0007480(pEnemyFacts,&second);
}

#include "unk/game-object.h"
#include "unk/ai-coordinator.h"
#include "unk/ai-controller.h"
#include "unk/script.h"

#define NPC105_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/agent/npc.cpp"

struct Unk_Npc;
struct Unk_EnvAnalyzer;
struct Unk_05afd30;
void sub_00964c0(Character*);
void* sub_09f9630(void*);

bool sub_0015020(void*,U8);
extern U8 g_1565d90[];
bool sub_0748160(I32,const Unk_Vec4*,float);
I32 sub_0649970();
bool sub_05b2bb0(Unk_05afd30*,U32,Process*);
bool sub_05b2c00(Unk_05afd30*,U32,Process*);
U32 sub_0907650(const RigidBody*);
void sub_07ea5e0(NdGameObject*, const Unk_DcMap*);
void sub_05c2200(Process*);
void sub_086f1b0(Character*);
bool sub_05edbe0(Process*);
void sub_0871f90(Unk_NavCharacter*,void*,U8);
Unk_AiEntity* sub_021cab0(void*,Unk_ProcessHandle);
bool sub_0a802a0(Process*,const Unk_StateRecord*);
extern Unk_StateRecord g_156ff40, g_156ff60;
void operator delete(void*) noexcept;

template<class T> static T& npcAt(const void* n,I32 offset)
{
    return *(T*)((U8*)n+offset);
}
template<class R,class... Args> static R npcCall(void* p,int offset,Args... args)
{
    using F = R(*)(void*,Args...);
    return (*(F**)p)[offset/8](p,args...);
}
static U32 npcNow(const void* n)
{
    return npcAt<U32>(npcAt<void*>(n,0xb0),0x10);
}
static Unk_AiFrame npcElapsed(const void* n,U32 start)
{
    Unk_AiFrame result;
    result.m_value = npcNow(n)-start;
    return result;
}
static void* npcConfig(const void* n,U32 line=0x304)
{
    RECON_ASSERT(npcAt<void*>(n,0xf30),"m_pConfiguration",".\\game/ai/agent/npc.h","GetConfiguration",line);
    return npcAt<void*>(n,0xf30);
}
static void* npcInfo(const void* n)
{
    RECON_ASSERT(npcAt<void*>(n,0x1040),"m_pInfo",".\\game/ai/skill/archetype.h","GetInfo",0x24);
    return npcAt<void*>(n,0x1040);
}
static bool npcHasThreat(Character* n,I32 kind)
{
    auto group = sub_021de90(npcAt<void*>(n,0xf40));
    U32 count = group->sub_01ffbd0();   // je / jb: compared unsigned
    for (U32 i=0; i<count; ++i)
        if (group->GetThreat(i)->field_48 == kind)
            return true;
    return false;
}
static void npcSetGroup(Character* n,void* group,I32 offset)
{
    auto& old = npcAt<void*>(n,offset);
    if (old == group)
        return;
    if (old) {
        npcCall<void>(old,0x48,n);
        old = nullptr;
    }
    if (group) {
        old = group;
        npcCall<void>(group,0x50,n);
    }
}

// Vtable at 0x147f538, NPC controller owner interface. The deleting
// destructor shares its body with a plain operator delete tail call.
void* getController105(void*,U32) asm("_ZN24Unk_AnimationControllers19GetScriptControllerEj");
void* getSimpleController105(void*,U32) asm("_ZN24Unk_AnimationControllers25GetScriptControllerSimpleEj");
struct NpcOwner105 {
    virtual ~NpcOwner105();
    virtual Process* GetOwner();
    virtual void indices(U32* out);
    virtual void* GetController(U32 type);
    virtual void* GetSimpleController(U32 type);
    Unk_ProcessHandle handle;
    explicit NpcOwner105(Process* p) {
        handle.m_pRec = p ? p->m_pHandle : nullptr;
        handle.m_id = p ? p->field_8c : 0;
    }
};
inline void* operator new(size_t,void* p) noexcept { return p; }

// @func 0x000959d0
void sub_00959d0(void* dest,Process* p)
{
    new(dest) NpcOwner105(p);
}

// @func 0x00095a10
Process* NpcOwner105::GetOwner()
{
    return Unk_ProcessFromHandle(handle);
}

// @func 0x00095a90
void NpcOwner105::indices(U32* out)
{
    out[0]=24; out[1]=24; out[2]=29; out[3]=25; out[4]=29;
}

// @func 0x00095ab0
void* NpcOwner105::GetController(U32 type)
{
    RECON_ASSERT(GetOwner(),"GetOwner()",NPC105_FILE,"GetController",0x104);
    return getController105(npcAt<void*>(GetOwner(),0x610),type);
}

// @func 0x00095b20
void* NpcOwner105::GetSimpleController(U32 type)
{
    RECON_ASSERT(GetOwner(),"GetOwner()",NPC105_FILE,"GetSimpleController",0x10c);
    return getSimpleController105(npcAt<void*>(GetOwner(),0x610),type);
}

// @func 0x000a6fc0 sym=_ZN11NpcOwner105D2Ev
NpcOwner105::~NpcOwner105() {}

// @func 0x000c4400 sym=_ZN11NpcOwner105D0Ev
// deleting destructor

// The empty callbacks below correspond to single ret instructions.

#include "unk/anim-layer.h"
#include "unk/ailib.h"
#include "unk/game-player.h"
#include "unk/behavior.h"
#include "unk/gamelib-script.h"
#include "unk/nav.h"

void* sub_09fade0(void*);
U32 sub_09cd890(const Unk_AnimStateLayer*);
void sub_086fb50(Character*,const BoundFrame*);
void sub_00b7f70(Character*,U32);
void sub_021b0a0(void*);
bool sub_00937c0(Character*);
bool sub_01e0f00(void*,Unk_ProcessHandle,Unk_CombatVector*) __asm__("_Z11sub_01e0f00P11Coordinator17Unk_ProcessHandleP8Unk_Vec4");
struct Unk_1495080;
bool sub_01be370(const Unk_1495080*);
Unk_ProcessHandle sub_01be320(const Unk_1495080*);
bool sub_06c13d0(void*);
Unk_ProcessHandle sub_04aac00(I32);
struct Unk_2469a0;
void sub_0246d10(Unk_2469a0*,U32);
void* sub_0bc4cb0(U32,bool);
bool sub_0056a20(void*,U32);
bool sub_01b6e00(void*,Character*);
extern U8 g_15dee08[];
extern float g_156fc6c[];
static void npcAimIds(Character* n,U64 ids)
{
    npcCall<void>(npcAt<void*>(n,0xad0),0xa0,&ids);
}
static bool npcCheckSkill(Character* n,U32 index)
{
    auto active = npcAt<Unk_Skill*>(n,0xf58);
    if (active && active == sub_0276670(npcAt<void*>(n,0xf10),index))
        return true;
    return false;
}
static bool npcActivityType(U32 id)
{
    return id == 0xb13cf8bf || id == 0xc0272ce5 || id == 0xe3c982a3;
}

// @func 0x00095970
void* AnimNpcInfo_TypeFactory(void*,void* memory)
{
    return memory ? memory : ::operator new(0x2d0);
}

// @func 0x00095990
void* AnimNpcInstanceInfo_TypeFactory(void*,void* memory)
{
    return memory ? memory : ::operator new(0x10);
}

// @func 0x000959b0
void* AnimNpcTopInfo_TypeFactory(void*,void* memory)
{
    return memory ? memory : ::operator new(0x70);
}

// @func 0x00095b90
void* Npc_TypeFactory(void*,void*)
{
    return nullptr;
}

// @func 0x00095ba0
Character* sub_0095ba0(Process* p)
{
    return p && Unk_TypeRecordIsA(p->field_38,g_156feb0) ? (Character*)p : nullptr;
}

// @func 0x00095be0
Character* sub_0095be0(Process* p)
{
    Character* result=nullptr;
    if (p && Unk_TypeRecordIsA(p->field_38,g_156feb0))
        result=(Character*)p;
    return result;
}

// @func 0x000969a0
void sub_00969a0(void*)
{

}

// @func 0x000969b0
void sub_00969b0(Character* n)
{
    sub_00964c0(n);
    ::operator delete(n);
}

// @func 0x00099470
bool sub_0099470(Character* n,void* context)
{
    if (npcAt<U32>(n,0xa8) != npcAt<U32>(context,4) || npcAt<void*>(context,8) == n)
        return true;
    npcAt<bool>(context,0) = true;
    return false;
}

// @func 0x0009a360
void sub_009a360(Character* n)
{
    if (auto anim = sub_07dcc00((NdGameObject*)n)) {
        auto info = sub_09f9630(anim);
        sub_0104b10();
        for (int i=0; i<6; ++i)
            npcAt<float>(info,0x98+i*4) = 1;
    }
}

// @func 0x0009a3b0
void sub_009a3b0(Character* n)
{
    void* config = npcConfig(n,0x303);
    npcAt<U32>(config,0x5c) = npcNow(n);
}

// @func 0x0009a420
void sub_009a420(Character* n)
{
    void* config = npcConfig(n,0x303);
    npcAt<U32>(config,0x60) = npcNow(n);
}

// @func 0x0009a490
bool sub_009a490(Unk_Npc* n,I32 key)
{
    auto list = npcAt<void*>(npcInfo(n),0x20);
    for (U32 i=0; i<npcAt<U32>(list,8); ++i)
        if (npcAt<I32>(npcAt<void*>(list,0),24*i) == key)
            return true;
    return false;
}

// @func 0x0009a520
void sub_009a520(Character* n,U32 bit)
{
    npcAt<U64>(npcConfig(n,0x303),0x20) |= 1ull<<(bit&63);
}

// @func 0x0009a590
void sub_009a590(Process* n,bool enabled)
{
    auto& flags = npcAt<U64>(n,0xcd0);
    flags = (flags & ~0x4000ull) | (U64(enabled)<<14);
    auto& other = npcAt<U16>(n,0x5f0);
    other = (other & ~0x400) | (enabled<<10);
}

// @func 0x0009aaa0
float sub_009aaa0(Character* n)
{
    auto p = npcAt<void*>(n,0xf60);
    return p ? npcAt<float>(p,0x28) : 1.f;
}

// File-local: the mode word +0x42ac is an enumeration, not a plain int: the clock frame read
// before its store is reused after it [V 0x9e270, 0x9e28d], which type-based alias analysis
// allows only for distinct types.  INFERRED: enumerators unknown.
enum Unk_NpcMode42ac : I32 {};

// @func 0x0009aee0
void sub_009aee0(Character* n,I32 mode,float seconds)
{
    npcAt<Unk_NpcMode42ac>(n,0x42ac) = Unk_NpcMode42ac(mode);
    npcAt<U32>(n,0x42b0) = npcNow(n);
    npcAt<I32>(n,0x42b4) = seconds != 0 ? I32(seconds*300) : 3000;
}

// @func 0x0009ba00
I32 sub_009ba00(Character* n)
{
    return 30;
}

// @func 0x0009bac0
bool sub_009bac0(Character* n)
{
    return (npcAt<U8>(n,0x494)&2) || !(npcAt<U16>(n,0xcd8)&0x200);
}

// @func 0x0009c740
Unk_AiEntity* sub_009c740(Character* n)
{
    auto k = npcAt<void*>(n,0xf40);
    return k ? sub_021ce40(k) : nullptr;
}

// @func 0x0009c760
U32 sub_009c760(Character* n)
{
    switch (npcAt<I32>(n,0x42ac)) {
    case 0: return 0x15530b25;
    case 1: return 0x612706e8;
    case 2: return 0xad8bab;
    default: return 0;
    }
}

// @func 0x0009c830
void sub_009c830(Character* n)
{
    npcAt<U8>(n,0xcd9) &= ~2;
}

// @func 0x0009c840
bool sub_009c840(Character* n)
{
    return !(npcAt<U8>(n,0xcd9)&2) && sub_0015020(g_1565d90,npcAt<U8>(n,0x178));
}

// @func 0x0009ddc0
Unk_AiFrame sub_009ddc0(const void* spot,Character* n)
{
    return npcElapsed(n,npcAt<U32>(spot,0x28));
}

// @func 0x0009e150
const Unk_NpcCombatParams* GetCombatParams(Character* n)
{
    auto lookup = [](U32 id) {
        return id ? (const Unk_NpcCombatParams*)sub_0bc4d50(id,0x24cb07f6,nullptr) : nullptr;
    };
    auto target = sub_009c740(n);
    if (target && sub_0095ba0(Unk_ProcessFromHandleUnchecked(target->field_38)))
        if (auto params = lookup(npcAt<U32>(n,0xe88)))
            return params;
    if (auto params = lookup(npcAt<U32>(n,0xe84)))
        return params;
    auto result = lookup(0xc20ec2cb);
    RECON_ASSERT(result,"pCombatParams != NULL",NPC105_FILE,"GetCombatParams",0x2766);
    return result;
}

// @func 0x0009e250
I32 sub_009e250(Character* n)
{
    return npcAt<I32>(n,0x42ac);
}

// @func 0x0009e260
void sub_009e260(Character* n)
{
    if (npcAt<I32>(n,0x42ac) != 1 && npcElapsed(n,npcAt<U32>(n,0x42b0)).m_value > npcAt<I32>(n,0x42b4))
        sub_009aee0(n,1,0);
}

// @func 0x0009e2a0
U32 sub_009e2a0(Character* n)
{
    return 0x97019e32;
}

// @func 0x0009e310
Unk_AiFrame sub_009e310(Character* n)
{
    return npcElapsed(n,npcAt<U32>(n,0x12cc));
}

// @func 0x0009e330
void sub_009e330(Unk_Npc* n)
{
    npcAt<U32>(n,0x12cc) = npcNow(n);
}

// @func 0x0009e7b0
I32 sub_009e7b0(Character* n)
{
    return 31;
}

// @func 0x0009f5b0
bool sub_009f5b0(Character* n)
{
    return npcElapsed(n,npcAt<U32>(npcAt<void*>(n,0xf40),0xe8)).m_value < 4500;
}

// @func 0x0009f5e0
Unk_AiFrame sub_009f5e0(Character* n)
{
    return npcElapsed(n,npcAt<U32>(npcAt<void*>(n,0xf40),0xe8));
}

// @func 0x0009f600
Unk_Vec4 sub_009f600(Character* n)
{
    return sub_01a5a10(n,false).m + _mm_setr_ps(0,1.5f,0,1.5f);
}

// @func 0x0009f640
bool sub_009f640(Character* n)
{
    Locator loc = npcAt<BoundFrame>(n,0xd0).GetLocatorWs();
    Unk_Vec4 pos(loc.m_pos.m + _mm_setr_ps(0,1,0,0));
    return !sub_0748160(0,&pos,.5f);
}

// @func 0x0009f690
float sub_009f690(Character* n)
{
    return 2.f;
}

// @func 0x0009f6a0
float sub_009f6a0(Character* n)
{
    return .7853981634f;
}

// @func 0x0009f770
float sub_009f770(Character* n)
{
    auto entity = sub_009c740(n);
    if (entity && sub_020c9f0(entity,entity->field_78).m_value > 149)
        return 0;
    return npcAt<float>(GetCombatParams(n),0);
}

// @func 0x0009f880
bool sub_009f880(const Character* n)
{
    return npcAt<U64>(n,0xcd0)>>63;
}

// @func 0x0009f890
bool sub_009f890(Character* n)
{
    return npcAt<U16>(n,0xcd8)&1;
}

// @func 0x000a04a0
void sub_00a04a0(Character* n,void* group)
{
    npcSetGroup(n,group,0xeb8);
}

// @func 0x000a0500
void sub_00a0500(Character* n,void* group)
{
    npcSetGroup(n,group,0xec0);
}

// @func 0x000a05b0
void sub_00a05b0(Character* n,U32 id)
{
    Unk_Vec4 zero(_mm_setzero_ps());
    npcCall<void>(n,0x9b8,&zero,id);
}

// @func 0x000a05e0
void* sub_00a05e0(Character* n)
{
    // +0x4438 is taken unless the slot +0x6c0 call and bit 0 of +0x43f4 are both set
    // (0xa05f4 / 0xa0600 jump past the +0x446c test only in that case).
    if (!(npcCall<bool>(n,0x6c0) && (npcAt<U16>(n,0x43f4)&1)) && (npcAt<U8>(n,0x446c)&1))
        return (U8*)n+0x4438;
    return (npcAt<U16>(n,0x43f4)&1) ? (U8*)n+0x43c0 : nullptr;
}

// @func 0x000a0740
bool sub_00a0740(Character* n)
{
    return sub_0649970() == 3;
}

// @func 0x000a0760
bool sub_00a0760(Unk_Npc* n)
{
    if (npcAt<I32>(n,0x1014) != 17)
        return false;
    auto node = npcAt<void*>(npcAt<void*>(n,0xf58),0x18);
    if (!node)
        return false;
    auto type = npcAt<U32>(npcAt<void*>(node,0x10),0x10);
    return type == 0x2d4944f2 || type == 0xeb582da2;
}

// @func 0x000a07a0
I32 sub_00a07a0(Character* n)
{
    return npcAt<I32>(n,0x1014);
}

// @func 0x000a07b0
void* sub_00a07b0(Character* n)
{
    return npcAt<void*>(n,0xf58);
}

// @func 0x000a07c0
bool sub_00a07c0(Character* n)
{
    return npcHasThreat(n,3);
}

// @func 0x000a0820
bool sub_00a0820(Character* n)
{
    return npcHasThreat(n,4);
}

// @func 0x000a0900
bool sub_00a0900(Character* n,U32 id)
{
    auto m = (Unk_05afd30*)sub_00a0930(n);
    return m && sub_05b2bb0(m,id,(Process*)n);
}

// @func 0x000a0a00
bool sub_00a0a00(Character* n,U32 id)
{
    auto m = (Unk_05afd30*)sub_00a0930(n);
    return m && sub_05b2c00(m,id,(Process*)n);
}

// @func 0x000a0a30
bool sub_00a0a30(Character* n)
{
    sub_009c740(n);
    return false;
}

// @func 0x000a0c30
bool sub_00a0c30(Character* n,U32 bit)
{
    return (npcAt<U64>(npcConfig(n),0x20) >> (bit&63)) & 1;
}

// @func 0x000a0ca0
bool sub_00a0ca0(Character* n)
{
    auto p = npcAt<void*>(n,0xf58);
    return p && npcAt<U32>(p,0x78) == 0xde65c4dd;
}

// @func 0x000a11b0
bool sub_00a11b0(Character* n)
{
    auto p = npcAt<void*>(n,0xf18);
    return !p || !sub_01a43a0(p);
}

// @func 0x000a11d0
U32 sub_00a11d0(Character* n)
{
    return 0x977a1f3d;
}

// @func 0x000a11e0
void sub_00a11e0(Character* n,float value)
{
    npcAt<float>(n,0x1110) = value;
}

// @func 0x000a11f0
void sub_00a11f0(Character* n,float value)
{
    npcAt<float>(n,0x1114) = value;
}

// @func 0x000a12a0
float sub_00a12a0(Character* n)
{
    return npcAt<float>(n,0x1114);
}

// @func 0x000a12b0
bool sub_00a12b0(Character* n)
{
    auto ctrl = npcCall<void*>(npcAt<void*>(n,0x610),0x48);
    return ctrl && npcCall<bool>(ctrl,0xb8);
}

// @func 0x000a14a0
bool sub_00a14a0(Character* n)
{
    return npcAt<U8>(npcConfig(n),2)&0x20;
}

// @func 0x000a1ae0
void sub_00a1ae0(Character* n,bool enabled)
{
    auto table = npcAt<void*>(npcAt<void*>(n,0x610),8);
    if (auto ctrl = npcAt<void*>(table,0xa8))
        npcCall<void>(ctrl,0xb8,enabled);
}

// @func 0x000a1d60
void sub_00a1d60(void*)
{

}

// @func 0x000a1d70
void sub_00a1d70(void*)
{

}

// @func 0x000a1d80
bool sub_00a1d80(Character* n,const RigidBody* body)
{
    if (!body)
        return false;
    auto id = sub_0907650(body);
    return id == 0x9c4fb3b0 || id == 0xb1cfbb99;
}

// @func 0x000a2a40
bool sub_00a2a40(const void* attack)
{
    auto kind = npcAt<I32>(attack,0xa4);
    if (kind == 5)
        return true;
    if (kind != 2)
        return false;
    auto data = LookupPointer(npcAt<U32>(attack,0x87c));
    return data && npcAt<U8>(data,0x18);
}

// @func 0x000a3930
I32 sub_00a3930(const float* a,const float* b)
{
    float d = a[1]-b[1];
    return d==0 ? 0 : d>0 ? 1 : -1;
}

// @func 0x000a47d0
bool sub_00a47d0(Unk_Npc* n)
{
    return npcAt<bool>(n,0xe74);
}

// @func 0x000a47e0
bool sub_00a47e0(Unk_Npc* n)
{
    return npcAt<bool>(n,0xe75);
}

// @func 0x000a47f0
void sub_00a47f0(Character* n)
{
    auto& h = npcAt<Unk_ProcessHandle>(n,0x10c0);
    sub_0a7f5c0(h.m_pRec,h.m_id);
    h.m_pRec = nullptr;
    h.m_id = 0;
}

// @func 0x000a4830
void sub_00a4830(Character* n,float value)
{
    if (auto p = npcAt<void*>(n,0xf60))
        npcAt<float>(p,0x28) = value;
}

// @func 0x000a4850
Locator sub_00a4850(Unk_Npc* n)
{
    return npcAt<Locator>(n,0xed0);
}

// @func 0x000a4870
U32 sub_00a4870(Character* n)
{
    return npcAt<U32>(n,0xef0);
}

// @func 0x000a4880
void sub_00a4880(Character* n,Character* other)
{
    npcAt<U8>(n,0xcd6) |= 0x40;
    npcAt<Locator>(n,0xed0) = npcAt<BoundFrame>(other,0xd0).GetLocatorWs();
    npcAt<U32>(n,0xef0) = npcAt<U32>(other,0xa8);
}

// @func 0x000a48e0
bool sub_00a48e0(Unk_Npc* n)
{
    return npcAt<U8>(n,0xcd6)&0x40;
}

// @func 0x000a4900
void sub_00a4900(Unk_Npc* n)
{
    npcAt<U8>(n,0xcd6) &= ~0x40;
}

// @func 0x000a7570
void sub_00a7570(Character* n)
{
    npcAt<U8>(n,0xcd6) |= 0x10;
    sub_00a75b0((Process*)n);
}

// @func 0x000a75b0
void sub_00a75b0(Process* n)
{
    if (auto map = (const Unk_DcMap*)sub_0bc4d50(0x4121f9e2,0x3167409d,nullptr))
        sub_07ea5e0((NdGameObject*)n,map);
}

// @func 0x000a8670
bool sub_00a8670(Character* n)
{
    auto anim = n ? sub_07dcc00((NdGameObject*)n) : nullptr;
    auto layer = anim ? (Unk_AnimStateLayer*)sub_09fade0(anim) : nullptr;
    if (!layer)
        return false;
    auto id = sub_09cd890(layer);
    return id == 0xd8815ab8 || id == 0x0e5eb026 || id == 0x5698c68f;
}

// @func 0x000ac0e0
void* sub_00ac0e0(Process* n)
{
    return npcAt<void*>(n,0xf58);
}

// @func 0x000ac290
void sub_00ac290(Character* n)
{
    npcAimIds(n,0x759ba391b6b9ee80ull);
}

// @func 0x000aca60
void sub_00aca60(Character* n,bool value)
{
    auto& bits = npcAt<U64>(n,0xcd0);
    bits = (bits & ~(1ull<<27)) | (U64(value)<<27);
}

// @func 0x000ad600
const char* sub_00ad600(Character* n)
{
    auto s = npcAt<void*>(n,0xf58);
    return s ? npcAt<const char*>(s,0x70) : "<none>";
}

// @func 0x000ad620
U32 sub_00ad620(Character* n)
{
    auto s = npcAt<void*>(n,0xf58);
    return s ? npcAt<U32>(s,0x78) : 0;
}

// @func 0x000ad640
void sub_00ad640(Character* n,const BoundFrame* source)
{
    npcAt<Behavior*>(n,0xf00)->DestroyChildBehavior((Unk_Npc*)n);
    npcAt<U8>(n,0xcd1) |= 0x10;
    sub_086fb50(n,source);
}

// @func 0x000ad7c0
void sub_00ad7c0(Character* n)
{
    if (auto s = npcAt<void*>(n,0xf58)) {
        npcCall<void>(s,0x48,n);
        if (g_15761d0[0x2d])
            npcAt<BoundFrame>(n,0xd0).GetLocatorWs();
    }
}

// @func 0x000b1630
Unk_AiFrame sub_00b1630(Unk_Npc* n)
{
    return npcElapsed(n,npcAt<U32>(npcAt<void*>(n,0xf40),0xe4));
}

// @func 0x000b1650
bool sub_00b1650(Character* n)
{
    return npcAt<bool>(npcAt<void*>(n,0xf40),0xe0);
}

// @func 0x000b19d0
bool sub_00b19d0(Process* n,U32 index)
{
    auto skill = sub_0276670(npcAt<void*>(n,0xf10),index);
    if (!skill)
        return false;
    npcAt<U8>(skill,0x7e) |= 4;
    return true;
}

// @func 0x000b2940
void sub_00b2940(Unk_Npc* n)
{
    npcAt<AiNpcGroup>(n,0xb38).sub_01d6170();
}

// @func 0x000b2ff0
void sub_00b2ff0(void*)
{

}

// @func 0x000b47a0
void sub_00b47a0(Process* p)
{
    sub_05c2200(p);
}

// @func 0x000b47b0
void sub_00b47b0(Character* n)
{
    if (auto k = npcAt<void*>(n,0xf40))
        sub_021b0a0(k);
}

// @func 0x000b5970
void sub_00b5970(Character* n)
{
    if (auto p = sub_09f9630(sub_07dcc00((NdGameObject*)n)))
        npcAt<float>(p,0x9c) = 1;
}

// @func 0x000b59a0
U32 sub_00b59a0(Character* n)
{
    for (int off=0x12f4; off>0x12ec; off-=4)
        if (auto id = npcAt<U32>(n,off))
            return id;
    return npcAt<U32>(n,0x12ec);
}

// @func 0x000b6060
void sub_00b6060(void*)
{

}

// @func 0x000b6af0
bool sub_00b6af0(Character* n,Unk_ProcessHandle h,Unk_CombatVector* out)
{
    auto group = npcAt<void*>(n,0xec0);
    return group && sub_01e0f00(group,h,out);
}

// @func 0x000b7480
void sub_00b7480(Character* n)
{
    bool enabled = false;
    if (sub_0869260((Unk_NavCharacter*)n)) {
        sub_00b7f70(n,0x61a48e01);
        sub_00b7f70(n,0xe446a2ce);
        enabled = true;
    }
    npcAt<bool>(n,0x930) = enabled;
}

// @func 0x000b74e0
bool sub_00b74e0(Character* n)
{
    auto table = npcAt<void*>(npcAt<void*>(n,0x610),8);
    auto ctrl = npcAt<void*>(table,0xb0);
    return ctrl && npcCall<I32>(ctrl,0xb8,0xb2a7bcebu)>0;
}

// @func 0x000b80d0
bool sub_00b80d0(Character* n)
{
    return !(npcAt<U8>(n,0xcd4)&0x10) && !(npcAt<U16>(n,0xcd8)&0x1000) && sub_00937c0(n);
}

// @func 0x000b8620
Unk_Zone* sub_00b8620(Character* n)
{
    return (Unk_Zone*)((U8*)n+0x42d0);
}

// @func 0x000b8630
Unk_Zone* sub_00b8630(Character* n)
{
    return sub_00b8620(n);
}

// @func 0x000b8640
const Unk_Zone* sub_00b8640(Character* n)
{
    return sub_00b8620(n);
}

// @func 0x000b8910
void sub_00b8910(Character* n,bool value)
{
    for (int i=0; i<20; ++i) {
        if (i==1 || i==2)
            continue;
        ResetSelector(n,i,value);
    }
}

// @func 0x000b8a90
Locator sub_00b8a90(Character* n)
{
    return npcAt<Locator>(n,0xfc0);
}

// @func 0x000b8ab0
Locator sub_00b8ab0(Character* n)
{
    return npcAt<Locator>(n,0xfe0);
}

// @func 0x000b9640
float sub_00b9640(Character* n)
{
    return npcAt<void*>(n,0xf50) ? npcAt<float>(GetCombatParams(n),4)*1.2f : 0.f;
}

// @func 0x000ba300
float sub_00ba300(Character* n,Process* target,const Unk_Vec4* pos,const void* arg,void* extra)
{
    return npcCall<float>(n,0xc78,target,pos,arg,extra);
}

// @func 0x000ba310
void sub_00ba310(Character* n,Process* target,const Unk_Vec4* pos,const void* arg,void* extra)
{
    npcCall<void>(n,0xc80,target,pos,arg,extra);
}

// @func 0x000ba320
void sub_00ba320(void*)
{

}

// @func 0x000ba330
I32 sub_00ba330(void*)
{
    return 0;
}

// @func 0x000ba340
Unk_AiFrame sub_00ba340(Character* n)
{
    return npcElapsed(n,npcAt<U32>(n,0xfa8));
}

// @func 0x000ba360
Unk_AiFrame sub_00ba360(Character* n)
{
    return npcElapsed(n,npcAt<U32>(n,0xfa4));
}

// @func 0x000ba980
Unk_AiFrame sub_00ba980(Character* n)
{
    auto p = sub_00ba600((Process*)n);
    Unk_AiFrame t;
    t.m_value = p ? npcAt<I32>(p,(npcAt<U8>(n,0x494)&2) ? 0x604 : 0x608) : 0;
    return t;
}

// @func 0x000ba9d0
void* sub_00ba9d0(Character* n,bool alt)
{
    auto p = sub_00ba600((Process*)n);
    void* result = nullptr;
    if (p) {
        if (!(npcAt<U8>(n,0x494)&2))
            result = npcAt<void*>(p,0x678);
        else if (alt)
            result = npcAt<void*>(p,0x690);
        else
            result = npcAt<void*>(p,0x670);
    }
    return result;
}

// @func 0x000baa20
float sub_00baa20(Character* n)
{
    auto p = sub_00ba600((Process*)n);
    return p ? npcAt<float>(p,0x66c) : .5f;
}

// @func 0x000baa50
Unk_Vec4 sub_00baa50(Character* n)
{
    auto p = sub_00ba600((Process*)n);
    return p ? npcAt<__m128>(p,0x650) : _mm_setzero_ps();
}

// @func 0x000baa80
void* sub_00baa80(Character* n)
{
    auto p = sub_00ba600((Process*)n);
    return p ? npcAt<void*>(p,0x680) : nullptr;
}

// @func 0x000baaa0
void sub_00baaa0(void*)
{

}

// @func 0x000bab90
Unk_AiEntity* sub_00bab90(Character* n,Unk_ProcessHandle h)
{
    auto k = npcAt<void*>(n,0xf40);
    return k ? sub_021cab0(k,h) : nullptr;
}

// @func 0x000bac40
Unk_ProcessHandle sub_00bac40(Character* n)
{
    auto entity = sub_009c740(n);
    return entity ? entity->field_38 : Unk_ProcessHandle{};
}

// @func 0x000bac80
void sub_00bac80(Character* n)
{
    npcAt<float>(n,0x12d0) = -3.40282347e+38f;
    npcAt<float>(n,0x12d4) = -3.40282347e+38f;
    npcAt<U32>(n,0x12d8) = 0;
}

// @func 0x000badd0
Unk_Vec4 sub_00badd0(Character* n)
{
    auto entity = sub_009c740(n);
    return entity ? sub_020cc60(entity) : Unk_Vec4(_mm_setzero_ps());
}

// @func 0x000bb000
bool sub_00bb000(U32 id)
{
    switch (id) {
    case 0x893f2eb7: case 0x8e908691: case 0x974baed3:
    case 0xb13cf8bf: case 0xb708d1b7: case 0xc04c8efa:
        return true;
    default: return false;
    }
}

// @func 0x000bb040
bool sub_00bb040(U32 id)
{
    return id == 0xc0272ce5;
}

// @func 0x000bb050
bool sub_00bb050(U32 id)
{
    if (id == 0x9719bbdd || id == 0x3df1adf8)
        return true;
    return false;
}

// @func 0x000bb0e0
bool sub_00bb0e0(void*)
{
    return true;
}

// @func 0x000bb0f0
float sub_00bb0f0(Unk_Npc* n)
{
    return npcAt<I32>(n,0x1014) == 27 ? 3.f : npcAt<float>(n,0xb30);
}

// @func 0x000bb4d0
void sub_00bb4d0(Character* n,U32 id)
{
    npcAt<U32>(n,0xe84) = id;
}

// @func 0x000bb4e0
void sub_00bb4e0(Character* n)
{
    npcAt<U8>(n,0xcd1) |= 2;
}

// @func 0x000bb4f0
void sub_00bb4f0(Character* n)
{
    npcAt<U8>(n,0xcd1) &= ~2;
}

// @func 0x000bb500
bool sub_00bb500(Character* n)
{
    return npcAt<U64>(n,0xcd0)&(1ull<<27);
}

// @func 0x000bbaa0
void sub_00bbaa0(Character* n,U32 id)
{
    npcAt<U32>(n,0x10a0) = id;
}

// @func 0x000bbab0
U32 sub_00bbab0(Character* n)
{
    return npcAt<U32>(n,0x10a0);
}

// @func 0x000bdbe0
bool sub_00bdbe0(Character* n)
{
    return sub_0a802a0((Process*)n,&g_156ff40);
}

// @func 0x000bdbf0
bool sub_00bdbf0(const void* state)
{
    if (!npcAt<U32>(g_156a488,0x33e0) || npcAt<U8>(state,0x20))   // 32-bit read [V 0xbdbfa]
        return false;
    return npcActivityType(npcAt<U32>(npcAt<void*>(state,8),0x4384)) && !g_15dee08[0x32];
}

// @func 0x000bdc40
bool sub_00bdc40(Character* n)
{
    return npcActivityType(npcAt<U32>(n,0x4384));
}

// @func 0x000bdec0
bool sub_00bdec0(Character* n)
{
    return npcAt<U32>(n,0x4384) == 0xc0272ce5;
}

// @func 0x000be8b0
bool sub_00be8b0(Character* n)
{
    return sub_0a802a0((Process*)n,&g_156ff60);
}

// @func 0x000be8c0
I32 sub_00be8c0(Character* n)
{
    return 512;
}

// @func 0x000be930
I32 sub_00be930(Character* n)
{
    return -1;
}

// @func 0x000bedf0
void sub_00bedf0(Character* n)
{
    sub_086f1b0(n);
}

// @func 0x000bf0c0
void sub_00bf0c0(Character* n)
{
    npcAt<bool>(n,0xce0) = true;
}

// @func 0x000bf0d0
bool sub_00bf0d0(Character* n)
{
    auto p = npcCall<void*>(n,0x718);
    return p && sub_06c13d0(p);
}

// @func 0x000bf7f0
bool sub_00bf7f0(Character* n)
{
    auto h = npcAt<Unk_ProcessHandle>(n,0x1070);
    if (Unk_ProcessFromHandleUnchecked(h))
        return true;
    auto p = npcAt<Unk_1495080*>(n,0xf28);
    return p && sub_01be370(p);
}

// @func 0x000bf8e0
Process* sub_00bf8e0(Character* n)
{
    auto ctrl = npcCall<void*>(npcAt<void*>(n,0x610),0x40);
    return ctrl && npcCall<I32>(ctrl,0xa0) ? npcCall<Process*>(n,0x718) : nullptr;
}

// @func 0x000bf930
Process* sub_00bf930(Character* n)
{
    auto ctrl = npcCall<void*>(npcAt<void*>(n,0x610),0x48);
    return ctrl && npcCall<I32>(ctrl,0xa0) ? npcCall<Process*>(n,0x730) : nullptr;
}

// @func 0x000bf980
Unk_ProcessHandle sub_00bf980(Character* n)
{
    auto p = npcAt<Unk_1495080*>(n,0xf28);
    return p ? sub_01be320(p) : Unk_ProcessHandle{};
}

// @func 0x000c06b0
U32 sub_00c06b0(Character* n)
{
    return 0x5308479d;
}

// @func 0x000c0800
U32 sub_00c0800(void*)
{
    return 0xf19e22dc;
}

// @func 0x000c0810
U32 sub_00c0810(void*)
{
    return 0xf19e22dc;
}

// @func 0x000c0820
U32 sub_00c0820(void*)
{
    return 0xf19e22dc;
}

// @func 0x000c0830
void sub_00c0830(Process* n,bool enabled)
{
    auto& bits = npcAt<U64>(n,0xcd0);
    bits = (bits & ~(1ull<<53)) | (U64(enabled)<<53);
}

// @func 0x000c0870
bool sub_00c0870(Character* n)
{
    auto h = npcCall<Unk_ProcessHandle>(n,0x828);
    auto first = sub_04aac00(0);
    return h.m_pRec == first.m_pRec && h.m_id == first.m_id;
}

// @func 0x000c08a0
void sub_00c08a0(Character* n)
{
    if (auto p = npcCall<Process*>(n,0x718)) {
        if (auto props = npcAt<Unk_PropCtrlBase*>(n,0xf28))
            props->sub_07aa040(p);
        sub_0a7f5b0(p);
    }
}

// @func 0x000c0e20
void sub_00c0e20(Character* n)
{
    npcAt<U8>(n,0xcd5) |= 4;
}

// @func 0x000c0e30
void sub_00c0e30(Character* n)
{
    npcAt<U8>(n,0xcd5) &= ~4;
}

// @func 0x000c0e40
void sub_00c0e40(Character* n)
{
    npcAimIds(n,0x759ba391);
}

// @func 0x000c0e70
void sub_00c0e70(Character* n)
{
    npcAimIds(n,0);
}

// @func 0x000c1340
void sub_00c1340(void*)
{

}

// @func 0x000c1350
I32 sub_00c1350(void*)
{
    return 0;
}

// @func 0x000c19f0
void sub_00c19f0(Character* n,float value)
{
    npcAt<U32>(n,0x2b7c) = 0;
    npcAt<float>(n,0x2b80) = value;
}

// @func 0x000c1a10
void sub_00c1a10(Character* n,float value)
{
    sub_00c19f0(n,value);
    sub_00a4830(n,value);
}

// @func 0x000c2350
void sub_00c2350(Character* n,U32 id)
{
    if (sub_0bc4cb0(id,false)) {
        sub_0246d10((Unk_2469a0*)((U8*)n+0x1030),id);
        npcAt<bool>(n,0xce0) = true;
    }
}

// @func 0x000c2390
bool sub_00c2390(Character* n,I32 selector)
{
    U64 bit=(U64)(I64)selector;   // movsxd, then shr: a negative selector is a huge word index
    return ((&npcAt<U64>(n,0x29c0))[bit>>6] >> (bit&63)) & 1;
}

// @func 0x000c23b0
void sub_00c23b0(Character* n,I32 selector)
{
    U64 bit=(U64)(I64)selector;   // movsxd, then shr
    (&npcAt<U64>(n,0x29c0))[bit>>6] |= 1ull<<(bit&63);
    (&npcAt<U32>(n,0x29c8))[(I64)selector] = npcNow(n);
}

// @func 0x000c25b0
void sub_00c25b0(Character* n,I32 i)
{
    if (auto p = (&npcAt<PostGenerator*>(n,0xc30))[i])
        p->sub_06d3f10();
}

// @func 0x000c2720
const Unk_AiPostRef* sub_00c2720(Unk_Npc* n)
{
    return (const Unk_AiPostRef*)((U8*)n+0x1300);
}

// @func 0x000c29e0
void sub_00c29e0(U16* flags)
{
    *flags = 0;
}

// @func 0x000c2b20
void* sub_00c2b20(Character* n)
{
    auto k = npcAt<void*>(n,0xf40);
    auto p = k ? npcAt<void*>(k,0x118) : nullptr;
    return p ? npcAt<void*>(p,0xd28) : nullptr;
}

// @func 0x000c2b50
Unk_EnvAnalyzer* sub_00c2b50(Character* n)
{
    auto k = npcAt<void*>(n,0xf40);
    return k ? npcAt<Unk_EnvAnalyzer*>(k,0x128) : nullptr;
}

// @func 0x000c2c20
const void* sub_00c2c20(Character* n)
{
    return sub_00c2b20(n);
}

// @func 0x000c2c50
const Unk_EnvAnalyzer* sub_00c2c50(Unk_Npc* n)
{
    return sub_00c2b50((Character*)n);
}

// @func 0x000c2c70
bool sub_00c2c70(Character* n)
{
    auto k = npcAt<void*>(n,0xf40);
    auto p = k ? npcAt<void*>(k,0x118) : nullptr;
    if (p && (npcAt<U16>(p,4)&0x10))
        return true;
    auto group = npcAt<void*>(n,0xeb8);
    return group && (npcAt<U8>(group,0x6ce8)&1);
}

// @func 0x000c2d00
bool sub_00c2d00(Character* n)
{
    return npcCheckSkill(n,0);
}

// @func 0x000c2d40
bool sub_00c2d40(Character* n)
{
    return npcCheckSkill(n,21);
}

// @func 0x000c2d80
void sub_00c2d80(void*)
{

}

// @func 0x000c2d90
void sub_00c2d90(Unk_Npc*)
{

}

// @func 0x000c2da0
void sub_00c2da0(Unk_Npc*)
{

}

// @func 0x000c2db0
void sub_00c2db0(Unk_Npc*,U32)
{

}

// @func 0x000c2dc0
bool sub_00c2dc0(Character* n,bool current)
{
    auto p = (Unk_NavCharacter*)n;
    return (current ? sub_08682a0(p) : sub_086a2e0(p)) == 2;
}

// @func 0x000c2de0
bool sub_00c2de0(Character* n)
{
    auto pack = sub_0868880((Unk_NavCharacter*)n);
    if (pack && npcAt<U32>(pack,8)==0xac710201
        && ((npcAt<U16>(pack,0x1a4)&0x40) || (npcAt<U16>(pack,0x1a4)&0x80)))
        return true;
    return false;
}

// @func 0x000c2e10
bool sub_00c2e10(Character* n,const Unk_ActionPack* pack,float t)
{
    auto mutex = npcAt<Unk_ActionPackMutex*>(pack,0xc0);
    return mutex && (npcAt<U8>(pack,0xb4)&0x12) != 2 && sub_0895990(mutex,pack) && t>1;
}

// @func 0x000c2ed0
bool sub_00c2ed0(void*)
{
    return true;
}

// @func 0x000c2ee0
bool sub_00c2ee0(Character* n)
{
    return sub_0056a20(g_156a488,2) || (npcAt<U64>(n,0xcd0)&(1ull<<41));
}

// @func 0x000c3420
Unk_ProcessHandle sub_00c3420(Character* n)
{
    auto req = sub_02387d0(npcAt<void*>(n,0xf88));
    return req ? Unk_ProcessHandle{req->field_40,req->field_48} : Unk_ProcessHandle{};
}

// @func 0x000c3450
void sub_00c3450(void*)
{

}

// @func 0x000c3460
void sub_00c3460(void*)
{

}

// @func 0x000c3870
bool sub_00c3870(Character* n)
{
    auto group = npcAt<void**>(n,0xf78);
    if (group && *group)
        return sub_01b6e00(*group,n);
    if (auto k = npcAt<void*>(n,0xf40))
        return sub_021de90(k)->sub_01ffbd0()>0;
    return false;
}

// @func 0x000c3aa0
float sub_00c3aa0(const float* table,float t)
{
    float phase = (t-I32(t))*32;
    int i = I32(phase);
    float f = phase-i;
    return (1-f)*table[i]+f*table[i+1];
}

// @func 0x000c3ae0
float sub_00c3ae0(float t)
{
    return sub_00c3aa0(g_156fc6c,t);
}

// @func 0x000c42f0
bool sub_00c42f0(Character* n)
{
    // The handle sits in an 8-byte slot (rbp-8) of which only the low dword is written [V].
    struct { U32 m_hAp; U32 m_04; } h;   // UNRESOLVED: the type of the 8-byte local; m_04 is never touched
    h.m_hAp = npcAt<U32>(npcAt<void*>(n,0x600),0x3e8);
    auto pack = sub_0898540(&h);
    return pack && npcAt<U32>(pack,8) == 0xac710201;
}

// @func 0x000c4330
void* sub_00c4330()
{
    if (auto id = npcAt<U32>(g_15761d0,0x28c))
        if (auto def = sub_0bc4d50(id,0x24cb07f6,nullptr))
            return (void*)def;
    return (void*)sub_0bc4d50(0xa25a4331,0x24cb07f6,nullptr);
}

// @func 0x000c43d0
void sub_00c43d0(Character* n,Unk_AnimOverlays* overlays)
{
    if (overlays)
        overlays->sub_09ee180(npcCall<U32>(n,0xa88),false);
}

// @func 0x000c44b0
void* sub_00c44b0(Character* n)
{
    return (U8*)n+0xcb0;
}

// @func 0x000c44c0
void sub_00c44c0(Character* n,float t)
{
    npcAt<float>(n,0x10e4) = t;
}

// @func 0x000c44d0
U32 sub_00c44d0(Character* n)
{
    return npcAt<U32>(npcCall<void*>(n,0xa78),0x30);
}

// @func 0x000c44f0
void* sub_00c44f0(Character* n)
{
    return npcAt<void*>(n,0xf80);
}

// @func 0x000c4500
void* sub_00c4500(Character* n)
{
    return npcAt<void*>(n,0xf80);
}

// @func 0x000c4510
void* sub_00c4510(Character* n)
{
    return npcAt<void*>(n,0xf68);
}

// @func 0x000c4520
void* sub_00c4520(Character* n)
{
    return npcAt<void*>(n,0xf68);
}

// @func 0x000c4530
bool sub_00c4530(Process* n)
{
    return sub_05edbe0(n);
}

// @func 0x000c4540
bool sub_00c4540(Character* n)
{
    return npcAt<bool>(npcInfo(n),0xb8);
}

// @func 0x000c45a0
U32 sub_00c45a0(Character* n)
{
    return npcAt<U32>(n,0x10ac);
}

// @func 0x000c45b0
void* sub_00c45b0(Character* n)
{
    return npcAt<void*>(n,0x10b0);
}

// @func 0x000c45c0
U32 sub_00c45c0(Character* n)
{
    RECON_ASSERT(npcAt<void*>(n,0xec8),"m_pSpawnInfo",".\\game/ai/agent/npc.h","GetSpawnInfo",0x301);
    return npcAt<U32>(npcAt<void*>(n,0xec8),0x5c);
}

// @func 0x000c4620
I32 sub_00c4620(void*)
{
    return 1;
}

// @func 0x000c4630
I32 sub_00c4630(void*)
{
    return 0;
}

// @func 0x000c4640
bool sub_00c4640(Character* n)
{
    return npcAt<U32>(n,0xcd0)&8;
}

// @func 0x000c4650
bool sub_00c4650(Character* n)
{
    const auto& h = npcAt<Unk_ProcessHandle>(n,0x10c0);
    return Unk_ProcessFromHandleUnchecked(h) != nullptr;
}

// @func 0x000c4690
void* sub_00c4690(Character* n)
{
    return (U8*)n+0xc50;
}

// @func 0x000c46a0
void* sub_00c46a0(Character* n)
{
    return npcAt<void*>(npcInfo(n),8);
}

// @func 0x000c4700
void sub_00c4700(Character* n,void* p,I32 mode)   // INFERRED: wider than a byte, the tail call re-extends dl
{
    sub_0871f90((Unk_NavCharacter*)n,p,mode);
}

// @func 0x000c4710
PostGenerator* sub_00c4710(Character* n,I32 i)
{
    return (&npcAt<PostGenerator*>(n,0xc30))[i];
}

// @func 0x000c4720
bool sub_00c4720(Character* n)
{
    return npcAt<U16>(n,0xcd8)&0x2000;
}

// @func 0x000c4730
I32 sub_00c4730(void*)
{
    return 1;
}

// @func 0x000c4740
I32 sub_00c4740(void*)
{
    return 1;
}

// @func 0x000c4750
I32 sub_00c4750(void*)
{
    return 1;
}

// @func 0x000c4760
I32 sub_00c4760(void*)
{
    return 0;
}

// @func 0x000c4770
void sub_00c4770(void*)
{

}

// @func 0x000c4780
I32 sub_00c4780(void*)
{
    return 0;
}

// @func 0x000c4790
bool sub_00c4790(void*)
{
    return true;
}

// @func 0x000c47a0
float sub_00c47a0(Character* n)
{
    return 1.f;
}

// @func 0x000c47b0
bool sub_00c47b0(void*)
{
    return true;
}

// @func 0x000c47c0
I32 sub_00c47c0(void*)
{
    return 0;
}

// @func 0x000c47d0
bool sub_00c47d0(Character* n,U32* out)
{
    *out = 0;
    return false;
}

// @func 0x000c47e0
I32 sub_00c47e0(void*)
{
    return 0;
}

// @func 0x000c47f0
bool sub_00c47f0(void*)
{
    return true;
}

// @func 0x000c4800
void sub_00c4800(Character* n)
{
    npcAt<U8>(n,0xcd9) &= ~0x20;
}

// @func 0x000c4810
void sub_00c4810(Character* n)
{
    npcAt<U8>(n,0xcd9) |= 0x20;
}

// @func 0x000c4820
void sub_00c4820(void*)
{

}

// @func 0x000c4830
void sub_00c4830(void*)
{

}

// @func 0x000c4840
void sub_00c4840(void*)
{

}

// @func 0x000c4850
bool sub_00c4850(void*)
{
    return true;
}

// @func 0x000c4860
I32 sub_00c4860(void*)
{
    return 0;
}

// @func 0x000c4870
void sub_00c4870(void*)
{

}

// @func 0x000c4880
void sub_00c4880(void*)
{

}

// @func 0x000c4890
I32 sub_00c4890(void*)
{
    return 0;
}

#include "unk/game-net.h"
#include "unk/level.h"
#include "unk/ailib.h"
#include "unk/ndlib-util.h"

void* operator new(size_t);
extern U8 g_14803e8[],g_1480430[],g_1480478[];
extern U32 g_156fb28,g_156ff80[];
struct Unk_AiWeaponSkill;
struct Unk_1495080;
struct Unk_Mat44;
void sub_00ad810(Character*);
void sub_022fd30(void*,Character*);
void* sub_0023c10(Character*,bool);
bool sub_0027960(void*,U32);
void* sub_0028200(void*);
void FadeOutRagdollPower(float,Character*);
EntitySpawner* sub_07a0730(const Unk_LevelMgr*,U32);
void sub_0868c70(Unk_NavCharacter*,const Unk_Mat44*,const Locator*,const Locator*);
U32 sub_06c11b0(void*);
Process* sub_049c950(Process*);
Process* sub_03aded0(Process*);
bool sub_020d0c0(const Unk_AiEntity*,I32,Unk_AiFrame);
Unk_ProcessHandle sub_01be320(const Unk_1495080*);
bool sub_0be8670(U32,const U32*);
Unk_Vec4 sub_02118a0(const Unk_AiEntity*,const Unk_Vec4&);

// Calls across TUs where only a file-local receiver layout has been reconstructed.
void finishState105(void*) asm("_ZN19Unk_ProcessStateObjD2Ev");
void finishCast105(void*) asm("_ZN12ICollCastJobD2Ev");
void initCast105(void*) asm("_ZN13Unk_958RayJobC1Ev");
void initFrame105(void*) asm("_ZN10BoundFrameC2Ev");
U32 animId105(const void*) asm("_ZNK21Unk_AnimStateInstance11sub_09e2b40Ev");
bool checkItem105(void*) asm("_ZN17ProcessWeaponBase11sub_06c1390Ev");
U64 base470105(Character*,U64) asm("_ZN9Character6vf_470Em");
void* modifier105(void*,int) asm("_ZN18Unk_JointModifiers11GetModifierEi");
void zoneSpawner105(void*,const EntitySpawner*,float) asm("_ZN12Unk_ZoneInfo14SetFromSpawnerEPK13EntitySpawnerf");
void clearZone105(void*) asm("_ZN12Unk_ZoneInfo5ClearEv");
const Unk_AiWeaponSkill* skill105(const void*) asm("_ZNK12NpcSpawnInfo11sub_01a8ed0Ev");
U32 skillId105(const void*) asm("_ZNK12NpcSpawnInfo11sub_01a8e60Ev");
void setLook105(void*,const ResolvedLook*) asm("_ZN12NpcSpawnInfo11sub_01a8e10EPK12ResolvedLook");
void props105(void*,const void*) asm("_ZN15Unk_PropControl11sub_07a8100EPKv");
U32 base5e0105(Character*,U64,U64) asm("_ZN12NdGameObject6vf_5e0Emm");

static void* spawn105(const void* n,I32 line=0x301)
{
    auto& p = npcAt<void*>(n,0xec8);
    RECON_ASSERT(p,"m_pSpawnInfo",".\\game/ai/agent/npc.h","GetSpawnInfo",line);
    return p;
}

void sub_00a2e50(Character*,Process*,void*);
const void* propDef105(const void*,I32) asm("_ZNK15Unk_PropControl11sub_07a9a80Ei");
Process* propAt105(const void*,I32) asm("_ZNK15Unk_PropControl11sub_07a9990Ei");
void propRemove105(void*,Process*) asm("_ZN15Unk_PropControl11sub_07aa040EP7Process");
I32 propIndex105(const void*,U32) asm("_ZNK15Unk_PropControl11sub_07a96d0Ej");
void base298105(Character*,U64,U64) asm("_ZN12NdGameObject6vf_298Emm");
void base580105(Character*,U64,float,float) asm("_ZN12NdGameObject6vf_580Emff");
void base150105(Character*) asm("_ZN9Character6vf_150Ev");
extern U8 g_15eed78[];

const char* sub_0874ca0(U32,bool);
I32 sub_086a380(Process*);
void sub_0869fc0(Character*,float);
void sub_086a330(Process*,I32);
void sub_06da320(Unk_AiPostRef*,const Unk_AiPostRef*);
const char* sub_08684c0(const Unk_NavCharacter*,I32);
bool sub_008e8a0(U32*,U32);
void sub_01d90c0(void*);
Unk_AiFrame sub_020b3c0(const Unk_AiEntity*,I32);
void* sub_07e0050(Process*);
void* sub_0acf4e0(void*);
bool sub_0c74440(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&);
const U32* const* sub_0246d20(void*);
bool sub_020bc70(const Unk_AiEntity*,Unk_AiFrame,I32,float);
bool sub_00936d0(Character*,Process*);
Unk_ProcessHandle sub_04aac00(I32);
bool sub_00d18f0(Unk_NpcManager*,Process*);
bool sub_00c1e90(Character*,void*,const Unk_Vec4*,I32,I32);
U32 sub_06c0f30(const void*);

// @func 0x0009aac0
void sub_009aac0(Character* n,const void* entry)
{
    npcAt<U64>(n,0xcd0) |= 1ull<<59;
    auto mode = npcAt<U32>(entry,0x40);
    npcAt<U32>(n,0xcec) = mode;
    auto& flags = npcAt<U16>(n,0xcd8);
    flags = (flags&~2) | ((npcAt<U8>(entry,0x44)>>1)&2);
    if (mode==3)
        if (auto coord = npcAt<void*>(n,0xeb8))
            sub_01d90c0(coord);
}

// @func 0x0009dc00
void sub_009dc00(void* self)
{
    npcAt<void*>(self,0) = g_14803e8+16;
    npcAt<I32>(self,0x20) = 0;
    npcAt<U64>(self,0x24) = 0xc000000000000000;   // one 8-byte store covering +0x24 (0) and +0x28 (0xc0000000)
}

// @func 0x0009e2b0
U32 sub_009e2b0(Character* n,U64 arg,const void* source)
{
    if (auto props = npcAt<void*>(n,0xf28))
        props105(props,source);
    auto result = base5e0105(n,arg,(U64)source);
    if (auto dm = npcAt<void*>(n,0xf80))
        ((Dismemberment*)dm)->sub_01ac580((const Unk_DmSet*)source,false);
    return result;
}

// @func 0x0009f080
void sub_009f080(Character* n,void* out)
{
    base470105(n,(U64)out);
    if (!npcCall<bool>(n,0x6c0))
        npcAt<U32>(out,8) = 0x977a1f3d;
}

// @func 0x0009f8a0
void sub_009f8a0(Character* n)
{
    {
        Unk_NpcManagerAccessB access;
        sub_00d18f0(access.m_pMgr,(Process*)n);
    }
    base150105(n);
}

// @func 0x000a0490
void sub_00a0490(Character* n)
{
    if (npcAt<void*>(n,0xf58))
        sub_00ad810(n);
}

// @func 0x000a0560
void sub_00a0560(Character* n,const Unk_Mat44* transform,const Locator* from,const Locator* to)
{
    if (auto skill = npcAt<void*>(n,0xf58))
        npcCall<void>(skill,0xa0,transform,from,to);
    sub_0868c70((Unk_NavCharacter*)n,transform,from,to);
}

// @func 0x000a0640
bool sub_00a0640(const void* instance,void*,bool* found)
{
    if (animId105(instance)!=g_156fb28)
        return true;
    *found = true;
    return false;
}

// @func 0x000a0880
bool sub_00a0880(Character* n)
{
    auto params = npcAt<void*>(n,0xec0);
    if (params && !npcAt<U8>(params,0xb8))
        return false;
    auto group = sub_021de90(npcAt<void*>(n,0xf40));
    for (I32 i=0; i<group->sub_01ffbd0(); ++i) {
        auto entity = group->GetThreat(i);
        if (entity && entity->field_48==3 && !(npcAt<U8>(entity,0x1fd)&0x40))
            return true;
    }
    return false;
}

// @func 0x000a1110
void sub_00a1110(Character* n)
{
    if (npcAt<void*>(n,0xf58))
        sub_00ad810(n);
}

// @func 0x000a1430
void sub_00a1430(Character* n,bool enabled)
{
    auto& flags = npcAt<U32>(npcConfig(n,0x303),0);
    flags = (U32(enabled)<<21) | (flags&~0x200000u);
}

// @func 0x000a1500
void sub_00a1500(Character* n,U32 index)
{
    void* config = npcConfig(n,0x303);
    npcAt<U64>(config,0x20) &= ~(1ull<<(index&63));
}

// @func 0x000a1650
bool sub_00a1650(Character* n,Process* other)
{
    if (other && npcAt<U32>(other,0x30)==0xa5a63e9b && !(npcAt<U8>(npcConfig(n),0)&0x10))
        return false;
    return sub_00936d0(n,other);
}

// @func 0x000a1b10
void sub_00a1b10(Character* n,bool enabled,const char*,U32,const char*)
{
    auto& until = npcAt<I32>(n,0x42a8);
    if (!enabled) {
        npcAt<U8>(n,0xcd9) &= ~1;
        until = 0xc0000000;
        return;
    }
    auto skill = sub_0276670(npcAt<void*>(n,0xf10),0);
    until = skill && (npcAt<U8>(skill,0x7e)&1) && (npcAt<U8>(n,0x1290)&4)
            ? 0x70000000 : npcNow(n)+4500;
    npcAt<U8>(n,0xcd9) |= 1;
}

// @func 0x000a2950
I32 sub_00a2950(Character* n,Unk_NetAttack* attack,Unk_ArmorDamageList* list)
{
    return sub_003b280((NetCharacter*)n,attack,list);
}

// @func 0x000a3c10
void sub_00a3c10(Character* n,void* arg,U32 id,bool flag)
{
    if (Unk_TypeRecordIsA(((Process*)n)->field_38,&g_15790d0))
        npcCall<void>(n,0xe68,arg,id,flag);
    npcCall<void>(n,0xe60,arg,id,flag);
}

// @func 0x000a3c90
bool sub_00a3c90(Character* n)
{
    return (npcAt<U32>(n,0xcd0)&0x40000) && npcAt<U8>(npcInfo(n),0xb9);
}

// @func 0x000ac210
void sub_00ac210(Character* n)
{
    auto props = npcAt<void*>(n,0xf28);
    if (!props)
        return;
    if (auto p = npcCall<Process*>(n,0x718)) {
        propRemove105(props,p);
        sub_0a7f5b0(p);
    }
    if (auto control = npcCall<void*>(npcAt<void*>(n,0x610),0x40))
        npcCall<void>(control,0xa8,0,0,0);
}

// @func 0x000aca90
void sub_00aca90(Character* n)
{
    auto props = npcAt<void*>(n,0xf28);
    if (!props)
        return;
    for (I32 i=npcAt<I32>(props,0x38)-1; i>=0; --i) {
        auto def = propDef105(props,i);
        if (def && npcAt<I32>(def,0x28)==5)
            if (auto p = propAt105(props,i))
                sub_00a2e50(n,p,nullptr);
    }
}

// @func 0x000ad940
void sub_00ad940(Character* n)
{
    if (npcAt<void*>(n,0xf58))
        sub_00ad810(n);
    npcAt<U64>(npcConfig(n,0x303),0x20) = 0;
}

// @func 0x000ad9b0
bool sub_00ad9b0(Character* n)
{
    return npcAt<U64>(npcConfig(n),0x20)==0;
}

// @func 0x000ade70
bool sub_00ade70(Unk_Npc* n)
{
    auto item = npcCall<void*>(n,0x718);
    if (!item)
        return false;
    npcCall<void>(npcAt<void*>(n,0x610),0x48);
    if (sub_06c11b0(item)!=13 && npcCall<bool>(item,0x6c8))
        return true;
    return false;
}

// @func 0x000b1560
void sub_00b1560(Character* n)
{
    npcAt<U8>(npcConfig(n,0x303),0) &= ~0x20;
}

// @func 0x000b15c0
void sub_00b15c0(Character* n,const Unk_Vec4* pos)
{
    auto config = npcConfig(n,0x303);
    npcAt<Unk_Vec4>(config,0x10) = *pos;
    npcAt<U8>(config,0) |= 0x20;
}

// @func 0x000b1660
void sub_00b1660(I32* out,Character* n)
{
    auto now = npcNow(n);
    *out = now-npcAt<U32>(npcConfig(n),0x60);
}

// @func 0x000b16e0
Unk_AiFrame sub_00b16e0(Character* n)
{
    auto e = sub_009c740(n);
    Unk_AiFrame result;
    result.m_value = 0;
    if (e)
        result = sub_020c9f0(e,sub_020b3c0(e,2));
    return result;
}

// @func 0x000b18f0
void sub_00b18f0(Unk_Npc* n,I32 mode)
{
    auto p = (Unk_NavCharacter*)n;
    sub_08684c0(p,mode);
    sub_08684c0(p,sub_08682a0(p));
    npcAt<I32>(n,0xeb0) = mode;
    npcAt<U8>(n,0xcd2) |= 0x10;
    sub_0869fc0((Character*)n,-1);
    if ((I32)sub_086a2e0(p)==mode)
        return;
    sub_086a1d0((Character*)n,npcAt<I32>(n,0xeb0),-1);
}

// @func 0x000b1960
void sub_00b1960(Character* n,I32 mode)
{
    sub_0874ca0(mode,false);
    sub_0874ca0(sub_086a380((Process*)n),false);
    npcAt<I32>(n,0xeb4) = mode;
    npcAt<U8>(n,0xcd2) |= 0x20;
    sub_0869fc0(n,-1);
    if (sub_086a380((Process*)n)==mode)
        return;
    sub_086a330((Process*)n,mode);
}

// @func 0x000b1a00
void sub_00b1a00(Character* n,void* arg)
{
    npcAt<U8>(n,0xcd2) &= ~0x30;
    npcCall<void>(npcAt<void*>(n,0xf58),0x38,n,arg);
    npcAt<U8>(npcAt<void*>(n,0xf58),0x7e) &= ~4;
}

// @func 0x000b4540
void sub_00b4540(Character* n)
{
    auto now = (I32)npcNow(n);
    auto& next = npcAt<I32>(n,0xc10);
    if (now>next) {
        sub_04f5690(g_15eed78,0x4cb70070,n,0,0,0);
        next = now+(I32)(npcAt<float>(g_15eed78,0x10)*300);
    }
}

// @func 0x000b74c0
void sub_00b74c0(Character* n)
{
    sub_022fd30((U8*)n+0xcf0,n);
}

// @func 0x000b7800
void sub_00b7800(Character* n,I32 index)
{
    alignas(16) U8 info[0x70];
    using Fn = void(*)(void*,Character*,I32);
    (*(Fn**)n)[0xdb0/8](info,n,index);
    auto type = npcAt<U32>(info,0x64);
    if (type==0x73a572e6)
        npcAt<U8>(n,0xe74) = 0;
    else if (type==0x1fe52103)
        npcAt<U8>(n,0xe75) = 0;
    else if (npcAt<I32>(n,0xe7c)==index)
        npcAt<I32>(n,0xe7c) = -1;
}

// @func 0x000b85d0
void sub_00b85d0(Character* n,U32 id,float radius)
{
    if (auto spawner = sub_07a0730(Unk_GetLevelMgr(),id))
        zoneSpawner105((U8*)n+0x42d0,spawner,radius);
    else
        clearZone105((U8*)n+0x42d0);
}

// @func 0x000ba8c0
float sub_00ba8c0(Character* n,bool alt)
{
    auto p = sub_00ba600((Process*)n);
    if (!p)
        return 0.5f;
    return npcAt<float>(p,(npcAt<U8>(n,0x494)&2) ? (alt ? 0x664 : 0x660) : 0x668);
}

// @func 0x000ba910
Unk_Vec4 sub_00ba910(Character* n,bool alt)
{
    auto p = sub_00ba600((Process*)n);
    if (!p)
        return _mm_setzero_ps();
    return npcAt<Unk_Vec4>(p,(npcAt<U8>(n,0x494)&2) ? (alt ? 0x630 : 0x620) : 0x640);
}

// @func 0x000baab0
bool sub_00baab0(Character* n)
{
    if (!(npcAt<U8>(n,0xcd0)&0x40))
        return false;
    auto h = sub_04aac00(0);
    return Unk_ProcessFromHandleUnchecked(h) && (npcAt<U8>(n,0x494)&2) &&
           g_1645f10.sub_07ce520(npcAt<U8>(n,0x178),sub_0062b50(0));
}

// @func 0x000bab30
bool sub_00bab30(Character* n,Unk_ProcessHandle h,float seconds)
{
    auto entity = sub_00bab90(n,h);
    if (!entity)
        return false;
    Unk_AiFrame limit;
    limit.m_value = (I32)(seconds*300);
    return sub_020d0c0(entity,-1,limit);
}

// @func 0x000baca0
Unk_Vec4 sub_00baca0(Character* n)
{
    auto entity = sub_009c740(n);
    return entity ? sub_02118a0(entity,sub_020cc60(entity)) : Unk_Vec4(_mm_setzero_ps());
}

// @func 0x000bae10
bool sub_00bae10(Character* n,Unk_AiFrame limit)
{
    auto e = sub_009c740(n);
    return e && (sub_020d0c0(e,-1,limit) || sub_020bc70(e,limit,-1,0));
}

// @func 0x000bb070
bool sub_00bb070(Character* n,Process* target,const Unk_Vec4& a,const Unk_Vec4& b,float scale)
{
    if (!target)
        return false;
    auto sphere = npcAt<Unk_Vec4>(sub_0acf4e0(sub_07e0050(target)),0);
    sphere.m[3] *= scale<0 ? 0 : scale;
    return sub_0c74440(sphere,a,b);
}

// @func 0x000bda60
Unk_ProcessHandle sub_00bda60(Character* n)
{
    auto active = npcCall<void*>(npcAt<void*>(n,0x610),0x40);
    if (!active || !npcCall<I32>(active,0xa0))
        return {};
    auto props = npcAt<Unk_1495080*>(n,0xf28);
    return props ? sub_01be320(props) : Unk_ProcessHandle{};
}

// @func 0x000bdb60
void sub_00bdb60(Character* n,float time)
{
    if (auto mod = modifier105(npcCall<void*>(n,0x308),2))
        npcCall<void>(mod,0x68);
    FadeOutRagdollPower(time,n);
}

// @func 0x000bdbb0
Unk_ProcessStateObj* sub_00bdbb0(const Unk_StateRecord* record,void*)
{
    auto s = (Unk_ProcessStateObj*)::operator new(0x18);
    npcAt<void*>(s,0) = g_1480478+16;
    npcAt<const Unk_StateRecord*>(s,0x10) = record;
    return s;
}

// @func 0x000be850
Unk_ProcessStateObj* sub_00be850(const Unk_StateRecord* record,void*)
{
    auto s = (U8*)::operator new(0x200);
    npcAt<void*>(s,0) = g_1480430+16;
    initCast105(s+0x30);
    initFrame105(s+0x100);
    npcAt<U32>(s,0x1d0) = 0;
    npcAt<Unk_Vec4>(s,0x1f0).m = _mm_setzero_ps();
    npcAt<const Unk_StateRecord*>(s,0x10) = record;
    return (Unk_ProcessStateObj*)s;
}

// @func 0x000be8d0
U32 sub_00be8d0(Unk_Npc* n)
{
    return npcAt<U32>(spawn105(n),0x60);
}

// @func 0x000bf210
const Unk_AiWeaponSkill* sub_00bf210(Character* n)
{
    return skill105(spawn105(n));
}

// @func 0x000bf400
U32 sub_00bf400(Character* n)
{
    return skillId105(spawn105(n));
}

// @func 0x000bf460
U32 sub_00bf460(Process* n)
{
    if (auto p = npcCall<void*>(n,0x718))
        return sub_06c0f30(p);
    if (auto entry = npcCall<U32*>(n,0xd30))
        return *entry;
    auto props = npcAt<void*>(n,0xf28);
    if (!props)
        return 0;
    auto index = propIndex105(props,4);
    auto def = index>=0 ? propDef105(props,index) : nullptr;
    return def ? StringToStringId(npcAt<const char*>(def,0x30),true) : 0;
}

// @func 0x000c0540
void sub_00c0540(Character* n,const ResolvedLook* look)
{
    setLook105(spawn105(n,0x300),look);
}

// @func 0x000c05a0
float sub_00c05a0(Character* n,const void* arg)
{
    auto info = npcAt<void*>(n,0x1008);
    if (!arg || !info)
        return 1;
    auto entries = npcAt<U8*>(info,0x18);
    if (!entries || (npcAt<U32>(arg,0xac)&0xe000)!=0x4000)
        return 1;
    auto source = npcAt<void*>(arg,0xe8);
    auto id = source ? npcAt<U32>(source,0x30) : 0;
    if (id)
        for (U32 i=0; i<npcAt<U32>(info,0x10); ++i)
            if (npcAt<U32>(entries,i*16)==id)
                return npcAt<float>(entries,i*16+4);
    return 1;
}

// @func 0x000c08e0
void* sub_00c08e0(Character* n)
{
    auto p = npcCall<Process*>(n,0xb90);
    if (auto player = sub_049c950(p))
        return npcCall<void*>(npcAt<void*>(player,0x1170),0x120);
    auto other = sub_03aded0(p);
    return other ? (U8*)other+0xc7a0 : nullptr;
}

// @func 0x000c0c80
bool sub_00c0c80(Character* n)
{
    auto k = npcAt<void*>(n,0xf40);
    auto search = k ? npcAt<void*>(k,0x118) : nullptr;
    if (search && (npcAt<U16>(search,4)&0x10))
        return true;
    auto active = npcAt<Unk_Skill*>(n,0xf58);
    if (!active)
        return false;
    if (active!=sub_0276670(npcAt<void*>(n,0xf10),12) && active!=sub_0276670(npcAt<void*>(n,0xf10),8))
        return false;
    return true;
}

// @func 0x000c1e10
float sub_00c1e10(Character* n,I32 mode)
{
    auto info = sub_0246d20((U8*)n+0x1030);
    if (!info)
        return 0;
    if (mode==3 && !npcAt<U8>(info,8))
        return npcAt<float>(info,12);
    return npcCall<bool>(n,0x740) ? npcAt<float>(info,12) : 10*npcAt<float>(info,16);
}

// @func 0x000c2190
bool sub_00c2190(Character* n,void* out,I32 a,I32 b)
{
    auto e = sub_009c740(n);
    if (!e)
        return false;
    auto cur = sub_020cc60(e);
    auto pos = sub_020b6c0(e,cur);
    return sub_00c1e90(n,out,&pos,a,b);
}

// @func 0x000c22b0
I32 sub_00c22b0(Character* n)
{
    auto item = npcCall<void*>(n,0x718);
    return !item ? 0 : checkItem105(item) ? 1 : 2;
}

// @func 0x000c22e0
void sub_00c22e0(Character* n,I32 index)
{
    U32 id = 0;
    sub_008e8a0(&id,index);
    npcAt<U32>(spawn105(n,0x300),4) = id;
}

// @func 0x000c23e0
bool sub_00c23e0(Character* n)
{
    U32 count;
    auto selectors = npcCall<I32*>(n,0xd90,&count);
    for (U32 i=0; i<count; ++i) {
        I32 s = selectors[i];
        if (s!=-1 && s && !sub_00c2390(n,s))
            return false;
    }
    return true;
}

// @func 0x000c25d0
void sub_00c25d0(Unk_Npc* n)
{
    for (int i=0; i<4; ++i)
        if (auto gen = npcAt<PostGenerator*>(n,0xc30+i*8))
            gen->sub_06d3f10();
}

// @func 0x000c2730
bool sub_00c2730(Character* n)
{
    Unk_AiPostRef post;
    sub_06da320(&post,(const Unk_AiPostRef*)((U8*)n+0x1300));
    return sub_06dab00(&post) && (npcAt<U8>(n,0x2a18) ||
           (post.m_3a!=-1 && npcAt<U8>(n,0x2a18+post.m_3a)));
}

// @func 0x000c27a0
void* sub_00c27a0()
{
    return npcAt<void*>(Unk_NpcManagerAccessB().m_pMgr,0x458);
}

// @func 0x000c29f0
void sub_00c29f0(Character* n,U32 id,float a,float b)
{
    base580105(n,id,a,b);
    auto& props = npcAt<void*>(n,0xf28);
    for (U32 i=0; i<npcAt<U32>(props,0x38); ++i) {
        auto p = propAt105(props,i);
        if (p && npcAt<U32>(p,0x30)==0xe5a1dfe0)
            npcCall<void>(p,0x580,id,a,b);
    }
}

// @func 0x000c2cb0
bool sub_00c2cb0(Character* n)
{
    auto k = npcAt<void*>(n,0xf40);
    auto search = k ? npcAt<void*>(k,0x118) : nullptr;
    if (!search)
        return false;
    I32 phase = npcAt<I32>(search,0xaf0);
    return phase>=0 && phase%3==1;
}

// @func 0x000c2e60
void sub_00c2e60(Character* n,void* arg,U32 value)
{
    base298105(n,(U64)arg,value);
    auto& props = npcAt<void*>(n,0xf28);
    for (U32 i=0; i<npcAt<U32>(props,0x38); ++i)
        if (auto p = propAt105(props,i))
            npcCall<void>(p,0x298,arg,value);
}

// @func 0x000c38c0
bool sub_00c38c0(Character* n,U32 id)
{
    auto p = sub_0023c10(n,false);
    return p && sub_0027960(p,id);
}

// @func 0x000c38f0
bool sub_00c38f0(Character* n)
{
    auto p = sub_0023c10(n,false);
    if (!p)
        return false;
    auto handle = sub_0028200(p);
    auto entry = npcAt<void*>(handle,0);
    auto id = npcAt<U32>(handle,8);
    return entry && id && npcAt<U32>(entry,4)==id && (npcAt<U8>(entry,0x5e)&4);
}

// @func 0x000c3b30
void sub_00c3b30(Character* n,bool force)
{
    if (npcCall<bool>(n,0x420) || force) {
        npcAt<U32>(n,0x10d8) = npcNow(n);
        if (npcCall<bool>(g_156a488,0x50))
            npcAt<U32>(n,0xf08) = npcNow(n);
    }
}

// @func 0x000c3b90
void sub_00c3b90(Character* n,bool force)
{
    if (npcCall<bool>(n,0x420) || force) {
        npcAt<U32>(n,0x10dc) = npcNow(n);
        npcAt<U32>(n,0x10d8) = npcNow(n);
        if (npcCall<bool>(g_156a488,0x50))
            npcAt<U32>(n,0xf08) = npcNow(n);
    }
}

// @func 0x000c4370
bool sub_00c4370(Process* p,const void* data)
{
    auto entries = (const U32*)data;
    for (; entries[1]; entries+=2)
        if (entries[0]==p->field_8c && sub_0be8670(entries[1],g_156ff80))
            return true;
    return false;
}

// @func 0x000c4410
void sub_00c4410(Unk_ProcessStateObj* s)
{
    npcAt<void*>(s,0) = g_1480430+16;
    finishCast105((U8*)s+0x30);
    finishState105(s);
}

// @func 0x000c4440
void sub_00c4440(Unk_ProcessStateObj* s)
{
    sub_00c4410(s);
    ::operator delete(s);
}

// @func 0x000c4480
void sub_00c4480(Unk_ProcessStateObj* s)
{
    finishState105(s);
}

// @func 0x000c4490
void sub_00c4490(Unk_ProcessStateObj* s)
{
    finishState105(s);
    ::operator delete(s);
}


#include "unk/nav.h"
#include "unk/anim-layer.h"
struct Unk_AiLevel233;
struct Unk_SfxSpawnInfo;
struct Unk_1495080;
struct Unk_NavCharacter;
struct Unk_CoverActionPack;

extern U32 g_156fb24;
void sub_0702e10(Unk_SfxSpawnInfo*,U32,Unk_ProcessHandle,U32,U32,U32);
bool sub_0094d60(Character*);
bool sub_008e840(U32*,U32);
Unk_ProcessFrames sub_01d4e90(const Unk_AiLevel233*);
void sub_00b86e0(Character*);
Process* sub_01be2d0(const Unk_1495080*);
void setSkills105(void*,U32,U32) asm("_ZN12NpcSpawnInfo11sub_01a8770Ejj");
Locator base258105(Character*,U32) asm("_ZN12NdGameObject6vf_258Emm");
const void* sub_05e3330();
bool sub_08a8b20(Unk_CoverActionPack*, Process*);
bool sub_086b8d0(Unk_NavCharacter*);
void sub_06da0e0(void*);
static bool snapshotFlag105(Character* n)
{
    auto h=npcCall<Unk_ProcessHandle>(n,0x800);
    auto p=Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
    if (!p || !p->field_80 || !sub_0a73a90((const ProcessSnapshot*)p->field_80)) return false;
    auto type=sub_05e3330();
    auto snap=p->field_80;
    return snap && Unk_TypeRecordIsA(npcAt<void*>(snap,8),type) && (npcAt<U8>(snap,0xa0)&1);
}

static __m128 cross105(__m128 a,__m128 b)
{
    return _mm_permute_ps(a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9),9);
}

// File-local: the demeanor index sits in an 8-byte slot [V rbp-0x18 at 0x993f7].
// The placement of a class object: INFERRED a 4-byte wrapper; UNRESOLVED: the original type.
struct Unk_DemeanorIndexSlot
{
    U32 m_value;
};

// @func 0x000993e0
I32 sub_00993e0(Character* n)
{
    I32 fallback=npcCall<I32>(n,0xbf8);
    Unk_DemeanorIndexSlot index;
    index.m_value=0;
    return sub_008e840(&index.m_value,npcAt<U32>(spawn105(n),4)) ? (I32)index.m_value : fallback;
}

// @func 0x0009a020
void sub_009a020(Character* n)
{
    auto info=spawn105(n,0x300);
    sub_00b85d0(n,npcAt<U32>(info,0x38),npcAt<float>(info,0x78));
    npcAt<U8>(n,0xcd5)&=~0x10;
}

// @func 0x0009cde0
bool sub_009cde0(Character* n)
{
    return (npcAt<U64>(n,0xcd0)&(1ull<<53)) || snapshotFlag105(n);
}

// @func 0x000a1120
bool sub_00a1120(Unk_Npc* n)
{
    auto knowledge=npcAt<void*>(n,0xf40);
    auto elapsed=sub_01d4e90(npcAt<Unk_AiLevel233*>(knowledge,0x110));
    return npcAt<I32>(&elapsed,0)>(I32)(npcAt<float>(npcInfo(n),0x80)*300);
}

// @func 0x000a1200
float sub_00a1200(Unk_Npc* n,U32 id)
{
    auto skill=npcAt<void*>(n,0xf58);
    float scale=skill ? npcCall<float>(skill,0x90,n,id) : 1.f;
    return scale*npcAt<float>(npcInfo(n),0x84)*npcAt<float>(n,0x1110);
}

// @func 0x000a1b90
void sub_00a1b90(Character* n)
{
    if (!(npcAt<U8>(n,0xcd9)&1)) return;
    auto skill=sub_0276670(npcAt<void*>(n,0xf10),0);
    bool enabled=skill && (npcAt<U8>(skill,0x7e)&1) && (npcAt<U8>(n,0x1290)&4);
    auto& until=npcAt<I32>(n,0x42a8);
    if ((!enabled && until==0x70000000) || (I32)npcNow(n)>until) {
        npcAt<U8>(n,0xcd9)&=~1;
        until=0xc0000000;
    }
}

// @func 0x000a1db0
U8 sub_00a1db0(void* self)
{
    auto h=npcAt<Unk_ProcessHandle>(self,8);
    auto p=Unk_ProcessFromHandle(h);
    if (!p) return sub_0062a30();
    sub_0062a30();
    return npcAt<U8>(p,0x178);
}

// @func 0x000a3fb0
bool sub_00a3fb0(Character* n,const Unk_Vec4* pos,bool)
{
    npcAt<U8>(n,0xcd3)|=0x80;
    auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
    auto q=parent->m_rot.m;
    auto v=pos->m-parent->m_pos.m;
    auto c=cross105(v,q);
    auto delta=c*_mm_permute_ps(q,0xff)+cross105(c,q);
    npcAt<Unk_Vec4>(n,0x10f0).m=v+(delta+delta);
    return true;
}

// @func 0x000a4b70
bool sub_00a4b70(Character* n)
{
    return !snapshotFlag105(n) && npcCall<bool>(n,0x6d0);
}

// @func 0x000a6c50
void sub_00a6c50(Character* n)
{
    auto h=npcAt<Unk_ProcessHandle>(g_15f3600,0xb0);
    if (Unk_ProcessFromHandleUnchecked(h)) return;
    alignas(16) U8 info[0x220];
    Unk_ProcessHandle parent={};
    if (n) {
        parent.m_pRec=npcAt<Unk_ProcessHandleRec*>(n,0x78);
        parent.m_id=npcAt<U32>(n,0x8c);
    }
    sub_0702e10((Unk_SfxSpawnInfo*)info,g_156fb24,parent,0,0x1ec37151,2);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
}

// @func 0x000adec0
bool sub_00adec0(Character* n)
{
    auto item=npcCall<void*>(n,0x718);
    if (!item) return false;
    auto state=npcCall<void*>(npcAt<void*>(n,0x610),0x40);
    if (sub_06c11b0(item)==13) {
        if (npcCall<bool>(state,0x138)) npcCall<void>(state,0xb0);
        return false;
    }
    if (!npcCall<bool>(item,0x6c8)) return false;
    npcCall<void>(item,0x6d8,0);
    return sub_086b8d0((Unk_NavCharacter*)n);
}

// @func 0x000b6070
void sub_00b6070(Character* n)
{
    auto step=__builtin_fmaxf(GetProcessDeltaTime()/0.1f,0.f);
    auto& flags=npcAt<U64>(n,0xcd0);
    auto& blend=npcAt<float>(n,0x10a8);
    float delta=((flags&0x20000) ? 1.f : 0.f)-blend;
    blend+=delta<0.f ? __builtin_fmaxf(delta,-step) : __builtin_fminf(delta,step);
    flags&=~0x20000ull;
}

// @func 0x000b8650
void sub_00b8650(Character* n,const Unk_Zone* zone)
{
    auto dst=(U8*)n+0x42d0;
    npcAt<U32>(dst,0)=npcAt<U32>(zone,0);
    __builtin_memcpy(dst+8,(const U8*)zone+8,0x14);
    npcAt<BoundFrame>(dst,0x20)=npcAt<BoundFrame>(zone,0x20);
    npcAt<U64>(dst,0x80)=npcAt<U64>(zone,0x80);
    __builtin_memcpy(dst+0x90,(const U8*)zone+0x90,0x18);
    sub_00b86e0(n);
}

// @func 0x000b8960
bool sub_00b8960(Character* n)
{
    auto h=npcAt<Unk_ProcessHandle>(n,0x1070);
    return Unk_ProcessFromHandle(h) || sub_0094d60(n);
}

// @func 0x000babb0
Process* sub_00babb0(Character* n)
{
    auto h=npcCall<Unk_ProcessHandle>(n,0xb98);
    return Unk_ProcessFromHandle(h);
}

// @func 0x000bba00
Locator sub_00bba00(Character* n,U32 key)
{
    auto obj=(NdGameObject*)n;
    auto sys=sub_07e3df0(obj);
    if (sys) {
        switch (key) {
        case 0xb7483642: return GetLocator(sys,Unk_AttachIndex{FindAttachPoint(obj,0xf1a6ec92)});
        case 0xfb430ff: return GetLocator(sys,Unk_AttachIndex{FindAttachPoint(obj,0x1ec37151)});
        case 0x3664cf97: return GetLocator(sys,Unk_AttachIndex{FindAttachPoint(obj,0x4f62cd9d)});
        case 0x4fd13579: return GetLocator(sys,Unk_AttachIndex{FindAttachPoint(obj,0x25e2f760)});
        }
    }
    return base258105(n,key);
}

// @func 0x000bdac0
void sub_00bdac0(Character* n)
{
    auto nav=sub_08681a0(n);
    if (!nav) return;
    float radius=sub_0870f40((Process*)n,true);
    Unk_ActionPack* packs[32];
    U32 count=nav->sub_089f550(npcAt<Unk_Vec4>(n,0x110),0xac710200,packs,32,radius);
    for (U32 i=0;i<count;++i)
        if (packs[i]) sub_08a8b20((Unk_CoverActionPack*)packs[i],(Process*)n);
}

// @func 0x000bf760
void sub_00bf760(Character* n,U32 skill,U32 skill2)
{
    auto old2=npcCall<U32>(n,0xd48);
    auto old1=npcCall<U32>(n,0xd40);
    if (old2!=skill2 || old1!=skill) {
        if (auto info=npcAt<void*>(n,0xec8)) setSkills105(info,skill,skill2);
    }
    npcAt<U64>(n,0xe84)=0;
    if (auto rec=npcCall<void*>(n,0xd30)) {
        npcAt<U32>(n,0xe84)=npcAt<U32>(rec,0x68);
        npcAt<U32>(n,0xe88)=npcAt<U32>(rec,0x6c);
    }
}

// @func 0x000bf840
Process* sub_00bf840(Character* n)
{
    auto h=npcAt<Unk_ProcessHandle>(n,0x1070);
    if (auto p=Unk_ProcessFromHandle(h)) return p;
    auto props=npcAt<Unk_1495080*>(n,0xf28);
    return props ? sub_01be2d0(props) : nullptr;
}

// @func 0x000c0620
void* sub_00c0620(Character* n,U8 index)
{
    if (index==0xff || !npcAt<void*>(n,0x1008)) return nullptr;
    auto sys=sub_07e3df0((NdGameObject*)n);
    if (!sys) return nullptr;
    auto spec=GetPointSpec((const Unk_AttachSystem*)sys,Unk_AttachIndex{index});
    auto info=npcAt<void*>(n,0x1008);
    for (U32 j=0;j<npcAt<U32>(info,0);++j) {
        auto entry=npcAt<U8*>(info,8)+j*64;
        if (npcAt<U32>(entry,0x30)==npcAt<U32>(spec,0x20)) return entry;
    }
    return nullptr;
}

// @func 0x000c0b60
void sub_00c0b60(Character* n,U32 id,U32 priority)
{
    RECON_ASSERTF(priority<3,"priority >= 0 && priority < kConfigPriorityCount",NPC105_FILE,
                  "SetMovementSpeedNoise",0x38dd,"Npc::SetMovementSpeedNoise(): Invalid priority %d",priority);
    (&npcAt<U32>(n,0x12ec))[(U64)priority]=id;   // zero-extended, scaled in 64 bits
}

// @func 0x000c0bf0
void sub_00c0bf0(Character* n,U32 priority)
{
    sub_00c0b60(n,0,priority);
}

// @func 0x000c2450
void sub_00c2450(Unk_Npc* n)
{
    for (int i=3;i<=4;++i) {
        npcAt<U8>(n,0x29c0)&=~(1<<i);
        npcAt<I32>(n,0x29c8+4*i)=0xc0000000;
        sub_06da0e0((U8*)n+0x1340+i*0x120);
        auto selector=npcAt<I32>(AiPostAnalyzer::GetSelectorDef(i,false),0x10);
        if (auto gen=(&npcAt<PostGenerator*>(n,0xc30))[selector]) gen->sub_06d3f10();
    }
}


#include "unk/simd-vec.h"
#include "unk/player-nav-actions.h"
struct Unk_ThrowProbeInput;
Unk_ThrowProbeInput* sub_022fb30();
void sub_086a6b0(Character*,const Unk_Vec4*);
void sub_086b4c0(Character*,const char*,U32,const char*,const Unk_Vec4*,I32);
void sub_086aa70(Unk_NavCharacter*,const Unk_Vec4*,U32);
void sub_086a760(Unk_NavCharacter*);
void sub_01c1770(void*,I32);
void sub_01c1910(void*);
void enableAnalyzer105(void*) asm("_ZN15Unk_EnvAnalyzer11sub_0217de0Ev");
void disableAnalyzer105(void*) asm("_ZN15Unk_EnvAnalyzer11sub_0217e10Ev");
bool sub_01f5360(void*,Character*,Unk_Vec4*);
float sub_1085fb0(float,I32,I32);
extern U32 g_156fb28;
I32 sub_022fcc0();
U32 sub_09fb0d0(void*);
Unk_AnimStateLayer* sub_09fad80(void*);

#include "unk/region.h"

bool zoneContains105(void*,const Unk_Vec4*,Unk_Vec4*,float) asm("_ZNK8Unk_Zone11sub_0860500EPK8Unk_Vec4PS0_f");
void sub_01bdff0(Unk_1495080*,void*,I32,bool);
void sub_0093940(Character*,void*);
void AssignToPost(Unk_NpcManager*,Character*,const void*);
bool sub_06d27e0(const Unk_Vec4*,const void*,float,const Unk_Vec4*,bool*);
static const Unk_Ray* ray105(Character* n,U32 index)
{
    RECON_ASSERT(npcAt<void*>(n,0xf38),"m_pRayCaster",".\\game/ai/agent/npc.h","GetRayCaster",0x307);
    return Unk_RayCasterGetRayConst(npcAt<Unk_RayCaster*>(n,0xf38),index);
}
static Unk_Vec4 local105(const Locator* parent,const Unk_Vec4& pos)
{
    auto q=parent->m_rot.m;
    auto v=pos.m-parent->m_pos.m;
    auto c=cross105(v,q);
    auto delta=c*_mm_permute_ps(q,0xff)+cross105(c,q);
    return Unk_Vec4(v+(delta+delta));
}

// @func 0x0009a5e0
U32 sub_009a5e0(Unk_Npc* n)
{
    if (!npcCall<void*>(n,0xd30)) {
        auto props=npcAt<void*>(n,0xf28);
        if (!props || propIndex105(props,4)==-1) return 0;
    }
    U32 mode=npcCall<U32>(n,0xc00);
    switch (npcAt<U32>(spawn105(n),8)) {
    case 0x7e045402: return 0;
    case 0x47ada238: return 1;
    default: return mode;
    }
}

// @func 0x0009a6b0
void sub_009a6b0(Character* n,U32 mode)
{
    auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x40);
    npcCall<void>(ctrl,0xa8,mode,0,0);
    bool skip=false;
    if (auto spawner=npcCall<void*>(n,0x138)) {
        if (auto v=sub_079ea80(npcAt<Unk_EntityDbTable*>(spawner,0x68),0x5c514121))
            if (sub_079eb50(v,&skip)) return;
    }
    auto record=npcCall<void*>(n,0xd30);
    if (!record || !npcAt<U32>(record,0)) return;
    if (auto props=npcAt<Unk_1495080*>(n,0xf28))
        sub_01bdff0(props,record,-1,mode==0);
    if (auto p=sub_067b840(npcCall<Process*>(n,0x718)))
        npcAt<U32>(p,0x758)=npcAt<U32>(n,0xa8);
}

// @func 0x0009ba10
I32 sub_009ba10(Character* n)
{
    U32 count=npcCall<U32>(n,0xbe0);
    if (count) {
        auto entries=new U8[24ull*count];
        for (U32 i=0;i<count;++i) {
            auto slot=entries+24ull*i;
            npcAt<U32>(slot,0x14)=0;
            npcAt<U64>(slot,8)=0;
        }
        npcAt<U8*>(n,0xcb0)=entries;
        npcAt<U64>(n,0xcb8)=count;
        npcAt<U64>(n,0xcc0)=0;
        npcAt<U32>(n,0xcc8)=npcAt<U32>(g_1524a70.field_18,0x30)-1;
        npcCall<void>(n,0x210);
    }
    return 0;
}

// @func 0x0009c780
bool sub_009c780(Character* n,Unk_Vec4* out)
{
    auto knowledge=npcAt<void*>(n,0xf40);
    if (!knowledge) return false;
    auto data=npcAt<void*>(knowledge,0x118);
    auto group=npcAt<void*>(n,0xeb8);
    if (!(data && (npcAt<U8>(data,4)&0x10)) && !(group && (npcAt<U8>(group,0x6ce8)&1)))
        return false;
    auto planner=npcAt<Unk_SearchPathPlanner*>(knowledge,0x120);
    if (!planner) return false;
    if (sub_0220ad0(planner)) {
        *out=GetBestSearchPost(planner)->m_pos;
        return true;
    }
    group=npcAt<void*>(n,0xeb8);
    return group && sub_01f5360(group,n,out);
}

// @func 0x0009e4d0
void sub_009e4d0(Character* n,void* anim)
{
    sub_0093940(n,anim);
    auto mode=sub_009a5e0((Unk_Npc*)n);
    npcCall<void>(n,0xc28,npcAt<U32>(n,0x940),mode);
}

// @func 0x0009e5b0
void sub_009e5b0(Character* n)
{
    auto info=spawn105(n,0x300);
    if (npcAt<U32>(info,0x34)) {
        npcAt<U32>(info,0x5c)=g_156fb28;
        sub_0107320((Process*)n,npcAt<U32>(spawn105(n,0x300),0x34),0,0,false);
    } else {
        npcAt<U32>(info,0x5c)=0x5d2424dc;
    }
}

// @func 0x0009efc0
Locator sub_009efc0()
{
    auto s=sub_1085fb0(0.7853981634f,0,0);
    auto c=sub_1085fb0(0.7853981634f,1,0);
    auto q=_mm_setr_ps(s,0,0,c);
    return Locator(_mm_setr_ps(0,0,0.07f,0),q*UnkV_RsqrtNR(UnkV_Dot4(q,q)));
}

// @func 0x0009f6b0
void sub_009f6b0(Character* n)
{
    Unk_Vec4 pos;
    if (auto pack=npcCall<Unk_ActionPack*>(n,0x850)) {
        auto nav=sub_08681a0(n);
        auto offset=nav ? npcAt<float>(nav,0x24) : 0.f;
        pos=sub_0878740(pack,Unk_Vec4(_mm_set1_ps(offset)));
    } else pos=npcAt<Unk_Vec4>(n,0x110);
    bool inside=zoneContains105((U8*)n+0x42d0,&pos,nullptr,0.f);
    auto& flags=npcAt<U64>(n,0xcd0);
    flags=(flags&~(1ull<<63)) | (U64(inside)<<63);
}

// @func 0x0009f7d0
void sub_009f7d0(Character* n)
{
    auto target=sub_009c740(n);
    bool inside=false;
    if (target && (npcAt<U8>(target,0x1fd)&1)) {
        auto pos=sub_020b6c0(target,sub_020cc60(target));
        inside=zoneContains105((U8*)n+0x42d0,&pos,nullptr,0.5f);
    }
    auto& flags=npcAt<U8>(n,0xcd8);
    flags=(flags&~1)|inside;
}

// @func 0x000a0670
bool sub_00a0670(Character* n,const Unk_NavMask* allowed,bool ignore)
{
    Unk_NavMask active={};
    sub_0874a90(npcAt<Unk_NavActions*>(n,0x610),&active);
    U64 outside=(active.words[0]&~allowed->words[0]) | (active.words[1]&~allowed->words[1]);
    bool skip=ignore || !sub_09fb0d0(sub_07dcc00((NdGameObject*)n));
    bool found=npcCall<bool>(n,0x9c0);
    if (!found) {
        if (auto layer=sub_09fad80(sub_07dcc00((NdGameObject*)n)))
            sub_09fe630(layer,(Unk_AnimInstanceVisitor)sub_00a0640,&found);
    }
    return outside || (!skip && !found);
}

// @func 0x000a0930
void* sub_00a0930(Character* n)
{
    if (auto target=sub_009c740(n)) {
        if (auto magnet=sub_05b1b60(Unk_ProcessFromHandle(target->field_38))) return magnet;
    }
    return (npcAt<U8>(n,0x494)&2) ? nullptr : sub_05b1b60((Process*)GetPlayer(0));
}

// @func 0x000a1570
bool sub_00a1570(Character* n,Process* p,void* a,void* b)
{
    if (Unk_TypeRecordIsA(p->field_38,g_156feb0) || (npcAt<U8>(npcConfig(n,0x303),0)&0x10)) {
        if (!npcCall<bool>(n,0xa50,p)) {
            auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x60);
            return npcCall<bool>(ctrl,0x130);
        }
        if (npcCall<bool>(n,0xa60,p,a,b)) return true;
    }
    return false;
}

// @func 0x000a2960
I32 sub_00a2960(NetCharacter* n,Unk_NetAttack* attack,Unk_ArmorDamageList* list)
{
    auto h=npcAt<Unk_ProcessHandle>(attack,8);
    auto p=Unk_ProcessFromHandle(h);
    U32 id=p ? npcAt<U32>(p,0x30) : 0;
    return sub_003ab00(n,attack,list,!g_15761d0[0x16f] || id==0xa5a63e9b || id==0xf2c86c22);
}

// @func 0x000a4ac0
bool sub_00a4ac0(Character* n)
{
    return !npcCall<bool>(n,0x6c0) && !sub_009cde0(n);
}

// @func 0x000af860
bool sub_00af860(Character* n)
{
    auto a=ray105(n,3);
    auto b=ray105(n,4);
    if ((npcAt<U8>(a,0x5a)&6)==6 && (npcAt<U8>(b,0x5a)&6)==6)
        return false;
    return true;
}

// @func 0x000b4490
void sub_00b4490(Character* n,float target)
{
    float dt=npcAt<float>(npcAt<void*>(n,0xb0),0x18);
    auto state=npcAt<void*>(n,0xf60);
    float delta=(state ? npcAt<float>(state,0x28) : 1.f)-target;
    float x=dt*8.f;
    float decay=1.f/(1.f+x+x*(x*0.48f)+x*(x*(x*0.235f)));
    auto& speed=npcAt<float>(n,0x2b7c);
    float step=dt*(speed+8.f*delta);
    speed=decay*(speed-step*8.f);
    if (state) npcAt<float>(state,0x28)=target+decay*(delta+step);
}

// @func 0x000b7520
I32 sub_00b7520(Character* n)
{
    auto ctrl=npcAt<void*>(npcAt<void*>(n,0x610),8);
    auto inventory=npcAt<void*>(ctrl,0xb0);
    if (inventory && npcCall<I32>(inventory,0xb8,0xb2a7bcebU)>0) return 2;
    auto list=npcAt<void*>(npcInfo(n),0x20);
    for (U32 i=0;i<npcAt<U32>(list,8);++i)
        if (npcAt<U32>(npcAt<void*>(list,0),24*i)==0x25) return sub_022fcc0();
    return 0;
}

// @func 0x000b7a30
bool sub_00b7a30(Character* n,Unk_AiEntity* entity,BoundFrame* out)
{
    if (!entity || npcAt<U32>(entity,0x20)!=npcAt<U32>(n,0xe78)) return false;
    I32 index=npcAt<I32>(n,0xe7c);
    if (index==-1) return false;
    if (out) {
        auto probe=(U8*)sub_022fb30()+128*index;
        *out=npcAt<BoundFrame>(probe,0);
        npcAt<U8>(out,0x60)=npcAt<U8>(probe,0x60);
        __builtin_memcpy((U8*)out+0x64,probe+0x64,0x19);
    }
    return true;
}

// @func 0x000b89f0
bool sub_00b89f0(Process* p)
{
    void* snapshot=nullptr;
    if (p && p->field_80 && sub_0a73a90((const ProcessSnapshot*)p->field_80)) {
        auto type=sub_00c6a30();
        auto s=p->field_80;
        if (s && Unk_TypeRecordIsA(npcAt<void*>(s,8),type)) snapshot=(void*)s;
    }
    RECON_ASSERT(snapshot,"pNpcSnapshot",NPC105_FILE,"HasFirearm",0x26fd);
    return npcAt<I32>(snapshot,0x728)==3;
}

// @func 0x000b9670
bool sub_00b9670(Character* n)
{
    auto a=ray105(n,3);
    auto b=ray105(n,4);
    if ((npcAt<U8>(a,0x5a)&6)==6 && (npcAt<U8>(b,0x5a)&6)==2)
        return true;
    return false;
}

// @func 0x000ba700
bool sub_00ba700(Character* n,const Unk_Vec4& pos)
{
    bool result=false;
    auto local=local105(npcAt<BoundFrame>(n,0xd0).GetParentSpace(),pos);
    auto origin=npcCall<Unk_Vec4>(n,0x9d8,0);
    auto grid=npcCall<void*>(n,0x9d0,0);
    auto scale=npcCall<float>(n,0x9e0,0);
    sub_06d27e0(&origin,grid,scale,&local,&result);
    return result;
}

// @func 0x000ba7e0
bool sub_00ba7e0(Character* n,const Unk_Vec4& pos)
{
    bool result=false;
    auto local=local105(npcAt<BoundFrame>(n,0xd0).GetParentSpace(),pos);
    auto origin=npcCall<Unk_Vec4>(n,0xd08);
    auto grid=npcCall<void*>(n,0xd00);
    auto scale=npcCall<float>(n,0xd10);
    sub_06d27e0(&origin,grid,scale,&local,&result);
    return result;
}

// @func 0x000bad00
Unk_Vec4 sub_00bad00(Character* n)
{
    auto e=sub_009c740(n);
    if (!e) return Unk_Vec4(_mm_setzero_ps());
    auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
    auto v=sub_020cc60(e).m;
    auto q=parent->m_rot.m;
    auto c=cross105(q,v);
    auto delta=c*_mm_permute_ps(q,0xff)+cross105(q,c);
    return Unk_Vec4(v+(delta+delta)+parent->m_pos.m);
}

// @func 0x000be050
void sub_00be050(Unk_ProcessStateObj* state)
{
    auto n=npcAt<Character*>(state,8);
    if (auto spawner=npcCall<void*>(n,0x138)) npcAt<U8>(spawner,0x51)&=0x7f;
    if (!npcAt<U8>(state,0x20)) return;
    U32 effect;
    int line;
    if (npcAt<U8>(state,0x160)) {
        effect=npcAt<U32>(n,0x4384)==0xc0272ce5 ? 0xcfaa27ee : 0xd5213a82;
        line=0x3357;
    } else {
        auto spawner=sub_07a0730(Unk_GetLevelMgr(),npcAt<U32>(g_1524a70.field_00,0x3200));
        bool special=npcAt<U32>(n,0x4384)==0xc0272ce5;
        effect=spawner ? (special ? 0x165a4deb : 0x739a202a) : (special ? 0x99c8ada9 : 0xb9fcba18);
        line=spawner ? 0x335b : 0x335f;
    }
    sub_08cffe0(g_16970f0,&npcAt<BoundFrame>(state,0x100),effect,nullptr,0,NPC105_FILE,line);
}

// @func 0x000bf9a0
Process* sub_00bf9a0(Character* n)
{
    if (I32(npcNow(n)-npcAt<U32>(n,0x4394))>39) return nullptr;
    return Unk_ProcessFromHandle(npcAt<Unk_ProcessHandle>(n,0x4398));
}

// @func 0x000c1270
float sub_00c1270(Character* n)
{
    for (int i=4;i>=0;--i) {
        // The const accessor (0x1ab5c0), as in the original.
        const Unk_LookAimMode* mode=static_cast<const Unk_LookAimStorage&>(npcAt<Unk_LookAimStorage>(n,0x2a30+0x40*i)).Get();
        auto result=const_cast<Unk_LookAimMode*>(mode)->Evaluate((Process*)n);
        if (result.m_valid) return result.field_34;
    }
    return 1.f;
}

// @func 0x000c1d30
bool sub_00c1d30(Character* n,Unk_Vec4* out,const Unk_Vec4* pos,U32 mode,float a,float b)
{
    auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
    auto target=*pos;
    bool result=sub_00c1a40(n,&target,pos,mode,a,b);
    *out=local105(parent,target);
    return result;
}

// @func 0x000c2210
void sub_00c2210(Character* n)
{
    auto target=sub_009c740(n);
    if (!target) return;
    auto cur=sub_020cc60(target);
    auto ahead=sub_020b6c0(target,cur);
    auto pos=sub_02118a0(target,ahead);
    sub_086a6b0(n,&pos);
    sub_086b4c0(n,"",0,"",&pos,0);
    sub_086aa70((Unk_NavCharacter*)n,&pos,0);
}

// @func 0x000c24e0
void ResetSelector(Character* n,I32 selector,bool abort)
{
    (&npcAt<U64>(n,0x29c0))[(U64)(I64)selector>>6]&=~(1ull<<(selector&63));   // movsxd, shr
    (&npcAt<I32>(n,0x29c8))[(I64)selector]=0xc0000000;   // movsxd
    sub_06da0e0((U8*)n+0x1340+(I64)selector*0x120);
    RECON_ASSERT(selector!=1,"selector != DC::kNdPostSelectorPanic",NPC105_FILE,"ResetSelector",0x3d57);
    if (abort) {
        auto index=npcAt<I32>(AiPostAnalyzer::GetSelectorDef(selector,false),0x10);
        if (auto gen=npcAt<PostGenerator*>(n,0xc30+index*8)) gen->sub_06d3f10();
    }
}

// @func 0x000c2630
void sub_00c2630(Character* n,const Unk_AiPostRef* post)
{
    Unk_AiPostRef previous;
    sub_06da320(&previous,&npcAt<Unk_AiPostRef>(n,0x1300));
    __builtin_memset((U8*)n+0x2a18,0,20);
    npcAt<U8>(n,0x2a18+post->m_3a)=1;
    npcAt<Unk_AiPostRef>(n,0x1300)=*post;
    Unk_NpcManagerAccessB access;
    AssignToPost(access.m_pMgr,n,post);
}

// @func 0x000c2a70
void sub_00c2a70(Unk_Npc* n)
{
    auto search=sub_00c2b20((Character*)n);
    if (search && !npcAt<U8>(search,0x344)) sub_01c1770(search,0);
    auto k=npcAt<void*>(n,0xf40);
    auto analyzer=k ? npcAt<void*>(k,0x128) : nullptr;
    if (analyzer && !npcAt<U8>(analyzer,0x2f0)) enableAnalyzer105(analyzer);
    auto& flags=npcAt<U64>(n,0xcd0);
    flags=(flags&~(3ull<<42)) | ((flags<<1)&(1ull<<43));
    sub_086a760((Unk_NavCharacter*)n);
}

// @func 0x000c2b70
void sub_00c2b70(Unk_Npc* n)
{
    auto search=sub_00c2b20((Character*)n);
    if (search && npcAt<U8>(search,0x344)) sub_01c1910(search);
    auto k=npcAt<void*>(n,0xf40);
    auto analyzer=k ? npcAt<void*>(k,0x128) : nullptr;
    if (analyzer && npcAt<U8>(analyzer,0x2f0)) disableAnalyzer105(analyzer);
    auto& flags=npcAt<U64>(n,0xcd0);
    flags=(flags&~(1ull<<42)) | ((flags>>1)&(1ull<<42));
}


#include "unk/game-skill.h"
struct Unk_AiBlendSettings;
struct Unk_AiBlendRef
{
    float m_factor;
    U32 m_id;
    const Unk_AiBlendSettings* m_pSettings;

    Unk_AiBlendRef(U32 id,const Unk_AiBlendSettings* p);
};
Unk_AiBlendRef sub_01c8710();
void sub_08737d0(const char*,...);
Unk_ProcessHandle sub_04aac30(I32);
bool sub_0867170(Unk_NavCharacter*);
void sub_01b62b0(void*,Character*);
Unk_Vec4 sub_0cd1360(float,float,float,int);
const Unk_AiWeaponSkill* firstSkill105(const void*) asm("_ZNK12NpcSpawnInfo11sub_01a8e70Ev");
StringId32 firstSkillId105(const void*) asm("_ZNK12NpcSpawnInfo11sub_01a8e50Ev");

// @func 0x0009a0c0
void sub_009a0c0(Character* n,U32 id)
{
    auto settings=(const Unk_AiBlendSettings*)sub_01b0eb0(&g_151a138,id);
    auto& blend=npcAt<Unk_AiBlendRef>(n,0x1020);
    if (settings) {
        U32 previous=blend.m_id;
        blend=Unk_AiBlendRef(id,settings);
        if (previous==id) return;
    } else {
        auto name=npcCall<const char*>(n,0x30);
        sub_08737d0("Npc '%s': combat behavior '%s' not found\n",name,"");
        blend=sub_01c8710();
    }
    npcAt<U32>(npcConfig(n,0x303),0x60)=npcNow(n);
}

// @func 0x000a4d90
bool sub_00a4d90(Character* n,U32 id,U32 key)
{
    if (!id || !key || !sub_07dcc00((NdGameObject*)n)) return false;
    Unk_EffInfo info(0x68a84033,id,(Process*)n,0,1,0);
    npcAt<U32>(&info,0x70)=0x19d64d2a;
    npcAt<Unk_Vec4>(&info,0xa0).m=_mm_setzero_ps();
    info.m_rot=sub_0cd1360(0,0,0,0);
    npcAt<U32>(&info,0xd4)=1;
    info.field_90=2;
    info.field_94=2;
    info.field_68=key;
    auto h=npcCall<Unk_ProcessHandle>(npcAt<void*>(n,0x160),0x40,&info);
    return Unk_ProcessFromHandleUnchecked(h)!=nullptr;
}

// @func 0x000a4eb0
U32 sub_00a4eb0(Character*,const void* attack,bool special)
{
    U32 kind=npcAt<U32>(attack,0xa4);
    if (kind==2) {
        auto record=LookupPointer(npcAt<U32>(attack,0x87c));
        return record && npcAt<U8>(record,0x18) ? 0x8e908691 : 0xc04c8efa;
    }
    if (kind==0) {
        if (npcAt<U32>(attack,0x8e0)==3) return 0xb708d1b7;
        auto flags=npcAt<U16>(attack,0x9b4);
        if (flags&0x20) return 0x3df1adf8;
        if (flags&1) return 0xc0272ce5;
        return special ? 0xb13cf8bf : 0xe3c982a3;
    }
    if (kind!=1) return 0;
    switch (npcAt<U32>(attack,0x87c)) {
    case 0x80bf7188: case 0x900bd487: case 0xac2a02f3:
    case 0xbf1d0d72: case 0xf596f2e9: case 0x1405179d:
        return 0x9719bbdd;
    }
    if (npcAt<U8>(attack,0x889)&8) return 0x893f2eb7;
    auto id=npcAt<U32>(attack,0xa0);
    return !id || id==0x49d93e76 ? 0xb3f0d23e : 0x974baed3;
}

// @func 0x000ac0f0
void sub_00ac0f0(Character* n,const char* file,U32 line,const char* func,Unk_LookAimMode* mode,U32 priority,float duration)
{
    RECON_ASSERTF(priority<5,"priority >= 0 && priority < kLookAimPriorityCount",NPC105_FILE,
                  "SetLookAimMode",0x3978,"Npc::SetLookAimMode(): Invalid priority %d",priority);
    *(Unk_LookAimStorage*)((U8*)n+0x2a30+(U64)priority*0x40)=*mode;   // zero-extended, scaled in 64 bits
    if ((I32)priority>=3)
        npcAt<U32>(n,0x2b78)=npcNow(n)+(duration>=0.f ? (I32)(duration*300.f) : 3000);
    if (auto debug=npcAt<U8*>(n,0x2b70)) {
        auto entry=debug+24*(U64)priority;
        npcAt<const char*>(entry,0)=file;
        npcAt<const char*>(entry,8)=func;
        npcAt<U32>(entry,16)=line;
    }
}

// @func 0x000ad810
void sub_00ad810(Character* n)
{
    auto& active=npcAt<Unk_Skill*>(n,0xf58);
    active->sub_0253a00();
    npcCall<void>(active,0x40,n);
    active->SetHighPriority((npcAt<U8>(active,0x7e)&2)!=0);
    npcAt<I32>(n,0x1010)=npcAt<I16>(active,0x7c);
    npcAt<I32>(n,0x1014)=0x29;
    active=nullptr;
    npcAt<U8>(npcConfig(n,0x303),0)&=~4;
    RECON_ASSERT(npcAt<void*>(n,0xf38),"m_pRayCaster",".\\game/ai/agent/npc.h","GetRayCaster",0x306);
    auto caster=npcAt<Unk_RayCaster*>(n,0xf38);
    auto a=caster->GetRay(9);
    auto b=caster->GetRay(10);
    npcAt<U8>(a,0x5a)&=~1;
    npcAt<U8>(b,0x5a)&=~1;
}

// @func 0x000add70
bool sub_00add70(Character* n)
{
    auto target=sub_009c740(n);
    if (!target) return false;
    auto p=Unk_ProcessFromHandle(target->field_38);
    return p && Unk_TypeRecordIsA(p->field_38,&g_1645530) && (npcAt<U32>(target,0x1fc)&15)==2;
}

// @func 0x000ba600
Process* sub_00ba600(Process* n)
{
    if (!(npcAt<U8>(n,0x494)&2)) {
        if (auto target=sub_009c740((Character*)n)) {
            auto h=target->field_38;
            if (auto p=Unk_ProcessFromHandle(h)) return (Process*)sub_046ef80(p);
        }
    }
    auto h=sub_04aac30(0);
    return Unk_ProcessFromHandle(h);
}

// @func 0x000bb3b0
void sub_00bb3b0(Character* n,const U32* ids,U32 count,U32 variation)
{
    auto anim=sub_07dcc00((NdGameObject*)n);
    if (!anim) return;
    auto table=(Unk_AnimTable*)sub_09f9640(anim);
    for (U32 i=0;i<count;++i) PushRemap(table,ids[i],ids[i]);
    if (variation) sub_09d7bc0(table,variation);
    if (npcAt<U32>(spawn105(n,0x300),0x4c))
        PushRemap(table,0xf0a643e1,npcAt<U32>(spawn105(n,0x300),0x4c));
}

// @func 0x000bf0f0
const Unk_AiWeaponSkill* sub_00bf0f0(Unk_Npc* n)
{
    if (auto target=sub_009c740((Character*)n)) {
        auto h=target->field_38;
        U32 pid=Unk_ProcessFromHandleUnchecked(h) ? h.m_id : 0;
        I32 index=sub_00d3680(Unk_NpcManagerAccess2().m_pMgr,pid);
        if (index!=-1) return npcCall<const Unk_AiWeaponSkill*>(n,0xd38);
    }
    return firstSkill105(spawn105(n));
}

// @func 0x000bf270
StringId32 sub_00bf270(Unk_Npc* n)
{
    if (auto target=sub_009c740((Character*)n)) {
        auto& h=target->field_38;
        if (Unk_ProcessFromHandle(h)) {
            auto p=Unk_ProcessFromHandle(h);
            if (Unk_TypeRecordIsA(p->field_38,g_156feb0)) return npcCall<U32>(n,0xd48);
        }
    }
    return firstSkillId105(spawn105(n));
}

// @func 0x000c0d00
void sub_00c0d00(Character* n,const char* file,U32 line,const char* func,U32 priority)
{
    Unk_LookAimMode_1494dd8 mode;
    sub_00ac0f0(n,file,line,func,&mode,priority,-1.f);
}

// @func 0x000c3170
Locator sub_00c3170(Character* n,const Locator* pos)
{
    auto controllers=npcAt<void*>(n,0x610);
    if (!controllers) return *pos;
    auto ctrl=npcAt<void*>(npcAt<void*>(controllers,8),0xa8);
    if (!ctrl) return *pos;
    Locator result=*pos;
    if (sub_0867170((Unk_NavCharacter*)n) && !npcCall<bool>(n,0xa40)) return *pos;
    if (!npcCall<bool>(ctrl,0xa0,&result)) return *pos;
    auto& buddy=npcAt<void*>(n,0xf78);
    if (buddy && npcAt<void*>(buddy,0)) sub_01b62b0(npcAt<void*>(buddy,0),n);
    if (buddy) {
        if (auto aim=npcAt<Unk_BuddyLookAim*>(buddy,8)) {
            Unk_AiFrame duration;
            duration.m_value=300;
            aim->sub_01d3510(n,duration,2);
        }
    }
    return result;
}


void* sub_07e05f0(Process*);
void sub_0a04e30(Unk_AttachSystem*,U32);
void SetupCommonAttachPoints(Unk_Npc*);
void sub_0869e60(Unk_NavCharacter*,Unk_ActionPack*,U8,bool);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
struct CombatVectorSettings105 { U32 fields[17]; };
struct CombatVectorInfo105 {
    Unk_CombatVector vector;
    CombatVectorSettings105 settings;
};
CombatVectorSettings105 sub_01ddab0();
bool sub_003b240(const Unk_NetArmorDef*,U32);
bool sub_0107520(Unk_NavCharacter*);
bool sub_03fcd30(void*);
void sub_041ea00(NdGameObject*);
static const Unk_AiWeaponSkill* selectSkill105(Character* n,U32 id,U32* key)
{
    auto current=npcCall<const Unk_AiWeaponSkill*>(n,0xd30);
    if (current && npcAt<U32>(current,0)==id) {
        if (key) *key=npcCall<U32>(n,0xd40);
        return current;
    }
    auto module=LookupPointer(0x5bfca00e);
    auto table=npcAt<void*>(npcInfo(n),0x58);
    if (table) {
        for (I32 i=0;i<npcAt<I32>(table,0);++i) {
            if (npcAt<U32*>(table,8)[i]!=id) continue;
            auto record=npcAt<void**>(table,0x10)[i];
            if (!record) continue;
            auto skill=(const Unk_AiWeaponSkill*)sub_0bc4d50(npcAt<U32>(record,8),npcAt<U32>(module,4),nullptr);
            if (skill) {
                if (key) *key=npcAt<U32>(record,8);
                return skill;
            }
        }
    }
    if (key) *key=0;
    return nullptr;
}

// @func 0x0009e680
void sub_009e680(Unk_Npc* n,void* settings)
{
    auto obj=(Process*)n;
    RECON_ASSERT(sub_07e0050(obj),"GetDrawControl()",NPC105_FILE,"SetupAttachSystem",0x7b7);
    auto sys=(Unk_AttachSystem*)sub_07e05f0(obj);
    auto info=npcInfo(n);
    U32 id=info ? npcAt<U32>(info,0x1c) : 0;
    id=npcCall<U32>(settings,0x20,0xf0c9171fU,&id);
    auto specs=id ? (const Unk_CustomAttachSpecArray*)LookupPointer(id) : nullptr;
    U32 extra=specs ? CountCustomAttachPoints(obj,specs) : 0;
    sub_0a04e30(sys,31+extra);
    SetupCommonAttachPoints(n);
    if (specs) AddCustomAttachPoints(obj,specs);
}

// @func 0x000a1c20
void sub_00a1c20(Unk_Npc* n,void*,Unk_ProcessHandleRec* rec,U32 id,bool silent)
{
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto p=Unk_ProcessFromHandle(rec,id);
    if (!p || g_1645f10.sub_07ce520(npcAt<U8>(p,0x178),npcAt<U8>(n,0x178))) return;
    if (auto entity=sub_00bab90((Character*)n,NpcOwner105(p).handle))
        npcAt<I32>(entity,0x2c)=sub_020ae90().m_value;
    if (!silent) {
        auto pos=npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        // The TU 119 callee ignores the extra position argument.
        ((bool (*)(Unk_NavCharacter*,const Unk_Vec4*))sub_0107520)((Unk_NavCharacter*)n,&pos);
    }
}

// @func 0x000ad680
void sub_00ad680(Character* n,void* pack,I32 index,bool mode,bool force)
{
    U32 h;
    sub_0898520(&h,pack);
    if (!sub_0898540(&h)) {
        auto name=npcCall<const char*>(n,0x30);
        sub_0bedc00("NPC %s: RequestTeleportIntoActionPack() on ActionPack '%s' that isn't registered\n",
                    name,pack ? npcCall<const char*>(pack,0x30) : "<null>");
        return;
    }
    auto& pending=npcAt<U32>(n,0x42b8);
    if (sub_0898540(&pending))
        sub_0bedc00("NPC %s: RequestTeleportIntoActionPack() called while a request was already pending\n",
                    npcCall<const char*>(n,0x30));
    sub_0898520(&h,index ? pack : nullptr);
    pending=h;
    npcAt<I32>(n,0x42bc)=index;
    npcAt<U8>(n,0x42c0)=index && mode;
    npcAt<U8>(n,0x42c1)=index && force;
    if (!index) {
        npcAt<Behavior*>(n,0xf00)->DestroyChildBehavior((Unk_Npc*)n);
        sub_0869e60((Unk_NavCharacter*)n,(Unk_ActionPack*)pack,mode,force);
    }
}

// @func 0x000ae5c0
Unk_Vec4 sub_00ae5c0(Unk_ProcessHandle h,U32 key)
{
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto p=Unk_ProcessFromHandle(h);
    if (!p) return Unk_Vec4(_mm_setzero_ps());
    if (key==0x79676aed && sub_0bebb00((const Unk_TypeRecord*)p->field_38,0x32f2d823))
        return npcCall<Unk_Vec4>(p,0x7f0);
    return npcCall<Locator>(p,0x258,key ? key : 0x3664cf97).m_pos;
}

// @func 0x000b7e40
void sub_00b7e40(Character* n)
{
    if (!npcAt<U8>(n,0x930)) {
        npcAt<U64>(n,0x6f0)=npcCall<U64>(n,0x6a8);
        npcAt<U64>(n,0x6e8)=npcCall<U64>(n,0x6a8);
        return;
    }
    for (int i=0;i<2;++i) {
        RECON_ASSERT(npcAt<void*>(n,0xf38),"m_pRayCaster",".\\game/ai/agent/npc.h","GetRayCaster",0x306);
        auto ray=npcAt<Unk_RayCaster*>(n,0xf38)->GetRay(2-i);
        U8 flags=npcAt<U8>(ray,0x5a);
        if (flags&2) npcAt<U64>(n,0x6e8+8*i)=(flags&4) ? npcAt<U16>(ray,0x26) : 0;
    }
}

// @func 0x000bf4e0
const Unk_AiWeaponSkill* sub_00bf4e0(Character* n,U32 id,U32* key)
{
    return selectSkill105(n,id,key);
}

// @func 0x000bf620
const Unk_AiWeaponSkill* sub_00bf620(Character* n,U32 id,U32* key)
{
    return selectSkill105(n,id,key);
}

// @func 0x000c01b0
void sub_00c01b0(Process* n)
{
    auto props=npcAt<void*>(n,0xf28);
    if (!props) return;
    auto item=npcCall<NdAttachableObject*>(n,0x718);
    if (!item) return;
    propRemove105(props,(Process*)item);
    Unk_Vec4 a(_mm_setzero_ps()),b(_mm_setzero_ps());
    item->sub_07d6dc0(&a,&b,false,false,0.1f);
    npcCall<void>(item,0x6a8,(I32)npcAt<I16>(spawn105(n,0x300),0x86),1.f);
    if (g_15dee08[0x32]) {
        if (sub_0418770(g_15dee08) && sub_03fcd30(g_15d5d40))
            sub_041ea00((NdGameObject*)item);
        else sub_0a7f5b0((Process*)item);
    }
    if (auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x40)) npcCall<void>(ctrl,0xa8,0,0,0);
}

// @func 0x000c06c0
U32 sub_00c06c0(Character* n,const RigidBody* body)
{
    U32 fallback=npcAt<U32>(npcInfo(n),0x14);
    auto entries=npcCall<void*>(n,0x8f0);
    if (!body || !entries || !npcAt<void*>(n,0x1008)) return fallback;
    U32 id=sub_0907650(body);
    if (!id) return fallback;
    for (U32 i=0;i<npcAt<U32>(n,0x10ac);++i) {
        auto def=npcAt<Unk_NetArmorDef*>(npcCall<void*>(n,0x8f0),24*i);
        if (!sub_003b240(def,id)) continue;
        if (!npcAt<U32>(npcCall<void*>(n,0x8f0),24*i+8)) return fallback;
        def=npcAt<Unk_NetArmorDef*>(npcCall<void*>(n,0x8f0),24*i);
        if (!npcAt<U8>(def,0x2c)) return fallback;
        return npcAt<U32>(npcAt<void*>(npcCall<void*>(n,0x8f0),24*i),0x20);
    }
    return fallback;
}

// @func 0x000c1360
bool GetCombatVectorInfo(Character* n,CombatVectorInfo105* out)
{
    auto target=sub_009c740(n);
    if (!target) return false;
    out->settings=sub_01ddab0();
    if (npcAt<I32>(n,0x1014)!=19) return sub_00b6af0(n,target->field_38,&out->vector);
    auto skill=npcAt<void*>(n,0xf58);
    RECON_ASSERT(skill,"pSkill",NPC105_FILE,"GetCombatVectorInfo",0x3bbd);
    RECON_ASSERT(npcAt<U32>(skill,0x78)==0x5fb40892,"pSkill->GetNameId() == StringId(0x5fb40892U)",
                 NPC105_FILE,"GetCombatVectorInfo",0x3bbe);
    out->vector=npcAt<Unk_CombatVector>(skill,0x90);
    return true;
}


#include "unk/joint-modifiers.h"
struct IDrawControl;
struct Unk_EyeModifier;
struct Unk_WeaponGripModifierEx;
struct Unk_StrideModifier;
struct Unk_LegModifier;
struct Unk_ArmModifier;
Unk_EyeModifier* sub_0208ff0(Process*,Unk_JointModRecord*);
Unk_WeaponGripModifierEx* sub_02099f0(Process*,Unk_JointModRecord*);
Unk_StrideModifier* sub_02077e0(Process*,Unk_JointModRecord*);
Unk_LegModifier* sub_0204e10(Process*,Unk_JointModRecord*);
Unk_ArmModifier* sub_02065a0(Process*,Unk_JointModRecord*);
bool sub_0ad00f0(IDrawControl*,U32,I32);
void sub_0acf9a0(void*,U32,I32);
Unk_Vec4 sub_02118e0(const Unk_AiEntity*,const Unk_Vec4&);
void source105(Unk_Ray*,const Unk_Vec4&) asm("_ZN7Unk_Ray14SetSourcePosWsERK8Unk_Vec4");
void dest105(Unk_Ray*,const Unk_Vec4&) asm("_ZN7Unk_Ray12SetDestPosWsERK8Unk_Vec4");
float sub_0c6f700();
void sub_00a3170(Character*,U32,const void*,U32);
struct MeshEffect105 {
    U32 effect;
    Unk_Vec4 pos;
    Unk_Vec4 rot;
    Unk_ProcessHandle owner;
    RigidBodyHandle body;
    bool enabled;
};

// @func 0x0009f440
void sub_009f440(Character* n,void* settings)
{
    auto mods=npcCall<Unk_JointModifiers*>(n,0x308);
    auto owner=(Process*)n;
    auto anim=sub_07dea90(owner);
    bool def=false;
    bool arms=npcCall<bool>(settings,8,0x57b45130,&def);
    int count=arms ? 5 : 4;
    auto& records=npcAt<Unk_JointModRecord*>(anim,0x148);
    records=(Unk_JointModRecord*)sub_0c810b0((count+1)*sizeof(*records),4);
    __builtin_memset(records,0,count*sizeof(*records));
    sub_0a0d150(mods,0,sub_0208ff0(owner,records));
    sub_0a0d150(mods,2,sub_02099f0(owner,records+1));
    sub_0a0d150(mods,4,sub_02077e0(owner,records+2));
    sub_0a0d150(mods,1,sub_0204e10(owner,records+3));
    if (arms) sub_0a0d150(mods,3,sub_02065a0(owner,records+4));
    npcCall<void>(sub_0a0d160(mods,0),0x48);
    records[count].m_id=0;
}

// @func 0x000a12e0
void sub_00a12e0(Character* n,U32 id,I32 value)
{
    if (npcAt<U32>(npcConfig(n,0x303),0x84)==id &&
        npcAt<I32>(npcConfig(n,0x303),0x88)==value) return;
    npcAt<U32>(npcConfig(n,0x303),0x84)=id;
    npcAt<I32>(npcConfig(n,0x303),0x88)=value;
}

// @func 0x000a3020
void sub_00a3020(Character* n,const void* attack,I32 index,bool show)
{
    auto def=npcAt<Unk_NetArmorDef*>(npcCall<void*>(n,0x8f0),24*index);
    if (!def || !def->m_numMeshes) return;
    auto draw=(IDrawControl*)sub_07e0050((Process*)n);
    if (!draw) return;
    U32 effect=0;
    if (show) {
        auto kind=npcAt<I32>(attack,0xa4);
        if (kind!=2) effect=npcAt<U32>(def,kind==5 ? 0x44 : 0x40);
    }
    for (U32 i=0;i<def->m_numMeshes;++i) {
        auto mesh=def->m_meshIds[i];
        if (!sub_0ad00f0(draw,mesh,-1)) sub_00a3170(n,mesh,attack,effect);
        for (U32 j=0;j<npcAt<U32>(n,0x10ac);++j) {
            auto slot=(U8*)npcCall<void*>(n,0x8f0)+24*j;
            if (npcAt<I32>(slot,12)!=index) continue;
            npcAt<U32>(slot,8)=0;
            npcCall<void>(n,0x8d8,attack,j,false);
        }
    }
}

// @func 0x000a3170
void sub_00a3170(Character* n,U32 mesh,const void* attack,U32 effect)
{
    if (!mesh) return;
    auto draw=sub_07e0050((Process*)n);
    if (!draw) return;
    if (effect) {
        MeshEffect105 params;
        params.owner=NpcOwner105((Process*)n).handle;
        params.effect=effect;
        sub_0a6dec0(&params.body,((NdLocatableObject*)n)->sub_07cdf20());
        params.pos=npcAt<Unk_Vec4>(attack,0xc0);
        params.rot.m=_mm_setr_ps(0,0,0,1);
        params.enabled=true;
        Unk_SpawnInfo_14ed1f0 info(0x3d0bd91d,npcAt<Process*>(&g_1769bb0,0xf8),nullptr,&params);
        sub_0a80bb0(&info,nullptr);
    }
    sub_0acf9a0(draw,mesh,-1);
    npcAt<U32>(n,0xfb4)=npcNow(n);
}

// @func 0x000ae460
Unk_Vec4 sub_00ae460(Character* n,Process* p,I32 key,bool direct)
{
    if (!p) return Unk_Vec4(_mm_setzero_ps());
    auto h=NpcOwner105(p).handle;
    if (direct) return sub_00ae5c0(h,key);
    auto entity=sub_00bab90(n,h);
    if (!entity) return npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
    auto predicted=sub_02118e0(entity,sub_020b6c0(entity,sub_020cc60(entity)));
    if (npcAt<U8>(n,0x494)&2) {
        h=NpcOwner105(p).handle;
        if (Unk_ProcessFromHandleUnchecked(h)) {
            auto actual=sub_00ae5c0(h,key);
            auto d=predicted.m-actual.m;
            if (UnkV_Dot3(d,d)[0]<16.f) return actual;
        }
    }
    return predicted;
}

// @func 0x000b7f70
void sub_00b7f70(Character* n,U32 id)
{
    auto sys=sub_07e05f0((Process*)n);
    if (!sys) return;
    RECON_ASSERT(npcAt<void*>(n,0xf38),"m_pRayCaster",".\\game/ai/agent/npc.h","GetRayCaster",0x306);
    auto ray=npcAt<Unk_RayCaster*>(n,0xf38)->GetRay(id==0x61a48e01 ? 2 : 1);
    Unk_AttachIndex index{0xff};
    sub_0a053b0(sys,&index,id);
    auto locator=GetLocator(sys,index);
    auto q=locator.m_rot.m;
    auto up=_mm_setr_ps(0,1,0,0);
    auto c=cross105(q,up);
    auto offset=(up+_mm_set1_ps(2.f)*(c*_mm_permute_ps(q,0xff)+cross105(q,c)))*_mm_set1_ps(0.25f);
    Unk_Vec4 start(locator.m_pos.m-offset);
    Unk_Vec4 end(start.m+offset);
    source105(ray,start);
    dest105(ray,end);
    npcAt<U8>(ray,0x5a)|=1;
}

// @func 0x000b82e0
bool sub_00b82e0(Character* n)
{
    auto& stamp=npcAt<U32>(n,0xfb8);
    auto& flags=npcAt<U64>(n,0xcd0);
    const U64 mask=1ull<<62;
    if (stamp!=npcNow(n)) {
        bool blocked=npcCall<bool>(n,0x6c0);
        auto config=npcConfig(n);
        bool active=false;
        if (auto controllers=npcAt<void*>(n,0x610)) {
            if (auto ctrl=npcAt<void*>(npcAt<void*>(controllers,8),0x18)) active=npcCall<bool>(ctrl,0x60);
            if (auto extra=npcCall<void*>(controllers,0x68)) npcCall<void>(extra,0x60);
        }
        bool enabled=!blocked && !active && !(npcAt<U8>(config,1)&8);
        flags=(flags&~mask) | (enabled ? mask : 0);
        stamp=npcNow(n);
    }
    return (flags&mask)!=0;
}

// @func 0x000c3940
void sub_00c3940(float* values)
{
    for (int i=0;i<32;++i) values[i]=sub_0c6f700();
    values[32]=values[0];
}


#include "unk/state-script.h"
#include "unk/nd-interactable.h"
struct Unk_2469a0;
struct Unk_RiderCtrl;
struct Composite939;
void sub_0246b70(Unk_2469a0*);
I32 sub_003bbe0(const Unk_NetArmorDef*);
RigidBody* sub_003bad0(void*,U32);
I32 sub_003bb40(Character*,U32);
Unk_RiderCtrl* sub_018d990();
Unk_AnimActionController* sub_016bbc0();
U32 sub_091c710(const Composite939*,I32);
bool sub_0871e10(const Unk_NavCharacter*);
void sub_003bec0(Unk_NetAttack*);
void sub_042e350(Unk_NetAttack*,Character*);
struct NpcArmor105 {
    const Unk_NetArmorDef* def;
    I32 hits;
    I32 parent;
    I32 type;
    bool bound;
};
static_assert(sizeof(NpcArmor105)==24,"NPC armor slot");

void sub_07e27c0(NdGameObject*,bool);

void sub_01c8640(Unk_AiBlendRef*);
void sub_01a3250(void*);
void updateTarget105(void*) asm("_ZN19Unk_TargetAppraiser11sub_02151f0Ev");
extern Unk_Vec4 g_156fb30;
using SnapshotType105=const void* (*)();
static const void* snapshot105(Unk_ProcessHandle h,SnapshotType105 getType)
{
    auto p=Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
    if (!p || !p->field_80 || !sub_0a73a90((const ProcessSnapshot*)p->field_80)) return nullptr;
    auto type=getType();
    auto snap=p->field_80;
    return snap && Unk_TypeRecordIsA(npcAt<void*>(snap,8),type) ? snap : nullptr;
}
static const void* playerType105() { return sub_04d6c80(); }
static const void* objectType105() { return sub_07dc960(); }
static float distance105(const void* state,__m128 pos)
{
    auto d=pos-npcAt<Unk_Vec4>(state,0x10).m;
    return UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
}

// @func 0x0009a1d0
void sub_009a1d0(Process* n)
{
    sub_0246b70((Unk_2469a0*)((U8*)n+0x1030));
    auto list=npcAt<void*>(npcInfo(n),0x20);
    npcAt<U64>(npcConfig(n,0x303),0x20)=0;
    for (U32 i=0;i<npcAt<U32>(list,8);++i) {
        auto kind=npcAt<U8>(npcAt<void*>(list,0),24*i);
        npcAt<U64>(npcConfig(n,0x303),0x20)|=1ull<<(kind&63);
    }
    npcAt<U8>(npcConfig(n,0x303),0x24)&=0x7f;
}

// @func 0x0009ce80
void sub_009ce80(void* state,Unk_ProcessHandle h)
{
    // The controller is only updated with a live NPC snapshot.
    auto snap=snapshot105(h,sub_00c6a30);
    if (npcAt<I32>(snap,0x770)>=301) {
        npcAt<float>(state,0x20)+=npcAt<float>(g_156a480,0xa8);
    } else if (!npcCall<bool>(state,8,h) && npcAt<U8>(snap,0x7c7)) {
        if (auto target=snapshot105(npcAt<Unk_ProcessHandle>(snap,0x7a0),objectType105))
            npcAt<Unk_Vec4>(state,0x10)=npcAt<BoundFrame>(target,0x60).GetLocatorWs().m_pos;
    }
    if (npcAt<I32>(snap,0x774)>=301)
        npcAt<float>(state,0x24)+=npcAt<float>(g_156a480,0xa8);
}

// @func 0x0009dde0
bool sub_009dde0(void* state,Unk_ProcessHandle h)
{
    if (!Unk_ProcessFromHandleUnchecked(h)) return false;
    auto snap=snapshot105(h,sub_00c6a30);
    auto other=npcAt<Unk_ProcessHandle>(snap,0x7a0);
    if (!Unk_ProcessFromHandleUnchecked(other)) return false;
    if (distance105(state,npcAt<Unk_Vec4>(snap,0x750).m)<5.f) return false;
    I32 offset=0x20;
    if (npcCall<bool>(g_156a488,0x50)) {
        auto player=sub_04aac00(0);
        if (player.m_pRec!=other.m_pRec || player.m_id!=other.m_id) offset=0x24;
    }
    return !(npcAt<float>(state,offset)<3.f);
}

// @func 0x0009dfa0
bool sub_009dfa0(void* state,Character* n)
{
    auto entity=sub_009c740(n);
    if (!entity) return false;
    auto snap=snapshot105(entity->field_38,playerType105);
    if (!snap || npcAt<U8>(GetCombatParams(n),0x15) || npcAt<U8>(GetCombatParams(n),0x16)) return false;
    auto group=npcAt<void*>(n,0xec0);
    if (group && !npcAt<U8>(group,0xb8)) return true;
    auto pos=npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos;
    return !(distance105(state,pos.m)<5.f || npcAt<float>(state,0x20)<10.f);
}

// @func 0x0009e350
void sub_009e350(Character* n)
{
    auto& slots=npcAt<NpcArmor105*>(n,0x10b0);
    slots=nullptr;
    auto& info=npcAt<void*>(n,0x1008);
    if (!info) return;
    auto& count=npcAt<U32>(n,0x10ac);
    count=npcAt<U32>(info,0x20);
    if (!count) return;
    slots=new NpcArmor105[count];
    for (U32 i=0;i<count;++i) {
        auto def=(const Unk_NetArmorDef*)(npcAt<U8*>(info,0x28)+i*0x58);
        slots[i].hits=def->m_maxHits;
        slots[i].def=def;
        slots[i].parent=-1;
        slots[i].bound=false;
        slots[i].type=sub_003bbe0(def);
        for (U32 j=0;j<npcAt<U32>(def,8);++j) {
            auto body=sub_003bad0(npcAt<void*>(n,0x210),npcAt<U32*>(def,0)[j]);
            if (body) {
                slots[i].bound=true;
                break;
            }
        }
    }
    for (U32 i=0;i<count;++i) {
        auto id=npcAt<U32>(npcAt<void*>(info,0x28),i*0x58+0x1c);
        slots[i].parent=sub_003bb40(n,id);
    }
}

// @func 0x0009f2b0
void sub_009f2b0(Character* n)
{
    auto ctrl=npcAt<Unk_NavActions*>(n,0x610);
    sub_0874a40(ctrl,0,sub_0171070());
    sub_0874a40(ctrl,1,sub_01a0860());
    sub_0874a40(ctrl,2,sub_0169ea0());
    sub_0874a40(ctrl,3,sub_0190cd0());
    sub_0874a40(ctrl,4,sub_01955f0());
    sub_0874a40(ctrl,5,sub_0192a40());
    sub_0874a40(ctrl,6,(Unk_AnimActionController*)sub_018d850());
    sub_0874a40(ctrl,7,sub_016bbc0());
    sub_0874a40(ctrl,12,(Unk_AnimActionController*)sub_06640b0());
    sub_0874a40(ctrl,9,(Unk_AnimActionController*)sub_0157600());
    sub_0874a40(ctrl,10,sub_0159860());
    sub_0874a40(ctrl,11,sub_0162a40());
    sub_0874a40(ctrl,14,sub_01593b0());
    sub_0874a40(ctrl,15,(Unk_AnimActionController*)sub_018d990());
    auto script=new Unk_ScriptController((Process*)n);
    sub_0874a40(ctrl,24,(Unk_AnimActionController*)((U8*)script+0x168));
    sub_0874a40(ctrl,19,(Unk_AnimActionController*)sub_016c1b0());
}

// @func 0x000a2cd0
void sub_00a2cd0(Character* n,Process* item,void*,U32 effect)
{
    auto props=npcAt<void*>(n,0xf28);
    if (!props) return;
    if (effect) {
        MeshEffect105 params;
        params.effect=effect;
        auto loc=npcAt<BoundFrame>(item,0xd0).GetLocatorWs();
        params.pos=loc.m_pos;
        params.rot=loc.m_rot;
        params.owner=NpcOwner105((Process*)n).handle;
        sub_0a6dec0(&params.body,((NdLocatableObject*)n)->sub_07cdf20());
        params.enabled=true;
        if (npcAt<I32>(item,0x548)!=-1) {
            if (auto anim=sub_07dcc00((NdGameObject*)item)) {
                if (auto joints=sub_09f8930(anim)) {
                    auto p=sub_09f6a80((const Unk_AnimDataSub28*)joints,npcAt<U32>(item,0x548));
                    params.pos=p[0];
                    params.rot=p[1];
                }
            }
        }
        Unk_SpawnInfo_14ed1f0 info(0x3d0bd91d,npcAt<Process*>(&g_1769bb0,0xf8),nullptr,&params);
        sub_0a80bb0(&info,nullptr);
    }
    propRemove105(props,item);
    sub_0a7f5b0(item);
    npcAt<U32>(n,0xfb4)=npcNow(n);
}

// @func 0x000a4910
bool sub_00a4910(Character* n,const Unk_NetAttack* attack)
{
    if (!npcCall<void*>(n,0x780)) return false;
    bool result=false;
    auto& info=npcAt<void*>(n,0x1008);
    for (U32 i=0;i<npcAt<U32>(attack,0xb4);++i) {
        auto& h=npcAt<RigidBodyHandle>(attack,0xf0+0x50*i);
        for (U32 j=0;j<npcAt<U32>(info,0);++j) {
            auto part=npcAt<U8*>(info,8)+j*0x40;
            auto joint=sub_07e00e0((Process*)n,npcAt<U32>(part,0x34));
            auto index=sub_091c710(npcAt<Composite939*>(n,0x210),joint);
            if (index==U32(-1)) continue;
            auto body=h.ToBody();
            auto table=npcAt<U8*>(npcAt<void*>(n,0x210),0x48);
            if ((U8*)body!=table+index*0x120) continue;
            Unk_DismembermentHit hit={};
            hit.m_limbId=npcAt<U32>(part,0x30);
            hit.m_kind=g_10ac890;
            hit.m_impulse.m=npcAt<Unk_Vec4>(attack,0xd0+0x50*i).m*_mm_set1_ps(5.f);
            hit.field_20=hit.field_21=1;
            if (npcCall<Dismemberment*>(n,0x780)->sub_01adc90(&hit)) result=true;
        }
    }
    return result;
}

// @func 0x000a4c10
bool sub_00a4c10(Character* n,const Unk_NetAttack* attack)
{
    if (!npcCall<void*>(n,0x780)) return false;
    bool result=false;
    auto& info=npcAt<void*>(n,0x1008);
    for (U32 i=0;i<npcAt<U32>(attack,0xb4);++i) {
        auto& h=npcAt<RigidBodyHandle>(attack,0xf0+0x50*i);
        for (U32 j=0;j<npcAt<U32>(info,0);++j) {
            auto part=npcAt<U8*>(info,8)+j*0x40;
            auto joint=sub_07e00e0((Process*)n,npcAt<U32>(part,0x34));
            auto index=sub_091c710(npcAt<Composite939*>(n,0x210),joint);
            if (index==U32(-1)) continue;
            auto body=h.ToBody();
            auto table=npcAt<U8*>(npcAt<void*>(n,0x210),0x48);
            if ((U8*)body!=table+index*0x120) continue;
            Unk_DismembermentHit hit={};
            hit.m_limbId=npcAt<U32>(part,0x30);
            hit.m_impulse.m=_mm_setzero_ps();
            hit.field_20=hit.field_21=1;
            if (npcCall<Dismemberment*>(n,0x780)->sub_01ad100(&hit)) result=true;
        }
    }
    return result;
}

// @func 0x000a82b0
void sub_00a82b0(Character* n,Unk_AiEntity* e)
{
    auto h=e->field_38;
    auto source=Unk_ProcessFromHandle(h);
    if (!source) return;
    auto pos=sub_020b6c0(e,sub_020cc60(e));
    Unk_AiFrame limit;
    limit.m_value=0;
    auto kind=sub_020d080(e,limit);
    sub_01d0bb0(0x32349aa9,&pos,source,0,1.f);
    Unk_BoxedValue actor={npcAt<U32>(source,0xa8),0,3};
    Unk_BoxedValue point={0,0,10};
    sub_0becb40((void**)&point.m_value,&pos);
    Unk_BoxedValue observer={npcAt<U32>(n,0xa8),0,3};
    Unk_BoxedValue empty={};
    sub_0777390(&g_1642b90,kind==-1 ? 0x32349aa9 : 0xa8404a46,&actor,&point,&observer,&empty);
}

// @func 0x000b1200
bool sub_00b1200(Character* n,const Unk_Vec4& target)
{
    auto loc=npcAt<BoundFrame>(n,0xd0).GetLocatorWs();
    auto zero=_mm_setzero_ps();
    auto delta=_mm_blend_ps(target.m-loc.m_pos.m,zero,10);
    auto direction=UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),zero);
    auto q=loc.m_rot.m;
    if (npcCall<void*>(n,0x850))
        q=npcAt<BoundFrame>(npcCall<void*>(n,0x850),0x20).GetLocatorWs().m_rot.m;
    auto z=_mm_setr_ps(0,0,1,0);
    auto c=cross105(q,z);
    auto forward=z+_mm_set1_ps(2.f)*(c*_mm_permute_ps(q,0xff)+cross105(q,c));
    return !(sub_1085fb0(1.22173048f,1,0)>UnkV_Dot3(forward,direction)[0]);
}

// @func 0x000b1750
Unk_Skill* sub_00b1750(Character* n,U64* out)
{
    auto list=npcAt<void*>(npcInfo(n),0x20);
    if (!list) return nullptr;
    for (U32 i=0;i<npcAt<U32>(list,8);++i) {
        *out=0;
        U32 index=npcAt<U32>(npcAt<void*>(list,0),24*i);
        if (!(npcAt<U64>(npcConfig(n),0x20)&(1ull<<(index&63)))) continue;
        auto skill=sub_0276670(npcAt<void*>(n,0xf10),index);
        if (!skill) continue;
        auto flags=npcAt<U8>(skill,0x7e);
        bool active=npcAt<U32>(npcAt<void*>(list,0),24*i+0x10)==1;
        if (active!=bool(flags&1)) continue;
        if ((flags&4) || skill==npcAt<void*>(n,0xf58) || npcCall<bool>(skill,0x28,n,out)) return skill;
    }
    return nullptr;
}

// @func 0x000b8440
bool sub_00b8440(Character* n)
{
    bool blocked=sub_009cde0(n);
    if (sub_009dde0((U8*)n+0xb00,NpcOwner105((Process*)n).handle) || snapshotFlag105(n)) return false;
    auto& controllers=npcAt<void*>(n,0x610);
    if (controllers && npcCall<void*>(controllers,0x68)) {
        auto ctrl=npcCall<void*>(controllers,0x68);
        if (npcCall<bool>(ctrl,0x108)) return false;
    }
    return !blocked && npcCall<bool>(n,0xc40);
}

// @func 0x000b8ad0
void sub_00b8ad0(Process* n)
{
    sub_0246b70((Unk_2469a0*)((U8*)n+0x1030));
    sub_01c8640(&npcAt<Unk_AiBlendRef>(n,0x1020));
    if (auto ctrl=npcAt<void*>(n,0xf18)) sub_01a3250(ctrl);
    if (auto appraiser=npcAt<void*>(n,0xf48)) updateTarget105(appraiser);
    auto& collision=npcAt<const void*>(n,0x1008);
    collision=nullptr;
    if (npcAt<U32>(spawn105(n,0x300),0x40)) collision=LookupPointer(npcAt<U32>(spawn105(n,0x300),0x40));
    if (!collision && npcCall<U32>(n,0x260)) {
        auto id=sub_0be8610(npcCall<U32>(n,0x260),"-collision-settings*",true);
        collision=LookupPointerOrDefault(id,nullptr);
    }
    if (!collision) collision=LookupPointer(0xa6ae26a2);
    RECON_ASSERT(collision,"m_pCharacterCollision != 0",NPC105_FILE,"UpdateDc",0x2744);
}

// @func 0x000bae90
void sub_00bae90(Character* n)
{
    auto& light=npcAt<Unk_ProcessHandle>(g_15f5110,0x28);
    if (Unk_ProcessFromHandleUnchecked(light)) sub_0a7f5c0(light.m_pRec,light.m_id);
    auto h=npcAt<Unk_ProcessHandle>(g_15f3600,0xb0);
    if (Unk_ProcessFromHandleUnchecked(h)) sub_0a7f5c0(h.m_pRec,h.m_id);
    alignas(16) U8 data[0x80]={};
    npcAt<Unk_Vec4>(data,0x10).m=_mm_setr_ps(0,0,0,1);
    npcAt<Unk_Vec4>(data,0x20).m=_mm_setr_ps(.122f,-.15f,.14f,-.15f);
    npcAt<Unk_Vec4>(data,0x30).m=_mm_setr_ps(.0547262f,.70507598f,-.703862f,-.0666769f);
    npcAt<Unk_ProcessHandle>(data,0x40)=NpcOwner105((Process*)n).handle;
    npcAt<U32>(data,0x50)=0x6cc50261;
    npcAt<U32>(data,0x58)=0x1ec37151;
    data[0x65]=0xff;
    Unk_Vec4 offset(_mm_setr_ps(0,.15f,.1f,.15f));
    light=NpcOwner105(sub_04fa250(data,offset,1,false,true)).handle;
}

// @func 0x000bded0
void sub_00bded0(Unk_ProcessStateObj* state)
{
    auto n=npcAt<Character*>(state,8);
    sub_07e27c0((NdGameObject*)n,false);
    RECON_ASSERT(npcAt<void*>(n,0xb0),"pp.GetClock()",NPC105_FILE,"Enter",0x332e);
    npcAt<Unk_NpcInteractControl>(n,0x43c0).sub_02cce30((Process*)n);
    npcAt<U8>(state,0x20)=0;
    npcAt<U8>(state,0x18)=0;
    npcAt<U32>(state,0x1c)=0;
    npcAt<U8>(state,0x161)=0;
    npcAt<Unk_Vec4>(state,0x1b0).m=_mm_setzero_ps();
    npcAt<Unk_Vec4>(state,0x1c0)=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
    auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x60);
    if (!npcCall<bool>(ctrl,0x60) && !npcCall<bool>(n,0x798) && sub_0871e10((Unk_NavCharacter*)n))
        sub_0a7f5a0((Process*)n);
    if (g_15dee08[0x32] && sub_03f3780(g_15d5d40) && !(npcAt<U16>(n,0xcd0)&0x8000)) {
        Unk_NetAttack message;
        sub_003bec0(&message);
        message.m_attackerRec=((Process*)n)->m_pHandle;
        message.m_attackerId=((Process*)n)->field_8c;
        npcAt<U32>(&message,0x854)=npcAt<U32>(g_156a480,0x250);
        sub_042e350(&message,n);
        npcAt<U8>(n,0xcd1)|=0x80;
        sub_003c7e0(&message);
    }
}

// @func 0x000c0ea0
Unk_Vec4 sub_00c0ea0(Character* n,const Unk_Vec4& pos)
{
    auto origin=npcAt<Unk_Vec4>(n,0x110).m+g_156fb30.m*_mm_setr_ps(0,1,0,0);
    auto d=pos.m-origin;
    auto length=UnkV_SafeSqrt(UnkV_Dot3(d,d));
    if (!(length[0]<1.f)) return pos;
    auto q=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_rot.m;
    auto z=_mm_setr_ps(0,0,1,0);
    auto c=cross105(q,z);
    auto forward=z+_mm_set1_ps(2.f)*(c*_mm_permute_ps(q,0xff)+cross105(q,c));
    auto from=_mm_blend_ps(origin+(forward+forward),pos.m,2);
    auto blend=_mm_min_ps(_mm_max_ps(length,_mm_setzero_ps()),_mm_set1_ps(1));
    return Unk_Vec4(from+blend*(pos.m-from));
}


#include "unk/game-weapon.h"
I32 sub_00cb010(Unk_NpcManager*,Character*);
Unk_AiPostRef sub_06da1b0(const void*,I32);
void sub_00a26a0(Character*,Unk_NetAttack*,Unk_ArmorDamageList*);
struct Unk_HitInfo;
bool sub_02379a0(Character*,const Unk_HitInfo*);
void propRemoveByIndex105(void*,I32) asm("_ZN15Unk_PropControl11sub_07a9e30Ei");
struct ThrowParams105 {
    U8 pad[0x64];
    U32 kind;
    U8 rest[0x18];
};

// @func 0x000a2e50
void sub_00a2e50(Character* n,Process* item,void* attack)
{
    if (!item) return;
    auto props=npcAt<void*>(n,0xf28);
    if (!props) return;
    Unk_Vec4 velocity(_mm_setr_ps(0,1,0,0));
    if (attack && npcAt<I32>(attack,0xa4)==0)
        velocity.m=npcAt<Unk_Vec4>(attack,0xd0).m*_mm_set1_ps(16.f);
    float x=sub_0c6f700()*2-1;
    float y=sub_0c6f700()*2-1;
    float z=sub_0c6f700()*2-1;
    Unk_Vec4 spin(_mm_setr_ps(x,y,z,y)*_mm_set1_ps(sub_0c6f700()*20+10));
    ((NdAttachableObject*)item)->sub_07d6dc0(&velocity,&spin,false,false,0.f);
    propRemove105(props,item);
    if (!npcAt<void*>(item,0xa0)) sub_0a7f3f0(item,npcAt<void*>(n,0xa0));
    npcAt<U8>(item,0x146)&=~0x20;
    I32 index=propIndex105(props,6);
    if (index!=-1) {
        auto other=propAt105(props,index);
        propRemoveByIndex105(props,index);
        sub_0a7f5b0(other);
    }
    auto controls=npcAt<void*>(n,0x610);
    if (auto ctrl=npcAt<void*>(npcAt<void*>(controls,8),0x18)) {
        auto mode=*npcCall<U64*>(ctrl,0xc8);
        if ((U32)mode==2) {
            mode=(mode&0xffffffff00000000ull)|1;
            npcCall<void>(ctrl,0xd0,&mode);
        }
    }
    if (attack) sub_02379a0(n,(const Unk_HitInfo*)attack);
    npcAt<float>(n,0x10a4)=0.5f;
}

// @func 0x000a4040
void sub_00a4040(Character* n,U32 id,bool left)
{
    auto& flags=npcAt<U64>(n,0xcd0);
    flags=(flags&~(1ull<<34)) | (U64(left)<<34);
    Unk_WeaponSpawnData data;
    data.m_78=id ? id : 0xb2a7bceb;
    auto owner=NpcOwner105((Process*)n).handle;
    data.m_40=(U64)owner.m_pRec;
    data.m_48=owner.m_id;
    data.m_5c=0x19d64d2a;
    data.m_58=left ? 0xe446a2ce : 0x61a48e01;
    data.m_60=1;
    data.m_7c=1;
    auto& current=npcAt<Unk_ProcessHandle>(n,0x10c0);
    if (Unk_ProcessFromHandleUnchecked(current)) sub_0a7f5c0(current.m_pRec,current.m_id);
    if (auto p=sub_06be8f0(&data)) {
        if (!npcAt<U8>(sub_06bfbf0(p),0x70)) ((ProcessWeaponBase*)p)->sub_06c0730();
        current=NpcOwner105(p).handle;
    }
}

// @func 0x000a6320
void sub_00a6320(Character* n,const void* info)
{
    Unk_BulletAttack attack;
    Unk_BulletAttack_Open(&attack,0);
    auto q=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_rot.m;
    auto z=_mm_setr_ps(0,0,1,0);
    auto c=cross105(q,z);
    npcAt<Unk_Vec4>(&attack,0xd0).m=z+_mm_set1_ps(2.f)*(c*_mm_permute_ps(q,0xff)+cross105(q,c));
    attack.Get()->m_damage=100000;
    if (npcAt<I16>(info,0x428)>0) {
        auto id=npcAt<U32>(info,0x28);
        if (id) attack.m_kind=id==0x54b4d6f4 ? 2 : id==0x8eebb3ea ? 1 : 0;
    }
    Unk_ArmorDamageList list;
    sub_00a26a0(n,attack.Get(),&list);
    list.field_00=npcCall<U32>(npcAt<void*>(n,0x3e8),0xb8);
    npcCall<void>(n,0xe10,attack.Get(),&list);
    Unk_BulletAttack_Close(&attack);
}

// @func 0x000b1a60
bool sub_00b1a60(Character* n)
{
    auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x40);
    auto& flags=npcAt<U64>(n,0xcd0);
    auto& requested=npcAt<U32>(n,0xeb0);
    auto& mode=npcAt<I32>(n,0xeb4);
    auto nav=(Unk_NavCharacter*)n;
    if (flags&0x300000) {
        auto old=flags;
        U32 current=sub_08682a0(nav);
        if (!(old&0x100000)) requested=current;
        else if (current==requested) {
            sub_08684c0(nav,current);
            flags&=~0x100000ull;
        } else if (sub_086a2e0(nav)!=requested) sub_086a1d0(n,requested,-1);
        old=flags;
        I32 value=sub_086a380((Process*)n);
        if (!(old&0x200000)) mode=value;
        else if (value==mode) {
            sub_0874ca0(value,false);
            flags&=~0x200000ull;
        } else {
            sub_086a330((Process*)n,mode);
            sub_0869fc0(n,-1.f);
        }
        if (flags&0x300000) {
            if (ctrl && npcCall<bool>(ctrl,0xb8)) npcCall<void>(ctrl,0xc0);
            return true;
        }
        sub_08684c0(nav,requested);
        sub_0874ca0(mode,false);
        npcCall<void>(npcAt<void*>(n,0xf58),0xb0,n);
    }
    flags|=0x800;
    bool result=npcCall<bool>(npcAt<void*>(n,0xf58),0x30,n);
    flags&=~0x800ull;
    return result;
}

// @func 0x000b7870
void sub_00b7870(Character* n,I32 index,const Unk_Vec4* pos)
{
    auto target=sub_009c740(n);
    if (!target) return;
    auto& id=npcAt<U32>(n,0xe78);
    auto& selected=npcAt<I32>(n,0xe7c);
    if (id!=npcAt<U32>(target,0x20)) {
        id=npcAt<U32>(target,0x20);
        npcAt<U8>(n,0xe74)=npcAt<U8>(n,0xe75)=0;
        selected=-1;
    }
    auto params=npcCall<ThrowParams105>(n,0xdb0,index);
    if (params.kind==0x73a572e6 || params.kind==0x1fe52103) {
        bool alternate=params.kind==0x1fe52103;
        npcAt<U8>(n,alternate ? 0xe75 : 0xe74)=1;
        auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
        npcAt<Unk_Vec4>(n,alternate ? 0xe60 : 0xe50)=local105(parent,*pos);
    } else if (selected==-1 || selected==index) selected=index;
}

// @func 0x000c1830
Unk_AiPostRef GetAssignedPost(Character* n,I32 selector)
{
    Unk_NpcManagerAccess2 access;
    auto mgr=access.m_pMgr;
    U32 count=npcAt<U32>(mgr,0);
    U32 self=sub_00cb010(mgr,n);
    auto set=(U8*)n+0x1340+0x120*(I64)selector;
    for (U32 i=0;i<npcAt<U32>(set,0x110);++i) {
        auto post=sub_06da1b0(set,i);
        bool taken=false;
        for (U32 j=0;j<count;++j) {
            if (j==self) continue;
            RECON_ASSERT(j<npcAt<U32>(mgr,0),"index<m_npcCount",".\\game/ai/agent/npc-manager.h","GetAssignedPost",0x5d);
            if (sub_06dad20(&post,&npcAt<Unk_AiPostRef>(mgr,0x150+j*0x40))) {
                taken=true;
                break;
            }
        }
        if (!taken) return post;
    }
    Unk_AiPostRef none={};
    none.m_10=0xffffffff;
    none.m_38=none.m_3a=-1;
    return none;
}

// @func 0x000c2820
void sub_00c2820(Character* n,void* result,U32 selector)
{
    auto& current=npcAt<Unk_AiPostRef>(n,0x1300);
    __builtin_memcpy((U8*)n+0x1340+0x120*(I64)(I32)selector,result,0x114);
    (&npcAt<U64>(n,0x29c0))[(U64)(I64)(I32)selector>>6]|=1ull<<(selector&63);   // movsxd, shr
    (&npcAt<U32>(n,0x29c8))[(I64)(I32)selector]=npcNow(n);   // movsxd
    auto& chosen=npcAt<Unk_AiPostRef>(result,0x120);
    npcAt<U8>(n,0x2a18+selector)=sub_06dab00(&chosen);
    if (sub_06dab00(&current) && sub_06dab00(&chosen) && U32(current.m_3a)==selector) {
        Unk_AiPostRef refreshed;
        sub_06da320(&refreshed,&chosen);
        current=refreshed;
    }
}

// @func 0x000c3270
void sub_00c3270(const Unk_Vec4* start,const Unk_Vec4* end,Unk_Vec4* samples,I32* count,I32 capacity,float step)
{
    *count=0;
    auto delta=end->m-start->m;
    float distance=UnkV_SafeSqrt(UnkV_Dot3(delta,delta))[0];
    if (step>distance) {
        samples[0]=*end;
        *count=1;
        return;
    }
    I32 needed=(I32)(distance/step)+1;
    I32 size=needed<capacity ? needed : capacity;
    *count=size;
    if (size<=0) return;
    auto reverse=start->m-end->m;
    auto unit=UnkV_NormalizeOr(reverse,UnkV_Dot3(reverse,reverse),_mm_setzero_ps());
    auto offset=unit*_mm_set1_ps(step);
    for (I32 i=0;i<size;++i)
        samples[size-1-i].m=end->m+offset*_mm_set1_ps((float)i);
}


void sub_0246ad0(Unk_2469a0*,U32,const U32*);
struct Unk_ScriptPointer;
const void* sub_01b0e10(Unk_ScriptPointer*,U32);
void sub_0427120(Process*,I32);
bool sub_01b6650(void*,Character*);
void sub_01b6020(void*,Character*);

Locator sub_074a020(I32);
void zoneTranslation105(void*,const Unk_Vec4&) asm("_ZN8Unk_Zone14SetTranslationERK8Unk_Vec4");
Unk_Vec4 sub_086b6e0(Character*,I32);
void UpdateEyePos(Character*);
SsAnimate* scriptCtrl105(void*,U32) asm("_ZN24Unk_AnimationControllers19GetScriptControllerEj");
static Unk_Ray* mutableRay105(Character* n,U32 index)
{
    RECON_ASSERT(npcAt<void*>(n,0xf38),"m_pRayCaster",".\\game/ai/agent/npc.h","GetRayCaster",0x306);
    return npcAt<Unk_RayCaster*>(n,0xf38)->GetRay(index);
}
struct ThrowArcParams105 {
    BoundFrame frame;
    bool useFrame;
    U32 id,anim;
    I32 key;
    float offset,step,speed;
    bool valid;
    ThrowArcParams105(U32 id,float step,float speed)
        : useFrame(false),id(id),anim(0x7a7246e0),key(0),offset(.5f),step(step),speed(speed),valid(false) {}
};
static_assert(sizeof(ThrowArcParams105)==0x80,"throw arc");

// @func 0x0009f0b0
void sub_009f0b0(Character* n,U32 id)
{
    npcConfig(n,0x303);
    auto def=(const U32*)sub_01b0e10((Unk_ScriptPointer*)&g_151a138,id);
    if (!def) return;
    alignas(8) U8 info[0x40];
    sub_0246ad0((Unk_2469a0*)info,id,def);
    __builtin_memcpy((U8*)n+0x1030,info,12);
    __builtin_memcpy((U8*)n+0x1040,info+16,40);
    auto& flags=npcAt<U8>(n,0x1068);
    flags=(flags&~1)|(info[0x38]&1);
    if (auto health=npcAt<void*>(n,0x3e8)) {
        npcCall<void>(health,0x58,npcAt<U32>(npcInfo(n),0x34));
        npcCall<void>(health,0x68,npcAt<float>(npcInfo(n),0x40));
        npcCall<void>(health,0x70,npcAt<float>(npcInfo(n),0x44));
    }
}

// @func 0x000a0a50
bool sub_00a0a50(Unk_Npc* n,void* arg,bool ignoreOwner)
{
    if (!(npcAt<U8>(npcConfig(n),0x23)&1) || npcCall<bool>(n,0x6c0) ||
        npcCall<bool>(n,0x9c0) || sub_0870fc0((Process*)n)) return false;
    auto& skill=npcAt<void*>(n,0xf58);
    if (skill && npcAt<U32>(skill,0x78)==0xde65c4dd) return false;
    if (npcCall<bool>(n,0x868) || npcCall<bool>(n,0xa58)) return false;
    auto& actions=npcAt<void*>(n,0x610);
    auto ctrl=npcCall<void*>(actions,0x68);
    if (npcCall<bool>(ctrl,0x60)) return false;
    Unk_AiFrame stamp=npcCall<Unk_AiFrame>(ctrl,0x118);
    const Clock* clock=npcAt<Clock*>(n,0xb0);
    if (stamp.m_value==clock->m_frame) return false;
    if (npcCall<bool>(npcAt<void*>(npcAt<void*>(actions,8),0x18),0x60)) return false;
    if (skill && !npcCall<bool>(skill,0x58,arg)) return false;
    if (ignoreOwner) return true;
    auto owner=npcCall<Process*>(n,0xb90);
    return owner && Unk_TypeRecordIsA(owner->field_38,&g_1645530) && !(npcAt<U8>(owner,0x144)&2);
}

// @func 0x000a32d0
void OnPiecewiseHealthDepleted(Character* n,const Unk_NetAttack* attack,I32 index,bool show)
{
    auto slot=npcCall<NpcArmor105*>(n,0x8f0)+index;
    auto def=slot->def;
    if (def && npcCall<void*>(n,0x780)) {
        for (U32 i=0;i<npcAt<U32>(def,8);++i) {
            Unk_DismembermentHit hit={};
            hit.field_20=hit.field_21=1;
            hit.m_limbId=npcAt<U32*>(def,0)[i];
            hit.m_impulse=npcAt<Unk_Vec4>(attack,0xd0);
            npcCall<Dismemberment*>(n,0x780)->sub_01ad100(&hit);
        }
    }
    if (Unk_TypeRecordIsA(((Process*)n)->field_38,&g_15790d0))
        npcCall<void>(n,0xe58,attack,index,show);
    npcCall<void>(n,0xe50,attack,index,show);
    if (g_15dee08[0x32]) {
        I32 offset=(I32)((U8*)slot-(U8*)npcCall<NpcArmor105*>(n,0x8f0));
        I32 part=offset/24;
        if (part<0 || part>=npcCall<I32>(n,0x8e8)) return;
        RECON_ASSERT(offset%24==0,"I32(pCur - pStart) % I32(sizeof(PiecewiseHealth)) == 0",
                     NPC105_FILE,"OnPiecewiseHealthDepleted",0xdc6);
        sub_0427120((Process*)n,part);
    }
}

// @func 0x000b1370
bool sub_00b1370(Character* n,const Unk_Vec4& point)
{
    auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
    auto q=parent->m_rot.m;
    auto c=cross105(q,point.m);
    auto delta=c*_mm_permute_ps(q,0xff)+cross105(q,c);
    Unk_Vec4 world(point.m+(delta+delta)+parent->m_pos.m);
    return sub_00b1200(n,world);
}

// @func 0x000b4280
void sub_00b4280(Character* n)
{
    auto left=mutableRay105(n,14);
    auto right=mutableRay105(n,15);
    auto pack=npcCall<void*>(n,0x850);
    auto& flags=npcAt<U64>(n,0xcd0);
    const U64 mask=3ull<<50;
    if (!pack || npcAt<U32>(pack,8)!=0xac710200) {
        flags&=~mask;
        npcAt<U8>(left,0x5a)&=~1;
        npcAt<U8>(right,0x5a)&=~1;
        return;
    }
    flags|=mask;
    if ((npcAt<U8>(left,0x5a)&5)!=1) flags&=~(1ull<<50);
    if ((npcAt<U8>(right,0x5a)&5)!=1) flags&=~(1ull<<51);
    auto dest=sub_086b6e0(n,1);
    for (int i=0;i<2;++i) {
        auto ray=i ? right : left;
        if (npcAt<U8>(n,0xcd8)&(4<<i)) {
            auto source=npcCall<Unk_Vec4>(pack,i ? 0x80 : 0x78);
            npcAt<U8>(ray,0x5a)|=1;
            dest105(ray,dest);
            source105(ray,source);
        } else npcAt<U8>(ray,0x5a)&=~1;
    }
}

// @func 0x000b45b0
void sub_00b45b0(Character* n,bool enabled)
{
    if (!npcAt<void*>(n,0xf10)) return;
    auto& skill=npcAt<Unk_Skill*>(n,0xf58);
    if (!enabled) {
        if (skill) {
            npcCall<bool>(n,0x6c0);
            if (skill) sub_00ad810(n);
        }
        return;
    }
    if (skill && !sub_00b1a60(n) && skill) sub_00ad810(n);
    if (!npcAt<U64>(npcConfig(n,0x303),0x20) || npcCall<bool>(n,0x6c0)) return;
    U64 arg=0;
    auto next=sub_00b1750(n,&arg);
    npcAt<I32>(n,0x1018)=next ? npcAt<I16>(next,0x7c) : 0;
    if (skill && skill!=next) npcCall<void>(skill,0x48,n);
    if (skill) {
        if (next==skill || npcAt<I16>(next,0x7c)!=0) return;
        sub_00ad810(n);
    }
    skill=next;
    if (!next) return;
    npcAt<I32>(n,0x1014)=npcAt<I16>(next,0x7c);
    npcAt<U64>(n,0xcd0)&=~0x300000ull;
    npcCall<void>(next,0x38,n,arg);
    npcAt<U8>(skill,0x7e)&=~4;
    if (!sub_00b1a60(n) && skill) sub_00ad810(n);
}

// @func 0x000b5e50
void sub_00b5e50(Character* n)
{
    void* target;
    switch (npcAt<U32>(n,0x4364)) {
    case 1: target=n; break;
    case 2: target=GetPlayer(0); break;
    case 3: target=npcCall<void*>(n,0xb90); break;
    case 4: {
        auto h=npcAt<Unk_ProcessHandle>(n,0x4368);
        target=Unk_ProcessFromHandle(h);
        break;
    }
    default: return;
    }
    if (!target) return;
    if (npcAt<U32>(n,0x4364)!=1) {
        auto nav=npcAt<void*>(target,0x260);
        if (!nav || !sub_08990d0(&npcAt<Unk_NavMeshHandle>(nav,0x10))) return;
    }
    auto pos=npcAt<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
    zoneTranslation105((U8*)n+0x42d0,pos);
}

// @func 0x000b75f0
ThrowArcParams105 GetThrowArcParams(Character* n,U32 index)
{
    auto actions=npcAt<void*>(n,0x610);
    auto inventory=npcAt<void*>(npcAt<void*>(actions,8),0xb0);
    if (inventory && npcCall<I32>(inventory,0xb8,0xb2a7bcebU)>0) {
        static ThrowArcParams105 arcs[2]={{0x73a572e6,2.f,8.f},{0x1fe52103,3.f,16.f}};
        BoundFrame frame;
        sub_09ce530(sub_09fad80(sub_07dcc00((NdGameObject*)n)),&frame);
        auto& arc=arcs[index&1];
        arc.useFrame=true;
        arc.frame=frame;
        return arc;
    }
    auto direct=(const ThrowArcParams105*)sub_022fb30();
    RECON_ASSERT(direct,"pDirectThrowArcParams",NPC105_FILE,"GetThrowArcParams",0x24cd);
    return direct[index];
}

// @func 0x000b8100
void sub_00b8100(Character* n,const Unk_Vec4* start,const Unk_Vec4* end)
{
    if (sub_0870fc0((Process*)n)) return;
    auto actions=npcAt<void*>(n,0x610);
    if (!actions) return;
    auto table=npcAt<void*>(actions,8);
    auto ctrl=npcAt<void*>(table,0xa8);
    if (!ctrl) return;
    auto other=npcAt<void*>(table,0x78);
    if (other && npcCall<bool>(other,0xb8)) return;
    auto& buddy=npcAt<void*>(n,0xf78);
    auto owner=buddy ? npcAt<void*>(buddy,0) : nullptr;
    if (owner && !sub_01b6650(owner,n)) return;
    auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
    auto a=local105(parent,*start);
    auto b=local105(parent,*end);
    if (!npcCall<bool>(ctrl,0xc8,&a,&b)) return;
    if (owner) sub_01b6020(owner,n);
    if (buddy) {
        if (auto aim=npcAt<Unk_BuddyLookAim*>(buddy,8)) {
            Unk_AiFrame duration;
            duration.m_value=300;
            aim->sub_01d3510(n,duration,2);
        }
    }
}

// @func 0x000b86e0
void sub_00b86e0(Character* n)
{
    sub_009f6b0(n);
    sub_009f7d0(n);
    for (I32 i=0;i<20;++i)
        if (i!=1 && i!=2) ResetSelector(n,i,true);
    if (npcAt<U8>(n,0xcd9)&8) {
        auto& flags=npcAt<U64>(n,0xcd0);
        flags=(flags&~(1ull<<48)) | ((flags>>15)&(1ull<<48));
    }
}

// @func 0x000be940
void sub_00be940(Character* n)
{
    auto actions=npcAt<void*>(n,0x610);
    if (!npcCall<bool>(n,0x750)) npcAt<U32>(n,0xce8)=0;
    UpdateEyePos(n);
    sub_009f6b0(n);
    sub_009f7d0(n);
    for (U32 i=24;i<=28;++i)
        if (auto ctrl=scriptCtrl105(actions,i)) ctrl->sub_075f690(1);
}

// @func 0x000c0940
I32 sub_00c0940(void*,I32 mode)
{
    if (mode!=4) return 0;
    auto selected=sub_0a75a60(sub_0a73e90());
    if (!selected) return 0;
    auto joints=sub_09f88d0(sub_07dcc00((NdGameObject*)selected));
    auto index=sub_07e00e0(selected,0x12249e7c);
    auto pos=sub_09f6a80(joints,index)->m_pos;
    Unk_BulletAttack attack;
    Unk_BulletAttack_Open(&attack,0);
    attack.m_weaponId=0;
    attack.m_hAttacker=NpcOwner105((Process*)GetPlayer(0)).handle;
    attack.m_flags&=~0xd;
    attack.m_frame.sub_0a7c000(Unk_Vec4(pos.m+_mm_setr_ps(1,0,0,0)));
    attack.m_points.m_numPoints=1;
    attack.m_points.m_damage=200;
    attack.m_points.m_790=0.f;
    auto& point=attack.m_points.m_points[0];
    sub_0a6dec0(&point.m_hBody,nullptr);
    point.m_40=0;
    point.m_pos=pos;
    point.m_dir.m=_mm_setr_ps(-1,0,0,0);
    point.m_normal.m=_mm_setr_ps(1,0,0,0);
    point.m_damage=200;
    attack.m_86c=0;
    attack.m_874=0;
    sub_003c800(attack.Get(),selected->m_pHandle,selected->field_8c);
    Unk_BulletAttack_Close(&attack);
    return 0;
}

// @func 0x000c3c00
bool sub_00c3c00(Character* n)
{
    auto health=npcAt<void*>(n,0x3e8);
    if (health && npcCall<bool>(health,0x28)) return false;
    bool conditional=npcAt<U8>(GetCombatParams(n),0x17) && sub_08682a0((Unk_NavCharacter*)n)==2;
    if (!conditional && !npcAt<U8>(GetCombatParams(n),0x16)) return (npcAt<U8>(n,0x147)&1)!=0;
    if (I32(npcNow(n)-npcAt<U32>(n,0xf08))<1500) return true;
    auto camera=sub_074a020(0);
    auto d=camera.m_pos.m-npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
    return !(UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]>6.f);
}


#include "unk/game-explosion.h"
#include "unk/ndlib-io.h"
bool sub_0104d50();
void sub_0badd90(Unk_WindowContext*,float,float,U32,const char*,...);
bool sub_0056a20(void*,U32);
void sub_0acfe00(void*,U32,I32);
bool sub_091c500(Composite939*,U32);
void sub_091dd60(void*,U32);
void sub_0909b90(RigidBody*,const Unk_Vec4*,const Unk_Vec4*);
static __m128 rotate105(__m128 q,__m128 vector)
{
    auto c=cross105(q,vector);
    auto delta=c*_mm_permute_ps(q,0xff)+cross105(q,c);
    return vector+(delta+delta);
}
static __m128 unrotate105(__m128 q,__m128 vector)
{
    auto c=cross105(vector,q);
    auto delta=c*_mm_permute_ps(q,0xff)+cross105(c,q);
    return vector+(delta+delta);
}

// @func 0x000a8430
void sub_00a8430(Character* n)
{
    auto sys=sub_07e05f0((Process*)n);
    auto index=FindPointIndexById((const Unk_AttachSystem*)sub_07e05f0((Process*)n),0x61a48e01);
    auto loc=GetLocator(sys,Unk_AttachIndex{index});
    Unk_ExplosionParams params;
    params.field_00=0x5154ca0f;
    params.field_04=0xb2a7bceb;
    params.field_10=BoundFrame(loc,Unk_Binding());
    params.field_e0=1;
    params.field_108=NpcOwner105((Process*)GetPlayer(0)).handle;
    params.field_128_4=1;
    BoundFrame frame(loc,Unk_Binding());
    sub_00508d0(&params,&frame,false);
    auto& h=npcAt<Unk_ProcessHandle>(n,0x10c0);
    sub_0a7f5c0(h.m_pRec,h.m_id);
    h.m_pRec=nullptr;
    h.m_id=0;
}

// @func 0x000ae700
Unk_Vec4 sub_00ae700(Character*,const Unk_Vec4& dir,const Unk_Vec4& origin)
{
    auto up=dir.m[1]>.99f ? _mm_setr_ps(0,0,1,0) : _mm_setr_ps(0,1,0,0);
    auto frame=sub_0c6e230(dir,Unk_Vec4(up),true);
    float angle=sub_0104ae0(-.0872664626f,.261799388f);
    float scale=sub_0104ae0(.4f,.7f);
    float s=sub_1085fb0(angle*.5f,0,0);
    float c=sub_1085fb0(angle*.5f,1,0);
    auto q=_mm_setr_ps(0,0,s,c);
    q*=UnkV_RsqrtNR(UnkV_Dot4(q,q));
    auto offset=rotate105(q,_mm_setr_ps(1,0,0,0));
    if (sub_0104d50()) offset[0]=-offset[0];
    return Unk_Vec4(rotate105(frame.m,offset)*_mm_set1_ps(scale)+origin.m);
}

// @func 0x000b1c20
bool sub_00b1c20(Character* n,const Unk_Vec4& point,float threshold)
{
    auto item=npcCall<void*>(n,0x718);
    if (!item) return false;
    auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace()->m_rot.m;
    auto origin=npcCall<Unk_Vec4>(n,0x9a0);
    auto q=npcCall<Locator>(item,0x728).m_rot.m;
    auto axis=unrotate105(parent,rotate105(q,_mm_setr_ps(0,0,1,0)));
    auto d=point.m-origin.m;
    auto direction=unrotate105(parent,UnkV_NormalizeOr(d,UnkV_Dot3(d,d),axis));
    float dot=UnkV_Dot3(direction,axis)[0];
    float cosine=dot<=1.f ? __builtin_fmaxf(dot,-1.f) : 1.f;
    return threshold>__builtin_acosf(cosine)*57.29578f;
}

// @func 0x000b59c0
void sub_00b59c0(Character* n)
{
    auto anim=sub_09f9630(sub_07dcc00((NdGameObject*)n));
    if (!anim) return;
    if (sub_0870fc0((Process*)n) || !npcAt<U64>(npcConfig(n),0x20)) npcAt<float>(anim,0xa0)=1.f;
    auto nav=(Unk_NavCharacter*)n;
    float scale;
    if (sub_00c0c80(n) && !sub_08671d0(nav)) {
        scale=npcAt<float>(g_15761d0,0x218);
        if (auto search=npcAt<void*>(npcAt<void*>(n,0xf40),0x118)) {
            auto factor=npcAt<float>(search,0x1180);
            RECON_ASSERT(factor>=0.5f && factor<=1.5f,
                         "m_currentWalkSpeedScale >= 0.5f && m_currentWalkSpeedScale <= 1.5f",
                         ".\\game/ai/knowledge/search-knowledge.h","GetSearchWalkSpeedScale",0x1cb);
            scale*=factor;
        }
    } else scale=sub_08671d0(nav) ? 1.f : npcAt<float>(g_15761d0,0x214);
    auto controller=npcCall<void*>(npcAt<void*>(n,0x610),0x30);
    float rate=npcCall<float>(controller,0x1c0);
    npcAt<float>(anim,0xac)=rate*(npcAt<float>(anim,0x98)*npcAt<float>(anim,0x9c)*
        npcAt<float>(anim,0xa0)*npcAt<float>(anim,0xa8)*npcAt<float>(anim,0xa4)*scale);
}

// @func 0x000c1030
void sub_00c1030(Unk_WindowContext* win)
{
    if (!g_15761d0[0x51]) return;
    I32 offset=g_15761d0[0x253] ? -150 : 0;
    sub_0badd90(win,g_179f820.field_3c+15,g_179f820.field_48+offset-195,0xffe0e0e0,"%s","Legend:");
    static const char* const names[]={"Skill","Behavior","Behavior High","Script","Vox Action"};
    static const U32 colors[]={0xff00ff00,0xff00ffff,0xffffffff,0xff007fff,0xff0000ff};
    for (I32 i=0;i<5;++i) {
        I32 x=g_179f820.field_3c;
        I32 y=g_179f820.field_48+offset-80-i*30;
        sub_0ac50e0(win,colors[i],x+15,y,x+40,y+25);
        sub_0ac55d0(win,0xff000000,x+15,y,x+40,y+25);
        sub_0badd90(win,x+50,(2*y+7)/2,0xffe0e0e0,"%s",names[i]);
    }
}

// @func 0x000c2f30
bool sub_00c2f30(Character* n,BoundFrame* target)
{
    if (!sub_0056a20(g_156a488,2)) return false;
    auto draw=sub_07e0050((Process*)n);
    if (!draw) return false;
    auto anim=sub_07dea90((Process*)n);
    if (!anim) return false;
    sub_0acf9a0(draw,0x8a3d1daf,-1);
    sub_0acfe00(draw,0xb06e2060,-1);
    auto index=sub_07e00e0((Process*)n,0x12249e7c);
    auto joint=*sub_09f6a80((U8*)anim+0x28,index);
    Unk_SpawnInfo_14ed1f0 info(0x2db62a42,npcAt<Process*>(&g_1769bb0,0xc0),&joint);
    npcAt<U32>(&info,0x60)=0xaaf99f3d;
    auto p=sub_0a80bb0(&info,nullptr);
    if (!p) return false;
    auto composite=npcAt<Composite939*>(p,0x210);
    if (!composite) return true;
    float x=sub_0c6f700()*2-1;
    float y=sub_0c6f700()*2-1;
    float z=sub_0c6f700()*2-1;
    Unk_Vec4 spin(_mm_setr_ps(x,y,z,y)*_mm_set1_ps(sub_0c6f700()*20+10));
    sub_091c500(composite,3);
    sub_091dd60(composite,9);
    for (U32 i=0;i<npcAt<U32>(composite,0x10);++i) {
        auto body=(RigidBody*)(npcAt<U8*>(composite,0x48)+0x120*i);
        if (body) sub_0909b90(body,(const Unk_Vec4*)target,&spin);
    }
    return true;
}


#include "unk/ndphys.h"
I32 propByName105(void*,U32) asm("_ZN15Unk_PropControl11sub_07a9710Ej");
Unk_Vec4 sub_04ad590(NdGameObject*,const Unk_Vec4*);
RigidBody* rayHit105(const Unk_Ray*) asm("_ZNK7Unk_Ray10GetHitBodyEv");
const U32* const* sub_0246d20(void*);
struct Unk_NpcSpawnParams;
void sub_0bee270(ResolvedLook*);
void clearSpawnZone105(void*) asm("_ZN8Unk_ZoneC2Ev");
void setSpawnParams105(void*,const Unk_NpcSpawnParams*,EntitySpawner*)
    asm("_ZN12NpcSpawnInfo11sub_01a8d70EPK18Unk_NpcSpawnParamsP13EntitySpawner");
static U32 spawnedNpc105;

extern "C" int sprintf(char*,const char*,...);

// @func 0x000a2a80
void sub_00a2a80(Character* n,Unk_NetAttack* attack,I32 index,bool show)
{
    auto def=npcCall<NpcArmor105*>(n,0x8f0)[index].def;
    auto props=npcAt<void*>(n,0xf28);
    if (!def || !props) return;
    U32 effect=0;
    if (show && attack->m_kind!=2) effect=npcAt<U32>(def,attack->m_kind==5 ? 0x44 : 0x40);
    for (U32 i=0;i<def->m_numMeshes;++i) {
        auto id=def->m_meshIds[i];
        I32 prop=propByName105(props,id);
        auto item=propAt105(props,prop);
        if (!item) continue;
        auto info=propDef105(props,prop);
        if (!info) continue;
        U32 kind=npcAt<U32>(info,0x28);
        if (kind==5) sub_00a2e50(n,item,attack);
        else if (kind==7) sub_00a2cd0(n,item,(void*)info,effect);
        for (I32 j=npcAt<I32>(props,0x38)-1;j>=0;--j) {
            auto other=propDef105(props,j);
            if (!other || npcAt<U32>(other,0x84)!=id || !propAt105(props,j)) continue;
            for (U32 k=0;k<npcAt<U32>(n,0x10ac);++k) {
                auto& slot=npcCall<NpcArmor105*>(n,0x8f0)[k];
                auto mesh=StringToStringId(npcAt<const char*>(other,0x20),true);
                if (!sub_003ba90(slot.def,mesh)) continue;
                U32 limit=sub_003bc50(slot.def);
                U32 hits=slot.hits;
                U32 decrement=(hits<U32(slot.type) ? hits : U32(slot.type))+(hits>limit ? hits-limit : 0);
                slot.hits-=decrement;
                npcCall<void>(n,slot.hits ? 0x8e0 : 0x8d8,attack,k,false);
                break;
            }
        }
    }
}

// @func 0x000b26d0
void sub_00b26d0(Unk_Npc* n)
{
    auto& group=npcAt<AiNpcGroup>(n,0xb38);
    group.sub_01d6170();
    Unk_NpcManagerAccess access;
    for (U32 i=0;i<npcAt<U32>(access.m_pMgr,0);++i) {
        auto p=sub_00c9250(access.m_pMgr,i);
        if (!p || p==(Process*)n) continue;
        if (!g_1645f10.sub_07ce520(npcAt<U8>(p,0x178),npcAt<U8>(n,0x178))) continue;
        if (npcCall<bool>(p,0x6c0) || sub_009cde0((Character*)p)) continue;
        auto pos=npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        auto d=pos.m-npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
        if (!(UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]>6.f)) group.AddMember(p);
    }
}

// @func 0x000b4030
void sub_00b4030(Character* n)
{
    if (!g_15dee08[0x32]) return;
    auto source=npcCall<Unk_Vec4>(n,0x7f0);
    for (int i=0;i<2;++i) {
        auto ray=mutableRay105(n,7+i);
        auto player=GetPlayer(i);
        bool visible=false;
        auto& flags=npcAt<U8>(ray,0x5a);
        if (player) {
            auto dest=sub_04ad590((NdGameObject*)player,&source);
            flags|=1;
            source105(ray,source);
            dest105(ray,dest);
            auto body=rayHit105(ray);
            bool hit=body && sub_0a6c2d0(body)==(Process*)player;
            visible=(flags&2) && (hit || !(flags&4));
        } else flags&=~1;
        auto& bits=npcAt<U64>(n,0xcd0);
        U64 mask=1ull<<(37+i);
        bits=(bits&~mask) | (visible ? mask : 0);
    }
}

// @func 0x000b5bf0
void sub_00b5bf0(Character* n)
{
    if (!npcCall<void*>(n,0xd30)) return;
    float cap=__FLT_MAX__;
    I32 type=0;
    auto target=sub_009c740(n);
    if (target && (npcAt<U8>(target,0x1fd)&1)) {
        type=npcAt<I32>(target,0x50);
        sub_020b6c0(target,sub_020cc60(target));
        auto h=target->field_38;
        if (Unk_ProcessFromHandle(h))
            cap=npcAt<void*>(n,0xf50) ? npcAt<float>(GetCombatParams(n),4)*1.2f : 0.f;
    }
    auto settings=sub_0246d20((U8*)n+0x1030);
    float base=0.f;
    if (settings) {
        if ((type==3 && !npcAt<U8>(settings,8)) || npcCall<bool>(n,0x740))
            base=npcAt<float>(settings,12);
        else base=npcAt<float>(settings,16)*10.f;
    }
    base+=1.f;
    npcAt<float>(n,0x12d0)=base;
    float goal=__builtin_fmaxf(__builtin_fminf(base+20.f,cap),base+2.f);
    auto& value=npcAt<float>(n,0x12d4);
    if (value!=-__FLT_MAX__) {
        auto& speed=npcAt<float>(n,0x12d8);
        float dt=npcAt<float>(npcAt<void*>(n,0xb0),0x18);
        float x=dt*4.f;
        float decay=1.f/(1.f+x+x*(x*0.48f)+x*(x*(x*0.235f)));
        float delta=value-goal;
        float step=dt*(4.f*delta+speed);
        speed=decay*(speed-step*4.f);
        goal+=decay*(delta+step);
    }
    value=goal;
}

// @func 0x000bdc70
void sub_00bdc70(Unk_ProcessStateObj* state)
{
    auto n=npcAt<Character*>(state,8);
    auto job=(Unk_CastJob*)((U8*)state+0x30);
    if (sub_0935fa0(job)) {
        ((ICollCastJob*)job)->sub_0927f80();
        if (sub_0936800(job,0,0)) {
            auto point=sub_0936a50(job,0,0);
            auto surface=U8(sub_0936970(job,0,0));
            npcAt<U8>(state,0x160)=surface==27 || surface==28 || surface==63;
            auto spawner=sub_07a0730(Unk_GetLevelMgr(),npcAt<U32>(g_1524a70.field_00,0x3200));
            auto& frame=npcAt<BoundFrame>(state,0x100);
            if (spawner) {
                frame=sub_0796fb0(spawner);
                frame.sub_0a7c000(point);
            } else {
                auto hit=sub_0936bc0(job,0,0);
                Locator loc(point.m,_mm_setr_ps(0,0,0,1));
                frame=BoundFrame(loc,Unk_Binding(hit.m_hBody.m_pBody));
            }
            npcAt<U8>(state,0x20)=1;
        }
    }
    if (npcAt<U8>(state,0x20)) return;
    auto data=npcAt<Unk_AnimData*>(sub_07dcc00((NdGameObject*)n),0x18);
    auto index=data->FindJointIndex(npcAt<U32>(n,0x4384)==0xc0272ce5 ? 0x12249e7c : 0xaf29e6dc);
    auto point=sub_09f6a80((U8*)data+0x28,(I32)index)->m_pos;
    Unk_Vec4 start(point.m+_mm_setr_ps(0,.2f,0,.2f));
    Unk_Vec4 end(start.m+_mm_setr_ps(0,-.5f,0,-.5f));
    sub_0935c70(job,1,1,0,6,nullptr,0);
    sub_0935fd0(job,0,&start,&end);
    Unk_ProcessHandle ignore={};
    sub_0936310(job,0,0x10001a,0,&ignore);
    sub_0935e50(job,"",0,"",1);
}

// @func 0x000c02f0
Process* SpawnNpc(const Unk_NpcSpawnParams* params,void* location,EntitySpawner* spawner,const ResolvedLook* look)
{
    RECON_ASSERT(npcAt<const char*>(params,0x28),"params.m_lookName",NPC105_FILE,"SpawnNpc",0x373b);
    char name[128];
    sprintf(name,"spawned-npc-%d",(int)spawnedNpc105++);
    alignas(16) U8 data[0x9e0]={};
    sub_0bee270((ResolvedLook*)(data+0x98));
    npcAt<U32>(data,0x770)=0;
    npcAt<U32>(data,0x774)=0;
    npcAt<I32>(data,0x778)=-1;
    data[0x77c]=sub_0062b40();
    npcAt<U32>(data,0x780)=0;
    npcAt<Unk_Vec4>(data,0x790).m=_mm_setzero_ps();
    npcAt<Unk_Vec4>(data,0x7a0).m=_mm_setr_ps(0,0,0,1);
    npcAt<U64>(data,0x7b0)=0;
    clearSpawnZone105(data+0x7c0);
    npcAt<U64>(data,0x858)=0;
    npcAt<U32>(data,0x860)=0;
    new (data+0x870) BoundFrame();
    npcAt<U64>(data,0x8d0)=0;
    npcAt<U32>(data,0x8d8)=0;
    for (int i=0;i<4;++i) data[0x910+0x40*i]&=~1;
    __builtin_memset(data,0,0x94);
    npcAt<U16>(data,0x86)=0xffff;
    npcAt<I32>(data,0x90)=-1;
    setSpawnParams105(data,params,spawner);
    setLook105(data,look);
    npcAt<U32>(data,0x68)=npcAt<U32>(params,0x38);
    Unk_SpawnInfo_14ed1f0 info(npcAt<U32>(params,0),npcAt<Process*>(&g_1769bb0,0xe0),location,data);
    info.field_30=name;
    info.field_70=(U64)spawner;
    info.field_88=(U64)look;
    return sub_0a80bb0(&info,nullptr);
}


U32 g_156fb10,g_156fb14,g_156fb18,g_156fb1c,g_156fb20,g_156fb24,g_156fb28;
Unk_Vec4 g_156fb30;
float g_156fc6c[33];
Unk_TypeRecord g_156fcf0,g_156fd80,g_156fe10;
alignas(Unk_TypeRecord) U8 g_156feb0[sizeof(Unk_TypeRecord)];
Unk_StateRecord g_156ff40,g_156ff60;
U32 g_156ff80[8];

static void registerNpcType105(Unk_TypeRecord& r,const char* name,const char* base,U32 bytes,Unk_TypeCreateFn create)
{
    U32 id=StringToStringId(name,true);
    sub_0beb8e0(&r,(void*)name,id,create,bytes,StringToStringId(base,true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&r,g_1520448);
}


// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
// @func 0x000c48a0 sym=_GLOBAL__sub_I_npc.cpp
struct InitNpc105 {
    InitNpc105() {
        g_156fb10=0;
        g_156fb14=0xc0000000;
        g_156fb18=150;
        g_156fb1c=g_156fb20=300;
        registerNpcType105(g_156fcf0,"AnimNpcInfo","AnimActorInfo",0x2d0,AnimNpcInfo_TypeFactory);
        registerNpcType105(g_156fd80,"AnimNpcInstanceInfo","AnimInstanceInfo",0x10,AnimNpcInstanceInfo_TypeFactory);
        registerNpcType105(g_156fe10,"AnimNpcTopInfo","AnimSyncTopInfo",0x70,AnimNpcTopInfo_TypeFactory);
        g_156fb24=0x7e47877d;
        g_156fb28=0x34a99977;
        g_156fb30.m=_mm_set1_ps(1.4f);
        registerNpcType105(*(Unk_TypeRecord*)g_156feb0,"Npc","GameCharacter",0x10000,Npc_TypeFactory);
        sub_001b9a0(&g_156ff40,"Npc","Active",sub_00bdbb0,StringToStringId("Active",true),6);
        sub_001b9a0(&g_156ff60,"Npc","Dead",sub_00be850,StringToStringId("Dead",true),0);
        sub_00c3940(g_156fc6c);
        const U32 ids[8]={0x4f62cd9d,0x5994133b,0x8e1d5eef,0xad047a,0x5bd59e0a};
        __builtin_memcpy(g_156ff80,ids,sizeof(ids));
    }
} s_initNpc105;
}  // namespace

static Unk_Vec4 aimPoint105(Character* n,I32 mode)
{
    Unk_Vec4 pos(_mm_setzero_ps());
    auto ctrl=npcAt<void*>(n,0xf60);
    if (!ctrl || !npcCall<bool>(ctrl,0x40,&pos)) pos=sub_086b6e0(n,mode);
    auto target=sub_009c740(n);
    if (!target) return pos;
    auto h=target->field_38;
    if (!Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id)) return pos;
    if (npcAt<U8>(n,0x494)&2) {
        pos=sub_02118e0(target,sub_020b6c0(target,sub_020cc60(target)));
        if (Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id)) {
            auto actual=sub_00ae5c0(h,0);
            auto d=pos.m-actual.m;
            if (UnkV_Dot3(d,d)[0]<16.f) return actual;
        }
    } else {
        auto snap=snapshot105(h,objectType105);
        if (!snap || sub_0bebb00(npcAt<Unk_TypeRecord*>(snap,0x10),0xa5a63e9b)) return pos;
        U8 faction=npcAt<U8>(snap,0x100);
        if (g_1645f10.sub_07ce520(faction,sub_0062b50(0))) {
            float x=sub_0c6f700()*.5f-.25f;
            float y=sub_0c6f700()*.5f-.25f;
            float z=sub_0c6f700()*.5f-.25f;
            pos.m+=_mm_setr_ps(x,y,z,y);
        }
    }
    return pos;
}

void sub_086d5f0(Character*);

void sub_05ecfe0(Character*);
void sub_086f6d0(Character*);
void sub_00b6b10(Character*);
bool sub_0037ca0(Character*,void*,U32,U32);
void sub_0ad0180(IDrawControl*);
void sub_0ad0260(IDrawControl*);
struct Unk_GameHud;
struct Unk_Vec4f;
void AddListenModeAlly(Unk_GameHud*,const Unk_Vec4f*);

// @func 0x000a26a0
void sub_00a26a0(Character* n,Unk_NetAttack* attack,Unk_ArmorDamageList* out)
{
    I32 kind=npcAt<I32>(attack,0xa4);
    if (!kind && !g_15dee08[0x32] && npcAt<float>(n,0x10a4)>0) return;
    if (npcCall<I32>(npcAt<void*>(n,0x3e8),0x128,kind==2)==2 || npcCall<bool>(n,0x6c0)) return;
    auto h=npcAt<Unk_ProcessHandle>(attack,8);
    if (h.m_pRec) Unk_ProcessFromHandle(h);
    U8 faction=sub_00a1db0(attack);
    if (g_1645f10.sub_07ce520(faction,npcAt<U8>(n,0x178)) && (npcAt<U8>(n,0xcd0)&16)) return;
    Unk_ArmorDamageList list;
    npcAt<float>(&list,0x10)=npcCall<float>(npcAt<void*>(n,0x3e8),0x108);
    list.field_00=npcAt<I32>(attack,0xa4)==2 ? sub_003b280((NetCharacter*)n,attack,&list)
                                             : sub_00a2960((NetCharacter*)n,attack,&list);
    if (sub_05edc10(n) && npcAt<I32>(attack,0xa4)!=1) {
        I32 health=npcCall<I32>(npcAt<void*>(n,0x3e8),0xb0);
        U32 maxDamage=health>0 ? health-1 : 0;
        if (list.field_00>maxDamage) list.field_00=maxDamage;
    }
    if (out) {
        npcAt<float>(out,0x10)=npcAt<float>(&list,0x10);
        __builtin_memcpy(out,&list,16);
        for (U32 offset=0x20;offset<0x3020;offset+=0x30) {
            npcAt<U64>(out,offset)=npcAt<U64>(&list,offset);
            __builtin_memcpy((U8*)out+offset+16,(U8*)&list+offset+16,32);
        }
    }
}

// @func 0x000a3960
void sub_00a3960(Character* n,const void* attack,I32 index,bool effects)
{
    auto& slot=npcCall<NpcArmor105*>(n,0x8f0)[index];
    auto def=slot.def;
    if (!def || !npcAt<U32>(def,0x18)) return;
    auto draw=(IDrawControl*)sub_07e0050((Process*)n);
    if (!draw) return;
    U32 visible=0;
    for (U32 i=0;i<npcAt<U32>(def,0x18);++i)
        visible+=!sub_0ad00f0(draw,npcAt<U32*>(def,0x10)[i],-1);
    if (!visible) return;
    U32 effect=effects && npcAt<I32>(attack,0xa4)!=2 ? npcAt<U32>(def,0x3c) : 0;
    if (U32(slot.hits)<=U32(sub_003bc50(def)) && slot.type>0) {
        U32 keep=(U32)__builtin_ceilf(float(U32(slot.hits))/slot.type);
        if (visible<=keep) return;
        visible-=keep;
        for (U32 i=0;i<npcAt<U32>(def,0x18);++i) {
            U32 mesh=npcAt<U32*>(def,0x10)[i];
            if (sub_0ad00f0(draw,mesh,-1)) continue;
            sub_00a3170(n,mesh,attack,effect);
            if (!--visible) return;
        }
    } else if (effect) {
        MeshEffect105 params;
        params.owner=NpcOwner105((Process*)n).handle;
        params.effect=effect;
        sub_0a6dec0(&params.body,((NdLocatableObject*)n)->sub_07cdf20());
        params.pos=npcAt<Unk_Vec4>(attack,0xc0);
        params.rot.m=_mm_setr_ps(0,0,0,1);
        params.enabled=true;
        Unk_SpawnInfo_14ed1f0 info(0x3d0bd91d,npcAt<Process*>(&g_1769bb0,0xf8),nullptr,&params);
        sub_0a80bb0(&info,nullptr);
    }
}

// @func 0x000a3d10
bool sub_00a3d10(Character* n)
{
    if (!(npcAt<U32>(n,0xcd0)&0x40000) || !npcAt<U8>(npcInfo(n),0xb9) ||
        npcCall<bool>(n,0x6c0) || !sub_0869230(n)) return false;
    auto ctrl=npcAt<void*>(n,0xf58);
    if (ctrl && npcAt<U32>(ctrl,0x78)==0xde65c4dd) return false;
    auto ray=ray105(n,5);
    if (!(npcAt<U8>(ray,0x5a)&2) || sub_04ccb60((const Unk_04ccb60_Rec*)ray)) return false;
    if (!(npcAt<U8>(npcConfig(n),2)&4)) return true;
    Unk_AiProcessHandle targets[8]={};
    Unk_AiVec4 sphere=npcAt<Unk_AiVec4>(ray,0x10);
    npcAt<float>(&sphere,12)=npcAt<float>(g_15761d0,0x104);
    RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
    return !g_161f5c0->sub_06e1810(sphere,targets,8,npcAt<U8>(n,0x178));
}

// @func 0x000a4510
bool sub_00a4510(Character* n)
{
    sub_00a47f0(n);
    if (!npcAt<U16>(n,0xe74)) return false;
    I32 slot=npcAt<U8>(n,0xe74) ? 0 : 1;
    auto params=npcCall<ThrowParams105>(n,0xdb0,slot);
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto parent=frame.GetParentSpace();
    auto local=npcAt<Unk_Vec4>(n,slot ? 0xe60 : 0xe50);
    Unk_Vec4 point(rotate105(parent->m_rot.m,local.m)+parent->m_pos.m+_mm_setr_ps(0,.1f,0,.1f));
    auto anim=npcAt<Unk_AnimData*>(sub_07dcc00((NdGameObject*)n),0x18);
    auto joint=anim->FindJointIndex(npcAt<U64>(n,0xcd0)&(1ull<<34) ? 0x81dc7b7e : 0xb42df599);
    auto pos=sub_09f6a80((const Unk_AnimDataSub28*)((U8*)anim+0x28),joint)[0];
    npcAt<U32>(n,0x10d0)=npcNow(n);
    Locator loc(pos.m,frame.GetLocatorWs().m_rot.m);
    Unk_Vec4 zero(_mm_setzero_ps());
    sub_067b080((NdGameObject*)n,0xdd921670,&loc,&point,&zero,1,true,npcAt<float>(&params,0x78),0);
    auto owner=(Process*)n;
    Unk_BoxedValue result,args[4]={};
    sub_0a71ca0(&result,nullptr,0,0x7152f2eb,owner->m_pHandle,owner->field_8c,args,args+1,args+2,args+3);
    npcAt<U8>(n,0xcd3)&=0x7f;
    return true;
}

// @func 0x000adf60
Unk_Vec4 sub_00adf60(Character* n)
{
    return aimPoint105(n,0);
}

// @func 0x000ae1e0
Unk_Vec4 sub_00ae1e0(Character* n)
{
    return aimPoint105(n,1);
}

// @func 0x000b09a0
bool sub_00b09a0(Character* n,Process* p)
{
    auto target=p && Unk_TypeRecordIsA(p->field_38,&g_1645530) ? (Character*)p : nullptr;
    if (target) {
        if (auto action=npcCall<void*>(target,0x7f8)) {
            auto first=sub_05d51c0(action);
            bool friendA=first && first!=target && g_1645f10.sub_07ce520(npcAt<U8>(n,0x178),npcAt<U8>(first,0x178));
            auto second=sub_05d51e0(action);
            if (second && second!=target && g_1645f10.sub_07ce520(npcAt<U8>(n,0x178),npcAt<U8>(second,0x178)))
                return true;
            if (friendA) return true;
        }
    }
    Unk_NpcManagerAccess access;
    for (U32 i=0;i<npcAt<U32>(access.m_pMgr,0);++i) {
        auto other=sub_00c9250(access.m_pMgr,i);
        if (!other) continue;
        auto action=npcCall<void*>(other,0x7f8);
        if (!action) continue;
        if (sub_05d51e0(action)==target) return true;
        auto h=npcAt<Unk_ProcessHandle>(action,0x248);
        if (Unk_ProcessFromHandle(h)==(Process*)target) return true;
    }
    return false;
}

// @func 0x000b6f20
void sub_00b6f20(Character* n)
{
    if (auto ctrl=npcAt<void*>(n,0xf58))
        if (!npcCall<bool>(ctrl,0x60)) return;
    auto ray=mutableRay105(n,0);
    float dt=GetProcessDeltaTime()==0.f ? 1.f/30 : GetProcessDeltaTime();
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto velocity=_mm_blend_ps(_mm_setzero_ps(),npcAt<Unk_Vec4>(n,0x230).m,13);
    Unk_Vec4 pos(frame.GetLocatorWs().m_pos.m+velocity*_mm_set1_ps(dt));
    auto pack=(Unk_ActionPack*)sub_0868880((Unk_NavCharacter*)n);
    if (pack) {
        auto owner=sub_08789d0(pack) ? sub_0796160(sub_08789d0(pack)) : nullptr;
        if ((owner && npcCall<bool>(owner,0x550)) || (npcAt<U8>(pack,0x1a4)&0xc0))
            pos=((TraversalActionPack*)pack)->sub_0891040();
    }
    npcAt<void*>(n,0x6f8)=pack && (npcAt<U8>(pack,0x1a4)&0xc0) ? npcAt<void*>(pack,0x258) : nullptr;
    auto down=_mm_setzero_ps()-rotate105(frame.GetParentSpace()->m_rot.m,_mm_setr_ps(0,1,0,0));
    source105(ray,Unk_Vec4(pos.m-down*_mm_set1_ps(.75f)));
    dest105(ray,Unk_Vec4(pos.m+down));
    npcAt<U8>(ray,0x5a)|=1;
}

// @func 0x000ba380
bool sub_00ba380(Character* n)
{
    return npcCall<bool>(n,0x750) && (npcAt<U64>(n,0xcd0)&(1ull<<49)) &&
           npcCall<bool>(n,0x740) && sub_00b1c20(n,sub_086b5d0(n),15.f);
}

// @func 0x000bb110
Unk_Vec4 sub_00bb110(Character* n,const Unk_Vec4* point)
{
    if (!GetPlayer(0) || (npcAt<U16>(n,0xcd8)&0x100)) return *point;
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto localPlayer=[&](I32 index) {
        auto parent=frame.GetParentSpace();
        return local105(parent,npcAt<BoundFrame>(GetPlayer(index),0xd0).GetLocatorWs().m_pos).m;
    };
    auto first=localPlayer(0);
    auto d=first-point->m;
    float nearest=UnkV_Dot3(d,d)[0];
    if (GetPlayer(1)) {
        d=localPlayer(1)-point->m;
        float second=UnkV_Dot3(d,d)[0];
        if (nearest>second) nearest=second;
    }
    if (!(nearest<1.f)) return *point;
    npcCall<void>(n,0xdf8);
    if (!npcCall<bool>(n,0xda0)) return *point;
    d=point->m-first;
    return Unk_Vec4(first+UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,0,1,0)));
}

// @func 0x000beb60
void sub_00beb60(Character* n)
{
    sub_08681a0(n);
    sub_086d5f0(n);
    bool active=false;
    if (auto ctrl=npcAt<void*>(n,0x610)) {
        for (U32 slot=24;slot<=28;++slot) {
            if (auto script=getController105(ctrl,slot)) ((SsAnimate*)script)->sub_075f690(0);
            if (auto simple=getSimpleController105(ctrl,slot)) ((Unk_SsAnimateSimple*)simple)->sub_0772640((Process*)n);
        }
        if (auto obj=npcCall<void*>(ctrl,0x60)) active=npcCall<bool>(obj,0xd8);
    }
    bool moving=npcCall<bool>(n,0x750);
    npcAt<U32>(n,active || moving ? 0xfa4 : 0xfa8)=npcNow(n);
    auto anim=sub_09f9630(sub_07dcc00((NdGameObject*)n));
    auto speed=npcCall<Unk_Vec4>(n,0x660).m;
    npcAt<float>(anim,0x94)=UnkV_SafeSqrt(UnkV_Dot3(speed,speed))[0];
    if (npcCall<bool>(g_156a488,0x50)) {
        auto pos=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
        sub_01d0bb0(0x760e442c,&pos,(Process*)n,0,1.f);
    }
}

// @func 0x000bee00
void sub_00bee00(Unk_Npc* npc)
{
    auto n=(Character*)npc;
    sub_05ecfe0(n);
    sub_086f6d0(n);
    sub_00b6b10(n);
    bool drawActive=sub_0037ca0(n,npcAt<void*>(n,0x1008),I32(npcNow(n)-npcAt<U32>(n,0xce4))<50,0);
    auto draw=(IDrawControl*)sub_07e0050((Process*)n);
    if (drawActive) sub_0ad0180(draw);
    else sub_0ad0260(draw);
    auto obj=npcCall<Process*>(n,0x718);
    auto def=obj ? sub_06bfbf0(obj) : nullptr;
    auto sys=sub_07e05f0((Process*)n);
    if (def && sys && npcAt<U32>(def,0xc)==13) {
        auto index=FindPointIndexById((const Unk_AttachSystem*)sys,0x61a48e01);
        auto loc=GetLocator(sys,Unk_AttachIndex{index});
        auto cache=(Unk_AnimDataSub28*)sub_09f88d0(sub_07dcc00((NdGameObject*)obj));
        auto joint=sub_07e00e0(obj,0x8ce052a6);
        if (joint>=0) {
            auto parent=npcAt<BoundFrame>(obj,0xd0).GetLocatorWs();
            auto q=_mm_xor_ps(parent.m_rot.m,_mm_setr_ps(-0.f,-0.f,-0.f,0));
            auto b=loc.m_rot.m;
            auto rot=q*_mm_permute_ps(b,0xff)+b*_mm_permute_ps(q,0xff)+cross105(q,b);
            Unk_AnimJointXform xform;
            xform.m_scale.m=_mm_set1_ps(1);
            xform.m_rot.m=_mm_blend_ps(rot,q*b-UnkV_Dot3(q,b),8);
            xform.m_trans=local105(&parent,loc.m_pos);
            sub_09f7160(cache,joint,&xform);
        }
    }
    if (sys && npcAt<U8>(n,0x43a9)) {
        Unk_AttachIndex index{g_115ae20.m_value};
        if (sub_0a053b0(sys,&index,0x9c4fb3b0) && (npcAt<float>(n,0x380)>0 || npcAt<float>(n,0x384)>0)) {
            Unk_Vec4 pos(GetLocator(sys,index).m_pos.m+npcAt<Unk_Vec4>(n,0x43b0).m);
            AddListenModeAlly((Unk_GameHud*)g_15ff120,(const Unk_Vec4f*)&pos);
        }
    }
}


BoundFrame zoneFrame105(void*) asm("_ZNK8Unk_Zone13GetBoundFrameEv");
float zoneRadius105(void*) asm("_ZNK8Unk_Zone11sub_0860940Ev");
Unk_Vec4 FindGrenadeThrowPosWs(Character*,const Unk_AiEntity*);
struct Unk_SsGroupInstance;
void BeginScriptCommand(Character*,U32,Unk_SsGroupInstance*,U32,bool);
void* eventPointer105(const Unk_BoxedValue*) asm("_ZNK10BoxedValue10GetPointerEv");

// @func 0x0009d030
bool sub_009d030(void* state,Unk_ProcessHandle h)
{
    auto snap=snapshot105(h,sub_00c6a30);
    auto other=npcAt<Unk_ProcessHandle>(snap,0x7a0);
    if (!Unk_ProcessFromHandleUnchecked(other)) return false;
    snapshot105(other,objectType105);
    if (npcAt<U8>(snap,0x7ce) || (npcAt<U8>(snap,0x6d8)&4)) return false;
    auto player=sub_04aac00(0);
    if (!Unk_ProcessFromHandleUnchecked(player) ||
        (npcAt<U8>(sub_04aac60(0),0x129)&2)) return false;
    U32 mode=npcAt<U32>(snap,0x738);
    if (npcCall<bool>(g_156a488,0x50)) {
        if (mode!=3 && mode!=4) return false;
    } else if (player.m_pRec!=other.m_pRec || player.m_id!=other.m_id || mode!=3) return false;
    if (npcAt<U8>(snap,0x7c6) || sub_0bc8b20(0)>0) return false;
    auto owner=npcCall<Unk_ProcessHandle>((void*)snap,0x10);
    if (Unk_ProcessFromHandleUnchecked(owner) || npcAt<U8>(snap,0x7c4)) return false;
    if (!npcAt<U8>(snap,0x7c0)) return true;
    if (!npcAt<U8>(snap,0x7c2) && npcAt<U8>(snap,0x7c1)) return false;
    if (npcAt<I32>(snap,0x778)>600 && npcAt<I32>(snap,0x77c)>600) return false;
    return npcCall<bool>(state,8,h);
}

// @func 0x000a6ce0
void sub_00a6ce0(Character* n,Unk_Event* ev)
{
    auto& controllers=npcAt<void*>(n,0x610);
    if (auto active=npcAt<void*>(npcAt<void*>(controllers,8),0x18)) npcCall<void>(active,0x108);
    if (auto ctrl=npcCall<void*>(controllers,0x40)) {
        if (npcCall<bool>(ctrl,0xb8)) npcCall<void>(ctrl,0xc0);
        auto info=eventPointer105(ev->m_numParams>0 ? ev->m_params : &g_17697c0);
        if (info && npcCall<void*>(n,0x718)) {
            U32 type=npcAt<U32>(info,0x48);
            if (type>=2 && type<=6) npcCall<void>(ctrl,0xa8,type!=6,0,0);
        }
    }
    NpcOwner105 owner((Process*)n);
    auto ctrl=(Unk_SsAnimateController*)&owner;
    auto skill=sub_0276670(npcAt<void*>(n,0xf10),0);
    if (!skill || (npcAt<U8>(skill,0x7e)&1)) {
        HandleEventAnimate(ev,ctrl);
        if (!npcAt<U8>(&ev->m_response,0)) TryHandleEvent(ev,ctrl);
    }
    npcAt<U8>(n,0xce0)=1;
    if (!skill) return;
    if (npcAt<U8>(skill,0x7e)&1) {
        if (!npcAt<U8>(&ev->m_response,0)) return;
    } else if (!IsEventAnimateValid(ev,ctrl)) return;
    BeginScriptCommand(n,1,nullptr,0,false);
    npcAt<U8>(n,0x11fc)&=~8;
    if (npcAt<U8>(skill,0x7e)&1) npcAt<U8>(n,0x11fc)|=npcAt<U8>(&ev->m_response,0)<<3;
    if (!(npcAt<U8>(skill,0x7e)&1)) {
        auto& h=npcAt<Unk_ProcessHandle>(n,0x11e0);
        if (auto old=Unk_ProcessFromHandle(h)) sub_0a7f5b0(old);
        npcAt<Unk_ProcessHandle>(n,0x11d0)=owner.handle;
        h=NpcOwner105(sub_0a754a0(ev,0)).handle;
    }
    ev->m_response.m_value=1;
    ev->m_response.m_extra=0;
    ev->m_response.m_type=1;
}

// @func 0x000b2950
void sub_00b2950(Character* n)
{
    Unk_ProcessHandle best={};
    float nearest=__FLT_MAX__;
    auto& group=npcAt<AiNpcGroup>(n,0xb38);
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    for (I32 i=0;i<8;++i) {
        auto h=group.GetMemberHandle(i);
        if (!Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id)) continue;
        auto snap=snapshot105(h,sub_00c6a30);
        auto pos=npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos;
        auto d=pos.m-frame.GetLocatorWs().m_pos.m;
        auto distance=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
        if (distance<nearest) {
            best=h;
            nearest=distance;
        }
    }
    if (!Unk_ProcessFromHandleNoMark(best.m_pRec,best.m_id)) return;
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto p=Unk_ProcessFromHandle(best);
    npcAt<U8>(p,0xcd6)|=0x40;
    npcAt<Locator>(p,0xed0)=frame.GetLocatorWs();
    npcAt<U32>(p,0xef0)=npcAt<U32>(n,0xa8);
}

// @func 0x000b71a0
void sub_00b71a0(Character* n)
{
    auto a=mutableRay105(n,3);
    auto b=mutableRay105(n,4);
    auto c=mutableRay105(n,5);
    npcAt<U8>(a,0x5a)&=~1;
    npcAt<U8>(c,0x5a)&=~1;
    npcAt<U8>(b,0x5a)&=~1;
    auto target=sub_009c740(n);
    if (!target) return;
    if (auto obj=npcCall<void*>(n,0x718)) {
        auto head=npcCall<Unk_Vec4>(n,0x9a0);
        auto first=sub_00adf60(n);
        auto second=sub_00ae1e0(n);
        auto origin=npcCall<Locator>(obj,0x728).m_pos.m;
        auto d=first.m-origin;
        d*=UnkV_RsqrtNR(UnkV_Dot3(d,d));
        Unk_Vec4 source(origin+d*UnkV_Dot3(head.m-origin,d));
        npcAt<U8>(a,0x5a)|=1;
        source105(a,source);
        dest105(a,first);
        npcAt<U8>(b,0x5a)|=1;
        source105(b,source);
        dest105(b,second);
    }
    npcAt<U8>(c,0x5a)|=1;
    source105(c,sub_009f600(n));
    dest105(c,FindGrenadeThrowPosWs(n,target));
}

// @func 0x000c1a40
bool sub_00c1a40(Character* n,Unk_Vec4* out,const Unk_Vec4* point,U32 mode,float radius,float margin)
{
    auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
    Unk_FindNavMeshParams q={};
    q.m_pos=*point;
    q.m_radius=radius;
    q.m_yThreshold=10;
    sub_089a6e0(g_1520860,&q);
    Unk_Vec4 pos=*point;
    if (q.m_pMesh) pos=q.m_nearestPos;
    else {
        auto local=local105(parent,pos);
        auto best=sub_08693c0((Unk_NavCharacter*)n)->sub_089f320(local);
        pos.m=rotate105(parent->m_rot.m,best.m)+parent->m_pos.m;
    }
    auto zone=(U8*)n+0x42d0;
    if (mode==1 && !zoneContains105(zone,&pos,nullptr,.5f)) {
        auto center=zoneFrame105(zone).GetLocatorWs().m_pos;
        auto d=pos.m-center.m;
        auto dir=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps());
        float r=zoneRadius105(zone);
        if (margin<r*.5f) pos.m=center.m+dir*_mm_set1_ps(r-margin);
    }
    *out=pos;
    return q.m_pMesh!=nullptr;
}

// @func 0x000c1e90
bool sub_00c1e90(Character* n,void* out,const Unk_Vec4* point,I32 expanded,I32 flags)
{
    if (npcAt<float>(n,0x12d4)==-__FLT_MAX__) sub_00b5bf0(n);
    float upper=npcAt<float>(n,0x12d4);
    float lower=npcAt<float>(n,0x12d0);
    float bias=expanded ? .1f : 0;
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto d=frame.GetLocatorWs().m_pos.m-point->m;
    auto squared=UnkV_Dot3(d,d);
    float distance=UnkV_SafeSqrt(squared)[0];
    auto facing=rotate105(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    auto direction=UnkV_NormalizeOr(d,squared,facing);
    float range;
    if ((flags&1) && distance<lower*(1+bias)) range=lower*1.333f;
    else if ((flags&2) && distance>upper*(1-bias)) range=upper*.75f;
    else return false;
    Unk_Vec4 target(point->m+direction*_mm_set1_ps(range));
    auto parent=frame.GetParentSpace();
    Unk_Vec4 result=target;
    sub_00c1a40(n,&result,&target,1,1.5f,0.f);
    npcAt<Unk_Vec4>(out,0)=local105(parent,result);
    return true;
}


I32 sub_04f4bd0(void*,I32,U32,I32);
bool sub_04ad130(U32);
const Process* sub_07be6b0(const Process*);
void sub_021eed0(void*,AiThreatGroup*);
bool HasEntityForGameObject(void*,Process*);
struct Unk_0899d50_Rec;
Unk_Vec4 sub_0899d50(const Unk_0899d50_Rec*);
void sub_0869e40(Unk_NavCharacter*,Unk_ActionPack*);
void sub_07deaa0(NdGameObject*,const Unk_Vec4*);
void sub_02d3410(void*) asm("_ZN24Unk_MeleeInteractControl11sub_02d3410Ev");
void sub_009fc30(Character*);
void sub_021a4c0(void*);
void sub_01a3030(void*);
void noiseKill105(void*) asm("_ZN13Unk_NoiseRays11sub_01d0e50Ev");
void sub_0426ee0(U32,U32);
void sub_03f7930(void*,U32);
struct Unk_05afd30;
void RemoveNpc(Unk_05afd30*,Process*);
void sub_0092f20(Character*);
static bool clearRay105(const Unk_Ray* ray)
{
    U8 flags=npcAt<U8>(ray,0x5a);
    if (!(flags&2)) return false;
    if (!(flags&4)) return true;
    auto d=npcAt<Unk_Vec4>(ray,0x10).m-npcAt<Unk_Vec4>(ray,0).m;
    float hit=npcAt<float>(ray,0x40);
    return hit>1 && __builtin_fabsf(UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]-hit)<5;
}

// @func 0x0009a790
bool sub_009a790(Unk_NavCharacter* owner,float fadeOut)
{
    auto n=(Character*)owner;
    auto nav=sub_08681a0(n);
    if (!nav) return false;
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    frame.GetLocatorWs();
    Unk_ApSearchParams search={};
    search.m_pos=frame.GetLocatorWs().m_pos;
    sub_08990b0(&search.m_hMesh,sub_08990d0((const Unk_NavMeshHandle*)nav));
    search.m_radius=1;
    search.m_yThreshold=2;
    search.field_18=1000;
    search.field_38=~0u;
    search.field_3c=1;
    search.field_44=0xffbbbbbb;
    search.m_typeMask=9;
    search.m_offsetY=.38f;
    Unk_ActionPack* candidates[256];
    U32 count=sub_0885ef0(candidates,256,&search);
    struct Params {
        BoundFrame frame;
        Locator loc;
        Unk_Vec4 value;
        U32 data[12];
    } args={};
    static_assert(sizeof(Params)==0xc0,"action parameters");
    args.loc.m_pos.m=args.value.m=_mm_setzero_ps();
    args.loc.m_rot.m=_mm_setr_ps(0,0,0,1);
    npcAt<I32>(&args,0xa4)=1;
    float minDistance=__FLT_MAX__;
    Unk_ActionPack* best=nullptr;
    for (U32 i=0;i<count;++i) {
        auto pack=candidates[i];
        if (!pack || npcAt<U32>(pack,8)!=0xac710200 || !npcCall<bool>(pack,0xa0,n)) continue;
        auto pos=sub_0899d50((const Unk_0899d50_Rec*)pack);
        auto d=frame.GetLocatorWs().m_pos.m-pos.m;
        float distance=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
        if (distance<minDistance) {
            best=pack;
            minDistance=distance;
        }
    }
    if (!best) return false;
    sub_0869e40(owner,best);
    npcAt<U8>(&args,0xb4)|=8;
    npcAt<float>(&args,0xac)=fadeOut;
    auto ctrl=npcAt<void*>(npcAt<void*>(n,0x610),8);
    npcCall<void>(npcAt<void*>(ctrl,8),0xa8,best,&args);
    return true;
}

// @func 0x0009f920
void OnKillProcess(Character* n)
{
    Unk_Vec4 zero(_mm_setzero_ps());
    sub_07deaa0((NdGameObject*)n,&zero);
    npcAt<Unk_NpcInteractControl>(n,0x43c0).sub_02ccff0();
    sub_02d3410((U8*)n+0x4438);
    if (!(npcAt<U8>(n,0x40)&2)) {
        sub_009fc30(n);
        auto controllers=npcAt<void*>(n,0x610);
        RECON_ASSERT(controllers,"pAnimControllers",NPC105_FILE,"OnKillProcess",0x8e8);
        for (U32 slot=24;slot<=28;++slot)
            if (auto ctrl=getController105(controllers,slot)) npcCall<void>(ctrl,0x28);
        sub_076ec60((Unk_SsAction*)((U8*)n+0x1298));
        if (npcAt<void*>(n,0xf58)) sub_00ad810(n);
        if (auto k=npcAt<void*>(n,0xf40)) sub_021a4c0(k);
        if (auto ctrl=npcAt<void*>(n,0xf18)) sub_01a3030(ctrl);
        if (auto noise=npcAt<void*>(n,0xf20)) noiseKill105(noise);
        if (auto dm=npcAt<void*>(n,0xf80)) ((Dismemberment*)dm)->~Dismemberment();
        if (g_15dee08[0x32]) {
            U32 id=npcAt<U32>(n,0xa8);
            U32 obj=npcCall<void*>(n,0x138) ? npcAt<U32>(npcCall<void*>(n,0x138),0x28) : 0;
            sub_0426ee0(id,obj);
            sub_03f7930(g_15d5d40,npcAt<U32>(n,0xa8));
        }
        npcCall<void>(npcAt<void*>(npcAt<void*>(controllers,8),0x18),0xf0);
        auto h=npcAt<Unk_ProcessHandle>(n,0xc98);
        if (auto p=Unk_ProcessFromHandle(h)) {
            auto group=(Unk_05afd30*)((U8*)p+npcAt<I64>(n,0xca8));
            if (group) RemoveNpc(group,(Process*)n);
        }
        Unk_NpcManagerAccessB access;
        sub_00d18f0(access.m_pMgr,(Process*)n);
    }
    for (I32 off=0xeb8;off<=0xec0;off+=8) {
        auto& ctrl=npcAt<void*>(n,off);
        if (ctrl) {
            npcCall<void>(ctrl,0x48,n);
            ctrl=nullptr;
        }
    }
    sub_0092f20(n);
}

// @func 0x000a4210
void sub_00a4210(Character* n)
{
    auto h=npcAt<Unk_ProcessHandle>(n,0x10c0);
    auto item=Unk_ProcessFromHandle(h);
    if (!item) return;
    auto source=(Process*)n;
    if (auto knowledge=npcAt<void*>(n,0xf40)) {
        auto other=npcAt<Unk_ProcessHandle>(knowledge,0x100);
        auto p=Unk_ProcessFromHandle(other);
        if (p && I32(npcNow(n)-npcAt<U32>(knowledge,0xe4))/300.f<=.5f) {
            source=p;
            if (npcAt<U32>(p,0x30)==0xa5a63e9b) sub_04f4bd0(g_15eed78,1,0xf7f05fac,0);
        }
    }
    auto owner=(Process*)n;
    Unk_BoxedValue result,args[4]={};
    sub_0a71ca0(&result,nullptr,0,0xa4074fdb,owner->m_pHandle,owner->field_8c,args,args+1,args+2,args+3);
    npcAt<U8>(n,0xcd3)&=0x7f;
    auto velocity=npcAt<Unk_Vec4>(n,0x230);
    float speed=UnkV_SafeSqrt(UnkV_Dot3(velocity.m,velocity.m))[0];
    auto& frame=npcAt<BoundFrame>(item,0xd0);
    auto loc=frame.GetLocatorWs();
    auto pos=frame.GetLocatorWs().m_pos;
    sub_067b080((NdGameObject*)source,0xdd921670,&loc,&pos,&velocity,1,true,speed,0);
    sub_0a7f5b0(item);
}

// @func 0x000ada10
bool sub_00ada10(Character* n,bool ignoreRays,bool requireHandle)
{
    if (sub_04ad130(0)) return false;
    auto entity=sub_009c740(n);
    bool valid=false;
    if (entity && ((!requireHandle && sub_00add70(n)) ||
            Unk_ProcessFromHandle(entity->field_38))) {
        valid=true;
        if (!ignoreRays) {
            auto a=ray105(n,3);
            auto b=ray105(n,4);
            valid=clearRay105(a) || clearRay105(b);
        }
    } else if (auto ctrl=npcAt<void*>(n,0xf60)) {
        if (npcCall<bool>(ctrl,0x40,nullptr)) return true;
    }
    if (auto p=npcCall<Process*>(n,0xb90)) {
        auto obj=sub_07be6b0(p);
        if ((npcAt<U8>(p,0x144)&2) || (obj && npcCall<bool>((Process*)obj,0x6c0))) return false;
    }
    return valid;
}

// @func 0x000b2370
void sub_00b2370(Character* n)
{
    AiThreatGroup group;
    group.sub_01ffa00();
    sub_021eed0(npcAt<void*>(n,0xf40),&group);
    auto owner=(Process*)n;
    for (I32 i=0;i<group.sub_01ffbd0();++i) {
        auto threat=group.GetThreat(i);
        auto age=sub_020c9f0(threat,npcAt<Unk_AiFrame>(threat,0x78));
        if (npcAt<I32>(&age,0)>=150) continue;
        auto& h=threat->field_38;
        Unk_BoxedValue result,args[4]={};
        if (!HasEntityForGameObject(npcAt<void*>(n,0xf40),Unk_ProcessFromHandle(h))) {
            args[0].m_value=npcAt<U32>(threat,0x20);
            args[0].m_type=3;
            sub_0a71ca0(&result,nullptr,0,0x19ccd42a,owner->m_pHandle,owner->field_8c,args,args+1,args+2,args+3);
        }
        auto sender=NpcOwner105(Unk_ProcessFromHandle(h)).handle;
        Unk_BoxedValue blank[4]={};
        sub_0a71ca0(&result,sender.m_pRec,sender.m_id,0xc6c29e22,owner->m_pHandle,owner->field_8c,
                    blank,blank+1,blank+2,blank+3);
    }
}

// @func 0x000b7ae0
void sub_00b7ae0(Character* n)
{
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto loc=frame.sub_0a7c430();
    auto ray=mutableRay105(n,0);
    auto parent=frame.GetParentSpace();
    if (npcAt<U8>(ray,0x5a)&2) {
        auto& surface=npcAt<U64>(n,0x6e0);
        surface=0;
        if (npcAt<U8>(ray,0x5a)&4) {
            auto d=npcAt<Unk_Vec4>(ray,0x10).m-npcAt<Unk_Vec4>(ray,0).m;
            auto delta=d*UnkV_RsqrtNR(UnkV_Dot3(d,d))*_mm_set1_ps(npcAt<float>(ray,0x40)-.75f);
            auto project=[&](__m128 v){ return unrotate105(parent->m_rot.m,rotate105(loc.m_rot.m,v)); };
            npcAt<Unk_Vec4>(n,0x700).m=npcAt<Unk_Vec4>(n,0x110).m+project(delta);
            npcAt<Unk_Vec4>(n,0x710).m=project(npcAt<Unk_Vec4>(ray,0x30).m);
            surface=npcAt<U16>(ray,0x26);
            if (!npcCall<void*>(n,0x6a8)) surface=0x100;
        }
        auto& flags=npcAt<U64>(n,0xcd0);
        if (!(flags&0x2000000)) {
            flags|=0x2000000;
            if (!sub_0870fc0((Process*)n) && !npcCall<bool>(n,0x9c0)) npcAt<U8>(n,0x5f1)|=8;
        }
    }
    if (g_15761d0[0x108] && sub_08681a0(n)) {
        auto poly=sub_08991d0(&npcAt<NavPolyHandle>(sub_08681a0(n),8));
        if (poly) {
            Unk_Vec4 pos,normal;
            sub_089c360(poly,&pos,&normal,npcAt<Unk_Vec4>(n,0x110));
            npcAt<Unk_Vec4>(n,0x700)=pos;
            npcAt<Unk_Vec4>(n,0x710)=normal;
        }
    }
}


void sub_07e99a0(U8*);
void sub_00bbac0(Character*);
void sub_01b81f0(void*,Character*);
float sub_0866be0(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,const Unk_PointCurve*);
float sub_01ddaa0();
extern ConversationHandle g_16207d0;
void sub_0017270(void*,U32,const U8*,const FactDictionary*,const ConversationHandle*,void*);
void sub_01b6c70(void*,Character*,Process*);

bool sub_03f76e0(void*,Process*,U32);
void sub_03f76b0(void*,Process*);
void sub_009af20(Character*);
void sub_0a802f0(Process*,StringId32);
ProcessSnapshot* sub_07c27c0(ProcessSnapshot*);
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
Process* sub_049c950(Process*);
bool sub_0a72050(Unk_Event*,Process*,bool);
AnimLayer* sub_09fa650(void*,U32);

// @func 0x0009ab30
I32 sub_009ab30(Character* n,Unk_ProcessSpawnInfo* info)
{
    if (g_15dee08[0x32]) {
        auto link=npcCall<void*>(n,0x138);
        if (link && (npcAt<U16>(link,0x50)&0x1000)) sub_03f76b0(g_15d5d40,(Process*)n);
        else sub_03f76e0(g_15d5d40,(Process*)n,npcAt<U32>(n,0x1038));
    }
    if (sub_0870f40((Process*)n,false)==0) npcAt<float>(n,0x67c)=.35f;
    auto nav=sub_08681a0(n);
    if (nav && npcAt<float>(nav,0x58)==0) nav->sub_089e500(sub_0870f40((Process*)n,false));
    npcAt<U8>(n,0xcd0)&=~8;
    if (npcAt<U32>(spawn105(n,0x300),0x34)) {
        if (g_15dee08[0x32] && !sub_03f3780(g_15d5d40)) {
            auto anim=sub_07dcc00((NdGameObject*)n);
            auto entry=sub_09f99e0(anim,npcAt<U32>(spawn105(n,0x300),0x34));
            float duration=2.f;
            if (entry) {
                auto clip=npcAt<void*>(entry,0x28);
                duration=.5f*(npcAt<float>(clip,0x28)/npcAt<float>(clip,0x1c));
            }
            sub_09f5120(sub_09fa650(sub_07dcc00((NdGameObject*)n),0x7efa5a21), 1.f, duration, 1);
        }
        npcAt<U8>(n,0xcd0)|=8;
    }
    I32 result=n->Character::vf_68(info);
    if (result>0) return result;
    if (npcAt<void*>(spawn105(n,0x300),0x70)) {
        Unk_ScriptValue arg={};
        npcAt<U32>(&arg,0)=npcAt<U32>(n,0xa8);
        EvalEx(npcAt<Unk_ScriptLambda*>(spawn105(n,0x300),0x70),1,&arg);
    }
    npcAt<I32>(n,0x42ac)=1;
    npcAt<U32>(n,0x42b0)=npcNow(n);
    npcAt<I32>(n,0x42b4)=3000;
    result=npcCall<I32>(n,0xbe8);
    sub_009af20(n);
    if (npcAt<U32>(spawn105(n,0x300),0x68))
        sub_0a802f0((Process*)n,npcAt<U32>(spawn105(n,0x300),0x68));
    return result;
}

// @func 0x000a64e0
void sub_00a64e0(Character* n,Unk_Event* event)
{
    auto param=[&](I32 i) { return event->m_numParams>i ? &event->m_params[i] : &g_17697c0; };
    if (U32(param(4)->m_value)!=0x0da11fdc) return;
    auto h=param(5);
    auto source=Unk_ProcessFromHandle((Unk_ProcessHandleRec*)h->m_value,h->m_extra);
    auto player=sub_049c950(source);
    if (player && param(6)->m_type && !npcCall<bool>(npcAt<void*>(player,0x1100),0x68)) {
        auto frame=(BoundFrame*)eventPointer105(param(0));
        auto normal=*(const Unk_Vec4*)param(1)->m_value;
        auto pos=frame->GetLocatorWs().m_pos;
        alignas(16) Unk_NetAttack attack;
        sub_003c350(&attack,0);
        npcAt<void* const*>(&attack,0)=g_1476240+2;
        auto origin=new((U8*)&attack+0x880) BoundFrame();
        npcAt<U32>(&attack,0x8e0)=1;
        __builtin_memset((U8*)&attack+0x8f0,0,0xc4);
        attack.field_9b4&=~0x3ff;
        if (n) {
            attack.m_attackerRec=((Process*)n)->m_pHandle;
            attack.m_attackerId=((Process*)n)->field_8c;
            *origin=BoundFrame(npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos,Unk_Binding());
            attack.field_9b4|=0x200;
        }
        attack.m_damage=0;
        npcAt<U32>(&attack,0xb4)=1;
        npcAt<U32>(&attack,0x108)=10;
        sub_0a6dec0(&npcAt<RigidBodyHandle>(&attack,0xf0),(RigidBody*)eventPointer105(param(6)));
        npcAt<Unk_Vec4>(&attack,0xc0)=pos;
        npcAt<Unk_Vec4>(&attack,0xe0)=normal;
        npcAt<Unk_Vec4>(&attack,0xd0).m=rotate105(frame->GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
        auto target=NpcOwner105(source).handle;
        sub_003c800(&attack,target.m_pRec,target.m_id);
        sub_003c7e0(&attack);
    }
    if (auto receiver=sub_0a7a3d0(&g_1769bb0,0x736e1e45)) sub_0a72050(event,receiver,false);
}

// @func 0x000a68c0
void sub_00a68c0(Character* n,Unk_Event* event)
{
    auto arg=event->m_numParams>0 ? event->m_params : &g_17697c0;
    auto p=Unk_ProcessFromHandle((Unk_ProcessHandleRec*)arg->m_value,arg->m_extra);
    U32 id=p ? npcAt<U32>(p,0xa8) : 0;
    auto skill=npcAt<void*>(n,0xf58);
    if (!(npcAt<U16>(n,0xcd8)&0x200) && (!skill || npcAt<U32>(skill,0x78)!=0xde65c4dd)) {
        FactEntry entries[16];
        FactDictionary dict={entries,16,0};
        Unk_BoxedValue actor={npcAt<U32>(n,0xa8),0,3};
        Unk_BoxedValue target={id,0,3};
        FactEntry a(0xb01c028e,actor);
        sub_0007480(&dict,&a);
        FactEntry b(0x132df48f,target);
        sub_0007480(&dict,&b);
        sub_0017270(g_1565d90,0x0fb3b82d,(const U8*)n,&dict,&g_16207d0,(void*)nullptr);
        actor.m_value=npcAt<U32>(n,0xa8);
        Unk_BoxedValue blank={};
        sub_0777390(&g_1642b90,0x0fb3b82d,&actor,&target,&blank,&blank);
    }
    auto link=npcAt<void**>(n,0xf78);
    if (link && *link) sub_01b6c70(*link,n,p);
}

// @func 0x000af940
void sub_00af940(Character* n,bool back,bool force)
{
    auto& controllers=npcAt<void*>(n,0x610);
    auto ctrl=npcCall<void*>(controllers,0x60);
    if (!force) {
        if (npcCall<bool>(ctrl,0x108) || !controllers) return;
        if (npcCall<bool>(npcCall<void*>(controllers,0x30),0x138)) return;
    }
    auto now=npcNow(n);
    auto last=npcCall<Unk_AiFrame>(ctrl,0xf0);
    if (I32(now-npcAt<U32>(&last,0))<=(back ? 600 : 300)) return;
    auto entity=sub_009c740(n);
    if (!entity) return;
    auto pos=sub_020b6c0(entity,sub_020cc60(entity));
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto d=pos.m-frame.GetLocatorWs().m_pos.m;
    auto dir=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,0,1,0));
    auto probe=[&](__m128 v) {
        Unk_Bitmap2dRay ray;
        _mm_storeu_ps(ray.origin,frame.GetLocatorWs().m_pos.m);
        _mm_storeu_ps(ray.dir,v);
        sub_08681a0(n)->sub_089fa60(&ray);
        return (ray.result&0x7f)==4;
    };
    auto move=_mm_setzero_ps()-dir;
    if (back) {
        if (!probe(move+move)) return;
    } else {
        auto side=cross105(dir,_mm_setr_ps(0,1,0,0));
        move=UnkV_NormalizeOr(side,UnkV_Dot3(side,side),_mm_setr_ps(1,0,0,0));
        if (sub_0c6f700()>.5f) move=_mm_setzero_ps()-move;
        if (!probe(move)) {
            move=_mm_setzero_ps()-move;
            if (!probe(move+move)) {
                move=_mm_setzero_ps()-dir;
                if (!probe(move+move)) return;
            }
        }
    }
    Unk_Vec4 facing(dir),step(move);
    npcCall<void>(npcCall<void*>(controllers,0x60),0xe0,&facing,&step);
}

// @func 0x000b2c30
void UpdateReachableFollowPolys(Character* n)
{
    auto& results=npcAt<Unk_ReachablePolysResults*>(n,0x2b88);
    RECON_ASSERT(!results,"!m_pFindFollowPolyResults",NPC105_FILE,"UpdateReachableFollowPolys",0x20ab);
    if (g_15dee08[0x32] && !(npcAt<U16>(n,0xcd0)&0x4000)) return;
    Unk_FollowSettings settings={};
    settings.field_24=3;
    npcAt<Unk_Vec4>(&settings,0x50).m=_mm_setzero_ps();
    if (!sub_00de9f0(n,&settings)) return;
    auto snap=snapshot105(settings.m_hLeader,objectType105);
    auto parent=sub_07c27c0((ProcessSnapshot*)snap);
    auto pos=npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos;
    Unk_NavMesh* mesh=nullptr;
    if (parent) {
        auto ctrl=npcAt<void*>(parent,0x108);
        if (ctrl) mesh=sub_08990d0(&npcAt<Unk_NavMeshHandle>(ctrl,0x10));
    }
    auto nav=sub_08681a0(n);
    if (!mesh) {
        Unk_FindNavMeshParams q={};
        q.m_pos=pos;
        q.m_radius=q.m_yThreshold=1;
        sub_089a6e0(g_1520860,&q);
        mesh=q.m_pMesh;
    }
    if (!nav || !mesh) return;
    Unk_ReachablePolysParams params={};
    params.field_00=local105(npcAt<BoundFrame>(n,0xd0).GetParentSpace(),pos);
    sub_08990b0(&npcAt<Unk_NavMeshHandle>(&params,0x20),mesh);
    params.m_radius=25;
    params.m_yThreshold=2;
    params.field_18=40;
    params.field_34=npcAt<U32>(nav,0x2c);
    params.field_38=~0u;
    params.field_3c=1u<<(npcAt<U8>(nav,0x34)&31);
    params.field_40=(settings.field_20>>3)&2;
    params.field_44=0xffbbbbbb;
    Unk_AllocContext context={11};
    results=(Unk_ReachablePolysResults*)sub_0c81270(0x6020,&context,16);
    __builtin_memset(results,0,0x6020);
    BeginFindReachableNavPolys(params,"",0,"",results);
}

// @func 0x000bd6f0
void sub_00bd6f0(Unk_ProcessStateObj* state)
{
    auto n=npcAt<Character*>(state,8);
    sub_07e99a0((U8*)state);
    auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x40);
    if (ctrl && npcCall<I32>(ctrl,0xa0)) {
        if (auto props=npcAt<Unk_1495080*>(n,0xf28)) {
            auto h=sub_01be320(props);
            if (Unk_ProcessFromHandleUnchecked(h)) {
                npcAt<U32>(n,0x4394)=npcNow(n);
                npcAt<Unk_ProcessHandle>(n,0x4398)=h;
            }
        }
    }
    sub_00b7ae0(n);
    sub_00b7e40(n);
    auto ray=mutableRay105(n,0);
    bool hit=(npcAt<U8>(ray,0x5a)&6)==6;
    auto body=hit ? rayHit105(ray) : nullptr;
    RigidBodyHandle handle;
    sub_0a6dec0(&handle,body);
    npcAt<RigidBodyHandle>(n,0xea0)=handle;
    if (hit) npcCall<void>(n,0x1a8,body);
    sub_00bbac0(n);
    if (npcCall<bool>(n,0x6c0) && (!g_15dee08[0x32] || !npcCall<bool>(n,0x9c0))) npcCall<void>(n,0xaa0);
    npcCall<void>(n,0x648);
    auto& timer=npcAt<float>(n,0x10a4);
    if (timer>0) {
        timer-=npcAt<float>(npcAt<void*>(n,0xb0),0x18);
        if (!(timer>0)) timer=0;
    }
    auto& flags=npcAt<U64>(n,0xcd0);
    if ((npcAt<U16>(n,0xcd8)&0x800) && (flags>>63)) flags|=1ull<<48;
    auto active=npcAt<void*>(n,0xf58);
    if (!active || npcAt<U32>(active,0x78)!=0xde65c4dd) {
        auto link=npcAt<void**>(n,0xf78);
        if (link && *link) sub_01b81f0(*link,n);
    }
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto& last=npcAt<Unk_Vec4>(n,0xc20);
    auto delta=last.m-frame.GetLocatorWs().m_pos.m;
    if (UnkV_Dot3(delta,delta)[0]>.25f) {
        last=frame.GetLocatorWs().m_pos;
        sub_00bdac0(n);
    }
    npcCall<void>(n,0xaa8);
}

// @func 0x000c14a0
bool sub_00c14a0(Character* n)
{
    auto entity=sub_009c740(n);
    if (!entity) return false;
    auto p=Unk_ProcessFromHandle(entity->field_38);
    if (!p || !npcCall<bool>(n,0xd20) || !(npcAt<U8>(n,0xcd8)&0x20)) return false;
    auto post=GetAssignedPost(n,npcAt<U8>(GetCombatParams(n),0x17) ? 12 : 8);
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    if (sub_06dab00(&post)) {
        auto d=sub_06da820(&post).m-frame.GetLocatorWs().m_pos.m;
        if (UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]>3.f) return false;
    }
    Unk_CombatVector v;
    if (!sub_00b6af0(n,NpcOwner105(p).handle,&v)) return false;
    auto settings=sub_01ddab0();
    auto pos=frame.GetLocatorWs().m_pos;
    Unk_Vec4 direction(rotate105(v.field_10.m,_mm_setr_ps(0,0,1,0)));
    if (!(sub_0866be0(pos,v.field_00,direction,(const Unk_PointCurve*)&settings)>=1.f)) return false;
    float projection=UnkV_Dot3(pos.m-v.field_00.m,direction.m)[0];
    return sub_01ddaa0()>projection;
}


void sub_0016fc0(void*,U32,const FactDictionary*,const ConversationHandle*,void*);
I32 sub_0907c10(const RigidBody*);
U32 sub_09fb8e0(void*,U32);
Locator sub_086bdf0(NdGameObject*);
Unk_Vec4 sub_07dcbe0(NdGameObject*);

// @func 0x000a16d0
bool sub_00a16d0(Unk_Npc* n,void* other,void* point,void* direction,bool force)
{
    if ((npcAt<U16>(n,0xcd8)&0x100) || !(npcAt<U8>(npcConfig(n,0x303),0)&8)) return false;
    auto controllers=npcAt<void*>(n,0x610);
    if (!controllers) return false;
    auto ctrl=npcAt<void*>(npcAt<void*>(controllers,8),0xa8);
    if (!ctrl) return false;
    bool active=npcCall<bool>(ctrl,0xd0);
    if (!npcCall<bool>(n,0xa40)) return active;
    if (!other) return false;
    auto v=npcAt<Unk_Vec4>(direction,0).m;
    auto velocity=npcAt<Unk_Vec4>(n,0x230).m;
    auto unit=UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setr_ps(1,0,0,0));
    auto delta=v*_mm_set1_ps(.25f)+npcAt<Unk_Vec4>(other,0x230).m-velocity;
    auto pos=sub_07dcbe0((NdGameObject*)n);
    auto start=npcAt<Unk_Vec4>(point,0).m;
    auto segment=(start+delta)-start;
    auto offset=_mm_blend_ps(start,pos.m,13)-start;
    auto lengthSq=UnkV_Dot3(segment,segment);
    if (!(lengthSq[0]<__FLT_EPSILON__)) {
        float t=(UnkV_Dot3(segment,offset)*UnkV_RecipNR(lengthSq))[0];
        t=!(t<=1) ? 1 : t>=0 ? t : 0;
        offset-=segment*_mm_set1_ps(t);
    }
    float distance=UnkV_SafeSqrt(UnkV_Dot3(offset,offset))[0];
    if (!(sub_0870f40((Process*)n,true)>distance)) return false;
    auto move=UnkV_NormalizeOr(velocity,UnkV_Dot3(velocity,velocity),_mm_setr_ps(0,1,0,0));
    if (!active && UnkV_Dot3(move,unit)[0]>.707) return false;
    npcAt<U8>(n,0xcd2)|=2;
    if (!active && !force && npcAt<float>(n,0x10a8)<1) return false;
    Unk_Vec4 end(npcAt<Unk_Vec4>(point,0).m+delta);
    npcCall<void>(n,0xa48,point,&end);
    npcAt<float>(n,0x10a8)=0;
    return true;
}

// @func 0x000b6b10
void sub_00b6b10(Character* n)
{
    RECON_ASSERT(sub_07dcc00((NdGameObject*)n),"GetAnimControl()",NPC105_FILE,"SetupRaycasts",0x2452);
    if (!sub_07dcc00((NdGameObject*)n)) return;
    if (npcCall<bool>(n,0x6c0)) {
        if (npcAt<U8>(n,0x5f1)&2) sub_00b6f20(n);
        return;
    }
    if (!(npcAt<U8>(n,0xcd0)&8)) {
        sub_00b71a0(n);
        if (npcAt<I16>(npcConfig(n,0x303),0)<0) {
            auto ray=mutableRay105(n,6);
            if ((npcAt<U8>(ray,0x5a)&6)==6) {
                U32 id=0,joint=0;
                if (auto body=rayHit105(ray)) {
                    auto h=npcAt<Unk_ProcessHandle>(body,0x88);
                    if (auto p=Unk_ProcessFromHandle(h)) {
                        I32 index=sub_0907c10(body);
                        if (auto anim=sub_07dcc00((NdGameObject*)p)) joint=sub_09fb8e0(anim,index);
                        id=npcAt<U32>(p,0xa8);
                    }
                }
                auto owner=(Process*)n;
                Unk_BoxedValue result,args[4]={{id,0,3},{joint,0,3},{},{}};
                sub_0a71ca0(&result,nullptr,0,0x1fb4ae57,owner->m_pHandle,owner->field_8c,args,args+1,args+2,args+3);
                npcAt<U8>(npcConfig(n,0x303),1)&=0x7f;
            }
            auto loc=sub_086bdf0((NdGameObject*)n);
            auto pos=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
            source105(ray,Unk_Vec4(pos.m+_mm_setr_ps(0,.5f,0,0)));
            dest105(ray,loc.m_pos);
            npcAt<U8>(ray,0x5a)|=1;
            if (npcAt<float>(ray,0x14)-npcAt<float>(ray,4)<0)
                dest105(ray,Unk_Vec4(npcAt<Unk_Vec4>(ray,0).m+_mm_setr_ps(0,1,0,0)));
        }
    }
    sub_00b6f20(n);
    sub_00b7480(n);
    sub_00b74c0(n);
}

// @func 0x000c3470
bool RemarkAboutCorpse(Character* n,Process* corpse,const I32* since)
{
    I32 offset;
    if (sub_0bebb00(npcAt<Unk_TypeRecord*>(corpse,0x38),0xac6f8fdd)) {
        RECON_ASSERT(npcCall<bool>(corpse,0x6c0),"pCorpseNpc->IsDead()",NPC105_FILE,"RemarkAboutCorpse",0x4100);
        offset=0x4384;
    } else if (npcAt<U32>(corpse,0x30)==0xf790f48c) offset=0x6f4;
    else return false;
    I32 stamp=npcAt<I32>(corpse,offset+4);
    if (stamp<=*since) return false;
    I32 age=npcNow(n)-stamp;
    if (age<600) return false;
    U32 id=npcAt<U32>(corpse,offset);
    switch (id) {
    case 0x893f2eb7: case 0x8e908691: case 0x974baed3:
    case 0xb13cf8bf: case 0xc04c8efa: case 0xb708d1b7: break;
    default: return false;
    }
    FactEntry entries[16];
    FactDictionary facts={entries,16,0};
    auto add=[&](U32 key,U32 value) {
        Unk_BoxedValue box={value,0,3};
        FactEntry entry(key,box);
        sub_0007480(&facts,&entry);
    };
    add(0xb01c028e,npcAt<U32>(n,0xa8));
    add(0x132df48f,npcAt<U32>(corpse,0xa8));
    add(0xb69cce26,id);
    sub_0016fc0(g_1565d90,age<1500 ? 0x2c4c22dd : 0x6e99a9a5,&facts,&g_16207d0,(void*)nullptr);
    if (g_15761d0[0x289]) {
        I32 duration=1500;
        Unk_Vec4 color(_mm_set1_ps(1));
        sub_0037890(n,age<1500 ? "Holy shit..." : "Gross...",&duration,&color);
    }
    return true;
}


#include "unk/msg.h"
extern "C" void qsort(void*,size_t,size_t,I32(*)(const void*,const void*));
const Unk_ProcessHandle* sub_03f5870(void*,U32);
bool sub_021c6b0(void*,const Unk_Vec4*);
extern U8 g_156feaa;
static __m128 mulQuat105(__m128 q,__m128 b)
{
    auto rot=q*_mm_permute_ps(b,0xff)+b*_mm_permute_ps(q,0xff)+cross105(q,b);
    return _mm_blend_ps(rot,q*b-UnkV_Dot3(q,b),8);
}

// @func 0x000a0cc0
I32 sub_00a0cc0(Character* n,Process* target)
{
    if (!(npcAt<U16>(n,0xcd0)&0x4000)) {
        auto entry=sub_03f5870(g_15d5d40,npcAt<U32>(n,0xa8));
        return entry ? npcAt<I32>(entry,0x84) : -1;
    }
    auto e=sub_021cab0(npcAt<void*>(n,0xf40),NpcOwner105(target).handle);
    if (!e) return 1;
    if (npcAt<U8>(GetCombatParams(n),0x17)) {
        auto age=sub_020c9f0(e,sub_020b3c0(e,-1));
        return I32(age.m_value)>900 ? 1 : -1;
    }
    Unk_AiFrame limit;
    limit.m_value=300;
    I32 kind=sub_020d080(e,limit);
    I32 result=-1,skillValue=-1;
    if (Unk_TypeRecordIsA(((Process*)n)->field_38,&g_15790d0)) {
        auto smoke=sub_07c4000();
        auto pos=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
        result=smoke->sub_07c4260(pos) ? 1 : -1;
        if (auto skill=npcAt<void*>(n,0xf58)) {
            Unk_Vec4 a(_mm_setzero_ps()),b(_mm_setzero_ps());
            skillValue=npcCall<I32>(skill,0xb8,0,0,&a,&b);
        }
    } else if (Unk_ProcessFromHandle(e->field_38)) {
        auto predicted=sub_020b6c0(e,sub_020cc60(e));
        auto p=Unk_ProcessFromHandle(e->field_38);
        auto actual=npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;
        auto flags=npcAt<U32>(e,0x1fc);
        auto knowledge=npcAt<void*>(n,0xf40);
        auto pos=npcAt<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
        if (sub_021c6b0(knowledge,&pos)) result=1;
        else {
            auto d=predicted.m-actual.m;
            if (UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]>5 || (flags&0x4000)) result=1;
            auto smoke=sub_07c4000();
            if (smoke->sub_07c4260(sub_074a020(0).m_pos)) result=1;
        }
    }
    if (kind>result) result=kind;
    return result<skillValue ? skillValue : result;
}

// @func 0x000a34a0 sym=_Z11sub_00a34a0P9CharacterPvib
void sub_00a34a0(Character* n,void* attack,I32 index,bool effects)
{
    auto& slot=npcCall<NpcArmor105*>(n,0x8f0)[index];
    auto def=slot.def;
    auto props=npcAt<void*>(n,0xf28);
    if (!def || !props || !npcAt<U32>(def,0x18)) return;
    U32 effect=effects && npcAt<I32>(attack,0xa4)!=2 ? npcAt<U32>(def,0x3c) : 0;
    auto pos=npcAt<Unk_Vec4>(attack,0xc0);
    struct Piece { I32 slot; float distance; };
    ScopedTempAllocator temp("",0,"");
    auto pieces=new Piece[npcAt<U32>(def,0x18)];
    U32 count=0;
    for (U32 i=0;i<npcAt<U32>(def,0x18);++i) {
        auto id=propByName105(props,npcAt<U32*>(def,0x10)[i]);
        if (auto p=propAt105(props,id)) {
            auto d=pos.m-npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m;
            pieces[count++]={id,UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]};
        }
    }
    if (!count) return;
    qsort(pieces,count,sizeof(Piece),[](const void* a,const void* b) {
        return sub_00a3930((const float*)a,(const float*)b);
    });
    if (effect) {
        if (auto closest=propAt105(props,pieces[0].slot)) {
            MeshEffect105 params;
            params.owner=NpcOwner105((Process*)n).handle;
            params.effect=effect;
            sub_0a6dec0(&params.body,((NdLocatableObject*)n)->sub_07cdf20());
            auto loc=npcAt<BoundFrame>(closest,0xd0).GetLocatorWs();
            params.pos=loc.m_pos;
            params.rot=loc.m_rot;
            params.enabled=true;
            Unk_SpawnInfo_14ed1f0 info(0x3d0bd91d,npcAt<Process*>(&g_1769bb0,0xf8),nullptr,&params);
            sub_0a80bb0(&info,nullptr);
        }
    }
    if (U32(slot.hits)>U32(sub_003bc50(def)) || slot.type<=0) return;
    U32 keep=(U32)__builtin_ceilf(float(U32(slot.hits))/slot.type);
    if (count<=keep) return;
    for (U32 i=0;i<count-keep;++i) {
        auto p=propAt105(props,pieces[i].slot);
        if (!p) continue;
        auto info=propDef105(props,pieces[i].slot);
        if (!info) continue;
        switch (npcAt<I32>(info,0x28)) {
        case 5: sub_00a2e50(n,p,attack); break;
        case 7: sub_00a2cd0(n,p,attack,effect); break;
        }
    }
}

// @func 0x000b0540
void sub_00b0540(Character* n,U32 count,bool vary)
{
    float scaled=float(count)*npcAt<float>(npcConfig(n,0x303),0x2c);
    auto obj=npcCall<void*>(n,0x718);
    if (!obj) return;
    if (!g_156feaa) {
        alignas(32) U8 params[0xa0]={};
        npcAt<Unk_ProcessHandle>(params,0x20)=NpcOwner105((Process*)n).handle;
        npcAt<U32>(params,0x40)=npcAt<U32>(params,0x44)=(U32)(I64)scaled;
        npcAt<float>(params,0x4c)=npcAt<float>(params,0x54)=1;
        npcAt<U16>(params,0x58)=0x20;
        npcAt<Unk_Vec4>(params,0x70).m=_mm_setr_ps(0,0,0,1);
        if (vary) {
            auto loc=npcCall<Locator>(obj,0x728);
            float pitch=sub_0104ae0(-.35f,.35f);
            float yaw=sub_0104ae0(-.35f,.35f);
            auto rotation=[](float degrees,__m128 axis) {
                float angle=degrees*.0174532925f*.5f;
                auto v=axis*_mm_set1_ps(sub_1085fb0(angle,0,0));
                auto q=_mm_blend_ps(v,_mm_set1_ps(sub_1085fb0(angle,1,0)),8);
                return q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
            };
            auto x=rotation(pitch,_mm_setr_ps(1,0,0,0));
            auto y=rotation(yaw,_mm_setr_ps(0,1,0,0));
            auto local=rotate105(mulQuat105(x,y),_mm_setr_ps(0,0,1,0));
            npcAt<U16>(params,0x58)|=4;
            npcAt<Unk_Vec4>(params,0x10).m=rotate105(loc.m_rot.m,local);
        }
        npcCall<void>(obj,0x6d0,0,params);
    }
    npcAt<U32>(n,0x5b0)=npcNow(n);
    ++npcAt<U32>(n,0x5ac);
    if (!g_156feaa) npcAt<U8>(n,0xcd2)&=~0x40;
}


#include "unk/game-cover.h"
void sub_0092f50(Character*,I64,uintptr_t,uintptr_t);
void sub_021a520(void*,intptr_t,uintptr_t,uintptr_t);
struct Unk_BuddyParts;
void sub_01ac1b0(Unk_BuddyParts*,intptr_t,uintptr_t,uintptr_t);
void relocateSkills105(void*,intptr_t,uintptr_t,uintptr_t) asm("_ZN14Unk_SkillTable8RelocateElmm");
void relocateProps105(void*,intptr_t,uintptr_t,uintptr_t) asm("_ZN15Unk_PropControl11sub_07a8670Elmm");
extern void* g_147f568[];
U32 g_156fea0;
extern U8 g_172e520[];
void sub_0899400(Unk_ReachablePolysResults*);
void sub_0a7d510();
void clearProps105(void*) asm("_ZN15Unk_PropControl11sub_07a8c90Ev");
void sub_0a360b0(U8*,I32);
void destroyInteraction105(void*) asm("_ZN17NdInteractControlD1Ev");
void destroyCast105(void*) asm("_ZN12ICollCastJobD2Ev");
void destroyPack105(void*) asm("_ZN14Unk_ActionPackD2Ev");
void sub_0092d80(Character*);

// @func 0x000964c0
void sub_00964c0(Character* n)
{
    npcAt<void**>(n,0)=g_147f568+2;
    if (!(npcAt<U64>(n,0xcd0)&(1ull<<60))) {
        auto owner=NpcOwner105((Process*)n).handle;
        auto h=npcAt<Unk_ProcessHandle>(n,0xe90);
        auto target=NpcOwner105(Unk_ProcessFromHandle(h)).handle;
        Unk_BoxedValue result,args[4]={};
        sub_0a71ca0(&result,owner.m_pRec,owner.m_id,0xe7b3dfce,target.m_pRec,target.m_id,args,args+1,args+2,args+3);
        bool net=g_15dee08[0x32];
        Unk_BoxedValue id={npcAt<U32>(n,0xa8),0,3};
        Unk_BoxedValue dead={npcCall<bool>(n,0x6c0),0,1};
        Unk_BoxedValue category={npcAt<U32>(n,net ? 0x4380 : 0x3b8),0,net ? 2u : 3u};
        Unk_BoxedValue blank={};
        sub_0777390(&g_1642b90,0x80618d78,&id,&dead,&category,&blank);
    }
    if (auto results=npcAt<Unk_ReachablePolysResults*>(n,0x2b88)) sub_0899400(results);
    auto& array=npcAt<U8*>(n,0x2b70);
    if (array) {
        delete[] array;
        array=nullptr;
    }
    if (npcAt<U8>(&g_1769bb0,2)) sub_0a7d510();
    if (auto props=npcAt<void*>(n,0xf28)) clearProps105(props);
    --g_156fea0;
    if (npcAt<U8>(&g_1769bb0,2)) sub_0a7d510();
    auto& fx=npcAt<I32>(n,0x574);
    if (fx!=-1) {
        sub_0a360b0(g_172e520,fx);
        fx=-1;
    }
    auto& skills=npcAt<void*>(n,0xf10);
    if (skills) {
        npcCall<void>(skills,8);
        skills=nullptr;
    }
    for (I32 i=0xc30;i<=0xc48;i+=8) {
        if (auto path=npcAt<U8*>(n,i)) {
            sub_06db250((Unk_PostPathfinder*)(path+0x100));
            sub_0935fc0((Unk_CastJob*)(path+0x30));
        }
    }
    auto& result=npcAt<Unk_PathFindResults*>(n,0x3e50);
    if (result) {
        npcAt<U8>(n,0xcd8)&=~0x20;
        sub_0899850(result);
        result=nullptr;
    }
    auto finish=[&](I32 off) {
        if (auto path=npcAt<Unk_PathFindResults*>(n,off)) sub_0899850(path);
    };
    finish(0x2b90);
    finish(0x2ba0);
    finish(0x2b98);
    destroyInteraction105((U8*)n+0x4438);
    destroyInteraction105((U8*)n+0x43c0);
    npcAt<void*>(n,0x3e30)=npcAt<void*>(n,0x3e20)=npcAt<void*>(n,0x3e10)=nullptr;
    destroyCast105((U8*)n+0x3510);
    for (I32 i=0x2ff0;i>=0x2cf0;i-=0x180) destroyPack105((U8*)n+i);
    for (I32 i=0x2b30;i>=0x2a30;i-=0x40) npcAt<Unk_LookAimStorage>(n,i).~Unk_LookAimStorage();
    destroyCast105((U8*)n+0xd70);
    npcAt<Unk_LookAimStorage>(n,0xbd0).~Unk_LookAimStorage();
    npcAt<AiNpcGroup>(n,0xb38).~AiNpcGroup();
    sub_0092d80(n);
}

// @func 0x000bb520
void sub_00bb520(Character* n,I64 delta,uintptr_t lo,uintptr_t hi)
{
    npcCall<void>((U8*)n+0x4438,0x18,delta,lo,hi);
    npcCall<void>((U8*)n+0x43c0,0x18,delta,lo,hi);
    auto relocate=[&](I32 off) {
        auto& p=npcAt<void*>(n,off);
        if (p && uintptr_t(p)>=lo && uintptr_t(p)<hi) p=(U8*)p+delta;
    };
    for (I32 i=0xc30;i<=0xc48;i+=8) relocate(i);
    for (I32 i=0x2cf0;i<=0x2ff0;i+=0x180) {
        if (npcAt<I32>(n,i+12)!=-1)
            sub_0895f20(&g_167b580,(Unk_ActionPack*)((U8*)n+i),delta,lo,hi);
    }
    auto relocateObject=[&](I32 off,I32 method) {
        if (auto p=npcAt<void*>(n,off)) {
            npcCall<void>(p,method,delta,lo,hi);
            relocate(off);
        }
    };
    if (auto p=npcAt<BehaviorAllocator*>(n,0xef8)) {
        p->Relocate(delta,(const void*)lo,(const void*)hi);
        relocate(0xef8);
    }
    relocateObject(0xf00,0x18);
    if (auto p=npcAt<void*>(n,0xf10)) {
        relocateSkills105(p,delta,lo,hi);
        relocate(0xf10);
    }
    relocateObject(0xf60,0x18);
    relocateObject(0xf38,8);
    if (auto p=npcAt<void*>(n,0xf40)) {
        sub_021a520(p,delta,lo,hi);
        relocate(0xf40);
    }
    if (auto p=npcAt<Unk_BuddyParts*>(n,0xf78)) {
        sub_01ac1b0(p,delta,lo,hi);
        relocate(0xf78);
    }
    relocate(0xf88);
    relocate(0xf90);
    relocate(0xf80);
    relocate(0xf48);
    relocate(0xf50);
    relocate(0xf30);
    relocate(0xf58);
    if (auto p=npcAt<void*>(n,0xf28)) {
        relocateProps105(p,delta,lo,hi);
        relocate(0xf28);
    }
    relocate(0xf18);
    relocate(0xf20);
    relocate(0x10b0);
    relocate(0xec8);
    relocate(0xf68);
    npcAt<Unk_CoverApTracker>(n,0x3510).sub_043bf80(delta,lo,hi);
    relocate(0xcb0);
    sub_0092f50(n,delta,lo,hi);
}

// @func 0x000c3e00
void sub_00c3e00(Character* n)
{
    if (g_15761d0[0x288]) {
        Unk_Vec4 color(_mm_setzero_ps());
        if (npcAt<U8>(n,0x10e8)) npcAt<U8>(n,0x10e8)=0;
        else if (npcAt<U8>(n,0x43a8)) color.m=_mm_setr_ps(1,1,0,0);
        else return;
        sub_07deaa0((NdGameObject*)n,&color);
        return;
    }
    auto cfg=LookupPointer(0xd1c44138);
    if (!cfg) return;
    auto velocity=npcAt<Unk_Vec4>(n,0x230).m;
    auto nav=(Unk_NavCharacter*)n;
    if ((npcAt<U8>(GetCombatParams(n),0x17) || npcAt<U8>(GetCombatParams(n),0x16)) && sub_08682a0(nav)==2) {
        auto& stamp=npcAt<U32>(n,0xf08);
        if (sub_0869260(nav)) stamp=npcNow(n);
        if (I32(npcNow(n)-stamp)<1500) {
            Unk_Vec4 pos(npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m+_mm_setr_ps(0,.6f,0,.6f));
            bool seen=sub_0748160(0,&pos,.5f);
            auto now=npcNow(n);
            if (I32(now-stamp)<900 && seen) stamp=now-900;
        }
    }
    bool active=npcCall<bool>(n,0x420);
    if (active && !npcAt<U8>(GetCombatParams(n),0x16)) {
        float speed=UnkV_SafeSqrt(UnkV_Dot3(velocity,velocity))[0];
        if (speed>npcAt<float>(cfg,0x24) || npcAt<U8>(GetCombatParams(n),0x17)) npcCall<void>(n,0x2b8,0);
        else if (speed>npcAt<float>(cfg,0x40)) npcCall<void>(n,0x2b0,0);
    }
    U32 now=npcNow(n);
    auto age=[&](I32 off){ return I32(now-npcAt<U32>(n,off))/300.f; };
    I32 index=age(0x10dc)<npcAt<float>(cfg,0x1c) ? 0x28 : age(0x10d8)<npcAt<float>(cfg,0x20) ? 0x44 : 0x60;
    auto data=(const float*)((const U8*)cfg+index);
    float goal=active ? data[0] : 0.f;
    float rate=active ? 1.f/(data[1]+.001f) : 2.f;
    auto& current=npcAt<float>(n,0x10e0);
    if (goal<current) rate=-rate;
    current+=age(0x10d4)*rate;
    if ((rate>0 && current>goal) || (rate<0 && current<goal)) current=goal;
    auto clamp=[](float v){return v<0 ? 0.f : v>1 ? 1.f : v;};
    current=clamp(current);
    auto wave=[&](float freq) {
        float t=I32(U32(I32(freq))*now)%300/300.f;
        float x=(t-I32(t))*32;
        I32 i=I32(x);
        float f=x-i;
        return (1-f)*g_156fc6c[i]+f*g_156fc6c[i+1];
    };
    float level=clamp(current-data[2]*wave(data[3])-data[4]*wave(data[5])*npcAt<float>(n,0x10e4));
    Unk_Vec4 color(_mm_setr_ps(clamp(2*level-1),clamp(2*level),0,0));
    sub_07deaa0((NdGameObject*)n,&color);
    npcAt<U32>(n,0x10d4)=now;
    npcCall<void>(n,0x2a8,0.f);
}


#include "unk/common-audio.h"
void sub_0093000(Character*);
void sub_0093380(Character*);
void sub_00b3560(Character*);
void sub_01ac1f0(Unk_BuddyParts*,Character*);
extern U8 g_178c858[];
bool listenMode105(void*,U32) asm("_ZNK14Unk_ListenMode11sub_0a9d5e0Ej");
bool sub_04f4870(void*);
U8 sub_0062a70();
const void* sub_05e3330();
struct Unk_TaskGraph;
Unk_TaskGraph* sub_0834f10(void*);
bool sub_0833440(Unk_TaskGraph*,const char*);
void sub_06ff7a0(U32);
I32 sub_0649970();
void sub_009d310(void*,Character*);
AiThreatGroup* sub_021de90(void*);

// @func 0x0009c870 sym=_Z11sub_009c870P9Character
void sub_009c870(Character* n)
{
    if ((npcAt<U8>(n,0x494)&2) || npcAt<U8>(n,0x178)==sub_0062a70()) return;
    auto e=sub_009c740(n);
    if (e && (npcAt<U8>(e,0x1ff)&2)) {
        auto owner=npcCall<Unk_ProcessHandle>(n,0x800);
        if (!Unk_ProcessFromHandleNoMark(owner.m_pRec,owner.m_id) && !(npcAt<U64>(n,0xcd0)&(1ull<<53))) {
            auto snap=snapshot105(npcCall<Unk_ProcessHandle>(n,0x800),sub_05e3330);
            if (!snap || !(npcAt<U8>(snap,0xa0)&1)) {
                Unk_ScopedProcessWriteLock lock("",0,"");
                auto target=[&]{ return Unk_ProcessFromHandle(e->field_38); };
                if (target() && Unk_TypeRecordIsA(target()->field_38,g_15e19e0)) {
                    auto p=target();
                    if (!npcCall<bool>(npcAt<void*>(p,0x1178),0xc8)) {
                        if (sub_0833440(sub_0834f10(g_164a780),"hunter-city-hun-checkpoint-bookstore"))
                            sub_06ff7a0(0xda91dc26);
                        NpcAndNearestAlly selector(0,nullptr,false,0,0);
                        sub_00173a0(g_1565d90,0x56471e9d,&selector,nullptr,nullptr);
                        npcCall<void>(npcAt<void*>(p,0x1178),0xd0,1);
                    }
                }
            }
        }
    }
    if (!npcCall<bool>(g_156a488,0x50) && e && Unk_ProcessFromHandleNoMark(e->field_38.m_pRec,e->field_38.m_id) &&
        sub_0649970()==3 && I32(npcNow(n)-npcAt<U32>(n,0xfb0))>600) {
        auto snap=snapshot105(e->field_38,sub_00c6a30);
        auto group=npcAt<void*>(n,0xec0);
        if (snap && npcAt<U8>(snap,0x7cf) && group && I32(sub_01ded80(group,e->field_38).m_value)>2400) {
            auto dict=GetDictionary(g_1643645,0x80d1477e);
            auto value=dict ? sub_077c4c0(g_1643645,0x6a86a07b,dict) : nullptr;
            if (value && value->m_type && sub_0becf20(Unk_AsBoxed(value),false)) {
                ClosestToTargetWithVis selector(n,1,2);
                sub_00173a0(g_1565d90,0x5e8fc841,&selector,nullptr,nullptr);
            }
        }
    }
    auto state=(U8*)n+0xb00;
    sub_009ce80(state,NpcOwner105((Process*)n).handle);
    auto& timer=npcAt<float>(n,0xe80);
    if (sub_009d030(state,NpcOwner105((Process*)n).handle)) {
        timer-=GetProcessDeltaTime();
        if (timer<0) sub_009d310(state,n);
    } else timer=1;
}

// @func 0x000b1e60
U32 sub_00b1e60(Character* n,Unk_Vec4* positions,float* segments,U32 capacity)
{
    static const Unk_Vec4 reach(_mm_set1_ps(10));
    auto group=sub_021de90(npcAt<void*>(n,0xf40));
    U32 count=0;
    I32 size=group->sub_01ffbd0();
    for (I32 i=0;count<capacity && i<size;++i,size=group->sub_01ffbd0()) {
        auto e=group->GetThreat(i);
        if (!(npcAt<U8>(e,0x1fd)&1)) continue;
        auto pos=sub_020cc60(group->GetThreat(i)).m+_mm_setr_ps(0,1.4f,0,1.4f);
        if (segments) {
            auto zero=_mm_setzero_ps();
            auto delta=zero;
            auto p=Unk_ProcessFromHandle(e->field_38);
            if (p && Unk_TypeRecordIsA(p->field_38,g_156feb0) && npcAt<U32>(p,0x30)!=0x72294e11) {
                auto q=npcCall<Locator>(p,0x7f0).m_rot.m;
                auto facing=_mm_blend_ps(rotate105(q,_mm_setr_ps(0,0,1,0)),zero,2);
                delta=UnkV_NormalizeOr(facing,UnkV_Dot3(facing,facing),zero)*reach.m;
                auto target=sub_009c740((Character*)p);
                if (target && !(npcAt<U8>(target,0x1fd)&0x40)) {
                    auto point=sub_020b6c0(target,sub_020cc60(target));
                    auto d=_mm_blend_ps(point.m-npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m,zero,2);
                    if (UnkV_Dot3(d,delta)[0]>0) {
                        auto sq=UnkV_Dot3(d,d);
                        delta=UnkV_NormalizeOr(d,sq,zero)*_mm_min_ps(reach.m,UnkV_SafeSqrt(sq));
                    }
                }
            }
            auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
            auto end=pos+unrotate105(parent->m_rot.m,delta);
            for (I32 axis=0;axis<3;++axis) {
                segments[count*6+axis]=pos[axis];
                segments[count*6+3+axis]=end[axis];
            }
        }
        if (positions) positions[count].m=pos;
        ++count;
    }
    return count;
}

// @func 0x000b3000
void sub_00b3000(Character* n)
{
    sub_0093000(n);
    sub_009e260(n);   // inlined [V 0xb3018..0xb3055, same code as 0x9e260]
    npcCall<void>(n,0xbf0);
    sub_00b2370(n);
    sub_0093380(n);
    sub_00b3560(n);
    sub_00b4030(n);
    sub_00b4280(n);
    UpdateReachableFollowPolys(n);
    if (listenMode105(g_178c858,0)) npcCall<void>(n,0xc30);
    if (auto parts=npcAt<Unk_BuddyParts*>(n,0xf78)) sub_01ac1f0(parts,n);
    sub_00b4490(n,npcAt<float>(n,0x2b80));
    I32 duration=npcAt<I32>(n,0x1198);
    if ((npcAt<U8>(n,0x1290)&2) && duration>0 && I32(npcNow(n)-npcAt<U32>(n,0x1194))>=duration) {
        auto action=(Unk_SsAction*)((U8*)n+0x1298);
        Notify(action,0xb13f6d75);
        sub_076ec60(action);
        npcAt<U8>(n,0x1290)&=~0x12;
    }
    if (auto target=sub_009c740(n))
        if (I32(sub_020c9f0(target,npcAt<Unk_AiFrame>(target,0x78)).m_value)>1500) npcAt<U8>(n,0xcd5)&=~0x40;
    auto& countdown=npcAt<I32>(n,0x42bc);
    if (countdown) {
        auto& h=npcAt<U32>(n,0x42b8);
        auto pack=(Unk_ActionPack*)sub_0898540(&h);
        if (!--countdown && pack) {
            sub_0898520(&h,nullptr);
            npcAt<Behavior*>(n,0xf00)->DestroyChildBehavior((Unk_Npc*)n);
            sub_0869e60((Unk_NavCharacter*)n,pack,npcAt<U8>(n,0x42c0)!=0,npcAt<U8>(n,0x42c1)!=0);
        }
    }
    auto& slot=npcAt<U8*>(n,0xf88);
    auto hasRequest=[](void* p){return ((AiRequest*)((uintptr_t(p)+0x2f)&~uintptr_t(15)))->sub_0238000()!=0;};
    if (g_1645f10.sub_07ce520(npcAt<U8>(n,0x178),sub_0062b50(0))) {
        bool need=!hasRequest(slot);
        if (!need) {
            auto req=sub_02387d0(slot);
            need=req && !Unk_ProcessFromHandleUnchecked(req->field_40,req->field_48);
        }
        if (need) {
            Unk_02380e0 request(sub_04aac00(0),false,0,0);
            npcCall<void>(slot,0,&request);
        }
    }
    if (sub_04f4870(g_15eed78) && (npcAt<U8>(n,0x494)&2)) sub_00b4540(n);
    if (auto dm=npcAt<Dismemberment*>(n,0xf80)) dm->sub_01ac840();
    auto req=sub_02387d0(slot);
    if (req && (npcAt<U8>(req,0x50)&1)) {
        Unk_FollowSettings settings={};
        settings.field_24=3;
        npcAt<Unk_Vec4>(&settings,0x50).m=_mm_setzero_ps();
        if (sub_00de9f0(n,&settings)) {
            auto& frame=npcAt<BoundFrame>(n,0xd0);
            auto pos=npcAt<Unk_Vec4>(req,0x30).m;
            auto d=pos-frame.GetLocatorWs().m_pos.m;
            float range=npcAt<float>(settings.m_pDcSettings,0x28);
            if (d[0]*d[0]+d[2]*d[2]<range*range && __builtin_fabsf((pos-frame.GetLocatorWs().m_pos.m)[1])<2 &&
                hasRequest(slot) && !slot[0x94]) {
                slot[0x94]=1;
                if (slot[0xbc]&2) sub_076ec60((Unk_SsAction*)(slot+0x98));
            }
        }
    }
    sub_00a1b90(n);
    if (auto results=npcAt<Unk_ReachablePolysResults*>(n,0x2b88)) sub_0899400(results);
}


#include "unk/game-interactable.h"
void* sub_05d4d90(Process*,int);
bool sub_04f6120(void*,U32);
void IncrementKill(void*,Process*,Process*,U32,bool);
float sub_00b8c70(const NdGameObject*,Process*,const void*,const Unk_Vec4*,int);

// @func 0x000a6fd0
void OnKilledByPlayer(Character* n,const Unk_NetAttack* attack)
{
    auto getSource=[&]{ return Unk_ProcessFromHandle(attack->m_attackerRec,attack->m_attackerId); };
    RECON_ASSERT(attack && getSource() && npcAt<U32>(getSource(),0x30)==0xa5a63e9b,
        "pAttackInfo && pAttackInfo->m_hSourceGameObj.ToProcess() && pAttackInfo->m_hSourceGameObj.ToProcess()->IsType(StringId(0xa5a63e9bU))",
        NPC105_FILE,"OnKilledByPlayer",0x12ec);
    auto killer=getSource();
    if (!killer || (npcAt<U8>(spawn105(n,0x300),0x89)&4)) return;
    auto pos=npcAt<BoundFrame>(killer,0xd0).GetLocatorWs().m_pos;
    auto type=npcAt<U32>(n,0x1038);
    auto id=attack->m_sourceWeaponId;
    auto stat=[](U32 key){sub_04f4bd0(g_15eed78,1,key,0);};
    bool special=false,streak=false;
    if (attack->m_kind==0) {
        special=attack->field_9b4&1;
        pos=npcAt<BoundFrame>(attack,0x880).GetLocatorWs().m_pos;
    } else if (attack->m_kind==2) {
        pos=npcAt<Unk_Vec4>(attack,0x880);
        if (!id && npcAt<U32>(attack,0x87c)==0x5154ca0f) id=0xb2a7bceb;
    } else if (attack->m_kind==1) {
        U32 effect=npcAt<U32>(attack,0x87c);
        if (effect==0xdf050ee2) stat(0xf34b3447);
        else if (type==0x2a6f3b7d && (effect==0xbf1d0d72 || effect==0xf596f2e9 || effect==0x1af389f2))
            stat(0x5b6a868a);
        if (effect==0xf596f2e9 || effect==0xac2a02f3) stat(0xdb4536be);
        if (effect==0xbf1d0d72) {
            stat(0xd0cfeb42);
            streak=true;
        }
    }
    if (!streak) sub_04f6120(g_15eed78,0xd0cfeb42);
    if (g_15dee08[0x32]) return;
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto d=pos.m-frame.GetLocatorWs().m_pos.m;
    float distanceSq=d[0]*d[0]+d[2]*d[2];
    if (type==0x507aebad && distanceSq<25) stat(0xee624f2f);
    bool ranged=id==0x6c1ec28e || id==0x8229e42a;
    if (ranged && distanceSq>900) stat(0x4b150d5a);
    auto entity=sub_021cab0(npcAt<void*>(n,0xf40),NpcOwner105(killer).handle);
    if (!entity || sub_020d100(entity)) {
        if (ranged) stat(0x8ac49265);
        else if (id==0x226d348e) stat(0xb35b78af);
    }
    if (sub_0a7f180(killer,0x6954787b)) {
        auto ctrl=npcAt<void*>(killer,0x1178);
        if (ctrl && npcCall<void*>(ctrl,0x78)!=n) {
            stat(0x873b606b);
            stat(0x96d58a58);
        }
    }
    auto smoke=sub_07c4000();
    if (smoke->sub_07c4260(frame.GetLocatorWs().m_pos)) stat(0x244e0354);
    IncrementKill(g_15eed78,(Process*)n,killer,id,special);
}

// @func 0x000b0c10
bool sub_00b0c10(Character* n)
{
    npcConfig(n);
    auto ray=ray105(n,3);
    auto source=npcAt<Unk_Vec4>(ray,0).m;
    auto dest=npcAt<Unk_Vec4>(ray,0x10).m;
    auto d=source-dest;
    auto zero=_mm_setzero_ps();
    Unk_Vec4 start(dest+UnkV_NormalizeOr(d,UnkV_Dot3(d,d),zero)*_mm_set1_ps(5));
    Unk_Vec4 end(dest);
    Unk_AiProcessHandle targets[32];
    RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
    auto count=g_161f5c0->sub_06e1a30(npcAt<Unk_AiVec4>(&start,0),npcAt<Unk_AiVec4>(&end,0),
                                       targets,32,npcAt<U8>(n,0x178),1);
    U32 total=0;
    for (U32 i=0;i<count;++i) {
        Unk_ProcessHandle h={targets[i].m_pRec,targets[i].m_id};
        auto p=Unk_ProcessFromHandleUnchecked(h);
        if ((p ? h.m_id : 0)==npcAt<U32>(n,0x8c)) continue;
        auto snap=snapshot105(h,sub_00c6a30);
        if (!snap || npcAt<I32>(snap,0x6d0)==1 || (npcAt<U8>(snap,0x6d8)&4)) continue;
        auto pos=npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos;
        auto offset=_mm_blend_ps(dest-pos.m,zero,10);
        auto segment=_mm_blend_ps(dest-source,zero,10);
        total+=!(UnkV_Dot3(segment,segment)[0]<UnkV_Dot3(segment,offset)[0]);
    }
    return total!=0;
}

// @func 0x000b9750
float sub_00b9750(Character* n,Process* target,const void*,const void* skill,float* out)
{
    if (!npcAt<void*>(n,0xf50)) return 0;
    if (npcAt<I32>(n,0x1014)==27 && sub_009c740(n) && !sub_020d100(sub_009c740(n))) {
        auto e=sub_009c740(n);
        auto pos=sub_020cc60(e);
        auto h=npcAt<Unk_ProcessHandle>(e,0x10);
        auto owner=Unk_ProcessFromHandle(h);
        auto delta=pos.m-npcAt<BoundFrame>(owner,0xd0).GetLocatorWs().m_pos.m;
        auto sq=delta[0]*delta[0]+delta[2]*delta[2];
        if (UnkV_SafeSqrt(_mm_set1_ps(sq))[0]>2) return 0;
    }
    float scale=1;
    if (target) {
        if (Unk_TypeRecordIsA(target->field_38,&g_1645530)) {
            if (!sub_00af860(n)) return 0;
            if (auto ctrl=npcCall<Process*>(target,0x7f8)) {
                if (sub_05d4d90(ctrl,73)) return 0;
                auto h=npcAt<Unk_ProcessHandle>(npcCall<void*>(target,0x7f8),0x248);
                if (Unk_ProcessFromHandle(h)==target)
                    scale=npcAt<float>(npcAt<void*>(skill,0x38),0x38);
            }
        }
        auto player=sub_049c990(target);
        if (player && I32(npcNow(player)-npcAt<U32>(player,0x600))>2100 && npcCall<bool>(player,0x950)) {
            auto ctrl=npcAt<void*>(n,0xf18);
            if (ctrl && npcAt<U8>(ctrl,0x85e)) return 1;
        }
        auto pos=npcAt<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
        auto delta=pos.m-npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
        if (UnkV_SafeSqrt(UnkV_Dot3(delta,delta))[0]>npcAt<float>(skill,0x54)) return 0;
    }
    auto pos=npcCall<Unk_Vec4>(n,0x9a0);
    float base=sub_00b8c70((NdGameObject*)n,target,npcAt<void*>(skill,0x38),&pos,0);
    auto ctrl=npcAt<void*>(n,0xf60);
    float intensity=ctrl ? npcAt<float>(ctrl,0x28) : 1;
    float raw=(base>1 ? 1 : base)*npcAt<float>(skill,0x4c)+npcAt<float>(skill,0x50);
    float factor=1;
    bool ally=(npcAt<U8>(n,0x494)&2)!=0;
    if (sub_0072e80(&g_15198f8)>0) {
        if (auto settings=g_15198f8.sub_0072830()) {
            if (auto entries=npcAt<const void**>(settings,ally ? 0x50 : 0x58)) {
                auto profile=sub_0072e80(&g_15198f8)>0 ? entries[0] : nullptr;
                if (sub_0072e80(&g_15198f8)>=2 && entries[1]) profile=entries[1];
                if (profile) factor=npcAt<float>(profile,4);
            }
        }
    }
    auto clamp=[](float v){return !(v<=1) ? 1.f : v>=0 ? v : 0.f;};
    if (out) *out=intensity*clamp(raw);
    return clamp(factor*(intensity*raw*scale));
}


void sub_021b830(void*);
void appraise105(void*) asm("_ZN19Unk_TargetAppraiser11sub_0214da0Ev");
void updateAccuracy105(void*) asm("_ZN15Unk_NpcAccuracy6UpdateEv");
float accuracy105(void*,const Unk_Vec4*) asm("_ZN15Unk_NpcAccuracy11sub_01d21d0EPK8Unk_Vec4");
void sub_00b4de0(Character*);
#include "unk/camera.h"
void sub_0aa4930(const Unk_Vec4f*);
void sub_0869130(Unk_NavCharacter*);
bool sub_086b7d0(const Unk_NavCharacter*);

// @func 0x000b47d0
void sub_00b47d0(Character* n,bool update)
{
    if (npcAt<I16>(n,0x40)>=0) return;
    npcAt<Behavior*>(n,0xf00)->sub_010e200((Unk_Npc*)n);
    if (auto k=npcAt<void*>(n,0xf40)) sub_021b830(k);
    if (auto appraiser=npcAt<void*>(n,0xf48)) appraise105(appraiser);
    if (auto accuracy=npcAt<void*>(n,0xf50)) updateAccuracy105(accuracy);
    if (auto ctrl=npcAt<void*>(n,0xf60)) npcCall<void>(ctrl,0x10);
    sub_00b4de0(n);
    if (auto anim=sub_09f9630(sub_07dcc00((NdGameObject*)n))) npcAt<float>(anim,0x9c)=1;
    sub_00b59c0(n);
    sub_00b5bf0(n);
    sub_00b5e50(n);
    sub_05c2200((Process*)n);
    npcCall<bool>(n,0x6c0);
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto pos=frame.GetLocatorWs().m_pos;
    pos.m[3]=.5f;
    auto d=npcAt<Unk_Vec4>(g_172db10,0).m-pos.m;
    float range=npcAt<float>(g_181a770,0x730);
    if (range*range>UnkV_Dot3(d,d)[0]) sub_0aa4930((const Unk_Vec4f*)&pos);
    auto& flags=npcAt<U64>(n,0xcd0);
    if (flags&8) {
        auto state=sub_09fbd30(sub_09fad80(sub_07dcc00((NdGameObject*)n)));
        if (state && (state->sub_09e2b40()==g_156fb28 ? state->sub_09e2e50()>.9f : npcAt<float>(state,0x154)>=.9999f))
            flags&=~8ull;
        if (!(flags&8)) sub_0869130((Unk_NavCharacter*)n);
    }
    if (sub_086b7d0((Unk_NavCharacter*)n)) npcAt<U32>(npcConfig(n,0x303),0x58)=npcNow(n);
    auto config=npcConfig(n,0x303);
    if (!(flags&8)) {
        npcAt<U8>(config,0x28)&=~1;
        auto off=sub_00af860(n) ? 0x50 : 0x54;
        npcAt<U32>(config,off)=npcNow(n);
        auto e=sub_009c740(n);
        if (e && (npcAt<U8>(e,0x1fd)&1) && npcAt<I32>(e,0x28)>npcAt<I32>(config,0x30) &&
            Unk_ProcessFromHandle(e->field_38)) {
            npcAt<I32>(config,0x30)=npcAt<I32>(e,0x28);
            auto local=sub_020cc60(e);
            auto parent=frame.GetParentSpace();
            npcAt<Unk_Vec4>(config,0x40).m=rotate105(parent->m_rot.m,local.m)+parent->m_pos.m;
        }
        if (update) {
            auto controllers=npcAt<void*>(n,0x610);
            bool busy=npcCall<bool>(npcAt<void*>(npcAt<void*>(controllers,8),0x18),0x60);
            bool blocked=npcCall<bool>(npcCall<void*>(controllers,0x60),0x70);
            if (auto ctrl=npcAt<void*>(npcAt<void*>(controllers,8),0xa8)) npcCall<bool>(ctrl,0xd0);
            bool moving=sub_0870fc0((Process*)n);
            auto alt=sub_0276670(npcAt<void*>(n,0xf10),39);
            auto& current=npcAt<void*>(n,0xf58);
            bool notAlt=!current || current!=alt;
            auto main=sub_0276670(npcAt<void*>(n,0xf10),0);
            bool notMain=!main || (current && current!=main);
            bool enabled=!blocked && !busy && !(moving && notAlt && notMain) && !npcCall<bool>(n,0x6c0) && npcCall<bool>(n,0xe08);
            if (flags&0x1000) {
                if (!npcCall<bool>(g_156a488,0x50) || !main) {
                    if (current) sub_00ad810(n);
                    flags&=~0x1000ull;
                }
            }
            sub_00b45b0(n,enabled);
        }
    }
    npcAt<U8>(n,0xce0)=0;
    float step=GetProcessDeltaTime()/.1f;
    if (!(step>0)) step=0;
    auto& current=npcAt<float>(n,0x10a8);
    float delta=(flags&0x20000 ? 1.f : 0.f)-current;
    current+=delta>step ? step : delta<-step ? -step : delta;
    flags&=~0x20000ull;
    auto& results=npcAt<Unk_ReachablePolysResults*>(n,0x2b88);
    RECON_ASSERT(!results || !npcAt<void*>(results,0x6018),"!m_pFindFollowPolyResults || !m_pFindFollowPolyResults->m_pCounter",
                 NPC105_FILE,"Evaluation",0x22d3);
    results=nullptr;
}

// @func 0x000b9cc0
float sub_00b9cc0(Character* n,Process* target,const Unk_Vec4* point,const void* skill)
{
    if (!target) return 0;
    auto accuracy=npcAt<void*>(n,0xf50);
    if (!accuracy || !Unk_TypeRecordIsA(target->field_38,&g_1645530)) return 0;
    auto head=npcCall<Unk_Vec4>(n,0x9a0);
    float base=accuracy105(accuracy,point);
    auto velocity=npcAt<Unk_Vec4>(target,0x230).m;
    auto horizontal=_mm_blend_ps(velocity,_mm_setzero_ps(),10);
    auto& frame=npcAt<BoundFrame>(target,0xd0);
    auto facing=rotate105(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    auto movement=UnkV_NormalizeOr(horizontal,UnkV_Dot3(horizontal,horizontal),facing);
    auto delta=head.m-frame.GetLocatorWs().m_pos.m;
    auto sq=UnkV_Dot3(delta,delta);
    float distance=UnkV_SafeSqrt(sq)[0];
    auto direction=UnkV_NormalizeOr(delta,sq,movement);
    float dot=direction[0]*movement[0]+direction[2]*movement[2];
    float angle=__builtin_acosf(dot)*57.29578f;
    if (distance<3) return 0;
    auto cfg=npcAt<void*>(skill,0x38);
    if (npcCall<void*>(target,0x7f8) && distance<npcAt<float>(cfg,0x30)) {
        auto h=npcAt<Unk_ProcessHandle>(npcCall<void*>(target,0x7f8),0x248);
        if (Unk_ProcessFromHandle(h)==target) return npcAt<float>(cfg,0x34);
    }
    auto player=sub_049c990(target);
    if (player && !npcCall<bool>(g_156a488,0x50) && I32(npcNow(player)-npcAt<U32>(player,0x600))>2100 &&
        npcCall<bool>(player,0x950)) {
        auto ctrl=npcAt<void*>(n,0xf18);
        if (ctrl && npcAt<U8>(ctrl,0x85e)) return 0;
    }
    bool approaching=false;
    if (UnkV_SafeSqrt(UnkV_Dot3(velocity,velocity))[0]>1.5f) {
        if (dot<0) {
            if (angle<npcAt<float>(cfg,0x18)) base=npcAt<float>(cfg,0x20);
        } else if (distance<npcAt<float>(cfg,0x2c) && angle<npcAt<float>(cfg,0x24)) {
            base=npcAt<float>(cfg,0x28);
            approaching=true;
        }
    } else if (distance<npcAt<float>(cfg,0x2c)) base=npcAt<float>(cfg,0x28);
    auto age=npcCall<Unk_AiFrame>(target,0x7e8);
    if (!approaching && I32(age.m_value)<I32(npcAt<float>(skill,0x44)*300)) base=1;
    float wait=sub_0866810(npcAt<Unk_PointCurve*>(cfg,0),distance);
    if (auto settings=g_15198f8.sub_0072830()) wait*=npcAt<float>(settings,0x2c);
    float recent=1000;
    if (auto e=sub_009c740(n)) recent=I32(sub_020c9f0(e,sub_020b3c0(e,0)).m_value)/300.f;
    float elapsed=I32(npcCall<Unk_AiFrame>(n,0xdc8).m_value)/300.f;
    if (recent<elapsed) elapsed=recent;
    return !approaching && elapsed<wait ? 1.f : base;
}

// @func 0x000bd0e0
void sub_00bd0e0(Character* n,bool immediate)
{
    auto props=npcAt<void*>(n,0xf28);
    if (!props) return;
    auto pos=sub_07dcbe0((NdGameObject*)n);
    if (!(npcAt<U32>(n,0xcd0)&0x4000000)) {
        Unk_ScopedProcessWriteLock lock("",0,"");
        if (auto obj=npcCall<Process*>(n,0x718)) {
            float scale=1;
            if (auto id=npcAt<U32>(n,0x4380)) {
                if (auto tracker=sub_03f1850(g_15d5d40,id)) {
                    auto h=npcAt<Unk_ProcessHandle>(tracker,8);
                    auto p=Unk_ProcessFromHandle(h);
                    scale=p ? g_151dbf8.sub_038d490(0x599d1876,NpcOwner105(p).handle,1,nullptr)
                            : sub_0389290(tracker,0x599d1876,1,nullptr);
                }
            }
            propRemove105(props,obj);
            Unk_Vec4 a(_mm_setzero_ps()),b(_mm_setzero_ps());
            ((NdAttachableObject*)obj)->sub_07d6dc0(&a,&b,false,false,immediate ? 0.f : .1f);
            npcCall<void>(obj,0x6a8,I32(npcAt<I16>(spawn105(n,0x300),0x86)),scale);
            auto& flags=npcAt<U16>(obj,0x748);
            flags=(flags&~2)|((npcAt<U32>(n,0xcd0)>>21)&2);
            if (g_15dee08[0x32]) {
                if (sub_0418770(g_15dee08) && sub_03fcd30(g_15d5d40)) sub_041ea00((NdGameObject*)obj);
                else sub_0a7f5b0(obj);
            }
        }
    }
    U8 count=npcAt<U8>(spawn105(n,0x300),0x84);
    auto physics=npcAt<void*>(n,0x210);
    if (physics && npcAt<U32>(physics,0x10)) {
        if (auto body=npcAt<RigidBody*>(physics,0x48)) {
            sub_0909b20(body);
            pos=sub_090b170(body).m_pos;
        }
    }
    if (count && (!g_15dee08[0x32] || sub_0418770(g_15dee08))) {
        Unk_WeaponSpawnData data;
        data.m_78=0x0b8bd6d6;
        data.m_50=0x836d013e;
        data.m_62=1;
        auto owner=NpcOwner105((Process*)n).handle;
        data.m_40=(U64)owner.m_pRec;
        data.m_48=owner.m_id;
        data.m_7c=1;
        do {
            float x=sub_0c6f700()*2-1;
            float z=sub_0c6f700()*2-1;
            npcAt<Unk_Vec4>(&data,0).m=pos.m+_mm_setr_ps(x,.1f,z,.1f)*_mm_set1_ps(.1f);
            npcAt<Unk_Vec4>(&data,0x10).m=_mm_setr_ps(0,0,0,1);
            if (auto obj=sub_06be8f0(&data)) {
                Unk_BoxedValue result,args[4]={};
                sub_0a71ca0(&result,nullptr,0,0x37605a79,obj->m_pHandle,obj->field_8c,args,args+1,args+2,args+3);
                if (g_15dee08[0x32]) {
                    if (sub_03fcd30(g_15d5d40)) sub_041ea00((NdGameObject*)obj);
                    else sub_0a7f5b0(obj);
                }
            }
        } while (--count);
        npcAt<U8>(npcAt<void*>(n,0xec8),0x84)=0;
    }
    if (auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x40)) npcCall<void>(ctrl,0xa8,0,0,0);
}


U32 sub_00d2030(Unk_NpcManager*,Unk_ProcessHandle*);
Unk_TypeRecord* sub_07c27b0();
static const void* characterType105() { return sub_07c27b0(); }
void sub_07c0960(Character*, Unk_Vec4*, Unk_Vec4*, U64*, float*);
bool sub_0871d90(const Unk_NavCharacter*);
bool sub_0871e70(const Unk_NavCharacter*);
float sub_0871e80(const Unk_NavCharacter*);
void* jointModifier105(void*,int) asm("_ZN18Unk_JointModifiers11GetModifierEi");
bool sub_01be290(void*,U32);
Process* spawnProp105(void*,const void*) asm("_ZN15Unk_PropControl23SpawnPropFromDefinitionEPK11Unk_PropDef");
I32 giveProp105(void*,Process*,const void*) asm("_ZN15Unk_PropControl8GivePropEP7ProcessPK11Unk_PropDef");
I32 giveProp105(void*,Process*,U32) asm("_ZN15Unk_PropControl8GivePropEP7Processj");
// Both names are used by callers of the same entry in the shipped code.
void* GiveWeapon(Character*,U32,I32,bool*) __attribute__((alias("_Z11sub_00bfa40P9CharacterjiPb")));

// @func 0x000bbac0
void sub_00bbac0(Character* n)
{
    npcConfig(n,0x303);
    auto pos=npcAt<Unk_Vec4>(n,0x1100);
    auto e=sub_009c740(n);
    if (e && (npcAt<U8>(e,0x1fd)&1)) {
        auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
        auto target=[&] {
            auto aim=sub_02118a0(e,sub_020b6c0(e,sub_020cc60(e)));
            return local105(parent,aim);
        };
        pos=target();
        auto snap=snapshot105(e->field_38,characterType105);
        if (snap && (npcAt<U8>(snap,0x129)&8)) {
            auto aim=target();
            auto actual=local105(parent,npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos);
            float y=aim.m[1]-actual.m[1];
            pos.m[1]=actual.m[1]+(y>.75f ? y : .75f);
        }
    } else {
        auto player=sub_04aac60(0);
        if (player && g_1645f10.sub_07ce520(npcAt<U8>(n,0x178),npcAt<U8>(player,0x100))) {
            Unk_ProcessHandle members[8]={};
            U32 count=sub_00d2030(Unk_NpcManagerAccess().m_pMgr,members);
            float nearest=__FLT_MAX__;
            const void* selected=nullptr;
            for (U32 i=0;i<count;++i) {
                auto snap=snapshot105(members[i],sub_00c6a30);
                if (!snap || !g_1645f10.sub_07ce550(npcAt<U8>(snap,0x100),npcAt<U8>(player,0x100)) ||
                    (npcAt<U8>(snap,0x129)&2)) continue;
                auto origin=npcAt<BoundFrame>(player,0x60).GetLocatorWs().m_pos;
                auto d=npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos.m-origin.m;
                auto dist=UnkV_Dot3(d,d)[0];
                if (dist<nearest) {
                    nearest=dist;
                    selected=snap;
                }
            }
            if (selected) pos=local105(npcAt<BoundFrame>(n,0xd0).GetParentSpace(),npcAt<Unk_Vec4>(selected,0x760));
        }
    }
    npcAt<Unk_Vec4>(n,0x1100)=pos;
}

// @func 0x000be140
void sub_00be140(Unk_ProcessStateObj* state)
{
    sub_07e99a0((U8*)state);
    auto n=npcAt<Character*>(state,8);
    if (npcAt<void*>(g_156a488,0x33e0) && !npcAt<U8>(state,0x20) &&
        npcActivityType(npcAt<U32>(n,0x4384)) && !g_15dee08[0x32]) sub_00bdc70(state);
    npcCall<void>(n,0xaa8);
    if (IsRagdollPhysicalized(n) && !sub_07c0330(n)) {
        auto h=npcCall<Unk_ProcessHandle>(n,0x800);
        if (!Unk_ProcessFromHandleUnchecked(h)) {
            auto pos=npcAt<Unk_Vec4>(n,0x700);
            auto normal=npcCall<Unk_Vec4>(n,0x890);
            U64 surface=0;
            float speed=0;
            sub_07c0960(n,&pos,&normal,&surface,&speed);
            npcAt<Unk_Vec4>(n,0x700)=pos;
            npcAt<Unk_Vec4>(n,0x710)=normal;
            npcAt<U64>(n,0x6e0)=surface;
            npcAt<float>(n,0x720)=speed;
        }
    }
    npcAt<Unk_NpcInteractControl>(n,0x43c0).Unk_NpcInteractControl::vf_20((Process*)n);
    auto age=npcCall<Unk_AiFrame>(n,0xb0);
    struct FrameCounter {
        U32& value;
        ~FrameCounter() { ++value; }
    } counter={npcAt<U32>(state,0x1c)};
    if (!npcCall<bool>(n,0x798)) return;
    auto physics=npcAt<void*>(n,0x210);
    if (!physics || !npcAt<void**>(physics,0x78) || !npcAt<I32>(physics,0x2c) || !*npcAt<void**>(physics,0x78)) return;
    auto controllers=npcAt<void*>(n,0x610);
    auto motion=npcAt<void*>(npcAt<void*>(controllers,8),0x18);
    auto ctrl=npcCall<void*>(controllers,0x60);
    bool busy=npcCall<bool>(motion,0x60);
    auto nav=(Unk_NavCharacter*)n;
    if (sub_0871e70(nav) && !(I32(age.m_value)/300.f>=sub_0871e80(nav))) return;
    if (!IsRagdollPhysicalized(n)) {
        sub_07bfbe0(.2f,n,true,0);
        return;
    }
    if (busy) return;
    auto layer=sub_09fa9e0(sub_07dcc00((NdGameObject*)n),0x4f0cff90);
    if (!(layer && npcCall<float>(layer,8)>.001f) && !npcAt<U8>(state,0x18)) {
        auto anim=sub_09fa100(sub_07dcc00((NdGameObject*)n),0x7339d08c);
        auto body=*npcAt<void**>(npcAt<void*>(n,0x210),0x78);
        auto delta=npcAt<Unk_Vec4>(npcCall<void*>(body,0x28),0x100).m;
        Locator pose;
        sub_09ce590(anim,&pose);
        auto len=UnkV_SafeSqrt(UnkV_Dot3(delta,delta));
        if (len[0]>.001f) delta*=_mm_min_ps(_mm_set1_ps(GetProcessDeltaTime()*1.2f),len)*UnkV_RecipNR(len);
        delta[1]*=1.f-npcCall<float>(ctrl,0x90);
        delta[3]=delta[1];
        auto identity=_mm_setr_ps(0,0,0,1);
        sub_09ce4d0(anim,Locator(_mm_setzero_ps(),identity),Locator(delta,identity));
    }
    auto& flags=npcAt<U64>(n,0xcd0);
    if (sub_0871d90(nav) && (flags&0x100)) {
        flags&=~0x100ull;
        if (flags&0x80) {
            FactEntry entries[16];
            FactDictionary facts={entries,16,0};
            Unk_BoxedValue value={npcAt<U32>(n,0x4384),0,3};
            FactEntry entry(0x733d2dc2,value);
            sub_0007480(&facts,&entry);
            NpcAndNearestAlly selector(n,16,0,0);
            sub_00173a0(g_1565d90,0xbe04f4fb,&selector,&facts,nullptr);
        }
    }
    npcCall<void>(motion,0x38);
    if (sub_07c0330(n)) {
        auto draw=sub_07e0050((Process*)n);
        auto modifier=jointModifier105(npcCall<void*>(n,0x308),1);
        if (draw && (!modifier || npcCall<float>(modifier,0xa0)<=0)) {
            sub_0ad09c0(draw,0x200);
            sub_0ad0930(draw,0x48000);
        }
    } else {
        bool active=npcCall<bool>(ctrl,0x60);
        auto& count=npcAt<U32>(state,0x1c);
        if (npcAt<U8>(state,0x18) || (!active && count>=4)) npcCall<void>(n,0xd88,0.f);
    }
}

// @func 0x000bfa40 sym=_Z11sub_00bfa40P9CharacterjiPb
Process* sub_00bfa40(Character* n,U32 id,I32 count,bool* existing)
{
    *existing=false;
    auto previous=npcCall<Process*>(n,0x718);
    auto props=npcAt<Unk_1495080*>(n,0xf28);
    Process* added=nullptr;
    if (props) {
        auto current=npcCall<Process*>(n,0x718);
        auto removeCurrent=[&] {
            if (current) {
                propRemove105(props,current);
                sub_0a7f5b0(current);
            }
        };
        bool found=current && sub_06c0f30(current)==id;
        if (!found) {
            for (U32 i=0;i<npcAt<U32>(props,0x38);++i) {
                auto p=propAt105(props,i);
                if (!p || !Unk_TypeRecordIsA(p->field_38,&g_16103b0) || sub_06c0f30(p)!=id) continue;
                auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x40);
                npcCall<void>(ctrl,0xa8,0,0,0);
                sub_01be290(props,id);
                found=true;
                break;
            }
        }
        if (found) *existing=true;
        else if (!id) {
            removeCurrent();
            sub_00bf760(n,0,0);
        } else {
            U32 first=0,second=0;
            if (auto record=sub_00bf4e0(n,id,&first)) {
                auto secondary=sub_00bf620(n,id,&second);
                U32 old=npcCall<U32>(n,0xd40);
                sub_00bf760(n,first,secondary ? second : first);
                if (npcCall<void*>(n,0xd30)) {
                    removeCurrent();
                    sub_01bdff0(props,(void*)record,count,false);
                    added=npcCall<Process*>(n,0x718);
                } else sub_00bf760(n,old,secondary ? second : old);
            } else if (id==0x6cc50261) {
                if (propByName105(props,id)<0) {
                    auto map=(const Unk_DcMap*)LookupPointerOrDefault(0x6d97f76f,nullptr);
                    RECON_ASSERT(map,"pPropMap",NPC105_FILE,"GiveWeapon",0x3642);
                    auto def=(const void* const*)sub_0bc4820(map,id);
                    if (def && *def)
                        if (auto item=spawnProp105(props,*def)) giveProp105(props,item,*def);
                }
            } else {
                Unk_WeaponSpawnData data;
                data.m_78=id;
                auto owner=NpcOwner105((Process*)n).handle;
                data.m_40=(U64)owner.m_pRec;
                data.m_48=owner.m_id;
                data.m_5c=0x19d64d2a;
                data.m_58=0x61a48e01;
                data.m_7c=count;
                if (auto item=sub_06be8f0(&data)) {
                    if (sub_06c0f40(item)) sub_0a7f5b0(item);
                    else {
                        removeCurrent();
                        giveProp105(props,item,4u);
                        added=item;
                    }
                }
            }
            if (added) {
                if (count==-1) count=0;
                else {
                    count-=npcCall<I32>(added,0x6b8);
                    if (count<0) count=0;
                }
            }
        }
    }
    auto inventory=[&] { return npcAt<void*>(npcAt<void*>(npcAt<void*>(n,0x610),8),0xb0); };
    if ((count>0 || count==-1) && inventory())
        if (auto ammo=sub_06c3fc0(id)) npcCall<void>(inventory(),0x90,ammo,count);
    if (previous!=npcCall<Process*>(n,0x718)) {
        if (auto ctrl=npcCall<void*>(npcAt<void*>(n,0x610),0x40)) {
            npcCall<void>(ctrl,0xa8,npcCall<Process*>(n,0x718)!=nullptr,1,0);
            npcCall<void>(ctrl,0x150);
        }
    }
    if (auto item=sub_067b840(added)) npcAt<U32>(item,0x758)=npcAt<U32>(n,0xa8);
    return added;
}


U64 sub_0105020(NdGameObject*);
float sub_064fc70();
bool sub_021ef00(void*,Unk_ProcessHandle,Unk_AiFrame);
bool sub_04acea0(U32);
Unk_Vec4 sub_0c73ab0(const Unk_Vec4&,U32);

// @func 0x0009e7c0
void SetupCommonAttachPoints(Unk_Npc* n)
{
    auto obj=(Process*)n;
    auto sys=(Unk_AttachSystem*)sub_07e05f0(obj);
    RECON_ASSERT(sys->m_allocCount>=31,"pAttachSystem->GetAllocCount() >= GetNumCommonAttachPoints()",
                 NPC105_FILE,"SetupCommonAttachPoints",0x7db);
    auto add=[&](U32 id,U32 joint) {
        Unk_AttachPointSpec point(id,sub_07e00e0(obj,joint));
        sub_0a05200(sys,&point);
    };
    auto addOffset=[&](U32 id,U32 joint,const Locator& offset) {
        Unk_AttachPointSpec point(id,sub_07e00e0(obj,joint),offset);
        sub_0a05200(sys,&point);
    };
    Unk_AttachPointSpec root(0x19d64d2a,0);
    sub_0a05200(sys,&root);
    add(0x25e2f760,0x0d455a42);
    Locator offset(_mm_setr_ps(0,0,.07f,0),_mm_setr_ps(0,0,0,1));
    addOffset(0x9c4fb3b0,0x12249e7c,offset);
    addOffset(0xc41df4de,0x1f67b8a5,offset);
    add(0x4f62cd9d,0xb5afab6e);
    add(0x5994133b,0xabe8fb6b);
    auto joint=sub_07e00e0(obj,0xaf29e6dc);
    float s=sub_1085fb0(.91629786f,0,0);
    float c=sub_1085fb0(.91629786f,1,0);
    auto q=_mm_setr_ps(s,0,0,c);
    Locator rotated(_mm_setzero_ps(),q*UnkV_RsqrtNR(UnkV_Dot4(q,q)));
    Unk_AttachPointSpec point(0x8e1d5eef,joint,rotated);
    sub_0a05200(sys,&point);
    add(0x1ec37151,0x5c11c590);
    add(0x879756d8,0x756e4e81);
    add(0x3411880a,0x43cd3726);
    add(0xf23d57ff,0x56f87b24);
    add(0xc7ccd918,0x64819adf);
    add(0xf336091c,0x57f325c7);
    add(0xc6c787fb,0x658ac43c);
    add(0x7141cb0e,0x0d9c305d);
    add(0xc2c715dc,0x6051b77f);
    add(0xce0d66d3,0x9ac23022);
    add(0xbed82340,0xaf33bec5);
    add(0x56b68bd7,0xf273a70c);
    add(0x63470530,0xc00a46f7);
    add(0x61a48e01,0x05fc3888);
    add(0xe446a2ce,0xa7479ec2);
    add(0xb1cfbb99,0x12249e7c);
    add(0x9d7786d1,0x12249e7c);
    add(0xcc286738,0x1f67b8a5);
    add(0x00ad047a,0xaf29e6dc);
    add(0x5bd59e0a,0xa26ac005);
    addOffset(0xf1a6ec92,0x12249e7c,npcCall<Locator>(n,0xe38));
    auto angled=[&](U32 id,U32 joint,__m128 pos,float roll) {
        I32 index=sub_07e00e0(obj,joint);
        auto rot=sub_0c73ab0(Unk_Vec4(_mm_setr_ps(1.57079633f,0,roll,0)),0);
        Unk_AttachPointSpec spec(id,index,Locator(pos,rot.m));
        sub_0a05200(sys,&spec);
    };
    angled(0x3423a12c,0x12249e7c,_mm_setr_ps(0,-.1f,-.01f,-.1f),0);
    angled(0x7cfd1127,0x1f67b8a5,_mm_setr_ps(.05f,0,.03f,0),1.57079633f);
    angled(0x0c2854b4,0x1f67b8a5,_mm_setr_ps(-.05f,0,.03f,0),-1.57079633f);
}

// @func 0x000ac2c0
void sub_00ac2c0(Character* n,U32 kind)
{
    if (npcCall<bool>(n,0x6c0)) return;
    auto player=GetPlayer(0);
    auto params=sub_0105020((NdGameObject*)player);
    if (kind==11 || kind==12) {
        if (sub_064fc70()<=0) return;
        bool ally=g_1645f10.sub_07ce520(npcAt<U8>(n,0x178),npcAt<U8>(player,0x178));
        if (!player) return;
        auto flags=npcAt<U16>(player,0x13a4);
        auto knowledge=npcAt<void*>(n,0xf40);
        if (ally && knowledge) {
            Unk_AiFrame limit;
            limit.m_value=3000;
            if (!sub_021ef00(knowledge,NpcOwner105((Process*)player).handle,limit)) return;
        }
        if (ally ? (!(flags>>8) || kind!=11) : (flags>>8)==(kind==11)) return;
        auto speaker=npcCall<void*>(n,0x370);
        if (npcCall<U32>(speaker,0x90)-12<3 && ally) npcCall<void>(speaker,0xc8);
        U32 id=ally ? 0x79ae53e6 : U8(flags) ? 0x4aa0c2db : 0;
        bool start=sub_0833440(sub_0834f10(g_164a780),"gompa-tunnel-gompa-tunnel-guardian-fight-start");
        bool mid=sub_0833440(sub_0834f10(g_164a780),"ice-cave-ice-cave-2-guardian-fight-mid");
        if (ally) params|=(U64(start)<<32)|(U64(!mid)<<33);
        if (id) RequestVox(n,id,(const void*)params);
        return;
    }
    if (sub_04acea0(0) || !(npcAt<U8>(n,0x494)&2) || sub_0869260((Unk_NavCharacter*)n)) return;
    auto h=npcCall<Unk_ProcessHandle>(n,0x830);
    if (Unk_ProcessFromHandleUnchecked(h)) return;
    if (auto buddy=npcAt<void*>(n,0xf78)) {
        if (auto aim=npcAt<Unk_BuddyLookAim*>(buddy,8)) {
            Unk_AiFrame time;
            time.m_value=300;
            aim->sub_01d3510(n,time,2);
        }
    }
    auto skill=npcAt<void*>(n,0xf58);
    if (!(npcAt<U16>(n,0xcd8)&0x200) && (!skill || npcAt<U32>(skill,0x78)!=0xde65c4dd)) {
        FactEntry entries[16];
        FactDictionary dict={entries,16,0};
        FactEntry a(0xb01c028e,Unk_BoxedValue{npcAt<U32>(n,0xa8),0,3});
        sub_0007480(&dict,&a);
        FactEntry b(0x794b37d3,Unk_BoxedValue{npcAt<U32>(player,0xa8),0,3});
        sub_0007480(&dict,&b);
        static const struct { U32 id; const char* text; } lines[]={
            {0x1b8dfec1,"buddy-sees-player-shot-at"},
            {0x92b89016,"buddy-sees-player-hit-by-bullet"},
            {0xa660a346,"buddy-sees-player-hit-by-explosion"},
            {0x2ac2f614,"buddy-sees-player-hit-by-melee"},
            {0,nullptr},
            {0xd5b6d82a,"buddy-remark-player-brutal-kill"},
            {0x60ed7405,"buddy-remark-player-head-shot"},
            {0x9471cbc1,"buddy-remark-player-stealth-kill"}
        };
        if (kind<8 && lines[kind].id) {
            sub_0016fc0(g_1565d90,lines[kind].id,&dict,&g_16207d0,(void*)nullptr);
            U32 duration=300;
            Unk_Vec4 color(_mm_set1_ps(1));
            sub_0037890(n,lines[kind].text,&duration,&color);
        }
    }
    if (kind==5) {
        Unk_BoxedValue actor={npcAt<U32>(n,0xa8),0,3},empty={};
        sub_0777390(&g_1642b90,0x4cd21516,&actor,&empty,&empty,&empty);
    }
}

extern Unk_ProcessHandle g_164a9c8;
I32 sub_0072e80(const Unk_15198f8*);
void sub_0037250(Character*,Unk_NetAttack*,bool,bool);
bool sub_024b3c0(Unk_Npc*);
bool sub_0871e40(const Unk_NavCharacter*);
void sub_0871f40(Unk_NavCharacter*);
void sub_0237d80(Character*,I32,U32,void*);
bool sub_0236290(Character*,Unk_NetAttack*,Unk_ArmorDamageList*);
struct Unk_CoverActionPack;
void sub_08a7240(Unk_CoverActionPack*,float);

// @func 0x000a1e40
void sub_00a1e40(Character* n,Unk_NetAttack* attack,Unk_ArmorDamageList* list)
{
    if (npcCall<bool>(n,0x6c0) && attack->m_kind!=1) return;
    auto& h=npcAt<Unk_ProcessHandle>(attack,8);
    bool reset=(attack->field_878&0x20) && !npcCall<bool>(n,0xe18,h);
    auto config=npcConfig(n,0x303);
    auto& health=npcAt<void*>(n,0x3e8);
    I32 mode=npcCall<I32>(health,0x128,attack->m_kind==2);
    auto source=Unk_ProcessFromHandle(h);
    U8 faction=sub_00a1db0(attack);
    bool friendly=g_1645f10.sub_07ce520(faction,npcAt<U8>(n,0x178));
    npcAt<U32>(n,0xfac)=npcNow(n);
    bool suppressed=false;
    if (!attack->m_kind) {
        U16 flags=npcAt<U16>(attack,0x9b4);
        if (flags&0x40) {
            suppressed=true;
            if ((npcAt<U8>(n,0x494)&2) && g_1645f10.sub_07ce520(sub_0062b50(0),npcAt<U8>(n,0x178)) &&
                source && g_1645f10.sub_07ce520(npcAt<U8>(source,0x178),npcAt<U8>(n,0x178)) &&
                npcCall<bool>(n,0xa40) && mode!=2) {
                auto pos=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
                auto delta=npcAt<Unk_Vec4>(attack,0xd0);
                Unk_Vec4 from,to;
                from.m=pos.m-delta.m;
                to.m=pos.m+delta.m;
                npcCall<void>(n,0xa48,&from,&to);
            } else if (!(flags&0x20) && !sub_06a1fb0(source))
                npcCall<void>(n,0xca0,NpcOwner105(source).handle);
        } else if (npcAt<U32>(attack,0x8e0)==4) {
            if (!(flags&0x20)) npcCall<void>(n,0xca8,NpcOwner105(source).handle);
        } else npcCall<void>(n,0xc98,&npcAt<Unk_Vec4>(attack,0xc0),NpcOwner105(source).handle,true);
    }
    auto& flags=npcAt<U32>(n,0xcd0);
    if (!friendly) {
        if (attack->m_kind!=1 && attack->m_damage) {
            auto knowledge=npcAt<void*>(n,0xf40);
            npcAt<U32>(knowledge,0xe4)=npcNow(n);
            npcAt<Unk_ProcessHandle>(knowledge,0x100)=h;
            npcAt<U8>(knowledge,0xe0)=faction;
        }
        if (npcAt<U8>(n,0x578)&1) {
            auto pack=npcCall<Unk_CoverActionPack*>(n,0x850);
            if (pack && npcAt<U32>(pack,8)==0xac710200) sub_08a7240(pack,npcAt<float>(config,0x78));
        }
    }
    if (!friendly || !(flags&16)) {
        U32 damage=list->field_00;
        sub_003b7d0((NetCharacter*)n,attack,list);
        if (damage && (flags&0x10000)) {
            U32 cap=npcCall<U32>(health,0xb0)-1;
            if (damage>=cap) damage=cap;
        }
        if (mode!=2 && !(npcAt<U8>(n,0x494)&2) && !suppressed && !g_172e520[3]) {
            if (!damage && npcAt<U8>(list,0xc)) sub_0037250((Character*)n,attack,true,false);
            else sub_00367a0((NetCharacter*)n,attack);
        }
        if (damage) npcCall<void>(n,0xa98,damage,attack->m_kind==2);
        if (npcCall<bool>(n,0x6c0) && npcAt<U32>(attack,0xa0)==0xd5078efe) npcCall<bool>(n,0xe18,h);
    }
    if (reset && !npcCall<bool>(n,0x6c0)) npcCall<void>(health,0x30);
    auto state=[&](){return npcCall<void*>(npcAt<void*>(n,0x610),0x60);};
    if (npcCall<bool>(n,0x6c0) && sub_024b3c0((Unk_Npc*)n)) {
        npcAt<U8>(n,0x480)|=1;
        npcCall<void>(health,0x50,true);
        npcCall<void>(state(),0x148);
        return;
    }
    auto kind=attack->m_kind;
    if (npcCall<bool>(n,0x6c0) && kind==2 && sub_0871e40((Unk_NavCharacter*)n))
        sub_0871f40((Unk_NavCharacter*)n);
    U32 id=npcAt<U32>(spawn105(n,0x300),0x58);
    if (npcCall<bool>(n,0x6c0) && id) {
        if (id!=0xa931e561) sub_0237d80(n,I32((U64)attack),id,nullptr);
        return;
    }
    auto time=npcCall<Unk_ProcessFrames>(state(),0x118);
    I32 ticks=npcNow(n)-npcAt<U32>(&time,0);
    float delay=npcAt<float>(npcInfo(n),0x8c);
    bool blocked=(attack->m_kind==1 && !(npcAt<U8>(attack,0x889)&16)) ||
                 (friendly && kind!=2 && (flags&16));
    if (!(attack->field_878&4)) return;
    if (!(flags&32) && !npcCall<bool>(n,0x6c0)) blocked=true;
    if (mode==2 || blocked || (!(float(ticks)/300.f>delay) && !npcAt<U8>(list,0xc))) return;
    bool responded=sub_0236290(n,attack,list);
    auto component=npcAt<void*>(n,0xf60);
    if (component && npcCall<bool>(component,0x48) && responded) npcCall<void>(component,0x60);
}

// @func 0x000afd20
U32 sub_00afd20(Character* n,Process* target,bool adjust,bool* limited)
{
    if (limited) *limited=false;
    auto params=npcCall<void*>(n,0xd30);
    if (!params) return 0;
    auto settings=g_15198f8.sub_0072830();
    auto scaled=[&](float amount) {
        if (!target || !npcAt<void*>(npcAt<void*>(params,0x38),0x40)) return amount;
        auto d=npcAt<BoundFrame>(target,0xd0).GetLocatorWs().m_pos.m -
               npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
        auto curve=npcAt<Unk_PointCurve*>(npcAt<void*>(params,0x38),0x40);
        return amount*sub_0866810(curve,UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]);
    };
    if (npcAt<U8>(n,0x494)&2) {
        float scale=settings ? npcAt<float>(settings,0x40) : 1.f;
        auto source=Unk_ProcessFromHandle(g_164a9c8);
        auto info=source ? npcAt<void*>(source,0xc8) : nullptr;
        if (info && (npcAt<U8>(info,0x8c)&4) && sub_0072e80(&g_15198f8)>1)
            scale*=npcAt<float>(params,0x20);
        U32 amount=npcAt<U32>(params,0x18);
        if (!amount || !settings[0x44]) amount=npcAt<U32>(params,0x10);
        return U32(scaled(amount*scale));
    }
    auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
    Unk_Vec4 aim={};
    if (target) {
        auto knowledge=npcAt<void*>(n,0xf40);
        auto h=NpcOwner105(target).handle;
        auto entity=knowledge ? sub_021cab0(knowledge,h) : nullptr;
        if (entity) {
            aim=sub_02118e0(entity,sub_020b6c0(entity,sub_020cc60(entity)));
            if ((npcAt<U8>(n,0x494)&2) && Unk_ProcessFromHandle(h)) {
                auto pos=sub_00ae5c0(h,0);
                auto d=aim.m-pos.m;
                if (UnkV_Dot3(d,d)[0]<16.f) aim=pos;
            }
        } else aim=npcAt<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
    }
    auto local=local105(parent,aim);
    float chance=target ? 1.f-npcCall<float>(n,0xc80,target,&local,params,false) : 1.f;
    U32 amount=chance>sub_0104b10() ? U32(scaled(npcAt<U32>(params,0x10))) : 0;
    if (amount<=npcAt<U32>(params,0x14)) {
        if (auto player=sub_049c990(target)) {
            auto extra=npcAt<void*>(n,0xf18);
            if (limited && (I32(npcNow(player)-npcAt<U32>(player,0x600))<2100 ||
                !npcCall<bool>(player,0x950) || !extra || !npcAt<U8>(extra,0x85e))) *limited=true;
        }
        amount=npcAt<U32>(params,0x14);
    }
    if (settings) amount=U32(amount*npcAt<float>(settings,npcAt<U32>(params,4)==4 ? 0x34 : 0x30));
    float scale=1.f;
    if (!g_15dee08[0x32] && g_1645f10.sub_07ce520(npcAt<U8>(n,0x178),sub_0062b50(0)) &&
        !g_15761d0[0x16c] && npcAt<U8>(params,0x5c)) {
        Unk_ProcessFrames time;
        npcAt<U32>(&time,0)=4500;
        if (!g_15e1f70[0].sub_04b9380(time)) scale=.01f;
    }
    amount=U32(amount*npcAt<float>(npcConfig(n,0x303),0x2c)*scale);
    if (!target || npcAt<U32>(target,0x30)!=0xa5a63e9b || !adjust || npcAt<U32>(params,0x28)!=1)
        return amount;
    float adjusted=amount*(Unk_TypeRecordIsA(target->field_38,&g_1645530) ? npcCall<float>(target,0x6e8) : 1.f);
    if (!g_15198f8.sub_00727f0() && adjusted>0 && adjusted<1.f) adjusted=1.f;
    return U32(adjusted);
}

void gatherFlank105(void*) asm("_ZN10FlankSkill11sub_024c360Ev");
void npcTuningCtor105(void*) asm("_ZN17Unk_NpcAnimTuningC2Ev");
void npcProbeCtor105(void*) asm("_ZN17Unk_NpcThrowProbeC2Ev");
void npcZoneCtor105(void*) asm("_ZN8Unk_ZoneC2Ev");
struct Unk_FrameDivider;
struct Unk_TickStamp;
void sub_01d4a60(Unk_FrameDivider*);
void sub_05d2090(Unk_TickStamp*);
void sub_01c85c0(Unk_AiBlendRef*);
void sub_06da000(void*);
extern U8 g_147f528[],g_14a2390[],g_14a25c0[];
U32 g_156fea4;
void sub_0092d10(Character*);
void interactCtor105(void*) asm("_ZN17NdInteractControlC2Ev");

// @func 0x00095c20
void sub_0095c20(Character* n)
{
    sub_0092d10(n);
    auto data=(U8*)n;
    auto clear=[&](I32 off,U32 len) { __builtin_memset(data+off,0,len); };
    auto clearHandle=[&](I32 off) { clear(off,12); };
    npcAt<void**>(n,0)=g_147f568+2;
    npcAt<void*>(n,0xb00)=g_14803e8+16;
    clear(0xb20,8);
    npcAt<U32>(n,0xb28)=0xc0000000;
    new (data+0xb38) AiNpcGroup;
    clear(0xbc0,2);
    new (data+0xbd0) Unk_LookAimStorage;
    clear(0xc10,4);
    npcTuningCtor105(data+0xc50);
    clear(0xcb0,24);
    clear(0xc90,20);
    data[0xcd9]&=0xbf;
    clear(0xce4,4);
    npcProbeCtor105(data+0xcf0);
    clear(0xe70,4);
    npcAt<I32>(n,0xe7c)=-1;
    clearHandle(0xe90);
    clear(0xea0,20);
    clear(0xec8,8);
    clear(0xf08,4);
    clear(0x1000,8);
    clear(0xf10,32);
    clear(0xf38,16);
    clear(0xf50,0x50);
    clear(0xfa4,0x1c);
    sub_01c85c0((Unk_AiBlendRef*)(data+0x1020));
    clearHandle(0x1030);
    clear(0x1040,8);
    for (I32 i=0x1070;i<=0x1090;i+=16) clearHandle(i);
    clear(0x10a8,4);
    clear(0x10b8,0x28);
    clear(0x10f0,32);
    new (data+0x1120) BoundFrame;
    clearHandle(0x1180);
    clear(0x1190,16);
    npcAt<float>(n,0x11a0)=5.f;
    clear(0x11a4,16);
    clear(0x11bc,8);
    npcAt<void*>(n,0x11c8)=g_147f528+16;
    for (I32 i=0x11d0;i<=0x11f0;i+=16) clearHandle(i);
    data[0x11fc]&=0xa0;
    clear(0x1200,4);
    clearHandle(0x1208);
    new (data+0x1220) BoundFrame;
    clear(0x1280,8);
    data[0x1290]&=0xe0;
    sub_076e9c0((Unk_SsAction*)(data+0x1298));
    sub_01d4a60((Unk_FrameDivider*)(data+0x12c0));
    clear(0x12cc,4);
    clear(0x12d8,4);
    npcAt<U32>(n,0x12e4)=64;
    clear(0x12f8,24);
    npcAt<I32>(n,0x1310)=-1;
    clear(0x1314,36);
    npcAt<I32>(n,0x1338)=-1;
    clear(0x133c,4);
    for (I32 i=0;i<20;++i) sub_06da000(data+0x1340+i*0x120);
    clear(0x29c0,0x58);
    for (I32 i=0;i<5;++i) new (data+0x2a30+0x40*i) Unk_LookAimStorage;
    clear(0x2b70,16);
    data[0x2bb0]&=0xe0;
    clearHandle(0x2c30);
    data[0x2c50]&=0xe0;
    clearHandle(0x2cd0);
    for (I32 i=0;i<3;++i) {
        alignas(16) U8 storage[sizeof(BoundFrame)];
        auto frame=(BoundFrame*)storage;
        sub_0a7b8e0(frame);
        Unk_CoverApInfo info={};
        new (data+0x2cf0+0x180*i) Unk_CoverActionPack(*frame,nullptr,info,~0u);
    }
    for (I32 i=0x3190;i<0x3510;i+=0x70) {
        clear(i,4);
        clearHandle(i+0x50);
    }
    new (data+0x3510) Unk_CoverApTracker;
    clear(0x3e60,4);
    clear(0x4288,36);
    clear(0x42b0,8);
    npcAt<I32>(n,0x42b8)=-1;
    npcZoneCtor105(data+0x42d0);
    clearHandle(0x4368);
    clear(0x4388,8);
    clear(0x4394,16);
    interactCtor105(data+0x43c0);
    npcAt<void*>(n,0x43c0)=g_14a2390+16;
    interactCtor105(data+0x4438);
    npcAt<void*>(n,0x4438)=g_14a25c0+16;
    sub_05d2090((Unk_TickStamp*)(data+0x44a0));
    sub_05d2090((Unk_TickStamp*)(data+0x44a8));
    data[0x494]|=1;
    clear(0xcd0,16);
    npcAt<U32>(n,0xce4)=0xc0000000;
    npcAt<U64>(n,0xcd0)=0x400030;
    ++g_156fea0;
    for (I32 i=0;i<3;++i)
        sub_0895ff0(&g_167b580,(Unk_ActionPack*)(data+0x2cf0+0x180*i));
    if (I32(g_156fea0)>I32(g_156fea4)) g_156fea4=g_156fea0;
    clear(0xc30,32);
    for (I32 i=0x1010;i<=0x1018;i+=4) npcAt<I32>(n,i)=41;
    npcAt<I32>(n,0x574)=-1;
}

// @func 0x0009fc30
void sub_009fc30(Character* n)
{
    auto& path=npcAt<Unk_PathFindResults*>(n,0x2b90);
    auto& other=npcAt<Unk_PathFindResults*>(n,0x2b98);
    auto& route=npcAt<Unk_PathFindResults*>(n,0x2ba0);
    if (path) sub_0899850(path);
    if (route) sub_0899850(route);
    if (other) sub_0899850(other);
    auto& flags=npcAt<U8>(n,0x2bb0);
    Unk_FollowSettings settings={};
    settings.field_24=3;
    if ((npcAt<U8>(n,0xcd8)&0x80) && !(flags&4) && sub_00de9f0(n,&settings)) {
        auto params=settings.m_pDcSettings;
        if (path) {
            npcAt<U32>(n,0x4278)=npcAt<U32>(path,0x460);
            if (path->field_421) {
                auto pos=((Unk_PathWaypoints*)path)->sub_0897b70(npcAt<float>(params,0x2c));
                npcAt<U8>(n,0xcd7)|=1;
                npcAt<Unk_Vec4>(n,0x3170)=pos;
            }
        }
        auto snap=snapshot105(settings.m_hLeader,objectType105);
        auto leader=npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos;
        if (route) {
            auto parent=npcAt<BoundFrame>(n,0xd0).GetParentSpace();
            auto local=local105(parent,leader);
            npcAt<U32>(n,0x427c)=npcAt<U32>(route,0x460);
            auto horizontal=[](__m128 delta) {
                auto sq=delta*delta;
                return UnkV_SafeSqrt(_mm_set1_ps(sq[0]+sq[2]))[0];
            };
            auto& first=npcAt<float>(n,0x2c40);
            auto& second=npcAt<float>(n,0x2c44);
            if (!route->field_421) {
                flags|=4;
                auto origin=npcAt<Unk_Vec4>(n,0x110).m;
                first=horizontal(npcAt<Unk_Vec4>(n,0x2bc0).m-origin);
                second=horizontal(local.m-origin);
                flags=(flags&0xe7)|8;
            } else {
                float length=((Unk_PathWaypoints*)route)->sub_08975f0();
                float remaining;
                if (other) {
                    npcAt<U32>(n,0x4280)=npcAt<U32>(other,0x460);
                    remaining=other->field_421 ? ((Unk_PathWaypoints*)other)->sub_08975f0()
                        : horizontal(local.m-npcAt<Unk_Vec4>(n,0x110).m);
                } else {
                    length-=npcAt<float>(params,0x1c);
                    remaining=length;
                }
                if (sub_0898540(&route->field_410)) {
                    float threshold=1.f+npcAt<float>(params,4);
                    if (length<threshold) length=threshold;
                    remaining=1000.f;
                }
                auto group=sub_021de90(npcAt<void*>(n,0xf40));
                float closest=__FLT_MAX__, spread=__FLT_MAX__;
                for (I32 i=0;i<group->sub_01ffbd0();++i) {
                    auto e=group->GetThreat(i);
                    if (!e || (npcAt<U32>(e,0x1fc)&0x4100)!=0x100) continue;
                    auto pos=sub_020b6c0(e,sub_020cc60(e));
                    float dist;
                    ((Unk_PathWaypoints*)route)->sub_0897ef0(pos,&dist,nullptr);
                    auto actual=sub_020cc60(e);
                    auto h=npcAt<Unk_ProcessHandle>(e,0x10);
                    auto p=Unk_ProcessFromHandle(h);
                    if (dist<closest) closest=dist;
                    auto offset=horizontal(actual.m-npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m);
                    if (spread>offset) spread=offset;
                }
                flags|=4;
                first=length;
                second=remaining;
                flags=(flags&0xe7)|16|((closest>5.f || closest>spread*.9f) ? 8 : 0);
            }
        }
        npcAt<Unk_CoverApTracker>(n,0x3510).sub_043a7e0(&leader,.5f);
        ProcessCoverTracker(n);
    }
    path=other=route=nullptr;
    auto& pending=npcAt<Unk_PathFindResults*>(n,0x3e50);
    if (pending) {
        npcAt<U8>(n,0xcd8)&=~32;
        sub_0899850(pending);
        npcAt<U32>(n,0x4284)=npcAt<U32>(pending,0x460);
        if (pending->field_421) {
            npcAt<U8>(n,0xcd8)|=32;
            npcAt<I32>(n,0x3e60)=pending->m_count;
            __builtin_memcpy((U8*)n+0x3e70,pending->m_points,0x400);
            npcAt<U32>(n,0x4270)=npcAt<U32>(pending,0x440);
            npcAt<U32>(n,0x4274)=npcAt<U32>(pending,0x430);
        }
    }
    pending=nullptr;
    if (npcAt<I32>(n,0x1014)!=19) return;
    auto skill=npcAt<void*>(n,0xf58);
    RECON_ASSERT(skill,"pSkill",NPC105_FILE,"GatherNavigationAnalysis",0x2444);
    RECON_ASSERT(npcAt<U32>(skill,0x78)==0x5fb40892,"pSkill->GetNameId() == StringId(0x5fb40892U)",
                 NPC105_FILE,"GatherNavigationAnalysis",0x2445);
    gatherFlank105(skill);
}

I32* sub_064a820(I32*,U32);
float sub_01b5940(void*,Character*);

// @func 0x0009d310 sym=_Z11sub_009d310PvP9Character
void sub_009d310(void* state,Character* n)
{
    auto target=sub_009c740(n);
    if (!target) return;
    auto h=target->field_38;
    auto p=Unk_ProcessFromHandleUnchecked(h);
    if (!p || !Unk_TypeRecordIsA(p->field_38,&g_1645530)) return;
    auto controller=npcAt<void*>(n,0xec0);
    auto snap=snapshot105(h,characterType105);
    I32 first,second;
    sub_064a820(&first,2);
    sub_064a820(&second,4);
    I32 age=first<second ? first : second;
    auto recent=[&](){
        if (!(npcAt<U8>(target,0x1fe)&0x20) || npcAt<I32>(target,0x50)!=3) return false;
        return I32(npcAt<U32>(npcAt<void*>(snap,0x18),0x10)-npcAt<U32>(snap,0x12c))<600;
    };
    auto cue=[&]() {
        if (!npcCall<bool>(state,0x10,n)) return;
        Unk_SpawnInfo_14d83b8 info(0x4019e765,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)&info,nullptr);
    };
    p=Unk_ProcessFromHandleUnchecked(h);
    if (!p || !Unk_TypeRecordIsA(p->field_38,g_15e19e0) || !npcAt<U8>(snapshot105(h,playerType105),0x1ad)) {
        if (recent() && sub_0c6f700()>.5f) {
            if (sub_009c840(n) && GetPlayer(0) && !sub_0a7f180((Process*)GetPlayer(0),0x25d76468)) cue();
            NpcAndNearestAlly selector(0,nullptr,false,0,0);
            sub_00173a0(g_1565d90,0x71ab3c59,&selector,nullptr,nullptr);
        }
        auto player=snapshot105(sub_04aac00(0),playerType105);
        U32 id=0xabe6946b;
        if (age>=300) {
            Unk_AiFrame limit;
            limit.m_value=300;
            id=sub_020d080(target,limit)==-1 ? 0x978cf711 : 0x50630c4f;
        }
        if (controller && npcCall<bool>(controller,0xb8)) {
            if (sub_009c840(n) && player && npcAt<U32>(player,0x24)!=0x25d76468) cue();
            NpcAndNearestAlly selector(0,n,false,0,0);
            sub_00173a0(g_1565d90,id,&selector,nullptr,nullptr);
        }
    }
    if (recent()) {
        if (auto dict=GetDictionary(g_1643645,0x80d1477e)) {
            Unk_BoxedValue value={1,0,1};
            FactEntry entry(0xce16e0cb,value);
            sub_0007480(dict,&entry);
        }
    }
    if (controller) npcAt<U8>(controller,0xb8)=1;
    Unk_NpcManagerAccess2 access;
    for (U32 i=0;i<npcAt<U32>(access.m_pMgr,0);++i) {
        auto member=sub_00d1380(access.m_pMgr,i);
        if (!Unk_ProcessFromHandleUnchecked(member)) continue;
        Unk_BoxedValue empty[4]={};
        sub_0a72150(nullptr,0,&g_176fe00,0xc6144e96,h.m_pRec,h.m_id,&empty[0],&empty[1],&empty[2],&empty[3]);
        auto pos=npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos;
        Unk_BoxedValue point={0,0,10};
        sub_0becb40((void**)&point.m_value,&pos);
        sub_0a72150(nullptr,0,&g_176fe00,0x2c77791b,member.m_pRec,member.m_id,&point,&empty[1],&empty[2],&empty[3]);
    }
}

// @func 0x000b8c70
float sub_00b8c70(const NdGameObject* source,Process* target,const void* settings,const Unk_Vec4*,int)
{
    if (!target || !Unk_TypeRecordIsA(target->field_38,&g_1645530)) return 1.f;
    auto sourceNpc=sub_0095ba0((Process*)source);
    auto character=sub_07be6b0(target);
    auto targetNpc=sub_0095ba0(target);
    RECON_ASSERT(character,"pTargetChar",NPC105_FILE,"GetModifierMultiplier",0x2779);
    U32 mode=npcAt<U32>(character,0x5a0);
    auto& frame=npcAt<BoundFrame>(character,0xd0);
    auto horizontal=_mm_blend_ps(_mm_setzero_ps(),npcAt<Unk_Vec4>(character,0x230).m,5);
    auto forward=rotate105(frame.GetLocatorWs().m_rot.m,_mm_setr_ps(0,0,1,0));
    auto heading=UnkV_NormalizeOr(horizontal,UnkV_Dot3(horizontal,horizontal),forward);
    auto velocity=npcAt<Unk_Vec4>(character,0x230).m;
    auto& origin=npcAt<BoundFrame>(source,0xd0);
    auto sourcePos=origin.GetLocatorWs().m_pos;
    auto delta=sourcePos.m-frame.GetLocatorWs().m_pos.m;
    auto lengthSq=UnkV_Dot3(delta,delta);
    auto dir=UnkV_NormalizeOr(delta,lengthSq,heading);
    float angle=__builtin_acosf(heading[0]*dir[0]+heading[2]*dir[2])*57.29578f;
    if (!settings) return 1.f;
    auto param=[&](I32 off){return npcAt<float>(settings,off);};
    if ((!sourceNpc || !(npcAt<U8>(sourceNpc,0x494)&2)) &&
        UnkV_SafeSqrt(UnkV_Dot3(velocity,velocity))[0]>2.f && angle>0 && param(0x24)>angle) return 1.f;
    float distance=UnkV_SafeSqrt(lengthSq)[0];
    float multiplier=1.f;
    if (mode==4) {
        RECON_ASSERTF(false,"false",NPC105_FILE,"GetModifierMultiplier",0x27aa,"Joel don't roll!");
    } else if (mode==17) multiplier=param(0xc);
    else if (mode==16) {
        if (angle>param(0x18)) multiplier=param(0x1c);
        else if (angle>param(0x10)) multiplier=param(0x14);
    }
    auto age=[&]() {
        auto e=sub_009c740(sourceNpc);
        return e ? I32(sub_020c9f0(e,sub_020b3c0(e,0)).m_value) : 300000;
    };
    if (sourceNpc) {
        float recent=age()/300.f;
        float elapsed=I32(npcCall<Unk_AiFrame>(sourceNpc,0xdc8).m_value)/300.f;
        if (elapsed<recent) recent=elapsed;
        float delay=sub_0866810(npcAt<Unk_PointCurve*>(settings,0),distance);
        if (auto difficulty=g_15198f8.sub_0072830()) delay*=npcAt<float>(difficulty,0x2c);
        if (recent<delay) multiplier*=0.f;
        auto knowledge=npcAt<void*>(sourceNpc,0xf40);
        auto point=npcAt<BoundFrame>(target,0xd0).GetLocatorWs().m_pos;
        if (sub_021c6b0(knowledge,&point)) multiplier*=param(0x3c);
    }
    if (auto curve=npcAt<Unk_PointCurve*>(settings,0x48)) {
        float scale=sub_0866810(curve,distance);
        if (sourceNpc && targetNpc) {
            float threshold=param(0x58);
            auto context=npcAt<void*>(sourceNpc,0xf78);
            if (threshold>0 && context && npcAt<void*>(context,0)) {
                float value=sub_01b5940(npcAt<void*>(context,0),sourceNpc);
                if (value>threshold) {
                    float alt=sub_0866810(npcAt<Unk_PointCurve*>(settings,0x50),distance);
                    float blend=(value-threshold)/param(0x5c);
                    if (!(blend>0)) blend=0;
                    if (blend>1) blend=1;
                    scale=blend*alt+(1.f-blend)*scale;
                }
            }
            auto p=Unk_ProcessFromHandle(g_164a9c8);
            auto info=p ? npcAt<void*>(p,0xc8) : nullptr;
            if (info && (npcAt<U8>(info,0x8c)&4) && sub_0072e80(&g_15198f8)>=2) scale*=param(0x64);
        }
        multiplier*=scale;
    }
    if (targetNpc && (npcAt<U8>(targetNpc,0x494)&2)) multiplier*=param(0x6c);
    if (sourceNpc && npcAt<U32>(target,0x30)==0xa5a63e9b) {
        I32 since=age();
        I32 elapsed=npcNow(sourceNpc)-npcAt<U32>(sourceNpc,0x12cc);
        if (npcAt<I32>(character,0x5b0)>I32(npcNow(character)-300)) since=300000;
        if (since<=elapsed) elapsed=since;
        origin.GetLocatorWs();
        npcAt<BoundFrame>(target,0xd0).GetLocatorWs();
        if (param(8)>elapsed/300.f) multiplier*=0.f;
    }
    return multiplier;
}

void UpdateNextFollowPos(Character*,Unk_FollowSettings*);
void kickFlank105(void*,const Unk_StaticPathFindParams&) asm("_ZN10FlankSkill22KickNavigationAnalysisERK24Unk_StaticPathFindParams");

// @func 0x000b6100 sym=_Z11sub_00b6100P9Characterb
void sub_00b6100(Character* n,bool update)
{
    __builtin_memset((U8*)n+0x2b90,0,24);
    auto nav=sub_08681a0(n);
    if (!nav) return;
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    auto begin=[&](Unk_089faf0& params,I32 off) {
        npcAt<U8>(&params,0x282)&=~2;
        npcAt<Unk_PathFindResults*>(n,off)=BeginStaticPathFind((const Unk_StaticPathFindParams&)params,"",0,"",3);
    };
    auto request=sub_02387d0(npcAt<void*>(n,0xf88));
    if (request && (request->field_50&1) && U32(sub_0649970())<=1) {
        if (auto leader=Unk_ProcessFromHandle(request->field_40,request->field_48)) {
            auto pack=sub_0868880((Unk_NavCharacter*)n);
            if (!pack || (!npcCall<bool>(pack,0xb0,n) && pack!=npcCall<void*>(n,0x850))) {
                auto parent=frame.GetParentSpace();
                auto start=npcAt<Unk_Vec4>(leader,0x110);
                NavPolyHandle from(nullptr),to(nullptr);
                auto params=sub_089faf0(nav,*parent,(Process*)n,start,npcAt<Unk_Vec4>(request,0x30),from,to);
                auto mesh=&npcAt<Unk_NavMeshHandle>(npcAt<void*>(leader,0x260),0x10);
                sub_08990b0(&npcAt<Unk_NavMeshHandle>(&params,0x48),sub_08990d0(mesh));
                begin(params,0x2b90);
            }
        }
    }
    auto build=[&](const Locator* parent,const Unk_Vec4& start,const Unk_Vec4& end) {
        auto from=npcAt<NavPolyHandle>(sub_08681a0(n),8);
        return sub_089faf0(nav,*parent,(Process*)n,start,end,from,NavPolyHandle(nullptr));
    };
    if (GetProcessDeltaTime()>0 && (!g_15dee08[0x32] || (npcAt<U16>(n,0xcd0)&0x4000))) {
        Unk_FollowSettings settings={};
        settings.field_24=3;
        if (sub_00de9f0(n,&settings)) {
            auto snap=snapshot105(settings.m_hLeader,objectType105);
            UpdateNextFollowPos(n,&settings);
            auto& leader=npcAt<BoundFrame>(snap,0x60);
            if ((npcAt<U8>(n,0xcd8)&0x80) && !(npcAt<U8>(n,0x2bb0)&4)) {
                auto parent=frame.GetParentSpace();
                auto start=npcAt<Unk_Vec4>(n,0x110);
                auto params=build(parent,start,npcAt<Unk_Vec4>(n,0x2bc0));
                begin(params,0x2ba0);
                if (!(npcAt<U8>(n,0x2bb0)&1)) {
                    auto pos=leader.GetLocatorWs().m_pos;
                    if (Unk_TypeRecordIsA(npcAt<void*>(snap,0x10),g_156feb0)) {
                        auto npc=sub_00c6a40((const ProcessSnapshot*)snap);
                        if (npcAt<U8>(npc,0xc20) && npcAt<U8>(npc,0x7ca)) {
                            auto count=npcAt<I32>(npc,0x810);
                            RECON_ASSERT(U32(count)<=64,"m_count >= 0 && m_count <= kMaxCount",
                                         "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
                            if (count>0 && count<=64) pos=npcAt<Unk_PathWaypoints>(npc,0x810).sub_0897b70(1.f);
                        }
                    }
                    parent=frame.GetParentSpace();
                    start=npcAt<Unk_Vec4>(n,0x110);
                    auto end=local105(frame.GetParentSpace(),pos);
                    auto follow=build(parent,start,end);
                    npcAt<float>(&follow,0x1ec)=2.f;
                    begin(follow,0x2b98);
                }
            }
            auto loc=leader.GetLocatorWs();
            loc.m_pos.m[1]+=.8f;
            npcAt<Unk_CoverApTracker>(n,0x3510).sub_043a5f0(&loc,6.283185f);
        }
    }
    if (!update) return;
    auto target=sub_009c740(n);
    if (!target) return;
    auto parent=frame.GetParentSpace();
    auto start=npcAt<Unk_Vec4>(n,0x110);
    auto params=build(parent,start,sub_020cc60(target));
    if (!(npcAt<U8>(&params,0x282)&0x10)) return;
    npcAt<U8>(&params,0x282)&=~2;
    npcAt<U32>(&params,0x284)=2;
    if (npcAt<I32>(n,0x1014)==19) {
        auto skill=npcAt<void*>(n,0xf58);
        RECON_ASSERT(skill,"pSkill",NPC105_FILE,"KickNavigationAnalysis",0x2369);
        RECON_ASSERT(npcAt<U32>(skill,0x78)==0x5fb40892,"pSkill->GetNameId() == StringId(0x5fb40892U)",
                     NPC105_FILE,"KickNavigationAnalysis",0x236a);
        auto copy=(const Unk_StaticPathFindParams&)params;
        kickFlank105(skill,copy);
        auto controller=npcAt<void*>(n,0xec0);
        if (!controller || !sub_01e0f00(controller,target->field_38,&npcAt<Unk_CombatVector>(&params,0x200))) return;
    }
    begin(params,0x3e50);
}

Unk_Vec4 sub_02118c0(const Unk_AiEntity*,const Unk_Vec4&);
float sub_086b870(const Unk_NavCharacter*);
bool sub_06e02b0(Character*,const Unk_CoverActionPack*,const Unk_Vec4*,const Unk_Vec4*);
static const void* locatableType105() { return sub_07ce090(); }
Unk_ProcessHandle sub_0a6c3a0(const RigidBody*);

// @func 0x000b3560
void sub_00b3560(Character* n)
{
    auto ray=[&](U32 index) {
        RECON_ASSERT(npcAt<void*>(n,0xf38),"m_pRayCaster",".\\game/ai/agent/npc.h","GetRayCaster",0x306);
        return npcAt<Unk_RayCaster*>(n,0xf38)->GetRay(index);
    };
    auto visible=[](Unk_Ray* r,Unk_ProcessHandle handle) {
        auto flags=npcAt<U8>(r,0x5a);
        if (!(flags&2)) return false;
        if (!(flags&4)) return true;
        auto body=rayHit105(r);
        if (!body) return false;
        auto h=sub_0a6c3a0(body);
        return handle.m_pRec==h.m_pRec && handle.m_id==h.m_id;
    };
    auto& knowledge=npcAt<void*>(n,0xf40);
    auto& current=npcAt<U32>(n,0xccc);
    if (auto e=GetEntityByGuid(knowledge,current)) {
        auto top=ray(11);
        auto bottom=ray(12);
        auto h=e->field_38;
        if (visible(top,h) || visible(bottom,h)) e->field_78=sub_020ae90();
        if (visible(bottom,h)) npcAt<Unk_AiFrame>(e,0x7c)=sub_020ae90();
        if (visible(ray(13),NpcOwner105((Process*)n).handle)) npcAt<Unk_AiFrame>(e,0x80)=sub_020ae90();
    }
    current=0;
    I32 slot=sub_00cb010(Unk_NpcManagerAccess2().m_pMgr,n);
    U32 guid=0;
    if (npcAt<I64>(g_1524a70.field_18,0x30)%8!=slot) {
        I32 oldest=0x70000000;
        auto e=sub_021a990(knowledge);
        auto end=sub_021a9a0(knowledge);
        for (;e!=end;e=npcAt<Unk_AiEntity*>(e,0)) {
            if (!(npcAt<U8>(e,0x1fd)&1)) continue;
            if (sub_020d100(e)) e->field_78=sub_020ae90();
            I32 stamp=npcAt<I32>(e,0x84);
            if (stamp<oldest) {
                guid=npcAt<U32>(e,0x20);
                oldest=stamp;
            }
        }
    }
    if (!guid) {
        for (U32 i=11;i<=13;++i) npcAt<U8>(ray(i),0x5a)&=~1;
        return;
    }
    auto top=ray(11);
    auto bottom=ray(12);
    auto e=GetEntityByGuid(knowledge,guid);
    auto eye=npcCall<Unk_Vec4>(n,0x7f0);
    auto nav=(Unk_NavCharacter*)n;
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    if (npcAt<U8>(n,0x494)&2) {
        float base=frame.GetLocatorWs().m_pos.m[1];
        eye.m[1]=base+sub_08725d0(nav).m[1];
    }
    auto head=sub_02118a0(e,sub_020b6c0(e,sub_020cc60(e)));
    auto action=[&](){return npcCall<Unk_ActionPack*>(n,0x850);};
    if (action() && npcAt<U32>(action(),8)==0xac710200) {
        auto pack=action();
        auto forward=rotate105(npcAt<Unk_Vec4>(pack,0x70).m,_mm_setr_ps(0,0,1,0));
        auto horizontal=[](__m128 v) {
            v=_mm_blend_ps(v,_mm_setzero_ps(),10);
            return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());
        };
        if (UnkV_Dot3(horizontal(forward),horizontal(head.m-eye.m))[0]>0) {
            auto side=npcAt<U32>(pack,0xc4);
            if (side<4) eye=npcCall<Unk_Vec4>(pack,side<2 ? 0x78 : 0x80);
        }
    }
    auto tail=sub_02118c0(e,sub_020b6c0(e,sub_020cc60(e)));
    auto start=[](Unk_Ray* r,const Unk_Vec4& a,const Unk_Vec4& b) {
        npcAt<U8>(r,0x5a)|=1;
        source105(r,a);
        dest105(r,b);
    };
    start(top,eye,head);
    start(bottom,eye,tail);
    auto reverse=ray(13);
    Unk_Vec4 center(frame.GetLocatorWs().m_pos.m+_mm_setr_ps(0,.9f,0,0));
    auto from=head;
    auto h=e->field_38;
    if (Unk_ProcessFromHandleUnchecked(h)) {
        auto snap=snapshot105(h,locatableType105);
        RECON_ASSERT(snap,"pLocatableSnapshot",NPC105_FILE,"UpdateLoSToEntities",0x3b33);
        from.m=npcAt<BoundFrame>(snap,0x60).GetLocatorWs().m_pos.m+_mm_setr_ps(0,npcAt<float>(e,0x68),0,0);
    }
    auto cover=sub_00c81c0(action());
    if (!cover && sub_00c81a0(sub_08688a0(nav)) && sub_086b7d0(nav) && sub_086b870(nav)<2.f)
        cover=sub_00c81a0(sub_08688a0(nav));
    Unk_Vec4 sine(_mm_setzero_ps());
    if (auto params=npcCall<void*>(n,0xb80,0)) sine.m=_mm_set1_ps(sinf(npcAt<float>(params,0x1a10)));
    if (cover && sub_06e02b0(n,cover,&from,&sine)) npcAt<U8>(reverse,0x5a)&=~1;
    else start(reverse,from,center);
    current=guid;
    npcAt<Unk_AiFrame>(e,0x84)=sub_020ae90();
}


// @func 0x0009af20
void sub_009af20(Character* n)
{
    auto controllers=npcAt<void*>(npcAt<void*>(n,0x610),8);
    npcCall<void>(npcAt<void*>(controllers,8),0x60);
    npcCall<void>(n,0x750);
    auto eye=sub_086bdf0((NdGameObject*)n);
    auto z=_mm_setr_ps(0,0,1,0);
    Unk_Vec4 up(_mm_setr_ps(0,1,0,0));
    auto makeRotation=[&](__m128 dir) {return sub_0c6e230(Unk_Vec4(dir),up,true);};
    eye.m_rot.m=makeRotation(rotate105(eye.m_rot.m,z)).m;
    auto forward=rotate105(eye.m_rot.m,z);
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    if (Unk_TypeRecordIsA(((Process*)n)->field_38,&g_15790d0)) {
        auto facing=rotate105(frame.GetLocatorWs().m_rot.m,z);
        auto sys=(Unk_AttachSystem*)sub_07e05f0((Process*)n);
        auto joint=rotate105(sub_0a058f0(sys,0x9c4fb3b0).m_rot.m,z);
        if (UnkV_Dot3(facing,joint)[0]>UnkV_Dot3(facing,forward)[0]) forward=joint;
    }
    auto unit=[](__m128 v,__m128 fallback){return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback);};
    auto flat=unit(_mm_blend_ps(forward,_mm_setzero_ps(),2),forward);
    auto target=sub_009c740(n);
    auto aim=[&]() {
        auto delta=sub_020b6c0(target,sub_020cc60(target)).m-eye.m_pos.m;
        return unit(delta,forward);
    };
    if (target && !(npcAt<U8>(target,0x1fd)&0x40)) {
        auto dir=aim();
        float weight=UnkV_Dot3(forward,dir)[0]/cosf(.34906585f);
        if (!(weight>0)) weight=0;
        if (weight>1) weight=1;
        auto blend=[&](__m128 axis){return _mm_set1_ps(weight)*dir+_mm_set1_ps(1.f-weight)*axis;};
        forward=unit(blend(forward),forward);
        flat=unit(blend(flat),forward);
    }
    npcAt<Locator>(n,0xfc0)=eye;
    auto rotation=makeRotation(flat);
    RECON_ASSERT(rotate105(rotation.m,_mm_setr_ps(1,0,0,0))[1]<.99f,
                 "GetLocalX(eyeLocWs.GetRotation()).Y() < 0.99f",NPC105_FILE,"UpdateEyePos",0x2083);
    bool adjust=npcCall<bool>(n,0x740) && !sub_009dde0((U8*)n+0xb00,NpcOwner105((Process*)n).handle);
    bool special=npcAt<U8>(n,0x494)&2;
    auto action=[&](){return npcCall<void*>(n,0x850);};
    if (action() && npcAt<U32>(action(),8)==0xac710200 && (special || adjust)) {
        auto pack=action();
        auto parent=frame.GetParentSpace();
        auto normal=rotate105(npcAt<Unk_Vec4>(pack,0x70).m,z);
        normal=unit(_mm_blend_ps(normal,_mm_setzero_ps(),10),_mm_setzero_ps());
        normal=rotate105(parent->m_rot.m,normal);
        if (target && !(npcAt<U8>(target,0x1fd)&0x40)) {
            auto dir=aim();
            if (UnkV_Dot3(dir,normal)[0]>.7f) normal=dir;
        }
        rotation=makeRotation(normal);
    }
    if (npcAt<U8>(n,0xcd0)&1) {
        auto delta=sub_086b5d0(n).m-npcAt<Unk_Vec4>(n,0xfc0).m;
        rotation=makeRotation(unit(delta,z));
        npcAt<Unk_Vec4>(n,0xfd0)=rotation;
        eye.m_pos=npcAt<Unk_Vec4>(n,0xfc0);
    }
    npcAt<Unk_Vec4>(n,0xfe0)=eye.m_pos;
    npcAt<Unk_Vec4>(n,0xff0)=rotation;
}

const void* sub_0a0c330(const void*,U32);
float sub_09d4630(const void*);
bool sub_0057d20(U32);
I32 sub_03f8dc0(void*);
U8 sub_0062a60();
void sub_074fd00(I32,float);
void sub_084b110(I32,StringId32,bool,float,float);
void sub_00179e0(void*,Process*,void*);
void sub_086c370(Character*,void*);

// @func 0x000acb00 sym=_Z11sub_00acb00P9CharacterPv
void sub_00acb00(Character* n,void* event)
{
    auto controllers=npcAt<void*>(n,0x610);
    if (!controllers) return;
    auto motion=npcCall<void*>(controllers,0x40);
    npcCall<void>(controllers,0x30);
    auto anim=npcAt<void*>(npcAt<void*>(controllers,8),0x18);
    auto tag=[&](U32 key){return sub_0a0c330(npcAt<void*>(event,8),key);};
    auto kind=tag(0x89e96364);
    bool check=sub_0057d20(kind ? sub_09d4640(kind) : 0);
    if (anim && check && npcCall<bool>(anim,0x60)) {
        if (sub_03f8dc0(g_15d5d40)>=4 && npcAt<U8>(n,0x178)==sub_0062a60()) return;
        if (npcCall<I32>(npcAt<void*>(n,0x3e8),0x128,false)==2) return;
    }
    auto prop=[&](U32 name)->NdAttachableObject* {
        auto control=npcAt<void*>(n,0xf28);
        if (!control) return nullptr;
        auto index=propByName105(control,name);
        return index<0 ? nullptr : (NdAttachableObject*)propAt105(control,index);
    };
    bool active=npcAt<U16>(n,0xcd0)&0x4000;
    auto id=sub_0a0c2a0(npcAt<void*>(event,8));
    switch (id) {
    case 0xd8f5a749:
    case 0x5be1c6a0: {
        auto limb=tag(0x0cea7d51);
        if (!limb) return;
        Unk_DismembermentHit hit={};
        hit.m_limbId=sub_09d4640(limb);
        hit.field_20=hit.field_21=1;
        auto dm=npcAt<Dismemberment*>(n,0xf80);
        if (id==0xd8f5a749) {
            auto type=tag(0xdc5ebd8a);
            if (type && !sub_09d4610(type)) hit.m_kind=g_10ac890;
            dm->sub_01adc90(&hit);
        } else dm->sub_01ad100(&hit);
        return;
    }
    case 0xb2f4bf81:
    case 0x0b2e3cd4: {
        auto slot=npcAt<void*>(npcAt<void*>(npcAt<void*>(n,0x610),8),0x98);
        if (slot) npcCall<void>(slot,id==0xb2f4bf81 ? 0xd0 : 0xd8);
        return;
    }
    case 0x51b84f41:
        if (auto obj=prop(0x76b814f0)) {
            obj->sub_07d5010(0xe446a2ce);
            npcAt<Unk_Vec4>(obj,0x3f0).m=_mm_setzero_ps();
            npcAt<Unk_Vec4>(obj,0x400).m=_mm_setr_ps(0,0,0,1);
        }
        return;
    case 0xf3819432: {
        auto amount=tag(0x5fe8486a);
        float intensity=amount ? sub_09d4630(amount) : 1.f;
        auto pos=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
        auto d=sub_074a020(0).m_pos.m-pos.m;
        float t=(UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]-2.f)/6.f;
        if (!(t>0)) t=0;
        if (t>1) t=1;
        sub_074fd00(0,(1.f-t)*intensity);
        return;
    }
    case 0x7bfca63b: {
        if (!npcAt<void*>(n,0xf28)) return;
        auto attach=tag(0xed4ee266);
        auto name=tag(0xa33da1fc);
        if (!attach || !name) return;
        auto key=sub_09d4640(name);
        auto point=sub_09d4640(attach);
        if (auto obj=prop(key)) obj->sub_07d5010(point);
        return;
    }
    case 0x8d4b3dc9: {
        auto pos=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
        sub_01d0bb0(0xe58266d4,&pos,(Process*)n,0,1.f);
        return;
    }
    case 0xf472f811:
        if (active) npcCall<void>(n,0xa10,false);
        return;
    case 0xc7fd990c:
        if (active) {
            bool enemy=g_1645f10.sub_07ce550(npcAt<U8>(n,0x178),sub_0062b50(0));
            auto value=npcCall<U32>(n,0xd58,0,enemy,0,1.f);
            npcCall<void>(n,0xa18,value,0);
        }
        return;
    case 0x63cb10d9:
        if (active && npcAt<void*>(n,0xf60)) npcCall<void>(npcAt<void*>(n,0xf60),0x60);
        return;
    case 0x97e9aa6a:
        npcCall<void>(n,0x7c8);
        return;
    case 0x9c6dafe4: {
        auto sender=NpcOwner105(GetContextProcess()).handle;
        auto owner=NpcOwner105((Process*)n).handle;
        Unk_BoxedValue result,args[4]={};
        sub_0a71ca0(&result,sender.m_pRec,sender.m_id,0x6f437411,owner.m_pRec,owner.m_id,args,args+1,args+2,args+3);
        owner=NpcOwner105((Process*)n).handle;
        args[0].m_type=6;
        npcAt<float>(args,0)=10.f;
        sub_0a71ca0(&result,nullptr,0,0x60683ccb,owner.m_pRec,owner.m_id,args,args+1,args+2,args+3);
        return;
    }
    case 0x3fbc0302: {
        if (!active || !npcAt<U8>(event,0x19) || npcCall<bool>(npcCall<void*>(controllers,0x60),0x60) ||
            npcCall<bool>(anim,0x60)) return;
        auto component=npcAt<void*>(n,0xf60);
        if (!component) return;
        auto duration=tag(0x8dc65186);
        float time=duration ? sub_09d4630(duration) : __FLT_MAX__;
        auto flag=tag(0xd699f90d);
        npcCall<void>(component,0x58,flag && sub_09d4610(flag),time);
        return;
    }
    case 0xe16ebf41: {
        auto obj=npcCall<NdAttachableObject*>(n,0x718);
        if (!obj) return;
        auto entry=tag(0xed4ee266);
        U32 point=entry ? sub_09d4640(entry) : 0x61a48e01;
        obj->sub_07d5010(point);
        bool enable=point!=0x80e37582 && point!=0xff2b9f33 && point!=0x8a0249b5;
        npcCall<void>(motion,0xa8,enable,0,0);
        return;
    }
    case 0x81ece92f:
    case 0xbe021281:
        npcCall<void>(motion,0xa8,id==0xbe021281,0,0);
        return;
    case 0xeebc4700:
        sub_084b110(0,0x357b6b2c,false,1.f,-1.f);
        return;
    case 0x67e185d8:
        RECON_ASSERTF(false,"false",NPC105_FILE,"HandleTriggeredEffect",0x1977,
                      "'rulebook-effect' is deprecated -- please use 'dialog-effect'");
        // fall through
    case 0x64e30aa2:
        sub_00179e0(g_1565d90,(Process*)n,event);
        return;
    case 0x7b732298:
        if (auto obj=npcCall<void*>(n,0x718)) npcCall<void>(obj,0x6d8,0);
        return;
    case 0xf3c0243c:
        npcCall<void>(n,0xa20,0xb2a7bcebu,0);
        return;
    default:
        sub_086c370(n,event);
    }
}

void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
void sub_0bedd70(const char*,...);
const void* sub_08eb0a0(U32);
void sub_091dc40(Composite939*,U32);
void sub_091e0a0(Composite939*,U64);
void sub_091e0f0(Composite939*,bool);
void sub_091e040(Composite939*,U32);
void sub_0095060(RigidBodyHandle*,RigidBody*);
void sub_0093150(RigidBodyHandle*);

// @func 0x00099490
I32 sub_0099490(Character* n,Unk_Targetable* target)
{
    static const U32 joints[]={
        0x4f62cd9d,0x9c4fb3b0,0xc41df4de,0x1ec37151,0x8e1d5eef,
        0x879756d8,0x3411880a,0xf23d57ff,0xc7ccd918,0xce0d66d3,
        0xbed82340,0x56b68bd7,0x63470530,0xf336091c,0xc6c787fb
    };
    static const U8 spots[]={0,1,7,2,14,8,9,3,4,5,6,10,11,12,13};
    auto defaults=(const U8*)LookupPointer(0x25ecb594);
    for (U32 i=0;i<15;++i) {
        Unk_TargetSpot spot;
        spot.m_attachIdx=FindAttachPoint((NdGameObject*)n,joints[i]);
        spot.field_20=defaults ? defaults[i] : 0;
        target->AddSpot(spots[i],spot);
    }
    auto& collision=npcAt<const void*>(n,0x1008);
    collision=nullptr;
    auto spawn=spawn105(n,0x300);
    auto id=npcAt<U32>(spawn,0x40);
    if (id) {
        collision=LookupPointerOrDefault(id,nullptr);
        if (!collision) {
            sub_0c84610(6);
            sub_0c84a70("Failed to find spawner-specified collision settings '%s'\n","");
        }
    }
    if (!collision && npcCall<U32>(n,0x260)) {
        auto key=sub_0be8610(npcCall<U32>(n,0x260),"-collision-settings*",true);
        collision=LookupPointerOrDefault(key,nullptr);
    }
    if (!collision) collision=LookupPointer(0xa6ae26a2);
    RECON_ASSERT(collision,"m_pCharacterCollision != 0",NPC105_FILE,"SetupTarget",0x30ba);
    if (npcAt<U8>(n,0xad9)&0x18) {
        alignas(32) U8 params[0x80]={};
        npcAt<Character*>(params,0)=n;
        npcAt<U32>(params,0x10)=2;
        npcAt<U32>(params,0x14)=npcAt<U32>(collision,0);
        npcAt<void*>(params,0x18)=npcCall<void*>(n,0x3a8);
        npcAt<const void*>(params,0x48)=collision;
        npcAt<float>(params,0x50)=1.f;
        npcAt<float>(params,0x54)=-1.f;
        params[0x59]=params[0x5b]=params[0x70]=1;
        auto actor=npcAt<U32>(spawn,0x6c);
        if (actor) {
            auto skel=sub_09d14d0(actor);
            auto& data=npcAt<const void*>(params,0x60);
            if (!skel) data=sub_08eb0a0(npcAt<U32>(spawn,0x6c));
            if (!data && skel) data=npcAt<const void*>(skel,0x48);
            if (!data) sub_0bedd70(skel ? "Ragdoll actor %s contains no ragdoll data (npc %s)\n"
                                        : "Ragdoll actor %s not loaded for %s\n","","");
        }
        npcAt<float>(params,0x50)=npcCall<float>(n,0xce8);
        bool enable=false;
        if (npcCall<void*>(n,0x138)) {
            auto spawner=npcCall<void*>(n,0x138);
            if (auto v=sub_079ea80(npcAt<Unk_EntityDbTable*>(spawner,0x68),0x94c94654)) {
                bool fallback=false;
                enable=sub_079eb50(v,&fallback);
            }
        }
        params[0x59]=enable;
        params[0x5b]=(npcAt<U8>(n,0xad9)>>4)&1;
        auto result=npcCall<I32>(n,0x380,params);
        if (result>0) return result;
    }
    if (auto composite=npcAt<Composite939*>(n,0x210)) {
        sub_091dc40(composite,0xe2b046b4);
        sub_091dd60(composite,(npcAt<U8>(n,0x494)&2) ? 7 : 6);
        sub_091e0a0(composite,0x40000);
        sub_091e0f0(composite,true);
        sub_091e040(composite,13);
        auto handle=(RigidBodyHandle*)((U8*)n+0xae0);
        for (U32 i=0;i<npcAt<U32>(composite,0x10);++i) {
            auto body=(RigidBody*)(npcAt<U8*>(composite,0x48)+0x120*i);
            if (sub_0907650(body)==0x19d64d2a || !(npcAt<U8>(body,0xad)&0xe0)) {
                sub_0095060(handle,body);
                sub_0093150(handle);
            }
        }
        if (npcAt<U32>(composite,0x2c)>1)
            npcAt<U16>(npcAt<void*>(npcAt<void*>(composite,0x78),8),0xab)=0x101;
        else npcAt<U8>(composite,0)|=2;
        if (!sub_091c500(composite,2)) return 0xcf60005;
    }
    sub_009e350(n);
    return 0;
}

Unk_Vec4 sub_086b590(Character*);
void sub_086b480(Character*,const Unk_Vec4*,I32,U32);
void sub_086a930(Unk_NavCharacter*,const Unk_Vec4*,U32);
void sub_086b390(Character*,const char*,U32,const char*,const Unk_Vec4*,I32);
void sub_086a680(Unk_NavCharacter*,Unk_Vec4);

// @func 0x000b4de0
void sub_00b4de0(Character* n)
{
    auto mode=[&](I32 i){return npcAt<Unk_LookAimStorage>(n,0x2a30+0x40*i).Get();};
    for (I32 i=0;i<5;++i) mode(i)->Update((Process*)n);
    if (I32(npcNow(n))>npcAt<I32>(n,0x2b78)) {
        for (I32 i=3;i<=4;++i) {
            auto type=mode(i)->vf_28();
            if (type==0xad6d5954 || type==0x81e8ecb9) sub_00c0d00(n,"",0,"",i);
        }
    }
    auto offset=_mm_setzero_ps();
    if (npcAt<U8>(GetCombatParams(n),0x15) || npcAt<U8>(GetCombatParams(n),0x16)) {
        if (auto e=sub_009c740(n)) {
            auto pos=sub_020cc60(e);
            auto p=Unk_ProcessFromHandle(e->field_10);
            auto d=pos.m-npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m;
            auto sq=d*d;
            float t=UnkV_SafeSqrt(_mm_set1_ps(sq[0]+sq[2]))[0]/10.f;
            if (!(t>0)) t=0;
            if (t>1) t=1;
            offset=_mm_setr_ps(0,t*.5f,0,t*.5f);
        }
    }
    for (I32 i=0;i<2;++i) {
        Unk_Vec4 point(sub_086b590(n).m+offset);
        sub_086b480(n,&point,i,0);
    }
    Unk_BuddyLookAimResult result;
    for (I32 i=4;i>=0;--i) {
        result=mode(i)->Evaluate((Process*)n);
        if (result.m_valid) break;
    }
    if (result.m_valid) {
        auto& frame=npcAt<BoundFrame>(n,0xd0);
        auto first=local105(frame.GetParentSpace(),result.field_10);
        auto alternate=local105(frame.GetParentSpace(),result.field_20);
        auto finite=[](const Unk_Vec4& v) {
            auto mask=_mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
            return !(_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v.m,mask),mask))&7);
        };
        RECON_ASSERT(finite(result.field_10),"IsFinite(result.m_firstPointWs)",NPC105_FILE,"ApplyLookAimMode",0x3a20);
        RECON_ASSERT(finite(first),"IsFinite(lookAimPosPs)",NPC105_FILE,"ApplyLookAimMode",0x3a21);
        RECON_ASSERT(finite(result.field_20),"IsFinite(result.m_alternatePointWs)",NPC105_FILE,"ApplyLookAimMode",0x3a22);
        RECON_ASSERT(finite(alternate),"IsFinite(lookAimAlternatePosPs)",NPC105_FILE,"ApplyLookAimMode",0x3a23);
        auto saneFirst=sub_00c0ea0(n,first);
        auto saneAlt=sub_00c0ea0(n,alternate);
        RECON_ASSERT(finite(saneFirst),"IsFinite(saneLookAimPosPs)",NPC105_FILE,"ApplyLookAimMode",0x3a29);
        RECON_ASSERT(finite(saneAlt),"IsFinite(saneLookAimAlternatePosPs)",NPC105_FILE,"ApplyLookAimMode",0x3a2a);
        auto nav=(Unk_NavCharacter*)n;
        Unk_Vec4 look(saneFirst.m+offset);
        sub_086a930(nav,&look,0);
        sub_086b480(n,&look,0,0);
        Unk_Vec4 aim(saneAlt.m+offset);
        sub_086b480(n,&aim,1,0);
        sub_086b390(n,"",0,"",sub_00b9670(n) ? &aim : &look,0);
        if (npcAt<U64>(n,0xcd0)&(1ull<<42)) sub_086a680(nav,saneFirst);
    }
    auto& flags=npcAt<U64>(n,0xcd0);
    const U64 mask=1ull<<49;
    if (result.field_30) flags|=mask;
    else flags&=~mask;
}

class Coordinator;
bool sub_01de680(Coordinator*,Unk_ProcessHandle);
U32 sub_00d11c0(Unk_NpcManager*,U8);
U32 sub_0868500(const Unk_NavCharacter*,I32);
StringId32 sub_07ce230(const U8*);

// @func 0x0009bae0
bool sub_009bae0(Character* n)
{
    U32 tick=npcAt<U32>(g_1524a70.field_18,0x30);
    if (npcAt<U32>(n,0xcc8)==tick) return false;
    npcAt<U32>(n,0xcc8)=tick;
    auto target=sub_009c740(n);
    auto coordinator=npcAt<Coordinator*>(n,0xec0);
    if (target && coordinator && sub_01de680(coordinator,target->field_38)) {
        auto dict=GetDictionary(g_1643645,0x80d1477e);
        Unk_BoxedValue yes={1,0,1};
        FactEntry entry(0x6a86a07b,yes);
        sub_0007480(dict,&entry);
    }
    if (!npcAt<void*>(n,0xcb8)) return true;
    auto facts=(FactDictionary*)((U8*)n+0xcb0);
    auto set=[&](U32 key,U32 value,U32 type=3) {
        Unk_BoxedValue v={value,0,type};
        FactEntry entry(key,v);
        sub_0007480(facts,&entry);
    };
    auto number=[&](U32 key,float value) {
        U32 bits;
        __builtin_memcpy(&bits,&value,4);
        set(key,bits,6);
    };
    auto nav=(Unk_NavCharacter*)n;
    auto stance=sub_08682a0(nav);
    set(0xffb75566,npcAt<U32>(n,0xa8));
    auto snap=npcAt<ProcessSnapshot*>(n,0x80);
    bool valid=snap && sub_0a73a90(snap);
    if (valid) {
        auto type=sub_00c6a30();
        snap=npcAt<ProcessSnapshot*>(n,0x80);
        valid=snap && Unk_TypeRecordIsA(npcAt<void*>(snap,8),type);
    }
    RECON_ASSERT(valid,"pNpcSnapshot",NPC105_FILE,"UpdateFacts",0x4fa);
    bool equipped=npcAt<U32>(snap,0x72c);
    set(0xf10d201f,sub_0106300(equipped ? npcAt<U32>(snap,0x728) : 1));
    set(0x5b75de8f,equipped ? npcAt<U32>(snap,0x730) : 0xf114b39d);
    auto other=target ? snapshot105(target->field_38,sub_00c6a30) : nullptr;
    set(0xe7a2657f,other && npcAt<U8>(other,0x7cf),1);
    U8 faction=npcAt<U8>(n,0x178);
    set(0x38b89420,sub_07ce230(&faction));
    set(0x4e035ac6,sub_0868500(nav,stance));
    set(0xfd77d45d,npcAt<U32>(n,0x1038));
    if (auto health=npcAt<void*>(n,0x3e8)) number(0x10e2f7bc,npcCall<float>(health,0x108));
    const U32 modes[]={0x15530b25,0x612706e8,0x00ad8bab};
    auto index=npcAt<U32>(n,0x42ac);
    set(0x3dbcf6b6,index<3 ? modes[index] : 0);
    U32 now=npcNow(n);
    set(0x8d57da8f,I32(now-npcAt<U32>(n,0x4288))<150 || I32(now-npcAt<U32>(n,0x428c))<150,1);
    if (target && (npcAt<U8>(target,0x1fd)&1)) {
        Unk_ScopedProcessWriteLock lock("",0,"");
        auto h=target->field_38;
        if (auto process=Unk_ProcessFromHandle(h)) {
            set(0x132df48f,npcAt<U32>(process,0xa8));
            if (auto c=sub_07be670(process)) {
                U32 kind=npcCall<void*>(c,0x718) ? sub_06c0f30(npcCall<void*>(c,0x718)) : 0xf114b39d;
                set(0x92300a79,kind);
            }
        }
        set(0xfe7fb390,sub_0106300(npcAt<U32>(target,0x50)));
        auto pos=sub_020b6c0(target,sub_020cc60(target));
        auto d=pos.m-npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
        number(0x2a09551e,UnkV_SafeSqrt(UnkV_Dot3(d,d))[0]);
        number(0x63a7e353,25.f);
        set(0x606065f7,sub_020d100(target),1);
    }
    number(0xa92f733b,I32(npcNow(n)-npcAt<U32>(n,0xc90))/300.f);
    U32 enemies=0;
    faction=npcAt<U8>(n,0x178);
    for (U8 i=0;i<16;++i)
        if (g_1645f10.sub_07ce550(faction,i)) enemies+=sub_00d11c0(Unk_NpcManagerAccess2().m_pMgr,i);
    set(0x720ec7ed,enemies);
    bool friendly=g_1645f10.sub_07ce520(npcAt<U8>(n,0x178),sub_0062a50());
    set(0x34a102b8,friendly,1);
    set(0x4d91ecaf,friendly,1);
    Unk_Vec4 post={};
    auto position=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
    bool found=sub_009c780(n,&post);
    set(0xdb7bdecb,found,1);
    auto point=found ? post : position;
    number(0xc4544c7b,point.m[0]);
    number(0xc09551cc,point.m[1]);
    number(0xcdd67715,point.m[2]);
    set(0xcb674934,npcAt<U8>(n,0x578)&1,1);
    sub_00177f0(g_1565d90,(Process*)n,facts);
    return true;
}

void sub_01b6d60(void*,Character*,Process*);
void sub_01e1620(void*,Unk_ProcessHandle,Unk_ProcessHandle) __asm__("_Z11sub_01e1620P11Coordinator17Unk_ProcessHandleS1_");
void RemoveNpc(Unk_05afd30*,Process*);
void sub_05af760(Unk_05afd30*,Process*);
U64 heapRecordSize105(const void*) asm("_ZNK21RelocatableHeapRecord11sub_0989c10Ev");

// @func 0x000a75f0 sym=_Z11sub_00a75f0P9CharacterPK9Unk_Event
bool sub_00a75f0(Character* n,const Unk_Event* event)
{
    auto self=(Process*)n;
    switch (event->m_message) {
    case 0x19ccd42a: {
        if (!npcCall<bool>(n,0xc38)) return true;
        auto e=sub_020b8f0(n,event);
        if (!e) return true;
        auto h=e->field_38;
        auto p=Unk_ProcessFromHandle(h);
        Unk_BoxedValue result,empty[4]={};
        if (p && (npcAt<U32>(p,0x30)==0xf2c86c22 || npcAt<U32>(p,0x30)==0xa5a63e9b) &&
            g_1645f10.sub_07ce550(npcAt<U8>(n,0x178),sub_0062a50())) {
            sub_0a71ca0(&result,nullptr,0,0x0a00208d,p->m_pHandle,p->field_8c,empty,empty+1,empty+2,empty+3);
            auto pos=sub_020b6c0(e,sub_020cc60(e));
            Unk_BoxedValue actor={npcAt<U32>(n,0xa8),0,3};
            Unk_BoxedValue point={0,0,10};
            sub_0becb40((void**)&point.m_value,&pos);
            sub_0777390(&g_1642b90,0x0a00208d,&actor,&point,empty,empty+1);
        }
        if (sub_020c870(e)==3 && g_1645f10.sub_07ce520(npcAt<U8>(p,0x178),sub_0062a50())) {
            auto player=g_164a9c8;
            Unk_BoxedValue yes={1,0,1};
            sub_0a71ca0(&result,nullptr,0,0x1d6b5be4,player.m_pRec,player.m_id,&yes,empty,empty+1,empty+2);
            auto sender=NpcOwner105(self).handle;
            sub_0a71ca0(&result,sender.m_pRec,sender.m_id,0x74b04c9c,p->m_pHandle,p->field_8c,empty,empty+1,empty+2,empty+3);
        }
        if (sub_020bed0(e)) sub_00a82b0(n,e);
        return true;
    }
    case 0x738ced7b: {
        if (npcAt<U64>(n,0xcd0)&(1ull<<53)) return true;
        auto snap=snapshot105(npcCall<Unk_ProcessHandle>(n,0x800),sub_05e3330);
        if (snap && (npcAt<U8>(snap,0xa0)&1)) return true;
        auto e=sub_020b8f0(n,event);
        if (!e || sub_020c870(e)!=3 || (!sub_020beb0(e,0x80) && !sub_020beb0(e,0x10))) return true;
        auto h=e->field_38;
        auto actor=(Process*)sub_07be670(Unk_ProcessFromHandle(h));
        if (!actor) return true;
        auto player=sub_049c950(actor);
        if (player && sub_0a7f180(player,0xc6766de4)) return true;
        auto item=npcCall<void*>(actor,0x718);
        FactEntry entries[16];
        FactDictionary dict={entries,16,0};
        auto set=[&](U32 key,U32 value) {
            Unk_BoxedValue v={value,0,3};
            FactEntry entry(key,v);
            sub_0007480(&dict,&entry);
        };
        set(0xb01c028e,npcAt<U32>(n,0xa8));
        set(0x132df48f,npcAt<U32>(actor,0xa8));
        set(0xd862a057,item ? sub_06c0f30(item) : 0);
        if ((npcAt<U8>(e,0x1fe)&0x20) && npcAt<U32>(e,0x50)==3 && sub_020d100(e) &&
            player && I32(npcNow(player)-npcAt<U32>(player,0x5b0))<600) {
            NpcAndNearestAlly selector(0,nullptr,false,0,0);
            sub_00173a0(g_1565d90,0x71ab3c59,&selector,nullptr,nullptr);
        }
        if (!(npcAt<U8>(e,0x1fe)&0x20)) {
            NpcAndNearestAlly selector(0,nullptr,false,0,0);
            sub_00173a0(g_1565d90,0x5d38a3ba,&selector,nullptr,nullptr);
        }
        return true;
    }
    case 0x74b04c9c:
        if ((npcAt<U8>(n,0x494)&2) && Unk_ProcessFromHandle(event->m_senderRec,event->m_senderPid)) {
            auto logic=npcAt<void*>(n,0xf78);
            if (logic && npcAt<void*>(logic,0))
                sub_01b6d60(npcAt<void*>(logic,0),n,Unk_ProcessFromHandle(event->m_senderRec,event->m_senderPid));
        }
        return true;
    case 0xb369089b: {
        if (npcCall<bool>(n,0xc38)) {
            auto e=sub_009c740(n);
            if (e && !sub_020c9f0(e,npcAt<Unk_AiFrame>(e,0x154)).m_value) sub_00a82b0(n,e);
        }
        if (auto group=npcAt<void*>(n,0xec0)) {
            auto arg=event->m_numParams>0 ? event->m_params : &g_17697c0;
            auto& handle=npcAt<Unk_ProcessHandle>(arg,0);
            auto object=NpcOwner105(Unk_ProcessFromHandle(handle)).handle;
            sub_01e1620(group,object,NpcOwner105(npcCall<Process*>(n,0xb90)).handle);
        }
        auto target=npcCall<Process*>(n,0xb90);
        auto& owner=npcAt<Unk_ProcessHandle>(n,0xc98);
        auto& offset=npcAt<I64>(n,0xca8);
        if (auto previous=Unk_ProcessFromHandle(owner)) {
            auto old=(Unk_05afd30*)((U64)previous+offset);
            if (old) RemoveNpc(old,self);
        }
        if (auto magnet=(Unk_05afd30*)sub_05b1b60(target)) {
            sub_05af760(magnet,self);
            if (target) {
                U64 lower=target->m_pHandle->field_00;
                U64 upper=lower+heapRecordSize105(target->m_pHandle);
                RECON_ASSERT(lower<=(U64)magnet && (U64)magnet<upper,
                             "lowerBound <= object && object < upperBound",
                             "../../shared/src\\ndlib/process/process-component-handle.h","ValidateProcessPointer",0x1f);
            }
            owner=NpcOwner105(target).handle;
            offset=I64((U64)magnet-(U64)target);
        }
        npcAt<void*>(n,0x1000)=nullptr;
        return true;
    }
    default:
        return false;
    }
}

extern U8 g_156fea9;
float sub_0072880(const void*,const void*);
bool sub_01d4a80(Unk_FrameDivider*,float);
extern "C" int rand();

// @func 0x000ae930 sym=_Z11sub_00ae930P9CharacterP7Process
void sub_00ae930(Character* n,Process* target)
{
    auto skill=npcCall<void*>(n,0xd30);
    auto item=npcCall<void*>(n,0x718);
    if (!target) target=npcCall<Process*>(n,0xb90);
    if (!target || !skill || !item) return;
    U32 now=npcNow(n);
    if (g_156feaa) {
        npcAt<U32>(n,0x5b0)=now;
        ++npcAt<U32>(n,0x5ac);
        return;
    }
    auto aim=sub_00adf60(n);
    auto character=sub_07be6b0(target);
    auto player=sub_03adf10(target);
    auto other=sub_0095ba0(target);
    auto config=npcConfig(n,0x303);
    bool special=player || (character && npcAt<U32>(character,0x30)==0xa5a63e9b);
    bool buddy=character && (npcAt<U8>(character,0x494)&2);
    alignas(32) U8 params[0xa0]={};
    npcAt<Unk_ProcessHandle>(params,0x20)=NpcOwner105((Process*)n).handle;
    auto& damage=npcAt<U32>(params,0x40);
    auto& alternate=npcAt<U32>(params,0x44);
    auto& flags=npcAt<U16>(params,0x58);
    npcAt<float>(params,0x4c)=npcAt<float>(params,0x54)=1.f;
    flags=0x420;
    npcAt<Unk_Vec4>(params,0x70).m=_mm_setr_ps(0,0,0,1);
    if (npcAt<U64>(n,0xcd0)&0x40000000) {
        npcAt<U64>(n,0xcd0)&=~0x40000000ull;
        damage=alternate=10000;
        flags=0x460;
        aim=sub_086b5d0(n);
    } else if (npcAt<U8>(config,0)&0x40) {
        float base=character ? float(npcCall<U32>(npcAt<void*>(character,0x3e8),0xb8)) : 10000.f;
        float scale=1.f;
        if (auto data=LookupPointerOrDefault(0x75db66fd,nullptr)) {
            auto value=sub_0072880(&g_15198f8,npcAt<void*>(data,0x10));
            if (!(npcAt<U8>(n,0x494)&2)) scale=value;
        }
        damage=U32(I64(base*scale));
        flags|=0x40;
        aim=sub_086b5d0(n);
    } else {
        float modifier=0.f;
        bool direct=false;
        if (!(npcAt<U8>(config,0x28)&1)) {
            bool ready=sub_00af860(n);
            bool avoid=false;
            if (character) {
                if (npcAt<U8>(character,0x578)&1) {
                    auto source=npcCall<Locator>(item,0x728).m_pos;
                    avoid=npcCall<bool>((Process*)character,0x7d0,&source);
                }
                avoid=avoid || !npcAt<U32>(character,0x5a0) ||
                      (!ready && special && !(npcAt<U32>(config,0)&0x100));
                if (buddy) {
                    auto controllers=npcAt<void*>(npcAt<void*>(other,0x610),8);
                    avoid|=npcCall<bool>(npcAt<void*>(controllers,8),0x60);
                }
            } else avoid=player && !ready;
            if (npcAt<U8>(config,0)&0x80) direct=true;
            else if (avoid && (special || buddy)) flags|=0x80;
            else {
                auto local=local105(npcAt<BoundFrame>(n,0xd0).GetParentSpace(),aim);
                float rate=npcCall<float>(n,0xc78,target,&local,skill,&modifier);
                if (!(npcAt<U8>(n,0x494)&2) && !npcAt<U8>(GetCombatParams(n),0x15)) {
                    auto combat=GetCombatParams(n);
                    if (rate==0 && !npcAt<U8>(combat,0x16)) {
                        auto& count=npcAt<I32>(n,0xce8);
                        if (count>0) {
                            ++count;
                            if (!npcAt<U8>(skill,0x48)) return;
                        }
                        ++count;
                    }
                }
                direct=sub_01d4a80((Unk_FrameDivider*)((U8*)n+0x12c0),rate);
            }
        }
        auto seen=[](Character* actor) {
            Unk_Vec4 pos(npcAt<BoundFrame>(actor,0xd0).GetLocatorWs().m_pos.m+_mm_setr_ps(0,1,0,0));
            return sub_0748160(0,&pos,.5f);
        };
        if (special && !(npcAt<U64>(n,0xcd0)&(1ull<<46)) && !seen(n)) {
            npcAt<U8>(n,0xcd5)|=0x40;
            direct=false;
        }
        bool friendly=g_1645f10.sub_07ce520(npcAt<U8>(target,0x178),npcAt<U8>(n,0x178));
        bool adjust=!friendly && special && direct;
        bool hidden=!g_156fea9 && (npcAt<U8>(config,1)&4) && !seen(n);
        if (hidden) adjust=false;
        flags&=~0xc0;
        if (special || (buddy && !direct)) flags|=adjust ? 0x40 : 0x80;
        bool limited=false;
        U32 amount=npcCall<U32>(n,0xd58,target,adjust,&limited,modifier);
        if (hidden) amount=0;
        bool ally=npcAt<U8>(n,0x494)&2;
        bool allow=false;
        if (sub_0072e80(&g_15198f8)>0) {
            if (auto settings=g_15198f8.sub_0072830()) {
                if (auto table=npcAt<void*>(settings,ally ? 0x50 : 0x58)) {
                    auto entry=sub_0072e80(&g_15198f8)>0 ? npcAt<void*>(table,0) : nullptr;
                    if (sub_0072e80(&g_15198f8)>=2 && npcAt<void*>(table,8)) entry=npcAt<void*>(table,8);
                    allow=entry && npcAt<U8>(entry,0);
                }
            }
        }
        auto tuning=npcAt<void*>(skill,0x38);
        if (!allow) allow=npcAt<U8>(tuning,0x60);
        if (other && (npcAt<U8>(n,0x494)&2) && !seen(other) && !allow) amount=0;
        if (other && npcAt<U32>(other,0x1038)==0x507aebad) {
            float total=amount+npcAt<float>(tuning,0x68);
            if (total>npcCall<I32>(npcAt<void*>(other,0x3e8),0xb0)) amount=0;
        }
        auto delta=aim.m-npcCall<Unk_Vec4>(n,0x9a0).m;
        Unk_Vec4 direction(UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),_mm_setzero_ps()));
        auto component=npcAt<void*>(n,0xf60);
        if ((!component || !npcCall<bool>(component,0x40,0)) && (hidden || !direct)) {
            Process* replacement=nullptr;
            if (special && sub_0c6f700()>.5f && character && npcAt<U8>(character,0x2d44)) {
                U8 index=rand()%npcAt<U8>(character,0x2d44);
                if (index<npcAt<U8>(character,0x2d44)) {
                    auto h=npcAt<Unk_ProcessHandle>(character,0x2d48+16*index);
                    replacement=Unk_ProcessFromHandle(h);
                }
            }
            if (replacement) {
                target=replacement;
                aim=npcAt<BoundFrame>(replacement,0xd0).GetLocatorWs().m_pos;
            } else aim=sub_00ae700(n,direction,aim);
        }
        if (limited) flags|=0x2000;
        damage=amount;
        alternate=npcAt<U32>(skill,0x1c);
        if (special && adjust) {
            U32 joint=sub_0c6f700()>.5f ? 0x3411880a : 0x879756d8;
            auto sys=sub_07e3df0((NdGameObject*)character);
            auto index=FindPointIndexById((const Unk_AttachSystem*)sub_07e3df0((NdGameObject*)character),joint);
            aim=GetLocator(sys,index).m_pos;
        }
    }
    npcAt<Unk_ProcessHandle>(params,0x30)=NpcOwner105(target).handle;
    npcAt<Unk_Vec4>(params,0)=aim;
    flags=((flags&0xfad5)|0x22)&0xfae7;
    flags|=(npcAt<U32>(config,0)>>5)&16;
    npcCall<void>(item,0x6d0,0,params);
    npcCall<void>(npcCall<void*>(npcAt<void*>(n,0x610),0x40),0xc8);
    npcAt<U32>(n,0x5b0)=now;
    ++npcAt<U32>(n,0x5ac);
    npcAt<U8>(n,0xcd2)&=~0x40;
}

void OnDeath(Unk_NpcManager*,Process*);
void sub_0871fc0(Unk_NavCharacter*);
void sub_00c4b10(Character*);
bool sub_0908d70(RigidBody*,U32);
void sub_0a7f2f0(Process*,const char*,...);
void ignoreRagdoll105(void*,void*) asm("_ZN15Unk_PropControl16SetRagdollIgnoreEP15Unk_JointedBody");
extern U8 g_158ac60[];

// @func 0x000bc1a0
void sub_00bc1a0(Unk_Npc* npc)
{
    auto n=(Character*)npc;
    auto self=(Process*)npc;
    auto nav=(Unk_NavCharacter*)npc;
    sub_00b2950(n);
    {
        Unk_ScopedProcessWriteLock lock("",0,"");
        Unk_NpcManagerAccessB access;
        OnDeath(access.m_pMgr,self);
        if (Unk_TypeRecordIsA(self->field_38,&g_15790d0) && npcCall<bool>(g_156a488,0x50)) {
            bool last=true;
            for (U32 i=0;i<npcAt<U32>(access.m_pMgr,0);++i) {
                auto snap=snapshot105(sub_00d1380(access.m_pMgr,i),sub_00c6a30);
                RECON_ASSERT(snap,"pNpcSnapshot",NPC105_FILE,"OnDeath",0x319e);
                if (npcAt<U32>(snap,0x20)!=npcAt<U32>(n,0xa8) && !(npcAt<U8>(snap,0x655)&8) &&
                    npcAt<U8>(snap,0x7cf)) last=false;
            }
            if (last) {
                NpcAndNearestAlly selector(0,nullptr,true,0,0);
                sub_00173a0(g_1565d90,0xb609b4cb,&selector,nullptr,nullptr);
            }
        }
    }
    if (npcAt<U32>(n,0x4384)!=0xc04c8efa) {
        auto pos=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;
        sub_01d0bb0(0xb128f221,&pos,self,0,1.f);
    }
    auto& flags=npcAt<U64>(n,0xcd0);
    if (!(flags&(1ull<<60))) {
        if (I32(npcAt<U32>(g_156a480,0x58)-npcAt<U32>(n,0xe70))<=30) flags|=1ull<<61;
        Unk_ScopedProcessWriteLock lock("",0,"");
        auto sender=NpcOwner105(self).handle;
        bool net=g_15dee08[0x32];
        auto h=npcAt<Unk_ProcessHandle>(n,0xe90);
        auto receiver=NpcOwner105(Unk_ProcessFromHandle(h)).handle;
        U32 off=net ? 0x4380 : 0x3b8;
        Unk_BoxedValue result,empty[3]={};
        Unk_BoxedValue value={npcAt<U32>(n,off),0,net ? 2u : 3u};
        sub_0a71ca0(&result,sender.m_pRec,sender.m_id,0x70e1adcc,receiver.m_pRec,receiver.m_id,
                    &value,empty,empty+1,empty+2);
        Unk_BoxedValue actor={npcAt<U32>(n,0xa8),0,3};
        value.m_value=npcAt<U32>(n,off);
        sub_0777390(&g_1642b90,0xa0588672,&actor,&value,empty,empty+1);
    }
    auto controllers=npcAt<void*>(n,0x610);
    for (U32 i=24;i<=28;++i)
        if (auto c=getController105(controllers,i)) npcCall<void>(c,0x30);
    sub_076ec60((Unk_SsAction*)((U8*)n+0x1298));
    if (auto layer=sub_09f9d20(sub_07dcc00((NdGameObject*)n),0x2dcf3713))
        sub_09f5120(layer, 0.f, .1f, 1);
    sub_0871fc0(nav);
    if (npcAt<void*>(sub_09f88d0(sub_07dcc00((NdGameObject*)n)),8)) {
        auto value=((Unk_AnimData*)sub_07dea90(self))->GetStateB(0);
        ((Unk_AnimData*)sub_07dea90(self))->SetStateB(0,U8(value)|2);
    }
    if (npcCall<bool>(n,0xe30)) {
        Unk_CameraStartInfo start;
        start.m_hTarget=NpcOwner105(self).handle;
        auto manager=sub_0748060(0);
        auto config=(const Unk_CameraConfig*)g_158ac60;
        Unk_CameraBlend blend;
        blend.m_time.m_value=600;
        blend.m_curve=2;
        sub_0749c20(manager,&config,&blend,&start);
    }
    if ((npcAt<U32>(npcConfig(n),0)&0x400000) && !g_15761d0[0x98]) {
        Unk_BoxedValue result,args[4]={};
        sub_0a71ca0(&result,nullptr,0,0x17ee2ac8,g_164a9c8.m_pRec,g_164a9c8.m_id,args,args+1,args+2,args+3);
    }
    auto& composite=npcAt<Composite939*>(n,0x210);
    auto& props=npcAt<void*>(n,0xf28);
    if (composite && npcAt<void*>(composite,0x78) && npcAt<U32>(composite,0x2c)) {
        auto body=npcAt<void*>(npcAt<void*>(composite,0x78),0);
        if (body && props) ignoreRagdoll105(props,body);
    }
    npcAt<Unk_ProcessHandle>(n,0x1070)={};
    if (!g_15761d0[0xaa]) sub_00bd0e0(n,false);
    if (auto slot=npcAt<void*>(npcAt<void*>(controllers,8),0x98)) npcCall<void>(slot,0x98);
    if (!(npcAt<U16>(n,0xcd8)&0x4000)) sub_00c4b10(n);
    if (auto mod=sub_0a0d160(npcCall<Unk_JointModifiers*>(n,0x308),4)) npcCall<void>(mod,0x48);
    if (auto control=props) {
        Unk_ScopedProcessWriteLock lock("",0,"");
        U32 total=npcAt<U32>(control,0x38);
        for (U32 i=0;i<total;++i) {
            auto def=propDef105(control,i);
            if (!def || (npcAt<U32>(def,0x28)|2)!=7) continue;
            auto obj=propAt105(control,i);
            if (obj && npcCall<RigidBody*>(obj,0x658)) sub_0908d70(npcCall<RigidBody*>(obj,0x658),0);
        }
    }
    if (composite && !sub_091c500(composite,0)) sub_0a7f2f0(self,"Out of physics bodies");
    if (auto spawner=npcCall<void*>(n,0x138)) npcAt<U16>(spawner,0x50)|=0x8004;
    if (npcCall<bool>(n,0x798) && !sub_0871e70(nav) &&
        !npcCall<bool>(npcAt<void*>(npcAt<void*>(controllers,8),0x18),0x60))
        sub_07bfbe0(.2f,n,true,0);
    Unk_ScopedProcessWriteLock lock("",0,"");
    if ((flags&0x180)==0x80) {
        FactEntry entries[16];
        FactDictionary facts={entries,16,0};
        Unk_BoxedValue value={npcAt<U32>(n,0x4384),0,3};
        FactEntry entry(0x733d2dc2,value);
        sub_0007480(&facts,&entry);
        NpcAndNearestAlly selector(n,16,0,0);
        sub_00173a0(g_1565d90,0xbe04f4fb,&selector,&facts,nullptr);
    }
    if (npcAt<U8>(n,0x494)&2) {
        Unk_BoxedValue result,args[4]={};
        args[0]={npcAt<U32>(n,0x30),0,3};
        auto h=NpcOwner105((Process*)GetPlayer(0)).handle;
        sub_0a71ca0(&result,nullptr,0,0x09e6a697,h.m_pRec,h.m_id,args,args+1,args+2,args+3);
    }
    for (I32 off=0xeb8;off<=0xec0;off+=8) {
        auto& group=npcAt<void*>(n,off);
        if (group) {
            npcCall<void>(group,0x48,n);
            group=nullptr;
        }
    }
    auto h=npcAt<Unk_ProcessHandle>(n,0xc98);
    if (auto owner=Unk_ProcessFromHandle(h)) {
        auto component=(Unk_05afd30*)((U64)owner+npcAt<I64>(n,0xca8));
        if (component) RemoveNpc(component,self);
    }
}

class ProcessRagdoll;
bool sub_00475b0(const Unk_NetAttack*,ProcessRagdoll*,const void*);
bool sub_05edb80(Process*);
void sub_03eb5a0(void*,U32,U32);
bool sub_04f56a0(void*,Process*,Process*,bool);
extern Unk_TypeRecord g_1578598;

// @func 0x000a4fd0 sym=_Z11sub_00a4fd0P9CharacterPK9Unk_Event
void sub_00a4fd0(Character* n,const Unk_Event* event)
{
    bool wasDead=npcCall<bool>(n,0x6c0);
    auto attack=sub_003dd90(event);
    if (!attack) {
        sub_0c84610(3);
        sub_0c84640("Npc '%s' got an attack even with no attack info\n","");
        return;
    }
    auto& flags=npcAt<U64>(n,0xcd0);
    auto accepted=[&](){return (attack->field_878&4) || (flags&0x4000);};
    if (g_15dee08[0x32] && !accepted()) return;
    bool ranged=attack->m_kind==0;
    bool melee=attack->m_kind==1;
    bool explosion=attack->m_kind==2;
    auto self=(Process*)n;
    auto net=(NetCharacter*)n;
    if (wasDead && g_15761d0[0xf1]) {
        if (auto component=npcAt<void*>(n,0x2d8)) npcCall<void>(component,0x40,n,attack,0);
    }
    auto explosive=[&]() {
        auto info=LookupPointer(npcAt<U32>(attack,0x87c));
        return info && npcAt<U8>(info,0x18);
    };
    if (wasDead) {
        if (attack->m_kind!=1) {
            if (npcCall<void*>(n,0x780) && npcAt<void*>(n,0x1008))
                sub_00475b0(attack,(ProcessRagdoll*)n,npcAt<void*>(n,0x1008));
            return;
        }
    } else if (attack->m_kind==5 || (attack->m_kind==2 && explosive())) {
        Unk_BoxedValue actor={npcAt<U32>(n,0xa8),0,3},empty[3]={};
        sub_0777390(&g_1642b90,0x72e483dc,&actor,empty,empty+1,empty+2);
    }
    auto attacker=[&](){return Unk_ProcessFromHandle(attack->m_attackerRec,attack->m_attackerId);};
    auto source=attacker();
    auto player=sub_049c950(source);
    if (melee && player && g_15dee08[0x32]) {
        auto hp=npcAt<void*>(player,0x3e8);
        if (hp && g_151dbf8.sub_038d380(0x65e2fdaf,NpcOwner105(player).handle,nullptr)) {
            I32 amount=g_151dbf8.sub_038d710(0x65e2fdaf,NpcOwner105(player).handle,0,nullptr);
            RECON_ASSERT(amount>0,"healthToAdd > 0",NPC105_FILE,"HandleAttackEvent",0x1159);
            I32 current=npcCall<I32>(hp,0xb0)+amount;
            I32 cap=npcCall<I32>(hp,0xb8);
            npcCall<void>(hp,0x50,current>cap ? cap : current);
            sub_0436630(player,nullptr);
        }
    }
    Unk_ArmorDamageList list;
    sub_00a26a0(n,attack,&list);
    auto& health=npcAt<void*>(n,0x3e8);
    if (player && attack->m_damage && npcCall<I32>(health,0x128,false)!=2) {
        auto record=g_1512a18+0x43a0ull*npcAt<U32>(player,0x27d4);
        sub_04b92d0(record,net,!list.field_00,ranged && (attack->field_9b4&1));
    }
    if (npcCall<bool>(health,0x20,list.field_00) && attack->m_kind==1)
        flags=(flags&~0x80ull)|((attack->field_889&1)<<7);
    if (g_15dee08[0x32] && source && (flags&0x4000)) {
        auto entry=sub_03f5870(g_15d5d40,npcAt<U32>(n,0xa8));
        auto tracker=sub_03f4800(g_15d5d40,source);
        if (entry && tracker) sub_03eb5a0((void*)entry,npcCall<U32>(tracker,0),attack->m_damage);
    }
    if (!wasDead && ranged && player && (attack->field_878&4) &&
        (attack->m_sourceWeaponId==0x31826fe5 || attack->m_sourceWeaponId==0xc316475b))
        sub_04f4bd0(g_15eed78,1,0x8a247756,0);
    bool state=sub_05edb80(self);
    npcCall<void>(n,0xe10,attack,&list);
    if (ranged && g_15dee08[0x32] && ((attack->field_878&4) || ((flags&0x4000) && npcCall<bool>(n,0x6c0))))
        sub_042f700(attack,net);
    if (melee && g_15dee08[0x32] && ((attack->field_878&4) || ((flags&0x4000) && npcCall<bool>(n,0x6c0))))
        sub_041a2c0(attack,net);
    bool critical=ranged && (attack->field_9b4&1);
    if (ranged && sub_04f56a0(g_15eed78,self,player,wasDead) &&
        npcAt<U32>(attack,0x8e0)!=4 && !(attack->field_9b4&0x200))
        sub_04f57e0(g_15eed78,attack->m_sourceWeaponId,critical);
    auto facts=(FactDictionary*)((U8*)n+0xcb0);
    auto set=[&](U32 key,U32 value,U32 type) {
        Unk_BoxedValue v={value,0,type};
        FactEntry entry(key,v);
        sub_0007480(facts,&entry);
    };
    set(0xe153ff2b,attack->m_sourceWeaponId,3);
    set(0xeab6dd75,attack->m_kind,3);
    set(0x2d088d60,critical,1);
    auto notify=[&](U32 message,bool killed) {
        auto receiver=NpcOwner105(attacker()).handle;
        Unk_BoxedValue args[4]={},result;
        sub_0becb20((BoxedValue*)args,NpcOwner105(self).handle);
        if (killed) args[1]={U32(attack->m_kind),0,3};
        else args[1]={ranged ? npcAt<U32>(attack,0x8e0) : 0u,0,2};
        sub_0a71ca0(&result,nullptr,0,message,receiver.m_pRec,receiver.m_id,args,args+1,args+2,args+3);
    };
    notify(0xca7454ab,false);
    if (npcCall<bool>(n,0x6c0)) {
        bool special=ranged && !attack->m_kind && npcAt<U32>(attack,0x8e0)==3;
        auto id=attack->m_sourceWeaponId;
        bool alternate=false;
        if (special || id==0x86745f61 || id==0xb7bfac29 || id==0xd78936b6 || id==0x737a2c05)
            alternate=npcCall<bool>(n,0xd78,attack);
        if (critical || special) npcCall<void>(n,0xd80,attack);
        if (!wasDead) {
            npcAt<U32>(n,0x4388)=npcNow(n);
            U32 reason=0;
            if (attack->m_kind==2) reason=explosive() ? 0x8e908691 : 0xc04c8efa;
            else if (!attack->m_kind) {
                if (npcAt<U32>(attack,0x8e0)==3) reason=0xb708d1b7;
                else if (attack->field_9b4&0x20) reason=0x3df1adf8;
                else if (attack->field_9b4&1) reason=0xc0272ce5;
                else reason=alternate ? 0xb13cf8bf : 0xe3c982a3;
            } else if (attack->m_kind==1) {
                switch (npcAt<U32>(attack,0x87c)) {
                case 0x80bf7188: case 0x900bd487: case 0xac2a02f3:
                case 0xbf1d0d72: case 0xf596f2e9: case 0x1405179d:
                    reason=0x9719bbdd;
                    break;
                default:
                    if (attack->field_889&8) reason=0x893f2eb7;
                    else if (attack->m_sourceWeaponId && attack->m_sourceWeaponId!=0x49d93e76) reason=0x974baed3;
                    else reason=0xb3f0d23e;
                }
            }
            npcAt<U32>(n,0x4384)=reason;
            npcAt<U32>(n,0x4390)=attack->m_sourceWeaponId;
        }
        if (Unk_TypeRecordIsA(self->field_38,&g_15790d0)) {
            auto sender=Unk_ProcessFromHandle(event->m_senderRec,event->m_senderPid);
            if (sender && Unk_TypeRecordIsA(sender->field_38,&g_1578598)) {
                auto actor=Unk_ProcessFromHandle(event->m_senderRec,event->m_senderPid);
                NpcAndNearestAlly selector(0,(Character*)actor,false,0,0);
                sub_00173a0(g_1565d90,0xd7661742,&selector,nullptr,nullptr);
            }
        }
        bool scoped=sub_06c49d0(attack->m_sourceWeaponId,(const Unk_WeaponUpgrades*)((U8*)attack+0x858));
        if (source) {
            bool fromPlayer=npcAt<U32>(source,0x30)==0xa5a63e9b;
            if (fromPlayer && critical) {
                auto sender=NpcOwner105(GetContextProcess()).handle;
                Unk_Event message;
                sub_00134e0(&message,0x13011b9c,sender.m_pRec,sender.m_id);
                auto push=[&](U64 value,U32 type) {
                    RECON_ASSERT(message.m_numParams<64,"m_numParams < kMaxFixedParams",
                                 "../../shared/src\\ndlib/process/event.h","PushParam",0xb8);
                    message.m_params[message.m_numParams++]={value,0,type};
                };
                push(0x203a0b28,3);
                push(0x7f7fffff,6);
                push(0x7f7fffff,6);
                push(0,3);
                push(U64(scoped)<<47,5);
                push(0xffffffff,3);
                push(1,1);
                sub_0a72050(&message,(Process*)GetPlayer(0),false);
                sub_0a72680(&message);
            }
            notify(0x463230c3,true);
            npcAt<U32>(n,0x3b8)=0;
            if (g_15dee08[0x32]) {
                if (explosion && accepted()) SendNetEventAttackExplosion(attack,self,nullptr);
                if (sub_03f3780(g_15d5d40)) {
                    if (auto tracker=sub_03f4800(g_15d5d40,source)) npcAt<U32>(n,0x4380)=npcCall<U32>(tracker,0);
                    sub_042e350(attack,n);
                    flags|=0x8000;
                }
            } else npcAt<U32>(n,0x3b8)=npcAt<U32>(source,0xa8);
            if (!wasDead && fromPlayer && (attack->field_878&4)) {
                if (state && critical) sub_04f4bd0(g_15eed78,1,0x86a476b3,0);
                npcCall<void>(n,0xc70,attack);
            }
        } else if (g_15dee08[0x32] && sub_03f3780(g_15d5d40)) {
            sub_042e350(attack,n);
            flags|=0x8000;
        }
    }
    sub_0a7db10(self);
}

void setupSpawn105(void*,Unk_SpawnInfo_14ed1f0*) asm("_ZN12NpcSpawnInfo5SetupEP21Unk_SpawnInfo_14ed1f0");
U8 spawnFaction105(void*,Unk_ProcessSpawnInfo*) asm("_ZN12NpcSpawnInfo11sub_01a7820EP20Unk_ProcessSpawnInfo");
bool sub_0062bb0(U8);
U8 sub_0062a80();
U8 sub_0062a90();
void behaviorPoolCtor105(void*,U32) asm("_ZN17BehaviorAllocatorC2Ej");
void treeCtor105(void*) asm("_ZN12BehaviorTreeC2Ev");
void rayCasterCtor105(void*) asm("_ZN15Unk_RayCaster20C2Ev");
extern U8 g_14804c0[],g_14804d8[],g_1496980[],g_1496998[];
struct Unk_01b0d50;
void sub_01b0d50(Unk_01b0d50*);
void accuracyCtor105(void*) asm("_ZN15Unk_NpcAccuracyC2Ev");
void propCtor105(void*) asm("_ZN11Unk_1495080C2Ev");
void sub_01a2f50(void*);
void meleeInit105(void*) asm("_ZN16Unk_MeleeHistory4InitEv");
void initAccuracy105(void*,Process*) asm("_ZN15Unk_NpcAccuracy11sub_01d1b80EP7Process");
void sub_01ac0d0(Unk_BuddyParts*);
void sub_01ac160(Unk_BuddyParts*);
struct Unk_1a9020;
struct Unk_1a9040_src;
const Unk_1a9040_src* spawnMemory105(const void*) asm("_ZNK12NpcSpawnInfo11sub_01a8fa0Ev");
void sub_01a9040(Unk_1a9020*,const Unk_1a9040_src*);
bool sub_00d1660(Unk_NpcManager*,Process*);
const U32* spawnArchetype105(void*) asm("_ZN12NpcSpawnInfo11sub_01a78a0Ev");
bool sub_008e840(U32*,StringId32);
I32 sub_0092e60(Character*,Unk_ProcessSpawnInfo*);
bool initProps105(void*,Process*,const Unk_SpawnInfo_14ed1f0*,I32) asm("_ZN15Unk_PropControl4InitEP7ProcessPK21Unk_SpawnInfo_14ed1f0i");
void sub_07fde00(Unk_07fde00*,U32,bool);
void sub_07e27c0(NdGameObject*,bool);
void sub_0219f20(Unk_AiKnowledge*,Character*,const Unk_AiKnowledgeParams*);
void initAppraiser105(void*,Unk_ProcessSpawnInfo*,Character*) asm("_ZN19Unk_TargetAppraiser4InitEP20Unk_ProcessSpawnInfoP9Character");

void skillTable105(void*,Unk_Npc*) asm("_ZN14Unk_SkillTableC2EP7Unk_Npc");
void* sub_09f9630(void*);
float sub_0104b10();
bool sub_037cd90();
bool sub_01a30c0(void*,Character*);
bool noiseInit105(void*,Process*) asm("_ZN13Unk_NoiseRays11sub_01d0e20EP7Process");
void propSetup105(void*) asm("_ZN15Unk_PropControl11sub_07a8840Ev");
U32 sub_06c11b0(void*);
U32 sub_01bdfd0(U32);
void shootCtor105(void*) asm("_ZN17Unk_ShootingLogicC2Ev");
extern U8 g_1494b70[];
void sub_0246c10(Unk_2469a0*,bool);
void* sub_045a0d0(U32);
U16 sub_045a500(const U32*);
U32 meleeSetup105(void*,Process*) asm("_ZN24Unk_MeleeInteractControl6vf_108EP7Process");
void RemoveLimboNpcsByUserId(Unk_NpcManager*,U32);

// @func 0x000969d0 sym=_Z11sub_00969d0P9CharacterP20Unk_ProcessSpawnInfo
I32 sub_00969d0(Character* n,Unk_ProcessSpawnInfo* info)
{
    auto data=(U8*)n;
    auto self=(Process*)n;
    auto obj=(NdGameObject*)n;
    auto spawn=(Unk_SpawnInfo_14ed1f0*)info;
    auto boolean=[&](U32 key,bool fallback) {
        char value=fallback;
        return info->vf_08(key,&value)!=0;
    };
    auto scalar=[&](U32 key,float fallback){return npcCall<float>(info,0x18,key,&fallback);};
    auto& flags=npcAt<U64>(n,0xcd0);
    auto& extra=npcAt<U16>(n,0xcd8);
    auto& faction=data[0x178];
    const U32 unset=0xc0000000;
    data[0x43]|=2;
    data[0xce0]=0;
    npcAt<U32>(n,0x42a8)=unset;
    npcAt<float>(n,0xe80)=1.f;
    npcAt<U32>(n,0x4394)=unset;
    npcAt<Unk_ProcessHandle>(n,0x4398)={};
    extra&=0xfedf;
    flags&=~1ull;
    npcAt<U32>(n,0xf9c)=unset;
    npcAt<U32>(n,0xf98)=npcNow(n);
    npcAt<U32>(n,0xf08)=unset;
    npcAt<U32>(n,0xce8)=0;
    npcAt<U32>(n,0xfb8)=unset;
    npcAt<U32>(n,0x10d8)=unset;
    npcAt<float>(n,0xb30)=sub_0c6f700()*.5f+.25f;
    npcAt<U32>(n,0x10dc)=unset;
    npcAt<U64>(n,0x10e0)=0;
    flags&=0xe9bfffffffffffffull;
    npcAt<U32>(n,0x10d0)=npcNow(n);
    npcAt<U32>(n,0x490)=4;
    npcAt<U32>(n,0xc10)=npcAt<U32>(n,0xc90)=unset;
    npcAt<float>(n,0x1110)=npcAt<float>(n,0x1114)=1.f;
    npcAt<U32>(n,0xfb4)=npcAt<U32>(n,0xc94)=unset;
    npcAt<Unk_Vec4>(n,0xfa4).m=_mm_set1_ps(-2.f);
    sub_0898520(data+0x42b8,nullptr);
    npcAt<U32>(n,0x42bc)=0;
    data[0x42c0]=data[0x42c1]=0;
    npcAt<U32>(n,0xcec)=0;
    data[0x43a8]=boolean(0xfb9b7a49,false);
    data[0x43a9]=boolean(0x89ea759e,false);
    float x=scalar(0xda66966d,0);
    float y=scalar(0xdea78bda,.25f);
    float z=scalar(0xd3e4ad03,0);
    npcAt<Unk_Vec4>(n,0x43b0).m=_mm_setr_ps(x,y,z,y);
    npcAt<U64>(n,0x2ba8)=0x3f80000000000000ull;
    flags&=0xfed3ffffffffffffull;
    extra|=0x40c;
    npcAt<U32>(n,0xccc)=0;
    npcAt<void*>(n,0x3e50)=nullptr;
    data[0x10e8]=0;
    __builtin_memset(data+0x2b88,0,32);
    npcAt<Unk_Vec4>(n,0x4278).m=_mm_set1_ps(-1.f);
    auto settings=(U8*)::operator new(0x9e0);
    sub_0bee270((ResolvedLook*)(settings+0x98));
    npcAt<U64>(settings,0x770)=0;
    npcAt<I32>(settings,0x778)=-1;
    settings[0x77c]=sub_0062b40();
    npcAt<U32>(settings,0x780)=0;
    npcAt<Unk_Vec4>(settings,0x790).m=_mm_setzero_ps();
    npcAt<Unk_Vec4>(settings,0x7a0).m=_mm_setr_ps(0,0,0,1);
    npcAt<U64>(settings,0x7b0)=0;
    clearSpawnZone105(settings+0x7c0);
    npcAt<Unk_ProcessHandle>(settings,0x858)={};
    new (settings+0x870) BoundFrame;
    npcAt<Unk_ProcessHandle>(settings,0x8d0)={};
    for (I32 i=0;i<4;++i) settings[0x910+0x40*i]&=~1;
    __builtin_memset(settings,0,0x94);
    npcAt<U16>(settings,0x86)=0xffff;
    npcAt<I32>(settings,0x90)=-1;
    auto& current=npcAt<void*>(n,0xec8);
    current=settings;
    setupSpawn105(settings,spawn);
    U8 initialFaction=spawnFaction105(current,info);
    if (initialFaction!=0xff) npcCall<void>(n,0x3b8,initialFaction);
    RECON_ASSERT(sub_0062bb0(faction),"ValidateFactionId(GetFactionId())",NPC105_FILE,"Init",0x21e);
    bool buddy=faction==sub_0062a80() || faction==sub_0062a90() || faction==sub_0062a50();
    data[0x494]=(data[0x494]&~2)|(buddy ? 2 : 0);
    for (I32 i=0;i<8;++i) npcAt<U32>(n,0x4288+4*i)=unset;
    flags&=0xdffd5fffffffffffull;
    npcAt<float>(n,0x12dc)=npcAt<float>(n,0x12e0)=4.f;
    __builtin_memset(data+0xeb8,0,16);
    npcAt<U32>(n,0x12cc)=unset;
    npcAt<U32>(n,0x4384)=0;
    npcAt<U32>(n,0x4388)=0x70000000;
    npcAt<U32>(n,0x438c)=npcAt<U32>(n,0xfbc)=unset;
    npcAt<U32>(n,0x4390)=0;
    npcAt<U32>(n,0xe70)=npcAt<U32>(g_156a480,0x58);
    npcAt<U64>(n,0x10a0)=0;
    __builtin_memset(data+0x29c0,0,0x6c);
    npcAt<float>(n,0x12d0)=npcAt<float>(n,0x12d4)=-__FLT_MAX__;
    npcAt<U32>(n,0x12d8)=0;
    auto allocate=[&](I32 off,U32 size,void (*ctor)(void*)) {
        auto p=::operator new(size);
        ctor(p);
        npcAt<void*>(n,off)=p;
    };
    auto pool=::operator new(0x18);
    behaviorPoolCtor105(pool,0x800);
    npcAt<void*>(n,0xef8)=pool;
    allocate(0xf00,0x38,treeCtor105);
    allocate(0xf38,0x18,rayCasterCtor105);
    npcAt<Unk_AiKnowledge*>(n,0xf40)=new Unk_AiKnowledge;
    auto request=[&](bool small) {
        auto p=(U8*)::operator new(small ? 0x60 : 0xc0);
        npcAt<void*>(p,0)=(small ? g_14804d8 : g_14804c0)+16;
        npcAt<U64>(p,8)=0;
        npcAt<Unk_ProcessHandle>(p,0x10)=NpcOwner105(self).handle;
        I32 offset=small ? 0x2c : 0x90;
        npcAt<U32>(p,offset)=unset;
        p[offset+4]=0;
        sub_076e9c0((Unk_SsAction*)(p+(small ? 0x38 : 0x98)));
        __builtin_memset(p+0x20,0,offset-0x20);
        npcAt<void*>(p,0)=(small ? g_1496998 : g_1496980)+16;
        return p;
    };
    npcAt<void*>(n,0xf88)=request(false);
    npcAt<void*>(n,0xf90)=request(true);
    npcAt<Dismemberment*>(n,0xf80)=new Dismemberment(self,nullptr);
    allocate(0xf30,0xa0,[](void* p){sub_01b0d50((Unk_01b0d50*)p);});
    allocate(0xf50,0x60,accuracyCtor105);
    allocate(0xf28,0x60,propCtor105);
    allocate(0xf18,0x868,sub_01a2f50);
    allocate(0xf20,0x18,[](void* p){__builtin_memset(p,0,16);});
    npcAt<void*>(n,0xf68)=::operator new(0x104);
    meleeInit105(npcAt<void*>(n,0xf68));
    npcAt<void*>(n,0x10b0)=nullptr;
    flags&=~2ull;
    initAccuracy105(npcAt<void*>(n,0xf50),self);
    npcAt<U32>(n,0x4380)=npcAt<U32>(n,0x3b8)=0;
    auto config=npcConfig(n,0x303);
    if (data[0x494]&2) {
        auto parts=(Unk_BuddyParts*)::operator new(16);
        sub_01ac0d0(parts);
        npcAt<Unk_BuddyParts*>(n,0xf78)=parts;
        sub_01ac160(parts);
    }
    if (!spawn->field_88 && npcAt<U32>(current,0x98)) spawn->field_88=(U64)current+0x98;
    auto memory=spawnMemory105(current);
    if (memory) sub_01a9040((Unk_1a9020*)(data+0xad8),memory);
    if (g_15761d0[0x1d] || ((data[0x494]&2) && g_15761d0[0x1e]) ||
        (g_15761d0[0x1f] && g_1645f10.sub_07ce550(faction,sub_0062b50(0)))) return 0xcf10000;
    flags=(flags&~0x40000ull)|(U64(boolean(0x7fcbad70,true))<<18);
    extra=(extra&~0x800)|(boolean(0xddfa8b2b,true)<<11);
    if (!npcAt<U32>(spawn105(n,0x300),0x60)) return 0xcf60003;
    if (!sub_00d1660(Unk_NpcManagerAccessB().m_pMgr,self)) {
        sub_0c84610(3);
        sub_0c84640("YOU'RE SPAWNING TOO MANY NPCS! Only allowed %d NPCs, please spawn fewer or learn about limbo.\n",8);
        sub_0a7f2f0(self,"YOU'RE SPAWNING TOO MANY NPCS! Only allowed %d NPCs, please spawn fewer or learn about limbo.",8);
        return 0xcf10000;
    }
    auto& q=npcAt<Unk_Vec4>(info->field_20,0x10).m;
    q=_mm_blend_ps(q,_mm_setzero_ps(),5);
    q*=UnkV_RsqrtNR(UnkV_Dot4(q,q));
    auto archetype=spawnArchetype105(spawn105(n,0x300));
    if (!archetype) {
        if (info->field_20) ((NdLocatableObject*)n)->sub_07cdd90(*(Locator*)info->field_20);
        spawn105(n);
        sub_0a7f2f0(self,"Archetype %s not found","");
        return 0xcf10000;
    }
    alignas(16) U8 arch[0x40];
    sub_0246ad0((Unk_2469a0*)arch,npcAt<U32>(spawn105(n,0x300),0xc),archetype);
    __builtin_memcpy(data+0x1030,arch,12);
    __builtin_memcpy(data+0x1040,arch+16,40);
    data[0x1068]=(data[0x1068]&~1)|(arch[0x38]&1);
    npcCall<void>(n,0xe00);
    auto style=npcCall<U32>(n,0xbf8);
    U32 index=0;
    if (sub_008e840(&index,npcAt<U32>(spawn105(n,0x300),4))) style=index;
    npcAt<U32>(n,0x940)=style;
    I32 result=sub_0092e60(n,info);
    if (result>0) return result;
    sub_00c43d0(n,npcAt<Unk_AnimOverlays*>(sub_07dcc00(obj),0x48));
    npcAt<U32>(n,0x144)=(npcAt<U32>(n,0x144)&~0x1000000)|(boolean(0x72156d9e,true)<<24);
    struct {bool duplicate; U32 id; Character* owner;} test={false,npcAt<U32>(n,0xa8),n};
    sub_0a7a750(&g_1769bb0,npcAt<Process*>(&g_1769bb0,0xe0),(Unk_ProcessWalkFn)sub_0099470,&test);
    if (test.duplicate) {
        sub_0a7f2f0(self,"Try to spawn NPC '%s' which already exists in game!","");
        return 0xcf10000;
    }
    if (auto props=npcAt<void*>(n,0xf28)) {
        initProps105(props,self,spawn,npcCall<void*>(n,0xd30) ? 8 : 4);
        npcCall<void>(n,0xe20,npcAt<void*>(n,0xf28));
    }
    if (auto skill=npcCall<void*>(n,0xd30)) {
        if (!npcAt<void*>(skill,0x38)) {
            sub_0a7f2f0(self,"No accuracy modifiers defined");
            return 0xcf10000;
        }
    }
    if (!memory) {
        spawn105(n);
        sub_0a7f2f0(self,"ai-mem-config '%s' not found","");
        return 0xcf10000;
    }
    auto hp=npcCall<void*>(n,0x370);
    if (npcAt<U32>(spawn105(n,0x300),0x3c)) npcCall<void>(hp,0x40,npcAt<U32>(spawn105(n,0x300),0x3c));
    auto tuning=LookupPointer(0xd1c44138);
    if (tuning && boolean(0xab553bf0,true)) npcCall<void>(hp,0x68,npcAt<float>(tuning,0x14));
    npcAt<U32>(current,0x3c)=npcCall<U32>(hp,0x50);
    if (!sub_07dcc00(obj)) return 0xcf60002;
    npcCall<void>(n,0xc8,npcAt<Process*>(&g_1769bb0,0xe0));
    auto region=(Unk_07fde00*)::operator new(0x40);
    sub_07fde00(region,npcCall<U32>(n,0x460),true);
    sub_07dea80(obj,region);
    auto target=new Unk_Targetable(self);
    sub_07e27a0(obj,target);
    result=sub_0099490(n,target);
    if (result>0) return result;
    npcAt<U8>(target,0x318)=(npcAt<U8>(target,0x318)&~2)|(boolean(0x38ea08a8,false)<<1);
    sub_07e0830(obj,3);
    sub_0bee180((Unk_NdGameObject*)n);
    auto& frame=npcAt<BoundFrame>(n,0xd0);
    npcAt<Unk_Vec4>(n,0x1100)=frame.GetLocatorWs().m_pos;
    if (auto caster=npcAt<void*>(n,0xf38)) npcCall<void>(caster,0);
    if (auto knowledge=npcAt<Unk_AiKnowledge*>(n,0xf40)) {
        Unk_AiKnowledgeParams params;
        npcCall<void>(n,0xdf0,&params);
        sub_0219f20(knowledge,n,&params);
    }
    auto appraiser=::operator new(0x38);
    npcAt<U64>(appraiser,0)=npcAt<U64>(appraiser,8)=0;
    npcAt<U32>(appraiser,0x24)=0;
    npcAt<void*>(n,0xf48)=appraiser;
    initAppraiser105(appraiser,info,n);
    if (g_1645f10.sub_07ce550(faction,sub_0062b50(0)) && !boolean(0xa57900a8,false)) sub_07e27c0(obj,true);
    auto zone=spawn105(n,0x300);
    float radius=npcAt<float>(zone,0x78);
    if (auto spawner=sub_07a0730(Unk_GetLevelMgr(),npcAt<U32>(zone,0x38))) zoneSpawner105(data+0x42d0,spawner,radius);
    else clearZone105(data+0x42d0);
    data[0xcd5]&=~0x10;
    auto& configFlags=npcAt<U32>(config,0);
    configFlags=(configFlags&~1)|(npcAt<U16>(spawn105(n,0x300),0x88)&1);
    configFlags=(configFlags&~0x4000)|((npcAt<U8>(spawn105(n,0x300),0x89)&1)<<14);
    configFlags=(configFlags&~0x8000)|(boolean(0x0f4dd247,false)<<15);
    configFlags=(configFlags&~0x10000)|(boolean(0x42de214b,false)<<16);
    configFlags=(configFlags&~0x400000)|((npcAt<U16>(spawn105(n,0x300),0x88)&0x80)<<15);
    U32 blend=npcAt<U32>(spawn105(n,0x300),0x10);
    if (!blend) blend=npcAt<U32>(spawn105(n,0x300),0xc);
    if (!sub_01b0eb0(&g_151a138,blend)) blend=npcCall<U32>(n,0xc08);
    sub_009a0c0(n,blend);
    if (auto control=npcAt<void*>(n,0x3e8)) {
        auto def=npcInfo(n);
        I32 level=npcAt<I32>(def,0x34);
        if (current && npcAt<I32>(current,0x90)>=0) level=npcAt<I32>(current,0x90);
        U32 params[20]={0,npcAt<U32>(def,0x3c),1,U32(level),0,U32(level),0,
            npcAt<U32>(def,0x40),npcAt<U32>(def,0x44),0,0,0,0x42c80000};
        npcCall<void>(control,0x10,params);
    }
    npcCall<void>(n,0x958);
    sub_009a1d0(self);
    npcAt<float>(config,0x74)=sub_0104ae0(.75f,1.25f);
    npcAt<float>(config,0x70)=sub_0104ae0(.25f,.5f);
    npcAt<float>(config,0x64)=sub_0104ae0(1.f,1.1f);
    U32 fallback=0;
    npcAt<U32>(config,0x94)=npcCall<U32>(info,0x20,0x3b5e6df3,&fallback);
    auto skills=::operator new(16);
    skillTable105(skills,(Unk_Npc*)n);
    npcAt<void*>(n,0xf10)=skills;
    if (auto anim=sub_07dcc00(obj)) {
        auto layer=sub_09f9630(anim);
        sub_0104b10();
        for (int i=0;i<6;++i) npcAt<float>(layer,0x98+i*4)=1.f;
    }
    if (npcAt<U16>(spawn105(n,0x300),0x88)&4) npcCall<void>(n,0xcb0);
    npcAt<U32>(npcConfig(n,0x303),0x5c)=npcNow(n);
    npcAt<U32>(npcConfig(n,0x303),0x60)=npcNow(n);
    flags|=0xc0;
    npcAt<Unk_Vec4>(n,0xc20).m=frame.GetLocatorWs().m_pos.m+_mm_set1_ps(1.f);
    flags&=~0x600ull;
    float navRadius=scalar(0x7e8c1423,0);
    if (navRadius>0) if (auto nav=sub_08681a0(n)) nav->sub_089e500(navRadius);
    if (auto nav=sub_08681a0(n)) {
        npcAt<U8>(nav,0x35)|=4;
        npcAt<U8>(nav,0x34)=initialFaction;
    }
    if (g_15dee08[0x32]) {
        auto list=npcAt<void*>(npcInfo(n),0x20);
        bool hasSkill=false;
        for (U32 i=0;i<npcAt<U32>(list,8);++i)
            if (npcAt<U32>(npcAt<void*>(list,0),24*i)==39) {hasSkill=true;break;}
        RECON_ASSERTF(hasSkill,"HasSkill(DC::kAiArchetypeSkillNet)",NPC105_FILE,"Init",0x39e,"Archetype %s doesn't have the net skill\n","");
        npcAt<U8>(npcConfig(n,0x303),0x24)|=0x80;
        bool host=sub_03f3780(g_15d5d40);
        flags=(flags&~0x4000ull)|(U64(host)<<14);
        data[0x5f1]=(data[0x5f1]&~4)|(host<<2);
        bool enabled=!g_15d5d40[0x59ec] && (!g_151f734[0xd4] || sub_037cd90());
        flags=(flags&~0x10ull)|(U64(enabled)<<4);
        auto spawner=npcAt<void*>(info,0x58);
        if (spawner && (npcAt<U16>(spawner,0x50)&0x1000) && sub_0418770(g_15dee08)==((npcAt<U16>(current,0x88)>>11)&1)) {
            RECON_ASSERTF(false,"false",NPC105_FILE,"Init",0x3a6,"Client trying to spawn NPC %s without Host event\n",npcAt<const char*>(spawner,0x20));
            return 0xcf10000;
        }
    } else {
        flags|=0x4000;
        data[0x5f1]|=4;
    }
    flags&=~0x8004ull;
    if (auto p=npcAt<void*>(n,0xf18)) sub_01a30c0(p,n);
    if (auto p=npcAt<void*>(n,0xf20)) noiseInit105(p,self);
    auto& props=npcAt<void*>(n,0xf28);
    if (props) {
        propSetup105(props);
        I32 count=npcAt<I32>(props,0x38);
        for (I32 i=0;i<count;++i) {
            auto item=propAt105(props,i);
            if (item && Unk_TypeRecordIsA(item->field_38,&g_16103b0))
                ((NdAttachableObject*)item)->sub_07d5010(sub_01bdfd0(sub_06c11b0(item)));
        }
        npcCall<void>(n,0xe28,props);
    }
    auto comp=::operator new(0x60);
    shootCtor105(comp);
    npcAt<void*>(comp,0)=g_1494b70+16;
    npcAt<U32>(comp,0x30)=npcAt<U32>(comp,0x40)=npcAt<U32>(comp,0x54)=0;
    npcAt<void*>(n,0xf60)=comp;
    auto& battle=npcAt<Unk_ProcessHandle>(n,0xe90);
    auto fromHandle=[](Unk_ProcessHandle h){return Unk_ProcessFromHandle(h);};
    if (npcAt<U32>(spawn105(n,0x300),0x48)) {
        if (auto manager=sub_0a7a3d0(&g_1769bb0,npcAt<U32>(spawn105(n,0x300),0x48)))
            battle=NpcOwner105(manager).handle;
        else {
            auto name=npcCall<const char*>(n,0x30);
            spawn105(n);
            sub_0776d40(&g_1642b90,"NPC %s unable to attach to battle-manager %s (not found)\n",name,"");
        }
    } else if ((npcAt<U16>(current,0x88)&0x1000) && npcAt<U32>(current,0x780)) {
        battle=NpcOwner105(sub_0a7a3d0(&g_1769bb0,npcAt<U32>(current,0x780))).handle;
    } else if (sub_0761d60()) {
        if (auto instance=sub_07624b0(sub_0761c10(),-1))
            battle=NpcOwner105(fromHandle(npcAt<Unk_ProcessHandle>(instance,0x28))).handle;
    }
    auto sender=NpcOwner105(self).handle;
    auto receiver=NpcOwner105(fromHandle(battle)).handle;
    Unk_BoxedValue empty[4]={};
    sub_0a72150(sender.m_pRec,sender.m_id,&g_176fe00,0xaede9c30,receiver.m_pRec,receiver.m_id,empty,empty+1,empty+2,empty+3);
    flags&=~0x2010000ull;
    U32 mode=0;
    if (npcCall<void*>(n,0xd30) || (props && propIndex105(props,4)!=-1)) {
        mode=npcCall<U32>(n,0xc00);
        auto id=npcAt<U32>(spawn105(n,0x300),8);
        if (id==0x7e045402) mode=0;
        if (id==0x47ada238) mode=1;
    }
    sub_009a6b0(n,mode);
    if (auto logic=npcAt<void*>(n,0xf60)) npcCall<void>(logic,0,n);
    npcAt<U64>(n,0x10b8)=0;
    if (boolean(0xb2b5562b,false)) data[0x5f0]&=~8;
    flags=(flags&~(1ull<<26))|(U64(boolean(0x3f9a9760,false))<<26);
    flags=(flags&~(1ull<<28))|(U64(boolean(0xb7a151a6,false))<<28);
    flags=(flags&~(1ull<<29))|(U64(boolean(0xfe005a42,false))<<29);
    flags=(flags&~(1ull<<36))|(U64(boolean(0xc456dde5,false))<<36);
    extra&=~0x1000;
    extra=(extra&~0x2000)|(boolean(0x5411ccd0,false)<<13);
    if (boolean(0x628c91b5,false)) {
        if (auto mods=npcCall<Unk_JointModifiers*>(n,0x308))
            if (auto mod=sub_0a0d160(mods,1)) npcCall<void>(mod,0xb0);
    }
    I32 defaultPriority=-1;
    I32 priority=npcCall<I32>(info,0x10,0x66286d34,&defaultPriority);
    if (priority>=0) {
        if (!sub_09f9d20(sub_07dcc00(obj),0x94bb3775)) sub_09f9c90(sub_07dcc00(obj),0x94bb3775);
        sub_09fb590(sub_07dcc00(obj),0x94bb3775,priority);
    }
    if (npcAt<U16>(current,0x88)&0x10) sub_009a790((Unk_NavCharacter*)n,.2f);
    sub_0246c10((Unk_2469a0*)(data+0x1030),boolean(0x734ea8d1,false));
    auto logic=npcAt<void*>(n,0xf60);
    npcAt<float>(n,0x2b80)=logic ? npcAt<float>(logic,0x28) : 1.f;
    npcAt<U32>(n,0x2b7c)=0;
    npcAt<float>(n,0x12e8)=npcAt<U16>(n,0xa8)*600.f/65535.f-300.f;
    __builtin_memset(data+0x12ec,0,20);
    if (auto body=npcCall<void*>(n,0x718)) {
        U32 ids[16],count=0;
        I32 num=npcCall<I32>(info,0x40,0x989d6764,ids,16,&count);
        U16 mask=0;
        for (I32 i=0;i<num;++i)
            if (auto item=sub_045a0d0(ids[i])) mask|=sub_045a500((const U32*)item);
        npcCall<void>(body,0x730,mask,0);
    }
    auto& first=npcAt<U32>(n,0xe84);
    auto& second=npcAt<U32>(n,0xe88);
    first=0;
    if (auto skill=npcCall<void*>(n,0xd30)) {
        first=npcAt<U32>(skill,0x68);
        second=npcAt<U32>(skill,0x6c);
    }
    first=npcCall<U32>(info,0x20,0xead0bcd2,&first);
    second=npcCall<U32>(info,0x20,0xa3cd7039,&second);
    meleeSetup105(data+0x4438,self);
    if (npcAt<U16>(current,0x88)&0x1000) sub_009aac0(n,(U8*)current+0x770);
    else extra|=2;
    for (I32 i=0;i<8;++i) npcAt<U32>(n,0x3190+i*0x70)=unset;
    RemoveLimboNpcsByUserId(Unk_NpcManagerAccessB().m_pMgr,npcAt<U32>(n,0xa8));
    npcAt<U32>(n,0x10d4)=npcNow(n);
    npcAt<U32>(n,0x10d8)=npcNow(n);
    npcAt<Unk_LookAimStorage>(n,0xbd0)=Unk_LookAimMode_1495018();
    npcAt<U32>(n,0x2b78)=unset;
    npcAt<U32>(n,0xfa0)=npcAt<U32>(spawn105(n,0x300),0x54);
    if (auto control=npcCall<void*>(npcAt<void*>(n,0x610),0x40))
        npcCall<void>(control,0xa8,npcCall<U32>(control,0xa0),1,0);
    return 0;
}

#include "unk/behavior.h"
void sub_01ac1a0();
void sub_01b6950(void*,Character*);
void sub_01b6670(void*,Character*);
void sub_01b6c30(void*,Character*,void*,U32);
void propsTypeOff105(void*,U32) asm("_ZN15Unk_PropControl11sub_07aa930Ej");
void propsTypeOn105(void*,U32) asm("_ZN15Unk_PropControl11sub_07aa800Ej");
void propsNameOn105(void*,U32) asm("_ZN15Unk_PropControl11sub_07aabd0Ej");
void propsNameOff105(void*,U32) asm("_ZN15Unk_PropControl11sub_07aad80Ej");
bool propsCheck105(void*) asm("_ZN19Unk_GamePropControl11sub_00887f0Ev");
U32 requestId105(void*) asm("_ZNK9AiRequest11sub_0238000Ev");
Process* sub_049c950(Process*);
void sub_021ef50(void*);
void ClearDefendPoints(void*);
struct Unk_AiLevel233;
void sub_01d4df0(Unk_AiLevel233*);
void sub_07bec40(Character*,I32);
void sub_07c2580(float,float,Character*);
void sub_07c25a0(Character*,const Unk_Vec4*);
void sub_0094690(Character*,void*);
void UpdateCurrentApReference(Unk_AnimStateLayer*,const BoundFrame&);
void sub_0871c30(Unk_NavCharacter*,Process*);
void sub_0871cf0(Unk_NavCharacter*);
void sub_0869fc0(Character*,float);
struct Unk_NetArmorDef;
bool sub_003b240(const Unk_NetArmorDef*,U32);
void sub_0198010();
void sub_0390660(void*,const Unk_NetSnapshot*);

// @func 0x000a86c0 sym=_Z11sub_00a86c0P7Unk_NpcP9Unk_Event
void sub_00a86c0(Unk_Npc* npc,Unk_Event* event)
{
    auto n=(Character*)npc;
    auto self=(Process*)n;
    auto data=(U8*)n;
    npcConfig(n,0x303);
    U32 id=event->m_message;
    auto& reply=event->m_response;
    auto props=npcAt<void*>(n,0xf28);
    auto& active=npcAt<void*>(n,0xf58);
    if (id!=0x6cd49dae && active) {
        npcCall<void>(active,0x50,n,event);
        if (reply.m_type) return;
    }
    if (npcAt<void*>(n,0xf78)) sub_01ac1a0();
    if (sub_07ecf10(event)) {
        for (U32 i=0;i<npcAt<U32>(props,0x38);++i) {
            auto item=propAt105(props,i);
            if (item && npcAt<U32>(item,0x30)==0xe5a1dfe0) item->vf_c0(event,false);
        }
    }
    if (sub_00a75f0(n,event)) return;
    auto& bits=npcAt<U16>(n,0xbc0);
    auto& flags=npcAt<U64>(n,0xcd0);
    auto& anim=npcAt<void*>(n,0x610);
    auto& knowledge=npcAt<void*>(n,0xf40);
    auto& aim=npcAt<Unk_LookAimStorage>(n,0xbd0);
    auto& count=event->m_numParams;
    auto arg=[&](I32 i){return count>i ? &event->m_params[i] : &g_17697c0;};
    auto integer=[&](I32 i){return U32(arg(i)->m_value);};
    auto real=[&](I32 i){return npcAt<float>(arg(i),0);};
    auto ptr=[&](I32 i){return eventPointer105(arg(i));};
    auto paramProcess=[&](I32 i){auto h=npcAt<Unk_ProcessHandle>(arg(i),0);return Unk_ProcessFromHandle(h);};
    auto sender=[&]{return Unk_ProcessFromHandle(event->m_senderRec,event->m_senderPid);};
    auto control=[&](I32 off){return npcAt<void*>(npcAt<void*>(anim,8),off);};
    auto hp=[&]{return npcCall<void*>(n,0x370);};
    auto named=[&](U32 name)->Process*{
        I32 index=props ? propByName105(props,name) : -1;
        return index<0 ? nullptr : propAt105(props,index);
    };
    auto answer=[&](bool yes){reply={U64(yes),0,1};};
    auto boxed=[&](void* p,U32 type){reply.m_type=type;sub_0becb40((void**)&reply.m_value,p);};
    auto send=[&](Process* to,U32 message,Unk_BoxedValue first=Unk_BoxedValue{}, Process* from=nullptr){
        Unk_BoxedValue result,empty[3]={};
        auto h=NpcOwner105(from).handle;
        auto receiver=NpcOwner105(to).handle;
        sub_0a71ca0(&result,h.m_pRec,h.m_id,message,receiver.m_pRec,receiver.m_id,&first,empty,empty+1,empty+2);
    };
    switch (id) {
    case 0x6d2c870e: case 0xb931ace5: case 0x72fb4192: case 0x418e832c:
    case 0xa34f0a8f: case 0xec4e0396: case 0x73960aaa: return;
    case 0x6d4cc5bb:
        if (g_15dee08[0x32] && !(flags&0x4000))
            if (auto h=sub_03f5870(g_15d5d40,npcAt<U32>(n,0xa8)))
                if (auto value=npcAt<U32>(h,0x7c)) reply={value,0,3};
        return;
    case 0x9ac4db2c:
        if (auto p=npcCall<void*>(anim,0x60)) npcCall<void>(p,0x1a0,integer(0),real(1),U8(integer(2)));
        return;
    case 0x17d413a1: npcAt<void*>(n,0x1000)=nullptr; return;
    case 0x0eca1cea: npcAt<void*>(n,0x1000)=ptr(0); return;
    case 0xd935c371: case 0xf94e2f06:
        if (auto p=named(0x6cc50261)) send(p,id);
        return;
    case 0xfc5ef2e6:
        if (count==1) if (auto p=named(0x6cc50261)) send(p,id,{integer(0),0,3});
        return;
    case 0x5e28f986:
        if (count==2) {
            auto value=ptr(1);
            if (anim) if (auto p=control(0xb8)) npcCall<void>(p,0x90,U8(integer(0)),value);
        }
        return;
    case 0x3dc5a132:
        if (props) for (I32 i=npcAt<I32>(props,0x38)-1;i>=0;--i) {
            auto def=propDef105(props,i);
            if (def && npcAt<U32>(def,0x28)==5)
                if (auto p=propAt105(props,i)) sub_00a2e50(n,p,nullptr);
        }
        return;
    case 0xfdaf31fb: data[0xcd3]|=8; return;
    case 0x2b2f48ad: data[0xcd3]&=~8; return;
    case 0x12426a6b: data[0xcd0]&=~16; return;
    case 0x08d420e7: data[0xcd0]|=16; return;
    case 0xcf2b8111: npcAt<U32>(n,0xf08)=npcNow(n); return;
    case 0x571f6cf1: data[0xcd0]&=~64; return;
    case 0x5d04b21b: data[0xcd0]&=~128; return;
    case 0xb1e5fa22: if (auto p=named(0x6cc50261)) p->vf_c0(event,false); return;
    case 0x343e5810: if (props) propsTypeOff105(props,2); return;
    case 0x68c869ab: if (props) propsTypeOn105(props,2); return;
    case 0x5a1263f6: if (props) propsNameOn105(props,integer(0)); return;
    case 0x74cb6920: if (props) propsNameOff105(props,integer(0)); return;
    case 0xf73b5c77: bits&=~64; return;
    case 0x8c5697c2: bits|=64; return;
    case 0x70e4bfb8: {
        U64 key=0x759ba391b6b9ee80ull;
        npcCall<void>(npcAt<void*>(n,0xad0),0xa0,&key);
        return;
    }
    case 0x9db1196d: case 0xc0c7ac7f: case 0xca7454ab:
        if (auto parts=npcAt<void*>(n,0xf78)) if (auto p=npcAt<void*>(parts,0)) {
            if (id==0x9db1196d) sub_01b6950(p,n);
            else if (id==0xc0c7ac7f) sub_01b6670(p,n);
            else sub_01b6c30(p,n,paramProcess(0),integer(1));
        }
        return;
    case 0x287dcd4a: bits|=2; return;
    case 0x76238e83: bits&=0xfbef; return;
    case 0x6df9f1b2: bits&=~4; return;
    case 0x1be285f3: bits|=1; return;
    case 0xb5ec9f2e: bits&=~0x400; return;
    case 0xb755134c: bits=(bits&0xfb7f)|0x80; return;
    case 0x72d4d1a6: bits=(bits&0xfbe7)|0x10; return;
    case 0x5559a932: bits=(bits&0xf87f)|0x100; return;
    case 0x62cb241b: bits&=~32; return;
    case 0x804b5054: bits|=0x400; return;
    case 0xc99db6e9: bits&=~8; return;
    case 0xbd01b9a7: bits|=32; return;
    case 0x4029f620: bits=(bits&0xffe7)|8; return;
    case 0x9ecc3a22: bits|=4; return;
    case 0xc132c051: if (auto p=control(0x78)) npcCall<void>(p,0xc8); return;
    case 0x89bc72b5: if (auto p=control(0x78)) npcCall<void>(p,0xd0); return;
    case 0x42283123: sub_009a6b0(n,1); return;
    case 0xcbda08e8: {
        auto request=ptr(0);
        flags&=~(1ull<<56);
        auto kind=requestId105(request);
        if (kind==0x84511448) {
            if (!sub_00c81c0(npcCall<const Unk_ActionPack*>(n,0x850))) sub_0869fc0(n,-1.f);
        } else if (kind==0x32b6f90c && (npcAt<U8>(request,0x50)&1)) {
            data[0xcd6]|=128;
            npcAt<Unk_Vec4>(n,0x3180)=npcAt<Unk_Vec4>(request,0x30);
        }
        return;
    }
    case 0x4d03335e: case 0x57d37b88: aim=Unk_LookAimMode_1495018(); return;
    case 0xa47b61b2: sub_002d380(hp(),event); return;
    case 0x9f893922: sub_002d1d0(hp(),event); return;
    case 0x13011b9c: sub_002cf90(hp(),event); return;
    case 0x60683ccb: npcCall<void>(hp(),0xc0,real(0)); return;
    case 0x71580f30: answer(npcCall<bool>(hp(),0xe8)); return;
    case 0x2fd9036a: answer(npcCall<bool>(hp(),0xd8)); return;
    case 0x32be7c35: case 0xf5dbfaa7: npcCall<void>(hp(),0xf8,id==0x32be7c35); return;
    case 0x6f437411: npcCall<void>(hp(),0xc8); return;
    case 0x31d8eca6: if (count>0) sub_00ac2c0(n,integer(0)); return;
    case 0x9cdc9231:
        npcAt<float>(&reply,0)=npcCall<float>(control(0x18),0xf8);
        reply.m_type=6;
        return;
    case 0xdba74b43:
        if (count==2 && anim) if (auto p=control(0x78)) npcCall<void>(p,0x98,paramProcess(0),integer(1));
        return;
    case 0xbf0420a2: {
        auto p=sub_049c950(sender());
        auto obj=p ? npcCall<void*>(p,0x718) : nullptr;
        if (g_1645f10.sub_07ce520(data[0x178],npcAt<U8>(p,0x178)) && obj) {
            Locator loc;
            npcAt<void(*)(Locator*,void*)>(npcAt<void*>(obj,0),0x728)(&loc,obj);
            auto eye=npcAt<Unk_Vec4>(g_172db10,0x2e0*npcAt<U32>(p,0x27d4)).m;
            auto d=loc.m_pos.m-eye;
            auto e=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m-eye;
            if (UnkV_Dot3(d,d)[0]<UnkV_Dot3(e,e)[0]) send(p,0x538f5230);
        } else {
            sub_01d4df0(npcAt<Unk_AiLevel233*>(knowledge,0x110));
            sub_021ef50(knowledge);
        }
        return;
    }
    case 0x416b9958:
        if (count==1 && npcCall<void*>(n,0x718) && anim) {
            auto p=npcCall<void*>(anim,0x40);
            npcCall<void>(anim,0x30);
            npcCall<void>(p,0xa8,U8(integer(0))^1,0,0);
        }
        return;
    case 0x97e9aa6a: npcCall<void>(n,0x7c8); return;
    case 0x139c409a: data[0xcd5]|=2; return;
    case 0xd2171fa6: data[0xcd8]&=~16; return;
    case 0xcf03703c: data[0xcd8]|=16; return;
    case 0x3b4cacd2: sub_038f5a0(npcCall<void*>(n,0xba8),ptr(0)); return;
    case 0x2c77791b: {
        auto point=*reinterpret_cast<const Unk_Vec4*>(arg(0)->m_value);
        MarkAsSpotPlayer(data+0xb00,n,point);
        return;
    }
    case 0xe767d40c: answer(props && propIndex105(props,5)!=-1); return;
    case 0x6cd49dae:
        sender();
        if (!(flags&(1ull<<33)) && !sub_0869260((Unk_NavCharacter*)n) && active) {
            npcCall<void>(active,0x50,n,event);
            if (!U8(reply.m_value)) {
                flags|=1ull<<33;
                if (active) sub_00ad810(n);
            }
        }
        return;
    case 0xc8887624: if (!npcCall<bool>(n,0x6c0)) sub_00a6320(n,event); return;
    case 0x463230c3: sub_00a68c0(n,event); return;
    case 0x0a5326c9: case 0x7dfa7b6a: {
        Unk_AiFrame interval;
        interval.m_value=450;
        if (id==0x0a5326c9) {
            Unk_LookAimMode_1494d90 mode(interval);
            sub_00ac0f0(n,"",0,"",&mode,3,-1.f);
        } else {
            Unk_LookAimMode_1494d48 mode(interval);
            sub_00ac0f0(n,"",0,"",&mode,3,-1.f);
        }
        return;
    }
    case 0xe37b6e1a: case 0x8e3f98fa:
        if (auto skill=sub_0276670(npcAt<void*>(n,0xf10),13)) npcCall<void>(skill,0x50,n,event);
        return;
    case 0x993613bc: if (props) answer(propAt105(props,propIndex105(props,2))!=nullptr); return;
    case 0x1491b079: sub_00a6c50(n); return;
    case 0xd54676e0: boxed(data+0xcb0,9); return;
    case 0x3c757360:
        if (count>0) if (auto p=named(integer(0))) reply={npcAt<U32>(p,0xa8),0,3};
        return;
    case 0x103b61ee: sub_00a64e0(n,event); return;
    case 0x9d792b5d:
        if (auto tree=npcAt<void*>(n,0xf00)) npcCall<void>(tree,0x20,n,event);
        if (sub_0056a20(g_156a488,3) && !npcCall<void*>(n,0x850) && (!reply.m_type || !U8(reply.m_value))) {
            bool enemy=g_1645f10.sub_07ce550(data[0x178],sub_0062b50(0));
            npcCall<void>(n,0xa18,npcCall<U32>(n,0xd58,0,enemy,0,1.f),0);
        }
        return;
    case 0x1da9f3f4: answer((data[0x147]&8) || (props && propsCheck105(props))); return;
    case 0xe325a823: case 0xea82909b:
        if (auto p=sub_0a0d160(npcCall<Unk_JointModifiers*>(n,0x308),1)) npcCall<void>(p,0x78,id==0xea82909b);
        return;
    case 0x075166b4: if (auto p=npcCall<Process*>(n,0x718)) send(p,id); return;
    case 0x883551b9:
        if (count==1) {
            auto state=ptr(0);
            auto mode=npcAt<U32>(state,0x3b8);
            sub_07bec40(n,mode);
            data[0x578]&=~1;
            if (mode>=1 && mode<=3) {
                if (mode!=2) data[0x578]|=1;
                sub_07c2580(npcAt<float>(state,0x3b0),npcAt<float>(n,0x580),n);
                auto d=npcAt<Unk_Vec4>(state,0x3a0).m;
                Unk_Vec4 dir(UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setr_ps(0,0,1,0)));
                sub_07c25a0(n,&dir);
            }
            if (auto h=sub_03f5870(g_15d5d40,npcAt<U32>(n,0xa8)))
                __builtin_memcpy((U8*)h+0x7c,(U8*)state+0x3bc,12);
        }
        return;
    case 0x0b5ff3f9:
        if (count>0) {
            I32 ticks=count>1 ? I32(real(1)*300.f) : 0;
            npcCall<void>(control(0x70),0x90,integer(0),&ticks);
        }
        return;
    case 0x0d3187bd: npcAt<U32>(n,0x438c)=npcNow(n); return;
    case 0x4cb8d420:
        if (count==2) {
            auto a=ptr(0);
            ptr(1);
            sub_0390660(npcCall<void*>(n,0xba8),(const Unk_NetSnapshot*)a);
        }
        return;
    case 0xa3eb8144: {
        Unk_Vec4 point;
        npcAt<void(*)(Unk_Vec4*,Character*)>(npcAt<void*>(n,0),0x7f0)(&point,n);
        boxed(&point,10);
        return;
    }
    case 0x30875c83: flags&=~(1ull<<56); return;
    case 0x6d7dd92d:
        UpdateCurrentApReference(sub_09fa100(sub_07dcc00((NdGameObject*)n),0x7339d08c),*(BoundFrame*)ptr(0));
        return;
    case 0x9cd0fd3e:
        if (count>0) {
            auto point=(Unk_Vec4*)ptr(0);
            if (point) aim=Unk_LookAimAtPoint(*point,false);
            else sub_0776d40(&g_1642b90,"flashlight-point-at received NULL point parameter\n");
        }
        return;
    case 0x1ab85702:
        if (props) {
            if (auto p=npcCall<Process*>(n,0x718)) {
                propRemove105(props,p);
                sub_0a7f5b0(p);
            }
            if (auto p=npcCall<void*>(anim,0x40)) npcCall<void>(p,0xa8,0,0,0);
        }
        return;
    case 0xd9cb0c6d: case 0x8c87ce3f: case 0x05516acb: case 0xaf4a581f:
    case 0x48582245: case 0xf946d2c9: {
        NpcOwner105 owner(self);
        auto ctrl=(Unk_SsAnimateController*)&owner;
        switch (id) {
        case 0xd9cb0c6d:
            if ((data[0x1290]&1) && npcAt<U32>(n,0x1190)==1) data[0x1290]&=~1;
            sub_0760a30(event,ctrl);
            TryHandleEvent(event,ctrl);
            answer(true);
            return;
        case 0x8c87ce3f: sub_0760e40(event,ctrl); break;
        case 0xaf4a581f: sub_0760cc0(event,ctrl); break;
        case 0x48582245: sub_0761030(event,ctrl); break;
        case 0x05516acb: sub_0761320(event,ctrl); return;
        case 0xf946d2c9: sub_07613d0(event,ctrl); return;
        }
        TryHandleEvent(event,ctrl);
        return;
    }
    case 0x5f42f332:
        answer(false);
        if (npcCall<void*>(n,0x8f0)) {
            auto key=integer(0);
            for (U32 i=0;i<npcAt<U32>(n,0x10ac);++i) {
                auto entry=npcAt<Unk_NetArmorDef*>(npcCall<void*>(n,0x8f0),i*24);
                if (sub_003b240(entry,key)) {
                    if (npcAt<U8>(npcAt<void*>(npcCall<void*>(n,0x8f0),i*24),0x2c)) answer(true);
                    break;
                }
            }
        }
        return;
    case 0x0539335e: {
        sub_021ef50(knowledge);
        if (sender() && Unk_TypeRecordIsA(sender()->field_38,g_15e19e0)) {
            send(sender(),0x8f34fe90);
            if (auto entity=sub_009c740(n)) {
                auto p=Unk_ProcessFromHandle(entity->field_38);
                if (p && Unk_TypeRecordIsA(p->field_38,g_15e19e0) && npcCall<bool>(npcAt<void*>(p,0x1178),0x58)) {
                    NpcAndNearestAlly selector(0,nullptr,false,0.f,0.f);
                    sub_00173a0(g_1565d90,0x5d8432f0,&selector,nullptr,nullptr);
                }
            }
        }
        sub_00a4fd0(n,event);
        if (npcCall<bool>(n,0xa28)) {
            bool clear=sender()==self;
            if (!clear) {
                float distance=__FLT_MAX__;
                if (auto p=GetPlayer(0)) {
                    auto d=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m-npcAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos.m;
                    distance=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
                }
                auto animControl=sub_07dcc00((NdGameObject*)n);
                auto layer=animControl ? (Unk_AnimStateLayer*)sub_09fade0(animControl) : nullptr;
                auto current=layer ? sub_09cd890(layer) : 0;
                bool special=current==0xd8815ab8 || current==0xe5eb026 || current==0x5698c68f;
                if (distance>5.f) {
                    if (special || npcCall<bool>(n,0x6c0)) sub_00a4210(n);
                } else clear=npcCall<bool>(n,0x6c0);
            }
            if (clear) {
                auto& h=npcAt<Unk_ProcessHandle>(n,0x10c0);
                sub_0a7f5c0(h.m_pRec,h.m_id);
                h={};
            }
        }
        npcCall<void>(control(0x18),0xd8);
        return;
    }
    case 0x734ea8d1: sub_0246c10((Unk_2469a0*)(data+0x1030),count<=0 || U8(integer(0))); return;
    case 0xcf3b6eae:
        if (count==1) {
            if (knowledge) sub_009c740(n);
            auto frame=(BoundFrame*)ptr(0);
            Unk_AiInferredStimulus stim;
            stim.field_70=NpcOwner105(self).handle;
            stim.field_10={};
            stim.field_20=7;
            stim.field_58=npcNow(n);
            stim.field_30.m=frame->GetLocatorWs().m_pos.m+_mm_setr_ps(0,-1.4f,0,0);
            sub_021aeb0(knowledge,&stim);
        }
        return;
    case 0xb3c3dd34:
        if (npcCall<bool>(n,0x6c0)) npcCall<void>(npcCall<void*>(control(0x18),0xe0),0xa0);
        return;
    case 0x7107d57e: sub_0871cf0((Unk_NavCharacter*)n); return;
    case 0x37ddf093:
        if (auto p=paramProcess(0)) sub_0871c30((Unk_NavCharacter*)n,p);
        else sub_0871cf0((Unk_NavCharacter*)n);
        return;
    case 0xe69206fd: ClearDefendPoints(knowledge); return;
    case 0x6a05a76a:
        if (count>=2) {
            auto target=sub_07cd6c0(sub_0a7a3d0(&g_1769bb0,integer(0)));
            if (!target) sub_0776d40(&g_1642b90,"flashlight-point-at-object was unable to find target object '%s'\n","");
            else if (integer(1)) aim=Unk_LookAimMode_1494d00((Process*)target,integer(1));
            else aim=Unk_LookAimMode_1494d00((Process*)target);
        }
        return;
    case 0xc1f3f991:
        if (data[0x494]&2) {
            Unk_SsAnimateParams params;
            params.m_layer=1;
            params.m_fadeIn=params.m_fadeOut=.2f;
            for (I32 i=0;i<2;++i) {
                params.m_animId=integer(i);
                Unk_BoxedValue value={0,0,15};
                sub_0becb40((void**)&value.m_value,&params);
                send(self,0x09a3f435,value,sender());
            }
        }
        return;
    case 0x44cd74f9:
        if (auto p=(SsAnimate*)getController105(anim,24)) p->sub_075dd30(count<=0 || U8(integer(0)));
        return;
    case 0x09a3f435: sub_00a6ce0(n,event); return;
    case 0x7a149b4c: npcCall<void>(n,0xcb0); return;
    case 0xf018cf8c: {
        if (npcCall<bool>(n,0x6c0)) return;
        auto k=knowledge;
        auto source=sub_07dbfd0(sender());
        auto end=((BoundFrame*)ptr(0))->GetLocatorWs().m_pos;
        auto start=((BoundFrame*)ptr(1))->GetLocatorWs().m_pos.m;
        auto pos=npcAt<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m;
        auto dir=end.m-start;
        auto denom=_mm_max_ps(UnkV_Dot3(dir,dir),_mm_set1_ps(__FLT_MIN__));
        auto t=UnkV_Dot3(pos-start,dir)*UnkV_RecipNR(denom);
        auto& nearest=npcAt<Unk_Vec4>(k,0xf0);
        nearest.m=start+dir*_mm_max_ps(_mm_setzero_ps(),_mm_min_ps(t,_mm_set1_ps(1.f)));
        auto h=NpcOwner105((Process*)source).handle;
        npcCall<void>(n,0xc98,&end,h.m_pRec,h.m_id,0);
        if (!source || !g_1645f10.sub_07ce550(data[0x178],npcAt<U8>(source,0x178))) return;
        npcAt<U32>(k,0xe8)=npcNow(n);
        npcAt<U8>(k,0xe0)=npcAt<U8>(source,0x178);
        sub_021ef50(knowledge);
        I32 now=npcNow(n);
        if (npcAt<I32>(k,0xec)>=now) return;
        npcAt<I32>(k,0xec)=now+I32(sub_0104ae0(.2f,.5f)*300.f);
        auto pack=npcCall<const Unk_NavIndex*>(n,0x850);
        if (!pack) return;
        auto controller=npcCall<void*>(anim,0x20,pack->index);
        if (!controller) return;
        Unk_Vec4 point;
        npcAt<void(*)(Unk_Vec4*,Character*)>(npcAt<void*>(n,0),0x9a0)(&point,n);
        auto normalize=[](__m128 v){return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());};
        float cosine=UnkV_Dot3(normalize(end.m-start),normalize(point.m-start))[0];
        float angle=__builtin_acosf(__builtin_fminf(1.f,__builtin_fmaxf(-1.f,cosine)))*57.29578f;
        auto d=nearest.m-point.m;
        float distance=UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];
        if (controller==control(8)) sub_0198010();
        Unk_BoxedValue args[4]={};
        args[0].m_type=args[1].m_type=6;
        npcAt<float>(args,0)=distance;
        npcAt<float>(args,16)=angle;
        sub_010e2b0(npcAt<Behavior*>(n,0xf00),(Unk_BehaviorRunner*)n,0xb18ed37c,args,args+1,args+2,args+3);
        return;
    }
    default: sub_0094690(n,event); return;
    }
}
