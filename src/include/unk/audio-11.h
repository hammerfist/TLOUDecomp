#pragma once
// VoxProcess private dependencies. Data and parameter roles inferred.
class Character;
void* sub_0023ae0(Character*,U32);
void sub_002c840(void*,Unk_ProcessHandleRec*,U32);
void sub_0030100(...);
void sub_0764790(SsInstance*);
void* allocCallback11() asm("_ZN18VoxCallbackContext5AllocEv");
void RequestNextDialog(void*,const ConversationHandle*,void*,const void*,U32,void*);
extern U8 g_1568008[];
extern U8 g_1565f68[];
#include "unk/script.h"
extern U32 g_1566040,g_1566044;
extern U8 g_15dee08[];
extern const U8 g_108cd20[];
bool sub_0027590(void*);
Unk_ProcessHandle sub_00275a0(void*);
U8* sub_00223e0(I32,I32);
U8* sub_00223b0(I32);
char* VoxGetLineDebugName(U32);
bool IsVoxLineInBank(U32);
Process* sub_0026d10(void*);
void sub_00289d0(void*,const ConversationHandle*);
U32 sub_0763720(SsInstance*,Unk_SpawnInfo_14ed1f0*,Process*,StringId32,const Unk_SsWatchArray*);
StateScript* sub_0763bc0(SsInstance*);
void sub_0768760(SsInstance*);
bool sub_0017c80(void*,const ConversationHandle*,const FactDictionary*,NdGameObject*);
void sub_00134e0(Unk_Event*,U32,Unk_ProcessHandleRec*,U32);
Character* GetPlayer(I32);
void sub_002c5c0(void*,void*,void*,Unk_ProcessHandleRec*,U32);
void sub_002c970(void*);
bool sub_0014fb0(void*,U32);
extern float g_1518428,g_151842c;
extern U8 g_1518430[],g_1518440[],g_1518450[],g_1518460[],g_1518470[];
