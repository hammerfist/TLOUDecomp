// t1ps4/src/game/net/lobby-flow.cpp, TU 411. State handler names and
// signatures inferred from the callers. Empty callbacks are RET bodies.
#include "unk/net-lobby-flow.h"
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static U32 g_15c33c8;

using namespace Unk_Flow;
using namespace Unk_LobbyFlow;

namespace {
// The deadline and mode words go to their callees from 8-byte stack slots (one word below where a
// lone I32 would sit [V 0x3bcf34, 0x3bedc7]); the callees read only the first word.  UNRESOLVED: the
// type of the second word.  File-local: only this TU builds these objects.
struct Unk_LobbySlot { I32 value; U32 unk; };
inline void resetDeadlineSlot()
{
    Unk_LobbySlot t;
    t.value=I32(0xc0000000);
    sub_0418580(g_15dee08,&t.value);
}
inline void sendModeSlot(I32 mode)
{
    Unk_LobbySlot t;
    t.value=mode;
    sub_037c130(0x110,&t.value,4);
}
}

// @func 0x003bbf60
// Callers pass an index and a flag [V 0x4024a7]; the body ignores both.
void sub_03bbf60(U32, bool) {}

// @func 0x003bbf70
bool sub_03bbf70(U32)
{
    return false;
}

// @func 0x003bbf80
const char* sub_03bbf80(U32 flag)
{
    RECON_ASSERT(flag<47,"flag >= 0 && flag < kNetLobbyFailCount",NET_LOBBY_PATH,"GetNetLobbyForceFailFlagAsString",0x94);
    return "?";
}

// @func 0x003bc700
void sub_03bc700(U32 id)
{
    if (sub_099fdb0(&g_151c030,id))
        sub_0416250(g_15deb5c,id,1);
}

// @func 0x003bc740
void sub_03bc740()
{
    sub_0416230(g_15deb5c);
    lobbyPage();
}

// @func 0x003bcf20
void sub_03bcf20()
{
    resetDeadlineSlot();
    leaveMatch(0xb594781f,true);
}

// @func 0x003bcfa0
void sub_03bcfa0()
{
    leaveMatch(0x5deee0d0,true);
    resetDeadlineSlot();
}

// @func 0x003bd020
bool sub_03bd020()
{
    if (sub_09a0b70(&g_151c030))
        return sub_0416300(g_15deb5c,&g_151c030) || sub_0418500(g_15dee08)<=0;
    return g_15deb5c[0x44]!=0;
}

// @func 0x003bd130
void sub_03bd130()
{
    AssignTeams(g_15d5d40);
    sub_03d7de0();
    sub_03d8360();
    applySettings();
}

// @func 0x003bdca0
void sub_03bdca0(U32)
{
    U32 flags=at<U32>(profile(),0x808);
    if (!(flags&1))
        at<U32>(profile(),0x808)=flags|1;
}

// @func 0x003bdce0
void sub_03bdce0(U32 state,bool* out)
{
    *out=true;
    if (state==0x53cbb5f2)
        sub_03bdd60(state,out);
}

// @func 0x003bdd60
void sub_03bdd60(U32,bool* out)
{
    *out=true;
    if (!g_15dee08[0x32]) return;
    *out=false;
    if (!sub_0418720(g_15dee08))
        sub_0309890(g_158d680,sub_0411e40(&g_1520050)?0x98ec2aa5:0xd1dab365,
                    0x260a263,0xafb7834c,0x75bc82d,0x375737e9,0);
}

// @func 0x003bdde0
void sub_03bdde0(const I32* event)
{
    if (*event==6 && !socialBusy()) {
        g_16e45e0.sub_098bcf0();
        sub_03095f0(g_158d680);
    }
}

// @func 0x003bde20
void sub_03bde20(const I32* event)
{
    if (*event==6 && !sub_03bb9f0())
        sub_03095f0(g_158d680);
}

// @func 0x003be450
void sub_03be450()
{
    if (at<U8>(g_156a488,0x3490) && sub_09a0b70(&g_151c030) && g_15dee08[0x30])
        sub_03be640();
}

// @func 0x003be590
I32 sub_03be590(U32 id)
{
    if (id) {
        auto* list=sub_03eda90(g_15d5d40);
        if (list)
            for (I32 i=0;i<*list;++i)
                if (at<U32>(at<void*>(list,8),i*0x28)==id) return i;
    }
    return -1;
}

// @func 0x003be5f0
void sub_03be5f0()
{
    sub_0416230(g_15deb5c);
    sub_03bbfd0();
    I32 mode=at<I32>(g_15dee08,0x4a8);
    if (mode==1 || at<U8>(g_156a488,0x34c5)) sub_03bedf0();
    else if (mode==2) sub_03bef70();
}

// @func 0x003be770
void sub_03be770() {}

// @func 0x003bed90
void sub_03bed90()
{
    at<I32>(g_15dee08,0x4a8)=2;
    if (sub_09a0b70(&g_151c030)) {
        sendModeSlot(2);
    }
    lobbyPage();
}

// @func 0x003bf160
void sub_03bf160()
{
    leaveMatch(0xb594781f,false,0xa8cda6e0);
    resetDeadlineSlot();
    pulse();
    sub_03afcc0(19,"NET_SM_CHOOSE_HOST_JOIN");
}

// @func 0x003bf980
void sub_03bf980()
{
    at<U64>(g_15dee08,0x160)=at<U64>(&g_151dc30,0x18);
    sub_038c8e0(&g_15c2b44,8);
    sub_037c5b0();
    auto* member=g_151dc30.sub_09a0120();
    sub_037c270(0x102,member,at<U64>(&g_151dc30,0x18),true);
}

// @func 0x003bfaa0
void sub_03bfaa0()
{
    sendSession(at<U8>(&g_151dc30,0xc8)?at<U64>(&g_151dc30,0x18):0,true);
    sub_03eaf10(g_15d38c0);
    sub_0435960(0);
    sub_0435960(1);
}

// @func 0x003bfb00
bool sub_03bfb00()
{
    Unk_NetSessionMemberList party={},match={};
    g_151c030.sub_09a0cf0(&party,false);
    g_151dc30.sub_09a0cf0(&match,false);
    return at<I32>(&party,0)==at<I32>(&match,0);
}

// @func 0x003bff80
void sub_03bff80()
{
    applySettings();
    g_15ddb00=1;
    lobbyPage(0x394523e7);
}

// @func 0x003c0a40
void sub_03c0a40()
{
    // Q14: the deadline slot is declared at function scope (resetDeadlineSlot() written out) so it
    // is not shared with the inlined message, as in sub_03bf9e0.
    Unk_LobbySlot deadline;
    sendSession(at<U64>(g_15dee08,0x160),false);
    leaveMatch(0xd8ef2e80);
    deadline.value=I32(0xc0000000);
    sub_0418580(g_15dee08,&deadline.value);
}

// @func 0x003c0ae0
void sub_03c0ae0()
{
    sub_037c880(1);
}

// @func 0x003c0af0
void sub_03c0af0(U8* data)
{
    sub_037c5b0();
    sub_037c270(0x102,g_15dee08+0x168,at<U64>(g_15dee08,0x160),false);
    if (data[0x30])
        g_151dc30.sub_09a11b0(1);
    else
        g_151dc30.sub_09a11b0(0);
}

// @func 0x003c0b50
void sub_03c0b50() {}

// @func 0x003c0b60
void sub_03c0b60() {}

// @func 0x003c0f40
void sub_03c0f40()
{
    if (g_151dc30.sub_09a10d0()!=1) sub_03c0f60();
}

// @func 0x003c11e0
void sub_03c11e0()
{
    if (sub_09a0b70(&g_151c030)) sub_0416230(g_15deb5c);
}

// @func 0x003c1340
void sub_03c1340()
{
    I32& state=at<I32>(g_15dee08,0x4cc);
    if (state!=3) {
        sub_0794cd0(at<Unk_LoadRegistry*>(&g_1524a70,0x40));
        sub_03f1eb0(g_15d5d40,0,1,2,0,0);
        if (!sub_09a0b70(&g_151c030) && !g_15c2e40) g_151c030.sub_099f420();
        g_151dc30.sub_099f420();
        pulse();
        sub_03afcc0(40,"NET_SM_LEAVE_GAME");
    }
    state=0;
}

// @func 0x003c1400
void sub_03c1400()
{
    g_15c33c8=0;
    sub_03eb630(g_15c33e8);
}

// @func 0x003bc770
void sub_03bc770()
{
    auto* report=g_15c33cc;
    auto* previous=sub_03fb220(g_15d5d40,at<I16>(report,8));
    U32 mode=previous ? at<U32>((void*)previous,12) : 5;
    U8 old[48];
    __builtin_memcpy(old,report,48);
    at<I32>(report,8)=at<I16>(g_15d5d40,0x5740);
    at<I32>(report,4)=at<I32>(g_15dee08,0x4a8);
    at<U32>(report,12)=at<U32>(profile(),0x2f8);
    at<U32>(report,16)=sub_0317300(g_158d680);
    at<I32>(report,20)=g_15c2b3c;
    __builtin_memcpy(report+28,g_15d5d40+0x59e0,20);
    at<I32>(report,24)=at<I32>(g_15d5d40,0x573c);
    Unk_NetSessionMemberList users={};
    g_151c030.sub_09a0cf0(&users,false);
    if (__builtin_memcmp(old,report,48) || g_15c3400!=users.m_count) sub_03bcce0();
    sub_03bce20();
    updateMode(mode);
}

// @func 0x003bcce0
void sub_03bcce0()
{
    Unk_NetSessionMemberList users={};
    I32 result=g_151c030.sub_09a0cf0(&users,false);
    g_15c3400=users.m_count;
    pulse();
    g_15c3404=0;
    if (result>=0 && users.m_count) {
        RECON_ASSERT(users.m_count<=32,"users.m_userCount <= 32",NET_LOBBY_PATH,"OnLobbyStatusChanged_Host",0x274);
        for (U32 i=0;i<users.m_count;++i) {
            auto* member=users.m_members[i];
            if (!g_151c030.sub_09a04a0(member->field_e8) && slot<void*>(g_1524840,0x48,member->field_f0))
                g_15c3404|=1u<<i;
        }
    }
    if (sub_03eb200(g_15d5d40)) {
        at<I32>(profile(),0x300)=1;
        sub_03e71a0();
    }
}

// @func 0x003bce20
void sub_03bce20()
{
    if (!g_15c3404) return;
    Unk_NetSessionMemberList users={};
    if (g_151c030.sub_09a0cf0(&users,false)<0) return;
    for (U32 i=0;i<users.m_count;++i) {
        if (!(g_15c3404&(1u<<i))) continue;
        auto* member=users.m_members[i];
        auto* conn=slot<void*>(g_1524840,0x48,member->field_f0);
        if (!conn || slot<bool>(conn,0x30)) {
            sub_03d8760(member->field_f0,0x104,g_15c33cc,48);
            g_15c3404&=~(1u<<i);
        }
    }
}

// @func 0x003bd080
bool sub_03bd080()
{
    for (U32 i=0;i<8;++i) {
        auto* p=(U8*)sub_03ec900(g_15d5d40,i);
        if (!slot<bool>(p,0x18) && p[0xe0] && slot<I32>(p,0) && !p[0x504] && !p[0x1e8] &&
            (!p[0x50e] || !p[0x239])) return false;
    }
    return true;
}

// @func 0x003bd440
bool sub_03bd440()
{
    at<I32>(g_15dee08,0x4cc)=1;
    Unk_MatchSession1af4()=0;
    sub_0371600(g_15965c0);
    if (!loadReady()) return waiting("UpdateNetLoadGamePhase0 - waiting for %s\n");
    pulse();
    sub_03f1eb0(g_15d5d40,1,0,0,0,0);
    return true;
}

// @func 0x003bd510
bool sub_03bd510()
{
    g_15c341d=0;
    if (!loadReady()) return waiting("UpdateNetLoadGamePhase1 - waiting for %s\n");
    if (sub_09a0b70(&g_151dc30)) {
        g_15c341e=0;
        AssignTeams(g_15d5d40);
        sub_03d7de0();
        sub_03d8360();
    } else if (!sub_03ff400(g_15d5d40)) return false;
    pulse();
    sub_03f1eb0(g_15d5d40,1,0,1,0,0);
    sub_03f1eb0(g_15d5d40,1,0,2,0,0);
    return true;
}

// @func 0x003bd8c0
void sub_03bd8c0()
{
    if (!loadReady() || !(sub_0418500(g_15dee08)<=0) || g_151f734[0xdb]) {
        waiting("UpdateNetLoadGamePhaseFinal - waiting for %s\n");
        return;
    }
    I32 elapsed=sub_0418540(g_15dee08).m_value;
    if (!sub_0b0a0b0(g_1820740) && elapsed<=6000) {
        sub_0c84610(2);
        sub_0c84640("UpdateNetLoadGamePhaseFinal - waiting for textures %f/%f\n",elapsed/300.f,20.0);
    } else if (Unk_MatchSession1af4() || sub_09a0b70(&g_151dc30)) {
        pulse();
        at<I32>(g_15dee08,0x4cc)=3;
        sub_03095f0(g_158d680);
        sub_037da00(sub_03b59b0(),false);
    }
}

// @func 0x003bda30
void sub_03bda30(void* report)
{
    U32 old=sub_03ed940(g_15d5d40);
    at<I32>(g_15dee08,0x4a8)=at<I32>(report,4);
    at<I32>(profile(),0x2f8)=at<I32>(report,12);
    sub_03ec570(g_15d5d40,at<I16>(report,8),(U8*)report+28,12);
    at<I32>(g_15d5d40,0x573c)=at<I32>(report,24);
    updateMode(old);
    if (at<I32>(g_15dee08,0x4a8)!=1 && sub_0310600(g_158d680,0xe35f0f1a)) {
        sub_03c2af0(1);
        lobbyPage();
    }
}

// @func 0x003bdb70
void sub_03bdb70(U32)
{
    g_151c030.sub_09a10f0(false);
    float base=seconds()+2;
    g_15c3408=base+sub_0c6f700()*10;
    sub_03e71a0();
    at<I32>(g_15dee08,0x4a8)=0;
    if (sub_09a0b70(&g_151c030)) {
        sendModeSlot(0);
    }
}

// @func 0x003be190
void sub_03be190(U32 game,U32 choice)
{
    if (!game) return;
    sub_03ec570(g_15d5d40,I16(sub_03fb8a0(g_15d5d40,game)),nullptr,12);
    I32 index=sub_03be590(choice);
    at<I32>(g_151f734,0xc0)=index==-1?0:index;
    at<I32>(g_15dee08,0x4a8)=2;
    if (sub_09a0b70(&g_151c030)) {
        sendModeSlot(2);
    }
}

// @func 0x003be280
void sub_03be280()
{
    if (at<U8>(g_156a488,0x34c5) && seconds()>g_15c3408) {
        sub_03be5f0();
        g_15c3408=seconds()+10000;
    }
}

// @func 0x003be490
void sub_03be490()
{
    if (!sub_0418720(g_15dee08) || g_15dee08[0x31]) return;
    if (at<U8>(g_156a480,8) && !sub_09b32f0()) return;
    bool busy=sub_03bb9f0();
    if (sub_03170c0(g_158d680)) return;
    if (busy) {
        sub_030f5f0(g_158d680,0xbedd9a5a,sub_03bde20,nullptr);
    } else {
        bool online=slot<bool>(g_1524870,0x38);
        sub_03b4b70();
        sub_030e8b0(g_158d680,0x37656388,1,0);
        lobbyError(online?0x6d347be1:0x61a3662e,0xd4326d90);
    }
}

// @func 0x003be640
void sub_03be640()
{
    static I32& timer=(g_15c340c=0,g_15c340c);
    if (sub_0a75110(&timer)) {
        slot<void>(g_16f12a0,0x38,0,0,0,-1,0,0,0,0,0);
        sub_0a750c0(&timer,5.f);
    }
    auto* list=(U8*)g_16f12a0;
    U32 count=at<U32>(list,0x50);
    auto* name=(char*)g_156a488+0x3490;
    for (U32 i=0;i<count;++i) {
        if (!__builtin_strcasecmp((char*)list+0x6a+0x38*i,name)) {
            sub_037adb0(&g_151c030,at<U64>(list,0x58+0x38*i),nullptr);
            at<U8>(g_156a488,0x3490)=0;
            break;
        }
    }
}

// @func 0x003be780
void sub_03be780()
{
    auto* entry=sub_0c0d270(&g_1a92210,(const Unk_NpId*)g_15c31a0);
    struct { U64 id; bool flag; } msg;
    msg.flag=false;
    const void* recipient;
    if (entry) {
        if (sub_0c0d570(entry)) {
            sub_0309890(g_158d680,0x855058d8,0xc6467f2d,0,0,0,0);
            return;
        }
        I32 status,length;
        U8 data[96];
        if (g_1a92110.sub_0c09b80((char*)g_15c31a0,&status,(char*)g_1524a70.field_00+0x3324,data,96,&length)>=0) {
            msg.id=at<U64>(data,0x28);
            if (sameParty(msg.id)) return;
        }
        recipient=entry+1;
    } else {
        auto* user=g_16e45e0.sub_098c1b0(StringToStringId((char*)g_15c31a0,true));
        if (!user) return;
        msg.id=at<U64>((void*)user->field_18,0x28);
        if (sameParty(msg.id)) return;
        recipient=user->m_pNpId;
    }
    sub_0996940(recipient,0x10b,&msg,16);
    sub_03c2af0(0);
    lobbyPage(0x53cbb5f2);
    sub_030f5f0(g_158d680,0xe4e03363,sub_03b43d0,nullptr);
}

// @func 0x003be920
void sub_03be920()
{
    float now=seconds();
    g_15c341c=0;
    g_15c3418=now+20;
}

// @func 0x003be9e0
void sub_03be9e0()
{
    if (seconds()>g_15c3418) {
        sub_037adf0(&g_151c030);
        sub_03095f0(g_158d680);
        lobbyError();
    } else if (g_15c341c&1) sub_03beb30();
    else {
        U32 index,size=64;
        Unk_NpMessagePeer peer;
        U8 data[64];
        if (!sub_0996470(0x10c,&index,false) && !sub_0996650(index,&peer,data,&size))
            sub_03bec40(data);
    }
}

// @func 0x003beb30
void sub_03beb30()
{
    I32 state=g_151c030.sub_09a0c20();
    if (state==2) return lobbyError();
    if (state!=3) return;
    auto* member=g_151c030.sub_099ff80();
    if (!member) return lobbyError();
    auto* conn=slot<void*>(g_1524840,0x48,member->field_f0);
    if (!conn) return lobbyError();
    I32 result=slot<I32>(g_1524840,0x30,slot<I32>(conn,0x20));
    if (!result) return lobbyError();
    if (result!=2) return;
    g_151c030.sub_09a0120();
    if (sub_03c1860()) return sub_03c2af0(1);
    sub_03095f0(g_158d680);
    lobbyPage(0x53cbb5f2);
    lobbyPage();
}

// @func 0x003bec40
void sub_03bec40(U8* data)
{
    if (!at<U64>(data,0)) return lobbyError();
    if (sub_09a0b70(&g_151c030)) {
        g_151c030.sub_09a12d0(false);
        U8 message[56];
        __builtin_memcpy(message,data,8);
        __builtin_memcpy(message+8,data+9,48);
        Unk_NetSessionMemberList users={};
        g_151c030.sub_09a0cf0(&users,false);
        if (auto* self=g_151c030.sub_09a02c0())
            for (U32 i=0;i<users.m_count;++i)
                if (self->field_e4!=users.m_members[i]->field_e4)
                    sub_0996940(users.m_members[i],0x116,message,56);
    }
    g_15c341c=1;
    sub_037adb0(&g_151c030,at<U64>(data,0),data+9);
    if (data[8]) at<U8>(&g_151c030,0x1b2c)=1;
    sub_037ae60(&g_151c030);
}

// @func 0x003bedf0
void sub_03bedf0()
{
    LookupPointer(0xa3721717);
    I32 mode=sub_03fb690(g_15d5d40);
    if (!sub_03e3420(g_15d1a00,0,mode) || (sub_0411e40(&g_1520050) && !sub_03e3420(g_15d1a00,(void*)1,mode)))
        return lobbyError(0xe2a5231c,0xe2a5231c);
    U32 count=g_151c030.sub_09a0910();
    if (count>sub_03fbf10(g_15d5d40)) return lobbyError(0x58b7e078,0x3a586923);
    if (sub_09a0b70(&g_151c030)) g_151c030.sub_09a10f0(true);
    ShowCountdownPopup(g_158d680,0x73a73dd8,2,0x4055f45f,0xbbb649ef,0,nullptr);
    auto* entry=sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40));
    if (!g_16f12a8) return;
    void* list=at<void*>((void*)entry,0x48);
    U32 value=list?*at<U32*>(list,8):0;
    g_151dc30.sub_099f470(value+(entry[0x5d]?at<U32>(g_15dee08,0x4c8):0));
}

// @func 0x003bef70
void sub_03bef70()
{
    auto* mode=sub_03fafe0(g_15d5d40);
    if (mode && mode[8]) {
        if ((sub_03bbdf0(g_15c3398)&mode[8])!=mode[8]) return lobbyError(0x4cebdb46,0x13cabc15);
        if (mode[8] && (g_151c030.sub_09a1d20()&mode[8])!=mode[8]) return lobbyError(0x58d7fbb3,0x13cabc15);
    }
    U32 count=g_151c030.sub_09a0910();
    if (count>sub_03fb300(g_15d5d40)) return lobbyError(0x4a936499,0x13cabc15);
    count=g_151c030.sub_09a0910();
    if (count<sub_03ee3a0(g_15d5d40,0)) return lobbyError(0xb90de2b1,0xcca3ca1f);
    pulse();
    sub_03afcc0(3,"NET_SM_READY_UP");
    g_15ddb00=1;
    lobbyPage(0x394523e7);
    float delay=10;
    I32 deadline=frame()+3000;
    sub_0418580(g_15dee08,&deadline);
    sub_037c130(0x121,&delay,4);
    sub_0416230(g_15deb5c);
    if (sub_09a0b70(&g_151c030)) g_151c030.sub_09a10f0(true);
    g_158d680[0x2895]=0;
    sub_0309a00(g_158d680,0xe2707dbe,0);
}

// @func 0x003bd1c0
void sub_03bd1c0()
{
    checkMembers(g_151c030,g_151dc30,ReceiveInfo,0x6fb);
    checkMembers(g_151dc30,g_151c030,ReceiveInfo,0x710);
}

// @func 0x003bfdc0
void sub_03bfdc0()
{
    checkMembers(g_151c030,g_151dc30,PairSessions,0x6bb);
    checkMembers(g_151dc30,g_151c030,PairSessions,0x6cd);
}

// @func 0x003c0020
void sub_03c0020()
{
    checkMembers(g_151c030,g_151dc30,StartLoading,0x739);
    checkMembers(g_151dc30,g_151c030,StartLoading,0x754);
}

// @func 0x003bf9e0
void sub_03bf9e0()
{
    // 8-byte slot at rbp-0x20 below the inlined message [V 0x3bfa89].  UNRESOLVED: the type of
    // the second word.  Q14: declared at function scope (resetDeadline() written out) so the
    // slot is not shared with the message.
    struct { I32 value; U32 unk; } deadline;
    sendSession(at<U8>(&g_151dc30,0xc8)?at<U64>(&g_151dc30,0x18):0,false);
    g_151dc30.sub_099f420();
    pulse();
    sub_03095f0(g_158d680);
    lobbyPage();
    sub_0309890(g_158d680,0xd8ef2e80,0xc6467f2d,0,0,0,0);
    deadline.value=I32(0xc0000000);
    sub_0418580(g_15dee08,&deadline.value);
}

// @func 0x003bfb60
void sub_03bfb60()
{
    g_151dc30.sub_09a11b0(1);
    Unk_NetSessionMemberList users={};
    g_151dc30.sub_09a0cf0(&users,false);
    U8 message[16]; // Original passes the uninitialized stack slot.
    for (U32 i=0;i<users.m_count;++i) {
        auto* member=users.m_members[i];
        auto* p=AddOrUpdateNetPlayer(g_15d5d40,&g_151dc30,member,0,false);
        at<I32>(p,0x214)=-1;
        sub_03d8760(member->field_f0,0x106,message,16);
        at<U8>(p,0x239)=0;
    }
    resetTeams();
    if (!g_151f734[0xb5]) return;
    auto* me=GetMeNetPlayerTracker(g_15d5d40,0);
    for (U32 i=sub_03ee2b0(g_15d5d40);i<sub_03fb280(g_15d5d40);++i) {
        auto* p=AddOrUpdateNetPlayer(g_15d5d40,&g_151dc30,g_151dc30.sub_09a02c0(),0,true);
        sub_0388330(p,0);
        at<I32>(p,0x1fc)=1;
        at<U8>(p,0x239)=1;
        at<U32>(p,0x300)=at<U32>(me,0x300);
        at<U8>(p,0x238)=0;
        at<U32>(p,0x234)=at<U32>(me,0x234);
        at<U64>(p,0x1f0)=at<U32>(me,0x1ec);
        at<U32>(p,0x1f8)=at<U32>(me,0x1f8);
        at<I32>(p,0x200)=1;
        at<I32>(p,0x214)=-1;
        for (U32 team=0;team<2;++team) {
            auto temp=GetRandomDesc(g_15d38c0,team);
            __builtin_memcpy((U8*)p+0x520+team*40,&temp,40);
        }
    }
}

// @func 0x003c0b70
void sub_03c0b70()
{
    Unk_NetSessionMemberList users={};
    g_151dc30.sub_09a0cf0(&users,false);
    for (U32 i=0;i<users.m_count;++i) {
        auto* p=AddOrUpdateNetPlayer(g_15d5d40,&g_151dc30,users.m_members[i],0,false);
        at<I32>(p,0x214)=-1;
    }
    sub_0405460(g_15dd368);
    sub_0310550(g_158d680);
    sub_030f5f0(g_158d680,0x69deab50,(void(*)(const I32*))sub_0416160,nullptr);
    resetTeams();
    sub_03afca0();
}

// @func 0x003c0c40
void sub_03c0c40()
{
    if (sub_0418720(g_15dee08) || g_1a92110.sub_0c0a7b0()) {
        sub_030fcc0(g_158d680,false);
        return;
    }
    // Frame order index, id, tag, size [V 0x3c0c80..0x3c0ca3]; size is set just before its call.
    // Q14: the two deadline slots are declared here (resetDeadlineSlot() written out): the original
    // keeps a separate 8-byte slot for each [V 0x3c0d44, 0x3c0dc4].
    U32 index;
    U64 id;
    I32 tag;
    U32 size;
    Unk_LobbySlot deadline1,deadline2;
    if (!sub_0996470(0x103,&index,false)) {
        size=8;
        if (!sub_0996500(index,&tag,&id,&size) && id==at<U64>(g_15dee08,0x160)) {
            g_151dc30.sub_099f420();
            sub_030fcc0(g_158d680,false);
            lobbyPage(0xb808d03c);
        }
    }
    if (sub_03afcf0(15) || (sub_03f4a70(g_15d5d40) && at<U8>(sub_03f4a70(g_15d5d40),0x504))) {
        g_151dc30.sub_099f420();
        sub_037adf0(&g_151c030);
        deadline1.value=I32(0xc0000000);
        sub_0418580(g_15dee08,&deadline1.value);
        lobbyPage();
        sub_0309890(g_158d680,0xb731b7e4,0xc6467f2d,0,0,0,0);
    }
    if (g_15c2e40) {
        g_15c2e40=0;
        g_151dc30.sub_099f420();
        lobbyPage(0xb808d03c);
        deadline2.value=I32(0xc0000000);
        sub_0418580(g_15dee08,&deadline2.value);
    }
    if (Unk_MatchSession1af4()) {
        Unk_MatchSession1af4()=0;
        sub_03f1eb0(g_15d5d40,1,1,0,0,0);
        g_15ddb00=1;
        lobbyPage(0x394523e7);
        pulse();
        sub_03afcc0(3,"NET_SM_READY_UP");
    }
}

// @func 0x003c0e60
void sub_03c0e60()
{
    pulse();
    if (sub_09a0b70(&g_151c030)) sub_037c4c0(at<U64>(g_15dee08,0x160));
    else sub_037adf0(&g_151c030);
    sub_0416230(g_15deb5c);
    g_151dc30.sub_099f420();
    pulse();
    sub_03afcc0(40,"NET_SM_LEAVE_GAME");
    at<I32>(g_15dee08,0x4cc)=0;
    lobbyPage(0x53cbb5f2);
    lobbyPage(0xb808d03c);
}

// @func 0x003c0f60
void sub_03c0f60()
{
    sub_03ec480(g_15d5d40);
    sub_03095f0(g_158d680);
    if (sub_0418450(g_15dee08)) {
        pulse();
        sub_03afcc0(20,"NET_SM_START_MATCHMAKING");
        pulse();
        if (g_1598258) {
            pulse();
            g_1598258=0;
            g_15c3810=1;
            sub_030ffa0(g_158d680);
        } else lobbyPage(0xe35f0f1a);
    } else {
        bool custom=at<I32>(g_15dee08,0x4a8)==2;
        pulse();
        sub_03afcc0(19,"NET_SM_CHOOSE_HOST_JOIN");
        lobbyPage(custom?0xb99a3235:0x53cbb5f2);
    }
    if (g_1598078 || g_1598079)
        sub_0309890(g_158d680,g_1598078?0x80e8df28:0xb731b7e4,0xc6467f2d,0,0,0,0);
    g_1598078=g_1598079=0;
}

// @func 0x003c10f0
void sub_03c10f0()
{
    if (at<I32>(g_15d5d40,0x573c)==-1) {
        at<I32>(g_15d5d40,0x573c)=0;
        if (at<I16>(g_15d5d40,0x5740)<0) sub_03ec570(g_15d5d40,0,nullptr,12);
    }
    if (sub_09a0b70(&g_151c030)) g_151c030.sub_09a10f0(false);
    if (!at<U32>(profile(),0x2f8) && sub_03fb590(g_15d5d40,0)) {
        auto* manager=g_15c1f80;
        U32 game=*(const U32*)sub_03fb590(g_15d5d40,0);
        at<U32>(sub_03a6f50(manager),0x2f8)=game;
    }
    sub_03e71a0();
    sub_03eab30(g_15d38c0,0);
    sub_03eace0(g_15d38c0,0);
    sub_03eada0(g_15d38c0,0);
    sub_03eac00(g_15d38c0);
    g_15ddb00=0;
}

// @func 0x003c1210
void sub_03c1210()
{
    void* page=sub_0309370(g_158d680);
    bool active=page && at<U32>(page,0x10)==0xb99a3235;
    if (active) at<U32>(page,0xdc)=sub_09a0b70(&g_151c030)?0:0x2c2f1bb7;
    U32 index,size=4;
    I32 tag,mode;
    if (!sub_0996470(0x110,&index,false)) {
        sub_0996500(index,&tag,&mode,&size);
        if (g_151c030.sub_099ff80() && tag==g_151c030.sub_099ff80()->field_f0)
            at<I32>(g_15dee08,0x4a8)=mode;
    }
    if (!active) return;
    if (sub_09a0b70(&g_151c030) && !at<I32>(g_15dee08,0x4a8)) sub_030fcc0(g_158d680,false);
    if (sub_0418720(g_15dee08) || g_1a92110.sub_0c0a7b0()) sub_030fcc0(g_158d680,false);
}

// @func 0x003bd620
bool sub_03bd620()
{
    if (sub_0a4c0d0(at<Unk_Prefetcher*>(&g_1524a70,0x30))==4) return false;
    if (!loadReady()) return waiting("UpdateNetLoadGamePhase2 - waiting for %s\n");
    if (sub_09a0b70(&g_151dc30)) {
        for (U32 i=0;i<8;++i) {
            auto* p=(U8*)sub_03ec900(g_15d5d40,i);
            if (slot<bool>(p,0x20,0) && !p[0x50c] && !slot<bool>(p,0x18) && !at<U32>(p,0x1e4) && !p[0x1e8]) {
                if (!g_15c341e) {
                    g_15c341e=1;
                    setDeadline(54000);
                } else if (at<U8>(g_156a488,0x2e3d) && sub_0418500(g_15dee08)<=0) {
                    pulse();
                    sub_03c0020();
                }
                return false;
            }
        }
        pulse();
        sub_03d7930(true);
        at<I32>(g_15dee08,0x4cc)=2;
        setDeadline(300);
        g_15c341d=0;
        return true;
    }
    bool ready=at<U8>(sub_03f4a70(g_15d5d40),0x50c);
    if (ready) {
        pulse();
        at<I32>(g_15dee08,0x4cc)=2;
        setDeadline(300);
        g_15c341d=0;
    }
    if (!g_15c341d) {
        sub_03d7930(true);
        g_15c341d=1;
    }
    return ready;
}

// @func 0x003bde40
void sub_03bde40(U32)
{
    if (g_15dee08[0x32]) {
        applyPromotion(6);
        applyPromotion(0x83);
    }
    if (sub_0418720(g_15dee08) && !g_15dee08[0x31] && (!at<U8>(g_156a480,8) || sub_09b32f0())) {
        bool busy=sub_03bb9f0();
        if (sub_03170c0(g_158d680)) return;
        if (busy) sub_0317b20(g_158d680,0xbedd9a5a,sub_03bde20,nullptr);
        else {
            bool online=slot<bool>(g_1524870,0x38);
            sub_03b4b70();
            sub_030e8b0(g_158d680,0x37656388,1,0);
            lobbyError(online?0x6d347be1:0x61a3662e,0xd4326d90);
        }
        return;
    }
    if (sub_03170c0(g_158d680)) return;
    profile();
    if (sub_09a0b70(&g_151c030)) {
        U32 game=at<U32>(g_156a488,0x34ec);
        if (!game) {
            sub_03be280();
            sub_03be450();
            return;
        }
        sub_03be190(game,at<U32>(g_156a488,0x34f0));
        at<U32>(g_156a488,0x34ec)=0;
        at<U32>(g_156a488,0x34f0)=0;
    }
    lobbyPage();
}

// @func 0x003bbfd0
void sub_03bbfd0()
{
    if (sub_0418720(g_15dee08) || (g_1a92110.sub_0c0a7b0() && sub_0317300(g_158d680)!=0x53cbb5f2)) {
        if (sub_0310600(g_158d680,0x53cbb5f2) && !g_158d680[0x2b85]) {
            sub_03095f0(g_158d680);
            sub_030fcc0(g_158d680,false);
            return;
        }
    }
    if (!g_15dee08[0x32] || at<U32>(g_15d5d40,0x57a8)==3) return;
    I32& state=at<I32>(g_15dee08,0x4d4);
    if (!(g_15c33fc&1) && !sub_03170c0(g_158d680) && state>=0) {
        sub_0409e30();
        g_15c33fc=1;
        switch (state) {
        case 0:
            sub_03b4b70();
            sub_030e8b0(g_158d680,0x37656388,1,0);
            break;
        case 1:
            sub_037fb90(g_1598730,0);
            sub_037fb90(g_1598730,1);
            sub_037fde0(g_1598730);
            sub_037fcb0(g_1598730);
            break;
        case 2: g_15dee08[0x4ac]=1; break;
        }
        sub_03170e0(g_158d680,0x587a7162);
        return;
    }
    if (g_15dee08[0x4ac] && !(g_15c33fd&1) && !sub_03170c0(g_158d680)) g_15c33fd=1;
    if (sub_0310600(g_158d680,0xe35f0f1a)) return;
    U32 flow=sub_03afd20();
    if (flow==3 || (flow>=48 && flow<=50)) sub_03bc2a0();
    else if (flow>=51 && flow<=53) {
        I32 event=6;
        sub_038c8d0(&event);
    }
    I32 tag=0;
    U32 id;
    if (getMessage(0x120,tag,&id,4)) sub_03bc700(id);
    tag=0;
    if (getMessage(0x122,tag,&id,4,true)) sub_03bc740();
    if (sub_09a0b70(&g_151c030)) sub_03bc770();
    else sub_03bc920();
}

// @func 0x003bc2a0
void sub_03bc2a0()
{
    if (g_15c2e40) {
        pulse();
        sub_03bcf20();
    } else if (sub_03f4a70(g_15d5d40) && at<U8>(sub_03f4a70(g_15d5d40),0x504)) {
        pulse();
        sub_03bcfa0();
    } else {
        bool valid=sub_038c720();
        switch (sub_03afd20()) {
        case 46:
            at<I32>(g_15dee08,0x4cc)=1;
            if (!sub_03bd080()) {
                if (sub_03afcf0(15)) sub_03bd1c0();
                return;
            }
            sub_03bd130();
            return changeState(47,"NET_SM_CUSTOM_GAME_PRE_LOAD_SCREEN");
        case 47:
            if (sub_03bd440()) changeState(48,"NET_SM_CUSTOM_GAME_LOAD_SCREEN");
            return;
        case 48:
            if (sub_03bd510()) changeState(49,"NET_SM_CUSTOM_GAME_LOAD_SCREEN_2");
            return;
        case 49:
            if (sub_03bd620()) {
                sub_0418530(g_15dee08);
                changeState(50,"NET_SM_CUSTOM_GAME_LOAD_SCREEN_3");
            }
            return;
        case 50: return sub_03bd8c0();
        case 3:
            if (!sub_03bd020()) return;
            if (sub_09a0b70(&g_151c030)) sub_037c130(0x123,nullptr,0);
            sub_0416230(g_15deb5c);
            lobbyPage(0x510aaee9);
            return changeState(47,"NET_SM_CUSTOM_GAME_PRE_LOAD_SCREEN");
        default:
            if (valid) return;
            pulse();
            sub_03bcf20();
        }
    }
    changeState(40,"NET_SM_LEAVE_GAME");
}

// @func 0x003bc920
void sub_03bc920()
{
    I32 tag,mode;
    if (getMessage(0x110,tag,&mode,4) && g_151c030.sub_099ff80() && tag==g_151c030.sub_099ff80()->field_f0)
        at<I32>(g_15dee08,0x4a8)=mode;
    if (getMessage(0x121,tag,&mode,4)) {
        setDeadline(3000);
        sub_0416230(g_15deb5c);
    }
    tag=0;
    if (getMessage(0x123,tag,&mode,4) && g_151c030.sub_099ff80() && g_151c030.sub_099ff80()->field_f0==tag)
        g_15deb5c[0x44]=1;
    if (getMessage(0x107,tag,nullptr,0)) {
        sub_0310550(g_158d680);
        changeState(20,"NET_SM_START_MATCHMAKING");
        sub_03b5b30();
    }
    U8 data[48];
    if (at<I32>(g_15dee08,0x4a8)==2 && getMessage(0x102,tag,data,48,false,true)) {
        connectHost(data,true);
        changeState(8,"NET_SM_CLIENT_CONNECT_TO_HOST");
        sub_038b780();
        sub_030f5f0(g_158d680,0xd5969d29,(void(*)(const I32*))sub_0416150,nullptr);
    }
    if (getMessage(0x11b,tag,data,48,false,true)) {
        if (sub_0411e40(&g_1520050)) return lobbyError(0xa6be56e5,0xd3107e4b);
        connectHost(data,false);
        sub_038bc10();
        sub_03ec480(g_15d5d40);
        at<I32>(g_15dee08,0x4a8)=2;
        sub_030f5f0(g_158d680,0xd5969d29,sub_038bfd0,nullptr);
    }
}

// @func 0x003bf210
void sub_03bf210()
{
    pulse();
    sub_0418440(g_15dee08,true);
    sub_03afca0();
    sub_03ec480(g_15d5d40);
    sub_0405460(g_15dd368);
    sub_0418460(g_15dee08,0);
    sub_03b0000();
    g_151dc30.sub_09a0ba0(GetVersion(g_15dee08,0,0));
    sub_0997050((const Unk_NdNetInfo*)g_15dee08,g_15d38b0,g_15d38b0+1);
    g_151dc30.SetInternalData(0,g_15d38b0,8);
    auto* list=(I32*)LookupPointer(0xe5350103);
    if (g_16f12a8) g_151dc30.sub_099f470(at<U32*>(list,8)[rand()%*list]);
    I32 result=slot<I32>(g_16f12d8,0x30,&g_151dc30,sub_03fb280(g_15d5d40),0,-1,0,0,0);
    if (result<0) {
        pulse();
        return sub_03bf160();
    }
    sub_0310550(g_158d680);
    sub_030f5f0(g_158d680,0x69deab50,(void(*)(const I32*))sub_0416140,nullptr);
    changeState(4,"NET_SM_CREATE_GAME_WAIT");
}

// @func 0x003bf460
void sub_03bf460()
{
    sub_0c84610(2);
    sub_0c84640("Host NET_SM = %i\n",sub_03afd20());
    switch (sub_03afd20()) {
    case 4: {
        I32 status=g_151dc30.sub_09a0bb0();
        if (status==3) {
            sub_03bf980();
            changeState(11,"NET_SM_CLIENT_WAIT_FOR_PARTY_CONNECT_GAME_HOST");
        } else if (status==2 || sub_03afcf0(10)) sub_03bf160();
        return;
    }
    case 11: {
        bool failed=false,ready=true;
        sub_037c630(&failed,&ready);
        if (failed || sub_03afcf0(10)) {
            sub_03bf9e0();
            changeState(19,"NET_SM_CHOOSE_HOST_JOIN");
        } else if (ready) {
            sub_03bfaa0();
            changeState(42,"NET_SM_SETUP_TEAMS");
        }
        return;
    }
    case 42:
        return changeState(17,"NET_SM_SERVER_LOBBY");
    case 17:
        if (sub_03bfb00()) {
            sub_03bfb60();
            changeState(46,"NET_SM_CUSTOM_GAME_HOST_WAIT_INFO");
        } else if (sub_03afcf0(10)) sub_03bfdc0();
        return;
    case 46:
        at<I32>(g_15dee08,0x4cc)=1;
        if (sub_03bd080()) {
            sub_03bff80();
            changeState(3,"NET_SM_READY_UP");
        } else if (sub_03afcf0(15)) sub_03bd1c0();
        return;
    }
}

// @func 0x003c02b0
void sub_03c02b0()
{
    sub_0c84610(2);
    sub_0c84640("Client NET_SM = %i\n",sub_03afd20());
    U32 index,size;
    I32 tag;
    U8 data[56];
    switch (sub_03afd20()) {
    case 8: {
        I32 status=slot<I32>(g_1524840,0x30,Unk_MatchSession1af0());
        if (status==-1 || status==0 || sub_03afcf0(10)) break;
        if (status==2) {
            sub_03c0ae0();
            if (sub_09a0b70(&g_151c030))
                changeState(10,"NET_SM_CLIENT_RESERVE_SLOTS_WAIT");
            else changeState(13,"NET_SM_CLIENT_WAIT_FOR_PARTY_HOST_JOIN");
        }
        return;
    }
    case 10: {
        I32 status=slot<I32>(g_1524840,0x30,Unk_MatchSession1af0());
        if (sub_0996470(0x101,&index,false)) {
            if (seconds()>0 || status==-1 || status==0) break;
            return;
        }
        size=56;
        if (sub_0996500(index,&tag,data,&size)) return;
        U64 id=at<U8>(&g_151dc30,0xc8) ? at<U64>(&g_151dc30,0x18) : 0;
        if (at<U64>(data,40)!=id) return;
        if (!data[0]) break;
        sub_03c0af0(data);
        return changeState(11,"NET_SM_CLIENT_WAIT_FOR_PARTY_CONNECT_GAME_HOST");
    }
    case 11: {
        bool failed=false,ready=true;
        sub_037c630(&failed,&ready);
        if (failed || sub_03afcf0(10)) break;
        U64 id=at<U64>(g_15dee08,0x160);
        if (slot<I32>(g_16f12d8,0x40,&g_151dc30,id)<0) break;
        sendSession(id,true);
        return changeState(15,"NET_SM_CLIENT_JOIN_GAME_WAIT");
    }
    case 13: {
        if (sub_0996470(0x10e,&index,false)) {
            if (sub_03afcf0(10)) {
                pulse();
                sub_03c0a40();
            }
            return;
        }
        size=16;
        if (sub_0996500(index,&tag,data,&size) || at<U64>(data,0)!=at<U64>(g_15dee08,0x160)) return;
        if (data[8]) {
            sub_03ec480(g_15d5d40);
            I32 result=slot<I32>(g_16f12d8,0x40,&g_151dc30,at<U64>(g_15dee08,0x160));
            pulse();
            if (result>=0) return sub_03afcc0(15,"NET_SM_CLIENT_JOIN_GAME_WAIT");
        }
        goto cancel;
    }
    case 15: {
        I32 state=g_151dc30.sub_09a0c20();
        if (state==3) {
            if (g_151dc30.sub_099ff80()) {
                sub_03c0b70();
                sub_03d0990(g_15c3b60,2);
                changeState(18,"NET_SM_CLIENT_LOBBY");
            }
            return;
        }
        if (state==2 || sub_03afcf0(10)) goto cancel;
        return;
    }
    default:
        return;
    }
    pulse();
cancel:
    sub_03c0a40();
    changeState(19,"NET_SM_CHOOSE_HOST_JOIN");
}
