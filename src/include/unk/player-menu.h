#pragma once
#include "unk/process.h"
#include "unk/level.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/camera.h"
#include "unk/startup.h"
#include "unk/render.h"
#include "unk/game-trophy.h"
#include "unk/game-net.h"
#include "unk/game-effect.h"
#include "unk/ndlib-util.h"
#include "unk/ndlib-io.h"
#include "unk/script.h"
#include "unk/assert.h"

void sub_059d150(Unk_DMenu*);
void ResetStats(void*,I32,U32);
void sub_04f9950(void*,void*,bool);
void sub_04f8f30(void*);
void sub_049c6d0(I32);
Unk_ProcessHandle sub_049c760(I32);
void sub_0749b30(Unk_CameraManager*);
void sub_0749df0(Unk_CameraManager*);
extern Unk_ProcessHandle g_164a9c8;
extern U8 g_15e0f88[];
void sub_0483720(void*) __asm__("_ZN14Unk_AnimUseLog11sub_0483720Ev");

class ProcessDrawTiltInfo : public Process {
public:
    virtual ~ProcessDrawTiltInfo();
    virtual I32 vf_60(Unk_ProcessSpawnInfo*);
    virtual U32 vf_80();
    virtual void ProcessUpdate();
    U8 m_unk[0xe0-sizeof(Process)];
};

extern U8 g_15206d0, g_15206d1, g_172d860, g_15f7801, g_15f7802;
extern float g_15202e4, g_15202e8, g_15202ec, g_15202f0;
extern I32 g_1520284;
struct Unk_Havok;
extern Unk_Havok g_1512ea8;
const void* LookupPointer(U32);
bool sub_051c2a0(Unk_DMenuItem*, I32);

bool sub_0519b50(Unk_DMenuItem*, I32);
I32 sub_051c4b0(Unk_DMenuItem*, I32, I32);

#include "unk/game-weapon.h"
extern bool g_152027f;
struct Unk_ProcessHandleOut;
U32 sub_0a75b90(StringIdSelection*, Unk_ProcessHandleOut*, U32);
bool sub_01ad8d0(Unk_PlayerDismemberment*, const Unk_DismembermentHit*);
void sub_07a05b0(Unk_LevelMgr*, const char*, bool);
U32 sub_0bee150(U32);
bool sub_0519250(Unk_DMenuItem*, I32);
bool sub_0519650(Unk_DMenuItem*, I32);
bool sub_05198d0(Unk_DMenuItem*, I32);
bool sub_0519a10(Unk_DMenuItem*, I32);
bool sub_0519a80(Unk_DMenuItem*, I32);
bool sub_0519cf0(Unk_DMenuItem*, I32);
bool sub_051c400(Unk_DMenuItem*, I32);
bool sub_051c500(Unk_DMenuItem*, I32);
I32 sub_051c6d0(Unk_DMenuItem*, I32, I32);
