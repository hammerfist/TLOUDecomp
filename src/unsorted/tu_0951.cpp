// TU 951, 0x929d40..0x92a795, 12 functions. No source path string.
// The probe wrappers call the collision job interface from gamelib/ndphys.
// INFERRED: single and batch ray / sphere queries. The single collectors
// return a fraction even when the caller supplied no result buffer. Batch
// collectors instead count hits, refreshing each probe from the job.
#include "unk/game-object.h"
#include "unk/ndphys.h"

static const char* g_16d8f80;
static int32_t g_16d8f88;
static const char* g_16d8f90;

static inline ICollCastJob* Base(Unk_CastJob* job)
{
    return reinterpret_cast<ICollCastJob*>(job);
}

static inline void Kick(Unk_CastJob* job, uint32_t count)
{
    Base(job)->vf_18(g_16d8f80, g_16d8f88, g_16d8f90, count);
}

// @func 0x00929d40
void sub_0929d40(const char* file, int32_t line, const char* func)
{
    g_16d8f80 = file;
    g_16d8f88 = line;
    g_16d8f90 = func;
}

// @func 0x00929d60
void sub_0929d60(Unk_CastJob* job, int32_t i, Unk_CastProbe90* probe)
{
    probe->m_start = sub_09366b0(job, i);
    probe->m_dir.m = _mm_sub_ps(sub_09366d0(job, i).m, probe->m_start.m);
}

// @func 0x00929dc0
void sub_0929dc0(Unk_CastJob* job, int32_t i, Unk_CastProbe90* probe)
{
    probe->m_start = sub_09376d0(job, i);
    probe->m_dir.m = _mm_sub_ps(sub_09376f0(job, i).m, probe->m_start.m);
    probe->m_radius = _mm_cvtss_f32(sub_0937710(job, i));
}

// @func 0x00929e30
void sub_0929e30(Unk_CastJob* job, const Unk_Vec4* start, const Unk_Vec4* dir,
                 const Unk_ProbeFilter28* filter, uint32_t flags, int32_t a4)
{
    Base(job)->Open(1, 1, flags, a4, nullptr, 0);
    sub_0936090(job, 0, start, dir, 1.0f);
    sub_0936570(job, 0, filter);
    Kick(job, 1);
}

// The batch header models +0x60..+0x7f as two vector fields. The 16-byte
// body handle straddles both. Copy byte ranges so the padding after pid
// remains unmodified and the two representations share the same logic.
static_assert(sizeof(Unk_CastProbe90) == 0x90 && offsetof(Unk_CastProbe90, field_30) == 0x30,
              "batch probe");
template<bool Sphere>
static inline void ReadHit(Unk_CastJob* job, uint32_t i, uint8_t* out)
{
    const Unk_ProbeHitObject obj = Sphere ? sub_0937b40(job, i, 0) : sub_0936bc0(job, i, 0);
    Unk_Vec4 point = Sphere ? sub_0937a60(job, i, 0) : sub_0936a50(job, i, 0);
    __builtin_memcpy(out + 0x10, &point.m, 16);
    Unk_Vec4 normal = Sphere ? sub_0937ab0(job, i, 0) : sub_0936ab0(job, i, 0);
    __builtin_memcpy(out + 0x20, &normal.m, 16);
    __builtin_memcpy(out + 0x50, &obj.m_pid, 4);
    __builtin_memcpy(out + 0x48, &obj.m_rec, 8);
    __builtin_memcpy(out + 0x38, &obj.m_hBody, 16);
    uint64_t surface = Sphere ? sub_0937ba0(job, i, 0) : sub_0936970(job, i, 0);
    __builtin_memcpy(out + 0x30, &surface, 8);
    if (Sphere) {
        Unk_Vec4 offset = sub_0937c30(job, i, 0);
        __builtin_memcpy(&point.m, out + 0x10, 16);
        point.m = _mm_add_ps(point.m, offset.m);
        __builtin_memcpy(out + 0x10, &point.m, 16);
    }
}

// @func 0x00929ed0
float sub_0929ed0(Unk_CastJob* job, Unk_951Hit* out)
{
    float t = -1.0f;
    if (sub_0935fa0(job) && (Base(job)->field_44 & (1u << 21))) {
        sub_0927f80(job);
        t = _mm_cvtss_f32(sub_0936870(job, 0, 0).m);
        if (out) {
            out->fraction = t;
            if (t >= 0.0f)
                ReadHit<false>(job, 0, reinterpret_cast<uint8_t*>(out));
        }
    }
    Base(job)->vf_20();
    return t;
}

// @func 0x00929fd0
void sub_0929fd0(Unk_CastJob* job, const Unk_CastProbe90* probes, uint32_t count,
                 const Unk_ProbeFilter28* filter, uint32_t flags, int32_t a4)
{
    Base(job)->Open(count, 1, flags, a4, nullptr, 0);
    for (uint32_t i = 0; i < count; ++i)
        sub_0936090(job, i, &probes[i].m_start, &probes[i].m_dir, 1.0f);
    sub_09363c0(job, filter);
    Kick(job, count);
}

// @func 0x0092a090
uint32_t sub_092a090(Unk_CastJob* job, Unk_CastProbe90* probes, uint32_t count)
{
    uint32_t hits = 0;
    if (sub_0935fa0(job) && (Base(job)->field_44 & (1u << 21))) {
        sub_0927f80(job);
        for (uint32_t i = 0; i < count; ++i) {
            Unk_CastProbe90& p = probes[i];
            p.field_30 = _mm_cvtss_f32(sub_0936870(job, i, 0).m);
            sub_0929d60(job, i, &p);
            if (p.field_30 >= 0.0f) {
                ReadHit<false>(job, i, reinterpret_cast<uint8_t*>(&p) + 0x30);
                ++hits;
            }
        }
    } else {
        for (uint32_t i = 0; i < count; ++i)
            probes[i].field_30 = -1.0f;
    }
    Base(job)->vf_20();
    return hits;
}

// @func 0x0092a240
void sub_092a240(Unk_CastJob* job, const Unk_Vec4* start, const Unk_Vec4* dir, float radius,
                 const Unk_ProbeFilter28* filter, uint32_t flags, int32_t a4)
{
    Base(job)->Open(1, 1, flags, a4, nullptr, 0);
    sub_0937270(job, 0, start, dir, 1.0f);
    sub_09372b0(job, 0, radius);
    sub_09375a0(job, 0, filter);
    Kick(job, 1);
}

// @func 0x0092a2f0
void sub_092a2f0(Unk_CastJob* job, uint32_t a2, const Unk_Vec4* start, const Unk_Vec4* dir,
                 float radius, const Unk_ProbeFilter28* filter, uint32_t flags, int32_t a4)
{
    Base(job)->Open(1, a2, flags, a4, nullptr, 0);
    sub_0937270(job, 0, start, dir, 1.0f);
    sub_09372b0(job, 0, radius);
    sub_09375a0(job, 0, filter);
    Kick(job, 1);
}

// @func 0x0092a3a0
float sub_092a3a0(Unk_CastJob* job, Unk_951Hit* out)
{
    float t = -1.0f;
    if (sub_0937210(job) && (Base(job)->field_44 & (1u << 21))) {
        sub_0927f80(job);
        if (sub_0937810(job, 0, 0))
            t = _mm_cvtss_f32(sub_0937970(job, 0, 0).m);
        if (out) {
            out->fraction = t;
            if (t >= 0.0f)
                ReadHit<true>(job, 0, reinterpret_cast<uint8_t*>(out));
        }
    }
    Base(job)->vf_20();
    return t;
}

// @func 0x0092a4f0
void sub_092a4f0(Unk_CastJob* job, const Unk_CastProbe90* probes, uint32_t count,
                 const Unk_ProbeFilter28* filter, uint32_t flags, int32_t a4)
{
    Base(job)->Open(count, 1, flags, a4, nullptr, 0);
    for (uint32_t i = 0; i < count; ++i) {
        sub_0937270(job, i, &probes[i].m_start, &probes[i].m_dir, 1.0f);
        sub_09372b0(job, i, probes[i].m_radius);
    }
    sub_09374a0(job, filter);
    Kick(job, count);
}

// @func 0x0092a5c0
uint32_t sub_092a5c0(Unk_CastJob* job, Unk_CastProbe90* probes, uint32_t count)
{
    uint32_t hits = 0;
    if (sub_0937210(job) && (Base(job)->field_44 & (1u << 21))) {
        sub_0927f80(job);
        for (uint32_t i = 0; i < count; ++i) {
            Unk_CastProbe90& p = probes[i];
            sub_0929dc0(job, i, &p);
            if (!sub_0937810(job, i, 0)) {
                p.field_30 = -1.0f;
                continue;
            }
            p.field_30 = _mm_cvtss_f32(sub_0937970(job, i, 0).m);
            if (p.field_30 >= 0.0f) {
                ReadHit<true>(job, i, reinterpret_cast<uint8_t*>(&p) + 0x30);
                ++hits;
            }
        }
    } else {
        for (uint32_t i = 0; i < count; ++i)
            probes[i].field_30 = -1.0f;
    }
    Base(job)->vf_20();
    return hits;
}
