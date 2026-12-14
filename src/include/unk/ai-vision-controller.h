#pragma once
// TU 206, vision checks. Field roles inferred from NPC manager dispatch and result consumers.
#include "unk/ndlib-util.h"
#include "unk/game-object.h"
#include "unk/game-ai.h"
#include "unk/nav.h"
#include "unk/ai-coordinator.h"
#include "unk/assert.h"
#include "unk/script.h"

struct Unk_PlayerMoveMode;
bool sub_0473060(Unk_PlayerMoveMode*);
void sub_01a33b0(void*);
namespace Vision206 {
using V=Unk_Vec4;
using Vec=__m128;
template<class T> inline T& at(const void* p,int offset){return *(T*)((U8*)p+offset);}
template<class R,class... A> inline R slot(void* p,int offset,A... args){
    return ((R(*)(void*,A...))at<void**>(p,0)[offset/8])(p,args...);
}
inline Character* owner(void* p){
    return (Character*)Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,0x808),at<U32>(p,0x810));
}
struct Samples {
    U32 ids[32];
    float weights[32];
    V points[32];
    U32 count;
};
}

#include "unk/ai-vision.h"
bool sub_0bebb00(const Unk_TypeRecord*,U32);

U32 sub_086a2e0(Unk_NavCharacter*);

bool sub_00bb500(Character*);
U32 sub_01a39b0(void*,Character*,Vision206::Samples*);
bool sub_0a7f180(const Process*,StringId32);

struct Unk_CoverActionPack;
const Unk_ActionPack* sub_0868840(const Unk_NavCharacter*);
const Unk_CoverActionPack* sub_00c81c0(const Unk_ActionPack*);

#include "unk/ailib.h"
Unk_AiEntity* sub_021cab0(void*,Unk_ProcessHandle);
void sub_021d480(void*,Unk_AiVisionStimulus*);

#include "unk/ndphys.h"
#include "unk/startup.h"
#include "unk/anim-layer.h"
struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
Unk_Vec4 sub_08a7490(const Unk_CoverActionPack*);
I32 sub_0649970();

I32 sub_07e00e0(Process*,StringId32);

extern U8 g_157de68;
Locator sub_074a020(I32);
bool sub_001b080(StringIdSelection*,Unk_ProcessHandleRec*,U32);
