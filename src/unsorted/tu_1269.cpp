// Reconstruction of TU 1269 (0xad3810..0xad4026, 5 functions) by render-44.
// No source-path string: the TU has no strings besides the two per-TU helper copies.  It sits
// between TU 1268 and TU 1270 (both path unknown); tu_modules.csv labels it ndlib/render by
// neighbour interpolation, so the file lives in src/unsorted/.
//
// A foreground view snapshot (Unk_FgViewSnapshot, unk/render.h): sub_0ad39f0 filters a list of
// instances, prepares them (TU 1265 jobs) and copies the camera; sub_0ad3d60 later draws the
// snapshot through a scene view of its own and sub_0ab33a0.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"            // Unk_AllocContext
#include "unk/corelib-memory.h"     // operator new(size, context)
#include "unk/ndlib-io.h"           // g_179f820
#include "unk/ndlib-gui.h"          // sub_0b63030
#include "unk/render.h"

// @func 0x00ad3810 sym=_ZL11sub_0ad3810PcmPKcz
// @func 0x00ad38d0 sym=_ZL11sub_0ad38d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ad3810, sub_0ad38d0)

// 0x1490-byte draw list built by sub_0abbea0.  listen-mode.cpp keeps the same file-local type
// (Unk_LmDrawList); proposal: one shared declaration in unk/render.h.
struct __attribute__((aligned(32))) Unk_DrawList1490
{
    uint8_t m_bytes[0x1490];
};

// @func 0x00ad39f0
// [V] Updates the camera (sub_0aa8850), keeps the instances the filter accepts (sub_0acd190 with
// (0, 3) and the camera position), prepares them (sub_0acd210) and stores a heap copy of the camera.
Unk_FgViewSnapshot sub_0ad39f0(void* a, Unk_RenderCamera* pCam, void* b, Unk_FgInstance** ppItems,
                               uint32_t count, float f, uint8_t* p10)
{
    (void)a;
    (void)b;
    Unk_FgViewSnapshot result = {};
    sub_0aa8850(pCam);
    Unk_FgListFilter filter(ppItems, count);
    Unk_Vec4f pos = pCam->m_230;
    Unk_FgInstanceList list;
    sub_0acd190(&list, &filter, 0, 3, &pos);
    result.m_set = sub_0acd210(&list);
    Unk_AllocContext ctx = { 0x31 };
    result.m_cam = new (&ctx) Unk_RenderCamera(*pCam);
    result.m_18 = f;
    result.m_10 = p10;
    return result;
}

// @func 0x00ad3d60
// [V] Nothing without a prepared set.  Otherwise: draw list, the set's instances (sub_0acd440), the
// per-frame update jobs (sub_0ab2170), a kind-3 scene view for the snapshot camera sized to the
// display, m_18 into its viewport constants +0x370, the constant buffers (sub_0b63030), then
// sub_0ab33a0 pass 0xb / 3.
void sub_0ad3d60(Unk_WindowContext* pWin, const Unk_FgViewSnapshot* pSnap)
{
    if (pSnap->m_set == NULL)
        return;

    Unk_GfxContext* pCtx = pWin->m_08;
    Unk_DrawList1490 drawList;
    sub_0abbea0(&drawList);
    Unk_FgInstanceList list;
    sub_0acd440(&list, pSnap->m_set);
    const Unk_RenderViewCtx* pView0 = (const Unk_RenderViewCtx*)g_177f750.m_18;
    Unk_SceneRenderFrame* pFrame = *(Unk_SceneRenderFrame* const*)((const uint8_t*)&g_177f750 + 0x10);
    Unk_Vec4f pos = pSnap->m_cam->m_230;
    sub_0ab2170(g_179faf8, (Unk_FgSceneView*)&list, (Unk_BackgroundMgr*)&drawList, &pos, pFrame,
                (void*)pView0->m_10);

    Unk_SceneView sv;
    sv.m_00 = 0;
    sv.m_08.m_paVisProbe = NULL;
    sv.m_08.m_paFrozenProbe = NULL;
    sv.m_20 = NULL;
    sub_0ab1140(&sv, 3, pSnap->m_cam, NULL, pView0, 0.0f, NULL, NULL, NULL, NULL, 0);
    float size[2];
    size[0] = (float)(int64_t)g_179f820.field_08;
    size[1] = (float)(int64_t)g_179f820.field_0c;
    sub_0b95b50(sv.m_pViewportConsts, size);
    Unk_ViewportConsts* pVc = sv.m_pViewportConsts;
    *(float*)((uint8_t*)pVc + 0x370) = pSnap->m_18;

    const void* blocks[6] = { NULL, NULL, NULL, NULL, NULL, NULL };
    blocks[0] = pVc;
    blocks[1] = NULL;
    blocks[2] = sub_0abb3b0(pView0);
    sub_0b63030(pSnap->m_10, pCtx, blocks, NULL, false);

    sub_0ab33a0(g_179faf8, pCtx, pCtx, 0xb, 3, pSnap->m_cam, sv.m_pViewportConsts, sv.m_pFrustum,
                &list, &drawList, (void*)pFrame, &g_1a74310, pSnap->m_10, &g_1a75650, NULL, NULL, 0,
                NULL, NULL, NULL, 0);
}

// @func 0x00ad3ff0
// [V] Unk_FgListFilter::Filter: appends the given instances with bit 4 of byte +0x199 set; a, b and
// pPos are not read.
void Unk_FgListFilter::Filter(Unk_FgInstanceList* pOut, uint32_t a, uint32_t b, const Unk_Vec4f* pPos)
{
    (void)a;
    (void)b;
    (void)pPos;
    for (uint64_t i = 0; i < m_count; i++)
    {
        Unk_FgInstance* pInst = m_items[i];
        if (((const uint8_t*)pInst)[0x199] & 0x10)
        {
            pOut->m_items[pOut->m_count] = pInst;   // [V 0xad4018] count bumped after the store
            pOut->m_count++;
        }
    }
}
