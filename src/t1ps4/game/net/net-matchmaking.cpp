// t1ps4/src/game/net/net-matchmaking.cpp (TU 412, 0x3c1420..0x3c8b82, 94 functions).
// Path and JoinBestRoom name from assert at 0x3c7110. Reconstructed by net8.
// See unk/net-matchmaking.h for shared data and inferred roles.
#include "unk/net-matchmaking.h"

using namespace Unk_Matchmaking;

// @func 0x003c1420
float sub_03c1420(U32 key, float fallback)
{
    auto* v = (const float*)LookupPointerOrDefault(key,nullptr);
    // Q14: Keep the fallback path separate from the scalar maximum.
    if (!v) return fallback;
    return 1.0f > *v ? 1.0f : *v;
}

// @func 0x003c1450
float sub_03c1450(U32 key, float fallback)
{
    auto* v = (const float*)LookupPointerOrDefault(key,nullptr);
    if (!v)
        return fallback;
    float upper = 1.0f<*v ? 1.0f : *v;
    return 0.0f>upper ? 0.0f : upper;
}

// @func 0x003c1490
float sub_03c1490()
{
    return sub_03c1420(0x5d5e5ef0,45);
}

// @func 0x003c14c0
float sub_03c14c0()
{
    return sub_03c1420(0x179c8b60,2);
}

// @func 0x003c14f0
float sub_03c14f0()
{
    return sub_03c1420(0x476b1fe7,10);
}

// @func 0x003c1520
float sub_03c1520()
{
    return sub_03c1420(0x5dc0582d,8);
}

// @func 0x003c1550
float sub_03c1550()
{
    return sub_03c1420(0x2fa05156,30);
}

// @func 0x003c1580
float sub_03c1580()
{
    float a = sub_03c1450(0x6c7ca0a3,-1);
    float b = sub_03c1450(0xa6327d3e,0.125f);
    return a>0 ? a : b;
}

// @func 0x003c1610
void sub_03c1610(float duration)
{
    float now = seconds();
    g_15c37a8 = duration;
    g_15c37ac = now;
}

// @func 0x003c16d0
bool sub_03c16d0()
{
    float elapsed = seconds()-g_15c37ac;
    return elapsed>sub_03c1420(0xceaa99c5,15);
}

// @func 0x003c17d0
void sub_03c17d0(U64 sessionId)
{
    I32 now = frame();
    int oldest = 0;
    float age = 0;
    for (int i=0; i<8; ++i) {
        I32 stamp = g_15c3430[i].frame;
        if (float(now-stamp)/300.0f > age) {
            oldest = i;
            age = float(gameFrame()-stamp)/300.0f;
        }
    }
    g_15c3430[oldest].frame = gameFrame();
    g_15c3430[oldest].session = sessionId;
}

// @func 0x003c1860
bool sub_03c1860()
{
    return at<bool>(&g_15c3822,0);
}

// @func 0x003c1870
void sub_03c1870()
{
    if (IsMeLateJoining())
        sub_038b780();
    g_15c3821 = g_15c3822 = 1;
    sub_03d0850(g_15c3b60);
    g_15c34b0 = 0;
    vote()->flags[2] = vote()->flags[1] = vote()->flags[0] = 0;
    g_15c3818 = 0;
    g_15c3810 = 0;
    vote()->winner = -1;
    g_15c34f8.count = 0;
    sub_0373090(g_15965c0);
    sub_0405460(g_15dd368);
    if (at<U8>(g_156a488,0x34c5) && sub_0c6f800()%5==0) {
        sub_03d0990(g_15c3b60,10);
        g_15c3810 = 1;
    }
    sub_03e71a0();
}

// @func 0x003c1950
void sub_03c1950()
{
    at<I32>(g_15d5d40,0x573c) = -1;
    auto* desc = sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40));
    if (desc[0x5d]) {
        auto* list = at<void*>(desc,0x48);
        U32 base = list ? *at<U32*>(list,8) : 0;
        if (g_16f12a8)
            g_151dc30.sub_099f470(base + at<U32>(g_15dee08,0x4c8));
    }
    if (!g_15c3821)
        sub_03c1870();
    if (sub_09a0b70(&g_151c030))
        g_151c030.sub_09a10f0(true);
}

// @func 0x003c1a00
void sub_03c1a00()
{
    if (!g_15c3821) {
        U32 index;
        sub_0996470(0x108,&index,true);
        return;
    }
    if (!g_151c024) {
        g_151c024 = g_1598078 = 1;
        cancel(13);
    }
    if (sub_0418720(g_15dee08))
        cancel(20);
    if (g_1a92110.sub_0c0a7b0())
        cancel(12);
    U32 id = sub_03fb690(g_15d5d40);
    if (!sub_03e3420(g_15d1a00,nullptr,id) ||
        (sub_0411e40(&g_1520050) && !sub_03e3420(g_15d1a00,(void*)1,id)) || sub_03bbf70(0x1e))
        cancel(14);
    sub_03c2170(&g_15c34f8,false);
    if (received(0x108))
        cancel(6);
    if (received(0x11f))
        g_15c3820 = 1;
    U64 room;
    if (receive(0x103,room)) {
        logTime();
        printf("******************** %llx *************** %llx ***********\n",
               (unsigned long long)room,(unsigned long long)sessionId());
        if (sub_09a0b70(&g_151c030))
            sub_037c4c0(room);
        if (room==sessionId()) {
            logTime();
            printf("Host Asked to leave the room      %i\n",I32(sessionId()));
            releaseConnection();
            g_151dc30.sub_099f420();
            leave();
            sub_03b5b30();
        }
    }
    VoteMessage options;
    if (receive(0x112,options) && !sub_09a0b70(&g_151dc30)) {
        if (at<I32>(g_15dee08,0x138)>1) {
            g_151dc30.sub_099f420();
        } else {
            sub_03c2940(vote(),&options);
            g_15c3818 = 0;
            changeState(0x16,"NET_SM_CLIENT_VOTE_SCREEN");
        }
    }
    Selection msg;
    if (receive(0x109,msg)) {
        I32 now = frame();
        I32 deadline = now + I32(sub_03c14c0()*300.0f);
        sub_04184c0(g_15dee08,&deadline);
        sub_03ec570(g_15d5d40,(I16)msg.choice,nullptr,12);
        sub_03f8cd0(g_15d5d40,msg.first,msg.second);
        sub_03f9510(g_15d5d40,msg.count,msg.entries);
        at<I32>(g_15d5d40,0x5764) = msg.field_20;
        g_15c3818 = 1;
        sub_0418460(g_15dee08,4);
        sub_03c2ae0(vote(),msg.choice);
        sub_0370eb0(g_15965c0);
    }
    Ballot ballot;
    if (receive(0x10a,ballot) && (U32)ballot.choice<2)
        ++vote()->counts[ballot.choice];
    if (received(0x124))
        ++at<I32>(vote(),0x2c);
    if (received(0x125))
        at<I32>(vote(),0x2c) = sub_03ee2b0(g_15d5d40);
    sub_03fe9f0(g_15d5d40);
    // 42 relative jump-table entries at 0x10d1ca4, indexed by state minus 4.
    switch (sub_03afd20()) {
    case 4: sub_03c3060(); break;
    case 5: sub_03c2d40(); break;
    case 6: sub_03c3560(); break;
    case 7: sub_03c36b0(); break;
    case 8: sub_03c39c0(); break;
    case 10: sub_03c3f40(); break;
    case 13: sub_03c4170(); break;
    case 15: sub_03c42a0(); break;
    case 17: sub_03c31f0(); break;
    case 18: sub_03c7c40(false); break;
    case 19: sub_03c2af0(1); break;
    case 20: sub_03c2c80(); break;
    case 21:
    case 22: sub_03c46a0(); break;
    case 23: sub_03c4800(); break;
    case 24: sub_03c4910(); break;
    case 25: sub_03c4b30(); break;
    case 26: sub_03c4c90(); break;
    case 27: sub_03c4fb0(); break;
    case 40: sub_03c5580(); break;
    case 41: sub_03c4540(); break;
    case 43: sub_03c5080(); break;
    case 44: sub_03c5260(); break;
    case 45: sub_03c53b0(); break;
    }
}

// @func 0x003c2170
void sub_03c2170(Group* g, bool sortGroups)
{
    __builtin_memset(g,0,0x244);
    Unk_NetSessionMemberList party, match;
    party.m_count = 0;
    g_151c030.sub_09a0cf0(&party,true);
    for (U32 i=0; i<party.m_count; ++i) {
        auto* member = party.m_members[i];
        appendParty(g,member,false);
        if (((Unk_NetSession*)member)->sub_09a0ce0() || (party.m_count==1 && sub_0411e40(&g_1520050)))
            appendParty(g,member,true);
    }
    match.m_count = 0;
    g_151dc30.sub_09a0cf0(&match,false);
    for (U32 i=0; i<match.m_count && g->count<12; ++i) {
        auto* member = match.m_members[i];
        if (!sub_03c8410(g,(const char*)member))
            appendMember(g,member);
    }
    bool hasTeams = false;
    for (int i=0; i<g->count; ++i) {
        auto& e = g->entries[i];
        if (!e.member)
            continue;
        if (e.field_20) {
            ++e.field_28;
            for (int j=i+1; j<g->count; ++j) {
                auto& other = g->entries[j];
                if (other.member && other.field_20==e.field_20) {
                    ++e.field_28;
                    ++other.field_28;
                }
            }
        } else {
            e.field_28 = 1;
        }
        e.field_2c = ~0u;
        auto* t = sub_03f4190(g_15d5d40,(const char*)e.member,false);
        if (t && t->field_214!=-1) {
            e.field_2c = t->field_214;
            hasTeams = true;
        }
    }
    if ((hasTeams || sortGroups) && g->count>=2) {
        ScopedTempAllocator temp("",0,"");
        U32 bytes = sizeof(Entry)*g->count;
        auto* stack = (I32*)new U8[bytes];
        sub_03c8540(g->entries,g->count,hasTeams ? sub_03c8490 : sub_03c84c0,stack,bytes);
    }
    if (at<I32>(g_15dee08,0x138)<2) {
        I32 limit = at<I32>(description(),0x1c);
        while (g->count<12 && g->count<limit) {
            auto& e = g->entries[g->count++];
            e.kind = 0;
            e.member = nullptr;
        }
    }
    for (int i=0; i<g->count; ++i) {
        auto& e = g->entries[i];
        if (e.member)
            e.connection = g_1524840->vf_48(e.member->field_f0);
    }
    __builtin_memset(g->ids,0,sizeof(g->ids));
    g->numIds = 0;
    for (int i=0; i<g->count; ++i) {
        auto& e = g->entries[i];
        if (e.field_28>=2 && sub_03c8500(g,e.field_20)<0)
            g->ids[g->numIds++] = e.field_20;
    }
}

// @func 0x003c2940
void sub_03c2940(Vote* v, const VoteMessage* msg)
{
    if (sub_09a0b70(&g_151dc30))
        return;
    if (g_15c34b0&1) {
        sub_03095f0(g_158d680);
        g_15c34b0 = 0;
    }
    closeMenu();
    beginVote(v,*msg);
    I32 local;
    sub_09a2890(&local,msg->stamp);
    sub_04184c0(g_15dee08,&local);
    I32 stamp = I32(msg->stamp);
    sub_04184c0(g_15dee08,&stamp);
    sub_0418460(g_15dee08,2);
    sub_03c8300(&g_15c34f8);
    resetPlayers(v);
}

// @func 0x003c2ae0
void sub_03c2ae0(Vote* v, I32 choice)
{
    v->winner = v->choices[1]==choice;
}

// @func 0x003c2af0
void sub_03c2af0(I32 notify)
{
    g_15c3810 = 1;
    g_15c3821 = 0;
    g_15c3822 = 0;
    if (sub_09a0b70(&g_151c030))
        sub_037c130(0x108,nullptr,0);
    else if (g_15c34b0&1)
        sub_037adf0(&g_151c030);
    releaseConnection();
    g_151dc30.sub_099f420();
    sub_0418460(g_15dee08,0);
    if (sub_09a0b70(&g_151c030))
        g_151c030.sub_09a10f0(false);
    if ((U8)notify) {
        sub_030e8b0(g_158d680,0x53cbb5f2,0,0);
        if (!sub_09a0b70(&g_151c030) && g_151c030.sub_099ff80())
            sub_030e8b0(g_158d680,0xb99a3235,0,0);
        if (g_1598078) {
            g_1598078 = 0;
            sub_0309890(g_158d680,0x80e8df28,0xc6467f2d,0,0,0,0);
        }
    }
    sub_03d0990(g_15c3b60,11);
    leave();
}

// @func 0x003c2c80
void sub_03c2c80()
{
    if (g_15c3810)
        return sub_03c2af0(1);
    if (!sub_03c59a0())
        return;
    switch (sub_0317300(g_158d680)) {
    case 0xa0f9734a: case 0xb8c6db1c: case 0xc0eddcb5:
    case 0xee02ef72: case 0xeea24795: case 0xfa192683:
    case 0x003bada6: case 0x004119b8: case 0x3bbf3f78:
    case 0x4b5aaf80: case 0x507d368b: case 0x5d3e1052:
        return;
    }
    if (sub_09a0b70(&g_151c030))
        sub_03c6100();
    else
        sub_03c61e0();
}

// @func 0x003c2d40
void sub_03c2d40()
{
    I32 playlist = sub_03fb3c0(g_15d5d40,at<U32>(profile(),0x2f8));
    g_151dc30.sub_09a0ba0(GetVersion(g_15dee08,1,playlist));
    auto* criteria = search()->criteria + g_15c3814;
    logTime();
    printf("Searching Game with Criteria %i\n",g_15c3814);
    at<I32>(profile(),0x1e58) = 0;
    sub_03c5bc0();
    sub_03fbe90();
    I32 limit = criteria->field_10;
    I32 score = profileScore();
    bool flag = profileFlag();
    void* mgr = g_16f12d8;
    auto find = slot<I32(*)(void*,Unk_NetSession*,I32,U8,I32,I32,I32,bool,U32,I32)>(mgr,0x38);
    I32 a = criteria->field_00;
    U8 b = U8(criteria->field_04);
    U32 region = g_151c030.sub_09a1d20();
    I32 result = find(mgr,&g_151dc30,a,b,score,limit,limit,flag,region,g_15c3814);
    sub_03d0960(g_15c3b60,g_15c3814);
    if (result<0 || sub_03bbf70(0x21)) {
        changeState(0x13,"NET_SM_CHOOSE_HOST_JOIN");
        sub_03d0990(g_15c3b60,0x1a);
        sub_03c2af0(1);
        sub_0309890(g_158d680,0x960c4b28,0xc6467f2d,0,0,0,0);
    } else {
        changeState(6,"NET_SM_CLIENT_GAME_LIST_WAIT");
    }
}

// @func 0x003c3060
void sub_03c3060()
{
    I32 state = g_151dc30.sub_09a0bb0();
    if (state==3 && !sub_03bbf70(0x20))
        return sub_03c62c0();
    if (state==2 || sub_03bbf70(0x20)) {
        changeState(0x13,"NET_SM_CHOOSE_HOST_JOIN");
    } else if (sub_03afcf0(30)) {
        changeState(0x13,"NET_SM_CHOOSE_HOST_JOIN");
        sub_03d0990(g_15c3b60,0x1b);
        sub_03c2af0(1);
        sub_0309890(g_158d680,0x960c4b28,0xc6467f2d,0,0,0,0);
    }
}

// @func 0x003c31f0
void sub_03c31f0()
{
    if (g_15c3810)
        return sub_03c2af0(1);
    sub_038d1e0((void*)sessionId());
    sub_03c6c00();
    float delay = sub_03c6410();
    sub_0c84610(2);
    sub_0c84640("Game starting in %i seconds\n",I32(delay+g_15c37a8-seconds()));
    if (sub_03c6a30(sub_03c6360()))
        sub_03d0990(g_15c3b60,3);
    if (seconds()>delay+g_15c37a8 && !sub_038d060(&g_15c2b44))
        sub_03c6a70();
}

// @func 0x003c3560
void sub_03c3560()
{
    I32 state = g_151dc30.sub_09a0bd0();
    if (g_15c3810)
        return sub_03c2af0(1);
    if (state==1) {
        if (sub_03afcf0(60)) {
            changeState(0x13,"NET_SM_CHOOSE_HOST_JOIN");
            sub_03d0990(g_15c3b60,0x1c);
            sub_03c2af0(1);
            sub_0309890(g_158d680,0x960c4b28,0xc6467f2d,0,0,0,0);
        }
        return;
    }
    float a,b;
    sub_0997050((const Unk_NdNetInfo*)g_15dee08,&a,&b);
    auto* list = g_151dc30.sub_09a0bf0();
    g_15c37b0 = list;
    for (U32 i=0; i<*list; ++i)
        g_15c37c0[i] = 0;
    g_15c34b1 = 0;
    pick();
}

// @func 0x003c36b0
void sub_03c36b0()
{
    if (g_15c3810)
        return sub_03c2af0(1);
    if (g_15c34b1&1) {
        if (seconds()>g_15c37a8)
            sub_03c7210();
    } else if (sub_03c6e90()) {
        JoinBestRoom();
    } else {
        g_15c34b1 = 1;
        float now = seconds();
        float jitter = sub_0c6f700();
        sub_03c1610((jitter+jitter)+(now+1.0f));
    }
}

// @func 0x003c39c0
void sub_03c39c0()
{
    if (g_15c3810)
        return sub_03c2af0(1);
    U32 state = g_1524840->vf_30(Unk_MatchSession1af0());
    if (state==1) {
        bool force = g_151f734[0xf5] && sub_0c6f700()<0.5f;
        if (sub_09a0b70(&g_151c030)) {
            if (sub_03afcf0(sub_03c1550()) || force)
                sub_03c7450();
        } else if (sub_03afcf0(30) || force) {
            changeState(0x13,"NET_SM_CHOOSE_HOST_JOIN");
            sub_03c2af0(1);
            sub_0309890(g_158d680,0x960c4b28,0xc6467f2d,0,0,0,0);
        }
        return;
    }
    if (state!=2 || sub_03bbf70(0x23))
        return sub_03c7280();
    using Query = I32(*)(Unk_1524840*,I32,I32*);
    I32 rtt, bandwidth;
    I32 retRtt = slot<Query>(g_1524840,0x68)(g_1524840,Unk_MatchSession1af0(),&rtt);
    I32 retBandwidth = slot<Query>(g_1524840,0x60)(g_1524840,Unk_MatchSession1af0(),&bandwidth);
    if (retRtt<0 || !rtt) {
        logTime();
        printf("retRtt = %x   retBandwidth = %x   Rtt = %i ms   Bandwidth = %i KBps\n",
               retRtt,retBandwidth,rtt,bandwidth);
        return;
    }
    I32 ping = rtt/1000;
    logTime();
    printf("Ping = %i ms  Bandwidth = %i KBps\n",rtt/1000,bandwidth/8192);
    if (!sub_09a0b70(&g_151c030)) {
        changeState(13,"NET_SM_CLIENT_WAIT_FOR_PARTY_HOST_JOIN");
        return;
    }
    I32 limit = search()->criteria[g_15c3814].field_08;
    if ((limit && ping>=limit) || sub_03bbf70(0x24))
        return sub_03c7350(ping);
    sub_037c1c0(sessionId(),Unk_MatchSession1af0());
    g_15c34c4 = seconds()+6;
    changeState(10,"NET_SM_CLIENT_RESERVE_SLOTS_WAIT");
}

// @func 0x003c3f40
void sub_03c3f40()
{
    if (g_15c3810)
        return sub_03c2af0(1);
    U32 state = g_1524840->vf_30(Unk_MatchSession1af0());
    U32 index;
    if (!sub_0996470(0x101,&index,false)) {
        I32 tag;
        alignas(8) U8 request[0x38];
        U32 size = sizeof(request);
        if (!sub_0996500(index,&tag,request,&size) && at<U64>(request,0x28)==sessionId())
            sub_03c7610(request);
    } else if (seconds()>g_15c34c4 || sub_03bbf70(0x27)) {
        sub_03c7800();
    } else if (state+1<2 || sub_03bbf70(0x28)) {
        sub_03c7280();
    }
}

// @func 0x003c4170
void sub_03c4170()
{
    sub_03ec480(g_15d5d40);
    auto join = slot<I32(*)(void*,Unk_NetSession*,U64)>(g_16f12d8,0x40);
    I32 result = join(g_16f12d8,&g_151dc30,sessionId());
    if (result<0 || sub_03bbf70(0x29)) {
        logTime();
        printf("sceNpMatching2JoinRoom() failed. ret = 0x%x\n",result);
        sub_03c7590();
    } else {
        g_15c381c = 0;
        changeState(15,"NET_SM_CLIENT_JOIN_GAME_WAIT");
    }
}

// @func 0x003c42a0
void sub_03c42a0()
{
    if (g_15c3810)
        return sub_03c2af0(1);
    I32 state = g_151dc30.sub_09a0c20();
    if (state==1) {
        if (sub_03afcf0(30)) {
            changeState(0x13,"NET_SM_CHOOSE_HOST_JOIN");
            sub_03d0990(g_15c3b60,0x1d);
            sub_03c2af0(1);
            sub_0309890(g_158d680,0x960c4b28,0xc6467f2d,0,0,0,0);
        }
        return;
    }
    if (state!=3 || sub_03bbf70(0x2a)) {
        logTime();
        puts("sceNpMatching2JoinRoom() failed. match session status failed");
        return sub_03c7590();
    }
    if (g_15c2e40 || sub_03bbf70(0x2b))
        return sub_03c78c0(false);
    if (!g_151dc30.sub_099ff80())
        return;
    if (sub_09a0b70(&g_151c030))
        sub_037c270(0x113,g_15dee08+0x168,sessionId(),false);
    if ((g_15c381c&1) && I32(g_151c030.sub_09a0910())<=1) {
        sub_038c5d0();
        changeState(0x29,"NET_SM_CLIENT_LATE_JOIN");
    } else {
        sub_03c7a40();
    }
}

// @func 0x003c4540
bool sub_03c4540()
{
    sub_038c6f0();
    if (Unk_MatchSession1af4() && g_15c3820 && g_15c2b30>=8) {
        sub_03f1eb0(g_15d5d40,1,1,1,0,0);
        sub_03c7af0(vote());
        sub_03095f0(g_158d680);
        menuTimer();
        sub_03c7c00(vote());
        changeState(0x2b,"NET_SM_CLIENT_LATE_JOIN_SCREEN");
    }
    return sub_03c7c40(false);
}

// @func 0x003c4690
bool sub_03c4690()
{
    return sub_03c7c40(false);
}

// @func 0x003c46a0
void sub_03c46a0()
{
    if (sub_03c7c40(true))
        return;
    sub_03c6c00();
    if (sub_09a0b70(&g_151dc30) && !sub_03bd080()) {
        if ((expired() && sub_03afcf0(15)) || sub_03bbf70(0x2e))
            KickPlayersNotReceivedInfo();
    } else if (g_15c3818) {
        if (sub_03ee260(g_15d5d40)) {
            sub_03f1eb0(g_15d5d40,1,1,1,0,0);
            sub_03c7d30();
        }
    } else if (sub_0418430(g_15dee08) && expired()) {
        sub_03c7d70();
    }
}

// @func 0x003c4800
void sub_03c4800()
{
    if (sub_03c7c40(true))
        return;
    sub_03c6c00();
    if (expired() && sub_03ee260(g_15d5d40)) {
        menuTimer();
        sub_03c7c00(vote());
        changeState(0x18,"NET_SM_SELECT_LOADOUT_SCREEN");
    }
}

// @func 0x003c4910
void sub_03c4910()
{
    if (sub_03c7c40(true))
        return;
    if (sub_0317300(g_158d680)==0x394523e7 && (g_15c3823 || expired())) {
        sub_0405460(g_15dd368);
        sub_04055a0(g_15dd368);
        menuTimer();
        sub_03c7e80(vote());
        changeState(0x19,"NET_SM_SELECT_CLAN_BOOSTER_SCREEN");
    }
    loadLevel();
}

// @func 0x003c4b30
void sub_03c4b30()
{
    if (sub_03c7c40(true))
        return;
    if (sub_0317300(g_158d680)==0xee2e22e7 && (g_15c3823 || (expired() && !g_151f734[0xdb])))
        sub_040a320(0x69e10dad);
    loadLevel();
}

// @func 0x003c4c90
void sub_03c4c90()
{
    if (sub_03c7c40(true))
        return;
    if ((at<U8>(g_156a488,0x2e3d) && sub_03afcf0(180)) || g_1a92110.sub_0c0a7b0())
        loadingTimeout();
    if (sub_0a4c0d0(g_1524a70.field_30)==4)
        return;
    if (!sub_0794e60(g_1524a70.field_40,1) || g_151f734[0xdb]) {
        const char* level = sub_07a0430(g_1524a70.field_48,true);
        sub_0c84610(2);
        sub_0c84640("UpdateMatchmakingLobby_Loading - waiting for %s\n",level ? level+0x34 : "NULL");
        return;
    }
    auto elapsed = sub_0418540(g_15dee08);
    if (!sub_0b0a0b0(g_1820740) && elapsed.m_value<6001) {
        sub_0c84610(2);
        sub_0c84640("UpdateMatchmakingLobby_Loading - waiting for textures %f/%f\n",
                   elapsed.m_value/300.0f,20.0);
        return;
    }
    auto& sent = at<U8>(vote(),0x28);
    auto& ready = at<I32>(vote(),0x2c);
    if (sub_09a0b70(&g_151dc30)) {
        if (!sent) {
            ++ready;
            sent = 1;
        }
        I32 count = ready;
        if (count<I32(sub_03ee2b0(g_15d5d40)))
            return;
        sub_03f1eb0(g_15d5d40,1,0,2,0,0);
        sub_03e7110(0x125,nullptr,0);
    } else {
        if (!sent) {
            sub_03e7110(0x124,nullptr,0);
            sent = 1;
        }
        if (!Unk_MatchSession1af4())
            return;
        I32 count = ready;
        if (count<I32(sub_03ee2b0(g_15d5d40)))
            return;
        sub_03f1eb0(g_15d5d40,1,0,2,0,0);
    }
    sub_03c7e00(false);
}

// @func 0x003c4fb0
void sub_03c4fb0()
{
    if (sub_03c7c40(true) || !sub_0794e60(g_1524a70.field_40,1))
        return;
    if (sub_09a0b70(&g_151dc30)) {
        if (!expired())
            return;
    } else if (!Unk_MatchSession1af4()) {
        return;
    }
    sub_03c7e00(false);
}

// @func 0x003c5080
void sub_03c5080()
{
    if (sub_03c7ec0() || sub_03c7c40(true))
        return;
    if (sub_0317300(g_158d680)==0x394523e7 && (g_15c3823 || expired())) {
        sub_04055a0(g_15dd368);
        menuTimer();
        sub_03c7e80(vote());
        changeState(0x2c,"NET_SM_CLIENT_LATE_JOIN_SCREEN_2");
    } else if (readyMenu()) {
        lateJoinScreen();
    } else {
        sub_030e8b0(g_158d680,0x394523e7,0,0);
    }
}

// @func 0x003c5260
void sub_03c5260()
{
    if (sub_03c7ec0() || sub_03c7c40(true))
        return;
    if (sub_0317300(g_158d680)==0xee2e22e7 && (g_15c3823 || (expired() && !g_151f734[0xdb]))) {
        sub_0435960(0);
        sub_0435960(1);
        U32 menu = sub_0395590(g_159b218) && sub_0418450(g_15dee08) ? 0x69e10dad : 0x510aaee9;
        sub_030e8b0(g_158d680,menu,0,0);
    }
    if (readyMenu())
        lateJoinScreen();
}

// @func 0x003c53b0
void sub_03c53b0()
{
    if (sub_03c7ec0())
        return;
    if (sub_03afcf0(180) || g_1a92110.sub_0c0a7b0())
        loadingTimeout();
    if (sub_0a4c0d0(g_1524a70.field_30)==4)
        return;
    sub_038c6f0();
    if (!sub_0794e60(g_1524a70.field_40,1) || g_151f734[0xdb])
        return;
    auto elapsed = sub_0418540(g_15dee08);
    if (sub_0b0a0b0(g_1820740) || elapsed.m_value>=6001) {
        sub_038c660();
        g_15ddb00 = 0;
        sub_03c7e00(true);
    }
}

// @func 0x003c5580
void sub_03c5580()
{
    sub_038b780();
    if (!g_15c3810)
        sub_03c1870();
    g_15ddb00 = 0;
    if (g_151dc30.sub_09a10d0()!=1) {
        sub_03ec480(g_15d5d40);
        changeState(0x14,"NET_SM_START_MATCHMAKING");
    }
}

// @func 0x003c5600
bool sub_03c5600(U64 id)
{
    for (const auto& item : g_15c3430)
        if (item.session==id && gameFrame()-item.frame<9000)
            return true;
    return false;
}

// @func 0x003c5720
void sub_03c5720(I32 choice)
{
    logChannel();
    g_15c3818 = 1;
    sub_03ec570(g_15d5d40,(I16)choice,nullptr,g_151dc30.sub_09a0910());
    I32 now = frame();
    // Q14: the deadline sits in its own 8-aligned slot: a one-member object, not a scalar.
    struct { I32 m_value; } deadline = {now + I32(sub_03c14c0()*300.0f)};
    sub_04184c0(g_15dee08,&deadline.m_value);
    sub_0418460(g_15dee08,4);
    Selection msg;
    msg.id = sessionId();
    sub_03c2ae0(vote(),choice);
    msg.choice = at<I16>(g_15d5d40,0x5740);
    auto time = sub_0418470(g_15dee08);
    msg.stamp = sub_09a28e0(&time.m_value);
    msg.second = 0;
    msg.field_20 = 0;
    auto* desc = sub_03ee260(g_15d5d40);
    sub_03f8e80(g_15d5d40,desc && !at<U8>(desc,0x6c) ? at<I32>(desc,0x68) : 1);
    msg.count = sub_03f94f0(g_15d5d40,msg.entries);
    // The image only writes the first selection when a choice exists.
    if (msg.count>0)
        msg.first = msg.entries[0];
    sub_03f8cd0(g_15d5d40,msg.first,msg.second);
    sub_03f9510(g_15d5d40,msg.count,msg.entries);
    at<I32>(g_15d5d40,0x5764) = msg.field_20;
    sub_03e7110(0x109,&msg,0x48);
    sub_0370eb0(g_15965c0);
}

// @func 0x003c58d0
void sub_03c58d0()
{
    if (sub_0317300(g_158d680)==0x394523e7 || sub_0317300(g_158d680)==0xee2e22e7 ||
        sub_0317300(g_158d680)==0x69e10dad || sub_0317300(g_158d680)==0x510aaee9)
        sub_030e8b0(g_158d680,0xe35f0f1a,0,0);
    g_151dc30.sub_099f420();
    sub_0418460(g_15dee08,0);
    sub_03f1eb0(g_15d5d40,0,1,2,0,0);
    leave();
}

// @func 0x003c59a0
bool sub_03c59a0()
{
    if (!description()[0x5d])
        return true;
    I32 n = at<I32>(g_15dee08,0x4c8);
    if (n>0) {
        U32 count = g_151c030.sub_09a0910();
        if (count < sub_03fbf10(g_15d5d40)) {
            sub_03c2af0(1);
            sub_0309890(g_158d680,0xfee114d9,0xc6467f2d,0xa61a5e3f,0,0,0xe1e040aa);
            return false;
        }
    } else if (!n && at<bool>(&g_151c030,0x1b2c)) {
        sub_03c2af0(1);
        return false;
    }
    return true;
}

// @func 0x003c5a70
bool sub_03c5a70()
{
    U32 count = g_151c030.sub_09a0910();
    if (count==sub_03f3420(g_15d5d40))
        return true;
    if (!g_15dee08[0x4c4])
        return false;
    if (!at<U8>(g_156a488,0x2e3d)) {
        U64 flags = at<U64>(g_156a480,0x910);
        if (flags&1)
            return true;
        if (flags&2)
            return false;
    }
    if (g_15c3814>=search()->count)
        return true;
    if (sub_0418430(g_15dee08))
        return false;
    float chance = sub_03c1580();
    return chance>sub_0c6f700();
}

// @func 0x003c5bc0
I32 sub_03c5bc0()
{
    if (!sub_03fbed0(g_15d5d40) || !description() || at<I32>(description(),0x60)<0)
        return 0;
    return at<I32>(description(),0x60);
}

// @func 0x003c5c40
void sub_03c5c40()
{
    float now = seconds();
    sub_03c1610(now+sub_03c1520());
    I32 playlist = sub_03fb3c0(g_15d5d40,at<U32>(profile(),0x2f8));
    g_151dc30.sub_09a0ba0(GetVersion(g_15dee08,1,playlist));
    at<I32>(profile(),0x1e3c) = 0;
    at<I32>(profile(),0x1e58) = 0;
    I32 score = profileScore();
    bool flag = profileFlag();
    auto* cap = (const I32*)LookupPointer(0x6ca29d9b);
    I32 limit = !cap || *cap>=255 ? 255 : *cap<0 ? 0 : *cap;
    sub_03d0a70(g_15c3b60);
    void* mgr = g_16f12d8;
    auto create = slot<I32(*)(void*,Unk_NetSession*,U32,U32,I32,bool,U32,I32)>(mgr,0x30);
    U32 size = sub_03f3420(g_15d5d40);
    I32 result = create(mgr,&g_151dc30,size,0,score,flag,g_151c030.sub_09a1d20(),limit);
    if (result<0 || sub_03bbf70(0x1f)) {
        createFailed(result);
        sub_03c2af0(1);
        sub_0309890(g_158d680,0x960c4b28,0xc6467f2d,0,0,0,0);
    } else {
        changeState(4,"NET_SM_CREATE_GAME_WAIT");
    }
}

// @func 0x003c6100
void sub_03c6100()
{
    g_15c34b1 = 0;
    sub_03afca0();
    sub_03ec480(g_15d5d40);
    sub_0418460(g_15dee08,1);
    sub_03b0000();
    sub_0418440(g_15dee08,sub_03c5a70());
    g_15c3814 = 0;
    if (sub_0418430(g_15dee08))
        return sub_03c5c40();
    logTime();
    puts("****************** SEARCH ******************");
    g_15c34b4 = 0;
    changeState(5,"NET_SM_CLIENT_START");
}

// @func 0x003c61e0
void sub_03c61e0()
{
    sub_0418460(g_15dee08,1);
    U32 index;
    if (sub_0996470(0x113,&index,false))
        return;
    alignas(8) U8 data[0x30];
    I32 tag;
    U32 size = sizeof(data);
    if (sub_0996500(index,&tag,data,&size))
        return;
    sub_03b0000();
    sub_0418440(g_15dee08,false);
    sub_03afca0();
    sub_038b780();
    at<U64>(g_15dee08,0x160) = at<U64>(data,0x28);
    I32 connection = g_1524840->vf_20((const Unk_NpId*)data);
    Unk_MatchSession1af0() = connection;
    slot<void(*)(void*,I32)>(g_1524840,0x28)(g_1524840,connection);
    changeState(8,"NET_SM_CLIENT_CONNECT_TO_HOST");
}

// @func 0x003c62c0
void sub_03c62c0()
{
    at<U64>(g_15dee08,0x160) = g_151dc30.field_18;
    sub_038c8e0(&g_15c2b44,sub_03f3420(g_15d5d40));
    sub_037c5b0();
    at<U64>(g_15dee08,0x160) = g_151dc30.field_18;
    auto* host = g_151dc30.sub_09a0120();
    sub_037c270(0x113,host,g_151dc30.field_18,true);
    changeState(0x11,"NET_SM_SERVER_LOBBY");
}

// @func 0x003c6360
I32 sub_03c6360()
{
    Unk_NetSessionMemberList list;
    list.m_count = 0;
    g_151dc30.sub_09a0cf0(&list,false);
    auto* local = g_151dc30.sub_09a02c0();
    I32 count = 0;
    for (U32 i=0; i<list.m_count; ++i) {
        auto* member = list.m_members[i];
        if (g_1524840->vf_30(member->field_f0)==2 || member==local)
            ++count;
    }
    return count;
}

// @func 0x003c6410
float sub_03c6410()
{
    if (!sub_0418430(g_15dee08))
        return 0;
    I32 count = sub_03c6360();
    static const I32 values[] = {0,4,8,15,20,25,30,35,40,50,50,50,0};
    return at<I32>(g_151f734,0x68)==1 ? 4.0f : float(values[count]);
}

// @func 0x003c64f0
bool sub_03c64f0(U32 count)
{
    if (g_151f734[0x5d])
        return true;
    U32 remaining = count%sub_03fc080(g_15d5d40);
    if (!remaining)
        return true;
    auto* selected = (U8*)__builtin_alloca(remaining);
    I32 index = I32(count)-1;
    U32 depth = 0;
    auto* g = &g_15c34f8;
    while (remaining) {
        if (index<0 || index>=g->count || g->entries[index].field_28>remaining ||
            sub_03bbf70(0x22)) {
            if (!depth || sub_03bbf70(0x22)) {
                leaveSession();
                return false;
            }
            // 0x3c6570 uses the old depth as the index before decrementing.
            index = selected[depth--];
            index -= g->entries[index].field_28;
            continue;
        }
        const auto& e = g->entries[index];
        if (!e.flags[1]) {
            selected[depth++] = (U8)index;
            remaining -= e.field_28;
        }
        index -= e.field_28;
    }
    if (!depth)
        return true;
    g_151dc30.sub_09a10f0(true);
    logChannel();
    g_151dc30.sub_09a1140(true);
    for (U32 i=0; i<depth; ++i) {
        I32 pos = selected[i];
        auto* entry = pos<g->count ? &g->entries[pos] : nullptr;
        for (U32 j=0; j<entry->field_28; ++j)
            g_151dc30.sub_09a09b0(g->entries[pos--].member->field_e8,false);
    }
    return false;
}

// @func 0x003c6760
void sub_03c6760()
{
    g_151dc30.sub_09a1170();
    g_151dc30.sub_09a10f0(true);
    sub_03c6840(vote());
    sub_03095f0(g_158d680);
    Unk_NetSessionMemberList list;
    list.m_count = 0;
    g_151dc30.sub_09a0cf0(&list,false);
    for (U32 i=0; i<list.m_count; ++i) {
        auto* t = AddOrUpdateNetPlayer(g_15d5d40,&g_151dc30,list.m_members[i],0,false);
        at<U8>(t,0x239) = 0;
    }
    g_15c3818 = 0;
    changeState(0x15,"NET_SM_SERVER_VOTE_SCREEN");
}

// @func 0x003c6840
void sub_03c6840(Vote* v)
{
    if (!sub_09a0b70(&g_151dc30))
        return;
    closeMenu();
    I32 now = frame();
    struct { I32 value; } deadline = { now + I32(sub_03c1490()*300.0f) };   // Q14: one-member struct, for its stack slot
    sub_04184c0(g_15dee08,&deadline.value);
    sub_0418460(g_15dee08,2);
    sub_03c8300(&g_15c34f8);
    VoteMessage msg;
    GetRandomNetGameIndexPair(g_15d5d40,sub_03fb380(g_15d5d40),msg.choices,msg.choices+1);
    msg.stamp = sub_0418470(g_15dee08).m_value;
    sub_03e7110(0x112,&msg,16);
    beginVote(v,msg);
    resetPlayers(v);
}

// @func 0x003c6a30
bool sub_03c6a30(I32 count)
{
    if ((U32)count>=sub_03fbef0(g_15d5d40))
        return true;
    I32 limit = at<I32>(g_151f734,0x68);
    return limit && limit<=count;
}

// @func 0x003c6a70
void sub_03c6a70()
{
    sub_03c2170(&g_15c34f8,true);
    I32 count = sub_03c6360();
    if (!sub_03c6a30(count))
        return leaveSession();
    sub_03d0990(g_15c3b60,3);
    if (g_151f734[0x93] && description()[0x64] && !sub_03c64f0(count))
        sub_03c2170(&g_15c34f8,false);
    else
        sub_03c6760();
}

// @func 0x003c6c00
void sub_03c6c00()
{
    if (!sub_09a0b70(&g_151dc30))
        return;
    U32 count = g_151dc30.sub_09a0910();
    U32 limit = sub_03f3420(g_15d5d40);
    bool started = g_15c3818;
    if (count<limit && !started && at<U8>(&g_151dc30,0x1a9d) && sub_03c16d0()) {
        logTime();
        printf("Turning off criteria limit (LQ room) because we only have %d players and have not started yet\n",
               g_151dc30.sub_09a0910());
        g_151dc30.sub_09a1140(false);
    }
    if (!started)
        return;
    auto* force = (const U32*)LookupPointer(0xcf8f9cb5);
    if (force && *force) {
        logTime();
        printf("Turning on criteria limit (HQ room) because net-matchmaking-force-criteria-limit-for-late-joiners is 0x%08X\n",*force);
        g_151dc30.sub_09a1140(true);
    }
    auto* clear = (const U32*)LookupPointer(0x6bff1992);
    if (clear && *clear) {
        logTime();
        printf("Turning off criteria limit (LQ room) because net-matchmaking-clear-criteria-limit-for-late-joiners is 0x%08X\n",*clear);
        g_151dc30.sub_09a1140(false);
    }
}

// @func 0x003c6e90
bool sub_03c6e90()
{
    g_15c34b8 = nullptr;
    g_151dc24 = -1;
    g_15c34c0 = 0;
    float best = 0;
    for (U32 i=0; i<*g_15c37b0; ++i) {
        if (g_15c37c0[i])
            continue;
        auto* room = (Room*)(g_15c37b0+2)+i;
        if (sub_03c5600(room->id))
            continue;
        U32 flags = room->flags;
        float score = float(room->players);
        if (g_151c030.sub_09a1d20()==room->region)
            score += 10;
        if (flags&1) {
            if (description() && description()[0x5d])
                continue;
            if (I32(g_151c030.sub_09a0910())>1 || !g_151f734[0xab])
                continue;
        }
        U32 players = room->players;
        if (players==sub_03f3420(g_15d5d40) || g_1524840->vf_80((const Unk_NpId*)room->host))
            continue;
        if (score>best || g_151dc24==-1) {
            g_151dc24 = i;
            g_15c34c0 = flags;
            g_15c34b8 = room;
            best = score;
        }
    }
    if (g_15c34b8)
        sub_03d0aa0(g_15c3b60);
    return g_15c34b8!=nullptr;
}

// @func 0x003c70d0
void JoinBestRoom()
{
    RECON_ASSERT(g_15c34b8,"g_bestRoom",
                 "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-matchmaking.cpp",
                 "JoinBestRoom",0x50b);
    logTime();
    printf("*********** Joining Room %s %i players\n",(const char*)g_15c34b8->host,g_15c34b8->players);
    auto* room = g_15c34b8;
    __builtin_memcpy(g_15dee08+0x168,room->host,36);
    at<U64>(g_15dee08,0x160) = room->id;
    I32 connection = g_1524840->vf_20((const Unk_NpId*)room->host);
    Unk_MatchSession1af0() = connection;
    slot<void(*)(void*,I32)>(g_1524840,0x28)(g_1524840,connection);
    g_151dc30.sub_09a11b0(g_15c34c0);
    g_15c381c = g_15c34c0;
    sub_038b780();
    changeState(8,"NET_SM_CLIENT_CONNECT_TO_HOST");
}

// @func 0x003c7210
void sub_03c7210()
{
    ++g_15c3814;
    g_15c34b4 = 0;
    I32 count = search()->count;
    I32 index = g_15c3814;
    logChannel();
    if (index<count)
        sub_03afcc0(5,"NET_SM_CLIENT_START");
    else
        sub_03afcc0(0x28,"NET_SM_LEAVE_GAME");
}

// @func 0x003c7280
void sub_03c7280()
{
    releaseConnection();
    if (sub_09a0b70(&g_151c030)) {
        g_15c37c0[g_151dc24] = 1;
        sub_03d0b30(g_15c3b60);
        pick();
    } else {
        sub_037c570(sessionId());
        leave();
    }
}

// @func 0x003c7350
void sub_03c7350(I32 ping)
{
    auto* criteria = search()->criteria + g_15c3814;
    logTime();
    printf("PingCriteria failed %i < %i\n",ping,criteria->field_08);
    releaseConnection();
    g_15c37c0[g_151dc24] = 1;
    sub_03d0b00(g_15c3b60,ping,criteria->field_08);
    pick();
}

// @func 0x003c7450
void sub_03c7450()
{
    logTime();
    puts("Activate Connection took too long");
    releaseConnection();
    g_15c37c0[g_151dc24] = 1;
    sub_03d0ad0(g_15c3b60);
    pick();
}

// @func 0x003c7510
void sub_03c7510()
{
    releaseConnection();
    g_15c37c0[g_151dc24] = 1;
    sub_03d0b60(g_15c3b60);
    pick();
}

// @func 0x003c7590
void sub_03c7590()
{
    releaseConnection();
    sub_037c4c0(sessionId());
    leave();
}

// @func 0x003c7610
void sub_03c7610(const U8* request)
{
    if (!request[0] || sub_03bbf70(0x25))
        return sub_03c7510();
    sub_037c5b0();
    sub_03ec480(g_15d5d40);
    auto join = slot<I32(*)(void*,Unk_NetSession*,U64)>(g_16f12d8,0x40);
    I32 result = join(g_16f12d8,&g_151dc30,sessionId());
    if (result<0 || sub_03bbf70(0x26)) {
        logTime();
        printf("sceNpMatching2JoinRoom() failed. ret = 0x%x\n",result);
        return sub_03c7590();
    }
    bool flag = request[0x30]!=0;
    if (flag)
        g_15c3820 = 0;
    g_151dc30.sub_09a11b0(flag);
    g_15c381c = flag;
    changeState(15,"NET_SM_CLIENT_JOIN_GAME_WAIT");
}

// @func 0x003c7800
void sub_03c7800()
{
    releaseConnection();
    logTime();
    puts("Joining Request timed out");
    g_15c37c0[g_151dc24] = 1;
    sub_03d0b90(g_15c3b60);
    pick();
}

// @func 0x003c78c0
void sub_03c78c0(bool notify)
{
    logTime();
    puts("matchmaking room destroyed");
    releaseConnection();
    sub_03d0bc0(g_15c3b60);
    if (notify)
        sub_03d0990(g_15c3b60,0x15);
    sub_03c58d0();
    if (notify) {
        sub_03b5b30();
        sub_0309890(g_158d680,0xb731b7e4,0xc6467f2d,0,0,0,0);
    }
}

// @func 0x003c79a0
void sub_03c79a0(bool notify)
{
    logTime();
    puts("matchmaking room host left");
    if (notify)
        sub_03d0990(g_15c3b60,0x16);
    sub_03c58d0();
    if (notify) {
        sub_03b5b30();
        sub_0309890(g_158d680,0xb731b7e4,0xc6467f2d,0,0,0,0);
    }
}

// @func 0x003c7a40
void sub_03c7a40()
{
    Unk_NetSessionMemberList list;
    list.m_count = 0;
    g_151dc30.sub_09a0cf0(&list,false);
    for (U32 i=0; i<list.m_count; ++i)
        AddOrUpdateNetPlayer(g_15d5d40,&g_151dc30,list.m_members[i],0,false);
    sub_03d0990(g_15c3b60,2);
    changeState(0x12,"NET_SM_CLIENT_LOBBY");
}

// @func 0x003c7af0
void sub_03c7af0(Vote* v)
{
    if (sub_09a0b70(&g_151dc30))
        return;
    v->selected = 0;
    v->winner = 0;
    const I32 choice = at<I16>(g_15d5d40,0x5740);
    v->choices[0] = choice;
    v->choices[1] = choice;
    v->counts[0] = 1;
    v->counts[1] = 0;
    v->flags[0] = 1;
    v->flags[1] = 0;
    v->flags[2] = 0;
    // Q14: the deadline sits in its own 8-aligned slot: a one-member object, not a scalar.
    struct { I32 m_value; } deadline = {at<I32>(v,0x1c)+1500};
    sub_04184c0(g_15dee08,&deadline.m_value);
    sub_0418460(g_15dee08,3);
    sub_03c8300(&g_15c34f8);
    sub_0371600(g_15965c0);
    sub_03f1eb0(g_15d5d40,1,1,0,0,0);
}

// @func 0x003c7c00
void sub_03c7c00(Vote* v)
{
    if (!v->flags[1]) {
        v->flags[1] = 1;
        g_15c3823 = 0;   // Q14: written before g_15ddb00 to reproduce the address-register order
        g_15ddb00 = 1;
        sub_030e8b0(g_158d680,0x394523e7,0,0);
    }
}

// @func 0x003c7c40
bool sub_03c7c40(bool notify)
{
    if (g_1a92110.sub_0c0a7b0()) {
        sub_03d0990(g_15c3b60,12);
        sub_03c2af0(1);
        sub_030e8b0(g_158d680,0x53cbb5f2,0,0);
    } else if (g_15c3810) {
        sub_03c2af0(1);
    } else if (g_15c2e40 || !g_151dc30.field_18 || sub_03bbf70(0x2c)) {
        sub_03c78c0(notify);
    } else if ((sub_03f4a70(g_15d5d40) && at<U8>(sub_03f4a70(g_15d5d40),0x504)) ||
               sub_03bbf70(0x2d)) {
        sub_03c79a0(notify);
    } else {
        return false;
    }
    return true;
}

// @func 0x003c7d30
void sub_03c7d30()
{
    logChannel();
    sub_03afcc0(0x17,"NET_SM_POST_VOTE_SCREEN");
}

// @func 0x003c7d70
void sub_03c7d70()
{
    sub_03c5720(sub_03c7dc0(vote()));
}

// @func 0x003c7dc0
I32 sub_03c7dc0(Vote* v)
{
    if (v->counts[1]>v->counts[0])
        return v->choices[1];
    if (v->counts[0]>v->counts[1])
        return v->choices[0];
    return v->choices[sub_0c6f800()&1];
}

// @func 0x003c7e00
void sub_03c7e00(bool flag)
{
    void* task;
    if (sub_09a0b70(&g_151dc30))
        task = sub_0832b60(sub_0834f10(g_164a780),0x9f2aeafb,0xf9f6ea5d);
    else {
        Unk_MatchSession1af4() = 0;
        task = sub_03b59b0();
    }
    if (flag)
        sub_038c660();
    else
        sub_038b780();
    sub_037da00(task,false);
    g_15c3821 = 0;
}

// @func 0x003c7e80
void sub_03c7e80(Vote* v)
{
    if (!v->flags[2]) {
        v->flags[2] = 1;
        g_15c3823 = 0;   // Q14: written before g_15ddb00 to reproduce the address-register order
        g_15ddb00 = 1;
        sub_030e8b0(g_158d680,0xee2e22e7,0,0);
    }
}

// @func 0x003c7ec0
bool sub_03c7ec0()
{
    if (g_15c3810) {
        sub_03c2af0(1);
    } else if (g_15c2e40 || !g_151dc30.field_18) {
        sub_03c78c0(true);
    } else if (sub_03f4a70(g_15d5d40) && at<U8>(sub_03f4a70(g_15d5d40),0x504)) {
        sub_03c79a0(true);
    } else if (!IsMeLateJoining()) {
        sub_03d0990(g_15c3b60,0x17);
        sub_03c58d0();
    } else {
        return false;
    }
    return true;
}

// @func 0x003c8060
void sub_03c8060(void* p)
{
    updateMenu(p,true);
}

// @func 0x003c8190
void sub_03c8190(void* p)
{
    updateMenu(p,false);
}

// @func 0x003c8290
void sub_03c8290(void* p)
{
    if (at<U64>(p,8)) {
        g_15c3810 = 1;
        sub_03d0990(g_15c3b60,5);
        at<U32>(g_15dee08,0x4c8) = 0;
        if (sub_09a0b70(&g_151c030))
            g_151c030.sub_09a10f0(false);
        else
            sub_037adf0(&g_151c030);
    }
    g_15c34b0 = 0;
}

// @func 0x003c8300
void sub_03c8300(Group* g)
{
    for (int i=0; i<g->count; ++i) {
        auto& e = g->entries[i];
        if (e.connection && !e.flags[1]) {
            auto voice = slot<Unk_9a3a00*(*)(void*)>(e.connection,0x60);
            voice(e.connection)->sub_09a3b90(false);
        }
    }
}

// @func 0x003c8360
void sub_03c8360(Vote* v, I32 choice)
{
    v->selected = choice!=0;
    ++v->counts[v->selected];
    Ballot msg;
    msg.id = at<U64>(g_15dee08,0x160);
    msg.choice = choice;
    msg.flag = 0;
    sub_03e7110(0x10a,&msg,16);
}

// @func 0x003c83b0
I32 sub_03c83b0(Vote* v,U32 total)
{
    U32 half = total/2;
    if (v->counts[0]>half)
        return v->choices[0];
    if (v->counts[1]>half)
        return v->choices[1];
    if (v->counts[1]==half && v->counts[0]==half && v->counts[1]+v->counts[0]==total)
        return v->choices[sub_0c6f800()&1];
    return -1;
}

// @func 0x003c8400
void sub_03c8400(void* p)
{
    at<U8>(p,1) = 1;
}

// @func 0x003c8410
Entry* sub_03c8410(Group* group, const char* name)
{
    int count = group->count;
    for (int i=0; i<count; ++i)
        if (!__builtin_strcmp((const char*)group->entries[i].member,name))
            return group->entries+i;
    return nullptr;
}

// @func 0x003c8490
I32 sub_03c8490(const Entry* a, const Entry* b)
{
    if (a->field_2c>b->field_2c)
        return -1;
    if (a->field_2c<b->field_2c)
        return 1;
    return a<b ? -1 : 1;
}

// @func 0x003c84c0
I32 sub_03c84c0(const Entry* a, const Entry* b)
{
    if (a->field_28>b->field_28)
        return -1;
    if (a->field_28<b->field_28)
        return 1;
    if (a->field_20>b->field_20)
        return -1;
    if (a->field_20<b->field_20)
        return 1;
    return a<b ? -1 : 1;
}

// @func 0x003c8500
I32 sub_03c8500(Group* g, U64 id)
{
    for (int i=0; i<g->numIds; ++i)
        if (g->ids[i]==id)
            return i;
    return -1;
}

// @func 0x003c8540
void sub_03c8540(Entry* entries, I32 count, Unk_MatchCompare cmp, I32* stack, U32 bufferSize)
{
    I32 lo = 0, hi = count-1, depth = 0;
    for (;;) {
        if (hi-lo<7) {
            for (I32 i=lo+1; i<=hi; ++i) {
                Entry value = entries[i];
                I32 j = i-1;
                while (j>=0 && cmp(&entries[j],&value)>0) {
                    entries[j+1] = entries[j];
                    --j;
                }
                entries[j+1] = value;
            }
            if (!depth)
                break;
            hi = stack[depth--];
            lo = stack[depth--];
            continue;
        }
        swapEntries(entries[(lo+hi)>>1],entries[lo+1]);
        if (cmp(entries+lo,entries+hi)>0)
            swapEntries(entries[lo],entries[hi]);
        if (cmp(entries+lo+1,entries+hi)>0)
            swapEntries(entries[lo+1],entries[hi]);
        if (cmp(entries+lo,entries+lo+1)>0)
            swapEntries(entries[lo],entries[lo+1]);
        Entry pivot = entries[lo+1];
        I32 i = lo+1, j = hi;
        for (;;) {
            do { ++i; } while (i<=j && cmp(entries+i,&pivot)<0);
            do { --j; } while (j>=i && cmp(entries+j,&pivot)>0);
            if (j<i)
                break;
            swapEntries(entries[i],entries[j]);
        }
        entries[lo+1] = entries[j];
        entries[j] = pivot;
        depth += 2;
        RECON_ASSERT(depth<=(I32)bufferSize,"jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if (hi-i+1>=j-lo) {
            stack[depth] = hi;
            stack[depth-1] = i;
            hi = j-1;
        } else {
            stack[depth] = j-1;
            stack[depth-1] = lo;
            lo = i;
        }
    }
}

// @func 0x003c8ab0
void sub_03c8ab0()
{
    for (auto& item : g_15c3430) {
        item.frame = 0;
        item.session = 0;
    }
    g_15c3420 = 0;
    at<I32>(vote(),0x1c) = 0;
    g_15c34f8.count = 0;
}
