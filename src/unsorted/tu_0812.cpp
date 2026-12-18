// tu_0812.cpp
//
// TU 812, 28 functions, 0x007cedf0 .. 0x007d3894.  Source path unknown (no strings).
//
// What it is (INFERRED from callees): animation-driven movement selection.  The large
// functions score candidate animations against a target frame (callers of
// SelectBestVarTapAnimsSpan / SelectBestVarTapAnimsAngle, ComputePhaseToMatchDistanceCached,
// BoundFrame math, atan2f / acosf / sinf).  Candidates are 0x100-byte records
// (Unk_MoveCandidate below) whose +0xf0 word collects rejection bits.
//
#include "unk/move-candidate.h"
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/process.h"        // U8..U64
#include "unk/bound-frame.h"
#include "unk/simd-vec.h"

inline void* operator new(size_t, void* p) noexcept { return p; }

extern "C" void* memset(void* p, int c, size_t n);

// Candidate animation record, 0x100 bytes [V stride and the fields below].
struct Unk_MoveAnimInfo;
struct Unk_MoveCandidate
{
    U8                 pad_00[0xb0];   // starts with a BoundFrame (0x7d37c0)
    Unk_Vec4           field_b0;       // +0xb0 [V] position compared with a target (0x7d2070)
    U8                 pad_c0[0x10];
    Unk_Vec4           field_d0;       // +0xd0 [V] direction, normalized and dotted in x/z (0x7d2350)
    float              m_distSq;       // +0xe0 [V] squared distance compared with the limits
    float              field_e4;       // +0xe4 [V] compared with the info's [+0x0c, +0x10] range
    const U8*          m_pInfo;        // +0xe8 [V] animation info: +0x0c/+0x10 range, +0x1c flags, +0x30/+0x34 distances
    U32                m_reject;       // +0xf0 [V] 0 = still a candidate; bits 0x4, 0x20, 0x40 set here
    U8                 pad_f4[0xc];
};

// Local prototypes (argument registers [V]).
U32  sub_07cee30(void* a, void* b, void* c, void* d, U32 e, bool f);
void sub_07cf060(void* a, void* c, void* d, U32 r);
U32  sub_07cf200(void* d, U32 r);
bool sub_07d2400(void* a, void* b, Unk_MoveCandidate* pCand, U32 d);

// @func 0x007cedf0
// INFERRED: run the selection (0x7cee30 with f = false), apply it (0x7cf060), finish (0x7cf200).
U32 sub_07cedf0(void* a, void* b, void* c, void* d, U32 e)
{
    const U32 r = sub_07cee30(a, b, c, d, e, false);
    sub_07cf060(a, c, d, r);
    return sub_07cf200(d, r);
}

// @func 0x007cf4a0
U32 sub_07cf4a0(void* a, void* b, void* c, void* d, U32 e)
{
    return sub_07cee30(a, b, c, d, e, true);
}

// @func 0x007d1630
// INFERRED: reject (0x40) candidates outside [ctx+0x8c, ctx+0x90] distance, unless
// +0xe4 lies inside the info's open range.  Only when ctx byte +0xe0 is set and +0xe1 is 0.
void sub_07d1630(const U8* pCtx, Unk_MoveCandidate* pCand, U32 n)
{
    const U16 mode = *(const U16*)(pCtx + 0xe0);
    if (!(U8)mode || mode > 0xff || !n)
        return;
    const float lo = *(const float*)(pCtx + 0x8c) * *(const float*)(pCtx + 0x8c);
    const float hi = *(const float*)(pCtx + 0x90) * *(const float*)(pCtx + 0x90);
    for (; n; n--, pCand++) {
        const U32 rej = pCand->m_reject;
        if (rej)
            continue;
        const float x = pCand->field_e4;
        if (x > *(const float*)(pCand->m_pInfo + 0xc) && *(const float*)(pCand->m_pInfo + 0x10) > x)
            continue;
        const float d = pCand->m_distSq;
        *(U8*)&pCand->m_reject = (U8)((rej & 0xbf) | (((lo > d) | (d > hi)) << 6));
    }
}

// @func 0x007d16c0
// INFERRED: reject (0x4) candidates nearer than info +0x30 or farther than info +0x34
// (negative limits are ignored).
void sub_07d16c0(const void* pCtx, Unk_MoveCandidate* pCand, U32 n)
{
    (void)pCtx;
    for (; n; n--, pCand++) {
        // Q14: Preserve the other rejection bits when setting the distance flag.
        const U32 rej = pCand->m_reject;
        if (rej)
            continue;
        const float a = *(const float*)(pCand->m_pInfo + 0x30);
        if (a >= 0.0f && a * a > pCand->m_distSq) {
            *(U8*)&pCand->m_reject |= 4;
            continue;
        }
        const float b = *(const float*)(pCand->m_pInfo + 0x34);
        if (b >= 0.0f && pCand->m_distSq > b * b)
            *(U8*)&pCand->m_reject |= 4;
    }
}

// @func 0x007d1bc0
// INFERRED: reject (0x20) candidates that fail the 0x7d2400 test (info flag 0x2 skips it).
void sub_07d1bc0(void* a, void* b, Unk_MoveCandidate* pCand, U32 n)
{
    for (; n; n--, pCand++) {
        if (pCand->m_reject || (pCand->m_pInfo[0x1c] & 2))
            continue;
        if (!sub_07d2400(a, b, pCand, 0))
            *(U8*)&pCand->m_reject |= 0x20;
    }
}

// @func 0x007d1c40
// INFERRED: number of candidates not rejected.
U32 sub_07d1c40(const Unk_MoveCandidate* pCand, U32 n)
{
    U32 count = 0;
    if (n) {
        count = n;
        for (; n; n--, pCand++)
            count -= pCand->m_reject != 0;
    }
    return count;
}

// @func 0x007d2070
// INFERRED: reject (0x1) candidates whose position (+0xb0) is within ctx +0x88 of the
// target position (pTarget +0x40) when `inside`, or outside it when !inside.
void sub_07d2070(const U8* pCtx, bool inside, const U8* pTarget, Unk_MoveCandidate* pCand, U32 n)
{
    if (!n)
        return;
    const float r = *(const float*)(pCtx + 0x88);
    const __m128 rSq = UnkV_Splat0(_mm_set_ss(r * r));
    const __m128 target = ((const Unk_Vec4*)(pTarget + 0x40))->m;
    for (; n; n--, pCand++) {
        const U32 rej = pCand->m_reject;
        if (rej)
            continue;
        const __m128 d = _mm_sub_ps(pCand->field_b0.m, target);
        // Q14: dot products add the swapped pair second (vaddps x, t, swapped).
        const bool within = UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3P(d, d), rSq));
        if (within == inside)
            *(U8*)&pCand->m_reject = (U8)(rej | 1);
    }
}

// @func 0x007d22a0
// INFERRED: true when the forward (local z) axis of pLoc's rotation, projected on x/z and
// dotted with the direction at pDir +0x20, exceeds cos(ctx +0x98 degrees).
bool sub_07d22a0(const U8* pCtx, const Locator* pLoc, const U8* pDir)
{
    const float c = cosf(*(const float*)(pCtx + 0x98) * 0.017453292f);
    const __m128 q = pLoc->m_rot.m;
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 qq = _mm_mul_ps(q, q);
    const __m128 xz_wy = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 yz_wx = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 nxxyy = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(qq), UnkV_Splat1(qq)));
    __m128 fwd = _mm_unpackhi_ps(_mm_unpackhi_ps(xz_wy, nxxyy), yz_wx);
    fwd = _mm_add_ps(_mm_add_ps(fwd, fwd), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    const __m128 m = _mm_mul_ps(fwd, ((const Unk_Vec4*)(pDir + 0x20))->m);
    return _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(m), UnkV_Splat2(m))) > c;
}

// @func 0x007d2350
// INFERRED: true when the candidate's direction (+0xd0, normalized, (0,0,1) when
// degenerate) dotted on x/z with ctx +0xc0 reaches the info's limit (+0x2c); a negative
// limit always passes.
bool sub_07d2350(const U8* pCtx, const Unk_MoveCandidate* pCand)
{
    const float lim = *(const float*)(pCand->m_pInfo + 0x2c);
    if (0.0f > lim)
        return true;
    const __m128 v = pCand->field_d0.m;
    // Q14: dot products add the swapped pair second (vaddps x, t, swapped).
    const __m128 dir = UnkV_NormalizeOr(v, UnkV_Dot3P(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    const __m128 m = _mm_mul_ps(dir, ((const Unk_Vec4*)(pCtx + 0xc0))->m);
    return _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(m), UnkV_Splat2(m))) >= lim;
}

// @func 0x007d2ff0
bool sub_07d2ff0()
{
    return true;
}

// @func 0x007d3000
void sub_07d3000()
{
}

// @func 0x007d37c0
// INFERRED: candidate constructor: BoundFrame, then the whole record zeroed.
void sub_07d37c0(Unk_MoveCandidate* p)
{
    new ((void*)p) BoundFrame();
    memset(p, 0, sizeof(*p));
}

// @func 0x007d3810
// INFERRED: constructor of the 0xe4-byte request record used with the candidates:
// frame (second BoundFrame constructor), then defaults (+0x80 = 3, +0x88 constant
// vector (0, 0, FLT_MAX, 0) from the constant pool at 0x1120560, +0x9c = 0.25f).
void sub_07d3810(U8* p)
{
    sub_0a7b8e0((BoundFrame*)p);
    *(U32*)(p + 0x60) = 0;
    *(Unk_Vec4*)(p + 0x70) = _mm_setzero_ps();
    *(U32*)(p + 0x80) = 3;
    *(U32*)(p + 0x84) = 0;
    *(Unk_Vec4*)(p + 0x88) = _mm_setr_ps(0.0f, 0.0f, __FLT_MAX__, 0.0f);
    *(U64*)(p + 0x98) = 0x3e80000000000000ULL;
    *(Unk_Vec4*)(p + 0xa0) = _mm_setzero_ps();
    *(U32*)(p + 0xb0) = 0;
    memset(p + 0xc0, 0, 0x20);
    *(U32*)(p + 0xe0) = 0;
}

// [V] the two assignment loops skip padding at +0xc4 and +0xf4.
static inline void AssignCandidate(Unk_MoveCandidate& dst, const Unk_MoveCandidate& src)
{
    *(BoundFrame*)&dst = *(const BoundFrame*)&src;
    if (&dst != &src) {
        __builtin_memcpy((U8*)&dst + 0x60, (const U8*)&src + 0x60, 0x64);
        __builtin_memcpy((U8*)&dst + 0xd0, (const U8*)&src + 0xd0, 0x24);
    }
}

static inline void CandidateMatrix(Unk_Mat44& m, Unk_Vec4& q, const Unk_MoveCandidate& c)
{
    const Unk_Vec4* rows = (const Unk_Vec4*)(c.pad_00 + 0x80);
    for (U32 j = 0; j < 3; ++j)
        m.row[j].m = _mm_blend_ps(rows[j].m, _mm_setzero_ps(), 8);
    m.row[3].m = _mm_blend_ps(c.field_b0.m, _mm_set1_ps(1.0f), 8);
    sub_0cd1060(&q, m);
}

static inline float FlatLength(__m128 v)
{
    __m128 ss = _mm_mul_ps(v, v);
    return _mm_cvtss_f32(UnkV_SafeSqrt(_mm_add_ps(UnkV_Splat0(ss), UnkV_Splat2(ss))));
}

static inline __m128 MoveForward(__m128 q)
{
    return UnkQ_Rotate(q, _mm_setr_ps(0, 0, 1, 0));
}

template<class T> static const T& MoveAt(const void* ptr, unsigned offset)
{
    return *(const T*)((const U8*)ptr + offset);
}
static Locator MoveRelative(const Locator& parent, const Locator& world)
{
    return Locator(UnkQ_InvRotate(parent.m_rot.m, _mm_sub_ps(world.m_pos.m, parent.m_pos.m)),
                   UnkQ_Mul(UnkQ_Conj(parent.m_rot.m), world.m_rot.m));
}
static Locator MoveWorld(const Locator& parent, const Locator& local)
{
    return Locator(_mm_add_ps(parent.m_pos.m, UnkQ_Rotate(parent.m_rot.m, local.m_pos.m)),
                   UnkQ_Mul(parent.m_rot.m, local.m_rot.m));
}

static __m128 MoveFlatUnit(__m128 v)
{
    v = _mm_blend_ps(v, _mm_setzero_ps(), 2);
    return UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(0,0,1,0));
}
static float MoveAngle(__m128 from, __m128 to)
{
    float dot = _mm_cvtss_f32(UnkV_Dot3(from, to));
    float a = acosf(dot <= 1 ? (dot > -1 ? dot : -1) : 1);
    __m128 side = _mm_permute_ps(_mm_sub_ps(
        _mm_mul_ps(_mm_permute_ps(from, 9), _mm_setr_ps(0,1,0,0)),
        _mm_mul_ps(from, _mm_setr_ps(1,0,0,0))), 9);
    return _mm_movemask_ps(UnkV_Dot3(side, to)) ? -a : a;
}
static __m128 MoveYaw(float radians)
{
    float h = radians * 0.5f;
    __m128 q = _mm_setr_ps(0, sinf(h), 0, cosf(h));
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

static float MoveLength(__m128 v)
{
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
}
static Unk_Vec4 MoveLocal(const Locator& parent, const Unk_Vec4& pos)
{
    return UnkQ_InvRotate(parent.m_rot.m, _mm_sub_ps(pos.m, parent.m_pos.m));
}

struct MoveBlend {
    const Unk_AnimActionBlend* blend;
    float start, span;

    MoveBlend(const Unk_AnimActionBlend* b, const U8* header, float minStart)
        : blend(b), start(0), span(0)
    {
        if (!b || !(b->m_00 >= 0)) {
            blend = nullptr;
            return;
        }
        start = b->m_00 > minStart ? b->m_00 : minStart;
        float duration = MoveAt<float>(header, 0x28) * MoveAt<float>(header, 0x2c);
        float end = start + b->m_04 / duration;
        span = (end <= 1 ? (end >= 0 ? end : 0) : 1) - start;
    }
    Locator sample(const Locator& a, const Locator& b, float phase, float& weight) const
    {
        weight = 0;
        if (!blend)
            return a;
        float x = (phase - start) / span;
        weight = sub_09dbeb0(blend->m_08, x > 0 ? (x < 1 ? x : 1) : 0);
        Unk_Vec4 t(_mm_set1_ps(weight));
        return Locator(_mm_add_ps(a.m_pos.m, _mm_mul_ps(t.m, _mm_sub_ps(b.m_pos.m, a.m_pos.m))),
                       sub_0cd19b0(a.m_rot, b.m_rot, t).m);
    }
};

static void MoveProbe(Unk_NavMeshMove& probe, const Unk_NavMesh* mesh, const Unk_Vec4& start, __m128 step)
{
    probe.m_start = _mm_sub_ps(MoveLocal(mesh->m_locator, start).m, mesh->m_50.m);
    probe.m_move = UnkQ_InvRotate(mesh->m_locator.m_rot.m, step);
    sub_089d1b0(mesh, &probe);
}

static bool MoveIntersects(__m128 sphere, __m128 pos, __m128 delta)
{
    float radius = _mm_cvtss_f32(UnkV_Splat3(sphere));
    if (!(radius > 0))
        return false;
    __m128 v = _mm_sub_ps(sphere, pos);
    __m128 d = UnkV_Dot3(delta, delta);
    if (!(_mm_cvtss_f32(d) < 1.1920929e-7f)) {
        float t = _mm_cvtss_f32(_mm_mul_ps(UnkV_Dot3(delta, v), UnkV_RecipNR(d)));
        float f = t <= 1 ? (t >= 0 ? t : 0) : 1;
        v = _mm_sub_ps(v, _mm_mul_ps(_mm_set1_ps(f), delta));
    }
    return radius >= MoveLength(v);
}

// As in TU543, the antiparallel case uses +Y.
static inline __m128 MoveArc(__m128 from, __m128 to)
{
    __m128 q = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(from, to)));
    if (0.999999f > dot) {
        __m128 c = _mm_sub_ps(_mm_mul_ps(from, _mm_permute_ps(to, 9)), _mm_mul_ps(_mm_permute_ps(from, 9), to));
        __m128 cSq = UnkV_Splat0(UnkV_HSum3(_mm_permute_ps(_mm_mul_ps(c, c), 9)));
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(cSq));
        if (len > 1e-5f) {
            float h = dot * 0.5f;
            float cw2 = h + 0.5f;
            float cw = cw2 <= 0.0f ? 0.0f : sqrtf(cw2);
            float sw2 = 0.5f - h;
            float sw = sw2 <= 0.0f ? 0.0f : sqrtf(sw2);
            __m128 v = _mm_mul_ps(_mm_permute_ps(c, 9), _mm_set1_ps(sw / len));
            __m128 p = _mm_castpd_ps(_mm_blend_pd(_mm_castps_pd(v),
                                                  _mm_castps_pd(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), 2));
            __m128 v4 = _mm_shuffle_ps(p, _mm_shuffle_ps(v, p, 0xf6), 0x84);
            __m128 cwv = _mm_permute_ps(_mm_set_ss(cw), 0x24);
            q = _mm_shuffle_ps(v4, _mm_shuffle_ps(cwv, v4, 0xe7), 0x24);
        } else if (0.0f > dot) {
            q = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        }
    }
    return q;
}

// @func 0x007cee30
U32 sub_07cee30(void* ctx, void* b, void* target, void* d, U32 capacity, bool alternate)
{
    auto* list = (const Unk_CurveDescArray*)b;
    auto* out = (Unk_MoveCandidate*)d;
    if (!list || !list->m_count || !capacity)
        return 0;
    U32 count = 0;
    const U32 n = list->m_count;
    for (U32 i = 0; i < n && count < capacity; ++i) {
        auto* entry = list->m_data + i;
        const U8* info = (const U8*)entry;
        if (!entry || (info[0x1c] & 1) != alternate)
            continue;
        U32 key = *(const U32*)(info + 0x28);
        if (key && key != *(U32*)((U8*)ctx + 0x84))
            continue;
        Unk_MoveCandidate candidate;
        sub_07d37c0(&candidate);
        if (sub_07d1150(ctx, entry, target, &candidate))
            AssignCandidate(out[count++], candidate);
    }
    return count;
}

// @func 0x007cf060
void sub_07cf060(void* a, void* target, void* d, U32 count)
{
    auto* ctx = (const U8*)a;
    auto* candidates = (Unk_MoveCandidate*)d;
    sub_07d1630(ctx, candidates, count);
    sub_07d16c0(ctx, candidates, count);
    sub_07d1720(ctx, candidates, count);
    sub_07d1bc0(a, target, candidates, count);
}

// @func 0x007cf200
U32 sub_07cf200(void* d, U32 n)
{
    auto* candidates = (Unk_MoveCandidate*)d;
    bool keyed = false;
    for (U32 i = 0; i < n; ++i) {
        if (*(const U32*)(candidates[i].m_pInfo + 0x28)) {
            keyed = true;
            break;
        }
    }
    for (U32 i = 0; i < n;) {
        auto& candidate = candidates[i];
        if (candidate.m_reject || (keyed && !*(const U32*)(candidate.m_pInfo + 0x28)))
            AssignCandidate(candidate, candidates[--n]);
        else
            ++i;
    }
    return n;
}

// @func 0x007cf4b0
bool sub_07cf4b0(U8* ctx, const Locator* start, const Unk_9f99e0_Entry* anim, const Unk_CurveDesc* desc, BoundFrame* target, Locator* out, float* phaseOut, Unk_Vec4* velocity)
{
    if (!anim)
        return false;
    const Locator* parent = ((BoundFrame*)ctx)->GetParentSpace();
    Locator world = MoveWorld(*parent, *start);
    Locator goal = target->GetLocatorWs();
    float phase = ctx[0xe2] ? 0.0f : sub_07cf970(ctx, anim, desc, FlatLength(_mm_sub_ps(world.m_pos.m, goal.m_pos.m)));
    bool flip = (MoveAt<U32>(desc, 0x1c) & 0x20) != 0;
    Locator base = MoveRelative(*parent, target->GetLocatorWs());
    Locator current(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
    if (!sub_09d6770(MoveAt<U32>(ctx, 0xb0), anim, &base, 0xeb87513f, flip, &current, phase))
        return false;
    const U8* data = MoveAt<const U8*>(anim, 0x28);
    float step = MoveAt<float>(data, 0x24);
    float next = phase > step ? phase - step : phase + step;
    next = next <= 1.0f ? (next >= 0 ? next : 0) : 1.0f;
    Locator adjacent;
    if (!sub_09d6770(MoveAt<U32>(ctx, 0xb0), anim, &base, 0xeb87513f, flip, &adjacent, next))
        return false;
    if (out)
        *out = current;
    if (phaseOut)
        *phaseOut = phase;
    if (velocity) {
        __m128 delta = phase > next ? _mm_sub_ps(current.m_pos.m, adjacent.m_pos.m)
                                    : _mm_sub_ps(adjacent.m_pos.m, current.m_pos.m);
        data = MoveAt<const U8*>(anim, 0x28);
        float dt = fabsf(next - phase) * MoveAt<float>(data, 0x2c) * MoveAt<float>(data, 0x28);
        velocity->m = dt > 0 ? _mm_mul_ps(delta, UnkV_RecipNR(_mm_set1_ps(dt))) : _mm_setzero_ps();
    }
    return true;
}

// @func 0x007cf970
float sub_07cf970(const U8* ctx, const Unk_9f99e0_Entry* anim, const Unk_CurveDesc* desc, float distance)
{
    if (!desc)
        return -1.0f;
    float phase = g_1644c78.sub_07b1570(*(const U32*)(ctx + 0xb0), *(void* const*)(ctx + 0xa0), desc, distance);
    if (phase >= 0)
        return phase;
    auto clamp = [](float x) { return x <= 1.0f ? (x >= 0 ? x : 0.0f) : 1.0f; };
    return ComputePhaseToMatchDistanceCached(anim, 0xeb87513f, distance, 1.0f,
                                             clamp(desc->m_start), clamp(desc->m_end));
}

// @func 0x007cfa30
Locator sub_07cfa30(U8* ctx, const Unk_9f99e0_Entry* anim, const Unk_CurveDesc* desc, BoundFrame* target)
{
    auto* frame = (BoundFrame*)ctx;
    if (MoveAt<float>(ctx, 0x60) <= 0 || ctx[0xe2])
        return frame->m_loc;

    // Pivot offset is given in the request's local frame.
    __m128 offset = MoveAt<__m128>(ctx, 0x70);
    const __m128 zero = _mm_setzero_ps();
    Unk_Vec4 rot = sub_0c6e230(Unk_Vec4(_mm_sub_ps(zero, offset)), Unk_Vec4(_mm_setr_ps(0,1,0,0)), true);
    Locator pivot = MoveWorld(frame->m_loc, Locator(offset, rot.m));
    Locator world = MoveWorld(*frame->GetParentSpace(), pivot);
    Locator dest = target->GetLocatorWs();
    float distance = FlatLength(_mm_sub_ps(world.m_pos.m, dest.m_pos.m));
    float phase = sub_07cf970(ctx, anim, desc, distance);
    bool flip = (MoveAt<U32>(desc, 0x1c) & 0x20) != 0;
    float step = MoveAt<float>(MoveAt<const U8*>(anim, 0x28), 0x24);
    float next = phase > step ? phase - step : phase + step;
    next = next <= 1 ? (next >= 0 ? next : 0) : 1;
    Locator current, adjacent;
    sub_09d6770(MoveAt<U32>(ctx, 0xb0), anim, &target->m_loc, 0xeb87513f, flip, &current, phase);
    sub_09d6770(MoveAt<U32>(ctx, 0xb0), anim, &target->m_loc, 0xeb87513f, flip, &adjacent, next);
    __m128 delta = phase > step ? _mm_sub_ps(current.m_pos.m, adjacent.m_pos.m)
                                : _mm_sub_ps(adjacent.m_pos.m, current.m_pos.m);

    // Constrain the turn to the left/right limits in the animation descriptor.
    __m128 a = _mm_sub_ps(current.m_pos.m, target->m_loc.m_pos.m);
    __m128 b = _mm_sub_ps(pivot.m_pos.m, target->m_loc.m_pos.m);
    __m128 arc = MoveArc(UnkV_NormalizeOr(a, UnkV_Dot3(a, a), zero),
                        UnkV_NormalizeOr(b, UnkV_Dot3(b, b), zero));
    float angle = 2 * atan2f(MoveLength(arc), _mm_cvtss_f32(UnkV_Splat3(arc)));
    __m128 axis = UnkV_NormalizeOr(arc, UnkV_Dot3(arc, arc), _mm_set_ss(1));
    float limit = MoveAt<float>(desc, _mm_cvtss_f32(UnkV_Splat1(axis)) > 0 ? 8 : 4) * 0.017453292f;
    float h = (angle < limit ? angle : limit) * 0.5f;
    __m128 q = _mm_blend_ps(_mm_mul_ps(axis, _mm_set1_ps(sinf(h))), _mm_set1_ps(cosf(h)), 8);
    q = _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
    BoundFrame adjusted(*target);
    adjusted.m_loc.m_rot = UnkQ_Mul(adjusted.m_loc.m_rot.m, q);
    __m128 v = UnkQ_Rotate(adjusted.m_loc.m_rot.m, UnkQ_InvRotate(target->m_loc.m_rot.m, delta));
    __m128 dir = MoveAt<__m128>(ctx, 0xc0);
    dir = UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), MoveForward(frame->m_loc.m_rot.m));
    Unk_Vec4 yaw = MoveArc(dir, UnkV_NormalizeOr(v, UnkV_Dot3(v, v), dir));
    Unk_Vec4 maxAngle = _mm_set1_ps(MoveAt<float>(ctx, 0x60) * 0.017453292f);
    auto turn = sub_0c6e830(yaw, maxAngle);
    Locator local = MoveRelative(pivot, frame->m_loc);
    pivot.m_rot = UnkQ_Mul(pivot.m_rot.m, turn.m);
    return MoveWorld(pivot, local);
}

// @func 0x007d08a0
bool sub_07d08a0(U8* ctx, const Locator* start, const Unk_CurveDesc* desc, BoundFrame* target, const Locator* sample, const Unk_Vec4* velocity, Locator* out, BoundFrame* adjusted, Unk_Vec4* direction)
{
    const auto* parent = ((BoundFrame*)ctx)->GetParentSpace();
    Locator base = MoveRelative(*parent, target->GetLocatorWs());
    __m128 from = MoveFlatUnit(_mm_sub_ps(sample->m_pos.m, base.m_pos.m));
    __m128 to = MoveFlatUnit(_mm_sub_ps(start->m_pos.m, base.m_pos.m));
    float angle = MoveAngle(from, to);
    float lo = -MoveAt<float>(desc, 4) * 0.017453292f;
    float hi = MoveAt<float>(desc, 8) * 0.017453292f;
    BoundFrame frame(*target);
    if (!ctx[0xe2]) {
        angle = angle <= hi ? (lo <= angle ? angle : lo) : hi;
        __m128 turn = MoveYaw(angle);
        frame.sub_0a7c0a0(Unk_Vec4(UnkQ_Mul(frame.GetLocatorWs().m_rot.m, turn)));
    }
    if (adjusted)
        *adjusted = frame;
    base = MoveRelative(*parent, target->GetLocatorWs());
    Locator next = MoveRelative(*parent, frame.GetLocatorWs());
    if (out)
        *out = MoveWorld(next, MoveRelative(base, *sample));
    if (direction)
        direction->m = UnkQ_Rotate(next.m_rot.m, UnkQ_InvRotate(base.m_rot.m, velocity->m));
    return true;
}

// @func 0x007d1150
bool sub_07d1150(void* a, const Unk_CurveDesc* desc, void* b, Unk_MoveCandidate* out)
{
    auto* ctx = (U8*)a;
    auto* target = (BoundFrame*)b;
    if (!desc || !out)
        return false;
    auto* table = MoveAt<void*>(ctx, 0xa0);
    if (!table)
        return false;
    if (MoveAt<U32>(desc, 0x1c) & 0x40) {
        U32 mask = MoveAt<U32>(desc, ctx[0xe1] ? 0x24 : 0x20);
        if (!ctx[0xe0] || !(mask & (1u << (MoveAt<U32>(ctx, 0x80) & 31))))
            return false;
    }
    float phase = desc->m_start;
    Locator sampled = target->m_loc;
    Locator result = sampled;
    BoundFrame ref(*target);
    Unk_Vec4 velocity(_mm_setzero_ps()), direction(_mm_setzero_ps());
    auto* anim = (const Unk_9f99e0_Entry*)g_1644c78.sub_07b1bd0(MoveAt<U32>(ctx, 0xb0), table, desc);
    if (!anim)
        anim = sub_09f99e0(table, desc->m_animId);
    if (!anim)
        return false;
    const U32 channels[] = {0x76655cc5u, 0xeb87513fu};
    for (U32 channel : channels) {
        float limit = MoveAt<float>(desc, 0x14);
        g_1721c50.TryCacheAnim(anim, channel, desc->m_start, desc->m_end > limit ? desc->m_end : limit);
    }
    Locator start = sub_07cfa30(ctx, anim, desc, target);
    if (!sub_07cf4b0(ctx, &start, anim, desc, target, &sampled, &phase, &velocity))
        return false;
    sub_07d08a0(ctx, &start, desc, target, &sampled, &velocity, &result, &ref, &direction);

    Unk_MoveCandidate c;
    sub_07d37c0(&c);
    *(U32*)c.pad_c0 = MoveAt<U32>(anim, 0x18);
    *(Locator*)(c.pad_00 + 0x60) = start;
    *(BoundFrame*)&c = ref;
    for (int i = 0; i < 3; ++i) {
        __m128 axis = _mm_setr_ps(i == 0, i == 1, i == 2, 0);
        ((__m128*)(c.pad_00 + 0x80))[i] = _mm_blend_ps(UnkQ_Rotate(result.m_rot.m, axis), _mm_setzero_ps(), 8);
    }
    c.field_b0.m = _mm_blend_ps(result.m_pos.m, _mm_set1_ps(1), 8);
    c.field_d0.m = _mm_blend_ps(_mm_setzero_ps(), direction.m, 5);
    __m128 d = _mm_sub_ps(start.m_pos.m, result.m_pos.m);
    c.m_distSq = _mm_cvtss_f32(UnkV_Dot3(d, d));
    c.m_pInfo = (const U8*)desc;
    c.field_e4 = ctx[0xe2] ? desc->m_start : phase;
    AssignCandidate(*out, c);
    return true;
}

// @func 0x007d1720
void sub_07d1720(const U8* ctx, Unk_MoveCandidate* items, U32 count)
{
    for (U32 i = 0; i != count; ++i) {
        auto& c = items[i];
        if (c.m_reject)
            continue;
        U32 flags = MoveAt<U32>(c.m_pInfo, 0x1c);
        if (flags & 0x10)
            continue;
        const auto* start = (const Locator*)(c.pad_00 + 0x60);
        if (!(flags & 8)) {
            Unk_Mat44 mat;
            Unk_Vec4 q;
            CandidateMatrix(mat, q, c);
            __m128 d = c.field_d0.m;
            Unk_Vec4 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), MoveForward(q.m));
            if (!sub_07d2100(ctx, start, &dir, &mat.row[3]))
                c.m_reject |= 2;
        }
        if (!(flags & 4) && !sub_07d22a0(ctx, start, c.pad_00 + 0x80))
            c.m_reject |= 8;
        if (!sub_07d2350(ctx, &c))
            c.m_reject |= 0x80;
    }
}

// @func 0x007d1c70
U32 sub_07d1c70(Unk_MoveCandidate* items, U32 count, BoundFrame* target)
{
    if (!items || !count)
        return 0;
    __m128 rot = target->GetLocatorWs().m_rot.m;
    U32 best = 0;
    float score = -1;
    for (U32 i = 0; i < count; ++i) {
        Locator loc = ((BoundFrame*)&items[i])->GetLocatorWs();
        float d = _mm_cvtss_f32(UnkV_Dot4(rot, loc.m_rot.m));
        if (d > score) {
            best = i;
            score = d;
        }
    }
    return best;
}

// @func 0x007d1d40
U32 sub_07d1d40(const Unk_MoveCandidate* items, U32 count, const Unk_Vec4* target)
{
    if (!items || !count)
        return 0;
    U32 best = 0;
    float score = -1;
    for (U32 i = 0; i < count; ++i) {
        Unk_Mat44 matrix;
        Unk_Vec4 q;
        CandidateMatrix(matrix, q, items[i]);
        __m128 delta = _mm_sub_ps(matrix.row[3].m, target->m);
        delta = _mm_blend_ps(delta, _mm_setzero_ps(), 10);
        // Q14: dot products add the swapped pair second (vaddps x, t, swapped).
        __m128 dir = UnkV_NormalizeOr(delta, UnkV_Dot3P(delta, delta), _mm_setzero_ps());
        float d = _mm_cvtss_f32(UnkV_Dot3P(dir, MoveForward(q.m)));
        if (d > score) {
            best = i;
            score = d;
        }
    }
    return best;
}

// @func 0x007d1f20
U32 sub_07d1f20(const Unk_MoveCandidate* items, U32 count, const Unk_Vec4* target)
{
    if (!items || !count)
        return 0;
    U32 best = 0;
    float score = __FLT_MAX__;
    for (U32 i = 0; i < count; ++i) {
        Unk_Mat44 matrix;
        Unk_Vec4 q;
        CandidateMatrix(matrix, q, items[i]);
        __m128 delta = _mm_sub_ps(matrix.row[3].m, target->m);
        float d = FlatLength(delta);
        if (d < score) {
            best = i;
            score = d;
        }
    }
    return best;
}

// @func 0x007d2100
bool sub_07d2100(const U8* ctx, const Locator* loc, const Unk_Vec4* dir, const Unk_Vec4* target)
{
    float limit = cosf(*(const float*)(ctx + 0x94) * 0.017453292f);
    __m128 delta = _mm_sub_ps(target->m, loc->m_pos.m);
    __m128 axis = dir->m;
    if (FlatLength(delta) > *(const float*)(ctx + 0x9c)) {
        delta = _mm_blend_ps(delta, _mm_setzero_ps(), 2);
        // Q14: dot products add the swapped pair second (vaddps x, t, swapped).
        axis = UnkV_NormalizeOr(delta, UnkV_Dot3P(delta, delta), MoveForward(loc->m_rot.m));
    }
    return _mm_cvtss_f32(UnkV_Dot3P(axis, dir->m)) > limit;
}

// @func 0x007d2400
bool sub_07d2400(void* a, void* b, Unk_MoveCandidate* candidate, U32)
{
    auto* ctx = (U8*)a;
    const U8* info = candidate->m_pInfo;
    if (!info || !MoveAt<U32>(info, 0))
        return false;
    auto* table = MoveAt<void*>(ctx, 0xa0);
    auto* nav = MoveAt<Unk_NavControl*>(ctx, 0xa8);
    if (!table || !nav)
        return false;
    auto* original = sub_08990d0(&nav->m_hMesh);
    if (!original)
        return false;
    Locator from = ((BoundFrame*)candidate)->GetLocatorWs();
    Locator to = ((BoundFrame*)b)->GetLocatorWs();
    auto* anim = sub_09f99e0(table, MoveAt<U32>(candidate->m_pInfo, 0));
    if (!anim)
        return false;
    info = candidate->m_pInfo;
    bool mirror = (MoveAt<U32>(info, 0x1c) & 0x20) != 0;
    float phase = candidate->field_e4;
    float end = MoveAt<float>(info, ctx[0xe3] ? 0x10 : 0x14);
    auto* data = MoveAt<const U8*>(anim, 0x28);
    float step = MoveAt<float>(data, 0x24);
    Locator last;
    if (!sub_09d6770(MoveAt<U32>(ctx, 0xb0), anim, &to, 0xeb87513f, mirror, &last, end))
        return false;

    const auto* parent = ((BoundFrame*)ctx)->GetParentSpace();
    Locator prev = MoveWorld(*parent, MoveAt<Locator>(candidate, 0x60));
    MoveBlend blend(MoveAt<const Unk_AnimActionBlend*>(candidate->m_pInfo, 0x38), data, phase);
    Unk_NavMeshMove probe;
    probe.m_pStartPoly = sub_08991d0((const NavPolyHandle*)&nav->m_hPoly);
    auto* mesh = original;
    do {
        float weight;
        Locator ref = blend.sample(from, to, phase, weight);
        Locator curr = prev;
        if (!sub_09d6770(MoveAt<U32>(ctx, 0xb0), anim, &ref, 0xeb87513f, mirror, &curr, phase))
            return false;
        if (MoveLength(_mm_sub_ps(last.m_pos.m, curr.m_pos.m)) < 0.25f)
            return true;
        __m128 delta = _mm_sub_ps(curr.m_pos.m, prev.m_pos.m);
        if (MoveIntersects(MoveAt<__m128>(ctx, 0xd0), prev.m_pos.m, delta))
            return false;
        MoveProbe(probe, mesh, prev.m_pos, delta);
        __m128 pos = _mm_add_ps(probe.m_end.m, mesh->m_50.m);
        __m128 ground = _mm_add_ps(UnkQ_Rotate(mesh->m_locator.m_rot.m, pos), mesh->m_locator.m_pos.m);
        __m128 height = ground;
        if (blend.blend)
            height = _mm_add_ps(ground, _mm_mul_ps(_mm_set1_ps(weight), _mm_sub_ps(curr.m_pos.m, ground)));
        curr.m_pos.m = _mm_blend_ps(curr.m_pos.m, height, 2);
        probe.m_pStartPoly = probe.m_pPoly;
        if (probe.m_hit) {
            probe.m_pStartPoly = nullptr;
            if (!probe.m_pPoly || !(probe.m_pPoly->m_flags61 & 0x20))
                return false;
            const auto* link = sub_089bdc0(probe.m_pPoly);
            auto* next = link ? sub_08990d0((const Unk_NavMeshHandle*)&link->m_meshId) : nullptr;
            if (next) {
                curr.m_pos.m = ground;
                mesh = sub_08990d0((const Unk_NavMeshHandle*)&link->m_meshId);
                phase -= step;
            } else if (!nav->sub_089f6c0(MoveLocal(original->m_locator, prev.m_pos),
                                         MoveLocal(original->m_locator, curr.m_pos)))
                return false;
        }
        if (!nav->sub_089e140(MoveLocal(original->m_locator, prev.m_pos), MoveLocal(original->m_locator, curr.m_pos)))
            return false;
        prev = curr;
        phase += step;
    } while (end > phase);
    return true;
}

// @func 0x007d3010
bool sub_07d3010(Character* player, U32 skel, const Unk_9f99e0_Entry* anim, const BoundFrame* from, const BoundFrame* to, const Unk_AnimActionBlend* settings, float phase, float end, U32)
{
    auto* nav = sub_08693c0((const Unk_NavCharacter*)player);
    if (!nav)
        return false;
    auto* mesh = sub_08990d0(&nav->m_hMesh);
    if (!mesh)
        return false;
    Locator a = const_cast<BoundFrame*>(from)->GetLocatorWs();
    Locator b = const_cast<BoundFrame*>(to)->GetLocatorWs();
    g_1721c50.TryCacheAnim(anim, 0xeb87513f, 0, 1);
    g_1721c50.TryCacheAnim(anim, 0x76655cc5, 0, 1);
    auto* parent = player->m_boundFrame.GetParentSpace();
    auto* data = MoveAt<const U8*>(anim, 0x28);
    MoveBlend blend(settings, data, 0);
    float step = MoveAt<float>(data, 0x24);
    Locator prev(_mm_setzero_ps(), _mm_setr_ps(0,0,0,1));
    if (!sub_09d6770(skel, anim, &a, 0xeb87513f, false, &prev, phase))
        return false;
    do {
        float weight;
        Locator goal = blend.sample(a, b, phase, weight);
        Locator curr = prev;
        float t = phase <= end ? (phase >= 0 ? phase : 0) : end;
        if (!sub_09d6770(skel, anim, &goal, 0xeb87513f, false, &curr, t))
            return false;
        __m128 delta = _mm_sub_ps(curr.m_pos.m, prev.m_pos.m);
        if (!(MoveLength(delta) < 0.2f)) {
            Unk_NavMeshMove probe;
            probe.m_pStartPoly = nullptr;
            MoveProbe(probe, mesh, prev.m_pos, delta);
            if (probe.m_hit && (!probe.m_pPoly || !(probe.m_pPoly->m_flags61 & 0x20) ||
                !nav->sub_089f6c0(MoveLocal(*parent, prev.m_pos), MoveLocal(*parent, curr.m_pos))))
                return false;
            if (!nav->sub_089e140(MoveLocal(*parent, prev.m_pos), MoveLocal(*parent, curr.m_pos)))
                return false;
            prev = curr;
        }
        phase += step;
    } while (end >= phase);
    return true;
}
