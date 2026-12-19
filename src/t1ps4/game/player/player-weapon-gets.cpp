// t1ps4/src/game/player/player-weapon-gets.cpp (TU 506, 0x4df030..0x4e053d, 29 functions).
// Reconstruction by o55-gply-10.  Path from the unique source path string of the TU (the assert
// file string of WeaponSetWeaponOverlayBase / WeaponSetWeaponOverlayDrawHolster).
//
// Player weapon helpers: getters / setters of the player's anim-control data block
// (sub_09fa7b0, members +0x100..+0x110), an eased value kept in +0x100 (sub_04df490, with its
// target / time in the file statics g_15eac28 / g_15eac2c), lookups in the player's weapon
// settings record (Unk_6bf4c273 below) by weapon type, and the weapon animation overlays:
// WeaponSetWeaponOverlayBase picks the base / melee-base overlay sets by weapon kind
// ("weapon-base-*", "weapon-melee-base-*"), two sets from tables indexed by weapon bytes +0x700 /
// +0x701 and the sub-type set, then restarts the player's base-layer state when an overlay
// changed; WeaponSetWeaponOverlayDrawHolster picks "weapon-draw-holster-*".
//
// Player members are reached by offset (no Player layout is declared yet): +0x1088 (slots
// 0x2a0, 0x310, 0x318), +0x10f8 (slot 0x38), +0x1108 (slot 0x38), +0x1178 (slot 0x58), +0x1190
// (slot 0x128), +0x2528 move mode, +0x2788 (slot 0xe0).  The weapon: U16 flags +0x748 (bit 4:
// broken melee weapon [I from "weapon-base-broken-melee"]), signed bytes +0x700 / +0x701.
//
// Several functions call sub_04a0d90 (or sub_07dcc00) once without using the result before the
// call whose result they use (0x4df03a, 0x4df4a2, 0x4df4db): kept, UNRESOLVED why.
// The "No overlay for weapon sub-type '%s'" message gets "" as its argument in the image.
//
// Names with evidence: WeaponSetWeaponOverlayBase, WeaponSetWeaponOverlayDrawHolster (assert
// function names).  Others are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"          // Process, Clock, Unk_ProcessFromHandle, sub_0a7f240, sub_0a7f180, sub_0a7de20
#include "unk/game-object.h"      // Character, sub_07dcc00
#include "unk/bound-frame.h"      // BoundFrame
#include "unk/anim-layer.h"       // Unk_AnimOverlays, Unk_AnimFadeParams, sub_09fa7b0, layer helpers
#include "unk/game-ai.h"          // sub_06c11b0, sub_049c950, g_15dee08
#include "unk/script.h"           // LookupPointer, LookupPointerOrDefault, Unk_DcMap, sub_0bc4820
#include "unk/state-script.h"     // g_1642b90, sub_0776d40
#include "unk/game-player.h"      // Unk_WeaponDef, sub_04a0d90, sub_04b0050, sub_0472b10, g_15f5110

#define PLAYER_WEAPON_GETS_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-weapon-gets.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Entry of the weapon settings record: one per weapon type.  File-local.  [V 0x4df7db, 0x4dfa3b]
struct Unk_6bf4c273Entry
{
    uint32_t pad_00;
    float    m_04;   // +0x04 [V] returned by sub_04df6c0
    uint32_t m_08;   // +0x08 [V] returned by sub_04df800
};
// The player's weapon settings record: sub_04a0d90(player)->+0x48, else the default record
// LookupPointer(0x6bf4c273).  File-local; offsets [V], roles [I].
struct Unk_6bf4c273
{
    uint8_t                  pad_00[8];
    uint8_t                  m_08;           // +0x08 [V 0x4df62b] non-zero: eased target 0
    bool                     m_09;           // +0x09 [V 0x4df06d]
    bool                     m_0a;           // +0x0a [V 0x4df071]
    uint8_t                  m_0b;           // +0x0b [V 0x4df0e0]
    uint8_t                  pad_0c[4];
    const Unk_6bf4c273Entry* m_10;           // +0x10 [V] weapon types 1, 4
    const Unk_6bf4c273Entry* m_18;           // +0x18 [V] types 2, 11
    const Unk_6bf4c273Entry* m_20;           // +0x20 [V] type 3
    const Unk_6bf4c273Entry* m_28;
    const Unk_6bf4c273Entry* m_30;           // +0x30 [V] type 6
    const Unk_6bf4c273Entry* m_38;           // +0x38 [V] types 7, 8
    uint32_t                 m_overlaySet;   // +0x40 [V] overlay set id (sub_04e0470)
};

uint8_t g_15eac20;          // [V] lea access (extern form)
static I32   g_15eac24;     // [V] clock frame stamp (sub_04df420)
static float g_15eac28;     // [V] eased target (sub_04df440 / sub_04df450)
static float g_15eac2c;     // [V] easing time (seconds for 0 -> 1 [I])

// Overlay set ids from tables in .rodata, indexed by the weapon's bytes +0x701 / +0x700
// (clamped to 6); the second table of each pair is used when g_15dee08 +0x32 (network game) is
// set.  [V 0x10e3640, 0x10e3660, 0x10e3680, 0x10e36a0]
static const U32 kOverlay701[7] = { 0x08c6ce7d, 0x90c58f01, 0xe669198b, 0xdb69e53e, 0x3daa293e,
                                    0x19c4168a, 0xcefbb28c };
static const U32 kOverlay701Net[7] = { 0x9db50ecc, 0x68ff4cd1, 0x1e53da5b, 0x9a7104cb, 0xa8d9e98f,
                                       0x8cb7d63b, 0x36c1715c };
static const U32 kOverlay700[7] = { 0xf03f9cce, 0x3ff416b8, 0x49588032, 0x8d8b468f, 0xc5537b8d,
                                    0xe13d4439, 0x61ca2b35 };
static const U32 kOverlay700Net[7] = { 0x46ee5b22, 0xe84d1b64, 0x9ee18dee, 0xfbf46a43, 0x7382bc61,
                                       0x57ec83d5, 0xb67326e9 };

// INFERRED helpers (inlined accessors).
static inline Unk_AnimOverlays* Overlays(Character* pPlayer)
{
    return UNK_AT(Unk_AnimOverlays*, sub_07dcc00(pPlayer), 0x48);
}
static inline Unk_9fa7b0_Data* AnimData(Character* pPlayer)
{
    return sub_09fa7b0(sub_07dcc00(pPlayer));
}
static inline const Unk_6bf4c273* SettingsOrDefault(Character* pPlayer)
{
    const Unk_6bf4c273* s = UNK_AT(const Unk_6bf4c273*, sub_04a0d90(pPlayer), 0x48);
    if (s == NULL)
        s = (const Unk_6bf4c273*)LookupPointer(0x6bf4c273);
    return s;
}
// INFERRED: frame counts passed by address to sub_0a7de20 (built in the caller's frame).
static inline bool Unk_FramesSince(Character* pPlayer, I32 frames, I32 start)
{
    return sub_0a7de20(pPlayer, &frames, &start);
}
static inline const Unk_6bf4c273Entry* Entry(const Unk_6bf4c273* s, const Unk_6bf4c273* def,
                                            const Unk_6bf4c273Entry* Unk_6bf4c273::*m)
{
    return s && s->*m ? s->*m : def->*m;
}

// @func 0x004df030
// Settings byte +0x09 or +0x0a by the result of the +0x1088 object's slot 0x2a0.
bool sub_04df030(Character* pPlayer)
{
    (void)sub_04a0d90(pPlayer);   // UNRESOLVED: result unused
    const Unk_6bf4c273* s = SettingsOrDefault(pPlayer);
    void* p1088 = UNK_AT(void*, pPlayer, 0x1088);
    return UNK_VCALL(U32, p1088, 0x2a0)(p1088) ? s->m_09 : s->m_0a;
}

// @func 0x004df090
// The toggle byte +0x24 of the current instance's record (sub_09e2d10) differs from the settings
// byte +0x0b of the layer's snapshot record (true / false when either is missing).
bool sub_04df090(Unk_AnimStateLayer* pLayer)
{
    bool a = false;
    bool b = true;
    if (pLayer) {
        const Unk_6bf4c273* s = NULL;
        Unk_AnimStateSnapshot* pSnap = sub_09fbdb0(pLayer);
        if (pSnap && UNK_AT(const U8*, pSnap, 0x58))
            s = UNK_AT(const Unk_6bf4c273*, UNK_AT(const U8*, pSnap, 0x58), 0x48);
        Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
        const U8* pRec = pInst ? (const U8*)sub_09e2d10(pInst) : NULL;
        b = s ? s->m_0b != 0 : true;
        a = pRec ? pRec[0x24] == 1 : false;
    }
    return a ? !b : b;
}

// @func 0x004df120
void sub_04df120(Unk_AnimStateLayer* pLayer)
{
    if (pLayer) {
        if (Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer)) {
            if (U8* pRec = (U8*)sub_09e2d10(pInst))
                pRec[0x24] ^= 1;
        }
    }
}

// @func 0x004df150
void sub_04df150(Unk_AnimStateLayer* pLayer, uint8_t value)
{
    if (pLayer) {
        if (Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer)) {
            if (U8* pRec = (U8*)sub_09e2d10(pInst))
                pRec[0x25] = value;
        }
    }
}

// @func 0x004df180
void sub_04df180(Character* pPlayer, float f)
{
    AnimData(pPlayer)->m_10c = f;
}

// @func 0x004df1b0
void sub_04df1b0(Character* pPlayer, float f)
{
    AnimData(pPlayer)->m_110 = f;
}

// @func 0x004df1e0
void sub_04df1e0(Character* pPlayer, bool b)
{
    AnimData(pPlayer)->m_108 = b;
}

// @func 0x004df210
bool sub_04df210(Character* pPlayer)
{
    return AnimData(pPlayer)->m_108;
}

// @func 0x004df230
void sub_04df230(Character* pPlayer, bool b)
{
    AnimData(pPlayer)->m_109 = b;
}

// @func 0x004df260
bool sub_04df260(Character* pPlayer)
{
    return AnimData(pPlayer)->m_109;
}

// @func 0x004df280
// Frame (sub_09b6bb0) of the current instance of the first of the layers 0xb92d6b63..0xb92d6b67
// that has one; 0 when none has.
float sub_04df280(Character* pPlayer)
{
    for (U32 i = 0; i < 5; i++) {
        Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pPlayer), 0xb92d6b63 + i);
        if (pLayer && sub_09fbd50(pLayer))
            return sub_09b6bb0(sub_09fbd50(pLayer));
    }
    return 0.0f;
}

// @func 0x004df380
// While m_108 is set and m_109 clear: set m_109 once sub_04df280 reaches the threshold
// (g_1520268 when g_15eac20 is set, else the player record's +0x18 or +0x14 by g_15f5110 +0xdc).
void sub_04df380(Character* pPlayer)
{
    Unk_9fa7b0_Data* pData = AnimData(pPlayer);
    const U8* pRec = sub_04a0f10(pPlayer);
    const float f = sub_04df280(pPlayer);
    if (pData->m_108 && !pData->m_109) {
        if (g_15eac20) {
            if (f >= g_1520268)
                pData->m_109 = true;
        } else if (g_15f5110[0xdc]) {
            if (f >= UNK_AT(float, pRec, 0x18))
                pData->m_109 = true;
        } else if (f >= UNK_AT(float, pRec, 0x14)) {
            pData->m_109 = true;
        }
    }
}

// @func 0x004df420
void sub_04df420(Character* pPlayer)
{
    g_15eac24 = pPlayer->field_b0->m_frame;
}

// @func 0x004df440
void sub_04df440(Character* pPlayer, float f)
{
    g_15eac28 = f;
}

// @func 0x004df450
float sub_04df450(Character* pPlayer)
{
    return g_15eac28;
}

// @func 0x004df460
void sub_04df460(Character* pPlayer, float f)
{
    g_15eac2c = f;
}

// @func 0x004df470
float sub_04df470(Character* pPlayer)
{
    return AnimData(pPlayer)->m_100;
}

// @func 0x004df490
// Eases m_100 towards g_15eac28 (capped by the +0x2788 object's slot 0xe0; 0 when the settings
// byte +0x08 is set) at 1 / g_15eac2c per second.  The target is reset to 0 (time 0.1 s) while
// the +0x1088 object's slot 0x318 is true, within 300 frames of g_15eac24, while the +0x1108
// object's slot 0x38 is true, or for weapon types 0, 5, 7, 8, 14; and to 0 (time 0.2 s) for types
// 6, 9, 10, types 1 / 4 outside the states 0x12d842c0 / 0x48c615d8, or when the +0x1088 object's
// slot 0x310 is false.
void sub_04df490(Character* pPlayer)
{
    (void)sub_04a0d90(pPlayer);   // UNRESOLVED: result unused
    const Unk_6bf4c273* s = SettingsOrDefault(pPlayer);
    Unk_9fa7b0_Data* pData = AnimData(pPlayer);
    (void)sub_07dcc00(pPlayer);   // UNRESOLVED: result unused
    if (pPlayer->field_b0->m_frame < g_15eac24)
        g_15eac24 = 0;
    const U32 type = sub_04a12f0(pPlayer);
    if (UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1088), 0x318)(UNK_AT(void*, pPlayer, 0x1088)) ||
        !Unk_FramesSince(pPlayer, 300, g_15eac24) ||
        UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1108), 0x38)(UNK_AT(void*, pPlayer, 0x1108)) ||
        type == 14 || type == 0 || type == 8 || type == 5 || type == 7) {
        g_15eac28 = 0.0f;
        g_15eac2c = 0.1f;
    } else if (type == 6 || type == 9 || type == 10 ||
               ((type == 1 || type == 4) && sub_0a7f240(pPlayer) != 0x12d842c0 &&
                sub_0a7f240(pPlayer) != 0x48c615d8) ||
               !UNK_VCALL(bool, UNK_AT(void*, pPlayer, 0x1088), 0x310)(UNK_AT(void*, pPlayer, 0x1088))) {
        g_15eac28 = 0.0f;
        g_15eac2c = 0.2f;
    }
    float limit = g_15eac28;
    if (void* p2788 = UNK_AT(void*, pPlayer, 0x2788)) {
        const float cap = UNK_VCALL(float, p2788, 0xe0)(p2788);
        limit = limit < cap ? limit : cap;
    }
    if (s->m_08)
        limit = 0.0f;
    const float cur = pData->m_100;
    const float step = (1.0f / g_15eac2c) * GetProcessDeltaTime();
    float next;
    if (g_15eac28 > cur) {
        next = cur + step;
        next = next < limit ? next : limit;
    } else {
        next = cur - step;
        next = next > limit ? next : limit;
    }
    pData->m_100 = next;
}

// @func 0x004df6c0
// Float +0x04 of the settings entry for the weapon's type (0 for types 5, 9, 10 and unknown).
float sub_04df6c0(Unk_ProcessHandleRec* pWeaponRec, U32 weaponId, Character* pPlayer)
{
    const Unk_6bf4c273* s = UNK_AT(const Unk_6bf4c273*, sub_04a0d90(pPlayer), 0x48);
    const Unk_6bf4c273* def = (const Unk_6bf4c273*)LookupPointer(0x6bf4c273);
    const Unk_6bf4c273Entry* e;
    switch (sub_06c11b0(Unk_ProcessFromHandle(pWeaponRec, weaponId))) {
    case 1: case 4:  e = Entry(s, def, &Unk_6bf4c273::m_10); break;
    case 2: case 11: e = Entry(s, def, &Unk_6bf4c273::m_18); break;
    case 3:          e = Entry(s, def, &Unk_6bf4c273::m_20); break;
    case 6:          e = Entry(s, def, &Unk_6bf4c273::m_30); break;
    case 7: case 8:  e = Entry(s, def, &Unk_6bf4c273::m_38); break;
    default:         return 0.0f;
    }
    return e->m_04;
}

// @func 0x004df7f0
float sub_04df7f0()
{
    return 0.2f;
}

// @func 0x004df800
// Unless the process of the handle at g_15f5110 +0x18 is alive, or the move mode's byte +0x4c is
// set while the base layer is in state 0x41c84248 with fewer than 2 instances: sets the weapon
// overlays (sub_04dfa60) and returns U32 +0x08 of the settings entry for the weapon's type
// (0 otherwise).
uint32_t sub_04df800(Unk_ProcessHandleRec* pWeaponRec, U32 weaponId, Character* pPlayer, uint32_t a)
{
    Unk_ProcessHandleRec* pRec = UNK_AT(Unk_ProcessHandleRec*, g_15f5110, 0x18);
    const U32 id = UNK_AT(U32, g_15f5110, 0x20);
    if (pRec && id && pRec->m_pProcess && pRec->m_pProcess->field_8c == id)
        return 0;
    if (sub_0472b10((U8*)pPlayer + 0x2528)[0x4c] &&
        sub_09cd890(sub_09fad80(sub_07dcc00(pPlayer))) == 0x41c84248 &&
        sub_09fbc70(sub_09fad80(sub_07dcc00(pPlayer))) < 2)
        return 0;
    sub_04dfa60(pPlayer, Unk_ProcessFromHandle(pWeaponRec, weaponId), a);
    const Unk_6bf4c273* s = UNK_AT(const Unk_6bf4c273*, sub_04a0d90(pPlayer), 0x48);
    const Unk_6bf4c273* def = (const Unk_6bf4c273*)LookupPointer(0x6bf4c273);
    const Unk_6bf4c273Entry* e;
    switch (sub_06c11b0(Unk_ProcessFromHandle(pWeaponRec, weaponId))) {
    case 1: case 4:  e = Entry(s, def, &Unk_6bf4c273::m_10); break;
    case 2: case 11: e = Entry(s, def, &Unk_6bf4c273::m_18); break;
    case 3:          e = Entry(s, def, &Unk_6bf4c273::m_20); break;
    case 6:          e = Entry(s, def, &Unk_6bf4c273::m_30); break;
    case 7: case 8:  e = Entry(s, def, &Unk_6bf4c273::m_38); break;
    default:         return 0;
    }
    return e->m_08;
}

// @func 0x004dfa60
// Base, draw-holster and settings overlay sets for pWeapon.
void sub_04dfa60(Character* pPlayer, void* pWeapon, uint32_t holster)
{
    const Unk_WeaponDef* pDef = NULL;
    if (pWeapon)
        pDef = sub_06bfbf0(pWeapon);
    WeaponSetWeaponOverlayBase(pPlayer, pWeapon);
    WeaponSetWeaponOverlayDrawHolster(pPlayer, pDef, holster);
    const U32 set = SettingsOrDefault(pPlayer)->m_overlaySet;
    Overlays(pPlayer)->sub_09ee180(set, false);
}

// @func 0x004dfae0
// Overlay set of the weapon sub-type (map 0x15b04faa; "weapon-sub-type-none" when the sub-type
// is missing from it or there is no map).
void sub_04dfae0(Character* pPlayer, const Unk_WeaponDef* pDef)
{
    Unk_AnimOverlays* pOverlays = Overlays(pPlayer);
    const U32 subType = pDef ? pDef->m_subType : 0xf114b39d;
    U32 set = sub_04b0050("weapon-sub-type-none");
    if (const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(0x15b04faa, NULL)) {
        if (const U32* pSet = (const U32*)sub_0bc4820(pMap, subType))
            set = *pSet;
        else
            sub_0776d40(&g_1642b90, "No overlay for weapon sub-type '%s'\n", "");
    }
    pOverlays->sub_09ee180(set, false);
}

// @func 0x004dfb70
void WeaponSetWeaponOverlayBase(Character* pPlayer, void* pWeapon)
{
    if (!sub_07dcc00(pPlayer))
        return;
    Unk_AnimOverlays* pOverlays = Overlays(pPlayer);
    const U32 oldBase = pOverlays->sub_09ee550(0xa7529afb);
    const U32 oldMelee = pOverlays->sub_09ee550(0xc4b205c6);

    const Unk_WeaponDef* pDef = NULL;
    U32 kind = 0;
    bool broken = false;
    if (pWeapon) {
        pDef = sub_06bfbf0(pWeapon);
        broken = (UNK_AT(U16, pWeapon, 0x748) & 0x10) != 0;
        kind = pDef->m_kind;
    }
    U32 base = 0;
    U32 melee = 0;
    switch (kind) {
    case 0:
        base = sub_04b0050("weapon-base-no-weapon");
        melee = sub_04b0050("weapon-melee-base-no-weapon");
        break;
    case 1: case 4:
        base = sub_04b0050("weapon-base-pistol");
        melee = sub_04b0050("weapon-melee-base-pistol");
        break;
    case 2: case 3: case 11:
        base = sub_04b0050("weapon-base-long-gun");
        melee = sub_04b0050("weapon-melee-base-long-gun");
        break;
    case 5: case 10: case 14:
        base = sub_04b0050("weapon-base-pick-up");
        melee = sub_04b0050("weapon-melee-base-pick-up");
        break;
    case 6:
        base = sub_04b0050("weapon-base-pipe");
        melee = sub_04b0050("weapon-melee-base-pipe");
        break;
    case 7:
        base = sub_04b0050("weapon-base-machete");
        melee = sub_04b0050("weapon-melee-base-machete");
        break;
    case 8:
        base = sub_04b0050("weapon-base-shiv");
        melee = sub_04b0050("weapon-melee-base-shiv");
        break;
    case 9:
        base = sub_04b0050("weapon-base-flashlight");
        melee = sub_04b0050("weapon-melee-base-flashlight");
        break;
    case 13:
        base = sub_04b0050("weapon-base-bow");
        melee = sub_04b0050("weapon-melee-base-bow");
        break;
    default:
        RECON_ASSERT_FAIL("0", PLAYER_WEAPON_GETS_FILE, "WeaponSetWeaponOverlayBase", "", 0x1d2);
        break;
    }
    if (broken)
        base = sub_04b0050("weapon-base-broken-melee");
    pOverlays->sub_09ee180(base, false);
    pOverlays->sub_09ee180(melee, false);

    const U32 i701 = pWeapon ? ((U32)(I32)UNK_AT(int8_t, pWeapon, 0x701) < 6 ? (U32)(I32)UNK_AT(int8_t, pWeapon, 0x701) : 6)
                             : 0;
    pOverlays->sub_09ee180((g_15dee08[0x32] ? kOverlay701Net : kOverlay701)[i701], false);
    const U32 i700 = pWeapon ? ((U32)(I32)UNK_AT(int8_t, pWeapon, 0x700) < 6 ? (U32)(I32)UNK_AT(int8_t, pWeapon, 0x700) : 6)
                             : 0;
    pOverlays->sub_09ee180((g_15dee08[0x32] ? kOverlay700Net : kOverlay700)[i700], false);

    sub_04dfae0(pPlayer, pDef);

    Character* pOwner = (Character*)sub_049c950(pPlayer);
    if (pOwner == NULL)
        return;
    if (pOverlays->sub_09ee550(0xa7529afb) == oldBase && pOverlays->sub_09ee550(0xc4b205c6) == oldMelee)
        return;
    if (void* p10f8 = UNK_AT(void*, pOwner, 0x10f8))
        UNK_VCALL(void, p10f8, 0x38)(p10f8);
    const U8* pRec = (const U8*)sub_04a0d90(pOwner);
    if (sub_09cd840(sub_09fad80(sub_07dcc00(pOwner))))
        return;
    if (sub_0a7f180(pOwner, 0x25d76468) || sub_0a7f180(pOwner, 0xfa711f68) ||
        sub_0a7f180(pOwner, 0xbc9990a7) || sub_0a7f180(pOwner, 0x5ec9a3e7) ||
        sub_0a7f180(pOwner, 0xaf717545) || sub_0a7f180(pOwner, 0x4f875693))
        return;
    if (UNK_AT(U32, pRec, 8) != 0)
        return;
    void* p1190 = UNK_AT(void*, pOwner, 0x1190);
    if (UNK_VCALL(bool, p1190, 0x128)(p1190))
        return;
    void* p1178 = UNK_AT(void*, pOwner, 0x1178);
    if (UNK_VCALL(bool, p1178, 0x58)(p1178))
        return;
    const U32 state = sub_09cd890(sub_09fa100(sub_07dcc00(pOwner), 0x7339d08c));
    if (state == 0x66d4bf80)
        return;
    // Restart the base layer's current state at its phase so the new overlays apply.
    BoundFrame apRef;
    sub_09ce7a0(sub_09fad80(sub_07dcc00(pOwner)), &apRef);
    const float phase = sub_09fbd50(sub_09fad80(sub_07dcc00(pOwner)))->sub_09e2e50();
    Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(pOwner), 0x7339d08c);
    Unk_AnimFadeParams params;
    params.m_a0 = phase;
    params.m_a4 = 0.5f;
    params.m_a8 = 0.5f;
    params.m_c8 = 5;
    params.m_apRef = apRef;
    params.m_hasApRef = 1;
    params.m_c9_9 = 0;
    sub_09cd0d0(pLayer, state, &params);
}

// @func 0x004e0320
void WeaponSetWeaponOverlayDrawHolster(Character* pPlayer, const Unk_WeaponDef* pDef, uint32_t holster)
{
    (void)sub_09fa7a0(sub_07dcc00(pPlayer));   // UNRESOLVED: result unused
    Unk_AnimOverlays* pOverlays = Overlays(pPlayer);
    const U32 kind = pDef ? pDef->m_kind : 0;
    U32 set;
    if (kind == 5) {
        set = sub_04b0050("weapon-draw-holster-grenade");
    } else if (sub_0a7f240(pPlayer) == 0xd69dcc37) {
        if (holster == 1)
            set = sub_04b0050("weapon-draw-holster-pistol-holster2");
        else
            set = sub_04b0050("weapon-draw-holster-pistol");
    } else {
        switch (kind) {
        case 0: case 10:
            set = sub_04b0050("weapon-draw-holster-no-weapon");
            break;
        case 1: case 4:
            if (holster == 1)
                set = sub_04b0050("weapon-draw-holster-pistol-holster2");
            else
                set = sub_04b0050("weapon-draw-holster-pistol");
            break;
        case 2: case 3: case 11:
            if (holster == 3)
                set = sub_04b0050("weapon-draw-holster-long-gun-holster2");
            else
                set = sub_04b0050("weapon-draw-holster-long-gun");
            break;
        case 6:  set = sub_04b0050("weapon-draw-holster-pipe"); break;
        case 7:  set = sub_04b0050("weapon-draw-holster-machete"); break;
        case 8:  set = sub_04b0050("weapon-draw-holster-shiv"); break;
        case 9:  set = sub_04b0050("weapon-draw-holster-flashlight"); break;
        case 13: set = sub_04b0050("weapon-draw-holster-bow"); break;
        case 14: set = sub_04b0050("weapon-draw-holster-grenade"); break;
        default:
            RECON_ASSERT_FAIL("0", PLAYER_WEAPON_GETS_FILE, "WeaponSetWeaponOverlayDrawHolster", "", 0x24c);
            return;
        }
    }
    pOverlays->sub_09ee180(set, false);
}

// @func 0x004e0470
void sub_04e0470(Character* pPlayer)
{
    const U32 set = SettingsOrDefault(pPlayer)->m_overlaySet;
    Overlays(pPlayer)->sub_09ee180(set, false);
}

// @func 0x004e04b0
// Same body as sub_04e0470.
void sub_04e04b0(Character* pPlayer)
{
    const U32 set = SettingsOrDefault(pPlayer)->m_overlaySet;
    Overlays(pPlayer)->sub_09ee180(set, false);
}

// @func 0x004e04f0
void sub_04e04f0(Character* pPlayer, uint32_t v)
{
    AnimData(pPlayer)->m_10a = v == 0;
}

// @func 0x004e0520
uint32_t sub_04e0520(Character* pPlayer)
{
    return !AnimData(pPlayer)->m_10a;
}
