// t1ps4/src/game/player/player-event-handler.cpp (TU 560, 0x575250..0x57bda2, 12 functions;
// 9 reconstructed).  Reconstruction by o55-gply-4.  Path from the assert __FILE__ string.
//
// The player's event handling: the event handler itself (0x575250, vtable slot 0x14b9638 of the
// player), the alive-event handler (HandleAliveEvents) and the attack handling chain
// 0x578e50 -> ApplyAttackDamage / 0x57b290 (hit dialog) / PlayDeathReaction / 0x57b9d0.
// Functions are written as free functions taking the player (Character*) as the first argument:
// they are member functions of the (undeclared) player class.  Player members are reached by
// offset, as in bow-aim-control.cpp: +0x10e8, +0x1098, +0x1100, +0x1110 (SsAnimate), +0x1148,
// +0x1170, +0x11d8 objects called through their vtables, +0x1080 (object with a vtable at +0x128),
// +0x136c counter, +0x1850 byte, +0x1e30 collision object, +0x27d4 pad index, +0x3e8 health [I].
//
// Not reconstructed (left for a later batch: too large for this pass): 0x575250 (15345 bytes,
// the event handler), 0x578e50 (2875 bytes, attack handling) and 0x579990 HandleAliveEvents
// (4574 bytes).
//
// 0x57b210, 0x57b960 and 0x57bd40 have no caller and no table reference in the image
// (UNRESOLVED how they are reached).
//
// The attack record is unk/game-net.h's Unk_NetAttack (same offsets; +0x8f0 read by offset).  The
// TU 35 damage functions are declared on NetCharacter*: both NetCharacter and the player derive
// from PlayerBase (not declared), so the player is passed through a cast.
//
// Names with evidence (string-evidence, __FUNCTION__ of their asserts): ApplyAttackDamage,
// PlayDeathReaction.
#include <stddef.h>
#include <stdint.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/process.h"          // Process, Unk_ProcessFromHandle, sub_0a7f180, GetContextProcess
#include "unk/game-object.h"      // Character, g_1645f10
#include "unk/state-script.h"     // SsAnimate
#include "unk/startup.h"          // g_1524a70, g_156a480
#include "unk/facts.h"            // FactDictionary, FactEntry, sub_0007480
#include "unk/common-audio.h"     // NpcAndNearestAlly, g_1565d90, sub_00173a0, sub_00172b0
#include "unk/sfx-process.h"      // g_16207d0
#include "unk/game-ai.h"          // sub_0017270, sub_0095ba0, g_15761d0
#include "unk/game-net.h"         // Unk_NetAttack, Unk_ArmorDamageList, NetCharacter, trackers, g_15d5d40, g_151dbf8
#include "unk/game-interactable.h"   // g_15198f8
#include "unk/gamelib-player.h"   // sub_07f9950
#include "unk/game-player.h"      // g_15f5110, g_0015eed78, callees

#define PLAYER_EVENT_HANDLER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-event-handler.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// One fact of a dictionary set through map-array Set (same idiom as faction.cpp).
static inline void Unk_SetFactU32(FactDictionary* pDict, StringId32 key, U32 value)
{
    Unk_BoxedValue v;
    *(U32*)&v.m_value = value;
    v.m_type = 3;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}
static inline void Unk_SetFactBool(FactDictionary* pDict, StringId32 key, bool value)
{
    Unk_BoxedValue v;
    *(bool*)&v.m_value = value;
    v.m_type = 1;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}
static inline void Unk_SetFactFloat(FactDictionary* pDict, StringId32 key, float value)
{
    Unk_BoxedValue v;
    *(float*)&v.m_value = value;
    v.m_type = 6;
    FactEntry entry(key, v);
    sub_0007480(pDict, &entry);
}

bool sub_057ab70(Character* pPlayer);
bool sub_057ad60(Character* pPlayer, Unk_NetAttack* pInfo);

// @func 0x0057ab70
// Network games: true when no teammate is within 20 m (squared distance 400) and more than one
// player of the other team has a stamp for this player's index (+0x22c[pad index]) less than
// 3000 frames old.  False when the player has no tracker.
bool sub_057ab70(Character* pPlayer)
{
    U32 index = UNK_AT(U32, pPlayer, 0x27d4);
    Unk_NetPlayerTracker* pMe = GetMeNetPlayerTracker(g_15d5d40, index);
    if (pMe == NULL)
        return false;

    I32 now = g_156a480->field_250;
    Unk_Vec4 myPos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
    U32 count = 0;
    for (I32 i = 0; i < 8; i++) {
        Unk_NetPlayerTracker* t = sub_03ec900(g_15d5d40, i);
        if (t == NULL || t == pMe || sub_0384e30(t))
            continue;
        if (t->field_214 != pMe->field_214) {
            count += (now - UNK_AT(I32, t, 0x22c + index * 4)) < 3000;
            continue;
        }
        Process* p = Unk_ProcessFromHandle(t->field_08, t->field_10);
        if (p == NULL)
            continue;
        __m128 d = _mm_sub_ps(static_cast<NdLocatableObject*>(p)->m_boundFrame.GetLocatorWs().m_pos.m,
                              myPos.m);
        __m128 dist2 = UnkV_Dot3(d, d);
        if (_mm_movemask_ps(_mm_sub_ps(_mm_set1_ps(400.0f), dist2)) == 0)
            return false;
    }
    return count > 1;
}

// @func 0x0057ad60
// Called by ApplyAttackDamage.  False only when byte +0x1850 is set, the +0x1148 object has a
// current item (slot 0x50) with a definition (sub_04147f0), the player is in none of the
// states 0xb713a9fd / 0x50b12ba3 / 0xc388fdab, the weapon checks below do not apply, 0x5ed970
// is false and the net game manager query 0x3f0470 is non-zero.
bool sub_057ad60(Character* pPlayer, Unk_NetAttack* pInfo)
{
    if (!UNK_AT(U8, pPlayer, 0x1850))
        return true;
    void* pObj = UNK_AT(void*, pPlayer, 0x1148);
    void* pItem = UNK_VCALL(void*, pObj, 0x50)(pObj);
    if (pItem == NULL)
        return true;
    if (sub_04147f0(pItem) == NULL)
        return true;
    if (sub_0a7f180(pPlayer, 0xb713a9fd))
        return true;
    if (sub_0a7f180(pPlayer, 0x50b12ba3))
        return true;
    if (sub_0a7f180(pPlayer, 0xc388fdab))
        return true;

    const Unk_NetWeaponInfo* pWeapon = sub_06bf230(pInfo->m_sourceWeaponId);
    if (pWeapon != NULL) {
        if (pWeapon->field_39 && pInfo->m_kind != 5)
            return true;
        if (pInfo->m_kind == 0 && pWeapon != NULL && pWeapon->field_3a && (pInfo->field_9b4 & 1))
            return true;
    }
    if (sub_05ed970(pPlayer))
        return true;
    return sub_03f0470(g_15d5d40) == 0;
}

// @func 0x0057ae60
// Applies the incoming damage of an attack to the player and returns the damage applied;
// *pOutRemainder receives the part of the positive incoming damage that was not applied.
I32 ApplyAttackDamage(Character* pPlayer, Process* pAttacker, Unk_NetAttack* pAttackInfo,
                      I32* pOutRemainder)
{
    *pOutRemainder = 0;
    if (UNK_AT(U32, pPlayer, 0x136c) >= 8)
        UNK_AT(U32, pPlayer, 0x136c) = 0;

    void* pObj = UNK_AT(void*, pPlayer, 0x1170);
    bool blocked = UNK_VCALL(bool, pObj, 0x118)(pObj);
    bool notNet = g_15f5110[0x71] ? !sub_037cd90() : false;
    if ((blocked | notNet | g_15f5110[0xb6] | (UNK_AT(I32, pPlayer, 0x136c) != 0)) &&
        !(pAttackInfo->field_878 & 0x18))
        return 0;

    if (sub_0095ba0(pAttacker)) {
        I32 frame = GetContextProcess()->field_b0->m_frame;
        UNK_VCALL(void, pPlayer, 0x6f0, I32*)(pPlayer, &frame);
    }
    if (pPlayer == pAttacker && pAttackInfo->m_sourceWeaponId == 0x11a8d025) {
        Unk_ProcessHandle h;
        h.m_pRec = pPlayer->m_pHandle;
        h.m_id = pPlayer->field_8c;
        if (g_151dbf8.sub_038d380(0xb8a0c297, h, NULL))
            return 0;
    }

    I32 damage = 0;
    I32 damageIncoming = (I32)pAttackInfo->m_damage;   // signed here (jle 0x57afc3)
    if (damageIncoming != 0) {
        RECON_ASSERT(damageIncoming == 0 || pAttackInfo->m_sourceWeaponId != 0x11a8d025,
                     "damageIncoming == 0 || pAttackInfo->m_sourceWeaponId != StringId(0x11a8d025U)",
                     PLAYER_EVENT_HANDLER_FILE, "ApplyAttackDamage", 0x672);
        if (damageIncoming > 0) {
            Unk_ArmorDamageList calc;
            if (pAttackInfo->m_kind == 2)
                damage = sub_003b280((NetCharacter*)pPlayer, pAttackInfo, &calc);
            else
                damage = sub_003ab00((NetCharacter*)pPlayer, pAttackInfo, &calc, 0);
            sub_003b7d0((NetCharacter*)pPlayer, pAttackInfo, &calc);
            *pOutRemainder = damageIncoming - damage;
        } else {
            damage = damageIncoming;
        }
    }

    void* pHealth = UNK_AT(void*, pPlayer, 0x3e8);
    void* pOther = UNK_VCALL(void*, pPlayer, 0x9d8)(pPlayer);
    I32 health = UNK_VCALL(I32, pHealth, 0xb0)(pHealth);
    if (pOther != NULL && health == 0) {
        UNK_VCALL(void, pOther, 0x18, I32, bool, bool)(pOther, damage, false, pAttackInfo->m_kind == 2);
    } else {
        if (!UNK_AT(U8, pPlayer, 0x1850) && sub_05edc10(pPlayer)) {
            I32 maxDamage = UNK_VCALL(I32, pHealth, 0xb0)(pHealth) - 1;
            damage = damage <= maxDamage ? damage : maxDamage;
        }
        bool b = (pAttackInfo->field_878 & 2) ? g_15198f8.sub_00727f0() < 4 : false;
        UNK_VCALL(void, pHealth, 0x18, I32, bool, bool)(pHealth, damage, b, pAttackInfo->m_kind == 2);
        if (pOther != NULL && UNK_VCALL(bool, pHealth, 0x28)(pHealth) && sub_057ad60(pPlayer, pAttackInfo))
            UNK_VCALL(void, pOther, 0x50, bool)(pOther, false);
    }

    if (g_15f7720[0] && UNK_VCALL(I32, pHealth, 0xb0)(pHealth) == 0)
        UNK_VCALL(void, pHealth, 0x50, bool)(pHealth, true);
    if (pAttackInfo->field_878 & 8)
        UNK_VCALL(void, pHealth, 0x30)(pHealth);
    if (pAttackInfo->field_878 & 0x10) {
        UNK_VCALL(void, pHealth, 0x30)(pHealth);
        if (pOther != NULL)
            UNK_VCALL(void, pOther, 0x30)(pOther);
    }
    if (UNK_AT(U8, pPlayer, 0x1850)) {
        UNK_VCALL(void, pHealth, 0x140, float)(pHealth, pAttackInfo->field_840);
        sub_0436630(pPlayer, pAttackInfo);
    }
    sub_04f4bd0(g_0015eed78, damage, 0x13663906, 0);
    UNK_AT(float, g_15761d0, 0x130) += (float)damage;
    return damage;
}

// @func 0x0057b210
// Calls slot 0xb0 of the object at (+0x1080)->+0x128 with an id chosen by the attack kind:
// kind 2 -> 0x5753b7ef; kind 0 -> 0x4c2740c1 (flag bit 0 of +0x9b4) or 0xfdfc7846.  The same
// call is inlined in 0x578e50 (0x579856).  Argument types after the id UNRESOLVED.
void sub_057b210(Character* pPlayer, Unk_NetAttack* pInfo)
{
    switch (pInfo->m_kind) {
    case 0: {
        void* pObj = UNK_AT(U8*, pPlayer, 0x1080) + 0x128;
        U32 id = (pInfo->field_9b4 & 1) ? 0x4c2740c1 : 0xfdfc7846;
        UNK_VCALL(void, pObj, 0xb0, U32, I32, I32, void*)(pObj, id, 1, 0, NULL);
        break;
    }
    case 2: {
        void* pObj = UNK_AT(U8*, pPlayer, 0x1080) + 0x128;
        UNK_VCALL(void, pObj, 0xb0, U32, I32, I32, void*)(pObj, 0x5753b7ef, 1, 0, NULL);
        break;
    }
    }
}

// @func 0x0057b290
// Hit dialog: notifies the +0x90 object of g_1524a70 (slot 0x10, id 0xa5c8d0c), then requests a
// dialog with the facts of the hit (kind, two flags, attacker friendly, distance).
void sub_057b290(Character* pPlayer, Character* pAttacker, Unk_NetAttack* pInfo)
{
    void* pObj = UNK_AT(void*, &g_1524a70, 0x90);
    UNK_VCALL(void, pObj, 0x10, U32)(pObj, 0xa5c8d0c);

    if (Unk_NetIsNetGame() && sub_057ab70(pPlayer)) {
        sub_0017270(g_1565d90, 0x5ecd2214, pPlayer, NULL, &g_16207d0, NULL);
        return;
    }

    I32 kind = pInfo->m_kind;
    FactEntry entries[16];
    FactDictionary facts;
    facts.m_entries = entries;
    facts.m_capacity = 16;
    facts.m_count = 0;
    Unk_SetFactU32(&facts, 0x4213891, pInfo->m_kind);

    bool flag7;
    if (pInfo != NULL && kind == 0) {
        Unk_SetFactBool(&facts, 0x23f2a13e, pInfo->field_9b4 & 1);
        flag7 = (U8)pInfo->field_9b4 >> 7;
    } else {
        Unk_SetFactBool(&facts, 0x23f2a13e, false);
        flag7 = false;
    }
    Unk_SetFactBool(&facts, 0x362e9884, flag7);

    if (pAttacker != NULL) {
        Unk_SetFactBool(&facts, 0x640d2087, g_1645f10.sub_07ce520(pAttacker->field_178, pPlayer->field_178));
        Unk_Vec4 myPos = pPlayer->m_boundFrame.GetLocatorWs().m_pos;
        __m128 d = _mm_sub_ps(pAttacker->m_boundFrame.GetLocatorWs().m_pos.m, myPos.m);
        Unk_SetFactFloat(&facts, 0x50135cda, _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d))));
        if (Unk_NetIsNetGame()) {
            NpcAndNearestAlly sel(pPlayer, 0, 0.0f, 0.0f);
            sub_00173a0(g_1565d90, 0x9fa18102, &sel, &facts, NULL);
        } else {
            sub_00172b0(g_1565d90, 0x28c78972, pPlayer, pAttacker, &facts, &g_16207d0, NULL);
        }
    } else {
        Unk_SetFactBool(&facts, 0x640d2087, false);
        Unk_SetFactFloat(&facts, 0x50135cda, 0.0f);
        if (Unk_NetIsNetGame()) {
            NpcAndNearestAlly sel(pPlayer, 0, 0.0f, 0.0f);
            sub_00173a0(g_1565d90, 0x9fa18102, &sel, &facts, NULL);
        } else {
            sub_0017270(g_1565d90, 0x28c78972, pPlayer, &facts, &g_16207d0, NULL);
        }
    }
}

// @func 0x0057b7e0
// Death reaction by attack kind through the +0x10e8 object, then player slot 0x9f0 (0x9f8 for
// kind 6).  Kind 3 and kinds above 7 assert.
void PlayDeathReaction(Character* pPlayer, Unk_NetAttack* pInfo)
{
    SsAnimate* pAnim = UNK_AT(SsAnimate*, pPlayer, 0x1110);
    if (pAnim->vf_10() && !UNK_AT(SsAnimate*, pPlayer, 0x1110)->sub_075da90())
        return;

    void* pCtrl;
    switch (pInfo->m_kind) {
    case 0:
        if (sub_0a7f180(pPlayer, 0x4f875693))
            return;
        if (!sub_07f9950((const Unk_NdPlayerCollision*)((U8*)pPlayer + 0x1e30)) &&
            !sub_0a7f180(pPlayer, 0xd69dcc37) && !UNK_VCALL(bool, pPlayer, 0x3d8)(pPlayer)) {
            pCtrl = UNK_AT(void*, pPlayer, 0x10e8);
            UNK_VCALL(void, pCtrl, 0x78)(pCtrl);
            break;
        }
        pCtrl = UNK_AT(void*, pPlayer, 0x10e8);
        UNK_VCALL(void, pCtrl, 0x60, Unk_NetAttack*)(pCtrl, pInfo);
        break;
    case 1:
    case 2:
    case 4:
    case 5:
        if (sub_0a7f180(pPlayer, 0x4f875693))
            return;
        pCtrl = UNK_AT(void*, pPlayer, 0x10e8);
        UNK_VCALL(void, pCtrl, 0x60, Unk_NetAttack*)(pCtrl, pInfo);
        break;
    case 6:
        pCtrl = UNK_AT(void*, pPlayer, 0x10e8);
        UNK_VCALL(void, pCtrl, 0x68)(pCtrl);
        UNK_VCALL(void, pPlayer, 0x9f8)(pPlayer);
        return;
    case 7:
        pCtrl = UNK_AT(void*, pPlayer, 0x10e8);
        UNK_VCALL(void, pCtrl, 0x30, bool)(pCtrl, true);
        break;
    default:
        RECON_ASSERTF(false, "false", PLAYER_EVENT_HANDLER_FILE, "PlayDeathReaction", 0x736,
                      "Player died but didn't go to the death state!");
        return;
    }
    UNK_VCALL(void, pPlayer, 0x9f0)(pPlayer);
}

// @func 0x0057b960
// When 0x5eda70 does not handle the attack: kind 7 calls slot 0x88 of the +0x1148 object and
// player slot 0xa00; otherwise player slot 0xa00 or 0xa08 by the result of that object's slot
// 0x80 for the attack.
void sub_057b960(Character* pPlayer, Unk_NetAttack* pInfo)
{
    if (sub_05eda70(pPlayer, pInfo))
        return;
    void* pObj = UNK_AT(void*, pPlayer, 0x1148);
    if (pInfo->m_kind == 7) {
        UNK_VCALL(void, pObj, 0x88)(pObj);
        UNK_VCALL(void, pPlayer, 0xa00)(pPlayer);
        return;
    }
    if (UNK_VCALL(bool, pObj, 0x80, Unk_NetAttack*)(pObj, pInfo))
        UNK_VCALL(void, pPlayer, 0xa00)(pPlayer);
    else
        UNK_VCALL(void, pPlayer, 0xa08)(pPlayer);
}

// @func 0x0057b9d0
// Hit reaction by attack kind through the +0x1100 object (slot 0x60), with melee follow-up in
// network games (player slot 0x7f8 melee process, its handle +0x248/+0x250 compared with the
// attack's handle).
void sub_057b9d0(Character* pPlayer, Unk_NetAttack* pInfo)
{
    void* pHit;
    switch (pInfo->m_kind) {
    case 0:
        pHit = UNK_AT(void*, pPlayer, 0x1100);
        UNK_VCALL(void, pHit, 0x60, Unk_NetAttack*)(pHit, pInfo);
        {
            void* pObj = UNK_AT(void*, pPlayer, 0x1098);
            UNK_VCALL(void, pObj, 0xa8)(pObj);
        }
        if (!Unk_NetIsNetGame())
            return;
        goto checkHit;
    case 1:
        {
            void* pObj = UNK_AT(void*, pPlayer, 0x11d8);
            if (UNK_VCALL(bool, pObj, 0x48, Unk_NetAttack*)(pObj, pInfo)) {
                UNK_VCALL(void, pPlayer, 0xb28)(pPlayer);
                return;
            }
        }
        if (!((pInfo->field_889 & 2) | g_15dee08[0x32]))
            return;
        pHit = UNK_AT(void*, pPlayer, 0x1100);
        UNK_VCALL(void, pHit, 0x60, Unk_NetAttack*)(pHit, pInfo);
        if (!Unk_NetIsNetGame())
            return;
        pHit = UNK_AT(void*, pPlayer, 0x1100);
        if (UNK_VCALL(bool, pHit, 0x70)(pHit))
            return;
        if (pInfo->m_sourceWeaponId != 0x226d348e)
            return;
        goto melee;
    case 2:
        {
            bool b = sub_04ad670(pPlayer);
            if (!Unk_NetIsNetGame() && b)
                return;
        }
        pHit = UNK_AT(void*, pPlayer, 0x1100);
        UNK_VCALL(void, pHit, 0x60, Unk_NetAttack*)(pHit, pInfo);
        if (UNK_AT(I32, pInfo, 0x8f0) != 4 || !Unk_NetIsNetGame())
            return;
        goto checkHit;
    case 4:
        {
            pHit = UNK_AT(void*, pPlayer, 0x1100);
            UNK_VCALL(void, pHit, 0x60, Unk_NetAttack*)(pHit, pInfo);
            I32 v = 0x96;
            sub_04b2ac0(pPlayer, &v);
        }
        return;
    case 5:
        pHit = UNK_AT(void*, pPlayer, 0x1100);
        UNK_VCALL(void, pHit, 0x60, Unk_NetAttack*)(pHit, pInfo);
        return;
    default:
        return;
    }

checkHit:
    pHit = UNK_AT(void*, pPlayer, 0x1100);
    if (UNK_VCALL(bool, pHit, 0x70)(pHit))
        return;
melee:
    {
        Process* pMelee = UNK_VCALL(Process*, pPlayer, 0x7f8)(pPlayer);
        if (pMelee == NULL)
            return;
        if (!(sub_05d4110(pMelee)[0x18] & 0x20))
            return;
        Unk_ProcessHandleRec* pRec = UNK_AT(Unk_ProcessHandleRec*, pMelee, 0x248);
        if (Unk_ProcessFromHandle(pRec, UNK_AT(U32, pMelee, 0x250)) == NULL)
            return;
        Process* pTarget = Unk_ProcessFromHandle(UNK_AT(Unk_ProcessHandleRec*, pMelee, 0x248),
                                                 UNK_AT(U32, pMelee, 0x250));
        if (pTarget != Unk_ProcessFromHandle(pInfo->m_attackerRec, pInfo->m_attackerId))
            return;
        void* pObj = sub_05d5290(pMelee, pPlayer);
        if (pObj == NULL)
            return;
        UNK_VCALL(void, pObj, 0x38)(pObj);
        void* pCtrl = UNK_AT(void*, pPlayer, 0x1170);
        UNK_VCALL(void, pCtrl, 0xb0)(pCtrl);
    }
}

// @func 0x0057bd40
// With g_15761d0 byte +0xf1 set and attack kind 2, calls slot 0x40 of the +0x2d8 object (when
// present) with the player and the attack; for kind 7, slot 0x118 of the +0x10e8 object.
void sub_057bd40(Character* pPlayer, Unk_NetAttack* pInfo)
{
    if (g_15761d0[0xf1] && pInfo->m_kind == 2) {
        void* pObj = UNK_AT(void*, pPlayer, 0x2d8);
        if (pObj != NULL)
            UNK_VCALL(void, pObj, 0x40, Character*, Unk_NetAttack*, I32)(pObj, pPlayer, pInfo, 0);
    }
    if (pInfo->m_kind == 7) {
        void* pObj = UNK_AT(void*, pPlayer, 0x10e8);
        UNK_VCALL(void, pObj, 0x118)(pObj);
    }
}

// TU 560 continuation. [V] Event entry at 0x575250 and the two handlers
// at 0x578e50, 0x579990. [I] Health transitions and subobject roles.
#include "unk/camera.h"
#include "unk/msg.h"
#include "unk/game-weapon.h"

struct Unk_PlayerMoveMode;
void sub_0474160(Unk_PlayerMoveMode*);
void sub_0571460(Character*,void*);
void sub_00d3120(Unk_NpcManager*,U32);
extern Unk_ProcessHandle g_164a9c8;
extern void* g_1520380[];

namespace {
template<class R,class... T> R eventCall(void* obj,int off,T... args)
{
    return ((R(*)(void*,T...))(*(void***)obj)[off/8])(obj,args...);
}
template<class T> T& evAt(void* p,int offset) { return UNK_AT(T,p,offset); }
void* component(Character* p,int offset) { return evAt<void*>(p,offset); }
U32 pad(Character* p) { return evAt<U32>(p,0x27d4); }
I32 ticks(Character* p) { return evAt<I32>(component(p,0xb0),0x10); }
Unk_ProcessHandle eventHandle(Process* p)
{
    return {p ? p->m_pHandle : nullptr,p ? p->field_8c : 0,0};
}
Unk_BoxedValue boxId(U32 id) { return {id,0,3}; }
void postEvent(Unk_ProcessHandle target, U32 msg,Unk_BoxedValue a={},Unk_BoxedValue b={},
               Unk_BoxedValue c={},Unk_BoxedValue d={})
{
    Unk_BoxedValue out;
    sub_0a71ca0(&out,nullptr,0,msg,target.m_pRec,target.m_id,&a,&b,&c,&d);
}
void eventChannel()
{
    sub_0c84ff0(22,1);
    sub_0c84ff0(22,0);
}
bool inFront(Character* p,Process* obj)
{
    auto& frame = evAt<BoundFrame>(p,0xd0);
    auto delta = evAt<BoundFrame>(obj,0xd0).GetLocatorWs().m_pos.m-frame.GetLocatorWs().m_pos.m;
    auto q = frame.GetLocatorWs().m_rot.m;
    __m128 axis = {2*(q[0]*q[2]+q[3]*q[1]),2*(q[1]*q[2]-q[3]*q[0]),1-2*(q[0]*q[0]+q[1]*q[1]),0};
    return UnkV_Dot3(delta,axis)[0]>0;
}
void secondaryTransition(Character* p,Unk_NetAttack* info)
{
    U32 id = evAt<U32>(info,0x850);
    U32 source = info->m_sourceWeaponId;
    bool replaced = false;
    auto action = sub_05ed970((Process*)p) ? eventCall<void*>(p,0x7f8) : nullptr;
    if (action) {
        auto actor = sub_05d51c0(action);
        auto tracker = sub_03f4800(g_15d5d40,(Process*)actor);
        if (tracker) {
            replaced = true;
            id = eventCall<U32>(tracker,0);
            auto item = eventCall<ProcessWeaponBase*>(actor,0x720);
            auto me = sub_03f42e0(g_15d5d40,(Process*)p);
            bool below = false;
            if (me) {
                int team = evAt<I32>(me,0x214);
                I32 maximum = evAt<I32>(g_15ff120,0x5e4+team*4);
                below = maximum>0 && evAt<I32>(g_15ff120,0x5d4+team*4)<maximum;
            }
            source = 0x49d93e76;
            if (item && (item->sub_06c1390() || (!below && sub_06c13d0(item) && !item->sub_06c14d0())))
                source = sub_06c0f30(item);
        }
    }
    eventCall<void>(component(p,0x10e8),0x138,id,source,replaced);
}
}

// @func 0x00578e50
void sub_0578e50(Character* p,const Unk_Event* event)
{
    auto info = sub_003dd90(event);
    sub_0474160((Unk_PlayerMoveMode*)((U8*)p+0x2528));
    auto attacker = Unk_ProcessFromHandle(info->m_attackerRec,info->m_attackerId);
    if (!info->m_kind) {
        auto other = eventCall<Process*>(component(p,0x1178),0x78);
        if (attacker && other && inFront(p,attacker)) {
            ScopedTempAllocator temp("",0,"");
            auto copy = eventCall<Unk_NetAttack*>(info,0x10);
            copy->m_damage = 60;
            auto h = eventHandle(eventCall<Process*>(component(p,0x1178),0x78));
            sub_003c800(copy,h.m_pRec,h.m_id);
            return eventChannel();
        }
    }
    if (evAt<bool>(p,0x1850)) {
        if (!g_15d5d40[0x59ec] && (!g_151f734[0xd4] || !sub_037cd90())) {
            auto me = sub_03f42e0(g_15d5d40,(Process*)p);
            auto other = sub_03f1850(g_15d5d40,evAt<U32>(info,0x850));
            if (me!=other && me && other && evAt<I32>(me,0x214)==evAt<I32>(other,0x214)) return;
        }
        if (evAt<bool>(p,0x1850) && attacker && !info->m_kind &&
            Unk_TypeRecordIsA(evAt<void*>(attacker,0x38),g_156feb0)) {
            auto npc = sub_0095ba0(attacker);
            if (!(evAt<U64>(npc,0xcd0)&(pad(p) ? 0x4000000000ull : 0x2000000000ull)))
                return eventChannel();
        }
    }
    U32 source = attacker ? evAt<U32>(attacker,0xa8) : 0;
    if (!eventCall<bool>(g_156a488,0x50) || info->m_kind!=7) {
        auto a = boxId(evAt<U32>(p,0xa8)), b = boxId(source), c = boxId(info->m_sourceWeaponId);
        Unk_BoxedValue d = {};
        sub_0777390(&g_1642b90,0x28c78972,&a,&b,&c,&d);
    }
    postEvent(g_164a9c8,0x1d6b5be4,{1,0,1});
    if (g_15dee08[0x32] && sub_0095ba0(attacker) && (info->field_878&4) &&
        !info->m_kind && sub_03f3780(g_15d5d40))
        sub_042f700(info,(NetCharacter*)p);

    auto health = component(p,0x3e8);
    auto secondary = eventCall<void*>(p,0x9d8);
    bool oldPrimary = eventCall<bool>(health,0x28);
    bool before = secondary ? eventCall<bool>(secondary,0x28) : oldPrimary;
    I32 remainder = 0;
    I32 damage = ApplyAttackDamage(p,attacker,info,&remainder);
    bool primary = eventCall<bool>(health,0x28);
    bool after = secondary ? eventCall<bool>(secondary,0x28) : primary;
    if (!oldPrimary && primary) eventCall<void>(component(p,0x10e8),0x128,info);
    else if (secondary && !before && after) secondaryTransition(p,info);
    if (damage>0 || remainder>0) {
        auto net = sub_03aded0(attacker);
        if (net) evAt<I32>(net,0xc2d4) = ticks(p);
        auto view = g_1520380[pad(p)];
        eventCall<void>(view,0x30,eventCall<float>(health,0x108));
        eventCall<void>(g_1520380[pad(p)],0x18,info,(U8*)p+0xd0);
        auto now = ticks(p);
        auto& last = evAt<I32>(p,0x1838);
        if (info->m_sourceWeaponId!=0xd5078efe || I32(U32(now)-U32(last))>=151) {
            auto config = (const Unk_CameraConfig*)g_158a9b0;
            auto camera = sub_028c7d0(pad(p),&config);
            if (camera) eventCall<void>(camera,0x310,info);
            else sub_0571460(p,info);
            last = now;
        }
    }
    if (g_15f5110[0x1aa] && damage>0) sub_00367a0((NetCharacter*)p,info);
    if (!before && after) {
        evAt<bool>(p,0x13a4) = true;
        if (info->m_kind==2 || !info->m_kind) {
            U32 msg = info->m_kind==2 ? 0x5753b7ef : (info->field_9b4&1) ? 0x4c2740c1 : 0xfdfc7846;
            eventCall<void>((U8*)component(p,0x1080)+0x128,0xb0,msg,1,0,0);
        }
        PlayDeathReaction(p,info);
    } else if (secondary && !oldPrimary && primary && !after) {
        if (!sub_05eda70(p,info)) {
            auto obj = component(p,0x1148);
            if (info->m_kind==7) {
                eventCall<void>(obj,0x88);
                eventCall<void>(p,0xa00);
            } else {
                eventCall<void>(p,eventCall<bool>(obj,0x80,info) ? 0xa00 : 0xa08);
            }
        }
    } else if (after) {
        if (g_15761d0[0xf1] && info->m_kind==2 && component(p,0x2d8))
            eventCall<void>(component(p,0x2d8),0x40,p,info,0);
        if (info->m_kind==7) eventCall<void>(component(p,0x10e8),0x118);
    } else if ((Process*)p!=attacker || info->m_sourceWeaponId!=0x11a8d025 ||
               !g_151dbf8.sub_038d380(0xb8a0c297,eventHandle((Process*)p),nullptr)) {
        sub_057b290(p,(Character*)attacker,info);
        sub_057b9d0(p,info);
    }
    if (!after && U32(info->m_kind)<3) {
        static const U32 codes[] = {1,3,2};
        Unk_NpcManagerAccessB access;
        sub_00d3120(access.m_pMgr,codes[info->m_kind]);
    }
}

struct Unk_LevelMgr;
struct Clock;
Clock* sub_0a74fc0();
const void* LookupPointer(U32);
void sub_04b0b80(Character*);
bool sub_04b0b90(Character*,bool);
void sub_04a1490(Character*,I32);
void sub_0667950(void*,U32);
EntitySpawner* sub_07a0730(const Unk_LevelMgr*,U32);
Locator sub_0795d20(const EntitySpawner*);
const void* sub_07a9a80_prop(const void*,I32) __asm__("_ZNK15Unk_PropControl11sub_07a9a80Ei");
Process* sub_07a9990_prop(const void*,I32) __asm__("_ZNK15Unk_PropControl11sub_07a9990Ei");
void* eventPointer(const Unk_BoxedValue*) __asm__("_ZNK10BoxedValue10GetPointerEv");

namespace {
Unk_BoxedValue& param(Unk_Event* ev,int i=0)
{
    return ev->m_numParams>i ? ev->m_params[i] : g_17697c0;
}
template<class T> T arg(Unk_Event* ev,int i=0)
{
    return evAt<T>(&param(ev,i),0);
}
Process* eventObject(void* p,int offset)
{
    auto& h = evAt<Unk_ProcessHandle>(p,offset);
    return Unk_ProcessFromHandle(h.m_pRec,h.m_id);
}
Process* sender(Unk_Event* ev) { return Unk_ProcessFromHandle(ev->m_senderRec,ev->m_senderPid); }
void answer(Unk_Event* ev,bool value) { ev->m_response = {U64(value),0,1}; }
I32 eventTime() { return evAt<I32>(sub_0a74fc0(),0x10); }
void* vox(Character* p) { return (U8*)component(p,0x1080)+0x128; }
void* checkedVox(Character* p,I32 line)
{
    RECON_ASSERT(component(p,0x1080),"m_pVoxController",PLAYER_EVENT_HANDLER_FILE,"HandleAliveEvents",line);
    return component(p,0x1080) ? vox(p) : nullptr;
}
ProcessWeaponBase* selectedItem(Character* p)
{
    auto inventory = component(p,0x1088);
    return eventCall<ProcessWeaponBase*>(inventory,0x108,eventCall<U32>(inventory,0x90));
}
void startOnEdge(Character* p,Unk_Event* ev)
{
    auto spawn = sub_07a0730(evAt<Unk_LevelMgr*>(&g_1524a70,0x48),arg<U32>(ev));
    if (!spawn) {
        sub_0776d40(&g_1642b90,"Start-on-edge - Failed to find player edge spawner location %s\n","");
        return;
    }
    auto loc = sub_0795d20(spawn);
    Unk_Vec4 up = _mm_setr_ps(0,1,0,0);
    if (!sub_0496650(component(p,0x1e08),&loc.m_pos,&evAt<BoundFrame>(p,0x2490),
                     &evAt<Unk_FeatureEdgeHit>(p,0x24f0),nullptr,&up,.5f)) {
        sub_0776d40(&g_1642b90,"Start-on-edge - Failed to an edge close to %s\n","");
        return;
    }
    sub_07be5c0((Unk_PlayerJoypad*)((U8*)p+0x1cb0),0xb420e516);
    eventCall<void>(component(p,0x10a0),0x30);
    eventCall<void>(p,0xa40);
}
}

// @func 0x00579990
void HandleAliveEvents(Character* p,Unk_Event* ev)
{
    if (sub_07ecf10(ev) && component(p,0xfe0)) {
        U32 count = evAt<U32>(component(p,0xfe0),0x38);
        for (U32 i=0;i<count;++i) {
            auto def = sub_07a9a80_prop(component(p,0xfe0),i);
            auto obj = sub_07a9990_prop(component(p,0xfe0),i);
            if (def && obj && UNK_AT(U32,def,0x28)==1) eventCall<void>(obj,0xc0,ev,0);
        }
    }
    auto blocked = [p]() { return sub_0a7f180((Process*)p,0x4f875693); };
    auto health = [p]() { return component(p,0x3e8); };
    auto status = [p]() { return component(p,0x10e8); };
    switch (ev->m_message) {
    case 0xf018cf8c: {
        auto other = sub_07dbfd0(sender(ev));
        if (g_1645f10.sub_07ce520(evAt<U8>(other,0x178),evAt<U8>(p,0x178))) break;
        postEvent(g_164a9c8,0x1d6b5be4);
        evAt<bool>(p,0x1e1c) = true;
        struct { Unk_ProcessHandle h,reserved; Unk_Vec4 a,b; } data = {};
        data.h = eventHandle((Process*)other);
        data.b = ((BoundFrame*)eventPointer(&param(ev)))->GetLocatorWs().m_pos;
        data.a = ((BoundFrame*)eventPointer(&param(ev,1)))->GetLocatorWs().m_pos;
        eventCall<void>(component(p,0x1100),0x40,&data);
        sub_0474160((Unk_PlayerMoveMode*)((U8*)p+0x2528));
        Unk_NpcManagerAccessB access;
        sub_00d3120(access.m_pMgr,0);
        break;
    }
    case 0xe57959af: evAt<bool>(p,0x1e1c) = false; break;
    case 0xeab9d7d9: {
        auto info = sub_003dd90(ev);
        auto delay = (const float*)LookupPointer(0x880397e9);
        auto pos = evAt<BoundFrame>(info,0x890).GetLocatorWs().m_pos;
        if (sub_0748160(pad(p),&pos,0)) {
            evAt<float>(p,0x1364) = 1;
            evAt<I32>(p,0x1368) = evAt<I32>(g_156a480,0x58)+I32(*delay*300);
        }
        break;
    }
    case 0x791956b2: startOnEdge(p,ev); break;
    case 0x8f34fe90: evAt<I32>(p,0x2520) = ticks(p); break;
    case 0x83d18bf4: evAt<I32>(p,0x146c) = eventTime()+I32(arg<float>(ev)*300); break;
    case 0x0a00208d: evAt<I32>(p,0x1060) = eventTime(); break;
    case 0x4bc927cd: evAt<bool>(p,0x13b8) = true; break;
    case 0xf55da13c:
        if (eventCall<bool>(component(p,0x1180),0x38)) {
            eventCall<void>(p,0xab0);
            auto obj = sub_04af130((Process*)p);
            if (obj && ev->m_numParams>0 && arg<U32>(ev)) sub_0667950(obj,arg<U32>(ev));
        }
        break;
    case 0xf37022e0:
        if (ev->m_numParams>0) {
            auto obj = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0,arg<U32>(ev)));
            if (obj) {
                eventCall<void>(component(p,0x1178),0x38,obj,ev->m_numParams>1 ? arg<float>(ev,1) : 0.f);
                eventCall<void>(p,0xaa8);
            }
        }
        break;
    case 0xbdd3b0e4: sub_04b0b90(p,false); break;
    case 0xd3044d24:
        if (eventCall<bool>(component(p,0x1138),0x168)) sub_04b0b80(p);
        break;
    case 0x73ffbd7f: eventCall<void>(component(p,0x1138),0xc0,true); break;
    case 0xbfa55ea9: eventCall<void>(component(p,0x1138),0xc0,false); break;
    case 0x584dbd84: sub_0473160((U8*)p+0x2528,true,false); break;
    case 0x9c136239: {
        if (blocked() || eventTime()<evAt<I32>(p,0x146c)) break;
        eventCall<void>(health(),0x30);
        if (ev->m_numParams>0 && !arg<bool>(ev)) eventCall<void>(health(),0x50,0);
        U32 id = ev->m_numParams==2 ? arg<U32>(ev,1) : 0xdf95da88;
        eventCall<void>(status(),0x78);
        eventCall<void>(status(),0x130,id);
        eventCall<void>(p,0x9f0);
        break;
    }
    case 0x0797bfca:
        if (!blocked()) {
            eventCall<void>(health(),0x30);
            bool first = ev->m_numParams>0 && arg<bool>(ev);
            bool second = ev->m_numParams<2 || arg<bool>(ev,1);
            float amount = ev->m_numParams<3 ? -1.f : arg<float>(ev,2);
            eventCall<void>(status(),0xf8,second);
            eventCall<void>(status(),0x80,first,amount);
            eventCall<void>(p,0x9f0);
        }
        break;
    case 0xc8887624:
        if (!blocked()) {
            eventCall<void>(health(),0x30);
            eventCall<void>(status(),0x80,true,0.f);
            eventCall<void>(p,0x9f0);
        }
        break;
    case 0x99b462ca:
        if (!blocked()) {
            eventCall<void>(status(),0x130,0xf6c3276u);
            eventCall<void>(status(),0x98);
            eventCall<void>(health(),0x30);
            eventCall<void>(p,0x9f0);
        }
        break;
    case 0x91f4ca21:
        if (!blocked()) {
            eventCall<void>(health(),0x30);
            eventCall<void>(status(),0x30,true);
            if (g_15dee08[0x32]) {
                auto obj = status();
                eventCall<void>(obj,0x130,eventCall<bool>(obj,0xc8) ? 0xf6c3276u : 0xdf95da88u);
            }
            eventCall<void>(p,0x9f0);
        }
        break;
    case 0x5d04b21b: eventCall<void>(status(),0x100,false); break;
    case 0xa330a399: {
        auto obj = health();
        eventCall<void>(obj,0x50,eventCall<I32>(obj,0xb8));
        break;
    }
    case 0xd3d29af8:
        if (auto item = selectedItem(p)) {
            Unk_Vec4 direction = ev->m_numParams>0 ? *arg<Unk_Vec4*>(ev) : Unk_Vec4(_mm_setzero_ps());
            float speed = ev->m_numParams>1 ? arg<float>(ev,1) : 0;
            eventCall<void>(component(p,0x1088),0x238,item);
            item->sub_06c3d50(evAt<BoundFrame>(GetPlayer(0),0xd0).GetLocatorWs(),false,direction,speed);
        }
        break;
    case 0x929af49b:
        if (auto item = selectedItem(p))
            if (sub_06c0f30(item)==0x95578cb4) eventCall<void>(component(p,0x1088),0x238,item);
        break;
    case 0x13011b9c: if (auto obj = checkedVox(p,0x4bc)) sub_002cf90(obj,ev); break;
    case 0x9f893922: if (auto obj = checkedVox(p,0x4c3)) sub_002d1d0(obj,ev); break;
    case 0xa47b61b2: if (auto obj = checkedVox(p,0x4ca)) sub_002d380(obj,ev); break;
    case 0x6f437411: eventCall<void>(checkedVox(p,0x4d1),0xc8); break;
    case 0x60683ccb: eventCall<void>(checkedVox(p,0x4d5),0xc0,arg<float>(ev)); break;
    case 0x2fd9036a: answer(ev,eventCall<bool>(vox(p),0xd8)); break;
    case 0x71580f30: answer(ev,eventCall<bool>(vox(p),0xe8)); break;
    case 0x32be7c35: eventCall<void>(vox(p),0xf8,true); break;
    case 0xf5dbfaa7: eventCall<void>(vox(p),0xf8,false); break;
    case 0x2e0a4317:
        if (ev->m_numParams>0) {
            I32 mode = arg<I32>(ev);
            sub_04a1490(p,mode);
            if (mode && ev->m_numParams>=3 && !eventObject(p,0x22e0)) {
                auto h = arg<Unk_ProcessHandle>(ev,1);
                sub_076ea40(&evAt<Unk_SsAction>(p,0x22d0),h.m_pRec,h.m_id,arg<U32>(ev,2));
                evAt<I32>(p,0x22f8) = mode;
                answer(ev,eventObject(p,0x22e0)!=nullptr);
            } else answer(ev,false);
        }
        break;
    }
}

#include "unk/script.h"
#include "unk/anim-layer.h"
#include "unk/nd-interactable.h"

struct RenderSettingProcess;
struct Unk_NavCharacter;
struct ProcessRagdoll;
struct Unk_InteractNotifier;
extern U8 g_15f7721;
extern I32 g_158a9a4[];
extern Unk_CameraConfig g_1588b80;
extern Unk_ProcessHandle g_1579d40;
void sub_0bdec70(U32,RenderSettingProcess*);
void sub_0bcffd0(I32,const void*,U32,void*,bool,float);
void* sub_07e05f0(Process*);
bool sub_0a053b0(void*,void*,U32);
void sub_0becb20(BoxedValue*,Unk_ProcessHandle);
U32 sub_0becfa0(const BoxedValue*,U32);
float sub_1085fb0(float,I32,I32);
void* LookupPointerOrDefault(U32,void*);
void sub_054de30(void*,Unk_NavCharacter*);
void sub_04049e0(void*,U32,void*);
void sub_0382d50(void*);
void sub_04ac3b0(I32,void*,void*,bool);
void sub_04aaab0(Character*);
void sub_04aab10(Character*);
void sub_04a4980(Character*);
void sub_04ad4d0(Character*,Process*);
void sub_04ad4f0(Character*);
void sub_04a1460(Character*,Process*);
void sub_074fcf0();
void sub_0612960(void*,const I32*,const I32*);
void sub_01b6dd0(void*,Process*);
ProcessRagdoll* sub_0044f60(Process*);
bool sub_00bb040(U32);
bool sub_00bb050(U32);
bool sub_00bb000(U32);
Process* sub_00d24c0(Unk_NpcManager*,U32);
float sub_0534fe0(Character*);
void sub_07ad600(Unk_InteractNotifier*,Process*);
// [V] TU-local declarations in the prop and aiming machine implementations.
void reloadAimSettings(void*) __asm__("_ZN11Unk_04d4e6014ReloadSettingsEv");
I32 propIndex(const void*,U32) __asm__("_ZNK15Unk_PropControl11sub_07a96d0Ej");
I32 propNamed(void*,U32) __asm__("_ZN15Unk_PropControl11sub_07a9710Ej");
void propA(void*,U32) __asm__("_ZN15Unk_PropControl11sub_07aabd0Ej");
void propB(void*,U32) __asm__("_ZN15Unk_PropControl11sub_07aad80Ej");
void propC(void*,U32) __asm__("_ZN15Unk_PropControl11sub_07aa800Ej");
void propD(void*,U32) __asm__("_ZN15Unk_PropControl11sub_07aa930Ej");

namespace {
bool eventValid(const Unk_ProcessHandle& h)
{
    return h.m_pRec && h.m_id && h.m_pRec->m_pProcess && h.m_pRec->m_pProcess->field_8c==h.m_id;
}
void releaseEventObject(Unk_ProcessHandle& h,bool clear)
{
    if (!eventValid(h)) return;
    sub_0a7f5c0(h.m_pRec,h.m_id);
    if (clear) {
        h.m_pRec = nullptr;
        h.m_id = 0;
    }
}
void setTargetDeadline(Character* p,Unk_Event* ev,int index)
{
    float duration = ev->m_numParams>index ? arg<float>(ev,index) : -1;
    evAt<I32>(p,0x1340) = ticks(p)+(duration>=0 ? I32(300*duration) : 3000);
}
U8* resetTarget(Character* p,U32 index)
{
    auto dest = (U8*)p+0x1240+index*0x80ull;
    evAt<Unk_ProcessHandleRec*>(dest,0x28) = nullptr;
    evAt<U32>(dest,0x30) = 0;
    dest[0x38] = g_115ae20;
    evAt<I32>(dest,0x3c) = -1;
    __builtin_memset(dest+0x48,0,16);
    dest[0x20] = 0;
    return dest;
}
void setEventTarget(Character* p,Unk_Event* ev,bool persistent)
{
    if (ev->m_numParams<3) return;
    auto obj = eventObject(ev,0x28);
    if (!obj || !Unk_TypeRecordIsA(evAt<void*>(obj,0x38),g_1646278)) return;
    U8 attachment = arg<U8>(ev,1);
    I32 joint = arg<I32>(ev,2);
    U32 index = arg<U32>(ev,3);
    auto target = sub_07dc010(obj);
    RECON_ASSERT(target,"pTargetGo",PLAYER_EVENT_HANDLER_FILE,"EventHandler",persistent ? 0x1e3 : 0x1bb);
    if (persistent) evAt<bool>(p,0x1344) = true;
    auto dest = resetTarget(p,index);
    if (target) {
        evAt<Unk_ProcessHandle>(dest,0x28) = eventHandle((Process*)target);
        if (persistent ? joint==-1 : joint<0) dest[0x38] = attachment;
        else evAt<I32>(dest,0x3c) = joint;
        sub_054de30(dest,(Unk_NavCharacter*)p);
    } else eventCall<void>(dest,8,p);
    if (!persistent && index) setTargetDeadline(p,ev,4);
}
void setPointTarget(Character* p,Unk_Event* ev,bool persistent)
{
    if (ev->m_numParams<=0) return;
    auto data = (float*)eventPointer(&param(ev));
    if (!data) return;
    U32 index = arg<U32>(ev,1);
    Unk_Vec4 point = persistent ? _mm_setr_ps(data[0],data[1],data[2],data[1]) : _mm_loadu_ps(data);
    if (persistent) evAt<bool>(p,0x1344) = true;
    auto dest = resetTarget(p,index);
    evAt<Unk_Vec4>(dest,0x10) = point;
    dest[0x20] = 1;
    eventCall<void>(dest,0,p,&point);
    if (!persistent && index) setTargetDeadline(p,ev,2);
}
void fillEventData(Character* p,U8* data)
{
    auto& value = evAt<I32>(data,0);
    value = eventCall<I32>(component(p,0x3e8),0xb0);
    if (auto options = (const I32*)LookupPointer(evAt<U32>(p,0x13ac)))
        if (value<options[2]) value = options[2];
    if (auto inventory = component(p,0x11c0)) eventCall<void>(inventory,0x150,data+0x380);
    if (sub_0403a70(g_15dd368)) sub_04049e0(g_15dd368,pad(p),data+0x484);
    if (auto inv = component(p,0x1088)) {
        eventCall<void>(inv,0x240,data+8);
        if (g_15dee08[0x32]) {
            sub_0382d50(eventCall<void*>(p,0x4b8));
            sub_04ac3b0(pad(p),data+8,data+0x380,false);
        }
    }
    if (sub_0403a70(g_15dd368)) sub_04049e0(g_15dd368,pad(p),data+0x484);
}
void scriptedHit(Character* p,Unk_Event* ev)
{
    if (arg<U32>(ev,4)!=0xda11fdc) return;
    auto target = eventObject(&param(ev,5),0);
    if (auto npc = sub_0095ba0(target)) {
        auto controller = eventCall<void*>(component(npc,0x610),0x60);
        if (!eventCall<bool>(controller,0x108)) {
            auto hit = (BoundFrame*)eventPointer(&param(ev));
            auto normal = *arg<Unk_Vec4*>(ev,1);
            auto pos = hit->GetLocatorWs().m_pos;
            Unk_BulletAttack attack;
            Unk_BulletAttack_Open(&attack,0);
            attack.m_hAttacker = eventHandle((Process*)p);
            attack.m_frame = BoundFrame(evAt<BoundFrame>(p,0xd0).GetLocatorWs().m_pos,Unk_Binding());
            attack.m_flags |= 0x200;
            attack.m_points.m_damage = 10;
            attack.m_points.m_numPoints = 1;
            auto& entry = attack.m_points.m_points[0];
            entry.m_damage = 10;
            sub_0a6dec0(&entry.m_hBody,(RigidBody*)eventPointer(&param(ev,6)));
            entry.m_pos = pos;
            entry.m_normal = normal;
            auto q = hit->GetLocatorWs().m_rot.m;
            float y = 2*(q[1]*q[2]-q[3]*q[0]);
            entry.m_dir = _mm_setr_ps(2*(q[0]*q[2]+q[3]*q[1]),y,1-2*(q[0]*q[0]+q[1]*q[1]),y);
            auto h = eventHandle(target);
            sub_003c800(attack.Get(),h.m_pRec,h.m_id);
            Unk_BulletAttack_Close(&attack);
        }
        Unk_BoxedValue empty = {};
        sub_0777390(&g_1642b90,0x94159ac,&empty,&empty,&empty,&empty);
    }
    if (auto receiver = sub_0a7a3d0(&g_1769bb0,0x736e1e45)) sub_0a72050(ev,receiver,false);
}
void notifyEnemy(Character* p,Unk_Event* ev,bool ragdoll)
{
    if (!param(ev).m_type) return;
    auto other = eventObject(&param(ev),0);
    if (!other || !g_1645f10.sub_07ce550(evAt<U8>(p,0x178),evAt<U8>(other,0x178))) return;
    if (ragdoll) {
        if (!sub_0044f60(other)) return;
        auto obj = eventObject(&g_1579d40,0);
        if (!obj) return;
        auto handler = evAt<void**>(obj,0xf78);
        if (handler && *handler) sub_01b6dd0(*handler,obj);
        return;
    }
    U32 code = 4;
    if (auto npc = sub_0095ba0(other)) {
        auto& kind = evAt<U32>(npc,0x4384);
        if (sub_00bb040(kind)) code = 6;
        else if (sub_00bb050(kind)) code = 7;
        else if (sub_00bb000(kind)) code = 5;
    }
    Unk_NpcManagerAccessB access;
    sub_00d3120(access.m_pMgr,code);
}
}

namespace {
void handleInteract(Character* p,Unk_Event* ev)
{
    if (eventCall<bool>(p,0x6c0)) return;
    auto obj = sub_07dbfd0(sender(ev));
    if (!obj) return;
    auto ic = eventCall<NdInteractControl*>(obj,0x1e8);
    if (!ic || (evAt<void*>(ic,0x58) && !EvalEx(&evAt<Unk_ScriptLambda>(ic,0x48),0,nullptr).m_u32)) return;

    U32 type = evAt<U32>(obj,0x30);
    U32 id = 0;
    bool special = false;
    auto held = [&](U32 key) { return eventCall<void*>(component(p,0x1088),0x118,key); };
    if (type==0x262e333b || type==0x9df97f47) {
        bool enemy = false;
        if (type==0x262e333b) id = evAt<U32>(obj,0x500);
        else {
            id = sub_06c0f30(obj);
            auto owner = eventObject(obj,0x3e0);
            enemy = owner && !g_1645f10.sub_07ce520(evAt<U8>(owner,0x178),evAt<U8>(p,0x178));
        }
        if (!id) {
            sub_0c84610(6);
            sub_0c84a70("interact-with-me - invalid weapon id\n");
        } else {
            auto def = sub_06be9d0(id);
            special = def && UNK_AT(U32,def,8)==3;
            auto current = held(id);
            if (!current || (special && !eventCall<I32>(current,0x6b8))) {
                U64 flags = (U64(special)<<48) | (U64(enemy)<<47);
                eventCall<void>(vox(p),0xb0,0x9117366u,1,flags,0);
            }
        }
    }
    auto slot = eventCall<void*>(component(p,0x1088),0x108,5);
    bool allow = true;
    if (id && g_15f5110[0x1a8]) allow = !held(id) && (!special || slot);
    I32 kind = ic->sub_07ac1f0();
    eventCall<void>(ic,0xe0,obj,p);
    evAt<I32>(p,0x102c) = ticks(p);
    if (auto carry = sub_02c1ad0((Process*)obj)) {
        eventCall<void>(component(p,0x11a0),0x30,carry);
        return;
    }
    switch (kind) {
    case 3: eventCall<void>(component(p,0x11a8),0xa8,obj); break;
    case 0: case 12: {
        auto target = sub_07dbfd0((Process*)obj);
        if ((!sub_0a7f180((Process*)p,0xe1939f43) || sub_0534fe0(p)==1.f) &&
            !sub_0a7f180((Process*)p,0x7a74751a) && !sub_0a7f180((Process*)p,0x5ec9a3e7) &&
            allow && target) {
            auto receiver = component(p,0x1140);
            auto loc = *(Locator*)eventPointer(&param(ev));
            eventCall<void>(receiver,0x30,target,&loc);
            break;
        }
    }
    // fall through
    case 10: sub_07ad600((Unk_InteractNotifier*)ic,(Process*)obj); break;
    case 6: case 7: eventCall<void>(component(p,0x11d0),0x48,obj); break;
    case 11:
        if (component(p,0x1180) && eventCall<bool>(component(p,0x1180),0x40)) eventCall<void>(p,0xab0);
        break;
    default: eventCall<void>(component(p,0x11b8),0x30,obj); break;
    }
}

Unk_AttachIndex attachment(Character* p,U32 id)
{
    Unk_AttachIndex index(0xff);
    sub_0a053b0(sub_07e05f0((Process*)p),&index,id);
    return index;
}
Unk_Vec4 attachPosition(Character* p,Unk_AttachIndex index)
{
    return GetLocator(sub_07e05f0((Process*)p),index).m_pos;
}
void soundAt(U32 id,Unk_Vec4 pos)
{
    alignas(16) U8 info[sizeof(Unk_SfxSpawnInfo)];
    sub_0703250(info,id,pos,0);
    sub_0a80bb0((Unk_ProcessSpawnInfo*)info,nullptr);
}
void flashSettings(Character* p)
{
    auto& slot = g_15f3600[2];
    if (slot.field_52) return;
    auto data = sub_0bc4d50(0xa0d93076,0x9ec73b22,nullptr);
    auto screen = pad(p);
    auto owner = eventObject(g_15f5110,0x18);
    sub_0bcffd0(screen,data,300,owner,true,1.f);
    slot.field_52 = 1;
    soundAt(0x18cef62a,slot.field_00);
    auto h = eventHandle(eventObject(g_15f5110,0x18));
    alignas(16) U8 storage[sizeof(Unk_SfxSpawnInfo)];
    auto info = (Unk_SfxSpawnInfo*)storage;
    sub_0702e10(info,0x504e8c9e,h,0,0,1);
    sub_0a80bb0(info,nullptr);
}
void createLight(Character* p)
{
    releaseEventObject(g_15f3600[2].m_hFlashlight,false);
    alignas(16) U8 data[0x80] = {};
    evAt<__m128>(data,0x10) = _mm_setr_ps(0,0,0,1);
    data[0x65] = g_115ae20;
    float s = sub_1085fb0(.785398185f,0,0);
    float c = sub_1085fb0(.785398185f,1,0);
    __m128 q = _mm_setr_ps(s,0,0,c);
    evAt<__m128>(data,0x20) = _mm_setr_ps(0,-0.f,0,-0.f);
    evAt<__m128>(data,0x30) = q/_mm_set1_ps(__builtin_sqrtf(s*s+c*c));
    evAt<Unk_ProcessHandle>(data,0x40) = eventHandle((Process*)p);
    evAt<U32>(data,0x58) = 0xe446a2ce;
    evAt<U32>(data,0x50) = 0xb2bd3173;
    evAt<U32>(data,0x5c) = 0x19d64d2a;
    if (auto obj = sub_04faad0(data,_mm_setr_ps(0,.6f,0,.6f))) {
        sub_0ad0930(sub_07e0050(obj),0x800);
        evAt<Unk_ProcessHandle>(g_15f5110,0x18) = eventHandle(obj);
    }
}
void lookupCameraTarget(Character* p,Unk_Event* ev)
{
    Unk_ScopedProcessWriteLock lock("",0,"");
    auto h = eventCall<Unk_ProcessHandle>(p,0x828);
    auto obj = eventObject(&h,0);
    if (!obj) {
        const Unk_CameraConfig* config = &g_1588b80;
        auto camera = sub_028c7d0(pad(p),&config);
        if (camera) obj = eventObject(camera,0x278);
    }
    sub_0becb20(Unk_AsBoxed(&ev->m_response),eventHandle(obj));
}

void postToNpc(Character* p,U32 id)
{
    Process* npc;
    {
        Unk_NpcManagerAccess access;
        npc = sub_00d24c0(access.m_pMgr,id);
    }
    if (!npc) return;
    auto from = eventHandle((Process*)p);
    Unk_BoxedValue out, empty = {};
    sub_0a71ca0(&out,from.m_pRec,from.m_id,0xbf0420a2,npc->m_pHandle,npc->field_8c,
               &empty,&empty,&empty,&empty);
}
}

// @func 0x00575250
void EventHandler(Character* p,Unk_Event* ev)
{
    if (auto handler = component(p,0x2788)) {
        auto result = eventCall<U64>(handler,0x20,ev);
        if (U8(result)) {
            U32 id = result>>32;
            if (id) ev->m_response = boxId(id);
            else answer(ev,U8(result>>8)!=0);
            return;
        }
    }
    const auto inventory = [p]() { return component(p,0x1088); };
    const auto item7 = [&]() { return eventCall<Process*>(inventory(),0x108,7); };
    const auto props = [p]() { return component(p,0xfe0); };
    const auto animate = [p,ev](void (*fn)(Unk_Event*,Unk_SsAnimateController*)) {
        Unk_14b8ae0 controller((Process*)p);
        fn(ev,&controller);
    };
    auto& light = evAt<Unk_ProcessHandle>(g_15f5110,0x18);
    switch (ev->m_message) {
    case 0x4825a9f1: handleInteract(p,ev); break;
    case 0x0539335e: sub_0578e50(p,ev); break;
    case 0x103b61ee: scriptedHit(p,ev); break;
    case 0x463230c3: notifyEnemy(p,ev,false); break;
    case 0xca7454ab: notifyEnemy(p,ev,true); break;
    case 0xbd15f1c5: if (ev->m_numParams==1) postToNpc(p,arg<U32>(ev)); break;
    case 0xafa2d404:
        if (ev->m_numParams==1) eventCall<void>(component(p,0x1100),0x58,arg<float>(ev));
        break;
    case 0x9ac4db2c:
        if (ev->m_numParams==3)
            eventCall<void>(component(p,0x1100),0x90,arg<U32>(ev),arg<float>(ev,1),arg<U8>(ev,2));
        break;
    case 0x32dd7fc4: fillEventData(p,(U8*)eventPointer(&param(ev))); break;
    case 0x81465454: case 0x4269ddbc: case 0xf94e2f06: case 0xd935c371:
        if (auto obj = item7()) postEvent(eventHandle(obj),ev->m_message);
        if (ev->m_message==0xf94e2f06) evAt<bool>(p,0x19a0) = true;
        if (ev->m_message==0xd935c371) evAt<bool>(p,0x19a0) = false;
        break;
    case 0xb1e5fa22:
        if (auto obj = item7()) eventCall<void>(obj,0xc0,ev,0);
        break;
    case 0x665aafe5: if (inventory()) eventCall<void>(inventory(),0x388,-1.f); break;
    case 0xcaaa3321: if (inventory()) eventCall<void>(inventory(),0x218,0); break;
    case 0x806eed96: if (inventory()) eventCall<void>(inventory(),0x270); break;
    case 0x08e2d13e: if (inventory()) eventCall<void>(inventory(),0x228); break;
    case 0xbe33048f:
        if (auto obj = inventory()) eventCall<void>(obj,0x240,eventPointer(&param(ev)));
        answer(ev,true);
        break;
    case 0xfb1091a3: {
        RECON_ASSERT(ev->m_numParams>=1,"event.GetNumParams() >= 1",PLAYER_EVENT_HANDLER_FILE,"EventHandler",0x240);
        auto data = eventPointer(&param(ev));
        Locator loc(_mm_setzero_ps(),_mm_setr_ps(0,0,0,1));
        U32 value = ev->m_numParams>1 ? arg<U32>(ev,1) : 0;
        bool first = ev->m_numParams>2 && arg<bool>(ev,2);
        if (ev->m_numParams>3) loc = *arg<Locator*>(ev,3);
        bool second = ev->m_numParams>4 && arg<bool>(ev,4);
        bool third = ev->m_numParams>5 && arg<bool>(ev,5);
        if (inventory()) eventCall<void>(inventory(),0x210,data,value,second,third,0,first,&loc);
        break;
    }
    case 0x93b11698: case 0xf4cb463c:
        answer(ev,eventCall<void*>(p,0x720) && sub_06c0f30(eventCall<void*>(p,0x720))==0x95578cb4 &&
               (g_15f7721!=0)==(ev->m_message==0xf4cb463c));
        break;
    case 0xe6900951: {
        auto obj = eventCall<ProcessWeaponBase*>(p,0x718);
        evAt<float>(&ev->m_response,0) = obj ? obj->sub_06c5280() : 0;
        ev->m_response.m_type = 6;
        break;
    }
    case 0x0fe51568: g_15f5110[0x18e] = 1; break;
    case 0xcb11bb20: g_15f5110[0x192] = 1; break;
    case 0x06f1f982: eventCall<void>(component(p,0x1138),0x178); break;
    case 0x958e1bc0: eventCall<void>(component(p,0x1138),0x170); break;
    case 0xe25ac4d1: eventCall<void>(component(p,0x1138),0x158); break;
    case 0x71252693: eventCall<void>(component(p,0x1138),0x160); break;
    case 0x538f5230: eventCall<void>(component(p,0x1090),0x90); break;
    case 0x407f46af: {
        float duration = arg<float>(ev);
        evAt<U8>(sub_07e27b0((NdGameObject*)p),0x318) |= 1;
        evAt<I32>(p,0x1740) = ticks(p)+I32(300*duration);
        break;
    }
    case 0x583d42f2: case 0x4b163339:
        if (ev->m_numParams>0) {
            eventCall<void>(resetTarget(p,arg<U32>(ev)),8,p);
            evAt<bool>(p,0x1344) = false;
        }
        break;
    case 0x65838dd8: setEventTarget(p,ev,true); break;
    case 0xea4f3c96: setEventTarget(p,ev,false); break;
    case 0xc4823c39: setPointTarget(p,ev,true); break;
    case 0x58b2d6fd: setPointTarget(p,ev,false); break;
    case 0x37ddf093:
        if (auto obj = eventObject(&param(ev),0)) sub_04ad4d0(p,obj);
        else sub_04ad4f0(p);
        break;
    case 0x7107d57e: sub_04ad4f0(p); break;
    case 0xff9959e6: sub_04a1460(p,eventObject(&param(ev),0)); break;
    case 0xa54dbfb5: evAt<I32>(p,0x2480) = I32(arg<float>(ev)*300); break;
    case 0x27807427: case 0x6f33bc87: {
        auto id = arg<U32>(ev);
        answer(ev,id && sub_0a7f180((Process*)p,id));
        break;
    }
    case 0x1491b079:
        if (!eventValid(g_15f3600[0].m_hFlashlight))
            soundAt(0x7e47877d,attachPosition(p,attachment(p,0x1ec37151)));
        break;
    case 0x360e3675:
        if (eventValid(light)) return;
        createLight(p);
        break;
    case 0x6846abd2: flashSettings(p); break;
    case 0x1274289d: case 0xa1a2cf9c:
        FlashlightFaceForward(eventObject(g_15f3600,0x40),ev->m_message==0x1274289d);
        break;
    case 0x60476234:
        sub_0bdec70(pad(p),(RenderSettingProcess*)eventObject(g_15f5110,0x18));
        releaseEventObject(light,true);
        releaseEventObject(g_15f3600[2].m_hFlashlight,false);
        break;
    case 0x46eabe53:
        releaseEventObject(evAt<Unk_ProcessHandle>(g_15f5110,8),true);
        releaseEventObject(g_15f3600[2].m_hFlashlight,false);
        break;
    case 0x537830cf:
        g_15f3600[2].field_52 = 0;
        sub_0bdec70(pad(p),(RenderSettingProcess*)eventObject(g_15f5110,0x18));
        break;
    case 0xcf489dc4: case 0x409cff29: sub_074fcf0(); break;
    case 0x76aa9deb: lookupCameraTarget(p,ev); break;
    case 0x44cd74f9:
        if (auto anim = (SsAnimate*)component(p,0x1110))
            anim->sub_075dd30(ev->m_numParams<1 || arg<bool>(ev));
        break;
    case 0x09a3f435:
        if (!evAt<I32>(eventPointer(&param(ev)),4) && eventCall<bool>(component(p,0x1178),0x58))
            eventCall<void>(component(p,0x1178),0x70);
        animate(HandleEventAnimate);
        break;
    case 0xaf4a581f: animate(sub_0760cc0); break;
    case 0xf946d2c9: animate(sub_07613d0); break;
    case 0xd9cb0c6d: animate(sub_0760a30); break;
    case 0x05516acb: animate(sub_0761320); break;
    case 0x8c87ce3f: animate(sub_0760e40); break;
    case 0x48582245: animate(sub_0761030); break;
    case 0x632c140f: {
        void* data = nullptr;
        if (ev->m_numParams>0 && (param(ev).m_type==14 || param(ev).m_type==9))
            data = eventPointer(&param(ev));
        ((SsAnimate*)component(p,0x1110))->sub_075f160(.2f);
        eventCall<void>(component(p,0x1160),0x30,data);
        eventCall<void>(p,0xa78);
        break;
    }
    case 0x2e3a9b49: {
        auto loc = (Locator*)eventPointer(&param(ev));
        auto layer = sub_09fa100(sub_07dcc00(p),0x7339d08c);
        sub_09ce410(layer,BoundFrame(*loc,Unk_Binding()),nullptr);
        break;
    }
    case 0x2e7b2156:
        if (ev->m_numParams>0) {
            evAt<Unk_Vec4>(p,0x1430) = *arg<Unk_Vec4*>(ev);
            evAt<bool>(p,0x1440) = true;
        }
        break;
    case 0x0a56a3fc: evAt<U8>(p,0x144) &= 0xfe; break;
    case 0xd8a6f55a: evAt<bool>(p,0x1370) = false; break;
    case 0xf8691234: g_158a9a4[0] = 1; break;
    case 0xa6ff853b: {
        alignas(16) U8 options[0x40] = {};
        evAt<I32>(options,0x18) = 2;
        evAt<__m128>(options,0x20) = _mm_setr_ps(-1,0,-1,-1);
        evAt<float>(options,0x30) = -1;
        Unk_Vec4 pos = _mm_setzero_ps();
        eventCall<void>(component(p,0x2788),0x38,0x11ba046eu,&pos,options);
        break;
    }
    case 0x68c869ab: case 0x343e5810:
        if (auto obj = props()) {
            if (ev->m_message==0x68c869ab) propC(obj,2);
            else propD(obj,2);
            sub_04a4980(p);
        }
        break;
    case 0x993613bc:
        if (auto obj = props()) answer(ev,sub_07a9990_prop(obj,propIndex(obj,2))!=nullptr);
        break;
    case 0x3c757360:
        if (props() && ev->m_numParams>0) {
            U32 id = arg<U32>(ev);
            I32 slot = propNamed(props(),id);
            auto obj = slot>=0 ? sub_07a9990_prop(props(),slot) : id==0x6cc50261 ? item7() : nullptr;
            if (obj) ev->m_response = boxId(evAt<U32>(obj,0xa8));
        }
        break;
    case 0x5a1263f6: propA(props(),arg<U32>(ev)); break;
    case 0x74cb6920: propB(props(),arg<U32>(ev)); break;
    case 0x932bbb7e: case 0x668fb18f:
        if (ev->m_message==0x932bbb7e) propA(props(),0xe89a66ab);
        else propB(props(),0xe89a66ab);
        propB(props(),0xa773bc5c);
        propB(props(),0xe30b3457);
        break;
    case 0x3e81b0b9: {
        auto data = LookupPointerOrDefault(evAt<U32>(p,0x1bb0),nullptr);
        ev->m_response = boxId(data ? evAt<U32>(data,0x10) : 0xddb9c267);
        break;
    }
    case 0x6cd49dae: {
        I32 now = ticks(p);
        auto& last = evAt<I32>(p,0x13bc);
        if (I32(U32(now)-U32(last))/300.f>=5) {
            eventCall<void>(vox(p),0xb0,0xc74f5912u,1,0,0);
            last = now;
        }
        break;
    }
    case 0x0a972be9: sub_04aaab0(p); break;
    case 0x0ac9cdf4: sub_04aab10(p); break;
    case 0xd8ce197a:
        eventCall<void>(component(p,0x11d8),0x30);
        eventCall<void>(p,0xb28);
        break;
    case 0xd8f7497a: case 0xe336c390:
        sub_07762f0(&g_1642b90,ev->m_message==0xd8f7497a ? 0xebfcefa1u : 0xd03d654bu,
                     nullptr,nullptr,false,0,nullptr);
        break;
    case 0x492fe531: {
        auto points = (Unk_Vec4*)eventPointer(&param(ev));
        auto first = attachment(p,0x56b68bd7);
        auto second = attachment(p,0x63470530);
        points[0] = attachPosition(p,first);
        points[1] = attachPosition(p,second);
        break;
    }
    case 0xfb4207d2: reloadAimSettings((U8*)p+0x18a0); break;
    case 0x9f804fb1: {
        auto& belt = evAt<Unk_ProcessHandle>(p,0x1748);
        RECON_ASSERT(!eventValid(belt),"!m_beltAttachment.HandleValid()",PLAYER_EVENT_HANDLER_FILE,"EventHandler",0x432);
        auto obj = eventObject(&param(ev),0);
        belt = eventHandle(obj);
        sub_0ad0930(sub_07e0050(obj),0x820);
        break;
    }
    case 0x1b827c31:
        eventCall<void>(component(p,0x10b0),0xc0);
        if (sub_0a7f180((Process*)p,0xd69dcc37)) eventCall<void>(p,0xa60);
        break;
    case 0x1c480ea8:
        if (eventCall<U32>(vox(p),0x88)==0xfcbd0223) eventCall<void>(vox(p),0xb0,0x1ed5888fu,1,0,0);
        break;
    case 0xce1f3cda: evAt<U32>(p,0x11e8) = ev->m_numParams==1 ? arg<U32>(ev) : 0; break;
    case 0x0803964a: {
        I32 hold = I32(300*arg<float>(ev));
        I32 fade = I32(300*arg<float>(ev,1));
        sub_0612960(g_15ff120,&hold,&fade);
        break;
    }
    case 0x09e6a697:
        evAt<U32>(p,0x13b0) = arg<U32>(ev);
        evAt<I32>(p,0x13b4) = ticks(p);
        if (auto id = sub_0648fa0(8,nullptr)) evAt<NdMusicManager*>(&g_1524a70,0x90)->sub_072adc0(id);
        break;
    case 0xd839ac60: {
        U32 flags = ev->m_numParams>0 ? sub_0becfa0(Unk_AsBoxed(&param(ev)),0) : 0;
        U32 kind = (flags&64) ? 20 : (flags&128) ? 21 : (flags&256) ? 18 : (flags&512) ? 19 : 20;
        eventCall<void>(component(p,0x1190),0x110,kind);
        eventCall<void>(component(p,0x1190),0x108,kind,0.f,true);
        eventCall<void>(p,0xac0);
        break;
    }
    default: sub_04690b0(p,ev); break;
    }
    if (!eventCall<bool>(p,0x6c0)) HandleAliveEvents(p,ev);
}
