// Provisional matchmaking views for net-matchmaking.cpp (TU 412), net8.
// [V] addresses, offsets and constants from CUSA00552 disassembly. Names for
// field roles and cross-TU signatures without evidence are inferred.
#pragma once

#include "unk/game-net.h"
#include "unk/startup.h"
#include "unk/assert.h"
#include "unk/game-ai.h"
#include "unk/msg.h"
#include <stdio.h>

extern U32 g_15ddb00;
extern U8 g_164a780[];
struct Unk_TaskGraph;
struct Unk_TaskNode;
Unk_TaskGraph* sub_0834f10(void*);
Unk_TaskNode* sub_0832b60(Unk_TaskGraph*,U32,U32);
void sub_03d0850(void*);
void sub_0373090(void*);
void sub_03e71a0();
I32 sub_03fb380(void*);
U32 sub_03fbef0(void* pMgr);
U32 sub_0c6f800();
void sub_0c84ff0(U32,int);
void sub_03e7110(U32,const void*,U32);
bool sub_03bbf70(U32);
const void* LookupPointerOrDefault(U32,const void*);

namespace Unk_Matchmaking {
template<class T> inline T& at(void* p, size_t offset)
{
    return *(T*)((U8*)p+offset);
}
template<class T> inline const T& at(const void* p, size_t offset)
{
    return *(const T*)((const U8*)p+offset);
}
template<class T> inline T slot(void* p, size_t offset)
{
    return at<T>(at<void*>(p,0),offset);
}
inline float seconds()
{
    U64 elapsed = __builtin_ia32_rdtsc()-g_1b76778;
    U64 freq = g_153d958;
    return float(elapsed/freq)+float(elapsed%freq)/float(freq);
}
inline I32 frame() { return at<I32>(g_15c2aa0,0x10); }
inline I32 gameFrame() { return at<I32>(g_156a480,0x130); }
inline void logChannel(int kind=1)
{
    sub_0c84ff0(0x16,kind);
    sub_0c84ff0(0x16,0);
}
struct Recent {
    I32 frame;
    U64 session;
};
struct Vote {                     // +0x4 .. +0x17, 0x3c7dc0 and 0x3c8360
    U8 flags[4];
    I32 selected;
    I32 choices[2];
    U32 counts[2];
    U8 pad[12];
    I32 winner;
    U8 tail[8];
};
struct Entry {                    // 0x30 stride, 0x3c8300 and 0x3c8410
    I32 kind;
    U32 pad;
    void* connection;
    Unk_NetSessionMember* member;
    U8 flags[8];
    U64 field_20;
    U32 field_28, field_2c;
};
struct Group {
    Entry entries[12];
    I32 count;                    // +0x240
    U64 ids[12];                  // +0x248
    I32 numIds;                   // +0x2a8
};
static_assert(sizeof(Vote)==0x30 && sizeof(Entry)==0x30,"TU 412 record sizes");
}

extern I32 g_15c3420;
extern Unk_Matchmaking::Recent g_15c3430[8];
extern U8 g_15c34b0;
extern U8 g_15c34c8[];
extern Unk_Matchmaking::Group g_15c34f8;
extern float g_15c37a8, g_15c37ac;
extern U8 g_15c3810,g_15c3818,g_15c3821,g_15c3822,g_15c3823;

namespace Unk_Matchmaking {
inline Vote* vote() { return (Vote*)g_15c34c8; }
}


extern U8 g_1598078, g_15c3820;
extern I32 g_151dc24,g_15c3814,g_15c381c,g_15c34b4;
extern U32 g_15c37c0[];
void sub_037c130(U32,const void*,U32);
void sub_037c4c0(U64);
void sub_037c570(U64);
void sub_037c5b0();
bool sub_0309890(void*,U32,U32,U32,U32,U32,U32);
const void* LookupPointer(U32);
float sub_0c6f700();
U32 sub_03fbf10(void* pMgr);
U32 sub_03f3420(void* pMgr);
bool sub_03fbed0(void* pMgr);
void sub_03d0ad0(void*);
void sub_03d0b00(void*,I32,I32);
void sub_03d0b30(void*);
void sub_03d0b60(void*);
void sub_03d0b90(void*);
void sub_03d0bc0(void*);
void sub_03ec570(void*,I16,void*,U32);
I64 sub_09a28e0(const I32*);
void sub_03f8e80(void*,I32);
I32 sub_03f94f0(void*,void*);
void sub_03f9510(void*,I32,const void*);

namespace Unk_Matchmaking {
inline void releaseConnection()
{
    g_1524840->vf_38(Unk_MatchSession1af0());
    Unk_MatchSession1af0() = 0;
}
inline void logTime()
{
    printf("[%3.4f] ",at<I32>(g_1524a70.field_18,0x250)/300.0f);
}
inline void changeState(I32 state,const char* name)
{
    logChannel();
    sub_03afcc0(state,name);
}
inline void leave()
{
    changeState(0x28,"NET_SM_LEAVE_GAME");
}
inline void pick()
{
    changeState(7,"NET_SM_CLIENT_GAME_LIST_PICK");
}
inline U64 sessionId() { return at<U64>(g_15dee08,0x160); }
inline const U8* description()
{
    return sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40));
}
struct Criteria {
    I32 field_00,field_04,field_08,field_0c,field_10;
};
struct Search {
    I32 count;
    Criteria* criteria;
};
inline const Search* search()
{
    return (const Search*)LookupPointer(0xb25ab071);
}
}

extern U8 g_15c34b1;
struct Unk_NetReservations;
extern Unk_NetReservations g_15c2b44;
I32 sub_03fb3c0(void*,U32);
U32 sub_03fbf30(void* mgr);
U32 sub_03bbdf0(void*);
void sub_03d0a70(void*);
void sub_03afca0();
void sub_03b0000();
void sub_038c8e0(Unk_NetReservations*,U32);
void sub_037c270(U32,const void*,U64,bool);

namespace Unk_Matchmaking {
inline void* profile() { return sub_03a6f50(g_15c1f80); }
inline void createFailed(I32 result)
{
    logTime();
    printf("sceNpMatching2CreateJoinRoom() failed. ret = 0x%x\n",result);
    changeState(0x13,"NET_SM_CHOOSE_HOST_JOIN");
    sub_03d0990(g_15c3b60,0x19);
}
}

void sub_0c84640(const char*,...);
void sub_03d0960(void*,I32);
void sub_03d0aa0(void*);
I32 sub_03fbe90();
bool sub_03afcf0(float);
bool sub_038d060(Unk_NetReservations*);
I32* sub_09a2890(I32*,I64);
U32 sub_03fc080(void*);
void GetRandomNetGameIndexPair(void*,I32,I16*,I16*);
extern U32* g_15c37b0;
extern U32 g_15c34c0;

namespace Unk_Matchmaking {
struct VoteMessage {
    I16 choices[2];
    I64 stamp;
};
struct Room {
    U64 id;
    U8 host[36];
    U32 players,region,flags;
};
static_assert(sizeof(Room)==0x38,"TU 412 room stride");
inline void beginVote(Vote* v, const VoteMessage& msg)
{
    v->selected = -1;
    v->winner = -1;
    v->choices[0] = msg.choices[0];
    v->choices[1] = msg.choices[1];
    v->counts[0] = 0;
    v->counts[1] = 0;
    v->flags[0] = 1;
    v->flags[1] = 0;
    v->flags[2] = 0;
}
inline void resetPlayers(Vote* v)
{
    sub_03eaf10(g_15d38c0);
    sub_03f1eb0(g_15d5d40,1,1,0,0,0);
    sub_0435960(0);
    sub_0435960(1);
    at<I32>(v,0x2c) = 0;
    at<U8>(v,0x28) = 0;
}
inline void closeMenu()
{
    if (sub_0310600(g_158d680,0xbdd724))
        sub_030e8b0(g_158d680,0xe35f0f1a,0,0);
}
inline void leaveSession()
{
    sub_037c4c0(sessionId());
    g_151dc30.sub_099f420();
    leave();
}
}
extern Unk_Matchmaking::Room* g_15c34b8;


namespace Unk_Matchmaking {
inline I32 profileScore()
{
    I32 a = at<I32>(profile(),0x1e34);
    I32 b = at<I32>(profile(),0x1e38);
    I32 score;
    if (*(const I32*)LookupPointer(0xb4744777)==1) {
        I32 top = at<I32>(profile(),0x354);
        top += at<I32>(profile(),0x340);
        I32 bottom = at<I32>(profile(),0x358);
        bottom += at<I32>(profile(),0x344);
        score = I32(float(top)*100.0f/float(bottom));
    } else {
        score = (a+b)/7;
    }
    return score;
}
inline bool profileFlag()
{
    return (at<U8>(profile(),0x65c)&1) && sub_03fbf30(g_15d5d40) &&
            sub_03bbdf0(g_15c3398)==at<U32>(g_15dee08,0x148);
}
}


Unk_NetPlayerTracker* sub_03f4190(void*,const char*,bool);
using Unk_MatchCompare = I32(*)(const Unk_Matchmaking::Entry*,const Unk_Matchmaking::Entry*);
namespace Unk_Matchmaking {
inline void swapEntries(Entry& a, Entry& b)
{
    Entry temp = a;
    a = b;
    b = temp;
}
inline void appendParty(Group* g, Unk_NetSessionMember* member, bool second)
{
    auto& e = g->entries[g->count];
    e.kind = 2;
    e.member = member;
    e.flags[0] = !g_151c030.sub_09a02c0() || g_151c030.sub_09a02c0()==member;
    e.flags[1] = 1;
    e.field_20 = I32(g_151c030.sub_09a0c60())>=2 && g_151c030.field_c8 ? g_151c030.field_18 : 0;
    e.field_28 = 0;
    e.flags[2] = second;
    ++g->count;
}
inline void appendMember(Group* g, Unk_NetSessionMember* member)
{
    auto& e = g->entries[g->count];
    e.kind = 2;
    e.member = member;
    e.flags[0] = !g_151dc30.sub_09a02c0() || g_151dc30.sub_09a02c0()==member;
    auto* data = g_151dc30.sub_09a1020((const char*)member);
    e.field_20 = data ? at<U64>(data,0) : 0;
    e.field_28 = 0;
    e.flags[2] = 0;
    ++g->count;
    if (((Unk_NetSession*)member)->sub_09a0ce0()) {
        auto& next = g->entries[g->count];
        next.kind = at<I32>(g_15dee08,0x138)<2 ? 1 : 2;
        next.member = member;
        next.flags[0] = !g_151dc30.sub_09a02c0() || g_151dc30.sub_09a02c0()==member;
        next.flags[1] = 0;
        next.field_20 = data ? at<U64>(data,0) : 0;
        next.field_28 = 0;
        next.flags[2] = 1;
        ++g->count;
    }
}
}

extern I32 g_15c2b30;
extern float g_15c34c4;
void sub_037c1c0(U64,I32);

float sub_03c1420(U32 key, float fallback);
float sub_03c1450(U32 key, float fallback);
float sub_03c1490();
float sub_03c14c0();
float sub_03c14f0();
float sub_03c1520();
float sub_03c1550();
float sub_03c1580();
void sub_03c1610(float duration);
bool sub_03c16d0();
void sub_03c17d0(U64 sessionId);
bool sub_03c1860();
void sub_03c1870();
void sub_03c1950();
void sub_03c1a00();
void sub_03c2170(Unk_Matchmaking::Group* g, bool sortGroups);
void sub_03c2940(Unk_Matchmaking::Vote* v, const Unk_Matchmaking::VoteMessage* msg);
void sub_03c2ae0(Unk_Matchmaking::Vote* v, I32 choice);
void sub_03c2af0(I32 notify);
void sub_03c2c80();
void sub_03c2d40();
void sub_03c3060();
void sub_03c31f0();
void sub_03c3560();
void sub_03c36b0();
void sub_03c39c0();
void sub_03c3f40();
void sub_03c4170();
void sub_03c42a0();
bool sub_03c4540();
bool sub_03c4690();
void sub_03c46a0();
void sub_03c4800();
void sub_03c4910();
void sub_03c4b30();
void sub_03c4c90();
void sub_03c4fb0();
void sub_03c5080();
void sub_03c5260();
void sub_03c53b0();
void sub_03c5580();
bool sub_03c5600(U64 id);
void sub_03c5720(I32 choice);
void sub_03c58d0();
bool sub_03c59a0();
bool sub_03c5a70();
I32 sub_03c5bc0();
void sub_03c5c40();
void sub_03c6100();
void sub_03c61e0();
void sub_03c62c0();
I32 sub_03c6360();
float sub_03c6410();
bool sub_03c64f0(U32 count);
void sub_03c6760();
void sub_03c6840(Unk_Matchmaking::Vote* v);
bool sub_03c6a30(I32 count);
void sub_03c6a70();
void sub_03c6c00();
bool sub_03c6e90();
void JoinBestRoom();
void sub_03c7210();
void sub_03c7280();
void sub_03c7350(I32 ping);
void sub_03c7450();
void sub_03c7510();
void sub_03c7590();
void sub_03c7610(const U8* request);
void sub_03c7800();
void sub_03c78c0(bool notify);
void sub_03c79a0(bool notify);
void sub_03c7a40();
void sub_03c7af0(Unk_Matchmaking::Vote* v);
void sub_03c7c00(Unk_Matchmaking::Vote* v);
bool sub_03c7c40(bool notify);
void sub_03c7d30();
void sub_03c7d70();
I32 sub_03c7dc0(Unk_Matchmaking::Vote* v);
void sub_03c7e00(bool flag);
void sub_03c7e80(Unk_Matchmaking::Vote* v);
bool sub_03c7ec0();
void sub_03c8060(void* p);
void sub_03c8190(void* p);
void sub_03c8290(void* p);
void sub_03c8300(Unk_Matchmaking::Group* g);
void sub_03c8360(Unk_Matchmaking::Vote* v, I32 choice);
I32 sub_03c83b0(Unk_Matchmaking::Vote* v,U32 total);
void sub_03c8400(void* p);
Unk_Matchmaking::Entry* sub_03c8410(Unk_Matchmaking::Group* group, const char* name);
I32 sub_03c8490(const Unk_Matchmaking::Entry* a, const Unk_Matchmaking::Entry* b);
I32 sub_03c84c0(const Unk_Matchmaking::Entry* a, const Unk_Matchmaking::Entry* b);
I32 sub_03c8500(Unk_Matchmaking::Group* g, U64 id);
void sub_03c8540(Unk_Matchmaking::Entry* entries, I32 count, Unk_MatchCompare cmp, I32* stack, U32 bufferSize);
void sub_03c8ab0();

extern U8 g_151c024,g_15d1a00[],g_1820740[];
U32 sub_03fb690(void* pMgr);
bool sub_03e3420(void*,void*,int);
void sub_03fe9f0(void*);
bool sub_03bd080();
void KickPlayersNotReceivedInfo();
bool sub_04055a0(void*);
void AssignTeams(void*);
void sub_03d7de0();
bool sub_03ff400(void*);
void sub_040a320(U32);
int sub_0a4c0d0(const Unk_Prefetcher*);
bool sub_0b0a0b0(const void*);
// 0x3c4e74 consumes a pointer and prints its +0x34 string. The callee
// tail-calls the constant-zero 0x793260, inferred as bool in level-mgr.cpp.
const char* sub_07a0430(Unk_LevelMgr*,bool);
void sub_03eab30(void*,U32);
void sub_03eace0(void*,U32);
void sub_03eac00(void*);
U32 sub_03170c0(const void*);

namespace Unk_Matchmaking {
struct Selection {
    U64 id;
    I32 choice;
    U32 pad;
    I64 stamp;
    I32 first, second, field_20, count;
    I32 entries[7];
};
struct Ballot {
    U64 id;
    I32 choice;
    U8 flag;
};
static_assert(sizeof(Selection)==0x48 && sizeof(Ballot)==16,"TU 412 event sizes");
inline bool received(U32 id)
{
    U32 index;
    I32 tag;
    return !sub_0996470(id,&index,false) && !sub_0996500(index,&tag,nullptr,nullptr);
}
template<class T> inline bool receive(U32 id, T& data)
{
    U32 index, size = sizeof(data);
    I32 tag;
    return !sub_0996470(id,&index,false) && !sub_0996500(index,&tag,&data,&size);
}
inline void cancel(U32 code)
{
    g_15c3810 = 1;
    sub_03d0990(g_15c3b60,code);
}
inline bool expired() { return sub_0418490(g_15dee08)<=0; }
inline void menuTimer()
{
    I32 now = frame();
    // Q14: the deadline sits in its own 8-aligned slot: a one-member object, not a scalar.
    struct { I32 m_value; } deadline = {now + I32(sub_03c14f0()*300.0f)};
    sub_04184c0(g_15dee08,&deadline.m_value);
}
inline bool readyMenu()
{
    return sub_0317300(g_158d680)==0x69e10dad || sub_0317300(g_158d680)==0x510aaee9;
}
inline void loadLevel()
{
    if (!readyMenu())
        return;
    if (sub_0418430(g_15dee08)) {
        sub_0435960(0);
        sub_0435960(1);
        AssignTeams(g_15d5d40);
        sub_03d7de0();
        sub_03d8360();
    } else if (!sub_03ff400(g_15d5d40)) {
        return;
    }
    sub_03f1eb0(g_15d5d40,1,1,2,0,0);
    sub_0418530(g_15dee08);
    changeState(0x1a,"NET_SM_LOAD_LEVEL");
}
inline void lateJoinScreen()
{
    changeState(0x2d,"NET_SM_CLIENT_LATE_JOIN_SCREEN_3");
    sub_0418530(g_15dee08);
    sub_03f1eb0(g_15d5d40,1,0,2,0,0);
}
inline void loadingTimeout()
{
    puts("Kicked Out of Loading Screen because of timing out (or XMB invite)");
    changeState(0x13,"NET_SM_CHOOSE_HOST_JOIN");
    sub_03d0990(g_15c3b60,g_1a92110.sub_0c0a7b0() ? 12 : 24);
    sub_03c2af0(1);
    sub_03b5b30();
    if (!g_1a92110.sub_0c0a7b0())
        sub_0309890(g_158d680,0x960c4b28,0xc6467f2d,0,0,0,0);
}
inline void updateMenu(void* p, bool allow)
{
    switch (at<U32>(p,0)) {
    case 0:
        sub_03eab30(g_15d38c0,false);
        sub_03eace0(g_15d38c0,false);
        sub_03eac00(g_15d38c0);
        at<U32>(g_15dee08,0x4a8) = 1;
        sub_03c1950();
        break;
    case 2:
    case 3:
        if (g_15c3810 || g_1a92110.sub_0c0a7b0()) {
            if (!g_15c3810)
                sub_03d0990(g_15c3b60,12);
            sub_03c2af0(0);
        } else if (((g_15c34b0&1) || (allow && at<U32>(p,0)==3)) && !sub_03170c0(g_158d680)) {
            at<U8>(p,0x10) = 1;
            sub_0309890(g_158d680,0xcca090f2,0x0260a263,0x24df6961,0x075bc82d,0x2a2d147e,0);
            g_15c34b0 = 1;
        }
        break;
    case 5:
        at<U8>(p,0x11) = allow && (g_151f734[0x78] || at<U32>(g_15dee08,0x138)<2);
        break;
    }
}
}
