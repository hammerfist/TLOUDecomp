#pragma once
#include "unk/ai-controller.h"
#include "unk/nav.h"
bool sub_0c75380(const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,const Unk_Vec4&,Unk_Vec4*,Unk_Vec4*);
int sub_0874f90(const Unk_PathWaypoints* path, const Unk_Vec4& center, Unk_Vec4* out, float radius);
const Unk_TapExitAnim* sub_08751d0(Unk_AnimActionController* ctrl, void* p1, const BoundFrame* ref, const Unk_TapExitList* list, BoundFrame* out, U32 channel, bool probe);
bool sub_0876fe0(Unk_AnimActionController* ctrl, const void* data, U32 mode, U32 kind);
