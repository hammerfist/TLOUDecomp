// t1ps4/src/game/ai/query/search-post-generator.cpp (TU 259, 0x22e610..0x22fb21, 19 functions;
// 19 reconstructed here).  Reconstruction by o55-gai-14.  Path from the assert strings
// ('c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/query/search-post-generator.cpp'); the
// header '.\game/ai/query/search-post-generator.h' is named by the inline HasPosts (0x22fab0).
//
// The search post generator: a PostGenerator (ailib, unk/ailib.h) that turns the locked search
// points of an NPC's search path planner (knowledge +0x120, unk/game-ai.h) into posts.  vtable
// 0x1496620 (19 slots: the 18 PostGenerator slots plus GetMaxDesiredPathfinds at +0x90).  At most
// 20 posts (kMaxNumProbes / SearchPathPlanner::kMaxNumSearchPosts, assert text), one raycast per
// post while ray testing is enabled (PostGenerator +0x08 bit 0: 'm_rayTestingEnabled' [N] assert
// in GatherRaycastBatch; the base header still calls it m_bit0) and one path find per post.
// Constructed by 0x12e200 and 0x133010 (other TUs).
//
// Names with image evidence (assert function names): PrepareForKick, CollectPosts,
// NumRaycastsPerPost, NumPathfindsPerPost, GetMaxDesiredRaycasts, GetMaxDesiredPathfinds,
// ProcessResults, HasPosts (search-post-generator.h).  The class name Unk_SearchPostGenerator is a
// placeholder (file name only).  The overrides keep the base's placeholder slot names.
//
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ailib.h"        // PostGenerator, Unk_AiProcessHandle
#include "unk/game-ai.h"      // Unk_SearchPathPlanner and its member helpers, sub_00c0c80

#define SEARCH_POST_GENERATOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/query/search-post-generator.cpp"
#define SEARCH_POST_GENERATOR_H_FILE ".\\game/ai/query/search-post-generator.h"

class Unk_SearchPostGenerator : public PostGenerator
{
public:
    enum
    {
        kNumBasicRays = 1,   // [N] assert 'iPost * kNumBasicRays + startIndex < kMaxNumProbes'; value [V] (no multiply)
        kMaxNumProbes = 20,  // [N] same assert; value [V] (cmp 0x14 at 0x22f285)
    };

    explicit Unk_SearchPostGenerator(Process* pOwner);

    virtual bool vf_00();                       // PrepareForKick
    virtual void vf_08();                       // CollectPosts
    virtual U32  vf_10();                       // GetMaxDesiredRaycasts
    virtual U32  NumRaycastsPerPost();
    virtual U32  NumPathfindsPerPost();
    virtual bool vf_28();                       // HasPosts (inline in search-post-generator.h)
    virtual U32  vf_38(U32 first, U32 count);   // KickRaycastBatch
    virtual void vf_40(U32 first, U32 count);   // GatherRaycastBatch
    virtual bool vf_48(U32 index);              // KickPathfindBatch
    virtual void vf_50(U32 pathfindIndex);      // GatherPathfindBatch
    virtual void vf_58();                       // ProcessResults
    virtual bool vf_60(Process*);
    virtual bool vf_68(Process*);
    virtual void vf_70();
    virtual U32  GetMaxDesiredPathfinds();      // +0x90, new in this class

    U8                  pad_1a01[0x1a10 - 0x1a01];
    Unk_AiProcessHandle m_hOwner;               // +0x1a10 [V] the NPC
};

// @func 0x0022e610
Unk_SearchPostGenerator::Unk_SearchPostGenerator(Process* pOwner)
    : PostGenerator(3), m_hOwner(pOwner)
{
}

// @func 0x0022e670
// PrepareForKick [N assert function name].  Ready once the NPC's planner waits for its path finds
// (step 2) with at least one locked search point.
bool Unk_SearchPostGenerator::vf_00()
{
    // The resolved owner is not tested: a dead handle reads +0x494 of NULL (original).
    Character* pNpc = (Character*)Unk_ProcessFromHandleNoMark(m_hOwner.m_pRec, m_hOwner.m_id);
    if (*((const U8*)pNpc + 0x494) & 2)   // UNRESOLVED: Character flag byte +0x494 bit 1
        return false;
    if (!sub_00c0c80(pNpc))
        return false;
    Unk_SearchPathPlanner* pPathPlanner = Unk_NpcSearchPathPlanner(pNpc);
    if (pPathPlanner == NULL)
        return false;
    if (Unk_PlannerProcessStep(pPathPlanner) != 2)   // eProcessStepRequestPathfind [N]
        return false;
    const I32 numLockedSearchPoints = Unk_PlannerNumSearchPosts(pPathPlanner);
    RECON_ASSERT(numLockedSearchPoints >= 0 && numLockedSearchPoints <= kMaxNumProbes,
                 "numLockedSearchPoints >= 0 && numLockedSearchPoints <= SearchPathPlanner::kMaxNumSearchPosts",
                 SEARCH_POST_GENERATOR_FILE, "PrepareForKick", 0x32);
    if (numLockedSearchPoints <= 0)
        return false;
    m_bPreparedForKick = true;
    return true;
}

// @func 0x0022e790
// CollectPosts [N assert function name]: one post per search post of the planner.
void Unk_SearchPostGenerator::vf_08()
{
    // The owner is read straight from the handle record (no validity test, no fences).
    Process* pNpc = m_hOwner.m_pRec->m_pProcess;
    if (g_177157b | g_177157c)
        CheckProcessAccessConflict(pNpc);
    if (g_177157d)
        RecordProcessAccess(pNpc, "", 0, "");
    Unk_SearchPathPlanner* pathPlanner = Unk_NpcSearchPathPlanner((Character*)pNpc);
    RECON_ASSERT(pathPlanner, "pathPlanner", SEARCH_POST_GENERATOR_FILE, "CollectPosts", 0x42);
    sub_06d3f30(Unk_PlannerNumSearchPosts(pathPlanner));
}

// @func 0x0022e840
U32 Unk_SearchPostGenerator::NumRaycastsPerPost()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", SEARCH_POST_GENERATOR_FILE, "NumRaycastsPerPost", 0x4c);
    return m_bit0 ? kNumBasicRays : 0;   // m_rayTestingEnabled [N]
}

// @func 0x0022e8a0
U32 Unk_SearchPostGenerator::NumPathfindsPerPost()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", SEARCH_POST_GENERATOR_FILE, "NumPathfindsPerPost", 0x52);
    return 1;
}

// @func 0x0022e8f0
// GetMaxDesiredRaycasts [N assert function name].
U32 Unk_SearchPostGenerator::vf_10()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", SEARCH_POST_GENERATOR_FILE, "GetMaxDesiredRaycasts", 0x58);
    return NumRaycastsPerPost() * kMaxNumProbes;   // INFERRED: which constant named 20
}

// @func 0x0022e950
U32 Unk_SearchPostGenerator::GetMaxDesiredPathfinds()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", SEARCH_POST_GENERATOR_FILE, "GetMaxDesiredPathfinds", 0x5e);
    return NumPathfindsPerPost() * kMaxNumProbes;   // INFERRED: which constant named 20
}

// @func 0x0022f820
// ProcessResults [N assert function name]: hands the planner on from step 2
// (eProcessStepRequestPathfind [N]) to step 3.
void Unk_SearchPostGenerator::vf_58()
{
    Character* pNpc = (Character*)Unk_ProcessFromHandleNoMark(m_hOwner.m_pRec, m_hOwner.m_id);
    if (pNpc == NULL)
        return;
    Unk_SearchPathPlanner* pathPlanner = Unk_NpcSearchPathPlanner(pNpc);
    if (pathPlanner == NULL)
        return;
    if (!Unk_PlannerFlag1740(pathPlanner))
        return;
    RECON_ASSERT(Unk_PlannerProcessStep(pathPlanner) == 2,
                 "pathPlanner->GetProcessStep() == SearchPathPlanner::eProcessStepRequestPathfind",
                 SEARCH_POST_GENERATOR_FILE, "ProcessResults", 0x170);
    Unk_PlannerProcessStep(pathPlanner) = 3;
}

// @func 0x0022fab0
// HasPosts [N assert function name, search-post-generator.h]: always asserts and answers false.
bool Unk_SearchPostGenerator::vf_28()
{
    RECON_ASSERT(0, "0", SEARCH_POST_GENERATOR_H_FILE, "HasPosts", 0x1b);
    return false;
}

// @func 0x0022faf0
// Empty override of PostGenerator slot +0x70 (the base clears +0x1a00).
void Unk_SearchPostGenerator::vf_70()
{
}

#include "unk/ai-post-common.h"
using namespace PostUtil;
struct Unk_SearchCoordGroup;
void sub_01dca90(Unk_SearchCoordGroup*,void*);
void sub_00cbdc0(Unk_NpcManager*,void*);
Process* sub_00c9250(Unk_NpcManager*,U32);
bool sub_0226b70(Unk_SearchPathPlanner*,Unk_SpPathCriteria*,U32);
bool sub_02248a0(Unk_SearchPathPlanner*,Character*,U32,const Unk_PathFindResults*,Unk_SpPathCriteria*,void*,bool);
void sub_02251e0(Unk_SearchPathPlanner*,Character*,I32,U32,const Unk_PathFindResults**,I32);



// @func 0x0022e9b0
U32 Unk_SearchPostGenerator::vf_38(U32 first,U32 count)
{
    auto npc=owner(m_hOwner);
    if(!npc) return 0;
    auto planner=Unk_NpcSearchPathPlanner(npc);
    if(!planner || !at<U8>(planner,0x1740)) return 0;
    if((I32)count<=0) return count;
    U32 n=Unk_PlannerNumSearchPosts(planner);
    auto job=(Unk_CastJob*)m_castJob;
    openCastPost(job,count,1,0x1000,0x18,nullptr,0);
    V from=slot<V>(npc,0x7f0);
    for(U32 i=0;i<count;++i) {
        I32 index=first+i;
        V a=_mm_setzero_ps(),b=_mm_setzero_ps();
        if(index>=0 && U32(index)<n) {
            RECON_ASSERT(index<Unk_PlannerNumSearchPosts(planner),"index >= 0 && index < m_numSearchPosts",
                         ".\\game/ai/knowledge/search-path-planner.h","GetSearchPost",0x188);
            a=from;
            b.m=at<V>(planner,0x30+index*0x70).m+_mm_setr_ps(0,at<float>(g_1520754,16),0,0);
            RECON_ASSERT(finite(a),"IsFinite(startWs)",SEARCH_POST_GENERATOR_FILE,"KickRaycastBatch",0x8b);
            RECON_ASSERT(finite(b),"IsFinite(endWs)",SEARCH_POST_GENERATOR_FILE,"KickRaycastBatch",0x8c);
        }
        sub_0935fd0(job,i,&a,&b);
    }
    U64 ignore[2]={};
    sub_0936160(job,0x10001a,0,ignore);
    sub_0935e50(job,"",0,"",count);
    return count;
}


// @func 0x0022ed00
bool Unk_SearchPostGenerator::vf_48(U32 index)
{
    auto paths=m_pathfinder.Data();
    RECON_ASSERT(!paths->m_numKickedPaths,"m_postPathfinder.IsClear()",SEARCH_POST_GENERATOR_FILE,"KickPathfindBatch",0xa1);
    RECON_ASSERT(m_numPosts<=48,"m_numCollectedPosts <= m_postPathfinder.GetMaxKickedPaths()",SEARCH_POST_GENERATOR_FILE,"KickPathfindBatch",0xa2);
    auto npc=owner(m_hOwner);
    if(!npc) return false;
    auto planner=Unk_NpcSearchPathPlanner(npc);
    if(!planner || !at<U8>(planner,0x1740)) return false;
    auto nav=sub_08693c0((Unk_NavCharacter*)npc);
    auto parent=npc->m_boundFrame.GetParentSpace();
    RECON_ASSERTF(!index,"false",SEARCH_POST_GENERATOR_FILE,"KickPathfindBatch",0xd6,"Trying to kick unknown post pathfind");
    if(index) return true;
    auto pos=npc->m_boundFrame.GetLocatorWs().m_pos;
    auto n=Unk_PlannerNumSearchPosts(planner);
    auto params=sub_089faf0(nav,*parent,npc,pos,V(_mm_setzero_ps()),NavPolyHandle(nullptr),NavPolyHandle(nullptr));
    auto& flags=at<U8>(&params,0x282);
    flags=(flags&0xdc)|0x20;
    paths->sub_06dbf40((const Unk_PathFindParams&)params);
    for(U32 i=0;i<m_numPosts;++i) {
        if(i>=U32(n)) continue;
        RECON_ASSERT(I32(i)>=0 && I32(i)<Unk_PlannerNumSearchPosts(planner),"index >= 0 && index < m_numSearchPosts",
                     ".\\game/ai/knowledge/search-path-planner.h","GetSearchPost",0x188);
        auto p=at<V>(planner,0x30+i*0x70);
        RECON_ASSERT(finite(p),"IsFinite(post.m_posWs)",SEARCH_POST_GENERATOR_FILE,"KickPathfindBatch",0xc8);
        Unk_NavMeshHandle mesh;
        sub_08990b0(&mesh,nullptr);
        paths->AddGoal(local(*parent,p),at<Unk_NavId>(planner,0x48+i*0x70),mesh.m_id);
    }
    paths->sub_06dce30();
    return true;
}


// @func 0x0022f140
void Unk_SearchPostGenerator::vf_40(U32 first,U32 count)
{
    auto npc=owner(m_hOwner);
    if(!npc) return;
    auto planner=Unk_NpcSearchPathPlanner(npc);
    if(!planner) return;
    U32 n=Unk_PlannerNumSearchPosts(planner);
    RECON_ASSERT(m_bit0,"m_rayTestingEnabled",SEARCH_POST_GENERATOR_FILE,"GatherRaycastBatch",0xf3);
    vf_60(npc);
    if(!at<U8>(planner,0x1740)) return;
    for(I32 i=0;i<I32(count);++i) {
        I32 index=first+i;
        RECON_ASSERT(U32(index)<20,"iPost * kNumBasicRays + startIndex < kMaxNumProbes",
                     SEARCH_POST_GENERATOR_FILE,"GatherRaycastBatch",0xfb);
        if(index<0 || U32(index)>=n) continue;
        RECON_ASSERT(index<Unk_PlannerNumSearchPosts(planner),"index >= 0 && index < m_numSearchPosts",
                     ".\\game/ai/knowledge/search-path-planner.h","GetSearchPostForModified",0x189);
        auto& flags=at<U8>(planner,0x8c+index*0x70);
        flags=(flags&~1)|!sub_0936800((Unk_CastJob*)m_castJob,i,0);
    }
}


// @func 0x0022f350
void Unk_SearchPostGenerator::vf_50(U32 index)
{
    RECON_ASSERT(index<NumPathfindsPerPost(),"pathfindIndex < NumPathfindsPerPost()",SEARCH_POST_GENERATOR_FILE,"GatherPathfindBatch",0x10c);
    auto npc=owner(m_hOwner);
    if(!npc) return;
    auto planner=Unk_NpcSearchPathPlanner(npc);
    if(!planner) return;
    if(at<U8>(planner,0x1740) && !index) {
        ScopedTempAllocator temp("",0,"");
        const Unk_PathFindResults* results[64]={};
        Unk_SpPathCriteria criteria;
        sub_0214600(&criteria);
        sub_0226b70(planner,&criteria,at<U32>(planner,0x176c));
        alignas(16) U8 members[0x90]={};
        if(auto group=at<Unk_SearchCoordGroup*>(npc,0xeb8)) sub_01dca90(group,members);
        else if(Unk_TypeRecordIsA(npc->field_38,&g_15790d0)) {
            Unk_NpcManagerAccess access;
            sub_00cbdc0(access.m_pMgr,members);
        }
        bool buddy=false;
        {
            Unk_NpcManagerAccess access;
            for(U32 i=0;i<at<U32>(access.m_pMgr,0);++i) {
                auto p=sub_00c9250(access.m_pMgr,i);
                if(p && (at<U8>(p,0x494)&2)) {buddy=true;break;}
            }
        }
        auto paths=m_pathfinder.Data();
        U32 count=m_numPosts<paths->m_numKickedPaths?m_numPosts:paths->m_numKickedPaths;
        for(U32 i=0;i<count;++i) {
            RECON_ASSERT(i<=64,"index <= sc_maxNumPathHandles",SEARCH_POST_GENERATOR_FILE,"GatherPathfindBatch",0x14a);
            paths->GetResult(i,&results[i]);
            RECON_ASSERT(i<=20,"index <= SearchPathPlanner::kMaxNumSearchPosts",SEARCH_POST_GENERATOR_FILE,"GatherPathfindBatch",0x14d);
            sub_02248a0(planner,npc,i,results[i],&criteria,members,buddy);
        }
        sub_02251e0(planner,npc,0,count,results,64);
    } else if(at<U8>(planner,0x1740))
        RECON_ASSERTF(false,"false",SEARCH_POST_GENERATOR_FILE,"GatherPathfindBatch",0x159,"Trying to gather unknown post pathfind");
    sub_06db250(&m_pathfinder);
}


// @func 0x0022f910
bool Unk_SearchPostGenerator::vf_68(Process* npc) {return selected(npc,0x252);}

// @func 0x0022f9e0
bool Unk_SearchPostGenerator::vf_60(Process* npc) {return selected(npc,0x251);}

// Each of the last three base vtable entries is a single ret.

// @func 0x0022fb00
void PostGenerator::vf_78() {}

// @func 0x0022fb10
void PostGenerator::vf_80() {}

// @func 0x0022fb20
void PostGenerator::vf_88() {}
