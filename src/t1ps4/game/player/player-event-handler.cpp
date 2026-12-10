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
