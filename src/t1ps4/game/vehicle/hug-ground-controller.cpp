// t1ps4/src/game/vehicle/hug-ground-controller.cpp (TU 639, 0x65e660..0x6629ec, 39 functions;
// 31 reconstructed here).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/
// hug-ground-controller.cpp' (AddGroundHugger, SetUpCollCasts, HugGroundController, ...).
// Reconstruction by o55-gveh-1.
//
// What it is: HugGroundController (unk/game-vehicle.h), an abstract per-object controller that
// keeps a vehicle on the ground with ray casts from up to 8 wheels, its only implementation
// HugSolidGroundController (DC hug-ground info type kHugGroundTypeSolidGround = 0), and the
// registry HugGroundManager g_1601020 that owns one ray-cast job shared by every live controller:
// each frame (GameFramePostRenderUpdate -> sub_065e9c0) SetUpCollCasts asks every controller for
// its ray count (vf_28), opens the job for the total, lets each one fill its rays
// (PopulateRayCastJobNoLock, vf_30) at the object's locator and kicks the job.
//
// Not reconstructed (too large to reconstruct faithfully in this batch; claims released):
// InitWheels 0x65ef20, InitWheelTransforms 0x65f5e0, UpdateWheels 0x65fd40, sub_06602d0,
// HugGround 0x660ac0, CalcVehicleUpVector_2 0x661c40, CalcVehicleUpVector_4 0x662180,
// PopulateRayCastJobNoLock 0x662430.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/memory.h"         // Unk_SpinLockAcquire / Release, Thread::SleepMs
#include "unk/process.h"        // Process, Unk_ProcessFromHandle, Unk_BoxedValue, sub_0a71ca0, g_1520448
#include "unk/bound-frame.h"    // BoundFrame, Locator
#include "unk/game-object.h"    // NdLocatableObject, cast-job helpers, particle manager
#include "unk/ndphys.h"         // sub_0935c70, sub_0935e50
#include "unk/state-script.h"   // Unk_ScriptPointer, sub_002e8f0, Unk_ScriptPointerGet
#include "unk/ndlib-io.h"       // sub_00fad40
#include "unk/script.h"         // LookupPointer
#include "unk/startup.h"        // g_1524a70
#include "unk/game-vehicle.h"

void* operator new(size_t size);

#define HUG_GROUND_CONTROLLER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/hug-ground-controller.cpp"

// DC hug-ground info record: only m_type (+0x00) is read here [N assert text].
struct Unk_HugGroundInfo
{
    I32 m_type;   // 0 = DC::kHugGroundTypeSolidGround [N] (value [V])
};

// @func 0x0065e660 sym=_ZN16HugGroundManagerD2Ev
HugGroundManager::~HugGroundManager()
{
    sub_0927c10((Unk_CastJob*)m_job);
}

// @func 0x0065e670 sym=_ZN16HugGroundManagerC2Ev
HugGroundManager::HugGroundManager()
{
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);   // xchg [this], 0
    m_lock.field_10 = 0;
    sub_0935bc0((Unk_CastJob*)m_job);
    m_numGroundHuggers = 0;
}

// @func 0x0065e6b0
void HugGroundManager::AddGroundHugger(HugGroundController* pHGC)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    RECON_ASSERT(pHGC, "pHGC", HUG_GROUND_CONTROLLER_FILE, "AddGroundHugger", 0x3d);
    RECON_ASSERT(m_numGroundHuggers < kMaxGroundHuggers, "m_numGroundHuggers < kMaxGroundHuggers",
                 HUG_GROUND_CONTROLLER_FILE, "AddGroundHugger", 0x3e);
    m_huggers[m_numGroundHuggers++] = pHGC;
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x0065e7a0
// Swap-removes the entry with the last one.
void HugGroundManager::RemoveGroundHugger(HugGroundController* pHGC)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    RECON_ASSERT(pHGC, "pHGC", HUG_GROUND_CONTROLLER_FILE, "RemoveGroundHugger", 0x47);
    const I64 n = m_numGroundHuggers;
    for (I64 i = 0; i < n; ++i) {
        if (m_huggers[i] == pHGC) {
            m_numGroundHuggers = (I32)n - 1;
            m_huggers[i] = m_huggers[n - 1];
            Unk_SpinLockRelease(&m_lock.m_word);
            return;
        }
    }
    RECON_ASSERTF(false, "0", HUG_GROUND_CONTROLLER_FILE, "RemoveGroundHugger", 0x52,
                  "HugGroundManager: Can't find HugGroundController to remove");
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x0065e8d0
// Relocates the entry that points at pHGC when it lies in [lo, hi).
void HugGroundManager::sub_065e8d0(HugGroundController* pHGC, I64 delta, uintptr_t lo, uintptr_t hi)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    for (I64 i = 0; i < m_numGroundHuggers; ++i) {
        if (m_huggers[i] == pHGC) {
            char* q = (char*)m_huggers[i];
            if (q < (char*)hi && q >= (char*)lo && q)
                m_huggers[i] = (HugGroundController*)(q + delta);
        }
    }
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x0065e9b0
Unk_CastJob* HugGroundManager::sub_065e9b0()
{
    return (Unk_CastJob*)m_job;
}

// @func 0x0065e9c0
// Called by GameFramePostRenderUpdate.  The float at g_1524a70.field_18 + 0x60 is not declared in
// Unk_1524a70_18 (process.h); read by offset [V], role (frame delta) [I].
void HugGroundManager::sub_065e9c0()
{
    if (*(const float*)((const U8*)g_1524a70.field_18 + 0x60) != 0.0f)
        SetUpCollCasts();
}

// @func 0x0065e9f0
void HugGroundManager::SetUpCollCasts()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    Unk_CastJob* pJob = (Unk_CastJob*)m_job;
    if (sub_0935fa0(pJob))
        sub_0935fc0(pJob);
    const I32 n = m_numGroundHuggers;
    if (n != 0) {
        I32 rayCastCount = 0;
        for (I32 i = 0; i < n; ++i)
            rayCastCount += m_huggers[i]->vf_28();
        bool opened = false;
        if (rayCastCount != 0) {
            sub_0935c70(pJob, rayCastCount, 1, 0, 0x12, 0, 0);
            opened = true;
        }
        I32 rayIndex = 0;
        for (I32 i = 0; i < n; ++i) {
            HugGroundController* pHGC = m_huggers[i];
            pHGC->PopulateRayCastJobNoLock(
                &rayIndex, ((NdLocatableObject*)pHGC->sub_065ec60())->m_boundFrame.GetLocatorWs());
        }
        RECON_ASSERT(rayIndex == rayCastCount, "rayIndex == rayCastCount", HUG_GROUND_CONTROLLER_FILE,
                     "SetUpCollCasts", 0x8f);
        if (opened)
            sub_0935e50(pJob, "", 0, "", 0);
    }
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x0065ec60
Process* HugGroundController::sub_065ec60()
{
    return Unk_ProcessFromHandle(field_08, field_10);
}

// @func 0x0065ece0 sym=_ZN19HugGroundControllerC2EP12NdGameObjectj
HugGroundController::HugGroundController(NdGameObject* pObject, StringId32 hugGroundInfoId)
    : field_08(NULL), field_10(0)
{
    m_pHugGroundInfo.m_ptr = NULL;
    m_pHugGroundInfo.m_loadCount = -1;
    m_pHugGroundInfo.m_id = hugGroundInfoId;
    m_pHugGroundInfo.m_pInfo = NULL;
    sub_002e8f0(&m_pHugGroundInfo);
    field_75e = 0;
    RECON_ASSERT(pObject, "pObject", HUG_GROUND_CONTROLLER_FILE, "HugGroundController", 0x9e);
    RECON_ASSERTF(Unk_ScriptPointerGet(&m_pHugGroundInfo) != NULL, "m_pHugGroundInfo.Valid()",
                  HUG_GROUND_CONTROLLER_FILE, "HugGroundController", 0x9f,
                  "HugSolidGroundController: Invalid ground hug info for object '%s'", pObject->vf_30());
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pObject) {
        pRec = pObject->m_pHandle;
        id = pObject->field_8c;
    }
    field_08 = pRec;
    field_10 = id;
    field_734 = 0;
    field_730 = 0;
    field_738 = 0;
    field_740 = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    field_750 = 2;
    field_75c = 1;
    field_75d = 0;
    InitWheels();
}

// @func 0x0065f5c0
float HugGroundController::sub_065f5c0() const
{
    return field_754;
}

// @func 0x0065f5d0
float HugGroundController::sub_065f5d0() const
{
    return field_758;
}

// @func 0x00660120
HugGroundController* CreateHugGroundController(NdGameObject* pObject, StringId32 hugGroundInfoId)
{
    RECON_ASSERT(pObject, "pObject", HUG_GROUND_CONTROLLER_FILE, "CreateHugGroundController", 0x197);
    HugGroundController* pHGC = NULL;
    const Unk_HugGroundInfo* pInfo = (const Unk_HugGroundInfo*)LookupPointer(hugGroundInfoId);
    switch (pInfo->m_type) {
    case 0:   // DC::kHugGroundTypeSolidGround
        pHGC = new HugSolidGroundController(pObject, hugGroundInfoId);
        break;
    }
    RECON_ASSERTF(pHGC, "pHGC", HUG_GROUND_CONTROLLER_FILE, "CreateHugGroundController", 0x19f,
                  "HugSolidGroundController: Invalid ground hug info for object '%s'", pObject->vf_30());
    return pHGC;
}

// @func 0x00660730
// Sends event 0x80d9115e (no parameters) to the object and returns the reply as a float, 0 when
// there is no reply.  Role UNRESOLVED.
float HugGroundController::sub_0660730()
{
    Process* pObject = sub_065ec60();
    Unk_ProcessHandleRec* pRec = NULL;
    U32 id = 0;
    if (pObject) {
        pRec = pObject->m_pHandle;
        id = pObject->field_8c;
    }
    Unk_BoxedValue ret, p0, p1, p2, p3;
    p0.m_value = 0; p0.m_type = 0;
    p1.m_value = 0; p1.m_type = 0;
    p2.m_value = 0; p2.m_type = 0;
    p3.m_value = 0; p3.m_type = 0;
    sub_0a71ca0(&ret, NULL, 0, 0x80d9115e, pRec, id, &p0, &p1, &p2, &p3);
    if (ret.m_type != 0)
        return *(const float*)&ret.m_value;
    return 0.0f;
}

// @func 0x00660860 sym=_ZN24HugSolidGroundControllerC2EP12NdGameObjectj
HugSolidGroundController::HugSolidGroundController(NdGameObject* pObject, StringId32 hugGroundInfoId)
    : HugGroundController(pObject, hugGroundInfoId), field_770(_mm_setzero_ps()), field_780(0)
{
    RECON_ASSERT(((const Unk_HugGroundInfo*)sub_00fad40(&m_pHugGroundInfo))->m_type == 0,
                 "m_pHugGroundInfo->m_type == DC::kHugGroundTypeSolidGround", HUG_GROUND_CONTROLLER_FILE,
                 "HugSolidGroundController", 0x211);
    field_760 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    field_7a0 = 0;
    field_790 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    field_7c0 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    field_7b0 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    field_7a4 = 0;
    g_1601020.AddGroundHugger(this);
}

// @func 0x00660930
void HugSolidGroundController::vf_00(I64 delta, uintptr_t lo, uintptr_t hi)
{
    g_1601020.sub_065e8d0(this, delta, lo, hi);
}

// @func 0x00660a10
// Kills the wheels' particles and unregisters.
void HugSolidGroundController::vf_08()
{
    for (U32 i = 0; i < field_738; ++i) {
        Unk_ParticleRef& ref = field_30[i].field_c0;
        if (ref.m_p && ref.m_gen) {
            sub_08ce0a0(g_16970f0, &ref, false);
            ref.m_p = NULL;
            ref.m_gen = 0;
        }
    }
    g_1601020.RemoveGroundHugger(this);
}

// @func 0x00661c20
void HugSolidGroundController::sub_0661c20(Unk_Vec4* pUp, Unk_Vec4* pPos, const Point* pPoints,
                                           const Unk_Vec4* pDefaultUp)
{
    *pUp = *pDefaultUp;
    *pPos = pPoints[0].m_pos;
}

// @func 0x006620a0
// Up vector: normal of the triangle of points i0, i1, i2 turned upwards (y >= 0), normalised,
// pDefaultUp when degenerate; position: point i0.
void HugSolidGroundController::sub_06620a0(Unk_Vec4* pUp, Unk_Vec4* pPos, const Point* pPoints,
                                           const Unk_Vec4* pDefaultUp, U32 i0, U32 i1, U32 i2)
{
    const __m128 p1 = pPoints[i1].m_pos.m;
    const __m128 p0 = pPoints[i0].m_pos.m;
    const __m128 d1 = _mm_sub_ps(p1, p0);
    const __m128 d2 = _mm_sub_ps(pPoints[i2].m_pos.m, p0);
    __m128 n = _mm_sub_ps(_mm_mul_ps(d1, _mm_permute_ps(d2, 9)), _mm_mul_ps(_mm_permute_ps(d1, 9), d2));
    n = _mm_permute_ps(n, 9);
    if (0.0f > _mm_cvtss_f32(_mm_permute_ps(n, 0x55)))
        n = _mm_sub_ps(_mm_setzero_ps(), n);
    *pUp = UnkV_NormalizeOr(n, UnkV_Dot3(n, n), pDefaultUp->m);
    *pPos = p0;
}

// @func 0x006623e0
// Ray count: one per wheel, none when debug flag g_1601010 or field_75d is set or a wheel has a
// negative field_90.
U32 HugSolidGroundController::vf_28()
{
    if (g_1601010 || field_75d)
        return 0;
    const U32 n = field_738;
    for (U32 i = 0; i < n; ++i) {
        field_30[i].field_d5 = 0;
        if (field_30[i].field_90 < 0)
            return 0;
    }
    return n;
}

// @func 0x00662900
bool HugGroundController::HugGround(U64, U64)
{
    return false;
}

// @func 0x00662910
U32 HugGroundController::vf_20()
{
    return 0;
}

// @func 0x00662920
U32 HugGroundController::vf_28()
{
    return 0;
}

// @func 0x00662930
void HugGroundController::PopulateRayCastJobNoLock(I32*, Locator)
{
}

// @func 0x00662940
Unk_Vec4 HugGroundController::vf_38()
{
    return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00662950
Unk_Vec4 HugGroundController::vf_40()
{
    return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x00662960
void HugGroundController::vf_48(bool b)
{
    field_75c = b;
}

// @func 0x00662970
U32 HugSolidGroundController::vf_20()
{
    return field_7a4;
}

// @func 0x00662980
Unk_Vec4 HugSolidGroundController::vf_38()
{
    return field_7b0;
}

// @func 0x00662990
Unk_Vec4 HugSolidGroundController::vf_40()
{
    return field_7c0;
}

// @func 0x006629a0 sym=_GLOBAL__sub_I_hug_ground_controller.cpp
// (static initialiser: constructs g_1601020 and registers its destructor with __cxa_atexit.)
HugGroundManager g_1601020;
