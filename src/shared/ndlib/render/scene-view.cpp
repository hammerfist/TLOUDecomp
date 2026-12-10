// shared/src/ndlib/render/scene-view.cpp (TU 1246, 0xab0980..0xab14d1, 14 functions; 12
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
// Not reconstructed in this batch (claims released): SetReflectionInfo (0xab0c80) and
// sub_0ab1140 (assert function 'Initialize').
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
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
