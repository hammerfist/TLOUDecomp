// shared/src/gamelib/camera/camera-control.cpp (TU 739, 0x742660..0x743bde, 30 functions).
// Reconstruction by o55-gcam-1.  Path from the assert strings.
//
// CameraControl: abstract base Process of every camera (type record g_16377e0 "CameraControl",
// parent "Process", 0x10000; state "Active" g_16378f8, priority 6).  Each camera has a screen
// (m_screenIndex), a location (+0x140), a blend in/out (+0x128 / +0x1c4) and an optional
// target process (+0xd0).  The default configuration "kCameraNone" (g_16378d0) and its start
// info g_1637870 are built by the static initialiser.  Declarations: unk/camera.h.
//
// Names with image evidence: CameraControl, CameraControl::Active and their factories /
// destructors (DB, registration strings); Init (assert function name of vf_60);
// m_screenIndex, kNumScreens (assert text).
//
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/game-object.h"   // Unk_ProcessStateObj, sub_001b9a0, sub_0a802a0
#include "unk/level.h"         // EntitySpawner, entity property readers, sub_07a0730
#include "unk/msg.h"           // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/camera.h"

void* operator new(size_t size);
void  operator delete(void* p) noexcept;

static const char kCameraControlFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/camera/camera-control.cpp";

static const U32 kNumScreens = 2;   // [N] assert text; value from `cmp eax, 2`

class CameraControl::Active : public Unk_ProcessStateObj
{
public:
    virtual ~Active();
    virtual void Enter();
    virtual void Update();
    static Unk_ProcessStateObj* StateFactory(const Unk_StateRecord* pRecord, void* pMem);
};

// Clock the camera runs on (selected by flag bit 1). [V 0x742952, 0x743314, 0x7435ab]
static inline Clock* Unk_CameraClock(const CameraControl* self)
{
    Unk_1524a70_18* t = g_1524a70.field_18;
    return self->field_e8.b1 ? &t->field_1b0 : &t->field_90;
}

static inline float Unk_Clamp01(float t)
{
    t = t > 0.0f ? t : 0.0f;
    return t < 1.0f ? t : 1.0f;
}

// Blend curve: normalised sine between pi/16 and 7pi/16.  INFERRED: the final
// `v + (1 - v) * 0` is a lerp towards 1 by 0 kept from the original helper.
static inline float Unk_SinEase(float t)
{
    const float kLo = 0x1.921fb8p-3f;   // pi / 16
    const float kHi = 0x1.5fdbc0p+0f;   // 7 pi / 16
    t = Unk_Clamp01(t);
    float s0 = sinf(kLo);
    float s1 = sinf(kHi);
    float v = (sinf((1.0f - t) * kLo + t * kHi) - s0) / (s1 - s0);
    v = Unk_Clamp01(v);
    return v + (1.0f - v) * 0.0f;
}

// Spawner property readers: keep the current value when the key is absent.
static inline void Unk_ReadPropFloat(const Unk_EntityDbTable* pTable, StringId32 key, float* p)
{
    const Unk_EntityDbValue* v = sub_079ea80(pTable, key);
    *p = v ? sub_079ebe0(v, p) : *p;
}
static inline void Unk_ReadPropVec(const Unk_EntityDbTable* pTable, StringId32 key, Unk_Vec4* p)
{
    const Unk_EntityDbValue* v = sub_079ea80(pTable, key);
    *p = v ? sub_079ec10(v, p) : *p;
}

// @func 0x00742660 sym=_ZL25CameraControl_TypeFactoryPvS_
// Name: DB 'CameraControl::$TypeFactory' [string-evidence].  Abstract: returns NULL.
__attribute__((used)) static void* CameraControl_TypeFactory(void* a, void* pMem)
{
    (void)a;
    (void)pMem;
    return NULL;
}

// @func 0x00742670
// Name: DB 'CameraControl::Active::$StateFactory' [string-evidence].
Unk_ProcessStateObj* CameraControl::Active::StateFactory(const Unk_StateRecord* pRecord, void* pMem)
{
    (void)pMem;
    Active* s = new Active;
    s->m_pRecord = pRecord;
    return s;
}

// @func 0x007426a0
void CameraControl::vf_58()
{
    sub_0a802a0(this, &g_16378f8);
}

// INFERRED: atomic serial counter (xchg store in its constructor, lock xadd).
struct Unk_CameraSerial
{
    volatile I32 m_value;
    Unk_CameraSerial(I32 v) { __atomic_store_n(&m_value, v, __ATOMIC_SEQ_CST); }
};

// @func 0x007426b0
CameraControl::CameraControl()
    : field_e8(), field_110(), field_118(&g_16378d0), field_120(0), field_124(0), field_138(0),
      field_13c(0)
{
    static Unk_CameraSerial s_serial(0);   // g_1637920, guard g_1637930
    field_e8.m_all = 0;
    field_ec = __atomic_fetch_add(&s_serial.m_value, 1, __ATOMIC_SEQ_CST);
}

// @func 0x00742790 sym=_ZN13CameraControlD2Ev
// @func 0x007427b0 sym=_ZN13CameraControlD0Ev
CameraControl::~CameraControl()
{
    field_ec = 0;
}

// @func 0x007427f0
void CameraControl::vf_10(I64 delta, uintptr_t lo, uintptr_t hi)
{
    Process::vf_10(delta, lo, hi);
}

// @func 0x00742800
bool CameraControl::sub_0742800() const
{
    return field_e8.b1;
}

// @func 0x00742810
// Name: assert function 'Init' [string-evidence].
I32 CameraControl::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    field_e4 = 0;
    m_screenIndex = ((Unk_CameraSpawnInfo*)pInfo)->m_screenIndex;
    RECON_ASSERT(m_screenIndex < kNumScreens, "m_screenIndex < kNumScreens", kCameraControlFile, "Init", 0x49);

    field_118 = &g_16378d0;
    field_120 = 0;
    field_124 = 0;
    field_110.m_all = 0;
    field_130 = 0.0f;
    field_134 = 0.0f;
    field_13c = 0;
    const __m128 kMax = _mm_set1_ps(3.40282347e+38f);
    field_190 = kMax;
    field_1a0 = kMax;
    field_1b0 = kMax;
    field_140 = Unk_CameraLocation(g_172db10[m_screenIndex].m_loc);

    I32 result = Process::vf_60(pInfo);
    if (result <= 0) {
        m_flags |= 0x40000;
        Clock* pClock = Unk_CameraClock(this);
        field_138 = pClock->m_frame - (I32)(pClock->m_deltaTime * 300.0f);
        field_1c0 = 0.0f;
    }
    return result;
}

// @func 0x007429b0
// Overrides settings with the spawner's properties and locator.
void CameraControl::sub_07429b0(Unk_CameraSettings* pOut, const EntitySpawner* pSpawner)
{
    if (pSpawner == NULL)
        return;
    const Unk_EntityDbTable* pTable = pSpawner->m_pProps;
    if (pTable == NULL)
        return;
    Unk_ReadPropFloat(pTable, 0x6fbd6d25, &pOut->m_fov);
    // The two vector reads are written out here: each result temporary has
    // its own frame slot (-0x30, -0x40), which an inline helper would share.  [V]
    Unk_Vec4* p = &pOut->field_30;
    const Unk_EntityDbValue* v = sub_079ea80(pTable, 0xeffa69c5);
    *p = v ? sub_079ec10(v, p) : *p;
    p = &pOut->field_20;
    v = sub_079ea80(pTable, 0xc0eb4216);
    *p = v ? sub_079ec10(v, p) : *p;
    pOut->m_loc = sub_0795d20(pSpawner);
    Unk_ReadPropFloat(pTable, 0xe911398f, &pOut->field_4c);
    Unk_ReadPropFloat(pTable, 0x32b461db, &pOut->field_50);
}

// @func 0x00742b10
Unk_CameraBlend CameraControl::sub_0742b10(const Unk_CameraStartInfo& info)
{
    field_c8 = info.m_spawnerId;
    field_e8.b7 = 0;
    const Unk_CameraUpOverride* pUp = Unk_GetCameraUpOverride();
    field_f8 = pUp->m_blend;
    field_f4 = pUp->m_spawnerId;
    field_fc = pUp->m_useVector;
    field_100 = pUp->m_vector;
    Unk_CameraBlend blend;
    blend.m_time.m_value = 0x96;   // 0.5 s
    blend.m_curve = 2;
    return blend;
}

// @func 0x00742b70
bool CameraControl::vf_190(const Unk_CameraStartInfo& info)
{
    if (field_c8 != info.m_spawnerId)
        return false;
    if (!field_e8.b7) {
        Process* pWanted = Unk_ProcessFromHandle(info.m_hTarget.m_pRec, info.m_hTarget.m_id);
        Process* pMine = Unk_ProcessFromHandle(field_d0.m_pRec, field_d0.m_id);
        if (pWanted != pMine)
            return false;
    }
    if (info.field_18)
        return false;
    if (!vf_238())
        return true;
    const Unk_CameraUpOverride* pUp = Unk_GetCameraUpOverride();
    if (field_f4 != pUp->m_spawnerId)
        return false;
    return fabsf(field_f8 - pUp->m_blend) < 0.01f;
}

// Y axis of a rotation quaternion. [V 0x742d91]
static inline __m128 Unk_QuatAxisY(__m128 q)
{
    __m128 x = UnkV_Splat0(q);
    __m128 y = UnkV_Splat1(q);
    __m128 z = UnkV_Splat2(q);
    __m128 w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_sub_ps(_mm_mul_ps(x, y), _mm_mul_ps(w, z));
    __m128 b = _mm_add_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 c = _mm_sub_ps(_mm_setzero_ps(), _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq)));
    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, b), c);
    return _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

// Scalar reciprocal: vrcpps estimate and one Newton-Raphson step in scalar arithmetic. [V 0x742f80]
static inline float Unk_RecipScalar(float s)
{
    float r = _mm_cvtss_f32(_mm_rcp_ps(_mm_set1_ps(s)));
    return r + r * (0.0f - (r * s + -1.0f));
}

// @func 0x00742d10
// Up axis: world Y, turned towards the up axis of the override spawner by its blend factor
// (slerp), or the override vector.  [I] roles.
Unk_Vec4 CameraControl::vf_240(bool useVector)
{
    const __m128 kUnitY = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    Unk_Vec4 up(kUnitY);
    if (!vf_238())
        return up;
    StringId32 id = field_f4;
    if (id == 0)
        return up;
    EntitySpawner* pSpawner = sub_07a0730(g_1524a70.field_48, id);
    if (pSpawner != NULL) {
        BoundFrame frame = sub_0796fb0(pSpawner);
        Locator loc = frame.GetLocatorWs();
        __m128 dir = Unk_QuatAxisY(loc.m_rot.m);

        float f = field_f8;
        float t = f <= 1.0f ? (0.0f <= f ? f : 0.0f) : 1.0f;
        __m128 tv = _mm_set1_ps(t);
        __m128 dot = UnkV_Dot3(dir, kUnitY);
        dot = _mm_min_ps(_mm_max_ps(dot, _mm_set1_ps(-1.0f)), _mm_set1_ps(1.0f));
        float angle = acosf(_mm_cvtss_f32(dot));
        float s = sinf(angle);
        __m128 oneMinusT = _mm_sub_ps(_mm_set1_ps(1.0f), tv);
        if (s < 0x1p-126f) {
            __m128 v = _mm_add_ps(_mm_mul_ps(dir, tv), _mm_mul_ps(oneMinusT, kUnitY));
            up = UnkV_NormalizeOr(v, UnkV_Dot3(v, v), dir);
        } else {
            __m128 a = _mm_set1_ps(sinf(_mm_cvtss_f32(oneMinusT) * angle));
            __m128 b = _mm_set1_ps(sinf(angle * t));
            __m128 inv = _mm_set1_ps(Unk_RecipScalar(s));
            up = _mm_mul_ps(_mm_add_ps(_mm_mul_ps(a, kUnitY), _mm_mul_ps(b, dir)), inv);
        }
    }
    if (useVector && field_fc)
        up = field_100;
    return up;
}

// @func 0x00743010
void CameraControl::sub_0743010(const Unk_Vec4* pPos, Locator* pInverse, Locator* pOut)
{
    // Transform the negated position by the conjugate of the identity rotation.
    __m128 q = _mm_setr_ps(-0.0f,-0.0f,-0.0f,1.0f);
    __m128 n = _mm_setzero_ps() - pPos->m;
    __m128 t = _mm_permute_ps(n,9) * q - n * _mm_set1_ps(-0.0f);
    __m128 d = _mm_permute_ps(t,0x52) * q - _mm_permute_ps(t*q,9);
    __m128 offset = _mm_permute_ps(t+d,9);
    pInverse->m_pos = n + (offset+offset);
    pInverse->m_rot = q;

    __m128 axis = vf_240(false).m;
    __m128 up = _mm_setr_ps(0,1,0,0);
    float dot = _mm_cvtss_f32(UnkV_Dot3(axis,up));
    __m128 rot = _mm_setr_ps(0,0,0,1);
    if (dot < 0.999999f) {
        __m128 a = _mm_permute_ps(axis,9)*up - axis*_mm_setr_ps(1,0,0,0);
        __m128 cross = _mm_permute_ps(a,9);
        float len = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(cross,cross)));
        if (len > 1e-5f) {
            float w = 0.5f + dot*0.5f;
            float s = 0.5f - dot*0.5f;
            w = w <= 0 ? 0 : sqrtf(w);
            s = s <= 0 ? 0 : sqrtf(s);
            rot = _mm_blend_ps(cross*_mm_set1_ps(s/len), _mm_set1_ps(w),8);
        } else if (dot < 0) rot = up;
    }
    pOut->m_pos = *pPos;
    pOut->m_rot = rot;
}

// @func 0x007431f0
Unk_CameraLocation CameraControl::vf_198(const Unk_CameraLocation& loc)
{
    return loc;
}

// @func 0x00743230
bool CameraControl::vf_210()
{
    return field_e8.b3 && !field_e8.b6 && Unk_ProcessFromHandle(field_d0.m_pRec, field_d0.m_id) == NULL;
}

// @func 0x007432c0
// INFERRED: 0x90870002 is compared with Process+0x30 (id of the process name).
bool sub_07432c0(const Process* p)
{
    return p->field_30 == 0x90870002;
}

// @func 0x007432d0
I32 sub_07432d0(const CameraControl* a, const CameraControl* b)
{
    return a->field_120 - b->field_120;
}

// @func 0x007432e0
void CameraControl::vf_1c0()
{
    field_e8.b0 = 1;
}

// @func 0x007432f0
void CameraControl::vf_1c8(const Unk_ProcessFrames& time, I32 curve)
{
    field_1c4.m_time.m_value = time.m_value;
    field_1c4.m_curve = curve;
    field_e8.b4 = 1;
    if (time.m_value == 0) {
        field_13c = Unk_CameraClock(this)->m_frame;
        field_e8.b4 = 0;
        field_110.b0 = 1;
        field_130 = 0.0f;
    }
}

// @func 0x00743360
// Debug line.  INFERRED: the settings name is a string-id lookup compiled to "" in this build.
void CameraControl::vf_228()
{
    const char* pName = field_118->m_name;
    __m128 pos = field_140.m_loc.m_pos.m;
    __m128 rot = field_140.m_loc.m_rot.m;
    const char* pSettings = field_e4 != 0 ? "" : (field_c8 != 0 ? "" : "no settings");
    sub_0c84610(2);
    sub_0c84640(" -- %24.24s [%4u] (%1.2f, %1.2f, %8.8s) (% 7.1f, % 7.1f, % 7.1f : % 4.1f, % 4.1f, % 4.1f, "
                "% 4.1f) %4.1f %3.1f % 4.1f (%s)%s\n",
                pName, field_8c, (double)field_130, (double)field_134, sub_0746ed0(&field_128.m_curve),
                (double)pos[0], (double)pos[1], (double)pos[2], (double)rot[0], (double)rot[1],
                (double)rot[2], (double)rot[3], (double)field_140.GetFov(), (double)field_140.Get44(),
                (double)field_140.Get48(), pSettings, vf_180() ? " (photo)" : "");
}

// @func 0x00743570
void CameraControl::vf_230()
{
}

// @func 0x00743580
// INFERRED: name of field_c8 (lookup compiled to "" in this build), NULL when none.
const char* CameraControl::sub_0743580() const
{
    if (field_c8 == 0)
        return NULL;
    return "";
}

// @func 0x007435a0
// Advances the blend weight field_130 (blend in from field_138, or blend out until field_13c);
// field_134 = field_130 * scale.
void CameraControl::sub_07435a0(float scale)
{
    Clock* pClock = Unk_CameraClock(this);
    float ticks = (float)pClock->field_1c;
    I32 end = field_13c;
    const Unk_CameraBlend* pBlend;
    float elapsed;
    if (end != 0) {
        pBlend = &field_1c4;
        float d = (float)(end - pClock->m_frame) / 300.0f;
        elapsed = 0.0f > d ? 0.0f : d;
    } else {
        float d = (float)(pClock->m_frame - field_138) / 300.0f;
        pBlend = &field_128;
        elapsed = 0.0f > d ? 0.0f : d;
    }
    float duration = (float)pBlend->m_time.m_value / 300.0f;
    float blend;
    if (duration > 0.0f)
        blend = Unk_SinEase(elapsed / duration);
    else
        blend = field_110.b0 ? 0.0f : 1.0f;

    if (vf_248() >= 0.0f && field_13c == 0) {
        float dt = ticks / 300.0f;
        field_1c0 += vf_248() * dt / duration;
        blend = Unk_SinEase(field_1c0);
    }

    if (field_e8.b4) {
        field_13c = field_1c4.m_time.m_value + pClock->m_frame;
        field_e8.b4 = 0;
        field_110.b0 = 1;
    }
    const Unk_CameraBlend* pCurve = field_110.b0 ? &field_1c4 : &field_128;
    I32 curve = pCurve->m_curve;
    float weight;
    if ((curve == 2 && duration > 0.0f) || (duration > 0.0f && curve == 1)) {
        float b2 = blend * blend;
        weight = blend * b2 * g_153bdd8[0] + b2 * g_153bdd8[1] + blend * g_153bdd8[2] + g_153bdd8[3];
        field_130 = weight;
    } else if (duration > 0.0f && curve == 3) {
        float x = Unk_Clamp01((blend + -0.15f) / 0.85f);
        x = x + (1.0f - x) * 0.0f;
        float x2 = x * x;
        weight = x * x2 * g_153bdd8[0] + x2 * g_153bdd8[1] + x * g_153bdd8[2] + g_153bdd8[3];
        field_130 = weight;
    } else {
        bool full = blend > 0.0f;
        if (field_13c == 0)
            full = blend == 1.0f;
        weight = full ? 1.0f : 0.0f;
        field_130 = weight;
    }
    if (weight == 1.0f && field_128.m_curve == 1)
        field_128.m_curve = 2;
    field_134 = weight * scale;
}

// @func 0x007439c0
void CameraControl::vf_1e0(Process* pTarget)
{
    U32 id = 0;   // Q14: declared before pRec, matching the register order
    Unk_ProcessHandleRec* pRec = NULL;
    if (pTarget != NULL) {
        pRec = pTarget->m_pHandle;
        id = pTarget->field_8c;
    }
    field_d0.m_pRec = pRec;
    field_d0.m_id = id;
    Process* pPlayer = g_1524a70.field_00->vf_60(m_screenIndex);
    field_e8.b7 = pPlayer != pTarget;
}

// @func 0x00743a30 sym=_ZN13CameraControl6ActiveD2Ev
// @func 0x00743a40 sym=_ZN13CameraControl6ActiveD0Ev
CameraControl::Active::~Active()
{
}

// @func 0x00743a60
void CameraControl::Active::Enter()
{
}

// @func 0x00743a70
void CameraControl::Active::Update()
{
}

// ===========================================================================
// Static initialiser (0x743a80): type "CameraControl" (parent "Process", 0x10000), the
// default start info and configuration "kCameraNone", state "Active" (priority 6).
// ===========================================================================
static const char kCameraControlName[] = "CameraControl";

// @func 0x00743a80 sym=_GLOBAL__sub_I_camera_control.cpp
static void RegisterCameraControlType()
{
    StringId32 id = StringToStringId(kCameraControlName, true);
    sub_0beb8e0(&g_16377e0, (void*)kCameraControlName, id, CameraControl_TypeFactory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_16377e0, g_1520448);
}
static struct Unk_Init739a { Unk_Init739a() { RegisterCameraControlType(); } } s_init739a;

Unk_CameraStartInfo g_1637870;
Unk_CameraConfig    g_16378d0("kCameraNone", kCameraControlName, &g_1637870, 0x60, Unk_CameraKind(0, 0),
                              Unk_CameraPriority(2));

static void RegisterCameraControlStates()
{
    sub_001b9a0(&g_16378f8, kCameraControlName, "Active", CameraControl::Active::StateFactory,
                StringToStringId("Active", true), 6);
}
static struct Unk_Init739b { Unk_Init739b() { RegisterCameraControlStates(); } } s_init739b;
