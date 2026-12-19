// TU 550, edge clearance tests. [V] Callers 0x589480 and 0x5a7530.
// No original source path. Reconstruction by player10. [I] Probe names and roles.
#include "unk/process.h"
#include "unk/game-player.h"
#include "unk/game-object.h"
#include "unk/game-ai.h"
#include "unk/ndphys.h"
#include "unk/feature.h"
#include "unk/ai-controller.h"

Unk_Vec4 sub_09379b0(Unk_CastJob*, I32, I32);
bool sub_086b8a0(const Unk_NavCharacter*);
Unk_FeatureEdgeRef sub_0449f40(Unk_FeatureEdgeRef*, Locator*, bool, bool, bool);

namespace {
using Vec = Unk_Vec4;
using Probe = Unk_SimpleProbe;
using Edge = Unk_FeatureEdgeRef;
}

struct Unk_Clearance550 {
    Unk_CastJob spheres;
    U8 padSphere[0xd0 - sizeof(Unk_CastJob)];
    Unk_CastJob rays;
    U8 padRay[0xd0 - sizeof(Unk_CastJob)];
    Probe probes[6];
    Vec offsets[3];
    BoundFrame ref;
};
namespace {
using Clearance = Unk_Clearance550;
static_assert(offsetof(Clearance, probes) == 0x1a0 && offsetof(Clearance, ref) == 0x590, "probe layout");

__m128 horizontal(__m128 v)
{
    v = _mm_blend_ps(v, _mm_setzero_ps(), 2);
    return UnkV_NormalizeOr(v, UnkV_Dot3(v,v), _mm_set_ss(1));
}

Vec up() { return Vec(_mm_setr_ps(0,1,0,0)); }

void writeProbe(Probe& p, __m128 from, __m128 to, float radius)
{
    p.m_start.m = from;
    p.m_dir.m = to - from;
    p.m_radius = radius;
}

void enqueue(Unk_CastJob* job, int* index, const Probe& p, const Unk_FeatureFilter& filter)
{
    Vec end(p.m_start.m + p.m_dir.m);
    sub_0937240(job, *index, &p.m_start, &end);
    sub_09372b0(job, *index, p.m_radius);
    sub_09375a0(job, *index, &filter);
    ++*index;
}

Process* checkNpc(const Unk_ProbeResult& hit)
{
    auto p = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_hRec, hit.m_hPid);
    if (!p) return nullptr;
    auto bit = *(U32*)((U8*)g_156feb0+0x14);
    auto type = *(U8**)((U8*)p+0x38);
    return (*(U64*)(type + 0x20 + (bit>>6)*8) >> (bit&63)) & 1 ? p : nullptr;
}

bool surface(U64 mask, float fraction, float normalY)
{
    return (mask & 0x1000) || (!(mask & 0x400000) && fraction > .1f && normalY > .5f);
}
}

// @func 0x00561810
void sub_0561810(Probe* probes, const Vec* pos, const Vec* normal, float scale, float depth, float height)
{
    auto wall = horizontal(normal->m);
    auto offset = _mm_setr_ps(0,height,0,height) * _mm_set1_ps(scale);
    auto top = pos->m + wall * _mm_set1_ps(scale*.3f) + offset;
    auto inner = top - wall * _mm_set1_ps(scale*depth);
    writeProbe(probes[0], top, inner, scale*.3f);
    probes[0].m_dir.m *= _mm_set1_ps(.875f);
    writeProbe(probes[1], inner, inner-offset, scale*.2f);
    auto far = inner - wall * _mm_set1_ps(scale*1.5f);
    writeProbe(probes[2], far, far-offset*_mm_set1_ps(4), scale*.2f);
}

// @func 0x005614f0
void sub_05614f0(Unk_CastJob* job, int* index, const Vec* pos, const Vec* normal,
                 Process* ignore, float scale, float depth, float height)
{
    Probe probes[3] = {};
    sub_0561810(probes, pos, normal, scale, depth, height);
    Unk_FeatureFilter filter;
    sub_06ecf90(&filter, ignore);
    for (auto& probe : probes) enqueue(job, index, probe, filter);
}

// @func 0x00561960
bool sub_0561960(Unk_CastJob* job, int index, bool* flag)
{
    if (flag) *flag = false;
    if (sub_0937810(job, index, 0) || !sub_0937810(job, index+1, 0)) return false;
    ++index;
    float fraction = sub_0937970(job, index, 0).m[0];
    auto mask = sub_0937ba0(job, index, 0);
    auto normal = sub_0937ab0(job, index, 0);
    sub_0937a60(job, index, 0);
    sub_0937710(job, index);
    float distance = sub_09379b0(job, index, 0).m[0];
    bool good = fraction >= 0 && surface(mask, fraction, normal.m[1]);
    if (sub_0937810(job, index+1, 0) && flag && sub_09379b0(job, index+1, 0).m[0] > distance+.5f)
        *flag = true;
    return good;
}

// @func 0x00561af0
bool sub_0561af0(const Probe* p)
{
    if (p->m_fraction >= 0 && (p->m_result.m_surface & 0x1000))
        return true;
    if (!(p->m_result.m_surface & 0x400000) && p->m_fraction > .1f && p->m_result.m_normal.m[1] > .5f)
        return true;
    return false;
}

// @func 0x00561b40
bool sub_0561b40(Unk_CastJob* job, int i)
{
    if (!sub_09367e0(job, i)) return false;
    if (sub_0936870(job, i, 0).m[0] >= 0 && (sub_0936970(job, i, 0) & 0x1000)) return true;
    return !(sub_0936970(job, i, 0) & 0x400000) && sub_0936870(job, i, 0).m[0] > .1f &&
           sub_0936ab0(job, i, 0).m[1] > .5f;
}

// @func 0x00561c10
bool sub_0561c10(Clearance* state)
{
    return sub_0937210(&state->spheres);
}

// @func 0x00561c20
void sub_0561c20(Clearance* state, const Vec* pos, const Edge* edge, const Vec* width, bool narrow, float scale)
{
    auto normal = edge->GetWallNormal(up());
    auto job = &state->spheres;
    auto rays = &state->rays;
    if (sub_0937210(job)) sub_0937230(job);
    if (sub_0935fa0(rays)) sub_0935fc0(rays);
    auto wall = horizontal(normal.m);
    auto start = pos->m + wall*_mm_set1_ps(.3f*scale) + _mm_setr_ps(0,.6f,0,.6f)*_mm_set1_ps(scale);
    auto end = start - wall*_mm_set1_ps((narrow ? .68f : .75f)*scale);
    auto probes = state->probes;
    writeProbe(probes[0], start, end, .3f*scale);
    probes[0].m_dir.m *= _mm_set1_ps(.875f);
    writeProbe(probes[1], end, end+_mm_setr_ps(0,-.75f,0,-.75f)*_mm_set1_ps(scale), .2f*scale);
    auto axis = edge->sub_06eb310().m;
    auto shift = UnkV_NormalizeOr(axis, UnkV_Dot3(axis,axis), _mm_setzero_ps()) * width->m;
    for (int i = 0; i < 2; ++i) {
        probes[i+2] = probes[i];
        probes[i+4] = probes[i];
        probes[i+2].m_start.m += shift;
        probes[i+4].m_start.m -= shift;
    }
    U32 mode = *(U32*)(g_15f5110+0x110);
    auto q = mode == 1 ? edge->sub_06ebae0() : mode == 2 ? edge->GetGrabQuaternionSpiderMode() : edge->sub_06ec2c0();
    auto inverse = UnkQ_Conj(q.m);
    state->offsets[0].m = _mm_setzero_ps();
    state->offsets[1].m = UnkQ_Rotate(inverse, (shift+pos->m)-pos->m);
    state->offsets[2].m = UnkQ_Rotate(inverse, (pos->m-shift)-pos->m);
    state->ref.SetLocatorWs(Locator(pos->m, q.m));
    auto body = edge->m_handle.ToBody();
    state->ref.sub_0a7c150(Unk_Binding(body && sub_0a6c2d0(body) ? body : nullptr));
    sub_0923e20(job, probes, 6, 1, sub_0923d20(probes,6), 7);
    sub_0923d00("", 0, "");
    Unk_FeatureFilter filter;
    sub_06ecf90(&filter, nullptr);
    sub_0924100(job, probes, &filter, 6);
    sub_0935c70(rays, 3, 1, 0, 0, nullptr, 0);
    for (int i = 0; i < 3; ++i) {
        auto& p = probes[2*i+1];
        Vec to(p.m_start.m+p.m_dir.m);
        sub_0935fd0(rays, i, &p.m_start, &to);
    }
    sub_06ecf90(&filter, nullptr);
    sub_09363c0(rays, (const Unk_ProbeFilter28*)&filter);
    sub_0935e50(rays, "", 0, "", 0);
}

static bool check550(const Edge& edge, Vec pos)
{
    auto copy = edge;
    Locator goal(pos.m, _mm_setr_ps(0,0,0,1));
    auto near = sub_0449f40(&copy, &goal, true, false, true);
    return near.sub_06ecd90(up(), _mm_set1_ps(.707f)) && (near.GetFlags() & 2);
}

// @func 0x00562310
bool sub_0562310(Clearance* state, Vec* out, const Edge* edge, Process** actor)
{
    if (sub_0937210(&state->spheres)) {
        sub_0923d00("", 0, "");
        Unk_FeatureFilter filter;
        sub_06ecf90(&filter, nullptr);
        sub_09241b0(&state->spheres, state->probes, &filter, 6);
        bool hasRays = sub_0935fa0(&state->rays);
        if (hasRays) ((ICollCastJob*)&state->rays)->sub_0927f80();
        for (int i = 0; i < 3; ++i) {
            auto pair = state->probes + i*2;
            if (pair[0].m_fraction >= 0 && !(pair[0].m_result.m_surface & 0x1000)) {
                auto p = checkNpc(pair[0].m_result);
                auto nav = (Unk_NavCharacter*)p;
                if (!p || (sub_086b7d0(nav) && !sub_086b8a0(nav))) continue;
                if (actor) *actor = p;
            }
            if (!sub_0561af0(pair+1) && !(hasRays && sub_0561b40(&state->rays, i))) continue;
            auto ref = state->ref.GetLocatorWs();
            out->m = ref.m_pos.m + UnkQ_Rotate(ref.m_rot.m, state->offsets[i].m);
            if (check550(*edge, *out)) return true;
        }
    }
    *out = state->offsets[0];
    return false;
}

// @func 0x005627a0
bool sub_05627a0(const Vec* pos, const Vec* normal, Process** out, float scale)
{
    Probe probes[3] = {};
    sub_0561810(probes, pos, normal, scale, .6f, .6f);
    sub_0923d00("", 0, "");
    Unk_FeatureFilter filter;
    sub_06ecf90(&filter, nullptr);
    _SimpleProbeBatched(probes, &filter, 3, 0, 0);
    if (probes[0].m_fraction >= 0) {
        auto p = checkNpc(probes[0].m_result);
        if (!p) return false;
        if (out) *out = p;
    }
    return sub_0561af0(probes+1);
}

// @func 0x00562af0
bool sub_0562af0(const Vec* pos, const Edge* edge, const Vec* width, Vec* out, float scale)
{
    if (!edge->sub_06ecd90(up(), _mm_set1_ps(.707f))) return false;
    auto axis = edge->sub_06eb310().m;
    axis = UnkV_NormalizeOr(axis, UnkV_Dot3(axis, axis), _mm_setzero_ps());
    auto base = pos->m + edge->GetTopNormal().m*_mm_set1_ps(.3f) - edge->GetWallNormal(up()).m*_mm_set1_ps(.3f);
    for (int i = 0; i < 2; ++i) {
        auto dir = i ? _mm_setzero_ps()-axis : axis;
        Vec from(base + dir*width->m);
        Vec ray(base-from.m);
        sub_0923d00("", 0, "");
        Unk_ProbeFilter28 filter = {};
        filter.m_layers = 0xffbb7e;
        float hit = _SimpleProbe(&from, &ray, nullptr, &filter, .25f, false, 0, 0);
        if (!(hit > 0)) continue;
        Vec candidate(pos->m + dir*(_mm_set1_ps(1-hit)*width->m + _mm_set1_ps(.2f)));
        if (!check550(*edge, candidate)) continue;
        Vec floor(_mm_permute_ps(candidate.m, 0x64));
        auto normal = edge->GetWallNormal(up());
        if (!sub_05627a0(&floor, &normal, nullptr, scale)) continue;
        *out = candidate;
        return true;
    }
    return false;
}

// @func 0x00563040
void sub_0563040(Unk_CastJob* job, int* index, const Vec* pos, const Vec* normal, float scale)
{
    Probe probe = {};
    auto start = pos->m - horizontal(normal->m)*_mm_set1_ps(.3f*scale) + _mm_setr_ps(0,.6f,0,.6f)*_mm_set1_ps(scale);
    writeProbe(probe, start, start + _mm_setr_ps(0,1.5f,0,1.5f), .3f*scale);
    Unk_FeatureFilter filter;
    sub_06ecf90(&filter, nullptr);
    enqueue(job, index, probe, filter);
}

// @func 0x005631c0
int sub_05631c0(Unk_CastJob* job, int index)
{
    if (!sub_0937810(job, index, 0)) return 0;
    sub_0937970(job, index, 0);
    sub_0937ba0(job, index, 0);
    sub_0937ab0(job, index, 0);
    auto hit = sub_0937a60(job, index, 0);
    auto delta = sub_0937c30(job, index, 0);
    auto start = sub_09376d0(job, index);
    float height = delta.m[1] + hit.m[1] - start.m[1] + sub_0937710(job,index)[0];
    return height < .6f ? 2 : height < 1.6f ? 1 : 0;
}
