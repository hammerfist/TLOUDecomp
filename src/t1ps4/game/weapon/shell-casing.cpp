// shell-casing.cpp
//
// TU 669 (0x699920..0x69a2ab, 12 functions).  Reconstruction by o55-weap-1.
// Original path (assert file string of Init and Update, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/shell-casing.cpp
//
// ShellCasingNonPhys: an NdDrawableObject (vtable 0x14cf340, 203 slots, sizeof 0x440) that flies on
// a hand-integrated ballistic arc instead of a rigid body.  Init copies the spawn data (velocity,
// id, scale vector), Active::Enter adds a random kick in the spawner's frame and picks a random
// spin axis and speed, and Active::Update integrates gravity (9.8) and the spin each frame, plays
// one impact sound (GetSoundForImpact) when the casing drops below the player's height at spawn,
// and kills the process after 1.5 s (15 s for the 15% that are chosen to linger), counted in
// units of g_156a480->field_a0 * 1/300.
//
// Names with image evidence: ShellCasingNonPhys, ShellCasingNonPhys::Active (registrations in the
// static initialiser 0x69a200), Init / Update (assert function names).  Enter is the state slot +0x18
// [I name: Unk_ProcessStateObj slot].  Field names are [I].
//
// Class layout: file-local overlay.  No other TU touches ShellCasingNonPhys's members (the type is
// created by name through the type factory); the spawn data the spawner fills (another TU, not
// identified) is file-local for the same reason: only this TU reads it.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"       // g_156a480 (field_a0), g_1524a70
#include "unk/level.h"         // sub_079f700, Unk_GetLevelMgr
#include "unk/memory.h"        // sub_0c6f700 (random float)
#include "unk/simd-vec.h"      // UnkV_Dot4, UnkV_RsqrtNR
#include "unk/bound-frame.h"   // Locator, UnkQ_Rotate, UnkQ_Mul
#include "unk/game-object.h"   // NdDrawableObject, Unk_StateRecord, sub_0a802a0
#include "unk/game-ai.h"       // GetPlayer
#include "unk/game-player.h"   // sub_04ab0c0
#include "unk/game-effect.h"   // GetSoundForImpact
#include "unk/sfx-process.h"   // sub_0703250

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define SHELL_CASING_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/shell-casing.cpp"

// Tunables in .data [V]: lifetime in seconds (normal, lingering) and the chance to linger.
// INFERRED: owned by this TU (only its code references them); values from the image.
float g_15203f0 = 1.5f;
float g_15203f4 = 15.0f;
float g_15203f8 = 0.15f;

// Spawn data (Unk_ProcessSpawnInfo::field_28).  Offsets [V 0x6999f3..0x699b8e]; roles [I].
struct Unk_ShellCasingSpawn
{
    Unk_Vec4    m_velocity;      // +0x00 [V] initial velocity (world space)
    U8          pad_10[0x1c - 0x10];
    StringId32  m_id;            // +0x1c [V] copied to NdDrawableObject::field_3d0
    const char* m_soundPrefix;   // +0x20 [V] prefix for GetSoundForImpact
    U8          m_playSound;     // +0x28 [V] play an impact sound
    U8          pad_29[7];
    Unk_Vec4    m_kickScale;     // +0x30 [V] per-axis scale of the random kick (Enter)
};

// File-local overlay (see the header comment).
class ShellCasingNonPhys : public NdDrawableObject
{
public:
    virtual ~ShellCasingNonPhys();                    // +0x000 D1 0x06999b0, +0x008 D0 0x06999c0
    virtual void vf_58();                             // +0x058 0x06999a0
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);  // +0x060 0x06999e0 Init [N]
    virtual U32  vf_80();                             // +0x080 0x0699be0

    ShellCasingNonPhys() { m_spawnFrame = 0; }        // inlined into the factory [V 0x699951]
    class Active;

    Unk_Vec4    m_velocity;     // +0x3e0 [V]
    Unk_Vec4    m_spinAxis;     // +0x3f0 [V] w lane not meaningful (Update masks it)
    Unk_Vec4    m_kickScale;    // +0x400 [V]
    float       m_spinSpeed;    // +0x410 [V] radians per second [I unit]
    I32         m_spawnFrame;   // +0x414 [V] g_156a480->field_a0 at Init
    U8          m_linger;       // +0x418 [V] use the long lifetime
    U8          pad_419[3];
    float       m_groundY;      // +0x41c [V] height of sub_04ab0c0(0) at Init
    U64         m_surface;      // +0x420 [V] player +0x2468 (low byte: surface for GetSoundForImpact)
    const char* m_soundPrefix;  // +0x428 [V]
    U8          m_playSound;    // +0x430 [V] impact sound still pending
    U8          pad_431[0xf];
};

// State "Active" (vtable 0x14cf9a8, 7 slots).  Update calls NdDrawableObject::Active::Update
// (0x7a7e30) [V], so it derives from that state; OnEvent / Exit / Relocate are inherited.
class ShellCasingNonPhys::Active : public NdDrawableObject::Active
{
public:
    virtual ~Active();                                // 0x0699bf0 / 0x0699c00
    virtual void Enter();                             // +0x18 0x0699c20
    virtual void Update();                            // +0x28 0x0699e00 [N 'Update']
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);   // 0x699970
};

Unk_TypeRecord  g_160f710;   // "ShellCasingNonPhys"
Unk_StateRecord g_160f7a0;   // ShellCasingNonPhys "Active", priority 6

// Lanes x, y, z finite (w ignored).
static inline bool Unk_IsFinite3(__m128 v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 e = _mm_and_ps(_mm_permute_ps(v, 0xa4), inf);
    return _mm_movemask_ps(_mm_cmpeq_ps(e, inf)) == 0;
}

// IsFinite(Locator): position x, y, z and all four rotation lanes.
static inline bool Unk_IsFiniteLocator(const Locator& l)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    if (!Unk_IsFinite3(l.m_pos.m))
        return false;
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(l.m_rot.m, inf), inf)) == 0;
}

// q * rsqrt(dot4(q, q)), one Newton step, no zero guard.
static inline __m128 Unk_Normalize4(__m128 q)
{
    return _mm_mul_ps(q, UnkV_RsqrtNR(UnkV_Dot4(q, q)));
}

// @func 0x00699920 sym=_ZL26ShellCasingNonPhys_FactoryPvS_
// Name: DB 'ShellCasingNonPhys::$TypeFactory' [string-evidence: type record].
static void* ShellCasingNonPhys_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ShellCasingNonPhys));
    return new (b) ShellCasingNonPhys();
}

// @func 0x00699970
// Name: DB 'ShellCasingNonPhys::Active::$StateFactory' [string-evidence: state record].
Unk_ProcessStateObj* ShellCasingNonPhys::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x006999a0
// Go to state Active.
void ShellCasingNonPhys::vf_58()
{
    sub_0a802a0(this, &g_160f7a0);
}

// @func 0x006999b0
// @func 0x006999c0 sym=_ZN18ShellCasingNonPhysD0Ev
ShellCasingNonPhys::~ShellCasingNonPhys()
{
}

// "GetTranslation()" [N assert text]: the world position of a bound frame, read through a call so
// that both reads below share one stack slot for the locator, as in the image [V 0x699b78].
// Q14: the helper exists for that slot sharing; the reads are unchanged.
static inline __m128 GetTranslation(BoundFrame& frame)
{
    return frame.GetLocatorWs().m_pos.m;
}

// @func 0x006999e0
// Init [N]: spawn data -> id, velocity; asserts on the spawn root and the resulting position;
// lifetime stamp and linger roll; impact-sound setup from the player; level attachment.
I32 ShellCasingNonPhys::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const Unk_ShellCasingSpawn* pSpawn = (const Unk_ShellCasingSpawn*)pInfo->field_28;
    field_3d0 = pSpawn->m_id;
    m_velocity = pSpawn->m_velocity;

    const Locator* pRoot = (const Locator*)pInfo->field_20;
    if (!pRoot || !Unk_IsFiniteLocator(*pRoot))
        RECON_ASSERT_FAIL("spawn.m_pRoot && IsFinite(*spawn.m_pRoot)", SHELL_CASING_FILE, "Init", "", 0x30);

    const I32 result = NdDrawableObject::vf_60(pInfo);

    if (!Unk_IsFinite3(GetTranslation(m_boundFrame)))
        RECON_ASSERT_FAIL("IsFinite(GetTranslation())", SHELL_CASING_FILE, "Init", "", 0x32);

    m_spawnFrame = g_156a480->field_a0;
    m_linger = sub_0c6f700() < g_15203f8;
    m_playSound = 0;
    if (pSpawn->m_playSound && GetPlayer(0))
    {
        m_playSound = 1;
        m_soundPrefix = pSpawn->m_soundPrefix;
        // UNRESOLVED: player member +0x2468 (Character does not declare it); read without a NULL
        // check on the second GetPlayer call, as in the original.
        m_surface = *(const U64*)((const U8*)GetPlayer(0) + 0x2468);
        m_groundY = _mm_cvtss_f32(UnkV_Splat1(GetTranslation(sub_04ab0c0(0)->m_boundFrame)));
    }
    m_kickScale = pSpawn->m_kickScale;

    Unk_LevelMgr* pMgr = g_1524a70.field_48;
    sub_0a7f3f0(this, sub_079f700(pMgr, vf_260()));
    return result;
}

// @func 0x00699be0
// INFERRED role (NdLocatableObject slot +0x80): constant 0x40.
U32 ShellCasingNonPhys::vf_80()
{
    return 0x40;
}

// @func 0x00699bf0
// @func 0x00699c00 sym=_ZN18ShellCasingNonPhys6ActiveD0Ev
ShellCasingNonPhys::Active::~Active()
{
}

// @func 0x00699c20
// Enter: clamp the upward speed to 0.5, add a random kick (x in [-2.25, -1.5), y in [1.25, 2),
// z 0) scaled by m_kickScale and rotated into the object's frame; random spin axis and speed in
// [-20, 0).
void ShellCasingNonPhys::Active::Enter()
{
    ShellCasingNonPhys* pSelf = (ShellCasingNonPhys*)m_pOwner;

    __m128 v = pSelf->m_velocity.m;
    v = _mm_blend_ps(v, _mm_moveldup_ps(_mm_min_ss(_mm_movehdup_ps(v), _mm_set_ss(0.5f))), 2);
    pSelf->m_velocity.m = v;

    const float kx = sub_0c6f700() * 0.75f + -0.75f + -1.5f;
    const float ky = sub_0c6f700() * 0.75f + -0.75f + 2.0f;
    // The w lane is undefined in the original (its code repeats ky there).
    const __m128 kick = _mm_setr_ps(kx, ky, 0.0f, ky);

    const Locator loc = pSelf->m_boundFrame.GetLocatorWs();
    const __m128 k = _mm_mul_ps(kick, pSelf->m_kickScale.m);
    pSelf->m_velocity.m = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, k), pSelf->m_velocity.m);

    const float ax = sub_0c6f700() + -1.0f;
    const float ay = sub_0c6f700() + -1.0f;
    const float az = sub_0c6f700() + -1.0f;
    // Normalised with a four-lane dot; the w lane is undefined in the original (its code repeats
    // ay there, which therefore enters the length).
    pSelf->m_spinAxis.m = Unk_Normalize4(_mm_setr_ps(ax, ay, az, ay));

    pSelf->m_spinSpeed = sub_0c6f700() * 20.0f + -20.0f;
}

// @func 0x00699e00
// Update [N]: gravity, position and spin integration, one impact sound, base update, lifetime.
void ShellCasingNonPhys::Active::Update()
{
    ShellCasingNonPhys* pSelf = (ShellCasingNonPhys*)m_pOwner;
    BoundFrame* pFrame = &pSelf->m_boundFrame;

    if (!Unk_IsFinite3(pFrame->GetLocatorWs().m_pos.m))
        RECON_ASSERT_FAIL("IsFinite(pp.GetTranslation())", SHELL_CASING_FILE, "Update", "", 0x67);

    const __m128 gravity = _mm_setr_ps(0.0f, 9.8f, 0.0f, 9.8f);
    pSelf->m_velocity.m = _mm_sub_ps(pSelf->m_velocity.m, _mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), gravity));

    const __m128 pos = pFrame->GetLocatorWs().m_pos.m;
    const Unk_Vec4 newPos(_mm_add_ps(_mm_mul_ps(_mm_set1_ps(GetProcessDeltaTime()), pSelf->m_velocity.m), pos));
    pSelf->sub_07cde20(newPos);

    const float speed = pSelf->m_spinSpeed;
    const float half = speed * GetProcessDeltaTime() * 0.5f;
    const __m128 axis = _mm_blend_ps(_mm_setzero_ps(), pSelf->m_spinAxis.m, 7);
    const __m128 xyz = _mm_mul_ps(_mm_set1_ps(sinf(half)), axis);
    const __m128 spin = Unk_Normalize4(_mm_blend_ps(_mm_set1_ps(cosf(half)), xyz, 7));

    const Unk_Vec4 rot(UnkQ_Mul(spin, pFrame->GetLocatorWs().m_rot.m));
    pSelf->sub_07cded0(rot);

    if (!Unk_IsFinite3(pFrame->GetLocatorWs().m_pos.m))
        RECON_ASSERT_FAIL("IsFinite(pp.GetTranslation())", SHELL_CASING_FILE, "Update", "", 0x6c);

    if (pSelf->m_playSound && pSelf->m_groundY > _mm_cvtss_f32(UnkV_Splat1(pFrame->GetLocatorWs().m_pos.m)))
    {
        const StringId32 sound = GetSoundForImpact(pSelf->m_soundPrefix, (U8)pSelf->m_surface);
        if (!Unk_IsFinite3(pFrame->GetLocatorWs().m_pos.m))
            RECON_ASSERT_FAIL("IsFinite(pp.GetTranslation())", SHELL_CASING_FILE, "Update", "", 0x73);
        alignas(16) U8 info[0x220];
        sub_0703250(info, sound, pFrame->GetLocatorWs().m_pos, 0);
        sub_0a80bb0((Unk_ProcessSpawnInfo*)info, NULL);
        pSelf->m_playSound = 0;
    }

    NdDrawableObject::Active::Update();

    const I32 age = g_156a480->field_a0 - pSelf->m_spawnFrame;
    const float* pLife = pSelf->m_linger ? &g_15203f4 : &g_15203f0;
    if (age > (I32)(*pLife * 300.0f))
        pSelf->vf_50();
}

// @func 0x0069a200 sym=_GLOBAL__sub_I_shell_casing.cpp
// Static initialiser: type "ShellCasingNonPhys" (parent "NdDrawableObject", 0x10000) and state
// "Active" (priority 6).
static void RegisterTypes()
{
    static const char kName[] = "ShellCasingNonPhys";
    const StringId32 id = StringToStringId(kName, true);
    sub_0beb8e0(&g_160f710, (void*)kName, id, ShellCasingNonPhys_Factory, 0x10000,
                StringToStringId("NdDrawableObject", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_160f710, g_1520448);
    sub_001b9a0(&g_160f7a0, kName, "Active", ShellCasingNonPhys::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init669 { Unk_Init669() { RegisterTypes(); } } s_init669;
