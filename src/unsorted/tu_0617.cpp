// tu_0617.cpp
//
// TU 617 (0x621c30..0x6259eb, 42 functions; 42 reconstructed here).  Reconstruction by render-50,
// continued by render-72 and render-80.
// The only path string of the TU is the inlined header shared/src/ndlib/render/gui/hud-draw-queue.h,
// which is not the TU's own file, so the path is unknown; db/curated/tu_modules.csv places it in
// game/render/gui by neighbour interpolation (between TU 616 and TU 618).
//
// HUD elements constructed by hud.cpp's ReadConfigFile (0x611f10): the grenade indicator
// (Unk_HudGrenadeIndicator, unk/render.h), the event element Unk_Hud14c7dd8 (unk/game-hud.h) and
// the element base Unk_Hud14c7ed0 with its subclasses Unk_Hud14c7e68 / Unk_Hud14c7f38
// (unk/render.h).  Names are placeholders; roles INFERRED.
//
// render-72 added 13 functions: the event element's update 0x621f80 and its type slots 0x622420 (3),
// 0x623670 (2), 0x623820 (5), 0x623d60 / 0x6240c0 (6), 0x624340 (4); the element base's update
// 0x6248f0 (smoothed offset m_60, new field) and draw 0x624ce0 (a texture quad, or two queued
// HudDrawQueue items of type 0x303f through the out-of-line PushItem 0x625300; message 'Cannot
// find hud reticle config for weapon' [N]); 0x624bb0 (weapon id of the player or net player:
// vf_50 returns uint32_t, 0x6c48a0 returns eax); Unk_Hud14c7f38's slot +0x18 (a Draw override that
// ends in the base draw; was declared as a new slot vf_18) 0x625530 and slot +0x28 0x625710.
// Layout records (layout +0x60, the item list layout +0x58 -> +0x168 / next +0xf0, the reticle
// entries of vf_48) are read through byte offsets; roles INFERRED.
//
// render-80 added 0x622790, the type 1 event slot +0x68: background quad, then two three-slot
// loops (unrolled in the image) of sub_0626e30 / sub_06274b0 with per-slot quarter masks of the
// counts m_0c / m_04 (the "float compares" were the unrolled slot positions).
#include <stddef.h>
#include <stdint.h>

#include "unk/game-hud.h"   // Unk_Hud14c7dd8, HudGameState, HudEventRec
#include "unk/joint-modifiers.h"   // Clock* sub_0a74fc0()
#include "unk/process.h"    // Clock
#include "unk/render.h"     // Unk_HudGrenadeIndicator, Unk_Hud14c7ed0.., g_15ffd00, sub_0af7260, sub_0af6de0
#include "unk/script.h"     // LookupPointer
#include "unk/startup.h"    // g_1524a70
#include "unk/text.h"       // sub_0be50f0, g_1a89460
#include "unk/assert.h"     // RECON_ASSERTF
#include "unk/bound-frame.h"   // BoundFrame, Locator, UnkQ_*
#include "unk/camera.h"     // sub_0748060, sub_074a020
#include "unk/game-ai.h"    // GetPlayer
#include "unk/game-net.h"   // GetMeNetPlayerTracker, sub_0388fc0, g_15d5d40, Unk_NetIsNetGame
#include "unk/game-object.h"   // Character
#include "unk/game-player.h"   // sub_0510f50, sub_046ef40
#include "unk/game-weapon.h"   // sub_06c49b0
#include "unk/level.h"      // g_181a770
#include "unk/msg.h"        // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/ndlib-gui.h"  // g_181db90, Unk_HudDrawItem303f
#include "unk/ndlib-io.h"   // g_179f820
#include "unk/sfx-process.h"   // sub_07033f0
#include "unk/simd-vec.h"   // UnkV_*, sub_0cd17e0
#include "unk/sce-net.h"    // g_16e6300 (icon manager)
#include <string.h>         // memcpy
#include <math.h>           // sinf (_FSin) (render-80)

// Same TU (0x624bb0, defined below): the weapon id of the screen's player (or of the net player),
// 0 without one.
uint32_t sub_0624bb0(uint32_t screen, bool b);
// Same TU (0x625300, defined below): out-of-line HudDrawQueue::PushItem of a type 0x303f item.
void sub_0625300(Unk_HudDrawQueue* pQueue, const Unk_HudDrawItem303f* pItem);

// TU 617 statics (initialised by 0x625990).  g_1600230 / g_1600240 are written only there; their
// types are INFERRED from the stores (a word and two vectors).
Unk_HudTexRef g_1600260;
Unk_HudTexRef g_160026c;
uint32_t  g_1600230;
Unk_Vec4f g_1600240[2];

// @func 0x00621c30
// Element bit 0x800; m_28 = the size vector at *(pDef +0x38).  [V]
Unk_HudGrenadeIndicator::Unk_HudGrenadeIndicator(const void* pDef)
{
    Angle1c() = 0.0f;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_4c = 0;
    m_54 = 0;
    m_55 = false;
    m_08 = 0x800u;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    Size28() = **(const Unk_HudVec2* const*)((const uint8_t*)pDef + 0x38);
}

// @func 0x00621c80
void Unk_HudGrenadeIndicator::vf_48()
{
    m_55 = true;
    m_4c = g_1524a70.field_18->field_90.m_frame;
}

// @func 0x00621ca0
// Projects the point (camera a, clamped to the screen edge, margin 32) and places the indicator 80
// pixels inside the marker along its direction.  [V]
void sub_0621ca0(Unk_HudGrenadeIndicator* p, uint32_t a, void* b, uint32_t c, uint32_t d, void* e, float f,
                 uint32_t g)
{
    Unk_NdHudScreenMarker marker;
    sub_0af7260(&marker, a, (const Unk_Vec4f*)b, true, 32.0f, 32.0f);
    const __m128 dir = UnkR_Load(marker.m_10);
    const __m128 pos = _mm_sub_ps(UnkR_Load(marker.m_00), _mm_mul_ps(dir, _mm_setr_ps(80.0f, 80.0f, 0.0f, 0.0f)));
    const __m128 neg = _mm_xor_ps(dir, _mm_set1_ps(-0.0f));
    _mm_storel_pi((__m64*)&p->Pos20(), pos);
    p->Angle1c() = marker.m_30;
    p->m_30 = *(const Unk_Vec4f*)e;
    p->m_56 = (uint8_t)c;
    _mm_storel_pi((__m64*)&p->m_40, neg);
    p->m_54 = (uint8_t)d;
    p->m_48 = marker.m_34;
    p->m_57 = (uint8_t)g;
    p->m_50 = f;
}

// @func 0x00621d50
// No callers.  m_50 as an angle in radians: (90 - 180 * m_50) degrees.  [V]
float sub_0621d50(const Unk_HudGrenadeIndicator* p)
{
    return (p->m_50 * -180.0f + 90.0f) * 0.017453292f;
}

// @func 0x00621d70
// True while that angle is within 20 degrees (0.34906584 rad) of zero.  [V]
bool sub_0621d70(Unk_HudGrenadeIndicator* p)
{
    const float a = (p->m_50 * -180.0f + 90.0f) * 0.017453292f;
    return 0.34906584f > (a < 0.0f ? -a : a);
}

// @func 0x00621db0
// Two sprites with the null batch (the batch argument is not used): g_1600260 centred on m_20 with
// direction (0, 1), white unless m_56, then g_160026c rotated along m_40, 50 pixels back along it,
// in m_30.  With m_54 both alphas come from the layout (+0x38 -> +0x10).  The x of the position and
// direction is mirrored when the game's +0x2ece flag is set.  [V]
void Unk_HudGrenadeIndicator::Draw(void* pBatch)
{
    if (m_0c == 0)
        return;
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    const Unk_HudVec2 size = **(const Unk_HudVec2* const*)(pLayout + 0x38);
    Size28() = size;
    Unk_HudVec2 pos = Pos20();
    Unk_HudVec2 dir = m_40;
    const uint8_t* game = (const uint8_t*)g_1524a70.field_00;
    if (game[0x2ece] != 0)
    {
        pos.x = 1280.0f - pos.x;
        dir.x = -dir.x;
    }
    const float alpha = *(const float*)(*(const uint8_t* const*)(pLayout + 0x38) + 0x10);
    Unk_Vec4f color;
    if (m_56 != 0)
    {
        color = m_30;
    }
    else
    {
        color.m[0] = 1.0f;
        color.m[1] = 1.0f;
        color.m[2] = 1.0f;
        color.m[3] = 1.0f;
    }
    if (m_54 != 0)
        color.m[3] = alpha;
    const Unk_HudVec2 pos1 = {pos.x - size.x * 0.5f, pos.y - size.y * 0.5f};
    const Unk_HudVec2 up = {0.0f, 1.0f};
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    sub_0af6de0(NULL, g_1600260, &color, false, m_48, pos1, size, up, uv0, uv1);

    Unk_Vec4f color2 = m_30;
    if (m_54 != 0)
        color2.m[3] = alpha;
    const Unk_HudVec2 pos2 = {pos.x - dir.x * 50.0f, pos.y - dir.y * 50.0f};
    sub_0af6de0(NULL, g_160026c, &color2, true, m_48, pos2, Size28(), dir, uv0, uv1);
}

// @func 0x00621f40
// Element bit 0x400.  [V]
Unk_Hud14c7dd8::Unk_Hud14c7dd8()
{
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_08 = 0x400u;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
}

// @func 0x00621f70
void Unk_Hud14c7dd8::vf_38()
{
}

// Type 6 event: sub_07a0260 (level manager) on the string id of the name in the event's slot record
// (g_156abe0 + m_24 * 0x21c0 + m_28 * 0x48, +0xbb90 when sub_0626d10, else +0x12d0).  [V]
static inline bool Tu617_EventLevelTest(const HudEventRec* pEv)
{
    Unk_LevelMgr* pLevelMgr = g_1524a70.field_48;
    const uint8_t* pBase = g_156abe0 + (int64_t)pEv->m_24 * 0x21c0;
    const int64_t k = pEv->m_28;
    const char* const* ppName = sub_0626d10() ? (const char* const*)(pBase + k * 0x48 + 0xbb90)
                                              : (const char* const*)(pBase + k * 0x48 + 0x12d0);
    return sub_07a0260(pLevelMgr, StringToStringId(*ppName, true));
}

// @func 0x00621f80
// Update of the event queue (HudGameState::m_events, ticks of 1/300 s).  While player 0 is in state
// 0x3494d726 the current event's end is only clamped to now + 150.  Otherwise a type 6 event that
// has neither m_2c nor m_2d gets m_2d from the level test, start m_18 = now and end now + 300 *
// layout +0x2f0 seconds; a type 6 event with m_2d is kept only while the test holds.  The current
// event is dropped (the queue shifts down) when it ended 75 ticks ago, when that test fails, or when
// it is older than 30 seconds (m_10); the next one then gets m_10 = m_18 = now and an end from its
// type's duration (layout +0x58, -, +0x36c, +0x234, +0x124, +0x2f0 for types 1..6, 0 otherwise);
// type 3 also spawns sound 0xb080e530.  [V]
void Unk_Hud14c7dd8::vf_10()
{
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x60);
    HudGameState* gs = g_15ffd00->m_gameState;
    int32_t now = sub_0a74fc0()->m_frame;
    if (GetPlayer(0) != NULL && sub_0a7f240(GetPlayer(0)) == 0x3494d726)
    {
        if (gs->m_numEvents != 0)
        {
            int32_t end = now + 150;
            if (end > gs->m_events[0].m_14)
                end = gs->m_events[0].m_14;
            gs->m_events[0].m_14 = end;
        }
        return;
    }
    if (gs->m_numEvents == 0)
        return;
    HudEventRec* pEv = &gs->m_events[0];
    bool keep = true;
    if (pEv->m_30 == 6 && pEv->m_2d == 0 && pEv->m_2c == 0)
    {
        pEv->m_2d = Tu617_EventLevelTest(pEv);
        pEv->m_18 = now;
        pEv->m_14 = (int32_t)(*(const float*)(pL + 0x2f0) * 300.0f) + now;
    }
    if (pEv->m_30 == 6 && pEv->m_2d != 0)
        keep = Tu617_EventLevelTest(pEv);
    if (!(pEv->m_14 + 75 < now) && keep)
    {
        const float secs = (float)(now - pEv->m_10) / 300.0f;
        if (!(secs > 30.0f))
            return;
    }
    const uint32_t n = (uint32_t)(gs->m_numEvents - 1);
    gs->m_numEvents = (int32_t)n;
    memcpy(&gs->m_events[0], &gs->m_events[1], (size_t)n * sizeof(HudEventRec));
    if (gs->m_numEvents == 0)
        return;
    float duration = 0.0f;
    switch (gs->m_events[0].m_30)
    {
    case 1:
        duration = *(const float*)(pL + 0x58);
        break;
    case 3:
    {
        duration = *(const float*)(pL + 0x36c);
        alignas(16) uint8_t info[0x220];
        sub_07033f0(info, 0xb080e530, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        break;
    }
    case 4:
        duration = *(const float*)(pL + 0x234);
        break;
    case 5:
        duration = *(const float*)(pL + 0x124);
        break;
    case 6:
        duration = *(const float*)(pL + 0x2f0);
        break;
    }
    gs->m_events[0].m_14 = (int32_t)(duration * 300.0f) + now;
    gs->m_events[0].m_18 = now;
    gs->m_events[0].m_10 = now;
}

// The event is current until 75 ticks (1/300 s) after its end frame m_14.  [V 0x6222dd..0x6222f2]
static inline bool Tu617_EventCurrent(const HudGameState* gs, const Clock* pClock)
{
    return gs->m_numEvents != 0 && gs->m_events[0].m_14 + 75 > pClock->m_frame;
}

// @func 0x006222a0
// Slot +0x30: a current type-6 event without m_2c goes to slot +0x60.  [V]
void Unk_Hud14c7dd8::vf_30(void* pWin)
{
    g_15ffd00->SetDisplayWindowAspect((Unk_WindowContext*)pWin, true, 0, 1, 400.0f);
    HudGameState* gs = g_15ffd00->m_gameState;
    const Clock* pClock = sub_0a74fc0();
    if (!Tu617_EventCurrent(gs, pClock) || gs->m_events[0].m_30 != 6 || gs->m_events[0].m_2c != 0)
        return;
    vf_60(&gs->m_events[0]);
}

// @func 0x00622330
// Slot +0x18: dispatches the current event by type (1..6; type 6 only without m_2c).  [V]
void Unk_Hud14c7dd8::Draw(void* pWin)
{
    g_15ffd00->SetDisplayWindowAspect((Unk_WindowContext*)pWin, true, 0, 1, 400.0f);
    HudGameState* gs = g_15ffd00->m_gameState;
    const Clock* pClock = sub_0a74fc0();
    if (!Tu617_EventCurrent(gs, pClock))
        return;
    HudEventRec* pEv = &gs->m_events[0];
    switch (gs->m_events[0].m_30)
    {
    case 1: vf_68(pWin, pEv); break;
    case 2: vf_78(pEv); break;
    case 3: vf_70(pEv); break;
    case 4: vf_50(pEv); break;
    case 5: vf_48(pEv); break;
    case 6:
        if (gs->m_events[0].m_2c == 0)
            vf_58(pEv);
        break;
    }
}

// @func 0x00622420
// Type 3 event (layout L = LookupPointer(0x9353ed16) +0x60): fade-in over L +0x364 seconds from m_18;
// during the last L +0x368 seconds before m_14 the alpha is (m_14 - now) / L +0x364 (sic: the fade-in
// length) and the position L +0x2f4 moves by (1 - alpha) * L +0x370.  Draws the background (material
// L +0x2fc, offset L +0x314, size L +0x30c, colour L +0x31c * alpha), then the record of the item
// list (layout +0x58 -> +0x168, next +0xf0, searched by m_00 without an end test) at L +0x32c +
// record +0x24, size +0x1c, uv +0x2c / +0x34, and, unless record +0xa4, the count m_04 - m_0c with
// text box L +0x334.  [V]
void Unk_Hud14c7dd8::vf_70(HudEventRec* pEv)
{
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    const uint8_t* pL = *(const uint8_t* const*)(pLayout + 0x60);
    Unk_HudVec2 pos = *(const Unk_HudVec2*)(pL + 0x2f4);
    float alpha = (float)(sub_0a74fc0()->m_frame - pEv->m_18) / 300.0f;
    const float fadeIn = *(const float*)(pL + 0x364);
    alpha = fadeIn > alpha ? alpha / fadeIn : 1.0f;
    const float left = (float)(pEv->m_14 - sub_0a74fc0()->m_frame) / 300.0f;
    if (*(const float*)(pL + 0x368) > left)
    {
        alpha = left / *(const float*)(pL + 0x364);
        const Unk_HudVec2* pMove = (const Unk_HudVec2*)(pL + 0x370);
        const float k = 1.0f - alpha;
        pos.x = pMove->x * k + pos.x;
        pos.y = pMove->y * k + pos.y;
    }
    const Unk_Vec4f color = {{1.0f, 1.0f, 1.0f, alpha}};
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudVec2 p0;
    if (sub_0af9d10(&state, (void*)(pL + 0x2fc), NULL))
    {
        const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x314);
        const Unk_HudVec2* pSize = (const Unk_HudVec2*)(pL + 0x30c);
        p0.x = pOff->x + pos.x;
        p0.y = pOff->y + pos.y;
        const Unk_HudVec2 p1 = {pSize->x + p0.x, pSize->y + p0.y};
        const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pL + 0x31c);
        const Unk_Vec4f c = {{color.m[0] * pTint->m[0], color.m[1] * pTint->m[1], color.m[2] * pTint->m[2],
                              color.m[3] * pTint->m[3]}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &c, &c, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    const uint8_t* pRec;
    const uint8_t* const* ppNext = (const uint8_t* const*)(*(const uint8_t* const*)(pLayout + 0x58) + 0x168);
    for (;;)
    {
        pRec = *ppNext;
        if (*(const int32_t*)pRec == pEv->m_00)
            break;
        ppNext = (const uint8_t* const*)(pRec + 0xf0);
    }
    if (sub_0af9d10(&state, (void*)(pRec + 0xc), NULL))
    {
        const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x32c);
        const Unk_HudVec2* pRecOff = (const Unk_HudVec2*)(pRec + 0x24);
        const Unk_HudVec2* pSize = (const Unk_HudVec2*)(pRec + 0x1c);
        p0.x = pos.x + pOff->x + pRecOff->x;
        p0.y = pos.y + pOff->y + pRecOff->y;
        const Unk_HudVec2 p1 = {pSize->x + p0.x, pSize->y + p0.y};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &color, &color, (const Unk_HudVec2*)(pRec + 0x2c),
                    (const Unk_HudVec2*)(pRec + 0x34), &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    if (pRec[0xa4] == 0)
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x334), &pos, alpha, "%d", pEv->m_04 - pEv->m_0c);
}

// render-80: the quarter mask of slot i for a count split into q = count / 4 (compared unsigned)
// and r = count % 4: all four quarters below q, the first r quarters at q, none above.  The
// switch is the packed byte table 0x070301 >> ((r - 1) * 8) in the image [V 0x622ac5..0x622af1].
static inline uint8_t Tu617_QuarterMask(uint32_t q, int32_t r, uint32_t i)
{
    if (q > i)
        return 0xf;
    if (q != i)
        return 0;
    switch (r)
    {
    case 1: return 1;
    case 2: return 3;
    case 3: return 7;
    default: return 0;
    }
}

// @func 0x00622790
// Type 1 event (L = layout +0x60; the quad state's batch is pWin): alpha and position as in the
// type 2 event (fade in over L +0x50 s from m_18; during the last L +0x54 s before m_14 alpha =
// left / L +0x50 and the position L +0x00 moves by (1 - alpha) * L +0x5c).  Draws the background
// (material L +0x08, offset L +0x20, size L +0x18, colour (1, 1, 1, alpha) * L +0x28); then with
// the sheet LookupPointer(0x068cd459) (not NULL-tested) three slots at L +0x00 + L +0x40 + i * L +0x48
// (size L +0x38, pulse (sin(2 pi frame / 300) + 1) * 0.5): sub_0626e30 with the quarter masks of
// m_0c and m_04 (material sheet +0x1c), then sub_06274b0 with cell +0x18 of the record
// sub_045a0d0(m_00) (material sheet; the record is not NULL-tested).  A slot with both masks 0 is
// skipped.  Roles INFERRED (counts shown as quarters of four-piece icons).  [V]
void Unk_Hud14c7dd8::vf_68(void* pWin, HudEventRec* pEv)
{
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x60);
    Unk_HudVec2 pos = *(const Unk_HudVec2*)pL;
    float alpha = (float)(sub_0a74fc0()->m_frame - pEv->m_18) / 300.0f;
    alpha = *(const float*)(pL + 0x50) > alpha ? alpha / *(const float*)(pL + 0x50) : 1.0f;
    const float left = (float)(pEv->m_14 - sub_0a74fc0()->m_frame) / 300.0f;
    if (*(const float*)(pL + 0x54) > left)
    {
        alpha = left / *(const float*)(pL + 0x50);
        const Unk_HudVec2* pMove = (const Unk_HudVec2*)(pL + 0x5c);
        const float k = 1.0f - alpha;
        pos.x = pos.x + pMove->x * k;
        pos.y = pos.y + pMove->y * k;
    }
    const Unk_Vec4f color = {{1.0f, 1.0f, 1.0f, alpha}};
    Unk_HudQuadState state;
    state.m_batch = pWin;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (sub_0af9d10(&state, (void*)(pL + 8), NULL))
    {
        const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x20);
        const Unk_HudVec2* pSize = (const Unk_HudVec2*)(pL + 0x18);
        const Unk_HudVec2 p0 = {pos.x + pOff->x, pos.y + pOff->y};
        const Unk_HudVec2 p1 = {pSize->x + p0.x, pSize->y + p0.y};
        const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pL + 0x28);
        const Unk_Vec4f c = {{color.m[0] * pTint->m[0], color.m[1] * pTint->m[1], color.m[2] * pTint->m[2],
                              color.m[3] * pTint->m[3]}};
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &c, &c, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }

    const Unk_6274b0Sheet* pSheet = (const Unk_6274b0Sheet*)LookupPointer(0x068cd459);
    const void* pItem = sub_045a0d0((uint32_t)pEv->m_00);
    const int32_t countC = pEv->m_0c;
    const int32_t countA = pEv->m_04;
    const Unk_HudVec2* pBaseOff = (const Unk_HudVec2*)(pL + 0x40);
    const Unk_HudVec2 base = {pBaseOff->x + pos.x, pBaseOff->y + pos.y};
    const uint32_t qA = (uint32_t)(countA / 4);
    const int32_t rA = countA % 4;
    const uint32_t qC = (uint32_t)(countC / 4);
    const int32_t rC = countC % 4;
    const float pulse =
        (sinf((float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f * 6.2831855f) + 1.0f) * 0.5f;

    if (sub_0af9d10(&state, (void*)((const uint8_t*)pSheet + 0x1c), NULL))
    {
        for (uint32_t i = 0; i < 3; ++i)
        {
            Unk_Vec4f size = *(const Unk_Vec4f*)(pL + 0x38);   // 16 bytes copied per slot [V 0x622afe]
            Unk_Vec4f c = color;
            const Unk_HudVec2* pStep = (const Unk_HudVec2*)(pL + 0x48);
            Unk_HudVec2 p = {pStep->x * (float)i + base.x, pStep->y * (float)i + base.y};
            const uint8_t maskC = Tu617_QuarterMask(qC, rC, i);
            const uint8_t maskA = Tu617_QuarterMask(qA, rA, i);
            if ((maskC | maskA) != 0)
                sub_0626e30(&state, pSheet, maskC, maskA, (const Unk_HudVec2*)&size, &p, &c, pulse);
        }
        sub_0af9ab0(&state, false);
    }

    if (!sub_0af9d10(&state, (void*)pSheet, NULL))
        return;
    for (uint32_t i = 0; i < 3; ++i)
    {
        Unk_Vec4f size = *(const Unk_Vec4f*)(pL + 0x38);
        Unk_Vec4f c = color;
        const Unk_HudVec2* pStep = (const Unk_HudVec2*)(pL + 0x48);
        Unk_HudVec2 p = {pStep->x * (float)i + base.x, pStep->y * (float)i + base.y};
        const uint8_t maskC = Tu617_QuarterMask(qC, rC, i);
        const uint8_t maskA = Tu617_QuarterMask(qA, rA, i);
        if ((maskC | maskA) != 0)
        {
            // The image passes the two masks zero-extended (ecx, r8d) where the declaration has
            // bools; 0x6274b0 does not read them [abi].  Proposal: make a3 / a4 uint8_t.
            sub_06274b0(&state, pSheet, *(const uint32_t*)((const uint8_t*)pItem + 0x18), maskC != 0, maskA != 0,
                        (const Unk_HudVec2*)&size, &p, &c, pulse);
        }
    }
    sub_0af9ab0(&state, false);
}

// @func 0x00623670
// Type 2 event: alpha fades in over L +0x50 seconds from m_18 and out over the last L +0x54 seconds
// before m_14 (divided by L +0x50, as in the image).  One quad of material L +0x08 at L +0x00 + L
// +0x20, size L +0x18, colour (1, 1, 1, alpha) * L +0x28.  [V]
void Unk_Hud14c7dd8::vf_78(HudEventRec* pEv)
{
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x60);
    float alpha = (float)(sub_0a74fc0()->m_frame - pEv->m_18) / 300.0f;
    alpha = *(const float*)(pL + 0x50) > alpha ? alpha / *(const float*)(pL + 0x50) : 1.0f;
    const float left = (float)(pEv->m_14 - sub_0a74fc0()->m_frame) / 300.0f;
    if (*(const float*)(pL + 0x54) > left)
        alpha = left / *(const float*)(pL + 0x50);
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (!sub_0af9d10(&state, (void*)(pL + 8), NULL))
        return;
    const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pL + 0x28);
    const Unk_Vec4f color = {{1.0f * pTint->m[0], 1.0f * pTint->m[1], 1.0f * pTint->m[2], alpha * pTint->m[3]}};
    const Unk_HudVec2* pBase = (const Unk_HudVec2*)pL;
    const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x20);
    const Unk_HudVec2* pSize = (const Unk_HudVec2*)(pL + 0x18);
    const Unk_HudVec2 p0 = {pBase->x + pOff->x, pBase->y + pOff->y};
    const Unk_HudVec2 p1 = {pSize->x + p0.x, pSize->y + p0.y};
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    Unk_HudQuad quad;
    sub_0af8000(&quad, &p0, &p1, &color, &color, &uv0, &uv1, &white);
    sub_0af9970(&state, &quad, 1.0f);
    sub_0af9ab0(&state, false);
}

// @func 0x00623820
// Type 5 event (L = layout +0x60, clock of the context process): s = lerp(L +0x120, 0, fade-in
// fraction over L +0x118 s from m_18), then lerp(L +0x120, s, fade-out fraction over L +0x11c s before
// m_14), both clamped to 0..1; the panel position is L +0x64 moved left by it.  Draws the panel
// (material L +0x6c, offset L +0x84, size L +0x7c, colour L +0x8c), then, when material
// LookupPointer(0xc24a083e) is ready and the item (sub_045a160(m_00)) exists, cell +0x18 of that
// cols x rows sheet (+0x10 / +0x14) at position + L +0xa4 + L +0xac, size L +0x9c, and the item's
// name (+0x10) and the text L +0x114 with text boxes L +0xb4 / L +0xe4 (the strings are the format
// arguments).  [V]
void Unk_Hud14c7dd8::vf_48(HudEventRec* pEv)
{
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x60);
    const float fadeIn = *(const float*)(pL + 0x118);
    const float far1 = *(const float*)(pL + 0x120);
    float t = (float)(GetContextProcess()->field_b0->m_frame - pEv->m_18) / 300.0f / fadeIn;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    const float s1 = t * 0.0f + (1.0f - t) * far1;
    const float fadeOut = *(const float*)(pL + 0x11c);
    const float far2 = *(const float*)(pL + 0x120);
    float u = (float)(pEv->m_14 - GetContextProcess()->field_b0->m_frame) / 300.0f / fadeOut;
    u = u > 0.0f ? u : 0.0f;
    u = u < 1.0f ? u : 1.0f;
    const float slide = u * s1 + (1.0f - u) * far2;
    const Unk_HudVec2* pBase = (const Unk_HudVec2*)(pL + 0x64);
    const Unk_HudVec2 pos = {pBase->x - slide, pBase->y + 0.0f};

    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    if (sub_0af9d10(&state, (void*)(pL + 0x6c), NULL))
    {
        const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x84);
        const Unk_HudVec2* pSize = (const Unk_HudVec2*)(pL + 0x7c);
        const Unk_HudVec2 p0 = {pOff->x + pos.x, pOff->y + pos.y};
        const Unk_HudVec2 p1 = {pSize->x + p0.x, pSize->y + p0.y};
        const Unk_Vec4f color = *(const Unk_Vec4f*)(pL + 0x8c);
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &color, &color, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    const uint8_t* pSheet = (const uint8_t*)LookupPointer(0xc24a083e);
    if (pSheet == NULL || !sub_0af9d10(&state, (void*)pSheet, NULL))
        return;
    const Unk_HudVec2* pIconOff = (const Unk_HudVec2*)(pL + 0xa4);
    const uint32_t cols = *(const uint32_t*)(pSheet + 0x10);
    const uint32_t rows = *(const uint32_t*)(pSheet + 0x14);
    const uint8_t* pItem = (const uint8_t*)sub_045a160((uint32_t)pEv->m_00);
    if (pItem == NULL)
        return;
    const float cw = 1.0f / (float)cols;
    const float ch = 1.0f / (float)rows;
    const uint32_t cell = *(const uint32_t*)(pItem + 0x18);
    const uint32_t col = cell % *(const uint32_t*)(pSheet + 0x10);
    const uint32_t row = cell / *(const uint32_t*)(pSheet + 0x10);
    const Unk_HudVec2* pIconOff2 = (const Unk_HudVec2*)(pL + 0xac);
    const Unk_HudVec2 b = {pIconOff->x + pos.x + pIconOff2->x, pIconOff->y + pos.y + pIconOff2->y};
    const float u0 = cw * (float)(int32_t)col;
    const float u1 = cw + u0;
    const float v0 = ch * (float)(int32_t)row;
    const float v1 = ch + v0;
    const float w = *(const float*)(pL + 0x9c);
    const float h = *(const float*)(pL + 0xa0);
    Unk_HudVertex vtx[4];
    const float xs[4] = {b.x, b.x + w, b.x + w, b.x + 0.0f};
    const float ys[4] = {b.y, b.y + 0.0f, b.y + h, b.y + h};
    const float us[4] = {u0, u1, u1, u0 + 0.0f};
    const float vs[4] = {v0, v0 + 0.0f, v1, v1};
    for (int i = 0; i < 4; ++i)
    {
        vtx[i].m_pos[0] = xs[i];
        vtx[i].m_pos[1] = ys[i];
        vtx[i].m_pos[2] = 0.0f;
        vtx[i].m_uv.x = us[i];
        vtx[i].m_uv.y = vs[i];
        vtx[i].m_14[0] = 1.0f;
        vtx[i].m_14[1] = 1.0f;
        vtx[i].m_color0 = _mm_set1_ps(1.0f);
        vtx[i].m_color1 = _mm_set1_ps(1.0f);
    }
    Unk_HudQuad quad;
    sub_0af7f30(&quad, &vtx[0], &vtx[1], &vtx[2], &vtx[3]);
    sub_0af9970(&state, &quad, 1.0f);
    const char* name = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pItem + 0x10));
    sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0xb4), &pos, 1.0f, name);
    const char* text = sub_0be50f0(&g_1a89460, *(const uint32_t*)(pL + 0x114));
    sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0xe4), &pos, 1.0f, text);
    sub_0af9ab0(&state, false);
}

// Slide of the type 6 panels (L = layout +0x60, context-process clock): lerp(L +0x2ec, 0, fade-in
// fraction over L +0x2e4 s from m_18), then lerp(L +0x2ec, that, fade-out fraction over L +0x2e8 s
// before m_14), each clamped to 0..1 (0x623d60 / 0x6240c0 inline the same code).  [V]
static inline float Tu617_Type6Slide(const uint8_t* pL, const HudEventRec* pEv)
{
    const float fadeIn = *(const float*)(pL + 0x2e4);
    const float far1 = *(const float*)(pL + 0x2ec);
    float t = (float)(GetContextProcess()->field_b0->m_frame - pEv->m_18) / 300.0f / fadeIn;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    const float s1 = t * 0.0f + (1.0f - t) * far1;
    const float fadeOut = *(const float*)(pL + 0x2e8);
    const float far2 = *(const float*)(pL + 0x2ec);
    float u = (float)(pEv->m_14 - GetContextProcess()->field_b0->m_frame) / 300.0f / fadeOut;
    u = u > 0.0f ? u : 0.0f;
    u = u < 1.0f ? u : 1.0f;
    return u * s1 + (1.0f - u) * far2;
}

// @func 0x00623d60
// Type 6 event, slot +0x30 pass: texts at (L +0x238 - slide, L +0x23c) for the record
// sub_0069180(m_00): kind 4 formats string 0x29493fa3 with the word at g_156abe0 +0x16458 (+0x1646c
// when sub_0626d10) into a 0x80-byte buffer (text box L +0x27c); kind 2 asks the player's inventory
// (+0x11c0, slots +0x1e8 / +0x1e0) for record +0x40 and shows the found entry's name (+0x08) in L +0x27c,
// the name variant sub_0be8750(+0x08, count, 1) in L +0x2ac and string L +0x2dc 30 lower in L +0x2ac;
// otherwise the record's text +0x04 (L +0x27c) and string L +0x2dc (L +0x2ac).  [V]
void Unk_Hud14c7dd8::vf_60(HudEventRec* pEv)
{
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x60);
    const float slide = Tu617_Type6Slide(pL, pEv);
    const Unk_HudVec2 pos = {*(const float*)(pL + 0x238) - slide, 0.0f + *(const float*)(pL + 0x23c)};
    const uint8_t* pRec = (const uint8_t*)sub_0069180(*(void* const*)&g_156abe0, (uint32_t)pEv->m_00);
    if (pRec == NULL)
        return;
    const int32_t kind = *(const int32_t*)(pRec + 0x2c);
    if (kind == 4)
    {
        const uint8_t* pBase = g_156abe0;
        const uint32_t* pWord = sub_0626d10() ? (const uint32_t*)(pBase + 0x1646c) : (const uint32_t*)(pBase + 0x16458);
        char buf[0x80];
        sub_0be5380(&g_1a89460, buf, 0x80, 0x29493fa3, (int32_t)*pWord, 0);
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x27c), &pos, 1.0f, buf);
    }
    else if (kind == 2)
    {
        uint8_t* pPlayer = (uint8_t*)GetPlayer(g_15ffd00->m_508);
        int32_t slot = -1;
        if (pPlayer == NULL)
            return;
        void* pInv = *(void**)(pPlayer + 0x11c0);
        typedef const uint8_t* (*FindFn)(void*, uint32_t, int32_t*);
        const uint8_t* pEntry = (*(FindFn*)(*(uint8_t**)pInv + 0x1e8))(pInv, *(const uint32_t*)(pRec + 0x40), &slot);
        if (pEntry == NULL)
            return;
        pInv = *(void**)(pPlayer + 0x11c0);
        typedef int8_t (*CountFn)(void*, int32_t);
        const int32_t count = (*(CountFn*)(*(uint8_t**)pInv + 0x1e0))(pInv, slot);
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x27c), &pos, 1.0f,
                    sub_0be50f0(&g_1a89460, *(const uint32_t*)(pEntry + 8)));
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x2ac), &pos, 1.0f,
                    sub_0be50f0(&g_1a89460, sub_0be8750(*(const uint32_t*)(pEntry + 8), count, true)));
        const Unk_HudVec2 pos2 = {pos.x + 0.0f, pos.y + 30.0f};
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x2ac), &pos2, 1.0f,
                    sub_0be50f0(&g_1a89460, *(const uint32_t*)(pL + 0x2dc)));
    }
    else
    {
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x27c), &pos, 1.0f,
                    sub_0be50f0(&g_1a89460, *(const uint32_t*)(pRec + 4)));
        sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x2ac), &pos, 1.0f,
                    sub_0be50f0(&g_1a89460, *(const uint32_t*)(pL + 0x2dc)));
    }
}

// @func 0x006240c0
// Type 6 event, draw pass: the panel (material L +0x240, offset L +0x258, size L +0x250, colour
// L +0x260) at (L +0x238 - slide, L +0x23c), then sub_031c030 on the menu host +0x10 with
// slide / L +0x2ec.  [V]
void Unk_Hud14c7dd8::vf_58(HudEventRec* pEv)
{
    const uint8_t* pL = *(const uint8_t* const*)((const uint8_t*)LookupPointer(0x9353ed16) + 0x60);
    const float slide = Tu617_Type6Slide(pL, pEv);
    const Unk_HudVec2* pBase = (const Unk_HudVec2*)(pL + 0x238);
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (sub_0af9d10(&state, (void*)(pL + 0x240), NULL))
    {
        const Unk_HudVec2 pos = {pBase->x - slide, pBase->y + 0.0f};
        const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x258);
        const Unk_HudVec2* pSize = (const Unk_HudVec2*)(pL + 0x250);
        const Unk_HudVec2 p0 = {pos.x + pOff->x, pos.y + pOff->y};
        const Unk_HudVec2 p1 = {pSize->x + p0.x, pSize->y + p0.y};
        const Unk_Vec4f color = *(const Unk_Vec4f*)(pL + 0x260);
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &color, &color, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    sub_031c030(g_158d680 + 0x10, slide / *(const float*)(pL + 0x2ec));
}

// @func 0x00624340
// Type 4 event: panel at (L +0x128 - slide, L +0x12c) with the slide of L +0x228 / +0x22c / +0x230
// (as in Tu617_Type6Slide), colour (1, 1, 1, g_1526220[0]): the background (material L +0x130,
// offset L +0x148, size L +0x140, colour * L +0x150), the item icon (DC map
// LookupPointer(0xc72f0b69) by m_00 -> name -> icon manager texture, drawn with material L +0x160
// into rectangle L +0x170), then the name +0x94 of the item list record with key m_00 (text box
// L +0x194) and string L +0x224 (L +0x1c4); a missing record prints a message instead.
// sub_045a0d0(m_00) is called first and its result unused.  [V]
void Unk_Hud14c7dd8::vf_50(HudEventRec* pEv)
{
    Unk_HudQuadState state;
    state.m_batch = NULL;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    sub_045a0d0((uint32_t)pEv->m_00);
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    const uint8_t* pL = *(const uint8_t* const*)(pLayout + 0x60);
    const Unk_Vec4f color = {{1.0f, 1.0f, 1.0f, g_1526220}};
    const float fadeIn = *(const float*)(pL + 0x228);
    const float far1 = *(const float*)(pL + 0x230);
    const float fadeOut = *(const float*)(pL + 0x22c);
    float t = (float)(GetContextProcess()->field_b0->m_frame - pEv->m_18) / 300.0f / fadeIn;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    const float s1 = t * 0.0f + (1.0f - t) * far1;
    const float far2 = *(const float*)(pL + 0x230);
    float u = (float)(pEv->m_14 - GetContextProcess()->field_b0->m_frame) / 300.0f / fadeOut;
    u = u > 0.0f ? u : 0.0f;
    u = u < 1.0f ? u : 1.0f;
    const float slide = u * s1 + (1.0f - u) * far2;
    const Unk_HudVec2* pBase = (const Unk_HudVec2*)(pL + 0x128);
    const Unk_HudVec2 pos = {pBase->x - slide, pBase->y + 0.0f};
    const Unk_HudVec2 uv0 = {0.0f, 0.0f};
    const Unk_HudVec2 uv1 = {1.0f, 1.0f};
    const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    if (sub_0af9d10(&state, (void*)(pL + 0x130), NULL))
    {
        const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pL + 0x148);
        const Unk_HudVec2* pSize = (const Unk_HudVec2*)(pL + 0x140);
        const Unk_HudVec2 p0 = {pOff->x + pos.x, pOff->y + pos.y};
        const Unk_HudVec2 p1 = {pSize->x + p0.x, pSize->y + p0.y};
        const Unk_Vec4f* pTint = (const Unk_Vec4f*)(pL + 0x150);
        const Unk_Vec4f c = {{color.m[0] * pTint->m[0], color.m[1] * pTint->m[1], color.m[2] * pTint->m[2],
                              color.m[3] * pTint->m[3]}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &c, &c, &uv0, &uv1, &white);
        sub_0af9970(&state, &quad, 1.0f);
        sub_0af9ab0(&state, false);
    }
    if (const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointer(0xc72f0b69))
    {
        if (const uint64_t v = sub_0bc4820(pMap, (uint32_t)pEv->m_00))
        {
            if (Unk_TextureMap* pIcon = g_16e6300.sub_0994640(*(const char* const*)v))
            {
                void* pMat = sub_0af6920(sub_0af6800((void*)(pL + 0x160)));
                if (sub_0af9ce0(&state, pMat, pIcon, NULL))
                {
                    Unk_HudQuad quad;
                    sub_0af8210(&quad, (const Unk_HudRect*)(pL + 0x170), &pos, &color, &uv0, &uv1, &white);
                    sub_0af9970(&state, &quad, 1.0f);
                    sub_0af9ab0(&state, false);
                }
            }
        }
    }
    const uint8_t* pRec = *(const uint8_t* const*)(*(const uint8_t* const*)(pLayout + 0x58) + 0x168);
    for (; pRec != NULL; pRec = *(const uint8_t* const*)(pRec + 0xf0))
    {
        if (*(const int32_t*)pRec == pEv->m_00)
            break;
    }
    if (pRec == NULL)
    {
        MsgSetThreadChannel(2);
        sub_0c84640("Interact/pickup icon %s not found in hud settings\n", "");
        return;
    }
    sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x194), &pos, 1.0f,
                sub_0be50f0(&g_1a89460, *(const uint32_t*)(pRec + 0x94)));
    sub_0af5c70((const Unk_NdHudTextBox*)(pL + 0x1c4), &pos, 1.0f,
                sub_0be50f0(&g_1a89460, *(const uint32_t*)(pL + 0x224)));
}

// @func 0x006247a0
// The inlined base constructor's m_5c store is replaced by 0; element bit 0x10.  [V]
Unk_Hud14c7e68::Unk_Hud14c7e68(const void* pDef) : Unk_Hud14c7ed0(pDef)
{
    m_08 = 0x10u;
    m_5c = 0;
}

// @func 0x00624850
// Element bit 8.  [V]
Unk_Hud14c7ed0::Unk_Hud14c7ed0(const void* pDef)
{
    m_1c = 0;
    m_30.m[0] = 1.0f;
    m_30.m[1] = 1.0f;
    m_30.m[2] = 1.0f;
    m_30.m[3] = 1.0f;
    m_40.m_words[0] = 0;
    m_40.m_words[1] = 0;
    m_40.m_index = 0xffffffffu;
    m_4c.m_words[0] = 0;
    m_4c.m_words[1] = 0;
    m_4c.m_index = 0xffffffffu;
    m_58 = 0;
    m_08 = 8u;
    m_0c = 1;
    m_10 = 0;
    m_14 = 0;
    const uint8_t* pSub = *(const uint8_t* const*)((const uint8_t*)pDef + 0x30);
    m_40 = sub_0af6720(*(const char* const*)pSub, 0);
    pSub = *(const uint8_t* const*)((const uint8_t*)pDef + 0x30);
    m_4c = sub_0af6720(*(const char* const*)(pSub + 8), 0);
    m_5c = *(const int32_t*)(*(const uint8_t* const*)((const uint8_t*)pDef + 0x30) + 0x28);
}

// @func 0x006248f0
// Rotates the player's frame motion (BoundFrame::sub_0a7c430 position) by the screen camera's
// locator rotation (sub_074a020), subtracts the camera manager's +0x190 position and rotates the
// result back by the inverse of its +0x1a0 rotation (d).  The angles of conj(+0x1a0) (sub_0cd17e0,
// order 0) give the target (-5 d.x - 80 b, -2 d.y + 80 a, 0, w = y); m_60 moves a quarter of the
// way to it each call and is zeroed when x, y or z is not finite.  Nothing without a player.  [V]
void Unk_Hud14c7ed0::vf_10()
{
    const uint32_t screen = g_15ffd00->m_508;
    Character* pPlayer = GetPlayer(screen);
    if (pPlayer == NULL)
        return;
    const uint8_t* pMgr = (const uint8_t*)sub_0748060(screen);
    const __m128 mgrPos = _mm_loadu_ps((const float*)(pMgr + 0x190));
    const __m128 mgrRot = _mm_loadu_ps((const float*)(pMgr + 0x1a0));
    const Locator cam = sub_074a020(screen);
    const Locator motion = pPlayer->m_boundFrame.sub_0a7c430();
    const __m128 v = _mm_sub_ps(UnkQ_Rotate(cam.m_rot.m, motion.m_pos.m), mgrPos);
    const __m128 d = UnkQ_InvRotate(mgrRot, v);
    Unk_Vec4 q(UnkQ_Mul(UnkQ_Conj(mgrRot), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)));
    float a, b, c;
    sub_0cd17e0(&q, &a, &b, &c, 0);
    const float dx = 0.0f - _mm_cvtss_f32(d);
    const float dy = 0.0f - _mm_cvtss_f32(UnkV_Splat1(d));
    const float x = (-b) * 80.0f + dx * 5.0f;
    const float y = a * 80.0f + (dy + dy);
    const __m128 target = _mm_setr_ps(x, y, 0.0f, y);
    __m128 r = _mm_add_ps(_mm_mul_ps(UnkR_Load(m_60), _mm_set1_ps(0.75f)), _mm_mul_ps(target, _mm_set1_ps(0.25f)));
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 xyz = _mm_permute_ps(r, 0xa4);
    if (_mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(xyz, inf), inf)) != 0)
        r = _mm_setzero_ps();
    UnkR_Store(m_60, r);
}

// @func 0x00624b60
// Finds the layout entry (layout +0x30 -> +0x30 list, key +0x08, next +0x98) with key id.  [V]
void* Unk_Hud14c7ed0::vf_48(uint32_t id)
{
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    const uint8_t* pList = *(const uint8_t* const*)(pLayout + 0x30);
    for (uint8_t* pNode = *(uint8_t* const*)(pList + 0x30); pNode != NULL; pNode = *(uint8_t* const*)(pNode + 0x98))
    {
        if (*(const uint32_t*)(pNode + 8) == id)
            return pNode;
    }
    return NULL;
}

// @func 0x00624bb0
// The screen's player, or in a network game the player of the tracker that GetMeNetPlayerTracker's
// tracker refers to (sub_0388fc0, process handle checked inline), then the player's slot +0x718
// object and sub_06c49b0 on it; 0 when any step fails.  GetPlayer takes `screen`, the tracker
// lookup g_15ffd00->m_508.  sub_046ef40 is called even when the handle does not resolve.  [V]
uint32_t sub_0624bb0(uint32_t screen, bool b)
{
    Character* pPlayer = GetPlayer(screen);
    if (pPlayer == NULL)
    {
        if (!Unk_NetIsNetGame())
            return 0;
        Unk_NetPlayerTracker* pMe = GetMeNetPlayerTracker(g_15d5d40, g_15ffd00->m_508);
        if (pMe == NULL)
            return 0;
        Unk_NetPlayerTracker* pOther = sub_0388fc0(pMe);
        if (pOther == NULL)
            return 0;
        // field_08/field_10 are one Unk_ProcessHandle: the id is loaded after the record test and
        // each exit materialises its own NULL (the handle form of the lookup).
        pPlayer = sub_046ef40(Unk_ProcessFromHandle(*reinterpret_cast<const Unk_ProcessHandle*>(&pOther->field_08)));
        if (pPlayer == NULL)
            return 0;
    }
    void* pWeapon = pPlayer->vf_718();
    if (pWeapon == NULL)
        return 0;
    return sub_06c49b0(pWeapon, b);
}

// @func 0x00624cc0
uint32_t Unk_Hud14c7ed0::vf_50()
{
    return sub_0624bb0(g_15ffd00->m_508, false);
}

// @func 0x00624ce0
// Skipped while the frame clock's delta time is 0 and the g_181a770 +0xea byte is set.  The entry
// vf_48(vf_50()) gives the colour (+0x30; +0x40 with state bit 8; times (1, 0, 0, 1) with bit 0x20;
// +0x20 with alpha scale 0.25 when *(layout +0x5d8) is non-zero, else scale state +0x08), the
// textures and the size (+0x50).  Nothing more unless the hud's +0x20 byte is set.  Alpha = scale *
// g_1526220[screen].  A texture id (+0x18 with state bit 0x10, else +0x10) is drawn as one quad of
// the entry size centred on state (+0x14, +0x18); a DC id (+0x78 with bit 0x10, +0x80 in a network
// game, +0x74; +0 when none of them and no +0x10 id) queues type 0x303f items instead: first the
// texture chosen by state bits 4 / 2 / 1 (+0x8c / +0x88 / +0x84) with the plain colour, then the
// main one with alpha applied, each with a scale (display / 1280x720) and translate (centre) matrix
// and the offset -m_60.  The aim position (sub_0510f50) and the render camera are fetched and not
// used.  [V]
void Unk_Hud14c7ed0::Draw(void* pBatch)
{
    Unk_HudQuadState state;
    state.m_batch = pBatch;
    *(uint64_t*)state.pad_08 = 0;
    sub_0af8800(&state.m_textures, NULL, NULL, NULL, NULL);
    if (g_1524a70.field_18->field_90.m_deltaTime == 0.0f && g_181a770[0xea] != 0)
        return;
    g_15ffd00->SetDisplayWindowAspect((Unk_WindowContext*)pBatch, true, 1, 1, 400.0f);
    const uint8_t* pLayout = (const uint8_t*)LookupPointer(0x9353ed16);
    HudGameState* gs = g_15ffd00->m_gameState;
    if (Character* pPlayer = GetPlayer(g_15ffd00->m_508))
    {
        Unk_Vec4 aim;
        sub_0510f50(*(void* const*)((const uint8_t*)pPlayer + 0x1090), &aim, true);
        sub_0aa82a0(g_15ffd00->m_508);
    }
    const Unk_HudVec2 center = {gs->m_14, gs->m_18};
    const uint8_t* pRec = (const uint8_t*)vf_48(vf_50());
    if (pRec == NULL)
    {
        MsgSetThreadChannel(2);
        sub_0c84640("Cannot find hud reticle config for weapon '%s'\n", "");
        return;
    }
    Unk_Vec4f color = *(const Unk_Vec4f*)(pRec + 0x30);
    const int32_t flags = gs->m_04;
    if (flags & 8)
        color = *(const Unk_Vec4f*)(pRec + 0x40);
    if (flags & 0x20)
    {
        color.m[0] *= 1.0f;
        color.m[1] *= 0.0f;
        color.m[2] *= 0.0f;
        color.m[3] *= 1.0f;
    }
    float scale;
    if (**(const int32_t* const*)(pLayout + 0x5d8) != 0)
    {
        color = *(const Unk_Vec4f*)(pRec + 0x20);
        scale = 0.25f;
    }
    else
    {
        scale = gs->m_08;
    }
    if (g_15ffd00->m_20 == 0)
        return;
    const float alpha = scale * (&g_1526220)[g_15ffd00->m_508];

    bool useDc = true;
    uint32_t id = 0;
    if ((flags & 0x10) && (id = *(const uint32_t*)(pRec + 0x78)) != 0)
        useDc = true;
    else if ((flags & 0x10) && (id = *(const uint32_t*)(pRec + 0x18)) != 0)
        useDc = false;
    else if (Unk_NetIsNetGame() && (id = *(const uint32_t*)(pRec + 0x80)) != 0)
        useDc = true;
    else if ((id = *(const uint32_t*)(pRec + 0x74)) != 0)
        useDc = true;
    else if ((id = *(const uint32_t*)(pRec + 0x10)) != 0)
        useDc = false;

    if (!useDc)
    {
        Unk_HudTexRef ref = sub_0af54e0(id, 0);
        if ((int32_t)ref.m_index < 0)
            return;
        color.m[3] = alpha * color.m[3];
        ref = sub_0af54e0(id, 0);
        const Unk_HudVec2 size = *(const Unk_HudVec2*)(pRec + 0x50);
        const Unk_HudVec2 p0 = {center.x - size.x * 0.5f, center.y - size.y * 0.5f};
        const Unk_HudVec2 p1 = {center.x + size.x * 0.5f, center.y + size.y * 0.5f};
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        const Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
        Unk_HudQuad quad;
        sub_0af8000(&quad, &p0, &p1, &color, &color, &uv0, &uv1, &white);
        sub_0af9630(&state, ref, &quad);
        return;
    }

    void* pTex = LookupPointerOrDefault(id, NULL);
    if (pTex == NULL)
        return;
    const int32_t flags2 = gs->m_04;
    void* pTex2 = NULL;
    if (flags2 & 4)
        pTex2 = LookupPointerOrDefault(*(const uint32_t*)(pRec + 0x8c), NULL);
    else if (flags2 & 2)
        pTex2 = LookupPointerOrDefault(*(const uint32_t*)(pRec + 0x88), NULL);
    else if (flags2 & 1)
        pTex2 = LookupPointerOrDefault(*(const uint32_t*)(pRec + 0x84), NULL);

    Unk_HudDrawItem303f item;
    item.m_next = NULL;
    item.m_prev = NULL;
    item.m_type = 0x303f;
    item.m_tex = pTex2;
    item.m_20[0] = 0;
    item.m_20[1] = 0;
    item.m_28 = gs->m_0c;
    item.m_2c[0] = 0;
    item.m_2c[1] = 0;
    // Scale (display size / 1280 x 720) times translate (centre): the original forms the 4x4 product
    // lane by lane; these are its values.
    const float sx = (float)g_179f820.field_08 / 1280.0f;
    const float sy = (float)g_179f820.field_0c / 720.0f;
    item.m_rows[0] = _mm_setr_ps(sx, 0.0f, 0.0f, 0.0f);
    item.m_rows[1] = _mm_setr_ps(0.0f, sy, 0.0f, 0.0f);
    item.m_rows[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    item.m_rows[3] = _mm_setr_ps(center.x, center.y, 0.0f, 1.0f);
    item.m_80 = 1.5f;
    item.m_color[0] = color.m[0];
    item.m_color[1] = color.m[1];
    item.m_color[2] = color.m[2];
    item.m_color[3] = color.m[3];
    item.m_a0 = _mm_sub_ps(_mm_setzero_ps(), UnkR_Load(m_60));
    if (pTex2 != NULL)
        sub_0625300(&g_181db90, &item);
    item.m_tex = pTex;
    item.m_color[0] = color.m[0];
    item.m_color[1] = color.m[1];
    item.m_color[2] = color.m[2];
    item.m_color[3] = color.m[3] * alpha;
    sub_0625300(&g_181db90, &item);
}

// @func 0x00625300
// HudDrawQueue::PushItem (inlined header hud-draw-queue.h, asserts at its line 0xcc) for the 0xb0-byte
// type 0x303f item: copy, then link before the queue's sentinel.  [V]
void sub_0625300(Unk_HudDrawQueue* pQueue, const Unk_HudDrawItem303f* pItem)
{
    void* itemPlace = pQueue->m_arena.Allocate(0xb0, 0x10, "", 0, "");
    RECON_ASSERTF(itemPlace, "itemPlace", "../../shared/src\\ndlib/render/gui/hud-draw-queue.h", "PushItem",
                  0xcc, "HudDrawQueue is out of space");
    Unk_HudDrawItem303f* pNew = (Unk_HudDrawItem303f*)itemPlace;
    *pNew = *pItem;
    Unk_HudListNode* pLast = pQueue->m_list.m_prev;
    pNew->m_next = pLast->m_next;
    pNew->m_prev = pLast;
    pLast->m_next->m_prev = pNew;
    pNew->m_prev->m_next = pNew;
}

// @func 0x00625460
// Element bit 0x20.  [V]
Unk_Hud14c7f38::Unk_Hud14c7f38(const void* pDef) : Unk_Hud14c7ed0(pDef)
{
    m_08 = 0x20u;
}

// @func 0x00625510
uint32_t Unk_Hud14c7f38::vf_50()
{
    return sub_0624bb0(g_15ffd00->m_508, true);
}

// Distance from the render camera (+0x230) to the player's aim point (sub_0510f50), 100 when it is
// not above 0 (or there is no player: 0).  Shared by 0x625530 / 0x625710 (inlined twice).  [V]
static inline float Tu617_AimDistance()
{
    float dist = 0.0f;
    if (Character* pPlayer = GetPlayer(g_15ffd00->m_508))
    {
        Unk_Vec4 aim;
        sub_0510f50(*(void* const*)((const uint8_t*)pPlayer + 0x1090), &aim, true);
        const uint8_t* pCam = (const uint8_t*)sub_0aa82a0(g_15ffd00->m_508);
        const __m128 d = _mm_sub_ps(aim.m, _mm_loadu_ps((const float*)(pCam + 0x230)));
        // Q14: the original adds the swapped pair as `vaddps x, swapped, t`.
        const float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d)));
        dist = len > 0.0f ? len : 100.0f;
    }
    return dist;
}

// Sprites of the DC list (module 0x6bb7ffa9) named by entry +0x90: list +0 is the origin, +8 the
// first node (next +0x58); a node with texture id (+idOff) draws its +0x30 colour at origin + node
// +0x1c, size +0x14, direction +0x28, rotate flag +0x24, distance argument `dist`.  [V]
static inline void Tu617_DrawDcSprites(void* pBatch, const uint8_t* pList, uint32_t idOff, float dist)
{
    for (const uint8_t* pNode = *(const uint8_t* const*)(pList + 8); pNode != NULL;
         pNode = *(const uint8_t* const*)(pNode + 0x58))
    {
        const uint32_t texId = *(const uint32_t*)(pNode + idOff);
        if (texId == 0)
            continue;
        const Unk_HudTexRef ref = sub_0af54e0(texId, 0);
        const Unk_HudVec2* pOrigin = (const Unk_HudVec2*)pList;
        const Unk_HudVec2* pOff = (const Unk_HudVec2*)(pNode + 0x1c);
        const Unk_HudVec2 pos = {pOrigin->x + pOff->x, pOrigin->y + pOff->y};
        const Unk_HudVec2 size = *(const Unk_HudVec2*)(pNode + 0x14);
        const Unk_HudVec2 dir = *(const Unk_HudVec2*)(pNode + 0x28);
        const bool rotate = *(const bool*)(pNode + 0x24);
        Unk_Vec4f color = *(const Unk_Vec4f*)(pNode + 0x30);
        const Unk_HudVec2 uv0 = {0.0f, 0.0f};
        const Unk_HudVec2 uv1 = {1.0f, 1.0f};
        sub_0af6de0(pBatch, ref, &color, rotate, dist, pos, size, dir, uv0, uv1);
    }
}

// @func 0x00625530
// Without an entry nothing is drawn.  Otherwise the DC sprites (id at node +0) with the null batch
// after SetDisplayWindowAspect(false, 1, 1, 400), then the base draw.  [V]
void Unk_Hud14c7f38::Draw(void* pBatch)
{
    const uint8_t* pRec = (const uint8_t*)vf_48(vf_50());
    const float dist = Tu617_AimDistance();
    if (pRec == NULL)
        return;
    const uint8_t* pList = (const uint8_t*)sub_0bc4d50(*(const uint32_t*)(pRec + 0x90), 0x6bb7ffa9, NULL);
    if (pList != NULL)
    {
        g_15ffd00->SetDisplayWindowAspect((Unk_WindowContext*)pBatch, false, 1, 1, 400.0f);
        Tu617_DrawDcSprites(NULL, pList, 0, dist);
    }
    Unk_Hud14c7ed0::Draw(pBatch);
}

// @func 0x00625710
// Same sprites with the id at node +4, drawn into p, with g_181a770 +0x6f4 set around the lookup
// and the loop.  [V]
void Unk_Hud14c7f38::vf_28(void* p)
{
    const uint8_t* pRec = (const uint8_t*)vf_48(vf_50());
    const float dist = Tu617_AimDistance();
    if (pRec == NULL)
        return;
    g_181a770[0x6f4] = 1;
    const uint8_t* pList = (const uint8_t*)sub_0bc4d50(*(const uint32_t*)(pRec + 0x90), 0x6bb7ffa9, NULL);
    if (pList != NULL)
        Tu617_DrawDcSprites(p, pList, 4, dist);
    g_181a770[0x6f4] = 0;
}

// @func 0x006258f0 sym=_ZN23Unk_HudGrenadeIndicatorD0Ev
// @func 0x006258e0 sym=_ZN23Unk_HudGrenadeIndicatorD2Ev
Unk_HudGrenadeIndicator::~Unk_HudGrenadeIndicator()
{
}

// @func 0x00625900
void Unk_HudGrenadeIndicator::vf_10()
{
}

// @func 0x00625920 sym=_ZN14Unk_Hud14c7dd8D0Ev
// @func 0x00625910 sym=_ZN14Unk_Hud14c7dd8D2Ev
Unk_Hud14c7dd8::~Unk_Hud14c7dd8()
{
}

// @func 0x00625940 sym=_ZN14Unk_Hud14c7ed0D0Ev
// @func 0x00625930 sym=_ZN14Unk_Hud14c7ed0D2Ev
Unk_Hud14c7ed0::~Unk_Hud14c7ed0()
{
}

// @func 0x00625960 sym=_ZN14Unk_Hud14c7f38D0Ev
// @func 0x00625950 sym=_ZN14Unk_Hud14c7f38D2Ev
Unk_Hud14c7f38::~Unk_Hud14c7f38()
{
}

// @func 0x00625980 sym=_ZN14Unk_Hud14c7e68D0Ev
// @func 0x00625970 sym=_ZN14Unk_Hud14c7e68D2Ev
Unk_Hud14c7e68::~Unk_Hud14c7e68()
{
}

// @func 0x00625990 sym=_GLOBAL__sub_I_tu_0617.cpp
// Initialize the texture references and vectors before use.
static void Tu617_InitStatics()
{
    g_1600230 = 0;
    g_1600260.m_words[0] = 0;
    g_1600260.m_words[1] = 0;
    g_1600260.m_index = 0xffffffffu;
    g_1600240[0].m[0] = 1.0f;
    g_1600240[0].m[1] = 1.0f;
    g_1600240[0].m[2] = 1.0f;
    g_1600240[0].m[3] = 1.0f;
    g_1600240[1].m[0] = 1.0f;
    g_1600240[1].m[1] = 0.0f;
    g_1600240[1].m[2] = 0.0f;
    g_1600240[1].m[3] = 1.0f;
    g_160026c.m_words[0] = 0;
    g_160026c.m_words[1] = 0;
    g_160026c.m_index = 0xffffffffu;
}
static struct Unk_Init617 { Unk_Init617() { Tu617_InitStatics(); } } s_init617;
