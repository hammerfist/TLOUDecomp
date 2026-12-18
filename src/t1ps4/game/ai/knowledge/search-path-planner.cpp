// t1ps4/src/game/ai/knowledge/search-path-planner.cpp (TU 254, 0x220340..0x228314, 53 functions;
// path search and scoring).  Reconstruction by o55-gai-10.  Path from the asserts of GetBestSearchPost
// ('c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/search-path-planner.cpp');
// the header 'search-path-planner.h' is named by the inlined Validate (0x220a30).
//
// The search path planner of an NPC (knowledge +0x120, Unk_SearchPathPlanner in unk/game-ai.h;
// only its offsets are known).  Members used here [V]:
//   +0x0000 / +0x17bc  check words 'm_checkSumStart' / 'm_checkSumEnd' (0x12345678) [N]
//   +0x08e0  count of best search posts (> 0 with byte +0x1741: 'HasBestSearchPost()' [N])
//   +0x08f0  best search post, +0x0960 its waypoint path, +0x0d70 the translated graph path
//   +0x1240  the planner's search graph (unk/search-graph.h), +0x1248 / +0x1260 reset by 0x226a90
//   +0x1268  an object released with sub_023e780 (search-graph.cpp)
//   +0x1748 / +0x1750 two allocations freed by 0x2209e0
//   +0x17b8  a time accumulated from GetProcessDeltaTime
// A planner token (g_1586a90, a process handle) lets one NPC at a time plan.
//
// Names with image evidence: GetBestSearchPost, GetBestSearchPostWaypointPath,
// GetBestTranslatedSearchGraphPath (assert function names), Validate (header assert, inlined).
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"           // Process, Unk_ProcessHandle, Unk_ProcessFromHandle, GetProcessDeltaTime
#include "unk/corelib-memory.h"    // sub_0c81070
#include "unk/game-object.h"       // Character
#include "unk/game-ai.h"           // Unk_SearchPathPlanner, Unk_SearchPost, Unk_SearchPointsRequest
#include "unk/search-graph.h"      // Unk_SearchGraph, sub_023e780, sub_023e9f0

#define SEARCH_PATH_PLANNER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/search-path-planner.cpp"
#define SEARCH_PATH_PLANNER_H_FILE ".\\game/ai/knowledge/search-path-planner.h"

// Members of the planner by offset (see the file header).
#define SP_AT(T, p, off)  (*(T*)((U8*)(p) + (off)))
#define SP_CAT(T, p, off) (*(const T*)((const U8*)(p) + (off)))

// The planner token g_1586a90 (unk/game-ai.h) is this TU's .bss object; it is declared extern
// because the code reaches it through its address (lea, then loads). [V 0x225bb6]

// 'HasBestSearchPost()' [N], inlined in the three getters below.
static inline bool Unk_PlannerHasBestSearchPost(const Unk_SearchPathPlanner* p)
{
    return SP_CAT(I32, p, 0x8e0) > 0 && SP_CAT(bool, p, 0x1741);
}

// @func 0x00220480
Unk_SearchPointsRequest::Unk_SearchPointsRequest()
{
    field_00_0 = 0;
    field_04 = 0;
    field_30 = 0;
}

// @func 0x002209e0
void sub_02209e0(Unk_SearchPathPlanner* p)
{
    if (SP_AT(void*, p, 0x1748))
        sub_0c81070(SP_AT(void*, p, 0x1748));
    if (SP_AT(void*, p, 0x1750))
        sub_0c81070(SP_AT(void*, p, 0x1750));
    sub_023e780(&SP_AT(U8, p, 0x1268));
}

// @func 0x00220a20
// Relocation (caller knowledge.cpp 0x21a520): only the graph at +0x1240 holds pointers.
void sub_0220a20(Unk_SearchPathPlanner* p, ptrdiff_t delta, const void* lo, const void* hi)
{
    sub_023e9f0(&SP_AT(Unk_SearchGraph, p, 0x1240), delta, lo, hi);
}

// @func 0x00220a30
// Validate [N, header assert] inlined, then +0x17b8 accumulates the frame time (caller
// knowledge.cpp 0x21b830).
void sub_0220a30(Unk_SearchPathPlanner* p)
{
    RECON_ASSERT(SP_CAT(U32, p, 0x0) == 0x12345678, "m_checkSumStart == 0x12345678",
                 SEARCH_PATH_PLANNER_H_FILE, "Validate", 0x1e6);
    RECON_ASSERT(SP_CAT(U32, p, 0x17bc) == 0x12345678, "m_checkSumEnd == 0x12345678",
                 SEARCH_PATH_PLANNER_H_FILE, "Validate", 0x1e6);
    SP_AT(float, p, 0x17b8) += GetProcessDeltaTime();
}

// @func 0x00220ad0
bool sub_0220ad0(const Unk_SearchPathPlanner* p)
{
    if (SP_CAT(I32, p, 0x8e0) > 0 && SP_CAT(U8, p, 0x1741) != 0)
        return true;
    return false;
}

// @func 0x00220af0
Unk_SearchPost* GetBestSearchPost(Unk_SearchPathPlanner* p)
{
    RECON_ASSERT(Unk_PlannerHasBestSearchPost(p), "HasBestSearchPost()", SEARCH_PATH_PLANNER_FILE,
                 "GetBestSearchPost", 0xa8);
    return &SP_AT(Unk_SearchPost, p, 0x8f0);
}

// @func 0x00220b50
Unk_PathWaypoints* GetBestSearchPostWaypointPath(Unk_SearchPathPlanner* p)
{
    RECON_ASSERT(Unk_PlannerHasBestSearchPost(p), "HasBestSearchPost()", SEARCH_PATH_PLANNER_FILE,
                 "GetBestSearchPostWaypointPath", 0xaf);
    return &SP_AT(Unk_PathWaypoints, p, 0x960);
}

// @func 0x00220bb0
void* GetBestTranslatedSearchGraphPath(Unk_SearchPathPlanner* p)
{
    RECON_ASSERT(Unk_PlannerHasBestSearchPost(p), "HasBestSearchPost()", SEARCH_PATH_PLANNER_FILE,
                 "GetBestTranslatedSearchGraphPath", 0xb6);
    return &SP_AT(U8, p, 0xd70);
}

// @func 0x002236a0
// qsort comparator (passed by 0x221910 and PostAnalyzeSearchPostBatch): records with bit 1 of byte
// +0x6c first, then by the float +0x34 descending.  The record type is UNRESOLVED.
int sub_02236a0(const void* pA, const void* pB)
{
    const U8* a = (const U8*)pA;
    const U8* b = (const U8*)pB;
    bool bFlag = (b[0x6c] & 2) != 0;
    if (!(a[0x6c] & 2)) {
        if (bFlag)
            return 1;
    } else if (!bFlag) {
        return -1;
    }
    float fa = *(const float*)(a + 0x34);
    float fb = *(const float*)(b + 0x34);
    if (fb > fa)
        return -1;
    return fa > fb;
}

// @func 0x00225bb0
// True when no live process holds the planner token.
bool sub_0225bb0()
{
    return Unk_ProcessFromHandle(g_1586a90) == NULL;
}

// @func 0x00225d10
void sub_0225d10(Unk_ProcessHandle hNpc)
{
    if (g_1586a90.m_pRec == hNpc.m_pRec && g_1586a90.m_id == hNpc.m_id) {
        g_1586a90.m_pRec = NULL;
        g_1586a90.m_id = 0;
    }
}

// @func 0x00226a90
// Caller 0x1d7e40.  Resets +0x1248 and the graph id +0x1260 (g_151a1c8, the invalid id).
void sub_0226a90(Unk_SearchPathPlanner* p)
{
    SP_AT(I32, p, 0x1248) = 0;
    SP_AT(U32, p, 0x1260) = g_151a1c8;
}

// @func 0x002277b0
// UNRESOLVED: four empty functions at the end of the TU (no callers found).
void sub_02277b0()
{
}

// @func 0x002277c0
void sub_02277c0()
{
}

// @func 0x002277d0
void sub_02277d0()
{
}

// @func 0x002277e0
void sub_02277e0()
{
}
#include "unk/ai-search-254.h"
using namespace Planner254;


// @func 0x00220340
void sub_0220340(U8* translated,const Path* path)
{
    translated[0]=0;
    at<U32>(translated,16)=g_151a1c8;
    translated[20]=0;
    at<I32>(translated,12)=2;   // Q14: stored after +0x10/+0x14, as in the original
    at<Path>(translated,32)=*path;
    translated[0x430]=1;
}


// @func 0x00220390
void sub_0220390(U8* translated,const U8* route,const Graph* graph)
{
    __builtin_memcpy(translated,route,21);
    Path& path=at<Path>(translated,32);
    path.m_count=0;
    for(int i=0;i<route[0];++i){
        V point=sub_02399e0(&graph->GetSearchNode(route[1+i]));
        if(path.m_count<64) path.m_points[path.m_count++]=point;
    }
    translated[0x430]=1;
}


// @func 0x002204a0
void sub_02204a0(Planner* p)
{
    U8* data=(U8*)p;
    at<U64>(p,8)=0;
    at<U32>(p,16)=0;
    for(int i=0;i<20;++i) clearPost(data+0x20+i*112);
    clearPost(data+0x8f0);
    at<Path>(p,0x960).m_count=0;
    data[0x11a0]=data[0xd70]=data[0xd84]=0;
    at<U64>(p,0x11a8)=0;
    at<U32>(p,0x11b0)=0;
    at<U32>(p,0xd80)=g_151a1c8;
    at<I32>(p,0xd7c)=at<I32>(p,0xd90)=0;
    clearPost(data+0x11d0);
    clearGraph(at<Graph>(p,0x1240));
    clearGraph(at<Graph>(p,0x1268));
    initZone254(&at<Unk_Zone>(p,0x1290));
    at<U32>(p,0x1330)=0;
    data[0x1760]&=0xf0;
    at<U32>(p,0x1764)=0;
    at<I32>(p,0x1768)=-1;
    __builtin_memset(data+0x176c,0,20);
    at<V>(p,0x1780).m=_mm_set_ps(1,0,0,0);
    at<V>(p,0x1790).m=_mm_setzero_ps();
    at<float>(p,0x17a0)=-1;
    at<U64>(p,0x17b0)=0;
    at<I32>(p,0x11c0)=0xc0000000;
    at<I32>(p,0x8e0)=0;
    at<I32>(p,0x132c)=-1;
}


// @func 0x00220840
void sub_0220840(Planner* p,Character* npc)
{
    at<U64>(p,8)=npc?at<U64>(npc,0x78):0;
    at<U32>(p,16)=npc?at<U32>(npc,0x8c):0;
    at<I32>(p,0x8e0)=0;
    at<float>(p,0x17b8)=0;
    at<I32>(p,0x132c)=-1;
    at<U16>(p,0x1740)=0;
    at<I32>(p,0x1744)=0;
    at<NavPolyHandle>(p,0x17b0)=NavPolyHandle(nullptr);
    at<I32>(p,0x1324)=0;
    sub_023e4a0((U8*)p+0x1240,64,96);
    sub_0226a90(p);
    at<I32>(p,0)=at<I32>(p,0x17bc)=0x12345678;
    at<U8>(p,0x1320)=0;
    at<I32>(p,0x11c0)=0xc0000000;
    clearPost((U8*)p+0x11d0,true);
    at<void*>(p,0x1748)=at<void*>(p,0x1750)=nullptr;
}


// @func 0x002233c0
I32 sub_02233c0(const Node* n,int i)
{
    RECON_ASSERT(i>=0 && i<n->m_numLinkedNodes,"index >= 0 && index < m_numLinkedNodes",SEARCH_GRAPH_H_FILE,"GetLinkedNodeIndex",0xd1);
    RECON_ASSERT(n->m_numLinkedNodes<=8,"m_numLinkedNodes <= kMaxNumLinkedNode",SEARCH_GRAPH_H_FILE,"GetLinkedNodeIndex",0xd2);
    RECON_ASSERT(n->m_linkedNodes[i]<128,"m_linkedNodesIndex[index] < 0x80",SEARCH_GRAPH_H_FILE,"GetLinkedNodeIndex",0xd3);
    return n->m_linkedNodes[i];
}


// @func 0x002234a0
bool sub_02234a0(Planner*,Unk_SpNodeCriteria* out,U32 id)
{
    const char* name="BuildSearchPostRoughCriteria";
    RECON_ASSERT(out,"outPostCriteria",SEARCH_PATH_PLANNER_FILE,name,0x717);
    return setup(out,id,name,0x723);
}


// @func 0x002235e0
float sub_02235e0(Planner*,Unk_SpNodeCriteria* set,const Unk_SearchPost* post,void* context)
{
    RECON_ASSERT(set,"postCriteria",SEARCH_PATH_PLANNER_FILE,"CalculateRoughPostCost",0x54e);
    float sum=0;
    for(int i=0;i<set->m_count;++i){
        auto item=set->m_criteria[i];
        float w=item->vf_18();
        if(w>0) sum+=item->CalcCost(post,context)*w;
    }
    return sum;
}


// @func 0x00223970
void sub_0223970(Planner* p)
{
    U8* data=(U8*)p;
    at<I32>(p,0x8e0)=0;
    clearPost(data+0x8f0,true);
    at<Path>(p,0x960).m_count=0;
    data[0x11a0]=data[0xd70]=data[0xd84]=0;
    at<U32>(p,0xd80)=g_151a1c8;
    at<I32>(p,0xd7c)=at<I32>(p,0xd90)=0;
    at<I32>(p,0x132c)=-1;
    at<I32>(p,0x1330)=0;
    data[0x1741]=0;
    at<I32>(p,0x1324)=0;
    for(int i=0;i<20;++i) clearPost(data+32+i*112,true);
}


// @func 0x00224700
bool sub_0224700(Planner* p,Character* npc)
{
    U8* data=(U8*)p;
    if(at<I32>(p,0x8e0)<=0 || at<I32>(p,0x132c)<0){
        at<I32>(p,0x1744)=4;
        at<U16>(p,0x1740)=0;
        return false;
    }
    if(at<I32>(p,0x11c0)>0) GetContextProcess();
    copyPost(data+0x8f0,data+32+at<I32>(p,0x132c)*112);
    at<Path>(p,0x960)=at<Path>(p,0x1330);
    sub_0224d40(npc,&at<Path>(p,0x960),data+0xd70);
    at<I32>(p,0x11c0)=at<I32>(at<void*>(GetContextProcess(),0xb0),16);
    at<I32>(p,0x1744)=4;
    at<U16>(p,0x1740)=0x100;
    copyPost(data+0x11d0,data+0x8f0);
    return true;
}


// @func 0x00224660
bool ProcessPossibleSpots(Planner* p,Unk_Npc* npc)
{
    switch(at<U32>(p,0x1744)){
    case 0: return false;
    case 1:
        RECON_ASSERT(false,"0",SEARCH_PATH_PLANNER_FILE,"ProcessPossibleSpots",0x43c);
        return true;
    case 2: return true;    // jump-table entry 2 is 0x2246b5 (mov al,1)
    case 3: return sub_0224700(p,(Character*)npc);
    case 4: return true;
    default:
        RECON_ASSERT(false,"0",SEARCH_PATH_PLANNER_FILE,"ProcessPossibleSpots",0x44e);
        return false;
    }
}


// @func 0x00225b50
float sub_0225b50(Planner*,const Path* path,const V* point)
{
    float distance=path->sub_0897cd0(*point);
    return distance<=0 ? 0.f : distance/1.5f;
}


// @func 0x00225b80
bool sub_0225b80(Planner*,Character* npc,bool skip)
{
    // Q14: The comparison loads FLT_MAX indirectly from the shared constant.
    extern const float g_112f01c;   // [V] FLT_MAX
    return !skip && !(at<float>(sub_00b8630(npc),0x80)>=g_112f01c);
}


// @func 0x00225c30
void RegisterSearchPathPlannerToken(Unk_ProcessHandle handle)
{
    RECON_ASSERT(sub_0225bb0(),"sm_pathPlannerToken.ToProcess() == NULL",SEARCH_PATH_PLANNER_FILE,"RegisterSearchPathPlannerToken",0x632);
    g_1586a90=handle;
}


// @func 0x00225d30
bool sub_0225d30(Planner* p,StringId32 id,const U32* wanted)
{
    Character* npc=owner(p);
    if(!npc || at<float>(sub_00b8630(npc),0x80)>=__FLT_MAX__ || !id) return false;
    auto group=at<Unk_SearchCoordGroup*>(npc,0xeb8);
    if(!group || at<U32>(group,0x51e8)==g_151a1c8 || at<U32>(group,0x51e8)!=*wanted) return false;
    auto region=sub_01f5320(group,id);
    return region && at<U32>(region,0x78)!=g_151a1c8 &&
           at<U32>(region,0x78)==*wanted && at<int>(region,0x74)<16;
}


// @func 0x00226ab0
void sub_0226ab0(Planner* p,const Unk_NavPoly* poly,Unk_AiFrame frame)
{
    Graph& graph=at<Graph>(p,0x1240);
    if(!poly || graph.m_graphId==g_151a1c8 || graph.GetNumSearchNodes()<=0) return;
    int index=sub_023d8f0(&graph,NavPolyHandle(poly));
    if(index!=-1) sub_023db50(&graph,index,frame);
}


// @func 0x00226b70
bool sub_0226b70(Planner*,Unk_SpPathCriteria* out,U32 id)
{
    const char* name="BuildSearchGraphNodePathCriteria";
    RECON_ASSERT(out,"outPathCriteria",SEARCH_PATH_PLANNER_FILE,name,0x730);
    return setup(out,id,name,0x73c);
}


// @func 0x00224d40
void sub_0224d40(Character* npc,const Path* path,U8* translated)
{
    auto nav=sub_08693c0((Unk_NavCharacter*)npc);
    V first=path->m_points[0];
    RECON_ASSERT((U32)path->m_count<=64,"m_count >= 0 && m_count <= kMaxCount",
                 "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
    int count=(U32)path->m_count<=64 ? path->m_count : 0;
    int start=1;
    // Search ahead by doubling, then refine the first obstructed interval.
    for(int test=2;start<9 && count>=3;){
        if(test<count && nav->sub_089f670(first,path->m_points[test])){
            start=test;
            test*=2;
            continue;
        }
        while(start+1<test){
            int mid=(start+test)/2;
            if(mid<count && nav->sub_089f670(first,path->m_points[mid])){
                start=mid;
                test=mid+2;
                break;
            }
            test=mid;
        }
        if(start+1>=test) break;
    }
    Path shortened;
    shortened.m_points[0]=first;
    shortened.m_count=1;
    for(int i=start;i<count && shortened.m_count<64;++i)
        shortened.m_points[shortened.m_count++]=path->m_points[i];
    sub_0220340(translated,&shortened);
    at<U64>(translated,0x438)=npc?at<U64>(npc,0x78):0;
    at<U32>(translated,0x440)=npc?at<U32>(npc,0x8c):0;
}


// @func 0x002236e0
bool sub_02236e0(Planner* p,Character* npc,Graph* g,U8* out,I32* count,I32 cap)
{
    if(g->m_graphId==g_151a1c8) return false;
    return sub_0221910(p,npc,g,nullptr,0xff00000000ULL,g->m_graphId,nullptr,out,count,cap,-1.f);
}


// @func 0x00223740
bool sub_0223740(Planner* p,Character* npc,Graph* g,U32 id,const U32* wanted,U8* out,I32* count,I32 cap)
{
    auto group=at<Unk_SearchCoordGroup*>(npc,0xeb8);
    if(!id || !group || g->m_graphId==g_151a1c8) return false;
    auto region=sub_01f5320(group,id);
    if(!region || *wanted==g_151a1c8 || *wanted!=at<U32>(region,0x78) || g->m_graphId!=*wanted) return false;
    return sub_0221910(p,npc,g,(U8*)region+20,0xff00000000ULL|id,*wanted,nullptr,out,count,cap,-1.f);
}


// @func 0x00223840
bool sub_0223840(Planner* p,Character* npc,Graph* g,const V* center,U8* out,I32* count,I32 cap,float radius)
{
    RECON_ASSERT(UnkV_Dot3(center->m,center->m)[0]>.01f,"DistSqr(regroupCenter, kOrigin) > 0.01f",SEARCH_PATH_PLANNER_FILE,"GatherRegroupGraphTarget",0x364);
    RECON_ASSERT(radius>0,"regroupRadius > 0.f",SEARCH_PATH_PLANNER_FILE,"GatherRegroupGraphTarget",0x365);
    if(g->m_graphId==g_151a1c8) return false;
    return sub_0221910(p,npc,g,nullptr,0xff00000000ULL,~0u,center,out,count,cap,radius);
}


// @func 0x00224530
void sub_0224530(const U8* points,I32 num,U8* out,I32* count,I32 cap)
{
    const char* name="AddPossiblePointsToLockedSpots";
    RECON_ASSERT(*count>=0 && *count<=cap,"*numOutput >= 0 && *numOutput <= maxNum",SEARCH_PATH_PLANNER_FILE,name,0x60d);
    for(int i=0;i<num && *count<cap;++i){
        copyPost(out+112 * (*count),points+112*i);
        ++*count;
    }
    RECON_ASSERT(*count>=0 && *count<=cap,"*numOutput >= 0 && *numOutput <= maxNum",SEARCH_PATH_PLANNER_FILE,name,0x613);
}


// @func 0x00223d90
I32 sub_0223d90(Planner*,const Unk_SearchPointsRequest* req,const V*,U8* out,I32 cap)
{
    alignas(16) U8 points[64][112];
    for(auto& d:points) clearPost(d);
    int num=0,count=0;
    for(int i=0;i<req->field_30 && num<64;++i){
        auto d=points[num++];
        at<V>(d,16)=at<V>(req,16+i*16);
        at<int>(d,0)=1;
        d[60]=req->field_00_0;
        at<U32>(d,64)=req->field_04;
        at<NavPolyHandle>(d,40)=NavPolyHandle(nullptr);
        at<int>(d,96)=2;
    }
    if(num) sub_0224530(points[0],num,out,&count,cap);
    RECON_ASSERT(count>0,"numOutput > 0",SEARCH_PATH_PLANNER_FILE,"RequestScriptedSearchPointsInternal",0x3da);
    return count;
}


// @func 0x00223ff0
I32 sub_0223ff0(Planner* p,Character* npc,U8* out,I32,const Unk_SearchTargetParams* params)
{
    alignas(16) U8 points[36*112];
    for(int i=0;i<36;++i) clearPost(points+i*112);
    int num=0,count=0;
    auto group=at<Unk_SearchCoordGroup*>(npc,0xeb8);
    RECON_ASSERT(params->m_b0 ^ params->m_b1 ^ (params->m_mode>>1),
        "params.m_useSearchSubGraph ^ params.m_useIndividualGraph ^ params.m_useRegroupGraph",SEARCH_PATH_PLANNER_FILE,"RequestLockedSearchPointsInternal",0x3e6);
    if(params->m_b1 && group && sub_0223740(p,npc,&at<Graph>(group,0x51c8),params->field_04,&params->field_08,points,&num,36))
        sub_0224530(points,num,out,&count,20);
    if(params->m_b0){
        auto start=__rdtsc();
        num=0;
        if(sub_02236e0(p,npc,&at<Graph>(p,0x1240),points,&num,36))
            sub_0224530(points,num,out,&count,20);
        auto cycles=__rdtsc()-start;
        float ms=(float(cycles/g_153d958)+float(cycles%g_153d958)/float(g_153d958))*1000.f;
        if(ms>1) sub_0776d40(&g_1642b90,"SearchPathPlanner::GatherIndividualGraphTarget took too long (%0.2fms!)\n",ms);
    }
    if((params->m_mode&2) && group){
        num=0;
        if(sub_0223840(p,npc,&at<Graph>(group,0x51c8),&params->m_regroupCenter,points,&num,36,params->m_regroupRadius))
            sub_0224530(points,num,out,&count,20);
    }
    return count;
}


// @func 0x00223bb0
void RequestLockedSearchPoints(Planner* p,const Unk_SearchPointsRequest* req,const Unk_SearchTargetParams* params)
{
    sub_0223970(p);
    auto npc=owner(p);
    int& state=at<I32>(p,0x1744);
    if(!npc){ state=0; return; }
    state=1;
    V pos=at<BoundFrame>(npc,0xd0).GetLocatorWs().m_pos;
    auto out=(U8*)p+32;
    int& count=at<I32>(p,0x8e0);
    if(req->field_30>0){
        count=sub_0223d90(p,req,&pos,out,20);
        RECON_ASSERT(count>0,"m_numSearchPosts > 0",SEARCH_PATH_PLANNER_FILE,"RequestLockedSearchPoints",0x39a);
    }else count=sub_0223ff0(p,npc,out,20,params);
    if(count>0) at<Unk_SearchTargetParams>(p,0x1760)=*params;
    state=count>0?2:0;
    at<bool>(p,0x1740)=count>0;
}


// @func 0x00225000
float sub_0225000(Planner*,Unk_SpPathCriteria* set,const Unk_SearchPost* post,CostBreakdown* info,void* context)
{
    RECON_ASSERT(set,"pathCriteria",SEARCH_PATH_PLANNER_FILE,"CalculatePathCost2",0x56e);
    if(info) info->count=set->m_count;
    float total=0;
    for(int i=0;i<set->m_count;++i){
        auto item=set->m_criteria[i];
        float w=item->vf_18();
        float cost=w>0?item->CalcCost(post,context):0;
        float value=w>0?w*cost:0;
        if(info){
            RECON_ASSERT(i<=14,"iCriterion <= DC::kAiSearchPathCriterionTypeCount",SEARCH_PATH_PLANNER_FILE,"CalculatePathCost2",0x582);
            info->raw[i]=cost;
            info->weighted[i]=value;
            info->weight[i]=w;
            info->names[i]=StringToStringId(item->vf_20(),true);
        }
        total+=value;
    }
    return total;
}


// @func 0x002248a0
bool sub_02248a0(Planner* p,Character* npc,U32 index,const Unk_PathFindResults* result,Unk_SpPathCriteria* set,void* paths,bool flag)
{
    if((int)index<0 || (int)index>=at<int>(p,0x8e0)) return false;
    RECON_ASSERT(result,"pathHandle != NULL",SEARCH_PATH_PLANNER_FILE,"AnalyzeSearchPostPath",0x45e);
    auto post=(U8*)p+32+112*(I64)(I32)index;
    const auto& waypoints=at<Path>(result,0);
    int count=waypoints.m_count;
    RECON_ASSERT((U32)count<=64,"m_count >= 0 && m_count <= kMaxCount",
                 "../../shared/src\\gamelib/gameplay/nav/path-waypoints.h","GetWaypointCount",0x26);
    if(!at<U8>(result,0x422) || count<=0 || count>=64){
        post[108]&=~2;
        post[56]=255;
        at<float>(post,48)=-1;
        return false;
    }
    Path path=waypoints;
    at<U32>(post,32)=at<U32>(result,0x410);
    RECON_ASSERT(set,"pathCriteria != NULL",SEARCH_PATH_PLANNER_FILE,"AnalyzeSearchPostPath",0x485);
    alignas(16) U8 translated[0x450];
    sub_0224d40(npc,&path,translated);
    struct alignas(32) Context {
        Character* npc;
        Path* path;
        U8* translated;
        void* paths;
        Unk_SearchTargetParams* params;
        U32 action;
        bool flag,other;
    } ctx={npc,&path,translated,paths,&at<Unk_SearchTargetParams>(p,0x1760),at<U32>(post,32),flag,false};
    at<float>(post,52)=sub_0225000(p,set,(Unk_SearchPost*)post,nullptr,&ctx);
    post[56]=(U8)index;
    at<float>(post,48)=at<float>(result,0x430);
    post[108]|=2;
    return true;
}

// Median-of-three quicksort with an explicit interval stack and insertion sort for short runs.

// @func 0x002277f0
void sub_02277f0(U8* posts,int count,int (*compare)(const void*,const void*),int* stack,int bytes)
{
    int lo=0,hi=count-1,depth=0;
    auto item=[&](int i){ return posts+112*i; };
    alignas(16) U8 pivot[112];
    clearPost(pivot);
    for(;;){
        while(hi-lo>=7 && (depth+3)*4<=bytes){
            swapPost(item(lo+1),item((hi+lo)/2));
            if(compare(item(lo),item(hi))>0) swapPost(item(lo),item(hi));
            if(compare(item(lo+1),item(hi))>0) swapPost(item(lo+1),item(hi));
            if(compare(item(lo),item(lo+1))>0) swapPost(item(lo),item(lo+1));
            copyPost(pivot,item(lo+1));
            int left=lo+1,right=hi;
            for(;;){
                do ++left; while(left<hi && compare(item(left),pivot)<0);
                do --right; while(right>lo && compare(item(right),pivot)>0);
                if(left>=right) break;
                swapPost(item(left),item(right));
            }
            copyPost(item(lo+1),item(right));
            copyPost(item(right),pivot);
            if(hi-left>=right-1-lo){
                stack[++depth]=left;
                stack[++depth]=hi;
                hi=right-1;
            }else{
                stack[++depth]=lo;
                stack[++depth]=right-1;
                lo=left;
            }
        }
        for(int i=lo+1;i<=hi;++i){
            copyPost(pivot,item(i));
            int j=i;
            while(j>0 && compare(item(j-1),pivot)>0){
                copyPost(item(j),item(j-1));
                --j;
            }
            copyPost(item(j),pivot);
        }
        if(!depth) break;
        hi=stack[depth--];
        lo=stack[depth--];
    }
}


// @func 0x002251e0
void sub_02251e0(Planner* p,Character*,I32 first,U32 count,const Unk_PathFindResults** paths,I32 capacity)
{
    const char* name="PostAnalyzeSearchPostBatch";
    RECON_ASSERT((int)count>0,"numPostsToProcess > 0",SEARCH_PATH_PLANNER_FILE,name,0x4ad);
    int end=first+(int)count;
    RECON_ASSERT(end<=capacity,"startIndex + numPostsToProcess <= maxNumPathHandles",SEARCH_PATH_PLANNER_FILE,name,0x4af);
    auto posts=(U8*)p+32;
    auto head=posts+112*first;
    if(count>=2){
        ScopedTempAllocator temp("",0,"");
        sub_02277f0(head,count,sub_02236a0,new int[count*28],count*112);
    }
    int& best=at<int>(p,0x132c);
    float score=at<float>(head,52);
    if(best<0 ? !(score>0) : !(at<float>(posts+112*best,52)>score)) return;
    RECON_ASSERT(best<first,"m_intermediateSearchPostIndex < startIndex",SEARCH_PATH_PLANNER_FILE,name,0x4b7);
    if(first<0 || first>=at<int>(p,0x8e0)) return;
    int index=at<int8_t>(head,56);
    if(index<0 || index<first || index>end || !paths[index]) return;
    best=first;
    at<Path>(p,0x1330)=at<Path>(paths[index],0);
}


// @func 0x002253c0
float sub_02253c0(Character* npc,const void* translated,const void* paths,const Unk_PointCurve* curve,bool)
{
    at<BoundFrame>(npc,0xd0).GetLocatorWs();
    const Path& path=at<Path>(translated,32);
    float sum=0;
    for(int i=1;i<path.m_count;++i){
        auto& a=path.m_points[i-1];
        auto& b=path.m_points[i];
        for(U32 k=0;k<at<U32>(paths,0);++k){
            RECON_ASSERT((I32)k>=0 && (I32)k<at<int>(paths,0),"index >= 0 && index < m_npcCount",SEARCH_PATH_PLANNER_H_FILE,"GetSingleNpcPath",0x13e);
            auto route=at<void**>(paths,8)[k];
            auto other=Unk_ProcessFromHandleNoMark(at<Unk_ProcessHandleRec*>(route,0x438),at<U32>(route,0x440));
            if(!other || other==(Process*)npc) continue;
            const auto& peer=at<Path>(route,32);
            for(int j=1;j<peer.m_count;++j){
                auto& c=peer.m_points[j-1];
                auto& d=peer.m_points[j];
                V hit;
                const V *x=&b,*y=&d;
                if(distance(a,b,d)>=2.f && distance(c,d,b)>=2.f){
                    if(__builtin_fabsf(b.m[1]-d.m[1])>=2.f || !sub_01d9580(&a,&b,&c,&d,&hit)) continue;
                    x=y=&hit;
                }
                float ta=sub_0225b50(nullptr,&path,x);
                float tb=sub_0225b50(nullptr,&peer,y);
                sum+=sub_0866810(curve,__builtin_fabsf(ta-tb));
            }
        }
    }
    return sum;
}


// @func 0x00225e60
void sub_0225e60(Planner* p)
{
    if(!at<void*>(p,0x1268) || !at<void*>(p,0x1278)) return;
    auto npc=owner(p);
    if(!npc) return;
    auto poly=currentPoly(npc);
    if(!poly) return;
    auto zone=currentZone(npc);
    if(zone){
        auto mesh=sub_08990d0(&at<Unk_NavMeshHandle>(poly,0x58));
        V center=worldPoint(mesh,sub_089b430(poly));
        if(!sub_0239750(zone,&center,2.f)){
            Unk_NavPoly* candidate=nullptr;
            if(sub_0374f10(&candidate,zone,at<BoundFrame>(npc,0xd0).GetParentSpace(),10))
                poly=candidate;
        }
    }
    sub_023b380(NavPolyHandle(poly),zone,&at<Graph>(p,0x1268),false);
}


// @func 0x00226070
bool sub_0226070(Planner* p,bool checkTarget)
{
    auto npc=owner(p);
    if(!npc) return false;
    auto poly=currentPoly(npc);
    if(!poly) return false;
    auto mesh=sub_08990d0(&at<Unk_NavMeshHandle>(poly,0x58));
    auto zone=currentZone(npc);
    Graph& graph=at<Graph>(p,0x1240);
    bool targetSeed=false;
    if(graph.m_graphId!=g_151a1c8 && graph.GetNumSearchNodes()>=2 &&
       (zone!=nullptr)==at<bool>(p,0x1320) &&
       (!zone || equalZone254(&at<Unk_Zone>(p,0x1290),*zone,1.f)) &&
       (I32)(at<U32>(at<void*>(GetContextProcess(),0xb0),16)-graph.m_graphId)<30000){
        int visited=0,n=graph.GetNumSearchNodes();
        for(int i=0;i<n;++i) visited+=graph.GetSearchNode(i).m_lastVisitTime>0;
        if(float(visited)/float(n)<.6f){
            if(checkTarget){
                auto entity=sub_009c740(npc);
                Process* target=entity?Unk_ProcessFromHandle(at<Unk_ProcessHandle>(entity,0x38)):nullptr;
                if(target && at<U32>(target,0x30)==0xa5a63e9b){
                    auto other=sub_08991d0(&at<NavPolyHandle>(sub_049c950(target),0x6c0));
                    if(other){
                        int node=sub_023d8f0(&graph,NavPolyHandle(other));
                        int edge=sub_023da20(&graph,NavPolyHandle(other));
                        if(node==-1 && edge==-1){
                            poly=other;
                            targetSeed=true;
                        }
                    }
                }
            }
            if(!targetSeed) return true;
        }
    }
    if(zone && !targetSeed){
        V local=sub_089b430(poly);
        V center=worldPoint(mesh,local);
        const V offsets[]={
            _mm_setzero_ps(),_mm_set_ss(2),_mm_set_ss(-2),
            _mm_setr_ps(0,0,2,0),_mm_setr_ps(0,0,-2,0)
        };
        for(auto offset:offsets){
            V sample=worldPoint(mesh,local.m+offset.m);
            if(sub_0239750(zone,&sample,.5f)) continue;
            Unk_NavPoly* candidate=nullptr;
            for(int i=0;i<8;++i){
                if(!sub_0374f10(&candidate,zone,at<BoundFrame>(npc,0xd0).GetParentSpace(),3)) continue;
                poly=candidate;
                if(sub_0239750(zone,&center,0)) break;
            }
            break;
        }
        at<I32>(p,0x1290)=at<I32>(zone,0);
        __builtin_memcpy((U8*)p+0x1298,(U8*)zone+8,20);
        at<BoundFrame>(p,0x12b0)=at<BoundFrame>(zone,0x20);
        at<U64>(p,0x1310)=at<U64>(zone,0x80);
        at<bool>(p,0x1320)=true;
    }
    return sub_023b380(NavPolyHandle(poly),zone,&graph,false);
}


// @func 0x00220c10
I32 sub_0220c10(Planner* p,const V* point,Graph* graph,const U8* subset,
    Poly** frontier,int num,Poly** visited,int* used,int cap,U8 depth,U8 limit,bool flag)
{
    const char* name="FindNearestNavPolyOnSearchGraphRecursively";
    Poly* next[64]={};
    int count=0;
    for(int i=0;i<num;++i){
        if(!frontier[i]) continue;
        Poly *neighbors[16],*taps[8],*links[8];
        int n=0,t=0,l=0;
        if(!sub_02392e0(frontier[i],true,true,true,neighbors,&n,16,taps,&t,8,links,&l,8)) continue;
        RECON_ASSERT(n<16,"numLinkedPolys < sc_maxNumLinkedPolys",SEARCH_PATH_PLANNER_FILE,name,0xfe);
        RECON_ASSERT(t<8,"numTapDestPolys < sc_maxNumTapDestPolys",SEARCH_PATH_PLANNER_FILE,name,0xff);
        RECON_ASSERT(l<8,"numLinkedNavMeshPolys < sc_maxNumLinkedNavMeshPoly",SEARCH_PATH_PLANNER_FILE,name,0x100);
        auto collect=[&](Poly** list,int size){
            for(int j=0;j<size && count<63;++j){
                auto poly=list[j];
                if(poly && !(at<U8>(poly,0x61)&128) && sub_0238a90(visited,*used,poly)==-1)
                    next[count++]=poly;
            }
        };
        collect(neighbors,n);
        collect(taps,t);
        collect(links,l);
    }
    RECON_ASSERT(count<64,"numCurIteration < sc_maxNumCurIterationPolys",SEARCH_PATH_PLANNER_FILE,name,0x133);
    int best=-1;
    float minDist=__FLT_MAX__;
    for(int i=0;i<count;++i){
        RECON_ASSERT(next[i],"arrCurIterationPolys[ii] != NULL",SEARCH_PATH_PLANNER_FILE,name,0x13a);
        if(at<U8>(next[i],0x61)&128) continue;
        NavPolyHandle handle(next[i]);
        int index=sub_023d8f0(graph,handle);
        if(index!=-1){
            if(subset && sub_023ea70(subset,index)==-1) continue;
            auto delta=sub_02399e0(&graph->GetSearchNode(index)).m-point->m;
            float d=UnkV_Dot3(delta,delta)[0];
            if(d<minDist){ minDist=d; best=index; }
        }
        sub_0238cd0(sub_08991d0(&handle),visited,used,cap,flag,depth);
        RECON_ASSERT(*used<=cap,"(*numAllVisited) <= maxNumVisited",SEARCH_PATH_PLANNER_FILE,name,0x151);
    }
    if(best>=0 || depth>limit || count>63) return best;
    return sub_0220c10(p,point,graph,subset,next,count,visited,used,cap,depth+1,limit,flag);
}


// @func 0x002212b0
I32 sub_02212b0(Planner* p,const V* pos,Poly* poly,Graph* graph,const U8* subset,U8 limit,bool flag)
{
    Poly* visited[512];
    int count=1;
    visited[0]=poly;
    return sub_0220c10(p,pos,graph,subset,&poly,1,visited,&count,512,1,limit,flag);
}


// @func 0x00221340
bool sub_0221340(Planner* p,Poly* poly,const V* pos,Graph* graph,const U8*,int* result,bool flag)
{
    if(!poly) return false;
    int index=sub_023d8f0(graph,NavPolyHandle(poly));
    if(index==-1){
        int edge=sub_023da20(graph,NavPolyHandle(poly));
        index=sub_02212b0(p,pos,poly,graph,nullptr,3,flag);
        if(edge==-1 && index<0) return false;
    }
    *result=index;
    return true;
}


// @func 0x00221450
void sub_0221450(const Index* entry,Index* array,I32* count,I32 cap)
{
    if(*count>=cap) return;
    auto validate=[&](){
        if(!g_1520754[0x43]) return;
        for(int i=1;i<*count;++i)
            RECON_ASSERT(array[i-1].node<array[i].node,"array[ii] < array[ii + 1]",SEARCH_PATH_PLANNER_FILE,"ValidateBinaryIndexArray",0x1c0);
    };
    validate();
    int lo=0,hi=*count;
    while(lo<hi){
        int mid=(lo+hi)/2;
        if(entry->node==array[mid].node) return;
        if(entry->node<array[mid].node) hi=mid; else lo=mid+1;
    }
    for(int i=*count;i>lo;--i) array[i]=array[i-1];
    array[lo]=*entry;
    ++*count;
    RECON_ASSERT(*count<=cap,"(*numArray) <= maxNum",SEARCH_PATH_PLANNER_FILE,"AddToBinaryIndexArray",0x23c);
    validate();
}


// @func 0x00226cb0
void sub_0226cb0(Graph* graph,I32 depth,Unk_SearchRegion* regions,I32 regionCount,
    I32 selected,I32 start,I32 cap,void* out,I32* written)
{
    const char* name="BuildSearchGraphPath";
    RECON_ASSERT(out,"outSearchPaths",SEARCH_PATH_PLANNER_FILE,name,0x787);
    RECON_ASSERT(written,"outNumSearchPaths",SEARCH_PATH_PLANNER_FILE,name,0x788);
    if(graph->m_graphId==g_151a1c8) return;
    Route current[64],next[64];
    const U8* subset=regions && selected>=0 && selected<regionCount ? (U8*)regions+288*selected+20 : nullptr;
    RECON_ASSERT(cap<=64,"maxNumPaths <= sc_maxInputPaths",SEARCH_PATH_PLANNER_FILE,name,0x797);
    RECON_ASSERT(start>=0 && start<graph->GetNumSearchNodes(),"startNodeIndex >= 0 && startNodeIndex < searchGraph.GetNumSearchNodes()",SEARCH_PATH_PLANNER_FILE,name,0x79a);
    const auto& root=graph->GetSearchNode(start);
    if(subset && sub_023ea70(subset,start)==-1) return;
    int size=0;
    for(int i=0;i<root.GetNumLinkNodes();++i){
        int link=sub_02233c0(&root,i);
        if(subset && sub_023ea70(subset,link)==-1) continue;
        graph->GetSearchNode(link);
        Route& route=current[size++];
        route.count=2;
        route.nodes[0]=start;
        route.nodes[1]=link;
        route.id=graph->m_graphId;
        route.type=route.flags=0;
        if(*written>=cap) break;
    }
    int num=0;
    for(int round=1;round<depth && size<cap;++round){
        num=0;
        for(int i=0;i<size && num<64;++i){
            auto& route=current[i];
            if(route.count>=8 || (route.flags&1)) continue;
            // Checksum Match: both valid and equal, tested as graph valid, equal, route valid (0x22766f..0x227680).
            RECON_ASSERT(graph->m_graphId!=g_151a1c8 && graph->m_graphId==route.id && route.id!=g_151a1c8,
                         "searchGraph.GetChecksum().Match(inputPath.GetChecksum())",SEARCH_PATH_PLANNER_FILE,"GenerateNewSearchGraphPath",0x753);
            const auto& node=graph->GetSearchNode(route.nodes[route.count-1]);
            int before=num;
            for(int j=0;j<node.GetNumLinkNodes() && num<64;++j){
                int link=sub_02233c0(&node,j);
                bool seen=false;
                for(int k=0;k<route.count;++k) if(route.nodes[k]==link) seen=true;
                if(seen || (subset && sub_023ea70(subset,link)==-1)) continue;
                auto& extended=next[num++];
                extended=route;
                extended.nodes[extended.count++]=link;
                RECON_ASSERT(extended.count<=8,"newPath.m_numIndices <= AiSearchGraphPath::kMaxNodes",SEARCH_PATH_PLANNER_FILE,"GenerateNewSearchGraphPath",0x76f);
            }
            if(num==before){
                next[num]=route;
                next[num++].flags|=1;
            }
        }
        size=num;
        for(int i=0;i<size;++i) current[i]=next[i];
    }
    *written=num;
    for(int i=0;i<num;++i) __builtin_memcpy((U8*)out+24*i,next+i,21);
}


// @func 0x00221910 sym=_Z11sub_0221910P21Unk_SearchPathPlannerP9CharacterP15Unk_SearchGraphPhmjPK8Unk_Vec4S5_Piif
bool sub_0221910(Planner* p,Character* npc,Graph* graph,U8* subset,U64 region,U32 graphId,
    const V* center,U8* out,I32* count,I32 cap,float radius)
{
    if(graph->m_graphId==g_151a1c8) return false;
    V pos=at<BoundFrame>(npc,0xd0).GetLocatorWs().m_pos;
    auto poly=currentPoly(npc);
    const char* name="GatherSearchTargetFromGraphInternal";
    if(center) RECON_ASSERT(radius>0,"regroupRadius > 0.f",SEARCH_PATH_PLANNER_FILE,name,0x271);
    if(!poly) return false;
    auto add=[&](int index,int subIndex){
        const auto& node=graph->GetSearchNode(index);
        V point=sub_02399e0(&node);
        RECON_ASSERT(out,"arrLocked",SEARCH_PATH_PLANNER_FILE,"TryAddNewPossibleLockedSpotWs",0xbe);
        RECON_ASSERT(count,"numLocked",SEARCH_PATH_PLANNER_FILE,"TryAddNewPossibleLockedSpotWs",0xbf);
        auto d=pos.m-point.m;
        if(*count>=cap || UnkV_Dot3(d,d)[0]<1.f) return;
        auto post=out+112*(*count)++;
        at<int>(post,0)=2;
        at<V>(post,16)=point;
        at<NavPolyHandle>(post,40)=at<NavPolyHandle>(&node,0);
        post[60]=0;
        at<float>(post,64)=-1;
        at<U32>(post,68)=(U32)region;
        post[72]=subset?(U8)subIndex:(U8)(region>>32);
        at<U32>(post,76)=graphId;
        post[80]=index;
        post[84]=post[104]=0;
        at<U32>(post,96)=2;
        at<U32>(post,100)=g_151a1c8;
    };
    int start=sub_02212b0(p,&pos,poly,graph,subset,5,false);
    if(start<0){
        int n=subset?at<int>(subset,96):graph->GetNumSearchNodes();
        for(int i=0;i<n && *count<cap;++i) add(subset?subset[i]:i,i);
    }else{
        sub_02399e0(&graph->GetSearchNode(start));
        graph->GetNumSearchNodes();
        RECON_ASSERT(cap<=64,"sc_maxNumSearchNodes >= maxNum",SEARCH_PATH_PLANNER_FILE,name,0x28e);
        // Keep traversable neighbors outside the requested subgraph in the frontier.
        Index visited[64],frontier[64],next[64];
        int used=0,n=1;
        frontier[0]={(U8)start,1};
        auto contains=[](Index* list,int length,int key){
            int lo=0,hi=length;
            while(lo<hi){
                int mid=(lo+hi)/2;
                if(list[mid].node==key) return true;
                if(list[mid].node<key) lo=mid+1; else hi=mid;
            }
            return false;
        };
        for(int pass=0;pass<16;++pass){
            int num=0;
            for(int i=0;i<n;++i){
                const auto& node=graph->GetSearchNode(frontier[i].node);
                for(int j=0;j<node.GetNumLinkNodes();++j){
                    int link=sub_02233c0(&node,j);
                    if(contains(visited,used,link) || contains(frontier,n,link)) continue;
                    if(center){
                        auto delta=center->m-sub_02399e0(&node).m;
                        if(UnkV_Dot3(delta,delta)[0]>(radius+2)*(radius+2)) continue;
                    }
                    Index entry={(U8)link,(U8)(!subset || sub_023ea70(subset,link)!=-1)};
                    sub_0221450(&entry,next,&num,64);
                }
            }
            for(int i=0;i<n;++i) sub_0221450(frontier+i,visited,&used,64);
            int eligible=0;
            for(int i=0;i<used;++i) eligible+=visited[i].eligible!=0;
            if(eligible>=cap || used>=64 || !num) break;
            n=num;
            for(int i=0;i<n;++i) frontier[i]=next[i];
        }
        for(int i=0;i<used && *count<cap;++i){
            if(!visited[i].eligible) continue;
            int link=visited[i].node,subIndex=-1;
            if(subset){
                subIndex=sub_023ea70(subset,link);
                RECON_ASSERT(subIndex>=0,"iSubNode >= 0",SEARCH_PATH_PLANNER_FILE,name,0x2e0);
            }
            add(link,subIndex);
        }
    }
    ScopedTempAllocator temp("",0,"");
    Unk_SpNodeCriteria criteria;
    sub_02145a0(&criteria);
    sub_02234a0(p,&criteria,0x3858223f);
    struct Context { Character* npc; Graph* graph; U64 flags; } ctx={npc,graph,0};
    for(int i=0;i<*count;++i){
        auto post=out+112*i;
        at<float>(post,52)=sub_02235e0(p,&criteria,(Unk_SearchPost*)post,&ctx);
    }
    if(*count>=2){
        ScopedTempAllocator sortTemp("",0,"");
        sub_02277f0(out,*count,sub_02236a0,new int[28 * (*count)],112 * (*count));
    }
    return *count!=0;
}
