// t1ps4/src/game/player/player-ride-horse.cpp (TU 493, 0x4c98f0..0x4ccb30, 46 functions).
// Reconstruction by o55-gply-18.  Path from the unique source path string of the TU (also the
// __FILE__ of the assert in 0x4cbdc0).
//
// The player riding a horse: a move action controller (placeholder Unk_14bb070, named after its
// vtable; 0x1c0 bytes, factory 0x4c98f0, stored at player +0x1180 by player.cpp 0x49daa5)
// derived from MoveActionController (gamelib moveactioncontroller.cpp, TU 829;
// unk/gamelib-player.h), and the Player state "RideHorse" (record g_15ea998 registered as
// 'Player' / 'RideHorse', priority 5; state object Unk_PlayerRideHorse, 0x18 bytes, vtable
// 0x14bb180) on the Player state base of unk/game-player.h.  The controller keeps a process
// handle to the horse (+0x128) and hands the rider to horse.cpp (TU 648: 0x669710 mount with a
// mode, 0x667200 saddle joint locator).
//
// Player +0x1180 is the object game-player.h declares as Unk_Player1180 (player.cpp,
// player-collision.cpp call its slots +0x80 / +0x88 / +0x98): it is this controller (same
// vtable 0x14bb070 [V 0x49daa5]).  The layout stays file-local here (no other TU reads a field).
//
// Controller vtable 0x14bb070 (32 slots): D1 0x4c99e0, D0 0x4c9a40, 0x7f4b10 (base), relocate
// 0x4c9b80, 0x7f4b30 (base), 0x439ac0 (empty, other TU), then 0x4c9b90 .. 0x4cb550 (+0x30..+0xf8).
// State vtable 0x14bb180 (19 slots): D1 0x4cbd90, D0 0x4cbda0, OnEvent 0x4cbdc0, Enter 0x4cbf10,
// Exit 0x4cbf60, Update 0x4cbff0, Relocate 0xa7d4d0, +0x38 0x4cc370, +0x40 0x439c30 (TU 456),
// +0x48 0x444480 (TU 458), +0x50 0x4cc390, then the Player state base slots.
//
// Names with evidence: Player / RideHorse (state registration strings; the DB names of
// 0x4c99a0, 0x4cbd90 and 0x4cbda0 come from them), 'EventHandler' and 'IsFinite(posWs)' (assert
// text in 0x4cbdc0).  Other names are placeholders; roles [I].
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_Event, Unk_ProcessFromHandle, sub_0a80bb0
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/game-object.h"      // Character, NdGameObject, Unk_StateRecord, sub_001b9a0, sub_07dcc00
#include "unk/bound-frame.h"      // BoundFrame, Locator, RigidBodyHandle, UnkQ_Rotate
#include "unk/anim-layer.h"       // Unk_AnimData, sub_09fad80, sub_09fade0, sub_09fbd30, sub_09df4d0
#include "unk/script.h"           // StringToStringId, sub_0be8610, sub_0bbf120
#include "unk/startup.h"          // Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c81190
#include "unk/ndlib-util.h"       // BoxedValue, sub_0becb40, sub_0bee120, sub_0bee140
#include "unk/game-ai.h"          // sub_049e590
#include "unk/game-vehicle.h"     // sub_0667200, sub_0669710 (horse.cpp)
#include "unk/game-player.h"      // Unk_PlayerStateBase, g_15f5110
#include "unk/gamelib-player.h"   // MoveActionController (moveactioncontroller.cpp, TU 829)

void* operator new(size_t size);

#define RIDE_HORSE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-ride-horse.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// The handle of a process (NULL handle for NULL).  INFERRED inline helper [V 0x4cb3f0].
static inline void Unk_SetHandle(Unk_ProcessHandle& h, Process* p)
{
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (p != NULL) {
        pRec = p->m_pHandle;
        id = p->field_8c;
    }
    h.m_pRec = pRec;
    h.m_id = id;
}

// The current anim state instance of an object's base layer, NULL along the way.  INFERRED
// inline helper (the same chain is inlined in 0x4cae20, 0x4cb100, 0x4cb420, 0x4cc390).
static inline const Unk_AnimStateInstance* Unk_CurrentInstance(NdGameObject* pObj)
{
    if (pObj == NULL)
        return NULL;
    void* pAnim = sub_07dcc00(pObj);
    if (pAnim == NULL)
        return NULL;
    void* pLayer = sub_09fade0(pAnim);
    if (pLayer == NULL)
        return NULL;
    return sub_09fbd30((const Unk_AnimStateLayer*)pLayer);
}

// x, y and z are finite (exponent not all ones) [V 0x4cbe15].
static inline bool Unk_IsFinite(const Unk_Vec4& v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 xyz = _mm_permute_ps(v.m, 0xa4);
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(xyz, inf), inf)) == 0;
}

// ---------------------------------------------------------------------------
// The ride-horse move action controller.  Fields by offset; roles [I].
// ---------------------------------------------------------------------------
class Unk_14bb070 : public MoveActionController
{
public:
    Unk_14bb070()
    {
        m_hHorse.m_pRec = NULL;
        m_hHorse.m_id = 0;
        m_138 = 0;
        m_140 = false;
        m_150 = Unk_Vec4(_mm_setzero_ps());
        m_160 = false;
        m_161 = false;
        m_178 = true;
        m_1a0 = false;
        m_1b0 = -0x40000000;
        m_168[0] = 0xb2e838a0;
        m_168[1] = 0x1f0da65c;
        m_164 = 0;
    }
    virtual ~Unk_14bb070();
    virtual void     vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void     vf_30();                                 // +0x30
    virtual bool     vf_38();                                 // +0x38 mount (spawning the horse if needed)
    virtual bool     vf_40();                                 // +0x40
    virtual bool     vf_48(Process* pHorse, I32 mode);        // +0x48
    virtual bool     vf_50(Process* pHorse, I32 mode);        // +0x50
    virtual void     vf_58();                                 // +0x58 0x4ca0d0
    virtual void     vf_60();                                 // +0x60
    virtual bool     vf_68();                                 // +0x68
    virtual void     vf_70();                                 // +0x70
    virtual void     vf_78();                                 // +0x78
    virtual bool     vf_80();                                 // +0x80
    virtual Process* vf_88();                                 // +0x88 the horse
    virtual bool     vf_90();                                 // +0x90
    virtual bool     vf_98();                                 // +0x98
    virtual bool     vf_a0();                                 // +0xa0
    virtual bool     vf_a8();                                 // +0xa8
    virtual I32      vf_b0();                                 // +0xb0
    virtual void     vf_b8(bool keepRot);                     // +0xb8
    virtual void     vf_c0();                                 // +0xc0
    virtual void     vf_c8(StringId32 id, bool suffix);       // +0xc8
    virtual bool     vf_d0();                                 // +0xd0
    virtual bool     vf_d8();                                 // +0xd8 (32-bit 0; type UNRESOLVED)
    virtual const Unk_Vec4* vf_e0();                          // +0xe0
    virtual void     vf_e8(Process* pHorse);                  // +0xe8
    virtual U32      vf_f0();                                 // +0xf0
    virtual Unk_Vec4 vf_f8();                                 // +0xf8

    bool sub_04cb5e0(I32 mode);   // 0x4cb5e0

    Unk_ProcessHandle m_hHorse;   // +0x128 [V ctor, 0x4cb3f0] the horse
    U32        m_138;             // +0x138 [V] ride phase (0..5) [I]
    StringId32 m_13c;             // +0x13c [V 0x4cb38a]
    bool       m_140;             // +0x140 [V ctor, 0x4cb0d0]
    U8         pad_141[3];
    I32        m_144;             // +0x144 [V 0x4ca025] mode handed to the horse
    U8         pad_148[8];
    Unk_Vec4   m_150;             // +0x150 [V ctor, 0x4cae01] rider joint offset from the saddle
    bool       m_160;             // +0x160 [V ctor, 0x4caf36]
    bool       m_161;             // +0x161 [V ctor: one 16-bit store with +0x160]
    U8         pad_162[2];
    U8         m_164;             // +0x164 [V ctor; 2 from event 0x755eca68] selects m_170 over m_168
    StringId32 m_168[2];          // +0x168 [V ctor] ids returned by vf_f0
    StringId32 m_170[2];          // +0x170 [V 0x4cbed2] ids from event 0x755eca68
    bool       m_178;             // +0x178 [V ctor] true
    U8         pad_179[7];
    Unk_Vec4   m_180;             // +0x180 [V 0x4cb288] blend-from position
    Unk_Vec4   m_190;             // +0x190 [V 0x4cb2d3] blend-from rotation
    bool       m_1a0;             // +0x1a0 [V ctor, 0x4cb318] blending from m_180 / m_190
    U8         pad_1a1[0xf];
    I32        m_1b0;             // +0x1b0 signed frame limit [V 0x4cc5cb]
    U8         pad_1b4[0xc];
};
static_assert(offsetof(Unk_14bb070, m_hHorse) == 0x128, "Unk_14bb070 layout");
static_assert(offsetof(Unk_14bb070, m_1b0) == 0x1b0, "Unk_14bb070 layout");
static_assert(sizeof(Unk_14bb070) == 0x1c0, "Unk_14bb070 size");

static inline Unk_14bb070* Unk_RideHorseCtrl(Process* pPlayer)   // player +0x1180 [V 0x4cbdf0]
{
    return UNK_AT(Unk_14bb070*, pPlayer, 0x1180);
}

// ---------------------------------------------------------------------------
// The Player state "RideHorse" (0x18 bytes [V 0x4c99a9]: no members of its own).
// ---------------------------------------------------------------------------
class Unk_PlayerRideHorse : public Unk_PlayerStateBase
{
public:
    virtual ~Unk_PlayerRideHorse();
    virtual void     OnEvent(Unk_Event* pEvent);   // +0x10
    virtual void     Enter();                      // +0x18
    virtual void     Exit();                       // +0x20 0x4cbf60
    virtual void     Update();                     // +0x28 0x4cbff0
    virtual void     vf_38();                      // +0x38
    virtual Unk_Vec4 vf_50();                      // +0x50 rider position [I]

    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// Unused static of this TU (written 0 by the static initialiser before the registration
// [V 0x4ccaf2]; no other reference).  Type UNRESOLVED: INFERRED a 32-bit member set by a
// constructor, which keeps the store in the initialiser.
static struct Unk_15ea990
{
    U32 m_00;
    Unk_15ea990() : m_00(0) {}
} g_15ea990 __attribute__((used));

Unk_StateRecord g_15ea998;   // state record 'Player' / 'RideHorse' [N registration 0x4ccb12]

// @func 0x004c98f0
// Factory of the controller (called by player.cpp 0x49d6b0, which stores it at player +0x1180).
Unk_14bb070* sub_04c98f0()
{
    return new Unk_14bb070;
}

// @func 0x004c99a0 sym=_ZN19Unk_PlayerRideHorse12StateFactoryEPK15Unk_StateRecordPv
Unk_ProcessStateObj* Unk_PlayerRideHorse::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Unk_PlayerRideHorse* s = new Unk_PlayerRideHorse;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x004c99d0
// Request the RideHorse state on p (no callers or references found).
bool sub_04c99d0(Process* p)
{
    return sub_0a802a0(p, &g_15ea998);
}

Process* sub_04cb560(const Unk_ProcessHandle* pHandle);

// @func 0x004c99e0 sym=_ZN11Unk_14bb070D1Ev
// Kills the horse process when it is still alive.
Unk_14bb070::~Unk_14bb070()
{
    if (sub_04cb560(&m_hHorse) != NULL)
        sub_0a7f5b0(sub_04cb560(&m_hHorse));
}

// @func 0x004c9a40 sym=_ZN11Unk_14bb070D0Ev

// @func 0x004c9b80
void Unk_14bb070::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004c9b90
// Loads the script module of symbol 0x71eea63a (context 0x12, waiting), touches its look record,
// then mounts (slot +0x38).
void Unk_14bb070::vf_30()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x12;
    sub_0bbf120(0x71eea63a, &ctx);
    if (void* pLook = sub_0bee120(0x71eea63a))
        sub_0bee140(pLook);
    vf_38();
}

// @func 0x004c9be0
// Spawns the horse (type 0x728ba795, look 0x71eea63a, under the process manager's default tree)
// when the handle is dead, then mounts the player with mode 0 at the player's locator.
bool Unk_14bb070::vf_38()
{
    Process* pHorse = Unk_ProcessFromHandle(m_hHorse);
    if (pHorse == NULL) {
        Unk_SpawnInfo_14ed1f0 info(0x728ba795);
        info.field_58 = NULL;
        info.field_60 = 0x71eea63a;
        info.field_10 = g_1769bb0.field_c0;
        info.field_28 = NULL;
        pHorse = sub_0a80bb0(&info, NULL);
        if (pHorse == NULL)
            return false;
        m_hHorse = Unk_ProcessHandle{pHorse->m_pHandle, pHorse->field_8c};
    }
    m_144 = 0;
    sub_0669710(pHorse, m_pOwner, 0);
    static_cast<NdLocatableObject*>(pHorse)->sub_07cdd90(m_pOwner->m_boundFrame.GetLocatorWs());
    return sub_04cb5e0(0);
}

// @func 0x004c9d50
// Mounts the live horse from its side: mode 2 when the player-to-horse direction points along
// the horse's X axis, else 1.
bool Unk_14bb070::vf_40()
{
    Process* pHorse = Unk_ProcessFromHandle(m_hHorse);
    if (pHorse == NULL)
        return false;
    NdLocatableObject* pHorseObj = static_cast<NdLocatableObject*>(pHorse);
    const __m128 horsePos = pHorseObj->m_boundFrame.GetLocatorWs().m_pos.m;
    const __m128 d = _mm_sub_ps(horsePos, m_pOwner->m_boundFrame.GetLocatorWs().m_pos.m);
    const __m128 dir = UnkV_NormalizeOr(d, UnkV_Dot3(d, d), _mm_set_ss(1.0f));
    pHorseObj->m_boundFrame.GetLocatorWs();   // result unused [V 0x4c9e92]
    const __m128 q = pHorseObj->m_boundFrame.GetLocatorWs().m_rot.m;
    // X axis of q: (1 - 2(yy + zz), 2(xy + wz), 2(xz - wy)).
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 a = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat1(sq), UnkV_Splat2(sq)));
    const __m128 b = _mm_add_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    const __m128 c = _mm_sub_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 axis = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    axis = _mm_add_ps(_mm_add_ps(axis, axis), _mm_set_ss(1.0f));
    const float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(axis, dir)));
    const I32 mode = (dot <= 0.0f) ? 1 : 2;
    m_hHorse = Unk_ProcessHandle{pHorse->m_pHandle, pHorse->field_8c};
    m_144 = 0;
    sub_0669710(pHorse, m_pOwner, 0);
    return sub_04cb5e0(mode);
}

// @func 0x004c9f90
// Remounts with a mode (2 becomes 0) on pHorse, or on the live horse of the handle when NULL.
bool Unk_14bb070::vf_48(Process* pHorse, I32 mode)
{
    const I32 m = mode != 2 ? mode : 0;
    if (pHorse == NULL) {
        pHorse = Unk_ProcessFromHandle(m_hHorse);
        if (pHorse == NULL)
            return false;
    }
    m_144 = m;
    sub_0669710(pHorse, m_pOwner, m);
    return sub_04cb5e0(0);
}

// @func 0x004ca070
// Takes pHorse as the horse and mounts with a mode (2 becomes 0).
bool Unk_14bb070::vf_50(Process* pHorse, I32 mode)
{
    if (mode == 2)
        mode = 0;
    if (pHorse == NULL)
        return false;
    m_hHorse = Unk_ProcessHandle{pHorse->m_pHandle, pHorse->field_8c};
    m_144 = mode;
    sub_0669710(pHorse, m_pOwner, mode);
    return sub_04cb5e0(0);
}

// @func 0x004cacb0
// m_150 = position of the player's joint (0xb42df599 when sub_049e590, else 0x81dc7b7e) moved by
// a fixed offset in the joint's frame, relative to the horse's saddle joint.
void Unk_14bb070::vf_60()
{
    Process* pHorse = Unk_ProcessFromHandle(m_hHorse);
    if (pHorse == NULL)
        return;
    Unk_AnimData* pData = UNK_AT(Unk_AnimData*, sub_07dcc00(m_pOwner), 0x18);
    const StringId32 joint = sub_049e590(m_pOwner) ? 0xb42df599 : 0x81dc7b7e;
    const Unk_Vec4* pJoint = sub_09f6a80(&pData->m_28, pData->FindJointIndex(joint));
    // Offset (-0.031, -0.025, 0.017), w lane -0.025 as in the constant pool [V 0x10e20d0].
    const __m128 off = _mm_setr_ps(-0.031f, -0.025f, 0.017f, -0.025f);
    const __m128 pos = _mm_add_ps(UnkQ_Rotate(pJoint[1].m, off), pJoint[0].m);
    const Locator saddle = sub_0667200(pHorse, 0);
    m_150.m = _mm_sub_ps(pos, saddle.m_pos.m);
}

// @func 0x004cae20
// In phase 3: true once the anim state 0x8f5a0c5 / 0xb378770 is past phase 0.8.  Also true in
// phase 5.
bool Unk_14bb070::vf_68()
{
    if (vf_a8()) {
        const Unk_AnimStateInstance* pInst = Unk_CurrentInstance(m_pOwner);
        if (pInst != NULL) {
            const U32 id = pInst->sub_09e2b40();
            if ((id == 0x8f5a0c5 || id == 0xb378770) && pInst->sub_09e2e50() > 0.8f)
                return true;
        }
    }
    return m_138 == 5;
}

// @func 0x004caeb0
// Applies the rider locator (slot +0xb8) in phase 2, and in phase 3 unless the base layer has
// exactly one instance.
void Unk_14bb070::vf_70()
{
    const U32 phase = m_138;
    if (phase != 2) {
        if (phase != 3)
            return;
        if (m_pOwner != NULL) {
            void* pAnim = sub_07dcc00(m_pOwner);
            if (pAnim != NULL) {
                void* pLayer = sub_09fade0(pAnim);
                if (pLayer != NULL && sub_09fbc70((const Unk_AnimStateLayer*)pLayer) == 1)
                    return;
            }
        }
    }
    vf_b8(false);
}

// @func 0x004caf20
void Unk_14bb070::vf_78()
{
    if (vf_90())
        m_160 = true;
}

// @func 0x004caf50
bool Unk_14bb070::vf_80()
{
    return m_138 != 0 && vf_88() != NULL;
}

// @func 0x004caf80
Process* Unk_14bb070::vf_88()
{
    return Unk_ProcessFromHandle(m_hHorse);
}

// @func 0x004cb010
// Not after vf_78 latched m_160; with a live horse: phase 2, or the player in state 0xbc9990a7.
bool Unk_14bb070::vf_90()
{
    if (m_160)
        return false;
    if (Unk_ProcessFromHandle(m_hHorse) == NULL)
        return false;
    if (m_138 == 2)
        return true;
    return sub_0a7f180(m_pOwner, 0xbc9990a7);
}

// @func 0x004cb0d0
bool Unk_14bb070::vf_98()
{
    return m_140;
}

// @func 0x004cb0e0
bool Unk_14bb070::vf_a0()
{
    return m_138 == 1;
}

// @func 0x004cb0f0
bool Unk_14bb070::vf_a8()
{
    return m_138 == 3;
}

// @func 0x004cb100
// Side of the player's current anim state: -1 for 0xe0396cbc / 0x8f5a0c5, 1 for 0xb378770 /
// 0x245a35b1, else 0.
I32 Unk_14bb070::vf_b0()
{
    const Unk_AnimStateInstance* pInst = Unk_CurrentInstance(m_pOwner);
    if (pInst == NULL)
        return 0;
    switch (pInst->sub_09e2b40()) {
    case 0xe0396cbc:
    case 0x8f5a0c5:
        return -1;
    case 0xb378770:
    case 0x245a35b1:
        return 1;
    }
    return 0;
}

// @func 0x004cb180
// Puts the player at the horse's saddle locator (keeping the player's rotation when keepRot),
// blended from m_180 / m_190 by the base layer's blend while m_1a0 is set (cleared below 0.01).
void Unk_14bb070::vf_b8(bool keepRot)
{
    Process* pHorse = Unk_ProcessFromHandle(m_hHorse);
    if (pHorse == NULL)
        return;
    Locator loc = sub_0667200(pHorse, m_144);
    if (keepRot)
        loc.m_rot = m_pOwner->m_boundFrame.GetLocatorWs().m_rot;
    if (m_1a0) {
        const float blend = sub_09df4d0(sub_09fad80(sub_07dcc00(m_pOwner)), 8, 0);
        const __m128 t = _mm_set1_ps(blend);
        Locator out;
        out.m_pos.m = _mm_add_ps(loc.m_pos.m, _mm_mul_ps(t, _mm_sub_ps(m_180.m, loc.m_pos.m)));
        out.m_rot = sub_0cd19b0(loc.m_rot, m_190, Unk_Vec4(t));
        m_pOwner->sub_07cdd90(out);
        if (0.01f > blend)
            m_1a0 = false;
    } else {
        m_pOwner->sub_07cdd90(loc);
    }
}

// @func 0x004cb350
void Unk_14bb070::vf_c0()
{
    m_140 = false;
}

// @func 0x004cb360
// m_13c = id (0x4fc20560 when 0), continued with "-b" when suffix.
void Unk_14bb070::vf_c8(StringId32 id, bool suffix)
{
    StringId32 v = id != 0 ? id : 0x4fc20560;
    if (suffix)
        v = sub_0be8610(v, "-b", true);
    m_13c = v;
}

// @func 0x004cb3a0
bool Unk_14bb070::vf_d0()
{
    if (g_15f5110[0x1f8] != 0)
        return vf_80();
    return false;
}

// @func 0x004cb3d0
bool Unk_14bb070::vf_d8()
{
    return false;
}

// @func 0x004cb3e0
const Unk_Vec4* Unk_14bb070::vf_e0()
{
    return &m_150;
}

// @func 0x004cb3f0
void Unk_14bb070::vf_e8(Process* pHorse)
{
    Unk_SetHandle(m_hHorse, pHorse);
}

// @func 0x004cb420
// With a live horse: one of the ids m_168 (m_170 after event 0x755eca68), the second when the
// horse's +0x3e8 is above 3; 0 while the anim state 0x8f5a0c5 / 0xb378770 is at phase 0.75 or
// later, or (without such a state) in phase 5.
U32 Unk_14bb070::vf_f0()
{
    Process* pHorse = Unk_ProcessFromHandle(m_hHorse);
    if (pHorse == NULL)
        return 0;
    const Unk_AnimStateInstance* pInst = Unk_CurrentInstance(m_pOwner);
    U32 id = 0;
    if (pInst != NULL)
        id = pInst->sub_09e2b40();
    // Q14: Check phase 5 first when neither horse animation is active.
    if (pInst == NULL || (id != 0x8f5a0c5 && id != 0xb378770)) {
        if (m_138 == 5)
            return 0;
    } else {
        if (!(0.75f > pInst->sub_09e2e50()))
            return 0;
    }
    const StringId32* pIds = m_164 != 0 ? m_170 : m_168;
    if (UNK_AT(I32, pHorse, 0x3e8) > 3)
        pIds++;
    return *pIds;
}

// @func 0x004cb550
// Rider offset (0, 0.5, 0, 0.5) [V 0x10e20e0].
Unk_Vec4 Unk_14bb070::vf_f8()
{
    return Unk_Vec4(_mm_setr_ps(0.0f, 0.5f, 0.0f, 0.5f));
}

// @func 0x004cb560
// The process of a handle (access-checked), NULL when dead.
Process* sub_04cb560(const Unk_ProcessHandle* pHandle)
{
    return Unk_ProcessFromHandle(*pHandle);
}

// @func 0x004cbd90 sym=_ZN19Unk_PlayerRideHorseD1Ev
Unk_PlayerRideHorse::~Unk_PlayerRideHorse()
{
}

// @func 0x004cbda0 sym=_ZN19Unk_PlayerRideHorseD0Ev

// @func 0x004cbdc0
// Event 0x755eca68 with one parameter: a pair of ids replacing the controller's m_168 (m_164 =
// 2).  Event 0x9e2c1d8f: when the controller has an id (slot +0xf0), the response is a boxed
// vector (type 0xa) holding the rider position (slot +0x50).  Others go to the Player state base.
void Unk_PlayerRideHorse::OnEvent(Unk_Event* pEvent)
{
    Process* pPlayer = m_pOwner;
    switch (pEvent->m_message) {
    case 0x755eca68:
        if (pEvent->m_numParams == 1) {
            const U32* pIds = (const U32*)Unk_AsBoxed(&pEvent->m_params[0])->GetPointer();
            if (pIds != NULL) {
                Unk_14bb070* pCtrl = Unk_RideHorseCtrl(pPlayer);
                if (pCtrl != NULL) {
                    pCtrl->m_170[0] = pIds[0];
                    pCtrl->m_170[1] = pIds[1];
                    pCtrl->m_164 = 2;
                }
            }
        }
        return;
    case 0x9e2c1d8f:
        if (Unk_RideHorseCtrl(pPlayer)->vf_f0() != 0) {
            Unk_Vec4 posWs = vf_50();
            RECON_ASSERT(Unk_IsFinite(posWs), "IsFinite(posWs)", RIDE_HORSE_FILE, "EventHandler", 0x436);
            Unk_AllocContext ctx;
            ctx.field_00 = 0xb;
            Unk_Vec4* pPos = (Unk_Vec4*)sub_0c81190(0x10, &ctx);
            *pPos = posWs;
            Unk_BoxedValue v;
            v.m_type = 0xa;
            sub_0becb40((void**)&v.m_value, pPos);
            pEvent->m_response = v;
        }
        return;
    }
    Unk_PlayerStateBase::OnEvent(pEvent);
}

// @func 0x004cbf10
// Clears the rigid body handle at +0x50 of the object returned by slot +0x178 (argument 0) of
// the player's +0x10c8 object.  Roles UNRESOLVED.
void Unk_PlayerRideHorse::Enter()
{
    void* p10c8 = UNK_AT(void*, m_pOwner, 0x10c8);
    void* pObj = UNK_VCALL(void*, p10c8, 0x178, U32)(p10c8, 0);
    struct { U64 words[2]; } mem;   // constructed in place by sub_0a6dec0
    RigidBodyHandle& h = (RigidBodyHandle&)mem;
    sub_0a6dec0(&h, NULL);
    // Only the body and the id are copied (+0x5c is left alone) [V 0x4cbf40].
    RigidBodyHandle& dst = UNK_AT(RigidBodyHandle, pObj, 0x50);
    dst.m_id = h.m_id;
    dst.m_pBody = h.m_pBody;
}

// @func 0x004cc370
// Controller slot +0x70.
void Unk_PlayerRideHorse::vf_38()
{
    Unk_RideHorseCtrl(m_pOwner)->vf_70();
}

static inline Unk_Vec4 worldPosition(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos;
}

// @func 0x004cc390
// The player's position plus the controller's rider offset; while the anim state 0x245a35b1 /
// 0xe0396cbc runs, blended from the player's point 0xb7483642 (player slot +0x258) by its phase.
Unk_Vec4 Unk_PlayerRideHorse::vf_50()
{
    NdGameObject* pPlayer = (NdGameObject*)m_pOwner;
    Unk_14bb070* pCtrl = Unk_RideHorseCtrl(pPlayer);
    if (pCtrl == NULL)
        return worldPosition(pPlayer->m_boundFrame);
    const Unk_AnimStateInstance* pInst = Unk_CurrentInstance(pCtrl->m_pOwner);
    if (pInst != NULL) {
        const U32 id = pInst->sub_09e2b40();
        if (id == 0x245a35b1 || id == 0xe0396cbc) {
            const float phase = pInst->sub_09e2e50();
            if (phase >= 0.0f) {
                // The slot returns a whole locator (32-byte result [V 0x4cc486]).
                const __m128 from = ((Locator(*)(void*, U32))((*(void***)pPlayer)[0x258 / 8]))(pPlayer, 0xb7483642).m_pos.m;
                const __m128 pos = worldPosition(pPlayer->m_boundFrame).m;
                const __m128 to = _mm_add_ps(pos, pCtrl->vf_f8().m);
                return Unk_Vec4(_mm_add_ps(from, _mm_mul_ps(_mm_set1_ps(phase), _mm_sub_ps(to, from))));
            }
        }
    }
    const __m128 pos = worldPosition(pPlayer->m_boundFrame).m;
    return Unk_Vec4(_mm_add_ps(pos, pCtrl->vf_f8().m));
}

// @func 0x004ccae0 sym=_GLOBAL__sub_I_player_ride_horse.cpp
static void RegisterStates()
{
    sub_001b9a0(&g_15ea998, "Player", "RideHorse", Unk_PlayerRideHorse::StateFactory,
                StringToStringId("RideHorse", true), 5);
}
static struct Unk_Init493 { Unk_Init493() { RegisterStates(); } } s_init493;

// Additional reconstruction by player8.
#include "unk/player-tu0493-more.h"
#include "unk/sfx-process.h"
#include "unk/state-script.h"
#include "unk/ndlib-io.h"
#include "unk/camera.h"
class Clock;
Clock* sub_0a74fc0();
void sub_04ba5a0(Unk_AimSettings*);
U32 sub_07e1a90(NdGameObject*);
bool sub_04ad700(Character*);
bool sub_0667b60(Process*);
bool sub_0669ef0(Process*);
void sub_0669fd0(Process*);
float sub_066a090(Process*);
float sub_0667ad0(Process*);
void* sub_0669480(Process*);
U32 sub_06685a0(Process*);
void sub_0777390(Unk_SsManager*,U32,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*,const Unk_BoxedValue*);
namespace {
NdGameObject* resolveHorse(Unk_14bb070* c)
{
    auto& h = c->m_hHorse;
    return static_cast<NdGameObject*>(Unk_ProcessFromHandle(h));
}

void rideEvent(U32 event)
{
    Unk_BoxedValue args[4] = {};
    sub_0777390(&g_1642b90,event,args,args+1,args+2,args+3);
}

void rideAction(Unk_14bb070* c, U32 state, float fade)
{
    c->CreateAction(2);
    c->sub_07f4cd0(0,new Unk_CommonAction(nullptr,nullptr,
        new Unk_14b8da8(state,nullptr,fade,fade,0.f,false,false)));
}
}

extern Unk_ProcessHandle g_1579d40;
Character* sub_06691a0(Process*,I32);
void sub_0667880(Process*,Character*);
float sub_066a0a0(Process*,U32);
void sub_02982a0(Process*,const void*,bool,float);
namespace {
void disableRideCommands(const U32* ids, I32 count)
{
    DisableCommands((Unk_Joypad*)((U8*)g_1524a70.field_18+0xe50),2,2,1,ids,count);
}

bool suppressDuck()
{
    auto* p = Unk_ProcessFromHandle(g_1579d40);
    if (!p) return false;
    auto* block = UNK_AT(void*,p,0x610);
    if (!block) return false;
    auto* ctrl = UNK_AT(void*,UNK_AT(void*,block,8),0x78);
    return ctrl && UNK_VCALL(bool,ctrl,0xc0)(ctrl);
}

void updateDuck(Character* p, Process* horse)
{
    void* anim = sub_07dcc00(p);
    auto* layer = sub_09fa100(anim,0x65ab6922);
    if (sub_0667b60(horse)) {
        if (!layer) {
            layer = (Unk_AnimStateLayer*)sub_09f9540(anim,0x65ab6922,2,127);
            RECON_ASSERT(layer, "pDuckLayer", RIDE_HORSE_FILE, "Update", 0x166);
        }
        sub_09f5120((AnimLayer*)layer, .8f, .4f, 1);
        if (!sub_09fbd50(layer)) {
            Unk_AnimFadeParams fade;
            fade.m_a0 = 0.f;
            fade.m_a4 = fade.m_a8 = .4f;
            fade.m_c8 = 2;
            fade.m_mode = fade.m_c9_2 = fade.m_c9_3 = 0;
            fade.m_hasApRef = fade.m_c9_9 = 0;
            sub_09cd0d0(layer,0xb20b6ed8,&fade);
        }
    } else if (layer) {
        sub_09c6e90((AnimLayer*)layer,1.f,1);
    }
}

float dismountPhase(Unk_14bb070* c)
{
    if (auto* inst = Unk_CurrentInstance(c->m_pOwner)) {
        U32 state = inst->sub_09e2b40();
        if (state == 0x0b378770 || state == 0x08f5a0c5)
            return inst->sub_09e2e50();
    }
    return c->m_138 == 5 ? 1.f : 0.f;
}

float rideClamp(float x, float lo = 0.f, float hi = 1.f)
{
    return x < lo ? lo : x > hi ? hi : x;
}

void rideCamera(Unk_14bb070* c, NdGameObject* horse)
{
    const Unk_CameraConfig* config = &g_158a780;
    auto* camera = sub_028c7d0(0,&config);
    if (!camera) return;
    float phase = dismountPhase(c);
    if (phase > .3f && phase < .5f) {
        if (I32 side = c->vf_b0()) {
            auto rot = horse->m_boundFrame.GetLocatorWs().m_rot;
            auto dir = UnkQ_Rotate(rot.m,_mm_setr_ps(side == -1 ? -1.f : 1.f,0.f,4.f,0.f));
            dir = _mm_blend_ps(dir,_mm_setzero_ps(),10);
            Unk_Vec4 facing = UnkV_NormalizeOr(dir,UnkV_Dot3(dir,dir),_mm_setr_ps(1,0,0,0));
            UNK_AT(float,camera,0x380) = .5f;
            sub_02982a0((Process*)camera,&facing,false,4.5f);
        }
    }
    if (phase > .2f && phase < .6f) {
        U32 id = 0x89335b6e;
        disableRideCommands(&id,1);
    }
}
}

bool sub_04a5c90_result(Character*,bool) __asm__("_Z11sub_04a5c90P9Characterb");
bool Unk_RunNearbySearch(Unk_NearbySearchRequest*);

// @func 0x0004ca0d0
void Unk_14bb070::vf_58()
{
    auto* action = sub_07f4f20(0,false);
    auto* horse = resolveHorse(this);
    GetProcessDeltaTime();
    if (m_164) --m_164;
    auto* data = sub_09fa7b0(sub_07dcc00(m_pOwner));
    m_pOwner->m_boundFrame.GetLocatorWs();
    if (m_138 != 1 && m_138 != 3 && m_138 != 5 && !suppressDuck())
        updateDuck(m_pOwner,horse);
    if (sub_06691a0(horse,0) == m_pOwner) {
        auto* ctrl = UNK_AT(void*,m_pOwner,0x1088);
        bool riding = !UNK_VCALL(bool,ctrl,0xf0)(ctrl) && m_138 == 2;
        sub_0667880(horse,riding ? m_pOwner : nullptr);
    }
    I32 duration = 630;
    float value = 100.f;
    U8 off = 0;
    sub_0bca690(0x36a16446,(float*)(g_15f5110+0x40),&value,100,&duration,1.f);
    sub_0bca420(0x6bd8c7bb,g_15f5110+0x44,&off,100,&duration,1.f);
    if (vf_a0() || vf_a8()) {
        BoundFrame target(horse->m_boundFrame);
        if (vf_a8()) {
            if (I32 side = vf_b0()) {
                float height = sub_066a0a0(horse,side == -1 ? 0x82e223e7 : 0x5a329348);
                float delta = 1.2f * rideClamp(height-.75f,-.2f,.5f);
                delta *= rideClamp((dismountPhase(this)-.7f)/.1f);
                auto rot = horse->m_boundFrame.GetLocatorWs().m_rot;
                auto up = UnkQ_Rotate(rot.m,_mm_setr_ps(0,1,0,0));
                auto pos = target.GetLocatorWs().m_pos;
                target.sub_0a7c000(_mm_sub_ps(pos.m,_mm_mul_ps(up,_mm_set1_ps(delta))));
            }
        }
        SetApRefOnCurrentState(sub_09fad80(sub_07dcc00(m_pOwner)),target);
    }
    auto saveBlend = [this]() {
        auto loc = m_pOwner->m_boundFrame.GetLocatorWs();
        m_180 = loc.m_pos;
        m_190 = loc.m_rot;
        m_1a0 = true;
    };
    if (vf_a0()) {
        saveBlend();
        if ((action->m_state | 1) == 3) {
            rideEvent(0x2d07610a);
            sub_07f4e80(0,true);
            rideAction(this,m_13c,.2f);
            m_138 = 2;
        }
    } else if (vf_a8()) {
        if (m_161) rideCamera(this,horse);
        if ((action->m_state | 1) == 3) m_138 = 5;
    }
    if (!m_1a0 && sub_07e1a90(m_pOwner) == 0xc16536ee) saveBlend();
    if (m_138 == 2 && m_1a0) {
        float dt = UNK_AT(float,UNK_AT(void*,horse,0xb0),0x18);
        m_180.m = _mm_add_ps(m_180.m,_mm_mul_ps(UNK_AT(__m128,horse,0x230),_mm_set1_ps(dt)));
    }
    if (auto* anim = sub_07dcc00(horse)) {
        if (auto* other = sub_09fa7b0(anim)) {
            UNK_AT(float,data,0x32c) = UNK_AT(float,other,0x8c);
            UNK_AT(float,data,0x330) = horse ? rideClamp(.5f-.5f*UNK_AT(float,horse,0x400)) : .5f;
        }
    }
    sub_04cbad0(this);
}

// @func 0x0004cb5e0
bool Unk_14bb070::sub_04cb5e0(I32 mode)
{
    auto* horse = resolveHorse(this);
    auto* control = UNK_AT(void*,m_pOwner,0x10b0);
    UNK_VCALL(void,control,0x98,float)(control,.2f);
    BoundFrame target(horse->m_boundFrame);
    m_13c = 0x4fc20560;
    if (auto* movement = UNK_AT(void*,m_pOwner,0x1088))
        UNK_VCALL(void,movement,0x1a8)(movement);
    if (mode < 0 || mode > 8) return false;
    static const U32 states[] = {
        0xe0396cbc,0x245a35b1,0x03618e01,0x4f6fdd6b,
        0x17e31aa8,0x69d38cbd,0xd594827c,0x2a3f910b
    };
    sub_07f4e80(0,true);
    CreateAction(m_138);
    U32 state = mode ? states[mode-1] : m_13c;
    float fade = mode == 0 ? .4f : mode <= 3 ? .8f : .7f;
    sub_07f4cd0(0,new Unk_CommonAction(new Unk_14b9018,
        mode ? new Unk_14b8d10(state,mode <= 3 ? .7f : .9f) : nullptr,
        new Unk_14b8da8(state,mode ? &target : nullptr,.4f,fade,0.f,false,false)));
    if (mode > 0 && mode <= 3) {
        m_178 = false;
        rideEvent(0x34f62aff);
    }
    m_138 = mode ? 1 : 2;
    return true;
}

// @func 0x0004cbad0
void sub_04cbad0(Unk_14bb070* c)
{
    if (c->m_138 != 2) return;
    U32 requested = c->m_13c;
    auto* p = c->m_pOwner;
    if (auto* horse = resolveHorse(c)) {
        auto* data = sub_09fa7b0(sub_07dcc00(p));
        if (auto* source = sub_0669480(horse)) {
            U32 id = UNK_AT(U32,source,0x14);
            U32 alternate = sub_0be8610(id,"-b",true);
            if (id == requested || alternate == requested)
                UNK_AT(float,data,0x31c) = sub_0667ad0(horse);
        }
        if (data)
            if (auto* anim = sub_07dcc00(horse))
                if (auto* other = sub_09fa7b0(anim))
                    UNK_AT(float,data,0x320) = UNK_AT(float,other,0x98);
    }
    auto current = [p]() { return sub_09fbd50(sub_09fad80(sub_07dcc00(p))); };
    U32 id = current()->sub_09e2b40();
    float phase = current()->sub_09e2e50();
    if (requested == id || ((id == 0xfd987094 || id == 0xc46f294d) && phase < .99f))
        return;
    float fade = 0.f;
    if (!c->m_178 || id != 0x41c84248) {
        c->m_178 = false;
        fade = requested == 0x3c6bb477 || requested == 0x2a20528e ? .2f : .6f;
    }
    c->sub_07f4e80(0,true);
    rideAction(c,requested,fade);
    c->m_178 = false;
}

// @func 0x0004cbf60
void Unk_PlayerRideHorse::Exit()
{
    auto* player = m_pOwner;
    auto* c = Unk_RideHorseCtrl(player);
    sub_04ba5a0((Unk_AimSettings*)(g_15ea780 + size_t(UNK_AT(U32,player,0x27d4))*0x50));
    if (sub_0a7f2c0(player)!=0xbc9990a7 && sub_04af130(player))
        sub_0669710((Process*)sub_04af130(player),nullptr,c->m_144);
    if (c && c->m_138) c->m_138 = 0;
}

// @func 0x0004cbff0
void Unk_PlayerRideHorse::Update()
{
    auto* p = static_cast<Character*>(m_pOwner);
    auto horse = [p]() { return (Process*)sub_04af130(p); };
    if (!horse()) {
        sub_04b1590(p);
        sub_054ca70(this);
        return;
    }
    auto* c = Unk_RideHorseCtrl(p);
    UNK_AT(Unk_14b8110,p,0x1e30).sub_04838f0();
    c->vf_58();
    UNK_AT(float,p,0x1070) = _mm_cvtss_f32(_mm_shuffle_ps(
        p->m_boundFrame.GetLocatorWs().m_pos.m,_mm_setzero_ps(),1));
    if (sub_04ad700(p)) {
        UNK_VCALL(void,p,0xa90)(p);
        sub_054ca70(this);
        return;
    }

    U32 disabled[] = {0x8bb01e6f,0x2ac6eb47,0x09de40d4,0xdefdec3a};
    disableRideCommands(disabled,4);
    sub_07bec40(p,20);
    UNK_AT(U16,p,0x1018) = 0x400;
    auto movement = [p](){ return UNK_AT(void*,p,0x1088); };
    if (sub_04a5c90_result(p,true) || UNK_VCALL(bool,movement(),0x260,bool)(movement(),true)) {
        if (UNK_VCALL(bool,movement(),0xe8)(movement()))
            UNK_VCALL(void,movement(),0x298,bool)(movement(),true);
        c->m_138 = 2;
    }
    auto command = [p](U32 id) {
        return sub_07be4e0(&UNK_AT(Unk_PlayerJoypad,p,0x1cb0),id,false);
    };
    if (command(0x286e909e) && c->vf_90()) {
        if (command(0xa589d1e5)) sub_04cc510(c);
        sub_0669fd0(horse());
    }
    void* camera = g_158ad80;
    uint64_t param = 0;
    sub_028c780(UNK_AT(U32,p,0x27d4),&camera,0,&param,nullptr);
    Unk_NearbySearchRequest search = {};
    search.m_00 = UNK_AT(U32,p,0x27d4);
    auto loc = p->m_boundFrame.GetLocatorWs();
    search.m_08 = &loc;
    search.m_28 = 1.f;
    search.m_10 = command(0x42f684d3);
    search.m_12 = command(0xcace5954);
    search.m_11 = command(0xf942d520);
    search.m_30 = 1;
    if ((!Unk_RunNearbySearch(&search) && !sub_0667b60(horse()) && command(0x409c2eb6)) || c->m_160)
        sub_04cc7b0(c);
    if (!c->vf_68()) return;
    rideEvent(0x6d52313a);
    sub_04b1590(p);
    sub_054ca70(this);
}

// @func 0x0004cc510
void sub_04cc510(Unk_14bb070* c)
{
    U32 id = sub_07e1a90(c->m_pOwner);
    if (id == 0xc46f294d || id == 0xfd987094) return;
    if (auto* horse = resolveHorse(c))
        if (UNK_AT(I32,horse,0x3e8) < 3) return;
    I32 now = UNK_AT(I32,sub_0a74fc0(),0x10);
    if (now < c->m_1b0 || c->vf_a8()) return;
    rideAction(c,0xc46f294d,.2f);
    if (auto* horse = resolveHorse(c)) {
        if (!sub_0669ef0(horse)) {
            if (auto* control = UNK_AT(U8*,c->m_pOwner,0x1080)) {
                auto* sink = control+0x128;
                UNK_VCALL(void,sink,0xb0,U32,I32,I64,I32)(sink,0x94200ddd,0,-1,0);
            }
        }
        alignas(Unk_SfxSpawnInfo) U8 storage[sizeof(Unk_SfxSpawnInfo)];
        auto& info = *(Unk_SfxSpawnInfo*)storage;
        sub_0702e10(&info,0xc0184770,{horse->m_pHandle,horse->field_8c},0,0x8584667c,3);
        sub_0a80bb0(&info,nullptr);
    }
    c->m_1b0 = now + 600;
}

// @func 0x0004cc7b0
void sub_04cc7b0(Unk_14bb070* c)
{
    if (!c->vf_90() && !c->m_160) return;
    if (sub_066a090(resolveHorse(c)) > 4.f) return;
    U32 id = sub_06685a0(resolveHorse(c)) == 0x82e223e7 ? 0x08f5a0c5 : 0x0b378770;
    c->sub_07f4e80(0,true);
    c->CreateAction(3);
    c->sub_07f4cd0(0,new Unk_CommonAction(new Unk_14b9018,new Unk_14b8ce8(id),
        new Unk_14b8da8(id,nullptr,.4f,.4f,0.f,false,false)));
    if (auto* layer = sub_09fa100(sub_07dcc00(c->m_pOwner),0x65ab6922))
        sub_09c6e90((AnimLayer*)layer,2.5f,1);
    auto* layer = sub_09fad80(sub_07dcc00(c->m_pOwner));
    SetApRefOnCurrentState(layer,resolveHorse(c)->m_boundFrame);
    c->m_138 = 3;
    c->m_160 = false;
    c->m_161 = true;
}
