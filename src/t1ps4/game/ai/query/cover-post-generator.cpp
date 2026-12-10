// t1ps4/src/game/ai/query/cover-post-generator.cpp (TU 258, 0x22b540..0x22e608, 20 functions;
// 9 reconstructed here).  Reconstruction by o55-gkn-1.  Path from the assert strings.
//
// The cover post generator: a PostGenerator (ailib, unk/ailib.h) for an NPC.  vtable 0x1496588
// (19 slots: the 18 PostGenerator slots plus GetMaxDesiredPathfinds at +0x90).  Each post (at
// most 40) takes m_1a80 * 3 + m_1be0 raycasts and one path find, two when the additional path
// find is enabled (m_1a30).
//
// Names with image evidence (assert function names): NumRaycastsPerPost, NumPathfindsPerPost,
// GetMaxDesiredRaycasts, GetMaxDesiredPathfinds, GatherRaycastBatch, GatherPathfindBatch,
// KickRaycastBatch; HasAdditionalPathfind (inline, assert text).  The class name
// Unk_CoverPostGenerator is a placeholder (file name only).  The overrides keep the base's
// placeholder slot names (vf_10, vf_50, ...); the evidence names are recorded in the database.
//
// Not reconstructed (claims released):
//   0x22b5f0 (676 bytes), 0x22b8a0 vf_00 (2377), 0x22c1f0 vf_08 (2435, inlined bigsort.h QuickSort),
//   0x22cd00 vf_38 KickRaycastBatch (845), 0x22d050 vf_48 (2570), 0x22dec0 vf_58 (1363): large,
//   nav/cover dependencies not declared yet.
//   0x22da60 vf_40 GatherRaycastBatch, 0x22e520 vf_60, 0x22e450 vf_68: their signatures differ
//   from the PostGenerator declarations in unk/ailib.h (vf_40 takes signed ints: idiv and movsxd;
//   vf_60 / vf_68 are bool (Process*), declared there as void ()).  Proposal for the ailib.h
//   owner; not changed here.
//   0x22e5f0 / 0x22e600: PostGenerator's inline slots +0x28 / +0x70 (defined in unk/ailib.h),
//   emitted in this TU.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/ailib.h"        // PostGenerator, Unk_PostPathResult, Unk_AiProcessHandle
#include "unk/region.h"       // sub_085ffe0 (zone constructor)

#define COVER_POST_GENERATOR_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/query/cover-post-generator.cpp"

class Unk_CoverPostGenerator : public PostGenerator
{
public:
    enum { kMaxPosts = 40 };   // [V] factor of GetMaxDesired*; array sizes below [I]

    explicit Unk_CoverPostGenerator(Process* pOwner);

    virtual bool vf_00();
    virtual void vf_08();
    virtual U32  vf_10();                  // GetMaxDesiredRaycasts
    virtual U32  NumRaycastsPerPost();
    virtual U32  NumPathfindsPerPost();
    virtual U32  vf_38(U32 first, U32 count);   // KickRaycastBatch (not reconstructed)
    virtual void vf_40(U32 first, U32 count);   // GatherRaycastBatch (not reconstructed, see header)
    virtual bool vf_48(U32 index);
    virtual void vf_50(U32 pathfindIndex);      // GatherPathfindBatch
    virtual void vf_58();
    virtual void vf_60();                       // UNRESOLVED: bool (Process*) in the image
    virtual void vf_68();                       // UNRESOLVED: bool (Process*) in the image
    virtual void vf_78();
    virtual void vf_80();
    virtual void vf_88();
    virtual U32  GetMaxDesiredPathfinds();      // +0x90, new in this class

    bool HasAdditionalPathfind() const { return m_1a30 != 0; }   // [N] assert text 'HasAdditionalPathfind()'

    U8                  pad_1a01[0x1a10 - 0x1a01];
    U32                 m_1a10;          // +0x1a10 [V] 0
    Unk_AiProcessHandle m_hOwner;        // +0x1a18 [V] the NPC
    U8                  pad_1a28[0x1a30 - 0x1a28];
    U8                  m_1a30;          // +0x1a30 [V] additional path find per post (whole byte tested)
    U8                  pad_1a31[0x1a80 - 0x1a31];
    I32                 m_1a80;          // +0x1a80 [V] raycast triples per post (signed: imul/idiv)
    U8                  pad_1a84[0x1be0 - 0x1a84];
    I32                 m_1be0;          // +0x1be0 [V] extra raycasts per post (1 tested)
    U8                  pad_1be4[0x1c10 - 0x1be4];
    float               m_1c10[4];       // +0x1c10 [V] (-45, 20, 85, 45)
    float               m_1c20;          // +0x1c20 [V] -15
    U8                  pad_1c24[0x1d00 - 0x1c24];
    U8                  m_zone[0x88];    // +0x1d00 [V] Unk_Zone (zone.cpp), constructed by sub_085ffe0
    U8                  pad_1d88[0x1dc4 - 0x1d88];
    I32                 m_1dc4[kMaxPosts];   // +0x1dc4 [V] 0xa0 bytes set to 0xff (-1 [I])
    U8                  pad_1e64[0x229c - 0x1e64];
    Unk_PostPathResult  m_229c[kMaxPosts];   // +0x229c [V] first path find's results
    float               m_26fc[kMaxPosts];   // +0x26fc [V] second path find: result +0x04
    float               m_279c[kMaxPosts];   // +0x279c [V] second path find: result +0x08
    bool                m_283c[kMaxPosts];   // +0x283c [V] second path find: flag 0x100000
};

// @func 0x0022b540
Unk_CoverPostGenerator::Unk_CoverPostGenerator(Process* pOwner)
    : PostGenerator(0), m_1a10(0), m_hOwner(pOwner)
{
    m_1c10[0] = -45.0f;
    m_1c10[1] = 20.0f;
    m_1c10[2] = 85.0f;
    m_1c10[3] = 45.0f;
    m_1c20 = -15.0f;
    sub_085ffe0((Unk_Zone*)m_zone);
    memset(m_1dc4, 0xff, sizeof(m_1dc4));
}

// @func 0x0022cb80
U32 Unk_CoverPostGenerator::NumRaycastsPerPost()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", COVER_POST_GENERATOR_FILE, "NumRaycastsPerPost", 0x1f6);
    return m_1a80 * 3 + m_1be0;
}

// @func 0x0022cbe0
U32 Unk_CoverPostGenerator::NumPathfindsPerPost()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", COVER_POST_GENERATOR_FILE, "NumPathfindsPerPost", 0x1fc);
    return HasAdditionalPathfind() ? 2 : 1;
}

// @func 0x0022cc40
// GetMaxDesiredRaycasts [N assert function name].
U32 Unk_CoverPostGenerator::vf_10()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", COVER_POST_GENERATOR_FILE, "GetMaxDesiredRaycasts", 0x202);
    return NumRaycastsPerPost() * kMaxPosts;
}

// @func 0x0022cca0
U32 Unk_CoverPostGenerator::GetMaxDesiredPathfinds()
{
    RECON_ASSERT(m_bPreparedForKick, "m_bPreparedForKick", COVER_POST_GENERATOR_FILE, "GetMaxDesiredPathfinds", 0x208);
    return NumPathfindsPerPost() * kMaxPosts;
}

// @func 0x0022dcc0
// GatherPathfindBatch [N assert function name].  Copies the path-find results of every post:
// pass 0 into m_229c, pass 1 (the additional path find) into m_26fc / m_279c / m_283c.
// Nothing when the owner NPC is gone.
void Unk_CoverPostGenerator::vf_50(U32 pathfindIndex)
{
    RECON_ASSERT(pathfindIndex < NumPathfindsPerPost(), "pathfindIndex < NumPathfindsPerPost()",
                 COVER_POST_GENERATOR_FILE, "GatherPathfindBatch", 0x33e);
    if (Unk_ProcessFromHandleNoMark(m_hOwner.m_pRec, m_hOwner.m_id) == NULL)
        return;
    if (pathfindIndex == 1) {
        RECON_ASSERT(HasAdditionalPathfind(), "HasAdditionalPathfind()",
                     COVER_POST_GENERATOR_FILE, "GatherPathfindBatch", 0x354);
        for (U64 i = 0; i < m_numPosts; i++) {
            Unk_PostPathResult result;
            // UNRESOLVED: the original also passes ecx = 0, r8 = &(1, 0.5, 0, 1) and xmm0 = 0.5f;
            // GetResult (0x6dcea0, post-pathfinder.cpp) reads only the first three arguments and is
            // declared with two parameters, so they are not reproduced.
            m_pathfinder.Data()->GetResult((U32)i, &result);
            m_26fc[i] = result.m_04.m_v[0];
            m_279c[i] = result.m_04.m_v[1];
            m_283c[i] = (result.m_flags >> 20) & 1;
        }
    } else if (pathfindIndex == 0) {
        for (U64 i = 0; i < m_numPosts; i++) {
            // UNRESOLVED: extra arguments ecx = 0, r8 = &(0, 1, 0, 1), xmm0 = 0.0f, as above.
            m_pathfinder.Data()->GetResult((U32)i, &m_229c[i]);
        }
    }
}

// @func 0x0022e420
void Unk_CoverPostGenerator::vf_78()
{
}

// @func 0x0022e430
void Unk_CoverPostGenerator::vf_80()
{
}

// @func 0x0022e440
void Unk_CoverPostGenerator::vf_88()
{
}
