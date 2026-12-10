// shared/src/gamelib/gameplay/ai/exposure-map.cpp (TU 866, 0x84e320..0x852a4b, 17 functions).
// Reconstruction by o55-gai-3.  Path from the assert strings (unique-cpp-path-string).
//
// Exposure map manager (types in unk/search-map.h): 16 request entries keyed by a non-zero id,
// the 'ExposureMapJob' [N] job registered by name in the static initialiser, and the observer /
// height-map passes that feed it.
//
// Reconstructed here: the small helpers, the entry allocator and lookup, init, the manager
// constructor and the static initialiser (9 functions).  Not reconstructed (too large for this
// pass; listed so the gap is visible): ExposureMapJob 0x84e340 (3660 B), sub_084f2d0 (1020 B),
// sub_084f810 (1903 B), sub_084ff80 'StartNextObserver' (4731 B), KickOldJobs 0x851200
// (1549 B), sub_0851810 (820 B), sub_0851b70 (986 B), sub_0852190 'UpdateTask' (931 B).
#include <stddef.h>
#include <stdint.h>

#include "unk/job.h"          // Unk_JobNameRecord, sub_0002570
#include "unk/level.h"        // sub_0c81270
#include "unk/process.h"      // Process::m_pHandle, field_8c
#include "unk/search-map.h"
#include "unk/startup.h"      // Unk_AllocContext

inline void* operator new(size_t, void* p) throw() { return p; }   // placement new (no <new> here)

// @func 0x0084e320
// qsort comparator (used by sub_0851b70).  Compares the element addresses themselves, as
// compiled.
int32_t sub_084e320(const void* a, const void* b)
{
    if (a < b)
        return -1;
    return a > b;
}

// @func 0x0084f190
// Init (called from GameInitInternal): free every entry, reset the counters and allocate the
// two work buffers.
void sub_084f190(Unk_ExposureMapMgr* pMgr)
{
    for (int32_t i = 0; i < kMaxExposureMapEntries; i++)
        pMgr->m_entries[i].m_id = 0;
    pMgr->m_lastId = 0;
    pMgr->field_203c = 0;
    pMgr->field_2040 = 0;
    pMgr->field_2084 = -1;
    pMgr->field_2020 = 0;
    pMgr->field_2024 = 0;
    Unk_AllocContext ctx0;
    ctx0.field_00 = 0x39;
    pMgr->field_2048 = sub_0c81270(0x800, &ctx0, 0x80);
    Unk_AllocContext ctx1;
    ctx1.field_00 = 0x39;
    pMgr->field_2050 = sub_0c81270(0x2000, &ctx1, 0x80);
}

// @func 0x0084f6d0
// Entry of a request id; NULL for id 0 or an unknown id.  No callers in the image.
Unk_ExposureMapEntry* sub_084f6d0(Unk_ExposureMapMgr* pMgr, uint32_t id)
{
    if (id == 0)
        return NULL;
    for (int32_t i = 0; i < kMaxExposureMapEntries; i++) {
        if (pMgr->m_entries[i].m_id == id)
            return &pMgr->m_entries[i];
    }
    return NULL;
}

// @func 0x00851b50
// v + (-32, -0, -32, -0) (constant 0x112d600).
Unk_Vec4 sub_0851b50(const Unk_Vec4& v)
{
    return Unk_Vec4(_mm_add_ps(v.m, _mm_setr_ps(-32.0f, -0.0f, -32.0f, -0.0f)));
}

// @func 0x00851f50
// qsort comparator (used by sub_084ff80): ascending by the float at +8.
int32_t sub_0851f50(const void* a, const void* b)
{
    const float fa = ((const float*)a)[2];
    const float fb = ((const float*)b)[2];
    if (fb > fa)
        return -1;
    return fa > fb;
}

// @func 0x00851f80
// Take the first free entry for pOwner (may be NULL): give it the next id and remember the
// owner's process handle.  Returns the id, 0 when every entry is in use.
uint32_t sub_0851f80(Unk_ExposureMapMgr* pMgr, const Process* pOwner)
{
    for (int32_t i = 0; i < kMaxExposureMapEntries; i++) {
        Unk_ExposureMapEntry* pEntry = &pMgr->m_entries[i];
        if (pEntry->m_id != 0)
            continue;
        pEntry->m_id = ++pMgr->m_lastId;
        Unk_ProcessHandleRec* pRec = NULL;
        uint32_t ownerId = 0;
        if (pOwner) {
            pRec = pOwner->m_pHandle;
            ownerId = pOwner->field_8c;
        }
        pEntry->m_pOwnerRec = pRec;
        pEntry->m_ownerId = ownerId;
        pEntry->field_1d8 = false;
        return pMgr->m_lastId;
    }
    return 0;
}

// @func 0x00852540
// Free the entry of a request id.  False for id 0 or an unknown id.
bool sub_0852540(Unk_ExposureMapMgr* pMgr, uint32_t id)
{
    if (id == 0)
        return false;
    for (int32_t i = 0; i < kMaxExposureMapEntries; i++) {
        if (pMgr->m_entries[i].m_id == id) {
            pMgr->m_entries[i].m_id = 0;
            pMgr->m_entries[i].field_1d8 = false;
            return true;
        }
    }
    return false;
}

// @func 0x008526e0
// Constructor (member constructors only; see the header).
Unk_ExposureMapMgr::Unk_ExposureMapMgr()
    : field_2000(0)
{
}

// Job-name record of ExposureMapJob (.bss 0x1678bf0).
static Unk_JobNameRecord g_1678bf0;

// @func 0x00852a20
// Static initialiser: register the job entry point by name, then construct the manager.
void sub_0852a20(void)
{
    sub_0002570(&g_1678bf0, "ExposureMapJob", ExposureMapJob);
    new (&g_1678cb0) Unk_ExposureMapMgr();
}
