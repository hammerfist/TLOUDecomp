// Provisional declarations for game/player/player.cpp (TU 482). Owner player6.
// Not an original header. Addresses and accessed offsets [V], unnamed types [I].
#pragma once
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/gamelib-player.h"
#include "unk/game-net.h"
#include "unk/anim-layer.h"
#include "unk/bound-frame.h"
#include "unk/ndlib-util.h"
#include "unk/region.h"
#include "unk/state-script.h"
#include "unk/game-interactable.h"
#include "unk/mat33.h"
#include "unk/ndphys.h"
#include "unk/facts.h"
#include "unk/render.h"
#include "unk/save.h"
#include "unk/feature.h"
#include "unk/player-climb-jumps.h"
#include "unk/msg.h"
#include "unk/game-ai.h"

void* operator new(size_t);
void operator delete(void*) noexcept;
extern void* vt_14be150[];
extern Unk_StateRecord g_15e1a70;
extern Unk_ProcessHandle g_15e19a0[2];
extern U8 g_1520548[];
extern U8 g_15e1a91;
class PlayerSnapshot;
PlayerSnapshot* sub_04d6c60(Process* owner);
void sub_049ce70(Character* p);
void sub_04a1740(Character* p);
Character* GetPlayer(I32 index);
struct Unk_JumpPhase;
struct Unk_PlayerSixFloats { float values[6]; };
bool sub_04acea0(uint32_t index); // also unk/nd-message-manager.h

class Unk_PlayerMoveMode;
class CameraControl;
struct Unk_CameraConfig;
struct Unk_CameraManager;
extern U8 g_158a9b0[], g_16155a0[], g_1646234[];
extern U8 g_1520230, g_15e19c5, g_15e19c6;
extern U32 g_15e196c, g_15204e0;
extern void* vt_14ba208[], *vt_14ba180[];
Clock* sub_0a74fc0();
bool sub_04a5810(Character* p);
bool sub_04730a0(Unk_PlayerMoveMode* self);
bool sub_04ad700(Character* p);
CameraControl* sub_028c7d0(I32 screen, const Unk_CameraConfig* const* config);
Unk_CameraManager* sub_0748060(I32 screen);
void sub_074bb90(Unk_CameraManager* camera);
void* sub_0aa82a0(U32 index);
bool sub_0aad640(const void* camera, float* x, float* y, const Unk_Vec4* pos);
Unk_Vec4 sub_01a5a10(Character* player, bool b);
bool sub_001b080(StringIdSelection* sel, Unk_ProcessHandleRec* rec, U32 id);
Locator sub_0795d20(const EntitySpawner*);
const NdGameObject* sub_07dc010(const Process*);
void sub_06df7b0(void*, Character*, U32);
U32 sub_06df500(void*, Character*, float, float);
void sub_07eb2a0(NdGameObject*, bool);
void sub_07deaa0(NdGameObject*, const Unk_Vec4*);

struct Unk_156a480_target;
extern Unk_156a480_target* g_156a480;
// ABI adapters for the TU-local Unk_PropControl class in nd-prop-control.cpp.
I32 sub_07a96d0_index(const void*, U32) __asm__("_ZNK15Unk_PropControl11sub_07a96d0Ej");
Process* sub_07a9990_prop(const void*, I32) __asm__("_ZNK15Unk_PropControl11sub_07a9990Ei");

extern U8 g_172e520[];
void sub_0a362e0(U8*, I32);
void sub_0a36310(U8*, U32);
void sub_0380bf0(Character*);
void sub_046a570(Character*);
bool sub_046dd60(Character*, U32);
void sub_074b300(Unk_CameraManager*);
void sub_006aaf0(void*);
void sub_00375a0(Character*);
void sub_0032620(void*, Unk_ProcessHandle);
bool sub_08e4250();
void sub_06e3d60(void*, const Unk_Vec4*, const Unk_Vec4*);
const void* sub_03e8220(void*);
const void* sub_0933eb0(U32);
void* sub_07bf280(Character*);

struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
extern U8 g_17152a0;
void sub_06522c0();
Locator sub_074a020(I32 screen);
void sub_074a110(Unk_CameraManager*, const Locator*, bool);
Unk_ProcessHandle sub_049c760(I32 screen);

struct Unk_LevelMgr;
struct Unk_RenderCamera;
struct Unk_Vec4f;
class ConversationHandle;
extern ConversationHandle g_16207d0;
extern U8 g_158b498[], g_1565d90[], g_1a85e50[];
void* operator new[](size_t);
EntitySpawner* sub_07a0730(const Unk_LevelMgr*, StringId32);
StringId32 sub_07697f0(const SsInstance*);
bool sub_0769810(const SsInstance*);
bool sub_0aaa8a0(const Unk_RenderCamera*, const Unk_Vec4f*);
U32 sub_0472b50(Unk_PlayerMoveMode*);
void sub_0017270(void*, StringId32, Character*, const void*, const ConversationHandle*, const void*);
void sub_0bca190(float*, const float*, U32, void*, float);
void* sub_09f9630(void*);
I32 sub_0402f60(void*, I32, I32); // screen and icon index are signed (movsxd)

void sub_0403d90(void*, U32, U32, bool);
void sub_0404a60(void*, U32, U32);
void sub_0439650(void*, I32);
I32 sub_046dbd0(Character*, I32);
bool sub_046dbf0(Character*, I32);
void* sub_046ba30(Character*, I32);
void sub_046d040(Character*, void*, I32, bool);
Unk_Vec4 sub_07f9220(Unk_NdPlayerCollision*, const Unk_Vec4&, bool, bool);

// Existing game-player.h exposes a bool here. The original tests the full
// register and reads 16 bytes at that address when non-null. Its two direct
// reconstructed callers pass false (no direction). Keep their link symbol.
bool sub_04b25e0_direction(Unk_14ba1a0*, const Unk_Vec4*)
    __asm__("_ZN11Unk_14ba1a011sub_04b25e0Eb");

struct IDrawControl;
struct Unk_156aad0;
extern Unk_156aad0 g_156aad0;
bool sub_07a0260(const Unk_LevelMgr*, U32);
U32 sub_0468ee0(Character*, U64, U64) __asm__("_ZN10PlayerBase6vf_5e0Emm");
I32 sub_0acda50(IDrawControl*, Unk_MeshRes*);
void FindClothPrototypes(NdGameObject*, Unk_CompositeBodyDesc*);
void sub_091dc40(Unk_CompositeBodyData*, U32);
void sub_091e040(Unk_CompositeBodyData*, U32);
void sub_091e0f0(Unk_CompositeBodyData*, bool);
Unk_Vec4 GetDefaultCameraLookAtPoint(Character*);
bool sub_046ca80(Character*);
bool sub_006a8a0(void*, U32, BoundFrame, bool, float);

bool sub_0c74440(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);
I32 sub_07d9200(const Unk_Vec4*, NdGameObject**, I32);
void sub_0c84610(U32);
void sub_0c84640(const char*, ...);
void sub_04a7590(Character*, NdGameObject**, I32);
extern Unk_Vec4f g_15688a0;

extern U8 g_15761d0[], g_156feb0[], g_15e19cb, g_15e19cc, g_15e19cd;
const char* sub_0a7f210(const Process*);
void sub_05c1ee0();
extern U8 g_15f7860;

extern const uintptr_t vt_14b95b0[], vt_14c43b0[];
extern void* g_167b450;
void sub_0547dd0(Character*, bool);
void sub_0548240(Character*, bool);
void sub_0736440();
struct Unk_NavBlocker;
class NavBlockerMgr;
void sub_0887c50_remove(NavBlockerMgr*, void*, Unk_NavBlocker*)
    __asm__("_ZN13NavBlockerMgr11sub_0887c50EPvP14Unk_NavBlocker");
void sub_0610df0(Unk_GameHud*);
void sub_0472e10_destroy(Unk_PlayerMoveMode*) __asm__("_ZN18Unk_PlayerMoveModeD2Ev");
void sub_0c7ea10_destroy(void*) __asm__("_ZN13AllocatorHeapD2Ev");
void sub_0468de0(Character*);
void sub_0ba9d50(Unk_WindowContext*);
void sub_0016fc0(void*, U32, const FactDictionary*, const ConversationHandle*, void*);

struct Unk_GoParamRequest;
void sub_07e4700(Unk_GoParamRequest*, NdGameObject*);
void sub_04cfeb0(void*, Character*, Unk_AnimStateLayer*, const Locator&, Locator*, float);
void UpdateCameraStateShakes(Character*);
void sub_0548510(Character*);

bool sub_0748160(I32, const Unk_Vec4*, float);

U32 sub_09f8fa0(void*, U32);
void AllocateOverlays(void*, U32, bool);
void sub_0471b30_init(Unk_PlayerMoveMode*, Character*, bool)
    __asm__("_ZN18Unk_PlayerMoveMode4InitEP9Characterb");
void sub_09f8b50(void*, U32, const Unk_AnimStateLayerParams*);
void sub_09f8f30(void*);
void sub_09f8e20(void*);
void sub_09f8d00(void*);
U32 sub_09f9160(void*, U32);
using Unk_PlayerLayerCallback = void (*)(void*, void*, const void*, I32, I32);
void sub_0a1bc10(void*, void*, const void*, I32, I32);
void sub_0a1bc60(void*, void*, const void*, I32, I32);

void sub_0c84a70(const char*, ...);
void sub_0469750(Character*);
const void* sub_09e2d20(const Unk_AnimStateInstance*);
void sub_054b530(Character*);
extern U8 g_15f7678, g_15f7681, g_15f7801;
extern void* g_1520380[];
struct Unk_JoypadVec2;
Unk_JoypadVec2 sub_07be450(Unk_PlayerJoypad*, U32);
Locator* sub_07be280(Locator*, Unk_PlayerJoypad*);
void sub_0549970(Character*);
void sub_05479d0(Character*);
void sub_0547ea0(Character*);
void sub_054b870(Character*);
void sub_054b660(Character*);
void sub_054b880(Character*);
void sub_054b900(Character*);
void sub_054b940(Character*);

extern uint8_t* const g_1512af0;
extern U8 g_1601758[];
U32 sub_0be85e0(const char*, bool);
bool sub_079a090(const Level*);
Unk_ProcessHandle sub_04ab440(I32, const Locator*, const Locator*, StringId32, const void*,
                              const void*, EntitySpawner*, void*, I32, bool, I32);

extern Unk_TypeRecord g_158b648;
bool sub_0056a20(Unk_156a488_target*, U32);

struct Unk_PlayerNetAppearance { U8 data[0x28]; };
U32 sub_0389890(Unk_NetPlayerTracker*);
I32 sub_03e8170(void*, I32, I32);
Unk_PlayerNetAppearance sub_03e9fd0(void*, I32, I32, I32);
void sub_04ac950(I32, void*, void*, const void*, I32, I32);

struct Unk_NdMessageManager;
bool sub_0841560(Unk_NdMessageManager*, U32);

extern float g_1520234;
extern U8 g_15206d1;

extern float g_158a684;
bool sub_074a4f0(Unk_CameraManager*);
