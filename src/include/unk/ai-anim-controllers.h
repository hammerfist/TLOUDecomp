// NPC animation controllers and components (game/ai/controller and game/ai/component).
// NOT an original header. Owner pending2. [V] accessed offset, [I] inferred role.
#pragma once
#include "unk/ai-controller.h"
#include "unk/anim-layer.h"
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/gamelib-anim.h"
#include "unk/gamelib-script.h"
#include "unk/script.h"
#include "unk/assert.h"
#include <math.h>

namespace Unk_Ctrl {
template<class T> inline T& at(void* p, int off) { return *reinterpret_cast<T*>((U8*)p+off); }
template<class R,class...A> inline R slot(void* p,int off,A... args) {
    return at<R(*)(void*,A...)>(*(void**)p,off)(p,args...);
}
inline I32 now(void* p) { return at<I32>(at<void*>(p,0xb0),0x10); }
inline void* anim(void* p) { return sub_07dcc00((NdGameObject*)p); }
inline float wrap(float x) {
    x=fmodf(x,360.f);
    return x<-180.f?x+360.f:x>180.f?x-360.f:x;
}
inline __m128 axisZ(__m128 q) { return UnkQ_Rotate(q,_mm_setr_ps(0,0,1,0)); }
inline __m128 axisX(__m128 q) { return UnkQ_Rotate(q,_mm_setr_ps(1,0,0,0)); }
inline float dot(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
inline __m128 unit(__m128 a,__m128 b) { return UnkV_NormalizeOr(a,UnkV_Dot3(a,a),b); }
}

#include "unk/nav.h"
U32 sub_0c6f800();
float sub_0a0c2b0(const void*);
const void* sub_0a0c330(const void*,U32);
float sub_09d4630(const void*);

#include "unk/corelib-memory.h"
bool sub_0135b60(Character*,const char*);
bool sub_0136bf0(Character*);
void sub_0137d00(Character*,const Locator*,Locator*);
U32 sub_01be830(void*,const Locator*);
I32 sub_0104b20(I32,I32);

// TU 226's local MovePerformance and its collision job. ABI declarations for the
// constructor, registration, candidate query and teardown used by the controllers.
void npcMpInit(void*) __asm__("_ZN19Unk_MovePerformanceC2Ev");
bool npcMpAdd(void*,NdGameObject*,U32,U32) __asm__("_ZN19Unk_MovePerformance8AddTableEP12NdGameObjectjj");
bool npcMpRemove(void*,NdGameObject*,U32) __asm__("_ZN19Unk_MovePerformance11sub_01cc140EP12NdGameObjectj");
U32 npcMpCount(void*) __asm__("_ZN19Unk_MovePerformance11sub_01cca10Ev");
U32 npcMpQuery(void*,NdGameObject*,const void*,const void*,I32,U32,void*) __asm__("_ZN19Unk_MovePerformance11sub_01ccaa0EP12NdGameObjectPKvS3_ijP17Unk_MpPerformance");
void npcMpJobEnd(void*) __asm__("_ZN12ICollCastJobD2Ev");
float GetProcessDeltaTime();
void sub_01a15a0(Unk_TraversalController*);
void sub_01a15e0(Unk_TraversalController*,TraversalActionPack*);
void sub_01a1e40(Unk_TraversalController*,TraversalActionPack*);

void sub_016b3d0(Unk_TraversalController*,TraversalActionPack*);
void sub_016bb10(Unk_TraversalController*,TraversalActionPack*);
