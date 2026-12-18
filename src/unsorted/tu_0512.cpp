// TU 512. Module game/player inferred from adjacent TUs and call targets.

// Additional reconstruction by player8.
#include "unk/player-tu0512-more.h"
#include "unk/player-nav-packs.h"
#include "unk/game-net.h"
#include <float.h>
#include <stdio.h>
using namespace NavPackDetail;
using namespace PlayerCover;
Character* GetPlayer(I32 index);
bool sub_049c9d0(I32 screen, const Unk_Vec4& point, Unk_Vec4& direction);
bool sub_0748160(I32 screen, const Unk_Vec4* pos, float radius);
extern bool g_15eec68;
extern void* g_14bbd18[];
namespace {
using Vec = Unk_Vec4;
inline __m128 flat(__m128 v) { return _mm_blend_ps(v,_mm_setzero_ps(),2); }
inline __m128 rise(float y) { return _mm_setr_ps(0,y,0,y); }
inline __m128 toward(__m128 v) { return unit(v,_mm_setr_ps(0,0,1,0)); }
inline __m128 horizontalSide(__m128 v) { return _mm_setr_ps(-v[2],0,v[0],0); }
inline float probe(__m128 a, __m128 b, float radius, U32 layers=0x10001a, Unk_ProbeResult* result=nullptr)
{
    sub_0923d00("",0,"");
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = layers;
    Vec start(a), dir(_mm_sub_ps(b,a));
    return _SimpleProbe(&start,&dir,result,&filter,radius,false,0,0.f);
}
inline void batch(Unk_SimpleProbe* probes, int count, U32 mask)
{
    sub_0923d00("",0,"");
    Unk_ProbeFilter28 filter = {};
    filter.m_layers = mask;
    _SimpleProbeBatched(probes,&filter,count,0,0);
}
inline Process* owner(const Unk_ProbeResult& hit)
{
    return Unk_ProcessFromHandle(static_cast<Unk_ProcessHandleRec*>(hit.m_hRec),hit.m_hPid);
}
inline __m128 vertex(const Unk_CoverRef* ref, int i)
{
    auto* body = ref->m_handle.ToBody();
    auto v = xyz(i ? ref->m_pCover->m_vert1 : ref->m_pCover->m_vert0);
    if (!body) return v;
    auto transform = sub_06e2ec0(ref->m_handle.ToBody());
    return _mm_add_ps(transform.m_pos.m,UnkQ_Rotate(transform.m_rot.m,v));
}
inline Unk_Float3 point3(__m128 v) { return {v[0],v[1],v[2]}; }
inline __m128 crossing(const Unk_CoverRef* ref, __m128 pos, __m128 dir)
{
    float t = sub_0924b40(point3(pos),point3(horizontalSide(dir)),point3(vertex(ref,0)),
                         point3(vertex(ref,1)),nullptr,nullptr);
    auto a = vertex(ref,0);
    auto b = vertex(ref,1);
    return _mm_add_ps(a,mul(_mm_sub_ps(b,vertex(ref,0)),t<0 ? 0 : t>1 ? 1 : t));
}
inline __m128 rgb(float r,float g,float b) { return _mm_setr_ps(r,g,b,1); }
}

// @func 0x0004ea040
void sub_04ea040(PlayerCover::Rater* self)
{
    self->table = g_14bbd18+2;
    at<U64>(self,0x10) = 0;
    at<U32>(self,0x18) = 0;
    self->flag = false;
}

// @func 0x0004ea070
bool sub_04ea070(PlayerCover::Rater* self, const Unk_Vec4& a, const Unk_Vec4& b)
{
    // Q14: swapped-pair dot form (vaddps operand order).
    return !(_mm_cvtss_f32(UnkV_Dot3P(a.m,b.m))<-4.37113883e-8f);
}

// @func 0x0004ea0a0
bool sub_04ea0a0(PlayerCover::Rater* self, I32 index, const Unk_Vec4& pos, const Unk_Vec4& dir)
{
    auto side = mul(unit(dir.m),.15f);
    Unk_SimpleProbe tests[2] = {};
    for (int i=0; i<2; ++i) {
        auto& t = tests[i];
        t.m_start.m = _mm_add_ps(pos.m,i ? neg(side) : side);
        t.m_dir.m = _mm_sub_ps(_mm_add_ps(pos.m,i ? side : neg(side)),t.m_start.m);
        t.m_radius = .2f;
        t.m_result.m_t = -1.f;
    }
    batch(tests,2,0xc0);
    GetPlayer(index)->m_boundFrame.GetLocatorWs();
    for (auto& t : tests)
        if (t.m_fraction>=0.f && owner(t.m_result)) return false;
    return true;
}

// @func 0x0004ea300
bool sub_04ea300(PlayerCover::Rater* self, I32 index, const Unk_Vec4& pos, const Unk_Vec4& dir, bool check)
{
    auto start = _mm_add_ps(_mm_add_ps(pos.m,mul(dir.m,.5f)),rise(.25f));
    auto end = _mm_add_ps(start,rise(1.f));
    if (check && probe(start,end,.3f)>=0) return false;
    Unk_ProbeResult hit = {};
    hit.m_t = -1.f;
    if (probe(start,end,.25f,0xc0,&hit)>=0)
        if (auto* p = owner(hit)) static_cast<NdGameObject*>(p)->m_boundFrame.GetLocatorWs();
    return true;
}

// @func 0x0004ea520
float sub_04ea520(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, const Unk_Vec4& facing, BoundFrame* frame, U16 flags, float scale, float range)
{
    if (!(at<U16>(ref->m_pCover,0x24)&flags)) return FLT_MAX;
    auto dist = length(flat(_mm_sub_ps(ref->m_point.m,q->origin.m)));
    if (!(dist<=scale*range)) return FLT_MAX;
    float score;
    if (q->mode==3) {
        Vec dir(forward(frame->GetLocatorWs().m_rot.m));
        Vec pos(frame->GetLocatorWs().m_pos);
        score = sub_04ea7d0(self,index,ref,q,dir,pos,scale);
    } else if (scale>=dist) score = sub_04eb4c0(self,index,ref,q,facing,scale);
    else score = sub_04ec9b0(self,index,ref,q,scale);
    if (g_15eec68) {
        char label[32] = {char(q->mode==3 ? 'S' : dist>scale ? 'D' : 'C')};
        if (score<FLT_MAX) {
            char prefix[2] = {label[0],0};
            sprintf(label,"%s: %f",prefix,score);
        }
        sub_04edc40(self,ref,label,.1f*scale);
    }
    return score;
}

// @func 0x0004ea7d0
float sub_04ea7d0(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, const Unk_Vec4& facing, const Unk_Vec4& pos, float scale)
{
    Vec point = ref->m_point;
    if (!sub_04edce0(self,index,ref,q,point,scale)) return FLT_MAX;
    auto delta = flat(_mm_sub_ps(point.m,q->origin.m));
    auto dir = toward(delta);
    float dist = length(delta);
    if (dot(dir,toward(q->direction.m))<.5f) return FLT_MAX;
    auto reject = [&](Vec a, Vec b) {
        if (g_15eec68) sub_04edf10(self,ref,a,b,.1f*scale);
        return FLT_MAX;
    };
    if (dist<1.5f) return reject(rgb(1,0,0),rgb(1,0,0));
    if (fabsf(dot(delta,facing.m))>scale) return FLT_MAX;
    if (dot(sub_00e2590(ref).m,facing.m)>-.6f) return reject(rgb(1,0,0),rgb(1,0,1));
    if (dot(dir,sub_00e2590(ref).m)<-.7f) return reject(rgb(1,0,0),rgb(1,1,0));
    if (fabsf(dot(dir,unit(horizontalSide(facing.m))))<.6f) return reject(rgb(1,0,0),rgb(0,1,1));
    float diff = fabsf(q->origin.m[1]-point.m[1]);
    if (diff>.75f*scale) return reject(rgb(1,0,0),rgb(1,.5f,0));
    auto start = _mm_add_ps(_mm_sub_ps(pos.m,mul(facing.m,.4f*scale)),rise(scale));
    auto end = _mm_add_ps(_mm_add_ps(point.m,mul(sub_00e2590(ref).m,.4f*scale)),rise(scale));
    if (probe(start,end,.2f*scale,Unk_NetIsNetGame() ? 0x1000da : 0x10001a)>=0)
        return reject(rgb(1,0,0),rgb(0,0,1));
    if (probe(end,_mm_add_ps(end,rise(-2.f*scale)),.1f*scale)<0) return FLT_MAX;
    auto step = mul(unit(delta),dist*.25f*scale);
    auto sample = _mm_add_ps(pos.m,rise(.75f*scale));
    for (int i=0; i<3; ++i) {
        sample = _mm_add_ps(sample,step);
        if (probe(sample,_mm_sub_ps(sample,mul(sub_00e2590(ref).m,.5f*scale)),.1f*scale)<0) {
            auto mid = _mm_add_ps(_mm_add_ps(pos.m,mul(step,2.f)),rise(.75f*scale));
            if (probe(mid,_mm_add_ps(mid,rise(-scale)),.1f*scale)<0) return FLT_MAX;
            if (g_15eec68) sub_04edf10(self,ref,rgb(0,1,0),rgb(0,1,0),.1f*scale);
            return diff>.3f*scale ? dist+100.f : dist;
        }
    }
    return reject(rgb(1,0,0),rgb(0,0,0));
}

// @func 0x0004eb4c0
float sub_04eb4c0(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, const Unk_Vec4& facing, float scale)
{
    constexpr bool close = true;
    auto origin = q->origin.m;
    auto diff = _mm_sub_ps(ref->m_point.m,origin);
    if (close && q->target==0 && !q->mode && dot(q->field_1840.m,sub_00e2590(ref).m)>0) return FLT_MAX;
    auto desired = q->target!=0 ? toward(q->direction.m) : unit(diff,q->forward.m);
    auto delta = flat(diff);
    float dist = length(delta);
    if (!close && q->target==0 && dist>scale*2) return FLT_MAX;
    auto dir = _mm_mul_ps(delta,UnkV_RsqrtNR(UnkV_Dot3(delta,delta)));
    if (dot(dir,sub_00e2590(ref).m)>0) {
        if (g_15eec68) sub_04edf10(self,ref,rgb(1,0,0),rgb(1,.5f,0),scale*.1f);
        return FLT_MAX;
    }
    Vec point(crossing(ref,origin,desired));
    auto offset = _mm_sub_ps(point.m,origin);
    auto approach = toward(flat(offset));
    float alignment = dot(approach,desired);
    if (q->target>0 && alignment<(close ? .94f : .96f)) return FLT_MAX;
    if (!close && q->target>0 && length(offset)>q->limit) return FLT_MAX;
    Vec normal = sub_00e2590(ref);
    if (!sub_049c9d0(index,point,normal) || !sub_04edce0(self,index,ref,q,point,scale)) return FLT_MAX;
    auto target = point.m;
    if (close) {
        auto low = target;
        low[1] -= offset[1]<scale ? offset[1] : scale;
        if (q->target>0 && length(_mm_sub_ps(low,origin))>q->limit) return FLT_MAX;
        target[1] += 1.f;
    }
    auto left = _mm_sub_ps(vertex(ref,0),target);
    auto right = _mm_sub_ps(vertex(ref,1),target);
    float radius = scale*.3f;
    float step = length(left);
    if (step>radius) step=radius;
    __m128 endpoints[] = {target,_mm_add_ps(target,mul(unit(left),step)),_mm_add_ps(target,mul(unit(right),step))};
    Unk_SimpleProbe tests[3] = {};
    auto start = _mm_add_ps(origin,rise(close ? scale : 1.f));
    for (int i=0; i<3; ++i) {
        auto end = _mm_add_ps(endpoints[i],mul(sub_00e2590(ref).m,.5f*scale));
        endpoints[i] = _mm_add_ps(end,rise(scale*(close ? -.3f : .6f)));
        tests[i].m_start.m = start;
        tests[i].m_dir.m = _mm_sub_ps(endpoints[i],start);
        tests[i].m_result.m_t = -1.f;
        tests[i].m_radius = radius;
    }
    batch(tests,3,Unk_NetIsNetGame() ? 0x1000da : 0x10001a);
    if (tests[0].m_fraction>=0 && tests[1].m_fraction>=0 && tests[2].m_fraction>=0) {
        if (g_15eec68) sub_04edf10(self,ref,rgb(1,0,0),rgb(0,0,1),.1f*scale);
        return FLT_MAX;
    }
    if (probe(endpoints[0],_mm_add_ps(endpoints[0],rise(-2.f*scale)),.1f*scale)<0) return FLT_MAX;

    if (length(facing.m)>.3f*scale && dot(neg(sub_00e2590(ref).m),facing.m)<0) {
        if (g_15eec68) sub_04edf10(self,ref,rgb(1,0,0),rgb(1,0,1),scale*.1f);
        return FLT_MAX;
    }
    float cost = q->skipCost ? 0.f : sub_0510d10(q->origin,*ref);
    if (length(facing.m)>.3f*scale && dot(neg(sub_00e2590(ref).m),facing.m)<.7f) cost += 10000.f;
    if (g_15eec68) sub_04edf10(self,ref,rgb(0,1,0),rgb(0,1,0),scale*.1f);
    return q->target==0 ? dist+cost-1.f : -alignment+cost;
}

// @func 0x0004ec9b0
float sub_04ec9b0(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, float scale)
{
    constexpr bool close = false;
    auto origin = q->origin.m;
    auto diff = _mm_sub_ps(ref->m_point.m,origin);
    if (close && q->target==0 && !q->mode && dot(q->field_1840.m,sub_00e2590(ref).m)>0) return FLT_MAX;
    auto desired = q->target!=0 ? toward(q->direction.m) : unit(diff,q->forward.m);
    auto delta = flat(diff);
    float dist = length(delta);
    if (!close && q->target==0 && dist>scale*2) return FLT_MAX;
    auto dir = _mm_mul_ps(delta,UnkV_RsqrtNR(UnkV_Dot3(delta,delta)));
    if (dot(dir,sub_00e2590(ref).m)>0) {
        if (g_15eec68) sub_04edf10(self,ref,rgb(1,0,0),rgb(1,.5f,0),scale*.1f);
        return FLT_MAX;
    }
    Vec point(crossing(ref,origin,desired));
    auto offset = _mm_sub_ps(point.m,origin);
    auto approach = toward(flat(offset));
    float alignment = dot(approach,desired);
    if (q->target>0 && alignment<(close ? .94f : .96f)) return FLT_MAX;
    if (!close && q->target>0 && length(offset)>q->limit) return FLT_MAX;
    Vec normal = sub_00e2590(ref);
    if (!sub_049c9d0(index,point,normal) || !sub_04edce0(self,index,ref,q,point,scale)) return FLT_MAX;
    auto target = point.m;
    if (close) {
        auto low = target;
        low[1] -= offset[1]<scale ? offset[1] : scale;
        if (q->target>0 && length(_mm_sub_ps(low,origin))>q->limit) return FLT_MAX;
        target[1] += 1.f;
    }
    auto left = _mm_sub_ps(vertex(ref,0),target);
    auto right = _mm_sub_ps(vertex(ref,1),target);
    float radius = scale*.3f;
    float step = length(left);
    if (step>radius) step=radius;
    __m128 endpoints[] = {target,_mm_add_ps(target,mul(unit(left),step)),_mm_add_ps(target,mul(unit(right),step))};
    Unk_SimpleProbe tests[3] = {};
    auto start = _mm_add_ps(origin,rise(close ? scale : 1.f));
    for (int i=0; i<3; ++i) {
        auto end = _mm_add_ps(endpoints[i],mul(sub_00e2590(ref).m,.5f*scale));
        endpoints[i] = _mm_add_ps(end,rise(scale*(close ? -.3f : .6f)));
        tests[i].m_start.m = start;
        tests[i].m_dir.m = _mm_sub_ps(endpoints[i],start);
        tests[i].m_result.m_t = -1.f;
        tests[i].m_radius = radius;
    }
    batch(tests,3,Unk_NetIsNetGame() ? 0x1000da : 0x10001a);
    if (tests[0].m_fraction>=0 && tests[1].m_fraction>=0 && tests[2].m_fraction>=0) {
        if (g_15eec68) sub_04edf10(self,ref,rgb(1,0,0),rgb(0,0,1),.1f*scale);
        return FLT_MAX;
    }
    if (probe(endpoints[0],_mm_add_ps(endpoints[0],rise(-2.f*scale)),.1f*scale)<0) return FLT_MAX;

    float cost = q->skipCost ? 0.f : sub_0510d10(q->origin,*ref);
    if (g_15eec68) sub_04edf10(self,ref,rgb(1,1,0),rgb(.5f,.5f,.5f),scale*.1f);
    if (!sub_0748160(index,&point,0)) cost += 10.f;
    return q->target==0 ? dist+cost+1.f-dot(q->forward.m,approach) : -alignment+cost+1.f;
}

// @func 0x0004edc40
void sub_04edc40(PlayerCover::Rater* self, const Unk_CoverRef* ref, const char* text, float size)
{
    for (int i=0; i<4; ++i)
        if (ref->m_handle.ToBody()) sub_06e2ec0(ref->m_handle.ToBody());
}

// @func 0x0004edce0
bool sub_04edce0(PlayerCover::Rater* self, I32 index, const Unk_CoverRef* ref, const PlayerCover::Query* q, const Unk_Vec4& point, float scale)
{
    auto start = _mm_add_ps(point.m,rise(-.5f*scale));
    Vec mid(_mm_add_ps(start,mul(sub_00e2590(ref).m,.35f*scale)));
    auto n = sub_00e2590(ref).m;
    Vec side(_mm_setr_ps(n[2],n[1],-n[0],n[1]));
    if (sub_04ea0a0(self,index,mid,side)) {
        if (!q->checkDirection) return true;
        auto delta = flat(_mm_sub_ps(point.m,q->origin.m));
        auto dir = _mm_mul_ps(delta,UnkV_RsqrtNR(UnkV_Dot3(delta,delta)));
        if (!(dot(dir,q->forward.m)<-4.37113883e-8f)) return true;
        if (g_15eec68) sub_04edf10(self,ref,rgb(0,1,0),rgb(0,0,0),scale*.1f);
    } else if (g_15eec68) sub_04edf10(self,ref,rgb(0,0,1),rgb(0,0,1),scale*.1f);
    return false;
}

// @func 0x0004edf10
void sub_04edf10(PlayerCover::Rater* self, const Unk_CoverRef* ref, const Unk_Vec4& a, const Unk_Vec4& b, float size)
{
    for (int i=0; i<4; ++i)
        if (ref->m_handle.ToBody()) sub_06e2ec0(ref->m_handle.ToBody());
}

// @func 0x0004edfb0
bool sub_04edfb0(PlayerCover::Rater* self)
{
    return true;
}

// @func 0x0004edfc0
float sub_04edfc0(PlayerCover::Rater* self, I32 index, const PlayerCover::Query* q, const Unk_Vec4& facing, BoundFrame* frame, U16 flags, float scale, float range)
{
    float best = FLT_MAX;
    using Rate = decltype(&sub_04ea520);
    for (int i=0; i<q->count; ++i) {
        auto& ref = q->records[i];
        auto prev = q->previous;
        if (prev.sub_050f110() && prev.sub_050f0d0(Unk_CoverEdge(ref))) continue;
        if (!sub_04ee1f0(&ref)) continue;
        Vec copy = facing;
        float score = at<Rate>(self->table,8)(self,index,&ref,q,copy,frame,flags,scale,range);
        if (score<best) {
            best = score;
            self->winner = ref;
        }
    }
    return best;
}

// @func 0x0004ee1f0
bool sub_04ee1f0(const Unk_CoverRef* ref)
{
    const auto& h = ref->m_handle;
    if (!h.ToBody() || !sub_08e97a0(reinterpret_cast<const Unk_RigidBodyData*>(h.ToBody()))) return false;
    if (sub_0a6c2d0(h.ToBody()) && (at<U8>(sub_0a6c2d0(h.ToBody()),0x2f0)&2)) return false;
    if (!ref->m_pCover) return false;
    auto normal = xyz(ref->m_pCover->m_dir18);
    if (h.ToBody()) normal = UnkQ_Rotate(sub_06e2ec0(h.ToBody()).m_rot.m,normal);
    return normal[1]>=.7f && !(ref->m_pCover->field_24&0x80);
}
