// shared/src/gamelib/ndphys/simple-probe.cpp (TU 941, 0x923d00..0x924e9b, 19 functions).
// Reconstruction by o55-gphys-2.  Path from the assert file string.
//
// Helpers that run "simple probes" (a start point, a direction and a radius; 0xa0 bytes with the
// result) through the ray and sphere cast jobs: open the job, set the probes, kick it with the
// source location recorded by sub_0923d00, read the first front-facing hit back; plus segment /
// plane helpers and thin wrappers over the feature edge database (cedgedb.cpp).
//
// Names with image evidence: _SimpleProbeBatched, _SimpleProbe (assert function names).
//
// _SimpleProbe (phys7) uses the sphere job at or above g_152092c. The job must close
// before the scoped allocation is released, but its destructor runs after that release.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // Unk_Vec4, UnkV_*
#include "unk/game-object.h"   // sub_0927f80, sub_0935fa0, sub_0927c10
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/ndlib-util.h"    // sub_0c810b0
#include "unk/ndphys.h"

typedef uint16_t U16;
typedef uint32_t U32;
typedef int32_t  I32;

#define SIMPLE_PROBE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/simple-probe.cpp"

// Source location handed to every kick (set by sub_0923d00 before a probe).
static const char* g_16d8b38;   // file
static I32         g_16d8b40;   // line
static const char* g_16d8b48;   // function

// Sphere job on the stack (0xd0 bytes, as the other cast jobs): constructor sub_0936f00,
// destructor sub_0927c10.  INFERRED wrapper; the original class is UNRESOLVED.
struct Unk_SphereJobLocal
{
    __m128 m_data[0xd0 / 16];

    Unk_SphereJobLocal() { sub_0936f00(Job()); }
    ~Unk_SphereJobLocal() { sub_0927c10(Job()); }
    Unk_CastJob* Job() { return (Unk_CastJob*)m_data; }
};

// x + y + z of a * b (lane 0).
// Q14: the original adds the swapped pair first (UnkV_HSum3P).
static inline float Unk_Dot3f(__m128 a, __m128 b)
{
    return _mm_cvtss_f32(UnkV_HSum3P(_mm_mul_ps(a, b)));
}

// @func 0x00923d00
// Records the source location passed to the next kick.
void sub_0923d00(const char* file, I32 line, const char* func)
{
    g_16d8b38 = file;
    g_16d8b40 = line;
    g_16d8b48 = func;
}

// @func 0x00923d20
// Job flags of a probe set: 0x10 when a probe has a zero direction.
U16 sub_0923d20(const Unk_SimpleProbe* pProbes, U32 count)
{
    for (U32 i = 0; i < count; i++) {
        if (Unk_Dot3f(pProbes[i].m_dir.m, pProbes[i].m_dir.m) == 0.0f)
            return 0x10;
    }
    return 0;
}

// @func 0x00923d80
// Opens a job for count probes (slot +0x10) with the flags of the probe set added.  Same code
// as sub_0923e20; no callers.  UNRESOLVED: what distinguishes the two copies.
void sub_0923d80(Unk_CastJob* pJob, const Unk_SimpleProbe* pProbes, U32 count, I32 a3, U32 flags, I32 a5)
{
    pJob->vf_10(count, a3, (U16)(sub_0923d20(pProbes, count) | flags), a5, 0, 0);
}

// @func 0x00923e20
// Opens a job for count probes (slot +0x10) with the flags of the probe set added.
void sub_0923e20(Unk_CastJob* pJob, const Unk_SimpleProbe* pProbes, U32 count, I32 a3, U32 flags, I32 a5)
{
    pJob->vf_10(count, a3, (U16)(sub_0923d20(pProbes, count) | flags), a5, 0, 0);
}

// @func 0x00923ec0
// Name: _SimpleProbeBatched [string-evidence: assert function name].  Runs count sphere probes
// in a job opened in scoped temp memory (flags of the set | flags | 2), waits and stores the
// first front-facing hit of each probe.
void _SimpleProbeBatched(Unk_SimpleProbe* pProbes, const void* pFilter, U32 count, U32 flags, I32 a4)
{
    if (count == 0)
        return;

    U16 jobFlags = sub_0923d20(pProbes, count) | flags | 2;
    Unk_SphereJobLocal job;
    U32 bytes = sub_0936f90(job.Job(), count, 1, jobFlags);
    RECON_ASSERT(bytes != 0, "bytes != 0", SIMPLE_PROBE_FILE, "_SimpleProbeBatched", 0x84);
    ScopedTempAllocator alloc("", 0, "");
    void* pMemory = sub_0c810b0(bytes, 16);
    RECON_ASSERT(pMemory,
                 "pMemory && \"Out of scoped temp memory for SimpleProbeBatched(sphere) - resorting to regular allocator\"",
                 SIMPLE_PROBE_FILE, "_SimpleProbeBatched", 0x88);
    sub_0936fc0(job.Job(), count, 1, jobFlags, a4, pMemory, bytes);
    for (U32 i = 0; i < count; i++) {
        sub_0937270(job.Job(), i, &pProbes[i].m_start, &pProbes[i].m_dir, 1.0f);
        sub_09372b0(job.Job(), i, pProbes[i].m_radius);
    }
    sub_09374a0(job.Job(), pFilter);
    job.Job()->vf_18(g_16d8b38, g_16d8b40, g_16d8b48, 0);
    sub_09241b0(job.Job(), pProbes, NULL, count);
    sub_0937230(job.Job());
}

// @func 0x00924100
// Sets count sphere probes (start, direction, radius) and the filter of an open job, then
// kicks it.
void sub_0924100(Unk_CastJob* pJob, const Unk_SimpleProbe* pProbes, const void* pFilter, U32 count)
{
    for (U32 i = 0; i < count; i++) {
        sub_0937270(pJob, i, &pProbes[i].m_start, &pProbes[i].m_dir, 1.0f);
        sub_09372b0(pJob, i, pProbes[i].m_radius);
    }
    sub_09374a0(pJob, pFilter);
    pJob->vf_18(g_16d8b38, g_16d8b40, g_16d8b48, 0);
}

// @func 0x009241b0
// Waits for a sphere job and stores, for each of the first min(job probes, count) probes, the
// first hit whose normal does not face along the probe direction (m_fraction -1 without one).
// UNRESOLVED: the third parameter is not read.
void sub_09241b0(Unk_CastJob* pJob, Unk_SimpleProbe* pProbes, const void* pUnused, U32 count)
{
    sub_0927f80(pJob);
    U32 numProbes = pJob->m_numProbes > count ? count : pJob->m_numProbes;
    for (U32 i = 0; i < numProbes; i++) {
        pProbes[i].m_fraction = -1.0f;
        U32 numHits = sub_09377f0(pJob, i);
        for (U32 j = 0; j < numHits; j++) {
            Unk_Vec4 normal = sub_0937ab0(pJob, i, j);
            if (Unk_Dot3f(normal.m, pProbes[i].m_dir.m) > 0.0f)
                continue;
            float t = _mm_cvtss_f32(sub_0937970(pJob, i, j).m);
            pProbes[i].m_fraction = t;
            pProbes[i].m_result.m_t = t;
            pProbes[i].m_result.m_surface = sub_0937ba0(pJob, i, j);
            pProbes[i].m_result.m_point = sub_0937e10(pJob, i, j);
            pProbes[i].m_result.m_normal = normal;
            Unk_ProbeHitObject obj = sub_0937b40(pJob, i, j);
            pProbes[i].m_result.m_hPid = obj.m_pid;
            pProbes[i].m_result.m_hRec = obj.m_rec;
            pProbes[i].m_result.m_hBody = obj.m_hBody;
            break;
        }
    }
}

// @func 0x00924380
// Sets sphere probe 0 (start, direction, radius, filter) and kicks the job.
void sub_0924380(Unk_CastJob* pJob, const Unk_Vec4* pStart, const Unk_Vec4* pDir, const void* pFilter, float radius)
{
    sub_0937270(pJob, 0, pStart, pDir, 1.0f);
    sub_09372b0(pJob, 0, radius);
    sub_09375a0(pJob, 0, pFilter);
    pJob->vf_18(g_16d8b38, g_16d8b40, g_16d8b48, 0);
}

// @func 0x00924400
// Result of sphere probe 0 (sub_0924440), then closes the job (slot +0x20).
float sub_0924400(Unk_CastJob* pJob, Unk_Vec4 dir, Unk_ProbeResult* pResult)
{
    float t = sub_0924440(pJob, dir, pResult, 0);
    pJob->vf_20();
    return t;
}

// @func 0x00924440
// Fraction of the first hit of sphere probe 0 whose normal does not face along dir (-1 when the
// job is not valid or nothing qualifies); fills pResult when given.
// UNRESOLVED: the fourth parameter (0 at the only call) is not read.
float sub_0924440(Unk_CastJob* pJob, Unk_Vec4 dir, Unk_ProbeResult* pResult, I32 unused)
{
    if (!sub_0937210(pJob))
        return -1.0f;
    sub_0927f80(pJob);
    U32 numHits = sub_09377f0(pJob, 0);
    for (U32 j = 0; j < numHits; j++) {
        Unk_Vec4 normal = sub_0937ab0(pJob, 0, j);
        if (Unk_Dot3f(normal.m, dir.m) > 0.0f)
            continue;
        float t = _mm_cvtss_f32(sub_0937970(pJob, 0, j).m);
        if (pResult) {
            pResult->m_t = t;
            pResult->m_surface = sub_0937ba0(pJob, 0, j);
            pResult->m_point = sub_0937e10(pJob, 0, j);
            pResult->m_normal = normal;
            Unk_ProbeHitObject obj = sub_0937b40(pJob, 0, j);
            pResult->m_hPid = obj.m_pid;
            pResult->m_hRec = obj.m_rec;
            pResult->m_hBody = obj.m_hBody;
        }
        return t;
    }
    return -1.0f;
}

// @func 0x009245a0
// Sets ray probe 0 from start to start + dir with its filter and kicks the job.
void sub_09245a0(Unk_CastJob* pJob, const Unk_Vec4* pStart, const Unk_Vec4* pDir, const void* pFilter)
{
    Unk_Vec4 end = _mm_add_ps(pStart->m, pDir->m);
    sub_0935fd0(pJob, 0, pStart, &end);
    sub_0936570(pJob, 0, pFilter);
    pJob->vf_18(g_16d8b38, g_16d8b40, g_16d8b48, 0);
}

// @func 0x00924610
// Ray version of sub_0924440: -1 when the job is not valid, dir has zero length or no hit of
// probe 0 has a normal that does not face along dir.
float sub_0924610(Unk_CastJob* pJob, Unk_Vec4 dir, Unk_ProbeResult* pResult)
{
    if (!sub_0935fa0(pJob))
        return -1.0f;
    sub_0927f80(pJob);
    if (_mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(dir.m, dir.m)) /* Q14: swapped-pair add order */) > 0.0f) {
        U32 numHits = sub_09367e0(pJob, 0);
        for (U32 j = 0; j < numHits; j++) {
            Unk_Vec4 normal = sub_0936ab0(pJob, 0, j);
            if (Unk_Dot3f(normal.m, dir.m) > 0.0f)
                continue;
            float t = _mm_cvtss_f32(sub_0936870(pJob, 0, j).m);
            if (pResult) {
                pResult->m_t = t;
                pResult->m_surface = sub_0936970(pJob, 0, j);
                pResult->m_point = sub_0936a50(pJob, 0, j);
                pResult->m_normal = normal;
                Unk_ProbeHitObject obj = sub_0936bc0(pJob, 0, j);
                pResult->m_hPid = obj.m_pid;
                pResult->m_hRec = obj.m_rec;
                pResult->m_hBody = obj.m_hBody;
            }
            return t;
        }
    }
    return -1.0f;
}

// @func 0x009247e0
// Result of ray probe 0 (sub_0924610), then closes the job (slot +0x20).
float sub_09247e0(Unk_CastJob* pJob, Unk_Vec4 dir, Unk_ProbeResult* pResult)
{
    float t = sub_0924610(pJob, dir, pResult);
    pJob->vf_20();
    return t;
}

struct Unk_RayJobLocal
{
    __m128 m_data[0xd0 / 16];

    Unk_RayJobLocal() { sub_0935bc0(Job()); }
    ~Unk_RayJobLocal() { sub_0927c10(Job()); }
    Unk_CastJob* Job() { return (Unk_CastJob*)m_data; }
};

// @func 0x00924820
// UNRESOLVED: a6 and a7 are supplied by callers but unused here.
float _SimpleProbe(const Unk_Vec4* pStart, const Unk_Vec4* pDir, void* pResult, const void* pFilter,
                   float radius, bool a5, I32 a6, float a7)
{
    Unk_ProbeResult* result = static_cast<Unk_ProbeResult*>(pResult);
    if (radius >= g_152092c) {
        U16 flags = Unk_Dot3f(pDir->m, pDir->m) == 0.0f ? 0x12 : 2;
        if (a5)
            flags |= 0x20;
        Unk_SphereJobLocal job;
        U32 bytes = sub_0936f90(job.Job(), 1, 1, flags);
        ScopedTempAllocator alloc("", 0, "");
        void* pMemory = sub_0c810b0(bytes, 16);
        RECON_ASSERT(pMemory,
                     "pMemory && \"Out of scoped temp memory for SimpleProbe(sphere) - resorting to regular allocator\"",
                     SIMPLE_PROBE_FILE, "_SimpleProbe", 0x17d);
        sub_0936fc0(job.Job(), 1, 1, flags, 1, pMemory, bytes);
        sub_0937270(job.Job(), 0, pStart, pDir, 1.0f);
        sub_09372b0(job.Job(), 0, radius);
        sub_09375a0(job.Job(), 0, pFilter);
        job.Job()->vf_18(g_16d8b38, g_16d8b40, g_16d8b48, 0);
        float t = sub_0924440(job.Job(), *pDir, result, 0);
        job.Job()->vf_20();
        return t;
    }

    Unk_RayJobLocal job;
    U32 bytes = sub_0935c40(job.Job(), 1, 1, 2);
    ScopedTempAllocator alloc("", 0, "");
    void* pMemory = sub_0c810b0(bytes, 16);
    RECON_ASSERT(pMemory,
                 "pMemory && \"Out of scoped temp memory for SimpleProbe(ray) - resorting to regular allocator\"",
                 SIMPLE_PROBE_FILE, "_SimpleProbe", 0x18d);
    sub_0935c70(job.Job(), 1, 1, 2, 1, pMemory, bytes);
    Unk_Vec4 end(_mm_add_ps(pStart->m, pDir->m));
    sub_0935fd0(job.Job(), 0, pStart, &end);
    sub_0936570(job.Job(), 0, pFilter);
    job.Job()->vf_18(g_16d8b38, g_16d8b40, g_16d8b48, 0);
    float t = sub_0924610(job.Job(), *pDir, result);
    job.Job()->vf_20();
    return t;
}

// @func 0x00924b40
// Segment p0-p1 against the plane through planePt with normal n (scalar points): t is the
// position of the plane between the end nearer and the end farther along n.  pClamped gets the
// point at t clamped to the segment, pHit the point at t.  Returns t measured from p0.
float sub_0924b40(const Unk_Float3& planePt, const Unk_Float3& n, const Unk_Float3& p0, const Unk_Float3& p1,
                  Unk_Float3* pClamped, Unk_Float3* pHit)
{
    float d = n.x * planePt.x + n.y * planePt.y + n.z * planePt.z;
    float d1 = n.x * p1.x + n.y * p1.y + n.z * p1.z;
    float d0 = n.x * p0.x + n.y * p0.y + n.z * p0.z;
    const Unk_Float3* pLo;
    const Unk_Float3* pHi;
    float dLo, dHi;
    if (d1 > d0) {
        pLo = &p0; dLo = d0;
        pHi = &p1; dHi = d1;
    } else {
        pLo = &p1; dLo = d1;
        pHi = &p0; dHi = d0;
    }
    float range = dHi - dLo;
    float t = (d - dLo) / (range > 1e-6f ? range : 1e-6f);
    if (pClamped) {
        float c = t > 0.0f ? t : 0.0f;
        c = c < 1.0f ? c : 1.0f;
        float u = 1.0f - c;
        pClamped->x = pHi->x * c + pLo->x * u;
        pClamped->y = pHi->y * c + pLo->y * u;
        pClamped->z = pHi->z * c + pLo->z * u;
    }
    float u = 1.0f - t;
    if (pHit) {
        pHit->x = pHi->x * t + pLo->x * u;
        pHit->y = pHi->y * t + pLo->y * u;
        pHit->z = pHi->z * t + pLo->z * u;
    }
    return d1 < d0 ? u : t;
}

// @func 0x00924c90
// Vector version of sub_0924b40 (t splatted, reciprocal with one Newton step).
Unk_Vec4 sub_0924c90(const Unk_Vec4& planePt, const Unk_Vec4& n, const Unk_Vec4& p0, const Unk_Vec4& p1,
                     Unk_Vec4* pClamped, Unk_Vec4* pHit)
{
    __m128 d = UnkV_Dot3(n.m, planePt.m);
    __m128 d0 = UnkV_Dot3(n.m, p0.m);
    __m128 d1 = UnkV_Dot3(n.m, p1.m);
    __m128 lo, hi, dLo, dHi;
    if (UnkV_AllTrue(_mm_cmplt_ps(d0, d1))) {
        lo = p0.m; dLo = d0;
        hi = p1.m; dHi = d1;
    } else {
        lo = p1.m; dLo = d1;
        hi = p0.m; dHi = d0;
    }
    __m128 range = _mm_max_ps(_mm_sub_ps(dHi, dLo), _mm_set1_ps(1e-6f));
    __m128 t = _mm_mul_ps(_mm_sub_ps(d, dLo), UnkV_RecipNR(range));
    Unk_Vec4 result = t;
    if (pClamped) {
        __m128 c = _mm_min_ps(_mm_max_ps(t, _mm_setzero_ps()), _mm_set1_ps(1.0f));
        *pClamped = _mm_add_ps(lo, _mm_mul_ps(_mm_sub_ps(hi, lo), c));
    }
    if (pHit)
        *pHit = _mm_add_ps(lo, _mm_mul_ps(_mm_sub_ps(hi, lo), t));
    if (UnkV_AllTrue(_mm_cmplt_ps(d1, d0)))
        result = _mm_sub_ps(_mm_set1_ps(1.0f), t);
    return result;
}

// @func 0x00924dc0
// Feature query around pos (radius, 4.5 when not positive) through sub_06e4890 with a 0.707
// cosine limit; returns the count written to *pCount.  Parameter roles UNRESOLVED.
U32 sub_0924dc0(const Unk_Vec4* pPos, U32* pCount, void* a2, void* a3, float radius, float a5)
{
    Unk_FeatureSphere sphere;
    sphere.field_10 = _mm_setzero_ps();
    sphere.m_sphere = _mm_blend_ps(pPos->m, _mm_set1_ps(0.0f < radius ? radius : 4.5f), 8);
    Unk_Vec4 cosLimit = _mm_set1_ps(0.707f);
    sub_06e4890(&sphere, pCount, a2, a3, &cosLimit, a5);
    return *pCount;
}

// @func 0x00924e30
// sub_06e6740 with the last two arguments swapped; returns *pCount.  No callers.
U32 sub_0924e30(const Unk_FeatureSphere* pSphere, const void* a1, void* a2, U32* pCount)
{
    sub_06e6740(pSphere, a1, pCount, a2);
    return *pCount;
}

// @func 0x00924e50
// Feature query around pos with the given radius through sub_06e6e20; returns *pCount.
U32 sub_0924e50(const Unk_Vec4* pPos, U32* pCount, void* a2, float radius)
{
    Unk_FeatureSphere sphere;
    sphere.field_10 = _mm_setzero_ps();
    sphere.m_sphere = _mm_blend_ps(pPos->m, _mm_set1_ps(radius), 8);
    sub_06e6e20(&sphere, pPos, pCount, a2);
    return *pCount;
}
