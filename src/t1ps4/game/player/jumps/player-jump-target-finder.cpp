// t1ps4/src/game/player/jumps/player-jump-target-finder.cpp
// TU 566, 0x580440..0x58567b. Reconstruction by player10.
// [N] jump target and probe assertions. [I] candidate fields and query roles.
#include "unk/player-edge-filter.h"
#include "unk/player-ladder-jumps.h"
#include "unk/game-object.h"
#include "unk/game-player.h"
#include "unk/spline.h"
#include "unk/ndphys.h"
#include "unk/startup.h"
#include "unk/assert.h"
#include <float.h>
#include <stdio.h>
#include "unk/msg.h"
#include "unk/level.h"
#include <math.h>

#define PROBE_FILE ".\\game/player/jumps/player-jump-probes.h"
using Vec = Unk_Vec4;
using Job = Unk_CastJob;
using Edge = Unk_FeatureEdgeRef;
using Filter = Unk_ProbeFilter28;
Character* GetPlayer(int);
void* operator new[](size_t);
void sub_06e5780(Edge*, Job*, int*, Vec*, int, const Vec*, Filter, float) __asm__("_Z11sub_06e5780P18Unk_FeatureEdgeRefP11Unk_CastJobPiP8Unk_Vec4iPKS4_17Unk_FeatureFilterf");
extern float g_15202f4; // [V] FLT_MAX, invalid rating
struct Unk_EdgeCandidate566
{
    BoundFrame frame;
    Edge edge;
    alignas(16) float values[4];
    float primary, secondary;
    int key;
    float field_9c;
    bool flag;

    Unk_EdgeCandidate566() : edge(nullptr, nullptr) {}
    float rating() const { return _mm_cvtss_f32(_mm_min_ss(_mm_set_ss(primary), _mm_set_ss(secondary))); }
    void assign(const Unk_EdgeCandidate566& o)
    {
        frame = o.frame;
        edge.sub_06eba20(o.edge.m_handle.ToBody(), o.edge.m_pSrcEdge);
        __builtin_memcpy(values, o.values, 16);
        flag = o.flag;
        __builtin_memcpy(&primary, &o.primary, 16);
    }
};
using Candidate = Unk_EdgeCandidate566;
static_assert(sizeof(Candidate) == 0xb0 && offsetof(Candidate, primary) == 0x90, "edge probes");
struct Unk_SplineCandidate566
{
    Vec pos;
    uint32_t index, pad;
    void* id;
    float rating;
    uint8_t pad_24[12];
};
using Spline = Unk_SplineCandidate566;
static_assert(sizeof(Spline) == 0x30, "spline probe stride");
template<class T> static inline T& at(const void* p, ptrdiff_t offset)
{
    return *(T*)((uint8_t*)p + offset);
}
template<class T> static inline T slot(void* p, int offset)
{
    return (T)at<const uintptr_t*>(p, 0)[offset / 8];
}
static inline __m128 flat(__m128 v) { return _mm_blend_ps(v, _mm_setzero_ps(), 2); }
static inline float dot(__m128 a, __m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a, b)); }
static inline float len(__m128 v) { return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v))); }
static inline float distanceXZ(__m128 v)
{
    __m128 sq = v * v;
    return UnkV_SafeSqrt(UnkV_Splat0(sq) + UnkV_Splat2(sq))[0];
}
static inline __m128 normal(__m128 v, __m128 fallback)
{
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), fallback);
}
static inline __m128 up() { return _mm_setr_ps(0, 1, 0, 0); }
static inline __m128 zAxis() { return _mm_setr_ps(0, 0, 1, 0); }
static inline __m128 vertical(float y) { return _mm_setr_ps(0, y, 0, y); }
static inline __m128 forward(__m128 q)
{
    float yz = q[1]*q[2] - q[3]*q[0];
    __m128 v = _mm_setr_ps(q[0]*q[2] + q[3]*q[1], yz, 0.0f - (q[0]*q[0] + q[1]*q[1]), yz);
    return v + v + zAxis();
}
static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline Job* jobAt(void* p, int offset) { return (Job*)((uint8_t*)p + offset); }

// @func 0x00581730
int sub_0581730(const Candidate* a, const Candidate* b)
{
    float x = a->primary < a->secondary ? a->primary : a->secondary;
    float y = b->primary < b->secondary ? b->primary : b->secondary;
    if (x > y) return 1;
    if (x == y) {
        if (a->key > b->key) return -1;
        return a->key != b->key;
    }
    return -1;
}

// @func 0x00581780
void sub_0581780() {}

// @func 0x00581790
bool sub_0581790(void*, const void* input, const Vec* from, const void*, const Locator* loc, float scale)
{
    float y = loc->m_pos.m[1] < at<float>(input, 0x24) ? 0.5f : 1.0f;
    Vec start(from->m + vertical(y) * _mm_set1_ps(scale));
    __m128 end = loc->m_pos.m - _mm_set1_ps(scale) * (forward(loc->m_rot.m) * _mm_set1_ps(0.3f));
    sub_0923d00("", 0, "");
    Filter filter = {0x10001a};
    Vec delta(end - start.m);
    return !(_SimpleProbe(&start, &delta, nullptr, &filter, scale * 0.2f, false, 0, 0) >= 0);
}

// @func 0x00581c00
void sub_0581c00(void* p, Spline* item, Job* job, int* index, float scale)
{
    if (item->index == ~0u) return;
    auto* records = sub_0782cd0(&g_1643670);
    if (at<void*>(&records[item->index], 0x20) != item->id) return;
    auto* spline = &sub_0782cd0(&g_1643670)[item->index].m_spline;
    Vec start(at<__m128>(p, 0x30) + up());
    Vec a = sub_07855e0(spline, 0), b = sub_07855e0(spline, 1);
    __m128 dir = normal(_mm_blend_ps(a.m - b.m, _mm_setzero_ps(), 10), zAxis());
    Vec end(item->pos.m + _mm_set1_ps(scale) * (dir * _mm_set1_ps(0.5f)));
    sub_0937240(job, *index, &start, &end);
    sub_09372b0(job, *index, scale * 0.3f);
    Unk_ProcessHandle ignore = {};
    sub_09373f0(job, *index, 0x1000da, 0, &ignore);
    ++*index;
}

// @func 0x00581db0
void sub_0581db0(void* iface, Spline* item, Job* job, int* index, float scale)
{
    sub_0581c00((uint8_t*)iface - 8, item, job, index, scale);
}

// @func 0x00581dc0
float sub_0581dc0(void* p, void* target, Vec* direction, const Vec* origin, void*, Vec* out, float scale)
{
    int& player = at<int>(p, 0x484);
    if (sub_04a0870((Process*)GetPlayer(player)) && sub_04af130((Process*)GetPlayer(player)) == target)
        return FLT_MAX;
    direction->m = normal(flat(direction->m), zAxis());
    Vec end(at<BoundFrame>(target, 0xd0).GetLocatorWs().m_pos.m + vertical(2));
    Vec a(*origin), b(end);
    if (!slot<bool(*)(void*, Vec*, Vec*, float)>(p, 0x38)(p, &a, &b, scale)) return FLT_MAX;
    __m128 dir = normal(flat(end.m - origin->m), direction->m);
    if (cosf(1.04719758f) > dot(direction->m, dir)) return FLT_MAX;
    *out = end;
    return distanceXZ(dir);
}

// @func 0x00582400
bool sub_0582400(void*, const Vec* to, const Vec* from, void*, float*, float scale)
{
    __m128 v = to->m - from->m;
    float d = maxf(len(flat(v)) - scale * 0.75f, 0);
    float speed = scale * 5;
    float inv = _mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(speed)));
    float t = d * (inv + inv * (1 - speed * inv));
    return v[1] < scale * 2.75f * t + t * (scale * -5 * t);
}

// @func 0x005824f0
bool sub_05824f0(void*, const Vec* from, const Vec* to, float scale)
{
    Vec a(*from), b(*to);
    return sub_059ca70(a, b, scale);
}

// @func 0x00582520
float sub_0582520(void*, const Vec& height, float scale) { return sub_059cb30(height, scale); }

// @func 0x00582530
int sub_0582530(void* p) { return at<int>(p, 0x68); }

struct Unk_Arc566
{
    float a, b, c;
    Unk_Arc566(void* p, float scale)
    {
        float speed = at<float>(p, 0x4b0);
        float slope = at<float>(p, 0x4b4) / speed;
        a = float((scale * -10.0f * 0.5) / (speed * speed * scale * scale));
        b = slope - (a + a) * 1.2f * scale;
        c = scale * 0.9f + a * 1.2f * scale * 1.2f * scale - slope * 1.2f * scale;
    }
};

// @func 0x00582540
bool sub_0582540(void* p, const Vec* from, const Vec* to, float scale)
{
    __m128 v = to->m - from->m;
    if (at<float>(p, 0x4b4) * 0.93333334f - 4.3555555f - scale * 0.9f > v[1]) return false;
    Unk_Arc566 arc(p, scale);
    float d = len(flat(v));
    return arc.c + (arc.b * d + d * (arc.a * d)) >= v[1];
}

// @func 0x00582670
float sub_0582670(void* p, const Vec& height, float scale)
{
    Unk_Arc566 arc(p, scale);
    float disc = arc.b * arc.b + (arc.a * -4) * (arc.c - height.m[0]);
    float root = sqrtf(disc < 0 ? -1.0f : disc);
    return maxf((root - arc.b) / (arc.a + arc.a), (-arc.b - root) / (arc.a + arc.a));
}

// @func 0x00582740
bool sub_0582740(void* p, const Vec* to, const Vec* from, void*, float* excess, float scale)
{
    __m128 v = to->m - from->m;
    float t = len(flat(v)) / (scale * at<float>(p, 0x4b0));
    float y = t * (scale * -10 * 0.5f * t) + t * at<float>(p, 0x4b4) * scale;
    *excess = maxf(y - v[1], 0);
    return y > v[1];
}

// @func 0x00582800
int sub_0582800(void*) { return 5; }

// @func 0x00582810
void sub_0582810(void* p, Candidate* c, Job* job, int* index, float scale)
{
    Vec axis(up());
    __m128 face = normal(flat(_mm_setzero_ps() - c->edge.GetWallNormal(axis).m), _mm_set_ss(1));
    Vec pos = c->frame.GetLocatorWs().m_pos;
    Vec end(pos.m - face * _mm_set1_ps(0.3f));
    Vec start(up() + at<__m128>(p, 0x30));
    if (pos.m[1] < c->values[1]) {
        start.m += vertical(0.5f) * _mm_set1_ps(scale);
        end.m += vertical(0.5f) * _mm_set1_ps(scale);
    }
    Filter mask = {0x10001a};
    sub_0937240(job, *index, &start, &end);
    sub_09372b0(job, *index, scale * 0.2f);
    sub_09375a0(job, *index, &mask);
    ++*index;
    Vec n(_mm_setzero_ps() - face);
    sub_05614f0(job, index, &pos, &n, nullptr, scale, 0.8f, 0.6f);
    sub_06e5780(&c->edge, job, index, &pos, 0, nullptr, mask, scale);
}

Candidate* sub_0580fd0(Candidate*, void*, Edge*, Vec*, Vec*, float);

// @func 0x00582a60
bool sub_0582a60(void* p, Candidate* c, Job* job, int first, float scale)
{
    if (at<bool>(p, 0x488)) {
        alignas(16) uint8_t tmp[sizeof(Candidate)];
        c->assign(*sub_0580fd0((Candidate*)tmp, p, &c->edge, &at<Vec>(p, 0x4a0), &at<Vec>(p, 0x490), scale));
    }
    if (!sub_09377f0(job, first)) {
        bool clear = sub_0561960(job, first + 1, nullptr);
        bool blocked = c->primary >= g_15202f4 || !clear;
        if (c->primary < g_15202f4 && !blocked) {
            c->secondary = g_15202f4;
            return true;
        }
        float h = sub_06e5960(job, first + 4, scale);
        if (h >= scale + scale || (h >= scale * 0.7f && !blocked)) {
            c->primary = minf(g_15202f4, c->secondary);
            return true;
        }
    }
    c->primary = g_15202f4;
    c->secondary = g_15202f4;
    return false;
}

// @func 0x00583010
void sub_0583010(void* list, void*, uint32_t capacity)
{
    if (capacity) {
        Unk_AllocContext ctx = {12};
        PushAllocator(&ctx, "", 0, "");
        at<Candidate*>(list, 0) = new Candidate[capacity];
        PopAllocator();
    } else {
        at<Candidate*>(list, 0) = nullptr;
    }
    at<uint32_t>(list, 8) = 0;
    at<uint32_t>(list, 12) = capacity;
    at<uint32_t>(list, 0xe4) = sub_08e41f0();
}

// @func 0x005830e0
void sub_05830e0(void* list, const Candidate* c)
{
    uint32_t& n = at<uint32_t>(list, 8);
    if (n >= at<uint32_t>(list, 12)) return;
    RECON_ASSERT(__builtin_isfinite(c->rating()),
                 "IsFinite(const_cast<TProbeRating&>(climbEdgeInfo).GetRating())", PROBE_FILE, "AddEdge", 76);
    at<Candidate*>(list, 0)[n].assign(*c);
    ++n;
}

template<class T> static inline void kick(void* list, void* owner, float scale)
{
    Job* job = jobAt(list, 0x10);
    if (sub_0937210(job)) sub_0937230(job);
    uint32_t& count = at<uint32_t>(list, 8);
    if (!count) return;
    int per = slot<int(*)(void*, int)>(owner, 0x10)(owner, 0);
    sub_0936fc0(job, count * per, 1, 0x1000, 7, nullptr, 0);
    int index = 0;
    for (uint64_t i = 0; i < count; ++i) {
        int initial = index;
        slot<void(*)(void*, T*, Job*, int*, float)>(owner, 0)(owner, at<T*>(list, 0) + i, job, &index, scale);
        RECON_ASSERT(index - initial == per, "currentProbeIndex - initialIndex == probesPerEdge", PROBE_FILE, "Kick", 95);
    }
    at<int>(list, 0xe0) = index;
    sub_09370e0(job, "", 0, "", index);
}

// @func 0x005831f0
void sub_05831f0(void* list, void* p, float scale) { kick<Candidate>(list, p, scale); }

// @func 0x00583340
void sub_0583340(void* list, void* p, float scale) { kick<Spline>(list, p, scale); }

// @func 0x00583490
void sub_0583490(void* query, Vec* direction, Vec* origin)
{
    Job* job = jobAt(query, 0x20);
    if (sub_0937210(job)) sub_0937230(job);
    at<Vec>(query, 0) = *direction;
    at<Vec>(query, 16) = *origin;
    Vec start(up() + origin->m), far(start.m + direction->m * _mm_set1_ps(2.7f));
    Vec nearPos(start.m + direction->m * _mm_set1_ps(1.5f)), top(nearPos.m + up());
    sub_0936fc0(job, 4, 1, 0x1000, 0, nullptr, 0);
    Filter solid = {0x10001a}, water = {4};
    Vec down(_mm_setr_ps(0, -1, 0, 0));
    sub_0937270(job, 0, &start, direction, 3.7f);
    sub_09372b0(job, 0, 0.5f);
    sub_09375a0(job, 0, &solid);
    for (int i = 1; i <= 2; ++i) {
        sub_0937270(job, i, &far, &down, 10.0f);
        sub_09372b0(job, i, 0.5f);
        sub_09375a0(job, i, i == 1 ? &solid : &water);
    }
    sub_0937240(job, 3, &nearPos, &top);
    sub_09372b0(job, 3, 0.5f);
    sub_09375a0(job, 3, &solid);
    sub_09370e0(job, "", 0, "", 0);
}

// @func 0x00584000
bool sub_0584000(void* query, Character* player, float height)
{
    Job* job = jobAt(query, 0x20);
    if (!sub_0937210(job)) return false;
    sub_0927f80(job);
    if (sub_0937810(job, 0, 0) || sub_0937810(job, 3, 0)) return false;
    float ground = -FLT_MAX, drop = FLT_MAX;
    if (sub_0937810(job, 1, 0)) {
        if (sub_0937ba0(job, 1, 0) & 0x200000) return false;
        if (sub_0937ab0(job, 1, 0).m[1] < 0.9f) return false;
        if (sub_0937ba0(job, 1, 0) & 0x400000) return false;
        ground = sub_0937e10(job, 1, 0).m[1];
        drop = height - ground;
    }
    if (sub_0937810(job, 2, 0)) {
        float water = sub_0937e10(job, 2, 0).m[1];
        if (water - ground > 1.5f) return sub_059e4d0(player, height - water);
    }
    return drop > 1 && drop < at<float>(g_15f5110, 0x144);
}

// @func 0x005841d0
bool sub_05841d0(void* list, void* p, Candidate* bestOut, Candidate* prevOut, bool* hasPrev, float scale)
{
    if (hasPrev) *hasPrev = false;
    Job* job = jobAt(list, 0x10);
    if (!sub_0937210(job) || sub_08e41f0() > at<uint32_t>(list, 0xe4) + 1) return false;
    sub_0927f80(job);
    int per = slot<int(*)(void*, int)>(p, 0x10)(p, 0);
    Candidate *best = nullptr, *prev = nullptr;
    float score = 100000;
    for (uint32_t i = 0; i < at<uint32_t>(list, 8); ++i) {
        Candidate* c = at<Candidate*>(list, 0) + i;
        if (!slot<bool(*)(void*, Candidate*, Job*, int, float)>(p, 8)(p, c, job, i * per, scale)) continue;
        if (c->rating() < score) {
            prev = best;
            best = c;
            score = c->rating();
        }
    }
    if (prev) {
        if (prevOut) prevOut->assign(*prev);
        if (hasPrev) *hasPrev = true;
    }
    if (best && bestOut) bestOut->assign(*best);
    return best != nullptr;
}

// @func 0x00584950
void sub_0584950(void*) {}

// @func 0x00584960
bool sub_0584960(void*) { return true; }

// @func 0x00584970
int sub_0584970(void*) { return 1; }

// @func 0x00584980
bool sub_0584980(void*) { return true; }

// @func 0x00584990
int sub_0584990(void*) { return 1; }



#define FINDER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/jumps/player-jump-target-finder.cpp"
extern bool g_15f7845;
Vec sub_0495300(const Vec*, const Edge*, bool);
float sub_0788980(Unk_CatmullRom*, Vec*, int, int);
using Compare566 = int(*)(const Candidate*, const Candidate*);
void sub_05849a0(Candidate*, int, Compare566, Candidate*, uint32_t);
inline void* operator new(size_t, void* p) { return p; }

// [V] +0x20 in the 0x30-byte input record is copied into candidate +0x80.
// A re-evaluation passes &candidate.edge instead, with exactly the same layout.
// @func 0x00580fd0
Candidate* sub_0580fd0(Candidate* result, void* p, Edge* edge, Vec* direction, Vec* origin, float scale)
{
    new (result) Candidate;
    result->primary = result->secondary = g_15202f4;
    result->flag = false;
    if ((edge->GetFlags() & 0x40) || (edge->GetFlags() & 8)) return result;
    if (!at<bool>(g_156a488, 0x352d) && !(edge->GetFlags() & 2)) return result;
    if (Process* owner = edge->sub_06ecd70()) {
        if (slot<bool(*)(Process*)>(owner, 0x3e0)(owner) || slot<bool(*)(Process*)>(owner, 0x3e8)(owner))
            return result;
    }
    const Vec& ref = at<Vec>(edge, 0x20);
    if (dot(ref.m - origin->m, direction->m) < 0) return result;
    Vec axis(up());
    float facing = dot(edge->GetWallNormal(axis).m, direction->m);
    if (_mm_movemask_ps(_mm_cmplt_ps(at<__m128>(p, 0x20), _mm_set1_ps(facing))) == 15) return result;
    Vec a = edge->GetVert0(), b = edge->GetVert1(), pt;
    float angle = at<float>(p, 0x64);
    if (!sub_059bc50(*origin, *direction, a, b, &pt, axis, angle)) return result;
    auto reachable = [&](Vec target) {
        Vec from(*origin);
        return slot<bool(*)(void*, Vec*, Vec*, float)>(p, 0x38)(p, &from, &target, scale);
    };
    if (!reachable(pt)) {
        Vec dy(_mm_set1_ps(pt.m[1] - origin->m[1]));
        float radius = slot<float(*)(void*, Vec*, float)>(p, 0x40)(p, &dy, scale);
        if (radius < 0 || !sub_057f1f0(edge, origin, direction, &pt, radius, angle) || !reachable(pt))
            return result;
    }
    __m128 diff = flat(pt.m - origin->m);
    float alignment = dot(direction->m, normal(diff, direction->m));
    __m128 threshold = at<__m128>(p, 0x10);
    if (_mm_movemask_ps(_mm_cmplt_ps(_mm_set1_ps(alignment), threshold)) == 15) return result;
    float distance = len(diff);
    if (distance < 1) return result;
    Vec target = sub_0495300(&pt, edge, false);
    if (at<float>(GetPlayer(at<int>(p, 0x484)), 0x1070) - target.m[1] > scale * 8) return result;
    result->edge.sub_06eba20(edge->m_handle.ToBody(), edge->m_pSrcEdge);
    _mm_store_ps(result->values, ref.m);
    auto* body = edge->m_handle.ToBody();
    if (body && !sub_0a6c2d0(body)) body = nullptr;
    result->frame = BoundFrame(target, Unk_Binding(body));
    Vec plane(_mm_setr_ps(-direction->m[2], 0, direction->m[0], direction->m[0]));
    __m128 t = sub_0924c90(*origin, plane, a, b, nullptr, nullptr).m;
    if (origin->m[1] - target.m[1] > at<float>(g_15f5110, 0x144)) return result;
    if (_mm_movemask_ps(_mm_cmplt_ps(t, _mm_setzero_ps())) == 15 ||
        _mm_movemask_ps(_mm_cmpgt_ps(t, _mm_set1_ps(1))) == 15) {
        float factor = minf(maxf((alignment - threshold[0]) / (1 - threshold[0]), 0), 1);
        result->primary = distance + 1;
        result->secondary = distance * 100 + minf(maxf(1 - factor, 0), 1) * 200;
    } else {
        result->primary = distance;
        result->secondary = distance * 100;
    }
    Vec start(*origin), dir(*direction);
    float excess = 0; // [I] default for the slot that leaves the output untouched
    if (slot<bool(*)(void*, Vec*, Vec*, Vec*, float*, float)>(p, 0x30)(p, &target, &start, &dir, &excess, scale)) {
        result->primary *= 1 + minf(0, excess);
    } else {
        result->primary = g_15202f4;
    }
    result->secondary *= 1 + minf(0, excess);
    if (excess > scale * 2.5f) result->primary = result->secondary = g_15202f4;
    return result;
}

// @func 0x00580ca0
float sub_0580ca0(void* p, Edge* edge, Vec* direction, Vec* origin, void*, Vec* out, float scale)
{
    alignas(16) uint8_t tmp[sizeof(Candidate)];
    Candidate* c = sub_0580fd0((Candidate*)tmp, p, edge, direction, origin, scale);
    if (!(g_15202f4 > c->rating())) return g_15202f4;
    *out = c->frame.GetLocatorWs().m_pos;
    float rating = c->rating();
    if (g_15f7845 && g_15202f4 > rating) {
        char label[48];
        sprintf(label, "%f\n%f", c->primary, c->secondary);
        c->frame.GetLocatorWs();
    }
    return rating;
}

// @func 0x00580d80
int sub_0580d80(void* p, Vec* direction, Vec* origin, void* env, Candidate* out, float scale)
{
    auto& array = at<void*>(env, 0);
    RECON_ASSERT(at<void*>(array, 8), "envData.m_pEdges->array_pointer() != NULL", FINDER_FILE, "GetSortedEdgeRatings", 137);
    int count = 0;
    for (uint32_t i = 0; i < at<uint32_t>(array, 0); ++i) {
        Edge* edge = (Edge*)(at<uint8_t*>(array, 8) + i * 0x30);
        alignas(16) uint8_t tmp[sizeof(Candidate)];
        Candidate& c = out[count];
        c.assign(*sub_0580fd0((Candidate*)tmp, p, edge, direction, origin, scale));
        c.key = i;
        if (c.primary < g_15202f4 || c.secondary < g_15202f4) ++count;
    }
    RECON_ASSERT(at<void*>(array, 8), "envData.m_pEdges->array_pointer() != NULL", FINDER_FILE, "GetSortedEdgeRatings", 153);
    if (count > 1) {
        ScopedTempAllocator temp("", 0, "");
        size_t bytes = sizeof(Candidate) * count;
        sub_05849a0(out, count, sub_0581730, (Candidate*)operator new[](bytes), bytes);
    }
    return count;
}

// @func 0x00580b00
void sub_0580b00(void* p, Vec* direction, Vec* origin, void* input, float* best, Vec* out, RigidBody** body, float scale)
{
    Candidate candidates[512];
    int n = sub_0580d80(p, direction, origin, input, candidates, scale);
    for (int i = 0; i < n; ++i) {
        Candidate& c = candidates[i];
        if (*best > c.rating()) {
            *out = c.frame.GetLocatorWs().m_pos;
            *best = c.rating();
            if (body) *body = c.edge.m_handle.ToBody();
        }
    }
}

// @func 0x005818f0
float sub_05818f0(void* p, Unk_CatmullRom* spline, Vec* direction, Vec* origin, Vec* out, float scale)
{
    direction->m = normal(flat(direction->m), zAxis());
    Vec end = sub_07855e0(spline, 1);
    Vec start = sub_07855e0(spline, 0);
    __m128 d = normal(_mm_blend_ps(start.m - end.m, _mm_setzero_ps(), 10), zAxis());
    if (dot(_mm_setzero_ps() - d, direction->m) < 0.3f) return FLT_MAX;
    Vec from(*origin);
    if (!slot<bool(*)(void*, Vec*, Vec*, float)>(p, 0x38)(p, &from, &end, scale)) return FLT_MAX;
    auto test = slot<bool(*)(void*, Vec*, Vec*, Vec*, float*, float)>(p, 0x30);
    Vec last = sub_07855e0(spline, sub_0785870(spline) - 1), dir(*direction);
    from = *origin;
    float excess;
    if (test(p, &last, &from, &dir, &excess, scale)) return FLT_MAX;
    Vec point(origin->m + _mm_set1_ps(scale) * vertical(1));
    float splineParam=sub_0788980(spline, &point, 1, -1);
    auto param = sub_0786e20(spline,splineParam);
    *out = sub_0786340(spline, param.m_segment, param.m_t);
    return distanceXZ(out->m - origin->m);
}

static inline bool extended() { return g_15f5110[0x11e] != 0; }

// @func 0x00582040
bool sub_0582040(void*, const Vec* origin, const Vec* direction, Vec* out, RigidBody** body, float scale)
{
    float drop = scale * (extended() ? 3.0f : 1.5f);
    Vec start(_mm_set1_ps(scale) * vertical(1.5f) + origin->m);
    Vec end(_mm_set1_ps(scale) * vertical(1.5f) + (origin->m + _mm_set1_ps(scale * 3) * direction->m));
    Unk_ProbeResult hit = {};
    hit.m_normal.m = _mm_setzero_ps();
    hit.m_t = -1;
    auto cast = [&](Vec& from, Vec dest, Unk_ProbeResult* result) {
        sub_0923d00("", 0, "");
        Filter filter = {0x10001a};
        Vec delta(dest.m - from.m);
        return _SimpleProbe(&from, &delta, result, &filter, scale * 0.2f, false, 0, 0);
    };
    if (extended() && cast(start, end, &hit) >= 0 && !(hit.m_surface & 0x1000)) return true;
    if (!(cast(end, end.m - vertical(drop + scale), &hit) >= 0)) return false;
    if (hit.m_surface & 0x600000) return false;
    if (!(hit.m_normal.m[1] >= 0.707f) && !extended()) return false;
    if (body) *body = hit.m_hBody.m_pBody;
    Vec low(_mm_set1_ps(scale) * vertical(0.5f) + origin->m);
    float t = cast(low, end, nullptr);
    if (out) *out = end;
    return t < 0;
}

// @func 0x00584440
void sub_0584440(void* p, const Vec* origin, const Vec* direction, float scale)
{
    float ahead = scale * 1.5f;
    float drop = extended() ? scale * 3 : ahead;
    Job* job = jobAt(p, 0xe0);
    if (sub_0937210(job)) sub_0937230(job);
    sub_0936fc0(job, 3, 1, 0x1000, 7, nullptr, 0);
    Vec start(vertical(1.5f) * _mm_set1_ps(scale) + origin->m);
    Vec end(vertical(1.5f) * _mm_set1_ps(scale) + (origin->m + _mm_set1_ps(ahead) * direction->m));
    Vec down(end.m - vertical(scale + drop));
    Vec low(vertical(0.5f * scale) + origin->m);
    auto cast = [&](int i, const Vec& a, const Vec& b) {
        sub_0937240(job, i, &a, &b);
        sub_09372b0(job, i, scale * 0.2f);
        Unk_ProcessHandle ignore = {};
        sub_09373f0(job, i, 0x10001a, 0, &ignore);
    };
    cast(0, start, end);
    cast(1, end, down);
    cast(2, low, end);
    sub_09370e0(job, "", 0, "", 3);
}

// @func 0x00584690
bool sub_0584690(void* p, const Vec* origin, const Vec* direction, Vec* out, RigidBody** body, bool* blocked, float scale)
{
    auto endpoint = [&]() { return _mm_set1_ps(scale) * vertical(1.5f) + (_mm_set1_ps(scale) * (direction->m * _mm_set1_ps(3.0f)) + origin->m); };
    Job* job = jobAt(p, 0xe0);
    if (sub_0937210(job)) {
        sub_0927f80(job);
        if (blocked && extended()) {
            *blocked = sub_0937810(job, 0, 0) || sub_0937810(job, 2, 0);
            if (out) out->m = endpoint();
        }
        if (extended() && sub_0937810(job, 0, 0) && !(sub_0937ba0(job, 0, 0) & 0x1000)) return true;
        if (sub_0937810(job, 1, 0)) {
            Vec t = sub_0937970(job, 1, 0);
            uint64_t bits = sub_0937ba0(job, 1, 0);
            Vec n = sub_0937ab0(job, 1, 0);
            if (t.m[0] >= 0 && !(bits & 0x600000) && (n.m[1] >= 0.707f || extended())) {
                if (body) *body = sub_0937b40(job, 1, 0).m_hBody.m_pBody;
                if (out) out->m = endpoint();
                return !sub_0937810(job, 2, 0);
            }
        }
    }
    if (!g_15f5110[0x53]) return false;
    if (out) out->m = endpoint();
    return true;
}


extern bool g_15f7844;
static inline EntitySpawner* preferred(const Vec& origin, const Vec& heading, Vec& pos, Vec& dir)
{
    auto id = at<StringId32>(g_15f5110, 0x184);
    EntitySpawner* spawner = id ? sub_07a0730(g_1524a70.field_48, id) : nullptr;
    if (!spawner) return nullptr;
    pos = sub_0795d20(spawner).m_pos;
    dir.m = normal((pos.m - origin.m) * _mm_setr_ps(1, 0, 1, 0), _mm_setzero_ps());
    float angle = at<float>(g_15f5110, 0x168) * 0.017453292f;
    return dot(dir.m, heading.m) >= cosf(angle) ? spawner : nullptr;
}
static inline uint32_t edgeCount(void* input) { return at<uint32_t>(at<void*>(input, 0), 0); }
static inline Edge* edgeAt(void* input, uint32_t i)
{
    return (Edge*)(at<uint8_t*>(at<void*>(input, 0), 8) + i * 0x30);
}

// @func 0x00580440
bool sub_0580440(void* p, Vec* direction, Vec* origin, void* input, Vec* out, RigidBody** body, float scale)
{
    direction->m = normal(flat(direction->m), _mm_set_ss(1));
    at<uint32_t>(p, 0x68) = sub_04b0050("jump-high");
    Vec pos, dir;
    if (EntitySpawner* spawner = preferred(*origin, *direction, pos, dir)) {
        *direction = dir;
        if (out) *out = pos;
        if (body) *body = sub_07962e0(spawner).m_handle.ToBody();
        return true;
    }
    Vec point(_mm_setzero_ps());
    float best = FLT_MAX;
    if (at<bool>(p, 0x6c)) {
        sub_0580b00(p, direction, origin, input, &best, &point, body, scale);
    } else {
        Vec target(_mm_setzero_ps());
        for (uint32_t i = 0; i < edgeCount(input); ++i) {
            Edge* edge = edgeAt(input, i);
            float score = sub_0580ca0(p, edge, direction, origin, nullptr, &target, scale);
            if (best > score) {
                if (body) *body = edge->m_handle.ToBody();
                point = target;
                best = score;
            }
        }
        if (g_15f7844) {
            float check = FLT_MAX;
            Vec tmp(_mm_setzero_ps());
            sub_0580b00(p, direction, origin, input, &check, &tmp, body, scale);
        }
    }
    if (best < FLT_MAX) direction->m = point.m - origin->m;
    direction->m = normal(flat(direction->m), _mm_set_ss(1));
    if (best == FLT_MAX) return false;
    if (out) *out = point;
    return true;
}

// @func 0x00582c10
void sub_0582c10(void* filter, const Vec* direction, Unk_Vec4 origin, void* input, float scale)
{
    uint8_t* p = (uint8_t*)filter;
    slot<void(*)(void*)>(p, 0x20)(p);
    at<Vec>(p, 0x30) = origin;
    uint32_t count = edgeCount(input);
    sub_0583010(p + 0x1b0, p, count < 64 ? count : 64);
    for (uint32_t i = 0; i < edgeCount(input); ++i) {
        alignas(16) uint8_t tmp[sizeof(Candidate)];
        Candidate* c = sub_0580fd0((Candidate*)tmp, p, edgeAt(input, i), const_cast<Vec*>(direction), &origin, scale);
        if (g_15202f4 > c->rating()) sub_05830e0(p + 0x1b0, c);
    }
    sub_05831f0(p + 0x1b0, p, scale);
    uint32_t& num = at<uint32_t>(input, 0x10);
    uint32_t capacity = num < 5 ? num : 5;
    Spline*& items = at<Spline*>(p, 0x2a0);
    if (capacity) {
        Unk_AllocContext ctx = {12};
        PushAllocator(&ctx, "", 0, "");
        Spline* array = new Spline[capacity];
        for (uint32_t i = 0; i < capacity; ++i) sub_078aff0(&at<Unk_CatmullRomHandle>(&array[i], 16));
        items = array;
        PopAllocator();
    } else {
        items = nullptr;
    }
    uint32_t& used = at<uint32_t>(p, 0x2a8);
    used = 0;
    at<uint32_t>(p, 0x2ac) = capacity;
    at<uint32_t>(p, 0x384) = sub_08e41f0();
    for (uint32_t i = 0; i < num; ++i) {
        auto& splines = at<Unk_CatmullRom**>(input, 8);
        Vec dir(*direction), pos;
        float score = sub_05818f0(p, splines[i], &dir, &origin, &pos, scale);
        if (!(score < g_15202f4)) continue;
        Unk_CatmullRomHandle handle;
        sub_078aff0(&handle);
        sub_078b000(&handle, splines[i]);
        if (used >= at<uint32_t>(p, 0x2ac)) continue;
        RECON_ASSERT(__builtin_isfinite(score),
                     "IsFinite(const_cast<TProbeRating&>(climbEdgeInfo).GetRating())", PROBE_FILE, "AddEdge", 76);
        items[used].pos = pos;
        items[used].rating = score;
        at<Unk_CatmullRomHandle>(&items[used], 16) = handle;
        ++used;
    }
    sub_0583340(p + 0x2a0, p + 8, scale);
    Vec a(origin), b(*direction);
    slot<void(*)(void*, Vec*, Vec*, float)>(p, 0x60)(p, &a, &b, scale);
    sub_0583490(p + 0x390, const_cast<Vec*>(direction), &origin);
}

// @func 0x005836d0
void sub_05836d0(void* filter, const Vec* direction, Unk_Vec4 origin, void* input, bool flag, float scale)
{
    uint8_t* p = (uint8_t*)filter;
    auto& kind = at<int>(p, 0x70);
    kind = 0;
    p[0x60] = false;
    p[0x488] = flag;
    if (flag) {
        at<Vec>(p, 0x490) = origin;
        at<Vec>(p, 0x4a0) = *direction;
    }
    at<uint32_t>(p, 0x68) = sub_04b0050("jump-high");
    Vec a(origin), b(*direction);
    auto& point = at<Vec>(p, 0x40);
    auto& handle = at<RigidBodyHandle>(p, 0x50);
    RigidBody* body = nullptr;
    bool blocked = false;
    using Check = bool(*)(void*, Vec*, Vec*, Vec*, RigidBody**, bool*, float);
    p[0x6d] = slot<Check>(p, 0x68)(p, &a, &b, &point, &body, &blocked, scale) || blocked;
    int& player = at<int>(p, 0x484);
    Character* owner = GetPlayer(player);
    p[0x480] = sub_0584000(p + 0x390, owner, at<float>(GetPlayer(player), 0x1070));
    Vec pos, dir;
    if (EntitySpawner* spawner = preferred(origin, *direction, pos, dir)) {
        point = pos;
        sub_0a6dec0(&handle, sub_07962e0(spawner).m_handle.ToBody());
        p[0x60] = true;
        kind = 3;
        return;
    }
    Candidate c;
    float best = FLT_MAX;
    Vec target(_mm_setzero_ps());
    if (sub_05841d0(p + 0x1b0, p, &c, nullptr, nullptr, scale)) {
        best = c.rating();
        target = c.frame.GetLocatorWs().m_pos;
        body = c.edge.m_handle.ToBody();
        if (body && !sub_0a6c2d0(body)) body = nullptr;
        sub_0a6dec0(&handle, body);
        at<BoundFrame>(p, 0x80) = c.frame;
        kind = c.primary < g_15202f4 ? 1 : 2;
    }
    Unk_CatmullRomHandle spline;
    sub_078aff0(&spline);
    Job* job = jobAt(p, 0x2b0);
    if (sub_0937210(job) && sub_08e41f0() <= at<uint32_t>(p, 0x384) + 1) {
        void* iface = p + 8;
        sub_0927f80(job);
        int per = slot<int(*)(void*, int)>(iface, 0x10)(iface, 0);
        float rating = 100000;
        Spline* pick = nullptr;
        for (uint32_t i = 0; i < at<uint32_t>(p, 0x2a8); ++i) {
            Spline* item = at<Spline*>(p, 0x2a0) + i;
            using CheckSpline = bool(*)(void*, Spline*, Job*, int, float);
            if (slot<CheckSpline>(iface, 8)(iface, item, job, i * per, scale) && item->rating < rating) {
                pick = item;
                rating = item->rating;
            }
        }
        if (pick && best > rating) {
            target = pick->pos;
            best = rating;
            spline = at<Unk_CatmullRomHandle>(pick, 16);
            body = nullptr;
            if (spline.m_index != ~0u &&
                at<const Unk_CatmullRomData*>(&sub_0782cd0(&g_1643670)[spline.m_index], 0x20) == spline.m_pData) {
                auto& curve = sub_0782cd0(&g_1643670)[spline.m_index].m_spline;
                body = at<RigidBodyHandle>(&curve, 0xb8).ToBody();
            }
            sub_0a6dec0(&handle, body);
            kind = 4;
        }
    }
    if (void* object = at<void*>(input, 0x18)) {
        Vec heading(*direction), objectPos;
        float rating = sub_0581dc0(p, object, &heading, &origin, nullptr, &objectPos, scale);
        if (best > rating) {
            void* binding = at<void*>(object, 0x210);
            if (binding && at<uint32_t>(binding, 0x10)) sub_0a6dec0(&handle, at<RigidBody*>(binding, 0x48));
            best = rating;
            target = objectPos;
            kind = 5;
        }
    }
    if (best != FLT_MAX) {
        point = target;
        p[0x60] = true;
    }
}

// [N] QuickSort in bigsort.h. Median-of-three partitioning with an explicit
// stack for the larger partition, insertion sort for runs of <= 7 elements.
// @func 0x005849a0
void sub_05849a0(Candidate* a, int n, Compare566 cmp, Candidate* buffer, uint32_t bufferSize)
{
    int* stack = (int*)buffer;
    int top = 0, lo = 0, hi = n - 1;
    Candidate pivot;
    auto swap = [](Candidate& x, Candidate& y) {
        Candidate tmp(x);
        x.assign(y);
        y.assign(tmp);
    };
    for (;;) {
        if (hi - lo < 7) {
            for (int i = lo + 1; i <= hi; ++i) {
                pivot.assign(a[i]);
                int j = i - 1;
                while (j >= 0 && cmp(&a[j], &pivot) > 0) {
                    a[j + 1].assign(a[j]);
                    --j;
                }
                a[j + 1].assign(pivot);
            }
            if (!top) break;
            hi = stack[top--];
            lo = stack[top--];
            continue;
        }
        swap(a[(lo + hi) >> 1], a[lo + 1]);
        if (cmp(a + lo, a + hi) > 0) swap(a[lo], a[hi]);
        if (cmp(a + lo + 1, a + hi) > 0) swap(a[lo + 1], a[hi]);
        if (cmp(a + lo, a + lo + 1) > 0) swap(a[lo], a[lo + 1]);
        pivot.assign(a[lo + 1]);
        int i = lo + 1, j = hi;
        for (;;) {
            do { ++i; } while (i <= j && cmp(a + i, &pivot) < 0);
            do { --j; } while (j >= i && cmp(a + j, &pivot) > 0);
            if (j < i) break;
            swap(a[i], a[j]);
        }
        a[lo + 1].assign(a[j]);
        a[j].assign(pivot);
        top += 2;
        RECON_ASSERT(top <= (int)bufferSize, "jstack <= (I32)bufferSize",
                     "../../shared/src\\corelib/util/bigsort.h", "QuickSort", 79);
        if (hi - i + 1 >= j - lo) {
            stack[top] = hi;
            stack[top - 1] = i;
            hi = j - 1;
        } else {
            stack[top] = j - 1;
            stack[top - 1] = lo;
            lo = i;
        }
    }
}
