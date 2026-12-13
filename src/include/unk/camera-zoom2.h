// TU 340, camera-zoom2.cpp. Provisional camera declarations for PrePlayerAnimUpdate.
#pragma once
#include "unk/camera.h"
#include "unk/game-player.h"
#include "unk/game-weapon.h"
#include "unk/game-interactable.h"
#include "unk/nd-message-manager.h"
#include "unk/assert.h"
#include "unk/msg.h"

extern U8 g_158a9ae, g_15dee08[], g_151a350[], g_15eed78[];
extern float g_151a430;
Character* GetPlayer(I32);
Clock* sub_0a74fc0();
void sub_0c84610(U32);
void* sub_07e05f0(Process*);
const void* LookupPointer(U32);
void* LookupPointerOrDefault(U32,void*);
void sub_0841d70(Unk_NdMessageManager*,U32);
bool sub_0844640(const Unk_NdMessageManager*,U32);
bool sub_0844430(Unk_NdMessageManager*,U32,Unk_NdMessage*);
void sub_08444c0(Unk_NdMessageManager*,U32,I32,U32);
bool sub_0841560(Unk_NdMessageManager*,U32);
float sub_0571430(void*);

// INFERRED: signatures from the call sites, including the hidden result pointers.
// The input block at +0x54 has axes at +0x08 and +0x0c (TU 745).
float sub_0753620(const void*,U32);
float sub_0753650(const void*,U32);
bool sub_074c270(Unk_CameraManager*);
void sub_029fe60(void*,const Unk_Vec4&);
bool sub_029c490(I32,Unk_Vec4*,void*,void*);
void sub_029bf40(I32,bool,bool,ProcessWeaponBase*,float);
Locator sub_02a2370(void*,const Locator&,const I32*,Character*);
Unk_Vec4 sub_02a2860(void*,const Unk_Vec4*);
void sub_02a2bf0(void*,const Unk_Vec4&,const Unk_Vec4&);
void sub_02a2e20(void*);
Locator sub_02a39b0(void*,const Locator&,Character*,float);
void PrePlayerAnimUpdate(CameraControl*,void*);

// Additional TU 340 declarations. GP4. All signatures [I] from the call sites.
#include "unk/camera-probes339.h"
#include "unk/corelib-memory.h"
Unk_Camera339::Result sub_029bcb0(Unk_Camera339::Probes*,Unk_Vec4&,const Unk_Vec4&,Unk_Vec4&);
float sub_1085fb0(float,I32,I32);
void sub_056dd80(void*,void*);
void* sub_06bf260(U32);
const U8* sub_0472930(void*,U32) __asm__("_ZN18Unk_PlayerMoveMode19GetMovementSettingsEj");
extern void* vt_0149c8e0[];
extern U32 g_158a970,g_158a9a4[];
extern Unk_TypeRecord g_158aa68;
extern U8 g_158ab00[];
void sub_029ce40(void*);
void sub_0a26d50(void*) __asm__("_ZN16Unk_CameraConfigD1Ev");
inline void* operator new(size_t,void* p) noexcept { return p; }

#include "unk/anim-layer.h"
U8 sub_0062b50(I32);
U32 sub_06c0f30(const void*);
void sub_056b390(void*);
float sub_0c6f700();
extern U8 g_158a9af;
void sub_07426b0(void*) asm("_ZN13CameraControlC2Ev");
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);

void sub_029ba90(Unk_Camera339::Probes*,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,float,float);
Unk_Binding sub_07e5540(NdGameObject*,StringId32);

NdGameObject* sub_07eaa10(StringId32);

extern float g_151a42c;
extern U8 g_158a9a0;
float sub_0bf8320(float*,float,float,float,float,float);
void sub_0bca690(U32,float*,const float*,U32,const I32*,float);

#include "unk/game-ai.h"
#include "unk/ndlib-io.h"
float sub_0aaf000();
void sub_02f0b70(void*,float);
extern U8 g_158a980[],g_1a85e50[];
void* sub_07e27b0(NdGameObject*);
void* sub_0aa82a0(U32);
bool sub_0aad640(const void*,float*,float*,const Unk_Vec4*);

extern void* const g_1512b40;
extern const Unk_CameraConfig* const g_1512b10;
extern const Unk_CameraConfig* const g_1512d40;
bool sub_029a890(void*);
Unk_Vec4 sub_029a8a0(void*);
void sub_056b500(void*,int,const Unk_Vec4*,const Unk_Vec4*,Unk_Vec2f);
void sub_0571440(void*,float);
bool sub_04b07a0(Character*);

void* sub_04b15a0(Character*);
void sub_0c84640(const char*,...);
