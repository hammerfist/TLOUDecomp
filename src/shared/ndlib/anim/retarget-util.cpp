// shared/src/ndlib/anim/retarget-util.cpp (TU 1108, 0x9f3730..0x9f3f63, 4 functions).
// Reconstruction by o55-ndanim-22.  Path from the assert file string of RetargetAnim and
// RetargetAnimUsingBatchMgr, which pass this file name; both function names come from the
// same asserts [string-evidence].
//
// RetargetAnim looks up the retarget entry between an anim's skeleton and a target skeleton
// and, when one applies, runs RetargetAnimUsingBatchMgr in allocator context 0xb.  That
// function allocates the output (valid bits, then joint params of the target skeleton),
// builds an animation command list that evaluates the anim once per instance of every
// source channel group and runs the retarget plugin (0x87f2cebb) after each group, then
// executes the list with NdCustomAnimPlugin_ProcessCommand.
//
// Command opcodes are written as the machine code writes them; their roles are UNRESOLVED
// except where unk/anim-layer.h or the neighbouring files give one (8: evaluate anim).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/startup.h"       // g_1524d10, Unk_AllocContext, PushAllocator, PopAllocator
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/ndlib-util.h"    // sub_0c810b0
#include "unk/ndphys.h"        // Unk_ArtSkel, Unk_RsxSkel, Unk_RetargetEntry, Unk_JointParams
#include "unk/anim-layer.h"    // Unk_AnimCmdList, Unk_9f99e0_Entry, plugin declarations

typedef uint32_t U32;

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/retarget-util.cpp";

// Stack command list of RetargetAnimUsingBatchMgr (0x20 bytes at rbp-0x60).  File-local
// overlay: Unk_AnimCmdList plus the word at +0x18, which holds the open instance group
// (command 3) between BeginGroup and EndGroup [V 0x9f39e7, 0x9f3b4d].  INFERRED role.
struct Unk_RetargetCmdList
{
    Unk_AnimCmdList m_list;         // +0x00
    U32*            m_pOpenGroup;   // +0x18 [V] 0 outside a group
};

// One-word command with no operands.
static inline void Cmd0(Unk_RetargetCmdList* p, uint16_t opcode)
{
    U32 n = p->m_list.m_numWords;
    AnimCmdHeader(p->m_list.m_pWords, n, opcode, 1);
    p->m_list.m_numWords = n + 1;
}

// Command 3 (3 words): opens a group for instance `instance`.  Its last word is replaced by
// the number of instances used when the group is closed.  [V 0x9f3ad0..0x9f3af0]
static inline void BeginGroup(Unk_RetargetCmdList* p, U32 instance)
{
    U32 n = p->m_list.m_numWords;
    U32* w = p->m_list.m_pWords;
    AnimCmdHeader(w, n, 3, 3);
    w[n + 1] = instance;
    w[n + 2] = 1;
    p->m_list.m_numWords = n + 3;
    p->m_list.m_maxInstance = 0;
    p->m_pOpenGroup = &w[n];
}

// Command 8 (5 words): evaluate pAnim at `phase` into instance `idx` (as anim-simple-layer.cpp).
static inline void CmdAnim(Unk_RetargetCmdList* p, const Unk_9f99e0_Entry* pAnim, U32 idx, float phase)
{
    U32 n = p->m_list.m_numWords;
    U32* w = p->m_list.m_pWords;
    AnimCmdHeader(w, n, 8, 5);
    *(const Unk_9f99e0_Entry**)&w[n + 1] = pAnim;
    w[n + 3] = idx;
    *(float*)&w[n + 4] = phase;
    p->m_list.m_numWords = n + 5;
    p->m_list.m_maxInstance = p->m_list.m_maxInstance > idx ? p->m_list.m_maxInstance : idx;
}

// Command 4 (1 word) closes the open group.  [V 0x9f3b23..0x9f3b3d]
static inline void EndGroup(Unk_RetargetCmdList* p)
{
    Cmd0(p, 4);
    p->m_pOpenGroup[2] = p->m_list.m_maxInstance + 1;
    p->m_list.m_maxInstance = 0;
    p->m_pOpenGroup = NULL;
}

// Command 0x16 (0x12 words): plugin `id` with its data inline.  Word 2..3 is 0.
// [V 0x9f3c3d..0x9f3ce1]
static inline void CmdPlugin(Unk_RetargetCmdList* p, U32 id, const Unk_RetargetPluginCmdData& data)
{
    U32 n = p->m_list.m_numWords;
    U32* w = p->m_list.m_pWords;
    AnimCmdHeader(w, n, 0x16, 0x12);
    w[n + 1] = id;
    *(uint64_t*)&w[n + 2] = 0;
    *(Unk_RetargetPluginCmdData*)&w[n + 4] = data;
    p->m_list.m_numWords = n + 0x12;
}

// @func 0x009f3730 sym=_ZL11sub_09f3730PcmPKcz
// @func 0x009f37f0 sym=_ZL11sub_09f37f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f3730, sub_09f37f0)

// @func 0x009f3910
void RetargetAnimUsingBatchMgr(const Unk_9f99e0_Entry* pArtItemAnim, const Unk_ArtSkel* pSrcSkel,
                               const Unk_ArtSkel* pTgtSkel, const Unk_RetargetEntry* pRetargetEntry,
                               Unk_JointParams** ppOutJointParams, Unk_JointValidBits** ppOutValidBits,
                               float phase)
{
    // Output: valid-bit words of the target skeleton, followed by its joint params.
    U32 numValidBits = sub_09bb110(pTgtSkel->m_pRsxSkel);
    U32 numJoints = pTgtSkel->m_pRsxSkel->m_numJoints;
    uint8_t* pOut = (uint8_t*)sub_0c810b0(numValidBits * sizeof(Unk_JointValidBits) +
                                          numJoints * sizeof(Unk_JointParams), 16);
    *ppOutValidBits = (Unk_JointValidBits*)pOut;
    *ppOutJointParams = (Unk_JointParams*)(pOut + numValidBits * sizeof(Unk_JointValidBits));

    ScopedTempAllocator tempAlloc("", 0, "");

    Unk_RetargetCmdList cmds;
    cmds.m_list.m_pWords = (U32*)sub_0c810b0(0x4000, 0x80);
    cmds.m_list.m_capacity = 0x1000;
    cmds.m_list.m_maxInstance = 0;
    cmds.m_pOpenGroup = NULL;

    // Command 0 (0x13 words): the source skeleton, then 16 zero words.
    U32* w = cmds.m_list.m_pWords;
    AnimCmdHeader(w, 0, 0, 0x13);
    *(const Unk_ArtSkel**)&w[1] = pSrcSkel;
    memset(&w[3], 0, 0x40);
    cmds.m_list.m_numWords = 0x13;

    U32 numGroups = pSrcSkel->m_pRsxSkel->field_12;
    for (U32 group = 0; group != numGroups; ++group) {
        Cmd0(&cmds, 1);
        Cmd0(&cmds, 2);
        U32 numInstances = sub_09bb0d0(pSrcSkel->m_pRsxSkel, group);
        for (U32 i = 0; i != numInstances; ++i) {
            BeginGroup(&cmds, i);
            CmdAnim(&cmds, pArtItemAnim, 0, phase);
            EndGroup(&cmds);
        }
        Cmd0(&cmds, 5);

        RECON_ASSERT(pRetargetEntry, "pRetargetEntry", s_file, "RetargetAnimUsingBatchMgr", 0x51);
        RECON_ASSERT(pRetargetEntry->m_pTable, "pRetargetEntry->m_jointRetarget", s_file,
                     "RetargetAnimUsingBatchMgr", 0x52);

        Unk_RetargetPluginCmdData data;   // m_00 left unset, as in the original
        data.m_pRetargetEntry = pRetargetEntry;
        data.m_pClip = pArtItemAnim->field_28;
        data.m_pSrc = pSrcSkel;
        data.m_pDst = pTgtSkel;
        data.m_pOutJoints = *ppOutJointParams;
        data.m_pOutValidBits = *ppOutValidBits;
        CmdPlugin(&cmds, 0x87f2cebb, data);
        Cmd0(&cmds, 6);
    }
    Cmd0(&cmds, 7);

    ProcessAnimCmdList(&cmds.m_list, NdCustomAnimPlugin_ProcessCommand, NULL);
}

// @func 0x009f3d50
bool RetargetAnim(const Unk_9f99e0_Entry* pArtItemAnim, const Unk_ArtSkel* pTgtSkel,
                  Unk_JointParams** ppOutJointParams, Unk_JointValidBits** ppOutValidBits, float phase)
{
    RECON_ASSERT(pArtItemAnim, "pArtItemAnim", s_file, "RetargetAnim", 0x70);
    RECON_ASSERT(pTgtSkel, "pTgtSkel", s_file, "RetargetAnim", 0x72);
    RECON_ASSERT(ppOutJointParams, "ppOutJointParams", s_file, "RetargetAnim", 0x73);
    RECON_ASSERT(ppOutValidBits, "ppOutValidBits", s_file, "RetargetAnim", 0x74);

    // Two flags of the anim manager globals [V 0x9f3e5b, 0x9f3e68]; roles UNRESOLVED.
    if (!g_1524d10[0xe5] || g_1524d10[0xc0])
        return false;

    U32 srcSkelId = pArtItemAnim->m_skelId;
    const Unk_RetargetEntry* pEntry = sub_09d4130(srcSkelId, pTgtSkel->field_50);
    if (!pEntry)
        return false;
    if (pEntry->field_22 != 0)
        return false;
    if (!pEntry->m_pTable && pEntry->field_10 != pArtItemAnim->field_28->field_04)
        return false;

    phase = 0.0f > phase ? 0.0f : phase;   // vmaxss(0, phase)
    // sub_09d13b0 is declared in unk/anim-layer.h with its Unk_AnimSkelInfo view of the same
    // skeleton table entry that unk/ndphys.h calls Unk_ArtSkel.
    const Unk_ArtSkel* pSrcSkel = (const Unk_ArtSkel*)sub_09d13b0(srcSkelId);
    RECON_ASSERT(pSrcSkel, "pSrcSkel", s_file, "RetargetAnim", 0x91);

    Unk_AllocContext ctx;
    ctx.field_00 = 0xb;
    PushAllocator(&ctx, "", 0, "");
    RetargetAnimUsingBatchMgr(pArtItemAnim, pSrcSkel, pTgtSkel, pEntry, ppOutJointParams, ppOutValidBits,
                              phase);
    PopAllocator();
    return true;
}
