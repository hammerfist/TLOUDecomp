// game/save declarations. Owner pending9. INFERRED types from call sites.
#pragma once
#include "unk/game-object.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"
inline void* operator new(size_t,void* p) noexcept {return p;}
namespace {
template<class T> T& at(void* p,int off) {return *(T*)((U8*)p+off);}
template<class R,class... Args> R vf(void* p,int off,Args... args) {
    return (*(R(***)(void*,Args...))p)[off/8](p,args...);
}
}

#include "unk/save.h"
#include "unk/game-trophy.h"
#include "unk/game-chapters.h"
#include "unk/nd-frame-state.h"
#include "unk/gamelib-tasks.h"
#include "unk/nd-message-manager.h"
#include "unk/sfx-process.h"
#include "unk/state-script.h"
#include "unk/assert.h"
#include "unk/level.h"
#include <stdio.h>
#include <string.h>
extern U8 *g_156abe0,g_1677038[],g_1590223,g_158d680[];
U32 sub_0841540();
bool sub_0844380(Unk_NdMessageManager*,U32,Unk_NdMessage*,U32*);
void sub_08441f0(Unk_NdMessageManager*,bool);
void sub_08444c0(Unk_NdMessageManager*,U32,I32,U32);
void sub_0775bf0(Unk_SsManager*);
void sub_0650f30(void*);
void sub_0650e80(void*);
void sub_0651ac0(void*);
void sub_0653f60(void*) __asm__("_Z11sub_0653f60P8Times631");
void sub_0653f90(void*) __asm__("_Z11sub_0653f90P8Times631");
void sub_06538d0(U32,void*);
void sub_0653820(U32,void*,Unk_SerialSaveData*,void*,void*,void*,void*);
U32 sub_0653d80(U32);
void sub_0a74c90(Clock*) __asm__("_ZN5ClockC2Ev");
bool sub_030f880(void*,Unk_TaskNode*);
void sub_031be40(void*,const char*,bool,U32,U32,float,float,float,float);
void sub_031bfc0(void*);
bool sub_0062a30();
Unk_SaveStoryId GetStory(void*);

#include "unk/text.h"
#include "unk/game-tasks.h"
extern U8 g_1518510[],g_181a770[],g_15ffd10[],g_15ea780[],g_181dc20[],g_15eed78[];
void sub_0bcc740();
void sub_00360c0(void*);
void sub_0021b20();
bool sub_04f4af0(void*,I32,U32);
I32 sub_0b3cba0();
void sub_0b3a670(float);
void sub_0021670();
void sub_00339a0(void*,const void*) __asm__("_Z11sub_00339a0PvPKN8extras278SnapshotE");
void sub_04f4880(void*);
bool sub_0650080(void*,I32) __asm__("_Z11sub_0650080P8Tasks631i");
bool sub_064fda0(void*,I32) __asm__("_Z11sub_064fda0P8Stats631i");
void sub_04f6990();

U32 sub_04f6c00(void*,bool);
void sub_04f6e10(void*,bool,U32,U32*,I32*);
struct Store687 { U32 fields[14]; };
Store687 sub_0033970(void*);
const char* sub_03fda80(I32);
void sub_0653740(void**,void**,void**,void**,void**,void**,void**);
void sub_0652200(U32);
void sub_0651140(void*);
void sub_06517a0();
bool sub_08333b0(Unk_TaskGraph*,const char*);
U32 sub_0653cd0(U32,const Unk_SaveStoryId&);
