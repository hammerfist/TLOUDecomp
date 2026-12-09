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
// Reconstructed here: the small helpers.  The large functions (0x7cee30, 0x7cf060,
// 0x7cf200, 0x7cf4b0, 0x7cf970, 0x7cfa30, 0x7d08a0, 0x7d1150, 0x7d1720, 0x7d1c70,
// 0x7d1d40, 0x7d1f20, 0x7d2100, 0x7d2400, 0x7d3010) are not reconstructed yet
// (UNRESOLVED; DB status `named` with role notes); some are declared with provisional
// signatures.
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

// Provisional prototypes of the functions not reconstructed (argument registers [V]).
U32  sub_07cee30(void* a, void* b, void* c, void* d, void* e, bool f);
void sub_07cf060(void* a, void* c, void* d, U32 r);
U32  sub_07cf200(void* d, U32 r);
bool sub_07d2400(void* a, void* b, Unk_MoveCandidate* pCand, U32 d);

// @func 0x007cedf0
// INFERRED: run the selection (0x7cee30 with f = false), apply it (0x7cf060), finish (0x7cf200).
U32 sub_07cedf0(void* a, void* b, void* c, void* d, void* e)
{
    const U32 r = sub_07cee30(a, b, c, d, e, false);
    sub_07cf060(a, c, d, r);
    return sub_07cf200(d, r);
}

// @func 0x007cf4a0
U32 sub_07cf4a0(void* a, void* b, void* c, void* d, void* e)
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
        const U32 rej = pCand->m_reject;
        if (rej)
            continue;
        const float a = *(const float*)(pCand->m_pInfo + 0x30);
        if (a >= 0.0f && a * a > pCand->m_distSq) {
            *(U8*)&pCand->m_reject = (U8)(rej | 4);
            continue;
        }
        const float b = *(const float*)(pCand->m_pInfo + 0x34);
        if (b >= 0.0f && pCand->m_distSq > b * b)
            *(U8*)&pCand->m_reject = (U8)(rej | 4);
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
        const bool within = UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(d, d), rSq));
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
    const __m128 dir = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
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

extern const Unk_Vec4 g_1120560;
// @func 0x007d3810
// INFERRED: constructor of the 0xe4-byte request record used with the candidates:
// frame (second BoundFrame constructor), then defaults (+0x80 = 3, +0x88 constant
// vector g_1120560, +0x9c = 0.25f).
void sub_07d3810(U8* p)
{
    sub_0a7b8e0((BoundFrame*)p);
    *(U32*)(p + 0x60) = 0;
    *(Unk_Vec4*)(p + 0x70) = _mm_setzero_ps();
    *(U32*)(p + 0x80) = 3;
    *(U32*)(p + 0x84) = 0;
    *(Unk_Vec4*)(p + 0x88) = g_1120560;
    *(U64*)(p + 0x98) = 0x3e80000000000000ULL;
    *(Unk_Vec4*)(p + 0xa0) = _mm_setzero_ps();
    *(U32*)(p + 0xb0) = 0;
    memset(p + 0xc0, 0, 0x20);
    *(U32*)(p + 0xe0) = 0;
}
