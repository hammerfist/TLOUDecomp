// shared/src/gamelib/gameplay/nav/nav-path-find-job.cpp (TU 898, 0x899220..0x899d43, 10 functions).
// Reconstruction by o55-nav-2.  Path from the assert strings.
//
// Asynchronous front end of the nav path finder: each Begin* function allocates the result
// block and a job block in double-frame memory (allocator context 0xc, 'Out of double-frame
// memory'), copies the caller's parameters into the job block and starts a job whose entry
// (FindReachableNavPolys / FindStaticPath / FindMultiplePaths) runs the search of
// nav-path-find.cpp (TU 889).  The caller's file/line/function are passed through to the job
// system.  The three small wait functions release a finished result's job counter.
//
// Names with image evidence: BeginFindReachableNavPolys, BeginStaticPathFind,
// BeginMultiplePathFind (assert function names), FindReachableNavPolys, FindStaticPath,
// FindMultiplePaths (job-name registrations).  Types are placeholders (unk/nav.h).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/corelib-memory.h"   // sub_0c81090
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/level.h"            // sub_0c81270
#include "unk/startup.h"          // Unk_JobDesc, sub_0c6ad30, sub_0c6b090, PushAllocator, PopAllocator
#include "unk/nav.h"

typedef uint8_t  U8;
typedef uint32_t U32;
typedef uint64_t U64;

#define NAV_PATH_FIND_JOB_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nav/nav-path-find-job.cpp"

static_assert(sizeof(Unk_PathFindParams) == 0x290, "Unk_PathFindParams size");
static_assert(sizeof(Unk_StaticPathFindParams) == 0x2b0, "Unk_StaticPathFindParams size");
static_assert(sizeof(Unk_PathFindResults) == 0x470, "Unk_PathFindResults size");
static_assert(sizeof(Unk_MultiPathFindResults) == 0xd510, "Unk_MultiPathFindResults size");
static_assert(sizeof(Unk_ReachablePolysParams) == 0x50, "Unk_ReachablePolysParams size");
static_assert(sizeof(Unk_ReachablePolysResults) == 0x6020, "Unk_ReachablePolysResults size");

// Allocator context 0xc: double-frame memory [I: assert messages].
static const U32 kDoubleFrameContext = 0xc;

// Job blocks: the parameters followed by the result pointer.
struct Unk_ReachablePolysJob
{
    Unk_ReachablePolysParams   m_params;     // +0x00
    Unk_ReachablePolysResults* m_pResults;   // +0x50
    uint8_t                    pad_58[8];
};

struct Unk_StaticPathFindJob
{
    Unk_StaticPathFindParams m_params;       // +0x000
    Unk_PathFindResults*     m_pResults;     // +0x2b0
    uint8_t                  pad_2b8[8];
};

struct Unk_MultiPathFindJob
{
    Unk_MultiPathFindParams   m_params;      // +0x000 (0x8a0 with tail padding)
    Unk_MultiPathFindResults* m_pResults;    // +0x8a0
    uint8_t                   pad_8a8[8];
};

static_assert(sizeof(Unk_StaticPathFindJob) == 0x2c0, "Unk_StaticPathFindJob size");
static_assert(sizeof(Unk_MultiPathFindJob) == 0x8b0, "Unk_MultiPathFindJob size");

static inline void SetNullHandle(Unk_NavId& id)
{
    id.m_index = 0;
    id.m_iPoly = 0;
    id.m_unique = 0;
}

// Null handle written as one 8-byte value (the job constructors' stores merge into 16-byte
// clears in the image).
static inline void ClearHandle(Unk_NavId& id)
{
    const Unk_NavId kNull = { 0, 0, 0 };
    id = kNull;
}

// Inlined constructors.
static inline void ConstructResults(Unk_PathFindResults* p)
{
    memset(p, 0, sizeof(*p));
    p->field_410 = -1;
    p->field_421 = 0;
    p->field_444 = 3.40282347e+38f;   // FLT_MAX
    p->field_423 = 0;
    p->field_425 = 0;
}

static inline void ConstructJob(Unk_StaticPathFindJob* p)
{
    ClearHandle(p->m_params.field_040[0]);
    ClearHandle(p->m_params.field_040[1]);
    p->m_params.field_1f4 = -1;
    ClearHandle(p->m_params.field_2a0[0]);
    ClearHandle(p->m_params.field_2a0[1]);
}

static inline void ConstructJob(Unk_ReachablePolysJob* p)
{
    ClearHandle(p->m_params.field_20[0]);
    ClearHandle(p->m_params.field_20[1]);
    p->m_params.field_44 = 0xffbbbbbb;
}

// Starts one job on `entry` with `pJob` as its argument.
static inline void StartJob(void (*entry)(U64), void* pJob, Unk_JobHandle** ppCounter,
                            const char* file, U32 line, const char* func, U32 priority)
{
    // UNRESOLVED: the image clears only +0x10..+0x3f of the descriptor (two ymm stores).
    Unk_JobDesc desc = {};
    desc.field_00 = entry;
    desc.field_08 = (U64)pJob;
    desc.field_38 = 0x10;
    sub_0c6ad30(&desc, 1, ppCounter, file, line, func, priority, 0x3f);
}

static inline void WaitAndRelease(Unk_JobHandle** ppCounter)
{
    if (*ppCounter) {
        sub_0c6b090(*ppCounter, 0, 0);
        *ppCounter = NULL;
    }
}

// @func 0x00899220
// Name: FindReachableNavPolys [string-evidence: job-name registration].
void FindReachableNavPolys(U64 arg)
{
    Unk_ReachablePolysJob* pJob = (Unk_ReachablePolysJob*)arg;
    sub_088ce50(&pJob->m_params, pJob->m_pResults);
}

// @func 0x00899230
// Name: BeginFindReachableNavPolys [string-evidence: assert function name].
// Uses the caller's result block when given, else allocates one.
Unk_ReachablePolysResults* BeginFindReachableNavPolys(const Unk_ReachablePolysParams& params,
                                                      const char* file, U32 line, const char* func,
                                                      Unk_ReachablePolysResults* pResults)
{
    if (!pResults) {
        Unk_AllocContext ctx;
        ctx.field_00 = kDoubleFrameContext;
        pResults = (Unk_ReachablePolysResults*)sub_0c81270(sizeof(Unk_ReachablePolysResults), &ctx, 0x10);
        for (U32 i = 0; i < 0x400; i++)
            SetNullHandle(pResults->m_polys[i]);
        memset(pResults, 0, sizeof(Unk_ReachablePolysResults));
    }

    Unk_AllocContext ctx;
    ctx.field_00 = kDoubleFrameContext;
    Unk_ReachablePolysJob* pJob = (Unk_ReachablePolysJob*)sub_0c81270(sizeof(Unk_ReachablePolysJob), &ctx, 0x10);
    ConstructJob(pJob);

    if (pResults && pJob) {
        pJob->m_params = params;
        pJob->m_pResults = pResults;
        StartJob(FindReachableNavPolys, pJob, &pResults->m_pCounter, file, line, func, 3);
        return pResults;
    }
    RECON_ASSERTF(false, "false", NAV_PATH_FIND_JOB_FILE, "BeginFindReachableNavPolys", 0x38,
                  "BeginFindReachableNavPolys(): Out of double-frame memory");
    return NULL;
}

// @func 0x00899400
// INFERRED: waits for a reachable-poly search and releases its counter.
void sub_0899400(Unk_ReachablePolysResults* pResults)
{
    if (pResults)
        WaitAndRelease(&pResults->m_pCounter);
}

// @func 0x00899440
// Name: FindStaticPath [string-evidence: job-name registration].
void FindStaticPath(U64 arg)
{
    Unk_StaticPathFindJob* pJob = (Unk_StaticPathFindJob*)arg;
    sub_088a8a0(&pJob->m_params, pJob->m_pResults);
}

// @func 0x00899450
// Name: BeginStaticPathFind [string-evidence: assert function name].
Unk_PathFindResults* BeginStaticPathFind(const Unk_StaticPathFindParams& params, const char* file,
                                         U32 line, const char* func, U32 priority)
{
    Unk_AllocContext ctx;
    ctx.field_00 = kDoubleFrameContext;
    PushAllocator(&ctx, "", 0, "");

    Unk_PathFindResults* pResults = (Unk_PathFindResults*)sub_0c81090(sizeof(Unk_PathFindResults), 0x10);
    ConstructResults(pResults);
    Unk_StaticPathFindJob* pJob = (Unk_StaticPathFindJob*)sub_0c81090(sizeof(Unk_StaticPathFindJob), 0x80);
    ConstructJob(pJob);

    if (pResults && pJob) {
        memset(pJob, 0, sizeof(*pJob));
        pJob->m_params = params;
        pJob->m_pResults = pResults;
        StartJob(FindStaticPath, pJob, &pResults->m_pCounter, file, line, func, priority);
    } else {
        RECON_ASSERTF(false, "false", NAV_PATH_FIND_JOB_FILE, "BeginStaticPathFind", 0x69,
                      "BeginStaticPathFind(): Out of double-frame memory");
        pResults = NULL;
    }
    PopAllocator();
    return pResults;
}

// @func 0x00899850
// INFERRED: waits for a static path search and releases its counter.
void sub_0899850(Unk_PathFindResults* pResults)
{
    if (pResults)
        WaitAndRelease(&pResults->m_pCounter);
}

// @func 0x00899890
// Name: FindMultiplePaths [string-evidence: job-name registration].
void FindMultiplePaths(U64 arg)
{
    Unk_MultiPathFindJob* pJob = (Unk_MultiPathFindJob*)arg;
    FindMultiplePaths(&pJob->m_params, pJob->m_pResults);
}

// @func 0x008998a0
// Name: BeginMultiplePathFind [string-evidence: assert function name].
Unk_MultiPathFindResults* BeginMultiplePathFind(const Unk_MultiPathFindParams& params, const char* file,
                                                U32 line, const char* func, U32 priority)
{
    Unk_AllocContext ctx;
    ctx.field_00 = kDoubleFrameContext;
    PushAllocator(&ctx, "", 0, "");

    Unk_MultiPathFindResults* pResults =
        (Unk_MultiPathFindResults*)sub_0c81090(sizeof(Unk_MultiPathFindResults), 0x10);
    for (U32 i = 0; i < 48; i++)
        ConstructResults(&pResults->m_results[i]);
    Unk_MultiPathFindJob* pJob = (Unk_MultiPathFindJob*)sub_0c81090(sizeof(Unk_MultiPathFindJob), 0x80);
    sub_06dd0e0(&pJob->m_params);

    if (pResults && pJob) {
        memset(pJob, 0, sizeof(*pJob));
        pJob->m_params = params;
        pJob->m_pResults = pResults;
        StartJob(FindMultiplePaths, pJob, &pResults->m_pCounter, file, line, func, priority);
    } else {
        RECON_ASSERTF(false, "false", NAV_PATH_FIND_JOB_FILE, "BeginMultiplePathFind", 0x9b,
                      "BeginMultiplePathFind(): Out of double-frame memory");
        pResults = NULL;
    }
    PopAllocator();
    return pResults;
}

// @func 0x00899cb0
// INFERRED: waits for a multiple path search and releases its counter.
void sub_0899cb0(Unk_MultiPathFindResults* pResults)
{
    if (pResults)
        WaitAndRelease(&pResults->m_pCounter);
}

static Unk_JobNameRecord s_findReachableNavPolysRec;   // .bss 0x167ba18
static Unk_JobNameRecord s_findStaticPathRec;          // .bss 0x167ba30
static Unk_JobNameRecord s_findMultiplePathsRec;       // .bss 0x167ba48

// @func 0x00899cf0
// Static initialiser of the TU: registers the three job names.
void sub_0899cf0(void)
{
    sub_0002570(&s_findReachableNavPolysRec, "FindReachableNavPolys", FindReachableNavPolys);
    sub_0002570(&s_findStaticPathRec, "FindStaticPath", FindStaticPath);
    sub_0002570(&s_findMultiplePathsRec, "FindMultiplePaths", FindMultiplePaths);
}
