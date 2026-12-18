// TU 261, game/ai/query, 0x232530..0x235070, 22 functions. pending4.
#include "unk/ai-open-post.h"
using namespace PostUtil;
using Open=Unk_OpenPostGenerator;
static_assert(__builtin_offsetof(Open,m_hOwner)==0x1a20,"owner");
static_assert(__builtin_offsetof(Open,paths)==0x2018,"results");


// @func 0x00232530
void sub_0232530(void* dest,Character* npc)
{
    new(dest) Open(npc);
}


// @func 0x002325c0
void sub_02325c0(void* settings,Character* npc,const V& center,float radius,float height)
{
    at<V>(settings,0xa0)=center;
    at<float>(settings,0xb0)=radius;
    at<float>(settings,0xb4)=height;
    auto& flags=at<U8>(settings,0);
    flags&=~3;
    at<void*>(settings,0xb8)=nullptr;
    if(!(at<U64>(npc,0xcd0)&(1ULL<<48))) return;
    auto zone=sub_00b8630(npc);
    if(at<float>(zone,0x80)>=FLT_MAX) return;
    if(at<U32>(zone,0)) {
        auto region=((Unk_RegionHandle*)zone)->sub_0808340();
        Locator loc;
        if(region && !(at<U8>(region,14)&1) && sub_08064d0(region) && sub_0807230(region,&loc)) {
            flags|=2;
            at<Unk_Region*>(settings,0xb8)=region;
            at<Locator>(settings,0xc0)=loc;
        }
    } else {
        flags|=1;
        memcpy((U8*)settings+16,zone,0x1c);
        at<BoundFrame>(settings,0x30)=at<BoundFrame>(zone,0x20);
        at<U64>(settings,0x90)=at<U64>(zone,0x80);
    }
}

// @func 0x002326e0
void sub_02326e0(void* p,I32 mode)
{
    // Q14: Spell out the five modes named in the original assertion.
    RECON_ASSERT(mode == 0 || mode == 1 || mode == 2 || mode == 3 || mode == 4,
                 "mode == kCollectModeTarget || mode == kCollectModeBuddy || mode == kCollectModeSupport || mode == kCollectModeGoal || mode == kCollectModeSelf",
                 OPEN_POST_FILE,"SetCollectMode",0x5c);
    ((Open*)p)->mode=mode;
}

// @func 0x00232740
void sub_0232740(void* p,float radius,float height)
{
    RECON_ASSERT(radius>0 && height>0,"cylinderRadius > 0.0f && cylinderHalfHeight > 0.0f",
                 OPEN_POST_FILE,"SetCollectCylinder",0x62);
    ((Open*)p)->radius=radius;
    ((Open*)p)->halfHeight=height;
}

// @func 0x00233760
I32 sub_0233760(const float* a,const float* b) {return *a<*b?-1:*a>*b?1:0;}

// @func 0x00233780
U32 Unk_OpenPostGenerator::NumRaycastsPerPost()
{
    RECON_ASSERT(m_bPreparedForKick,"m_bPreparedForKick",OPEN_POST_FILE,"NumRaycastsPerPost",0x1be);
    // Q14: Isolate the enable bit before scaling to four rays.
    const U8 enabled = (flags >> 1) & 1;
    return 4 * enabled;
}

// @func 0x002337e0
U32 Unk_OpenPostGenerator::NumPathfindsPerPost()
{
    RECON_ASSERT(m_bPreparedForKick,"m_bPreparedForKick",OPEN_POST_FILE,"NumPathfindsPerPost",0x1c4);
    return extra?2:1;
}

// @func 0x00233840
U32 Unk_OpenPostGenerator::vf_10()
{
    RECON_ASSERT(m_bPreparedForKick,"m_bPreparedForKick",OPEN_POST_FILE,"GetMaxDesiredRaycasts",0x1ca);
    return 40*NumRaycastsPerPost();
}

// @func 0x002338a0
U32 Unk_OpenPostGenerator::GetMaxDesiredPathfinds()
{
    RECON_ASSERT(m_bPreparedForKick,"m_bPreparedForKick",OPEN_POST_FILE,"GetMaxDesiredPathfinds",0x1d0);
    return 40*NumPathfindsPerPost();
}


// @func 0x00233900
U32 Unk_OpenPostGenerator::vf_38(U32 first,U32 count)
{
    RECON_ASSERT(flags&2,"m_kickParams.m_rayTestingEnabled",OPEN_POST_FILE,"KickRaycastBatch",0x1d8);
    I32 stride=NumRaycastsPerPost(),n=I32(count)/stride,start=I32(first)/stride;
    RECON_ASSERT(n*stride>0,"numProbesToKick>0",OPEN_POST_FILE,"KickRaycastBatch",0x1df);
    auto job=(Unk_CastJob*)m_castJob;
    openCastPost(job,n*stride,1,0x3000,0x18,nullptr,0);
    auto normalize=[](__m128 v){return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setr_ps(0,0,1,0));};
    auto raise=[](float h){return _mm_setr_ps(0,h,0,h);};
    for(I32 i=0;i<n;++i) {
        V origin=posts[start+i].m+raise(1.3f);
        auto dir=normalize(target.m-origin.m);
        auto side=normalize(_mm_setr_ps(-dir[2],0,dir[0],0))*_mm_set1_ps(.25f);
        auto back=dir*_mm_set1_ps(.25f);
        V a=origin.m+side,b=origin.m-side,c=origin.m-raise(.5f);
        V low=target.m+raise(.2f)-back,high=target.m+raise(1.3f)-back;
        sub_0935fd0(job,4*i,&a,&low);
        sub_0935fd0(job,4*i+1,&b,&low);
        sub_0935fd0(job,4*i+2,&origin,&high);
        sub_0935fd0(job,4*i+3,&c,&low);
    }
    U64 ignore[2]={};
    sub_0936160(job,0x10001a,0,ignore);
    sub_0935e50(job,"",0,"",n*stride);
    return n*stride;
}

// @func 0x00234320
void Unk_OpenPostGenerator::vf_40(U32 first,U32 count)
{
    auto npc=owner(m_hOwner);
    if(!npc) return;
    RECON_ASSERT(count%4==0,"kNumBasicRays * numPostsToProcess == probeCount",OPEN_POST_FILE,"GatherRaycastBatch",0x276);
    RECON_ASSERT(flags&2,"m_kickParams.m_rayTestingEnabled",OPEN_POST_FILE,"GatherRaycastBatch",0x277);
    vf_60(npc);
    auto hit=[&](int i){return sub_0936800((Unk_CastJob*)m_castJob,i,0);};
    for(U32 i=0;i<count/4;++i) {
        RECON_ASSERT(first+4*i<160,"iPost*kNumBasicRays + startProbeIndex < kMaxNumProbes",OPEN_POST_FILE,"GatherRaycastBatch",0x27d);
        U32 p=first/4+i;
        hits[0][p]=hit(4*i)||hit(4*i+1);
        hits[1][p]=hit(4*i+2);
        hits[2][p]=hit(4*i+3);
    }
}

// @func 0x00234510
void Unk_OpenPostGenerator::vf_50(U32 index)
{
    RECON_ASSERT(index<NumPathfindsPerPost(),"pathfindIndex < NumPathfindsPerPost()",OPEN_POST_FILE,"GatherPathfindBatch",0x29a);
    auto npc=owner(m_hOwner);
    if(!npc) return;
    vf_68(npc);
    if(index==0) {
        for(U32 i=0;i<m_numPosts;++i) m_pathfinder.Data()->GetResult(i,&paths[i]);
    } else if(index==1) {
        RECON_ASSERT(extra,"HasAdditionalPathfind()",OPEN_POST_FILE,"GatherPathfindBatch",0x2b0);
        for(U32 i=0;i<m_numPosts;++i) {
            Unk_PostPathResult result;
            m_pathfinder.Data()->GetResult(i,&result);
            secondary[0][i]=result.m_04.m_v[0];
            secondary[1][i]=result.m_04.m_v[1];
        }
    }
}

// @func 0x00234730
void Unk_OpenPostGenerator::vf_58()
{
    if(!owner(m_hOwner)) return;
    vf_70();
    U32 kind=at<U8>(this,10);
    U32 mask=(kind>=1 && kind<=4)?1u<<(kind-1):0;
    U32 base=(mask<<12)|0x200|(extra?0x80000:0);
    RECON_ASSERT(postCount<=40,"m_collectResults.m_numPosts <= kMaxNumPosts",OPEN_POST_FILE,"ProcessResults",0x2e8);
    for(int i=0;i<postCount;++i) {
        auto values=paths[i].m_04.m_v;
        at<U32>(this,0x13c0+4*i)=0;
        at<V>(this,0x9c0+16*i)=at<V>(this,0xec0+16*i)=posts[i];
        at<float>(this,0x1460+4*i)=values[0];
        at<float>(this,0x1500+4*i)=paths[i].m_00;
        at<float>(this,0x16e0+4*i)=values[1];
        at<float>(this,0x15a0+4*i)=values[2]>.95f*values[0]?FLT_MAX:values[2];
        at<float>(this,0x1640+4*i)=values[3]>.95f*values[0]?FLT_MAX:values[3];
        at<float>(this,0x1780+4*i)=paths[i].m_14;
        at<float>(this,0x1820+4*i)=secondary[0][i];
        at<float>(this,0x18c0+4*i)=secondary[1][i];
        auto& state=at<U32>(this,0x1960+4*i);
        state=base|paths[i].m_flags;
        if(flags&2) {
            if(hits[0][i]) state|=0x400;
            if(hits[1][i]) state|=0x800;
            if(hits[2][i]) state|=0x10000;
        }
    }
    at<I32>(this,0x1a04)=0;
    at<U8>(this,0x1a08)=mask;
    m_1a00=postCount;
    at<V>(this,0x1a90)=target;
    at<U8>(this,0x1aa0)=extra;
    at<V>(this,0x1ab0)=second;
    at<U8>(this,0x1ac0)=flags;
    at<V>(this,0x1ad0)=field_1a70;
    at<V>(this,0x1ae0)=field_1a80;
}
// These two overrides consist solely of ret.

// @func 0x00234a40
void Unk_OpenPostGenerator::vf_80() {}

// @func 0x00234a50
void Unk_OpenPostGenerator::vf_88() {}

// @func 0x00234a60
bool Unk_OpenPostGenerator::vf_68(Process* npc) {return selected(npc,0x24d);}

// @func 0x00234b30
bool Unk_OpenPostGenerator::vf_60(Process* npc) {return selected(npc,0x24c);}

// @func 0x00234c00
void sub_0234c00(void* out) {memset((U8*)out+0x290,0,40*8);}

bool inZone261(const Unk_Zone*,const V*,V*,float) asm("_ZNK8Unk_Zone11sub_0860500EPK8Unk_Vec4PS0_f");
BoundFrame zoneFrame261(const Unk_Zone*) asm("_ZNK8Unk_Zone13GetBoundFrameEv");
bool sub_00ad9b0(Character*);
bool sub_009f880(const Character*);
Character* GetPlayer(I32);
U32 sub_00b1e60(Character*,Unk_Vec4*,float*,U32);
void* sub_0868880(const Unk_NavCharacter*);
Unk_ProcessHandle sub_00c3420(Character*);
static V position261(Process* p){return at<BoundFrame>(p,0xd0).GetLocatorWs().m_pos;}
static V shift261(V origin,V end,float maxOffset) {
    auto d=end.m-origin.m;
    auto n=UnkV_Dot3(d,d);
    auto dir=UnkV_NormalizeOr(d,n,_mm_set_ss(1));
    return origin.m+dir*_mm_min_ps(UnkV_SafeSqrt(n)*_mm_set1_ps(.3f),_mm_set1_ps(maxOffset));
}


// @func 0x002327c0
bool Unk_OpenPostGenerator::vf_00()
{
    auto npc=owner(m_hOwner);
    if(!npc || sub_00ad9b0(npc)) return false;
    auto entity=sub_009c740(npc);
    extra=0;
    flags&=~3;
    if(entity && m_bit0) {
        flags|=2;
        target=sub_020b6c0(entity,sub_020cc60(entity));
    }
    auto request=[&](){return sub_02387d0(at<void*>(npc,0xf88));};
    auto resolve=[](Unk_ProcessHandle h){return Unk_ProcessFromHandleNoMark(h.m_pRec,h.m_id);};
    switch(at<U8>(this,10)) {
    case 1:
        if(entity) {
            extra=1;
            second=sub_020b6c0(entity,sub_020cc60(entity));
        } else if(GetPlayer(0)) {
            extra=1;
            second=position261(GetPlayer(0));
        }
        break;
    case 2:
        if(!sub_009f880(npc)) {
            extra=2;
            second=zoneFrame261(sub_00b8630(npc)).GetLocatorWs().m_pos;
        }
        break;
    case 3:
        if(auto r=request()) if(auto actor=resolve(at<Unk_ProcessHandle>(r,0x40))) {
            extra=3;
            second=position261(actor);
        }
        break;
    case 4:
        if(at<U64>(npc,0xcd0)&(1ULL<<55)) {
            extra=4;
            second=at<V>(npc,0x3180);
        }
    }
    V center=_mm_setzero_ps();
    auto ally=sub_00c3420(npc);
    auto req=request();
    if(req || mode==1 || mode==2) {
        auto actor=resolve(req?at<Unk_ProcessHandle>(req,0x40):ally);
        if(!actor) return false;
        center=position261(actor);
        if(req?(at<U8>(req,0x50)&1):extra) center=shift261(center,second,12);
    } else if(!mode) {
        if(!entity || !(at<U8>(entity,0x1fd)&1)) return false;
        center=shift261(sub_020b6c0(entity,sub_020cc60(entity)),position261(npc),15);
    } else if(mode==3) {
        if(at<U64>(npc,0xcd0)&(1ULL<<55)) center=at<V>(npc,0x3180);
    } else if(mode==4) center=position261(npc);
    else {
        RECON_ASSERTF(false,"false",OPEN_POST_FILE,"PrepareForKick",0xf5,"Invalid collect mode %d",mode);
        return false;
    }
    if(at<U64>(npc,0xcd0)&(1ULL<<48)) {
        V boundary;
        if(!inZone261(sub_00b8630(npc),&center,&boundary,.5f)) {
            auto d=boundary.m-center.m;
            center.m=boundary.m+UnkV_NormalizeOr(d,UnkV_Dot3(d,d),_mm_setzero_ps())*_mm_set1_ps(5);
        }
    }
    if(entity) {
        auto actor=Unk_ProcessFromHandle(entity->field_38.m_pRec,entity->field_38.m_id);
        Unk_CombatVector vec;
        if(actor && sub_00b6af0(npc,entity->field_38,&vec)) {
            field_1a70=vec.field_00;
            field_1a80=vec.field_10;
            flags|=1;
        }
    }
    sub_02325c0((U8*)this+0x1af0,npc,center,radius,halfHeight);
    m_bPreparedForKick=true;
    return true;
}


// @func 0x00233ca0
bool Unk_OpenPostGenerator::vf_48(U32 index)
{
    auto data=m_pathfinder.Data();
    RECON_ASSERT(!data->m_numKickedPaths,"m_postPathfinder.IsClear()",OPEN_POST_FILE,"KickPathfindBatch",0x1f9);
    RECON_ASSERT(m_numPosts<=48,"m_numCollectedPosts <= m_postPathfinder.GetMaxKickedPaths()",OPEN_POST_FILE,"KickPathfindBatch",0x1fa);
    auto npc=owner(m_hOwner);
    if(!npc) return false;
    auto nav=sub_08693c0((Unk_NavCharacter*)npc);
    auto parent=npc->m_boundFrame.GetParentSpace();
    V pos;
    NavPolyHandle start(nullptr);
    if(index==0) {
        pos=position261(npc);
        start=at<NavPolyHandle>(nav,8);
        auto active=(TraversalActionPack*)sub_0868880((Unk_NavCharacter*)npc);
        if(active && (slot<bool>(active,0xb0,npc)||slot<void*>(npc,0x850)==active)) {
            pos=active->sub_0891040();
            start=NavPolyHandle(active->sub_0891ae0());
        }
    } else if(index==1) {
        RECON_ASSERT(extra,"HasAdditionalPathfind()",OPEN_POST_FILE,"KickPathfindBatch",0x23c);
        Unk_FindNavMeshParams probe={};
        probe.m_pos=second;
        probe.m_radius=.5f;
        probe.m_yThreshold=2;
        sub_089a6e0(g_1520860,&probe);
        pos=probe.m_nearestPos;
        start=NavPolyHandle(probe.m_pPoly);
    } else {
        RECON_ASSERTF(false,"false",OPEN_POST_FILE,"KickPathfindBatch",0x262,"Trying to kick unknown post pathfind");
        return true;
    }
    auto params=sub_089faf0(nav,*parent,npc,pos,V(_mm_setzero_ps()),start,NavPolyHandle(nullptr));
    auto& bits=at<U8>(&params,0x282);
    if(index) bits=(bits&0x5c)|0xa1;
    else {
        bits=(bits&0xdc)|0x21;
        if((at<U8>(npc,0x494)&2) && GetPlayer(0)) {
            bits|=0x40;
            at<V>(&params,0x60)=local(*parent,position261(GetPlayer(0)));
        }
        at<I32>(&params,0x1b0)=sub_00b1e60(npc,&at<V>(&params,0x70),&at<float>(&params,0xf0),8);
    }
    data->sub_06dbf40((const Unk_PathFindParams&)params);
    for(U32 i=0;i<m_numPosts;++i)
        data->AddGoal(local(*parent,posts[i]),NavPolyHandle(nullptr).m_id,poly[i]);
    data->sub_06dce30();
    return true;
}

struct OpenCandidate261 {
    float distance;
    V pos;
    Unk_NavId mesh;
};

// @func 0x00235070
void sub_0235070(OpenCandidate261* a,I32 count,I32 (*compare)(const float*,const float*),I32* stack,U32 capacity)
{
    auto swap=[](OpenCandidate261& a,OpenCandidate261& b){auto tmp=a;a=b;b=tmp;};
    auto greater=[&](int i,int j){return compare(&a[i].distance,&a[j].distance)>0;};
    int left=0,right=count-1,depth=0;
    for(;;) {
        if(right-left<7) {
            for(int i=left+1;i<=right;++i) {
                auto key=a[i];
                int j=i;
                while(j>0 && compare(&a[j-1].distance,&key.distance)>0) {a[j]=a[j-1];--j;}
                a[j]=key;
            }
            if(!depth) break;
            right=stack[depth--];
            left=stack[depth--];
            continue;
        }
        swap(a[left+1],a[(left+right)/2]);
        if(greater(left,right)) swap(a[left],a[right]);
        if(greater(left+1,right)) swap(a[left+1],a[right]);
        if(greater(left,left+1)) swap(a[left],a[left+1]);
        auto pivot=a[left+1];
        int i=left+1,j=right;
        for(;;) {
            do ++i; while(compare(&a[i].distance,&pivot.distance)<0);
            do --j; while(compare(&a[j].distance,&pivot.distance)>0);
            if(i>=j) break;
            swap(a[i],a[j]);
        }
        a[left+1]=a[j];
        a[j]=pivot;
        depth+=2;
        RECON_ASSERT(depth<=I32(capacity),"jstack <= (I32)bufferSize","../../shared/src\\corelib/util/bigsort.h","QuickSort",0x4f);
        if(right-i>=j-1-left) {
            stack[depth]=right;
            stack[depth-1]=i;
            right=j-1;
        } else {
            stack[depth]=j-1;
            stack[depth-1]=left;
            left=i;
        }
    }
}

#include "unk/cylinder.h"
bool sub_06e0250(const Unk_Cylinder&,const V*);
bool sub_0c6f100(const Unk_Cylinder&,const V&);
struct Unk_NavHeightmap;
V sub_0894e80(const Unk_NavHeightmap*,I32,I32);
bool sub_08952d0(const Unk_NavHeightmap*,I32);
Unk_Region* sub_08046f0(Unk_Region*);

// @func 0x00232fb0
void Unk_OpenPostGenerator::vf_08()
{
    auto center=at<V>(this,0x1b90);
    Unk_Cylinder cyl={center,__builtin_fabsf(at<float>(this,0x1ba0)),__builtin_fabsf(at<float>(this,0x1ba4))};
    Unk_NavMesh* meshes[1024];
    Unk_NavMesh* nearby[1024];
    U32 n=sub_089b320(g_1520860,meshes,1024),valid=0;
    for(U32 i=0;i<n;++i) {
        auto m=meshes[i];
        if(!m || (at<U8>(m,0x110)&1) || !at<U32>(m,0xf8)) continue;
        auto& transform=at<Locator>(m,0x80);
        auto mid=at<V>(m,0x50).m,extent=at<V>(m,0x60).m;
        V bounds[]={transform.m_pos.m+UnkQ_Rotate(transform.m_rot.m,mid-extent),
                    transform.m_pos.m+UnkQ_Rotate(transform.m_rot.m,mid+extent)};
        if(sub_06e0250(cyl,bounds)) nearby[valid++]=m;
    }
    OpenCandidate261 candidates[1024];
    for(auto& c:candidates) c.mesh={};
    U32 size=0;
    for(U32 i=0;i<valid && size<1024;++i) {
        auto map=at<Unk_NavHeightmap*>(nearby[i],0xe0);
        Unk_NavMeshHandle handle;
        sub_08990b0(&handle,nearby[i]);
        if(!map) continue;
        auto region=at<Unk_Region*>(this,0x1ba8);
        if(region) region=sub_08046f0(region);
        int width=at<I32>(map,16),height=at<I32>(map,20);
        for(int y=0;y<height && size<1024;y+=4) {
            for(int x=0;x<width && size<1024;x+=4) {
                auto point=sub_0894e80(map,x,y);
                if(!sub_08952d0(map,y*width+x)) {
                    int col=x+1<width?x+1:x,row=y;
                    if(!sub_08952d0(map,row*width+col)) {
                        col=x?x-1:x;
                        if(!sub_08952d0(map,row*width+col)) {
                            col=x;
                            row=y+1<height?y+1:y;
                            if(!sub_08952d0(map,row*width+col)) {
                                row=y?y-1:y;
                                if(!sub_08952d0(map,row*width+col)) continue;
                            }
                        }
                    }
                    point=sub_0894e80(map,col,row);
                }
                if(!sub_0c6f100(cyl,point)) continue;
                auto modeBits=at<U8>(this,0x1af0);
                if((modeBits&1) && !inZone261((Unk_Zone*)((U8*)this+0x1b00),&point,nullptr,.5f)) continue;
                if(modeBits&2) {
                    auto& loc=at<Locator>(this,0x1bb0);
                    V transformed=UnkQ_Rotate(loc.m_rot.m,point.m)+loc.m_pos.m;
                    if(!sub_08047b0(region,&transformed,nullptr,nullptr,.5f)) continue;
                }
                auto d=center.m-point.m;
                candidates[size++]={UnkV_SafeSqrt(UnkV_Dot3(d,d))[0],point,handle.m_id};
            }
        }
    }
    if(size>=2) {
        ScopedTempAllocator temp("",0,"");
        U32 bytes=size*sizeof(OpenCandidate261);
        sub_0235070(candidates,size,sub_0233760,new I32[bytes/4],bytes);
    }
    postCount=size<40?size:40;
    for(U32 i=0;i<postCount;++i) {
        posts[i]=candidates[i].pos;
        poly[i]=candidates[i].mesh;
    }
    sub_06d3f30(postCount);
}
