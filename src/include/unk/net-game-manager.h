// Net game manager (TU 424). Reconstructed by netlead.
// INFERRED: local views for the observed offsets. Roles and parameter
// types are provisional unless already declared in game-net.h.
#pragma once
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/save.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include "unk/corelib-memory.h"
#include <string.h>
#define GAME_MGR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-game-manager.cpp"
const void* LookupPointer(U32);
#include "unk/game-weapon.h"
extern "C" double difftime(I64,I64);
extern U8 g_151dc18;
void sub_0381680(Unk_NetPlayerTracker*);
void sub_03e71a0();
U8* sub_03f4b10(void*);
void sub_03ff880(void*);
const U8* sub_03f9400(void* mgr);
bool sub_03fdb10(Process*,void*);
void sub_03ecc20();
namespace Unk_Mgr {
template<class T> inline T& field(void* p, size_t offset)
{
    return *(T*)((U8*)p+offset);
}
template<class T> inline const T& field(const void* p, size_t offset)
{
    return *(const T*)((const U8*)p+offset);
}
struct Table { I32 count; U8* entries; };
inline U8* rules(void* mgr)
{
    const auto* list = (const Table*)LookupPointerOrDefault(0x3b9a067d,nullptr);
    if (!list)
        return nullptr;
    I32 index = field<I16>(mgr,0x5740);
    return index>=0 && index<list->count ? list->entries+index*0x78 : nullptr;
}
inline Unk_NetPlayerTracker* tracker(void* mgr,U32 i)
{
    return (Unk_NetPlayerTracker*)((U8*)mgr+0x60+i*0xad0);
}
inline I32 topStat(void* mgr,U32 offset)
{
    I32 count = sub_03ee440(mgr);
    I32 best = 0, index = -1;
    for (I32 i=0; i<count; ++i) {
        I32 value = field<I32>(g_15c3b60,offset+i*0x24c);
        if (value==best)
            index = -1;
        if (value>best) {
            index = i;
            best = value;
        }
    }
    return index;
}
inline void logEvent(I32 type=1)
{
    sub_0c84ff0(0x16,type);
    sub_0c84ff0(0x16,0);
}
}
struct Unk_MgrEntry { U32 data[5]; };
struct Unk_156a488_target;
struct Unk_156a480_target;
extern Unk_156a488_target* g_156a488;
extern Unk_156a480_target* g_156a480;
void sub_0c84610(U32);
void sub_0c84a70(const char*,...);
void sub_03f6e80(void*,void*,U32);
void sub_0427930(Process*);
const Unk_Mgr::Table* sub_03f8390(void*);
Unk_NetPlayerTracker* sub_03f4190(void*,const char*,bool);
void sub_0be0370(I32);
void sub_0be01c0();

extern U8 g_15eed78[];
struct Unk_HudMessage;
extern Unk_HudMessage g_181dd64;
void sub_0af3270(Unk_HudMessage*,U32,I32);
struct Unk_1568970;
extern Unk_1568970 g_1568970;
void sub_0a307a0(Unk_1568970*,U8*);
void sub_0a30870(Unk_1568970*,U32);
void sub_03d9650(U32,U32,U32,U32);
void sub_03d0290(void*,I32,U32,I32);
void sub_04f9960(void*,U32);
void sub_0af3300(Unk_HudMessage*);
void sub_03fd190(const void*);

#include "unk/hash.h"
struct Unk_DcMap;
const Unk_DcMap* sub_06bef70();
extern U32 g_15d5cf0[5];
extern U8 g_15d5d08[40];
U8 sub_0062b10();
U8 sub_0062b20();
struct BoundFrame;
void sub_03d9ba0(U32,U32,U32,I32,const BoundFrame*);
void sub_03d9d40(U32,U32);
void sub_03819c0(Unk_NetPlayerTracker*);
void sub_0380af0(I32);
namespace Unk_Mgr {
inline Unk_NetPlayerTracker* onlineSlot(void* mgr,U32 i)
{
    return g_15dee08[0x32] ? tracker(mgr,i) : nullptr;
}
inline bool active(Unk_NetPlayerTracker* t)
{
    return (*(bool(***)(void*,int))t)[4](t,0);
}
}

#include "unk/text.h"
#include <stdio.h>
#include "unk/sfx-process.h"
struct Unk_Prefetcher;
int sub_0a4c0d0(const Unk_Prefetcher*);
bool sub_0bc0080();
bool sub_0bbf1e0(U32);
void sub_07033f0(void*,U32,U32);
U32 StringToStringId(const char*,bool);
struct Unk_TaskNode;
U32 sub_0648fa0(int,Unk_TaskNode*);
namespace Unk_Mgr {
inline U32 nextId(void* mgr,const char* label,U32 offset)
{
    char buffer[64];
    auto* player=field<void*>(mgr,0x48);
    auto id=(**(int(***)(void*))player)(player);
    auto& serial=field<int>(mgr,offset);
    snprintf(buffer,sizeof buffer,"%s-%i-%i",label,id,serial);
    buffer[63]=0;
    ++serial;
    return StringToStringId(buffer,true);
}
inline const Table* stages()
{
    return (const Table*)LookupPointerOrDefault(0xc1b0be0d,nullptr);
}
}
#include "unk/level.h"
#include "unk/game-weapon.h"
namespace Unk_Mgr {
inline const U32* levelInfo(void* mgr)
{
    if (!rules(mgr))
        return nullptr;
    auto* list=(const Table*)LookupPointerOrDefault(0x3b9a067d,nullptr);
    auto key=field<U32>(list->entries,field<I16>(mgr,0x5740)*0x78+4);
    auto* levels=(const Table*)LookupPointer(0xdec97a4);
    for (I32 i=0;i<levels->count;++i)
        if (field<U32>(levels->entries,128*i)==key)
            return (const U32*)(levels->entries+128*i);
    return nullptr;
}
}
void sub_03dab00(Process*,U32);
namespace Unk_Mgr {
inline U32 memberId(void* obj) { return (**(U32(***)(void*))obj)(obj); }
inline Process* resolve(void* obj,size_t off)
{
    return Unk_ProcessFromHandle(field<Unk_ProcessHandleRec*>(obj,off),field<U32>(obj,off+8));
}
}
#include "unk/bound-frame.h"
#include <float.h>
#include <math.h>
namespace Unk_Mgr {
inline float distance(float squared)
{
    if (!(squared>=FLT_MIN))
        return 0.f;
    float inv=_mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(squared)));
    return squared*(inv+(inv*0.5f)*(1.f-inv*inv*squared));
}
}
extern U8 g_15dcaf0[];
extern void* vt_14aff90[];
extern void* vt_14b2300[];
void sub_0927c10(Unk_CastJob*);
bool GetSpawnLocator(Unk_NetPlayerTracker*,Locator*,U32);
void* sub_0834f10(void*);
void* sub_0832b60(void*,U32,U32) __asm__("_Z11sub_0832b60P13Unk_TaskGraphjj");
void sub_0793f50(Unk_LoadRegistry*,const Unk_WantLoadRec_7a6650*);
bool sub_03f6440(void*,EntitySpawner*);
void sub_0436e50(U32);
void sub_0427a10(U32);
void sub_0422170(U32);
void sub_04224a0(U32);
void sub_04307c0(U32);
void sub_041ecd0(U32);
void sub_0433930(U32);
void sub_0437590(I32);
void sub_03da7d0(U32);
void sub_042b420(U32);
void sub_03db830(U32);
void sub_03db940(U32);
void sub_03db340(U32);

extern U8 g_1598730[],g_159b218[];
void sub_037e540(void*);
void sub_049c6d0(I32);
void sub_0411720(NetInteractableManager*) __asm__("_ZN22NetInteractableManager7KillAllEv");
void sub_037adb0(Unk_NetSession*,U64,const U8*);
void sub_037ae60(Unk_NetSession*);
void sub_0bc9f30(U8*,const U8*,U32,void*,float);
namespace Unk_Mgr {
inline bool local(void* t) { return (*(bool(***)(void*))t)[3](t); }
inline bool host(void* mgr) { return (**(bool(***)(void*))mgr)(mgr); }
}
#include "unk/nd-message-manager.h"
bool sub_037cd90();
void sub_0842020(Unk_NdMessageManager*,bool);
bool sub_0841560(Unk_NdMessageManager*,U32);
extern U8 g_15ff120[];
float sub_0c6f700();
U32 sub_0c6f800();
void sub_0386000(Unk_NetPlayerTracker*);
void sub_0387890(Unk_NetPlayerTracker*);
void sub_03b02a0(Unk_NetEvent*,float);
void sub_0996dc0(Unk_NetEvent*,Process*);
namespace Unk_Mgr {
inline U8* levelKey(U32 key)
{
    auto* list=(const Table*)LookupPointer(0xdec97a4);
    for (I32 i=0;i<list->count;++i)
        if (field<U32>(list->entries,i*128)==key)
            return list->entries+i*128;
    return nullptr;
}
inline bool lastQuarter(void* mgr)
{
    I32 duration=sub_03eddd0(mgr);
    if (duration<=0 || (g_151f734[0x58] && !sub_037cd90()))
        return false;
    I32 elapsed;
    sub_03edb40(&elapsed,mgr);
    return elapsed>(I32)(duration*0.75f*300.f);
}
}
void sub_038ed60(void*);
bool GetSpawnBoundFrame(Unk_NetPlayerTracker*,BoundFrame*,U32);
struct Unk_MgrIterator { U8** bucket; U8* node; };

extern U8 g_15d1a00[],g_15dd368[];
void sub_0411500(NetInteractableManager*) __asm__("_ZN22NetInteractableManager5ClearEv");
void sub_03c9fa0(U8*,bool);
void sub_03e31f0();
void sub_04049e0(void*,U32,void*);
void sub_0402b90(void*,U32);
void sub_0403a60(void*,U32,U32);
void sub_0405440(void*,U32,U32,U32);
void sub_038b780();
namespace Unk_Mgr {
inline U8* currentLevel(void* mgr)
{
    auto* games=(const Table*)LookupPointerOrDefault(0x3b9a067d,nullptr);
    auto key=field<U32>(games->entries,field<I16>(mgr,0x5740)*0x78+4);
    auto* row=((const Table*)LookupPointer(0xdec97a4))->entries;
    while (field<U32>(row,0)!=key)
        row+=128;
    return row;
}
}
LevelDef* GetLevelDef(Unk_LevelMgr*,const char*,U32);
const WantLoadInfo* sub_0794840(const Unk_LoadRegistry*,U32);
bool sub_079a090(const Level*);
namespace Unk_Mgr {
inline void loadDefinition(const void* row)
{
    auto* def=GetLevelDef(g_1524a70.field_48,field<const char*>(row,0),field<U32>(row,8));
    if (def)
        sub_07a4d80(def,2,true);
}
inline bool loaded(U32 id)
{
    auto* level=sub_079f680(g_1524a70.field_48,id);
    return level && sub_079a090(level);
}
inline bool levelsLoaded(const Table* const& list)
{
    if (list)
        for (I32 i=0;i<list->count;++i)
            if (!loaded(field<U32>(list->entries,i*16+8)))
                return false;
    return true;
}
inline void show(U32 id)
{
    auto* info=sub_0794840(g_1524a70.field_40,id);
    if (info)
        const_cast<WantLoadInfo*>(info)->m_flags|=1;
}
inline void showList(const Table* const& list)
{
    if (list)
        for (I32 i=0;i<list->count;++i)
            show(field<U32>(list->entries,i*16+8));
}
}
extern U32 g_15d5ce0;
extern U8 g_1520448[];
extern "C" int __cxa_atexit(void(*)(void*),void*,void*);
void sub_03eb6c0(void*);
void AssignTeam(Unk_NetPlayerTracker*,I32,I32,I32);
void* sub_03f8d00(void*);
void* sub_03f2950(void*);
namespace Unk_Mgr {
template<class A,class B> inline void taskRecord(void* p,U32 type,A a,B b)
{
    field<U32>(p,0)=type;
    field<A>(p,12)=a;
    field<B>(p,16)=b;
    field<U32>(p,4)=sub_03f8d00(g_15d5d40) ? field<U32>(sub_03f8d00(g_15d5d40),0) : 0;
    field<U32>(p,8)=sub_03f2950(g_15d5d40) ? field<U32>(sub_03f2950(g_15d5d40),0) : 0;
}
inline I32 weight(float d,I32 scale,const float* curve)
{
    float u=(d-curve[1])/(curve[2]-curve[1]);
    u=u>0.f ? u : 0.f;
    u=u<1.f ? u : 1.f;
    return (I32)(scale*(1.f-u));
}
}
void sub_03c96e0(void*);
void sub_03eccb0(void*);
void sub_03eee00(void*);
Unk_ProductConfig* sub_09b0ec0(Unk_GameIface*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
void AddActorWantLoad(Unk_LoadRegistry*,const WantLoadInfo*);
U8 sub_0062b00(U32);
I32 sub_07d87d0(const Unk_Vec4*,U32,U32,NdGameObject**,I32);
namespace Unk_Mgr {
inline void want(const char* name)
{
    auto* registry=g_1524a70.field_40;
    WantLoadInfo info(name);
    AddActorWantLoad(registry,&info);
}
}
const void* sub_03e8220(void*);

struct SsInstance;
SsInstance* sub_0764c10(Process*);
bool sub_0766130(SsInstance*,U32,I32*);
void sub_03c9ad0(void*);
void sub_04063a0(void*,U32);
extern U8 g_15dd3b0[];
namespace Unk_Mgr {
inline U32 dbValue(const Unk_EntityDbTable* db,U32 key,U32 fallback)
{
    auto* v=sub_079ea80(db,key);
    return v ? sub_079eba0(v,&fallback) : fallback;
}
inline bool matches(const Unk_EntityDbTable* db,U32 key,U32 expected,bool fallback)
{
    for (auto* r=sub_079eae0(db,key);r->m_key==key;++r) {
        U32 def=0;
        U32 value=sub_079eba0(r->m_pValue,&def);
        if (value==expected)
            return true;
        if (value)
            fallback=false;
    }
    return fallback;
}
inline void exchange(void*& a,void*& b)
{
    auto* t=a;
    a=b;
    b=t;
}
}
bool sub_0418770(void*);

void* sub_04d6c80();
Unk_TypeRecord* sub_03a8670();
namespace Unk_Mgr {
inline bool relay(void* t)
{
    return (*(bool(***)(void*))t)[2](t);
}
inline Unk_NpConnIface* connection(void* t)
{
    return g_1524840->vf_48(field<I32>(t,0x4d0));
}
inline Process* valid(Unk_ProcessHandleRec* rec,U32 id)
{
    auto* p=rec && id ? field<Process*>(rec,8) : nullptr;
    return p && field<U32>(p,0x8c)==id ? p : nullptr;
}
inline ProcessSnapshot* snapshot(Process* p,bool player)
{
    auto* s=p ? field<ProcessSnapshot*>(p,0x80) : nullptr;
    if (!s || !sub_0a73a90(s))
        return nullptr;
    void* type=player ? sub_04d6c80() : sub_03a8670();
    U32 bit=field<U32>(type,0x14);
    s=field<ProcessSnapshot*>(p,0x80);
    if (!s)
        return nullptr;
    U64 mask=field<U64>(field<void*>(s,8),32+(bit/64)*8);
    return mask & (1ull<<(bit%64)) ? s : nullptr;
}
}
Locator sub_07a2cb0(const Unk_LevelMgr*,U32);
I32 sub_03f52c0(void*,void*,const float*,Unk_NetPlayerTracker*,const U8*);
namespace Unk_Mgr {
struct TaskKey { I32 index; float key; };
inline void swapKey(TaskKey& a,TaskKey& b) { auto t=a; a=b; b=t; }
inline void shuffleSort(TaskKey* v,int n)
{
    ScopedTempAllocator temp("",0,"");
    auto* stack=new I32[n*2];
    int lo=0,hi=n-1,depth=0;
    for (;;) {
        if (hi-lo<7) {
            for (int i=lo+1;i<=hi;++i) {
                auto k=v[i];
                int j=i;
                while (j>0 && k.key>v[j-1].key) {
                    v[j]=v[j-1];
                    --j;
                }
                v[j]=k;
            }
            if (!depth)
                return;
            hi=stack[depth--];
            lo=stack[depth--];
            continue;
        }
        swapKey(v[(hi+lo)/2],v[lo+1]);
        if (v[hi].key>v[lo].key) swapKey(v[hi],v[lo]);
        if (v[hi].key>v[lo+1].key) swapKey(v[hi],v[lo+1]);
        if (v[lo+1].key>v[lo].key) swapKey(v[lo+1],v[lo]);
        auto pivot=v[lo+1];
        int i=lo+1,j=hi;
        for (;;) {
            ++i;
            while (j>i && pivot.key>v[j-1].key)
                --j;
            --j;
            if (j<i)
                break;
            swapKey(v[i],v[j]);
        }
        v[lo+1]=v[j];
        v[j]=pivot;
        depth+=2;
        RECON_ASSERT(depth<=n*8,"jstack <= (I32)bufferSize","../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if (hi-i+1>=j-1-lo) {
            stack[depth]=hi;
            stack[depth-1]=i;
            hi=j-1;
        } else {
            stack[depth]=j-1;
            stack[depth-1]=lo;
            lo=i;
        }
    }
}
}
#include "unk/game-ai.h"
struct Unk_NetReservations;
extern Unk_NetReservations g_15c2b44;
bool sub_038c8e0(Unk_NetReservations*,U32);
bool sub_038c990(Unk_NetReservations*,U32,const char*);
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);

bool sub_0bebb00(const Unk_TypeRecord*,U32);

void sub_0380b20(Character*);
void sub_04f7bb0(void*,U32,U32,U32);
void sub_03cc510(void*);
class SsProcess;
SsProcess* sub_07762f0(Unk_SsManager*,U32,void*,void*,bool,U32,void*);
void sub_03d01a0(void*);
void sub_03cbd30(void*);
void sub_03830b0(Unk_NetPlayerTracker*);
void sub_09b3f50(void*,bool) __asm__("_ZN16Unk_NdFrameState11sub_09b3f50Eb");
void sub_0055570(void*,bool);

void sub_0381170(Unk_NetPlayerTracker*);
extern U8 g_151f730;

extern I32 g_151b7ec[];
void sub_03cd1d0(void*,void*);
void sub_0310140(void*,U32);
void sub_04f5b50(void*,Process*,Process*,U32,bool);

void sub_0425f30(Character*,U32);
void sub_0426af0(Character*,U32);
void sub_03d9360(Process*,Process*,U32);

#include "unk/facts.h"
struct Unk_NdMessageManager;
void sub_0842020(Unk_NdMessageManager*,bool);
bool sub_0841560(Unk_NdMessageManager*,U32);
extern ConversationHandle g_16207d0;
extern U8 g_1565d90[];

U32 sub_038d170(Unk_NetReservations*,const char*);
void* sub_03cdaf0(void*,Unk_NetPlayerTracker*);

#include "unk/startup.h"
#include "unk/script.h"
void sub_0bbe3d0(U32,bool);
void sub_0794cd0(Unk_LoadRegistry*);
void sub_0794650(Unk_LoadRegistry*,const WantLoadInfo*);
void sub_0794bc0(Unk_LoadRegistry*,const char*,bool);
extern U8 g_15965c0[],g_15d38c0[];
void sub_0372ff0(void*,U32);
void sub_0372ee0(void*);
void sub_0372fd0(void*);
void sub_037fcb0(void*);
void sub_037e8d0(void*);
void sub_037ef00(void*);
void sub_03e98c0(void*);
void sub_03e9ef0(void*);
void sub_03e9f10(void*);

void sub_0384a40(Unk_NetPlayerTracker*);
bool sub_03849f0(Unk_NetPlayerTracker*);
void sub_03d98c0();
void sub_03d7c10(U32,const U32*,I32);
void sub_03d7d00(I32,I32);
void sub_03d9540(bool,I32,I32);
