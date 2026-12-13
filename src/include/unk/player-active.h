// TU 548. Player::Active and shared player state callbacks.
#pragma once
#include "unk/player-main.h"
#include "unk/ndlib-io.h"
#include "unk/startup.h"
#include "unk/camera.h"
struct Unk_PlayerActive : Unk_PlayerStateBase {
    ~Unk_PlayerActive() override;
    void Update() override {sub_054ca70(this);}
};
extern U8 g_15f7680,g_164a780[],g_15dee08[];
extern U8* const g_1512a10;
U32 sub_04a5620(Character*);
void sub_04aa590(Character*);
void sub_04aa990(Character*);
void sub_04b2e10(Character*);
bool sub_04f4860(void*);
bool sub_08359e0(void*,U32);
void sub_0610e40(Unk_GameHud*,float,float);
void sub_0549300(Character*);
void sub_0548dd0(Character*);



#include "unk/script.h"
void sub_0735e00(I32,float);
bool sub_0314600(const void*);
bool sub_07bd8a0();
float sub_064fc70();
void* sub_09fa7c0(void*);
struct Unk_ActiveShake {
    U32 name,animation;
    float start;
    bool stop;
    U8 pad[3];
    U32 id;
    float target,speed,fadeIn,fadeOut;
};



extern U8 g_15f767b;
extern float g_15f767c;
extern I32 g_158a9a4[];
void sub_02a5cb0(void*,U32,const BoundFrame*,void*);



extern U8 g_15f7699;
const void* sub_07a9a80_prop(const void*,I32) __asm__("_ZNK15Unk_PropControl11sub_07a9a80Ei");
void* sub_06c1070(void*);
struct Unk_MultiBulletSpawn;
struct Unk_PelletTargets;
void sub_06aa8c0(const Unk_MultiBulletSpawn*,Unk_PelletTargets*);
void* operator new[](size_t);



void sub_07bf4b0(Character*,U32,U32);
void sub_04b0f00(Character*);
void* sub_07e05f0(Process*);
bool sub_0a053b0(void*,void*,U32);



extern U8 g_15f7698;
bool sub_04f4e00(void*,I32,U32,U32);
bool sub_04f6120(void*,U32);
U32 sub_04b7a70(void*,Unk_Targetable**,U32,bool,bool) __asm__("_ZNK17Unk_TargetManager11sub_04b7a70EPP14Unk_Targetablejbb");



#include "unk/sfx-process.h"



// The shared +0x88 declaration omits rsi. At 0x5490be rsi points to
// three probe starts followed by three ends. Preserve the member symbol.
void sub_0549480(Unk_PlayerStateBase*,Unk_Vec4*) __asm__("_ZN19Unk_PlayerStateBase5vf_88Ev");



void sub_0acf930(IDrawControl*);
void sub_0acfd80(IDrawControl*);
void sub_046eb70(Character*);
void sub_046e830(Character*,I32);



#include "unk/text.h"
Unk_NetPlayerTracker* sub_03ecb60(void*,I32);
void* sub_03898a0(Unk_NetPlayerTracker*,U32,I32*);
void* sub_0382460(Unk_NetPlayerTracker*,I32);
const char* sub_038ae20(Unk_NetPlayerTracker*,Unk_NetPlayerTracker*);
bool sub_0612d50(Unk_GameHud*,I32,void*,void*,I32,const I32*);
bool sub_0389de0(Unk_NetPlayerTracker*,Unk_ProcessHandle);
void sub_0438ab0(Unk_ProcessHandle,Unk_ProcessHandle,Unk_ProcessFrames);


#include "unk/ndlib-fx.h"
extern U8* const g_1512af0;
extern U8* const g_1512b78;
extern U8 g_15f7682,g_15f7683[],g_15ffd10[];
void sub_04b0f50(Character*);
void sub_0474230(Unk_PlayerMoveMode*,U32);
void sub_0474190(Unk_PlayerMoveMode*,U32);
void sub_0472bc0(Unk_PlayerMoveMode*,bool);
void sub_046ce20(Character*);
void sub_057ec70(void*);
void sub_057eba0(void*,Character*);
void sub_04ccd00(Character*);
float sub_09a3670();
void sub_07edb50(void*,float,void*) __asm__("_ZN17Unk_LipSyncWeight6UpdateEfPv");
void sub_04aeb10(Character*);
void sub_04ae760();
void sub_04a5900(Character*);
void sub_04d5030(void*,Character*) __asm__("_ZN11Unk_04d4e606UpdateEP9Character");
void sub_04d5930(void*,Character*) __asm__("_ZN11Unk_04d4e6011sub_04d5930EP9Character");
void sub_0c823f0(U32);
void sub_05f81a0(Process*);
void sub_0684e20(void*);
void sub_0566870(void*,Character*);
void sub_04a41e0(Character*,float);
void sub_0469c00(Character*);
void sub_04b2f10(Character*);

void sub_04a6750(Character*,U32);

#include "unk/state-script.h"
#include "unk/game-interactable.h"
#include <math.h>
void sub_06107c0(Unk_GameHud*,I32,I32,float,float);
void sub_06107f0(Unk_GameHud*,I32,I32,I32,I32,float);
void sub_0610820(Unk_GameHud*,float,float);
void sub_0610840(Unk_GameHud*,float);
I32 sub_06c1220(const void*);
U32 sub_06c0f30(const void*);
struct Unk_54efc0Entry;
I32 sub_054efc0(const void*,I32,Unk_54efc0Entry*,I32);
bool sub_064c2b0();
void* sub_0699380(Process*);
void sub_05469d0(Character*);
