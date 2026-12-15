// t1ps4/src/game/ai/query/cover-post-generator.cpp (TU 258, 0x22b540..0x22e608, 20 functions;
// 20 reconstructed here).  Reconstruction by o55-gkn-1.  Path from the assert strings.
//
// The cover post generator: a PostGenerator (ailib, unk/ailib.h) for an NPC.  vtable 0x1496588
// (19 slots: the 18 PostGenerator slots plus GetMaxDesiredPathfinds at +0x90).  Each post (at
// most 40) takes m_1a80 * 3 + m_1be0 raycasts and one path find, two when the additional path
// find is enabled (m_1a30).
//
// Names with image evidence (assert function names): NumRaycastsPerPost, NumPathfindsPerPost,
// GetMaxDesiredRaycasts, GetMaxDesiredPathfinds, GatherRaycastBatch, GatherPathfindBatch,
// KickRaycastBatch; HasAdditionalPathfind (inline, assert text).  The class name
// Unk_CoverPostGenerator is a placeholder (file name only).  The overrides keep the base's
// placeholder slot names (vf_10, vf_50, ...); the evidence names are recorded in the database.
//
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ailib.h"        // PostGenerator, Unk_PostPathResult, Unk_AiProcessHandle
#include "unk/region.h"       // sub_085ffe0 (zone constructor)

#define COVER_POST_GENERATOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/query/cover-post-generator.cpp"

void initZone258(Unk_Zone*) asm("_ZN8Unk_ZoneC1Ev");
class Unk_CoverPostGenerator : public PostGenerator
{
public:
    enum { kMaxPosts = 40 };   // [V] factor of GetMaxDesired*; array sizes below [I]

    explicit Unk_CoverPostGenerator(Process* pOwner);

    virtual bool vf_00();
    virtual void vf_08();
    virtual U32  vf_10();                  // GetMaxDesiredRaycasts
    virtual U32  NumRaycastsPerPost();
    virtual U32  NumPathfindsPerPost();
    virtual U32  vf_38(U32 first, U32 count);   // KickRaycastBatch
    virtual void vf_40(U32 first, U32 count);   // GatherRaycastBatch
    virtual bool vf_48(U32 index);
    virtual void vf_50(U32 pathfindIndex);      // GatherPathfindBatch
    virtual void vf_58();
    virtual bool vf_60(Process*);
    virtual bool vf_68(Process*);
    virtual void vf_78();
    virtual void vf_80();
    virtual void vf_88();
    virtual U32  GetMaxDesiredPathfinds();      // +0x90, new in this class

    bool HasAdditionalPathfind() const { return m_1a30 != 0; }   // [N] assert text 'HasAdditionalPathfind()'

    U8                  pad_1a01[0x1a10 - 0x1a01];
    U32                 m_1a10;          // +0x1a10 [V] 0
    Unk_AiProcessHandle m_hOwner;        // +0x1a18 [V] the NPC
    U8                  pad_1a28[0x1a30 - 0x1a28];
    U8                  m_1a30;          // +0x1a30 [V] additional path find per post (whole byte tested)
    U8                  pad_1a31[0x1a80 - 0x1a31];
    I32                 m_1a80;          // +0x1a80 [V] raycast triples per post (signed: imul/idiv)
    U8                  pad_1a84[0x1be0 - 0x1a84];
    I32                 m_1be0;          // +0x1be0 [V] extra raycasts per post (1 tested)
    U8                  pad_1be4[0x1c10 - 0x1be4];
    float               m_1c10[4];       // +0x1c10 [V] (-45, 20, 85, 45)
    float               m_1c20;          // +0x1c20 [V] -15
    U8                  pad_1c24[0x1d00 - 0x1c24];
    U8                  m_zone[0x88];    // +0x1d00 [V] Unk_Zone (zone.cpp), constructed by sub_085ffe0
    U8                  pad_1d88[0x1dc4 - 0x1d88];
    I32                 m_1dc4[kMaxPosts];   // +0x1dc4 [V] 0xa0 bytes set to 0xff (-1 [I])
    U8                  pad_1e64[0x229c - 0x1e64];
    Unk_PostPathResult  m_229c[kMaxPosts];   // +0x229c [V] first path find's results
    float               m_26fc[kMaxPosts];   // +0x26fc [V] second path find: result +0x04
    float               m_279c[kMaxPosts];   // +0x279c [V] second path find: result +0x08
    bool                m_283c[kMaxPosts];   // +0x283c [V] second path find: flag 0x100000
};

// @func 0x0022b540
Unk_CoverPostGenerator::Unk_CoverPostGenerator(Process* pOwner)
    : PostGenerator(0), m_1a10(0), m_hOwner(pOwner)
{
    m_1c10[0] = -45.0f;
    m_1c10[1] = 20.0f;
    m_1c10[2] = 85.0f;
    m_1c10[3] = 45.0f;
    m_1c20 = -15.0f;
    initZone258((Unk_Zone*)m_zone);
    memset(m_1dc4, 0xff, sizeof(m_1dc4));
}

// @func 0x0022cb80
U32 Unk_CoverPostGenerator::NumRaycastsPerPost()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", COVER_POST_GENERATOR_FILE, "NumRaycastsPerPost", 0x1f6);
    return m_1a80 * 3 + m_1be0;
}

// @func 0x0022cbe0
U32 Unk_CoverPostGenerator::NumPathfindsPerPost()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", COVER_POST_GENERATOR_FILE, "NumPathfindsPerPost", 0x1fc);
    return HasAdditionalPathfind() ? 2 : 1;
}

// @func 0x0022cc40
// GetMaxDesiredRaycasts [N assert function name].
U32 Unk_CoverPostGenerator::vf_10()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", COVER_POST_GENERATOR_FILE, "GetMaxDesiredRaycasts", 0x202);
    return NumRaycastsPerPost() * kMaxPosts;
}

// @func 0x0022cca0
U32 Unk_CoverPostGenerator::GetMaxDesiredPathfinds()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", COVER_POST_GENERATOR_FILE, "GetMaxDesiredPathfinds", 0x208);
    return NumPathfindsPerPost() * kMaxPosts;
}

// @func 0x0022dcc0
// GatherPathfindBatch [N assert function name].  Copies the path-find results of every post:
// pass 0 into m_229c, pass 1 (the additional path find) into m_26fc / m_279c / m_283c.
// Nothing when the owner NPC is gone.
void Unk_CoverPostGenerator::vf_50(U32 pathfindIndex)
{
    RECON_ASSERT(pathfindIndex < NumPathfindsPerPost(), "pathfindIndex < NumPathfindsPerPost()",
                 COVER_POST_GENERATOR_FILE, "GatherPathfindBatch", 0x33e);
    if (Unk_ProcessFromHandleNoMark(m_hOwner.m_pRec, m_hOwner.m_id) == NULL)
        return;
    if (pathfindIndex == 1) {
        RECON_ASSERT(HasAdditionalPathfind(), "HasAdditionalPathfind()",
                     COVER_POST_GENERATOR_FILE, "GatherPathfindBatch", 0x354);
        for (U64 i = 0; i < m_numPosts; i++) {
            Unk_PostPathResult result;
            // UNRESOLVED: the original also passes ecx = 0, r8 = &(1, 0.5, 0, 1) and xmm0 = 0.5f;
            // GetResult (0x6dcea0, post-pathfinder.cpp) reads only the first three arguments and is
            // declared with two parameters, so they are not reproduced.
            m_pathfinder.Data()->GetResult((U32)i, &result);
            m_26fc[i] = result.m_04.m_v[0];
            m_279c[i] = result.m_04.m_v[1];
            m_283c[i] = (result.m_flags >> 20) & 1;
        }
    } else if (pathfindIndex == 0) {
        for (U64 i = 0; i < m_numPosts; i++) {
            // UNRESOLVED: extra arguments ecx = 0, r8 = &(0, 1, 0, 1), xmm0 = 0.0f, as above.
            m_pathfinder.Data()->GetResult((U32)i, &m_229c[i]);
        }
    }
}

// @func 0x0022e420
void Unk_CoverPostGenerator::vf_78()
{
}

// @func 0x0022e430
void Unk_CoverPostGenerator::vf_80()
{
}

// @func 0x0022e440
void Unk_CoverPostGenerator::vf_88()
{
}

#include "unk/ai-post-common.h"
#include "unk/ai-coordinator.h"
#include "unk/startup.h"
#include <float.h>
using namespace PostUtil;
bool inZone258(const Unk_Zone*,const V*,V*,float) asm("_ZNK8Unk_Zone11sub_0860500EPK8Unk_Vec4PS0_f");
BoundFrame zoneFrame258(const Unk_Zone*) asm("_ZNK8Unk_Zone13GetBoundFrameEv");
bool sub_00ad9b0(Character*);
bool sub_009f880(const Character*);
bool sub_0bebb00(const Unk_TypeRecord*,U32);
U32 sub_00b1e60(Character*,Unk_Vec4*,float*,U32);
Character* GetPlayer(I32);
void* sub_0898540(void*);
struct Unk_CoverActionPack;
V sub_0898c70(const Unk_CoverActionPack*);
static V coverPosition258(Process* p) {return at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;}
static V towards258(V start,V end,float amount) {
    auto delta=end.m-start.m;
    auto n=UnkV_Dot3(delta,delta);
    auto dir=UnkV_NormalizeOr(delta,n,_mm_set_ss(1));
    return start.m+dir*_mm_min_ps(UnkV_SafeSqrt(n)*_mm_set1_ps(amount),_mm_set1_ps(12));
}
static Process* request258(Character* npc) {
    auto req=sub_02387d0(at<void*>(npc,0xf88));
    if(!req) return nullptr;
    auto& h=at<Unk_ProcessHandle>(req,0x40);
    return Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);
}


// @func 0x0022b5f0
void sub_022b5f0(void* settings,Character* npc,const V& center,const V& focus,float value,float radius)
{
    at<U32>(settings,0x20)=at<U32>(npc,0x3dc);
    memcpy((U8*)settings+0x10,(U8*)npc+0x3cc,16);
    auto nav=sub_08693c0((Unk_NavCharacter*)npc);
    at<U32>(settings,0x28)=at<U32>(nav,0x24);
    at<V>(settings,0x50)=center;
    at<float>(settings,0x2c)=radius;
    at<float>(settings,0x24)=value;
    at<V>(settings,0x60)=focus;
    auto& count=at<I32>(settings,0xf0);
    count=0;
    auto& flags=at<U8>(settings,0);
    flags&=~3;
    at<void*>(settings,0x190)=nullptr;
    if(at<U64>(npc,0xcd0)&(1ULL<<48)) {
        auto zone=sub_00b8630(npc);
        if(at<float>(zone,0x80)<FLT_MAX) {
            if(at<U32>(zone,0)) {
                auto region=((Unk_RegionHandle*)zone)->sub_0808340();
                Locator loc;
                if(region && !(at<U8>(region,14)&1) && sub_08064d0(region) && sub_0807230(region,&loc)) {
                    flags|=2;
                    at<Unk_Region*>(settings,0x190)=region;
                    at<Locator>(settings,0x1a0)=loc;
                }
            } else {
                flags|=1;
                memcpy((U8*)settings+0x100,zone,0x1c);
                at<BoundFrame>(settings,0x120)=at<BoundFrame>(zone,0x20);
                at<U64>(settings,0x180)=at<U64>(zone,0x80);
            }
        }
    }
    nav=sub_08693c0((Unk_NavCharacter*)npc);
    if(auto map=at<U8*>(nav,0x80)) {
        at<void*>(settings,8)=map+0xe20;
        at<float>(settings,0x30)=1/at<float>(map,0x3890);
        at<V>(settings,0x40)=at<V>(map,0x3880);
        flags|=4;
    } else flags&=~4;
    auto group=sub_021de90(Unk_NpcKnowledge(npc));
    for(I32 i=0;i<group->sub_01ffbd0();++i) {
        if(!(at<U8>(group->GetThreat(i),0x1fd)&1)) continue;
        auto e=group->GetThreat(i);
        at<V>(settings,0x70+16*count++)=sub_020b6c0(e,sub_020cc60(e));
    }
}


// @func 0x0022b8a0
bool Unk_CoverPostGenerator::vf_00()
{
    auto npc=owner(m_hOwner);
    at<U8>(this,0x1dc0)=0;
    if(!npc || sub_00ad9b0(npc)) return false;
    auto center=coverPosition258(npc);
    if(auto requested=request258(npc)) center=coverPosition258(requested);
    else {
        auto e=sub_009c740(npc);
        if(e && (at<U8>(e,0x1fd)&1))
            center=towards258(center,sub_020b6c0(e,sub_020cc60(e)),.3f);
        if(slot<bool>(g_156a488,0x50) && e) {
            auto obj=Unk_ProcessFromHandle(e->field_38.m_pRec,e->field_38.m_id);
            if(obj && Unk_TypeRecordIsA(obj->field_38,&g_15790d0)) {
                auto player=coverPosition258(GetPlayer(0));
                center=towards258(player,coverPosition258(npc),1);
                center.m[1]=player.m[1];
            }
        }
    }
    if(slot<Unk_AiFrame>(npc,0xd18).m_value==I32(0xc0000000)) return false;
    if(at<U64>(npc,0xcd0)&(1ULL<<48)) {
        V boundary;
        if(!inZone258(sub_00b8630(npc),&center,&boundary,.5f)) {
            auto d=boundary.m-center.m;
            center.m=boundary.m+UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps())*_mm_set1_ps(5);
        }
    }
    auto target=sub_009c740(npc);
    auto obj=target?Unk_ProcessFromHandle(target->field_38.m_pRec,target->field_38.m_id):nullptr;
    V focus=_mm_setzero_ps();
    if(obj && sub_0bebb00((Unk_TypeRecord*)obj->field_38,0xf7eda26f)) focus=coverPosition258(obj);
    else if(GetPlayer(0)||GetPlayer(1)) focus=coverPosition258(GetPlayer(0));
    auto& extra=at<V>(this,0x1a40);
    m_1a30=0;
    switch(at<U8>(this,10)) {
    case 1:
        m_1a30=1;
        extra=target && (at<U8>(target,0x1fd)&1)?sub_020b6c0(target,sub_020cc60(target)):focus;
        break;
    case 2:
        if(!sub_009f880(npc)) {
            m_1a30=2;
            extra=zoneFrame258(sub_00b8630(npc)).GetLocatorWs().m_pos;
        }
        break;
    case 3:
        if(auto requested=request258(npc)) {
            m_1a30=3;
            extra=coverPosition258(requested);
        }
        break;
    case 4:
        if(at<U64>(npc,0xcd0)&(1ULL<<55)) {
            m_1a30=4;
            extra=at<V>(npc,0x3180);
        }
    }
    auto& playerPoint=at<V>(this,0x1bf0);
    playerPoint.m=_mm_setzero_ps();
    m_1be0=0;
    if((at<U8>(npc,0x494)&2) && GetPlayer(0)) {
        playerPoint.m=coverPosition258(GetPlayer(0)).m+_mm_setr_ps(0,2,0,0);
        m_1be0=1;
    }
    m_1a80=sub_00b1e60(npc,&at<V>(this,0x1a90),&at<float>(this,0x1b10),8);
    at<V>(this,0x1bd0)=focus;
    sub_022b5f0((U8*)this+0x1c00,npc,center,focus,at<float>(this,0x1a10),20);
    m_bPreparedForKick=true;
    return true;
}


// @func 0x0022cd00
U32 Unk_CoverPostGenerator::vf_38(U32 first,U32 count)
{
    I32 stride=NumRaycastsPerPost(),n=I32(count)/stride,start=I32(first)/stride;
    RECON_ASSERT(n*stride>0,"numProbesToKick>0",COVER_POST_GENERATOR_FILE,"KickRaycastBatch",0x216);
    auto job=(Unk_CastJob*)m_castJob;
    openCastPost(job,n*stride,1,0x3000,0x19,nullptr,0);
    for(I32 i=0;i<n;++i) {
        auto cover=(Unk_CoverActionPack*)sub_0898540(&m_1dc4[start+i]);
        V pos=_mm_setzero_ps(),left=pos,right=pos;
        if(cover) {
            at<BoundFrame>(cover,32).GetParentSpace();
            left=slot<V>(cover,0x78);
            right=at<I32>(cover,0xc4)>=2?slot<V>(cover,0x80):left;
            pos=sub_0898c70(cover);
        }
        I32 ray=i*stride;
        if(m_1be0==1) sub_0935fd0(job,ray,&pos,&at<V>(this,0x1bf0));
        ray+=m_1be0;
        for(int j=0;j<m_1a80;++j) {
            auto point=at<V>(this,0x1a90+16*j);
            sub_0935fd0(job,ray++,&pos,&point);
            sub_0935fd0(job,ray++,&left,&point);
            sub_0935fd0(job,ray++,&right,&point);
        }
    }
    U64 ignore[2]={};
    sub_0936160(job,0x10001a,0,ignore);
    sub_0935e50(job,"",0,"",n*stride);
    return n*stride;
}

// @func 0x0022da60
void Unk_CoverPostGenerator::vf_40(U32 first,U32 count)
{
    I32 stride=m_1a80*3+m_1be0,n=I32(count)/stride;
    RECON_ASSERT(stride*n==I32(count),"numProbesPerCover * numCoversToProcess == probeCount",
                 COVER_POST_GENERATOR_FILE,"GatherRaycastBatch",0x2f6);
    vf_60(owner(m_hOwner));
    auto gather=[&](I32 ray){at<U8>(this,0x1eb4+I32(first)+ray)=sub_0936800((Unk_CastJob*)m_castJob,ray,0);};
    for(I32 i=0;i<n;++i) {
        I32 ray=i*stride;
        if(m_1be0==1) gather(ray);
        for(I32 j=0;j<3*m_1a80;++j) gather(ray+m_1be0+j);
    }
}

// @func 0x0022e450
bool Unk_CoverPostGenerator::vf_68(Process* npc) {return selected(npc,0x250);}

// @func 0x0022e520
bool Unk_CoverPostGenerator::vf_60(Process* npc) {return selected(npc,0x24f);}

// @func 0x0022e5f0
bool PostGenerator::vf_28() {return m_1a00!=0;}

// @func 0x0022e600
void PostGenerator::vf_70() {m_1a00=0;}

#include <math.h>
void sub_0898590(V*,const float*,U32);
V sub_0898fa0(const Unk_CoverActionPack*);
void sub_0898520(void*,const void*);
struct Unk_0899de0_Rec;
V sub_0899de0(const Unk_0899de0_Rec*,const V&,const V&);
bool sub_06e0630(const Unk_ActionPack*,const V*,void*,V*);
Unk_Region* sub_08046f0(Unk_Region*);

struct CoverCandidate258 {float distance;U16 index,pad;};
static void sortCover258(CoverCandidate258* a,int left,int right)
{
    auto swap=[](CoverCandidate258& a,CoverCandidate258& b) {auto temp=a;a=b;b=temp;};
    while(right-left>=7) {
        swap(a[left+1],a[(left+right)/2]);
        if(a[left].distance>a[right].distance) swap(a[left],a[right]);
        if(a[left+1].distance>a[right].distance) swap(a[left+1],a[right]);
        if(a[left].distance>a[left+1].distance) swap(a[left],a[left+1]);
        auto pivot=a[left+1];
        int i=left+1,j=right;
        for(;;) {
            do ++i; while(a[i].distance<pivot.distance);
            do --j; while(a[j].distance>pivot.distance);
            if(i>=j) break;
            swap(a[i],a[j]);
        }
        a[left+1]=a[j];
        a[j]=pivot;
        if(right-i<j-1-left) {
            sortCover258(a,i,right);
            right=j-1;
        } else {
            sortCover258(a,left,j-1);
            left=i;
        }
    }
    for(int i=left+1;i<=right;++i) {
        auto key=a[i];
        int j=i;
        while(j>0 && a[j-1].distance>key.distance) {a[j]=a[j-1];--j;}
        a[j]=key;
    }
}


// @func 0x0022c1f0
void Unk_CoverPostGenerator::vf_08()
{
    owner(m_hOwner);
    ScopedTempAllocator temp("",0,"");
    Unk_ActionPack* packs[1024];
    auto& center=at<V>(this,0x1c50);
    auto manager=(Unk_ActionPackMgrShared*)&g_167b580;
    auto n=manager->FindInRadius(packs,1024,0,center,at<float>(this,0x1c2c));
    auto candidates=new CoverCandidate258[1024];
    auto& count=at<U8>(this,0x1dc0);
    count=0;
    auto region=at<Unk_Region*>(this,0x1d90);
    if(region) region=sub_08046f0(region);
    int valid=0;
    auto flags=at<U8>(this,0x1c00);
    for(U32 i=0;i<n;++i) {
        auto pos=at<BoundFrame>(packs[i],32).GetLocatorWs().m_pos;
        if((flags&1) && !inZone258((Unk_Zone*)m_zone,&pos,nullptr,.5f)) continue;
        if(flags&2) {
            auto& loc=at<Locator>(this,0x1da0);
            V point=UnkQ_Rotate(loc.m_rot.m,pos.m)+loc.m_pos.m;
            if(!sub_08047b0(region,&point,nullptr,nullptr,.01f)) continue;
        }
        auto d=pos.m-center.m;
        candidates[valid++]={UnkV_Dot3(d,d)[0],U16(i),0};
    }
    if(valid>1) sortCover258(candidates,0,valid-1);
    V samples[25];
    for(U32 i=0;i<5;++i) sub_0898590(samples+i*5,m_1c10,i);
    V limit=_mm_set1_ps(sinf(at<float>(this,0x1c24)));
    for(int i=0;i<valid && count<40;++i) {
        auto pack=packs[candidates[i].index];
        auto extra=sub_0898fa0((const Unk_CoverActionPack*)pack);
        auto pos=sub_0899de0((const Unk_0899de0_Rec*)pack,V(_mm_set1_ps(at<float>(this,0x1c28))),extra);
        sub_0898be0(pack);
        if(flags&4) {
            auto grid=(pos.m-at<V>(this,0x1c40).m)*_mm_set1_ps(at<float>(this,0x1c30));
            U32 x=I32(grid[0]),z=I32(grid[2]);
            if(x<170 && z<170) {
                U32 bit=z*170+x;
                if(at<U64*>(this,0x1c08)[bit>>6]&(1ULL<<(bit&63))) continue;
            }
        }
        U8 mask=0xff;
        auto threats=at<I32>(this,0x1cf0);
        bool any=false;
        for(int j=0;j<threats;++j) {
            auto point=at<V>(this,0x1c70+j*16);
            if(sub_06e0630(pack,&point,samples,&limit)) any=true;
            else mask&=~(1u<<j);
        }
        if(!any && threats>0) continue;
        sub_0898520(m_1dc4+count,pack);
        at<U8>(this,0x1e64+count)=mask;
        at<U8>(this,0x1e8c+count)=sub_06e0630(pack,&at<V>(this,0x1c60),samples,&limit);
        ++count;
    }
    sub_06d3f30(count);
}

void* sub_0868880(const Unk_NavCharacter*);

// @func 0x0022d050
bool Unk_CoverPostGenerator::vf_48(U32 index)
{
    auto paths=m_pathfinder.Data();
    RECON_ASSERT(!paths->m_numKickedPaths,"m_postPathfinder.IsClear()",COVER_POST_GENERATOR_FILE,"KickPathfindBatch",0x25c);
    RECON_ASSERT(m_numPosts<=48,"m_numCollectedPosts <= m_postPathfinder.GetMaxKickedPaths()",COVER_POST_GENERATOR_FILE,"KickPathfindBatch",0x25d);
    auto npc=owner(m_hOwner);
    if(!npc) return false;
    auto nav=sub_08693c0((Unk_NavCharacter*)npc);
    auto parent=npc->m_boundFrame.GetParentSpace();
    V offset=_mm_set1_ps(at<float>(nav,0x24));
    V pos,focus=_mm_setzero_ps();
    NavPolyHandle start(nullptr);
    if(index==0) {
        pos=coverPosition258(npc);
        start=at<NavPolyHandle>(nav,8);
        auto active=(TraversalActionPack*)sub_0868880((Unk_NavCharacter*)npc);
        if(active && (slot<bool>(active,0xb0,npc)||slot<void*>(npc,0x850)==active)) {
            pos=active->sub_0891040();
            start=NavPolyHandle(active->sub_0891ae0());
        }
        auto e=sub_009c740(npc);
        auto obj=e?Unk_ProcessFromHandle(e->field_38.m_pRec,e->field_38.m_id):nullptr;
        if(obj && sub_0bebb00((Unk_TypeRecord*)obj->field_38,0xf7eda26f)) focus=coverPosition258(obj);
        else if(GetPlayer(0)) focus=coverPosition258(GetPlayer(0));
        else if(GetPlayer(1)) focus=coverPosition258(GetPlayer(1));
    } else if(index==1) {
        RECON_ASSERT(HasAdditionalPathfind(),"HasAdditionalPathfind()",COVER_POST_GENERATOR_FILE,"KickPathfindBatch",0x2b8);
        Unk_FindNavMeshParams probe={};
        probe.m_pos=at<V>(this,0x1a40);
        probe.m_radius=.5f;
        probe.m_yThreshold=2;
        sub_089a6e0(g_1520860,&probe);
        pos=probe.m_nearestPos;
        start=NavPolyHandle(probe.m_pPoly);
    } else {
        RECON_ASSERTF(false,"false",COVER_POST_GENERATOR_FILE,"KickPathfindBatch",0x2e7,"Trying to kick unknown post pathfind");
        return true;
    }
    auto params=sub_089faf0(nav,*parent,npc,pos,V(_mm_setzero_ps()),start,NavPolyHandle(nullptr));
    auto& flags=at<U8>(&params,0x282);
    if(index) flags=(flags&0x5c)|0xa1;
    else {
        flags=(flags&0xdc)|0x21;
        at<U8>(&params,0x1d0)=1;
        at<V>(&params,0x1c0)=focus;
        at<I32>(&params,0x1b0)=m_1a80;
        memcpy((U8*)&params+0x70,(U8*)this+0x1a90,16*m_1a80);
        memcpy((U8*)&params+0xf0,(U8*)this+0x1b10,16*m_1a80);
        if((at<U8>(npc,0x494)&2) && GetPlayer(0)) {
            flags|=0x40;
            at<V>(&params,0x60)=local(*parent,coverPosition258(GetPlayer(0)));
        }
    }
    paths->sub_06dbf40((const Unk_PathFindParams&)params);
    for(U32 i=0;i<m_numPosts;++i) {
        auto pack=(Unk_ActionPack*)sub_0898540(m_1dc4+i);
        V goal=at<V>(&params,0x30);
        NavPolyHandle poly(nullptr);
        if(pack && sub_08991d0(&at<NavPolyHandle>(pack,0x90))) {
            goal=local(*parent,sub_0878610(pack,offset));
            poly=NavPolyHandle(sub_08991d0(&at<NavPolyHandle>(pack,0x90)));
        }
        Unk_NavMeshHandle mesh;
        sub_08990b0(&mesh,nullptr);
        paths->AddGoal(goal,poly.m_id,mesh.m_id);
    }
    paths->sub_06dce30();
    return true;
}


// @func 0x0022dec0
void Unk_CoverPostGenerator::vf_58()
{
    auto npc=owner(m_hOwner);
    if(!npc) return;
    auto parent=npc->m_boundFrame.GetParentSpace();
    auto nav=sub_08693c0((Unk_NavCharacter*)npc);
    V offset=_mm_set1_ps(at<float>(nav,0x24));
    vf_70();
    U32 kind=at<U8>(this,10);
    U32 mask=(kind>=1 && kind<=4)?1u<<(kind-1):0;
    int count=0;
    for(int i=0;i<at<U8>(this,0x1dc0);++i) {
        auto pack=(Unk_ActionPack*)sub_0898540(m_1dc4+i);
        if(!pack) continue;
        auto hit=[&](int ray){return at<U8>(this,0x1eb4+i*(3*m_1a80+m_1be0)+ray)!=0;};
        bool covered=m_1be0!=1 || hit(0);
        bool all=true,left=false,right=false,skip=false;
        for(int j=0;j<m_1a80;++j) {
            int ray=m_1be0+3*j;
            bool valid=at<U8>(this,0x1e64+i)&(1u<<j);
            if(!hit(ray) && !valid) {skip=true;break;}
            left|=!hit(ray+1);
            right|=!hit(ray+2);
            all&=valid;
        }
        if(skip) continue;
        U32 flags=mask<<12;
        if(slot<bool>(pack,0xa0,npc)) flags|=0x80;
        if(all) flags|=0x200;
        if(!left) flags|=1;
        if(!right) flags|=2;
        if(covered) flags|=4;
        if(at<U8>(this,0x1e8c+i)) flags|=0x20000;
        if(m_1a30) flags|=0x80000;
        if(at<I32>(pack,0xc4)>1) flags|=0x200000;
        auto& result=m_229c[i];
        auto values=result.m_04.m_v;
        at<U32>(this,0x13c0+4*count)=at<U32>(pack,12);
        at<float>(this,0x1460+4*count)=values[0];
        at<float>(this,0x1500+4*count)=result.m_00;
        at<float>(this,0x16e0+4*count)=values[1];
        at<float>(this,0x15a0+4*count)=values[2]>.95f*values[0]?FLT_MAX:values[2];
        at<float>(this,0x1640+4*count)=values[3]>.95f*values[0]?FLT_MAX:values[3];
        at<float>(this,0x1780+4*count)=result.m_14;
        at<float>(this,0x1820+4*count)=m_26fc[i];
        at<float>(this,0x18c0+4*count)=m_279c[i];
        at<U32>(this,0x1960+4*count)=((flags|result.m_flags)&~0x100000)|(m_283c[i]?0x100000:0);
        auto loc=at<BoundFrame>(pack,32).GetLocatorWs();
        at<V>(this,0x9c0+16*count)=loc.m_pos;
        at<V>(this,0x1140+16*count)=loc.m_rot;
        at<V>(this,0xec0+16*count).m=UnkQ_Rotate(parent->m_rot.m,slot<V>(pack,0x88).m)+parent->m_pos.m;
        at<V>(this,0xc40+16*count)=sub_0878610(pack,offset);
        ++count;
    }
    at<I32>(this,0x1a04)=1;
    at<U8>(this,0x1a08)=mask;
    m_1a00=count;
}
