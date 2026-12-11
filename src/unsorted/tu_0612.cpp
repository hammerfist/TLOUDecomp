// tu_0612.cpp
//
// TU 612 (0x61b850..0x61bc55, 5 functions; all reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (it sits between the HUD TUs 611 and 613, after hud.cpp, TU 606).
//
// One HUD element, Unk_Hud14c7c30 (unk/render.h): its element bit 0x800000 is the one hud.cpp's
// sub_0612c20 raises when it appends a world point and a value to HudGameState (+0x11e0 / +0x1220);
// the draw slot draws two quads at the screen projection of each point.  Names are placeholders;
// roles INFERRED.
#include <stddef.h>
#include <stdint.h>

#include "unk/game-hud.h"   // HudGameState
#include "unk/render.h"     // Unk_Hud14c7c30, HUD quad functions, g_15ffd00, g_1526220
#include "unk/script.h"     // LookupPointerInModule
#include "unk/startup.h"    // g_156a480

// Layout record read here: LookupPointerInModule(0x9353ed16, 0x863652c5), offsets [V 0x61b8d2..].
static inline const uint8_t* Tu612_Layout()
{
    return (const uint8_t*)LookupPointerInModule(0x9353ed16, 0x863652c5);
}

// @func 0x0061b850
void Unk_Hud14c7c30::vf_10()
{
}

// @func 0x0061b860
// For each point: project it (sub_0af7260, margins 96 / 54), then
//   * layout +0x6f0: a colour rectangle (layout +0x700, all four of w, h, x, y scaled by the
//     projection scale m_38) at layout +0x6c8 + the screen position, colour (1, 1, 1, g_1526220)
//     times layout +0x720;
//   * layout +0x6d0 with the parameter vector (2 pi * value - pi, seconds, 0, 0): a rectangle
//     (layout +0x6e0, w, h, x, y scaled the same way) at the same place, colour (1, 1, 1, g_1526220).
// Only the first 16 bytes of the second rectangle are set; its uv corners are not written.  [V]
void Unk_Hud14c7c30::vf_18(void* pBatch)
{
    HudGameState* gs = g_15ffd00->m_gameState;
    const uint8_t* pLayout = Tu612_Layout();
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    for (uint32_t i = 0; i < (uint32_t)gs->m_11d8; ++i)
    {
        Unk_NdHudScreenMarker marker;
        sub_0af7260(&marker, 0, &gs->m_11e0[i], true, 96.0f, 54.0f);
        Unk_Vec4f color = {{1.0f, 1.0f, 1.0f, g_1526220}};
        if (sub_0af9d10(&state, (void*)(pLayout + 0x6f0), NULL))
        {
            Unk_HudColorRect rect = *(const Unk_HudColorRect*)(pLayout + 0x700);
            rect.m_w *= marker.m_38;
            rect.m_h *= marker.m_38;
            rect.m_x *= marker.m_38;
            rect.m_y *= marker.m_38;
            const Unk_HudVec2* pBase = (const Unk_HudVec2*)(pLayout + 0x6c8);
            Unk_HudVec2 offset = {pBase->x + marker.m_00.m[0], pBase->y + marker.m_00.m[1]};
            const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pLayout + 0x720);
            Unk_Vec4f color0 = {{color.m[0] * pTint->m[0], color.m[1] * pTint->m[1], color.m[2] * pTint->m[2],
                                 color.m[3] * pTint->m[3]}};
            Unk_HudVec2 uv0 = {0.0f, 0.0f};
            Unk_HudVec2 uv1 = {1.0f, 1.0f};
            Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8320(&quad, &rect, &offset, &color0, &uv0, &uv1, &color1);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
        const float seconds = (float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f;
        Unk_Vec4f param = {{6.2831855f * gs->m_1220[i] + -3.1415927f, seconds, 0.0f, 0.0f}};
        if (sub_0af9d10(&state, (void*)(pLayout + 0x6d0), &param))
        {
            const float* pSrc = (const float*)(pLayout + 0x6e0);
            Unk_HudRect rect;
            rect.m_w = pSrc[0] * marker.m_38;
            rect.m_h = pSrc[1] * marker.m_38;
            rect.m_x = pSrc[2] * marker.m_38;
            rect.m_y = pSrc[3] * marker.m_38;
            const Unk_HudVec2* pBase = (const Unk_HudVec2*)(pLayout + 0x6c8);
            Unk_HudVec2 offset = {pBase->x + marker.m_00.m[0], pBase->y + marker.m_00.m[1]};
            Unk_HudVec2 uv0 = {0.0f, 0.0f};
            Unk_HudVec2 uv1 = {1.0f, 1.0f};
            Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8210(&quad, &rect, &offset, &color, &uv0, &uv1, &color1);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }
}

// @func 0x0061bc10
// Element bit 0x800000; the base members are written here.  [V]
Unk_Hud14c7c30::Unk_Hud14c7c30()
{
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_08 = 0x00800000u;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
}

// @func 0x0061bc50 sym=_ZN14Unk_Hud14c7c30D0Ev
// @func 0x0061bc40 sym=_ZN14Unk_Hud14c7c30D2Ev
Unk_Hud14c7c30::~Unk_Hud14c7c30()
{
}
