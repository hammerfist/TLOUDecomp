// shared/src/gamelib/ndphys/cloth-body-simulate.cpp (TU 952).
#include <string.h>
#include <math.h>
#include <x86intrin.h>
#include "unk/msg.h"
#include "unk/assert.h"
#include "unk/startup.h"
#include "unk/process.h"
#include "unk/render.h"
#include "unk/ndlib-fx.h"
#include "unk/ndphys.h"

#define CS_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/cloth-body-simulate.cpp"

template<class T> static inline T& Field(void* base, U32 offset)
{
    return *reinterpret_cast<T*>(static_cast<U8*>(base) + offset);
}
template<class T> static inline const T& Field(const void* base, U32 offset)
{
    return *reinterpret_cast<const T*>(static_cast<const U8*>(base) + offset);
}

static inline __m128* Positions(Unk_ClothBody* body) { return Field<__m128*>(body, 0xf0); }
static inline __m128* Velocities(Unk_ClothBody* body) { return Field<__m128*>(body, 0xf8); }
static inline U32 Count(Unk_ClothBody* body) { return Field<U32>(body, 0x174); }
static inline bool UseCompute(Unk_ClothBody* body) { return Field<U8>(body, 0x522) != 0; }

static inline void Bind(Unk_ClothBody* body, U32 shader)
{
    void** context = &Field<void*>(body, 0x530);
    SetCsShader(context, Field<void**>(g_1a75f30, shader));
    sub_0b2c120(context, 0, 3, &Field<void*>(body, 0x8e0));
    sub_0b2c1f0(context, 0, 20, &Field<void*>(body, 0x8f8));
    sub_0b2c2c0(context, 0, 11, &Field<void*>(body, 0x998));
}

static inline void Dispatch(Unk_ClothBody* body, U32 shader, U32 groups)
{
    Bind(body, shader);
    void** context = &Field<void*>(body, 0x530);
    U32* label = NULL;
    sub_0b2c400(context, groups, 1, 1, &label);
    sub_0b2c610(context, label, 1);
}

static inline __m128 Transform(const __m128* m, __m128 v)
{
    return m[3] + (m[2] * _mm_permute_ps(v, 0xaa)
                 + (m[0] * _mm_permute_ps(v, 0) + m[1] * _mm_permute_ps(v, 0x55)));
}
static inline __m128 Reciprocal(__m128 v)
{
    __m128 r = _mm_rcp_ps(v);
    return r + r * (_mm_setzero_ps() - (v * r + _mm_set1_ps(-1.f)));
}

// @func 0x0092a7a0
void sub_092a7a0(Unk_ClothBody* body)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x320, Field<U32>(body, 0x178)); // AddLocalSpaceVelocity
        return;
    }
    const auto* m = &Field<__m128>(body, 0x1e0);
    for (U32 i = 0; i < Count(body); ++i)
        Positions(body)[i] = Transform(m, Positions(body)[i]);
}

// @func 0x0092a8e0
void sub_092a8e0(Unk_ClothBody* body)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x328, Field<U32>(body, 0x178)); // SetLocalSpaceVelocity
        return;
    }
    const auto* m = &Field<__m128>(body, 0x1e0);
    __m128 inv = Reciprocal(Field<__m128>(body, 0x2e0));
    for (U32 i = 0; i < Count(body); ++i) {
        __m128& pos = Positions(body)[i];
        __m128 prev = pos;
        pos = Transform(m, prev);
        Velocities(body)[i] += (prev - pos) * inv;
    }
}

// @func 0x0092f820
void sub_092f820(Unk_ClothBody* body)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x358, Field<U32>(body, 0x178)); // UpdatePositionSubframe
        return;
    }
    __m128 dt = Field<__m128>(body, 0x2f0);
    for (U32 i = 0; i < Count(body); ++i)
        Positions(body)[i] += dt * Velocities(body)[i];
}

static inline __m128 Splat(float x) { return _mm_set1_ps(x); }
static inline __m128 Dot3(__m128 a, __m128 b)
{
    __m128 p = a * b;
    return _mm_permute_ps(_mm_permute_ps(p, 0x4e) + (p + _mm_permute_ps(p, 0x39)), 0);
}
static inline __m128 Cross3(__m128 a, __m128 b)
{
    return _mm_permute_ps(a * _mm_permute_ps(b, 9) - b * _mm_permute_ps(a, 9), 9);
}
static inline __m128 InvSqrt(__m128 d)
{
    __m128 r = _mm_rsqrt_ps(d);
    return r + (r * Splat(0.5f)) * (_mm_setzero_ps() - (d * (r * r) + Splat(-1.f)));
}
static inline __m128 Length(__m128 d, __m128 inv)
{
    return _mm_and_ps(d * inv, _mm_cmple_ps(Splat(__FLT_MIN__), d));
}
static inline __m128 Direction(__m128 v, __m128 d, __m128 inv)
{
    return _mm_and_ps(v * inv, _mm_cmplt_ps(Splat(1.e-30f), d));
}

struct Unk_952Spring {
    U16 a, b;
    float field_04, stiffness, field_0c;
};
struct Unk_952Bend {
    U16 c, d, a, b;
    float wa, wb, wc, wd;
    float stiffness, rest;

    __m128 Weighted(const __m128* v) const
    {
        return Splat(wa) * v[a] + Splat(wb) * v[b] + Splat(wc) * v[c] + Splat(wd) * v[d];
    }
    void Distribute(__m128* out, __m128 value) const
    {
        out[a] -= Splat(wa) * value;
        out[b] -= Splat(wb) * value;
        out[c] -= Splat(wc) * value;
        out[d] -= Splat(wd) * value;
    }
};
static inline void* Data(Unk_ClothBody* body) { return Field<void*>(body, 0x150); }
static inline const Unk_952Spring* Springs(Unk_ClothBody* body)
{
    return *Field<Unk_952Spring**>(Data(body), 0x48);
}
static inline const Unk_952Bend* Bends(Unk_ClothBody* body)
{
    return Field<Unk_952Bend*>(Data(body), 0x60);
}

// @func 0x0092cf20
void sub_092cf20(Unk_ClothBody* body, __m128* force)
{
    const auto* springs = Springs(body);
    for (U32 i = 0; i < Count(body); ++i) {
        force[i] = Field<__m128>(body, 0x3f0);
        force[i] -= Field<__m128>(body, 0x3a0) * Velocities(body)[i];
    }
    for (U32 i = 0; i < Field<U32>(body, 0x180); ++i) {
        const auto& s = springs[i];
        __m128 v = Positions(body)[s.b] - Positions(body)[s.a];
        __m128 d = Dot3(v, v), inv = InvSqrt(d);
        __m128 stretch = Length(d, inv) - Splat(Field<float*>(body, 0x100)[i]);
        __m128 f = Direction(v, d, inv) * (Field<__m128>(body, 0x390) * Splat(s.stiffness) * stretch);
        force[s.a] += f;
        force[s.b] -= f;
    }
}

// @func 0x0092d090
void sub_092d090(Unk_ClothBody* body, __m128* force)
{
    auto* pos = Positions(body);
    for (U32 i = 0; i < Field<U16>(Data(body), 0xb2); ++i) {
        const auto& b = Bends(body)[i];
        __m128 normal = Cross3(pos[b.a] - pos[b.b], pos[b.d] - pos[b.c]);
        __m128 d = Dot3(normal, normal);
        __m128 delta = b.Weighted(pos) - Direction(normal, d, InvSqrt(d)) * Splat(b.rest);
        __m128 f = Field<__m128>(body, 0x3b0) * b.Weighted(Velocities(body))
                 + Field<__m128>(body, 0x3c0) * Splat(b.stiffness) * delta;
        b.Distribute(force, f);
    }
}

// @func 0x0092d290
void sub_092d290(Unk_ClothBody* body, const __m128& dt, const __m128* src, __m128* out)
{
    for (U32 i = 0; i < Field<U32>(body, 0x180); ++i) {
        const auto& s = Springs(body)[i];
        __m128 f = (src[s.b] - src[s.a]) * (dt * Field<__m128>(body, 0x390) * Splat(s.stiffness));
        out[s.a] += f;
        out[s.b] -= f;
    }
    for (U32 i = 0; i < Field<U16>(Data(body), 0xb2); ++i) {
        const auto& b = Bends(body)[i];
        __m128 f = Field<__m128>(body, 0x3c0) * Splat(b.stiffness) * dt * b.Weighted(src);
        __m128 a0 = out[b.a], b0 = out[b.b], c0 = out[b.c], d0 = out[b.d];
        out[b.a] = a0 - Splat(b.wa) * f;
        out[b.b] = b0 - Splat(b.wb) * f;
        out[b.c] = c0 - Splat(b.wc) * f;
        out[b.d] = d0 - Splat(b.wd) * f;
    }
}

// @func 0x0092d400
void sub_092d400(Unk_ClothBody* body, const __m128& dt, const __m128* src, __m128* out)
{
    for (U32 i = 0; i < Count(body); ++i)
        out[i] -= Field<__m128>(body, 0x3a0) * src[i] * dt;
    for (U32 i = 0; i < Field<U16>(Data(body), 0xb2); ++i) {
        const auto& b = Bends(body)[i];
        b.Distribute(out, Field<__m128>(body, 0x3b0) * dt * b.Weighted(src));
    }
}

// @func 0x0092cb50
void sub_092cb50(Unk_ClothBody* body, __m128* out)
{
    sub_092cf20(body, out);
    sub_092d090(body, out);
    sub_092d290(body, Field<__m128>(body, 0x2f0), Velocities(body), out);
    for (U32 i = 0; i < Count(body); ++i)
        out[i] = Field<__m128>(body, 0x2f0) * (Splat(Field<float*>(Data(body), 0x50)[i]) * out[i]);
}

// @func 0x0092cd40
void sub_092cd40(Unk_ClothBody* body, const __m128* src, __m128* out)
{
    memset(out, 0, Count(body) * sizeof(__m128));
    __m128 dt = Field<__m128>(body, 0x2f0);
    sub_092d400(body, dt, src, out);
    sub_092d290(body, dt * dt, src, out);
    for (U32 i = 0; i < Count(body); ++i) {
        __m128 w = Splat(Field<float*>(Data(body), 0x50)[i]);
        out[i] = w * src[i] - (w * w) * out[i];
    }
}

static inline float SecondsSince(U64 start)
{
    U64 elapsed = __rdtsc() - start;
    return float(elapsed / g_153d958) + float(elapsed % g_153d958) / float(g_153d958);
}

static inline float SumProducts(const __m128* a, const __m128* b, U32 count)
{
    __m128 sum = _mm_setzero_ps();
    for (U32 i = 0; i < count; ++i)
        sum += a[i] * b[i];
    return sum[2] + (sum[0] + sum[1]);
}

// @func 0x0092c4d0
float sub_092c4d0(Unk_ClothBody* body, __m128* scratch)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x380, 1); // SolveBackwardsEuler
        return 0.f;
    }
    U64 start = __rdtsc();
    U32 n = Count(body);
    float* weights = Field<float*>(Data(body), 0x50);
    __m128* solution = scratch;
    __m128* residual = solution + n;
    __m128* direction = residual + n;
    __m128* product = direction + n;
    memset(scratch, 0, 4 * n * sizeof(__m128));
    sub_092cb50(body, residual);
    sub_092cd40(body, direction, product);
    for (U32 i = 0; i < n; ++i)
        residual[i] -= product[i];

    float previous = 0.f;
    float error = 100.f / float(n);
    for (U32 iter = 0; error > Field<float>(body, 0x3d0) && iter < Field<U32>(body, 0x470); ++iter) {
        float norm = SumProducts(residual, residual, n);
        __m128 beta = Splat(previous == 0.f ? norm * 0.f : norm / previous);
        for (U32 i = 0; i < n; ++i)
            direction[i] = beta * direction[i] + residual[i];
        sub_092cd40(body, direction, product);
        float denom = SumProducts(direction, product, n);
        __m128 alpha = Splat(denom == 0.f ? norm * 0.f : norm / denom);
        for (U32 i = 0; i < n; ++i) {
            residual[i] -= alpha * product[i];
            solution[i] += alpha * direction[i];
        }
        error = norm / float(n);
        previous = norm;
    }
    for (U32 i = 0; i < n; ++i)
        Velocities(body)[i] += Splat(weights[i]) * solution[i];
    Field<float>(body, 0x160) += SecondsSince(start);
    return error;
}

struct Unk_952Triangle { U16 a, b, c; U16 pad[5]; };

// @func 0x0092dbb0
void sub_092dbb0(Unk_ClothBody* body, __m128* normals)
{
    if (UseCompute(body)) {
        Bind(body, 0x338);
        return;
    }
    memset(normals, 0, Count(body) * sizeof(__m128));
    for (U32 i = 0; i < Field<U32>(body, 0x18c); ++i) {
        const auto& t = Field<Unk_952Triangle*>(Field<void*>(Data(body), 0x48), 8)[i];
        auto* p = Positions(body);
        __m128 n = Cross3(p[t.b] - p[t.a], p[t.c] - p[t.a]);
        normals[t.a] += n;
        normals[t.b] += n;
        normals[t.c] += n;
    }
    for (U32 i = 0; i < Count(body); ++i) {
        __m128 n = normals[i] * InvSqrt(Dot3(normals[i], normals[i]));
        auto& v = Velocities(body)[i];
        __m128 speed = _mm_setzero_ps() - Dot3(v, n);
        v += Field<__m128>(body, 0x2f0) * (n * (Field<__m128>(body, 0x310) * speed));
    }
}

static inline __m128 Magnitude(__m128 v)
{
    __m128 d = Dot3(v, v);
    return Length(d, InvSqrt(d));
}
static inline __m128 SafeReciprocal(__m128 v)
{
    return v[0] == 0.f ? _mm_setzero_ps() : Reciprocal(v);
}
static inline __m128 LimitedDelta(__m128 delta, __m128 limit)
{
    return delta * (limit * Reciprocal(_mm_max_ps(Magnitude(delta), limit)));
}
struct Unk_952Anchor { U32 index; float distance; };

// @func 0x0092ddd0
float sub_092ddd0(Unk_ClothBody* body)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x350, Field<U32>(body, 0x178)); // UnstretchLongRangeConstraints
        return 0.f;
    }
    __m128 dt = Field<__m128>(body, 0x2f0);
    __m128* v = Velocities(body);
    __m128* p = Positions(body);
    for (U32 i = 0; i < Count(body); ++i) {
        const auto& anchor = Field<Unk_952Anchor*>(body, 0x108)[i];
        U32 j = anchor.index;
        __m128 diff = (dt * v[i] + p[i]) - (dt * v[j] + p[j]);
        __m128 length = Magnitude(diff);
        __m128 n = diff * SafeReciprocal(length);
        __m128 delta = _mm_setzero_ps() - _mm_max_ps(_mm_setzero_ps(), length - Splat(anchor.distance));
        v[i] += LimitedDelta(n * delta * Reciprocal(dt), Field<__m128>(body, 0x380));
    }
    return 0.f;
}

static int32_t g_16d8f98;

// @func 0x0092e090
float Unstretch(Unk_ClothBody* body, __m128* delta)
{
    if (UseCompute(body)) {
        U32 count = Count(body);
        if (g_16d8f98 < int32_t(count))
            g_16d8f98 = count;
        RECON_ASSERT(count <= 320, "m_constParams.m_numNodes <= kUnstretchThreadCount",
                     CS_FILE, "Unstretch", 0x3c1);
        for (U32 i = 0; i < Field<U32>(body, 0x1cc); ++i) {
            U32 size = Field<U32*>(body, 0x118)[2 * i + 1];
            if (g_16d8f98 < int32_t(size))
                g_16d8f98 = size;
            RECON_ASSERT(size <= 320, "m_pLinkGroupInfo[i].m_size <= kUnstretchThreadCount",
                         CS_FILE, "Unstretch", 0x3c6);
        }
        Dispatch(body, 0x340, 1);
        return 0.f;
    }
    float error = 0.f;
    for (U32 iter = 0; iter < Field<U32>(body, 0x46c); ++iter) {
        const auto* springs = Springs(body);
        auto* weights = Field<float*>(Data(body), 0x50);
        memset(delta, 0, Count(body) * sizeof(__m128));
        error = 0.f;
        __m128 dt = Field<__m128>(body, 0x2f0);
        __m128* p = Positions(body);
        __m128* v = Velocities(body);
        for (U32 i = 0; i < Field<U32>(body, 0x180); ++i) {
            const auto& s = springs[i];
            __m128 a = delta[s.a], b = delta[s.b];
            __m128 diff = ((b + v[s.b]) * dt + p[s.b]) - ((a + v[s.a]) * dt + p[s.a]);
            __m128 len = Magnitude(diff);
            __m128 dir = diff * SafeReciprocal(len);
            __m128 rest = Splat(Field<float*>(body, 0x100)[i]);
            __m128 stretch = len - rest;
            __m128 tol = rest * (Field<__m128>(body, 0x350) * Splat(s.field_0c));
            __m128 absMask = _mm_castsi128_ps(_mm_set1_epi32(0x7fffffff));
            __m128 amount = _mm_max_ps(_mm_setzero_ps(), _mm_and_ps(stretch, absMask) - tol);
            __m128 sign = _mm_or_ps(_mm_and_ps(_mm_cmpge_ps(stretch, _mm_setzero_ps()), Splat(1.f)),
                                    _mm_and_ps(_mm_cmplt_ps(stretch, _mm_setzero_ps()), Splat(-1.f)));
            amount *= sign;
            __m128 wa = Splat(weights[s.a]), wb = Splat(weights[s.b]);
            __m128 scale = SafeReciprocal(wa + wb) * Field<__m128>(body, 0x360);
            __m128 correction = dir * amount;
            delta[s.a] = a + correction * (wa * scale) * Reciprocal(dt);
            delta[s.b] = b + (_mm_setzero_ps() - correction) * (wb * scale) * Reciprocal(dt);
            error += (_mm_and_ps(amount, absMask) * Reciprocal(rest))[0];
        }
        for (U32 i = 0; i < Count(body); ++i)
            v[i] += LimitedDelta(delta[i], Field<__m128>(body, 0x380));
    }
    return error / float(Field<U32>(body, 0x180));
}

struct Unk_952Capsule {
    float radiusA, radiusB;
    int32_t a, b;
};

template<bool interiors> static inline void CollideDiscrete(Unk_ClothBody* body)
{
    void* collider = Field<void*>(body, 0x158);
    U32 count = Field<U32>(collider, 0x64) + Field<U32>(collider, 0x70);
    if (!count)
        return;
    auto* capsules = Field<Unk_952Capsule*>(collider, 0x48);
    auto* current = Field<__m128*>(collider, 0x78);
    auto* previous = Field<__m128*>(collider, 0x88);
    auto* weights = Field<float*>(Data(body), 0x50);
    U32 step = Field<U32>(body, 0x4a0);
    float steps = float(Field<U32>(body, 0x460));
    __m128 begin = Splat(float(step) / steps), end = Splat(float(step + 1) / steps);
    __m128 dt = Field<__m128>(body, 0x2f0), invDt = Reciprocal(dt);
    __m128 zero = _mm_setzero_ps();

    for (U32 j = 0; j < count; ++j) {
        const auto& c = capsules[j];
        __m128 da = current[c.a] - previous[c.a], db = current[c.b] - previous[c.b];
        __m128 a = previous[c.a] + begin * da, b = previous[c.b] + begin * db;
        __m128 va = ((previous[c.a] + end * da) - a) * invDt;
        __m128 vb = ((previous[c.b] + end * db) - b) * invDt;
        __m128 axis = b - a;
        __m128 invLengthSq = SafeReciprocal(Dot3(axis, axis));
        auto sample = [&](__m128 p, __m128 v, float w) {
            __m128 t = _mm_min_ps(_mm_max_ps(Dot3(axis, p - a) * invLengthSq, zero), Splat(1.f));
            __m128 diff = p - (a + axis * t);
            __m128 distance = Magnitude(diff);
            __m128 normal = diff * SafeReciprocal(distance);
            __m128 radius = Splat(c.radiusA) + t * (Splat(c.radiusB) - Splat(c.radiusA));
            __m128 relative = v - (va + t * (vb - va));
            __m128 speed = Dot3(relative, normal);
            __m128 tangent = relative - normal * speed;
            __m128 depth = _mm_max_ps(zero, radius - (distance + speed * dt));
            __m128 weight = Splat(w);
            __m128 mass = SafeReciprocal(weight);
            __m128 impulse = depth * Field<__m128>(body, 0x370) * invDt * mass;
            __m128 friction = (zero - Field<__m128>(body, 0x320)) * impulse
                            * SafeReciprocal(Magnitude(tangent));
            __m128 slide = _mm_max_ps(Splat(-1.f), friction) * mass;
            return weight * (normal * impulse + tangent * slide);
        };
        auto* p = Positions(body);
        auto* v = Velocities(body);
        for (U32 i = 0; i < Count(body); ++i)
            v[i] += sample(p[i], v[i], weights[i]);
        if (!interiors)
            continue;
        int32_t subdivisions = Field<int32_t>(g_1524a70.field_00, 0x2f78);
        for (U32 i = 0; i < Field<U32>(body, 0x180); ++i) {
            const auto& s = Springs(body)[i];
            for (int32_t k = 1; k < subdivisions; ++k) {
                float t = float(k) / float(subdivisions);
                __m128 pos = p[s.a] + Splat(t) * (p[s.b] - p[s.a]);
                __m128 vel = v[s.a] + Splat(t) * (v[s.b] - v[s.a]);
                float weight = (1.f - t) * weights[s.a] + t * weights[s.b];
                __m128 dv = sample(pos, vel, weight);
                v[s.a] += dv;
                v[s.b] += dv;
            }
        }
        for (U32 i = 0; i < Field<U32>(body, 0x18c); ++i) {
            const auto& t = Field<Unk_952Triangle*>(Field<void*>(Data(body), 0x48), 8)[i];
            for (int32_t k = 1; k < subdivisions - 1; ++k) {
                float z = float(k) / float(subdivisions);
                for (int32_t l = 1; l < subdivisions - k; ++l) {
                    float y = (float(l) / float(subdivisions - k)) * (1.f - z);
                    float x = 1.f - y - z;
                    __m128 pos = Splat(x) * p[t.a] + Splat(y) * p[t.b] + Splat(z) * p[t.c];
                    __m128 vel = Splat(x) * v[t.a] + Splat(y) * v[t.b] + Splat(z) * v[t.c];
                    float weight = x * weights[t.a] + y * weights[t.b] + z * weights[t.c];
                    __m128 dv = sample(pos, vel, weight);
                    v[t.a] += dv;
                    v[t.b] += dv;
                    v[t.c] += dv;
                }
            }
        }
    }
}

// @func 0x0092e600
void sub_092e600(Unk_ClothBody* body)
{
    CollideDiscrete<true>(body);
}

// @func 0x0092d550
void sub_092d550(Unk_ClothBody* body)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x348, Field<U32>(body, 0x178)); // CollideVertsDiscrete
        return;
    }
    CollideDiscrete<false>(body);
}

static inline void CollideVertices(Unk_ClothBody* body)
{
    if (g_16e18f0[0x10] && Field<void*>(body, 0x158))
        for (U32 i = 0; i < Field<U32>(body, 0x468); ++i)
            sub_092d550(body);
}

// @func 0x0092c980
float sub_092c980(Unk_ClothBody* body, __m128* scratch)
{
    U64 start = __rdtsc();
    CollideVertices(body);
    if (_mm_movemask_ps(_mm_cmplt_ps(_mm_setzero_ps(), Field<__m128>(body, 0x310))) == 15)
        sub_092dbb0(body, scratch);
    float error = 10000.f;
    for (U32 i = 0; i < Field<U32>(body, 0x464); ++i) {
        if (g_16e18f0[0x1a])
            sub_092ddd0(body);
        error = Unstretch(body, scratch);
        CollideVertices(body);
    }
    Field<float>(body, 0x164) += SecondsSince(start);
    return error;
}

// @func 0x0092c450
void sub_092c450(Unk_ClothBody* body)
{
    ScopedTempAllocator temp("", 0, "");
    auto* scratch = (__m128*)new U8[Count(body) * 64];   // size computed in 32 bits (shl edi, 6)
    bool skip = Field<U8>(body, 0x4f7) != 0;
    sub_092c4d0(body, scratch);
    Field<float>(body, 0x16c) = skip ? 0.f : sub_092c980(body, scratch);
}

struct Unk_952Influence { U16 weight, index; };

static inline void SwizzleSkinMatrix(__m128* m)
{
    __m128 a = m[0], b = m[1], c = m[2];
    m[0] = _mm_setr_ps(a[0], b[1], c[2], a[3]);
    m[1] = _mm_setr_ps(a[1], b[2], c[0], b[3]);
    m[2] = _mm_setr_ps(a[2], b[0], c[1], c[3]);
}
static inline __m128 SkinPoint(__m128 p, const __m128* palette, const Unk_952Influence* joints, U32 count)
{
    __m128 a = _mm_setzero_ps(), b = a, c = a;
    for (U32 j = 0; j < count; ++j) {
        __m128 weight = Splat(float(joints[j].weight) * (1.f / 65535.f));
        const __m128* m = palette + 3 * joints[j].index;
        a += weight * m[0];
        b += weight * m[1];
        c += weight * m[2];
    }
    __m128 t = _mm_setr_ps(a[3], b[3], c[3], p[3]);
    return t + _mm_blend_ps(a, _mm_setzero_ps(), 8) * p
             + _mm_blend_ps(b, _mm_setzero_ps(), 8) * _mm_permute_ps(p, 0xc9)
             + _mm_blend_ps(c, _mm_setzero_ps(), 8) * _mm_permute_ps(p, 0xd2);
}

// @func 0x0092ac00
void sub_092ac00(Unk_ClothBody* body, const void* matrices)
{
    U32 numMatrices = Field<U32>(body, 0x1a4);
    if (!numMatrices)
        return;
    if (UseCompute(body)) {
        Dispatch(body, 0x360, Field<U32>(body, 0x178)); // EdgeGeomSkinVertices
        return;
    }
    auto* palette = Field<__m128*>(body, 0x140);
    memcpy(palette, matrices, numMatrices * 3 * sizeof(__m128));
    for (U32 i = 0; i < numMatrices; ++i)
        SwizzleSkinMatrix(palette + 3 * i);
    const auto* joints = Field<Unk_952Influence*>(Data(body), 0xa8);
    const auto* src = Field<__m128*>(Data(body), 0x40);
    auto* dst = Field<__m128*>(body, 0x138);
    U32 count = Field<U32>(body, 0x1d4);
    for (U32 i = 0; i < Count(body); ++i) {
        dst[i] = SkinPoint(src[i], palette, joints, count);
        joints += count;
    }
}

static inline void LocatorMatrix(const Locator& loc, __m128* m)
{
    __m128 q = loc.m_rot.m;
    __m128 twice = q + q;
    __m128 yzx = _mm_permute_ps(q, 9), zxy = _mm_permute_ps(q, 0x12);
    __m128 w = _mm_permute_ps(twice, 0xff);
    __m128 diag = Splat(1.f) - _mm_permute_ps(q * twice, 9) - _mm_permute_ps(q * twice, 0x12);
    __m128 plus = zxy * twice + yzx * w;
    __m128 minus = yzx * twice - zxy * w;
    __m128 basis[4] = {
        _mm_setr_ps(diag[0], plus[1], minus[2], 0.f),
        _mm_setr_ps(minus[0], diag[1], plus[2], 0.f),
        _mm_setr_ps(plus[0], minus[1], diag[2], 0.f),
        _mm_blend_ps(loc.m_pos.m, Splat(1.f), 8)
    };
    memcpy(m, basis, sizeof(basis));
}
static inline __m128 TransformPoint(const Locator& loc, __m128 p)
{
    __m128 m[4];
    LocatorMatrix(loc, m);
    return Transform(m, p);
}

// @func 0x0092aa70
void sub_092aa70(Unk_ClothBody* body, const void* matrices)
{
    memcpy(Positions(body), Field<void*>(Data(body), 0x40), Count(body) * sizeof(__m128));
    sub_092ac00(body, matrices);
    memcpy(Positions(body), Field<void*>(body, 0x138), Count(body) * sizeof(__m128));
    for (U32 i = 0; i < Count(body); ++i) {
        auto& p = Positions(body)[i];
        p = TransformPoint(sub_08eca80(body), p);
    }
}

static inline U32 NumNodes(Unk_ClothBody* body)
{
    return Field<U16>(Field<void*>(Data(body), 0x48), 0x26);
}

// @func 0x0092af60
void sub_092af60(Unk_ClothBody* body, void* matrices, const __m128* frame, U32 warmup)
{
    memcpy(&Field<__m128>(body, 0x40), frame, 64);
    sub_092aa70(body, matrices);
    memset(Velocities(body), 0, NumNodes(body) * sizeof(__m128));
    for (U32 i = 0; i < 4; ++i)
        Field<__m128>(body, 16 * i) = frame[i];
    memcpy(&Field<__m128>(body, 0x40), frame, 64);
    Field<U8>(body, 0x4f2) = 1;
    Field<__m128>(body, 0xb0) = _mm_setzero_ps();
    Field<__m128>(body, 0x160) = _mm_setzero_ps();
    Field<U32>(body, 0x170) = 0;
    Field<__m128>(body, 0xc0) = _mm_setr_ps(0.f, 0.f, 0.f, 1.f);
    Field<U32>(body, 0x478) = 1;
    Field<U32>(body, 0x47c) = 0;
    Field<U32>(body, 0x510) = 0;
    if (!Field<U8>(body, 0x4f4))
        Field<__m128>(body, 0x80) = _mm_setzero_ps();
    if (void* collider = Field<void*>(body, 0x158)) {
        Field<__m128>(collider, 0) = Field<__m128>(collider, 0x20);
        Field<__m128>(collider, 0x10) = Field<__m128>(collider, 0x30);
        for (U32 offset = 0x88; offset >= 0x80; offset -= 8)
            memcpy(Field<void*>(collider, offset), Field<void*>(collider, 0x78),
                   Field<U32>(collider, 0x60) * sizeof(__m128));
    }
    Field<U32>(body, 0x170) = 0;
    if (!U8(warmup))
        return;
    Field<U8>(body, 0x4f2) = 0;
    float frameTime = Field<float>(g_16e18f0, 0x4c) * 30.f;
    U32 iterations = int32_t(float(Field<U32>(g_16e18f0, 0x11c)) / frameTime);
    if (!iterations)
        return;
    int32_t steps = int32_t(1.f / frameTime);
    for (U32 i = 0; i < iterations; i += steps) {
        ScopedTempAllocator temp("", 0, "");
        __m128 identity[] = {_mm_setr_ps(1,0,0,0), _mm_setr_ps(0,1,0,0),
                            _mm_setr_ps(0,0,1,0), _mm_setr_ps(0,0,0,1)};
        void* transform = const_cast<__m128*>(frame);
        sub_08f2150(body, steps, transform, identity, float(steps) * Field<float>(g_16e18f0, 0x4c));
        __m128 dt = Splat(float(steps) * Field<float>(g_16e18f0, 0x4c));
        // The extra stack arguments (zero vector, g_16e18f0, 0) are unused by 0x8f0870.
        sub_08f0870(body, &dt, steps, matrices, matrices, transform, transform, identity);
        for (U32 j = 0; j < NumNodes(body); ++j)
            Velocities(body)[j] *= Splat(0.5f);
    }
}

static inline void InverseMatrix(__m128* m)
{
    __m128 a = Cross3(m[1], m[2]), b = Cross3(m[2], m[0]), c = Cross3(m[0], m[1]);
    __m128 inv = _mm_blend_ps(Reciprocal(Dot3(m[2], c)), _mm_setzero_ps(), 8);
    __m128 zero = _mm_setzero_ps();
    _MM_TRANSPOSE4_PS(a, b, c, zero);
    __m128 t = _mm_setzero_ps() - m[3];
    m[0] = a * inv;
    m[1] = b * inv;
    m[2] = c * inv;
    m[3] = _mm_setr_ps(0.f, 0.f, 0.f, 1.f) + inv *
        (c * Splat(t[2]) + (a * Splat(t[0]) + b * Splat(t[1])));
}
static inline __m128 Rotate(const __m128* m, __m128 v)
{
    return m[2] * Splat(v[2]) + (m[0] * Splat(v[0]) + m[1] * Splat(v[1]));
}
static inline void BlendSkin(__m128* m, const void* matrices, const Unk_952Influence* joints, U32 count)
{
    m[0] = m[1] = m[2] = _mm_setzero_ps();
    m[3] = _mm_setr_ps(0, 0, 0, 1);
    for (U32 j = 0; j < count; ++j) {
        __m128 w = Splat(float(joints[j].weight) * (1.f / 65535.f));
        const auto* src = static_cast<const __m128*>(matrices) + 3 * joints[j].index;
        for (U32 k = 0; k < 3; ++k)
            m[k] += w * src[k];
    }
    _MM_TRANSPOSE4_PS(m[0], m[1], m[2], m[3]);
}

// @func 0x0092b580
void sub_092b580(Unk_ClothBody* body, const void* current, const void* previous)
{
    if (UseCompute(body))
        return;
    __m128 world[4], invWorld[4];
    LocatorMatrix(sub_08eca80(body), world);
    LocatorMatrix(Field<Locator>(body, 0xd0), invWorld);
    InverseMatrix(invWorld);
    const auto* joints = Field<Unk_952Influence*>(Data(body), 0xa8);
    U32 count = Field<U32>(body, 0x1d4);
    for (U32 i = 0; i < Count(body); ++i) {
        __m128 oldSkin[4], newSkin[4];
        BlendSkin(oldSkin, previous, joints, count);
        BlendSkin(newSkin, current, joints, count);
        InverseMatrix(oldSkin);
        joints += count;
        __m128 p = Positions(body)[i], v = Velocities(body)[i];
        const __m128* transforms[] = {invWorld, oldSkin, newSkin};
        for (const __m128* m : transforms) {
            p = Transform(m, p);
            v = _mm_blend_ps(Rotate(m, v), _mm_setzero_ps(), 8);
        }
        // Only the intermediate directions clear W. Store the final rotation as-is.
        Positions(body)[i] = Transform(world, p);
        Velocities(body)[i] = Rotate(world, v);
    }
}

// @func 0x0092bc80
void sub_092bc80(Unk_ClothBody* body)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x330, Field<U32>(body, 0x19c)); // ApplyWindForce
        return;
    }
    auto* p = Positions(body);
    auto* v = Velocities(body);
    void* mesh = Field<void*>(Data(body), 0x48);
    for (U32 i = 0; i < Field<U16>(mesh, 0x22); ++i) {
        const auto& t = Field<Unk_952Triangle*>(mesh, 8)[i];
        const auto* weights = Field<float*>(Data(body), 0x50);
        __m128 normal = Cross3(p[t.b] - p[t.a], p[t.c] - p[t.a]);
        __m128 avg = (v[t.a] + v[t.b] + v[t.c]) * Splat(0.333333f);
        __m128 rel = Field<__m128>(body, 0x400) - Field<__m128>(body, 0x420) * avg;
        __m128 scale = (Field<__m128>(body, 0x3a0) + Splat(1.f)) *
                       (Dot3(normal, rel) * Splat(10000.f) * Splat(0.2f));
        __m128 dv = Field<__m128>(body, 0x300) * (scale * (normal * InvSqrt(Dot3(normal, normal))));
        v[t.a] += Splat(weights[t.a]) * dv;
        v[t.b] += Splat(weights[t.b]) * dv;
        v[t.c] += Splat(weights[t.c]) * dv;
    }
}

// @func 0x0092bf70
void sub_092bf70(Unk_ClothBody* body)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x368, 1); // RecomputeLinkLengths
        return;
    }
    auto* springs = Springs(body);
    auto* p = Field<__m128*>(body, 0x138);
    auto* lengths = Field<float*>(body, 0x100);
    for (U32 i = 0; i < Field<U32>(body, 0x180); ++i) {
        const auto& s = springs[i];
        lengths[i] = g_16e18f0[0x1c] ? Magnitude(p[s.a] - p[s.b])[0] : s.field_04;
    }
}

// @func 0x0092c140
void sub_092c140(Unk_ClothBody* body)
{
    if (UseCompute(body)) {
        Dispatch(body, 0x370, Field<U32>(body, 0x178)); // ComputeSkinVelocity
        return;
    }
    for (U32 i = 0; i < Count(body); ++i) {
        auto* p = Field<__m128*>(body, 0x138);
        __m128 world = TransformPoint(sub_08eca80(body), p[i]);
        Field<__m128*>(body, 0x130)[i] = Reciprocal(Field<__m128>(body, 0x490)) * (world - Positions(body)[i]);
    }
    if (!Count(body))
        return;
    float threshold = 1.f - Field<float>(g_16e18f0, 0xc0);
    float exponent = Field<float>(g_16e18f0, 0xbc) / float(Field<U32>(body, 0x460));
    float cap = 1.f - Field<float>(body, 0x430);
    for (U32 i = 0; i < Count(body); ++i) {
        float a = 1.f - Field<float*>(Data(body), 0x58)[i];
        if (threshold < a)
            a = 1.f;
        float factor = powf(a < cap ? a : cap, exponent);
        auto& v = Velocities(body)[i];
        __m128 skin = Field<__m128*>(body, 0x130)[i];
        v = skin + Splat(factor) * (v - skin);
    }
}

// @func 0x0092bf40
void sub_092bf40(Unk_ClothBody* body, const void* matrices)
{
    sub_092ac00(body, matrices);
    sub_092bf70(body);
    sub_092c140(body);
}

// @func 0x0092b460
void sub_092b460(Unk_ClothBody* body, void* current, void* previous)
{
    if (previous && Field<U8>(body, 0x4f2))
        sub_092b580(body, current, previous);
    if (_mm_movemask_ps(_mm_cmplt_ps(Splat(1.e-5f), Magnitude(Field<__m128>(body, 0x400)))) == 15)
        sub_092bc80(body);
    __m128 scale = Field<__m128>(body, 0x3e0);
    if (scale[0] != 1.f)
        for (U32 i = 0; i < Count(body); ++i)
            Velocities(body)[i] *= scale;
    sub_092bf40(body, current);
}

struct Unk_952Basis {
    float factors[3][4];
    U16 indices[3], pad[5];
};
struct Unk_952Joint {
    U16 index, triangle;
    float u, v;
    float basis[3][3];
};

static inline __m128 Normalize(__m128 v)
{
    return v * InvSqrt(Dot3(v, v));
}
static inline __m128 Barycentric(const Unk_952Joint& j, __m128 a, __m128 b, __m128 c)
{
    return Splat(j.v) * c + (Splat(j.u) * b + Splat(1.f - j.u - j.v) * a);
}
static inline void* Alloc952(U8*& cursor, U32& remaining, U32 size)
{
    RECON_ASSERT(size <= remaining, "alloc_size <= m_remaining", ".\\gamelib/ndphys/cloth-body.h",
                 "Alloc", 0x2b);
    U8* result = cursor;
    cursor += size;
    remaining -= size;
    return result;
}

// @func 0x0092f930
void OutputJoints(Unk_ClothBody* body, void* matrices, const __m128* bind, void* scratch, U32 bytes)
{
    if (UseCompute(body)) {
        if (!g_16e18f0[4]) {
            Dispatch(body, 0x388, Field<U32>(body, 0x19c));
            Dispatch(body, 0x390, Field<U32>(body, 0x1c0));
            return;
        }
        U32 a = Field<U32>(body, 0x198), b = Field<U32>(body, 0x1bc);
        int32_t n = int32_t(a > b ? a : b);
        U32 shader = n <= 64 ? 0x3b8 : n <= 128 ? 0x3c0 : n <= 256 ? 0x3c8 : 0x3d0;
        RECON_ASSERT(n <= 512, "false", CS_FILE, "OutputJoints", 0x626);
        Bind(body, shader);
        sub_0b2c400(&Field<void*>(body, 0x530), 1, 1, 1, NULL);
        return;
    }
    void* data = Data(body);
    void* mesh = Field<void*>(data, 0x48);
    const auto* triangles = Field<Unk_952Triangle*>(mesh, 8);
    const auto* basis = Field<Unk_952Basis*>(data, 0x98);
    const auto* joints = Field<Unk_952Joint*>(data, 0xa0);
    U32 n = Field<U16>(data, 0xbc);
    U8* cursor = static_cast<U8*>(scratch);
    auto* normal = static_cast<__m128*>(Alloc952(cursor, bytes, 16 * n));
    auto* tangent = static_cast<__m128*>(Alloc952(cursor, bytes, 16 * n));
    auto* bitangent = static_cast<__m128*>(Alloc952(cursor, bytes, 16 * n));
    auto* count = static_cast<U32*>(Alloc952(cursor, bytes, 4 * n));
    memset(normal, 0, 16 * n);
    memset(tangent, 0, 16 * n);
    memset(bitangent, 0, 16 * n);
    memset(count, 0, 4 * n);

    auto* p = Positions(body);
    for (U32 i = 0; i < Field<U16>(mesh, 0x22); ++i) {
        const auto& tri = triangles[i];
        __m128 points[] = {p[tri.a], p[tri.b], p[tri.c]};
        __m128 cross = Cross3(points[1] - points[0], points[2] - points[0]);
        for (U32 k = 0; k < 3; ++k) {
            U32 v = basis[i].indices[k];
            const float* w = basis[i].factors[k];
            __m128 e = points[(k + 1) % 3] - points[k];
            __m128 f = points[(k + 2) % 3] - points[k];
            normal[v] += cross;
            tangent[v] += e * Splat(w[0]) + f * Splat(w[1]);
            bitangent[v] += e * Splat(w[2]) + f * Splat(w[3]);
            ++count[v];
        }
    }
    for (U32 i = 0; i < n; ++i) {
        normal[i] = Normalize(normal[i]);
        __m128 inv = Reciprocal(Splat(float(count[i])));
        tangent[i] *= inv;
        bitangent[i] *= inv;
    }

    auto* output = static_cast<__m128*>(matrices);
    U32 slot = Field<U64>(body, 0x9f0) % 5;
    auto* history = Field<__m128*>(body, 0x4b8 + 8 * slot);
    for (U32 i = 0; i < Field<U16>(data, 0xba); ++i) {
        const auto& j = joints[i];
        const auto& tri = triangles[j.triangle];
        const U16* v = basis[j.triangle].indices;
        __m128 pos = Barycentric(j, p[tri.a], p[tri.b], p[tri.c]);
        __m128 x = Barycentric(j, tangent[v[0]], tangent[v[1]], tangent[v[2]]);
        __m128 y = Barycentric(j, bitangent[v[0]], bitangent[v[1]], bitangent[v[2]]);
        __m128 z = Normalize(Barycentric(j, normal[v[0]], normal[v[1]], normal[v[2]]));
        __m128 world[4], frame[4], result[4];
        for (U32 k = 0; k < 3; ++k)
            world[k] = _mm_blend_ps(Field<__m128>(body, 0x2a0 + k * 16), _mm_setzero_ps(), 8);
        world[3] = _mm_blend_ps(Field<__m128>(body, 0x2d0), Splat(1.f), 8);
        for (U32 k = 0; k < 3; ++k) {
            const float* w = j.basis[k];
            __m128 axis = Normalize(Splat(w[0]) * x + Splat(w[1]) * y + Splat(w[2]) * z);
            frame[k] = world[3] * _mm_setzero_ps() + Rotate(world, axis);
        }
        frame[3] = Transform(world, pos);
        U32 offset = j.index * 3;
        const __m128* src = bind + offset;
        for (U32 k = 0; k < 4; ++k) {
            __m128 col = _mm_setr_ps(src[0][k], src[1][k], src[2][k], 0.f);
            result[k] = frame[3] * Splat(k == 3 ? 1.f : 0.f) + Rotate(frame, col);
        }
        _MM_TRANSPOSE4_PS(result[0], result[1], result[2], result[3]);
        memcpy(output + offset, result, 48);
        memcpy(history + offset, result, 48);
    }
}
