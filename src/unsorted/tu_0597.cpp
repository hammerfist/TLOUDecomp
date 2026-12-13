// TU 597. [I] Segment queries against nearby action pack locations.
// [V] Call at 0x5b3ce0, record strides +0xd0, +0x20, +0xa0. No recovered source path.
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"
#include <stdint.h>

#include "unk/player-pack-search.h"

namespace {
using namespace player_pack;
using Target = Unk_PackResult594;
struct Query {
    Unk_Vec4 center, bounds, tolerance;
    const uint8_t* record;
};

struct Projection {
    __m128 axis, rot, start, delta, lengthSq;

    Projection(const Edge& edge, const Unk_Vec4& offset)
    {
        axis = edge.a.m - edge.b.m;
        rot = sub_0c6e0b0(_mm_setr_ps(-axis[2], 0, axis[0], 0)).m;
        __m128 shift = UnkQ_Rotate(rot, offset.m);
        start = edge.b.m + shift;
        delta = (edge.a.m + shift) - start;
        lengthSq = UnkV_Dot3(delta, delta);
    }
    __m128 project(__m128 point, __m128& nearest) const
    {
        __m128 v = point - start;
        __m128 t = UnkV_Dot3(delta, v) * UnkV_RecipNR(lengthSq);
        t = _mm_min_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_set1_ps(1));
        nearest = point - (v - delta * t);
        return t;
    }
};
bool inside(__m128 point, __m128 sphere)
{
    __m128 d = point - sphere;
    return UnkV_Dot3(d, d)[0] < sphere[3] * sphere[3];
}
}

// @func 0x005fbd80
Locator sub_05fbd80(const void* segment, const Unk_Vec4& point, const Unk_Vec4& offset, Unk_Vec4* nearest)
{
    auto& edge = *(const Edge*)segment;
    Projection p(edge, offset);
    __m128 t;
    if (p.lengthSq[0] < __FLT_EPSILON__) {
        // [V] The early branch to 0x5fbf12 leaves the epsilon in the scalar register.
        nearest->m = p.delta;
        t = _mm_set_ss(__FLT_EPSILON__);
    } else {
        t = p.project(point.m, nearest->m);
    }
    Locator loc;
    loc.m_pos = edge.b.m + p.axis * t;
    loc.m_rot = p.rot;
    return loc;
}

// @func 0x005fbf40
uint32_t sub_05fbf40(const void* segment, const Unk_Vec4& offset, const void* filter,
                     const Locator* points, const uint32_t* ids, uint32_t count,
                     void* output, uint32_t capacity)
{
    auto& edge = *(const Edge*)segment;
    auto& query = *(const Query*)filter;
    auto* out = (Target*)output;
    Projection p(edge, offset);
    uint32_t found = 0;
    for (uint32_t i = 0; i < count; ++i) {
        if (*(const uint32_t*)(query.record + 0x34) != ids[i])
            continue;
        __m128 pos = points[i].m_pos.m;
        if (!inside(pos, query.bounds.m))
            continue;
        __m128 nearest = edge.b.m;
        __m128 t = nearest;
        if (!(p.lengthSq[0] < __FLT_EPSILON__))
            t = p.project(pos, nearest);
        __m128 d = pos - nearest;
        if (_mm_movemask_ps(_mm_cmple_ps(UnkV_Dot3(d, d), query.tolerance.m)) != 15)
            continue;
        __m128 base = edge.b.m + p.axis * t;
        if (!inside(base, query.center.m))
            continue;
        Target& target = out[found++];
        target.location.m_pos = base;
        target.location.m_rot = p.rot;
        target.pack = query.record;
        target.handle = edge.handle;
        if (found == capacity)
            break;
    }
    return found;
}

// @func 0x005fc390
void sub_05fc390(void* input, void* output)
{
    auto& args = *(const Inputs*)input;
    auto& result = *(Results*)output;
    result.count = 0;
    Query q;
    q.center = args.center;
    q.tolerance = _mm_set1_ps(0.25f);
    for (uint32_t i = 0; i < args.count; ++i) {
        auto& edge = args.edges[i];
        for (uint32_t j = 0; j < edge.count; ++j) {
            auto& e = edge.entries[j];
            q.bounds = edge.center;
            q.bounds.m[3] += UnkV_SafeSqrt(UnkV_Dot3(e.offset.m, e.offset.m))[0] + 0.5f;
            q.record = e.record;
            result.count += sub_05fbf40(&edge, e.offset, &q, args.points, args.ids, args.numPoints,
                                        result.targets + result.count, 16 - result.count);
            if (result.count == 16)
                return;
        }
    }
}
