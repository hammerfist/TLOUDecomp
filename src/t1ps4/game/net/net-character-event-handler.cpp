// t1ps4/src/game/net/net-character-event-handler.cpp (TU 441, 0x412740..0x414643, 15 functions).
// Reconstruction by o55-gnet-2.  Path from the assert strings ('__FILE__'); the names
// EventHandler, HandleAttackEvent, ForwardAttackEvent, CheckAttackDamage,
// HandleLocalArmorDamage and GetController are assert function names.
//
// NetCharacter's event handler (vtable 0x14b04a8 slot +0x78, written here as a non-virtual
// member so that this TU does not emit the class's vtable), the attack-event path, and the
// animate-controller view the handler passes to the ss-animate event handlers (vtable
// 0x14b2ae8: 6 slots, 0x10 bytes {vptr, m_pNetCharacter [N assert]}).  Class layout: see
// unk/game-net.h.  Virtual calls through slots whose signatures are not declared on
// Character use Unk_NetVSlot with the slot offset.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ndlib-util.h"     // BoxedValue::GetPointer, sub_0becf20
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"
#include "unk/game-object.h"    // Character, g_1645f10, sub_07bec40, sub_07c2580, sub_07c25a0
#include "unk/state-script.h"   // Unk_SsAnimateController, g_1642b90, sub_0777390, ss-animate handlers
#include "unk/startup.h"        // g_156a480, sub_0c84610, sub_0c84a70
#include "unk/msg.h"            // sub_0c84ff0
#include "unk/game-ai.h"        // g_156feb0, sub_049c950
#include "unk/game-player.h"    // g_0015eed78, g_15f5110, sub_037cd90
#include "unk/game-net.h"

void operator delete(void* p) noexcept;

#define NET_CHARACTER_EVENT_HANDLER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/net/net-character-event-handler.cpp"

// Parameter i of an event, or the empty value when the event has fewer parameters.
static inline const Unk_BoxedValue* Unk_EvParam(const Unk_Event* pEvent, int i)
{
    return pEvent->m_numParams > i ? &pEvent->m_params[i] : &g_17697c0;
}

// Event::PushParam (ndlib/process/event.h, inlined): append a string-id parameter.
static inline void Unk_PushStringIdParam(Unk_Event* pEvent, StringId32 id)
{
    if (pEvent->m_numParams >= 0x40)
        RECON_ASSERT_FAIL("m_numParams < kMaxFixedParams", "../../shared/src\\ndlib/process/event.h",
                          "PushParam", "", 0xb8);
    *(U32*)&pEvent->m_params[pEvent->m_numParams].m_value = id;
    pEvent->m_params[pEvent->m_numParams].m_type = 3;
    pEvent->m_numParams++;
}

// String-id boxed value (type 3) and the empty value (type 0).
static inline void Unk_BoxId(Unk_BoxedValue* v, StringId32 id)
{
    *(U32*)&v->m_value = id;
    v->m_type = 3;
}
static inline void Unk_BoxNone(Unk_BoxedValue* v)
{
    v->m_value = 0;
    v->m_type = 0;
}

// Animate-controller view of a net character (vtable 0x14b2ae8).  Name INFERRED.
class Unk_NetCharacterAnimCtrl : public Unk_SsAnimateController
{
public:
    virtual void      vf_00();
    virtual void      vf_08();
    virtual Process*  GetOwner();
    virtual void      GetIndices(Unk_SsAnimateIndices* pOut);
    virtual SsAnimate* GetAnimate(I32 index);   // 'GetController' [N assert]
    virtual Unk_SsAnimateSimple* GetSimple(I32 index);

    NetCharacter* m_pNetCharacter;   // +0x08 [N assert 'm_pNetCharacter']
};

// Weapon request block passed by event 0xc7fd990c to slot +0x6d0 of the weapon (0xa0+ bytes,
// built on the stack).  File-local: no other reconstructed TU builds it.  Roles UNRESOLVED.
struct Unk_NetWeaponRequest
{
    U64                   field_00[4];   // +0x00 [V] 0
    Unk_ProcessHandleRec* m_senderRec;   // +0x20 [V] this character's handle
    U32                   m_senderId;    // +0x28 [V]
    U32                   pad_2c;
    U64                   field_30;      // +0x30 [V] 0
    U32                   field_38;      // +0x38 [V] 0
    U32                   pad_3c;
    U32                   field_40;      // +0x40 [V] 0
    U32                   field_44;      // +0x44 [V] 0
    float                 field_48[4];   // +0x48 [V] (0, 1, 0, 1)
    U16                   field_58;      // +0x58 [V] 0xa0
    U8                    pad_5a[6];
    Locator               m_loc;         // +0x60 [V] (0,0,0,0) / identity rotation
    U32                   field_80;      // +0x80 [V] 0
    U8                    pad_84[0xc];
    U8                    field_90;      // +0x90 [V] 0
    U8                    pad_91[0xf];
};

static inline void Unk_ToggleChannel16()
{
    sub_0c84ff0(0x16, 1);
    sub_0c84ff0(0x16, 0);
}

// @func 0x00412740
// NetCharacter::EventHandler (slot +0x78): handles the net character's own messages and
// passes the rest to the parent class's handler (sub_04690b0).
void NetCharacter::EventHandler(Unk_Event* pEvent)
{
    Unk_NetCharacterAnimCtrl ctrl;
    switch (pEvent->m_message) {
    case 0x4002db42:
        if (pEvent->m_numParams > 0) {
            if (sub_0becf20(Unk_AsBoxed(&pEvent->m_params[0]), false))
                sub_04e11b0(field_cbe0, 0.2f);
            else
                sub_04e1190(field_cbe0, 0.2f);
        }
        break;
    case 0xfb4207d2:
        sub_04d4f90(field_c240);
        break;
    case 0x74cb6920:
        sub_07aad80(field_fe0, (U32)Unk_EvParam(pEvent, 0)->m_value);
        break;
    case 0x8c87ce3f:
        ctrl.m_pNetCharacter = this;
        sub_0760e40(pEvent, &ctrl);
        break;
    case 0x0539335e:
        HandleAttackEvent(pEvent);
        break;
    case 0x05516acb:
        ctrl.m_pNetCharacter = this;
        sub_0761320(pEvent, &ctrl);
        break;
    case 0xc7fd990c: {
        typedef void* (*GetFn)(NetCharacter*);
        void* pWeapon = Unk_NetVSlot<GetFn>(this, 0x718)(this);
        if (pWeapon) {
            Unk_NetWeaponRequest req;
            req.field_00[0] = 0; req.field_00[1] = 0; req.field_00[2] = 0; req.field_00[3] = 0;
            req.m_senderRec = m_pHandle;
            req.m_senderId = field_8c;
            req.field_30 = 0;
            req.field_38 = 0;
            req.m_loc.m_pos = _mm_setzero_ps();
            req.m_loc.m_rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
            req.field_80 = 0;
            req.field_90 = 0;
            req.field_40 = 0;
            req.field_44 = 0;
            req.field_48[0] = 0.0f; req.field_48[1] = 1.0f; req.field_48[2] = 0.0f; req.field_48[3] = 1.0f;
            req.field_58 = 0xa0;
            typedef void (*ReqFn)(void*, U32, Unk_NetWeaponRequest*);
            Unk_NetVSlot<ReqFn>(pWeapon, 0x6d0)(pWeapon, 0, &req);
        }
        break;
    }
    case 0x4831534e:
        field_c231 = 0;
        break;
    case 0xa3fa7145:
        field_c231 = 2;
        break;
    case 0x13011b9c:
        sub_002cf90(field_c3c8, pEvent);
        break;
    case 0xebaa8075:
        field_c231 = 1;
        break;
    case 0x63cb10d9:
        field_c2c0 = 0;
        break;
    case 0x9f804fb1: {
        if (m_beltAttachmentRec && m_beltAttachmentId && m_beltAttachmentRec->m_pProcess &&
            m_beltAttachmentRec->m_pProcess->field_8c == m_beltAttachmentId)
            RECON_ASSERT_FAIL("!m_beltAttachment.HandleValid()", NET_CHARACTER_EVENT_HANDLER_FILE,
                              "EventHandler", "", 0x166);
        const Unk_BoxedValue* p = Unk_EvParam(pEvent, 0);
        Process* pBelt = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)p->m_value, p->m_extra);
        Unk_ProcessHandle h = Unk_NetHandleOf(pBelt);
        m_beltAttachmentRec = h.m_pRec;
        m_beltAttachmentId = h.m_id;
        break;
    }
    case 0x09a3f435:
        ctrl.m_pNetCharacter = this;
        HandleEventAnimate(pEvent, &ctrl);
        break;
    case 0xd8a6f55a:
        field_cc10 &= ~4;
        break;
    case 0x4cb8d420:
        if (pEvent->m_numParams == 2) {
            void* a = Unk_AsBoxed(&pEvent->m_params[0])->GetPointer();
            sub_0390660(field_1030, a, Unk_AsBoxed(Unk_EvParam(pEvent, 1))->GetPointer());
        }
        break;
    case 0xaf4a581f:
        ctrl.m_pNetCharacter = this;
        sub_0760cc0(pEvent, &ctrl);
        break;
    case 0x3fbc0302: {
        typedef void* (*GetFn)(NetCharacter*);
        void* pWeapon = Unk_NetVSlot<GetFn>(this, 0x718)(this);
        if (pWeapon) {
            field_c2c0 = 1;
            field_c2c4 = sub_06c44d0(pWeapon);
            field_c2c8 = 0;
        }
        break;
    }
    case 0x6eeb2d9c:
        if (!sub_0a7f180(this, 0xea3f5816) && !sub_0a7f180(this, 0x87280dbf) &&
            pEvent->m_numParams == 2) {
            BoundFrame frame(*(const BoundFrame*)Unk_AsBoxed(&pEvent->m_params[0])->GetPointer());
            typedef void (*PlayFn)(void*, BoundFrame*, U32);
            Unk_NetVSlot<PlayFn>(field_c3c0, 0x20)(field_c3c0, &frame,
                                                   (U32)Unk_EvParam(pEvent, 1)->m_value);
            Unk_ToggleChannel16();
            Unk_NetVSlot<void (*)(NetCharacter*)>(this, 0x648)(this);
        }
        break;
    case 0xc6aeda48:
        if (!sub_0a7f180(this, 0x25d76468))
            Unk_NetVSlot<void (*)(NetCharacter*)>(this, 0xa00)(this);
        break;
    case 0x44cd74f9: {
        bool b = true;
        if (pEvent->m_numParams > 0)
            b = *(const U8*)&pEvent->m_params[0].m_value != 0;
        if (field_c3b8)
            field_c3b8->sub_075dd30(b);
        break;
    }
    case 0x0faca246:
        if (pEvent->m_numParams == 1)
            field_c788 = (U32)pEvent->m_params[0].m_value;
        else
            sub_0776d40(&g_1642b90, "set-script-face-anim-id - expects 1 argument\n");
        break;
    case 0x5a1263f6:
        sub_07aabd0(field_fe0, (U32)Unk_EvParam(pEvent, 0)->m_value);
        break;
    case 0x075166b4: {
        const I16 n = pEvent->m_numParams;
        if (n > 0 && !(field_cc10 & 1)) {
            const U32 id = (U32)pEvent->m_params[0].m_value;
            const bool flag = n >= 2 ? *(const U8*)&pEvent->m_params[1].m_value != 0 : false;
            typedef Process* (*GetFn)(NetCharacter*);
            Process* pWeapon = Unk_NetVSlot<GetFn>(this, 0x718)(this);
            if (pWeapon) {
                const I32 frame = g_156a480->field_250;
                field_5f8 = frame;
                if (!flag)
                    field_5f4 = frame;
                Unk_BoxedValue p0, p1, p2, p3, ret;
                *(U8*)&p0.m_value = flag;
                p0.m_type = 1;
                Unk_BoxNone(&p1);
                Unk_BoxNone(&p2);
                Unk_BoxNone(&p3);
                sub_0a71ca0(&ret, NULL, 0, 0x75166b4, pWeapon->m_pHandle, pWeapon->field_8c,
                            &p0, &p1, &p2, &p3);
                field_cc10 |= 1;
                Unk_NetVSlot<void (*)(void*, U32)>(field_c3d0, 0x28)(field_c3d0, id);
            }
        }
        break;
    }
    case 0xca049840:
        if (pEvent->m_numParams > 0)
            sub_03abd70(this, Unk_AsBoxed(&pEvent->m_params[0])->GetPointer());
        break;
    case 0x48582245:
        ctrl.m_pNetCharacter = this;
        sub_0761030(pEvent, &ctrl);
        break;
    case 0x3b4cacd2:
        if (!sub_0a7f180(this, 0x87280dbf))
            sub_038f5a0(field_1030, Unk_AsBoxed(Unk_EvParam(pEvent, 0))->GetPointer());
        break;
    case 0xf91520f6:
        if (sub_0a7f180(this, 0xea3f5816)) {
            Unk_ToggleChannel16();
            field_c230 = 1;
        }
        break;
    case 0xf946d2c9:
        ctrl.m_pNetCharacter = this;
        sub_07613d0(pEvent, &ctrl);
        break;
    case 0x66003995:
        if (!sub_0a7f180(this, 0xea3f5816) && !sub_0a7f180(this, 0x87280dbf)) {
            Unk_ToggleChannel16();
            Unk_NetVSlot<void (*)(NetCharacter*)>(this, 0x648)(this);
        }
        break;
    case 0x883551b9:
        if (pEvent->m_numParams == 1) {
            const Unk_NetSnapshot* d =
                (const Unk_NetSnapshot*)Unk_AsBoxed(&pEvent->m_params[0])->GetPointer();
            const I32 mode = d->m_mode;
            const U16 v3c0 = d->field_3c0;
            sub_07bec40(this, mode);
            field_1018 = v3c0;
            const U8 old = field_578;
            field_578 = old & ~1;
            if ((U32)(mode - 1) <= 2) {
                const float yaw = d->m_yaw;
                const float pitch = field_580;
                if (mode != 2)
                    field_578 = old | 1;
                sub_07c2580(yaw, pitch, this);
                __m128 dir = d->m_dir.m;
                Unk_Vec4 n(UnkV_NormalizeOr(dir, UnkV_Dot3(dir, dir), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f)));
                sub_07c25a0(this, &n);
                field_c440 = d->field_3b4;
            }
            if ((U32)(mode - 0xb) <= 1) {
                if (mode != 0xc) {
                    field_578 |= 1;
                    sub_07c2580(50.0f, 60.0f, this);
                    Locator loc = ((BoundFrame&)d->m_frame.Get()).GetLocatorWs();
                    // Z axis of the rotation: (2(xz + wy), 2(yz - wx), 1 - 2(x^2 + y^2)).
                    const __m128 q = loc.m_rot.m;
                    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q);
                    const __m128 z = UnkV_Splat2(q), w = UnkV_Splat3(q);
                    const __m128 sq = _mm_mul_ps(q, q);
                    const __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
                    const __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
                    const __m128 b = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
                    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
                    r = _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
                    Unk_Vec4 fwd(r);
                    sub_07c25a0(this, &fwd);
                }
                field_c3e0 = d->m_frame.Get();
            }
            U16 f = field_cc10;
            f = (f & ~0x10) | ((d->field_31c.m_flags >> 2) & 0x10);
            field_cc10 = f;
            f = (f & ~0x20) | ((d->field_31c.m_flags >> 2) & 0x20);
            field_cc10 = f;
            f = (f & ~0x40) | ((d->field_31c.m_flags >> 2) & 0x40);
            field_cc10 = f;
            f = (f & ~0x80) | ((d->field_31c.m_flags >> 3) & 0x80);
            field_cc10 = f;
            f &= ~0x200;
            field_5f0 = (field_5f0 & ~4) | ((d->field_31c.m_flags >> 7) & 4);
            f |= (d->field_31c.m_flags >> 2) & 0x200;
            field_cc10 = f;
            f = (f & ~0x400) | ((d->field_31c.m_flags >> 3) & 0x400);
            field_cc10 = f;
            field_fb0 = d->field_470;
            field_cb68 = d->field_490;
        }
        break;
    case 0x9f893922:
        sub_002d1d0(field_c3c8, pEvent);
        break;
    case 0xd9cb0c6d:
        ctrl.m_pNetCharacter = this;
        sub_0760a30(pEvent, &ctrl);
        break;
    case 0x9ac4db2c:
        if (pEvent->m_numParams == 3) {
            // Reaction slot +0x30 (StartAdditivePartialReaction, net-character-reaction.cpp).
            typedef void (*StartFn)(void*, U32, float, bool);
            Unk_NetVSlot<StartFn>(m_pReaction, 0x30)(m_pReaction, (U32)pEvent->m_params[0].m_value,
                                                     *(const float*)&pEvent->m_params[1].m_value,
                                                     *(const bool*)&pEvent->m_params[2].m_value);
        }
        break;
    case 0xa47b61b2:
        sub_002d380(field_c3c8, pEvent);
        break;
    default:
        sub_04690b0(this, pEvent);
        break;
    }
}

// @func 0x00413530
// HandleAttackEvent [N assert]: event 0x539335e.  Ignores attacks from dead/absent attackers
// and from friendly factions, logs the attack (0x28c78972), checks the damage, and plays
// the matching reaction before forwarding the attack.
void NetCharacter::HandleAttackEvent(Unk_Event* pEvent)
{
    Unk_NetAttack* pAttack = sub_003dd90(pEvent);
    Process* pAttacker = Unk_ProcessFromHandle(pAttack->m_attackerRec, pAttack->m_attackerId);
    if (!pAttacker)
        return;

    if (g_15d5d40[0x59ec] == 0 && (g_151f734[0xd4] == 0 || sub_037cd90())) {
        if (g_1645f10.sub_07ce520(((NdGameObject*)pAttacker)->field_178, field_178))
            return;
    }

    {
        Unk_BoxedValue p0, p1, p2, p3;
        Unk_BoxId(&p0, field_a8);
        Unk_BoxId(&p1, pAttacker->field_a8);
        Unk_BoxId(&p2, pAttack->m_sourceWeaponId);
        Unk_BoxNone(&p3);
        sub_0777390(&g_1642b90, 0x28c78972, &p0, &p1, &p2, &p3);
    }

    if (sub_0a7f180(this, 0x87280dbf))
        return;
    if (sub_0a7f180(this, 0xea3f5816))
        return;

    bool accept = true;
    if (pAttacker->field_30 != 0xa5a63e9b) {
        if (Unk_TypeRecordIsA(pAttacker->field_38, g_156feb0))
            accept = sub_03f3780(g_15d5d40);
        else
            accept = false;
    }
    if (pAttack->m_sourceWeaponId == 0x5b7cfee6)
        accept = accept | sub_03f3780(g_15d5d40);
    if (!accept) {
        sub_00367a0(this, pAttack);
        Unk_NetVSlot<void (*)(void*, Unk_NetAttack*)>(m_pReaction, 0x28)(m_pReaction, pAttack);
        return;
    }

    if (Unk_TypeRecordIsA(pAttacker->field_38, g_156feb0)) {
        I32 frame = field_b0->m_frame;
        Unk_NetVSlot<void (*)(NetCharacter*, I32*)>(this, 0x6f0)(this, &frame);
    }

    bool resultA = false;
    bool resultB = false;
    bool resultC = false;
    if (!CheckAttackDamage(pAttack, &resultA, &resultB, &resultC))
        return;

    if (Process* pPlayer = sub_049c950(pAttacker)) {
        // Constructed and never read (as in the image).
        Unk_ArmorDamageList unused;
        (void)unused;
        Unk_NetAttack* pMelee = NULL;
        if (pAttack->m_kind == 0) {
            sub_04f57e0(g_0015eed78, pAttack->m_sourceWeaponId, pAttack->field_9b4 & 1);
            pMelee = pAttack;
        }
        if (!Unk_NetVSlot<bool (*)(NetCharacter*)>(this, 0x6c0)(this)) {
            U8* pEntry = g_1512a18 + (U64)*(const U32*)((const U8*)pPlayer + 0x27d4) * 0x43a0;
            sub_04b92d0(pEntry, this, resultC, pMelee && !resultC ? (pMelee->field_9b4 & 1) : 0);
        }
        I32 kind = pAttack->m_kind;
        if (kind != 1 && pAttack->m_sourceWeaponId != 0xd5078efe) {
            Unk_SpawnInfo_14d83b8 info((resultA | resultB) ? 0xf008855f : 0xabd4516e, 0);
            sub_0a80bb0(&info, NULL);
            kind = pAttack->m_kind;
        }
        field_c2d0 = field_b0->m_frame;
        if (kind == 1) {
            void* pHealth = ((Character*)pPlayer)->field_3e8;
            if (pHealth) {
                Unk_ProcessHandle h;
                h.m_pRec = pPlayer->m_pHandle;
                h.m_id = pPlayer->field_8c;
                if (g_151dbf8.sub_038d380(0x65e2fdaf, h, NULL)) {
                    h.m_pRec = pPlayer->m_pHandle;
                    h.m_id = pPlayer->field_8c;
                    I32 healthToAdd = g_151dbf8.sub_038d710(0x65e2fdaf, h, 0, NULL);
                    if (!(healthToAdd > 0))
                        RECON_ASSERT_FAIL("healthToAdd > 0", NET_CHARACTER_EVENT_HANDLER_FILE,
                                          "HandleAttackEvent", "", 0x229);
                    typedef void (*SetFn)(void*, I32);
                    typedef I32 (*GetFn)(void*);
                    SetFn set = Unk_NetVSlot<SetFn>(pHealth, 0x50);
                    I32 health = Unk_NetVSlot<GetFn>(pHealth, 0xb0)(pHealth) + healthToAdd;
                    I32 maxHealth = Unk_NetVSlot<GetFn>(pHealth, 0xb8)(pHealth);
                    if (health > maxHealth)
                        health = maxHealth;
                    set(pHealth, health);
                    sub_0436630(pPlayer, NULL);
                }
            }
        }
    }

    pAttack->field_878 = (pAttack->field_878 & 0xe7) | (resultB << 3) | (resultA << 4);
    if (resultA) {
        sub_0414130(pAttack);
    } else if (resultB) {
        Unk_ProcessHandle self = Unk_NetHandleOf(this);
        Unk_Event ev;
        sub_00134e0(&ev, 0xaee65a26, self.m_pRec, self.m_id);
        // The two ids are pushed onto the incoming event, not onto ev (as in the image).
        Unk_PushStringIdParam(pEvent, field_a8);
        Unk_PushStringIdParam(pEvent, pAttacker->field_a8);
        sub_03d88a0(&ev, field_a8, 0);
        Unk_BoxedValue p0, p1, p2, p3;
        Unk_BoxId(&p0, field_a8);
        Unk_BoxId(&p1, pAttacker->field_a8);
        Unk_BoxNone(&p2);
        Unk_BoxNone(&p3);
        sub_0777390(&g_1642b90, 0xaee65a26, &p0, &p1, &p2, &p3);
        sub_04142d0(pAttack);
        sub_0a72680(&ev);
    } else {
        sub_0414370(pAttack);
    }
    ForwardAttackEvent(pAttack);
}

// @func 0x00413c40
// ForwardAttackEvent [N assert]: kind 0 (melee [I]) keeps field_840 only when the attacking
// player is within range (options +0x50) and inside the facing cone (options +0x54
// degrees) of this character's velocity, then sub_042f700; kind 1 goes to sub_041a2c0;
// kind 2 is ignored; anything else asserts.
void NetCharacter::ForwardAttackEvent(Unk_NetAttack* pAttack)
{
    switch (pAttack->m_kind) {
    case 0: {
        Process* pAttacker = Unk_ProcessFromHandle(pAttack->m_attackerRec, pAttack->m_attackerId);
        if (Process* pPlayer = sub_049c950(pAttacker)) {
            Locator a = ((NdLocatableObject*)pPlayer)->m_boundFrame.GetLocatorWs();
            const __m128 posA = a.m_pos.m;
            Locator b = m_boundFrame.GetLocatorWs();
            const __m128 diff = _mm_sub_ps(posA, b.m_pos.m);
            const float distSq = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(diff, diff)));
            const float range = *(const float*)(g_151f734 + 0x50);
            float value = 0.0f;
            if (range * range > distSq) {
                const __m128 vel = field_230.m;
                if (UnkV_AllTrue(_mm_cmplt_ps(_mm_setzero_ps(), UnkV_Dot3(vel, vel)))) {
                    const __m128 flat = _mm_blend_ps(diff, _mm_setzero_ps(), 2);
                    const __m128 dir = UnkV_NormalizeOr(flat, UnkV_Dot3(flat, flat),
                                                        _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
                    const __m128 m = _mm_mul_ps(vel, dir);
                    const float dot = _mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(m), UnkV_Splat2(m)));
                    const float c = dot <= 1.0f ? (dot > -1.0f ? dot : -1.0f) : 1.0f;
                    const float angle = acosf(c);
                    if (*(const float*)(g_151f734 + 0x54) * 0.0174532924f > angle)
                        value = pAttack->field_840;
                }
            }
            pAttack->field_840 = value;
        }
        sub_042f700(pAttack, this);
        break;
    }
    case 1:
        sub_041a2c0(pAttack, this);
        break;
    case 2:
        break;
    default:
        RECON_ASSERT_FAIL("false", NET_CHARACTER_EVENT_HANDLER_FILE, "ForwardAttackEvent", "", 0x1dd);
        sub_0c84610(6);
        sub_0c84a70("NetCharacter - unsupported attack type\n");
        break;
    }
}

// @func 0x00413f00
// CheckAttackDamage [N assert]: applies the attack's damage (armor first) and reports the
// outcome: *pA / *pB from the state change of sub_03809b0 (2: *pA; 1: *pA for weapons with
// flag +0x39 (not kind 5) or, for kind 0, flag +0x3a and attack bit 0, else *pB), *pC when
// the armor took part of the damage.  False when slot +0x4b8 gives no object.
bool NetCharacter::CheckAttackDamage(Unk_NetAttack* pAttack, bool* pA, bool* pB, bool* pC)
{
    typedef U8* (*GetFn)(NetCharacter*);
    U8* pState = Unk_NetVSlot<GetFn>(this, 0x4b8)(this);
    if (!pState)
        return false;

    const float time = (float)g_156a480->field_250 / 300.0f;
    typedef I32 (*IntFn)(void*);
    const I32 a = Unk_NetVSlot<IntFn>(field_3e8, 0xb0)(field_3e8);
    void* pOther = Unk_NetVSlot<void* (*)(NetCharacter*)>(this, 0x9d8)(this);
    const I32 b = Unk_NetVSlot<IntFn>(pOther, 0xb0)(pOther);
    void* pTracker = pState + 0x5b4;
    const I32 before = sub_03809b0(pTracker, pState[0x63a], -1, a, b, 0, time);

    U32 damageTotal = pAttack->m_damage;
    if (damageTotal != 0 && pAttack->m_sourceWeaponId == 0x11a8d025)
        RECON_ASSERT_FAIL("damageTotal == 0 || pAttack->m_sourceWeaponId != StringId(0x11a8d025U)",
                          NET_CHARACTER_EVENT_HANDLER_FILE, "CheckAttackDamage", "", 0x25b);
    if (g_15f5110[0x71])
        damageTotal = 0;
    const I32 damage = HandleLocalArmorDamage(damageTotal, pAttack);
    *pC = (U32)damage < pAttack->m_damage;
    const I32 after = sub_03809b0(pTracker, pState[0x63a], -1, a, b, damage, time);
    if (damage != 0 && pAttack->m_kind != 2)
        sub_0380940(pTracker, damage, -1, time);

    *pA = false;
    *pB = false;
    if (before != after) {
        if (after == 2) {
            *pA = true;
        } else if (after == 1) {
            const Unk_NetWeaponInfo* pWeapon = sub_06bf230(pAttack->m_sourceWeaponId);
            bool c = pWeapon && pWeapon->field_39 && pAttack->m_kind != 5;
            if (!c && pAttack->m_kind == 0 && pWeapon && pWeapon->field_3a)
                c = pAttack->field_9b4 & 1;
            if (c)
                *pA = true;
            else
                *pB = true;
        }
    }
    return true;
}

// Reaction of sub_0414130: frame from sub_04d82e0, reaction slots +0x40 and +0x20 of
// +0xc3c0; without a frame field_c230 is set.  Then slot +0x648.
static inline void Unk_PlayAttackReaction(NetCharacter* self, Unk_NetAttack* pAttack)
{
    BoundFrame frame;
    const U32* pAnim = sub_04d82e0(self, pAttack, &frame);
    if (pAnim) {
        Unk_NetVSlot<void (*)(void*)>(self->m_pReaction, 0x40)(self->m_pReaction);
        Unk_NetVSlot<void (*)(void*, BoundFrame*, U32)>(self->field_c3c0, 0x20)(self->field_c3c0, &frame,
                                                                                  *pAnim);
    } else {
        self->field_c230 = 1;
    }
    Unk_NetVSlot<void (*)(NetCharacter*)>(self, 0x648)(self);
}

// @func 0x00414130
// Attack result A (HandleAttackEvent): play the reaction of the attack.
void NetCharacter::sub_0414130(Unk_NetAttack* pAttack)
{
    switch (pAttack->m_kind) {
    case 0:
    case 2:
        if (!sub_0a7f180(this, 0xea3f5816) && !sub_0a7f180(this, 0x87280dbf))
            Unk_PlayAttackReaction(this, pAttack);
        if (pAttack->m_kind == 0)
            sub_00367a0(this, pAttack);
        break;
    case 1:
        if (sub_05ed970(this))
            break;
        if (pAttack->field_889 & 2) {
            if (!sub_0a7f180(this, 0xea3f5816) && !sub_0a7f180(this, 0x87280dbf))
                Unk_PlayAttackReaction(this, pAttack);
        } else if (sub_05edb00(this, pAttack)) {
            Unk_NetVSlot<void (*)(NetCharacter*)>(this, 0x648)(this);
        }
        break;
    }
}

// @func 0x004142d0
// Attack result B (HandleAttackEvent): reaction slot +0x38 (StartKnockDown in
// net-character-reaction.cpp) with the animation from sub_04db710.
void NetCharacter::sub_04142d0(Unk_NetAttack* pAttack)
{
    if (pAttack->m_kind == 1 && sub_05ed970(this))
        return;
    if (pAttack->m_kind == 0)
        sub_00367a0(this, pAttack);
    if (pAttack->m_kind == 1 && sub_05edb00(this, pAttack))
        return;
    BoundFrame frame;
    const U32* pAnim = sub_04db710(this, pAttack, &frame);
    if (pAnim)
        Unk_NetVSlot<void (*)(void*, U32)>(m_pReaction, 0x38)(m_pReaction, *pAnim);
}

// @func 0x00414370
// Attack without result A/B: reaction slot +0x28 for kinds 0 and 2 (and 1 with attack bit
// +0x889.1), then sub_00367a0.  No callers: HandleAttackEvent inlines it.
void NetCharacter::sub_0414370(Unk_NetAttack* pAttack)
{
    bool react;
    switch (pAttack->m_kind) {
    case 0:
        react = true;
        break;
    case 1:
        react = (pAttack->field_889 & 2) != 0;
        break;
    case 2:
        react = true;
        break;
    default:
        react = false;
        break;
    }
    if (react) {
        Unk_NetVSlot<void (*)(void*, Unk_NetAttack*)>(m_pReaction, 0x28)(m_pReaction, pAttack);
        sub_00367a0(this, pAttack);
    }
}

// @func 0x004143c0
// HandleLocalArmorDamage [N assert]: splits positive damage over the armor pieces
// (kMaxArmorSlots = 2 [N assert]), reports each present piece's share to the state tracker
// (slot +0x4b8 object +0x5b4), and returns the damage left by sub_003ab00 / sub_003b280.
I32 NetCharacter::HandleLocalArmorDamage(I32 damage, Unk_NetAttack* pAttack)
{
    if (damage <= 0)
        return damage;
    typedef U8* (*GetFn)(NetCharacter*);
    U8* pState = Unk_NetVSlot<GetFn>(this, 0x4b8)(this);
    if (!pState)
        return damage;

    I32 pieceDamage[2];
    *(U64*)pieceDamage = 0;
    Unk_ArmorDamageList list;
    if (pAttack->m_kind == 2)
        damage = sub_003b280(this, pAttack, &list);
    else
        damage = sub_003ab00(this, pAttack, &list, 0);
    for (U64 i = 0; i < list.m_count; i++) {
        const I64 iPiece = list.m_entries[i].m_piece;
        if (!((U64)iPiece < 2))
            RECON_ASSERT_FAIL("iPiece >= 0 && iPiece < kMaxArmorSlots", NET_CHARACTER_EVENT_HANDLER_FILE,
                              "HandleLocalArmorDamage", "", 0x320);
        pieceDamage[iPiece] += list.m_entries[i].m_amount;
    }

    void* pTracker = pState + 0x5b4;
    const float time = (float)*(const I32*)(g_15c2aa0 + 0x10) / 300.0f;
    if (pieceDamage[0] > 0 && field_fe8)
        sub_0380940(pTracker, pieceDamage[0], 0, time);
    if (pieceDamage[1] > 0 && field_fe9)
        sub_0380940(pTracker, pieceDamage[1], 1, time);
    if (pAttack->m_kind != 2)
        sub_003b7d0(this, pAttack, &list);
    return damage;
}

// @func 0x00414590
// Empty function referenced from the table slot 0x14b0d90 (owner UNRESOLVED).
void sub_0414590()
{
}

// @func 0x00413c30
void Unk_NetCharacterAnimCtrl::vf_00()
{
}

// @func 0x004145a0
// INFERRED: deleting form of the empty destructor slot.
void Unk_NetCharacterAnimCtrl::vf_08()
{
    operator delete(this);
}

// @func 0x004145b0
Process* Unk_NetCharacterAnimCtrl::GetOwner()
{
    return m_pNetCharacter;
}

// @func 0x004145c0
// Layer ranges: full body 0, layers 1 and 2 both [0, 1).
void Unk_NetCharacterAnimCtrl::GetIndices(Unk_SsAnimateIndices* pOut)
{
    pOut->m_fullBody = 0;
    pOut->m_layer2First = 0;
    pOut->m_layer2Last = 1;
    pOut->m_layer1First = 0;
    pOut->m_layer1Last = 1;
}

// @func 0x004145e0
// GetController [N assert]: the character's SsAnimate (+0xc3b8) for every index.
SsAnimate* Unk_NetCharacterAnimCtrl::GetAnimate(I32 index)
{
    (void)index;
    if (!m_pNetCharacter)
        RECON_ASSERT_FAIL("m_pNetCharacter", NET_CHARACTER_EVENT_HANDLER_FILE, "GetController", "", 0x34);
    return m_pNetCharacter->field_c3b8;
}

// @func 0x00414640
Unk_SsAnimateSimple* Unk_NetCharacterAnimCtrl::GetSimple(I32 index)
{
    (void)index;
    return NULL;
}
