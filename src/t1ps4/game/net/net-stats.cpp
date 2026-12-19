// TU 416. The two lists at +0x68 and +0x3f78 share the same 0x3f10-byte layout.
// Per-player descriptors are 0xd4 bytes. Each 0x24c-byte score contains two
// parallel sets of byte indices and 16-bit values (0x3cb8a0, 0x3cb9b0).
#include "unk/net-stats.h"
using namespace Unk_Stats;
#define STATS_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-stats.cpp"

// @func 0x003c96e0
void sub_03c96e0(void* p) { sub_03c96f0((U8*)p+0x68); }

// @func 0x003c9aa0
void* sub_03c9aa0(void* p)
{
    U32 state=at<U32>(g_15d5d40,0x57a8);
    return (U8*)p+(state-1<3 ? 0x68 : 0x3f78);
}

// @func 0x003c9ad0
void sub_03c9ad0(void* p) { sub_03c9ae0((U8*)p+0x68); }

// @func 0x003cb4c0
I32 sub_03cb4c0()
{
    auto* p=(const Table*)LookupPointerOrDefault(0xea5596b8,nullptr);
    return p ? p->count : 0;
}

// @func 0x003cb4f0
float sub_03cb4f0(void* p) { return now()-at<float>(p,4); }

// @func 0x003cb5a0
I32 sub_03cb5a0(float value)
{
    I32 n=(I32)(powf(value/50.0f,0.6f)*50.0f);
    // Q14: clamped from below first, then from above, the order of the original's two cmovs.
    n=n<1 ? 1 : n;
    return n>50 ? 50 : n;
}

// @func 0x003cb5e0
void sub_03cb5e0(U8* p)
{
    auto* t=sub_03f1850(g_15d5d40,at<U32>(p,0));
    if (t && t->vf_20(false)) {
        p[6]=at<U8>(t,0x218);
        p[10]=t->vf_18();
        at<U32>(p,12)=at<U32>(t,0x1fc);
        at<U32>(p,0x7c)=at<U32>(t,0x300);
        strncpy((char*)p+0x18,(char*)t+0xe0,32);
        p[0x37]=0;
        strncpy((char*)p+0x38,(char*)t+0x120,64);
        p[0x77]=0;
    } else {
        p[9]=1;
        p[10]=0;
        at<U32>(p,0)=0;
    }
}

// @func 0x003cb690
void sub_03cb690(U8* p,Unk_BitStream* bs)
{
    bs->sub_0bfedb0(at<I32>(p,0));
    bs->sub_0bfe770(p[7]);
}

// @func 0x003cb6c0
void sub_03cb6c0(U8* p,Unk_BitStream* bs)
{
    bs->sub_0bff9e0(&at<I32>(p,0));
    bs->sub_0bff940(p+7);
    // Q14: The read path inlines the player lookup and copies both names.
    auto* t=sub_03f1850(g_15d5d40,at<U32>(p,0));
    if (t && t->vf_20(false)) {
        p[6]=at<U8>(t,0x218);
        p[10]=t->vf_18();
        at<U32>(p,12)=at<U32>(t,0x1fc);
        at<U32>(p,0x7c)=at<U32>(t,0x300);
        strncpy((char*)p+0x18,(char*)t+0xe0,32);
        p[0x37]=0;
        strncpy((char*)p+0x38,(char*)t+0x120,64);
        p[0x77]=0;
    } else {
        p[9]=1;
        p[10]=0;
        at<U32>(p,0)=0;
    }
}

// @func 0x003cb790
void sub_03cb790(U8* p,Unk_BitStream* bs)
{
    bs->sub_0bff910(&at<I32>(p,8));
    bs->sub_0bfe8b0(at<U16>(p,2));
    bs->sub_0bfe8b0(at<U16>(p,4));
    bs->sub_0bfe4b0(at<int8_t>(p,6),2,true);
    bs->sub_0bfe4b0(at<int8_t>(p,7),2,true);
    bs->sub_0bfe9f0(at<I16>(p,14));
    bs->sub_0bfe9f0(at<I16>(p,16));
    bs->sub_0bfe9f0(at<I16>(p,18));
}

// @func 0x003cb820
void sub_03cb820(U8* p,Unk_BitStream* bs)
{
    bs->sub_0bffb70(&at<U32>(p,8));
    bs->sub_0bff980(&at<U16>(p,2));
    bs->sub_0bff980(&at<U16>(p,4));
    p[6]=bs->sub_0bfe560(2);
    p[7]=bs->sub_0bfe560(2);
    bs->sub_0bff9a0(&at<I16>(p,14));
    bs->sub_0bff9a0(&at<I16>(p,16));
    bs->sub_0bff9a0(&at<I16>(p,18));
}

// @func 0x003cb8a0
void sub_03cb8a0(U8* p,Unk_BitStream* bs)
{
    bs->sub_0bfedb0(at<I32>(p,4));
    bs->sub_0bfedb0(at<I32>(p,8));
    bs->sub_0bfeb40(at<U32>(p,12));
    bs->sub_0bfeb40(at<U32>(p,16));
    bs->sub_0bfedb0(at<I32>(p,20));
    bs->sub_0bfedb0(at<I32>(p,24));
    bs->sub_0bfedb0(at<I32>(p,28));
    bs->sub_0bfe770(p[0x20]);
    for (int i=0;i<p[0x20];++i) {
        bs->sub_0bfe770(p[0x21+i]);
        // Q14: Use pointer-width offsets for both arrays of 16-bit values.
        bs->sub_0bfe8b0(at<U16>(p,0x9a+2ll*i));
    }
    bs->sub_0bfe770(p[0x18a]);
    for (int i=0;i<p[0x18a];++i) {
        bs->sub_0bfe770(p[0x18b+i]);
        bs->sub_0bfe8b0(at<U16>(p,0x1cc+2ll*i));
    }
}

// @func 0x003cb9b0
void sub_03cb9b0(U8* p,Unk_BitStream* bs)
{
    bs->sub_0bff9e0(&at<I32>(p,4));
    bs->sub_0bff9e0(&at<I32>(p,8));
    bs->sub_0bff9c0(&at<U32>(p,12));
    bs->sub_0bff9c0(&at<U32>(p,16));
    bs->sub_0bff9e0(&at<I32>(p,20));
    bs->sub_0bff9e0(&at<I32>(p,24));
    bs->sub_0bff9e0(&at<I32>(p,28));
    bs->sub_0bff940(&p[0x20]);
    for (int i=0;i<p[0x20];++i) {
        bs->sub_0bff940(&p[0x21+i]);
        bs->sub_0bff980(&at<U16>(p,0x9a+2*i));
    }
    bs->sub_0bff940(&p[0x18a]);
    for (int i=0;i<p[0x18a];++i) {
        bs->sub_0bff940(&p[0x18b+i]);
        bs->sub_0bff980(&at<U16>(p,0x1cc+2*i));
    }
}

// @func 0x003cbad0
void sub_03cbad0(void* list,Unk_BitStream* bs)
{
    bs->sub_0bfeb40(at<U32>(list,0xc8));
    for (I32 i=0;i<sub_03ee440(g_15d5d40);++i) {
        sub_03cb8a0(total(list,i),bs);
        sub_03cb8a0(team(list,i),bs);
        sub_03cb8a0((U8*)list+0x2818+0x24c*i,bs);
    }
    bs->sub_0bfe4b0(at<U32>(list,0),4,true);
}

// @func 0x003cbb90
void sub_03cbb90(void* list,Unk_BitStream* bs)
{
    bs->sub_0bff9c0(&at<U32>(list,0xc8));
    for (I32 i=0;i<sub_03ee440(g_15d5d40);++i) {
        sub_03cb9b0(total(list,i),bs);
        sub_03cb9b0(team(list,i),bs);
        sub_03cb9b0((U8*)list+0x2818+0x24c*i,bs);
    }
    at<U32>(list,0)=bs->sub_0bfe560(4);
}

// @func 0x003cbc50
void sub_03cbc50(void* list,I32 i,Unk_BitStream* bs)
{
    sub_03cb690(row(list,i),bs);
    sub_03cb8a0(score(list,i),bs);
    sub_03cb8a0((U8*)list+0x2cb0+i*0x24cll,bs);
}

// @func 0x003cbcd0
void sub_03cbcd0(void* list,I32 i,Unk_BitStream* bs)
{
    sub_03cb6c0(row(list,i),bs);
    sub_03cb9b0(score(list,i),bs);
    sub_03cb9b0((U8*)list+0x2cb0+i*0x24cll,bs);
}

// @func 0x003cbd30
void sub_03cbd30(void* list)
{
    log();
    memcpy((U8*)list+0x2818,total(list,0),0x498);
    memcpy((U8*)list+0x2cb0,score(list,0),0x1260);
}

// @func 0x003cbfc0
void sub_03cbfc0(void* p)
{
    memset(p,0,0x24c);
}

// @func 0x003cc490
int sub_03cc490(void* list,int index)
{
    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* p=row(list,i);
        if (bool(p[1]&16)==bool(index) && p[10])
            return i;
    }
    return -1;
}

// @func 0x003cc4f0
void sub_03cc4f0(void* list,Unk_NetPlayerTracker* t,void* p,U32 id,I32 amount)
{
    // r9 is unused by IncrementDcNetStat. The stack argument is set to one.
    IncrementDcNetStat(list,t,p,id,amount,nullptr,1);
}

// @func 0x003cc510
void sub_03cc510(void* list)
{
    log();
    memcpy(total(list,0),(U8*)list+0x2818,0x498);
    memcpy(score(list,0),(U8*)list+0x2cb0,0x1260);
    sub_03cbfd0(list);
}

// @func 0x003cc580
I32 sub_03cc580(void* list,U32 id)
{
    // Q14: Use this loop form to match the index and address calculation.
    for (size_t i = 0; i < at<U32>(list,0); ++i)
        if (at<U32>(row(list,i),0)==id)
            return i;
    return -1;
}

// @func 0x003cc5c0
U32 sub_03cc5c0(void* p,I32 i)
{
    U8 key=at<U8>(p,0x21ll+i);
    auto* table=(const Table*)sub_03ff1a0();
    return at<U32>(table->entries,8*key);
}

// @func 0x003cc5f0
U32 sub_03cc5f0(void* p,I32 i)
{
    U8 key=at<U8>(p,0x18bll+i);
    auto* table=(const Table*)sub_03ff280();
    return at<U32>(table->entries,40*key);
}

// @func 0x003cdaf0
void* sub_03cdaf0(void* list,Unk_NetPlayerTracker* t)
{
    if (t) {
        U32 id=t->vf_00();
        for (U32 i=0;i<at<U32>(list,0);++i)
            if (at<U32>(row(list,i),0)==id)
                return score(list,i);
    }
    return g_15c3914;
}

// @func 0x003d04f0
void* sub_03d04f0(void* list,U32 id)
{
    for (U32 i=0;i<at<U32>(list,0);++i)
        if (at<U32>(row(list,i),0)==id)
            return row(list,i);
    return g_15c3840;
}

// @func 0x003d0490
void* sub_03d0490(void* list,Unk_NetPlayerTracker* t)
{
    return t ? sub_03d04f0(list,t->vf_00()) : g_15c3840;
}

// @func 0x003d0530
void* sub_03d0530(void* list,U32 id)
{
    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* p=row(list,i);
        if (p[10] && ((at<U32>(p,0)>>12)&1)==id)
            return p;
    }
    return g_15c3840;
}

// @func 0x003d0580
void* sub_03d0580(void* list,U32 id)
{
    for (U32 i=0;i<at<U32>(list,0);++i)
        if (at<U32>(row(list,i),0)==id)
            return score(list,i);
    return g_15c3914;
}

// @func 0x003d05d0
void* sub_03d05d0(void* list,U32 id)
{
    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* p=row(list,i);
        if (p[10] && ((at<U32>(p,0)>>12)&1)==id)
            return score(list,i);
    }
    return g_15c3914;
}

// @func 0x003d0620
void sub_03d0620(void* list,Unk_NetPlayerTracker* t,I32 amount)
{
    if (!t)
        return;
    auto* record=sub_03cdaf0(list,t);
    at<U32>(record,4)+=amount;
    at<U32>(record,20)+=amount;
    sub_03cbfd0(list);
}

// @func 0x003d06a0
void sub_03d06a0(void* list,I32 index,I32 amount)
{
    auto* record=team(list,index);
    at<U32>(record,4)+=amount;
    at<U32>(record,20)+=amount;
    sub_03cbfd0(list);
}

// @func 0x003d06c0
int sub_03d06c0(void* p,U32 key)
{
    for (I32 i=0;i<at<U8>(p,0x20);++i)
        if (sub_03cc5c0(p,i)==key)
            return at<U16>(p,0x9a+2*i);
    for (I32 i=0;i<at<U8>(p,0x18a);++i)
        if (sub_03cc5f0(p,i)==key)
            return at<U16>(p,0x1cc+2*i);
    return 0;
}

// @func 0x003d0790
const void* sub_03d0790(void* p,I32 i)
{
    i=mode(i);
    if ((U32)i<=6) {
        auto* list=(const Table*)LookupPointer(0x38f29761);
        if (list) {
            I32 index=at<I32>(p,0x80+4*i);
            if (index>=0 && index<list->count)
                return list->entries+32ll*index;
        }
    }
    return nullptr;
}

// @func 0x003d07f0
I32 sub_03d07f0(void* p,I32 i)
{
    i=mode(i);
    return (U32)i<=6 ? at<I32>(p,0xb8+4*i) : 0;
}

// @func 0x003d0820
I32 sub_03d0820(void* p,I32 i)
{
    i=mode(i);
    return (U32)i<=6 ? at<I32>(p,0x9c+4*i) : 0;
}

// @func 0x003d0850
void sub_03d0850(void* p)
{
    if (at<I32>(p,0x64)==1)
        return;
    memcpy((U8*)p+8,(U8*)p+0x38,48);
    memset((U8*)p+0x38,0,36);
    at<I32>(p,0x5c)=-1;
    at<I32>(p,0x60)=0;
    at<I32>(p,0x64)=0;
    at<float>(p,4)=now();
    at<I32>(p,0x64)=1;
    log();
}

// @func 0x003d0960
void sub_03d0960(void* p,I32 value)
{
    if (at<I32>(p,0x5c)!=value)
        ++at<U32>(p,0x60);
    at<I32>(p,0x5c)=value;
    log();
}

// @func 0x003d0990
void sub_03d0990(void* p,U32 state)
{
    if (at<U32>(p,0x64)==1) {
        at<float>(p,0x38)=now()-at<float>(p,4);
        at<U32>(p,0x64)=state;
    } else if (at<U32>(p,0x64)==state)
        return;
    log();
}

// @func 0x003d0a70
void sub_03d0a70(void* p)
{
    ++at<U32>(p,0x40);
    at<I32>(p,0x5c)=99;
    log();
}

// @func 0x003d0aa0
void sub_03d0aa0(void* p)
{
    ++at<U32>(p,0x3c);
    log();
}

// @func 0x003d0ad0
void sub_03d0ad0(void* p)
{
    ++at<U32>(p,0x44);
    log();
}

// Caller supplies ping and limit. Both values are unused in this build.
// @func 0x003d0b00
void sub_03d0b00(void* p,I32,I32)
{
    ++at<U32>(p,0x48);
    log();
}

// @func 0x003d0b30
void sub_03d0b30(void* p)
{
    ++at<U32>(p,0x4c);
    log();
}

// @func 0x003d0b60
void sub_03d0b60(void* p)
{
    ++at<U32>(p,0x50);
    log();
}

// @func 0x003d0b90
void sub_03d0b90(void* p)
{
    ++at<U32>(p,0x54);
    log();
}

// @func 0x003d0bc0
void sub_03d0bc0(void* p)
{
    ++at<U32>(p,0x58);
    log();
}

// @func 0x003d0bf0
float sub_03d0bf0(void* p) { return now()-at<float>(p,0); }

// @func 0x003d1590
void sub_03d1590()
{
    g_15c3838=0;
    sub_03d0ca0(g_15c3b60);
    g_15c383c=0.5f;
}

// @func 0x003c9a40
void sub_03c9a40(void* p)
{
    auto& buffer=at<void*>(p,0x7e88);
    if (buffer) {
        sub_0c7cfe0("",0,"");
        Unk_AllocContext ctx={20};
        sub_0c7e290(&ctx);
        if (buffer)
            ::operator delete[](buffer);
        buffer=nullptr;
    }
}

// @func 0x003d0040
I32 GetDcNetStat(void* list,U32 id)
{
    U32 i=0;
    for (;i<at<U32>(list,0);++i)
        if (row(list,i)[10])
            break;
    if (i==at<U32>(list,0) || i==~0u)
        return 0;
    auto* array=(const Table*)sub_03ff1a0();
    RECON_ASSERT(array,"pArray",STATS_FILE,"GetDcNetStat",0x78c);
    for (I32 key=0;key<array->count && key<120;++key) {
        if (at<U32>(array->entries,8*key)!=id)
            continue;
        auto* record=score(list,(I32)i);
        for (I32 k=0;k<record[0x20];++k)
            if (record[0x21+k]==key)
                return at<U16>(record,0x9a+2*k);
        break;
    }
    return 0;
}

// @func 0x003d01a0
void sub_03d01a0(void* list)
{
    for (int i=0;i<2;++i) {
        memset(team(list,i)+20,0,8);
        memset(total(list,i)+20,0,8);
    }
    for (int i=0;i<8;++i)
        memset(score(list,i)+20,0,8);
}

// @func 0x003d0290
void sub_03d0290(void* list,I32,U32 flag,I32 teamIndex)
{
    if (teamIndex>=0 && (U8)flag)
        ++at<U32>(team(list,teamIndex),28);
    sub_03cbfd0(list);
    if ((U8)flag) {
        I32 round=at<I32>(g_15d5d40,0x578c);
        if (round>=7) {
            RECON_ASSERT(false,"round < NetInfo::kMaxNetRounds",STATS_FILE,"OnCompleteTask",0x7d2);
        } else {
            I32 slot=-1;
            if (sub_03fed30(g_15d5d40,&slot)) {
                sub_03feeb0(g_15d5d40);
                for (U32 i=0;i<8;++i) {
                    auto* t=sub_03ec900(g_15d5d40,i);
                    if (t && t->vf_20(false)) {
                        I32 value=sub_03fef10(g_15d5d40,t->vf_00());
                        auto* r=sub_03d0490(list,t);
                        at<I32>(r,0x80+4ll*round)=slot;
                        at<I32>(r,0x9c+4ll*round)=value;
                        at<I32>(r,0xb8+4ll*round)=at<I32>(total(list,(U32)t->field_214),20);
                    }
                }
            }
        }
        sub_03cbfd0(list);
    }
    sub_03cbd30(list);
}

// @func 0x003cee70
void sub_03cee70(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b,void* data)
{
    float y=at<float>(data,0x24)-at<float>(data,0x14);
    if (y>=5.0f || y<=-5.0f) {
        float x=at<float>(data,0x20)-at<float>(data,0x10);
        float z=at<float>(data,0x28)-at<float>(data,0x18);
        float slope=y/sqrtf(z*z+(x*x+y*y));
        if (slope>g_15c383c)
            award(p,a,b,0xa8d88830);
        else if (slope< -g_15c383c)
            award(p,a,b,0x60b7d2c6);
    }
}

// @func 0x003cef10
void sub_03cef10(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b,void* d)
{
    I32 limit=setting<I32>(0x62e1c39f,3);
    if (at<I32>(d,0x5c)!=2 || !count(p))
        return;
    U32 id=at<U32>(d,0x38);
    U32 time=at<U32>(d,0);
    I32 hits=0;
    for (U32 i=0;i<count(p);++i) {
        auto& e=event(p,i);
        if (e.source==at<U32>(d,0x30) && e.a!=e.b &&
            fabsf((float)(I32)(e.time-time)/300.0f)<1.0f &&
            sub_03eb320(g_15d5d40,e.index)==id && ++hits>=limit) {
            award(p,a,b,0x83e9b57e);
            break;
        }
    }
}

// @func 0x003cf080
void sub_03cf080(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b,void* d)
{
    float limit=setting<float>(0x47efb8e4,10.0f);
    if (count(p)<2)
        return;
    I32 time=at<I32>(d,0);
    U32 hits=1;
    for (U32 i=1;i<count(p);++i) {
        auto& e=event(p,i);
        if ((float)time/300.0f-(float)e.time/300.0f>limit)
            break;
        if (e.source==a->vf_00() && e.a!=e.b) {
            ++hits;
            time=e.time;
        }
    }
    if (hits>=2)
        award(p,a,b,0xdd39506e);
}

// @func 0x003cf190
void sub_03cf190(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b,void* d)
{
    // Q14: Keep the history index at pointer width.
    for (size_t i=1;i<count(p);++i) {
        auto& e=at<Event>(p,0xe4+sizeof(Event)*i);
        if ((I32)(at<U32>(d,0)-e.time)>750)
            return;
        if (e.source==at<U32>(d,0x34) && e.b==a->field_214 && e.a!=e.b && e.target!=at<U32>(d,0x30)) {
            award(p,a,b,0x5010c7c0);
            return;
        }
    }
}

// @func 0x003cf230
void sub_03cf230(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b,void* d)
{
    if (count(p)<2)
        return;
    U32 id=at<U32>(d,0x34);
    if (sub_0384e30(a))
        return;
    for (U32 i=1;i<count(p);++i) {
        auto& e=event(p,i);
        if (e.target==id && e.source==at<U32>(d,0x30))
            return;
        if (e.target==at<U32>(d,0x30) && e.a==event(p,0).b) {
            if (e.source==id)
                award(p,a,b,0x55f89ad1);
            return;
        }
    }
}

// @func 0x003cf320
void sub_03cf320(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b)
{
    I32 limit=setting<I32>(0xa84641cc,3);
    I32 hits=0;
    bool all=true;
    for (U32 i=0;i<8;++i) {
        auto* t=sub_03ec900(g_15d5d40,i);
        if (!t || !t->vf_20(false) || sub_03f82c0(g_15d5d40,a,t))
            continue;
        if (!sub_0384e30(t))
            return;
        for (U32 j=0;j<count(p);++j) {
            auto& e=event(p,j);
            if (e.target==t->vf_00()) {
                if (e.source==a->vf_00())
                    ++hits;
                else
                    all=false;
                break;
            }
        }
    }
    if (hits>=limit && all)
        award(p,a,b,0xc9a78c84);
}

// @func 0x003cf4b0
void sub_03cf4b0(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b)
{
    U32 limit=setting<U32>(0xdd9356ec,5);
    auto& first=event(p,0);
    if (first.source==first.target || first.a==first.b)
        return;
    U32 hits=0;
    for (U32 i=1;i<count(p);++i) {
        auto& e=event(p,i);
        if (e.target==first.target)
            break;
        if (e.source==first.target) {
            if (e.b==first.b)
                break;
            ++hits;
        }
    }
    if (hits>=limit)
        award(p,a,b,0xa8ce33fe);
}

// @func 0x003cf5b0
void sub_03cf5b0(void* p,Unk_NetPlayerTracker* a,Unk_NetPlayerTracker* b,void* d)
{
    if (a && a->vf_18() && event(p,0).a!=event(p,0).b) {
        I32 last=0;
        for (U32 i=0;i<count(p);++i) {
            auto& e=event(p,i);
            if (e.target==at<U32>(d,0x30)) {
                last=e.time;
                break;
            }
        }
        if (at<I32>(a,0x274)<last && last<at<I32>(d,0) && at<I32>(d,0x5c)==2)
            award(p,a,b,0xce3477e7);
    }
    if (b && b->vf_18()) {
        for (U32 i=0;i<count(p);++i) {
            auto& e=event(p,i);
            if (at<I32>(d,0)>e.time)
                return;
            if (e.source==at<U32>(d,0x34) && e.a!=e.b && e.kind==3) {
                award(p,b,a,0xce3477e7);
                return;
            }
        }
    }
}

// @func 0x003cf700
bool sub_03cf700(void* rule,U32 flags,void* d,float distance)
{
    if (at<U32>(rule,8)!=8 && at<U32>(rule,8)!=at<U32>(d,0x5c))
        return false;
    if (at<U32>(rule,12) && at<U32>(rule,12)!=at<U32>(d,0x38))
        return false;
    if (at<U32>(rule,16) && at<U32>(rule,16)!=at<U32>(d,0x58))
        return false;
    auto* range=at<void*>(rule,24);
    if ((at<U32>(range,0)&2) && distance<at<float>(range,4))
        return false;
    if ((at<U32>(range,0)&1) && distance>at<float>(range,8))
        return false;
    U32 mask=at<U32>(rule,32);
    if (mask && !(mask&flags))
        return false;
    if ((flags&2) && !(mask&2))
        return false;
    return !at<U32>(rule,36) || at<U32>(rule,36)==at<U32>(d,0x60);
}

// @func 0x003cf790
bool sub_03cf790(U8* p,I32 key)
{
    I32 i=0;
    while (i<p[0x18a] && p[0x18b+i]!=key)
        ++i;
    if (i==p[0x18a]) {
        if (i>=64) {
            RECON_ASSERTF(false,"false",STATS_FILE,"IncrementKillStat",0x5ff,
                          "NetStatGame::AddNetKill - too many net kill stats\n");
            return false;
        }
        ++p[0x18a];
        p[0x18b+i]=key;
    }
    ++at<U16>(p,0x1cc+2*i);
    return true;
}

// @func 0x003cfd30
void* sub_03cfd30(void* list,I32 index)
{
    RECON_ASSERT((U32)index<2,"team >= 0 && team < NetInfo::kMaxNetTeams",STATS_FILE,"GetTeamPoolTally",0x825);
    return team(list,index);
}

// @func 0x003cfdf0
void sub_03cfdf0(void* list,I32 index,U32 amount)
{
    if (index<0 || (U32)index>=at<U32>(list,0))
        return;
    I32 base=*(const I32*)LookupPointer(0x6426ff70);
    auto* t=sub_03f1850(g_15d5d40,at<U32>(row(list,index),0));
    if (!t)
        return;
    float scale=sub_0389290(t,0xaf6edc10,1.0f,nullptr);
    U32 delta=(I64)floorf((float)amount*(float)base*scale);
    auto* r=score(list,index);
    if (t->vf_18()) {
        U32 points=sub_03e3430(g_15d1a00,at<U32>(t,0x1e4))+at<U32>(r,12);
        I32 oldLevel=sub_03e3260(g_15d1a00,points);
        I32 level=sub_03e3260(g_15d1a00,points+delta);
        if (level!=oldLevel) {
            Unk_HudPrioRec notice;
            memset(&notice,0,0x24);
            notice.m_key=0xc2e4ad43;
            notice.m_10=-1;
            notice.m_1c=-1.0f;
            notice.m_21=level;
            sub_06106a0((Unk_GameHud*)g_15ff120,&notice);
        }
    }
    at<U32>(r,12)+=delta;
    at<U32>(r,16)+=delta;
    if (t->vf_18() && sub_03f0420(g_15d5d40)) {
        auto* data=(U8*)g_15c1f80+at<U32>(t,0x1e4)*0xf170ull;
        at<U32>(sub_03a6f50(data),0x390)+=amount;
    }
    log();
}

// @func 0x003cfd90
void sub_03cfd90(void* list,Unk_NetPlayerTracker* t,U32 amount)
{
    sub_03cfdf0(list,sub_03cc580(list,t->vf_00()),amount);
}

// @func 0x003cffe0
void sub_03cffe0(void* list,Unk_NetPlayerTracker* t,U32 amount)
{
    // The original uses the signed lookup result even when it is -1.
    I32 index=sub_03cc580(list,t->vf_00());
    at<U32>(score(list,index),16)+=amount;
}

// @func 0x003c9480
void sub_03c9480(void* list)
{
    memset(list,0,0x3f10);
    at<I32>(list,0xe0)=-1;
    for (U32 i=0;i<8;++i)
        memset(row(list,i)+0x80,0xff,28);
}

// @func 0x003c9600
void sub_03c9600(void* p)
{
    at<float>(p,0)=now();
    memset((U8*)p+4,0,0x64);
    at<I32>(p,0x2c)=-1;
    at<I32>(p,0x5c)=-1;
}

// @func 0x003c9080
void sub_03c9080(U8* p)
{
    sub_03c9480(p+0x68);
    sub_03c9480(p+0x3f78);
    sub_03c9600(p);
    Unk_AllocContext ctx={20};
    at<void*>(p,0x7e88)=sub_0c812c0(0x2000,&ctx,8);
}

// @func 0x003d0ca0
void sub_03d0ca0(void* p)
{
    for (int i=0;i<64;++i)
        event((U8*)p+0x68,i).time=0;
    for (int i=0;i<64;++i)
        event((U8*)p+0x3f78,i).time=0;
}

// @func 0x003cd170
void sub_03cd170(Unk_NetPlayerTracker* t,U32 index,I32 amount)
{
    if (sub_03f0420(g_15d5d40)) {
        auto* p=(U8*)g_15c1f80+at<U32>(t,0x1e4)*0xf170ull;
        ((U32*)((U8*)sub_03a6f50(p)+8))[index]+=amount;
    }
}

// @func 0x003cc2b0
void sub_03cc2b0(void* list)
{
    float values[2]={};
    U32 players[2]={};
    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* r=row(list,i);
        float& rating=at<float>(r,0x78);
        if ((at<U32>(r,0x78)&0x7f800000)==0x7f800000)
            rating=0;
        float weight=1.0f;
        if (r[9])
            weight=(float)at<U32>(r,16)/(float)(at<U32>(list,0xcc)-at<U32>(list,0xc8));
        values[r[7]]+=weight*rating;
        ++players[r[7]];
    }
    float expected=1.0f/(1.0f+powf(10.0f,(values[0]-values[1])/-200.0f));
    float diff=0.5f-expected;
    float adjustment[2]={expected<=0.5f ? 0.0f : diff, 0.5f<=expected ? 0.0f : -diff};
    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* r=row(list,i);
        float& rating=at<float>(r,0x78);
        float v=rating/50.0f;
        v=v>1.0f ? 1.0f : v;
        v=v<0.0f ? 0.0f : v;
        float next=rating+powf(1.0f-v,0.1f)*adjustment[r[7]];
        rating=next<0.0f ? 0.0f : next;
        if ((at<U32>(r,0x78)&0x7f800000)==0x7f800000)
            rating=0;
    }
}

static void fillPlayer(U8* r,Unk_NetPlayerTracker* t,void* rules)
{
    at<U32>(r,0)=t->vf_00();
    r[7]=t->field_214;
    r[6]=at<U8>(t,0x218);
    if (at<U8>(rules,0x51)) {
        r[4]=0xff;
        r[5]=0xff;
    } else {
        r[4]=at<U8>(t,0xa60);
        r[5]=at<U8>(t,0xa64);
    }
    r[10]=t->vf_18();
    at<U32>(r,12)=at<U32>(t,0x1fc);
    at<U32>(r,0x7c)=at<U32>(t,0x300);
    strncpy((char*)r+0x18,(char*)t+0xe0,32);
    r[0x37]=0;
    strncpy((char*)r+0x38,(char*)t+0x120,64);
    r[0x77]=0;
}

// @func 0x003cbd90
void sub_03cbd90(void* list,Unk_NetPlayerTracker* t)
{
    auto* rules=sub_03ee260(g_15d5d40);
    if (!rules)
        return;
    sub_03fbe90();
    U32& n=at<U32>(list,0);
    for (U32 i=0;i<n;++i)
        if (t->vf_00()==at<U32>(row(list,i),0))
            return;
    U32 slot=0;
    if (n<8)
        slot=n++;
    else {
        for (;slot<n;++slot) {
            U32 id=at<U32>(row(list,slot),0);
            if (!id)
                break;
            auto* old=sub_03f1850(g_15d5d40,id);
            if (!old || at<U8>(old,0x504))
                break;
        }
    }
    RECON_ASSERT(slot<n,"i < m_numPlayers",STATS_FILE,"AddPlayer",0x2be);
    fillPlayer(row(list,(I32)slot),t,rules);
    sub_03cbfc0(score(list,(I32)slot));
    sub_03cbfc0((U8*)list+0x2cb0+(I32)slot*0x24cll);
}

// @func 0x003c9ae0
void sub_03c9ae0(void* list)
{
    sub_03c9480(list);
    auto* rules=sub_03ee260(g_15d5d40);
    if (!rules)
        return;
    at<I32>(list,0xd4)=at<I16>(g_15d5d40,0x5740);
    I32 ignored=0;
    sub_03f8bd0(g_15d5d40,&at<I32>(list,0xd8),&ignored);
    I32 frame=at<I32>(g_15c2aa0,16);
    at<I32>(list,0xc8)=sub_09a28e0(&frame);
    at<U16>(list,4)=at<U16>(rules,12);
    at<U8>(list,0xd0)=sub_0418450(g_15dee08);
    at<U8>(list,0xdc)=0;
    at<U8>(list,0xdd)=sub_03f8dc0(g_15d5d40);
    auto* host=g_151dc30.sub_099ff80();
    if (g_15dee08[0x30])
        sprintf((char*)list+0x46,"%s-%d",(char*)g_15dee08+0x38,at<I32>(list,0xc8));
    else {
        auto* key=(char*)&g_151dc30+32;
        memcpy((char*)list+0x46,key,strlen(key)+1);
    }
    if (host) {
        auto* name=host->sub_09a1fd0(0,nullptr);
        memcpy((char*)list+6,name,strlen(name)+1);
    }
    strncpy((char*)list+0x86,(const char*)sub_03fd900(g_15d5d40),64);
    at<U8>(list,0xc5)=0;
    sub_03fbe90();
    at<U32>(list,0)=0;
    for (U32 i=0;i<8;++i) {
        auto* t=sub_03ec900(g_15d5d40,i);
        if (t && at<U8>(t,0xe0) && t->vf_00())
            fillPlayer(row(list,at<U32>(list,0)++),t,rules);
    }
    sub_03cbd30(list);
}

// @func 0x003ca160
void sub_03ca160(void* list)
{
    at<U32>(list,0xcc)=sub_09a27e0(0);
    at<U8>(list,0xdc)=at<I32>(g_15d5d40,0x57ac)==3;
    if (sub_03ed940(g_15d5d40)==1)
        at<I32>(list,0xe0)=at<I32>(g_15d5d40,0x5750);
    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* r=row(list,i);
        auto* t=sub_03f1850(g_15d5d40,at<U32>(r,0));
        if (t)
            at<U32>(r,16)=at<U8>(t,0x504) ? at<U32>(t,0x508)
                                            : at<U32>(list,0xcc)-at<U32>(list,0xc8);
    }
    sub_03cbfd0(list);
    log();
    for (U32 i=0;i<at<U32>(list,0);++i)
        log();
    if (sub_03fbe90()>=0)
        sub_03cc2b0(list);
    for (I32 screen=0;screen<2;++screen) {
        auto* t=sub_03ecb60(g_15d5d40,screen);
        if (!t)
            continue;
        I32 i=sub_03cc490(list,screen);
        bool won;
        if (sub_03ed940(g_15d5d40)) {
            I32 winner=at<I32>(g_15d5d40,0x5750);
            won=winner!=-1 && row(list,i)[7]==winner;
        } else
            won=sub_03fbdd0(g_15d5d40);
        if (won)
            IncrementDcNetStat(list,t,nullptr,0x13944383,1,nullptr,1);
    }
}

// @func 0x003c9fa0
void sub_03c9fa0(U8* p,bool keep)
{
    sub_03ca160(p+0x68);
    if (keep)
        memcpy(p+0x3f78,p+0x68,0x3f10);
    else
        sub_03c9480(p+0x3f78);
}

// @func 0x003ca420
void sub_03ca420(void* p)
{
    auto* list=(U8*)p+0x3f78;
    Unk_BitStream stream;
    stream.sub_0bfe1b0(at<void*>(p,0x7e88),0x2000);
    sub_03ca650(list,&stream);
    char path[256];
    sprintf(path,"games/%s",(char*)list+0x46);
    for (int i=0;i<9;++i) {
        auto* buffer=at<char*>(p,0x7e88);
        if (sub_09900f0(g_1512a58+0x218,path,buffer,stream.sub_0bfe260())>0)
            break;
    }
    char message[256]="game-add ";
    strcat(message,(char*)list+0x46);
    for (U32 i=0;i<at<U32>(list,0);++i) {
        strcat(message," ");
        strcat(message,(char*)row(list,i)+0x18);
    }
    strcat(message,"\n");
    Unk_9a7fb0 connection;
    auto* config=sub_00fad40(&g_15247e8);
    auto* server=at<Unk_FacebookServer*>(at<void*>(config,0xb8),8);
    if (!connection.sub_09a8900(server->host,server->port,"gamelist-server")) {
        connection.sub_09a8f60(message,strlen(message));
        connection.sub_09a8fb0(message);
    }
    connection.sub_09a82f0();
}

// @func 0x003c96f0
void sub_03c96f0(void* list)
{
    if (at<U32>(list,0)) {
        float dt=at<float>(g_156a480,0xa8);
        for (U32 i=0;i<at<U32>(list,0);++i) {
            auto* r=row(list,i);
            auto* t=sub_03f1850(g_15d5d40,at<U32>(r,0));
            if (t) {
                if (sub_0388b70(t))
                    at<float>(r,20)+=dt;
                // The shared declaration has void here. 0x3c9775 tests AL.
                using Predicate=bool(*)(Unk_NetPlayerTracker*);
                if ((*(Predicate**)t)[2](t))
                    r[8]=1;
            }
            if (!t || at<U8>(t,0x504)) {
                r[9]=1;
                at<U32>(r,0)=0;
            } else
                r[9]=0;
        }
    }
    sub_03cbfd0(list);
    if (!g_151f734[0xce])
        return;
    sub_0c84610(2);
    sub_0c84640("=== Net Stats ===\n");
    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* t=sub_03f1850(g_15d5d40,at<U32>(row(list,i),0));
        if (!t)
            continue;
        sub_0c84610(2);
        sub_0c84640("=== Player %s ===\n",(char*)t+0xe0);
        auto* p=score(list,i);
        sub_0c84610(2);
        sub_0c84640("%-16s = %i\n","total score",at<I32>(p,4));
        sub_0c84610(2);
        sub_0c84640("%-16s = %i\n","total score lost",at<I32>(p,8));
        sub_0c84610(2);
        sub_0c84640("%-16s = %i\n","round score",at<I32>(p,20));
        sub_0c84610(2);
        sub_0c84640("%-16s = %i\n","round score lost",at<I32>(p,24));
        for (int j=0;j<p[0x20];++j) {
            sub_0c84610(2);
            sub_03ff1a0();
            sub_0c84640("%-16s = %i\n","",at<U16>(p,0x9a+2*j));
        }
        for (int j=0;j<p[0x18a];++j) {
            sub_0c84610(2);
            sub_03ff280();
            sub_0c84640("%-16s = %i\n","",at<U16>(p,0x1cc+2*j));
        }
    }
    sub_0c84610(2);
    sub_0c84640("=== Net Stats ===\n");
}

// @func 0x003cc620
U8* sub_03cc620(U8* dst,U8* src)
{
    dst[1]|=src[1];
    for (int offset=4;offset<=28;offset+=4)
        at<U32>(dst,offset)+=at<U32>(src,offset);
    // 0x3cc68d searches with the second array even in the first loop.
    // Both loops compare the count against 120, including the shorter array.
    for (int i=0;i<src[0x20];++i) {
        int j=0;
        while (j<dst[0x20] && dst[0x21+j]!=src[0x18b+i])
            ++j;
        if (j<dst[0x20])
            at<U16>(dst,0x9a+2*j)+=at<U16>(src,0x9a+2*i);
        else {
            RECON_ASSERTF(dst[0x20]<120,"m_numDcNetStats < kMaxDcNetStats",
                          STATS_FILE,"Add",0x863,"NetStatTally::Add - too many net stats\n");
            j=dst[0x20];
            if (j<120) {
                dst[0x21+j]=src[0x21+i];
                at<U16>(dst,0x9a+2*j)=at<U16>(src,0x9a+2*i);
                dst[0x20]=j+1;
            }
        }
    }
    for (int i=0;i<src[0x18a];++i) {
        int j=0;
        while (j<dst[0x18a] && dst[0x18b+j]!=src[0x18b+i])
            ++j;
        if (j<dst[0x18a])
            at<U16>(dst,0x1cc+2*j)+=at<U16>(src,0x1cc+2*i);
        else {
            RECON_ASSERTF(dst[0x18a]<120,"m_numDcNetKillStats < kMaxDcNetStats",
                          STATS_FILE,"Add",0x87c,"NetStatTally::Add - too many net kill stats\n");
            j=dst[0x18a];
            if (j<120) {
                dst[0x18b+j]=src[0x18b+i];
                at<U16>(dst,0x1cc+2*j)=at<U16>(src,0x1cc+2*i);
                dst[0x18a]=j+1;
            }
        }
    }
    return dst;
}

// @func 0x003cc8b0
I32 sub_03cc8b0(U8* a,U8* b)
{
    if (a[1]!=b[1])
        return a[1]>b[1] ? -1 : 1;
    if (at<I32>(a,4)!=at<I32>(b,4))
        return at<I32>(a,4)>at<I32>(b,4) ? -1 : 1;
    {
        I32 x=sub_03d06c0(a,0x5c8274db);
        if (x>sub_03d06c0(b,0x5c8274db))
            return -1;
    }
    {
        I32 x=sub_03d06c0(a,0x5c8274db);
        if (x<sub_03d06c0(b,0x5c8274db))
            return 1;
    }
    {
        I32 x=sub_03d06c0(a,0x5c494554);
        if (x>sub_03d06c0(b,0x5c494554))
            return -1;
    }
    {
        I32 x=sub_03d06c0(a,0x5c494554);
        if (x<sub_03d06c0(b,0x5c494554))
            return 1;
    }
    {
        I32 x=sub_03d06c0(a,0x230015b3);
        if (x<sub_03d06c0(b,0x230015b3))
            return -1;
    }
    {
        I32 x=sub_03d06c0(a,0x230015b3);
        if (x>sub_03d06c0(b,0x230015b3))
            return 1;
    }
    return (uintptr_t)a<(uintptr_t)b ? -1 : 1;
}

static inline void swapTally(U8*& a,U8*& b)
{
    auto* tmp=a;
    a=b;
    b=tmp;
}

// @func 0x003d11b0
void sub_03d11b0(U8** arr,I32 n,I32 (*compare)(U8*,U8*),I32* stack,U32 capacity)
{
    I32 low=0,high=n-1,depth=0;
    for (;;) {
        if (high-low<7) {
            for (I32 i=low+1;i<=high;++i) {
                auto* item=arr[i];
                I32 j=i;
                while (j>0 && compare(arr[j-1],item)>0) {
                    arr[j]=arr[j-1];
                    --j;
                }
                arr[j]=item;
            }
            if (!depth)
                return;
            high=stack[depth];
            low=stack[depth-1];
            depth-=2;
            continue;
        }
        swapTally(arr[(low+high)>>1],arr[low+1]);
        if (compare(arr[low],arr[high])>0)
            swapTally(arr[low],arr[high]);
        if (compare(arr[low+1],arr[high])>0)
            swapTally(arr[low+1],arr[high]);
        if (compare(arr[low],arr[low+1])>0)
            swapTally(arr[low],arr[low+1]);
        auto* pivot=arr[low+1];
        I32 i=low+1,j=high;
        for (;;) {
            do { ++i; } while (i<=j && compare(arr[i],pivot)<0);
            do { --j; } while (j>=i && compare(arr[j],pivot)>0);
            if (j<i)
                break;
            swapTally(arr[i],arr[j]);
        }
        arr[low+1]=arr[j];
        arr[j]=pivot;
        depth+=2;
        RECON_ASSERT(depth<=(I32)capacity,"jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if (high-i+1>=j-low) {
            stack[depth]=high;
            stack[depth-1]=i;
            high=j-1;
        } else {
            stack[depth]=j-1;
            stack[depth-1]=low;
            low=i;
        }
    }
}

// @func 0x003cbfd0
void sub_03cbfd0(void* list)
{
    I32 teams=sub_03ee440(g_15d5d40);
    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* r=row(list,i);
        RECON_ASSERT(r[7]<2,"player.m_team < NetInfo::kMaxNetTeams",STATS_FILE,"UpdateTeamTallies",0x3e6);
        U8* s=score(list,i);
        U8 wasActive=s[1];
        auto* t=sub_03f1850(g_15d5d40,at<U32>(r,0));
        s[1]=t && t->vf_20(false);
        if (wasActive && !s[1]) {
            sub_03cc620(team(list,r[7]),s);
            sub_03cbfc0(s);
        }
    }
    memset(total(list,0),0,0x498);
    for (U32 i=0;i<at<U32>(list,0);++i)
        sub_03cc620(total(list,row(list,i)[7]),score(list,i));
    for (I32 i=0;i<teams;++i)
        sub_03cc620(total(list,i),team(list,i));
    U32 n=at<U32>(list,0);
    for (U32 i=0;i<n;++i)
        score(list,i)[0]=0;
    U8* records[8];
    n=at<U32>(list,0);
    for (U32 i=0;i<n;++i)
        records[i]=score(list,i);
    if (n>=2) {
        ScopedTempAllocator temp("",0,"");
        auto* stack=new I32[n*2ull];
        sub_03d11b0(records,n,sub_03cc8b0,stack,n*8);
    }
    for (I32 i=0;i<(I32)n;++i)
        records[i][0]=i+1;
}

static void eventPlayers(void* list,const Event& e,U32& a,U32& b)
{
    a=b=~0u;
    for (U32 j=0;j<at<U32>(list,0);++j) {
        U32 id=at<U32>(row(list,j),0);
        if (id==e.source)
            a=j;
        if (id==e.target)
            b=j;
    }
}

static void statText(Unk_BitStream* stream,U8* text,int bits)
{
    int len=(int)strlen((char*)text);
    if (len>(1<<bits))
        len=1<<bits;
    stream->sub_0bfe4b0(len,bits,true);
    stream->sub_0bff2f0(text,len*8);
}

static U32 mostFrequent(U32* values,int stride)
{
    U32 index=~0u,best=0;
    for (U32 i=0;i<8;++i)
        if (values[i*stride]>best) {
            best=values[i*stride];
            index=i;
        }
    return index;
}

// @func 0x003ca650
void sub_03ca650(U8* list,Unk_BitStream* bs)
{
    U32 pairs[64]={};
    for (U32 i=0;i<count(list);++i) {
        auto& e=event(list,i);
        if (e.b<0)
            continue;
        U32 a,b;
        eventPlayers(list,e,a,b);
        if ((a|b)<8)
            ++pairs[a*8+b];
    }
    bs->sub_0bfe8b0(0x7001);
    statText(bs,list+0x46,7);
    bs->sub_0bfeb40(at<U32>(list,0xc8));
    bs->sub_0bfeb40(at<U32>(list,0xcc));
    statText(bs,list+0x86,6);
    bs->sub_0bfe4b0(at<U16>(list,4),5,true);
    bs->sub_0bfe6b0(sub_03fbe50());
    bs->sub_0bfe6b0(!list[0xd0]);
    bs->sub_0bfe8b0((I32)(now()-at<float>(g_15c3b60,4)));
    bs->sub_0bfe770((U8)g_15c3814);
    auto* config=sub_03fb450(g_15d5d40,sub_03fb380(g_15d5d40));
    bs->sub_0bfe770(config ? config[0x50] : 0xff);

    for (U32 i=0;i<at<U32>(list,0);++i) {
        auto* r=row(list,(I32)i);
        auto* s=score(list,(I32)i);
        auto* first=(U32*)sub_04037a0(g_15dd368,(int8_t)r[4]);
        U32 a=first ? *first : 0;
        auto* second=(U32*)sub_04037a0(g_15dd368,(int8_t)r[5]);
        U32 b=second ? *second : 0;
        auto* entry=(const U32*)sub_03fce00(g_15d5d40,r[6]);
        U32 c=entry ? *entry : 0;
        bs->sub_0bfe6b0(true);
        statText(bs,r+0x18,6);
        bs->sub_0bfe4b0(i,4,true);
        bs->sub_0c00d40(a);
        bs->sub_0c00d40(b);
        bs->sub_0bfe4b0(c,8,true);
        for (int j=7;j<=10;++j)
            bs->sub_0bfe4b0(r[j],1,true);
        bs->sub_0bfeb40(at<U32>(r,16));
        for (int j=0;j<7;++j) {
            bs->sub_0bfedb0(at<I32>(r,0x80+4*j));
            bs->sub_0bfeb40(at<U32>(r,0x9c+4*j));
            bs->sub_0bfeb40(at<U32>(r,0xb8+4*j));
        }
        bs->sub_0bfedb0(at<I32>(s,4));
        bs->sub_0bfedb0(at<I32>(s,8));
        bs->sub_0bfedb0(at<I32>(s,20));
        bs->sub_0bfedb0(at<I32>(s,24));
        bs->sub_0bfedb0(at<I32>(s,28));
        bs->sub_0bfe770(s[0x20]);
        for (int j=0;j<s[0x20];++j) {
            bs->sub_0bfe770(s[0x21+j]);
            bs->sub_0bfe8b0(at<U16>(s,0x9a+2*j));
        }
        bs->sub_0bfe770(s[0x18a]);
        for (int j=0;j<s[0x18a];++j) {
            // 0x3cad60 uses the first index array again.
            bs->sub_0bfe770(s[0x21+j]);
            bs->sub_0bfe8b0(at<U16>(s,0x1cc+2*j));
        }
        bs->sub_0bfe4b0(i<8 ? mostFrequent(pairs+8*i,1) : ~0u,4,false);
        bs->sub_0bfe4b0(i<8 ? mostFrequent(pairs+i,8) : ~0u,4,false);
        bs->sub_0bfe4b0(r[9] ? 0 : at<U32>(s,12),17,true);
        bs->sub_0bfe4b0(r[9] ? 0 : at<U32>(s,16),17,true);
        bs->sub_0bfe4b0(sub_03cb5a0(at<float>(r,0x78)),8,true);
    }
    U32 visible=0;
    for (U32 i=0;i<count(list);++i)
        visible+=event(list,i).b>=0;
    U32 start=at<U32>(g_15dee08,0x34);
    bs->sub_0bfe4b0(visible,9,true);
    for (U32 i=0;i<count(list);++i) {
        auto& e=event(list,i);
        if (e.b<0)
            continue;
        U32 a,b;
        eventPlayers(list,e,a,b);
        U32 seconds=(I64)floorf((float)(I32)(e.time-start)/300.0f);
        bs->sub_0bfe4b0(e.kind,3,true);
        bs->sub_0bfe4b0(seconds>=4095 ? 4095 : seconds,12,true);
        bs->sub_0bfe4b0(a,4,false);
        bs->sub_0bfe4b0(b,4,false);
        bs->sub_0bfe4b0(e.index,6,false);
        bs->sub_0bfe9f0(at<I16>(&e,14));
        bs->sub_0bfe9f0(at<I16>(&e,18));
    }
}

static Unk_ProcessHandle trackerHandle(Unk_NetPlayerTracker* t)
{
    return Unk_NetHandleOf(Unk_ProcessFromHandle(t->field_08,t->field_10));
}

static I32 scaledPoints(I32 points,float scale)
{
    I32 value=(I32)floorf((float)points*scale);
    I32 remainder=value%5;
    return remainder>0 ? value+5-remainder : value;
}

// @func 0x003cf850
I32 sub_03cf850(void* def,I32 amount,void* rule,Unk_NetPlayerTracker* t,U8* record,bool suppress)
{
    auto* factor=(Unk_NetFactor*)((U8*)t+0x6cc);
    if (at<float>(rule,12)>0.0f) {
        sub_0380ae0(factor,at<float>(rule,12));
        float old=at<float>(t,0x6d8);
        float value=sub_0380ad0(factor);
        at<float>(t,0x6d8)=old>value ? old : value;
    }
    I32 bonus=suppress ? 0 : (I32)(amount*at<U32>(rule,8));
    I32 base=(I32)(amount*at<U32>(rule,4));
    if (!base)
        return 0;
    float first=g_151dbf8.sub_038d490(0xa7695439,trackerHandle(t),1.0f,nullptr);
    if (sub_0395590(g_159b218) && sub_039ba10(g_159b218) &&
        at<U8>(sub_039ba10(g_159b218),0x4c) && sub_0418450(g_15dee08))
        first+=0.1f;
    U32 key=at<U32>(def,0);
    float second=g_151dbf8.sub_038d730(0x381f229c,key,trackerHandle(t),1.0f,nullptr);
    float peak=sub_0380ad0(factor);
    float scale=at<U8>(rule,17) ? 1.0f : second*first*peak;
    float third=g_151dbf8.sub_038d490(0x839e8cf4,trackerHandle(t),1.0f,nullptr);
    base=(I32)((float)base*third);
    I32 points=scaledPoints(base,scale)+scaledPoints(bonus,scale);
    if (t->vf_18()) {
        auto* hud=(Unk_GameHud*)(g_1512a10+at<U32>(t,0x1e4)*0x5f0ull);
        sub_06129a0(hud,at<U32>(def,4),base,bonus,points);
        alignas(16) U8 spawn[0x220];
        sub_07033f0(spawn,0x120fcc0f,0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)spawn,nullptr);
        GiveInGameStoreCurrency(g_15dd368,at<U32>(t,0x1e4),points);
    }
    if (!at<U8>(rule,16)) {
        at<U32>(record,4)+=points;
        at<U32>(record,20)+=points;
    }
    return points;
}

static Process* statActor(Unk_NetPlayerTracker* t)
{
    using Predicate=bool(*)(Unk_NetPlayerTracker*);
    if (t && (*(Predicate**)t)[7](t))
        return Unk_ProcessFromHandle(t->field_08,t->field_10);
    return nullptr;
}

static void notifyActor(Process* actor,U32 id)
{
    FactEntry entries[16];
    FactDictionary args={entries,16,0};
    Unk_BoxedValue value={id,0,3};
    FactEntry entry(0x12010b42,value);
    sub_0007480(&args,&entry);
    sub_0017270(g_1565d90,0x59eb2854,(Character*)actor,&args,&g_16207d0,nullptr);
}

static inline int screenCount()
{
    return at<U8>(g_156a488,0x2ea1) ? 1 : 2;
}

// @func 0x003cdb60
void IncrementDcNetStat(void* list,Unk_NetPlayerTracker* t,void* other,StringId32 id,I32 amount,
                         const Unk_ProcessFrames*,I32 suppress)
{
    I32 index=sub_03cc580(list,t->vf_00());
    if (index<0 || (U32)index>=at<U32>(list,0))
        return;
    auto* array=(const Table*)sub_03ff1a0();
    auto* rewards=(const Table*)sub_03ff1b0(g_15d5d40);
    RECON_ASSERT(array,"pArray",STATS_FILE,"IncrementDcNetStat",0x711);
    RECON_ASSERT(rewards,"pRewardArray",STATS_FILE,"IncrementDcNetStat",0x712);
    I32 key=0;
    for (;key<array->count && key<120;++key)
        if (at<U32>(array->entries,8*key)==id)
            break;
    if (key>=array->count || key==120)
        return;
    U8* def=array->entries+8*key;
    U8* reward=nullptr;
    for (I32 i=0;i<rewards->count;++i) {
        auto* entry=rewards->entries+20ll*i;
        if (at<U32>(entry,0)==id) {
            reward=entry;
            break;
        }
    }
    if (!def)
        return;
    auto* s=score(list,index);
    I32 slot=0;
    while (slot<s[0x20] && s[0x21+slot]!=key)
        ++slot;
    if (slot==s[0x20]) {
        if (slot>=120) {
            RECON_ASSERTF(false,"false",STATS_FILE,"IncrementDcNetStat",0x73b,
                          "NetStatGame::IncrementDcNetStat - too many net stats\n");
            return;
        }
        ++s[0x20];
        s[0x21+slot]=key;
    }
    auto& value=at<U16>(s,0x9a+2*slot);
    value+=amount;
    if (t->vf_18() && sub_03f0420(g_15d5d40))
        sub_039b740(g_159b218,id,amount);
    if (auto* actor=statActor(t))
        notifyActor(actor,id);
    g_15686f0.sub_0030ea0(id,value);
    if (!reward)
        return;
    I32 old=sub_03fef10(g_15d5d40,t->vf_00());
    I32 points=sub_03cf850(def,amount,reward,t,s,(U8)suppress);
    if (!points)
        return;
    if ((sub_03feeb0(g_15d5d40)|1)==1) {
        sub_03cbfd0(list);
        if (sub_03fef10(g_15d5d40,t->vf_00())>old) {
            for (int i=0;i<screenCount();++i) {
                sub_0400a50(g_15dd210+i*0x58,0,1,0);
                sub_0612c80((Unk_GameHud*)(g_15ff120+i*0x5f0),t->vf_00());
                alignas(16) U8 spawn[0x220];
                sub_07033f0(spawn,0x26d333d0,0);
                sub_0a80bb0((Unk_ProcessSpawnInfo*)spawn,nullptr);
            }
        }
        for (int i=0;i<screenCount();++i)
            sub_0612c60((Unk_GameHud*)(g_15ff120+i*0x5f0),t->vf_00());
    }
    if (other) {
        auto* r=sub_03cdaf0(list,(Unk_NetPlayerTracker*)other);
        at<U32>(r,8)+=points;
        at<U32>(r,24)+=points;
    }
}

static float statDistance(void* d)
{
    float x=at<float>(d,32)-at<float>(d,16);
    float y=at<float>(d,36)-at<float>(d,20);
    float z=at<float>(d,40)-at<float>(d,24);
    float sq=z*z+(x*x+y*y);
    using Vec=float __attribute__((vector_size(16)));
    float inv=__builtin_ia32_rsqrtps(Vec{sq,sq,sq,sq})[0];
    float refined=inv+(inv*0.5f)*(0.0f-(inv*inv*sq-1.0f));
    return sq>=1.17549435e-38f ? sq*refined : 0.0f;
}

static U8* lastReward(const Table* rewards,U32 key)
{
    U8* selected=nullptr;
    for (I32 i=0;i<rewards->count;++i)
        if (at<U32>(rewards->entries,20ll*i)==key)
            selected=rewards->entries+20ll*i;
    return selected;
}

// @func 0x003ce2c0
bool sub_03ce2c0(void* list,Unk_NetPlayerTracker* t,Unk_NetPlayerTracker* b,void* d,bool assist)
{
    auto* s=(U8*)sub_03cdaf0(list,t);
    auto* other=sub_03cdaf0(list,b);
    float distance=statDistance(d);
    U32 original=at<U32>(d,0x54);
    U32 flags=((original>>2)&1u)|(assist ? 2 : 0);
    flags|=((original>>2)&12)^4;
    auto* array=(const Table*)sub_03ff280();
    auto* rewards=(const Table*)sub_03ff290(g_15d5d40,at<U32>(d,0x54)&2);
    RECON_ASSERT(array,"pArray",STATS_FILE,"IncrementNetKillStats",0x663);
    RECON_ASSERT(rewards,"pRewardArray",STATS_FILE,"IncrementNetKillStats",0x664);
    bool suppress=at<U32>(d,0x54)&16;
    auto* actor=statActor(t);
    bool matched=false;
    for (I32 i=0;i<array->count;++i) {
        auto* rule=array->entries+i*40ll;
        if (!sub_03cf700(rule,flags,d,distance) || !sub_03cf790(s,i))
            continue;
        U32 key=at<U32>(rule,0);
        if (t->vf_18() && sub_03f0420(g_15d5d40))
            sub_039b740(g_159b218,key,1);
        if (actor)
            notifyActor(actor,at<U32>(rule,0));
        auto* reward=lastReward(rewards,key);
        if (reward) {
            I32 points=sub_03cf850(rule,1,reward,t,s,suppress);
            matched=true;
            if (b && points>0) {
                at<U32>(other,8)+=points;
                at<U32>(other,24)+=points;
            }
        }
    }
    return matched;
}

// @func 0x003ceae0
bool sub_03ceae0(void* list,I32 teamIndex,void* d)
{
    U8* s=(U8*)sub_03cfd30(list,teamIndex);
    float distance=statDistance(d);
    U32 flags=(at<U32>(d,0x54)>>2)&1;
    auto* array=(const Table*)sub_03ff280();
    auto* rewards=(const Table*)sub_03ff290(g_15d5d40,at<U32>(d,0x54)&2);
    bool matched=false;
    for (I32 i=0;i<array->count;++i) {
        auto* rule=array->entries+i*40ll;
        if (!sub_03cf700(rule,flags,d,distance) || !sub_03cf790(s,i))
            continue;
        auto* reward=lastReward(rewards,at<U32>(rule,0));
        if (reward) {
            U32 points=at<U32>(reward,4);
            matched=true;
            if (points) {
                at<U32>(s,4)+=points;
                at<U32>(s,20)+=points;
            }
        }
    }
    return matched;
}

static void updateScreens(void* list,Unk_NetPlayerTracker* t,Unk_NetPlayerTracker* b,void* d,bool assist)
{
    bool matched=sub_03ce2c0(list,t,b,d,assist);
    I32 modeId=sub_03feeb0(g_15d5d40);
    if (matched && (modeId|1)==1) {
        for (int i=0;i<screenCount();++i)
            sub_0612c60((Unk_GameHud*)(g_15ff120+i*0x5f0),at<U32>(d,assist ? 0x50 : 0x30));
    }
}

static I32 handleTeam(const Unk_ProcessHandle* p)
{
    return *(const I32*)((const U8*)p+16);
}

// @func 0x003cd1d0
void sub_03cd1d0(void* list,void* d)
{
    if (!sub_03ee260(g_15d5d40))
        return;
    auto& n=at<U32>(list,0x5e4);
    // 0x3cd220 omits source slots 62 and 63, even with 64 entries.
    for (I32 i=(I32)(n-1);i>=0;--i)
        if (i<62)
            event(list,i+1)=event(list,i);
    auto& latest=event(list,0);
    latest.kind=0;
    U32 flags=at<U32>(d,0x54);
    latest.source=(flags&1) ? at<U32>(d,0x30) : 0;
    latest.target=(flags&2) ? at<U32>(d,0x34) : 0;
    latest.time=at<I32>(d,0);
    latest.index=sub_03eb250(g_15d5d40,at<U32>(d,0x38));
    for (int i=0;i<3;++i)
        at<I16>(&latest,14+2*i)=(I32)(at<float>(d,32+4*i)*16.0f);
    latest.a=latest.b=-1;
    if (at<U32>(d,0x5c)==2)
        latest.kind=3;
    else if (at<U32>(d,0x54)&4)
        latest.kind=1;
    if (n<64)
        ++n;
    auto* a=(at<U32>(d,0x54)&1) ? sub_03f1850(g_15d5d40,at<U32>(d,0x30)) : nullptr;
    auto* b=(at<U32>(d,0x54)&2) ? sub_03f1850(g_15d5d40,at<U32>(d,0x34)) : nullptr;
    auto* x=(at<U32>(d,0x54)&1) ? nullptr : sub_03f5870(g_15d5d40,at<U32>(d,0x30));
    auto* y=(at<U32>(d,0x54)&2) ? nullptr : sub_03f5870(g_15d5d40,at<U32>(d,0x34));
    if (a)
        a->vf_00();
    if (b)
        b->vf_00();
    if (a)
        latest.a=a->field_214;
    if (b) {
        latest.b=b->field_214;
        if (a==b)
            award(list,a,nullptr,0xcbabffb8);
    }
    if (a && (!b || a->field_214!=b->field_214) && (!y || a->field_214!=handleTeam(y))) {
        award(list,a,nullptr,0x5c8274db);
        if (b && a->vf_18())
            at<U32>(b,0x4c8+4ull*at<U32>(a,0x1e4))=1;
        updateScreens(list,a,b,d,false);
        if (y && a->vf_18() && sub_03f0420(g_15d5d40)) {
            auto* p=(U8*)g_15c1f80+at<U32>(a,0x1e4)*0xf170ull;
            ++at<U32>(sub_03a6f50(p),0x384);
        }
    }
    if (x) {
        I32 side=handleTeam(x);
        if (side!=-1 && (!b || side!=b->field_214) && (!y || side!=handleTeam(y)))
            sub_03ceae0(list,side,d);
    }
    if (at<U32>(d,0x50))
        if (auto* t=sub_03f1850(g_15d5d40,at<U32>(d,0x50)))
            updateScreens(list,t,b,d,true);
    if (a) {
        bool opposed=b && a->field_214!=b->field_214;
        if (opposed || (y && a->field_214!=handleTeam(y))) {
            sub_03cee70(list,a,b,d);
            sub_03cef10(list,a,b,d);
            sub_03cf080(list,a,b,d);
            if (opposed) {
                sub_03cf190(list,a,b,d);
                sub_03cf230(list,a,b,d);
                sub_03cf320(list,a,b);
                sub_03cf4b0(list,a,b);
            }
        }
    }
    if ((a && a->vf_18()) || (b && b->vf_18()))
        sub_03cf5b0(list,a,b,d);
    sub_03cbfd0(list);
}
