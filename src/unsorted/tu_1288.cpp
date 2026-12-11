// TU 1288 (0xaf3070..0xaf39e9, 12 functions), source path unknown.
// Reconstruction by render-41.
//
// No source-path string; it sits between TU 1287 (also unknown) and ndlib/render/gui/nd-hud.cpp
// (TU 1289), after hud-draw-queue.cpp (TU 1286).  db/curated/tu_modules.csv labels it
// ndlib/render/gui (neighbour interpolation, medium).  It starts with the two per-TU ndlib
// helpers.
//
// Content: one small on-screen message object (0x98 bytes, type name UNRESOLVED).  It shows
// either a common-text-db string with a "= %i =" counter line and a "-" line, or a copied
// string, for 16 s (4800 ticks of 1/300 s) of one of two clocks.  The text is drawn with
// sub_0bae030 and a per-glyph callback that fades each glyph in and out with a stagger and
// adds a half-alpha shadow 2.5 units lower.  Names are placeholders; roles are INFERRED.
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"         // g_1524a70
#include "unk/process.h"         // Unk_1524a70_18, Clock
#include "unk/ndlib-gui.h"       // Unk_HudTextParams, sub_0bae030, sub_0ba6370, g_1a7bc48
#include "unk/ndlib-io.h"        // g_179f820 (display size)
#include "unk/text.h"            // sub_0be50f0, g_1a89460 (common text db)
#include "unk/movie.h"           // Unk_NdTextRun, sub_0bac160
#include "unk/level.h"           // g_181a770
#include "unk/corelib-math.h"    // sub_0c6ee60

#include <stdint.h>
#include <stdio.h>               // snprintf
#include <string.h>              // strncpy

// The message, 0x98 bytes [V strncpy of 0x80 at +0x14, terminator at +0x93].
struct Unk_HudMessage {
    uint32_t m_textId;      // +0x00 [V] common-text-db id (sub_0be50f0); 0 = none
    int32_t  m_number;      // +0x04 [V] printed as "= %i ="
    int32_t  m_startTick;   // +0x08 [V] clock m_frame when shown
    uint32_t m_0c;          // +0x0c [V] bits of the box height of the "-" line (float bits)
    int32_t  m_glyph;       // +0x10 [V] glyph counter for the stagger, reset per draw
    char     m_text[0x80];  // +0x14 [V] copied text; m_text[0] == 0 = none
    int32_t  m_mode;        // +0x94 [V] 1, 2 (layout and clock) or 0
};

// Glyph record handed to the text callback (and on to sub_0bac160), copied by value.
// INFERRED: file-local overlay of the opaque Unk_NdTextRun (unk/movie.h); only the offsets
// read or written here are named.  Bytes +0x44..+0x4f are not copied by the original.
struct alignas(16) Unk_HudGlyph {
    float    m_x;           // +0x00
    float    m_y;           // +0x04 [V] +2.5 for the shadow
    uint8_t  pad_08[0x20];
    uint32_t m_colour;      // +0x28 [V] low byte = alpha
    uint32_t m_2c;          // +0x2c [V] 0 for the shadow
    uint32_t m_30;
    uint32_t m_flags;       // +0x34 [V] bit 2: no fade, no shadow
    uint64_t m_user;        // +0x38 [V] Unk_HudTextParams::m_38 (the message)
    uint32_t m_40;          // +0x40
    uint8_t  pad_44[0xc];
    __m128   m_rows[4];     // +0x50
    uint32_t m_90;          // +0x90
    uint16_t m_char;        // +0x94 [V] character: 0x20 space, 0x3d '='
};

// Clock of a message mode: field_90 for modes other than 2, field_120 for mode 2.  The original
// indexes 0x48-byte clocks from field_18 (index 1 or 3).  [V 0xaf3339]
static inline const Clock* MessageClock(int32_t mode)
{
    return mode == 2 ? &g_1524a70.field_18->field_120 : &g_1524a70.field_18->field_90;
}

// Glyph alpha: t = 2 * (elapsed seconds - 0.05 * i); ramps up over t 4..6 and down over
// t 14..16 (cosine ramps, sub_0c6ee60).  [V 0xaf36d6.., 0xaf3887..]
static inline float GlyphAlpha(const Unk_HudMessage* self, int32_t i)
{
    float t = (float)(MessageClock(self->m_mode)->m_frame - self->m_startTick) / 300.0f
            + (float)i * -0.05f;
    t = t + t;
    return sub_0c6ee60(t, 4.0f, 6.0f) - sub_0c6ee60(t, 14.0f, 16.0f);
}

float sub_0af35f0(Unk_HudMessage* self, void* ctx, const Unk_HudGlyph* pGlyph);
float sub_0af35d0(void* ctx, const Unk_HudGlyph* pGlyph);

// @func 0x00af3070 sym=_ZL11sub_0af3070PcmPKcz
// @func 0x00af3130 sym=_ZL11sub_0af3130PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0af3070, sub_0af3130)

// @func 0x00af3250
// INFERRED: initialiser (no callers in the image): clears the start tick, the id and the text.
void sub_0af3250(Unk_HudMessage* self)
{
    self->m_startTick = 0;
    self->m_textId = 0;
    self->m_text[0] = 0;
}

// @func 0x00af3270
// Shows text-db string textId with number (callers sub_03f8450, sub_064f7b0); mode 0, clock
// field_90.
void sub_0af3270(Unk_HudMessage* self, uint32_t textId, int32_t number)
{
    self->m_textId = textId;
    self->m_number = number;
    self->m_text[0] = 0;
    self->m_mode = 0;
    self->m_startTick = g_1524a70.field_18->field_90.m_frame;
}

// @func 0x00af32a0
// Shows a copy of text (caller sub_083fc90).  m_textId is left as is.
void sub_0af32a0(Unk_HudMessage* self, const char* text, int32_t mode)
{
    strncpy(self->m_text, text, 0x80);
    self->m_text[0x7f] = 0;
    self->m_mode = mode;
    self->m_startTick = MessageClock(mode)->m_frame;
}

// @func 0x00af3300
// Hides the message (callers sub_03fadb0, sub_03fafc0, sub_06490e0).
void sub_0af3300(Unk_HudMessage* self)
{
    self->m_textId = 0;
    self->m_text[0] = 0;
}

// @func 0x00af3310
// Draws the message (no direct callers).  Nothing while the clock is paused (zero delta)
// unless g_181a770[0xe9] is set; after 16 s the message is cleared instead.  pWin is only
// passed through to sub_0ba6370 [V abi: rsi read via the callee].
void sub_0af3310(Unk_HudMessage* self, Unk_WindowContext* pWin)
{
    if (self->m_textId == 0 && self->m_text[0] == 0)
        return;
    const Clock* clock = MessageClock(self->m_mode);
    if (clock->m_deltaTime == 0.0f && !g_181a770[0xe9])
        return;
    if ((float)(clock->m_frame - self->m_startTick) / 300.0f > 16.0f) {
        self->m_textId = 0;
        self->m_text[0] = 0;
        return;
    }
    sub_0ba6370(g_1a7bc48, pWin);
    self->m_glyph = 0;

    Unk_HudTextParams params;
    params.m_00[0] = 0.0f;
    params.m_00[1] = 0.0f;
    params.m_20[0] = 1.0f;
    params.m_20[1] = 1.0f;
    params.m_28 = 0xe0d8c0ff;
    params.m_30 = 1;
    params.m_34 = 1;
    params.m_38 = (uint64_t)self;
    params.m_94[0] = (float)g_179f820.field_08;
    params.m_94[1] = 9999.0f;
    // +0xa0..+0xa7: the per-glyph callback.  unk/ndlib-gui.h declares those bytes as
    // m_94[3] / m_a4 (both zeroed by the constructor); UNRESOLVED: header layout.
    void* callback = (void*)sub_0af35d0;
    memcpy(&params.m_94[3], &callback, sizeof(callback));

    if (self->m_mode == 1) {
        params.m_00[1] = 120.0f;
        params.m_28 = 0xffffffff;
    } else if (self->m_mode == 2) {
        params.m_00[1] = 80.0f;
        params.m_00[0] = 100.0f;
        params.m_34 = 0;
    }

    if (self->m_textId != 0) {
        params.m_34 = 4;
        sub_0bae030(&params, "-");
        memcpy(&self->m_0c, &params.m_94[1], sizeof(self->m_0c));   // box height read back
        char buf[0x40];
        params.m_94[0] = (float)g_179f820.field_08;
        params.m_94[1] = 9999.0f;
        params.m_34 = 1;
        params.m_00[1] = 100.0f;
        snprintf(buf, 0x40, "= %i =", self->m_number);
        sub_0bae030(&params, buf);
        params.m_20[0] = 1.25f;
        params.m_20[1] = 1.25f;
        self->m_glyph += 0x14;
        params.m_00[1] = 150.0f;
        sub_0bae030(&params, sub_0be50f0(&g_1a89460, self->m_textId));
    } else if (self->m_text[0] != 0) {
        sub_0bae030(&params, self->m_text);
    }
}

// @func 0x00af35d0
// Per-glyph callback installed by sub_0af3310: forwards to sub_0af35f0 with the message stored
// in the glyph's user word.
float sub_0af35d0(void* ctx, const Unk_HudGlyph* pGlyph)
{
    return sub_0af35f0((Unk_HudMessage*)pGlyph->m_user, ctx, pGlyph);
}

// @func 0x00af35f0
// Draws one glyph: fades it (alpha byte replaced) unless it is a space or flag bit 2 is set,
// returns 100 for '=' without drawing, otherwise draws a shadow (unless flag bit 2) and the
// glyph.  Original behaviour kept: the shadow colour is the alpha value alone (RGB cleared).
float sub_0af35f0(Unk_HudMessage* self, void* ctx, const Unk_HudGlyph* pGlyph)
{
    Unk_HudGlyph g = *pGlyph;
    uint32_t noFade = g.m_flags & 4;
    if (g.m_char != 0x20 && noFade == 0) {
        int32_t i = self->m_glyph++;
        float a = GlyphAlpha(self, i);
        g.m_colour = (g.m_colour & 0xffffff00) | (uint32_t)(int32_t)(a * 255.0f + 0.5f);
    }
    if (g.m_char == 0x3d)
        return 100.0f;
    if (noFade == 0) {
        Unk_HudGlyph shadow = g;
        shadow.m_colour = (uint32_t)(int32_t)((float)(uint8_t)shadow.m_colour * 0.5f);
        shadow.m_y += 2.5f;
        shadow.m_2c = 0;
        sub_0bac160(ctx, (const Unk_NdTextRun*)&shadow);
    }
    return sub_0bac160(ctx, (const Unk_NdTextRun*)&g);
}

// @func 0x00af3880
// Alpha of glyph i of the message (no direct callers): the fade used by sub_0af35f0.
float sub_0af3880(const Unk_HudMessage* self, int32_t i)
{
    return GlyphAlpha(self, i);
}

// @func 0x00af3920
// Empty (no callers).
void sub_0af3920(void)
{
}

// @func 0x00af3930
// Draws only the shadow of a glyph (no direct callers; the first argument is not read).
float sub_0af3930(void* unused, void* ctx, const Unk_HudGlyph* pGlyph)
{
    (void)unused;
    Unk_HudGlyph shadow = *pGlyph;
    shadow.m_colour = (uint32_t)(int32_t)((float)(uint8_t)shadow.m_colour * 0.5f);
    shadow.m_y += 2.5f;
    shadow.m_2c = 0;
    return sub_0bac160(ctx, (const Unk_NdTextRun*)&shadow);
}
