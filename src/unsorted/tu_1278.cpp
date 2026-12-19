// Reconstruction of TU 1278 (0xae50d0..0xaeac2e, 7 functions): post-processing mode helpers and
// the render-options debug menu.
// Reconstruction by render-1 (7 of 7 functions).
//
// Path UNRESOLVED.  The TU has no path string.  It sits between
// ndlib/render/dev/menu-selectgeo.cpp (TU 1277) and ndlib/render/dev/render-options.cpp
// (TU 1279); db/curated/tu_modules.csv gives ndlib/render/dev (neighbour interpolation).  The
// file name stays tu_1278.cpp (src/unsorted/AGENTS.md).
//
// sub_0ae5380 (22958 bytes) is the menu builder (caller sub_08b4ac0); its items were transcribed
// with a register-tracking pass over the disassembly and checked by hand at the irregular spots
// (the g_181a770 +0x214 branch, the LUT chooser).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/level.h"     // sub_0a28840
#include "unk/dmenu.h"     // Unk_DMenuItem, g_172e1b0, g_172e3b8
#include "unk/text.h"      // sub_0be7a40, sub_0be7d00
#include "unk/camera.h"    // g_181a770
#include "unk/render.h"    // sub_0ae52d0, sub_0b3a670

// @func 0x00ae50d0 sym=_ZL11sub_0ae50d0PcmPKcz
// @func 0x00ae5190 sym=_ZL11sub_0ae5190PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ae50d0, sub_0ae5190)

// @func 0x00ae52b0
// Initialises a 16-byte record to (5, 0, 0, 0) [V].  No caller; type UNRESOLVED.
void sub_0ae52b0(int32_t* p)
{
    p[0] = 5;
    p[3] = 0;
    // Q14: the middle two words are cleared as one 8-byte block (a single qword store at +4).
    __builtin_memset(&p[1], 0, 8);
}

// @func 0x00ae52d0
// The pass mask of the post mode stored in the first dword of p (0 outside 1..6).  Callers
// sub_0a86f60 and sub_0a8ecb0 (render-mgr.cpp, with g_15260e8).
uint32_t sub_0ae52d0(const uint8_t* p)
{
    // The table at rodata 0x1171350 (1, 2, 4, 3, 7, 0x40) is the switch's lookup table: the
    // index is the signed mode minus 1 (dec; cmp 5; ja; cdqe) [V].
    switch (*(const int32_t*)p) {
    case 1: return 1;
    case 2: return 2;
    case 3: return 4;
    case 4: return 3;
    case 5: return 7;
    case 6: return 0x40;
    default: return 0;
    }
}

// @func 0x00ae52f0
// Empty [V]; caller sub_006f050.  Arguments UNRESOLVED.
void sub_0ae52f0(void)
{
}

// @func 0x00ae5300
// Float item handler of the brightness item [I]: 7 writes the value text, 6 reads it from the
// config entry being loaded, 4 stores `value`; after 6 (read or not) and 4 the display gamma is
// set from settings g_181a770 +0x3fc [V].  Registered by sub_0ae5380.
float sub_0ae5300(Unk_DMenuItem* it, int32_t msg, float value)
{
    float* p = (float*)it->m_data;
    // Q14: tests written in the reverse of the compare order in the image.
    if (msg == 4)
    {
        *p = value;
        sub_0b3a670(*(const float*)(g_181a770 + 0x3fc));
    }
    else if (msg == 6)
    {
        Unk_ParserNode* pNode = g_172e3b8;
        if (sub_0be7a40(pNode))
            *p = (float)sub_0be7d00(pNode);
        sub_0b3a670(*(const float*)(g_181a770 + 0x3fc));
    }
    else if (msg == 7)
    {
        sub_0a28840(&g_172e1b0, (double)*p);
    }
    return *p;
}

// {name, value} entry of the enum item tables [V 16-byte stride, 0x181a610..0x181a710].  The
// tables are function-local statics initialised under a guard [V __cxa_guard_acquire at
// 0xae53b0, 0xae549b, 0xae553a, 0xae93af, 0xae9cd4]; the constructor gives them dynamic
// initialisation.  INFERRED: the source form (a constructor) of the entry.
struct T1278_EnumEntry
{
    const char* m_name;
    int32_t     m_value;
    T1278_EnumEntry(const char* name, int32_t value) : m_name(name), m_value(value) {}
};

// INFERRED: the item helpers below are a reading aid; the original has every item inline in
// sub_0ae5380 (operator new, constructor, then sub_0a2dcc0 by the caller) [V].
static inline __attribute__((always_inline)) Unk_DMenu* T1278_Menu(const char* name)
{
    Unk_DMenu* m = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(m, name, 0, 0);
    return m;
}

static inline __attribute__((always_inline)) Unk_DMenuItem* T1278_Float(const char* name, float* p, float lo,
                                                                     float hi, float step, float fine)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    Unk_DMenuFloatPair range = { lo, hi };
    Unk_DMenuFloatPair steps = { step, fine };
    sub_0a2ba30(it, name, p, &range, &steps);
    return it;
}

static inline __attribute__((always_inline)) Unk_DMenuItem* T1278_Int(const char* name, I32* p, I32 lo, I32 hi,
                                                                   I32 step, I32 fine)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    Unk_DMenuIntPair range = { lo, hi };
    Unk_DMenuIntPair steps = { step, fine };
    sub_0a2aed0(it, name, p, &range, &steps);
    return it;
}

static inline __attribute__((always_inline)) Unk_DMenuItem* T1278_Bool(const char* name, bool* p)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(it, name, p);
    return it;
}

static inline __attribute__((always_inline)) Unk_DMenuItem* T1278_BoolCb(const char* name, Unk_DMenuCallback cb,
                                                                      U64 data)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, name, cb, data, 0);
    return it;
}

static inline __attribute__((always_inline)) Unk_DMenuItem* T1278_Enum(const char* name,
                                                                    const T1278_EnumEntry* pEntries, U64 data)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc0);
    sub_0a29d30(it, name, pEntries, (Unk_DMenuCallback)sub_0a29e90, data, 0, 0);
    return it;
}

static inline __attribute__((always_inline)) Unk_DMenuItem* T1278_Separator()
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0x90);
    sub_0a29510(it);
    return it;
}

static inline __attribute__((always_inline)) Unk_DMenuItem* T1278_SubMenuItem(const char* name, Unk_DMenu* pSub)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, name, pSub, 0, 0);
    return it;
}

// @func 0x00ae5380
// Builds the post-processing debug menu and appends it to pParent as "Post Processing..." [V].
// Caller sub_08b4ac0.  Submenus, in order: HDR Tonemapping (with Tonemapping), Depth Of Field,
// Motion Blur, then Post Processing holding Bloom, Tint, FXAA, LUT, Film Grain, Volumetric
// Flare, Vignette, Color Blend and Under Water Fog.  The value pointers address the settings
// block g_181a770, the post settings g_1a88070 and g_15260e8 [V].  The Bloom menu has two item
// sets chosen by g_181a770[0x214] [V 0xae79fe]; the last item of each set shares one call
// (0xae7f8b) in the original.  Ranges and steps are the {lo, hi} / {step, fine} pairs passed by
// address [V].  Item sizes: float/int 0xc8, enum 0xc0, bool / submenu 0xa0, separator 0x90,
// menu 0xb0, LUT chooser 0x4b0 [V operator new].
void sub_0ae5380(Unk_DMenu* pParent)
{
    uint8_t* const g_1a88070Bytes = (uint8_t*)&g_1a88070;
    Unk_DMenuItem* it;
    // Guarded static table at 0x181a4e0 [V]; {name, value} pairs ending with a NULL name.
    static T1278_EnumEntry s_postModes[] = {
        T1278_EnumEntry("None", 0),
        T1278_EnumEntry("DOF & Bloom", 4),
        T1278_EnumEntry("DOF & Bloom & Tonemap", 5),
        T1278_EnumEntry("DOF", 2),
        T1278_EnumEntry("Bloom", 1),
        T1278_EnumEntry("Tonemap", 3),
        T1278_EnumEntry("Custom", 6),
        T1278_EnumEntry(NULL, 0),
    };
    // Guarded static table at 0x181a570 [V]; {name, value} pairs ending with a NULL name.
    static T1278_EnumEntry s_exposureMethods[] = {
        T1278_EnumEntry("Manual", 0),
        T1278_EnumEntry("Exponential", 1),
        T1278_EnumEntry("Automatic", 2),
        T1278_EnumEntry("Original", 3),
        T1278_EnumEntry(NULL, 0),
    };
    // Guarded static table at 0x181a5d0 [V]; {name, value} pairs ending with a NULL name.
    static T1278_EnumEntry s_tonemapTypes[] = {
        T1278_EnumEntry("Linear", 0),
        T1278_EnumEntry("Filmic", 1),
        T1278_EnumEntry(NULL, 0),
    };
    Unk_DMenu* pMenu1 = T1278_Menu("HDR Tonemapping");
    it = T1278_Float("Display Brightness", (float*)(g_181a770 + 0x3f8), -10.0f, 10.0f, 0.01f, 1.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Display Gamma", (float*)(g_181a770 + 0x3fc), 0.0f, 100.0f, 1.0f, 10.0f);
    *(void**)((uint8_t*)it + 0x98) = (void*)sub_0ae5300;   // item handler [V 0xae566a]
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Display White Point", (float*)(g_181a770 + 0x400), 0.0f, 100.0f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Display Black Point", (float*)(g_181a770 + 0x404), 0.0f, 100.0f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Bool("Srgb Framebuffer", (bool*)(g_181a770 + 0x40a));
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("RGBM Scale", (float*)(g_181a770 + 0x40c), 0.0f, 3e+01f, 0.01f, 1.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Enum("Exposure Method", s_exposureMethods, (U64)(g_1a88070Bytes + 0xad0));
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Bool("Display Spu Average Luminance", (bool*)(g_181a770 + 0x410));
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Bool("Display Luminance Values", (bool*)(g_15260e8 + 0x8));
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Bool("Display Luminance Graph", (bool*)(g_15260e8 + 0x9));
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Tonemap Focus Radius", (float*)(g_1a88070Bytes + 0xd24), 0.0f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Bool("Use Histogram for Tonemap", (bool*)(g_181a770 + 0xfa));
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Histogram Clamp Min", (float*)(g_181a770 + 0x120), 0.0f, 10.0f, 0.0001f, 0.001f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Histogram Clamp Max", (float*)(g_181a770 + 0x124), 0.0f, 10.0f, 0.0001f, 0.001f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Histogram Sample Brightness Position %", (float*)(g_181a770 + 0x128), 0.0f, 100.0f, 0.1f, 1.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Int("Filter Size", (I32*)(g_1a88070Bytes + 0xae8), 0, 64, 0, 0);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Light Range Min", (float*)(g_1a88070Bytes + 0xadc), -10.0f, 10.0f, 0.01f, 1.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Light Range Max", (float*)(g_1a88070Bytes + 0xae0), -10.0f, 10.0f, 0.01f, 1.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Exponential Set Point", (float*)(g_1a88070Bytes + 0xaf0), -10.0f, 10.0f, 0.01f, 1.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Exponential Adaption Time", (float*)(g_1a88070Bytes + 0xaec), 1e-06f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Manual Exposure Value", (float*)(g_1a88070Bytes + 0xae4), 0.0f, 0.0f, 0.0f, 0.0f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Tonemap Bright to Dark Recover Rate Per Frame", (float*)(g_1a88070Bytes + 0xd28), 0.0f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Tonemap Dark to Bright Recover Rate Per Frame", (float*)(g_1a88070Bytes + 0xd2c), 0.0f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Tonemap Bright to Dark Adapt Threshold", (float*)(g_1a88070Bytes + 0xd30), 0.0f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_Float("Tonemap Dark to Bright Adapt Threshold", (float*)(g_1a88070Bytes + 0xd34), 0.0f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu1, it);
    Unk_DMenu* pMenu2 = T1278_Menu("Tonemapping");
    it = T1278_Enum("Tonemap Type", s_tonemapTypes, (U64)(g_1a88070Bytes + 0xaf4));
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Filmic Tonemap White Point (Linear)", (float*)(g_1a88070Bytes + 0xaf8), 0.5f, 5e+01f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Filmic Tonemap Shoulder Strength", (float*)(g_1a88070Bytes + 0xafc), -5e+01f, 5e+01f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Filmic Tonemap Linear Strength", (float*)(g_1a88070Bytes + 0xb00), -5e+01f, 5e+01f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Filmic Tonemap Linear Angle", (float*)(g_1a88070Bytes + 0xb04), -5e+01f, 5e+01f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Filmic Tonemap Toe Strength", (float*)(g_1a88070Bytes + 0xb08), -5e+01f, 5e+01f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Filmic Tonemap Toe Numerator", (float*)(g_1a88070Bytes + 0xb0c), -5e+01f, 5e+01f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Filmic Tonemap Toe Denominator", (float*)(g_1a88070Bytes + 0xb10), -5e+01f, 5e+01f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Filmic Tonemap Exposure Bias", (float*)(g_1a88070Bytes + 0xb14), -10.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Use Improved Tonemap", (float*)(g_1a88070Bytes + 0xb18), 0.0f, 1.0f, 1.0f, 1.0f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Improved Tonemap Exposure Bias", (float*)(g_1a88070Bytes + 0xb1c), -10.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Improved Tonemap Black Point", (float*)(g_1a88070Bytes + 0xb20), 0.0f, 0.1f, 0.0001f, 0.01f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Float("Improved Tonemap White Point", (float*)(g_1a88070Bytes + 0xb24), 0.9f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu2, it);
    it = T1278_Bool("Show Filmic Curve", (bool*)(g_15260e8 + 0x10));
    sub_0a2dcc0(pMenu2, it);
    it = T1278_SubMenuItem("Tonemapping...", pMenu2);
    sub_0a2dcc0(pMenu1, it);
    it = T1278_SubMenuItem("HDR Tonemapping...", pMenu1);
    sub_0a2dcc0(pParent, it);
    Unk_DMenu* pMenu3 = T1278_Menu("Depth Of Field");
    it = T1278_Bool("Enable Depth of Field", (bool*)(g_181a770 + 0x171));
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Bool("Enable Depth of Field w/ Manual Cam", (bool*)(g_181a770 + 0x173));
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Bool("Apply Camera Lens on Fov", (bool*)(g_181a770 + 0x172));
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Bool("Enable ps3 spu style dof", (bool*)(g_181a770 + 0x211));
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("Film Width (mm)", (float*)(g_1a88070Bytes + 0xe18), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("F-Stop (0.7-22.0)", (float*)(g_1a88070Bytes + 0xe20), 0.0f, 22.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("Lens Focal Length (mm) (0-1000)", (float*)(g_1a88070Bytes + 0xe1c), 0.0f, 1000.0f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("Focus Plane Distance (m)", (float*)(g_1a88070Bytes + 0xe14), -1000.0f, 1000.0f, 0.1f, 5.0f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("Foreground Blur Scale", (float*)(g_1a88070Bytes + 0xe28), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("Background Blur Scale", (float*)(g_1a88070Bytes + 0xe24), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("Foreground Blur Threshold (mm)", (float*)(g_1a88070Bytes + 0xe5c), 0.0f, 100.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("Background Blur Threshold (mm)", (float*)(g_1a88070Bytes + 0xe58), 0.0f, 10.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Blur Radius", (float*)(g_1a88070Bytes + 0xcc8), 0.0f, 100.0f, 0.001f, 0.05f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Intensity Mulitplier", (float*)(g_1a88070Bytes + 0xccc), 0.0f, 100.0f, 0.1f, 0.01f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Near Start Intensity", (float*)(g_1a88070Bytes + 0xce0), 0.0f, 1.0f, 0.001f, 0.05f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Near End Intensity", (float*)(g_1a88070Bytes + 0xce4), 0.0f, 1.0f, 0.001f, 0.05f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Far Start Intensity", (float*)(g_1a88070Bytes + 0xce8), 0.0f, 1.0f, 0.001f, 0.05f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Far End Intensity", (float*)(g_1a88070Bytes + 0xcec), 0.0f, 1.0f, 0.001f, 0.05f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Near Start", (float*)(g_1a88070Bytes + 0xcf0), 0.0f, 9999.0f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Near End", (float*)(g_1a88070Bytes + 0xcf4), 0.0f, 9999.0f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Far Start", (float*)(g_1a88070Bytes + 0xcf8), 0.0f, 9999.0f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_Float("DOF Far End", (float*)(g_1a88070Bytes + 0xcfc), 0.0f, 9999.0f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu3, it);
    it = T1278_SubMenuItem("Depth Of Field...", pMenu3);
    sub_0a2dcc0(pParent, it);
    Unk_DMenu* pMenu4 = T1278_Menu("Motion Blur");
    it = T1278_Bool("Show Motion Blur Parameters", (bool*)(g_15260e8 + 0xb));
    sub_0a2dcc0(pMenu4, it);
    it = T1278_BoolCb("Enable Motion Blur", sub_0a31880, (U64)(g_181a770 + 0x16d));
    sub_0a2dcc0(pMenu4, it);
    it = T1278_BoolCb("Enable Train Level Motion Blur", sub_0a31880, (U64)(g_181a770 + 0x412));
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Train Level Motion Blur Scale (px)", (float*)(g_1a88070Bytes + 0xe00), 0.0f, 100.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Motion Blur Post Trigger Radius (px)", (float*)(g_1a88070Bytes + 0xd90), 0.0f, 100.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Velocity Motion Blur Trigger Threshold", (float*)(g_1a88070Bytes + 0xe04), 0.0f, 100.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Velocity Motion Blur Post Scale", (float*)(g_1a88070Bytes + 0xdcc), 0.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Camera Motion Blur Trigger Threshold", (float*)(g_1a88070Bytes + 0xe08), 0.0f, 100.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Camera Motion Blur Post Scale", (float*)(g_1a88070Bytes + 0xe0c), 0.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Camera Motion Blur Fade Start", (float*)(g_181a770 + 0x33c), 0.0f, 100.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Camera Motion Blur Fade End", (float*)(g_181a770 + 0x340), 0.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Motion Blur Intensity", (float*)(g_1a88070Bytes + 0xd60), 0.0f, 100.0f, 0.01f, 0.5f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Start Camera Moves", (float*)(g_1a88070Bytes + 0xd38), 0.0f, 100.0f, 0.05f, 2.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Max Camera Moves", (float*)(g_1a88070Bytes + 0xd3c), 0.0f, 100.0f, 0.05f, 2.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Start Camera Rotate", (float*)(g_1a88070Bytes + 0xd40), 0.0f, 1.8e+02f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Max Camera Rotate", (float*)(g_1a88070Bytes + 0xd44), 0.0f, 1.8e+02f, 1.0f, 10.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Start Pixel Blur Radius", (float*)(g_1a88070Bytes + 0xd48), 0.0f, 100.0f, 0.01f, 1.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Max Pixel Blur Radius", (float*)(g_1a88070Bytes + 0xd4c), 0.0f, 100.0f, 0.01f, 1.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Near Start Distance", (float*)(g_1a88070Bytes + 0xd50), 0.0f, 9999.0f, 0.1f, 10.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Near End Distance", (float*)(g_1a88070Bytes + 0xd54), 0.0f, 9999.0f, 0.1f, 10.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Far Start Distance", (float*)(g_1a88070Bytes + 0xd58), 0.0f, 9999.0f, 0.1f, 10.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Far End Distance", (float*)(g_1a88070Bytes + 0xd5c), 0.0f, 9999.0f, 0.1f, 10.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Near Start Distance for Chase", (float*)(g_1a88070Bytes + 0xd64), 0.0f, 9999.0f, 0.1f, 1.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Near End Distance for Chase", (float*)(g_1a88070Bytes + 0xd68), 0.0f, 9999.0f, 0.1f, 1.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Far Start Distance for Chase", (float*)(g_1a88070Bytes + 0xd6c), 0.0f, 9999.0f, 0.1f, 1.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Far End Distance for Chase", (float*)(g_1a88070Bytes + 0xd70), 0.0f, 9999.0f, 0.1f, 1.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Render Buffer Blend Factor", (float*)(g_181a770 + 0x190), 0.0f, 1.0f, 0.0f, 0.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Blurred Buffer Blend Back Factor", (float*)(g_181a770 + 0x1e4), 0.0f, 1.0f, 0.0f, 0.0f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Cutscene Blur Dir X", (float*)(g_1a88070Bytes + 0xd80), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Cutscene Blur Dir Y", (float*)(g_1a88070Bytes + 0xd84), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Cutscene Blur Dir Z", (float*)(g_1a88070Bytes + 0xd88), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Cutscene Blur Speed", (float*)(g_1a88070Bytes + 0xd8c), 0.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Bool("Draw Motion Blur Vectors", (bool*)(g_181a770 + 0x47d));
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Bool("Force Motion Blur on entire object", (bool*)(g_181a770 + 0x47c));
    sub_0a2dcc0(pMenu4, it);
    it = T1278_Float("Blur scale", (float*)(g_181a770 + 0x478), 0.0f, 5.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu4, it);
    it = T1278_SubMenuItem("Motion Blur...", pMenu4);
    sub_0a2dcc0(pParent, it);
    Unk_DMenu* pMenu5 = T1278_Menu("Post Processing");
    it = T1278_Bool("Use Old Post Shader", (bool*)(g_181a770 + 0x194));
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu6 = T1278_Menu("Bloom Menu");
    it = T1278_Float("Bloom Intensity Scale", (float*)(g_181a770 + 0x24), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu6, it);
    it = T1278_Float("Non-Bloom Intensity", (float*)(g_1a88070Bytes + 0xbe0), 0.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu6, it);
    it = T1278_Float("Bloom Intensity", (float*)(g_1a88070Bytes + 0xbf0), 0.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu6, it);
    it = T1278_Float("Bloom Start Threshold", (float*)(g_1a88070Bytes + 0xc90), 0.0f, 10.0f, 0.01f, 0.2f);
    sub_0a2dcc0(pMenu6, it);
    if (g_181a770[0x214] != 0)
    {
        it = T1278_Float("Bloom Pre Scale", (float*)(g_1a88070Bytes + 0xbe4), -10.0f, 10.0f, 0.0001f, 0.05f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Pre Bias", (float*)(g_1a88070Bytes + 0xbe8), -10.0f, 10.0f, 0.0001f, 0.01f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Pre Exponent", (float*)(g_1a88070Bytes + 0xbec), -10.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Post Scale", (float*)(g_1a88070Bytes + 0xbf4), -10.0f, 10.0f, 0.0001f, 0.05f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Post Bias", (float*)(g_1a88070Bytes + 0xbf8), -10.0f, 10.0f, 0.0001f, 0.01f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Post Exponent", (float*)(g_1a88070Bytes + 0xbfc), -10.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
    }
    else
    {
        it = T1278_Float("Bloom Max Clamp", (float*)(g_1a88070Bytes + 0xe4c), 0.0f, 1000.0f, 0.1f, 1.0f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Screen Blend Threshold", (float*)(g_1a88070Bytes + 0xe48), 1.0f, 100000.0f, 0.1f, 10.0f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Sky Scale", (float*)(g_1a88070Bytes + 0xe50), 0.0f, 100.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Blend Layer 0", (float*)(g_1a88070Bytes + 0xe2c), 0.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Blend Layer 1", (float*)(g_1a88070Bytes + 0xe30), 0.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Blend Layer 2", (float*)(g_1a88070Bytes + 0xe34), 0.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Blend Layer 3", (float*)(g_1a88070Bytes + 0xe38), 0.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Blend Layer 4", (float*)(g_1a88070Bytes + 0xe3c), 0.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Blend Layer 5", (float*)(g_1a88070Bytes + 0xe40), 0.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
        it = T1278_Float("Bloom Blend Layer 6", (float*)(g_1a88070Bytes + 0xe44), 0.0f, 10.0f, 0.01f, 0.1f);
        sub_0a2dcc0(pMenu6, it);
    }
    it = T1278_SubMenuItem("Bloom...", pMenu6);
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu7 = T1278_Menu("Tint Menu");
    it = T1278_Float("Tint Red Channel Max", (float*)(g_1a88070Bytes + 0xc10), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Tint Red Channel Min", (float*)(g_1a88070Bytes + 0xc20), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Tint Green Channel Max", (float*)(g_1a88070Bytes + 0xc14), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Tint Green Channel Min", (float*)(g_1a88070Bytes + 0xc24), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Tint Blue Channel Max", (float*)(g_1a88070Bytes + 0xc18), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Tint Blue Channel Min", (float*)(g_1a88070Bytes + 0xc28), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Final Tint Red Channel Add", (float*)(g_1a88070Bytes + 0xc7c), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Final Tint Green Channel Add", (float*)(g_1a88070Bytes + 0xc80), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Final Tint Blue Channel Add", (float*)(g_1a88070Bytes + 0xc84), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Final Tint Red Channel Mult", (float*)(g_1a88070Bytes + 0xc70), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Final Tint Green Channel Mult", (float*)(g_1a88070Bytes + 0xc74), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_Float("Final Tint Blue Channel Mult", (float*)(g_1a88070Bytes + 0xc78), -10.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu7, it);
    it = T1278_SubMenuItem("Tint...", pMenu7);
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu8 = T1278_Menu("FXAA");
    it = T1278_Bool("Enable FXAA", (bool*)(g_181a770 + 0x1b7));
    sub_0a2dcc0(pMenu8, it);
    it = T1278_Bool("On Compute", (bool*)(g_181a770 + 0x1b8));
    sub_0a2dcc0(pMenu8, it);
    it = T1278_Float("Sub-Pixel AA Level", (float*)(g_181a770 + 0x1bc), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu8, it);
    it = T1278_Float("Local Contrast Threshold", (float*)(g_181a770 + 0x1c0), 0.063f, 0.333f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu8, it);
    it = T1278_Float("Dark Area Processing Threshold", (float*)(g_181a770 + 0x1c4), 0.0312f, 0.0833f, 0.0001f, 0.001f);
    sub_0a2dcc0(pMenu8, it);
    it = T1278_SubMenuItem("FXAA...", pMenu8);
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu9 = T1278_Menu("LUT Menu");
    it = T1278_BoolCb("Enable Sync Load of LUTs", sub_0a317c0, (U64)(g_181a770 + 0x70c));
    sub_0a2dcc0(pMenu9, it);
    it = T1278_BoolCb("Force no LUTs", sub_0a317c0, (U64)(g_181a770 + 0x6e1));
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Enable Lut", (float*)(g_1a88070Bytes + 0xb30), 0.0f, 1.0f, 1.0f, 1.0f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Bool("Enable Texture Lut", (bool*)(g_1a88070Bytes + 0xb40));
    sub_0a2dcc0(pMenu9, it);
    it = (Unk_DMenuItem*)::operator new(0x4b0);   // LUT chooser item [V 0xae873c]
    Unk_DMenu* pMenu10 = T1278_Menu("Choose Lut File");
    sub_0ae2740(it, "Choose Lut File...", pMenu10, g_1a88070Bytes + 0xb40, "", true, true);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Shoulder R", (float*)(g_1a88070Bytes + 0xb50), -0.9f, 0.9f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Shoulder G", (float*)(g_1a88070Bytes + 0xb54), -0.9f, 0.9f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Shoulder B", (float*)(g_1a88070Bytes + 0xb58), -0.9f, 0.9f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Toe Strength", (float*)(g_1a88070Bytes + 0xb5c), 0.0f, 0.5f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Toe Angle", (float*)(g_1a88070Bytes + 0xb60), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Hue Shift", (float*)(g_1a88070Bytes + 0xb64), -1.0f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Saturation Scale", (float*)(g_1a88070Bytes + 0xb68), -1.0f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Luminance Scale", (float*)(g_1a88070Bytes + 0xb6c), -1.0f, 1.0f, 0.001f, 0.01f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("R: Hue Shift ", (float*)(g_1a88070Bytes + 0xb70), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("R: Saturation Scale ", (float*)(g_1a88070Bytes + 0xb74), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("R: Luminance Scale ", (float*)(g_1a88070Bytes + 0xb78), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("G: Hue Shift ", (float*)(g_1a88070Bytes + 0xb7c), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("G: Saturation Scale ", (float*)(g_1a88070Bytes + 0xb80), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("G: Luminance Scale", (float*)(g_1a88070Bytes + 0xb84), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("B: Hue Shift ", (float*)(g_1a88070Bytes + 0xb88), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("B: Saturation Scale ", (float*)(g_1a88070Bytes + 0xb8c), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("B: Luminance Scale ", (float*)(g_1a88070Bytes + 0xb90), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("C: Hue Shift ", (float*)(g_1a88070Bytes + 0xb94), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("C: Saturation Scale ", (float*)(g_1a88070Bytes + 0xb98), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("C: Luminance Scale ", (float*)(g_1a88070Bytes + 0xb9c), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Y: Hue Shift ", (float*)(g_1a88070Bytes + 0xba0), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Y: Saturation Scale ", (float*)(g_1a88070Bytes + 0xba4), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Y: Luminance Scale ", (float*)(g_1a88070Bytes + 0xba8), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("M: Hue Shift ", (float*)(g_1a88070Bytes + 0xbac), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("M: Saturation Scale ", (float*)(g_1a88070Bytes + 0xbb0), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("M: Luminance Scale ", (float*)(g_1a88070Bytes + 0xbb4), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Black: Hue Shift ", (float*)(g_1a88070Bytes + 0xbc4), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Black: Saturation Scale ", (float*)(g_1a88070Bytes + 0xbc8), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Black: Luminance Scale ", (float*)(g_1a88070Bytes + 0xbcc), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Grey: Hue Shift ", (float*)(g_1a88070Bytes + 0xbd0), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Grey: Saturation Scale ", (float*)(g_1a88070Bytes + 0xbd4), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("Grey: Luminance Scale ", (float*)(g_1a88070Bytes + 0xbd8), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("White: Hue Shift ", (float*)(g_1a88070Bytes + 0xbb8), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("White: Saturation Scale ", (float*)(g_1a88070Bytes + 0xbbc), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    it = T1278_Float("White: Luminance Scale ", (float*)(g_1a88070Bytes + 0xbc0), -1.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu9, it);
    // Guarded static table at 0x181a610 [V]; {name, value} pairs ending with a NULL name.
    static T1278_EnumEntry s_lutModes[] = {
        T1278_EnumEntry("SPU Unrolled", 0),
        T1278_EnumEntry("SPU", 1),
        T1278_EnumEntry("Off", 2),
        T1278_EnumEntry("Reds", 3),
        T1278_EnumEntry("Greens", 4),
        T1278_EnumEntry("Blues", 5),
        T1278_EnumEntry("Cyans", 6),
        T1278_EnumEntry("Yellows", 7),
        T1278_EnumEntry("Magentas", 8),
        T1278_EnumEntry("Blacks", 9),
        T1278_EnumEntry("Whites", 10),
        T1278_EnumEntry("Midtones", 11),
        T1278_EnumEntry("Zones", 12),
        T1278_EnumEntry("Luminance", 13),
        T1278_EnumEntry("Saturation", 14),
        T1278_EnumEntry("Hue", 15),
        T1278_EnumEntry(NULL, 0),
    };
    it = T1278_Enum("Mode", s_lutModes, (U64)(g_181a770 + 0x198));
    sub_0a2dcc0(pMenu9, it);
    it = T1278_SubMenuItem("LUT...", pMenu9);
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu11 = T1278_Menu("Film Grain Menu");
    it = T1278_Int("Enable Film Grain", (I32*)(g_1a88070Bytes + 0xdec), 0, 1, 0, 0);
    sub_0a2dcc0(pMenu11, it);
    it = T1278_Float("Film Grain UV Scale", (float*)(g_1a88070Bytes + 0xdf0), 0.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu11, it);
    it = T1278_Float("FilmGrain Intensity", (float*)(g_1a88070Bytes + 0xdf4), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu11, it);
    it = T1278_Int("Enable Animation", (I32*)(g_1a88070Bytes + 0xdf8), 0, 1, 0, 0);
    sub_0a2dcc0(pMenu11, it);
    it = T1278_Int("Persistent Frames", (I32*)(g_1a88070Bytes + 0xdfc), 0, 10, 1, 10);
    sub_0a2dcc0(pMenu11, it);
    it = T1278_SubMenuItem("Film Grain...", pMenu11);
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu12 = T1278_Menu("Volumetric Flare");
    it = T1278_Float("Enabled", (float*)(g_1a88070Bytes + 0xd94), 0.0f, 1.0f, 1.0f, 1.0f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Depth Threshold", (float*)(g_1a88070Bytes + 0xd98), 0.1f, 2e+04f, 0.01f, 1.0f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Falloff", (float*)(g_1a88070Bytes + 0xd9c), -10.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Falloff Sq", (float*)(g_1a88070Bytes + 0xda0), -10.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Falloff Radius Min", (float*)(g_1a88070Bytes + 0xda8), 0.01f, 1.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Falloff Radius Max", (float*)(g_1a88070Bytes + 0xdac), 0.01f, 1.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Num Samples (SPU)", (float*)(g_181a770 + 0x1c8), 1.0f, 256.0f, 1.0f, 8.0f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Num Samples (GPU)", (float*)(g_181a770 + 0x1cc), 1.0f, 256.0f, 1.0f, 8.0f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Darken Amount", (float*)(g_1a88070Bytes + 0xdb0), 0.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Red", (float*)(g_1a88070Bytes + 0xdb4), 0.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Green", (float*)(g_1a88070Bytes + 0xdb8), 0.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Blue", (float*)(g_1a88070Bytes + 0xdbc), 0.0f, 10.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Float("Edge Fade", (float*)(g_1a88070Bytes + 0xdc0), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu12, it);
    // Guarded static table at 0x181a730 [V]; {name, value} pairs ending with a NULL name.
    static T1278_EnumEntry s_depthBuffers[] = {
        T1278_EnumEntry("Full", 0),
        T1278_EnumEntry("Half", 1),
        T1278_EnumEntry(NULL, 0),
    };
    it = T1278_Enum("Depth Buffer", s_depthBuffers, (U64)(g_181a770 + 0x1d0));
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Bool("Use GPU For Radial Samples", (bool*)(g_181a770 + 0x1d4));
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Bool("Radial Buffer Accumulate", (bool*)(g_181a770 + 0x1d5));
    sub_0a2dcc0(pMenu12, it);
    it = T1278_Bool("Use Horizontal Blur", (bool*)(g_181a770 + 0x1d6));
    sub_0a2dcc0(pMenu12, it);
    it = T1278_SubMenuItem("Volumetric Flare...", pMenu12);
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu13 = T1278_Menu("Vignette Menu");
    it = T1278_Bool("Enable Vignette", (bool*)(g_181a770 + 0x19c));
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Vignette Radius In", (float*)(g_181a770 + 0x1a0), 0.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Vignette Radius Out", (float*)(g_181a770 + 0x1a4), 0.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Vignette Falloff", (float*)(g_181a770 + 0x1a8), 0.0f, 1000.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Vignette Offset X", (float*)(g_181a770 + 0x1ac), -10.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Vignette Offset Y", (float*)(g_181a770 + 0x1b0), -10.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Fade Color Clamp Min", (float*)(g_181a770 + 0x770), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Fade Color Clamp Max", (float*)(g_181a770 + 0x774), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Linear Fade Blend In", (float*)(g_181a770 + 0x778), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Linear Fade Radius In", (float*)(g_181a770 + 0x77c), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Linear Fade Radius Out", (float*)(g_181a770 + 0x780), 0.0f, 1000.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Linear Fade Falloff", (float*)(g_181a770 + 0x784), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Linear Fade Position X", (float*)(g_181a770 + 0x78c), -100.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Linear Fade Position Y", (float*)(g_181a770 + 0x790), -100.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Linear Fade Dir Angle", (float*)(g_181a770 + 0x788), 0.0f, 3.6e+02f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Radial Fade Blend In", (float*)(g_181a770 + 0x794), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Radial Fade Radius In", (float*)(g_181a770 + 0x798), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Radial Fade Radius Out", (float*)(g_181a770 + 0x79c), 0.0f, 1000.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Radial Fade Falloff", (float*)(g_181a770 + 0x7a0), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Radial Fade Position X", (float*)(g_181a770 + 0x7a4), -100.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_Float("Radial Fade Position Y", (float*)(g_181a770 + 0x7a8), -100.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu13, it);
    it = T1278_SubMenuItem("Vignette...", pMenu13);
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu14 = T1278_Menu("Color Blend Menu");
    it = T1278_Float("Mid Color Histogram Value", (float*)(g_181a770 + 0x75c), 0.0f, 10.0f, 0.0001f, 0.01f);
    sub_0a2dcc0(pMenu14, it);
    it = T1278_Float("Color Up Scale Value", (float*)(g_181a770 + 0x760), 0.0f, 100.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu14, it);
    it = T1278_Float("Color Blur Blend Ratio", (float*)(g_181a770 + 0x764), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu14, it);
    it = T1278_Float("Color Blur Radius", (float*)(g_181a770 + 0x768), 0.0f, 10.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu14, it);
    it = T1278_Float("Color Blur Dir Angle", (float*)(g_181a770 + 0x76c), 0.0f, 1.0f, 0.01f, 0.1f);
    sub_0a2dcc0(pMenu14, it);
    it = T1278_SubMenuItem("Color Blend...", pMenu14);
    sub_0a2dcc0(pMenu5, it);
    Unk_DMenu* pMenu15 = T1278_Menu("Under Water Fog");
    it = T1278_BoolCb("Enable Under Water Fog", sub_0a298a0, (U64)(g_1a88070Bytes + 0x514));
    sub_0a2dcc0(pMenu15, it);
    it = T1278_Float("Water Plane Height", (float*)(g_1a88070Bytes + 0x524), -100.0f, 100.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu15, it);
    it = T1278_Float("Scattering amount", (float*)(g_1a88070Bytes + 0x528), 0.0f, 100.0f, 1e-05f, 0.001f);
    sub_0a2dcc0(pMenu15, it);
    it = T1278_Float("Fog Brightness Multiplier", (float*)(g_1a88070Bytes + 0x544), 0.0f, 100.0f, 1e-05f, 0.001f);
    sub_0a2dcc0(pMenu15, it);
    it = T1278_Float("Near Color Preservation", (float*)(g_1a88070Bytes + 0x52c), 0.0f, 1.0f, 1e-05f, 0.001f);
    sub_0a2dcc0(pMenu15, it);
    it = T1278_Float("Light Absorption R", (float*)(g_1a88070Bytes + 0x518), -1.0f, 1.0f, 1e-05f, 0.001f);
    sub_0a2dcc0(pMenu15, it);
    it = T1278_Float("Light Absorption G", (float*)(g_1a88070Bytes + 0x51c), -1.0f, 1.0f, 1e-05f, 0.001f);
    sub_0a2dcc0(pMenu15, it);
    it = T1278_Float("Light Absorption B", (float*)(g_1a88070Bytes + 0x520), -1.0f, 1.0f, 1e-05f, 0.001f);
    sub_0a2dcc0(pMenu15, it);
    it = T1278_SubMenuItem("Under Water Fog...", pMenu15);
    sub_0a2dcc0(pMenu5, it);
    it = T1278_Separator();
    sub_0a2dcc0(pMenu5, it);
    it = T1278_Enum("Mode", s_postModes, (U64)(g_15260e8));
    sub_0a2dcc0(pMenu5, it);
    it = T1278_BoolCb("Use DOF", sub_0a298a0, (U64)(g_181a770 + 0x1b4));
    sub_0a2dcc0(pMenu5, it);
    it = T1278_BoolCb("Use Bloom", sub_0a298a0, (U64)(g_181a770 + 0x1b5));
    sub_0a2dcc0(pMenu5, it);
    it = T1278_BoolCb("Use Tonemap", sub_0a298a0, (U64)(g_181a770 + 0x1b6));
    sub_0a2dcc0(pMenu5, it);
    it = T1278_Float("Frame Blend Ratio", (float*)(g_181a770 + 0x6f0), 0.0f, 0.0f, 0.0f, 0.0f);
    sub_0a2dcc0(pMenu5, it);
    it = T1278_Float("Saturation", (float*)(g_1a88070Bytes + 0xc88), -1.0f, 1.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu5, it);
    it = T1278_Float("Saturation Enemy", (float*)(g_1a88070Bytes + 0xd7c), 0.0f, 1.0f, 0.001f, 0.1f);
    sub_0a2dcc0(pMenu5, it);
    it = T1278_SubMenuItem("Post Processing...", pMenu5);
    sub_0a2dcc0(pParent, it);
}
