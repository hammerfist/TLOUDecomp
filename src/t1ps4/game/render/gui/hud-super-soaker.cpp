// hud-super-soaker.cpp
//
// TU 609 (0x615d40..0x616d98, 14 functions; all reconstructed here).  Reconstruction by render-44.
// Original path (assert file string, Draw):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud-super-soaker.cpp
//
// A HUD element (Unk_HudSuperSoaker, unk/render.h render-44 section; one instance at
// g_15ff120 +0x5b8) set by three script natives and drawn by Draw (vf_18):
//   * hud-set-howl-level (level)          mode 2: one meter (data +0x740) filled to the level
//   * hud-set-soak-levels (a, b)          mode 0: two meters (+0x7d8, +0x870); the frame a level
//                                         crosses its meter's threshold (or changes) is stamped
//                                         and drives a cosine pulse of the fill colour
//   * hud-set-soak-versus-score (r0..r2) mode 1: three round names (text db "common") with an
//                                         icon each
// Each native then calls Unk_NdHud::sub_0af4740(0x80000000) on the HUD.  Layout data comes from
// LookupPointerInModule(0x9353ed16, 0x863652c5) ('dcVersus' in the assert text [N]).
//
// Names with image evidence: Draw (assert function string), m_cipherRoundIds / m_count /
// kNumVersusRounds (assert text), the three native names (registration strings).  Class, field
// and meter roles are INFERRED.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"          // RECON_ASSERT
#include "unk/game-net.h"        // g_15ff120 (the game HUD)
#include "unk/gamelib-script.h"  // ScriptArgIterator, g_1520714, RECON_REGISTER_NATIVE
#include "unk/ndlib-io.h"        // g_179f820 (display size)
#include "unk/render.h"          // Unk_HudSuperSoaker, Unk_NdHud, HUD quad / text functions
#include "unk/script.h"          // LookupPointerInModule, Unk_ScriptNativeRecord
#include "unk/startup.h"         // g_156a480
#include "unk/text.h"            // sub_0be50f0, g_1a89460

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud-super-soaker.cpp";

static const int32_t kSsNever = (int32_t)0xc0000000;   // "no frame" stamp [V]

// Text drawn next to a meter: a text box, its text id ("common" db) and an offset [V 0x6168de].
struct Unk_SoakText
{
    Unk_NdHudTextBox m_box;    // +0x00
    uint32_t         m_30;     // +0x30 text id; 0 = none
    Unk_HudVec2      m_34;     // +0x34 added to the meter position
};

// Meter record of the layout data, 0x98 bytes (three of them, 0x98 apart) [V 0x616290].
struct Unk_SoakMeter
{
    bool                m_00;   // +0x00 vertical: index 1 (y) instead of 0 (x), flipped texcoords
    uint8_t             pad_01[3];
    Unk_HudVec2         m_04;   // +0x04 position (copied by Draw)
    Unk_HudVec2         m_0c;   // +0x0c size
    uint32_t            m_14;   // +0x14 background texture id
    uint32_t            m_18;   // +0x18 fill texture id
    uint32_t            m_1c;   // +0x1c marker texture id
    Unk_HudVec2         m_20;   // +0x20 marker size
    Unk_Vec4f           m_28;   // +0x28 background / marker colour
    Unk_Vec4f           m_38;   // +0x38 fill colour at or below the threshold
    Unk_Vec4f           m_48;   // +0x48 pulse colour at or below the threshold
    Unk_Vec4f           m_58;   // +0x58 fill colour above the threshold
    Unk_Vec4f           m_68;   // +0x68 pulse colour above the threshold
    float               m_78;   // +0x78 threshold
    float               m_7c;   // +0x7c pulse length in seconds (* 300 ticks)
    int32_t             m_80;   // +0x80 pulse below the threshold when > 0
    float               m_84;   // +0x84 pulse above the threshold when > 0
    const Unk_SoakText* m_88;   // +0x88 may be NULL
    const Unk_SoakText* m_90;   // +0x90 may be NULL
};

// 'm_cipherRoundIds' [N]: count and text ids of the versus rounds.
struct Unk_SoakIdList
{
    int32_t         m_count;   // +0x00 [N] kNumVersusRounds = 3
    uint8_t         pad_04[4];
    const uint32_t* m_ids;     // +0x08
};

// The layout data ('dcVersus' [N]); only the fields read here.  File-local: no other TU reads it.
struct Unk_SoakDc
{
    uint8_t               pad_000[0x740];
    Unk_SoakMeter         m_740;              // +0x740 howl meter
    Unk_SoakMeter         m_7d8;              // +0x7d8 soak meter A
    Unk_SoakMeter         m_870;              // +0x870 soak meter B
    Unk_HudVec2           m_908;              // +0x908 versus: position of the first round
    Unk_HudVec2           m_910;              // +0x910 versus: icon size
    Unk_Vec4f             m_918;              // +0x918 versus: icon colour
    int32_t               m_928[3];           // +0x928 versus: icon texture ids
    Unk_NdHudTextBox      m_934;              // +0x934 versus: round name text box
    Unk_HudVec2           m_964;              // +0x964 versus: text offset
    uint8_t               pad_96c[4];
    const Unk_SoakIdList* m_cipherRoundIds;   // +0x970 [N]
};
static_assert(offsetof(Unk_SoakDc, m_908) == 0x908, "m_908");
static_assert(offsetof(Unk_SoakDc, m_cipherRoundIds) == 0x970, "m_970");
static_assert(offsetof(Unk_HudSuperSoaker, m_1c) == 0x1c, "m_1c");
static_assert(offsetof(Unk_HudSuperSoaker, m_60) == 0x60, "m_60");
static_assert(sizeof(Unk_HudSuperSoaker) == 0x70, "size (operator new(0x70) in hud.cpp)");

static inline Unk_Vec4f Ss_Mul(const Unk_Vec4f& a, const Unk_Vec4f& b)
{
    Unk_Vec4f r;
    for (int i = 0; i < 4; i++)
        r.m[i] = a.m[i] * b.m[i];
    return r;
}
static inline Unk_Vec4f Ss_Scale(float s, const Unk_Vec4f& a)
{
    Unk_Vec4f r;
    for (int i = 0; i < 4; i++)
        r.m[i] = s * a.m[i];
    return r;
}
static inline Unk_Vec4f Ss_Add(const Unk_Vec4f& a, const Unk_Vec4f& b)
{
    Unk_Vec4f r;
    for (int i = 0; i < 4; i++)
        r.m[i] = a.m[i] + b.m[i];
    return r;
}
static inline Unk_HudVec2 Ss_Add2(const Unk_HudVec2& a, const Unk_HudVec2& b)
{
    Unk_HudVec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}
static inline float& Ss_At(Unk_HudVec2& v, uint32_t i) { return (&v.x)[i]; }

// A quad state on the stack: the batch, a cleared word and no textures [V 0x6162b4..0x6162ea].
static inline void Ss_InitQuadState(Unk_HudQuadState* pState, void* pBatch)
{
    pState->m_batch = pBatch;
    *(uint64_t*)pState->pad_08 = 0;
    sub_0af8800(&pState->m_textures, NULL, NULL, NULL, NULL);
}

// One textured quad from p0 to p1 in a single colour (the second colour white).
static inline void Ss_DrawQuad(Unk_HudQuadState* pState, uint32_t texId, const Unk_HudVec2* p0,
                               const Unk_HudVec2* p1, const Unk_Vec4f* pColor,
                               const Unk_HudVec2* uv0, const Unk_HudVec2* uv1)
{
    const Unk_HudTexRef ref = sub_0af54e0(texId, 0);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, p0, p1, pColor, pColor, uv0, uv1, &white);
    sub_0af9630(pState, ref, &quad);
}

// @func 0x00615d40
void Unk_HudSuperSoaker::vf_10()
{
}

// @func 0x00616290
// Draws one meter: background, fill (fraction 'fill' of the size along x, or y when vertical,
// growing from the far end), a marker at the fill's edge and up to two texts.  The fill colour
// pulses (0.5 - 0.5 cos) for m_7c seconds after *pStart.
static void sub_0616290(void* pBatch, const Unk_SoakMeter* m, const Unk_Vec4f* pColor,
                        const Unk_HudVec2* pPos, const int32_t* pNow, const int32_t* pStart, float fill)
{
    Unk_HudQuadState state;
    Ss_InitQuadState(&state, pBatch);
    const uint32_t v = m->m_00;
    Unk_HudVec2 uv1;
    uv1.x = 1.0f;
    uv1.y = 1.0f;
    Unk_HudVec2 uv0;
    uv0.x = 0.0f;
    uv0.y = 0.0f;
    const Unk_Vec4f color = Ss_Mul(*pColor, m->m_28);
    Unk_HudVec2 size = m->m_0c;
    if (v)
    {
        uv1.x = 1.0f;
        uv1.y = 0.2f;
        uv0.x = 0.0f;
        uv0.y = 0.8f;
        size.x = m->m_0c.y;
        size.y = m->m_0c.x;
        const Unk_HudVec2 end = Ss_Add2(*pPos, size);
        Ss_DrawQuad(&state, m->m_14, &end, pPos, &color, &uv0, &uv1);   // corners swapped [V 0x61639e]
    }
    else
    {
        const Unk_HudVec2 end = Ss_Add2(*pPos, size);
        Ss_DrawQuad(&state, m->m_14, pPos, &end, &color, &uv0, &uv1);
    }

    Unk_HudVec2 fillSize = size;
    Ss_At(fillSize, v) = fill * Ss_At(fillSize, v);
    Unk_HudVec2 fillPos = *pPos;
    if (m->m_00)
        Ss_At(fillPos, v) = Ss_At(size, v) - Ss_At(fillSize, v) + Ss_At(fillPos, v);

    Unk_Vec4f fillColor;
    if (m->m_78 >= fill)
    {
        fillColor = Ss_Mul(*pColor, m->m_38);
        const int32_t period = (int32_t)(m->m_7c * 300.0f);
        if (*pNow < period + *pStart && m->m_80 > 0)
        {
            const float t = (float)(*pNow - *pStart) / (float)period;
            const float w = 0.5f - cosf((1.0f - t) * 2.0f * 3.14159274f) * 0.5f;
            fillColor = Ss_Add(Ss_Scale(w, fillColor), Ss_Mul(Ss_Scale(1.0f - w, m->m_48), *pColor));
        }
    }
    else
    {
        fillColor = Ss_Mul(*pColor, m->m_58);
        if (m->m_84 > 0.0f)
        {
            const int32_t period = (int32_t)(m->m_7c * 300.0f);
            const float t = (float)(*pNow - *pStart) / (float)period;
            const float w = 0.5f - cosf((1.0f - t) * 2.0f * 3.14159274f) * 0.5f;
            fillColor = Ss_Add(Ss_Scale(w, fillColor), Ss_Mul(Ss_Scale(1.0f - w, m->m_68), *pColor));
        }
    }
    // (_FSin is called with esi = 0 as well [V 0x61658a]; compat/math.h's cosf passes two arguments.)
    {
        const Unk_HudVec2 end = Ss_Add2(fillPos, fillSize);
        Ss_DrawQuad(&state, m->m_18, &fillPos, &end, &fillColor, &uv0, &uv1);
    }

    // Marker centred on the edge of the fill; for an empty meter pushed past the start.
    Unk_HudVec2 markSize = m->m_20;
    if (m->m_00)
    {
        markSize.x = m->m_20.y;
        markSize.y = m->m_20.x;
    }
    Unk_HudVec2 markPos = fillPos;
    const float half = Ss_At(markSize, v) * 0.5f;
    if (m->m_00)
    {
        Ss_At(markPos, v) = Ss_At(markPos, v) - half;
        if (fill == 0.0f)
            Ss_At(markPos, v) = Ss_At(markPos, v) - half;
    }
    else
    {
        Ss_At(markPos, v) = Ss_At(markPos, v) + Ss_At(fillSize, v) - half;
        if (fill == 0.0f)
            Ss_At(markPos, v) = half + Ss_At(markPos, v);
    }
    {
        const Unk_HudVec2 end = Ss_Add2(markPos, markSize);
        Ss_DrawQuad(&state, m->m_1c, &markPos, &end, &color, &uv0, &uv1);
    }

    // The text is passed as the format string [V 0x616932].
    const Unk_SoakText* pText = m->m_88;
    if (pText && pText->m_30)
    {
        const Unk_HudVec2 pos = Ss_Add2(*pPos, pText->m_34);
        sub_0af48c0(pBatch == NULL, &pText->m_box, &pos, pColor->m[3], sub_0be50f0(&g_1a89460, pText->m_30));
    }
    pText = m->m_90;
    if (pText && pText->m_30)
    {
        const Unk_HudVec2 pos = Ss_Add2(*pPos, pText->m_34);
        sub_0af48c0(pBatch == NULL, &pText->m_box, &pos, pColor->m[3], sub_0be50f0(&g_1a89460, pText->m_30));
    }
}

// @func 0x00615d50
// Draw [N assert function].
void Unk_HudSuperSoaker::vf_18(void* pBatch)
{
    const Unk_SoakDc* pDc = (const Unk_SoakDc*)LookupPointerInModule(0x9353ed16, 0x863652c5);
    const float alpha = g_1526220;
    const int32_t now = *(const int32_t*)((const U8*)g_156a480 + 0xa0);   // frame counter [I]
    const Unk_Vec4f color = {{1.0f, 1.0f, 1.0f, alpha}};

    if (m_40 == 2)
    {
        Unk_HudVec2 pos = pDc->m_740.m_04;
        const int32_t frame = now;
        const int32_t start = m_58;
        sub_0616290(pBatch, &pDc->m_740, &color, &pos, &frame, &start, m_44);
    }

    if (m_40 == 1)
    {
        const int32_t icons[3] = { pDc->m_928[0], pDc->m_928[1], pDc->m_928[2] };
        const float width = (float)g_179f820.field_08;
        Unk_HudVec2 pos[3];
        pos[0] = pDc->m_908;
        pos[2] = pDc->m_908;
        pos[2].x = width - pDc->m_908.x - pDc->m_910.x;
        pos[1].x = (pos[2].x - pDc->m_908.x) * 0.5f + pDc->m_908.x;
        pos[1].y = pDc->m_908.y;
        RECON_ASSERT(pDc->m_cipherRoundIds->m_count == 3,
                     "dcVersus.m_cipherRoundIds->m_count == kNumVersusRounds", s_file, "Draw", 0xe1);
        for (int i = 0; i < 3; i++)
        {
            const uint32_t textId = pDc->m_cipherRoundIds->m_ids[i];
            const int32_t icon = icons[m_60[i]];
            Unk_HudQuadState state;
            Ss_InitQuadState(&state, pBatch);
            const Unk_HudVec2 textPos = Ss_Add2(pos[i], pDc->m_964);
            sub_0af48c0(pBatch == NULL, &pDc->m_934, &textPos, alpha, sub_0be50f0(&g_1a89460, textId));
            if (icon != 0)
            {
                const Unk_HudVec2 iconSize = pDc->m_910;
                const Unk_Vec4f iconColor = Ss_Mul(color, pDc->m_918);
                const Unk_HudVec2 end = Ss_Add2(pos[i], iconSize);
                Unk_HudVec2 uv0;
                uv0.x = 0.0f;
                uv0.y = 0.0f;
                Unk_HudVec2 uv1;
                uv1.x = 1.0f;
                uv1.y = 1.0f;
                Ss_DrawQuad(&state, (uint32_t)icon, &pos[i], &end, &iconColor, &uv0, &uv1);
            }
        }
    }
    else if (m_40 == 0)
    {
        // Stamp the frame a level rises above its threshold, or changes while not stamped.
        const float thrA = pDc->m_7d8.m_78;
        if (m_48 > thrA)
        {
            if (thrA >= m_4c)
                m_58 = now;
        }
        else if (m_48 != m_4c && m_58 == kSsNever)
            m_58 = now;
        const float thrB = pDc->m_870.m_78;
        if (m_50 > thrB)
        {
            if (thrB >= m_54)
                m_5c = now;
        }
        else if (m_50 != m_54 && m_5c == kSsNever)
            m_5c = now;

        {
            Unk_HudVec2 pos = pDc->m_7d8.m_04;
            const int32_t frame = now;
            const int32_t start = m_58;
            sub_0616290(pBatch, &pDc->m_7d8, &color, &pos, &frame, &start, m_48);
        }
        {
            Unk_HudVec2 pos = pDc->m_870.m_04;
            const int32_t frame = now;
            const int32_t start = m_5c;
            sub_0616290(pBatch, &pDc->m_870, &color, &pos, &frame, &start, m_50);
        }

        // At or below the threshold the stamp expires after the pulse.
        if (pDc->m_7d8.m_78 >= m_48 && now > (int32_t)(pDc->m_7d8.m_7c * 300.0f) + m_58)
            m_58 = kSsNever;
        if (pDc->m_870.m_78 >= m_50 && now > (int32_t)(pDc->m_870.m_7c * 300.0f) + m_5c)
            m_5c = kSsNever;
    }

    if (m_40 != 0)
    {
        m_58 = kSsNever;
        m_5c = kSsNever;
    }
}

// @func 0x006169e0
void Unk_HudSuperSoaker::vf_30(void* p)
{
    (void)p;
}

// @func 0x006169f0
// The base members are written here (Unk_NdHudElement declares no constructor); m_18 is not.
Unk_HudSuperSoaker::Unk_HudSuperSoaker()
{
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_08 = 0x80000000u;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    m_40 = -1;
    m_44 = 0.0f;
    m_48 = 0.0f;
    m_4c = 0.0f;
    m_50 = 0.0f;
    m_54 = 0.0f;
    m_58 = kSsNever;
    m_5c = kSsNever;
    m_60[2] = 0;
    m_60[0] = 0;
    m_60[1] = 0;
}

// @func 0x00616a60
void Unk_HudSuperSoaker::sub_0616a60(float a, float b)
{
    m_40 = 0;
    m_4c = m_48;
    m_54 = m_50;
    m_48 = a;
    m_50 = b;
}

// @func 0x00616a80
void Unk_HudSuperSoaker::sub_0616a80(const int32_t* pIcons)
{
    m_40 = 1;
    m_60[0] = ((uint32_t)pIcons[0] < 3) ? pIcons[0] : 0;
    m_60[1] = ((uint32_t)pIcons[1] < 3) ? pIcons[1] : 0;
    m_60[2] = ((uint32_t)pIcons[2] < 3) ? pIcons[2] : 0;
}

// @func 0x00616ab0
void Unk_HudSuperSoaker::sub_0616ab0(float level)
{
    m_40 = 2;
    m_44 = level;
}

static inline Unk_HudSuperSoaker* Ss_Element()
{
    return *(Unk_HudSuperSoaker**)(g_15ff120 + 0x5b8);
}

// @func 0x00616ac0
// Native hud-set-howl-level (level).  The element pointer is not checked for NULL here, unlike
// the other two natives (original code).
static Unk_ScriptValue sub_0616ac0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    const float level = it.NextFloat(-1.0f, g_1520714);
    Ss_Element()->sub_0616ab0(level);
    ((Unk_NdHud*)g_15ff120)->sub_0af4740(0x80000000u);
    Unk_ScriptValue r;
    r.m_u64 = 0;
    return r;
}

// @func 0x00616b40
// Native hud-set-soak-levels (a, b): both levels must be >= 0.
static Unk_ScriptValue sub_0616b40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    const float a = it.NextFloat(-1.0f, g_1520714);
    const float b = it.NextFloat(-1.0f, g_1520714);
    if (a >= 0.0f && b >= 0.0f)
    {
        Unk_HudSuperSoaker* const p = Ss_Element();
        if (p)
        {
            p->sub_0616a60(a, b);
            ((Unk_NdHud*)g_15ff120)->sub_0af4740(0x80000000u);
        }
    }
    Unk_ScriptValue r;
    r.m_u64 = 0;
    return r;
}

// @func 0x00616c10
// Native hud-set-soak-versus-score (r0, r1, r2): nothing unless r0 > 0.
static Unk_ScriptValue sub_0616c10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    int32_t icons[3];
    icons[0] = it.sub_08119f0(0, g_1520714);
    icons[1] = it.sub_08119f0(0, g_1520714);
    icons[2] = it.sub_08119f0(0, g_1520714);
    if (icons[0] > 0)
    {
        Unk_HudSuperSoaker* const p = Ss_Element();
        if (p)
        {
            p->sub_0616a80(icons);
            ((Unk_NdHud*)g_15ff120)->sub_0af4740(0x80000000u);
        }
    }
    Unk_ScriptValue r;
    r.m_u64 = 0;
    return r;
}

// @func 0x00616ce0
// Empty: the original base destructor was inline (here it is declared out of line in render.h,
// so this compiles to a call of 0xaf7d20, itself empty).
Unk_HudSuperSoaker::~Unk_HudSuperSoaker()
{
}
// @func 0x00616cf0 sym=_ZN18Unk_HudSuperSoakerD0Ev

Unk_ScriptNativeRecord g_16000c8;   // "hud-set-howl-level"
Unk_ScriptNativeRecord g_16000e0;   // "hud-set-soak-levels"
Unk_ScriptNativeRecord g_16000f8;   // "hud-set-soak-versus-score"

// @func 0x00616d00 sym=_GLOBAL__sub_I_hud_super_soaker.cpp
// Static initialiser: the three natives.
static void RegisterNatives()
{
    RECON_REGISTER_NATIVE(g_16000c8, "hud-set-howl-level", sub_0616ac0);
    RECON_REGISTER_NATIVE(g_16000e0, "hud-set-soak-levels", sub_0616b40);
    RECON_REGISTER_NATIVE(g_16000f8, "hud-set-soak-versus-score", sub_0616c10);
}
static struct Unk_Init609 { Unk_Init609() { RegisterNatives(); } } s_init609;
