// shared/src/ndlib/anim/nd-anim-plugins.cpp (TU 1094, 0x9dab20..0x9dbcce, 12 functions).
// Reconstruction by o55-ndanim-12.  Path: the TU's unique .cpp path string, passed by every assert.
//
// ND custom commands of the animation command pipeline.  NdCustomAnimPlugin_ProcessCommand [N]
// (installed as Unk_AnimMgr::m_pCmdFn, unk/anim-layer.h) dispatches on a 32-bit command id and
// either runs a batch callback directly (leg fix IK, hand fix IK, joint evaluation) or fills a
// parameter block and registers a plugin through functions of TUs 1132..1148 (not
// reconstructed).  The retarget plugins compute the ratio of the destination to the source
// root-joint distance from the default poses.
//
// AddRetargetPlugin and the two fix-IK batch callbacks have parameters they never read, and every
// call site in the image leaves those argument registers unset (as for arguments the compiler
// knows to be dead).  The source values are UNRESOLVED; the calls below pass NULL.  The three
// functions are emitted out of line in the image; they are kept external here so that the
// compiler does not fold them into their callers.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // Unk_AllocContext, sub_0c812c0
#include "unk/corelib-memory.h"   // sub_0c81090
#include "unk/msg.h"              // sub_0c84e70
#include "unk/simd-vec.h"
#include "unk/ndphys.h"           // Unk_ArtSkel, Unk_RsxSkel, Unk_RetargetEntry, sub_09bb0b0, sub_09bb100
#include "unk/anim-layer.h"       // plugin declarations (TU 1094 section), sub_0a178b0

#define ND_ANIM_PLUGINS_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/nd-anim-plugins.cpp"

// @func 0x009dab20 sym=_ZL11sub_09dab20PcmPKcz
// @func 0x009dabe0 sym=_ZL11sub_09dabe0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09dab20, sub_09dabe0)

// ---------------------------------------------------------------------------
// File-local views (only this TU among the reconstructed ones reads them)
// ---------------------------------------------------------------------------

// Command data of the two-input batch commands (leg / hand fix IK).  [V 0x9db310, 0x9db143]
struct Unk_FixIkCmd
{
    uint32_t m_00;
    int32_t  m_inputA;   // +0x04 [V] instance of the left input, also the output
    int32_t  m_inputB;   // +0x08 [V] instance of the right input
    uint32_t m_setupId;  // +0x0c [V 0x9db143] leg fix: setup id for sub_0a1b5f0
    const Unk_HandFixIkArg* m_pArg;   // +0x10 [N 'pHandFixIkPlugin->m_pArg'] hand fix only
};

// Hand fix IK argument (TU 1117).  [V 0x9db44b]
struct Unk_HandFixIkArg
{
    uint64_t            m_00;
    Unk_JointChainBase* m_pChain;   // +0x08 [V] arm chain [I]
};

// One leg of a leg-fix setup (0x70 bytes): joints that must be valid in both inputs.
// [V 0x9db162..0x9db1ed]
struct Unk_LegFixLeg
{
    int32_t  m_numJoints;     // +0x00
    uint32_t m_joints[15];    // +0x04
    uint8_t  m_40[0x30];      // +0x40 passed on [V 0x9db246]
};
struct Unk_LegFixSetup
{
    uint8_t       pad_00[0x10];
    Unk_LegFixLeg m_legs[2];   // +0x10, +0x80
};

// Parameter block of sub_0a1c010 (0x30 bytes).  [V 0x9db23e..0x9db272]
struct Unk_LegFixParams
{
    void*                m_pOutputLoc;   // +0x00
    void*                m_pRightLoc;    // +0x08
    const Unk_LegFixLeg* m_pLeg0;        // +0x10
    const Unk_LegFixLeg* m_pLeg1;        // +0x18
    const uint8_t*       m_pLeg0Data;    // +0x20
    const uint8_t*       m_pLeg1Data;    // +0x28
};

// Command data of the retarget command (0x87f2cebb).  [V 0x9dbae9..0x9dbb83]
struct Unk_RetargetCmd
{
    uint64_t                 m_00;
    const Unk_RetargetEntry* m_pRetargetEntry;   // +0x08 [N]
    const void*              m_pClip;            // +0x10 (flags byte +0x20, sub_09bb1c0)
    const Unk_ArtSkel*       m_pSrc;             // +0x18
    const Unk_ArtSkel*       m_pDst;             // +0x20
    void*                    m_28;
    void*                    m_30;
};
// Flags of the clip header (byte +0x20, bit 1 copied to Unk_RetargetPluginBlock::m_0e).
struct Unk_RetargetClip
{
    uint8_t pad_00[0x20];
    uint8_t m_flags;   // +0x20 [V 0x9db02e]
};

// Command data with two pointer operands (0x248b1aae, 0x03d27700, 0x514c0761).  [V 0x9db9da]
struct Unk_PluginCmd2
{
    uint64_t m_00;
    void*    m_08;
    void*    m_10;
};

// Joint-evaluation command ('pJeCmd' [N]).  [V 0x9dbbdc]
struct Unk_JeCmd
{
    int32_t m_instance;   // +0x00 [N]
};

// Parameter blocks of the plugin registrations.  [V 0x9db9ea..0x9dba06, 0x9dba45, 0x9dbc43,
// 0x9dbc69..0x9dbcba, 0x9db874..0x9db8e7]
struct Unk_PluginParams_1e290
{
    void*          m_00;   // command m_10
    uint16_t       m_08;   // root->m_20->m_0c
    uint8_t*       m_10;   // root->m_50 + 0x40
    void*          m_18;   // command m_08
};
struct Unk_PluginParams_1ecd0
{
    void* m_00;   // root->m_48
    void* m_08;   // command m_08
};
struct Unk_PluginParams_1de50
{
    void*                     m_pLoc;     // location of the instance
    Unk_JointValidBits*       m_pValid;   // mask of the instance
    const Unk_JeCmd*          m_pCmd;
};
// Object behind the third argument of ProcessCommand (+0x40), read by command 0x514c0761.
struct Unk_PluginCmdOwner40
{
    uint8_t  pad_00[0x70];
    uint8_t  m_70[0x10];    // +0x70 passed by address
    uint16_t m_80;          // +0x80
    uint8_t  pad_82[0xba];
    uint32_t m_13c;         // +0x13c
    uint16_t m_140;         // +0x140
    uint16_t m_142;         // +0x142
};
struct Unk_PluginCmdOwner
{
    uint8_t               pad_00[0x40];
    Unk_PluginCmdOwner40* m_40;   // +0x40 [V 0x9dbc5d]
};
struct Unk_PluginParams_205d0
{
    void*          m_00;   // command m_10
    uint16_t       m_08;   // root->m_20->m_0c
    uint8_t*       m_10;   // root->m_50 + 0x40
    uint16_t       m_18;   // owner m_80
    uint8_t*       m_20;   // owner m_70
    void*          m_28;   // command m_08
    uint16_t       m_30;   // owner m_140
    uint16_t       m_32;   // owner m_142
    uint32_t       m_34;   // owner m_13c
};
// Parameter block of sub_0a22320 (AddPostRetargetPlugin).
struct Unk_PostRetargetParams
{
    Unk_RetargetPluginBlock* m_pBlock;                // +0x00
    const void*              m_pJointRetargetTable;   // +0x08 [N 'data.m_pJointRetargetTable']
    void*                    m_10;                    // +0x10 setup m_18
    uint32_t                 m_18;                    // +0x18 source joint count
    uint32_t                 pad_1c;
    const void*              m_20;                    // +0x20 sub_09bb100(source)
    const void*              m_28;                    // +0x28 sub_09bb100(destination)
    const Unk_JointParams*   m_30;                    // +0x30 destination default joints
    void*                    m_38;                    // +0x38 root->m_48
};

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

static inline bool TestJointBit(const uint64_t* pBits, uint32_t joint)
{
    return (pBits[joint >> 6] & (0x8000000000000000ull >> (joint & 63))) != 0;
}

// Distance of a point from the origin (0 - p, Dot3, x * rsqrt(x) masked below FLT_MIN).
static inline float DistFromOrigin(__m128 p)
{
    __m128 d = _mm_sub_ps(_mm_setzero_ps(), p);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(d, d) /* Q14: swapped-pair add order */));
}

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// Registers the plugin of sub_0a1e730 and drops its status.  Called (tail) from 0x27cce0.  b is
// truncated to 16 bits here (movzx r8d, si [V 0x9dad0e]); its declared width is UNRESOLVED.
// @func 0x009dad00
void sub_09dad00(void* a, uint32_t b, void* c, void* d, void* e)
{
    sub_0a1e730(a, c, d, (uint16_t)b, e);
}

// Fills the retarget plugin parameters and runs RetargetAnimPluginCallback (its status is
// dropped).  The first parameter is never read.  Note: pSrcValidBits is asserted only after the
// memset that writes through it (original order).
// @func 0x009dad30
void AddRetargetPlugin(void* pUnused, Unk_AnimPluginRoot* pRoot,
                       const Unk_RetargetEntry* pEntry, const Unk_RetargetClip* pClip,
                       const Unk_ArtSkel* pSrc, const Unk_ArtSkel* pDst, void* p7, void* p8)
{
    uint64_t numSrcBits = pSrc->m_pRsxSkel->field_18;
    uint16_t numSegs = pSrc->m_pRsxSkel->field_16;
    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    Unk_JointValidBits* pSrcValidBits =
        (Unk_JointValidBits*)sub_0c812c0(numSrcBits * sizeof(Unk_JointValidBits), &ctx, 0x10);
    memset(pSrcValidBits, 0, numSrcBits * sizeof(Unk_JointValidBits));
    RECON_ASSERT(pSrcValidBits, "pSrcValidBits", ND_ANIM_PLUGINS_FILE, "AddRetargetPlugin", 0xb0);

    uint32_t k = 0;
    for (uint32_t seg = 0; seg != numSegs; seg++) {
        uint32_t n = sub_09bb120(pSrc->m_pRsxSkel, seg);
        const Unk_JointValidBits* pSegBits = sub_09bb1c0(pClip, seg);
        for (uint32_t j = 0; j != n; j++) {
            pSrcValidBits[k].m_w[0] = pSegBits[j].m_w[0];
            pSrcValidBits[k].m_w[1] = pSegBits[j].m_w[1];
            k++;
        }
    }

    const Unk_RsxSkel* pSrcSkel = pSrc->m_pRsxSkel;
    const Unk_JointParams* pSrcDefault = sub_09bb0b0(pSrcSkel);
    const void* pSrcData = sub_09bb100(pSrcSkel);
    const Unk_RsxSkel* pDstSkel = pDst->m_pRsxSkel;
    const Unk_JointParams* pDstDefault = sub_09bb0b0(pDstSkel);
    const void* pDstData = sub_09bb100(pDstSkel);

    // The destination offset is read unconditionally, before the source NULL test [V 0x9daec5].
    __m128 dstOfs = _mm_sub_ps(_mm_setzero_ps(), pDstDefault->m_trans);
    float scale = 1.0f;
    float srcLen = 1.0f;
    if (pSrcDefault)
        srcLen = DistFromOrigin(pSrcDefault->m_trans);
    if (srcLen > 1e-6)
        scale = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3P(dstOfs, dstOfs) /* Q14: swapped-pair add order */)) / srcLen;

    uint16_t numDstSegs = pDst->m_pRsxSkel->field_16;
    uint32_t numDstBits = sub_09bb110(pDstSkel);
    Unk_RetargetPluginBlock* pBlock = (Unk_RetargetPluginBlock*)sub_0c81090(0x10, 0x10);
    pBlock->m_scale = scale;
    pBlock->m_04 = pEntry->field_20;
    pBlock->m_06 = (uint16_t)numSrcBits;
    pBlock->m_08 = (uint16_t)numDstBits;
    pBlock->m_0a = numSegs;
    pBlock->m_0c = numDstSegs;
    pBlock->m_0e = (pClip->m_flags >> 1) & 1;

    Unk_RetargetPluginParams data;
    data.m_18 = Unk_RetargetPluginParams::Counts();
    data.m_pBlock = pBlock;
    data.m_pJointRetargetTable = pEntry->m_pTable;
    data.m_10 = pRoot->m_48;
    data.m_18.m_00 = pRoot->m_30->m_00;
    data.m_18.m_04 = pRoot->m_30->m_10;
    data.m_18.m_08 = 0;
    data.m_18.m_0c = pDstSkel->m_numJoints;
    data.m_pSrcValidBits = pSrcValidBits;
    data.m_30 = pSrcData;
    data.m_38 = pDstData;
    data.m_40 = pDstDefault;
    data.m_48 = pEntry->field_24;
    RECON_ASSERT(data.m_pJointRetargetTable, "data.m_pJointRetargetTable", ND_ANIM_PLUGINS_FILE,
                 "AddRetargetPlugin", 0xf3);
    data.m_50 = p8;
    data.m_58 = p7;
    RetargetAnimPluginCallback(&data);
}

// Leg fix IK batch callback: when every joint of both legs is valid in both inputs, the output
// (which is the left input) takes the left mask and the plugin runs; otherwise nothing is done
// (status 0).  A missing setup asserts and returns 0xc00a0003.  p1..p3 are never read.
// @func 0x009db120
Unk_AnimPluginStatus LegFixIkBinaryPlugInNodeBatchCallback(
    void* p1, void* p2, void* p3, void** ppLeftChannelGroupLoc, void** ppRightChannelGroupLoc,
    void** ppOutputChannelGroupLoc, const uint64_t* pLeftValid, const uint64_t* pRightValid,
    uint64_t* pOutputValid, const Unk_FixIkCmd* pCmd)
{
    const Unk_LegFixSetup* pLegsSetup =
        (const Unk_LegFixSetup*)sub_0a1b5f0(sub_0a1b580(), pCmd->m_setupId);
    Unk_AnimPluginStatus st;
    if (!pLegsSetup) {
        RECON_ASSERT_FAIL("pLegsSetup", ND_ANIM_PLUGINS_FILE, "LegFixIkBinaryPlugInNodeBatchCallback",
                          "", 0x10b);
        st.m_status = 0xc00a0003;
        return st;
    }

    for (int leg = 0; leg < 2; leg++) {
        const Unk_LegFixLeg& l = pLegsSetup->m_legs[leg];
        for (int i = 0; i < l.m_numJoints; i++) {
            if (!TestJointBit(pLeftValid, l.m_joints[i]) || !TestJointBit(pRightValid, l.m_joints[i])) {
                st.m_status = 0;
                return st;
            }
        }
    }

    RECON_ASSERT(*ppLeftChannelGroupLoc == *ppOutputChannelGroupLoc,
                 "*ppLeftChannelGroupLoc == *ppOutputChannelGroupLoc", ND_ANIM_PLUGINS_FILE,
                 "LegFixIkBinaryPlugInNodeBatchCallback", 0x123);
    Unk_LegFixParams params;
    params.m_pOutputLoc = *ppOutputChannelGroupLoc;
    params.m_pRightLoc = *ppRightChannelGroupLoc;
    params.m_pLeg0 = &pLegsSetup->m_legs[0];
    params.m_pLeg0Data = pLegsSetup->m_legs[0].m_40;
    params.m_pLeg1 = &pLegsSetup->m_legs[1];
    params.m_pLeg1Data = pLegsSetup->m_legs[1].m_40;
    pOutputValid[0] = pLeftValid[0];
    pOutputValid[1] = pLeftValid[1];
    return sub_0a1c010(&params);
}

// Leg fix IK command: inputs A (also the output) and B.  Skipped when the pipeline or the group
// says so.  pPipeline and pOwner are not read.
// @func 0x009db2f0
void sub_09db2f0(void* pPipeline, Unk_AnimPluginGroupContext* pGroupContext, void* pOwner,
                 const Unk_FixIkCmd* pCmd)
{
    if (pGroupContext->m_00->m_40 || pGroupContext->m_28)
        return;
    uint32_t n = pGroupContext->m_20->m_02;
    int64_t a = (int64_t)pCmd->m_inputA * n;
    int64_t b = (int64_t)pCmd->m_inputB * n;
    LegFixIkBinaryPlugInNodeBatchCallback(NULL, NULL, NULL, &pGroupContext->m_pLocs[a],
                                          &pGroupContext->m_pLocs[b], &pGroupContext->m_pLocs[a],
                                          pGroupContext->m_pValidBits[a].m_w,
                                          pGroupContext->m_pValidBits[b].m_w,
                                          pGroupContext->m_pValidBits[a].m_w, pCmd);
}

// Hand fix IK batch callback: needs joint 0 valid in both inputs and the whole arm chain of the
// argument valid in both (else prints a warning on channels 2 and 10 and does nothing); then runs
// sub_0a04790.  p1..p3 and pOutputValid are never read.
// @func 0x009db370
Unk_AnimPluginStatus HandFixIkBinaryPlugInNodeBatchCallback(
    void* p1, void* p2, void* p3, void** ppLeftChannelGroupLoc, void** ppRightChannelGroupLoc,
    void** ppOutputChannelGroupLoc, const uint64_t* pLeftValid, const uint64_t* pRightValid,
    uint64_t* pOutputValid, const Unk_FixIkCmd* pHandFixIkPlugin)
{
    RECON_ASSERT(pHandFixIkPlugin->m_pArg, "pHandFixIkPlugin->m_pArg", ND_ANIM_PLUGINS_FILE,
                 "HandFixIkBinaryPlugInNodeBatchCallback", 0x158);
    RECON_ASSERT(sub_0a04600(pHandFixIkPlugin->m_pArg), "pHandFixIkPlugin->m_pArg->CheckMagic()",
                 ND_ANIM_PLUGINS_FILE, "HandFixIkBinaryPlugInNodeBatchCallback", 0x159);

    Unk_AnimPluginStatus st;
    if (!TestJointBit(pLeftValid, 0) || !TestJointBit(pRightValid, 0)) {
        st.m_status = 0;
        return st;
    }

    Unk_JointChainBase* pChain = pHandFixIkPlugin->m_pArg->m_pChain;
    if (!sub_0a178b0(pChain, pLeftValid, 0) || !sub_0a178b0(pChain, pRightValid, 0)) {
        const char* msg = "Trying to use hand-fix-ik on an anim that does not have all the joints "
                          "in the arm hierarchy.\n";
        sub_0c84e70(2, msg);
        sub_0c84e70(0xa, msg);
        st.m_status = 0;
        return st;
    }

    RECON_ASSERT(*ppLeftChannelGroupLoc == *ppOutputChannelGroupLoc,
                 "*ppLeftChannelGroupLoc == *ppOutputChannelGroupLoc", ND_ANIM_PLUGINS_FILE,
                 "HandFixIkBinaryPlugInNodeBatchCallback", 0x170);
    return sub_0a04790(pHandFixIkPlugin, *ppOutputChannelGroupLoc, *ppRightChannelGroupLoc);
}

// Hand fix IK command (same shape as sub_09db2f0).
// @func 0x009db510
void sub_09db510(void* pPipeline, Unk_AnimPluginGroupContext* pGroupContext, void* pOwner,
                 const Unk_FixIkCmd* pCmd)
{
    if (pGroupContext->m_00->m_40 || pGroupContext->m_28)
        return;
    uint32_t n = pGroupContext->m_20->m_02;
    int64_t a = (int64_t)pCmd->m_inputA * n;
    int64_t b = (int64_t)pCmd->m_inputB * n;
    HandFixIkBinaryPlugInNodeBatchCallback(NULL, NULL, NULL, &pGroupContext->m_pLocs[a],
                                           &pGroupContext->m_pLocs[b], &pGroupContext->m_pLocs[a],
                                           pGroupContext->m_pValidBits[a].m_w,
                                           pGroupContext->m_pValidBits[b].m_w, NULL, pCmd);
}

// Batch-callback shaped entry of sub_0a16350: only the group context (fourth argument) and the
// command (seventh) are read.
// @func 0x009db580
Unk_AnimPluginStatus sub_09db580(void* p1, void* p2, Unk_AnimPluginGroupContext* pGroupContext,
                                 void* p4, void* p5, const void* pCmd)
{
    return sub_0a16350(pCmd, pGroupContext->m_00->m_48, pGroupContext->m_00->m_30);
}

// Command 0x0f50c4f9: sub_0a16350 unless the group is skipped.
// @func 0x009db5b0
void sub_09db5b0(void* pPipeline, Unk_AnimPluginGroupContext* pGroupContext, void* pOwner,
                 const void* pCmd)
{
    if (pGroupContext->m_28)
        return;
    sub_0a16350(pCmd, pGroupContext->m_00->m_48, pGroupContext->m_00->m_30);
}

// @func 0x009db5e0
void AddPostRetargetPlugin(void* pPipeline, Unk_AnimPluginRoot* pRoot,
                           const Unk_PostRetargetSetup* pSetupData)
{
    RECON_ASSERT(pSetupData, "pSetupData", ND_ANIM_PLUGINS_FILE, "AddPostRetargetPlugin", 0x1ba);
    if (!pSetupData || !pSetupData->m_00 || !pSetupData->m_18 || !pSetupData->m_08 ||
        !pSetupData->m_10) {
        RECON_ASSERT_FAIL("false", ND_ANIM_PLUGINS_FILE, "AddPostRetargetPlugin", "", 0x1bf);
        return;
    }

    const Unk_RsxSkel* pSrcSkel = pSetupData->m_08->m_pRsxSkel;
    const Unk_RsxSkel* pDstSkel = pSetupData->m_10->m_pRsxSkel;
    uint32_t srcSel = sub_09bb0d0(pSrcSkel, pRoot->m_40);
    const void* pSrcData = sub_09bb100(pSrcSkel);
    const Unk_JointParams* pSrcDefault = sub_09bb0b0(pSrcSkel);
    uint16_t numSrcBits = pSrcSkel->field_18;
    uint32_t dstSel = sub_09bb0d0(pSetupData->m_10->m_pRsxSkel, pRoot->m_40);
    const void* pDstData = sub_09bb100(pSetupData->m_10->m_pRsxSkel);
    const Unk_JointParams* pDstDefault = sub_09bb0b0(pDstSkel);
    uint16_t numDstBits = pDstSkel->field_18;
    const Unk_RetargetEntry* pEntry = pSetupData->m_00;
    Unk_RetargetPluginBlock* pBlock = (Unk_RetargetPluginBlock*)sub_0c81090(0x10, 0x10);

    float srcLen = DistFromOrigin(pSrcDefault->m_trans);
    float scale;
    if (srcLen > 1e-6)
        scale = DistFromOrigin(pDstDefault->m_trans) / srcLen;
    else
        scale = 1.0f;
    pBlock->m_scale = scale;
    pBlock->m_04 = pEntry->field_20;
    pBlock->m_06 = numSrcBits;
    pBlock->m_08 = numDstBits;
    pBlock->m_0a = (uint16_t)srcSel;
    pBlock->m_0c = (uint16_t)dstSel;
    pBlock->m_0e = 0;

    Unk_PostRetargetParams data;
    data.m_pBlock = pBlock;
    data.m_pJointRetargetTable = pEntry->m_pTable;
    data.m_10 = pSetupData->m_18;
    data.m_18 = pSrcSkel->m_numJoints;
    data.m_20 = pSrcData;
    data.m_28 = pDstData;
    data.m_30 = pDstDefault;
    RECON_ASSERT(data.m_pJointRetargetTable, "data.m_pJointRetargetTable", ND_ANIM_PLUGINS_FILE,
                 "AddPostRetargetPlugin", 0x1eb);
    data.m_38 = pRoot->m_48;
    sub_0a22320(pPipeline, *(void**)pPipeline, pRoot, &data);
}

// @func 0x009db900
void NdCustomAnimPlugin_ProcessCommand(void* a, void* b, void* c, uint32_t d, void* e)
{
    void* pPipeline = a;
    Unk_AnimPluginGroupContext* pGroupContext = (Unk_AnimPluginGroupContext*)b;
    Unk_PluginCmdOwner* pOwner = (Unk_PluginCmdOwner*)c;

    switch (d) {
    case 0x98fbc8fe:
        sub_09db510(pPipeline, pGroupContext, pOwner, (const Unk_FixIkCmd*)e);
        break;
    case 0x653ae09b:
        sub_09db2f0(pPipeline, pGroupContext, pOwner, (const Unk_FixIkCmd*)e);
        break;
    case 0x87f2cebb: {
        const Unk_RetargetCmd* pCmdData = (const Unk_RetargetCmd*)e;
        RECON_ASSERT(pCmdData->m_pRetargetEntry, "pCmdData->m_pRetargetEntry", ND_ANIM_PLUGINS_FILE,
                     "NdCustomAnimPlugin_ProcessCommand", 0x253);
        RECON_ASSERT(pCmdData->m_pRetargetEntry->m_pTable, "pCmdData->m_pRetargetEntry->m_jointRetarget",
                     ND_ANIM_PLUGINS_FILE, "NdCustomAnimPlugin_ProcessCommand", 0x254);
        AddRetargetPlugin(NULL, pGroupContext->m_00, pCmdData->m_pRetargetEntry,
                          (const Unk_RetargetClip*)pCmdData->m_pClip, pCmdData->m_pSrc,
                          pCmdData->m_pDst, pCmdData->m_28, pCmdData->m_30);
        break;
    }
    case 0x0f50c4f9:
        sub_09db5b0(pPipeline, pGroupContext, pOwner, e);
        break;
    case 0xd229dc93: {
        if (!pGroupContext || !pGroupContext->m_00 || pGroupContext->m_00->m_40)
            break;
        const Unk_JeCmd* pJeCmd = (const Unk_JeCmd*)e;
        RECON_ASSERT(pJeCmd && pJeCmd->m_instance < pGroupContext->m_numInstances,
                     "pJeCmd && pJeCmd->m_instance < pGroupContext->m_numInstances",
                     ND_ANIM_PLUGINS_FILE, "NdCustomAnimPlugin_ProcessCommand", 0x21c);
        int64_t i = (int64_t)pJeCmd->m_instance * pGroupContext->m_20->m_02;
        Unk_PluginParams_1de50 params;
        params.m_pLoc = pGroupContext->m_pLocs[i];
        params.m_pValid = &pGroupContext->m_pValidBits[i];
        params.m_pCmd = pJeCmd;
        sub_0a1de50(&params);
        break;
    }
    case 0x248b1aae: {
        const Unk_PluginCmd2* pCmd = (const Unk_PluginCmd2*)e;
        Unk_AnimPluginRoot* pRoot = pGroupContext->m_00;
        Unk_PluginParams_1e290 params;
        params.m_00 = pCmd->m_10;
        params.m_08 = pRoot->m_20->m_0c;
        params.m_10 = pRoot->m_50 + 0x40;
        params.m_18 = pCmd->m_08;
        sub_0a1e290(pPipeline, *(void**)pPipeline, pRoot, &params);
        break;
    }
    case 0x03d27700: {
        const Unk_PluginCmd2* pCmd = (const Unk_PluginCmd2*)e;
        Unk_AnimPluginRoot* pRoot = pGroupContext->m_00;
        Unk_PluginParams_1ecd0 params;
        params.m_00 = pRoot->m_48;
        params.m_08 = pCmd->m_08;
        sub_0a1ecd0(pPipeline, *(void**)pPipeline, pRoot, &params);
        break;
    }
    case 0x514c0761: {
        const Unk_PluginCmd2* pCmd = (const Unk_PluginCmd2*)e;
        Unk_AnimPluginRoot* pRoot = pGroupContext->m_00;
        Unk_PluginCmdOwner40* p40 = pOwner->m_40;
        Unk_PluginParams_205d0 params;
        params.m_00 = pCmd->m_10;
        params.m_08 = pRoot->m_20->m_0c;
        params.m_10 = pRoot->m_50 + 0x40;
        params.m_18 = p40->m_80;
        params.m_20 = p40->m_70;
        params.m_28 = pCmd->m_08;
        params.m_30 = p40->m_140;
        params.m_32 = p40->m_142;
        params.m_34 = p40->m_13c;
        sub_0a205d0(pPipeline, *(void**)pPipeline, pRoot, &params);
        break;
    }
    }
}
