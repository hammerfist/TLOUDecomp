// Reconstruction of TU 1396 (0xbf7220..0xbf7681, 8 functions).
// No source-path string; module ndlib/util by position (neighbour interpolation).
//
// A float-history screen plot (Unk_0bf7400, unk/ndlib-util.h): constructor, relocation
// fix-up, unlink, frame stamp, push sample.  Used only by TU 992 (QuickPlotProcess,
// named by its type record); the plot class itself has no name evidence.

#include <stdint.h>
#include <stddef.h>

#include "unk/nd-tu-statics.h"
#include "unk/ndlib-util.h"
#include "unk/startup.h"

Unk_0bf7400 *g_1a8b030;

// "Current frame number" read inlined twice below: from the job's frame parameters when
// running inside a job whose descriptor byte +0x38 is negative, otherwise from the main
// frame block (g_1524a70 +0x18 -> +0x58).  INFERRED: an inline helper of another header.
static inline uint32_t CurrentFrameNumber(void)
{
    Unk_c6acc0_out info;
    const uint32_t *p;
    const bool isRender = sub_0c6acc0(&info) ? info.field_38 < 0 : false;
    if (isRender)
        p = (const uint32_t *)(sub_09b1f00() + 0x18);
    else
        p = (const uint32_t *)(*(uint8_t **)((uint8_t *)&g_1524a70 + 0x18) + 0x58);
    return *p;
}

// @func 0x00bf7220 sym=_ZL11sub_0bf7220PcmPKcz

// @func 0x00bf72e0 sym=_ZL11sub_0bf72e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bf7220, sub_0bf72e0)

// @func 0x00bf7400
// Constructor: copies the descriptor, links the plot at the list head, sets up the
// screen rectangle (x, y, x + w, y + h; relative to the screen origin) and the 300-entry
// inline sample ring.
void sub_0bf7400(Unk_0bf7400 *self, const char *label, int32_t a, const Unk_0bf7400_Desc *desc,
                 float x, float y, float w, float h)
{
    self->field_00 = a;
    self->desc = *desc;
    self->next = g_1a8b030;
    self->frame = 0xc0000000u;
    self->rect.flag_00 = 0;
    self->rect.rect[0] = 0.0f;
    self->rect.rect[1] = 0.0f;
    self->rect.rect[2] = 1.0f;
    self->rect.rect[3] = 1.0f;
    self->rect.value_18 = 1.0f;
    for (int i = 0; i < 0x80; ++i)
        self->rect.label[i] = 0;
    self->rect.value_04 = -1.0f;
    self->rect.flag_01 = 1;
    self->field_d0 = 0;
    self->writeIndex = 0;
    self->count = 0;
    self->samples = self->inlineSamples;
    self->capacity = 300;
    sub_0c02f30(&self->rect, label);
    self->rect.flag_01 = 0;
    sub_0c02ef0(&self->rect, false, x, y, x + w, y + h);
    self->rect.value_04 = 1.0f;
    g_1a8b030 = self;
}

// @func 0x00bf7510
// Memory relocation: every pointer (the sample pointer and each list link) that points
// into [lo, hi) is moved by `delta`.
void sub_0bf7510(Unk_0bf7400 *self, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t s = (uintptr_t)self->samples;
    if (s < hi && s >= lo && s != 0)
        self->samples = (float *)(s + delta);

    Unk_0bf7400 **link = &g_1a8b030;
    for (Unk_0bf7400 *p = *link; p != NULL; link = &p->next, p = p->next) {
        char *q = (char *)p;
        if (q < (char *)hi && q >= (char *)lo && q)
            *link = (Unk_0bf7400 *)(q + delta);
    }
}

// @func 0x00bf7570
// Removes the plot from the list (called by both QuickPlotProcess destructors).
void sub_0bf7570(Unk_0bf7400 *self)
{
    Unk_0bf7400 **link = &g_1a8b030;
    Unk_0bf7400 *p = *link;
    while (p != NULL) {
        if (p == self) {
            *link = self->next;
            p = *link;
        } else {
            link = &p->next;
            p = p->next;
        }
    }
}

// @func 0x00bf75a0
// Stamps the plot with the current frame number (no callers).
void sub_0bf75a0(Unk_0bf7400 *self)
{
    self->frame = CurrentFrameNumber();
}

// @func 0x00bf75f0
// Stamps the frame and pushes a sample into the ring (no callers).
void sub_0bf75f0(Unk_0bf7400 *self, float value)
{
    self->frame = CurrentFrameNumber();
    int32_t idx = self->writeIndex;
    self->count++;
    int32_t next = idx + 1;
    self->writeIndex = (next == self->capacity) ? 0 : next;
    self->samples[idx] = value;
}

// @func 0x00bf7680
// Empty function (no callers, not in .ctors).  UNRESOLVED: identity.
void sub_0bf7680(void)
{
}
