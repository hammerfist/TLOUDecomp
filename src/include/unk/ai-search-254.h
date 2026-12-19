#pragma once
#include "unk/nav.h"
#include "unk/ailib.h"
#include "unk/search-graph.h"
#include "unk/game-ai.h"

void initZone254(Unk_Zone*) asm("_ZN8Unk_ZoneC1Ev");
void sub_0898520(void*,const void*);
Unk_Vec4 sub_02399e0(const Unk_SearchNode*);
void sub_023e4a0(void*,I32,I32);

namespace Planner254 {
using V=Unk_Vec4;
using Planner=Unk_SearchPathPlanner;
using Graph=Unk_SearchGraph;
using Node=Unk_SearchNode;
using Path=Unk_PathWaypoints;
template<class T> inline T& at(const void* p,I32 off){
    return *(T*)((U8*)p+off);
}
inline Character* owner(Planner* p){
    return (Character*)Unk_ProcessFromHandle(at<Unk_ProcessHandleRec*>(p,8),at<U32>(p,16));
}
inline void clearPost(U8* dst,bool reset=false){
    at<U64>(dst,0)=0;
    at<V>(dst,16).m=_mm_setzero_ps();
    sub_0898520(dst+32,nullptr);
    at<NavPolyHandle>(dst,40)=NavPolyHandle(nullptr);
    at<I32>(dst,48)=0;
    at<float>(dst,52)=reset?__FLT_MAX__:0.f;
    dst[56]=dst[72]=dst[80]=255;
    dst[60]=dst[84]=dst[104]=0;
    at<float>(dst,64)=-1;
    at<I32>(dst,68)=0;
    at<I32>(dst,76)=reset?(I32)g_151a1c8:-1;
    at<I32>(dst,96)=0;
    at<U32>(dst,100)=g_151a1c8;
    dst[108]&=~3;
}
inline void clearGraph(Graph& g){
    __builtin_memset(&g,0,32);
    g.m_graphId=g_151a1c8;
}
}

#include "unk/ai-coordinator.h"
const void* sub_0bc4d50(U32,U32,const void*);
Unk_Zone* sub_00b8630(Character*);
I32 sub_023d8f0(Unk_SearchGraph*,NavPolyHandle);
void sub_023db50(Unk_SearchGraph*,I32,const Unk_AiFrame&);
void sub_0224d40(Character*,const Unk_PathWaypoints*,U8*);
namespace Planner254 {
template<class T> inline bool setup(T* criteria,U32 id,const char* name,int line)
{
    const void* params=sub_0bc4d50(id,0x103810db,nullptr);
    if(!params) return false;
    for(U32 i=0;i<at<U32>(params,0);++i){
        auto entry=at<void**>(params,8)[i];
        int type=at<I32>(entry,0);
        RECON_ASSERT((U32)type<14,"type >= 0 && type < DC::kAiSearchPathCriterionTypeCount",SEARCH_PATH_PLANNER_FILE,name,line);
        auto output=criteria->m_criteria[type];
        RECON_ASSERT(output->vf_28()==type,"output->GetCriterionType() == type",SEARCH_PATH_PLANNER_FILE,name,line+2);
        output->vf_00(entry);
    }
    return true;
}
inline void copyPost(U8* dst,const U8* src){
    at<I32>(dst,0)=at<I32>(src,0);
    __builtin_memcpy(dst+16,src+16,96);
}
}

#include "unk/bound-frame.h"
struct Unk_NavCharacter;
struct Unk_SsManager;
extern Unk_SsManager g_1642b90;
void sub_0776d40(Unk_SsManager*,const char*,...);
Unk_NavControl* sub_08693c0(const Unk_NavCharacter*);
bool sub_0221910(Unk_SearchPathPlanner*,Character*,Unk_SearchGraph*,U8*,U64,U32,const Unk_Vec4*,U8*,I32*,I32,float);

U32 StringToStringId(const char*,bool);
struct Unk_PathFindResults;
namespace Planner254 {
struct CostBreakdown {
    int count;
    float raw[14],weighted[14],weight[14];
    U32 names[14];
};
inline void swapPost(U8* a,U8* b){
    alignas(16) U8 tmp[112];
    copyPost(tmp,a);
    copyPost(a,b);
    copyPost(b,tmp);
}
}

#include "unk/msg.h"
bool sub_01d9580(const Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,const Unk_Vec4*,Unk_Vec4*);
bool sub_0239750(Unk_Zone*,const Unk_Vec4*,float);
bool sub_023b380(NavPolyHandle,void*,Unk_SearchGraph*,bool);
I32 sub_023da20(Unk_SearchGraph*,NavPolyHandle);
bool equalZone254(const Unk_Zone*,const Unk_Zone&,float) asm("_ZNK8Unk_Zone11sub_08609a0ERKS_f");
namespace Planner254 {
inline float distance(const V& a,const V& b,const V& point){
    auto d=b.m-a.m;
    auto r=point.m-a.m;
    if(UnkV_Dot3(r,d)[0]>0){
        if(UnkV_Dot3(point.m-b.m,a.m-b.m)[0]<=0) r=point.m-b.m;
        else{
            __m128 axis=UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps());
            r-=axis*UnkV_Dot3(r,axis);
        }
    }
    return UnkV_SafeSqrt(UnkV_Dot3(r,r))[0];
}
inline Unk_NavPoly* currentPoly(Character* npc){
    auto nav=sub_08693c0((Unk_NavCharacter*)npc);
    return sub_08991d0(&at<NavPolyHandle>(nav,8));
}
inline Unk_Zone* currentZone(Character* npc){
    return at<float>(sub_00b8630(npc),0x80)>=__FLT_MAX__ ? nullptr : sub_00b8630(npc);
}
inline V worldPoint(Unk_NavMesh* mesh,V local){
    return UnkQ_Rotate(at<V>(mesh,0x90).m,local.m+at<V>(mesh,0x50).m)+at<V>(mesh,0x80).m;
}
}

extern U8 g_1520754[];
I32 sub_0238a90(Unk_NavPoly**,I32,const Unk_NavPoly*);
void sub_0238cd0(Unk_NavPoly*,Unk_NavPoly**,I32*,I32,bool,U8);
bool sub_02392e0(const Unk_NavPoly*,bool,bool,bool,Unk_NavPoly**,I32*,I32,void*,I32*,I32,void*,I32*,I32);
I32 sub_023ea70(const U8*,U8);
namespace Planner254 {
using Poly=Unk_NavPoly;
struct Index { U8 node,eligible; };
struct Route {
    U8 count,nodes[8],pad[3];
    I32 type;
    U32 id;
    U8 flags;
};
static_assert(sizeof(Route)==24,"search path stride");
}
