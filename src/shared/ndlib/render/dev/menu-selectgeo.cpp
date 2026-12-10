// Reconstruction of shared/src/ndlib/render/dev/menu-selectgeo.cpp (TU 1277,
// 0xae2c50..0xae50cb, 26 functions; the menu callbacks and small helpers are reconstructed here)
// by render-1.  Path from the TU's unique __FILE__ string (assert in HasInstanceFlags).
//
// "Select Background" debug menu: choose a level, model or mesh instance of the background
// geometry and enable, highlight or edit it.  The menu builder (0xae3480) creates submenus whose
// callbacks are the functions below; activation is message 4 (unk/level.h).
//
// Not reconstructed (claims released): the menu builder 0xae3480, the selection update 0xae2e60,
// the submenu fillers 0xae3aa0 / 0xae3d50 / 0xae3e70, the instance lookup 0xae4010, 0xae4290,
// 0xae43b0, 0xae4a10 and 0xae4bd0.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/level.h"     // debug menu
#include "unk/process.h"   // Clock, Unk_1524a70_18
#include "unk/startup.h"   // g_1524a70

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
// Instance lookup result filled by 0xae4010 [V 0xae4021..0xae41e6].  INFERRED layout.
struct Unk_SelectGeoResult;

// Same-TU functions not reconstructed yet.
void sub_0ae2e60(void);
void sub_0ae4290(Unk_SelectGeoState* pState, const int32_t* pValue);
void sub_0ae4010(Unk_SelectGeoResult* pResult, void* pInstance);

static Unk_SelectGeoState g_181a480;   // INFERRED: TU-owned (only this TU's code takes its address)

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
        // UNRESOLVED: the original keeps this in an 8-byte stack slot ([rbp-8]); a wider type?
        int32_t frame = g_1524a70.field_18->field_120.m_frame;
        sub_0ae4290(&g_181a480, &frame);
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
