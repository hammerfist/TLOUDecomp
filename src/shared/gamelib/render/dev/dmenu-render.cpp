// dmenu-render.cpp
//
// TU 910 (0x8b2c60..0x8c0f8f, 35 functions).  Reconstruction by render-47.
// Original path (assert file string of FMASetDrawFloatDepthBuffer, 0x8c0cbe; unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/dev/dmenu-render.cpp
//
// The "Rendering" debug menu: the menu builders (0x8b47a0 "Rendering", 0x8b4910 "Optimization"),
// the item callbacks referenced from the large builder 0x8b4ac0, three menu item classes (D1 / D0
// destructors and a vtable slot +0x78 each, vtables 0x14e6c50 / 0x14e6cf0 / 0x14e6d90), the
// initialiser of the render debug settings object g_16942e0 (0x8b2c60, called from
// common-drawscript-init.cpp), the "reloadshaders" console command and the TU's static
// initialiser.
//
// Second batch by render-48: the "Animation" menu builder 0x8b2e20 (appends itself to the menu it
// is given) and the fog menu builder 0x8bf970 (a 39-entry stack table of float items over one of
// the two fog parameter blocks of g_1a88070; the colour entries use this TU's three item classes,
// whose inlined constructors store the vtable and the +0xc8 int pointer by hand here).
//
// Third batch by render-67: the "Rendering" menu builder 0x8b4ac0 (44645 bytes, ~620 items),
// transcribed with a register-tracking pass over the disassembly (always_inline R67_* item helpers,
// as tu_1278.cpp) and finished by hand at the irregular spots.  Findings:
//  * Five loops read constant {name, value / pointer} tables of this TU's .data.rel.ro
//    (0x14e6070, 0x14e61e0, 0x14e64b0, 0x14e69e0, 0x14e6aa0, 0x14e6e20); a NULL name is a
//    separator, and clang folded that test into a constant (i == 21, bit mask 0x1040808) where
//    the table is small.
//  * 13 function-local enum tables are guarded statics (Dmr_EnumInit); the visibility table
//    (0x16945e0, 0x18-byte entries {name, kind, pointer}) drives a 5-way switch and holds three
//    items built before it; kind 2 / >4 append a NULL item (kept as compiled).
//  * Some items get int stores at +0x80 / +0x48 after construction (roles UNRESOLVED), and one
//    submenu item ("Render Target Display...") is allocated before its menu.
//  * Modern clang initialises the guarded tables statically (no __cxa_guard calls) and lays out
//    the loops differently; otherwise the call sequence matches the image [V reloc comparison].
// 35 of 35 functions are reconstructed here.  Recorded with module gamelib/render
// (0x8b4ac0: gamelib/render/dev).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"        // RECON_ASSERTF
#include "unk/startup.h"       // g_1524a70, g_1524d10, g_177f750, PushAllocator, sub_0c6acc0
#include "unk/ndlib-io.h"      // g_179f820, sub_09ada40, Unk_CmdHandler, sub_09af9b0
#include "unk/ndlib-fx.h"      // g_179fe00 (includes unk/render.h)
#include "unk/level.h"         // Unk_DMenu*, g_181a770
#include "unk/sfx-process.h"   // g_1622210, sub_07219c0
#include "unk/bound-frame.h"   // UnkQ_InvRotate
#include "unk/dmenu.h"         // Unk_DMenuNode, sub_0bc98e0 (render-67)
#include "unk/spline.h"        // sub_0782d40 (render-67)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/render/dev/dmenu-render.cpp";

int sub_01316e0(char* buf, const char* fmt, ...);   // TU ~20: fixed-size (0x80) snprintf [I] (as in ss-instance.cpp)

// ---------------------------------------------------------------------------------------------
// TU data (.bss).

// {name, value} entry of the enum tables filled by the static initialiser (0x10 bytes) [V 0x8c0e9d].
struct Dmr_EnumEntry
{
    const char* m_name;
    int32_t     m_value;
};

// Render debug settings object, initialised by sub_08b2c60 (common-drawscript-init.cpp) and by the
// static initialiser (+0x16c).  INFERRED size: up to the next symbol, the command record.
U8 g_16942e0[0x1b8];
// Console command record of "reloadshaders".  INFERRED size (0x38, as the command table entries).
U8 g_1694498[0x38];
Dmr_EnumEntry g_1694b10[6];   // render-buffer stage names [V 0x8c0f16..0x8c0f84]
Dmr_EnumEntry g_1694c00[5];   // resolution names [V 0x8c0e9d..0x8c0ee5]

// Reader side of the background manager's +0x190 word (as in menu-selectgeo.cpp's file-local
// helpers) [V 0x8c0ad0..0x8c0b00].
static inline void Dmr_ReadLock(volatile int64_t* p)
{
    for (;;) {
        const int64_t v = *p & 0x7fffffffffffffffLL;
        if (__sync_val_compare_and_swap(p, v, v + 1) == v)
            break;
    }
    __builtin_ia32_lfence();
}
static inline void Dmr_ReadUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, 1);
}

static inline void Dmr_F32(U8* p, uint32_t off, float v) { *(float*)(p + off) = v; }
static inline void Dmr_U32(U8* p, uint32_t off, uint32_t v) { *(uint32_t*)(p + off) = v; }

// @func 0x008b2c60
// Initialises the render debug settings object (g_16942e0).  Stores in the image's order: the
// zeroed ranges overlap the stores before them [V 0x8b2c60..0x8b2e09].  Field roles UNRESOLVED;
// +0x40 / +0x48 point into the object (+0xdc / +0xa0).
void sub_08b2c60(void* pObj)
{
    U8* p = (U8*)pObj;
    memset(p, 0, 0xa0);
    *(const char**)(p + 0x08) = "Default";
    Dmr_U32(p, 0x10, 0);   // rodata 0x1136d70: (0, 0, 2, 1)
    Dmr_U32(p, 0x14, 0);
    Dmr_U32(p, 0x18, 2);
    Dmr_U32(p, 0x1c, 1);
    Dmr_U32(p, 0x20, 0);
    Dmr_U32(p, 0x24, 0);
    memset(p + 0x30, 0, 0x10);
    *(U8**)(p + 0x40) = p + 0xdc;
    *(U8**)(p + 0x48) = p + 0xa0;
    memset(p + 0xb8, 0, 0x20);
    memset(p + 0xa0, 0, 0x20);
    memset(p + 0x50, 0, 0x20);
    memset(p + 0x88, 0, 0x10);
    Dmr_F32(p, 0xa0, 1.0f);
    Dmr_F32(p, 0xa4, 1.0f);
    Dmr_F32(p, 0xa8, 1.0f);
    Dmr_U32(p, 0xb8, 0);
    Dmr_F32(p, 0xbc, -1.0f);
    Dmr_U32(p, 0xc0, 0);
    Dmr_U32(p, 0xd0, 8);
    Dmr_F32(p, 0xd8, 1.0f);
    memset(p + 0x148, 0, 0x20);
    memset(p + 0x13c, 0, 0x20);
    memset(p + 0x11c, 0, 0x20);
    memset(p + 0xfc, 0, 0x20);
    memset(p + 0xdc, 0, 0x20);
    Dmr_F32(p, 0xdc, 1.0f);
    Dmr_F32(p, 0xe0, 1.0f);
    Dmr_F32(p, 0xe4, 1.0f);
    Dmr_F32(p, 0xf4, 1.0f);
    Dmr_U32(p, 0xf8, 0);
    Dmr_U32(p, 0xfc, 0);
    Dmr_U32(p, 0x10c, 1);
    Dmr_F32(p, 0x118, 0.785398185f);   // rodata 0x1136d80: (pi/4, pi/4, 1, 1)
    Dmr_F32(p, 0x11c, 0.785398185f);
    Dmr_F32(p, 0x120, 1.0f);
    Dmr_F32(p, 0x124, 1.0f);
    Dmr_F32(p, 0x128, 1.0f);
    Dmr_F32(p, 0x12c, 1.0f);
    Dmr_F32(p, 0x13c, 1.0f);
    Dmr_U32(p, 0x140, 0);
    Dmr_U32(p, 0x144, 0);
    Dmr_U32(p, 0x154, 1);
    Dmr_F32(p, 0x160, 0.785398185f);
    Dmr_F32(p, 0x164, 0.785398185f);
    Dmr_F32(p, 0x168, 1.0f);
    p[0x16c] = 0;
}

// Item helpers of the animation menu (sub_08b2e20); each allocates, constructs and appends one
// item, as the image does inline.
static inline void Dmr_AddBool(Unk_DMenu* pMenu, const char* name, bool* pValue)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(it, name, pValue);
    sub_0a2dcc0(pMenu, it);
}
static inline void Dmr_AddSeparator(Unk_DMenu* pMenu)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);
}
static inline void Dmr_AddInt(Unk_DMenu* pMenu, const char* name, I32* pValue, I32 lo, I32 hi, I32 step,
                              I32 bigStep)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    Unk_DMenuIntPair range = { lo, hi };
    Unk_DMenuIntPair steps = { step, bigStep };
    sub_0a2aed0(it, name, pValue, &range, &steps);
    sub_0a2dcc0(pMenu, it);
}
static inline void Dmr_AddFloat(Unk_DMenu* pMenu, const char* name, float* pValue, float lo, float hi,
                                float step, float bigStep)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    Unk_DMenuFloatPair range = { lo, hi };
    Unk_DMenuFloatPair steps = { step, bigStep };
    sub_0a2ba30(it, name, pValue, &range, &steps);
    sub_0a2dcc0(pMenu, it);
}
static inline Unk_DMenu* Dmr_NewMenu(const char* name)
{
    Unk_DMenu* pMenu = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pMenu, name, 0, 0);
    return pMenu;
}
static inline void Dmr_AddSubMenu(Unk_DMenu* pMenu, const char* name, Unk_DMenu* pSub)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, name, pSub, NULL, 0);
    sub_0a2dcc0(pMenu, it);
}
static inline void Dmr_AddPlainFloat(Unk_DMenu* pMenu, const char* name, float* pValue)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2b960(it, name, sub_0a2bbd0, 8, "%.3f", pValue);
    sub_0a2dcc0(pMenu, it);
}

// Function-local static enum table of sub_08b2e20 (0x1694460, guard 0x1694490).  The guarded
// (dynamic) initialisation implies an element type with a constructor: INFERRED.
struct Dmr_EnumInit
{
    const char* m_name;
    int32_t     m_value;
    Dmr_EnumInit(const char* name, int32_t value) : m_name(name), m_value(value) {}
};

bool sub_08b4310(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08b4330(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08b4350(Unk_DMenuItem* it, I32 msg);   // defined below

// @func 0x008b2e20
// Builds the "Animation" menu (no caller in the database; INFERRED: called through a pointer)
// and appends it to pParent as "Animation..."; returns the new menu.  Every setting lives in
// g_1524d10 (bool bytes, ints and floats at the offsets below).  Submenus: "Execution Options",
// "Set Driven Key (SDK) Network" (with "Disable SDK Nodes": "Disable All" / "Enable All" and one
// item per bit 0..31 of g_1524d10 +0xdc, named "%u"), "Shape Streams", "Blend Shapes and Wrinkle
// Maps" and "Debug Options".
Unk_DMenu* sub_08b2e20(Unk_DMenu* pParent)
{
    U8* s = g_1524d10;
    Unk_DMenu* pAnim = Dmr_NewMenu("Animation");
    Dmr_AddBool(pAnim, "Draw Unskinned Meshes", (bool*)(s + 0x2e));
    Dmr_AddBool(pAnim, "Disable Animation", (bool*)(s + 0x2d));
    Dmr_AddBool(pAnim, "Debug Anim Streaming", (bool*)(s + 0xf9));
    Dmr_AddBool(pAnim, "Display Stats", (bool*)(s + 0x49));
    Dmr_AddBool(pAnim, "Validate Joint Cache", (bool*)(s + 0x50));
    Dmr_AddBool(pAnim, "Validate Single Instance Animations", (bool*)(s + 0x78));
    Dmr_AddBool(pAnim, "Validate Anim Table On Login/Logout", (bool*)(s + 0x79));
    Dmr_AddBool(pAnim, "Validate Looping Anims", (bool*)(s + 0x7a));
    Dmr_AddBool(pAnim, "Validate Prop Attachment", (bool*)(s + 0x7c));
    Dmr_AddBool(pAnim, "Validate Joint Ordering", (bool*)(s + 0x80));
    Dmr_AddBool(pAnim, "Validate Step Animations", (bool*)(s + 0x81));
    Dmr_AddBool(pAnim, "Warn About Missing Anims", (bool*)(s + 0x82));
    Dmr_AddBool(pAnim, "Dump Art Item Info On Login", (bool*)(s + 0x38));
    static Dmr_EnumInit s_sortMethods[3] = {
        Dmr_EnumInit("Name", 0), Dmr_EnumInit("Size", 1), Dmr_EnumInit(NULL, 0)
    };
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc0);
    sub_0a29d30(it, "Dump Art Item Info Sort Method", s_sortMethods, sub_0a29e90, (U64)(s + 0x3c), 0, 0);
    sub_0a2dcc0(pAnim, it);
    Dmr_AddBool(pAnim, "Dump Key Framed Joints", (bool*)(s + 0x40));
    Dmr_AddBool(pAnim, "Print Non-Add 30Hz Anims On Login", (bool*)(s + 0x41));
    Dmr_AddSeparator(pAnim);

    Unk_DMenu* pExec = Dmr_NewMenu("Execution Options");
    Dmr_AddBool(pExec, "Enable Anim Retargeting", (bool*)(s + 0xe5));
    Dmr_AddBool(pExec, "Show Retargeted Animations", (bool*)(s + 0xe7));
    Dmr_AddBool(pExec, "Enable Out-Of-Date Animation Retargeting", (bool*)(s + 0xe9));
    Dmr_AddBool(pExec, "Enable Out-Of-Date Mesh Retargeting", (bool*)(s + 0xea));
    Dmr_AddInt(pExec, "Num Times To Animate Objects", (I32*)(s + 0x44), 1, 100, 1, 10);
    Dmr_AddSubMenu(pAnim, "Execution Options...", pExec);

    Unk_DMenu* pSdk = Dmr_NewMenu("Set Driven Key (SDK) Network");
    Dmr_AddBool(pSdk, "Disable Custom SDK Nodes (Twist, Pose Reader)", (bool*)(s + 0xd3));
    Unk_DMenu* pNodes = Dmr_NewMenu("Disable SDK Nodes");
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2c830(it, "Disable All", sub_08b4310, 0, 0);
    sub_0a2dcc0(pNodes, it);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2c830(it, "Enable All", sub_08b4330, 0, 0);
    sub_0a2dcc0(pNodes, it);
    for (uint32_t i = 0; i != 0x20; ++i) {
        char name[0xc];
        snprintf(name, sizeof(name), "%u", i);
        it = (Unk_DMenuItem*)::operator new(0xa0);
        sub_0a29930(it, name, sub_08b4350, 0, i);   // +0x48 = bit index (read by sub_08b4350)
        sub_0a2dcc0(pNodes, it);
    }
    Dmr_AddSubMenu(pSdk, "Disable SDK Nodes...", pNodes);
    Dmr_AddSeparator(pSdk);
    Dmr_AddBool(pSdk, "Draw Twist Nodes", (bool*)(s + 0xd4));
    Dmr_AddBool(pSdk, "Draw Cone Angle (Pose Reader) Nodes", (bool*)(s + 0xd5));
    Dmr_AddInt(pSdk, "Draw Single Node Only (-1 = all)", (I32*)(s + 0xd8), -1, 100, 0, 0);
    Dmr_AddSubMenu(pAnim, "Set Driven Key (SDK) Network...", pSdk);

    Unk_DMenu* pShape = Dmr_NewMenu("Shape Streams");
    Dmr_AddBool(pShape, "Enable shape streaming", (bool*)(s + 0x10));
    Dmr_AddInt(pShape, "Select shape stream frame to display", (I32*)(s + 0x14), 0, 1999, 0, 0);
    Dmr_AddSubMenu(pAnim, "Shape Streams...", pShape);

    Unk_DMenu* pBlend = Dmr_NewMenu("Blend Shapes and Wrinkle Maps");
    Dmr_AddBool(pBlend, "Display Float Channels", (bool*)(s + 0x00));
    Dmr_AddBool(pBlend, "Disable Wrinklemaps and Blendshapes", (bool*)(s + 0x01));
    Dmr_AddFloat(pBlend, "Wrinklemap Pop Value", (float*)(s + 0x08), 1.0f, 100.0f, 0.0f, 0.0f);
    Dmr_AddInt(pBlend, "Arm wrinkle count", (I32*)(s + 0x0c), 0, 16, 0, 0);
    Dmr_AddSeparator(pBlend);
    Dmr_AddBool(pBlend, "Override Wrinklemap Values", (bool*)(s + 0x68));
    Dmr_AddFloat(pBlend, "Wrinklemap Value", (float*)(s + 0x6c), -1.0f, 1.0f, 0.1f, 0.1f);
    Dmr_AddBool(pBlend, "Override Wrinklemap Anim Values", (bool*)(s + 0x69));
    Dmr_AddFloat(pBlend, "Wrinklemap Anim Value", (float*)(s + 0x70), -1.0f, 1.0f, 0.1f, 0.1f);
    Dmr_AddBool(pBlend, "Override Wrinklemap Weight Values", (bool*)(s + 0x6a));
    Dmr_AddFloat(pBlend, "Wrinklemap Weight Value", (float*)(s + 0x74), -1.0f, 1.0f, 0.1f, 0.1f);
    Dmr_AddSeparator(pBlend);
    Dmr_AddBool(pBlend, "Display Blendshape Anims", (bool*)(s + 0x1a));
    Dmr_AddBool(pBlend, "Override Blendshape Values", (bool*)(s + 0x52));
    Dmr_AddPlainFloat(pBlend, "Blendshape 0 Value", (float*)(s + 0x54));
    Dmr_AddPlainFloat(pBlend, "Blendshape 1 Value", (float*)(s + 0x58));
    Dmr_AddPlainFloat(pBlend, "Blendshape 2 Value", (float*)(s + 0x5c));
    Dmr_AddPlainFloat(pBlend, "Blendshape 3 Value", (float*)(s + 0x60));
    Dmr_AddPlainFloat(pBlend, "Blendshape 4 Value", (float*)(s + 0x64));
    Dmr_AddBool(pBlend, "Simulate Wrinkle Maps On PPU", (bool*)(s + 0x42));
    Dmr_AddSubMenu(pAnim, "Blend Shapes and Wrinkle Maps...", pBlend);

    Unk_DMenu* pDebug = Dmr_NewMenu("Debug Options");
    Dmr_AddBool(pDebug, "Validate Cached Anim Lookups", (bool*)(s + 0xd1));
    Dmr_AddBool(pDebug, "Print Command List", (bool*)(s + 0x48));
    Dmr_AddBool(pDebug, "Capture This Frame", (bool*)(s + 0xf5));
    Dmr_AddBool(pDebug, "Verbose Anim Debug (TTY)", (bool*)(s + 0x53));
    it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2b960(it, "Master Anim Clock Scale", sub_0a2bbd0, 8, "%.3f", (float*)(s + 0x4c));
    sub_0a2bc70(it, 0.1f, 10.0f);   // rodata 0x1136e90 / 0x1136e94
    sub_0a2bce0(it, 0.1f, 1.0f);    // rodata 0x1136e90 / 0x1136e98
    sub_0a2dcc0(pDebug, it);
    Dmr_AddSeparator(pDebug);
    Dmr_AddBool(pDebug, "Disable Layers Fades", (bool*)(s + 0x2f));
    Dmr_AddBool(pDebug, "Disable Additives Layers", (bool*)(s + 0x30));
    Dmr_AddBool(pDebug, "Disable Additives Anims", (bool*)(s + 0x31));
    Dmr_AddBool(pDebug, "Disable Non-Base Layers", (bool*)(s + 0x32));
    Dmr_AddInt(pDebug, "Disable Layer Index (-1 = none)", (I32*)(s + 0x34), -1, 50, 0, 0);
    Dmr_AddSeparator(pDebug);
    Dmr_AddBool(pDebug, "Display Motion Blur Joints", (bool*)(s + 0x1b));
    Dmr_AddBool(pDebug, "Offset Motion Blur Joints", (bool*)(s + 0x1c));
    Dmr_AddFloat(pDebug, "X Offset", (float*)(s + 0x20), -10.0f, 10.0f, 0.1f, 1.0f);
    Dmr_AddFloat(pDebug, "Y Offset", (float*)(s + 0x24), -10.0f, 10.0f, 0.1f, 1.0f);
    Dmr_AddFloat(pDebug, "Z Offset", (float*)(s + 0x28), -10.0f, 10.0f, 0.1f, 1.0f);
    Dmr_AddBool(pDebug, "Enable CRC Checks", (bool*)(s + 0x83));
    Dmr_AddBool(pDebug, "Enable Anim Data Locking", (bool*)(s + 0x84));
    Dmr_AddSeparator(pDebug);
    Dmr_AddBool(pDebug, "Disable Ankle Vel Matching", (bool*)(s + 0xc2));
    Dmr_AddFloat(pDebug, "Ankle Vel Matching Spring Const", (float*)(s + 0xc4), 0.0f, 100.0f, 1.0f, 10.0f);
    Dmr_AddBool(pDebug, "Test Ankle Pose Matching", (bool*)(s + 0xc1));
    Dmr_AddBool(pDebug, "Disable Cached Joints (PPU)", (bool*)(s + 0xc3));
    Dmr_AddSeparator(pDebug);
    Dmr_AddBool(pDebug, "Draw Snapshot Heaps", (bool*)(s + 0xc8));
    Dmr_AddBool(pDebug, "Print Snapshot Heap Usage", (bool*)(s + 0xc9));
    Dmr_AddBool(pDebug, "Test Snapshot Relocation", (bool*)(s + 0xca));
    Dmr_AddBool(pDebug, "Reset Anim Align Cache", (bool*)(s + 0xeb));
    Dmr_AddBool(pDebug, "Debug Print Anim Align Cache", (bool*)(s + 0xec));
    Dmr_AddSeparator(pDebug);
    Dmr_AddBool(pDebug, "Display SkelTable", (bool*)(s + 0xe2));
    Dmr_AddBool(pDebug, "Display Retarget Memento Allocations", (bool*)(s + 0xe8));
    Dmr_AddSeparator(pDebug);
    Dmr_AddFloat(pDebug, "JointSet IK Blend", (float*)(s + 0xfc), 0.0f, 1.0f, 0.01f, 0.1f);
    Dmr_AddSubMenu(pAnim, "Debug Options...", pDebug);

    Dmr_AddSubMenu(pParent, "Animation...", pAnim);
    return pAnim;
}

// @func 0x008b4310
// Menu callback: on activation (msg 4) sets every bit of g_1524d10 +0xdc.
bool sub_08b4310(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg != 4)
        return false;
    *(uint32_t*)(g_1524d10 + 0xdc) = 0xffffffff;
    return true;
}

// @func 0x008b4330
// Menu callback: on activation clears g_1524d10 +0xdc.
bool sub_08b4330(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg != 4)
        return false;
    *(uint32_t*)(g_1524d10 + 0xdc) = 0;
    return true;
}

// @func 0x008b4350
// Menu callback for one bit of g_1524d10 +0xdc (the bit index is item +0x48): toggled on
// activation; returns whether it is set.  Bit indices above 31 give false.
bool sub_08b4350(Unk_DMenuItem* it, I32 msg)
{
    uint32_t bit = *(const uint32_t*)((const U8*)it + 0x48);
    if (bit <= 0x1f) {
        uint32_t mask = 1u << bit;
        uint32_t bits = *(uint32_t*)(g_1524d10 + 0xdc);
        if (msg == 4) {
            bits ^= mask;
            *(uint32_t*)(g_1524d10 + 0xdc) = bits;
        }
        return (bits & mask) != 0;
    }
    return false;
}

// @func 0x008b4390
// Menu callback: on activation (and when g_1526120 +0x76 is clear) adds a sample point for every
// background that has vis info: the camera position (sub_0adc2b0 on view 0 of the render manager)
// in the background's frame (render frame when sub_0c6acc0 reports a negative +0x38 byte, game
// frame otherwise) is tested with sub_0ae1b00 and, when accepted, sent as an SQL insert through
// the SQL proxy.  The result messages are formatted into a buffer that is not used further.
// Everything runs under allocation context 8.
bool sub_08b4390(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    Unk_AllocContext ctx = { 8 };
    PushAllocator(&ctx, "", 0, "");
    if (msg == 4 && g_1526120[0x76] == 0) {
        const Unk_RenderViewCtx* pView = (const Unk_RenderViewCtx*)g_177f750.m_18;
        const Unk_RenderCamera* pCamA = sub_0abb180(pView);
        const Unk_RenderCamera* pCamB = sub_0abb180(pView);
        Unk_VisProbeParams params;
        sub_0adc2b0(&params, (void*)pCamA, (void*)pCamB, NULL);
        const __m128 camPos = _mm_loadu_ps((const float*)params.m_00);

        Unk_BackgroundMgr* pMgr = (Unk_BackgroundMgr*)g_179fe00;
        Dmr_ReadLock(&pMgr->m_190);
        const int32_t count = (int32_t)pMgr->m_numBackgrounds;
        Dmr_ReadUnlock(&pMgr->m_190);
        for (int32_t i = 0; i != count; ++i) {
            Dmr_ReadLock(&pMgr->m_190);
            Unk_Background* pBg = pMgr->m_bgs[i];
            Dmr_ReadUnlock(&pMgr->m_190);

            Unk_VisInfo* pVis = pBg->m_0f8;
            if (pVis == NULL)
                continue;
            Unk_c6acc0_out info;
            bool ok = sub_0c6acc0(&info);
            const Unk_Vec4f* pLoc = (ok && info.field_38 < 0) ? &pBg->m_0b0 : &pBg->m_090;
            Unk_Vec4f localPos;
            _mm_storeu_ps(localPos.m, UnkQ_InvRotate(_mm_loadu_ps(pLoc[1].m),
                                                     _mm_sub_ps(camPos, _mm_loadu_ps(pLoc[0].m))));
            if (!sub_0ae1b00(pVis, &localPos))
                continue;

            ok = sub_0c6acc0(&info);
            pLoc = (ok && info.field_38 < 0) ? &pBg->m_0b0 : &pBg->m_090;
            float local[4];
            _mm_storeu_ps(local, UnkQ_InvRotate(_mm_loadu_ps(pLoc[1].m),
                                                _mm_sub_ps(camPos, _mm_loadu_ps(pLoc[0].m))));
            const double x = local[0];
            const double y = local[1];
            const double z = local[2];
            char query[0x200];
            sprintf(query, "insert into sample_point set level_id = '%s', x = %f, y = %f, z = %f\n", pBg->m_108,
                    x, y, z);
            alignas(8) U8 result[0x818];   // Unk_SqlProxyResult (simple_sql_proxy_client.cpp)
            char message[0x80];
            if (sub_09af9b0(query, (Unk_SqlProxyResult*)result) >= 0)
                sub_01316e0(message, "Point added at %f %f %f", x, y, z);
            else
                sub_01316e0(message, "ERROR: Point not added!");
        }
    }
    PopAllocator();
    return true;
}

// @func 0x008b46e0
// Menu callback that always returns true (no argument read).  INFERRED: callback signature.
bool sub_08b46e0(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    (void)msg;
    return true;
}

// @func 0x008b46f0
// Menu callback that always returns true (identical body to sub_08b46e0).
bool sub_08b46f0(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    (void)msg;
    return true;
}

// @func 0x008b4700
// Menu callback: on activation calls sub_0b2de00; always returns true.
bool sub_08b4700(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg == 4)
        sub_0b2de00();
    return true;
}

// @func 0x008b4720
// Menu callback: on activation calls sub_0b2de10; always returns true.
bool sub_08b4720(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg == 4)
        sub_0b2de10();
    return true;
}

// @func 0x008b4740
// Float-item callback: runs the float-item handler, and on activation also applies the new value
// to g_181a770 +0x20 through sub_0bcbaa0 and stores it there.  Returns the handler's result.
float sub_08b4740(Unk_DMenuItem* it, I32 msg, float value)
{
    float result = sub_0a2bbd0(it, msg, value);
    if (msg == 4) {
        sub_0bcbaa0((float*)(g_181a770 + 0x20), &value);
        *(float*)(g_181a770 + 0x20) = value;
    }
    return result;
}

// @func 0x008b4790 sym=_ZL17cmd_reloadshadersv
// Name: DB '$cmd::reloadshaders' [string-evidence: command "reloadshaders" registered by the
// static initialiser].  Reloads all shader groups (sub_0a98550).
static void cmd_reloadshaders()
{
    sub_0a98550();
}

Unk_DMenu* sub_08b4910();   // defined below

// @func 0x008b47a0
// Builds the "Rendering" menu: the "Optimization..." submenu (sub_08b4910), the float item
// "Motion Blur Triger Thresold" (sic) on g_181a770 +0x188 (range 0..20, steps 1 / 0.1) and the
// "Textures..." submenu with the bool item "Show Gpu Memory Usage" (g_181a770 +0xfb).
Unk_DMenu* sub_08b47a0()
{
    Unk_DMenu* pMenu = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pMenu, "Rendering", 0, 0);

    Unk_DMenu* pOpt = sub_08b4910();
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Optimization...", pOpt, NULL, 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2b960(it, "Motion Blur Triger Thresold", sub_0a2bbd0, 6, "%5.2f", (float*)(g_181a770 + 0x188));
    sub_0a2bc70(it, 0.0f, 20.0f);   // rodata 0x1136e9c
    sub_0a2bce0(it, 1.0f, 0.1f);    // rodata 0x1136ea0 / 0x1136ea4
    sub_0a2dcc0(pMenu, it);

    Unk_DMenu* pTex = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pTex, "Textures", 0, 0);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(it, "Show Gpu Memory Usage", (bool*)(g_181a770 + 0xfb));
    sub_0a2dcc0(pTex, it);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Textures...", pTex, NULL, 0);
    sub_0a2dcc0(pMenu, it);
    return pMenu;
}

// @func 0x008b4910
// Builds the "Optimization" menu: three bool items (g_181a770 +0x177 / +0x178 / +0x179) and two
// int items (range 0..1) on g_1a88070 +0x478 / +0x47c.
Unk_DMenu* sub_08b4910()
{
    Unk_DMenu* pMenu = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pMenu, "Optimization", 0, 0);

    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(it, "Using Hires Shadow Info From Render Settings", (bool*)(g_181a770 + 0x177));
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(it, "Enable Hires Sun Shadow Buffer", (bool*)(g_181a770 + 0x178));
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(it, "Enable Hires Local Shadow Buffer", (bool*)(g_181a770 + 0x179));
    sub_0a2dcc0(pMenu, it);

    U8* pSettings = (U8*)&g_1a88070;
    it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(it, "Enable Hires Sun Shadow Buffer (RenderSettings)", sub_0a29e90, 3, "%d",
                (I32*)(pSettings + 0x478), 0);
    sub_0a2b0a0(it, 1, 1);
    sub_0a2b040(it, 0, 1);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(it, "Enable Hires local Shadow Buffer (RenderSettings)", sub_0a29e90, 3, "%d",
                (I32*)(pSettings + 0x47c), 0);
    sub_0a2b0a0(it, 1, 1);
    sub_0a2b040(it, 0, 1);
    sub_0a2dcc0(pMenu, it);
    return pMenu;
}

// ---------------------------------------------------------------------------------------------
// sub_08b4ac0 (render-67): the "Rendering" debug menu.
//
// INFERRED: the item helpers below are a reading aid (as in tu_1278.cpp); the original has every
// item inline in sub_08b4ac0: operator new of the item size, the constructor, the range / step
// setters, then sub_0a2dcc0 [V].  Item sizes: bool / callback / function / submenu 0xa0, float /
// int 0xc8, enum 0xc0, separator 0x90, text 0x98, menu 0xb0 [V operator new].

static inline __attribute__((always_inline)) Unk_DMenu* R67_Menu(const char* name)
{
    Unk_DMenu* m = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(m, name, 0, 0);
    return m;
}
static inline __attribute__((always_inline)) void R67_Bool(Unk_DMenu* m, const char* name, bool* p)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29830(it, name, p);
    sub_0a2dcc0(m, it);
}
static inline __attribute__((always_inline)) Unk_DMenuItem* R67_NewBoolCb(const char* name, Unk_DMenuCallback cb,
                                                                       U64 data, U64 a)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, name, cb, data, a);
    return it;
}
static inline __attribute__((always_inline)) void R67_BoolCb(Unk_DMenu* m, const char* name, Unk_DMenuCallback cb,
                                                          U64 data, U64 a)
{
    sub_0a2dcc0(m, R67_NewBoolCb(name, cb, data, a));
}
static inline __attribute__((always_inline)) void R67_Func(Unk_DMenu* m, const char* name, Unk_DMenuCallback cb,
                                                        U64 data, U64 a)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2c830(it, name, cb, data, a);
    sub_0a2dcc0(m, it);
}
static inline __attribute__((always_inline)) void R67_SubMenu(Unk_DMenu* m, const char* name, Unk_DMenu* pSub)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, name, pSub, NULL, 0);
    sub_0a2dcc0(m, it);
}
static inline __attribute__((always_inline)) void R67_Separator(Unk_DMenu* m)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0x90);
    sub_0a29510(it);
    sub_0a2dcc0(m, it);
}
static inline __attribute__((always_inline)) void R67_Float(Unk_DMenu* m, const char* name, float* p, float lo,
                                                         float hi, float step, float fine)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    Unk_DMenuFloatPair range = { lo, hi };
    Unk_DMenuFloatPair steps = { step, fine };
    sub_0a2ba30(it, name, p, &range, &steps);
    sub_0a2dcc0(m, it);
}
static inline __attribute__((always_inline)) void R67_Int(Unk_DMenu* m, const char* name, I32* p, I32 lo, I32 hi,
                                                       I32 step, I32 fine)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    Unk_DMenuIntPair range = { lo, hi };
    Unk_DMenuIntPair steps = { step, fine };
    sub_0a2aed0(it, name, p, &range, &steps);
    sub_0a2dcc0(m, it);
}
// Item +0x80 / +0x48 stores done by hand after some constructors [V]; roles UNRESOLVED.
static inline __attribute__((always_inline)) void R67_SetI32(Unk_DMenuItem* it, uint32_t off, int32_t v)
{
    *(int32_t*)((U8*)it + off) = v;
}
// Formatted float items: constructor, then the setters in the order the image calls them.
static inline __attribute__((always_inline)) Unk_DMenuItem* R67_NewFloatFmt(const char* name, Unk_DMenuCallback cb,
                                                                         I32 width, const char* fmt, float* p)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2b960(it, name, cb, width, fmt, p);
    return it;
}
// steps only
static inline __attribute__((always_inline)) void R67_FloatFmtS(Unk_DMenu* m, const char* name, Unk_DMenuCallback cb,
                                                             I32 width, const char* fmt, float* p, float step,
                                                             float fine)
{
    Unk_DMenuItem* it = R67_NewFloatFmt(name, cb, width, fmt, p);
    sub_0a2bce0(it, step, fine);
    sub_0a2dcc0(m, it);
}
// range, then steps
static inline __attribute__((always_inline)) void R67_FloatFmt(Unk_DMenu* m, const char* name, Unk_DMenuCallback cb,
                                                            I32 width, const char* fmt, float* p, float lo, float hi,
                                                            float step, float fine)
{
    Unk_DMenuItem* it = R67_NewFloatFmt(name, cb, width, fmt, p);
    sub_0a2bc70(it, lo, hi);
    sub_0a2bce0(it, step, fine);
    sub_0a2dcc0(m, it);
}
// steps, then range
static inline __attribute__((always_inline)) void R67_FloatFmtSR(Unk_DMenu* m, const char* name,
                                                              Unk_DMenuCallback cb, I32 width, const char* fmt,
                                                              float* p, float step, float fine, float lo, float hi)
{
    Unk_DMenuItem* it = R67_NewFloatFmt(name, cb, width, fmt, p);
    sub_0a2bce0(it, step, fine);
    sub_0a2bc70(it, lo, hi);
    sub_0a2dcc0(m, it);
}
// steps, range, then the +0x80 int
static inline __attribute__((always_inline)) void R67_FloatFmtSR80(Unk_DMenu* m, const char* name,
                                                                Unk_DMenuCallback cb, I32 width, const char* fmt,
                                                                float* p, float step, float fine, float lo, float hi,
                                                                int32_t v80)
{
    Unk_DMenuItem* it = R67_NewFloatFmt(name, cb, width, fmt, p);
    sub_0a2bce0(it, step, fine);
    sub_0a2bc70(it, lo, hi);
    R67_SetI32(it, 0x80, v80);
    sub_0a2dcc0(m, it);
}
// steps, then the +0x80 int
static inline __attribute__((always_inline)) void R67_FloatFmtS80(Unk_DMenu* m, const char* name,
                                                               Unk_DMenuCallback cb, I32 width, const char* fmt,
                                                               float* p, float step, float fine, int32_t v80)
{
    Unk_DMenuItem* it = R67_NewFloatFmt(name, cb, width, fmt, p);
    sub_0a2bce0(it, step, fine);
    R67_SetI32(it, 0x80, v80);
    sub_0a2dcc0(m, it);
}
// Formatted int item: constructor, sub_0a2b0a0 (steps), sub_0a2b040 (range).
static inline __attribute__((always_inline)) void R67_IntFmt(Unk_DMenu* m, const char* name, Unk_DMenuCallback cb,
                                                          I32 width, const char* fmt, I32* p, U64 a, I32 s0, I32 s1,
                                                          I32 lo, I32 hi)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(it, name, cb, width, fmt, p, a);
    sub_0a2b0a0(it, s0, s1);
    sub_0a2b040(it, lo, hi);
    sub_0a2dcc0(m, it);
}
static inline __attribute__((always_inline)) Unk_DMenuItem* R67_NewEnum(const char* name, const void* pEntries,
                                                                     Unk_DMenuCallback cb, U64 data, U32 a, U64 b)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc0);
    sub_0a29d30(it, name, pEntries, cb, data, a, b);
    return it;
}
static inline __attribute__((always_inline)) void R67_Enum(Unk_DMenu* m, const char* name, const void* pEntries,
                                                        Unk_DMenuCallback cb, U64 data, U32 a, U64 b)
{
    sub_0a2dcc0(m, R67_NewEnum(name, pEntries, cb, data, a, b));
}
static inline __attribute__((always_inline)) void R67_Enum80(Unk_DMenu* m, const char* name, const void* pEntries,
                                                          Unk_DMenuCallback cb, U64 data, U32 a, U64 b, int32_t v80)
{
    Unk_DMenuItem* it = R67_NewEnum(name, pEntries, cb, data, a, b);
    R67_SetI32(it, 0x80, v80);
    sub_0a2dcc0(m, it);
}

// Constant item tables read by loops in sub_08b4ac0 (.data.rel.ro of this TU, 0x14e6070..0x14e6fb0).
struct Dmr67_NameValue { const char* m_name; int32_t m_value; };                       // 0x10
struct Dmr67_NamePtr   { const char* m_name; U8* m_p; };                               // 0x10
struct Dmr67_TuningEntry { const char* m_name; float* m_pValue; float m_step; float m_fine; };   // 0x18
// "Debug Technique" items: {name, mode}; NULL = separator [V relro 0x14e6070, 23 entries].
static const Dmr67_NameValue s_debugTechniques[23] = {
    { "Standard", 0 },
    { "Standard - No Shadow", 15 },
    { "Textures Only", 3 },
    { "Bumped Lighting", 1 },
    { "Flat Lighting", 2 },
    { "Tangent Normals", 4 },
    { "World Normals", 5 },
    { "View Normals", 50 },
    { "Vertex Normals", 6 },
    { "Vertex Tangents", 7 },
    { "Vertex Binormals", 8 },
    { "Final Per-Pixel Blend", 9 },
    { "Vertex Blend Value", 10 },
    { "Ambient Occlusion", 11 },
    { "Translucency Lighting", 12 },
    { "Lighting Error Color", 13 },
    { "Final Color", 16 },
    { "Diffuse Light", 17 },
    { "Specular Light Without Mask", 18 },
    { "Specular Light Mask", 19 },
    { "Specular Light With Mask", 20 },
    { NULL, 0 },
    { "Composite Layers", 21 },
};
// "Prime Shader" items: {name, mode} [V relro 0x14e61e0, 45 entries].
static const Dmr67_NameValue s_primeShaderModes[45] = {
    { "Is Prime Shader", 43 },
    { "Has Debug Features", 44 },
    { "Has Disabled Lighting Features", 45 },
    { "Has Non Dxt1 Textures", 46 },
    { "Has SunLight", 58 },
    { "Has Normal Map", 59 },
    { "Blend Costs", 60 },
    { "Detect Double Geometry", 51 },
    { "Diffuse Color", 22 },
    { "Specular Color", 23 },
    { "SunLight Shadow", 24 },
    { "Transparency", 25 },
    { "Lod Factor", 26 },
    { "Fadeout Factor", 27 },
    { "Ambient Light", 28 },
    { "Vertex Light", 29 },
    { "Vertex Light (flat normals)", 55 },
    { "Lightmaps", 30 },
    { "Lightmaps (flat normals)", 56 },
    { "Has Lightmaps", 48 },
    { "Lightmaps UVs", 52 },
    { "Dominant Dir", 57 },
    { "Has Dominant Dir", 54 },
    { "Foreground Ambient", 31 },
    { "Ambient Sss", 32 },
    { "Ambient Diffuse", 49 },
    { "SunLight Diffuse", 33 },
    { "InGameLights Diffuse", 34 },
    { "CutsceneLights Diffuse", 35 },
    { "RuntimeLights Diffuse", 36 },
    { "SunLight Specular", 37 },
    { "InGameLights Specular", 38 },
    { "CutsceneLights Specular", 39 },
    { "RuntimeLights Specular", 40 },
    { "Ambient Spec", 41 },
    { "Environment", 42 },
    { "Fog Debug", 53 },
    { "All Mips", 61 },
    { "Largest Mip Only", 62 },
    { "Texture Density", 63 },
    { "Texture Luminance", 64 },
    { "Texture Value", 65 },
    { "Texture Value Range", 66 },
    { "Is foreground", 67 },
    { "Lighting-Only", 47 },
};
// "Physical Shader" items: {name, mode}; NULL = separator [V relro 0x14e64b0, 83 entries].
static const Dmr67_NameValue s_physicalShaderModes[83] = {
    { "Standard", 0 },
    { "Textures Only", 3 },
    { "Bumped Lighting", 1 },
    { "Flat Lighting", 2 },
    { "Lighting Only (50% Gray)", 47 },
    { "Reflections", 23 },
    { "Has Lightmaps", 48 },
    { "Vertex Light", 29 },
    { "Lightmaps", 30 },
    { "Sun Light Only", 152 },
    { "Runtime Light Only", 153 },
    { "Ambient Light Only", 154 },
    { "Desaturated Lighting", 155 },
    { "Desaturate Final Image", 165 },
    { NULL, 0 },
    { "AO (Texture)", 124 },
    { "SSAO", 147 },
    { "AO (Texture + SSAO)", 11 },
    { "Ambient * AO", 49 },
    { "Ambient Light", 113 },
    { "Ambient Light - Flat Normals", 114 },
    { "Ambient Light Base", 115 },
    { "Ambient Light Directional", 116 },
    { "Dominant Direction", 57 },
    { "Environment", 120 },
    { "Environment Mirror", 166 },
    { "Reflection Occlusion", 146 },
    { NULL, 0 },
    { "Sun Light Diffuse", 118 },
    { "Sun Light Spec", 119 },
    { "Sun Light Shadow", 24 },
    { "Runtime Lights Diffuse", 131 },
    { "Runtime Lights Spec", 132 },
    { NULL, 0 },
    { "Standard - No Shadow", 15 },
    { "Standard - No Environment", 121 },
    { "Standard - No Translucency", 136 },
    { "Subsurface Light", 137 },
    { "Subsurface Blurred", 138 },
    { "Translucency", 12 },
    { "Fog Debug", 53 },
    { NULL, 0 },
    { "Tangent Normals", 4 },
    { "World Normals", 5 },
    { "Vertex Normals", 6 },
    { "Vertex Tangents", 7 },
    { "Vertex Binormals", 8 },
    { NULL, 0 },
    { "Metallic", 102 },
    { "Specular", 103 },
    { "Specular Tint", 104 },
    { "Roughness", 105 },
    { "Anisotropic", 107 },
    { "Sheen", 108 },
    { "Sheen Tint", 109 },
    { "Translucency", 125 },
    { "Thickness", 126 },
    { "Emissive", 127 },
    { "Displacement", 128 },
    { NULL, 0 },
    { "Vertex Color 0", 134 },
    { "Vertex Color 0 R", 156 },
    { "Vertex Color 0 G", 157 },
    { "Vertex Color 0 B", 158 },
    { "Vertex Color 1", 135 },
    { "Vertex Color 1 R", 159 },
    { "Vertex Color 1 G", 160 },
    { "Vertex Color 1 B", 161 },
    { "Maya UV Set 1", 140 },
    { "Maya UV Set 2", 141 },
    { "Maya UV Set 3", 142 },
    { "Wind Gust", 143 },
    { "Wind Low", 144 },
    { "Wind High", 145 },
    { "Wind R", 162 },
    { "Wind G", 163 },
    { "Wind B", 164 },
    { NULL, 0 },
    { "Is Physical Shader", 100 },
    { "Is Foreground", 148 },
    { "Is Character Shader", 149 },
    { "Is Backface", 151 },
    { "Number of Layers", 150 },
};
// "Shader Tuning" float items: {name, value, step, fine step} [V relro 0x14e69e0, 8 entries].
static const Dmr67_TuningEntry s_shaderTuningItems[8] = {
    { "debugVector0.x", &g_1a79ba0[0], 0.2f, 0.002f },
    { "debugVector0.y", &g_1a79ba0[1], 0.2f, 0.002f },
    { "debugVector0.z", &g_1a79ba0[2], 0.2f, 0.002f },
    { "debugVector0.w", &g_1a79ba0[3], 0.2f, 0.002f },
    { "debugVector1.x", &g_1a79ba0[4], 10.0f, 1.0f },
    { "debugVector1.y", &g_1a79ba0[5], 10.0f, 1.0f },
    { "debugVector1.z", &g_1a79ba0[6], 10.0f, 1.0f },
    { "debugVector1.w", &g_1a79ba0[7], 10.0f, 1.0f },
};
// "Debug Draw Options" bool items: {name, flag}; NULL = separator [V relro 0x14e6aa0, 26 entries].
static const Dmr67_NamePtr s_debugDrawItems[26] = {
    { "Insert Debug Strings into Push Buffer", g_1526120 + 0xa5 },
    { "Enable Wireframe", g_1526120 + 0x6e },
    { "Enable Point Mode", g_1526120 + 0x6f },
    { NULL, NULL },
    { "Disable Sunlight ShadowBuffer Draw", g_1526120 + 0x9c },
    { "Disable Local Light ShadowBuffer Draw", g_1526120 + 0x9d },
    { "Disable Snow/Rain Buffer Draw", g_1526120 + 0x9e },
    { "Disable Background Meshes", g_1526120 + 0xa6 },
    { "Disable Foreground Meshes", g_1526120 + 0xa7 },
    { "Disable Skinned Meshes", g_1526120 + 0xa8 },
    { "Disable Subsurface pass", g_1526120 + 0xae },
    { NULL, NULL },
    { "Draw Shadow Occluders", g_1526120 + 0x9f },
    { "Draw Reflection Geometry", g_1526120 + 0xa0 },
    { "Draw Local Shadow Occluders", g_1526120 + 0xa1 },
    { "Draw Rain/Snow Occluders", g_1526120 + 0xa2 },
    { "Draw Velocity Mblur Geometry", g_1526120 + 0xa3 },
    { "Draw Flashlight Bouncers", g_1526120 + 0xa4 },
    { NULL, NULL },
    { "Show Instance Bounding Sphere", g_1526120 + 0x92 },
    { "Show Instance Bounding Box", g_1526120 + 0x93 },
    { "  Show Only SubMesh Boxes", g_1526120 + 0x94 },
    { "  Show Only Selected SubMesh", g_1526120 + 0x95 },
    { "Show Sunlight Intensity", g_1526120 + 0xaf },
    { NULL, NULL },
    { "Disable Alphablend", g_1526120 + 0xb0 },
};
// "Render Target Display" bool items: {name, flag} [V relro 0x14e6e20, 57 entries].
static const Dmr67_NamePtr s_renderTargetItems[57] = {
    { "Enable Fullscreen View", g_181db24 + 0x1e },
    { "Show Shadow Buffers", g_181db24 + 0x0 },
    { "Show Shadow Info Buffer", g_181db24 + 0x8 },
    { "Show Cloud Shadow Buffer", g_181db24 + 0xb },
    { "Show Face Normal Buffer", g_181db24 + 0x9 },
    { "Show Oit Blur Shadow Buffer", g_181db24 + 0xa },
    { "Show Distortion Buffer", g_181db24 + 0x46 },
    { "Show Resolved Local Shadow Buffer", g_181db24 + 0xd },
    { "Show Runtime Light Diffuse Buffer", g_181db24 + 0x3c },
    { "Show Runtime Light Specular Buffer", g_181db24 + 0x3d },
    { "Show Runtime Vollight Buffer", g_181db24 + 0x3e },
    { "Show DOF Blur Buffer", g_181db24 + 0xc },
    { "Show Reflective Shadow Map Flux Buffer", g_181db24 + 0x3 },
    { "Show Reflective Shadow Map Normal Buffer", g_181db24 + 0x4 },
    { "Show Local shadow buffers", g_181db24 + 0x1 },
    { "Show Local spot shadow blur radius buffers", g_181db24 + 0x5 },
    { "Show Sunshadow Block Density Buffer", g_181db24 + 0x6 },
    { "Show Sunshadow Block Info Buffer", g_181db24 + 0x7 },
    { "Show Main Memory Ambient Occlusion", g_181db24 + 0x40 },
    { "Show Float Color Buffer", g_181db24 + 0x11 },
    { "Show Float Color Buffer After Oit", g_181db24 + 0x12 },
    { "Show Float Depth Buffer", g_181db24 + 0x13 },
    { "Show Float Depth Buffer (Linear)", g_181db24 + 0x14 },
    { "Show Opaque + Alpha Blend Depth", g_181db24 + 0x15 },
    { "Show Opaque + Alpha Blend Stencil", g_181db24 + 0x16 },
    { "Show Water Depth Buffer", g_181db24 + 0x17 },
    { "Show Stencil Buffer", g_181db24 + 0x18 },
    { "Show Water Bump buffer", g_181db24 + 0x30 },
    { "Show Gbuffer 0 (Base Color)", g_181db24 + 0x4e },
    { "Show Gbuffer 1 (Ws Normals)", g_181db24 + 0x4f },
    { "Show Gbuffer 2 (Light Dir)", g_181db24 + 0x50 },
    { "Show Specular IBL Buffer", g_181db24 + 0xe },
    { "Show Screen-Space Refl. Buffer", g_181db24 + 0xf },
    { "Show Screen-Space Bloom Buffer", g_181db24 + 0x1a },
    { "Show Ambient Shadows Buffer", g_181db24 + 0x1c },
    { "Show subsurface scattering buffer", g_181db24 + 0x20 },
    { "Show SS SS Depth", g_181db24 + 0x21 },
    { "Show SS SS Color", g_181db24 + 0x22 },
    { "Show Wetmask Mask", g_181db24 + 0x23 },
    { "Show Blood Mask", g_181db24 + 0x28 },
    { "Show Fullscreen Motion Blur", g_181db24 + 0x31 },
    { "Show Refraction Color", g_181db24 + 0x42 },
    { "Show Refraction Depth", g_181db24 + 0x43 },
    { "Show Reflection Color", g_181db24 + 0x44 },
    { "Show Reflection Depth", g_181db24 + 0x45 },
    { "Show Lens Flare Sun Shadow", g_181db24 + 0x32 },
    { "Show Lens Flare Screen", g_181db24 + 0x33 },
    { "Show Lens Flare Brightness", g_181db24 + 0x34 },
    { "Show Particle Downsampled Color Buffer", g_181db24 + 0x47 },
    { "Show Rain Occlusion Depth Buffer", g_181db24 + 0x48 },
    { "Show Radial Sample Buffer", g_181db24 + 0x41 },
    { "Show Reflective Shadowmap Diffuse Buffer", g_181db24 + 0x4a },
    { "Show Reflective Shadowmap Specular Buffer", g_181db24 + 0x4b },
    { "Show No Fog Zone Thickness Buffer", g_181db24 + 0x2 },
    { "Show Highlight Character Mask Buffer", g_181db24 + 0x4c },
    { "Show Highlight Buffer", g_181db24 + 0x4d },
    { "Show ObjectId Buffer", g_181db24 + 0x51 },
};

// Entry of the guarded visibility table of sub_08b4ac0 (0x18 bytes; 0x16945e0..0x16948c8)
// [V stores 0x8b71da..0x8b76b8].  The constructor makes the table dynamically initialised (guard):
// INFERRED source form.
struct Dmr67_VisEntry
{
    const char* m_name;   // +0x00
    int32_t     m_kind;   // +0x08: 0 bool, 1 int, 3 separator, 4 prebuilt item
    void*       m_p;      // +0x10: value pointer or item
    Dmr67_VisEntry(const char* name, int32_t kind, void* p) : m_name(name), m_kind(kind), m_p(p) {}
};

Unk_DMenu* sub_08bf970(const char* name, bool second);   // defined below
bool sub_08bf930(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08bf950(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08bf960(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08c0aa0(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08c0b90(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08c0cf0(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08c0d10(Unk_DMenuItem* it, I32 msg);   // defined below
bool sub_08c0d60(Unk_DMenuItem* it, I32 msg);   // defined below

// @func 0x008b4ac0
// Builds the "Rendering" debug menu and returns it (no caller in the database; INFERRED: called
// through a pointer).  Submenus in order: MsgCon, Frame Settings (Multisampling, Clear Color,
// Highres Frame Tiling, Neo Display), Mesh Compute Settings, Optimization (sub_08b4910), Debug
// (Context ...), Test, Debug Technique (Composite Layers, Prime Shader, Physical Shader), Shader
// Debug (sub_0aeea60, Shader Tuning), Visibility, Mesh Options (Debug Draw Options, sub_0ae3480,
// Fadeout by Distance, LOD ...), lighting / probes / runtime lights, Skydome Options (two cone-map
// cloud layers), Render Target Display, Shadows, post processing (sub_0ae5380), Fog / Sky Fog
// (sub_08bf970), Sun Volumetric Fog, Mesh Raycasting, Splines (sub_0782d40) and Scaleform.  The
// items were transcribed with a register-tracking pass over the disassembly; the loops, the
// guarded tables and the visibility switch were written by hand [V].
Unk_DMenu* sub_08b4ac0()
{
    U8* const pS = (U8*)&g_1a88070;
    Unk_DMenuItem* it;
    char layerName[0x80];   // INFERRED size: rbp-0x650, above the layer pointer pair at rbp-0x660
    Unk_DMenu* pM1 = R67_Menu("Rendering");
    Unk_DMenu* pM2 = R67_Menu("MsgCon");
    R67_Bool(pM2, "Draw World Axes", (bool*)(g_181a770 + 0x485));
    R67_Bool(pM2, "Draw World Axes (Camera Relative)", (bool*)(g_181a770 + 0x486));
    R67_Bool(pM2, "Disable Debug Rendering", (bool*)((U8*)g_1524a70.field_00 + 0x2e85));
    R67_Bool(pM2, "Disable FPS", (bool*)((U8*)g_1524a70.field_00 + 0x2e87));
    R67_Func(pM2, "Clear Msg Con Persistent", sub_08c0cf0, 0, 0);
    R67_Separator(pM2);
    R67_Bool(pM2, "Disable Msg Out", (bool*)((U8*)g_1524a70.field_00 + 0x2e88));
    R67_Bool(pM2, "Disable Msg Con", (bool*)((U8*)g_1524a70.field_00 + 0x2e89));
    R67_Bool(pM2, "Disable Msg Con Pauseable", (bool*)((U8*)g_1524a70.field_00 + 0x2e8a));
    R67_Bool(pM2, "Disable Msg Con Nonpauseable", (bool*)((U8*)g_1524a70.field_00 + 0x2e8b));
    R67_Bool(pM2, "Disable Msg Con Persistent", (bool*)((U8*)g_1524a70.field_00 + 0x2e8c));
    R67_Bool(pM2, "Disable Msg Err", (bool*)((U8*)g_1524a70.field_00 + 0x2e8d));
    R67_Bool(pM2, "Disable All Msg", (bool*)((U8*)g_1524a70.field_00 + 0x2e8e));
    R67_Bool(pM2, "Print Time In TTY", (bool*)((U8*)&g_153d930 + 0x12));
    R67_Float(pM2, "Msg Con Scale", (float*)((U8*)&g_153d930), 0.5f, 3.0f, 0.01f, 0.1f);
    R67_SubMenu(pM1, "MsgCon...", pM2);
    Unk_DMenu* pM3 = R67_Menu("Frame");
    R67_Func(pM3, "Toggle Mirror Mode", sub_08c0d10, 0, 0);
    R67_Bool(pM3, "Allow Screen Tear", (bool*)(g_181a770 + 0x30));
    R67_Bool(pM3, "Enable Async Compute", (bool*)(g_181a770 + 0x7d1));
    R67_Bool(pM3, "Enable Graphic Driver Check", (bool*)(g_181a770 + 0x154));
    R67_Int(pM3, "Num Frames In Flight (0 = No Overlay, -1 = Test)", (I32*)(g_181a770 + 0x7b8), -1, 2, 1, 1);
    R67_Int(pM3, "Num Gpu Frames In Flight", (I32*)(g_181a770 + 0x7bc), 0, 2, 1, 1);
    R67_Int(pM3, "Current Frame Lock", (I32*)(g_181a770 + 0x2c), 0, 16, 1, 1);
    R67_Int(pM3, "Default Frame Lock", (I32*)(g_181a770 + 0x28), 0, 16, 1, 1);
    R67_Bool(pM3, "Display Swap Graph", (bool*)(g_181a770 + 0xda));
    R67_Separator(pM3);
    R67_Bool(pM3, "Validate Gnm Contexts", (bool*)(g_181a770 + 0x7c0));
    R67_Bool(pM3, "Halt on Validate Fail", (bool*)(g_181a770 + 0x7c1));
    R67_Separator(pM3);
    R67_BoolCb(pM3, "Enable Chroma Key Mode (Bluescreen)", sub_0a298a0, (U64)(g_181a770 + 0x348), 0);
    Unk_DMenu* pM4 = R67_Menu("Switch on/off Multisampling");
    R67_BoolCb(pM4, "Switch off Multisample Antialias", sub_0a31be0, (U64)(g_181a770 + 0x248), 0);
    R67_BoolCb(pM4, "Switch on 2X Multisample Antialias", sub_0a31be0, (U64)(g_181a770 + 0x248), 1);
    R67_BoolCb(pM4, "Switch on 4X Multisample Antialias", sub_0a31be0, (U64)(g_181a770 + 0x248), 2);
    R67_SubMenu(pM3, "Switch on/off MultiSampling...", pM4);
    R67_BoolCb(pM3, "Switch on/off Edge Detection and Smooth", sub_0a298a0, (U64)(g_181a770 + 0x149), 0);
    Unk_DMenu* pM5 = R67_Menu("Clear Color");
    R67_Float(pM5, "Clear Color R", (float*)(pS + 0x108c), 0.0f, 1.0f, 0.001f, 0.5f);
    R67_Float(pM5, "Clear Color G", (float*)(pS + 0x1090), 0.0f, 1.0f, 0.001f, 0.5f);
    R67_Float(pM5, "Clear Color B", (float*)(pS + 0x1094), 0.0f, 1.0f, 0.001f, 0.5f);
    R67_Float(pM5, "Clear Color A", (float*)(pS + 0x1098), 0.0f, 1.0f, 0.001f, 0.5f);
    R67_SubMenu(pM3, "Clear Color...", pM5);
    Unk_DMenu* pM6 = R67_Menu("Highres Frame Tiling");
    R67_Int(pM6, "Screen Scale", (I32*)(g_181a770 + 0x48c), 1, 4, 0, 0);
    R67_Int(pM6, "Tile Number", (I32*)(g_181a770 + 0x490), -1, 64, 0, 0);
    R67_SubMenu(pM3, "Highres Frame Tiling...", pM6);
    R67_Separator(pM3);
    Unk_DMenu* pM7 = R67_Menu("Neo Display");
    it = (Unk_DMenuItem*)::operator new(0x98);
    sub_0a29670(it, "Screen Resolution", 0xffffc0c0, NULL);
    sub_0a2dcc0(pM7, it);
    R67_BoolCb(pM7, "1920x1080", sub_0a31be0, (U64)(g_181a770 + 0xf0), 8);
    R67_BoolCb(pM7, "2240x1260", sub_0a31be0, (U64)(g_181a770 + 0xf0), 7);
    R67_BoolCb(pM7, "2560x1440", sub_0a31be0, (U64)(g_181a770 + 0xf0), 6);
    R67_BoolCb(pM7, "2880x1620", sub_0a31be0, (U64)(g_181a770 + 0xf0), 5);
    R67_BoolCb(pM7, "3200x1800", sub_0a31be0, (U64)(g_181a770 + 0xf0), 4);
    R67_BoolCb(pM7, "3360x1890", sub_0a31be0, (U64)(g_181a770 + 0xf0), 3);
    R67_BoolCb(pM7, "3520x1980", sub_0a31be0, (U64)(g_181a770 + 0xf0), 2);
    R67_BoolCb(pM7, "3680x2070", sub_0a31be0, (U64)(g_181a770 + 0xf0), 1);
    R67_BoolCb(pM7, "3840x2160", sub_0a31be0, (U64)(g_181a770 + 0xf0), 0);
    R67_Separator(pM7);
    R67_BoolCb(pM7, "Use Checkerboard", sub_0a298a0, (U64)(g_181a770 + 0x7d0), 0);
    // Guarded static table at 0x1694b70 (guard 0x1694ba0) [V 8b584a].
    static Dmr_EnumInit s_enum_1694b70[3] = {
        Dmr_EnumInit("sRGB", 29),
        Dmr_EnumInit("RGB10A2", 101),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Enum(pM7, "Display Format", s_enum_1694b70, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_181a770 + 0x7d4), 0, 0);
    R67_Separator(pM7);
    R67_BoolCb(pM7, "HDR mode: Default (Use Menu Setting)", sub_0a31be0, (U64)(g_181a770 + 0x7e8), 0xffffffff);
    R67_BoolCb(pM7, "HDR mode: LDR image with TV in LDR mode", sub_0a31be0, (U64)(g_181a770 + 0x7e8), 0);
    R67_BoolCb(pM7, "HDR mode: LDR image with TV in HDR mode", sub_0a31be0, (U64)(g_181a770 + 0x7e8), 1);
    R67_BoolCb(pM7, "HDR mode: HDR image with TV in HDR mode", sub_0a31be0, (U64)(g_181a770 + 0x7e8), 2);
    R67_BoolCb(pM7, "HDR mode: LDR/HDR blend with TV in HDR mode", sub_0a31be0, (U64)(g_181a770 + 0x7e8), 3);
    R67_BoolCb(pM7, "HDR mode: Split Test LDR & LDR/HDR blend with TV in HDR mode", sub_0a31be0, (U64)(g_181a770 + 0x7e8), 4);
    R67_BoolCb(pM7, "HDR mode: Toggle On Joypad", sub_0a298a0, (U64)(g_181a770 + 0x7d8), 0);
    R67_Float(pM7, "HDR: Dislay LDR Brightness (in nits)", (float*)(g_181a770 + 0x7f0), 0.0f, 1000.0f, 1.0f, 10.0f);
    R67_Float(pM7, "HDR: LDR/HDR Blend Power", (float*)(g_181a770 + 0x7f4), 0.0f, 10.0f, 0.01f, 0.1f);
    R67_Float(pM7, "HDR: HDR-only Exposure Bias", (float*)(pS + 0xb28), -10.0f, 10.0f, 0.01f, 0.1f);
    R67_Separator(pM7);
    R67_BoolCb(pM7, "Use alpha unroll", sub_0a298a0, (U64)(g_181a770 + 0x800), 0);
    R67_BoolCb(pM7, "Toggle On High Detailed Mode", sub_0a298a0, (U64)(g_181a770 + 0x21d), 0);
    R67_Separator(pM7);
    // Guarded static table at 0x1694bb0 (guard 0x1694bf0) [V 8b5c7b].
    static Dmr_EnumInit s_enum_1694bb0[4] = {
        Dmr_EnumInit("Resolution", 0),
        Dmr_EnumInit("Framerate", 1),
        Dmr_EnumInit("Quality", 2),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Enum(pM7, "Neo Enhancements", s_enum_1694bb0, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_181a770 + 0x7fc), 0, 0);
    R67_SubMenu(pM3, "Neo Display...", pM7);
    R67_SubMenu(pM1, "Frame Settings...", pM3);
    Unk_DMenu* pM8 = R67_Menu("Mesh Deformation Options");
    R67_BoolCb(pM8, "Skinning by work-threads", sub_0a298a0, (U64)(&g_1a75a10), 0);
    it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(it, "Skinning Joint Threshold", (Unk_DMenuCallback)sub_0a29e90, 2, "%d", (I32*)&g_15383c0, 0);
    sub_0b6eb10();   // between the constructor and the range calls [V 0x8b5dcb]
    sub_0a2b040(it, 0, 0x400);
    sub_0a2b0a0(it, 100, 1);
    sub_0a2dcc0(pM8, it);
    R67_BoolCb(pM8, "Show Mesh Deformation Stats", sub_0a298a0, (U64)(&g_1a75a13), 0);
    R67_BoolCb(pM8, "Freeze Joints", sub_0a298a0, (U64)(&g_1a75a11), 0);
    R67_BoolCb(pM8, "Freeze Bounding Boxes", sub_0a298a0, (U64)(&g_1a75a12), 0);
    R67_BoolCb(pM8, "Recompute Normals", sub_0a298a0, (U64)(&g_15383c5), 0);
    R67_BoolCb(pM8, "Use Mask", sub_0a298a0, (U64)(&g_15383c4), 0);
    R67_BoolCb(pM8, "Debug Show Normals", sub_0a298a0, (U64)(&g_1a75a15), 0);
    R67_BoolCb(pM8, "Use Wind", sub_0a298a0, (U64)(&g_15383c6), 0);
    R67_SubMenu(pM1, "Mesh Compute Settings...", pM8);
    Unk_DMenu* pOpt = sub_08b4910();
    R67_SubMenu(pM1, "Optimization...", pOpt);
    Unk_DMenu* pM9 = R67_Menu("Debug");
    Unk_DMenu* pM10 = R67_Menu("Context");
    R67_Bool(pM10, "Submit Contexts At End Of Frame", (bool*)(g_181a770 + 0x32));
    R67_Bool(pM10, "Enable Batched Context Submission", (bool*)(g_181a770 + 0x33));
    R67_Bool(pM10, "Enable Synchronous Submission", (bool*)(g_181a770 + 0x34));
    R67_Bool(pM10, "Enable Context Validation", (bool*)(g_181a770 + 0x35));
    R67_Bool(pM10, "Enable Context Instrumentation", (bool*)(g_181a770 + 0xc8));
    R67_Bool(pM10, "Enable Draw Call Instrumentation", (bool*)(g_181a770 + 0xc9));
    R67_Bool(pM10, "Enable Context Markers", (bool*)(g_1526120 + 0xa5));
    R67_Bool(pM10, "Enable Command Buffer Pointer Validation", (bool*)(g_181a770 + 0xca));
    R67_Separator(pM10);
    R67_Bool(pM10, "Corrupt Random Shader Program", (bool*)(g_181a770 + 0xcb));
    R67_Bool(pM10, "Corrupt Random Buffer Resource", (bool*)(g_181a770 + 0xcc));
    R67_Bool(pM10, "Corrupt Random Texture Resource", (bool*)(g_181a770 + 0xcd));
    R67_Bool(pM10, "Corrupt Random Label Address", (bool*)(g_181a770 + 0xce));
    R67_Separator(pM10);
    R67_Bool(pM10, "Print Context Overviews", (bool*)(g_181a770 + 0x36));
    R67_Int(pM10, "Selected Context Index", (I32*)(g_181a770 + 0x38), 0, 1000, 1, 10);
    R67_Bool(pM10, "Print Selected Context Details", (bool*)(g_181a770 + 0x3c));
    R67_Bool(pM10, "Print Selected Context Details (Pm4Dump)", (bool*)(g_181a770 + 0x3d));
    R67_Bool(pM10, "Print Selected Context Draw Calls", (bool*)(g_181a770 + 0x3e));
    R67_Bool(pM10, "Analyze Selected Context", (bool*)(g_181a770 + 0x3f));
    R67_Bool(pM10, "Enable TAG_GPU String Decoding", (bool*)(g_181a770 + 0x40));
    R67_SubMenu(pM9, "Context...", pM10);
    R67_Bool(pM9, "Enable Frame Replay", (bool*)(g_181a770 + 0xcf));
    R67_Int(pM9, "Times To Replay Frame", (I32*)(g_181a770 + 0xd0), 0, 10, 1, 1);
    R67_Bool(pM9, "Allow Non-SRT Shaders", (bool*)(g_181a770 + 0xd4));
    R67_Bool(pM9, "Enable Shader Scratch Buffers", (bool*)(g_181a770 + 0xd7));
    R67_Bool(pM9, "Clear Buffers On Create", (bool*)(g_181a770 + 0xd8));
    R67_Func(pM9, "Print Shader Pool", sub_08c0d60, 0, 0);
    R67_SubMenu(pM1, "Debug...", pM9);
    Unk_DMenu* pM11 = R67_Menu("Statistics");
    R67_Bool(pM11, "Show NDGI resource usage", (bool*)(g_181a770 + 0xfc));
    R67_Bool(pM11, "Enable NdgiReference Debug Names", (bool*)(g_181a770 + 0xfd));
    R67_Func(pM11, "Print NDGI Texture Map 2Ds", sub_08b4700, 0, 0);
    R67_Func(pM11, "Print NDGI Texture Map 2D Debug Name Duplicates", sub_08b4720, 0, 0);
    R67_SubMenu(pM1, "Stats...", pM11);
    R67_Bool(pM1, "Render Pause", (bool*)((U8*)g_1524a70.field_00 + 0x2ea0));
    R67_Bool(pM1, "Enable Main Draw", (bool*)(g_181a770 + 0x6df));
    R67_Bool(pM1, "Disable No Hide Debug", (bool*)((U8*)g_1524a70.field_00 + 0x2e86));
    R67_Bool(pM1, "Enable OIT Assert", (bool*)(g_181a770 + 0x6ec));
    R67_Separator(pM1);
    sub_0bc98e0((Unk_DMenuNode*)pM1);
    R67_Separator(pM1);
    Unk_DMenu* pM12 = R67_Menu("Test");
    R67_BoolCb(pM12, "Test Cubemap", sub_0a298a0, (U64)(g_181a770 + 0x6ed), 0);
    // Guarded static table at 0x16944a0 (guard 0x16944e0) [V 8b6865].
    static Dmr_EnumInit s_enum_16944a0[4] = {
        Dmr_EnumInit("Normal", -1),
        Dmr_EnumInit("Force Off", 0),
        Dmr_EnumInit("Force On", 1),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Enum(pM12, "Force Instance AO", s_enum_16944a0, (Unk_DMenuCallback)sub_0a29e90, (U64)(&g_15206bc), 0, 0);
    R67_SubMenu(pM1, "Test...", pM12);
    R67_Separator(pM1);
    // Guarded static table at 0x16944f0 (guard 0x1694570) [V 8b69e9].
    static Dmr_EnumInit s_enum_16944f0[8] = {
        Dmr_EnumInit("Default (none)", 0),
        Dmr_EnumInit("Show Instances", 1),
        Dmr_EnumInit("Show Materials", 2),
        Dmr_EnumInit("Show Std Pass VGPRs", 3),
        Dmr_EnumInit("Show Std Pass SGPRs", 4),
        Dmr_EnumInit("Show Grid", 5),
        Dmr_EnumInit("Show Book", 6),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Enum(pM1, "Debug Draw Mode", s_enum_16944f0, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_1526120 + 0x98), 0, 0);
    R67_Func(pM1, "Reload Ingame Shaders", sub_08bf930, 0, 0);
    Unk_DMenu* pM13 = R67_Menu("Debug Technique");
    for (int i = 0; i != 23; ++i) {   // [V 0x8b6aaa..0x8b6b29; the NULL test is folded into i == 21]
        if (s_debugTechniques[i].m_name == NULL) {
            R67_Separator(pM13);
        } else {
            it = R67_NewBoolCb(s_debugTechniques[i].m_name, sub_0a31c80, (U64)(g_1526120 + 0x54), 0);
            R67_SetI32(it, 0x48, s_debugTechniques[i].m_value);
            sub_0a2dcc0(pM13, it);
        }
    }
    Unk_DMenu* pM14 = R67_Menu("Composite Layers");
    R67_BoolCb(pM14, "Reset Layers", sub_08b46e0, (U64)(pM14), 0);
    R67_SubMenu(pM13, "Select Layers...", pM14);
    Unk_DMenu* pM15 = R67_Menu("Prime Shader");
    for (int i = 0; i != 45; ++i) {   // [V 0x8b6be0..0x8b6c29]
        it = R67_NewBoolCb(s_primeShaderModes[i].m_name, sub_0a31c80, (U64)(g_1526120 + 0x54), 0);
        R67_SetI32(it, 0x48, s_primeShaderModes[i].m_value);
        sub_0a2dcc0(pM15, it);
    }
    R67_Separator(pM13);
    R67_SubMenu(pM13, "Prime Shader...", pM15);
    Unk_DMenu* pM16 = R67_Menu("Physical Shader");
    for (int i = 0; i != 83; ++i) {   // [V 0x8b6cb0..0x8b6d2b]
        if (s_physicalShaderModes[i].m_name == NULL) {
            R67_Separator(pM16);
        } else {
            it = R67_NewBoolCb(s_physicalShaderModes[i].m_name, sub_0a31c80, (U64)(g_1526120 + 0x54), 0);
            R67_SetI32(it, 0x48, s_physicalShaderModes[i].m_value);
            sub_0a2dcc0(pM16, it);
        }
    }
    R67_BoolCb(pM16, "Disable Lightmaps", sub_0a298a0, (U64)(g_181a770 + 0x69c), 0);
    R67_SubMenu(pM13, "Physical Shader...", pM16);
    R67_BoolCb(pM13, "Disable Lightmaps", sub_0a298a0, (U64)(g_181a770 + 0x69c), 0);
    R67_SubMenu(pM1, "Debug Technique...", pM13);
    R67_BoolCb(pM1, "Enable Surfer Probe", sub_0a298a0, (U64)(&g_181b1dc), 0);
    R67_BoolCb(pM1, "  Lock Surfer Probe (for debugging)", sub_0a298a0, (U64)(&g_181db20), 0);
    Unk_DMenu* pM17 = R67_Menu("Shader Debug");
    sub_0aeea60(pM17);
    Unk_DMenu* pM18 = R67_Menu("Shader Tuning");
    for (int i = 0; i != 8; ++i)   // [V 0x8b6ee0..0x8b6f39]
        R67_FloatFmtS(pM18, s_shaderTuningItems[i].m_name, sub_0a2bbd0, 8, "%.3f", s_shaderTuningItems[i].m_pValue,
                      s_shaderTuningItems[i].m_step, s_shaderTuningItems[i].m_fine);
    R67_SubMenu(pM17, "Shader Tuning...", pM18);
    R67_Func(pM17, "Patch Material", sub_08bf950, 0, 0);
    R67_SubMenu(pM1, "Shader Debug...", pM17);
    R67_Bool(pM17, "Show Cbuffer Timings", (bool*)(g_181a770 + 0x35c));
    R67_Separator(pM1);
    Unk_DMenu* pM19 = R67_Menu("Visibility");
    // Guarded static table at 0x1694580 (guard 0x16945d0) [V 8b70eb].
    static Dmr_EnumInit s_enum_1694580[5] = {
        Dmr_EnumInit("None", 0),
        Dmr_EnumInit("All", 1),
        Dmr_EnumInit("Single Level", 2),
        Dmr_EnumInit("Single Volume", 3),
        Dmr_EnumInit(NULL, 0),
    };
    Unk_DMenuItem* pVisMode = (Unk_DMenuItem*)::operator new(0xc0);
    sub_0a29d30(pVisMode, "Vis Display Mode", s_enum_1694580, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_1526120 + 0x80), 0, 0);
    Unk_DMenuItem* pAddVisPoint = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2c830(pAddVisPoint, "Add Vis Point", (Unk_DMenuCallback)sub_08b4390, 0, 0);
    Unk_DMenu* pM20 = R67_Menu("Enable Level");
    Unk_DMenuItem* pEnableLevel = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(pEnableLevel, "Enable Level...", pM20, sub_0ae3420, 0);
    // Guarded static table at 0x16945e0 (guard 0x16948c8) [V 0x8b71a3..0x8b76bf]: {name, kind, pointer}
    // entries; three entries hold the items built just above.
    static Dmr67_VisEntry s_visItems[31] = {
        Dmr67_VisEntry("Disable all visibility", 0, g_1526120 + 0x77),
        Dmr67_VisEntry("Disable main camera visibility only", 0, g_1526120 + 0x78),
        Dmr67_VisEntry("Disable shadow visibility only", 0, g_1526120 + 0x79),
        Dmr67_VisEntry("Disable reflection visibility only", 0, g_1526120 + 0x7a),
        Dmr67_VisEntry("Freeze view frustum", 0, g_1526120 + 0x75),
        Dmr67_VisEntry("Freeze visibility", 0, g_1526120 + 0x71),
        Dmr67_VisEntry("Use game cam for visibility", 0, g_1526120 + 0x72),
        Dmr67_VisEntry("Do NOT put vis point on near plane", 0, g_1526120 + 0x73),
        Dmr67_VisEntry("Use shadow visibility", 0, g_1526120 + 0x74),
        Dmr67_VisEntry("Draw shadow visibility cell", 0, g_1526120 + 0x7b),
        Dmr67_VisEntry("Draw cell vis bits", 0, g_1526120 + 0x90),
        Dmr67_VisEntry("Show Instance Bounding Boxes", 0, g_1526120 + 0x93),
        Dmr67_VisEntry("Disable Background Meshes", 0, g_1526120 + 0xa6),
        Dmr67_VisEntry("Enable Levels...", 4, pEnableLevel),
        Dmr67_VisEntry(NULL, 3, NULL),
        Dmr67_VisEntry("Vis Display Mode", 4, pVisMode),
        Dmr67_VisEntry("Level Number", 1, g_1526120 + 0x88),
        Dmr67_VisEntry("Cell Number", 1, g_1526120 + 0x8c),
        Dmr67_VisEntry(NULL, 3, NULL),
        Dmr67_VisEntry("Draw Vis Camera Pos", 0, g_1526120 + 0x7c),
        Dmr67_VisEntry("Hide NoVisBits Boxes", 0, g_1526120 + 0xa9),
        Dmr67_VisEntry("Hide Boxes Not Containing Camera", 0, g_1526120 + 0xaa),
        Dmr67_VisEntry("Hide Volumes", 0, g_1526120 + 0xab),
        Dmr67_VisEntry("Hide Cells", 0, g_1526120 + 0xac),
        Dmr67_VisEntry("Draw Levels Outside Vis", 0, g_1526120 + 0xad),
        Dmr67_VisEntry("Add Vis Point", 4, pAddVisPoint),
        Dmr67_VisEntry(NULL, 3, NULL),
        Dmr67_VisEntry("Draw FG cull info", 0, g_1526120 + 0x91),
        Dmr67_VisEntry(NULL, 3, NULL),
        Dmr67_VisEntry("Display anti cheat visibility", 0, g_1526120 + 0xb1),
        Dmr67_VisEntry("Freeze  anti cheat visibility", 0, g_1526120 + 0xb2),
    };
    // Kind 0 bool, 1 int (range and steps {0, 0}), 3 separator, 4 prebuilt item; kind 2 and
    // anything above 4 append a NULL item [V jump table 0x1136f10, 0x8b76e0..0x8b77b6].
    for (int i = 0; i != 31; ++i) {
        Unk_DMenuItem* pItem = NULL;
        switch (s_visItems[i].m_kind) {
        case 0:
            pItem = (Unk_DMenuItem*)::operator new(0xa0);
            sub_0a29830(pItem, s_visItems[i].m_name, (bool*)s_visItems[i].m_p);
            break;
        case 1: {
            pItem = (Unk_DMenuItem*)::operator new(0xc8);
            Unk_DMenuIntPair range = { 0, 0 };
            Unk_DMenuIntPair steps = { 0, 0 };
            sub_0a2aed0(pItem, s_visItems[i].m_name, (I32*)s_visItems[i].m_p, &range, &steps);
            break;
        }
        case 3:
            pItem = (Unk_DMenuItem*)::operator new(0x90);
            sub_0a29510(pItem);
            break;
        case 4:
            pItem = (Unk_DMenuItem*)s_visItems[i].m_p;
            break;
        }
        sub_0a2dcc0(pM19, pItem);
    }
    R67_SubMenu(pM1, "Visibility...", pM19);
    Unk_DMenu* pM21 = R67_Menu("Mesh Options");
    R67_Bool(pM21, "Show Render Stats", (bool*)(g_181a770 + 0xdb));
    R67_Bool(pM21, "Show FPS Histogram", (bool*)(g_181a770 + 0xdc));
    R67_Func(pM21, "Reset FPS Histogram", sub_08bf960, 0, 0);
    R67_Separator(pM21);
    Unk_DMenu* pM22 = R67_Menu("Debug Draw Options");
    for (int i = 0; i != 26; ++i) {   // [V 0x8b7900..0x8b795b; the NULL test is folded into mask 0x1040808]
        if (s_debugDrawItems[i].m_name == NULL)
            R67_Separator(pM22);
        else
            R67_Bool(pM22, s_debugDrawItems[i].m_name, (bool*)s_debugDrawItems[i].m_p);
    }
    R67_FloatFmt(pM22, "Override Near Dist", (Unk_DMenuCallback)sub_08b4740, 6, "%5.2f", (float*)(pS + 0x10f0), 0.0f, 10.0f, 0.1f, 0.01f);
    R67_FloatFmt(pM22, "Global Near Dist", (Unk_DMenuCallback)sub_08b4740, 6, "%5.2f", (float*)(g_181a770 + 0x20), 0.01f, 100.0f, 0.1f, 0.01f);
    R67_Float(pM22, "Reflection Far Distance", (float*)(pS + 0x1084), 0.0f, 1000.0f, 0.1f, 1.0f);
    R67_SubMenu(pM21, "Debug Draw Options...", pM22);
    sub_0ae3480(pM21);
    Unk_DMenu* pM23 = R67_Menu("Fadeout by Distance");
    R67_Bool(pM23, "Enable Global Fadeout Control", (bool*)(g_181a770 + 0x380));
    R67_Float(pM23, "Fadeout Start Distance", (float*)(g_181a770 + 0x384), 0.5f, 2000.0f, 0.1f, 10.0f);
    R67_Float(pM23, "Fadeout End Distance", (float*)(g_181a770 + 0x388), 0.5f, 2000.0f, 0.1f, 10.0f);
    R67_Float(pM23, "Fade Multiplier", (float*)(g_181a770 + 0x38c), 1.0f, 100.0f, 0.01f, 0.1f);
    R67_Bool(pM23, "Display Fadeout Ruler", (bool*)(g_181a770 + 0x394));
    R67_Float(pM23, "Fadeout Ruler Distance", (float*)(g_181a770 + 0x398), -5.0f, 10.0f, 0.01f, 0.1f);
    R67_SubMenu(pM21, "Fadeout by Distance...", pM23);
    Unk_DMenu* pM24 = R67_Menu("LOD Options");
    R67_Bool(pM24, "Enable Global Shader Lod Override", (bool*)(g_181a770 + 0x36c));
    R67_Float(pM24, "Shader Lod0 Distance", (float*)(g_181a770 + 0x370), 1.0f, 2000.0f, 1.0f, 10.0f);
    R67_Float(pM24, "Shader Lod1 Distance", (float*)(g_181a770 + 0x374), 1.0f, 2000.0f, 1.0f, 10.0f);
    R67_Separator(pM24);
    R67_Int(pM24, "Lock Foreground LOD (-1 = don't lock)", (I32*)(&g_1526060), -1, 15, 1, 1);
    R67_Float(pM24, "Foreground LOD Distance Offset (m)", (float*)(&g_180cb94), -100.0f, 100.0f, 0.5f, 5.0f);
    R67_Float(pM24, "Foreground LOD Distance Scale", (float*)(&g_1526070), -100.0f, 100.0f, 0.5f, 5.0f);
    R67_Int(pM24, "Foreground LOD split-screen tweak", (I32*)(&g_1526064), 0, 3, 1, 1);
    R67_Bool(pM24, "Draw Foreground LOD Vis Spheres", (bool*)(g_181a770 + 0x698));
    R67_Separator(pM24);
    R67_Bool(pM24, "Enable BG Lods", (bool*)(g_181a770 + 0x69a));
    R67_Bool(pM24, "Display BG Lods debug", (bool*)(g_181a770 + 0x699));
    R67_SubMenu(pM21, "LOD Options...", pM24);
    R67_Separator(pM21);
    R67_Bool(pM21, "Debug Look Resolution (User2 TTY)", (bool*)(&g_1a8b02d));
    R67_Bool(pM21, "Show Look Resolution Ids (User2 TTY)", (bool*)(&g_1a8b02e));
    R67_Int(pM21, "Look Randomizer (-1 = default)", (I32*)(g_181a770 + 0x744), -1, 2147483647, 1, 10);
    R67_Bool(pM21, "Auto-Increment Look Randomizer", (bool*)(g_181a770 + 0x748));
    R67_Separator(pM21);
    R67_Bool(pM21, "Render Only Selected Game Objects", (bool*)(g_1526120 + 0x70));
    R67_Int(pM21, "Show Mesh Part Index (-1 = all)", (I32*)(&g_1526074), -1, 15, 1, 1);
    R67_SubMenu(pM1, "Mesh Options...", pM21);
    Unk_DMenu* pM25 = R67_Menu("Textures");
    R67_Bool(pM25, "Force Full Resolution Textures", (bool*)(g_181a770 + 0x758));
    R67_Bool(pM25, "Show Gpu Memory Usage", (bool*)(g_181a770 + 0xfb));
    R67_Bool(pM25, "Show Missing Texture Warnings", (bool*)(g_181a770 + 0x6e6));
    // Guarded static table at 0x16948d0 (guard 0x1694940) [V 8b83ec].
    static Dmr_EnumInit s_enum_16948d0[7] = {
        Dmr_EnumInit("NoAniso", -1),
        Dmr_EnumInit("Aniso1", 0),
        Dmr_EnumInit("Aniso2", 1),
        Dmr_EnumInit("Aniso4", 2),
        Dmr_EnumInit("Aniso8", 3),
        Dmr_EnumInit("Aniso16", 4),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Enum(pM25, "Anisotropy Mode", s_enum_16948d0, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_181a770 + 0x37c), 0, 0);
    R67_Float(pM25, "Texture Bias", (float*)(g_181a770 + 0x378), -16.0f, 16.0f, 0.1f, 1.0f);
    R67_Bool(pM25, "Texture Browser", (bool*)(g_181a770 + 0x7c9));
    Unk_DMenu* pM26 = R67_Menu("Texture Streaming");
    R67_Bool(pM26, "Pause Texture Streaming", (bool*)(g_181a770 + 0x7c7));
    R67_Bool(pM26, "Display Loaded Dictionaries", (bool*)(g_181a770 + 0x7c2));
    R67_Bool(pM26, "Log Textures at Dictionary Login", (bool*)(g_181a770 + 0x7c3));
    R67_Bool(pM26, "Flush High Mips", (bool*)(g_181a770 + 0x7c4));
    R67_Bool(pM26, "Constant Flush Random High Mips", (bool*)(g_181a770 + 0x7c5));
    R67_Bool(pM26, "Enable Texture Validation", (bool*)(g_181a770 + 0x7c6));
    R67_Bool(pM26, "Display Loaded Textures Status", (bool*)(g_181a770 + 0x7c8));
    R67_Bool(pM26, "Display Textures MissingHighMip", (bool*)(g_181a770 + 0x7ca));
    R67_Bool(pM26, "Dump Texture Streamer State", (bool*)(g_181a770 + 0x7cb));
    R67_Bool(pM26, "Dump Textures Missing a High Mip", (bool*)(g_181a770 + 0x7cc));
    R67_SubMenu(pM25, "Texture Streaming...", pM26);
    R67_SubMenu(pM1, "Textures...", pM25);
    Unk_DMenu* pM27 = R67_Menu("Light Options");
    Unk_DMenu* pM28 = R67_Menu("Light Debug Options");
    R67_Bool(pM28, "Enable Foreground Light Env Spu", (bool*)(g_181a770 + 0x17a));
    R67_Bool(pM28, "Enable Screen Space Ambient Occlusion", (bool*)(g_181a770 + 0x14b));
    R67_Bool(pM28, "Use New Ssao", (bool*)(g_181a770 + 0x14c));
    R67_Bool(pM28, "Enable Default Light", (bool*)(g_181a770 + 0x6d8));
    R67_Bool(pM28, "Enable Directional Lights", (bool*)(g_181a770 + 0x6d5));
    R67_Bool(pM28, "Enable Point/Spot Lights", (bool*)(g_181a770 + 0x6d4));
    R67_Bool(pM28, "Enable Projector Light", (bool*)(g_181a770 + 0x6d6));
    R67_Bool(pM28, "Enable Ambient Light", (bool*)(g_181a770 + 0x6d7));
    R67_BoolCb(pM28, "Suppress Sunlight Warning", sub_0a317c0, (U64)(g_181a770 + 0x6d9), 0);
    R67_Bool(pM28, "Use Maya Sunlight Settings", (bool*)(g_181a770 + 0x3ef));
    R67_Bool(pM28, "Use Maya Sunlight for FG", (bool*)(g_181a770 + 0x3ee));
    R67_Bool(pM28, "Turn Off Ambient Cubemap Fade", (bool*)(g_181a770 + 0x3f3));
    R67_Bool(pM28, "Draw Ambient Probes", (bool*)(g_181a770 + 0x3f4));
    R67_Bool(pM28, "Draw Ambient Probe Level Stats", (bool*)(g_181a770 + 0x3f5));
    R67_Bool(pM28, "Draw Ambient Cubemaps", (bool*)(g_181a770 + 0x3f0));
    R67_Bool(pM28, "Draw Ambient Cubemap Blend Info", (bool*)(g_181a770 + 0x3f1));
    R67_Bool(pM28, "Use Optimized Ambient Cubemap Generation", (bool*)(g_181a770 + 0x3f6));
    R67_Bool(pM28, "Dump Tsd Actors", (bool*)(g_181a770 + 0x69d));
    R67_Float(pM28, "Probe Blend Distance", (float*)(pS + 0x10d4), 1.0f, 50.0f, 1.0f, 5.0f);
    R67_Bool(pM28, "Pink Cutscene Lights (In-Game Only)", (bool*)(g_181a770 + 0x6e7));
    R67_SubMenu(pM27, "Debug Options...", pM28);
    Unk_DMenu* pM29 = R67_Menu("Specular Probes");
    Unk_DMenu* pM30 = R67_Menu("Capture Level Cubemaps");
    Unk_DMenu* pM31 = R67_Menu("Display Level Cubemaps");
    R67_Bool(pM29, "Debug Draw Specular Probe Regions", (bool*)(g_181a770 + 0x20a));
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Capture Level Cubemaps...", pM30, sub_0ae3440, 0);
    sub_0a2dcc0(pM29, it);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Display Level Cubemaps...", pM31, sub_0ae3460, 0);
    sub_0a2dcc0(pM29, it);
    R67_SubMenu(pM27, "Specular Probes...", pM29);
    Unk_DMenu* pM32 = R67_Menu("SSAO");
    R67_Bool(pM32, "Enable Screen Space Ambient Occlusion (Debug Option)", (bool*)(g_181a770 + 0x14b));
    R67_Bool(pM32, "Enable Screen Space Ambient Occlusion (Render Setting)", (bool*)(pS + 0x217));
    R67_Separator(pM32);
    R67_FloatFmtSR80(pM32, "SSAO Intensity Exponent", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x270), 0.1f, 0.001f, 0.0f, 100.0f, 1);
    R67_FloatFmtSR80(pM32, "SSAO Fade Distance Scale", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x274), 0.1f, 0.001f, 0.0f, 1000.0f, 1);
    R67_FloatFmtSR80(pM32, "SSAO Sample Distance Scale", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x278), 0.1f, 0.001f, 0.0f, 1000.0f, 1);
    R67_FloatFmtSR80(pM32, "SSAO Normal Map Contribution", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x288), 0.1f, 0.01f, 0.0f, 1.0f, 1);
    R67_Separator(pM32);
    R67_Bool(pM32, "Enable Compute Shader", (bool*)(g_181a770 + 0x42d));
    R67_Bool(pM32, "Enable Blur", (bool*)(g_181a770 + 0x42e));
    R67_Bool(pM32, "Use Half Res Depth for sample depth", (bool*)(g_181a770 + 0x7d9));
    R67_Bool(pM32, "Enable Smart Blur", (bool*)(g_181a770 + 0x42f));
    R67_FloatFmtSR80(pM32, "SSAO Blur Depth Threshold", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x28c), 0.01f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM32, "SSAO Blur Normal Threshold", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x290), 0.1f, 0.01f, 0.0f, 90.0f, 1);
    R67_SubMenu(pM27, "SSAO Options...", pM32);
    Unk_DMenu* pM33 = R67_Menu("Player Flashlight Bounce Options");
    R67_Bool(pM33, "Enable Flashlight Bounce", (bool*)(pS + 0x1c0));
    R67_Bool(pM33, "Flashlight Bounce Blur", (bool*)(pS + 0x1ec));
    R67_Float(pM33, "Intensity Scaler", (float*)(pS + 0x1d0), 0.0f, 100.0f, 0.01f, 0.1f);
    R67_SubMenu(pM27, "Player Flashlight Bounce Options...", pM33);
    R67_Float(pM27, "Caustic Play Speed", (float*)(pS + 0x1088), 0.1f, 100.0f, 0.1f, 2.0f);
    R67_Bool(pM27, "Normalize Sunlight Specular", (bool*)(pS + 0x170));
    R67_Bool(pM27, "Flashlight On Fog", (bool*)(pS + 0x216));
    R67_Bool(pM27, "Flashlight On Reflection", (bool*)(pS + 0x1f8));
    R67_Bool(pM27, "High Quality Flashlight On Reflection", (bool*)(g_181a770 + 0x73d));
    R67_Float(pM27, "Flashlight On Reflection Intensity Scale", (float*)(pS + 0x1fc), 0.0f, 20.0f, 0.01f, 0.1f);
    R67_Bool(pM27, "Rain Lighting Enable", (bool*)(pS + 0x214));
    R67_Bool(pM27, "Rain2 Lighting Enable", (bool*)(pS + 0x228));
    R67_Float(pM27, "Rain Lighting Intensity Scale", (float*)(pS + 0x210), 0.0f, 100.0f, 0.1f, 1.0f);
    R67_Bool(pM27, "Override Flashlight Animated Mask DC Values", (bool*)(g_181a770 + 0x728));
    R67_Bool(pM27, "Flashlight Animated Mask", (bool*)(g_181a770 + 0x70f));
    R67_Float(pM27, "Flashlight Mask Animation Start Distance", (float*)(g_181a770 + 0x710), 0.0f, 10.0f, 0.01f, 0.1f);
    R67_Float(pM27, "Flashlight Mask Animation End Distance", (float*)(g_181a770 + 0x714), 0.0f, 10.0f, 0.01f, 0.1f);
    R67_Float(pM27, "Flashlight Animated Mask Max Mip", (float*)(g_181a770 + 0x718), 0.0f, 8.0f, 0.1f, 1.0f);
    R67_Float(pM27, "Flashlight Animated Mask Start Blur Distance", (float*)(g_181a770 + 0x71c), 0.0f, 10.0f, 0.01f, 0.1f);
    R67_Float(pM27, "Flashlight Animated Mask Max Offset", (float*)(g_181a770 + 0x720), 0.0f, 1.0f, 0.001f, 0.01f);
    R67_Float(pM27, "Flashlight Pull Back Offset", (float*)(g_181a770 + 0x724), 0.0f, 3.0f, 0.01f, 0.1f);
    R67_Float(pM27, "Ambient Scale", (float*)(pS + 0x100), 0.0f, 0.0f, 0.001f, 0.01f);
    R67_Float(pM27, "Min Lighting Intensity for Shimmer", (float*)(g_181a770 + 0x738), 0.0f, 4.0f, 0.001f, 0.01f);
    Unk_DMenu* pM34 = R67_Menu("Character Scale/Directionality");
    R67_Float(pM34, "Ambient Character Directionality", (float*)(pS + 0x104), 0.0f, 1.0f, 0.001f, 0.01f);
    R67_Float(pM34, "Ambient Character Directionality End", (float*)(pS + 0x110), 0.0f, 1.0f, 0.001f, 0.01f);
    R67_Float(pM34, "Ambient Character Directionality Range Start", (float*)(pS + 0x120), 0.0f, 1000.0f, 0.001f, 0.01f);
    R67_Float(pM34, "Ambient Character Directionality Range End", (float*)(pS + 0x124), 0.0f, 1000.0f, 0.001f, 0.01f);
    R67_Float(pM34, "Ambient Character Scale", (float*)(pS + 0x108), 0.0f, 10.0f, 0.001f, 0.01f);
    R67_Float(pM34, "Ambient Character Scale End", (float*)(pS + 0x114), 0.0f, 10.0f, 0.001f, 0.01f);
    R67_Float(pM34, "Ambient Character Scale Range Start", (float*)(pS + 0x118), 0.0f, 1000.0f, 0.001f, 0.01f);
    R67_Float(pM34, "Ambient Character Scale Range End", (float*)(pS + 0x11c), 0.0f, 1000.0f, 0.001f, 0.01f);
    R67_Float(pM34, "Ambient Character Spec Scale", (float*)(pS + 0x10c), 0.0f, 10.0f, 0.001f, 0.01f);
    // Guarded static table at 0x1694950 (guard 0x1694980) [V 8b9b65].
    static Dmr_EnumInit s_enum_1694950[3] = {
        Dmr_EnumInit("Linear", 0),
        Dmr_EnumInit("S-curve", 1),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Enum(pM34, "Character Ambient Range Curve", s_enum_1694950, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_181a770 + 0x740), 0, 0);
    R67_SubMenu(pM27, "Character Scale/Directionality...", pM34);
    Unk_DMenu* pM35 = R67_Menu("Character contrast enhancement");
    R67_BoolCb(pM35, "Debug display lighting estimates", sub_0a298a0, (U64)(&g_1694450), 0);
    R67_FloatFmt(pM35, "Intensity range low", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x128), 0.0f, 10.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM35, "Intensity range default start", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x12c), 0.0f, 10.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM35, "Intensity range default end", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x130), 0.0f, 10.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM35, "Intensity range high", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x134), 0.0f, 10.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM35, "Low intensity multiplier", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x138), 0.0f, 40.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM35, "Default multiplier", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x13c), 0.0f, 40.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM35, "High intensity multiplier", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x140), 0.0f, 40.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM35, "Fade-in start dist", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x144), 0.0f, 1000.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM35, "Fade-in end dist", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x148), 0.0f, 1000.0f, 0.01f, 0.001f);
    R67_SubMenu(pM27, "Character contrast enhancement...", pM35);
    R67_FloatFmtS(pM27, "Dynamic Lights' Specular Exponent Scale", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x150), 0.1f, 0.01f);
    R67_Separator(pM27);
    R67_FloatFmtSR80(pM27, "Basis3 Scalar", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x1034), 0.05f, 0.001f, 0.0f, 50.0f, 1);
    R67_FloatFmtSR80(pM27, "Teeth Ambient Scale", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x1060), 0.1f, 0.01f, 0.0f, 100.0f, 1);
    R67_FloatFmtSR80(pM27, "Teeth Cutscene Lights Scale", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x1064), 0.1f, 0.01f, 0.0f, 100.0f, 1);
    R67_FloatFmtSR80(pM27, "Cutscene Sun Scale", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x10a8), 0.1f, 0.01f, 0.0f, 100.0f, 1);
    Unk_DMenu* pM36 = R67_Menu("Sunlight");
    R67_FloatFmtSR80(pM36, "Sunlight R", sub_0a2bbd0, 8, "%.3f", (float*)(pS), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM36, "Sunlight G", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x4), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM36, "Sunlight B", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x8), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtS80(pM36, "Sunlight Intensity", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xc), 0.1f, 0.01f, 1);
    R67_BoolCb(pM36, "Sunlight Shadow Enable", sub_0a31b00, (U64)(pS + 0x30), 8);
    R67_SubMenu(pM27, "Sunlight...", pM36);
    // Guarded static table at 0x1694990 (guard 0x16949e0) [V 8ba528].
    static Dmr_EnumInit s_enum_1694990[5] = {
        Dmr_EnumInit("None", 0),
        Dmr_EnumInit("Linear", 1),
        Dmr_EnumInit("Quadratic", 2),
        Dmr_EnumInit("Cubic", 3),
        Dmr_EnumInit(NULL, 0),
    };
    Unk_DMenu* pM37 = R67_Menu("1st Point/Spot");
    R67_FloatFmtSR80(pM37, "1st Point/Spot R", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x50), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM37, "1st Point/Spot G", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x54), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM37, "1st Point/Spot B", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x58), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtS80(pM37, "1st Point/Spot Intensity", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x5c), 0.1f, 0.01f, 1);
    R67_FloatFmtSR80(pM37, "1st Point/Spot Angle X", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x84), 1.0f, 0.1f, -90.0f, 90.0f, 1);
    R67_FloatFmtSR80(pM37, "1st Point/Spot Angle Y", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x88), 1.0f, 0.1f, -180.0f, 180.0f, 1);
    R67_Enum80(pM37, "1st Point/Spot Decay", s_enum_1694990, (Unk_DMenuCallback)sub_0a31d30, (U64)(pS + 0x80), 7, 0, 1);
    R67_SubMenu(pM27, "1st Point/Spot...", pM37);
    Unk_DMenu* pM38 = R67_Menu("2nd Point/Spot");
    R67_FloatFmtSR80(pM38, "2nd Point/Spot R", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xa0), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM38, "2nd Point/Spot G", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xa4), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM38, "2nd Point/Spot B", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xa8), 0.05f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtS80(pM38, "2nd Point/Spot Intensity", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xac), 0.1f, 0.01f, 1);
    R67_FloatFmtSR80(pM38, "2nd Point/Spot Angle X", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xd4), 1.0f, 0.1f, -90.0f, 90.0f, 1);
    R67_FloatFmtSR80(pM38, "2nd Point/Spot Angle Y", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xd8), 1.0f, 0.1f, -180.0f, 180.0f, 1);
    R67_Enum80(pM38, "2nd Point/Spot Decay", s_enum_1694990, (Unk_DMenuCallback)sub_0a31d30, (U64)(pS + 0xd0), 7, 0, 1);
    R67_SubMenu(pM27, "2nd Point/Spot...", pM38);
    R67_Separator(pM27);
    R67_BoolCb(pM27, "Debug Draw Lights", sub_0a298a0, (U64)(&g_1569038), 0);
    R67_BoolCb(pM27, "Edit Sunlight pos", sub_003f5a0, 0, 0);
    R67_BoolCb(pM27, "Edit 1st light pos", sub_003f5a0, 1, 0);
    R67_BoolCb(pM27, "Edit 2nd light pos", sub_003f5a0, 2, 0);
    R67_Separator(pM27);
    R67_BoolCb(pM27, "Send Player Ambient Probe Lighting to Surfer", sub_08b46f0, 0, 0);
    R67_Separator(pM27);
    R67_FloatFmtSR80(pM27, "Ambient Diffuse Amount", sub_0a2bbd0, 8, "%6.2f", (float*)(pS + 0x174), 0.01f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM27, "Ambient Diffuse Incidence", sub_0a2bbd0, 8, "%6.2f", (float*)(pS + 0x178), 1.0f, 0.01f, 0.0f, 100.0f, 1);
    R67_FloatFmtSR80(pM27, "Ambient Spec Scale", sub_0a2bbd0, 8, "%6.2f", (float*)(pS + 0x17c), 1.0f, 0.01f, 0.0f, 100.0f, 1);
    R67_FloatFmtSR80(pM27, "Sunlight Fresnel", sub_0a2bbd0, 8, "%6.4f", (float*)(pS + 0x184), 0.1f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM27, "Sunlight Spec Scale", sub_0a2bbd0, 8, "%6.2f", (float*)(pS + 0x180), 1.0f, 0.01f, 0.0f, 100.0f, 1);
    R67_FloatFmtSR80(pM27, "Basis3 Spec Scale", sub_0a2bbd0, 8, "%6.2f", (float*)(pS + 0x18c), 1.0f, 0.01f, 0.0f, 100.0f, 1);
    R67_FloatFmtSR80(pM27, "Basis3 Fresnel", sub_0a2bbd0, 8, "%6.4f", (float*)(pS + 0x190), 0.1f, 0.001f, 0.0f, 1.0f, 1);
    R67_FloatFmtSR80(pM27, "Directional ambient shadow cut-off threshold", sub_0a2bbd0, 8, "%6.4f", (float*)(pS + 0x194), 0.1f, 0.001f, 0.0f, 5.0f, 1);
    R67_SubMenu(pM1, "Light Options...", pM27);
    Unk_DMenu* pM39 = R67_Menu("Dynamic Light Options");
    // Guarded static table at 0x16949f0 (guard 0x1694a30) [V 8bb17d].
    static Dmr_EnumInit s_enum_16949f0[4] = {
        Dmr_EnumInit("Turn Off Runtime Lights", 0),
        Dmr_EnumInit("Enable SPU Lighting", 1),
        Dmr_EnumInit("Enable GPU Lighting", 2),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Bool(pM39, "Turn Off Visibility Test", (bool*)(g_1526120 + 0x6c));
    R67_Bool(pM39, "Reset Light Color After Overflow", (bool*)(g_1526120 + 0x6d));
    R67_Bool(pM39, "Show User Spot light", (bool*)(g_181a770 + 0x16b));
    R67_Enum(pM39, "Runtime Lighting Mode", s_enum_16949f0, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_181a770 + 0x414), 0, 0);
    R67_Bool(pM39, "Enable Stencil Buffer for GPU Lighting", (bool*)(g_181a770 + 0x418));
    R67_Bool(pM39, "Enable Dark Light Around Foot", (bool*)(g_181a770 + 0x16c));
    R67_Bool(pM39, "Enable Omni-Shadow Lights", (bool*)(g_181a770 + 0x14d));
    R67_Bool(pM39, "Enable Spot/Projector-Shadow Lights", (bool*)(g_181a770 + 0x14e));
    R67_Bool(pM39, "Enable Omni-Nonshadow Lights", (bool*)(g_181a770 + 0x14f));
    R67_Bool(pM39, "Enable Spot/Projector-Nonshadow Lights", (bool*)(g_181a770 + 0x150));
    R67_Bool(pM39, "Enable Volumetric Lights", (bool*)(pS + 0x215));
    it = (Unk_DMenuItem*)::operator new(0xc8);   // no range / step calls [V 0x8bb3b5..0x8bb3f0]
    sub_0a2ae00(it, "Cutscene Volumetric Spot Light Sample Number", (Unk_DMenuCallback)sub_0a29e90, 3, "%d",
                (I32*)(g_181a770 + 0x72c), 0);
    sub_0a2dcc0(pM39, it);
    R67_Bool(pM39, "Debug Draw Dynamic Lights", (bool*)(g_181a770 + 0x156));
    R67_Int(pM39, "Debug Selected Dynamic Light", (I32*)(g_181a770 + 0x1e8), -1, 31, 1, 1);
    R67_Int(pM39, "Debug Selected Omni Light Face", (I32*)(g_181a770 + 0x1ec), 0, 5, 1, 1);
    R67_Int(pM39, "Debug Selected Volumetric Sunlight Block", (I32*)(g_181a770 + 0x1f0), -1, 31, 1, 1);
    R67_Bool(pM39, "Enable Debug Point Light", (bool*)(g_181a770 + 0x1f4));
    R67_Float(pM39, "Debug Point Light Intensity", (float*)(g_181a770 + 0x1f8), 0.0f, 100.0f, 0.01f, 1.0f);
    R67_Bool(pM39, "Enable Player Ambient Shadow", (bool*)(g_181a770 + 0x6dc));
    R67_Bool(pM39, "Persist Animation Light Tool Updates", (bool*)(g_181a770 + 0x74a));
    R67_SubMenu(pM1, "Dynamic Light Options...", pM39);
    Unk_DMenu* pM40 = R67_Menu("Skydome Options");
    // Guarded static table at 0x1694a40 (guard 0x1694a70) [V 8bb6de].
    static Dmr_EnumInit s_enum_1694a40[3] = {
        Dmr_EnumInit("Procedure Cloud", 0),
        Dmr_EnumInit("Conemap Cloud", 1),
        Dmr_EnumInit(NULL, 0),
    };
    R67_BoolCb(pM40, "Enable Cloud Shadow", sub_0a298a0, (U64)(pS + 0x70c), 0);
    R67_Float(pM40, "Cloud Shadow Scale Multiplier", (float*)(pS + 0x710), 0.0f, 10.0f, 0.001f, 0.01f);
    R67_Float(pM40, "Cloud Shadow Speed Multiplier", (float*)(pS + 0x714), 0.0f, 10.0f, 0.001f, 0.01f);
    R67_Float(pM40, "Cloud Shadow Opacity Multiplier", (float*)(pS + 0x718), 0.0f, 10.0f, 0.001f, 0.01f);
    R67_BoolCb(pM40, "Enable Screen Space Skydome", sub_0a317e0, (U64)(pS + 0x6e4), 0);
    R67_Enum80(pM40, "Cloud Render Mode", s_enum_1694a40, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_181a770 + 0x258), 0, 0, 1);
    R67_Bool(pM40, "Enable Tiling Conemap Texture", (bool*)(g_181a770 + 0x344));
    Unk_DMenu* pM41 = R67_Menu("Skydome");
    R67_Float(pM41, "Sky Color R", (float*)(pS + 0x6b0), 0.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Sky Color G", (float*)(pS + 0x6b4), 0.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Sky Color B", (float*)(pS + 0x6b8), 0.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Sunlight Color R", (float*)(pS + 0x6a0), 0.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Sunlight Color G", (float*)(pS + 0x6a4), 0.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Sunlight Color B", (float*)(pS + 0x6a8), 0.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Sunlight Color I", (float*)(pS + 0x6ac), 0.0f, 10000.0f, 0.001f, 1.0f);
    R67_Float(pM41, "Sunlight Dir X", (float*)(pS + 0x6bc), -1.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Sunlight Dir Y", (float*)(pS + 0x6c0), -1.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Sunlight Dir Z", (float*)(pS + 0x6c4), -1.0f, 1.0f, 0.001f, 0.05f);
    R67_Float(pM41, "Rayleigh Coeff Scaled R", (float*)(pS + 0x6c8), 0.0f, 10000.0f, 0.0001f, 0.05f);
    R67_Float(pM41, "Rayleigh Coeff Scaled G", (float*)(pS + 0x6cc), 0.0f, 10000.0f, 0.0001f, 0.05f);
    R67_Float(pM41, "Rayleigh Coeff Scaled B", (float*)(pS + 0x6d0), 0.0f, 10000.0f, 0.0001f, 0.05f);
    R67_Float(pM41, "Mie Coeff Scaled R", (float*)(pS + 0x6d4), 0.0f, 10000.0f, 0.0001f, 0.05f);
    R67_Float(pM41, "Mie Coeff Scaled G", (float*)(pS + 0x6d8), 0.0f, 10000.0f, 0.0001f, 0.05f);
    R67_Float(pM41, "Mie Coeff Scaled B", (float*)(pS + 0x6dc), 0.0f, 10000.0f, 0.0001f, 0.05f);
    R67_Float(pM41, "Hg Phase Func Eccen", (float*)(pS + 0x6e0), -1.0f, 1.0f, 0.0001f, 0.05f);
    R67_SubMenu(pM40, "Skydome...", pM41);
    Unk_DMenu* pM42 = R67_Menu("Background Cloud Layer ");
    R67_Float(pM42, "Cloud Height From Ground X", (float*)(pS + 0x6ec), 0.0f, 99999.0f, 0.1f, 10.0f);
    R67_Float(pM42, "Cloud Rotation Angle", (float*)(pS + 0x6f0), 0.0f, 1.0f, 0.0001f, 0.01f);
    R67_Float(pM42, "Cloud Opacity Curve Exp", (float*)(pS + 0x6f4), 0.0f, 99.0f, 0.001f, 0.1f);
    R67_Float(pM42, "Cloud Shape Threshold", (float*)(pS + 0x6f8), -99.0f, 99.0f, 0.001f, 0.1f);
    R67_Float(pM42, "Cloud Shape Scale", (float*)(pS + 0x6fc), 0.0f, 99.0f, 0.001f, 0.1f);
    R67_Float(pM42, "Cloud Color R", (float*)(pS + 0x700), 0.0f, 100.0f, 0.001f, 0.1f);
    R67_Float(pM42, "Cloud Color G", (float*)(pS + 0x704), 0.0f, 100.0f, 0.001f, 0.1f);
    R67_Float(pM42, "Cloud Color B", (float*)(pS + 0x708), 0.0f, 100.0f, 0.001f, 0.1f);
    R67_Float(pM42, "Cloud Blend Factor", (float*)(pS + 0x6e8), 0.0f, 999.0f, 0.001f, 0.1f);
    R67_SubMenu(pM40, "Background Cloud Layer...", pM42);
    // The two cone-map cloud layers (g_1a88070 +0x720 / +0x780) [V 0x8bc2af..0x8bc2dc].
    U8* pLayers[2] = { pS + 0x720, pS + 0x780 };
    for (int i = 0; i != 2; ++i) {
        sprintf(layerName, "Conemap Cloud Layer %d", i);
        Unk_DMenu* pLayer = R67_Menu(layerName);
        R67_FloatFmt(pLayer, "cloud height from ground x", sub_0a2bbd0, 5, "%.1f", (float*)(pLayers[i] + 0x4), 0.0f, 99999.0f, 10.0f, 0.1f);
        R67_FloatFmt(pLayer, "cloud height scale", sub_0a2bbd0, 5, "%.5f", (float*)(pLayers[i] + 0x8), 0.0f, 1.0f, 0.0001f, 1e-05f);
        R67_FloatFmt(pLayer, "cloud opacity scale", sub_0a2bbd0, 5, "%.5f", (float*)(pLayers[i] + 0xc), 0.0f, 100.0f, 0.01f, 0.0001f);
        R67_FloatFmt(pLayer, "cloud light opacity scale", sub_0a2bbd0, 5, "%.5f", (float*)(pLayers[i] + 0x10), 0.0f, 100.0f, 0.01f, 0.0001f);
        R67_FloatFmt(pLayer, "cloud normal scale", sub_0a2bbd0, 5, "%.5f", (float*)(pLayers[i] + 0x14), 0.0f, 100.0f, 0.001f, 1e-05f);
        R67_FloatFmt(pLayer, "cloud shape thresold", sub_0a2bbd0, 6, "%.3f", (float*)(pLayers[i] + 0x18), 0.0f, 99.0f, 0.1f, 0.001f);
        R67_FloatFmt(pLayer, "cloud shape scale", sub_0a2bbd0, 6, "%.3f", (float*)(pLayers[i] + 0x1c), 0.0f, 99.0f, 0.1f, 0.001f);
        R67_FloatFmt(pLayer, "cloud opacity trans thresold", sub_0a2bbd0, 6, "%.3f", (float*)(pLayers[i] + 0x20), 0.0f, 99.0f, 0.1f, 0.001f);
        R67_FloatFmt(pLayer, "cloud opacity curve exp", sub_0a2bbd0, 6, "%.3f", (float*)(pLayers[i] + 0x24), 0.0f, 99.0f, 0.1f, 0.001f);
        R67_FloatFmt(pLayer, "cloud noise scale", sub_0a2bbd0, 6, "%.4f", (float*)(pLayers[i] + 0x28), 0.0f, 99.0f, 0.01f, 0.0001f);
        R67_FloatFmt(pLayer, "cloud noise opacity thresold", sub_0a2bbd0, 6, "%.4f", (float*)(pLayers[i] + 0x2c), 0.0f, 99.0f, 0.01f, 0.0001f);
        R67_FloatFmt(pLayer, "cloud noise opacity Maxium", sub_0a2bbd0, 6, "%.4f", (float*)(pLayers[i] + 0x30), 0.0f, 99.0f, 0.01f, 0.0001f);
        R67_FloatFmt(pLayer, "cloud layer range x", sub_0a2bbd0, 6, "%.1f", (float*)(pLayers[i] + 0x34), 0.0f, 99999.0f, 10.0f, 0.1f);
        R67_FloatFmt(pLayer, "cloud layer range z", sub_0a2bbd0, 6, "%.1f", (float*)(pLayers[i] + 0x38), 0.0f, 99999.0f, 10.0f, 0.1f);
        R67_FloatFmt(pLayer, "cloud layer speed x", sub_0a2bbd0, 5, "%.3f", (float*)(pLayers[i] + 0x3c), -9999.0f, 9999.0f, 0.05f, 0.001f);
        R67_FloatFmt(pLayer, "cloud layer speed z", sub_0a2bbd0, 5, "%.3f", (float*)(pLayers[i] + 0x40), -9999.0f, 9999.0f, 0.05f, 0.001f);
        R67_FloatFmtSR(pLayer, "Cloud Color R", sub_0a2bbd0, 8, "%.5f", (float*)(pLayers[i] + 0x44), 0.1f, 0.001f, 0.0f, 100.0f);
        R67_FloatFmtSR(pLayer, "Cloud Color G", sub_0a2bbd0, 8, "%.5f", (float*)(pLayers[i] + 0x48), 0.1f, 0.001f, 0.0f, 100.0f);
        R67_FloatFmtSR(pLayer, "Cloud Color B", sub_0a2bbd0, 8, "%.5f", (float*)(pLayers[i] + 0x4c), 0.1f, 0.001f, 0.0f, 100.0f);
        R67_FloatFmt(pLayer, "cloud direct light scale Factor", sub_0a2bbd0, 6, "%.4f", (float*)(pLayers[i] + 0x50), 0.0f, 999.0f, 0.01f, 0.0001f);
        R67_FloatFmt(pLayer, "cloud light scale Factor", sub_0a2bbd0, 6, "%.4f", (float*)(pLayers[i] + 0x54), 0.0f, 999.0f, 0.01f, 0.0001f);
        R67_FloatFmt(pLayer, "cloud light offset Factor", sub_0a2bbd0, 6, "%.4f", (float*)(pLayers[i] + 0x58), -999.0f, 999.0f, 0.01f, 0.0001f);
        R67_FloatFmt(pLayer, "cloud blend factor", sub_0a2bbd0, 6, "%.4f", (float*)pLayers[i], 0.0f, 999.0f, 0.1f, 0.001f);
        sprintf(layerName, "Conemap Cloud Layer %d...", i);
        R67_SubMenu(pM40, layerName, pLayer);
    }
    R67_SubMenu(pM1, "Skydome Options...", pM40);
    // The submenu item is allocated before its menu and constructed after the loop [V 0x8bcd7a,
    // 0x8bcefc].
    Unk_DMenuItem* pRtItem = (Unk_DMenuItem*)::operator new(0xa0);
    Unk_DMenu* pM44 = R67_Menu("Render Target Display");
    R67_Int(pM44, "Set Shadow Buffer DebugId", (I32*)(g_1526120 + 0x60), 0, 16, 1, 1);
    R67_Int(pM44, "Set Resolved Shadow DebugId", (I32*)(g_1526120 + 0x64), 0, 15, 1, 1);
    R67_Int(pM44, "Lens Flare Screen Buffer Index", (I32*)(g_181db24 + 0x38), 0, 63, 1, 1);
    for (int i = 0; i != 57; ++i)   // [V 0x8bcec0..0x8bcefa]
        R67_BoolCb(pM44, s_renderTargetItems[i].m_name, sub_0a298a0, (U64)s_renderTargetItems[i].m_p, 0);
    sub_0a2cdc0(pRtItem, "Render Target Display...", pM44, NULL, 0);
    sub_0a2dcc0(pM1, pRtItem);
    Unk_DMenu* pM45 = R67_Menu("Shadow Options");
    // Guarded static table at 0x1694a80 (guard 0x1694ab0) [V 8bcfaf].
    static Dmr_EnumInit s_enum_1694a80[3] = {
        Dmr_EnumInit("Align Axis", 0),
        Dmr_EnumInit("Align View Dir", 1),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Int(pM45, "Set Shadow Buffer DebugId", (I32*)(g_1526120 + 0x60), 0, 16, 1, 1);
    R67_Bool(pM45, "Enable Full Screen Display", (bool*)(g_181db24 + 0x1e));
    R67_Enum(pM45, "Shadow Project Mode", s_enum_1694a80, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_181a770 + 0x3a4), 0, 0);
    R67_Bool(pM45, "Show Shadow Buffers", (bool*)(g_181db24));
    R67_Bool(pM45, "Shadow Debug HUD", (bool*)(g_1526120 + 0x68));
    R67_Bool(pM45, "Shadow Debug Text Info", (bool*)(g_1526120 + 0x69));
    R67_BoolCb(pM45, "Cascaded Distance Info", sub_0a298a0, (U64)(g_1526120 + 0x6a), 0);
    R67_Bool(pM45, "Disable Sunlight ShadowBuffer Draw", (bool*)(g_1526120 + 0x9c));
    R67_Bool(pM45, "Disable Local Light ShadowBuffer Draw", (bool*)(g_1526120 + 0x9d));
    R67_Bool(pM45, "Freeze Shadow Camera", (bool*)(g_1526120 + 0x6b));
    R67_Separator(pM45);
    Unk_DMenu* pM46 = R67_Menu("Smooth Shadow Test");
    R67_Bool(pM46, "Enable Stencil Mask for shadow resolve pass", (bool*)(g_181a770 + 0x411));
    R67_FloatFmt(pM46, "Shadow Blur Start Distance", sub_0a2bbd0, 8, "%.3f", (float*)(g_181a770 + 0x230), -10.0f, 10.0f, 0.01f, 0.001f);
    R67_FloatFmt(pM46, "Shadow Blur Fade Range", sub_0a2bbd0, 8, "%.3f", (float*)(g_181a770 + 0x234), 0.0f, 10.0f, 0.05f, 0.001f);
    R67_FloatFmt(pM46, "Shadow Blur Min Radius", sub_0a2bbd0, 8, "%.3f", (float*)(g_181a770 + 0x240), 0.0f, 10.0f, 0.05f, 0.001f);
    R67_FloatFmt(pM46, "Shadow Blur Max Radius", sub_0a2bbd0, 8, "%.3f", (float*)(g_181a770 + 0x244), 0.0f, 10.0f, 0.05f, 0.001f);
    R67_FloatFmt(pM46, "Shadow Blur Fade Near Camera Start Distance", sub_0a2bbd0, 8, "%.3f", (float*)(g_181a770 + 0x23c), 0.0f, 10.0f, 0.01f, 0.001f);
    R67_SubMenu(pM45, "Smooth Shadow Test...", pM46);
    Unk_DMenu* pM47 = R67_Menu("In Game Sunlight Shadow Parameters");
    R67_BoolCb(pM47, "Using Bokeh Soft Shadow", sub_0a298a0, (U64)(g_181a770 + 0x20c), 0);
    R67_BoolCb(pM47, "Using Downsample For Shadow Resolve", sub_0a298a0, (U64)(g_181a770 + 0x238), 0);
    R67_BoolCb(pM47, "Cache Sun Shadow", sub_0a298a0, (U64)(g_181a770 + 0x151), 0);
    R67_BoolCb(pM47, "using cached light Position", sub_0a298a0, (U64)(g_181a770 + 0x152), 0);
    R67_FloatFmtS(pM47, "Shadow Intensity Cutoff", sub_0a2bbd0, 8, "%.5f", (float*)(g_181a770 + 0x220), 0.1f, 0.01f);
    R67_FloatFmtS(pM47, "Shadow Intensity Exponent", sub_0a2bbd0, 8, "%.5f", (float*)(g_181a770 + 0x224), 0.1f, 0.01f);
    R67_FloatFmtS(pM47, "Shadow Biliteral Filter Kernel Size", sub_0a2bbd0, 8, "%.5f", (float*)(g_181a770 + 0x228), 0.1f, 0.01f);
    R67_FloatFmtS(pM47, "Shadow Biliteral Filter Kernel Size Cutoff", sub_0a2bbd0, 8, "%.5f", (float*)(g_181a770 + 0x22c), 0.1f, 0.01f);
    R67_IntFmt(pM47, "Set Cascaded Shadow Number", (Unk_DMenuCallback)sub_0a29e90, 3, "%d", (I32*)(pS + 0x390), 0, 1, 1, 1, 8);
    R67_IntFmt(pM47, "Override Cascaded Shadow Distance", (Unk_DMenuCallback)sub_0a29e90, 3, "%d", (I32*)(pS + 0x39c), 0, 1, 1, 0, 1);
    R67_FloatFmtS(pM47, "Cascaded Shadow Level 1 distance", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x3a8), 0.1f, 0.01f);
    R67_FloatFmtS(pM47, "Cascaded Shadow Level 2 distance", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x3ac), 0.1f, 0.01f);
    R67_FloatFmtS(pM47, "Cascaded Shadow Level 3 distance", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x3b0), 0.1f, 0.01f);
    R67_FloatFmtS(pM47, "Cascaded Shadow Level 4 distance", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x3b4), 0.1f, 0.01f);
    R67_FloatFmtS(pM47, "Max Sunlight Shadow Dist", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xf0), 10.0f, 1.0f);
    R67_FloatFmtS(pM47, "Cascaded 1 z-offset (sunlight)", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x3b8), 0.001f, 1e-05f);
    R67_FloatFmtS(pM47, "Cascaded 2 z-offset (sunlight)", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x3bc), 0.001f, 1e-05f);
    R67_FloatFmtS(pM47, "Cascaded 3 z-offset (sunlight)", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x3c0), 0.001f, 1e-05f);
    R67_FloatFmtS(pM47, "Cascaded 4 z-offset (sunlight)", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x3c4), 0.001f, 1e-05f);
    R67_FloatFmtS(pM47, "z-scale (sunlight)", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x348), 0.001f, 1e-05f);
    R67_FloatFmtS(pM47, "z-offset (sunlight)", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x34c), 0.001f, 1e-05f);
    R67_FloatFmtS(pM47, "alpha blend shadow bias (sunlight)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x40c), 0.001f, 0.0001f);
    R67_FloatFmtS(pM47, "min blur radius end (distance)(sunlight)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x458), 0.5f, 0.01f);
    R67_FloatFmtS(pM47, "max blur radius start (distance)(sunlight)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x45c), 0.5f, 0.01f);
    R67_FloatFmtS(pM47, "min blur radius (sunlight)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x460), 5.0f, 0.5f);
    R67_FloatFmtS(pM47, "max blur radius (sunlight)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x464), 5.0f, 0.5f);
    R67_FloatFmtS(pM47, "max blur radius for alpha-blending(sunlight)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x474), 1.0f, 0.001f);
    R67_FloatFmtS(pM47, "sun shadow fade range", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x46c), 5.0f, 0.5f);
    R67_SubMenu(pM45, "In Game Sunlight Shadow Parameters...", pM47);
    Unk_DMenu* pM48 = R67_Menu("Dynamic light Shadow Parameters");
    R67_FloatFmtS(pM48, "z-offset (point/spot lights): slope factor", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x340), 0.001f, 1e-05f);
    R67_FloatFmtS(pM48, "z-offset (point/spot lights): constant", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x344), 0.01f, 1e-05f);
    R67_FloatFmtS(pM48, "Max Shadow Dist (point/spot lights)", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0xf8), 10.0f, 1.0f);
    R67_FloatFmtS(pM48, "min blur radius end (ratio vs radius)(point/spot lights)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x448), 0.05f, 0.0005f);
    R67_FloatFmtS(pM48, "max blur radius start (ratio vs radius)(point/spot lights)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x44c), 0.05f, 0.0005f);
    R67_FloatFmtS(pM48, "min blur radius (point/spot lights)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x450), 5.0f, 0.5f);
    R67_FloatFmtS(pM48, "max blur radius (point/spot lights)", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x454), 5.0f, 0.5f);
    R67_IntFmt(pM48, "Turn off blur on flashlight", (Unk_DMenuCallback)sub_0a29e90, 3, "%d", (I32*)(pS + 0x41c), 0, 1, 1, 0, 1);
    R67_IntFmt(pM48, "Toggle on hirez shadow", (Unk_DMenuCallback)sub_0a29e90, 3, "%d", (I32*)(pS + 0x470), 0, 1, 1, 0, 1);
    R67_FloatFmtS(pM48, "z-offset (flashlights only): slope factor", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x428), 0.001f, 1e-05f);
    R67_FloatFmtS(pM48, "z-offset (flashlights only): constant", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x42c), 0.01f, 1e-05f);
    R67_FloatFmtS(pM48, "spotlight shadow fade start", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x3cc), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "spotlight shadow fade end", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x3d0), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "spotlight fade start", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x3d4), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "spotlight fade end", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x3d8), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "spotlight penumbra cone angle ratio", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x3dc), 0.01f, 0.001f);
    R67_FloatFmtS(pM48, "omnilight shadow fade start", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x3e0), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "omnilight shadow fade end", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x3e4), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "omnilight fade start", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x3e8), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "omnilight fade end", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x3ec), 0.1f, 0.01f);
    R67_Separator(pM48);
    R67_FloatFmtS(pM48, "cutscene spot light intensity", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x374), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "cutscene spot light cone fade start distance", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x378), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "cutscene spot light cone fade end distance", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x37c), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "cutscene spot light cone fade start intensity", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x380), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "cutscene spot light cone fade end intensity", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x384), 0.1f, 0.01f);
    R67_FloatFmtS(pM48, "cutscene spot light hair shadow bias", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x388), 0.1f, 0.001f);
    R67_SubMenu(pM45, "Dynamic light Shadow Parameters...", pM48);
    Unk_DMenu* pM49 = R67_Menu("Cutscene Sunlight Shadow Parameters");
    R67_FloatFmtSR(pM49, "shadow fade intensity for cutscene (sunlight)", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x370), 0.1f, 0.01f, 0.0f, 1.0f);
    R67_Bool(pM49, "Enable Highly Tessellated Cutscene and Screenshot Shadow", (bool*)(g_181a770 + 0x157));
    R67_Bool(pM49, "Enable Fixed Tessellated Shadow: 4x3x16 maxShadowDist: 60", (bool*)(g_181a770 + 0x169));
    R67_FloatFmtS(pM49, "z-scale (sunlight hirez)", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x350), 0.001f, 1e-05f);
    R67_FloatFmtS(pM49, "z-offset (sunlight hirez)", sub_0a2bbd0, 8, "%.5f", (float*)(pS + 0x354), 0.001f, 1e-05f);
    R67_Int(pM49, "Subdivision Number On Screen X ", (I32*)(pS + 0x360), 1, 8, 1, 4);
    R67_Int(pM49, "Subdivision Number On Screen Y ", (I32*)(pS + 0x364), 1, 8, 1, 4);
    R67_Int(pM49, "Subdivision Number On Screen Z ", (I32*)(pS + 0x368), 1, 32, 1, 4);
    R67_SubMenu(pM45, "Cutscene Sunlight Shadow Parameters...", pM49);
    R67_SubMenu(pM1, "Shadows...", pM45);
    sub_0ae5380(pM1);
    Unk_DMenu* pFog = sub_08bf970("Fog", false);
    R67_SubMenu(pM1, "Fog...", pFog);
    Unk_DMenu* pSkyFog = sub_08bf970("Sky Fog", true);
    R67_SubMenu(pM1, "Sky Fog...", pSkyFog);
    Unk_DMenu* pM50 = R67_Menu("Sun Volumetric Fog");
    R67_FloatFmtS(pM50, "sun volumetric fog intensity", sub_0a2bbd0, 8, "%.3f", (float*)(pS + 0x2dc), 0.1f, 0.001f);
    R67_FloatFmtS(pM50, "sun volumetric fog zmin Adjust", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x294), 0.1f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog auto adjust factor", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x2e0), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog distance fade start", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x2e4), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog distance fade scale", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x2e8), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric ground fog fade end height", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x2f8), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric ground fog fade scale", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x2fc), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog scattering power", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x300), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog scattering brightness", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x304), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog scattering ambient", sub_0a2bbd0, 8, "%.2f", (float*)(pS + 0x308), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog noise factor", sub_0a2bbd0, 8, "%.4f", (float*)(pS + 0x30c), 0.01f, 0.0001f);
    R67_FloatFmtS(pM50, "sun volumetric fog contrast factor", sub_0a2bbd0, 8, "%.6f", (float*)(pS + 0x314), 0.1f, 0.0001f);
    R67_FloatFmtS(pM50, "sun volumetric fog noise moving speed", sub_0a2bbd0, 8, "%.6f", (float*)(pS + 0x310), 0.01f, 1e-05f);
    R67_FloatFmtS(pM50, "sun volumetric fog noise position x", sub_0a2bbd0, 8, "%.2f", (float*)(g_181a770 + 0x458), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog noise position y", sub_0a2bbd0, 8, "%.2f", (float*)(g_181a770 + 0x45c), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog noise position z", sub_0a2bbd0, 8, "%.2f", (float*)(g_181a770 + 0x460), 1.0f, 0.01f);
    R67_FloatFmtS(pM50, "sun volumetric fog noise scale x", sub_0a2bbd0, 8, "%.3f", (float*)(g_181a770 + 0x464), 0.1f, 0.001f);
    R67_FloatFmtS(pM50, "sun volumetric fog noise scale y", sub_0a2bbd0, 8, "%.3f", (float*)(g_181a770 + 0x464), 0.1f, 0.001f);
    R67_FloatFmtS(pM50, "sun volumetric fog noise scale z", sub_0a2bbd0, 8, "%.3f", (float*)(g_181a770 + 0x464), 0.1f, 0.001f);
    R67_SubMenu(pM1, "Sun Volumetric Fog...", pM50);
    Unk_DMenu* pM51 = R67_Menu("Mesh Raycasting");
    R67_Bool(pM51, "Disable Raycasts", (bool*)(g_181a770 + 0x3a8));
    R67_Bool(pM51, "Ignore Raycast Results", (bool*)(g_181a770 + 0x3a9));
    R67_Bool(pM51, "Cast Background Rays Using SubMeshes", (bool*)(g_181a770 + 0x3b3));
    R67_Bool(pM51, "Cast Background Rays Using KdTree", (bool*)(g_181a770 + 0x3b0));
    R67_Bool(pM51, "Cast Foreground Rays Using KdTree", (bool*)(g_181a770 + 0x3b1));
    R67_Bool(pM51, "Jobify KdTree Raycasts", (bool*)(g_181a770 + 0x3b2));
    R67_Int(pM51, "Max Raycasts per Frame", (I32*)(g_181a770 + 0x3ac), 1, 16, 1, 1);
    R67_Separator(pM51);
    R67_Float(pM51, "KdTree SAH Traversal Cost (Kt)", (float*)(g_181a770 + 0x3cc), 0.0f, 100.0f, 0.01f, 0.1f);
    R67_Float(pM51, "KdTree SAH Intersect Cost (Ki)", (float*)(g_181a770 + 0x3d0), 0.0f, 100.0f, 0.01f, 0.1f);
    R67_Float(pM51, "KdTree SAH Empty Node Cost Scale", (float*)(g_181a770 + 0x3d4), 0.0f, 1.0f, 0.01f, 0.1f);
    R67_Int(pM51, "KdTree Max Node Depth", (I32*)(g_181a770 + 0x3d8), 0, 100, 1, 10);
    R67_Bool(pM51, "KdTree Use SubMesh BBoxes", (bool*)(g_181a770 + 0x3dc));
    R67_Separator(pM51);
    R67_Bool(pM51, "Draw Rays", (bool*)(g_181a770 + 0x3b4));
    R67_Bool(pM51, "Draw Every-Frame Rays", (bool*)(g_181a770 + 0x3b5));
    R67_Bool(pM51, "Draw Potential Intersected Instances", (bool*)(g_181a770 + 0x3b7));
    R67_Bool(pM51, "  Draw Intersected Instance AABBs", (bool*)(g_181a770 + 0x3b8));
    R67_Int(pM51, "  Draw One Potential Instance (-1=all)", (I32*)(g_181a770 + 0x3bc), -1, 2147483647, 1, 10);
    R67_Int(pM51, "  Draw One Potential Sub-Instance (-1=all)", (I32*)(g_181a770 + 0x3c0), -1, 2147483647, 1, 10);
    // Guarded static table at 0x1694ac0 (guard 0x1694b00) [V 8bf68c].
    static Dmr_EnumInit s_enum_1694ac0[4] = {
        Dmr_EnumInit("Both", 0),
        Dmr_EnumInit("BG Only", 1),
        Dmr_EnumInit("FG Only", 2),
        Dmr_EnumInit(NULL, 0),
    };
    R67_Enum(pM51, "  Debug FG, BG or Both", s_enum_1694ac0, (Unk_DMenuCallback)sub_0a29e90, (U64)(g_181a770 + 0x3c4), 0, 0);
    R67_Bool(pM51, "Dump Potential Intersected Instances to TTY", (bool*)(g_181a770 + 0x3b6));
    R67_Bool(pM51, "Show Stats on Console", (bool*)(g_181a770 + 0x3c8));
    R67_Bool(pM51, "Draw KdTree Traversal", (bool*)(g_181a770 + 0x3c9));
    R67_Func(pM51, "Debug Draw KdTrees", sub_08c0aa0, 0, 0);
    R67_Func(pM51, "Dump KdTrees as XML", sub_08c0b90, 0, 0);
    R67_Bool(pM51, "Copy Raycast Buffers to CPU", (bool*)(g_181a770 + 0x3ca));
    R67_SubMenu(pM1, "Mesh Raycasting...", pM51);
    Unk_DMenu* pSplines = sub_0782d40();
    R67_SubMenu(pM1, "Splines...", pSplines);
    Unk_DMenu* pM52 = R67_Menu("Scaleform");
    R67_Bool(pM52, "Render Scaleform", (bool*)(g_181a770 + 0x7b4));
    R67_Bool(pM52, "Advance Scaleform Movies", (bool*)(g_181a770 + 0x7b5));
    R67_SubMenu(pM1, "Scaleform...", pM52);
    return pM1;
}

// @func 0x008bf930
// Menu callback: on activation reloads all shader groups (sub_0a98550); always returns true.
bool sub_08bf930(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg == 4)
        sub_0a98550();
    return true;
}

// @func 0x008bf950
// Menu callback that always returns true.
bool sub_08bf950(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    (void)msg;
    return true;
}

// @func 0x008bf960
// Menu callback that always returns false.
bool sub_08bf960(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    (void)msg;
    return false;
}

// Float-item description of the fog menu (0x30 bytes, a stack array in sub_08bf970)
// [V 0x8bf9f4.., read back at 0x8c030a..0x8c0350].
struct Dmr_FloatItemDesc
{
    const char* m_name;    // +0x00
    I32         m_width;   // +0x08
    const char* m_fmt;     // +0x10
    float*      m_pValue;  // +0x18
    float       m_lo;      // +0x20 range
    float       m_hi;      // +0x24
    float       m_step;    // +0x28 steps
    float       m_fine;    // +0x2c
};

static inline float* Dmr_Fog(U8* pFog, uint32_t off) { return (float*)(pFog + off); }

// A plain float item (0xc8 bytes, handler sub_0a2bbd0).
static inline void Dmr_AddFloatItem(Unk_DMenu* pMenu, const Dmr_FloatItemDesc& d)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2b960(it, d.m_name, sub_0a2bbd0, d.m_width, d.m_fmt, d.m_pValue);
    sub_0a2bc70(it, d.m_lo, d.m_hi);
    sub_0a2bce0(it, d.m_step, d.m_fine);
    sub_0a2dcc0(pMenu, it);
}

// A float item of one of this TU's item classes (0xd0 bytes, handler sub_0ae2050): the class
// constructor is inlined (vtable store, +0xc8 = the int its +0x78 slot tests).  The C++ classes are
// UNRESOLVED (see the item-class functions below), so the vtable is stored by hand.
static inline void Dmr_AddFogItem(Unk_DMenu* pMenu, const Dmr_FloatItemDesc& d, const U8* vt,
                                  const int32_t* pTest)
{
    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xd0);
    sub_0a2b960(it, d.m_name, (Unk_DMenuCallback)sub_0ae2050, d.m_width, d.m_fmt, d.m_pValue);
    *(const int32_t**)((U8*)it + 0xc8) = pTest;
    *(const U8**)it = vt + 0x10;
    sub_0a2bc70(it, d.m_lo, d.m_hi);
    sub_0a2bce0(it, d.m_step, d.m_fine);
    sub_0a2dcc0(pMenu, it);
}

// @func 0x008bf970
// Builds a fog menu (callers: two in 0x8b4ac0) for one of the two fog parameter blocks of
// g_1a88070 (+0x7e0 when `second` is set, else +0x480; role of the flag UNRESOLVED).  Items in
// order: the bool "Enable Downsampled Fog Noise" (int g_1a88070 +0x10e0); with `second` also
// "Enable Two-Colored Fog" (int +0x10e4) and "Lock Fog To Sky To Sun" (byte g_181a770 +0x73c, an
// item of TU 1276's class vt_14f03c8 that also points to the two-colour int); then the float
// items of the table below.  The colour entries 7..18 use this TU's item classes, whose +0x78
// slot tests the two-colour int (and the lock byte): entries 7..10 are plain items with `second`
// and class vt_14e6d80 without it; 11..16 class vt_14e6c40 with `second`, vt_14e6ce0 without;
// 17..18 class vt_14e6ce0.
Unk_DMenu* sub_08bf970(const char* name, bool second)
{
    U8* pSettings = (U8*)&g_1a88070;
    U8* pFog = second ? pSettings + 0x7e0 : pSettings + 0x480;
    Unk_DMenu* pMenu = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pMenu, name, 0, 0);

    const Dmr_FloatItemDesc items[39] = {
        { "Fog Multiplier", 5, "%.3f", Dmr_Fog(pFog, 0x0c), 0.0f, 1.0f, 0.01f, 0.001f },   // 0
        { "Fog Distance Start", 7, "%.2f", Dmr_Fog(pFog, 0x10), -9999.0f, 9999.0f, 1.0f, 0.1f },   // 1
        { "Fog Distance Range", 7, "%.2f", Dmr_Fog(pFog, 0x14), -9999.0f, 9999.0f, 1.0f, 0.1f },   // 2
        { "Fog Height Start", 7, "%.2f", Dmr_Fog(pFog, 0x18), -9999.0f, 9999.0f, 1.0f, 0.1f },   // 3
        { "Fog Height Range", 7, "%.2f", Dmr_Fog(pFog, 0x1c), -9999.0f, 9999.0f, 1.0f, 0.1f },   // 4
        { "Fog Density", 5, "%.3f", Dmr_Fog(pFog, 0x20), 0.0f, 1e+01f, 0.01f, 0.001f },   // 5
        { "Fog Distance Scale", 6, "%.2f", Dmr_Fog(pFog, 0x24), 0.0f, 999.0f, 1.0f, 0.1f },   // 6
        { "Fog Color R", 5, "%.3f", Dmr_Fog(pFog, 0x00), 0.0f, 1e+02f, 0.05f, 0.001f },   // 7
        { "Fog Color G", 5, "%.3f", Dmr_Fog(pFog, 0x04), 0.0f, 1e+02f, 0.05f, 0.001f },   // 8
        { "Fog Color B", 5, "%.3f", Dmr_Fog(pFog, 0x08), 0.0f, 1e+02f, 0.05f, 0.001f },   // 9
        { "Fog Color I", 5, "%.3f", Dmr_Fog(pFog, 0x8c), 0.0f, 1e+02f, 0.05f, 0.001f },   // 10
        { "Fog Second Color R", 5, "%.3f", Dmr_Fog(pFog, 0x70), 0.0f, 1e+02f, 0.05f, 0.001f },   // 11
        { "Fog Second Color G", 5, "%.3f", Dmr_Fog(pFog, 0x74), 0.0f, 1e+02f, 0.05f, 0.001f },   // 12
        { "Fog Second Color B", 5, "%.3f", Dmr_Fog(pFog, 0x78), 0.0f, 1e+02f, 0.05f, 0.001f },   // 13
        { "Fog Second Color I", 5, "%.3f", Dmr_Fog(pFog, 0x90), 0.0f, 1e+02f, 0.05f, 0.001f },   // 14
        { "Fog Colors Transition Start", 5, "%.3f", Dmr_Fog(pFog, 0x7c), 0.0f, 1.8e+02f, 0.05f, 0.001f },   // 15
        { "Fog Colors Transition Range Percentage", 5, "%.3f", Dmr_Fog(pFog, 0x80), 0.001f, 1.0f, 0.05f, 0.001f },   // 16
        { "Fog Colors Orientation", 5, "%.3f", Dmr_Fog(pFog, 0x84), 0.0f, 3.6e+02f, 0.05f, 0.001f },   // 17
        { "Fog Colors Elevation", 5, "%.3f", Dmr_Fog(pFog, 0x88), -9e+01f, 9e+01f, 0.05f, 0.001f },   // 18
        { "Fog Noise Level", 5, "%.3f", Dmr_Fog(pFog, 0x28), 0.0f, 1e+01f, 0.05f, 0.001f },   // 19
        { "Fog Noise Range X", 5, "%.2f", Dmr_Fog(pFog, 0x2c), 0.0f, 9999.0f, 1.0f, 0.01f },   // 20
        { "Fog Noise Range Y", 5, "%.2f", Dmr_Fog(pFog, 0x30), 0.0f, 9999.0f, 1.0f, 0.01f },   // 21
        { "Fog Noise Range Z", 5, "%.2f", Dmr_Fog(pFog, 0x34), 0.0f, 9999.0f, 1.0f, 0.01f },   // 22
        { "Fog Noise Speed X", 5, "%.3f", Dmr_Fog(pFog, 0x38), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 23
        { "Fog Noise Speed Y", 5, "%.3f", Dmr_Fog(pFog, 0x3c), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 24
        { "Fog Noise Speed Z", 5, "%.3f", Dmr_Fog(pFog, 0x40), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 25
        { "Floor Fog Height Start", 5, "%.3f", Dmr_Fog(pFog, 0x44), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 26
        { "Floor Fog Height Range", 5, "%.3f", Dmr_Fog(pFog, 0x48), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 27
        { "Near Fog Noise Fade Range", 5, "%.3f", Dmr_Fog(pFog, 0x4c), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 28
        { "Near Fog Noise Range X", 5, "%.2f", Dmr_Fog(pFog, 0x50), 0.0f, 9999.0f, 1.0f, 0.01f },   // 29
        { "Near Fog Noise Range Y", 5, "%.2f", Dmr_Fog(pFog, 0x54), 0.0f, 9999.0f, 1.0f, 0.01f },   // 30
        { "Near Fog Noise Range Z", 5, "%.2f", Dmr_Fog(pFog, 0x58), 0.0f, 9999.0f, 1.0f, 0.01f },   // 31
        { "Near Fog Noise Speed X", 5, "%.3f", Dmr_Fog(pFog, 0x5c), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 32
        { "Near Fog Noise Speed Y", 5, "%.3f", Dmr_Fog(pFog, 0x60), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 33
        { "Near Fog Noise Speed Z", 5, "%.3f", Dmr_Fog(pFog, 0x64), -9999.0f, 9999.0f, 0.05f, 0.001f },   // 34
        { "Smoothstep Amount", 5, "%.3f", Dmr_Fog(pFog, 0xb4), 0.0f, 1.0f, 0.05f, 0.001f },   // 35
        { "Gamma Amount", 5, "%.3f", Dmr_Fog(pFog, 0xb8), -1e+02f, 1e+02f, 0.05f, 0.001f },   // 36
        { "Fog Additive", 5, "%.3f", Dmr_Fog(pFog, 0xbc), -1e+01f, 1e+01f, 0.05f, 0.001f },   // 37
        { "mipFadeDistance", 5, "%.3f", Dmr_Fog(pFog, 0xc0), 0.0f, 1e+03f, 0.05f, 0.001f },   // 38
    };

    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, "Enable Downsampled Fog Noise", sub_0a317e0, (U64)(pSettings + 0x10e0), 0);
    ((U8*)it)[0x98] = *(const int32_t*)(pSettings + 0x10e0) != 0;
    sub_0a2dcc0(pMenu, it);
    if (second) {
        int32_t* pTwoColored = (int32_t*)(pSettings + 0x10e4);
        it = (Unk_DMenuItem*)::operator new(0xa0);
        sub_0a29930(it, "Enable Two-Colored Fog", sub_0a317e0, (U64)pTwoColored, 0);
        ((U8*)it)[0x98] = *pTwoColored != 0;
        sub_0a2dcc0(pMenu, it);
        // Item of TU 1276's class (0xa8 bytes; constructor inlined): +0xa0 = the two-colour int.
        it = (Unk_DMenuItem*)::operator new(0xa8);
        sub_0a29930(it, "Lock Fog To Sky To Sun", sub_0ae1fe0, (U64)(g_181a770 + 0x73c), 0);
        *(const U8**)it = vt_14f03c8 + 0x10;
        *(int32_t**)((U8*)it + 0xa0) = pTwoColored;
        ((U8*)it)[0x98] = g_181a770[0x73c];
        sub_0a2dcc0(pMenu, it);
    }
    for (int i = 0; i < 7; i++)
        Dmr_AddFloatItem(pMenu, items[i]);
    const int32_t* pTwoColored = (const int32_t*)(pSettings + 0x10e4);
    if (second) {
        for (int i = 7; i < 11; i++)
            Dmr_AddFloatItem(pMenu, items[i]);
        for (int i = 11; i < 17; i++)
            Dmr_AddFogItem(pMenu, items[i], vt_14e6c40, pTwoColored);
        for (int i = 17; i < 19; i++)
            Dmr_AddFogItem(pMenu, items[i], vt_14e6ce0, pTwoColored);
    } else {
        for (int i = 7; i < 11; i++)
            Dmr_AddFogItem(pMenu, items[i], vt_14e6d80, pTwoColored);
        for (int i = 11; i < 19; i++)
            Dmr_AddFogItem(pMenu, items[i], vt_14e6ce0, pTwoColored);
    }
    for (int i = 19; i < 39; i++)
        Dmr_AddFloatItem(pMenu, items[i]);
    return pMenu;
}

// @func 0x008c0aa0
// Menu callback: on activation calls sub_0beb0b0(obj, 0x12c0001) on the +0x150 object of every
// background for which sub_0a9b870(bg, 0) holds.  Always returns true.
bool sub_08c0aa0(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg == 4) {
        Unk_BackgroundMgr* pMgr = (Unk_BackgroundMgr*)g_179fe00;
        Dmr_ReadLock(&pMgr->m_190);
        const uint32_t count = pMgr->m_numBackgrounds;
        Dmr_ReadUnlock(&pMgr->m_190);
        for (uint32_t i = 0; i != count; ++i) {
            Dmr_ReadLock(&pMgr->m_190);
            Unk_Background* pBg = pMgr->m_bgs[(int32_t)i];
            Dmr_ReadUnlock(&pMgr->m_190);
            if (sub_0a9b870(pBg, 0) && pBg->m_150 != 0)
                sub_0beb0b0((void*)pBg->m_150, 0x12c0001);
        }
    }
    return true;
}

// @func 0x008c0b90
// As sub_08c0aa0 with sub_0beb3b0(obj, 1).
bool sub_08c0b90(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg == 4) {
        Unk_BackgroundMgr* pMgr = (Unk_BackgroundMgr*)g_179fe00;
        Dmr_ReadLock(&pMgr->m_190);
        const uint32_t count = pMgr->m_numBackgrounds;
        Dmr_ReadUnlock(&pMgr->m_190);
        for (uint32_t i = 0; i != count; ++i) {
            Dmr_ReadLock(&pMgr->m_190);
            Unk_Background* pBg = pMgr->m_bgs[(int32_t)i];
            Dmr_ReadUnlock(&pMgr->m_190);
            if (sub_0a9b870(pBg, 0) && pBg->m_150 != 0)
                sub_0beb3b0((void*)pBg->m_150, 1);
        }
    }
    return true;
}

// @func 0x008c0c80
// FMASetDrawFloatDepthBuffer [N assert function string]: only asserts (line 0xb98) that it must be
// fixed to retrieve the correct buffer.
void FMASetDrawFloatDepthBuffer()
{
    RECON_ASSERTF(false, "false", s_file, "FMASetDrawFloatDepthBuffer", 0xb98,
                  "Please fix FMASetDrawFloatDepthBuffer() to retrieve the correct buffer.");
}

// @func 0x008c0cf0
// Menu callback: on activation clears message channel 3 (sub_0bedd20) and returns true;
// otherwise false.
bool sub_08c0cf0(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg != 4)
        return false;
    sub_0bedd20(3);
    return true;
}

// File-local overlay (no other TU touches it): the two bytes at g_179f820 +0x04, read with one
// 16-bit load and written back whole.  INFERRED: a 2-byte aggregate copied by value.
struct Unk_179f824Pair
{
    U8 m_0;   // +0x04 the toggled flag
    U8 m_1;   // +0x05 UNRESOLVED: only rewritten with its own value
};

// @func 0x008c0d10
// Menu callback: on activation toggles bit 0 of g_179f820 +0x04 (as a byte xor; the image
// rewrites the byte +0x05 with its own value as part of a 16-bit copy), passes "was zero" to
// sub_07219c0(&g_1622210) and copies the new byte to the game interface +0x2ece.
bool sub_08c0d10(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg != 4)
        return false;
    Unk_179f824Pair* pPair = (Unk_179f824Pair*)((U8*)&g_179f820 + 4);
    Unk_179f824Pair v = *pPair;
    const bool wasZero = v.m_0 == 0;
    v.m_0 ^= 1;
    *pPair = v;
    sub_07219c0(&g_1622210, wasZero);
    ((U8*)g_1524a70.field_00)[0x2ece] = v.m_0;
    return true;
}

// @func 0x008c0d60
// Menu callback that always returns true.
bool sub_08c0d60(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    (void)msg;
    return true;
}

// ---------------------------------------------------------------------------------------------
// Three menu item classes (vtables 0x14e6c50, 0x14e6cf0, 0x14e6d90; slot 0 D1, slot 1 D0, slot
// +0x78 below; the other slots are nd-dmenu.cpp's).  Their class definitions and constructors
// (inlined into 0x8b4ac0) are UNRESOLVED, so the slots are written as functions on the item.
// Item +0xc8 points to an int compared by the +0x78 slot.

// @func 0x008c0d70
// D1 of the class of vtable 0x14e6c50: the base destructor (tail call).
void sub_08c0d70(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
}

// @func 0x008c0d80
// D0 of the class of vtable 0x14e6c50: base destructor, then operator delete.
void sub_08c0d80(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
    ::operator delete(it);
}

// @func 0x008c0da0
// Slot +0x78 of vtable 0x14e6c50: whether the int at *(item +0xc8) is 0.  Role UNRESOLVED.
bool sub_08c0da0(const Unk_DMenuItem* it)
{
    return **(const int32_t* const*)((const U8*)it + 0xc8) == 0;
}

// @func 0x008c0db0
// D1 of the class of vtable 0x14e6cf0.
void sub_08c0db0(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
}

// @func 0x008c0dc0
// D0 of the class of vtable 0x14e6cf0.
void sub_08c0dc0(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
    ::operator delete(it);
}

// @func 0x008c0de0
// Slot +0x78 of vtable 0x14e6cf0: the int at *(item +0xc8) is 0, or g_181a770 +0x73c is set.
bool sub_08c0de0(const Unk_DMenuItem* it)
{
    const bool zero = **(const int32_t* const*)((const U8*)it + 0xc8) == 0;
    return (g_181a770[0x73c] != 0) | zero;
}

// @func 0x008c0e10
// D1 of the class of vtable 0x14e6d90.
void sub_08c0e10(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
}

// @func 0x008c0e20
// D0 of the class of vtable 0x14e6d90.
void sub_08c0e20(Unk_DMenuItem* it)
{
    sub_0a28c60(it);
    ::operator delete(it);
}

// @func 0x008c0e40
// Slot +0x78 of vtable 0x14e6d90: the int at *(item +0xc8) is 1 and g_181a770 +0x73c is set.
bool sub_08c0e40(const Unk_DMenuItem* it)
{
    const bool one = **(const int32_t* const*)((const U8*)it + 0xc8) == 1;
    return (g_181a770[0x73c] != 0) & one;
}

// @func 0x008c0e70
// Static initialiser (init_array 0x15550d8): fills the resolution and render-buffer stage enum
// tables, clears g_16942e0 +0x16c and registers the "reloadshaders" command.
void sub_08c0e70()
{
    g_1694c00[0].m_name = "Normal";
    g_1694c00[0].m_value = 0;
    g_1694c00[1].m_name = "Hirez2x2";
    g_1694c00[1].m_value = 1;
    g_16942e0[0x16c] = 0;
    g_1694c00[2].m_name = "Hirez4x4";
    g_1694c00[2].m_value = 2;
    g_1694c00[3].m_name = "Hirez8x8";
    g_1694c00[3].m_value = 3;
    g_1694c00[4].m_name = NULL;
    g_1694c00[4].m_value = 0;
    sub_09ada40(g_1694498, "reloadshaders", (Unk_CmdHandler)cmd_reloadshaders, NULL, true);
    g_1694b10[0].m_name = "Buffer Default";
    g_1694b10[0].m_value = 4;
    g_1694b10[1].m_name = "Before Fx";
    g_1694b10[1].m_value = 0;
    g_1694b10[2].m_name = "After Fx";
    g_1694b10[2].m_value = 1;
    g_1694b10[3].m_name = "After Particles";
    g_1694b10[3].m_value = 2;
    g_1694b10[4].m_name = "After Hud";
    g_1694b10[4].m_value = 3;
    g_1694b10[5].m_name = NULL;
    g_1694b10[5].m_value = 0;
}
