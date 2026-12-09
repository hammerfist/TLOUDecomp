// t1ps4/src/game/ai/knowledge/ray-caster.cpp (TU 247, 0x209c60..0x20a548, 17 functions).
// Reconstruction by claude-opus.  Path from the assert strings.
//
// A ray caster owns m_rayCount rays (0x60 bytes each, new[]'d by Init).  Each frame the
// enabled rays are added to a raycast job (SetupRaycastJob) and their results read back
// (ProcessRaycastJobResults): hit flag, hit fraction, a 16-bit result, the hit normal and
// the body hit.  Two derived casters (vtables 0x1495c98, 0x1495cb8) only fix the ray count
// (20 / 1) and the collision filter of some rays.
//
// Names with image evidence: SetSourcePosWs, SetDestPosWs, GetRay, SetupRaycastJob,
// ProcessRaycastJobResults (assert function names); m_rayCount, pRayCastJob, pointWs
// (assert expressions).  Class names keep placeholder tags.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // RigidBodyHandle, sub_0a6dec0
#include "unk/simd-vec.h"

typedef uint8_t  U8;
typedef uint16_t U16;
typedef int16_t  I16;
typedef uint32_t U32;
typedef int32_t  I32;
typedef uint64_t U64;

void* operator new[](size_t size);

#define RAY_CASTER_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/knowledge/ray-caster.cpp"

// ---- raycast job (collision code, 0x935fd0..0x936bc0; roles INFERRED) ----
struct Unk_RayCastJob;
struct Unk_RayHitBody { U8 pad_00[0x10]; const RigidBody* m_pBody; U8 pad_18[0x18]; };
void sub_0935fd0(Unk_RayCastJob* pJob, U32 index, Unk_Vec4 from, Unk_Vec4 to);
void sub_0936310(Unk_RayCastJob* pJob, U32 index, U32 filter, U16 filter2, const RigidBodyHandle& ignore);
bool sub_0936800(const Unk_RayCastJob* pJob, U32 index, U32 hit);
void sub_09368b0(float* pOut, const Unk_RayCastJob* pJob, U32 index, U32 hit);        // hit fraction
U16  sub_0936970(const Unk_RayCastJob* pJob, U32 index, U32 hit);
void sub_0936ab0(Unk_Vec4* pOut, const Unk_RayCastJob* pJob, U32 index, U32 hit);     // hit normal
void sub_0936bc0(Unk_RayHitBody* pOut, const Unk_RayCastJob* pJob, U32 index, U32 hit);
void* sub_0a74fc0();

// x, y, z finite (no lane has an all-ones exponent).
static inline bool Unk_IsFinite(const Unk_Vec4& v)
{
    const __m128 exp = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(_mm_permute_ps(v.m, 0xa4), exp), exp)) == 0;
}

struct Unk_Ray
{
    void SetSourcePosWs(const Unk_Vec4& pointWs);
    void SetDestPosWs(const Unk_Vec4& pointWs);
    RigidBody* GetHitBody() const;
    void SetHitBody(const RigidBody* pBody);

    Unk_Vec4        m_sourcePosWs;   // +0x00
    Unk_Vec4        m_destPosWs;     // +0x10
    U32             m_filter;        // +0x20 0x10001a by default
    U16             m_filter2;       // +0x24 0x100 by default
    U16             m_result;        // +0x26 from the job
    U8              pad_28[8];
    Unk_Vec4        m_hitNormal;     // +0x30 (0, 1, 0, 0) by default
    float           m_hitFraction;   // +0x40 -1 by default
    U8              pad_44[4];
    RigidBodyHandle m_hBody;         // +0x48 body hit
    I16             m_jobIndex;      // +0x58 -1: not in the job
    bool            m_enabled   : 1; // +0x5a bit 0
    bool            m_hasResult : 1; //        bit 1
    bool            m_hit       : 1; //        bit 2
    U8              pad_5b[5];
};

class Unk_RayCaster   // vtable 0x1495c78
{
public:
    explicit Unk_RayCaster(U32 rayCount);
    virtual bool Init();                                     // +0x00
    virtual void Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi);   // +0x08

    Unk_Ray*       GetRay(U32 index);
    const Unk_Ray* GetRay(U32 index) const;
    U32  GetNumEnabledRays() const;
    U32  SetupRaycastJob(Unk_RayCastJob* pRayCastJob, U32 startIndex);
    void ProcessRaycastJobResults(const Unk_RayCastJob* pRayCastJob);

    U32      m_rayCount;   // +0x08
    Unk_Ray* m_pRays;      // +0x10
};

class Unk_RayCaster20 : public Unk_RayCaster   // vtable 0x1495c98
{
public:
    Unk_RayCaster20();
    virtual bool Init();
};

class Unk_RayCaster1 : public Unk_RayCaster    // vtable 0x1495cb8
{
public:
    Unk_RayCaster1();
    virtual bool Init();
};

// @func 0x00209c60
// Name: SetSourcePosWs [string-evidence: assert function name].
void Unk_Ray::SetSourcePosWs(const Unk_Vec4& pointWs)
{
    RECON_ASSERT(Unk_IsFinite(pointWs), "IsFinite(pointWs)", RAY_CASTER_FILE, "SetSourcePosWs", 0x13);
    m_sourcePosWs = pointWs;
}

// @func 0x00209ce0
// Name: SetDestPosWs [string-evidence: assert function name].
void Unk_Ray::SetDestPosWs(const Unk_Vec4& pointWs)
{
    RECON_ASSERT(Unk_IsFinite(pointWs), "IsFinite(pointWs)", RAY_CASTER_FILE, "SetDestPosWs", 0x1a);
    m_destPosWs = pointWs;
}

// @func 0x00209d60
RigidBody* Unk_Ray::GetHitBody() const
{
    return m_hBody.ToBody();
}

// @func 0x00209d70
void Unk_Ray::SetHitBody(const RigidBody* pBody)
{
    RigidBodyHandle h;
    sub_0a6dec0(&h, pBody);
    m_hBody.m_id = h.m_id;
    m_hBody.m_pBody = h.m_pBody;
}

// @func 0x00209da0 sym=_ZN13Unk_RayCasterC2Ej
Unk_RayCaster::Unk_RayCaster(U32 rayCount)
    : m_rayCount(rayCount), m_pRays(NULL)
{
}

// @func 0x00209dc0
// INFERRED: allocate and reset the rays.
bool Unk_RayCaster::Init()
{
    m_pRays = new Unk_Ray[m_rayCount];
    for (U64 i = 0; i < m_rayCount; i++) {
        Unk_Ray& ray = m_pRays[i];
        ray.m_enabled = false;
        ray.SetDestPosWs(Unk_Vec4(_mm_setzero_ps()));
        ray.SetSourcePosWs(Unk_Vec4(_mm_setzero_ps()));
        ray.m_filter = 0x10001a;
        ray.m_filter2 = 0x100;
        ray.m_result = 0;
        ray.m_hasResult = false;
        ray.m_hit = false;
        ray.m_hitFraction = -1.0f;
        ray.m_hitNormal = Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
        ray.SetHitBody(NULL);
        ray.m_jobIndex = -1;
    }
    return true;
}

// @func 0x00209ff0
void Unk_RayCaster::Relocate(ptrdiff_t delta, uintptr_t lo, uintptr_t hi)
{
    char* p = (char*)m_pRays;
    if (p < (char*)hi && p >= (char*)lo && p)
        m_pRays = (Unk_Ray*)(p + delta);
}

// @func 0x0020a010 sym=_ZN13Unk_RayCaster6GetRayEj
// Name: GetRay [string-evidence: assert function name].
Unk_Ray* Unk_RayCaster::GetRay(U32 index)
{
    RECON_ASSERT(index < m_rayCount, "index < m_rayCount", RAY_CASTER_FILE, "GetRay", 0x61);
    return &m_pRays[index];
}

// @func 0x0020a070 sym=_ZNK13Unk_RayCaster6GetRayEj
const Unk_Ray* Unk_RayCaster::GetRay(U32 index) const
{
    RECON_ASSERT(index < m_rayCount, "index < m_rayCount", RAY_CASTER_FILE, "GetRay", 0x68);
    return &m_pRays[index];
}

// @func 0x0020a0d0
U32 Unk_RayCaster::GetNumEnabledRays() const
{
    U32 count = 0;
    for (U64 i = 0; i < m_rayCount; i++)
        count += m_pRays[i].m_enabled;
    return count;
}

// @func 0x0020a110
// Name: SetupRaycastJob [string-evidence: assert function name].  Adds the enabled rays from
// job slot startIndex on; returns the next free slot.
U32 Unk_RayCaster::SetupRaycastJob(Unk_RayCastJob* pRayCastJob, U32 startIndex)
{
    RECON_ASSERT(pRayCastJob, "pRayCastJob", RAY_CASTER_FILE, "SetupRaycastJob", 0x82);
    U32 index = startIndex;
    for (U64 i = 0; i < m_rayCount; i++) {
        Unk_Ray& ray = m_pRays[i];
        if (!ray.m_enabled) {
            ray.m_jobIndex = -1;
            continue;
        }
        ray.m_jobIndex = (I16)index;
        sub_0935fd0(pRayCastJob, index, ray.m_sourcePosWs, ray.m_destPosWs);
        sub_0936310(pRayCastJob, index, ray.m_filter, ray.m_filter2, RigidBodyHandle());
        index++;
    }
    return index;
}

// @func 0x0020a230
// Name: ProcessRaycastJobResults [string-evidence: assert function name].
void Unk_RayCaster::ProcessRaycastJobResults(const Unk_RayCastJob* pRayCastJob)
{
    RECON_ASSERT(pRayCastJob, "pRayCastJob", RAY_CASTER_FILE, "ProcessRaycastJobResults", 0x9f);
    sub_0a74fc0();
    for (U64 i = 0; i < m_rayCount; i++) {
        Unk_Ray& ray = m_pRays[i];
        const I32 index = ray.m_jobIndex;
        if (index < 0 || !ray.m_enabled) {
            ray.m_hasResult = false;
            continue;
        }
        ray.m_hasResult = true;
        ray.m_hit = sub_0936800(pRayCastJob, index, 0);
        float fraction;
        sub_09368b0(&fraction, pRayCastJob, index, 0);
        ray.m_hitFraction = fraction;
        ray.m_result = sub_0936970(pRayCastJob, index, 0);
        Unk_Vec4 normal;
        sub_0936ab0(&normal, pRayCastJob, index, 0);
        ray.m_hitNormal = normal;
        Unk_RayHitBody body;
        sub_0936bc0(&body, pRayCastJob, index, 0);
        ray.SetHitBody(body.m_pBody);
    }
}

// @func 0x0020a3b0
// INFERRED: empty (compiled-out) function.
void sub_020a3b0()
{
}

// @func 0x0020a3c0 sym=_ZN15Unk_RayCaster20C2Ev
Unk_RayCaster20::Unk_RayCaster20()
    : Unk_RayCaster(20)
{
}

// @func 0x0020a3e0
bool Unk_RayCaster20::Init()
{
    Unk_RayCaster::Init();
    Unk_Ray* rays = m_pRays;
    rays[0].m_filter = 0x10001a;   rays[0].m_filter2 = 0x400;
    rays[1].m_filter = 0x10001a;   rays[1].m_filter2 = 0x400;
    rays[2].m_filter = 0x10001a;   rays[2].m_filter2 = 0x400;
    rays[3].m_filter = 0x10001a;   rays[3].m_filter2 = 0x200;
    rays[6].m_filter = 0x100018;   rays[6].m_filter2 = 0x500;
    rays[15].m_filter = 0x10001a;  rays[15].m_filter2 = 0x200;
    rays[14].m_filter = 0x10001a;  rays[14].m_filter2 = 0x200;
    rays[11].m_filter = 0x10001a;  rays[11].m_filter2 = 0x300;
    rays[12].m_filter = 0x10001a;  rays[12].m_filter2 = 0x300;
    rays[13].m_filter = 0x10001a;  rays[13].m_filter2 = 0x300;
    rays[16].m_filter = 0x10001a;  rays[16].m_filter2 = 0x300;
    rays[17].m_filter = 0x10001a;  rays[17].m_filter2 = 0x300;
    rays[18].m_filter = 0x10001a;  rays[18].m_filter2 = 0x300;
    rays[19].m_filter = 0x10001a;  rays[19].m_filter2 = 0x300;
    return true;
}

// @func 0x0020a500 sym=_ZN14Unk_RayCaster1C2Ev
Unk_RayCaster1::Unk_RayCaster1()
    : Unk_RayCaster(1)
{
}

// @func 0x0020a520
bool Unk_RayCaster1::Init()
{
    Unk_RayCaster::Init();
    m_pRays[0].m_filter = 0x10001a;
    m_pRays[0].m_filter2 = 0x300;
    return true;
}
