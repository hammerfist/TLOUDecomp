// TU 176, game/ai/controller NPC script bindings. NOT an original header.
// Reconstructed by p6, extended by pending2. [I] Helper signatures follow the calls in TU 176.
#pragma once
#include "unk/gamelib-script.h"
#include "unk/game-object.h"
#include "unk/game-ai.h"

Character* sub_00431f0(ScriptArgIterator*, int, int, bool);
Unk_ProcessHandle sub_0042f50(ScriptArgIterator*, int, int, bool);
void sub_00a1ae0(Character*, bool);
void sub_00db660(Character*, U32, U32, bool, Unk_SsGroupInstance*, U32, bool);
void sub_00db6c0(Character*, Unk_SsGroupInstance*, U32, bool);
void sub_0bbd5a0(Unk_ScriptValue*);

namespace Unk_NpcPlayerScript {
// Preserve RDI at 0x148d39 and 0x148f9b. The shared no-argument declaration
// of the same symbol reflects that its implementation ignores the label.
void waitForSignal(const char* label) __asm__("_Z11sub_07748e0v");

template<class T> inline T& field(void* p, size_t offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(p) + offset);
}

// [V] Signed 16-bit field at track->0x18 + 4, passed as a 32-bit argument.
inline U32 trackIndex(void* track)
{
    return track ? field<I16>(field<void*>(track, 0x18), 4) : 0;
}

// [V] Quaternion basis vector at 0x14d011, xyz lanes used by the dot product.
inline __m128 forward(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
    __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 squares = _mm_mul_ps(q, q);
    __m128 xz = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 yz = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 zz = _mm_sub_ps(_mm_setzero_ps(),
                           _mm_add_ps(UnkV_Splat0(squares), UnkV_Splat1(squares)));
    __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(xz, zz), yz);
    return _mm_add_ps(_mm_add_ps(axis, axis), _mm_setr_ps(0, 0, 1, 0));
}
}

#include "unk/ai-anim-controllers.h"
extern int g_1647b98;
extern U8 g_1520754[];
Process* sub_00d24c0(Unk_NpcManager*,U32);
void sub_0870530(Unk_NavCharacter*);
void sub_0871e20(Unk_NavCharacter*,bool);
bool sub_00a0820(Character*);
bool sub_00ad9b0(Character*);
bool sub_00a14a0(Character*);
void sub_0869360(Unk_NavCharacter*,U32);
void sub_0869380(Unk_NavCharacter*,U32);
void* sub_00ac0e0(Process*);
void sub_00b1660(I32*,Character*);
bool sub_021d450(void*,U32);
I32 sub_008ee00(U32);
void sub_0070120(U32,Process*,const I32*);
I32 sub_0866ed0(U32);
bool sub_0136bf0(Character*);
bool sub_0136b50(Character*);
void sub_010dfa0(void*,Character*);
bool sub_0105ee0(Character*);
void sub_009a0c0(Character*,U32);
U32 sub_0866ec0(U32);
void sub_00dae70(Character*,void*,U32,U32,U32,Unk_SsGroupInstance*,I32,bool);
void sub_0276690(void*,U32);
void sub_009a520(Character*,U32);
void sub_00a1500(Character*,U32);
void sub_08721b0(Character*,I32,I32);
void sub_086a100(Character*,bool);
bool sub_009cde0(Character*);
void sub_019db10(void*);
const char* sub_0874c40(U32,bool);
void sub_00db900(Character*,U32,U32,Unk_SsGroupInstance*,I32,bool);
void sub_00a12e0(Character*,U32,I32);
void sub_00a1430(Character*,bool);
void sub_00dafe0(Character*,U32,Unk_SsGroupInstance*,I32,bool);
void sub_00db010(Character*,void*,U32,Unk_SsGroupInstance*,I32,bool,float);
void sub_009aee0(Character*,I32,float);
void sub_089e340(Unk_NavControl*,float);
void sub_0884290(Unk_NavMesh*);
void sub_00cff90(Unk_NpcManager*,Character*,U32,U32);
void sub_00d0030(Unk_NpcManager*,Character*,U32,EntitySpawner*,float);
void sub_00d0950(Unk_NpcManager*,Character*,U32,bool);
void sub_00d0300(Unk_NpcManager*,Character*,U32);
void sub_00d00e0(Unk_NpcManager*,Character*,U32,const BoundFrame&,float);
void sub_00d0240(Unk_NpcManager*,Character*,U32,Unk_ProcessHandle,float);
void sub_00d09e0(Unk_NpcManager*,Character*,U32,void*);
void sub_00d0af0(Unk_NpcManager*,Character*,U32);
bool sub_00d01b0(Unk_NpcManager*,Character*,U32,I32);
bool sub_00d10e0(Unk_NpcManager*,Character*,U32,Process*,const Unk_Vec4*,I32,bool,const void*);
void* sub_00cfee0(Unk_NpcManager*,U32);
void sub_00d08f0(Unk_NpcManager*,U32,I32,bool);
I32 sub_008edf0(I32);
const char* sub_08684c0(const Unk_NavCharacter*,I32);
void sub_00c22e0(Character*,I32);
Unk_AiEntity* sub_021cab0(void*,Unk_ProcessHandle);
bool sub_08727e0(Unk_NavCharacter*,const Unk_Vec4*,float);
I32 sub_0866ee0(I32);
const char* sub_0866f00(U32);
void sub_00db090(Character*,BoundFrame*,BoundFrame*,bool,U32,I32,Unk_ProcessHandle,bool,Unk_SsGroupInstance*,U32,bool,float);
void sub_00db480(Character*,BoundFrame*,U32,U32,I32,bool,Unk_SsGroupInstance*,U32,bool,float);
void sub_00db1c0(Character*,BoundFrame*,U32,U32,I32,bool,U32,Unk_SsGroupInstance*,U32,bool,float,float);
void sub_00db170(Character*,Unk_SsGroupInstance*,U32,bool,float);
void sub_00db520(Character*,U32,U32,I32,bool,Unk_SsGroupInstance*,U32,bool,float);
void sub_00db280(Character*,U32,U32,I32,bool,Unk_SsGroupInstance*,U32,bool,float);
#include "unk/game-player.h"
void sub_00ad680(Character*,void*,I32,bool,bool);
void sub_00daf70(Character*,Unk_SsGroupInstance*,I32,bool);
void sub_00daf00(Character*,Unk_SsGroupInstance*,U32,BoundFrame*,bool,const I32*);
void sub_00db710(Character*,Unk_SsGroupInstance*,U32,bool,BoundFrame*,Process*,const I32*,float);
void sub_086b570(Unk_NavCharacter*,U32);
void sub_00db8d0(Character*,Unk_SsGroupInstance*,U32,bool);
void sub_00a11e0(Character*,float);
void sub_00a11f0(Character*,float);
void sub_00b15c0(Character*,const Unk_Vec4*);
void sub_00b1560(Character*);
void npcPreferOn(void*,Process*) __asm__("_ZN19Unk_TargetAppraiser11sub_0215230EP7Process");
void npcPreferOff(void*,Process*) __asm__("_ZN19Unk_TargetAppraiser11sub_0215250EP7Process");
Process* sub_00cc250(Unk_NpcManager*,Character*);
void sub_00c9ef0(Unk_NpcManager*,bool,float);
Process* sub_00bfa40(Character*,U32,I32,bool*);
Process* sub_00f85d0(Character*);
void* sub_009e150(Character*);
bool sub_06c13d0(void*);
bool sub_01a75b0(void*,U32);
void npcForget(void*,Process*) __asm__("_ZN15Unk_PropControl11sub_07aa040EP7Process");
I32 npcGive(void*,Process*,U32) __asm__("_ZN15Unk_PropControl8GivePropEP7Processj");
#include "unk/game-weapon.h"
struct Unk_NetWeaponDef;
const Unk_NetWeaponDef* sub_06be9d0(U32);
void sub_00a4830(Character*,float);
void sub_00d3d70(Unk_NpcManager*,U32);
void npcPreferTarget(void*,Process*) __asm__("_ZN19Unk_TargetAppraiser11sub_0215210EP7Process");
void sub_00d0390(Unk_NpcManager*,Character*,U32);
bool sub_0135f30(Character*,Unk_ProcessHandle,void*,I32);
void sub_00db5b0(Character*,const Unk_Vec4*,bool,Unk_SsGroupInstance*,U32,bool);
void sub_00db6f0(Character*,Unk_SsGroupInstance*,U32);
void sub_00daf90(Character*,Unk_ProcessHandle,Unk_SsGroupInstance*,U32,bool);
void sub_086a330(Process*,I32);

#include "unk/corelib-memory.h"
#include "unk/behavior-controller.h"
#include "unk/behavior-params.h"
void npcMovingParams(void*) __asm__("_ZN19BehaviorShootMoving6ParamsC2Ev");
void npcCoverShootParams(void*) __asm__("_ZN18BehaviorCoverShoot6ParamsC2Ev");
void npcStationaryParams(void*,I32,I32,I32,bool) __asm__("_ZN23BehaviorShootStationary6ParamsC2Eiiib");
void sub_00dacf0(Character*,bool,bool,Unk_SsGroupInstance*,U32);
void sub_00dadb0(Character*,bool,bool,Unk_SsGroupInstance*,U32);
const char* GetDcEnumName(StringId32,I32);
void sub_00c2350(Character*,U32);
U64 sub_0763290();
BoundFrame sub_0796fb0(const EntitySpawner*);
Unk_ActionPack* sub_03759a0(Process*,U32,const Unk_Vec4*,bool);
U8 sub_0062b70(U32);
void sub_0015040(void*,Unk_FactionArg,bool);
extern U8 g_1565d90[],g_15ff120[];
void sub_00d30b0(Unk_NpcManager*,U32);
bool sub_00a3fb0(Character*,const Unk_Vec4*,bool);
struct ProcessRagdoll;
ProcessRagdoll* sub_0044f60(Process*);
bool sub_086b7d0(const Unk_NavCharacter*);
Locator sub_086bdf0(NdGameObject*);
bool sub_0748160(I32,const Unk_Vec4*,float);
bool sub_00c2f30(Character*,BoundFrame*);
bool sub_00c2c70(Character*);
struct BoxedValue;
float sub_0bed080(const BoxedValue*,float);
char* sub_08284f0(char*,int,const char*,ScriptArgIterator*);
void npcHudWarning(void*,const Unk_Vec4*,float) __asm__("_Z11sub_0612c20P11Unk_GameHudPK9Unk_Vec4ff");
bool npcLimb890(void*,const Unk_DismembermentHit*) __asm__("_ZN13Dismemberment11sub_01ad890EPK13Unk_DmLimbKey");
bool npcLimb0a0(void*,const Unk_DismembermentHit*) __asm__("_ZN13Dismemberment11sub_01ad0a0EPK13Unk_DmLimbKey");
bool npcLimb8d0(void*,const Unk_DismembermentHit*) __asm__("_ZN13Dismemberment11sub_01ad8d0EPK20Unk_DismembermentHit");
void sub_0becb20(BoxedValue*,Unk_ProcessHandle);
void sub_0becb40(void**,void*);
Unk_AiEntity* sub_021cc50(void*,U32);
extern U8 g_15761d0[],g_1512c18[],g_15f769c;
U32 npcVisible(void*,void**,U32,bool,bool) __asm__("_ZN17Unk_TargetManager11sub_04b7a70EPP14Unk_Targetablejbb");
Process* npcTarget(void*) __asm__("_ZN14Unk_Targetable11sub_07b0b00Ev");
void sub_0bcb980(U8*,const U8*);
void sub_0bca420(U32,U8*,const U8*,U32,const I32*,float);
I32 npcPropIndex(void*,U32) __asm__("_ZN15Unk_PropControl11sub_07a9710Ej");
Process* npcPropAt(void*,I32) __asm__("_ZNK15Unk_PropControl11sub_07a9990Ei");
Process* npcSpawnProp(void*,void*) __asm__("_ZN15Unk_PropControl23SpawnPropFromDefinitionEPK11Unk_PropDef");
I32 npcGiveDefinition(void*,Process*,void*) __asm__("_ZN15Unk_PropControl8GivePropEP7ProcessPK11Unk_PropDef");
bool sub_01be290(void*,U32);
void sub_0776d40(Unk_SsManager*,const char*,...);
struct Unk_DcMap;
void* LookupPointerOrDefault(U32,void*);
U64 sub_0bc4820(const Unk_DcMap*,U32);
void npcSpeaker(void*,Character*,U32,float,float) __asm__("_ZN17NpcAndNearestAllyC2EP9Characterjff");
struct Unk_SpeakerSelector;
struct FactDictionary;
void sub_00173a0(void*,U32,Unk_SpeakerSelector*,const FactDictionary*,void*);
bool sub_00d4bd0(Unk_NpcManager*,U32,Process**);
bool sub_00d4d10(Unk_NpcManager*,U32,const Locator*,Process**);
U32 sub_00d43f0(Unk_NpcManager*,EntitySpawner*,const Locator*,Process*);
void sub_00d42c0(Unk_NpcManager*,U32);
bool sub_00d4320(Unk_NpcManager*,Character*,U32);
U32 sub_00d4380(Unk_NpcManager*,Character*,U32);
U32 sub_0108c70(U32);
void sub_00bb4d0(Character*,U32);
void sub_00d2770(Unk_NpcManager*);
Process* sub_049c630(int);
void sub_04f5b50(void*,Process*,Process*,U32,bool);
extern U8 g_15eed78[],g_1569448[];
Locator sub_0795d20(const EntitySpawner*);
Process* sub_0796530(EntitySpawner*,void*,const Locator*,I16,U32,U32);
struct ResolvedLook;
void sub_0bee270(ResolvedLook*);
void sub_085ffe0(Unk_Zone*);
U8 sub_0062b40();
void npcSpawnSetup(void*,Unk_SpawnInfo_14ed1f0*,U32) __asm__("_ZN12NpcSpawnInfo11sub_01a88e0EP21Unk_SpawnInfo_14ed1f0j");
void npcSpawnData(void*,Unk_SpawnInfo_14ed1f0*,U32,void*) __asm__("_ZN12NpcSpawnInfo11sub_01a8d20EP21Unk_SpawnInfo_14ed1f0jPv");
BoundFrame sub_0860320(const Unk_Zone*);
float sub_0860940(const Unk_Zone*);
bool sub_009c780(Character*,Unk_Vec4*);
void* sub_01f6860(void*,U32);
float sub_1085fb0(float,I32,I32);
void sub_00daf50(Character*,Unk_SsGroupInstance*,I32,bool);
void sub_00dab80(Character*,Unk_SsGroupInstance*,I32,bool);
#include "unk/ai-coordinator.h"
#include "unk/nav.h"
#include "unk/region.h"
#include "unk/level.h"
struct NpcSearchParams {
    float radius=5;
    bool field_04=false;
    I32 field_08=-1,mode=-1;
    bool option=false;
    float duration=-1;
};
void sub_00cff90(Unk_NpcManager*,Character*,U32,U32);
bool sub_00d4e50(Unk_NpcManager*,U32,bool);
extern U8 g_1575558[];
void sub_00d9ec0(void*,Process*) __asm__("_ZN15Unk_BodyManager11sub_00d9ec0EP7Process");
void npcGroupRead(void*,ScriptArgIterator*,U32*) __asm__("_ZN14Unk_IdGroupRefC2EP17ScriptArgIteratorPj");
bool npcValidGroup(const void*) __asm__("_ZNK14Unk_IdGroupRef7IsValidEv");
U32 npcGroupCount(void*) __asm__("_ZN14Unk_IdGroupRef5CountEv");
U64 npcGroupGet(void*,U32) __asm__("_ZN14Unk_IdGroupRef3GetEj");
struct NpcIdGroup {
    U64 storage[5];
    U32 id;
    explicit NpcIdGroup(ScriptArgIterator& args) { npcGroupRead(this,&args,&id); }
};
void sub_025d410(void*,Character*,bool);
void sub_00959d0(void*,Process*);
bool sub_09dcc40(void*,U32,const Locator*,Locator*,bool);
struct Unk_RenderCamera;
struct Unk_Vec4f;
void* sub_0aa82a0(U32);
bool sub_0aaa8a0(const Unk_RenderCamera*,const Unk_Vec4f*);
void sub_00a4880(Character*,Character*);
