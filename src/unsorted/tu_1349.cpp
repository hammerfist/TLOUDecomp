// Reconstruction of TU 1349 (0xba1550..0xba1ae6, 9 functions): the letterbox (black bars at the
// top and bottom of the screen) and its console commands.
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string; its strings are the command names
// 'letterbox-on' / 'letterbox-off' [N 0x1185e14, 0x1185e21] (the DB names $cmd::letterbox-on /
// $cmd::letterbox-off come from them).  It precedes ndlib/render/util/screen-shot.cpp
// (TU 1350); db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation).  The file
// name stays tu_1349.cpp (src/unsorted/AGENTS.md).
//
// The letterbox state (g_1a7b940, 13 bytes [V 0xba1738]) holds a start time in clock ticks
// (1/300 s, the m_frame of the clock at g_1524a70.field_18 +0x90), a duration in seconds, the
// current bar amount 0..1 and an "on" flag.  Turning it on starts 90 ticks later when no bars
// are showing; the bars fade in or out at 1/0.4 per second; each bar is 0.0916667 of the
// screen height; the colour is black with alpha amount * 255 [V rodata 0x1185dec..0x1185e10].
// The byte g_1a7b950 is a registered setting (default false): when it is clear, the update
// turns the letterbox off.  Roles INFERRED from the arithmetic.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/process.h"       // Unk_1524a70_18 (clock at +0x90)
#include "unk/startup.h"       // g_1524a70
#include "unk/ndlib-io.h"      // sub_09ada40, sub_0bcb980, sub_0ac50e0, g_179f820
#include "unk/render.h"        // Unk_WindowContext, sub_0d0c320

// @func 0x00ba1550 sym=_ZL11sub_0ba1550PcmPKcz
// @func 0x00ba1610 sym=_ZL11sub_0ba1610PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ba1550, sub_0ba1610)

// The letterbox state: Unk_Letterbox in unk/render.h (render-1 section).

// One console command record (one byte each [V 0x1a7b951, 0x1a7b952]); the constructor
// registers it (sub_09ada40 does not read the record).
struct Unk_T1349Cmd
{
    Unk_T1349Cmd(const char* name, Unk_CmdHandler handler) { sub_09ada40(this, name, handler, NULL, true); }
};

// @func 0x00ba1a90 sym=_GLOBAL__sub_I_tu_1349.cpp
// Static initialiser (init_array entry 0x1555530): g_1a7b940's start time, then the two
// command records.  The objects are defined further down, after the handlers.
Unk_Letterbox g_1a7b940;
uint8_t g_1a7b950;

static inline int32_t T1349_Now()
{
    return g_1524a70.field_18->field_90.m_frame;
}

// Turn the letterbox on [V 0xba1770].  The unchecked part is a separate inline: the command
// handler tests m_on before parsing its argument and does not test it again after the call
// [V 0xba19dd].
static inline void T1349_Start(Unk_Letterbox* p, float duration)
{
    int32_t start = T1349_Now();
    if (p->m_amount == 0.0f)
        start += 90;
    p->m_start = start;
    p->m_duration = duration;
    p->m_on = true;
}

static inline void T1349_On(Unk_Letterbox* p, float duration)
{
    if (p->m_on)
        return;
    T1349_Start(p, duration);
}

// Turn the letterbox off: when it would still run, move the start back so the remaining time
// is 0.4 s [V 0xba17b0].
static inline void T1349_Off(Unk_Letterbox* p)
{
    const float elapsed = (float)(T1349_Now() - p->m_start) / 300.0f;
    if (p->m_duration > elapsed)
        p->m_start -= (int32_t)((p->m_duration + -0.4f - elapsed) * 300.0f);
    p->m_on = false;
}

// @func 0x00ba1730
// Clears the state and registers the setting byte g_1a7b950 (default false).  Caller
// GameInitInternal.
void sub_0ba1730(Unk_Letterbox* p)
{
    p->m_start = 0;
    p->m_duration = 0.0f;
    p->m_amount = 0.0f;
    p->m_on = false;
    const uint8_t defaultValue = 0;
    sub_0bcb980(&g_1a7b950, &defaultValue);
}

// @func 0x00ba1770
// Callers $script::letterbox-on and sub_028a490.
void sub_0ba1770(Unk_Letterbox* p, float duration)
{
    T1349_On(p, duration);
}

// @func 0x00ba17b0
// Caller $script::letterbox-off.
void sub_0ba17b0(Unk_Letterbox* p)
{
    T1349_Off(p);
}

// @func 0x00ba1800
// Per-frame update and draw (callers sub_000df10 and BuildHudContext).
void sub_0ba1800(Unk_Letterbox* p, Unk_WindowContext* pWin)
{
    bool turnedOff = false;
    if (g_1a7b950 == 0 && p->m_on)
    {
        T1349_Off(p);
        turnedOff = true;
    }
    if (p->m_duration == 0.0f)
        return;
    const Unk_1524a70_18* pTime = g_1524a70.field_18;
    const float elapsed = (float)(pTime->field_90.m_frame - p->m_start) / 300.0f;
    if (0.0f > elapsed)
    {
        p->m_amount = 0.0f;
        return;
    }
    float amount;
    if (p->m_on)
        amount = p->m_amount = pTime->field_90.m_deltaTime / 0.4f + p->m_amount;
    else if (turnedOff)
        amount = p->m_amount;
    else
        amount = p->m_amount = pTime->field_90.m_deltaTime / -0.4f + p->m_amount;
    if (0.0f > amount)
    {
        p->m_amount = 0.0f;
        return;
    }
    if (amount > 1.0f)
    {
        amount = 1.0f;
        p->m_amount = 1.0f;
    }
    else if (amount == 0.0f)
    {
        return;
    }
    const float width = (float)g_179f820.field_08;
    const float height = (float)g_179f820.field_0c;
    const uint32_t color = (uint32_t)(int32_t)(amount * 255.0f) << 24;
    const float bar = height * 0.09166666865348816f;
    sub_0ac50e0(pWin, color, 0.0f, 0.0f, width + 1.0f, bar);
    sub_0ac50e0(pWin, color, 0.0f, (height - bar) + 1.0f, width + 1.0f, bar);
}

// @func 0x00ba19d0 sym=_ZL16cmd_letterbox_oniPPc
// Name: DB '$cmd::letterbox-on' [string-evidence: command 'letterbox-on'].
// letterbox-on <seconds>.
static void cmd_letterbox_on(int argc, char** argv)
{
    (void)argc;
    if (g_1a7b940.m_on)
        return;
    const float duration = (float)sub_0d0c320(argv[1]);
    T1349_Start(&g_1a7b940, duration);
}

// @func 0x00ba1a30 sym=_ZL17cmd_letterbox_offiPPc
// Name: DB '$cmd::letterbox-off' [string-evidence: command 'letterbox-off'].
static void cmd_letterbox_off(int argc, char** argv)
{
    (void)argc;
    (void)argv;
    T1349_Off(&g_1a7b940);
}

static Unk_T1349Cmd g_1a7b951("letterbox-on", (Unk_CmdHandler)cmd_letterbox_on);
static Unk_T1349Cmd g_1a7b952("letterbox-off", (Unk_CmdHandler)cmd_letterbox_off);
