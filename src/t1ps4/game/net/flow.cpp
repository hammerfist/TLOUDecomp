// t1ps4/src/game/net/flow.cpp, TU 409. Offsets and slot signatures inferred
// from the retail callers. Empty callbacks correspond to standalone RET bodies.
#include "unk/net-flow.h"
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static U8 g_15c23ec;
static float g_15c2480;
// File-local as well: only this TU touches them, always addressed directly (mov [rip+g]).
static U8 g_15c2449,g_15c2460;
static U32 g_15c245c,g_15c2458;
static U32 g_15c23d0,g_15c23d4,g_15c23dc;
static I32 g_15c23d8,g_15c2408;
static U8 g_15c23e0,g_15c23e1,g_15c23f4,g_15c23f5,g_15c23f6,g_15c2418,g_15c2448,g_15c2484;
static float g_15c23e4,g_15c23e8,g_15c23f0;

using namespace Unk_Flow;

namespace Unk_Flow {
inline void startDialogThread(const char* name,void*(*worker)(void*))
{
    ThreadDesc desc = {0x10000,0x2bb,-1,0,{}};
    __builtin_strcpy(desc.name,name);
    g_15c2449 = 1;
    auto thread = CreateThread(&desc,worker,nullptr);
    sub_0c82720(&thread);
}
}

// @func 0x003afca0
void sub_03afca0()
{
    g_15c2b30 = 0;
    g_15c2b34 = 0;
}

// @func 0x003afcc0
void sub_03afcc0(I32 state,const char*)
{
    g_15c2b3c = state;
    g_15c2b40 = frame();
}

// @func 0x003afcf0
bool sub_03afcf0(float seconds)
{
    return (frame()-g_15c2b40)/300.0f>seconds;
}

// @func 0x003afd20
I32 sub_03afd20()
{
    return g_15c2b3c;
}

// @func 0x003afd30
void sub_03afd30()
{
    if ((at<U8>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8) &&
        !sub_006ef60(g_156aed8,5) && !sub_006ef60(g_156aed8,6)) {
        if (!g_15dee08[0x32])
            return;
        if (at<I32>(&g_1a892c0,0x28)!=-1 && !sub_03fb080(g_15d5d40) && !sub_03170c0(g_158d680)) {
            I32 first = at<I32>(sub_03a6f50(g_15c1f80),0x1ea8);
            auto* data = sub_03a6f50(g_15c1f80);
            if (first<=0 && at<I32>(data,0x1ea4)>0) {
                sub_037adf0(&g_151c030);
                sub_03c2af0(1);
                sub_0309890(g_158d680,0x960bbba9,0xc6467f2d,0xa066a259,0,0,0);
            }
        }
    }
    if (!g_15dee08[0x32] || !sub_09a0b70(&g_151dc30) || !slot<bool>(g_1524870,0x38))
        return;
    Unk_NetSessionMemberList list;
    list.m_count = 0;
    g_151dc30.sub_09a0cf0(&list,false);
    auto* me = g_151dc30.sub_09a02c0();
    if (!me)
        return;
    auto* member = list.m_members[++g_15c23dc%list.m_count];
    if (member!=me) {
        I32 status = slot<I32>(g_1524840,0x30,member->field_f0);
        auto* conn = slot<void*>(g_1524840,0x48,member->field_f0);
        bool kick = conn && slot<bool>(conn,0x40);
        if (!kick) {
            if (status==2) {
                g_15c23d8 = 0;
                return;
            }
            if (status==-1) {
                slot<void>(g_1524870,0x30,0);
                kick = !conn && slot<bool>(g_1524870,0x38);
            }
        }
        if (kick) {
            pulse();
            g_151dc30.sub_09a09b0(at<U32>(member,0xe8),false);
            ++g_15c23d8;
        }
    }
    if (g_15c23d8>=101) {
        g_15c23d8 = 0;
        sub_0418730(g_15dee08,true);
    }
}

// @func 0x003affd0
void sub_03affd0()
{
    g_15c23e0 = 1;
    pulse();
}

// @func 0x003b0000
void sub_03b0000()
{
    g_15c23e0 = 0;
    g_151dc1c = -1;
}

// @func 0x003b0020
void sub_03b0020(bool value,I32,I32)
{
    if (g_151dc1c==-1)
        return;
    for (U32 i=0; i<8; ++i) {
        auto* p = sub_03ec900(g_15d5d40,i);
        if (at<I32>(p,0x1e0)==g_151dc1c) {
            at<U8>(p,0x50f) = value;
            pulse();
            at<U8>(p,0x50e) = 1;
        }
    }
    g_151dc1c = -1;
}

// @func 0x003b0290
void sub_03b0290(Unk_BitStream* stream)
{
    g_15c2e38 = stream;
}

// @func 0x003b02a0
void sub_03b02a0(Unk_NetEvent* event,float time)
{
    if (g_15c2e38) {
        I32 now = at<I32>(g_15c2aa0,0x10);
        if (g_15c2e38->sub_0bfe260()>g_15c2e38->m_maxBits*8-0x2000)
            return;
        g_15c2e38->sub_0bfedb0(now+I32(time*300));
        g_15c2e38->sub_0bfe770(event->m_type);
        event->vf_18(g_15c2e38);
    } else if (g_15c2df0 && I32(g_15c2e00.sub_0bfe260())<=0x1fc00) {
        g_15c2e00.sub_0bfedb0(at<I32>(g_15c2aa0,0x10)+I32(time*300));
        g_15c2e00.sub_0bfe770(event->m_type);
        event->vf_18(&g_15c2e00);
    }
}

// @func 0x003b03a0
void sub_03b03a0(void* session)
{
    sub_09a1f00(session);
    g_15c2e40 = 0;
    at<U16>(session,0x1af4) = 0;
}

// @func 0x003b03d0
void sub_03b03d0(void* session)
{
    sub_09a1f10(session);
    g_15c2e40 = 0;
    at<U16>(session,0x1af4) = 0;
}

// @func 0x003b0400
void sub_03b0400(Unk_NetSession* session,Unk_NetSessionMember* member)
{
    pulse();
    I32& active = at<I32>(session,0x1af0);
    if (active==member->field_f0) {
        pulse();
        slot<void>(g_1524840,0x38,active);
        active = 0;
    }
    auto* conn = slot<void*>(g_1524840,0x48,member->field_f0);
    if (!conn)
        return;
    if (at<I32>(member,0xec)!=3 || at<I32>(g_15dee08,0xf0)!=3 ||
        session->sub_09a04a0(at<U32>(member,0xe8)))
        slot<void>(g_1524840,0x28,member->field_f0);
    slot<Unk_NetEventConnection*>(conn,0x58)->sub_09995b0(sub_03b02a0,nullptr);
    if (sub_09a0b70(session) && g_15c2b3c==31)
        sub_038ba70(member);
}

// @func 0x003b0530
void sub_03b0530(Unk_NetSession* session,Unk_NetSessionMember* member)
{
    pulse();
    if (sub_09a0b70(session))
        sub_038cf20(&g_15c2b44,1,(const char*)member);
    sub_0438e00(at<U32>(member,0xe8));
}

// @func 0x003b0590
void sub_03b0590()
{
    g_15c2e40 = 1;
}

// @func 0x003b05a0
void sub_03b05a0(void* session)
{
    sub_09a1f20(session);
    at<U8>(session,0x1af5) = 1;
}

// @func 0x003b05c0
void sub_03b05c0(Unk_NetSession* session)
{
    if (session->sub_099ff80()) {
        pulse();
        if (sub_038b710()) {
            g_151dc30.sub_099f420();
            sub_038b780();
            return;
        }
    }
    bool notify = true;
    if (g_151f734[0xaa]) {
        bool flag = sub_03fdd90(g_15d5d40);
        notify = at<U32>(g_15d5d40,0x57a8)==3 && !flag;
    }
    if (notify) {
        auto handle = g_164a9c8;
        I32 stamp;
        sub_03edb40(&stamp,g_15d5d40);
        Unk_BoxedValue result,a={1,0,2},b={U32(stamp),0,2},c={},d={};
        sub_0a71ca0(&result,nullptr,0,0x15f1cf05,handle.m_pRec,handle.m_id,&a,&b,&c,&d);
    }
    sub_038b780();
    sub_03f2e20(g_15d5d40);
}

// @func 0x003b0700
void sub_03b0700() {}

// @func 0x003b0710
void sub_03b0710() {}

// @func 0x003b0720
void* sub_03b0720(void*)
{
    InitializeThreadAllocStack();
    U8 info[0x88];
    if (slot<I32>(g_1524870,0x60,info)>=0) {
        if (at<U32>(g_15dee08,0x4a0)<=7)
            __builtin_memcpy(g_15c24d0,"t1ps4.final.dev",16);
        else
            __builtin_memcpy(g_15c24d0,"t1ps4.final.prod",17);
        __builtin_strcpy(at<char*>(g_1512a58,0)+0x218,(const char*)g_15c24d0);
    }
    if (sub_0995a80(&g_1520b80,sub_0418800(g_15dee08)))
        sub_0995990(&g_1520b80);
    g_15c23e1 = 0;
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x003b07f0
void sub_03b07f0(const I32* state)
{
    if (!*state) {
        ThreadDesc desc = {0x20000,0x2bb,-1,0,"Refresh Upgrade Catalog"};
        g_15c23e1 = 1;
        CreateThread(&desc,sub_03b0720,nullptr);
    } else if (*state==6 && !(g_15c23e1&1)) {
        sub_03095f0(g_158d680);
    }
}

// @func 0x003b0880
void sub_03b0880() {}

// @func 0x003b0f20
I32 sub_03b0f20(const void* a,const void* b)
{
    I32 x = ((const ClockSample*)a)->delay, y = ((const ClockSample*)b)->delay;
    return x==y ? 0 : (x>y ? 1 : -1);
}

// @func 0x003b31e0
void* sub_03b31e0(void*)
{
    InitializeThreadAllocStack();
    sub_03bbcc0(g_15c3398,0);
    sub_006ee60(g_156aed8,0);
    g_15c23ec = 0;
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x003b33c0
bool sub_03b33c0(char* dest,const char* src)
{
    if (__builtin_strlen(dest)+__builtin_strlen(src)>510)
        return false;
    __builtin_strcat(dest,src);
    return true;
}

// @func 0x003b36e0
void sub_03b36e0()
{
    const char* text;
    U32 index = g_15c319c;
    sub_0397500(g_159b218,index%sub_039b1c0(g_159b218),&text);
    ++g_15c319c;
}

// @func 0x003b42a0
bool sub_03b42a0()
{
    // Q14: Keep the two state checks inside the flag test.
    if (at<U8>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8) {
        if (sub_006ef60(g_156aed8,5) || sub_006ef60(g_156aed8,6))
            return false;
        return true;
    }
    return false;
}

// @func 0x003b42f0
bool sub_03b42f0()
{
    return !g_15dee08[0x32] || (at<U32>(g_15d5d40,0x57a8) &&
           at<U32>(g_15dee08,0x4a8)==2) || g_151f734[0x74];
}

// @func 0x003b4380
void sub_03b4380(void* p)
{
    U8 data[16];
    __builtin_memcpy(data,(U8*)p+8,8);
    data[8] = 0;
    sub_0996940((U8*)p+0x10,0x10b,data,16);
    sub_030f5f0(g_158d680,0xe4e03363,sub_03b43d0,nullptr);
}

// @func 0x003b43d0
void sub_03b43d0(const I32* state)
{
    if (*state==0)
        sub_03be920();
    else if (*state==6)
        sub_03be9e0();
}

// @func 0x003b43f0
void sub_03b43f0() {}

// @func 0x003b4400
void sub_03b4400()
{
    sub_03c0e60();
}

// @func 0x003b4410
void sub_03b4410()
{
    sub_030fcc0(g_158d680,false);
}

// @func 0x003b53a0
void sub_03b53a0()
{
    pulse();
    sub_03a6a30();
    sub_030e8b0(g_158d680,0x4608c1ad,0,0);
}

// @func 0x003b53f0
void sub_03b53f0()
{
    sub_03b4b70();
    sub_030e8b0(g_158d680,0x37656388,1,0);
}

// @func 0x003b5420
void sub_03b5420()
{
    if (g_15dee08[0x30])
        sub_03b53a0();
    else
        sub_03b4490();
}

// @func 0x003b5480
void sub_03b5480()
{
    sub_0409e30();
    sub_03170e0(g_158d680,0x587a7162);
}

// @func 0x003b57b0
void sub_03b57b0(void* p)
{
    U64 state = at<U64>(p,0);
    if (U32(state)==3) {
        bool done = true;
        sub_03bdd60(state>>32,&done);
        at<bool>(p,0x10) = !done;
    } else if (U32(state)==6) {
        sub_03be490();
    }
}

// @func 0x003b5960
void sub_03b5960()
{
    if ((frame()-at<I32>(&g_151c030,0x1b78))/300.0f>5)
        sub_030e8b0(g_158d680,0xc89b86fc,0,0);
}

// @func 0x003b59b0
void* sub_03b59b0()
{
    return sub_0832b60(sub_0834f10(g_164a780),0x9f2aeafb,0xf9f6ea5d);
}

// @func 0x003b59e0
void sub_03b59e0() {}

// @func 0x003b59f0
void sub_03b59f0(const I32* state)
{
    if (*state==6)
        sub_03c0f40();
}

// @func 0x003b5a00
void sub_03b5a00()
{
    sub_03bf210();
}

// @func 0x003b5a10
void sub_03b5a10()
{
    g_158d680[0x2895] = 1;
    sub_03b5b90();
}

// @func 0x003b5b30
void sub_03b5b30()
{
    if (!sub_0310600(g_158d680,0xe35f0f1a))
        sub_0317350(g_158d680,0x53cbb5f2);
    g_15c245c = 4;
    at<I32>(g_15dee08,0x4a8) = 1;
    g_15c3822 = 1;
    sub_03b6540(0);
}

// @func 0x003b5b90
void sub_03b5b90()
{
    if (sub_09a0b70(&g_151c030)) {
        sub_037c130(0x115,nullptr,0);
        g_151c030.sub_09a10f0(false);
    }
    sub_030fcc0(g_158d680,false);
}

// @func 0x003b5bd0
void sub_03b5bd0() {}

// @func 0x003b5be0
void sub_03b5be0(const I32* state)
{
    U32 index;
    if (*state==6 && !sub_0996470(0x115,&index,true))
        sub_030fcc0(g_158d680,false);
}

// @func 0x003b5c20
void sub_03b5c20()
{
    sub_03be5f0();
}

// @func 0x003b5c30
void sub_03b5c30(const I32* state)
{
    switch (*state) {
    case 2: case 3: case 4:
        sub_0c0e200(g_1a926a8);
        break;
    case 6:
        if (g_1a92110.sub_0c0a7b0()) {
            sub_0c0e200(g_1a926a8);
            sub_030fcc0(g_158d680,false);
        }
        break;
    }
}

// @func 0x003b5c80
void sub_03b5c80(const I32* state)
{
    if (*state==6 && (sub_0418720(g_15dee08) || g_1a92110.sub_0c0a7b0()))
        sub_030fcc0(g_158d680,false);
}

// @func 0x003b6e40
void sub_03b6e40(const I32* state)
{
    if (U32(*state)-2<=2)
        sub_037fde0(g_1598730);
}

// @func 0x003b70b0
void sub_03b70b0()
{
    if (at<I32>(g_15dee08,0x4a8))
        sub_030e8b0(g_158d680,0xb99a3235,0,0);
}

// @func 0x003b71a0
void sub_03b71a0(const I32* state)
{
    if (*state==6 && !(g_15c2449&1))
        sub_030fcc0(g_158d680,false);
}

// @func 0x003b7320
void* sub_03b7320(void*)
{
    InitializeThreadAllocStack();
    sub_0c0e250(g_1a926a8,g_15c31a0);
    sub_0c7dc10();
    g_15c2449 = 0;
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x003b7360
void sub_03b7360()
{
    if (at<U8>(&g_151c030,0xc8) && at<void*>(&g_151c030,0x18))
        at<U8>(&g_151c030,0x6d0) = 1;
    else
        sub_037ae10(&g_151c030);
    sub_030f5f0(g_158d680,0x3ef26e6,sub_03b71c0,nullptr);
}

// @func 0x003b7450
void* sub_03b7450(void*)
{
    InitializeThreadAllocStack();
    sub_0c0eb10(g_1a926a8);
    sub_0c7dc10();
    g_15c2449 = 0;
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x003b7510
void* sub_03b7510(void*)
{
    InitializeThreadAllocStack();
    sub_0c0e3f0(g_1a926a8,g_15c31a0);
    sub_0c7dc10();
    g_15c2449 = 0;
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x003b7550
void sub_03b7550()
{
    sub_03be780();
}

// @func 0x003b7560
void sub_03b7560()
{
    if (sub_0418450(g_15dee08)) {
        ++at<U32>(sub_03a6f50(g_15c1f80),0x35c);
        sub_03a5e30(g_15c1f80);
    }
    g_151dc18 = 1;
    g_15c2b39 = 1;
}

// @func 0x003b75b0
void sub_03b75b0()
{
    sub_03b7560();
}

// @func 0x003b7600
void sub_03b7600() {}

// @func 0x003b7610
void sub_03b7610() {}

// @func 0x003b7b40
void sub_03b7b40() {}

// @func 0x003b7b50
void sub_03b7b50() {}

// @func 0x003b7c00
I32 sub_03b7c00()
{
    pulse();
    return 0;
}

// @func 0x003b7c30
void sub_03b7c30()
{
    auto* member = g_151c030.sub_099fbe0(g_15c3218);
    if (member)
        g_151c030.sub_09a09b0(at<U32>(member,0xe8),true);
}

// @func 0x003b7d50
I32 sub_03b7d50()
{
    return 0;
}

// @func 0x003b80b0
void sub_03b80b0()
{
    if (g_151f734[0xd7]) {
        at<U32>(sub_03a6f50(g_15c1f80),0x1bbc) = 0;
        at<U32>(sub_03a6f50(g_15c1f80),0xa38) = 0;
    }
    g_15c2458 = 0;
    sub_03b7f30(0);
}

// @func 0x003b8f20
void sub_03b8f20()
{
    g_15c2480 = 0;
}

// @func 0x003b9300
void sub_03b9300() {}

// @func 0x003b9310
void sub_03b9310() {}

// @func 0x003b9320
void sub_03b9320() {}

// @func 0x003b9330
void sub_03b9330() {}

// @func 0x003b9340
void sub_03b9340() {}

// @func 0x003b9350
void sub_03b9350() {}

// @func 0x003b9360
void sub_03b9360()
{
    g_15d1a18 = 1;
    sub_030e8b0(g_158d680,0xcbe59a09,0,0);
}

// @func 0x003b9380
void sub_03b9380()
{
    sub_037fb70(g_1598730);
}

// @func 0x003b9390
void sub_03b9390(const I32* state)
{
    if (!*state)
        sub_0399b70(g_159b218);
}

// @func 0x003b9600
void sub_03b9600(const I32* state)
{
    g_15c2460 = 0;
    if (*state==1)
        at<U32>(&g_1520b80,0x300c) = 1;
    if (*state==1 || *state==3 || *state==6)
        sub_03b93b0(state);
}

// @func 0x003b9640
void sub_03b9640() {}

// @func 0x003b9ee0
bool sub_03b9ee0()
{
    return at<I32>(sub_03a6f50(g_15c1f80),0x1df8)!=0;
}

// @func 0x003ba340
void sub_03ba340() {}

// @func 0x003bba60
I32 sub_03bba60()
{
    return 0;
}

// @func 0x003bba70
void sub_03bba70() {}

// @func 0x003bba80
void sub_03bba80() {}

// @func 0x003b2ae0
void* sub_03b2ae0(I32 id)
{
    if (auto* p = sub_0c0d2f0(&g_1a92210,id)) {
        bool pending = false;
        return GetFriendIconTexture(p,&pending);
    }
    return sub_0409f00(sub_0af6920(sub_0af54e0(0xff48ddb5,0)));
}

// @func 0x003b2b40
void sub_03b2b40()
{
    if (!g_151f734[0x9e])
        return;
    sub_0c84610(2);
    sub_0c84640("Net Clock = %f\n",at<I32>(g_15c2aa0,0x10)/300.0f);
    // Window context: 0x58 bytes (its constructor 0xac4b90 writes up to +0x50), 8-aligned.
    U64 temp[11];
    sub_0ac4b90(temp,0,0);
    sub_09aa170(g_15c2618,temp);
    sub_0ac4d90(temp);
}

// @func 0x003b4330
bool sub_03b4330(void* p)
{
    if (at<U32>(p,0)!=GetVersion(g_15dee08,0,0))
        return false;
    U64 session = at<U8>(&g_151c030,0xc8) ? at<U64>(&g_151c030,0x18) : 0;
    return at<U64>(p,8)!=session;
}

// @func 0x003b4420
void sub_03b4420(const I32* state)
{
    if (*state!=6)
        return;
    bool a = sub_0809cf0(g_16477d0);
    bool b = sub_080ad00(g_16477d0);
    if (!a && !b) {
        sub_03095f0(g_158d680);
        if (!g_1a92110.sub_0c0a7b0())
            sub_0309a00(g_158d680,0xed9d8ae1,0);
    }
}

// @func 0x003b54a0
void sub_03b54a0(const I32* state)
{
    if (!*state)
        g_15c23f4 = sub_0c0ea00(g_1a926a8);
    else if (*state==3)
        sub_0c0eae0(g_1a926a8,true);
    else if (*state==6) {
        if (sub_0c0eae0(g_1a926a8,false))
            g_15c23f4 = 0;
        if (!g_15c23f4)
            sub_03095f0(g_158d680);
    }
}

// @func 0x003b5510
void sub_03b5510(const I32* state)
{
    if (!*state)
        g_15c23f5 = sub_0c0e8f0(g_1a926a8);
    else if (*state==3)
        sub_0c0e9d0(g_1a926a8,true);
    else if (*state==6) {
        if (sub_0c0e9d0(g_1a926a8,false))
            g_15c23f5 = 0;
        if (g_15c23f5)
            return;
        if (g_15dee08[0x4ad])
            sub_0317b20(g_158d680,0xaf7b6806,sub_03b54a0,nullptr);
        else
            sub_03095f0(g_158d680);
    }
}

// @func 0x003b5a60
void sub_03b5a60()
{
    sub_037c130(0x107,nullptr,0);
    sub_0310550(g_158d680);
    pulse();
    sub_03afcc0(20,nullptr);
    sub_03b5b30();
    g_151c024 = 1;
}

// @func 0x003b5cc0
void sub_03b5cc0(const I32* state)
{
    if (*state==6)
        sub_0370df0(g_15965c0);
    else if (*state==1)
        promptOnce(0x10,0xced201c6);
}

// @func 0x003b5d50
void sub_03b5d50(I32* state)
{
    sub_03c8190(state);
    // Q14: Handle the general transition before the state 5 flag clear.
    if (*state != 5)
        sub_03b5c80(state);
    else
        at<U8>(state,0x11) = 0;
}

// @func 0x003b6490
void sub_03b6490(I32* state)
{
    sub_03c8190(state);
    static I32 timer = 0;
    if (*state==1)
        sub_0a750c0(&timer,2);
    else if (*state==5)
        at<U8>(state,0x11) = 0;
    else if (*state==6 && sub_0a75110(&timer) && !sub_03170c0(g_158d680))
        sub_03b6540(1);
}

// @func 0x003b68b0
void sub_03b68b0(const I32* state)
{
    if (*state==1 && slot<bool>(g_1590218,0))
        promptOnce(0x100,0x53ca0d69);
}

// @func 0x003b6c50
void sub_03b6c50(const I32* state)
{
    if (*state==1)
        promptOnce(8,0xbc526c6b);
}

// @func 0x003b6cc0
void sub_03b6cc0(I32* state)
{
    switch (*state) { // jump table 0x10d0e34
    case 0: sub_03c10f0(); break;
    case 3: sub_03c11e0(); break;
    case 5: at<bool>(state,0x11) = at<I16>(g_156a480,0x910)<0 || !slot<bool>(g_156a488,0x30); break;
    case 6: sub_03c1210(); break;
    }
}

// @func 0x003b6d40
void sub_03b6d40(I32* state)
{
    sub_03c8190(state);
    if (!*state)
        sub_0416c20(g_15debb0,0x57d);
    else if (*state==5)
        at<U8>(state,0x11) = 0;
    else if (*state==6 && sub_0314900(g_158d680,1,0,0)==5)
        sub_03b6540(1);
}

// @func 0x003b6db0
void sub_03b6db0(const I32* state)
{
    if (*state==1)
        promptOnce(0x80,0x5c8981b9);
    else
        sub_03b6e40(state);
}

// @func 0x003b6fe0
void sub_03b6fe0(I32* state)
{
    I32 index = state[1];
    bool busy = sub_0c82090((U8*)&g_1a92210+0xd0);
    if (busy || index<0 || U32(index)>=at<U32>(&g_1a92210,0x10))
        return;
    auto* entry = (void*)(at<uintptr_t>(&g_1a92210,0x18)+40*index);
    if (!entry)
        return;
    __builtin_memcpy(g_15c31d0,entry,36);
    alignas(16) U8 menu[0x50];
    sub_03182f0(menu,0,0);
    auto& count = at<I32>(menu,8);
    U64 options[] = {0x20d51153910fb4f9ULL,0xe18102024040b706ULL};
    for (auto value : options)
        if (count<=7) {
            __builtin_memcpy(menu+12+8*count,&value,8);
            ++count;
        }
    sub_030fa70(g_158d680,menu,1);
}

// @func 0x003b71c0
void sub_03b71c0(const I32* state)
{
    static I32 start = I32(0xc0000000);
    if (*state==0)
        start = frame();
    else if (*state==6) {
        if (at<U8>(&g_151c030,0xc8) && at<void*>(&g_151c030,0x18) && at<U8>(&g_151c030,0x6d0)) {
            startDialogThread("Invite Gui",sub_03b7320);
            sub_030f5f0(g_158d680,0x3ef26e6,sub_03b71a0,nullptr);
        } else if (frame()>start+3000) {
            sub_0418730(g_15dee08,true);
            sub_030fcc0(g_158d680,false);
        }
    }
}

// @func 0x003b73b0
void sub_03b73b0(const I32* state)
{
    if (*state==0)
        startDialogThread("Invite Gui",sub_03b7450);
    else
        sub_03b71a0(state);
}

// @func 0x003b7480
void sub_03b7480(const I32* state)
{
    if (*state==0)
        startDialogThread("View Profile Gui",sub_03b7510);
    else
        sub_03b71a0(state);
}

// @func 0x003b7a40
void sub_03b7a40(const I32* state)
{
    if (*state!=6 || socialBusy())
        return;
    sub_03095f0(g_158d680);
    if (!g_16e45e0.sub_098bcf0())
        sub_0309890(g_158d680,0xf1b3ee6c,0xc6467f2d,0,0,0,0);
}

// @func 0x003b7ab0
void sub_03b7ab0()
{
    at<U32>(sub_03a6f50(g_15c1f80),0x1df8) = 1;
    bool user = g_16e45e0.sub_098bcf0()!=nullptr;
    at<U32>(sub_03a6f50(g_15c1f80),0x1df8) = !user;
    if (user)
        g_16e45e0.sub_098aa10();
    else {
        g_16e45e0.sub_098bc20(0);
        sub_030f5f0(g_158d680,0x7357d572,sub_03b7a40,nullptr);
    }
}

// @func 0x003b7b60
void sub_03b7b60()
{
    void* p = sub_03c8410((Unk_Matchmaking::Group*)g_15c34f8,(const char*)g_15c31f4);
    if (!p || !at<void*>(p,0x10) || at<U8>(p,0x18) || !at<void*>(p,8))
        return;
    if (!slot<Unk_9a3a00*>(at<void*>(p,8),0x60)->sub_09a3bd0())
        sub_0996940(at<void*>(p,0x10),0x11c,nullptr,0);
    toggleMute(at<void*>(p,8));
}

// @func 0x003b7c70
void sub_03b7c70()
{
    auto* member = g_151c030.sub_099fbe0(g_15c3218);
    if (member)
        if (auto* conn = slot<void*>(g_1524840,0x48,member->field_f0))
            toggleMute(conn);
}

// @func 0x003b7ce0
void sub_03b7ce0()
{
    auto* member = g_151c030.sub_099fbe0(g_15c3218);
    if (!member)
        return;
    g_151c030.sub_09a11d0(at<U32>(member,0xe8));
    if (at<I32>(g_15dee08,0x4a8)!=1 && !sub_0310600(g_158d680,0xb99a3235))
        sub_030e8b0(g_158d680,0xb99a3235,0,0);
}

// @func 0x003b8110
void sub_03b8110(const I32* state)
{
    if (*state!=6)
        return;
    at<U32>(sub_03a6f50(g_15c1f80),0x1df8) = 1;
    if (socialBusy())
        return;
    sub_03095f0(g_158d680);
    if (g_16e45e0.sub_098bcf0()) {
        sub_0394d90(g_159b218,1);
        sub_03bbc30((U64*)g_15c3398,10,1);
        if (sub_03c1860())
            sub_03b6540(1);
        else
            sub_03b7f30(1);
    } else {
        sub_0309890(g_158d680,0xf1b3ee6c,0xc6467f2d,0,0,0,0);
        at<U32>(sub_03a6f50(g_15c1f80),0x1df8) = 0;
    }
}

// @func 0x003b8200
void sub_03b8200(const I32* state)
{
    if (*state==2 || *state==3)
        sub_0995920(&g_1520b80);
    else if (*state==1)
        sub_084bb00(g_16786d0);
    else if (*state==6) {
        sub_09958e0(&g_1520b80); // 0x99590f always clears eax
        if (at<U8>(&g_1520b80,0))
            sub_03095f0(g_158d680);
    }
}

// @func 0x003b9650
void sub_03b9650(const I32* state)
{
    if (*state==1)
        promptOnce(4,0x8eaa42e0);
}

// @func 0x003ba2d0
void sub_03ba2d0(const I32* state)
{
    if (!*state)
        g_15c2484 = sub_0c0e5f0(g_1a926a8);
    else if (*state==3)
        sub_0c0e3c0(g_1a926a8,true);
    else if (*state==6) {
        if (sub_0c0e3c0(g_1a926a8,false))
            g_15c2484 = 0;
        if (!g_15c2484)
            sub_03095f0(g_158d680);
    }
}

// @func 0x003bb9f0
bool sub_03bb9f0()
{
    if (g_15dee08[0x31] || (g_15c23ec&1) || sub_0410770() || sub_0416b40(g_15debb0))
        return true;
    g_16e45e0.sub_098aa10();
    return socialBusy();
}

// @func 0x003bba90
void sub_03bba90()
{
    g_15c23d0 = 0;
    g_15c23d4 = 16;
    sub_09a98a0(g_15c2618);
    g_15c2b40 = 0;
    for (int i=0; i<12; ++i) {
        at<I32>(&g_15c2b44,0x28+56*i) = -1;
        at<I32>(&g_15c2b44,0x2c+56*i) = 0;
    }
    g_15c2a98 = 0;
    g_15c2e00 = Unk_BitStream();
    g_15c2e20 = Unk_BitStream();
    const U32 ids[] = {0xc0cd1b00,0x49f5e231,0xb9602dbb,0x966fa9ae,0xcd3394e9,0x99e71e1b,0x780b62e0};
    const U32 other[] = {0x4240ef2e,0x4ec2d815,0xd01ed387,0};
    __builtin_memcpy(g_15c3180,ids,sizeof(ids));
    __builtin_memcpy(g_15c2490,other,sizeof(other));
}

// @func 0x003b3220
void sub_03b3220()
{
    if (g_15c3370) {
        if (!sub_0418010(g_15debb0))
            return;
        if (g_15c3380[0] && sub_0418030(g_15debb0))
            at<U16>(g_15c3380,0) = '*';
        U64 tag = at<U64>(g_15c3380,0);
        at<U32>(sub_03a6f50(selectedPlayer()),0x654) = U32(tag);
        at<U32>(sub_03a6f50(selectedPlayer()),0x658) = tag>>32;
        sub_03a5e30(selectedPlayer());
        sub_03e71a0();
        g_15c3370 = 0;
        return;
    }
    alignas(8) char tag[8];
    at<U32>(tag,0) = at<U32>(sub_03a6f50(selectedPlayer()),0x654);
    at<U32>(tag,4) = at<U32>(sub_03a6f50(selectedPlayer()),0x658);
    tag[7] = 0;
    if (__builtin_strcmp(g_15c3380,tag)==0)
        return;
    __builtin_strcpy(g_15c3380,tag);
    if (!tag[0]) {
        sub_03a5e30(selectedPlayer());
        sub_03e71a0();
    } else if (!sub_0418000(g_15debb0,tag)) {
        g_15c3370 = 1;
    }
}

// @func 0x003b5800
void sub_03b5800(I32* state)
{
    if (*state==3 && g_15dee08[0x32]) {
        auto* entry = sub_04057e0();
        g_15c2613 = 1;
        U32 id = at<U32>(entry,0xc);
        if (id!=at<U32>(profile(),0x2fc) && at<U8>(g_156a488,0x2e3d)) {
            at<U8>(state,0x10) = 1;
            U32 msg = sub_0411e40(&g_1520050) ? 0x98ec2aa5 : 0xd1dab365;
            sub_0309890(g_158d680,msg,0x260a263,0xafb7834c,0x75bc82d,0x375737e9,0);
        }
    } else if (*state==6 && sub_0418720(g_15dee08) && !g_15dee08[0x31]) {
        bool online = slot<bool>(g_1524870,0x38);
        sub_03b53f0();
        sub_0309890(g_158d680,online ? 0x6d347be1 : 0x61a3662e,0xc6467f2d,0xd4326d90,0,0,0x579745b7);
    }
}

// @func 0x003b62a0
void sub_03b62a0(I32* state)
{
    sub_03c8190(state);
    if (*state==0) {
        at<U32>(g_159b218,0x2c0) = 0;
        at<U64>(g_159b218,0x2b8) = 0;
    } else if (*state==5) {
        at<U8>(state,0x11) = 0;
    } else if (*state==6) {
        float& fade = at<float>(g_159b218,0x2bc);
        fade += at<float>(g_156a480,0x138)*0.6f;
        if (fade>1)
            fade = 1;
        if (sub_0418720(g_15dee08) || g_1a92110.sub_0c0a7b0())
            sub_03095f0(g_158d680);
        if (sub_0314900(g_158d680,1,0,0)!=5)
            return;
        if (fade<1) {
            fade = fade+1>1 ? 1 : fade+1;
            return;
        }
        sub_03095f0(g_158d680);
        if (sub_04064f0(g_15dd3b0,0) | at<U32>(g_159b218,0x3b0))
            sub_030e8b0(g_158d680,0x4b5aaf80,0,0);
        else
            sub_03b5b30();
    }
}

// @func 0x003b6540
void sub_03b6540(I32 advance)
{
    switch (sub_0317300(g_158d680)) {
    case 0x3bbf3f78: g_15c245c = 4; break;
    case 0x003bada6: g_15c245c = 5; break;
    case 0x45c7d4d6: g_15c245c = 6; break;
    case 0xc0eddcb5: g_15c2458 = 7; break; // distinct store at 0x3b65a3
    case 0xee02ef72: g_15c245c = 8; break;
    case 0xb8c6db1c: case 0x507d368b: g_15c245c = 9; break;
    case 0x5d3e1052: g_15c245c = 10; break;
    case 0xe35f0f1a: g_15c245c = 11; break;
    }
    if (U8(advance))
        ++g_15c245c;
    while (!sub_03b7d60(g_15c245c))
        ++g_15c245c;
    U32 page;
    switch (g_15c245c) { // 0x10d0e18
    case 4: page = 0x3bbf3f78; break;
    case 5: page = 0x003bada6; break;
    case 6: page = 0x45c7d4d6; break;
    case 7:
        g_15c323c = 1;
        at<U64>(g_159b218,0xfc) = U64(-1);
        page = 0xc0eddcb5;
        break;
    case 8:
        g_15c323d = 1;
        page = 0xee02ef72;
        break;
    case 9:
        page = sub_039ba10(g_159b218) && at<U8>(sub_039ba10(g_159b218),0x4c) ? 0xb8c6db1c : 0x507d368b;
        break;
    case 10: page = 0x5d3e1052; break;
    default:
        g_159b218[0x128] = 0;
        if (sub_0317300(g_158d680)!=0x394523e7 && sub_0317300(g_158d680)!=0xee2e22e7 &&
            sub_0317300(g_158d680)!=0x69e10dad && sub_0317300(g_158d680)!=0x510aaee9 &&
            sub_0310600(g_158d680,0xe35f0f1a))
            return;
        sub_030e8b0(g_158d680,0xe35f0f1a,0,0);
        sub_0310550(g_158d680);
        return;
    }
    sub_030e8b0(g_158d680,page,0,0);
}

// @func 0x003b67d0
void sub_03b67d0(const I32* state)
{
    if (*state==1) {
        sub_03730f0(g_15965c0,0);
        sub_03eab30(g_15d38c0,0);
        sub_03eace0(g_15d38c0,0);
        sub_03eac00(g_15d38c0);
        promptOnce(0x40,0x37979713);
    } else if (U32(*state)-2<3) {
        sub_03eac00(g_15d38c0);
        sub_03a5e30(g_15c1f80);
    }
}

// @func 0x003b6930
void sub_03b6930()
{
    g_15d1a02 = 0;
    if (g_15c1f98[g_1590210]) {
        g_15d1a01 = 1;
        g_15d1a04 = 0;
        if (auto* list = sub_038ae00()) {
            for (I32 i=0; i<at<I32>(list,0); ++i)
                if (at<I32>(at<void*>(list,8),i*16)==g_15c1f98[g_1590210]) {
                    g_15d1a04 = i;
                    break;
                }
        }
    } else {
        g_15d1a08 = g_15c1f94[g_1590210];
        g_15d1a0c = 0;
        g_15d1a10 = 0;
        g_15d1a14 = 0;
    }
}

// @func 0x003b6e60
void sub_03b6e60(I32* state)
{
    I32 index = state[1];
    bool busy = sub_0c82090((U8*)&g_1a92210+0xd0);
    if (busy || index<0 || U32(index)>=at<U32>(&g_1a92210,0))
        return;
    auto* entry = (U8*)(at<uintptr_t>(&g_1a92210,8)+0x250ULL*index);
    if (!entry)
        return;
    showFriend(entry,4);
}

// @func 0x003b70e0
void sub_03b70e0(U8* text,U32 limit)
{
    U32 i = 0;
    for (U32 count=0; count<limit; ++count) {
        U16 ch = text[i++];
        if ((ch&0xe0)==0xe0) {
            ch = (ch<<12) | ((text[i]&63)<<6) | (text[i+1]&63);
            i += 2;
        } else if ((ch&0xc0)==0xc0) {
            ch = ((ch&31)<<6) | (text[i++]&63);
        }
        if (!ch)
            break;
    }
    text[i] = 0;
}

// @func 0x003b7620
void sub_03b7620(void* state)
{
    I32 index = at<I32>(state,8);
    if (index<0 || index>=at<I32>(g_15c34f8,0x240))
        return;
    auto* entry = g_15c34f8+48*index;
    if (!at<void*>(entry,0x10))
        return;
    __builtin_memcpy(g_15c31f4,at<void*>(entry,0x10),36);
    Options menu;
    if (!entry[0x18]) {
        auto* conn = at<void*>(entry,8);
        bool muted = conn && slot<Unk_9a3a00*>(conn,0x60)->sub_09a3bf0();
        menu.add(0x7273924c00000000ULL | (muted ? 0xfa9c4838 : 0xffbbac12));
    }
    auto& session = at<I32>(g_15dee08,0x138)<2 ? g_151c030 : g_151dc30;
    if (!session.sub_09a1680(&g_151c030))
        menu.add(0x8d703d6cd381d5d8ULL);
    if (!session.sub_09a1880(&g_151c030))
        menu.add(0x65be38af3efad3baULL);
    menu.show();
}

// @func 0x003b7d60
bool sub_03b7d60(U32 index)
{
    bool first = !at<U32>(profile(),0x1bbc);
    bool active = !at<U32>(profile(),0xa38) || sub_0399720(g_159b218);
    bool special = at<U32>(profile(),0x1e28)!=0;
    bool enabled = active || special;
    if (enabled)
        sub_0394d40(g_159b218);
    if (at<U8>(g_156a488,0x3490) || at<U32>(g_156a488,0x34ec))
        first = false;
    switch (index) { // jump table 0x10d0e50
    case 0: case 2: return first;
    case 1: return first || enabled;
    case 4: return enabled && (!special || active);
    case 5: return enabled && !active && special;
    case 6: return enabled;
    case 7: return !g_15c323c && !at<U32>(profile(),0x1ad4);
    case 8: return !g_15c323d && at<I32>(profile(),0x1ad4)%7==0;
    case 9: return sub_039c0e0(g_159b218);
    case 10: return !at<U32>(profile(),0x1bd0) && at<U32>(profile(),0x1bd4);
    default: return true;
    }
}

// @func 0x003b7f30
void sub_03b7f30(I32 advance)
{
    switch (sub_0317300(g_158d680)) {
    case 0xdc2b9885: g_15c2458 = 0; break;
    case 0xd168be5c: g_15c2458 = 1; break;
    case 0xd5a9a3eb: g_15c2458 = 2; break;
    }
    if (U8(advance))
        ++g_15c2458;
    while (!sub_03b7d60(g_15c2458))
        ++g_15c2458;
    if (g_15c2458<=2) {
        const U32 pages[] = {0xdc2b9885,0xd168be5c,0xd5a9a3eb};
        if (!g_15c2458)
            at<I32>(g_159b218,0xf8) = -1;
        sub_030e8b0(g_158d680,pages[g_15c2458],0,0);
    } else {
        sub_030e8b0(g_158d680,0x53cbb5f2,0,0);
        at<U32>(profile(),0x1bbc) = 1;
        bool a = false,b = false;
        slot<void>(g_1524870,0x58,&a,&b);
        g_15dee08[0x4ad] = b;
        g_15dee08[0x4ac] = a;
        if (a || b) {
            sub_0317b20(g_158d680,0xaf7b6806,a ? sub_03b5510 : sub_03b54a0,nullptr);
            g_15c23f6 = 1;
        }
    }
    sub_0310550(g_158d680);
}

// @func 0x003b8df0
void sub_03b8df0()
{
    auto& party = at<U8>(&g_151c030,0x10);
    auto& match = at<U8>(&g_151dc30,0x10);
    if (g_15c2480==0) {
        if (party|match)
            g_15c2480 = 0.5f;
        return;
    }
    g_15c2480 -= at<float>(g_156a480,0x138);
    if (g_15c2480<0)
        g_15c2480 = 0;
    if (g_15c2480!=0)
        return;
    if (sub_03170c0(g_158d680))
        g_15c2480 = 0.1f;
    else if (match) {
        bool other = at<I32>(g_15dee08,0x4a8)==2;
        sub_0309890(g_158d680,other ? 0x32d51a31 : 0x3082134e,0xc6467f2d,0x52a9f855,0,0,other ? 0xe1e040aa : 0x579745b7);
        match = 0;
        g_15c2480 = 0.1f;
    } else if (party) {
        sub_0309890(g_158d680,0xfec9a8fc,0xc6467f2d,0x52a9f855,0,0,0xe1e040aa);
        party = 0;
    }
}

// @func 0x003b55b0
void sub_03b55b0(I32* state)
{
    U32 id = state[1];
    switch (*state) { // 0x10d0de0
    case 0: sub_03bdb70(id); break;
    case 1: sub_03bdca0(id); break;
    case 3: {
        bool done = true;
        sub_03bdce0(id,&done);
        at<bool>(state,0x10) = !done;
        break;
    }
    case 5:
        at<bool>(state,0x11) = !sub_0809cf0(g_16477d0) && !sub_080ad00(g_16477d0) && !at<U8>(&g_15686f0,0x48);
        break;
    case 6: {
        if (!(g_15c23f6&1) && !sub_03170c0(g_158d680) && at<U16>(g_15dee08,0x4ac)) {
            sub_0317b20(g_158d680,0xaf7b6806,g_15dee08[0x4ac] ? sub_03b5510 : sub_03b54a0,nullptr);
            g_15c23f6 = 1;
        }
        sub_03bde40(state[1]);
        if (!g_1a92110.sub_0c0a7b0() || g_158d680[0x2b85])
            break;
        Unk_WebApiInvitation invite;
        if (g_1a92110.sub_0c0a7c0(&invite)) {
            sub_09ab530((U32*)&g_16f7960);
            if (sub_03b4330(&invite))
                sub_03b4380(&invite);
        } else {
            sub_0309890(g_158d680,0x4d972420,0xc6467f2d,0xa8cda6e0,0,0,0xe1e040aa);
        }
        break;
    }
    }
}

// @func 0x003b5db0
void sub_03b5db0(I32* state)
{
    sub_03c8190(state);
    static I32 timer;
    auto* bars = (float*)(g_159b218+0x2b8);
    if (!*state) {
        __builtin_memset(bars,0,12);
        sub_0a750c0(&timer,8);
        g_15c2408 = 0;
        sub_039c580(g_159b218);
    }
    if (*state==5)
        at<U8>(state,0x11) = 0;
    if (*state!=6)
        return;
    int i = g_15c2408;
    float value = bars[i]+float(at<float>(g_156a480,0x138)*(i ? 0.5 : 0.2));
    bars[i] = value>1 ? 1 : value;
    if (i<=1 && value>1)
        ++g_15c2408;
    if (sub_0418720(g_15dee08) || g_1a92110.sub_0c0a7b0() || !g_15dee08[0x32]) {
        sub_030fcc0(g_158d680,false);
        return;
    }
    if (sub_0314900(g_158d680,1,0,0)!=5)
        return;
    if (g_15c2408<=1) {
        float& bar = bars[g_15c2408++];
        bar = bar+1>1 ? 1 : bar+1;
    } else if (!sub_0395590(g_159b218) && sub_039bbb0(g_159b218)) {
        sub_030e8b0(g_158d680,at<U8>(sub_039ba10(g_159b218),0x4c) ? 0x4119b8 : 0xfa192683,0,0);
    } else if (sub_04064f0(g_15dd3b0,0) | at<U32>(g_159b218,0x3b0)) {
        sub_030e8b0(g_158d680,0x4b5aaf80,0,0);
    } else {
        sub_03b5b30();
    }
}

// @func 0x003b6050
void sub_03b6050(I32* state)
{
    sub_03c8190(state);
    static I32 timer;
    int count = 0;
    if (at<U32>(g_159b218,0x12c)-1<2)
        for (int i=0; i<3; ++i)
            count += sub_0396380(g_159b218,at<I32>(g_159b218,0x130+4*i));
    switch (*state) { // table 0x10d0dfc
    case 0: {
        __builtin_memset(g_159b218+0x2b8,0,12);
        sub_0a750c0(&timer,8);
        g_159b218[0x2c4] = g_15c2418 = 0;
        U32 id = at<U32>(sub_039ba10(g_159b218),0x1c)==4 ? 0xa7a31e76 : 0xc59029dd;
        Unk_SpawnInfo_14d83b8 spawn(id,0);
        sub_0a80bb0(&spawn,nullptr);
        break;
    }
    case 2: sub_039c2a0(g_159b218); break;
    case 5: at<U8>(state,0x11) = 0; break;
    case 6:
        if (sub_03170c0(g_158d680) || (g_15c2418&1))
            return;
        if (sub_0418720(g_15dee08) || g_1a92110.sub_0c0a7b0()) {
            sub_030fcc0(g_158d680,false);
            return;
        }
        if (sub_0314900(g_158d680,1,0,0)!=5)
            return;
        if (sub_0309370(g_158d680) && at<float>(sub_0309370(g_158d680),0x100)<1) {
            at<float>(sub_0309370(g_158d680),0x100) = 1;
        } else if (count<=2) {
            sub_03170e0(g_158d680,0xa0f9734a);
            g_15c2418 = 1;
        }
        break;
    }
}

// @func 0x003b6a00
void sub_03b6a00(I32* state)
{
    switch (*state) {
    case 0:
        g_159b680 = 0;
        if (!(g_15c2448&1)) {
            g_15c2448 = 1;
            sub_03b6930();
        }
        break;
    case 3: case 4:
        sub_03b6930();
        sub_03a5e30((U8*)g_15c1f80+0xf170LL*g_1590210);
        break;
    case 5: at<bool>(state,0x11) = state[1]!=0x394523e7; break;
    case 6:
        if (g_1a92110.sub_0c0a7b0())
            sub_030fcc0(g_158d680,false);
        break;
    }
}

// @func 0x003b7790
void sub_03b7790(I32* state)
{
    g_15c31c8 = 0;
    I32 index = state[1];
    I32 count = g_1a92210.sub_0c0da50();
    auto* guard = (U8*)&g_1a92210+0xd0;
    bool busy = sub_0c82090(guard);
    if (index<count) {
        if (busy || index<0 || U32(index)>=at<U32>(&g_1a92210,0))
            return;
        auto* entry = (U8*)(at<uintptr_t>(&g_1a92210,8)+0x250ULL*index);
        if (entry)
            showFriend(entry,4);
    } else {
        if (index<(busy ? 0 : at<I32>(&g_1a92210,0)))
            return;
        if (!sub_0c82090(guard))
            index -= at<I32>(&g_1a92210,0);
        auto* user = g_16e45e0.sub_098b030(index);
        if (!user)
            return;
        g_15c31c8 = at<U64>(user,0);
        if (auto* entry = sub_0c0d7f0(&g_1a92210,&g_16e45e0,g_15c31c8))
            showFriend(entry,2);
    }
}

// @func 0x003b8b30
void sub_03b8b30(const I32* state)
{
    if (!g_15dee08[0x32] || at<U32>(g_15d5d40,0x57a8)==3)
        return;
    if (*state!=6) {
        if (U32(*state)-2<3) {
            switch (U32(state[1])) {
            case 0x0e06c5fd: case 0x4cdefb6f: case 0x9f9bce50: sub_03eac00(g_15d38c0); break;
            case 0x53cbb5f2: case 0xb99a3235: g_15c2480 = 0; break;
            }
        }
        return;
    }
    if (sub_0317300(g_158d680)!=0xe2a309b2)
        sub_039c580(g_159b218);
    static I32 start = I32(0xc0000000);
    static U32 page;
    if (sub_0317300(g_158d680)!=page) {
        page = sub_0317300(g_158d680);
        start = at<I32>(g_156a480,0x250);
        I32 code = -1;
        switch (page) {
        case 0x25095cd6: case 0x4cdefb6f: case 0x9f9bce50: case 0x0e06c5fd: code = 2; break;
        case 0x85d761b5: code = -3; break;
        case 0xa484ac24: case 0xbdd724: code = -6; break;
        case 0xe35f0f1a: case 0xb99a3235: code = -5; break;
        case 0xc7597732: case 0x584795ab: code = -8; break;
        case 0xcbe59a09: code = g_15d1a28; break;
        case 0x6281f21f: code = -7; break;
        }
        sub_031c0a0(g_158d680+0x10,code);
    }
    if (!sub_03170c0(g_158d680) || at<I32>(g_156a480,0x250)-start>=1201)
        sub_03bbfd0();
    sub_03c8da0();
    if (state[1]==0x53cbb5f2 || U32(state[1])==0xb99a3235)
        sub_03b8df0();
}

// @func 0x003b8f30
void sub_03b8f30(const I32* state)
{
    if (*state==3 && (!g_15c2610 || sub_0418720(g_15dee08)))
        sub_03b4b70();
    if (*state!=6)
        return;
    if (sub_0418720(g_15dee08) && !g_15dee08[0x31]) {
        bool online = slot<bool>(g_1524870,0x38);
        sub_030fcc0(g_158d680,false);
        sub_0309890(g_158d680,online ? 0x6d347be1 : 0x61a3662e,0xc6467f2d,0,0,0,0xe1e040aa);
        return;
    }
    auto* level = sub_079f680(g_1524a70.field_48,0x4240ef2e);
    if (!g_15dee08[0x31]) {
        WantLoadInfo first((const char*)g_15d5d40+0x6640);
        first.m_flags |= 2;
        sub_0794650(g_1524a70.field_40,&first);
        WantLoadInfo second("net");
        second.m_flags = (second.m_flags&0xf8)|6;
        sub_0794650(g_1524a70.field_40,&second);
    }
    if (auto* story = sub_0399690(g_159b218,0))
        g_16e6300.sub_0994640(*(const char*const*)story);
    if (level && sub_079bb70(level) && !g_15dee08[0x31]) {
        if (g_15c2610)
            sub_03b90f0();
        else if (!sub_03170c0(g_158d680))
            sub_030fcc0(g_158d680,false);
    }
}

// @func 0x003b90f0
void sub_03b90f0()
{
    bool early = at<U8>(g_156a488,0x3490) || at<U32>(g_156a488,0x34ec);
    if (early)
        sub_03b80b0();
    else
        sub_0310550(g_158d680);
    if (at<U32>(profile(),0xa28)) {
        sub_0380520(g_1598730,0);
        sub_03e7e10(g_15d38c0,0);
    } else {
        sub_037fb90(g_1598730,0);
        sub_03e79b0(g_15d38c0,0);
        at<U32>(profile(),0xa28) = 1;
    }
    sub_0435490(0);
    if (!early)
        sub_03b80b0();
    sub_03a5e30(g_15c1f80);
    Unk_AllocContext context = {20};
    PushAllocator(&context,"",0,"");
    sub_0be43f0(&g_1a89260,0x3e800);
    sub_0be44a0(&g_1a892c0,&g_1743038,(U8*)g_156a488,&g_1a89260);
    U32 lang = at<U32>(&g_1a89630,0x6ac);
    sub_0be4c00(&g_1a892c0,at<I32>(&g_1a89630,8+64*lang));
    PopAllocator();
    sub_037fcb0(g_1598730);
    sub_03b0000();
    sub_03e9ef0(g_15d38c0);
    sub_03e98c0(g_15d38c0);
    sub_0372fd0(g_15965c0);
}

// @func 0x003b93b0
void sub_03b93b0(const I32* state)
{
    auto& pause = at<U8>(&g_16e6300,0x8af0);
    if (*state==3) {
        sub_0995990(&g_1520b80);
        sub_0995920(&g_1520b80);
        pause = 1;
        while (!at<volatile U8>(&g_16e6300,0x8b88))
            sub_0c823f0(1);
        pause = 0;
        sceNpCommerceHidePsStoreIcon();
        return;
    }
    if (*state==1) {
        sceNpCommerceShowPsStoreIcon(2);
        sub_0418730(g_15dee08,false);
        sub_084bb00(g_16786d0);
        pause = 0;
    } else if (*state==6) {
        slot<void>(g_1524870,0x30,1);
        I32 net;
        I32 result = sceNetCtlGetState(&net);
        U32 current = sub_03170c0(g_158d680);
        if (!current || current==0xed499eb0) {
            bool offline = result<0 || net!=3;
            if (offline || !slot<bool>(g_1524870,0x38)) {
                sub_030fcc0(g_158d680,false);
                sub_0309890(g_158d680,offline ? 0x88a082af : 0x61a3662e,0xc6467f2d,0,0,0,0xe1e040aa);
                return;
            }
        }
        if ((sub_0418720(g_15dee08) || g_1a92110.sub_0c0a7b0()) && !sub_03170c0(g_158d680)) {
            sub_030fcc0(g_158d680,false);
            return;
        }
        if (sub_03170c0(g_158d680) || at<U8>(&g_1520b80,2) || g_1a92110.sub_0c0a7b0())
            return;
    } else {
        return;
    }
    if (!(g_15c2460&1)) {
        g_15c2460 = 1;
        sub_030f5f0(g_158d680,0xed499eb0,sub_03b07f0,nullptr);
    }
}


// SendHeartBeat. Counter order is the format string at 0x10d0f7f.
// @func 0x003b1320
void* sub_03b1320(void*)
{
    InitializeThreadAllocStack();
    Unk_9a7fb0 socket;
    auto& endpoint = service(0x80);
    if (!socket.sub_09a8900(endpoint.host,endpoint.port,"heartbeat-server")) {
        const char* sku = (const char*)sub_09b0ed0((Unk_GameIface*)g_156a488);
        U32 state = at<U32>(g_15dee08,0x138);
        const char* status = g_15c2b3c==31 ? "playing" : state==1 ? "matching" :
                             state>=2 && state<=4 ? "matched" : "menu";
        bool headset = sub_09a34e0();
        I32 party = at<I32>(g_15dee08,0x104);
        I32 mode = at<I32>(g_15dee08,0x4a8);
        I32 gameType = at<I32>(g_15d5d40,0x57a8) ? sub_03ed940(g_15d5d40) : -1;
        auto* record = sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40));
        I32 playlist = mode==1 && record ? *(const I32*)(record+0x50) : 0;
        I32 nat = at<I32>(g_15dee08,0xf0);
        I32 wifi = at<I32>(g_15dee08,0xf4);
        I32 fb = at<I32>(g_15dee08,0xf8);
        auto last = at<MatchCounters>(g_15c3b60,8);
        auto curr = at<MatchCounters>(g_15c3b60,0x38);
        I32 lastTime = __builtin_lroundf(last.time);
        I32 currentTime = __builtin_lroundf(curr.time);
        I32 sessionTime = __builtin_lroundf(sub_03d0bf0(g_15c3b60));
        float x,y;
        sub_0997050((Unk_NdNetInfo*)g_15dee08,&x,&y);
        if (curr.e==1)
            currentTime = __builtin_lroundf(sub_03cb4f0(g_15c3b60));
        char latency[160];
        latency[0] = 0;
        for (U32 i=0; i<8; ++i) {
            auto* p = sub_03ec900(g_15d5d40,i);
            if (!at<U8>(p,0xe0))
                continue;
            auto* conn = slot<void*>(g_1524840,0x48,at<I32>(p,0x4d0));
            if (!conn)
                continue;
            char entry[32];
            snprintf(entry,32,"%d/%d/%d",I32(at<float>(conn,0x10)),at<I32>(conn,0x14),at<I32>(conn,0x18));
            entry[31] = 0;
            if (i)
                strlcat(latency,";",160);
            strlcat(latency,entry,160);
        }
        char info[512],message[512];
        snprintf(info,512,"sku:%s,stime:%d,status:%s,latency:%s,"
                 "lmm:t%d/e%d/s%d/n%d/h%d/r%d/f%d/p%d/a%d/c%d/j%d/d%d,"
                 "cmm:t%d/e%d/s%d/n%d/h%d/r%d/f%d/p%d/a%d/c%d/j%d/d%d,"
                 "party:%d,matchmode:%d,gametype:%d,playlist:%d,nat:%d,wifi:%d,fb:%d,headset:%d,loc:%0.1f/%0.1f",
                 sku,sessionTime,status,latency,
                 lastTime,last.e,last.s,last.n,last.h,last.r,last.f,last.p,last.a,last.c,last.j,last.d,
                 currentTime,curr.e,curr.s,curr.n,curr.h,curr.r,curr.f,curr.p,curr.a,curr.c,curr.j,curr.d,
                 party,mode,gameType,playlist,nat,wifi,fb,headset,x,y);
        info[511] = 0;
        RECON_ASSERT(!__builtin_strchr(info,' '),"!strchr(info,' ')",NET_FLOW_PATH,"SendHeartBeat",0x427);
        snprintf(message,512,"heartbeat %s %s\n",(const char*)g_15dee08+0x38,info);
        message[511] = 0;
        puts(message);
        socket.sub_09a8f60(message,__builtin_strlen(message));
        socket.sub_09a8fb0(message);
        socket.sub_09a82f0();
    }
    sub_09ab0a0(g_16f77e0);
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x003b1970
void* sub_03b1970(void*)
{
    InitializeThreadAllocStack();
    Unk_9a7fb0 socket;
    auto& endpoint = service(0x88);
    if (socket.sub_09a8460(endpoint.host,endpoint.port,false,false)) {
        sub_0c84610(6);
        sub_0c84a70("Failed to connect to Location Server\n");
    } else {
        char buffer[256];
        snprintf(buffer,254,"get-location %s\n",(const char*)g_15dee08+0x38);
        socket.sub_09a8640(buffer,__builtin_strlen(buffer),true);
        if (socket.sub_09a8680(buffer,256,true)>0 && buffer[0]=='+') {
            char* next;
            strtok_r(buffer," \n",&next);
            auto* first = strtok_r(nullptr," \n",&next);
            float x = first ? float(sub_0d0c320(first)) : 0;
            auto* second = strtok_r(nullptr," \n",&next);
            float y = second ? float(sub_0d0c320(second)) : 0;
            sub_0997030((Unk_NdNetInfo*)g_15dee08,x,y);
            pulse();
        }
        socket.sub_09a82f0();
    }
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x003b1b20
void sub_03b1b20()
{
    if (!g_15dee08[0x30]) {
        float now = frame()/300.0f;
        if (now>=g_15c23e4) {
            ThreadDesc desc = {0x8000,0x2bb,-1,0,"SendHeartBeat Thread"};
            auto thread = CreateThread(&desc,sub_03b1320,nullptr);
            sub_0c82720(&thread);
            g_15c23e4 = now+180;
        }
    }
    float x,y;
    sub_0997050((Unk_NdNetInfo*)g_15dee08,&x,&y);
    if (!g_15dee08[0x30] && x==1000 && y==1000 && seconds()>=g_15c23e8) {
        ThreadDesc desc = {0x8000,0x2bb,-1,0,"GetLocation Thread"};
        auto thread = CreateThread(&desc,sub_03b1970,nullptr);
        sub_0c82720(&thread);
        g_15c23e8 = seconds()+5;
    }
}


// NetConnectionReceive. Packet tags from the table at 0x10d0d68.
// @func 0x003b0890
void sub_03b0890()
{
    float now = frame()/300.0f;
    U8 packet[0x2400],plain[0x2400];
    for (;;) {
        Unk_NetAddress source;
        sub_0c82fe0(&source);
        __builtin_memset(packet,0,sizeof(packet));
        I32 size = sub_09aa420(g_15c2618,packet,0x23ff,&source);
        if (size<=0)
            return;
        Unk_NetAddress reply = source;
        void* conn = slot<void*>(g_1524840,0x50,&source);
        if (!g_15dee08[0x30] && (!conn || !slot<bool>(conn,0x18))) {
            pulse();
            continue;
        }
        if (conn)
            at<U32>(events(conn),0xb8) += size;
        U8 tag = 0;
        Unk_BitStream stream;
        stream.sub_0bfe1b0(packet,size);
        stream.sub_0bff940(&tag);
        switch (tag) {
        case 0: {
            if (!conn)
                break;
            U32 decryptSize = size;
            if (void* cipher = slot<void*>(conn,0x80)) {
                sub_09ac500(cipher,packet+1,size-1,plain+1,&decryptSize);
                plain[0] = packet[0];
                ++decryptSize;
            } else {
                __builtin_memcpy(plain,packet,size);
            }
            RECON_ASSERT(decryptSize>1,"decryptSize > 1",NET_FLOW_PATH,"NetConnectionReceive",0x359);
            stream.sub_0bfe220();
            stream.sub_0bfe1b0(plain,decryptSize);
            stream.sub_0bff940(&tag);
            silenceIfNeeded(conn);
            voice(conn)->sub_09a3cd0(&stream);
            events(conn)->sub_09975f0(&stream);
            break;
        }
        case 2: {
            I32 stamp;
            stream.sub_0bff9e0(&stamp);
            stream.sub_0bfe1b0(packet,16);
            stream.sub_0bfe770(3);
            stream.sub_0bfedb0(stamp);
            stream.sub_0bfedb0(g_15c2a98);
            sendPacket(packet,stream.sub_0bfe260(),&reply);
            break;
        }
        case 3: {
            if (g_15c2b30>7)
                break;
            I32 sent,remote;
            stream.sub_0bff9e0(&sent);
            stream.sub_0bff9e0(&remote);
            I32 local = at<I32>(g_15c2aa0,0x10);
            auto& sample = g_15c2ab0[g_15c2b30];
            sample.delay = (local-sent)/2;
            if (local-sent<2)
                break;
            sample.offset = sample.delay-local+remote;
            if (g_15c2b30==7) {
                qsort(g_15c2ab0,8,sizeof(ClockSample),sub_03b0f20);
                I32 sum = 0;
                for (int i=0; i<4; ++i)
                    sum += g_15c2ab0[i].offset;
                g_15c2a98 = local+sum/4;
                for (U32 i=0; i<8; ++i)
                    at<U32>(sub_03ec900(g_15d5d40,i),0x4fc) = 0;
            }
            ++g_15c2b30;
            break;
        }
        case 4: {
            float stamp;
            stream.sub_0bffa00(&stamp);
            stream.sub_0bfe1b0(packet,16);
            stream.sub_0bfe770(5);
            stream.sub_0bff020(stamp);
            sendPacket(packet,stream.sub_0bfe260(),&reply);
            break;
        }
        case 5: {
            float sent;
            stream.sub_0bffa00(&sent);
            if (!conn)
                break;
            U32 delay = U32(I64((now-sent)*1000*0.5f));
            at<U32>(conn,0xc) = delay;
            auto& average = at<float>(conn,0x10);
            U32 count = at<U32>(conn,0x1c)++;
            average = (float(count)*average+float(delay))/float(count+1);
            if (delay>at<U32>(conn,0x14))
                at<U32>(conn,0x14) = delay;
            if (delay<at<U32>(conn,0x18))
                at<U32>(conn,0x18) = delay;
            break;
        }
        default:
            RECON_ASSERT(false,"false",NET_FLOW_PATH,"NetConnectionReceive",0x368);
        }
    }
}

// NetConnectionSend. Pings every 10 seconds, update gate at 50 ms.
// @func 0x003b0f40
void sub_03b0f40()
{
    float now = frame()/300.0f;
    U8 packet[0x2400],encoded[0x2400];
    for (U32 i=0; i<32; ++i) {
        auto* conn = slot<void*>(g_1524840,0x40,i);
        if (!slot<bool>(conn,0x18) || !slot<bool>(conn,0x30))
            continue;
        events(conn)->sub_09995c0();
        if (now>=at<float>(conn,8)) {
            Unk_BitStream ping;
            ping.sub_0bfe1b0(packet,0x23ff);
            ping.sub_0bfe770(4);
            ping.sub_0bff020(now);
            U32 size = ping.sub_0bfe260();
            sendPacket(packet,size,slot<Unk_NetAddress*>(conn,0x50));
            at<float>(conn,8) = now+10;
        }
        if (at<float>(conn,0x24)>now)
            continue;
        at<float>(conn,0x24) = now+0.05f;
        bool pending = events(conn)->sub_0998020();
        bool extra = at<U8>(events(conn),0xfc);
        bool hasVoice = voice(conn)->sub_09a3e20();
        while (now>=at<float>(conn,0x20) || pending || extra || hasVoice) {
            at<float>(conn,0x20) = now+2;
            Unk_BitStream stream;
            stream.sub_0bfe1b0(packet,0x23ff);
            stream.sub_0bfe770(0);
            silenceIfNeeded(conn);
            voice(conn)->sub_09a3e30(&stream);
            bool done = events(conn)->sub_0997430(&stream);
            at<U8>(events(conn),0xfc) = 0;
            U32 encryptSize = stream.sub_0bfe260();
            if (void* cipher = slot<void*>(g_1524840,0xa8)) {
                encoded[0] = packet[0];
                sub_09ac3f0(cipher,packet+1,encryptSize-1,encoded+1,&encryptSize);
                ++encryptSize;
            } else {
                __builtin_memcpy(encoded,packet,encryptSize);
            }
            RECON_ASSERT(encryptSize>1,"encryptSize > 1",NET_FLOW_PATH,"NetConnectionSend",0x3ca);
            I32 sent = sendPacket(encoded,encryptSize,slot<Unk_NetAddress*>(conn,0x50));
            if (sent>0)
                at<U32>(events(conn),0xb4) += sent;
            pending = events(conn)->sub_0998020();
            extra = hasVoice = false;
            if (done)
                break;
        }
    }
    sub_09a9d60(g_15c2618);
}

// @func 0x003b2bc0
I32 sub_03b2bc0()
{
    if (!g_15c2a91) {
        float ticks = at<float>(g_156a480,0x10)*300*g_151dc14*at<float>(g_15c2aa0,0)+g_15c2a94;
        I32 whole = I32(I64(ticks));
        g_15c2a98 += whole;
        g_15c2a94 = ticks-float(whole);
    }
    g_15c2a91 = g_15c2a92;
    U32 stamp = g_15c2a98;
    sub_0a74b70(g_15c2aa0,&stamp,1);
    at<float>(g_15c2aa0,0) = 0;
    Unk_AllocContext context = {20};
    PushAllocator(&context,"",0,"");
    if (sub_07a0370(g_1524a70.field_48,0x4240ef2e) && at<U32>(g_15c1f80,0xf144)==3) {
        sub_03e9390(g_15d38c0);
        sub_03a6da0((Unk_NetPlayerData*)g_15c1f80);
    }
    if (slot<I32>(g_16f12d8,0x18)) {
        pulse();
        sub_0418730(g_15dee08,true);
    }
    sub_037ae60(&g_151c030);
    sub_037db40(g_1598288);
    sub_0411eb0(&g_1520050);
    sub_03fe0e0(g_15d5d40);
    sub_037fe20(g_1598730);
    sub_03c1a00();
    sub_03b1b20();
    U32 index,length;
    I32 sender;
    alignas(16) U8 payload[48];
    if (!sub_0996470(0x106,&index,false)) {
        length = 16;
        if (!sub_0996500(index,&sender,payload,&length) &&
            at<U8>(&g_151dc30,0xc8) && at<void*>(&g_151dc30,0x18)) {
            sub_0435960(0);
            sub_0435960(1);
        }
    }
    while (!sub_0996470(0x104,&index,false)) {
        sub_03eb630(payload+0x1c);
        length = 48;
        if (!sub_0996500(index,&sender,payload,&length)) {
            auto* host = g_151c030.sub_099ff80();
            if (host && host->field_f0==sender)
                sub_03bda30(payload);
        }
    }
    if (!sub_0996470(0x11c,&index,true) && sub_0418450(g_15dee08))
        ++at<U32>(profile(),0x364);
    sub_03b0890();
    PopAllocator();
    return 0;
}

// @func 0x003b2ea0
I32 sub_03b2ea0()
{
    sub_03d8a70();
    slot<void>(g_1524840,8);
    if (at<U8>(&g_16f7c68,0x2c88) && !(g_15c23ec&1)) {
        ThreadDesc desc = {0x4000,0x2bb,-1,0,"Avail"};
        g_15c23ec = 1;
        CreateThread(&desc,sub_03b31e0,nullptr);
    }
    if (!g_15c2aa0 || !g_15dee08[0x32] || !g_15c2610)
        return 0;
    if (!g_15dee08[0x30]) {
        if (!slot<bool>(g_1524870,0x38) && (!at<U8>(&g_1520b80,1) || at<U8>(&g_1520b80,0))) {
            pulse();
            sub_0418730(g_15dee08,true);
            sub_0995920(&g_1520b80);
        }
        float now = seconds();
        if (now>=g_15c23f0) {
            if (g_16e45e0.sub_098bcf0() && !g_16f77e0[1])
                sub_09aa790(g_16f77e0);
            g_15c23f0 = now+30;
            if (g_16f77e0[1] && !g_16e45e0.sub_098bcf0())
                sub_09aa920(g_16f77e0);
        }
    }
    g_15982d8 = sub_09a27e0(0);
    sub_03b3220();
    Unk_AllocContext context = {20};
    PushAllocator(&context,"",0,"");
    slot<void>(g_1524870,0x48);
    sub_03b1de0();
    bool talking = sub_09a3690();
    auto* member = g_151c030.sub_09a02c0();
    if (!member)
        member = g_151dc30.sub_09a02c0();
    if (member) {
        if (auto* conn = slot<void*>(g_1524840,0x48,member->field_f0)) {
            float value = talking ? 10 : at<float>(voice(conn),0x10)-1;
            at<float>(voice(conn),0x10) = value;
        }
    }
    sub_03b0f40();
    PopAllocator();
    return 0;
}

// @func 0x003b3410
bool sub_03b3410(char* dest,const char* label,void* record,U32 index)
{
    size_t before = __builtin_strlen(dest);
    bool ok = sub_03b33c0(dest,label);
    ok &= sub_03b33c0(dest,": |@CFFF0C828|");
    U32 elapsed = at<U32>(record,0x50)+at<U32>(record,0x4c);
    char formatted[64],value[64];
    sub_031e340(formatted,64,at<I32>(record,0x30));
    switch (index) { // table 0x10d0d80
    case 0:
        sprintf(value,"%s%s",sub_0be50f0(&g_1a89460,0x9b5b3c66),formatted);
        break;
    case 1: case 2: case 3: case 4: case 5: {
        const U32 offsets[] = {0x38,0x40,0x44,0x3c,0x48};
        sprintf(value,"%d",at<I32>(record,offsets[index-1]));
        break;
    }
    case 6: {
        U32 hours = elapsed/3600%24;
        U32 minutes = elapsed/60%60;
        if (elapsed>=86400)
            sprintf(value,"%id %ih %im",elapsed/86400,hours,minutes);
        else if (hours)
            sprintf(value,"%ih %im",hours,minutes);
        else
            sprintf(value,"%im",minutes);
        break;
    }
    default:
        __builtin_strcpy(value,"Unknown Value!");
    }
    ok &= sub_03b33c0(dest,value);
    ok &= sub_03b33c0(dest,"|@CFF999999|     ");
    if (!ok)
        dest[before] = 0;
    return ok;
}

// @func 0x003b4490
void sub_03b4490()
{
    if (at<U8>(g_156a488,0x2e3d)) {
        sub_006ee60(g_156aed8,0);
        U32 error = slot<U32>(g_1524870,0x50);
        auto* config = sub_09b0ec0(g_1524a70.field_00);
        if (error) {
            U32 bit = error+0x7faafffa;
            U32 message = 0x88a082af;
            if (bit<=10) {
                if ((1u<<bit)&0x53)
                    message = 0x61a3662e;
                else if ((1u<<bit)&0x780)
                    message = 0x7c04a885;
                else if (bit==5)
                    message = 0x817e4e50;
            }
            Unk_WebApiInvitation invite;
            g_1a92110.sub_0c0a7c0(&invite);
            reportOffline(message);
            return;
        }
        if (!(at<U8>(config,0x1cc)&8)) {
            auto* list = (void*)LookupPointer(0x835e1915);
            for (I32 i=0; i<at<I32>(list,0); ++i) {
                if (!sub_006ef60(g_156aed8,at<I32>(at<void*>(list,8),16*i))) {
                    sub_0309890(g_158d680,0x664279b8,0xc6467f2d,0x6cbe3905,0x75bc82d,0x3daf73dd,0);
                    return;
                }
            }
        }
    }
    bool levels = sub_078dba0("mp-levels");
    if (!levels || !sub_078dcf0("mp")) {
        sub_0309890(g_158d680,levels ? 0x3230482e : 0x4d38ccd0,0x260a263,0xc384d56e,0x75bc82d,0xa4919c2c,0);
        return;
    }
    if (!slot<bool>(g_1524870,0x38)) {
        reportOffline(0x61a3662e);
        g_1a92110.sub_0c0a900();
        return;
    }
    pulse();
    if (sub_0809cf0(g_16477d0) || sub_080ad00(g_16477d0)) {
        sub_030f5f0(g_158d680,0xe58009e8,sub_03b4420,nullptr);
    } else {
        sub_0036060(g_1518510);
        if (!sub_03b4770(at<U8>(g_156a488,0x34c5),false))
            sub_03b4b70();
    }
}

// @func 0x003b4770
bool sub_03b4770(U8 mode,bool local)
{
    g_1565b20 = 0;
    sceNetCtlInit();
    I32 state;
    if (sceNetCtlGetState(&state)<0 || state!=3) {
        reportOffline(0x88a082af);
        return false;
    }
    g_15195d4 = 2;
    g_15c3392 = 1;
    g_15c3391 = 0;
    g_15195d8 = 4;
    sub_03a6060((Unk_NetPlayerData*)g_15c1f80,0);
    sub_03e7390(g_15d38c0);
    g_15dee08[0x30] = local;
    at<U8>(&g_1769bb0,10) = 0;
    sub_03a4450();
    applyConfig(8);
    static auto* modules = LookupPointerInModule(0x7576132e,0x64bc6080);
    ProcessModuleArray(modules,false);
    for (U32 i=0; g_15c2490[i]; ++i) {
        Unk_AllocContext context = {18};
        sub_0bbe000(g_15c2490[i],&context);
    }
    if (!at<U8>(g_156a488,0x2e3d)) {
        at<U32>(g_151f734,0) = sub_0c6f800()%3;
        at<U32>(g_151f734,4) = sub_0c6f800()%81;
        at<U32>(g_151f734,8) = sub_0c6f800()%3;
    }
    sub_09963b0();
    at<U32>(g_15dee08,0x4a4) = 0;
    slot<void>(g_1524870,0x30,1);
    if (!g_15dee08[0x30] && !slot<bool>(g_1524870,0x38)) {
        reportOffline(0x61a3662e);
        g_1a92110.sub_0c0a900();
        return false;
    }
    sub_0418730(g_15dee08,false);
    g_15c2b38 = mode;
    g_15c2aa0 = (U8*)g_156a480+0x240;
    sub_0411e10(&g_1520050);
    Unk_AllocContext context = {20};
    PushAllocator(&context,"",0,"");
    sub_0411430(&g_15deb40);
    PopAllocator();
    I32 nat[4] = {16};
    I32 result = sceNetCtlGetNatInfo(nat);
    if (!g_15dee08[0x30] && (result || nat[1]!=2)) {
        if (nat[1])
            reportOffline(0x0ebd7bba,0x579745b7);
        else {
            reportOffline(0x61a3662e);
            g_1a92110.sub_0c0a900();
        }
        return false;
    }
    at<I32>(g_15dee08,0xf0) = nat[2];
    sub_030e8b0(g_158d680,0x9e1863b1,0,0);
    sub_03afca0();
    g_151dc18 = g_15c2b39 = 0;
    g_16e6300.sub_0993f00();
    ThreadDesc desc = {0x10000,0x2bb,-1,0,"threadNetInit Thread"};
    g_15c3391 = 1;
    CreateThread(&desc,sub_03ba350,nullptr);
    sub_0bc78a0(1,0);
    __builtin_memset((U8*)&g_156aad0+8,0xff,20);
    return true;
}

// @func 0x003b4b70
void sub_03b4b70()
{
    if (!g_15c3392)
        return;
    g_15c3392 = 0;
    if (!g_15c3390)
        g_1a92110.sub_0c0a900();
    g_15c3390 = 0;
    sub_0418730(g_15dee08,false);
    g_16e45e0.sub_098aa10();
    while (socialBusy())
        pump();
    while (sub_0809cf0(g_16477d0) || sub_080ad00(g_16477d0)) {
        pump();
        sub_0809d40(g_16477d0);
    }
    while (at<volatile U8>(&g_15686f0,0x48))
        sub_0c823f0(10);
    while (g_15dee08[0x31] || (g_15c23ec&1) || sub_0410770())
        sub_0c823f0(1);
    slot<void>(g_1524870,0x28);
    g_1a92110.sub_0c09370();
    if (at<U8>(g_156a488,0x2e3d) ||
        (!at<U8>(g_156a488,0x2e7d) && at<U8>(g_156a488,0x34e7))) {
        if (auto* list = (void*)LookupPointerOrDefault(0xe2804a1c,nullptr)) {
            for (I32 i=0; i<at<I32>(list,0); ++i) {
                WantLoadInfo want(at<const char*>(at<void*>(list,8),16*i));
                want.m_flags |= 2;
                AddActorWantLoad(g_1524a70.field_40,&want);
            }
        }
    }
    sub_0995920(&g_1520b80);
    g_15195d4 = 6;
    g_15195d8 = 10;
    at<U8>(&g_1769bb0,10) = 1;
    g_1743038.sub_0a47fe0(0x1322e551);
    sub_084bb00(g_16786d0);
    if (g_15c1f80)
        sub_03a5de0((Unk_NetPlayerData*)g_15c1f80);
    while (sub_0416b40(g_15debb0))
        sub_0c823f0(1);
    sub_0411de0(&g_1520050);
    sub_037f160(g_1598730);
    applyConfig(4);
    sub_09aa920(g_16f77e0);
    if (at<U8>(&g_151c030,0xc8) && at<U64>(&g_151c030,0x18)) {
        sub_037adf0(&g_151c030);
        while (g_151c030.sub_09a10d0()!=3) {
            sub_037ae60(&g_151c030);
            pump();
        }
    }
    Unk_AllocContext context = {20};
    PushAllocator(&context,"",0,"");
    g_16e45e0.sub_098abb0();
    sub_04169e0(g_15debb0);
    sub_03c9a40(g_15c3b60);
    sub_037ad90(&g_151c030);
    g_151dc30.sub_099f2c0();
    if (g_16f12d8) {
        slot<void>(g_16f12d8,0x20);
        deallocContext();
        if (g_16f12d8)
            slot<void>(g_16f12d8,8);
    }
    g_16f12d8 = nullptr;
    g_16f12a8 = nullptr;
    sub_09a9d10(g_15c2618);
    slot<void>(g_1524840,0x10);
    at<U8>(&g_16e6300,0x8af0) = 1;
    while (!at<volatile U8>(&g_16e6300,0x8b88))
        pump();
    g_16e6300.sub_0992c00();
    at<U8>(&g_16e6300,0x8af0) = 0;
    sub_0be4c90(&g_1a892c0);
    sub_0be4430(&g_1a89260);
    deallocContext();
    delete[] g_15c2df8;
    g_15c2df8 = nullptr;
    g_15c2e00.sub_0bfe1f0(nullptr,0);
    deallocContext();
    delete[] g_15c2e18;
    g_15c2e18 = nullptr;
    g_15c2e20.sub_0bfe1f0(nullptr,0);
    sub_0c0c320(&g_1a92210);
    g_15dee08[0x32] = 0;
    g_15c2b3c = 0;
    sub_09a3500();
    sub_0310640(g_158d680);
    g_15c2610 = 0;
    at<U8>(g_156a488,0x34c5) = 0;
    if (g_15c24b0) {
        g_1743038.sub_0a48ab0(g_15c24b0);
        g_15c24b0 = 0;
    }
    if (!sub_09b32f0()) {
        if (auto* list = (void*)LookupPointerOrDefault(0xbd3bb3b9,nullptr)) {
            for (I32 i=0; i<at<I32>(list,0); ++i) {
                auto* group = at<void*>(at<void*>(list,8),112*i+0x38);
                if (group)
                    for (U32 j=0; j<at<U32>(group,8); ++j)
                        sub_0022c70(at<void*>(at<void*>(group,0),24*j+8),1);
            }
        }
        sub_00228c0(0);
        g_15d1a58.Num() = 0;
        if (auto* level = sub_079f680(g_1524a70.field_48,0x4240ef2e)) {
            sub_07948b0(g_1524a70.field_40,0x4240ef2e,0);
            sub_0798fb0(level);
        }
        sub_03e9f10(g_15d38c0);
        sub_0372ff0(g_15965c0,1);
        sub_0372ee0(g_15965c0);
        if (g_15c3391)
            sub_0794cd0(g_1524a70.field_40);
        char* name = (char*)g_15d5d40+0x6640;
        if (*name) {
            if (auto* level = sub_079f680(g_1524a70.field_48,StringToStringId(name,true))) {
                if (g_151f734[0xcd]) {
                    sub_0be0370(1);
                    sub_0be01c0();
                }
                at<U8>(level,2) &= 0xfb;
                sub_07948b0(g_1524a70.field_40,StringToStringId(name,true),0);
            }
        }
        *name = 0;
    }
    sub_03ec790(g_15d5d40);
    sub_0411570(&g_15deb40);
    sub_04f6a50(g_15eed78);
    if (!sub_09b32f0()) {
        sub_0bbe3d0(0x4240ef2e,false);
        sub_0bbe3d0(0x4ec2d815,false);
        sub_0bbe3d0(0xd01ed387,false);
    }
    if (!sub_09b32f0()) {
        static auto* modules = LookupPointerInModule(0x7576132e,0x64bc6080);
        ProcessModuleArray(modules,true);
        do {
            sub_0bbddb0(1);
            if (sub_0bbe9d0(0x64bc6080) && !sub_0bc0080())
                break;
        } while (!sub_09b32f0());
        sub_0bc78a0(0,0);
    }
    slot<void>(g_1524870,0x30,1);
    sub_0034290(g_1518510);
    PopAllocator();
}

// @func 0x003b8270
void sub_03b8270(const U32* action)
{
    auto open = [](U32 page) { sub_030e8b0(g_158d680,page,0,0); };
    U32 id = action[0];
    switch (id) {
    case 0x58310b01:
        if (auto* p = at<void*>(g_15d5d40,0x59c8))
            sub_03d9990(slot<U32>(p,0));
        sub_030fcc0(g_158d680,false);
        break;
    case 0xa1c91d14:
    case 0xa50800a3:
        at<U32>(profile(),0x1adc) = id==0xa1c91d14;
        sub_0394d90(g_159b218,0);
        sub_03b7f30(1);
        break;
    case 0x13db43c9:
        sub_030f5f0(g_158d680,0x885ef7e9,sub_03b73b0,nullptr);
        break;
    case 0xc1279b3a:
    case 0xf27b1c7d: {
        sceNetCtlInit();
        I32 state;
        if (sceNetCtlGetState(&state)<0 || state!=3) {
            reportOffline(0x88a082af);
            return;
        }
        if (!slot<bool>(g_1524870,0x38)) {
            reportOffline(0x61a3662e);
            return;
        }
        if (id==0xc1279b3a) {
            g_15c2460 = 0;
            at<U32>(&g_1520b80,0x300c) = 0;
            open(0x7a20df41);
            if (!slot<bool>(g_1524870,0x38))
                reportOffline(0x61a3662e);
            return;
        }
        U32 error = slot<U32>(g_1524870,0x50);
        U32 bit = error+0x7faafffa;
        if (bit<=10 && ((1u<<bit)&0x53))
            reportOffline(0x61a3662e);
        else if (bit<=10 && ((1u<<bit)&0x780))
            reportOffline(0x7c04a885);
        else if (bit==5)
            reportOffline(0x817e4e50);
        else if (error)
            reportOffline(0x88a082af);
        else {
            g_15c2460 = 0;
            at<U32>(&g_1520b80,0x300c) = 1;
            open(0xe29a2554);
        }
        break;
    }
    case 0x7554f8d9:
        if (sub_03c1860())
            sub_03b6540(1);
        else
            sub_03b7f30(1);
        break;
    case 0xb5bb9c05: case 0xc94ed000:
        sub_03b7f30(1);
        break;
    case 0xa0448333:
        if (sub_09a0b70(&g_151c030)) {
            U32 session = at<U8>(&g_151dc30,0xc8) ? at<U32>(&g_151dc30,0x18) : 0;
            sub_037c130(0x118,&session,4);
            pulse();
            sub_03afcc0(20,nullptr);
            sub_03b5b30();
        } else {
            sub_037adf0(&g_151c030);
            sub_030fcc0(g_158d680,false);
        }
        g_151dc30.sub_099f420();
        break;
    case 0xb04c828b: case 0xb48d9f3c: {
        auto* p = sub_03ec900(g_15d5d40,action[1]+1);
        auto* me = GetMeNetPlayerTracker(g_15d5d40,0);
        if (p && p!=me)
            if (auto* conn = slot<void*>(g_1524840,0x48,at<U32>(p,0x4d0)))
                toggleMute(conn);
        break;
    }
    case 0x5f115a74: open(0x2b970791); break;
    case 0x420f5e96: open(0x6281f21f); break;
    case 0x58dda3cd: open(0xeea24795); break;
    case 0x9c451af1: open(0x0dbdb737); break;
    case 0xda1c100b: case 0xcd127c29:
        if (sub_0411e40(&g_1520050))
            sub_0411de0(&g_1520050);
        else
            sub_0411ed0(&g_1520050);
        break;
    case 0x7e3a379c:
        sub_03b4b70();
        g_1a92110.sub_0c0a900();
        sub_03095f0(g_158d680);
        sub_030fcc0(g_158d680,false);
        break;
    case 0x52f3d9f6:
        if (g_16f12a0)
            g_16f12a0->vf_38(0,0,0,-1,0,0,0,0,0);
        if (g_16f12a8)
            g_16f12a8->vf_38(0,0,0,-1,0,0,0,0,0);
        open(0xbb3595bc);
        break;
    case 0xa066d39b:
        sub_0309890(g_158d680,0x3cd2cf7f,0xc6467f2d,0xfc2afd61,0x75bc82d,0x52a9f855,0);
        break;
    case 0xfc2afd61: sub_039e340(); break;
    case 0x65be38af: g_151dc30.sub_09a1a80(false,nullptr); break;
    case 0x8d703d6c: g_151dc30.sub_09a1a80(g_151dc30.sub_09a1880(&g_151c030),&g_151c030); break;
    case 0xd9ff5698: {
        U32 current = at<U32>(sub_04057e0(),0xc);
        if (current!=at<U32>(profile(),0x2fc))
            open(0x606636f3);
        break;
    }
    case 0xab58f9da:
        sub_03b80b0();
        sub_0310550(g_158d680);
        break;
    case 0xa1e2fe8b: {
        U32 current = at<U32>(sub_04057e0(),0xc);
        at<U32>(profile(),0x2fc) = current;
        sub_03a5e30(g_15c1f80);
        sub_03b80b0();
        break;
    }
    case 0x3fe6f70e:
        sub_030f5f0(g_158d680,0x4040b706,sub_03b7480,nullptr);
        break;
    case 0x7d593924: sub_03bed90(); break;
    }
}

// @func 0x003b9f00
void sub_03b9f00()
{
    Unk_AllocContext context = {20};
    PushAllocator(&context,"",0,"");
    auto& fb = g_16e45e0;
    fb.sub_098aa90(5000);
    auto* config = at<void*>(sub_00fad40(&g_15247e8),0x90);
    auto* endpoint = at<Endpoint*>(config,8);
    fb.sub_098ac30(endpoint->host,endpoint->port);
    if (!at<U32>(profile(),0x1df8)) {
        PopAllocator();
        return;
    }
    while (at<U8>(g_156a480,8) && !sub_09b32f0())
        sub_0c823f0(10);
    if (sub_09b32f0()) {
        PopAllocator();
        return;
    }
    fb.sub_098bcb0();
    if (!fb.sub_098bcf0()) {
        PopAllocator();
        return;
    }
    fb.sub_098b630();
    fb.sub_098b8b0();
    Unk_9a7fb0 socket;
    endpoint = at<Endpoint*>(config,8);
    if (!socket.sub_09a8900(endpoint->host,endpoint->port,"facebook-server")) {
        auto* friends = (U8*)&g_1a92210;
        auto get = [&](I32 index) -> U8* {
            bool busy = sub_0c82090(friends+0xd0);
            if (busy || index<0 || U32(index)>=at<U32>(friends,0))
                return nullptr;
            return at<U8*>(friends,8)+0x250*index;
        };
        I32 count = sub_0c82090(friends+0xd0) ? 0 : at<I32>(friends,0);
        for (I32 first=0; first<count && !at<U8>(&fb,0x1e8); ) {
            at<U32>(g_15dee08,0x4a4) = 44+U32(first)*11/U32(count);
            char buffer[2048] = "facebook-get-fid";
            I32 end = first;
            while (end<count && end-first<128) {
                char name[32];
                snprintf(name,32," %s",(char*)get(end)+1);
                __builtin_strcat(buffer+1,name);
                ++end;
            }
            __builtin_strcat(buffer,"\n");
            socket.sub_09a8f60(buffer,__builtin_strlen(buffer));
            socket.sub_09a8fb0(buffer);
            char* next;
            I32 index = first;
            for (char* line=strtok_r(buffer,"\n",&next); line; line=strtok_r(nullptr,"\n",&next)) {
                U8* record = get(index++);
                if (*line=='+') {
                    U64 id = _Stoull(line+1,nullptr,10);
                    if (fb.sub_098c130(id))
                        at<U64>(record,0x1c8) = id;
                }
            }
            first = end;
        }
        socket.sub_09a82f0();
    }
    PopAllocator();
}

// @func 0x003b3730
I32 sub_03b3730(Unk_WindowContext* win)
{
    if (!g_15dee08[0x32] || !g_15c2610)
        return 0;
    if (g_151f734[0x84]) {
        sub_0c84610(2);
        U32 version = sub_0418670(g_15dee08);
        sub_0c84640("(v.%d) Recorded bytes = %i KB\n",version,I32(g_15c2e00.sub_0bfe260())/1024);
    }
    Unk_AllocContext context = {20};
    PushAllocator(&context,"",0,"");
    if (win) {
        sub_0ba9d50(win);
    } else {
        auto* item = (Unk_HudDrawItem*)g_181db90.m_arena.Allocate(0x18,0x10,"",0,"");
        RECON_ASSERTF(item,"itemPlace","../../shared/src\\ndlib/render/gui/hud-draw-queue.h",
                      "PushItem",0xcc,"HudDrawQueue is out of space");
        __builtin_memset(item,0,16);
        item->m_type = 0x3040;
        auto* last = g_181db90.m_list.m_prev;
        item->m_next = last->m_next;
        item->m_prev = last;
        last->m_next->m_prev = item;
        item->m_prev->m_next = item;
    }
    if (g_151f734[0x9e]) {
        sub_0bada70(win,0xffffffff,0,"%24s %s",50,65,0.75f,0.75f,"Name",
                    " Ping   LastS   LastR  SeqS  SeqR  SeqA PackD PackR    SentB    RecvB Status        IP         Bandwidth    RTT Host");
        for (U32 i=0; i<8; ++i) {
            auto* p = sub_03ec900(g_15d5d40,i);
            const char* name = (const char*)p+0xe0;
            if (!*name)
                continue;
            auto* conn = slot<void*>(g_1524840,0x48,at<I32>(p,0x4d0));
            auto* local = sub_03f4a70(g_15d5d40);
            U8 a = at<U8>(p,0x504);
            U8 b = at<U8>(p,0x50d);
            U32 color = (a ? 0x80000000 : 0xff000000) | (b ? 0xff00 : 0xff0000) | (p==local ? 255 : 0);
            float y = i*15.0f+80;
            if (!conn) {
                sub_0bada70(win,color,0,"%24s  %i %i",100,y,0.6f,0.6f,name,a,b);
                continue;
            }
            I32 bandwidth = 0, rtt = 0;
            Unk_NetAddress addr;
            sub_0c82fe0(&addr);
            I32 status = slot<I32>(g_1524840,0x30,at<I32>(p,0x4d0));
            slot<void>(g_1524840,0x60,at<I32>(p,0x4d0),&bandwidth);
            slot<void>(g_1524840,0x68,at<I32>(p,0x4d0),&rtt);
            slot<void>(g_1524840,0x58,at<I32>(p,0x4d0),&addr);
            bool host = g_151dc30.sub_09a04a0(at<U32>(p,0x1e0));
            g_151dc30.sub_09a0490(at<U32>(p,0x1e0));
            const char* quality = host ? (at<U8>(&g_151dc30,0x1a9d) ? "HQ" : "LQ") : "";
            I32 ping = at<I32>(conn,0xc);
            float lastS = at<float>(events(conn),0xa4);
            float lastR = at<float>(events(conn),0xa8);
            U32 seqS = at<U32>(events(conn),8);
            U32 seqR = at<U32>(events(conn),0xc);
            U32 seqA = at<U32>(events(conn),0x18);
            U32 dropped = at<U32>(events(conn),0xac);
            U32 received = at<U32>(events(conn),0xb0);
            U32 sentBytes = (at<U32>(events(conn),0xb4)+7)>>3;
            U32 recvBytes = (at<U32>(events(conn),0xb8)+7)>>3;
            const char* ip = sub_0c83020(&addr);
            sub_0bada70(win,color,0,"%24s %3ims %7.2f %7.2f %5i %5i %5i %5i %5i %8i %8i %2i %12s:%-5i %8iKBps %3.2fms %2s",
                        50,y,0.75f,0.75f,name,ping,lastS,lastR,seqS,seqR,seqA,dropped,received,
                        sentBytes,recvBytes,status,ip,addr.port,bandwidth/8192,rtt/2000.0f,quality);
        }
        sub_03b2b40();
    }
    auto settings = [](U32 base) {
        U32 ids[] = {0x4df7190f,0x1623a914,0x01e6c27f};
        for (U32 i=0; i<3; ++i) {
            float value = 0;
            I32 duration = 3;
            sub_0bca690(ids[i],&at<float>(g_1a85e50,base+i*4),&value,32000,&duration,1);
        }
    };
    if (g_15c2b3c==34 || g_1598150) {
        settings(0x108c);
        settings(0x219c);
    } else if (sub_0314600(g_158d680)) {
        settings(0x108c);
    }
    auto* level = sub_079f680(g_1524a70.field_48,0xd006e7b5);
    if (level && at<I32>(level,0x30)==8) {
        U32 version = sub_0418670(g_15dee08);
        char text[80];
        sprintf(text,"%i.%02i.%03i",1,(version>>8)&15,version&255);
        sub_0bada70(win,0x80808080,1,text,1140,40,0.4f,0.4f);
    }
    sub_0400700(g_15dd210+0x58);
    sub_0400af0(g_15dd210+0x58,win);
    sub_0400700(g_15dd210);
    sub_0400af0(g_15dd210,win);
    sub_09963c0();
    for (U32 i=0; i<2; ++i) {
        if (auto* p = GetMeNetPlayerTracker(g_15d5d40,i)) {
            U32 id = at<U32>((void*)sub_0383e70(p),0x10);
            if (auto* item = sub_079f6c0(g_1524a70.field_48,id))
                sub_079e6f0(item);
        }
    }
    I32 state = g_15c2b3c;
    PopAllocator();
    return state;
}

// Menu callback registration, in ELF order. Several slots ignore their argument.
// @func 0x003b96c0
void sub_03b96c0()
{
    auto action = [](U32 id,MenuHandler fn,U32 index) { sub_0317ea0(g_158d680,id,fn,index); };
    auto page = [](U32 id,MenuHandler fn,U32 index) { sub_0317f40(g_158d680,id,fn,index); };
    action(0x00000000,(MenuHandler)sub_03b8270,0);
    action(0xed9d8ae1,(MenuHandler)sub_03b4490,0);
    action(0x8216c72a,(MenuHandler)sub_03b4490,1);
    action(0x73273bc7,(MenuHandler)sub_03b53a0,0);
    action(0xafb7834c,(MenuHandler)sub_03b53f0,0);
    action(0x70e80076,(MenuHandler)sub_03b5c20,0);
    action(0x2c2f1bb7,(MenuHandler)sub_03b5960,0);
    action(0x41103666,(MenuHandler)sub_03b59e0,0);
    action(0xa7613ffe,(MenuHandler)sub_03b75b0,0);
    action(0x0fed5412,(MenuHandler)sub_03b7610,0);
    action(0x8a7e1d58,(MenuHandler)sub_03b6e60,0);
    action(0x369314b2,(MenuHandler)sub_03b6fe0,0);
    action(0x7e4e92d5,(MenuHandler)sub_03b7790,0);
    action(0x8adbd598,(MenuHandler)sub_03b7b40,0);
    action(0x6ca335e2,(MenuHandler)sub_03b70b0,0);
    action(0x2e1a9a7b,(MenuHandler)sub_03b4400,0);
    action(0xec9950f8,(MenuHandler)sub_03b4410,0);
    action(0x0e8bb2d7,(MenuHandler)sub_03b70b0,0);
    action(0x45a9c65b,(MenuHandler)sub_03b7360,0);
    action(0x0ace8463,(MenuHandler)sub_03b7550,0);
    page(0x00000000,(MenuHandler)sub_03b8b30,0);
    page(0x53cbb5f2,(MenuHandler)sub_03b55b0,0);
    page(0xc390bb23,(MenuHandler)sub_03b9650,0);
    page(0xdc2b9885,(MenuHandler)sub_03b57b0,0);
    page(0xd168be5c,(MenuHandler)sub_03b57b0,0);
    page(0xd5a9a3eb,(MenuHandler)sub_03b57b0,0);
    page(0xda1f28d9,(MenuHandler)sub_03b5800,0);
    page(0x1af4bdd2,(MenuHandler)sub_0416150,0);
    page(0xb808d03c,(MenuHandler)sub_03b59f0,0);
    page(0xe35f0f1a,(MenuHandler)sub_03c8060,0);
    page(0x3bbf3f78,(MenuHandler)sub_03b6d40,0);
    page(0x003bada6,(MenuHandler)sub_03b6d40,0);
    page(0x507d368b,(MenuHandler)sub_03c8190,0);
    page(0xb8c6db1c,(MenuHandler)sub_03c8190,0);
    page(0x5d3e1052,(MenuHandler)sub_03c8190,0);
    page(0xc0eddcb5,(MenuHandler)sub_03c8190,0);
    page(0x45c7d4d6,(MenuHandler)sub_03c8190,0);
    page(0xb99a3235,(MenuHandler)sub_03b6cc0,0);
    page(0x69e10dad,(MenuHandler)sub_0416170,0);
    page(0x510aaee9,(MenuHandler)sub_0416170,0);
    page(0x9e1863b1,(MenuHandler)sub_03b8f30,0);
    page(0xc3815c33,(MenuHandler)sub_03b5c80,0);
    page(0xcfab6358,(MenuHandler)sub_03b5c30,0);
    page(0x6d627b29,(MenuHandler)sub_03b5cc0,0);
    page(0x00bdd724,(MenuHandler)sub_03b67d0,0);
    page(0xcbe59a09,(MenuHandler)sub_03b5c80,0);
    page(0xa484ac24,(MenuHandler)sub_03b68b0,0);
    page(0x85d761b5,(MenuHandler)sub_03b6db0,0);
    page(0xe2a309b2,(MenuHandler)sub_03b6e40,0);
    page(0x4b5aaf80,(MenuHandler)sub_03b5d50,0);
    page(0x5e014f37,(MenuHandler)sub_03b6a00,0);
    page(0x394523e7,(MenuHandler)sub_03b6a00,0);
    page(0xfa6642bf,(MenuHandler)sub_03b6a00,0);
    page(0x5f9192d5,(MenuHandler)sub_03b6c50,0);
    page(0xeea24795,(MenuHandler)sub_03b5db0,0);
    page(0xfa192683,(MenuHandler)sub_03b6050,0);
    page(0x004119b8,(MenuHandler)sub_03b6050,0);
    page(0xa0f9734a,(MenuHandler)sub_03b62a0,0);
    page(0xee02ef72,(MenuHandler)sub_03b6490,0);
    page(0xd5a9a3eb,(MenuHandler)sub_03b9390,0);
    action(0xf7c82577,(MenuHandler)sub_03b7620,0);
    action(0xf30938c0,(MenuHandler)sub_03b7620,1);
    action(0xfe4a1e19,(MenuHandler)sub_03b7620,2);
    action(0xfa8b03ae,(MenuHandler)sub_03b7620,3);
    action(0xe4cc53ab,(MenuHandler)sub_03b7620,4);
    action(0xe00d4e1c,(MenuHandler)sub_03b7620,5);
    action(0xed4e68c5,(MenuHandler)sub_03b7620,6);
    action(0xe98f7572,(MenuHandler)sub_03b7620,7);
    action(0xd1c0c8cf,(MenuHandler)sub_03b7620,8);
    action(0xd501d578,(MenuHandler)sub_03b7620,9);
    action(0x053e5690,(MenuHandler)sub_03b7b50,0);
    action(0x7273924c,(MenuHandler)sub_03b7b60,0);
    action(0x7cc46b94,(MenuHandler)sub_03b7c30,0);
    action(0x6547d63c,(MenuHandler)sub_03b7c70,0);
    action(0x2d32c8b0,(MenuHandler)sub_03b7ce0,0);
    action(0xe2707dbe,(MenuHandler)sub_03b5a00,0);
    action(0xbf6ce4d5,(MenuHandler)sub_03b5a10,0);
    action(0x4055f45f,(MenuHandler)sub_03b5a60,0);
    action(0xbbb649ef,(MenuHandler)sub_03b5b90,0);
    action(0xee8f5f9b,(MenuHandler)sub_03b5bd0,0);
    action(0x24df6961,(MenuHandler)sub_03c8290,1);
    action(0x2a2d147e,(MenuHandler)sub_03c8290,0);
    action(0xb69ea58b,(MenuHandler)sub_03b9300,0);
    action(0xa857e46b,(MenuHandler)sub_03b9330,0);
    action(0x900b4447,(MenuHandler)sub_03b9340,0);
    action(0xae3c8d7b,(MenuHandler)sub_03b9350,0);
    action(0x54f69976,(MenuHandler)sub_03b9360,0);
    action(0xd74e70e6,(MenuHandler)sub_03b9380,0);
    action(0xbe55365f,(MenuHandler)sub_03b9310,0);
    page(0x4608c1ad,(MenuHandler)sub_03b9320,0);
    page(0xe29a2554,(MenuHandler)sub_03b93b0,0);
    page(0x359b5423,(MenuHandler)sub_03b9600,0);
    page(0x7a20df41,(MenuHandler)sub_03b93b0,0);
    page(0x0dbdb737,(MenuHandler)sub_03b9640,0);
    sub_03c9030(g_15c3828);
    sub_0394ce0(g_159b218);
    sub_0418180();
}

// @func 0x003b1de0
void sub_03b1de0()
{
    if (!at<U32>(profile(),0x1ea4) && !sub_006ef60(g_156aed8,5) && !sub_006ef60(g_156aed8,6) &&
        sub_0317300(g_158d680)==0x53cbb5f2 && (at<U8>(sub_09b0ec0(g_1524a70.field_00),0x1cc)&8)) {
        sub_0309890(g_158d680,0x271edb08,0xc6467f2d,0,0,0,0);
        auto* player = g_15c1f80;
        auto stamp = sub_09a27e0(0);
        at<U32>(sub_03a6f50(player),0x1ea4) = U32(stamp);
        at<I32>(profile(),0x1ea8) = 7200;
    }
    Unk_AllocContext context = {20};
    PushAllocator(&context,"",0,"");
    sub_0416b30(g_15debb0);
    if (!g_1524a60) {
        g_151dc30.sub_099f420();
        sub_037adf0(&g_151c030);
    }

    if (sub_09a0b70(&g_151dc30)) {
        g_15c23e0 = 0;
        if (g_151dc1c!=-1) {
            auto* p = sub_03f1850(g_15d5d40,g_151dc1c);
            if (!p || at<U8>(p,0x504)) {
                pulse();
                g_151dc1c = -1;
            }
        } else {
            for (U32 i=0; i<8; ++i) {
                auto* p = sub_03ec900(g_15d5d40,i);
                if (at<U8>(p,0x50e) || p->vf_18() || !at<U8>(p,0xe0) || !p->vf_00() || at<U8>(p,0x504))
                    continue;
                if (!at<U8>(p,0x510) && g_15c2b3c==31 && !sub_038b600(false))
                    continue;
                I32 conn = at<I32>(p,0x4d0);
                if (conn==-1 || slot<I32>(g_1524840,0x30,conn)<2 || at<U8>(p,0x50e) || at<I32>(p,0x1e4))
                    continue;
                g_151dc1c = at<I32>(p,0x1e0);
                g_15c2dec = seconds();
                pulse();
                sub_03d7450(at<U32>(p,0x1e0));
                break;
            }
        }
    } else if (g_15c23e0&1) {
        Unk_NetSessionMemberList list;
        list.m_count = 0;
        g_151dc30.sub_09a0cf0(&list,false);
        auto* me = g_151dc30.sub_09a02c0();
        bool ready = true, success = true;
        I32 count = 0, bandwidth = 0, latency = 0;
        for (U32 i=0; i<list.m_count; ++i) {
            auto* member = list.m_members[i];
            if (member==me)
                continue;
            I32 status = slot<I32>(g_1524840,0x30,member->field_f0);
            auto* conn = slot<void*>(g_1524840,0x48,member->field_f0);
            if (conn && slot<bool>(conn,0x38)) {
                success = false;
            } else if (status!=2) {
                if (status==-1 && !conn) {
                    success = false;
                } else {
                    if (status==-1)
                        slot<void>(g_1524840,0x28,member->field_f0);
                    ready = false;
                }
            }
            I32 rate,rtt;
            if (slot<I32>(g_1524840,0x60,member->field_f0,&rate)>=0 &&
                slot<I32>(g_1524840,0x68,member->field_f0,&rtt)>=0) {
                ++count;
                bandwidth += rate;
                latency += rtt/2;
            }
        }
        if (ready && !sub_09a0b70(&g_151dc30)) {
            if (auto* host = g_151dc30.sub_099ff80()) {
                pulse();
                sub_03d0990(g_15c3b60,2);
                // The two IDIVs following 0x3b215e both assume a successful sample.
                sub_03d7510(at<U32>(host,0xe8),success,bandwidth/count,latency/count);
                g_15c23e0 = 0;
            }
        }
    }

    float now = frame()/300.0f;
    if (now>g_15c2b34 && g_15c2b30<=7) {
        auto* me = g_151dc30.sub_09a02c0();
        auto* host = g_151dc30.sub_099ff80();
        if (me!=host && me && host) {
            Unk_NetAddress dest;
            sub_0c82fe0(&dest);
            if (!slot<I32>(g_1524840,0x58,host->field_f0,&dest)) {
                g_15c2b34 = now+(sub_0c6f700()*0.3f+0.1f);
                Unk_BitStream stream;
                U8 data[16];
                stream.sub_0bfe1b0(data,16);
                stream.sub_0bfe770(2);
                stream.sub_0bfedb0(g_15c2a98);
                sendPacket(data,stream.sub_0bfe260(),&dest);
            }
        }
    }

    for (U32 i=0; i<8; ++i) {
        auto* p = sub_03ec900(g_15d5d40,i);
        if (p->vf_18())
            continue;
        if (sub_03f6e60(g_15d5d40)) {
            if (at<U8>(p,0x504))
                sub_0a7f5c0(p->field_08,p->field_10);
            if (!slot<bool>(p,0x10) && at<U8>(p,0x504) && g_15c2b3c<=27) {
                pulse();
                sub_03f3790(g_15d5d40,i);
            }
        }
        if (!p->vf_20(false) || !p->vf_00() || at<I32>(p,0x4d0)==-1)
            continue;
        auto* conn = slot<void*>(g_1524840,0x48,at<I32>(p,0x4d0));
        if ((!conn || slot<bool>(conn,0x38)) && slot<bool>(p,0x10)) {
            at<U8>(p,0x504) = 1;
            at<U32>(p,0x1e0) = 0;
        } else if (conn) {
            at<U32>(events(conn),0xa0) = at<U32>(g_15c2aa0,0x10);
        }
        if (at<U8>(p,0x504) && g_151dc1c==at<I32>(p,0x1e0)) {
            pulse();
            g_151dc1c = -1;
        }
        if (!at<U8>(p,0xe0) || !p->vf_00())
            continue;
        if (at<U8>(p,0x504) && sub_03f6e60(g_15d5d40)) {
            sub_0a7f5c0(p->field_08,p->field_10);
            continue;
        }
        auto* me = GetMeNetPlayerTracker(g_15d5d40,0);
        if (!conn)
            continue;
        if (me && at<U32>(g_15d5d40,0x57a8)==3) {
            float volume = p->field_214==-1 || p->field_214==me->field_214 ? 1 : 0;
            if (at<U8>(p,0x1e8))
                volume = 0;
            if (g_151f734[0x9d])
                volume = 1;
            if (g_15dee08[0x4ac])
                volume = 0;
            if (voice(conn)->field_00!=volume)
                voice(conn)->sub_09a3c00(volume);
        }
        if (!sub_0418450(g_15dee08) && !(g_151f734[0xb1]|at<U8>(g_156a488,0x2e3d)))
            continue;
        if (g_151f734[0xb0] || slot<bool>(conn,0x38) || !events(conn)->sub_09973e0(20) ||
            p->vf_18() || at<U8>(p,0x1e8))
            continue;
        if (sub_09a0b70(&g_151dc30)) {
            g_151dc30.sub_09a09b0(at<U32>(p,0x1e0),false);
        } else {
            slot<void>(conn,0x70,1);
            if (slot<bool>(p,0x10)) {
                pulse();
                g_151dc18 = g_1598079 = 1;
            }
        }
        pulse();
    }

    if (!g_15dee08[0x30] && (g_151f734[0xb1]|at<U8>(g_156a488,0x2e3d))) {
        if (sub_09a0b70(&g_151c030)) {
            Unk_NetSessionMemberList party;
            party.m_count = 0;
            if (g_151c030.sub_09a0cf0(&party,false)>=0) {
                for (U32 i=0; i<party.m_count; ++i) {
                    auto* member = party.m_members[i];
                    if (disconnected(member)) {
                        pulse();
                        g_151c030.sub_09a09b0(at<U32>(member,0xe8),false);
                    }
                }
            }
        } else if (disconnected(g_151c030.sub_099ff80())) {
            pulse();
            sub_03a4460(sub_0be50f0(&g_1a89460,0xd41a5199),0,0);
            sub_037adf0(&g_151c030);
        }
    }
    PopAllocator();
}

// threadNetInit. Worker stages share a progress word at +0x4a4, and converge
// on the failure/teardown sequence at 0x3bb912.
// @func 0x003ba350
void* sub_03ba350(void*)
{
    U32 error = 0;
    pulse();
    U8* info = g_15dee08;
    info[0x31] = 1;
    InitializeThreadAllocStack();
    for (U32 index=0; g_15c2490[index]; ) {
        if (sub_0bbe9d0(g_15c2490[index])) {
            ++index;
        } else {
            sub_0c823f0(1);
            index = 0;
        }
    }
    sub_00228c0(1);
    if (auto* list = (void*)LookupPointer(0xbd3bb3b9)) {
        for (I32 i=0; i<at<I32>(list,0); ++i) {
            auto* group = at<void*>(at<void*>(list,8),112*i+0x38);
            if (group)
                for (U32 j=0; j<at<U32>(group,8); ++j)
                    sub_0022be0(at<const char*>(at<void*>(group,0),24*j+8),true);
        }
    }
    at<U32>(g_151f734,0x48) = *(const U32*)LookupPointer(0x6c912553);
    Unk_AllocContext artContext = {19},netContext = {20};
    PushAllocator(&artContext,"",0,"");
    sub_04013f0(0);
    PopAllocator();
    sub_0418690(info,animChecksum());
    pulse();
    PushAllocator(&netContext,"",0,"");
    sub_03ebdc0(g_15d5d40);
    PopAllocator();
    sub_037fdd0(g_1598730);
    sub_04f69d0(g_15eed78);

    auto initialize = [&]() {
        alignas(32) U8 ticket[0x130];
        if (info[0x30]) {
            setConfig(0x1d38f2f9);
            info[0x4c4] = 1;
        } else {
            error = configureService(ticket);
            if (error)
                return;
        }
        if (!info[0x30]) {
            auto* address = (const char*const*)LookupPointer(at<U32>(info,0x4a0)<8 ? 0x8c1a3f4d : 0x8569988c);
            sub_04188e0(info,address ? *address : "");
        }
        g_1a92110.sub_0c090c0();
        U32& progress = at<U32>(info,0x4a4);
        progress = 0;
        sub_0402c00(g_15dd368);
        progress = 5;
        g_15c2df8 = (U8*)sub_0c812c0(0x20000,&netContext,8);
        g_15c2e00.sub_0bfe1b0(g_15c2df8,0x20000);
        g_15c2e18 = (U8*)sub_0c812c0(0x20000,&netContext,8);
        g_15c2e20.sub_0bfe1b0(g_15c2e18,0x20000);
        sub_0c0bfa0(&g_1a92210,200,50,&g_151c030);
        auto* sv = (const U32*)LookupPointer(0x6f1c3f87);
        RECON_ASSERT((*sv&255)==*sv,"(*sv & 0xFF) == *sv",NET_FLOW_PATH,"threadNetInit",0x1696);
        sub_0418680(info,0xa00|U8(*sv));
        sub_04186a0(info,at<U32>(&g_1524a70,0xc8));
        at<U32>(info,0x148) = *(const U32*)LookupPointer(0xd47ba504);
        progress = 7;
        sub_09a3180(false);
        g_16f12a8 = nullptr;
        g_16f12a0 = nullptr;
        char* user = (char*)info+0x38;
        if (info[0x30]) {
            auto* mgr = new (&netContext,8) Unk_LanSessionManager;
            g_16f12a0 = (Unk_16f12a0*)mgr;
            g_16f12d8 = mgr;
            __builtin_memcpy((U8*)mgr+8,user,36);
            mgr->vf_10();
        } else {
            auto* mgr = new (&netContext,8) Unk_NdSessionManager;
            g_16f12a8 = (Unk_16f12a0*)mgr;
            g_16f12d8 = mgr;
            __builtin_memcpy((U8*)mgr+8,user,36);
            I32 code = mgr->vf_10();
            if (code<0) {
                printf("g_pSessionManager->Init()() failed. ret = 0x%x\n",code);
                error = 0x3c881700;
                return;
            }
        }
        g_151dc30.sub_099f160();
        sub_037ad40(&g_151c030);
        slot<void>(g_16f12d8,0x28,&g_151dc30);
        slot<void>(g_16f12d8,0x28,&g_151c030);
        if (info[0x30])
            sub_037ae10(&g_151c030);
        g_151c030.sub_09a10f0(true);
        auto* choices = (void*)LookupPointer(0x8653fbe2);
        I32 value = rand();
        if (g_16f12a8)
            g_151c030.sub_099f470(at<U32*>(choices,8)[value%at<I32>(choices,0)]);
        bool otg = at<U8>(sub_00fad40(&g_15247e8),0xf0);
        if (otg) {
            auto* config = (const Unk_OtgServerConfig*)Unk_ScriptPointerGet(&g_15247e8);
            g_1524840 = (Unk_1524840*)GetOtgConnectionManager(config);
        }
        I32 opened = slot<I32>(g_1524840,0,user,info[0x30],otg ? 10000 : 3658,g_15c2618);
        if (opened<0 || (!otg && (info[0x30] ? sub_09a9b10(g_15c2618,0xcfb,0) : sub_09a9910(g_15c2618,3658)))) {
            pulse();
            error = 0xa0f86214;
            return;
        }
        sceNetCtlInit();
        I32 nat[4] = {16};
        sceNetCtlGetNatInfo(nat);
        at<I32>(info,0xf0) = nat[2];
        pulse();
        Unk_NetCtlInfo connection = {};
        sceNetCtlGetInfo(1,&connection);
        at<U32>(info,0xf4) = at<U32>(&connection,0)==1;
        pulse();
        if (at<U8>(g_156a488,0x2e3d) ||
            (!at<U8>(g_156a488,0x2e7d) && at<U8>(g_156a488,0x34e7))) {
            auto* list = (void*)LookupPointerOrDefault(0xe2804a1c,nullptr);
            for (I32 i=0; i<at<I32>(list,0); ++i)
                sub_0794ab0(g_1524a70.field_40,at<const char*>(at<void*>(list,8),16*i),0);
        }
        sub_03bbc10((U64*)g_15c3398);
        g_16f7c68.sub_09ab730();
        sub_03bbcc0(g_15c3398,0);
        sub_03bbc30((U64*)g_15c3398,1+slot<bool>(g_156a488,0x20),1);
        if (sub_0400290(&error)<0)
            return;
        U32 lang = at<U32>(&g_1a89630,0x6b0);
        const char* speech = at<const char*>(&g_1a89630,0x20+64*lang);
        if (slot<bool>(g_156a488,0x20) && __builtin_strcmp(speech,"english")!=0) {
            char path[512];
            sprintf(path,"%s/build/%s/sound1/streams/speech/%s.psarc",
                    (char*)g_156a488+0x518,(char*)g_156a488+0x1558,speech);
            if (g_1743038.sub_0a489b0(path,&g_15c24b0,0,0)>0)
                return;
        }
        auto* name = sub_09a2f60(g_16f12f8,0x8efc1478);
        at<U32>(info,0x13c) = name ? StringToStringId(name,true) : 0;
        sub_03c9080(g_15c3b60);
        sub_04186f0(info,0);
        sub_0997030((Unk_NdNetInfo*)info,1000,1000);
        at<U8>(&g_16e6300,0x8af0) = 0;
        if (sub_09b32f0())
            return;
        progress = 43;
        if (at<I32>(g_15c1f80,0xf144)!=3) {
            sub_03a60f0(g_15c1f80);
            while (at<I32>(g_15c1f80,0xf144)==1)
                sub_0c823f0(1);
            if (at<I32>(g_15c1f80,0xf144)!=3) {
                error = 0x6d347be1;
                return;
            }
        }
        ++at<U32>(profile(),0x1be4);
        if (!at<U32>(profile(),0x1e6c)) {
            at<U32>(profile(),0x1e6c) = 1;
            if (sub_03a6a40((Unk_NetPlayerData*)g_15c1f80))
                sub_03bbc30((U64*)g_15c3398,0x83,1);
        }
        g_15c2b3c = 19;
        info[0x32] = 1;
        sub_04165e0(g_15debb0);
        progress = 44;
        g_15c3380[0] = 0;
        g_15c3370 = 0;
        sub_03b9f00();
        progress = 55;
        if (!info[0x30])
            initAnalytics(user);
        sub_09aa790(g_16f77e0);
        sub_03e71a0();
        g_1a92110.sub_0c0a910();
        at<I32>(info,0x4d4) = -1;
        at<U32>(&g_16f7960,4) = at<U32>(&g_16f7960,0);
        fetchReport(user);
        pulse();
        g_15c2610 = 1;
    };
    initialize();
    if (error) {
        g_1a92110.sub_0c0a900();
        if (error==0x304cd9aa)
            sub_0317b20(g_158d680,0xaf7b6806,sub_03ba2d0,nullptr);
        else
            reportOffline(slot<bool>(g_1524870,0x38) ? error : 0x61a3662e);
        pulse();
        g_15c2610 = 0;
    }
    info[0x31] = 0;
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}
