// Original: shared/src/gamelib/ndphys/water-detector.cpp (TU 964)
// Address range 0x947f00..0x948a7a, 19 functions.
// Path evidence: the assert file string 'c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/
// ndphys/water-detector.cpp' (unique-cpp-path-string), function strings 'AddProbe', 'JobEntry',
// 'Update', and the job name 'WaterProbeManagerJobEntry'.
// Reconstructed by o55-gmix-1.
//
// Two ways of finding the water surface under a point:
//  * the water surface query system g_1a999a0 (TU 1416): Unk_WaterQuery polls a handle and restarts
//    the query every call;
//  * water probes: each caller adds a probe for this frame to the manager g_16e1f40 (AddProbe), the
//    manager kicks one job (JobEntry) that sweeps a sphere from m_pos to m_pos + (0, m_height, 0)
//    for every probe, and the caller reads the result next frame (handle frame + 1 == current).
// Unk_WaterDetector::Update picks the query system when it is enabled (g_1a999a0 +0x34e0, +0x38dc,
// +0x38dd) and neither g_16e2788 nor game interface byte +0x2ea2 is set.
// Types: unk/ndphys.h (water-detector section).

#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/startup.h"       // g_1524a70, Unk_JobDesc, Unk_AllocContext, sub_0c6ad30, sub_0c6b090
#include "unk/level.h"         // sub_0c81270
#include "unk/job.h"           // Unk_JobNameRecord, sub_0002570
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/game-object.h"   // Unk_Float3, sub_0927c10, sub_0927f80
#include "unk/ndphys.h"

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/water-detector.cpp";

Unk_WaterProbeMgr g_16e1f40;
Unk_JobNameRecord g_16e2770;   // job-name record of JobEntry [V 0x948a37]
bool              g_16e2788;   // [V] read by Update only

// No infinite or NaN component in x, y, z (lane shuffle 0xa4 = x, y, z, z), as in wind.cpp.
static inline bool IsFinite(const __m128& v)
{
    const __m128 inf = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    __m128 p = _mm_permute_ps(v, 0xa4);
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(p, inf), inf)) == 0;
}

// Frame-timing block of g_1524a70 (unk/process.h Unk_1524a70_18): frame counter +0x38 and the
// frame delta +0x60 (0 while paused [I]).  Raw offsets as in nd-interactable.cpp.
static inline U64 FrameCounter(const Unk_1524a70_18* t) { return *(const U64*)((const U8*)t + 0x38); }
static inline float FrameDelta(const Unk_1524a70_18* t) { return *(const float*)((const U8*)t + 0x60); }

// Water query system flags (g_1a999a0 +0x34e0, +0x38dc, +0x38dd; bytes combined as bools).  [V]
static inline bool WaterBool(U32 offset) { return *(const bool*)(g_1a999a0 + offset); }
static inline bool WaterEnabledA() { return WaterBool(0x38dc) && WaterBool(0x38dd); }

// @func 0x00947f00
// INFERRED: initialiser (no callers: inlined into its users).
void Unk_WaterQuery::sub_0947f00()
{
    m_handle.m_index = -1;
    m_handle.m_frame = 0;
    m_pos[0] = 0.0f;
    m_pos[1] = 0.0f;
    m_pos[2] = 0.0f;
    m_queryPos[0] = 0.0f;
    m_queryPos[1] = 0.0f;
    m_queryPos[2] = 0.0f;
    m_offset[0] = 0.0f;
    m_offset[1] = 0.0f;
    m_offset[2] = 0.0f;
    m_2c = 0.0f;
    m_30 = false;
    m_31 = false;
    m_surface = Unk_Vec4(_mm_setzero_ps());
    m_normal = Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

// @func 0x00947f30
// Same code as 0x947f00 with its own constant; inlined into Update.
void Unk_WaterQuery::sub_0947f30()
{
    m_handle.m_index = -1;
    m_handle.m_frame = 0;
    m_pos[0] = 0.0f;
    m_pos[1] = 0.0f;
    m_pos[2] = 0.0f;
    m_queryPos[0] = 0.0f;
    m_queryPos[1] = 0.0f;
    m_queryPos[2] = 0.0f;
    m_offset[0] = 0.0f;
    m_offset[1] = 0.0f;
    m_offset[2] = 0.0f;
    m_2c = 0.0f;
    m_30 = false;
    m_31 = false;
    m_surface = Unk_Vec4(_mm_setzero_ps());
    m_normal = Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
}

// @func 0x00947f60
// Position = pos - (0, m_2c, 0), then poll.
void Unk_WaterQuery::sub_0947f60(const Unk_Vec4& pos)
{
    const float h = m_2c;
    __m128 p = _mm_sub_ps(pos.m, _mm_setr_ps(0.0f, h, 0.0f, h));
    m_pos[0] = _mm_cvtss_f32(p);
    m_pos[1] = _mm_cvtss_f32(_mm_permute_ps(p, 0x55));
    m_pos[2] = _mm_cvtss_f32(_mm_permute_ps(p, 0xaa));
    sub_0947f90();
}

// @func 0x00947f90
// Takes the result of a finished query (surface point and normal, kept only when finite and
// within 1e8 horizontally), then restarts the query unless one is pending.
void Unk_WaterQuery::sub_0947f90()
{
    void* pResults;
    if (sub_0c12d30(g_1a999a0, &m_handle.m_index, &pResults)) {
        const float* r = (const float*)pResults;
        __m128 surface = _mm_setr_ps(r[0], r[1], r[2], r[1]);
        if (IsFinite(surface)) {
            __m128 sq = _mm_mul_ps(surface, surface);
            if (_mm_cvtss_f32(_mm_add_ps(UnkV_Splat0(sq), UnkV_Splat2(sq))) < 1.0e16f) {
                m_surface = Unk_Vec4(surface);
                m_normal = Unk_Vec4(_mm_setr_ps(r[4], r[5], r[6], r[5]));
            }
        }
        const __m128 s = m_surface.m;
        const float sy = _mm_cvtss_f32(_mm_movehdup_ps(s));
        m_31 = sy > m_pos[1] && WaterEnabledA();
        const float dx = _mm_cvtss_f32(s) - m_pos[0];
        const float dz = _mm_cvtss_f32(_mm_castpd_ps(_mm_permute_pd(_mm_castps_pd(s), 1))) - m_pos[2];
        m_offset[0] = dx;
        m_offset[1] = sy - m_pos[1];
        m_offset[2] = dz;
        m_queryPos[0] -= dx;
        m_queryPos[2] -= dz;
        m_queryPos[1] = 0.0f;
        m_handle.m_index = -1;
        m_handle.m_frame = 0;
        m_30 = true;
    }
    if (!sub_0c12e00(g_1a999a0, &m_handle.m_index))
        sub_0c129d0(g_1a999a0, 1, (const Unk_Float3*)m_queryPos, &m_handle.m_index, 0x1fff);
}

// @func 0x00948110
// Allocates a probe for this frame and appends it to the probe array under the lock; nothing
// while the frame delta is 0.
void Unk_WaterProbeMgr::AddProbe(Unk_WaterProbeHandle* pHandle, Unk_WaterProbe** ppProbe)
{
    Unk_1524a70_18* t = g_1524a70.field_18;
    if (t != NULL && FrameDelta(t) == 0.0f)
        return;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x21;
    *ppProbe = (Unk_WaterProbe*)sub_0c81270(0x40, &ctx, 0x10);
    if (*ppProbe == NULL)
        return;
    Unk_SpinLockAcquire(&m_lock);
    RECON_ASSERTF(m_numProbes < kMaxNumProbes, "m_numProbes < kMaxNumProbes", kFile, "AddProbe", 0x72,
                  "Too many water probes. Increase kMaxNumProbes");
    U32 index = m_numProbes++;
    Unk_SpinLockRelease(&m_lock);
    m_probes[index] = *ppProbe;
    pHandle->m_index = index;
    pHandle->m_frame = (U32)FrameCounter(g_1524a70.field_18);
}

// @func 0x00948270
// The handle was added in the previous frame (its probe has been processed).
bool Unk_WaterProbeMgr::sub_0948270(const Unk_WaterProbeHandle* pHandle) const
{
    return pHandle->m_index >= 0 && FrameCounter(g_1524a70.field_18) == pHandle->m_frame + 1;
}

// @func 0x00948290
// Kicks JobEntry when probes were added (called from PostRenderCameraFinalized).
void Unk_WaterProbeMgr::sub_0948290()
{
    Unk_1524a70_18* t = g_1524a70.field_18;
    if (t != NULL && FrameDelta(t) == 0.0f)
        return;
    if (m_numProbes == 0)
        return;
    Unk_JobDesc desc;
    // Q14: Set the entry point before clearing the remaining job descriptor fields.
    desc.field_00 = JobEntry;
    desc.field_08 = 0;
    desc.field_10[0] = 0;
    desc.field_10[1] = 0;
    desc.field_10[2] = 0;
    desc.field_10[3] = 0;
    desc.field_10[4] = 0;
    desc.field_38 = 0;
    sub_0c6ad30(&desc, 1, &m_pJobCounter, "", 0, "", 6, 0x3f);
}

// @func 0x00948330
// Sweeps a sphere of m_radius from m_pos to m_pos + (0, m_height, 0) for every probe and writes
// the hit point (raised by m_radius / -min(-0.0001, normal.y)) and normal.
void JobEntry(uint64_t /*arg*/)
{
    ScopedTempAllocator alloc("", 0, "");
    Unk_WaterProbeMgr& mgr = g_16e1f40;
    alignas(16) uint8_t jobMem[0xd0];
    Unk_CastJob* job = (Unk_CastJob*)jobMem;
    sub_0936f00(job);
    uint32_t bytes = sub_0936f90(job, mgr.m_numProbes, 1, 2);
    void* pMem = operator new[](bytes);
    sub_0936fc0(job, mgr.m_numProbes, 1, 2, 0x16, pMem, bytes);
    Unk_ProcessHandle ignore;
    ignore.m_pRec = NULL;
    ignore.m_id = 0;
    sub_09372e0(job, 4, 0, &ignore);
    for (U32 i = 0; i < mgr.m_numProbes; ++i) {
        Unk_WaterProbe* pData = mgr.m_probes[i];
        const float h = pData->m_height;
        Unk_Vec4 end(_mm_add_ps(_mm_setr_ps(0.0f, h, 0.0f, h), pData->m_pos.m));
        sub_0937240(job, i, &pData->m_pos, &end);
        sub_09372b0(job, i, pData->m_radius);
    }
    sub_09370e0(job, "", 0, "", mgr.m_numProbes);
    sub_0927f80(job);
    for (U32 i = 0; i < mgr.m_numProbes; ++i) {
        Unk_WaterProbe* pData = mgr.m_probes[i];
        pData->m_hit = sub_0937810(job, i, 0);
        if (pData->m_hit) {
            Unk_Vec4 point = sub_0937a60(job, i, 0);
            Unk_Vec4 normal = sub_0937ab0(job, i, 0);
            const float ny = _mm_cvtss_f32(_mm_movehdup_ps(normal.m));
            const float d = pData->m_radius / (-0.0001f < ny ? -0.0001f : ny);
            point = Unk_Vec4(_mm_blend_ps(point.m, _mm_sub_ps(UnkV_Splat1(point.m), _mm_set1_ps(d)), 2));
            pData->m_waterSurface = point;
            RECON_ASSERT(IsFinite(pData->m_waterSurface.m), "IsFinite(pData->m_waterSurface)", kFile,
                         "JobEntry", 0xbc);
            pData->m_normal = normal;
        } else {
            pData->m_waterSurface = Unk_Vec4(_mm_setzero_ps());
            RECON_ASSERT(IsFinite(pData->m_waterSurface.m), "IsFinite(pData->m_waterSurface)", kFile,
                         "JobEntry", 0xc2);
            pData->m_normal = Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 1.0f));
        }
    }
    sub_0937230(job);
    sub_0927c10(job);
    // pMem is not freed: it lives in the scoped temp allocator.
}

// @func 0x00948640
// Waits for the job (called from PreProcessUpdate) and empties the probe array.  The probes
// themselves are not freed here.
void Unk_WaterProbeMgr::sub_0948640()
{
    if (m_pJobCounter != NULL) {
        sub_0c6b090(m_pJobCounter, 0, 0);
        m_pJobCounter = NULL;
    }
    m_numProbes = 0;
}

// @func 0x00948680
void Unk_WaterProbeUser::sub_0948680()
{
    m_handle.m_index = -1;
    m_handle.m_frame = 0;
}

// @func 0x00948690
void Unk_WaterProbeUser::sub_0948690()
{
    m_handle.m_index = -1;
    m_handle.m_frame = 0;
}

// @func 0x009486a0
// Takes last frame's probe as the result, then adds a new probe at pos.
void Unk_WaterProbeUser::sub_09486a0(const Unk_Vec4& pos, float height)
{
    if (m_pProbe != NULL && g_16e1f40.sub_0948270(&m_handle))
        m_pResult = m_pProbe;
    else
        m_pResult = NULL;
    g_16e1f40.AddProbe(&m_handle, &m_pProbe);
    if (m_pProbe != NULL) {
        m_pProbe->m_pos = pos;
        m_pProbe->m_radius = m_radius;
        m_pProbe->m_height = height;
    }
}

// @func 0x00948730
// INFERRED: initialiser (callers are type factories and constructors).
void Unk_WaterDetector::sub_0948730()
{
    // Q14: own fields written before the inlined base init (the original stores +0x60/+0x68 first).
    m_60 = 0.01f;
    m_pResult = NULL;
    m_pProbe = NULL;
    sub_0947f00();
    const Unk_WaterProbeHandle none = { -1, 0 };
    m_probeHandle = none;   // one 8-byte store
    m_80 = false;
}

// @func 0x00948780
void Unk_WaterDetector::sub_0948780()
{
    sub_0947f30();
    const Unk_WaterProbeHandle none = { -1, 0 };
    m_probeHandle = none;   // one 8-byte store [V 0x9487af]
    m_80 = false;
}

// @func 0x009487c0
void Unk_WaterDetector::sub_09487c0(float f)
{
    m_2c = f;
    m_60 = f;
}

// @func 0x009487d0
void Unk_WaterDetector::Update(const Unk_Vec4& pos, float height)
{
    RECON_ASSERT(IsFinite(pos.m), "IsFinite(pos)", kFile, "Update", 0x114);
    RECON_ASSERT(_mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(pos.m, pos.m))) < 1.0e16f, "LengthSqr(pos) < 1.0e16f",
                 kFile, "Update", 0x115);
    if (WaterBool(0x34e0) && WaterEnabledA() &&
        !(*((const bool*)g_1524a70.field_00 + 0x2ea2) | g_16e2788)) {
        const Unk_WaterProbeHandle none = { -1, 0 };
        m_probeHandle = none;   // one 8-byte store
        sub_0947f60(pos);
        m_80 = true;
        return;
    }
    sub_0947f30();
    // INFERRED: pos is read before AddProbe (the machine code keeps a copy across the call).
    const Unk_Vec4 p = pos;
    if (m_pProbe != NULL && g_16e1f40.sub_0948270(&m_probeHandle))
        m_pResult = m_pProbe;
    else
        m_pResult = NULL;
    g_16e1f40.AddProbe(&m_probeHandle, &m_pProbe);
    if (m_pProbe != NULL) {
        m_pProbe->m_pos = p;
        m_pProbe->m_radius = m_60;
        m_pProbe->m_height = height;
    }
    m_80 = false;
}

// @func 0x009489d0
Unk_Vec4 Unk_WaterDetector::sub_09489d0() const
{
    __m128 result;
    if (m_80) {
        result = _mm_setr_ps(m_pos[0], m_pos[1], m_pos[2], m_pos[1]);
    } else {
        result = _mm_setzero_ps();
        if (m_pProbe != NULL)
            result = m_pProbe->m_pos.m;
    }
    return Unk_Vec4(result);
}

// @func 0x00948a20
void Unk_WaterDetector::sub_0948a20()
{
    m_probeHandle.m_index = -1;
    m_probeHandle.m_frame = 0;
}

// @func 0x00948a30
// Static initialiser of the TU: empties the probe manager and registers JobEntry by name.
void sub_0948a30(void)
{
    g_16e1f40.m_numProbes = 0;
    g_16e1f40.m_pJobCounter = NULL;
    __sync_lock_test_and_set(&g_16e1f40.m_lock, (int64_t)0);
    g_16e1f40.field_820 = 0;
    sub_0002570(&g_16e2770, "WaterProbeManagerJobEntry", JobEntry);
}
