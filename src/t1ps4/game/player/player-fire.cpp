// t1ps4/src/game/player/player-fire.cpp (TU 500, 0x4d1ae0..0x4d4e55, 58 functions).
// Reconstruction by play-9.  Path from the assert __FILE__ string in PlayerGetFireAnimBase and
// PushFireAnim.
//
// The player's fire controller (placeholder Unk_14bb338, named after its vtable; 0x290 bytes,
// allocated by the factory 0x4d2e30).  It derives from the move action controller of
// gamelib/player/moveactioncontroller.cpp (MoveActionController, unk/gamelib-player.h).
//   +0x128 fire layer set (Unk_FireLayers): five layers for the weapon's fire anim and five for a
//          second anim ('pGrenLayer' in the asserts); a shot takes the first free pair
//   +0x1a0 queue of up to two shot requests (slot 0x50 adds, 0x4d3e60 takes the first per update)
//   +0x210 shot tracker of TU 532
// Slot 0x50 queues a shot, slot 0x30 updates and fires it: 0x4d3e60 builds the shot record from
// the request, 0x4d41d0 fires the weapon (slot 0x6d0), plays the anim, counts the shot and sends
// the script events.  Roles [I].
//
// Vtable 0x14bb338 (36 slots): see the class.
//
// Names with evidence: PlayerGetFireAnimBase, PushFireAnim (assert function names); locals
// pFireLayer, pGrenLayer (assert texts).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <float.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/assert.h"
#include "unk/process.h"          // Process, Clock, events
#include "unk/game-object.h"      // Character, Unk_Targetable, sub_07dcc00
#include "unk/bound-frame.h"      // BoundFrame, Locator
#include "unk/simd-vec.h"
#include "unk/anim-layer.h"       // anim layers, Unk_AnimFadeParams, Unk_AnimOverlays
#include "unk/camera.h"           // sub_028c7d0, sub_074a020, sub_084b110
#include "unk/msg.h"              // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/render.h"           // MsgSetThreadChannel
#include "unk/ndlib-io.h"         // sub_0bca830
#include "unk/joint-modifiers.h"  // sub_0a74fc0
#include "unk/state-script.h"     // g_1642b90, sub_0777390
#include "unk/startup.h"          // g_156a480
#include "unk/movie.h"            // sub_0841560
#include "unk/common-audio.h"     // NpcAndNearestAlly, g_1565d90
#include "unk/game-ai.h"          // Unk_NpcManagerAccess, sub_0649970, sub_06c11b0
#include "unk/game-net.h"         // sub_067b840, g_15ffd10
#include "unk/game-weapon.h"      // weapon queries (TU 684)
#include "unk/gamelib-tasks.h"    // g_164a9c8
#include "unk/gamelib-player.h"   // MoveActionController, PlayerMoveSequencer, sub_07be4e0
#include "unk/game-player.h"

#define PLAYER_FIRE_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-fire.cpp"

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

bool g_15eaaa8;   // .bss
bool g_15eaaa9;   // .bss

enum { kNumFireLayers = 5 };   // INFERRED name, value [V]

// Anims of the player's weapon (sub_04a0f10).  Roles [I].
struct Unk_FireAnims
{
    StringId32 m_00;   // +0x00 [V] fire anim
    StringId32 m_04;   // +0x04 [V] fire anim of kind 5
    StringId32 m_08;   // +0x08 [V] second anim
    StringId32 m_0c;   // +0x0c [V] fire anim of kind 5 with g_15f5110 +0x98 set
    StringId32 m_10;   // +0x10 [V] second anim with g_15f5110 +0x98 set
};

// Fire layer set, 0x40 bytes.
struct Unk_FireLayers
{
    StringId32 m_fireLayer[kNumFireLayers];   // +0x00 [V]
    bool       m_fireUsed[kNumFireLayers];    // +0x14 [V]
    bool       m_kind5[kNumFireLayers];       // +0x19 [V] layer started for a weapon of kind 5
    U8         pad_1e[2];
    StringId32 m_grenLayer[kNumFireLayers];   // +0x20 [V]
    bool       m_grenUsed[kNumFireLayers];    // +0x34 [V]
    U8         pad_39[3];
    float      m_phase;                       // +0x3c [V] smallest phase of the playing layers, 1 when done

    Unk_FireLayers();
    void PushFireAnim(bool dry, void* pAnimControl, Character* pPlayer);
    void sub_04d27f0(int index, void* pAnimControl, float time);
    bool sub_04d2850() const;
    void sub_04d28a0(void* pAnimControl, Character* pPlayer);
    void sub_04d2c90(void* pAnimControl, float time);
    bool sub_04d2d60(void* pAnimControl) const;
    void FadeFire(int index, void* pAnimControl, float time);   // INFERRED: 0x4d27f0 as inlined
    void LowerOthers(int index, void* pAnimControl);            // INFERRED helper of PushFireAnim
};
static_assert(sizeof(Unk_FireLayers) == 0x40, "Unk_FireLayers size");

// Queued shot, 0x30 bytes [V 0x4d38b6].
struct Unk_FireRequest
{
    Unk_ProcessHandle m_hTarget;   // +0x00 [V] owner of the targetable
    Unk_Vec4          m_pos;       // +0x10 [V] aim point
    float             m_spread;    // +0x20 [V] role [I]
    U32               m_flags;     // +0x24 [V] 1 not aiming, 2 aiming, 8 far aim point, 0x10, 0x20 argument
    float             m_28;        // +0x28 [V]

    Unk_FireRequest() { m_hTarget.m_pRec = NULL; m_hTarget.m_id = 0; }
};

// View at the end of the shot record.
struct Unk_ShotView
{
    Locator m_loc;      // +0x00 [V] identity by default
    I32     m_screen;   // +0x20 [V]
};

// Shot record passed to the weapon's slot 0x6d0 (stack object of 0x4d3e60).
struct Unk_ShotInfo
{
    Unk_Vec4          m_pos;       // +0x00 [V] aim point
    Unk_Vec4          m_10;        // +0x10 [V] 0
    Unk_ProcessHandle m_hOwner;    // +0x20 [V] the player
    Unk_ProcessHandle m_30;        // +0x30 [V] none
    U32               m_40;        // +0x40 [V] 0
    U32               m_44;        // +0x44 [V] 0
    U32               m_48;        // +0x48 [V] 0
    U32               m_4c;        // +0x4c [V] 0
    float             m_spread;    // +0x50 [V] request +0x20
    float             m_54;        // +0x54 [V] request +0x28 (default 1)
    U16               m_flags;     // +0x58 [V]
    U8                pad_5a[6];
    Unk_ShotView      m_view;      // +0x60 [V]
    bool              m_hasView;   // +0x90 [V]
};
static_assert(offsetof(Unk_ShotInfo, m_hasView) == 0x90, "Unk_ShotInfo layout");

class Unk_14bb338 : public MoveActionController
{
public:
    Unk_14bb338();
    virtual ~Unk_14bb338();
    virtual void vf_10(Character* pOwner, PlayerMoveSequencer* pSequencer);
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);
    virtual void        vf_30();                 // +0x30 per-frame update
    virtual bool        vf_38();                 // +0x38 shot cooldown running
    virtual bool        vf_40();                 // +0x40
    virtual Unk_AiFrame vf_48();                 // +0x48 frame of the last shot
    virtual void        vf_50(Unk_Vec4 pos, Unk_Targetable* pTarget, bool b, float f);   // +0x50 queue a shot
    virtual void        vf_58(bool b);           // +0x58 queue a shot at the aim point
    virtual bool        vf_60();                 // +0x60
    virtual void        vf_68();                 // +0x68
    virtual void        vf_70();                 // +0x70
    virtual void        vf_78();                 // +0x78 clear the queue
    virtual I32         vf_80();                 // +0x80 queue length
    virtual void        vf_88();                 // +0x88 fire anim only
    virtual void        vf_90();                 // +0x90 dry fire
    virtual I32         vf_98();                 // +0x98
    virtual void        vf_a0();                 // +0xa0
    virtual void        vf_a8();                 // +0xa8
    virtual I32         vf_b0();                 // +0xb0
    virtual void        vf_b8();                 // +0xb8
    virtual float       vf_c0();                 // +0xc0
    virtual float       vf_c8();                 // +0xc8
    virtual float       vf_d0();                 // +0xd0
    virtual float       vf_d8();                 // +0xd8
    virtual void        vf_e0();                 // +0xe0
    virtual float       vf_e8();                 // +0xe8
    virtual bool        vf_f0();                 // +0xf0
    virtual void        vf_f8(float time);       // +0xf8 fade the fire layers
    virtual void        vf_100();                // +0x100
    virtual void        vf_108();                // +0x108 reset
    virtual bool        vf_110();                // +0x110 fire held
    virtual bool        vf_118();                // +0x118

    void sub_04d3e60();
    void sub_04d41d0(const Unk_ShotInfo* pInfo, const Unk_FireRequest* pRequest);
    bool sub_04d48f0();
    void sub_04d4a50(Process* pWeapon);
    bool sub_04d4d90();

    Process* Weapon() const { return UNK_VCALL(Process*, m_pOwner, 0x718)(m_pOwner); }
    Unk_PlayerJoypad* Joypad() const { return (Unk_PlayerJoypad*)((U8*)m_pOwner + 0x1cb0); }
    I32 Screen() const { return UNK_AT(I32, m_pOwner, 0x27d4); }

    Unk_FireLayers  m_layers;         // +0x128 [V]
    float           m_168;            // +0x168 [V] time until the next dry fire
    bool            m_16c;            // +0x16c [V] dry fire anim playing [I]
    I32             m_170;            // +0x170 [V] shots fired
    I32             m_174;            // +0x174 [V] counter of slots 0xa8..0xb8
    I32             m_178;            // +0x178 [V] global frame of the last held trigger
    I32             m_17c;            // +0x17c [V] frame of the last shot
    float           m_180;            // +0x180 [V]
    float           m_184;            // +0x184 [V]
    float           m_188;            // +0x188 [V] shot cooldown
    bool            m_18c;            // +0x18c [V]
    bool            m_18d;            // +0x18d [V]
    bool            m_18e;            // +0x18e [V] trigger held this frame
    bool            m_18f;            // +0x18f [V] bit 5 of the last request
    I32             m_190;            // +0x190 [V] frame limit of slots 0x60..0x70
    Unk_FireRequest m_requests[2];    // +0x1a0 [V]
    I32             m_numRequests;    // +0x200 [V]
    Unk_051fb80     m_tracker;        // +0x210 [V]
};
static_assert(offsetof(Unk_14bb338, m_requests) == 0x1a0, "Unk_14bb338 layout");
static_assert(sizeof(Unk_14bb338) == 0x290, "Unk_14bb338 size");

// Overlay set table of the anim control (+0x48).
static inline Unk_AnimOverlays* Overlays(void* pAnimControl)
{
    return UNK_AT(Unk_AnimOverlays*, pAnimControl, 0x48);
}

static inline const Unk_CameraConfig* AimCameraConfig()
{
    return (const Unk_CameraConfig*)g_158a9b0;
}

// Event without parameters from no sender (the response is dropped).
static inline void SendEmptyEvent(StringId32 msg, Unk_ProcessHandleRec* pRec, U32 id)
{
    Unk_BoxedValue v0, v1, v2, v3, ret;
    v0.m_value = 0; v0.m_type = 0;
    v1.m_value = 0; v1.m_type = 0;
    v2.m_value = 0; v2.m_type = 0;
    v3.m_value = 0; v3.m_type = 0;
    sub_0a71ca0(&ret, NULL, 0, msg, pRec, id, &v0, &v1, &v2, &v3);
}

static inline void BroadcastId(StringId32 msg, U32 id)
{
    Unk_BoxedValue v0, v1, v2, v3;
    *(U32*)&v0.m_value = id;   // only the low dword is written [V]
    v0.m_type = 3;
    v1.m_value = 0; v1.m_type = 0;
    v2.m_value = 0; v2.m_type = 0;
    v3.m_value = 0; v3.m_type = 0;
    sub_0777390(&g_1642b90, msg, &v0, &v1, &v2, &v3);
}

// @func 0x004d1ae0
bool sub_04d1ae0(I32 screen)
{
    const Unk_CameraConfig* pConfig = AimCameraConfig();
    CameraControl* pCamera = sub_028c7d0(screen, &pConfig);
    return pCamera != NULL ? UNK_VCALL(bool, pCamera, 0x1f0)(pCamera) : false;
}

// @func 0x004d1b20
bool sub_04d1b20(I32 screen)
{
    const Unk_CameraConfig* pConfig = AimCameraConfig();
    return sub_028c7d0(screen, &pConfig) != NULL;
}

// @func 0x004d1b50
U32 sub_04d1b50(Character* pPlayer)
{
    return UNK_AT(U32, sub_09fa7b0(sub_07dcc00(pPlayer)), 0x118);
}

// @func 0x004d1b70
// Fire anim of the player's weapon, before the overlay remap.
StringId32 PlayerGetFireAnimBase(Character* pPlayer)
{
    const Unk_FireAnims* pAnims = (const Unk_FireAnims*)sub_04a0f10(pPlayer);
    switch (sub_04a12f0(pPlayer)) {
    case 1: case 2: case 3: case 4: case 11: case 13:
        return pAnims->m_00;
    case 0: case 6: case 9: case 10:
        return 0;
    case 5:
        if (g_15f5110[0x98] && pAnims->m_0c != 0) {
            g_15f5110[0xdc] = 1;
            return pAnims->m_0c;
        }
        g_15f5110[0xdc] = 0;
        return pAnims->m_04;
    default:
        RECON_ASSERTF(0, "0", PLAYER_FIRE_FILE, "PlayerGetFireAnimBase", 0x70,
                      "Invalid weapon type %d!", sub_04a12f0(pPlayer));
        return 0;
    }
}

// @func 0x004d1c60
StringId32 sub_04d1c60(Character* pPlayer, StringId32 animId)
{
    return Overlays(sub_07dcc00(pPlayer))->sub_09eea90(animId);
}

// @func 0x004d1c80
Unk_9f99e0_Entry* sub_04d1c80(Character* pPlayer)
{
    void* pAnimControl = sub_07dcc00(pPlayer);
    return sub_09f99e0(pAnimControl, PlayerGetFireAnimBase(pPlayer));
}

// @func 0x004d1cb0
// Fire anim after the overlay remap.
StringId32 sub_04d1cb0(Character* pPlayer)
{
    const StringId32 animId = PlayerGetFireAnimBase(pPlayer);
    return Overlays(sub_07dcc00(pPlayer))->sub_09eea90(animId);
}

// @func 0x004d1ce0
// Store both fire anims in the anim state data (+0x114, +0x118).
void sub_04d1ce0(Character* pPlayer)
{
    Unk_9fa7b0_Data* pData = sub_09fa7b0(sub_07dcc00(pPlayer));
    const Unk_FireAnims* pAnims = (const Unk_FireAnims*)sub_04a0f10(pPlayer);
    UNK_AT(U32, pData, 0x114) = sub_04d1cb0(pPlayer);
    // Q14: if/else with a store in each arm, so each arm loads its own value (a ?: selects the
    // member address first).
    if (g_15f5110[0x98] && pAnims->m_0c != 0)
        UNK_AT(U32, pData, 0x118) = pAnims->m_10;
    else
        UNK_AT(U32, pData, 0x118) = pAnims->m_08;
}

// @func 0x004d1d60
void sub_04d1d60(Character* pPlayer, float speed)
{
    UNK_AT(float, sub_09fa7b0(sub_07dcc00(pPlayer)), 0x11c) = speed;
}

// @func 0x004d1d90
float sub_04d1d90(Character* pPlayer)
{
    return UNK_AT(float, sub_09fa7b0(sub_07dcc00(pPlayer)), 0x11c);
}

// @func 0x004d1db0 sym=_ZN14Unk_FireLayersC2Ev
// @func 0x004d1e10 sym=_ZN14Unk_FireLayersC1Ev
Unk_FireLayers::Unk_FireLayers()
{
    static const StringId32 s_fire[kNumFireLayers] = { 0x66ae73e1, 0x626f6e56, 0x6f2c488f, 0x6bed5538, 0x75aa053d };
    static const StringId32 s_gren[kNumFireLayers] = { 0x750e440f, 0x71cf59b8, 0x7c8c7f61, 0x784d62d6, 0x660a32d3 };
    for (int i = 0; i < kNumFireLayers; ++i) {
        m_fireLayer[i] = s_fire[i];
        m_fireUsed[i] = false;
        m_grenLayer[i] = s_gren[i];
        m_grenUsed[i] = false;
    }
    m_phase = 1.0f;
}

// Every other used layer pair drops to priorities 0x7e / 0x7f.
inline void Unk_FireLayers::LowerOthers(int index, void* pAnimControl)
{
    for (int i = 0; i < kNumFireLayers; ++i) {
        if (i == index)
            continue;
        if (m_fireUsed[i])
            sub_09fb590(pAnimControl, m_fireLayer[i], 0x7e);
        if (m_grenUsed[i])
            sub_09fb590(pAnimControl, m_grenLayer[i], 0x7f);
    }
}

static inline void InitPushParams(Unk_AnimFadeParams& params)
{
    params.m_a0 = 0.0f;
    params.m_a4 = 0.0f;
    params.m_a8 = 0.0f;
    params.m_c8 = 1;
    params.m_hasApRef = 0;
    params.m_c9_9 = 0;
}

// @func 0x004d1e70
// Start the fire anim of the player's weapon on the first free layer pair.  `dry` selects the
// other anim state (dry fire [I]).
void Unk_FireLayers::PushFireAnim(bool dry, void* pAnimControl, Character* pPlayer)
{
    if (g_15eaaa9)
        return;
    sub_04d1ce0(pPlayer);
    const StringId32 animId = sub_04d1cb0(pPlayer);
    if (animId == 0)
        return;

    void* pWeapon = UNK_VCALL(void*, pPlayer, 0x718)(pPlayer);
    float fadeTime = 0.0f;
    bool scaleSpeed = true;
    StringId32 state = 0xe22b2ce1;
    if (!dry) {
        state = 0xd310396d;
        if (pWeapon != NULL && sub_06c17c0(pWeapon)) {
            // Keep a layer that already plays the anim.
            for (int i = 0; i < kNumFireLayers; ++i) {
                if (!m_fireUsed[i])
                    continue;
                Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_fireLayer[i]);
                if (pLayer == NULL)
                    continue;
                Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
                if (pInst != NULL && sub_09b6a20(pInst) == animId)
                    return;
            }
            state = 0x50c0bfaa;
            fadeTime = 0.2f;
            scaleSpeed = false;
        }
    }

    int index = 0;
    while (index < kNumFireLayers && m_fireUsed[index])
        ++index;
    if (index == kNumFireLayers)
        return;

    if (sub_04a12f0(pPlayer) == 5) {
        AnimLayer* pFireLayer = sub_09f9540(pAnimControl, m_fireLayer[index], 1, 0x80);
        RECON_ASSERT(pFireLayer, "pFireLayer", PLAYER_FIRE_FILE, "PushFireAnim", 0x105);
        sub_09f5120(pFireLayer, 1.0f, 0.2f, 1);
        LowerOthers(index, pAnimControl);
        if (UNK_AT(U32, sub_09fa7b0(sub_07dcc00(pPlayer)), 0x118) != 0) {
            AnimLayer* pGrenLayer = sub_09f9540(pAnimControl, m_grenLayer[index], 2, 0x81);
            RECON_ASSERT(pGrenLayer, "pGrenLayer", PLAYER_FIRE_FILE, "PushFireAnim", 0x117);
            sub_09f5120(pGrenLayer, 1.0f, 0.2f, 1);
            Unk_AnimFadeParams params;
            InitPushParams(params);
            sub_09cd0d0((Unk_AnimStateLayer*)pGrenLayer, 0xee5237a0, &params);
            m_grenUsed[index] = true;
            m_phase = 0.0f;
        }
        m_kind5[index] = true;
    } else {
        AnimLayer* pFireLayer = sub_09f9540(pAnimControl, m_fireLayer[index], 2, 0x80);
        RECON_ASSERT(pFireLayer, "pFireLayer", PLAYER_FIRE_FILE, "PushFireAnim", 0x122);
        const float target = sub_09fa7b0(pAnimControl)->m_dc > 0.2f ? 0.5f : 1.0f;
        sub_09f5120(pFireLayer, target, fadeTime, 1);
        m_kind5[index] = false;
        LowerOthers(index, pAnimControl);
    }

    Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_fireLayer[index]);
    Unk_AnimFadeParams params;
    InitPushParams(params);
    sub_09cd0d0(pLayer, state, &params);
    sub_04d1d60(pPlayer, 1.0f);

    if (pWeapon != NULL && scaleSpeed && !sub_06c1310(pWeapon) && !UNK_VCALL(bool, pWeapon, 0x6c8)(pWeapon)) {
        const U32 kind = sub_04a12f0(pPlayer);
        if (kind == 1 || kind == 3 || kind == 11) {
            // Fit the anim into the time between two shots.
            const Unk_9f99e0_Entry* pAnim = sub_09f99e0(sub_07dcc00(pPlayer), animId);
            if (pAnim != NULL) {
                const Unk_9f99e0_Clip* pClip = pAnim->field_28;
                const float length = (float)(I32)pClip->field_22 * pClip->field_2c;
                void* p1098 = UNK_AT(void*, pPlayer, 0x1098);
                const float shotTime = UNK_VCALL(float, p1098, 0xe8)(p1098);
                sub_04d1d60(pPlayer, length / (shotTime > 0.01f ? shotTime : 0.01f));
            }
        }
    }
    m_fireUsed[index] = true;
    m_phase = 0.0f;
}

inline void Unk_FireLayers::FadeFire(int index, void* pAnimControl, float time)
{
    sub_09c6e90(sub_09fa9e0(pAnimControl, m_fireLayer[index]), time, 1);
    sub_09fb590(pAnimControl, m_fireLayer[index], 0x7e);
    m_phase = 1.0f;
}

// @func 0x004d27f0
void Unk_FireLayers::sub_04d27f0(int index, void* pAnimControl, float time)
{
    FadeFire(index, pAnimControl, time);
}

// @func 0x004d2850
// A layer started for a weapon of kind 5 is in use.
bool Unk_FireLayers::sub_04d2850() const
{
    for (int i = 0; i < kNumFireLayers; ++i)
        if (m_fireUsed[i] && m_kind5[i])
            return true;
    return false;
}

// @func 0x004d28a0
// Per-frame update: fades finished layers out, releases the ones that are gone and recomputes
// m_phase.
void Unk_FireLayers::sub_04d28a0(void* pAnimControl, Character* pPlayer)
{
    void* pWeapon = UNK_VCALL(void*, pPlayer, 0x718)(pPlayer);
    if (pWeapon != NULL && sub_06c17c0(pWeapon)) {
        if (UNK_VCALL(bool, pWeapon, 0x6e8)(pWeapon))
            return;
        m_phase = 1.0f;
        for (int i = 0; i < kNumFireLayers; ++i) {
            if (m_fireUsed[i]) {
                Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_fireLayer[i]);
                if (pLayer != NULL) {
                    Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
                    if (pInst != NULL)
                        pInst->sub_09e2e50();   // result unused [V 0x4d293a]
                    FadeFire(i, pAnimControl, 0.2f);
                } else {
                    m_fireUsed[i] = false;
                }
            }
            if (m_grenUsed[i]) {
                Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_grenLayer[i]);
                if (pLayer != NULL) {
                    Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
                    const float phase = pInst != NULL ? pInst->sub_09e2e50() : 0.0f;
                    if (phase == 1.0f && sub_09c6e50(pLayer) > 0.0f) {
                        sub_09c6e90(pLayer, 0.2f, 1);
                        sub_09fb590(pAnimControl, m_grenLayer[i], 0x7f);
                    } else {
                        m_phase = m_phase < phase ? m_phase : phase;
                    }
                } else {
                    m_grenUsed[i] = false;
                }
            }
        }
    } else {
        const float oldPhase = m_phase;
        m_phase = 1.0f;
        const float defPhase = oldPhase > 0.0f ? 1.0f : 0.0f;
        for (int i = 0; i < kNumFireLayers; ++i) {
            if (m_fireUsed[i]) {
                Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_fireLayer[i]);
                if (pLayer != NULL) {
                    Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
                    const float phase = pInst != NULL ? pInst->sub_09e2e50() : defPhase;
                    if (phase == 1.0f && sub_09c6e50(pLayer) > 0.0f)
                        FadeFire(i, pAnimControl, 0.2f);
                    else
                        m_phase = m_phase < phase ? m_phase : phase;
                } else {
                    m_fireUsed[i] = false;
                }
            }
            if (m_grenUsed[i]) {
                Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_grenLayer[i]);
                if (pLayer != NULL) {
                    Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
                    const float phase = pInst != NULL ? pInst->sub_09e2e50() : 0.0f;
                    if (phase == 1.0f && sub_09c6e50(pLayer) > 0.0f) {
                        sub_09c6e90(pLayer, 0.2f, 1);
                        sub_09fb590(pAnimControl, m_grenLayer[i], 0x7f);
                    } else {
                        m_phase = m_phase < phase ? m_phase : phase;
                    }
                } else {
                    m_grenUsed[i] = false;
                }
            }
        }
    }
    if (g_15eaaa8) {
        MsgSetThreadChannel(2);
        sub_0c84640("WeaponFireAnimSpeed: %.3f\n", (double)sub_04d1d90(pPlayer));
    }
}

// @func 0x004d2c90
// Fade every used layer out.
void Unk_FireLayers::sub_04d2c90(void* pAnimControl, float time)
{
    for (int i = 0; i < kNumFireLayers; ++i) {
        if (m_fireUsed[i] && sub_09fa100(pAnimControl, m_fireLayer[i]) != NULL)
            FadeFire(i, pAnimControl, time);
        if (m_grenUsed[i]) {
            Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_grenLayer[i]);
            if (pLayer != NULL) {
                sub_09c6e90(pLayer, time, 1);
                sub_09fb590(pAnimControl, m_grenLayer[i], 0x7f);
            }
        }
    }
    m_phase = 1.0f;
}

// @func 0x004d2d60
// A used layer has not reached the end of its anim.
bool Unk_FireLayers::sub_04d2d60(void* pAnimControl) const
{
    for (int i = 0; i < kNumFireLayers; ++i) {
        if (m_fireUsed[i]) {
            Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_fireLayer[i]);
            if (pLayer != NULL) {
                Unk_AnimStateInstance* pInst = sub_09fbd50(pLayer);
                if (pInst == NULL || pInst->sub_09e2e50() < 1.0f)
                    return true;
            }
        }
        if (m_grenUsed[i]) {
            Unk_AnimStateLayer* pLayer = sub_09fa100(pAnimControl, m_grenLayer[i]);
            if (pLayer != NULL) {
                if (sub_09fbd50(pLayer) == NULL || sub_09fbd50(pLayer)->sub_09e2e50() < 1.0f)
                    return true;
            }
        }
    }
    return false;
}

inline Unk_14bb338::Unk_14bb338() : m_178(0), m_17c(0), m_190(0)
{
    sub_051fb80(&m_tracker);
}

// @func 0x004d2e30
// Factory.
Unk_14bb338* sub_04d2e30()
{
    return new Unk_14bb338;
}

// @func 0x004d2f40 sym=_ZN11Unk_14bb338D1Ev
// @func 0x004d2f60 sym=_ZN11Unk_14bb338D0Ev
Unk_14bb338::~Unk_14bb338()
{
}

// @func 0x004d2f90
void Unk_14bb338::vf_10(Character* pOwner, PlayerMoveSequencer* pSequencer)
{
    MoveActionController::vf_10(pOwner, pSequencer);
    m_168 = -1.0f;
    m_190 = 0x70000000;
    m_16c = false;
    m_170 = 0;
    m_174 = 0;
    m_180 = 0.0f;
    m_184 = 0.0f;
    m_188 = 0.0f;
    m_18c = false;
    m_18d = false;
    m_18e = false;
    m_18f = false;
    m_178 = sub_0a74fc0()->m_frame;
    m_17c = (I32)0xc0000000;
    vf_78();
}

// @func 0x004d3000
void Unk_14bb338::vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    MoveActionController::vf_18(delta, lo, hi);
}

// @func 0x004d3010
void Unk_14bb338::vf_30()
{
    Process* pWeapon = Weapon();
    sub_051fbb0(&m_tracker, m_pOwner);
    sub_04d3e60();

    if (pWeapon != NULL && (!sub_06c1730(pWeapon) || sub_06c1850(pWeapon))) {
        if (sub_07be4e0(Joypad(), 0x85b15733, false) || vf_118())
            m_18e = true;
    } else if (sub_07be4e0(Joypad(), 0x4f2051e6, false)) {
        void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
        if (UNK_VCALL(bool, p1088, 0x2c8)(p1088)) {
            void* p1090 = UNK_AT(void*, m_pOwner, 0x1090);
            bool skip = UNK_VCALL(bool, p1090, 0x98)(p1090);
            if (skip) {
                void* p10a8 = UNK_AT(void*, m_pOwner, 0x10a8);
                skip = UNK_VCALL(bool, p10a8, 0x98)(p10a8);
            }
            if (!skip)
                m_18e = true;
        }
    }

    m_188 -= GetProcessDeltaTime();
    m_168 -= GetProcessDeltaTime();

    const void* pSettings = sub_04a1310(m_pOwner);
    if (pSettings != NULL) {
        if (m_18e) {
            m_18e = false;
            m_180 += GetProcessDeltaTime();
            m_184 += GetProcessDeltaTime() * UNK_AT(float, pSettings, 0xf8) / UNK_AT(float, pSettings, 0xf0);
            const I32 now = sub_0a74fc0()->m_frame;
            m_178 = now;
            if (g_15dee08[0x32]) {
                Process* p = sub_067b840(pWeapon);
                if (p != NULL && (UNK_AT(I32, p, 0x9b0) > 0 || sub_06c0f30(p) == 0x6c1ec28e
                                  || sub_06c0f30(p) == 0x94b0435b)) {
                    UNK_AT(I32, m_pOwner, 0x5f8) = g_156a480->field_250;
                } else {
                    const I32 frame = g_156a480->field_250;
                    UNK_AT(I32, m_pOwner, 0x5f8) = frame;
                    UNK_AT(I32, m_pOwner, 0x5f4) = frame;
                }
            } else {
                UNK_AT(I32, m_pOwner, 0x5f8) = now;
                UNK_AT(I32, m_pOwner, 0x5f4) = now;
            }
        } else {
            float delay = 0.0f;
            if (pWeapon != NULL && !sub_06c1850(pWeapon))
                delay = UNK_VCALL(float, pWeapon, 0x720, I32)(pWeapon, 0);
            Clock* pClock = sub_0a74fc0();
            if (pWeapon != NULL && (float)(pClock->m_frame - m_178) / 300.0f > delay
                && UNK_VCALL(I32, pWeapon, 0x6f0)(pWeapon) <= 0) {
                m_180 = 0.0f;
                m_184 -= GetProcessDeltaTime();
                if (m_184 < 0.0f)
                    m_184 = 0.0f;
            } else {
                m_180 += GetProcessDeltaTime();
                m_184 += GetProcessDeltaTime() * UNK_AT(float, pSettings, 0xf8) / UNK_AT(float, pSettings, 0xf0);
            }
        }
    }

    m_layers.sub_04d28a0(sub_07dcc00(m_pOwner), m_pOwner);
    if (m_18c && m_layers.m_phase >= 1.0f) {
        m_18c = false;
        vf_f8(0.2f);
        void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
        UNK_VCALL(void, p1088, 0x350)(p1088);
    } else if (m_18d && m_layers.m_phase >= 1.0f) {
        m_18d = false;
        vf_f8(0.2f);
        void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
        UNK_VCALL(void, p1088, 0x320, Process*)(p1088, pWeapon);
    }
}

// @func 0x004d3430
bool Unk_14bb338::vf_38()
{
    return m_188 > 0.0f;
}

// @func 0x004d3450
bool Unk_14bb338::vf_40()
{
    return m_layers.m_phase >= 0.75f && !m_18c && !m_18d;
}

// @func 0x004d3480
Unk_AiFrame Unk_14bb338::vf_48()
{
    Unk_AiFrame frame;
    frame.m_value = m_17c;
    return frame;
}

// @func 0x004d3490
// Queue a shot at pos.  While the button 0x85b15733 is held, slot 0x110 has to agree.
void Unk_14bb338::vf_50(Unk_Vec4 pos, Unk_Targetable* pTarget, bool b, float f)
{
    if (sub_07be4e0(Joypad(), 0x85b15733, false) && !vf_110())
        return;
    Process* pWeapon = Weapon();
    if (pWeapon == NULL)
        return;
    void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    UNK_VCALL(void, p1088, 0x328)(p1088);
    p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (!UNK_VCALL(bool, p1088, 0x2c8)(p1088) || !sub_04d48f0())
        return;

    const Unk_Vec4 aimPos = pos;
    const U32 base = (U32)b << 5;
    U32 flags;
    float spread;
    if (sub_04a5320(Screen())) {
        spread = g_15e1f70[(U32)Screen()].m_129 ? 0.0f : vf_d0();
        flags = base | 2;
        const U32 kind = sub_06c11b0(pWeapon);
        const Locator camera = sub_074a020(Screen());
        const __m128 d = _mm_sub_ps(camera.m_pos.m, pos.m);
        const float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(d, d)))));
        if (dist > 2.8f && !sub_04ab1d0(Screen()))
            flags = base | 0xa;
        SendEmptyEvent(0x7643efc8, g_164a9c8.m_pRec, g_164a9c8.m_id);
        if (kind != 0xd)
            flags |= 0x10;
    } else {
        flags = base | 1;
        const void* pSettings = sub_06c1070(pWeapon);
        if (pSettings == NULL) {
            spread = 0.0f;
        } else {
            const U32 state = sub_0a7f240(m_pOwner);
            if (state == 0x6a3a8c4c || state == 0x5ec9a3e7) {
                spread = pTarget != NULL ? UNK_AT(float, pSettings, 0x114) : UNK_AT(float, pSettings, 0x118);
            } else {
                const __m128 v = _mm_loadu_ps(&UNK_AT(float, m_pOwner, 0x1e90));
                const float speed = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(v, v)))));
                spread = speed > 0.5f ? UNK_AT(float, pSettings, 0x100) : UNK_AT(float, pSettings, 0x108);
            }
        }
    }

    if (UNK_VCALL(I32, pWeapon, 0x6b8)(pWeapon) <= 0) {
        vf_90();
        return;
    }
    const U32 state = sub_0a7f240(m_pOwner);
    if (state == 0xb713a9fd || state == 0x50b12ba3 || state == 0xc388fdab)
        sub_04f4e00(g_0015eed78, 1, 0x751de911, sub_06c0f30(pWeapon));
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pTarget != NULL) {
        Process* pOwner = pTarget->sub_07b0b00();
        if (pOwner != NULL) {
            pRec = pOwner->m_pHandle;
            id = pOwner->field_8c;
        }
    }
    if (m_numRequests < 2) {
        Unk_FireRequest& request = m_requests[m_numRequests];
        request.m_hTarget.m_pRec = pRec;
        request.m_hTarget.m_id = id;
        request.m_pos = aimPos;
        request.m_spread = spread;
        request.m_flags = flags;
        request.m_28 = f;
        ++m_numRequests;
    }
}

// @func 0x004d3920
void Unk_14bb338::vf_58(bool b)
{
    uint64_t target = 0;
    const Unk_Vec4 pos = sub_0510ec0(UNK_AT(void*, m_pOwner, 0x1090), &target);
    vf_50(pos, (Unk_Targetable*)target, b, 1.0f);
}

// @func 0x004d3990
bool Unk_14bb338::vf_60()
{
    return GetContextProcess()->field_b0->m_frame > m_190;
}

// @func 0x004d39c0
void Unk_14bb338::vf_68()
{
    m_190 = GetContextProcess()->field_b0->m_frame + 75;
}

// @func 0x004d39f0
void Unk_14bb338::vf_70()
{
    m_190 = 0x70000000;
}

// @func 0x004d3a00
void Unk_14bb338::vf_78()
{
    __builtin_memset((void*)m_requests, 0, sizeof(m_requests));
    m_numRequests = 0;
}

// @func 0x004d3a30
I32 Unk_14bb338::vf_80()
{
    return m_numRequests;
}

// @func 0x004d3a40
void Unk_14bb338::vf_88()
{
    if (Weapon() == NULL)
        return;
    struct { U32 value; U32 unk; } value;      // 8-byte slots; the second words are never
    struct { I32 value; U32 unk; } duration;   // written [V 0x4d3a82]
    value.value = 0;
    duration.value = 0x78;
    sub_0bca830(0x4fe0b510, (U32*)(g_15f5110 + 0x228), &value.value, 0xc8, &duration.value, 1.0f);
    m_layers.PushFireAnim(false, sub_07dcc00(m_pOwner), m_pOwner);
    Character* pOwner = m_pOwner;
    pOwner->field_5b0 = pOwner->field_b0->m_frame;
    ++pOwner->field_5ac;
}

// @func 0x004d3af0
void Unk_14bb338::vf_90()
{
    Process* pWeapon = Weapon();
    if (pWeapon != NULL && m_168 < 0.0f) {
        UNK_VCALL(void, pWeapon, 0x700)(pWeapon);
        m_168 = 0.3f;
        sub_04d4a50(pWeapon);
    }
}

// @func 0x004d3b50
I32 Unk_14bb338::vf_98()
{
    return m_170;
}

// @func 0x004d3b60
void Unk_14bb338::vf_a0()
{
    m_170 = 0;
}

// @func 0x004d3b70
void Unk_14bb338::vf_a8()
{
    ++m_174;
}

// @func 0x004d3b80
I32 Unk_14bb338::vf_b0()
{
    return m_174;
}

// @func 0x004d3b90
void Unk_14bb338::vf_b8()
{
    m_174 = 0;
}

// @func 0x004d3ba0
float Unk_14bb338::vf_c0()
{
    return m_180;
}

// @func 0x004d3bb0
float Unk_14bb338::vf_c8()
{
    return m_184;
}

// @func 0x004d3bc0
float Unk_14bb338::vf_d0()
{
    return sub_0520260(&m_tracker);
}

// @func 0x004d3bd0
float Unk_14bb338::vf_d8()
{
    return sub_0520250(&m_tracker);
}

// @func 0x004d3be0
void Unk_14bb338::vf_e0()
{
    Process* pWeapon = Weapon();
    if (pWeapon != NULL)
        UNK_VCALL(void, pWeapon, 0x700)(pWeapon);
}

// @func 0x004d3c10
float Unk_14bb338::vf_e8()
{
    return m_188;
}

// @func 0x004d3c20
bool Unk_14bb338::vf_f0()
{
    return m_168 < -0.3f;
}

// @func 0x004d3c40
void Unk_14bb338::vf_f8(float time)
{
    m_layers.sub_04d2c90(sub_07dcc00(m_pOwner), time);
}

// @func 0x004d3c80
void Unk_14bb338::vf_100()
{
    if (m_18c || m_18d)
        return;
    Process* pWeapon = Weapon();
    if (pWeapon != NULL && sub_06c11b0(pWeapon) == 0xd)
        return;
    vf_f8(0.2f);
}

// @func 0x004d3cf0
void Unk_14bb338::vf_108()
{
    vf_f8(0.0f);
    m_16c = false;
    m_188 = -10.0f;
    m_18c = false;
    m_18d = false;
    m_168 = 0.3f;
}

// @func 0x004d3d40
bool Unk_14bb338::vf_110()
{
    Process* pWeapon = Weapon();
    if (pWeapon == NULL)
        return false;
    if (!sub_06c13d0(pWeapon))
        return false;
    if (!sub_04d4d90())
        return false;
    if (sub_06c1850(pWeapon))
        return vf_118();
    // Q14: one call per button (the original tests sub_06c1730 before reading the joypad, and
    // the two calls share one call site with the id as the only difference).
    if (sub_06c1730(pWeapon))
        return sub_07be4e0(Joypad(), 0x4f2051e6, false);
    return sub_07be4e0(Joypad(), 0x85b15733, false);
}

// @func 0x004d3dd0
// Weapons of sub_06c1850: with the button held and slot 0x6f0 at zero or below, slot 0x6f8 runs first.
bool Unk_14bb338::vf_118()
{
    Process* pWeapon = Weapon();
    if (pWeapon != NULL && sub_06c1850(pWeapon)) {
        bool test;
        if (sub_07be4e0(Joypad(), 0x85b15733, false)) {
            if (UNK_VCALL(I32, pWeapon, 0x6f0)(pWeapon) <= 0)
                UNK_VCALL(void, pWeapon, 0x6f8)(pWeapon);
            test = true;
        } else {
            test = UNK_VCALL(I32, pWeapon, 0x6b8)(pWeapon) != 0;
        }
        if (test)
            return UNK_VCALL(I32, pWeapon, 0x6f0)(pWeapon) > 0;
    }
    return false;
}

// @func 0x004d3e60
// Fire the first queued request.
void Unk_14bb338::sub_04d3e60()
{
    if (m_numRequests <= 0)
        return;
    Process* pWeapon = Weapon();
    if (pWeapon == NULL || UNK_VCALL(I32, pWeapon, 0x6b8)(pWeapon) <= 0) {
        vf_78();
        return;
    }
    void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    bool skip = UNK_VCALL(bool, p1088, 0x208)(p1088);
    if (skip) {
        void* p1090 = UNK_AT(void*, m_pOwner, 0x1090);
        skip = UNK_VCALL(bool, p1090, 0x98)(p1090);
    }
    if (!skip) {
        void* p10a8 = UNK_AT(void*, m_pOwner, 0x10a8);
        if (UNK_VCALL(bool, p10a8, 0x98)(p10a8))
            m_18e = true;
    }
    p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (!UNK_VCALL(bool, p1088, 0x2c8)(p1088))
        return;

    ++m_170;
    Unk_FireRequest& request = m_requests[0];
    Unk_ShotInfo info;
    info.m_pos.m = _mm_setzero_ps();
    info.m_10.m = _mm_setzero_ps();
    Character* pOwner = m_pOwner;
    if (pOwner != NULL) {
        info.m_hOwner.m_pRec = pOwner->m_pHandle;
        info.m_hOwner.m_id = pOwner->field_8c;
    } else {
        info.m_hOwner.m_pRec = NULL;
        info.m_hOwner.m_id = 0;
    }
    info.m_30.m_pRec = NULL;
    info.m_30.m_id = 0;
    info.m_40 = 0;
    info.m_44 = 0;
    info.m_48 = 0;
    info.m_54 = 1.0f;
    info.m_view.m_loc.m_pos.m = _mm_setzero_ps();
    info.m_view.m_loc.m_rot.m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    info.m_view.m_screen = 0;
    info.m_hasView = false;
    info.m_pos = request.m_pos;
    info.m_spread = request.m_spread;
    info.m_4c = 0;
    // Bits 1, 3 and 5 are always set; bits 0, 9, 10 come from request bits 4, 0, 1
    // [V 0x4d3fe7..0x4d4024].
    info.m_flags = (U16)(((request.m_flags >> 4) & 1) + (((request.m_flags & 1) << 9) | ((request.m_flags & 2) << 9))
                         + 0x2a);
    const bool b = sub_04d1ae0(UNK_AT(I32, pOwner, 0x27d4));
    info.m_flags = (U16)((info.m_flags & 0xe7ff) | ((U32)b << 12) | ((request.m_flags & 8) << 8));
    info.m_54 = request.m_28;
    info.m_view.m_loc = sub_074a020(Screen());
    info.m_view.m_screen = Screen();
    info.m_hasView = true;

    if (sub_06c11b0(pWeapon) == 0xd)
        sub_084b110(Screen(), 0xceb76c01, false, 1.0f, -1.0f);
    else if (sub_06c0f30(pWeapon) == 0xbae7bafd)
        sub_084b110(Screen(), 0xd45c1d91, false, 1.0f, -1.0f);
    else
        sub_074f8a0(Screen());

    sub_04d41d0(&info, &request);
    if (m_numRequests > 0) {
        --m_numRequests;
        for (U32 i = 0; i < (U32)m_numRequests; ++i)
            m_requests[i] = m_requests[i + 1];
    }
}

// @func 0x004d41d0
void Unk_14bb338::sub_04d41d0(const Unk_ShotInfo* pInfo, const Unk_FireRequest* pRequest)
{
    Process* pWeapon = Weapon();
    if (pWeapon == NULL)
        return;
    BroadcastId(0x87ae48e1, sub_06c0f30(pWeapon));
    const void* pDef = sub_06c0f40(pWeapon);
    if (pDef != NULL)
        LookupPointer(UNK_AT(U32, pDef, 0x120));   // result unused [V 0x4d4285]
    m_168 = 0.3f;
    void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (!UNK_VCALL(bool, p1088, 0x2c8)(p1088))
        return;
    m_16c = false;
    bool any;
    {
        Unk_NpcManagerAccess access;
        any = sub_00d26e0(access.m_pMgr, m_pOwner);
    }
    if (any)
        SendEmptyEvent(0x1d6b5be4, g_164a9c8.m_pRec, g_164a9c8.m_id);

    const U32 value = 0;
    const I32 duration = 0x78;
    U32* pSetting = (U32*)(g_15f5110 + 0x228);
    sub_0bca830(0x4fe0b510, pSetting, &value, 0xc8, &duration, 1.0f);
    *pSetting = 0;
    sub_049dc80(m_pOwner)->sub_07f4680(0x38eaf5dc);
    sub_049dc80(m_pOwner)->sub_07f4680(0x0a2b7b25);

    // Next shot time; an overrun is carried over when it is at most one frame.
    const float shotTime = UNK_VCALL(float, pWeapon, 0x720, I32)(pWeapon, 0);
    m_188 = shotTime + m_188;
    if (shotTime - m_188 > GetProcessDeltaTime())
        m_188 = shotTime;

    m_18f = (pRequest->m_flags >> 5) & 1;
    m_layers.PushFireAnim(false, sub_07dcc00(m_pOwner), m_pOwner);
    sub_0520270(&m_tracker);
    p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    const bool before = UNK_VCALL(bool, p1088, 0x370, Process*)(p1088, pWeapon);
    UNK_VCALL(void, pWeapon, 0x6d0, I32, const Unk_ShotInfo*)(pWeapon, 0, pInfo);
    p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    const bool after = UNK_VCALL(bool, p1088, 0x370, Process*)(p1088, pWeapon);
    if (sub_06c0f30(pWeapon) != 0xd5078efe && sub_06c0f30(pWeapon) != 0xbae7bafd)
        sub_04f5930(g_0015eed78, sub_06c0f30(pWeapon));

    {
        Character* pOwner = m_pOwner;
        pOwner->field_5b0 = pOwner->field_b0->m_frame;
        ++pOwner->field_5ac;
        const Locator loc = pOwner->m_boundFrame.GetLocatorWs();
        UNK_AT(Unk_Vec4, pOwner, 0x5c0) = loc.m_pos;
        UNK_AT(Unk_Vec4, pOwner, 0x5d0) = pRequest->m_pos;
    }
    m_17c = GetContextProcess()->field_b0->m_frame;

    if (!UNK_VCALL(bool, pWeapon, 0x6c8)(pWeapon) && sub_06c1310(pWeapon) && !m_18f) {
        m_18c = true;
    } else if (sub_06c11b0(pWeapon) == 0xd) {
        p1088 = UNK_AT(void*, m_pOwner, 0x1088);
        UNK_VCALL(void, p1088, 0x3b0, float)(p1088, 0.2f);
        m_18d = true;
    }

    if (UNK_AT(U8, sub_06c1070(pWeapon), 0x1b0) != 0) {
        if (sub_04d1ae0(Screen()))
            sub_04f6120(g_0015eed78, 0xe6cc3418);
        else
            sub_04f4bd0(g_0015eed78, 1, 0xe6cc3418, 0);
    }
    if (!before && after) {
        Unk_BoxedValue v0, v1, v2, v3;
        v0.m_value = 0; v0.m_type = 0;
        v1.m_value = 0; v1.m_type = 0;
        v2.m_value = 0; v2.m_type = 0;
        v3.m_value = 0; v3.m_type = 0;
        sub_0777390(&g_1642b90, 0x21921ed7, &v0, &v1, &v2, &v3);
    }
    {
        Unk_ProcessHandleRec* pRec = NULL;
        U32 id = 0;
        if (m_pOwner != NULL) {
            pRec = m_pOwner->m_pHandle;
            id = m_pOwner->field_8c;
        }
        SendEmptyEvent(0xcf1e6407, pRec, id);
    }
    p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (UNK_VCALL(bool, p1088, 0x258)(p1088)) {
        NpcAndNearestAlly speakers(m_pOwner, 0, 0.0f, 0.0f);
        sub_00173a0(g_1565d90, 0xd5202512, &speakers, NULL, NULL);
    }
    if (sub_0649970() == 3) {
        void* p11c0 = UNK_AT(void*, m_pOwner, 0x11c0);
        if (p11c0 != NULL) {
            const void* pInventory = UNK_VCALL(const void*, p11c0, 0x1a0)(p11c0);
            Process* pCurrent = Weapon();
            if (sub_0089540(pInventory, UNK_VCALL(StringId32, pCurrent, 0x6b0)(pCurrent)) > 0)
                sub_0841560((Unk_NdMessageManager*)g_15ffd10, 0xb626deb2);
        }
    }
}

// @func 0x004d48f0
// The weapon may fire now.
bool Unk_14bb338::sub_04d48f0()
{
    Process* pWeapon = Weapon();
    if (pWeapon == NULL)
        return false;
    void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
    if (UNK_VCALL(bool, p1088, 0x208)(p1088)) {
        void* p1090 = UNK_AT(void*, m_pOwner, 0x1090);
        if (UNK_VCALL(bool, p1090, 0x98)(p1090))
            return false;
    }
    void* p10a8 = UNK_AT(void*, m_pOwner, 0x10a8);
    if (!UNK_VCALL(bool, p10a8, 0x98)(p10a8))
        return false;
    switch (sub_06bfbf0(pWeapon)->m_kind) {
    case 1:
        return m_188 < 0.2f;
    case 2:
        p1088 = UNK_AT(void*, m_pOwner, 0x1088);
        if (UNK_VCALL(bool, p1088, 0x358)(p1088))
            return false;
        return m_188 < 0.0f;
    case 4:
        return m_188 < 0.0f;
    case 3:
    case 11: {
        if (vf_38())
            return false;
        p1088 = UNK_AT(void*, m_pOwner, 0x1088);
        if (UNK_VCALL(bool, p1088, 0x358)(p1088))
            return false;
        void* p10d0 = UNK_AT(void*, m_pOwner, 0x10d0);
        return !(UNK_VCALL(float, p10d0, 0x40)(p10d0) > 0.8);   // compared as double [V 0x4d4a31]
    }
    default:
        return UNK_VCALL(bool, pWeapon, 0x710)(pWeapon);
    }
}

// @func 0x004d4a50
// Dry fire of the weapon.
void Unk_14bb338::sub_04d4a50(Process* pWeapon)
{
    if (pWeapon != NULL)
        SendEmptyEvent(0xbeb92e21, pWeapon->m_pHandle, pWeapon->field_8c);
    if (m_16c) {
        sub_0a7f240(m_pOwner);   // result unused [V 0x4d4b02]
        if (!sub_06c1730(pWeapon) || sub_07be4e0(Joypad(), 0x85b15733, false)) {
            void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
            if (UNK_VCALL(bool, p1088, 0x170, I32)(p1088, 1)) {
                vf_f8(0.2f);
                m_16c = false;
            }
        }
    } else {
        m_layers.PushFireAnim(true, sub_07dcc00(m_pOwner), m_pOwner);
        {
            Unk_NpcManagerAccessC access;
            sub_00d2960(access.m_pMgr, 0xf, NULL);
        }
        void* pSub = UNK_AT(U8*, m_pOwner, 0x1080) + 0x128;
        UNK_VCALL(void, pSub, 0xb0, U32, I32, I32, I32)(pSub, 0x371a213e, 1, 0, 0);
        BroadcastId(0x190dd32f, m_pOwner->field_a8);
        m_16c = true;
    }
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (m_pOwner != NULL) {
        pRec = m_pOwner->m_pHandle;
        id = m_pOwner->field_8c;
    }
    SendEmptyEvent(0x53ab0a47, pRec, id);
}

// @func 0x004d4d90
// Aiming (or settings byte +0xac) and none of the layers 0xf9d5b190, 0xd4b0b165, 0xd2531c3f plays.
bool Unk_14bb338::sub_04d4d90()
{
    const bool aiming = sub_04a5320(Screen());
    const void* pSettings = sub_04a1310(m_pOwner);
    if (pSettings == NULL || UNK_AT(U8, pSettings, 0xac) == 0) {
        void* p1088 = UNK_AT(void*, m_pOwner, 0x1088);
        if (!(aiming & UNK_VCALL(bool, p1088, 0x208)(p1088)))
            return false;
    }
    if (sub_09fa100(sub_07dcc00(m_pOwner), 0xf9d5b190) != NULL)
        return false;
    if (sub_09fa100(sub_07dcc00(m_pOwner), 0xd4b0b165) != NULL)
        return false;
    return sub_09fa100(sub_07dcc00(m_pOwner), 0xd2531c3f) == NULL;
}
