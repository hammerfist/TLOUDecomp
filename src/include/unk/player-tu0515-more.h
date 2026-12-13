#pragma once
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-interactable.h"
void AdjustLeanApPosForPlankLength(NdGameObject* obj, const Unk_Vec4& plank, const Unk_Vec4& pos, Unk_Vec4* outWallPosWs, const Unk_Vec4& rot, const Unk_Vec4& height);
void SetupGapDetectionProbes(Unk_CarryProbe* h, const Unk_Vec4* pos, const Unk_Vec4* dir, float span);
void sub_04f20d0(const Locator* base, Locator* near, Locator* far, float span);
I32 CheckGapDetectionResult(Unk_CarryProbe* h, const Unk_Vec4* pos, const Unk_Vec4* ledge, U32 useLedge, Locator* base, Locator* near, Locator* far, float span);
void SetupPutdownDetectionProbes(Unk_CarryProbe* a, Unk_CarryProbe* b, const Unk_Vec4* pos, float span);
bool FindAdjacentPutdownProbes(Unk_CarryProbe* a, Unk_CarryProbe* b, const Locator* loc, Unk_Vec4* axis, Unk_Vec4* midpoint, Unk_Vec4* normalOut, float span);
void sub_04f3020(Unk_CarryProbe* h, const Locator* loc, float depth);
bool sub_04f37b0(Unk_CarryProbe* h, const Unk_Vec4& pos, Locator* out, Unk_Vec4* ground, bool* found, Unk_Vec4* normalOut, Unk_Vec4* wall);
void sub_04f3fb0(Unk_CarryProbe* h, const Locator* loc);
bool sub_04f41a0(Unk_CarryProbe* h, const Locator* loc, const Locator* top, float* out);
