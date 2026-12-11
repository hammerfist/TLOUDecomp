// Reconstruction of shared/src/ndlib/render/render-mgr.cpp (TU 1231, 0xa86810..0xa98046,
// 83 functions, 65 reconstructed here; the rest are listed in docs/subsystems/ndlib-render.md)
// by render-6.
// Path from the TU's unique __FILE__ string (asserts in AllocParams and others).
//
// The render manager g_177f750 ('g_renderMgr', unk/render.h Unk_177f750): platform start-up and
// shutdown of the render subsystems, the per-frame camera copy, a frame-rate counter, and many
// small render passes (full-screen quads into render-target sets of g_17a1290, compute copies,
// window-context passes).  The functions that take the manager mostly never read it.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/corelib-memory.h"   // sub_0c81190, Unk_AllocContext
#include "unk/level.h"            // g_181a770 (settings block, U8[]), sub_0c81270
#include "unk/ndlib-io.h"         // g_179f820, sub_0bccc20
#include "unk/ndlib-util.h"       // sub_09b1f00, GetCurrentFrameNumber
#include "unk/ndlib-gui.h"        // sub_0af1190
#include "unk/camera.h"           // g_172db10
#include "unk/render.h"
#include "unk/gnmx.h"             // sub_0dfbb30
#include "unk/ndlib-fx.h"         // g_17a1290, g_1a75f30, g_1a79368, sub_0b436b0, sub_0b437d0, sub_0b90ea0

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

    uint32_t mode;
    if (sub_0b28670())
    {
        mode = 4;
        *(uint32_t*)Rm_Opt(0xf0) = 4;
        *Rm_Opt(0x7d0) = 1;
        *Rm_Opt(0x21d) = 0;
    }
    else
    {
        mode = *(uint32_t*)Rm_Opt(0xf0);
    }
    sub_0ab0600(&g_179f820, mode);
    uint32_t width = g_179f820.field_08;
    uint32_t height = g_179f820.field_0c;
    Unk_GfxDevice* pDevice = (Unk_GfxDevice*)sub_0b3a610();
    sub_0abe110(Rm_Targets());
    sub_0abf090(Rm_Targets(), pDevice);
    uint32_t c = sub_0ac0580(Rm_Targets());
    if (!InitSwapChain(0, width, height, c, pMgr->m_00))
        return false;

    InitMgr();
    int32_t id = -1;
    g_1a7b960.sub_0ba2510(&id, 0x100);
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
    for (uint64_t i = 0; i < pList->m_count; i++)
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
    }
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

// @func 0x00a97420
// 'AfterPostDebugDraw': a device context of its own (0x80000 bytes, context 0x32) with two
// window contexts; binds back buffer 1 and runs the (empty) debug draw as sub_0a96d50, then
// ends, closes and submits the context.  Caller sub_0a97520.
void sub_0a97420()
{
    Unk_AllocContext ctx = { 0x32 };
    Unk_GfxContext* pCtx = sub_0b4ab00(0x80000, (void*)"AfterPostDebugDraw", 0xffffffff,
                                       (void*)GetCurrentFrameNumber(), &ctx);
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
    Unk_AllocContext ctx = { 0x32 };
    Unk_GfxContext* pCtx = sub_0b4ab00(0, (void*)"Screenshot", 0xffffffff,
                                       (void*)GetCurrentFrameNumber(), &ctx);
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
