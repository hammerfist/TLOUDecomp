// wetfx.cpp
//
// TU 1165, 13 functions, 0x00a39860 .. 0x00a3c018.
// Original path (assert file string of the TU, used by UpdateWetness):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/fx/wetfx.cpp
//
// What it is: the fx manager's (fxmgr.cpp, TU 1162) wetness object Unk_0a39a40 (layout in
// src/include/unk/ndlib-fx.h):
//   * a sphere cast job (TU 958) with 80 probe records, kicked by sub_0a39f60 and collected by
//     sub_0a3a340, plus 80 water detectors (unk/ndphys.h);
//   * five slots of 300 points: a compute dispatch (sub_0a3a030) uploads the points and a
//     projection matrix into a 0x1300-byte constant buffer and writes one value per point into
//     the slot's read-back buffer ("wet-fx-buffer" / "wet-fx-texture"); sub_0a3a3f0 copies the
//     values back into field_b8a0 (-1.2345 marks a pending value).
// UpdateWetness (0xa3a6e0) reconstructed by render-85; its argument records are in
// unk/ndlib-fx.h (render-85 section).
//
// Names with image evidence: UpdateWetness (assert function name).  Everything else is
// sub_/field_/INFERRED.
//
// Reconstructed by o55-ndfx-2 (12 functions) and render-85 (UpdateWetness).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"        // sub_0b3a610, Unk_AllocContext, g_1524a70
#include "unk/level.h"          // Unk_GameIface (vf_60), sub_0c81270
#include "unk/process.h"        // Process (m_pHandle, field_8c)
#include "unk/movie.h"          // sub_09b1f00, g_1a94480
#include "unk/ndphys.h"         // cast job, Unk_CastProbe90, Unk_ProbeFilter28, Unk_WaterDetector
#include "unk/render.h"         // Unk_RwBuffer, ndgi calls
#include "unk/ndlib-fx.h"
#include <math.h>              // sqrtf (UpdateWetness)
#include "unk/assert.h"         // RECON_ASSERT / RECON_ASSERTF (UpdateWetness)
#include "unk/ndlib-util.h"     // GetCurrentFrameNumber, sub_09b2010, sub_09b1e60
#include "unk/gamelib-script.h" // sub_07e05f0
#include "unk/anim-layer.h"     // sub_0a058f0, Unk_AttachSystem
#include "unk/joint-modifiers.h" // sub_0a74fc0 (Clock)

// Frame parameters returned by sub_09b1f00 (frame-params.cpp; type UNRESOLVED).  Offsets [V].
static inline void* Unk_FrameD8(const U8* f)    { return *(void* const*)(f + 0xd8); }
static inline void* Unk_FrameE0(const U8* f)    { return *(void* const*)(f + 0xe0); }
static inline I32&  Unk_FrameSlot(U8* f)        { return *(I32*)(f + 0x190); }   // -1: none
static inline I32&  Unk_FrameI194(U8* f)        { return *(I32*)(f + 0x194); }
static inline I32&  Unk_FrameState(U8* f)       { return *(I32*)(f + 0x198); }   // 1 dispatched

// @func 0x00a39860 sym=_ZL11sub_0a39860PcmPKcz
// @func 0x00a39920 sym=_ZL11sub_0a39920PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a39860, sub_0a39920)

// @func 0x00a39a40
// Called once by the fx manager's initialiser (0xa33bb0).
void Unk_0a39a40::sub_0a39a40()
{
    sub_0936f00(Job());
    for (Unk_CastProbe90& p : field_e0) {   // [V 0xa39a9c] pointer walk to the array end
        p.m_start  = Unk_Vec4(_mm_setzero_ps());
        p.m_dir    = Unk_Vec4(_mm_setzero_ps());
        p.m_radius = 0.0f;
        p.field_30 = -1.0f;
        p.field_40 = Unk_Vec4(_mm_setzero_ps());
        p.field_50 = Unk_Vec4(_mm_setzero_ps());
        p.field_60 = Unk_Vec4(_mm_setzero_ps());
        p.field_70 = Unk_Vec4(_mm_setzero_ps());
        p.field_80 = 0;
    }
    for (I32 i = 0; i < kNumProbes; ++i)
        field_2de0[i].sub_0948730();
    field_d03c = false;
    field_d040 = NULL;
    for (I32 i = 0; i < kNumSlots; ++i) {
        field_d050[i].m_buf.m_pMemory   = NULL;
        field_d050[i].m_buf.m_view.m_00 = 0;
        field_d050[i].m_buf.m_rwView.m_00 = 0;
    }
}

// @func 0x00a39b50
// No direct callers (reached through a pointer or a vtable of the fx manager) [V].
void Unk_0a39a40::sub_0a39b50()
{
    field_d0 = 0;
    field_d038 = 0;
    g_173f531 = 0;
    sub_0a39bd0();
    sub_0a39c40();
}

// @func 0x00a39bd0
void Unk_0a39a40::sub_0a39bd0()
{
    for (I32 i = 0; i < kNumProbes; ++i)
        field_2de0[i].sub_0948780();
    field_d010 = 0;
    field_d018 = 0;
    sub_0937230(Job());
    field_d030 = 0;
}

// @func 0x00a39c40
void Unk_0a39a40::sub_0a39c40()
{
    if (field_d03c)
        return;
    void* pDevice = sub_0b3a610();
    if (pDevice == NULL)
        return;
    U32 memType = 0x10;
    sub_0b49500(&field_d040, pDevice, &memType, 0x1300, 7, NULL);
    for (I32 i = 0; i < kNumSlots; ++i)
        sub_0a39ed0(&field_d050[i].m_buf, Unk_GpuFormat(0x28), 4, 0x12c, "wet-fx-buffer", "wet-fx-texture");
    field_d03c = true;
}

// @func 0x00a39ed0
// Out-of-line copy of the helper inlined five times into sub_0a39c40; 'this' is never read.
// (0xc51ab0 in TU 1459 has the same code.)
void Unk_0a39a40::sub_0a39ed0(Unk_RwBuffer* pBuf, Unk_GpuFormat fmt, U32 a, U32 b, const char* bufName,
                              const char* viewName)
{
    pBuf->Create(sub_0b3a610(), fmt, a, b, 0, 0, 0);
    sub_0b2db90(pBuf, bufName);
    sub_0b2ddd0(&pBuf->m_view, viewName);
    sub_0b2ddd0(&pBuf->m_rwView, viewName);
}

// @func 0x00a39f60
// Kicks one sphere cast per queued probe; the filter ignores the player of screen 0.
// Called (tail) from the fx manager (0xa34e90).
void Unk_0a39a40::sub_0a39f60()
{
    field_d0 = 0;
    field_d02c = false;
    if (field_d010 > 0) {
        sub_0929d40("", 0, "");
        // Q14: the probe array address is formed before the call and kept live [V 0xa39fb1].
        Unk_CastProbe90* pProbes = field_e0;
        const I32 count = field_d010;
        Process* pPlayer = Unk_GetGameIface()->vf_60(0);
        // [V 0xa39fc1] the handle and id are read before the filter is filled.
        void* pHandle = NULL;
        uint32_t id = 0;
        if (pPlayer) {
            pHandle = (void*)pPlayer->m_pHandle;
            id = pPlayer->field_8c;
        }
        Unk_ProbeFilter28 filter;
        filter.m_layers = 0x10001a;
        filter.field_08 = 0;
        filter.field_10 = pHandle;
        filter.field_18 = id;
        filter.field_20 = 0;
        sub_092a4f0(Job(), pProbes, count, &filter, 0, 7);
        field_d0 = 1;
    }
}

// @func 0x00a3a030
// Uploads the projection of the current frame and the 300 points of its slot, marks the slot's
// values pending, and dispatches the compute shader at g_1a75f30 +0x230 into the slot's
// read-back buffer.  Caller 0xa350c0 (fx manager).
void Unk_0a39a40::sub_0a3a030(Unk_GfxContext* pCtx)
{
    U8* pFrame = sub_09b1f00();
    // The original reads +0x190 / +0x194 as one 8-byte load [V 0xa3a05b].
    if (pFrame == NULL || Unk_FrameSlot(pFrame) == -1 || Unk_FrameI194(pFrame) < 0)
        return;

    void* pView = Unk_FrameE0(pFrame);
    Unk_0c0f680Out out;
    if (!sub_0a87b20(pView))
        return;
    sub_0c0f680(g_1a94480, &out, Unk_FrameD8(pFrame), pView);
    sub_0a39c40();

    void* pGpu = NULL;
    U8* pCb = (U8*)sub_0b436b0(&field_d040, 0x1300, &pGpu);
    *(I32*)pCb = Unk_FrameI194(pFrame);
    // Transposed rows 0..2 of the matrix, the first two scaled to texture space.
    const __m128 r0 = out.field_c0[0].m, r1 = out.field_c0[1].m;
    const __m128 r2 = out.field_c0[2].m, r3 = out.field_c0[3].m;
    const __m128 lo01 = _mm_unpacklo_ps(r0, r1), hi01 = _mm_unpackhi_ps(r0, r1);
    const __m128 lo23 = _mm_unpacklo_ps(r2, r3), hi23 = _mm_unpackhi_ps(r2, r3);
    const __m128 c0 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(lo01), _mm_castps_pd(lo23)));
    const __m128 c1 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(lo01), _mm_castps_pd(lo23)));
    const __m128 c2 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(hi01), _mm_castps_pd(hi23)));
    const __m128 bias = _mm_setr_ps(0.0f, 0.0f, 0.0f, 0.5f);
    *(__m128*)(pCb + 0x10) = _mm_add_ps(_mm_mul_ps(c0, _mm_set1_ps(0.5f)), bias);
    *(__m128*)(pCb + 0x20) = _mm_add_ps(_mm_mul_ps(c1, _mm_set1_ps(-0.5f)), bias);
    *(__m128*)(pCb + 0x30) = c2;

    const I32 slot = Unk_FrameSlot(pFrame);
    Unk_Vec4* pPoints = (Unk_Vec4*)(pCb + 0x40);
    for (I32 i = 0; i < kNumPoints; ++i) {
        pPoints[i] = field_5ae0[slot][i];
        field_b8a0[slot][i] = -1.2345f;
    }
    sub_0b437d0(&field_d040, pCtx, pCb, 0x1300);

    // Texture (render target at g_17a1290 +0x4690) and sampler (g_1a51360 +0x2670) of the pass.
    Unk_AllocContext allocCtx;
    allocCtx.field_00 = 0x32;
    U8* pSrt = (U8*)sub_0c81270(0x28, &allocCtx, 0x10);
    uint64_t tex = *(const uint64_t*)(g_17a1290 + 0x4690);
    *(Unk_TSharp32*)pSrt = sub_0b43be0(&tex);
    *(void**)(pSrt + 0x20) = *(void* const*)(g_1a51360 + 0x2670);

    struct
    {
        uint64_t   m_cb;      // GPU address of the constant buffer
        Unk_VSharp m_out;     // the slot's read-back buffer
        void*      m_srt;
    } data;
    data.m_cb = sub_0b43830(&pGpu);
    data.m_srt = pSrt;
    uint64_t rw = field_d050[slot].m_buf.m_rwView.m_00;
    data.m_out = GetVSharp(&rw);

    sub_0b30860(pCtx);
    sub_0b31ad0(pCtx, &data, 0x20);
    sub_0b327b0(pCtx, *(void* const*)(g_1a75f30 + 0x230));
    sub_0b30340(pCtx, 1, 1, 1, &field_d0f0[slot]);
    sub_0b2ecb0(pCtx, field_d0f0[slot], 1);
    sub_0b30870(pCtx);
    Unk_FrameState(pFrame) = 1;
}

// @func 0x00a3a340
// Collects the results of the kicked probes (when the job is valid), then advances the slot
// index modulo 3 and empties the queue.  Caller 0xa348e0 (fx manager).
void Unk_0a39a40::sub_0a3a340()
{
    field_d02c = false;
    field_d014 = field_d010;
    field_d010 = 0;
    if (field_d0 != 0 && sub_0937210(Job())) {
        sub_092a5c0(Job(), field_e0, field_d014);
        field_d02c = true;
    }
    field_d038 = (field_d038 + 1) % 3;
    field_d028 = 0;
    field_d010 = 0;
    field_d018 = 0;
}

// @func 0x00a3a3f0
// Copies the 300 read-back values of the frame's slot.  No direct callers [V].
void Unk_0a39a40::sub_0a3a3f0(const U8* pFrame)
{
    const I32 slot = *(const I32*)(pFrame + 0x190);
    uint64_t rw = field_d050[slot].m_buf.m_rwView.m_00;
    const float* pSrc = (const float*)sub_0b43d40(&rw);
    for (I32 i = 0; i < kNumPoints; ++i)
        field_b8a0[slot][i] = pSrc[i];
}

// @func 0x00a3a6d0
// No direct callers [V].
bool sub_0a3a6d0(float v)
{
    return v > 0.5f;
}

// ---- UpdateWetness (render-85) ----
static const char* const kWetFxFile = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/fx/wetfx.cpp";

// Local y and z axes of rotation quaternion q (w lanes not meaningful), operation for operation as
// inlined at 0xa3add8 and 0xa3b6d9.
static inline __m128 WetQ_AxisY(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 xyWz = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 yzWx = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 x2z2 = _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(xyWz, yzWx), _mm_sub_ps(_mm_setzero_ps(), x2z2));
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}
static inline __m128 WetQ_AxisZ(__m128 q)
{
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 xzWy = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    const __m128 yzWx = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    const __m128 x2y2 = _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(xzWy, _mm_sub_ps(_mm_setzero_ps(), x2y2)), yzWx);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// Point from three floats.  The w lane is undefined in the original; the image fills it with y
// (vinsertps 0x30 of the y value at 0xa3b024, 0xa3ba38, 0xa3b605).
static inline __m128 WetP3(const float* p)
{
    return _mm_setr_ps(p[0], p[1], p[2], p[1]);
}

// Water detector state as inlined twice (0xa3b05e and 0xa3b1ae): the surface query when m_80 is
// set, else the probe result.  INFERRED: three inline accessors (the image tests m_30, then
// stores m_30 && m_31, and tests m_pResult twice).
static inline bool WetDet_Valid(const Unk_WaterDetector* p)
{
    return p->m_80 ? p->m_30 : p->m_pResult != NULL;
}
static inline bool WetDet_InWater(const Unk_WaterDetector* p)
{
    if (p->m_80)
        return p->m_30 && p->m_31;
    return p->m_pResult != NULL ? p->m_pResult->m_hit : false;
}
static inline __m128 WetDet_Surface(const Unk_WaterDetector* p)
{
    if (p->m_80)
        return p->m_surface.m;
    return p->m_pResult != NULL ? p->m_pResult->m_waterSurface.m : _mm_setzero_ps();
}

// Particle reference still alive: pointer and generation set and the generation word of the
// pointed-to record equal [V 0xa3b633..0xa3b64d].
static inline bool WetRefValid(const Unk_ParticleRef& r)
{
    if (r.m_p == NULL || r.m_gen == 0)
        return false;
    const U32* pRec = *(const U32* const*)r.m_p;
    return pRec != NULL && *pRec == r.m_gen;
}

// @func 0x00a3a6e0
// UpdateWetness [N assert function name].  Only caller fxmgr.cpp sub_0a35dd0 (pWet = g_172e520 +
// 0x2830, under the manager lock).  Arguments (types: unk/ndlib-fx.h, render-85 section; the
// declared parameters stay const void*): a the process, b / c the test points, d / e the
// segments, f / g the rectangle links, h / i the particle emitters, j the counters, k / l the mask
// indices (I32, < 0 unused), m..q flags.  Steps, as in the image:
//  1. Returns when the manager byte +0x2828 is clear.  Snow flags from the manager (ground, sky:
//     also sub_0c144b0(g_1a94480), water); every mask index gets field_1d = sky, field_1e = ground.
//  2. With d, sky and o: this frame's read-back slot is frame % 5 (frame params +0x190); the
//     newest of the last five frames with a slot and state > 0 is the read slot (state 1: copy
//     its values like sub_0a3a3f0, state 2).
//  3. Test points from the process's attach points (sub_07e05f0 / sub_0a058f0), with the optional
//     offset along the local y / z axes.
//  4. With water and n: one water detector per point that asks for one (assert at most 80); when
//     the point kept its detector index, m_inWater from the detector, and on water event q ?
//     0xb3c29ce1 : 0xff23d9bd (argument: the point index, boxed type 3) to the process, then the
//     surface.
//  5. With (sky and o) or m: segment positions (lerp of the two points' m_world).
//  6. With sky and a read slot: o counts the read-back values > 0.5 per mask (30 values per mask
//     from the first mask), then per mask clears (sub_0a35820 false) and, at most every 0.5 s of
//     clock time, adds a full-screen wet rectangle of 0.3 * the wet ratio, or sets it (true) when
//     nothing is wet; then, with g_1a85e50 +0xe7c and p, one particle per emitter whose value is
//     > 0.5 and whose direction's y lies in (m_cosMin, m_cosMax] (spawned at +0x2ca, else moved),
//     killed otherwise.  Without sky: every mask gets sub_0a35820(true) when o.
//  7. With ground, m and the probe results collected: the segment rectangles for probe hits of
//     kind 0x29 (probe +0x60 byte; role UNRESOLVED).
//  8. With water and f: rectangle links: a full rectangle when both points are in water; when only
//     the first is, the rectangle's edges given by m_mode follow the fraction depth / segment
//     length (depth = distance to the surface over the cosine between segment and surface).
//  9. With a write slot and (o or p) and sky: j->m_00 = field_d028 and the points for the next
//     dispatch: per segment and mask the segment position, then h more points from the segment
//     records (the image reads e here, not i); frame params +0x194 keeps the highest index.
// 10. With g_173f530: every emitter's particle is killed.
void UpdateWetness(Unk_0a39a40* pWet, const void* a, U32 b, const void* c, U32 d, const void* e,
                   U32 f, const void* g, U32 h, const void* i, const void* j, U32 k, const void* l,
                   bool m, bool n, bool o, bool p, bool q)
{
    Process* pObj = (Process*)a;
    Unk_WetTestPoint* pts = (Unk_WetTestPoint*)c;
    Unk_WetSegment* segs = (Unk_WetSegment*)e;
    const Unk_WetRectLink* links = (const Unk_WetRectLink*)g;
    Unk_WetEmitter* emitters = (Unk_WetEmitter*)i;
    Unk_WetCounters* pCounters = (Unk_WetCounters*)j;
    const I32* masks = (const I32*)l;

    if (g_172e520[0x2828] == 0)
        return;
    const bool fromGround = sub_0a37bb0(g_172e520);
    const bool fromSky = sub_0a37c00(g_172e520) ? sub_0c144b0(g_1a94480) : false;
    const bool fromWater = sub_0a37c50(g_172e520);

    I32 firstMask = -1;
    for (U32 t = 0; t < k; t++) {
        const I32 idx = masks[t];
        if (idx < 0)
            continue;
        if (firstMask == -1)
            firstMask = idx;
        Unk_0a38bc0* pMask = (Unk_0a38bc0*)(g_172e520 + 0xc4) + idx;
        pMask->field_1d = fromSky;
        pMask->field_1e = fromGround;
    }

    RECON_ASSERT(pts != NULL, "testPoints", kWetFxFile, "UpdateWetness", 0x17e);
    U8* pFrame = sub_09b1f00();

    // 2. Read-back slots.
    I32 writeSlot = -1;
    I32 readSlot = -1;
    I32 readMax = -1;
    if ((d != 0 && fromSky) && o) {
        writeSlot = (I32)(*(const int64_t*)pFrame % 5);
        Unk_FrameSlot(pFrame) = writeSlot;
        const int64_t cur = GetCurrentFrameNumber();
        U8* pPrev = NULL;
        for (int64_t back = 1; back <= 5; back++) {
            if (!sub_09b2010(cur - back))
                continue;
            U8* pF = (U8*)sub_09b1e60(cur - back);
            if (pF != NULL && Unk_FrameSlot(pF) != -1 && Unk_FrameState(pF) > 0) {
                pPrev = pF;
                break;
            }
        }
        if (pPrev != NULL) {
            if (Unk_FrameState(pPrev) == 1) {
                pWet->sub_0a3a3f0(pPrev);
                Unk_FrameState(pPrev) = 2;
            }
            readSlot = (I32)((U32)Unk_FrameSlot(pPrev) % 5);
            readMax = Unk_FrameI194(pPrev);
        }
    }

    // 3. Test points.
    const U32 firstProbe = pCounters->m_firstProbe;
    void* pAttach = sub_07e05f0(pObj);
    if (pAttach != NULL && b != 0) {
        for (U32 t = 0; t < b; t++) {
            Unk_WetTestPoint& tp = pts[t];
            const Locator loc = sub_0a058f0((const Unk_AttachSystem*)pAttach, tp.m_attachId);
            const __m128 pos = loc.m_pos.m;
            tp.m_pos[0] = pos[0];
            tp.m_pos[1] = pos[1];
            tp.m_pos[2] = pos[2];
            tp.m_rot = loc.m_rot;
            __m128 world = pos;
            if (tp.m_applyOffset) {
                const __m128 ay = _mm_mul_ps(WetQ_AxisY(loc.m_rot.m), _mm_set1_ps(tp.m_offY));
                const __m128 az = _mm_mul_ps(WetQ_AxisZ(loc.m_rot.m), _mm_set1_ps(tp.m_offZ));
                world = _mm_add_ps(_mm_add_ps(pos, ay), az);
            }
            tp.m_world[0] = world[0];
            tp.m_world[1] = world[1];
            tp.m_world[2] = world[2];
        }
    }

    // 4. Water detectors.
    const bool water = fromWater && n;
    if (water && b != 0) {
        const StringId32 msg = q ? 0xb3c29ce1u : 0xff23d9bdu;
        for (U32 t = 0; t < b; t++) {
            Unk_WetTestPoint& tp = pts[t];
            if (!tp.m_useDetector)
                continue;
            // kMaxWaterDetectors is 80 (the formatter argument; Unk_0a39a40::kNumProbes).
            RECON_ASSERTF((U32)pWet->field_d018 < 80, "m_numWaterDetectors < kMaxWaterDetectors", kWetFxFile,
                          "UpdateWetness", 0x1e5, "Too many water detectors, max is %d!", 80);
            const I32 det = pWet->field_d018;
            pWet->field_d018 = det + 1;
            const I32 prev = tp.m_detector;
            tp.m_detector = det;
            Unk_WaterDetector* pDet = &pWet->field_2de0[det];
            pDet->Update(Unk_Vec4(WetP3(tp.m_pos)), 5.0f);
            if (prev != det)
                continue;
            if (!WetDet_Valid(pDet))
                continue;
            tp.m_inWater = WetDet_InWater(pDet);
            if (!tp.m_inWater)
                continue;
            Unk_BoxedValue r, p0, p1, p2, p3;
            const U32 index = t;
            __builtin_memcpy(&p0.m_value, &index, 4);   // only the low dword is stored [V 0xa3b152]
            p0.m_type = 3;
            p1.m_value = 0;
            p1.m_type = 0;
            p2.m_value = 0;
            p2.m_type = 0;
            p3.m_value = 0;
            p3.m_type = 0;
            sub_0a71ca0(&r, NULL, 0, msg, pObj->m_pHandle, pObj->field_8c, &p0, &p1, &p2, &p3);
            const __m128 s = WetDet_Surface(pDet);
            tp.m_surface[0] = s[0];
            tp.m_surface[1] = s[1];
            tp.m_surface[2] = s[2];
        }
    }

    // 5. Segment positions.
    if (((fromSky && o) || m) && d != 0) {
        for (U32 u = 0; u < d; u++) {
            Unk_WetSegment& s = segs[u];
            const Unk_WetTestPoint& t0 = pts[s.m_i0];
            if (s.m_i0 == s.m_i1) {
                s.m_pos[0] = t0.m_world[0];
                s.m_pos[1] = t0.m_world[1];
                s.m_pos[2] = t0.m_world[2];
            } else {
                const Unk_WetTestPoint& t1 = pts[s.m_i1];
                const float tt = s.m_t;
                const float keep = 1.0f - tt;
                s.m_pos[0] = t0.m_world[0] * keep + tt * t1.m_world[0];
                s.m_pos[1] = t0.m_world[1] * keep + tt * t1.m_world[1];
                s.m_pos[2] = keep * t0.m_world[2] + tt * t1.m_world[2];
            }
        }
    }

    // 6. Read-back values.
    if (fromSky) {
        if (readMax >= 0 && readSlot != -1) {
            I32 v;   // index of the next read-back value
            if (o) {
                U32 hits[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
                U32 wet[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
                v = firstMask * 30;
                for (U32 u = 0; u < d; u++) {
                    for (U32 t = 0; t < k; t++) {
                        const I32 idx = masks[t];
                        if (idx < 0)
                            continue;
                        hits[idx]++;
                        if (pWet->field_b8a0[readSlot][v++] > 0.5f)
                            wet[idx]++;
                    }
                }
                Clock* pClock = sub_0a74fc0();
                if (k != 0) {
                    const float now = (float)pClock->m_frame / 300.0f;
                    for (U32 t = 0; t < k; t++) {
                        const I32 idx = masks[t];
                        if (idx < 0 || hits[idx] == 0)
                            continue;
                        const float ratio = (float)wet[idx] / (float)hits[idx];
                        if (ratio > 0.0f) {
                            sub_0a35820(g_172e520, idx, false);
                            if (now - segs[0].m_time > 0.5f) {
                                segs[0].m_time = now;
                                sub_0a35a10(g_172e520, idx, true, false, 0.0f, 0.0f, 1.0f, 1.0f, ratio * 0.3f);
                            }
                        } else {
                            sub_0a35820(g_172e520, idx, true);
                        }
                    }
                }
            } else {
                v = (I32)(k * d);
            }

            if (*(const U32*)(g_1a85e50 + 0xe7c) != 0 && p && h != 0) {
                const float* pVals = &pWet->field_b8a0[readSlot][v];
                for (U32 s = 0; s < h; s++) {
                    Unk_WetEmitter& em = emitters[s];
                    if (pVals[s] > 0.5f) {
                        const Unk_WetTestPoint& t0 = pts[em.m_i0];
                        float px, py, pz, dx, dy, dz;
                        __m128 rot;
                        if (em.m_i0 == em.m_i1) {
                            const __m128 az = WetQ_AxisZ(t0.m_rot.m);
                            px = t0.m_pos[0];
                            py = t0.m_pos[1];
                            pz = t0.m_pos[2];
                            dx = az[0];
                            dy = az[1];
                            dz = az[2];
                            rot = t0.m_rot.m;
                        } else {
                            const Unk_WetTestPoint& t1 = pts[em.m_i1];
                            px = t0.m_pos[0] * 0.5f + t1.m_pos[0] * 0.5f;
                            py = t0.m_pos[1] * 0.5f + t1.m_pos[1] * 0.5f;
                            pz = t0.m_pos[2] * 0.5f + t1.m_pos[2] * 0.5f;
                            const float ex = t0.m_pos[0] - t1.m_pos[0];
                            const float ey = t0.m_pos[1] - t1.m_pos[1];
                            const float ez = t0.m_pos[2] - t1.m_pos[2];
                            const float len = sqrtf(ex * ex + ey * ey + ez * ez);
                            float inv = 1.0f;
                            if (len > 1.0842022e-19f)
                                inv = 1.0f / len;
                            dx = ex * inv;
                            dy = ey * inv;
                            dz = ez * inv;
                            rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
                        }
                        // dot(direction, (0, 1, 0)) with the zero products kept.
                        const float up = (dx * 0.0f + dy) + dz * 0.0f;
                        if (up > em.m_cosMin && em.m_cosMax >= up) {
                            const Locator loc(_mm_setr_ps(px, py, pz, py), rot);   // w = y as in the image
                            Unk_Binding binding;
                            BoundFrame frame(loc, binding);
                            if (WetRefValid(em.m_ref))
                                sub_08cf1b0(g_16970f0, &em.m_ref, &frame);
                            else
                                em.m_ref = sub_08cffe0(g_16970f0, &frame, em.m_effect, NULL, 0, kWetFxFile, 0x2ca);
                            continue;
                        }
                    }
                    sub_08ce0a0(g_16970f0, &em.m_ref, false);
                    em.m_ref.m_p = NULL;
                    em.m_ref.m_gen = 0;
                }
            }
        }
    } else if (k != 0 && o) {
        for (U32 t = 0; t < k; t++) {
            const I32 idx = masks[t];
            if (idx >= 0)
                sub_0a35820(g_172e520, idx, true);
        }
    }

    // 7. Rectangles of the segments' cast hits.
    if ((fromGround && m) && pWet->field_d02c && d != 0) {
        for (U32 u = 0; u < d; u++) {
            const Unk_CastProbe90& pr = pWet->field_e0[firstProbe + u];
            if (!(pr.field_30 >= 0.0f))
                continue;
            // UNRESOLVED: role of the first byte of the probe's +0x60 record (0x29 accepted).
            if (*(const U8*)&pr.field_60 != 0x29)
                continue;
            const Unk_WetSegment& s = segs[u];
            if (s.m_numRects == 0)
                continue;
            const U32 charId = pts[s.m_i0].m_charId;
            for (U32 r = 0; r < s.m_numRects; r++)
                sub_0a35a10(g_172e520, charId, true, false, s.m_rects[r][0], s.m_rects[r][1], s.m_rects[r][2],
                            s.m_rects[r][3], 0.2f);
        }
    }

    // 8. Rectangle links.
    if (water && f != 0) {
        const __m128 zero = _mm_setzero_ps();
        for (U32 r = 0; r < f; r++) {
            const Unk_WetRectLink& lk = links[r];
            const Unk_WetTestPoint& t0 = pts[lk.m_i0];
            const Unk_WetTestPoint& t1 = pts[lk.m_i1];
            const U32 charId = t0.m_charId;
            const __m128 p0 = WetP3(t0.m_pos);
            const __m128 p1 = WetP3(t1.m_pos);
            const __m128 s0 = WetP3(t0.m_surface);
            const __m128 seg = _mm_sub_ps(p1, p0);
            const __m128 segN = UnkV_Dot3(seg, seg);
            const __m128 dirA = UnkV_NormalizeOr(seg, segN, zero);
            const __m128 toS = _mm_sub_ps(s0, p0);
            const __m128 dirB = UnkV_NormalizeOr(toS, UnkV_Dot3(toS, toS), zero);
            const float cosv = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(dirA, dirB)));
            float depth = 0.0f;
            if (cosv > 0.0f) {
                const __m128 ds = _mm_sub_ps(p0, s0);
                depth = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(ds, ds))) / cosv;
            }
            if (!t0.m_inWater)
                continue;
            if (t1.m_inWater) {
                sub_0a35a10(g_172e520, charId, true, false, lk.m_rect[0], lk.m_rect[1], lk.m_rect[2], lk.m_rect[3],
                            0.25f);
                continue;
            }
            const __m128 len = _mm_max_ps(UnkV_SafeSqrt(segN), _mm_set1_ps(1.17549435e-38f));
            const float frac = depth / _mm_cvtss_f32(len);
            float fr = (0.0f <= frac) ? frac : 0.0f;
            if (!(frac <= 1.0f))
                fr = 1.0f;
            if (!(fr > 0.0f))
                continue;
            if (t1.m_inWater)   // read again, as in the image
                continue;
            float x0 = lk.m_rect[0], y0 = lk.m_rect[1], x1 = lk.m_rect[2], y1 = lk.m_rect[3];
            const float keep = 1.0f - fr;
            switch (lk.m_mode) {
            case 0: x1 = keep * x0 + fr * x1; break;
            case 1: x0 = keep * x1 + fr * x0; break;
            case 2: y1 = keep * y0 + fr * y1; break;
            case 3: y0 = keep * y1 + fr * y0; break;
            case 4: x1 = keep * x0 + fr * x1; y1 = keep * y0 + fr * y1; break;
            case 5: x0 = keep * x1 + fr * x0; y1 = keep * y0 + fr * y1; break;
            default: continue;
            }
            sub_0a35a10(g_172e520, charId, true, false, x0, y0, x1, y1, 0.25f);
        }
    }

    // 9. Points of the next dispatch.
    if (writeSlot != -1 && ((o || p) && fromSky)) {
        pCounters->m_00 = (U32)pWet->field_d028;
        I32 idx = firstMask * 30;
        for (U32 u = 0; u < d; u++) {
            for (U32 t = 0; t < k; t++) {
                if (masks[t] < 0)
                    continue;
                Unk_FrameI194(pFrame) = idx >= Unk_FrameI194(pFrame) ? idx : Unk_FrameI194(pFrame);
                pWet->field_5ae0[writeSlot][idx] =
                    Unk_Vec4(_mm_setr_ps(segs[u].m_pos[0], segs[u].m_pos[1], segs[u].m_pos[2], 1.0f));
                idx++;
            }
        }
        if (h == 0)
            return;
        I32 maxIdx = Unk_FrameI194(pFrame);
        for (U32 s = 0; s < h; s++, idx++) {
            // UNRESOLVED: the image reads the segment records (e, stride 0x58) for the h emitter
            // points, not the emitters; kept as in the image.
            if (idx > maxIdx)
                maxIdx = idx;
            pWet->field_5ae0[writeSlot][idx] =
                Unk_Vec4(_mm_setr_ps(segs[s].m_pos[0], segs[s].m_pos[1], segs[s].m_pos[2], 1.0f));
        }
        Unk_FrameI194(pFrame) = maxIdx;
    }

    // 10. Particle reset (debug byte, TU 1166 menu).
    if (g_173f530 && h != 0) {
        for (U32 s = 0; s < h; s++) {
            sub_08ce0a0(g_16970f0, &emitters[s].m_ref, false);
            emitters[s].m_ref.m_p = NULL;
            emitters[s].m_ref.m_gen = 0;
        }
    }
}
