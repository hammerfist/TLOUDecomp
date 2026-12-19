// Network script natives, t1ps4/src/game/net TU 417. NOT an original header.
// Owner net8. [V] fields and record locations from the image. [I] cross-TU
// parameter types and field roles inferred unless confirmed by declarations.
#pragma once
#include "unk/gamelib-script.h"
#include "unk/game-net.h"
#include "unk/corelib-memory.h"
#include "unk/render.h"
#include "unk/assert.h"

extern int g_1647b98;
extern U32 g_15cb9f0;
extern Unk_ScriptNativeRecord g_15cb9f8[90];
U32 sub_03fc840(void*);
void* sub_03f8d00(void*);
void* sub_03f2950(void*);
U32 sub_03d9a70(U32, const BoundFrame*);
void sub_03d9c90(U32);
bool sub_03ed9b0(void*, I32*);
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
class Unk_GameHud;
Character* sub_00431f0(ScriptArgIterator*, int, int, bool);
Character* sub_0042de0(ScriptArgIterator*, int, int);
int sub_08147e0(int);   // full 32-bit result: callers use eax unextended / cdqe [V 0x3d2340, 0x3d4f05]
int sub_08147f0(int);
void sub_0612660(Unk_GameHud*, I32, I32);
void sub_06126d0(Unk_GameHud*, I32, I32, I32);
void sub_06126f0(Unk_GameHud*, I32, I32, I32);
void sub_0612720(Unk_GameHud*, I32);
void sub_0612750(Unk_GameHud*, I32, float);
void sub_06106a0(Unk_GameHud*, const Unk_HudPrioRec*);
void sub_03fe820(void* pMgr);

namespace Unk_NetScript {
template<class T> inline T& field(void* obj, size_t offset)
{
    return *(T*)((U8*)obj + offset);
}
inline Unk_GameHud* hud(int index=0)
{
    return (Unk_GameHud*)(g_15ff120 + index*0x5f0);
}
inline bool secondHud() { return !field<U8>(g_156a488,0x2ea1); }
inline void RegisterNative(U32 i, const char* text, Unk_ScriptNativeFn fn)
{
    sub_0bc3b70(&g_15cb9f8[i], &fn, StringToStringId(text,true));
}
// The record is tested before the id is loaded: each test gets its own exit edge in the
// image (one `xor ebx, ebx` per edge, e.g. 0x3d2068..0x3d2093) [V].
inline Process* player(Unk_NetPlayerTracker* t)
{
    Unk_ProcessHandleRec* pRec = t->field_08;
    if (!pRec)
        return nullptr;
    return Unk_ProcessFromHandle(pRec,t->field_10);
}
}

bool sub_0418770(void*);
void sub_04383d0(Unk_NetPlayerTracker*,I32);
void sub_0438520(U32,I32);
void* sub_03cdaf0(void*,Unk_NetPlayerTracker*);
I32 sub_03edf70(void*,int);
void sub_0430930();
void sub_03db610(U32, const Unk_Vec4&, float, float, I32, I32, I32);
void sub_03db750(U32);
void sub_03db940(U32);
void sub_03f6d10(void*,I32,I32);
void sub_03f6de0(void*,bool,I32);

Character* sub_046ef40(Process*);
I32 sub_0382520(Unk_NetPlayerTracker*,U32);
const void* LookupPointer(U32);

namespace Unk_NetScript {
// The validation-only paths do not call the access hooks or mark the process.
inline bool hasPlayer(Unk_NetPlayerTracker* t)
{
    return t->field_08 && t->field_10 && t->field_08->m_pProcess &&
           t->field_08->m_pProcess->field_8c == t->field_10;
}
template<class T> inline T invoke(void* obj, size_t offset)
{
    return field<T(*)(void*)>(field<void*>(obj,0),offset)(obj);
}
inline U32 userId(Unk_NetPlayerTracker* t)
{
    Process* p = t ? player(t) : nullptr;
    return p ? p->field_a8 : 0;
}
}

extern int g_1647b94;
SsInstance* sub_0764c10(Process*);
bool sub_0766220(SsInstance*, StringId32, I32);
bool sub_0766040(float, SsInstance*, StringId32);
bool sub_0766840(SsInstance*, StringId32, bool);
bool sub_0765e70(SsInstance*, StringId32, U32);
void sub_03da400(U8, U32, U32, I32, U32);
void sub_03da4b0(U8, U32, U32, U8, U32);
void sub_03da560(U8, U32, U32, float, U32);
void sub_03da620(U8, U32, U32, U32, U32);

namespace Unk_NetScript {
inline bool awaitingSpawn(Unk_NetPlayerTracker* t)
{
    return t->vf_20(false) && (sub_0384e30(t) || !hasPlayer(t)) && !field<U8>(t,0x510);
}
inline Process* owner(SsInstance* inst)
{
    Unk_ProcessHandleRec* pRec = inst->m_pOwnerRec;   // tested before the id is loaded, as player() [V 0x3d3bda]
    if (!pRec)
        return nullptr;
    return Unk_ProcessFromHandle(pRec,inst->m_ownerPid);
}
}

extern U8 g_15dcaf0[];
I32 sub_0403760(void*,U32);
void sub_04379a0(U32, int16_t, int8_t, U32);
void sub_03dab00(Process*, U32);
void NetEventClientNetGo(Process*, U32, U32, U32, I32);
bool sub_0764980(SsInstance*, StringId32, bool);
void sub_0bbd5b0(Unk_ScriptValue*);
void LogState(void*,Process*,U32);
class PushObject;
PushObject* sub_02da010(Process*);
CarryObject* sub_02c1ad0(Process*);

Locator sub_0795d20(const EntitySpawner*);
Character* GetPlayer(I32);
void sub_06127e0(Unk_GameHud*, void*, void*, float);
void sub_06127b0(Unk_GameHud*, I32, I32, void*, void*, void*, float);

Locator sub_03acf80(Process*,U32);
void sub_03acfd0(Process*,const Locator*,U32);
struct Unk_156a480_target;
extern Unk_156a480_target* g_156a480;
void sub_03eb5a0(void*,U32,U32);
void sub_003bec0(Unk_NetAttack*);
void sub_042e350(Unk_NetAttack*,Character*);
class NdGameObject;
class Unk_AnimStateLayer;
struct Unk_9fa7b0_Data;
void* sub_07dcc00(NdGameObject*);
bool sub_0871150(Process*,Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,bool);
Unk_AnimStateLayer* sub_09fad80(void*);
U32 sub_09cd890(const Unk_AnimStateLayer*);
bool sub_09ce530(const Unk_AnimStateLayer*,BoundFrame*);
void UpdateCurrentApReference(Unk_AnimStateLayer*,const BoundFrame&);
Unk_9fa7b0_Data* sub_09fa7b0(void*);
void* sub_09f9630(void*);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);

namespace Unk_NetScript {
inline Unk_AnimStateLayer* layer(Process* actor)
{
    return sub_09fad80(sub_07dcc00((NdGameObject*)actor));
}
inline Process* npcProcess(const Unk_ProcessHandle* h)
{
    return Unk_ProcessFromHandle(h->m_pRec,h->m_id);
}
}
