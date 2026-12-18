// t1ps4/src/game/net/net-buff-manager.cpp (TU 401, 0x38d2f0..0x38dcf7, 11 functions).
// Reconstruction by o55-gnet-1.  Path and OnBuffAltered from the assert in 0x38d870
// ('pWeapon', line 0x101).
//
// The buff manager is the .data object g_151dbf8.  Its queries ask the net player tracker
// in network games (byte g_15dee08+0x32) and the player's +0x11c0 object otherwise.  No
// member reads 'this': callers inside this TU pass an undefined rdi (dead argument).
// Class name INFERRED from the file name; query names are UNRESOLVED (sub_ placeholders).
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/state-script.h"   // Unk_ScriptPointer, sub_002e8f0
#include "unk/bound-frame.h"    // Locator
#include "unk/game-object.h"    // sub_07be670
#include "unk/game-ai.h"       // sub_06c0f30
#include "unk/game-net.h"

#define NET_BUFF_MANAGER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-buff-manager.cpp"

// Player members touched here (Player is not declared; offsets [V]).
static inline void* Unk_PlayerBuffs(Process* pPlayer)        // +0x11c0 inventory-like object [V 0x38d445]
{
    return *(void**)((U8*)pPlayer + 0x11c0);
}
static inline void* Unk_PlayerWeapons(Process* pPlayer)      // +0x1088 weapon slots [V 0x38d908]
{
    return *(void**)((U8*)pPlayer + 0x1088);
}
static inline I32 Unk_PlayerScreenIndex(Process* pPlayer)    // +0x27d4 [V 0x38dbc3]
{
    return *(I32*)((U8*)pPlayer + 0x27d4);
}

// Static invoker stored in g_159a128 by Init; forwards to sub_038d380 (rdi left undefined).
static bool sub_038d360(U32 buffId, Unk_ProcessHandle hPlayer, Unk_NetBuffSource* pSource);

// @func 0x0038d2f0
// Looks up script symbol 0x8a2f9764 into +0x00 and installs the has-buff callback.
void Unk_NetBuffManager::Init()
{
    Unk_ScriptPointer sp;
    sp.m_ptr = NULL;
    sp.m_loadCount = -1;
    sp.m_id = 0x8a2f9764;
    sp.m_pInfo = NULL;
    sub_002e8f0(&sp);
    *(Unk_ScriptPointer*)m_script = sp;
    g_159a128 = sub_038d360;
}

// @func 0x0038d360
static bool sub_038d360(U32 buffId, Unk_ProcessHandle hPlayer, Unk_NetBuffSource* pSource)
{
    return g_151dbf8.sub_038d380(buffId, hPlayer, pSource);
}

// @func 0x0038d380
// Has the player the buff?  Net games ask the tracker; otherwise slot 0x1d8 of the
// player's +0x11c0 object (signed byte result >= 0).
bool Unk_NetBuffManager::sub_038d380(U32 buffId, Unk_ProcessHandle hPlayer, Unk_NetBuffSource* pSource)
{
    if (Unk_NetIsNetGame()) {
        if (Unk_NetPlayerTracker* t = sub_03f4320(g_15d5d40, hPlayer.m_pRec, hPlayer.m_id))
            return sub_0381fb0(t, buffId, pSource);
        if (pSource)
            Unk_NetBuffSourceClear(pSource);
        return false;
    }
    if (pSource)
        Unk_NetBuffSourceClear(pSource);
    Process* pPlayer = sub_049c990(Unk_ProcessFromHandleNoMark(hPlayer.m_pRec, hPlayer.m_id));
    if (pPlayer == NULL)
        return false;
    void* pBuffs = Unk_PlayerBuffs(pPlayer);
    typedef int8_t (*Fn1d8)(void*, U32);
    return Unk_NetVSlot<Fn1d8>(pBuffs, 0x1d8)(pBuffs, buffId) >= 0;
}

// @func 0x0038d490
// Buff amount applied to base.  Net games ask the tracker.  Otherwise, for a live player
// with a valid player snapshot, snapshot slot 0x20; else (under the process write lock)
// slot 0x258 of the player's +0x11c0 object.
float Unk_NetBuffManager::sub_038d490(U32 buffId, Unk_ProcessHandle hPlayer, float base, Unk_NetBuffSource* pSource)
{
    if (Unk_NetIsNetGame()) {
        if (Unk_NetPlayerTracker* t = sub_03f4320(g_15d5d40, hPlayer.m_pRec, hPlayer.m_id))
            return sub_0389290(t, buffId, base, pSource);
        if (pSource)
            Unk_NetBuffSourceClear(pSource);
        return base;
    }
    if (pSource)
        Unk_NetBuffSourceClear(pSource);
    if (hPlayer.m_pRec == NULL || hPlayer.m_id == 0)
        return base;
    Process* p = hPlayer.m_pRec->m_pProcess;
    if (p == NULL || p->field_8c != hPlayer.m_id)
        return base;
    if (!Unk_TypeRecordIsA(p->field_38, g_15e19e0))
        return base;

    if (p->field_80 && sub_0a73a90((const ProcessSnapshot*)p->field_80)) {
        const U64 index = *(const U32*)((const U8*)sub_04d6c80() + 0x14);
        ProcessSnapshot* pSnap = (ProcessSnapshot*)p->field_80;
        if (pSnap && (((const U64*)((const U8*)pSnap->m_pTypeRecord + 0x20))[index >> 6] &
                      (1ull << (index & 63)))) {
            typedef float (*Fn20)(void*, U32, float);
            return Unk_NetVSlot<Fn20>(pSnap, 0x20)(pSnap, buffId, base);
        }
    }

    Unk_ScopedProcessWriteLock lock("", 0, "");
    Process* pPlayer = sub_049c990(Unk_ProcessFromHandleNoMark(hPlayer.m_pRec, hPlayer.m_id));
    if (pPlayer) {
        void* pBuffs = Unk_PlayerBuffs(pPlayer);
        typedef float (*Fn258)(void*, U32, float);
        base = Unk_NetVSlot<Fn258>(pBuffs, 0x258)(pBuffs, buffId, base);
    }
    return base;
}

// @func 0x0038d6a0
// Same as sub_038d490 for the local player 'index' (net games only; base otherwise).
float Unk_NetBuffManager::sub_038d6a0(U32 buffId, U32 index, float base, Unk_NetBuffSource* pSource)
{
    if (Unk_NetIsNetGame()) {
        if (Unk_NetPlayerTracker* t = GetMeNetPlayerTracker(g_15d5d40, index))
            return sub_0389290(t, buffId, base, pSource);
        if (pSource)
            Unk_NetBuffSourceClear(pSource);
    }
    return base;
}

// @func 0x0038d710
I32 Unk_NetBuffManager::sub_038d710(U32 buffId, Unk_ProcessHandle hPlayer, I32 base, Unk_NetBuffSource* pSource)
{
    return (I32)floorf(sub_038d490(buffId, hPlayer, (float)base, pSource));
}

// @func 0x0038d730
// Two-key variant of sub_038d490 (net games only; base otherwise).
float Unk_NetBuffManager::sub_038d730(U32 a, U32 b, Unk_ProcessHandle hPlayer, float base, Unk_NetBuffSource* pSource)
{
    if (Unk_NetIsNetGame()) {
        if (Unk_NetPlayerTracker* t = sub_03f4320(g_15d5d40, hPlayer.m_pRec, hPlayer.m_id))
            return sub_03893c0(t, a, b, base, pSource);
    }
    if (pSource)
        Unk_NetBuffSourceClear(pSource);
    return base;
}

// @func 0x0038d7c0
I32 Unk_NetBuffManager::sub_038d7c0(U32 a, U32 b, Unk_ProcessHandle hPlayer, I32 base, Unk_NetBuffSource* pSource)
{
    return (I32)floorf(sub_038d730(a, b, hPlayer, (float)base, pSource));
}

// @func 0x0038d870
// A buff was added (added = true) or removed from the player.  With a net player tracker:
// buffs 0x4c433cea / 0xf31d0f58 call player slot 0x9b8 (added) or 0x9c0 with 1 / 0;
// buff 0xf35ffc3e stores the amount at +0x9b0 of the weapon of item m_itemId; buffs
// 0x3caef42 / 0x47a25f2c give the weapon m_itemId (into a free slot of its slot range,
// else in place of the first weapon that is not one of the two loadout selections);
// both only when added and the player's +0x30 is 0xa5a63e9b.  Then UpdateAppliedBuffs.
// Buff 0x98b1c268 then pushes the amount into the character's +0x3e8 object and sets
// the HUD flag.
void Unk_NetBuffManager::OnBuffAltered(const Unk_NetBuff* pBuff, Process* pPlayer, bool added)
{
    if (Unk_NetPlayerTracker* pTracker = sub_03f4800(g_15d5d40, pPlayer)) {
        switch ((I32)pBuff->m_id) {
        case (I32)0x4c433cea: {
            typedef void (*FnFlag)(Process*, bool);
            if (added)
                Unk_NetVSlot<FnFlag>(pPlayer, 0x9b8)(pPlayer, true);
            else
                Unk_NetVSlot<FnFlag>(pPlayer, 0x9c0)(pPlayer, true);
            break;
        }
        case (I32)0xf31d0f58: {
            typedef void (*FnFlag)(Process*, bool);
            if (added)
                Unk_NetVSlot<FnFlag>(pPlayer, 0x9b8)(pPlayer, false);
            else
                Unk_NetVSlot<FnFlag>(pPlayer, 0x9c0)(pPlayer, false);
            break;
        }
        case (I32)0xf35ffc3e:
            if (added && pPlayer->field_30 == 0xa5a63e9b) {
                void* pWeapons = Unk_PlayerWeapons(pPlayer);
                typedef Process* (*Fn118)(void*, U32);
                Process* pWeapon = sub_067b840(Unk_NetVSlot<Fn118>(pWeapons, 0x118)(pWeapons, pBuff->m_itemId));
                if (pWeapon)
                    *(I32*)((U8*)pWeapon + 0x9b0) = (I32)pBuff->m_amount;   // [V 0x38d933]
            }
            break;
        case (I32)0x3caef42:
        case (I32)0x47a25f2c:
            if (added && pPlayer->field_30 == 0xa5a63e9b) {
                // Item record passed to weapon slot 0x210 (0x28 bytes; +0x20 is not written). [V]
                struct
                {
                    U32 m_itemId;   // +0x00
                    I32 m_count;    // +0x04
                    U64 field_08;
                    U64 field_10;
                    I64 field_18;   // -1
                    U32 field_20;   // not written
                    U32 field_24;
                } item;
                item.field_08 = 0;
                item.field_10 = 0;
                item.field_18 = -1;
                item.field_24 = 0;
                item.m_count = (I32)pBuff->m_amount;
                item.m_itemId = pBuff->m_itemId;
                const Unk_NetWeaponDef* pDef = sub_06be9d0(item.m_itemId);
                if (pDef == NULL || Unk_PlayerWeapons(pPlayer) == NULL)
                    break;
                I32 first;
                I32 last;
                switch (pDef->m_slotKind) {
                case 0:  first = 0; last = 1;  break;
                case 1:  first = 2; last = 3;  break;
                case 2:  first = 4; last = 4;  break;
                default: first = 0; last = -1; break;
                }
                typedef Process* (*Fn108)(void*, I32);
                typedef void (*Fn238)(void*, Process*);
                bool give = false;
                for (I32 i = first; i <= last; i++) {
                    void* pWeapons = Unk_PlayerWeapons(pPlayer);
                    if (Unk_NetVSlot<Fn108>(pWeapons, 0x108)(pWeapons, i) == NULL) {
                        give = true;
                        break;
                    }
                }
                if (!give) {
                    for (I32 i = first; i <= last; i++) {
                        void* pWeapons = Unk_PlayerWeapons(pPlayer);
                        Process* pWeapon = Unk_NetVSlot<Fn108>(pWeapons, 0x108)(pWeapons, i);
                        RECON_ASSERT(pWeapon, "pWeapon", NET_BUFF_MANAGER_FILE, "OnBuffAltered", 0x101);
                        Unk_NetWeaponLoadoutSel sel = GetNetWeaponLoadoutSelection(Unk_PlayerScreenIndex(pPlayer), 0, -1);
                        if (sel.m_weaponId == sub_06c0f30(pWeapon))
                            continue;
                        sel = GetNetWeaponLoadoutSelection(Unk_PlayerScreenIndex(pPlayer), 1, -1);
                        if (sel.m_weaponId == sub_06c0f30(pWeapon))
                            continue;
                        pWeapons = Unk_PlayerWeapons(pPlayer);
                        Unk_NetVSlot<Fn238>(pWeapons, 0x238)(pWeapons, pWeapon);
                        give = true;
                        break;
                    }
                }
                if (give) {
                    void* pWeapons = Unk_PlayerWeapons(pPlayer);
                    Locator loc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));   // rodata 0x10cf410
                    // UNRESOLVED: argument roles; xmm0 is 0.0 at the call but may only be the
                    // zero register used for loc.
                    typedef void (*Fn210)(void*, const void*, I32, I32, I32, I32, I32, const Locator*);
                    Unk_NetVSlot<Fn210>(pWeapons, 0x210)(pWeapons, &item, 1, 0, 1, 0, 1, &loc);
                }
            }
            break;
        }
        UpdateAppliedBuffs(pTracker);
    }

    if (pBuff->m_id == 0x98b1c268) {
        if (U8* pChar = (U8*)sub_07be670(pPlayer)) {
            void* pObj = *(void**)(pChar + 0x3e8);   // [V 0x38d9f2]
            typedef void (*Fn60)(void*, I32);
            Fn60 fn = Unk_NetVSlot<Fn60>(pObj, 0x60);
            fn(pObj, (I32)floorf(sub_038d490(0x98b1c268, Unk_NetHandleOf(pPlayer), 0.0f, NULL)));
            pObj = *(void**)(pChar + 0x3e8);
            typedef I32 (*FnB8)(void*);
            typedef void (*Fn50)(void*, I32);
            Fn50 fn50 = Unk_NetVSlot<Fn50>(pObj, 0x50);
            fn50(pObj, Unk_NetVSlot<FnB8>(pObj, 0xb8)(pObj));
            sub_0610870(g_15ff120, true);
        }
    }
}

// @func 0x0038dc50
// Empty; called on g_151dbf8 by 0x3ee860.
void Unk_NetBuffManager::sub_038dc50()
{
}

// @func 0x0038dc60
// Icon record of a buff source: type 0x31 with the booster icon for a known booster
// (kind 1), else type 0 with {NULL, -1}.  No callers or references found.
Unk_NetBuffIconDesc Unk_NetBuffManager::sub_038dc60(const Unk_NetBuffSource& source)
{
    Unk_NetBuffIconDesc d;
    void* pBooster;
    if (source.m_kind == 1 && (pBooster = sub_04034a0(g_15dd368, source.m_id)) != NULL) {
        Unk_NetBoosterIcon icon = sub_0403820(g_15dd368, pBooster, source.m_level);
        d.m_type = 0x31;
        d.field_08 = 0;
        d.field_10 = 0;
        d.m_pIcon = icon.m_pIcon;
        d.m_iconIndex = icon.m_index;
    } else {
        d.m_type = 0;
        d.field_08 = 0;
        d.field_10 = 0;
        d.m_pIcon = NULL;
        d.m_iconIndex = -1;
    }
    d.field_20 = 0;
    // Q14: Write the icon tint and alpha as one pair after the extra field.
    struct IconStyle { int32_t tint; float alpha; };
    const IconStyle style{-1, 1.0f};
    __builtin_memcpy(reinterpret_cast<U8*>(&d) + __builtin_offsetof(Unk_NetBuffIconDesc, field_24),
                     &style, sizeof(style));
    return d;
}
