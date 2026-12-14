// gamelib TU 748. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
// Constructor and base destructor calls at 0x7555e0, storage sizes from stack slots.
void InitController(void*) asm("_ZN20NdCutsceneControllerC2Ev");
void InitLoader(void*) asm("_ZN16NdCutsceneLoaderC2Ev");
void InitCutscene(void*) asm("_ZN10NdCutsceneC2Ev");
void InitActor(void*) asm("_ZN15NdCutsceneActorC2Ev");
void DestroyDrawable(void*) asm("_ZN16NdDrawableObjectD2Ev");
void DestroyProcess(void*) asm("_ZN7ProcessD2Ev");
void DestroyGameObject(void*) asm("_ZN12NdGameObjectD2Ev");
void InitClock(void*, bool) asm("_ZN5ClockC2Eb");
void sub_07598e0();
