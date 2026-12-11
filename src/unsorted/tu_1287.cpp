// TU 1287 (0xaf12d0..0xaf3064, 15 functions), source path unknown.
// Reconstruction by render-55.
//
// No source-path string.  It sits between ndlib/render/gui/hud-draw-queue.cpp (TU 1286) and
// TU 1288 (also unknown, the on-screen message whose object follows this one at +0x144);
// db/curated/tu_modules.csv labels it ndlib/render/gui (neighbour interpolation, medium).  It
// starts with the two per-TU ndlib helpers.
//
// Content: the subtitle display g_181dc20 (layout Unk_181dc20 in unk/ndlib-gui.h, render-55
// section; type name UNRESOLVED).  Callers queue a text id with sub_0af1550 (movie player,
// script display-subtitle-text); queued slots wait for their delay, then become one of two
// on-screen lines, split to the width m_134 when needed.  Texts may carry tags "|@n|" (delay
// in 1/29.97 s), "|#n|" (extra time) and "|!...|" (slot survives sub_0af1ca0).  Roles are
// INFERRED from the arithmetic; the constants are the rodata values [V 0x1171cd0..0x1171d74].
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"         // g_1524a70
#include "unk/process.h"         // Unk_1524a70_18, Clock
#include "unk/level.h"           // Unk_GameIface
#include "unk/ndlib-gui.h"       // Unk_181dc20, Unk_HudTextParams, sub_0bae030
#include "unk/ndlib-io.h"        // sub_0bcba40, sub_0bca5c0
#include "unk/movie.h"           // g_181dc20, sub_0af1550, sub_0af1c30, sub_0af1e30, sub_0bacdb0
#include "unk/text.h"            // sub_0be4d80, g_1a893f8, g_1a89460, g_1a89630
#include "unk/msg.h"             // ScopedTempAllocator
#include "unk/render.h"          // g_1a85e50

#include <stdint.h>
#include <stdio.h>               // snprintf
#include <string.h>              // strlen, strcpy, strncpy, memcpy

// maxss / minss operand order: the first operand wins unless the comparison holds.
static inline float MaxF(float a, float b) { return a > b ? a : b; }
static inline float MinF(float a, float b) { return a < b ? a : b; }

// Object at g_1524a70 +0x98: slot +0x08 returns a bool (subtitle time frozen when true) [V 0xaf1f87].
static inline bool Unk_1524a70_98Slot08()
{
    void* p = *(void**)((uint8_t*)&g_1524a70 + 0x98);
    typedef bool (*Fn)(void*);
    return ((Fn)(*(void***)p)[0x08 / 8])(p);
}

// Game interface slot +0x58 returns a bool (unk/level.h declares vf_58 void) [V 0xaf2b48].
static inline bool Unk_GameIface58()
{
    Unk_GameIface* gi = g_1524a70.field_00;
    typedef bool (*Fn)(Unk_GameIface*);
    return ((Fn)(*(void***)gi)[0x58 / 8])(gi);
}

// @func 0x00af12d0 sym=_ZL11sub_0af12d0PcmPKcz
// @func 0x00af1390 sym=_ZL11sub_0af1390PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0af12d0, sub_0af1390)

// @func 0x00af14b0
// Clears bytes +0x000..+0x128 and +0x13c..+0x143 (no callers).  The floats +0x12c..+0x138
// are left alone.  INFERRED: source form (constructor member initialisers or a memset) unknown.
void sub_0af14b0(Unk_181dc20* self)
{
    memset(self, 0, 0x129);
    self->m_13c = 0;
    self->m_140 = 0;
}

// @func 0x00af1510
// Init (caller GameInitInternal): registers m_13c with default 0 and sets the layout.
void sub_0af1510(Unk_181dc20* self)
{
    int32_t def = 0;
    sub_0bcba40(&self->m_13c, &def);
    self->m_12c = 300.0f;
    self->m_130 = 620.0f;
    self->m_134 = 680.0f;
    self->m_138 = 1.0f;
}

// @func 0x00af1550
// Queues text id sid (nothing for 0 or while m_140 is clear).  The "|@n|" tag gives the delay
// and a "|!" tag sets m_04 (sub_0af1a40 inlined).  An id already queued or on screen, or a full
// queue, is ignored.  The slot is then moved down so the queue stays sorted by delay.
// The text copy is allocated with new[] inside the scoped temp allocator and never freed.
void sub_0af1550(Unk_181dc20* self, uint32_t sid, bool a2, bool a3, float duration)
{
    if (sid == 0 || self->m_140 == 0)
        return;
    ScopedTempAllocator alloc("", 0, "");
    const char* src = sub_0be4d80(&g_1a893f8, sid);
    if (src == NULL) {
        src = sub_0be4d80(&g_1a89460, sid);
        if (src == NULL)
            return;
    }
    char* text = new char[(int)strlen(src) + 1];
    strcpy(text, src);
    float delay = (float)sub_0af1a40(self, text, '@', true, NULL);
    int32_t bangLen;
    sub_0af1a40(self, text, '!', true, &bangLen);

    if (self->m_lines[0].m_sid == sid || self->m_lines[1].m_sid == sid)
        return;
    int i;
    for (i = 0; i < 8; i++) {
        if (self->m_slots[i].m_sid == sid)
            return;
        if (self->m_slots[i].m_sid == 0)
            break;
    }
    if (i == 8)
        return;

    Unk_SubtitleSlot& s = self->m_slots[i];
    s.m_sid = sid;
    s.m_04 = bangLen > 0;
    s.m_08 = delay / 29.97f;
    s.m_0c = duration;
    s.m_10 = 0;
    s.m_14 = a2;
    s.m_18 = a3;
    for (int k = i; k > 0; k--) {
        if (!(self->m_slots[k - 1].m_08 > self->m_slots[k].m_08))
            break;
        Unk_SubtitleSlot t = self->m_slots[k - 1];
        self->m_slots[k - 1] = self->m_slots[k];
        self->m_slots[k] = t;
    }
}

// @func 0x00af1940
// Copy of text sid (subtitles db, then common db; NULL if neither has it), allocated with
// new[].  With flatten, newlines and backslashes become one space (none at the start, none
// after a space).
char* sub_0af1940(Unk_181dc20* self, uint32_t sid, bool flatten)
{
    (void)self;
    const char* src = sub_0be4d80(&g_1a893f8, sid);
    if (src == NULL) {
        src = sub_0be4d80(&g_1a89460, sid);
        if (src == NULL)
            return NULL;
    }
    char* buf = new char[(int)strlen(src) + 1];
    if (!flatten) {
        strcpy(buf, src);
        return buf;
    }
    int n = 0;
    char c;
    while ((c = *src++) != 0) {
        if (c == '\n' || c == '\\') {
            if (n > 0 && buf[n - 1] != ' ')
                buf[n++] = ' ';
        } else {
            buf[n++] = c;
        }
    }
    buf[n] = 0;
    return buf;
}

// @func 0x00af1a40
// Value of the tags "|<tag>[-]digits|" in text (non-digits ignored): the first one with
// firstOnly, else the sum of all.  *pTagLen gets the tag lengths without the closing '|'.
// Original behaviour kept: once a negative tag is seen, later tags are negated too (the sign
// flag is never reset).
int32_t sub_0af1a40(Unk_181dc20* self, const char* text, char tag, bool firstOnly, int32_t* pTagLen)
{
    (void)self;
    int32_t value = 0;
    int32_t tagLen = 0;
    if (text != NULL) {
        int len = (int)strlen(text);
        bool neg = false;
        for (int i = 0; i < len; i++) {
            if (text[i] == '|' && text[i + 1] == tag) {
                int j = i + 2;
                tagLen += 2;
                if (text[j] == '-') {
                    neg = true;
                    j++;
                    tagLen++;
                }
                int v = 0;
                for (; j < len && text[j] != '|'; j++) {
                    tagLen++;
                    char c = text[j];
                    if (c >= '0' && c <= '9')
                        v = v * 10 + (c - '0');
                }
                value += neg ? -v : v;
                if (firstOnly)
                    break;
                i = j;
            }
        }
    }
    if (pTagLen != NULL)
        *pTagLen = tagLen;
    return value;
}

// @func 0x00af1c30
// Empties the queue and the lines (callers: movie stop, script clear-subtitle-text); with
// clearTick also m_124.
void sub_0af1c30(Unk_181dc20* self, bool clearTick)
{
    for (int i = 7; i >= 0; i--)
        self->m_slots[i].m_sid = 0;
    for (int i = 0; i < 2; i++)
        self->m_lines[i].m_sid = 0;
    self->m_lineCount = 0;
    if (clearTick)
        self->m_124 = 0;
}

// @func 0x00af1ca0
// Removes the queued slots and the lines without the "|!" flag.
void sub_0af1ca0(Unk_181dc20* self)
{
    int i = 0;
    while (i < 8 && self->m_slots[i].m_sid != 0) {
        if (self->m_slots[i].m_04) {
            i++;
            continue;
        }
        for (int j = i; j < 7; j++)
            self->m_slots[j] = self->m_slots[j + 1];
        self->m_slots[7].m_sid = 0;
    }
    i = 0;
    while (i < 2 && i < self->m_lineCount) {
        if (self->m_lines[i].m_1e) {
            i++;
            continue;
        }
        for (int j = i; j < 1; j++)
            self->m_lines[j] = self->m_lines[j + 1];
        self->m_lines[1].m_sid = 0;
        self->m_lineCount--;
    }
}

// @func 0x00af1e10
// m_124 = current tick of the clock at g_1524a70.field_18 +0x90.
void sub_0af1e10(Unk_181dc20* self)
{
    self->m_124 = g_1524a70.field_18->field_90.m_frame;
}

// @func 0x00af1e30
// Timed setting of m_13c: 1 for 300 (ticks [I]), priority 100, blend 1.0.
void sub_0af1e30(Unk_181dc20* self)
{
    int32_t value = 1;
    int32_t duration = 300;
    sub_0bca5c0(0xe8ac10f8, &self->m_13c, &value, 100, &duration, 1.0f);
}

// @func 0x00af1e80
void sub_0af1e80(Unk_181dc20* self)
{
    sub_0af1e90(self, sub_0bae030);
}

// @func 0x00af1e90
// Update and draw (callers sub_0003d00, sub_0af1e80).
// UNRESOLVED: the "differs" test is true when any queued id differs from any line id (the
// intent may have been "is on screen"); kept as compiled.
void sub_0af1e90(Unk_181dc20* self, Unk_SubtitleDrawFn fn)
{
    if (self->m_140 == 0 && !self->m_128)
        return;
    if (self->m_slots[0].m_sid == 0 && self->m_lineCount == 0)
        return;

    self->m_138 = 0.85f;
    self->m_138 = g_1a89630.m_languages[g_1a89630.m_current[3]].m_id == 8 ? 0.9f : 0.85f;

    Unk_1524a70_18* t = g_1524a70.field_18;
    int32_t now = t->field_90.m_frame;
    if (self->m_124 > now)
        self->m_124 = 0;
    else if (self->m_124 != 0 && now < self->m_124 + 600)
        sub_0af1ca0(self);

    float dt = t->field_90.m_deltaTime;
    if (dt == 0.0f)
        return;
    if (*(void**)((uint8_t*)&g_1524a70 + 0x98) != NULL && Unk_1524a70_98Slot08())
        dt = 0.0f;

    for (int i = 0; i < 8; i++)
        self->m_slots[i].m_08 -= dt;
    for (int i = 0; i < 2; i++) {
        self->m_lines[i].m_04 -= dt;
        self->m_lines[i].m_0c -= dt;
        self->m_lines[i].m_08 -= dt;
    }

    ScopedTempAllocator alloc("", 0, "");

    // Does the next queued text need splitting?
    bool split = false;
    if (self->m_slots[0].m_sid != 0 && self->m_slots[0].m_08 <= 0.0f) {
        char* text = sub_0af1940(self, self->m_slots[0].m_sid, self->m_slots[0].m_14 == 0);
        if (text != NULL)
            split = sub_0af2e20(self, text + self->m_slots[0].m_10) > 0;
    }

    bool differs = false;
    for (int i = 0; i < 8 && self->m_slots[i].m_sid != 0; i++)
        for (int j = 0; j < self->m_lineCount; j++)
            if (self->m_slots[i].m_sid != self->m_lines[j].m_sid)
                differs = true;

    bool force;
    if (split)
        force = true;
    else if (self->m_lineCount == 2 && self->m_slots[0].m_sid != 0 && self->m_slots[0].m_08 <= 0.0f)
        force = self->m_lines[1].m_10 >= 0.0f;
    else
        force = false;

    // Retire the first line when its time is up.
    float* pTime = differs ? &self->m_lines[0].m_0c : &self->m_lines[0].m_08;
    while (*pTime <= 0.0f && self->m_lines[0].m_sid != 0) {
        if (!force && self->m_lines[0].m_04 > 0.0f)
            break;
        self->m_lines[0] = self->m_lines[1];
        self->m_lines[1].m_sid = 0;
        self->m_lineCount--;
        force = split;
    }

    // Move due slots to free lines.
    while (self->m_slots[0].m_sid != 0 && self->m_slots[0].m_08 <= 0.0f) {
        if (self->m_lineCount > 1 || self->m_lines[self->m_lineCount].m_sid != 0)
            break;
        Unk_SubtitleSlot& s = self->m_slots[0];
        int32_t whole = s.m_14;
        bool flatten = whole == 0;
        char* text = sub_0af1940(self, s.m_sid, flatten);
        int len;
        if (text == NULL || (len = (int)strlen(text)) <= 0) {
            for (int j = 0; j < 7; j++)
                self->m_slots[j] = self->m_slots[j + 1];
            self->m_slots[7].m_sid = 0;
            break;
        }

        Unk_SubtitleLine& L = self->m_lines[self->m_lineCount];
        L.m_sid = s.m_sid;
        L.m_1e = s.m_04;
        int fit;
        int count;
        if (whole != 0) {
            L.m_14 = s.m_10;
            L.m_18 = 0;
            fit = 0;
            count = len;
        } else {
            fit = sub_0af2e20(self, text + s.m_10);
            count = len - s.m_10;
            if (fit > 0)
                count = fit;
            L.m_14 = s.m_10;
            L.m_18 = fit;
        }
        L.m_1c = s.m_18 != 0;
        L.m_1d = flatten;

        int32_t at = sub_0af1a40(self, text, '@', true, NULL);
        int32_t tagLen = 0;
        float extra = (float)sub_0af1a40(self, text, '#', false, &tagLen) / 29.97f;

        int n = self->m_lineCount;
        L.m_04 = s.m_0c;
        float time;
        if (L.m_04 <= 0.0f) {
            time = MaxF(MaxF(1.0f, extra + ((float)(len - tagLen) * 0.06f + 0.5f)), L.m_04);
            L.m_04 = time;
        } else {
            time = extra + MaxF(1.3f, L.m_04) + (float)at / -29.97f;
            if (n > 0 && L.m_14 > 0 && L.m_sid == self->m_lines[n - 1].m_sid)
                L.m_04 = self->m_lines[n - 1].m_04;
            else
                L.m_04 = time;
        }
        for (int j = 0; j < n; j++)
            if (self->m_lines[j].m_sid != L.m_sid)
                self->m_lines[j].m_04 = MaxF(0.43333334f, self->m_lines[j].m_04);

        L.m_0c = MaxF(0.3f, (float)(count - tagLen) * 0.03f);
        for (int j = 0; j < n; j++)
            L.m_0c += MaxF(0.0f, self->m_lines[j].m_0c);
        L.m_08 = (float)count / (float)len * time;
        for (int j = 0; j < n; j++)
            L.m_08 += MaxF(0.0f, self->m_lines[j].m_08);

        if (n != 0)
            L.m_10 = -35.0f + self->m_lines[n - 1].m_10;
        else
            self->m_lines[0].m_10 = 35.0f;
        self->m_lineCount = n + 1;

        if (fit != 0) {
            for (int j = fit + s.m_10; j < len; j++) {
                if (text[j] != ' ') {
                    s.m_10 = j;
                    break;
                }
            }
        } else {
            for (int j = 0; j < 7; j++)
                self->m_slots[j] = self->m_slots[j + 1];
            self->m_slots[7].m_sid = 0;
        }
    }

    // Draw the lines: each eases down to (count - 1 - i) * 35 at 150 units per second; a line
    // above 0 ends the drawing.
    float step = dt * 150.0f;
    for (int i = 0; i < self->m_lineCount; i++) {
        Unk_SubtitleLine& L = self->m_lines[i];
        float target = (float)(self->m_lineCount - 1 - i) * 35.0f;
        float y = L.m_10;
        if (target > y) {
            y = MinF(target, y + step);
            L.m_10 = y;
        }
        if (0.0f > y)
            break;

        float baseY = self->m_130;
        int32_t alpha = (int32_t)(255.0f * *(float*)(g_1a85e50 + 0xc50));
        uint32_t colour = Unk_GameIface58() ? 0xe0d8c0ffu : (0xe0d8c000u | (uint8_t)alpha);

        Unk_HudTextParams params;
        params.m_00[0] = self->m_12c;
        params.m_00[1] = 0.0f;
        params.m_94[0] = 10.0f + self->m_134;
        params.m_94[1] = 100.0f;
        params.m_20[0] = self->m_138;
        params.m_20[1] = self->m_138;
        params.m_28 = colour;
        params.m_30 = 1;
        params.m_34 = L.m_1c ^ 1;

        char buf[0x200];
        char* text = sub_0af1940(self, L.m_sid, L.m_1d);
        if (text == NULL) {
            snprintf(buf, 0x200, "*** %s ***", "");
            buf[0x1ff] = 0;
            // Original bug kept: copies into the NULL text pointer.
            strncpy(text, buf, 0x200);
        }
        float top = baseY - y;
        int len;
        if (L.m_18 > 0)
            len = L.m_18;
        else
            len = (int)strlen(text + L.m_14);
        if (len > 0x1ff)
            len = 0x1ff;
        memcpy(buf, text + L.m_14, len);
        buf[len] = 0;

        Unk_HudTextParams measure = params;
        measure.m_34 |= 4;
        sub_0bae030(&measure, buf);
        params.m_00[1] = top - measure.m_94[1];
        fn(&params, buf);
    }
}

// @func 0x00af2e20
// Number of characters of text that fit in m_134 at scale m_138: 0 when all of it fits.
// Whole words are dropped first (text up to 0x3ff bytes); with no word break, single UTF-8
// characters (continuation bytes skipped) are dropped.
int32_t sub_0af2e20(Unk_181dc20* self, const char* text)
{
    float w = (float)(uint32_t)sub_0bacdb0(1, text, self->m_138);
    if (self->m_134 >= w)
        return 0;
    char buf[0x400];
    strncpy(buf, text, 0x400);
    buf[0x3ff] = 0;
    int n = (int)strlen(buf);
    while (n > 0 && w > self->m_134) {
        while (n > 0 && buf[n - 1] != ' ')
            buf[--n] = 0;
        while (n > 0 && buf[n - 1] == ' ')
            buf[--n] = 0;
        w = (float)(uint32_t)sub_0bacdb0(1, buf, self->m_138);
    }
    if (n != 0)
        return n;

    strncpy(buf, text, 0x400);
    buf[0x3ff] = 0;
    n = (int)strlen(buf);
    w = (float)(uint32_t)sub_0bacdb0(1, buf, self->m_138);
    if (w > self->m_134) {
        int i = n - 1;
        do {
            while (buf[i] != 0 && i >= 2 && ((uint8_t)buf[i] & 0xc0) == 0x80)
                i--;
            buf[i] = 0;
            w = (float)(uint32_t)sub_0bacdb0(1, buf, self->m_138);
            n = i;
            i--;
        } while (w > self->m_134);
    }
    return n;
}

// @func 0x00af3030
// Words in text (spaces + 1); 8 for NULL (no callers).
int32_t sub_0af3030(Unk_181dc20* self, const char* text)
{
    (void)self;
    if (text == NULL)
        return 8;
    int32_t n = 1;
    char c;
    while ((c = *text) != 0) {
        text++;
        if (c == ' ')
            n++;
    }
    return n;
}
