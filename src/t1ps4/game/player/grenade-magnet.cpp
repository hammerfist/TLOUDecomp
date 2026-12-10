// t1ps4/src/game/player/grenade-magnet.cpp (TU 501, 0x4d4e60..0x4d6aac, 20 functions; 14
// reconstructed).  Reconstruction by o55-gply-5.  Path from the TU's path string in the image
// (unique-cpp-path-string in the database).
//
// A 0x80-byte object embedded in the player and the net character (constructor 0x4d4e60,
// called from Player::Player and NetCharacter::NetCharacter); driven by the script natives
// 'grenade-director-enable' / '-disable' / '-is-enabled?' / '-change-settings' (0x56ace0..)
// and updated each frame (0x4d5030, from 0x3ad260 / 0x54ca70) with the character.  It keeps a
// DC settings record (id 0xc1b03e95, 0x113e4b6d in network games), the character's last
// position in its parent space, up to four grenade hint points near it (grenade-hint-mgr.cpp)
// and clock stamps that pace how often it acts.  Placeholder class Unk_04d4e60 (named after
// its constructor); roles [I].
//
// Not reconstructed (claims released): 0x4d50f0 (282 bytes: loop over the NPC manager under
// its inlined job-id lock guard, faction test, slot 0x3e8->+0x28, slot 0xb90), 0x4d5650 (647
// bytes: NPC ray-caster / archetype accessors inlined from npc.h and archetype.h, _FSin),
// 0x4d5ae0 (1015 bytes: shuffled index table, process access checks), 0x4d5ee0 (306 bytes),
// 0x4d6020 (599 bytes) and 0x4d6280 (2092 bytes).  They are declared as members below.
//
// Names with evidence: none (FindGrenadeHintsInRadius and RandomRange are callees).
#include <stddef.h>
#include <stdint.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/process.h"          // Process, Clock, GetContextProcess, sub_0a7f180
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/game-object.h"      // Character
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_Rotate, UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/script.h"           // LookupPointerOrDefault
#include "unk/game-net.h"         // Unk_NetIsNetGame
#include "unk/game-ai.h"          // g_15761d0, sub_0104c60, sub_0104b10
#include "unk/game-interactable.h"   // g_15198f8
#include "unk/game-player.h"      // sub_0072880, g_15df3f0

#define UNK_VCALL(R, obj, off, ...) \
    ((R(*)(void*, ##__VA_ARGS__))((*(void***)(obj))[(off) / 8]))
#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

// DC settings record (LookupPointerOrDefault of m_settingsId).  The pointers lead to
// difficulty-scaled float records read through sub_0072880.  Roles [I].
struct Unk_04d4e60Settings
{
    const void* m_00;       // +0x00 [V 0x4d52fc] minimum time between position updates (s)
    const void* m_08;       // +0x08 [V 0x4d5313, 0x4d5502] distance threshold
    float       m_10[2];    // +0x10 [V 0x4d4ff0] {min, max} random factor (RandomRange)
    const void* m_18;       // +0x18 [V 0x4d5009] base interval (s)
    U8          pad_20[0x10];
    const void* m_30;       // +0x30 [V 0x4d552b] chance
};

// Tracking state, 0x20 bytes, cleared as a whole (one 32-byte store [V 0x4d4ec5]).
struct Unk_04d4e60Track
{
    __m128 m_pos;   // +0x00 [V] character position in its parent space
    I32    m_10;    // +0x10 [V] clock frame of the last position update
    I32    m_14;    // +0x14 [V] clock frame (set by 0x4d5650)
    I32    m_18;    // +0x18 [V] interval in clock ticks
    I32    m_1c;    // +0x1c [V] clock frame of the last action

    void Clear()   // INFERRED form of the 32-byte clear
    {
        m_pos = _mm_setzero_ps();
        m_10 = 0;
        m_14 = 0;
        m_18 = 0;
        m_1c = 0;
    }
};

class Unk_04d4e60
{
public:
    Unk_04d4e60();
    void Reset();
    bool sub_04d4ed0();
    void ReloadSettings();
    void Enable();
    void Update(Character* p);
    bool IsEnabled() const;
    bool sub_04d50f0(Character* p);                                       // not reconstructed
    void sub_04d5210(Character* p);
    U32  sub_04d5490(Character* p);
    void sub_04d5650(Unk_ProcessHandle hChar, U32 count);                 // not reconstructed
    void Disable();
    void ChangeSettings(StringId32 settingsId);
    void sub_04d5930(Character* p);
    Unk_Vec4 LocalPos(Character* p);
    void FindHints(Character* p);

    const Unk_04d4e60Settings* Settings() const { return (const Unk_04d4e60Settings*)m_pSettings; }

    bool       m_enabled;      // +0x00 [V]
    U8         pad_01[3];
    StringId32 m_settingsId;   // +0x04 [V]
    void*      m_pSettings;    // +0x08 [V]
    Unk_Vec4   m_hints[4];     // +0x10 [V] hint points near m_track.m_pos (FindGrenadeHintsInRadius)
    U32        m_numHints;     // +0x50 [V]
    U8         pad_54[0xc];
    Unk_04d4e60Track m_track;  // +0x60 [V] cleared as a whole (one 32-byte store)
};

// Default settings id: different in network games.
static inline StringId32 DefaultSettingsId()
{
    StringId32 id = 0xc1b03e95;
    if (Unk_NetIsNetGame())
        id = 0x113e4b6d;
    return id;
}

// @func 0x004d4e60
Unk_04d4e60::Unk_04d4e60()
    : m_enabled(false), m_pSettings(NULL)
{
    m_track.m_10 = 0;
    m_track.m_14 = 0;
    m_track.m_18 = 0;
    m_track.m_1c = 0;
    Reset();
}

// @func 0x004d4ea0
void Unk_04d4e60::Reset()
{
    m_settingsId = DefaultSettingsId();
    m_numHints = 0;
    m_track.Clear();
}

// @func 0x004d4ed0
// Initialisation (callers 0x3a87e0, 0x4a2350): reset, load the settings and enable.
bool Unk_04d4e60::sub_04d4ed0()
{
    Reset();
    ReloadSettings();
    Enable();
    return true;
}

// @func 0x004d4f90
void Unk_04d4e60::ReloadSettings()
{
    m_pSettings = NULL;
    if (m_settingsId != 0)
        m_pSettings = LookupPointerOrDefault(m_settingsId, NULL);
}

// @func 0x004d4fc0
// Enables the object (unless already enabled while not globally disabled): clears the stamps
// and draws the interval: base interval * RandomRange(factor) seconds, in 1/300 s ticks.
void Unk_04d4e60::Enable()
{
    if (g_15761d0[0x149] || !m_enabled) {
        m_track.Clear();
        if (m_pSettings) {
            float r = sub_0104c60(Settings()->m_10);
            m_track.m_18 = (I32)(sub_0072880(&g_15198f8, Settings()->m_18) * r * 300.0f);
        }
        m_enabled = true;
    }
}

// @func 0x004d5030
// Per-frame update with the character.
void Unk_04d4e60::Update(Character* p)
{
    if (!p)
        return;
    Clock* pClock = GetContextProcess()->field_b0;
    if (!pClock)
        return;
    if (!m_pSettings)
        return;
    if (g_15761d0[0x149])
        return;
    if (!m_enabled)
        return;
    if (sub_04d50f0(p)) {
        sub_04d5210(p);
        U32 count = sub_04d5490(p);
        Unk_ProcessHandle h;
        h.m_pRec = p->m_pHandle;
        h.m_id = p->field_8c;
        sub_04d5650(h, count);
    } else {
        m_track.m_10 = pClock->m_frame;
        m_track.m_1c = pClock->m_frame;
    }
}

// @func 0x004d50d0
bool Unk_04d4e60::IsEnabled() const
{
    if (g_15761d0[0x149])
        return false;
    return m_enabled;
}

// @func 0x004d5210
// Takes the character's position as the new reference (and refreshes the hint points) when
// it is in state 0xd69dcc37 of a process of type 0xa5a63e9b, or when it moved at least the
// threshold distance after the minimum time.
void Unk_04d4e60::sub_04d5210(Character* p)
{
    if (!p)
        return;
    Unk_Vec4 local = LocalPos(p);
    if (!(UNK_AT(U32, p, 0x30) == 0xa5a63e9b && sub_0a7f180(p, 0xd69dcc37))) {
        Clock* pClock = GetContextProcess()->field_b0;
        if (!pClock)
            return;
        float minTime = sub_0072880(&g_15198f8, Settings()->m_00);
        float minDist = sub_0072880(&g_15198f8, Settings()->m_08);
        I32 now = pClock->m_frame;
        if (now - m_track.m_10 < (I32)(minTime * 300.0f))
            return;
        __m128 d = _mm_sub_ps(local.m, m_track.m_pos);
        float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
        if (minDist > dist)
            return;
        m_track.m_10 = now;
        m_track.m_1c = now;
    }
    m_track.m_pos = local.m;
    FindHints(p);
}

// @func 0x004d5490
// 0 when the interval has not run out or the character is beyond the distance threshold
// from m_track.m_pos; else 1, or 2 with the chance of settings +0x30.
U32 Unk_04d4e60::sub_04d5490(Character* p)
{
    U32 result = 0;
    if (!p)
        return 0;
    Clock* pClock = GetContextProcess()->field_b0;
    if (!pClock)
        return 0;
    Unk_Vec4 local = LocalPos(p);
    float maxDist = sub_0072880(&g_15198f8, Settings()->m_08);
    float chance = sub_0072880(&g_15198f8, Settings()->m_30);
    if (pClock->m_frame - m_track.m_1c < m_track.m_18)
        return 0;
    __m128 d = _mm_sub_ps(local.m, m_track.m_pos);
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
    if (maxDist > dist)
        result = (chance > sub_0104b10()) + 1;
    return result;
}

// @func 0x004d58e0
void Unk_04d4e60::Disable()
{
    if (!g_15761d0[0x149] && m_enabled)
        m_enabled = false;
}

// @func 0x004d5900
void Unk_04d4e60::ChangeSettings(StringId32 settingsId)
{
    m_settingsId = settingsId;
    ReloadSettings();
}

// @func 0x004d5930
// Empty (called after Update by 0x3ad260 / 0x54ca70).
void Unk_04d4e60::sub_04d5930(Character* p)
{
}

// @func 0x004d5940
// Position of the character's point 0xb7483642 (slot 0x258) in its parent space; zero
// without a character.
Unk_Vec4 Unk_04d4e60::LocalPos(Character* p)
{
    __m128 v = _mm_setzero_ps();
    if (p) {
        const Locator* pSpace = p->m_boundFrame.GetParentSpace();
        Unk_Vec4 posWs = UNK_VCALL(Unk_Vec4, p, 0x258, U32)(p, 0xb7483642);
        v = UnkQ_InvRotate(pSpace->m_rot.m, _mm_sub_ps(posWs.m, pSpace->m_pos.m));
    }
    return Unk_Vec4(v);
}

// @func 0x004d5a00
// Collects up to four grenade hints within 3 m of m_track.m_pos (back in world space).
void Unk_04d4e60::FindHints(Character* p)
{
    m_numHints = 0;
    if (p && !g_15761d0[0x14a]) {
        const Locator* pSpace = p->m_boundFrame.GetParentSpace();
        __m128 posWs = _mm_add_ps(UnkQ_Rotate(pSpace->m_rot.m, m_track.m_pos), pSpace->m_pos.m);
        Unk_Vec4 sphere(_mm_blend_ps(posWs, _mm_setr_ps(0.0f, 0.0f, 0.0f, 3.0f), 8));
        m_numHints = g_15df3f0.FindGrenadeHintsInRadius(m_hints, 4, sphere);
    }
}
