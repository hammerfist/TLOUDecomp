// TU393, 0x37aca0-0x37cd80 inclusive, 35 functions. No source path
// string survives. NET_SM_PARTY_ERROR and g_151c030 identify party sessions.
#include "unk/tu_0393.h"
using namespace Unk_Party;

// @func 0x0037aca0
void sub_037aca0(Unk_NetSession* s)
{
    at<void**>(s,0)=vt_14ea2c0+2;
    U8* mutex=(U8*)s+0x6b0;
    RECON_ASSERT(((U64)mutex&15)==0,"IsPointerAligned(this, kAlign16)",
                 "../../shared/src\\corelib/system/platform/mutex.h","Mutex",0x47);
    memset(mutex,0,32);
    at<void**>(s,0)=vt_14afe28+2;
    at<I32>(s,0x1b78)=0;
    at<void*>(s,8)=nullptr;
    at<U8>(s,0x1b2d)=0;
    at<U64>(s,0x1b70)=0;
}

// @func 0x0037ad40
I32 sub_037ad40(Unk_NetSession* s)
{
    s->sub_099f160();
    leave(s)=0;
    state(s)=0;
    pending(s)=0;
    at<U8>(s,0x1b00)=0;
    at<float>(s,0x1b28)=0;
    at<U8>(s,0x1b2c)=0;
    return 0;
}

// @func 0x0037ad90
I32 sub_037ad90(void* p)
{
    auto s=(Session*)p;
    s->sub_099f2c0();
    s->sub_099f420();
    return 0;
}

// @func 0x0037adb0
I32 sub_037adb0(Unk_NetSession* s,U64 id,const U8* data)
{
    g_1598280=1;
    at<U8>(s,0xb8)=0;
    pending(s)=id;
    at<U8>(s,0x1b2c)=0;
    if (data) memcpy((U8*)s+0x678,data,48);
    return 0;
}

// @func 0x0037adf0
int sub_037adf0(Unk_NetSession* s)
{
    g_1598280=1;
    if (s->field_18) leave(s)=1;
    return 0;
}

// @func 0x0037ae10
I32 sub_037ae10(void* p)
{
    auto s=(Session*)p;
    I32 previous=state(s);
    trace();
    if (!previous) state(s)=1;
    at<U8>(s,0x1b2c)=0;
    return 0;
}

// Q14: each source uses a fixed start and stride while copying 20-byte invites.
template<int Start, int Stride>
static inline void scheduleInvites(const U8* source)
{
    if (!at<U8>(&g_151c030,0xc8) || !g_151c030.field_18) sub_037ae10(&g_151c030);
    // Q14: the broadcast has four distinct invalid arguments. Only the
    // type and payload are initialized in each box.
    Unk_BoxedValue a, b, c, d;
    a.m_type = 0;
    a.m_value = 0;
    b.m_type = 0;
    b.m_value = 0;
    c.m_type = 0;
    c.m_value = 0;
    d.m_type = 0;
    d.m_value = 0;
    sub_0777390(&g_1642b90, 0xe94b3de2, &a, &b, &c, &d);
    Unk_AllocContext context={0x14};
    U8* p=(U8*)sub_0c81270(0x358,&context,16);
    // Q14: snapshot the source count before initializing the handler.
    const U32 count = at<U32>(source, 4);
    at<void**>(p,0)=vt_14afeb8+2;
    for (int i=0;i<16;i++) memset(p+0x150+32*i,0,25);
    at<U32>(p,0x350)=0;
    at<U32>(p,8)=count;
    for (U32 i = 0; i < count; ++i)
        memcpy(p + 12 + 20ull * i, source + Start + U64(Stride) * i, 20);
    AddUpdateHandler(g_1598288,(Unk_NetUpdateHandler*)p);
}

// @func 0x0037b710
void sub_037b710() { scheduleInvites<8, 20>((U8*)&g_16f7634); }

// @func 0x0037b960
void sub_037b960() { scheduleInvites<16, 32>((U8*)&g_16f76d0); }

static U32 memberKey(Member* m,char* text)
{
    Unk_NpId np;
    sub_09a2040(&np,&m->field_00);
    strncpy(text,np.data,17);
    return StringToStringId(text,true);
}

static void notifyMember(Member* m,U32 msg)
{
    char onlineId[17];
    U32 key=memberKey(m,onlineId);
    char text[128];
    if (msg==0x709b5b0f) strncpy(text,sub_0be50f0(&g_1a89460,msg),128);
    else {
        auto person=g_16e45e0.sub_098c1b0(key);
        const char* name=person ? person->m_name : onlineId;
        sub_0be51e0(&g_1a89460,text,128,msg,name,nullptr,nullptr);
    }
    sub_03a4460(text,(U64(*)(I32))sub_03b2ae0,key);
}

// @func 0x0037bbb0
void sub_037bbb0(Unk_NetSession* s,Unk_NetSessionMember* m)
{
    at<I32>(s,0x1b78)=at<I32>(g_156a480,0x130);
    trace();
    auto conn=g_1524840->vf_48(m->field_f0);
    vslot<void(*)(void*,I32)>(g_1524840,0x28)(g_1524840,m->field_f0);
    if (conn) conn->vf_60()->sub_09a3b90(false);
    if (sub_09a0b70(s)) {
        if (!at<U8>(g_1524a70.field_00,0x2e3d) && sub_09a0b70(&g_151dc30) &&
            sub_03afd20()==31 && at<I32>(g_15dee08,0x4a8)!=1)
            LateJoin_Start_Host(m->field_f0);
        if (s->field_1a9c) s->sub_09a09b0(m->field_e8,false);
    }
    if (notifyEnabled() && m->field_e8!=s->field_1a94) {
        notifyMember(m,0x1ae5e21d);
        sub_030f3a0(16);
    }
}

// @func 0x0037bd90
void sub_037bd90(Unk_NetSession* s,Unk_NetSessionMember* m)
{
    trace();
    if (m->field_e8==s->field_1a94) return;
    strncpy((char*)s+0x1b2d,m->sub_09a1fd0(0,nullptr),64);
    sub_09a2760(&at<uint64_t>(s,0x1b70));
    if (notifyEnabled()) {
        notifyMember(m,0x8eec7f76);
        sub_030f3a0(17);
    }
    if (!pending(s) && s->field_1a98==s->field_1a94 && state(s)==7 && (I32)s->sub_09a0910()<=2)
        leave(s)=1;
}

// @func 0x0037bf10
void sub_037bf10(Unk_NetSession* s)
{
    if (notifyEnabled() && (I32)s->sub_09a0c60()>=2) {
        auto host=s->sub_099ff80();
        if (host) {
            if (host->field_e8!=s->field_1a94) notifyMember(host,0x8747df9d);
            else if ((I32)s->sub_09a0910()>=2) notifyMember(host,0x709b5b0f);
        }
    }
    s->Unk_NetSession::vf_68();
}

// @func 0x0037c0b0
void sub_037c0b0(Unk_NetSession* s) { sub_037adf0(s); }

// Retail callback with an empty body.
// @func 0x0037c0d0
void sub_037c0d0(void*) {}

// @func 0x0037c0e0
void sub_037c0e0(Unk_NetSession* s) { s->Unk_NetSession::vf_28(); }

// @func 0x0037c0f0
void sub_037c0f0(void*) { g_1598280=1; }

// @func 0x0037c100
void sub_037c100(Unk_NetSession* s) { s->Unk_NetSession::vf_38(); }

// @func 0x0037c110
void sub_037c110(Unk_NetSession* s)
{
    s->sub_099f960();
    at<U8>(s,0x1b2d)=0;
}

// @func 0x0037c130
void sub_037c130(U32 message,const void* data,U32 size)
{
    Members list;
    list.m_count=0;
    g_151c030.sub_09a0cf0(&list,false);
    for (U32 i=0;i<list.m_count;i++)
        sub_03d8760(list.m_members[i]->field_f0,message,data,size);
}

struct PeerList {
    U32 count;
    Unk_NpId names[12];
};

static void collect(PeerList& out,const Members& list,bool filter=false,I32 index=0)
{
    out.count=0;
    for (U32 i=0;i<list.m_count;i++) {
        Member* m=list.m_members[i];
        if (!filter || index==m->field_f0) out.names[out.count++]=m->field_00;
    }
}

// @func 0x0037c1c0
I32 sub_037c1c0(U64 id,I32 index)
{
    struct { U64 id; PeerList peers; } payload;
    payload.id=id;
    payload.peers.count=0;
    Members list;
    list.m_count=0;
    if (g_151c030.sub_09a0cf0(&list,false)>=0) {
        for (U32 i=0;i<list.m_count;i++) {
            payload.peers.names[i]=list.m_members[i]->field_00;
            payload.peers.count=i+1;
        }
    }
    sub_03d8760(index,0x100,&payload,0x1c0);   // sent with an empty list too [V 0x37c247]
    return 0;
}

struct HostData {
    Unk_NpId peer;
    U64 id;
};

// @func 0x0037c270
void sub_037c270(U32 message,const void* member,U64 id,bool reserve)
{
    Members list;
    list.m_count=0;
    if (g_151c030.sub_09a0cf0(&list,false)<0) return;
    if (reserve) {
        PeerList peers;
        collect(peers,list);
        sub_038c990(&g_15c2b44,peers.count,peers.names[0].data);
    }
    if (member) {
        HostData data;
        data.peer=*(const Unk_NpId*)member;
        data.id=id;
        sub_037c130(message,&data,0x30);
    }
}

// @func 0x0037c3b0
void sub_037c3b0(U32 index,U32 message,const Unk_NetSessionMember* host,U64 id,U32 reserve)
{
    Members list;
    list.m_count=0;
    if (g_151c030.sub_09a0cf0(&list,false)<0) return;
    if ((U8)reserve) {
        PeerList peers;
        collect(peers,list,true,index);
        sub_038c990(&g_15c2b44,peers.count,peers.names[0].data);
    }
    HostData data;
    data.peer=host->field_00;
    data.id=id;
    sub_03d8760(index,message,&data,0x30);
}

// @func 0x0037c4c0
void sub_037c4c0(U64 id)
{
    Members list;
    list.m_count=0;
    if (g_151c030.sub_09a0cf0(&list,false)>=0) {
        const U64 payload=id;   // a local of its own, stored after the check [V 0x37c503]
        sub_037c130(0x103,&payload,sizeof(payload));
    }
}

// @func 0x0037c570
void sub_037c570(U64 id)
{
    auto host=g_151c030.sub_099ff80();
    if (host) {
        U64 v=id;
        sub_03d8760(host->field_f0,0x103,&v,8);
    }
}

// @func 0x0037c5b0
void sub_037c5b0()
{
    Members list;
    list.m_count=0;
    g_151c030.sub_09a0cf0(&list,false);
    for (U32 i=0;i<list.m_count;i++) {
        // Q14: the member is read from the list again after the call, as in the image.
        const U32 state=g_151c030.sub_09a04a0(list.m_members[i]->field_e8);
        at<U32>(list.m_members[i],0xf4)=state;
    }
}

static void pollResponse(Members& list)
{
    g_151c030.sub_09a0cf0(&list,false);
    U32 index,size=1;
    I32 tag;
    U8 response;
    if (sub_0996470(0x10d,&index,false) || sub_0996500(index,&tag,&response,&size)) return;
    for (U32 i=0;i<list.m_count;i++) {
        auto m=list.m_members[i];
        if (m->field_f0==tag) at<U32>(m,0xf4)=response ? 1 : 255;
    }
}

// @func 0x0037c630
void sub_037c630(bool* rejected,bool* complete)
{
    Members list;
    list.m_count=0;
    pollResponse(list);
    *rejected=false;
    *complete=true;
    if (list.m_count<2) return;
    for (U32 i=0;i<list.m_count;i++) {
        U32 value=at<U32>(list.m_members[i],0xf4);
        if (!value) *complete=false;
        if (value==255) *rejected=true;
    }
}

// @func 0x0037c740
I32 sub_037c740(I32 index,bool* rejected,bool* complete)
{
    Members list;
    list.m_count=0;
    pollResponse(list);
    *rejected=false;
    *complete=false;
    if (list.m_count<2) return 0;
    for (U32 i=0;i<list.m_count;i++) {
        auto m=list.m_members[i];
        if (m->field_f0==index) {
            U32 value=at<U32>(m,0xf4);
            *complete=value!=0;
            *rejected=value==255;
            return i;
        }
    }
    return 0;
}

// @func 0x0037c880
void sub_037c880(U32 value)
{
    auto host=g_151c030.sub_099ff80();
    if (host) {
        struct { U8 m_value; } message={U8(value)};   // 8-aligned slot: a one-member object
        sub_03d8760(host->field_f0,0x10d,&message,1);
    }
}

// The retail vtables include constant and empty callbacks.
// @func 0x0037c8c0
bool sub_037c8c0(void*) { return true; }

// @func 0x0037c8d0
void sub_037c8d0(void*) {}

// @func 0x0037c8e0
void sub_037c8e0(void*) {}

// @func 0x0037c8f0
void sub_037c8f0(void* p) { sub_0c81050(p); }

// @func 0x0037c900
void sub_037c900(void* p)
{
    U32& stage=at<U32>(p,0x350);
    auto request=(Unk_NetSessionMultiInvite*)((U8*)p+8);
    if (!stage) {
        if (!g_151c030.field_c8 || !g_151c030.field_18 || !g_151c030.field_6d0) return;
        for (U32 i=0;i<request->m_count;i++) {
            auto& invite=request->m_invites[i];
            invite.m_pTo=(const char*)p+12+20*i;
            invite.m_pMessage=sub_0be4d80(&g_1a89460,0xa2edfa47);
            invite.m_pSession=&g_151c030;
            invite.m_done=false;
        }
        g_151c030.sub_099f830(request);
        stage=1;
    } else if (stage==1) {
        U32 done=0;
        for (U32 i=0;i<request->m_count;i++) done+=request->m_invites[i].m_done;
        if (done==request->m_count) {
            sub_0309890(g_158d680,0x4f1f4c21,0xc6467f2d,0,0,0,0);
            broadcast(0xe00fbef);
            stage=2;
        }
    }
}

// @func 0x0037cd70
bool sub_037cd70(void* p) { return at<I32>(p,0x350)==2; }

// @func 0x0037cd80
void sub_037cd80(void*,U32) {}

static bool readPeer(U32 msg,Unk_NpMessagePeer& peer,void* data,U32 size)
{
    U32 index;
    return !sub_0996470(msg,&index,false) && !sub_0996650(index,&peer,data,&size);
}

static void reply(Session* s,const void* peer,U8 tag,bool accepted)
{
    U8 payload[64];
    at<U64>(payload,0)=accepted?s->field_18:0;
    payload[8]=tag;
    if (accepted) memcpy(payload+9,(U8*)s+0x678,48);
    sub_0996940(peer,0x10c,payload,64);
}

static void resetSelection()
{
    at<U32>(sub_03a6f50(g_15c1f80),0x300)=0;
    sub_03e71a0();
}

static void setVersion(Session* s)
{
    at<U32>(s,0x6d8)=GetVersion(g_15dee08,0,0);
    at<U64>(s,0x6e0)=s->field_c8?s->field_18:0;
}

static bool lostHost(Session* s,Member* host)
{
    if (sub_09a0b70(s)) return false;
    bool check=!s->sub_09a0b90();
    if (!host) return check;
    bool lost=false;
    if (check) {
        auto conn=g_1524840->vf_48(host->field_f0);
        lost=!conn || conn->vf_38();
    }
    auto conn=g_1524840->vf_48(host->field_f0);
    U64 elapsed=__builtin_ia32_rdtsc()-g_1b76778;
    float now=(float)(elapsed/g_153d958)+(float)(elapsed%g_153d958)/(float)g_153d958;
    if (conn) at<float>(s,0x1b28)=now;
    else if (g_1524840->vf_80(&host->field_00) || now-at<float>(s,0x1b28)>5.0f) lost=true;
    return lost;
}

// @func 0x0037ae60
I32 sub_037ae60(Unk_NetSession* s)
{
    if (g_16f7630) {
        sub_037b710();
        g_16f7630=false;
    }
    if (g_16f76c8) {
        sub_037b960();
        g_16f76c8=false;
    }
    Unk_NpMessagePeer peer;
    U8 data[56];
    if (readPeer(0x116,peer,data,56)) sub_037adb0(s,at<U64>(data,0),data+8);
    switch (state(s)) {
    case 0:
        if (readPeer(0x10b,peer,data,16)) {
            bool accept=true;
            if (s->field_1a9c)
                accept=sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40)) &&
                       sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40))[0x5d];
            if (accept) {
                at<U8>(s,0x1b00)=1;
                memcpy((U8*)s+0x1b01,&peer,36);
                trace();
                state(s)=1;
            } else reply(s,&peer,data[8],false);
        }
        if (pending(s)) {
            trace();
            state(s)=1;
        }
        break;
    case 1:
        if (sub_0418720(g_15dee08)) return -1;
        if (pending(s)) {
            trace();
            auto join=vslot<I32(*)(void*,Session*,U64)>(g_16f12d8,0x40);
            I32 result=join(g_16f12d8,s,pending(s));
            pending(s)=0;
            if (result>=0) s->sub_099f660();
            trace();
            state(s)=result<0 ? 9 : 6;
        } else {
            s->sub_09a0ba0(GetVersion(g_15dee08,2,0));
            auto create=vslot<void(*)(void*,Session*,int,int,int,int,int,int)>(g_16f12d8,0x30);
            create(g_16f12d8,s,8,1,-1,0,0,0);
            trace();
            state(s)=2;
            resetSelection();
        }
        break;
    case 2: {
        I32 status=s->sub_09a0bb0();
        if (status==1) break;
        if (status==3) {
            setVersion(s);
            memcpy((U8*)s+0x6e8,g_15dee08+0x38,36);
            s->sub_099fa20();
            state(s)=3;
        } else state(s)=9;
        trace();
        break;
    }
    case 3:
        s->sub_09a0bb0();
        if (!s->field_6d0) break;
        if (at<U8>(s,0x1b00)) {
            reply(s,(U8*)s+0x1b01,0,true);
            at<U8>(s,0x1b00)=0;
        }
        state(s)=7;
        trace();
        break;
    case 6: {
        I32 result=s->sub_09a0c20();
        if (result==3 && at<U8>(s,0x6d2)) {
            state(s)=7;
            trace();
            resetSelection();
            setVersion(s);
            if (s->sub_09a0120()) memcpy((U8*)s+0x6e8,s->sub_09a0120(),36);
        } else if (result==2) {
            s->sub_099f960();
            state(s)=1;
            trace();
        }
        break;
    }
    case 7:
        if (readPeer(0x10b,peer,data,16)) reply(s,&peer,data[8],true);
        if (lostHost(s,s->sub_099ff80()) || pending(s) || leave(s)) {
            s->sub_099f420();
            state(s)=8;
            leave(s)=0;
            trace();
        }
        break;
    case 8:
        if (s->sub_09a10d0()!=1) {
            state(s)=g_15dee08[0x30];
            trace();
        }
        break;
    case 9:
        sub_0c84610(2);
        sub_0c84640("NET_SM_PARTY_ERROR\n");
        break;
    }
    g_1598280=0;
    at<U32>(g_1524a70.field_10,0x104)=s->sub_09a0c60();
    return 0;
}
