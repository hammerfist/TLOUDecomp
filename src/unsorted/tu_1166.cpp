// Reconstruction of TU 1166 (0x00a3c020 .. 0x00a3da35, 25 functions): the effects debug menu and
// the material-description observer of the effects manager.  Reconstruction by render-42.
//
// Path UNRESOLVED.  The TU has no path string (its asserting helper is never called with one).
// It sits between ndlib/fx/wetfx.cpp (TU 1165) and ndlib/fx/lensflare.cpp (TU 1167);
// db/curated/tu_modules.csv gives ndlib/fx (neighbour interpolation, medium).  Everything here
// works on the effects manager g_172e520 of fxmgr.cpp (TU 1162), so it may be a second .cpp of
// that manager; the file name stays tu_1166.cpp.
//
// What the code does [V]:
//   * sub_0a3c200 fills a debug menu (wet / blood mask debugging, snow accumulation flags,
//     laser debug, material parameters, splashers and lens-flare submenus) with items that edit
//     bytes, ints and floats of g_172e520 or call the item callbacks below.
//   * The callbacks (msg 4 = activate / value changed) forward to fxmgr.cpp functions, to the
//     per-character wet rectangles (8 x Unk_0a385b0 at g_172e520 + 0x1ca0, stride 0x170) and to
//     the script natives set-table-shader-material-values-param / -param-by-index.
//   * sub_0a3d870 animates a material parameter over 20 seconds while +0x94 is set.
//   * Unk_14ec310 is a script observer (key 0x9403aa7e) that reloads the materials when its
//     symbol or module is imported.  Its puts texts name it 'MaterialDescObserver' [N], but
//     tu_1462.cpp records a WaterMgr::MaterialDescObserver too, so the placeholder name is kept.
//
// g_172e520 is declared U8[] (unk/ndlib-fx.h); fields are reached by offset here (Fx<T>(off)).
// The script natives are called with self = the address of set-table-shader-material-values-param
// for both natives [V 0xa3d79c, 0xa3d916] (kept as in the image).
//
// Reconstructed: 25 of 25 (two of them are the per-TU ndlib helper pair).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/level.h"            // Unk_DMenu, Unk_DMenuItem and the item constructors
#include "unk/render.h"           // sub_0abb180, Unk_RenderCamera, Unk_177f750
#include "unk/startup.h"          // g_177f750
#include "unk/process.h"          // Clock
#include "unk/joint-modifiers.h"  // sub_0a74fc0
#include "unk/script.h"           // Unk_ScriptValue
#include "unk/ndlib-fx.h"         // g_172e520, Unk_0a385b0, Unk_0a38bc0, render-42 section

// @func 0x00a3c020 sym=_ZL11sub_0a3c020PcmPKcz
// @func 0x00a3c0e0 sym=_ZL11sub_0a3c0e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a3c020, sub_0a3c0e0)

template <typename T>
static inline T *Fx(uint32_t off) { return (T *)(g_172e520 + off); }

// The eight per-character wet-rectangle objects and the eight mask objects of g_172e520.
static inline Unk_0a385b0 *FxWetRects() { return (Unk_0a385b0 *)(g_172e520 + 0x1ca0); }
// Mask objects at +0xc4 (fxmgr.cpp sub_0a34860 calls sub_0a38c20 on +0xc4 + k * 0x374).
static inline Unk_0a38bc0 *FxMasks() { return (Unk_0a38bc0 *)(g_172e520 + 0xc4); }

// Float-item callbacks take the new value in xmm0 and return the item's value (see the note on
// sub_0a2bbd0 in unk/level.h); they are stored through the Unk_DMenuCallback slot.
typedef float (*Unk_DMenuFloatCb)(Unk_DMenuItem *pItem, I32 msg, float value);

// Data of 'Force Wet' (1.0) and the blood-mask id of 'Enable Blood Mask' (-1): .data 0x1525208.
static float g_1525208 = 1.0f;
static I32   g_152520c = -1;
static float g_173f540;   // data of 'Force Dry' (0.0) [V 0xa3c52c]
static float g_173f588;   // start time of the material-parameter animation [V 0xa3d8b7]

// ---------------------------------------------------------------------------
// Script observer (vtable vt_14ec310: 0xa3da20, 0xa3da30, 0xa3d9a0, 0x17f00, 0x2de70, 0xa3d9e0,
// 0x56680, 0x17f20).  Base copied from lensflare.cpp (script-manager.cpp, TU 1372).
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg &o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char *file, uint32_t line, const char *, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void *pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, void *pSymbol, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, I64 delta, uintptr_t lo, uintptr_t hi);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver *m_next;      // +0x08
    Unk_ScriptObserver *m_prev;      // +0x10
    uint32_t            m_key;       // +0x18
    const char         *m_file;      // +0x20
    uint32_t            m_line;      // +0x28
};

// 'MaterialDescObserver' [N puts text].  Constructed by fxmgr.cpp (sub_0a33bb0); no members of
// its own.  File-local: no reconstructed TU uses the type yet.
class Unk_14ec310 : public Unk_ScriptObserver
{
public:
    Unk_14ec310();
    virtual ~Unk_14ec310();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, void *pSymbol, uint64_t e,
                       Unk_ScriptObserverArg arg);   // OnSymbolImported [N]
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);   // OnModuleImported [N]
};

// ---------------------------------------------------------------------------
// Menu item callbacks
// ---------------------------------------------------------------------------

// @func 0x00a3ceb0
// 'Force Wet' / 'Force Dry (All Characters)': data = float* (1.0 / 0.0).  A value of 0 also
// clears the rectangles of all eight wet-rectangle objects.
static bool sub_0a3ceb0(Unk_DMenuItem *pItem, I32 msg)
{
    if (msg != 4)
        return false;
    float value = *(const float *)pItem->m_data;
    sub_0a35b40(g_172e520, 0, 1, value);
    Unk_ScriptValue argv[2] = {};
    argv[0].m_u32 = 0x91592a21;
    argv[1].m_float = value;
    sub_0bb9f90(2, argv, (const void *)&sub_0bb9f90);
    if (value == 0.0f) {
        for (int i = 0; i < 8; ++i)
            FxWetRects()[i].sub_0a38b40(false, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
    }
    return true;
}

// @func 0x00a3d0a0
// 'Force Blood (All Characters)': data = float* (1.0).
static bool sub_0a3d0a0(Unk_DMenuItem *pItem, I32 msg)
{
    if (msg != 4)
        return false;
    float value = *(const float *)pItem->m_data;
    for (int i = 0; i < 8; ++i)
        FxWetRects()[i].sub_0a38b40(false, 0.0f, 0.0f, 1.0f, 1.0f, value, 1.0f);
    return true;
}

// @func 0x00a3d230
// 'Set Wet Value' (float item on g_172e520 +0x10).
static float sub_0a3d230(Unk_DMenuItem *pItem, I32 msg, float value)
{
    float *p = (float *)pItem->m_data;
    if (msg == 4) {
        *p = value;
        sub_0a35b40(g_172e520, 0, 1, value);
        Unk_ScriptValue argv[2] = {};
        argv[0].m_u32 = 0x91592a21;
        argv[1].m_float = value;
        sub_0bb9f90(2, argv, (const void *)&sub_0bb9f90);
    }
    return *p;
}

// @func 0x00a3d2a0
// 'Set Blood Value' (float item on g_172e520 +0x10, the same float as 'Set Wet Value').
static float sub_0a3d2a0(Unk_DMenuItem *pItem, I32 msg, float value)
{
    float *p = (float *)pItem->m_data;
    if (msg == 4) {
        *p = value;
        for (int i = 0; i < 8; ++i)
            FxWetRects()[i].sub_0a38b40(false, 0.0f, 0.0f, 1.0f, 1.0f, *p, 1.0f);
    }
    return *p;
}

// @func 0x00a3d430
// U0 / V0 / U1 / V1 of 'Debug Wet/Damage by UV Region': applies the region (+0x30..+0x3c) to
// character +0x2c, as a wet region (target type 0, through fxmgr.cpp) or as a wet rectangle of
// that character's object (type 1).  The type and id are read with one 64-bit load.
static float sub_0a3d430(Unk_DMenuItem *pItem, I32 msg, float value)
{
    float *p = (float *)pItem->m_data;
    if (msg == 4) {
        *p = value;
        I32 type = *Fx<I32>(0x28);
        if (type == 1) {
            FxWetRects()[*Fx<I32>(0x2c)].sub_0a38b40(false, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
            FxWetRects()[*Fx<I32>(0x2c)].sub_0a38b40(false, *Fx<float>(0x30), *Fx<float>(0x34),
                                                     *Fx<float>(0x38), *Fx<float>(0x3c), 1.0f, 1.0f);
        } else if (type == 0) {
            sub_0a35b40(g_172e520, *Fx<U32>(0x2c), 0, 0.0f);
            sub_0a35a10(g_172e520, *Fx<U32>(0x2c), 0, 0, *Fx<float>(0x30), *Fx<float>(0x34),
                        *Fx<float>(0x38), *Fx<float>(0x3c), 1.0f);
            sub_0a36400(g_172e520, *Fx<U32>(0x2c), 0.0f);
            sub_0a365d0(g_172e520, *Fx<U32>(0x2c), *Fx<float>(0x30), *Fx<float>(0x34),
                        *Fx<float>(0x38), *Fx<float>(0x3c), 1.0f);
        }
    }
    return *p;
}

// @func 0x00a3d550
// 'Activate WetMask' (data = g_172e520 +0x27): toggles through the bool handler, then copies the
// result into +0x27 and byte +0x01 of the eight mask objects.
static bool sub_0a3d550(Unk_DMenuItem *pItem, I32 msg)
{
    if (msg != 4)
        return false;
    bool on = sub_0a298a0(pItem, 4);
    *Fx<bool>(0x27) = on;
    for (int i = 0; i < 8; ++i)
        FxMasks()[i].field_01 = on;
    return on;
}

// @func 0x00a3d5b0
// 'Wet a bit'.
static bool sub_0a3d5b0(Unk_DMenuItem *, I32 msg)
{
    if (msg != 4)
        return false;
    sub_0a35cc0(g_172e520, 0, 0.1f);
    sub_0a35cc0(g_172e520, 1, 0.1f);
    return true;
}

// @func 0x00a3d600
// 'Dry a bit'.
static bool sub_0a3d600(Unk_DMenuItem *, I32 msg)
{
    if (msg != 4)
        return false;
    sub_0a35cc0(g_172e520, 0, -0.1f);
    sub_0a35cc0(g_172e520, 1, -0.1f);
    return true;
}

// @func 0x00a3d650
// 'Reload Shaders/DC file'.
static bool sub_0a3d650(Unk_DMenuItem *, I32 msg)
{
    if (msg != 4)
        return false;
    if (g_172e520[0])
        GetMaterials(g_172e520, 1);
    return true;
}

// @func 0x00a3d690
// 'Set Laser From Point' (data 0) / 'Set Laser To Point' (data 1): copies the position of the
// view-0 camera of the render manager to +0x50 / +0x60 and its direction to +0x70.
static bool sub_0a3d690(Unk_DMenuItem *pItem, I32 msg)
{
    if (msg != 4)
        return false;
    U64 to = pItem->m_data;
    const Unk_RenderCamera *pCam = sub_0abb180((const Unk_RenderViewCtx *)g_177f750.m_18);
    if (to == 0)
        *Fx<Unk_Vec4f>(0x50) = pCam->m_230;
    else
        *Fx<Unk_Vec4f>(0x60) = pCam->m_230;
    *Fx<Unk_Vec4f>(0x70) = pCam->m_220;
    return true;
}

// @func 0x00a3d700
// 'Set Snow Level' (float item on g_172e520 +0x14).
static float sub_0a3d700(Unk_DMenuItem *pItem, I32 msg, float value)
{
    float *p = (float *)pItem->m_data;
    if (msg == 4) {
        *p = value;
        Unk_ScriptValue argv[2] = {};
        argv[0].m_u32 = 0x914c8b30;
        argv[1].m_float = *p;
        sub_0bb9f90(2, argv, (const void *)&sub_0bb9f90);
    }
    return *p;
}

// @func 0x00a3d750
// 'Set Material Param' (float item on g_172e520 +0x40): parameter 0 of table 0xcad82012.
static float sub_0a3d750(Unk_DMenuItem *pItem, I32 msg, float value)
{
    float *p = (float *)pItem->m_data;
    if (msg == 4) {
        *p = value;
        Unk_ScriptValue argv[3] = {};
        argv[0].m_u32 = 0xcad82012;
        argv[1].m_i32 = 0;
        argv[2].m_float = value;
        printf("New val: %f\n", value);
        sub_0bba260(3, argv, (const void *)&sub_0bb9f90);
    }
    return *p;
}

// @func 0x00a3d7c0
// 'Enable Blood Mask' (data = g_172e520 +0x04): toggles the flag and creates / releases the
// blood-mask id kept in g_152520c.  Returns the flag for every message.
static bool sub_0a3d7c0(Unk_DMenuItem *, I32 msg)
{
    if (msg == 4) {
        bool was = *Fx<bool>(0x04);
        *Fx<bool>(0x04) = !was;
        I32 found = sub_0a361a0(g_172e520, g_152520c);
        if (was) {
            if (found != -1)
                sub_0a360b0(g_172e520, g_152520c);
        } else if (found == -1) {
            g_152520c = sub_0a35f40(g_172e520, -1);
        }
    }
    return *Fx<bool>(0x04);
}

// @func 0x00a3d840
// 'Clear Blood Mask'.
static bool sub_0a3d840(Unk_DMenuItem *, I32 msg)
{
    if (msg == 4)
        sub_0a36380(g_172e520);
    return false;
}

// ---------------------------------------------------------------------------
// The menu
// ---------------------------------------------------------------------------

// Enum entries of 'Rendering target type:' ({name, value}, NULL-terminated; 0x10 bytes each).
// Function-local static with a guard (0x173f580) in the image, hence the user constructor.
struct Unk_FxEnumEntry
{
    const char *m_name;
    I32         m_value;
    Unk_FxEnumEntry(const char *name, I32 value) : m_name(name), m_value(value) {}
};

static inline void FxMenuBool(Unk_DMenu *pMenu, const char *name, bool *pValue)
{
    Unk_DMenuItem *it = (Unk_DMenuItem *)operator new(0xa0);
    sub_0a29830(it, name, pValue);
    sub_0a2dcc0(pMenu, it);
}
static inline void FxMenuSeparator(Unk_DMenu *pMenu)
{
    void *pMem = operator new(0x90);   // separator (0x90 bytes, smaller than Unk_DMenuItem)
    sub_0a29510((Unk_DMenuItem *)pMem);
    sub_0a2dcc0(pMenu, (Unk_DMenuItem *)pMem);
}
static inline void FxMenuFunc(Unk_DMenu *pMenu, const char *name, Unk_DMenuCallback cb, U64 data)
{
    Unk_DMenuItem *it = (Unk_DMenuItem *)operator new(0xa0);
    sub_0a29930(it, name, cb, data, 0);
    sub_0a2dcc0(pMenu, it);
}
static inline void FxMenuInt(Unk_DMenu *pMenu, const char *name, I32 *pValue, I32 lo, I32 hi)
{
    Unk_DMenuItem *it = (Unk_DMenuItem *)operator new(0xc8);
    Unk_DMenuIntPair range = { lo, hi };
    Unk_DMenuIntPair steps = { 0, 0 };
    sub_0a2aed0(it, name, pValue, &range, &steps);
    sub_0a2dcc0(pMenu, it);
}
static inline void FxMenuFloat(Unk_DMenu *pMenu, const char *name, float *pValue, float lo, float hi)
{
    Unk_DMenuItem *it = (Unk_DMenuItem *)operator new(0xc8);
    Unk_DMenuFloatPair range = { lo, hi };
    Unk_DMenuFloatPair steps = { 0.0f, 0.0f };
    sub_0a2ba30(it, name, pValue, &range, &steps);
    sub_0a2dcc0(pMenu, it);
}
// Float item with a callback and format '%7.3f' (width 7); range 0..1 unless noRange.
static inline void FxMenuFloatCb(Unk_DMenu *pMenu, const char *name, Unk_DMenuFloatCb cb,
                                 float *pValue, bool noRange)
{
    Unk_DMenuItem *it = (Unk_DMenuItem *)operator new(0xc8);
    sub_0a2b960(it, name, (Unk_DMenuCallback)cb, 7, "%7.3f", pValue);
    if (!noRange)
        sub_0a2bc70(it, 0.0f, 1.0f);
    sub_0a2dcc0(pMenu, it);
}

// @func 0x00a3c200
// Fills pMenu (rdi) [V].  No caller found by the analysis (reached through a pointer the
// database does not record) [I].
void sub_0a3c200(Unk_DMenu *pMenu)
{
    FxMenuBool(pMenu, "Fx Master Enable", Fx<bool>(0x01));
    FxMenuSeparator(pMenu);
    FxMenuBool(pMenu, "Show Wetmask Buffer", (bool *)(g_181db24 + 0x23));
    FxMenuInt(pMenu, "Wetmask Buffer Index", (I32 *)(g_181db24 + 0x24), 0, 8);
    FxMenuSeparator(pMenu);
    FxMenuBool(pMenu, "Show Bloodmask Buffer", (bool *)(g_181db24 + 0x28));
    FxMenuInt(pMenu, "Bloodmask Buffer Index", (I32 *)(g_181db24 + 0x2c), 0, 8);
    FxMenuSeparator(pMenu);
    FxMenuBool(pMenu, "Display WetMask Water Detectors", Fx<bool>(0x99));
    FxMenuBool(pMenu, "Display Rain Splashers", Fx<bool>(0x9b));
    FxMenuBool(pMenu, "Display WetMask Collision Spheres", Fx<bool>(0x96));
    FxMenuBool(pMenu, "Display WetMask Underwater", Fx<bool>(0x97));
    FxMenuBool(pMenu, "Display WetMask Attachmentns", Fx<bool>(0x98));   // sic
    FxMenuBool(pMenu, "Print WetMask regions events", Fx<bool>(0x9a));
    FxMenuSeparator(pMenu);
    FxMenuFunc(pMenu, "Force Wet (All Characters)", sub_0a3ceb0, (U64)&g_1525208);
    FxMenuFunc(pMenu, "Force Dry (All Characters)", sub_0a3ceb0, (U64)&g_173f540);
    FxMenuFunc(pMenu, "Force Blood (All Characters)", sub_0a3d0a0, (U64)&g_1525208);
    FxMenuFloatCb(pMenu, "Set Wet Value", sub_0a3d230, Fx<float>(0x10), false);
    FxMenuFloatCb(pMenu, "Set Blood Value", sub_0a3d2a0, Fx<float>(0x10), false);

    Unk_DMenu *pUv = (Unk_DMenu *)operator new(0xb0);
    sub_0a2d900(pUv, "Debug Wet/Damage by UV Region", 0, 0);
    static Unk_FxEnumEntry s_targetTypes[3] = {
        Unk_FxEnumEntry("Wetmask", 0),
        Unk_FxEnumEntry("Bloodmask", 1),
        Unk_FxEnumEntry(NULL, 0),
    };
    Unk_DMenuItem *it = (Unk_DMenuItem *)operator new(0xc0);
    sub_0a29d30(it, "Rendering target type:", s_targetTypes, sub_0a29e90, (U64)Fx<I32>(0x28), 0, 0);
    sub_0a2dcc0(pUv, it);
    FxMenuInt(pUv, "Character Id", Fx<I32>(0x2c), 0, 8);
    FxMenuFloatCb(pUv, "U0", sub_0a3d430, Fx<float>(0x30), false);
    FxMenuFloatCb(pUv, "V0", sub_0a3d430, Fx<float>(0x34), false);
    FxMenuFloatCb(pUv, "U1", sub_0a3d430, Fx<float>(0x38), false);
    FxMenuFloatCb(pUv, "V1", sub_0a3d430, Fx<float>(0x3c), false);
    it = (Unk_DMenuItem *)operator new(0xa0);
    sub_0a2cdc0(it, "Debug WetFx by UV Region...", pUv, NULL, 0);
    sub_0a2dcc0(pMenu, it);

    FxMenuFunc(pMenu, "Activate WetMask", sub_0a3d550, (U64)Fx<bool>(0x27));
    FxMenuFunc(pMenu, "Wet a bit", sub_0a3d5b0, 0);
    FxMenuFunc(pMenu, "Dry a bit", sub_0a3d600, 0);
    FxMenuSeparator(pMenu);
    FxMenuBool(pMenu, "State Accumulates Snow From Ground", Fx<bool>(0x45));
    FxMenuBool(pMenu, "State Accumulates Snow From Sky", Fx<bool>(0x44));
    FxMenuBool(pMenu, "State Accumulates Snow From Water", Fx<bool>(0x46));
    FxMenuSeparator(pMenu);
    FxMenuFunc(pMenu, "Reload Shaders/DC file", sub_0a3d650, 0);
    FxMenuSeparator(pMenu);
    FxMenuBool(pMenu, "Debug Laser", Fx<bool>(0x48));
    FxMenuInt(pMenu, "Laser Type", Fx<I32>(0x88), 0, *Fx<I32>(0xa4));
    FxMenuFunc(pMenu, "Set Laser From Point", sub_0a3d690, 0);
    FxMenuFunc(pMenu, "Set Laser To Point", sub_0a3d690, 1);
    FxMenuFloat(pMenu, "Shadow Param", Fx<float>(0x84), 0.0f, 1.0f);
    FxMenuSeparator(pMenu);
    FxMenuFloatCb(pMenu, "Set Snow Level", sub_0a3d700, Fx<float>(0x14), false);
    FxMenuFloatCb(pMenu, "Set Material Param", sub_0a3d750, Fx<float>(0x40), true);   // no range
    FxMenuBool(pMenu, "Animate Material Param", Fx<bool>(0x94));
    FxMenuSeparator(pMenu);
    FxMenuBool(pMenu, "No Blood Effects", Fx<bool>(0x03));
    FxMenuBool(pMenu, "Reset Char Rain Particles", &g_173f530);
    FxMenuFunc(pMenu, "Enable Blood Mask", sub_0a3d7c0, (U64)Fx<bool>(0x04));
    FxMenuFunc(pMenu, "Clear Blood Mask", sub_0a3d840, 0);
    FxMenuSeparator(pMenu);
    FxMenuBool(pMenu, "Show Wind Intensity", Fx<bool>(0x8c));
    FxMenuFloat(pMenu, "Probe Grid Size", Fx<float>(0x90), 0.0f, 30.0f);
    FxMenuSeparator(pMenu);

    Unk_DMenu *pSplashers = (Unk_DMenu *)operator new(0xb0);
    sub_0a2d900(pSplashers, "Splashers", 0, 0);
    SplasherUpdateDebugObjectMenu(pSplashers);
    it = (Unk_DMenuItem *)operator new(0xa0);
    sub_0a2cdc0(it, "Splashers...", pSplashers, sub_08452d0, 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem *)operator new(0xa0);
    Unk_DMenu *pLensFlare = sub_0a421e0();
    sub_0a2cdc0(it, "Lens Flare...", pLensFlare, NULL, 0);
    sub_0a2dcc0(pMenu, it);
}

// @func 0x00a3d860
// Empty function (one `ret`), no caller or pointer slot found.  Arguments UNRESOLVED.
void sub_0a3d860()
{
}

// @func 0x00a3d870
// 'Animate Material Param' (pFx +0x94): ramps parameter 0 of table 0xcad82012 from 0 to 1 over
// 20 seconds after the flag is set (clock frames are 1/300 s); +0x95 marks a running ramp.
// Called by sub_0a34ac0 (fxmgr.cpp) with g_172e520 [I].
void sub_0a3d870(U8 *pFx)
{
    if (!pFx[0x94]) {
        pFx[0x95] = 0;
        return;
    }
    float now = (float)sub_0a74fc0()->m_frame / 300.0f;
    float start;
    if (pFx[0x95]) {
        start = g_173f588;
    } else {
        g_173f588 = now;
        pFx[0x95] = 1;
        start = now;
    }
    float elapsed = now - start;
    if (20.0f > elapsed) {
        float value = elapsed / 20.0f;
        Unk_ScriptValue argv[3] = {};
        argv[0].m_u32 = 0xcad82012;
        argv[1].m_i32 = 0;
        argv[2].m_float = value;
        printf("New val: %f\n", value);
        sub_0bba260(3, argv, (const void *)&sub_0bb9f90);
    }
}

// @func 0x00a3d940
// No caller found [I].
void sub_0a3d940()
{
    if (g_172e520[0])
        GetMaterials(g_172e520, 1);
}

// @func 0x00a3d960 sym=_ZN11Unk_14ec310C2Ev
Unk_14ec310::Unk_14ec310()
    : Unk_ScriptObserver("", 0, "", 0x9403aa7e)
{
}

// @func 0x00a3d9a0
// OnSymbolImported [N]: a is compared with the observer key [V 0xa3d9a4].
void Unk_14ec310::vf_10(uint32_t a, uint32_t, uint32_t, void *, uint64_t, Unk_ScriptObserverArg)
{
    if (a != 0x9403aa7e)
        return;
    puts("MaterialDescObserver::OnSymbolImported");
    if (g_172e520[0])
        GetMaterials(g_172e520, 1);
}

// @func 0x00a3d9e0
// OnModuleImported [N].
void Unk_14ec310::vf_28(uint32_t a, Unk_ScriptObserverArg)
{
    if (a != 0x9403aa7e)
        return;
    puts("MaterialDescObserver::OnModuleImported");
    if (g_172e520[0])
        GetMaterials(g_172e520, 1);
}

// @func 0x00a3da20 sym=_ZN11Unk_14ec310D2Ev
// @func 0x00a3da30 sym=_ZN11Unk_14ec310D0Ev
Unk_14ec310::~Unk_14ec310()
{
}
