// gamelib TU 975. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include <math.h>
#include <string.h>
#include "unk/camera.h"
#include "unk/state-script.h"
#include "unk/gl-capture-state.h"
extern Unk_CutsceneCapture g_163a6e0;
extern Unk_CaptureSavePng g_163ab88;
extern float g_15204f8;
extern Unk_CameraConfig g_16e4540;
CameraControl* sub_074e010(Unk_CameraManager*, Unk_CameraConfigRef);
void sub_07552d0(Unk_CutsceneClock*, bool);
void sub_08e42f0(I32);
void sub_08cd610(void*, bool);
void sub_08ce0a0(void*, const Unk_ParticleRef*, bool);
void sub_0c84610(U32);
void sub_0c84640(const char*, ...);
void sub_0a74ea0(char*, size_t, const I32*);
float GetProcessDeltaTime();
float sub_07229d0(Unk_1622210*, U32);
void* sub_07e0050(Process*);
void sub_0ad0d10(IDrawControl*);
void sub_0ad0d90(IDrawControl*, U32);
void OverrideApOrigin(Unk_SsAnimateParams*, const BoundFrame&);
void sub_0becb40(void**, void*);
void sub_0a0cac0(void*, bool, bool, bool, bool, void*, float, float, float);
void* sub_0a0ccd0(void*, U32);
Unk_Vec4 sub_0cd19b0(const Unk_Vec4&, const Unk_Vec4&, const Unk_Vec4&);
Unk_Vec4 sub_0c6e230(const Unk_Vec4&, const Unk_Vec4&, bool);

struct CsLightTrack {
    const char* name;
    U32 kind, index;
    float (*samples)[9];
};
struct CsCameraStart : Unk_CameraStartInfo {
    Unk_ProcessHandle owner;
};
