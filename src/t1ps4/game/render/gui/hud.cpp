// hud.cpp
//
// TU 606 (0x60f5e0..0x613390, 90 functions).  Reconstruction by render-50.
// Original path (assert file string, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud.cpp
//
// The game HUD: class Unk_GameHud (unk/render.h render-50 section; vtable vt_14c79c0) derived
// from Unk_NdHud (nd-hud.cpp), two instances in g_15ff120 (one per screen, 0x5f0 bytes each),
// built by the static initialiser sub_0613340 and destroyed by sub_060f5e0 at exit.  Each hud
// points at one HudGameState (0x26d0 bytes, a static array of two inside the constructor) that
// script natives and game code write through the small setters here; most entry points first
// make their hud current (g_15ffd00 and g_1524a70 +0x70, sub_060f610).
//
// Names with image evidence [N]: ReadConfigFile, UpdateGrenadeIndicator, FreeGrenadeIndicator,
// UnlockTutorialMessage, ShowTutorialMessage, AddListenModeAlly, SetHudButtonWorldSpace (symbols
// / assert function strings); HudGameState, m_gameState, m_numListenModeAllies, kMaxListenModeAllies,
// kMaxGrenadeIndicators, kMaxHudButtons, m_numButtons, kMaxPermanentIcons (assert text).  All other
// names are placeholders; field roles are INFERRED unless marked [V].
//
// Reconstructed here: all 90 (0x611be0 added by render-50 in a later pass; 0x611f10 ReadConfigFile by
// render-44 after the hud-misc.cpp element classes moved to unk/game-hud.h; 0x60fd30, the per-frame
// visibility mask of slot +0x58, by render-74: it treats the managed elements as DC elements with a
// script pointer at +0x48 (Unk_Hud14c7ac8 view) and tail-calls sub_0646930 with m_580 in rdi, which
// the callee does not read).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"     // RECON_ASSERT
#include "unk/gamelib-tasks.h"  // g_164a780_obj, sub_0835010, sub_0837ad0
#include "unk/joint-modifiers.h"   // Clock* sub_0a74fc0()
#include "unk/msg.h"            // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/game-hud.h"       // HudGameState
#include "unk/game-net.h"   // g_15ff120, Unk_HudInteractRecord, sub_0610870 / sub_0610e80 / ...
#include "unk/ndlib-util.h"     // sub_0be8750
#include "unk/ndlib-gui.h"  // sub_0bac140
#include "unk/ndlib-io.h"   // g_179f820 (display size)
#include "unk/process.h"    // g_1520448 (__dso_handle), __cxa_atexit
#include "unk/script.h"     // LookupPointer
#include "unk/state-script.h"  // g_1642b90, sub_0776d40
#include "unk/render.h"     // Unk_GameHud, Unk_NdHud, element views, g_15ffd00
#include "unk/startup.h"    // g_1524a70
#include "unk/nd-message-manager.h"   // sub_0844610, g_1512d60 (render-74)
#include "unk/game-ai.h"    // g_15dee08, g_15d5d40
#include "unk/game-player.h"   // g_15f5110
#include "unk/ndlib-io.h"   // g_1520720, sub_00fad40

#define HUD_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/render/gui/hud.cpp"

inline void* operator new(size_t, void* p) noexcept { return p; }

// Byte +0x70 of g_1524a70 holds the current hud too (pad_58 of Unk_1524a70) [V 0x60f61b].
static inline void Hud_SetCurrent(Unk_GameHud* pHud)
{
    g_15ffd00 = pHud;
    *(Unk_GameHud**)((uint8_t*)&g_1524a70 + 0x70) = pHud;
}

static inline Unk_GameHud* Hud_Get(void* pHud) { return (Unk_GameHud*)pHud; }

// @func 0x0060f5e0
// Registered with __cxa_atexit by sub_0613340: destroys the two huds in reverse order.  The
// derived destructor is empty, so both calls go straight to Unk_NdHud's D2 [V].
void sub_060f5e0(void*)
{
    Unk_GameHud* pHuds = (Unk_GameHud*)g_15ff120;
    pHuds[1].Unk_NdHud::~Unk_NdHud();
    pHuds[0].Unk_NdHud::~Unk_NdHud();
}

// @func 0x0060f610
// Makes the hud current (out-of-line copy of the idiom inlined almost everywhere).  [V]
void sub_060f610(Unk_GameHud* pHud)
{
    Hud_SetCurrent(pHud);
}

// @func 0x0060f630
// Constructor.  The two HudGameState objects are a guarded static local array (0x15fa370, guard
// 0x15ff110); each hud takes the one of its screen and resets part of it (the record resets are
// interleaved by the scheduler in the image; grouped here by record).  The element pointers are
// set later by ReadConfigFile.  [V]
Unk_GameHud::Unk_GameHud(uint32_t screen)
    : Unk_NdHud(screen)
{
    static HudGameState s_gameStates[2];
    m_gameState = &s_gameStates[screen];
    HudGameState* gs = m_gameState;
    gs->m_00 = 0.0f;
    gs->m_04 = 0;
    gs->m_08 = 1.0f;
    gs->m_0c = 0.0f;
    gs->m_14 = 960.0f;
    gs->m_18 = 540.0f;
    gs->m_1c = 0;
    gs->m_117c = 0;
    gs->m_5c1 = 0;
    gs->m_117d = 0;
    gs->m_1194 = 100;
    gs->m_118c = 0;
    gs->m_1190 = 0;

    gs = m_gameState;
    for (int i = 0; i < 3; ++i)            // records 0..2
    {
        Unk_HudInteractRecord& r = gs->m_records[i];
        r.m_icon = 0;
        r.field_b0 = 0;
        r.field_b4 = 0;
        r.field_b8 = 1.0f;
    }
    for (int i = 3; i < 6; ++i)            // records 3..5
    {
        Unk_HudInteractRecord& r = gs->m_records[i];
        r.m_icon = 0;
        r.field_2d = 0;
        __builtin_memset(&r.field_90, 0, 0x20);   // field_90, field_a0
        r.field_b0 = 0;
        r.field_b4 = 0;
        r.field_b8 = 1.0f;
    }
    gs->m_1070 = 0;

    gs = m_gameState;
    for (int i = 6; i < 14; ++i)           // records 6..13
    {
        Unk_HudInteractRecord& r = gs->m_records[i];
        r.m_icon = 0;
        r.field_2d = 0;
        r.field_b0 = 0;
        r.field_b4 = 0;
        r.field_b8 = 1.0f;
    }
    __builtin_memset(gs->m_25b4, 0, sizeof(gs->m_25b4));
    __builtin_memset(&m_gameState->m_25f4, 0, 0x2628 - 0x25f4);   // m_25f4..m_2624
    gs = m_gameState;
    gs->m_26c0 = 0;
    gs->m_11d8 = 0;
    gs->m_numListenModeAllies = 0;
    for (int i = 0; i < 10; ++i)
        m_gameState->m_buttonIds[i] = 0;
    m_gameState->m_tutorial = -1;
    m_5c0 = 0;
    m_514 = 0;
    m_50c = 0;
    m_510 = 0;
    m_100 = 0x200;
}

// @func 0x0060fa50 sym=_ZN11Unk_GameHudD0Ev
// @func 0x0060fa40 sym=_ZN11Unk_GameHudD2Ev
// Empty; the D2 jumps to Unk_NdHud's D2, the D0 then frees the object.  [V]
Unk_GameHud::~Unk_GameHud()
{
}

// @func 0x0060fa70
// Slot +0x10 (init): the base init, then once only the fullscreen-effects lists for this screen,
// the config file and two layout values (20 below 720 display lines [V 0x60fac5]).
void Unk_GameHud::sub_0af3c80(Unk_MaterialTable* pTable)
{
    Hud_SetCurrent(this);
    Unk_NdHud::sub_0af3c80(pTable);
    if (!m_5d0)
    {
        sub_061cda0()->vf_08(m_508);
        ReadConfigFile();
        m_5c8 = g_179f820.field_0c < 720 ? 20.0f : 0.0f;
        m_5cc = 0.0f;
        m_5d0 = true;
    }
}

// Photo mode active (photo-mode manager test and its byte +0xd8) [V 0x60fbb5..0x60fbc7].
static inline bool Hud_PhotoMode()
{
    return sub_02f0ba0(g_158bf10) && g_158bf10[0xd8] != 0;
}

// @func 0x0060faf0
// Slot +0x20 (update): rebuilds the element mask m_1c from two game-interface words
// (g_156a488 +0x350c / +0x3510, roles UNRESOLVED), photo mode and the network flag, then updates.
void Unk_GameHud::sub_0af3d10()
{
    const uint8_t* pGame = (const uint8_t*)g_156a488;
    m_1c = 0xffffffff;
    bool a = *(const int32_t*)(pGame + 0x350c) == 0 || Hud_PhotoMode();
    if (a && !Unk_NetIsNetGame())
        m_1c &= 0xffffffe7;
    bool b = *(const int32_t*)(pGame + 0x3510) == 0 || Hud_PhotoMode();
    if (b && !Unk_NetIsNetGame())
        m_1c &= 0x7ffff47b;
    if (Hud_PhotoMode())
        m_1c &= ~sub_02f4070(g_158bf10);
    Hud_SetCurrent(this);
    if (m_5d0)
        m_560->vf_10();
    Unk_NdHud::sub_0af3d10();
    const Unk_HudPrioRec* p = m_588->m_queue[0];
    if (p != NULL && p->m_key != 0)
        m_08 |= 0x100000;
}

// @func 0x0060fc40
// Slot +0x30 (reset): resets the events, the four +0x25b4 records, the two messages and the
// +0x5d4 / +0x5e4 values.  Only two of the three m_5e4 values are cleared [V 0x60fd03].
void Unk_GameHud::sub_0af3e20()
{
    m_558->vf_38();
    Hud_SetCurrent(this);
    Unk_NdHud::sub_0af3e20();
    HudGameState* gs = m_gameState;
    gs->m_117c = 0;
    gs->m_117d = 0;
    gs->m_numEvents = 0;
    gs->m_11bc = 0;
    gs->m_11c0 = 0;
    gs->m_1180 = 0.0f;
    gs->m_11a0 = 0;
    gs->m_11a4 = 0;
    __builtin_memset(gs->m_25b4, 0, sizeof(gs->m_25b4));
    __builtin_memset(&m_gameState->m_25f4, 0, 0x2628 - 0x25f4);   // m_25f4..m_2624
    m_gameState->m_26c0 = 0;
    for (int i = 0; i < 4; ++i)
        m_5d4[i] = 0;
    m_5e4[0] = 0;
    m_5e4[1] = 0;
}

// @func 0x0060fd20
// Slot +0x28: only forwards to the base.  [V]
void Unk_GameHud::sub_0af3f90(void* p)
{
    Unk_NdHud::sub_0af3f90(p);
}

// Bytes +0x17, +0x1a and +0x14 of g_1524a70.field_20 (+0x17 stops the clocks, unk/process.h;
// the other two UNRESOLVED) [V 0x61031f].
static inline bool Hud_Halted()
{
    const uint8_t* p = (const uint8_t*)g_1524a70.field_20;
    return p[0x17] != 0 || p[0x1a] != 0 || p[0x14] != 0;
}

// DC record of a managed element (the script pointer at element +0x48, as Unk_Hud14c7ac8 holds it):
// +0x10 priority, +0x118 byte [V 0x6101e6, 0x61025c].  INFERRED file-local view.
struct Hud_ElemDef
{
    uint8_t pad_00[0x10];
    int32_t m_priority;   // +0x10
    uint8_t pad_14[0x118 - 0x14];
    uint8_t m_118;        // +0x118
};
static inline Unk_Hud14c7ac8* Hud_DcElem(Unk_NdHudManagedElement* p) { return (Unk_Hud14c7ac8*)(void*)p; }

// @func 0x0060fd30
// Slot +0x58: the visible mask m_08 of this frame (makes the hud current first).  Halted: the mask
// of the previous frame.  While the menu host is up (sub_03145e0): nothing visible (and in a network
// game sub_0646930, called with m_580 in rdi, which it does not read).  Otherwise bit 0 is added
// and m_18 / m_1c applied; bits 0x4000000 / 0x20000000 / 0x2000000 come from the elements m_5a8 /
// m_558 / m_5b0 / m_570; network modes (g_15d5d40 +0x57a8), the hud bytes m_10..m_13, the
// letterbox, cut-scene flags (g_156a480 +0x1150, +0xa8) and g_1520720 slot +0x38 mask it down.
// HudGameState +0x117e = bit 0x200 and records[3] icon != 0x9bdcabe0; m_22 = bit 0x200 when m_5d0
// and m_14; bit 0x200000 always, bit 0x200 only with g_15f5110 +0xba.  With m_21, m_5d0 and m_14:
// overlapping active DC elements (sub_0af3ea0 of their records) hide the one of lower priority
// (m_0c = 0, +0x88 = 0); when an active one has record +0x118 set, every element with id 0x200
// gets m_14 = 1.  Finally a set bit 0x400000 with HudGameState +0x11d4 > 0 leaves only that bit.
// Roles INFERRED.  [V]
void Unk_GameHud::sub_0af3ef0()
{
    Hud_SetCurrent(this);
    if (Hud_Halted())
    {
        m_08 = m_0c;
        return;
    }
    if (sub_03145e0(g_158d680))
    {
        m_08 = 0;
        if (g_15dee08[0x32] != 0)
            sub_0646930();   // UNRESOLVED: rdi = m_580 at the tail call; the callee takes nothing
        return;
    }
    m_22 = 0;
    m_08 = (m_08 | 1) & m_18 & m_1c;
    if (((Unk_NdHudElement*)m_5a8)->vf_40() && !((Unk_NdHudElement*)m_558)->vf_40() &&
        m_gameState->m_1180 == 0.0f &&
        sub_0844610((const Unk_NdMessageManager*)(g_1512d60 + (uint64_t)m_508 * 0x1d0)) == 0)
        m_08 |= 0x4000000;
    if (((Unk_NdHudElement*)m_5b0)->vf_40())
        m_08 |= 0x20000000;
    if (((Unk_NdHudElement*)m_570)->vf_40())
        m_08 |= 0x2000000;
    if (sub_04acea0(m_508))
        m_08 &= 0x1e8340;
    if (g_15dee08[0x32] != 0)
    {
        const int32_t mode = *(const int32_t*)(g_15d5d40 + 0x57a8);
        if (mode != 3)
        {
            if ((mode | 1) == 5)
                m_08 &= 0x108000;
            else if (mode == 6)
                m_08 &= 0x8000;
            else
                m_08 = 0;
        }
    }
    HudGameState* gs = m_gameState;
    uint32_t mask = m_08;
    if (gs->m_1180 > 0.0f)
    {
        mask &= ~4u;
        m_08 = mask;
    }
    const uint32_t bytes = *(const uint32_t*)&m_10;   // m_10..m_13 read as one word [V 0x60ff0f]
    const uint8_t b10 = (uint8_t)bytes;
    const uint8_t b11 = (uint8_t)(bytes >> 8);
    const uint8_t b12 = (uint8_t)(bytes >> 16);
    bool keepOnly = false;
    if (b10 != 0)
    {
        if (b12 != 0)
            keepOnly = true;
        else
        {
            mask &= bytes < 0x1000000 ? 0x30800669u : 0x30800269u;
            m_08 = mask;
            gs->m_11a8 = 0.0f;
        }
    }
    else if (g_1a7b940.m_amount > 0.0f)
        keepOnly = true;
    else if (*(const uint8_t*)((const uint8_t*)g_156a480 + 0x1150) != 0 && g_15dee08[0x32] == 0)
        keepOnly = true;
    if (keepOnly)
    {
        mask &= 0x400000;
        m_08 = mask;
    }
    if (b11 != 0)
    {
        mask &= b12 != 0 ? 0x80400000u : 0x80400201u;
        m_08 = mask;
    }
    if (b10 != 0 && b12 != 0)
        sub_031bfc0(g_158d680 + 0x10);
    if (g_15ffd00->m_15 == 0 && *(const float*)((const uint8_t*)g_156a480 + 0xa8) == 0.0f &&
        *(const float*)((const uint8_t*)g_1524a70.field_18 + 0x60) != 0.0f)
        m_08 &= 0x8000;
    if (g_1520720->vtbl->slot_38(g_1520720))
        m_08 &= 0x100000;
    uint32_t cur = m_08;
    *((uint8_t*)m_gameState + 0x117e) =
        (cur & 0x200) != 0 ? m_gameState->m_records[3].m_icon != 0x9bdcabe0 : 0;
    m_22 = 0;
    const bool b5d0 = m_5d0;
    if (b5d0 && m_14 != 0)
        m_22 = (cur >> 9) & 1;
    cur |= 0x200000;
    m_08 = cur;
    if (g_15f5110[0xba] == 0)
    {
        cur &= ~0x200u;
        m_08 = cur;
    }
    if (m_21 != 0 && b5d0 && m_14 != 0)
    {
        bool anyFlag = false;
        for (uint32_t i = 0; i < m_104; ++i)
        {
            Unk_NdHudManagedElement* pElem = m_108[i];
            if (pElem == NULL || !pElem->sub_0af46e0())
                continue;
            Unk_Hud14c7ac8* pA = Hud_DcElem(m_108[i]);
            for (uint32_t j = 0; j < m_104; ++j)
            {
                if (i == j)
                    continue;
                Unk_NdHudManagedElement* pOther = m_108[j];
                if (!pOther->sub_0af46e0())
                    continue;
                Unk_Hud14c7ac8* pB = Hud_DcElem(pOther);
                const Unk_NdHudRect4* pRa = (const Unk_NdHudRect4*)Unk_ScriptPointerGet(&pA->m_48);
                const Unk_NdHudRect4* pRb = (const Unk_NdHudRect4*)Unk_ScriptPointerGet(&pB->m_48);
                if (!sub_0af3ea0(pRa, pRb))
                    continue;
                const int32_t prio = ((const Hud_ElemDef*)sub_00fad40(&pA->m_48))->m_priority;
                if (prio < ((const Hud_ElemDef*)sub_00fad40(&pB->m_48))->m_priority)
                {
                    pA->m_0c = 0;
                    pA->m_88 = 0.0f;
                    break;
                }
            }
            if (pElem->sub_0af46e0())
                anyFlag = anyFlag || ((const Hud_ElemDef*)Unk_ScriptPointerGet(&pA->m_48))->m_118 != 0;
        }
        if (m_40 != 0 && anyFlag)
        {
            for (uint64_t k = 0; k < m_40; ++k)
            {
                if (m_48[k]->m_08 == 0x200)
                    m_48[k]->m_14 = 1;
            }
        }
    }
    if ((m_08 & 0x400000) != 0 && m_gameState->m_11d4 > 0.0f)
        m_08 = 0x400000;
}

// @func 0x006102f0
// Slot +0x68 (draw [I]).  While not halted, the three elements with ids 0x9f92a95e, 0xd38744bd and
// 0xb2994803 are switched off before the base draw and every other element after it.  [V]
void Unk_GameHud::sub_0af4250(void* p, uint32_t b)
{
    *(Unk_GameHud**)((uint8_t*)&g_1524a70 + 0x70) = this;
    g_15ffd00 = this;
    if (!Hud_Halted())
    {
        for (uint32_t i = 0; i < m_104; ++i)
        {
            Unk_HudIdElement* e = (Unk_HudIdElement*)m_108[i];
            if (e != NULL && (e->m_40 == 0x9f92a95e || e->m_40 == 0xd38744bd || e->m_40 == 0xb2994803))
            {
                e->m_0c = 0;
                e->m_14 = 0;
            }
        }
    }
    if (m_5d0 && (m_08 & 0x800))
    {
        for (int i = 0; i < 8; ++i)
        {
            Unk_HudGrenadeIndicator* g = m_518[i];
            if (g != NULL && g->m_55)
                g->Draw(p);
        }
    }
    Unk_NdHud::sub_0af4250(p, b);
    if (m_5d0)
    {
        if (m_558->vf_40())
            m_558->Draw(p);
        if (m_5d0 && m_560->vf_40())
            m_560->Draw(p);
    }
    sub_007cad0();
    HudGameState* gs = m_gameState;
    gs->m_1c = 0;
    gs->m_117c = 0;
    gs->m_11d8 = 0;
    for (int i = 0; i < 10; ++i)
        m_gameState->m_buttonIds[i] = 0;
    m_gameState->m_numListenModeAllies = 0;
    if (!Hud_Halted())
    {
        for (uint32_t i = 0; i < m_104; ++i)
        {
            Unk_HudIdElement* e = (Unk_HudIdElement*)m_108[i];
            if (e != NULL && e->m_40 != 0x9f92a95e && e->m_40 != 0xb2994803 && e->m_40 != 0xd38744bd)
            {
                e->m_0c = 0;
                e->m_14 = 0;
            }
        }
    }
    sub_063d620(m_580);
}

// @func 0x006105b0
// Clears the ten button ids (one 32-byte and one 8-byte store) [V].  0x6105e0 (slot +0x80) is a
// byte-identical copy.
void sub_06105b0(Unk_GameHud* pHud)
{
    HudGameState* gs = pHud->m_gameState;
    for (int i = 0; i < 10; ++i)
        gs->m_buttonIds[i] = 0;
}

// @func 0x006105d0
void sub_06105d0(Unk_GameHud* pHud)
{
    sub_063d620(pHud->m_580);
}

// @func 0x006105e0
// Slot +0x80: the same body as sub_06105b0 [V].
void Unk_GameHud::sub_0af4350()
{
    HudGameState* gs = m_gameState;
    for (int i = 0; i < 10; ++i)
        gs->m_buttonIds[i] = 0;
}

// @func 0x00610600
// Slot +0x78.  UNRESOLVED: the third register (rdx) is passed on unchanged to the base's
// sub_0af4360, which is declared with one parameter (its abi reads rdi and rsi only).
void Unk_GameHud::sub_0af4360(void* p)
{
    Hud_SetCurrent(this);
    sub_0bac140((Unk_WindowContext*)p);
    Unk_NdHud::sub_0af4360(p);
}

// @func 0x00610650
float sub_0610650(Unk_GameHud* pHud)
{
    return pHud->m_gameState->m_14;
}

// @func 0x00610660
float sub_0610660(Unk_GameHud* pHud)
{
    return pHud->m_gameState->m_18;
}

// @func 0x00610670
// Arguments 2 and 3 are not read [V].
void sub_0610670(Unk_GameHud* pHud, void* a, void* b, int32_t i)
{
    (void)pHud; (void)a; (void)b;
    sub_061cda0()->vf_18(i);
}

// @func 0x006106a0
void sub_06106a0(Unk_GameHud* pHud, const Unk_HudPrioRec* pRec)
{
    Hud_SetCurrent(pHud);
    sub_061d130(pHud->m_588, pRec);
}

// @func 0x006106d0
void sub_06106d0(Unk_GameHud* pHud, float f)
{
    pHud->m_gameState->m_00 = f;
}

// @func 0x006106e0
void UpdateGrenadeIndicator(Unk_GameHud* pHud, uint32_t hGrenadeIndicator, uint32_t a, void* b, bool c,
                            bool d, float f, void* e, bool g)
{
    Hud_SetCurrent(pHud);
    RECON_ASSERT(hGrenadeIndicator < 8, "hGrenadeIndicator < kMaxGrenadeIndicators", HUD_FILE,
                 "UpdateGrenadeIndicator", 0x258);
    pHud->m_08 |= 0x800;
    sub_0621ca0(pHud->m_518[(uint8_t)hGrenadeIndicator], a, b, c, d, e, f, g);
}

// @func 0x006107b0
void sub_06107b0(Unk_GameHud* pHud)
{
    pHud->m_gameState->m_5c1 = 1;
}

// @func 0x006107c0
void sub_06107c0(Unk_GameHud* pHud, int32_t a, int32_t b, float f, float g)
{
    HudGameState* gs = pHud->m_gameState;
    gs->m_5c8 = a;
    gs->m_5c4 = b;
    gs->m_5cc = f;
    gs->m_5d0 = g;
}

// @func 0x006107f0
void sub_06107f0(Unk_GameHud* pHud, int32_t a, int32_t b, int32_t c, int32_t d, float f)
{
    HudGameState* gs = pHud->m_gameState;
    gs->m_118c = a;
    gs->m_1190 = b;
    gs->m_1194 = c;
    gs->m_119c = f;
    gs->m_1198 = d;
}

// @func 0x00610820
void sub_0610820(Unk_GameHud* pHud, float f, float g)
{
    HudGameState* gs = pHud->m_gameState;
    gs->m_11ac = f;
    gs->m_11b0 = g;
}

// @func 0x00610840
void sub_0610840(Unk_GameHud* pHud, float f)
{
    pHud->m_gameState->m_11a8 = f;
}

// @func 0x00610850
void sub_0610850(Unk_GameHud* pHud, int32_t a, int32_t b)
{
    HudGameState* gs = pHud->m_gameState;
    gs->m_11b4 = a;
    gs->m_11b8 = b;
}

// @func 0x00610870
// Declared in unk/game-net.h (net-buff-manager.cpp passes g_15ff120).
void sub_0610870(void* pHud, bool value)
{
    Hud_Get(pHud)->m_gameState->m_11c4 = value;
}

// @func 0x00610880
// Finds the first grenade indicator that exists and is not in use, calls its slot +0x48 and
// returns its index (the loop is unrolled in the image).  [V]
bool sub_0610880(Unk_GameHud* pHud, uint8_t* pOut)
{
    for (uint8_t i = 0; i < 8; ++i)
    {
        Unk_HudGrenadeIndicator* p = pHud->m_518[i];
        if (p != NULL && !p->m_55)
        {
            p->vf_48();
            *pOut = i;
            return true;
        }
    }
    return false;
}

// @func 0x00610950
void FreeGrenadeIndicator(Unk_GameHud* pHud, uint32_t hGrenadeIndicator)
{
    RECON_ASSERT(hGrenadeIndicator < 8, "hGrenadeIndicator < kMaxGrenadeIndicators", HUD_FILE,
                 "FreeGrenadeIndicator", 0x2be);
    pHud->m_518[(uint8_t)hGrenadeIndicator]->m_55 = false;
}

// @func 0x006109b0
void sub_06109b0(Unk_GameHud* pHud, uint32_t i, uint8_t value)
{
    Hud_SetCurrent(pHud);
    if (i <= 7)
    {
        Unk_HudGrenadeIndicator* g = pHud->m_518[(uint8_t)i];   // Q14: the indicator is loaded before the value
        g->m_0c = value;
    }
}

// Slot +0x50 of the game interface object at g_156a488 (no arguments, returns bool; role
// UNRESOLVED: tutorial messages are not shown while it is true unless forced) [V 0x610b58].
static inline bool Hud_GameVf50()
{
    typedef bool (*Fn)(void*);
    void* pGame = g_156a488;
    return (*(Fn**)pGame)[0x50 / 8](pGame);
}

// @func 0x006109e0
// Marks tutorial message `id` of the HUD layout as unlocked (one stat bit per message, 32 per
// stat word) unless its task is not reached yet or it was already unlocked.  [V]
bool UnlockTutorialMessage(Unk_GameHud* pHud, uint32_t id)
{
    if (Unk_NetIsNetGame())
        return false;
    const Unk_HudLayout* pLayout = (const Unk_HudLayout*)LookupPointer(0x9353ed16);
    RECON_ASSERT(pLayout->m_numMessages < 128, "messageArray.m_count < 128", HUD_FILE,
                 "UnlockTutorialMessage", 0x2d9);
    for (uint32_t i = 0; i < (uint32_t)pLayout->m_numMessages; ++i)
    {
        if (pLayout->m_messages[i].m_id != id)
            continue;
        uint32_t task = pLayout->m_messages[i].m_task;
        if (task != 0)
        {
            Unk_TaskNode* pNode = sub_0835010(&g_164a780_obj, task);
            if (pNode != NULL && !sub_0837ad0(pNode))
                return false;
        }
        uint32_t statId = sub_0be8750(0x26217cc3, i >> 5, true);
        if (GetStatBit(g_15eed78, i & 0x1f, statId))
            return false;
        pHud->m_gameState->m_tutorial = i;
        SetStatBit(g_15eed78, i & 0x1f, statId);
        return true;
    }
    return false;
}

// @func 0x00610b20
// Shows tutorial message `id` through element +0x558; `force` skips the three checks.  Sets the
// message's bit in both stat words 0x26217cc3 and 0xf14ce6d1.  [V]
bool ShowTutorialMessage(Unk_GameHud* pHud, uint32_t id, bool force, uint8_t b)
{
    if (Unk_NetIsNetGame())
        return false;
    bool off = Hud_GameVf50();
    if (!force && off)
        return false;
    const Unk_HudLayout* pLayout = (const Unk_HudLayout*)LookupPointer(0x9353ed16);
    RECON_ASSERT(pLayout->m_numMessages < 128, "messageArray.m_count < 128", HUD_FILE,
                 "ShowTutorialMessage", 0x2fb);
    for (uint32_t i = 0; i < (uint32_t)pLayout->m_numMessages; ++i)
    {
        if (pLayout->m_messages[i].m_id != id)
            continue;
        uint32_t task = pLayout->m_messages[i].m_task;
        if (task != 0)
        {
            Unk_TaskNode* pNode = sub_0835010(&g_164a780_obj, task);
            if (pNode != NULL && !sub_0837ad0(pNode) && !force)
                return false;
        }
        uint32_t statId = sub_0be8750(0x26217cc3, i >> 5, true);
        bool seen = GetStatBit(g_15eed78, i & 0x1f, statId);
        if (!force && seen)
            return false;
        SetStatBit(g_15eed78, i & 0x1f, statId);
        SetStatBit(g_15eed78, i & 0x1f, sub_0be8750(0xf14ce6d1, i >> 5, true));
        Hud_SetCurrent(pHud);
        Unk_HudElem558* e = pHud->m_558;
        e->m_45 = b;
        e->m_0c = 1;
        e->vf_48(id);
        return true;
    }
    return false;
}

// @func 0x00610cd0
void sub_0610cd0(Unk_GameHud* pHud)
{
    pHud->m_558->vf_38();
}

// @func 0x00610ce0
void sub_0610ce0(Unk_GameHud* pHud)
{
    if (pHud->m_560->vf_40())
        sub_063bfd0(pHud->m_560);
}

// @func 0x00610d20
void sub_0610d20(Unk_GameHud* pHud)
{
    pHud->m_560->vf_38();
}

// @func 0x00610d30
bool sub_0610d30(Unk_GameHud* pHud)
{
    if (pHud->m_560 != NULL && pHud->m_560->vf_40())
        return true;
    if (pHud->m_558 != NULL)
        return pHud->m_558->vf_40();
    return false;
}

// @func 0x00610d70
bool sub_0610d70(Unk_GameHud* pHud)
{
    if (pHud->m_560 != NULL)
        return pHud->m_560->vf_40();
    return false;
}

// @func 0x00610d90
void sub_0610d90(Unk_GameHud* pHud, void* a, void* b, bool c)
{
    Hud_SetCurrent(pHud);
    Unk_HudElem560* p = pHud->m_560;
    p->m_0c = 1;
    p->vf_48(a, b, c);
}

// @func 0x00610dc0
void sub_0610dc0(Unk_GameHud* pHud, bool b)
{
    Hud_SetCurrent(pHud);
    Unk_HudElem5a8* p = pHud->m_5a8;
    p->m_0c = 1;
    p->vf_48(b);
}

// @func 0x00610df0
void sub_0610df0(Unk_GameHud* pHud)
{
    pHud->m_5a8->m_0c = 0;
}

// @func 0x00610e00
bool sub_0610e00(Unk_GameHud* pHud, uint32_t i)
{
    if (i <= 7)
        return sub_0621d70(pHud->m_518[(uint8_t)i]);
    return false;
}

// @func 0x00610e20
void sub_0610e20(Unk_GameHud* pHud, int32_t a, float f, float g, float h)
{
    HudGameState* gs = pHud->m_gameState;
    gs->m_04 = a;
    gs->m_08 = f;
    gs->m_0c = g;
    gs->m_10 = h;
}

// @func 0x00610e40
void sub_0610e40(Unk_GameHud* pHud, float f, float g)
{
    HudGameState* gs = pHud->m_gameState;
    gs->m_14 = f;
    gs->m_18 = g;
}

// @func 0x00610e60
// Clamped to 0..1 (vmaxss then vminss with 1.0 at 0x10fbd5c) [V].
void sub_0610e60(Unk_GameHud* pHud, float f)
{
    float v = f > 0.0f ? f : 0.0f;
    pHud->m_gameState->m_5d0 = v < 1.0f ? v : 1.0f;
}

// The process of a record's handle: the id is read only once the record is known to be non-NULL
// [V 0x610ebc, 0x611a67].  Q14: the record test is repeated by the helper; the compiler folds it.
static inline Process* Hud_RecordProcess(const Unk_HudInteractRecord& r)
{
    return r.m_pRec != NULL ? Unk_ProcessFromHandle(r.m_pRec, r.m_id) : NULL;
}

// The two process handles resolve to the same process (NULL == NULL counts) [V 0x610e9b..0x610fa4].
static inline bool Hud_SameTarget(const Unk_HudInteractRecord& a, const Unk_HudInteractRecord& b)
{
    Process* pA = Hud_RecordProcess(a);
    return pA == Hud_RecordProcess(b);
}

// The record assignment skips alignment gaps around the handle,
// frame and tail. The 18-byte block starting at m_avail is copied intact.
static inline void Hud_CopyRecord(Unk_HudInteractRecord& dst, const Unk_HudInteractRecord& src)
{
    dst.m_icon = src.m_icon;
    dst.m_id = src.m_id;
    dst.m_pRec = src.m_pRec;
    dst.field_18 = src.field_18;
    __builtin_memmove(&dst.m_avail, &src.m_avail, 0x12);
    dst.m_frame = src.m_frame;
    dst.field_90 = src.field_90;
    dst.field_a0 = src.field_a0;
    dst.field_b8 = src.field_b8;
    dst.field_b0 = src.field_b0;
    dst.field_b4 = src.field_b4;
}

// @func 0x00610e80
// Declared in unk/game-net.h.  Records 0..2 are a history: a new icon for another target pushes
// the older two down and starts with field_b0 / field_b4 at 0; the same icon and target keeps
// them.  Copies are the record's implicit assignment (BoundFrame::operator= for m_frame).  [V]
void sub_0610e80(void* pHud, const Unk_HudInteractRecord* pRec)
{
    Unk_GameHud* hud = Hud_Get(pHud);
    HudGameState* gs = hud->m_gameState;
    float b0, b4;
    if (pRec->m_icon == gs->m_records[0].m_icon && Hud_SameTarget(*pRec, gs->m_records[0]))
    {
        b0 = gs->m_records[0].field_b0;
        b4 = gs->m_records[0].field_b4;
    }
    else
    {
        HudGameState* s = hud->m_gameState;
        Hud_CopyRecord(s->m_records[2], s->m_records[1]);
        s = hud->m_gameState;
        Hud_CopyRecord(s->m_records[1], s->m_records[0]);
        b0 = 0.0f;
        b4 = 0.0f;
    }
    Hud_CopyRecord(gs->m_records[0], *pRec);
    gs->m_records[0].field_b0 = b0;
    gs->m_records[0].field_b4 = b4;
    gs->m_records[0].field_b8 = 1.0f;
}

// @func 0x00611210
// Declared in unk/game-net.h.  The same for records 3..5, except that field_b8 is kept on a
// match, kept with field_b0 / field_b4 cleared when the history was not empty (old record 5 or 4
// had an icon), and set to 2.0 (0x10fbd60) otherwise.  [V]
void sub_0611210(void* pHud, const Unk_HudInteractRecord* pRec)
{
    Unk_GameHud* hud = Hud_Get(pHud);
    HudGameState* gs = hud->m_gameState;
    float b0, b4, b8;
    if (pRec->m_icon == gs->m_records[3].m_icon && Hud_SameTarget(*pRec, gs->m_records[3]))
    {
        b0 = gs->m_records[3].field_b0;
        b4 = gs->m_records[3].field_b4;
        b8 = gs->m_records[3].field_b8;
    }
    else
    {
        HudGameState* s = hud->m_gameState;
        uint32_t oldIcon5 = s->m_records[5].m_icon;
        Hud_CopyRecord(s->m_records[5], s->m_records[4]);
        s = hud->m_gameState;
        bool wasShown = oldIcon5 != 0 || s->m_records[4].m_icon != 0;
        Hud_CopyRecord(s->m_records[4], s->m_records[3]);
        if (wasShown)
        {
            b0 = 0.0f;
            b4 = 0.0f;
            b8 = gs->m_records[3].field_b8;
        }
        else
        {
            b8 = 2.0f;
            b0 = 0.0f;
            b4 = 0.0f;
        }
    }
    Hud_CopyRecord(gs->m_records[3], *pRec);
    gs->m_records[3].field_b0 = b0;
    gs->m_records[3].field_b4 = b4;
    gs->m_records[3].field_b8 = b8;
}

// @func 0x006115d0
// Declared in unk/game-net.h.  Permanent icons: records 6..13, m_1070 in use.  A record for a
// target already listed replaces it in place (keeping field_b4); one listed past the count is
// cleared and the new record is appended keeping that field_b4; a new target is appended with
// field_b8 = 1.0, or reported through the state-script manager when all eight are used.  [V]
void sub_06115d0(void* pHud, const Unk_HudInteractRecord* pRec)
{
    Unk_GameHud* hud = Hud_Get(pHud);
    HudGameState* gs = hud->m_gameState;
    Unk_HudInteractRecord* pSlot = &gs->m_records[6 + gs->m_1070];
    Process* pTarget = Hud_RecordProcess(*pRec);
    for (uint32_t i = 0; i < 8; ++i)
    {
        Unk_HudInteractRecord& rec = hud->m_gameState->m_records[6 + i];
        if (Hud_RecordProcess(rec) != pTarget)
            continue;
        HudGameState* s = hud->m_gameState;
        float b4 = s->m_records[6 + i].field_b4;
        if (i < (uint32_t)s->m_1070)
        {
            Hud_CopyRecord(s->m_records[6 + i], *pRec);
            hud->m_gameState->m_records[6 + i].field_b4 = b4;
            return;
        }
        s->m_records[6 + i].m_pRec = NULL;
        s->m_records[6 + i].m_id = 0;
        Hud_CopyRecord(*pSlot, *pRec);
        pSlot->field_b4 = b4;
        hud->m_gameState->m_1070++;
        return;
    }
    if (hud->m_gameState->m_1070 == 8)
    {
        sub_0776d40(&g_1642b90, "Too many icons. Increase kMaxPermanentIcons!");
        return;
    }
    Hud_CopyRecord(*pSlot, *pRec);
    pSlot->field_b8 = 1.0f;
    hud->m_gameState->m_1070++;
}

// @func 0x00611a30
// Clears field_b0 / field_b4 of the first record of the group of eight (records 6..13) whose
// handle resolves to pProcess.  [V]
void sub_0611a30(Unk_GameHud* pHud, Process* pProcess)
{
    // Indexed in 64 bits from record 6, as in sub_0611b30.
    for (uint32_t i = 0; i <= 7; ++i)
    {
        Unk_HudInteractRecord& rec = (&pHud->m_gameState->m_records[6])[(U64)i];
        if (Hud_RecordProcess(rec) == pProcess)
        {
            Unk_HudInteractRecord& hit = (&pHud->m_gameState->m_records[6])[(U64)i];
            hit.field_b0 = 0;
            hit.field_b4 = 0;
            return;
        }
    }
}

// @func 0x00611b30
void sub_0611b30(Unk_GameHud* pHud, uint32_t i)
{
    // Indexed in 64 bits from record 6 (i is zero-extended, then scaled), as the original does.
    Unk_HudInteractRecord& rec = (&pHud->m_gameState->m_records[6])[(U64)i];
    rec.field_b0 = 0;
    rec.field_b4 = 0;
}

// @func 0x00611b60
int32_t sub_0611b60(Unk_GameHud* pHud)
{
    const HudGameState* gs = pHud->m_gameState;
    return gs->m_numEvents != 0 ? gs->m_events[0].m_30 : 0;
}

// @func 0x00611b80
// The first event, unless there is none or it is a type-6 event with both bytes clear.  [V]
HudEventRec* sub_0611b80(Unk_GameHud* pHud)
{
    HudGameState* gs = pHud->m_gameState;
    if (gs->m_numEvents == 0)
        return NULL;
    if (gs->m_events[0].m_30 == 6 && !gs->m_events[0].m_2d && !gs->m_events[0].m_2c)
        return NULL;
    return &gs->m_events[0];
}

// @func 0x00611bc0
int32_t sub_0611bc0(Unk_GameHud* pHud)
{
    const HudGameState* gs = pHud->m_gameState;
    return gs->m_numEvents != 0 ? gs->m_events[0].m_24 : 5;
}

// @func 0x00611be0
// Queues a pickup event (at most five; a sixth is reported and dropped).  Not in network games.
// The duration comes from the layout table at LookupPointerInModule(0x9353ed16, 0x863652c5) +0x60,
// one float per type (type 2 and unknown types: 0).  Types 6 (without g) and 4 notify the menu host;
// the first event of type 3 spawns the process of sound/spawn id 0xb080e530.  Argument roles
// INFERRED.  [V]
void sub_0611be0(Unk_GameHud* pHud, int32_t a, int32_t b, int32_t c, int32_t d, int32_t type, const void* pItem,
                 int32_t e, int32_t f, bool g)
{
    if (Unk_NetIsNetGame())
        return;
    const uint8_t* pLayout = (const uint8_t*)LookupPointerInModule(0x9353ed16, 0x863652c5);
    if (pHud->m_gameState->m_numEvents == 5)
    {
        sub_0c84610(2);
        sub_0c84640("Too many pickup events in the event list!\n");
        return;
    }
    float duration = 0.0f;
    const uint8_t* pTimes = *(const uint8_t* const*)(pLayout + 0x60);
    switch (type)
    {
    case 1: duration = *(const float*)(pTimes + 0x58); break;
    case 3: duration = *(const float*)(pTimes + 0x36c); break;
    case 4: duration = *(const float*)(pTimes + 0x234); break;
    case 5: duration = *(const float*)(pTimes + 0x124); break;
    case 6: duration = *(const float*)(pTimes + 0x2f0); break;
    }
    const int32_t start = sub_0a74fc0()->m_frame;
    const int32_t end = sub_0a74fc0()->m_frame + (int32_t)(duration * 300.0f);
    const int32_t now = sub_0a74fc0()->m_frame;
    uint32_t itemWord = 0;
    uint16_t itemHalf = 0;
    if (pItem != NULL)
    {
        itemWord = *(const uint32_t*)pItem;
        itemHalf = *(const uint16_t*)((const uint8_t*)pItem + 4);
    }
    if (type == 6 && !g)
        sub_03101f0(g_158d680, a);
    else if (type == 4)
        sub_03102a0(g_158d680, a);
    HudEventRec* pEv = &pHud->m_gameState->m_events[(uint32_t)pHud->m_gameState->m_numEvents];
    pEv->m_00 = a;
    pEv->m_04 = b;
    pEv->m_08 = d;
    pEv->m_0c = c;
    pEv->m_10 = start;
    pEv->m_14 = end;
    pEv->m_18 = now;
    pEv->m_1c = itemWord;
    pEv->m_20 = itemHalf;
    pEv->m_24 = e;
    pEv->m_28 = f;
    pEv->m_2c = g;
    pEv->m_2d = 0;
    pEv->m_30 = type;
    const int32_t n = pHud->m_gameState->m_numEvents++;
    if (type == 3 && n == 0)
    {
        Unk_SpawnInfo_14d83b8 info(0xb080e530, 0);
        sub_0a80bb0(&info, NULL);
    }
}

// Appends an element to Unk_NdHud::m_48 (the bound is asserted once, after the last one) [V].
static inline void Hud_AddElement(Unk_GameHud* pHud, Unk_NdHudElement* pElem)
{
    pHud->m_48[pHud->m_40++] = (Unk_NdHudManagedElement*)pElem;   // merge: same object, nd-hud.cpp's view (unk/render.h)
}

// @func 0x00611f10 sym=_ZN11Unk_GameHud14ReadConfigFileEv
// ReadConfigFile [N] (render-44).  Under allocation context 0x3a: the base's ReadConfigFile, then
// 22 elements registered in m_48 (several also kept in the hud fields), the two grenade indicator
// materials, eight grenade indicators, the unregistered elements +0x558 / +0x560, and one button
// element (Unk_Hud14c7ac8) per symbol id of the zero-terminated list at layout +0x20; a button
// whose DC record does not resolve is deleted and a NULL is registered in its place.  [V]
// Three elements are constructed inline: vtable 0x14c8098 is Unk_14c80a8 (render.h; its address
// point 0x14c80a8 holds D2 0x639a60), 0x14c83d0 / 0x14c8428 are hud-misc.cpp's Unk_Hud14c83d0 /
// Unk_Hud14c8428.  The constructors of 0x14c8148 (0x63a440) and 0x14c7dd8 (0x621f40) receive the
// layout in rsi but declare no parameter (they do not read it).
void Unk_GameHud::ReadConfigFile()
{
    Unk_AllocContext ctx = { 0x3a };
    PushAllocator(&ctx, "", 0, "");
    Unk_NdHud::ReadConfigFile();
    const uint8_t* pLayout = (const uint8_t*)LookupPointerInModule(0x9353ed16, 0x863652c5);
    RECON_ASSERT(m_28 != NULL, "GetMaterialTable()", HUD_FILE, "ReadConfigFile", 0x45c);

    Hud_AddElement(this, new Unk_Hud14c7f38(pLayout));
    Hud_AddElement(this, new Unk_Hud14c7c88());
    Hud_AddElement(this, new Unk_Hud14c7dd8());
    Hud_AddElement(this, new Unk_14c8050(pLayout));

    // vtable 0x14c8098 (Unk_14c80a8), inline: id 4, colour 1, 1, 1, 1 [V 0x612030..0x612067].
    Unk_14c80a8* p80a8 = new Unk_14c80a8;
    p80a8->m_1c = 0;
    p80a8->m_30.m[0] = 1.0f;
    p80a8->m_30.m[1] = 1.0f;
    p80a8->m_30.m[2] = 1.0f;
    p80a8->m_30.m[3] = 1.0f;
    p80a8->m_08 = 4;
    p80a8->m_0c = 1;
    p80a8->m_10 = 0;
    p80a8->m_14 = 0;
    Hud_AddElement(this, p80a8);

    Hud_AddElement(this, new Unk_Hud14c7bd8(pLayout));
    Unk_Hud14c7d10* p7d10 = new Unk_Hud14c7d10(*(const void* const*)(pLayout + 0x80));
    m_588 = p7d10;
    Hud_AddElement(this, p7d10);

    // vtable 0x14c83d0, inline: id 0x1000, timer 0 [V 0x6120cd..0x612118].
    Unk_Hud14c83d0* p83d0 = new Unk_Hud14c83d0;
    p83d0->m_08 = 0x1000;
    p83d0->m_40 = 0;
    m_578 = (Unk_HudElem578*)p83d0;
    Hud_AddElement(this, p83d0);

    Unk_14c8490* p8490 = new Unk_14c8490();
    m_580 = (Unk_HudElem580*)p8490;
    Hud_AddElement(this, p8490);

    // vtable 0x14c8428, inline: id 0x10000; m_40 / m_44 are not written [V 0x61214a..0x612192].
    Unk_Hud14c8428* p8428 = new Unk_Hud14c8428;
    p8428->m_08 = 0x10000;
    m_590 = (Unk_HudElem590*)p8428;
    Hud_AddElement(this, p8428);

    Hud_AddElement(this, new Unk_Hud14c8320());
    Hud_AddElement(this, new Unk_Hud14c7ed0(pLayout));
    Hud_AddElement(this, new Unk_Hud14c7e68(pLayout));
    Hud_AddElement(this, new Unk_Hud14c7c30());
    HudT1DamageSprites* pDamage = new HudT1DamageSprites(pLayout);
    m_5a0 = pDamage;
    Hud_AddElement(this, pDamage);
    Hud_AddElement(this, new Unk_Hud14c8148());
    Hud_AddElement(this, new Unk_Hud14c81a0());
    Unk_Hud14c7fe8* p7fe8 = new Unk_Hud14c7fe8(*(const void* const*)(pLayout + 0x68));
    m_570 = p7fe8;
    Hud_AddElement(this, p7fe8);
    Unk_Hud14c82b8* p82b8 = new Unk_Hud14c82b8(*(const uint8_t* const*)(pLayout + 0x730));
    m_5a8 = (Unk_HudElem5a8*)p82b8;
    Hud_AddElement(this, p82b8);
    Unk_Hud14c8378* p8378 = new Unk_Hud14c8378();
    m_5b0 = p8378;
    Hud_AddElement(this, p8378);
    Unk_HudSuperSoaker* pSoaker = new Unk_HudSuperSoaker();
    m_5b8 = pSoaker;
    Hud_AddElement(this, pSoaker);
    Unk_Hud14c7b80* p7b80 = new Unk_Hud14c7b80();
    m_5c0 = (uint64_t)(uintptr_t)p7b80;   // m_5c0 is declared as a 64-bit word (render-50)
    Hud_AddElement(this, p7b80);
    RECON_ASSERT(m_40 <= 23, "m_numElements <= kMaxHudElements", HUD_FILE, "ReadConfigFile", 0x481);

    const uint8_t* pMats = *(const uint8_t* const*)(pLayout + 0x38);
    g_1600260 = sub_0af54e0(*(const uint32_t*)(pMats + 8), 0);
    pMats = *(const uint8_t* const*)(pLayout + 0x38);
    g_160026c = sub_0af54e0(*(const uint32_t*)(pMats + 0xc), 0);
    for (int i = 0; i < 8; i++)
        m_518[i] = new Unk_HudGrenadeIndicator(pLayout);
    m_558 = (Unk_HudElem558*)new Unk_Hud14c81f8();
    m_560 = (Unk_HudElem560*)new Unk_Hud14c8258();

    // The id list pointer is re-read from the layout on every pass [V 0x6125c4, 0x612635].
    for (uint64_t i = 0; (*(const uint32_t* const*)(pLayout + 0x20))[i] != 0; i++)
    {
        RECON_ASSERTF(m_104 < 128, "m_numButtons < kMaxHudButtons", HUD_FILE, "ReadConfigFile", 0x491,
                      "Please increase kMaxHudButtons");
        if (m_104 > 127)
            break;
        Unk_Hud14c7ac8* pButton = new Unk_Hud14c7ac8((*(const uint32_t* const*)(pLayout + 0x20))[i]);
        if (Unk_ScriptPointerGet(&pButton->m_48) == NULL)
        {
            delete pButton;
            pButton = NULL;
        }
        m_108[m_104++] = (Unk_NdHudManagedElement*)pButton;   // merge: nd-hud.cpp's view
    }
    PopAllocator();
}

// @func 0x00612660
void sub_0612660(Unk_GameHud* pHud, int32_t a, int32_t b)
{
    Hud_SetCurrent(pHud);
    Unk_HudElem580* e = pHud->m_580;
    e->m_fd0 = a;
    e->m_fd4 = b;
    e->m_fd8 = -1;
}

// @func 0x006126a0
void sub_06126a0(Unk_GameHud* pHud)
{
    Hud_SetCurrent(pHud);
    pHud->m_580->m_720 = 0;
}

// @func 0x006126d0
void sub_06126d0(Unk_GameHud* pHud, int32_t i, int32_t a, int32_t b)
{
    if (i >= 0)
    {
        pHud->m_5d4[i] = a;
        pHud->m_5e4[i] = b;
    }
}

// @func 0x006126f0
void sub_06126f0(Unk_GameHud* pHud, int32_t a, int32_t b, int32_t c)
{
    Hud_SetCurrent(pHud);
    Unk_HudElem580* e = pHud->m_580;
    e->m_fd0 = a;
    e->m_fd4 = b;
    e->m_fd8 = c;
}

// @func 0x00612720
void sub_0612720(Unk_GameHud* pHud, int32_t a)
{
    Hud_SetCurrent(pHud);
    pHud->m_580->m_fd0 = a;
}

// @func 0x00612750
void sub_0612750(Unk_GameHud* pHud, int32_t a, float f)
{
    Hud_SetCurrent(pHud);
    Unk_HudElem580* e = pHud->m_580;
    e->m_fd0 = a;
    e->m_fdc = f;
}

// @func 0x00612780
void sub_0612780(Unk_GameHud* pHud, void* a, uint32_t b)
{
    Hud_SetCurrent(pHud);
    sub_0644bf0((uint8_t*)pHud->m_580 + 0xa64, a, b);
}

// @func 0x006127b0
void sub_06127b0(Unk_GameHud* pHud, int32_t a, int32_t b, void* c, void* d, void* e, float f)
{
    Hud_SetCurrent(pHud);
    sub_061c100((uint8_t*)pHud->m_580 + 0x7d0, a, b, c, d, e, f);
}

// @func 0x006127e0
void sub_06127e0(Unk_GameHud* pHud, void* a, void* b, float f)
{
    sub_0646db0(pHud->m_580, a, b, f);
}

// @func 0x006127f0
void sub_06127f0(Unk_GameHud* pHud, int32_t a)
{
    Hud_SetCurrent(pHud);
    Unk_HudElem580* e = pHud->m_580;
    e->m_fcc = a;
    e->m_fc4 = 1;
}

// @func 0x00612820
void sub_0612820(Unk_GameHud* pHud, int32_t a, int32_t b)
{
    Hud_SetCurrent(pHud);
    Unk_HudElem580* e = pHud->m_580;
    e->m_fcc = a;
    e->m_fc8 = b;
}

// @func 0x00612850
void sub_0612850(Unk_GameHud* pHud, const Unk_HudQueueRec* pRec)
{
    Hud_SetCurrent(pHud);
    sub_0626390(pHud->m_570, pRec);
}

// @func 0x00612880
// Stores a frame count and shows element bit 0x1000 while count / 300 is positive (300 at
// 0x10fbd68 [V]).
void sub_0612880(Unk_GameHud* pHud, const int32_t* pFrames)
{
    Hud_SetCurrent(pHud);
    Unk_HudElem578* pElem = pHud->m_578;   // Q14: the element is loaded before the count
    pElem->m_40 = *pFrames;
    float t = (float)*pFrames / 300.0f;
    if (t > 0.0f)
        pHud->m_08 |= 0x1000;
    else
        pHud->m_08 &= ~0x1000u;
}

// @func 0x006128d0
void sub_06128d0(Unk_GameHud* pHud, int32_t a, int32_t b)
{
    Unk_HudElem590* e = pHud->m_590;
    e->m_40 = a;
    e->m_44 = b;
    if (a != 0)
        pHud->m_08 |= 0x10000;
    else
        pHud->m_08 &= ~0x10000u;
}

// @func 0x00612900
bool sub_0612900(Unk_GameHud* pHud)
{
    if (!(pHud->m_08 & 0x100000))
        return false;
    const Unk_HudPrioRec* p = pHud->m_588->m_queue[0];
    return p != NULL && p->m_key != 0;
}

// @func 0x00612930
bool sub_0612930(Unk_GameHud* pHud)
{
    if (!(pHud->m_08 & 0x80))
        return false;
    return pHud->m_gameState->m_numEvents != 0;
}

// @func 0x00612950
void sub_0612950(Unk_GameHud* pHud, const int32_t* p)
{
    Unk_HudElem580* pElem = pHud->m_580;   // Q14: the element is loaded before the value
    pElem->m_fc0 = *p;
}

// @func 0x00612960
// Declared by render-46 (unk/render.h) for hud-misc.cpp: starts a damage sprite on element
// +0x5a0 with copies of the two frame counts.  [V]
void sub_0612960(void* pHud, const int32_t* pHold, const int32_t* pFade)
{
    int32_t hold = *pHold;
    int32_t fade = *pFade;
    sub_063a3a0(Hud_Get(pHud)->m_5a0, &hold, &fade);
}

// @func 0x00612990
void sub_0612990(Unk_GameHud* pHud, float f)
{
    pHud->m_gameState->m_11d4 = f;
}

// @func 0x006129a0
// Fills the first free (+0x08 == 0) of the four +0x25b4 records; nothing when all are used.  [V]
void sub_06129a0(Unk_GameHud* pHud, int32_t a, uint16_t b, uint16_t c, uint16_t d)
{
    HudGameState* gs = pHud->m_gameState;
    for (uint32_t i = 0; i < 4; ++i)
    {
        HudRec25b4& r = gs->m_25b4[i];
        if (r.m_08 == 0)
        {
            r.m_08 = a;
            r.m_00 = b;
            r.m_02 = c;
            r.m_04 = d;
            r.m_0c = 0;
            return;
        }
    }
}

// Seconds from the frame stamp at g_156a480 +0xa0 (300 per second, 0x10fbd6c / 0x10fbd70) [V].
static inline float Hud_Seconds()
{
    return (float)*(const int32_t*)((const uint8_t*)g_156a480 + 0xa0) / 300.0f;
}

// @func 0x00612a30
// Starts a message unless one is shown or the last one is more recent than the layout's minimum
// interval (+0x5c8).  [V]
void sub_0612a30(Unk_GameHud* pHud, uint16_t a, int32_t b, int32_t c, const HudMsg32* pMsg)
{
    HudGameState* gs = pHud->m_gameState;
    const Unk_HudLayout* pLayout = (const Unk_HudLayout*)LookupPointer(0x9353ed16);
    if (gs->m_25f8 != 0)
        return;
    float now = Hud_Seconds();
    if (now - gs->m_261c < *pLayout->m_5c8)
        return;
    gs->m_25f8 = c;
    gs->m_25fc = *pMsg;
    gs->m_25f4 = a;
    gs->m_261c = now;
    gs->m_2620 = b;
    gs->m_2624 = 0;
}

// @func 0x00612ae0
// The layout lookup's result is not used [V 0x612b08].
void sub_0612ae0(Unk_GameHud* pHud, uint16_t a, uint16_t b, uint16_t c, int32_t d, int32_t e, int32_t f)
{
    HudGameState* gs = pHud->m_gameState;
    LookupPointer(0x9353ed16);
    float now = Hud_Seconds();
    gs->m_2628 = a;
    gs->m_2630 = now;
    gs->m_2634 = d;
    gs->m_2638 = e;
    gs->m_262a = b;
    gs->m_262c = c;
    gs->m_263c = f;
    gs->m_2640 = 0;
}

// @func 0x00612b80
// Stores first and asserts after (the slot at index 8 is written before the check fires).  [V]
void AddListenModeAlly(Unk_GameHud* pHud, const Unk_Vec4f* pPos)
{
    if (!pHud->m_21 || !pHud->m_14)
        return;
    HudGameState* gs = pHud->m_gameState;
    gs->m_listenModeAllies[gs->m_numListenModeAllies] = *pPos;
    gs->m_numListenModeAllies++;
    RECON_ASSERT(gs->m_numListenModeAllies <= (int32_t)HudGameState::kMaxListenModeAllies,
                 "m_gameState->m_numListenModeAllies <= HudGameState::kMaxListenModeAllies", HUD_FILE,
                 "AddListenModeAlly", 0x57c);
    pHud->sub_0af4740(0x20000000);
}

// @func 0x00612c20
// Appends a point and a value, then marks element bit 0x800000 for update.  No bound check.  [V]
void sub_0612c20(Unk_GameHud* pHud, const Unk_Vec4f* pPos, float f)
{
    HudGameState* gs = pHud->m_gameState;
    gs->m_11e0[gs->m_11d8] = *pPos;
    gs->m_1220[gs->m_11d8] = f;
    gs->m_11d8++;
    pHud->sub_0af4740(0x800000);
}

// @func 0x00612c60
void sub_0612c60(Unk_GameHud* pHud, int32_t a)
{
    sub_0646b70((uint8_t*)pHud->m_580 + 0xaf4, a);
}

// @func 0x00612c80
void sub_0612c80(Unk_GameHud* pHud, int32_t a)
{
    sub_0646c70((uint8_t*)pHud->m_580 + 0xaf4, a);
}

// @func 0x00612ca0
// Slot +0x38: every element with this id is marked for update and gets the value.  [V]
void Unk_GameHud::vf_38(uint32_t id, float value)
{
    for (uint32_t i = 0; i < m_104; ++i)
    {
        Unk_HudIdElement* e = (Unk_HudIdElement*)m_108[i];
        if (e != NULL && e->m_40 == id)
        {
            e->m_0c = 1;
            e->m_8c = value;
        }
    }
}

// @func 0x00612ce0
// Slot +0x40: the active test of the first element with this id; false when there is none.  [V]
bool Unk_GameHud::vf_40(uint32_t id)
{
    for (uint32_t i = 0; i < m_104; ++i)
    {
        Unk_HudIdElement* e = (Unk_HudIdElement*)m_108[i];
        if (e != NULL && e->m_40 == id)
            return e->vf_40();
    }
    return false;
}

// INFERRED: record filled by sub_0612d30 (layout from its stores only; file-local).
struct Unk_HudRec612d30
{
    uint64_t m_00;
    int32_t  m_08;
    uint8_t  pad_0c[4];
    uint64_t m_10;
    uint32_t m_18;
    uint8_t  pad_1c[4];
    uint64_t m_20;
    int32_t  m_28;
};

// @func 0x00612d30
// Fills a 0x30-byte record; no callers in the image.  [V]
void sub_0612d30(Unk_HudRec612d30* p, uint64_t a, int32_t b, uint64_t c, int32_t e)
{
    p->m_00 = a;
    p->m_08 = b;
    p->m_10 = c;
    p->m_18 = 0x40ffffff;
    p->m_20 = 0;
    p->m_28 = e;
}

// @func 0x00612d50
bool sub_0612d50(Unk_GameHud* pHud, int32_t a, void* b, void* c, int32_t d, const int32_t* e)
{
    int32_t copy = *e;
    return sub_0646e90(pHud->m_580, a, b, c, d, &copy);
}

// @func 0x00612d80
// Frame of the hud button with this id (search unrolled in the image), or NULL.  [V]
BoundFrame* sub_0612d80(Unk_GameHud* pHud, int32_t id)
{
    HudGameState* gs = pHud->m_gameState;
    for (uint32_t i = 0; i < 10; ++i)
        if (gs->m_buttonIds[i] == id)
            return &gs->m_buttonFrames[i];
    return NULL;
}

// @func 0x00612e20
// Vtable slot +0x48 (see unk/render.h).  The first free button slot (id 0) takes the frame and
// the id; with all ten used it asserts (the text says "three") and drops the request.  [V]
void Unk_GameHud::SetHudButtonWorldSpace(uint32_t id, const BoundFrame* pFrame)
{
    HudGameState* gs = m_gameState;
    for (uint32_t i = 0; i < 10; ++i)
    {
        if (gs->m_buttonIds[i] == 0)
        {
            gs->m_buttonFrames[i] = *pFrame;
            m_gameState->m_buttonIds[i] = id;
            return;
        }
    }
    RECON_ASSERT(false,
                 "!\"More than three different hud button locations used in one frame.  Increase "
                 "kMaxHuttonButtonLocations!\\n\"",
                 HUD_FILE, "SetHudButtonWorldSpace", 0x5db);
}

// @func 0x00612f40
// Unk_NdHud slot +0x50: empty.  Both the base vtable (0x14f0730) and vt_14c79c0 point here, so
// it is the base's definition; that it lives in this TU is from the address only.  [V]
void Unk_NdHud::vf_50()
{
}

// INFERRED: g_15ff120 is a two-element Unk_GameHud array (kept as bytes, as unk/game-net.h has it).
int32_t g_15fa360;   // .bss; cleared by sub_0613340, other uses UNRESOLVED
U8 g_15ff120[0xbe0] __attribute__((aligned(16)));

// @func 0x00612f50
// Constructor of HudGameState (the static array of two in the Unk_GameHud constructor).  Only
// these members are initialised; the record, event and BoundFrame constructors are inlined
// except BoundFrame::BoundFrame.  [V]
HudGameState::HudGameState()
    : m_5d8(0), m_5dc(0), m_1188(0), m_11a0(0), m_11a4(0), m_11bc(0), m_11c0(0), m_1748(-1),
      m_1754(0), m_26c0(0)
{
}

// @func 0x00613340
// Static initialiser of the TU.
void sub_0613340(void)
{
    g_15fa360 = 0;
    new (g_15ff120) Unk_GameHud(0);
    new (g_15ff120 + 0x5f0) Unk_GameHud(1);
    __cxa_atexit(sub_060f5e0, NULL, g_1520448);
}
