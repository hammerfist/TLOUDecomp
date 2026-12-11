// hud-super-soaker.cpp
//
// TU 609 (0x615d40..0x616d98, 14 functions).  Reconstruction by o55-ghud-1.
// Original path (assert file string in Draw, 0x615f27):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud-super-soaker.cpp
//
// One HUD element (vtable 0x14c7b28, 0x70 bytes, created by hud.cpp 0x612341 and kept at
// g_15ff120 +0x5b8) with three display modes set by three script natives:
//   0 "hud-set-soak-levels"       two bars (bar 1 and 2 of the settings), flashing on change
//   1 "hud-set-soak-versus-score" three round icons with a text id each (versus)
//   2 "hud-set-howl-level"        one bar (bar 0)
// Layout and colours come from a DC settings block (LookupPointerInModule(0x9353ed16,
// 0x863652c5)).  Names: Draw [N assert function name], m_cipherRoundIds and kNumVersusRounds
// [N assert text]; the class and field names are placeholders (Unk_HudSuperSoaker INFERRED
// from the file name, as Unk_OffscreenIndicator is).
//
// Byte matching (clang 3.8.1): Draw, sub_0616290 and the constructor differ only in
// allocation / store merging, except two known source-side differences:
//   * the image calls _FSin(x, 1) with a third zero argument (`xor esi, esi`, also at every
//     other _FSin call site); compat/math.h declares two parameters.  UNRESOLVED there.
//   * the image adds 2-float positions as one vector (vmovq + vaddps); Unk_HudVec2 adds per
//     component here.
#include <math.h>
#include <stdint.h>

#include "unk/assert.h"          // RECON_ASSERT
#include "unk/gamelib-script.h"  // ScriptArgIterator, Unk_SV, RECON_REGISTER_NATIVE, g_1520714
#include "unk/render.h"          // Unk_NdHudElement, Unk_HudQuad*, sub_0af8000 / 0af9630 / 0af54e0 / 0af48c0
#include "unk/text.h"            // sub_0be50f0, g_1a89460
#include "unk/ndlib-io.h"        // g_179f820
#include "unk/startup.h"         // g_156a480
#include "unk/game-net.h"        // g_15ff120

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

#define HUD_SUPER_SOAKER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud-super-soaker.cpp"

// ---------------------------------------------------------------------------
// DC settings (file-local overlay: only this TU reads the block).  Offsets [V] from Draw and
// DrawBar; roles INFERRED.
// ---------------------------------------------------------------------------
struct Unk_SoakerLabel
{
    Unk_HudTextStyle m_style;    // +0x00 passed to sub_0af48c0
    StringId32       m_textId;   // +0x30 [V] "common" text id; 0 = no label
    Unk_HudVec2      m_offset;   // +0x34 [V] added to the bar position
};

struct Unk_SoakerBar             // 0x98 bytes [V: three at +0x740, +0x7d8, +0x870]
{
    U8               m_axis;          // +0x00 [V] 0: horizontal, 1: vertical (index into x/y)
    U8               pad_01[3];
    Unk_HudVec2      m_pos;           // +0x04 [V]
    Unk_HudVec2      m_size;          // +0x0c [V]
    U32              m_bgTex;         // +0x14 [V] background texture id
    U32              m_fillTex;       // +0x18 [V] fill texture id
    U32              m_markerTex;     // +0x1c [V] marker texture id
    Unk_HudVec2      m_markerSize;    // +0x20 [V]
    Unk_Vec4f        m_color;         // +0x28 [V] background / marker colour
    Unk_Vec4f        m_fillLow;       // +0x38 [V] fill colour when value <= m_threshold
    Unk_Vec4f        m_flashLow;      // +0x48 [V] blended into m_fillLow
    Unk_Vec4f        m_fillHigh;      // +0x58 [V] fill colour when value > m_threshold
    Unk_Vec4f        m_flashHigh;     // +0x68 [V] blended into m_fillHigh
    float            m_threshold;     // +0x78 [V]
    float            m_flashTime;     // +0x7c [V] multiplied by 300 into frames [I]
    I32              m_flashLowOn;    // +0x80 [V] > 0 enables the low flash
    float            m_flashHighOn;   // +0x84 [V] > 0 enables the high flash
    const Unk_SoakerLabel* m_label0;  // +0x88 [V]
    const Unk_SoakerLabel* m_label1;  // +0x90 [V]
};

struct Unk_SoakerIdArray
{
    I32        m_count;   // +0x00 [V]
    U32        pad_04;
    const U32* m_data;    // +0x08 [V]
};

struct Unk_SoakerSettings
{
    U8                       pad_000[0x740];
    Unk_SoakerBar            m_bars[3];          // +0x740 [V]
    // dcVersus [N assert text], +0x908:
    Unk_HudVec2              m_versusPos;        // +0x908 [V]
    Unk_HudVec2              m_versusSize;       // +0x910 [V]
    Unk_Vec4f                m_versusColor;      // +0x918 [V]
    U32                      m_versusTex[3];     // +0x928 [V] icon per score state
    Unk_HudTextStyle         m_versusStyle;      // +0x934 [V]
    Unk_HudVec2              m_versusTextOffset; // +0x964 [V]
    U32                      pad_96c;
    const Unk_SoakerIdArray* m_cipherRoundIds;   // +0x970 [V][N]
};

enum { kNumVersusRounds = 3 };   // [N assert text] value from the compare (0x615f11)
static const I32 kNoFrame = (I32)0xc0000000;   // [V] "no flash" frame

// ---------------------------------------------------------------------------
// The element (file-local overlay: other TUs only construct it, hud.cpp 0x612347).
// ---------------------------------------------------------------------------
struct Unk_SoakLevel
{
    float m_cur;    // [V] value set by the native
    float m_prev;   // [V] value before it
};

class Unk_HudSuperSoaker : public Unk_NdHudElement
{
public:
    Unk_HudSuperSoaker();
    virtual ~Unk_HudSuperSoaker();
    virtual void vf_10();
    virtual void Draw(void* pBatch);
    virtual void vf_30();

    void SetSoakLevels(float a, float b);
    void SetVersusScore(const I32* scores);
    void SetHowlLevel(float level);

    I32           m_mode;          // +0x40 [V] -1 none, 0 soak levels, 1 versus score, 2 howl
    float         m_howl;          // +0x44 [V]
    Unk_SoakLevel m_levels[2];     // +0x48 [V]
    I32           m_flashStart[2]; // +0x58 [V] frame the flash started, kNoFrame when none
    I32           m_scores[3];     // +0x60 [V] index into m_versusTex (0..2)
};

static inline I32 Unk_FrameNumber()
{
    return UNK_AT(I32, g_156a480, 0xa0);   // [V] g_156a480->+0xa0
}

// Fresh quad state for `pBatch` (no textures) [V 0x615f90..0x615fa5].
static inline void Unk_InitQuadState(Unk_HudQuadState* pState, void* pBatch)
{
    pState->m_batch = pBatch;
    UNK_AT(U64, pState, 8) = 0;
    sub_0af8800(&pState->m_textures, NULL, NULL, NULL, NULL);
}

static inline Unk_Vec4f Unk_Mul(const Unk_Vec4f& a, const Unk_Vec4f& b)
{
    Unk_Vec4f r;
    UnkR_Store(r, _mm_mul_ps(UnkR_Load(a), UnkR_Load(b)));
    return r;
}

static inline Unk_HudVec2 Unk_Add(const Unk_HudVec2& a, const Unk_HudVec2& b)
{
    Unk_HudVec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

void sub_0616290(void* pBatch, const Unk_SoakerBar* pBar, const Unk_Vec4f* pColor,
                        const Unk_HudVec2* pPos, const I32* pNow, const I32* pStart, float value);

// @func 0x00615d40 sym=_ZN18Unk_HudSuperSoaker5vf_10Ev
// Empty (vtable slot 2).  INFERRED: no parameters.
void Unk_HudSuperSoaker::vf_10()
{
}

// @func 0x00615d50 sym=_ZN18Unk_HudSuperSoaker4DrawEPv
// Name: 'Draw' [string-evidence: assert function name].  Vtable slot 3.
void Unk_HudSuperSoaker::Draw(void* pBatch)
{
    const Unk_SoakerSettings* s =
        (const Unk_SoakerSettings*)LookupPointerInModule(0x9353ed16, 0x863652c5);
    const float alpha = g_1526220;
    const I32 now = Unk_FrameNumber();
    Unk_Vec4f color;
    color.m[0] = 1.0f;
    color.m[1] = 1.0f;
    color.m[2] = 1.0f;
    color.m[3] = alpha;

    if (m_mode == 2) {
        Unk_HudVec2 pos = s->m_bars[0].m_pos;
        I32 t = now;
        I32 start = m_flashStart[0];
        sub_0616290(pBatch, &s->m_bars[0], &color, &pos, &t, &start, m_howl);
    }

    if (m_mode == 1) {
        U32 tex[3];
        tex[0] = s->m_versusTex[0];
        tex[1] = s->m_versusTex[1];
        tex[2] = s->m_versusTex[2];
        // Left, centre and right slots across the display width.
        Unk_HudVec2 pts[3];
        pts[0] = s->m_versusPos;
        pts[2] = s->m_versusPos;
        pts[2].x = (float)g_179f820.field_08 - s->m_versusPos.x - s->m_versusSize.x;
        pts[1].x = (pts[2].x - s->m_versusPos.x) * 0.5f + s->m_versusPos.x;
        pts[1].y = s->m_versusPos.y;
        RECON_ASSERT(s->m_cipherRoundIds->m_count == kNumVersusRounds,
                     "dcVersus.m_cipherRoundIds->m_count == kNumVersusRounds",
                     HUD_SUPER_SOAKER_FILE, "Draw", 0xe1);
        for (U32 i = 0; i < kNumVersusRounds; i++) {
            StringId32 textId = s->m_cipherRoundIds->m_data[i];
            U32 texId = tex[m_scores[i]];
            Unk_HudQuadState state;
            Unk_InitQuadState(&state, pBatch);
            Unk_HudVec2 textPos = Unk_Add(pts[i], s->m_versusTextOffset);
            sub_0af48c0(pBatch == NULL, &s->m_versusStyle, &textPos,
                        sub_0be50f0(&g_1a89460, textId), alpha);
            if (texId != 0) {
                Unk_HudVec2 size = s->m_versusSize;
                Unk_Vec4f c = Unk_Mul(color, s->m_versusColor);
                Unk_HudTexRef ref = sub_0af54e0(texId, 0);
                Unk_HudVec2 uv0;
                uv0.x = 0.0f;
                uv0.y = 0.0f;
                Unk_HudVec2 uv1;
                uv1.x = 1.0f;
                uv1.y = 1.0f;
                Unk_Vec4f white;
                white.m[0] = 1.0f;
                white.m[1] = 1.0f;
                white.m[2] = 1.0f;
                white.m[3] = 1.0f;
                Unk_HudVec2 p1 = Unk_Add(pts[i], size);
                Unk_HudQuad quad;
                sub_0af8000(&quad, &pts[i], &p1, &c, &c, &uv0, &uv1, &white);
                sub_0af9630(&state, ref, &quad);
            }
        }
    } else if (m_mode == 0) {
        // A level change starts a flash: crossing above the threshold, or any change while
        // below it when no flash is running.
        const Unk_SoakerBar& b1 = s->m_bars[1];
        if (m_levels[0].m_cur > b1.m_threshold) {
            if (b1.m_threshold >= m_levels[0].m_prev)
                m_flashStart[0] = now;
        } else if (m_levels[0].m_cur != m_levels[0].m_prev && m_flashStart[0] == kNoFrame) {
            m_flashStart[0] = now;
        }
        const Unk_SoakerBar& b2 = s->m_bars[2];
        if (m_levels[1].m_cur > b2.m_threshold) {
            if (b2.m_threshold >= m_levels[1].m_prev)
                m_flashStart[1] = now;
        } else if (m_levels[1].m_cur != m_levels[1].m_prev && m_flashStart[1] == kNoFrame) {
            m_flashStart[1] = now;
        }

        Unk_HudVec2 pos1 = b1.m_pos;
        I32 t1 = now;
        I32 start1 = m_flashStart[0];
        sub_0616290(pBatch, &b1, &color, &pos1, &t1, &start1, m_levels[0].m_cur);
        Unk_HudVec2 pos2 = b2.m_pos;
        I32 t2 = now;
        I32 start2 = m_flashStart[1];
        sub_0616290(pBatch, &b2, &color, &pos2, &t2, &start2, m_levels[1].m_cur);

        // Flashes below the threshold end after m_flashTime.
        if (b1.m_threshold >= m_levels[0].m_cur) {
            if (now > (I32)(b1.m_flashTime * 300.0f) + m_flashStart[0])
                m_flashStart[0] = kNoFrame;
        }
        if (b2.m_threshold >= m_levels[1].m_cur) {
            if (now > (I32)(b2.m_flashTime * 300.0f) + m_flashStart[1])
                m_flashStart[1] = kNoFrame;
        }
    }

    if (m_mode != 0) {
        m_flashStart[0] = kNoFrame;
        m_flashStart[1] = kNoFrame;
    }
}

// Flash weight for a flash `elapsed` frames into `duration`: 0.5 - 0.5 cos(2 pi (1 - t)).
static inline float Unk_FlashWeight(I32 elapsed, I32 duration)
{
    float t = (float)elapsed / (float)duration;
    return 0.5f - cosf((1.0f - t + (1.0f - t)) * 3.1415927f) * 0.5f;
}

// fill * k + flash * (1 - k) * color
static inline void Unk_BlendFlash(Unk_Vec4f* pFill, const Unk_Vec4f& flash, const Unk_Vec4f& color,
                                  float k)
{
    __m128 a = _mm_mul_ps(_mm_set1_ps(k), UnkR_Load(*pFill));
    __m128 b = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(1.0f - k), UnkR_Load(flash)), UnkR_Load(color));
    UnkR_Store(*pFill, _mm_add_ps(a, b));
}

// @func 0x00616290 sym=_Z11sub_0616290PvPK13Unk_SoakerBarPK9Unk_Vec4fPK11Unk_HudVec2PKiSA_f
// One bar: background quad, fill quad (value in 0..1 of the size along the bar's axis,
// colour by threshold with an optional flash), marker quad at the fill end, two labels.
// Roles INFERRED.
void sub_0616290(void* pBatch, const Unk_SoakerBar* pBar, const Unk_Vec4f* pColor,
                        const Unk_HudVec2* pPos, const I32* pNow, const I32* pStart, float value)
{
    Unk_HudQuadState state;
    Unk_InitQuadState(&state, pBatch);
    const U32 axis = pBar->m_axis;
    Unk_HudVec2 uv0;
    uv0.x = 0.0f;
    uv0.y = 0.0f;
    Unk_HudVec2 uv1;
    uv1.x = 1.0f;
    uv1.y = 1.0f;
    Unk_Vec4f color = Unk_Mul(*pColor, pBar->m_color);
    Unk_HudVec2 size = pBar->m_size;
    Unk_Vec4f white;
    white.m[0] = 1.0f;
    white.m[1] = 1.0f;
    white.m[2] = 1.0f;
    white.m[3] = 1.0f;

    // Background.
    if (axis) {
        float w = size.x;
        uv1.x = 1.0f;
        uv1.y = 0.2f;
        size.x = size.y;
        size.y = w;
        uv0.x = 0.0f;
        uv0.y = 0.8f;
        Unk_HudTexRef ref = sub_0af54e0(pBar->m_bgTex, 0);
        Unk_HudVec2 p1 = Unk_Add(*pPos, size);
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p1, pPos, &color, &color, &uv0, &uv1, &white);
        sub_0af9630(&state, ref, &quad);
    } else {
        Unk_HudTexRef ref = sub_0af54e0(pBar->m_bgTex, 0);
        Unk_HudVec2 p1 = Unk_Add(*pPos, size);
        Unk_HudQuad quad;
        sub_0af8000(&quad, pPos, &p1, &color, &color, &uv0, &uv1, &white);
        sub_0af9630(&state, ref, &quad);
    }

    // Fill.
    Unk_HudVec2 fill = size;
    (&fill.x)[axis] *= value;
    Unk_HudVec2 fillPos = *pPos;
    if (pBar->m_axis)
        (&fillPos.x)[axis] = ((&size.x)[axis] - (&fill.x)[axis]) + (&fillPos.x)[axis];

    Unk_Vec4f fillColor;
    if (pBar->m_threshold >= value) {
        fillColor = Unk_Mul(*pColor, pBar->m_fillLow);
        I32 duration = (I32)(pBar->m_flashTime * 300.0f);
        if (*pNow < duration + *pStart && pBar->m_flashLowOn > 0)
            Unk_BlendFlash(&fillColor, pBar->m_flashLow, *pColor,
                           Unk_FlashWeight(*pNow - *pStart, duration));
    } else {
        fillColor = Unk_Mul(*pColor, pBar->m_fillHigh);
        if (pBar->m_flashHighOn > 0.0f) {
            I32 duration = (I32)(pBar->m_flashTime * 300.0f);
            Unk_BlendFlash(&fillColor, pBar->m_flashHigh, *pColor,
                           Unk_FlashWeight(*pNow - *pStart, duration));
        }
    }
    {
        Unk_HudTexRef ref = sub_0af54e0(pBar->m_fillTex, 0);
        Unk_HudVec2 p1 = Unk_Add(fillPos, fill);
        Unk_HudQuad quad;
        sub_0af8000(&quad, &fillPos, &p1, &fillColor, &fillColor, &uv0, &uv1, &white);
        sub_0af9630(&state, ref, &quad);
    }

    // Marker centred on the fill end (on the bar start when the value is 0).
    Unk_HudVec2 marker = pBar->m_markerSize;
    if (pBar->m_axis) {
        float w = marker.x;
        marker.x = marker.y;
        marker.y = w;
    }
    float half = (&marker.x)[axis] * 0.5f;
    Unk_HudVec2 markerPos = fillPos;
    if (pBar->m_axis) {
        (&markerPos.x)[axis] = (&markerPos.x)[axis] - half;
        if (value == 0.0f)
            (&markerPos.x)[axis] = (&markerPos.x)[axis] - half;
    } else {
        (&markerPos.x)[axis] = (&markerPos.x)[axis] + (&fill.x)[axis] - half;
        if (value == 0.0f)
            (&markerPos.x)[axis] = half + (&markerPos.x)[axis];
    }
    {
        Unk_HudTexRef ref = sub_0af54e0(pBar->m_markerTex, 0);
        Unk_HudVec2 p1 = Unk_Add(markerPos, marker);
        Unk_HudQuad quad;
        sub_0af8000(&quad, &markerPos, &p1, &color, &color, &uv0, &uv1, &white);
        sub_0af9630(&state, ref, &quad);
    }

    // Labels.
    const Unk_SoakerLabel* pLabel = pBar->m_label0;
    if (pLabel && pLabel->m_textId) {
        Unk_HudVec2 p = Unk_Add(*pPos, pLabel->m_offset);
        sub_0af48c0(pBatch == NULL, &pLabel->m_style, &p, sub_0be50f0(&g_1a89460, pLabel->m_textId),
                    pColor->m[3]);
    }
    pLabel = pBar->m_label1;
    if (pLabel && pLabel->m_textId) {
        Unk_HudVec2 p = Unk_Add(*pPos, pLabel->m_offset);
        sub_0af48c0(pBatch == NULL, &pLabel->m_style, &p, sub_0be50f0(&g_1a89460, pLabel->m_textId),
                    pColor->m[3]);
    }
}

// @func 0x006169e0 sym=_ZN18Unk_HudSuperSoaker5vf_30Ev
// Empty (vtable slot 6).  INFERRED: no parameters.
void Unk_HudSuperSoaker::vf_30()
{
}

// @func 0x006169f0 sym=_ZN18Unk_HudSuperSoakerC2Ev
// Element mask 0x80000000 (the mask the natives pass to sub_0af4740).
Unk_HudSuperSoaker::Unk_HudSuperSoaker()
{
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_08 = 0x80000000;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    m_mode = -1;
    m_howl = 0.0f;
    m_levels[0].m_cur = 0.0f;
    m_levels[0].m_prev = 0.0f;
    m_levels[1].m_cur = 0.0f;
    m_levels[1].m_prev = 0.0f;
    m_flashStart[0] = kNoFrame;
    m_flashStart[1] = kNoFrame;
    m_scores[2] = 0;
    m_scores[0] = 0;
    m_scores[1] = 0;
}

// @func 0x00616a60 sym=_ZN18Unk_HudSuperSoaker13SetSoakLevelsEff
// Mode 0; the previous levels are kept for the flash test in Draw.  Name INFERRED.
void Unk_HudSuperSoaker::SetSoakLevels(float a, float b)
{
    m_mode = 0;
    m_levels[0].m_prev = m_levels[0].m_cur;
    m_levels[1].m_prev = m_levels[1].m_cur;
    m_levels[0].m_cur = a;
    m_levels[1].m_cur = b;
}

// @func 0x00616a80 sym=_ZN18Unk_HudSuperSoaker14SetVersusScoreEPKi
// Mode 1; a score state outside 0..2 (unsigned compare) becomes 0.  Name INFERRED.
void Unk_HudSuperSoaker::SetVersusScore(const I32* scores)
{
    m_mode = 1;
    m_scores[0] = (U32)scores[0] < 3 ? scores[0] : 0;
    m_scores[1] = (U32)scores[1] < 3 ? scores[1] : 0;
    m_scores[2] = (U32)scores[2] < 3 ? scores[2] : 0;
}

// @func 0x00616ab0 sym=_ZN18Unk_HudSuperSoaker12SetHowlLevelEf
// Mode 2.  Name INFERRED.
void Unk_HudSuperSoaker::SetHowlLevel(float level)
{
    m_mode = 2;
    m_howl = level;
}

static inline Unk_HudSuperSoaker* Unk_SoakerHud()
{
    return UNK_AT(Unk_HudSuperSoaker*, g_15ff120, 0x5b8);   // [V] g_15ff120 +0x5b8
}

// @func 0x00616ac0 sym=_ZL11sub_0616ac0iP15Unk_ScriptValuePKv
// Name: '$script::hud-set-howl-level' [string-evidence].  No NULL test of the element.
static Unk_ScriptValue sub_0616ac0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    float level = it.NextFloat(-1.0f, g_1520714);
    Unk_SoakerHud()->SetHowlLevel(level);
    sub_0af4740(g_15ff120, 0x80000000);
    return Unk_SV(0);
}

// @func 0x00616b40 sym=_ZL11sub_0616b40iP15Unk_ScriptValuePKv
// Name: '$script::hud-set-soak-levels' [string-evidence].  Ignored when a level is negative.
static Unk_ScriptValue sub_0616b40(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    float a = it.NextFloat(-1.0f, g_1520714);
    float b = it.NextFloat(-1.0f, g_1520714);
    if (a >= 0.0f && b >= 0.0f) {
        if (Unk_HudSuperSoaker* p = Unk_SoakerHud()) {
            p->SetSoakLevels(a, b);
            sub_0af4740(g_15ff120, 0x80000000);
        }
    }
    return Unk_SV(0);
}

// @func 0x00616c10 sym=_ZL11sub_0616c10iP15Unk_ScriptValuePKv
// Name: '$script::hud-set-soak-versus-score' [string-evidence].  Ignored unless the first score
// is positive.
static Unk_ScriptValue sub_0616c10(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    I32 scores[3];
    scores[0] = it.sub_08119f0(0, g_1520714);
    scores[1] = it.sub_08119f0(0, g_1520714);
    scores[2] = it.sub_08119f0(0, g_1520714);
    if (scores[0] > 0) {
        if (Unk_HudSuperSoaker* p = Unk_SoakerHud()) {
            p->SetVersusScore(scores);
            sub_0af4740(g_15ff120, 0x80000000);
        }
    }
    return Unk_SV(0);
}

// @func 0x00616ce0 sym=_ZN18Unk_HudSuperSoakerD2Ev
// @func 0x00616cf0 sym=_ZN18Unk_HudSuperSoakerD0Ev
Unk_HudSuperSoaker::~Unk_HudSuperSoaker()
{
}

Unk_ScriptNativeRecord g_16000c8, g_16000e0, g_16000f8;

// @func 0x00616d00 sym=_GLOBAL__sub_I_hud_super_soaker.cpp
// Static initialiser: the three natives.
static void RegisterNatives()
{
    RECON_REGISTER_NATIVE(g_16000c8, "hud-set-howl-level", sub_0616ac0);
    RECON_REGISTER_NATIVE(g_16000e0, "hud-set-soak-levels", sub_0616b40);
    RECON_REGISTER_NATIVE(g_16000f8, "hud-set-soak-versus-score", sub_0616c10);
}
static struct Unk_Init609 { Unk_Init609() { RegisterNatives(); } } s_init609;
