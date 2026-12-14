// TU8 script native dependencies. pending6.
#pragma once
#include "unk/gamelib-script.h"
#include "unk/game-object.h"
#include "unk/anim-layer.h"
#include "unk/state-script.h"
#include "unk/sfx-process.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"
#include "unk/assert.h"
extern int g_1647b98;
extern U8 g_1565d90[];
bool sub_04ad150(U32);
U8 sub_0062b50(I32);
U64 sub_07e3dd0(NdGameObject*);
void* sub_07dcc00(NdGameObject*);
float sub_0c6f700();
void sub_0bbd5a0(Unk_ScriptValue*);
void sub_0021fe0(U32,U32);
void sub_0021f90(float);
I32 sub_0022ec0(U32);
const void* sub_0021800(U32);
bool sub_0014fb0(void*,U32);
void RequestDialog(void*,U32,I32,const U32*,const struct FactDictionary*,const ConversationHandle*,void*);
