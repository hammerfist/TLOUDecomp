// TU 496. Module game/player inferred from adjacent TUs and call targets.

// Additional reconstruction by player8.
#include "unk/player-tu0496-more.h"
#include <math.h>
#include <float.h>
using namespace EdgeDetail;
using namespace ShimmySearch;
float sub_06e5260(const Unk_FeatureEdgeRef*,const Unk_Vec4*,I32,const Unk_Vec4*,Unk_FeatureFilter,float);
namespace {
using Vec = Unk_Vec4;
inline Vec upAxis() { return _mm_setr_ps(0,1,0,0); }
inline void setup(Search* s, const Locator& pose, const Locator& base)
{
    auto& d = *s->definition;
    s->target.m = _mm_add_ps(pose.m_pos.m,UnkQ_Rotate(pose.m_rot.m,d.offset.m));
    s->normal.m = UnkQ_Rotate(base.m_rot.m,d.normal.m);
    s->center.m = _mm_add_ps(pose.m_pos.m,UnkQ_Rotate(pose.m_rot.m,d.center.m));
}
inline Vec vector(float x,float y,float z,float w=0.f) { return _mm_setr_ps(x,y,z,w); }
// 0x4cd3c5, 0x4cd4b2 and 0x4cda48 resolve the handle again on assignment.
inline void rebindEdge(Unk_FeatureEdgeRef& to, const Unk_FeatureEdgeRef& from)
{
    new (&to) Unk_FeatureEdgeRef(from.m_handle.ToBody(),from.m_pSrcEdge);
}
inline void setHit(Unk_LedgeCandidate& to, const Unk_LedgeCandidate& from)
{
    new (&to.edge) Unk_FeatureEdgeRef(from.edge.m_handle.ToBody(),from.edge.m_pSrcEdge);
    to.point = from.point;
}
}

// @func 0x0004cd150
bool sub_04cd150(const Unk_FeatureEdgeRef& start, const Unk_FeatureEdgeRef& target)
{
    if (sameEdge(target,start)) return true;
    if (!start.m_pSrcEdge) return false;
    auto edge = adjacent(start,false);
    for (int side=0; side<2; ++side) {
        if (side) rebindEdge(edge,adjacent(start,true));
        while (edge.m_pSrcEdge && (edge.GetFlags()&0x24)) {
            if (sameEdge(target,edge)) return true;
            if (sameEdge(edge,start)) return false;
            rebindEdge(edge,adjacent(edge,side!=0));
        }
    }
    return false;
}

// @func 0x0004cd670
bool sub_04cd670(const Unk_FeatureEdgeRef& start, const Unk_FeatureEdgeRef& target)
{
    if (sameEdge(target,start)) return false;
    if (!start.m_pSrcEdge) return true;
    auto p = target.GetVert0();
    auto a = _mm_sub_ps(p.m,start.GetVert0().m);
    auto b = _mm_sub_ps(p.m,start.GetVert1().m);
    bool next = !(dot(a,a)<dot(b,b));
    auto previous = start.GetWallNormal(upAxis());
    auto edge = adjacent(start,next);
    while (edge.m_pSrcEdge && (edge.GetFlags()&0x24)) {
        auto normal = edge.GetWallNormal(upAxis());
        if (dot(previous.m,normal.m)<.35f) return true;
        if (sameEdge(target,edge) || sameEdge(edge,start)) return false;
        rebindEdge(edge,adjacent(edge,next));
        previous = normal;
    }
    return true;
}

// @func 0x0004cdab0
bool sub_04cdab0(Character* p, Locator* loc, Unk_FeatureEdgeRef* current, int unused, const Unk_Vec4* stick, Unk_ShimmyEdgeResult* out, int mode)
{
    Unk_FeatureSphere sphere = {_mm_blend_ps(loc->m_pos.m,_mm_set1_ps(.95262796f),8),_mm_setzero_ps()};
    ScopedTempAllocator temp("",0,"");
    Unk_ShimmyEdgeList list = {0,64,static_cast<Unk_LedgeCandidate*>(::operator new[](64*sizeof(Unk_LedgeCandidate)))};
    Vec up = upAxis(), limit(_mm_set1_ps(.707f));
    sub_06e4890(&sphere,&list.count,field<void*>(p,0x1e08),&up,&limit,.3f);
    auto edge = *current;
    return sub_04cdbf0(&list,p,loc,&edge,unused,stick,out,mode,nullptr,nullptr);
}

// @func 0x0004cdbf0
bool sub_04cdbf0(Unk_ShimmyEdgeList* list, Character* p, Locator* loc, Unk_FeatureEdgeRef* current, int unused, const Unk_Vec4* stick, Unk_ShimmyEdgeResult* out, int mode, const Unk_FeatureSphere* bounds, void* cache)
{
    // The pair of vertical moves are initialized once at 0x15ea9c0.
    static Definition moves[] = {
        {vector(0,.6f,0,.6f),vector(0,.48f,0,.48f),vector(0,0,-1),Vec(_mm_set1_ps(.25f)),
         upAxis(),50.f,0x9d9e8e87,1,3,0},
        {vector(0,-.6f,0,-.6f),vector(0,-.48f,0,-.48f),vector(0,0,-1),Vec(_mm_set1_ps(.25f)),
         vector(0,-1,0),50.f,0x2f49af32,1,3,0}
    };
    Unk_FeatureSphere sphere = {_mm_blend_ps(loc->m_pos.m,_mm_set1_ps(1.42894185f),8),_mm_setzero_ps()};
    if (bounds) sphere = *bounds;
    bool adjust = sub_0a7f180(p,0xd69dcc37);
    int screen = field<I32>(p,0x27d4);
    auto camera = sub_04af780(screen,adjust);
    sub_04af340(screen,adjust);
    Vec input = sub_044c950(p,stick,loc);
    if (cache) input = sub_044d070(cache,p,stick,loc);
    if (g_15f5110[0x1dd]) {
        sub_0aa82a0(0);
        sub_0aa82a0(0);
    }
    ScopedTempAllocator temp("",0,"");
    Unk_ShimmyEdgeList nearby = {0,64,static_cast<Unk_LedgeCandidate*>(::operator new[](64*sizeof(Unk_LedgeCandidate)))};
    if (list) {
        Vec face(neg(forward(loc->m_rot.m))), limit(_mm_set1_ps(-.71f));
        sub_0497390(list,&nearby,&sphere,&face,&limit);
    }
    float x,y,x1,y1;
    if (!sub_0aad640(&camera,&x,&y,&loc->m_pos)) return false;
    U32 mask = sub_0a7f180(p,0xd69dcc37) ? 1 : sub_0a7f180(p,0x1d5fb978) ? 8 : 0;
    Vec side(_mm_add_ps(loc->m_pos.m,right(loc->m_rot.m)));
    float angle = -15.f;
    if (sub_0aad640(&camera,&x1,&y1,&side)) {
        auto delta = _mm_setr_ps(x1-x,y1-y,0,y1-y);
        auto dir = UnkV_NormalizeOr(delta,UnkV_Dot3(delta,delta),_mm_setr_ps(0,0,1,0));
        if (dot(dir,stick->m)<0.f) angle = 15.f;
    }
    Locator poses[5];
    poses[0] = *loc;
    for (int i=1; i<5; ++i) {
        auto axis = i<3 ? vertical(loc->m_rot.m) : right(loc->m_rot.m);
        float half = angle*(i&1 ? .017453292f : -.017453292f)*.5f;
        auto rot = _mm_blend_ps(scale(axis,sinf(half)),_mm_set1_ps(cosf(half)),8);
        poses[i] = Locator(loc->m_pos.m,UnkQ_Mul(normQ(rot),loc->m_rot.m));
    }
    struct Candidate { Definition* move; float score; };
    Candidate candidates[2];
    int count = 0;
    for (auto& d : moves) {
        if (!(d.mask&mask) || (mode && d.mode!=U32(mode))) continue;
        Vec dir(UnkQ_Rotate(loc->m_rot.m,d.direction.m));
        sub_0449980(&loc->m_pos,&dir,&camera);
        float score = d.mode==2 ? 0.f : dot(input.m,dir.m);
        if (!(score>=cosf(d.angle*.017453292f))) continue;
        if (count) {
            auto& prev = candidates[count-1];
            if (prev.move->id==d.id && prev.move->mode==d.mode &&
                length(_mm_sub_ps(d.offset.m,prev.move->offset.m))<.01f) {
                if (score>prev.score) prev.score = score;
                continue;
            }
        }
        candidates[count++] = {&d,score};
    }
    for (auto& pose : poses) {
        Unk_ShimmyEdgeResult best;
        float bestScore = 0.f;
        for (int i=0; i<count; ++i) {
            auto* d = candidates[i].move;
            if (!d) continue;
            Unk_ShimmyEdgeResult hit;
            Search s;
            s.definition = d;
            s.blocked = s.midpoint = false;
            float size = p->vf_1a0();
            bool success = false;
            if (!(d->flags&4) || g_15f5110[0x1df]) {
                s.midpoint = current->sub_06ecd90(upAxis(),Vec(_mm_set1_ps(.707f))) && sub_044c7a0(current);
                success = sub_04cf2d0(&s,&nearby,nearby.count,*current,*loc,pose,&hit,size);
            }
            if (!success) {
                if (g_15f5110[0x1dd]) sub_04cefe0(&s,pose,*loc);
                if (s.blocked) candidates[i].move = nullptr;
                continue;
            }
            if (d->id==0x386b1ad5 && ((hit.hit.edge.GetFlags()&0x20) || !sub_04cd150(*current,hit.hit.edge))) continue;
            float score = candidates[i].score;
            if (fabsf(d->normal.m[0])>.5f) {
                float t = clamp01((score-.1f)/.9f);
                score = t+(1.f-t)*.77604443f;
            }
            if (g_15f5110[0x1dd]) sub_04cefe0(&s,pose,*loc);
            if (score>bestScore) {
                best = hit;
                bestScore = score;
            }
        }
        if (!best.field_00) continue;
        auto* d = reinterpret_cast<Definition*>(best.field_00);
        if (d->mode==2 && sub_04cd150(*current,best.hit.edge) && !sub_04cd670(*current,best.hit.edge)) return false;
        if (d->mode==1 && sub_04cd150(*current,best.hit.edge)) return false;
        *out = best;
        return true;
    }
    return false;
}

// @func 0x0004cefe0
void sub_04cefe0(ShimmySearch::Search* s, const Locator& pose, const Locator& base)
{
    if ((s->definition->flags&4) && !g_15f5110[0x1df]) return;
    setup(s,pose,pose);
    sub_0c6e230(Vec(forward(pose.m_rot.m)),upAxis(),true);
    setup(s,pose,base);
}

// @func 0x0004cf2d0
bool sub_04cf2d0(ShimmySearch::Search* s, Unk_ShimmyEdgeList* list, U32 count, const Unk_FeatureEdgeRef& current, const Locator& base, const Locator& pose, Unk_ShimmyEdgeResult* result, float scaleFactor)
{
    setup(s,pose,base);
    s->threshold.m = _mm_set1_ps(cosf(s->definition->angle*.017453292f));
    BoundFrame bestFrame, frame;
    Unk_LedgeCandidate best = {{nullptr,nullptr},{}};
    float distance = FLT_MAX;
    for (U32 i=0; i<count; ++i) {
        auto& candidate = list->items[i];
        float d = sub_04cf6a0(s,candidate.edge,current,pose,&frame,scaleFactor);
        if (distance>d && (candidate.edge.GetFlags()&0x20)) {
            bestFrame = frame;
            setHit(best,candidate);
            distance = d;
        }
    }
    if (distance==FLT_MAX) return false;
    result->field_00 = uintptr_t(s->definition);
    result->frame = bestFrame;
    setHit(result->hit,best);
    sub_078b000(&result->handle,nullptr);
    return true;
}

// @func 0x0004cf6a0
float sub_04cf6a0(ShimmySearch::Search* s, const Unk_FeatureEdgeRef& edge, const Unk_FeatureEdgeRef& current, const Locator& pose, BoundFrame* frame, float scaleFactor)
{
    if (!(edge.GetFlags()&0x24)) return FLT_MAX;
    I32 style = field<I32>(g_15f5110,0x110);
    Vec n = style==0 ? edge.GetWallNormal(upAxis()) : style==1 ? edge.sub_06eba50() : edge.sub_06ebf20();
    if (dot(n.m,s->normal.m)<s->threshold.m[0]) return FLT_MAX;
    auto& d = *s->definition;
    auto start = s->target.m;
    auto end = start;
    if (d.mode==2)
        end = _mm_add_ps(pose.m_pos.m,UnkQ_Rotate(pose.m_rot.m,_mm_blend_ps(d.offset.m,_mm_setzero_ps(),1)));
    Unk_FeatureSeg seg = {{start[0],start[1],start[2]},{end[0],end[1],end[2]}};
    Unk_SegSegResult hit;
    sub_04956c0(&hit,&edge,&seg);
    if (hit.field_00<0.f || hit.field_00>1.f) return FLT_MAX;
    Vec point(_mm_add_ps(edge.GetVert0().m,scale(edge.sub_06eb310().m,clamp01(hit.field_00))));
    if (s->midpoint && (edge.GetFlags()&0x20)) point = edge.sub_06eb560();
    auto local = UnkQ_InvRotate(pose.m_rot.m,_mm_sub_ps(point.m,pose.m_pos.m));
    float size = d.mode==2 ? field<float>(g_15f5110,0x130) : 1.f;
    auto delta = _mm_sub_ps(local,d.center.m);
    for (int i=0; i<3; ++i)
        if (!(fabsf(delta[i])<size*d.extent.m[i])) return FLT_MAX;
    if (!s->midpoint && (edge.GetFlags()&0x20)) point = edge.sub_06eb560();
    if (!(d.flags&2) && sub_04cd150(current,edge)) return FLT_MAX;
    bool allowed = sub_04cfc20(s,current,pose.m_pos,edge,point,scaleFactor);
    if (allowed && !(d.flags&1)) {
        I32 kind = (edge.GetFlags()>>13)&1;
        Unk_FeatureFilter filter;
        sub_06ecf90(&filter,nullptr);
        Vec up = upAxis();
        allowed = sub_06e5260(&edge,&point,kind>style ? kind : style,&up,filter,scaleFactor)>=scaleFactor*1.45f;
    }
    if (!allowed) {
        s->blocked = true;
        return FLT_MAX;
    }
    auto rot = style==2 ? edge.GetGrabQuaternionSpiderMode() : style==1 ? edge.sub_06ebae0() : edge.sub_06ec2c0();
    auto* body = edge.m_handle.ToBody();
    if (body && !sub_0a6c2d0(body)) body = nullptr;
    *frame = BoundFrame(Locator(point.m,rot.m),Unk_Binding(body));
    return length(_mm_sub_ps(d.offset.m,local));
}

// @func 0x0004cfc20
bool sub_04cfc20(ShimmySearch::Search* s, const Unk_FeatureEdgeRef& current, const Unk_Vec4& start, const Unk_FeatureEdgeRef& edge, const Unk_Vec4& end, float scaleFactor)
{
    if (s->definition->mode!=2 && !g_15f5110[0x4f]) return true;
    if (!current.sub_06ecd90(upAxis(),Vec(_mm_set1_ps(.707f)))) return true;
    auto a = current.GetWallNormal(upAxis()).m;
    auto b = edge.GetWallNormal(upAxis()).m;
    float radius = scaleFactor*.2f, offset = radius+scaleFactor*.1f;
    auto p = _mm_add_ps(start.m,scale(a,offset));
    auto q = _mm_add_ps(end.m,scale(b,offset));
    auto delta = _mm_sub_ps(q,p);
    float amount = dot(a,delta);
    if (amount>=0) return true;
    Unk_SimpleProbe probes[2] = {};
    auto other = _mm_sub_ps(neg(delta),scale(b,dot(b,neg(delta))));
    probes[0].m_start.m = p;
    probes[0].m_dir.m = _mm_sub_ps(delta,scale(a,amount));
    probes[1].m_start.m = _mm_add_ps(q,other);
    probes[1].m_dir.m = neg(other);
    probes[0].m_radius = probes[1].m_radius = radius;
    probes[0].m_result.m_t = probes[1].m_result.m_t = -1.f;
    Unk_FeatureFilter filter;
    sub_06ecf90(&filter,nullptr);
    sub_0923d00("",0,"");
    _SimpleProbeBatched(probes,&filter,2,0,7);
    return probes[0].m_fraction<0.f && probes[1].m_fraction<0.f;
}
