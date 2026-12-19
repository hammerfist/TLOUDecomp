// TU 1276 (0xae1d80..0xae2c4c, 22 functions; all 22 here).  No source-path string is attributed
// to this TU.  Reconstruction by render-48.
//
// Debug-menu item code used by the render menus:
//   - value handlers for int / bool / float items (sub_0ae1f60, sub_0ae1fe0, sub_0ae2050): message
//     7 saves the value to the config text (g_172e1b0), 6 loads it from the config entry
//     (g_172e3b8), 4 sets it (guarded per handler).  The fog menu of dmenu-render.cpp uses the
//     bool and float ones.
//   - the "Lock Fog To Sky To Sun" item class (vtable 0x14f03c8): drawn greyed unless the int at
//     +0xa0 (two-colour fog) is set (sub_0ae20e0).
//   - a float item class (vtable 0x14f0468) whose draw (sub_0ae2160) also serves dmenu-render.cpp's
//     three classes: name, separator, then the value right-aligned in the parent menu.
//   - the LUT file chooser (vtable 0x14f0328, 0x4b0 bytes): a submenu item that, when opened,
//     lists the '.png' files and subdirectories of its directory below the LUT root; picking a
//     file (class 0x14f0508) stores its LUT id at target +4.
// The C++ classes are UNRESOLVED (their constructors are inlined); as in dmenu-render.cpp the
// virtual slots are written as free functions on the item and vtables are stored by hand.
// Item fields used (offsets [V], roles [I]): +0x28 name, +0x30 parent, +0x44 / +0x46 width /
// height (16-bit), +0x50 value pointer, +0x58 / +0x5c / +0x60 colours (normal / selected /
// value), +0x90 value format, +0x98 bool value or submenu, +0xa0 class data.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "unk/nd-tu-statics.h"
#include "unk/level.h"
#include "unk/dmenu.h"        // g_172e1b0, g_172e3b8
#include "unk/text.h"         // sub_0be7470 ..
#include "unk/ndlib-io.h"     // g_1743038, Unk_DirEntry, sub_037d320
#include "unk/movie.h"        // sub_0bacdb0, g_1a7bc10, sub_0ba5500
#include "unk/render.h"

// @func 0x00ae1d80 sym=_ZL11sub_0ae1d80PcmPKcz
// @func 0x00ae1e40 sym=_ZL11sub_0ae1e40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ae1d80, sub_0ae1e40)

// .data of this TU [V 0xae29e1, 0xae2636].
static const char* s_15260c8 = "<default>";
static const char* s_15260d0 = ".png";

static const uint32_t kGrey = 0xf0323232;   // colour of disabled items [V]

#define DMI_FIELD(it, type, off) (*(type*)((uint8_t*)(it) + (off)))

// Virtual slot +0x78 of an item (true: the item is disabled [I]).
static inline bool Dmi_Disabled(Unk_DMenuItem* it)
{
    return (*(bool (**)(Unk_DMenuItem*))(DMI_FIELD(it, uint8_t*, 0) + 0x78))(it);
}

// @func 0x00ae1f60
// Int item handler.  Message 4 stores `value` only while g_181a770 +0xc is -1 and the 16-bit
// field +0x10 is 0 (tested as <= 0xff with a zero low byte [V 0xae1f87]; roles UNRESOLVED).
// No reference found in the database.
int32_t sub_0ae1f60(Unk_DMenuItem* it, int32_t msg, int32_t value)
{
    int32_t* p = (int32_t*)it->m_data;
    if (msg == 4) {
        if (*(const int32_t*)(g_181a770 + 0xc) == -1) {
            const uint16_t w = *(const uint16_t*)(g_181a770 + 0x10);
            if (w <= 0xff && (uint8_t)w == 0)
                *p = value;
        }
    } else if (msg == 6) {
        Unk_ParserNode* pNode = g_172e3b8;
        if (sub_0be7470(pNode))
            *p = (int32_t)sub_0be7bb0(pNode);
    } else if (msg == 7) {
        sub_0a28a30(&g_172e1b0, (int64_t)*p);
    }
    return *p;
}

// @func 0x00ae1fe0
// Bool item handler of "Lock Fog To Sky To Sun" (dmenu-render.cpp's fog menu): message 4 toggles
// the byte only while the int at +0xa0 (two-colour fog) is 1.
bool sub_0ae1fe0(Unk_DMenuItem* it, int32_t msg)
{
    bool* p = (bool*)it->m_data;   // a bool: returned with a plain byte load (0xae2040)
    if (msg == 4) {
        if (*DMI_FIELD(it, const int32_t*, 0xa0) == 1)
            *p ^= 1;
    } else if (msg == 6) {
        Unk_ParserNode* pNode = g_172e3b8;
        if (sub_0be7470(pNode))
            *p = sub_0be7bb0(pNode) != 0;
    } else if (msg == 7) {
        sub_0a28a30(&g_172e1b0, *p);
    }
    return *p;
}

// @func 0x00ae2050
// Float item handler of the fog colour items: message 4 stores `value` unless slot +0x78 says the
// item is disabled.
float sub_0ae2050(Unk_DMenuItem* it, int32_t msg, float value)
{
    float* p = (float*)it->m_data;
    if (msg == 4) {
        if (!Dmi_Disabled(it))
            *p = value;
    } else if (msg == 6) {
        Unk_ParserNode* pNode = g_172e3b8;
        if (sub_0be7a40(pNode))
            *p = (float)sub_0be7d00(pNode);
    } else if (msg == 7) {
        sub_0a28840(&g_172e1b0, (double)*p);
    }
    return *p;
}

// @func 0x00ae20e0
// Slot +0x60 (draw) of class 0x14f03c8: the name, greyed unless the int at +0xa0 is set, else in
// the on (+0x5c) / off (+0x58) colour of the bool value.  x / y are converted as unsigned [V].
void sub_0ae20e0(Unk_DMenuItem* it, void* pCtx, uint32_t x, uint32_t y, void* unused, uint32_t selected)
{
    (void)unused;
    const float fx = (float)(x + 12);
    const float fy = (float)y;
    uint32_t color = kGrey;
    if (*DMI_FIELD(it, const int32_t*, 0xa0) != 0) {
        if (DMI_FIELD(it, uint8_t, 0x98))
            color = DMI_FIELD(it, uint32_t, 0x5c);
        else
            color = DMI_FIELD(it, uint32_t, 0x58);
    }
    sub_0a287b0(pCtx, color, selected != 0, sub_0a28cd0(it), fx, fy);
}

// @func 0x00ae2160
// Slot +0x60 (draw) of class 0x14f0468 and of dmenu-render.cpp's classes 0x14e6c40 / 0x14e6ce0 /
// 0x14e6d80: refresh (message 3), then name and separator in the normal / selected colour, the
// value (format +0x90, float +0xa0) right-aligned 0x20 before the parent's right edge in the value
// / selected colour; everything grey while slot +0x78 says disabled.
void sub_0ae2160(Unk_DMenuItem* it, void* pCtx, int32_t x, int32_t y)
{
    (*(void (**)(Unk_DMenuItem*, int32_t))(DMI_FIELD(it, uint8_t*, 0) + 0x18))(it, 3);
    x += 12;
    const Unk_DMenuItem* pSel = DMI_FIELD(sub_0a28d60(it), Unk_DMenuItem*, 0xb0);
    const float fx = (float)x;
    const float fy = (float)y;
    const bool isSel = pSel != NULL && pSel == it;
    const char* name = DMI_FIELD(it, const char*, 0x28);

    uint32_t color = kGrey;
    if (!Dmi_Disabled(it))
        color = isSel ? DMI_FIELD(it, uint32_t, 0x5c) : DMI_FIELD(it, uint32_t, 0x58);
    sub_0a28780(pCtx, color, name, fx, fy);
    const float sepX = (float)(sub_0bacdb0(0, name, 1.0f) + x);
    color = kGrey;
    if (!Dmi_Disabled(it))
        color = isSel ? DMI_FIELD(it, uint32_t, 0x5c) : DMI_FIELD(it, uint32_t, 0x58);
    sub_0a28780(pCtx, color, g_15250f0, sepX, fy);
    sub_0bacdb0(0, g_15250f0, 1.0f);   // result unused [V 0xae2288]

    char text[0x100];
    snprintf(text, 0x100, DMI_FIELD(it, const char*, 0x90), (double)DMI_FIELD(it, float, 0xa0));
    const uint8_t* pParent = DMI_FIELD(it, const uint8_t*, 0x30);
    const int32_t left = *(const int16_t*)(pParent + 0x40);
    const int32_t width = *(const uint16_t*)(pParent + 0x44);
    const float valueX = (float)(left + width - 0x20 - sub_0bacdb0(0, text, 1.0f));
    color = kGrey;
    if (!Dmi_Disabled(it))
        color = isSel ? DMI_FIELD(it, uint32_t, 0x5c) : DMI_FIELD(it, uint32_t, 0x60);
    sub_0a28780(pCtx, color, text, valueX, fy);
}

// LUT chooser item (class 0x14f0328, 0x4b0 bytes) [V 0xae2774..0xae279a].
struct Unk_LutChooserItem
{
    uint8_t  base[0xa0];       // submenu item (sub_0a2cdc0)
    char     m_subDir[0x400];  // +0x0a0 directory below the LUT root ("" = the root)
    uint8_t* m_pTarget;        // +0x4a0 receives the chosen id at +4
    bool     m_showValue;      // +0x4a8 draw the chosen file name
    bool     m_withDefault;    // +0x4a9 list "<use default>" first
};

// LUT file entry (class 0x14f0508, 0xb0 bytes; function item sub_0a2c830) [V 0xae2402..0xae240c].
static inline Unk_DMenuItem* Lut_NewFileItem(const char* name, uint8_t* pTarget, uint32_t id);
bool sub_0ae2370(Unk_DMenuItem* it);
char* sub_0ae27b0(char* buf, const char* fmt, ...);

// @func 0x00ae2350
// Callback of the chooser's submenu item: message 4 (open) refills the list.  Returns true.
bool sub_0ae2350(Unk_DMenuItem* it, int32_t msg)
{
    if (msg == 4)
        sub_0ae2370(it);
    return true;
}

// @func 0x00ae2370
// Refills the chooser's menu: clears it, adds "<use default>" (id 0) when m_withDefault, then
// lists its directory: subdirectories become nested choosers ("\<name>...", new "Choose Lut File"
// menu), '.png' files known to the LUT table manager become entries with their id.  Returns true.
// ORIGINAL BUG (kept): the nested chooser's directory is copied with sub_037d320(dst, path), i.e.
// the path is used as a format string [V 0xae25ee, also 0xae2787].
bool sub_0ae2370(Unk_DMenuItem* it)
{
    Unk_LutChooserItem* self = (Unk_LutChooserItem*)it;
    Unk_AllocContext ctx;
    ctx.field_00 = 10;
    PushAllocator(&ctx, "", 0, "");
    Unk_DMenu* pMenu = it->m_pSubMenu;
    sub_0a2da80(pMenu);
    if (self->m_withDefault)
        sub_0a2db80(pMenu, Lut_NewFileItem("<use default>", self->m_pTarget, 0));

    char path[0x400];
    sub_037d320(path, "%s/%s", g_1961b70->m_basePath, self->m_subDir);
    int32_t dh;
    g_1743038.OpenDirectorySync(path, &dh);
    const Unk_DcHashTable* pTable = sub_0b1fe90(g_1961b70);
    Unk_DirEntry entry;
    while (g_1524a70.field_28->sub_0a484d0(dh, &entry) <= 0) {
        const char* name = &entry.name[entry.field_0c];
        char rel[0x400];
        rel[0] = 0;
        if (self->m_subDir[0])
            sub_0ae27b0(rel, "%s/%s", self->m_subDir, name);
        else
            sub_0ae27b0(rel, "%s", name);
        char full[0x400];
        sub_037d320(full, "%s/%s", g_1961b70->m_basePath, rel);
        if (g_1524a70.field_28->sub_0a48690(full)) {
            Unk_LutChooserItem* pSub = (Unk_LutChooserItem*)::operator new(0x4b0);
            char label[0x80];
            sub_01316e0(label, "\\%s...", name);
            Unk_DMenu* pSubMenu = (Unk_DMenu*)::operator new(0xb0);
            sub_0a2d900(pSubMenu, "Choose Lut File", 0, 0);
            uint8_t* pTarget = self->m_pTarget;
            sub_0a2cdc0((Unk_DMenuItem*)pSub, label, pSubMenu, sub_0ae2350, 0);
            *(const uint8_t**)pSub = vt_14f0328 + 0x10;
            sub_037d320(pSub->m_subDir, rel);
            pSub->m_pTarget = pTarget;
            pSub->m_showValue = false;
            pSub->m_withDefault = false;
            sub_0a2db80(pMenu, (Unk_DMenuItem*)pSub);
        } else {
            const char* ext = strrchr(rel, '.');
            if (ext && strcasecmp(ext, s_15260d0) == 0) {
                const uint32_t id = sub_0b1fed0(g_1961b70, pTable, rel);
                if (id)
                    sub_0a2db80(pMenu, Lut_NewFileItem(name, self->m_pTarget, id));
            }
        }
    }
    g_1743038.sub_0a48470(dh);
    PopAllocator();
    return true;
}

// @func 0x00ae2740
// Out-of-line constructor of the LUT chooser (see sub_0ae2370 for the inlined copy and its
// format-string bug).
void sub_0ae2740(Unk_DMenuItem* it, const char* name, Unk_DMenu* pMenu, void* pTarget, const char* subDir,
                 bool showValue, bool withDefault)
{
    Unk_LutChooserItem* self = (Unk_LutChooserItem*)it;
    sub_0a2cdc0(it, name, pMenu, sub_0ae2350, 0);
    *(const uint8_t**)it = vt_14f0328 + 0x10;
    sub_037d320(self->m_subDir, subDir);
    self->m_pTarget = (uint8_t*)pTarget;
    self->m_showValue = showValue;
    self->m_withDefault = withDefault;
}

// @func 0x00ae27b0
// Appends printf-style text to buf (at most 0x400 bytes in all); returns buf.
char* sub_0ae27b0(char* buf, const char* fmt, ...)
{
    const size_t len = strlen(buf);
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf + len, 0x400 - len, fmt, ap);
    va_end(ap);
    return buf;
}

// Name of the chosen LUT after its last '/', "<default>" when it has none; NULL when the name
// has no '/' (nothing is drawn then) [V 0xae2962..0xae29c3, 0xae2ae2..0xae2b35].
static inline const char* Lut_ChosenName(const Unk_LutChooserItem* self)
{
    const char* s = sub_0b1fea0(g_1961b70, sub_0b1fe90(g_1961b70), *(const uint32_t*)(self->m_pTarget + 4));
    if (s == NULL || *s == 0)
        return s_15260c8;
    const char* slash = strrchr(s, '/');
    return slash ? slash + 1 : NULL;
}

// @func 0x00ae2870
// Slot +0x60 (draw) of the chooser: name and separator in the normal / selected colour, then
// (with m_showValue and a target) the chosen file name in the value / selected colour.
void sub_0ae2870(Unk_DMenuItem* it, void* pCtx, int32_t x, int32_t y, void* unused, uint32_t selected)
{
    (void)unused;
    const Unk_LutChooserItem* self = (const Unk_LutChooserItem*)it;
    const uint32_t style = selected != 0;
    const Unk_DMenuItem* pSel = DMI_FIELD(sub_0a28d60(it), Unk_DMenuItem*, 0xb0);
    const bool isSel = pSel != NULL && pSel == it;
    const uint32_t* pColor = isSel ? &DMI_FIELD(it, uint32_t, 0x5c) : &DMI_FIELD(it, uint32_t, 0x58);
    const float fy = (float)y;
    const char* name = DMI_FIELD(it, const char*, 0x28);
    sub_0a287b0(pCtx, *pColor, style, name, (float)(x + 12), fy);
    const int32_t sepX = sub_0bacdb0(style, name, 1.0f) + x + 12;
    sub_0a287b0(pCtx, *pColor, style, g_15250f0, (float)sepX, fy);
    const int32_t sepW = sub_0bacdb0(style, g_15250f0, 1.0f);
    if (!self->m_showValue || self->m_pTarget == NULL)
        return;
    const char* chosen = Lut_ChosenName(self);
    if (chosen == NULL)
        return;
    const uint32_t color = isSel ? DMI_FIELD(it, uint32_t, 0x5c) : DMI_FIELD(it, uint32_t, 0x60);
    sub_0a287b0(pCtx, color, style, chosen, (float)(sepW + sepX), fy);
}

// @func 0x00ae2a20
// Slot +0x10 of the chooser: its size.  Width = name + separator (+ the chosen file name with
// m_showValue and a target) + 0x2c; height from the metrics of font g_1a7bc10[bold] (created on
// first use, allocator context 0x13), as nd-message-manager.cpp does.
void sub_0ae2a20(Unk_DMenuItem* it, int32_t bold)
{
    const Unk_LutChooserItem* self = (const Unk_LutChooserItem*)it;
    const uint32_t b = bold != 0;
    const int32_t nameW = sub_0bacdb0(b, DMI_FIELD(it, const char*, 0x28), 1.0f);
    if (!g_1a7bc10[b]) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x13;
        PushAllocator(&ctx, "", 0, "");
        void* pFont = ::operator new(0x30);
        sub_0ba5500(pFont);
        g_1a7bc10[b] = pFont;
        PopAllocator();
    }
    const uint32_t metrics = *(const uint32_t*)((const uint8_t*)g_1a7bc10[b] + 0x1c);
    const uint32_t height = (metrics >> 16) + metrics;
    int32_t width = sub_0bacdb0(b, g_15250f0, 1.0f) + nameW;
    if (self->m_showValue && self->m_pTarget != NULL) {
        const char* chosen = Lut_ChosenName(self);
        if (chosen != NULL)
            width += sub_0bacdb0(b, chosen, 1.0f);
    }
    DMI_FIELD(it, uint16_t, 0x44) = (uint16_t)(width + 0x2c);
    DMI_FIELD(it, uint16_t, 0x46) = (uint16_t)height;
}

// @func 0x00ae2b70
// D1 of class 0x14f03c8 (base item destructor).
void sub_0ae2b70(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
}

// @func 0x00ae2b80
// D0 of class 0x14f03c8.
void sub_0ae2b80(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
    ::operator delete(it);
}

// @func 0x00ae2ba0
// D1 of class 0x14f0468.
void sub_0ae2ba0(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
}

// @func 0x00ae2bb0
// D0 of class 0x14f0468.
void sub_0ae2bb0(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
    ::operator delete(it);
}

// @func 0x00ae2bd0
// D1 of the chooser class 0x14f0328 (submenu item destructor).
void sub_0ae2bd0(Unk_DMenuItem* it)
{
    sub_0a2ce30(it);
}

// @func 0x00ae2be0
// D0 of the chooser class 0x14f0328.
void sub_0ae2be0(Unk_DMenuItem* it)
{
    sub_0a2ce30(it);
    ::operator delete(it);
}

// @func 0x00ae2c00
// Callback of a LUT file entry: message 4 stores its id (+0xa8) at target (+0xa0) +4.  Returns
// true.
bool sub_0ae2c00(Unk_DMenuItem* it, int32_t msg)
{
    if (msg == 4) {
        // Q14: the target pointer is loaded before the id (0xae2c05).
        uint8_t* target = DMI_FIELD(it, uint8_t*, 0xa0);
        *(uint32_t*)(target + 4) = DMI_FIELD(it, uint32_t, 0xa8);
    }
    return true;
}

// @func 0x00ae2c20
// D1 of the file entry class 0x14f0508.
void sub_0ae2c20(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
}

// @func 0x00ae2c30
// D0 of the file entry class 0x14f0508.
void sub_0ae2c30(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
    ::operator delete(it);
}

static inline Unk_DMenuItem* Lut_NewFileItem(const char* name, uint8_t* pTarget, uint32_t id)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xb0);
    sub_0a2c830(it, name, sub_0ae2c00, 0, 0);
    *(const uint8_t**)it = vt_14f0508 + 0x10;
    DMI_FIELD(it, uint8_t*, 0xa0) = pTarget;
    DMI_FIELD(it, uint32_t, 0xa8) = id;
    return it;
}
