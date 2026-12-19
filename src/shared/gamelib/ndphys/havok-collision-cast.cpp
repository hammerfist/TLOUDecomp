// shared/src/gamelib/ndphys/havok-collision-cast.cpp, TU 958.
// Ray job accessors. See collision-cast.cpp for the common ICollCastJob base.
#include "unk/ndphys.h"
#include "unk/simd-vec.h"
#include "unk/startup.h"
#include "unk/msg.h"

inline void* operator new(size_t, Unk_CastJob* storage) noexcept { return storage; }

struct Unk_958RayJob : ICollCastJob {
    Unk_958RayJob();
    ~Unk_958RayJob() override;
    void vf_00() override;
    uint32_t vf_08(uint32_t, uint32_t) override;
    void Open(uint32_t, uint32_t, uint32_t, uint32_t, void*, int32_t) override;
    void vf_18(const char*, int32_t, const char*, int32_t) override;
    void vf_20() override { ICollCastJob::vf_20(); }
    // @func 0x00936ef0 sym=_ZN13Unk_958RayJob5vf_28Ev
    uint32_t vf_28() override { return 0; }
    // @func 0x00936ed0 sym=_ZN13Unk_958RayJob5vf_30EjiiPK8Unk_Vec4S2_
    void vf_30(uint32_t, int32_t, int32_t, const Unk_Vec4*, const Unk_Vec4*) override {}
    void vf_48() override;
    Unk_958Ray* rays;           // +0xb0
    Unk_958RayHit* hitBuffer;   // +0xb8
    Unk_CastFilter* filters;    // +0xc0
};
static_assert(sizeof(ICollCastJob) == 0xb0, "job base");
static_assert(sizeof(Unk_CastFilter) == 0x20, "filter stride");

// Unk_CastJob is the opaque job view used by the callers.
static inline Unk_958RayJob* RayJob(Unk_CastJob* job)
{
    return reinterpret_cast<Unk_958RayJob*>(job);
}

static inline const Unk_958Ray& Ray(Unk_CastJob* job, int32_t i)
{
    return RayJob(job)->rays[uint32_t(i)];
}

static inline __m128 Fraction(const Unk_958Ray& ray, uint32_t j)
{
    return j < ray.count ? _mm_set1_ps(ray.hits[j].fraction) : _mm_set1_ps(-1.0f);
}

// @func 0x00936630
void sub_0936630(Unk_CastJob* job, const Unk_CastFilter* filter)
{
    Unk_958RayJob* r = RayJob(job);
    if (!(r->field_44 & 0x200)) {
        const uint32_t count = r->field_50;
        for (uint32_t i = 0; i < count; ++i)
            r->filters[i] = *filter;
    } else {
        r->filters[0] = *filter;
    }
}

// @func 0x00936670
void sub_0936670(Unk_CastJob* job, int32_t i, const Unk_CastFilter* filter)
{
    RayJob(job)->filters[uint32_t(i)] = *filter;
}

// @func 0x00936690
uint32_t sub_0936690(Unk_CastJob* job)
{
    return RayJob(job)->field_50 ? Ray(job, 0).capacity : 0;
}

// @func 0x009366b0
Unk_Vec4 sub_09366b0(Unk_CastJob* job, int32_t i)
{
    return Ray(job, i).from;
}

// @func 0x009366d0
Unk_Vec4 sub_09366d0(Unk_CastJob* job, int32_t i)
{
    return Ray(job, i).to;
}

// @func 0x009366f0
Unk_Vec4 sub_09366f0(Unk_CastJob* job, int32_t i)
{
    const Unk_958Ray& ray = Ray(job, i);
    const __m128 d = _mm_sub_ps(ray.to, ray.from);
    return UnkV_NormalizeOr(d, UnkV_Dot3P(d, d) /* Q14: swapped-pair add order */, _mm_setzero_ps());
}

// @func 0x00936780
Unk_Vec4 sub_0936780(Unk_CastJob* job, int32_t i)
{
    const Unk_958Ray& ray = Ray(job, i);
    return _mm_sub_ps(ray.to, ray.from);
}

// @func 0x009367b0
uint32_t sub_09367b0(Unk_CastJob* job)
{
    const Unk_958RayJob* r = RayJob(job);
    uint32_t n = 0;
    for (uint32_t i = 0; i < r->field_50; ++i)
        n += r->rays[i].count;
    return n;
}

// @func 0x009367e0
uint32_t sub_09367e0(Unk_CastJob* job, int32_t i)
{
    return Ray(job, i).count;
}

// @func 0x00936800
bool sub_0936800(Unk_CastJob* job, int32_t i, int32_t j)
{
    const Unk_958RayJob* r = RayJob(job);
    return (r->field_44 & 0x80000) && r->sub_0927ef0() && (r->field_44 & 0x100000)
        && uint32_t(i) < r->field_50 && uint32_t(j) < Ray(job, i).count;
}

// @func 0x00936870
Unk_Vec4 sub_0936870(Unk_CastJob* job, int32_t i, int32_t j)
{
    return Fraction(Ray(job, i), j);
}

// @func 0x009368b0
Unk_Vec4 sub_09368b0(Unk_CastJob* job, int32_t i, int32_t j)
{
    const Unk_958Ray& ray = Ray(job, i);
    const __m128 from = ray.from;
    const __m128 to = ray.to;
    const __m128 t = Fraction(ray, j);
    const __m128 d = _mm_sub_ps(to, from);
    return _mm_mul_ps(t, UnkV_SafeSqrt(UnkV_Dot3P(d, d) /* Q14: swapped-pair add order */));
}

// @func 0x00936970
uint64_t sub_0936970(Unk_CastJob* job, int32_t i, int32_t j)
{
    uint64_t surface = 0;
    const Unk_958Ray& ray = Ray(job, i);
    if (uint32_t(j) < ray.count) {
        const Unk_958RayHit* hit = &ray.hits[uint32_t(j)];
        if (sub_0929cc0(hit->collidable))
            sub_0928d60(hit, &surface);
    }
    return surface;
}

// @func 0x009369e0
uint32_t sub_09369e0(Unk_CastJob* job, int32_t i, int32_t j)
{
    uint32_t value = 0;
    const Unk_958Ray& ray = Ray(job, i);
    if (uint32_t(j) < ray.count) {
        const Unk_958RayHit* hit = &ray.hits[uint32_t(j)];
        if (sub_0929cc0(hit->collidable))
            sub_0928e40(hit, &value);
    }
    return value;
}

// @func 0x00936a50
Unk_Vec4 sub_0936a50(Unk_CastJob* job, int32_t i, int32_t j)
{
    const Unk_958Ray& ray = Ray(job, i);
    const __m128 from = ray.from;
    const __m128 to = ray.to;
    const __m128 t = Fraction(ray, j);
    return _mm_add_ps(from, _mm_mul_ps(_mm_sub_ps(to, from), t));
}

// @func 0x00936ab0
Unk_Vec4 sub_0936ab0(Unk_CastJob* job, int32_t i, int32_t j)
{
    const Unk_958Ray& ray = Ray(job, i);
    return uint32_t(j) < ray.count ? ray.hits[uint32_t(j)].normal : _mm_setr_ps(0, 1, 0, 0);
}

// @func 0x00936af0
bool sub_0936af0(Unk_CastJob* job, int32_t i, int32_t j, Unk_Vec4* triangle)
{
    const uint32_t index = j;
    return index < Ray(job, i).count && sub_0929cc0(Ray(job, i).hits[index].collidable)
        && sub_0929330(&Ray(job, i).hits[index], triangle);
}

// @func 0x00936b60
Unk_HkRigidBody* sub_0936b60(Unk_CastJob* job, int32_t i, int32_t j)
{
    // This accessor alone assumes a valid hit index.
    const Unk_958RayHit& hit = Ray(job, i).hits[uint32_t(j)];
    return sub_0929cc0(hit.collidable) ? hit.collidable->GetRigidBody() : nullptr;
}

// @func 0x00936bc0
Unk_ProbeHitObject sub_0936bc0(Unk_CastJob* job, int32_t i, int32_t j)
{
    Unk_ProbeHitObject result;
    result.m_rec = nullptr;
    result.m_pid = 0;
    result.m_hBody.pad_0c = 0;
    result.field_20 = 0;
    const Unk_958Ray& ray = Ray(job, i);
    if (uint32_t(j) < ray.count)
        sub_0928fc0(ray.hits[uint32_t(j)].collidable, &result);
    return result;
}

// @func 0x00936c30
Unk_958RayHit* sub_0936c30(Unk_CastJob* job, int32_t i)
{
    return RayJob(job)->hitBuffer + uint32_t(i);
}

// @func 0x00935fa0
bool sub_0935fa0(Unk_CastJob* job)
{
    const auto* r = RayJob(job);
    return (r->field_44 & 0x80000) && r->sub_0927ef0();
}

// @func 0x00935fc0
void sub_0935fc0(Unk_CastJob* job)
{
    RayJob(job)->ICollCastJob::vf_20();
}

// Sphere probes use the fourth lane of the start point for radius.
struct Unk_958SphereJob : ICollCastJob {
    Unk_958SphereJob();
    ~Unk_958SphereJob() override;
    void vf_00() override;
    uint32_t vf_08(uint32_t, uint32_t) override;
    void Open(uint32_t, uint32_t, uint32_t, uint32_t, void*, int32_t) override;
    void vf_18(const char*, int32_t, const char*, int32_t) override;
    void vf_20() override { ICollCastJob::vf_20(); }
    // @func 0x00938070 sym=_ZN16Unk_958SphereJob5vf_28Ev
    uint32_t vf_28() override { return 0; }
    // @func 0x00938050 sym=_ZN16Unk_958SphereJob5vf_30EjiiPK8Unk_Vec4S2_
    void vf_30(uint32_t, int32_t, int32_t, const Unk_Vec4*, const Unk_Vec4*) override {}
    void vf_48() override;
    Unk_958Sphere* spheres;
    Unk_950SphereHit* hitBuffer;
    Unk_CastFilter* filters;
};

static inline Unk_958SphereJob* SphereJob(Unk_CastJob* job)
{
    return reinterpret_cast<Unk_958SphereJob*>(job);
}

static inline Unk_958Sphere& Sphere(Unk_CastJob* job, uint32_t i)
{
    return SphereJob(job)->spheres[i];
}

// @func 0x00937210
bool sub_0937210(Unk_CastJob* job)
{
    const auto* s = SphereJob(job);
    return (s->field_44 & 0x80000) && s->sub_0927ef0();
}

// @func 0x00937230
void sub_0937230(Unk_CastJob* job)
{
    SphereJob(job)->ICollCastJob::vf_20();
}

// @func 0x00937240
void sub_0937240(Unk_CastJob* job, uint32_t i, const Unk_Vec4* start, const Unk_Vec4* end)
{
    auto& sphere = Sphere(job, i);
    sphere.from = _mm_blend_ps(start->m, sphere.from, 8);
    sphere.to = end->m;
}

// @func 0x00937270
void sub_0937270(Unk_CastJob* job, int32_t i, const Unk_Vec4* start, const Unk_Vec4* dir, float length)
{
    const __m128 end = _mm_add_ps(start->m, _mm_mul_ps(_mm_set1_ps(length), dir->m));
    auto& sphere = Sphere(job, i);
    sphere.from = _mm_blend_ps(start->m, sphere.from, 8);
    sphere.to = end;
}

// @func 0x009372b0
void sub_09372b0(Unk_CastJob* job, int32_t i, float radius)
{
    auto& sphere = Sphere(job, i);
    sphere.from = _mm_blend_ps(sphere.from, _mm_set1_ps(radius), 8);
}

// @func 0x00937660
void sub_0937660(Unk_CastJob* job, const Unk_CastFilter* filter)
{
    auto* s = SphereJob(job);
    const uint32_t count = s->field_50;
    for (uint32_t i = 0; i < count; ++i)
        s->filters[i] = *filter;
}

// @func 0x00937690
void sub_0937690(Unk_CastJob* job, int32_t i, const Unk_CastFilter* filter)
{
    SphereJob(job)->filters[uint32_t(i)] = *filter;
}

// @func 0x009376b0
uint32_t sub_09376b0(Unk_CastJob* job)
{
    return SphereJob(job)->field_50 ? Sphere(job, 0).capacity : 0;
}

// @func 0x009376d0
Unk_Vec4 sub_09376d0(Unk_CastJob* job, int32_t i)
{
    return Sphere(job, i).from;
}

// @func 0x009376f0
Unk_Vec4 sub_09376f0(Unk_CastJob* job, int32_t i)
{
    return Sphere(job, i).to;
}

// @func 0x00937710
__m128 sub_0937710(Unk_CastJob* job, int32_t i)
{
    return _mm_permute_ps(Sphere(job, i).from, 0xff);
}

// @func 0x00937730
Unk_Vec4 sub_0937730(Unk_CastJob* job, int32_t i)
{
    if (SphereJob(job)->field_44 & 0x10)
        return _mm_setzero_ps();
    const auto& sphere = Sphere(job, i);
    const __m128 d = _mm_sub_ps(sphere.to, sphere.from);
    return UnkV_NormalizeOr(d, UnkV_Dot3P(d, d) /* Q14: swapped-pair add order */, _mm_setzero_ps());
}

// @func 0x009377c0
uint32_t sub_09377c0(Unk_CastJob* job)
{
    const auto* s = SphereJob(job);
    uint32_t n = 0;
    for (uint32_t i = 0; i < s->field_50; ++i)
        n += s->spheres[i].count;
    return n;
}

// @func 0x009377f0
uint32_t sub_09377f0(Unk_CastJob* job, int32_t i)
{
    return Sphere(job, i).count;
}

// @func 0x00937810
bool sub_0937810(Unk_CastJob* job, int32_t i, int32_t j)
{
    const auto* s = SphereJob(job);
    // Unlike the ray test there is no probe index or completion bit check.
    return (s->field_44 & 0x80000) && s->sub_0927ef0() && uint32_t(j) < Sphere(job, i).count;
}

static inline __m128 SphereFraction(const Unk_950SphereHit& hit)
{
    return _mm_max_ps(_mm_setzero_ps(), _mm_permute_ps(hit.normal, 0xff));
}

static inline __m128 CenterAtHit(const Unk_958Sphere& s, const Unk_950SphereHit& hit)
{
    return _mm_add_ps(s.from, _mm_mul_ps(_mm_sub_ps(s.to, s.from), SphereFraction(hit)));
}
// The same with the hit given by index: the hit array is read after the end points.
static inline __m128 CenterAtHit(const Unk_958Sphere& s, uint32_t j)
{
    return _mm_add_ps(s.from, _mm_mul_ps(_mm_sub_ps(s.to, s.from), SphereFraction(s.hits[j])));
}

static inline uint64_t SphereSurface(const Unk_950SphereHit& hit)
{
    uint64_t surface = 0;
    if (hit.collidable)
        sub_0928e30(static_cast<const Unk_HkShape*>(hit.collidable->m_shape), hit.key, &surface);
    return surface;
}

// @func 0x00937870
void sub_0937870(Unk_CastJob* job, int32_t i, int32_t j, Unk_Vec4* fraction,
                 uint64_t* surface, Unk_ProbeHitObject* object)
{
    const auto& s = Sphere(job, i);
    const auto* hits = s.hits;   // Q14: loaded before the index is widened [V 0x93789d]
    const auto& hit = hits[uint32_t(j)];
    sub_0928fc0(hit.collidable, object);
    uint64_t owner;
    __builtin_memcpy(&owner, &object->m_hBody.m_id, sizeof(owner));
    *surface = owner ? SphereSurface(hit) : 0;
    fraction->m = SphereFraction(hit);
}

// @func 0x00937910
void sub_0937910(Unk_CastJob* job, int32_t i, int32_t j, Unk_Vec4* point, Unk_Vec4* normal)
{
    const auto& s = Sphere(job, i);
    // Q14: the hit array and both end points are loaded before the index is widened [V 0x937925..0x937937].
    const auto* hits = s.hits;
    const __m128 from = s.from, to = s.to;
    const auto& hit = hits[uint32_t(j)];
    point->m = _mm_add_ps(from, _mm_mul_ps(_mm_sub_ps(to, from), SphereFraction(hit)));
    // The normal is read through a plain __m128 pointer: the original reloads it after the store to *point.
    const __m128* pNormal = &hit.normal;
    normal->m = *pNormal;
}

// @func 0x00937970
Unk_Vec4 sub_0937970(Unk_CastJob* job, int32_t i, int32_t j)
{
    const auto& s = Sphere(job, i);
    return SphereFraction(s.hits[uint32_t(j)]);
}

// @func 0x009379b0
Unk_Vec4 sub_09379b0(Unk_CastJob* job, int32_t i, int32_t j)
{
    const auto& s = Sphere(job, i);
    const __m128 f = SphereFraction(s.hits[uint32_t(j)]);
    const __m128 d = _mm_sub_ps(s.to, s.from);
    return _mm_mul_ps(f, UnkV_SafeSqrt(UnkV_Dot3P(d, d)));   // Q14: P form (add order)
}

// @func 0x00937a60
Unk_Vec4 sub_0937a60(Unk_CastJob* job, uint32_t i, uint32_t j)
{
    const auto& s = Sphere(job, i);
    return CenterAtHit(s, j);
}

// @func 0x00937ab0
Unk_Vec4 sub_0937ab0(Unk_CastJob* job, int32_t i, int32_t j)
{
    return Sphere(job, i).hits[uint32_t(j)].normal;
}

// @func 0x00937ae0
Unk_HkRigidBody* sub_0937ae0(Unk_CastJob* job, int32_t i, int32_t j)
{
    const auto* c = Sphere(job, i).hits[uint32_t(j)].collidable;
    return sub_0929cc0(c) ? c->GetRigidBody() : nullptr;
}

// @func 0x00937b40
Unk_ProbeHitObject sub_0937b40(Unk_CastJob* job, int32_t i, int32_t j)
{
    Unk_ProbeHitObject result;
    result.m_rec = nullptr;
    result.m_pid = 0;
    result.m_hBody.pad_0c = 0;
    result.field_20 = 0;
    sub_0928fc0(Sphere(job, i).hits[uint32_t(j)].collidable, &result);
    return result;
}

// @func 0x00937ba0
uint64_t sub_0937ba0(Unk_CastJob* job, int32_t i, int32_t j)
{
    const auto& hit = Sphere(job, i).hits[uint32_t(j)];
    return sub_0929cc0(hit.collidable) ? SphereSurface(hit) : 0;
}

// @func 0x00937c20
uint32_t sub_0937c20()
{
    // UNRESOLVED: no direct callers to establish the return type.
    return 0;
}

// @func 0x00937c30
Unk_Vec4 sub_0937c30(Unk_CastJob* job, int32_t i, int32_t j)
{
    const auto& s = Sphere(job, i);
    const __m128 center = CenterAtHit(s, uint32_t(j));
    return _mm_sub_ps(s.hits[uint32_t(j)].point, center);
}

// @func 0x00937c90
Unk_Vec4 sub_0937c90(Unk_CastJob* job, int32_t i, int32_t j)
{
    const auto& s = Sphere(job, i);
    const auto& hit = s.hits[uint32_t(j)];
    const __m128 zero = _mm_setzero_ps();
    const __m128 depth = _mm_sub_ps(zero, _mm_permute_ps(hit.normal, 0xff));
    if (_mm_movemask_ps(_mm_cmple_ps(depth, zero)) != 15)
        return depth;
    const __m128 delta = _mm_sub_ps(CenterAtHit(s, hit), hit.point);
    const __m128 radius = _mm_permute_ps(s.from, 0xff);
    return _mm_sub_ps(radius, UnkV_SafeSqrt(UnkV_Dot3(delta, delta)));
}

// @func 0x00937d70
bool sub_0937d70(Unk_CastJob* job, int32_t i, int32_t j, Unk_Vec4* verts)
{
    const auto& hit = Sphere(job, i).hits[uint32_t(j)];
    return sub_0929cc0(hit.collidable) && sub_09290a0(&hit, verts);
}

// @func 0x00937dd0
Unk_Vec4 sub_0937dd0(Unk_CastJob* job, int32_t i, int32_t j)
{
    const __m128 normal = Sphere(job, i).hits[uint32_t(j)].normal;
    return _mm_mul_ps(normal, _mm_permute_ps(normal, 0xff));
}

// @func 0x00937e10
Unk_Vec4 sub_0937e10(Unk_CastJob* job, int32_t i, int32_t j)
{
    return Sphere(job, i).hits[uint32_t(j)].point;
}

// @func 0x00935790
const void* sub_0935790()
{
    return g_14e8410;
}

// @func 0x00935bc0 sym=_ZN13Unk_958RayJobC1Ev
Unk_958RayJob::Unk_958RayJob() : rays(nullptr), hitBuffer(nullptr)
{
    field_44 = (field_44 & ~0x70000u) | 0x10000;
}

void sub_0935bc0(Unk_CastJob* job) { new(job) Unk_958RayJob; }

// @func 0x00935c00 sym=_ZN13Unk_958RayJob5vf_00Ev
void Unk_958RayJob::vf_00()
{
    rays = nullptr;
    hitBuffer = nullptr;
    field_44 = (field_44 & ~0x70000u) | 0x10000;
    ICollCastJob::vf_00();
}

// @func 0x00935c30
uint32_t sub_0935c30(uint32_t count)
{
    uint32_t blocks = count / 16;
    return blocks + (blocks * 16 < count);
}

// @func 0x00935c40
uint32_t sub_0935c40(Unk_CastJob*, uint32_t count, uint32_t hits, uint32_t)
{
    // Q14: one term per array, not factored; the multiplications follow the original's order.
    return count * 0x50 * hits + count * 0x50 + count * 0x20 + sub_0935c30(count) * 16 + 0x30;
}

uint32_t Unk_958RayJob::vf_08(uint32_t n, uint32_t hits)
{
    return sub_0935c40(nullptr, n, hits, 0);
}

static inline uint64_t DefaultMask(uint32_t flags)
{
    uint64_t mask = (flags & 4) ? ~2ull : ~0ull;
    if (flags & 8)
        mask &= 0xfffffffffff875ffull;
    return mask;
}

static inline void SetDefaultFilter(Unk_CastFilter& filter, uint64_t mask)
{
    // Both Open routines initialize fields in place, leaving +0x14 untouched.
    __builtin_memcpy(filter.field_00.b, &mask, 8);
    __builtin_memset(filter.field_00.b + 8, 0, 8);
    filter.field_10 = 0;
    filter.field_18 = 0;
}

// @func 0x00935dc0
void sub_0935dc0(Unk_CastJob* job)
{
    auto* r = RayJob(job);
    const auto first = r->filters[0];
    for (uint32_t i = 1; i < r->field_50; ++i)
        r->filters[i] = first;
}

template<class Job>
static inline void SetBuffers(Job* job, uint32_t n, uint32_t capacity)
{
    auto* data = static_cast<uint8_t*>(job->m_pTempCastMemory);
    job->hitBuffer = reinterpret_cast<decltype(job->hitBuffer)>(data + size_t(n) * 0x50);
    job->filters = reinterpret_cast<Unk_CastFilter*>(job->hitBuffer + size_t(n) * capacity);
    job->field_60 = reinterpret_cast<void*>((uintptr_t(job->filters + n) + 15) & ~uintptr_t(15));
}

// @func 0x00935c70 sym=_ZN13Unk_958RayJob4OpenEjjjjPvi
void Unk_958RayJob::Open(uint32_t n, uint32_t capacity, uint32_t flags, uint32_t a4,
                         void* buffer, int32_t bytes)
{
    ICollCastJob::Open(n, capacity, flags, a4, buffer, bytes);
    if (!field_50) {
        field_44 &= ~0x200u;
        rays = nullptr;
        hitBuffer = nullptr;
        return;
    }
    rays = static_cast<Unk_958Ray*>(m_pTempCastMemory);
    SetBuffers(this, n, capacity);
    SetDefaultFilter(filters[0], DefaultMask(field_44));
    if (!(field_44 & 0x200))
        sub_0935dc0(reinterpret_cast<Unk_CastJob*>(this));
    rays[0].field_20 = reinterpret_cast<const uint8_t*>(&g_16982c0)[0x5ed];
    rays[0].capacity = capacity;
}

void sub_0935c70(Unk_CastJob* job, int32_t n, int32_t capacity, int32_t flags,
                 int32_t a4, void* buffer, int32_t bytes)
{
    RayJob(job)->Unk_958RayJob::Open(n, capacity, flags, a4, buffer, bytes);
}

// @func 0x00935e10
void sub_0935e10(Unk_CastJob* job)
{
    auto* r = RayJob(job);
    for (uint32_t i = 0; i < r->field_50; ++i)
        r->rays[i].count = 0;
}

// @func 0x00935e50
void sub_0935e50(Unk_CastJob* job, const char* file, int32_t line, const char* func, int32_t count)
{
    auto* r = RayJob(job);
    if (count) r->field_50 = count;
    r->field_98 = file;
    r->field_a0 = func;
    r->field_a8 = line;
    if (sub_08e4250()) {
        if (r->field_50) sub_097d920(job);
    } else {
        sub_0935e10(job);
    }
    r->field_44 |= 0x200000;
}

void Unk_958RayJob::vf_18(const char* file, int32_t line, const char* func, int32_t count)
{
    sub_0935e50(reinterpret_cast<Unk_CastJob*>(this), file, line, func, count);
}

static inline void CompleteCast(ICollCastJob* job, bool sphere)
{
    if ((job->field_44 & 0x80000) && job->sub_0927ef0())
        job->sub_0928430();
    if (g_16d8b98 && job->field_94 == g_16d8b98) {
        sub_0c84610(5);
        sub_0c84640(sphere ? "HAVOK Selected Job (S): %u:%s\n" : "HAVOK Selected Job (R): %u:%s\n",
                    job->field_a8, job->field_a0);
        g_16d8ba4 = 1;
    }
    if (g_1525c90[sphere ? 0x18 : 0x14] || (g_16d8b98 && job->field_94 == g_16d8b98)
        || (job->field_44 & 0x400)) {
        const Unk_Vec4 a(_mm_setr_ps(1, 0, 0, 0.33f));
        const Unk_Vec4 b(_mm_setr_ps(0.5f, 0.5f, 0.5f, 0.33f));
        job->vf_30(0, -1, 0x7fffffff, &a, &b);
    }
}

// @func 0x00935ec0 sym=_ZN13Unk_958RayJob5vf_48Ev
void Unk_958RayJob::vf_48() { CompleteCast(this, false); }

// @func 0x00936f00 sym=_ZN16Unk_958SphereJobC1Ev
Unk_958SphereJob::Unk_958SphereJob() : spheres(nullptr), hitBuffer(nullptr)
{
    field_44 = (field_44 & ~0x70000u) | 0x20000;
}

void sub_0936f00(Unk_CastJob* job) { new(job) Unk_958SphereJob; }

// @func 0x00936f40 sym=_ZN16Unk_958SphereJob5vf_00Ev
void Unk_958SphereJob::vf_00()
{
    spheres = nullptr;
    hitBuffer = nullptr;
    field_44 = (field_44 & ~0x70000u) | 0x20000;
    ICollCastJob::vf_00();
}

// @func 0x00936f70
uint32_t sub_0936f70(uint32_t count)
{
    const uint32_t n = count / 8;
    return n * 8 < count ? n + 1 : n;
}

// @func 0x00936f90
uint32_t sub_0936f90(Unk_CastJob*, uint32_t count, int32_t hits, uint32_t)
{
    // Q14: one term per array, as in 0x935c40.
    return count * 0x50 * hits + count * 0x50 + count * 0x20 + sub_0936f70(count) * 16 + 0x30;
}

uint32_t Unk_958SphereJob::vf_08(uint32_t n, uint32_t hits)
{
    return sub_0936f90(nullptr, n, hits, 0);
}

// @func 0x00936fc0 sym=_ZN16Unk_958SphereJob4OpenEjjjjPvi
void Unk_958SphereJob::Open(uint32_t n, uint32_t capacity, uint32_t flags, uint32_t a4,
                            void* buffer, int32_t bytes)
{
    ICollCastJob::Open(n, capacity, flags, a4, buffer, bytes);
    if (!field_50) {
        field_44 &= ~0x200u;
        m_pTempCastMemory = field_60 = field_68 = nullptr;
        spheres = nullptr;
        hitBuffer = nullptr;
        return;
    }
    spheres = static_cast<Unk_958Sphere*>(m_pTempCastMemory);
    SetBuffers(this, n, capacity);
    __builtin_memset(spheres, 0, size_t(n) * sizeof(*spheres));
    spheres[0].capacity = capacity;
    const uint64_t mask = DefaultMask(field_44);
    for (uint32_t i = 0; i < n; ++i) {
        spheres[i].from = _mm_setr_ps(0, 0, 0, 1);
        SetDefaultFilter(filters[i], mask);
    }
}

void sub_0936fc0(Unk_CastJob* job, uint32_t count, int32_t capacity, uint32_t flags,
                 int32_t a4, void* buffer, uint32_t bytes)
{
    SphereJob(job)->Unk_958SphereJob::Open(count, capacity, flags, a4, buffer, bytes);
}

// @func 0x009370e0
void sub_09370e0(Unk_CastJob* job, const char* file, int32_t line, const char* func, uint32_t count)
{
    auto* s = SphereJob(job);
    if (count) s->field_50 = count;
    s->field_98 = file;
    s->field_a0 = func;
    s->field_a8 = line;
    if (sub_08e4250() && s->field_50)
        sub_097af40(job);
    s->field_44 |= 0x200000;
}

void Unk_958SphereJob::vf_18(const char* file, int32_t line, const char* func, int32_t count)
{
    sub_09370e0(reinterpret_cast<Unk_CastJob*>(this), file, line, func, count);
}

// @func 0x00937130 sym=_ZN16Unk_958SphereJob5vf_48Ev
void Unk_958SphereJob::vf_48() { CompleteCast(this, true); }

// @func 0x00938160 sym=_ZN13Unk_958RayJobD0Ev
Unk_958RayJob::~Unk_958RayJob() {}

// @func 0x00938180 sym=_ZN16Unk_958SphereJobD1Ev
// @func 0x00938190 sym=_ZN16Unk_958SphereJobD0Ev
Unk_958SphereJob::~Unk_958SphereJob() {}

#include "unk/game-object.h"
#include "unk/process-handle.h"

struct Unk_958Visitor;
struct Unk_958BroadPhase {
    struct Table {
        void* pad_00[18];
        void (*bounds)(Unk_958BroadPhase*, __m128*, __m128*);
        void* pad_98[2];
        void (*query)(Unk_958BroadPhase*, const Unk_Aabb*, Unk_958Visitor*);
    };
    const Table* table;
};

static inline Unk_958BroadPhase* BroadPhase(const Unk_HkWorld* world)
{
    Unk_958BroadPhase* bp;
    __builtin_memcpy(&bp, reinterpret_cast<const uint8_t*>(world) + 0x88, sizeof(bp));
    return bp;
}

static inline void ClipRay(Unk_958Ray& ray)
{
    if (!g_16982c0.m_pWorld) return;
    auto* bp = BroadPhase(g_16982c0.m_pWorld);
    if (!bp) return;
    Unk_Aabb box;
    bp->table->bounds(bp, &box.min.m, &box.max.m);
    Unk_Vec4 start(ray.from), end(ray.to);
    sub_0c6d7c0(box, &start, &end);
    ray.from = start.m;
    ray.to = end.m;
}

// @func 0x00935fd0
void sub_0935fd0(Unk_CastJob* job, int32_t i, const Unk_Vec4* start, const Unk_Vec4* end)
{
    auto& ray = RayJob(job)->rays[uint32_t(i)];
    ray.from = start->m;
    ray.to = end->m;
    ClipRay(ray);
}

// @func 0x00936090
void sub_0936090(Unk_CastJob* job, int32_t i, const Unk_Vec4* start, const Unk_Vec4* dir, float length)
{
    auto& ray = RayJob(job)->rays[uint32_t(i)];
    const __m128 end = _mm_add_ps(start->m, _mm_mul_ps(_mm_set1_ps(length), dir->m));
    ray.from = start->m;
    ray.to = end;
    ClipRay(ray);
}

static inline uint32_t IgnoreId(Unk_ProcessHandleRec* rec, uint32_t id)
{
    Process* p = Unk_ProcessFromHandleNoMark(rec, id);
    return p ? sub_07e53d0(static_cast<NdGameObject*>(p)) : 0;
}

static inline void WriteFilter(Unk_CastFilter& out, uint64_t layers, uint64_t mask,
                               const Unk_ProcessHandle* ignore)
{
    const uint32_t id = IgnoreId(ignore->m_pRec, ignore->m_id);
    __builtin_memcpy(out.field_00.b, &layers, 8);
    __builtin_memcpy(out.field_00.b + 8, &mask, 8);
    out.field_10 = id;
    out.field_18 = 0;
}

static inline void WriteFilter(Unk_CastFilter& out, const Unk_ProbeFilter28* in)
{
    Unk_Raw16 masks;
    __builtin_memcpy(&masks, in, sizeof(masks));
    const uint32_t id = IgnoreId(static_cast<Unk_ProcessHandleRec*>(in->field_10), in->field_18);
    out.field_00 = masks;
    out.field_10 = id;
    out.field_18 = uint32_t(in->field_20);
}

// @func 0x00936160
void sub_0936160(Unk_CastJob* job, uint64_t layers, uint64_t mask, const void* ignore)
{
    auto* r = RayJob(job);
    const uint32_t n = r->field_44 & 0x200 ? 1 : r->field_50;
    for (uint32_t i = 0; i < n; ++i)
        WriteFilter(r->filters[i], layers, mask, static_cast<const Unk_ProcessHandle*>(ignore));
}

// @func 0x00936310
void sub_0936310(Unk_CastJob* job, int32_t i, uint64_t layers, uint64_t mask, const void* ignore)
{
    WriteFilter(RayJob(job)->filters[uint32_t(i)], layers, mask,
                static_cast<const Unk_ProcessHandle*>(ignore));
}

// @func 0x009363c0
void sub_09363c0(Unk_CastJob* job, const Unk_ProbeFilter28* in)
{
    auto* r = RayJob(job);
    const uint32_t n = r->field_44 & 0x200 ? 1 : r->field_50;
    for (uint32_t i = 0; i < n; ++i)
        WriteFilter(r->filters[i], in);
}

// @func 0x00936570
void sub_0936570(Unk_CastJob* job, int32_t i, const void* in)
{
    WriteFilter(RayJob(job)->filters[uint32_t(i)], static_cast<const Unk_ProbeFilter28*>(in));
}

// @func 0x00936c50
void sub_0936c50(Unk_CastJob* job, const Unk_Vec4* start, const Unk_Vec4* end,
                 const Unk_ProbeFilter28* filter, int32_t flags)
{
    auto* r = RayJob(job);
    r->Open(1, 1, flags, 0, nullptr, 0);
    sub_0935fd0(job, 0, start, end);
    WriteFilter(r->filters[0], filter);
    r->vf_18("", 0, "", 0);
}

// @func 0x00936e10
Unk_Vec4 sub_0936e10(Unk_CastJob* job)
{
    RayJob(job)->sub_0927f80();
    return sub_0935fa0(job) ? Fraction(Ray(job, 0), 0) : _mm_set1_ps(-1.0f);
}

// @func 0x00936e70
Unk_Vec4 sub_0936e70(Unk_CastJob* job)
{
    Unk_Vec4 result = sub_0936e10(job);
    RayJob(job)->vf_20();
    return result;
}

// @func 0x009372e0
void sub_09372e0(Unk_CastJob* job, uint64_t layers, uint64_t mask, const Unk_ProcessHandle* ignore)
{
    auto* s = SphereJob(job);
    const uint32_t count = s->field_50;
    for (uint32_t i = 0; i < count; ++i)
        WriteFilter(s->filters[i], layers, mask, ignore);
}

// @func 0x009373f0
void sub_09373f0(Unk_CastJob* job, int32_t i, uint64_t layers, uint64_t mask, const Unk_ProcessHandle* ignore)
{
    WriteFilter(SphereJob(job)->filters[uint32_t(i)], layers, mask, ignore);
}

// @func 0x009374a0
void sub_09374a0(Unk_CastJob* job, const void* in)
{
    auto* s = SphereJob(job);
    const uint32_t count = s->field_50;
    for (uint32_t i = 0; i < count; ++i)
        WriteFilter(s->filters[i], static_cast<const Unk_ProbeFilter28*>(in));
}

// @func 0x009375a0
void sub_09375a0(Unk_CastJob* job, int32_t i, const void* in)
{
    WriteFilter(SphereJob(job)->filters[uint32_t(i)], static_cast<const Unk_ProbeFilter28*>(in));
}

// @func 0x00937e40
void sub_0937e40(Unk_CastJob* job, const Unk_Vec4* start, const Unk_Vec4* end,
                 const Unk_ProbeFilter28* filter, uint32_t flags, float radius)
{
    auto* s = SphereJob(job);
    s->Open(1, 1, flags, 0, nullptr, 0);
    s->spheres[0].to = end->m;
    s->spheres[0].from = _mm_blend_ps(start->m, _mm_set1_ps(radius), 8);
    WriteFilter(s->filters[0], filter);
    s->vf_18("", 0, "", 0);
}

// @func 0x00937f80
Unk_Vec4 sub_0937f80(Unk_CastJob* job)
{
    SphereJob(job)->sub_0927f80();
    if (sub_0937210(job) && Sphere(job, 0).count)
        return SphereFraction(Sphere(job, 0).hits[0]);
    return _mm_set1_ps(-1.0f);
}

// @func 0x00937fe0
Unk_Vec4 sub_0937fe0(Unk_CastJob* job)
{
    Unk_Vec4 result = sub_0937f80(job);
    SphereJob(job)->vf_20();
    return result;
}

struct Unk_958Visitor {
    virtual ~Unk_958Visitor();
    virtual float vf_10(const uint8_t* child);
    Unk_958Receiver* receiver;
    Unk_CastCollisionFilter* filter;
};

// @func 0x00938080
void sub_0938080(const Unk_Vec4* lo, const Unk_Vec4* hi, Unk_958Receiver* receiver, uint64_t mask)
{
    const Unk_Vec4 vLo = *lo;
    const Unk_Vec4 vHi = *hi;
    const Unk_Aabb bounds = {vLo, vHi};
    sub_08e4320();
    auto* world = g_16982c0.m_pWorld;
    Unk_CastCollisionFilter filter;
    filter.m_params.field_00 = mask;
    filter.m_params.field_08 = 0;
    filter.m_params.field_10 = 0;
    filter.m_params.field_18 = 0;
    Unk_958Visitor visitor;
    visitor.receiver = receiver;
    visitor.filter = &filter;
    receiver->filter = &filter;
    auto* bp = BroadPhase(world);
    bp->table->query(bp, &bounds, &visitor);
    sub_08e43c0();
    // The original leaves the receiver's borrowed pointer in place.
}

// @func 0x00938150 sym=_ZN14Unk_958VisitorD1Ev
// @func 0x009381b0 sym=_ZN14Unk_958VisitorD0Ev
Unk_958Visitor::~Unk_958Visitor() {}

// @func 0x009381c0
float Unk_958Visitor::vf_10(const uint8_t* child)
{
    if (child && child[4] == 1) {
        const auto* c = reinterpret_cast<const Unk_HkCollidable*>(child - 0x24);
        if (filter->sub_0a6ba20(c->m_filterInfo)) {
            if (auto* body = c->GetRigidBody())
                receiver->vf_00(body);
        }
    }
    return 1.0f;
}

#include "unk/assert.h"
#include "unk/particle-ngen.h"
#include <stdio.h>
// File-local: the original addresses it directly (mov [rip+g]), not through the GOT.
static Unk_958Client* g_15209f0;
static uint32_t g_15209e8;
#define CAST_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-collision-cast.cpp"

struct Unk_958Client {
    int32_t m_client;
    uint8_t pad_04[20];
};

// @func 0x009357a0
void SetClientInfoArray(uint32_t clientCount, Unk_958Client* aClientInfo)
{
    RECON_ASSERT(clientCount >= 24, "clientCount >= ICollCastJob::kClientCount", CAST_FILE, "SetClientInfoArray", 129);
    RECON_ASSERT(clientCount <= 30, "clientCount <= ICollCastJob::kMaxClientCount", CAST_FILE, "SetClientInfoArray", 130);
    RECON_ASSERT(aClientInfo, "aClientInfo != NULL", CAST_FILE, "SetClientInfoArray", 131);
    g_15209e8 = clientCount;
    g_15209f0 = aClientInfo;
}

// @func 0x00935870
Unk_958Client* GetClientInfo(int32_t client)
{
    RECON_ASSERTF(client >= 0 && uint32_t(client) < g_15209e8, "client >= 0 && client < s_clientCount",
                  CAST_FILE, "GetClientInfo", 140, "client = %d", client);
    RECON_ASSERTF(g_15209f0[client].m_client == client, "s_pClientInfo[client].m_client == client",
                  CAST_FILE, "GetClientInfo", 141, "s_pClientInfo[client].m_client == %d, client == %d",
                  g_15209f0[client].m_client, client);
    return &g_15209f0[client];
}

static inline bool Inside(const Unk_Aabb& box, __m128 p)
{
    return (_mm_movemask_ps(_mm_cmple_ps(box.min.m, p)) & 7) == 7 &&
           (_mm_movemask_ps(_mm_cmple_ps(p, box.max.m)) & 7) == 7;
}

// @func 0x00935980
void sub_0935980(Unk_958Sphere* s)
{
    if (!g_16982c0.m_pWorld) return;
    auto* bp = BroadPhase(g_16982c0.m_pWorld);
    if (!bp) return;
    Unk_Aabb box;
    bp->table->bounds(bp, &box.min.m, &box.max.m);
    const __m128 inset = _mm_mul_ps(_mm_permute_ps(s->from, 0xff), _mm_set1_ps(-1.05f));
    box.min.m = _mm_sub_ps(box.min.m, inset);
    box.max.m = _mm_add_ps(inset, box.max.m);
    Unk_Vec4 start(s->from), end(s->to);
    if (!Inside(box, start.m) || !Inside(box, end.m)) {
        sub_0c6d7c0(box, &start, &end);
        s->from = _mm_blend_ps(start.m, s->from, 8);
        s->to = end.m;
    }
}

// @func 0x00935a80
void sub_0935a80(const void*, uint32_t info, uint64_t bits)
{
    // UNRESOLVED: first argument unused. The formatted text remains on the stack.
    char names[256], text[512];
    const uint32_t layer = info & 63;
    sub_08eb290(&bits, names, 256);
    snprintf(text, 511, "0x%08X\nl=%u (%s)\ns=%u b=%u i=%u\np=0x%016llX(%s)",
             info, layer, sub_08dbac0(layer, false), info >> 20, (info >> 6) & 127,
             (info >> 13) & 127, (unsigned long long)bits, names);
}

// @func 0x00935b40
uint32_t sub_0935b40(const Unk_ProcessHandle* ignore)
{
    return IgnoreId(ignore->m_pRec, ignore->m_id);
}

// UNRESOLVED: both are single returns without direct callers or known arguments.
// @func 0x00936ee0
void sub_0936ee0() {}

// @func 0x00938060
void sub_0938060() {}
