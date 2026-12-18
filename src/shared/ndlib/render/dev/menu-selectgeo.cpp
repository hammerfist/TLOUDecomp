// Reconstruction of shared/src/ndlib/render/dev/menu-selectgeo.cpp (TU 1277,
// 0xae2c50..0xae50cb, 26 functions; all reconstructed here)
// by render-1.  Path from the TU's unique __FILE__ string (assert in HasInstanceFlags).
//
// "Select Background" debug menu: choose a level, model or mesh instance of the background
// geometry and enable, highlight or edit it.  The menu builder (0xae3480) creates submenus whose
// callbacks are the functions below; activation is message 4 (unk/level.h).
//
// Second batch by render-29: the item callbacks 0xae3aa0 / 0xae3d50 / 0xae3e70, the instance
// lookup 0xae4010, the selection update 0xae4290 and the collection flag setter 0xae4a10
// (inline GetCollection, GetMutableFlags, SetInstanceFlags and the background manager's reader
// lock).  Third batch by render-35: the selection refresh 0xae2e60 (inline GetFlags,
// HasInstanceFlags, GetPlatformInstanceId).  Fourth batch by render-47: the menu builder 0xae3480,
// the per-frame ray-cast selection 0xae43b0 and the texture overlay 0xae4bd0.  The file is
// complete (26 of 26).  g_181a480 is both the selection state and the ray-hit result
// (Unk_SelectGeoResult) [V 0xae4402 / 0xae4000].
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/level.h"     // debug menu
#include "unk/process.h"   // Clock, Unk_1524a70_18
#include "unk/startup.h"   // g_1524a70
#include "unk/assert.h"
#include "unk/ndlib-fx.h"   // g_179fe00 (includes unk/render.h: Unk_BackgroundMgr, Unk_BgGeometry, g_1526120)
#include "unk/ndlib-io.h"   // g_1820740 (texture manager)
#include "unk/camera.h"     // g_172db10 (final cameras), Locator, UnkQ_Rotate

// File-local overlays: no other TU touches these.
// Selection state passed to 0xae4290: an enable byte, then the selected frame stamp [V 0xae42bd].
// INFERRED: only the fields 0xae4290 and 0xae3ff0 touch.
struct Unk_SelectGeoState
{
    bool    m_enabled;   // +0x00 [V 0xae4290]
    uint8_t pad_01[3];
    int32_t m_04;        // +0x04 [V 0xae42bd]
    uint8_t m_08[0x14];  // +0x08 copied to g_1526120+0x20 [V 0xae42c0..0xae42ce]
};
// Instance lookup result filled by 0xae4010 [V 0xae4021..0xae41e6].  INFERRED roles (render-29).
struct Unk_SelectGeoResult
{
    bool    m_00;           // +0x00 the instance's +0x18 object has a non-NULL +0x38
    uint8_t pad_01[7];
    int32_t m_level;        // +0x08 background slot
    int32_t m_collection;   // +0x0c
    int32_t m_instance;     // +0x10
    int32_t m_subMesh;      // +0x14 -1 when not found
    int32_t m_18;           // +0x18 sub-mesh + mesh +0xc4 + 1; -1 when not found
};

// Same-TU forward declarations.
void sub_0ae2e60(void);
void sub_0ae4290(Unk_SelectGeoState* pState, const int32_t* pValue);
void sub_0ae4010(Unk_SelectGeoResult* pResult, void* pInstance);

Unk_SelectGeoState g_181a480;  // Also passed to sub_0ae43b0 and sub_0ae4bd0 by TU 1.

// @func 0x00ae2c50 sym=_ZL11sub_0ae2c50PcmPKcz
// @func 0x00ae2d10 sym=_ZL11sub_0ae2d10PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0ae2c50, sub_0ae2d10)

// @func 0x00ae2e30
// "Enable Single Model" bool item: the bool handler, then a selection update on activate.
bool sub_0ae2e30(Unk_DMenuItem* pItem, I32 msg)
{
    bool result = sub_0a298a0(pItem, msg);
    if (msg == 4)
        sub_0ae2e60();
    return result;
}

// @func 0x00ae3420
// "Enable Level..." submenu callback: does nothing (also referenced from 0x8b4ac0).
bool sub_0ae3420(Unk_DMenuItem* pItem, I32 msg)
{
    return false;
}

// @func 0x00ae3430
// Unreferenced submenu-callback-shaped function returning false.  INFERRED signature.
bool sub_0ae3430(Unk_DMenuItem* pItem, I32 msg)
{
    return false;
}

// @func 0x00ae3440
// As 0xae3430.  INFERRED signature.
bool sub_0ae3440(Unk_DMenuItem* pItem, I32 msg)
{
    return false;
}

// @func 0x00ae3450
// As 0xae3430.  INFERRED signature.
bool sub_0ae3450(Unk_DMenuItem* pItem, I32 msg)
{
    return false;
}

// @func 0x00ae3460
// As 0xae3430.  INFERRED signature.
bool sub_0ae3460(Unk_DMenuItem* pItem, I32 msg)
{
    return false;
}

// @func 0x00ae3470
// Empty, no references.  INFERRED: no parameters.
void sub_0ae3470(void)
{
}

// Same-TU callbacks defined below (render-47 forward declarations for 0xae3480).
I32  sub_0ae3aa0(Unk_DMenuItem* pItem, I32 msg, I32 value, I32 a3);
I32  sub_0ae3d50(Unk_DMenuItem* pItem, I32 msg, I32 value, I32 a3);
bool sub_0ae3e70(Unk_DMenuItem* pItem, I32 msg);
bool sub_0ae3d10(Unk_DMenuItem* pItem, I32 msg);
bool sub_0ae3fd0(Unk_DMenuItem* pItem, I32 msg);
bool sub_0ae3a70(Unk_DMenuItem* pItem, I32 msg);
bool sub_0ae3a80(Unk_DMenuItem* pItem, I32 msg);
bool sub_0ae3a90(Unk_DMenuItem* pItem, I32 msg);

// {name, value} entry of an enum item's list (16 bytes) [V 0xae34e4..0xae3511].  INFERRED: the
// guard 0x181a4d0 around the stores means the original table had a dynamic initialiser; the
// non-constexpr constructor reproduces that.
struct SelGeo_EnumEntry
{
    SelGeo_EnumEntry(const char* pName, I32 value) : m_name(pName), m_value(value) {}
    const char* m_name;    // +0x00
    I32         m_value;   // +0x08
};

// Enum items get +0x80 = 1 after construction [V 0xae37fc]; role UNRESOLVED (the item layout in
// unk/level.h stops at named fields).
static inline void SelGeo_SetItem80(Unk_DMenuItem* it)
{
    *(I32*)((U8*)it + 0x80) = 1;
}

// Separator items are 0x90 bytes, smaller than Unk_DMenuItem (0xa0) [V 0xae355f].
static inline Unk_DMenuItem* SelGeo_NewSeparator()
{
    void* p = ::operator new(0x90);
    return (Unk_DMenuItem*)p;
}

// @func 0x00ae3480
// (render-47) Builds the "Select Background" menu and appends a "Selective Background..."
// submenu item for it to pParent (also tail-called from 0x6f220).  Bool items edit the option
// bytes g_1526120 +0x18 / +0x1b / +0x19 / +0x1a / +0x1c, the Disable/Enable enum items the hide
// options +0x3c / +0x40 / +0x44 (callback 0xae3aa0) and the int items +0x34 / +0x38 (callback
// 0xae3d50).  Items are separated as in the image (sub_0a29510).
void sub_0ae3480(Unk_DMenu* pParent)
{
    Unk_DMenu* pMenu = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pMenu, "Select Background", 0, 0);

    static SelGeo_EnumEntry s_enableEnum[] = {   // g_181a4a0
        SelGeo_EnumEntry("Disable", 0),
        SelGeo_EnumEntry("Enable", 1),
        SelGeo_EnumEntry(NULL, 0),
    };

    Unk_DMenuItem* it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, "Enable Selective View", sub_0a298a0, (U64)(g_1526120 + 0x18), 0);
    sub_0a2dcc0(pMenu, it);
    it = SelGeo_NewSeparator();
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    Unk_DMenu* pSub = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pSub, "Enable Level", 0, 0);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Enable Level...", pSub, sub_0ae3420, 0);
    sub_0a2dcc0(pMenu, it);

    pSub = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pSub, "Enable Model In Level", 0, 0);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Enable Model...", pSub, sub_0ae3a70, 0);
    sub_0a2dcc0(pMenu, it);
    it = SelGeo_NewSeparator();
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, "Enable Single Model", sub_0ae2e30, (U64)(g_1526120 + 0x1b), 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, "Enable Highlighting", sub_0a298a0, (U64)(g_1526120 + 0x19), 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, "Enable Textures", sub_0a298a0, (U64)(g_1526120 + 0x1a), 0);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a29930(it, "Show SubMesh Names", sub_0a298a0, (U64)(g_1526120 + 0x1c), 0);
    sub_0a2dcc0(pMenu, it);

    pSub = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pSub, "Select Level", 0, 0);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Select Level...", pSub, sub_0ae3a80, 0);
    sub_0a2dcc0(pMenu, it);

    pSub = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pSub, "Select Model", 0, 0);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Select Model...", pSub, sub_0ae3a90, 0);
    sub_0a2dcc0(pMenu, it);

    // The int callbacks take (item, msg, value, a3); the menu stores them as Unk_DMenuCallback.
    it = (Unk_DMenuItem*)::operator new(0xc0);
    sub_0a29d30(it, "Selected Level", s_enableEnum, (Unk_DMenuCallback)sub_0ae3aa0, (U64)(g_1526120 + 0x3c), 0, 0);
    SelGeo_SetItem80(it);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xc0);
    sub_0a29d30(it, "Selected Model", s_enableEnum, (Unk_DMenuCallback)sub_0ae3aa0, (U64)(g_1526120 + 0x40), 0, 0);
    SelGeo_SetItem80(it);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xc0);
    sub_0a29d30(it, "Selected Instance", s_enableEnum, (Unk_DMenuCallback)sub_0ae3aa0, (U64)(g_1526120 + 0x44), 0,
                0);
    SelGeo_SetItem80(it);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2c830(it, "Select Probe", sub_0ae3d10, 0, 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(it, "Instance Start", (Unk_DMenuCallback)sub_0ae3d50, 6, "%d", (I32*)(g_1526120 + 0x34), 0);
    SelGeo_SetItem80(it);
    sub_0a2dcc0(pMenu, it);
    it = (Unk_DMenuItem*)::operator new(0xc8);
    sub_0a2ae00(it, "Instance End", (Unk_DMenuCallback)sub_0ae3d50, 6, "%d", (I32*)(g_1526120 + 0x38), 0);
    SelGeo_SetItem80(it);
    sub_0a2dcc0(pMenu, it);
    it = SelGeo_NewSeparator();
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2c830(it, "Reset All Visible", sub_0ae3e70, 0, 0);
    sub_0a2dcc0(pMenu, it);
    it = SelGeo_NewSeparator();
    sub_0a29510(it);
    sub_0a2dcc0(pMenu, it);

    pSub = (Unk_DMenu*)::operator new(0xb0);
    sub_0a2d900(pSub, "Edit Instance Parameters", 0, 0);
    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Edit Instance Parameters", pSub, sub_0ae3fd0, 0);
    sub_0a2dcc0(pMenu, it);

    it = (Unk_DMenuItem*)::operator new(0xa0);
    sub_0a2cdc0(it, "Selective Background...", pMenu, NULL, 0);
    sub_0a2dcc0(pParent, it);
}

// @func 0x00ae3a70
// "Enable Model..." submenu callback: does nothing.
bool sub_0ae3a70(Unk_DMenuItem* pItem, I32 msg)
{
    return false;
}

// @func 0x00ae3a80
// As 0xae3430.  INFERRED signature.
bool sub_0ae3a80(Unk_DMenuItem* pItem, I32 msg)
{
    return false;
}

// @func 0x00ae3a90
// As 0xae3430.  INFERRED signature.
bool sub_0ae3a90(Unk_DMenuItem* pItem, I32 msg)
{
    return false;
}

// @func 0x00ae3d10
// Menu callback: on activate, passes the frame counter of the clock at g_1524a70.field_18+0x120
// to 0xae4290 with the selection state.
bool sub_0ae3d10(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4) {
        // The original keeps the value in an 8-aligned slot ([rbp-8]): a small object.
        struct {
            int32_t  value;
            uint32_t unk;   // UNRESOLVED: second word, never written or read here
        } frame;
        frame.value = g_1524a70.field_18->field_120.m_frame;
        sub_0ae4290(&g_181a480, &frame.value);
    }
    return true;
}

// @func 0x00ae3fd0
// Submenu callback: on activate, removes all items of the item's submenu.
bool sub_0ae3fd0(Unk_DMenuItem* pItem, I32 msg)
{
    if (msg == 4)
        sub_0a2da80(pItem->m_pSubMenu);
    return true;
}

// @func 0x00ae3ff0
// Clears a {bool, int} pair; no references.  INFERRED: an Unk_SelectGeoState-like prefix.
void sub_0ae3ff0(Unk_SelectGeoState* p)
{
    p->m_enabled = false;
    p->m_04 = 0;
}

// @func 0x00ae4000
// Instance-visitor callback (registered by 0xae43b0): the user data points to the result pointer.
void sub_0ae4000(void* pInstance, void* pUser)
{
    sub_0ae4010(*(Unk_SelectGeoResult**)pUser, pInstance);
}

// =============================================================================================
// Second batch (render-29).
// =============================================================================================

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/dev/menu-selectgeo.cpp";
static const char s_bgGeometryH[] = ".\\ndlib/render/interface/bg-geometry.h";

// The background manager (g_179fe00, layout Unk_BackgroundMgr in unk/render.h).
static inline Unk_BackgroundMgr* SelGeo_Mgr()
{
    return (Unk_BackgroundMgr*)g_179fe00;
}

// Reader side of the manager's +0x190 word: increment when the writer bit is clear (no pause),
// lfence; release with sfence and a locked decrement [V 0xae42e0..0xae4313].  Same idiom as
// nd-bg-anim-object.cpp's file-local helpers.
static inline void SelGeo_ReadLock(volatile int64_t* p)
{
    for (;;) {
        const int64_t v = *p & 0x7fffffffffffffffLL;
        // Q14: [V 0xae3daa] compare-exchange that writes the observed value back (cmove), then the
        // observed value is compared with the expected one.
        int64_t observed = v;
        __atomic_compare_exchange_n(p, &observed, v + 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        if (observed == v)
            break;
    }
    __builtin_ia32_lfence();
}
static inline void SelGeo_ReadUnlock(volatile int64_t* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, 1);
}
static inline Unk_Background* SelGeo_GetBackground(int64_t index)
{
    Unk_BackgroundMgr* pMgr = SelGeo_Mgr();
    SelGeo_ReadLock(&pMgr->m_190);
    Unk_Background* pBg = pMgr->m_bgs[index];
    SelGeo_ReadUnlock(&pMgr->m_190);
    return pBg;
}
static inline uint32_t SelGeo_NumBackgrounds()
{
    Unk_BackgroundMgr* pMgr = SelGeo_Mgr();
    SelGeo_ReadLock(&pMgr->m_190);
    uint32_t n = pMgr->m_numBackgrounds;
    SelGeo_ReadUnlock(&pMgr->m_190);
    return n;
}

// Selection settings in the render debug options block (g_1526120 +0x20..+0x44) [V].
struct SelGeo_Options
{
    int32_t  m_level;          // +0x20
    int32_t  m_collection;     // +0x24
    int32_t  m_instance;       // +0x28
    uint32_t m_2c;             // +0x2c
    uint32_t m_30;             // +0x30
    uint32_t m_34;             // +0x34 cleared by sub_0ae4290
    int32_t  m_38;             // +0x38 last instance of the collection (sub_0ae4290)
    uint32_t m_hideLevel;      // +0x3c 0 sets background flag bit 2
    uint32_t m_hideColl;       // +0x40 0 sets collection flag bit 0
    uint32_t m_hideInst;       // +0x44 0 sets instance flag bit 1
};
static inline SelGeo_Options* SelGeo_Opts()
{
    return (SelGeo_Options*)(g_1526120 + 0x20);
}

// Collection fields (Unk_BgCollection is opaque in unk/render.h): +0x00 key compared with the mesh
// +0x108, +0x08 m_numMeshInstances [N assert], +0x10 instance pointers, +0xd0 flag byte [V].
static inline uint64_t SelGeo_CollKey(const Unk_BgCollection* c) { return *(const uint64_t*)c->m_data; }
static inline int32_t SelGeo_NumMeshInstances(const Unk_BgCollection* c) { return *(const int32_t*)(c->m_data + 8); }
static inline uint8_t** SelGeo_Instances(const Unk_BgCollection* c) { return *(uint8_t** const*)(c->m_data + 0x10); }

// GetCollection (bg-geometry.h): the const overload asserts at line 0x43, the other at 0x49.
static inline const Unk_BgCollection* SelGeo_GetCollectionC(const Unk_BgGeometry* g, int64_t iCollection)
{
    RECON_ASSERT(iCollection < g->m_48, "iCollection < m_numCollections", s_bgGeometryH, "GetCollection", 0x43);
    return &g->m_50[iCollection];
}
static inline Unk_BgCollection* SelGeo_GetCollection(Unk_BgGeometry* g, int64_t iCollection)
{
    RECON_ASSERT(iCollection < g->m_48, "iCollection < m_numCollections", s_bgGeometryH, "GetCollection", 0x49);
    return &g->m_50[iCollection];
}

// GetMutableFlags (background.h line 0xb5): the game-frame flags; asserts outside render jobs.
static inline Unk_BgFlags* SelGeo_GetMutableFlags(Unk_Background* pBg)
{
    Unk_c6acc0_out info;
    if (sub_0c6acc0(&info) && info.field_38 < 0)
        RECON_ASSERT_FAIL("!ndjob::IsRenderFrameJob()", ".\\ndlib/render/background.h", "GetMutableFlags", "", 0xb5);
    return &pBg->m_11c;
}

// SetInstanceFlags (this file, line 0x4d; inlined): instance byte +0xb2, then sub_0b533c0.
static inline void SetInstanceFlags(Unk_BgGeometry* g, int32_t iCollection, int32_t instanceIndex, uint8_t clearMask,
                                    uint8_t setMask)
{
    Unk_BgCollection* pCollection = SelGeo_GetCollection(g, iCollection);
    RECON_ASSERT(instanceIndex < SelGeo_NumMeshInstances(pCollection), "instanceIndex < pCollection->m_numMeshInstances",
                 s_file, "SetInstanceFlags", 0x4d);
    uint8_t* pInst = SelGeo_Instances(pCollection)[instanceIndex];
    pInst[0xb2] = (pInst[0xb2] & ~clearMask) | setMask;
    sub_0b533c0(pCollection);
}

// @func 0x00ae3aa0
// "Instance" int item: after the default handler, on activate applies the hide settings of the
// selected background (flag bit 2), collection (bit 0) and instance (bit 1).
I32 sub_0ae3aa0(Unk_DMenuItem* pItem, I32 msg, I32 value, I32 a3)
{
    I32 result = sub_0a29e90(pItem, msg, value, a3);
    if (msg != 4)
        return result;
    SelGeo_Options* o = SelGeo_Opts();
    int64_t iInstance = o->m_instance;
    int64_t iCollection = o->m_collection;
    Unk_Background* pBg = SelGeo_GetBackground(o->m_level);
    if (!pBg)
        return result;
    uint32_t hideLevel = o->m_hideLevel;
    SelGeo_GetMutableFlags(pBg)->m_b2 = hideLevel == 0;
    Unk_BgGeometry* pGeo = pBg->m_pBgGeometry;
    if ((uint32_t)iCollection >= (uint32_t)pGeo->m_48)
        return result;
    sub_0ae4a10(pGeo, (int32_t)iCollection, 1, o->m_hideColl == 0);
    if ((int32_t)iInstance < 0)
        return result;
    if ((uint32_t)iInstance >= (uint32_t)SelGeo_NumMeshInstances(SelGeo_GetCollectionC(pGeo, iCollection)))
        return result;
    SetInstanceFlags(pGeo, (int32_t)iCollection, (int32_t)iInstance, 2, o->m_hideInst ? 0 : 2);
    return result;
}

// @func 0x00ae3d50
// "Instance" int item clamp: the value is limited to the selected collection's instances
// (0 when it is negative or nothing is selected; last index when too large); on activate the
// selection is updated.
I32 sub_0ae3d50(Unk_DMenuItem* pItem, I32 msg, I32 value, I32 a3)
{
    SelGeo_Options* o = SelGeo_Opts();
    int64_t iCollection = o->m_collection;
    Unk_Background* pBg = SelGeo_GetBackground(o->m_level);
    I32 v = 0;
    if (pBg) {
        Unk_BgGeometry* pGeo = pBg->m_pBgGeometry;
        if ((uint32_t)iCollection < (uint32_t)pGeo->m_48) {
            const Unk_BgCollection* pCollection = SelGeo_GetCollectionC(pGeo, iCollection);
            if (value >= 0) {
                v = value;
                uint32_t n = (uint32_t)SelGeo_NumMeshInstances(pCollection);
                if (n <= (uint32_t)value)
                    v = n ? (I32)(n - 1) : 0;
            }
        }
    }
    I32 result = sub_0a29e90(pItem, msg, v, a3);
    if (msg == 4)
        sub_0ae2e60();
    return result;
}

// @func 0x00ae3e70
// "Show all" callback: on activate clears flag bit 2 of every background and flags 0..2 of
// every collection and its instances, then updates the selection.
bool sub_0ae3e70(Unk_DMenuItem* pItem, I32 msg)
{
    (void)pItem;
    if (msg != 4)
        return true;
    for (uint32_t i = 0; i < SelGeo_NumBackgrounds(); i++) {
        Unk_Background* pBg = SelGeo_GetBackground((int32_t)i);
        SelGeo_GetMutableFlags(pBg)->m_b2 = 0;
        Unk_BgGeometry* pGeo = pBg->m_pBgGeometry;
        for (uint32_t j = 0; j < (uint32_t)pGeo->m_48; j++)
            sub_0ae4a10(pGeo, (int32_t)j, 7, 0);
    }
    sub_0ae2e60();
    return true;
}

// @func 0x00ae4010
// Finds a mesh instance (pInstance +0x10: mesh, +0x18: sub-mesh instance) in the backgrounds:
// the collection whose key equals mesh +0x108, the slot holding the mesh, and the index of the
// sub-mesh instance (GetSubMeshInstance, mesh.h line 0x4d1, inlined).
void sub_0ae4010(Unk_SelectGeoResult* pResult, void* pInstance)
{
    pResult->m_00 = false;
    pResult->m_subMesh = -1;
    pResult->m_18 = -1;
    if (!pInstance)
        return;
    const uint8_t* pSub = *(const uint8_t* const*)((const uint8_t*)pInstance + 0x18);
    if (pSub && *(const uint64_t*)(pSub + 0x38))
        pResult->m_00 = true;
    const uint8_t* pMesh = *(const uint8_t* const*)((const uint8_t*)pInstance + 0x10);
    if (!pMesh)
        return;
    for (uint32_t iLevel = 0; iLevel < SelGeo_NumBackgrounds(); iLevel++) {
        Unk_BgGeometry* pGeo = SelGeo_GetBackground((int32_t)iLevel)->m_pBgGeometry;
        for (uint32_t j = 0; j < (uint32_t)pGeo->m_48; j++) {
            const Unk_BgCollection* pCollection = SelGeo_GetCollection(pGeo, (int32_t)j);
            if (*(const uint64_t*)(pMesh + 0x108) != SelGeo_CollKey(pCollection))
                continue;
            pResult->m_level = (int32_t)iLevel;
            pResult->m_collection = (int32_t)j;
            uint32_t n = (uint32_t)SelGeo_NumMeshInstances(pCollection);
            for (uint64_t k = 0; (uint32_t)k < n; k++) {
                if (SelGeo_Instances(pCollection)[k] != pMesh)
                    continue;
                pResult->m_instance = (int32_t)k;
                int64_t numSub = *(const int32_t*)(pMesh + 0x150);
                for (int64_t s = 0; s < numSub; s++) {
                    RECON_ASSERT(s < *(const int32_t*)(pMesh + 0x150), "iSubMesh < m_numSubMeshInstances",
                                 ".\\ndlib/render/ngen/mesh.h", "GetSubMeshInstance", 0x4d1);
                    if (*(const uint8_t* const*)(pMesh + 0x158) + s * 0x390 == pSub) {
                        pResult->m_18 = (int32_t)s + *(const int32_t*)(pMesh + 0xc4) + 1;
                        pResult->m_subMesh = (int32_t)s;
                        return;
                    }
                }
                return;
            }
        }
    }
}

// @func 0x00ae4290
// Selection update: when enabled, stores the value, copies the selection (level, collection,
// ...) into the debug options, resets +0x34, sets +0x38 to the last instance of the selected
// collection (0 without one) and refreshes (sub_0ae2e60).
void sub_0ae4290(Unk_SelectGeoState* pState, const int32_t* pValue)
{
    if (!pState->m_enabled)
        return;
    pState->m_04 = *pValue;
    memcpy(g_1526120 + 0x20, pState->m_08, 0x14);
    SelGeo_Options* o = SelGeo_Opts();
    Unk_Background* pBg = SelGeo_GetBackground(*(const int32_t*)pState->m_08);
    int32_t last = 0;
    if (pBg && pBg->m_pBgGeometry->m_48 != 0) {
        Unk_BgGeometry* pGeo = pBg->m_pBgGeometry;
        o->m_34 = 0;
        last = SelGeo_NumMeshInstances(SelGeo_GetCollectionC(pGeo, o->m_collection)) - 1;
    } else {
        o->m_34 = 0;
    }
    o->m_38 = last;
    sub_0ae2e60();
}

// (render-47) Helpers of 0xae43b0, each inlined twice there.
// Bit `bit` of the per-level bit array of the view data (view +0x08: 0x30-byte records indexed
// by level, bit array pointer at +0x20); 0 when either pointer is NULL [V 0xae4598..0xae45e6].
static inline uint32_t SelGeo_ViewBit(const uint8_t* pView, int32_t level, int32_t bit)
{
    const uint8_t* pLevels = *(const uint8_t* const*)(pView + 8);
    if (pLevels == NULL)
        return 0;
    const uint32_t* pBits = *(const uint32_t* const*)(pLevels + (int64_t)level * 0x30 + 0x20);
    if (pBits == NULL)
        return 0;
    return (pBits[bit >> 5] & (1u << (bit & 31))) >> (bit & 31);
}
// Label of a collection: with "Show SubMesh Names" (g_1526120 +0x1c) the name of sub-mesh
// `subMesh` of the collection's descriptor (+0x00: +0x04 count, +0x18 16-byte entries with the
// name first; "<unknown>" when out of range), otherwise the descriptor's name (+0x10)
// [V 0xae45f2..0xae4737].
static inline const char* SelGeo_Label(const Unk_BgGeometry* pGeo, int64_t iCollection, int32_t subMesh)
{
    if (g_1526120[0x1c] != 0) {
        const Unk_BgCollection* pCollection = SelGeo_GetCollectionC(pGeo, iCollection);
        const char* pName = "<unknown>";
        if (subMesh >= 0) {
            const uint8_t* pDesc = *(const uint8_t* const*)pCollection->m_data;
            if (subMesh < *(const int32_t*)(pDesc + 4))
                pName = *(const char* const*)(*(const uint8_t* const*)(pDesc + 0x18) + (int64_t)subMesh * 16);
        }
        return pName;
    }
    const Unk_BgCollection* pCollection = SelGeo_GetCollectionC(pGeo, iCollection);
    return *(const char* const*)(*(const uint8_t* const*)pCollection->m_data + 0x10);
}

// @func 0x00ae43b0
// (render-47) Per-frame selection update (called by PostRenderCameraFinalized with g_181a480).
// While g_1526120 +0x18 is set: queues a mesh ray cast 50 units along +z of final camera 0
// (sub_0b5c9f0, queue 0x3f / 0xd / layers 0) whose hit is written into the state itself through
// sub_0ae4000 / sub_0ae4010; formats a label for the selection in the options and one for the
// state (into a stack buffer that is never used: the print was compiled out); with no
// g_1524a70.field_20 +0x20 value, pad bit 0x80 of +0x900 toggles the hide flag of the selected
// collection and pad bit 0x20 of +0x900 takes the state's hit as the new selection (sub_0ae4290
// with the frame counter of the clock at g_1524a70.field_18 +0x120).
void sub_0ae43b0(Unk_SelectGeoState* pState)
{
    if (g_1526120[0x18] == 0)
        return;
    const Locator& loc = g_172db10[0].m_loc;
    Unk_Vec4 start = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, _mm_setzero_ps()));
    Unk_Vec4 end = _mm_add_ps(loc.m_pos.m, UnkQ_Rotate(loc.m_rot.m, _mm_setr_ps(0.0f, 0.0f, 50.0f, 0.0f)));
    // The callback's user data points to the result pointer: the state doubles as the
    // Unk_SelectGeoResult that sub_0ae4010 fills [V 0xae4402, 0xae4000].
    Unk_SelectGeoResult* pResult = (Unk_SelectGeoResult*)pState;
    sub_0b5c9f0(g_1a53a60, &start, &end, 0x3f, 0xd, 0, sub_0ae4000, &pResult);
    // UNRESOLVED: kept in an 8-byte stack slot ([rbp-0xe8]), as in 0xae3d10.
    int32_t frame = g_1524a70.field_18->field_120.m_frame;
    const uint8_t* pView = sub_0abb190((const Unk_RenderViewCtx*)g_177f750.m_18);
    if (g_1526120[0x18] == 0)
        return;
    char label[0x400];

    // The selection in the options.
    SelGeo_Options* o = SelGeo_Opts();
    Unk_Background* pBg = SelGeo_GetBackground(o->m_level);
    if (pBg != NULL && o->m_collection >= 0) {
        Unk_BgGeometry* pGeo = pBg->m_pBgGeometry;
        if (pGeo != NULL && (uint32_t)o->m_collection < (uint32_t)pGeo->m_48) {
            const uint32_t vis = SelGeo_ViewBit(pView, o->m_level, (int32_t)o->m_30);
            const char* pName = SelGeo_Label(pGeo, o->m_collection, (int32_t)o->m_2c);
            snprintf(label, sizeof(label), "%s (sm=%d vb=%d vis=%d)", pName, o->m_2c, o->m_30, vis);
            const Unk_BgCollection* pCollection = SelGeo_GetCollectionC(pGeo, o->m_collection);
            const uint8_t* pPad = (const uint8_t*)g_1524a70.field_18;
            if (*(const uint64_t*)((const uint8_t*)g_1524a70.field_20 + 0x20) == 0 && (int8_t)pPad[0x900] < 0) {
                sub_0ae4a10(pBg->m_pBgGeometry, o->m_collection, 1, (pCollection->m_data[0xd0] & 1) ^ 1);
                sub_0ae2e60();
            }
        }
    }

    // The state's own selection (the last ray hit).
    if (!pState->m_enabled)
        return;
    const int32_t* pSel = (const int32_t*)pState->m_08;   // level, collection, instance, sub-mesh, +0x18
    pBg = SelGeo_GetBackground(pSel[0]);
    if (pBg != NULL && pSel[1] >= 0) {
        const int64_t iCollection = pSel[1];
        Unk_BgGeometry* pGeo = pBg->m_pBgGeometry;
        if (pGeo != NULL && (uint32_t)iCollection < (uint32_t)pGeo->m_48) {
            const uint32_t vis = SelGeo_ViewBit(pView, pSel[0], pSel[4]);
            const char* pName = SelGeo_Label(pGeo, iCollection, pSel[3]);
            snprintf(label, sizeof(label), "%s (sm=%d vb=%d vis=%d)", pName, pSel[3], pSel[4], vis);
        }
    }
    if (*(const uint64_t*)((const uint8_t*)g_1524a70.field_20 + 0x20) == 0 &&
        (((const uint8_t*)g_1524a70.field_18)[0x900] & 0x20) != 0)
        sub_0ae4290(pState, &frame);
}

// @func 0x00ae4a10
// Sets the flag byte +0xd0 of a collection ((flags & ~clearMask) | setMask) and the same bits of
// every mesh instance in it (SetInstanceFlags), calling sub_0b533c0 after each change.
void sub_0ae4a10(Unk_BgGeometry* pGeo, int32_t iCollection, uint8_t clearMask, uint8_t setMask)
{
    Unk_BgCollection* pCollection = SelGeo_GetCollection(pGeo, iCollection);
    pCollection->m_data[0xd0] = (pCollection->m_data[0xd0] & ~clearMask) | setMask;
    sub_0b533c0(pCollection);
    Unk_BgCollection* pCount = SelGeo_GetCollection(pGeo, iCollection);
    for (uint32_t i = 0; i < (uint32_t)SelGeo_NumMeshInstances(pCount); i++)
        SetInstanceFlags(pGeo, iCollection, (int32_t)i, clearMask, setMask);
}

// =============================================================================================
// Fourth batch (render-47).
// =============================================================================================

// @func 0x00ae4bd0
// (render-47) Debug overlay of the selected sub-mesh's textures, called with g_181a480 and a
// window context by the frame code at 0x4070.  Runs when option byte g_1526120 +0x18 is set and
// either +0x1a is set or pad bit 0x10 of g_1524a70.field_18 +0x910 is down, and the selection
// state is enabled.  The selection (level, collection, instance, sub-mesh: the ints at state
// +0x08..+0x14) must resolve to a sub-mesh whose +0x38 object is set; that object's id (+0x64)
// is looked up in the geometry's material table (m_20, sub_0afe0f0).  Every texture of every
// technique of that material is drawn as a 1/16 x 1/9 screen tile (8 per row, one row band per
// technique) with its texture-manager index and uid; while +0x910 bit 7 is down the two name
// pointers (+0x18, +0x20) are printed too, and while +0x900 bit 7 is down a line is formatted
// into a stack buffer that is never used (the print was compiled out).
void sub_0ae4bd0(const Unk_SelectGeoState* pState, Unk_WindowContext* pWin)
{
    if (g_1526120[0x18] == 0)
        return;
    const uint8_t* pPad = (const uint8_t*)g_1524a70.field_18;
    if (g_1526120[0x1a] == 0 && (pPad[0x910] & 0x10) == 0)
        return;
    if (!pState->m_enabled)
        return;
    // The result (view data) is not used [V 0xae4c31..0xae4c36].
    sub_0abb190((const Unk_RenderViewCtx*)g_177f750.m_18);
    if (g_1526120[0x18] == 0)
        return;
    const int32_t* pSel = (const int32_t*)pState->m_08;   // level, collection, instance, sub-mesh
    Unk_Background* pBg = SelGeo_GetBackground(pSel[0]);
    if (pBg == NULL)
        return;
    const int64_t iCollection = pSel[1];
    if (iCollection < 0)
        return;
    Unk_BgGeometry* pGeo = pBg->m_pBgGeometry;
    if (pGeo == NULL)
        return;
    if ((uint32_t)iCollection >= (uint32_t)pGeo->m_48)
        return;
    const Unk_BgCollection* pCollection = SelGeo_GetCollection(pGeo, iCollection);
    if (pCollection == NULL)
        return;
    const uint8_t* pMesh = SelGeo_Instances(pCollection)[pSel[2]];
    if (pMesh == NULL)
        return;
    const int64_t iSubMesh = pSel[3];
    if (iSubMesh < 0 || iSubMesh >= *(const int32_t*)(pMesh + 0x150))
        return;
    const uint8_t* pSub = *(const uint8_t* const*)(pMesh + 0x158) + iSubMesh * 0x390;
    if (pSub == NULL)
        return;
    const uint8_t* pObj = *(const uint8_t* const*)(pSub + 0x38);
    if (pObj == NULL)
        return;
    Unk_MaterialTable* pTable = (Unk_MaterialTable*)pGeo->m_20;
    const uint32_t index = sub_0afe0f0(pTable, *(const uint32_t*)(pObj + 0x64));
    if (index == 0xffffffff)
        return;
    // The 0x28-byte table entry read as its texture collections [V 0xae4d88..0xae4dc4].
    const Unk_TextureCollectionSet* pSet =
        (const Unk_TextureCollectionSet*)((const uint8_t*)pTable->entries + (uint64_t)index * 0x28);
    if (pSet == NULL)
        return;
    if (pSet->m_numTextureCollections <= 0)
        return;
    for (int64_t t = 0; t < pSet->m_numTextureCollections; t++) {
        if (pSet->field_20[t].m_numTextures == 0)
            continue;
        int32_t drawn = 0;
        for (uint64_t k = 0; k < pSet->field_20[t].m_numTextures; k++) {
            Unk_LoadedTexture* pTex = (Unk_LoadedTexture*)pSet->field_20[t].m_textures[k];
            if (pTex == NULL)
                continue;
            void* view = pTex->m_view;
            if (view == NULL)
                continue;
            sub_0a869f0(pWin->m_08);
            SetPsTextures(pWin->m_08, 0, 1, &view);
            sub_0b4b920(pWin->m_08, g_179fb98.m_1a0[0], 0);
            sub_0b4b980(pWin->m_08, g_179fb98.m_108[0]);
            sub_0b4b840(pWin->m_08, g_179fb98.m_130[7], NULL, NULL, 0xff);
            const float u = (float)(drawn % 8) * 0.0625f;
            const float v = (float)(drawn / 8 + (int32_t)t) / 9.0f;
            sub_0b90ea0(g_1a79368, pWin->m_08, 0, 0, 0, 0.0625f, 0.11111111f, u, v);
            const float x = u * 1280.0f;
            float y = v * 720.0f;
            sub_0bade40(pWin, 0xffffffff, "%d", x, y, 0.7f, 0.7f,
                        (uint32_t)(pTex - GetTexture(g_1820740, 0)));
            y = y + 10.0f;
            sub_0bade40(pWin, 0xffffffff, "0x%X", x, y, 0.7f, 0.7f, pTex->m_uid);
            pPad = (const uint8_t*)g_1524a70.field_18;
            if ((int8_t)pPad[0x910] < 0) {
                const float yName = (float)drawn * 12.0f + y;
                sub_0bade40(pWin, 0xffffffff, "%s", 300.0f, yName, 0.5f, 0.5f, pTex->m_fileName);
                sub_0bade40(pWin, 0xffffffff, "%s", 300.0f, yName + 6.0f, 0.5f, 0.5f, pTex->m_20);
                pPad = (const uint8_t*)g_1524a70.field_18;
            }
            if ((int8_t)pPad[0x900] < 0) {
                char line[0x40];   // INFERRED size: the frame space between 0x70 and 0x30 below rbp
                sprintf(line, "Technique %d Texture %d Mgr Index %d\n", (int32_t)t, (int32_t)k,
                        (uint32_t)(pTex - GetTexture(g_1820740, 0)));
            }
            drawn++;
        }
    }
}

// =============================================================================================
// Third batch (render-35).
// =============================================================================================

// GetFlags (const, background.h; inlined): the render-frame flags inside a render job, otherwise
// the game-frame flags; no assert [V 0xae2efb..0xae2f19].
static inline const Unk_BgFlags* SelGeo_GetFlags(const Unk_Background* pBg)
{
    Unk_c6acc0_out info;
    if (sub_0c6acc0(&info) && info.field_38 < 0)
        return &pBg->m_120;
    return &pBg->m_11c;
}

// g_1526120 +0x48: the selected mesh instance (GetPlatformInstanceId), NULL without one [V 0xae31cb].
static inline void** SelGeo_SelectedInstance()
{
    return (void**)(g_1526120 + 0x48);
}

// @func 0x00ae2e60
// (render-35) Selection refresh: reads the hide flags of the selected background (flag bit 2),
// collection (+0xd0 bit 0) and instance (+0xb2 bit 1) back into the options, records the selected
// instance at g_1526120 +0x48 and, when the option byte g_1526120 +0x1b is set, clears flag bit 2
// on every collection of every background (sub_0ae4a10) and sets it again on the selected
// collection and on its instances m_34..m_38.
void sub_0ae2e60(void)
{
    SelGeo_Options* o = SelGeo_Opts();
    Unk_Background* pBg = SelGeo_GetBackground(o->m_level);
    Unk_BgGeometry* pGeo = NULL;
    bool haveCollection;
    int64_t iCollection;
    const int64_t collection = o->m_collection;
    if (pBg == NULL)
        goto none;
    {
        pGeo = pBg->m_pBgGeometry;
        const uint32_t numCollections = pGeo->m_48;
        o->m_hideLevel = ~(uint32_t)(*(const uint16_t*)SelGeo_GetFlags(pBg) >> 2) & 1;
        if (collection < 0 || (uint32_t)collection >= numCollections)
            goto none;
    }
    {
        const int32_t instance = o->m_instance;
        int32_t index = -1;
        if (instance >= 0) {
            index = instance;
            if (!((uint32_t)instance < (uint32_t)SelGeo_NumMeshInstances(SelGeo_GetCollectionC(pGeo, collection))))
                index = -1;
        }
        *SelGeo_SelectedInstance() = NULL;
        o->m_hideColl = ~(uint32_t)SelGeo_GetCollectionC(pGeo, collection)->m_data[0xd0] & 1;
        haveCollection = true;
        iCollection = collection;
        if (index >= 0) {
            // HasInstanceFlags (this file, line 0x3d; inlined).
            const Unk_BgCollection* pColl = SelGeo_GetCollectionC(pGeo, collection);
            RECON_ASSERT(index < SelGeo_NumMeshInstances(pColl), "instanceIndex < pCollection->m_numMeshInstances",
                         s_file, "HasInstanceFlags", 0x3d);
            o->m_hideInst = ((SelGeo_Instances(pColl)[index][0xb2] >> 1) & 1) ^ 1;
            // GetPlatformInstanceId (this file, line 0x78; inlined).
            pColl = SelGeo_GetCollectionC(pGeo, collection);
            RECON_ASSERT(index < SelGeo_NumMeshInstances(pColl), "instanceIndex < pCollection->m_numMeshInstances",
                         s_file, "GetPlatformInstanceId", 0x78);
            *SelGeo_SelectedInstance() = SelGeo_Instances(pColl)[index];
        }
        goto update;
    }
none:
    *SelGeo_SelectedInstance() = NULL;
    haveCollection = false;
    iCollection = 0xffffffff;
update:
    if (g_1526120[0x1b] == 0)
        return;
    for (uint32_t i = 0; i < SelGeo_NumBackgrounds(); i++) {
        Unk_Background* pOther = SelGeo_GetBackground((int32_t)i);   // not checked for NULL
        if (pOther->m_pBgGeometry->m_48 == 0)
            continue;
        for (uint32_t c = 0; c < pOther->m_pBgGeometry->m_48; c++)
            sub_0ae4a10(pOther->m_pBgGeometry, (int32_t)c, 4, 0);
    }
    if (!haveCollection)
        return;
    {
        Unk_BgCollection* pColl = SelGeo_GetCollection(pGeo, (int32_t)iCollection);
        pColl->m_data[0xd0] |= 4;
        sub_0b533c0(pColl);
        int64_t j = (int32_t)o->m_34;
        if (j > o->m_38)
            return;
        do {
            Unk_BgCollection* pC = SelGeo_GetCollection(pGeo, iCollection);
            RECON_ASSERT(j < SelGeo_NumMeshInstances(pC), "instanceIndex < pCollection->m_numMeshInstances", s_file,
                         "SetInstanceFlags", 0x4d);
            SelGeo_Instances(pC)[j][0xb2] |= 4;
            sub_0b533c0(pC);
        } while (j++ < o->m_38);
    }
}
