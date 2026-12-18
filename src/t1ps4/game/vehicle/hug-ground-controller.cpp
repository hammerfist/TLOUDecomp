// t1ps4/src/game/vehicle/hug-ground-controller.cpp (TU 639, 0x65e660..0x6629ec, 39 functions;
// 39 reconstructed here).
// Path: assert file string 'c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/vehicle/
// hug-ground-controller.cpp' (AddGroundHugger, SetUpCollCasts, HugGroundController, ...).
// Reconstruction by o55-gveh-1 and gplead.
//
// What it is: HugGroundController (unk/game-vehicle.h), an abstract per-object controller that
// keeps a vehicle on the ground with ray casts from up to 8 wheels, its only implementation
// HugSolidGroundController (DC hug-ground info type kHugGroundTypeSolidGround = 0), and the
// registry HugGroundManager g_1601020 that owns one ray-cast job shared by every live controller:
// each frame (GameFramePostRenderUpdate -> sub_065e9c0) SetUpCollCasts asks every controller for
// its ray count (vf_28), opens the job for the total, lets each one fill its rays
// (PopulateRayCastJobNoLock, vf_30) at the object's locator and kicks the job.
//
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

// DC hug-ground info record: m_type (+0x00), additional fields accessed by offset [N assert text].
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
    // Q14: Validate the handle record before fetching the process ID.
    if (!field_08)
        return NULL;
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
    // Q14: allocate the return box before four distinct invalid arguments.
    Unk_BoxedValue ret, param0, param1, param2, param3;
    param0.m_type = 0;
    param0.m_value = 0;
    param1.m_type = 0;
    param1.m_value = 0;
    param2.m_type = 0;
    param2.m_value = 0;
    param3.m_type = 0;
    param3.m_value = 0;
    sub_0a71ca0(&ret, NULL, 0, 0x80d9115e, pRec, id,
                &param0, &param1, &param2, &param3);
    // Q14: decode a float only for a valid reply and return zero otherwise.
    return ret.m_type != 0 ? *(const float*)&ret.m_value : 0.0f;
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

#include "unk/vehicle-probes.h"
#include <stdio.h>
using namespace Unk_Vehicle;
extern U8 g_1601011,g_1601013,g_1601016;
extern const char* g_1519620[0x49];
Unk_Vec4 sub_0c6e230(const Unk_Vec4&,const Unk_Vec4&,bool);
static __m128 hAxis(int i) {
    auto x=_mm_setzero_ps();
    x[i]=1;
    return x;
}
static __m128 hCross(__m128 a,__m128 b) {
    return _mm_blend_ps(cycle(a*cycle(b)-b*cycle(a)),_mm_setzero_ps(),8);
}
static float hDot(__m128 a,__m128 b) { return _mm_cvtss_f32(UnkV_Dot3(a,b)); }
static __m128 hUnit(__m128 v,__m128 fallback) { return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),fallback); }
static void hMatrix(Unk_Mat44& m,__m128 q,__m128 p) {
    for (int j=0;j<3;j++) m.row[j].m=_mm_blend_ps(UnkQ_Rotate(q,hAxis(j)),_mm_setzero_ps(),8);
    m.row[3].m=_mm_blend_ps(p,hAxis(3),8);
}
static void hWheel(Unk_HugGroundWheel& wheel,Unk_AnimDataSub28* cache,const Locator* origin)
{
    at<float>(&wheel,0x98)=0;
    auto& local=at<Unk_Mat44>(&wheel,0x10);
    auto& inverse=at<Unk_Mat44>(&wheel,0x50);
    if (wheel.field_90<0) {
        for (int j=0;j<4;j++) local.row[j]=inverse.row[j]=hAxis(j);
    } else if (!origin) {
        sub_09f6e60(cache,&inverse,wheel.field_90);
        auto rows=inverse.row;
        auto a=hCross(rows[1].m,rows[2].m);
        auto b=hCross(rows[2].m,rows[0].m);
        auto c=hCross(rows[0].m,rows[1].m);
        auto det=_mm_set1_ps(hDot(a,rows[0].m));
        auto t=rows[3].m;
        for (int j=0;j<3;j++) local.row[j].m=_mm_setr_ps(a[j],b[j],c[j],0)/det;
        local.row[3].m=hAxis(3)-UnkV_Splat0(t)*local.row[0].m-UnkV_Splat1(t)*local.row[1].m-UnkV_Splat2(t)*local.row[2].m;
    } else {
        auto abs=sub_09f6a80(cache,(U32)wheel.field_90);
        auto p=UnkQ_InvRotate(origin->m_rot.m,abs[0].m-origin->m_pos.m);
        auto q=UnkQ_Mul(UnkQ_Conj(origin->m_rot.m),abs[1].m);
        hMatrix(local,q,p);
        hMatrix(inverse,UnkQ_Conj(q),UnkQ_InvRotate(q,-p));
    }
}
void InitWheelTransforms(HugGroundController*,bool);
#define HG_ASSERT(c,s,f,n) RECON_ASSERT(c,s,HUG_GROUND_CONTROLLER_FILE,f,n)

// @func 0x0065ef20
void HugGroundController::InitWheels()
{
    auto go=(NdGameObject*)sub_065ec60();
    HG_ASSERT(go,"pGo","InitWheels",0xf9);
    auto dc=[this]() { return Unk_ScriptPointerGet(&m_pHugGroundInfo); };
    if (!at<U32>(dc(),8)) { field_730=0; return; }
    field_730=at<U32>(dc(),8);
    HG_ASSERT(field_730<=8,"m_numWheels <= kMaxNumWheels","InitWheels",0x102);
    field_738=field_730<4 ? field_730 : 4;
    HG_ASSERT(sub_07dcc00(go),"pGo->GetAnimControl()","InitWheels",0x106);
    auto ac=sub_07dcc00(go);
    auto data=at<Unk_AnimData*>(ac,0x18);
    for (U32 i=0;i<field_730;i++) {
        auto& w=field_30[i];
        at<U32>(&w,0)=i;
        auto spec=[&]() { return at<U8*>(dc(),0x10)+24*i; };
        U32 joint=at<U32>(spec(),8);
        HG_ASSERT(joint,"jointName != INVALID_STRING_ID","InitWheels",0x10f);
        w.field_90=data->FindJointIndex(joint);
        auto def=spec();
        if (w.field_90<0) {
            sub_0776d40(&g_1642b90,"Can't find wheel '%s' for vehicle '%s'\n",at<char*>(def,0),go->vf_30());
            continue;
        }
        at<float>(&w,0x94)=at<float>(def,0x10);
        w.field_d5=0;
        w.field_c0.m_p=nullptr;
        w.field_c0.m_gen=0;
        at<U8>(&w,0xd6)=0;
        at<U32>(&w,0xd8)=0;
    }
    U32 axis=at<U32>(dc(),0x20);
    field_740=hAxis(axis==0xc27dede8 ? 1 : axis==0xcf3ecb31 ? 2 : 0);
    HG_ASSERT(sub_09f88d0(ac),"animControl.GetJointCache()","InitWheels",0x127);
    auto cache=(Unk_AnimDataSub28*)sub_09f88d0(ac);
    HG_ASSERT(field_730<=8,"m_numWheels <= kMaxNumWheels","InitWheels",0x12a);
    for (U32 i=0;i<field_730;i++) hWheel(field_30[i],cache,nullptr);
    at<float>(this,0x734)=at<float>(this,0x74);
    InitWheelTransforms(this,true);
}

// @func 0x0065f5e0
void InitWheelTransforms(HugGroundController* h,bool bindPose)
{
    auto owner=[h]() { return (NdGameObject*)h->sub_065ec60(); };
    HG_ASSERT(sub_07dcc00(owner()),"GetGameObject()->GetAnimControl()","InitWheelTransforms",0xc1);
    auto ac=sub_07dcc00(owner());
    HG_ASSERT(sub_09f88d0(ac),"animControl.GetJointCache()","InitWheelTransforms",0xc3);
    auto cache=(Unk_AnimDataSub28*)sub_09f88d0(ac);
    auto origin=owner()->m_boundFrame.GetLocatorWs();
    HG_ASSERT(h->field_730<=8,"m_numWheels <= kMaxNumWheels","InitWheelTransforms",0xc8);
    for (U32 i=0;i<h->field_730;i++) hWheel(h->field_30[i],cache,bindPose ? nullptr : &origin);
    at<float>(h,0x734)=at<float>(h,0x74);
    h->field_754=h->field_730>1 ? at<float>(h,0x78) : 0;
    h->field_758=h->field_730>1 ? at<float>(h,0x158) : 0;
}

// @func 0x0065fd40
void HugGroundController::UpdateWheels()
{
    auto go=(NdGameObject*)sub_065ec60();
    if (field_750<=0) field_750=0;
    else if (!--field_750) InitWheelTransforms(this,false);
    auto ac=sub_07dcc00(go);
    if (!ac || g_1601016) return;
    auto cache=(Unk_AnimDataSub28*)sub_09f88d0(ac);
    float radius=at<float>(this,0x734);
    if (!cache || !radius) return;
    auto dir=forward(go->m_boundFrame.GetLocatorWs().m_rot.m);
    float amount=hDot(dir,at<Unk_Vec4>(go,0x230).m)*sub_08e41b0()/radius;
    amount=amount>1.5f ? 1.5f : amount<-1.5f ? -1.5f : amount;
    for (U32 i=0;i<field_730;i++) {
        auto& w=field_30[i];
        float ratio=at<float>(&w,0x94);
        if (w.field_90<0 || !ratio) continue;
        float& angle=at<float>(&w,0x98);
        angle=fmodf(angle+ratio*amount,6.283185307f);
        if (angle<0) angle+=6.283185307f;
        auto q=field_740.m*_mm_set1_ps(sinf(angle*0.5f));
        q[3]=cosf(angle*0.5f);
        auto x=*sub_09f6c50(cache,w.field_90);
        x.m_rot.m=q*UnkV_RsqrtNR(UnkV_Dot4(q,q));
        sub_09f7160(cache,w.field_90,&x);
    }
}

// @func 0x00662430
void HugSolidGroundController::PopulateRayCastJobNoLock(I32* index,Locator loc)
{
    if (!vf_28()) return;
    auto q=loc.m_rot.m;
    loc.m_pos.m+=forward(q)*_mm_set1_ps(sub_0660730()*at<float>(g_156a480,0xc));
    HG_ASSERT(index,"pRayIndex != NULL","PopulateRayCastJobNoLock",0x433);
    I32 first=*index;
    auto up=UnkQ_Rotate(q,hAxis(1));
    field_760.m=field_75e ? -hAxis(1) : -hUnit(up,hAxis(1));
    auto casts=g_1601020.sub_065e9b0();
    int next=first;
    for (U32 i=0;i<field_738;i++,next++) {
        auto& wheel=field_30[i];
        if (wheel.field_90<0) return;
        auto pos=point(loc,at<Unk_Vec4>(&wheel,0x40).m).m;
        pos[3]=1;
        if (field_75e) pos-=forward(q)*_mm_set1_ps(forward(q)[1]);
        auto dc=[this](int n) { return _mm_set1_ps(at<float>(Unk_ScriptPointerGet(&m_pHugGroundInfo),n)); };
        Unk_Vec4 from=pos-field_760.m*dc(0x28);
        Unk_Vec4 to=pos+field_760.m*dc(0x2c);
        sub_0935fd0(casts,next,&from,&to);
        Unk_ProcessHandle ignore={};
        sub_0936310(casts,next,6,0,&ignore);
        at<int>(&wheel,0x9c)=next;
    }
    HG_ASSERT(next-*index==(I32)field_738,"rayIndex - *pRayIndex == m_numGroundHugWheels","PopulateRayCastJobNoLock",0x474);
    *index=next;
    field_7a0=1;
}


// @func 0x006602d0
void sub_06602d0(Unk_HugGroundWheel* w,HugGroundController* h,void* dc)
{
    if (!dc) return;
    auto& ref=w->field_c0;
    auto valid=[&]() { return ref.m_p && ref.m_gen && *(U32**)ref.m_p && **(U32**)ref.m_p==ref.m_gen; };
    if (!w->field_d5 || g_1601011 || !(h->sub_0660730()>3)) {
        if (valid()) {
            sub_08ce0a0(g_16970f0,&ref,true);
            ref.m_p=nullptr;
            ref.m_gen=0;
        }
        return;
    }
    sub_08e41b0();
    U32 i=at<U32>(w,0);
    auto go=(NdGameObject*)h->sub_065ec60();
    Locator loc;
    loc.m_pos=at<Unk_Vec4>(w,0xa0);
    Unk_Vec4 dir=forward(go->m_boundFrame.GetLocatorWs().m_rot.m);
    loc.m_rot=sub_0c6e230(dir,at<Unk_Vec4>(w,0xb0),false);
    auto surface=[&]() {
        U8 type=at<U8>(w,0xd8);
        return type<0x49 ? g_1519620[type] : "invalid-data";
    };
    U32 effect=0;
    if (auto table=at<void*>(dc,0x20)) {
        auto rows=at<U32*>(table,8);
        for (I32 j=0;j<at<I32>(table,0);j++) {
            if (rows[5*j]!=StringToStringId(surface(),true)) continue;
            effect=rows[5*j+1+(i>1 ? 2 : 0)+(i!=0 && i!=3)];
            break;
        }
    }
    if (g_1601013) {
        char buf[128];
        snprintf(buf,sizeof(buf),"Pat: %s\nParticle: %s",surface(),effect ? "" : "-");
    }
    auto& current=at<U32>(w,0xd0);
    if (valid() && (!effect || current!=effect)) sub_08ce0a0(g_16970f0,&ref,true);
    if (!effect) return;
    BoundFrame world(loc,go->sub_07cdf80());
    if (valid()) sub_08cf1b0(g_16970f0,&ref,&world);
    else {
        ref=sub_08cffe0(g_16970f0,&world,effect,nullptr,0,HUG_GROUND_CONTROLLER_FILE,0x1e3);
        current=effect;
        at<U8>(w,0xd6)=0;
        if (!ref.m_p || !ref.m_gen) {
            at<U8>(w,0xd6)=1;
            current=0;
        }
    }
}

using Unk_HugContact=HugSolidGroundController::Point;

// @func 0x00661c40
void CalcVehicleUpVector_2(HugSolidGroundController* h,Unk_Vec4* up,Unk_Vec4* pos,
                           const Unk_HugContact* pts,const Unk_Vec4* front,
                           const Unk_Vec4* right,const Unk_Vec4* fallback)
{
    auto delta=pts[1].m_pos.m-pts[0].m_pos.m;
    U32 a=at<U32>((void*)pts,0x20),b=at<U32>((void*)pts,0x50);
    const char* fn="CalcVehicleUpVector_2";
    HG_ASSERT(a<h->field_730,"aContact[0].m_iWheel < m_numWheels",fn,0x374);
    HG_ASSERT(b<h->field_730,"aContact[1].m_iWheel < m_numWheels",fn,0x375);
    HG_ASSERT(a<b,"aContact[0].m_iWheel < aContact[1].m_iWheel",fn,0x376);
    HG_ASSERT(h->field_738>=2 && h->field_738<=4,"m_numGroundHugWheels >= 2 && m_numGroundHugWheels <= 4",fn,0x377);
    auto f=front->m,r=right->m;
    switch ((a<<4)|b) {
    case 1: case 2: f=hUnit(-delta,f); break;
    case 3:
        HG_ASSERT(h->field_738==4,"m_numGroundHugWheels == 4",fn,0x393);
        // fall through
    case 0x12: r=hUnit(-delta,r); break;
    case 0x13: case 0x23:
        HG_ASSERT(h->field_738==4,"m_numGroundHugWheels == 4",fn,0x39f);
        f=hUnit(delta,f);
        break;
    default:
        RECON_ASSERT_FAIL("false",HUG_GROUND_CONTROLLER_FILE,fn,"",0x3a5);
        *up=*fallback;
        *pos=pts[0].m_pos;
        return;
    }
    up->m=hUnit(hCross(f,r),fallback->m);
    *pos=pts[0].m_pos;
}

// @func 0x00662180
void CalcVehicleUpVector_4(HugSolidGroundController* h,Unk_Vec4* up,Unk_Vec4* pos,
                           const Unk_HugContact* pts,const Unk_Vec4* fallback)
{
    float minY=__FLT_MAX__;
    U32 excluded=~0u;
    for (U32 i=0;i<4;i++) {
        float y=pts[i].m_pos.m[1];
        if (y<minY) { excluded=i; minY=y; }
    }
    HG_ASSERT(excluded!=~0u,"iExclude != 0xFFFFFFFFu","CalcVehicleUpVector_4",0x3d8);
    U32 indices[3],j=0;
    for (U32 i=0;i<4;i++) if (i!=excluded) {
        HG_ASSERT(j<3,"j < 3","CalcVehicleUpVector_4",0x3df);
        indices[j++]=i;
    }
    h->sub_06620a0(up,pos,pts,fallback,indices[0],indices[1],indices[2]);
}

void* sub_0becb50(const Unk_BoxedValue*);
void sub_0c84610(U32);
void sub_0c84640(const char*,...);
float g_15203b8=15;
static float hSpeedWeight(HugGroundController* h,float rate)
{
    float t=h->sub_0660730()/5;
    t=t<0 ? 0 : t>1 ? 1 : t;
    return rate*t+5*(1-t);
}
static __m128 hSmooth(__m128 last,__m128 goal,__m128& velocity,float rate)
{
    float dt=GetProcessDeltaTime();
    float t=rate*dt;
    auto decay=_mm_set1_ps(1/(1+t+0.48f*t*t+0.235f*t*t*t));
    auto delta=last-goal;
    auto step=(velocity+delta*_mm_set1_ps(rate))*_mm_set1_ps(dt);
    velocity=(velocity-step*_mm_set1_ps(rate))*decay;
    return goal+(delta+step)*decay;
}

// @func 0x00660ac0
bool HugSolidGroundController::HugGround(U64 a1,U64 a2)
{
    auto go=(NdGameObject*)sub_065ec60();
    HG_ASSERT(go,"pGo","HugGround",0x233);
    Unk_BoxedValue reply,blank={};
    sub_0a71ca0(&reply,nullptr,0,0x9a1d7399,go->m_pHandle,go->field_8c,&blank,&blank,&blank,&blank);
    auto dc=sub_0becb50(&reply);
    bool pending=field_7a0;
    field_7a0=0;
    field_7a4=0;
    go->m_boundFrame.GetLocatorWs();
    go->m_boundFrame.GetLocatorWs();
    auto& in=*(Locator*)a1;
    auto& out=*(Locator*)a2;
    out=in;
    auto origin=go->m_boundFrame.GetLocatorWs();
    auto layer=sub_09f9d20(sub_07dcc00(go),0x7339d08c);
    if (layer && at<U32>(layer,0x84)) {
        auto inst=sub_09e1350(layer,0);
        if (sub_09d0780(inst)) {
            BoundFrame ap=sub_09d07a0(inst);
            origin=ap.GetLocatorWs();
        }
    }
    field_7c0.m=UnkQ_Rotate(origin.m_rot.m,hAxis(1));
    auto lock=&g_1601020.m_lock.m_word;
    Unk_SpinLockAcquire(lock);
    auto casts=g_1601020.sub_065e9b0();
    if (!pending || !sub_0935fa0(casts)) {
        Unk_SpinLockRelease(lock);
        field_7b0=field_7c0;
        go->sub_07cdd90(out);
        return field_7a4!=0;
    }
    sub_0927f80(casts);
    auto start=in.m_pos;
    Unk_Vec4 f=forward(in.m_rot.m),right=UnkQ_Rotate(in.m_rot.m,hAxis(0));
    Unk_Vec4 up=UnkQ_Rotate(in.m_rot.m,hAxis(1));
    if (dc && g_1601013) go->m_boundFrame.GetLocatorWs();
    Point pts[4];
    for (U32 i=0;i<field_738;i++) {
        auto& wheel=field_30[i];
        int ray=at<I32>(&wheel,0x9c);
        if (sub_0936800(casts,ray,0)) {
            auto& hit=pts[field_7a4];
            auto results=at<Unk_CastJob*>(casts,0);
            hit.m_pos=sub_0936a50(results,ray,0);
            auto normal=sub_0936ab0(results,ray,0);
            at<Unk_Vec4>(&hit,0x10)=normal;
            at<U32>(&hit,0x20)=i;
            auto obj=sub_0936bc0(results,ray,0);
            at<Process*>(&hit,0x28)=Unk_ProcessFromHandle((Unk_ProcessHandleRec*)obj.m_rec,obj.m_pid);
            wheel.field_d5=1;
            at<U64>(&wheel,0xd8)=sub_0936970(at<Unk_CastJob*>(casts,0),ray,0);
            at<Unk_Vec4>(&wheel,0xa0)=hit.m_pos;
            at<Unk_Vec4>(&wheel,0xb0)=normal;
            field_7a4++;
        }
        sub_06602d0(&wheel,this,dc);
    }
    Unk_SpinLockRelease(lock);
    Unk_Vec4 anchor=start;
    switch (field_7a4) {
    case 0:
        sub_0c84610(2);
        sub_0c84640("Rail Vehicle %s can't find the ground!!!\n",sub_065ec60()->vf_30());
        field_7c0=up;
        break;
    case 1: sub_0661c20(&field_7c0,&anchor,pts,&up); break;
    case 2: CalcVehicleUpVector_2(this,&field_7c0,&anchor,pts,&f,&right,&up); break;
    case 3: sub_06620a0(&field_7c0,&anchor,pts,&up,0,1,2); break;
    case 4: CalcVehicleUpVector_4(this,&field_7c0,&anchor,pts,&up); break;
    default:
        RECON_ASSERT_FAIL("false",HUG_GROUND_CONTROLLER_FILE,"HugGround","",0x2e6);
        field_7c0=up;
    }
    if (field_7c0.m[1]<0.2f) field_7c0=field_790;
    else field_790=field_7c0;
    auto n=field_7c0.m;
    if (g_15203b8>0)
        n=hSmooth(field_7b0.m,n,field_770.m,hSpeedWeight(this,g_15203b8));
    n=hUnit(n,hAxis(1));
    Unk_Vec4 dir=hUnit(hCross(hCross(n,f.m),n),f.m);
    auto config=[this]() { return Unk_ScriptPointerGet(&m_pHugGroundInfo); };
    if (at<U8>(config(),0x30)) n=hUnit(hCross(dir.m,hCross(hAxis(1),dir.m)),hAxis(1));
    Unk_Vec4 normal=n;
    auto q=sub_0c6e230(dir,normal,true);
    HG_ASSERT(sub_0c6e5d0(q),"IsNormal(newRot)","HugGround",0x320);
    auto dist=hDot(start.m-anchor.m,field_7c0.m);
    config();
    config();
    auto p=start.m;
    p[1]-=dist/field_7c0.m[1];
    float rate=at<float>(config(),0x34);
    if (rate>0) {
        if (!field_75e) {
            float t=sub_0660730()/5;
            t=t<0 ? 0 : t>1 ? 1 : t;
            rate=t*rate+1-t;
        }
        auto v=_mm_set_ss(at<float>(this,0x780));
        float y=hSmooth(_mm_set_ss(origin.m_pos.m[1]),_mm_set_ss(p[1]),v,rate)[0];
        at<float>(this,0x780)=v[0];
        HG_ASSERT(fabsf(y)<10000,"fabsf(newPosYSmoothed) < 10000.0f","HugGround",0x34c);
        p[1]=y;
    }
    out.m_pos.m=p;
    out.m_rot=q;
    go->sub_07cdd90(out);
    field_7b0=normal;
    return field_7a4!=0;
}
