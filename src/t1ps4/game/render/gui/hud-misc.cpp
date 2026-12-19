// hud-misc.cpp
//
// TU 622 (0x639f50..0x63d245, 64 functions; all reconstructed here).  Reconstruction by render-46.
// Original path (assert file string, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud-misc.cpp
//
// Ten small HUD elements derived from Unk_NdHudElement (nd-hud.cpp).  Their vtables are at
// 0x14c80f0..0x14c8478 (offset-to-top and RTTI slots zero; then D2, D0, slot +0x10, slot +0x18,
// the base's empty +0x20..+0x38 slots unless overridden, +0x40 sub_0af46e0 and up to two extra
// slots).  Only HudT1DamageSprites is named by the image (the __FUNCTION__ of its constructor's
// assert); the other classes are named Unk_Hud<vtable address>.  Constructors are called by
// hud.cpp 0x611f10; Unk_Hud14c83d0 and Unk_Hud14c8428 are constructed inline there.
//
// The draw slots of Unk_Hud14c81a0 (0x63adb0 with helpers 0x63a970 / 0x63ac30), Unk_Hud14c82b8
// (0x63c8a0), Unk_Hud14c8320 (0x63ca90) and Unk_Hud14c8378 (0x63ce40) read records through
// file-local views marked INFERRED (Unk_HudMiscRec730, Unk_HudMiscRec738, Unk_HudMiscIconEntry,
// Unk_HudMiscPoints568, Unk_HudMiscPlayerRec); only the fields these functions read are laid out.
//
// render-74 added the draw slot +0x18 of Unk_Hud14c8258 (0x63c0d0); it uses m_50 / m_54 as faded
// alphas (declared uint32_t) and indexes g_1526220 by screen.
// render-44 added the draw slots of Unk_Hud14c8148 (0x63a470) and Unk_Hud14c81f8 (0x63b3e0) and moved
// the element class declarations to unk/game-hud.h (render-44 section) for hud.cpp's ReadConfigFile.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"        // RECON_ASSERTF
#include "unk/render.h"        // Unk_NdHudElement, Unk_NdHudSprite, Unk_NdHudTextBox, Unk_ListenMode
#include "unk/startup.h"       // g_1524a70, g_156a480, g_156a488
#include "unk/process.h"       // Clock, Unk_1524a70_18, GetProcessDeltaTime
#include "unk/script.h"        // LookupPointer
#include "unk/text.h"          // sub_0be50f0, g_1a89460
#include "unk/ndlib-io.h"      // sub_0bc8410, sub_0a44b40, Unk_Joypad
#include "unk/game-object.h"   // sub_0935bc0, sub_0927c10, Unk_CastJob
#include "unk/game-ai.h"       // GetPlayer, Character
#include "unk/game-net.h"      // g_15ff120
#include "unk/bound-frame.h"   // BoundFrame, Locator
#include "unk/ndphys.h"        // cast job calls, Unk_CastIgnoreHandle
#include "unk/camera.h"        // sub_074a020
#include "unk/game-hud.h"      // the element classes (render-44 section)
#include "unk/sce-net.h"       // g_16e6300 (icon manager)
#include "unk/ndlib-fx.h"      // g_1a85e50 (per-screen render settings)

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud-misc.cpp";

// StringId of the HUD layout object found with LookupPointer [V 0x639f5a and others].
static const uint32_t kHudLayoutSid = 0x9353ed16;

static inline const uint8_t* HudMisc_Layout()
{
    return (const uint8_t*)LookupPointer(kHudLayoutSid);
}
// Frame stamp at g_156a480 +0xa0 [V 0x63a25d].
static inline int32_t HudMisc_Frame()
{
    return *(const int32_t*)((const uint8_t*)g_156a480 + 0xa0);
}
// Clocks from g_1524a70.field_18 +0x48, 0x48 bytes each: [0] +0x48, [1] +0x90, [3] +0x120.
static inline Clock* HudMisc_Clocks()
{
    return (Clock*)((uint8_t*)g_1524a70.field_18 + 0x48);
}

// Unk_HudMiscElement: declared in unk/game-hud.h (render-44 section).

// ---------------------------------------------------------------------------
// HudT1DamageSprites [N]: up to 32 damage sprites (the layout's sprite list +0x5e0 -> +8,
// linked through +0x58), one bit and one 12-byte record each.
// ---------------------------------------------------------------------------
// Unk_HudDamageEntry: declared in unk/game-hud.h (render-44 section).

// A second 12-byte record with the same constructor (0x63a230 and 0x63a240 are identical and
// unreferenced).  INFERRED: two types; which address belongs to which is UNRESOLVED.
struct Unk_Hud63a230
{
    Unk_Hud63a230();
    int32_t m_00;
    int32_t m_04;
    int32_t m_08;
};

// @func 0x0063a230 sym=_ZN13Unk_Hud63a230C2Ev
// Stores 0xc0000000, 0, 0.  No references.
Unk_Hud63a230::Unk_Hud63a230()
{
    m_00 = (int32_t)0xc0000000u;
    m_04 = 0;
    m_08 = 0;
}

// @func 0x0063a240 sym=_ZN18Unk_HudDamageEntryC2Ev
// Stores 0xc0000000, 0, 0 (inlined into the HudT1DamageSprites constructor).
Unk_HudDamageEntry::Unk_HudDamageEntry()
{
    m_start = (int32_t)0xc0000000u;
    m_hold = 0;
    m_fade = 0;
}

// HudT1DamageSprites: declared in unk/game-hud.h (render-44 section).

// @func 0x0063a0b0 sym=_ZN18HudT1DamageSpritesC2EPKh
// Element id 0x200000.  Counts the layout's damage sprites; more than 32 asserts (line 0x4a).
// Original: m_cursor (+0x1d0) is left uninitialised [V].
HudT1DamageSprites::HudT1DamageSprites(const uint8_t* pLayout)
{
    m_bits[0] = 0;
    m_bits[1] = 0;
    m_08 = 0x200000;
    m_count = 0;
    const uint8_t* pNode = *(const uint8_t* const*)(*(const uint8_t* const*)(pLayout + 0x5e0) + 8);
    if (pNode != NULL) {
        int32_t n = 0;
        for (; pNode != NULL; pNode = *(const uint8_t* const*)(pNode + 0x58))
            n++;
        m_count = n;
        if (n > 32)
            RECON_ASSERTF(false, "0", s_file, "HudT1DamageSprites", 0x4a,
                          "Too many damage sprites, only 32 supported currently.");
    }
}

// @func 0x0063d110 sym=_ZN18HudT1DamageSpritesD0Ev
// @func 0x0063d100 sym=_ZN18HudT1DamageSpritesD2Ev
HudT1DamageSprites::~HudT1DamageSprites()
{
}

// @func 0x0063a250 sym=_ZN18HudT1DamageSprites5vf_10Ev
// Slot +0x10: clears the bit of every entry whose hold and fade time have passed.
void HudT1DamageSprites::vf_10()
{
    const int32_t now = HudMisc_Frame();
    for (uint64_t i = 0; i < 32; i++) {
        const uint32_t w = 1 - ((uint32_t)i >> 6);
        if (((m_bits[w] >> i) & 1) != 0) {
            const Unk_HudDamageEntry& e = m_entries[i];
            if (now >= e.m_start + e.m_hold + e.m_fade)
                m_bits[w] &= ~(1ull << i);
        }
    }
}

// @func 0x0063a2c0 sym=_ZN18HudT1DamageSprites4DrawEPv
// Slot +0x18: draws sprite i of the layout list for every set bit: alpha 1 during the hold time,
// then 1 - elapsed / fade (0 when the fade time is not positive).  p is not read.
void HudT1DamageSprites::Draw(void* p)
{
    (void)p;
    const uint8_t* pList = *(const uint8_t* const*)(HudMisc_Layout() + 0x5e0);
    Unk_NdHudSprite* pNode = *(Unk_NdHudSprite* const*)(pList + 8);
    if (pNode == NULL)
        return;
    const int32_t now = HudMisc_Frame();
    for (uint64_t i = 0; pNode != NULL; ) {
        if (TestBit((uint32_t)i)) {
            const Unk_HudDamageEntry& e = m_entries[i];
            float alpha = 1.0f;
            const int32_t elapsed = now - e.m_start;
            if (elapsed > e.m_hold) {
                alpha = 0.0f;
                if (e.m_fade > 0)
                    alpha = 1.0f - (float)(elapsed - e.m_hold) / (float)e.m_fade;
            }
            Unk_HudVec2 offset = { 0.0f, 0.0f };
            sub_0af69d0(NULL, pNode, &offset, alpha);
        }
        i++;
        if (i > 0x1f)
            break;
        pNode = *(Unk_NdHudSprite* const*)((const uint8_t*)pNode + 0x58);
    }
}

// @func 0x0063a3a0 sym=_ZN18HudT1DamageSprites11sub_063a3a0EPKiS1_
// Starts the next damage sprite (round robin over m_count): sets its bit and records the frame,
// *pHold and *pFade.  Caller hud.cpp 0x612960.
void HudT1DamageSprites::sub_063a3a0(const int32_t* pHold, const int32_t* pFade)
{
    m_cursor = (m_cursor + 1) % m_count;
    const uint32_t c = (uint32_t)m_cursor;
    m_bits[1 - (c >> 6)] |= 1ull << (c & 63);
    Unk_HudDamageEntry& e = m_entries[m_cursor];
    e.m_start = HudMisc_Frame();
    e.m_hold = *pHold;
    e.m_fade = *pFade;
}

// @func 0x0063a400
// Message 4 starts a damage sprite through hud.cpp 0x612960 on g_15ff120 with hold and fade
// 300 and returns true; any other message returns false.  p is not read.  No references; roles
// INFERRED.
bool sub_063a400(void* p, int32_t msg)
{
    (void)p;
    if (msg != 4)
        return false;
    // UNRESOLVED: the type of the second words; both frame counts sit in 8-byte slots [V 0x63a414].
    struct { int32_t value; uint32_t unk; } hold, fade;
    hold.value = 300;
    fade.value = 300;
    sub_0612960(g_15ff120, &hold.value, &fade.value);
    return true;
}

// ---------------------------------------------------------------------------
// Unk_Hud14c8148: element 0x400000.
// ---------------------------------------------------------------------------
// Unk_Hud14c8148: declared in unk/game-hud.h (render-44 section).

// @func 0x0063a440 sym=_ZN14Unk_Hud14c8148C2Ev
Unk_Hud14c8148::Unk_Hud14c8148()
{
    m_08 = 0x400000;
}

// @func 0x0063d130 sym=_ZN14Unk_Hud14c8148D0Ev
// @func 0x0063d120 sym=_ZN14Unk_Hud14c8148D2Ev
Unk_Hud14c8148::~Unk_Hud14c8148()
{
}

// @func 0x0063d140 sym=_ZN14Unk_Hud14c81485vf_10Ev
void Unk_Hud14c8148::vf_10()
{
}

// @func 0x0063a470 sym=_ZN14Unk_Hud14c81484DrawEPv
// Slot +0x18 (render-44): the icon named by the current hud's HudGameState +0x12d8 (icon manager
// g_16e6300) in the frame 128,104 .. 1152,616 under texture 0xf518a1aa, colour (1, 1, 1, a) with
// a = HudGameState +0x11d4; then, when texture 0x63b52787 binds, four black bars of alpha a cover
// the rest of a 1280 x 720 screen.  Nothing without the icon.  p is the batch.  [V]
void Unk_Hud14c8148::Draw(void* p)
{
    Unk_HudQuadState state;
    state.m_batch = p;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const uint8_t* pGs = (const uint8_t*)g_15ffd00->m_gameState;
    const float a = *(const float*)(pGs + 0x11d4);
    Unk_TextureMap* pIcon = g_16e6300.sub_0994640((const char*)(pGs + 0x12d8));
    if (pIcon == NULL)
        return;

    void* pFrameTex = sub_0af6920(sub_0af54e0(0xf518a1aa, 0));
    {
        Unk_HudVec2 p0 = {128.0f, 104.0f};
        Unk_HudVec2 p1 = {1152.0f, 616.0f};
        Unk_Vec4f top = {{1.0f, 1.0f, 1.0f, a}};
        Unk_Vec4f bottom = {{1.0f, 1.0f, 1.0f, a}};
        Unk_HudVec2 uv0 = {0.0f, 0.0f};
        Unk_HudVec2 uv1 = {1.0f, 1.0f};
        Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &top, &bottom, &uv0, &uv1, &color1);
        sub_0af9680(&state, pFrameTex, &quad, pIcon);
    }
    if (!sub_0af9ce0(&state, sub_0af6920(sub_0af54e0(0x63b52787, 0)), NULL, NULL))
        return;
    const Unk_Vec4f black = {{0.0f, 0.0f, 0.0f, a}};
    const Unk_HudVec2 p0[4] = {{0.0f, 0.0f}, {1152.0f, 0.0f}, {128.0f, 0.0f}, {128.0f, 616.0f}};
    const Unk_HudVec2 p1[4] = {{128.0f, 720.0f}, {1280.0f, 720.0f}, {1152.0f, 104.0f}, {1152.0f, 720.0f}};
    for (int i = 0; i < 4; ++i)   // INFERRED loop: four unrolled copies in the image
    {
        Unk_HudVec2 a0 = p0[i];
        Unk_HudVec2 a1 = p1[i];
        Unk_HudVec2 uv0 = {0.0f, 0.0f};
        Unk_HudVec2 uv1 = {1.0f, 1.0f};
        Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &a0, &a1, &black, &black, &uv0, &uv1, &color1);
        sub_0af9970(&state, &quad, 1.0f);
    }
    sub_0af9ab0(&state, false);
}

// ---------------------------------------------------------------------------
// Unk_Hud14c81a0: element 0x1000000; slot +0x10 drives a value on the player.
// ---------------------------------------------------------------------------
// Unk_Hud14c81a0: declared in unk/game-hud.h (render-44 section).

// @func 0x0063a930 sym=_ZN14Unk_Hud14c81a0C2Ev
Unk_Hud14c81a0::Unk_Hud14c81a0()
    : m_40(0x12345678)
{
    m_08 = 0x1000000;
}

// @func 0x0063d160 sym=_ZN14Unk_Hud14c81a0D0Ev
// @func 0x0063d150 sym=_ZN14Unk_Hud14c81a0D2Ev
Unk_Hud14c81a0::~Unk_Hud14c81a0()
{
}

// INFERRED view of the player settings record returned by sub_04b2af0 (another TU), laid out only
// for the fields hud-misc.cpp reads (0x63a970, 0x63ac30, 0x63adb0; 0x63b120 reads +0x90 / +0x94).
// The texture sources are passed to sub_0af9d10; their 0x10-byte size is only the distance to
// the next field read.
struct Unk_HudMiscPlayerRec
{
    uint8_t     m_00[0x10];   // +0x00 [V] texture source: background
    Unk_HudVec2 m_10;         // +0x10 [V] background size
    Unk_HudVec2 m_18;         // +0x18 [V] background position
    uint8_t     m_20[0x10];   // +0x20 [V] texture source: fill (sub_063a970)
    Unk_HudVec2 m_30;         // +0x30 [V] bar size
    Unk_HudVec2 m_38;         // +0x38 [V] bar position
    Unk_Vec4f   m_40;         // +0x40 [V] fill colour
    uint8_t     m_50[0x10];   // +0x50 [V] texture source: overlay
    Unk_HudVec2 m_60;         // +0x60 [V] overlay size
    Unk_HudVec2 m_68;         // +0x68 [V] overlay position
    uint8_t     m_70[0x10];   // +0x70 [V] texture source: marker (sub_063ac30)
    float       m_80;         // +0x80 [V] marker width
    float       m_84;         // +0x84 [V] marker height
    uint8_t     pad_88[8];
    float       m_90;         // +0x90 [V] value minimum
    float       m_94;         // +0x94 [V] value maximum
};
static_assert(offsetof(Unk_HudMiscPlayerRec, m_40) == 0x40, "m_40");
static_assert(offsetof(Unk_HudMiscPlayerRec, m_90) == 0x90, "m_90");

// The first argument of sub_063a970 and sub_063ac30 is not read; at the only call sites
// (0x63adb0) the image passes a leftover rdi [V abi].  The reconstruction passes 'this' [I].

// @func 0x0063a970 sym=_Z11sub_063a970PKvPK20Unk_HudMiscPlayerRecPK9Unk_Vec4fff11Unk_HudVec2S7_
// Fill of a vertical bar (pos, size): texture pRec +0x20 from height fraction s down to the
// bottom, and when e > s a second quad from e to s, both coloured *pColor (unbatched).
void sub_063a970(const void* pUnused, const Unk_HudMiscPlayerRec* pRec, const Unk_Vec4f* pColor, float s,
                 float e, Unk_HudVec2 pos, Unk_HudVec2 size)
{
    (void)pUnused;
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    const float yBottom = pos.y + size.y;
    const float xRight = pos.x + size.x;
    const float vS = 1.0f - s;
    const float yS = pos.y * s + vS * yBottom;
    if (s > 0.0f && sub_0af9d10(&state, (void*)pRec->m_20, NULL)) {
        Unk_HudVec2 p0 = {pos.x, yS};
        Unk_HudVec2 p1 = {xRight, yBottom};
        Unk_HudVec2 uv0 = {0.0f, vS};
        Unk_HudVec2 uv1 = {1.0f, 1.0f};
        Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, pColor, pColor, &uv0, &uv1, &color1);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    if (e > s && sub_0af9d10(&state, (void*)pRec->m_20, NULL)) {
        const float vE = 1.0f - e;
        Unk_HudVec2 p0 = {pos.x, e * pos.y + vE * yBottom};
        Unk_HudVec2 p1 = {xRight, yS};
        Unk_HudVec2 uv0 = {0.0f, vE};
        Unk_HudVec2 uv1 = {1.0f, vS};
        Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, pColor, pColor, &uv0, &uv1, &color1);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
}

// @func 0x0063ac30 sym=_Z11sub_063ac30PKvPK20Unk_HudMiscPlayerRecPK9Unk_Vec4f11Unk_HudVec2S7_f
// Marker (texture pRec +0x70, pRec +0x80 x +0x84) at height fraction t of the bar (pos, size),
// to the right of pos.x by half its width (unbatched).  size.x is not read.
void sub_063ac30(const void* pUnused, const Unk_HudMiscPlayerRec* pRec, const Unk_Vec4f* pColor,
                 Unk_HudVec2 pos, Unk_HudVec2 size, float t)
{
    (void)pUnused;
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (!sub_0af9d10(&state, (void*)pRec->m_70, NULL))
        return;
    const float y = pos.y * t + (1.0f - t) * (pos.y + size.y);
    const float halfH = 0.5f * pRec->m_84;
    Unk_HudVec2 p0;
    p0.x = pos.x + pRec->m_80 * 0.5f;
    p0.y = y - halfH;
    Unk_HudVec2 p1;
    p1.x = pRec->m_80 + p0.x;
    p1.y = y + halfH;
    Unk_HudVec2 uv0 = {0.0f, 0.0f};
    Unk_HudVec2 uv1 = {1.0f, 1.0f};
    Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &p0, &p1, pColor, pColor, &uv0, &uv1, &color1);
    sub_0af9970(&state, &quad, 1.0f);
    sub_0af9ab0(&state, false);
}

// @func 0x0063adb0 sym=_ZN14Unk_Hud14c81a04DrawEPv
// Slot +0x18: while the player's flag 0x400 (+0x1400) is set and its state (+0x1404) is not 0:
// background, the marker at the clamped value +0x1414 (red in state 0x13c16119), the fill
// (states 0x66bbea7a and 0xa03a6362, fractions from 0x4b2b10's record +4 / +8), and an overlay
// when sub_04b2da0 is true and the state is not 0x13c16119.  Roles INFERRED.
void Unk_Hud14c81a0::Draw(void* p)
{
    Unk_HudQuadState state;
    state.m_batch = p;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    Character* pPlayer = GetPlayer(*(const int32_t*)((const uint8_t*)g_15ffd00 + 0x508));
    if (pPlayer == NULL)
        return;
    const uint8_t* const P = (const uint8_t*)pPlayer;
    const Unk_HudMiscPlayerRec* pRec = (const Unk_HudMiscPlayerRec*)sub_04b2af0(pPlayer);
    if (!(*(const uint32_t*)(P + 0x1400) & 0x400) || *(const uint32_t*)(P + 0x1404) == 0)
        return;

    if (sub_0af9d10(&state, (void*)pRec->m_00, NULL)) {
        Unk_Vec4f color = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudVec2 p1;
        p1.x = pRec->m_18.x + pRec->m_10.x;
        p1.y = pRec->m_18.y + pRec->m_10.y;
        Unk_HudVec2 uv0 = {0.0f, 0.0f};
        Unk_HudVec2 uv1 = {1.0f, 1.0f};
        Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &pRec->m_18, &p1, &color, &color, &uv0, &uv1, &color1);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    const uint8_t* r = sub_04b2b10(pPlayer, (const uint8_t*)pRec, *(const uint32_t*)(P + 0x140c),
                                   *(const uint32_t*)(P + 0x1404));
    float v = *(const float*)(P + 0x1414);
    v = v < pRec->m_94 ? v : pRec->m_94;
    v = v > pRec->m_90 ? v : pRec->m_90;
    Unk_Vec4f markColor;
    if (*(const uint32_t*)(P + 0x1404) == 0x13c16119) {
        Unk_Vec4f red = {{1.0f, 0.0f, 0.0f, 1.0f}};
        markColor = red;
    } else {
        Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        markColor = white;
    }
    sub_063ac30(this, pRec, &markColor, pRec->m_38, pRec->m_30, v);

    const uint32_t st = *(const uint32_t*)(P + 0x1404);
    if (st == 0x66bbea7a) {
        float e = *(const float*)(r + 8);
        if (!(0.0f > *(const float*)(P + 0x1410))) {
            // vminps / vmaxps operand order kept: min(v, r +8), then max with r +4.
            e = v < e ? v : e;
            e = e > *(const float*)(r + 4) ? e : *(const float*)(r + 4);
        }
        Unk_Vec4f fill = pRec->m_40;
        sub_063a970(this, pRec, &fill, *(const float*)(r + 4), e, pRec->m_38, pRec->m_30);
    } else if (st == 0xa03a6362) {
        Unk_Vec4f fill = pRec->m_40;
        sub_063a970(this, pRec, &fill, *(const float*)(r + 4), 0.0f, pRec->m_38, pRec->m_30);
    }

    if (sub_04b2da0(pPlayer) && *(const uint32_t*)(P + 0x1404) != 0x13c16119 &&
        sub_0af9d10(&state, (void*)pRec->m_50, NULL)) {
        Unk_Vec4f color = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudVec2 p1;
        p1.x = pRec->m_68.x + pRec->m_60.x;
        p1.y = pRec->m_68.y + pRec->m_60.y;
        Unk_HudVec2 uv0 = {0.0f, 0.0f};
        Unk_HudVec2 uv1 = {1.0f, 1.0f};
        Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &pRec->m_68, &p1, &color, &color, &uv0, &uv1, &color1);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
}

// @func 0x0063b120 sym=_ZN14Unk_Hud14c81a05vf_10Ev
// Slot +0x10, on player (g_15ffd00 +0x508): value +0x1414 += dt * rate (+0x1410), clamped to
// [settings +0x90, settings +0x94] (settings from 0x4b2af0); then by the state +0x1404 (with
// 0x4b2b10's record r): 0x66bbea7a adds dt * r +0x14 to the rate, 0x13c16119 clears it, and
// 0xa03a6362 adds dt * r +0x18; then a negative rate at the minimum switches through 0x4b2bc0,
// a positive rate at the maximum is cleared.  Field roles INFERRED.
void Unk_Hud14c81a0::vf_10()
{
    Character* pPlayer = GetPlayer(*(const int32_t*)((const uint8_t*)g_15ffd00 + 0x508));
    if (pPlayer == NULL)
        return;
    uint8_t* const P = (uint8_t*)pPlayer;
    const uint8_t* pSettings = sub_04b2af0(pPlayer);
    const float dt = GetProcessDeltaTime();
    const float lo = *(const float*)(pSettings + 0x90);
    const float hi = *(const float*)(pSettings + 0x94);
    float v = dt * *(float*)(P + 0x1410) + *(float*)(P + 0x1414);
    v = v < hi ? v : hi;
    v = v > lo ? v : lo;
    *(float*)(P + 0x1414) = v;
    const uint8_t* r = sub_04b2b10(pPlayer, pSettings, *(const uint32_t*)(P + 0x140c), *(const uint32_t*)(P + 0x1404));
    const uint32_t state = *(const uint32_t*)(P + 0x1404);
    if (state == 0x66bbea7a) {
        *(float*)(P + 0x1410) = dt * *(const float*)(r + 0x14) + *(float*)(P + 0x1410);
    } else if (state == 0x13c16119) {
        *(float*)(P + 0x1410) = 0.0f;
    } else if (state == 0xa03a6362) {
        const float rate = dt * *(const float*)(r + 0x18) + *(float*)(P + 0x1410);
        *(float*)(P + 0x1410) = rate;
        const float cur = *(float*)(P + 0x1414);
        if (0.0f > rate && *(const float*)(pSettings + 0x90) >= cur) {
            sub_04b2bc0(pPlayer, 0xa03a6362, *(const uint32_t*)(P + 0x140c));
            return;
        }
        if (rate > 0.0f && cur >= *(const float*)(pSettings + 0x94))
            *(float*)(P + 0x1410) = 0.0f;
    }
}

// ---------------------------------------------------------------------------
// Unk_Hud14c81f8: element 0x2000, started through slot +0x48 with a layout entry id; pauses the
// clocks [0] and [1] while shown.
// ---------------------------------------------------------------------------
// Unk_Hud14c81f8: declared in unk/game-hud.h (render-44 section).

// @func 0x0063b270 sym=_ZN14Unk_Hud14c81f8C2Ev
Unk_Hud14c81f8::Unk_Hud14c81f8()
{
    m_08 = 0x2000;
    m_0c = 0;
    m_44 = 0;
    m_45 = 0;
    m_54 = 3;
    m_4c = 0;
    m_50 = 0;
    m_48 = (int32_t)0xc0000000u;
}

// @func 0x0063d180 sym=_ZN14Unk_Hud14c81f8D0Ev
// @func 0x0063d170 sym=_ZN14Unk_Hud14c81f8D2Ev
Unk_Hud14c81f8::~Unk_Hud14c81f8()
{
}

// @func 0x0063b3d0 sym=_ZN14Unk_Hud14c81f85vf_10Ev
void Unk_Hud14c81f8::vf_10()
{
}

// @func 0x0063b2d0 sym=_ZN14Unk_Hud14c81f85vf_38Ev
// Slot +0x38: hides the element, resuming the clocks it paused.
void Unk_Hud14c81f8::vf_38()
{
    if (m_44) {
        HudMisc_Clocks()[0].sub_0a74da0();
        HudMisc_Clocks()[1].sub_0a74da0();
        m_44 = 0;
    }
    m_0c = 0;
    m_45 = 0;
}

// Entry of the layout's table +0x48 (count +0x40, 0x60 bytes each) whose first word is id.
static inline const uint8_t* HudMisc_FindEntry(const uint8_t* pLayout, uint32_t id)
{
    const uint32_t n = *(const uint32_t*)(pLayout + 0x40);
    const uint8_t* pEntry = *(const uint8_t* const*)(pLayout + 0x48);
    for (uint32_t i = 0; i < n; i++, pEntry += 0x60) {
        if (*(const uint32_t*)pEntry == id)
            return pEntry;
    }
    return NULL;
}

// @func 0x0063b320 sym=_ZN14Unk_Hud14c81f85vf_48Ej
// Slot +0x48: shows layout entry id (hidden when there is none).  Unless m_45 is set the clocks
// [0] and [1] are paused and the start frame is taken from clock 3, else from clock 0.
void Unk_Hud14c81f8::vf_48(uint32_t id)
{
    if (HudMisc_FindEntry(HudMisc_Layout(), id) == NULL) {
        m_0c = 0;
        return;
    }
    m_40 = id;
    uint32_t clock = 0;
    if (!m_45) {
        m_44 = 1;
        HudMisc_Clocks()[0].sub_0a74d90();
        HudMisc_Clocks()[1].sub_0a74d90();
        clock = 3;
    }
    m_54 = clock;
    m_4c = 0;
    m_50 = 0;
    m_48 = HudMisc_Clocks()[clock].m_frame;
    m_46 = 0;
}

// Views of the layout table +0x48 entry (0x60 bytes) as the draws read it (render-44).  [V 0x63b937..]
struct Unk_HudMiscText              // 0x34 bytes
{
    uint32_t         m_id;          // +0x00 string id in the common text db (g_1a89460)
    Unk_NdHudTextBox m_box;         // +0x04
};
static_assert(sizeof(Unk_HudMiscText) == 0x34, "Unk_HudMiscText size");
struct Unk_HudMiscIcon              // 0x28 bytes
{
    const char*      m_name;        // +0x00 icon name (icon manager g_16e6300)
    Unk_HudColorRect m_rect;        // +0x08
};
static_assert(sizeof(Unk_HudMiscIcon) == 0x28, "Unk_HudMiscIcon size");
struct Unk_HudMiscEntry60
{
    uint32_t         m_id;          // +0x00 (HudMisc_FindEntry)
    uint8_t          pad_04[0x18];
    Unk_HudVec2      m_offset;      // +0x1c
    uint8_t          pad_24[4];
    uint32_t         m_numTexts;    // +0x28
    uint8_t          pad_2c[4];
    Unk_HudMiscText* m_texts;       // +0x30
    uint32_t         m_numSprites;  // +0x38
    uint8_t          pad_3c[4];
    uint8_t*         m_sprites;     // +0x40 Unk_NdHudSprite records, stride 0x60
    uint32_t         m_numIcons;    // +0x48
    uint8_t          pad_4c[4];
    Unk_HudMiscIcon* m_icons;       // +0x50
    uint8_t          pad_58[8];
};

static inline float HudMisc_Max(float a, float b) { return a > b ? a : b; }   // vmaxss
static inline float HudMisc_Min(float a, float b) { return a < b ? a : b; }   // vminss
// Timed settings of the draws: id 0xbbb52e48, priority 0x96, 5 frames [V 0x63b541..0x63b8e2].
static inline void HudMisc_TimedFloat(uint8_t* pAddr, float value, float blend)
{
    int32_t dur = 5;
    sub_0bca690(0xbbb52e48, (float*)pAddr, &value, 0x96, &dur, blend);
}
static inline void HudMisc_TimedByte(uint8_t* pAddr)
{
    uint8_t on = 1;
    int32_t dur = 5;
    sub_0bca420(0xbbb52e48, pAddr, &on, 0x96, &dur, 1.0f);
}

// Moves v toward 1 by at most 3 x the clock's frame time (inlined twice) [V 0x63b4ab..0x63b4e5].
static inline float HudMisc_FadeIn(float v, const Clock* pClock)
{
    const float step = HudMisc_Max(pClock->m_deltaTime * 3.0f, 0.0f);
    const float d = 1.0f - v;
    float s;
    if (0.0f > d)
        s = HudMisc_Max(d, -step);
    else
        s = HudMisc_Min(d, step);
    return v + s;
}

// @func 0x0063b3e0 sym=_ZN14Unk_Hud14c81f84DrawEPv
// Slot +0x18 (render-44): draws layout entry m_40 with the HUD alpha scale g_1526220 forced to 1.
// m_4c fades in at 3 per second on clock m_54.  Unless m_45: timed settings (id 0xbbb52e48, priority
// 0x96, 5 frames, blend m_4c) on the render settings block of this screen (g_1a85e50 + screen *
// 0x1110 +0xc70..+0xcfc).  Always: timed byte settings 1 on the hud's +0x10 / +0x12 / +0x13.  Then
// the entry's sprites, its texts (all but the last when there are two or more), its icons (texture
// layout +0x5e8 -> +0x1168 with the named icon), and after 750 ticks the last text faded in by m_50.
// The first draw spawns sound 0xace51615 unless g_156a488's slot +0x50 is true and m_45 is set.
// After 750 ticks command 0x471acd7a on pad block +0x830 hides the element and resumes the clocks.
// Every frame: sub_0a46110 on block +0xe50 with id 0x90e7b79c for 0.1 s.  p is the batch.  [V]
void Unk_Hud14c81f8::Draw(void* p)
{
    Unk_HudQuadState state;
    state.m_batch = p;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const uint8_t* pLayout = HudMisc_Layout();
    const Unk_HudMiscEntry60* pEntry = (const Unk_HudMiscEntry60*)HudMisc_FindEntry(pLayout, m_40);
    const float savedScale = g_1526220;
    g_1526220 = 1.0f;
    if (pEntry != NULL)
    {
        m_4c = HudMisc_FadeIn(m_4c, &HudMisc_Clocks()[m_54]);
        const uint32_t screen = g_15ffd00->m_508;
        if (!m_45)
        {
            uint8_t* pRs = g_1a85e50 + (uint64_t)screen * 0x1110;
            const float blend = m_4c;
            HudMisc_TimedFloat(pRs + 0xcc8, 1.0f, blend);
            HudMisc_TimedFloat(pRs + 0xce0, 1.0f, blend);
            HudMisc_TimedFloat(pRs + 0xce4, 1.0f, blend);
            HudMisc_TimedFloat(pRs + 0xce8, 1.0f, blend);
            HudMisc_TimedFloat(pRs + 0xcec, 1.0f, blend);
            HudMisc_TimedFloat(pRs + 0xcf0, 0.0f, blend);
            HudMisc_TimedFloat(pRs + 0xcf4, 0.1f, blend);
            HudMisc_TimedFloat(pRs + 0xcf8, 0.102f, blend);
            HudMisc_TimedFloat(pRs + 0xcfc, 0.103f, blend);
            HudMisc_TimedFloat(pRs + 0xccc, 1.0f, blend);
            HudMisc_TimedFloat(pRs + 0xc88, 0.3f, blend);
            HudMisc_TimedFloat(pRs + 0xc70, 0.7f, blend);
            HudMisc_TimedFloat(pRs + 0xc74, 0.7f, blend);
            HudMisc_TimedFloat(pRs + 0xc78, 0.7f, blend);
        }
        uint8_t* pHud = g_15ff120 + (uint64_t)screen * 0x5f0;
        HudMisc_TimedByte(pHud + 0x10);
        HudMisc_TimedByte(pHud + 0x12);
        HudMisc_TimedByte(pHud + 0x13);

        for (uint32_t i = 0; i < pEntry->m_numSprites; i++)
            sub_0af69d0(p, (Unk_NdHudSprite*)(pEntry->m_sprites + (uint64_t)i * 0x60), &pEntry->m_offset, m_4c);
        if ((int32_t)pEntry->m_numTexts > 1)
        {
            for (uint32_t i = 0; i < pEntry->m_numTexts - 1; i++)
            {
                const Unk_HudMiscText* pText = &pEntry->m_texts[i];
                const float a = m_4c;
                sub_0af5e50(&pText->m_box, &pEntry->m_offset, a, sub_0be50f0(&g_1a89460, pText->m_id));
            }
        }
        else if (pEntry->m_numTexts != 0)
        {
            for (uint32_t i = 0; i < pEntry->m_numTexts; i++)
            {
                const Unk_HudMiscText* pText = &pEntry->m_texts[i];
                const float a = m_4c;
                sub_0af5e50(&pText->m_box, &pEntry->m_offset, a, sub_0be50f0(&g_1a89460, pText->m_id));
            }
        }

        void* pFrameTex = sub_0af6920(sub_0af6800(*(uint8_t* const*)(pLayout + 0x5e8) + 0x1168));
        for (uint32_t i = 0; i < pEntry->m_numIcons; i++)
        {
            const Unk_HudMiscIcon* pRec = &pEntry->m_icons[i];
            Unk_TextureMap* pIcon = g_16e6300.sub_0994640(pRec->m_name);
            if (pIcon == NULL || !sub_0af9ce0(&state, pFrameTex, pIcon, NULL))
                continue;
            Unk_Vec4f color0 = {{1.0f, 1.0f, 1.0f, m_4c}};
            Unk_HudVec2 uv0 = {0.0f, 0.0f};
            Unk_HudVec2 uv1 = {1.0f, 1.0f};
            Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8320(&quad, &pRec->m_rect, &pEntry->m_offset, &color0, &uv0, &uv1, &color1);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }

        const int64_t n = (int32_t)pEntry->m_numTexts;
        if (!m_45 && n >= 2 && HudMisc_Clocks()[m_54].m_frame - m_48 >= 750)
        {
            m_50 = HudMisc_FadeIn(m_50, &HudMisc_Clocks()[m_54]);
            const Unk_HudMiscText* pLast = &pEntry->m_texts[n - 1];
            const float a = m_50;
            sub_0af5c70(&pLast->m_box, &pEntry->m_offset, a, sub_0be50f0(&g_1a89460, pLast->m_id));
        }
        if (!m_46)
        {
            typedef bool (*Unk_Vf50)(void*);
            void* pObj = (void*)g_156a488;
            const bool b = (*(Unk_Vf50 const*)(*(const uint8_t* const*)pObj + 0x50))(pObj);
            if (!(b && m_45))
            {
                Unk_SpawnInfo_14d83b8 info(0xace51615, 0);
                sub_0a80bb0(&info, NULL);
                m_46 = 1;
            }
        }
    }
    g_1526220 = savedScale;

    if (!m_45 && HudMisc_Clocks()[m_54].m_frame - m_48 >= 750 &&
        sub_0a44b40((Unk_Joypad*)((uint8_t*)g_1524a70.field_18 + 0x830), 0x471acd7a, false))
    {
        m_0c = 0;
        if (m_44)
        {
            m_44 = 0;
            HudMisc_Clocks()[0].sub_0a74da0();
            HudMisc_Clocks()[1].sub_0a74da0();
        }
    }
    const uint32_t ids[1] = {0x90e7b79c};
    sub_0a46110((Unk_Joypad*)((uint8_t*)g_1524a70.field_18 + 0xe50), 0.1f, 0, ids, 1);
}

// The two words after m_4c are faded alphas in the draw below (Unk_Hud14c8258 declares them
// uint32_t) [V 0x63c2a5, 0x63c2f6].  INFERRED accessors.
static inline float& HudMisc_F50(Unk_Hud14c8258* p) { return *(float*)&p->m_50; }
static inline float& HudMisc_F54(Unk_Hud14c8258* p) { return *(float*)&p->m_54; }
// m_50 / m_54 move towards 1 by at most step (clamped to >= 0).  INFERRED helper (inlined twice).
static inline float HudMisc_Approach1(float v, float step)
{
    step = HudMisc_Max(step, 0.0f);
    const float d = 1.0f - v;
    float s;
    if (0.0f > d)
        s = HudMisc_Max(d, -step);
    else
        s = HudMisc_Min(d, step);
    return v + s;
}

// @func 0x0063c0d0 sym=_ZN14Unk_Hud14c82584DrawEPv
// Slot +0x18 while shown (m_48), once 0.5 s (clock 3) have passed since the start frame m_4c (no
// wait without one).  Entry m_44 (0x20 bytes) of table m_40 of LookupPointer(0x3c59783c) (alt,
// m_4a: table entry +0x10 -> +0x08) or 0x39459791 (table entry +0x10): +0x00 text list (count,
// 0x34-byte texts at +0x08), +0x08 offset, +0x10 layout entry id, +0x18 layout entry (else looked
// up by the id).  With the HUD alpha scale of this screen forced to 1: m_50 (and m_54 when no
// start is pending) fade in at 3 per second of g_1524a70.field_18 +0x138; the layout entry's
// sprites (offset entry +0x1c plus the table offset), icons (frame texture layout +0x5e8 ->
// +0x1168) and texts but the last (alpha m_50), the last text with alpha m_54 when no start is
// pending; then the same for the table entry's own texts at the table offset.  [V]
void Unk_Hud14c8258::Draw(void* p)
{
    Unk_HudQuadState state;
    state.m_batch = p;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (!m_48)
        return;
    if (m_4c != 0x70000000)
    {
        const float t = (float)(HudMisc_Clocks()[3].m_frame - m_4c) / 300.0f;
        if (0.5f > t)
            return;
    }
    const uint8_t* pLayout = HudMisc_Layout();
    const uint8_t* pRec;
    if (m_4a)
    {
        const uint8_t* pTable = (const uint8_t*)LookupPointer(0x3c59783c);
        const uint8_t* pSub = *(const uint8_t* const*)(*(const uint8_t* const*)(pTable + 8) + (uint64_t)m_40 * 0x18 + 0x10);
        pRec = *(const uint8_t* const*)(pSub + 8) + (uint64_t)m_44 * 0x20;
    }
    else
    {
        const uint8_t* pTable = (const uint8_t*)LookupPointer(0x39459791);
        pRec = *(const uint8_t* const*)(*(const uint8_t* const*)(pTable + 8) + (uint64_t)m_40 * 0x18 + 0x10) +
               (uint64_t)m_44 * 0x20;
    }
    if (pRec == NULL)
        return;
    Unk_HudVec2 offset = {0.0f, 0.0f};
    if (*(const Unk_HudVec2* const*)(pRec + 8) != NULL)
        offset = **(const Unk_HudVec2* const*)(pRec + 8);
    const Unk_HudMiscEntry60* pEntry = *(const Unk_HudMiscEntry60* const*)(pRec + 0x18);
    if (pEntry == NULL)
    {
        const uint32_t id = *(const uint32_t*)(pRec + 0x10);
        if (id != 0)
            pEntry = (const Unk_HudMiscEntry60*)HudMisc_FindEntry(HudMisc_Layout(), id);
    }
    float* pScale = &g_1526220;   // indexed by screen (per-screen HUD alpha scales) [I]
    const uint32_t screen = g_15ffd00->m_508;
    const float savedScale = pScale[screen];
    pScale[screen] = 1.0f;
    const uint8_t* pFrameInfo = (const uint8_t*)g_1524a70.field_18;
    HudMisc_F50(this) = HudMisc_Approach1(HudMisc_F50(this), *(const float*)(pFrameInfo + 0x138) * 3.0f);
    if (m_4c == 0x70000000)
        HudMisc_F54(this) = HudMisc_Approach1(HudMisc_F54(this), *(const float*)(pFrameInfo + 0x138) * 3.0f);
    if (pEntry != NULL)
    {
        for (uint32_t i = 0; i < pEntry->m_numSprites; i++)
        {
            Unk_HudVec2 off;
            off.x = pEntry->m_offset.x + offset.x;
            off.y = pEntry->m_offset.y + offset.y;
            sub_0af69d0(p, (Unk_NdHudSprite*)(pEntry->m_sprites + (uint64_t)i * 0x60), &off, HudMisc_F50(this));
        }
        void* pFrameTex = sub_0af6920(sub_0af6800(*(uint8_t* const*)(pLayout + 0x5e8) + 0x1168));
        for (uint32_t i = 0; i < pEntry->m_numIcons; i++)
        {
            const Unk_HudMiscIcon* pIconRec = &pEntry->m_icons[i];
            Unk_TextureMap* pIcon = g_16e6300.sub_0994640(pIconRec->m_name);
            if (pIcon == NULL || !sub_0af9ce0(&state, pFrameTex, pIcon, NULL))
                continue;
            Unk_Vec4f color0 = {{1.0f, 1.0f, 1.0f, HudMisc_F50(this)}};
            Unk_HudVec2 uv0 = {0.0f, 0.0f};
            Unk_HudVec2 uv1 = {1.0f, 1.0f};
            Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8320(&quad, &pIconRec->m_rect, &pEntry->m_offset, &color0, &uv0, &uv1, &color1);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
        // Original bug kept: with no text the unsigned bound count - 1 wraps.
        const int32_t n = (int32_t)pEntry->m_numTexts;
        uint32_t i = 0;
        for (; i < (uint32_t)(n - 1); i++)
        {
            Unk_HudVec2 off;
            off.x = pEntry->m_offset.x + offset.x;
            off.y = pEntry->m_offset.y + offset.y;
            const Unk_HudMiscText* pText = &pEntry->m_texts[i];
            const float a = HudMisc_F50(this);
            sub_0af5e50(&pText->m_box, &off, a, sub_0be50f0(&g_1a89460, pText->m_id));
        }
        if (n > 0 && m_4c == 0x70000000)
        {
            Unk_HudVec2 off;
            off.x = pEntry->m_offset.x + offset.x;
            off.y = pEntry->m_offset.y + offset.y;
            const Unk_HudMiscText* pText = &pEntry->m_texts[(uint32_t)(n - 1)];
            const float a = HudMisc_F54(this);
            sub_0af5c70(&pText->m_box, &off, a, sub_0be50f0(&g_1a89460, pText->m_id));
        }
    }
    const uint8_t* const* ppTexts = (const uint8_t* const*)pRec;
    if (*ppTexts != NULL)
    {
        // Same loop shape (and the same wrap with no text) over the table entry's own texts.
        int32_t n = *(const int32_t*)*ppTexts;
        uint32_t i = 0;
        for (; i < (uint32_t)(n - 1); i++)
        {
            const Unk_HudMiscText* pText = &(*(const Unk_HudMiscText* const*)(*ppTexts + 8))[i];
            const float a = HudMisc_F50(this);
            sub_0af5e50(&pText->m_box, &offset, a, sub_0be50f0(&g_1a89460, pText->m_id));
            n = *(const int32_t*)*ppTexts;
        }
        if (n > 0 && m_4c == 0x70000000)
        {
            const Unk_HudMiscText* pText = &(*(const Unk_HudMiscText* const*)(*ppTexts + 8))[(uint32_t)(n - 1)];
            const float a = HudMisc_F54(this);
            sub_0af5c70(&pText->m_box, &offset, a, sub_0be50f0(&g_1a89460, pText->m_id));
        }
    }
    pScale[g_15ffd00->m_508] = savedScale;
}

// @func 0x0063c710
// Entry of the layout's table +0x48 whose first word is id, or NULL.  No references.
const uint8_t* sub_063c710(uint32_t id)
{
    return HudMisc_FindEntry(HudMisc_Layout(), id);
}

// ---------------------------------------------------------------------------
// Unk_Hud14c8258: element -1, shown through slot +0x48 from one of two string tables; with a
// pause request (m_49) the clocks [0] and [1] are paused.  g_162d0a9 mirrors m_48.
// ---------------------------------------------------------------------------
// Unk_Hud14c8258: declared in unk/game-hud.h (render-44 section).

// @func 0x0063be40 sym=_ZN14Unk_Hud14c8258C2Ev
Unk_Hud14c8258::Unk_Hud14c8258()
{
    m_0c = 0;
    m_50 = 0;
    m_54 = 0;
    m_48 = 0;
    m_49 = 0;
    m_40 = 0;
    m_44 = 0;
    m_4c = 0x70000000;
}

// @func 0x0063d1a0 sym=_ZN14Unk_Hud14c8258D0Ev
// @func 0x0063d190 sym=_ZN14Unk_Hud14c8258D2Ev
Unk_Hud14c8258::~Unk_Hud14c8258()
{
}

// @func 0x0063be90 sym=_ZN14Unk_Hud14c82585vf_38Ev
// Slot +0x38: hides the element and resumes the clocks when it paused them.
void Unk_Hud14c8258::vf_38()
{
    m_0c = 0;
    m_48 = 0;
    g_162d0a9 = 0;
    m_4c = 0x70000000;
    if (m_49) {
        m_49 = 0;
        HudMisc_Clocks()[0].sub_0a74da0();
        HudMisc_Clocks()[1].sub_0a74da0();
    }
}

// @func 0x0063bef0 sym=_ZN14Unk_Hud14c825811sub_063bef0Ev
// Clears m_48.  No references.
void Unk_Hud14c8258::sub_063bef0()
{
    m_48 = 0;
}

// @func 0x0063bf00 sym=_ZN14Unk_Hud14c82585vf_48Ejjb
// Slot +0x48: shows entry b of table a.  With 'alt' the table is LookupPointer(0x3c59783c)
// (count +0, 0x18-byte entries at +8, pointer +0x10 must be set), else 0x39459791 (word +8 is
// the entry count).  Hidden (m_0c = 0) when g_156a488 +0x2eb4 is 0 or the entry does not exist.
void Unk_Hud14c8258::vf_48(uint32_t a, uint32_t b, bool alt)
{
    bool found = false;
    if (*(const int32_t*)((const uint8_t*)g_156a488 + 0x2eb4) != 0) {
        m_50 = 0;
        m_54 = 0;
        if (alt) {
            const uint8_t* pTable = (const uint8_t*)LookupPointer(0x3c59783c);
            if (pTable != NULL && a < *(const uint32_t*)pTable &&
                *(void* const*)(*(const uint8_t* const*)(pTable + 8) + (uint64_t)a * 0x18 + 0x10) != NULL) {
                m_40 = a;
                m_44 = b;
                m_4a = 1;
                found = true;
            }
        } else {
            m_4a = 0;
            const uint8_t* pTable = (const uint8_t*)LookupPointer(0x39459791);
            if (a < *(const uint32_t*)pTable &&
                b < *(const uint32_t*)(*(const uint8_t* const*)(pTable + 8) + (uint64_t)a * 0x18 + 8)) {
                m_40 = a;
                m_44 = b;
                found = true;
            }
        }
    }
    if (found) {
        m_48 = 1;
        g_162d0a9 = 1;
        m_4c = HudMisc_Clocks()[3].m_frame;
    } else {
        m_0c = 0;
    }
}

// @func 0x0063bfd0 sym=_ZN14Unk_Hud14c825811sub_063bfd0Ev
// Pauses the clocks [0] and [1] once while the element is active.  Caller hud.cpp 0x610ce0.
void Unk_Hud14c8258::sub_063bfd0()
{
    if (m_49 || m_0c == 0)
        return;
    m_49 = 1;
    HudMisc_Clocks()[0].sub_0a74d90();
    HudMisc_Clocks()[1].sub_0a74d90();
}

// @func 0x0063c010 sym=_ZN14Unk_Hud14c82585vf_10Ev
// Slot +0x10 while active: sub_0bc8410(0, 0x97, 30 frames, 1, 1.0).  When paused, 2.5 s after
// the start frame the start is cleared; with no start pending and m_48 set, joypad command
// 0x471acd7a (pad at g_1524a70.field_18 +0x830) hides the element through slot +0x38.
void Unk_Hud14c8258::vf_10()
{
    if (m_0c == 0)
        return;
    // UNRESOLVED: the type of the second word; the frame count sits in an 8-byte slot [V 0x63c03e].
    struct { int32_t value; uint32_t unk; } frames;
    frames.value = 0x1e;
    sub_0bc8410(0, 0x97, &frames.value, 1, 1.0f);
    const int32_t start = m_4c;
    if (m_49) {
        if (start != 0x70000000) {
            if (!((float)(HudMisc_Clocks()[3].m_frame - start) / 300.0f > 2.5f))
                return;
            m_4c = 0x70000000;
        }
    } else if (start != 0x70000000) {
        return;
    }
    if (m_48 && sub_0a44b40((Unk_Joypad*)((uint8_t*)g_1524a70.field_18 + 0x830), 0x471acd7a, false))
        vf_38();
}

// ---------------------------------------------------------------------------
// Unk_Hud14c82b8: element 0x4000000 with a texture reference from the layout +0x98.
// ---------------------------------------------------------------------------
// Unk_Hud14c82b8: declared in unk/game-hud.h (render-44 section).

// @func 0x0063c770 sym=_ZN14Unk_Hud14c82b8C2EPKh
Unk_Hud14c82b8::Unk_Hud14c82b8(const uint8_t* pLayout)
{
    // Q14: m_40 is cleared before the element words, as the image stores +0x40.. before +0x08.
    m_40.m_words[0] = 0;
    m_40.m_words[1] = 0;
    m_40.m_index = 0xffffffffu;
    m_08 = 0x4000000;
    m_0c = 0;
    m_50 = 0.0f;
    m_54 = 0;
    m_40 = sub_0af6800((void*)(pLayout + 0x98));
}

// @func 0x0063d1c0 sym=_ZN14Unk_Hud14c82b8D0Ev
// @func 0x0063d1b0 sym=_ZN14Unk_Hud14c82b8D2Ev
Unk_Hud14c82b8::~Unk_Hud14c82b8()
{
}

// @func 0x0063c7f0 sym=_ZN14Unk_Hud14c82b85vf_48Eb
// Slot +0x48: stores b; when inactive, starts (m_50 = 0, active, state 0).
void Unk_Hud14c82b8::vf_48(bool b)
{
    m_54 = b;
    if (m_0c == 0) {
        m_50 = 0.0f;
        m_0c = 1;
        m_4c = 0;
    }
}

// @func 0x0063c810 sym=_ZN14Unk_Hud14c82b85vf_50Ev
// Slot +0x50: state 2 (hide when the time runs out), time reset.
void Unk_Hud14c82b8::vf_50()
{
    m_4c = 2;
    m_50 = 0.0f;
}

// @func 0x0063c820 sym=_ZN14Unk_Hud14c82b85vf_10Ev
// Slot +0x10: unless done, adds clock [1]'s ticks / 300 to m_50; past the layout's duration
// (*(layout +0x730) +0xc) the time is reset, state 2 hides the element and the state becomes 1.
void Unk_Hud14c82b8::vf_10()
{
    if (m_4c == 1)
        return;
    m_50 = (float)HudMisc_Clocks()[1].field_1c / 300.0f + m_50;
    const uint8_t* pRec = *(const uint8_t* const*)(HudMisc_Layout() + 0x730);
    if (m_50 > *(const float*)(pRec + 0xc)) {
        m_50 = 0.0f;
        if (m_4c == 2)
            m_0c = 0;
        m_4c = 1;
    }
}

// INFERRED file-local view of the layout record at *(layout +0x730), read by Unk_Hud14c82b8
// (vf_10 0x63c820, vf_18 0x63c8a0).  Only the fields those two read are laid out.
struct Unk_HudMiscRec730
{
    Unk_HudVec2      m_00;         // +0x000 [V] bar end position; x is scaled by time / m_0c
    uint8_t          pad_008[4];
    float            m_0c;         // +0x00c [V] duration in seconds
    uint8_t          pad_010[0xc];
    uint32_t         m_1c;         // +0x01c [V] text id (common text db)
    uint32_t         m_20;         // +0x020 [V] text id used when m_54 is set
    uint32_t         m_24;         // +0x024 [V] text id used when m_54 is clear
    Unk_NdHudTextBox m_28;         // +0x028 [V]
    Unk_HudVec2      m_58;         // +0x058 [V] offset of the m_28 text
    Unk_NdHudTextBox m_60;         // +0x060 [V]
    Unk_HudVec2      m_90;         // +0x090 [V] offset of the m_60 text
    uint8_t          pad_098[0x10];
    Unk_HudVec2      m_a8;         // +0x0a8 [V] bar size
    Unk_HudVec2      m_b0;         // +0x0b0 [V] bar offset
    Unk_Vec4f        m_b8;         // +0x0b8 [V] bar colour
    Unk_NdHudSprite  m_c8;         // +0x0c8 [V]
    uint8_t          pad_11c[0xc];
    Unk_NdHudSprite  m_128;        // +0x128 [V] drawn only while m_54 is clear
};
static_assert(offsetof(Unk_HudMiscRec730, m_28) == 0x28, "m_28");
static_assert(offsetof(Unk_HudMiscRec730, m_b8) == 0xb8, "m_b8");
static_assert(offsetof(Unk_HudMiscRec730, m_128) == 0x128, "m_128");

// @func 0x0063c8a0 sym=_ZN14Unk_Hud14c82b84DrawEPv
// Slot +0x18: a bar (texture m_40) whose length grows with m_50 / duration, two sprites (the
// second only while m_54 is clear) and two texts.
void Unk_Hud14c82b8::Draw(void* p)
{
    const Unk_HudMiscRec730* pRec = *(const Unk_HudMiscRec730* const*)(HudMisc_Layout() + 0x730);
    Unk_HudVec2 pos = pRec->m_00;
    pos.x = m_50 / pRec->m_0c * pos.x;
    Unk_HudVec2 barPos;
    barPos.x = pos.x + pRec->m_b0.x;
    barPos.y = pos.y + pRec->m_b0.y;
    Unk_Vec4f color = pRec->m_b8;
    Unk_HudVec2 dir = {0.0f, 1.0f};
    Unk_HudVec2 uv0 = {0.0f, 0.0f};
    Unk_HudVec2 uv1 = {1.0f, 1.0f};
    sub_0af6c00(p, m_40, &color, false, true, barPos, pRec->m_a8, dir, uv0, uv1);
    sub_0af69d0(NULL, (Unk_NdHudSprite*)&pRec->m_c8, &pos, 1.0f);
    if (!m_54)
        sub_0af69d0(NULL, (Unk_NdHudSprite*)&pRec->m_128, &pos, 1.0f);

    // [V] The looked-up text is passed both as the format and as its one argument
    // (rdx == rcx at 0x63c9bb / 0x63ca24), not with a "%s" format.
    Unk_HudVec2 off;
    off.x = pos.x + pRec->m_58.x;
    off.y = pos.y + pRec->m_58.y;
    const char* pText = sub_0be50f0(&g_1a89460, pRec->m_1c);
    sub_0af5c70(&pRec->m_28, &off, 1.0f, pText, pText);

    Unk_HudVec2 off2;
    off2.x = pos.x + pRec->m_90.x;
    off2.y = pos.y + pRec->m_90.y;
    pText = sub_0be50f0(&g_1a89460, m_54 ? pRec->m_20 : pRec->m_24);
    sub_0af5c70(&pRec->m_60, &off2, 1.0f, pText, pText);
}

// ---------------------------------------------------------------------------
// Unk_Hud14c8320: element 0x10000000 owning a ray-cast job at +0x40.
// ---------------------------------------------------------------------------
// Unk_Hud14c8320: declared in unk/game-hud.h (render-44 section).

// @func 0x0063ca40 sym=_ZN14Unk_Hud14c8320C2Ev
Unk_Hud14c8320::Unk_Hud14c8320()
{
    sub_0935bc0((Unk_CastJob*)m_job);
    m_08 = 0x10000000;
}

// @func 0x0063d1f0 sym=_ZN14Unk_Hud14c8320D0Ev
// @func 0x0063d1d0 sym=_ZN14Unk_Hud14c8320D2Ev
Unk_Hud14c8320::~Unk_Hud14c8320()
{
    sub_0927c10((Unk_CastJob*)m_job);
}

// @func 0x0063d220 sym=_ZN14Unk_Hud14c83205vf_10Ev
void Unk_Hud14c8320::vf_10()
{
}

// INFERRED file-local view of an entry of the list at *(layout(module 0x863652c5) +0x58) +0x168,
// read by Unk_Hud14c8320::vf_18 only.
struct Unk_HudMiscIconEntry
{
    uint32_t              m_00;        // +0x00 [V] id compared with the object's +0x26b0
    uint8_t               pad_04[8];
    uint8_t               m_0c[0x10];  // +0x0c [V] texture source (sub_0af9d10); size INFERRED
    Unk_HudRect           m_1c;        // +0x1c [V] passed to sub_0af8100
    uint8_t               pad_3c[0xb4];
    Unk_HudMiscIconEntry* m_f0;        // +0xf0 [V] next
};
static_assert(offsetof(Unk_HudMiscIconEntry, m_f0) == 0xf0, "m_f0");

// @func 0x0063ca90 sym=_ZN14Unk_Hud14c83204DrawEPv
// Slot +0x18: collects the previous visibility ray cast (camera 0 to the object at
// (g_15ffd00 +0x568) +0x2650; alpha 0.5 when it hit something), draws the icon of the list
// entry whose id is the object's +0x26b0 at the object's screen position (fading in from
// distance 3 to 5), then kicks the next ray cast.  Roles INFERRED.
void Unk_Hud14c8320::Draw(void* p)
{
    Unk_CastJob* pJob = (Unk_CastJob*)m_job;
    Unk_HudQuadState state;
    state.m_batch = p;
    *(uint64_t*)state.pad_08 = 0;
    bool show = false;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    float visAlpha;
    if (sub_0935fa0(pJob)) {
        sub_0927f80(pJob);
        visAlpha = sub_09367e0(pJob, 0) == 0 ? 1.0f : 0.5f;   // table {0.5, 1.0} at 0x10fdde0
        sub_0935fc0(pJob);
        show = true;
    } else {
        visAlpha = 1.0f;
    }

    uint8_t* pObj = *(uint8_t* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const uint8_t* pLayout = (const uint8_t*)LookupPointerInModule(kHudLayoutSid, 0x863652c5);
    if (pLayout == NULL || *(const float*)(pObj + 0x26b4) <= 0.0f)
        show = false;
    BoundFrame* pFrame = (BoundFrame*)(pObj + 0x2650);
    const int32_t screen = *(const int32_t*)((const uint8_t*)g_15ffd00 + 0x508);
    Locator loc = pFrame->GetLocatorWs();
    Unk_Vec4f pos;
    UnkR_Store(pos, loc.m_pos.m);
    Unk_NdHudScreenMarker marker;
    sub_0af7260(&marker, screen, &pos, false, 0.0f, 0.0f);

    // Original bug kept: pLayout is dereferenced here even when the lookup returned NULL [V 0x63cbad].
    const Unk_HudMiscIconEntry* pEntry =
        *(const Unk_HudMiscIconEntry* const*)(*(const uint8_t* const*)(pLayout + 0x58) + 0x168);
    if (pEntry != NULL) {
        float a = (marker.m_34 + -3.0f) * 0.5f;
        a = a > 0.0f ? a : 0.0f;
        a = a < 1.0f ? a : 1.0f;
        a = a + (1.0f - a) * 0.0f;   // [V] kept: a lerp with factor 0 (0x63cbfa..0x63cc02)
        a = a > 0.0f ? a : 0.0f;
        a = a < 1.0f ? a : 1.0f;
        a = a * visAlpha;
        const uint32_t id = *(const uint32_t*)(pObj + 0x26b0);
        while (pEntry != NULL && pEntry->m_00 != id)
            pEntry = pEntry->m_f0;
        if (pEntry != NULL && show && marker.m_3c == 0 && sub_0af9d10(&state, (void*)pEntry->m_0c, NULL)) {
            Unk_HudVec2 off;
            off.x = marker.m_00.m[0];
            off.y = marker.m_00.m[1];
            Unk_Vec4f color;
            color.m[0] = 1.0f;
            color.m[1] = 1.0f;
            color.m[2] = 1.0f;
            color.m[3] = a;
            Unk_Vec4f color1 = {{1.0f, 1.0f, 1.0f, 1.0f}};
            Unk_HudQuad quad;
            sub_0af8100(&quad, &pEntry->m_1c, &off, &color, &color1);
            sub_0af9970(&state, &quad, 1.0f);
            sub_0af9ab0(&state, false);
        }
    }

    sub_0935c70(pJob, 1, 1, 0, 0, 0, 0);
    Unk_CastIgnoreHandle ignore;
    ignore.field_00 = 0;
    ignore.field_08 = 0;
    sub_0936160(pJob, 0x10001a, 0, &ignore);
    const Locator cam = sub_074a020(0);
    const Unk_Vec4 from = cam.m_pos;
    loc = pFrame->GetLocatorWs();
    const Unk_Vec4 to = loc.m_pos;
    sub_0935fd0(pJob, 0, &from, &to);
    sub_0935e50(pJob, "", 0, "", 1);
}

// ---------------------------------------------------------------------------
// Unk_Hud14c8378: element 0x20000000, active only while listen mode is enabled.
// ---------------------------------------------------------------------------
// Unk_Hud14c8378: declared in unk/game-hud.h (render-44 section).

// @func 0x0063cdd0 sym=_ZN14Unk_Hud14c8378C2Ev
Unk_Hud14c8378::Unk_Hud14c8378()
{
    m_08 = 0x20000000;
}

// @func 0x0063d240 sym=_ZN14Unk_Hud14c8378D0Ev
// @func 0x0063d230 sym=_ZN14Unk_Hud14c8378D2Ev
Unk_Hud14c8378::~Unk_Hud14c8378()
{
}

// @func 0x0063ce00 sym=_ZN14Unk_Hud14c83785vf_10Ev
void Unk_Hud14c8378::vf_10()
{
}

// @func 0x0063ce10 sym=_ZN14Unk_Hud14c83785vf_40Ev
// Slot +0x40: listen mode (g_178c858) enabled for screen 0 and the base test.
bool Unk_Hud14c8378::vf_40()
{
    bool active = false;
    if (((const Unk_ListenMode*)g_178c858)->sub_0a9d5e0(0))
        active = Unk_NdHudElement::vf_40();
    return active;
}

// INFERRED file-local view of the screen-point list at (g_15ffd00 +0x568) [V 0x63ce86]:
// count at +0x1230, 16-byte points from +0x1240.
struct Unk_HudMiscPoints568
{
    uint8_t   pad_0000[0x1230];
    uint32_t  m_count;           // +0x1230 [V]
    uint8_t   pad_1234[0xc];
    Unk_Vec4f m_points[1];       // +0x1240 [V] m_count entries
};
// INFERRED file-local view of the layout record at layout +0x738 (LookupPointerInModule with
// module 0x863652c5), read by Unk_Hud14c8378::vf_18 only.
struct Unk_HudMiscRec738
{
    float       m_rect[4];       // +0x00 [V] w, h, x, y; scaled by the marker scale
    Unk_HudVec2 m_10;            // +0x10 [V] offset added to the marker position
    uint8_t     m_18[1];         // +0x18 [V] texture source passed to sub_0af9d10
};

// @func 0x0063ce40 sym=_ZN14Unk_Hud14c83784DrawEPv
// Slot +0x18: one textured quad per point of the list, projected with sub_0af7260 (camera 0),
// skipped when the point is off screen; alpha = listen fade * g_1526220 * (1 - clamp(distance -
// listen range end, 0, 1)).
void Unk_Hud14c8378::Draw(void* p)
{
    Unk_HudQuadState state;
    state.m_batch = p;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);

    const Unk_HudMiscPoints568* pList =
        *(const Unk_HudMiscPoints568* const*)((const uint8_t*)g_15ffd00 + 0x568);
    const Unk_HudMiscRec738* pRec = *(const Unk_HudMiscRec738* const*)(
        (const uint8_t*)LookupPointerInModule(kHudLayoutSid, 0x863652c5) + 0x738);
    const Unk_ListenMode* pListen = (const Unk_ListenMode*)g_178c858;
    float fade = pListen->sub_0a9d5e0(0) ? pListen->m_fade[0] : 0.0f;

    for (uint32_t i = 0; i < pList->m_count; i++) {
        Unk_NdHudScreenMarker marker;
        sub_0af7260(&marker, 0, &pList->m_points[i], false, 0.0f, 0.0f);
        if (marker.m_3c != 0)
            continue;
        float t = marker.m_34 - pListen->m_settings[0].m_00;
        t = 1.0f < t ? 1.0f : t;
        t = 0.0f > t ? 0.0f : t;
        Unk_Vec4f color;
        color.m[0] = 1.0f;
        color.m[1] = 1.0f;
        color.m[2] = 1.0f;
        color.m[3] = fade * g_1526220 * (1.0f - t);
        if (!sub_0af9d10(&state, (void*)pRec->m_18, NULL))
            continue;
        Unk_HudRect rect;   // only w, h, x, y are read by sub_0af8210
        rect.m_w = pRec->m_rect[0] * marker.m_38;
        rect.m_h = pRec->m_rect[1] * marker.m_38;
        rect.m_x = pRec->m_rect[2] * marker.m_38;
        rect.m_y = pRec->m_rect[3] * marker.m_38;
        Unk_HudVec2 off;
        off.x = pRec->m_10.x + marker.m_00.m[0];
        off.y = pRec->m_10.y + marker.m_00.m[1];
        Unk_HudVec2 uv0 = {0.0f, 0.0f};
        Unk_HudVec2 uv1 = {1.0f, 1.0f};
        Unk_Vec4f color1;
        color1.m[0] = color1.m[1] = color1.m[2] = color1.m[3] = 1.0f;
        Unk_HudQuad quad;
        sub_0af8210(&quad, &rect, &off, &color, &uv0, &uv1, &color1);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
}

// ---------------------------------------------------------------------------
// Unk_Hud14c83d0: a timer (layout record +0x70: text boxes +0 / +8, offset +0x10, sprite
// +0x18).  Constructed inline by hud.cpp 0x611f10.
// ---------------------------------------------------------------------------
// Unk_Hud14c83d0: declared in unk/game-hud.h (render-44 section).

// @func 0x0063d0b0 sym=_ZN14Unk_Hud14c83d0D0Ev
// @func 0x0063d0a0 sym=_ZN14Unk_Hud14c83d0D2Ev
Unk_Hud14c83d0::~Unk_Hud14c83d0()
{
}

// @func 0x0063d0c0 sym=_ZN14Unk_Hud14c83d05vf_10Ev
void Unk_Hud14c83d0::vf_10()
{
}

// @func 0x00639f50 sym=_ZN14Unk_Hud14c83d04DrawEPv
// Slot +0x18: the sprite, then "%02i:%02i" (minutes, seconds) and "%03i" (hundredths) of m_40
// ticks.  p is not read.
void Unk_Hud14c83d0::Draw(void* p)
{
    (void)p;
    const uint8_t* pLayout = HudMisc_Layout();
    const uint8_t* pRec = *(const uint8_t* const*)(pLayout + 0x70);
    sub_0af69d0(NULL, *(Unk_NdHudSprite* const*)(pRec + 0x18), (const Unk_HudVec2*)(pRec + 0x10), 1.0f);
    const float t = (float)m_40 / 300.0f;
    const uint32_t secs = (uint32_t)t;
    pRec = *(const uint8_t* const*)(pLayout + 0x70);
    const uint32_t hundredths = (uint32_t)((t - (float)secs) * 100.0f);
    sub_0af5c70(*(const Unk_NdHudTextBox* const*)pRec, (const Unk_HudVec2*)(pRec + 0x10), 1.0f, "%02i:%02i",
                secs / 60, secs % 60);
    pRec = *(const uint8_t* const*)(pLayout + 0x70);
    sub_0af5c70(*(const Unk_NdHudTextBox* const*)(pRec + 8), (const Unk_HudVec2*)(pRec + 0x10), 1.0f, "%03i",
                hundredths);
}

// ---------------------------------------------------------------------------
// Unk_Hud14c8428: a text line (layout record +0x88: offset +0, text boxes +8 / +0x10, sprite
// +0x18).  Constructed inline by hud.cpp 0x611f10.
// ---------------------------------------------------------------------------
// Unk_Hud14c8428: declared in unk/game-hud.h (render-44 section).

// @func 0x0063d0e0 sym=_ZN14Unk_Hud14c8428D0Ev
// @func 0x0063d0d0 sym=_ZN14Unk_Hud14c8428D2Ev
Unk_Hud14c8428::~Unk_Hud14c8428()
{
}

// @func 0x0063d0f0 sym=_ZN14Unk_Hud14c84285vf_10Ev
void Unk_Hud14c8428::vf_10()
{
}

// @func 0x0063a010 sym=_ZN14Unk_Hud14c84284DrawEPv
// Slot +0x18: the sprite, the common-text string m_40 ("%s") and the number m_44 ("%i").  p is
// not read.
void Unk_Hud14c8428::Draw(void* p)
{
    (void)p;
    const uint8_t* pLayout = HudMisc_Layout();
    const uint8_t* pRec = *(const uint8_t* const*)(pLayout + 0x88);
    sub_0af69d0(NULL, *(Unk_NdHudSprite* const*)(pRec + 0x18), (const Unk_HudVec2*)pRec, 1.0f);
    pRec = *(const uint8_t* const*)(pLayout + 0x88);
    const Unk_NdHudTextBox* pBox = *(const Unk_NdHudTextBox* const*)(pRec + 8);
    const char* pText = sub_0be50f0(&g_1a89460, m_40);
    sub_0af5c70(pBox, (const Unk_HudVec2*)pRec, 1.0f, "%s", pText);
    pRec = *(const uint8_t* const*)(pLayout + 0x88);
    sub_0af5c70(*(const Unk_NdHudTextBox* const*)(pRec + 0x10), (const Unk_HudVec2*)pRec, 1.0f, "%i", m_44);
}
