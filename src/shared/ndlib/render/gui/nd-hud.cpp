// Reconstruction of shared/src/ndlib/render/gui/nd-hud.cpp (TU 1289, 0xaf39f0..0xaf7d41,
// 58 functions) by render-8.  Path from the TU's unique __FILE__ string (asserts in
// SetDisplayWindowAspect, SetBlankWindowAspect and ReadConfigFile).
//
// The HUD base class Unk_NdHud (vt_14f06e0) keeps two lists of elements (Unk_NdHudManagedElement,
// vt_14f0778): 23 fixed slots at +0x48 and up to 128 optional ones at +0x108.  Its virtual update
// functions forward to the elements that are visible (element id & m_08, or id -1) and active
// (element slot +0x40).  The class and element layouts are in unk/render.h (nd-hud.cpp section).
// The rest of the file draws formatted text boxes (Unk_NdHudTextBox) through Unk_HudTextParams
// and resolves material references (Unk_HudTexRef) in the level and global material tables.
//
// All 58 functions are reconstructed here (0xaf5a10, 0xaf69d0, 0xaf6c00, 0xaf6de0, 0xaf6fc0 and
// 0xaf78c0 by render-29, "Second batch" below; the scrolling text variants 0xaf5010 / 0xaf5570 and
// the screen-marker projection 0xaf7260 by render-35).
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>
#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/render.h"
#include "unk/ndlib-gui.h"    // Unk_HudTextParams, sub_0bac140, sub_0bae030, g_181db90
#include "unk/level.h"        // g_181a770, Level, Unk_GetLevelMgr, sub_079f680, sub_079bb70
#include "unk/startup.h"      // g_1524a70, g_177f750
#include "unk/process.h"      // Unk_1524a70_18, Unk_1524a70_20
#include "unk/ndlib-io.h"     // g_1520720, sub_0bcb980
#include "unk/script.h"       // LookupPointerInModule
#include "unk/ndlib-util.h"   // StringToStringId

// File-local views of objects other TUs declare as padding (offsets [V], types INFERRED).
// g_1524a70 +0x08: polymorphic object; slot +0x00 returns bool, slot +0x20 a mask [V 0xaf46e0].
class Unk_NdHudGameMode
{
public:
    virtual bool vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18();
    virtual uint32_t vf_20();
};
// g_1524a70 +0x60: material tables (level, global, a third) [V 0xaf54e0, 0xaf6920].
struct Unk_NdHudMaterialTables
{
    uint8_t            pad_00[0x28];
    Unk_MaterialTable* m_28;
    Unk_MaterialTable* m_30;
    Unk_MaterialTable* m_38;
};
// g_177f750 (render manager) starts with 0x38-byte screen records; +0x20 is passed to the
// TU 1241 window-aspect setters [V 0xaf44ad].
struct Unk_NdHudScreenRec
{
    uint8_t pad_00[0x20];
    void*   m_20;
    uint8_t pad_28[0x10];
};

static inline Unk_NdHudGameMode* NdHud_GameMode()
{
    return *(Unk_NdHudGameMode**)((char*)&g_1524a70 + 0x08);
}
static inline Unk_NdHudMaterialTables* NdHud_MaterialTables()
{
    return *(Unk_NdHudMaterialTables**)((char*)&g_1524a70 + 0x60);
}
static inline Unk_NdHudScreenRec* NdHud_Screens()
{
    return (Unk_NdHudScreenRec*)&g_177f750;
}
// Level +0x178 (padding in unk/level.h) [V 0xaf3d4b].
static inline void* NdHud_LevelData(Level* pLevel)
{
    return *(void**)((char*)pLevel + 0x178);
}

// Counter cleared by sub_0af4de0; accessed rip-relative, so file-static [V 0xaf4de0].
static uint32_t g_181e3d0;

// @func 0x00af39f0 sym=_ZL11sub_0af39f0PcmPKcz
// @func 0x00af3ab0 sym=_ZL11sub_0af3ab0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0af39f0, sub_0af3ab0)

// @func 0x00af3bd0 sym=_ZN9Unk_NdHudC2Ej
Unk_NdHud::Unk_NdHud(uint32_t screen)
{
    m_08 = 0;
    m_0c = 0;
    m_14 = 1;
    m_15 = 0;
    m_18 = 0xffffffffu;
    m_1c = 0xffffffffu;
    m_20 = 1;
    m_21 = 0;
    m_28 = NULL;
    m_30 = NULL;
    m_38 = NULL;
    m_40 = 0;
    memset(m_48, 0, sizeof(m_48));
    m_100 = 0xffffffffu;
    m_104 = 0;           // the optional list m_108 itself is not cleared here [V]
    m_508 = screen;
}

// @func 0x00af3c70 sym=_ZN9Unk_NdHudD0Ev
// @func 0x00af3c60 sym=_ZN9Unk_NdHudD2Ev
Unk_NdHud::~Unk_NdHud()
{
}

// @func 0x00af3c80 sym=_ZN9Unk_NdHud11sub_0af3c80EP17Unk_MaterialTable
// Slot +0x10: keeps the material table, runs the one-time hud-quad hook and registers the
// default of the global alpha (1.0) and of the four byte settings m_10..m_13 (0, 0, 0, 1).
void Unk_NdHud::sub_0af3c80(Unk_MaterialTable* pTable)
{
    m_28 = pTable;
    if (!m_21) {
        sub_0af87e0();
        m_21 = 1;
    }
    float alpha = 1.0f;
    sub_0bcbaa0(&g_1526220, &alpha);
    uint8_t v10 = 0;
    sub_0bcb980(&m_10, &v10);
    uint8_t v11 = 0;
    sub_0bcb980(&m_11, &v11);
    uint8_t v12 = 0;
    sub_0bcb980(&m_12, &v12);
    uint8_t v13 = 1;
    sub_0bcb980(&m_13, &v13);
}

// Level data (+0x178) of a level when it is loaded, else NULL (inlined twice in sub_0af3d10).
static inline void* NdHud_LoadedLevelData(uint32_t levelId)
{
    Level* pLevel = sub_079f680(Unk_GetLevelMgr(), levelId);
    if (pLevel && sub_079bb70(pLevel))
        return NdHud_LevelData(pLevel);
    return NULL;
}

// @func 0x00af3d10 sym=_ZN9Unk_NdHud11sub_0af3d10Ev
// Slot +0x20: picks up the data of levels 0x4240ef2e / 0xd006e7b5, calls element slot +0x10 on
// both lists (the fixed list without a NULL test), then slot +0x58.
void Unk_NdHud::sub_0af3d10()
{
    m_30 = NdHud_LoadedLevelData(0x4240ef2e);
    m_38 = NdHud_LoadedLevelData(0xd006e7b5);
    if (m_21 && m_14) {
        for (uint32_t i = 0; i < m_40; i++)
            m_48[i]->vf_10();
        for (uint32_t i = 0; i < m_104; i++) {
            if (m_108[i])
                m_108[i]->vf_10();
        }
    }
    sub_0af3ef0();
}

// @func 0x00af3e20 sym=_ZN9Unk_NdHud11sub_0af3e20Ev
// Slot +0x30: element slot +0x38 on both lists.
void Unk_NdHud::sub_0af3e20()
{
    for (uint32_t i = 0; i < m_40; i++)
        m_48[i]->vf_38();
    for (uint32_t i = 0; i < m_104; i++) {
        if (m_108[i])
            m_108[i]->vf_38();
    }
}

// @func 0x00af3ea0
// True when the rectangles overlap (touching counts).  Each test is written as "end < start,
// then false" [V setbe on the last compare; the far edge is computed first].
bool sub_0af3ea0(const Unk_NdHudRect4* a, const Unk_NdHudRect4* b)
{
    if (a->m_x + a->m_w < b->m_x)
        return false;
    if (a->m_y + a->m_h < b->m_y)
        return false;
    if (b->m_x + b->m_w < a->m_x)
        return false;
    if (b->m_y + b->m_h < a->m_y)
        return false;
    return true;
}

// @func 0x00af3ef0 sym=_ZN9Unk_NdHud11sub_0af3ef0Ev
// Slot +0x58: computes the visible mask for this frame.  While the clocks are stopped
// (g_1524a70.field_20->field_17) the previous mask is restored.
void Unk_NdHud::sub_0af3ef0()
{
    m_22 = 0;
    if (g_1524a70.field_20->field_17) {
        m_08 = m_0c;
    } else {
        m_08 = m_18 & (m_08 | 1) & m_1c;   // Q14: operand order (pure commutation)
        if (g_1520720->vtbl->slot_38(g_1520720)) {
            m_08 = 0;
            m_0c = 0;
        }
        // field_17 is tested again here (it cannot be set on this path) [V 0xaf3f78].
        if (m_21 && m_14 && !m_15 && g_1524a70.field_18->field_90.m_deltaTime == 0.0f &&
            !g_1524a70.field_20->field_17) {
            m_08 = 0;
            m_0c = 0;
        }
    }
}

// @func 0x00af3f90 sym=_ZN9Unk_NdHud11sub_0af3f90EPv
// Slot +0x28: slot +0x60 while initialised and enabled.
void Unk_NdHud::sub_0af3f90(void* p)
{
    if (m_21 && m_14)
        sub_0af3fb0(p);
}

// @func 0x00af4030 sym=_ZN9Unk_NdHud11sub_0af4030EP23Unk_NdHudManagedElement
// Element visible in this frame's mask (id -1 = always) and active (element slot +0x40).  The
// mask test is evaluated before the virtual call [V].
bool Unk_NdHud::sub_0af4030(Unk_NdHudManagedElement* pElem)
{
    const uint32_t id = pElem->m_08;
    const bool always = id == 0xffffffffu;
    const bool inMask = (m_08 & id) != 0;
    // Q14: Combine the always-visible and mask tests before the element check.
    const int visibleByMask = always || inMask;
    return pElem->sub_0af46e0() && visibleByMask;
}

// @func 0x00af3fb0 sym=_ZN9Unk_NdHud11sub_0af3fb0EPv
// Slot +0x60: element slot +0x28 on the visible fixed elements.
void Unk_NdHud::sub_0af3fb0(void* p)
{
    for (uint32_t i = 0; i < m_40; i++) {
        Unk_NdHudManagedElement* pElem = m_48[i];
        if (sub_0af4030(pElem))
            pElem->vf_28(p);
    }
}

// @func 0x00af4060 sym=_ZN9Unk_NdHud11sub_0af4060EPvjj
// Per-frame update (GameFramePreRenderUpdate): slot +0x68, then clears the fixed elements' m_14
// (and m_0c for those in m_100).  Disabled: slot +0x80 only.
void Unk_NdHud::sub_0af4060(void* p, uint32_t b, uint32_t c)
{
    if (!m_21)
        return;
    if (!m_14) {
        sub_0af4350();
        return;
    }
    sub_0af4250(p, 0);
    for (uint32_t i = 0; i < m_40; i++) {
        Unk_NdHudManagedElement* pElem = m_48[i];
        if (pElem) {
            if (pElem->m_08 & m_100)
                pElem->m_0c = 0;
            pElem->m_14 = 0;
        }
    }
}

// @func 0x00af40e0 sym=_ZN9Unk_NdHud11sub_0af40e0EPvj
// Slot +0x70: element slot +0x30 on the visible elements of both lists; the fixed ones also copy
// m_0c to m_10.  The optional list tests slot +0x40 once more before the visibility test.
void Unk_NdHud::sub_0af40e0(void* p, uint32_t b)
{
    for (uint32_t i = 0; i < m_40; i++) {
        Unk_NdHudManagedElement* pElem = m_48[i];
        if (sub_0af4030(pElem))
            pElem->vf_30(p);
        pElem->m_10 = pElem->m_0c;
    }
    for (uint32_t i = 0; i < m_104; i++) {
        Unk_NdHudManagedElement* pElem = m_108[i];
        if (pElem && pElem->sub_0af46e0() && sub_0af4030(pElem))
            pElem->vf_30(p);
    }
}

// @func 0x00af41e0 sym=_ZN9Unk_NdHud11sub_0af41e0EPvjj
// Second per-frame update: slot +0x70 and the same element reset as sub_0af4060, then the mask
// moves to m_0c.
void Unk_NdHud::sub_0af41e0(void* p, uint32_t b, uint32_t c)
{
    if (m_21 && m_14) {
        sub_0af40e0(p, 0);
        for (uint32_t i = 0; i < m_40; i++) {
            Unk_NdHudManagedElement* pElem = m_48[i];
            if (pElem) {
                if (pElem->m_08 & m_100)
                    pElem->m_0c = 0;
                pElem->m_14 = 0;
            }
        }
    }
    m_0c = m_08;
    m_08 = 0;
}

// @func 0x00af4250 sym=_ZN9Unk_NdHud11sub_0af4250EPvj
// Slot +0x68: element slot +0x18, otherwise as sub_0af40e0.
void Unk_NdHud::sub_0af4250(void* p, uint32_t b)
{
    for (uint32_t i = 0; i < m_40; i++) {
        Unk_NdHudManagedElement* pElem = m_48[i];
        if (sub_0af4030(pElem))
            pElem->vf_18(p);
        pElem->m_10 = pElem->m_0c;
    }
    for (uint32_t i = 0; i < m_104; i++) {
        Unk_NdHudManagedElement* pElem = m_108[i];
        if (pElem && pElem->sub_0af46e0() && sub_0af4030(pElem))
            pElem->vf_18(p);
    }
}

// @func 0x00af4350 sym=_ZN9Unk_NdHud11sub_0af4350Ev
// Slot +0x80: empty.  UNRESOLVED: parameters (sub_0af4060 tail-calls it with its rsi intact).
void Unk_NdHud::sub_0af4350()
{
}

// @func 0x00af4360 sym=_ZN9Unk_NdHud11sub_0af4360EPv
// Slot +0x78: element slot +0x20 on the visible fixed elements, copying m_0c to m_10.
void Unk_NdHud::sub_0af4360(void* p)
{
    for (uint32_t i = 0; i < m_40; i++) {
        Unk_NdHudManagedElement* pElem = m_48[i];
        if (sub_0af4030(pElem))
            pElem->vf_20(p);
        pElem->m_10 = pElem->m_0c;
    }
}

// @func 0x00af43e0 sym=_ZN9Unk_NdHud22SetDisplayWindowAspectEP17Unk_WindowContextbjjf
// Only does anything in render modes 2 / 3 / 4, and then asserts first ("TODO - Defer this via
// the HudDrawQueue"); the assert continues into the call.
void Unk_NdHud::SetDisplayWindowAspect(Unk_WindowContext* pWin, bool a, uint32_t b, uint32_t c, float f)
{
    if (sub_0aebb90(g_181a770) || sub_0aebbf0((const Unk_RenderOptions*)g_181a770)) {
        RECON_ASSERTF(false, "false",
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/gui/nd-hud.cpp",
                      "SetDisplayWindowAspect", 0x198, "TODO - Defer this via the HudDrawQueue");
        sub_0bac140(pWin);
        sub_0aae330(NdHud_Screens()[m_508].m_20, a, b, c, f);
    }
}

// @func 0x00af44d0 sym=_ZN9Unk_NdHud22SetDisplayWindowAspectEP17Unk_WindowContextDv4_f
// Vector overload; passes 400.0 as the second value.
void Unk_NdHud::SetDisplayWindowAspect(Unk_WindowContext* pWin, __m128 v)
{
    if (sub_0aebb90(g_181a770) || sub_0aebbf0((const Unk_RenderOptions*)g_181a770)) {
        RECON_ASSERTF(false, "false",
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/gui/nd-hud.cpp",
                      "SetDisplayWindowAspect", 0x1a7, "TODO - Defer this via the HudDrawQueue");
        sub_0bac140(pWin);
        sub_0aae320(NdHud_Screens()[m_508].m_20, v, 400.0f);
    }
}

// @func 0x00af45b0 sym=_ZN9Unk_NdHud20SetBlankWindowAspectEP17Unk_WindowContextbjj
// As SetDisplayWindowAspect, render modes 2 / 3 only.
void Unk_NdHud::SetBlankWindowAspect(Unk_WindowContext* pWin, bool a, uint32_t b, uint32_t c)
{
    if (sub_0aebb90(g_181a770)) {
        RECON_ASSERTF(false, "false",
                      "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/gui/nd-hud.cpp",
                      "SetBlankWindowAspect", 0x1b6, "TODO - Defer this via the HudDrawQueue");
        sub_0bac140(pWin);
        sub_0aae340(NdHud_Screens()[m_508].m_20, a, b, c);
    }
}

// @func 0x00af4690 sym=_ZN9Unk_NdHud11sub_0af4690Ej
// The first fixed element with this id decides: visible and active.  False when there is none.
bool Unk_NdHud::sub_0af4690(uint32_t id)
{
    const uint32_t n = m_40;
    for (uint32_t i = 0; i < n; i++) {
        Unk_NdHudManagedElement* pElem = m_48[i];
        // Q14: Return immediately on success and stop at the first matching ID on failure.
        if (pElem->m_08 == id) {
            if (sub_0af4030(pElem))
                return true;
            break;
        }
    }
    return false;
}

// @func 0x00af46e0 sym=_ZN23Unk_NdHudManagedElement11sub_0af46e0Ev
// Element slot +0x40: inactive while the game mode object hides this id; otherwise
// m_0c != 0 and m_14 == 0.
bool Unk_NdHudManagedElement::sub_0af46e0()
{
    if (m_08 != 0xffffffffu && NdHud_GameMode()->vf_00() && (m_08 & NdHud_GameMode()->vf_20()))
        return false;
    return m_0c != 0 && m_14 == 0;
}

// @func 0x00af4740 sym=_ZN9Unk_NdHud11sub_0af4740Ej
// Shows an id: adds it to the mask and marks the fixed elements with this id; an element whose
// m_10 is not 1 also records the current frame.
void Unk_NdHud::sub_0af4740(uint32_t id)
{
    m_08 |= id;
    const uint32_t n = m_40;   // INFERRED: loaded once [V 0xaf4743]
    for (uint32_t i = 0; i < n; i++) {
        Unk_NdHudManagedElement* pElem = m_48[i];
        if (pElem && pElem->m_08 == id) {
            pElem->m_0c = 1;
            if (pElem->m_10 != 1)
                pElem->m_18 = g_1524a70.field_18->field_90.m_frame;
        }
    }
}

// @func 0x00af47a0 sym=_ZN9Unk_NdHud14ReadConfigFileEv
// Slot +0x18: deletes both element lists, looks a pointer up in a script module (result
// unused) and asserts that a material table is set.
void Unk_NdHud::ReadConfigFile()
{
    for (uint32_t i = 0; i < m_40; i++) {
        if (m_48[i])
            delete m_48[i];
    }
    m_40 = 0;
    memset(m_48, 0, sizeof(m_48));
    for (uint32_t i = 0; i < m_104; i++) {
        if (m_108[i])
            delete m_108[i];
    }
    memset(&m_104, 0, sizeof(m_104) + sizeof(m_108));   // 0x404 bytes [V]
    LookupPointerInModule(0x9353ed16, 0x863652c5);
    RECON_ASSERT(m_28 != NULL, "GetMaterialTable()",
                 "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/gui/nd-hud.cpp",
                 "ReadConfigFile", 0x205);
}

// ---- text boxes ---------------------------------------------------------------------------

// Packed text colour: 0..1 components times 255, alpha also times 'alpha' and the global HUD
// alpha g_1526220; red in the top byte.  INFERRED helper (the same sequence is inlined in every
// text function).
static inline uint32_t NdHud_PackColor(float r, float g, float b, float a)
{
    return ((uint32_t)(uint8_t)(int)r << 24) | ((uint32_t)(uint8_t)(int)g << 16) |
           ((uint32_t)(uint8_t)(int)b << 8) | (uint32_t)(uint8_t)(int)a;
}

// @func 0x00af48c0
// Formatted text in a box.  A first pass with flag 4 (measure [I]) returns the text width in
// params +0x94; the second pass aligns the text (align 2 right, flag 1 centre, align 3/4 centre
// vertically).  Text wider than the box (or m_2d) is clipped to the box; with m_2e it scrolls
// back and forth (40 + overflow units per cycle at 20 per second of field_120's 1/300 s clock,
// fading in and out over 20 units).  'alt' draws through sub_0baeca0 instead of sub_0bae030.
void sub_0af48c0(bool alt, const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...)
{
    Unk_HudTextParams params;
    const float w1 = pBox->m_w + 1.0f;
    params.m_94[0] = 10000.0f;
    params.m_94[1] = 10000.0f;
    params.m_28 = 0xffffffffu;
    params.m_34 = 4;
    if (pBox->m_2c)
        params.m_34 |= 0x10;
    else
        params.m_94[0] = w1;
    const uint32_t align = pBox->m_align;
    if (align == 1 || align == 3) {
        params.m_34 |= 1;
        params.m_94[0] = w1;
    } else if (align == 2) {
        params.m_34 |= 2;
    }
    params.m_00[0] = pOffset->x + pBox->m_x;
    params.m_00[1] = pOffset->y + pBox->m_y;
    params.m_30 = 1;
    params.m_20[1] = pBox->m_scale;
    params.m_20[0] = pBox->m_scale;
    params.m_2c = pBox->m_18;
    if (pBox->m_2f)
        params.m_34 |= 8;

    char text[0xa00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    sub_0bae030(&params, text);

    const float measured = params.m_94[0];
    const float x0 = pOffset->x + pBox->m_x;
    const float y0 = pOffset->y + pBox->m_y;
    params.m_00[0] = x0;
    params.m_00[1] = y0;
    const uint32_t flags = params.m_34;
    params.m_34 = flags & ~4u;
    float width;
    if (pBox->m_2c && (uint32_t)(pBox->m_align - 1) >= 3)
        width = 10000.0f;
    else
        width = measured + 1.0f;
    params.m_94[0] = width;
    if (pBox->m_align == 2) {
        params.m_00[0] = x0 + (pBox->m_w - width);
    } else {
        if (flags & 1)
            params.m_00[0] = x0 + (pBox->m_w - width) * 0.5f;
        if ((uint32_t)(pBox->m_align - 3) < 2)
            params.m_00[1] = y0 + (pBox->m_h - params.m_94[1]) * 0.5f;
    }
    params.m_94[1] = pBox->m_h;

    float a = alpha;
    if (pBox->m_2d || measured > w1) {
        const float over = (w1 < measured) ? (measured - w1) + 1.0f : 0.0f;
        params.m_08[2] = x0;
        params.m_08[3] = x0 + pBox->m_w;
        params.m_18 = y0;
        params.m_1c = y0 + 1000.0f;
        if (flags & 2) {
            params.m_00[0] = over + params.m_00[0];
            params.m_94[0] = width - over;
        } else {
            params.m_94[0] = pBox->m_w + 1.0f;
        }
        if (!pBox->m_2e) {
            params.m_34 |= 0x20;
        } else {
            const float x = params.m_00[0];
            const float period = over + 40.0f;
            params.m_94[0] = over + params.m_94[0];
            const float t = fmodf((float)g_1524a70.field_18->field_120.m_frame / 300.0f * 20.0f, period);
            if (t < 20.0f) {
                a = t / 20.0f * alpha;
            } else {
                float shift;
                if (t > over + 20.0f) {
                    a = (period - t) / 20.0f * alpha;
                    shift = over + 20.0f;
                } else {
                    shift = t;
                }
                params.m_00[0] = x - (shift + -20.0f);
            }
        }
    }

    const float k = 255.0f;
    params.m_28 = NdHud_PackColor(k * pBox->m_color[0], k * pBox->m_color[1], k * pBox->m_color[2],
                                  a * (k * pBox->m_color[3]) * g_1526220);
    void (*draw)(const Unk_HudTextParams*, const char*) = sub_0bae030;
    if (alt)
        draw = sub_0baeca0;
    draw(&params, text);
}

// @func 0x00af4de0
// Clears the file-static counter g_181e3d0.
void sub_0af4de0(void)
{
    g_181e3d0 = 0;
}

// @func 0x00af4df0
// Measures formatted text in a box (flag 4 [I]); true when it is taller than the box + 1 or the
// box has m_2d.
bool sub_0af4df0(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, const char* fmt, ...)
{
    Unk_HudTextParams params;
    const float h1 = 1.0f + pBox->m_h;
    const float w1 = 1.0f + pBox->m_w;
    params.m_28 = 0xffffffffu;
    params.m_34 = 4;
    params.m_94[1] = 10000.0f;
    params.m_94[0] = w1;
    const uint32_t align = pBox->m_align;
    if (align == 1 || align == 3) {
        params.m_34 |= 1;
        params.m_94[0] = w1;
    } else if (align == 2) {
        params.m_34 |= 2;
    }
    params.m_00[0] = pOffset->x + pBox->m_x;
    params.m_00[1] = pOffset->y + pBox->m_y;
    params.m_30 = 1;
    params.m_20[1] = pBox->m_scale;
    params.m_20[0] = pBox->m_scale;
    params.m_2c = pBox->m_18;

    char text[0xa00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    sub_0bae030(&params, text);
    return params.m_94[1] > h1 || pBox->m_2d;
}

// First pass of the text variants 0xaf5010 / 0xaf5570 (render-35): the measure set-up of
// sub_0af48c0 without the m_2c / m_2f flags (m_94[0] is always w1) [V 0xaf50a2..0xaf5209].
static inline void NdHud_MeasureText(Unk_HudTextParams* params, const Unk_NdHudTextBox* pBox,
                                     const Unk_HudVec2* pOffset, float w1)
{
    params->m_28 = 0xffffffffu;
    params->m_34 = 4;
    params->m_94[1] = 10000.0f;
    params->m_94[0] = w1;
    const uint32_t align = pBox->m_align;
    if (align == 1 || align == 3) {
        params->m_34 |= 1;
        params->m_94[0] = w1;
    } else if (align == 2) {
        params->m_34 |= 2;
    }
    params->m_00[0] = pOffset->x + pBox->m_x;
    params->m_00[1] = pOffset->y + pBox->m_y;
    params->m_30 = 1;
    params->m_20[1] = pBox->m_scale;
    params->m_20[0] = pBox->m_scale;
    params->m_2c = pBox->m_18;
}

// Second pass: horizontal placement from the measured width (as in sub_0af48c0, without the
// vertical centring).  Returns the flags of the first pass.
static inline uint32_t NdHud_PlaceText(Unk_HudTextParams* params, const Unk_NdHudTextBox* pBox, float x0, float y0)
{
    const float measured = params->m_94[0];
    params->m_00[0] = x0;
    params->m_00[1] = y0;
    const uint32_t flags = params->m_34;
    params->m_34 = flags & ~4u;
    float width;
    if (pBox->m_2c && (uint32_t)(pBox->m_align - 1) >= 3) {
        width = 10000.0f;
        params->m_94[0] = width;
    } else {
        width = measured + 1.0f;
        params->m_94[0] = width;
        if (pBox->m_align == 2) {
            params->m_00[0] = x0 + (pBox->m_w - width);
            return flags;
        }
    }
    if (flags & 1)
        params->m_00[0] = x0 + (pBox->m_w - width) * 0.5f;
    return flags;
}

// @func 0x00af5010
// (render-35) Formatted text in a box that scrolls vertically when it is taller than the box
// (or m_2d): clipped to the box, the scroll offset g_181e3d0 (file-static, read as a float here)
// follows the stick value at g_1524a70.field_18 +0xe9c (dead zone 0.2, 200 units per second)
// and is clamped to the overflow.  Also looks up material 0xf518a1aa (result unused).
void sub_0af5010(bool alt, const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...)
{
    Unk_HudTextParams params;
    const float h1 = pBox->m_h + 1.0f;
    const float w1 = pBox->m_w + 1.0f;
    NdHud_MeasureText(&params, pBox, pOffset, w1);

    char text[0xa00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    sub_0bae030(&params, text);

    const float measuredH = params.m_94[1];
    NdHud_PlaceText(&params, pBox, pOffset->x + pBox->m_x, pOffset->y + pBox->m_y);
    if (pBox->m_2d || measuredH > h1) {
        const float over = (h1 < measuredH) ? (measuredH - h1) + 1.0f : 0.0f;
        // Inlined sub_0af54e0(0xf518a1aa, 0); the reference is not used.
        Unk_MaterialTable* pLevelTable = NdHud_MaterialTables()->m_28;
        if (pLevelTable == NULL || sub_0afe0f0(pLevelTable, 0xf518a1aa) == 0xffffffffu) {
            Unk_MaterialTable* pGlobal = NdHud_MaterialTables()->m_30;
            if (pGlobal)
                sub_0afe0f0(pGlobal, 0xf518a1aa);
        }
        const float x0 = pOffset->x + pBox->m_x;
        params.m_08[2] = x0;
        params.m_08[3] = x0 + pBox->m_w;
        const float y0 = pOffset->y + pBox->m_y;
        params.m_18 = y0;
        params.m_1c = y0 + pBox->m_h;
        float h;
        if (!(params.m_34 & 2)) {
            h = pBox->m_h + 1.0f;
        } else {
            params.m_00[1] = over + params.m_00[1];
            h = params.m_94[1] - over;
        }
        params.m_94[1] = over + h;

        float* pScroll = (float*)&g_181e3d0;   // the counter is a float here [V 0xaf53ed]
        const uint8_t* pFrameInfo = (const uint8_t*)g_1524a70.field_18;
        const float stick = *(const float*)(pFrameInfo + 0xe9c);
        float scroll;
        if (stick < -0.2f || stick > 0.2f) {
            scroll = stick * (g_1524a70.field_18->field_120.m_deltaTime * 200.0f) + *pScroll;
            *pScroll = scroll;
        } else {
            scroll = *pScroll;
        }
        if (scroll > over) {
            *pScroll = over;
            scroll = over;
        } else if (0.0f > scroll) {
            scroll = 0.0f;
            *pScroll = 0.0f;
        }
        params.m_00[1] = params.m_00[1] - scroll;
    }

    const float k = 255.0f;
    params.m_28 = NdHud_PackColor(k * pBox->m_color[0], k * pBox->m_color[1], k * pBox->m_color[2],
                                  k * pBox->m_color[3] * alpha * g_1526220);
    void (*draw)(const Unk_HudTextParams*, const char*) = sub_0bae030;
    if (alt)
        draw = sub_0baeca0;
    draw(&params, text);
}

// @func 0x00af5570
// (render-35) Formatted text in a box that scrolls vertically back and forth when taller than
// the box (or m_2d): the vertical counterpart of sub_0af48c0's m_2e scrolling (40 + overflow
// units per cycle at 20 per second of field_120's 1/300 s clock, fading over 20 units).
void sub_0af5570(bool alt, const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...)
{
    Unk_HudTextParams params;
    const float w1 = pBox->m_w + 1.0f;
    const float h1 = pBox->m_h + 1.0f;
    NdHud_MeasureText(&params, pBox, pOffset, w1);

    char text[0xa00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    sub_0bae030(&params, text);

    const float measuredH = params.m_94[1];
    const float x0 = pOffset->x + pBox->m_x;
    const float y0 = pOffset->y + pBox->m_y;
    const uint32_t flags = NdHud_PlaceText(&params, pBox, x0, y0);
    float a = alpha;
    if (pBox->m_2d || measuredH > h1) {
        params.m_08[2] = x0;
        const float over = (h1 < measuredH) ? (measuredH - h1) + 1.0f : 0.0f;
        params.m_08[3] = x0 + pBox->m_w;
        params.m_18 = y0;
        params.m_1c = y0 + pBox->m_h;
        float y = y0;
        if (!(flags & 2)) {
            params.m_94[1] = pBox->m_h + 1.0f;
        } else {
            y = over + y0;
            params.m_00[1] = y;
            params.m_94[1] = measuredH - over;
        }
        const float period = over + 40.0f;
        const float t = fmodf((float)g_1524a70.field_18->field_120.m_frame / 300.0f * 20.0f, period);
        if (t < 20.0f) {
            a = t / 20.0f * alpha;
        } else {
            float shift;
            if (t > over + 20.0f) {
                a = (period - t) / 20.0f * alpha;
                shift = over + 20.0f;
            } else {
                shift = t;
            }
            params.m_00[1] = y - (shift + -20.0f);
        }
    }

    const float k = 255.0f;
    params.m_28 = NdHud_PackColor(k * pBox->m_color[0], k * pBox->m_color[1], k * pBox->m_color[2],
                                  a * (k * pBox->m_color[3]) * g_1526220);
    void (*draw)(const Unk_HudTextParams*, const char*) = sub_0bae030;
    if (alt)
        draw = sub_0baeca0;
    draw(&params, text);
}

// @func 0x00af54e0
// Material reference by id: the level table (g_1524a70 +0x60 -> +0x28) when kind is 0 and the id
// is found there, else the global table (+0x30) with kind 1 (index -1 when there is none).
Unk_HudTexRef sub_0af54e0(uint32_t id, uint32_t kind)
{
    Unk_HudTexRef ref;
    if (kind == 0) {
        Unk_MaterialTable* pLevel = NdHud_MaterialTables()->m_28;
        if (pLevel) {
            const uint32_t index = sub_0afe0f0(pLevel, id);
            if (index != 0xffffffffu) {
                ref.m_words[0] = id;
                ref.m_words[1] = kind;
                ref.m_index = index;
                return ref;
            }
        }
    }
    ref.m_words[0] = id;
    ref.m_words[1] = 1;
    ref.m_index = 0xffffffffu;
    Unk_MaterialTable* pGlobal = NdHud_MaterialTables()->m_30;
    if (pGlobal)
        ref.m_index = sub_0afe0f0(pGlobal, id);
    return ref;
}

// @func 0x00af5c70
// sub_0af48c0 through sub_0baeca0, with the text formatted here first ("%s").
void sub_0af5c70(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...)
{
    char text[0xa00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    sub_0af48c0(true, pBox, pOffset, alpha, "%s", text);
}

// @func 0x00af5d60
// The same wrapper for sub_0af5010.
void sub_0af5d60(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...)
{
    char text[0xa00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    sub_0af5010(true, pBox, pOffset, alpha, "%s", text);
}

// @func 0x00af5e50
// The same wrapper for sub_0af5570.
void sub_0af5e50(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...)
{
    char text[0xa00];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    sub_0af5570(true, pBox, pOffset, alpha, "%s", text);
}

// @func 0x00af5f40
// Simple text (up to 0xff characters) pushed onto the HUD draw queue; align 3/4 is centred
// vertically after a measuring draw (flag 4 [I]).
void sub_0af5f40(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha,
                 const char* fmt, ...)
{
    Unk_HudTextParams params;
    const uint32_t align = pBox->m_align;
    if (align == 3 || align == 1)
        params.m_34 = 1;
    else if (align == 2)
        params.m_34 = 2;
    else
        params.m_34 = 0;
    params.m_94[0] = pBox->m_w;
    params.m_94[1] = 1000.0f;
    params.m_30 = 1;
    params.m_20[1] = pBox->m_scale;
    params.m_20[0] = pBox->m_scale;
    params.m_00[0] = pOffset->x + pBox->m_x;
    params.m_00[1] = pOffset->y + pBox->m_y;
    params.m_2c = pBox->m_18;
    const float k = 255.0f;
    params.m_28 = NdHud_PackColor(k * pBox->m_color[0], k * pBox->m_color[1], k * pBox->m_color[2],
                                  k * pBox->m_color[3] * alpha * g_1526220);

    char text[0x100];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    if ((uint32_t)(pBox->m_align - 3) < 2) {
        params.m_34 |= 4;
        sub_0bae030(&params, text);
        params.m_00[1] = pOffset->y + pBox->m_y + (pBox->m_h - params.m_94[1]) * 0.5f;
        params.m_94[0] = pBox->m_w;
        params.m_34 &= ~4u;
    }
    if (pBox->m_2c)
        params.m_34 |= 0x10;
    params.m_90 = sub_0ba1150();
    g_181db90.PushDrawGameTextSimpleItem(&params, text);
}

// @func 0x00af6200
// Scaled text (up to 0x7f characters) drawn through sub_0baeca0; 'scale' grows the box around its
// centre.
void sub_0af6200(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, float alpha, float scale,
                 const char* fmt, ...)
{
    Unk_HudTextParams params;
    const uint32_t align = pBox->m_align;
    if (align == 2)
        params.m_34 = 2;
    else if (align == 1)
        params.m_34 = 1;
    else
        params.m_34 = 0;
    params.m_94[0] = pBox->m_w * scale;
    params.m_94[1] = 1000.0f;
    params.m_30 = 1;
    const float s = scale * pBox->m_scale;
    params.m_20[1] = s;
    params.m_20[0] = s;
    const float grow = scale + -1.0f;
    params.m_00[0] = pOffset->x + pBox->m_x - grow * (pBox->m_w * 0.5f);
    params.m_00[1] = pOffset->y + pBox->m_y - grow * (0.5f * pBox->m_h);
    params.m_2c = pBox->m_18;
    const float k = 255.0f;
    params.m_28 = NdHud_PackColor(k * pBox->m_color[0], k * pBox->m_color[1], k * pBox->m_color[2],
                                  k * pBox->m_color[3] * alpha * g_1526220);

    char text[0x80];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    if (pBox->m_2c)
        params.m_34 |= 0x10;
    sub_0baeca0(&params, text);
}

// @func 0x00af6470
// As sub_0af6200 with the colour multiplied by 'pTint' instead of an alpha; m_2f adds flag 8.
void sub_0af6470(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, const Unk_Vec4f* pTint,
                 float scale, const char* fmt, ...)
{
    Unk_HudTextParams params;
    const uint32_t align = pBox->m_align;
    if (align == 2)
        params.m_34 = 2;
    else if (align == 1)
        params.m_34 = 1;
    else
        params.m_34 = 0;
    params.m_94[0] = pBox->m_w * scale;
    params.m_94[1] = 1000.0f;
    params.m_30 = 1;
    const float s = scale * pBox->m_scale;
    params.m_20[1] = s;
    params.m_20[0] = s;
    const float grow = scale + -1.0f;
    params.m_00[0] = pOffset->x + pBox->m_x - grow * (pBox->m_w * 0.5f);
    params.m_00[1] = pOffset->y + pBox->m_y - grow * (0.5f * pBox->m_h);
    params.m_2c = pBox->m_18;
    const float k = 255.0f;
    const Unk_Vec4f tint = *pTint;
    params.m_28 = NdHud_PackColor(tint.m[0] * pBox->m_color[0] * k, tint.m[1] * pBox->m_color[1] * k,
                                  tint.m[2] * pBox->m_color[2] * k,
                                  tint.m[3] * pBox->m_color[3] * k * g_1526220);

    char text[0x80];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    if (pBox->m_2c)
        params.m_34 |= 0x10;
    if (pBox->m_2f)
        params.m_34 |= 8;
    sub_0baeca0(&params, text);
}

// @func 0x00af6720
// Material reference by name: the name is lower-cased (ASCII A-Z, at most 0xff characters) and
// hashed with StringToStringId, then resolved as in sub_0af54e0 (inlined there).
Unk_HudTexRef sub_0af6720(const char* name, uint32_t kind)
{
    char lower[0x100];
    uint32_t i;
    for (i = 0; i != sizeof(lower); i++) {
        const char c = name[i];
        if (!c)
            break;
        lower[i] = (char)(c + ((uint8_t)(c - 'A') < 26 ? 0x20 : 0));
    }
    if (i == sizeof(lower))
        lower[sizeof(lower) - 1] = 0;
    else
        lower[i] = 0;
    return sub_0af54e0(StringToStringId(lower, false), kind);
}

// ---- material references --------------------------------------------------------------------

// @func 0x00af6800
// Resolves a cached material reference (Unk_NdHudMatCache): an unresolved entry (index < 0) is
// looked up by m_08, or by m_00 (then stored in m_08) when m_08 is 0, and the index is cached.
// m_04 == 0x4240ef2e selects the global table (kind 1).  The sub_0af54e0 lookup is inlined.
Unk_HudTexRef sub_0af6800(void* p)
{
    Unk_NdHudMatCache* pCache = (Unk_NdHudMatCache*)p;
    const uint32_t kind = pCache->m_04 == 0x4240ef2e;
    Unk_HudTexRef ref;
    if (pCache->m_0c >= 0) {
        ref.m_words[0] = pCache->m_08;
        ref.m_words[1] = kind;
        ref.m_index = (uint32_t)pCache->m_0c;
        return ref;
    }
    if (pCache->m_08) {
        ref = sub_0af54e0(pCache->m_08, kind);
    } else {
        ref = sub_0af54e0(pCache->m_00, kind);
        pCache->m_08 = ref.m_words[0];
    }
    pCache->m_0c = (int32_t)ref.m_index;
    return ref;
}

// @func 0x00af6920
// Material entry of a reference.  Kinds 1 / 2 use the global table (+0x30) / third table (+0x38)
// and look the id up when the index is negative; any other kind uses the level table (+0x28)
// without a NULL test or lookup.  GetMaterial (material-table.h) is inlined with its assert.
void* sub_0af6920(Unk_HudTexRef ref)
{
    Unk_MaterialTable* pTable;
    uint32_t index = ref.m_index;
    // Q14: the kind 1 and kind 2 paths are written out separately; the original branches to
    // each table load (no select) and shares the tail.
    if (ref.m_words[1] == 1) {
        pTable = NdHud_MaterialTables()->m_30;
        if (!pTable)
            return NULL;
        if ((int32_t)index < 0)
            index = sub_0afe0f0(pTable, ref.m_words[0]);
    } else if (ref.m_words[1] == 2) {
        pTable = NdHud_MaterialTables()->m_38;
        if (!pTable)
            return NULL;
        if ((int32_t)index < 0)
            index = sub_0afe0f0(pTable, ref.m_words[0]);
    } else {
        pTable = NdHud_MaterialTables()->m_28;
    }
    if (index == 0xffffffffu)
        return NULL;
    // Q14: operands swapped against the assert text; the original compares count > index.
    RECON_ASSERT(pTable->count > index, "index < m_numMaterials",
                 ".\\ndlib/render/interface/material-table.h", "GetMaterial", 0xa6);
    return (char*)pTable->entries + (size_t)index * 0x28;   // entry stride 0x28 [V 0xaf69bd]
}

// ---- misc -------------------------------------------------------------------------------------

// @func 0x00af71a0
// Debug text: forwards to the TU 1361 va_list printer with its third argument 1.  Roles INFERRED
// from sub_0bada70's prototype.
void sub_0af71a0(Unk_WindowContext* pWin, uint32_t a, const char* fmt, float x, float y, float c,
                 float d, ...)
{
    va_list args;
    va_start(args, d);
    sub_0bad000(pWin, a, 1, fmt, args, x, y, c, d);
    va_end(args);
}

// @func 0x00af7220
// Screen position (1280x720 [I]) of a point seen from render camera 'index'.
Unk_HudVec2 sub_0af7220(uint32_t index, const Unk_Vec4f* pPoint)
{
    float x, y;
    sub_0aad820((const Unk_RenderCamera*)sub_0aa82a0(index), &x, &y, pPoint);
    Unk_HudVec2 pos;
    pos.x = x;
    pos.y = y;
    return pos;
}

// ---- interpolation ----------------------------------------------------------------------------
// Two forms appear: vectors as a + t * (b - a), pairs as (1 - t) * a + t * b [V].

static inline __m128 NdHud_LerpV(const float* a, const float* b, __m128 t)
{
    const __m128 va = _mm_loadu_ps(a);
    return _mm_add_ps(va, _mm_mul_ps(t, _mm_sub_ps(_mm_loadu_ps(b), va)));
}
static inline Unk_HudVec2 NdHud_LerpPair(const Unk_HudVec2& a, const Unk_HudVec2& b, float s, float t)
{
    Unk_HudVec2 r;
    r.x = s * a.x + t * b.x;
    r.y = s * a.y + t * b.y;
    return r;
}

// @func 0x00af7a70
// Text box between a and b: rectangle and colour as vectors, scale and m_18 as pairs; align and
// the flags m_2c / m_2d / m_2e come from a (m_2f is not written).
Unk_NdHudTextBox sub_0af7a70(const Unk_NdHudTextBox* a, const Unk_NdHudTextBox* b, float t)
{
    Unk_NdHudTextBox r;
    const __m128 vt = _mm_set1_ps(t);
    r.m_align = a->m_align;
    r.m_2c = a->m_2c;
    _mm_storeu_ps(r.m_color, NdHud_LerpV(a->m_color, b->m_color, vt));
    _mm_storeu_ps(&r.m_x, NdHud_LerpV(&a->m_x, &b->m_x, vt));
    const float s = 1.0f - t;
    r.m_scale = s * a->m_scale + t * b->m_scale;
    r.m_18 = s * a->m_18 + t * b->m_18;
    r.m_2e = a->m_2e;
    r.m_2d = a->m_2d;
    return r;
}

// @func 0x00af7b00
// Rectangle between a and b (returned in xmm0:xmm1).
Unk_NdHudRect4 sub_0af7b00(const Unk_NdHudRect4* a, const Unk_NdHudRect4* b, float t)
{
    const float s = 1.0f - t;
    Unk_NdHudRect4 r;
    // Q14: Interpolate width first so the coordinate pair is evaluated together.
    r.m_w = s * a->m_w + t * b->m_w;
    r.m_x = s * a->m_x + t * b->m_x;
    r.m_y = s * a->m_y + t * b->m_y;
    r.m_h = s * a->m_h + t * b->m_h;
    return r;
}

// @func 0x00af7b40
// Unk_HudRect between a and b (four pairs).
Unk_HudRect sub_0af7b40(const Unk_HudRect* a, const Unk_HudRect* b, float t)
{
    const float s = 1.0f - t;
    Unk_HudRect r;
    r.m_x = s * a->m_x + t * b->m_x;   // +0x08 pair first [V 0xaf7b6d]
    r.m_y = s * a->m_y + t * b->m_y;
    r.m_w = s * a->m_w + t * b->m_w;
    r.m_h = s * a->m_h + t * b->m_h;
    r.m_uv0 = NdHud_LerpPair(a->m_uv0, b->m_uv0, s, t);
    r.m_uv1 = NdHud_LerpPair(a->m_uv1, b->m_uv1, s, t);
    return r;
}

// @func 0x00af7bd0
// Six pairs and a colour between a and b.
Unk_NdHudLerp40 sub_0af7bd0(const Unk_NdHudLerp40* a, const Unk_NdHudLerp40* b, float t)
{
    const float s = 1.0f - t;
    Unk_NdHudLerp40 r;
    r.m_pairs[1] = NdHud_LerpPair(a->m_pairs[1], b->m_pairs[1], s, t);
    r.m_pairs[0] = NdHud_LerpPair(a->m_pairs[0], b->m_pairs[0], s, t);
    r.m_pairs[2] = NdHud_LerpPair(a->m_pairs[2], b->m_pairs[2], s, t);
    r.m_pairs[3] = NdHud_LerpPair(a->m_pairs[3], b->m_pairs[3], s, t);
    r.m_pairs[4] = NdHud_LerpPair(a->m_pairs[4], b->m_pairs[4], s, t);
    r.m_pairs[5] = NdHud_LerpPair(a->m_pairs[5], b->m_pairs[5], s, t);
    _mm_storeu_ps(r.m_color.m, NdHud_LerpV(a->m_color.m, b->m_color.m, _mm_set1_ps(t)));
    return r;
}

// @func 0x00af7cb0
// Two pairs and a colour between a and b.
Unk_NdHudLerp20 sub_0af7cb0(const Unk_NdHudLerp20* a, const Unk_NdHudLerp20* b, float t)
{
    const float s = 1.0f - t;
    Unk_NdHudLerp20 r;
    r.m_pairs[1] = NdHud_LerpPair(a->m_pairs[1], b->m_pairs[1], s, t);
    r.m_pairs[0] = NdHud_LerpPair(a->m_pairs[0], b->m_pairs[0], s, t);
    _mm_storeu_ps(r.m_color.m, NdHud_LerpV(a->m_color.m, b->m_color.m, _mm_set1_ps(t)));
    return r;
}

// @func 0x00af7d30 sym=_ZN23Unk_NdHudManagedElementD0Ev
// @func 0x00af7d20 sym=_ZN23Unk_NdHudManagedElementD2Ev
Unk_NdHudManagedElement::~Unk_NdHudManagedElement()
{
}

// @func 0x00af7d40 sym=_ZN9Unk_NdHud11sub_0af7d40Ev
// Hud slot +0x48: empty.
void Unk_NdHud::sub_0af7d40()
{
}

// =============================================================================================
// Second batch (render-29).
// =============================================================================================

// @func 0x00af5a10
// Measures formatted text (up to 0xff characters) in a box at 'scale': the measuring draw (flag
// 4 [I]) of sub_0bae030, returning the width and height it reports (params +0x94).  m_2f adds
// flag 8.
Unk_HudVec2 sub_0af5a10(const Unk_NdHudTextBox* pBox, const char* fmt, float scale, ...)
{
    Unk_HudTextParams params;
    const uint32_t align = pBox->m_align;
    if (align == 3 || align == 1)
        params.m_34 = 1;
    else if (align == 2)
        params.m_34 = 2;
    else
        params.m_34 = 0;
    params.m_94[0] = pBox->m_w;
    params.m_94[1] = 999.0f;
    params.m_30 = 1;
    const float s = scale * pBox->m_scale;
    params.m_20[1] = s;
    params.m_20[0] = s;
    params.m_00[0] = pBox->m_x;
    params.m_00[1] = pBox->m_y;
    params.m_2c = pBox->m_18;
    if (pBox->m_2f)
        params.m_34 |= 8;
    const float k = 255.0f;
    params.m_28 = NdHud_PackColor(k * pBox->m_color[0], k * pBox->m_color[1], k * pBox->m_color[2],
                                  k * pBox->m_color[3] * g_1526220);

    char text[0x100];
    va_list args;
    va_start(args, scale);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    text[sizeof(text) - 1] = 0;
    params.m_34 |= 4;
    sub_0bae030(&params, text);
    Unk_HudVec2 size;
    size.x = params.m_94[0];
    size.y = params.m_94[1];
    return size;
}

// Three halves of pi (0x1171f20 / 0x1171f24 / 0x1171f28): the rotation is 3pi/2 - atan2(-dir.y, dir.x).
static const float kNdHudThreeHalfPi = 4.71238899230957f;

// Builds the sprite quad: centred on pos and rotated to face dir, or with its corner at pos.
// Top and bottom colours are both 'color', the second colour white.  [V 0xaf6c97..0xaf6db0]
static inline void NdHud_BuildSpriteQuad(Unk_HudQuad* pQuad, const Unk_Vec4f* pColor, bool rotate,
                                         Unk_HudVec2 pos, Unk_HudVec2 size, Unk_HudVec2 dir, Unk_HudVec2 uv0,
                                         Unk_HudVec2 uv1)
{
    Unk_Vec4f white = {{1.0f, 1.0f, 1.0f, 1.0f}};
    if (rotate) {
        Unk_HudVec2 p0;
        p0.x = pos.x - size.x * 0.5f;
        p0.y = pos.y - size.y * 0.5f;
        Unk_HudVec2 p1;
        p1.x = p0.x + size.x;
        p1.y = p0.y + size.y;
        sub_0af8000(pQuad, &p0, &p1, pColor, pColor, &uv0, &uv1, &white);
        sub_0af8420(pQuad, &pos, kNdHudThreeHalfPi - atan2f(-dir.y, dir.x));
    } else {
        Unk_HudVec2 p1;
        p1.x = pos.x + size.x;
        p1.y = pos.y + size.y;
        sub_0af8000(pQuad, &pos, &p1, pColor, pColor, &uv0, &uv1, &white);
    }
}

// A quad state on the stack: the batch, a cleared word and no textures.
static inline void NdHud_InitQuadState(Unk_HudQuadState* pState, void* pBatch)
{
    pState->m_batch = pBatch;
    *(uint64_t*)pState->pad_08 = 0;
    sub_0af8800(&pState->m_textures, NULL, NULL, NULL, NULL);
}

// @func 0x00af69d0
// Draws a sprite record: resolves and caches its material reference (sub_0af54e0 inlined, as in
// sub_0af6800), flips the texcoords as flagged, scales its alpha and draws it with sub_0af6c00.
void sub_0af69d0(void* pBatch, Unk_NdHudSprite* pSprite, const Unk_HudVec2* pOffset, float alpha)
{
    const uint32_t kind = pSprite->m_level == 0x4240ef2e;
    Unk_HudTexRef ref;
    if (pSprite->m_index >= 0) {
        ref.m_words[0] = pSprite->m_id;
        ref.m_words[1] = kind;
        ref.m_index = (uint32_t)pSprite->m_index;
    } else {
        if (pSprite->m_id) {
            ref = sub_0af54e0(pSprite->m_id, kind);
        } else {
            ref = sub_0af54e0(pSprite->m_fallbackId, kind);
            pSprite->m_id = ref.m_words[0];
        }
        pSprite->m_index = (int32_t)ref.m_index;
    }
    float uv[4] = {pSprite->m_uv[0], pSprite->m_uv[1], pSprite->m_uv[2], pSprite->m_uv[3]};
    if (pSprite->m_flipU) {
        float t = uv[0];
        uv[0] = uv[2];
        uv[2] = t;
    }
    if (pSprite->m_flipV) {
        float t = uv[1];
        uv[1] = uv[3];
        uv[3] = t;
    }
    Unk_Vec4f color;
    color.m[0] = pSprite->m_color[0];
    color.m[1] = pSprite->m_color[1];
    color.m[2] = pSprite->m_color[2];
    color.m[3] = alpha * pSprite->m_alpha;
    Unk_HudVec2 pos;
    pos.x = pOffset->x + pSprite->m_pos.x;
    pos.y = pOffset->y + pSprite->m_pos.y;
    Unk_HudVec2 uv0;
    uv0.x = uv[0];
    uv0.y = uv[1];
    Unk_HudVec2 uv1;
    uv1.x = uv[2];
    uv1.y = uv[3];
    sub_0af6c00(pBatch, ref, &color, pSprite->m_rotate, true, pos, pSprite->m_size, pSprite->m_dir, uv0, uv1);
}

// @func 0x00af6c00
// Sprite with a material reference; 'scaleAlpha' multiplies the alpha by g_1526220.
void sub_0af6c00(void* pBatch, Unk_HudTexRef ref, const Unk_Vec4f* pColor, bool rotate, bool scaleAlpha,
                 Unk_HudVec2 pos, Unk_HudVec2 size, Unk_HudVec2 dir, Unk_HudVec2 uv0, Unk_HudVec2 uv1)
{
    Unk_HudQuadState state;
    NdHud_InitQuadState(&state, pBatch);
    Unk_Vec4f color = *pColor;
    if (scaleAlpha)
        color.m[3] *= g_1526220;
    Unk_HudQuad quad;
    NdHud_BuildSpriteQuad(&quad, &color, rotate, pos, size, dir, uv0, uv1);
    sub_0af9630(&state, ref, &quad);
}

// @func 0x00af6de0
// As sub_0af6c00, but the alpha of *pColor is always scaled by g_1526220 in place, and 'f' is
// stored in the quad's last word.
void sub_0af6de0(void* pBatch, Unk_HudTexRef ref, Unk_Vec4f* pColor, bool rotate, float f, Unk_HudVec2 pos,
                 Unk_HudVec2 size, Unk_HudVec2 dir, Unk_HudVec2 uv0, Unk_HudVec2 uv1)
{
    Unk_HudQuadState state;
    NdHud_InitQuadState(&state, pBatch);
    pColor->m[3] *= g_1526220;
    Unk_HudQuad quad;
    NdHud_BuildSpriteQuad(&quad, pColor, rotate, pos, size, dir, uv0, uv1);
    memcpy(&quad.m_100, &f, sizeof(f));
    sub_0af9630(&state, ref, &quad);
}

// @func 0x00af6fc0
// As sub_0af6de0 with the textures given directly (sub_0af96b0).  No callers.
void sub_0af6fc0(void* pBatch, const Unk_HudTextures* pTextures, Unk_Vec4f* pColor, bool rotate, float f,
                 Unk_HudVec2 pos, Unk_HudVec2 size, Unk_HudVec2 dir, Unk_HudVec2 uv0, Unk_HudVec2 uv1)
{
    Unk_HudQuadState state;
    NdHud_InitQuadState(&state, pBatch);
    pColor->m[3] *= g_1526220;
    Unk_HudQuad quad;
    NdHud_BuildSpriteQuad(&quad, pColor, rotate, pos, size, dir, uv0, uv1);
    memcpy(&quad.m_100, &f, sizeof(f));
    sub_0af96b0(&state, pTextures, &quad);
}

// (render-35) Clamp (x, y) of the 1280x720 virtual screen to the ellipse of half axes w, h around
// the centre: offsets scaled by Newton-refined reciprocals, rescaled by the refined reciprocal
// square root of their squared length when that length exceeds 1 [V 0xaf732a, 0xaf7569].
static inline void NdHud_ClampToEllipse(float* pX, float* pY, float w, float h)
{
    // (x, y, 0) with the unused w lane filled with y, as in UnkR_Load3.
    const __m128 v = _mm_add_ps(_mm_setr_ps(*pX, *pY, 0.0f, *pY), _mm_setr_ps(-640.0f, -360.0f, -0.0f, -360.0f));
    const __m128 vw = _mm_set1_ps(w);
    const __m128 vh = _mm_set1_ps(h);
    __m128 n = _mm_blend_ps(v, _mm_mul_ps(UnkV_Splat0(v), UnkV_RecipNR(vw)), 1);
    n = _mm_blend_ps(n, _mm_mul_ps(UnkV_Splat1(v), UnkV_RecipNR(vh)), 2);
    const __m128 lsq = UnkV_Dot3(n, n);
    const __m128 rs = UnkV_RsqrtNR(lsq);
    const __m128 len = _mm_and_ps(_mm_mul_ps(lsq, rs), _mm_cmple_ps(_mm_set1_ps(1.17549435e-38f), lsq));
    if (_mm_cvtss_f32(len) > 1.0f)
        n = _mm_mul_ps(n, rs);
    *pX = _mm_cvtss_f32(_mm_mul_ps(vw, UnkV_Splat0(n))) + 640.0f;
    *pY = _mm_cvtss_f32(_mm_mul_ps(vh, UnkV_Splat1(n))) + 360.0f;
}

static inline float NdHud_MaxSs(float a, float b) { return a > b ? a : b; }   // vmaxss a, b
static inline float NdHud_MinSs(float a, float b) { return a < b ? a : b; }   // vminss a, b

// @func 0x00af7260
// (render-35) Screen marker for a world point (12 callers in game code): projects pPoint with
// camera sub_0aa82a0(camIndex) to the 1280x720 virtual screen.  Inside the margins it is kept
// (clamped to the inner ellipse when clampToEdge); otherwise the view-space direction of the point
// (camera sub_0aa82e0 m_040) pushes it towards an ellipse of half axes 1500 x 500 around the
// centre, blended by the view depth (z - 0.5) / 1.5 clamped to 0..1, then optionally clamped.
// Also fills the direction from the centre, its angle, the camera distance and a size scale.
void sub_0af7260(Unk_NdHudScreenMarker* pOut, uint32_t camIndex, const Unk_Vec4f* pPoint, bool clampToEdge,
                 float marginX, float marginY)
{
    float x, y;   // UNRESOLVED: read even when sub_0aad820 fails; whether it always writes them is not checked
    const bool projected = sub_0aad820((const Unk_RenderCamera*)sub_0aa82a0(camIndex), &x, &y, pPoint);
    const float halfH = 360.0f - marginY;
    uint32_t offscreen;
    bool inside = false;
    if (projected) {
        const float ty = (y + -360.0f) / halfH;
        if (ty > -1.0f && 1.0f > ty) {
            const float tx = (x + -640.0f) / (640.0f - marginX);
            if (1.0f > tx && tx > -1.0f)
                inside = true;
        }
    }
    if (inside) {
        offscreen = 0;
        if (clampToEdge)
            NdHud_ClampToEllipse(&x, &y, 640.0f - marginX, halfH);
    } else {
        const Unk_RenderCamera* pCam = sub_0aa82e0(camIndex);
        const __m128 p = UnkR_Load(*pPoint);
        offscreen = 1;
        __m128 v = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(p), pCam->m_040.row[0].m),
                              _mm_mul_ps(UnkV_Splat1(p), pCam->m_040.row[1].m));
        v = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), pCam->m_040.row[2].m), v);
        v = _mm_add_ps(v, pCam->m_040.row[3].m);
        const __m128 xy = _mm_blend_ps(v, _mm_setzero_ps(), 4);
        float t = (_mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(v), 1))) + -0.5f) / 1.5f;
        const __m128 n = UnkV_NormalizeOr(xy, UnkV_Dot3(xy, xy), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        const __m128 edge = _mm_sub_ps(_mm_setr_ps(360.0f, 640.0f, 0.0f, 0.0f),
                                       _mm_mul_ps(_mm_permute_ps(n, 0xe1), _mm_setr_ps(500.0f, 1500.0f, 0.0f, 0.0f)));
        t = NdHud_MinSs(NdHud_MaxSs(t, 0.0f), 1.0f);
        const float s = t + (1.0f - t) * 0.0f;   // a lerp towards 1 with factor 0, as compiled
        const float w = 1.0f - s;
        const __m128 r = _mm_add_ps(_mm_mul_ps(_mm_setr_ps(y, x, 0.0f, 0.0f), _mm_set1_ps(s)),
                                    _mm_mul_ps(edge, _mm_set1_ps(w)));
        y = _mm_cvtss_f32(r);
        x = _mm_cvtss_f32(UnkV_Splat1(r));
        if (clampToEdge)
            NdHud_ClampToEllipse(&x, &y, 640.0f - marginX, halfH);
    }

    const float px = x * (float)g_179f820.field_08 / 1280.0f;
    const float py = y * (float)g_179f820.field_0c / 720.0f;
    if (((const uint8_t*)g_1524a70.field_00)[0x2ece])   // INFERRED: mirrored screen option (joypad.cpp reads it as invert-x)
        x = 1280.0f - x;

    const __m128 d = _mm_setr_ps(x + -640.0f, y + -360.0f, 0.0f, y + -360.0f);
    const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    pOut->m_30 = atan2f(0.0f - _mm_cvtss_f32(UnkV_Splat1(dir)), _mm_cvtss_f32(dir));
    UnkR_Store(pOut->m_10, dir);
    UnkR_Store(pOut->m_00, _mm_setr_ps(x, y, 0.0f, y));
    UnkR_Store(pOut->m_20, _mm_setr_ps(px, py, 0.0f, py));
    pOut->m_3c = offscreen;

    const __m128 rel = _mm_sub_ps(UnkR_Load(*pPoint), UnkR_Load(sub_0aa82e0(camIndex)->m_230));
    const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(rel, rel)));
    pOut->m_34 = dist;
    pOut->m_38 = NdHud_MinSs(NdHud_MaxSs(sub_0aa82e0(camIndex)->m_244 * 5.0f / dist, 0.4f), 0.7f);
}

// @func 0x00af78c0
// Unformatted text in a box scaled about the offset (position = offset + scale * box position),
// coloured by 'pTint', drawn through sub_0baeca0.  Nothing for a NULL box.  No callers.
void sub_0af78c0(const Unk_NdHudTextBox* pBox, const Unk_HudVec2* pOffset, const Unk_Vec4f* pTint, const char* text,
                 float scale)
{
    if (!pBox)
        return;
    Unk_HudTextParams params;
    const uint32_t align = pBox->m_align;
    if (align == 2)
        params.m_34 = 2;
    else if (align == 1)
        params.m_34 = 1;
    else
        params.m_34 = 0;
    params.m_94[0] = scale * pBox->m_w;
    params.m_94[1] = 999.0f;
    params.m_30 = 1;
    const float s = scale * pBox->m_scale;
    params.m_20[1] = s;
    params.m_20[0] = s;
    params.m_00[0] = scale * pBox->m_x + pOffset->x;
    params.m_00[1] = scale * pBox->m_y + pOffset->y;
    const float k = 255.0f;
    const Unk_Vec4f tint = *pTint;
    params.m_28 = NdHud_PackColor(tint.m[0] * pBox->m_color[0] * k, tint.m[1] * pBox->m_color[1] * k,
                                  tint.m[2] * pBox->m_color[2] * k,
                                  tint.m[3] * pBox->m_color[3] * k * g_1526220);
    sub_0baeca0(&params, text);
}
