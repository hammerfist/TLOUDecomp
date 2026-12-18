// Reconstruction of shared/src/ndlib/render/render-mgr.cpp (TU 1231, 0xa86810..0xa98046,
// 83 functions, all reconstructed here)
// by render-6 (65), render-36 (12: BeginFrame, the job-name static initialiser, light culling,
// screen-space SSS, async compute, hi-res merge, debug spheres, sky fog, the distance filter),
// render-44 (5: RenderSpotShadow, RenderOmniShadow, RenderStandardPass, the main draw
// 0xa96dc0 and the post draw 0xa95470) and render-43 (1: 0xa8ecb0, the per-frame render-job
// orchestration called by 0xa96dc0; 29 inlined AllocParams, 30 KickOffRenderJob calls, light
// debug prints, scene-view set-up and the post contexts; placed just before 0xa96dc0 because it
// uses the helpers defined there).
// Path from the TU's unique __FILE__ string (asserts in AllocParams and others).
//
// The render manager g_177f750 ('g_renderMgr', unk/render.h Unk_177f750): platform start-up and
// shutdown of the render subsystems, the per-frame camera copy, a frame-rate counter, and many
// small render passes (full-screen quads into render-target sets of g_17a1290, compute copies,
// window-context passes).  The functions that take the manager mostly never read it.
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/corelib-memory.h"   // sub_0c81190, Unk_AllocContext
#include "unk/level.h"            // g_181a770 (settings block, U8[]), sub_0c81270
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "unk/ndlib-io.h"         // g_179f820, sub_0bccc20
#include "unk/ndlib-util.h"       // sub_09b1f00, GetCurrentFrameNumber
#include "unk/ndlib-gui.h"        // sub_0af1190
#include "unk/camera.h"           // g_172db10
#include "unk/render.h"
#include "unk/gnmx.h"             // sub_0dfbb30
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, sub_0b436b0, sub_0b437d0, sub_0b90ea0
#include "unk/particle-ngen.h"    // sub_08d01c0 (render-43)

// @func 0x00a86810 sym=_ZL11sub_0a86810PcmPKcz
// @func 0x00a868d0 sym=_ZL11sub_0a868d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a86810, sub_0a868d0)

// ---------------------------------------------------------------------------
// File-local helpers (no code of their own in the image).
// ---------------------------------------------------------------------------

// The render-target manager g_17a1290 (declared U8[] in unk/ndlib-fx.h).
static inline Unk_RenderTargetMgr* Rm_Targets()
{
    return (Unk_RenderTargetMgr*)g_17a1290;
}

// Settings block g_181a770 (render options; offsets [V] at the uses).
static inline uint8_t* Rm_Opt(uint32_t off)
{
    return g_181a770 + off;
}

// View context members not declared in Unk_RenderViewCtx (unk/render.h, owned by o55-rnd-4):
// +0x08 a per-view block written by sub_0a87560, +0x28 the view data [V 0xa86c29, 0xabb180].
static inline uint8_t* Rm_ViewBlock(Unk_RenderViewCtx* pView)
{
    return *(uint8_t**)((uint8_t*)pView + 0x08);
}
static inline void Rm_SetViewData(uint8_t* pView, uint8_t* pData)
{
    *(uint8_t**)(pView + 0x28) = pData;
}

// The five samplers bound by 0xa869f0, 0xa86a40 and the passes below: render-state block
// samplers 4, 3, 5, 1, 0 in that order [V].
#define RM_SAMPLERS(name) \
    void* name[5] = { g_179fb98.m_000[4], g_179fb98.m_000[3], g_179fb98.m_000[5], \
                      g_179fb98.m_000[1], g_179fb98.m_000[0] }

// Binds every colour surface of render-target set 'set' as RW slot i (sub_0b309c0).  The loop
// re-reads the count after each call [V].
static inline void Rm_BindSetSurfaces(Unk_GfxContext* pCtx, uint32_t set, uint32_t a = 0)
{
    Unk_RtSet& s = Rm_Targets()->m_sets[set];
    for (uint32_t i = 0; i < s.m_count; i++)
    {
        Unk_RtColorTarget* t = s.m_targets[i];
        if (t)
            sub_0b309c0(pCtx, t->m_surfaces, i, a);
    }
}

// Seconds since 'ticks' were counted (whole seconds plus the fraction, as floats); the same
// sequence as Unk_TicksToSeconds in unk/particle-ngen.h.
static inline float Rm_TicksToSeconds(uint64_t ticks)
{
    uint64_t freq = g_153d958;
    uint64_t sec = ticks / freq;
    return (float)sec + (float)(ticks - sec * freq) / (float)freq;
}

// Parameters of a render job, 0xf0 bytes [V: AllocParams copies 0xf0 bytes, stride 0xf0].
// File-local view: only this TU builds and reads them.  Only the members read or written by the
// reconstructed functions are named; roles [I] beyond what is stated.
struct Rm_RenderJobParams   // file-local
{
    Unk_GfxContext*    m_pCtx;    // +0x00 [V] main device context (command buffer 0)
    Unk_GfxContext*    m_pCtx2;   // +0x08 [V] optional second context (command buffer 1)
    void*              m_10;      // +0x10 [V] buffers: Rm_JobBuffers
    void*              m_18;      // +0x18 [V] sub_0a95080's third argument
    void*              m_20;      // +0x20 [V]
    uint8_t            pad_28[8];
    Unk_RenderViewCtx* m_pView;   // +0x30 [V] view context (sub_0abb180 and friends)
    void*              m_38;      // +0x38 [V]
    void*              m_40;      // +0x40 [V]
    uint8_t*           m_48;      // +0x48 [V] view provider (g_1512a60 entry), sub_0b63030 object
    void*              m_50;      // +0x50 [V]
    void*              m_58;      // +0x58 [V]
    void*              m_60;      // +0x60 [V] +0x60..+0x7f copied as one 32-byte block
    void*              m_68;      // +0x68 [V]
    void*              m_70;      // +0x70 [V]
    void*              m_78;      // +0x78 [V]
    const uint8_t*     m_80;      // +0x80 [V] +0x1c0 flag; rain object (+0x8b0) in 0xa8b460
    const uint8_t*     m_88;      // +0x88 [V] frame block: +0xe8 render options, +0x174, +0x820
    uint32_t           m_90;      // +0x90 [V] cube face 0..5 (omni lights)
    uint8_t            pad_94[4];
    const void*        m_98;      // +0x98 [V] the light
    uint8_t            m_a0;      // +0xa0 [V] surface reflection enabled [I]
    uint8_t            pad_a1[7];
    void*              m_a8;      // +0xa8 [V] reflection buffers: Rm_JobBuffers
    void*              m_b0;      // +0xb0 [V] reflection camera (sub_0ab33a0) / sub_0b8a7b0 argument
    const Unk_RenderCamera* m_b8; // +0xb8 [V] rain shadow camera
    uint32_t           m_c0;      // +0xc0 [V] passed to sub_0ab33a0 by value
    uint32_t           m_c4;      // +0xc4 [V] passed to sub_0ab33a0 by address
    uint64_t           m_c8;      // +0xc8 [V] passed to sub_0ab33a0 by address
    uint64_t           m_d0;      // +0xd0 [V] passed to sub_0ab33a0 by address
    void**             m_d8;      // +0xd8 [V] its slot in the owner's +0x9600 table
    Unk_JobHandle*     m_e0;      // +0xe0 [V] job counter (KickOffRenderJob)
    uint8_t            m_e8;      // +0xe8 [V] the counter was supplied by the caller
    uint8_t            pad_e9[7];
};

// The buffers block at job +0x10 [V: members read by the depth, g-buffer and particle passes].
// File-local view; roles [I].
struct Rm_JobBuffers   // file-local
{
    uint8_t                 pad_00[8];
    void*                   m_08;     // +0x08 [V] sub_0ab33a0 stack word 9
    uint8_t                 pad_10[0x18];
    const Unk_RenderCamera* m_28;     // +0x28 [V] sub_0ab33a0 camera
    void*                   m_30;     // +0x30 [V]
    uint8_t                 pad_38[0x10];
    void*                   m_48;     // +0x48 [V]
};
static inline const Rm_JobBuffers* Rm_Buffers(const Rm_RenderJobParams* p)
{
    return (const Rm_JobBuffers*)p->m_10;
}

// Argument block of sub_0b63030 (particle draw), 0x38 bytes cleared first [V e.g. 0xa89e48].
struct Rm_ParticleDrawArgs   // file-local
{
    void*    m_00;      // +0x00 buffers +0x30
    void*    m_08[4];   // +0x08 job +0x60..+0x7f
    uint64_t m_28;      // +0x28 0
    uint64_t m_30;      // +0x30 (cleared only)
};
// The particle draw shared by many passes (inline in the original); 'first' is the buffers'
// +0x30 object (a Unk_ViewportConsts in the shadow passes).
static inline void Rm_DrawParticles(const Rm_RenderJobParams* p, void* first)
{
    Rm_ParticleDrawArgs args = {};
    args.m_00 = first;
    args.m_08[0] = p->m_60;
    args.m_08[1] = p->m_68;
    args.m_08[2] = p->m_70;
    args.m_08[3] = p->m_78;
    args.m_28 = 0;
    sub_0b63030((uint8_t*)p->m_48, p->m_pCtx2, &args, NULL, true);
}

// Clears every colour surface of render-target set 'set' to 'color' (sub_0b30ba0); the count
// is re-read after each call, the context and the settings byte +0x74c once [V 0xa8ab60].
static inline void Rm_ClearSetSurfaces(Unk_GfxContext* pCtx, uint32_t set, const Unk_Vec4f* color)
{
    Unk_RtSet& s = Rm_Targets()->m_sets[set];
    if (s.m_count)
    {
        uint8_t a = *Rm_Opt(0x74c);
        for (uint32_t i = 0; i < s.m_count; i++)
            ClearRenderSurface(pCtx, s.m_targets[i]->m_surfaces, color, a, i);
    }
}

// Every render job opens its context(s) and closes them at the end with the pointers read on
// entry (the body re-reads p->m_pCtx) [V e.g. 0xa8a0f4, 0xa8a184].
static inline void Rm_BeginJob(Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2)
{
    sub_0b2b930(pCtx, 0);
    if (pCtx2)
        sub_0b2b930(pCtx2, 1);
}
static inline void Rm_EndJob(Unk_GfxContext* pCtx, Unk_GfxContext* pCtx2)
{
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, 0);
    if (pCtx2)
    {
        sub_0b2ba90(pCtx2, 1);
        sub_0b2bba0(pCtx2, 0);
    }
}

// Render options block of a frame (p->m_88 +0xe8; the same offsets as g_181a770) [V 0xa89557].
static inline const uint8_t* Rm_FrameOpt(const Rm_RenderJobParams* p)
{
    return *(const uint8_t* const*)(p->m_88 + 0xe8);
}

// ---------------------------------------------------------------------------

// @func 0x00a869f0
// Binds the five common samplers to pixel-shader slots 0..4.
void sub_0a869f0(Unk_GfxContext* pCtx)
{
    RM_SAMPLERS(samplers);
    SetPsSamplers(pCtx, 0, 5, samplers);
}

// @func 0x00a86a40
// The same samplers through the uncached stage-0 setter (TU 1312).
void sub_0a86a40(Unk_GfxContext* pCtx)
{
    RM_SAMPLERS(samplers);
    sub_0b32030(pCtx, 0, 5, samplers);
}

// @func 0x00a86a90
// g_renderMgr.InitPlatform() [N: caller's assert message 'g_renderMgr.InitPlatform() failed!'].
// Creates the device-side objects, sets the display mode, the render targets and the swap
// chain, then the remaining managers.  Returns false when sub_0b3ae90 or InitSwapChain fails.
bool sub_0a86a90(Unk_177f750* pMgr)
{
    void* pObj = sub_0b3ae10();
    Unk_AllocContext ctx = { 0x2e };
    uint64_t* pOut = (uint64_t*)sub_0c81190(8, &ctx);
    *pOut = 0;
    pMgr->m_00 = sub_0b3ae70(pObj, pOut, ((const uint8_t*)g_1524a70.field_00)[0x331f]);
    if (!sub_0b3ae90(*Rm_Opt(0x70e), pOut))
        return false;

    if (sub_0b28670())
    {
        *(uint32_t*)Rm_Opt(0xf0) = 4;
        *Rm_Opt(0x7d0) = 1;
        *Rm_Opt(0x21d) = 0;
    }
    sub_0ab0600(&g_179f820, *(uint32_t*)Rm_Opt(0xf0));
    uint32_t width = g_179f820.field_08;
    uint32_t height = g_179f820.field_0c;
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    sub_0abe110(Rm_Targets());
    sub_0abf090(Rm_Targets(), pDevice);
    uint32_t c = sub_0ac0580(Rm_Targets());
    if (!InitSwapChain(0, width, height, c, pMgr->m_00))
        return false;

    InitMgr();
    // The original keeps the id in an 8-aligned slot ([rbp-0x38]): a small object.
    struct {
        int32_t  value;
        uint32_t unk;   // UNRESOLVED: second word, never written or read here
    } id;
    id.value = -1;
    g_1a7b960.sub_0ba2510(&id.value, 0x100);
    sub_0b49990(pDevice);
    sub_0b49ac0(pDevice);
    sub_0b49c00(pDevice);
    sub_0b63be0(&g_1a53ad0);
    sub_0b64bd0(&g_1a75690);
    sub_0b57c00((Unk_ObjectCache*)g_1a51360, pDevice);
    sub_0b69bf0();
    return true;
}

// @func 0x00a86c10
// g_renderMgr.InitPlatform2() [N: caller's assert message].  Points the two view contexts at
// their view data blocks and initialises them, then the ambient probe cache manager.
bool sub_0a86c10(Unk_177f750* pMgr)
{
    sub_0aae360();
    Rm_SetViewData(pMgr->m_18, g_1773bf0);
    Rm_SetViewData(pMgr->m_50, g_1773bf0 + 0x5db0);
    sub_0abb130((Unk_RenderViewCtx*)pMgr->m_18);
    sub_0abb130((Unk_RenderViewCtx*)pMgr->m_50);
    sub_0b1edb0(&g_1959d90);
    return true;
}

// @func 0x00a86c60
// Creates the render subsystems with the graphics device (called from GameInit).  Allocates
// the probe-tree weight-control manager (8 bytes, context 0x36, 0x80-aligned), the ambient
// shadows object (0x2190 bytes, context 0x36) and the 8-byte object g_179faf8.
bool sub_0a86c60(Unk_177f750* pMgr)
{
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    sub_0b8f4f0(g_1a78788, pDevice);
    sub_0b86e90(g_1a75f30, pDevice, g_179f820.field_08, g_179f820.field_0c);
    sub_0bb9090(&g_1a7c208, pDevice);
    sub_0b90400((Unk_PostShape*)g_1a79368, pDevice);
    sub_0b933c0(g_1a793c0, pDevice);
    g_179fb98.Init(pDevice);
    sub_0ba6310(g_1a7bc48);
    sub_0ba0c60(g_1a7b858);
    sub_0ba0eb0(g_1a7b858);
    sub_0add4b0(g_180cba8, pDevice);
    sub_0aae6e0(g_179f5d0, pDevice);
    sub_0c135a0(g_1a94480, pDevice);

    Unk_AllocContext ctx = { 0x36 };
    Unk_ProbeTreeWeightControlMgr* pWeights =
        (Unk_ProbeTreeWeightControlMgr*)sub_0c81270(8, &ctx, 0x80);
    pWeights->Reset();
    g_1961b78 = pWeights;
    pWeights->Init();

    Unk_AllocContext ctx2 = { 0x36 };
    Unk_AmbientShadows* pShadows = (Unk_AmbientShadows*)sub_0c81190(0x2190, &ctx2);
    sub_0b25970(pShadows);
    g_1961cd8 = pShadows;
    sub_0b25d90(pShadows, pDevice);

    sub_0b0f7b0(g_1959c20, pDevice);
    sub_0bb65a0(g_1a7c1f8, pDevice, 0x40, 4, 0.25f);
    sub_0b22c30(g_1961b80, pDevice);
    sub_0b11020(&g_1959cb0, pDevice);
    sub_0b1d2e0(g_1959d60, pDevice);

    Unk_179faf8* p = new Unk_179faf8;
    p->m_00 = 0;
    g_179faf8 = p;
    sub_0ab18c0(p);

    sub_0ba4880();
    sub_0a82130(sub_0a81b60());
    sub_0bcfea0(0);
    sub_0bcfea0(1);
    sub_0bccc20(true);
    sub_0b5b750(g_1a53a60, pDevice);
    pMgr->m_08 = NULL;
    pMgr->m_90 = NULL;
    return true;
}

// @func 0x00a86e80
// Releases what sub_0a86c60 and InitPlatform created (render targets, shape sets, render
// states, shader library); called from GameCloseInternal.
void sub_0a86e80(Unk_177f750* pMgr)
{
    sub_0abeed0(Rm_Targets());
    sub_0b8fed0(g_1a78788);
    sub_0b889a0(g_1a75f30);
    sub_0b916d0((Unk_PostShape*)g_1a79368);
    g_179fb98.sub_0abac30();
    sub_0bb95b0(&g_1a7c208);
    sub_0ba0d70(g_1a7b858);
    sub_0a9a830(g_178c798);
}

// @func 0x00a86ef0
// Platform shutdown (caller 0x10f30): releases the remaining managers and deletes g_179faf8.
void sub_0a86ef0(Unk_177f750* pMgr)
{
    sub_0a69140();
    sub_0bb6670(g_1a7c1f8);
    sub_0b22cb0(g_1961b80);
    sub_0b11770(&g_1959cb0);
    sub_0b57d50((Unk_ObjectCache*)g_1a51360);
    sub_0ab1a00(g_179faf8);
    delete g_179faf8;
    g_179faf8 = NULL;
}

// Settings bytes +0x1b4..+0x1b7 as sub_0a86f60 reads them (file-local view): +0x1b5 is used
// as 0 / 1, the other two are tested against zero [V 0xa86f8b..0xa86fa1].
struct Rm_ModeBytes
{
    uint8_t m_0;          // +0x1b4
    bool    m_1;          // +0x1b5
    uint8_t m_2;          // +0x1b6
    uint8_t m_3;          // +0x1b7 not read
};

// @func 0x00a86f60
// A mode value: sub_0ae52d0(g_15260e8), or when that is 0x40 a 3-bit mask of the settings
// bytes +0x1b5 (bit 0), +0x1b4 (bit 1) and +0x1b6 (bit 2); returned when sub_0acb3b0() is
// 0xf0, otherwise sub_0acb3b0() itself.
uint32_t sub_0a86f60(const Unk_177f750* pMgr)
{
    uint32_t mode = sub_0ae52d0(g_15260e8);
    if (mode == 0x40)
    {
        Rm_ModeBytes b = *(const Rm_ModeBytes*)Rm_Opt(0x1b4);   // one 32-bit load [V]
        mode = b.m_1 | ((b.m_0 != 0) << 1) | ((b.m_2 != 0) << 2);
    }
    if (sub_0acb3b0() == 0xf0)
        return mode;
    return sub_0acb3b0();
}

// @func 0x00a86fd0
// False unless bit 1 of 'flags' is set; then the settings byte +0x173 or +0x171, chosen by the
// byte +0x2d0 of the first final camera g_172db10.
bool sub_0a86fd0(const Unk_177f750* pMgr, uint32_t flags)
{
    if (!(flags & 2))
        return false;
    uint8_t v;
    if (((const uint8_t*)&g_172db10[0])[0x2d0])
        v = *Rm_Opt(0x173);
    else
        v = *Rm_Opt(0x171);
    return v != 0;
}

// @func 0x00a87560
// Copies the camera of view context 0 into its per-view block (+0x310 matrix m_0c0, +0x350
// position with w = 1, +0x360 direction with w = 0, +0x370 valid flag), updates the view
// (sub_0abb640) and clears five words of g_1a793c0.  Called from RenderFrameJob.
void sub_0a87560(Unk_177f750* pMgr)
{
    Unk_RenderViewCtx* pView = (Unk_RenderViewCtx*)pMgr->m_18;
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    uint8_t* pBlock = Rm_ViewBlock(pView);
    *(Unk_Mat44*)(pBlock + 0x310) = pCam->m_0c0;
    __m128 pos = _mm_blend_ps(UnkR_Load(pCam->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    _mm_storeu_ps((float*)(pBlock + 0x350), pos);
    __m128i dir = _mm_blend_epi16(_mm_setzero_si128(), _mm_loadu_si128((const __m128i*)&pCam->m_220), 0x3f);
    _mm_storeu_si128((__m128i*)(pBlock + 0x360), dir);
    pBlock[0x370] = 1;
    sub_0abb640(pView);
    // INFERRED: one 16-byte store and one word: five 32-bit fields of g_1a793c0.
    _mm_storeu_si128((__m128i*)(g_1a793c0 + 0xe0), _mm_setzero_si128());
    *(uint32_t*)(g_1a793c0 + 0xf0) = 0;
}

// @func 0x00a87620
// Empty.  No references.
void sub_0a87620()
{
}

// @func 0x00a87630
// For render-target sets 0x65..0x6c: bind the set, then let the particle manager draw pass
// 0xe with index i (0..7).  The arguments a and c are never read.  Caller sub_0a8ecb0.
void sub_0a87630(Unk_177f750* pMgr, Unk_GfxContext* pCtx, uint32_t a, uint32_t b, void* p, void* q,
                 uint32_t c)
{
    for (uint32_t i = 0; i < 8; i++)
    {
        sub_0abd6e0(g_17a1290, pCtx, 0x65 + i, 0, 0, 0);
        sub_08cd470(g_16970f0, pCtx, b, p, q, 0xe, i);
    }
}

// @func 0x00a87850
// Binds the colour surfaces of sets 6 and 0x94 as RW slots, then binds set 0.  No direct
// references.
void sub_0a87850(Unk_177f750* pMgr, Unk_GfxContext* pCtx)
{
    Rm_BindSetSurfaces(pCtx, 6);
    Rm_BindSetSurfaces(pCtx, 0x94);
    sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, 0);
}

// The block passed to the particle draws and to the g_173f590 passes by sub_0a8ecb0 (on its
// stack at +0x220).  Only the three words sub_0a87910 writes; roles [I].  File-local.
struct Rm_PassState
{
    uint8_t  pad_00[0x18];
    uint32_t m_18;        // +0x18 [V] Unk_CBufferPool::m_count of g_1a74350[0], 0 afterwards
    uint8_t  pad_1c[4];
    void*    m_20;        // +0x20 [V] its m_pEntries
    uint32_t m_28;        // +0x28 [V] its m_scope
};

// *g_173f590 seen through the slots render-mgr.cpp calls (re-read before every call [V]).
static inline Unk_173f590Obj* Rm_173f590()
{
    return (Unk_173f590Obj*)g_173f590;
}

// @func 0x00a87910
// Binds set 9, lets the particle manager draw passes 0 and 2, then (with the first const-buffer
// pool of g_1a74350 copied into the pass state) runs the g_173f590 passes: slot 4, slot 5 for
// passes 0 and 1, slot 6.  The options byte +0x7d0 brackets everything with sub_0b32c90 /
// sub_0b32cf0.  The last argument is never read.  Caller sub_0a8ecb0.
void sub_0a87910(Unk_177f750* pMgr, Unk_GfxContext* pCtx, Unk_RenderViewCtx* pView, uint32_t b,
                 Rm_PassState* p, void* q, void* r, uint32_t unused)
{
    sub_0abd6e0(g_17a1290, pCtx, 9, 0, 0, 0);
    if (*Rm_Opt(0x7d0))
    {
        // INFERRED: an inlined accessor whose result is not used; the call is kept [V 0xa87961].
        GetCurrentFrameNumber();
        sub_0b32c90(pCtx, 0);
    }
    sub_08cd470(g_16970f0, pCtx, b, p, q, 0, 0);
    sub_08cd470(g_16970f0, pCtx, b, p, q, 2, 0);
    const Unk_CBufferPool* pPool = (const Unk_CBufferPool*)g_1a74350;
    p->m_28 = pPool->m_scope;
    p->m_20 = pPool->m_pEntries;
    p->m_18 = pPool->m_count;
    Rm_173f590()->vf_20(pCtx, pView, q, r);
    Rm_173f590()->vf_28(pCtx, pView, p, 0, 0);
    Rm_173f590()->vf_28(pCtx, pView, p, 1, 0);
    Rm_173f590()->vf_30(pCtx);
    p->m_18 = 0;
    if (*Rm_Opt(0x7d0))
        sub_0b32cf0(pCtx);
}

// @func 0x00a87a70
// Binds set 0x95 and lets the particle manager draw pass 0xc.  No direct references.
void sub_0a87a70(Unk_177f750* pMgr, Unk_GfxContext* pCtx, uint32_t a, uint32_t b, void* p, void* q)
{
    sub_0abd6e0(g_17a1290, pCtx, 0x95, 0, 0, 0);
    sub_08cd470(g_16970f0, pCtx, b, p, q, 0xc, 0);
}

// @func 0x00a87ae0
// Draws the HUD list at +0x880 of the frame parameters into the window context.  No direct
// references.
void sub_0a87ae0(Unk_177f750* pMgr, Unk_WindowContext* pWin)
{
    sub_0af1190(pWin, (const Unk_HudDrawList*)(sub_09b1f00() + 0x880));
}

// @func 0x00a87b10
// Empty.  No references.
void sub_0a87b10()
{
}

// @func 0x00a87b20
// True when g_1a94480 says so (sub_0c144b0), otherwise p != NULL and its float +0x8b0 != 0.
bool sub_0a87b20(const void* p)
{
    if (sub_0c144b0(g_1a94480))
        return true;
    if (!p)
        return false;
    return *(const float*)((const uint8_t*)p + 0x8b0) != 0.0f;
}

// @func 0x00a87b70
// Full-screen quad 0x19 reading the depth view of depth target 'index'.  No references.
void sub_0a87b70(Unk_GfxContext* pCtx, uint32_t index)
{
    sub_0a869f0(pCtx);   // inlined in the original [V: same five-sampler sequence]
    sub_0b4b920(pCtx, g_179fb98.m_1a0[1], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    void* tex[1];
    tex[0] = Rm_Targets()->m_depths[index].m_views[0];
    SetPsTextures(pCtx, 0, 1, tex);
    sub_0b90ea0(g_1a79368, pCtx, 0x19, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00a87c70
// As sub_0a87b70 with quad 0x1a and the constant buffer at g_1a75f30 +0x6e8 in slot 0.
// Caller sub_0a8ecb0.
void sub_0a87c70(Unk_GfxContext* pCtx, uint32_t index)
{
    sub_0a869f0(pCtx);   // inlined in the original [V: same five-sampler sequence]
    sub_0b4b920(pCtx, g_179fb98.m_1a0[1], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    void* tex[1];
    tex[0] = Rm_Targets()->m_depths[index].m_views[0];
    SetPsTextures(pCtx, 0, 1, tex);
    void* cb[1];
    cb[0] = *(void**)(g_1a75f30 + 0x6e8);
    SetPsConstantBuffers(pCtx, 0, 1, cb);
    sub_0b90ea0(g_1a79368, pCtx, 0x1a, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00a87d90
// Binds set 0's surfaces and set 5, runs sub_0b87220 for the view, draws quad 0x12 (0x13
// when g_179f820 +0x60 <= 1) from colour target 4 and depth target 1, binds set 5's
// surfaces, and when the byte g_181db24 +0x42 is set copies colour target 121 to 161.
// Caller 0xab49a0.
void sub_0a87d90(Unk_GfxContext* pCtx, const Unk_RenderViewCtx* pView)
{
    Unk_RenderTargetMgr* rt = Rm_Targets();
    Rm_BindSetSurfaces(pCtx, 0);
    sub_0abd6e0(g_17a1290, pCtx, 5, 0, 0, 0);
    sub_0b87220(g_1a75f30, pCtx, pView);
    // UNRESOLVED: the original first stores 0 to tex[0] and then overwrites it.
    void* tex[2];
    tex[0] = rt->m_colors[4].m_view;
    tex[1] = rt->m_depths[1].m_views[0];
    SetPsTextures(pCtx, 0, 2, tex);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    uint32_t shape = g_179f820.field_60 > 1 ? 0x12 : 0x13;
    sub_0b90ea0(g_1a79368, pCtx, shape, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    Rm_BindSetSurfaces(pCtx, 5);
    if (g_181db24[0x42])
        sub_0b2ff30(pCtx, rt->m_colors[121].m_texture, rt->m_colors[161].m_texture);
}

// @func 0x00a87f40
// Unless a hi-res capture pass other than the first is running (m_subPixelIdx in 1..count-1),
// binds set 0's surfaces and set 0x94 and draws quad 0 from colour target 4.  Caller 0xab49a0.
void sub_0a87f40(Unk_GfxContext* pCtx)
{
    int32_t idx = *(const int32_t*)Rm_Opt(0x490);   // m_subPixelIdx
    if (idx > 0 && (uint32_t)idx < (uint32_t)sub_0aebcd0((const Unk_RenderOptions*)g_181a770))
        return;
    Rm_BindSetSurfaces(pCtx, 0);
    sub_0abd6e0(g_17a1290, pCtx, 0x94, 0, 0, 0);
    sub_0a869f0(pCtx);   // inlined in the original [V: same five-sampler sequence]
    void* tex[1];
    tex[0] = Rm_Targets()->m_colors[4].m_view;
    SetPsTextures(pCtx, 0, 1, tex);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0b90ea0(g_1a79368, pCtx, 0, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
}

// Constant buffer of the compute copy in sub_0a880b0, 0x20 bytes (0x18 written) [V].
struct Rm_CopyConstants   // file-local
{
    uint64_t m_00;        // +0x00 0 [V; one 8-byte store]
    uint32_t m_width;     // +0x08 display width [V]
    uint32_t m_height;    // +0x0c display height [V]
    uint32_t m_10;        // +0x10 0 [V]
    uint32_t m_14;        // +0x14 0 [V]
};

// @func 0x00a880b0
// Compute pass over the display (8x8 groups): source view 'pSrc', destination 'pDst', compute
// shader g_1a75f30 +0x300 and a constant block from the allocator at +0x5d8; waits for the
// dispatch label.  Caller sub_0a881f0.
void sub_0a880b0(Unk_GfxContext* pCtx, void* pDst, void* pSrc)
{
    uint32_t width = g_179f820.field_08;
    uint32_t height = g_179f820.field_0c;
    void* pGpu = NULL;
    void* pAlloc = *(void**)(g_1a75f30 + 0x5d8);
    Rm_CopyConstants* pCb = (Rm_CopyConstants*)sub_0b436b0(&pAlloc, 0x20, &pGpu);
    pCb->m_00 = 0;
    pCb->m_width = width;
    pCb->m_height = height;
    pCb->m_10 = 0;
    pCb->m_14 = 0;
    void* pAlloc2 = *(void**)(g_1a75f30 + 0x5d8);
    sub_0b437d0(&pAlloc2, pCtx, pCb, 0x20);
    void* bufs[1] = { pGpu };
    sub_0b31df0(pCtx, 0, 1, bufs);
    void* views[1] = { pSrc };
    sub_0b32210(pCtx, 0, 1, views);
    void* uavs[1] = { pDst };
    sub_0b32230(pCtx, 0, 1, uavs);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x300));
    void* pLabel = NULL;
    sub_0b30340(pCtx, width >> 3, height >> 3, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    sub_0b30870(pCtx);
}

// @func 0x00a881f0
// Screenshot preparation pass (callers sub_0a95470, sub_0a97520): binds set 0x7a, then by the
// settings word +0x104: 0 runs two compute copies (into the UAVs of colour targets 164, from target 4's view, and
// target 109 from the ndgi back buffer); 1 draws quad 0x63 from depth target 1 with the
// camera's near / far distances in pixel constant buffer 2.  Finally binds back buffer 1.
void sub_0a881f0(Unk_GfxContext* pCtx, const Unk_RenderCamera* pCam)
{
    Unk_RenderTargetMgr* rt = Rm_Targets();
    sub_0abd6e0(g_17a1290, pCtx, 0x7a, 0, 0, 0);
    int32_t mode = *(const int32_t*)Rm_Opt(0x104);
    if (mode == 1)
    {
        void* pAlloc = *(void**)(g_1a75f30 + 0x558);
        float* pCb = (float*)sub_0b436b0(&pAlloc, 0x10, NULL);
        pCb[0] = pCam->m_248;
        pCb[1] = pCam->m_24c;
        void* pAlloc2 = *(void**)(g_1a75f30 + 0x558);
        sub_0b437d0(&pAlloc2, pCtx, pCb, 0x10);
        void* cb[1] = { *(void**)(g_1a75f30 + 0x558) };
        SetPsConstantBuffers(pCtx, 2, 1, cb);
        void* tex[1] = { rt->m_depths[1].m_views[0] };
        SetPsTextures(pCtx, 0, 1, tex);
        sub_0a869f0(pCtx);   // inlined in the original
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        sub_0b90ea0(g_1a79368, pCtx, 0x63, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    }
    else if (mode == 0)
    {
        sub_0a880b0(pCtx, rt->m_colors[164].m_uav, rt->m_colors[4].m_view);
        void* pDst = rt->m_colors[109].m_uav;
        sub_0a880b0(pCtx, pDst, sub_0b3dab0(sub_0b3aa60()));
    }
    sub_0abdcb0(rt, pCtx, 1, false);
}

// @func 0x00a88c70
// $cmd::loadcameralens [name: database, not a C++ identifier; placeholder kept].  Console command:
// argv[1..8] are floats parsed into the settings targets g_1a85e50 +0xe18, +0xe20, +0xe1c, +0xe14,
// +0xe24, +0xe28, +0xe58, +0xe5c (through the pointer g_1512ac8), argv[9] an int stored as a bool
// in settings +0x172; then every one of the eight floats is re-applied as a timed setting
// (priority 0xe7, duration 3, blend 1.0) and settings +0x734 is set.  Nothing without arguments.
void sub_0a88c70(int argc, char** argv)
{
    if (argc < 2)
        return;
    sscanf(argv[1], "%f", (float*)(g_1512ac8 + 0xe18));
    if (argc >= 3)
    {
        sscanf(argv[2], "%f", (float*)(g_1512ac8 + 0xe20));
        if (argc >= 4)
        {
            sscanf(argv[3], "%f", (float*)(g_1512ac8 + 0xe1c));
            if (argc >= 5)
            {
                sscanf(argv[4], "%f", (float*)(g_1512ac8 + 0xe14));
                if (argc >= 6)
                {
                    sscanf(argv[5], "%f", (float*)(g_1512ac8 + 0xe24));
                    if (argc >= 7)
                    {
                        sscanf(argv[6], "%f", (float*)(g_1512ac8 + 0xe28));
                        if (argc >= 8)
                        {
                            sscanf(argv[7], "%f", (float*)(g_1512ac8 + 0xe58));
                            if (argc >= 9)
                            {
                                sscanf(argv[8], "%f", (float*)(g_1512ac8 + 0xe5c));
                                if (argc >= 10)
                                {
                                    int32_t v = 0;
                                    sscanf(argv[9], "%d", &v);
                                    *Rm_Opt(0x172) = v != 0;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    int32_t d0 = 3;
    sub_0bca690(0, (float*)(g_1a85e50 + 0xe18), (float*)(g_1a85e50 + 0xe18), 0xe7, &d0, 1.0f);
    int32_t d1 = 3;
    sub_0bca690(0, (float*)(g_1a85e50 + 0xe20), (float*)(g_1a85e50 + 0xe20), 0xe7, &d1, 1.0f);
    int32_t d2 = 3;
    sub_0bca690(0, (float*)(g_1a85e50 + 0xe1c), (float*)(g_1a85e50 + 0xe1c), 0xe7, &d2, 1.0f);
    int32_t d3 = 3;
    sub_0bca690(0, (float*)(g_1a85e50 + 0xe14), (float*)(g_1a85e50 + 0xe14), 0xe7, &d3, 1.0f);
    int32_t d4 = 3;
    sub_0bca690(0, (float*)(g_1a85e50 + 0xe24), (float*)(g_1a85e50 + 0xe24), 0xe7, &d4, 1.0f);
    int32_t d5 = 3;
    sub_0bca690(0, (float*)(g_1a85e50 + 0xe28), (float*)(g_1a85e50 + 0xe28), 0xe7, &d5, 1.0f);
    int32_t d6 = 3;
    sub_0bca690(0, (float*)(g_1a85e50 + 0xe58), (float*)(g_1a85e50 + 0xe58), 0xe7, &d6, 1.0f);
    int32_t d7 = 3;
    sub_0bca690(0, (float*)(g_1a85e50 + 0xe5c), (float*)(g_1a85e50 + 0xe5c), 0xe7, &d7, 1.0f);
    *Rm_Opt(0x734) = 1;
}

// @func 0x00a88f50
// RenderDepthOnlyPass [name: database].  Clears set 2's depth target, draws particles, sets the
// settings-dependent states, then draws the scene through sub_0ab33a0 (pass 0, mode 0xc).
void RenderDepthOnlyPass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    Unk_RenderTargetMgr* rt = Rm_Targets();
    sub_0abd6e0(g_17a1290, p->m_pCtx, 2, 0, 0, 0);
    sub_0b30fa0(p->m_pCtx, rt->m_sets[2].m_depth->m_surfaces, 3, 0, 1, 1.0f);
    Rm_DrawParticles(p, Rm_Buffers(p)->m_30);
    if (*Rm_Opt(0x7d0))
    {
        sub_0b32b60(p->m_pCtx, 0);
        sub_0b32c90(p->m_pCtx, 0);
        if (*Rm_Opt(0x800))
            sub_0b32d40(p->m_pCtx);
        sub_0b311e0(p->m_pCtx, 1);
    }
    else
    {
        sub_0b311e0(p->m_pCtx, 0);
    }
    const Rm_JobBuffers* b = Rm_Buffers(p);
    sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 0, 0xc, b->m_28, b->m_30, b->m_48, p->m_18, p->m_20,
                (void*)p->m_88, p->m_40, p->m_48, p->m_50, p->m_58, b->m_08, p->m_c0, &p->m_c4, &p->m_d0,
                &p->m_c8, 0);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a891e0
// FinalizeDepthOnlyPass [name: database].  With options +0x7d0 set: binds depth target 0 alone
// with a viewport of its size (1.0 for a zero dimension), decompresses it and (unless +0x7d1)
// copies it with sub_0abe240.  Then decompresses set 38's depth, writes label +0x28 of
// g_180cb98 (+0x7d1 set) or runs sub_0b314a0 on depth targets 2 and 1, binds set 0x26, and runs
// the g_1959c20 pass when the conditions of FinalizeGBufferPass hold.
void FinalizeDepthOnlyPass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    const uint8_t* opt = Rm_FrameOpt(p);
    if (opt[0x7d0])
    {
        sub_0b32cf0(p->m_pCtx);
        if (*Rm_Opt(0x800))
            sub_0b32d50(p->m_pCtx);
    }
    Rm_DrawParticles(p, Rm_Buffers(p)->m_30);
    Unk_RenderTargetMgr* rt = Rm_Targets();
    if (opt[0x7d0])
    {
        Unk_GfxContext* c = p->m_pCtx;
        Unk_RtDepthTarget* d = &rt->m_depths[0];
        sub_0b2f840(c, 0, NULL, d->m_surfaces, -1);
        sub_0b30060(c, 0.0f, 0.0f, d->m_width ? (float)d->m_width : 1.0f,
                    d->m_height ? (float)d->m_height : 1.0f, 0.0f, 1.0f);
        sub_0abcb20(d, c, 0, 0);
        sub_0b30a70(p->m_pCtx, d->m_surfaces, 0, 1, true);
        sub_0dfbb30((Unk_GnmxGfxContext*)p->m_pCtx, 0x2c);
        if (!opt[0x7d1])
        {
            sub_0abe240(rt, p->m_pCtx, 1, 0);
            sub_0b30590(p->m_pCtx);
        }
    }
    sub_0b30a70(p->m_pCtx, rt->m_sets[38].m_depth->m_surfaces, 0, 1, false);
    if (opt[0x7d1])
    {
        *(uint32_t*)((uint8_t*)g_180cb98 + 0x28) = 0;
        sub_0b311a0(p->m_pCtx, (uint8_t*)g_180cb98 + 0x28, 1);
    }
    else
    {
        sub_0b314a0(p->m_pCtx, rt->m_depths[2].m_surfaces, rt->m_depths[1].m_surfaces);
    }
    sub_0abd6e0(g_17a1290, p->m_pCtx, 0x26, 0, 0, 0);
    sub_0b311e0(p->m_pCtx, 0);
    sub_0abd6a0(rt, p->m_pCtx, 1);
    if (!opt[0x7d1] && p->m_80[0x1c0] && sub_0a65ea0(sub_0abb420(p->m_pView)))
    {
        sub_0a869f0(p->m_pCtx);   // inlined in the original
        sub_0b10480(g_1959c20, p->m_pCtx, p->m_38);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a895e0
// RenderGBufferPass [name: database].  Binds set 0x2e, draws through sub_0ab33a0 (pass 1, mode 3)
// with a 0x290-byte copy of job +0x58 (allocation context 0x34, never freed here) whose +0x140
// is replaced by depth target 1's depth view.
void RenderGBufferPass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    Unk_RenderTargetMgr* rt = Rm_Targets();
    sub_0abd6e0(g_17a1290, p->m_pCtx, 0x2e, 0, 0, 0);
    Unk_AllocContext ac = { 0x34 };
    uint8_t* pCopy = (uint8_t*)sub_0c81190(0x290, &ac);
    memcpy(pCopy, p->m_58, 0x290);
    *(void**)(pCopy + 0x140) = rt->m_depths[1].m_views[0];
    Rm_DrawParticles(p, Rm_Buffers(p)->m_30);
    sub_0b311e0(p->m_pCtx, 0);
    if (*Rm_Opt(0x7d0))
        sub_0b32c90(p->m_pCtx, 0);
    const Rm_JobBuffers* b = Rm_Buffers(p);
    sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 1, 3, b->m_28, b->m_30, b->m_48, p->m_18, p->m_20,
                (void*)p->m_88, p->m_40, p->m_48, p->m_50, pCopy, b->m_08, p->m_c0, &p->m_c4, &p->m_d0,
                &p->m_c8, 0);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a899b0
// ResolveMsaaDepthBuffer [name: database].  Unless options +0x7d1: copies depth 1 to 0x17 and
// 0x17 to 0x18 (sub_0b28670 true) or 1 to 0x18 (sub_0abeb20), between sub_0b30860/sub_0b30870.
// Then particles, states, set 8 and the scene through sub_0ab33a0 (pass 0x18, mode 0xb).
void ResolveMsaaDepthBuffer(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    Unk_RenderTargetMgr* rt = Rm_Targets();
    if (!Rm_FrameOpt(p)[0x7d1])
    {
        sub_0b30860(p->m_pCtx);
        if (sub_0b28670())
        {
            sub_0abe6b0(rt, p->m_pCtx, 0x17, 1);
            sub_0abe6b0(rt, p->m_pCtx, 0x18, 0x17);
        }
        else
        {
            sub_0abeb20(rt, p->m_pCtx, 0x18, 1);
        }
        sub_0b30870(p->m_pCtx);
    }
    Rm_DrawParticles(p, Rm_Buffers(p)->m_30);
    if (*Rm_Opt(0x7d0))
    {
        sub_0b32b60(p->m_pCtx, 0);
        sub_0b32c90(p->m_pCtx, 0);
    }
    sub_0b311e0(p->m_pCtx, 0);
    sub_0abd6e0(g_17a1290, p->m_pCtx, 8, 0, 0, 0);
    const Rm_JobBuffers* b = Rm_Buffers(p);
    sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 0x18, 0xb, b->m_28, b->m_30, b->m_48, p->m_18, p->m_20,
                (void*)p->m_88, p->m_40, p->m_48, p->m_50, p->m_58, b->m_08, p->m_c0, &p->m_c4, &p->m_d0,
                &p->m_c8, 0);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a89de0
// RenderGBufferParticles [name: database].  Binds set 0x2e, draws particles, sub_0abd6a0(3),
// then one of three resolves chosen by g_181db24 bytes +0x4e, +0x4f (one 16-bit load), +0x50.
void RenderGBufferParticles(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0abd6e0(g_17a1290, p->m_pCtx, 0x2e, 0, 0, 0);
    Rm_DrawParticles(p, Rm_Buffers(p)->m_30);
    sub_0abd6a0(Rm_Targets(), p->m_pCtx, 3);
    if (g_181db24[0x4e])
        sub_0abdd50(g_17a1290, p->m_pCtx, 5, 0, 0);
    else if (g_181db24[0x4f])
        sub_0abe000(Rm_Targets(), p->m_pCtx, 6);
    else if (g_181db24[0x50])
        sub_0abe000(Rm_Targets(), p->m_pCtx, 7);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a89f30
// RenderSpecularIbl [name: database].  Ambient shadows (g_1961cd8: sub_0b26220, sub_0b26550),
// optional resolve of set 0x3f, and with settings +0x21a the IBL pass into set 0x46 (its
// surfaces cleared to (0, 0, 0, 1) first).
void RenderSpecularIbl(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0b26220((Unk_AmbientShadows*)g_1961cd8, p->m_pCtx, (const Unk_AmbientOccluderLists*)p->m_88,
                (const Unk_RenderCamera*)p->m_38);
    sub_0b26550((Unk_AmbientShadows*)g_1961cd8, p->m_pCtx, p->m_88, p->m_38);
    if (g_181db24[0x1c])
        sub_0abdd50(g_17a1290, p->m_pCtx, 0x3f, 0, 1);
    if (*Rm_Opt(0x21a))
    {
        sub_0abd6e0(g_17a1290, p->m_pCtx, 0x46, 0, 0, 0);
        Unk_Vec4f color = { { 0.0f, 0.0f, 0.0f, 1.0f } };
        Rm_ClearSetSurfaces(p->m_pCtx, 0x46, &color);
        sub_0ab4c80(g_179faf8, p->m_pCtx, p->m_pView, p->m_20);
        sub_0abeb80(g_17a1290, p->m_pCtx, 0x46, 0, 0, 1);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8a270
// RenderSunlightShadow [name: database].  With settings +0x153: one sun shadow cascade (job +0x90)
// of g_1a7b050.  Cascade 0 clears the shadow depth target (set 0x3a/0x3b/0x3c by frame +0x170)
// unless its camera's +0x276 is set while settings +0x151 is set; then viewport constants
// (colour target 4's size), the sun frustum, particles, set binding with the cascade as slice,
// a scissor (settings +0x175: the cascade's eight corner points mapped to the shadow map with a
// 3-texel margin, plus an outline polygon; otherwise the full 4096x2048 / 2560x1280 / target
// size) and the scene (pass 6, mode 1).
// Original behaviour kept: for cascade 0 a NULL camera is dereferenced (+0x276) [V 0xa8a300].
void RenderSunlightShadow(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    int32_t mode = *(const int32_t*)(sub_09b1f00() + 0x170);
    uint32_t set = mode == 2 ? 0x3c : ((mode != 1) | 0x3a);
    if (*Rm_Opt(0x153))
    {
        Unk_RenderTargetMgr* rt = Rm_Targets();
        uint32_t cascade = p->m_90;
        const Unk_RenderCamera* pCam = *(const Unk_RenderCamera* const*)(&g_1a7b050 + 0x30 + (uint64_t)cascade * 8);
        if (cascade == 0 && ((pCam && !*Rm_Opt(0x151)) || !pCam->m_276))
            sub_0b30fa0(p->m_pCtx, rt->m_sets[set].m_depth->m_surfaces, 1, 0,
                        *(const uint32_t*)(&g_1a7b050 + 0xb0), 1.0f);
        Unk_ViewportConsts consts;
        sub_0b95580(&consts, pCam, NULL, NULL);
        Unk_RtColorTarget* t = &rt->m_colors[4];
        float size[2];
        size[0] = t->m_width ? (float)t->m_width : 1.0f;
        size[1] = t->m_height ? (float)t->m_height : 1.0f;
        sub_0b95b50(&consts, size);
        Unk_ViewFrustum frustum;
        MakeSunShadowViewFrustum(&frustum, pCam, (const Unk_RenderCamera*)p->m_38,
                                 (const Unk_SunLightInfo*)p->m_pView->m_10);
        Rm_DrawParticles(p, &consts);
        sub_0abd6e0(g_17a1290, p->m_pCtx, set, p->m_90, 0, 0);
        uint8_t scissor = *Rm_Opt(0x175);
        sub_0b311e0(p->m_pCtx, *Rm_Opt(0x42c));
        // Render-target manager +0x7a44 / +0x7a48: shadow map size for mode 1 (not declared in
        // Unk_RenderTargetMgr) [V 0xa8a4bb].
        int32_t m = *(const int32_t*)(sub_09b1f00() + 0x170);
        uint32_t w = m == 2 ? 0x1000 : (m == 1 ? *(const uint32_t*)(g_17a1290 + 0x7a44) : 0xa00);
        m = *(const int32_t*)(sub_09b1f00() + 0x170);
        uint32_t h = m == 2 ? 0x800 : (m == 1 ? *(const uint32_t*)(g_17a1290 + 0x7a48) : 0x500);
        if (scissor)
        {
            const __m128* pts = *(const __m128* const*)(&g_1a7b050 + 0x4e0) + (int64_t)(int32_t)p->m_90 * 8;
            __m128 lo = _mm_min_ps(pts[0], pts[1]);
            __m128 hi = _mm_max_ps(pts[0], pts[1]);
            for (int i = 2; i < 8; i++)
            {
                lo = _mm_min_ps(lo, pts[i]);
                hi = _mm_max_ps(hi, pts[i]);
            }
            float fw = (float)w;
            float fh = (float)h;
            int32_t x0 = (int32_t)(fw * (lo[0] * 0.5f + 0.5f) + -3.0f);
            int32_t y0 = (int32_t)(fh * (lo[1] * 0.5f + 0.5f) + -3.0f);
            uint32_t x1 = (uint32_t)(int32_t)(fw * (hi[0] * 0.5f + 0.5f) + 3.0f);
            uint32_t y1 = (uint32_t)(int32_t)(fh * (hi[1] * 0.5f + 0.5f) + 3.0f);
            if (x0 < 0)
                x0 = 0;
            if (x1 > w)
                x1 = w;
            if (y0 < 0)
                y0 = 0;
            if (y1 > h)
                y1 = h;
            sub_0b301b0(p->m_pCtx, x0, y0, x1, y1);
            int32_t count = 0;
            CreateOutlinePolygon((const Unk_Vec4f*)pts, &count,
                                 *(void* const*)(&g_1a7b050 + 0x460 + (uint64_t)p->m_90 * 8), 1.002f);
            sub_0b9f550(&g_1a7b050, p->m_pCtx, p->m_90, count);
        }
        else
        {
            sub_0b301b0(p->m_pCtx, 0, 0, w, h);
        }
        sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 6, 1, pCam, &consts, &frustum, p->m_18, p->m_20,
                    (void*)p->m_88, p->m_40, p->m_48, p->m_50, p->m_58,
                    *(void* const*)(&g_1a7b050 + 0x530), p->m_c0, &p->m_c4, &p->m_d0, &p->m_c8, 0);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8a7c0
// ResolveSunlightShadow [name: database].  Decompresses the sun shadow depth of set 0x3a, 0x3b or
// 0x3c (frame +0x170: 1, other, 2), binds set 0x4b and runs sub_0b9f2a0 on g_1a7b050.
void ResolveSunlightShadow(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    int32_t mode = *(const int32_t*)(sub_09b1f00() + 0x170);
    uint32_t set = mode == 2 ? 0x3c : (mode != 1 ? 0x3b : 0x3a);
    Unk_RenderTargetMgr* rt = Rm_Targets();
    sub_0b30a70(p->m_pCtx, rt->m_sets[set].m_depth->m_surfaces, 0,
                *(const uint32_t*)(&g_1a7b050 + 0xb0), false);
    sub_0abd6e0(g_17a1290, p->m_pCtx, 0x4b, 0, 0, 0);
    Unk_Mat44 mat = *(const Unk_Mat44*)p->m_38;
    sub_0b9f2a0(&g_1a7b050, p->m_pCtx, p->m_60, &mat, p->m_pView, sub_09b1f00());
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8a900
// RenderLocalShadowPrePass [name: database].  Clears the local shadow depth targets: sets 0x3d..0x41
// by the larger of the view object's +0x784 and frame +0x868 (signed compares after an unsigned
// max), with 1, 2, 4, 8 or 16 slices from the view object's +0x784 alone; then set 0x42/0x43 with
// 12/48 slices by its +0x788.
void RenderLocalShadowPrePass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    Unk_GfxContext* c = p->m_pCtx;
    // The view object's +0x784 / +0x788 (Unk_0a65ea0Obj in unk/ndlib-fx.h declares only +0x780).
    const uint8_t* o = (const uint8_t*)sub_0abb420(p->m_pView);
    uint32_t a = *(const uint32_t*)(sub_09b1f00() + 0x868);
    uint32_t n = *(const uint32_t*)(o + 0x784);
    if (n < a)
        n = a;
    int32_t sn = (int32_t)n;
    uint32_t set;
    if (sn < 2)
        set = 0x3d;
    else if (sn == 2)
        set = 0x3e;
    else if (sn < 5)
        set = 0x3f;
    else
        set = 0x40 | (sn > 8);
    uint32_t m = *(const uint32_t*)((const uint8_t*)sub_0abb420(p->m_pView) + 0x784);
    uint32_t count;
    if (m < 2)
        count = 1;
    else if (m == 2)
        count = 2;
    else if (m < 5)
        count = 4;
    else
        count = (m > 8) * 8 + 8;
    Unk_RenderTargetMgr* rt = Rm_Targets();
    sub_0b30fa0(c, rt->m_sets[set].m_depth->m_surfaces, 1, 0, count, 1.0f);

    c = p->m_pCtx;
    uint32_t k = *(const uint32_t*)((const uint8_t*)sub_0abb420(p->m_pView) + 0x788);
    uint32_t count2 = *(const uint32_t*)((const uint8_t*)sub_0abb420(p->m_pView) + 0x788) < 3 ? 0xc : 0x30;
    uint32_t set2 = k < 3 ? 0x42 : 0x43;
    sub_0b30fa0(c, rt->m_sets[set2].m_depth->m_surfaces, 1, 0, count2, 1.0f);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8aac0
// RenderReflectiveShadowMap [name: database].  Clears set 0x2f (depth 1.0, colours 0), builds
// the light's camera (sub_0a62c60), replaces job +0x58 by a cleared 0x290-byte copy (context
// 0x32, aligned 16) whose +0x40 is the light's +0xd0 -> +0x10, sets up 256 x 256 viewport
// constants and a local shadow frustum, draws particles and the scene (pass 0x10, mode 5).
void RenderReflectiveShadowMap(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    Unk_RenderTargetMgr* rt = Rm_Targets();
    sub_0abd6e0(g_17a1290, p->m_pCtx, 0x2f, 0, 0, 0);
    sub_0b30fa0(p->m_pCtx, rt->m_sets[0x2f].m_depth->m_surfaces, 1, 0, 1, 1.0f);
    Unk_Vec4f color = { { 0.0f, 0.0f, 0.0f, 0.0f } };
    Rm_ClearSetSurfaces(p->m_pCtx, 0x2f, &color);

    Unk_RenderCamera cam;
    sub_0a62c60((const Unk_RuntimeLight*)p->m_98, *(const Unk_LocalShadowInfo* const*)(p->m_88 + 0xe0), &cam);
    Unk_AllocContext ac = { 0x32 };
    uint8_t* pCopy = (uint8_t*)sub_0c81270(0x290, &ac, 16);
    memset(pCopy, 0, 0x290);
    memcpy(pCopy, p->m_58, 0x290);
    p->m_58 = pCopy;
    *(void**)(pCopy + 0x40) = *(void* const*)(*(const uint8_t* const*)((const uint8_t*)p->m_98 + 0xd0) + 0x10);

    Unk_ViewportConsts consts;
    sub_0b95580(&consts, &cam, NULL, NULL);
    float size[2] = { 256.0f, 256.0f };
    sub_0b95b50(&consts, size);
    Unk_ViewFrustum frustum;
    MakeLocalShadowViewFrustum(&frustum, &cam, (const Unk_RenderCamera*)p->m_38,
                               (const Unk_LocalShadowInfo*)p->m_pView->m_10);
    Rm_DrawParticles(p, &consts);
    sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 0x10, 5, &cam, &consts, &frustum, p->m_18, p->m_20,
                (void*)p->m_88, p->m_40, p->m_48, p->m_50, p->m_58, NULL, p->m_c0, &p->m_c4, &p->m_d0,
                &p->m_c8, 1);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8aea0
// FinalizeReflectiveShadowMap [name: database].  Clears set 0x2f, binds its surfaces (mode 1),
// optional resolve 8 or 9, sets the states and runs the g_1959c20 pass for the light at +0x98
// (job +0x80 float +0x1dc is passed but unused by sub_0b10320).
void FinalizeReflectiveShadowMap(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0abeb80(g_17a1290, p->m_pCtx, 0x2f, 0, 0, 1);
    Rm_BindSetSurfaces(p->m_pCtx, 0x2f, 1);
    sub_0abd6a0(Rm_Targets(), p->m_pCtx, 2);
    if (g_181db24[3])
        sub_0abdd50(g_17a1290, p->m_pCtx, 8, 0, 0);
    else if (g_181db24[4])
        sub_0abdd50(g_17a1290, p->m_pCtx, 9, 0, 0);
    sub_0b4b920(p->m_pCtx, g_179fb98.m_1a0[0], 0);
    sub_0b4b980(p->m_pCtx, g_179fb98.m_108[0]);
    sub_0b4b840(p->m_pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    sub_0a869f0(p->m_pCtx);   // inlined in the original
    sub_0b0ff40(g_1959c20, p->m_pCtx);
    sub_0b10060(g_1959c20, p->m_pCtx, p->m_pView, p->m_98);
    sub_0b10320(g_1959c20, p->m_pCtx, *(const float*)(p->m_80 + 0x1dc));
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8b0b0
// RenderRainOccludersShadowMap [name: database].  When rain is active (sub_0a87b20 inlined on
// job +0x80): clears set 157's depth, initialises a scene view (kind 2) for the rain camera at
// job +0xb8 with the rain vector of sub_0c0f630, sizes its viewport constants from depth target
// 21 (1.0 for a zero dimension), draws particles and the occluders (pass 6, mode 2) into set 0x9d.
void RenderRainOccludersShadowMap(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    if (sub_0a87b20(p->m_80))
    {
        Unk_RenderTargetMgr* rt = Rm_Targets();
        sub_0b30fa0(p->m_pCtx, rt->m_sets[157].m_depth->m_surfaces, 1, 0, 1, 1.0f);
        const Unk_RenderCamera* pCam = p->m_b8;
        Unk_Vec4f rain;
        float f;
        sub_0c0f630(g_1a94480, 0, &rain, &f);

        // Unk_SceneView (unk/render.h) built on the stack: the inline constructor clears +0x00
        // (one byte), +0x08..+0x17 and +0x20 [V 0xa8b190..0xa8b1a4]; +0x48 is the frustum
        // ('m_pFrustum', allocated by sub_0ab1140).
        Unk_SceneView view;
        uint8_t* pv = (uint8_t*)&view;
        pv[0] = 0;
        memset(pv + 0x08, 0, 0x10);
        view.m_20 = NULL;
        sub_0ab10b0((Unk_ab10b0*)&view);
        sub_0ab1140(&view, 2, pCam, p->m_10, p->m_pView, 0.0f, NULL, &rain, NULL, NULL, 0);
        sub_0b95580(view.m_pViewportConsts, pCam, NULL, NULL);
        Unk_RtDepthTarget* d = &rt->m_depths[21];
        float size[2];
        size[0] = d->m_width ? (float)d->m_width : 1.0f;
        size[1] = d->m_height ? (float)d->m_height : 1.0f;
        sub_0b95b50(view.m_pViewportConsts, size);
        Rm_DrawParticles(p, view.m_pViewportConsts);
        sub_0abd6e0(g_17a1290, p->m_pCtx, 0x9d, 0, 0, 0);
        sub_0b311e0(p->m_pCtx, 0);
        sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 6, 2, pCam, view.m_pViewportConsts,
                    *(void**)(pv + 0x48), p->m_18, p->m_20, (void*)p->m_88, p->m_40, p->m_48, p->m_50,
                    p->m_58, *(void**)(pv + 0x08), p->m_c0, &p->m_c4, &p->m_d0, &p->m_c8, 0);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// Cube-face bases of the omni shadow cameras: per face the camera direction (+0x220), right
// (+0x200) and up (+0x210) axes, 0x30 bytes per face at 0x178c640, built on first use under the
// guard 0x178c760 [V 0xa8bff8..0xa8c0e1].  The single-float loads leave y, z, w zero; two of the
// vectors have w = 1 (rodata 0x1169890, 0x11698b0).  File-local.
struct Rm_CubeFaceBases   // file-local
{
    Unk_Vec4f m_v[6][3];
    Rm_CubeFaceBases()
    {
        static const Unk_Vec4f kPosX = { { 1.0f, 0.0f, 0.0f, 0.0f } };
        static const Unk_Vec4f kNegX = { { -1.0f, 0.0f, 0.0f, 0.0f } };
        static const Unk_Vec4f kPosY = { { 0.0f, 1.0f, 0.0f, 1.0f } };
        static const Unk_Vec4f kNegY = { { 0.0f, -1.0f, 0.0f, -1.0f } };
        static const Unk_Vec4f kPosZ = { { 0.0f, 0.0f, 1.0f, 0.0f } };
        static const Unk_Vec4f kNegZ = { { 0.0f, 0.0f, -1.0f, 0.0f } };
        m_v[0][0] = kPosX; m_v[0][1] = kPosZ; m_v[0][2] = kPosY;
        m_v[1][0] = kNegX; m_v[1][1] = kNegZ; m_v[1][2] = kPosY;
        m_v[2][0] = kPosY; m_v[2][1] = kNegX; m_v[2][2] = kNegZ;
        m_v[3][0] = kNegY; m_v[3][1] = kNegX; m_v[3][2] = kPosZ;
        m_v[4][0] = kPosZ; m_v[4][1] = kNegX; m_v[4][2] = kPosY;
        m_v[5][0] = kNegZ; m_v[5][1] = kPosX; m_v[5][2] = kPosY;
    }
};

// Local shadow count of a view: the larger (unsigned) of the view object's +0x784 and frame
// parameters +0x868, then compared signed [V 0xa8b6a6..0xa8b6d6, as in RenderLocalShadowPrePass].
static inline int32_t Rm_LocalShadowCount(const Unk_RenderViewCtx* pView)
{
    const uint8_t* o = (const uint8_t*)sub_0abb420(pView);
    uint32_t a = *(const uint32_t*)(sub_09b1f00() + 0x868);
    uint32_t n = *(const uint32_t*)(o + 0x784);
    if (n < a)
        n = a;
    return (int32_t)n;
}

// @func 0x00a8b580
// RenderSpotShadow [name: database, job-name record].  Builds the spot light's camera
// (sub_0a62c60), gives the light (+0xc8) a 0x40-byte matrix block (context 0x34, aligned 16),
// binds slice 'slot' (+0x62) of local shadow set 0x3d..0x41, builds a scene view (kind 0) sized
// from colour target 4 and draws particles and the scene (pass 7, mode 0, light +0x6c bit 4).
// Then stores the camera's +0xc0 matrix at light +0xc8, near / far at +0xc0 / +0xc4, projection
// row 2 / row 3 z at +0xb0 / +0xb4.  When light +0x6c has bits 3 and 4: if the view has a
// selected light (sub_0a65ea0) fills the job's +0x70 pass constants from that light and the
// options +0x710..+0x720, and points the job's +0x58 block at colour target 25, depth target
// 7 / 0x11..0x14 (by the local shadow count) and the selected light's +0xd0 -> +0x10; then
// cbuffer key 0x96e0ac93 on job +0x40 and a particle draw with only job +0x70.
// Original behaviour kept: a selected-light index >= 0x1fa0 or a NULL light table gives a
// NULL light that is dereferenced.
void RenderSpotShadow(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    Unk_RenderCamera cam;
    sub_0a62c60((const Unk_RuntimeLight*)p->m_98, *(const Unk_LocalShadowInfo* const*)(p->m_88 + 0xe0), &cam);
    Unk_AllocContext ac = { 0x34 };
    void* pMat = sub_0c81270(0x40, &ac, 0x10);
    *(void**)((uint8_t*)p->m_98 + 0xc8) = pMat;

    Unk_GfxContext* c = p->m_pCtx;
    int32_t n = Rm_LocalShadowCount(p->m_pView);
    uint32_t set;
    if (n < 2)
        set = 0x3d;
    else if (n == 2)
        set = 0x3e;
    else if (n < 5)
        set = 0x3f;
    else
        set = 0x40 | (n > 8);
    sub_0abd6e0(g_17a1290, c, set, ((const uint8_t*)p->m_98)[0x62], 0, false);
    sub_0b311e0(p->m_pCtx, *Rm_Opt(0x42c));

    // Unk_SceneView on the stack with its inline constructor (as in RenderRainOccludersShadowMap).
    Unk_SceneView view;
    uint8_t* pv = (uint8_t*)&view;
    pv[0] = 0;
    memset(pv + 0x08, 0, 0x10);
    view.m_20 = NULL;
    sub_0ab10b0((Unk_ab10b0*)&view);
    sub_0ab1140(&view, 0, &cam, p->m_10, p->m_pView, 0.0f, NULL, NULL, NULL, NULL, 0);
    sub_0b95580(view.m_pViewportConsts, &cam, NULL, NULL);
    Unk_RtColorTarget* t = &Rm_Targets()->m_colors[4];
    float size[2];
    size[0] = t->m_width ? (float)t->m_width : 1.0f;
    size[1] = t->m_height ? (float)t->m_height : 1.0f;
    sub_0b95b50(view.m_pViewportConsts, size);
    view.sub_0ab10c0((const uint8_t*)p->m_pView->m_10, 1, p->m_88);
    Rm_DrawParticles(p, view.m_pViewportConsts);
    uint32_t bit4 = (*(const uint32_t*)((const uint8_t*)p->m_98 + 0x6c) >> 4) & 1;
    sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 7, 0, &cam, view.m_pViewportConsts,
                *(void**)(pv + 0x48), p->m_18, p->m_20, (void*)p->m_88, p->m_40, p->m_48, p->m_50,
                p->m_58, *(void**)(pv + 0x08), p->m_c0, &p->m_c4, &p->m_d0, &p->m_c8, bit4);

    // The light is const in the job block; the original writes through it [V 0xa8b9b1..0xa8ba29].
    uint8_t* l = (uint8_t*)p->m_98;
    **(Unk_Mat44**)(l + 0xc8) = cam.m_0c0;
    *(float*)(l + 0xc0) = cam.m_248;
    *(float*)(l + 0xc4) = cam.m_24c;
    *(float*)(l + 0xb0) = ((const float*)&cam.m_080.row[2])[2];
    *(float*)(l + 0xb4) = ((const float*)&cam.m_080.row[3])[2];
    if ((*(const uint32_t*)(l + 0x6c) & 0x18) == 0x18)
    {
        Unk_RenderViewCtx* pView = p->m_pView;
        uint8_t* pBlock = (uint8_t*)p->m_58;
        uint8_t* pc = (uint8_t*)p->m_70;   // pass constants (0x290 bytes)
        if (sub_0a65ea0(sub_0abb420(pView)))
        {
            const uint8_t* s = (const uint8_t*)pView->m_10;
            const Unk_RuntimeLightList* pList = (const Unk_RuntimeLightList*)sub_0abb420(pView);
            uint32_t idx = *(const uint32_t*)((const uint8_t*)pList + 0x780);
            const uint8_t* L = NULL;
            if (idx < 0x1fa0 && pList->m_lights)
                L = (const uint8_t*)pList->m_lights[idx];
            *(Unk_Vec4f*)(pc + 0x1d0) = *(const Unk_Vec4f*)(L + 0xf0);
            *(Unk_Vec4f*)(pc + 0x1f0) = *(const Unk_Vec4f*)(L + 0x100);
            __m128 negDir = _mm_sub_ps(_mm_setzero_ps(), _mm_loadu_ps((const float*)(L + 0x20)));
            _mm_storeu_ps((float*)(pc + 0x1e0), _mm_blend_ps(negDir, _mm_setzero_ps(), 8));
            *(Unk_Vec4f*)(pc + 0x200) = *(const Unk_Vec4f*)(L + 0x10);
            *(Unk_Vec4f*)(pc + 0x210) = *(const Unk_Vec4f*)(L + 0x40);
            float lFar = *(const float*)(L + 0xc4);
            float lNear = *(const float*)(L + 0xc0);
            float f88 = *(const float*)(L + 0x88);
            float range = lFar - lNear;
            float zA = lFar / range;
            float zB = -(lFar * lNear) / range;
            float w220 = f88;
            const float* pW260 = (const float*)(L + 0x8c);
            if (f88 == 0.0f)
            {
                w220 = *(const float*)(s + 0x340);
                pW260 = (const float*)(s + 0x344);
            }
            float* d = (float*)(pc + 0x220);
            d[0] = (float)L[0x62];
            d[1] = zA;
            d[2] = zB;
            d[3] = w220;
            const Unk_Mat44* pM = *(const Unk_Mat44* const*)(L + 0xc8);
            if (pM)
            {
                // Columns 0, 1 and 3 of the light's matrix (the transpose's rows 0, 1, 3)
                // [V 0xa8bb94..0xa8bbff: the third store gathers the w lanes].
                const float* m = (const float*)pM;
                float* o = (float*)(pc + 0x230);
                for (int r = 0; r < 4; r++)
                {
                    o[r] = m[r * 4 + 0];
                    o[4 + r] = m[r * 4 + 1];
                    o[8 + r] = m[r * 4 + 3];
                }
            }
            float* e = (float*)(pc + 0x260);
            e[0] = *(const float*)(L + 0x80);
            e[1] = *(const float*)(L + 0x84);
            e[2] = *(const float*)(L + 0x54);
            e[3] = *pW260;
            const float s720 = *(const float*)Rm_Opt(0x720);
            const float s710 = *(const float*)Rm_Opt(0x710);
            const float s714 = *(const float*)Rm_Opt(0x714);
            float* g = (float*)(pc + 0x270);   // x and w kept
            g[1] = 1.0f;
            g[2] = s720;
            float* h = (float*)(pc + 0x280);
            h[0] = s720 * s710 * s714 / (s710 - s714);
            h[1] = s720 * s714 / (s714 - s710);
            h[2] = *(const float*)Rm_Opt(0x71c);
            h[3] = *(const float*)Rm_Opt(0x718);

            Unk_RenderTargetMgr* rt = Rm_Targets();
            *(void**)(pBlock + 0x28) = rt->m_colors[25].m_view;
            int32_t k = Rm_LocalShadowCount(pView);
            uint32_t depth;
            if (k < 2)
                depth = 7;
            else if (k == 2)
                depth = 0x11;
            else if (k < 5)
                depth = 0x12;
            else
                depth = 0x13 + (k > 8);
            *(void**)(pBlock + 0x30) = rt->m_depths[depth].m_views[0];
            *(void**)(pBlock + 0x40) = *(void* const*)(*(const uint8_t* const*)(L + 0xd0) + 0x10);
        }
        sub_0b63aa0((Unk_CBufferPool*)p->m_40, 0x96e0ac93);
        Rm_ParticleDrawArgs args = {};
        args.m_08[2] = p->m_70;
        sub_0b63030((uint8_t*)p->m_40, p->m_pCtx2, &args, NULL, true);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8be10
// RenderOmniShadow [name: database, job-name record].  One cube face (job +0x90) of an omni
// light (job +0x98): sets the depth-stencil, rasteriser and blend states, clamps the light's far
// distance (+0x3c) to the view settings' +0xf8 (when the near distance +0x2c is larger: prints
// 'Light found with zero radius' on channel 2 and uses near + 0.01), binds slice
// face + 6 * slot of set 0x42 (0x43 when the view object's +0x788 >= 3), builds a 90-degree
// camera at the light position from the face table, a scene view (kind 0) sized from the
// current target size (g_17a1290 +0x1a6/+0x1a8), draws particles and the scene (pass 7,
// mode 0).  Face 0 stores the camera projection's row 2 / row 3 z in light +0xb0 / +0xb4.
void RenderOmniShadow(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    const Unk_RuntimeLight* pLight = (const Unk_RuntimeLight*)p->m_98;
    Unk_Vec4f pos = pLight->m_pos;
    float nearDist = pLight->m_dir.m[3];
    float farDist = pLight->m_up.m[3];
    sub_0b4b920(p->m_pCtx, g_179fb98.m_1a0[3], 0);
    sub_0b4b980(p->m_pCtx, g_179fb98.m_108[2]);
    sub_0b4b840(p->m_pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    float limit = ((const Unk_LocalShadowInfo*)p->m_pView->m_10)->m_0f8;
    farDist = farDist < limit ? farDist : limit;
    if (nearDist > farDist)
    {
        sub_0c84610(2);
        sub_0c84640("Light found with zero radius\n");
        farDist = nearDist + 0.01f;
    }
    int32_t face = (int32_t)p->m_90;
    uint32_t slice = face + ((const uint8_t*)pLight)[0x62] * 6;
    Unk_GfxContext* c = p->m_pCtx;
    uint32_t set = *(const uint32_t*)((const uint8_t*)sub_0abb420(p->m_pView) + 0x788) < 3 ? 0x42 : 0x43;
    sub_0abd6e0(g_17a1290, c, set, slice, 0, false);
    sub_0b311e0(p->m_pCtx, *Rm_Opt(0x42c));

    Unk_RenderCamera cam;
    static Rm_CubeFaceBases s_faces;   // g_178c640, guard g_178c760
    cam.m_220 = s_faces.m_v[face][0];
    cam.m_200 = s_faces.m_v[face][1];
    cam.m_210 = s_faces.m_v[face][2];
    cam.m_248 = nearDist;
    cam.m_24c = farDist;
    cam.m_244 = 1.0f;
    cam.m_240 = 1.0f;
    cam.m_230 = pos;
    cam.m_270 = 0;
    cam.m_274 = 0;
    cam.m_273 = 1;
    cam.m_250 = farDist;

    // Unk_SceneView on the stack with its inline constructor (as in RenderRainOccludersShadowMap).
    Unk_SceneView view;
    uint8_t* pv = (uint8_t*)&view;
    pv[0] = 0;
    memset(pv + 0x08, 0, 0x10);
    view.m_20 = NULL;
    sub_0ab10b0((Unk_ab10b0*)&view);
    sub_0ab1140(&view, 0, &cam, p->m_10, p->m_pView, 0.0f, NULL, NULL, NULL, NULL, 0);
    sub_0b95580(view.m_pViewportConsts, &cam, NULL, NULL);
    uint16_t w = *(const uint16_t*)(g_17a1290 + 0x1a6);
    uint16_t h = *(const uint16_t*)(g_17a1290 + 0x1a8);
    float size[2];
    size[0] = w ? (float)w : 1.0f;
    size[1] = h ? (float)h : 1.0f;
    sub_0b95b50(view.m_pViewportConsts, size);
    view.sub_0ab10c0((const uint8_t*)p->m_pView->m_10, 1, p->m_88);
    Rm_DrawParticles(p, view.m_pViewportConsts);
    sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 7, 0, &cam, view.m_pViewportConsts,
                *(void**)(pv + 0x48), p->m_18, p->m_20, (void*)p->m_88, p->m_40, p->m_48, p->m_50,
                p->m_58, *(void**)(pv + 0x08), p->m_c0, &p->m_c4, &p->m_d0, &p->m_c8, 0);
    if (face == 0)
    {
        // The light is const in the job block; the original writes through it [V 0xa8c41a].
        uint8_t* l = (uint8_t*)p->m_98;
        *(float*)(l + 0xb0) = ((const float*)&cam.m_080.row[2])[2];
        *(float*)(l + 0xb4) = ((const float*)&cam.m_080.row[3])[2];
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8c990
// RenderSurfaceReflection [name: database].  When job +0xa0 is set: binds set 0x5c, clears its
// colours to 0 and its depth to 1.0, draws particles with the reflection buffers (job +0xa8) and
// the scene with the reflection camera (job +0xb0; pass 0xe, mode 4).
void RenderSurfaceReflection(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    if (p->m_a0)
    {
        Unk_RenderTargetMgr* rt = Rm_Targets();
        sub_0abd6e0(g_17a1290, p->m_pCtx, 0x5c, 0, 0, 0);
        Unk_Vec4f color = { { 0.0f, 0.0f, 0.0f, 0.0f } };
        Rm_ClearSetSurfaces(p->m_pCtx, 0x5c, &color);
        sub_0b30fa0(p->m_pCtx, rt->m_sets[0x5c].m_depth->m_surfaces, 1, 0, 1, 1.0f);
        const Rm_JobBuffers* b = (const Rm_JobBuffers*)p->m_a8;
        Rm_DrawParticles(p, b->m_30);
        sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 0xe, 4, (const Unk_RenderCamera*)p->m_b0, b->m_30,
                    b->m_48, p->m_18, p->m_20, (void*)p->m_88, p->m_40, p->m_48, p->m_50, p->m_58, NULL,
                    p->m_c0, &p->m_c4, &p->m_d0, &p->m_c8, 0);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8cc60
// FinalizeSurfaceReflection [name: database].  When job +0xa0 is set: clears set 0x5c, with
// g_181db24 +0x45 rebinds it and resolves depth 0xc, runs sub_0b8a7b0, and with +0x44 binds the
// surfaces again and resolves set 0x4e.
void FinalizeSurfaceReflection(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    if (p->m_a0)
    {
        Unk_RenderTargetMgr* rt = Rm_Targets();
        sub_0abeb80(g_17a1290, p->m_pCtx, 0x5c, 0, 0, 1);
        if (g_181db24[0x45])
        {
            Unk_GfxContext* c = p->m_pCtx;
            sub_0abd6e0(g_17a1290, c, 0x5c, 0, 0, 0);
            sub_0abcb20(rt->m_sets[0x5c].m_depth, c, 0, 0);
            Rm_BindSetSurfaces(p->m_pCtx, 0x5c);
            sub_0abdef0(rt, p->m_pCtx, 0xc, 0);
        }
        sub_0b8a7b0(g_1a75f30, p->m_pCtx, p->m_pView, p->m_b0);
        if (g_181db24[0x44])
        {
            Rm_BindSetSurfaces(p->m_pCtx, 0x5c);
            sub_0abdd50(g_17a1290, p->m_pCtx, 0x4e, 0, 0);
        }
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8d3e0
// FinalizeScreenSpaceSubsurfaceScattering [name: database].  Unless g_1526120 +0xae: binds and
// clears set 0x79, then optional resolves (g_181db24 +0x22: set 0x6c; +0x21: depth 0xd).
void FinalizeScreenSpaceSubsurfaceScattering(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    if (!g_1526120[0xae])
    {
        Unk_RenderTargetMgr* rt = Rm_Targets();
        Unk_GfxContext* c = p->m_pCtx;
        sub_0abd6e0(g_17a1290, c, 0x79, 0, 0, 0);
        sub_0abcb20(rt->m_sets[0x79].m_depth, c, 0, 0);
        sub_0abeb80(g_17a1290, p->m_pCtx, 0x79, 0, 0, 1);
        if (*Rm_Opt(0x7d0))
            sub_0b32cf0(p->m_pCtx);
        if (g_181db24[0x22])
        {
            Rm_BindSetSurfaces(p->m_pCtx, 0x79);
            sub_0abdd50(g_17a1290, p->m_pCtx, 0x6c, 0, 0);
        }
        if (g_181db24[0x21])
        {
            sub_0b30a70(p->m_pCtx, rt->m_sets[0x79].m_depth->m_surfaces, 0, 1, false);
            sub_0abdef0(rt, p->m_pCtx, 0xd, 0);
        }
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8d680
// Rain pass of RenderRainJob: when rain is active (sub_0a87b20 inlined on the rain object at
// pState +0xe0) clears the depth target of set 157 and binds set 0x9d with it; then binds set 9
// and draws through sub_0ab33a0 (pass 0x1a, mode 3) with view 0's camera.  The 11th argument
// is never read; RenderRainJob does not even store it (INFERRED: the function is internal and
// the compiler dropped the dead argument; its value would be sub_0abb3d0(pView)).
void sub_0a8d680(Unk_GfxContext* pCtx, void* pCtx2, Unk_RenderViewCtx* pView, const uint8_t* pBufs,
                 void* e, void* f, const uint8_t* pState, void* h, void* i, void* j, void* unused,
                 void* k)
{
    const void* pRain = *(void* const*)(pState + 0xe0);
    if (sub_0a87b20(pRain))
    {
        Unk_RenderTargetMgr* rt = Rm_Targets();
        sub_0b30a70(pCtx, rt->m_sets[157].m_depth->m_surfaces, 0, 1, false);
        sub_0abd6e0(g_17a1290, pCtx, 0x9d, 0, 0, 0);
        sub_0abcb20(rt->m_sets[157].m_depth, pCtx, 0, 0);
    }
    sub_0abd6e0(g_17a1290, pCtx, 9, 0, 0, 0);
    if (*Rm_Opt(0x7d0))
        sub_0b32c90(pCtx, 0);
    Unk_179faf8* pObj = g_179faf8;
    sub_0ab33a0(pObj, pCtx, pCtx2, 0x1a, 3, sub_0abb180(pView),
                *(void* const*)(pBufs + 0x30), *(void* const*)(pBufs + 0x48), e, f, (void*)pState,
                h, i, j, k, *(void* const*)(pBufs + 0x08), 0, NULL, NULL, NULL, 0);
    if (*Rm_Opt(0x7d0))
        sub_0b32cf0(pCtx);
}

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/render-mgr.cpp";

// Owner of the render-job parameter pool (r15 in sub_0a95080; type name UNRESOLVED).
struct Rm_RenderJobPool     // file-local
{
    enum { kMaxRenderJobs = 0xa0 };   // [N assert text; value V 0xa95169]
    Rm_RenderJobParams m_params[kMaxRenderJobs];   // +0x0000
    void*    m_slots[kMaxRenderJobs];              // +0x9600
    uint32_t m_numRenderJobParamsUsed;             // +0x9b00 [N]
    bool     m_canAllocate;                        // +0x9b04 [N]

    // AllocParams [N assert function], inlined at both uses.
    Rm_RenderJobParams* AllocParams(const Rm_RenderJobParams* pInit)
    {
        RECON_ASSERT(m_canAllocate, "m_canAllocate", s_file, "AllocParams", 0x8c6);
        RECON_ASSERT(m_numRenderJobParamsUsed < kMaxRenderJobs, "m_numRenderJobParamsUsed < kMaxRenderJobs",
                     s_file, "AllocParams", 0x8c7);
        Rm_RenderJobParams* p = &m_params[m_numRenderJobParamsUsed];
        *p = *pInit;
        p->m_d8 = &m_slots[m_numRenderJobParamsUsed];
        m_numRenderJobParamsUsed++;
        return p;
    }
};

// Light list read by sub_0a95080 (file-local view; roles [I]).
struct Rm_ShadowLight       // file-local
{
    uint8_t  pad_00[0x60];
    uint16_t m_flags;       // +0x60 [V] bits 4..6: 1 spot, 2 omni (bextr 0x304)
    uint8_t  m_62;          // +0x62 [V] shadow slot
};
struct Rm_ShadowLightList   // file-local
{
    uint32_t m_count;                   // +0x000 [V]
    uint8_t  pad_004[0x41c];
    Rm_ShadowLight** m_lights;          // +0x420 [V] may be NULL (then every entry reads as NULL)
};

// Functions of this TU used below (defined elsewhere in this file once reconstructed).
void RenderSpotShadow(Rm_RenderJobParams* pParams);    // 0xa8b580 [name: database]
void RenderOmniShadow(Rm_RenderJobParams* pParams);    // 0xa8be10 [name: database]
void KickOffRenderJob(void (*pFunc)(Rm_RenderJobParams*), Rm_RenderJobParams* pParams, int32_t viewProvider,
                      const char* name, const char* updateName, void* pCounter, void* pWait);   // 0xa94e50

// @func 0x00a94e50
// KickOffRenderJob [name: database; assert function name 'KickOffRenderJob'].  Takes the next
// frame-context number, points job +0x48 at view provider 'viewProvider' (0x40-byte entries at
// g_1512a60), creates the two device contexts ('name', 'updateName'; allocation context 0x32)
// and either queues pFunc as a job (settings +0x31; counter 'pCounter' or a new one, priority
// word 5, 0x3f) or, after waiting on 'pWait' when given, runs it now and releases the contexts.
void KickOffRenderJob(void (*pFunc)(Rm_RenderJobParams*), Rm_RenderJobParams* pParams, int32_t viewProvider,
                      const char* name, const char* updateName, void* pCounter, void* pWait)
{
    uint32_t frame = sub_0b28d30();
    RECON_ASSERT(viewProvider < 0x4c, "viewProvider < kNumViewProviders", s_file, "KickOffRenderJob", 0xef0);
    pParams->m_48 = g_1512a60 + (uint64_t)(uint32_t)viewProvider * 0x40;   // g_1512a60 is a .data.rel.ro pointer (rip-relative load) [V 0xa94ed4]
    pParams->m_c0 = frame + 1;
    if (*Rm_Opt(0x31))
    {
        Unk_AllocContext ac = { 0x32 };
        pParams->m_pCtx = sub_0b4ab00(0, (void*)name, frame, *(void**)sub_09b1f00(), &ac);
        Unk_AllocContext ac2 = { 0x32 };
        pParams->m_pCtx2 = sub_0b4ab00(0, (void*)updateName, frame, *(void**)sub_09b1f00(), &ac2);
        Unk_JobHandle* pHandle = (Unk_JobHandle*)pCounter;
        if (!pCounter)
            pHandle = sub_0c6a5e0("", 0, "", 1);
        pParams->m_e0 = pHandle;
        pParams->m_e8 = pCounter != NULL;
        Unk_JobDesc desc;
        desc.field_00 = (void (*)(uint64_t))pFunc;
        desc.field_08 = (uint64_t)pParams;
        desc.field_10[0] = (uint64_t)pHandle;
        desc.field_10[1] = (uint64_t)pWait;
        desc.field_10[2] = 0;
        desc.field_10[3] = 0;
        desc.field_10[4] = 0;
        desc.field_38 = 0;
        sub_0c6ad30(&desc, 1, NULL, "", 0, "", 5, 0x3f);
    }
    else
    {
        if (pWait)
            sub_0c6b160(pWait, 0, 0);
        Unk_AllocContext ac = { 0x32 };
        Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)name, frame, *(void**)sub_09b1f00(), &ac);
        pParams->m_pCtx = pCtx;
        Unk_AllocContext ac2 = { 0x32 };
        Unk_GfxContext* pCtx2 = sub_0b4ab00(0, (void*)updateName, frame, *(void**)sub_09b1f00(), &ac2);
        pParams->m_pCtx2 = pCtx2;
        pFunc(pParams);
        pParams->m_pCtx = NULL;
        pParams->m_pCtx2 = NULL;
        sub_0b3ac80(pCtx2);
        sub_0b3ac80(pCtx);
    }
}

// @func 0x00a95080
// Kicks one shadow render job per spot light (job index slot + 9) and six per omni light (one
// per cube face, index face + slot * 6 + 0x19).  Shadow number n (counting six per omni light)
// is kicked only when (n < limit) equals 'below'.  Caller sub_0a8ecb0.
// Original behaviour kept: a NULL light table makes every light NULL and is dereferenced.
void sub_0a95080(Rm_RenderJobPool* pPool, const Rm_RenderJobParams* pInit, void* p18,
                 const Rm_ShadowLightList* pList, void* const* ppArg, bool below, uint32_t limit)
{
    uint32_t n = 0;
    // Q14: Handle an empty list first, then test the light count after each iteration.
    uint64_t i = 0;
    if (i >= pList->m_count)
        return;
    do
    {
        const Rm_ShadowLight* pLight = pList->m_lights ? pList->m_lights[i] : NULL;
        uint16_t type = (pLight->m_flags >> 4) & 7;
        if (type == 1)
        {
            if ((n < limit) == below)
            {
                Rm_RenderJobParams* p = pPool->AllocParams(pInit);
                p->m_98 = pLight;
                p->m_18 = p18;
                KickOffRenderJob(RenderSpotShadow, p, pLight->m_62 + 9, "RenderSpotShadow",
                                 "RenderSpotShadowUpdate", *ppArg, NULL);
            }
            n++;
        }
        else if (type == 2)
        {
            for (uint32_t face = 0; face != 6; face++)
            {
                if ((n + face < limit) == below)
                {
                    Rm_RenderJobParams* p = pPool->AllocParams(pInit);
                    p->m_98 = pLight;
                    p->m_90 = face;
                    p->m_18 = p18;
                    KickOffRenderJob(RenderOmniShadow, p, face + pLight->m_62 * 6 + 0x19, "RenderOmniShadow",
                                     "RenderOmniShadowUpdate", *ppArg, NULL);
                }
            }
            n += 6;
        }
        ++i;
    } while (i < pList->m_count);
}

// @func 0x00a89520
// PreGBufferPass [name: database; registration string in 0xa97ac0].  When the frame's render
// options bytes +0x7d0 and +0x7d1 are both set (one 16-bit load), writes label 1 at
// g_180cb98 + 0x30.
void PreGBufferPass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    const uint8_t* opt = Rm_FrameOpt(p);
    if (opt[0x7d0] && opt[0x7d1])
        sub_0b2ecb0(p->m_pCtx, (uint8_t*)g_180cb98 + 0x30, 1);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a89850
// FinalizeGBufferPass [name: database].  Label 1 at g_180cb98 + 0x38 when options +0x7d1 is
// set, sub_0b32cf0 when +0x7d0 is set, sub_0abd6a0(3); then, when p->m_80 +0x1c0 is set and
// sub_0a65ea0 accepts the view, binds the common samplers and runs the g_1959c20 pass.
void FinalizeGBufferPass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    const uint8_t* opt = Rm_FrameOpt(p);
    if (opt[0x7d1])
        sub_0b2ecb0(p->m_pCtx, (uint8_t*)g_180cb98 + 0x38, 1);
    if (opt[0x7d0])
        sub_0b32cf0(p->m_pCtx);
    sub_0abd6a0(Rm_Targets(), p->m_pCtx, 3);
    if (p->m_80[0x1c0] && sub_0a65ea0(sub_0abb420(p->m_pView)))
    {
        sub_0a869f0(p->m_pCtx);   // inlined in the original
        sub_0b10a10(g_1959c20, p->m_pCtx);
        sub_0b10b40(g_1959c20, p->m_pCtx, p->m_38, p->m_80);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a89c70
// FinalizeResolveMsaaDepthBuffer [name: database].  Decompresses (sub_0b30a70) the depth
// targets of sets 38 and 8, rebinds depth 1 when g_181db24 +0x13 is set, runs sub_0b314a0 on
// depth targets 22 and 2 unless options +0x7d1 is set, and handles set 158 / depth 0x16 when
// g_181db24 +0x17 is set.
void FinalizeResolveMsaaDepthBuffer(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    const uint8_t* opt = Rm_FrameOpt(p);
    if (opt[0x7d0])
        sub_0b32cf0(p->m_pCtx);
    Unk_RenderTargetMgr* rt = Rm_Targets();
    sub_0b30a70(p->m_pCtx, rt->m_sets[38].m_depth->m_surfaces, 0, 1, false);
    sub_0b30a70(p->m_pCtx, rt->m_sets[8].m_depth->m_surfaces, 0, 1, false);
    if (g_181db24[0x13])
        sub_0abdef0(rt, p->m_pCtx, 1, 0);
    if (!opt[0x7d1])
        sub_0b314a0(p->m_pCtx, rt->m_depths[22].m_surfaces, rt->m_depths[2].m_surfaces);
    if (g_181db24[0x17])
    {
        sub_0b30a70(p->m_pCtx, rt->m_sets[158].m_depth->m_surfaces, 0, 1, false);
        sub_0abdef0(rt, p->m_pCtx, 0x16, 0);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8a0e0
// RenderSsao [name: database].  Frame flag +0x820 selects the g_1959d60 pass; otherwise the
// target's views of colour target 125 are cleared to (1, 1, 1, 1) and set 0xc is cleared.
void RenderSsao(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    if (p->m_88[0x820])
    {
        sub_0b1dd40(g_1959d60, p->m_pCtx, p->m_pView, p->m_88);
    }
    else
    {
        Unk_Vec4f color = { { 1.0f, 1.0f, 1.0f, 1.0f } };
        ClearRenderSurface(p->m_pCtx, Rm_Targets()->m_colors[125].m_surfaces, &color, 0, 0);
        sub_0abeb80(g_17a1290, p->m_pCtx, 0xc, 0, 0, 1);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8a1c0
// RenderDeferLights [name: database]: sub_0b159a0 with the view and the frame block.
void RenderDeferLights(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0b159a0(p->m_pCtx, p->m_pView, p->m_58, p->m_88);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8b460
// FinalizeRainOccludersShadowMap [name: database].  When rain is active (sub_0a87b20 inlined
// on p->m_80) and g_181db24 +0x48 is set: binds set 0x9d, rebinds its depth target and
// decompresses it.
void FinalizeRainOccludersShadowMap(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    if (sub_0a87b20(p->m_80) && g_181db24[0x48])
    {
        Unk_RenderTargetMgr* rt = Rm_Targets();
        Unk_GfxContext* c = p->m_pCtx;
        sub_0abd6e0(g_17a1290, c, 0x9d, 0, 0, 0);
        sub_0abcb20(rt->m_sets[157].m_depth, c, 0, 0);
        sub_0b30a70(p->m_pCtx, rt->m_sets[157].m_depth->m_surfaces, 0, 1, false);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8d5a0
// RenderSubsurfaceScattering [name: database]: opens and closes the contexts only.
void RenderSubsurfaceScattering(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8d610
// FinalizeSubsurfaceScattering [name: database]: as RenderSubsurfaceScattering.
void FinalizeSubsurfaceScattering(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8d870
// RenderRainJob [name: database]: the rain pass sub_0a8d680 between Begin and End.
void RenderRainJob(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0a8d680(p->m_pCtx, p->m_pCtx2, p->m_pView, (const uint8_t*)p->m_10, p->m_18, p->m_20, p->m_88,
                p->m_40, p->m_48, p->m_50, sub_0abb3d0(p->m_pView), p->m_58);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8d990
// MotionBlurJob [name: database]: sub_0acb840 with the job parameters and g_179fe00.
void MotionBlurJob(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0acb840(p->m_pCtx, p->m_pCtx2, p->m_pView, p->m_10, p->m_40, p->m_48, p->m_50, p->m_68, p->m_70,
                p->m_58, p->m_18, g_179fe00, p->m_88);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8da80
// RenderDofMaskPass [name: database]: when the frame block is present and its +0x174 flag is
// set, the listen-mode pass sub_0a9ed50 (g_178c858).
void RenderDofMaskPass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    const uint8_t* pFrame = p->m_88;
    if (pFrame && pFrame[0x174])
        sub_0a9ed50(g_178c858, p->m_pCtx, p->m_pCtx2, p->m_10, pFrame, p->m_40, p->m_48, p->m_50,
                    sub_0abb3d0(p->m_pView), p->m_68, p->m_70, p->m_58, 0);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8dbb0
// RenderStandardPass [name: database, job-name record].  Binds the five common samplers, runs
// sub_0add4c0 (TU 1272) on the frame, binds set 7 (set 0 when g_1526120 +0x98 is non-zero) and
// clears its colours to the view settings' +0x108c..+0x1098, draws particles, optionally (frame
// options +0x7d1) clears and binds the label at g_180cb98 +0x40, binds the labels +0x08 and +0x20,
// then the colour surfaces of sets 12, 57, 10 (and set 10's depth), 92, 75, 3 (unless
// g_1524a70 +0xd8), 46, 92 and 121, 55 around sub_0a34ea0; binds the local shadow depth arrays
// (count by the view object's +0x784, cube faces by +0x788) and draws the scene (pass 8 when
// g_1526120 +0x54 is non-zero, else 3; mode 3).
void RenderStandardPass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0a869f0(p->m_pCtx);   // inlined in the original [V 0xa8dbf3..0xa8dc4f]
    sub_0add4c0(g_180cba8, p->m_pCtx, p->m_88, p->m_pView, p->m_58, p->m_38, p->m_40);
    const uint8_t* s = (const uint8_t*)p->m_pView->m_10;
    Unk_Vec4f color;
    color.m[0] = *(const float*)(s + 0x108c);
    color.m[1] = *(const float*)(s + 0x1090);
    color.m[2] = *(const float*)(s + 0x1094);
    color.m[3] = *(const float*)(s + 0x1098);
    uint32_t set = *(const uint32_t*)(g_1526120 + 0x98) ? 0 : 7;
    sub_0abd6e0(g_17a1290, p->m_pCtx, set, 0, 0, false);
    uint32_t pass = *(const uint32_t*)(g_1526120 + 0x54) ? 8 : 3;
    sub_0b311e0(p->m_pCtx, 0);
    Rm_ClearSetSurfaces(p->m_pCtx, 7, &color);
    Rm_DrawParticles(p, Rm_Buffers(p)->m_30);
    if (Rm_FrameOpt(p)[0x7d1])
    {
        *(uint32_t*)((uint8_t*)g_180cb98 + 0x40) = 0;
        sub_0b311a0(p->m_pCtx, (uint8_t*)g_180cb98 + 0x40, 1);
    }
    sub_0b2ecb0(p->m_pCtx, (uint8_t*)g_180cb98 + 0x08, 1);
    sub_0b2ecb0(p->m_pCtx, (uint8_t*)g_180cb98 + 0x20, 1);

    Unk_RenderTargetMgr* rt = Rm_Targets();
    Rm_BindSetSurfaces(p->m_pCtx, 12);
    sub_0a34ea0(g_172e520, p->m_pCtx);
    Rm_BindSetSurfaces(p->m_pCtx, 57);
    Rm_BindSetSurfaces(p->m_pCtx, 10);
    sub_0b30b20(p->m_pCtx, rt->m_sets[10].m_depth->m_surfaces, 0, 1, false);
    Rm_BindSetSurfaces(p->m_pCtx, 92);
    Rm_BindSetSurfaces(p->m_pCtx, 75);
    if (!((const uint8_t*)&g_1524a70)[0xd8])
        Rm_BindSetSurfaces(p->m_pCtx, 3);
    Rm_BindSetSurfaces(p->m_pCtx, 46);
    Rm_BindSetSurfaces(p->m_pCtx, 92);   // set 92 a second time [V 0xa8e04c]
    Rm_BindSetSurfaces(p->m_pCtx, 121);
    Rm_BindSetSurfaces(p->m_pCtx, 55);

    const uint8_t* o = (const uint8_t*)sub_0abb420(p->m_pView);
    if (o)
    {
        uint32_t numLocal = *(const uint32_t*)(o + 0x784);
        uint32_t numCube = *(const uint32_t*)(o + 0x788);
        if (numLocal)
        {
            Unk_GfxContext* c = p->m_pCtx;
            uint32_t a = *(const uint32_t*)(sub_09b1f00() + 0x868);
            uint32_t n = *(const uint32_t*)(o + 0x784);
            if (n < a)
                n = a;
            int32_t sn = (int32_t)n;
            uint32_t ls;
            if (sn < 2)
                ls = 0x3d;
            else if (sn == 2)
                ls = 0x3e;
            else if (sn < 5)
                ls = 0x3f;
            else
                ls = 0x40 | (sn > 8);
            sub_0b30a70(c, rt->m_sets[ls].m_depth->m_surfaces, 0, numLocal, false);
        }
        if (numCube)
        {
            uint32_t cs = *(const uint32_t*)(o + 0x788) < 3 ? 0x42 : 0x43;
            sub_0b30a70(p->m_pCtx, rt->m_sets[cs].m_depth->m_surfaces, 0, numCube * 6, false);
        }
    }
    if (*Rm_Opt(0x7d0))
        sub_0b32c90(p->m_pCtx, 0);
    const Rm_JobBuffers* b = Rm_Buffers(p);
    sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, pass, 3, b->m_28, b->m_30, b->m_48, p->m_18, p->m_20,
                (void*)p->m_88, p->m_40, p->m_48, p->m_50, p->m_58, b->m_08, p->m_c0, &p->m_c4, &p->m_d0,
                &p->m_c8, 0);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8e360
// FinalizeStandardPass [name: database].  Decompresses set 8's depth target; when
// g_181db24 +0x15 is set rebinds depth 2 and set 0; clears set 0 (sub_0abeb80); sub_0b32cf0
// when the settings byte +0x7d0 is set.
void FinalizeStandardPass(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0b30a70(p->m_pCtx, Rm_Targets()->m_sets[8].m_depth->m_surfaces, 0, 1, false);
    if (g_181db24[0x15])
    {
        sub_0abdef0(Rm_Targets(), p->m_pCtx, 2, 0);
        sub_0abd6e0(g_17a1290, p->m_pCtx, 0, 0, 0, 0);
    }
    sub_0abeb80(g_17a1290, p->m_pCtx, 0, 0, 0, 1);
    if (*Rm_Opt(0x7d0))
        sub_0b32cf0(p->m_pCtx);
    Rm_EndJob(pCtx, pCtx2);
}

// @func 0x00a8e470
// UpdateMeshRayCaster [name: database]: sub_0b5c050 (ProcessRayCasts) for g_1a53a60.
void UpdateMeshRayCaster(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    sub_0b5c050(g_1a53a60, p->m_pCtx, p->m_pCtx2, p->m_88, p->m_18);
    Rm_EndJob(pCtx, pCtx2);
}

// ---------------------------------------------------------------------------
// render-36 additions.
// ---------------------------------------------------------------------------

// Instance filter of BeginFrame (vtable vt_14ef088, one slot; built on BeginFrame's stack
// [V 0xa874c2]).  File-local.  Names [I].
class Rm_FgDistanceFilter : public Unk_FgInstanceFilter
{
public:
    Rm_FgDistanceFilter(const Unk_FgInstanceList* pCandidates, const uint8_t* pFrameData)
        : m_pCandidates(pCandidates), m_pFrameData(pFrameData) {}
    virtual void Filter(Unk_FgInstanceList* pOut, uint32_t a, uint32_t mode, const Unk_Vec4f* pPos);

    const Unk_FgInstanceList* m_pCandidates;   // +0x08 [V] the render manager's +0x98 list
    const uint8_t*            m_pFrameData;    // +0x10 [V] frame block +0xf0; bytes +0x9f, +0xa1
};

// The background manager g_179fe00 (declared U8[] in unk/ndlib-fx.h).
static inline Unk_BackgroundMgr* Rm_Backgrounds()
{
    return (Unk_BackgroundMgr*)g_179fe00;
}
// Reader side of the manager's word +0x190, as scene-rendering.cpp: increment unless the writer
// bit is set; lfence / sfence around the read [V 0xa946c0..0xa946f0].
static inline void Rm_ReadLock(volatile int64_t* p)
{
    for (;;)
    {
        const int64_t old = *p & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(p, old, old + 1) == old)
            break;
    }
    __builtin_ia32_lfence();
}
static inline void Rm_ReadUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, (int64_t)1);
}
static inline uint32_t Rm_NumBackgrounds(Unk_BackgroundMgr* pMgr)
{
    Rm_ReadLock(&pMgr->m_190);
    uint32_t n = pMgr->m_numBackgrounds;
    Rm_ReadUnlock(&pMgr->m_190);
    return n;
}
static inline Unk_Background* Rm_GetBackground(Unk_BackgroundMgr* pMgr, int64_t i)
{
    Rm_ReadLock(&pMgr->m_190);
    Unk_Background* pBg = pMgr->m_bgs[i];
    Rm_ReadUnlock(&pMgr->m_190);
    return pBg;
}
// Background flags of the current frame (render copy inside a render-frame job), as
// background.cpp's GetFlags [V 0xa94795..0xa947bc].
static inline uint16_t Rm_BgFlagBits(const Unk_Background* pBg)
{
    Unk_c6acc0_out info;
    const Unk_BgFlags* f = (sub_0c6acc0(&info) && info.field_38 < 0) ? &pBg->m_120 : &pBg->m_11c;
    return *(const uint16_t*)f;
}

// @func 0x00a94690
// GetSkyFogColor [name: database; assert function name].  Searches every background that is
// active (flag bits 1 set, 2 clear), has geometry with meshes and flag bit 6, for a material
// of its level's material table whose technique's pixel shader has a texture named
// 'g_tSkyFogColorMap' (case-insensitive); returns that texture slot's object +0x10, or NULL.
// Callers sub_0a8ecb0, sub_0a95470.
void* GetSkyFogColor()
{
    Unk_BackgroundMgr* pMgr = Rm_Backgrounds();
    int32_t n = (int32_t)Rm_NumBackgrounds(pMgr);
    for (int32_t i = 0; i < n; i++)
    {
        Unk_Background* pBg = Rm_GetBackground(pMgr, i);
        RECON_ASSERT(pBg, "pBg", s_file, "GetSkyFogColor", 0x1565);
        uint16_t bits = Rm_BgFlagBits(pBg);
        if ((bits & 6) != 2)
            continue;
        if (!pBg->m_pBgGeometry || !pBg->m_pBgGeometry->m_08 || pBg->m_pBgGeometry->m_08->m_00 <= 0)
            continue;
        if (!(bits & 0x40))
            continue;
        if (!pBg->m_110)
            continue;
        // Level +0x178: the material table; its +0x28 is the string table of the parameter
        // names (beyond Unk_MaterialTable as declared) [V 0xa948ad].
        const Unk_MaterialTable* pTable = *(const Unk_MaterialTable* const*)((const uint8_t*)pBg->m_110 + 0x178);
        if (!pTable)
            continue;
        uint16_t numMaterials = pTable->count;
        if (!numMaterials)
            continue;
        for (int32_t j = 0; j < numMaterials; j++)
        {
            const Unk_NgenMaterial* pMat =
                *(const Unk_NgenMaterial* const*)((const uint8_t*)pTable->entries + (uint64_t)j * 0x28);
            uint32_t numParams = pMat->m_00;
            for (uint32_t k = 0; k < numParams; k++)
            {
                const Unk_NgenTechnique* pTech = (const Unk_NgenTechnique*)pMat->m_08[k]->m_20;
                // Pixel shader description: +0x04 texture count, +0x18 8-byte records whose first
                // half-word is a string-table index [V 0xa9488e, 0xa948a3].
                const uint8_t* ps = (const uint8_t*)&pTech->m_98->m_98;
                uint32_t numTex = *(const uint32_t*)(ps + 0x04);
                if (!numTex)
                    continue;
                const uint16_t* recs = *(const uint16_t* const*)(ps + 0x18);
                const Unk_NgenStringTable* pStrings =
                    *(const Unk_NgenStringTable* const*)((const uint8_t*)pTable + 0x28);
                uint16_t numStrings = pStrings->m_00;
                for (uint64_t l = 0; l < numTex; l++)
                {
                    uint16_t idx = recs[l * 4];
                    const char* name = numStrings > idx ? pStrings->m_08[idx]
                                                        : "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#";
                    if (strcasecmp(name, "g_tSkyFogColorMap") == 0)
                        return *(void* const*)((const uint8_t*)sub_0b666d0(pTech->m_08, (uint32_t)l) + 0x10);
                }
            }
        }
    }
    return NULL;
}

// Render-frame position and rotation of a background (+0xb0 / +0xc0 inside a render-frame
// job, the game copies +0x90 / +0xa0 otherwise) [V 0xa88532..0xa88556].
static inline const Unk_Vec4f* Rm_BgPosRot(const Unk_Background* pBg)
{
    Unk_c6acc0_out info;
    return (sub_0c6acc0(&info) && info.field_38 < 0) ? &pBg->m_0b0 : &pBg->m_090;
}

// One row of a 4x4 product: a.x * m0 + a.y * m1 + a.z * m2 + a.w * m3, summed in that order
// [V 0xa886cf..0xa8875d, 0xa8897b..0xa88b26].
static inline __m128 Rm_RowMul(__m128 a, const __m128* m)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(m[0], UnkV_Splat0(a)), _mm_mul_ps(m[1], UnkV_Splat1(a)));
    r = _mm_add_ps(_mm_mul_ps(m[2], UnkV_Splat2(a)), r);
    return _mm_add_ps(_mm_mul_ps(m[3], UnkV_Splat3(a)), r);
}
// out = (uniform scale s, translation t) * M, M = the matrix at g_1a75f30 +0x800 (four rows).
static inline void Rm_ScaleTranslateTimesView(Unk_Mat44* pOut, float s, __m128 t)
{
    __m128 m[4];
    for (int i = 0; i < 4; i++)
        m[i] = _mm_loadu_ps((const float*)(g_1a75f30 + 0x800 + i * 0x10));
    pOut->row[0].m = Rm_RowMul(_mm_setr_ps(s, 0.0f, 0.0f, 0.0f), m);
    pOut->row[1].m = Rm_RowMul(_mm_setr_ps(0.0f, s, 0.0f, 0.0f), m);
    pOut->row[2].m = Rm_RowMul(_mm_setr_ps(0.0f, 0.0f, s, 0.0f), m);
    pOut->row[3].m = Rm_RowMul(t, m);
}

// Object behind g_179fe00 background-level entry +0x08 as sub_0a883e0 reads it (file-local
// view; roles [I]).
struct Rm_BgPointSet
{
    uint8_t        pad_00[0x24];
    uint32_t       m_24;        // +0x24 [V] low 24 bits: point count
    uint8_t        pad_28[0x50];
    const float*   m_points;    // +0x78 [V] xyz, 12-byte stride
    const uint8_t* m_recs;      // +0x80 [V] 0x20-byte records (sub_0ba4f20)
};

// @func 0x00a883e0
// Debug spheres: binds set 0 and the states, then for each of the 32 background-level entries
// of g_179fe00 (+0x668, 0x38 bytes) whose background is not hidden (flag bit 2) and has a point
// set: each point, rotated and moved by the background's frame transform, gets a sphere of
// scale 0.3 (post-shape technique 0x12) with the constants of sub_0ba4f20.  Caller sub_0a8ecb0.
void sub_0a883e0(Unk_GfxContext* pCtx, const uint8_t* pParams)
{
    // INFERRED: a read of the background count whose result is not used (read lock only).
    Rm_NumBackgrounds(Rm_Backgrounds());
    sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, 0);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[3], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[3]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    for (uint64_t i = 0; i != 0x20; i++)
    {
        const uint8_t* pEntry = g_179fe00 + 0x668 + i * 0x38;
        const Unk_Background* pBg = *(const Unk_Background* const*)pEntry;
        if (!pBg)
            continue;
        const Rm_BgPointSet* pSet = *(const Rm_BgPointSet* const*)(pEntry + 8);
        uint16_t bits = Rm_BgFlagBits(pBg);
        if (!pSet || (bits & 4))
            continue;
        const Unk_Vec4f* pr = Rm_BgPosRot(pBg);
        if (!(pSet->m_24 & 0xffffff))
            continue;
        __m128 pos = UnkR_Load(pr[0]);
        __m128 q = UnkR_Load(pr[1]);
        __m128 qw = UnkV_Splat3(q);
        for (uint64_t k = 0; k < (pSet->m_24 & 0xffffff); k++)
        {
            const float* pt = pSet->m_points + k * 3;
            __m128 p = _mm_setr_ps(pt[0], pt[1], pt[2], 1.0f);
            // p rotated by q: p + 2 * (w * c + q x c), c = q x p [V 0xa885f9..0xa88643].
            __m128 d = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(p, 9)), _mm_mul_ps(p, _mm_permute_ps(q, 9)));
            __m128 c = _mm_permute_ps(d, 9);
            __m128 u = _mm_sub_ps(_mm_mul_ps(q, _mm_permute_ps(c, 9)), _mm_permute_ps(_mm_mul_ps(q, d), 9));
            __m128 r = _mm_add_ps(_mm_mul_ps(c, qw), _mm_permute_ps(u, 9));
            r = _mm_add_ps(r, r);
            __m128 world = _mm_add_ps(_mm_add_ps(p, r), pos);
            void* pConsts = sub_0ba4f20(pCtx, pSet->m_recs + k * 0x20, *(const float*)(pParams + 0x100));
            const Unk_PostTechnique* pTech = (const Unk_PostTechnique*)sub_0bb8ef0(&g_1a7c208, 0x12);
            Unk_Mat44 mat;
            Rm_ScaleTranslateTimesView(&mat, 0.3f, _mm_blend_ps(world, _mm_set1_ps(1.0f), 8));
            sub_0b91430((Unk_PostShape*)g_1a79368, pCtx, pTech, &mat, pConsts);
        }
    }
}

// Object of the list drawn by sub_0a887c0 (file-local view; roles [I]).
struct Rm_JointCache
{
    uint8_t      pad_00[0x30];
    const float* m_joints;      // +0x30 [V] 0x30-byte 3x4 transforms
    const float* m_38;          // +0x38 [V] 4x4 matrix applied before the joint
    uint8_t      pad_40[0x10];
    int32_t      m_count;       // +0x50 [V]
    int32_t      m_index;       // +0x54 [V]
};
struct Rm_SphereObj
{
    uint8_t              pad_000[0x1b0];
    Unk_Vec4f            m_1b0[4];   // +0x1b0 [V] transform rows, +0x1e0 position
    uint8_t              pad_1f0[0x98];
    const Rm_JointCache* m_288;      // +0x288 [V]
    uint8_t              pad_290[0x10];
    const uint8_t*       m_2a0;      // +0x2a0 [V] +0x40 passed to sub_0ba5000
};
struct Rm_SphereObjList
{
    uint32_t            m_count;     // +0x00 [V]
    uint32_t            pad_04;
    const Rm_SphereObj* m_items[1];  // +0x08 [V]
};

// @func 0x00a887c0
// Debug spheres for a list of objects: binds set 0 and the states, then per object a sphere of
// scale 0.5 (post-shape technique 0x12, constants from sub_0ba5000) at its position (+0x1e0,
// w = 1), or, when its joint cache holds a valid joint, at the origin of
// cache +0x38 * joint * object transform.  Caller sub_0a8ecb0.
void sub_0a887c0(Unk_GfxContext* pCtx, const uint8_t* pParams, const Rm_SphereObjList* pList)
{
    sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, 0);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[3], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[3]);
    sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
    for (uint32_t i = 0; i < pList->m_count; i++)
    {
        const Rm_SphereObj* pObj = pList->m_items[i];
        __m128 pos = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), UnkR_Load(pObj->m_1b0[3]), 7);
        void* pConsts = sub_0ba5000(pCtx, pObj->m_2a0 + 0x40, *(const float*)(pParams + 0x100));
        const Rm_JointCache* pCache = pObj->m_288;
        if (pCache && pCache->m_index >= 0 && pCache->m_index < pCache->m_count)
        {
            const float* j = pCache->m_joints + (int64_t)pCache->m_index * 12;
            const float* b = pCache->m_38;
            if (j && b)
            {
                // The 3x4 joint transform as a 4x4 matrix: its columns become rows, (0, 0, 0, 1)
                // appended [V 0xa888ec..0xa8898f].
                __m128 t[4];
                t[0] = _mm_setr_ps(j[0], j[4], j[8], 0.0f);
                t[1] = _mm_setr_ps(j[1], j[5], j[9], 0.0f);
                t[2] = _mm_setr_ps(j[2], j[6], j[10], 0.0f);
                t[3] = _mm_setr_ps(j[3], j[7], j[11], 1.0f);
                __m128 o[4];
                for (int k = 0; k < 4; k++)
                    o[k] = UnkR_Load(pObj->m_1b0[k]);
                __m128 q[4];
                for (int k = 0; k < 4; k++)
                    q[k] = Rm_RowMul(Rm_RowMul(_mm_loadu_ps(b + k * 4), t), o);
                // (0, 0, 0, 1) times the product [V 0xa88b2a..0xa88b42].
                __m128 z = _mm_setzero_ps();
                pos = _mm_add_ps(q[3], _mm_add_ps(_mm_mul_ps(q[2], z),
                                                  _mm_add_ps(_mm_mul_ps(q[0], z), _mm_mul_ps(q[1], z))));
            }
        }
        const Unk_PostTechnique* pTech = (const Unk_PostTechnique*)sub_0bb8ef0(&g_1a7c208, 0x12);
        Unk_Mat44 mat;
        Rm_ScaleTranslateTimesView(&mat, 0.5f, pos);
        sub_0b91430((Unk_PostShape*)g_1a79368, pCtx, pTech, &mat, pConsts);
    }
}

// The async compute queue of AppendAsyncComputeJobs ('s_pAsyncRenderCmpQueue' [N assert text]),
// created on the first call; both accessed rip-relative, so file-static [V 0xa8e858, 0xa8e899].
static bool   g_178c768;
static void** s_pAsyncRenderCmpQueue;   // g_178c770

// The render-target functions take a graphics context; here they get the compute context.
static inline Unk_GfxContext* Rm_AsGfx(void** ppCompute)
{
    return (Unk_GfxContext*)ppCompute;
}

// @func 0x00a8e840
// AppendAsyncComputeJobs [name: database; assert function name].  On the first call creates
// the async compute queue (8 bytes, context 0x2f, 0x10-aligned; ring 0x400; mapped as pipe 5,
// queue 0).  With options +0x7d1: an 'Async Depth Copy Compute' context (depth 2 from depth 1,
// the MSAA resolves of FinalizeDepthOnlyPass, the g_1959c20 pass), optionally (frame +0x820)
// 'Async Ssao Compute', and 'Async Water Depth Copy Compute' (depth 22 from depth 2, and the
// water pass with frame +0x821); each writes and signals its labels at g_180cb98 and is
// enqueued on the queue.  Registered as a pass by 0xa97ac0.
void AppendAsyncComputeJobs(Rm_RenderJobParams* p)
{
    const uint8_t* pFrame = p->m_88;
    Unk_RenderViewCtx* pView = p->m_pView;
    const uint8_t* opt = *(const uint8_t* const*)(pFrame + 0xe8);
    if (!g_178c768)
    {
        g_178c768 = true;
        Unk_AllocContext ac = { 0x2f };
        void** q = (void**)sub_0c81270(8, &ac, 0x10);
        *q = NULL;
        s_pAsyncRenderCmpQueue = q;
        RECON_ASSERT(s_pAsyncRenderCmpQueue, "s_pAsyncRenderCmpQueue", s_file, "AppendAsyncComputeJobs", 0x1007);
        bool ok = sub_0b2d280(s_pAsyncRenderCmpQueue, 0x400);
        RECON_ASSERT(ok, "ok", s_file, "AppendAsyncComputeJobs", 0x100b);
        ok = g_1a53a70.MapComputeQueue((Unk_ComputeQueue*)s_pAsyncRenderCmpQueue, 5, 0, 0);
        RECON_ASSERT(ok, "ok", s_file, "AppendAsyncComputeJobs", 0x100e);
    }
    if (!opt[0x7d1])
        return;

    Unk_RenderTargetMgr* rt = Rm_Targets();
    void* depthCopy[2];
    sub_0b2bc30(depthCopy, "Async Depth Copy Compute");
    sub_0b2bc50(depthCopy, 1, 0x1000);
    sub_0b2bdf0(depthCopy, false);
    sub_0b2c610(depthCopy, (uint8_t*)g_180cb98 + 0x28, 1);
    if (opt[0x7d0])
    {
        sub_0abe470(rt, Rm_AsGfx(depthCopy), 1, 0);
        *(uint32_t*)((uint8_t*)g_180cb98 + 0x30) = 0;
        sub_0b2c500(depthCopy, (uint8_t*)g_180cb98 + 0x30, 1);
    }
    sub_0b2cb40(depthCopy, rt->m_depths[2].m_surfaces, rt->m_depths[1].m_surfaces);
    if (sub_0b28670())
    {
        sub_0abe8f0(rt, Rm_AsGfx(depthCopy), 0x17, 1);
        sub_0abe8f0(rt, Rm_AsGfx(depthCopy), 0x18, 0x17);
    }
    else
    {
        sub_0abeb60(rt, Rm_AsGfx(depthCopy), 0x18, 1);
    }
    const uint8_t* p80 = *(const uint8_t* const*)(pFrame + 0xe0);
    bool b = p80[0x1c0] ? sub_0a65ea0(sub_0abb420(pView)) : false;
    if (b || *(void* const*)(pFrame + 0x810))
        sub_0b10750(g_1959c20, depthCopy, sub_0abb180(pView));
    *(uint32_t*)((uint8_t*)g_180cb98 + 0x38) = 0;
    sub_0b2c500(depthCopy, (uint8_t*)g_180cb98 + 0x38, 1);
    sub_0b2cfa0(depthCopy, 0);
    sub_0b3d630(depthCopy, s_pAsyncRenderCmpQueue);

    if (pFrame[0x820])
    {
        void* ssao[2];
        sub_0b2bc30(ssao, "Async Ssao Compute");
        sub_0b2bc50(ssao, 1, 0x800);
        sub_0b2bdf0(ssao, false);
        sub_0b2c610(ssao, (uint8_t*)g_180cb98 + 0x58, 1);
        sub_0b1e4e0(g_1959d60, ssao, pView, pFrame);
        *(uint32_t*)((uint8_t*)g_180cb98 + 0x60) = 0;
        sub_0b2c500(ssao, (uint8_t*)g_180cb98 + 0x60, 1);
        sub_0b2cfa0(ssao, 0);
        sub_0b3d630(ssao, s_pAsyncRenderCmpQueue);
    }

    void* water[2];
    sub_0b2bc30(water, "Async Water Depth Copy Compute");
    sub_0b2bc50(water, 1, 0x1000);
    sub_0b2bdf0(water, false);
    sub_0b2c610(water, (uint8_t*)g_180cb98 + 0x40, 1);
    sub_0b2cb40(water, rt->m_depths[22].m_surfaces, rt->m_depths[2].m_surfaces);
    *(uint32_t*)((uint8_t*)g_180cb98 + 0x48) = 0;
    sub_0b2c500(water, (uint8_t*)g_180cb98 + 0x48, 1);
    if (pFrame[0x821])
    {
        sub_0b8bbd0(water, pFrame);
        *(uint32_t*)((uint8_t*)g_180cb98 + 0x50) = 0;
        sub_0b2c500(water, (uint8_t*)g_180cb98 + 0x50, 1);
    }
    sub_0b2cfa0(water, 0);
    sub_0b3d630(water, s_pAsyncRenderCmpQueue);
}

// Texture views of the render-target manager as sub_0a94970 stores them.
static inline void* Rm_ColorView(uint32_t i)
{
    return Rm_Targets()->m_colors[i].m_view;
}
static inline void* Rm_DepthView(uint32_t i, uint32_t type = 0)
{
    return Rm_Targets()->m_depths[i].m_views[type];
}

// @func 0x00a94970
// Fills a 0x290-byte draw block (the job's +0x58 block; cleared first) with the texture views
// the scene passes read: render-target views, the fallback texture g_1a39230 where a feature is
// off, and a few objects' textures.  'pTex' (+0x120) defaults to colour target 35's view.  The
// shadow-map slot (+0x170) is the fallback when the sun shadow is negligible (global settings
// +0x9c and +0x98 clear and |light direction| * w < 1e-7 for the view settings at pView +0x10).
// Callers sub_0a8ecb0, sub_0a95470.  Slot roles [I].
void sub_0a94970(void** pOut, Unk_RenderViewCtx* pView, void* pTex, const uint8_t* pFrame)
{
    const uint8_t* s = (const uint8_t*)pView->m_10;
    bool ssr = s[0x1c0] ? sub_0a65ea0(sub_0abb420(pView)) : false;
    bool noSun = true;
    if (!g_1526120[0x9c] && *(const uint32_t*)(g_1526120 + 0x98) == 0)
    {
        __m128 v = _mm_setr_ps(((const float*)s)[0], ((const float*)s)[1], ((const float*)s)[2], 0.0f);
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(v, v)));
        noSun = 1e-07f > len * ((const float*)s)[3];
    }
    uint32_t numShadows = *(const uint32_t*)sub_0abb420(pView);
    memset(pOut, 0, 0x290);
    pOut[0xe8 / 8] = Rm_ColorView(161);
    void* p110;
    if (numShadows)
    {
        pOut[0xe0 / 8] = Rm_ColorView(173);
        p110 = Rm_ColorView(174);
    }
    else
    {
        pOut[0xe0 / 8] = g_1a39230;
        p110 = g_1a39230;
    }
    pOut[0x110 / 8] = p110;
    pOut[0xf0 / 8] = g_1a39230;
    pOut[0xf8 / 8] = *(void* const*)(*(const uint8_t* const*)(g_1a75f30 + 0x780) + 0x18);
    if (!pTex)
        pTex = Rm_ColorView(35);
    pOut[0x120 / 8] = pTex;
    pOut[0x100 / 8] = Rm_DepthView(1, 0);
    pOut[0x108 / 8] = Rm_DepthView(1, 1);
    pOut[0x1d8 / 8] = Rm_ColorView(125);
    pOut[0x230 / 8] = Rm_ColorView(63);
    void* p178;
    if (noSun)
    {
        pOut[0x170 / 8] = g_1a39230;
        p178 = g_1a39230;
    }
    else
    {
        int32_t mode = *(const int32_t*)(sub_09b1f00() + 0x170);
        uint64_t d = mode == 2 ? 6 : ((uint64_t)(mode != 1) | 4);
        pOut[0x170 / 8] = Rm_DepthView((uint32_t)d);
        p178 = Rm_ColorView(65);
    }
    pOut[0x178 / 8] = p178;
    pOut[0x180 / 8] = Rm_ColorView(106);
    pOut[0x1b0 / 8] = Rm_DepthView(21);

    // Local shadow depth targets, by the same counts as RenderLocalShadowPrePass.
    const uint8_t* o = (const uint8_t*)sub_0abb420(pView);
    uint32_t a = *(const uint32_t*)(sub_09b1f00() + 0x868);
    uint32_t n = *(const uint32_t*)(o + 0x784);
    if (n < a)
        n = a;
    int32_t sn = (int32_t)n;
    uint64_t local;
    if (sn < 2)
        local = 7;
    else if (sn == 2)
        local = 0x11;
    else if (sn < 5)
        local = 0x12;
    else
        local = (sn > 8) + 0x13;
    pOut[0x188 / 8] = Rm_DepthView((uint32_t)local);
    uint64_t local2 = *(const uint32_t*)((const uint8_t*)sub_0abb420(pView) + 0x788) < 3 ? 0xa : 0xb;
    pOut[0x190 / 8] = Rm_DepthView((uint32_t)local2);
    pOut[0x198 / 8] = Rm_ColorView(46);
    pOut[0x00 / 8] = **(const uint8_t* const*)(pFrame + 0x118) ? Rm_ColorView(78) : g_1a39230;
    pOut[0x10 / 8] = sub_0c12370(g_1a93220);
    pOut[0x40 / 8] = g_1a39230;
    pOut[0x28 / 8] = g_1a39230;
    pOut[0x30 / 8] = g_1a39230;
    pOut[0x270 / 8] = Rm_ColorView(148);
    pOut[0x278 / 8] = Rm_ColorView(149);
    pOut[0x220 / 8] = Rm_ColorView(23);
    void* p50;
    if (ssr)
    {
        pOut[0x48 / 8] = Rm_ColorView(21);
        p50 = Rm_ColorView(22);
    }
    else
    {
        pOut[0x48 / 8] = g_1a39230;
        p50 = g_1a39230;
    }
    pOut[0x50 / 8] = p50;
    pOut[0x118 / 8] = *(void* const*)(g_1a7c1f8 + 8);
    pOut[0x1e8 / 8] = Rm_ColorView(105);
    pOut[0x1f0 / 8] = Rm_DepthView(13);
    pOut[0x1f8 / 8] = Rm_ColorView(108);
    pOut[0x238 / 8] = Rm_ColorView(66);
    pOut[0x228 / 8] = *(void* const*)(g_1961b80 + 8);
    pOut[0x158 / 8] = Rm_DepthView(3);
    pOut[0x140 / 8] = Rm_DepthView(2);
    pOut[0x148 / 8] = Rm_DepthView(22, 0);
    pOut[0x150 / 8] = Rm_DepthView(22, 1);
    pOut[0x168 / 8] = Rm_DepthView(1);
    pOut[0xb0 / 8] = Rm_ColorView(5);
    pOut[0xb8 / 8] = Rm_ColorView(6);
    pOut[0xc0 / 8] = Rm_ColorView(7);
    pOut[0xc8 / 8] = Rm_ColorView(5);
    pOut[0xd0 / 8] = Rm_ColorView(6);
    pOut[0x280 / 8] = Rm_ColorView(4);
    pOut[0x260 / 8] = Rm_ColorView(155);
    pOut[0x128 / 8] = Rm_ColorView(4);
    pOut[0x130 / 8] = Rm_DepthView(1, 0);
    pOut[0x138 / 8] = Rm_DepthView(1, 1);
    pOut[0x250 / 8] = Rm_DepthView(24);
}

// @func 0x00a8c490
// DoLightCullingAndLocalShadowResolve [name: database, job-name record].  For every light of
// the view's light list that is neither spot nor omni and has a shadow info with +0x10 set:
// builds its shadow camera and stores a copy of the camera matrix (0x40 bytes, context 0x34,
// aligned 16) at light +0xc8.  With options +0x156 (sub_0a672e0, empty) or +0x16a, and the
// frame's +0xf0 byte +0x92: draws a red sphere (post-shape technique 0xc) per light, scaled by
// its radius (+0x0c).  Then the light pass sub_0b12f10, the post-geometry compute pass, label 1
// at g_180cb98 +0x60 (options +0x7d1 with frame +0x820), and a resolve of set 0x7d when
// g_181db24 +0x40 is set.
void DoLightCullingAndLocalShadowResolve(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    const uint8_t* opt = Rm_FrameOpt(p);
    const Unk_RuntimeLightList* pList = (const Unk_RuntimeLightList*)sub_0abb420(p->m_pView);
    sub_0b311e0(p->m_pCtx, *Rm_Opt(0x42c));
    for (uint64_t i = 0; i < pList->m_count; i++)
    {
        Unk_RuntimeLight* pLight = pList->m_lights ? pList->m_lights[i] : NULL;
        if ((uint16_t)(((pLight->m_flags >> 4) & 7) - 1) < 2)
            continue;
        // Light +0xc8: the shadow matrix copy; +0xd0: shadow info whose +0x10 must be set.
        const uint8_t* pInfo = *(const uint8_t* const*)((const uint8_t*)pLight + 0xd0);
        if (!pInfo || !*(void* const*)(pInfo + 0x10))
            continue;
        Unk_RenderCamera cam;
        sub_0a62c60(pLight, *(const Unk_LocalShadowInfo* const*)(sub_09b1f00() + 0xe0), &cam);
        sub_0aa8850(&cam);
        Unk_AllocContext ac = { 0x34 };
        Unk_Mat44* pMat = (Unk_Mat44*)sub_0c81270(0x40, &ac, 0x10);
        *(Unk_Mat44**)((uint8_t*)pLight + 0xc8) = pMat;
        *pMat = cam.m_0c0;
    }

    bool show;
    if (Rm_FrameOpt(p)[0x156])
    {
        sub_0a672e0();   // empty; the original passes the list and the view's +0x08 [V 0xa8c66c]
        show = true;
    }
    else
    {
        show = Rm_FrameOpt(p)[0x16a] != 0;
    }
    if (show && (*(const uint8_t* const*)(p->m_88 + 0xf0))[0x92])
    {
        sub_0abd6e0(g_17a1290, p->m_pCtx, 0, 0, 0, 0);
        sub_0b4b920(p->m_pCtx, g_179fb98.m_1a0[3], 0);
        sub_0b4b980(p->m_pCtx, g_179fb98.m_108[1]);
        sub_0b4b840(p->m_pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        uint32_t n = pList->m_count;
        for (int32_t i = 0; i != (int32_t)n; i++)
        {
            __m128 l = UnkR_Load(pList->m_lights[i]->m_pos);   // position, radius in w
            Unk_Mat44 m;
            Rm_ScaleTranslateTimesView(&m, _mm_cvtss_f32(UnkV_Splat3(l)), _mm_blend_ps(l, _mm_set1_ps(1.0f), 8));
            _MM_TRANSPOSE4_PS(m.row[0].m, m.row[1].m, m.row[2].m, m.row[3].m);
            void* cb[1];
            cb[0] = sub_0ba4cf0(p->m_pCtx, &m);
            SetVsConstantBuffers(p->m_pCtx, 0, 1, cb);
            Unk_Vec4f color = { { 1.0f, 0.0f, 0.0f, 1.0f } };
            cb[0] = sub_0ba4eb0(p->m_pCtx, &color);
            SetPsConstantBuffers(p->m_pCtx, 0, 1, cb);
            Unk_GfxContext* c = p->m_pCtx;
            sub_0b91380((Unk_PostShape*)g_1a79368, c,
                        (const Unk_PostTechnique*)sub_0bb8ef0(&g_1a7c208, 0xc));
        }
    }
    sub_0b12f10(p->m_pCtx, p->m_pView, p->m_88);
    sub_0b93730((Unk_PostGeometry*)g_1a793c0, p->m_pCtx, p->m_pView);
    if (opt[0x7d1] && p->m_88[0x820])
        sub_0b2ecb0(p->m_pCtx, (uint8_t*)g_180cb98 + 0x60, 1);
    if (g_181db24[0x40])
        sub_0abdd50(g_17a1290, p->m_pCtx, 0x7d, 0, 0);
    Rm_EndJob(pCtx, pCtx2);
}

// Render manager members beyond Unk_177f750 as declared (unk/render.h): three instance lists
// (Unk_FgInstanceList, 0x4008 bytes) at +0x98, +0x40a0 and +0x80a8 [V 0xa874b3, 0xa874d0,
// 0xa87519], and +0x10 the frame block [V 0xa87059].  Proposal: declare them in Unk_177f750.
static inline Unk_FgInstanceList* Rm_MgrList(Unk_177f750* pMgr, uint32_t off)
{
    return (Unk_FgInstanceList*)((uint8_t*)pMgr + off);
}

// Previous value of options +0x7ec (file-static: rip-relative) [V 0xa8710f].
static int32_t g_178c300;

// @func 0x00a87010
// BeginFrame [name: database; assert function name].  Stores the frame block; when the display
// mode (options +0xf0), the byte +0x7d0, the word +0x7d4 or the zero-ness of +0x7ec changed
// since the last re-init (the first values kept in three guarded statics), re-creates the
// display size, render targets, swap chain and the size-dependent passes.  Then publishes the
// backgrounds to the frame, initialises view context 0, runs SetupVisibility for every
// background, initialises the frame's scene view (kind 3) with the camera, its viewport size
// (colour target 4) and depth range, and fills the three foreground instance lists through
// the distance filter (modes 3 and 0).  Caller RenderFrameJob (0xe5d0).
void BeginFrame(Unk_177f750* pMgr, const Unk_RenderCamera* pCam, uint8_t* pFrame, Unk_1a88070* pSettings,
                void* p90, void* pInstances)
{
    pMgr->m_88 = 1;
    sub_0ad3780(&g_180cb98);
    *(uint8_t**)((uint8_t*)pMgr + 0x10) = pFrame;
    pMgr->m_90 = p90;
    const uint8_t* opt = *(const uint8_t* const*)(pFrame + 0xe8);
    static int32_t s_mode = *(const int32_t*)(opt + 0xf0);    // g_178c2d0
    static uint8_t s_7d0 = opt[0x7d0];                        // g_178c2e0
    static int32_t s_7d4 = *(const int32_t*)(opt + 0x7d4);    // g_178c2f0
    int32_t v7ec = *(const int32_t*)(opt + 0x7ec);
    bool changed = (v7ec == 0 && g_178c300 != 0) || (v7ec != 0 && g_178c300 == 0);
    if (*(const int32_t*)(opt + 0xf0) != s_mode || opt[0x7d0] != s_7d0 ||
        *(const int32_t*)(opt + 0x7d4) != s_7d4 || changed)
    {
        Unk_RenderTargetMgr* rt = Rm_Targets();
        sub_0ab0600(&g_179f820, *(const uint32_t*)(opt + 0xf0));
        sub_0abf090(rt, (Unk_GfxDevice*)sub_0b3a610());
        uint32_t width = g_179f820.field_08;
        uint32_t height = g_179f820.field_0c;
        InitSwapChain(0, width, height, sub_0ac0580(rt), 0);
        uint32_t w = rt->m_colors[4].m_width;
        if (!w)
            w = 1;
        uint32_t h = rt->m_colors[4].m_height;
        if (!h)
            h = 1;
        sub_0b86fa0(g_1a75f30, (Unk_GfxDevice*)sub_0b3a610(), w, h);
        sub_0b0f940(g_1959c20);
        sub_0b12610(&g_1959d48);
        s_mode = *(const int32_t*)(opt + 0xf0);
        s_7d0 = opt[0x7d0];
        s_7d4 = *(const int32_t*)(opt + 0x7d4);
        g_178c300 = *(const int32_t*)(opt + 0x7ec);
    }

    Unk_BackgroundMgr* pBgs = Rm_Backgrounds();
    UpdateBackgroundsForRendering(pBgs);
    sub_0a9b420((Unk_BackgroundMgr*)(pFrame + 0x1c0), pBgs);
    Unk_RenderViewCtx* pView = (Unk_RenderViewCtx*)pMgr->m_18;
    sub_0abb110(pView, 0, sub_0aae490(), 0, 0, pSettings, NULL);
    for (int32_t i = 0; (uint32_t)i < Rm_NumBackgrounds(pBgs); i++)
    {
        Unk_Background* pBg = Rm_GetBackground(pBgs, i);
        RECON_ASSERT(pBg, "pBackground", s_file, "BeginFrame", 0x38d);
        SetupVisibility(pBg, (void*)pCam, NULL, pFrame);
    }

    float farDist = sub_0b9aa90(&g_1a7b050, pSettings);
    Unk_SceneView* pSv = (Unk_SceneView*)sub_0abb190(pView);
    sub_0ab10b0((Unk_ab10b0*)pSv);
    sub_0ab1140(pSv, 3, pCam, NULL, pView, 0.0f, NULL, NULL, NULL, NULL, 0);
    Unk_RtColorTarget* t = &Rm_Targets()->m_colors[4];
    float size[2];
    size[0] = t->m_width ? (float)t->m_width : 1.0f;
    size[1] = t->m_height ? (float)t->m_height : 1.0f;
    sub_0b95b50(pSv->m_pViewportConsts, size);
    const uint8_t* pViewSettings = (const uint8_t*)pView->m_10;
    sub_0b95bf0(pSv->m_pViewportConsts, farDist - *(const float*)(pViewSettings + 0x46c), farDist);
    pSv->sub_0ab10c0((const uint8_t*)pView->m_10, 1, pFrame);
    *(const Unk_RenderCamera**)(Rm_ViewBlock(pView) + 0x300) = pCam;
    sub_0b9ded0(&g_1a7b050, pView->m_10);
    g_19b39a8 = g_1525e08[0xad];
    if (*Rm_Opt(0xfc))
        sub_0b3a600();

    Unk_FgInstanceList* pList = Rm_MgrList(pMgr, 0x98);
    sub_0acd440(pList, pInstances);
    Rm_FgDistanceFilter filter(pList, *(const uint8_t* const*)(pFrame + 0xf0));
    const Unk_RenderCamera* pFrameCam = *(const Unk_RenderCamera* const*)(pFrame + 0xd8);
    Unk_Vec4f pos = pFrameCam->m_230;
    sub_0acd190(Rm_MgrList(pMgr, 0x40a0), &filter, 0, 3, &pos);
    Unk_Vec4f pos2 = pFrameCam->m_230;
    sub_0acd190(Rm_MgrList(pMgr, 0x80a8), &filter, 0, 0, &pos2);
}

// Pass-constants block, 0x290 bytes, as copied from job +0x58 / +0x70 [V 0xa8cea2: built by
// sub_0b95520 and overwritten by a 0x290-byte copy].  File-local view.
struct alignas(32) Rm_PassConsts   // file-local
{
    uint8_t   pad_000[0x50];
    Unk_Vec4f m_50;               // +0x50 [V 0xa8d14f]
    Unk_Vec4f m_60;               // +0x60 [V 0xa8d158]
    uint8_t   pad_070[0x220];
};

// @func 0x00a8ce50
// RenderScreenSpaceSubsurfaceScattering [name: database, job-name record].  Unless
// g_1526120 +0xae is set: copies the job's +0x70 constants and sets +0x50 = (0.5, 0, 0, 0) and
// +0x60 = (0.5, -0.5, 0.5, 0.5); binds set 0x79, clears its colour surfaces to g_1525ef0 and
// depth target 13 to 1.0; draws particles with those constants in place of job +0x70; then the
// scene pass (0xd, 9) with the job's own +0x58 constants.
void RenderScreenSpaceSubsurfaceScattering(Rm_RenderJobParams* p)
{
    Unk_GfxContext* pCtx = p->m_pCtx;
    Unk_GfxContext* pCtx2 = p->m_pCtx2;
    Rm_BeginJob(pCtx, pCtx2);
    if (!g_1526120[0xae])
    {
        Rm_PassConsts consts;
        sub_0b95520(&consts);
        memcpy(&consts, p->m_70, sizeof(consts));
        sub_0abd6e0(g_17a1290, p->m_pCtx, 0x79, 0, 0, 0);
        Unk_Vec4f c50 = { { 0.5f, 0.0f, 0.0f, 0.0f } };
        Unk_Vec4f c60 = { { 0.5f, -0.5f, 0.5f, 0.5f } };
        consts.m_50 = c50;
        consts.m_60 = c60;
        Rm_ClearSetSurfaces(p->m_pCtx, 0x79, &g_1525ef0);
        sub_0b30fa0(p->m_pCtx, Rm_Targets()->m_depths[13].m_surfaces, 1, 1, 1, 1.0f);
        Rm_ParticleDrawArgs args = {};
        args.m_00 = Rm_Buffers(p)->m_30;
        args.m_08[0] = p->m_60;
        args.m_08[1] = p->m_68;
        args.m_08[2] = &consts;
        args.m_08[3] = p->m_78;
        args.m_28 = 0;
        sub_0b63030((uint8_t*)p->m_48, p->m_pCtx2, &args, NULL, true);
        if (*Rm_Opt(0x7d0))
            sub_0b32c90(p->m_pCtx, 0);
        const Rm_JobBuffers* b = Rm_Buffers(p);
        sub_0ab33a0(g_179faf8, p->m_pCtx, p->m_pCtx2, 0xd, 9, b->m_28, b->m_30, b->m_48, p->m_18, p->m_20,
                    (void*)p->m_88, p->m_40, p->m_48, p->m_50, p->m_58, b->m_08, p->m_c0, &p->m_c4, &p->m_d0,
                    &p->m_c8, 0);
    }
    Rm_EndJob(pCtx, pCtx2);
}

// Constant buffer of MergeToHiresBuffer, 0x20 bytes (0x18 written) [V 0xa8e708..0xa8e727].
struct Rm_MergeConstants   // file-local
{
    uint32_t m_x0;        // +0x00 tile rectangle in display pixels [I]
    uint32_t m_y0;        // +0x04
    uint32_t m_x1;        // +0x08
    uint32_t m_y1;        // +0x0c
    int32_t  m_dx;        // +0x10 destination offset minus m_x0 [I]
    int32_t  m_dy;        // +0x14
};

// @func 0x00a8e530
// MergeToHiresBuffer [name: database; assert function name].  When hi-res capture pass
// m_subPixelIdx (1..count-1) has finished its frame: binds the back-buffer surface of this frame,
// then a compute pass (8x8 groups over the display) copies the camera's tile, chosen by its
// scale/offset at +0x260, from 'pSrcView' into the UAV of colour target 3 (float buffer) or
// 0 / 1 / 2 / 109 (tiles per side 4 / 3 / 2 / other), and advances m_subPixelIdx.
// Caller 0x75bb60 (cutscene-capture.cpp).
void MergeToHiresBuffer(Unk_GfxContext* pCtx, const Unk_RenderCamera* pCam, void* pSrcView,
                        bool mergeToFloatBuffer)
{
    Unk_RenderOptions* opt = (Unk_RenderOptions*)g_181a770;
    RECON_ASSERT(!mergeToFloatBuffer || opt->field_48c == 2,
                 "!mergeToFloatBuffer || g_renderOptions.m_hirezCaptureXNumber == 2", s_file,
                 "MergeToHiresBuffer", 0xeab);
    int32_t idx = opt->m_subPixelIdx;
    if (idx <= 0 || (uint32_t)idx >= (uint32_t)sub_0aebcd0(opt))
        return;
    if (!IsHiresCaptureFrameDone(opt, opt->m_subPixelIdx))
        return;

    uint32_t width = g_179f820.field_08;
    uint32_t height = g_179f820.field_0c;
    Unk_RenderTargetMgr* rt = Rm_Targets();
    sub_0b309c0(pCtx, &rt->m_7a00[sub_0b3a620()], 0, 0);
    sub_0b30860(pCtx);

    const float* so = pCam->m_260.m;   // scale x, scale y, offset x, offset y
    uint32_t sx = (uint32_t)so[0];
    uint32_t sy = (uint32_t)so[1];
    int32_t ox = (int32_t)so[2];
    int32_t oy = (int32_t)so[3];
    uint32_t x0 = (uint32_t)(1 - ox) == sx ? 0 : width >> 2;
    uint32_t dx = (uint32_t)(1 - ox) == sx ? 0 : (2 * sx - 2 * (1 - ox) + 1) * (width >> 2);
    uint32_t x1 = sx + ~ox == 0 ? width : (width * 3) >> 2;
    uint32_t y0 = (uint32_t)(1 - oy) == sy ? 0 : height >> 2;
    uint32_t dy = (uint32_t)(1 - oy) == sy ? 0 : (2 * sy - 2 * (1 - oy) + 1) * (height >> 2);
    uint32_t y1 = sy + ~oy == 0 ? height : (height * 3) >> 2;

    void* pGpu = NULL;
    void* pAlloc = *(void**)(g_1a75f30 + 0x5d8);
    Rm_MergeConstants* pCb = (Rm_MergeConstants*)sub_0b436b0(&pAlloc, 0x20, &pGpu);
    pCb->m_x0 = x0;
    pCb->m_y0 = y0;
    pCb->m_x1 = x1;
    pCb->m_y1 = y1;
    pCb->m_dx = dx - x0;
    pCb->m_dy = dy - y0;
    void* pAlloc2 = *(void**)(g_1a75f30 + 0x5d8);
    sub_0b437d0(&pAlloc2, pCtx, pCb, 0x20);
    void* bufs[1] = { pGpu };
    sub_0b31df0(pCtx, 0, 1, bufs);
    void* views[1] = { pSrcView };
    sub_0b32210(pCtx, 0, 1, views);
    uint64_t dst;
    if (mergeToFloatBuffer)
        dst = 3;
    else if (opt->field_48c == 4)
        dst = 0;
    else if (opt->field_48c == 3)
        dst = 1;
    else if (opt->field_48c == 2)
        dst = 2;
    else
        dst = 0x6d;
    void* uavs[1] = { rt->m_colors[dst].m_uav };
    sub_0b32230(pCtx, 0, 1, uavs);
    sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x300));
    void* pLabel = NULL;
    sub_0b30340(pCtx, width >> 3, height >> 3, 1, &pLabel);
    sub_0b30710(pCtx, pLabel);
    sub_0b30870(pCtx);
    opt->m_subPixelIdx++;
}


// @func 0x00a977d0
// Appends the candidates not hidden (instance byte +0x199 bit 4) whose bounding-sphere centre
// (sub_0afb7f0() +0xb0) lies within the instance's distance range: +0xc4 near and +0xc8 far
// (0 = none), scaled by the LOD scale g_1526068 * g_152606c * g_1526070, biased by g_180cb94 and
// clamped at 0.  The near limit is ignored when the instance flag 0x400 (+0x198) is set and
// 'mode' is 0 or 1, or 3 with frame byte +0x9f or +0xa1 set.  'a' is never read.
void Rm_FgDistanceFilter::Filter(Unk_FgInstanceList* pOut, uint32_t a, uint32_t mode, const Unk_Vec4f* pPos)
{
    (void)a;
    float bias = g_180cb94;
    float scale = g_1526068 * g_152606c * g_1526070;
    for (uint32_t i = 0; i < m_pCandidates->m_count; i++)
    {
        Unk_FgInstance* pInst = m_pCandidates->m_items[i];
        const uint8_t* pb = (const uint8_t*)pInst;
        if (pb[0x199] & 0x10)
            continue;
        __m128 d = _mm_sub_ps(_mm_loadu_ps((const float*)(sub_0afb7f0(pInst) + 0xb0)), UnkR_Load(*pPos));
        float dist2 = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)));
        bool keepNear;
        if (mode == 0 || mode == 1)
            keepNear = (*(const uint32_t*)(pb + 0x198) & 0x400) != 0;
        else if (mode == 3 && (m_pFrameData[0x9f] || m_pFrameData[0xa1]))
            keepNear = (pb[0x199] & 4) != 0;
        else
            keepNear = false;
        float nearDist = *(const float*)(sub_0afb7f0(pInst) + 0xc4);
        float farDist = *(const float*)(sub_0afb7f0(pInst) + 0xc8);
        float n = 0.0f;
        if (nearDist != 0.0f)
        {
            n = nearDist * scale + bias;
            n = 0.0f > n ? 0.0f : n;
        }
        float f = 0.0f;
        if (farDist != 0.0f)
        {
            f = farDist * scale + bias;
            f = 0.0f > f ? 0.0f : f;
        }
        if (!keepNear && dist2 < n * n)
            continue;
        if (f != 0.0f && f * f <= dist2)
            continue;
        pOut->m_items[pOut->m_count] = pInst;
        pOut->m_count++;
    }
}

// @func 0x00a977b0
// Empty.  No references.
void sub_0a977b0()
{
}

// @func 0x00a977c0
// Empty.  No references.
void sub_0a977c0()
{
}

// ---- render-44: the post draw (0xa95470) ----

// Mirror of movie-rendering.cpp's placeholder class (file-local there; its only caller is
// below).  Proposal: move it to unk/render.h.  File-local mirror.
class Unk_MovieRenderer
{
public:
    void Render(Unk_GfxContext* pCtx);   // 0xac4390 [N]
};

// One constant-buffer list of the eight built by sub_0b63b20 (0x18 bytes; the pool's count,
// entries and scope) [V 0xa95af3..0xa95b0b].  File-local.
struct Rm_CbList   // file-local
{
    uint32_t m_count;      // +0x00
    uint8_t  pad_04[4];
    void*    m_pEntries;   // +0x08
    uint32_t m_scope;      // +0x10
    uint8_t  pad_14[4];
};
static inline void Rm_CopyPool(Rm_CbList* pList, const Unk_CBufferPool* pPool)
{
    pList->m_scope = pPool->m_scope;
    pList->m_pEntries = pPool->m_pEntries;
    pList->m_count = pPool->m_count;
}

// Writes (width, height, 0, 0) of the display (g_179f820) into a 16-byte block of the constant
// allocator g_1a75f30 +0x550 and returns its GPU address [V 0xa964e7..0xa96576].
static inline void* Rm_ScreenSizeConstants(Unk_GfxContext* pCtx, uint32_t width, uint32_t height)
{
    void* pGpu = NULL;
    void* pAlloc = *(void**)(g_1a75f30 + 0x550);
    float* pCb = (float*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
    pCb[0] = (float)width;
    pCb[1] = (float)height;
    pCb[2] = 0.0f;
    pCb[3] = 0.0f;
    sub_0b437d0(&pAlloc, pCtx, pCb, 0x10);
    return pGpu;
}

// @func 0x00a95470
// The post part of the main draw (caller sub_0a96dc0).  With rain active (sub_0a87b20 inlined
// on frame +0xe0) builds the rain camera (sub_0c0f680).  Opens the 'MainDrawPost' context; draws
// the movie (frame +0x8e0) or, with options +0x6df, sub_0b8c520; unless +0x6df (or with the
// g_1525f88 texture) clears and fills back-buffer set 0x54 from that texture (g_1a39230 when
// none).  Unless +0x6df: sky fog (sub_0b93f40), and a particle draw with 0x290-byte constants
// holding the rain camera's projected axes and options.  Then a 0x290-byte draw block (filled by
// sub_0a94970 with +0x6df), set 0x57 cleared to (0, 0, 0, 1), particle passes 7 and 8, and when
// options +0x6db got set the composition into set 0x54 (shape 0x76 / 0x77 by +0x6da).  The
// debug view: the last of many g_181db24 flags picks a texture, a shape and a scale / offset for
// one quad in window context 0.  Mesh-deform stats, particle and gui window draws, the
// screen-shot preparation, and with options +0x7d0 a compute pass over colour targets 27, 181
// and 28 before the context is submitted.
// Original behaviour kept: without rain the rain camera's +0xc0 matrix is read uninitialised;
// a negative g_1526120 +0x64 indexes before the shape table.
void sub_0a95470(Unk_177f750* pMgr)
{
    Unk_RenderViewCtx* pView = (Unk_RenderViewCtx*)pMgr->m_18;
    const Unk_RenderCamera* pMainCam = sub_0abb180(pView);
    Unk_RenderCamera rainCam;
    if (sub_0a87b20(*(void* const*)(*(const uint8_t* const*)((uint8_t*)pMgr + 0x10) + 0xe0)))   // inlined
        sub_0c0f680(g_1a94480, &rainCam, (void*)pMainCam,
                    *(void* const*)(*(const uint8_t* const*)((uint8_t*)pMgr + 0x10) + 0xe0));

    Unk_AllocContext ac = { 0x32 };
    Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)"MainDrawPost", 0xffffffff, (void*)GetCurrentFrameNumber(), &ac);
    sub_0b2b930(pCtx, 0);
    sub_0b32df0(pCtx);
    uint8_t* pFrame = *(uint8_t**)((uint8_t*)pMgr + 0x10);
    bool movie = pFrame[0x8e0] != 0;
    if (!movie && (*(const uint8_t* const*)(pFrame + 0xe8))[0x6df])
    {
        Unk_WindowContext win(1, NULL);
        sub_0b8c520(&win, pCtx, pView, *(const uint8_t* const*)((uint8_t*)pMgr + 0x10));
    }
    if (movie)
    {
        // UNRESOLVED: the caller also sets edx = 0, which Render never reads [V 0xa95602].
        ((Unk_MovieRenderer*)g_17aa720)->Render(pCtx);
    }

    Unk_RenderTargetMgr* rt = Rm_Targets();
    const uint8_t* pTexObj = g_1525f88[0x10] ? *(const uint8_t* const*)g_1525f88 : NULL;
    if (pTexObj || !(*(const uint8_t* const*)(*(const uint8_t* const*)((uint8_t*)pMgr + 0x10) + 0xe8))[0x6df])
    {
        sub_0abd6e0(g_17a1290, pCtx, 0x54, 0, 0, true);
        sub_0b30fa0(pCtx, rt->m_7a20, 3, 1, 1, 1.0f);
        void* tex[1];
        tex[0] = pTexObj ? *(void* const*)(pTexObj + 0x10) : g_1a39230;
        sub_0a869f0(pCtx);   // inlined in the original
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        SetPsTextures(pCtx, 0, 1, tex);
        sub_0b90ea0(g_1a79368, pCtx, 0, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    }
    sub_0abd6e0(g_17a1290, pCtx, 0x54, 0, 0, true);
    if (!(*(const uint8_t* const*)(*(const uint8_t* const*)((uint8_t*)pMgr + 0x10) + 0xe8))[0x6df])
    {
        sub_0b93f40(sub_0abb3b0(pView), pView, pMainCam, GetSkyFogColor());
        sub_0b65c60((Unk_CBufferPoolList*)&g_1a75690);
        Rm_PassConsts consts;
        sub_0b95520(&consts);
        const uint8_t* s = (const uint8_t*)pView->m_10;   // view 0 (manager +0x28)
        memset(&consts, 0, 0x290);
        uint8_t* c = (uint8_t*)&consts;
        *(uint32_t*)(c + 0x80) = *(const uint32_t*)(g_1526120 + 0x54);
        const uint8_t* pAmb = (const uint8_t*)g_1961cd8;
        uint32_t mode = 1;
        if (!*Rm_Opt(0x69c))
            mode = pAmb[0x1e6] ? 2 : 0;
        *(uint32_t*)(c + 0x84) = mode;
        float* v = (float*)(c + 0xf0);
        v[0] = *(const float*)(pAmb + 0x1dc);
        v[1] = *(const float*)(pAmb + 0x1e0);
        v[2] = 0.0f;
        v[3] = 0.0f;
        float s358 = *(const float*)Rm_Opt(0x358);
        v = (float*)(c + 0xb0);
        v[0] = *(const float*)Rm_Opt(0x354);
        v[1] = *(const float*)Rm_Opt(0x350);
        v[2] = s358;
        v[3] = 1.0f - s358;
        *(Unk_Vec4f*)(c + 0xd0) = *(const Unk_Vec4f*)(g_1a79ad0 + 0xd0);
        *(uint32_t*)(c + 0x170) = 4;
        v = (float*)(c + 0xa0);
        v[0] = 1.0f;
        v[1] = *(const float*)(s + 0x10a0);
        v[2] = 1.0f;
        v[3] = 1.0f;
        static const Unk_Vec4f kRows[4] = {
            { { 2.0f, 0.0f, 0.0f, -1.0f } }, { { 0.0f, -2.0f, 0.0f, 1.0f } },
            { { 0.0f, 0.0f, 1.0f, 0.0f } },  { { 0.0f, 0.0f, 0.0f, 1.0f } } };
        for (int r = 0; r < 4; r++)
            *(Unk_Vec4f*)(c + 0x180 + r * 0x10) = kRows[r];
        v = (float*)(c + 0x1c0);
        v[0] = *(const float*)(s + 0x710);
        v[1] = *(const float*)(s + 0x714);
        v[2] = *(const float*)(s + 0x718);
        v[3] = 0.0f;
        // Columns 0..2 of the rain camera's +0xc0 matrix: column 0 * 0.5 + (0, 0, 0, 0.5),
        // column 1 * -0.5 + (0, 0, 0, 0.5), column 2 [V 0xa959a4..0xa959f7].
        const float* m = (const float*)&rainCam.m_0c0;
        float* c0 = (float*)(c + 0x20);
        float* c1 = (float*)(c + 0x30);
        float* c2 = (float*)(c + 0x40);
        for (int r = 0; r < 4; r++)
        {
            float bias = r == 3 ? 0.5f : 0.0f;
            c0[r] = m[r * 4 + 0] * 0.5f + bias;
            c1[r] = m[r * 4 + 1] * -0.5f + bias;
            c2[r] = m[r * 4 + 2];
        }
        uint8_t zero40[0x40];
        memset(zero40, 0, sizeof(zero40));
        Rm_ParticleDrawArgs args = {};
        args.m_00 = *(void* const*)(sub_0abb190(pView) + 0x30);   // the scene view's viewport constants
        args.m_08[0] = sub_0abb3d0(pView);
        args.m_08[1] = sub_0abb3b0(pView);
        args.m_08[2] = &consts;
        args.m_08[3] = zero40;
        args.m_28 = 0;
        sub_0b63030((uint8_t*)&g_1a74310, pCtx, &args, NULL, true);
    }

    Unk_AllocContext ac2 = { 0x34 };
    void** pBlock = (void**)sub_0c81190(0x290, &ac2);
    memset(pBlock, 0, 0x290);
    Rm_CbList lists[8];
    sub_0b63b20((Unk_CBufferBindList*)lists);
    Rm_CopyPool(&lists[0], &g_1a74310);
    pFrame = *(uint8_t**)((uint8_t*)pMgr + 0x10);
    if ((*(const uint8_t* const*)(pFrame + 0xe8))[0x6df])
    {
        Rm_CopyPool(&lists[6], &g_1a75650);
        sub_0a94970(pBlock, pView, NULL, pFrame);
    }
    sub_0abd6e0(g_17a1290, pCtx, 0x57, 0, 0, false);
    Unk_Vec4f black = { { 0.0f, 0.0f, 0.0f, 1.0f } };
    Rm_ClearSetSurfaces(pCtx, 0x57, &black);
    *(uint16_t*)Rm_Opt(0x6da) = 0;   // +0x6da and +0x6db
    sub_08cd470(g_16970f0, pCtx, 0, lists, pBlock, 7, 0);
    sub_08cd470(g_16970f0, pCtx, 0, lists, pBlock, 8, 0);
    if (*Rm_Opt(0x6db))
    {
        Rm_BindSetSurfaces(pCtx, 0x57);
        sub_0abeb80(g_17a1290, pCtx, 0x57, 0, 0, 1);
        Rm_BindSetSurfaces(pCtx, 0x54);
        sub_0abd6e0(g_17a1290, pCtx, 0x54, 0, 0, true);
        sub_0a869f0(pCtx);   // inlined in the original
        sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
        sub_0b4b980(pCtx, g_179fb98.m_108[0]);
        sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
        void* tex[3];
        if (*Rm_Opt(0x6da))
        {
            tex[0] = rt->m_colors[29].m_view;
            tex[1] = rt->m_colors[30].m_view;
            tex[2] = rt->m_colors[27].m_view;
            SetPsTextures(pCtx, 0, 3, tex);
        }
        else
        {
            tex[0] = rt->m_colors[29].m_view;
            tex[1] = rt->m_colors[27].m_view;
            SetPsTextures(pCtx, 0, 2, tex);
        }
        sub_0b90ea0(g_1a79368, pCtx, *Rm_Opt(0x6da) ? 0x77 : 0x76, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
    }
    *Rm_Opt(0x6da) = 0;
    {
        Unk_WindowContext win(1, NULL);
        sub_0abdcb0(rt, win.m_08, 1, false);
    }

    {
        // The debug view in window context 0.  'dbg' is g_181db24; each set flag overrides the
        // texture, the quad shape and the scale (sx, sy) / offset (ox, oy) chosen before it.
        Unk_WindowContext win(0, NULL);
        const uint8_t* opt = *(const uint8_t* const*)(*(const uint8_t* const*)((uint8_t*)pMgr + 0x10) + 0xe8);
        sub_0abd6e0(g_17a1290, win.m_08, opt[0x7d0] ? 0x55 : 0x54, 0, 0, true);
        Unk_GfxContext* c = win.m_08;
        const Unk_RenderCamera* pCam = sub_0abb180(pView);
        const uint8_t* pObj = (const uint8_t*)sub_0abb420(pView);
        void* tex[1] = { NULL };
        uint32_t width = g_179f820.field_08;
        uint32_t height = g_179f820.field_0c;
        const uint8_t* dbg = g_181db24;
        if (dbg[0])
            sub_0b9f540(&g_1a7b050, c);
        uint32_t shape;
        bool have;
        float sx, sy, ox, oy;
        if (dbg[0x0e])
        {
            tex[0] = rt->m_colors[66].m_view;
            shape = 0;
            have = true;
        }
        else
        {
            shape = 0x32;
            have = false;
        }
        if (dbg[0x08] || dbg[0x0b])
        {
            tex[0] = rt->m_colors[121].m_view;
            shape = 0x32;
            have = true;
        }
        if (dbg[0x03])
        {
            tex[0] = rt->m_colors[121].m_view;
            sy = 0.71111f;
            oy = 0.28f;
            shape = 0;
            have = true;
        }
        else
        {
            sy = 0.4f;
            oy = 0.5f;
        }
        if (dbg[0x04])
        {
            tex[0] = rt->m_colors[121].m_view;
            sy = 0.71111f;
            oy = 0.28f;
            shape = 0;
            have = true;
        }
        if (dbg[0x48])
        {
            tex[0] = rt->m_depths[21].m_views[0];
            shape = 0;
            have = true;
        }
        if (dbg[0x01])
        {
            void* pGpu = NULL;
            void* pAlloc = *(void**)(g_1a75f30 + 0x660);
            float* pCb = (float*)sub_0b436b0(&pAlloc, 0x10, &pGpu);
            pCb[0] = (float)*(const int32_t*)(g_1526120 + 0x60);
            pCb[1] = 0.0f;
            pCb[2] = 0.0f;
            pCb[3] = 0.0f;
            void* pAlloc2 = *(void**)(g_1a75f30 + 0x660);
            sub_0b437d0(&pAlloc2, c, pCb, 0x10);
            void* cb[1] = { pGpu };
            SetPsConstantBuffers(c, 2, 1, cb);
            uint32_t a = *(const uint32_t*)(sub_09b1f00() + 0x868);
            uint32_t n = *(const uint32_t*)(pObj + 0x784);
            if (n < a)
                n = a;
            int32_t k = (int32_t)n;
            uint32_t depth;
            if (k < 2)
                depth = 7;
            else if (k == 2)
                depth = 0x11;
            else if (k < 5)
                depth = 0x12;
            else
                depth = 0x13 + (k > 8);
            sy = 0.71111f;
            oy = 0.28f;
            shape = 0x3e;
            tex[0] = rt->m_depths[depth].m_views[0];
            have = true;
        }
        if (dbg[0x09] || dbg[0x4b] || dbg[0x0f] || dbg[0x4a] || dbg[0x34] || dbg[0x31] || dbg[0x33] ||
            dbg[0x32] || dbg[0x41] || dbg[0x1c] || dbg[0x3c] || dbg[0x12] || dbg[0x13] || dbg[0x3e] ||
            dbg[0x44] || dbg[0x15] || dbg[0x45] || dbg[0x46] || dbg[0x3d] || dbg[0x17] || dbg[0x0c] ||
            dbg[0x4e])
        {
            tex[0] = rt->m_colors[121].m_view;
            shape = 0;
            have = true;
        }
        else if (dbg[0x4f] || dbg[0x50])
        {
            tex[0] = rt->m_colors[121].m_view;
            shape = 1;
            have = true;
        }
        if (dbg[0x10])
        {
            tex[0] = rt->m_colors[72].m_view;
            shape = 0x40;
            have = true;
        }
        if (dbg[0x06])
        {
            sx = 0.53333336f;
            sy = 0.94814813f;
            ox = 0.4f;
            oy = 0.03f;
            shape = 0x54;
            tex[0] = *(void* const*)(*(const uint8_t* const*)(g_1a75f30 + 0x758) + 0x18);
            have = true;
        }
        else
        {
            sx = 0.4f;
            ox = 0.55f;
        }
        if (dbg[0x07])
        {
            tex[0] = *(void* const*)(*(const uint8_t* const*)(g_1a75f30 + 0x768) + 0x18);
            sub_0a869f0(c);   // inlined in the original
            sy = 0.71111f;
            oy = 0.28f;
            have = true;
        }
        if (dbg[0x40] || dbg[0x1a] || dbg[0x02])
        {
            tex[0] = rt->m_colors[121].m_view;
            shape = 0x37;
            have = true;
        }
        if (dbg[0x0d] || dbg[0x05])
        {
            static const uint32_t kShapes[4] = { 0x32, 0x35, 0x36, 0x37 };   // rodata 0x1169af0
            tex[0] = rt->m_colors[121].m_view;
            shape = kShapes[*(const int32_t*)(g_1526120 + 0x64) % 4];
            have = true;
        }
        if (dbg[0x1b])
        {
            tex[0] = rt->m_colors[157].m_view;
            shape = 0;
            have = true;
        }
        if (dbg[0x11])
        {
            tex[0] = rt->m_colors[4].m_view;
            shape = 0;
            have = true;
        }
        if (dbg[0x14])
        {
            tex[0] = rt->m_depths[1].m_views[0];
            void* pAlloc = *(void**)(g_1a75f30 + 0x558);
            float* pCb = (float*)sub_0b436b0(&pAlloc, 0x10, NULL);
            pCb[0] = pCam->m_248;
            pCb[1] = pCam->m_24c;
            sub_0b437d0(&pAlloc, c, pCb, 0x10);
            void* cb[1] = { pAlloc };
            SetPsConstantBuffers(c, 2, 1, cb);
            have = true;
            shape = 0x63;
        }
        if (dbg[0x18])
        {
            tex[0] = rt->m_depths[1].m_views[1];
            void* cb[1] = { Rm_ScreenSizeConstants(c, width, height) };
            SetVsConstantBuffers(c, 2, 1, cb);
            have = true;
            shape = 0x34;
        }
        if (dbg[0x16])
        {
            tex[0] = rt->m_depths[2].m_views[1];
            void* cb[1] = { Rm_ScreenSizeConstants(c, width, height) };
            SetVsConstantBuffers(c, 2, 1, cb);
            have = true;
            shape = 0x34;
        }
        if (dbg[0x42])
        {
            tex[0] = rt->m_colors[121].m_view;
            shape = 0;
            have = true;
        }
        if (dbg[0x43])
        {
            tex[0] = rt->m_colors[161].m_view;
            shape = 0x37;
            have = true;
        }
        if (dbg[0x20])
        {
            tex[0] = rt->m_colors[105].m_view;
            sx = 0.4f;
            sy = 1.0f;
            ox = 0.48f;
            oy = 0.0f;
            shape = 0;
            have = true;
        }
        if (dbg[0x21])
        {
            ox = 0.5f;
            tex[0] = rt->m_colors[121].m_view;
            oy = 0.0f;
            shape = 0;
            have = true;
            sy = 0.5f;
            sx = 0.5f;
        }
        if (dbg[0x22])
        {
            ox = 0.5f;
            tex[0] = rt->m_colors[121].m_view;
            oy = 0.0f;
            shape = 0;
            have = true;
            sy = 0.5f;
            sx = 0.5f;
        }
        if (dbg[0x23])
        {
            ox = 0.5f;
            oy = 0.0f;
            shape = 0;
            sy = 0.5f;
            sx = 0.5f;
            tex[0] = rt->m_colors[*(const uint32_t*)(dbg + 0x24) + 0x4f].m_view;
            have = true;
        }
        if (dbg[0x28])
        {
            sx = 0.25f;
            sy = -0.5f;
            ox = 0.7f;
            oy = 0.75f;
            shape = 0;
            tex[0] = rt->m_colors[*(const uint32_t*)(dbg + 0x2c) + 0x57].m_view;
            have = true;
        }
        if (dbg[0x30])
        {
            tex[0] = sub_0c12370(g_1a93220);
            ox = 0.5f;
            oy = 0.0f;
            have = true;
            shape = 0;
            sy = 0.5f;
            sx = 0.5f;
        }
        if (dbg[0x4d])
        {
            tex[0] = rt->m_colors[147].m_view;
            shape = 0;
            have = true;
        }
        if (dbg[0x4c])
        {
            tex[0] = rt->m_sets[142].m_targets[0]->m_view;
            shape = 0;
            have = true;
        }
        if (dbg[0x47])
        {
            tex[0] = rt->m_colors[155].m_view;
            shape = 0;
            have = true;
        }
        if (dbg[0x51])
        {
            tex[0] = rt->m_colors[181].m_view;
            void* cb[1] = { Rm_ScreenSizeConstants(c, width, height) };
            SetPsConstantBuffers(c, 2, 1, cb);
            shape = 0xf;
            have = true;
        }
        if (have)
        {
            if (dbg[0x1e])
            {
                sx = 1.0f;
                sy = 1.0f;
                ox = 0.0f;
                oy = 0.0f;
            }
            sub_0a869f0(c);   // inlined in the original
            SetPsTextures(c, 0, 1, tex);
            sub_0b4b920(c, g_179fb98.m_1a0[0], 0);
            sub_0b4b980(c, g_179fb98.m_108[0]);
            sub_0b4b840(c, g_179fb98.m_130[7], NULL, NULL, 0xff);
            sub_0b90ea0(g_1a79368, c, shape, 0, 0, sx, sy, ox, oy);
        }
    }
    sub_0b6ea40(&g_1a75768);
    {
        Unk_WindowContext win(0, NULL);
        sub_08d01b0(g_16970f0, &win);
        sub_0bac140(&win);
    }
    if (g_1a7b960.m_13)
        sub_0a881f0(pCtx, sub_0abb180(pView));
    {
        Unk_WindowContext win(1, NULL);
    }
    if ((*(const uint8_t* const*)(*(const uint8_t* const*)((uint8_t*)pMgr + 0x10) + 0xe8))[0x7d0])
    {
        Rm_BindSetSurfaces(pCtx, 0x54);
        Unk_AllocContext ac3 = { 0x45 };
        uint8_t* pData = (uint8_t*)sub_0c81270(0x64, &ac3, 0x40);
        uint32_t h = rt->m_colors[27].m_height;
        uint32_t w = rt->m_colors[27].m_width;
        uint64_t t0 = (uint64_t)rt->m_colors[27].m_view;
        *(Unk_TSharp32*)(pData + 0x00) = sub_0b43be0(&t0);
        uint64_t t1 = (uint64_t)rt->m_colors[181].m_view;
        *(Unk_TSharp32*)(pData + 0x20) = sub_0b43be0(&t1);
        uint64_t t2 = (uint64_t)rt->m_colors[28].m_view;
        *(Unk_TSharp32*)(pData + 0x40) = sub_0b43be0(&t2);
        sub_0e08d30(pData + 0x40, 0x6e);
        *(uint32_t*)(pData + 0x60) = **(const uint32_t* const*)((uint8_t*)pMgr + 0x10) & 1;
        sub_0b327b0(pCtx, *(void**)(g_1a75f30 + 0x4c8));
        uint8_t* pUser = pData;
        sub_0b31ad0(pCtx, &pUser, 8);
        void* pLabel = NULL;
        sub_0b30340(pCtx, w ? (w + 7) >> 3 : 1, h ? (h + 7) >> 3 : 1, 1, &pLabel);
        sub_0b30710(pCtx, pLabel);
        sub_0b305b0(pCtx, 0x2000000);
    }
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, 0);
    sub_0b3ac80(pCtx);
    sub_0b62e50();
}

// @func 0x00a96d30
// Binds back buffer 1 for the window context's device context.  No direct references.
void sub_0a96d30(Unk_177f750* pMgr, Unk_WindowContext* pWin)
{
    sub_0abdcb0(Rm_Targets(), pWin->m_08, 1, false);
}

// @func 0x00a96d50
// As sub_0a96d30, then the debug draw sub_0b84d00 (an empty function) at (40, 280)-(370, 640)
// when the byte g_15260e8 +9 is set.  No direct references.
void sub_0a96d50(Unk_177f750* pMgr, Unk_WindowContext* pWin)
{
    sub_0abdcb0(Rm_Targets(), pWin->m_08, 1, false);
    if (g_15260e8[9])
        sub_0b84d00(g_178b820, pWin, 40.0f, 280.0f, 370.0f, 640.0f);
}

// ---- render-44: the main draw (0xa96dc0) ----

// Callbacks passed by RenderFrameJob [V call sites 0xa97052-0xabb54b, 0xa971b9, 0xa97386].
// pfnAddLights (AddGameRuntimeLights): light list, the game byte +0x2e7d, view.
typedef void (*Rm_AddLightsFn)(Unk_RuntimeLightList* pList, uint8_t flag, Unk_RenderViewCtx* pView);
// pfnHook (sub_000e540): called with 1 before and 0 after the particle submit; rdi read as a byte.
typedef void (*Rm_FrameHookFn)(bool begin, uint64_t* pData);

// Node of the list at frame parameters +0x1a8 [V 0xa97000..0xa9700a].  File-local.
struct Rm_LightSrcNode   // file-local
{
    uint8_t*         m_pObj;    // +0x00 object handed to sub_0a63240; +0x0c U32 screen mask
    Rm_LightSrcNode* m_pNext;   // +0x08
};

// Functions of this file called by sub_0a96dc0 (defined further up / not reconstructed).
void sub_0a8ecb0(Unk_177f750* pMgr, void* a, void* b, Rm_FrameHookFn pfnHook);   // 23 KB, see header
void sub_0a95470(Unk_177f750* pMgr);

// View context i of the manager: 0x38-byte blocks from +0x18 (m_18, m_50) [V 0xa96ef4].
static inline Unk_RenderViewCtx* Rm_MgrView(Unk_177f750* pMgr, uint32_t i)
{
    return (Unk_RenderViewCtx*)((uint8_t*)pMgr + 0x18 + (uint64_t)i * 0x38);
}

// Opens the 'MainDraw' device context (context 0x32, size 0) [V 0xa96dff, 0xa973b3].
static inline Unk_GfxContext* Rm_MainDrawContext()
{
    Unk_AllocContext ctx = { 0x32 };
    return sub_0b4ab00(0, (void*)"MainDraw", 0xffffffff, (void*)GetCurrentFrameNumber(), &ctx);
}

// ---- render-43: the per-frame render-job orchestration (0xa8ecb0) ----

// The two post-draw callbacks RenderFrameJob hands to sub_0a96dc0 as 'a' and 'b' (sub_0010590,
// sub_00105e0): a(context, window context of type 1) and b(context) [V calls 0xa9429b, 0xa942aa].
typedef void (*Rm_PostWinDrawFn)(Unk_GfxContext* pCtx, Unk_WindowContext* pWin);
typedef void (*Rm_PostDrawFn)(Unk_GfxContext* pCtx);

// Frame block of the manager (+0x10) [V 0xa8f01d].
static inline uint8_t* Rm_Frame(Unk_177f750* pMgr)
{
    return *(uint8_t**)((uint8_t*)pMgr + 0x10);
}

// Inline constructor of an Unk_SceneView on the stack: clears +0x00 (one byte), +0x08..+0x17
// and +0x20 [V 0xa8ed56..0xa8ed88].
static inline void Rm_SceneViewInit(Unk_SceneView* pView)
{
    uint8_t* pv = (uint8_t*)pView;
    pv[0] = 0;
    memset(pv + 0x08, 0, 0x10);
    pView->m_20 = NULL;
}

// Sun constants handed to sub_0b9b630 (rdx) and sub_0b17810 (+0x00, +0x10); +0x20 is the
// first object of the second particle draw.  0x730 bytes: +0x20..+0x72f cleared first
// [V memset 0xa8f857].  File-local view; roles [I].
struct Rm_SunConsts   // file-local
{
    Unk_Vec4f m_00;           // +0x00 direction, w = 1 / |xyz|; (0, -1, 0, 0) when degenerate
    Unk_Vec4f m_10;           // +0x10 colour * intensity (gamma 2.2 with g_1524a70 +0xd8), w 1
    Unk_Vec4f m_20;           // +0x20 m_10 with w = view data float +0x40
    Unk_Vec4f m_30;           // +0x30 m_00 with w = max(view data float +0x44, 1)
    Unk_Vec4f m_40;           // +0x40 (1, 1, 1, 1)
    uint8_t   pad_50[0x6e0];
};

// The pass constants the passes read through job +0x70: sub_0b95520, cleared, then the fields
// below.  Same sequence as the one in sub_0a95470 (render-44) [V 0xa8f271..0xa8f6xx].
// Original behaviour kept: without rain the rain camera's +0xc0 matrix is read uninitialised.
static inline void Rm_FillPassConsts(Rm_PassConsts* pConsts, const uint8_t* s, const Unk_RenderCamera* pRainCam)
{
    sub_0b95520(pConsts);
    memset(pConsts, 0, 0x290);
    uint8_t* c = (uint8_t*)pConsts;
    *(uint32_t*)(c + 0x80) = *(const uint32_t*)(g_1526120 + 0x54);
    const uint8_t* pAmb = (const uint8_t*)g_1961cd8;
    uint32_t mode = 1;
    if (!*Rm_Opt(0x69c))
        mode = pAmb[0x1e6] ? 2 : 0;
    *(uint32_t*)(c + 0x84) = mode;
    float* v = (float*)(c + 0xf0);
    v[0] = *(const float*)(pAmb + 0x1dc);
    v[1] = *(const float*)(pAmb + 0x1e0);
    v[2] = 0.0f;
    v[3] = 0.0f;
    float s358 = *(const float*)Rm_Opt(0x358);
    v = (float*)(c + 0xb0);
    v[0] = *(const float*)Rm_Opt(0x354);
    v[1] = *(const float*)Rm_Opt(0x350);
    v[2] = s358;
    v[3] = 1.0f - s358;
    *(Unk_Vec4f*)(c + 0xd0) = *(const Unk_Vec4f*)(g_1a79ad0 + 0xd0);
    *(uint32_t*)(c + 0x170) = 4;
    v = (float*)(c + 0xa0);
    v[0] = 1.0f;
    v[1] = *(const float*)(s + 0x10a0);
    v[2] = 1.0f;
    v[3] = 1.0f;
    static const Unk_Vec4f kRows[4] = {
        { { 2.0f, 0.0f, 0.0f, -1.0f } }, { { 0.0f, -2.0f, 0.0f, 1.0f } },
        { { 0.0f, 0.0f, 1.0f, 0.0f } },  { { 0.0f, 0.0f, 0.0f, 1.0f } } };
    for (int r = 0; r < 4; r++)
        *(Unk_Vec4f*)(c + 0x180 + r * 0x10) = kRows[r];
    v = (float*)(c + 0x1c0);
    v[0] = *(const float*)(s + 0x710);
    v[1] = *(const float*)(s + 0x714);
    v[2] = *(const float*)(s + 0x718);
    v[3] = 0.0f;
    const float* m = (const float*)&pRainCam->m_0c0;
    float* c0 = (float*)(c + 0x20);
    float* c1 = (float*)(c + 0x30);
    float* c2 = (float*)(c + 0x40);
    for (int r = 0; r < 4; r++)
    {
        float bias = r == 3 ? 0.5f : 0.0f;
        c0[r] = m[r * 4 + 0] * 0.5f + bias;
        c1[r] = m[r * 4 + 1] * -0.5f + bias;
        c2[r] = m[r * 4 + 2];
    }
}

// Distance from the camera position to a light's sphere: |pos.xyz - cam.xyz| - pos.w, the length
// 0 when its square is below FLT_MIN (rsqrtps and one Newton step in the original) [V 0xa8ff1c].
static inline float Rm_LightDistance(const Unk_Vec4f* pPos, const Unk_RenderCamera* pCam)
{
    float dx = pPos->m[0] - pCam->m_230.m[0];
    float dy = pPos->m[1] - pCam->m_230.m[1];
    float dz = pPos->m[2] - pCam->m_230.m[2];
    float len2 = dx * dx + dy * dy + dz * dz;
    float len = 1.17549435e-38f <= len2 ? len2 * (1.0f / sqrtf(len2)) : 0.0f;
    return len - pPos->m[3];
}

// Hands a job straight to the job system with its own counter (job +0xe0, +0xe8 = 1), the way
// RenderRainJob, AppendAsyncComputeJobs and MotionBlurJob are queued [V 0xa93628..0xa936a9].
static inline void Rm_QueueJob(void (*pFunc)(Rm_RenderJobParams*), Rm_RenderJobParams* p, Unk_JobHandle* pCounter)
{
    p->m_e0 = pCounter;
    p->m_e8 = 1;
    Unk_JobDesc desc;
    desc.field_00 = (void (*)(uint64_t))pFunc;
    desc.field_08 = (uint64_t)p;
    desc.field_10[0] = (uint64_t)pCounter;
    desc.field_10[1] = 0;
    desc.field_10[2] = 0;
    desc.field_10[3] = 0;
    desc.field_10[4] = 0;
    desc.field_38 = 0;
    sub_0c6ad30(&desc, 1, NULL, "", 0, "", 5, 0x3f);
}

// A device context of the frame (allocation context 0x32) [V 0xa93287..].
static inline Unk_GfxContext* Rm_FrameContext(const char* name)
{
    Unk_AllocContext ac = { 0x32 };
    return sub_0b4ab00(0, (void*)name, 0xffffffff, (void*)GetCurrentFrameNumber(), &ac);
}

// @func 0x00a8ecb0
// The per-frame render-job orchestration (caller sub_0a96dc0 when options +0x6df are set and
// frame +0x8e0 is clear).  Set-up: the planar reflection camera and view (manager +0x90), the
// interactive bump position, the light environment (sub_0b23b50), the per-frame scene update
// (sub_0ab2170), the rain camera, the listen-mode lists, the view-projection product into
// g_1a75f30 +0x800, sky fog, the 0x290-byte texture block (sub_0a94970), the pass constants, a
// second scene view, the sun constants and the sun shadow set-up (sub_0b9b630), and the
// 'PrePassesContext' particle draws.  Then pfnHook(1), the particle submit, and the render
// jobs: shadow slots for the omni (6 faces) and spot lights (debug prints with options +0x156),
// depth, sun shadow cascades, the reflective shadow map, local shadows (sub_0a95080 twice, split
// by 'limit'), g-buffer, MSAA resolve, particles, SSAO, light culling, rain occluders, IBL,
// deferred lights, surface reflection, the sub-surface scattering pair (game +0x2e94), the mesh
// ray caster, DOF mask and the standard pass.  With jobs (options +0x31) it waits for every
// job and submits their contexts.  Last the post contexts ('PostPasses', 'RainRender',
// 'PostPasses2', 'MotionBlurRender', 'PostPasses3') with the rain, async-compute and motion-blur
// jobs, the post passes, the callbacks a and b, the light-probe debug print (options +0x3f4),
// the submits and pfnHook(0).
// Original behaviour kept: the shadow-light loop dereferences a NULL light when the table is
// NULL; the rain camera is used uninitialised without rain.
void sub_0a8ecb0(Unk_177f750* pMgr, void* a, void* b, Rm_FrameHookFn pfnHook)
{
    Unk_RenderViewCtx* pView = Rm_MgrView(pMgr, 0);
    const uint8_t* pViewData = (const uint8_t*)pView->m_10;   // manager +0x28
    const Unk_RenderCamera* pCam = sub_0abb180(pView);
    Unk_SceneView* pSceneView = (Unk_SceneView*)sub_0abb190(pView);

    // Planar reflection (manager +0x90: byte +0x00 enabled, +0x10 plane, +0x120 kind, +0xd0).
    Unk_RenderCamera reflCam;
    Unk_SceneView reflView;
    Rm_SceneViewInit(&reflView);
    const uint8_t* pRefl = (const uint8_t*)pMgr->m_90;
    if (pRefl[0])
    {
        const Unk_Vec4f* pPlane = (const Unk_Vec4f*)(pRefl + 0x10);
        *(Unk_Vec4f*)(g_179fe00 + 0x1470) = *pPlane;
        sub_0aab570(&reflCam, &pCam->m_230, &pCam->m_220, &pCam->m_200, &pCam->m_210, pPlane,
                    *(const float*)(pViewData + 0x1084), pCam->m_244,
                    (*(const uint32_t*)(pRefl + 0x120) | 4) == 0xc, (const Unk_Vec4f*)(pRefl + 0xd0));
        sub_0ab10b0((Unk_ab10b0*)&reflView);
        sub_0ab1140(&reflView, 4, &reflCam, pSceneView, pView, 0.0f, NULL, NULL, NULL, NULL, 0);
        SetReflectionInfo(&reflView, pView, pPlane, &reflCam);
        pSceneView->CopyReflectionInfo(&reflView);
    }
    Unk_Vec4f bumpPos;
    sub_0c12330(&bumpPos, g_1a93220);
    pSceneView->SetInteractiveBumpPos(&bumpPos);

    Unk_FgInstanceList* pFgList = Rm_MgrList(pMgr, 0x40a0);
    sub_0b23b50((Unk_LightEnvMgr*)sub_0abb410((Unk_EnvSource*)pView), pFgList,
                (const Unk_LightTreeSlot*)(g_179fe00 + 0x650), (const Unk_LightEnv*)pViewData, pCam, 0, 3, 0,
                true);
    Unk_Vec4f camPos = pCam->m_230;
    sub_0ab2170(g_179faf8, (Unk_FgSceneView*)Rm_MgrList(pMgr, 0x98), (Unk_BackgroundMgr*)g_179fe00, &camPos,
                (Unk_SceneRenderFrame*)Rm_Frame(pMgr), (void*)pViewData);

    // Rain shadow camera.
    Unk_RenderCamera rainCam;
    if (sub_0a87b20(pViewData))   // inlined in the original
        sub_0c0f680(g_1a94480, &rainCam, (void*)pCam, (void*)pViewData);

    // UNRESOLVED: the caller loads edi = frame +0x00; the empty callee (cloth.cpp) never reads it.
    sub_09395e0();
    ((Unk_ListenMode*)g_178c858)->sub_0a9d9d0(pFgList, pView, 0);
    sub_0ae0d60(g_180cbc0, pFgList, pView);
    *(uint32_t*)(g_179fe00 + 0x1488) = *(const uint32_t*)(Rm_Frame(pMgr) + 0x18);

    // View-projection product of the camera into g_1a75f30 +0x800, its view matrix into +0x840.
    {
        __m128 proj[4];
        for (int r = 0; r < 4; r++)
            proj[r] = _mm_loadu_ps((const float*)&pCam->m_080.row[r]);
        for (int r = 0; r < 4; r++)
        {
            __m128 v = _mm_loadu_ps((const float*)&pCam->m_040.row[r]);
            _mm_storeu_ps((float*)(g_1a75f30 + 0x800 + r * 0x10), Rm_RowMul(v, proj));
        }
        for (int r = 0; r < 4; r++)
            _mm_storeu_ps((float*)(g_1a75f30 + 0x840 + r * 0x10),
                          _mm_loadu_ps((const float*)&pCam->m_040.row[r]));
    }

    void* pFogColor = GetSkyFogColor();
    sub_0b93f40(sub_0abb3b0(pView), pView, pCam, pFogColor);
    void* pSky = sub_0abb3b0(pView);
    Unk_AllocContext acBlock = { 0x34 };
    void** pBlock = (void**)sub_0c81270(0x290, &acBlock, 0x10);
    memset(pBlock, 0, 0x290);
    sub_0a94970(pBlock, pView, pFogColor, Rm_Frame(pMgr));

    Rm_PassConsts consts;
    Rm_FillPassConsts(&consts, pViewData, &rainCam);

    // Second scene view (sub_0abb400) on a copy of the camera; viewport of colour target 7.
    Unk_RenderCamera camCopy = *pCam;
    Unk_SceneView* pSv2 = (Unk_SceneView*)sub_0abb400(pView);
    sub_0ab10b0((Unk_ab10b0*)pSv2);
    sub_0ab1140(pSv2, 3, &camCopy, NULL, pView, 0.0f, NULL, NULL, NULL, NULL, 0);
    {
        const Unk_RtColorTarget* t = &Rm_Targets()->m_colors[7];
        float size[2];
        size[0] = t->m_width ? (float)t->m_width : 1.0f;
        size[1] = t->m_height ? (float)t->m_height : 1.0f;
        sub_0b95b50(pSv2->m_pViewportConsts, size);
    }

    // Sun constants from the view data: colour floats +0x00..+0x08 times +0x0c, direction
    // +0x20..+0x28, +0x40 and +0x44.
    Rm_SunConsts sun;
    memset(&sun.m_20, 0, 0x710);
    {
        const float* vd = (const float*)pViewData;
        float s = vd[3];
        Unk_Vec4f color;
        if (*((const uint8_t*)&g_1524a70 + 0xd8))
        {
            color.m[0] = powf(vd[0] * s, 2.2f);
            color.m[1] = powf(vd[1] * s, 2.2f);
            color.m[2] = powf(vd[2] * s, 2.2f);
        }
        else
        {
            color.m[0] = vd[0] * s;
            color.m[1] = vd[1] * s;
            color.m[2] = vd[2] * s;
        }
        color.m[3] = 1.0f;
        sun.m_10 = color;
        // (x, y, z, 1) scaled by 1 / |xyz| (rsqrtps and one Newton step); (0, -1, 0, 0) unless
        // |xyz|^2 > 1e-30.
        float x = vd[8], y = vd[9], z = vd[10];
        float len2 = x * x + y * y + z * z;
        Unk_Vec4f dir;
        if (1e-30f < len2)
        {
            float r = 1.0f / sqrtf(len2);
            dir.m[0] = x * r;
            dir.m[1] = y * r;
            dir.m[2] = z * r;
            dir.m[3] = 1.0f * r;
        }
        else
        {
            dir.m[0] = 0.0f;
            dir.m[1] = -1.0f;
            dir.m[2] = 0.0f;
            dir.m[3] = 0.0f;
        }
        sun.m_00 = dir;
        sun.m_20 = color;
        sun.m_20.m[3] = vd[0x10];
        sun.m_30 = dir;
        sun.m_30.m[3] = vd[0x11] > 1.0f ? vd[0x11] : 1.0f;
        Unk_Vec4f one = { { 1.0f, 1.0f, 1.0f, 1.0f } };
        sun.m_40 = one;
    }
    {
        // UNRESOLVED: size of the output; the original uses the stack later taken by the job
        // pool (rsp+0x600), so it is consumed by sub_0abb3e0 before the pool is set up.
        uint8_t sunOut[0x9c20];
        sub_0b9b630(&g_1a7b050, sunOut, &sun.m_00, pView, sub_09b1f00());
        sub_0abb3e0(pView, sunOut);
    }

    // Reflective-shadow-map constants (job +0x78): zero until the RSM job is kicked.
    Unk_Vec4f rsmConsts[4];
    memset(rsmConsts, 0, sizeof(rsmConsts));

    // 'PrePassesContext': the light-rendering set-up and two particle draws.
    {
        Unk_GfxContext* pCtx = Rm_FrameContext("PrePassesContext");
        sub_0b2b930(pCtx, 0);
        sub_0b12620(&g_1959d48, pCtx);
        sub_0b65c60((Unk_CBufferPoolList*)&g_1a75690);
        Rm_ParticleDrawArgs args = {};
        args.m_00 = pSceneView->m_pViewportConsts;
        args.m_08[0] = sub_0abb3d0(pView);
        args.m_08[1] = pSky;
        args.m_08[2] = &consts;
        args.m_08[3] = rsmConsts;
        args.m_28 = 0;
        sub_0b63030((uint8_t*)&g_1a74310, pCtx, &args, NULL, true);
        Rm_ParticleDrawArgs args2 = {};
        args2.m_00 = &sun.m_20;
        args2.m_28 = 0;
        sub_0b63030((uint8_t*)&g_1a75650, pCtx, NULL, &args2, true);
        sub_0b2ba90(pCtx, 0);
        sub_0b2bba0(pCtx, 0);
        sub_0b3ac80(pCtx);
    }
    uint64_t hookData = 0;
    pfnHook(true, &hookData);
    sub_08cd3f0(g_16970f0, pView->m_00);

    // The particle renderer of the frame parameters: without jobs, wait and submit it now.
    Unk_ParticleRenderer* pRenderer = *(Unk_ParticleRenderer**)(sub_09b1f00() + 0x130);
    bool rendererCtx = ((const uint8_t*)pRenderer)[9] != 0;
    Unk_GfxContext* pRendererCtx = (Unk_GfxContext*)sub_0b82400(pRenderer);
    void* particleCounter = sub_0b823e0(pRenderer);
    if (!*Rm_Opt(0x31))
    {
        sub_0c6b160(particleCounter, 0, 0);
        if (rendererCtx)
            sub_0b3ac80(pRendererCtx);
    }

    // Template of every job's parameters.
    Rm_RenderJobParams init;
    init.m_pCtx = NULL;
    init.m_pCtx2 = NULL;
    init.m_10 = pSceneView;
    init.m_18 = pFgList;
    init.m_20 = g_179fe00;
    memset(init.pad_28, 0, 4);   // dword +0x28 [V 0xa8fcc9]; +0x2c is not written
    init.m_pView = pView;
    init.m_38 = (void*)pCam;
    init.m_40 = &g_1a74310;      // through the .data.rel.ro slot 0x1513030 [V 0xa8fca9]
    init.m_48 = NULL;
    init.m_50 = &g_1a75650;
    init.m_58 = pBlock;
    init.m_60 = sub_0abb3d0(pView);
    init.m_68 = pSky;
    init.m_70 = &consts;
    init.m_78 = rsmConsts;
    init.m_80 = pViewData;
    init.m_88 = Rm_Frame(pMgr);
    init.m_90 = 0;
    init.m_98 = NULL;
    init.m_a0 = *(const uint8_t*)pMgr->m_90;
    init.m_a8 = &reflView;
    init.m_b0 = &reflCam;
    init.m_b8 = &rainCam;
    // UNRESOLVED: +0xc0 is not written here (KickOffRenderJob sets it in every copy).
    init.m_c4 = 0;
    init.m_c8 = 0;
    init.m_d0 = 0;
    init.m_d8 = NULL;
    init.m_e0 = NULL;
    init.m_e8 = 0;

    Rm_RenderJobPool pool;
    memset(pool.m_slots, 0, 0x504);   // the slots and m_numRenderJobParamsUsed
    pool.m_canAllocate = true;

    // Shadow slots: omni lights up to render-target manager +0x7a54, spot lights up to +0x7a50;
    // a light past its limit loses its type bits (flags & 0xff8f).  Slot 0 for other lights.
    Rm_ShadowLightList* lights = (Rm_ShadowLightList*)sub_0abb420(pView);
    uint32_t numSpot = 0;
    uint32_t numOmni = 0;
    if (lights->m_count)
    {
        uint32_t last = lights->m_count - 1;
        Unk_RenderTargetMgr* rt = Rm_Targets();
        for (uint64_t i = 0;; i++)
        {
            Rm_ShadowLight* l = NULL;
            if (i < lights->m_count && lights->m_lights)
                l = lights->m_lights[i];
            uint16_t flags = l->m_flags;
            uint32_t type = (flags >> 4) & 7;
            const Unk_Vec4f* pPos = (const Unk_Vec4f*)l;
            if (type == 2)
            {
                if (numOmni >= rt->m_7a54)
                {
                    l->m_62 = 0;
                    l->m_flags = flags & 0xff8f;
                }
                else
                {
                    l->m_62 = (uint8_t)numOmni++;
                    if (*Rm_Opt(0x156))
                    {
                        float dist = Rm_LightDistance(pPos, pCam);
                        MsgSetThreadChannel(2);
                        sub_0c84640("omni light[%d] with shadow (pos[%6.2f %6.2f %6.2f], radius[%6.2f], dist[%6.2f])\n",
                                    l->m_62, (double)pPos->m[0], (double)pPos->m[1], (double)pPos->m[2],
                                    (double)pPos->m[3], (double)dist);
                    }
                }
            }
            else if (type == 1)
            {
                if (numSpot >= rt->m_7a50)
                {
                    l->m_62 = 0;
                    l->m_flags = flags & 0xff8f;
                }
                else
                {
                    l->m_62 = (uint8_t)numSpot++;
                    if (*Rm_Opt(0x156))
                    {
                        const Unk_Vec4f* pCol = (const Unk_Vec4f*)((const uint8_t*)l + 0x10);
                        uint32_t test = *(const uint32_t*)((const uint8_t*)l + 0x6c);
                        float dist = Rm_LightDistance(pPos, pCam);
                        MsgSetThreadChannel(2);
                        uint32_t v = *(const uint32_t*)((const uint8_t*)l + 0x6c);   // read again [V 0xa90018]
                        if (test & 0x40)
                            sub_0c84640("spot+shadow[%d] (p[%6.2f %6.2f %6.2f], col[%6.2f %6.2f %6.2f], r[%6.2f], d[%6.2f], cscene[%1d, %d])\n",
                                        l->m_62, (double)pPos->m[0], (double)pPos->m[1], (double)pPos->m[2],
                                        (double)pCol->m[0], (double)pCol->m[1], (double)pCol->m[2],
                                        (double)pPos->m[3], (double)dist, (v >> 6) & 1, (v >> 10) & 0xf);
                        else
                            sub_0c84640("spot+shadow[%d] (p[%6.2f %6.2f %6.2f], col[%6.2f %6.2f %6.2f], r[%6.2f], d[%6.2f], vol : %1d)\n",
                                        l->m_62, (double)pPos->m[0], (double)pPos->m[1], (double)pPos->m[2],
                                        (double)pCol->m[0], (double)pCol->m[1], (double)pCol->m[2],
                                        (double)pPos->m[3], (double)dist, (v >> 7) & 1);
                    }
                }
            }
            else
            {
                l->m_62 = 0;
            }
            if ((uint32_t)i == last)
                break;
        }
    }

    Rm_RenderJobParams* p;
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderDepthOnlyPass, p, 0, "DepthOnly", "DepthOnlyUpdate", NULL, particleCounter);
    p = pool.AllocParams(&init);
    KickOffRenderJob(FinalizeDepthOnlyPass, p, 0, "FinalizeDepthOnly", "FinalizeDepthOnlyUpdate", NULL, NULL);

    // Sun: on unless g_1526120 +0x9c or +0x98 says otherwise or its colour is black; shadow
    // cascade 0 now when the shadow object g_1a7b050 has cascades (+0xb0).
    bool sunOn = false;
    bool sunShadow = false;
    if (!g_1526120[0x9c] && *(const uint32_t*)(g_1526120 + 0x98) == 0)
    {
        float c2 = sun.m_10.m[0] * sun.m_10.m[0] + sun.m_10.m[1] * sun.m_10.m[1] + sun.m_10.m[2] * sun.m_10.m[2];
        if (c2 > 0.0f)
        {
            sunOn = true;
            sunShadow = *(const uint32_t*)(&g_1a7b050 + 0xb0) != 0;
            if (sunShadow)
            {
                p = pool.AllocParams(&init);
                p->m_90 = 0;
                p->m_18 = Rm_MgrList(pMgr, 0x80a8);
                KickOffRenderJob(RenderSunlightShadow, p, 3, "RenderSunlightShadow", "RenderSunlightShadowUpdate",
                                 NULL, NULL);
            }
        }
    }

    // Reflective shadow map of the light the light list names at +0x780.
    if (pViewData[0x1c0] && sub_0a65ea0(sub_0abb420(pView)))
    {
        uint32_t index = *(const uint32_t*)((const uint8_t*)lights + 0x780);
        const uint8_t* pLight = NULL;
        if (index <= 0x1f9f && lights->m_lights)
            pLight = (const uint8_t*)lights->m_lights[index];
        p = pool.AllocParams(&init);
        p->m_98 = pLight;
        p->m_18 = Rm_MgrList(pMgr, 0x80a8);
        float f720 = *(const float*)(*(const uint8_t* const*)(sub_09b1f00() + 0xe8) + 0x720);
        float f710 = *(const float*)(*(const uint8_t* const*)(sub_09b1f00() + 0xe8) + 0x710);
        float f714 = *(const float*)(*(const uint8_t* const*)(sub_09b1f00() + 0xe8) + 0x714);
        rsmConsts[0] = *(const Unk_Vec4f*)(pLight + 0x100);
        rsmConsts[1] = *(const Unk_Vec4f*)(pLight + 0x10);
        rsmConsts[2].m[0] = f720 * f710 * f714 / (f710 - f714);
        rsmConsts[2].m[1] = f720 * f714 / (f714 - f710);
        rsmConsts[2].m[2] = f720;
        rsmConsts[2].m[3] = 0.0f;
        KickOffRenderJob(RenderReflectiveShadowMap, p, 0x4b, "RenderReflectiveShadowMap",
                         "RenderReflectiveShadowMapUpdate", NULL, NULL);
        p = pool.AllocParams(&init);
        p->m_98 = pLight;
        KickOffRenderJob(FinalizeReflectiveShadowMap, p, 0x4b, "FinalizeReflectiveShadowMap",
                         "FinalizeReflectiveShadowMapUpdate", NULL, NULL);
    }

    // Local shadows: six per omni light, one per spot light.  With the sun shadow off, the first
    // 'limit' of them (1, or 2 when more than 3) are kicked before the g-buffer.
    Unk_JobHandle* pShadowCounter = NULL;
    uint32_t numShadows = numOmni * 6 + numSpot;
    p = pool.AllocParams(&init);
    uint32_t limit = 0;
    KickOffRenderJob(RenderLocalShadowPrePass, p, 0, "RenderLocalShadowPrePass", "RenderLocalShadowPrePassJobUpdate",
                     NULL, NULL);
    Unk_JobHandle* pShadowWait = NULL;
    if (numShadows && *Rm_Opt(0x31))
    {
        pShadowCounter = sub_0c6a5e0("", 0, "", numShadows);
        pShadowWait = pShadowCounter;
    }
    if (numShadows && !sunShadow)
    {
        limit = (numShadows > 3) + 1;
        sub_0a95080(&pool, &init, Rm_MgrList(pMgr, 0x80a8), lights, (void* const*)&pShadowCounter, true, limit);
    }

    p = pool.AllocParams(&init);
    KickOffRenderJob(PreGBufferPass, p, 0, "PreGBuffer", "PreGBufferUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderGBufferPass, p, 0, "RenderGBuffer", "RenderGBufferUpdate", NULL, particleCounter);
    p = pool.AllocParams(&init);
    KickOffRenderJob(FinalizeGBufferPass, p, 0, "FinalizeGBuffer", "FinalizeGBufferUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(ResolveMsaaDepthBuffer, p, 0, "ResolveMsaaDepthBuffer", "ResolveMsaaDepthBufferUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(FinalizeResolveMsaaDepthBuffer, p, 0, "FinalizeResolveMsaaDepthBuffer",
                     "FinalizeResolveMsaaDepthBufferUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderGBufferParticles, p, 0, "ParticleGBuffer", "ParticleGBufferUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderSsao, p, 0, "RenderSsao", "RenderSsaoUpdate", NULL, NULL);

    // Sun shadow cascades 1.. (the count re-read every time), then their resolve.
    if (sunOn)
    {
        for (uint32_t c = 1;; c++)
        {
            uint32_t n = *(const uint32_t*)(&g_1a7b050 + 0xb0);
            p = pool.AllocParams(&init);
            if (c >= n)
            {
                KickOffRenderJob(ResolveSunlightShadow, p, 0, "ResolveSunlightShadow", "ResolveSunlightShadowUpdate",
                                 NULL, NULL);
                break;
            }
            p->m_90 = c;
            p->m_18 = Rm_MgrList(pMgr, 0x80a8);
            KickOffRenderJob(RenderSunlightShadow, p, c + 3, "RenderSunlightShadow", "RenderSunlightShadowUpdate",
                             NULL, NULL);
        }
    }
    if (numShadows)
        sub_0a95080(&pool, &init, Rm_MgrList(pMgr, 0x80a8), lights, (void* const*)&pShadowCounter, false, limit);

    Unk_JobHandle* pLightCounter = NULL;
    if (*Rm_Opt(0x31))
        pLightCounter = sub_0c6a5e0("", 0, "", 1);
    p = pool.AllocParams(&init);
    KickOffRenderJob(DoLightCullingAndLocalShadowResolve, p, 0, "DoScreenSpaceLightCulling",
                     "DoScreenSpaceLightCullingUpdate", pLightCounter, pShadowWait);
    p = pool.AllocParams(&init);
    p->m_18 = Rm_MgrList(pMgr, 0x80a8);
    KickOffRenderJob(RenderRainOccludersShadowMap, p, 0x4a, "RenderRainOccludersShadowMap",
                     "RenderRainOccludersShadowMapUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(FinalizeRainOccludersShadowMap, p, 0x4a, "FinalizeRainOccludersShadowMap",
                     "FinalizeRainOccludersShadowMapUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderSpecularIbl, p, 0, "RenderSpecularIbl", "RenderSpecularIblUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderDeferLights, p, 0, "RenderDeferLights", "RenderDeferLightsUpdate", NULL, pLightCounter);
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderSurfaceReflection, p, 1, "RenderSurfaceReflection", "RenderSurfaceReflectionUpdate",
                     NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(FinalizeSurfaceReflection, p, 1, "FinalizeSurfaceReflection", "FinalizeSurfaceReflectionUpdate",
                     NULL, pShadowWait);

    Unk_RenderTargetMgr* rt = Rm_Targets();
    if (((const uint8_t*)g_1524a70.field_00)[0x2e94])
    {
        p = pool.AllocParams(&init);
        KickOffRenderJob(RenderScreenSpaceSubsurfaceScattering, p, 0, "RenderScreenSpaceSubsurfaceScattering",
                         "RenderScreenSpaceSubsurfaceScatteringUpdate", NULL, NULL);
        p = pool.AllocParams(&init);
        KickOffRenderJob(FinalizeScreenSpaceSubsurfaceScattering, p, 0, "FinalizeScreenSpaceSubsurfaceScattering",
                         "FinalizeScreenSpaceSubsurfaceScatteringUpdate", NULL, NULL);
        pBlock[0x1f8 / 8] = rt->m_colors[108].m_view;
        pBlock[0x1f0 / 8] = rt->m_depths[13].m_views[0];
        p = pool.AllocParams(&init);
        KickOffRenderJob(RenderSubsurfaceScattering, p, 2, "RenderSubsurfaceScattering",
                         "RenderSubsurfaceScatteringUpdate", NULL, NULL);
        p = pool.AllocParams(&init);
        KickOffRenderJob(FinalizeSubsurfaceScattering, p, 2, "FinalizeSubsurfaceScattering",
                         "FinalizeSubsurfaceScatteringUpdate", NULL, NULL);
        pBlock[0x1e8 / 8] = rt->m_colors[105].m_view;
    }
    p = pool.AllocParams(&init);
    KickOffRenderJob(UpdateMeshRayCaster, p, 0, "UpdateMeshRayCaster", "UpdateMeshRayCasterUpdate", NULL, NULL);
    if (sub_0a65ea0(sub_0abb420(pView)) && pShadowWait)
        sub_0c6b160(pShadowWait, 0, 0);
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderDofMaskPass, p, 0, "RenderDofMaskPass", "RenderDofMaskPassUpdate", NULL, NULL);
    p = pool.AllocParams(&init);
    KickOffRenderJob(RenderStandardPass, p, 0, "RenderStandardPass", "RenderStandardPassUpdate", NULL, particleCounter);
    p = pool.AllocParams(&init);
    KickOffRenderJob(FinalizeStandardPass, p, 0, "FinalizeStandardPass", "FinalizeStandardPassUpdate", NULL, NULL);

    // With jobs: wait for the particles and every job, then submit the contexts in kick order
    // (the second contexts first, then each main context with its extra contexts +0xc8 / +0xd0).
    if (*Rm_Opt(0x31))
    {
        sub_0c6b160(particleCounter, 0, 0);
        if (rendererCtx)
            sub_0b3ac80(pRendererCtx);
        for (uint32_t i = 0; i < pool.m_numRenderJobParamsUsed; i++)
        {
            Rm_RenderJobParams* q = &pool.m_params[i];
            sub_0c6b160(q->m_e0, 0, 0);
            if (!q->m_e8)
                sub_0c6a740(q->m_e0);
            sub_0b3ac80(q->m_pCtx2);
        }
        for (uint32_t i = 0; i < pool.m_numRenderJobParamsUsed; i++)
        {
            Rm_RenderJobParams* q = &pool.m_params[i];
            sub_0b3ac80(q->m_pCtx);
            // +0xc8 / +0xd0 hold arrays of m_c4 counters / contexts here [V 0xa93200..0xa93220].
            for (uint32_t k = 0; k < q->m_c4; k++)
            {
                Unk_JobHandle* pJob = ((Unk_JobHandle* const*)(uintptr_t)q->m_c8)[k];
                if (pJob)
                {
                    sub_0c6b090(pJob, 0, 0);
                    sub_0b3ac80(((Unk_GfxContext* const*)(uintptr_t)q->m_d0)[k]);
                }
            }
        }
        if (pShadowWait)
            sub_0c6a740(pShadowWait);
        if (pLightCounter)
            sub_0c6a740(pLightCounter);
    }
    pool.m_canAllocate = false;

    // The post contexts, counters and job parameters of the three directly queued jobs.
    Unk_GfxContext* pPostCtx = Rm_FrameContext("PostPasses");
    Unk_GfxContext* pRainCtx = Rm_FrameContext("RainRender");
    Unk_GfxContext* pPost2Ctx = Rm_FrameContext("PostPasses2");
    Unk_GfxContext* pMotionBlurCtx = Rm_FrameContext("MotionBlurRender");
    Unk_GfxContext* pPost3Ctx = Rm_FrameContext("PostPasses3");
    Unk_JobHandle* pRainCounter = sub_0c6a5e0("", 0, "", 1);
    Unk_JobHandle* pMotionBlurCounter = sub_0c6a5e0("", 0, "", 1);
    Unk_JobHandle* pAsyncCounter = sub_0c6a5e0("", 0, "", 1);
    Rm_RenderJobParams rainParams = init;
    Rm_RenderJobParams asyncParams = init;
    Rm_RenderJobParams motionBlurParams = init;
    Rm_CbList lists[8];
    sub_0b63b20((Unk_CBufferBindList*)lists);
    Rm_CopyPool(&lists[0], &g_1a74310);
    Rm_CopyPool(&lists[6], &g_1a75650);
    sub_0c14450(g_1a94480);

    rainParams.m_48 = g_1a74350;
    rainParams.m_pCtx = pRainCtx;
    rainParams.m_pCtx2 = pRainCtx;
    if (*Rm_Opt(0x31))
    {
        Rm_QueueJob(RenderRainJob, &rainParams, pRainCounter);
    }
    else
    {
        RenderRainJob(&rainParams);
        rainParams.m_pCtx = NULL;
        rainParams.m_pCtx2 = NULL;
    }
    asyncParams.m_48 = g_1a74350;
    asyncParams.m_pCtx = NULL;
    asyncParams.m_pCtx2 = NULL;
    if (*Rm_Opt(0x31))
    {
        Rm_QueueJob(AppendAsyncComputeJobs, &asyncParams, pAsyncCounter);
    }
    else
    {
        AppendAsyncComputeJobs(&asyncParams);
        asyncParams.m_pCtx = NULL;
        asyncParams.m_pCtx2 = NULL;
    }
    motionBlurParams.m_48 = g_1a74350;
    motionBlurParams.m_pCtx = pMotionBlurCtx;
    motionBlurParams.m_pCtx2 = pMotionBlurCtx;
    if (*Rm_Opt(0x31))
    {
        Rm_QueueJob(MotionBlurJob, &motionBlurParams, pMotionBlurCounter);
    }
    else
    {
        MotionBlurJob(&motionBlurParams);
        motionBlurParams.m_pCtx = NULL;
        motionBlurParams.m_pCtx2 = NULL;
    }

    // 'PostPasses'.
    {
        Unk_GfxContext* pCtx = pPostCtx;
        sub_0b2b930(pCtx, 0);
        sub_0b311e0(pCtx, 0);
        sub_0a869f0(pCtx);   // inlined in the original [V: same five-sampler sequence]
        if (*Rm_Opt(0x209) && g_17aaa30)
            sub_0ac7f80(g_17aaa30, pCtx, pView);
        if (sub_0ae52d0(g_15260e8) && *(const uint32_t*)(pViewData + 0x6e4))
        {
            sub_0abd6e0(g_17a1290, pCtx, 6, 0, 0, 0);
            void* tex[1] = { NULL };
            SetPsTextures(pCtx, 0, 1, tex);
            sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
            sub_0b4b980(pCtx, g_179fb98.m_108[0]);
            sub_0b4b840(pCtx, g_179fb98.m_130[5], NULL, NULL, 0xff);
            sub_0b9da00(pCtx, pView);
            sub_0b90ea0(g_1a79368, pCtx, 0x53, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
            tex[0] = NULL;
            SetPsTextures(pCtx, 0, 1, tex);
        }
        if (*Rm_Opt(0x219) && pViewData[0x10ef])
        {
            uint32_t mode = *(const uint32_t*)(g_1526120 + 0x54);
            if (mode == 0x17 || mode == 0)
            {
                UpdateConstBuffer(&g_1959cb0, pCtx, pView);
                sub_0b11e90(&g_1959cb0, pCtx);
            }
        }
        sub_0abd6e0(g_17a1290, pCtx, 6, 0, 0, 0);
        void* tex2[2] = { NULL, NULL };
        if (!*((const uint8_t*)&g_1524a70 + 0xd8))
        {
            sub_0b87220(g_1a75f30, pCtx, pCam);
            Rm_BindSetSurfaces(pCtx, 0);
            tex2[0] = rt->m_colors[4].m_view;
            tex2[1] = rt->m_depths[1].m_views[0];
            SetPsTextures(pCtx, 0, 2, tex2);
            sub_0b4b920(pCtx, g_179fb98.m_1a0[0], 0);
            sub_0b4b980(pCtx, g_179fb98.m_108[0]);
            sub_0b4b840(pCtx, g_179fb98.m_130[7], NULL, NULL, 0xff);
            uint32_t shape = g_179f820.field_60 > 1 ? 0x14 : 0x13;
            sub_0b90ea0(g_1a79368, pCtx, shape, 0, 0, 1.0f, 1.0f, 0.0f, 0.0f);
        }
        // UNRESOLVED: rdi and edx (the unread 'a') are not set for this call [V 0xa93bfb].
        sub_0a87630(NULL, pCtx, 0, 0, (Rm_PassState*)lists, pBlock, 0);
        Rm_BindSetSurfaces(pCtx, 6);
        Rm_BindSetSurfaces(pCtx, 0x94);
        sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, 0);
        if (*Rm_Opt(0x216))
            sub_0b17810(pCtx, pView, &sun.m_00, &sun.m_10, sub_0abb3d0(pView), &g_1a7b050, Rm_Frame(pMgr));
        sub_0aa7290(pCtx, pCtx, pSceneView, &g_1a74310, g_1a74350, &g_1a75650, sub_0abb3d0(pView), pSky, &consts,
                    pBlock, pFgList, g_179fe00, Rm_Frame(pMgr));
        if (*Rm_Opt(0x7cd) && *(const uint32_t*)(g_1526120 + 0x54) == 0)
        {
            sub_0a869f0(pCtx);   // inlined in the original
            sub_0b8a3d0(g_1a75f30, pCtx, pView);
            if (pViewData[0x10ea])
            {
                uint8_t* pFrame = Rm_Frame(pMgr);
                sub_0abd6e0(g_17a1290, pCtx, 0x97, 0, 0, 0);
                Unk_Vec4f zero = { { 0.0f, 0.0f, 0.0f, 0.0f } };
                Rm_ClearSetSurfaces(pCtx, 0x97, &zero);
                const Rm_JobBuffers* sv = (const Rm_JobBuffers*)pSceneView;
                sub_0ab33a0(g_179faf8, pCtx, pCtx, 0x19, 3, sv->m_28, sv->m_30, sv->m_48, pFgList, g_179fe00,
                            pFrame, &g_1a74310, g_1a74350, &g_1a75650, pBlock, sv->m_08, 0, NULL, NULL, NULL, 0);
                sub_0abeb80(g_17a1290, pCtx, 0x97, 0, 0, 1);
                if (g_181db24[2])
                {
                    Rm_BindSetSurfaces(pCtx, 0x97);
                    sub_0abdd50(g_17a1290, pCtx, 0xa2, 0, 0);
                }
            }
            sub_0b8a140(g_1a75f30, pCtx, pViewData, pCam);
        }
        sub_0b2ba90(pCtx, 0);
        sub_0b2bba0(pCtx, 0);
    }
    sub_0c6b160(*(void**)(*(uint8_t**)(sub_09b1f00() + 0x130) + 0x1e0), 0, 0);

    // 'PostPasses2'.
    {
        Unk_GfxContext* pCtx = pPost2Ctx;
        sub_0b2b930(pCtx, 0);
        // UNRESOLVED: rdi (the unread manager) is not set for this call [V 0xa940a2].
        sub_0a87910(NULL, pCtx, pView, 0, (Rm_PassState*)lists, pBlock, sub_0abb3d0(pView), 0);
        sub_0abd6e0(g_17a1290, pCtx, 0x95, 0, 0, 0);
        sub_08cd470(g_16970f0, pCtx, 0, lists, pBlock, 0xc, 0);
        sub_0abd6e0(g_17a1290, pCtx, 0x52, 0, 0, 0);
        sub_0a87c70(pCtx, 2);
        Unk_Vec4f zero = { { 0.0f, 0.0f, 0.0f, 0.0f } };
        Rm_ClearSetSurfaces(pCtx, 0x52, &zero);
        sub_08cd470(g_16970f0, pCtx, pView->m_00, lists, pBlock, 4, 0);
        {
            Unk_WindowContext win(4, pCtx);
            sub_0af1190(&win, (const Unk_HudDrawList*)(sub_09b1f00() + 0x880));
        }
        sub_0abeb80(g_17a1290, pCtx, 0x52, 0, 0, 1);
        if (g_181db24[0x46])
        {
            Rm_BindSetSurfaces(pCtx, 0x52);
            sub_0abdd50(g_17a1290, pCtx, 0x4b, 0, 0);
        }
        sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, 0);
        {
            Unk_WindowContext win(1, NULL);
            ((Rm_PostWinDrawFn)a)(pCtx, &win);
        }
        ((Rm_PostDrawFn)b)(pCtx);
        if (!*Rm_Opt(0x216))
            sub_0b17810(pCtx, pView, &sun.m_00, &sun.m_10, sub_0abb3d0(pView), &g_1a7b050, Rm_Frame(pMgr));
        sub_0b2ba90(pCtx, 0);
        sub_0b2bba0(pCtx, 0);
    }

    // 'PostPasses3'.
    {
        Unk_GfxContext* pCtx = pPost3Ctx;
        sub_0b2b930(pCtx, 0);
        if (*Rm_Opt(0x3f4))
        {
            sub_0a883e0(pCtx, pViewData);
            const Unk_RenderCamera* pViewCam = sub_0abb180(pView);
            Unk_LightProbeQuery query;
            Unk_LightProbeResult result;
            query.m_pos[0] = pViewCam->m_230.m[0];
            query.m_pos[1] = pViewCam->m_230.m[1];
            query.m_pos[2] = pViewCam->m_230.m[2];
            query.m_10 = (uint64_t)(uintptr_t)&result;
            memset(&result, 0, sizeof(result));
            BatchLightProbeQueries(sub_0abb410((Unk_EnvSource*)pView), &query, 1, (void*)pViewData, NULL, 1.0f);
            MsgSetThreadChannel(2);
            sub_0c84640("AMBIENT LIGHT PROBE RESULTS @ %s:\n", sub_09854f0(query.m_pos, 4));
            MsgSetThreadChannel(2);
            sub_0c84640("    color: %s\n", sub_0985790(result.m_00.m, 0x104));
            MsgSetThreadChannel(2);
            sub_0c84640("      dir: %s\n", sub_0985790(result.m_10.m, 0x104));
            MsgSetThreadChannel(2);
            sub_0c84640("  ambient: %s\n", sub_0985790(result.m_20.m, 0x104));
        }
        if (*Rm_Opt(0x3f0))
            sub_0a887c0(pCtx, pViewData, (const Rm_SphereObjList*)pFgList);
        sub_0abd6e0(g_17a1290, pCtx, 0, 0, 0, 0);
        sub_08d01c0(g_16970f0, pCtx, (void*)pViewData);
        uint8_t* pFrame = Rm_Frame(pMgr);
        ((Unk_ListenMode*)g_178c858)->sub_0a9dac0(pCtx, pCtx, pSceneView, pFrame, &g_1a74310, g_1a74350,
                                                   &g_1a75650, sub_0abb3d0(pView), pSky, &consts, pBlock, pView, 0);
        sub_0ae0ef0(g_180cbc0, pCtx, pCtx, pSceneView, Rm_Frame(pMgr), &g_1a74310, g_1a74350, &g_1a75650,
                    sub_0abb3d0(pView), pSky, &consts, pBlock, pView);
        sub_0b2ba90(pCtx, 0);
        sub_0b2bba0(pCtx, 0);
    }

    // Submit the post contexts, waiting for the queued jobs first.
    sub_0b3ac80(pPostCtx);
    if (pRainCounter)
        sub_0c6b090(pRainCounter, 0, 0);
    sub_0b3ac80(pRainCtx);
    sub_0b3ac80(pPost2Ctx);
    if (pMotionBlurCounter)
        sub_0c6b090(pMotionBlurCounter, 0, 0);
    sub_0b3ac80(pMotionBlurCtx);
    sub_0b3ac80(pPost3Ctx);
    if (pAsyncCounter)
        sub_0c6b090(pAsyncCounter, 0, 0);
    pfnHook(false, &hookData);
}

// @func 0x00a96dc0
// The main draw of a frame (caller RenderFrameJob 0xe5d0, with g_177f750 and the callbacks
// AddGameRuntimeLights, sub_0010590, sub_00105e0, sub_000e540).  Waits for the particle
// renderer's counter, opens a 'MainDraw' context and clears options +0x34f; with options
// +0x172 sets camera 0's +0x244 from the view settings +0xe14..+0xe1c and updates it.  For every
// screen: gives the view's runtime light list two buffers (0xfd00 and 0x100 bytes, context
// 0x34), collects the light tree (sub_0b25490), fills the light list (sub_0abb470 with
// pfnAddLights), adds the lights of every object of the frame's +0x1a8 list whose screen mask
// has the bit, then sub_0abb570 and sub_0a63190.  Particles (sub_08cd2e0), the post LUT blend
// of each screen (frame +0x148/+0x150, blend +0x158 strictly between 0 and 1), and the context
// is closed and submitted.  Then either sub_0a8ecb0 (options +0x6df set and frame +0x8e0 clear)
// or: pfnHook(1, &v) unless +0x6df, the view-projection product of view 0's camera into
// g_1a75f30 +0x800 and its +0x40 matrix into +0x840, particles (sub_08cd3f0), the particle
// renderer wait and its submit, pfnHook(0, &v) unless +0x6df, and the rain manager
// (sub_0c14450).  Last sub_0a95470 and an empty second 'MainDraw' context.
void sub_0a96dc0(Unk_177f750* pMgr, Rm_AddLightsFn pfnAddLights, void* a, void* b, Rm_FrameHookFn pfnHook)
{
    // Particle renderer of the frame parameters (+0x130), its counter at +0x1d8 [V 0xa96de8].
    uint8_t* pParticles = *(uint8_t**)(sub_09b1f00() + 0x130);
    sub_0c6b160(*(void**)(pParticles + 0x1d8), 0, 0);
    Unk_GfxContext* pCtx = Rm_MainDrawContext();
    sub_0b2b930(pCtx, 0);
    *Rm_Opt(0x34f) = 0;
    if (*Rm_Opt(0x172))
    {
        Unk_RenderCamera* pCam = sub_0aa82c0(0);
        const uint8_t* s = (const uint8_t*)Rm_MgrView(pMgr, 0)->m_10;
        float x = *(const float*)(s + 0xe14);
        float y = *(const float*)(s + 0xe1c);
        float z = *(const float*)(s + 0xe18);
        float t = y / (x * 1000.0f - y);
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        pCam->m_244 = y * (t + 1.0f) / (z * 0.5f);
        sub_0aa8850(pCam);
    }

    for (uint32_t i = 0; i < pMgr->m_88; i++)
    {
        Unk_AllocContext ac = { 0x34 };
        void* pLights = sub_0c812c0(0xfd00, &ac, 0x10);
        Unk_RenderViewCtx* pView = Rm_MgrView(pMgr, i);
        ((Unk_RuntimeLightList*)sub_0abb420(pView))->m_lights = (Unk_RuntimeLight**)pLights;
        Unk_AllocContext ac2 = { 0x34 };
        void* p428 = sub_0c812c0(0x100, &ac2, 0x10);
        *(void**)((uint8_t*)sub_0abb420(pView) + 0x428) = p428;
    }
    for (uint32_t i = 0; i < pMgr->m_88; i++)
    {
        Unk_LightEnvMgr* pEnv = (Unk_LightEnvMgr*)sub_0abb410((Unk_EnvSource*)Rm_MgrView(pMgr, i));
        sub_0b25490(pEnv, g_1512e98 + 0x650, i);
    }
    for (uint32_t i = 0; i < pMgr->m_88; i++)
    {
        const uint8_t* pGame = (const uint8_t*)g_1524a70.field_00;
        // The fourth argument (frame-timing block +0x28) is never read by sub_0abb470 [V 0xabb480].
        sub_0abb470(Rm_MgrView(pMgr, i), pfnAddLights, pGame[0x2e7d],
                    *(void**)((const uint8_t*)g_1524a70.field_18 + 0x28));
    }
    // Light-source objects of the frame (+0x1a8: list head; node +0x00 object, +0x08 next);
    // object +0x0c is a mask of the screens it lights [V 0xa97020].
    for (Rm_LightSrcNode* pNode = **(Rm_LightSrcNode***)(sub_09b1f00() + 0x1a8); pNode; pNode = pNode->m_pNext)
    {
        uint8_t* pObj = pNode->m_pObj;
        for (uint32_t i = 0; i < pMgr->m_88; i++)
        {
            if ((*(const uint32_t*)(pObj + 0xc) >> (i & 31)) & 1)
            {
                Unk_RenderViewCtx* pView = Rm_MgrView(pMgr, i);
                sub_0a63240((Unk_RuntimeLightList*)sub_0abb420(pView), pObj,
                            ((const uint8_t*)g_1524a70.field_00)[0x2e7d], pView);
            }
        }
    }

    sub_08cd2e0(g_16970f0, pMgr->m_88, Rm_MgrView(pMgr, 0));
    for (uint32_t i = 0; i < pMgr->m_88; i++)
    {
        Unk_RenderViewCtx* pView = Rm_MgrView(pMgr, i);
        sub_0abb570(pView);
        sub_0a63190((Unk_RuntimeLightList*)sub_0abb420(pView));
    }
    for (uint32_t i = 0; i < pMgr->m_88; i++)
    {
        uint8_t* f = sub_09b1f00();
        void* pLutA = *(void**)(f + 0x148);
        if (!pLutA)
            continue;
        void* pLutB = *(void**)(f + 0x150);
        if (!pLutB)
            continue;
        float blend = *(const float*)(f + 0x158);
        if (blend > 0.0f && 1.0f > blend)
            sub_0b1fd00(*(Unk_PostLut**)(Rm_ViewBlock(Rm_MgrView(pMgr, i)) + 0x2f8), pCtx, pLutA, pLutB, blend);
    }
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, 0);
    sub_0b3ac80(pCtx);

    uint8_t* pFrame = *(uint8_t**)((uint8_t*)pMgr + 0x10);
    if ((*(const uint8_t* const*)(pFrame + 0xe8))[0x6df] && !pFrame[0x8e0])
    {
        sub_0a8ecb0(pMgr, a, b, pfnHook);
    }
    else
    {
        uint64_t hookData = 0;
        if (!(*(const uint8_t* const*)(pFrame + 0xe8))[0x6df])
            pfnHook(true, &hookData);
        const Unk_RenderCamera* pCam = sub_0abb180(Rm_MgrView(pMgr, 0));
        __m128 proj[4];
        for (int r = 0; r < 4; r++)
            proj[r] = _mm_loadu_ps((const float*)&pCam->m_080.row[r]);
        for (int r = 0; r < 4; r++)
        {
            __m128 v = _mm_loadu_ps((const float*)&pCam->m_040.row[r]);
            _mm_storeu_ps((float*)(g_1a75f30 + 0x800 + r * 0x10), Rm_RowMul(v, proj));
        }
        for (int r = 0; r < 4; r++)
            _mm_storeu_ps((float*)(g_1a75f30 + 0x840 + r * 0x10),
                          _mm_loadu_ps((const float*)&pCam->m_040.row[r]));
        sub_08cd3f0(g_16970f0, Rm_MgrView(pMgr, 0)->m_00);
        Unk_ParticleRenderer* pRenderer = *(Unk_ParticleRenderer**)(sub_09b1f00() + 0x130);
        sub_0c6b160(sub_0b823e0(pRenderer), 0, 0);
        if (((const uint8_t*)pRenderer)[9])
            sub_0b3ac80((Unk_GfxContext*)sub_0b82400(pRenderer));
        if (!(*(const uint8_t* const*)(pFrame + 0xe8))[0x6df])
            pfnHook(false, &hookData);
        sub_0c14450(g_1a94480);
    }
    sub_0a95470(pMgr);

    Unk_GfxContext* pCtx2 = Rm_MainDrawContext();
    sub_0b2b930(pCtx2, 0);
    sub_0b2ba90(pCtx2, 0);
    sub_0b2bba0(pCtx2, 0);
    sub_0b3ac80(pCtx2);
}

// @func 0x00a97420
// 'AfterPostDebugDraw': a device context of its own (0x80000 bytes, context 0x32) with two
// window contexts; binds back buffer 1 and runs the (empty) debug draw as sub_0a96d50, then
// ends, closes and submits the context.  Caller sub_0a97520.
void sub_0a97420()
{
    void* const frame = (void*)GetCurrentFrameNumber();   // Q14: read before the context is built
    Unk_AllocContext ctx = { 0x32 };
    Unk_GfxContext* pCtx = sub_0b4ab00(0x80000, (void*)"AfterPostDebugDraw", 0xffffffff, frame, &ctx);
    sub_0b2b930(pCtx, 0);
    {
        Unk_WindowContext win0(0, NULL);
        Unk_WindowContext win1(1, NULL);
        sub_0abdcb0(Rm_Targets(), win1.m_08, 1, false);
        if (g_15260e8[9])
            sub_0b84d00(g_178b820, &win1, 40.0f, 280.0f, 370.0f, 640.0f);
    }
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, 0);
    sub_0b3ac80(pCtx);
}

// @func 0x00a97520
// After the debug draw: flushes two window contexts (type 1 first when the settings byte
// +0x74b is set), then a 'Screenshot' device context that clears the render targets and, when
// a screen shot is pending (g_1a7b960.m_13), runs sub_0a881f0 with view 0's camera.
void sub_0a97520(Unk_177f750* pMgr)
{
    sub_0a97420();
    Unk_WindowContext win0(0, NULL);
    Unk_WindowContext win1(1, NULL);
    if (*Rm_Opt(0x74b))
    {
        sub_0ac4db0(&win1);
        sub_0ac4db0(&win0);
    }
    else
    {
        sub_0ac4db0(&win0);
        sub_0ac4db0(&win1);
    }
    void* const frame = (void*)GetCurrentFrameNumber();   // Q14: read before the context is built
    Unk_AllocContext ctx = { 0x32 };
    Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)"Screenshot", 0xffffffff, frame, &ctx);
    sub_0b2b930(pCtx, 0);
    sub_0b2f840(pCtx, 0, NULL, NULL, -1);
    if (g_1a7b960.m_13)
        sub_0a881f0(pCtx, sub_0abb180((Unk_RenderViewCtx*)pMgr->m_18));
    sub_0b2ba90(pCtx, 0);
    sub_0b2bba0(pCtx, 0);
    sub_0b3ac80(pCtx);
}

// Frame-rate counter state (accessed rip-relative, so file-static).  Roles [I].
static float    g_178c778;   // time of the previous frame (seconds since start)
static float    g_178c77c;   // time of this frame
static float    g_178c780;   // time of the last rate update
static uint32_t g_178c784;   // frames counted
static uint32_t g_178c788;   // frame count at the last rate update

// @func 0x00a97640
// End-of-frame updates (caller RenderFrameJob): ndgi, the ambient probe cache, 0xae0920 with
// 'frame time +0x20 == 0', the particle manager, then the frame-rate counter: every half
// second g_178b800 = frames / elapsed seconds.
void sub_0a97640(void)
{
    sub_0b3d6d0();
    sub_0b1ee90(&g_1959d90);
    sub_0ae0920(g_180cbc0, *(const float*)(sub_09b1f00() + 0x20) == 0.0f);
    sub_08cd550(g_16970f0);

    uint32_t frames = g_178c784 + 1;
    g_178c778 = g_178c77c;
    g_178c784 = frames;
    uint64_t start = g_1b76778;
    float now = Rm_TicksToSeconds(__rdtsc() - start);
    float last = g_178c780;
    g_178c77c = now;
    if (now > last + 0.5f)
    {
        uint32_t n = frames - g_178c788;
        g_178c788 = frames;
        g_178c780 = now;
        g_178b800 = (float)n / (now - last);
    }
}

// @func 0x00a977a0
// Empty.  No references.
void sub_0a977a0()
{
}

// ---- render-36: static initialiser ----


// One-byte console registrar object passed to sub_09ada40 (not read there) [V 0xa97b8f].
static uint8_t g_178c304;
// Job-name records, 0x18 bytes each, 0x178c308..0x178c638 [V].
static Unk_JobNameRecord g_178c308[34];

typedef void (*Rm_JobFn)(uint64_t);

// Clears one view-data block (0x5db0 bytes) of g_1773bf0: bytes +0x00 and +0x60, the 16 bytes at
// +0x08 and +0x68, the words +0x20 and +0x80; constructs the light environment at +0xc0; clears
// +0x54a0..+0x54b7 [V 0xa97ad1..0xa97b14].  Inline here; the original repeats the stores.
static inline void Rm_InitViewData(uint8_t* p)
{
    p[0x00] = 0;
    memset(p + 0x08, 0, 0x10);
    *(uint64_t*)(p + 0x20) = 0;
    p[0x60] = 0;
    memset(p + 0x68, 0, 0x10);
    *(uint64_t*)(p + 0x80) = 0;
    sub_0b22eb0((Unk_LightEnvMgr*)(p + 0xc0));
    memset(p + 0x54a0, 0, 0x18);
}

// @func 0x00a97ac0
// Static initialiser of the TU (no callers; slot 0x1555390 of the init table).  Initialises the
// two view-data blocks of g_1773bf0, five 0x220-byte inline-buffer objects at g_178b820
// (counts 0, data pointer to their own +0x1c, capacity 0x80), clears parts of g_177f750
// (+0x18, +0x20..+0x48, +0x50, +0x58..+0x80), registers the console command 'loadcameralens'
// and the 34 render jobs under their names.
void sub_0a97ac0()
{
    Rm_InitViewData(g_1773bf0);
    Rm_InitViewData(g_1773bf0 + 0x5db0);
    for (uint32_t i = 0; i < 5; i++)
    {
        uint8_t* o = g_178b820 + i * 0x220;
        *(uint32_t*)(o + 0x00) = 0;
        *(uint32_t*)(o + 0x04) = 0;
        *(uint32_t*)(o + 0x08) = 0;
        *(uint8_t**)(o + 0x10) = o + 0x1c;
        *(uint32_t*)(o + 0x18) = 0x80;
    }
    uint8_t* m = (uint8_t*)&g_177f750;
    *(uint32_t*)(m + 0x18) = 0;
    memset(m + 0x20, 0, 0x29);
    *(uint32_t*)(m + 0x50) = 0;
    memset(m + 0x58, 0, 0x29);
    sub_09ada40(&g_178c304, "loadcameralens", (Unk_CmdHandler)sub_0a88c70, NULL, true);
    sub_0002570(&g_178c308[0], "RenderDepthOnlyPass", (Rm_JobFn)RenderDepthOnlyPass);
    sub_0002570(&g_178c308[1], "FinalizeDepthOnlyPass", (Rm_JobFn)FinalizeDepthOnlyPass);
    sub_0002570(&g_178c308[2], "PreGBufferPass", (Rm_JobFn)PreGBufferPass);
    sub_0002570(&g_178c308[3], "RenderGBufferPass", (Rm_JobFn)RenderGBufferPass);
    sub_0002570(&g_178c308[4], "FinalizeGBufferPass", (Rm_JobFn)FinalizeGBufferPass);
    sub_0002570(&g_178c308[5], "ResolveMsaaDepthBuffer", (Rm_JobFn)ResolveMsaaDepthBuffer);
    sub_0002570(&g_178c308[6], "FinalizeResolveMsaaDepthBuffer", (Rm_JobFn)FinalizeResolveMsaaDepthBuffer);
    sub_0002570(&g_178c308[7], "RenderGBufferParticles", (Rm_JobFn)RenderGBufferParticles);
    sub_0002570(&g_178c308[8], "RenderSpecularIbl", (Rm_JobFn)RenderSpecularIbl);
    sub_0002570(&g_178c308[9], "RenderSsao", (Rm_JobFn)RenderSsao);
    sub_0002570(&g_178c308[10], "RenderDeferLights", (Rm_JobFn)RenderDeferLights);
    sub_0002570(&g_178c308[11], "RenderSunlightShadow", (Rm_JobFn)RenderSunlightShadow);
    sub_0002570(&g_178c308[12], "ResolveSunlightShadow", (Rm_JobFn)ResolveSunlightShadow);
    sub_0002570(&g_178c308[13], "RenderLocalShadowPrePass", (Rm_JobFn)RenderLocalShadowPrePass);
    sub_0002570(&g_178c308[14], "RenderReflectiveShadowMap", (Rm_JobFn)RenderReflectiveShadowMap);
    sub_0002570(&g_178c308[15], "FinalizeReflectiveShadowMap", (Rm_JobFn)FinalizeReflectiveShadowMap);
    sub_0002570(&g_178c308[16], "RenderRainOccludersShadowMap", (Rm_JobFn)RenderRainOccludersShadowMap);
    sub_0002570(&g_178c308[17], "FinalizeRainOccludersShadowMap", (Rm_JobFn)FinalizeRainOccludersShadowMap);
    sub_0002570(&g_178c308[18], "RenderSpotShadow", (Rm_JobFn)RenderSpotShadow);
    sub_0002570(&g_178c308[19], "RenderOmniShadow", (Rm_JobFn)RenderOmniShadow);
    sub_0002570(&g_178c308[20], "DoLightCullingAndLocalShadowResolve", (Rm_JobFn)DoLightCullingAndLocalShadowResolve);
    sub_0002570(&g_178c308[21], "RenderSurfaceReflection", (Rm_JobFn)RenderSurfaceReflection);
    sub_0002570(&g_178c308[22], "FinalizeSurfaceReflection", (Rm_JobFn)FinalizeSurfaceReflection);
    sub_0002570(&g_178c308[23], "RenderScreenSpaceSubsurfaceScattering", (Rm_JobFn)RenderScreenSpaceSubsurfaceScattering);
    sub_0002570(&g_178c308[24], "FinalizeScreenSpaceSubsurfaceScattering", (Rm_JobFn)FinalizeScreenSpaceSubsurfaceScattering);
    sub_0002570(&g_178c308[25], "RenderSubsurfaceScattering", (Rm_JobFn)RenderSubsurfaceScattering);
    sub_0002570(&g_178c308[26], "FinalizeSubsurfaceScattering", (Rm_JobFn)FinalizeSubsurfaceScattering);
    sub_0002570(&g_178c308[27], "RenderRainJob", (Rm_JobFn)RenderRainJob);
    sub_0002570(&g_178c308[28], "MotionBlurJob", (Rm_JobFn)MotionBlurJob);
    sub_0002570(&g_178c308[29], "RenderDofMaskPass", (Rm_JobFn)RenderDofMaskPass);
    sub_0002570(&g_178c308[30], "RenderStandardPass", (Rm_JobFn)RenderStandardPass);
    sub_0002570(&g_178c308[31], "FinalizeStandardPass", (Rm_JobFn)FinalizeStandardPass);
    sub_0002570(&g_178c308[32], "UpdateMeshRayCaster", (Rm_JobFn)UpdateMeshRayCaster);
    // The record name differs from the function name [V 0xa98026].
    sub_0002570(&g_178c308[33], "AppendAsyncComputeJobsPass", (Rm_JobFn)AppendAsyncComputeJobs);
}
