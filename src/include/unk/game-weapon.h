// Shared provisional declarations for the game weapon processes (t1ps4/src/game/weapon/:
// process-weapon-base.cpp TU 684, processweapon.cpp TU 662).  NOT an original header.
// Owner: o55-ghud-2 (created for the callers in src/unsorted/tu_0377.cpp).  Others may append; do
// not reorder.
//
// Evidence tags: [V] read/written as described (address given), [N] name from image text, [I] inferred.
#ifndef UNK_GAME_WEAPON_H
#define UNK_GAME_WEAPON_H

#include <stdint.h>

#include "unk/process.h"   // Process, U8..U64
#include "unk/render.h"    // Unk_Vec4f

extern const U8 g_115ae20;   // .rodata 0xff "no attach slot" (also declared in game-object.h)

// Spawn data handed to sub_06be8f0, which stores its address as the spawn info's user data
// (+0x28 of the Unk_ProcessSpawnInfo it builds) and reads +0x50 and +0x78 itself [V 0x6be913,
// 0x6be9ae].  Field offsets are the ones tu_0377.cpp writes (0x30379b..0x30384e); the field
// widths inside 0x50..0x8c are [I] (the image writes them with merged, partly overlapping
// stores).  Roles UNRESOLVED.  Size 0xc0.
struct Unk_WeaponSpawnData
{
    Unk_Vec4f m_00;     // +0x00 [V] 0
    Unk_Vec4f m_10;     // +0x10 [V] {0,0,0,1}
    Unk_Vec4f m_20;     // +0x20 [V] 0
    Unk_Vec4f m_30;     // +0x30 [V] {0,0,0,1}
    U64       m_40;     // +0x40 [V] 0
    U32       m_48;     // +0x48 [V] 0
    U32       pad_4c;
    U64       m_50;     // +0x50 [V] 0 (read by sub_06be8f0 as a dword)
    U32       m_58;     // +0x58 [V] 0
    U32       m_5c;     // +0x5c [V] string id [I]
    U8        m_60;     // +0x60 [V] 0  (0x60..0x63 written as single bytes [V 0x254c71,
    U8        m_61;     // +0x61 [V] 0   0x41e3aa]; widths [I])
    U8        m_62;     // +0x62 [V] 0
    U8        m_63;     // +0x63 [V] 0
    U8        m_64;     // +0x64 [V] 0
    U8        m_65;     // +0x65 [V] attach slot, g_115ae20 (0xff) [I]
    U8        pad_66[2];
    U64       m_68;     // +0x68 [V] 0
    U32       m_70;     // +0x70 [V] 0
    U8        m_74;     // +0x74 [V] 0
    U8        pad_75[3];
    U32       m_78;     // +0x78 [V] weapon id [I] (read by sub_06be8f0, looked up by sub_0bbdbf0)
    I32       m_7c;     // +0x7c [V] -1
    U64       m_80;     // +0x80 [V] 0
    U8        m_88;     // +0x88 [V] 0  (byte store at +0x8a [V 0x254c75]; 0x80..0x8c cleared
    U8        m_89;     // +0x89 [V] 0   by two overlapping qword stores [V 0x6bf659]; widths [I])
    U8        m_8a;     // +0x8a [V] 0
    U8        m_8b;     // +0x8b [V] 0
    U8        m_8c;     // +0x8c [V] 0
    U8        pad_8d[3];
    Unk_Vec4f m_90;     // +0x90 [V] 0
    U16       m_a0;     // +0xa0 [V] 0
    U8        m_a2;     // +0xa2 [V] 0xff
    U8        pad_a3;
    U32       m_a4[4];  // +0xa4 [V] {0xffffffff, 0xffffffff, 0, 0}
    U8        m_b4;     // +0xb4 [V] 0
    U8        pad_b5[0xb];  // size 0xc0 [V 0x6bf5c0: the heap copy is allocated with 0xc0 bytes]

    // INFERRED inline default constructor: every image user builds the object with the same
    // store sequence (g_115ae20 byte read, +0x7c = -1, {0,0,0,1} at +0x10/+0x30, +0xa4 =
    // {-1,-1,0,0}) before its own field writes [V 0x254bc8, 0x885b1].
    Unk_WeaponSpawnData()
    {
        const Unk_Vec4f zero = {};
        const Unk_Vec4f identity = {{0.0f, 0.0f, 0.0f, 1.0f}};
        m_00 = zero;
        m_10 = identity;
        m_20 = zero;
        m_30 = identity;
        m_40 = 0;
        m_48 = 0;
        m_50 = 0;
        m_58 = 0;
        m_5c = 0;
        m_60 = 0;
        m_61 = 0;
        m_62 = 0;
        m_63 = 0;
        m_64 = 0;
        m_65 = g_115ae20;
        m_68 = 0;
        m_70 = 0;
        m_74 = 0;
        m_78 = 0;
        m_7c = -1;
        m_80 = 0;
        m_88 = 0;
        m_89 = 0;
        m_8a = 0;
        m_8b = 0;
        m_8c = 0;
        m_90 = zero;
        m_a0 = 0;
        m_a2 = 0xff;
        m_a4[0] = 0xffffffff;
        m_a4[1] = 0xffffffff;
        m_a4[2] = 0;
        m_a4[3] = 0;
        m_b4 = 0;
    }
};

// process-weapon-base.cpp (TU 684)
Process* sub_06be8f0(Unk_WeaponSpawnData* pData);   // 0x6be8f0 spawn a weapon process (SpawnProcess result) [V]
void     sub_06c2310(Process* pWeapon, U8 v);         // 0x6c2310 byte +0x712 = v unless v == 0xff [V]

// processweapon.cpp (TU 662)
void     sub_067d220(Process* pWeapon);               // 0x67d220 UNRESOLVED (reads +0x712, LookupPointerOrDefault)

// process-mine.cpp (TU 675) and melee-weapon.cpp (TU 686), not reconstructed; appended by
// o55-gmisc-3 for serial-save-data.cpp (TU 688).  Class names [N type records: ProcessMine
// vt 0x14d0560 size 0xf60, MeleeWeapon vt 0x14d5db8 size 0x880]; free-function form until the
// classes are declared.  Prototypes from the TU 688 call sites [V 0x6d07bf..0x6d07f4,
// 0x6d0b0a..0x6d0b2d]; roles [I].
class ProcessMine;
class MeleeWeapon;
ProcessMine* sub_06a1fb0(Process* p);                         // checked downcast (type record g_160fad0)
bool         sub_06a2550(ProcessMine* p, bool b);              // write the serial-save record (TU 688 passes false)
void         sub_06a29d0(StringId32 levelId, const U8* pData);   // restore from a record (asserts pData)
MeleeWeapon* sub_06c93e0(Process* p);                         // checked downcast (type record g_16106d0)
bool         sub_06ca1c0(MeleeWeapon* p, bool b);              // write the serial-save record
void         sub_06cb7a0(StringId32 levelId, const U8* pData);   // restore from a record (asserts pData)

// ---------------------------------------------------------------------------
// dropped-weapon-limiter.cpp (TU 664).  Appended by o55-weap-1.
// Keeps at most kMaxDroppedWeapons (32) handles of dropped weapon processes; adding the 33rd
// kills the oldest.  Member names from the asserts ('m_numWeapons', 'kMaxDroppedWeapons')
// [N]; class name UNRESOLVED (no type record; the file name suggests DroppedWeaponLimiter).
// One instance, g_160e7d0 (constructed by the static initialiser 0x6882e0).  [V]
// ---------------------------------------------------------------------------
struct Unk_687ab0
{
    enum { kMaxDroppedWeapons = 32 };                    // [N assert text] [V 0x687e8b]
    Unk_ProcessHandle m_weapons[kMaxDroppedWeapons];     // +0x000 [V] oldest first
    U32               m_numWeapons;                      // +0x200 [N 'm_numWeapons']

    Unk_687ab0();                                        // 0x687ab0
    void RemoveWeapon(U32 index);                        // 0x687d30 [N assert function name]
    I32  sub_0687ed0(Unk_ProcessHandle h) const;         // 0x687ed0 index of h, -1 when absent
    void sub_0687f10();                                  // 0x687f10 drop dead handles
    void sub_0687f80(Unk_ProcessHandle h);               // 0x687f80 drop dead handles, then remove h
    void AddWeapon(Unk_ProcessHandle h);                 // 0x688050 [N assert function name]
};
extern Unk_687ab0 g_160e7d0;

// ---- render-74: process-weapon-base.cpp (TU 684) 0x6bf0a0, not reconstructed: looks id up through
// sub_0bbdbf0 in the table g_1610348 and returns the found record's +0x78 pointer, or NULL [V].
void* sub_06bf0a0(uint32_t id);
// ---- end render-74 ----

// ---- render-72: process-weapon-base.cpp (TU 684) 0x6c49b0, not reconstructed: tail-calls
// 0x6c48a0(p +0x6e4, p +0x700, b), which returns a 32-bit word (eax = r12d) [V].  Called by TU 617.
uint32_t sub_06c49b0(void* pWeapon, bool b);
// ---- end render-72 ----

// ---- render-81: callees of TU 611 0x618f30 (src/unsorted/tu_0611.cpp), not reconstructed ----
// melee-weapon.cpp (TU 686): 0x6c93a0 is the same checked downcast as sub_06c93e0 (type record
// g_16106d0) [V]; 0x6c97c0 returns *(u32*)sub_06c10b0(p); 0x6c97d0 returns 0 when u16 +0x710 is 0,
// else +0x86c plus sub_06c10b0(p) +4 [V].  MeleeWeapon slots +0x740 / +0x748 (0x6cba70 / 0x6cba80)
// return u32 +0x864 / +0x868 [V vtable 0x14d5dc8].
MeleeWeapon* sub_06c93a0(Process* p);       // 0x6c93a0
uint32_t     sub_06c97c0(MeleeWeapon* p);   // 0x6c97c0
int32_t      sub_06c97d0(MeleeWeapon* p);   // 0x6c97d0
// weapon-pickup.cpp (TU 660) 0x6755c0: checked downcast (type record g_160e138) [V].
Process*     sub_06755c0(Process* p);       // 0x6755c0
// process-weapon-base.cpp (TU 684) 0x6bf2a0: sub_06bee50(id), then sub_0bc4820(that, id), and
// returns the found record's +8 pointer or NULL [V].
void*        sub_06bf2a0(uint32_t id);      // 0x6bf2a0
// ---- end render-81 ----

// ===========================================================================
// ---- play-4: projectile-process.cpp (TU 661), projectile-throwable.cpp (TU 682) and
// the sizes of projectile-grenade.cpp (TU 676, not reconstructed) ----
// The process side of the thrown / flying projectiles.  Class names [N]: type records in the static
// initialisers 0x67b370, 0x6be3c0, 0x6ab7f0.  Data members start at +0x3e0 (behind
// NdDrawableObject).  Objects are allocated with sizes 0xd00, 0xde0, 0xfc0, 0xfe0 and 0x1580 while
// the members of the bases end at 0xcf0, 0xcf0 ..: 32-byte class alignment [I].
// ===========================================================================
#include "unk/game-object.h"   // NdDrawableObject, Unk_ParticleRef, Unk_ProcessStateObj
#include "unk/sce-net.h"       // Unk_NetSimpleSnapshot
#include "unk/ndphys.h"        // Unk_CastJob (sphere job)

// 16 bytes, copied whole from the spawn data (+0x178) to the projectile (+0x654).  Only zeroed and
// copied here [V 0x676ea5, 0x676df5]; roles UNRESOLVED.
struct Unk_ProjectileTag
{
    U32 m_00, m_04;   // +0x00 [V] 0
    U16 m_08;         // +0x08 [V] 0
    U8  m_0a;         // +0x0a [V] 0
    U8  pad_0b;
    U32 m_0c;         // +0x0c [V] 0
    Unk_ProjectileTag() : m_00(0), m_04(0), m_08(0), m_0a(0), m_0c(0) {}
};

// Spawn data of a projectile (Unk_ProcessSpawnInfo::field_28), built by EmitProjectileProcess.
// 'm_velocity' [N assert 'IsFinite(info.m_velocity)'].  [V 0x67ac70..0x67ade4, 0x676e8b..0x6772b0]
struct Unk_ProjectileSpawn
{
    U8                m_00;            // +0x000 [V] 0
    U8                pad_01[0xf];
    BoundFrame        m_frame;         // +0x010 [V] spawn frame
    Unk_Vec4          m_velocity;      // +0x070 [N]
    Unk_ProcessHandle m_hOwner;        // +0x080 [V] emitting process
    U8                m_90;            // +0x090 [V] grenade Init
    U8                m_91;            // +0x091 [V] grenade Init
    U8                m_92;            // +0x092 [V] random roll of a non-player grenade (0x67aee2)
    U8                m_93;            // +0x093 [V] grenade Init
    U8                m_94;
    U8                m_95;            // +0x095 [V] -> projectile +0x4c4 (network-driven movement)
    U8                m_96;            // +0x096 [V] -> projectile +0x4c5
    U8                m_97;
    U8                m_98;            // +0x098 [V] m_targetFrame is set; -> projectile +0x4c6
    U8                pad_99[7];
    BoundFrame        m_targetFrame;   // +0x0a0 [V] -> projectile +0x4e0
    U32               m_100;           // +0x100 [V] 0
    U32               m_104;           // +0x104 [V] 0
    float             m_108;           // +0x108 [V] -> projectile +0x540
    U32               m_10c;           // +0x10c [V] 0
    BoundFrame        m_homingFrame;   // +0x110 [V] -> grenade m_homingTarget
    U32               m_settingsId;    // +0x170 [V] -> m_bulletSettingsId
    U32               m_174;           // +0x174 [V] -> projectile +0x650 (weapon id [I])
    Unk_ProjectileTag m_178;           // +0x178 [V]
    U32               m_188;           // +0x188 [V] 0
    U32               m_18c;           // +0x18c [V] 0
    U32               m_190;           // +0x190 [V] 0
    U8                pad_194[0xc];

    // Inlined in EmitProjectileProcess [V 0x67ac66..0x67acf9].  m_94, m_97 belong to the 8-byte clear
    // of +0x90; the padding is left as it is.
    Unk_ProjectileSpawn()
        : m_00(0), m_frame(Unk_Vec4(_mm_setzero_ps()), Unk_Binding()), m_velocity(_mm_setzero_ps()),
          m_90(0), m_91(0), m_92(0), m_93(0), m_94(0), m_95(0), m_96(0), m_97(0), m_98(0),
          m_100(0), m_104(0), m_108(0.0f), m_10c(0), m_settingsId(0), m_174(0), m_188(0), m_18c(0), m_190(0)
    {
        m_hOwner.m_pRec = NULL;
        m_hOwner.m_id = 0;
    }
};
static_assert(offsetof(Unk_ProjectileSpawn, m_homingFrame) == 0x110, "Unk_ProjectileSpawn");
static_assert(sizeof(Unk_ProjectileSpawn) == 0x1a0, "Unk_ProjectileSpawn");

// The settings record of a projectile, LookupPointer(m_bulletSettingsId).  Type name UNRESOLVED
// ('pBulletSettings' [N variable]).  Roles [I] from the uses; ids of 0 mean none.
struct Unk_BulletSettings
{
    U8    pad_00[0xc];
    float m_0c;             // +0x0c [V] grenade beep
    float m_10;             // +0x10 [V] grenade beep
    U8    pad_14[4];
    U32   m_18;             // +0x18 [V] particle of the probe-2 crossing (0x679720)
    U32   m_1c;             // +0x1c [V] sound of the probe-2 crossing
    U8    pad_20[0xc];
    U32   m_2c;             // +0x2c [V] sound that follows the projectile (Init)
    U8    m_30;
    U8    m_31;             // +0x31 [V] throwable: impact event without explosion (0x6bc546)
    U8    pad_32[0x64 - 0x32];
    U8    m_64;             // +0x64 [V] has an explosion
    U8    m_65;             // +0x65 [V] throwable: explode on impact (0x6bc63c)
    U8    m_66;             // +0x66 [V] throwable (0x6bd575)
    U8    m_67;             // +0x67 [V] throwable (0x6bd581)
    U32   m_68;             // +0x68 [V] explosion id, owner friendly to faction sub_0062a50()
    U32   m_6c;             // +0x6c [V] explosion id, net game, owner a (net) player
    U32   m_70;             // +0x70 [V] explosion id, otherwise
    U8    pad_74[4];
    U32   m_78;             // +0x78 [V] trail effect
    U32   m_7c;             // +0x7c [V] trail effect, far camera [I] (0x677865)
    U32   pad_80;
    U32   m_84;             // +0x84 [V] trail effect, owner is the player
    U8    pad_88[0x94 - 0x88];
    U8    m_94;             // +0x94 [V] flash effect on explosion (throwable 0x6bde4b)
    U8    pad_95[3];
    U32   m_98;             // +0x98 [V] its effect ids
    U32   m_9c;             // +0x9c [V]
    float m_a0;             // +0xa0 [V] throwable: lifetime in seconds
    float m_a4;             // +0xa4 [V] throwable
    U8    pad_a8[4];
    float m_ac;             // +0xac [V] throwable: fuse time after the first impact
    U8    pad_b0[0xbc - 0xb0];
    U8    m_bc;             // +0xbc [V] throwable: keep the body after the impact
    U8    pad_bd[0xd8 - 0xbd];
    U32   m_d8;             // +0xd8 [V] returned by vf_260 (level id [I])
    U8    m_dc;
    U8    m_dd;             // +0xdd [V] attach the m_2c sound to joint 'root'
    U8    pad_de[0xf8 - 0xde];
    float m_f8;             // +0xf8 [V] grenade beep
};
static_assert(offsetof(Unk_BulletSettings, m_d8) == 0xd8, "Unk_BulletSettings");
static_assert(offsetof(Unk_BulletSettings, m_f8) == 0xf8, "Unk_BulletSettings");

// Sphere cast job as a member (0xd0 bytes): constructor sub_0936f00, destructor sub_0927c10
// [V 0x676ddb, 0x67b25e].  INFERRED helper over the free functions of unk/ndphys.h.
struct Unk_SphereCastJob
{
    alignas(8) U8 m_data[0xd0];
    Unk_SphereCastJob()  { sub_0936f00((Unk_CastJob*)m_data); }
    ~Unk_SphereCastJob() { sub_0927c10((Unk_CastJob*)m_data); }
    Unk_CastJob* Get()   { return (Unk_CastJob*)m_data; }
};

// ProjectileProcess: vtable 0x14cc248 (215 slots), type record g_160e510, parent NdDrawableObject.
// Names UpdateMovement, ResolveSphereCollision, DetectAndResolveSphereCollision,
// GetExplosionSettingsId and the limit-list functions are assert function names [N].
class alignas(32) ProjectileProcess : public NdDrawableObject
{
public:
    ProjectileProcess();                                         // 0x676d20
    virtual ~ProjectileProcess();                                // +0x000 0x67b240, +0x008 D0 0x67b280
    virtual void vf_58();                                        // +0x058 0x67abc0 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x676e50 Init [N]
    virtual I32  vf_68(Unk_ProcessSpawnInfo* pInfo);             // +0x068 0x677360
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x677500
    virtual void vf_158();                                       // +0x158 0x677880
    virtual U32  vf_260();                                       // +0x260 0x67a290
    // --- slots introduced by ProjectileProcess ---
    virtual void vf_658();                                       // +0x658 0x67ac10 go to NetMove
    virtual void UpdateMovement(float dt);                       // +0x660 0x679920 [N]
    virtual void vf_668();                                       // +0x668 0x679f70 network-driven movement
    virtual void vf_670(const Unk_Vec4* pStart, const Unk_Vec4* pPos, const Unk_Vec4* pNormal,
                        RigidBody* pBody);                       // +0x670 0x67b2c0 hit notification (empty)
    virtual void vf_678(const Unk_Vec4& pos);                    // +0x678 0x679720 probe-2 crossing effects
    virtual Unk_Vec4 ResolveSphereCollision(Unk_Vec4 pos, Unk_Vec4 normal, RigidBody* pBody,
                                            float bounce);       // +0x680 0x677980 [N]
    virtual void vf_688(Unk_Vec4 pos);                           // +0x688 0x6792a0 start the first probes
    virtual void DetectAndResolveSphereCollision(Unk_Vec4* pNewPos, Unk_Vec4* pOldPos);  // +0x690 0x677e80 [N]
    virtual void vf_698(RigidBody* pBody, U64 a2);               // +0x698 0x677d40 come to rest on a body
    virtual Unk_Vec4 vf_6a0(float dt);                           // +0x6a0 0x67a2b0 acceleration
    virtual bool vf_6a8(RigidBody* pBody);                       // +0x6a8 0x67b2d0 stick to a probe-1 hit (false)
    virtual void vf_6b0();                                       // +0x6b0 0x677650 start the trail effect

    void     sub_06772f0(Process* pOwner);                       // 0x6772f0 set the owner
    const Unk_BulletSettings* sub_0677350();                     // 0x677350 LookupPointer(m_bulletSettingsId)
    Unk_Vec4 sub_0677440();                                      // 0x677440 world position of the m_700 offset
    U32      sub_0677790();                                      // 0x677790 trail effect id
    float    sub_0677e50(const Unk_Vec4* pNormal, U64 surface);  // 0x677e50 bounce factor (this, pNormal unused)
    bool     sub_0679800();                                      // 0x679800 kill when out of the world
    Unk_Vec4 sub_06798b0(Unk_Vec4 rot);                          // 0x6798b0 m_700 rotated
    Unk_ProcessFrames sub_067a0b0();                             // 0x67a0b0 clock frames since spawn (sret)
    U32      GetExplosionSettingsId();                           // 0x67a0e0 [N]
    const void* sub_067a270();                                   // 0x67a270 LookupPointer of it, or NULL
    void     AddToProjectileLimit();                             // 0x67a2d0 [N]
    U32      FindFreeProjectileLimitSlot();                      // 0x67a360 [N]
    void     RemoveFromProjectileLimit();                        // 0x67a6a0 [N]

    class Active;    // [N] state record g_160e5a0
    class NetMove;   // [N] state record g_160e5c0

    Unk_ProcessHandle m_hOwner;            // +0x3e0 [V] emitting process
    I32               m_ownerPlayer;       // +0x3f0 [V] player +0x27d4 when the owner is a player, else -1
    Unk_ProcessHandle m_3f8;               // +0x3f8 [V] process of the last body bounced off
    BoundFrame        m_spawnFrame;        // +0x410 [V]
    Unk_Vec4          m_velocity;          // +0x470 [N 'IsFinite(m_velocity)']
    I32               m_480;               // +0x480 [V] clock frame at spawn
    float             m_484;               // +0x484 [V] sphere radius (0.05)
    float             m_488;               // +0x488 [V] largest impact speed of the last update
    RigidBodyHandle   m_490;               // +0x490 [V] body hit
    Unk_ProcessHandle m_4a0;               // +0x4a0 [V] process hit
    Unk_Vec4          m_4b0;               // +0x4b0 [V] initial velocity
    U8                m_4c0;               // +0x4c0 [V] collided in the last update
    U8                m_4c1;               // +0x4c1 [V] has collided
    U8                m_4c2;               // +0x4c2 [V] at rest
    U8                m_4c3;               // +0x4c3 [V] never come to rest
    U8                m_4c4;               // +0x4c4 [V] spawn +0x95
    U8                m_4c5;               // +0x4c5 [V] spawn +0x96
    U8                m_4c6;               // +0x4c6 [V] spawn +0x98
    U8                m_4c7;               // +0x4c7 [V] probe-2 crossing handled
    U32               m_limitListIndex;    // +0x4c8 [N] slot in g_hLimitedProjectile, -1 none
    float             m_4cc;               // +0x4cc [V] gravity (9.8)
    Unk_ProcessHandle m_4d0;               // +0x4d0 [V] process killed with the projectile
    BoundFrame        m_4e0;               // +0x4e0 [V] spawn +0xa0
    float             m_540;               // +0x540 [V] distance still to travel without collision
    U32               m_bulletSettingsId;  // +0x544 [N]
    U64               m_548;               // +0x548 [V] surface bits of the hit
    Unk_Vec4          m_550;               // +0x550 [V] normal of the hit
    float             m_560;               // +0x560 [V] initial speed
    U8                pad_564[0xc];
    Unk_SphereCastJob m_570;               // +0x570 [V]
    Unk_Vec4          m_640;               // +0x640 [V] contact point
    U32               m_650;               // +0x650 [V] spawn +0x174 (weapon id [I])
    Unk_ProjectileTag m_654;               // +0x654 [V]
    U8                pad_664[0xc];
    Unk_Vec4          m_670;               // +0x670 [V] point of the probe-2 crossing
    Unk_ParticleRef   m_680;               // +0x680 [V] trail effect
    Unk_ProcessHandle m_690;               // +0x690 [V] sound process
    BoundFrame        m_6a0;               // +0x6a0 [V] frame of the trail effect
    Unk_Vec4          m_700;               // +0x700 [V] sphere centre in the object's frame
    U32               m_710;               // +0x710 [V] spawn +0x188
    U32               m_714;               // +0x714 [V] spawn +0x18c
    U32               m_718;               // +0x718 [V] spawn +0x190
    U32               pad_71c;
    U64               m_720;               // +0x720 [V] collision mask of probe 0 (0x17dafa)
    U64               m_728;               // +0x728 [V] second mask of probes 0 and 1 (0x200)
    Unk_NetSimpleSnapshot m_snapshot;      // +0x730 [V] network position history
};
static_assert(offsetof(ProjectileProcess, m_hOwner) == 0x3e0, "ProjectileProcess");
static_assert(offsetof(ProjectileProcess, m_snapshot) == 0x730, "ProjectileProcess");
static_assert(sizeof(ProjectileProcess) == 0xd00, "ProjectileProcess");

extern U32             g_160e1e8;        // [V] zeroed by the static initialiser only
extern Unk_ProcessHandle g_160e1f0[0x30];  // 'g_hLimitedProjectile' [N assert text]
extern bool            g_160e4f1;        // [V] debug flag (never written in the image)
extern Unk_StateRecord g_160e5a0;        // ProjectileProcess "Active"
extern Unk_StateRecord g_160e5c0;        // ProjectileProcess "NetMove"
extern float           g_15203c8;        // .data 0.4: radius of probe 1

U32                GetProjectileLimitCount();          // 0x67a730 [N] number of live limited projectiles
ProjectileProcess* GetLimitedProjectile(U32 index);    // 0x67a850 [N] index-th live one, or NULL
// Spawn a projectile process of a type (string id) at a locator, bound like the owner.
Process* EmitProjectileProcess(StringId32 type, NdGameObject* pOwner, const Locator* pLoc, const Unk_Vec4* pVelocity,
                               U32 settingsId, U32 a6, const BoundFrame* pTargetFrame);   // 0x67ac20 [N]
// The same with the launch velocity that reaches pTarget (sub_06b9670).
Process* sub_067afe0(StringId32 type, NdGameObject* pOwner, const Locator* pLoc, const Unk_Vec4* pTarget,
                     const Unk_Vec4* pAccel, U32 settingsId, U32 a7, float speed);        // 0x67afe0
Process* sub_067b050(NdGameObject* pOwner, U32 settingsId, const Locator* pLoc, const Unk_Vec4* pVelocity);   // 0x67b050 one grenade
// count grenades fanned around the launch direction, spacingDeg apart.
void sub_067b080(NdGameObject* pOwner, U32 settingsId, const Locator* pLoc, const Unk_Vec4* pTarget,
                 const Unk_Vec4* pAccel, U32 count, bool passTarget, float speed, float spacingDeg);   // 0x67b080
// projectile-base.cpp (TU 681, play-3) 0x6b9670: launch velocity from `from` to *pTarget (sret).  [V abi]
Unk_Vec4 sub_06b9670(Unk_Vec4 from, const Unk_Vec4* pTarget, const Unk_Vec4* pAccel, float speed);

// ProjectileThrowable: vtable 0x14d3880 (217 slots), type record g_1610218, parent ProjectileProcess.
class ProjectileThrowable : public ProjectileProcess
{
public:
    ProjectileThrowable();                                       // 0x6ba9c0
    virtual ~ProjectileThrowable();                              // +0x000 0x6be340, +0x008 D0 0x6be380
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x6baa60
    virtual void vf_158();                                       // +0x158 0x6bc310
    virtual void UpdateMovement(float dt);                       // +0x660 0x6bb710
    virtual void vf_670(const Unk_Vec4* pStart, const Unk_Vec4* pPos, const Unk_Vec4* pNormal,
                        RigidBody* pBody);                       // +0x670 0x6bc380
    // --- slots introduced by ProjectileThrowable ---
    virtual void vf_6b8(Unk_Vec4 velocity, U32 a2, float age);   // +0x6b8 0x6bb0e0 launch (a2 not read)
    virtual void vf_6c0();                                       // +0x6c0 0x6bde20 explode and die

    // 0x6ba820 turn *pVelocity into the launch velocity that reaches *pTo from *pFrom with the same
    // slope.  Member [I]: the first argument is not read and nothing calls it (inlined in UpdateMovement).
    void sub_06ba820(const Unk_Vec4* pFrom, const Unk_Vec4* pTo, Unk_Vec4* pVelocity);
    void sub_06bac70();                                          // 0x6bac70 follow the physics body
    void sub_06bb540(const Unk_Vec4* pPos, const Unk_Vec4* pNormal, U64 surface, void* pCollidable);   // 0x6bb540 forced hit
    void sub_06bb6b0(Process* pTarget, U32 jointId, const I32* pTime, const Unk_Vec4* pOffset);        // 0x6bb6b0 set the target
    void sub_06bc370();                                          // 0x6bc370 kill without the net event

    U8                m_cf0;      // +0xcf0 [V] launched
    U8                m_cf1;      // +0xcf1 [V] 1 until the first flight update
    U8                m_cf2;      // +0xcf2 [V] target already notified
    U8                m_cf3;      // +0xcf3 [V] no net event when killed
    U8                pad_cf4[0xc];
    Unk_Vec4          m_d00;      // +0xd00 [V] aim offset in the target's frame
    float             m_d10;      // +0xd10 [V] 0.05 roll per metre [I]
    float             m_d14;      // +0xd14 [V] random 0.4..0.7, likewise for the other axis
    U8                pad_d18[8];
    Unk_Vec4          m_d20;      // +0xd20 [V] velocity before the last update
    Unk_Vec4          m_d30;      // +0xd30 [V] launch velocity
    Unk_ProcessHandle m_d40;      // +0xd40 [V] target process
    U32               m_d50;      // +0xd50 [V] target attach point id
    I32               m_d54;      // +0xd54 [V] clock ticks left until the target is hit
    I32               m_d58;      // +0xd58 [V] clock frame of the last impact
    U32               pad_d5c;
    Unk_Vec4          m_d60;      // +0xd60 [V] impact position
    Unk_Vec4          m_d70;      // +0xd70 [V] impact normal
    Unk_Vec4          m_d80;      // +0xd80 [V] velocity before the impact
    Unk_Vec4          m_d90;      // +0xd90 [V] velocity after the impact
    Unk_Vec4          m_da0;      // +0xda0 [V] 0
    Unk_Vec4          m_db0;      // +0xdb0 [V] contact point of the body
    U8                m_dc0;      // +0xdc0 [V] resting on a floor (body normal y > 0.707)
    U8                pad_dc1[0xf];
};
static_assert(offsetof(ProjectileThrowable, m_cf0) == 0xcf0, "ProjectileThrowable");
static_assert(offsetof(ProjectileThrowable, m_dc0) == 0xdc0, "ProjectileThrowable");
static_assert(sizeof(ProjectileThrowable) == 0xde0, "ProjectileThrowable");
extern Unk_TypeRecord g_1610218;   // type record "ProjectileThrowable"
extern U32  g_1610200, g_1610204, g_1610208, g_161020c;   // [V] 0, 0x96, 0x12c, 0x12c (no reader in TU 682)
extern bool g_1610210;                                     // [V] debug flag (never written in the image)
ProjectileThrowable*       sub_06be2c0(Process* p);        // 0x6be2c0 checked downcast (NULL if another type)
const ProjectileThrowable* sub_06be300(const Process* p);  // 0x6be300 the same code [I const]
// ---- end play-4 ----

// ---- play-9 (player-fire.cpp, player-targeting.cpp, grenade-magnet.cpp, tu_0497/0498.cpp) ----
// process-weapon-base.cpp (TU 684), not reconstructed: queries of the weapon's records (id at
// +0x6e4).  [V disassembly of each]
void* sub_06c0f40(void* pWeapon);   // 0x6c0f40 +0x78 of the definition record (NULL without); its +0x120 is a DC id
void* sub_06c1070(void* pWeapon);   // 0x6c1070 first pointer of the settings entry (NULL without)
bool  sub_06c1310(void* pWeapon);   // 0x6c1310 definition +0x0c == 3
bool  sub_06c13d0(void* pWeapon);   // 0x6c13d0 definition +0x78 != NULL
bool  sub_06c1730(void* pWeapon);   // 0x6c1730 *(I32*)(definition +0x78) > 0
bool  sub_06c17c0(void* pWeapon);   // 0x6c17c0 *(I32*)(definition +0x78) == 2
bool  sub_06c1850(void* pWeapon);   // 0x6c1850 sub_06c1730 and *(I32*)(settings +0x0c) > 0
// ---- end play-9 ----

// ===========================================================================
// ---- play-1: process-weapon-base.cpp (TU 684), class ProcessWeaponBase ----
// Base class of the weapon processes (ProcessWeapon TU 662, MeleeWeapon TU 686, ProcessMine TU 675 ...).
// Names [N]: ProcessWeaponBase, its states (registrations in the static initialiser 0x6c79a0) and the
// assert functions quoted at the declarations.  Offsets [V]; roles [I] unless tagged.
// ===========================================================================
#include "unk/game-object.h"       // NdAttachableObject, Unk_ParticleRef, Unk_StateRecord
#include "unk/nd-interactable.h"   // Unk_GameInteractControl
#include "unk/state-script.h"      // Unk_ScriptPointer

struct Unk_DcMap;          // unk/script.h
struct Unk_DcHashTable;    // unk/script.h
struct Unk_CastJob;        // unk/ndphys.h
class  Unk_JointModifiers; // unk/joint-modifiers.h

// Upgrade levels of a weapon (ProcessWeaponBase +0x700, Unk_WeaponSpawnData +0x90).  The index is the
// upgrade type; names from the table 0x14d4ff0: 0 'relod-speed', 1 'fire-rate', 2 'clip-capacity',
// 3 'recoil', 4 'spread-mult', 5 'scope', 6 'armor-piercing', 7 'range', 8 'power-mult',
// 9 'draw-speed-mult' [N]; type 10 has no name ('<unknown>' in the messages).
struct Unk_WeaponUpgrades
{
    signed char m_levels[11];   // +0x00 [V] 0: not upgraded
    U8          pad_0b;
    I32         m_extraClip;    // +0x0c [V 0x6c483b] added to the clip size
};

// Upgrade data of a weapon (DC table 0xdd82985a in network games, else 0x1ff2f208, keyed by the
// weapon id): 11 level lists.
struct Unk_WeaponUpgradeLevel          // 0x20 bytes
{
    U32         m_00;       // +0x00 [V 0x6c4213]
    I32         m_04;       // +0x04 [V 0x6c4833] clip size (type 2), -1: none
    float       m_08;       // +0x08 [V] multiplier / range, <= 0: none
    U32         pad_0c;
    const void* m_pData;    // +0x10 [V] record of the type (below), NULL: none
    U64         pad_18;
};
struct Unk_WeaponUpgradeList           // 0x10 bytes
{
    I32                           m_count;     // +0x00 [V] defined levels
    U32                           pad_04;
    const Unk_WeaponUpgradeLevel* m_pLevels;   // +0x08 [V] level n at [n - 1]
};
struct Unk_WeaponUpgradeData
{
    Unk_WeaponUpgradeList m_types[11];   // +0x00 [V]
};
// Records at Unk_WeaponUpgradeLevel::m_pData.
struct Unk_WeaponReloadUpgrade         // type 0
{
    float m_00;                     // +0x00 [V 0x6c4721] reload speed
    U32   m_04, m_08, m_0c, m_10;   // +0x04 [V 0x6c5dcd], +0x08 [V 0x6c5f73], +0x0c [V 0x6c60f3], +0x10 [V 0x6c5dd9] anim ids
    U32   m_14, m_18, m_1c, m_20;   // +0x14 [V 0x6c5da5], +0x18 [V 0x6c5f56], +0x1c [V 0x6c60d6], +0x20 [V 0x6c5db1] same, alternative mode
};
struct Unk_WeaponFireRateUpgrade       // type 1
{
    float       m_00;       // +0x00 [V 0x6c1a06] fire rate
    U32         pad_04;
    const void* m_08;       // +0x08 [V 0x6c4612] recoil record
    U32         m_10;       // +0x10 [V 0x6c5c35] anim id
    U32         m_14;       // +0x14 [V 0x6c5c18] same, alternative mode
    U32         m_18;       // +0x18 [V 0x6c63ba] anim id
    float       m_1c;       // +0x1c [V 0x6c6259]
    U32         m_20;       // +0x20 [V 0x6c6398] anim id, alternative mode
    float       m_24;       // +0x24 [V 0x6c624d] as m_1c, alternative mode
};
struct Unk_WeaponScopeUpgrade          // type 5
{
    bool  m_00;             // +0x00 [V 0x6c4a64]
    bool  m_01;             // +0x01 [V 0x6c4b44]
    U8    pad_02[2];
    U32   m_04, m_08;       // +0x04, +0x08 [V 0x6c4943] item ids
    float m_0c, m_10, m_14, m_18, m_1c, m_20;   // +0x0c .. +0x20 [V 0x6c4c24 .. 0x6c5124]
    float m_24, m_28;       // +0x24, +0x28 [V 0x6c597b]
};
struct Unk_WeaponUnnamedUpgrade        // type 10
{
    float m_00, m_04;       // +0x00 [V 0x6c577d], +0x04 [V 0x6c588d]
};

// Animation record of a weapon (+0xa0 / +0xa8 / +0xb0 of the definition).
struct Unk_WeaponAnimInfo
{
    U32     pad_00;
    U32     m_04;             // +0x04 [V 0x6c20dd] attach point id [I]
    U32     pad_08[2];
    Locator m_holster;        // +0x10 [V 0x6c1e6d] GetWeaponHolsterOffset
    U32     m_30;             // +0x30 [V 0x6c0560] anim id (event 0xb101e4f1)
    U32     pad_34[2];
    U32     m_3c;             // +0x3c [V 0x6c219d] second attach point id [I]
    Locator m_holster2;       // +0x40 [V 0x6c1fad] GetWeapon2ndHolsterOffset
    U32     m_60;             // +0x60 [V 0x6c054d] anim id, event parameter 0 set
    U32     pad_64[2];
    U32     m_6c;             // +0x6c [V 0x6c5c2b]
    U32     m_70;             // +0x70 [V 0x6c5e1c]
    U32     m_74;             // +0x74 [V 0x6c5f69]
    U32     m_78;             // +0x78 [V 0x6c60e9]
    U32     m_7c;             // +0x7c [V 0x6c5e10]
    U32     pad_80;
    U32     m_84;             // +0x84 [V 0x6c63ab]
    U32     m_88;             // +0x88 [V 0x6c6498] idle anim id [I]
    U32     pad_8c;
};
struct Unk_WeaponDef78                 // record at +0x78 of the definition
{
    I32   m_00;             // +0x00 [V 0x6c1788] > 0, == 2 tested
    U32   m_04;             // +0x04 [V 0x6bff74] anim id
    U32   pad_08;
    U32   m_0c;             // +0x0c [V 0x6c2a94] anim id
    U32   m_10;             // +0x10 [V 0x6bff92] anim id without ammo
    U8    pad_14[0xf4 - 0x14];
    float m_f4, m_f8;       // +0xf4, +0xf8 [V 0x6c59d5]
};
// Weapon definition (DC hash table g_1610348, keyed by the weapon id).  Views of the same record:
// Unk_NetWeaponDef (game-net.h), Unk_WeaponDef (game-player.h).
struct Unk_WeaponDefinition
{
    U32                       m_processType;   // +0x00 [V 0x6be951] type id of the process
    U32                       pad_04;
    I32                       m_08;            // +0x08 [V 0x6c1288] slot kind
    I32                       m_0c;            // +0x0c [V 0x6c1212] 0..14 animation type
    U8                        pad_10[0x10];
    const char*               m_pArtName;      // +0x20 [V 0x6bf864]
    U32                       m_28;            // +0x28 [V 0x6bf88f] art id of network games, 0: none
    U8                        pad_2c[0x14];
    U32                       m_shimmerId;     // +0x40 [V 0x6bfb22]
    U8                        pad_44[0x14];
    U32                       m_effectJoint;   // +0x58 [V 0x6bf8f7] joint of the continuous particle
    U32                       m_effectId;      // +0x5c [V 0x6c0875]
    Unk_Vec4                  m_effectOffset;  // +0x60 [V 0x6c0869]
    bool                      m_70;            // +0x70 [V 0x6bf985] effect only with scope flag m_00
    bool                      m_71;            // +0x71 [V 0x6c07f3] effect also on static weapons
    U8                        pad_72[2];
    float                     m_74;            // +0x74 [V 0x6c092b] effect parameter 0x67379a61
    const Unk_WeaponDef78*    m_p78;           // +0x78 [V]
    U64                       pad_80;
    const void*               m_p88;           // +0x88 [V 0x6bf163]
    U64                       pad_90[2];
    const Unk_WeaponAnimInfo* m_pAnimInfo;     // +0xa0 [V]
    const Unk_WeaponAnimInfo* m_pAnimInfoAlt;  // +0xa8 [V] used when byte g_15f5110 +0x2fc is set
    const Unk_WeaponAnimInfo* m_pAnimInfoNet;  // +0xb0 [V] used in network games
    U8                        pad_b8[0x10];
    U32                       m_c8, m_cc, m_d0;   // +0xc8 [V 0x6c74b0] pickup sound ids
};
// Gameplay record (DC map of sub_06bee50, keyed by the weapon id).
struct Unk_WeaponFirearmInfo           // record at +0x00 of the gameplay record
{
    float       m_00;       // +0x00 [V 0x6c1a06] fire rate
    U32         pad_04;
    float       m_08;       // +0x08 [V 0x6c4759] reload speed
    I32         m_0c;       // +0x0c [V 0x6c18e0]
    U8          pad_10[0x18];
    float       m_28;       // +0x28 [V 0x6c57ad]
    U8          pad_2c[0x34];
    float       m_60;       // +0x60 [V 0x6c525c] range
    U8          pad_64[0x0c];
    U32         m_ammoId;   // +0x70 [V 0x6c4049]
    I32         m_clipSize; // +0x74 [V 0x6c4867]
    U8          pad_78[0x1c];
    U8          m_94;       // +0x94 [V 0x6c170f]
    U8          pad_95[3];
    float       m_98, m_9c, m_a0, m_a4;   // +0x98 .. [V 0x6c4c55, 0x6c4d55, 0x6c4e55, 0x6c4f55]
    U8          pad_a8[0x78];
    const void* m_120;      // +0x120 [V 0x6c464c] recoil record
    U8          pad_128[0x30];
    float       m_158;      // +0x158 [V 0x6c58be]
    U8          pad_15c[0x44];
    U32         m_1a0, m_1a4;   // +0x1a0 [V 0x6c4978] item ids
    U8          pad_1a8[8];
    U8          m_1b0;      // +0x1b0 [V 0x6c4a8a]
    U8          m_1b1;      // +0x1b1 [V 0x6c4b6b]
    U8          m_1b2;      // +0x1b2 [V 0x6c65cd]
    U8          pad_1b3;
    float       m_1b4, m_1b8;   // +0x1b4 [V 0x6c5055], +0x1b8 [V 0x6c5155]
};
struct Unk_WeaponBreakInfo             // record at +0x30 of the gameplay record
{
    float m_00;     // +0x00 [V 0x6c30d0] minimum horizontal speed of the broken bodies
    float m_04;     // +0x04 [V 0x6c31c4] minimum vertical speed
    float m_08;     // +0x08 [V 0x6c3295] linear damping [I], <= 0: keep the body's
    float m_0c;     // +0x0c [V 0x6c32a1] angular damping [I]
};
struct Unk_WeaponGameplayDef
{
    const Unk_WeaponFirearmInfo* m_pFirearm;   // +0x00 [V]
    void*                        m_08;         // +0x08 [V 0x6bf2cb] melee record [I]
    void*                        m_10;         // +0x10 [V 0x6bf30b] thrown weapon record [I]
    const I32*                   m_18;         // +0x18 [V 0x6bf34b]
    void*                        pad_20[2];
    const Unk_WeaponBreakInfo*   m_pBreak;     // +0x30 [V 0x6bf38b]
};
// Weapon description filled by slot +0x6a0 (the first 0x20 bytes) and by OnInteract 0x6c6f40.
struct Unk_WeaponItemInfo              // 0x28 bytes
{
    U32 m_weaponId;    // +0x00 [V 0x6c12b3]
    I32 m_ammo;        // +0x04 [V] slot +0x6b8
    U32 m_levels[3];   // +0x08 [V 0x6c12cd] the first 12 bytes of Unk_WeaponUpgrades
    U32 m_14;          // +0x14 [V] field_710
    I32 m_18;          // +0x18 [V] slot +0x740
    I32 m_1c;          // +0x1c [V] slot +0x748
    I32 m_20;          // +0x20 [V 0x6c708c] slot +0x750 (OnInteract only)
    U32 m_24;          // +0x24 [V 0x6c702a] 0 (OnInteract only)
};

// Script pointers (static initialiser 0x6c79a0): weapon definitions and the gameplay maps.
extern U32               g_1610340;   // [V] 0; not referenced otherwise
extern Unk_ScriptPointer g_1610348;   // DC hash table 0x61d589d9
extern Unk_ScriptPointer g_1610360;   // DC map 0xb4ca46a6 (single player)
extern Unk_ScriptPointer g_1610378;   // DC map 0x50cf921f (network games)
extern Unk_ScriptPointer g_1610390;   // DC map 0x8921b9b7 (network games with sub_03eb200)
extern U8                g_16103a8;   // [V 0x6c2bd8] debug switch
extern Unk_TypeRecord    g_16103b0;   // type record "ProcessWeaponBase" (parent NdAttachableObject)
extern Unk_StateRecord   g_1610440, g_1610460, g_1610480, g_16104a0;   // Active, Dropped, NetDropped, BrokenBase

// ProcessWeaponBase: vtable 0x14d45e8 (237 slots), sizeof 0x760.
class ProcessWeaponBase : public NdAttachableObject
{
public:
    // Inline in the type factory 0x6c35b0 (and in the factories of the subclasses [I]).
    ProcessWeaponBase() : m_particle()
    {
        m_script.m_ptr = NULL;
        m_script.m_loadCount = -1;
        m_script.m_id = 0;
        m_script.m_pInfo = NULL;
        for (int i = 0; i < 11; i++)
            m_upgrades.m_levels[i] = 0;
        m_upgrades.m_extraClip = 0;
        m_744 = 0;
    }
    virtual ~ProcessWeaponBase();                                // 0x6bf450 / 0x6bf4b0
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x6bffc0 relocate
    virtual void vf_58();                                        // +0x058 0x6c3670 go to "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x6bf510 Init [N message text]
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x6c0070 event
    virtual void vf_158();                                       // +0x158 0x6c0f00
    virtual U64  vf_1e8() { return (U64)(uintptr_t)m_pInteractCtrl; }      // +0x1e8 0x51e0a0 (inline, emitted in TU 528)
    virtual U64  vf_308() { return (U64)(uintptr_t)m_pJointModifiers; }    // +0x308 0x51e0b0 (inline, TU 528)
    virtual U64  vf_310() { return (U64)(uintptr_t)m_pJointModifiers; }    // +0x310 0x51e0c0 (inline, TU 528)
    virtual void vf_340();                                       // +0x340 0x6c3e50 PostAnimUpdate_Async [N]
    virtual void vf_350();                                       // +0x350 0x6c3b20
    virtual bool vf_480(U64) { return true; }                    // +0x480 0x51e0d0 (inline, TU 528; sets al only)
    virtual U32  vf_660();                                       // +0x660 0x6c22e0 ammo left and not broken (sets al: bool [I])
    virtual void vf_670();                                       // +0x670 0x6c36b0 go to "Dropped"
    virtual void vf_678();                                       // +0x678 0x6c3700 go to "NetDropped"
    virtual void vf_690(U64 pOk, U64 pOut);                      // +0x690 0x6c6760 (U8*, Unk_Vec4*) joint 0xb5afab6e of the last holder
    // --- slots introduced by ProcessWeaponBase.  The bodies given here are inline functions of the
    // original emitted in other TUs; the types of the ones that do nothing are [I] ---
    virtual void  vf_698();                                      // +0x698 0x6c3740 go to "BrokenBase"
    virtual void  vf_6a0(Unk_WeaponItemInfo* pOut);              // +0x6a0 0x6c12a0
    virtual U32   vf_6a8() { return 0; }                         // +0x6a8 0x695640
    virtual U32   vf_6b0() { return 0; }                         // +0x6b0 0x695650 ammo id
    virtual I32   vf_6b8() { return 0; }                         // +0x6b8 0x699630 ammo count
    virtual I32   vf_6c0() { return sub_06c4880(); }             // +0x6c0 0x51e0f0 clip size
    virtual U32   vf_6c8() { return 0; }                         // +0x6c8 0x695670
    virtual void  vf_6d0() {}                                    // +0x6d0 0x695680
    virtual void  vf_6d8() {}                                    // +0x6d8 0x695690
    virtual void  vf_6e0() {}                                    // +0x6e0 0x6956a0
    virtual bool  vf_6e8() { return false; }                     // +0x6e8 0x6956b0
    virtual U32   vf_6f0() { return 0; }                         // +0x6f0 0x6956c0
    virtual void  vf_6f8() {}                                    // +0x6f8 0x6956d0
    virtual void  vf_700() {}                                    // +0x700 0x6956e0
    virtual bool  vf_708() { return false; }                     // +0x708 0x699640
    virtual U32   vf_710() { return 0; }                         // +0x710 0x695700
    virtual bool  vf_718() { return false; }                     // +0x718 0x695710
    virtual float vf_720();                                      // +0x720 0x6c1920 fire rate
    virtual Locator vf_728();                                    // +0x728 0x6c1b60 aim / muzzle locator (sret) [I]
    virtual void  vf_730(U16 a, U32) { field_710 = a; }          // +0x730 0x51e150 (Init passes spawn +0xa0, +0xac)
    virtual float vf_738();                                      // +0x738 0x6c3750 10.0
    virtual I32   vf_740() { return 0; }                         // +0x740 0x51e160
    virtual I32   vf_748() { return 0; }                         // +0x748 0x51e170
    virtual I32   vf_750() { return 0; }                         // +0x750 0x51e180
    virtual I32   vf_758(U32*, I32) { return 0; }                // +0x758 0x695730 (pJointIds, max): hidden joints, count
    virtual NdInteractControl* vf_760();                         // +0x760 0x51e190 new control (inline, TU 528; below)

    class Active;                                                // state "Active"     (record g_1610440, priority 6) [N]
    class Dropped;                                               // state "Dropped"    (record g_1610460, priority 5) [N]
    class NetDropped;                                            // state "NetDropped" (record g_1610480, priority 5) [N]
    class BrokenBase;                                            // state "BrokenBase" (record g_16104a0, priority 5) [N]

    // Non-virtual members (process-weapon-base.cpp).  The functions that other headers already declare
    // as free functions taking the weapon (void*) keep that form: 0x6bfbf0, 0x6c0f30, 0x6c10f0,
    // 0x6c11b0, 0x6c1220, 0x6c1510, 0x6c2310, 0x6c44d0, 0x6c49b0, 0x6c5070, 0x6c5170, 0x6c5a20, and the
    // seven of the play-9 block above (0x6c0f40 .. 0x6c1850).
    void  sub_06bfc60();                                 // start the continuous effect when the scope flag allows it
    U32   sub_06bfcd0();                                 // idle anim id for the current holder
    const Unk_WeaponAnimInfo* sub_06c05a0();             // animation record of the game mode
    bool  sub_06c0650();                                 // held by a player whose +0x1088 slot +0x2a8 is 0
    void  sub_06c0730();                                 // start the continuous effect
    void  sub_06c0960();                                 // kill the continuous effect
    void  sub_06c0980(Unk_Vec4* pPos);                   // clamp *pPos to what the holder can reach [I]
    bool  sub_06c0c00();                                 // effect forced on or scope flag m_00
    bool  sub_06c0c30();                                 // scope flag m_00
    void  sub_06c0c50(bool on);                          // force the continuous effect on / off
    void  sub_06c0ca0();                                 // move the continuous effect with its joint
    const void* sub_06c0fc0();                           // definition +0x88
    const Unk_WeaponGameplayDef* sub_06c1040();          // gameplay record
    void* sub_06c10b0();                                 // its +0x08
    const I32* sub_06c1130();                            // its +0x18
    const Unk_WeaponBreakInfo* sub_06c1170();            // its +0x30
    bool  sub_06c1390();                                 // gameplay +0x08 set, +0x00 not
    bool  sub_06c14d0();                                 // gameplay +0x10 set
    bool  sub_06c1630();                                 // definition +0x78 or gameplay +0x10 set
    bool  sub_06c16e0();                                 // firearm +0x94
    bool  sub_06c1a20();                                 // aims through the player's camera
    bool  sub_06c1b40();                                 // scope flag m_01
    Unk_Vec4 sub_06c1d90();                              // sub_06c58e0 of this weapon
    Locator GetWeaponHolsterOffset();                    // 0x6c1dc0 [N]
    Locator GetWeapon2ndHolsterOffset();                 // 0x6c1f00 [N]
    U32   sub_06c2040();                                 // anim record m_04 (default 0x555efb8d)
    U32   sub_06c2100();                                 // anim record m_3c (default 0x555efb8d)
    bool  sub_06c21c0(const Unk_Vec4* pTarget, float minCos);   // points at *pTarget within minCos
    bool  sub_06c23a0(I32 playerIndex);                  // free for that player
    void  sub_06c23f0(I32 type, signed char level, I32 extraClip);   // set one upgrade level
    U32   sub_06c2960();                                 // anim id for the holder (NPC or not)
    float sub_06c3330();                                 // summed sub_0a6ca20 of the bodies, 1.0 without
    bool  sub_06c3b60();                                 // a body can break
    void  sub_06c3bf0();                                 // mark as broken
    void  sub_06c3d50(const Locator& loc, bool b, const Unk_Vec4& dir, float speed);   // break
    const void* sub_06c4670();                           // recoil record
    float sub_06c4780();                                 // reload speed
    I32   sub_06c4880();                                 // clip size
    float sub_06c4c70();                                 // scope m_0c
    float sub_06c4d70();                                 // scope m_10
    float sub_06c4e70();                                 // scope m_14
    float sub_06c4f70();                                 // scope m_18
    float sub_06c5280();                                 // range
    float sub_06c5370();                                 // spread multiplier
    float sub_06c5510();                                 // power multiplier
    float sub_06c56c0();                                 // type 10 m_00
    float sub_06c57d0();                                 // type 10 m_04
    U32   sub_06c5b00();                                 // anim id (fire-rate record / anim record m_6c)
    U32   sub_06c5c90(bool b);                           // anim id (reload record / anim record m_70, m_7c)
    U32   sub_06c5e40();                                 // anim id (reload record / anim record m_74)
    U32   sub_06c5fc0();                                 // anim id (reload record / anim record m_78)
    float sub_06c6140();                                 // fire-rate record m_1c / m_24 (1.0)
    U32   sub_06c6280();                                 // anim id (fire-rate record / anim record m_84)
    U32   sub_06c6420();                                 // idle anim id
    bool  sub_06c65a0();                                 // firearm +0x1b2
    Process* sub_06c65f0();                              // the Character at the end of the holder chain

    Unk_Vec4            m_6a0;             // +0x6a0 [V] last position reached by the holder (valid with flag 8)
    Locator             m_breakLoc;        // +0x6b0 [V 0x6c3dfd]
    Unk_Vec4            m_breakDir;        // +0x6d0 [V 0x6c3e24]
    float               m_breakSpeed;      // +0x6e0 [V 0x6c3e17]
    U32                 m_weaponId;        // +0x6e4 [V]
    Unk_ScriptPointer   m_script;          // +0x6e8 [V 0x6bf7d1] symbol of the weapon id
    Unk_WeaponUpgrades  m_upgrades;        // +0x700 [V]
    U16                 field_710;         // +0x710 [V 0x51e150]
    U8                  field_712;         // +0x712 [V 0x6c2310] ammo group [I], 0xff = none
    U8                  pad_713[5];
    Unk_ParticleRef     m_particle;        // +0x718 [V] continuous effect
    Unk_JointModifiers* m_pJointModifiers; // +0x728 [V] 0xd8 bytes
    I32                 m_effectJoint;     // +0x730 [V] joint index of the effect, -1: none
    U8                  field_734;         // +0x734 [V 0x6c2680] skip one pending anim
    U8                  pad_735[0xb];
    U32                 m_animId;          // +0x740 [V] anim to play
    I32                 m_744;             // +0x744 [V] clock frame of the request
    // +0x748 flags [V]: 0x1 static weapon (spawn +0x89), 0x2 event 0x18d489fd, 0x4 spawn +0x8b,
    // 0x8 m_6a0 valid, 0x10 broken, 0x20 second argument of sub_06c3d50, 0x40 third argument of
    // RequestInteract, 0x80 ignore event 0x271af020, 0x100 keep the interact control disabled when
    // dropped, 0x200 effect forced on.
    U16                 m_748;
    U8                  pad_74a[6];
    NdInteractControl*  m_pInteractCtrl;   // +0x750 [V]
    U64                 pad_758;
};
static_assert(sizeof(ProcessWeaponBase) == 0x760, "ProcessWeaponBase size");

class ProcessWeaponBase::Active : public NdAttachableObject::Active   // vtable 0x14d4ec8, 0x18 bytes
{
public:
    virtual ~Active() {}                                              // 0x6c78e0 / 0x6c78f0 inline [V: derived dtors call 0xa7d4a0]
    virtual void Exit();                                              // 0x6c2ac0
    virtual void Update();                                            // 0x6c25a0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x6c3640
};
class ProcessWeaponBase::Dropped : public NdAttachableObject::Dropped   // vtable 0x14d4f10, 0x20 bytes
{
public:
    virtual ~Dropped() {}                                             // 0x6c7910 / 0x6c7920 inline [V: derived dtors call 0xa7d4a0]
    virtual void OnEvent(Unk_Event* pEvent);                          // 0x6c2cc0
    virtual void Enter();                                             // 0x6c2b00
    virtual void Exit();                                              // 0x6c2cd0
    virtual void Update();                                            // 0x6c2bb0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x6c3680
    float m_height;   // +0x18 [V 0x6c2b21] world height when dropped, -FLT_MAX once it fell 10 m
};
class ProcessWeaponBase::NetDropped : public NdAttachableObject::NetDropped   // vtable 0x14d4f58, 0x20 bytes
{
public:
    virtual ~NetDropped() {}                                          // 0x6c7940 / 0x6c7950 inline [V: derived dtors call 0xa7d4a0]
    virtual void Enter();                                             // 0x6c2d40
    virtual void Exit();                                              // 0x6c2da0
    virtual void Update();                                            // 0x6c2d70
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x6c36c0
};
class ProcessWeaponBase::BrokenBase : public NdAttachableObject::Dropped   // vtable 0x14d4fa0, 0x18 bytes
{
public:
    virtual ~BrokenBase();                                            // 0x6c7970 / 0x6c7980
    virtual void Enter();                                             // 0x6c2e10
    virtual void Exit();                                              // 0x6c3530
    virtual void Update();                                            // 0x6c33a0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x6c3710
};

// Interact control of the weapons (vtable 0x14d4db0, 33 slots, 0x68 bytes).  Class name UNRESOLVED.
class Unk_14d4db0 : public Unk_GameInteractControl
{
public:
    virtual ~Unk_14d4db0();                                                        // 0x6c78b0 / 0x6c78c0
    virtual I32    vf_08(const void* pSelf, Unk_ProcessHandleRec* pRec, U32 id);   // 0x6c6830 DetermineAvailability [N]
    virtual void   vf_10(Process* pSelf, Process* pWho, bool a);                   // 0x6c6f40 OnInteract [N]
    virtual void   vf_20(Process* pSelf) { vf_00(pSelf); }                         // 0x695580 (inline, emitted in TU 667)
    virtual void   vf_28(Process* pSelf, Process* pWho, bool a, bool b);           // 0x6c6d60 RequestInteract [N]
    virtual void   vf_30(Process* pSelf, Process* pWho, U32 c);                    // 0x6c75c0 RequestNetInteract [N]
    virtual void   vf_38(Process* pSelf, U32 a, float b);                          // 0x6c77d0 OnNetInteract [N]
    virtual __m128 vf_58(const void* a, const void* b);                            // 0x6c6a90
    virtual void   vf_60(const void* a, const void* b, bool c, bool d);            // 0x6c6ce0
    virtual U32    vf_98(const void* pSelf, Process* pWho);                        // 0x6c6b20
    virtual U32    vf_a8(const void* pSelf);                                       // 0x6c6ab0 GetHudAmmoCount [N]
};
inline NdInteractControl* ProcessWeaponBase::vf_760() { return new Unk_14d4db0; }   // 0x51e190

ProcessWeaponBase*       sub_06be870(Process* p);         // 0x6be870 checked downcast (type record g_16103b0)
const ProcessWeaponBase* sub_06be8b0(const Process* p);   // 0x6be8b0 same, const [I]

// ComputeAccuracy 0x6bea30 [N assert function name]: dir turned by random angles within `perturb` degrees.
Unk_Vec4 ComputeAccuracy(const Unk_Vec4& dir, float perturb);
// Lookups by weapon id.
const void*                  sub_06bedd0(U32 id);            // 0x6bedd0 value of the DC map 0x524a3ca6
const Unk_DcHashTable*       sub_06bee00();                  // 0x6bee00 weapon definition table
const Unk_DcMap*             sub_06bee50();                  // 0x6bee50 gameplay map of the game mode
const Unk_DcMap*             sub_06bef70();                  // 0x6bef70 gameplay map of the network modes
const void*                  sub_06bf110(U32 id);            // 0x6bf110 definition +0x88
const Unk_WeaponAnimInfo*    sub_06bf180(U32 id);            // 0x6bf180 animation record of the game mode
void*                        sub_06bf2e0(U32 id);            // 0x6bf2e0 gameplay record +0x10
const Unk_WeaponBreakInfo*   sub_06bf360(U32 id);            // 0x6bf360 gameplay record +0x30
I32                          sub_06bf3a0(U32 id);            // 0x6bf3a0 definition +0x0c, 0 without
bool                         sub_06bf410(U32 id);            // 0x6bf410 gameplay record +0x10 set
bool                         sub_06c1450(U32 id);            // 0x6c1450 definition +0x78 set
bool                         sub_06c1590(U32 id);            // 0x6c1590 sub_06c1450 or sub_06bf410
const char*                  sub_06c2590(I32 type);          // 0x6c2590 display name of an upgrade type
const char*                  sub_06c35a0();                  // 0x6c35a0 ""
U32                          sub_06c3fc0(U32 id);            // 0x6c3fc0 id itself (kind 3), else its ammo id
U32                          sub_06c4060(U32 ammoId);        // 0x6c4060 first weapon using the ammo id, or 0
const char*                  sub_06c40d0(U32 type);          // 0x6c40d0 name of an upgrade type or "<unknown>"
struct Unk_WeaponUpgradeDef;   // defined below by play-8
const Unk_WeaponUpgradeDef*  sub_06c6700(U32 id);            // 0x6c6700 0x18-byte entry of the DC list 0x90b47563
// Upgrade data by weapon id and upgrade levels.
I32   sub_06c40f0(const Unk_WeaponUpgradeData* pData, I32 level, U32 id, I32 type);   // 0x6c40f0 level clamped to the count (id not read)
U32   sub_06c4160(U32 id, I32 type, signed char level);                               // 0x6c4160 level m_00
const void* sub_06c4230(U32 id, const Unk_WeaponUpgrades* pUp, I32 type);             // 0x6c4230 level m_pData
float sub_06c4310(U32 id, const Unk_WeaponUpgrades* pUp, I32 type, float def);        // 0x6c4310 level m_08
I32   sub_06c43f0(U32 id, const Unk_WeaponUpgrades* pUp, I32 type, I32 def);          // 0x6c43f0 level m_04
float sub_06c1940(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c1940 fire rate (0.2)
const void* sub_06c44f0(U32 id, const Unk_WeaponUpgrades* pUp);   // 0x6c44f0 recoil record
float sub_06c4690(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c4690 reload speed (1.0)
I32   sub_06c47a0(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c47a0 clip size (1)
U32   sub_06c48a0(U32 id, const Unk_WeaponUpgrades* pUp, bool b); // 0x6c48a0 scope item id, else id
bool  sub_06c49d0(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c49d0 scope m_00
bool  sub_06c4ab0(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c4ab0 scope m_01
float sub_06c4b90(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c4b90 scope m_0c
float sub_06c4c90(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c4c90 scope m_10
float sub_06c4d90(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c4d90 scope m_14
float sub_06c4e90(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c4e90 scope m_18
float sub_06c4f90(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c4f90 scope m_1c
float sub_06c5090(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c5090 scope m_20
float sub_06c5190(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c5190 range (1.0)
float sub_06c52a0(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c52a0 spread multiplier (1.0)
float sub_06c5440(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c5440 power multiplier (1.0)
float sub_06c55f0(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c55f0 draw speed multiplier (1.0)
float sub_06c56e0(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c56e0 type 10 m_00
float sub_06c57f0(U32 id, const Unk_WeaponUpgrades* pUp);         // 0x6c57f0 type 10 m_04
Unk_Vec4 sub_06c58e0(U32 id, const Unk_WeaponUpgrades* pUp);      // 0x6c58e0 (0, scope m_24, scope m_28, scope m_24 in the unused lane)
// Sounds.
I32  sub_06c3760(Unk_CastJob* pJob);                              // 0x6c3760 value of the hit surface (DC map 0xcfea95b3), -1 without
I32  sub_06c37e0(NdGameObject* p);                                // 0x6c37e0 same for the ground below p
void sub_06c3980(NdGameObject* p, Process* pParent, U32 soundDef, U32 soundA, U32 soundB);   // 0x6c3980
void sub_06c3a20(NdGameObject* p, Process* pParent, U32 soundDef, U32 soundA, U32 soundB);   // 0x6c3a20 same behaviour
void sub_06c3ac0(Process* pParent, U32 sound);                    // 0x6c3ac0
// 0x6c2320: *pIn changed by the modifier *pMod when its id is `id`, else a copy of *pIn.
struct Unk_WeaponValueMod
{
    U32   m_id;     // +0x00 [V]
    I32   m_kind;   // +0x04 [V] 1: multiply (float), 2: add (int)
    float m_mul;    // +0x08 [V]
    I32   m_add;    // +0x0c [V]
};
Unk_BoxedValue* sub_06c2320(Unk_BoxedValue* ret, const Unk_BoxedValue* pIn, const Unk_WeaponValueMod* pMod, U32 id);
// ---- end play-1: ProcessWeaponBase ----

// ---- play-7: projectile-arrow.cpp (TU 666), called by player-base.cpp 0x46bb20 [V abi] ----
void sub_068dbd0(Process* p);   // 0x68dbd0 kill the tracked arrows (table 0x160eb40) bound to p [I]
// ---- end play-7 ----

// ---- play-5 (carry-object.cpp): callees of TU 356 [V abi; roles I] ----
struct Unk_Vec4;
Unk_ParticleRef sub_06b6d70(const Unk_Vec4* pPos, uint32_t effect);   // 0x6b6d70 projectile-base.cpp: particle effect at a position
// ---- end play-5 ----

// ---- play-3: projectile-base.cpp (TU 681), projectile-bullet-instant.cpp (TU 665),
// multi-projectile-bullet-instant.cpp (TU 671) ----
// The instant bullets: plain Processes (not drawables) that cast rays from the muzzle, apply the
// damage and the impact effects, then die.  ProjectileProcess above does NOT derive from
// ProjectileBase.  Names ProjectileBase, ProjectileBulletInstant, MultiProjectileBulletInstant [N]
// type / state records; the functions without a placeholder name are assert function names [N].
// ===========================================================================
#include "unk/game-net.h"       // Unk_NetAttack
#include "unk/game-effect.h"    // Unk_BloodMaskDecalOut
#include "unk/particle-ngen.h"  // Unk_PartEffectParam

// Fields of the settings record (Unk_BulletSettings above) that its declaration leaves as padding.
// Same record, second view; to be merged.  [V at the addresses given]
struct Unk_BulletEffectTable;
struct Unk_BulletSettingsExt
{
    U32                          m_00;   // +0x00 [V 0x6b6322, 0x6b7efe] bullet type, key of the effect entries
    U32                          m_04;   // +0x04 [V 0x6b9262] damage type 0..3
    const Unk_BulletEffectTable* m_08;   // +0x08 [V 0x6b7a94] impact effects by surface (sub_0926860)
    U8                           pad_10[0x14];
    U32                          m_24;   // +0x24 [V 0x6b67b6] effect
    U8                           pad_28[0x74 - 0x28];
    U32                          m_74;   // +0x74 [V 0x6b6356] effect on a character
    U8                           pad_78[0xc4 - 0x78];
    float                        m_c4;   // +0xc4 [V 0x68b9b9] percent of the damage -> attack +0x86c
    U32                          m_c8;   // +0xc8 [V 0x68b9d1] -> attack +0x874
    U8                           pad_cc[0xde - 0xcc];
    U8                           m_de;   // +0xde [V 0x6b6232] no mesh ray for the impact effect
    U8                           pad_df;
    U8                           m_e0;   // +0xe0 [V 0x6b5e08] do not bind to the shooter
};
static_assert(offsetof(Unk_BulletSettingsExt, m_e0) == 0xe0, "Unk_BulletSettingsExt");
static inline const Unk_BulletSettingsExt* Unk_SettingsExt(const Unk_BulletSettings* p)
{
    return (const Unk_BulletSettingsExt*)p;
}

// Spawn data of a bullet (Unk_ProcessSpawnInfo::field_28), 0x90 bytes.  Also the spawn data of the
// tracer (tracer.cpp has its own view Unk_TracerSpawn).  [V 0x6b52d0, 0x6b5830]
struct Unk_BulletSpawn
{
    Unk_ProcessHandle         m_hOwner;       // +0x00 [V] shooter
    Unk_ProcessHandle         m_10;           // +0x10 [V]
    Unk_Vec4                  m_pos;          // +0x20 [V] start of the ray
    Unk_Vec4                  m_dir;          // +0x30 [V]
    U32                       m_damageA;      // +0x40 [V] 0x19 -> ProjectileBase::m_damageA
    U32                       m_damageB;      // +0x44 [V] 0x19
    float                     m_48;           // +0x48 [V] 0
    float                     m_length;       // +0x4c [V] 200
    Unk_Vec4                  m_muzzle;       // +0x50 [V] visible start
    U8                        pad_60[8];
    U16                       m_flags;        // +0x68 [V] see ProjectileBase::vf_60; 0x40 set by the constructor
    U8                        m_6a;           // +0x6a [V] kept by the constructor
    U8                        pad_6b;
    U32                       m_settingsId;   // +0x6c [V]
    const Unk_BulletSettings* m_pSettings;    // +0x70 [V] LookupPointer(m_settingsId)
    U32                       m_weaponId;     // +0x78 [V] 0
    Unk_ProjectileTag         m_tag;          // +0x7c [V] weapon upgrade levels (Unk_WeaponUpgrades)

    // Inlined in the two factories [V 0x68857c.., 0x69d24c..].
    Unk_BulletSpawn()
    {
        m_hOwner.m_pRec = NULL;
        m_hOwner.m_id = 0;
        m_10.m_pRec = NULL;
        m_10.m_id = 0;
        m_flags &= (U16)~0x800;
    }
    Unk_BulletSpawn(Process* pOwner, const Unk_Vec4* pPos, const Unk_Vec4* pDir, U32 settingsId);   // 0x6b52d0
};
static_assert(offsetof(Unk_BulletSpawn, m_tag) == 0x7c, "Unk_BulletSpawn");
static_assert(sizeof(Unk_BulletSpawn) == 0x90, "Unk_BulletSpawn");

// Hit filter of the bullets: vtable 0x14d3658 (5 slots), 0x50 bytes.  Name UNRESOLVED.
class Unk_14d3658 : public Unk_CastHitFilter
{
public:
    virtual bool CollideWith(const Unk_CastHit* pHit);   // +0x00 0x6b5130 [N]
    virtual bool vf_08(const Unk_CastHit* pHit);         // +0x08 0x6b52c0 (= vf_20)
    virtual ~Unk_14d3658();                              // +0x10 0x6ba410, +0x18 D0 0x6ba420
    virtual bool vf_20(const Unk_CastHit* pHit);         // +0x20 0x6b5030 the bullet stops here

    U32 m_hitProcesses[16];   // +0x08 [V] ids of the processes already hit
    U32 m_numHitProcesses;    // +0x48 [N]
    U8  m_4c;                 // +0x4c [V] stop at characters and simple npcs
    U8  m_4d;                 // +0x4d [V] stop at the first targetable process

    Unk_14d3658(bool a4c, bool a4d) : m_numHitProcesses(0), m_4c(a4c), m_4d(a4d) {}
};
static_assert(sizeof(Unk_14d3658) == 0x50, "Unk_14d3658");

// ProjectileBase: vtable 0x14d3690 (51 slots), parent Process.  The constructor is inlined in the
// two factories.
class ProjectileBase : public Process
{
public:
    ProjectileBase()
    {
        m_hOwner.m_pRec = NULL;
        m_hOwner.m_id = 0;
        m_d8.m_pRec = NULL;
        m_d8.m_id = 0;
        m_170 = 0;
        m_hTracer.m_pRec = NULL;
        m_hTracer.m_id = 0;
    }
    virtual ~ProjectileBase();                        // +0x000 0x6b95a0, +0x008 D0 0x6b95b0
    virtual void vf_58();                             // +0x058 0x6b9660 go to Active
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 0x6b5830 Init [N]
    // --- slots introduced by ProjectileBase ---
    virtual bool vf_180() = 0;                        // +0x180 per update; false: done
    virtual void vf_188() = 0;                        // +0x188 called when Active ends
    // Impact effects.  kind 0..6; pSurface / pNormal may be NULL; pHit: process hit.  Returns false.
    virtual bool CollideProjectile(const Unk_Vec4* pPos, I32 kind, const U64* pSurface,
                                   const Unk_Vec4* pNormal, Process* pHit);   // +0x190 0x6b6090 [N]

    struct RayArg;
    void        sub_06b5c00(BoundFrame* pHitFrame);                      // 0x6b5c00 tracer and fly-by sound
    U32         sub_06b7a20();                                           // 0x6b7a20 explosion id
    const void* sub_06b95d0();                                           // 0x6b95d0 LookupPointer of it, or NULL
    void        sub_06b7a70(const RayArg* pArg, U64 surface, const Unk_Vec4* pNormal);   // 0x6b7a70
    void        sub_06b9170(Process* pHit, Unk_NetAttack* pAttack);      // 0x6b9170 send the attack
    void        sub_06b92f0(Character* pPlayer);                         // 0x6b92f0 dialog request (this unused)

    class Active;   // [N] state record g_16101e0

    Unk_ProcessHandle         m_hOwner;             // +0x0c8 [V] shooter
    Unk_ProcessHandle         m_d8;                 // +0x0d8 [V] spawn +0x10
    U8                        pad_e8[8];
    Unk_Vec4                  m_startPos;           // +0x0f0 [V]
    BoundFrame                m_initialPosBound;    // +0x100 [N asserts of TU 665]
    Unk_Vec4                  m_160;                // +0x160 [V] 1 mm behind the start
    I32                       m_170;                // +0x170 [V] clock frame at Init
    U32                       m_damageA;            // +0x174 [V]
    U32                       m_damageB;            // +0x178 [V]
    float                     m_17c;                // +0x17c [V] -> attack +0x840
    float                     m_length;             // +0x180 [V]
    U32                       pad_184;
    const Unk_BulletSettings* m_pSettings;          // +0x188 [V] set by the derived Init
    U16                       m_flags;              // +0x190 [V] 1: owner is the player side [I], 8: spawn 0x40 or explosive;
                                                    //   0x40: no attack; 0x100: attack only processes; 0x400 -> attack 0x80
    U16                       pad_192;
    U32                       m_weaponId;           // +0x194 [V]
    Unk_ProjectileTag         m_tag;                // +0x198 [V]
    Unk_ProcessHandle         m_hTracer;            // +0x1a8 [V]
    U8                        pad_1b8[8];
    Unk_BulletSpawn           m_spawn;              // +0x1c0 [V] copy of the spawn data
    BoundFrame                m_muzzleFrame;        // +0x250 [V]
};
static_assert(offsetof(ProjectileBase, m_initialPosBound) == 0x100, "ProjectileBase");
static_assert(offsetof(ProjectileBase, m_flags) == 0x190, "ProjectileBase");
static_assert(offsetof(ProjectileBase, m_spawn) == 0x1c0, "ProjectileBase");
static_assert(sizeof(ProjectileBase) == 0x2b0, "ProjectileBase");

// State "Active" (vtable 0x14d3838).
class ProjectileBase::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();      // 0x6ba430 / 0x6ba440
    virtual void Exit();    // +0x20 0x6ba460
    virtual void Update();  // +0x28 0x6ba470
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x6b9630
};

// Argument of sub_06b7a70, built by CollideProjectile (0x60 bytes).  [V 0x6b6090..0x6b631a]
struct ProjectileBase::RayArg
{
    U8       m_00;        // +0x00 [V] 1 for a surface without a process (not read)
    U8       m_meshRay;   // +0x01 [V] find the render mesh first, effects in sub_06b8390
    U8       pad_02[0xe];
    Unk_Vec4 m_pos;       // +0x10 [V]
    Unk_Vec4 m_start;     // +0x20 [V] up to 5 units in front of it
    Unk_Vec4 m_dir;       // +0x30 [V]
    Process* m_pHit;      // +0x40 [V]
    Process* m_pOwner;    // +0x48 [V]
    Process* m_50;        // +0x50 [V] process of the effect
    U32      m_layers;    // +0x58 [V] 1 or 3
    U8       m_5c;        // +0x5c [V] settings +0x64 (not read)
};

// Attack points of one process (0x7a0 bytes in the arrays of TU 671; the attack info embeds one at
// +0xb0).  [V 0x3c350, 0x69e660]
struct Unk_AttackPoint   // 0x50 bytes
{
    Unk_Vec4        m_pos;      // +0x00 [V]
    Unk_Vec4        m_dir;      // +0x10 [V]
    Unk_Vec4        m_normal;   // +0x20 [V]
    RigidBodyHandle m_hBody;    // +0x30 [V]
    U64             m_40;       // +0x40 [V] hit +0x38
    U32             m_damage;   // +0x48 [V]
};
struct Unk_AttackPoints
{
    enum { kMaxPoints = 0x18 };            // [V]
    U32             m_damage;              // +0x00 [V] total
    U32             m_numPoints;           // +0x04 [V]
    U8              pad_08[8];
    Unk_AttackPoint m_points[kMaxPoints];  // +0x10 [V]
    float           m_790;                 // +0x790 [V] from ProjectileBase::m_17c or spawn +0x48
    U8              pad_794[0xc];

    Unk_AttackPoints();                    // inlined in 0x69e660: clears all but the pads
};
static_assert(sizeof(Unk_AttackPoint) == 0x50, "Unk_AttackPoint");
static_assert(sizeof(Unk_AttackPoints) == 0x7a0, "Unk_AttackPoints");
inline Unk_AttackPoints::Unk_AttackPoints()
    : m_damage(0), m_numPoints(0), m_790(0.0f)
{
    for (U32 i = 0; i < kMaxPoints; i++) {
        m_points[i].m_pos.m = _mm_setzero_ps();
        m_points[i].m_dir.m = _mm_setzero_ps();
        m_points[i].m_normal.m = _mm_setzero_ps();
        m_points[i].m_hBody.m_pBody = NULL;
        m_points[i].m_hBody.m_id = 0;
        m_points[i].m_40 = 0;
        m_points[i].m_damage = 0;
    }
}

// Attack info of a bullet: the object of sub_003c350 (Unk_NetAttack) with the derived vtable
// g_1476240 and the members from +0x880.  'attackInfo', 'm_numBloodEffects',
// 'AttackInfo::kMaxNumBloodEffects' [N asserts 0x68b711]; class name of the derived part
// UNRESOLVED.  Second view of Unk_NetAttack, to be merged.
struct Unk_BulletAttack
{
    enum { kMaxNumBloodEffects = 4 };            // [N] [V 0x68b708]
    void*                 m_vptr;                // +0x000
    Unk_ProcessHandle     m_hAttacker;           // +0x008 [V]
    U8                    pad_18[0x88];
    U32                   m_weaponId;            // +0x0a0 [V]
    I32                   m_kind;                // +0x0a4 [V]
    U8                    pad_a8[8];
    Unk_AttackPoints      m_points;              // +0x0b0 [V]
    U8                    pad_850[8];
    Unk_ProjectileTag     m_tag;                 // +0x858 [V]
    U8                    pad_868[4];
    float                 m_86c;                 // +0x86c [V]
    float                 m_870;                 // +0x870 [V]
    U32                   m_874;                 // +0x874 [V]
    U8                    m_878;                 // +0x878 [V]
    U8                    pad_879[7];
    BoundFrame            m_frame;               // +0x880 [V]
    U32                   m_damageType;          // +0x8e0 [V]
    U8                    pad_8e4[0xc];
    Unk_BloodMaskDecalOut m_bloodEffects[kMaxNumBloodEffects];   // +0x8f0 [V]
    I32                   m_numBloodEffects;     // +0x9b0 [N]
    U16                   m_flags;               // +0x9b4 [V]
    U8                    pad_9b6[0xa];

    Unk_NetAttack* Get() { return (Unk_NetAttack*)this; }
};
static_assert(offsetof(Unk_BulletAttack, m_tag) == 0x858, "Unk_BulletAttack");
static_assert(offsetof(Unk_BulletAttack, m_frame) == 0x880, "Unk_BulletAttack");
static_assert(offsetof(Unk_BulletAttack, m_flags) == 0x9b4, "Unk_BulletAttack");

// Entry of a bullet effect table (0x38 bytes) [V 0x6b53a0, 0x6b5470, 0x6b8390].
struct Unk_BulletEffectEntry
{
    U32   m_bulletType;   // +0x00 [V] settings +0x00; 0: default entry
    U32   m_target;       // +0x04 [V] 0: all, 1: foreground, 2: background [I]
    U32   m_decalA;       // +0x08 [V] decal material group
    U8    m_0c;           // +0x0c [V] 'texture-decals' [N message 0x6b8f71]
    U8    pad_0d[3];
    float m_10;           // +0x10 [V] scale of the texture decal
    U32   pad_14;
    U32   m_decalB;       // +0x18 [V] decal material group with m_0c
    U32   m_effect;       // +0x1c [V] particle effect
    U32   pad_20;
    I32   m_orientation;  // +0x24 [V] 0 normal, 1 reflected, 2 towards the shooter
    U32   m_sound;        // +0x28 [V]
    U8    pad_2c[0xc];
};
static_assert(sizeof(Unk_BulletEffectEntry) == 0x38, "Unk_BulletEffectEntry");

extern U32             g_16101b8;   // [V] 0
extern U32             g_16101bc;   // [V] 0x96 (TU 665 / 671 net frames [I])
extern U32             g_16101c0;   // [V] 0x12c
extern U32             g_16101c4;   // [V] 0x12c
extern U32             g_16101c8;   // [V] sound id
extern U32             g_16101cc;   // [V] sound id, explosive
extern U32             g_16101d0;   // [V] sound id
extern U32             g_16101d4;   // [V] sound id
extern I32             g_16101dc;   // [V] clock frame of the last impact of a bullet of type 5
extern Unk_StateRecord g_16101e0;   // ProjectileBase "Active"

// projectile-base.cpp free functions.
const Unk_BulletEffectEntry* sub_06b53a0(U32 tableId, U32 bulletType, bool background);          // 0x6b53a0
U32   sub_06b5450(const void* pSubMesh);                                                         // 0x6b5450 effect table id of a sub-mesh
const void* SelectDecalMaterial(U32 groupId);                                                    // 0x6b56a0 [N]
// 0x6b6d70 (effect at a position, facing the camera) is declared above by play-5.
// Impact at pPosA / pPosB: sound, particle effect, explosion.
void  sub_06b6ec0(U64 surface, const void* pTable, const Unk_Vec4* pPosA, const Unk_Vec4* pPosB, const Unk_Vec4* pRot,
                  Process* pOwner, Process* pHit, Process* p8, U32 explosionId, U32 effectId, const Unk_Vec4* pEffectRot,
                  const Unk_PartEffectParam* pParams, U32 soundId, U32 weaponId);                // 0x6b6ec0
// Position and rotation in xmm0 / xmm1.
void  sub_06b80b0(StringId32 effect, const Unk_PartEffectParam* pParams, Process* pOwner, NdGameObject* pParent,
                  __m128 pos, __m128 rot);                                                       // 0x6b80b0
void  sub_06b97e0();                                                                             // 0x6b97e0 empty
void  sub_06b97f0(NdGameObject* pShooter, Process* pHit, const Unk_Vec4* pFrom, const Unk_Vec4* pPrev,
                  const Unk_Vec4* pCur, bool b);                                                 // 0x6b97f0 fly-by event 0xf018cf8c
I32   sub_06b9f80(U32 weaponId, const Unk_ProjectileTag* pTag, Character* pTarget, Character* pShooter,
                  const RigidBody* pBody);                                                       // 0x6b9f80 damage of a hit
float sub_06ba3f0(U32 weaponId);                                                                 // 0x6ba3f0 weapon record +0x5c, 0 without

// tracer.cpp (TU 680), not reconstructed: end frame of a tracer [I] [V abi].
void  sub_06b41d0(Process* pTracer, const BoundFrame* pFrame, U32 a);
// TU 672 (no path), not reconstructed: base damage of a weapon for a body part [I] [V abi].
U32   sub_069f740(U32 weaponId, U32 part);
// ---- end play-3: projectile-base.cpp ----

// ---- play-8 (player-inventory.cpp, TU 464) ----
// Callees of player-inventory.cpp.  Prototypes from abi and the call sites [V]; roles [I].
struct Unk_WeaponUpgradeDef
{
    uint32_t       m_00;
    uint32_t       m_04;        // +0x04 [V 0x45a828]
    int32_t        m_maxLevel;  // +0x08 [V 0x45a7f0]
    uint32_t       pad_0c;
    const int32_t* m_pCosts;    // +0x10 [V 0x45a820] by level
};
uint8_t* sub_0699380(Process* pWeapon);                       // 0x699380 checked downcast (+0x7d8, +0x7dc read)
// ---- end play-8 ----

// ---- play-3: projectile-bullet-instant.cpp (TU 665), multi-projectile-bullet-instant.cpp (TU 671),
// tu_0683.cpp ----
// Construction and destruction of Unk_BulletAttack as inlined in 0x68a8d0 and 0x69de60.
extern void* const g_1476240[];   // its vtable (unk/game-net.h)
void sub_0a7b8e0(BoundFrame* pFrame);   // 0xa7b8e0 bound-frame.cpp: second constructor
static inline void Unk_BulletAttack_Open(Unk_BulletAttack* a, I32 kind)
{
    sub_003c350(a->Get(), kind);
    a->m_vptr = (void*)&g_1476240[2];
    sub_0a7b8e0(&a->m_frame);
    a->m_damageType = 1;
    __builtin_memset(a->m_bloodEffects, 0, sizeof(a->m_bloodEffects));
    a->m_numBloodEffects = 0;
    a->m_flags &= 0xfc00;
}
static inline void Unk_BulletAttack_Close(Unk_BulletAttack* a) { sub_003c7e0(a->Get()); }

// (process id, body id) list that ends at a body id of 0 [V 0xc4370 reads it].
struct Unk_HitBody
{
    U32 m_pid;    // +0x00 [V]
    U32 m_body;   // +0x04 [V] sub_0907650 of the body
};

// bullet-frame-delay-compensation.cpp (TU 658), not reconstructed.
struct Unk_DelayedHit   // 0x60 bytes [V stride 0x68916e]; converted by sub_0673660
{
    U8 pad_00[0x60];
};
struct Unk_DelayedShot  // 0x6d0 bytes [V stride 0x6734cb]
{
    Unk_DelayedHit m_hits[16];     // +0x000 [V]
    U32            m_numHits;      // +0x600 [V]
    U8             pad_604[0x3c];
    Unk_HitBody    m_bodies[16];   // +0x640 [V] copied as 0x80 bytes
    U8             pad_6c0[0x10];
};
static_assert(sizeof(Unk_DelayedShot) == 0x6d0, "Unk_DelayedShot");
struct Unk_DelayedHitResult
{
    Unk_CastHit m_hit;     // +0x00 [V]
    U8          m_valid;   // +0x60 [V]
};
extern U8* const g_1512ec8;                                  // per-player records of 0x2a10 bytes [V 0x688cba]
Unk_DelayedShot*     sub_0673490(void* pPlayerRecord);       // 0x673490 finished shot with hits, or NULL [V]
Unk_DelayedHitResult sub_0673660(const Unk_DelayedHit* p);   // 0x673660 [V abi]

// Pellet settings of a shotgun-like weapon (spawn +0x98) [V at the addresses].
struct Unk_PelletSettings
{
    U8                   pad_00[0x34];
    I32                  m_numPellets;   // +0x34 [V 0x69d839]
    float                m_38;           // +0x38 [V 0x69db84] spread factor of the last m_40 * n pellets
    float                m_3c;           // +0x3c [V] spread factor of the others
    float                m_40;           // +0x40 [V] fraction
    U32                  m_44;           // +0x44 [V 0x69edcc] one impact effect every m_44 pellets
    const Unk_PointCurve* m_pCurve;      // +0x48 [V 0x69dd7f] damage by distance
    float                m_50;           // +0x50 [V 0x69ddef] maximum in a net game
    U8                   pad_54[0xc4 - 0x54];
    float                m_c4;           // +0xc4 [V 0x69ddca] distance divisor with spawn flag 0x80
};

// Targets chosen before the shot (0x10 bytes) [V 0x69d4fb, 0x69e020]; filled by sub_06aa8c0.
struct Unk_PelletTarget   // 0x30 bytes
{
    Unk_ProcessHandle m_hProcess;   // +0x00 [V]
    Unk_Vec4          m_pos;        // +0x10 [V]
    U32               m_damage;     // +0x20 [V]
    U8                m_24;         // +0x24 [V] -> attack flag 1
    U8                pad_25[0xb];
};
static_assert(sizeof(Unk_PelletTarget) == 0x30, "Unk_PelletTarget");
struct Unk_PelletTargets
{
    U32               m_count;      // +0x00 [V]
    U32               m_capacity;   // +0x04 [V] 0x10
    Unk_PelletTarget* m_pItems;     // +0x08 [V]

    Unk_PelletTargets() : m_count(0), m_capacity(0), m_pItems(NULL) {}
};

// Spawn data of MultiProjectileBulletInstant (0xe0 bytes) [V 0x69d400].
struct Unk_MultiBulletSpawn : public Unk_BulletSpawn
{
    U8                        pad_90[8];
    const Unk_PelletSettings* m_pPellets;   // +0x98 [V]
    U8                        pad_a0[0x10];
    Unk_Vec4                  m_b0;         // +0xb0 [V] identity rotation
    U32                       m_c0;         // +0xc0 [V]
    U8                        pad_c4[0xc];
    U8                        m_d0;         // +0xd0 [V] choose targets first
    U8                        pad_d1[0xf];

    Unk_MultiBulletSpawn() : m_pPellets(NULL), m_b0(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), m_c0(0), m_d0(0)
    {
        __builtin_memset(pad_a0, 0, sizeof(pad_a0));
    }
};
static_assert(offsetof(Unk_MultiBulletSpawn, m_pPellets) == 0x98, "Unk_MultiBulletSpawn");
static_assert(sizeof(Unk_MultiBulletSpawn) == 0xe0, "Unk_MultiBulletSpawn");
// TU 677, not reconstructed: targets of a pellet shot [I].  The caller also clears edx [V abi: not read].
void sub_06aa8c0(const Unk_MultiBulletSpawn* pSpawn, Unk_PelletTargets* pOut);
// TU 682 (grenade-like explosion effects, play-4): blast at a frame [I] [V abi].
void sub_06ba550(const BoundFrame* pFrame, U32 a, U32 b, Process* pOwner, bool c);
// ---- end play-3: projectile-bullet-instant.cpp ----

// ---- play-2: processweapon.cpp (TU 662), class ProcessWeapon (the firearms) ----
// Names [N]: ProcessWeapon and its states (registrations in the static initialiser 0x685bb0), the
// assert functions quoted below, m_magazineJoint, m_pFlameBalls, 'pFaArtDef', 'pFaGameplayDef'.
// Offsets [V]; roles [I].
// Request to play-1 (the overrides of this class prove these types of ProcessWeaponBase's slots):
//   +0x6a8 I32 (I32 count, float scale)   +0x6c8 bool ()                +0x6d0 void (I32, const Unk_WeaponFireInfo*)
//   +0x6d8 void (Process*)                +0x6e0 void (Process*)        +0x6e8, +0x708, +0x710, +0x718 bool ()
//   +0x6f0 I32 ()                         +0x720 float (Unk_TextLinePrinter*)
// Until that is done these slots are not overridden in the class below (another return type would not
// compile, another parameter list would add slots): ProcessWeapon's functions there are 0x682490 (+0x6a8),
// 0x681c70 (+0x6c8), 0x682680 (+0x6d0), 0x684ab0 (+0x6d8), 0x684c90 (+0x6e0), 0x51e100 (+0x6e8), 0x684d70
// (+0x6f0), 0x51e130 (+0x708), 0x684e10 (+0x710), 0x51e140 (+0x718), 0x684930 (+0x720).
// pad_758 is ProcessWeapon's (its first members lie in the tail padding of ProcessWeaponBase).
#include "unk/ai-coordinator.h"   // Unk_TextLinePrinter

// The definition's record +0x78 ('pFaArtDef' [N]); the same record as Unk_WeaponDef78 above.
struct Unk_FaArtDef
{
    I32         m_00;        // +0x00 [V] 1: looping fire sound, 2: continuous fire (flame)
    U32         m_04;        // +0x04 [V 0x67cdd1] idle animation
    U8          pad_08[0x10];
    const char* m_18;        // +0x18 [V 0x67eee0] art name of the empty magazine, NULL or "": none
    U8          pad_20[0x14];
    U32         m_34;        // +0x34 [V] shell-eject effect
    U32         m_38;        // +0x38 [V 0x67dd2c] sound of a moved magazine (surface name appended)
    U8          m_3c;        // +0x3c [V 0x682f25] shells are ejected by the animation, not per shot
    U8          pad_3d[3];
    float       m_40, m_44;  // +0x40, +0x44 [V 0x67deb3] its volume at speeds m_48 and m_4c [I]
    float       m_48, m_4c;  // +0x48, +0x4c
    U8          pad_50[8];
    U32         m_58;        // +0x58 [V 0x67cc08] magazine joint
    U32         pad_5c;
    Unk_Vec4    m_60;        // +0x60 [V] launch velocity of the dropped magazine, weapon space
    U8          pad_70[8];
    U32         m_78;        // +0x78 [V 0x67d484] grip joint
    U32         m_7c, m_80;  // +0x7c, +0x80 [V] muzzle effects; m_80: static weapon
    U32         m_84, m_88;  // +0x84, +0x88 [V] the same with special ammo
    U32         m_8c, m_90;  // +0x8c, +0x90 [V] listen-mode effects, m_90: special ammo
    U32         m_94;        // +0x94 [V] effect parameter of the listen-mode effect, 0: none
    float       m_98;        // +0x98
    U32         m_9c;        // +0x9c [V] second one
    float       m_a0;        // +0xa0
    U32         m_a4, m_a8;  // +0xa4, +0xa8 [V] muzzle light (Unk_DynLightDesc); m_a8: static weapon
    U32         pad_ac;
    float       m_b0;        // +0xb0 [V] continuous fire: seconds before the flame starts
    U32         m_b4, m_b8;  // +0xb4, +0xb8 [V] flame effects; m_b8: static weapon
    U32         m_bc;        // +0xbc [V] DC record of the process 0x18ae0208 spawned while firing
    U32         m_c0, m_c4;  // +0xc0, +0xc4 [V] fire sounds; m_c4: special ammo
    U32         m_c8, m_cc;  // +0xc8, +0xcc [V] looping fire sounds; m_cc: special ammo
    U32         m_d0;        // +0xd0 [V] dry-fire sound
    U32         pad_d4;
    I32         m_d8;        // +0xd8 [V] entries of m_e0
    U32         pad_dc;
    const U32*  m_e0;        // +0xe0 [V] fire-sound parameter 0x98d1427e, by user id (float bits)
    float       m_e8[3];     // +0xe8 [V] grip offset, in units of the skeleton's scale
    float       m_f4, m_f8;
    U8          m_fc;        // +0xfc [V] grip turned half round y
    U8          pad_fd[3];
    float       m_100[3];    // +0x100 [V] shell-eject offset, likewise
    U8          pad_10c[0x14];
    U32         m_120;       // +0x120 [V] projectile definition (Unk_ProjectileDef)
    U8          pad_124[8];
    U32         m_12c;       // +0x12c [V] non-zero: no ammo is used up
};
static_assert(offsetof(Unk_FaArtDef, m_b4) == 0xb4, "Unk_FaArtDef");
static_assert(offsetof(Unk_FaArtDef, m_12c) == 0x12c, "Unk_FaArtDef");

// Continuous-fire record of a firearm (Unk_FaGameplayDef +0x1d8).
struct Unk_FlameDef
{
    float m_00;   // +0x00 [V] ammo per second
    float m_04;   // +0x04 [V] damage per second
    I32   m_08;   // +0x08 [V 0x68581d] damage total over which the event bit 0x20 is set
    float m_0c;   // +0x0c [V] seconds without damage after which the total restarts
    float m_10;   // +0x10 [V] -> Unk_FlameBalls::m_1bc
    float m_14;   // +0x14 [V] speed of the flame balls
};

// Ammo drop table (Unk_FaGameplayDef +0x80): one weighted list per difficulty.
struct Unk_AmmoDropEntry { I32 m_count; float m_weight; };
struct Unk_AmmoDropList
{
    const Unk_AmmoDropEntry* m_pEntries;   // +0x00 [V]
    I32                      m_count;      // +0x08 [V]
    U32                      pad_0c;
};

// The gameplay record's +0x00 ('pFaGameplayDef' [N]); the same record as Unk_WeaponFirearmInfo.
struct Unk_FaGameplayDef
{
    float  m_00;
    U8     pad_04[8];
    I32    m_0c;        // +0x0c [V] shots before the weapon must be worked (pump, bolt)
    float  m_10;        // +0x10 [V 0x684da1] seconds until the pump count is refilled
    U8     pad_14[8];
    U32    m_1c, m_20;  // +0x1c, +0x20 [V] noise of a shot; m_20: special ammo
    U8     pad_24[8];
    float  m_2c;        // +0x2c [V 0x6839c5] draw at which an arrow counts as fully drawn [I]
    U32    pad_30;
    I32    m_34;        // +0x34 [V] pellets of a shot
    U32    m_38;        // +0x38 [V] -> Unk_PelletSpawn::m_90
    U8     pad_3c[0x34];
    U32    m_ammoId;    // +0x70 [V]
    I32    m_74;
    U8     pad_78[8];
    const Unk_AmmoDropList* m_80;   // +0x80 [V]
    U8     pad_88[0x150];
    const Unk_FlameDef*     m_1d8;  // +0x1d8 [V]
};
static_assert(offsetof(Unk_FaGameplayDef, m_1d8) == 0x1d8, "Unk_FaGameplayDef");

// Projectile definition (LookupPointer(Unk_FaArtDef::m_120)); the record Unk_BulletSettings above is
// the same one.
struct Unk_ProjectileDef
{
    U32   m_00;        // +0x00 [V] 6: thrown, 0xc: arrow, others: bullet
    U8    pad_04[0x30];
    float m_34;        // +0x34 [V 0x6838be] arrow speed without draw
    U8    pad_38[0x54];
    U32   m_8c;        // +0x8c [V 0x6840e7] every m_8c-th bullet has the flag m_9
    U8    pad_90[0x14];
    float m_a4;        // +0xa4 [V 0x6842fa]
    U8    pad_a8[0x24];
    float m_cc;        // +0xcc [V] forward launch speed
    float m_d0;        // +0xd0 [V] upward (and sideways [V: lane 3 only]) launch speed
};

// One shot, handed to slot +0x6d0 and kept until the weapon has been placed (0xa0 bytes).
struct Unk_WeaponFireInfo
{
    Unk_Vec4          m_pos;        // +0x00 [V] point aimed at
    Unk_Vec4          m_dir;        // +0x10 [V] direction (valid with flag 4)
    Unk_ProcessHandle m_hShooter;   // +0x20 [V]
    Unk_ProcessHandle m_hTarget;    // +0x30 [V] told about the shot with event 0xa34f0a8f
    U32               m_40, m_44;   // +0x40 [V 0x683cd3]
    U32               m_48;         // +0x48 [V]
    float             m_4c;         // +0x4c [V 0x6834f2] accuracy 0..1
    float             m_50;         // +0x50 [V] spread in degrees at accuracy 0
    float             m_54;         // +0x54 [V 0x683897] draw of the bow, 0..1
    // +0x58 flags [V]: 0x1 shoot from the player's camera, 0x2 arrow aimed at m_pos, 0x4 m_dir is set,
    // 0x8 fired by the player, 0x200 start 0.2 m behind, 0x4000 no ammo used; the others are handed on
    // to the projectile (ProjectileEmission 0x683180).
    U16               m_58;
    Unk_Vec4          m_60;         // +0x60 [V]
    Unk_Vec4          m_70;         // +0x70 [V] (0,0,0,1): a rotation [I]
    U32               m_80;         // +0x80 [V]
    U32               pad_84[3];
    U8                m_90;         // +0x90 [V]

    Unk_WeaponFireInfo()
        : m_pos(_mm_setzero_ps()), m_dir(_mm_setzero_ps()), m_40(0), m_44(0), m_48(0), m_4c(1.0f),
          m_50(0.0f), m_54(1.0f), m_58(0x420), m_60(_mm_setzero_ps()),
          m_70(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)), m_80(0), m_90(0)
    {
        m_hShooter.m_pRec = NULL;
        m_hShooter.m_id = 0;
        m_hTarget.m_pRec = NULL;
        m_hTarget.m_id = 0;
    }
    U32 Flag(int bit) const { return ((U32)m_58 >> bit) & 1; }
};
static_assert(offsetof(Unk_WeaponFireInfo, m_60) == 0x60, "Unk_WeaponFireInfo");
static_assert(sizeof(Unk_WeaponFireInfo) == 0xa0, "Unk_WeaponFireInfo");

// The flames of a continuous-fire weapon: a chain of growing spheres swept through the world, and
// rays from the weapon to what they touched (0x260 bytes, built by ProcessWeapon::Init 0x67cae0).
// Class name UNRESOLVED ('m_pFlameBalls' [N]).
struct Unk_FlameBall                    // 0x40 bytes
{
    Unk_Vec4 m_pos;        // +0x00 [V] w: radius
    Unk_Vec4 m_vel;        // +0x10 [V] w: growth of the radius
    Unk_Vec4 m_origin;     // +0x20 [V] start of the sweep and of the ray
    I32      m_probe;      // +0x30 [V] index in the sphere job, -1: none
    float    m_life;       // +0x34 [V] seconds left
    U8       m_flags;      // +0x38 [V] 1: swept from m_origin (newest ball), 2: swept from the next ball
};
static_assert(sizeof(Unk_FlameBall) == 0x40, "Unk_FlameBall");
struct Unk_FlameProbe                   // 0x50 bytes
{
    Unk_Vec4          m_start;     // +0x00 [V] w: radius of the ball
    Unk_ProcessHandle m_hTarget;   // +0x10 [V]
    RigidBodyHandle   m_hBody;     // +0x20 [V]
    Unk_Vec4          m_point;     // +0x30 [V]
    Unk_Vec4          m_normal;    // +0x40 [V]
    Unk_FlameProbe() { m_hTarget.m_pRec = NULL; m_hTarget.m_id = 0; }
};
static_assert(sizeof(Unk_FlameProbe) == 0x50, "Unk_FlameProbe");
struct Unk_FlameTarget                  // 0x10 bytes
{
    U32   m_userId;    // +0x00 [V]
    float m_frac;      // +0x04 [V] damage not dealt yet, < 1
    I32   m_total;     // +0x08 [V] damage dealt
    I32   m_frame;     // +0x0c [V] clock frame of the last damage
    Unk_FlameTarget() : m_frame(0) {}
};
struct Unk_RayCastJob                   // ray form of Unk_SphereCastJob
{
    alignas(16) U8 m_data[0xd0];
    Unk_RayCastJob()  { sub_0935bc0((Unk_CastJob*)m_data); }
    ~Unk_RayCastJob() { sub_0927c10((Unk_CastJob*)m_data); }
    Unk_CastJob* Get() { return (Unk_CastJob*)m_data; }
};
class Unk_FlameBalls
{
public:
    Unk_FlameBalls() : m_pBalls(NULL), m_max(0), m_count(0), m_1bc(1.0f), m_stamp(0)
    {
        for (int i = 0; i < 11; i++)
            m_upgrades.m_levels[i] = 0;
        m_upgrades.m_extraClip = 0;
    }
    void sub_067bc30(float dt, Process* pShooter);                 // 0x67bc30 update
    void sub_067d0e0(U32 max);                                     // 0x67d0e0 allocate
    void sub_067d1a0(I64 delta, uintptr_t lo, uintptr_t hi);       // 0x67d1a0 relocate
    void sub_0681c10(const Unk_FlameBall* pBall);                  // 0x681c10 append a ball
    void sub_0685670();                                            // 0x685670 forget the targets
    bool ApplyTargetDamage(Process* pTarget, Unk_NetAttack* pAttack, float damage);   // 0x685680 [N]

    Unk_FlameBall*     m_pBalls;       // +0x000 [V]
    U32                m_max;          // +0x008 [V] 0x1e
    U32                m_count;        // +0x00c [V]
    Unk_SphereCastJob  m_spheres;      // +0x010 [V]
    Unk_RayCastJob     m_rays;         // +0x0e0 [V]
    Unk_FlameProbe*    m_pProbes;      // +0x1b0 [V] one per ray, frame allocator [I]
    float              m_damage;       // +0x1b8 [V] damage scale
    float              m_1bc;          // +0x1bc [V] event radius = ball radius * m_1bc
    U32                m_weaponId;     // +0x1c0 [V]
    Unk_WeaponUpgrades m_upgrades;     // +0x1c4 [V]
    Unk_FlameTarget    m_targets[8];   // +0x1d4 [V]
    U32                m_numTargets;   // +0x254 [V]
    I32                m_stamp;        // +0x258 [V] clock stamp of the last damage round (0.1 s)
    float              m_elapsed;      // +0x25c [V] seconds since the last damage round
};
static_assert(offsetof(Unk_FlameBalls, m_pProbes) == 0x1b0, "Unk_FlameBalls");
static_assert(sizeof(Unk_FlameBalls) == 0x260, "Unk_FlameBalls");

extern Unk_TypeRecord  g_160e650;   // type record "ProcessWeapon" (parent ProcessWeaponBase)
extern Unk_StateRecord g_160e6f8;   // ProcessWeapon "Active", priority 6
extern Unk_StateRecord g_160e718;   // ProcessWeapon "Dropped", priority 5

// ProcessWeapon: vtable 0x14cc9e8 (244 slots), sizeof 0x9c0.  The inline bodies without a marker are
// emitted in TU 528 (0x51e0e0 .. 0x51e1e0).
class ProcessWeapon : public ProcessWeaponBase
{
public:
    ProcessWeapon()
        : m_particles(), m_muzzle(), m_attachIndex(0xff), m_pumpFrame(0), m_tracerStamp(0), m_nextBallFrame(0),
          m_fireStart(0), m_flame(), m_fireInfo(), m_updateFrame(0)
    {
        m_hSound.m_pRec = NULL;
        m_hSound.m_id = 0;
        m_hFlameProcess.m_pRec = NULL;
        m_hFlameProcess.m_id = 0;
    }
    virtual ~ProcessWeapon();                                    // 0x67d2b0 / 0x67d430
    virtual void vf_10(I64 delta, uintptr_t lo, uintptr_t hi);   // +0x010 0x67d130
    virtual void vf_58();                                        // +0x058 0x685070 go to "Active"
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);             // +0x060 0x67cae0 Init [N assert function]
    virtual void vf_78(Unk_Event* pEvent);                       // +0x078 0x67d650
    virtual void vf_158();                                       // +0x158 0x67d1c0
    virtual void vf_348();                                       // +0x348 0x67f9b0 move the magazine joint with the hand
    virtual void vf_350();                                       // +0x350 0x67fa90
    virtual void vf_378(U64 a1);                                 // +0x378 0x67d450 grip attach point
    virtual U32  vf_498();                                       // +0x498 0x67cad0 in state 0xff44a856 (al: bool [I])
    virtual void vf_670();                                       // +0x670 0x6850b0 go to "Dropped"
    virtual void vf_6a0(Unk_WeaponItemInfo* pOut);               // +0x6a0 0x67d1f0
    virtual U32  vf_6b0();                                       // +0x6b0 0x682630 GetAmmoName [N]
    virtual I32  vf_6b8() { return Ammo(); }                     // +0x6b8 0x51e0e0
    virtual void vf_6f8();                                       // +0x6f8 0x684d80 refill it after a while
    virtual void vf_700();                                       // +0x700 0x684de0 clear it
    virtual I32  vf_758(U32* pJointIds, I32 max);                // +0x758 0x685430 hidden joints (max not read)
    // --- slots introduced by ProcessWeapon ---
    virtual Unk_Binding vf_768();                                // +0x768 0x684540 binding of the holder
    virtual I32  vf_770();                                       // +0x770 0x685880 0: magazine in the hand, 1: in the weapon [I], 2: no attach point
    virtual float vf_778() { return 0.0f; }                      // +0x778 0x51e1d0
    virtual void vf_780(float) {}                                // +0x780 0x51e1e0 float in xmm0 [V override 0x6a1530]
    virtual void ProjectileEmission(I32 playerIndex, Unk_WeaponFireInfo* pInfo, Unk_Vec4* pFrom,
                                    const Unk_Vec4* pMuzzle, bool b);   // +0x788 0x683180 [N assert function]
    virtual void vf_790(I32 playerIndex, const Locator* pLoc, bool b);  // +0x790 0x6846a0 muzzle effects
    virtual Locator vf_798();                                    // +0x798 0x684df0 own world locator

    class Active;                                                // state "Active"  (record g_160e6f8) [N]
    class Dropped;                                               // state "Dropped" (record g_160e718) [N]

    Locator sub_067bad0();                                       // 0x67bad0 grip offset
    void    sub_067df50(const Unk_Vec4* pPos);                   // 0x67df50 dry fire
    void    sub_067e130(I32 playerIndex, const Locator* pLoc, bool b);   // 0x67e130 muzzle flash, light, sound, animation
    void    sub_067e6c0();                                       // 0x67e6c0 eject a shell
    void    HandleEjectRequests();                               // 0x67e940 [N assert function]
    Locator GetShellEjectLoc();                                  // 0x67f2b0 [N assert function]
    Locator sub_067f370(bool prev);                              // 0x67f370 magazine locator
    void    sub_067f780();                                       // 0x67f780 net colour: replace the two materials
    void    sub_06800c0(I32 playerIndex, Unk_WeaponFireInfo* pInfo);     // 0x6800c0 emit the pending shot
    void    UpdateContinuousFire();                              // 0x680620 [N]
    void    StopContinuousFire();                                // 0x6810d0 [N]
    void    StartContinuousFire(I32 playerIndex, const Locator* pLoc, bool freeAmmo);   // 0x6814a0 [N]
    void    sub_0681940();                                       // 0x681940 noise of a shot
    bool    sub_0681ab0();                                       // 0x681ab0 unlimited ammo
    Unk_ProcessHandle sub_0681cb0(bool b);                       // 0x681cb0 start the fire sound
    void    sub_0682360();                                       // 0x682360 one more shot of the looping sound
    void    sub_0682e40();                                       // 0x682e40 use up one round
    void    sub_0682e80();                                       // 0x682e80 count a shot of a pump weapon
    bool    sub_0682f10();                                       // 0x682f10 art m_3c
    Locator sub_0682f40();                                       // 0x682f40 muzzle locator of the pending shot
    void*   sub_0683150();                                       // 0x683150 projectile definition or NULL
    bool    sub_0684ba0(Process* pPlayer);                       // 0x684ba0 reload without using the inventory

    const Unk_FaArtDef*      ArtDef()      { return (const Unk_FaArtDef*)sub_06c0f40(this); }
    const Unk_FaGameplayDef* GameplayDef() { return (const Unk_FaGameplayDef*)sub_06c1070(this); }
    // +0x758, +0x75c lie in the base's pad_758 as declared above (see the request).
    U32& Field758() { return *(U32*)&pad_758; }
    I16& Ammo()     { return *((I16*)&pad_758 + 2); }            // +0x75c [V] rounds in the clip
    void SetAmmo(I32 count, I32 clipSize);                       // clamp to 0..clipSize (inlined)
    Locator GetHolderLocator();                                  // inlined
    Locator GetShellEjectLocWs();                                // inlined

    Locator              m_gripOffset;      // +0x760 [V] magazine relative to the hand
    Locator              m_prevMagazine;    // +0x780 [V] magazine in platform space, last frame
    Unk_Vec4             m_magazineVel;     // +0x7a0 [V]
    Unk_ProcessHandle    m_hSound;          // +0x7b0 [V] fire sound
    Unk_ParticleRef      m_particles[4];    // +0x7c0 [V] muzzle effects
    U32                  m_nextParticle;    // +0x800 [V]
    BoundFrame           m_muzzle;          // +0x810 [V]
    I32                  m_magazineJoint;   // +0x870 [N assert]
    I32                  m_gripJoint;       // +0x874 [V]
    float                m_sinceShot;       // +0x878 [V] seconds
    I32                  m_framesSinceShot; // +0x87c [V]
    float                m_sinceSound;      // +0x880 [V]
    float                m_altFireRate;     // +0x884 [N print '(Alt Fire Rate)'] < 0: none
    U8                   m_attachIndex;     // +0x888 [V] attach point of the hand that holds the magazine, 0xff: none
    I32                  m_pumpCount;       // +0x88c [V] shots left before the weapon is worked
    I32                  m_pumpFrame;       // +0x890 [V] clock frame it ran out
    U32                  m_tracerCount;     // +0x894 [V] bullets of the current burst
    I32                  m_tracerStamp;     // +0x898 [V] clock stamp of the last bullet
    U32                  m_shells;          // +0x89c [V] shells to eject
    U8                   m_freeAmmo;        // +0x8a0 [V]
    float                m_fuel;            // +0x8a4 [V] rest of the current round
    I32                  m_nextBallFrame;   // +0x8a8 [V]
    Unk_FlameBalls*      m_pFlameBalls;     // +0x8b0 [N assert]
    I32                  m_fireStart;       // +0x8b8 [V] frame continuous fire started, 0: off
    float                m_flameKill;       // +0x8bc [V] seconds until m_hFlameProcess is killed
    Unk_ParticleRef      m_flame;           // +0x8c0 [V]
    Unk_ProcessHandle    m_hFlameProcess;   // +0x8d0 [V]
    // +0x8e0 flags [V]: 0x1 magazine in the weapon [I], 0x2 looping sound counts shots, 0x4 free reload (spawn +0x8a),
    // 0x8 / 0x10 drop the magazine / at the shell joint, 0x20 no net event for bullets, 0x40 eject the shells,
    // 0x80 dry fired, 0x100 fired this frame, 0x200 show the shells, 0x400 reversed shell order [I].
    U16                  m_flags;
    Unk_WeaponFireInfo   m_fireInfo;        // +0x8f0 [V] pending shot
    Locator              m_muzzleRel;       // +0x990 [V] muzzle relative to the holder
    I32                  m_specialAmmo;     // +0x9b0 [V] rounds of the special kind left
    U8                   m_shotPending;     // +0x9b4 [V]
    I32                  m_updateFrame;     // +0x9b8 [V] clock frame of the last vf_350
};
static_assert(sizeof(ProcessWeapon) == 0x9c0, "ProcessWeapon size");

class ProcessWeapon::Active : public ProcessWeaponBase::Active     // vtable 0x14cd198, 0x18 bytes
{
public:
    virtual ~Active();                                             // 0x6858b0 / 0x6858c0
    virtual void Update();                                         // 0x67b8c0
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x685040
};
class ProcessWeapon::Dropped : public ProcessWeaponBase::Dropped   // vtable 0x14cd1e0, 0x20 bytes
{
public:
    virtual ~Dropped();                                            // 0x6858e0 / 0x6858f0
    virtual void Enter();                                          // 0x685910
    virtual void Update();                                         // 0x685a10
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x685080
};

const Process* sub_067b880(const Process* p);                      // 0x67b880 as sub_067b840 (game-net.h), const [I]
void sub_067cac0(void* p);                                         // 0x67cac0 *(U16*)p = 10 (no callers)
I32  sub_06825c0(U32 weaponId);                                    // 0x6825c0 rounds of a dropped weapon, -1 without record
void sub_0684e20(void* p);                                         // 0x684e20 empty
I32  sub_06850c0(const Unk_AmmoDropList* pList);                   // 0x6850c0 weighted pick
U32  sub_069f740(U32 weaponId, U32 kind);                          // TU 672 0x69f740, not reconstructed: damage in percent [I]

// Spawn data of the type 0xce8c5548 (several pellets); Unk_BulletSpawn is play-3's (above).
// [V 0x683c27 .. 0x68411e]
struct Unk_PelletSpawn : public Unk_BulletSpawn    // spawn data of type 0xce8c5548
{
    U32                      m_pellets;   // +0x8c [V] 1
    float                    m_90;        // +0x90 [V] 0.1, then the definition's m_38
    const Unk_FaGameplayDef* m_pFaDef;    // +0x98 [V]
    Unk_Vec4                 m_a0;        // +0xa0 [V] fire info +0x60
    Unk_Vec4                 m_b0;        // +0xb0 [V] fire info +0x70
    U32                      m_c0;        // +0xc0 [V] fire info +0x80
    U8                       m_d0[0x10];  // +0xd0 [V] fire info +0x90

    Unk_PelletSpawn(Process* pShooter, const Unk_Vec4* pFrom, const Unk_Vec4* pDir, U32 projectileId,
                    const Unk_FaGameplayDef* pFaDef)
        : Unk_BulletSpawn(pShooter, pFrom, pDir, projectileId), m_pellets(1), m_90(0.1f), m_pFaDef(pFaDef),
          m_a0(_mm_setzero_ps()), m_b0(_mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f)), m_c0(0)
    {
        m_d0[0] = 0;
    }
};
static_assert(offsetof(Unk_PelletSpawn, m_pellets) == 0x8c, "Unk_PelletSpawn");

// Attack info of the flames on a character: the object of sub_003c350 with kind 2 and the derived
// vtable g_147a168 (TU 36 area).  Further view of Unk_NetAttack, like Unk_BulletAttack above.
// [V 0x67bec8 .. 0x67c090]
struct Unk_BlastAttack
{
    void*              m_vptr;         // +0x000
    Unk_ProcessHandle  m_hAttacker;    // +0x008 [V]
    U8                 pad_18[0x88];
    U32                m_weaponId;     // +0x0a0 [V]
    U8                 pad_a4[0xc];
    U32                m_damage;       // +0x0b0 [V] set by ApplyTargetDamage
    U32                m_numPoints;    // +0x0b4 [V] 0
    U8                 pad_b8[0x7a0];
    Unk_WeaponUpgrades m_upgrades;     // +0x858 [V]
    U8                 pad_868[0x14];
    U32                m_87c;          // +0x87c [V] 0, then 0x5154ca0f (event or effect id)
    Unk_Vec4           m_880;          // +0x880 [V] start of the ray; stored unaligned from +0x87c on construction
    BoundFrame         m_frame;        // +0x890 [V] at the hit point
    U32                m_8f0;          // +0x8f0 [V] 1, then 4
    U32                m_8f4;          // +0x8f4 [V] 0, then 3
    float              m_radius;       // +0x8f8 [V] 1.0
    I32                m_8fc;          // +0x8fc [V] -1
    U64                m_900;          // +0x900 [V] 0
};
static_assert(offsetof(Unk_BlastAttack, m_upgrades) == 0x858, "Unk_BlastAttack");
static_assert(offsetof(Unk_BlastAttack, m_frame) == 0x890, "Unk_BlastAttack");
static_assert(offsetof(Unk_BlastAttack, m_900) == 0x900, "Unk_BlastAttack");
// ---- end play-2: ProcessWeapon ----

#endif // UNK_GAME_WEAPON_H
