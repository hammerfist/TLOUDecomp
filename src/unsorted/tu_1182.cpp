// tu_1182.cpp
//
// TU 1182 (no source path), 12 functions, 0x00a504d0 .. 0x00a50a40.
// Reconstructed by recon-io.  Placed between loadingheap.cpp (1181) and
// package-mgr.cpp (1183); INFERRED to be an ndlib/io debug display.
//
// What it is: a debug widget (vtable 0x14ec488, class Unk_PackageBar_14ec488 in
// unk/ndlib-io.h Section D.6) that draws one horizontal bar split into
// coloured segments, one per package in or past kPackageStatusLoadingPages,
// sized by that package's memory (field_240 - field_1f8 in KiB + field_218).
// The package manager's per-package callback (data-loading.cpp sub_07a5170)
// adds packages through sub_0a50990 while collection is enabled
// (sub_0a506b0 / sub_0a506d0, a nesting count).  The widget's base class
// (TUs 717 / 753 / 1285) is not reconstructed.  No string names anything here.
#include "unk/nd-tu-statics.h"
#include "unk/startup.h"       // g_1524a70
#include "unk/ndlib-io.h"

// @func 0x00a504d0 sym=_ZL11sub_0a504d0PcmPKcz
// @func 0x00a50590 sym=_ZL11sub_0a50590PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a504d0, sub_0a50590)

static_assert(sizeof(Unk_PackageBar_14ec488) == 0xb10, "widget is 0xb10 bytes");

// load-registry.cpp (TU 771) types and function, declared there file-locally;
// repeated here with the identical layout (UNRESOLVED: no shared header yet).
struct Unk_LoadRegistry;
struct Unk_NameSet
{
    const char *m_names[0x80];   // +0x000
    int32_t     m_count;         // +0x400
    uint32_t    pad_404;
    uint64_t    m_bits[2];       // +0x408
};
void sub_0793270(Unk_LoadRegistry *r, Unk_NameSet *pOut, bool b);

// Segment colours: eight from .rodata 0x1162e80, the ninth stored separately.
static const uint32_t g_1162e80[8] = { 0xff8080ff, 0xff80ff80, 0xffff8080, 0xff80c0ff,
                                       0xffc080ff, 0xffc0ff80, 0xffff80c0, 0xff80ffc0 };

// @func 0x00a506b0
void Unk_PackageBar_14ec488::sub_0a506b0()
{
    if (field_b0c++ == 0)
        field_b08 = 0;
}

// @func 0x00a506d0
void Unk_PackageBar_14ec488::sub_0a506d0()
{
    field_b0c = 0;
}

// @func 0x00a506e0
// One segment from `start` to `end` (fractions of the width), full height.
// The rectangle is passed by value (the caller copies it).
void Unk_PackageBar_14ec488::sub_0a506e0(Unk_WindowContext *ctx, Unk_Rect_14d7f10 rect, uint32_t color,
                                         float start, float end) const
{
    float width = (float)(uint32_t)(rect.field_14 - rect.field_10);
    sub_0aefa80(&rect, ctx, color, width * start, 0.0f, width * end,
                (float)(uint32_t)(rect.field_0c - rect.field_08));
}

// @func 0x00a50710
// Slot +0x48: draw.  The name set filled by sub_0793270 is not used afterwards
// (as compiled).
void Unk_PackageBar_14ec488::vf_48(Unk_WindowContext *ctx)
{
    sub_0aefef0(this, ctx, 0, 0xffffffff, 0xff000000);
    Unk_Rect_14d7f10 rect = vf_00();
    sub_0aef970(&rect, 0, 4);
    sub_0aef970(&rect, 1, 4);
    sub_0aef970(&rect, 2, 4);
    sub_0aef970(&rect, 3, 4);

    float total = 0.0f;
    for (uint64_t i = 0; i < field_b08; i++) {
        const Unk_Package *p = field_018[i];
        if (p->m_status >= kPackageStatusLoadingPages)
            total += (float)(p->field_240 / 1024 + p->field_230);
    }

    Unk_NameSet names;
    names.m_count = 0;
    names.m_bits[0] = 0;
    names.m_bits[1] = 0;
    // The registry pointer is the qword at g_1524a70+0x40 (inside pad_30 of Unk_1524a70).
    sub_0793270(*(Unk_LoadRegistry *const *)((const uint8_t *)&g_1524a70 + 0x40), &names, true);

    uint32_t colors[9];
    for (int32_t c = 0; c < 8; c++)
        colors[c] = g_1162e80[c];
    colors[8] = 0xffffc080;

    if (field_b08 == 0)
        return;
    float denom = total + 0.0f;   // INFERRED: an addend that is 0.0f in this build (.rodata 0x1162ea0)
    float start = 0.0f;
    uint32_t colorIndex = 0;
    for (uint32_t i = 0; i < field_b08; i++) {
        const Unk_Package *p = field_018[i];
        if (p->m_status < kPackageStatusLoadingPages || p->field_218 <= 0)
            continue;
        float end = start + (float)((p->field_240 - p->field_1f8) / 1024 + p->field_218) / denom;
        sub_0a506e0(ctx, rect, colors[colorIndex], start, end);
        colorIndex = (colorIndex + 1) % 9;
        start = end;
    }
}

// @func 0x00a50990
// Add a package while collecting (at most kMaxPackages).
void Unk_PackageBar_14ec488::sub_0a50990(Unk_Package *pPackage)
{
    if (field_b0c != 0 && field_b08 < kMaxPackages)
        field_018[field_b08++] = pPackage;
}

// @func 0x00a509c0
// Slot +0x50: take a 0x1c-high strip from side 1 of the parent rectangle.
void Unk_PackageBar_14ec488::vf_50(Unk_Rect_14d7f10 *pParent)
{
    Unk_Rect_14d7f10 rect = sub_0aef970(pParent, 1, 0x1c);
    vf_08(rect);
}

// @func 0x00a50a10
// Slot +0x10: collecting.
bool Unk_PackageBar_14ec488::vf_10()
{
    return field_b0c != 0;
}

// @func 0x00a50a20
void Unk_PackageBar_14ec488::vf_18()
{
}

// @func 0x00a50a30
void Unk_PackageBar_14ec488::vf_28()
{
}

// @func 0x00a50a40
void Unk_PackageBar_14ec488::vf_30()
{
}
