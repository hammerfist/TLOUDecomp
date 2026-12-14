#pragma once
#include "unk/startup.h"
#include "unk/simple-vox.h"

template<class T> static T& at16(const void* p,U32 offset=0) { return *(T*)((U8*)p+offset); }
template<class R,class... T> static R call16(void* p,U32 offset,T... args) {
    return ((R(*)(void*,T...))at16<void**>(p)[offset/8])(p,args...);
}
using Map16=Unk_HashTable<U32,void*>;
using TimeMap16=Unk_HashTable<U32,U32>;
static bool g_1566d6c;
static const char kVoxFile16[]="c:/perforce/discbot02/t1ps4final-1.11/shared/src/common/audio/vox.cpp";

#include "unk/dmenu.h"
void sub_0a28a30(Unk_172e1b0*,I64);
extern "C" long strtol(const char*,char**,int);

#include "unk/facts.h"
extern Unk_TaskMgrLock g_1567820;
struct PreRoll16 {
    Unk_ProcessHandle handle;
    U64 field_10;
    U32 id;
};
struct Queue16 {
    void* requests[64];
    PreRoll16 ring[64];
    I32 count,start,end;
    bool processing;
};
static_assert(__builtin_offsetof(Queue16,processing)==0xa0c,"request layout");

#include "unk/state-script.h"
struct Guard16 {
    Guard16() { if (!g_1622008[19]) g_1567820.Lock(); }
    ~Guard16() { if (g_1567820.m_owner) g_1567820.Unlock(); }
};
struct Unk_LipsyncFrame { U32 m_timeMs; U8 m_data[12]; };
Unk_LipsyncFrame GetLipsyncArticulation(Unk_ProcessHandleRec*,U32);
U8 sub_0062b50(I32);
void sub_0023e00(void*,bool);
extern void* vt_14748f8[];
// The classes live entirely in their original TUs. Bind the C++ member symbols.
void setVoxConversation16(Process*,const ConversationHandle*) asm("_ZN10VoxProcess11sub_001b240EPK18ConversationHandle");
void destroyBase16(void*) asm("_ZN21Unk_VoxControllerBaseD1Ev");
void constructBase16(void*) asm("_ZN21Unk_VoxControllerBaseC2Ev");

extern U8 g_15678d9;
Character* sub_00ed3e0(Process*);

inline void* operator new(size_t,void* p) noexcept { return p; }
static U32 g_1566728;
static Unk_ProcessHandle g_15667c0;

#include "unk/game-ai.h"
#include "unk/bound-frame.h"
#include "unk/render.h"
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
extern U8 g_16006c0[];
bool sub_00d3140();
void* sub_07dc960();
struct Unk_PlayerMoveMode;
Character* GetPlayer(I32);
bool sub_0472f90(Unk_PlayerMoveMode*);
bool sub_04aed90(Character*);
void sub_0030230(void*);
extern void *vt_1474758[],*vt_1474b30[];
extern Unk_TypeRecord g_1567ee0;
extern U32 g_15666e0;
extern volatile I64 g_15666f0;
extern U8 g_1566bd0[];

extern void* vt_1474a80[];
extern bool g_15678d8;
void sub_0030160(void*,I64,U64,U64);
void sub_0030100(...);
void fire16(void*,U32,bool) asm("_ZN18VoxCallbackContext19FireAndDestroyChainEjb");

extern I32 g_171fad0;
extern struct Unk_MeshTableEntry g_17164d0[];

extern U8 g_15678d6;
void* sub_07e0050(Process*);

extern I32 g_1566040,g_1566044;
bool sub_03f3780(void*);
struct Unk_SubtitleHeader {
    U32 m_magic,field_04;
    U8 m_version,pad_09[3];
    U32 field_0c,field_10,field_14,field_18,m_numLines;
};
struct Unk_SubtitleLine { U32 m_data[4]; };
bool GetSubtitleInfo(Unk_ProcessHandleRec*,U32,Unk_SubtitleHeader*,I32,Unk_SubtitleLine*);

struct Unk_VoxSpawnParams { U8 m_data[0x50]; };
struct Unk_VoxSpawnInfo : public Unk_SfxSpawnInfo {
    Unk_VoxSpawnInfo(const Unk_VoxSpawnParams*,U64,U32,U32);
    ~Unk_VoxSpawnInfo();
    Unk_VoxSpawnParams m_params;
    U32 field_270,pad_274;
    U64 field_278;
    ConversationHandle field_280;
};
void initVoice16(Process*,U32,U32) asm("_ZN10VoxProcess11sub_001b870Ejj");
extern U8 g_15678f0[],g_15678d3;

#include "unk/game-net.h"
Unk_NetPlayerTracker* sub_03ecb60(void*,I32);
extern int8_t g_1518418[16];

Clock* sub_0a74fc0();
extern void* g_1567fa0;
void sub_0016b00(void*,U32,FactDictionary*,const ConversationHandle*,void*);
void PlayNextDialog(void*,ConversationHandle*,const U32*,FactDictionary*,bool,void*);

extern U8 g_15678d0,g_15678d1,g_15678d2,g_15678d7;
extern U64 g_15678c8;

extern struct Unk_156a480_target* g_156a480;
extern struct Unk_156a488_target* g_156a488;
bool sub_04ad150(U32);
bool sub_021ef00(void*,Unk_ProcessHandle,Unk_AiFrame);
void sub_01d0bb0(U32,const Unk_Vec4*,Process*,I32,float);
void sub_03d8e30(Process*,U32,I32,float,float,bool);
U8 sub_0062a50();
