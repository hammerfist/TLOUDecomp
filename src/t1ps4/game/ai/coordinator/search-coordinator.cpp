#include <math.h>
// TU 235, game/ai/coordinator, 0x1d6d90..0x1dda00, 75 functions. pending4.

#include "unk/ai-search-coord-235.h"
using namespace Search235;

static void releaseBuffer235(Group* g)
{
    auto& buffer=at<void*>(g,0x6ce0);
    if(buffer){
        ::operator delete(buffer);
        buffer=nullptr;
    }
}

// @func 0x001d7490
void sub_01d7490(Group* g)
{
    at<void*>(g,0)=g_1495310+16;
    releaseBuffer235(g);
    searchFact(false);
    sub_085b310(map(g));
    base(g)->Coordinator::~Coordinator();
}

// @func 0x001d7530
void sub_01d7530(Group* g)
{
    sub_01d7490(g);
    ::operator delete(g);
}

// @func 0x001d7640
void sub_01d7640(Group* g)
{
    at<V>(g,0x5170).m=at<V>(g,0x5190).m=_mm_setzero_ps();
    at<I32>(g,0x5180)=at<I32>(g,0x51a0)=at<I32>(g,0x51a4)=none;
    clear(g,0x51a8);
    at<I32>(g,0x51b8)=at<I32>(g,0x51bc)=at<I32>(g,0x51c0)=none;
    at<I32>(g,0x6cdc)=0;
    at<U16>(g,0x6ce8)&=0xf03b;
    at<I32>(g,0x6ccc)=none;
    at<I32>(g,0x6a2c)=0;
    sub_01edad0(g);
    sub_01f34c0(g);
    sub_01f5270(g);
    sub_01f4a10(g);
    sub_01f5a60(g);
    sub_01f6520(g);
    sub_01f3690(g);
    at<I32>(g,0x6cbc)=at<I32>(g,0x6cc0)=0;
    at<I32>(g,0x6cc4)=none;
    sub_085b310(map(g));
    searchFact(false);
}
static void reset235(Group* g,bool init)
{
    at<U32>(g,0x51c4)=0x12345678;
    at<U32>(g,0x5168)=0x12345678;
    clear(g,0xe0);
    clear(g,0xf0);
    clear(g,0x100);
    at<I32>(g,0x110)=none;
    at<U8>(g,0x6ce8)&=0xfc;
    clear(g,0x4a40);
    at<I32>(g,0x4a38)=none;
    at<U32>(g,0x114)=at<U32>(g,0x118)=0;
    sub_085b2d0(map(g));
    at<I32>(g,0x4a30)=-1;
    if(init)sub_023e4a0((U8*)g+0x51c8,128,160);
    sub_01d7640(g);
    at<U8>(g,0x6ce8)&=0xc7;
    if(init)at<void*>(g,0x6ce0)=nullptr;
}

// @func 0x001d7550
void sub_01d7550(Group* g)
{
    base(g)->Coordinator::vf_10();
    reset235(g,true);
}

// @func 0x001d77a0
void sub_01d77a0(Group* g)
{
    base(g)->Coordinator::vf_18();
    reset235(g,false);
}

// @func 0x001d7870
void sub_01d7870(Group* g)
{
    releaseBuffer235(g);
    sub_023e780((U8*)g+0x51c8);
}

// @func 0x001d78b0
void sub_01d78b0(Group* g,I32 state)
{
    if(at<I32>(g,0x6cbc)!=state)at<I32>(g,0x6cbc)=state;
}

// @func 0x001d79b0
Unk_SearchMap* sub_01d79b0(Group* g)
{
    sub_085b410(map(g));
    return map(g);
}

// @func 0x001d8230
void sub_01d8230(Group* g,Character* n){if(n)sub_01f60c0(g,n);}

// @func 0x001d8240
void sub_01d8240(Group* g,Character* n){if(n)sub_01f6290(g,n);}

// @func 0x001d8250
void sub_01d8250(Group* g,Character* n){if(n)sub_01f6e10(g,n);}

// @func 0x001d8260
void sub_01d8260(Group* g,Character* n){if(n)sub_01f6ef0(g,n);}

// @func 0x001d8270
void sub_01d8270(Group*,Character*){}

// @func 0x001d8280
void sub_01d8280(Group* g,Character* n){if(n&&sub_00a4b70(n))sub_01e75b0(g,n);}

// @func 0x001d82c0
void sub_01d82c0(Group* g)
{
    base(g)->Coordinator::vf_28();
    sub_01d8310(g);
    sub_01d8810(g);
    sub_01d8950(g);
    sub_01f2eb0(g);
    sub_01d8ec0(g);
    sub_01d8fb0(g);
}

// @func 0x001d90c0
void sub_01d90c0(void* coord)
{
    Group* g=(Group*)coord;
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    for(U32 i=0;i<count;++i){
        auto n=list[i];
        auto threats=sub_021de90(at<void*>(n,0xf40));
        if(threats->sub_01ffbd0()){
            for(I32 j=0;j<threats->sub_01ffbd0();++j)
                if(auto entity=threats->GetThreat(j))sub_020c1b0(entity,false);
        }else if(n&&GetPlayer(0)){
            V point=at<BoundFrame>(GetPlayer(0),0xd0).GetLocatorWs().m_pos;
            alignas(16) U8 details[64];
            sub_013fc80(details);
            details[4]=0;
            at<I32>(details,8)=0;
            Unk_NpcManagerAccessB access;
            sub_00d10e0(access.m_pMgr,n,0,GetPlayer(0),&point,0,true,details);
        }
    }
    auto& flags=at<U16>(g,0x6ce8);
    if(flags&1)return;
    at<I32>(g,0x51a4)=at<I32>(g,0x51b8)=at<I32>(g,0x51bc)=at<I32>(g,0x51c0)=none;
    flags=(flags&~0x80)|1;
    sub_01edad0(g);
    sub_01d78b0(g,0);
    searchFact(true);
}

// @func 0x001d9540
Unk_SearchMap* sub_01d9540(Group* g){return sub_01d79b0(g);}

// @func 0x001d9570
float sub_01d9570(Group*){return __FLT_MAX__;}

// @func 0x001d96c0
void sub_01d96c0(Group* g)
{
    sub_085c880(sub_01d79b0(g));
    sub_01d96f0(g);
}

// @func 0x001da090
float sub_01da090(Group*)
{
    auto player=sub_01e9930();
    return player?at<float>(player,0x660):-1;
}

// @func 0x001da0c0
V sub_01da0c0(Group*)
{
    auto player=sub_01e9930();
    return player?at<V>(player,0x620):V(_mm_setzero_ps());
}

// @func 0x001da0f0
void* sub_01da0f0(Group*)
{
    auto player=sub_01e9930();
    return player?at<void*>(player,0x670):nullptr;
}

// @func 0x001da110
bool sub_01da110(Group* g){return at<U8>(g,0x6ce8)&2;}


// @func 0x001d79e0 sym=_Z11sub_01d79e0P20Unk_SearchCoordGroupP13Unk_SearchMap
void sub_01d79e0(Group* g,Unk_SearchMap* search)
{
    if(sub_084bc10())return;
    if(auto player=sub_01e9930()){
        auto stamp=at<I32>(player,0x6c8);
        auto mesh=sub_08991b0(&at<NavPolyHandle>(player,0x6c0));
        auto refresh=[&](){
            sub_084bc40(search,at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos);
            sub_01f5730(g,player);
        };
        if(at<U8>(&g_1520754,0x41)){
            auto& delay=at<I32>(g,0x4a30);
            if(delay==0&&mesh&&BuildSearchMap(search,mesh,true))refresh();
            if(delay<=0)delay=2+(sub_0c6f800()&3);
            else --delay;
        }else if(stamp>0&&tick()-stamp<300&&mesh&&!IsNavMeshInList(search,mesh)&&BuildSearchMap(search,mesh,false)){
            refresh();
        }
    }
    sub_085b410(search);
}

// @func 0x001d78c0
void sub_01d78c0(Group* g,Character* n)
{
    base(g)->Coordinator::vf_50(n);
    if(slot<bool>(n,0x6c0))return;
    auto search=sub_01d79b0(g);
    if(members(g).sub_01d4ff0()==1)
        if(auto entity=sub_009c740(n))
            sub_084bc40(search,sub_020b6c0(entity,sub_020cc60(entity)));
    members(g).sub_01d5c20(n,nullptr);
    if(sub_08681a0(n))sub_01d79e0(g,search);
    if(auto knowledge=at<void*>(n,0xf40)){
        auto& index=at<I32>(at<void*>(knowledge,0x118),0xaf0);
        if(index==-1)index=at<I32>(g,0x114)++;
    }
}

// @func 0x001d9330
void sub_01d9330(Group* g,Unk_AiEntity* e)
{
    if(!e)return;
    auto point=[&](){return sub_020b6c0(e,sub_020cc60(e));};
    auto pos=point();
    auto& stamp=at<I32>(g,0x5180);
    if(stamp>=0&&tick()-stamp<=3000){
        Vec d=at<V>(g,0x5170).m-pos.m;
        if(!(UnkV_Dot3P(d,d)[0]>100))return;   // Q14: swapped-pair add order
    }
    at<V>(g,0x5170)=point();
    stamp=tick();
    at<U8>(g,0x6ce8)|=4;
}

static Character* oldest235(Group* g,I32 offset,I32 region=0)
{
    auto search=offset==0xabc?sub_01d79b0(g):nullptr;
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    Character* best=nullptr;
    // Q14: Track the first candidate with a separate flag before comparing frames.
    bool found = false;
    I32 oldest=none;
    for(U32 i=0;i<count;++i){
        auto n=list[i];
        if(search){
            Locator eye;
            ((void(*)(Locator*,Character*))at<void**>(n,0)[0x7f0/8])(&eye,n);
            if(sub_085c7d0(search,eye.m_pos)!=region)continue;
        }
        auto knowledge=at<void*>(n,0xf40);
        if(!knowledge)continue;
        I32 frame=at<I32>(at<void*>(knowledge,0x118),offset);
        if (!found) {
            found = true;
            oldest = frame;
            best = n;
        }
        if (frame < oldest) {
            oldest = frame;
            best = n;
        }
    }
    return best;
}

// @func 0x001d9420
Character* sub_01d9420(Group* g,I32 region){return oldest235(g,0xabc,region);}

// @func 0x001da120
Character* sub_01da120(Group* g){return oldest235(g,0xac0);}

// @func 0x001da1b0
Character* sub_01da1b0(Group* g){return oldest235(g,0xac4);}

// @func 0x001da480
void sub_01da480(Group* g)
{
    if(auto n=sub_01da120(g)){
        // Q14: Read both handle fields before updating the selected member.
        at<Unk_ProcessHandle>(g, 0xe0) = Unk_ProcessHandle{n->m_pHandle, n->field_8c};
    }
}

// @func 0x001d8ec0
void sub_01d8ec0(Group* g)
{
    auto n=sub_01da1b0(g);
    if(!n)return;
    auto env=sub_00c2b50(n);
    if(!env)return;
    auto state=at<void*>(at<void*>(n,0xf40),0x118);
    sub_0217eb0(env,n);
    Unk_ProcessHandle who={n->m_pHandle,n->field_8c};
    at<Unk_ProcessHandle>(g,0xf0)=who;
    at<I32>(state,0xac4)=tick();
}

// @func 0x001d9580
bool sub_01d9580(const V* a,const V* b,const V* c,const V* d,V* point)
{
    auto cross=[](Vec u,Vec v){return u[0]*v[2]-u[2]*v[0];};
    Vec ab=b->m-a->m,cd=d->m-c->m,ac=c->m-a->m;
    float det=cross(ab,cd);
    if(det<.0001f&&det>-.0001f)return false;
    float t=cross(ac,cd)/det;
    if(t<0||t>1)return false;
    float s=cross(ac,ab)/det;
    if(s<0||s>1)return false;
    point->m=a->m+ab*_mm_set1_ps(t);
    return true;
}

// @func 0x001db9a0
Process* sub_01db9a0(Group* g,Character* n)
{
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    for(U32 i=0;i<count;++i)
        if(list[i]&&list[i]!=n&&sub_01dba30(g,n,list[i]))return list[i];
    return nullptr;
}

// @func 0x001dca20
bool sub_01dca20(Group* g,Character* n,void* path)
{
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    for(U32 i=0;i<count;++i)
        if(list[i]&&list[i]!=n&&sub_01dc640(g,path,list[i]))return true;
    return false;
}

// @func 0x001dca90
void sub_01dca90(Group* g,void* out)
{
    auto& used=at<I32>(out,0);
    used=0;
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    for(U32 i=0;i<count;++i){
        auto n=list[i];
        if(!n||!sub_00c2c70(n))continue;
        auto planner=at<Unk_SearchPathPlanner*>(at<void*>(n,0xf40),0x120);
        if(!sub_0220ad0(planner))continue;
        (&at<void*>(out,8))[used++]=GetBestTranslatedSearchGraphPath(planner);
        RECON_ASSERT(used>=0&&used<=16,"m_npcCount >= 0 && m_npcCount <= kMaxNpcCount",
            ".\\game/ai/knowledge/search-path-planner.h","AddSingleNpcPath",0x13f);
    }
}


// @func 0x001dcb70
void sub_01dcb70(Group* g,I32 state)
{
    at<I32>(g,0x6cc0)=state;
    at<I32>(g,0x6cc4)=tick();
}

// @func 0x001dcba0
const char* sub_01dcba0(I32 state)
{
    static const char* const names[]={"none","start","check-graph-and-regroup","random-search","count"};
    return state>=0&&state<5?names[state]:"???";
}

// @func 0x001dcbc0
void sub_01dcbc0(Group* g){sub_01dcb70(g,1);}

// @func 0x001dcbf0
void sub_01dcbf0(Group* g)
{
    auto& delay=at<I32>(g,0x6cd8);
    if(delay>=0){
        --delay;
        return;
    }
    auto& flags=at<U16>(g,0x6ce8);
    if(!(flags&64)&&sub_01e6670(g))flags|=64;
    if(!(flags&64))return;
    I32 mode=at<I32>(g,0x6cdc);
    if(mode==1){
        if(!sub_01e6610(g,0xfc9adae6))sub_01dcb70(g,2);
    }else if((mode==2&&!at<I32>(g,0x6cc0))||(!mode&&!(flags&0x800))){
        sub_01dcb70(g,2);
    }
}

// @func 0x001dcca0
void sub_01dcca0(Group* g)
{
    sub_01ed950(g);
    sub_01edb80(g);
    sub_01f68a0(g);
    sub_01f73f0(g);
    sub_01f8760(g);
    sub_01fb060(g);
    sub_01fb460(g);
    sub_01fc120(g);
}

// @func 0x001dccf0
void sub_01dccf0(Group*){}

// @func 0x001dcd00
void sub_01dcd00(Group* g,I32 previous){if(previous==2)sub_01edad0(g);}

// @func 0x001dcdd0
void sub_01dcdd0(Group*){}

// @func 0x001dcde0
void sub_01dcde0(Group* g)
{
    sub_01f3470(g,true,false);
    at<U8>(g,0x6ce8)&=~64;
    at<I32>(g,0x6cd8)=1;
    at<I32>(g,0x6cdc)=0;   // one qword store of 1 covers the delay and the mode
    at<I32>(g,0x6ccc)=tick();
}

// @func 0x001dce30
void sub_01dce30(Group* g)
{
    bool found=sub_01f30e0(g,true);
    at<I32>(g,0x6cd0)=0;
    if(!found)sub_01dcb70(g,3);
}

// @func 0x001dce80
void sub_01dce80(Group* g)
{
    sub_01f34c0(g);
    sub_01edad0(g);
    sub_01f3690(g);
    sub_01e5e50(g);
}

// @func 0x001dceb0
void sub_01dceb0(Group*){}

// @func 0x001dcec0
void sub_01dcec0(Group*){}

// @func 0x001dced0
void sub_01dced0(Group* g){sub_01edad0(g);}

// @func 0x001dcee0
void sub_01dcee0(Group*){}

// @func 0x001dcd10
void sub_01dcd10(Group* g,I32 state)
{
    switch(state){
    case 1:sub_01dcde0(g);break;
    case 2:sub_01dce30(g);break;
    case 3:sub_01dce80(g);break;
    }
}

// @func 0x001d8fb0
void sub_01d8fb0(Group* g)
{
    if(!(at<U8>(g,0x6ce8)&1))return;
    I32 previous=at<I32>(g,0x6cbc);
    switch(previous){
    case 0:sub_01dcbc0(g);break;
    case 1:sub_01dcbf0(g);break;
    case 2:sub_01dcca0(g);break;
    }
    I32 next=at<I32>(g,0x6cc0);
    if(!next||next==previous)return;
    sub_01dcb70(g,0);
    sub_01dcd00(g,previous);
    sub_01d78b0(g,next);
    sub_01dcd10(g,next);
}

// @func 0x001dcef0
bool sub_01dcef0(Group* g,const V* point,float seconds,float radius,float height)
{
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    for(U32 i=0;i<count;++i){
        auto search=at<Unk_SearchKnowledge*>(at<void*>(list[i],0xf40),0x118);
        if(sub_0229cb0(search,point,seconds,radius,height))return true;
    }
    return false;
}

// @func 0x001dd320
void sub_01dd320(Group* g,Character* n,Unk_AiFrame frame)
{
    Unk_ProcessHandle h;
    h.m_pRec=n?n->m_pHandle:nullptr;
    h.m_id=n?n->field_8c:0;
    at<Unk_ProcessHandle>(g,0x100)=h;
    at<I32>(g,0x110)=frame.m_value;
}

// @func 0x001dd350
bool sub_01dd350(Group* g,Character*,Unk_AiFrame frame)
{
    return frame.m_value>at<I32>(g,0x110);
}

// @func 0x001dd360
bool sub_01dd360(Group* g,Character* n,Unk_AiFrame frame,float seconds)
{
    if(Unk_ProcessFromHandle(at<Unk_ProcessHandle>(g,0x100))!=n)return false;
    I32 stamp=at<I32>(g,0x110);
    if(stamp>0&&frame.m_value-stamp<I32(seconds*300))return true;
    return false;
}

// @func 0x001dd910
void sub_01dd910(Group* g,Character* n)
{
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    V points[8];
    I32 used=0;
    for(U32 i=0;i<count;++i){
        auto other=list[i];
        if(other==n)continue;
        auto state=at<void*>(at<void*>(other,0x600),16);
        if(state&&at<void*>(state,16)==g_167b288)
            points[used++]=at<BoundFrame>(other,0xd0).GetLocatorWs().m_pos;
    }
    sub_01dd450(n,points,used);
}

// @func 0x001dd9d0
void sub_01dd9d0(Group* g,bool enabled)
{
    auto& flags=at<U16>(g,0x6ce8);
    if(bool(flags&2)!=enabled){flags&=~2;flags|=enabled<<1;}
}

// @func 0x001dda00
void sub_01dda00(Group*){}


// @func 0x001d7e40
void sub_01d7e40(Group* g,Character* n)
{
    auto& flags=at<U16>(g,0x6ce8);
    if(!(flags&1))return;
    flags&=0xf77e;
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    bool filter=slot<bool>(g_156a488,0x50);
    U32 id=0;
    if(n&&filter&&sub_009c740(n)&&resolve(sub_009c740(n),0x38))
        id=Unk_ProcessFromHandleNoCheck(sub_009c740(n)->field_38.m_pRec)->field_a8;
    for(U32 i=0;i<count;++i){
        auto member=list[i];
        auto threats=sub_021de90(at<void*>(member,0xf40));
        for(I32 j=0;j<threats->sub_01ffbd0();++j){
            auto e=threats->GetThreat(j);
            if(!e)continue;
            if(id&&(!resolve(e,0x38)||Unk_ProcessFromHandleNoCheck(e->field_38.m_pRec)->field_a8!=id))continue;
            sub_020c310(e);
        }
        auto planner=at<Unk_SearchPathPlanner*>(at<void*>(member,0xf40),0x120);
        if(planner)sub_0226a90(planner);
    }
    sub_01d7640(g);
    sub_01d78b0(g,0);
    searchFact(false);
}

// @func 0x001d7b60
void sub_01d7b60(Group* g,Character* n)
{
    base(g)->Coordinator::vf_48(n);
    const I32 offsets[]={0xe0,0xf0,0x100,0x51a8};
    for(I32 off:offsets)
        if(resolve(g,off)==n)clear(g,off);
    sub_01f8600(g,n);
    if(slot<bool>(n,0x6c0)&&(at<U8>(g,0x6ce8)&1)){
        Unk_AiFrame frame;
        frame.m_value=tick();
        sub_01f6720(g,n,frame);
    }
    if(!sub_01e7f30(g)&&(at<U8>(g,0x6ce8)&1))sub_01d7e40(g,nullptr);
}
static void validate235(Group* g)
{
    RECON_ASSERT(at<U32>(g,0x5168)==0x12345678,"m_checkSum0 == 0x12345678",SEARCH_COORD_HEADER,"ValidCheckSum",0x454);
    RECON_ASSERT(at<U32>(g,0x51c4)==0x12345678,"m_checkSum2 == 0x12345678",SEARCH_COORD_HEADER,"ValidCheckSum",0x455);
}

// @func 0x001d8810
void sub_01d8810(Group* g)
{
    if(sub_084bc10())return;
    validate235(g);
    sub_01d96c0(g);
    validate235(g);
}

// @func 0x001da240
void sub_01da240(Group* g,Character* n,Character** out,I32* count)
{
    RECON_ASSERT(count,"iNumTargets != NULL",SEARCH_COORD_FILE,"GetVisibilityTargets",0x48b);
    *count=0;
    Character* list[8];
    U32 size=sub_01e5a90(g,list,8);
    for(U32 i=0;i<size;++i)
        if(list[i]&&list[i]!=n){
            out[*count]=list[i];
            ++*count;
        }
    RECON_ASSERT(*count<=8,"*iNumTargets <= AiNpcGroup::kNpcCapacity",SEARCH_COORD_FILE,"GetVisibilityTargets",0x49c);
}

// @func 0x001da330
bool sub_01da330(Group*,const Locator* origin,const V* point,float angle,float radius)
{
    Vec local=UnkQ_InvRotate(origin->m_rot.m,point->m-origin->m_pos.m);
    float sq=UnkV_Dot3(local,local)[0];
    float forward=sq>1.e-30f?local[2]/__builtin_sqrtf(sq):0;
    return !(cosf(angle*.017453292f)>forward)&&!(sq>radius*radius);
}


// @func 0x001d6d90
void sub_01d6d90(Group* g)
{
    at<void*>(g,0)=g_1495310+16;
    baseCtor235(g,1,&at<Unk_CoordinatorRole>(g,0x4a38),g_151a158);
    at<void*>(g,0)=g_1495310+16;
    for(I32 off=0xb0;off<0x110;off+=16)clear(g,off);
    at<I32>(g,0x110)=0;
    mapCtor235(map(g));
    at<U64>(g,0x4a38)=0;
    for(I32 off=0x4a60;off<0x5160;off+=0x70){
        at<I32>(g,off)=0;
        clear(g,off+8);
        clear(g,off+0x18);
        static const I32 init[]={0,0,none,0,-1,none,0,none};
        __builtin_memcpy((U8*)g+off+0x28,init,sizeof(init));
        at<I32>(g,off+0x48)=none;
        __builtin_memset((U8*)g+off+0x4c,0,16);
        at<I32>(g,off+0x60)=0;
        at<I32>(g,off+0x64)=none;
        at<U8>(g,off+0x68)&=128;
    }
    at<I32>(g,0x5180)=0;
    __builtin_memset((U8*)g+0x51a0,0,20);
    at<I32>(g,0x51b8)=at<I32>(g,0x51bc)=at<I32>(g,0x51c0)=0;
    __builtin_memset((U8*)g+0x51c8,0,32);
    at<U32>(g,0x51e8)=g_151a1c8;
    at<I32>(g,0x5230)=0;
    at<I32>(g,0x5234)=-1;
    for(I32 off=0x5240;off<0x68c0;off+=0x120){
        at<I32>(g,off+0x74)=0;
        at<I32>(g,off+0x78)=-1;
        zoneCtor235((U8*)g+off+0x80);
        at<I32>(g,off+0x74)=0;
        at<U32>(g,off+0x78)=g_151a1c8;
        zoneReset235((U8*)g+off+0x80);
        __builtin_memset((U8*)g+off+0x110,0,9);
        __builtin_memset((U8*)g+off,0,20);
    }
    for(I32 off=0x68c8;off<0x6a28;off+=0x58){
        at<I32>(g,off)=at<I32>(g,off+0x48)=none;
        clear(g,off+0x38);
        __builtin_memset((U8*)g+off+0x24,0,16);
        __builtin_memset((U8*)g+off+0x4c,0,5);
    }
    for(I32 off=0x6a30;off<0x6bb0;off+=0x30){
        at<I32>(g,off)=0;
        at<V>(g,off+0x10).m=_mm_setzero_ps();
        at<I32>(g,off+0x20)=at<I32>(g,off+0x24)=none;
        __builtin_memset((U8*)g+off+0x28,0,6);
    }
    for(I32 off=0x6bb8;off<0x6cb8;off+=0x40){
        at<I32>(g,off)=none;
        clear(g,off+0x30);
        __builtin_memset((U8*)g+off+0x24,0,10);
    }
    at<I32>(g,0x6cc4)=at<I32>(g,0x6cc8)=0;
    at<I32>(g,0x6ccc)=at<I32>(g,0x6cd4)=0;
}

static void start235(Group* g,bool flag,bool setBit)
{
    auto& flags=at<U16>(g,0x6ce8);
    flags=(flags&~0x800)|(setBit?0x800:0);
    if(auto dict=GetDictionary(g_1643645,0x80d1477e)){
        Unk_BoxedValue value{};
        value.m_type=1;
        value.m_value=flag;
        FactEntry fact(0x5b51f5d5,value);
        sub_0007480(dict,&fact);
    }
    sub_01d90c0(g);
}

// @func 0x001d8310
void sub_01d8310(Group* g)
{
    Character* list[8];
    bool active=at<U8>(g,0x6ce8)&1;
    bool forced=g_15761d0[0x1ac];
    U32 count=sub_01e5a90(g,list,8);
    if(forced){
        bool any=false;
        for(U32 i=0;i<count&&!any;++i)any=sub_009c740(list[i])!=nullptr;
        if(!active&&any)start235(g,true,true);
        else if(active&&!any)sub_01d7e40(g,nullptr);
    }else if(!active){
        bool hasIndex=false;
        for(U32 i=0;i<count;++i){
            auto search=at<void*>(at<void*>(list[i],0xf40),0x118);
            if(at<I32>(search,0x1168)!=-1){
                hasIndex=true;
                break;
            }
        }
        bool shouldStart=false,flag=false;
        for(U32 i=0;i<count;++i){
            auto threats=sub_021de90(at<void*>(list[i],0xf40));
            bool out=false;
            if(threats->sub_01ffbd0()>0&&threats->sub_0200760()==-1&&threats->sub_01fffe0(&out))
                shouldStart=true;
            flag|=out;
        }
        if(shouldStart)start235(g,flag,flag&&!hasIndex);
    }else{
        for(U32 i=0;i<count;++i){
            auto n=list[i];
            if(!sub_01fcb60(g,n))continue;
            if(!(at<U8>(g,0x6ce8)&128)){
                constexpr U32 lineId=0xdbf25949;
                if(auto log=at<void*>(g,0x6ce0)){
                    I32 frame=tick();
                    auto& size=at<I32>(log,0x400);
                    if(size<64)++size;
                    for(I32 j=size-1;j>0;--j)
                        for(I32 k=0;k<4;++k)
                            at<U32>(log,k*256+j*4)=at<U32>(log,k*256+j*4-4);
                    at<U32>(log,0)=lineId;
                    at<U32>(log,256)=n->field_a8;
                    at<I32>(log,512)=frame;
                    at<U32>(log,768)=0x233;
                }
                NpcAndNearestAlly selector(n,0,0,0);
                sub_00173a0(g_1565d90,lineId,&selector,nullptr,nullptr);
                at<U8>(g,0x6ce8)|=128;
            }
            sub_01d7e40(g,n);
            break;
        }
    }
    auto& region=at<I32>(g_15761d0,0x19c);
    if(g_15761d0[0x19b]&&region>=0&&region<at<I32>(g,0x68c0)){
        at<U8>(g,0x5358+region*0x120)^=1;
        g_15761d0[0x19b]=0;
        region=-1;
    }
}

// @func 0x001d8950
void sub_01d8950(Group* g)
{
    if(sub_084bc10())return;
    validate235(g);
    auto search=sub_01d79b0(g);
    sub_085b410(search);
    sub_01d79e0(g,search);
    sub_085b410(search);
    sub_085b410(search);
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    bool updated=false;
    for(U32 i=0;i<count;++i){
        auto n=list[i];
        if(!n)continue;
        auto entity=sub_009c740(n);
        if(!entity)continue;
        auto player=(Character*)sub_049c950(resolve(entity,0x38));
        if(!player)continue;
        bool recent=sub_020c9f0(entity,sub_020b3c0(entity,-1)).m_value<1500;
        V pos=recent?at<BoundFrame>(player,0xd0).GetLocatorWs().m_pos:V(_mm_setzero_ps());
        if(updated){
            sub_085b410(search);
            auto d=at<V>(g,0x130).m-pos.m;
            if(UnkV_Dot3(d,d)[0]<.01f)recent=false;
        }
        if(recent){
            sub_085b410(search);
            sub_084bc40(search,pos);
            sub_01f5730(g,player);
            updated=true;
        }else{
            auto state=at<void*>(at<void*>(n,0xf40),0x118);
            if(!(at<U16>(state,4)&0x8000))continue;
            sub_01d9330(g,entity);
            sub_01f5730(g,player);
            at<U8>(state,5)&=127;
            at<I32>(state,0x1160)=0;
        }
    }
    if(at<U8>(g,0x6ce8)&4){
        sub_085b410(search);
        sub_084bdc0(search,at<V>(g,0x5170),5,.5f);
        at<U8>(g,0x6ce8)&=~4;
    }
    validate235(g);
    sub_085b410(search);
    sub_085b410(search);
    sub_085b410(search);
    sub_085b500(search);
    sub_085b410(search);
    sub_085b410(search);
    validate235(g);
}


// @func 0x001dc640
bool sub_01dc640(Group* g,void* path,Character* n)
{
    auto state=at<void*>(at<void*>(n,0xf40),0x118);
    if(!(at<U16>(state,4)&2)||waypointCount(path)<2)return false;
    auto other=(U8*)at<void*>(n,0x600)+0x440;
    if(waypointCount(other)<2)return false;
    auto a=(V*)((U8*)path+16);
    auto b=(V*)(other+16);
    for(I32 i=0;i<waypointCount(path)-1;++i){
        for(I32 j=0;j<waypointCount(other)-1;++j){
            V point;
            if(sub_01d9580(a+i,a+i+1,b+j,b+j+1,&point)&&
                __builtin_fabsf(a[i].m[1]-b[j].m[1])<1&&
                __builtin_fabsf(a[i+1].m[1]-b[j+1].m[1])<1)return true;
        }
    }
    return false;
}

// @func 0x001dcf80
bool sub_01dcf80(Group* g,Character* n,const V* posDir)
{
    Vec delta=norm(posDir[0].m-at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos.m);
    auto dir=posDir[1].m;
    Vec side=_mm_setr_ps(-dir[2],0,dir[0],dir[0]);
    if(UnkV_Dot3(delta,side)[0]<0)side=_mm_setzero_ps()-side;
    Character* list[8];
    U32 count=sub_01e5a90(g,list,8);
    side=norm(side);
    Vec offset=posDir[0].m+side*_mm_set1_ps(.5f);
    for(U32 i=0;i<count;++i){
        auto other=list[i];
        if(!other||other==n)continue;
        Vec pos=at<BoundFrame>(other,0xd0).GetLocatorWs().m_pos.m;
        Vec relative=norm(pos-posDir[0].m);
        if(UnkV_Dot3(relative,dir)[0]<0||UnkV_Dot3(relative,side)[0]<=-.1f)continue;
        Vec ray=offset-pos;
        float range=length(ray);
        if(range<=10&&probe235(sub_00c2b50(other),V(norm(ray)),range))return true;
    }
    return false;
}

// @func 0x001dd450
void sub_01dd450(Character* n,const V* points,I32 count)
{
    float scale=1;
    auto nav=at<void*>(n,0x600);
    auto state=nav?at<void*>(nav,0x10):nullptr;
    auto path=nav?(Unk_PathWaypoints*)((U8*)nav+0x440):nullptr;
    if(state&&at<void*>(state,0x10)==g_167b288&&waypointCount(path)>=2){
        Vec end=path->sub_0897b70(6).m;
        Vec start=at<V>(path,16).m;
        end[1]=start[1];
        float dist=length(end-start);
        if(dist>.2f&&dist<5.9f)end=start+norm(end-start)*_mm_set1_ps(6);
        for(I32 i=0;i<count;++i){
            auto parent=at<BoundFrame>(n,0xd0).GetParentSpace();
            Vec local=UnkQ_InvRotate(parent->m_rot.m,points[i].m-parent->m_pos.m);
            Vec fromStart=local-start;
            Vec line=end-start;
            if(UnkV_Dot3(line,fromStart)[0]<=0||UnkV_Dot3(start-end,local-end)[0]<=0)continue;
            Vec axis=norm(line);
            if(length(fromStart-axis*UnkV_Dot3(fromStart,axis))<2){
                scale=.8f;
                break;
            }
        }
    }
    UpdateSearchWalkSpeedScale(at<Unk_SearchKnowledge*>(at<void*>(n,0xf40),0x118),scale);
}


// @func 0x001db4e0
U32 sub_01db4e0(Group* g)
{
    auto n=(Character*)resolve(g,0xe0);
    if(!n)return 0;
    Character* list[8];
    I32 count=0;
    sub_01da240(g,n,list,&count);
    RECON_ASSERT(count>=0&&count<8,"iNumTargets >= 0 && iNumTargets < AiNpcGroup::kNpcCapacity",
        SEARCH_COORD_FILE,"GetRayCount",0x56c);
    auto planner=at<Unk_SearchPathPlanner*>(at<void*>(n,0xf40),0x120);
    if(planner&&sub_0220ad0(planner))++count;
    Target targets[8];
    return count+sub_01f67f0(g,targets,8);
}

// @func 0x001da520
U32 sub_01da520(Group* g,Unk_CastJob* job,U32 index)
{
    RECON_ASSERT(job,"pRayCastJob != NULL",SEARCH_COORD_FILE,"SetupRaycastJob",0x4c5);
    auto n=(Character*)resolve(g,0xe0);
    if(!n)return index;
    auto state=at<void*>(at<void*>(n,0xf40),0x118);
    Character* list[8];
    I32 count=0;
    sub_01da240(g,n,list,&count);
    RECON_ASSERT(count>=0&&count<=8,"iNumTargets >= 0 && iNumTargets <= AiNpcGroup::kNpcCapacity",
        SEARCH_COORD_FILE,"SetupRaycastJob",0x4d2);
    auto& used=at<I32>(state,0x50);
    used=0;
    V start=eye(n).m_pos;
    at<V>(state,0x90)=start;
    auto cast=[&](V end){
        sub_0935fd0(job,index,&start,&end);
        Unk_ProcessHandle ignore{};
        sub_0936310(job,index++,0x10001a,0x100,&ignore);
    };
    for(I32 i=0;i<count;++i){
        auto other=list[i];
        RECON_ASSERT(other&&other!=n,"pTarget != NULL && pTarget != pBestNpcToDoRaycast",SEARCH_COORD_FILE,"SetupRaycastJob",0x4df);
        V end=eye(other).m_pos;
        at<U32>(state,0x64+used*4)=index;
        at<Unk_ProcessHandleRec*>(state,0x120+used*16)=other->m_pHandle;
        at<U32>(state,0x128+used*16)=other->field_8c;
        at<V>(state,0xa0+used*16)=end;
        ++used;
        RECON_ASSERT(used<=8,"m_iNumTargets <= kMaxNumVisibility",SEARCH_KNOWLEDGE_HEADER,"SetRaycastInfo",0xe8);
        cast(end);
    }
    auto planner=at<Unk_SearchPathPlanner*>(at<void*>(n,0xf40),0x120);
    if(planner&&sub_0220ad0(planner)){
        auto post=GetBestSearchPost(planner);
        float offset=at<float>(g_1520754,16);
        V end(at<V>(post,16).m+_mm_setr_ps(0,offset,0,offset));
        at<U32>(planner,0x1328)=index;
        cast(end);
    }
    Target targets[8];
    U32 size=sub_01f67f0(g,targets,8);
    auto& usedTargets=at<I32>(state,0x1a0);
    usedTargets=0;
    at<V>(state,0x1e0)=start;
    for(U32 i=0;i<size;++i){
        V end(targets[i].pos.m+_mm_setr_ps(0,.2f,0,.2f));
        at<U32>(state,0x1b4+usedTargets*4)=index;
        at<U32>(state,0x270+usedTargets*4)=targets[i].id;
        at<V>(state,0x1f0+usedTargets*16)=end;
        ++usedTargets;
        RECON_ASSERT(usedTargets<=8,"m_iNumTargets <= kMaxNumVisibility",SEARCH_KNOWLEDGE_HEADER,"SetRaycastInfo",0x100);
        cast(end);
    }
    return index;
}

// @func 0x001dad00 sym=_Z11sub_01dad00P20Unk_SearchCoordGroupP11Unk_CastJob
void sub_01dad00(Group* g,Unk_CastJob* job)
{
    RECON_ASSERT(job,"pRayCastJob != NULL",SEARCH_COORD_FILE,"ProcessRaycastJobResults",0x512);
    auto n=(Character*)resolve(g,0xe0);
    if(!n)return;
    auto state=at<void*>(at<void*>(n,0xf40),0x118);
    auto process=[&](I32 off,float radius){
        auto count=[&](){
            auto size=at<I32>(state,off);
            RECON_ASSERT(size>=0&&size<=8,"m_iNumTargets >= 0 && m_iNumTargets <= kMaxNumVisibility",
                SEARCH_KNOWLEDGE_HEADER,"GetNumTargets",0xb5);
            return size;
        };
        for(I32 i=0;i<count();++i){
            RECON_ASSERT(i<8,"Index < kMaxNumVisibility",SEARCH_KNOWLEDGE_HEADER,"GetRayIndex",0xb9);
            bool hit=sub_0936800(job,at<I32>(state,off+0x14+i*4),0);
            RECON_ASSERT(i<8,"Index < kMaxNumVisibility",SEARCH_KNOWLEDGE_HEADER,"SetHit",0xbc);
            at<bool>(state,off+4+i)=hit;
            bool visible=false;
            if(!hit){
                RECON_ASSERT(i<8,"Index < kMaxNumVisibility",SEARCH_KNOWLEDGE_HEADER,"GetVisiInfo",0xc5);
                V pos=at<V>(state,off+0x50+i*16);
                Locator loc=eye(n);
                visible=sub_01da330(g,&loc,&pos,75,radius);
            }
            RECON_ASSERT(i<8,"Index < kMaxNumVisibility",SEARCH_KNOWLEDGE_HEADER,"SetVisible",0xbf);
            at<bool>(state,off+12+i)=visible;
        }
    };
    process(0x50,20);
    auto planner=at<Unk_SearchPathPlanner*>(at<void*>(n,0xf40),0x120);
    if(planner&&sub_0220ad0(planner)&&at<I32>(planner,0x1328))
        at<I32>(planner,0x1324)=sub_0936800(job,at<I32>(planner,0x1328),0)?1:2;
    process(0x1a0,15);
    at<I32>(state,0xac0)=tick();
}


// @func 0x001d96f0
void sub_01d96f0(Group* g)
{
    auto search=sub_01d79b0(g);
    bool kick[3]{};
    Unk_SearchMapExposureParams* params[3]{};
    void* outputs[3]{};
    auto& elapsed=at<float>(g,0x118);
    elapsed+=GetProcessDeltaTime();
    bool periodic=elapsed>1;
    if(periodic)elapsed=0;
    auto player=sub_01e9930();
    Character* list[8];
    Character* npcs[32];
    Locator eyes[32],previous[32];
    U32 count=sub_01e5a90(g,list,8),used=0;
    for(U32 i=0;i<count;++i){
        auto n=list[i];
        if(!n)continue;
        npcs[used]=n;
        Locator loc=eye(n);
        if(UnkV_Dot3(loc.m_pos.m,loc.m_pos.m)[0]<.01f)continue;
        eyes[used]=previous[used]=loc;
        if(auto knowledge=at<void*>(n,0xf40)){
            auto& last=at<Locator>(at<void*>(knowledge,0x118),0xad0);
            if(UnkV_Dot3(last.m_pos.m,last.m_pos.m)[0]>.01f)previous[used]=last;
        }
        ++used;
    }
    const char* func="RequestProcessExposureMapResult";
    RECON_ASSERT(used<=32,"numAllNpcs <= SearchMapProcessExposureMapParams::kMaxNumNpcsPerLevel",SEARCH_COORD_FILE,func,0x3e8);
    auto levels=[&](){
        U32 value=at<U32>(g,0x168);
        RECON_ASSERT(value<=3,"m_iNumNavMeshsLevels >= 0 && m_iNumNavMeshsLevels <= kMaxNumSearchMapLevels",
            "../../shared/src\\gamelib/gameplay/ai/search-map.h","GetNumLevels",0x481);
        return value;
    };
    for(U32 level=0;level<levels();++level){
        float size=sub_01da090(g);
        if(size<=0)continue;
        V offset=sub_01da0c0(g);
        Unk_AllocContext context{12};
        auto p=(Unk_SearchMapExposureParams*)sub_0c81270(0x1060,&context,16);
        exposureCtor235(p);
        params[level]=p;
        outputs[level]=sub_01da0f0(g);
        p->m_iLevel=level;
        p->field_08=sub_01da110(g);
        p->field_0c=sub_01da090(g);
        at<U8>(p,0x10)=used;
        p->field_1020=periodic;
        p->field_1028=false;
        p->field_1030.m=_mm_setzero_ps();
        p->field_1040.m=_mm_setr_ps(0,0,0,1);
        sub_08990b0(&p->field_1050,nullptr);
        if(player&&tick()-at<I32>(g,0x51a0)>=31){
            p->field_1028=true;
            auto loc=at<BoundFrame>(player,0xd0).GetLocatorWs();
            p->field_1030=loc.m_pos;
            p->field_1040.m=loc.m_rot.m;
            sub_08990b0(&p->field_1050,sub_08991b0(&at<NavPolyHandle>(player,0x6c0)));
        }
        for(U32 i=0;i<used;++i){
            at<Locator>(p,0x20+i*32)=eyes[i];
            at<Locator>(p,0x420+i*32)=previous[i];
            Vec curr=eyes[i].m_pos.m,last=previous[i].m_pos.m;
            RECON_ASSERT(UnkV_Dot3(curr,curr)[0]>.01f,"DistSqr(params.m_npcsCurrEyeWs[iNpc].GetTranslation(), kOrigin) > 0.01f",SEARCH_COORD_FILE,func,0x416);
            RECON_ASSERT(UnkV_Dot3(last,last)[0]>.01f,"DistSqr(params.m_npcsLastEyeWs[iNpc].GetTranslation(), kOrigin) > 0.01f",SEARCH_COORD_FILE,func,0x417);
            RECON_ASSERT(npcs[i],"pNpc",SEARCH_COORD_FILE,"GetNpcNavMeshLocalToWorld",0x384);
            auto nav=sub_08693c0((Unk_NavCharacter*)npcs[i]);
            auto mesh=sub_08990d0((const Unk_NavMeshHandle*)nav);
            Vec q=mesh?at<V>(mesh,0x90).m:_mm_setr_ps(0,0,0,1);
            Vec pos=mesh?at<V>(mesh,0x80).m:_mm_setzero_ps();
            auto matrix=&at<V>(p,0x820+i*64);
            matrix[0].m=UnkQ_Rotate(q,_mm_setr_ps(size,0,0,0));
            matrix[1].m=UnkQ_Rotate(q,_mm_setr_ps(0,size,0,0));
            matrix[2].m=UnkQ_Rotate(q,_mm_setr_ps(0,0,size,0));
            pos[3]=1;
            offset.m[3]=0;
            matrix[3].m=pos+UnkQ_Rotate(q,offset.m);
        }
        RECON_ASSERT(at<U8>(p,16)<=32,"params.m_numAllNpcs >= 0 && params.m_numAllNpcs <= SearchMapProcessExposureMapParams::kMaxNumNpcsPerLevel",
            SEARCH_COORD_FILE,func,0x41b);
        kick[level]=at<U8>(p,16)>0&&p->field_0c>0&&outputs[level];
    }
    for(U32 i=0;i<levels();++i){
        if(!kick[i])continue;
        sub_085d110(search,kick,params,outputs);
        at<U16>(g,0x6ce8)&=~2;
        return;
    }
    __builtin_memset((U8*)g+0x4a20,0,3);
}


// @func 0x001dba30 sym=_Z11sub_01dba30P20Unk_SearchCoordGroupP9CharacterS2_
bool sub_01dba30(Group* g,Character* n,Character* other)
{
    auto a=at<void*>(at<void*>(n,0xf40),0x118);
    auto b=at<void*>(at<void*>(other,0xf40),0x118);
    if(at<I32>(a,0xaf0)<at<I32>(b,0xaf0)||sub_01ee950(g,n,other)||g_15dee08[0x32])return false;
    if(!(at<U16>(a,4)&2)||!(at<U16>(b,4)&2))return false;
    auto& frameA=at<BoundFrame>(n,0xd0);
    auto& frameB=at<BoundFrame>(other,0xd0);
    V first=frameA.GetLocatorWs().m_pos;
    Vec separation=frameB.GetLocatorWs().m_pos.m-first.m;
    float distanceSq=UnkV_Dot3(separation,separation)[0];
    if(distanceSq>16)return false;
    auto pathA=(U8*)at<void*>(n,0x600)+0x440;
    auto pathB=(U8*)at<void*>(other,0x600)+0x440;
    if(waypointCount(pathA)<2||waypointCount(pathB)<2)return false;
    auto parentA=frameA.GetParentSpace();
    auto parentB=frameB.GetParentSpace();
    auto world=[](const Locator* parent,U8* path,I32 off){
        return V(parent->m_pos.m+UnkQ_Rotate(parent->m_rot.m,at<V>(path,off).m));
    };
    V a0=world(parentA,pathA,16),a1=world(parentA,pathA,32);
    V b0=world(parentB,pathB,16),b1=world(parentB,pathB,32);
    Vec dirA=norm(a1.m-a0.m),dirB=norm(b1.m-b0.m);
    auto posB=frameB.GetLocatorWs().m_pos;
    Vec ab=norm(posB.m-frameA.GetLocatorWs().m_pos.m);
    auto posA=frameA.GetLocatorWs().m_pos;
    Vec ba=norm(posA.m-frameB.GetLocatorWs().m_pos.m);
    float towardA=UnkV_Dot3(ab,dirA)[0],towardB=UnkV_Dot3(ba,dirB)[0];
    if(towardA>.8f&&towardB>.8f)return true;
    if(!(towardA>0&&(towardB>0||distanceSq<2.25f)))return false;
    V intersection;
    if(sub_01d9580(&a0,&a1,&b0,&b1,&intersection))return true;
    auto close=[](V point,V start,V end){
        Vec d=point.m-start.m;
        Vec line=end.m-start.m;
        float sq=UnkV_Dot3(line,line)[0];
        if(sq>=__FLT_EPSILON__){
            float t=UnkV_Dot3(d,line)[0]/sq;
            d-=line*_mm_set1_ps(__builtin_fminf(1,__builtin_fmaxf(0,t)));
        }
        return length(d)<.7f;
    };
    return close(a0,b0,b1)||close(a1,b0,b1)||close(b0,a0,a1)||close(b1,a0,a1);
}
