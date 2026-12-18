// cedgedb.cpp
//
// TU 709, 27 functions, 0x006e2e60 .. 0x006e72a0.
// Original path (assert file string of CloneFrom):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/feature/cedgedb.cpp
//
// What it is: the game-side edge / cover / corner database front end: the shared fixed rigid
// body, the world locator of the body an edge moves with (sub_06e2ec0, used by every edge
// reference accessor of feature-db-ref.cpp), nearest-point helpers, the rigid-body handle list
// used by the region queries (CloneFrom [N]), and the queries themselves.
//
// Remaining queries and probes reconstructed with inferred argument and hit layouts.
// Reconstructed by o55-gfeat-1.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // RigidBody, RigidBodyHandle, sub_0a6dec0, Locator
#include "unk/mat33.h"            // Unk_Vec3
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c81190
#include "unk/game-object.h"      // sub_09040f0
#include "unk/ndphys.h"           // sub_0a6c290, GetGameLocatorWs, InitFixed, sub_0937810, sub_0937970
#include "unk/feature.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/feature/cedgedb.cpp";

void*   g_161f5c8;
uint8_t g_161f5d0;

// (x, y, z, y) from a float triple, as in feature-db.cpp / feature-db-ref.cpp.  INFERRED form.
static inline __m128 Unk_LoadFloat3(const Unk_Vec3& v)
{
    __m128 x = _mm_set1_ps(v.x), y = _mm_set1_ps(v.y), z = _mm_set1_ps(v.z);
    return _mm_unpacklo_ps(_mm_unpacklo_ps(x, z), _mm_unpacklo_ps(y, y));
}

// Parameter of the point of segment a-b nearest p, measured in the x/z plane (y lanes zeroed),
// clamped to [0, 1]; 1 when the segment has (almost) no x/z extent.
static inline __m128 Unk_XzParam(__m128 a, __m128 b, __m128 p)
{
    const __m128 zero = _mm_setzero_ps();
    __m128 d = _mm_blend_ps(_mm_sub_ps(b, a), zero, 0xa);
    __m128 len2 = UnkV_Dot3P(d, d);   // Q14: swapped-pair add order
    if (UnkV_AllTrue(_mm_cmplt_ps(len2, _mm_set1_ps(1e-7f))))
        return _mm_set1_ps(1.0f);
    __m128 rel = _mm_blend_ps(_mm_sub_ps(p, a), zero, 0xa);
    __m128 t = _mm_mul_ps(UnkV_Dot3P(d, rel), UnkV_RecipNR(len2));   // Q14: swapped-pair add order
    return _mm_min_ps(_mm_max_ps(t, zero), _mm_set1_ps(1.0f));
}

// @func 0x006e2e60
// Creates the shared fixed rigid body once (allocation context 0x39, 0x120 bytes).
void sub_06e2e60()
{
    if (g_161f5d0)
        return;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x39;
    void* pBody = sub_0c81190(0x120, &ctx);
    sub_09040f0(pBody);
    g_161f5c8 = pBody;
    InitFixed((RigidBody*)pBody, NULL, NULL, NULL);
    g_161f5d0 = 1;
}

// @func 0x006e2ec0
// World locator of the body an edge moves with: the game locator when sub_0a6c290 gives a body
// (kind 1), else the body's own locator.
Locator sub_06e2ec0(const RigidBody* pBody)
{
    Locator loc;
    if (RigidBody* pGame = sub_0a6c290((RigidBody*)pBody))
        GetGameLocatorWs(pGame, &loc, 0);
    else
        loc = pBody->m_loc;
    return loc;
}

// @func 0x006e2f10
// Point of segment a-b nearest p with the parameter from the x/z plane (Unk_XzParam):
// a (1 - t) + b t.  No callers in the image.
Unk_Vec3 sub_06e2f10(const Unk_Vec3& a, const Unk_Vec3& b, const Unk_Vec3& p)
{
    __m128 t = Unk_XzParam(Unk_LoadFloat3(a), Unk_LoadFloat3(b), _mm_setr_ps(p.x, p.y, p.z, p.y));
    float ft = t[0];
    float s = 1.0f - ft;
    Unk_Vec3 r;
    r.x = a.x * s + ft * b.x;
    r.y = a.y * s + ft * b.y;
    r.z = s * a.z + ft * b.z;
    return r;
}

// @func 0x006e3260
// m_point = GetVert0 + t (GetVert1 - GetVert0), t the x/z parameter of p (Unk_XzParam).
void sub_06e3260(Unk_FeatureEdgeHit* self, const Unk_Vec4& p)
{
    Unk_Vec4 v0 = self->m_ref.GetVert0();
    Unk_Vec4 v1 = self->m_ref.GetVert1();
    __m128 d = _mm_sub_ps(v1.m, v0.m);
    __m128 t = Unk_XzParam(v0.m, v1.m, p.m);
    self->m_point.m = _mm_add_ps(v0.m, _mm_mul_ps(t, d));
}

// @func 0x006e3960
// m_maxSize = maxSize; m_pHandles = new RigidBodyHandle[maxSize] (zeroed by the constructor).
void sub_06e3960(Unk_FeatureBodyList* self, int32_t maxSize)
{
    self->m_maxSize = maxSize;
    self->m_pHandles = new RigidBodyHandle[maxSize];
}

// @func 0x006e4170
void sub_06e4170(Unk_FeatureBodyList* self, const RigidBody* pBody)
{
    RigidBodyHandle* pHandles = self->m_pHandles;
    if (pHandles == NULL || self->m_size >= self->m_maxSize)
        return;
    int32_t i = self->m_size++;
    RigidBodyHandle h;
    sub_0a6dec0(&h, pBody);
    pHandles[i].m_id = h.m_id;
    pHandles[i].m_pBody = h.m_pBody;
}

// @func 0x006e41c0
// Copies another list of the same capacity; nothing is copied when the capacities differ (after
// the assert), but the count and flag are cleared first.
void Unk_FeatureBodyList::CloneFrom(const Unk_FeatureBodyList* pRhs)
{
    m_size = 0;
    field_28 = 0;
    RECON_ASSERT(m_maxSize == pRhs->m_maxSize, "m_maxSize == pRhs->m_maxSize", s_file, "CloneFrom", 0x10e);
    if (m_maxSize != pRhs->m_maxSize)
        return;
    for (uint32_t i = 0; i < (uint32_t)pRhs->m_size; ++i) {
        m_pHandles[i].m_id = pRhs->m_pHandles[i].m_id;
        m_pHandles[i].m_pBody = pRhs->m_pHandles[i].m_pBody;
    }
    m_size = pRhs->m_size;
    field_28 = pRhs->field_28;
    field_10 = pRhs->field_10;
}

// @func 0x006e5960
// Probe i of the job: (hit ? hit fraction * 10 : 10) * f + 0.15.
float sub_06e5960(Unk_CastJob* job, int32_t i, float f)
{
    float r;
    if (sub_0937810(job, i, 0))
        r = sub_0937970(job, i, 0).m[0] * 10.0f;
    else
        r = 10.0f;
    return r * f + 0.15f;
}


using Vec709=Unk_Vec4;
using Ref709=Unk_FeatureEdgeRef;
using Filter709=Unk_FeatureFilter;
using Job709=Unk_CastJob;
struct Unk_ProbeFilter28;
void sub_092a240(Job709*,const Vec709*,const Vec709*,float,const Unk_ProbeFilter28*,uint32_t,int32_t);
struct Probe709 {
    Vec709 start,delta;
    float radius;
};
static Vec709 y709() { return Vec709(_mm_set_ps(0,0,1,0)); }
static Probe709 probe709(const Ref709* edge,const Vec709& point,int kind,Vec709& up,float scale,
                         const Vec709* overrideNormal=nullptr) {
    auto wall=edge->GetWallNormal(up);
    if (kind) {
        auto q=kind==1?edge->sub_06ebae0():kind==2?edge->GetGrabQuaternionSpiderMode():edge->sub_06ec2c0();
        up.m=UnkQ_Rotate(q.m,y709().m);
        wall.m=UnkQ_Rotate(q.m,_mm_set_ps(0,-1,0,0));
    }
    if (overrideNormal) wall=*overrideNormal;
    Probe709 p;
    p.start.m=point.m+wall.m*_mm_set1_ps(.3f*scale);
    p.delta.m=up.m*_mm_set1_ps(-10*scale)+wall.m*_mm_set1_ps(2.68f*scale);
    p.radius=.15f*scale;
    return p;
}
static float depth709(const Probe709& p,const Filter709& filter,float scale) {
    alignas(16) uint8_t storage[0xd0];
    auto job=(Job709*)storage;
    sub_0936f00(job);
    sub_0929d40("",0,"");
    sub_092a240(job,&p.start,&p.delta,p.radius,(const Unk_ProbeFilter28*)&filter,0,1);
    float t=sub_092a3a0(job,nullptr);
    sub_0927c10(job);
    return (t<0?10:t*10)*scale+p.radius;
}
// In these two probes the reference is the first member of the hit.

// @func 0x006e50f0
float sub_06e50f0(const Ref709* edge,float scale) {
    Filter709 filter;
    sub_06ecf90(&filter,nullptr);
    Vec709 up=y709();
    return depth709(probe709(edge,((const Unk_FeatureEdgeHit*)edge)->m_point,0,up,scale),filter,scale);
}

// @func 0x006e5260
float sub_06e5260(const Ref709* edge,const Vec709* point,int kind,Vec709* up,Filter709 filter,float scale) {
    return depth709(probe709(edge,*point,kind,*up,scale),filter,scale);
}

// @func 0x006e5490
float sub_06e5490(const Ref709* edge,float scale) {
    Filter709 filter;
    sub_06ecfe0(&filter);
    Vec709 up=y709();
    return depth709(probe709(edge,((const Unk_FeatureEdgeHit*)edge)->m_point,0,up,scale),filter,scale);
}

// @func 0x006e5600
void sub_06e5600(const Ref709* edge,Probe709* out,const Vec709* point,int kind,float scale) {
    Vec709 up=y709();
    *out=probe709(edge,*point,kind,up,scale);
}

// @func 0x006e5780
void sub_06e5780(Ref709* edge,Job709* job,int* index,Vec709* point,int kind,
                         const Vec709* normal,Filter709 filter,float scale) {
    Vec709 up=y709();
    Probe709 p=probe709(edge,*point,kind,up,scale,normal);
    Vec709 end(p.start.m+p.delta.m);
    sub_0937240(job,*index,&p.start,&end);
    sub_09372b0(job,*index,p.radius);
    sub_09375a0(job,*index,&filter);
    ++*index;
}
#include "unk/anim-layer.h"
#include <string.h>
void sub_0c84640(const char*,...);
void* sub_0a6c4d0(const RigidBody*);
template<class T> static T& field709(void* obj,int off) {
    return *(T*)((uint8_t*)obj+off);
}
using Bodies709=Unk_FeatureBodyList;
using Db709=Unk_FeatureDb;
using Edges709=Unk_FeatureList<const Unk_FeatureEdge*>;
using Covers709=Unk_FeatureList<const Unk_FeatureCover*>;
using Corners709=Unk_FeatureList<const Unk_FeatureCorner*>;
using EdgeHits709=Unk_FeatureList<Unk_FeatureEdgeHit>;
using CoverHits709=Unk_FeatureList<Unk_FeatureEdgePoint>;
struct Corner709 {
    Vec709 bottom,top,wall,other,reserved;
    uint32_t flags,pad54;
    RigidBodyHandle body,ground;
    uint32_t source,pad7c;
    const Unk_FeatureCorner* original;
};
static_assert(sizeof(Corner709)==0x90,"corner stride");
using CornerHits709=Unk_FeatureList<Corner709>;
static bool g_161f5d1;
template<class T>
static uint32_t reserve709(Unk_FeatureList<T>* hits,uint32_t count,bool* warned,const char* msg) {
    uint32_t space=hits->m_allocSize-hits->m_size;
    if (count>space) {
        count=space;
        if (!*warned) {
            *warned=true;
            sub_0c84610(2);
            sub_0c84640(msg,hits->m_allocSize);
        }
    }
    auto first=hits->m_size;
    hits->m_size+=count;
    return first;
}

// @func 0x006e3050
void sub_06e3050(const Edges709* src,const RigidBody* body,EdgeHits709* out,const Vec709* p,bool* warned) {
    auto start=reserve709(out,src->m_size,warned,"ERROR: Too many edges! (%d) Player might not jump/edge correctly!\n");
    for (auto k=start;k<out->m_size;++k) {
        auto hit=out->m_pData+k;
        hit->m_ref=Ref709(body,src->m_pData[k-start]);
        sub_06e3260(hit,*p);
    }
}

// @func 0x006e3350
void sub_06e3350(const Covers709* src,const RigidBody* body,CoverHits709* out,const Vec709* p,bool* warned) {
    auto start=reserve709(out,src->m_size,warned,"ERROR: Too many covers! (%d) Player might take cover correctly!\n");
    for (auto k=start;k<out->m_size;++k) {
        auto& hit=out->m_pData[k];
        sub_0a6dec0(&hit.m_handle,body);
        hit.m_pEdge=(const Unk_FeatureEdge*)src->m_pData[k-start];
        hit.sub_06ed370(*p);
    }
}

// @func 0x006e3530
void sub_06e3530(const Corners709* src,const RigidBody* body,CornerHits709* out,bool* warned) {
    if (out->m_size+src->m_size>out->m_allocSize) g_161f5d1=true;
    auto start=reserve709(out,src->m_size,warned,"ERROR: Too many corners! (%d)\n");
    for (auto k=start;k<out->m_size;++k) {
        auto& hit=out->m_pData[k];
        auto c=src->m_pData[k-start];
        Locator loc(_mm_setzero_ps(),_mm_set_ps(1,0,0,0));
        if (body) loc=sub_06e2ec0(body);
        hit.bottom.m=UnkQ_Rotate(loc.m_rot.m,Unk_LoadFloat3(c->m_vert0))+loc.m_pos.m;
        hit.top.m=UnkQ_Rotate(loc.m_rot.m,Unk_LoadFloat3(c->m_vert1))+loc.m_pos.m;
        hit.wall.m=UnkQ_Rotate(loc.m_rot.m,Unk_LoadFloat3(c->m_dir18));
        hit.other.m=UnkQ_Rotate(loc.m_rot.m,Unk_LoadFloat3(c->m_dir24));
        hit.flags=c->m_flags;
        sub_0a6dec0(&hit.body,body);
        hit.ground=RigidBodyHandle();
        hit.source=hit.pad7c=0;
        hit.original=c;
    }
}
static void gather709(Bodies709* list,RigidBody* body,bool all) {
    if (!body || !sub_08e97a0((Unk_RigidBodyData*)body)) return;
    if (!all && !(0x100418ull>>(field709<uint8_t>(body,0xf0)&63)&1)) return;
    auto db=(Db709*)sub_0a6c4d0(body);
    if (!db || !(db->m_numEdges || db->m_numCorners || db->m_numCovers)) return;
    if (sub_0c743f0(list->field_10,field709<Vec709>(body,0)))
        sub_0a6dec0(list->m_pHandles+list->m_size++,body);
}

// @func 0x006e39c0
void sub_06e39c0(Unk_AnimData* anim,void* context) {
    auto list=(Bodies709*)context;
    if (!sub_0c743f0(list->field_10,field709<Vec709>(field709<void*>(anim,0xf0),32)) ||
        list->m_size>=list->m_maxSize) return;
    auto h=field709<void*>(anim,0xa0);
    auto id=field709<uint32_t>(anim,0xa8);
    auto proc=h?field709<Process*>(h,8):nullptr;
    if (!id || !proc || field709<uint32_t>(proc,0x8c)!=id) return;
    field709<uint8_t>(proc,0x46)=1;
    auto obj=sub_07dbfd0(proc);
    if (!obj || (field709<uint16_t>(obj,0x2f0)&2)) return;
    bool all=field709<uint16_t>(obj,0x2f0)&4;
    auto root=(*(RigidBody*(***)(NdGameObject*))obj)[0x388/8](obj);
    gather709(list,root,all);
    auto group=field709<void*>(obj,0x210);
    if (!group) return;
    auto bodies=field709<uint8_t*>(group,0x48);
    for (uint32_t i=0;i<field709<uint32_t>(group,16) && list->m_size<list->m_maxSize;++i)
        gather709(list,(RigidBody*)(bodies+i*0x120),all);
}

// @func 0x006e3d60
void sub_06e3d60(void* query,const Vec709* center,const Vec709* radius) {
    auto list=(Bodies709*)query;
    list->m_size=0;
    list->field_28=0;
    if (!sub_08e4250()) return;
    list->field_10.m=_mm_blend_ps(center->m,radius->m,8);
    alignas(128) Unk_AnimSlotMask mask;
    memcpy(&mask,g_172ad80+0x800,0x200);
    sub_09ffcc0((Unk_AnimMgr*)g_172ad80,&mask,sub_06e39c0,list);
    list->field_28=1;
}
static __m128 component709(Corner709* hit,int i) {
    const char* names[]={"GetBottom","GetTop","GetWallNormal","GetOtherNormal"};
    RECON_ASSERT(hit->source!=2,"m_source != kUninitialized",".\\gamelib/feature/feature-db-ref.h",names[i],0xf9+i);
    if (hit->source) return field709<Vec709>(hit,i*16).m;
    auto frame=sub_06e2ec0(hit->body.ToBody());
    auto c=hit->original;
    auto v=Unk_LoadFloat3(i==0?c->m_vert0:i==1?c->m_vert1:i==2?c->m_dir18:c->m_dir24);
    auto rotated=UnkQ_Rotate(frame.m_rot.m,v);
    return i<2?rotated+frame.m_pos.m:rotated;
}
static __m128 normalized709(__m128 v) {
    auto n=UnkV_Dot3(v,v);
    auto inv=_mm_rsqrt_ps(n);
    return v*(inv+inv*_mm_set1_ps(.5f)*(_mm_set1_ps(1)-inv*inv*n));
}

// @func 0x006e59c0
void sub_06e59c0(Corner709* hits,void* probes,uint32_t count,float scale) {
    float r=.35f*scale;
    float h=(r+1)*scale;
    for (uint32_t i=0;i<count;++i) {
        auto c=hits+i;
        auto top=component709(c,1);
        auto bottom=component709(c,0);
        auto up=normalized709(top-bottom);
        auto& p=field709<Probe709>(probes,0xa0*i);
        p.start.m=bottom+up*_mm_set1_ps(h*scale)+component709(c,2)*_mm_set1_ps((r+.15f)*scale)
                  -component709(c,3)*_mm_set1_ps((r-.05f)*scale);
        p.delta.m=up*_mm_set1_ps(-(h+.15f)*scale);
        p.radius=r*scale;
    }
}

// @func 0x006e6510
void sub_06e6510(Corner709* c,RigidBody* body) {
    RECON_ASSERT(c->source!=2,"m_source != kUninitialized",".\\gamelib/feature/feature-db-ref.h","SetGroundPhysObject",0x121);
    sub_0a6dec0(&c->ground,body);
    if (body) {
        auto loc=sub_06e2ec0(body);
        c->reserved.m=UnkQ_Rotate(UnkQ_Conj(loc.m_rot.m),component709(c,0)-loc.m_pos.m);
    }
}

// @func 0x006e61a0
bool sub_06e61a0(Corner709* c,void* probe) {
    auto top=component709(c,1);
    auto bottom=component709(c,0);
    float t=field709<float>(probe,0x90);
    if (!(t>=0)) return false;
    auto delta=field709<Vec709>(probe,0).m+field709<Vec709>(probe,16).m*_mm_set1_ps(t)-field709<Vec709>(probe,64).m;
    if (!(UnkV_Dot3(normalized709(top-bottom),normalized709(delta))[0]>=.5f)) return false;
    auto body=field709<RigidBody*>(probe,0x60);
    if (!body) return false;
    sub_06e6510(c,body);
    return true;
}
using Mgr709=Unk_FeatureDbMgr;
using List709=Unk_FeatureList<Db709*>;
static Mgr709* manager709() { return (Mgr709*)g_161f5d8; }
static Locator identity709() { return Locator(_mm_setzero_ps(),_mm_set_ps(1,0,0,0)); }
template<class Fn> static void dynamic709(Bodies709* list,Fn visit) {
    if (!list) return;
    for (int i=0;i<list->m_size;++i) {
        auto body=list->m_pHandles[i].ToBody();
        if (!body) continue;
        auto db=(Db709*)sub_0a6c4d0(body);
        if (!db) continue;
        auto loc=sub_06e2ec0(body);
        visit(db,body,&loc);
    }
}
template<class Fn> static void fixed709(Fn visit) {
    auto mgr=manager709();
    for (int i=0;i<mgr->m_numActive;++i)
        if (auto db=sub_06e72c0(mgr,i)) visit(db,i);
}
template<class T> static Unk_FeatureList<const T*> tmp709() {
    return {0,512,new const T*[512]};
}
template<class T,class H,class Search,class Append>
static void region709(Unk_Region* region,H* out,Bodies709* list,List709* dbs,bool fixed,Search search,Append append) {
    bool warned=false;
    Vec709 origin(_mm_setzero_ps());
    auto found=tmp709<T>();
    if (fixed) fixed709([&](Db709* db,int i) {
        found.m_size=0;
        search(db,&found,region,nullptr);
        if (found.m_size) dbs->PushBack(db);
        auto body=(RigidBody*)(intptr_t)sub_06e72e0(manager709(),i);
        append(&found,body,out,&origin,&warned);
    });
    dynamic709(list,[&](Db709* db,RigidBody* body,Locator* loc) {
        found.m_size=0;
        search(db,&found,region,loc);
        if (found.m_size) dbs->PushBack(db);
        append(&found,body,out,&origin,&warned);
    });
}

// @func 0x006e4270
void sub_06e4270(Unk_Region* r,EdgeHits709* out,Bodies709* list,List709* dbs,bool fixed) {
    region709<Unk_FeatureEdge>(r,out,list,dbs,fixed,sub_06e80f0,sub_06e3050);
}

// @func 0x006e4580
void sub_06e4580(Unk_Region* r,CoverHits709* out,Bodies709* list,List709* dbs) {
    region709<Unk_FeatureCover>(r,out,list,dbs,true,sub_06e8940,sub_06e3350);
}
static Vec709 sphere709(const Vec709& sphere,const Locator& loc) {
    auto v=UnkQ_InvRotate(loc.m_rot.m,sphere.m-loc.m_pos.m);
    return Vec709(_mm_blend_ps(v,sphere.m,8));
}
static void edges709(Vec709 sphere,const Vec709& point,EdgeHits709* hits,Bodies709* list,
                     const Vec709* up,const float* limit) {
    hits->m_size=0;
    auto found=tmp709<Unk_FeatureEdge>();
    bool warned=false;
    auto identity=identity709();
    fixed709([&](Db709* db,int i) {
        found.m_size=0;
        sub_06e9170(db,&found,&sphere,&identity,up,limit);
        auto body=(RigidBody*)(intptr_t)sub_06e72e0(manager709(),i);
        sub_06e3050(&found,body,hits,&point,&warned);
    });
    dynamic709(list,[&](Db709* db,RigidBody* body,Locator* loc) {
        found.m_size=0;
        auto local=sphere709(sphere,*loc);
        sub_06e9170(db,&found,&local,loc,up,limit);
        sub_06e3050(&found,body,hits,&point,&warned);
    });
}

// @func 0x006e4d30
void sub_06e4d30(const Vec709* sphere,uint32_t* count,void* bodies,void* up,const Vec709* limit,float) {
    edges709(*sphere,*sphere,(EdgeHits709*)count,(Bodies709*)bodies,(Vec709*)up,(const float*)limit);
}

// @func 0x006e4890
void sub_06e4890(const Unk_FeatureSphere* sweep,uint32_t* count,void* bodies,void* up,
                         const Vec709* limit,float unused) {
    Vec709 start(sweep->m_sphere);
    auto delta=sweep->field_10;
    float length=__builtin_sqrtf(UnkV_Dot3(delta,delta)[0]);
    if (length<.01f) {
        sub_06e4d30(&start,count,bodies,up,limit,unused);
        return;
    }
    Vec709 bound(start.m+delta*_mm_set1_ps(.5f));
    bound.m[3]=start.m[3]+length*.5f;
    edges709(bound,start,(EdgeHits709*)count,(Bodies709*)bodies,(Vec709*)up,(const float*)limit);
}
static Unk_FeatureCapsule capsule709(const Unk_FeatureSphere* sweep,const Locator& loc) {
    return {sphere709(Vec709(sweep->m_sphere),loc),Vec709(UnkQ_InvRotate(loc.m_rot.m,sweep->field_10))};
}
struct Unk_PosQuat;
void sub_0c6f390(Unk_Mat34*,const Unk_PosQuat&);

// @func 0x006e6740
void sub_06e6740(const Unk_FeatureSphere* sweep,const void*,uint32_t* count,void* bodies) {
    auto out=(CornerHits709*)count;
    auto found=tmp709<Unk_FeatureCorner>();
    Unk_Mat34 identity={{{1,0,0,0},{0,1,0,0},{0,0,1,0}}};
    fixed709([&](Db709* db,int) {
        sub_06e9ae0(db,&found,(const Unk_FeatureCapsule*)sweep,identity);
    });
    out->m_size=0;
    if (found.m_size>out->m_allocSize) found.m_size=out->m_allocSize;
    bool warned=false;
    sub_06e3530(&found,(RigidBody*)g_161f5c8,out,&warned);
    dynamic709((Bodies709*)bodies,[&](Db709* db,RigidBody* body,Locator* loc) {
        auto local=capsule709(sweep,*loc);
        Unk_Mat34 mat;
        sub_0c6f390(&mat,*(const Unk_PosQuat*)loc);
        found.m_size=0;
        sub_06e9ae0(db,&found,&local,mat);
        sub_06e3530(&found,body,out,&warned);
    });
}

// @func 0x006e6e20
void sub_06e6e20(const Unk_FeatureSphere* sweep,const void*,uint32_t* count,void* bodies) {
    auto out=(CoverHits709*)count;
    auto found=tmp709<Unk_FeatureCover>();
    auto identity=identity709();
    Vec709 origin(sweep->m_sphere);
    fixed709([&](Db709* db,int) {
        sub_06ea0a0(db,&found,(const Unk_FeatureCapsule*)sweep,&identity);
    });
    out->m_size=0;
    if (found.m_size>out->m_allocSize) found.m_size=out->m_allocSize;
    bool warned=false;
    sub_06e3350(&found,(RigidBody*)g_161f5c8,out,&origin,&warned);
    dynamic709((Bodies709*)bodies,[&](Db709* db,RigidBody* body,Locator* loc) {
        auto local=capsule709(sweep,*loc);
        found.m_size=0;
        sub_06ea0a0(db,&found,&local,loc);
        sub_06e3350(&found,body,out,&origin,&warned);
    });
}
