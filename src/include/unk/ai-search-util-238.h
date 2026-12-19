#pragma once
#include "unk/ai-search-coord-235.h"
#include "unk/script.h"

#define SEARCH_UTIL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/coordinator/search-coordinator-group-util.cpp"
struct Pair238 {
    U32 name,pad;
    Unk_ProcessHandle leader,member;
    U32 leaderId,memberId;
    I32 field30,field34,field38,frame3c,field40,frame44,frame48,state;
    Unk_ProcessHandle target;
    U32 targetId;
    I32 frame64;
    U8 flags;
};
static_assert(sizeof(Pair238)==0x70,"search group stride");
extern Pair238* g_157e0d0;
extern void* g_157e0d8;
extern void* g_157e0c8;
bool sub_00c38c0(Character*,U32);
float GetProcessDeltaTime();

namespace Search235 {
inline Pair238* pairs(Group* g){return &at<Pair238>(g,0x4a60);}
inline I32& pairCount(Group* g){return at<I32>(g,0x5160);}
inline Character* read238(const Unk_ProcessHandle& h,bool checked=true){
    if(checked&&(!h.m_pRec||!h.m_id))return nullptr;
    auto p=h.m_pRec->m_pProcess;
    if(checked&&(!p||p->field_8c!=h.m_id))return nullptr;
    if(g_177157b|g_177157c)CheckProcessAccessConflict(p);
    if(g_177157d)RecordProcessAccess(p,"",0,"");
    return (Character*)p;
}
inline void assign238(Unk_ProcessHandle& h,Process* n){
    h.m_pRec=n?n->m_pHandle:nullptr;
    h.m_id=n?n->field_8c:0;
}
inline bool alive238(const Unk_ProcessHandle& h){
    return read238(h)&&!slot<bool>(read238(h,false),0x6c0);
}
inline bool active238(const Unk_ProcessHandle& h){
    return read238(h)&&sub_00a4b70(read238(h));
}
inline Unk_AiFrame frame238(I32 t){Unk_AiFrame f;f.m_value=t;return f;}
}

#include "unk/region.h"
bool sub_00c2d00(Character*);
bool sub_00c0c80(Character*);
bool sub_01e5d00(Group*,Character*);
namespace Search235 {
inline Unk_SearchKnowledge* knowledge238(Character* n){
    return at<Unk_SearchKnowledge*>(at<void*>(n,0xf40),0x118);
}
inline Unk_SkCommand command238(I32 type){
    Unk_SkCommand cmd{};
    cmd.field_08.m_value=cmd.field_0c=none;
    sub_0808290(&at<Unk_LevelHandle>(&cmd,0x20),nullptr);
    cmd.field_34=g_151a1c8;
    cmd.field_04=type;
    return cmd;
}
}

extern ConversationHandle g_16207d0;
I32 sub_0007af0(char*,const char*,...);
extern "C" int snprintf(char*,size_t,const char*,...);
void setRegion238(Unk_Zone*,Unk_Region*) __asm__("_ZN8Unk_Zone11sub_0860260EP10Unk_Region");
Unk_SearchRegion* sub_01e65c0(Group*,U32);
I32 sub_023d8f0(Unk_SearchGraph*,NavPolyHandle);
void sub_023db50(Unk_SearchGraph*,I32,const Unk_AiFrame&);
Unk_Vec4 sub_02399e0(const Unk_SearchNode*);
bool sub_0239750(Unk_Zone*,const Unk_Vec4*,float);
void sub_01fc170(Group*);
void sub_01fc570(Group*);
void sub_01f38e0(Group*);
bool sub_01f4860(Group*);
bool sub_01f3770(Group*,bool);
namespace Search235 {
inline Unk_SearchGraph* graph238(Group* g){return &at<Unk_SearchGraph>(g,0x51c8);}
inline Unk_SearchRegion* region238(Group* g,I32 i){
    return (Unk_SearchRegion*)((U8*)g+0x5240+0x120*i);
}
inline Unk_Zone* zone238(void* p){return (Unk_Zone*)((U8*)p+0x80);}
inline Unk_Region* regionObject238(void* p){return at<Unk_RegionHandle>(p,0x80).sub_0808340();}
inline void addFact238(FactDictionary& facts,U32 key,U32 id){
    Unk_BoxedValue value{};
    value.m_type=3;
    value.m_value=id;
    FactEntry entry(key,value);
    sub_0007480(&facts,&entry);
}
inline void remember238(Group* g,U32 event,U32 id,U32 arg){
    if(auto history=at<U32*>(g,0x6ce0)){
        I32 time=tick();
        I32& count=at<I32>(history,0x400);
        count=count<64?count+1:64;
        for(I32 i=count-1;i>0;--i)
            for(I32 j=0;j<256;j+=64)history[i+j]=history[i+j-1];
        history[0]=event;
        history[64]=id;
        history[128]=time;
        history[192]=arg;
    }
}
}

struct Unk_Npc;
Unk_AiEntity* sub_021cc50(void*,U32);
void* sub_01f6860(void*,U32);
namespace Search235 {
inline V pos238(Character* n){return at<BoundFrame>(n,0xd0).GetLocatorWs().m_pos;}
inline float square238(Vec v){return UnkV_Dot3(v,v)[0];}
inline void resetPair238(Pair238* p){
    p->name=0;
    assign238(p->member,nullptr);
    assign238(p->leader,nullptr);
    p->leaderId=p->memberId=0;
    p->field30=none;
    p->field34=0;
    p->field38=-1;
    p->frame3c=none;
    p->field40=0;
    p->frame44=p->frame48=none;
    p->state=0;
    p->flags&=0x80;
    assign238(p->target,nullptr);
    p->targetId=0;
    p->frame64=none;
}
struct DeadCheck238 {
    I32 frame;
    U32 groups[8],count,id;
    bool assigned,animDone;
    Unk_ProcessHandle actor;
};
static_assert(sizeof(DeadCheck238)==0x40,"check-dead record stride");
inline DeadCheck238& dead238(Group* g,U32 i){return at<DeadCheck238>(g,0x6bb8+0x40*i);}
inline U32& deadCount238(Group* g){return at<U32>(g,0x6cb8);}
inline Target& target238(Group* g,U32 i){return at<Target>(g,0x6a30+0x30*i);}
inline U32& targetCount238(Group* g){return at<U32>(g,0x6bb0);}
inline U8* regroup238(Group* g,U32 i){return (U8*)g+0x68c8+0x58*i;}
inline bool hasPair238(void* regroup,U32 name){
    for(U32 i=0;i<at<U32>(regroup,0x24);++i)
        if(at<U32>(regroup,4+4*i)==name)return true;
    return false;
}
}

bool sub_01e8210(Group*,U32,Character*,U32*,Unk_Vec4*);
bool sub_01e86c0(Group*,U32,Character*,U32*,Unk_Vec4*);
bool sub_01f3080(Group*,bool);
void sub_01f4a90(Unk_SearchGraph*,void*,I32,Unk_AiFrame,I32);
bool sub_023b380(NavPolyHandle,void*,Unk_SearchGraph*,bool);
void sub_023e7e0(Unk_SearchGraph*,const Unk_SearchGraph*);
bool sub_023ec30(Unk_SearchGraph*,void*);
I32 sub_023da20(Unk_SearchGraph*,NavPolyHandle);
namespace Search235 {
inline Unk_SearchRegion* checkedRegion238(Group* g,I32 index){
    RECON_ASSERT(index>=0&&index<at<I32>(g,0x68c0),"index >= 0 && index < m_numSearchRegions",
        SEARCH_COORD_HEADER,"GetSearchRegionInfoByIndex2",0x26d);
    return region238(g,index);
}
inline void copyRegion238(void* dst,void* src){
    __builtin_memcpy(dst,src,0x7c);
    at<U32>(dst,0x80)=at<U32>(src,0x80);
    at<U64>(dst,0x88)=at<U64>(src,0x88);
    at<U32>(dst,0x98)=at<U32>(src,0x98);
    at<U64>(dst,0x90)=at<U64>(src,0x90);
    at<BoundFrame>(dst,0xa0)=at<BoundFrame>(src,0xa0);
    at<U64>(dst,0x100)=at<U64>(src,0x100);
    at<U32>(dst,0x110)=at<U32>(src,0x110);
    __builtin_memcpy((U8*)dst+0x114,(U8*)src+0x114,8);
}
}

struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);
BoundFrame zoneFrame238(const Unk_Zone*) __asm__("_ZNK8Unk_Zone13GetBoundFrameEv");
float zoneRadius238(const Unk_Zone*) __asm__("_ZNK8Unk_Zone11sub_0860940Ev");
namespace Search235 {
inline V sphere238(void* r){
    if(regionObject238(r))return sub_0807480(regionObject238(r));
    auto zone=zone238(r);
    V point=zoneFrame238(zone).GetLocatorWs().m_pos;
    point.m[3]=zoneRadius238(zone);
    return point;
}
inline void notify238(U32 id,Unk_Region* region){
    Unk_BoxedValue a{},b{},c{},d{};
    a.m_type=b.m_type=3;
    a.m_value=id;
    b.m_value=at<U32>(region,8);
    sub_0777390(&g_1642b90,0x61a2fcee,&a,&b,&c,&d);
}
}

bool equalZone238(const Unk_Zone*,const Unk_Zone&,float) __asm__("_ZNK8Unk_Zone11sub_08609a0ERKS_f");
void sub_023dd90(Unk_SearchGraph*,U8*);
void sub_01dcb70(Group*,I32);
bool sub_01e9970(Group*,bool);
void sub_023efc0(Unk_SearchGraph*,const Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,bool,bool);
void sub_0226cb0(Unk_SearchGraph*,I32,Unk_SearchRegion*,I32,I32,I32,I32,void*,I32*);
void sub_02277e0();

U64 sub_07e3dd0(NdGameObject*);
Unk_Zone* sub_00b8630(Character*);
extern U32 g_1565d50[],g_1565d60[],g_1565d70[],g_1565d80[];
void* allocVox238() __asm__("_ZN18VoxCallbackContext5AllocEv");
void fireVox238(void*,U32,bool) __asm__("_ZN18VoxCallbackContext19FireAndDestroyChainEjb");
void sub_01e88f0(Group*,U32*,I32);
void sub_01f9270(Group*,void*,bool*);
I32 sub_01ed750(const void*,const void*);
I32 sub_01e9940(const void*,const void*);
I32 sub_01f55a0(const void*,const void*);
I32 sub_01f55d0(const void*,const void*);

namespace Search235 {
struct NpcScore { Character* n=nullptr;float score=-1; };
struct Score12 { U32 a,b;float score; };
struct ZoneScore { Unk_Zone* zone; V sphere; float score; U32 name; };
struct PointScore { I32 index; V pos; float score; bool flag; };
struct RegionScore {
    alignas(16) U8 info[0x120];
    float score;
    bool flag;
    RegionScore():info{},score(__FLT_MAX__),flag(false){
        at<I32>(info,0x78)=-1;
        zoneCtor235(zone238(info));
        for(I32 i=0;i<2;++i){
            at<I32>(info,0x74)=0;
            at<U32>(info,0x78)=g_151a1c8;
            zoneReset235(zone238(info));
        }
    }
    RegionScore& operator=(const RegionScore& other){
        copyRegion238(info,(void*)other.info);
        score=other.score;
        flag=other.flag;
        return *this;
    }
};
static_assert(sizeof(Score12)==12&&sizeof(ZoneScore)==48&&sizeof(RegionScore)==0x130&&sizeof(PointScore)==48,"sort record sizes");
using Compare=I32(*)(const void*,const void*);

// Shared bigsort.h quicksort, with an explicit range stack and insertion sort below eight entries.
template<class T> inline void quick238(T* data,I32 size,Compare compare,I32* stack,I32 capacity){
    T temp{};
    auto exchange=[&](I32 a,I32 b){
        temp=data[a];
        data[a]=data[b];
        data[b]=temp;
    };
    I32 lo=0,hi=size-1,depth=0;
    for(;;){
        if(hi-lo<7){
            for(I32 j=lo+1;j<=hi;++j){
                temp=data[j];
                I32 i=j-1;
                while(i>=0&&compare(&data[i],&temp)>0){data[i+1]=data[i];--i;}
                data[i+1]=temp;
            }
            if(!depth)break;
            hi=stack[depth--];
            lo=stack[depth--];
            continue;
        }
        exchange((lo+hi)/2,lo+1);
        if(compare(data+lo,data+hi)>0)exchange(lo,hi);
        if(compare(data+lo+1,data+hi)>0)exchange(lo+1,hi);
        if(compare(data+lo,data+lo+1)>0)exchange(lo,lo+1);
        T pivot=data[lo+1];
        I32 i=lo+1,j=hi;
        for(;;){
            do{++i;}while(i<hi&&compare(data+i,&pivot)<0);
            do{--j;}while(j>lo&&compare(data+j,&pivot)>0);
            if(j<=i)break;
            exchange(i,j);
        }
        data[lo+1]=data[j];
        data[j]=pivot;
        depth+=2;
        RECON_ASSERT(depth<=capacity,"jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if(hi-i+1>=j-lo){
            stack[depth]=hi;stack[depth-1]=i;hi=j-1;
        }else{
            stack[depth]=j-1;stack[depth-1]=lo;lo=i;
        }
    }
}
inline void removeRegroup238(Group* g,U32 index){
    auto& count=at<U32>(g,0x6a28);
    for(U32 j=index;j<count-1;++j)__builtin_memcpy(regroup238(g,j),regroup238(g,j+1),0x54);
    --count;
}
}

I32 sub_023ea70(const U8*,U8);
I32 sub_023de80(Unk_SearchGraph*,I32,I32*,I32,float);
namespace Search235 {
inline I32 key238(Group* g,I32 index){
    RECON_ASSERT(index>=0&&index<at<I32>(g,0x5230),"index >= 0 && index < m_numKeyNodes",
                 SEARCH_GRAPH_H_FILE,"GetNodeIndex",0x1b1);
    return at<U8>(g,0x51f0+index);
}
inline float distance238(Vec d){return UnkV_SafeSqrt(UnkV_Dot3(d,d))[0];}
}
bool sub_01ed710(Group*);

void radius238(Unk_Zone*,float) __asm__("_ZN8Unk_Zone9SetRadiusEf");
void translation238(Unk_Zone*,const Unk_Vec4&) __asm__("_ZN8Unk_Zone14SetTranslationERK8Unk_Vec4");

struct BoxedValue;
void sub_0becb20(BoxedValue*,Unk_ProcessHandle);
