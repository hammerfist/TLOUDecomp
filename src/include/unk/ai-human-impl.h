// TU 162 Human NPC implementation. External calls by address, Npc is opaque.
#pragma once
#include "unk/ai-human.h"
#include "unk/anim-layer.h"
#include "unk/nav.h"
#include "unk/ndphys.h"
#include "unk/startup.h"
#include "unk/game-faction.h"
#include "unk/game-player.h"
#include "unk/level.h"
inline void* operator new(size_t,void* p) noexcept {return p;}

extern void* vt_14853b0[];
extern void* vt_1486230[];
extern void* vt_1480430[];
extern void* vt_1486278[];
extern U8 g_15eed78[],g_15761d0[],g_156fea8,g_1a85e50[],g_15f7699;
void sub_00bc1a0(Unk_Npc*);
bool sub_00a16d0(Unk_Npc*,void*,void*,void*,bool);
float sub_00a1200(Unk_Npc*,U32);
bool sub_00a0a50(Unk_Npc*,void*,bool);
const Unk_AiWeaponSkill* sub_00bf0f0(Unk_Npc*);
StringId32 sub_00bf270(Unk_Npc*);
void sub_00bd6f0(Unk_ProcessStateObj*);
void sub_00bded0(Unk_ProcessStateObj*);
void sub_00be140(Unk_ProcessStateObj*);
void sub_00be050(Unk_ProcessStateObj*);
void sub_01992b0(void*,const Unk_ProcessFrames*);
void sub_009e680(Unk_Npc*,void*);
bool sub_0a053b0(void*,void*,StringId32);
void sub_0040500(void*,Character*);
void* sub_07e05f0(Process*);
I32 GetWeaponAnimType(Process*,bool);
I32 sub_0649970();
void sub_09f8ea0(void*,U32,U32,U32);
AnimLayer* sub_09fa580(void*,U32,void*);
struct Unk_NavQuad906;
void sub_08a8c70(Unk_NavQuad906*,U32,const Unk_NavMesh*);
struct Unk_NavBlocker;
class NavBlockerMgr;
void sub_0887c50_remove(NavBlockerMgr*,void*,Unk_NavBlocker*)
    __asm__("_ZN13NavBlockerMgr11sub_0887c50EPvP14Unk_NavBlocker");

// TU-private types. These asm names select the matching C++ member entry
// points without adding partial duplicate class definitions.
struct CoordinatorManager;
CoordinatorManager* sub_0201500();
void* sub_0201730(CoordinatorManager*,void*) __asm__("_ZN18CoordinatorManager25FindBestCombatCoordinatorEPv");
void* sub_0201690(CoordinatorManager*,void*) __asm__("_ZN18CoordinatorManager25FindBestSearchCoordinatorEPv");
void sub_00a0500(Character*,void*);
void sub_00a04a0(Character*,void*);
void sub_022b540_ctor(void*,Process*) __asm__("_ZN22Unk_CoverPostGeneratorC2EP7Process");
void sub_022e610_ctor(void*,Process*) __asm__("_ZN23Unk_SearchPostGeneratorC2EP7Process");
void* sub_08879e0_alloc(void*,Process*,I32,void*) __asm__("_ZN13NavBlockerMgr8AllocateEP7ProcessiPv");
void* sub_0190750(const void*,U32) __asm__("_ZNK24Unk_AnimationControllers19GetScriptControllerEj");
U32 sub_08682e0(Unk_NavCharacter*);
bool sub_0872970(const Unk_NavCharacter*);

#include "unk/player-nav-actions.h"
#include "unk/game-net.h"
#include "unk/script.h"
void sub_00a1d70(void*);
void sub_00a1c20(Unk_Npc*,void*,Unk_ProcessHandleRec*,U32,bool);
void sub_00a86c0(Unk_Npc*,Unk_Event*);
I32 sub_0197c20(void*);
I32 sub_01060b0(Unk_ProcessHandleRec*,U32);
I32 sub_01061e0(NdGameObject*);
U32 sub_009a5e0(Unk_Npc*);
U32 sub_086a2e0(Unk_NavCharacter*);
I32 sub_086a380(Process*);
U32 sub_08682a0(const Unk_NavCharacter*);
U32 sub_08684e0(const Unk_NavCharacter*,I32);
U32 sub_08681d0(NdGameObject*);
U32 sub_008e9d0(Process*,U32);
struct Unk_DemeanorMatrixEntry;
const Unk_DemeanorMatrixEntry* sub_008ec20(Process*,U32);
Unk_AnimActionController* sub_016bee0();
Unk_AnimActionController* sub_0170370();
class Unk_RiderCtrl;
Unk_RiderCtrl* sub_018d990();

#include "unk/ai-coordinator.h"
#include "unk/common-audio.h"
#include "unk/facts.h"
bool HasExplosionEntity(void*);
void sub_01d90c0(void*);
void sub_021e610(void*,AiThreatGroup*,I32,Unk_AiFrame*,float);
I32 sub_00cb010(Unk_NpcManager*,Character*);
Process* sub_04f0870(Unk_ActionPack*);
extern Unk_ProcessHandle g_164a9c8;
void sub_08a8d20(Unk_NavQuad906*,const Unk_Vec4*);
