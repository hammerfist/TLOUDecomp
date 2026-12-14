#pragma once
#include "unk/game-ai.h"
#include "unk/game-object.h"
#include "unk/state-script.h"
#include "unk/ailib.h"
#include "unk/render.h"
#include "unk/level.h"
#include "unk/spline.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"
#include "../../shared/corelib/memory/allocator-heap.h"
#include "../../shared/ndlib/memory/relocatable-heap.h"
#include <string.h>

extern U8 g_16155a0[];
extern U32 g_15204e0;
void sub_06df3e0(void*);
void sub_06df430(void*);
void sub_06df4b0(void*);
void sub_06df4f0(void*);
U32 sub_06df500(void*,Character*,float,float);
Process* sub_06df720(void*,U32);
void sub_06df7b0(void*,Character*,U32);
Process* sub_06df8e0(void*,U32);
Process* sub_06df9b0(void*,U32);
bool sub_06dfbe0(void*,Character*,U32,float,float);
void sub_00e71d0(void*,I32);
bool sub_00f1e30(Character*);
void sub_00ff8e0();
struct Unk_PlayerJoypad;
void sub_07be240(float,float,Unk_PlayerJoypad*,I32,U32);
void sub_0935e50(Unk_CastJob*,const char*,I32,const char*,I32);
void initCast117(void*) asm("_ZN13Unk_958RayJobC1Ev");
void openCast117(Unk_CastJob*,U32,U32,U32,U32,void*,int) asm("_ZN13Unk_958RayJob4OpenEjjjjPvi");
void destroyCast117(void*) asm("_ZN12ICollCastJobD2Ev");
void waitCast117(void*) asm("_ZN12ICollCastJob11sub_0927f80Ev");
U32 rayCount117(void*) asm("_ZNK13Unk_RayCaster17GetNumEnabledRaysEv");
U32 setupRay117(void*,Unk_CastJob*,U32) asm("_ZN13Unk_RayCaster15SetupRaycastJobEP14Unk_RayCastJobj");
void finishRay117(void*,Unk_CastJob*) asm("_ZN13Unk_RayCaster24ProcessRaycastJobResultsEPK14Unk_RayCastJob");

namespace SimpleMgr {
using V=Unk_Vec4;
template<class T> inline T& at(void* p,int off) {return *(T*)((U8*)p+off);}
template<class R,class... Args> inline R slot(void* p,int offset,Args... args) {
    return ((R(*)(void*,Args...))(*(void***)p)[offset/8])(p,args...);
}
inline Unk_CastJob* job(void* p){return (Unk_CastJob*)((U8*)p+0x50);}
inline SimpleGridHash* grid(){return at<SimpleGridHash*>(g_16155a0,0xa000);}
inline Character* npc(U32 index){return sub_00ed3e0(sub_06df8e0(g_16155a0,index));}
inline void* caster(void* n){
    RECON_ASSERT(at<void*>(n,0x860),"m_pRayCaster",".\\game/ai/simple/simple-npc.h","GetRayCaster",0xb8);
    return at<void*>(n,0x860);
}
}

Process* sub_0a759e0(StringIdSelection*);

void sub_06df170();
void sub_06df180();
void sub_06df1c0();
void* sub_06dfaa0(void*,U32);
void sub_00f8860(Character*);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
extern I32 g_1519ac8;
extern bool g_1615590;
extern U8 g_1646234[];
