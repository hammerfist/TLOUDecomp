#pragma once
void* operator new(size_t, void*);
#include "unk/process.h"
struct Unk_156a488_target;
extern Unk_156a488_target* g_156a488;
extern U8 g_156a490[];
void sub_042b110(Process*);


void* sub_07e05f0(Process*);
class Unk_14ba6f0;
struct Locator;
void sub_04bc3c0(Unk_14ba6f0*, bool);
void sub_04be560(Unk_14ba6f0*, float);
bool sub_04bf4f0(Unk_14ba6f0*, Locator*, bool);


#include "unk/script.h"
struct Unk_NetPlayerTracker;
extern U8 g_15d5d40[];
Unk_NetPlayerTracker* sub_03f4800(void*, Process*);
struct Unk_NavMesh;
struct NavPolyHandle;
Unk_NavMesh* sub_08991b0(const NavPolyHandle*);


#include "unk/state-script.h"
extern U8 g_15eed78[];
extern void *vt_014b9218[], *vt_014bd8a0[], *vt_014b4f38[], *vt_014b4fa8[];
void sub_0499d40(void*);
Unk_AnimTrack sub_0588dc0(Character*, U32, Unk_AnimTrack*, void**);


#include "unk/game-net.h"
#include "unk/particle-ngen.h"
Unk_Vec4 sub_02c1b50(const Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,I32,float);
#include "unk/game-weapon.h"
bool sub_04bd900(Unk_14ba6f0*);

extern U8* const g_1512a18;
bool sub_04be400(Process*);

#include "unk/facts.h"
extern U8 g_1565d90[];
extern ConversationHandle g_16207d0;
extern Unk_ProcessHandle g_164a9c8;
float sub_0c6f700();
float sub_1085fb0(float, I32, I32);
