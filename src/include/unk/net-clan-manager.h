// Provisional clan data for net-clan-manager.cpp (TU 405). Owner net8.
// [V] addresses, offsets and constants from CUSA00552 disassembly. Names for
// field roles and cross-TU signatures without evidence are inferred.
#pragma once
#include "unk/game-net.h"
#include "unk/startup.h"
#include "unk/assert.h"
#include "unk/text.h"
#include "unk/script.h"
#include "unk/msg.h"
#include <stdlib.h>
#include <math.h>

#define CLAN_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-clan-manager.cpp"
struct Unk_0399560Story { const char* image; uint32_t text; };
struct Unk_ClanPosition { float x,y; };
extern Unk_ClanPosition g_159a1e0[],g_159a9e0[];
float sub_0c6f700();
bool sub_03bbdd0(const U64*,I32);
void* sub_03bbc60(void*,I32);
const char* GetClanMemberName(void*,int);
const char* sub_031e190(const char*,...);

namespace Unk_Clan {
template<class T> inline T& at(void* p, size_t offset)
{
    return *(T*)((U8*)p+offset);
}
template<class T> inline const T& at(const void* p, size_t offset)
{
    return *(const T*)((const U8*)p+offset);
}
struct List {
    I32 count;
    U8* data;
    U8* entry(I32 i, size_t stride) const { return data+stride*i; }
};
inline void* lookup(U32 key)
{
    return (void*)sub_0bc4d50(key,0x4240ef2e,nullptr);
}
inline void* vars() { return lookup(0xd87d886b); }
inline void* profile() { return sub_03a6f50(g_15c1f80); }
inline I32& stat(size_t off) { return at<I32>(profile(),off); }
inline List* missions() { return (List*)lookup(0x4360c988); }
inline I32 missionIndex(void* mission)
{
    auto* list = missions();
    for (I32 i=0; i<list->count; ++i)
        if (list->entry(i,0x28)==mission)
            return i;
    return -1;
}
inline I32& progress(I32 index) { return stat(0x1bf4+4*index); }
inline void* current()
{
    U32 id = stat(0x1bc4);
    auto* list = missions();
    for (I32 i=0; i<list->count; ++i) {
        auto* entry = list->entry(i,0x28);
        if (at<U32>(entry,0x10)==id)
            return entry;
    }
    return nullptr;
}
inline bool bit(U32 base, U32 index)
{
    return ((&at<U32>(g_15c1f80,0xd0))[base+(index>>5)] & (1u<<(index&31)))!=0;
}
inline I32 population() { return stat(0xa38); }
struct Counts {
    I32 healthy, hungry, sick;
};
inline Counts counts()
{
    Counts result = {};
    for (I32 i=0; i<population(); ++i) {
        if (bit(0x691,i))
            continue;
        if (bit(0x6a2,i))
            ++result.sick;
        else if (bit(0x6b6,i))
            ++result.hungry;
        else
            ++result.healthy;
    }
    return result;
}
inline float evaluate(void* data, size_t off, U32 n, const Unk_ScriptValue* args)
{
    return EvalEx(at<Unk_ScriptLambda*>(data,off),n,args).m_float;
}
inline I32 dailyValue(size_t off)
{
    Counts c = counts();
    auto* data = vars();
    Unk_ScriptValue args[4] = {};
    args[0].m_float = float(c.healthy);
    args[1].m_float = float(c.hungry);
    args[2].m_float = float(c.sick);
    args[3].m_float = float(stat(0x1ad4))+1.0f;
    return I32(evaluate(data,off,4,args));
}
inline List* stories(void* data, I32 i)
{
    return at<List*>(data,i==2 ? 0xa8 : i==1 ? 0xb0 : 0x10);
}
inline U32 color(const float* rgb)
{
    U32 red = I32(rgb[0]*255);
    U32 green = I32(rgb[1]*255);
    U32 blue = I32(rgb[2]*255);
    return 0xff000000 | (red<<16) | ((green&255)<<8) | (blue&255);
}
}

#include "unk/render.h"
void sub_0c6f8e0(U32);
void sub_03a5e30(void*);
void sub_0405500(void*,U32,I32);
void sub_0612ae0(Unk_GameHud*,U16,U16,U16,I32,I32,I32);
namespace Unk_Clan {
struct Reward { U32 id; float weight; };
struct Tier { I32 draws, count; Reward* items; };
inline I32& reward(I32 tier, I32 slot)
{
    auto* owner = g_15c1f80;
    const U32 index = U32(tier*3+slot)+0x77d;
    return (&at<I32>(sub_03a6f50(owner),8))[index];
}
inline List* events(void* data)
{
    return (List*)lookup(stat(0x1adc) ? at<U32>(data,0x9c) : at<U32>(data,0xa0));
}
inline U32& word(U32 base,U32 index)
{
    return at<U32>(g_15c1f80,0xd0+4*(base+(index>>5)));
}
inline void choose(I32 effect,U32 index,bool apply)
{
    if ((U32)effect>2)
        return;
    U32 mask = 1u<<(index&31);
    word(0x6c7,index) |= mask;
    U32& value = word(effect==0 ? 0x6b6 : effect==1 ? 0x6a2 : 0x691,index);
    if (apply)
        value |= mask;
    else
        value &= ~mask;
}
}
#include "unk/sce-net.h"
struct Unk_NetPlayerData;
void sub_03a7c10(Unk_NetPlayerData*,I32,const U64*);
U64 sub_03a7f60(void*,I32,I32);
bool sub_0396380(void*,I32);
namespace Unk_Clan {
inline void mark(void* mgr,U32 i,U32 off=0x78)
{
    at<U64>(mgr,off+8*(i>>6)) |= 1ULL<<(i&63);
}
inline void flagChange(void* mgr,U32 i,U32 base,U32 off,bool apply)
{
    mark(mgr,i);
    U32 mask = 1u<<(i&31);
    word(0x6c7,i) |= mask;
    if (apply)
        word(base,i) |= mask;
    else
        word(base,i) &= ~mask;
    at<I32>(mgr,off) += apply ? 1 : -1;
}
template<class F> inline I32 selectMember(I32 count,F valid)
{
    I32 pick = count ? rand()%count : 0;
    for (I32 i=0; i<population(); ++i)
        if (valid(i) && pick--==0)
            return i;
    return -1;
}
template<class F> inline I32 randomMember(F valid)
{
    I32 count = 0;
    for (I32 i=0; i<population(); ++i)
        if (valid(i))
            ++count;
    return selectMember(count,valid);
}
inline I32 friendIndex(I32 i)
{
    U64 id = sub_03a7f60(g_15c1f80,0x28d,i);
    for (I32 j=0; j<g_16e45e0.m_numFriends; ++j)
        if (g_16e45e0.sub_098b030(j)->m_id==id)
            return j;
    return -1;
}
inline I32 selectFriend(void* mgr,U32 base,bool enabled)
{
    auto valid = [=](U32 i) {
        if (base && (bit(0x691,i) || bit(base,i)!=enabled))
            return false;
        if (at<U64>(mgr,0xb8+8*(i>>6)) & (1ULL<<(i&63)))
            return false;
        return sub_0396380(mgr,i) && (base || !bit(0x691,i));
    };
    I32 n = population(), count = 0;
    for (I32 i=0; i<n; ++i)
        if (valid(i))
            ++count;
    I32 i = selectMember(count,valid);
    if (i>=0)
        mark(mgr,i,0xb8);
    return i;
}
}
extern I32 g_159a1d0;
extern U8 g_159b600[128];
namespace Unk_Clan {
inline float interpolate(void* mgr,I32 stage,U32 offset)
{
    float t = at<float>(mgr,0x2bc);
    float to = float(at<I32>(mgr,offset+(stage==1 ? 0 : 0x28)));
    float from = float(at<I32>(mgr,offset+(stage==1 ? 0x14 : 0)));
    return to*t + from*(1.0f-t);
}
inline float clampUnit(float x)
{
    return x>0.0f ? (x<1.0f ? x : 1.0f) : 0.0f;
}
inline float transition(void* mgr,I32 type,I32 stage,float t,bool positiveOnly)
{
    if (t<0)
        t = at<float>(mgr,0x2bc);
    I32 total = 0;
    float start = 0, delta = 0;
    for (I32 i=0; i<5; ++i) {
        I32 offset = 4+4*i;
        I32 cur = at<I32>(mgr,offset);
        I32 diff = stage==2 ? at<I32>(mgr,offset+0x28)-cur : cur-at<I32>(mgr,offset+0x14);
        if (type==i)
            delta = float(diff);
        if (positiveOnly && diff<0)
            diff = 0;
        total += diff;
        if (type>i)
            start += float(diff);
    }
    if (U32(type)>4)
        return 0;
    float fraction = clampUnit((t*total-start)/((start+delta)-start));
    return delta*fraction + (1.0f-fraction)*0.0f;
}
}
#include "unk/game-menu.h"
#include <stdio.h>
#include <string.h>
#include "unk/game-trophy.h"
extern U8 g_15c323c,g_15c323d;
void sub_04063a0(void*,U32);
void sub_0af9680(Unk_HudQuadState*,void*,const Unk_HudQuad*,void*);
namespace Unk_Clan {
inline float norm(Unk_ClanPosition v)
{
    return __builtin_sqrtf(v.x*v.x+v.y*v.y);
}
inline Unk_ClanPosition operator*(Unk_ClanPosition v,float k)
{
    return {v.x*k,v.y*k};
}
inline Unk_ClanPosition operator+(Unk_ClanPosition a,Unk_ClanPosition b)
{
    return {a.x+b.x,a.y+b.y};
}
inline Unk_ClanPosition operator-(Unk_ClanPosition a,Unk_ClanPosition b)
{
    return {a.x-b.x,a.y-b.y};
}
inline void makeQuad(Unk_HudQuad& q,Unk_ClanPosition p,float radius,const Unk_Vec4f& tint)
{
    Unk_HudVec2 lo = {p.x-radius,p.y-radius}, hi = {p.x+radius,p.y+radius};
    Unk_HudVec2 uv0 = {0,0}, uv1 = {1,1};
    Unk_Vec4f white = {{1,1,1,1}};
    sub_0af8000(&q,&lo,&hi,&tint,&tint,&uv0,&uv1,&white);
}
}

void sub_0394a90(I32 index);
Unk_ClanPosition sub_0394bf0(I32 index);
void sub_0394c00(void* mgr);
void sub_0394ce0(void* mgr);
void sub_0394d40(void* mgr);
void sub_0394d90(void* mgr,I32 useFriends);
void sub_0395170(void*, void* mission);
I32 sub_03951d0(void*, void* mission, I32 offset);
I32 GetCurrentMissionGoalNext(void*, void* mission, I32 offset);
I32 sub_03953f0(void* mgr, U32 id);
void* sub_0395590(void*);
void* sub_0395610(void*, U32 id);
void sub_0395680(void*);
I32 sub_03956d0(void*);
I32 sub_0395830(void*);
I32 sub_0395990(void* mgr);
I32 sub_0395b30(void* mgr,bool allow);
I32 sub_0395d70(void* mgr);
I32 sub_0395ef0(void* mgr);
I32 sub_0396070(void* mgr);
bool sub_0396380(void*,I32 index);
I32 sub_0396410(void* mgr);
I32 sub_03965f0(void* mgr);
I32 sub_0396880(void* mgr);
I32 sub_0396b50(void* mgr);
I32 sub_0396e20(void* mgr);
I32 sub_03970f0(void* mgr);
I32 sub_03973c0(void* mgr);
const char* GenerateStatusString(I32 seed, const char* name, U32 key);
void sub_0397500(void* mgr, int index, const char** text);
void sub_03975d0(void* mgr, I32 ordinal, const char** text);
void ProcessClanDay(void* mgr,I32 supplies,I32 bonus);
I32 sub_0398790(void*);
float sub_0398810(void* mgr,I32 stage);
float sub_0398910(void* mgr,I32 stage);
float sub_0398a00(void* mgr,I32 stage);
float sub_0398b00(void* mgr,I32 stage);
void sub_0398bc0(void* mgr);
void sub_03993a0(void* mgr,I32 before,I32 after);
void sub_0399490(void*,I32* dead,I32* sick,I32* hungry);
const Unk_0399560Story* GetCurrentStory(void* mgr,I32 index);
const Unk_0399560Story* sub_0399690(void* mgr,I32 index);
bool sub_0399720(void*);
float sub_0399790(void* mgr,I32 type,I32 stage,float t);
float sub_03999a0(void* mgr,I32 type,I32 stage,float t);
void sub_0399b70(void* mgr);
U32 sub_0399bb0(void*);
U32 sub_0399c20(void*);
U32 sub_0399c90(void* mgr);
I32 sub_0399ea0(void*);
I32 sub_0399f30(void*);
I32 sub_0399fc0(void*);
const float* sub_039a070(void*);
const float* sub_039a090(void*);
const float* sub_039a0b0(void*);
void sub_039a0d0(void* mgr,void* batch,uint32_t stage,const Unk_MenuRect* rect,float alpha);
I32 sub_039b1c0(void*);
const float* sub_039b1e0(void*);
void StartNewEvent(void* mgr,bool scheduled);
void sub_039b530(void* mgr, I32 fresh);
void sub_039b740(void* mgr,U32 id,I32 amount);
bool sub_039b9f0(void*);
void* sub_039ba10(void*);
void* sub_039bad0(void*);
const U32* sub_039bb40(void*,U32 id);
void* sub_039bbb0(void* mgr);
void* GetMissionChoice(void* mgr,I32 index);
void sub_039bcd0(void* mgr,I32 tier);
U32 GetBoosterReward(void*,I32 tier,I32 index);
void* sub_039bec0(void*,int* index);
U32 sub_039bf60(void*,int index,int slot);
I32 sub_039bfc0(void*);
I32 GetCurrentEventResult(void* mgr,void* entry,I32 mode);
bool sub_039c0e0(void* mgr);
void CommitChoices(void* mgr);
void sub_039c580(void*);
const char* sub_039c6b0(void* mgr);
void sub_039c820(void*,int index,Unk_031cd10Params* params);
void sub_039c960(void* mgr,char* buf,I32 capacity,U32 key);
void sub_039c990(void*,char* dst,int size,const char* text);
U32 sub_039cb70(void*);
void sub_039cbe0();
