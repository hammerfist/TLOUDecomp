// t1ps4/src/game/player/player-heal.cpp (TU 459, 0x444e10..0x4486d7, 60 functions; reconstructed).  Reconstruction by o55-gply-25 and player9.  Path from the assert
// __FILE__ string in Init, ApplyBandage, CancelBandage, CompleteAllyHealingMe and
// GetBoundFrameFromAttachPoint.
//
// The player's heal controller (placeholder Unk_14b52e0, named after its vtable header; 0x260
// bytes, allocated by the factory 0x444e80, called from player.cpp 0x49d6b0, which stores it at
// player +0x1198).  It derives from the move action controller of gamelib/player/
// moveactioncontroller.cpp (TU 829, unk/gamelib-player.h).  Roles [I] from the strings and the
// callees: it applies bandages (two bandage slots stamped with the clock frame, assert text
// 'bandageSlot > kBandageSlotInvalid && bandageSlot < kNumBandageSlots' [N]), heals another
// player (handle +0x128) or is healed by an ally (handle +0x168, 'pHealerTracker' [N]), and
// shows two meshes of the player's draw control during the animation.
//
// Vtable 0x14b52f0 (33 slots, header 0x14b52e0): D1 0x446080, D0 0x4460d0, Init 0x446120,
// relocate 0x446390, 0x7f4b30 (base), 0x439ac0 (empty, other TU), then 0x4463a0 .. 0x4478a0 in
// address order (0x446c40 ApplyBandage, 0x446ca0 CancelBandage, 0x4471f0 CompleteAllyHealingMe).
//
// Also in this TU: a one-byte helper embedded at +0x24 of player state objects of
// t1-player-strafe-state.cpp (TU 520) and player-carry states (TU 458): constructor 0x445c50
// and the members 0x445c60 .. 0x446050 (placeholder Unk_0445c50); a move action subclass of
// Unk_14b9260 (vtable 0x14b5408, header 0x14b53f8, 0x60 bytes, built by 0x4463b0); and an update
// component holding two TU 480 update components (vtable 0x14b5478, header 0x14b5468, 0x150 bytes,
// built by 0x4463b0; placeholder Unk_14b5468).
//

#include <stddef.h>
#include <stdint.h>

#define PLAYER_HEAL_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-heal.cpp"

#include "unk/assert.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle, Unk_ProcessFrames, Unk_Event
#include "unk/game-object.h"      // Character, Unk_HealthIface, sub_0935bc0, sub_0927c10, sub_07e0050, sub_07e27b0
#include "unk/gamelib-script.h"   // sub_07dcc00
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/simd-vec.h"         // Unk_Vec4, sub_06e0110
#include "unk/anim-layer.h"       // sub_09f9540, sub_09fa100, sub_09cd890, sub_09fbd30, sub_0a1bcc0
#include "unk/render.h"           // Unk_DrawControlMesh, sub_0acf660, AllocateShaderInstanceParams
#include "unk/script.h"           // LookupPointerOrDefault, Unk_DcMap, sub_0bc4820
#include "unk/joint-modifiers.h"  // sub_0a74fc0 (clock)
#include "unk/startup.h"          // g_156a480
#include "unk/game-ai.h"          // sub_049e590
#include "unk/game-net.h"         // g_151dbf8, g_15d5d40, g_15dee08, trackers, g_1512a18, sub_0436b10
#include "unk/game-player.h"      // sub_04b4140, sub_06bf320, sub_037cd90
#include "unk/gamelib-player.h"   // MoveActionController, sub_0497e90

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// Bandage slots: the two constants are [N] from the assert text; the valid values are 0 and 1.
enum
{
    kBandageSlotInvalid = -1,
    kNumBandageSlots    = 2,
};

// Process handle with a clearing constructor ({NULL, 0} [V 0x444eb4, 0x444ede]).
struct Unk_HealHandle
{
    Unk_ProcessHandleRec* m_pRec;
    U32                   m_id;
    U32                   pad_0c;

    Unk_HealHandle() : m_pRec(NULL), m_id(0) {}
    Process* ToProcess() const { return Unk_ProcessFromHandle(m_pRec, m_id); }
    void     Set(const Process* p)
    {
        Unk_ProcessHandle h = Unk_NetHandleOf(p);
        m_pRec = h.m_pRec;
        m_id = h.m_id;
    }
};

// File-local: the class is used by other TUs only through the vtable and player +0x1198.
class Unk_14b52e0 : public MoveActionController
{
public:
    Unk_14b52e0() : m_13c(0), m_144(), m_15c(0), m_160(0), m_164(0)
    {
        sub_0935bc0((Unk_CastJob*)m_job);
    }
    virtual ~Unk_14b52e0();
    virtual void vf_10(Character* pOwner, PlayerMoveSequencer* pSequencer);   // 0x446120 Init [N assert]
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);       // 0x446390
    virtual void vf_30();                                                 // 0x4463a0
    virtual void vf_38(Process* pTarget);                                 // 0x4463b0
    virtual void vf_40();                                                 // 0x446790
    virtual void vf_48();                                                 // 0x4468a0
    virtual bool vf_50();                                                 // 0x4468b0
    virtual bool vf_58();                                                 // 0x4468c0
    virtual float vf_60();                                                // 0x4468f0
    virtual bool vf_68();                                                 // 0x446960
    virtual float vf_70();                                                // 0x4469a0
    virtual Unk_ProcessFrames vf_78() const;                              // 0x446a00
    virtual bool vf_80() const;                                           // 0x446a10
    virtual Process* vf_88();                                             // 0x446a20
    virtual bool vf_90();                                                 // 0x446ab0
    virtual void ApplyBandage(I32 bandageSlot);                           // 0x446c40 [N]
    virtual void CancelBandage(I32 bandageSlot);                          // 0x446ca0 [N]
    virtual void vf_a8();                                                 // 0x446d00
    virtual bool vf_b0(Process* pHealer, U32 a, const I32* pEnd);         // 0x446ea0
    virtual bool vf_b8();                                                 // 0x446fe0
    virtual bool vf_c0();                                                 // 0x447070
    virtual void vf_c8();                                                 // 0x4471c0
    virtual void CompleteAllyHealingMe();                                 // 0x4471f0 [N]
    virtual float vf_d8();                                                // 0x447450
    virtual U32 vf_e0() const;                                            // 0x4474d0
    virtual Process* vf_e8();                                             // 0x4474e0
    virtual void vf_f0();                                                 // 0x447570
    virtual void vf_f8(I32 amount);                                       // 0x4477d0
    virtual I32 vf_100() const;                                           // 0x4478a0

    void sub_04478b0();   // 0x4478b0: cast job update [I]

    Unk_HealHandle m_hTarget;     // +0x128 [V] the player being healed [I]
    bool           m_138;         // +0x138 [V 0x446402] healing another player [I]
    U8             pad_139[3];
    I32            m_13c;         // +0x13c [V] frame stamp (0xc0000000 after Init)
    I32            m_140;         // +0x140 [V 0x446148]
    I32            m_144[kNumBandageSlots];   // +0x144 [V] clock frame of each applied bandage (0: none)
    StringId32     m_meshIds[kNumBandageSlots];   // +0x14c [V 0x446d33] mesh of each bandage slot [I]
    U32            m_154;         // +0x154 [V] id passed to vf_b0
    U32            m_158;         // +0x158 [V] id passed to vf_b0 by the same healer
    I32            m_15c;         // +0x15c [V] frame the healing started [I]
    I32            m_160;         // +0x160 [V] frame the healing ends [I]
    I32            m_164;         // +0x164 [V]
    Unk_HealHandle m_hHealer;     // +0x168 [V] the ally healing this player [I]
    U8             pad_178[8];
    alignas(16) U8 m_job[0xd0];   // +0x180 [V] ray cast job (ctor sub_0935bc0, dtor sub_0927c10)
    I32            m_250;         // +0x250 [V] 2 after Init; 1 tested by vf_90
};
static_assert(offsetof(Unk_14b52e0, m_hTarget) == 0x128, "Unk_14b52e0 layout");
static_assert(offsetof(Unk_14b52e0, m_job) == 0x180, "Unk_14b52e0 layout");
static_assert(sizeof(Unk_14b52e0) == 0x260, "Unk_14b52e0 size");

static inline Unk_14b52e0* Unk_HealOf(Character* pPlayer)
{
    return UNK_AT(Unk_14b52e0*, pPlayer, 0x1198);
}

// Value returned in rax by 0x446050: the low word, and a valid flag in byte 4 (the caller tests
// rax & 0xff00000000 [V 0x4ffd9a]).  INFERRED: an optional-value type of the game code.
struct Unk_HealOptU32
{
    U32  m_value;
    bool m_valid;
};

// One-byte helper embedded at +0x24 of player states (see the header).  Name UNRESOLVED.
struct Unk_0445c50
{
    U8 m_00;   // +0x00 [V 0x445c50] cleared by the constructor

    Unk_0445c50();
    void           sub_0445c60(Character* pPlayer);
    void           sub_0445c70(Character* pPlayer);
    void           sub_0445c80(Character* player);
    bool           sub_0445f50(Character* pPlayer);
    void           sub_0445f60(Character* pPlayer, const Unk_Event* pEvent);
    Unk_HealOptU32 sub_0446050(Character* pPlayer);
};

// Update component of 0x150 bytes (vtable 0x14b5478, 7 slots, no destructor) holding two TU 480
// update components (vtable 0x14b91d0, unk/gamelib-player.h) at +0x10 and +0xb0, and forwarding
// every slot to both.  The components' class is UNRESOLVED, so their inherited slots are called
// through UNK_VCALL; slot 0 is overridden by their class and called directly [V 0x448101].
// Argument types UNRESOLVED: slots +0x00..+0x28 take one pointer, +0x30 three (abi).
class Unk_14b5468
{
public:
    virtual void vf_00(void* a);                     // 0x4480f0
    virtual void vf_08(void* a);                     // 0x448120
    virtual void vf_10(void* a);                     // 0x448160
    virtual void vf_18(void* a);                     // 0x4481a0
    virtual void vf_20(void* a);                     // 0x4481e0
    virtual void vf_28(void* a);                     // 0x448220
    virtual void vf_30(void* a, void* b, void* c);   // 0x448260

    U8             pad_08[8];
    alignas(16) U8 m_10[0xa0];   // +0x010 [V 0x446671] component (vtable 0x14b91d0)
    alignas(16) U8 m_b0[0xa0];   // +0x0b0 [V 0x4466b9] component (vtable 0x14b91d0)
};
static_assert(sizeof(Unk_14b5468) == 0x150, "Unk_14b5468 size");

// @func 0x00444e10
// True when pOther has a targetable whose record in the player's targeting table has byte +0x8b
// set and bit 4 of +0x8c clear.  No callers or table references found: role UNRESOLVED.
bool sub_0444e10(Character* pPlayer, NdGameObject* pOther)
{
    if (pPlayer == NULL || pOther == NULL)
        return false;
    void* pTargetable = sub_07e27b0(pOther);
    if (pTargetable == NULL)
        return false;
    const U8* pRec = sub_04b4140((U8*)g_15e1f70 + (U64)UNK_AT(U32, pPlayer, 0x27d4) * 0x43a0, pTargetable, false);
    if (pRec == NULL)
        return false;
    if (pRec[0x8c] & 0x10)
        return false;
    return pRec[0x8b] != 0;
}

// @func 0x00444e80
// Factory (caller player.cpp 0x49d6b0, stored at player +0x1198).
Unk_14b52e0* sub_0444e80()
{
    return new Unk_14b52e0;
}

// Z axis of a rotation quaternion (same sequence as player-prone.cpp's file-local copy).
static inline __m128 Unk_HealQuatAxisZ(__m128 q)
{
    __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 c = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 n = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 v = _mm_unpackhi_ps(_mm_unpackhi_ps(a, n), c);
    v = _mm_add_ps(v, v);
    return _mm_add_ps(v, _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x00444f00
// Nearest team mate (of the 8 net player trackers) in front of the player and closer than 4 (squared
// distance 16 between the points of slot +0x258 id 0x3664cf97), that is not in the vf_6c0 /
// vf_6c8 / sub_05ed970 states and is a valid target (sub_0444e10); with needsHealing, only one
// whose health is below its maximum.  NULL when there is none.
Process* sub_0444f00(Character* pPlayer, bool needsHealing)
{
    __m128 fwd = Unk_HealQuatAxisZ(pPlayer->m_boundFrame.GetLocatorWs().m_rot.m);
    Unk_Vec4 myPos = UNK_VCALL(Unk_Vec4, pPlayer, 0x258, U32)(pPlayer, 0x3664cf97);
    Unk_NetPlayerTracker* pMe = sub_03f42e0(g_15d5d40, pPlayer);
    Unk_NetPlayerTracker* pBest = NULL;
    __m128 bestDist = _mm_set1_ps(16.0f);
    for (U32 i = 0; i < 8; i++) {
        Unk_NetPlayerTracker* pOther = sub_03ec900(g_15d5d40, i);
        if (pOther == NULL || pOther == pMe || pOther->field_214 != pMe->field_214)
            continue;
        Character* p = (Character*)Unk_ProcessFromHandle(pOther->field_08, pOther->field_10);
        if (p == NULL)
            continue;
        if (UNK_VCALL(bool, p, 0x6c0)(p))
            continue;
        if (p->vf_6c8())
            continue;
        if (sub_05ed970(p) || !sub_0444e10(pPlayer, p))
            continue;
        if (needsHealing) {
            Unk_HealthIface* pHealth = (Unk_HealthIface*)p->field_3e8;
            if (pHealth == NULL)
                continue;
            I32 health = pHealth->vf_b0();
            pHealth = (Unk_HealthIface*)p->field_3e8;
            if (health >= pHealth->vf_b8())
                continue;
        }
        Unk_Vec4 pos = UNK_VCALL(Unk_Vec4, p, 0x258, U32)(p, 0x3664cf97);
        __m128 d = _mm_sub_ps(pos.m, myPos.m);
        if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot4(d, fwd), _mm_setzero_ps())))
            continue;
        __m128 dist = UnkV_Dot4(d, d);
        if (UnkV_AllTrue(_mm_cmplt_ps(dist, bestDist))) {
            bestDist = dist;
            pBest = pOther;
        }
    }
    if (pBest == NULL)
        return NULL;
    return Unk_ProcessFromHandle(pBest->field_08, pBest->field_10);
}

// @func 0x004453b0
Process* sub_04453b0(Character* pPlayer)
{
    if (!Unk_NetIsNetGame())
        return NULL;
    return sub_0444f00(pPlayer, true);
}

// @func 0x004453d0
Process* sub_04453d0(Character* pPlayer)
{
    if (!Unk_NetIsNetGame())
        return NULL;
    return sub_0444f00(pPlayer, false);
}

// @func 0x00445c50
Unk_0445c50::Unk_0445c50()
{
    m_00 = 0;
}

// @func 0x00445c60
void Unk_0445c50::sub_0445c60(Character* pPlayer)
{
    Unk_HealOf(pPlayer)->vf_48();
}

// @func 0x00445c70
// Same code as sub_0445c60 (no callers found).
void Unk_0445c50::sub_0445c70(Character* pPlayer)
{
    Unk_HealOf(pPlayer)->vf_48();
}

// @func 0x00445f50
bool Unk_0445c50::sub_0445f50(Character* pPlayer)
{
    return Unk_HealOf(pPlayer)->vf_58();
}

// @func 0x00445f60
// Event handler: on the attack event 0x539335e (unless, in a net game with the +0x1850 flag set,
// the attacker is another member of the player's team), stop healing: notify the healed player
// (sub_0436b10 with -1) and cancel the heal action (slot +0x40).
void Unk_0445c50::sub_0445f60(Character* pPlayer, const Unk_Event* pEvent)
{
    if (pEvent->m_message != 0x539335e)
        return;
    Unk_NetAttack* pAttack = sub_003dd90(pEvent);
    if (UNK_AT(U8, pPlayer, 0x1850) && !g_15d5d40[0x59ec] &&
        (!g_151f734[0xd4] || sub_037cd90())) {
        Unk_NetPlayerTracker* pMine = sub_03f42e0(g_15d5d40, pPlayer);
        Unk_NetPlayerTracker* pAttacker = sub_03f1850(g_15d5d40, UNK_AT(U32, pAttack, 0x850));
        if (pMine != pAttacker && pMine && pAttacker && pMine->field_214 == pAttacker->field_214)
            return;
    }
    Process* pTarget = Unk_HealOf(pPlayer)->vf_88();
    if (pTarget) {
        Unk_ProcessFrames time;
        time.m_value = 0xc0000000;
        sub_0436b10(pPlayer, pTarget, -1, &time);
    }
    Unk_HealOf(pPlayer)->vf_40();
}

// @func 0x00446050
// {0x15, true} while the heal action runs, else {0, false}.
Unk_HealOptU32 Unk_0445c50::sub_0446050(Character* pPlayer)
{
    bool active = Unk_HealOf(pPlayer)->vf_58();
    Unk_HealOptU32 r;
    r.m_value = active ? 0x15 : 0;
    r.m_valid = active;
    return r;
}

// @func 0x00446080 sym=_ZN11Unk_14b52e0D1Ev
// @func 0x004460d0 sym=_ZN11Unk_14b52e0D0Ev
Unk_14b52e0::~Unk_14b52e0()
{
    sub_0927c10((Unk_CastJob*)m_job);
}

// @func 0x00446120
// Init [N assert function name]: reset the state, make sure the shader parameters of the two
// meshes exist, create the two anim layers, then pick the mesh ids from the DC map 0x311c5388
// (by the player's name id, else by the sub_049e590 test).
void Unk_14b52e0::vf_10(Character* pOwner, PlayerMoveSequencer* pSequencer)
{
    m_13c = 0xc0000000;
    m_140 = 0;
    m_154 = 0;
    m_158 = 0;
    m_15c = 0xc0000000;
    m_160 = 0xc0000000;
    m_164 = 0xc0000000;
    m_hHealer.m_pRec = NULL;
    m_hHealer.m_id = 0;
    m_250 = 2;
    MoveActionController::vf_10(pOwner, pSequencer);
    m_144[0] = 0;
    m_144[1] = 0;

    void* pDrawControl = sub_07e0050(m_pOwner);
    RECON_ASSERT(pDrawControl, "pDrawControl", PLAYER_HEAL_FILE, "Init", 0x163);
    Unk_DrawControlMesh* pMesh = sub_0acf660(pDrawControl, m_meshIds[0]);
    if (pMesh) {
        for (U32 i = 0; i < pMesh->m_availableLods; i++)
            AllocateShaderInstanceParams(pMesh->m_lods[i].m_pInstance);
    }
    pMesh = sub_0acf660(pDrawControl, m_meshIds[1]);
    if (pMesh) {
        for (U32 i = 0; i < pMesh->m_availableLods; i++)
            AllocateShaderInstanceParams(pMesh->m_lods[i].m_pInstance);
    }

    AnimLayer* pLayerA = sub_09f9540(sub_07dcc00(pOwner), 0x41fc9ada, 1, 0x130);
    AnimLayer* pLayerB = sub_09f9540(sub_07dcc00(pOwner), 0x2a34fd91, 2, 0x130);
    if (!(UNK_AT(U8, sub_07dcc00(pOwner), 0x288) & 1)) {
        void** pCallbacksA = &UNK_AT(void*, pLayerA, 0x520);
        void** pCallbacksB = &UNK_AT(void*, pLayerB, 0x520);
        pCallbacksA[0] = (void*)&sub_0a1bcc0;
        pCallbacksA[1] = (void*)&sub_0a1bd10;
        pCallbacksB[0] = (void*)&sub_0a1bcc0;
        pCallbacksB[1] = (void*)&sub_0a1bd10;
    }

    m_meshIds[0] = 0xf4dfa00a;
    m_meshIds[1] = 0xf4836cc5;
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointerOrDefault(0x311c5388, NULL);
    if (pMap == NULL)
        return;
    const StringId32* pIds = (const StringId32*)sub_0bc4820(pMap, m_pOwner->vf_260());
    if (pIds == NULL) {
        pIds = (const StringId32*)sub_0bc4820(pMap, sub_049e590(m_pOwner) ? 0xc7f31a2d : 0xf2bef4c7);
        if (pIds == NULL)
            return;
    }
    m_meshIds[0] = pIds[1];
    m_meshIds[1] = pIds[0];
}

// @func 0x00446390
void Unk_14b52e0::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004463a0
void Unk_14b52e0::vf_30()
{
    sub_04478b0();
}

// @func 0x004468a0
// Remove the actions of channel 1 (the heal animation [I]).
void Unk_14b52e0::vf_48()
{
    sub_07f4e80(1, false);
}

// @func 0x004468b0
bool Unk_14b52e0::vf_50()
{
    return !vf_58();
}

// @func 0x004468c0
// The first action of channel 1 exists and has not failed or completed.
bool Unk_14b52e0::vf_58()
{
    Unk_MoveAction* pAction = sub_07f4f20(1, false);
    if (pAction == NULL)
        return false;
    // Q14: the bit form of "neither failed (2) nor complete (3)"; the two compares fold to and/cmp 2.
    return (pAction->m_state | 1) != 3;
}

// @func 0x004468f0
// Phase of the current state of layer 0x41fc9ada when it is state 0x9d0cb9b9, else 0.
float Unk_14b52e0::vf_60()
{
    if (vf_58()) {
        Unk_AnimStateLayer* pLayer = sub_09fa100(sub_07dcc00(m_pOwner), 0x41fc9ada);
        if (pLayer && sub_09cd890(pLayer) == 0x9d0cb9b9)
            return sub_09fbd30(pLayer)->sub_09e2e50();
    }
    return 0.0f;
}

// @func 0x00446960
// The first action of channel 1 has id 0 and has failed or completed.
bool Unk_14b52e0::vf_68()
{
    Unk_MoveAction* pAction = sub_07f4f20(1, false);
    if (pAction == NULL)
        return false;
    if (pAction->m_id != 0)
        return false;
    return pAction->m_state == kMoveActionFailed || pAction->m_state == kMoveActionComplete;
}

// @func 0x004469a0
// The first word of the item record 0x21056c8b plus the player's buff 0x92d6a28f, as a float.
float Unk_14b52e0::vf_70()
{
    I32 base = *sub_06bf320(0x21056c8b);
    return (float)(g_151dbf8.sub_038d710(0x92d6a28f, Unk_NetHandleOf(m_pOwner), 0, NULL) + base);
}

// @func 0x00446a00
Unk_ProcessFrames Unk_14b52e0::vf_78() const
{
    Unk_ProcessFrames r;
    r.m_value = m_13c;
    return r;
}

// @func 0x00446a10
bool Unk_14b52e0::vf_80() const
{
    return m_138;
}

// @func 0x00446a20
Process* Unk_14b52e0::vf_88()
{
    // Q14: Guard the process lookup before reading the handle ID.
    return (m_hTarget.m_pRec ? m_hTarget.ToProcess() : nullptr);
}

// @func 0x00446ab0
// Healing another player: true when the target is gone or, in a net game, has no tracker, fails
// one of the two tracker tests, is not at the player's position (within 4.5 per axis), or m_250 is
// 1.  Otherwise: true when the player's health is full.
bool Unk_14b52e0::vf_90()
{
    if (!m_138) {
        Unk_HealthIface* pHealth = (Unk_HealthIface*)m_pOwner->field_3e8;
        I32 health = pHealth->vf_b0();
        pHealth = (Unk_HealthIface*)m_pOwner->field_3e8;
        return health == pHealth->vf_b8();
    }
    Process* pTarget = m_hTarget.ToProcess();
    if (pTarget == NULL)
        return true;
    if (Unk_NetIsNetGame()) {
        Unk_NetPlayerTracker* pTracker = sub_03f4800(g_15d5d40, pTarget);
        if (pTracker == NULL || sub_0384e30(pTracker) || sub_0388d70(pTracker))
            return true;
        Locator loc = m_pOwner->m_boundFrame.GetLocatorWs();
        Unk_Vec4 pos = loc.m_pos;
        Unk_Vec4 eps(_mm_set1_ps(4.5f));   // 0x10da220
        if (!sub_06e0110(pos, UNK_AT(Unk_Vec4, pTracker, 0x20), eps) || m_250 == 1)
            return true;
    }
    return false;
}

// @func 0x00446c40
void Unk_14b52e0::ApplyBandage(I32 bandageSlot)
{
    RECON_ASSERT(bandageSlot > kBandageSlotInvalid && bandageSlot < kNumBandageSlots,
                 "bandageSlot > kBandageSlotInvalid && bandageSlot < kNumBandageSlots",
                 PLAYER_HEAL_FILE, "ApplyBandage", 0x2ea);
    auto& start = m_144[bandageSlot];
    start = sub_0a74fc0()->m_frame;
}

// @func 0x00446ca0
void Unk_14b52e0::CancelBandage(I32 bandageSlot)
{
    RECON_ASSERT(bandageSlot > kBandageSlotInvalid && bandageSlot < kNumBandageSlots,
                 "bandageSlot > kBandageSlotInvalid && bandageSlot < kNumBandageSlots",
                 PLAYER_HEAL_FILE, "CancelBandage", 0x2f0);
    m_144[bandageSlot] = 0;
}

// a * (1 - t) + b * t (the products by the constants 0 and 1 are kept [V 0x446d9f]).
static inline float Unk_HealLerp(float a, float b, float t)
{
    return a * (1.0f - t) + b * t;
}

static inline float Unk_HealClamp01(float x)
{
    x = x > 0.0f ? x : 0.0f;
    return x < 1.0f ? x : 1.0f;
}

// @func 0x00446d00
// Per bandage slot: for 360 s after the bandage was applied, set parameter (0, 0) of the slot's
// mesh instances (fading from 1 to 0 over the first 3 s, 0 until 120 s, then rising to 1 over
// 240 s); otherwise (no bandage, or later) hide the mesh in the player's view (+0x27d4).
void Unk_14b52e0::vf_a8()
{
    for (U64 i = 0; i < kNumBandageSlots; i++) {
        void* pDrawControl = sub_07e0050(m_pOwner);
        StringId32 meshId = m_meshIds[i];
        I32 view = UNK_AT(I32, m_pOwner, 0x27d4);
        float age = (float)(sub_0a74fc0()->m_frame - m_144[i]) / 300.0f;
        if (m_144[i] != 0 && age < 360.0f) {
            float value = 0.0f;
            if (age < 3.0f)
                value = Unk_HealLerp(1.0f, 0.0f, Unk_HealClamp01(age / 3.0f));
            else if (age > 120.0f)
                value = Unk_HealLerp(0.0f, 1.0f, Unk_HealClamp01((age + -120.0f) / 240.0f));
            Unk_DrawControlMesh* pMesh = sub_0acf660(pDrawControl, m_meshIds[i]);
            if (pMesh) {
                for (U32 j = 0; j < pMesh->m_availableLods; j++) {
                    if (pMesh->m_lods[j].m_pInstance)
                        sub_0afcba0(pMesh->m_lods[j].m_pInstance, 0, 0, value);
                }
            }
        } else if (m_144[i] == 0 || age >= 360.0f) {
            sub_0acf9a0(pDrawControl, meshId, view);
        }
    }
}

// @func 0x00446ea0
// Start being healed by pHealer until *pEnd (ids a): refused while the player's vf_6c8 or vf_6c0
// holds.  When the same healer is already recorded only m_158 / m_164 are updated; another
// healer is refused.
bool Unk_14b52e0::vf_b0(Process* pHealer, U32 a, const I32* pEnd)
{
    if (m_pOwner->vf_6c8())
        return false;
    if (UNK_VCALL(bool, m_pOwner, 0x6c0)(m_pOwner))
        return false;
    Process* pCurrent = m_hHealer.ToProcess();
    if (pCurrent) {
        if (pCurrent != pHealer)
            return false;
        m_158 = a;
        m_164 = *pEnd;
        return true;
    }
    I32 now = g_156a480->field_250;
    m_154 = a;
    m_15c = now;
    m_160 = *pEnd;
    m_hHealer.Set(pHealer);
    return true;
}

// @func 0x00446fe0
bool Unk_14b52e0::vf_b8()
{
    // Q14: Guard the process lookup before reading the handle ID.
    return (m_hHealer.m_pRec ? m_hHealer.ToProcess() : nullptr) != NULL;
}

// @func 0x00447070
// True when the healer is gone, is not at the player's position (within 5 per axis), or is not a
// valid target for the player (the inlined test of sub_0444e10).
bool Unk_14b52e0::vf_c0()
{
    Process* pHealer = m_hHealer.ToProcess();
    if (pHealer == NULL)
        return true;
    NdGameObject* pObj = (NdGameObject*)pHealer;
    Unk_Vec4 healerPos = pObj->m_boundFrame.GetLocatorWs().m_pos;
    Unk_Vec4 pos = m_pOwner->m_boundFrame.GetLocatorWs().m_pos;
    Unk_Vec4 eps(_mm_set1_ps(5.0f));   // 0x10da230
    if (!sub_06e0110(healerPos, pos, eps))
        return true;
    return !sub_0444e10(m_pOwner, pObj);
}

// @func 0x004471c0
void Unk_14b52e0::vf_c8()
{
    m_hHealer.m_pRec = NULL;
    m_hHealer.m_id = 0;
    m_154 = 0;
    m_158 = 0;
    m_15c = 0xc0000000;
    m_160 = 0xc0000000;
    m_164 = 0xc0000000;
}

// @func 0x00447450
// Progress of being healed: (now - m_15c) / (m_160 - m_15c), clamped to [0, 1]; 1 when the
// duration (in seconds, ticks of 1/300 s) is not above FLT_MIN.
float Unk_14b52e0::vf_d8()
{
    float duration = (float)(m_160 - m_15c) / 300.0f;
    if (!(duration > 1.17549435e-38f))
        return 1.0f;
    float t = ((float)(g_156a480->field_250 - m_15c) / 300.0f) / duration;
    float r = 0.0f <= t ? t : 0.0f;
    if (!(t <= 1.0f))
        return 1.0f;
    return r;
}

// @func 0x004474d0
U32 Unk_14b52e0::vf_e0() const
{
    return m_154;
}

// @func 0x004474e0
Process* Unk_14b52e0::vf_e8()
{
    // Q14: Guard the process lookup before reading the handle ID.
    return (m_hHealer.m_pRec ? m_hHealer.ToProcess() : nullptr);
}

// @func 0x004477d0
// Accumulate amount in m_140; above the player's buff value 0xe0d1501d (base 1000000) count net
// stat 0x909bbeb once for the player and restart the count.
void Unk_14b52e0::vf_f8(I32 amount)
{
    I32 total = m_140 + amount;
    m_140 = total;
    if (total > g_151dbf8.sub_038d710(0xe0d1501d, Unk_NetHandleOf(m_pOwner), 1000000, NULL)) {
        Unk_NetPlayerTracker* pTracker = sub_03f42e0(g_15d5d40, m_pOwner);
        if (pTracker) {
            Unk_ProcessFrames now;
            now.m_value = m_pOwner->field_b0->m_frame;
            IncrementDcNetStat(g_15c3b60 + 0x68, pTracker, NULL, 0x909bbeb, 1, &now, 0);
            m_140 = 0;
        }
    }
}

// @func 0x004478a0
I32 Unk_14b52e0::vf_100() const
{
    return m_250;
}

// @func 0x004480f0
void Unk_14b5468::vf_00(void* a)
{
    sub_0497e90(m_10, a);
    sub_0497e90(m_b0, a);
}

// @func 0x00448120
void Unk_14b5468::vf_08(void* a)
{
    UNK_VCALL(void, m_10, 0x08, void*)(m_10, a);
    UNK_VCALL(void, m_b0, 0x08, void*)(m_b0, a);
}

// @func 0x00448160
void Unk_14b5468::vf_10(void* a)
{
    UNK_VCALL(void, m_10, 0x10, void*)(m_10, a);
    UNK_VCALL(void, m_b0, 0x10, void*)(m_b0, a);
}

// @func 0x004481a0
void Unk_14b5468::vf_18(void* a)
{
    UNK_VCALL(void, m_10, 0x18, void*)(m_10, a);
    UNK_VCALL(void, m_b0, 0x18, void*)(m_b0, a);
}

// @func 0x004481e0
void Unk_14b5468::vf_20(void* a)
{
    UNK_VCALL(void, m_10, 0x20, void*)(m_10, a);
    UNK_VCALL(void, m_b0, 0x20, void*)(m_b0, a);
}

// @func 0x00448220
void Unk_14b5468::vf_28(void* a)
{
    UNK_VCALL(void, m_10, 0x28, void*)(m_10, a);
    UNK_VCALL(void, m_b0, 0x28, void*)(m_b0, a);
}

// @func 0x00448260
void Unk_14b5468::vf_30(void* a, void* b, void* c)
{
    UNK_VCALL(void, m_10, 0x30, void*, void*, void*)(m_10, a, b, c);
    UNK_VCALL(void, m_b0, 0x30, void*, void*, void*)(m_b0, a, b, c);
}

#include "unk/player-heal-update.h"

inline void* operator new(size_t, void* p) noexcept { return p; }

// [V] action 0x14b53f8 extends the common action with the spawned bandage,
// the frame stamp used by vf_28, and the bandage slot (-1 for another player).
class Unk_14b53f8 : public Unk_CommonAction
{
public:
    Unk_14b53f8(Unk_CommonFinishCondition* finish, Unk_14b5468* update, I32 slot)
        : Unk_CommonAction(nullptr, finish, (Unk_CommonUpdate*)update), m_started(0), m_slot(slot) {}
    virtual ~Unk_14b53f8();
    virtual void vf_10(void* owner);
    virtual void vf_18(void* owner);
    virtual void vf_28(void* owner);
    void GetBoundFrameFromAttachPoint(Character* player, U32 id, BoundFrame* frame);
    void sub_04483b0(Character* player);
    Unk_HealHandle m_bandage;
    I32 m_started;
    I32 m_slot;
};
static_assert(sizeof(Unk_14b53f8) == 0x60, "heal action size");

static inline void ShowHealMessage(Character* player, char* message, I32 kind, I32 ticks)
{
    auto* hud = (Unk_GameHud*)(g_1512a10 + UNK_AT(U32, player, 0x27d4) * 0x5f0);
    auto icon = sub_0af54e0(0xbd1f2141, 0);
    sub_0612d50(hud, kind, message, &icon, -1, &ticks);
}

static inline void HealNotice(Character* player, const char* name, U32 textId, I32 kind, I32 ticks)
{
    char message[128] = {};
    sub_0be51e0(&g_1a89460, message, sizeof(message), textId, name, nullptr, nullptr);
    ShowHealMessage(player, message, kind, ticks);
}

static inline Unk_Vec4 WorldPosition(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos;
}

// @func 0x004453f0
bool sub_04453f0(Character* player)
{
    auto* heal = Unk_HealOf(player);
    if (!heal)
        return false;
    if (heal->vf_58()) {
        Process* target = Unk_HealOf(player)->vf_88();
        if (!target || target == player)
            return false;
        auto* us = sub_03f42e0(g_15d5d40, player);
        auto* them = sub_03f4800(g_15d5d40, target);
        if (!us || !them)
            return false;
        const char* name = sub_038ae20(us, them);
        Unk_Vec4 a = ((Character*)target)->m_boundFrame.GetLocatorWs().m_pos;
        Unk_Vec4 b = player->m_boundFrame.GetLocatorWs().m_pos;
        bool near = sub_06e0110(a, b, Unk_Vec4(_mm_set1_ps(3.5f)));
        HealNotice(player, name, near ? 0x242b5b0e : 0x5d0ad8f9, 12, 0);
        return false;
    }
    auto* pad = (Unk_PlayerJoypad*)((U8*)player + 0x1cb0);
    auto& slots = UNK_AT(void*, player, 0x1088);
    if (sub_07be4e0(pad, 0x83a0dad9, false)) {
        void* held = UNK_VCALL(void*, player, 0x718)(player);
        auto* inventory = UNK_AT(void*, player, 0x11c0);
        I32 count = UNK_VCALL(I32, inventory, 0xa8, U32)(inventory, 0x21056c8b);
        if (held && count > 0 && sub_06c0f30(held) == 0x21056c8b) {
            UNK_VCALL(void, slots, 0x100, U32)(slots, 0x21056c8b);
            auto* health = UNK_AT(void*, player, 0x3e8);
            if (sub_06bf320(0x21056c8b) && health) {
                I32 current = UNK_VCALL(I32, health, 0xb0)(health);
                if (current > 0) {
                    if (current < UNK_VCALL(I32, health, 0xb8)(health)) {
                        Unk_HealOf(player)->vf_38(nullptr);
                        return true;
                    }
                    auto* hud = g_15ff120 + UNK_AT(U32, player, 0x27d4) * 0x5f0;
                    UNK_AT(I32, UNK_AT(void*, hud, 0x568), 0x11bc) = player->field_b0->m_frame;
                }
            }
        }
    }

    bool allowed = g_151dbf8.sub_038d380(0x6988a074, Unk_NetHandleOf(player), nullptr);
    if (!Unk_NetIsNetGame() || !allowed)
        return false;
    Process* ally = sub_0444f00(player, true);
    if (!ally || Unk_HealOf(player)->vf_100())
        return false;
    auto* us = sub_03f42e0(g_15d5d40, player);
    auto* them = sub_03f4800(g_15d5d40, ally);
    if (!us || !them)
        return false;
    if (sub_07be4e0(pad, 0xf5f8a498, false)) {
        UNK_VCALL(void, slots, 0x1a8)(slots);
        UNK_VCALL(void, slots, 0x1b8)(slots);
        Unk_HealOf(player)->vf_38(ally);
        return true;
    }
    HealNotice(player, sub_038ae20(us, them), 0x527e00f1, 15, 0);
    return false;
}

// @func 0x004458c0
bool sub_04458c0(Character* player)
{
    if (!Unk_NetIsNetGame())
        return false;
    auto* us = sub_03f42e0(g_15d5d40, player);
    if (!us || sub_038a780(us))
        return false;
    auto* slots = UNK_AT(void*, player, 0x1088);
    void* item = UNK_VCALL(void*, slots, 0x110)(slots);
    if (!item || sub_06c0f30(item) != 0x9d6d748c)
        return false;
    void* inventory = UNK_AT(void*, player, 0x11c0);
    if (UNK_VCALL(I32, inventory, 0xa8, U32)(inventory, 0x9d6d748c) <= 0)
        return false;

    Process* ally = Unk_NetIsNetGame() ? sub_0444f00(player, false) : nullptr;
    auto* them = ally ? sub_03f4800(g_15d5d40, ally) : nullptr;
    auto* pad = (Unk_PlayerJoypad*)((U8*)player + 0x1cb0);
    bool pressed = them && sub_07be4e0(pad, 0x83a0dad9, false);
    U64 stack = sub_038a010(us);
    U32 id = U32(stack);
    I32 count = I32(stack >> 32);
    if (pressed) {
        if (id) {
            sub_038a7e0(us, true);
            sub_0422ae0(player, them, id, count);
        }
        return true;
    }
    if (!id)
        return false;
    auto* def = sub_045a0d0(id);
    if (!def)
        return false;
    const char* name = them ? sub_038ae20(us, them) : nullptr;
    char text[128] = {};
    const char* title = sub_0be50f0(&g_1a89460, UNK_AT(U32, def, 4));
    sub_0be58a0(&g_1a89460, text, sizeof(text), them ? 0x7eee71ad : 0xcfc08919,
                count > 0 ? count : 1, 0, them ? name : title, them ? title : nullptr, nullptr);
    U32 iconId = sub_008aa00(def, 0);
    auto* hud = (Unk_GameHud*)(g_1512a10 + UNK_AT(U32, player, 0x27d4) * 0x5f0);
    auto icon = sub_0af54e0(iconId, 0);
    I32 ticks = 0;
    sub_0612d50(hud, them ? 14 : 16, text, &icon, -1, &ticks);
    return false;
}

// @func 0x00445c80
void Unk_0445c50::sub_0445c80(Character* player)
{
    auto heal = [player]() { return Unk_HealOf(player); };
    auto* pad = (Unk_PlayerJoypad*)((U8*)player + 0x1cb0);
    auto cancel = [player](Process* target) {
        Unk_ProcessFrames end;
        end.m_value = 0xc0000000;
        sub_0436b10(player, target, -1, &end);
    };
    heal()->vf_30();
    bool stop = false;
    if (!heal()->vf_58()) {
        if (m_00) {
            heal()->vf_48();
        } else {
            void* controller = UNK_AT(void*, player, 0x1090);
            UNK_VCALL(void, controller, 0xd8)(controller);
        }
    } else if (!heal()->vf_80()) {
        stop = !sub_07be4e0(pad, 0x42ee55b, false);
    } else if (!sub_07be4e0(pad, 0xf5f8a498, false)) {
        heal()->vf_40();
        heal()->vf_48();
        if (Process* target = heal()->vf_88())
            cancel(target);
    } else {
        bool invalid = heal()->vf_90();
        Process* target = heal()->vf_88();
        if (invalid) {
            if (target) {
                cancel(target);
                auto* other = sub_03f4800(g_15d5d40, target);
                auto* me = sub_03f42e0(g_15d5d40, player);
                if (other && me)
                    HealNotice(player, sub_038ae20(me, other), 0x49caf6d0, 8, 900);
            }
            stop = true;
        } else if (target) {
            auto* hp = (Unk_HealthIface*)((Character*)target)->field_3e8;
            stop = !hp || hp->vf_b0() >= ((Unk_HealthIface*)((Character*)target)->field_3e8)->vf_b8();
            if (!stop) {
                I32 now = g_156a480->field_250;
                stop = now > heal()->vf_78().m_value;
            }
        }
    }
    if (stop) {
        heal()->vf_40();
        heal()->vf_48();
    }
    m_00 = heal()->vf_58();
}

// @func 0x004463b0
void Unk_14b52e0::vf_38(Process* pTarget)
{
    if (!pTarget) {
        NpcAndNearestAlly selector(m_pOwner, 0, 0, 0);
        sub_00173a0(g_1565d90, 0xd6f02ddc, &selector, nullptr, nullptr);
    }
    m_138 = false;
    m_hTarget.Set(nullptr);
    auto* data = sub_09fa7b0(sub_07dcc00(m_pOwner));
    I32 slot = kBandageSlotInvalid;
    auto setOverlay = [this](const char* name) {
        auto* layers = UNK_AT(Unk_AnimOverlays*, sub_07dcc00(m_pOwner), 0x48);
        layers->sub_09ee180(sub_04b0050(name), false);
    };
    if (pTarget) {
        m_13c = g_156a480->field_250 + 300;
        m_138 = true;
        m_hTarget.Set(pTarget);
        UNK_AT(float, data, 0x35c) = 1.0f;
        UNK_AT(U32, data, 0x354) = 0x3088e27c;
        UNK_AT(U32, data, 0x358) = 0xf46da61d;
        setOverlay("bandage-type-other-player");
        if (Unk_NetIsNetGame()) {
            I32 amount = g_151dbf8.sub_038d710(0x6988a074, Unk_NetHandleOf(m_pOwner), 0, nullptr);
            Unk_ProcessFrames end;
            end.m_value = m_13c;
            sub_0436b10(m_pOwner, pTarget, amount, &end);
        }
    } else {
        UNK_AT(float, data, 0x35c) = g_151dbf8.sub_038d490(0x117f9036, Unk_NetHandleOf(m_pOwner), 1.0f, nullptr);
        I32 oldest = sub_0a74fc0()->m_frame;
        for (I32 i = 0; i < kNumBandageSlots; ++i) {
            if (m_144[i] < oldest) {
                oldest = m_144[i];
                slot = i;
            }
        }
        UNK_AT(U32, data, 0x354) = slot == 0 ? 0xb21e53c8 : slot == 1 ? 0xd905a3b2 : 0;
        UNK_AT(U32, data, 0x358) = 0x7027c103;
        setOverlay(slot == 1 ? "bandage-type-left-bicep" : "bandage-type-right-forearm");
    }
    sub_07f4e80(1, true);
    CreateAction(0);
    void* mem = ::operator new(sizeof(Unk_14b53f8));
    auto* update = new Unk_14b5468;
    new (update->m_10) Unk_14b91e0(0x9d0cb9b9, 0x41fc9ada, nullptr, 0.4f, 0.4f, 0, false, false, 1);
    new (update->m_b0) Unk_14b91e0(0x890f0b2, 0x2a34fd91, nullptr, 0.8f, 0.8f, 0, false, false, 1);
    auto* finish = new Unk_14b8ce8(0x9d0cb9b9, 0x41fc9ada);
    sub_07f4cd0(1, new (mem) Unk_14b53f8(finish, update, slot));
}

// @func 0x00446790
void Unk_14b52e0::vf_40()
{
    if (!vf_58())
        return;
    sub_07f4e80(1, true);
    CreateAction(1);
    auto* action = new Unk_CommonAction(nullptr, nullptr,
        new Unk_14b91e0(0xcec673aa, 0x41fc9ada, nullptr, 0.4f, 0.4f, 0, false, false, 1));
    sub_07f4cd0(1, action);
}

template <class T>
static inline bool IsActiveTracker(T* pTracker)
{
    return pTracker && !sub_0384e30(pTracker) && !sub_0388d70(pTracker);
}

static inline I32 MinHealth(I32 a, I32 b)
{
    return a <= b ? a : b;
}

// @func 0x004471f0
void Unk_14b52e0::CompleteAllyHealingMe()
{
    auto* hp = (Unk_HealthIface*)m_pOwner->field_3e8;
    if (hp) {
        Process* p = m_hHealer.ToProcess();
        auto* healer = sub_03f4800(g_15d5d40, p);
        if (p) {
            bool apply = true;
            if (Unk_NetIsNetGame()) {
                auto* me = sub_03f4800(g_15d5d40, m_pOwner);
                apply = IsActiveTracker(me) && IsActiveTracker(healer);
            }
            if (apply) {
                I32 maxHp = hp->vf_b8();
                hp->vf_50(MinHealth(maxHp, hp->vf_b0() + m_154));
                sub_0436630(m_pOwner, nullptr);
                if (Unk_NetIsNetGame()) {
                    RECON_ASSERT(healer, "pHealerTracker", PLAYER_HEAL_FILE, "CompleteAllyHealingMe", 0x20d);
                    I32 count = (I32)sub_0389290(healer, 0xf1e87625, 1.0f, nullptr);
                    sub_0438130(healer, nullptr, 0x7e7bedd4, count > 0 ? count : 1);
                }
            }
        }
    }
    if ((I32)m_158 > 0) {
        m_154 = m_158;
        m_160 = m_164;
        m_164 = 0xc0000000;
        m_158 = 0;
    } else {
        m_hHealer.Set(nullptr);
        m_15c = m_160 = 0xc0000000;
        m_154 = 0;
    }
}

// @func 0x00447570
void Unk_14b52e0::vf_f0()
{
    if (!vf_b8())
        return;
    if (m_pOwner->vf_6c8() || UNK_VCALL(bool, m_pOwner, 0x6c0)(m_pOwner)) {
        vf_c8();
        return;
    }
    auto* healer = (Character*)m_hHealer.ToProcess();
    if (!healer)
        return;
    auto* other = sub_03f4800(g_15d5d40, healer);
    auto* me = sub_03f42e0(g_15d5d40, m_pOwner);
    if (!other || !me)
        return;
    const char* name = sub_038ae20(me, other);
    char message[128] = {};
    Unk_Vec4 a = WorldPosition(m_pOwner->m_boundFrame);
    Unk_Vec4 b = WorldPosition(healer->m_boundFrame);
    if (sub_06e0110(a, b, Unk_Vec4(_mm_set1_ps(3.5f))))
        sub_0be51e0(&g_1a89460, message, sizeof(message), 0x70bb53c, name, nullptr, nullptr);
    else
        sub_0be51e0(&g_1a89460, message, sizeof(message), 0x8da83b48, name, nullptr, nullptr);
    ShowHealMessage(m_pOwner, message, 11, 0);
}

// @func 0x004478b0
void Unk_14b52e0::sub_04478b0()
{
    auto* job = (Unk_CastJob*)m_job;
    Process* target = nullptr;
    if (g_151dbf8.sub_038d380(0x6988a074, Unk_NetHandleOf(m_pOwner), nullptr)) {
        if (vf_58() && vf_80())
            target = vf_88();
        else if (Unk_NetIsNetGame())
            target = sub_0444f00(m_pOwner, true);
    }
    if (!target) {
        m_250 = 2;
        sub_0935fc0(job);
        return;
    }
    m_250 = 2;
    if (sub_0935fa0(job)) {
        sub_0927f80(job);
        m_250 = sub_09367e0(job, 0) != 0;
    }
    __m128 offset = _mm_setr_ps(0, 0.5f, 0, 0);
    Unk_Vec4 from(_mm_add_ps(offset, m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m));
    Unk_Vec4 to(_mm_add_ps(offset, ((Character*)target)->m_boundFrame.GetLocatorWs().m_pos.m));
    if (sub_0935fa0(job)) {
        Unk_Vec4 eps(_mm_set1_ps(0.3f));
        if (sub_06e0110(from, sub_09366b0(job, 0), eps))
            from = sub_09366b0(job, 0);
        if (sub_06e0110(to, sub_09366d0(job, 0), eps))
            to = sub_09366d0(job, 0);
    }
    sub_0935c70(job, 1, 1, 0, 0, nullptr, 0);
    sub_0935fd0(job, 0, &from, &to);
    Unk_ProcessHandle ignore = {};
    sub_0936310(job, 0, 0x10001a, 0, &ignore);
    sub_0935e50(job, "", 0, "", 1);
}

// @func 0x00447b50 sym=_ZN11Unk_14b53f8D1Ev
// @func 0x00447b60 sym=_ZN11Unk_14b53f8D0Ev
Unk_14b53f8::~Unk_14b53f8() {}

// @func 0x00447b70
void Unk_14b53f8::vf_10(void* owner)
{
    auto* player = (Character*)owner;
    Unk_CommonAction::vf_10(owner);
    void* control = UNK_AT(void*, player, 0x10d0);
    UNK_VCALL(void, control, 0x50, float)(control, 0.6f);   // [V 0x447b96]
    if (!Unk_HealOf(player)->vf_88()) {
        Unk_HealOf(player)->ApplyBandage(m_slot);
        Unk_SpawnInfo_14ed1f0 info(0x2db62a42, g_1769bb0.field_f8);
        info.field_60 = 0x622739cc;
        if (Process* bandage = sub_0a80bb0(&info, nullptr)) {
            sub_0ad0930(sub_07e0050(bandage), 0x820);
            Unk_SsAnimateParams params;
            params.m_fadeIn = 0;
            params.m_animId = sub_09f9960(sub_07dcc00(player), 0xce5f8aa8).m_animId;
            BoundFrame frame(player->m_boundFrame);
            GetBoundFrameFromAttachPoint(player, 0x4f62cd9d, &frame);
            OverrideApOrigin(&params, frame);
            auto sender = Unk_NetHandleOf(GetContextProcess());
            auto target = Unk_NetHandleOf(bandage);
            Unk_BoxedValue p0, p1, p2, p3, result;
            p0.m_type = 15;
            sub_0becb40((void**)&p0.m_value, &params);
            p3.m_type = p2.m_type = p1.m_type = 0;
            p3.m_value = p2.m_value = p1.m_value = 0;
            sub_0a71ca0(&result, sender.m_pRec, sender.m_id, 0x9a3f435, target.m_pRec, target.m_id,
                        &p0, &p1, &p2, &p3);
            auto sender2 = Unk_NetHandleOf(GetContextProcess());
            auto target2 = Unk_NetHandleOf(bandage);
            Unk_BoxedValue q0, q1, q2, q3;
            q3.m_type = q2.m_type = q1.m_type = q0.m_type = 0;
            q3.m_value = q2.m_value = q1.m_value = q0.m_value = 0;
            sub_0a71ca0(&result, sender2.m_pRec, sender2.m_id, 0xf57ba7ff, target2.m_pRec, target2.m_id,
                        &q0, &q1, &q2, &q3);
            m_bandage.Set(bandage);
        }
    }
    m_started = player->field_b0->m_frame;
}

// @func 0x00447e90
void Unk_14b53f8::vf_18(void* owner)
{
    auto* player = (Character*)owner;
    Unk_CommonAction::vf_18(owner);
    sub_0a7f5c0(m_bandage.m_pRec, m_bandage.m_id);
    const U32 layers[] = {0x41fc9ada, 0x2a34fd91};
    for (U32 layer : layers) {
        if (auto* p = sub_09fa100(sub_07dcc00(player), layer))
            sub_09f5120((AnimLayer*)p, 0.0f, 0.4f, 1);
    }
    if (m_state == 2 && m_slot != kBandageSlotInvalid)
        Unk_HealOf(player)->CancelBandage(m_slot);
}

// @func 0x00447f40
void Unk_14b53f8::vf_28(void* owner)
{
    auto* player = (Character*)owner;
    bool wasDone = (m_state | 1) == 3;
    Unk_CommonAction::vf_28(owner);
    if (!wasDone && m_state == 3)
        sub_04483b0(player);
    if ((player->field_b0->m_frame - m_started) / 300.0f > 0.4f) {
        auto sender = Unk_NetHandleOf(GetContextProcess());
        auto target = Unk_NetHandleOf(m_bandage.ToProcess());
        Unk_BoxedValue ret, empty = {};
        sub_0a71ca0(&ret, sender.m_pRec, sender.m_id, 0x271af020, target.m_pRec, target.m_id,
                    &empty, &empty, &empty, &empty);
    }
}

// @func 0x004482b0
void Unk_14b53f8::GetBoundFrameFromAttachPoint(Character* player, U32 id, BoundFrame* frame)
{
    auto* system = (Unk_AttachSystem*)sub_07e05f0(player);
    if (!system)
        return;
    Unk_AttachIndex point = FindPointIndexById(system, id);
    if (!sub_0a054f0(system, point))
        return;
    Locator loc = GetLocator(system, point);
    I32 joint = sub_0a05500(system, point);
    U32 index = sub_091c710((const Composite939*)player->field_210, joint);
    RECON_ASSERT(index != 0xffffffff, "bodyIndex != CompositeBody::kInvalidBodyIndex",
                 PLAYER_HEAL_FILE, "GetBoundFrameFromAttachPoint", 0xba);
    auto* body = (RigidBody*)(UNK_AT(U8*, player->field_210, 0x48) + (U64)index * 0x120);
    frame->SetLocatorWs(loc);
    frame->sub_0a7c150(Unk_Binding(body));
}

// @func 0x004483b0
void Unk_14b53f8::sub_04483b0(Character* player)
{
    const I32* base = sub_06bf320(0x21056c8b);
    if (!base)
        return;
    auto* hp = (Unk_HealthIface*)player->field_3e8;
    if (!hp)
        return;
    bool online = Unk_NetIsNetGame();
    if (online && Unk_HealOf(player)->vf_80()) {
        sub_04f4bd0(g_15eed78, 1, 0xaa499d29, 0);
        return;
    }
    I32 amount = *base + g_151dbf8.sub_038d710(0x92d6a28f, Unk_NetHandleOf(player), 0, nullptr);
    I32 next = hp->vf_b0() + amount;
    I32 maxHp = hp->vf_b8();
    if (next > maxHp)
        next = maxHp;
    Unk_HealOf(player)->vf_f8(next - hp->vf_b0());
    hp->vf_50(next);
    sub_04f4bd0(g_15eed78, 1, 0xc5b50f90, 0);
    if (online) {
        I32 current = hp->vf_b0();
        if (current == hp->vf_b8())
            sub_03eca40(g_15d5d40, UNK_AT(U32, player, 0x27d4));
        sub_0436630(player, nullptr);
    }
    void* inventory = UNK_AT(void*, player, 0x11c0);
    UNK_VCALL(void, inventory, 0x98, U32, I32)(inventory, 0x21056c8b, 1);
    Unk_BoxedValue id = {}, empty = {};
    id.m_type = 3;
    *(U32*)&id.m_value = player->field_a8;
    sub_0777390(&g_1642b90, 0x72082cb, &id, &empty, &empty, &empty);
    if (!online) {
        UNK_AT(U32, &g_15198f8, 0x54) = 0;
        UNK_AT(U8, &g_15198f8, 0x5c) = 0;
    }
}
