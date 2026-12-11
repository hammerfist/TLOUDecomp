// Reconstruction of TU 1244 (0xab00b0..0xab0390, 5 functions): the save-screen fade
// (Unk_SaveFade, SaveManager +0x180).
// Reconstruction by render-45.
//
// Path UNRESOLVED: no path string (only the per-TU helper pair's assert format).
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, medium).  The file name
// stays tu_1244.cpp (src/unsorted/AGENTS.md).  The class is declared in unk/save.h; all its
// callers are in gamelib/save/savemanager.cpp.
// Render evidence: sub_0ab02f0 draws a full-screen black rectangle with the fade as alpha
// (sub_0bac140, sub_0ba6370 and the filled-rect call sub_0ac50e0 on the window context) [V].
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/startup.h"     // g_1524a70
#include "unk/process.h"     // Unk_1524a70_18, Clock
#include "unk/save.h"        // Unk_SaveFade
#include "unk/ndlib-io.h"    // g_179f820, sub_0ac50e0
#include "unk/ndlib-gui.h"   // sub_0bac140, sub_0ba6370, g_1a7bc48
#include "unk/nd-tu-statics.h"

// @func 0x00ab00b0 sym=_ZL11sub_0ab00b0PcmPKcz
// @func 0x00ab0170 sym=_ZL11sub_0ab0170PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ab00b0, sub_0ab0170)

// @func 0x00ab0290 sym=_ZN12Unk_SaveFadeC2Ev
Unk_SaveFade::Unk_SaveFade()
{
    m_value = 0.0f;
}

// @func 0x00ab02a0
// Moves the value towards `target` by twice the frame time (the delta of the timing block's
// clock +0x120) per call, never past it [V].
void Unk_SaveFade::sub_0ab02a0(float target)
{
    float dt = g_1524a70.field_18->field_120.m_deltaTime;   // +0x138 [V]
    if (target > m_value)
        m_value = target < m_value + (dt + dt) ? target : m_value + (dt + dt);
    else if (m_value > target)
        m_value = target > m_value + dt * -2.0f ? target : m_value + dt * -2.0f;
}

// @func 0x00ab02f0
// Draws a black full-screen rectangle with alpha = the value (quantised to 0..255) [V].
void Unk_SaveFade::sub_0ab02f0(Unk_WindowContext* pWin)
{
    uint32_t level = (uint32_t)(m_value * 255.0f + 0.5f);
    if (level == 0)
        return;
    sub_0bac140(pWin);
    sub_0ba6370(g_1a7bc48, pWin);
    float w = (float)g_179f820.field_08;
    float h = (float)g_179f820.field_0c;
    float alpha = (float)(uint8_t)level * (1.0f / 255.0f);
    alpha = alpha > 0.0f ? alpha : 0.0f;
    alpha = alpha < 1.0f ? alpha : 1.0f;
    sub_0ac50e0(pWin, (uint32_t)(int32_t)(alpha * 255.0f) << 24, 0.0f, 0.0f, w, h);
}
