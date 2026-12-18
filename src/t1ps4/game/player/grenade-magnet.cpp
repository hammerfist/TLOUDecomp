// t1ps4/src/game/player/grenade-magnet.cpp (TU 501, 0x4d4e60..0x4d6aac, 20 functions).
// Reconstruction by o55-gply-5; 0x4d50f0, 0x4d5650, 0x4d5ae0, 0x4d5ee0, 0x4d6020 and 0x4d6280 by
// play-9.  Path from the TU's path string in the image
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
// 0x4d5650 sends up to eight NPCs after the character when it stays in one place: each gets a
// point near the end of its ray 5 as its grenade target (0xa3fb0).  FindGrenadeThrowPosWs picks
// the point an NPC throws at, preferring the hint points.  Roles [I].
//
// Names with evidence: FindGrenadeThrowPosWs (assert function name; 'pThrower', 'pTarget').
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#define UNK_HASHTABLE_H_FILE "../../shared/src\\corelib/containers/hashtable.h"

#include "unk/assert.h"
#include "unk/process.h"          // Process, Clock, GetContextProcess, sub_0a7f180
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/game-object.h"      // Character
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_Rotate, UnkQ_InvRotate
#include "unk/simd-vec.h"
#include "unk/memory.h"           // sub_0c6f800
#include "unk/script.h"           // LookupPointerOrDefault
#include "unk/game-net.h"         // Unk_NetIsNetGame
#include "unk/game-ai.h"          // g_15761d0, sub_0104c60, sub_0104b10
#include "unk/game-interactable.h"   // g_15198f8
#include "unk/game-player.h"      // sub_0072880, g_15df3f0

#define GRENADE_MAGNET_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/grenade-magnet.cpp"
#define NPC_H       ".\\game/ai/agent/npc.h"
#define ARCHETYPE_H ".\\game/ai/skill/archetype.h"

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
    bool sub_04d50f0(Character* p);
    void sub_04d5210(Character* p);
    U32  sub_04d5490(Character* p);
    void sub_04d5650(Unk_ProcessHandle hChar, U32 count);
    void Disable();
    void ChangeSettings(StringId32 settingsId);
    void sub_04d5930(Character* p);
    Unk_Vec4 LocalPos(Character* p);
    void FindHints(Character* p);
    U32  sub_04d5ae0(Unk_ProcessHandle hChar, Character** ppNpcs, U32 maxNpcs);
    const Unk_Vec4* sub_04d5ee0(const Unk_Vec4& from, const struct Unk_GrenadeRay* pRay) const;
    Unk_Vec4 sub_04d6020(Character* pNpc, const struct Unk_GrenadeRay* pRay) const;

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

// Ray 5 of an NPC's ray caster, as far as this file reads it (layout of ray-caster.cpp, stride
// 0x60).
struct Unk_GrenadeRay
{
    Unk_Vec4 m_start;      // +0x00 [V]
    Unk_Vec4 m_end;        // +0x10 [V]
    U8       pad_20[0x3a];
    U8       m_flags;      // +0x5a [V] bits 0 and 1: both set when the result may be used [I]
};

// npc.h GetRayCaster has two overloads (assert lines 0x306 and 0x307), GetConfiguration one.
static inline Unk_RayCaster* GetRayCaster(Character* pNpc)
{
    RECON_ASSERT(UNK_AT(Unk_RayCaster*, pNpc, 0xf38), "m_pRayCaster", NPC_H, "GetRayCaster", 0x306);
    return UNK_AT(Unk_RayCaster*, pNpc, 0xf38);
}
static inline const Unk_RayCaster* GetRayCasterConst(const Character* pNpc)
{
    RECON_ASSERT(UNK_AT(Unk_RayCaster*, pNpc, 0xf38), "m_pRayCaster", NPC_H, "GetRayCaster", 0x307);
    return UNK_AT(Unk_RayCaster*, pNpc, 0xf38);
}
static inline const U8* GetConfiguration(const Character* pNpc)
{
    RECON_ASSERT(UNK_AT(const U8*, pNpc, 0xf30), "m_pConfiguration", NPC_H, "GetConfiguration", 0x304);
    return UNK_AT(const U8*, pNpc, 0xf30);
}
static inline const U8* GetArchetypeInfo(const Character* pNpc)
{
    RECON_ASSERT(UNK_AT(const U8*, pNpc, 0x1040), "m_pInfo", ARCHETYPE_H, "GetInfo", 0x24);
    return UNK_AT(const U8*, pNpc, 0x1040);
}

// The finished ray runs from `from` to `to` (both within 1 cm).  INFERRED helper, inlined in
// 0x4d5ee0, 0x4d6020 and 0x4d6280.
static inline bool RayMatches(const Unk_GrenadeRay& ray, __m128 from, __m128 to)
{
    if ((ray.m_flags & 3) != 3)
        return false;
    const __m128 d0 = _mm_sub_ps(from, ray.m_start.m);
    if (!(0.0001f >= _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d0, d0)))))
        return false;
    const __m128 d1 = _mm_sub_ps(to, ray.m_end.m);
    return 0.0001f >= _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d1, d1)));
}

// Z axis of a rotation quaternion (x, y, z, w), as inlined (same sequence as player-flame.cpp).
static inline __m128 QuatAxisZ(__m128 q)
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

// IEEE half to float as inlined (denormals are not normalised) [V 0x4d6695..0x4d6764].
static inline float HalfToFloat(U32 h)
{
    const U32 mag = h & 0x7fff;
    U32 bits = mag != 0 ? (mag << 13) + 0x38000000 : 0;
    bits |= mag > 0x7bff ? 0x7f800000 : 0;
    bits |= (h & 0x8000) << 16;
    float f;
    __builtin_memcpy(&f, &bits, 4);
    return f;
}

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

// @func 0x004d50f0
// Some enemy NPC is after the character (its slot 0xb90 returns it and slot 0x28 of its +0x3e8
// object is false).
bool Unk_04d4e60::sub_04d50f0(Character* p)
{
    if (!p)
        return false;
    Unk_NpcManagerAccess access;
    const U32 count = *(const U32*)access.m_pMgr;
    for (U32 i = 0; i < count; ++i) {
        Process* pNpc = sub_00c9250(access.m_pMgr, i);
        if (!pNpc || !g_1645f10.sub_07ce550(UNK_AT(U8, pNpc, 0x178), p->field_178))
            continue;
        void* p3e8 = UNK_AT(void*, pNpc, 0x3e8);
        if (UNK_VCALL(bool, p3e8, 0x28)(p3e8))
            continue;
        Process* pOther = UNK_VCALL(Process*, pNpc, 0xb90)(pNpc);
        if (pOther && pOther == p)
            return true;
    }
    return false;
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
    // Q14: swapped-pair add order of the dot product.
    float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d)));
    if (maxDist > dist)
        result = (chance > sub_0104b10()) + 1;
    return result;
}

// @func 0x004d5650
// Gives up to `count` (at most 8) NPCs a point around the end of their ray 5 and starts a new
// interval when one of them took it.
void Unk_04d4e60::sub_04d5650(Unk_ProcessHandle hChar, U32 count)
{
    if (count == 0)
        return;
    Character* npcs[8];
    const U32 numNpcs = sub_04d5ae0(hChar, npcs, count < 8 ? count : 8);
    if (numNpcs == 0)
        return;
    I32 numSet = 0;
    for (U32 i = 0; i < numNpcs; ++i) {
        Character* pNpc = npcs[i];
        if (!sub_00bab90(pNpc, hChar))
            continue;
        const float angle = sub_0104ae0(0.0f, 6.28318548f);
        const float unit = __builtin_sqrtf(sub_0104b10());
        const float radius = sub_0104ae0(0.0f, UNK_AT(const float, GetArchetypeInfo(pNpc), 0xbc)) * unit;
        const float x = cosf(angle) * radius;
        const float z = sinf(angle) * radius;
        const __m128 offset = _mm_setr_ps(x, 0.0f, z, 0.0f);
        const Unk_GrenadeRay* pRay = (const Unk_GrenadeRay*)GetRayCaster(pNpc)->GetRay(5);
        const Unk_Vec4 pos(_mm_add_ps(offset, pRay->m_end.m));
        // 0xa3fb0 returns true in al [V 0xa3fde]; its declaration in unk/game-ai.h is void.
        numSet += ((bool (*)(Character*, const Unk_Vec4*, bool))sub_00a3fb0)(pNpc, &pos, false);
    }
    if (numSet == 0)
        return;
    Clock* pClock = GetContextProcess()->field_b0;
    if (!pClock)
        return;
    const I32 now = pClock->m_frame;
    m_track.m_14 = now;
    m_track.m_1c = now;
    const float r = sub_0104c60(Settings()->m_10);
    m_track.m_18 = (I32)(sub_0072880(&g_15198f8, Settings()->m_18) * r * 300.0f);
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
        Unk_Vec4 posWs = UNK_VCALL(Locator, p, 0x258, U32)(p, 0xb7483642).m_pos;   // slot +0x258 returns a Locator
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

// Q14: world position through an inlined helper: both locator temporaries of 0x4d5ae0 share
// one slot at the top of the frame (rbp-0x50), as allocas of inlined calls do.
static inline __m128 PositionWs(NdGameObject* p)
{
    return p->m_boundFrame.GetLocatorWs().m_pos.m;
}

// @func 0x004d5ae0
// Collects, in random order, up to maxNpcs non-friendly NPCs between 9 and 25 m from the
// character whose slot 0xb98 names it as their target [I].
U32 Unk_04d4e60::sub_04d5ae0(Unk_ProcessHandle hChar, Character** ppNpcs, U32 maxNpcs)
{
    Unk_NpcManagerAccess access;
    const U32 total = *(const U32*)access.m_pMgr;
    const U32 count = total > 0x40 ? 0x40 : total;
    I32 order[0x40];
    for (U32 i = 0; i < count; ++i)
        order[i] = (I32)i;
    // Q14: the index runs from count - 1 (0x4d5c40 keeps i and i + 1 in separate registers).
    for (I32 i = (I32)count - 1; i > 0; --i) {
        const I32 j = (I32)(sub_0c6f800() % (U32)(i + 1));
        const I32 t = order[i];
        order[i] = order[j];
        order[j] = t;
    }

    __m128 posWs;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        // Original bug: a stale handle gives NULL, which is used all the same [V 0x4d5d0d].
        NdGameObject* pChar = (NdGameObject*)Unk_ProcessFromHandleNoMark(hChar.m_pRec, hChar.m_id);
        posWs = PositionWs(pChar);
    }

    U32 numNpcs = 0;
    for (U32 i = 0; i < count; ++i) {
        Character* pNpc = (Character*)sub_00c9250(access.m_pMgr, (U32)order[i]);
        if (!pNpc)
            continue;
        const U8 faction = pNpc->field_178;
        if (g_1645f10.sub_07ce520(faction, sub_0062b50(0)))
            continue;
        const __m128 d = _mm_sub_ps(PositionWs(pNpc), posWs);
        // Q14: swapped-pair add order of the dot product.
        const __m128 distSq = UnkV_Splat0(UnkV_HSum3P(_mm_mul_ps(d, d)));
        if (UnkV_AllTrue(_mm_cmplt_ps(distSq, _mm_set1_ps(81.0f))))
            continue;
        if (UnkV_AllTrue(_mm_cmplt_ps(_mm_set1_ps(625.0f), distSq)))
            continue;
        const Unk_ProcessHandle h = UNK_VCALL(Unk_ProcessHandle, pNpc, 0xb98)(pNpc);
        if (h.m_pRec != hChar.m_pRec || h.m_id != hChar.m_id)
            continue;
        if (!sub_00a3d10(pNpc))
            continue;
        if (numNpcs >= maxNpcs)
            break;
        ppNpcs[numNpcs++] = pNpc;
    }
    return numNpcs;
}

// @func 0x004d5ee0
// Hint point to test or use: the one the ray already tested, the next one when that was blocked
// (NULL after the last), else the first; NULL without hints.
const Unk_Vec4* Unk_04d4e60::sub_04d5ee0(const Unk_Vec4& from, const Unk_GrenadeRay* pRay) const
{
    const U32 count = m_numHints;
    if (count == 0)
        return NULL;
    if (pRay) {
        I32 index = -1;
        for (U32 i = 0; i < count; ++i) {
            if (RayMatches(*pRay, from.m, m_hints[i].m)) {
                index = (I32)i;
                break;
            }
        }
        if (index != -1) {
            if (!sub_04ccb60((const Unk_04ccb60_Rec*)pRay))
                return &m_hints[index];
            if ((U32)index < m_numHints - 1)
                return &m_hints[index + 1];
            return NULL;
        }
    }
    return &m_hints[0];
}

// @func 0x004d6020
// Offset from the NPC's throw point (configuration +0x40) to the next of four candidates: 10 cm
// up, the same to either side by 1 m, 1 m up.  Same choice as above, but cyclic.
Unk_Vec4 Unk_04d4e60::sub_04d6020(Character* pNpc, const Unk_GrenadeRay* pRay) const
{
    const Unk_Vec4 from = sub_009f600(pNpc);
    const __m128 base = UNK_AT(const Unk_Vec4, GetConfiguration(pNpc), 0x40).m;
    const __m128 dir = _mm_sub_ps(base, from.m);
    // side = normalize(up x dir), without a zero test [V 0x4d60a7..0x4d611b].
    const __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(dir, 9), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)),
                                _mm_mul_ps(dir, _mm_set_ss(1.0f)));
    const __m128 sq = _mm_permute_ps(_mm_mul_ps(c, c), 9);
    const __m128 side = _mm_mul_ps(_mm_permute_ps(c, 9), UnkV_RsqrtNR(UnkV_Splat0(UnkV_HSum3(sq))));
    const __m128 up = _mm_setr_ps(0.0f, 0.1f, 0.0f, 0.1f);
    Unk_Vec4 offsets[4];
    offsets[0].m = up;
    offsets[1].m = _mm_add_ps(side, up);
    offsets[2].m = _mm_sub_ps(up, side);
    offsets[3].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);

    U32 index = 0;
    if (pRay) {
        for (U32 i = 0; i < 4; ++i) {
            if (RayMatches(*pRay, from.m, _mm_add_ps(base, offsets[i].m))) {
                index = i;
                if (sub_04ccb60((const Unk_04ccb60_Rec*)pRay))
                    index = (i + 1) & 3;
                break;
            }
        }
    }
    return offsets[index];
}

// @func 0x004d6280
// Point the thrower aims its grenade at.
Unk_Vec4 FindGrenadeThrowPosWs(Character* pThrower, const Unk_AiEntity* pTarget)
{
    RECON_ASSERT(pThrower, "pThrower", GRENADE_MAGNET_FILE, "FindGrenadeThrowPosWs", 0x251);
    RECON_ASSERT(pTarget, "pTarget", GRENADE_MAGNET_FILE, "FindGrenadeThrowPosWs", 0x252);
    const Unk_Vec4 base = UNK_AT(const Unk_Vec4, GetConfiguration(pThrower), 0x40);
    NdGameObject* pProcess = (NdGameObject*)Unk_ProcessFromHandle(pTarget->field_38.m_pRec, pTarget->field_38.m_id);
    if (!pProcess)
        return base;

    const Process* pChar = sub_07be6b0((const Process*)pProcess);
    const bool state0b = pChar && UNK_AT(const I32, pChar, 0x5a0) == 0xb;
    if (sub_0a7f180(pProcess, 0xd69dcc37) | state0b) {
        // 2.5 m in front of the target and 1 m up.
        const Unk_Vec4 pos = sub_020b6c0(pTarget, sub_020cc60(pTarget));
        const Locator loc = pProcess->m_boundFrame.GetLocatorWs();
        const __m128 ahead = _mm_mul_ps(QuatAxisZ(loc.m_rot.m), _mm_set1_ps(2.5f));
        return Unk_Vec4(_mm_add_ps(_mm_add_ps(ahead, pos.m), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
    }

    const Unk_GrenadeRay& ray = *(const Unk_GrenadeRay*)Unk_RayCasterGetRayConst(GetRayCasterConst(pThrower), 5);
    const Unk_04d4e60* pMagnet = (const Unk_04d4e60*)sub_04ccb30((uint8_t*)pChar);
    if (!pMagnet) {
        // Raised by 0..2 m with the height of the point over the thrower (0..10 m).
        const Locator loc = pThrower->m_boundFrame.GetLocatorWs();
        float t = (base.m[1] - loc.m_pos.m[1]) / 10.0f;
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
        const float lift = t * 2.0f + (1.0f - t) * 0.0f;
        const __m128 up = _mm_permute_ps(_mm_set_ss(lift), 0x11);
        const U64* pPacked = (const U64*)pProcess->field_260;
        if (!pPacked)
            return Unk_Vec4(_mm_add_ps(base.m, up));
        // The target's +0x260 record starts with a point in its parent space as halfs.
        const U64 packed = *pPacked;
        const float x = HalfToFloat((U32)packed & 0xffff);
        const float y = HalfToFloat((U32)(packed >> 16) & 0xffff);
        const float z = HalfToFloat((U32)(packed >> 32) & 0xffff);
        const __m128 local = _mm_setr_ps(x, y, z, y);
        const Locator* pSpace = pProcess->m_boundFrame.GetParentSpace();
        const __m128 posWs = _mm_add_ps(UnkQ_Rotate(pSpace->m_rot.m, local), pSpace->m_pos.m);
        return Unk_Vec4(_mm_add_ps(posWs, up));
    }
    if (!(UNK_AT(const U8, pTarget, 0x1fc) & 0xf)) {
        const Unk_Vec4* pHint = pMagnet->sub_04d5ee0(sub_009f600(pThrower), &ray);
        if (pHint)
            return *pHint;
    }
    return Unk_Vec4(_mm_add_ps(base.m, pMagnet->sub_04d6020(pThrower, &ray).m));
}
