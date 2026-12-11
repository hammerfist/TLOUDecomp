// tu_0611.cpp
//
// TU 611 (0x618a00..0x61b845, 11 functions; 6 reconstructed here).  Reconstruction by render-50.
// No source-path string; db/curated/tu_modules.csv places it in game/render/gui by neighbour
// interpolation (between TU 610 and TU 612, HUD element TUs used by hud.cpp, TU 606).
//
// The interaction-icon HUD element Unk_Hud14c7bd8 (unk/render.h).  Its update fades the icon
// records of the current HUD's HudGameState (m_records, unk/game-hud.h) in and out.  Names are
// placeholders; roles INFERRED.
//
// Not reconstructed (claims released): the draw slot 0x61b440 (993 bytes) and the draw helpers it
// reaches, 0x61a980 (1858), 0x61a400 (1403), 0x61b0d0 (868) and 0x618f30 (5319).  They read the layout
// record at LookupPointer(0x9353ed16) +0x58 far beyond the three fields used below.
#include <stddef.h>
#include <stdint.h>

#include "unk/bound-frame.h"   // BoundFrame::GetLocatorWs
#include "unk/game-hud.h"      // HudGameState, Unk_HudInteractRecord
#include "unk/process.h"       // GetProcessDeltaTime
#include "unk/render.h"        // Unk_Hud14c7bd8, g_15ffd00, sub_0af6800, sub_0af7260, g_1600110
#include "unk/script.h"        // LookupPointer
#include "unk/startup.h"       // g_156a480

// INFERRED helper (the same sequence is inlined at every use): moves cur towards target by at most
// step (step clamped to >= 0).  [V 0x618d85..0x618dcd]
static inline float Tu611_Approach(float cur, float target, float step)
{
    step = step > 0.0f ? step : 0.0f;
    const float d = target - cur;
    float move;
    if (d < 0.0f)
        move = d > -step ? d : -step;
    else
        move = d < step ? d : step;
    return cur + move;
}

// Defined below (same TU).
void sub_0618cf0(Unk_HudInteractRecord* pRec, uint32_t flags);

// @func 0x00618a00
// Element bit 0x200; note m_0c = 0 here.  [V]
Unk_Hud14c7bd8::Unk_Hud14c7bd8(const void* pDef)
{
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_40.m_words[0] = 0;
    m_40.m_words[1] = 0;
    m_40.m_index = 0xffffffffu;
    m_08 = 0x200u;
    m_0c = 0;
    m_10 = 0;
    m_14 = 0;
    m_40 = sub_0af6800(*(uint8_t* const*)((const uint8_t*)pDef + 0x58) + 8);
}

// @func 0x00618a70
// Slot +0x10.  Records 0 and 3 are paired: when record 0 is shown and both refer to the same
// interactable (m_pRec and m_id), record 3 gets flag 4 and record 0 is updated with flags 0.  Record
// 0 is shown when its icon's layout entry (layout +0x58 -> +0x168 list, next +0xf0, key +0x00) has
// +0xae set, or when no entry matches.  Then records 4, 1, 5, 2 are updated, and the group of eight
// from record 6 fades towards 0.5 / 1.0 (field_24 set / clear) for the m_1070 entries registered
// this frame and towards 0 for the rest; m_1070 is then cleared.  [V]
void Unk_Hud14c7bd8::vf_10()
{
    HudGameState* gs = g_15ffd00->m_gameState;
    bool show = gs->m_records[0].m_icon != 0;
    if (show)
    {
        const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
        const uint32_t icon = gs->m_records[0].m_icon;
        if (icon != 0)
        {
            const uint8_t* pIcons = *(const uint8_t* const*)(pLayout + 0x58);
            for (const uint8_t* pNode = *(const uint8_t* const*)(pIcons + 0x168); pNode != NULL;
                 pNode = *(const uint8_t* const*)(pNode + 0xf0))
            {
                if (*(const uint32_t*)pNode == icon)
                {
                    show = pNode[0xae] != 0;
                    break;
                }
            }
        }
    }
    Unk_HudInteractRecord* pRec0 = &gs->m_records[0];
    Unk_HudInteractRecord* pRec3 = &gs->m_records[3];
    if (show)
    {
        const bool same = pRec0->m_pRec == pRec3->m_pRec && pRec0->m_id == pRec3->m_id;
        if (pRec3->m_icon != 0)
        {
            sub_0618cf0(pRec3, same * 4 + 3);
            sub_0618cf0(pRec0, same ? 0 : 3);
        }
        else
        {
            sub_0618cf0(pRec3, same ? 7 : 3);
            sub_0618cf0(pRec0, 3);
        }
    }
    else
    {
        sub_0618cf0(pRec3, 3);
        sub_0618cf0(pRec0, 3);
    }
    sub_0618cf0(&gs->m_records[4], 3);
    sub_0618cf0(&gs->m_records[1], 3);
    sub_0618cf0(&gs->m_records[5], 3);
    sub_0618cf0(&gs->m_records[2], 3);

    uint32_t i = 0;
    if (gs->m_1070 != 0)
    {
        do
        {
            Unk_HudInteractRecord* pRec = &gs->m_records[6 + i];
            const float target = pRec->field_24 != 0 ? 0.5f : 1.0f;
            pRec->field_b4 = Tu611_Approach(pRec->field_b4, target, GetProcessDeltaTime() * 4.0f);
            ++i;
        } while (i < (uint32_t)gs->m_1070);
        if (i > 7)
        {
            gs->m_1070 = 0;
            return;
        }
    }
    for (; i < 8; ++i)
    {
        Unk_HudInteractRecord* pRec = &gs->m_records[6 + i];
        pRec->field_b4 = Tu611_Approach(pRec->field_b4, 0.0f, GetProcessDeltaTime() * 4.0f);
    }
    gs->m_1070 = 0;
}

// @func 0x00618cf0
// Fades one icon record.  A record not refreshed this frame (field_18 differs from the frame stamp)
// whose field_b0 and field_b4 are both below 0.001 is cleared.  field_b0 fades to 1 (refreshed) or
// 0 when flags is non-zero without bit 2, otherwise it jumps there; field_b8 always fades to 1.
// field_b4 fades (rate 4, or 6 with bit 2) to 0.5 / 1.0 (field_24 set / clear), or 0 when not
// refreshed, if bit 1 is set while refreshed or bit 0 while not; otherwise it jumps there.  The
// world locator computed at the end is not used (debug flag g_1600110).  [V]
void sub_0618cf0(Unk_HudInteractRecord* pRec, uint32_t flags)
{
    static const float kRate[2] = {4.0f, 6.0f};   // 0x10fc800
    if (pRec->m_icon == 0)
        return;
    const int32_t stamp = pRec->field_18;
    const int32_t now = *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
    if (stamp != now && pRec->field_b0 < 0.001f && pRec->field_b4 < 0.001f)
    {
        pRec->m_icon = 0;
        return;
    }
    const uint32_t bit2 = flags & 4;
    if (flags != 0 && bit2 == 0)
    {
        const float target = stamp == now ? 1.0f : 0.0f;
        pRec->field_b0 = Tu611_Approach(pRec->field_b0, target, GetProcessDeltaTime() * 4.0f);
    }
    else
    {
        pRec->field_b0 = stamp == now ? 1.0f : 0.0f;
    }
    pRec->field_b8 = Tu611_Approach(pRec->field_b8, 1.0f, GetProcessDeltaTime() * 5.0f);
    float shown = 1.0f;
    if (pRec->field_24 != 0)
        shown = 0.5f;
    const bool stale = stamp != now;
    if (((flags & 2) != 0 && !stale) || ((flags & 1) != 0 && stale))
    {
        const bool fast = bit2 != 0;
        const float target = stale ? 0.0f : shown;
        pRec->field_b4 = Tu611_Approach(pRec->field_b4, target, GetProcessDeltaTime() * kRate[fast]);
    }
    else
    {
        pRec->field_b4 = stale ? 0.0f : shown;
    }
    if (g_1600110 != 0 && pRec->field_2d != 0)
        pRec->m_frame.GetLocatorWs();
}

// @func 0x00618f00
// Screen position of a world point, with the same margin on both axes.  [V]
__m128 sub_0618f00(const Unk_Vec4f* pPoint, uint32_t camIndex, bool clampToEdge, float margin)
{
    Unk_NdHudScreenMarker marker;
    sub_0af7260(&marker, camIndex, pPoint, clampToEdge, margin, margin);
    return UnkR_Load(marker.m_00);
}

// @func 0x0061b840 sym=_ZN14Unk_Hud14c7bd8D0Ev
// @func 0x0061b830 sym=_ZN14Unk_Hud14c7bd8D2Ev
Unk_Hud14c7bd8::~Unk_Hud14c7bd8()
{
}
