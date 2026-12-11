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
// Not reconstructed (left open, claim not taken):
//   0x8b4ac0 (44645 bytes): the menu builder itself; excluded by the assignment.
// 34 of 35 functions are reconstructed here.  Recorded with module gamelib/render.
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
    if (bit > 0x1f)
        return false;
    uint32_t mask = 1u << bit;
    uint32_t bits = *(uint32_t*)(g_1524d10 + 0xdc);
    if (msg == 4) {
        bits ^= mask;
        *(uint32_t*)(g_1524d10 + 0xdc) = bits;
    }
    return (bits & mask) != 0;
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

// @func 0x008c0d10
// Menu callback: on activation toggles bit 0 of g_179f820 +0x04 (as a byte xor; the image
// rewrites the byte +0x05 with its own value as part of a 16-bit copy), passes "was zero" to
// sub_07219c0(&g_1622210) and copies the new byte to the game interface +0x2ece.
bool sub_08c0d10(Unk_DMenuItem* it, I32 msg)
{
    (void)it;
    if (msg != 4)
        return false;
    U8* pFlag = (U8*)&g_179f820 + 4;
    const U8 old = *pFlag;
    const U8 now = old ^ 1;
    *pFlag = now;
    sub_07219c0(&g_1622210, old == 0);
    ((U8*)g_1524a70.field_00)[0x2ece] = now;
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
