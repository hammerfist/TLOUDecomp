// shared/src/ndlib/render/scene-view.cpp (TU 1246, 0xab0980..0xab14d1, 14 functions; 14
// reconstructed here).  Reconstruction by o55-rnd-1.  Path from the assert strings
// (unique-cpp-path-string).
//
// Setters on a scene view's viewport constants block (Unk_SceneView / Unk_ViewportConsts in
// unk/render.h) and the visibility-bits refresh sub_0ab10c0 (callers BeginFrame,
// RenderSpotShadow, RenderOmniShadow).
//
// Names with image evidence: SetInteractiveBumpPos, SetInteractiveLightPos,
// SetReflectionPlane, CopyReflectionInfo (assert function names), m_pViewportConsts (assert
// text).  The class names are placeholders.
// SetReflectionInfo (0xab0c80) and sub_0ab1140 (assert function 'Initialize') added by
// render-30: all 14 functions of the TU are now reconstructed.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/level.h"        // g_181a770, sub_0c81270
#include "unk/startup.h"      // Unk_AllocContext
#include "unk/ndlib-fx.h"     // g_179fe00
#include "unk/render.h"

#define SCENE_VIEW_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/scene-view.cpp"

// @func 0x00ab0980 sym=_ZL11sub_0ab0980PcmPKcz
// @func 0x00ab0a40 sym=_ZL11sub_0ab0a40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ab0980, sub_0ab0a40)

// @func 0x00ab0b60
void Unk_SceneView::SetInteractiveBumpPos(const Unk_Vec4f* pPos)
{
    RECON_ASSERT(m_pViewportConsts, "m_pViewportConsts", SCENE_VIEW_FILE, "SetInteractiveBumpPos", 0x2f);
    m_pViewportConsts->m_330 = *pPos;
}

// @func 0x00ab0bc0
void Unk_SceneView::SetInteractiveLightPos(const Unk_Vec4f* pPos)
{
    RECON_ASSERT(m_pViewportConsts, "m_pViewportConsts", SCENE_VIEW_FILE, "SetInteractiveLightPos", 0x35);
    m_pViewportConsts->m_340 = *pPos;
}

// @func 0x00ab0c20
void Unk_SceneView::SetReflectionPlane(const Unk_Vec4f* pPlane)
{
    RECON_ASSERT(m_pViewportConsts, "m_pViewportConsts", SCENE_VIEW_FILE, "SetReflectionPlane", 0x3b);
    m_pViewportConsts->m_2e0 = *pPlane;
}

// @func 0x00ab0c80
// Fills the reflection block m_2f0[0..3] from columns 0, 1 and 3 of the camera matrix at +0xc0,
// the camera position and the plane.  The half / quarter weights depend on the render-option
// mode (2/4/5 and 3) and on pView->m_00; modes 4 and 5 shift the position along the right
// axis by m_0b0 / m_080 (reciprocal with one Newton step, scalar lane).
void SetReflectionInfo(Unk_SceneView* p, const Unk_RenderViewCtx* pView, const Unk_Vec4f* pPlane,
                       const Unk_RenderCamera* pCam)
{
    RECON_ASSERT(p->m_pViewportConsts, "m_pViewportConsts", SCENE_VIEW_FILE, "SetReflectionInfo", 0x41);
    p->m_pViewportConsts->m_2e0 = *pPlane;

    const __m128 r0 = pCam->m_0c0.row[0].m;
    const __m128 r1 = pCam->m_0c0.row[1].m;
    const __m128 r2 = pCam->m_0c0.row[2].m;
    const __m128 r3 = pCam->m_0c0.row[3].m;
    const __m128 lo01 = _mm_unpacklo_ps(r0, r1);
    const __m128 hi01 = _mm_unpackhi_ps(r0, r1);
    const __m128 hi23 = _mm_unpackhi_ps(r2, r3);
    const __m128 lo23 = _mm_unpacklo_ps(r2, r3);
    const __m128 col3 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(hi01), _mm_castps_pd(hi23)));
    const __m128 dir = UnkR_Load(pCam->m_220);
    const __m128 col0 = _mm_castpd_ps(_mm_unpacklo_pd(_mm_castps_pd(lo01), _mm_castps_pd(lo23)));
    const __m128 col1 = _mm_castpd_ps(_mm_unpackhi_pd(_mm_castps_pd(lo01), _mm_castps_pd(lo23)));
    const __m128 pos = _mm_blend_ps(UnkR_Load(pCam->m_230), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);

    const Unk_RenderOptions* pOpts = (const Unk_RenderOptions*)g_181a770;
    float a, b, c, d;
    if (sub_0aebb70(pOpts)) {
        d = 0.25f;
        a = pView->m_00 != 0 ? 0.75f : 0.25f;
        b = 0.5f;
        c = 0.5f;
    } else if (sub_0aebb50(pOpts)) {
        a = 0.5f;
        c = 0.25f;
        b = pView->m_00 != 0 ? 0.75f : 0.25f;
        d = 0.5f;
    } else {
        a = b = c = d = 0.5f;
    }

    Unk_ViewportConsts* pVp = p->m_pViewportConsts;
    const __m128 dir0 = _mm_blend_ps(dir, _mm_setzero_ps(), 8);
    UnkR_Store(pVp->m_2f0[0], _mm_add_ps(_mm_mul_ps(col3, _mm_set1_ps(b)), _mm_mul_ps(col0, _mm_set1_ps(c))));
    UnkR_Store(pVp->m_2f0[1], _mm_add_ps(_mm_mul_ps(col3, _mm_set1_ps(a)),
                                         _mm_mul_ps(_mm_sub_ps(_mm_setzero_ps(), col1), _mm_set1_ps(d))));
    UnkR_Store(pVp->m_2f0[2], col3);
    UnkR_Store(pVp->m_2f0[3], pos);
    const float m00 = pCam->m_080.row[0].m[0];
    const float m30 = pCam->m_080.row[3].m[0];

    __m128 v;
    if (sub_0aebba0(pOpts)) {
        pVp = p->m_pViewportConsts;
        const float k = _mm_cvtss_f32(UnkV_RecipNR(_mm_set1_ps(m00))) * m30;
        const __m128 right = _mm_blend_ps(UnkR_Load(pCam->m_200), _mm_setzero_ps(), 8);
        v = _mm_sub_ps(UnkR_Load(pVp->m_2f0[3]), _mm_mul_ps(_mm_set1_ps(k), right));
        UnkR_Store(pVp->m_2f0[3], v);
    } else {
        pVp = p->m_pViewportConsts;
        v = UnkR_Load(pVp->m_2f0[3]);
    }

    // w of m_2f0[3]: (q . m_2f0[1]) / (q . m_2f0[2]) + 1/360, q = pos + n x (dir x n) with w = 1.
    const __m128 n = _mm_blend_ps(_mm_setzero_ps(), UnkR_Load(*pPlane), 7);
    const __m128 cr = UnkR_Cross(n, UnkR_Cross(_mm_blend_ps(dir0, _mm_setzero_ps(), 8), n));
    const __m128 q = _mm_blend_ps(_mm_add_ps(cr, pos), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    const __m128 num = UnkV_Dot4(q, UnkR_Load(pVp->m_2f0[1]));
    const __m128 den = UnkV_Dot4(q, UnkR_Load(pVp->m_2f0[2]));
    const __m128 w = _mm_add_ps(_mm_mul_ps(num, UnkV_RecipNR(den)), _mm_set1_ps(0.0027777778f));   // 1/360
    UnkR_Store(pVp->m_2f0[3], _mm_blend_ps(v, w, 8));
}

// @func 0x00ab0fe0
// Only this view's block is asserted; pOther's is used unchecked.
void Unk_SceneView::CopyReflectionInfo(const Unk_SceneView* pOther)
{
    RECON_ASSERT(m_pViewportConsts, "m_pViewportConsts", SCENE_VIEW_FILE, "CopyReflectionInfo", 0x97);
    Unk_ViewportConsts* pDst = m_pViewportConsts;
    const Unk_ViewportConsts* pSrc = pOther->m_pViewportConsts;
    pDst->m_2e0 = pSrc->m_2e0;
    pDst->m_2f0[0] = pSrc->m_2f0[0];
    pDst->m_2f0[1] = pSrc->m_2f0[1];
    pDst->m_2f0[2] = pSrc->m_2f0[2];
    pDst->m_2f0[3] = pSrc->m_2f0[3];
}

// @func 0x00ab1090
// Returns 0; no callers (UNRESOLVED: return type width, only eax is cleared).
uint32_t sub_0ab1090()
{
    return 0;
}

// @func 0x00ab10a0
// Empty; no callers.
void sub_0ab10a0()
{
}

// @func 0x00ab10b0
// Clears the first byte of its argument (5 callers in render-mgr.cpp).
void sub_0ab10b0(Unk_ab10b0* p)
{
    p->m_00 = 0;
}

// @func 0x00ab10c0
// The third argument (callers pass 1) is never read; the fourth goes to sub_0adc2b0 unchanged.
void Unk_SceneView::sub_0ab10c0(const uint8_t* pCtx, int unused, const void* pExtra)
{
    (void)unused;
    const Unk_SceneView* pSrc = m_20 ? m_20 : this;
    void* pSrcData = pSrc->m_28;
    void* p = (m_50 == 4 && pCtx[0x10ec]) ? pSrcData : m_28;
    Unk_VisProbeParams params;
    sub_0adc2b0(&params, p, pSrcData, pExtra);
    m_08.CreateVisBits(m_50, &params, (m_50 == 1 || m_50 == 3) & (g_1526120[0x71] != 0));
}

// @func 0x00ab1140
// 'Initialize' [N assert function name].  Allocates the view frustum (0x250 bytes) and builds
// it for the view kind; then the viewport constants (0x380 bytes) and an 8-byte block copied
// from the render options.  kind 3/7: main view (optionally frozen in g_179f8a0 while
// g_1526120[0x75] is set); 6: area of interest; 1: sun shadow (cutscene variant when corners
// are given); 0/5: local shadow; 2: rain shadow; 4: reflection.  b (r9) and e (fourth stack
// word) are never read [V abi].  A failed viewport allocation clears m_00 and skips the rest.
void sub_0ab1140(Unk_SceneView* p, uint32_t kind, const Unk_RenderCamera* pCam, void* a,
                 const Unk_RenderViewCtx* pView, float f, void* b, const Unk_Vec4f* pVec, void* c,
                 void* d, uint32_t e)
{
    (void)b;
    (void)e;
    const Unk_1a88070* pLightInfo = pView->m_10;
    p->m_20 = (Unk_SceneView*)a;
    p->m_28 = (void*)pCam;
    p->m_50 = kind;
    Unk_AllocContext ctx = { 0x34 };
    p->m_pFrustum = (Unk_ViewFrustum*)sub_0c81270(0x250, &ctx, 0x10);
    RECON_ASSERT(p->m_pFrustum, "m_pFrustum", SCENE_VIEW_FILE, "Initialize", 0xde);

    const Unk_Vec4f* pCorners = (const Unk_Vec4f*)c;
    if ((kind | 4) == 7) {
        p->m_00 = MakeMainViewFrustum(p->m_pFrustum, (const Unk_RenderCamera*)p->m_28, f);
        if (g_1526120[0x75]) {
            if (!g_179faf0) {
                g_179f8a0 = *p->m_pFrustum;
                g_179faf0 = 1;
            }
            *p->m_pFrustum = g_179f8a0;
        } else {
            g_179faf0 = 0;
        }
    } else if (kind == 6) {
        const Unk_Vec4f* pAreaOfInterest = (const Unk_Vec4f*)d;
        RECON_ASSERT(pAreaOfInterest, "pAreaOfInterest", SCENE_VIEW_FILE, "Initialize", 0xf8);
        p->m_00 = sub_0ad34d0(p->m_pFrustum, pAreaOfInterest);
    } else {
        RECON_ASSERT(p->m_20, "m_pParent", SCENE_VIEW_FILE, "Initialize", 0xfd);
        const Unk_RenderCamera* pParentCam = (const Unk_RenderCamera*)p->m_20->m_28;
        if (kind == 1 && pCorners != NULL) {
            p->m_00 = MakeCutsceneSunShadowViewFrustum(p->m_pFrustum, pParentCam, pCorners,
                                                       (const Unk_SunLightInfo*)pLightInfo);
        } else {
            switch (kind) {
            case 1:
                p->m_00 = MakeSunShadowViewFrustum(p->m_pFrustum, (const Unk_RenderCamera*)p->m_28, pParentCam,
                                                   (const Unk_SunLightInfo*)pLightInfo);
                break;
            case 0:
            case 5:
                p->m_00 = MakeLocalShadowViewFrustum(p->m_pFrustum, (const Unk_RenderCamera*)p->m_28, pParentCam,
                                                     (const Unk_LocalShadowInfo*)pLightInfo);
                break;
            case 2:
                p->m_00 = MakeRainShadowViewFrustum(p->m_pFrustum, (const Unk_RenderCamera*)p->m_28, pParentCam,
                                                    pVec);
                break;
            case 4: {
                Unk_Vec4f plane = *(const Unk_Vec4f*)(g_179fe00 + 0x1470);
                p->m_00 = MakeReflectionViewFrustum(p->m_pFrustum, (const Unk_RenderCamera*)p->m_28, &plane);
                break;
            }
            default:
                RECON_ASSERT_FAIL("0", SCENE_VIEW_FILE, "Initialize", "", 0x10e);
                break;
            }
        }
    }

    Unk_AllocContext ctx2 = { 0x34 };
    p->m_pViewportConsts = (Unk_ViewportConsts*)sub_0c81270(0x380, &ctx2, 0x10);
    if (p->m_pViewportConsts == NULL) {
        p->m_00 = 0;
        return;
    }
    sub_0b95580(p->m_pViewportConsts, (const Unk_RenderCamera*)p->m_28, pView->m_08 + 0x310, a);
    Unk_AllocContext ctx3 = { 0x34 };
    p->m_18 = (uint32_t*)sub_0c81270(8, &ctx3, 0x10);
    p->m_18[0] = *(const uint32_t*)(g_181a770 + 0x384);
    p->m_18[1] = *(const uint32_t*)(g_181a770 + 0x388);
}

// @func 0x00ab14c0
// Empty; no callers.
void sub_0ab14c0()
{
}

// @func 0x00ab14d0
// Empty; no callers.
void sub_0ab14d0()
{
}

// Frozen main view frustum (see sub_0ab1140); only this TU touches them [V xrefs].
Unk_ViewFrustum g_179f8a0;
uint8_t         g_179faf0;
