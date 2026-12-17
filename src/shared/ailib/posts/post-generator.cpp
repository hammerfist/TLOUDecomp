// shared/src/ailib/posts/post-generator.cpp (TU 696, 0x6d3960..0x6d435a, 19 functions).
// Reconstruction by o55-ailib-1.  Path from the assert strings.
//
// PostGenerator: abstract base of the post generators (class in unk/ailib.h).  Kick starts the
// 'PostGenerator' job; the job (UpdateJob) collects posts through a virtual, then kicks one batch
// of raycasts and at most one path find, waits for them and hands the results to the derived
// class.  When everything is done (or an abort was requested) it signals the caller's counter
// and resets.  A small debug record list with reason names ('Outside zone', ...) follows.
//
// Names with image evidence: PostGenerator (class, assert message), UpdateJob, KickBatch, Kick
// (assert function names), PostGenerator job (job-name record).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>

#include "unk/assert.h"
#include "unk/startup.h"          // g_1524a70, Unk_JobDesc, Unk_JobHandle, Unk_AllocContext
#include "unk/corelib-memory.h"   // sub_0c81190
#include "unk/process.h"          // Unk_1524a70_18 (clock)
#include "unk/simd-vec.h"
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/ailib.h"
#include "../../corelib/job/job-system.h"   // sub_0c6abd0, sub_0c6b160

#define POST_GENERATOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ailib/posts/post-generator.cpp"

// @func 0x006d3960
// Job entry point, registered under the name 'PostGenerator' by sub_06d4340.
// External linkage: the address loads at 0x6d4340 and 0x6d4101 are scheduled as for a global
// function (a static one is materialised after the other arguments).
void PostGeneratorJob(uint64_t arg)
{
    PostGenerator::JobArgs* pJobArgs = (PostGenerator::JobArgs*)arg;
    pJobArgs->m_pGenerator->UpdateJob(pJobArgs);
}

// @func 0x006d3970
// Name: 'UpdateJob' [string-evidence: assert function name].
void PostGenerator::UpdateJob(JobArgs* pJobArgs)
{
    RECON_ASSERT(PreparedForKick(), "PreparedForKick()", POST_GENERATOR_FILE, "UpdateJob", 0x1c);
    RECON_ASSERT(Kicked(), "Kicked()", POST_GENERATOR_FILE, "UpdateJob", 0x1d);
    RECON_ASSERT(pJobArgs->m_pProcessSignal, "pJobArgs->m_pProcessSignal", POST_GENERATOR_FILE, "UpdateJob", 0x1e);

    U32 numRaycasts = pJobArgs->m_numRaycasts;
    bool doPathfind = pJobArgs->m_doPathfind;
    if (!CollectedPosts()) {
        vf_08();
        if (!CollectedPosts()) {
            Reset();
            return;
        }
        U32 total = GetNumRaycasts();
        numRaycasts = numRaycasts < total ? numRaycasts : total;
    }
    RECON_ASSERT(CollectedPosts(), "CollectedPosts()", POST_GENERATOR_FILE, "UpdateJob", 0x30);

    KickBatch(numRaycasts, doPathfind);
    sub_06d3d60();

    if (m_bAbort) {
        sub_0c6b160(pJobArgs->m_pProcessSignal, 0, 0);
        Reset();
    } else if (sub_06d3df0()) {
        sub_0c6b160(pJobArgs->m_pProcessSignal, 0, 0);
        vf_58();
        sub_06d3e40();
        Reset();
    }
}

// @func 0x006d3ba0
// INFERRED: reset to the not-prepared state.
void PostGenerator::Reset()
{
    m_bPreparedForKick = false;
    m_bKicked = false;
    m_bCollectedPosts = false;
    m_numPosts = 0;
    m_numPendingRaycasts = 0;
    m_nextRaycastIndex = 0;
    m_nextPathfindIndex = 0;
    sub_06db250(&m_pathfinder);
    sub_0935fc0((Unk_CastJob*)m_castJob);
    m_bAbort = false;
}

// @func 0x006d3bf0
// Name: 'KickBatch' [string-evidence: assert function name and message].
void PostGenerator::KickBatch(U32 numRaycasts, bool doPathfind)
{
    RECON_ASSERT(m_nextRaycastIndex + numRaycasts <= GetNumRaycasts(),
                 "m_nextRaycastIndex + numRaycasts <= GetNumRaycasts()", POST_GENERATOR_FILE, "KickBatch", 0x8c);
    RECON_ASSERT(!doPathfind || m_nextPathfindIndex < NumPathfindsPerPost(),
                 "!doPathfind || m_nextPathfindIndex < NumPathfindsPerPost()", POST_GENERATOR_FILE, "KickBatch", 0x8d);
    if (numRaycasts != 0) {
        U32 numRaycastsPerPost = NumRaycastsPerPost();
        RECON_ASSERTF(numRaycasts >= numRaycastsPerPost, "numRaycasts>=numRaycastsPerPost", POST_GENERATOR_FILE,
                      "KickBatch", 0x92,
                      "PostGenerator::KickBatch not allocated enough raycasts for one post: %d/%d",
                      numRaycasts, numRaycastsPerPost);
        m_numPendingRaycasts = vf_38(m_nextRaycastIndex, numRaycasts);
    }
    if (doPathfind)
        m_bPathfindPending = vf_48(m_nextPathfindIndex);
}

// @func 0x006d3d60
// INFERRED: waits for the kicked raycasts / path find and hands the results to the derived class.
void PostGenerator::sub_06d3d60()
{
    if (m_numPendingRaycasts != 0 && sub_0935fa0((Unk_CastJob*)m_castJob)) {
        sub_0927f80((Unk_CastJob*)m_castJob);
        vf_40(m_nextRaycastIndex, m_numPendingRaycasts);
        m_nextRaycastIndex += m_numPendingRaycasts;
        m_numPendingRaycasts = 0;
        sub_0935fc0((Unk_CastJob*)m_castJob);
    }
    if (m_bPathfindPending) {
        sub_06dce70(&m_pathfinder);
        vf_50(m_nextPathfindIndex);
        m_nextPathfindIndex++;
        m_bPathfindPending = false;
        sub_06db250(&m_pathfinder);
    }
}

// @func 0x006d3df0
// INFERRED: all raycasts and path finds done.
bool PostGenerator::sub_06d3df0()
{
    return m_nextRaycastIndex == GetNumRaycasts() && m_nextPathfindIndex == NumPathfindsPerPost();
}

// @func 0x006d3e40
// Stamps the current frame of the clock g_1524a70.field_18->field_120.
void PostGenerator::sub_06d3e40()
{
    m_finishedTime = g_1524a70.field_18->field_120.m_frame;
}

// @func 0x006d3e60
PostGenerator::PostGenerator(I32 arg)
    : m_bit0(true), m_bPreparedForKick(false), m_bKicked(false), m_bCollectedPosts(false),
      m_bAbort(false), m_0a(false), m_nextPathfindIndex(0), m_finishedTime(0)
{
    // INFERRED: m_numPosts..m_bPathfindPending (13 bytes) cleared as one memset (overlapping
    // qword stores at +0x0c/+0x11).
    __builtin_memset(&m_numPosts, 0, 13);
    sub_0935bc0((Unk_CastJob*)m_castJob);
    sub_06db220(&m_pathfinder);
    m_9b0 = arg;
    vf_70();
}

// @func 0x006d3ed0
// INFERRED: the member destructors (pathfinder Clear, cast-job close + release) written out.
PostGenerator::~PostGenerator()
{
    sub_06db250(&m_pathfinder);
    sub_0935fc0((Unk_CastJob*)m_castJob);
    sub_0927c10((Unk_CastJob*)m_castJob);
}

// @func 0x006d3f10
// INFERRED: requests an abort; UpdateJob resets after the current batch.
void PostGenerator::sub_06d3f10()
{
    m_finishedTime = (I32)0xc0000000;
    m_bAbort = true;
    vf_70();
}

// @func 0x006d3f30
void PostGenerator::sub_06d3f30(U32 numPosts)
{
    m_numPosts = numPosts;
    m_bCollectedPosts = true;
}

// @func 0x006d3f40
U32 PostGenerator::sub_06d3f40()
{
    return CollectedPosts() ? m_numPosts : 0;
}

// @func 0x006d3f60
// Name: 'Kick' [string-evidence: assert function name].  Starts the PostGenerator job with up to
// numAllowedRaycasts raycasts (at least one post's worth) and, if allowed and still needed, one
// path find; returns false when the derived class declines (vf_00) or the job is not added.
bool PostGenerator::Kick(Unk_JobArray* pJobArray, Unk_JobHandle* pCounter, Unk_JobHandle* pProcessSignal,
                         I32 numAllowedRaycasts, bool allowPathfind, U32* pOutNumRaycasts, bool* pOutDoPathfind)
{
    if (!Kicked() && !vf_00()) {
        Reset();
        return false;
    }
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", POST_GENERATOR_FILE, "Kick", 0xd2);
    RECON_ASSERT(numAllowedRaycasts > 0, "numAllowedRaycasts > 0", POST_GENERATOR_FILE, "Kick", 0xd3);

    U32 numRaycasts = 0;
    U32 remaining = 0;
    if (m_bit0)
        remaining = CollectedPosts() ? GetNumRaycasts() - m_nextRaycastIndex : vf_10();
    U32 allowed = (U32)numAllowedRaycasts;
    if (remaining < allowed)
        allowed = remaining;
    if (allowed != 0) {
        numRaycasts = NumRaycastsPerPost();
        if (allowed > numRaycasts)
            numRaycasts = allowed;
    }
    bool doPathfind = (NumPathfindsPerPost() != m_nextPathfindIndex) & allowPathfind;

    Unk_AllocContext ctx = { 0xb };
    JobArgs* pArgs = (JobArgs*)sub_0c81190(sizeof(JobArgs), &ctx);
    pArgs->m_pGenerator = this;
    pArgs->m_pProcessSignal = pProcessSignal;
    pArgs->m_numRaycasts = numRaycasts;
    pArgs->m_doPathfind = doPathfind;

    Unk_JobDesc desc;
    desc.field_00 = PostGeneratorJob;
    desc.field_08 = (uint64_t)pArgs;
    // INFERRED: the original clears field_10..field_38 as one 0x30-byte memset (two unaligned ymm
    // stores) before setting the counter and flags.
    __builtin_memset(desc.field_10, 0, sizeof(desc.field_10) + sizeof(desc.field_38));
    desc.field_10[0] = (uint64_t)pCounter;
    desc.field_38 = 0x10;
    if (sub_0c6abd0(pJobArray, &desc, 1) == 0)
        return false;
    *pOutNumRaycasts = numRaycasts;
    *pOutDoPathfind = doPathfind;
    m_bKicked = true;
    return true;
}

// @func 0x006d4190
void PostGenerator::vf_30()
{
}

// ---------------------------------------------------------------------------------------
// Debug record list: up to 128 records {value, position, reason}; reason names below.

enum Unk_PostRejectReason
{
    kOutsideZone,     // 'Outside zone'
    kOutsideRegion,   // 'Outside region'
    kHidesFromNone,   // 'Hides from none'
    kEntryBlocked,    // 'Entry blocked'
};

// Position as four floats; copied with vmovups, so not a 16-byte-aligned vector type. [V]
struct Unk_PostDebugPoint
{
    float m_v[4];
};

struct Unk_PostDebugRecord   // 0x30 bytes [V]
{
    I32                m_value;     // +0x00
    U32                pad_04[3];
    Unk_PostDebugPoint m_pos;       // +0x10
    I32                m_reason;    // +0x20
    U32                pad_24[3];
};

struct Unk_PostDebugList
{
    enum { kMaxRecords = 128 };
    Unk_PostDebugRecord m_records[kMaxRecords];   // +0x0000
    U32                 m_count;                  // +0x1800

    void Add(I32 value, const Unk_PostDebugPoint& pos, I32 reason);
    void Dump();
};

// @func 0x006d41a0
// Appends a record; silently drops it when full.
void Unk_PostDebugList::Add(I32 value, const Unk_PostDebugPoint& pos, I32 reason)
{
    if (m_count < kMaxRecords) {
        Unk_PostDebugRecord& rec = m_records[m_count++];
        // Q14: the position is loaded before the value is stored (0x6d41bb).
        const __m128 p = _mm_loadu_ps(pos.m_v);
        rec.m_value = value;
        _mm_storeu_ps(rec.m_pos.m_v, p);
        rec.m_reason = reason;
    }
}

// @func 0x006d41e0
// Name of a reject reason (a switch lowered to a lookup table at 0x14d7460).
const char* sub_06d41e0(I32 reason)
{
    switch (reason) {
    case kOutsideZone:   return "Outside zone";
    case kOutsideRegion: return "Outside region";
    case kHidesFromNone: return "Hides from none";
    case kEntryBlocked:  return "Entry blocked";
    }
    return "<UNKNOWN>";
}

// @func 0x006d4200
// Formats one line per record into a local buffer; the output call is compiled out.
void Unk_PostDebugList::Dump()
{
    for (U64 i = 0; i < m_count; i++) {
        struct { char m_buf[32]; } str;   // INFERRED: 32-byte string object (not 16-byte aligned on the stack)
        sub_06d42a0(str.m_buf, "%d/%d %s", (int)i, m_records[i].m_value, sub_06d41e0(m_records[i].m_reason));
    }
}

// @func 0x006d42a0
void sub_06d42a0(char* buf, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, 0x20, fmt, args);
    va_end(args);
}

// Job-name record of the PostGenerator job (.bss 0x1615128).
static Unk_JobNameRecord g_1615128;

// @func 0x006d4340
// Static initialiser of the TU: registers the PostGenerator job under its name.
void sub_06d4340(void)
{
    sub_0002570(&g_1615128, "PostGenerator", PostGeneratorJob);
}
