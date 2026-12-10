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
// Not reconstructed: UpdateWetness (0xa3a6e0, 6456 bytes; see the note at the end of the file).
//
// Names with image evidence: UpdateWetness (assert function name).  Everything else is
// sub_/field_/INFERRED.
//
// Reconstructed by o55-ndfx-2.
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
    for (I32 i = 0; i < kNumProbes; ++i) {
        Unk_CastProbe90& p = field_e0[i];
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
        const I32 count = field_d010;
        Process* pPlayer = Unk_GetGameIface()->vf_60(0);
        Unk_ProbeFilter28 filter;
        filter.m_layers = 0x10001a;
        filter.field_08 = 0;
        filter.field_10 = pPlayer ? (void*)pPlayer->m_pHandle : NULL;
        filter.field_18 = pPlayer ? pPlayer->field_8c : 0;
        filter.field_20 = 0;
        sub_092a4f0(Job(), field_e0, count, &filter, 0, 7);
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

// UNRESOLVED: UpdateWetness (0xa3a6e0, 6456 bytes, 1292 instructions, caller 0xa35dd0) is not
// reconstructed.  It takes at least six register and six stack arguments, walks the frame
// parameters of the last five frames (sub_09b2010 / sub_09b1e60, slot +0x190, state +0x198),
// copies a finished slot's values like sub_0a3a3f0, binds water detectors
// ('m_numWaterDetectors < kMaxWaterDetectors', 'Too many water detectors, max is %d!') and
// asserts 'testPoints' (line 0x17e).
