// tu_0617.cpp
//
// TU 617 (0x621c30..0x6259eb, 42 functions; 28 reconstructed here).  Reconstruction by render-50.
// The only path string of the TU is the inlined header shared/src/ndlib/render/gui/hud-draw-queue.h,
// which is not the TU's own file, so the path is unknown; db/curated/tu_modules.csv places it in
// game/render/gui by neighbour interpolation (between TU 616 and TU 618).
//
// HUD elements constructed by hud.cpp's ReadConfigFile (0x611f10): the grenade indicator
// (Unk_HudGrenadeIndicator, unk/render.h), the event element Unk_Hud14c7dd8 (unk/game-hud.h) and
// the element base Unk_Hud14c7ed0 with its subclasses Unk_Hud14c7e68 / Unk_Hud14c7f38
// (unk/render.h).  Names are placeholders; roles INFERRED.
//
// Not reconstructed (claims released): all of these read the layout record at
// LookupPointer(0x9353ed16), or event record fields, beyond what is established:
//   0x621f80 (785)  Unk_Hud14c7dd8 slot +0x10; 0x622420 (868), 0x622790 (3794), 0x623670 (429),
//   0x623820 (1334), 0x623d60 (855), 0x6240c0 (628), 0x624340 (1118) its event slots +0x48..+0x78;
//   0x6248f0 (609) and 0x624ce0 (1554) slots +0x10 / +0x18 of Unk_Hud14c7ed0; 0x625300 (344), a
//   caller of 0x624ce0; 0x625530 (470) and 0x625710 (454) Unk_Hud14c7f38 slots +0x18 / +0x28;
//   0x624bb0 (259), which resolves the player or the net player tracker through inlined process
//   handle access checks (process-handle idiom not reproduced here).
#include <stddef.h>
#include <stdint.h>

#include "unk/game-hud.h"   // Unk_Hud14c7dd8, HudGameState, HudEventRec
#include "unk/joint-modifiers.h"   // Clock* sub_0a74fc0()
#include "unk/process.h"    // Clock
#include "unk/render.h"     // Unk_HudGrenadeIndicator, Unk_Hud14c7ed0.., g_15ffd00, sub_0af7260, sub_0af6de0
#include "unk/script.h"     // LookupPointer
#include "unk/startup.h"    // g_1524a70

// Same TU, not reconstructed: returns the player's (or net tracker's) object from 0x6c49b0, or NULL.
void* sub_0624bb0(uint32_t screen, bool b);

// TU 617 statics (initialised by 0x625990).  g_1600230 / g_1600240 are written only there; their
// types are INFERRED from the stores (a word and two vectors).
Unk_HudTexRef g_1600260;
Unk_HudTexRef g_160026c;
static uint32_t  g_1600230;
static Unk_Vec4f g_1600240[2];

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

// @func 0x00624cc0
void* Unk_Hud14c7ed0::vf_50()
{
    return sub_0624bb0(g_15ffd00->m_508, false);
}

// @func 0x00625460
// Element bit 0x20.  [V]
Unk_Hud14c7f38::Unk_Hud14c7f38(const void* pDef) : Unk_Hud14c7ed0(pDef)
{
    m_08 = 0x20u;
}

// @func 0x00625510
void* Unk_Hud14c7f38::vf_50()
{
    return sub_0624bb0(g_15ffd00->m_508, true);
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
// Static initialiser of the TU's statics.  [V]  The modern build folds these constant stores into
// static initialisation and emits no _GLOBAL__sub_I symbol, so the marker shows as UNMAPPED.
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
