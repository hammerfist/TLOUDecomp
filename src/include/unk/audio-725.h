#pragma once
#include "compat/stdio.h"
#include <string.h>
#include "unk/sfx-process.h"
#include "unk/assert.h"
#include "unk/startup.h"
#include "unk/ndlib-io.h"
#include "unk/memory.h"
#include "unk/hashtable.h"

using Arm725=Unk_1622210;
template<class T> static T& at725(const void* p,U32 off=0) { return *(T*)((U8*)p+off); }
template<class R,class... T> static R call725(void* p,U32 off,T... args) {
    return ((R(*)(void*,T...))at725<void**>(p)[off/8])(p,args...);
}
static U32& flags725(const void* m) { return at725<U32>(m,64); }
static bool ready725(const void* m) { return flags725(m)&1; }
static const I32 kError725=0xcf10000;
static const char kArmFile[]="c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/arm.cpp";
extern "C" void qsort(void*,size_t,size_t,int(*)(const void*,const void*));
struct Scores725 { void* items; I32 capacity,count; };
// Two audio memory blocks, filled in by the common allocator (sub_0008420) and handed out once each
// (sub_0707520 / sub_0707580).  Every field is its own global: each address comes from its own GOT
// slot [V 0x707520, 0x8420].
extern void* g_16221e0; extern U32 g_16221e8, g_16221ec; extern bool g_16221f0;   // block 101: ptr, size, alignment, in use
extern void* g_16221f8; extern U32 g_1622200, g_1622204; extern bool g_1622208;   // block 102

extern U8 g_162a3f8;
extern Arm725* g_1512f18;
struct Unk_Mutex;
bool Lock(Unk_Mutex*,U32);
void Unlock(Unk_Mutex*);
void sub_0c6b160(void*,U64,U32);
void sub_0d0e580(I32,I32);
void sub_0d0fe00(U32);
signed char sub_0d0e4b0(I32);
void sub_0d69590();
I32 sub_0707aa0(Arm725*);
void sub_070b910(Arm725*,U32,float);
void sub_0710f50(Arm725*);
void sub_0713930(Arm725*);
U32 sub_0719d20(Arm725*,U32,const void*);
void sub_0735620();
U64 sub_07355d0(const char*);
I32 sub_0735600(U64);
struct Info729;
I32 sub_07357d0(Info729*,U64);
I32 sub_0735640(U32,U8,U8);
I32 sub_07356c0(void**,U32*);
I32 sub_0735720();
I32 sub_0735770(bool*);
bool sub_0735b40();
using Clock725=U32(*)(Arm725*);
struct Command725 { U16 index; U8 command,mode; U32 flags; U64 args[3]; };

struct Sound725 {
    U32 id,voice;
    U8 pad8[5],state,pad_e[2];
    U64 flags;
    Unk_SoundParams params;
    U32 local;
    U8 tail[0x340-0x15c];
};
static_assert(sizeof(Sound725)==0x340,"sound slot layout");
void sub_0d37d40();
void sub_0d37d50();
void sub_0d15400(U32,U32,float,float);
void sub_0d11890(U32,bool);
void sub_0d113f0(U32);
void sub_0d11350(U32);
void* sub_0d66390(U32);
U32 sub_0d13000(U32,U32);
void sub_0d0e740(U32,U32,I32);
void sub_0d0e650(U32,U32,int8_t*);
U32 sub_0d0ea70(U32,int8_t*);
void sub_0d0ebb0(U32,int8_t*);
U32 sub_0db3740(U32,float*,U32);
U32 sub_0db3560(U32,float*,U32);
U32 sub_0db3ca0(U32,U32*,U32*,U32,U32,U32);
extern U8* g_1bc8ea8;
extern bool (*g_159a128)(U32,Unk_ProcessHandleRec*,U32,U32);
struct DriverGuard725 {
    DriverGuard725() { sub_0d37d40(); }
    ~DriverGuard725() { sub_0d37d50(); }
};

#include "unk/hash.h"
#include "unk/text.h"
#include "unk/ndphys.h"
extern "C" float fmodf(float,float);
static inline float floorf(float x) { return __builtin_floorf(x); }
static inline float sqrtf(float x) { return __builtin_sqrtf(x); }
extern U8 g_16243f0[],g_16244c0[];
extern U8 g_1520500;
extern void* g_1bc6be8;
extern "C" I32 scePthreadMutexUnlock(void**);
const void* sub_0bc4d50(U32,U32,const void*);
void sub_0c84c70(U32,const char*,...);
void sub_0a4e2e0(char*,char);
U32 sub_0db1c80(void*,void*,U32);
bool sub_07062d0(Unk_SoundParams*,const void*,const void*,const void*,bool);
struct Pool725 { U64 bits; U32 pad,stride,count,pad14; U8* data; };
extern Pool725* g_1623f90;
extern float g_1623fb0[],g_16241b0[];
struct Pair725 {
    U32 a,b;
    Pair725 sorted() const { return a>b ? Pair725{b,a} : *this; }
    bool operator==(Pair725 k) const { return (a==k.a && b==k.b)||(a==k.b && b==k.a); }
};
struct Name725 { char name[128]; U32 id; I32 index; float value; bool dirty; };
struct Channel725 { U32 data[4]; };
struct Mix725 { float value; float info[11]; };
using Channels725=Unk_HashTable<Pair725,Channel725>;
using Pairs725=Unk_HashTable<Pair725,U64>;
using MixMap725=Unk_HashTable<U32,Mix725>;
using Names725=Unk_HashTable<U32,Name725>;

extern Unk_BigMallocHeap *g_1623f98,*g_1623fa0,*g_1623fa8;
U32 sub_0d121c0(U32,float*);
const char* sub_0d1d040(void*);
U32* sub_0d1cfa0(void*);
U8* sub_0d1c350(void*);

extern "C" float powf(float,float);
void sub_0735570();
U32 sub_0735980();
extern U8 g_181a770[],g_164a780[];
struct Unk_RenderOptions;
struct Unk_TaskNode;
Unk_TaskNode* sub_0834370(void*);
Unk_TaskNode* sub_0835930(void*,Unk_TaskNode*);
bool sub_0aebb60(const Unk_RenderOptions*);
bool sub_0be1350(I32);
void sub_0c85090(U32,U32);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
void sub_0c6a820(Unk_JobHandle*,I64);
Unk_JobHandle* sub_0c6a5e0(const char*,U32,const char*,I64);
void sub_0711420(Arm725*);
void sub_0712ae0(Arm725*);
void sub_07130d0(Arm725*);
void sub_0713290(Arm725*);
void sub_0713580(Arm725*);
void sub_0d20df0(U32);
void sub_0d20d70(U32,U32);
void sub_0d1fdf0(U32,U32);
void sub_0d17cb0(U32,const void*);
void sub_0d176c0(U32,U32,U32,U32,U32,float,float);
struct BusHandle725 { U64 id; U32 serial; };

extern "C" char* strstr(const char*,const char*);
struct Unk_CastJob;
struct Unk_JobNameRecord;
void sub_0935bc0(Unk_CastJob*);
void sub_0002570(Unk_JobNameRecord*,const char*,void(*)(U64));
extern Unk_JobNameRecord g_1623f78,g_16243b0,g_16243c8;
extern U32 g_1623e48,g_1623e4c,g_1623e50,g_1623e54;
extern U8 g_1623e58[],g_1623f20[],g_1623f50[];
extern U8 g_1520448[];
extern "C" int __cxa_atexit(void(*)(void*),void*,void*);
extern U8* g_1bcb400;
extern "C" I32 sceAudioOutGetPortState(I32,void*);
void sub_0c81050(void*);
void sub_0c81070(void*);
void sub_0c823f0(U32);
void DestroyMutex(Unk_Mutex*);
void sub_0d80430(U64);
void sub_0d0fa60(I32,I32);
void sub_0db04d0();
void sub_0d0e000();
I32 sub_0735560();
void sub_0736d50();
U32 sub_0d1fdc0(U32);
void sub_0d20e10(U32,const void*);
void sub_0d17910(U32);

extern U8 g_1629fa8[];
void sub_0d0ddd0(U32,const void*);
void sub_0d0fda0(U32);
void sub_0d2c160(U32,U32,U32);
void sub_0d2af50(U32,U32,U32,U32,float);
void sub_0d2b130(U32,float,float,float,float,float,float);
void sub_0d2b6e0(U32,float,float,float,float,float,float);
void sub_0d2be20(U32,U32);
void sub_0d2bfc0(U32,float,float);
void sub_0d2ab10(U32,float);
void sub_0d2a220(U32,U32);
void sub_0d2aca0(U32,U32,U32,float,float,float);
void sub_0d2a950(U32,float,float);
void sub_0d2a3d0(U32,U32);
void sub_0d2e110(U32,bool,bool,float,float,float,float);
void sub_0d2d080(U32,U32,float);
void sub_0d2d1a0(float,float,float,float,float,float);
void sub_0d2d2e0(float,float,float,float,float,float);
void sub_0d2d810(bool,bool);
void sub_0d2d910(float,float,float);
void sub_0d2da20(float,float,float);
void sub_0d2dc20(U32);
void sub_0d2dd10(float,float);
void sub_0d2cb70(float);
void sub_0d2de00(float,float);

#include "unk/region.h"
extern "C" float exp2f(float);
extern "C" float _FLog(float,I32);
extern float g_1520504[];
void sub_0736b40(I32,const float*);
void sub_07ffe00(U8*,const Unk_Vec4*,void**,void**,void**,float*,float*,I32*,bool*);
void sub_0801890(U8*,void*);

struct Probe725 { U32 id; U8 type,sample,job,pad; I32 ray; };
extern Probe725 g_1624590[],g_1627290[];
extern I32 g_1629f90[],g_1629f98[],g_1629fa0[];
extern U8 *g_1512f20,*g_1512f28;
Unk_Vec4 sub_09366d0(Unk_CastJob*,I32);
bool sub_0935fa0(Unk_CastJob*);
extern "C" float _FSin(float,I32,U32);

extern float g_15666dc;
struct Regions725 {
    void *first,*second,*area;
    float distance,blend;
    I32 type;
    bool portal;
    U32 a,b;
};

struct Unk_TypeRecord;
extern Unk_TypeRecord g_1645f30,g_15dfc50;
extern U8 g_15dfea8[];

#include "unk/audio-729.h"
struct Unk_WindowContext;
extern float g_152052c;
extern I32 g_1520530;
void sub_0ac4e40(Unk_WindowContext*,U32,float,float,float,float);
void sub_0ac50e0(Unk_WindowContext*,U32,float,float,float,float);
void sub_0ac55d0(Unk_WindowContext*,U32,float,float,float,float);
void sub_0bade40(Unk_WindowContext*,U32,const char*,float,float,float,float,...);
void sub_0bedbc0(U32);
void sub_0bac140(Unk_WindowContext*);
U32 sub_0735a10();
void sub_07357f0(Info729*,U64);
void sub_07358e0(Info729*);
I32 sub_0735960(Stats729*);
bool sub_07359b0(Info729*,bool);
bool sub_07359e0(Info729*,bool);
I32 sub_0735540(const Config729*);
I32 sub_07357b0(U32,void**,U32*,bool);

void sub_0bbf910(void(*)(void*,U32,U32,U64),U32,void*);
void sub_00224f0();

#include "unk/msg.h"
void sub_070e750(Arm725*,U8*,U8**,U8**);

struct Unk_MutexDesc { U32 field_00; char field_04[32]; };
void sub_0c81730(Unk_MutexDesc*,const char*);
void CreateMutex(const Unk_MutexDesc*,Unk_Mutex*);
void sub_0d62f10(void(*)(const char*));
void sub_0d0c6a0(void*,U32,U32);
I32 sub_0d0cdb0(void*);
void sub_0d0e0d0(U32,float);
void sub_0daf6c0(void*,U32,U32);
I32 sub_0daf9d0(U32,U32,void*);
void sub_0db63d0(void(*)(void*),U32);
void sub_0db4d10(const char*,void(*)(I32,U32,U32,const U8*,U32),U32);
void sub_0d0f480(U32,const char*);
extern "C" int sceUserServiceInitialize(void*);
extern "C" int sceUserServiceGetInitialUser(I32*);

float GetProcessDeltaTime();
extern "C" float atan2f(float,float);
extern "C" float acosf(float);
extern "C" float asinf(float);
extern "C" float tanf(float);

#include "unk/bound-frame.h"
extern U8 *g_1512b78,g_16243e0,g_172e520[],g_1a94480[];
extern float g_15204f8,g_15204fc;
struct Unk_CameraManager;
struct Unk_AnimDataSub28;
struct Unk_Float3 { float x,y,z; };
class NdGameObject;
Unk_CameraManager* GetPtr(I32);
bool sub_074a4f0(Unk_CameraManager*);
Process* sub_028c6b0(U32);
void* sub_07dcc00(NdGameObject*);
I16 sub_09c78a0(void*,U32);
const Unk_Vec4* sub_09f6a80(const Unk_AnimDataSub28*,U32);
float sub_0a378e0(U8*,Unk_Float3);
float sub_0c0fbf0(const U8*,U32,bool);
void sub_07ffc20();
void sub_0736500();
void sub_0735e30();
bool sub_0a7fb20(const Process*);
struct Ambience725 { U32 handle,id; U8 flags,pad[7]; const void* areas[2]; };

extern U32 g_1bc8f24;
extern float g_1520528;
void sub_0d0f2b0(U32,float);
void sub_0d0f190(U32,float);
void sub_0d0f120(const char*,I32*,float);
void sub_0d0f540(U32);
void sub_0d0f630(U32);
void sub_0d17930(U32);
void sub_0d0fc30(U32,U32);
void sub_09a3450(float);
U32 sub_0d0e370(U32);

extern bool g_16243e1;
float sub_0d0e2b0(U32,U32,U32);
void sub_071afc0(Arm725*,Sound725*);
struct Layer725 { U32 id; float volume,focus; };
struct Preset725 { U64 name; I32 count; Layer725* layers; };

U32 sub_0d113b0(U32);
U32 sub_0d130e0(void*,I16);
U32 sub_0d11450(void*,I16,const void*,I32);
void sub_0db4af0(U32,const void*,U32);
void sub_0d11c50(U32,const void*);
void sub_0db3b40(U32,I32);
void sub_0db43b0(U32,float);
void sub_0db4240(U32,U32,U32);
void sub_0d148e0(U32,I32,U32,float);

struct Frame725 {
    Arm725* m;
    Sound725* sound;
    U32 flags;
    U32* cfg;
    float* params;
    U8* listener;
    bool flat,attached,player,stream;
    bool pitchChanged;
    float mix,focus,distance,level,falloff,wet,width,angle,elevation,pitch,indoor;
    void* bank;
    U32 index;
    struct Variables { U32 count; struct Entry { U32 key; float value; } entries[8]; } variables;
    alignas(16) U8 update[0x120];
};
