#pragma once
#include "unk/net-flow.h"
#define NET_LOBBY_PATH "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/lobby-flow.cpp"

extern U8 g_15deb5c[],g_15c33e8[];
extern U32 g_15ddb00;
void sub_0416250(void*,U32,int);
void sub_0416230(void*);
bool sub_0416300(const void*,Unk_NetSession*);
void AssignTeams(void*);
void sub_03d7de0();
void sub_03f9510(void*,I32,const void*);
void sub_03f8e80(void*,I32);
void sub_03d7620();
I32* sub_03eda90(void*);
void sub_038c8e0(Unk_NetReservations*,U32);
void sub_037c5b0();
void sub_037c270(U32,const void*,U64,bool);
bool sub_03bb9f0();
void sub_03be640();
void sub_03bef70();
void sub_03bedf0();
void sub_03c0f60();
void sub_0794cd0(struct Unk_LoadRegistry*);

namespace Unk_LobbyFlow {
using namespace Unk_Flow;
inline void resetDeadline() {
    I32 t=I32(0xc0000000);
    sub_0418580(g_15dee08,&t);
}
inline void lobbyPage(U32 page=0xb99a3235) {
    sub_030e8b0(g_158d680,page,0,0);
}
inline void leaveMatch(U32 msg,bool party=false,U32 action=0) {
    g_151dc30.sub_099f420();
    if (party)
        sub_037adf0(&g_151c030);
    sub_03095f0(g_158d680);
    lobbyPage();
    sub_0309890(g_158d680,msg,0xc6467f2d,action,0,0,0);
}
inline void applySettings() {
    I32 selected=at<I32>(g_15d5d40,0x573c);
    if (selected!=-1) {
        sub_03f8cd0(g_15d5d40,selected,0);
        sub_03f9510(g_15d5d40,1,&selected);
    } else {
        void* item=sub_03ee260(g_15d5d40);
        sub_03f8e80(g_15d5d40,item && !at<U8>(item,0x6c) ? at<I32>(item,0x68) : 1);
    }
    sub_03d7620();
}
inline void sendSession(U64 id,bool active) {
    struct { U64 id; bool active; } msg={id,active};
    sub_037c130(0x10e,&msg,16);
}
}

// Nontrivial 4-byte return value passed via hidden pointer (game-ai.h).
struct Unk_AiFrame {
    I32 m_value;
    Unk_AiFrame() {}
    Unk_AiFrame(const Unk_AiFrame& o) : m_value(o.m_value) {}
};
bool sub_03ff400(void*);
extern U8 g_15c33cc[],g_15c341d,g_15c341e,g_1820740[];
extern U32 g_15c3400,g_15c3404;
extern float g_15c3408;
void sub_03bcce0();
void sub_03bce20();
void sub_03ec570(void*,I16,void*,U32);
const char* sub_07a0430(struct Unk_LevelMgr*,bool);
bool sub_0b0a0b0(const void*);
namespace Unk_LobbyFlow {
inline void updateMode(U32 previous) {
    if (previous==sub_03ed940(g_15d5d40)) return;
    bool enabled=sub_03eb200(g_15d5d40);
    at<I32>(profile(),0x300)=enabled;
    if (enabled && sub_03ed940(g_15d5d40)==1)
        at<I32>(profile(),0x300)=2;
    sub_03e71a0();
}
inline bool loadReady() {
    return sub_0794e60(at<void*>(&g_1524a70,0x40),1);
}
inline bool waiting(const char* fmt) {
    auto* entry=sub_07a0430(at<Unk_LevelMgr*>(&g_1524a70,0x48),true);
    sub_0c84610(2);
    sub_0c84640(fmt,entry ? entry+0x34 : "NULL");
    return false;
}
}

extern U8 g_15c341c,g_15d1a00[];
extern I32 g_15c340c;
extern float g_15c3418;
bool sub_0a75110(const I32*);
void sub_0a750c0(I32*,float);
void sub_037adb0(Unk_NetSession*,U64,const U8*);
U8* sub_0c0d270(void*,const Unk_NpId*);
U32 StringToStringId(const char*,bool);
void sub_03beb30();
void sub_03bec40(U8*);
const void* LookupPointer(U32);
U32 sub_03fb690(void* pMgr);
bool sub_03e3420(void*,void*,I32);
U32 sub_03fbf10(void* pMgr);
bool ShowCountdownPopup(void*,U32,I32,U32,U32,void(*)(const I32*),void*);
U32 sub_03bbdf0(void*);
U32 sub_03fb300(void*);
I32 sub_03ee3a0(void*,U8);
namespace Unk_LobbyFlow {
inline void lobbyError(U32 message=0x4d972420,U32 action=0xa8cda6e0) {
    sub_0309890(g_158d680,message,0xc6467f2d,action,0,0,0xe1e040aa);
}
inline bool sameParty(U64 id) {
    return id && at<U8>(&g_151c030,0xc8) && id==at<U64>(&g_151c030,0x18);
}
}

extern U8 g_1598258,g_15c3810,g_1598078;
U32 sub_03fb280(void*);
Unk_NetPlayerTracker* sub_03f4190(void*,const char*,bool);
namespace Unk_Custom {
struct Desc {
    U8 index[8];
    U32 tint[8];
};
}
Unk_Custom::Desc GetRandomDesc(void*,I32);
void sub_0416160(const struct Unk_LobbyDialogResult*);
void sub_03afca0();
bool sub_03afcf0(float);
void sub_037c4c0(U64);
void sub_030ffa0(void*);
const U8* sub_03fb590(void*,U32);

namespace Unk_LobbyFlow {
inline void resetTeams() {
    sub_03eaf10(g_15d38c0);
    sub_0435960(0);
    sub_0435960(1);
}
inline bool missingInfo(U8* p) {
    return !slot<bool>(p,0x18) && p[0xe0] && slot<I32>(p,0) && !p[0x504] &&
           !p[0x1e8] && (!p[0x50e] || !p[0x239]);
}
enum Check { PairSessions, ReceiveInfo, StartLoading };
inline void checkMembers(Unk_NetSession& session,Unk_NetSession& other,Check check,U32 line) {
    if (check!=PairSessions && !sub_09a0b70(&session)) return;
    bool party=&session==&g_151c030;
    Unk_NetSessionMemberList users={};
    session.sub_09a0cf0(&users,false);
    for (U32 i=0;i<users.m_count;++i) {
        auto* member=users.m_members[i];
        RECON_ASSERT(member,party?"pPartyMember":"pMatchMember",NET_LOBBY_PATH,
            check==PairSessions?"OnPartyFailConnectToLobbyPhase2_CustomGameHost":
            check==ReceiveInfo?"KickPlayersNotReceivedInfo":"KickPlayersNotReadyToStartPostLoading",line);
        if (session.sub_09a0490(member->field_e8)) continue;
        auto* name=(const char*)member;
        if (check==PairSessions || (check==ReceiveInfo && party)) {
            if (other.sub_099fbe0(name)) continue;
        } else {
            auto* p=(U8*)sub_03f4190(g_15d5d40,name,false);
            if (!p) continue;
            if (check==StartLoading) {
                if (!slot<bool>(p,0x20,0) || slot<bool>(p,0x18) || p[0x1e8] ||
                    at<U32>(p,0x1e4) || p[0x50c]) continue;
            } else {
                if (!missingInfo(p)) continue;
                if (sub_09a0b70(&other))
                    if (auto* paired=other.sub_099fbe0(name))
                        other.sub_09a09b0(paired->field_e8,false);
            }
        }
        session.sub_09a09b0(member->field_e8,false);
    }
}
}

extern U8 g_15c33fc,g_15c33fd;
extern float g_15d38b0[];
void sub_03bc2a0();
void sub_03bc920();
void sub_03b0000();
I32 sub_0a4c0d0(const struct Unk_Prefetcher*);
void sub_03d7930(bool);
bool sub_03bbdd0(const U64*,int);
const struct Unk_NetContent* sub_03bbc60(void*,int);
void sub_0416140(const struct Unk_LobbyDialogResult*);

namespace Unk_LobbyFlow {
inline void changeState(I32 state,const char* name) {
    pulse();
    sub_03afcc0(state,name);
}
inline void setDeadline(I32 delta) {
    I32 t=frame()+delta;
    sub_0418580(g_15dee08,&t);
}
inline void applyPromotion(I32 id) {
    if (!sub_03bbdd0((const U64*)g_15c3398,id) || at<I32>(g_15c1f80,0xf144)!=3) return;
    U32 flags=at<U32>(profile(),0x1e2c);
    if (flags&1) return;
    auto* entry=sub_03bbc60(g_15c3398,id);
    if (id==0x83)
        RECON_ASSERT(entry,"pPromo",NET_LOBBY_PATH,"UpdateMultiplayerRootPage",0x347);
    at<U32>(profile(),0x1e2c)=flags|1;
    if (id==0x83) at<I32>(profile(),0x1bb8)+=at<I32>((void*)entry,0x24);
    sub_03a4460(sub_0be50f0(&g_1a89460,0x40b5d875),nullptr,0);
    sub_03a5e30(g_15c1f80);
}
inline bool getMessage(U32 opcode,I32& tag,void* data,U32 size,bool remove=false,bool check=false) {
    U32 index;
    if (sub_0996470(opcode,&index,remove)) return false;
    int result=sub_0996500(index,&tag,data,data?&size:nullptr);
    return !check || !result;
}
inline void connectHost(U8* data,bool reset) {
    sub_03b0000();
    sub_0418440(g_15dee08,false);
    if (reset) g_151dc30.sub_099f420();
    g_158d680[0x2895]=0;
    sub_0418460(g_15dee08,0);
    at<U64>(g_15dee08,0x160)=at<U64>(data,40);
    Unk_MatchSession1af0()=slot<I32>(g_1524840,0x20,data);
    slot<void>(g_1524840,0x28,Unk_MatchSession1af0());
}
}

void sub_037c630(bool*,bool*);
