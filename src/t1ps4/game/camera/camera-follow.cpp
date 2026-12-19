// t1ps4/src/game/camera/camera-follow.cpp (TU 342, 0x2a82c0..0x2b564d, 70 functions; reconstruction
// by o55-gply-22 and gp4).  Path: the TU's path string
// (assert file of CameraStartInternal 0x2a90b7, MaintainTargetPoint 0x2abeb3).
//
// CameraControlFollow: the player-following third-person camera (type record g_158ac90
// "CameraControlFollow", parent "CameraControl", registered by the static initialiser 0x2b5510
// with the configuration "kCameraFollow" g_158ad80).  0x8740 bytes; vtable 0x149ce88 (105
// slots).  Declarations: unk/camera.h.  Roles in comments are INFERRED unless marked [V].
//
// Names with image evidence: CameraControlFollow, its factory and destructors (type record and
// DB names); CameraStartInternal / MaintainTargetPoint (assert function names, slots +0x2a8 /
// +0x268); ReadSettingsFromDcAndSpawner (assert function name of 0x2ad1c0, inlined from
// gamelib/camera/camera-control.h).  No new names are recorded for this TU.
//
// Additional camera movement, probes and settings by gp4. Numerical equivalence untested.
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"      // Locator
#include "unk/process.h"          // Process, Unk_Event, Unk_ProcessFromHandle, g_17697c0
#include "unk/camera.h"           // CameraControlFollow
#include "unk/ndphys.h"           // Unk_SimpleProbe, Unk_ProbeFilter28, sphere cast job
#include "unk/game-object.h"      // sub_0927c10
#include "unk/game-ai.h"          // GetPlayer, sub_0649970, sub_049c950
#include "unk/ai-coordinator.h"   // Unk_ProcessFromHandleNoCheck
#include "unk/game-player.h"      // sub_0472f90, sub_0510f10, sub_04ab1d0, sub_04a0870
#include "unk/level.h"            // sub_07a0730
#include "unk/script.h"           // LookupPointer
#include "unk/startup.h"          // g_156a480, g_1524a70

void* operator new(size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

#define UNK_AT(T, p, off) (*(T*)((U8*)(p) + (off)))

static const char kCameraControlHeader[] = "../../shared/src\\gamelib/camera/camera-control.h";

static_assert(offsetof(CameraControlFollow, field_1d0) == 0x1d0, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, m_job300) == 0x300, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_3d0) == 0x3d0, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_450) == 0x450, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_8150) == 0x8150, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_8320) == 0x8320, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, m_job8360) == 0x8360, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_8440) == 0x8440, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_8564) == 0x8564, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_85e8) == 0x85e8, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_8628) == 0x8628, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_86f0) == 0x86f0, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_8705) == 0x8705, "CameraControlFollow layout");
static_assert(offsetof(CameraControlFollow, field_8725) == 0x8725, "CameraControlFollow layout");
static_assert(sizeof(CameraControlFollow) == 0x8740, "CameraControlFollow size");
static_assert(sizeof(Unk_SimpleProbe) == 0xa0, "probe size");

// Sphere cast job member (unk/camera.h), as in melee-probes.cpp.
inline Unk_CameraCastJob::Unk_CameraCastJob() { sub_0936f00((Unk_CastJob*)m_job); }
inline Unk_CameraCastJob::~Unk_CameraCastJob() { sub_0927c10((Unk_CastJob*)m_job); }

// Element constructor of the probe array: clears the result part, hit fraction -1.  The ndphys
// declaration of Unk_SimpleProbe has no constructor, so this TU-local subclass carries the one the
// loop at 0x2a8390 shows (+0x30 normal, +0x50 surface, +0x58 = -1, +0x60..+0x7c, +0x80).
// File-local overlay: no other TU constructs these probes.
struct Unk_FollowProbe : public Unk_SimpleProbe
{
    Unk_FollowProbe()
    {
        m_result.m_normal = _mm_setzero_ps();
        m_result.m_surface = 0;
        m_result.m_t = -1.0f;
        m_result.m_hRec = NULL;
        m_result.m_hPid = 0;
        *(uint32_t*)pad_80 = 0;   // +0x80 [V 0x2a83b0] role UNRESOLVED
    }
};

inline Unk_CameraFollowProbes::Unk_CameraFollowProbes()
{
    for (int i = 0; i < 200; i++)
        new (&m_data[i * 0xa0]) Unk_FollowProbe;
}

// Tension mode (tension.cpp sub_0649970) other than 0 and 1; the call is made twice [V 0x2aa32d].
static inline bool TensionModeAbove1()
{
    return sub_0649970() != 1 && sub_0649970() != 0;
}

// Virtual slots of game objects not declared with these prototypes in the shared headers.
// Slot +0x258 returns a Locator through the hidden pointer (NdGameObject::vf_258 at 0x7e13a0
// writes 0x20 bytes; the callers reserve a 0x20-byte slot) and the callers keep its position.
typedef Locator (*Unk_JointPosFn)(Process* pObj, StringId32 id);
static inline Unk_Vec4 ObjectPoint(Process* pObj, StringId32 id)   // slot +0x258, sret [V 0x2ab873]
{
    return (*(Unk_JointPosFn* const*)pObj)[0x258 / 8](pObj, id).m_pos;
}
typedef bool (*Unk_BoolSlotFn)(void* p);
static inline bool CallBoolSlot(void* p, size_t offset)
{
    return (*(Unk_BoolSlotFn* const*)p)[offset / 8](p);
}
typedef float (*Unk_FloatSlotFn)(void* p);
static inline float CallFloatSlot(void* p, size_t offset)
{
    return (*(Unk_FloatSlotFn* const*)p)[offset / 8](p);
}

// @func 0x002a82c0 sym=_ZL31CameraControlFollow_TypeFactoryPvS_
// Name: DB 'CameraControlFollow::$TypeFactory' [string-evidence].
__attribute__((used)) static void* CameraControlFollow_TypeFactory(void* a, void* pMem)
{
    (void)a;
    if (pMem == NULL)
        pMem = operator new(0x8740);
    return new (pMem) CameraControlFollow;
}

// @func 0x002a8300
CameraControlFollow::CameraControlFollow()
    : field_1d0(_mm_setzero_ps()), field_1e0(_mm_setzero_ps()), field_1f0(_mm_setzero_ps()),
      field_200(_mm_setzero_ps()), field_210(_mm_setzero_ps()), field_220(_mm_setzero_ps()),
      field_230(_mm_setzero_ps()), field_260(_mm_setzero_ps()), field_270(_mm_setzero_ps()),
      field_290(_mm_setzero_ps()), field_2a0(_mm_setzero_ps()), field_2b0(_mm_setzero_ps()),
      field_2c0(_mm_setzero_ps()), field_2d0(0.0f), field_2d4(0.0f), field_2d8(0.0f), field_2dc(0.0f),
      field_424(), field_8330(_mm_setzero_ps()), field_8350(0), field_8358(0.0f), field_8584(0),
      field_8588(0), field_85e8(0), field_85ec(0), field_85f0(0), field_85f4(0), field_85f8(0),
      field_8624(0), field_8634(0), field_8688(0), field_86b1(false), field_86fc(0), field_8700(0),
      field_8708(0), field_8710(0), field_8718(0), field_8720(0), field_8724(false), field_8725(true)
{
}

// @func 0x002a84c0
// May this camera serve the request: the base test, then the DC settings id (the request's, or
// the default of vf_2b0) and the spawner id must be the running ones.
bool CameraControlFollow::vf_190(const Unk_CameraStartInfo& info)
{
    if (!CameraControl::vf_190(info))
        return false;
    StringId32 dcId = info.m_dcSettingsId;
    if (dcId != 0)
    {
        if (field_e4 != dcId)
            return false;
    }
    else if (field_e4 != vf_2b0())
        return false;
    return info.m_spawnerId == field_c8;
}

// @func 0x002a8520
// Start: with no player, a 300-tick blend.  Otherwise start at the stored or current screen
// locator ("kCameraNone" running: no blend), then CameraStartInternal; from the contextual-look
// and two other configurations, aim at the player's aim point and blend for the DC value
// 0xcf42cf2b seconds.
Unk_CameraBlend CameraControlFollow::vf_188(const Unk_CameraStartInfo& baseInfo)
{
    Unk_CameraFollowStartInfo info = (const Unk_CameraFollowStartInfo&)baseInfo;
    U32 screen = m_screenIndex;
    Unk_CameraConfigRef config = sub_074dce0(sub_0748060(screen), false);
    sub_0748420(sub_0748060(screen), false);   // result unused [V 0x2a85a8]
    Character* pPlayer = GetPlayer(screen);
    if (pPlayer == NULL)
    {
        Unk_CameraBlend blend;
        blend.m_time.m_value = 300;
        blend.m_curve = 2;
        return blend;
    }

    I32 ticks;
    if (config.m_p == &g_16378d0)
    {
        const Locator* pLoc = sub_028c9f0(screen);
        info.field_50 = true;
        ticks = 0;
        info.m_loc = *pLoc;
    }
    else
    {
        Locator loc;
        if (sub_028c980(screen, &loc))
        {
            info.field_50 = true;
            info.m_loc = loc;
        }
        ticks = 300;
    }
    sub_0742b10(info);   // result unused [V 0x2a8653]

    Process* pTarget = Unk_ProcessFromHandle(info.m_hTarget.m_pRec, info.m_hTarget.m_id);
    CameraStartInternal(pTarget, info.m_spawnerId, info.field_50 ? &info.m_loc : NULL, true, false,
                        info.field_54);

    if (!field_8724)
    {
        if (config.m_p == &g_158a270 || config.m_p == (const Unk_CameraConfig*)g_158a9b0
            || config.m_p == &g_158a1c0)
        {
            MaintainTargetPoint(sub_0510f10(UNK_AT(void*, pPlayer, 0x1090)));
            field_86f0 = true;
            ticks = (I32)(*(const float*)LookupPointer(0xcf42cf2b) * 300.0f);
        }
    }
    Unk_CameraBlend blend;
    blend.m_time.m_value = ticks;
    blend.m_curve = 2;
    return blend;
}

// @func 0x002a87b0
// Up axis.
Unk_Vec4 CameraControlFollow::vf_290()
{
    return Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

// @func 0x002a99c0
// 1.7 in tension mode 3, else 2.0, plus the non-negative value of slot +0xe0 of the player's
// +0x10b0 object.
float CameraControlFollow::sub_02a99c0()
{
    float base = sub_0649970() == 3 ? 1.7f : 2.0f;
    if (GetPlayer(m_screenIndex) == NULL)
        return base;
    float extra = CallFloatSlot(UNK_AT(void*, GetPlayer(m_screenIndex), 0x10b0), 0xe0);
    if (extra < 0.0f)
        extra = 0.0f;
    return base + extra;
}

// @func 0x002a9e80
// Selects the nine settings values by the tension mode (<= 1: +0x148 set, else +0x124 set).
// Elements 2/3 and 6/7 of the +0x124 set and 6/7 of the +0x148 set are swapped [V].
void CameraControlFollow::sub_02a9e80()
{
    const Unk_CameraFollowSettings& s = field_8150;
    if ((U32)sub_0649970() <= 1)
    {
        field_82e0[2] = s.field_148[2];
        field_82e0[3] = s.field_148[3];
        field_82e0[0] = s.field_148[0];
        field_82e0[1] = s.field_148[1];
        field_82e0[4] = s.field_148[4];
        field_82e0[5] = s.field_148[5];
        field_82e0[6] = s.field_148[7];
        field_82e0[7] = s.field_148[6];
        field_82e0[8] = s.field_148[8];
    }
    else
    {
        field_82e0[2] = s.field_124[3];
        field_82e0[3] = s.field_124[2];
        field_82e0[0] = s.field_124[0];
        field_82e0[1] = s.field_124[1];
        field_82e0[4] = s.field_124[4];
        field_82e0[5] = s.field_124[5];
        field_82e0[6] = s.field_124[7];
        field_82e0[7] = s.field_124[6];
        field_82e0[8] = s.field_124[8];
    }
}

// @func 0x002a9f70
// base + up * c.y + dir * (scale * c.x), c the +0x8440 curve value at t.
Unk_Vec4 CameraControlFollow::sub_02a9f70(const Unk_Vec4& base, const Unk_Vec4& dir, float t, float scale)
{
    Unk_Vec4 c = field_8440.sub_0754a00(t);
    Unk_Vec4 up = vf_290();
    __m128 side = _mm_mul_ps(_mm_mul_ps(_mm_set1_ps(scale), UnkV_Splat0(c.m)), dir.m);
    __m128 vert = _mm_add_ps(_mm_mul_ps(UnkV_Splat1(c.m), up.m), base.m);
    return Unk_Vec4(_mm_add_ps(vert, side));
}

// @func 0x002aa2b0
// Restart at a locator: CameraStartInternal with no spawner, field_8725 and field_8564.
void CameraControlFollow::sub_02aa2b0(Process* pTarget, const Locator* pLoc)
{
    CameraStartInternal(pTarget, 0, pLoc, field_8725, false, field_8564);
}

// @func 0x002aa2e0
void CameraControlFollow::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    field_8440.sub_0753ef0(delta, lo, hi);
    CameraControl::vf_10(delta, lo, hi);
}

// @func 0x002aa320
// Critically damped spring (omega 2) of field_835c towards settings field_17c, or field_180
// when the player's move mode is 4 or the tension mode is above 1 and the player is not in
// state 0xa7eb9162; field_8358 is the velocity.  Constants [V 0x10c11f4..0x10c11fc].
void CameraControlFollow::sub_02aa320()
{
    bool tension = TensionModeAbove1();
    bool moveMode = sub_0472f90(&UNK_AT(U8, GetPlayer(m_screenIndex), 0x2528));
    bool inState = sub_0a7f180(GetPlayer(m_screenIndex), 0xa7eb9162);
    float target = ((moveMode || tension) && !inState) ? field_8150.field_180 : field_8150.field_17c;

    float dt = UNK_AT(float, g_156a480, 0x1c8);
    float x = 2.0f * dt;
    float decay = 1.0f / (1.0f + x + 0.48f * x * x + 0.235f * x * x * x);
    float change = field_835c - target;
    float temp = (field_8358 + 2.0f * change) * dt;
    field_8358 = (field_8358 - 2.0f * temp) * decay;
    field_835c = target + decay * (change + temp);
}

// @func 0x002aa440
float CameraControlFollow::vf_2c0()
{
    return field_835c;
}

// @func 0x002ab7c0
Unk_Vec4 CameraControlFollow::vf_300()
{
    Unk_Vec4 v = vf_2f0();
    return Unk_Vec4(_mm_add_ps(v.m, field_8320.m));
}

// @func 0x002ab800
// Point 0x3a83fc57 of the target (handle dereferenced without checks) less the +0x8320 offset;
// kept in field_86e0.
Unk_Vec4 CameraControlFollow::vf_2f0()
{
    Process* pTarget = Unk_ProcessFromHandleNoCheck(field_d0.m_pRec);
    Unk_Vec4 p = ObjectPoint(pTarget, 0x3a83fc57);
    field_86e0 = Unk_Vec4(_mm_sub_ps(p.m, field_8320.m));
    return field_86e0;
}

// @func 0x002ab8b0
// Point 0x3a83fc57 of the target, kept in field_86d0.
Unk_Vec4 CameraControlFollow::vf_2f8()
{
    Process* pTarget = Unk_ProcessFromHandleNoCheck(field_d0.m_pRec);
    Unk_Vec4 p = ObjectPoint(pTarget, 0x3a83fc57);
    field_86d0 = p;
    return field_86d0;
}

// @func 0x002ab950
// Aim point of the target's player (sub_049c950), else zero.
Unk_Vec4 CameraControlFollow::vf_270()
{
    Process* pTarget = Unk_ProcessFromHandle(field_d0);
    Process* pPlayer = sub_049c950(pTarget);
    if (pPlayer != NULL)
        return sub_0510f10(UNK_AT(void*, pPlayer, 0x1090));
    return Unk_Vec4(_mm_setzero_ps());
}

// @func 0x002ace60
float CameraControlFollow::vf_2e8()
{
    return 0.22f;
}

// @func 0x002ace70
// Default DC settings id: the screen's default-follow setting when set, else chosen from the
// player's state; with no player the setting (0) is returned.
StringId32 CameraControlFollow::vf_2b0()
{
    StringId32 id = sub_028c6d0(m_screenIndex);
    Character* pPlayer = GetPlayer(m_screenIndex);
    if (pPlayer == NULL)
        return id;
    bool tension = TensionModeAbove1();
    if (id != 0)
        return id;
    bool flag = field_8628;
    if (CallBoolSlot(pPlayer, 0x950))
        return 0x92676ecc;
    if (sub_04ab1d0(m_screenIndex))
        return 0x2ef69e33;
    if (sub_04a0870(GetPlayer(m_screenIndex)))
        return 0x25d7a833;
    if (field_8628 && !CallBoolSlot(GetPlayer(m_screenIndex), 0x3d0))
        return 0x5f3be7b9;
    // Q14: Return the tension setting before falling through to the default.
    if (flag || tension)
        return 0x666d61d5;
    return 0x4fb5ecb8;
}

// @func 0x002ad1c0
// Name: assert function 'ReadSettingsFromDcAndSpawner' [string-evidence] (camera-control.h code).
EntitySpawner* CameraControlFollow::sub_02ad1c0(Unk_CameraFollowSettings* pOut, StringId32 dcId,
                                                StringId32 spawnerId)
{
    RECON_ASSERT(dcId != 0,
                 "dcSettingsId != INVALID_STRING_ID && \"A camera must always have some kind of valid DC "
                 "settings id! Make a default if you don't have one.\"",
                 kCameraControlHeader, "ReadSettingsFromDcAndSpawner", 0x89);
    const Unk_CameraFollowSettings* pSettings = (const Unk_CameraFollowSettings*)LookupPointer(dcId);
    RECON_ASSERT(pSettings, "pSettings", kCameraControlHeader, "ReadSettingsFromDcAndSpawner", 0x8b);
    *pOut = *pSettings;
    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, spawnerId);
    vf_260(pOut, pSpawner);
    return pSpawner;
}

// @func 0x002ad5e0
void CameraControlFollow::vf_2a0(const Unk_Vec4& v)
{
    field_85d0 = v;
    field_85c0 = true;
}

// @func 0x002ae840
void CameraControlFollow::vf_1d0()
{
    field_85ec = UNK_AT(U32, g_156a480, 0x1c0);
}

// @func 0x002af500
// Clears the two flags and returns field_2d4.  The two up-axis calls have unused results [V].
float CameraControlFollow::vf_330()
{
    field_8705 = false;
    field_8706 = false;
    Unk_Vec4 a = vf_290();
    Unk_Vec4 b = vf_290();
    (void)a;
    (void)b;
    return field_2d4;
}

// @func 0x002b21b0
// With a player: true when its move mode is 4; otherwise false when sub_02b1340, else tension
// mode 3.  The state id read from the player is not used [V 0x2b21f9].
bool CameraControlFollow::vf_2d0()
{
    Character* pPlayer = GetPlayer(m_screenIndex);
    if (pPlayer == NULL)
        return false;
    if (sub_0472f90(&UNK_AT(U8, pPlayer, 0x2528)))
        return true;
    if (sub_02b1340())
        return false;
    sub_0a7f240(pPlayer);
    return sub_0649970() == 3;
}

// @func 0x002b2730
Unk_ProbeFilter28 CameraControlFollow::vf_288()
{
    Unk_ProbeFilter28 filter;
    filter.m_layers = 0x10609e;
    filter.field_08 = 0x2000;
    filter.field_10 = NULL;
    filter.field_18 = 0;
    filter.field_20 = 0;
    return filter;
}

// @func 0x002b28d0
// The target handle is live (no access hooks) and the +0x300 cast job is valid.
bool CameraControlFollow::vf_310()
{
    Unk_ProcessHandleRec* pRec = field_d0.m_pRec;
    if (pRec == NULL)
        return false;
    if (field_d0.m_id == 0)
        return false;
    Process* p = pRec->m_pProcess;
    if (p == NULL)
        return false;
    if (p->field_8c != field_d0.m_id)
        return false;
    return sub_0937210((Unk_CastJob*)m_job300.m_job);
}

// @func 0x002b2920
// 1 - clamp((|field_200 . up| - 0.5) / 0.4, 0, 1), written as a lerp from 1 to 0.
float CameraControlFollow::vf_278()
{
    Unk_Vec4 up = vf_290();
    float d = fabsf(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(field_200.m, up.m))));
    float t = (d - 0.5f) / 0.4f;
    t = t > 0.0f ? t : 0.0f;
    t = t < 1.0f ? t : 1.0f;
    float inv = 1.0f - t;
    return t * 0.0f + inv;
}

// @func 0x002b5410
// Event 0xb01c1f31: maintain the point given by the first parameter (or the empty value).
void CameraControlFollow::vf_78(Unk_Event* pEvent)
{
    if (pEvent->m_message == 0xb01c1f31)
    {
        const Unk_BoxedValue& param = pEvent->m_numParams > 0 ? pEvent->m_params[0] : g_17697c0;
        Unk_Vec4 point = *(const Unk_Vec4*)param.m_value;
        MaintainTargetPoint(point);
    }
    CameraControl::vf_78(pEvent);
}

// @func 0x002b5480 sym=_ZN19CameraControlFollowD2Ev
// @func 0x002b54c0 sym=_ZN19CameraControlFollowD0Ev
CameraControlFollow::~CameraControlFollow()
{
}

#include "unk/camera-follow-extra.h"
#include <string.h>

namespace {
using C = CameraControlFollow;
using V = Unk_Vec4;
template<class T> inline T& at(void* p,int n) { return *(T*)((U8*)p+n); }
inline float& fl(void* p,int n) { return at<float>(p,n); }
inline V& vec(void* p,int n) { return at<V>(p,n); }
inline U32& word(void* p,int n) { return at<U32>(p,n); }
inline U8& flag(void* p,int n) { return at<U8>(p,n); }
inline void*& ptr(void* p,int n) { return at<void*>(p,n); }
inline float dot(__m128 a,__m128 b) { return UnkV_Dot3(a,b)[0]; }
// Q14: same dot product with the original's add operand order at some call sites.
inline float dotP(__m128 a,__m128 b) { return UnkV_Dot3P(a,b)[0]; }
inline float length3(__m128 a) { return sqrtf(dot(a,a)); }
inline __m128 unit(__m128 a,__m128 fallback=_mm_setzero_ps()) {
    return UnkV_NormalizeOr(a,UnkV_Dot3(a,a),fallback);
}
inline float dt() { return fl(g_156a480,0x1c8); }
inline float spring(float& x,float& v,float target,float time,float speed) {
    float a=speed*time, decay=1/(1+a+.48f*a*a+.235f*a*a*a);
    float d=x-target, step=(v+speed*d)*time;
    v=(v-speed*step)*decay;
    return x=target+(d+step)*decay;
}
inline __m128 point(__m128 p) { return _mm_blend_ps(p,_mm_set1_ps(1),8); }
inline float fraction(void* probe,V a,V b,V* normal) {
    if (normal) *normal=vec(probe,0x30);
    if (fl(probe,0x90)<0) return -1;
    auto d=b.m-a.m;
    // Divides through the refined reciprocal estimate (vrcpps + one Newton step, 0x2b07ab..0x2b07f4).
    float t=dot(vec(probe,0x40).m-a.m,d)*_mm_cvtss_f32(UnkV_RecipNR(UnkV_Dot3(d,d)));
    return t>.999f ? -1 : t;
}
inline int cast(C* c,U8* list,int index,V a,V b) {
    U8* probe=list+0xa0*index;
    auto start=a.m+unit(b.m-a.m)*_mm_set1_ps(c->vf_2e8());
    vec(probe,0)=start;
    vec(probe,16)=b.m-start;
    fl(probe,32)=c->vf_2e8();
    return index+1;
}
}

// No callers identified for these four leaf functions. Signatures [I].

// @func 0x002a82f0
int sub_02a82f0() { return 0; }

// @func 0x002aa8e0
void sub_02aa8e0() {}

// @func 0x002abbb0
void sub_02abbb0() {}

// @func 0x002b5470
bool sub_02b5470() { return true; }


// @func 0x002aeb80
void sub_02aeb80(C*,void* probe,const V& start,const V& delta,float radius)
{
    vec(probe,0)=start;
    vec(probe,16)=delta;
    fl(probe,32)=radius;
}

// @func 0x002aeba0
int sub_02aeba0(C* c,U8* list,int index,const V& a,const V& b)
{
    return cast(c,list,index,a,b);
}

// @func 0x002aecb0
float sub_02aecb0(C*,U8* list,int index,const V& a,const V& b,V* normal)
{
    return fraction(list+0xa0*(I64)index,a,b,normal);
}

// @func 0x002aed80
int sub_02aed80(C* c,V a,V b,U8* list,int index)
{
    return cast(c,list,index,a,b);
}

// @func 0x002aee90
// normal is always written (no null test before the store at 0x2aeeb0): a reference.
V sub_02aee90(C*,U8* list,int index,const V& a,const V& b,V& normal)
{
    float t=fraction(list+0xa0*(I64)index,a,b,&normal);
    return a.m+(b.m-a.m)*_mm_set1_ps(t<0?1:t);
}

// @func 0x002aff20
bool sub_02aff20(C*,U8* list,int index)
{
    // Entries index, index+1 and index+2 (0xa0 bytes each); the original adds without overflow
    // assumptions and sign-extends each sum (Q14: unsigned add, then the int cast).
    return fl(list+(I64)index*0xa0,0x90)<0
        || fl(list+(I64)(I32)(index+1u)*0xa0,0x90)<0
        || fl(list+(I64)(I32)(index+2u)*0xa0,0x90)<0;
}

// @func 0x002b5510
void sub_02b5510()
{
    const char* name="CameraControlFollow";
    g_158ac8c=0;
    auto id=StringToStringId(name,true);
    sub_0beb8e0(&g_158ac90,(void*)name,id,CameraControlFollow_TypeFactory,0xc000,StringToStringId("CameraControl",true));
    __cxa_atexit((void(*)(void*))sub_0bebaa0,&g_158ac90,g_1520448);
    auto info=new (g_158ad20) Unk_CameraStartInfo;
    fl(g_158ad20,0x54)=-1;
    new (g_158ad80) Unk_CameraConfig("kCameraFollow",name,info,0x60,Unk_CameraKind(1,0),Unk_CameraPriority(2));
    __cxa_atexit(sub_0a26d50,g_158ad80,g_1520448);
}

// @func 0x002acf80
void sub_02acf80(Unk_CameraFollowSettings* out,Unk_CameraFollowSettings* dc)
{
    if (!flag(dc,0x190)) {
        memcpy(dc,out,0x190);
        return;
    }
    memcpy((U8*)out+0x60,(U8*)dc+0x60,0x6c);
    fl(out,0xd0)=fl(dc,0xd0);
    fl(out,0xd8)=fl(dc,0xd8);
    fl(out,0xe0)=fl(dc,0xe0);
    flag(out,0xe8)=flag(dc,0xe8);
    memcpy(out->pad_188,dc->pad_188,8);
    out->m_fov=dc->m_fov;
}

// @func 0x002ad060
void CameraControlFollow::vf_2b8()
{
    sub_02ad1c0(&field_8150,word(this,0xe4),word(this,0xc8));
    sub_02acf80(&field_8150,const_cast<Unk_CameraFollowSettings*>(vf_340()));
    field_8320=vf_290().m*_mm_set1_ps(field_8150.field_184);
    field_8440.sub_0753eb0();
}

// @func 0x002ad2e0
void CameraControlFollow::vf_260(Unk_CameraFollowSettings* out,const EntitySpawner* spawner)
{
    sub_07429b0(out,spawner);
    sub_0753990((U8*)out+0x60,const_cast<EntitySpawner*>(spawner));
    if (!spawner) return;
    auto table=at<Unk_EntityDbTable*>((void*)spawner,0x68);
    if (!table) return;
    auto setting=[&](U32 key,int offset) {
        float& f=fl(out,offset);
        if (auto v=sub_079ea80(table,key)) f=sub_079ebe0(v,&f);
    };
    setting(0xcb374b84,0xd0);
    setting(0x54bfd545,0xd8);
    setting(0xdc77e719,0xe0);
    setting(0xa93feb40,0x17c);
    setting(0x29d1af4c,0x180);
    setting(0x1af6206d,0xe4);
    setting(0xdcc065a,0x188);
    I32 enabled=flag(out,0xe8)^1;
    if (auto v=sub_079ea80(table,0xf67bf8ae)) enabled=sub_079eb40(v,&enabled);
    flag(out,0xe8)=!enabled;
}

// @func 0x002ad4c0
void sub_02ad4c0(C* c,const V& dir)
{
    vec(c,0x85b0)=dir;
    fl(c,0x8438)=1;
    auto origin=c->vf_2f8();
    auto curve=c->field_8440.sub_0754a00(c->field_8564);
    auto& p=vec(c,0x8310);
    p=origin.m+c->vf_290().m*UnkV_Splat1(curve.m)+dir.m*UnkV_Splat0(curve.m);
    p=vec(c,0x85a0)=sub_02aa000(c,c->vf_300(),nullptr,p);
    vec(c,0x8340)=point(p.m);
}

// @func 0x002b2760
float CameraControlFollow::vf_2e0()
{
    float base=sub_02a99c0();
    spring(fl(this,0x8580),fl(this,0x8584),base,dt(),10);
    auto a=vf_2f0();
    return dotP(a.m,vf_290().m)+fl(this,0x8580);
}

namespace {
inline __m128 cross(__m128 a,__m128 b) {
    auto t=a*_mm_permute_ps(b,9)-b*_mm_permute_ps(a,9);
    return _mm_permute_ps(t,9);
}
inline __m128 rotate(__m128 q,__m128 v) {
    auto t=cross(q,v);
    auto r=t*UnkV_Splat3(q)+cross(q,t);
    return v+(r+r);
}
inline __m128 spin(__m128 axis,float half,__m128 v) {
    auto u=axis*_mm_set1_ps(sub_1085fb0(half,0,0));
    return rotate(_mm_blend_ps(u,_mm_set1_ps(sub_1085fb0(half,1,0)),8),v);
}
inline __m128 Y() { return _mm_setr_ps(0,1,0,0); }
inline __m128 Z() { return _mm_setr_ps(0,0,1,0); }
inline Locator targetLoc(C* c) {
    auto h=c->field_d0;
    auto p=Unk_ProcessFromHandle(h.m_pRec,h.m_id);
    return at<BoundFrame>(p,0xd0).GetLocatorWs();
}
inline V bestVertical(U8* list,int i,V end,V start,float sign) {
    float best=-1;
    auto point=end.m;
    auto candidate=point;
    for (int j=0;j<10;j++) {
        float t=fraction(list+0xa0*(I64)(i+j),start,end,nullptr);
        if (t<0) return candidate;
        if (t>best) {
            point=candidate;
            best=t;
        }
        candidate+=Y()*_mm_set1_ps(sign*.5f);
    }
    return start.m+(point-start.m)*_mm_set1_ps(best);
}
}

// @func 0x002aa000
V sub_02aa000(C* c,V a,void*,V b)
{
    Unk_FollowProbe probes[200];
    cast(c,(U8*)probes,0,a,b);
    sub_0923d00("",0,"");
    auto filter=c->vf_288();
    _SimpleProbeBatched(probes,&filter,1,0,4);
    V normal;   // unused: the inlined store to it is dead (0x2aa1bc..0x2aa297)
    return sub_02aee90(c,(U8*)probes,0,a,b,normal);
}

// @func 0x002aba00
void sub_02aba00(C* c,const V& target)
{
    auto base=c->vf_2f8();
    auto dir=vec(c,0x85b0).m;
    auto h=UnkV_Dot3(dir,c->vf_290().m);
    auto flat=unit(dir-h*c->vf_290().m,Z());
    auto q=sub_0c6e230(flat,Y(),true);
    vec(c,0x8600)=rotate(q.m,target.m-base.m);
}

// @func 0x002b0750
V sub_02b0750(C*,U8* list,int i,V end,V start)
{
    return bestVertical(list,i,end,start,1);
}

// @func 0x002b0860
V sub_02b0860(C*,U8* list,int i,V end,V start)
{
    return bestVertical(list,i+10,end,start,-1);
}

// @func 0x002afc70
int sub_02afc70(C* c,U8* list,int i,V end,V start)
{
    for (int j=0;j<2;j++) {
        auto p=end.m;
        for (int k=0;k<5;k++) {
            i=cast(c,list,i,start,p);
            p+=Y()*_mm_set1_ps(j?-.5f:.5f);
        }
    }
    return i;
}

// @func 0x002aef90
int sub_02aef90(C* c,U8* list,int i,V end,V start)
{
    for (int side=0;side<2;side++) {
        auto p=end.m;
        for (int j=0;j<10;j++) {
            i=cast(c,list,i,start,p);
            float angle=(float(j)+.5f)*.017453293f*(side?.5f:-.5f);
            p=start.m+spin(Y(),angle,p-start.m);
        }
    }
    return i;
}

// @func 0x002aff80
int sub_02aff80(C* c,U8* list,int i)
{
    V start=targetLoc(c).m_pos.m+c->vf_290().m;
    auto forward=rotate(targetLoc(c).m_rot.m,Z());
    auto left=spin(Y(),-.1308997f,forward);
    auto right=spin(Y(),.1308997f,forward);
    i=cast(c,list,i,start,start.m+forward*_mm_set1_ps(3));
    i=cast(c,list,i,start,start.m+left*_mm_set1_ps(3));
    return cast(c,list,i,start,start.m+right*_mm_set1_ps(3));
}

// @func 0x002b0e80
void sub_02b0e80(C* c,V a,V b)
{
    auto job=(Unk_CastJob*)&c->m_job300;
    auto probes=(Unk_SimpleProbe*)&c->field_450;
    auto list=(U8*)probes;
    auto& count=word(c,0x2e4);
    count=0;
    count=cast(c,list,0,a,b);
    word(c,0x2ec)=1;
    count=sub_02afc70(c,list,1,b,a);
    word(c,0x2f0)=count;
    count=sub_02aef90(c,list,count,b,a);
    word(c,0x2f4)=count;
    count=sub_02aff80(c,list,count);
    if (sub_0937210(job)) sub_0937230(job);
    sub_0923e20(job,probes,count,1,0x840,4);
    sub_0923d00("",0,"");
    auto filter=c->vf_288();
    sub_0924100(job,probes,&filter,count);
}

// @func 0x002b1780
void CameraControlFollow::vf_320(void*,V* a,const V*,const V* b,bool,bool,void*,float*,const V*)
{
    vec(this,0x270)=vf_300();
    vec(this,0x2a0)=*a;
    vec(this,0x2b0)=*b;
    if (g_15ea780[0x50*(U64)m_screenIndex+0x34]) {
        vf_2e8();
        vf_2e8();
        vf_2e8();
        sub_02b0e80(this,vec(this,0x2a0),vec(this,0x2b0));
    }
}

#include "unk/ailib.h"

namespace {
constexpr char followFile[]="c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/camera/camera-follow.cpp";
inline bool finite3(__m128 v) { return __builtin_isfinite(v[0])&&__builtin_isfinite(v[1])&&__builtin_isfinite(v[2]); }
inline float sat(float x) { return __builtin_fminf(1,__builtin_fmaxf(0,x)); }
inline float smooth(float x) { x=sat(x); return x*x*(3-2*x); }
inline float mix(float a,float b,float t) { return a*(1-t)+b*t; }
inline __m128 blend(__m128 a,__m128 b,float t) { return a*_mm_set1_ps(1-t)+b*_mm_set1_ps(t); }
inline __m128 project(__m128 v,__m128 n) { return v-n*UnkV_Dot3(v,n); }
inline void spring3(V& x,V& v,V target,float time,float speed) {
    for(int i=0;i<4;i++) {
        float a=x.m[i],b=v.m[i];
        spring(a,b,target.m[i],time,speed);
        x.m[i]=a;
        v.m[i]=b;
    }
}
}

// @func 0x002af550
V sub_02af550(C* c,V end,V start,U8* list,int i)
{
    auto d=end.m-start.m;
    auto h=UnkV_Dot3(c->vf_290().m,d);
    auto side=unit(cross(d-h*c->vf_290().m,Y()),Y());
    V normal;
    if (fraction(list+i*0xa0,start,end,&normal)<0) return end;
    bool reverse=dot(side,normal.m)<0;
    if (reverse) i+=10;
    auto p=end.m, bestPoint=p;
    float best=-1;
    for (int j=0;j<10;j++) {
        float t=fraction(list+(i+j)*0xa0,start,p,nullptr);
        if (t<0) return p;
        if (t>best) {
            bestPoint=p;
            best=t;
        }
        float angle=(float(j)+.5f)*.017453293f*(reverse?.5f:-.5f);
        p=start.m+spin(Y(),angle,p-start.m);
    }
    return start.m+(bestPoint-start.m)*_mm_set1_ps(best);
}

// @func 0x002b0980
void sub_02b0980(C* c,V a,V b,V* hit,V* upper,V* lower,V* side,V* normal,float* scale,V* dir)
{
    auto job=(Unk_CastJob*)&c->m_job300;
    auto list=(U8*)&c->field_450;
    sub_0923d00("",0,"");
    auto filter=c->vf_288();
    sub_09241b0(job,(Unk_SimpleProbe*)list,&filter,word(c,0x2e4));
    sub_0937230(job);
    *hit=sub_02aee90(c,list,word(c,0x2e8),a,b,*normal);
    *upper=sub_02b0750(c,list,word(c,0x2ec),b,a);
    *lower=sub_02b0860(c,list,word(c,0x2ec),b,a);
    *side=sub_02af550(c,b,a,list,word(c,0x2f0));
    bool open=sub_02aff20(c,list,word(c,0x2f4));
    using Slot=float(*)(C*,V,V,U8*,int,V,bool);
    *scale=at<Slot>(ptr(c,0),0x330)(c,b,a,list,word(c,0x2f0),*dir,open);
}

// @func 0x002b1340
bool CameraControlFollow::sub_02b1340()
{
    if (!GetPlayer(m_screenIndex)) return false;
    GetPlayer(m_screenIndex);
    if (!Unk_ProcessFromHandle(field_d0.m_pRec,field_d0.m_id)) return false;
    auto targets=[]() {
        RECON_ASSERT(g_161f5c0,"s_pAiPotentialTargets","../../shared/src\\ailib/util/potential-targets.h","Get",0x17);
        return g_161f5c0;
    };
    U32 n=word(targets(),0x28);
    U8 faction=flag(Unk_ProcessFromHandle(field_d0.m_pRec,field_d0.m_id),0x178);
    auto origin=targetLoc(this).m_pos.m;
    auto velocity=vec(GetPlayer(m_screenIndex),0x1e90).m;
    auto dir=unit(velocity,_mm_set1_ps(1));
    float speed=length3(velocity);
    for (U32 i=0;i<n;i++) {
        auto record=(U8*)ptr(targets(),0x20)+i*0x70;
        if ((record[0x65]&0x12)!=0x10 || !g_1645f10.sub_07ce550(faction,record[0x64])) continue;
        auto d=vec(record,0).m-origin;
        if (fabsf(d[1])>.5f) continue;
        d[1]=0;
        if (length3(d)<=5 && (speed<2 || dot(unit(d),dir)>-.4f)) return true;
    }
    return false;
}

// @func 0x002ae860
V sub_02ae860(C* c)
{
    float distance=length3(vec(c,0x8590).m-vec(c,0x8310).m);
    float speed=distance>2.5f ? mix(35,fl(c,0x8268),sat((distance-2.5f)/1.5f))
                              : mix(250,35,sat((distance-1)/1.5f));
    spring(fl(c,0x85e4),fl(c,0x85e8),speed,dt(),20);
    auto& p=vec(c,0x8340);
    RECON_ASSERT(finite3(p.m),"IsFinite(m_smoothedCameraPos)",followFile,"DoCameraSmoothing",0x50d);
    spring3(p,vec(c,0x8330),point(vec(c,0x8310).m),dt(),fl(c,0x85e4));
    RECON_ASSERT(finite3(p.m),"IsFinite(m_smoothedCameraPos)",followFile,"DoCameraSmoothing",0x50f);
    return p;
}

// @func 0x002aa450
V CameraControlFollow::vf_2c8(const V& pos)
{
    float slope=vf_278();
    auto pivot=vec(this,0x260).m;
    float dist=length3(pivot-pos.m);
    float close=sat((dist/length3(pivot-vec(this,0x280).m)-.8f)/-.1f);
    auto offset=pos.m-vf_2f0().m;
    float height=dot(offset,vf_290().m);
    auto horiz=offset-vf_290().m*_mm_set1_ps(height);
    float low=1-sat((height-1.9f)/.3f);
    float r=fl(this,0x8240);
    float planar=smooth((length3(horiz)-r)/(1-r));
    float spatial=smooth((dist-r)/(1-r));
    float dy=__builtin_fmaxf(0,fl(this,0x2dc)-dot(pos.m,vf_290().m));
    float correction=mix(spatial,planar,low)*dy*mix(1,slope*slope,low);
    return vf_290().m*_mm_set1_ps(correction*close);
}

// @func 0x002b2210
Locator sub_02b2210(C* c,const V& pos,const V& target)
{
    Locator out;
    out.m_pos=pos;
    auto fallback=rotate(sub_074a020(c->m_screenIndex).m_rot.m,Z());
    V forward=unit(unit(target.m-pos.m,fallback),Z());
    auto horizontal=unit(project(-vec(c,0x85b0).m,Y()),Z());
    auto side=unit(cross(horizontal,Y()));
    auto vertical=unit(cross(side,forward.m),c->vf_290().m);
    float alignment=sat(dot(vertical,c->vf_290().m));
    auto adjusted=vertical*_mm_set1_ps(1-alignment);
    auto h=UnkV_Dot3(adjusted,c->vf_290().m);
    auto flat=adjusted-c->vf_290().m*h;
    V up=unit(flat+c->vf_290().m*_mm_set1_ps(alignment),Y());
    out.m_rot=sub_0c6e230(forward,up,true);
    return out;
}

#include "unk/anim-layer.h"


// @func 0x002ab180
V sub_02ab180(C* c,V dir,bool collide,float t)
{
    Unk_FollowProbe probes[2];
    auto list=(U8*)probes;
    auto curve=sub_0754af0(&c->field_8440,t);
    auto base=vec(c,0x260).m;
    V p=base+UnkV_Splat1(curve.m)*c->vf_290().m;
    V travel=p.m-UnkV_Splat0(curve.m)*dir.m-p.m;
    Unk_ProbeFilter28 filter={};
    sub_02aeb80(c,list,p,travel,c->vf_2e8());
    int screen=c->m_screenIndex;
    auto front=_mm_setzero_ps();
    if (GetPlayer(screen)) {
        front=rotate(at<BoundFrame>(GetPlayer(screen),0xd0).GetLocatorWs().m_rot.m,Z());
        if (sub_0a7f180((Process*)GetPlayer(screen),0x5ec9a3e7) ||
            sub_0a7f180((Process*)GetPlayer(screen),0xd69dcc37)) {
            BoundFrame frame;
            auto layer=sub_09fad80(sub_07dcc00((NdGameObject*)GetPlayer(screen)));
            if (sub_09ce530(layer,&frame)) front=rotate(frame.GetLocatorWs().m_rot.m,Z());
        }
    }
    float radius=c->vf_2e8();
    V forward=front*_mm_set1_ps(radius);
    sub_02aeb80(c,list+0xa0,p,forward,radius);
    float a=1,b=1;
    if (collide && c->vf_280()) {
        auto job=(Unk_CastJob*)&c->m_job8360;
        bool valid=sub_0937210(job);
        sub_0923d00("",0,"");
        if (valid) sub_09241b0(job,probes,&filter,2);
        else _SimpleProbeBatched(probes,&filter,2,0,4);
        float& ta=fl(list,0x90);
        float& tb=fl(list,0x130);
        if (ta<0) ta=1;
        if (tb<0) tb=1;
        if (GetPlayer(screen) && sub_0a7f180((Process*)GetPlayer(screen),0x69fbe076))
            ta=tb=1;
        auto& x=fl(c,0x86f4);
        auto& y=fl(c,0x86f8);
        spring(x,fl(c,0x86fc),ta,GetProcessDeltaTime(),10);
        if (x>ta) x=ta;
        spring(y,fl(c,0x8700),tb,GetProcessDeltaTime(),10);
        if (y>ta) y=ta;
        sub_0923e20(job,probes,2,1,0x840,4);
        sub_0923d00("",0,"");
        sub_0924100(job,probes,&filter,2);
        a=x;
        b=y;
    }
    return p.m+travel.m*_mm_set1_ps(b)-base+forward.m*_mm_set1_ps(a)-forward.m;
}
namespace {
inline __m128 curvePoint(C* c,V base,V dir,float t) {
    auto u=c->field_8440.sub_0754a00(t);
    return base.m+c->vf_290().m*UnkV_Splat1(u.m)+dir.m*UnkV_Splat0(u.m)*_mm_set1_ps(fl(c,0x8438));
}
template<class Residual> float solvePitch(float t,Residual residual) {
    float step=1;
    for (int i=0;i<20;i++) {
        float e=residual(t);
        if (fabsf(e)<1.e-5f) break;
        t=fmodf(sat(t+(e<0?step:-step)),1.f);
        step*=.5f;
    }
    return t;
}
}

// @func 0x002a9a40
float sub_02a9a40(C* c,const V& dir)
{
    auto base=c->vf_2f8();
    auto& axis=vec(c,0x85b0);
    return solvePitch(c->field_8564,[&](float t) {
        auto eye=curvePoint(c,base,axis,t);
        auto focus=sub_0754c20(&c->field_8440,base,axis,c->vf_290(),t);
        return dot(dir.m-unit(focus.m-eye,Z()),c->vf_290().m);
    });
}

// @func 0x002aa8f0
float sub_02aa8f0(C* c,const V& target,float height)
{
    auto base=c->vf_2f8();
    auto& axis=vec(c,0x85b0);
    return solvePitch(c->field_8564,[&](float t) {
        auto eye=curvePoint(c,base,axis,t);
        auto focus=base.m+sub_02ab180(c,axis,false,t).m;
        float r=fl(c,0x8240);
        float strength=1-sat((length3(focus-eye)-r)/(1-r));
        auto side=unit(cross(axis.m,Y()));
        float lateral=c->vf_2c0()*strength*(word(c,0x862c)==1?1:-1);
        focus+=side*_mm_set1_ps(lateral)+c->vf_290().m*_mm_set1_ps(height);
        auto offset=eye+c->vf_290().m*_mm_set1_ps(height);
        return dot(unit(target.m-focus,Z())-unit(focus-offset,Z()),c->vf_290().m);
    });
}

namespace {
constexpr float rad=.01745329252f;
inline int now() { return word(g_156a480,0x1c0); }
inline float angle(__m128 a,__m128 b) {
    float x=dot(a,b);
    return acosf(x>1?1:x< -1?-1:x);
}
inline float approach(float& x,float target,float step) {
    if (step<0) step=0;
    float d=target-x;
    return x+=d>step?step:d< -step?-step:d;
}
inline __m128 arc(C* c,__m128 from,__m128 to,float theta,float rate) {
    float t=sat(dt()*rate*rad*fl(c,0x82d8)/theta);
    float s=sub_1085fb0(theta,0,0);
    auto v=from*_mm_set1_ps(sub_1085fb0((1-t)*theta,0,0)/s)
           +to*_mm_set1_ps(sub_1085fb0(t*theta,0,0)/s);
    auto h=UnkV_Dot3(v,c->vf_290().m);
    return unit(v-h*c->vf_290().m,Z());
}
}

// @func 0x002ae2f0
void CameraControlFollow::vf_2d8(bool moving,const Unk_CameraLocation*,V* wanted,V* direction,float speed)
{
    bool locked=flag(this,0x86b1);
    auto& yaw=fl(this,0x8354);
    auto& velocity=fl(this,0x8350);
    int last=(int)field_85ec;
    if ((int)word(this,0x85f0)>last) last=word(this,0x85f0);
    if (!moving || (!(speed>.9f && !flag(this,0x8238) && !vf_2d0()) && !locked) ||
        now()-last<=(locked?150:int(fl(this,0x82bc)*300))) {
        spring(yaw,velocity,0,dt(),7);
        return;
    }
    if (locked) *wanted=vec(this,0x86c0);
    float a=angle(direction->m,wanted->m);
    if (a<=rad) return;
    auto side=unit(cross(direction->m,Y()),Z());
    float t=sat((a/rad-field_82e0[0])/(field_82e0[1]-field_82e0[0]));
    float rate=locked?180:mix(field_82e0[2],field_82e0[3],t);
    if (dot(side,wanted->m)<0) rate=-rate;
    spring(yaw,velocity,rate,dt(),locked?10:mix(field_82e0[4],field_82e0[5],t));
    if (rate*yaw>0) {
        if (fabsf(yaw)>fabsf(rate)) yaw=rate;
        *direction=arc(this,direction->m,wanted->m,a,fabsf(yaw));
    }
}

// @func 0x002ad600
bool CameraControlFollow::vf_318(V* dir,void* input,const V*,bool moving,const V* wanted,
                                      const Unk_CameraLocation* loc,float speed)
{
    if (sub_028bce0(m_screenIndex) && fl((void*)loc,0x78)<.7f) return false;
    float x=sub_0753620(input,m_screenIndex),y=sub_0753650(input,m_screenIndex);
    float ax=fabsf(x),ay=fabsf(y),mag=sqrtf(x*x+y*y);
    bool active=x!=0||y!=0;
    if (x && (now()-int(word(this,0x85f8)))/300.f<.5f) word(this,0x85f8)=now();
    if (y || moving) {
        float step=dt()*(y?1:.25f);
        approach(fl(this,0x8438),1,step);
        approach(fl(this,0x8684),1,step);
        if (fl(this,0x8438)<.45f) fl(this,0x8438)=.45f;
    }
    spring(fl(this,0x870c),fl(this,0x8710),1,dt(),!g_15dee08[0x32]&&active?5:4);
    float pitch=y*fl(this,0x8260);
    bool update=ay>.3f || (ax<.3f && ay>ax) || mag<=.9f;
    if (moving && y==0 && field_8564<fl(this,0x8430)) {
        pitch=fl(this,0x8224);
        update=true;
    } else if (moving && y==0 && field_8564>fl(this,0x8434)) {
        pitch=-fl(this,0x822c);
        update=true;
    }
    if (update) field_8564=sub_0754610(&field_8440,field_8564,dt()*pitch*fl(this,0x82dc));
    if (ay>.8f) approach(fl(this,0x8560),1000,dt()*10);
    if (moving) approach(fl(this,0x8560),1000,dt()*3);
    float threshold=*(const float*)LookupPointer(0x86c52473);
    if (ax>threshold || ay>threshold) field_85c0=false;
    if (ax<.5f && mag<=.9f) fl(this,0x8568)=fl(this,0x8244);
    auto& ramp=fl(this,0x86a8);
    if (active) {
        flag(this,0x8620)=1;
        word(this,0x85f0)=now();
        if (now()-int(word(this,0x85f4))>int(fl(this,0x825c)*300) && fl(this,0x8258)>0)
            approach(ramp,1,dt()*fl(this,0x8258));
    } else {
        ramp=0;
        word(this,0x85f4)=now();
    }
    sub_0bca190(at<float*>(g_1a85e50,0x1110*m_screenIndex+0xd60),&ramp,100,this,1);
    bool horizontal=ax>.3f || (ay<.3f && ax>ay);
    if (!horizontal && !field_85c0 && mag>.9f) {
        V target=*wanted;
        vf_2d8(moving,loc,&target,dir,speed);
    } else if (!horizontal && field_85c0) {
        float a=angle(field_85d0.m,dir->m);
        if (a<(moving?15:1)*rad) field_85c0=false;
        else {
            float rate=spring(fl(this,0x8354),fl(this,0x8350),60,dt(),fl(this,0x8270));
            *dir=arc(this,dir->m,field_85d0.m,a,rate*fl(this,0x826c)/60);
        }
    } else {
        float maxRate=fl(this,0x8248);
        float rate=approach(fl(this,0x8568),maxRate,dt()*(maxRate-fl(this,0x8244))/fl(this,0x824c));
        if (flag(this,0x8250))
            x=spring(fl(this,0x8714),fl(this,0x8718),x,dt(),fl(this,0x8254));
        *dir=spin(Y(),-.5f*rad*fl(this,0x82d8)*x*dt()*rate,dir->m);
        spring(fl(this,0x8354),fl(this,0x8350),0,dt(),7);
    }
    return active || field_85c0;
}

#include "unk/gamelib-player.h"


// @func 0x002b1850
void CameraControlFollow::vf_328(void* input,V* pivot,const V* axis,const V*,bool adjusted,bool,
                                      void* loc,float* clearance,const V* forward)
{
    sub_0753620(input,m_screenIndex);
    sub_0753650(input,m_screenIndex);
    auto requested=vec(this,0x2b0);
    V hit,above,below,side,normal;
    V front=*forward;
    sub_02b0980(this,vec(this,0x2a0),requested,&hit,&above,&below,&side,&normal,clearance,&front);
    auto& old=vec(this,0x85a0);
    auto& last=vec(this,0x8570);
    auto oldOffset=old.m-last.m;
    auto& sliding=flag(this,0x86b0);
    bool tension=!sliding && vf_2d0();
    if (adjusted) word(this,0x8588)=now();
    if (GetPlayer(m_screenIndex)) {
        auto anim=sub_07dcc00((NdGameObject*)GetPlayer(m_screenIndex));
        if (sub_09cd890(sub_09fad80(anim))==0xf34acb0c)
            word(this,0x8624)=word(sub_0a74fc0(),0x10);
    }
    bool inhibit=flag(loc,0x50)&&fl(loc,0x78)<1;
    if (flag(this,0x86b1) && now()-int(word(this,0x85f0))>150) inhibit=true;
    int age=now()-word(this,0x8588);
    int sinceAnim=word(sub_0a74fc0(),0x10)-word(this,0x8624);
    V result=hit;
    bool useSide=false;
    if (g_15f5110[0x9d]&&!flag(loc,0x50)) result=requested;
    else if (age>=150 && !tension && (fl(loc,0x74)>.9f || !field_86f0) &&
             !inhibit && sinceAnim>=300) {
        float oldRadius=length3(old.m-pivot->m);
        float radius=length3(hit.m-pivot->m);
        if (oldRadius<=radius-.5f || length3(pivot->m-requested.m)<=radius ||
            radius<=length3(oldOffset)-.01f) {
            float sideDist=length3(side.m-pivot->m);
            float aboveDist=length3(above.m-pivot->m);
            float up=dot(normal.m,vf_290().m);
            if (!(aboveDist>sideDist && (up>.8f || up<-.8f))) {
                *clearance=1000;
                auto offset=(vec(this,0x280).m-hit.m)-(pivot->m-vec(this,0x240).m);
                auto h=UnkV_Dot3(offset,vf_290().m);
                auto next=unit(offset-h*vf_290().m,axis->m);
                if (dot(next,vec(this,0x85b0).m)<0) next=-next;
                vec(this,0x85b0)=next;
                result=side;
                useSide=true;
            }
        }
    }
    if (length3(hit.m-requested.m)>.1f) word(this,0x85f8)=now();
    sliding=useSide;
    last=*pivot;
    old=result;
    vec(this,0x8310)=result;
}
namespace {
inline Locator playerLocation(C* c,bool mode) {
    auto player=GetPlayer(c->m_screenIndex);
    if (player) return at<Unk_NdPlayerCollision>(player,0x1e30).sub_07fb320(mode);
    Locator result;
    result.m_pos=_mm_setzero_ps();
    result.m_rot=_mm_setr_ps(0,0,0,1);
    return result;
}
inline __m128 mulQuat(__m128 a,__m128 b) {
    auto v=a*UnkV_Splat3(b)+b*UnkV_Splat3(a)+cross(a,b);
    v[3]=a[3]*b[3]-dot(a,b);
    return v;
}
inline float minf(float a,float b) { return a<b?a:b; }
inline float maxf(float a,float b) { return a>b?a:b; }
}

// @func 0x002b29b0
Unk_CameraLocation CameraControlFollow::vf_1b8(const Unk_CameraLocation& loc)
{
    if (flag((void*)vf_340(),0x191)) {
        sub_0c84610(2);
        sub_0c84640("Follow cam settings: %s\n","");
    }
    if (!vf_310()) {
        if (!sub_0937210((Unk_CastJob*)&m_job300)) field_3d0=loc;
        Locator local=playerLocation(this,false);
        local.m_pos=local.m_pos.m+vec(this,0x3d0).m;
        local.m_rot=mulQuat(local.m_rot.m,vec(this,0x3e0).m);
        return Unk_CameraLocation(local);
    }
    auto input=(U8*)this+0x424;
    V pivot=vec(this,0x260),axis=vec(this,0x85b0),camera=vec(this,0x8310),forward=vec(this,0x220);
    vf_328(input,&pivot,&axis,&camera,flag(this,0x2e1),flag(this,0x2e0),&field_3d0,&fl(this,0x2d8),&forward);
    auto& flat=vec(this,0x210);
    flat=vec(this,0x260).m-vec(this,0x8310).m;
    auto h=UnkV_Dot3(flat.m,vf_290().m);
    flat=flat.m-h*vf_290().m;
    float ratio=length3(flat.m)/fl(this,0x2d4);
    if (ratio>.999f) ratio=1;
    auto& dir=vec(this,0x200);
    dir=unit(dir.m);
    vf_290();
    vf_290();
    V focus=vec(this,0x260);
    float limit=sat((1+fl(this,0x2d8))/fl(this,0x2d4));
    if (limit<.99f) word(this,0x85f8)=now();
    auto& scale=fl(this,0x8438);
    auto& current=vec(this,0x85b0);
    auto prev=vec(this,0x1d0).m;
    float rate=dt()>0 ? angle(prev,current.m)/rad/dt():0;
    if (rate>2 && dot(cross(prev,current.m),Y())<0) rate=-rate;
    fl(this,0x86ac)=rate;
    float goal=minf(1,ratio)*scale;
    float age=(now()-int(word(this,0x85f8)))/300.f;
    if (age>1) goal=minf(1,goal+dt()*.5f*sat((age-1)*2));
    goal=maxf(goal,.35f);
    if (flag(this,0x2e0) || fabsf(sub_0753620(input,m_screenIndex))>.2f)
        goal=minf(goal,minf(scale,scale*limit));
    scale=spring(fl(this,0x8684),fl(this,0x8688),goal,dt(),10);
    V pos=sub_02ae860(this);
    RECON_ASSERT(finite3(pos.m),"IsFinite(cameraPos)",followFile,"UpdateLocation",0x8df);
    float r=fl(this,0x8240);
    float strength=1-sat((length3(vec(this,0x260).m-pos.m)-r)/(1-r));
    float lean=1-.5f*sat((fabsf(dot(dir.m,vf_290().m))-.5f)*2);
    auto correction=vf_2c8(pos);
    pos=pos.m+correction.m;
    if (GetPlayer(m_screenIndex) && flag(this,0x8704))
        flag(this,0x8704)=int(word(g_156a480,0xa0)-word(GetPlayer(m_screenIndex),0x1360))<150;
    if (g_15ea780[m_screenIndex*0x50+0x38]) sub_029bf20();
    focus=focus.m+correction.m;
    RECON_ASSERT(finite3(pos.m),"IsFinite(cameraPos)",followFile,"UpdateLocation",0x8f6);
    float weight=sat(2*(fl(this,0x870c)-.5f));
    auto side=unit(cross(-current.m,Y()));
    float shift=vf_2c0()*strength*smooth(lean)*(word(this,0x862c)==1?-1:1);
    focus=focus.m+side*_mm_set1_ps(shift);
    vec(this,0x250)=pos;
    auto pose=sub_02b2210(this,pos,focus);
    auto& additive=at<Unk_Camera1f4>(this,0x8621);
    pose=additive.sub_0750310(m_screenIndex,pose,weight,true);
    float fov=additive.sub_0750650(m_screenIndex,field_8150.m_fov,weight);
    Unk_CameraLocation out(pose,focus,fov);
    out.Set30(focus);
    h=UnkV_Dot3(current.m,vf_290().m);
    current=unit(current.m-h*vf_290().m,Z());
    return out;
}

namespace {
inline __m128 horizontal(C* c,__m128 d) {
    auto h=UnkV_Dot3(d,c->vf_290().m);
    return unit(d-h*c->vf_290().m,Z());
}
inline float shiftFactor(C* c,float distance,float h) {
    float r=fl(c,0x8240);
    float t=1-sat((distance-r)/(1-r));
    return t*smooth(1-.5f*sat((fabsf(h)-.5f)*2));
}
}


// @func 0x002a87c0
void CameraControlFollow::CameraStartInternal(Process* target,StringId32,const Locator* loc,
                                                   bool useSettings,bool overrideDc,float pitch)
{
    flag(this,0x8620)=0;
    word(this,0x8624)=0;
    field_85ec=0;
    field_8628=false;
    if (GetPlayer(m_screenIndex))
        field_8628=sub_0472f90((U8*)GetPlayer(m_screenIndex)+0x2528);
    if (!target) return;
    field_8564=-1;
    word(this,0x862c)=0;
    field_8705=field_8706=false;
    word(this,0x86a4)=0;
    field_86f0=false;
    word(this,0x85f8)=word(this,0x8588)=0;
    flag(this,0x86b0)=0;
    memset((U8*)this+0x8708,0,20);
    field_d0.m_pRec=at<Unk_ProcessHandleRec*>(target,0x78);
    field_d0.m_id=word(target,0x8c);
    flag(this,0xe8)|=8;
    flag(this,0x8726)=vf_2d0();
    fl(this,0x8580)=sub_02a99c0();
    fl(this,0x8584)=0;
    auto dc=vf_2b0();
    word(this,0xe4)=overrideDc ? U32(overrideDc):dc;
    sub_0753e70(&field_8440,(U8*)this+0x81b0,(U8*)vf_340()+0x60);
    vf_2b8();
    fl(this,0x8430)=fl(this,0x8220);
    fl(this,0x8434)=fl(this,0x8228);
    fl(this,0x85e4)=fl(this,0x8268);
    field_85e8=fl(this,0x86a8)=0;
    if (GetPlayer(m_screenIndex))
        flag(this,0x8704)=int(word(g_156a480,0xa0)-word(GetPlayer(m_screenIndex),0x1360))<150;
    auto& frame=at<BoundFrame>(target,0xd0);
    at<Locator>(this,0x8640)=frame.GetLocatorWs();
    at<Locator>(this,0x8660)=frame.GetLocatorWs();
    if (pitch>=0) field_8564=pitch;
    field_835c=(sub_0649970()==3 && !sub_0a7f180((Process*)GetPlayer(m_screenIndex),0xa7eb9162))
        ?field_8150.field_180:field_8150.field_17c;
    fl(this,0x8438)=fl(this,0x8684)=fl(this,0x871c)=1;
    fl(this,0x8688)=fl(this,0x8720)=fl(this,0x8680)=0;
    field_82e0[7]=fl(this,0x828c);
    field_82e0[6]=fl(this,0x8290);
    field_82e0[8]=fl(this,0x8294);
    field_86d0=ObjectPoint(target,0x3a83fc57);
    field_86e0=frame.GetLocatorWs().m_pos;
    fl(this,0x8568)=fl(this,0x8244);
    word(this,0x85f0)=word(this,0x85f4)=0;
    vec(this,0x8690)=rotate(targetLoc(this).m_rot.m,Z());
    field_85c0=false;
    auto& axis=vec(this,0x85b0);
    auto& last=vec(this,0x8590);
    auto& pos=vec(this,0x8310);
    bool fromSettings=false;
    __m128 initial;
    if (loc) initial=unit(loc->m_pos.m-vf_2f8().m);
    else {
        if (!useSettings) fl(this,0x8234)=-1;
        fromSettings=fl(this,0x8234)>=0;
        if (fromSettings) {
            auto front=rotate(vec(this,0x8160).m,Z());
            initial=-spin(Y(),fl(this,0x8234)*rad*.5f,front);
        } else initial=-rotate(sub_074a020(m_screenIndex).m_rot.m,Z());
    }
    fl(this,0x8354)=fl(this,0x8350)=0;
    float height=dot(initial,vf_290().m);
    auto projected=initial-vf_290().m*_mm_set1_ps(height);
    last=vf_2f8();
    RECON_ASSERT(finite3(last.m),"IsFinite(m_lastTargetPos)",followFile,"CameraStartInternal",0x130);
    axis=unit(projected,Z());
    auto orientation=loc?loc->m_rot:sub_074a020(m_screenIndex).m_rot;
    if (fromSettings) {
        field_8564=sub_02a9a40(this,-initial);
        fl(this,0x8430)=minf(fl(this,0x8430),field_8564);
        fl(this,0x8434)=maxf(fl(this,0x8434),field_8564);
    }
    if (field_8564<0) field_8564=sub_02a9a40(this,rotate(orientation.m,Z()));
    vf_338();
    sub_02a9e80();
    fl(this,0x8560)=1000;
    vec(this,0x85a0)=_mm_set1_ps(100000);
    pos=curvePoint(this,vf_2f8(),axis,field_8564);
    auto start=vf_300();
    field_8440.sub_0754a00(field_8564);
    vf_290();
    pos=sub_02aa000(this,start,nullptr,pos);
    sub_074f560();
    vec(this,0x85a0)=pos;
    vec(this,0x8340)=point(pos.m);
    RECON_ASSERT(finite3(vec(this,0x8340).m),"IsFinite(m_smoothedCameraPos)",followFile,"CameraStartInternal",0x155);
    vec(this,0x8330)=_mm_setzero_ps();
    auto side=unit(cross(projected,vf_290().m));
    float t=shiftFactor(this,length3(last.m-pos.m),height);
    bool right=word(this,0x862c)==1;
    RECON_ASSERT(finite3(last.m),"IsFinite(m_lastTargetPos)",followFile,"CameraStartInternal",right?0x162:0x169);
    last=last.m+side*_mm_set1_ps((right?1:-1)*t*vf_2c0());
    RECON_ASSERT(finite3(last.m),"IsFinite(m_lastTargetPos)",followFile,"CameraStartInternal",right?0x164:0x16b);
    flag(this,0x85e0)=0;
    fl(this,0x86a0)=field_8564;
    vf_1d0();
    fl(this,0x86f8)=fl(this,0x86f4)=1;
    fl(this,0x86fc)=fl(this,0x8700)=0;
    RECON_ASSERT(fabsf(pos.m[0])<100000&&fabsf(pos.m[1])<100000&&fabsf(pos.m[2])<100000,
       "Abs((float)m_cameraPos.X()) < kHuge && Abs((float)m_cameraPos.Y()) < kHuge && Abs((float)m_cameraPos.Z()) < kHuge",
       followFile,"CameraStartInternal",0x17b);
}


// @func 0x002abbc0
void CameraControlFollow::MaintainTargetPoint(V target)
{
    field_8440.sub_0753eb0();
    vec(this,0x8610)=target;
    auto& pos=vec(this,0x8310);
    auto& axis=vec(this,0x85b0);
    auto& previous=vec(this,0x85a0);
    auto& last=vec(this,0x8590);
    auto& smoothed=vec(this,0x8340);
    auto prior=pos,priorAxis=axis;
    float pitch=field_8564;
    sub_074a020(m_screenIndex);
    auto base=vf_2f8();
    V cameraDir=unit(base.m-target.m,Z());
    axis=horizontal(this,cameraDir.m);
    field_8564=sub_02aa8f0(this,target,0);
    pos=curvePoint(this,vf_2f8(),axis,field_8564);
#define FOLLOW_CHECK(v,n,l) RECON_ASSERT(finite3((v).m),"IsFinite(" #n ")",followFile,"MaintainTargetPoint",l)
    FOLLOW_CHECK(pos,m_cameraPos,0x2e2);
    FOLLOW_CHECK(previous,m_lastCameraPos,0x2e3);
    fl(this,0x86f4)=fl(this,0x86f8)=1;
    auto center=base.m+sub_02ab180(this,cameraDir,true,-1).m;
    float distance=length3(pos.m-center);
    float shift=shiftFactor(this,distance,dot(cameraDir.m,vf_290().m))*vf_2c0();
    float radius=sqrtf(distance*distance+shift*shift);
    sub_0c84610(2);
    sub_0c84640("shiftDistance = %f\n",double(shift));
    float ratio=distance/radius;
    auto restore=[&]() {
        pos=prior;
        axis=priorAxis;
        field_8564=pitch;
    };
    if (ratio>1) { restore(); return; }
    float phi=asinf(ratio);
    RECON_ASSERT(phi==phi,"phi == phi",followFile,"MaintainTargetPoint",0x301);
    float s=sub_1085fb0(3.14159265f-phi,0,0)*shift/length3(target.m-center);
    if (s>1) { restore(); return; }
    float beta=asinf(s);
    RECON_ASSERT(beta==beta,"beta == beta",followFile,"MaintainTargetPoint",0x310);
    float theta=beta-phi+1.57079633f;
    auto spinAxis=unit(cross(cameraDir.m,Y()));
    FOLLOW_CHECK(cameraDir,cameraDir,0x317);
    cameraDir=spin(spinAxis,theta*.5f,cameraDir.m);
    FOLLOW_CHECK(cameraDir,cameraDir,0x319);
    RECON_ASSERT(theta==theta,"theta == theta",followFile,"MaintainTargetPoint",0x31b);
    auto saved=axis;
    axis=horizontal(this,cameraDir.m);
    field_8564=sub_02aa8f0(this,target,0);
    axis=saved;
    FOLLOW_CHECK(axis,m_lastCameraDir,0x324);
    sub_074a020(m_screenIndex);
    sub_02aba00(this,target);
    axis=cameraDir;
    FOLLOW_CHECK(pos,m_cameraPos,0x332);
    pos=curvePoint(this,vf_2f8(),axis,field_8564);
    FOLLOW_CHECK(pos,m_cameraPos,0x334);
    previous=pos;
    FOLLOW_CHECK(smoothed,m_smoothedCameraPos,0x339);
    smoothed=point(pos.m);
    FOLLOW_CHECK(smoothed,m_smoothedCameraPos,0x33b);
    FOLLOW_CHECK(last,m_lastTargetPos,0x33c);
    last=sub_0754c20(&field_8440,base,-cameraDir.m,vf_290(),field_8564);
    FOLLOW_CHECK(last,m_lastTargetPos,0x33e);
    flag(this,0x85e0)=1;
    auto start=vf_300();
    field_8440.sub_0754a00(field_8564);
    vf_290();
    pos=previous=sub_02aa000(this,start,nullptr,pos);
    FOLLOW_CHECK(pos,m_cameraPos,0x34b);
    FOLLOW_CHECK(previous,m_lastCameraPos,0x34c);
    FOLLOW_CHECK(cameraDir,cameraDir,0x34d);
#undef FOLLOW_CHECK
}

// Prepare [N IsFinite(m_smoothedCameraPos) assertion]. The incoming location also carries the screen input
// at +0x54. Only the live members through +0x7b are copied by this method.

// @func 0x002b37e0
void CameraControlFollow::vf_1a8(const Unk_CameraLocation& loc)
{
    memcpy((U8*)this+0x3d0,&loc,0x4d);
    memcpy((U8*)this+0x420,(const U8*)&loc+0x50,0x2c);
    auto rec=field_d0.m_pRec;
    if (!rec || !field_d0.m_id || !rec->m_pProcess || rec->m_pProcess->field_8c!=field_d0.m_id)
        return;
    sub_02aa320();
    field_8628=false;
    auto& pos=vec(this,0x8310);
    auto& smoothed=vec(this,0x8340);
    auto& last=vec(this,0x8590);
    auto& lastCamera=vec(this,0x85a0);
    auto& axis=vec(this,0x85b0);
#define CHECK_TARGET(l) RECON_ASSERT(finite3(last.m),"IsFinite(m_lastTargetPos)",followFile,"Prepare",l)
#define CHECK_CAMERA(l) RECON_ASSERT(finite3(smoothed.m),"IsFinite(m_smoothedCameraPos)",followFile,"Prepare",l)
    if (auto player=GetPlayer(m_screenIndex)) {
        field_8628=sub_0472f90((U8*)player+0x2528);
        auto correction=at<Unk_NdPlayerCollision>(player,0x1e30).sub_07fb320(false);
        auto& frame=at<Locator>(this,0x8640);
        if (sub_04a0870(player)) {
            correction.m_pos=_mm_setzero_ps();
            correction.m_rot=_mm_setr_ps(0,0,0,1);
        }
        auto origin=frame.m_pos.m+correction.m_pos.m;
        auto rot=mulQuat(correction.m_rot.m,frame.m_rot.m);
        auto inv=frame.m_rot.m*_mm_setr_ps(-1,-1,-1,1);
        auto turn=[&](__m128 v) { return rotate(rot,rotate(inv,v)); };
        auto move=[&](V& v) { v=origin+turn(v.m-frame.m_pos.m); };
        bool full=fl(g_15f5110,0x40)>10;
        V old=last;
        if (full) {
            move(pos);
            CHECK_CAMERA(0x947);
            move(smoothed);
            CHECK_CAMERA(0x949);
            move(lastCamera);
            axis=turn(axis.m);
            vec(this,0x8690)=turn(vec(this,0x8690).m);
        } else {
            CHECK_TARGET(0x95b);
        }
        move(vec(this,0x8570));
        move(field_86e0);
        move(field_86d0);
        CHECK_TARGET(full?0x953:0x963);
        move(last);
        CHECK_TARGET(full?0x955:0x965);
        move(vec(this,0x8600));
        move(vec(this,0x8610));
        if (!full) {
            auto shift=last.m-old.m;
            pos=pos.m+shift;
            CHECK_CAMERA(0x96a);
            smoothed=smoothed.m+_mm_blend_ps(shift,_mm_setzero_ps(),8);
            CHECK_CAMERA(0x96c);
            lastCamera=last.m+(lastCamera.m-old.m);
        }
        frame=at<BoundFrame>(player,0xd0).GetLocatorWs();
    }
    flag(this,0x8726)=vf_2d0();
    field_1d0=axis;
    vf_2b8();
    sub_02a9e80();
    auto& pivot=vec(this,0x260);
    pivot=vf_2f8();
    auto& motion=vec(this,0x1f0);
    vec(this,0x1e0)=motion=last.m-vf_2f0().m;
    auto h=UnkV_Dot3(motion.m,vf_290().m);
    motion=motion.m-h*vf_290().m;
    CHECK_TARGET(0x98b);
    last=vf_2f0();
    CHECK_TARGET(0x98d);
#undef CHECK_CAMERA
#undef CHECK_TARGET
    float distance=length3(motion.m);
    fl(this,0x2c8)=distance;
    motion=unit(motion.m,Z());
    motion=vf_308(motion);
    auto input=(U8*)this+0x424;
    bool moving=distance>dt()*.5f;
    flag(this,0x2e0)=moving;
    V reference=pivot,wanted=motion;
    bool adjusted=vf_318(&axis,input,&reference,moving,&wanted,&field_3d0,fl(this,0x444));
    flag(this,0x2e1)=adjusted;
    axis=horizontal(this,axis.m);
    auto offset=sub_02ab180(this,axis,true,field_8564);
    vec(this,0x240)=offset;
    if (fabsf(sub_0753620(input,m_screenIndex))<.7f)
        word(this,0x8708)=word(sub_0a74fc0(),0x10);
    if (now()-int(word(this,0x8708))<=119) fl(this,0x86ac)=0;
    auto curve=field_8440.sub_0754a00(field_8564);
    auto& end=vec(this,0x280);
    end=pivot.m+axis.m*UnkV_Splat0(curve.m)+vf_290().m*UnkV_Splat1(curve.m);
    pivot=pivot.m+offset.m;
    fl(this,0x2cc)=fl(this,0x8268);
    fl(this,0x2d0)=fl(this,0x8438);
    pos=pivot.m+(end.m-pivot.m)*_mm_set1_ps(fl(this,0x2d0));
    auto& flat=vec(this,0x210);
    vec(this,0x200)=flat=pivot.m-pos.m;
    h=UnkV_Dot3(flat.m,vf_290().m);
    flat=flat.m-h*vf_290().m;
    fl(this,0x2d4)=length3(flat.m);
    auto& forward=vec(this,0x220);
    forward=motion;
    if (!vf_2d0() || 2*dt()>distance) forward=_mm_setzero_ps();
    fl(this,0x2dc)=vf_2e0();
    vec(this,0x230)=rotate(targetLoc(this).m_rot.m,Z());
    V a=pivot,b=axis,camera=pos,d=forward;
    vf_320(input,&a,&b,&camera,adjusted,moving,&field_3d0,&fl(this,0x2d8),&d);
}
