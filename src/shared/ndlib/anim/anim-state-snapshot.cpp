// shared/src/ndlib/anim/anim-state-snapshot.cpp (TU 1119, 0xa05e40..0xa067b6, 13 functions).
// Reconstruction by o55-ndanim-2.  Path from the assert strings.
//
// Unk_AnimStateSnapshot (unk/anim-layer.h): a tree of snapshot nodes held in a snapshot
// node heap, addressed by the root node index; most functions forward to the root node's
// virtual functions (g_1725780 stands in for index -1).
//
// Names with image evidence: GenerateAnimCommands, GetValidBitsFromAnimNodeTree,
// HasLoopingAnim (assert function names), pRootNode (assert text).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/msg.h"           // sub_0c84c70 (print), sub_0c85090 (colour)
#include "unk/anim-layer.h"
#include "../memory/relocatable-heap.h"   // sub_0988990

#define ANIM_STATE_SNAPSHOT_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-state-snapshot.cpp"

static_assert(offsetof(Unk_AnimStateSnapshot, m_flags) == 0x68, "layout");
static_assert(offsetof(Unk_AnimStateSnapshot, m_rootIndex) == 0x98, "layout");
static_assert(sizeof(Unk_AnimSnapshotPrintCtx) == 0x30, "size");

// @func 0x00a05e40 sym=_ZL11sub_0a05e40PcmPKcz
// @func 0x00a05f00 sym=_ZL11sub_0a05f00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a05e40, sub_0a05f00)

// @func 0x00a06020
// Allocates the 64-byte aligned matrix at +0x70 and sets it to identity.
void Unk_AnimStateSnapshot::sub_0a06020()
{
    Unk_AlignedNewTag tag = { 0x40 };
    Unk_Mat44* pMat = new (tag) Unk_Mat44;
    pMat->row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
    pMat->row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    pMat->row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    pMat->row[3].m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    m_70 = pMat;
}

// @func 0x00a06080
void Unk_AnimStateSnapshot::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_70;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_70 = (Unk_Mat44*)(q + delta);
    q = (char*)m_pHeap;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pHeap = (Unk_SnapshotNodeHeap*)(q + delta);
}

// @func 0x00a060c0
void Unk_AnimStateSnapshot::GenerateAnimCommands(Unk_AnimCmdList* pList, uint32_t instance,
                                                 Unk_AnimSnapshotCmdContext* pCtx)
{
    Unk_AnimSnapshotNode* pRootNode = GetNodeByIndex(m_rootIndex);
    RECON_ASSERT(pRootNode, "pRootNode", ANIM_STATE_SNAPSHOT_FILE, "GenerateAnimCommands", 0x2a);
    pRootNode->GenerateAnimCommands(this, pList, instance, pCtx);
}

// @func 0x00a06150 sym=_ZN21Unk_AnimStateSnapshot14GetNodeByIndexEj
// INFERRED: the non-const overload (0xa065f0 has the same body).
Unk_AnimSnapshotNode* Unk_AnimStateSnapshot::GetNodeByIndex(uint32_t idx)
{
    if (idx != (uint32_t)-1)
        return (Unk_AnimSnapshotNode*)m_pHeap->GetNodeByIndex(idx);
    return &g_1725780;
}

// @func 0x00a06170
Unk_AnimValidBits Unk_AnimStateSnapshot::GetValidBitsFromAnimNodeTree(uint32_t arg)
{
    Unk_AnimSnapshotNode* pRootNode = GetNodeByIndex(m_rootIndex);
    RECON_ASSERT(pRootNode, "pRootNode", ANIM_STATE_SNAPSHOT_FILE, "GetValidBitsFromAnimNodeTree", 0x32);
    return pRootNode->GetValidBits(this, arg);
}

// @func 0x00a06200
// Debug print of the state (name, phase, blend, flags), then of the node tree.
// UNRESOLVED: the "Phase Anim" name is always "" in this build.
void Unk_AnimStateSnapshot::DebugPrint(uint32_t channel, void* p08, Unk_AnimStateDesc* pDesc, bool flip,
                                       uint8_t a24, float phase, float blend, float blendTarget,
                                       uint8_t a25, bool frozen, int32_t depth)
{
    char indent[0x200];
    int32_t numSpaces = depth * 2 < 0x200 ? depth * 2 : 0x1ff;
    char* p = indent;
    for (int32_t i = 0; i < numSpaces; i++)
        *p++ = ' ';
    *p = '\0';

    sub_0c85090(channel, 0xff00ff00);
    sub_0c84c70(channel, "%sAnimState %s, phase: ", indent, m_00);
    if (frozen)
        sub_0c85090(channel, 0xffffaa00);
    sub_0c84c70(channel, "%1.3f%s", phase, frozen ? " [frozen]" : "");
    sub_0c85090(channel, 0xff00ff00);

    uint64_t flags = m_flags;
    sub_0c84c70(channel,
                ", blend: %1.2f/%1.2f %s%s%s%s%s%s%s%s%s%s%s%s%s%s%s%s %s (%s) facing-diff: %0.3f\n",
                blend, blendTarget,
                (flags & 0x8) ? "Ap" : "",
                (flags & 0x20) ? "FFA" : "",
                (flags & 0x100) ? "-ProcApRot" : "",
                (flags & 0x2) ? "-Trans" : "",
                (flags & 0x10) ? "-AnimOnly" : "",
                (flags & 0x400) ? "-NoAdjustNavMap" : "",
                (flags & 0x200) ? "-NoAdjustGround" : "",
                (flags & 0x800) ? "-NoAdjustUpright" : "",
                (flags & 0x1000) ? "-NADNB" : "",
                (flags & 0x4000) ? "-OrientToFacing" : "",
                (flags & 0x8000) ? "-NoProcRot" : "",
                (flags & 0x40000) ? "-RagdollOnDeath" : "",
                (flags & 0x80000) ? "-AARA" : "",
                (flags & 0x800000000ull) ? "-Extrp" : "",
                "", "", "",
                flip ? "flip" : "norm",
                pDesc->m_10->m_facingDiff);
    sub_0c84c70(channel, "%s Phase Anim: %s\n", indent, "");

    if (m_flags & 0x1000000) {
        sub_0c85090(channel, 0xffff0000);
        sub_0c84c70(channel, "%s Warning: Multiple gesture tree overlays were attempted upon this state.\n", indent);
    }

    Unk_AnimSnapshotPrintCtx ctx;
    ctx.m_channel = channel;
    ctx.m_08 = p08;
    ctx.m_rootIndex = m_rootIndex;
    ctx.m_10 = pDesc->m_00;
    ctx.m_phase = phase;
    ctx.m_24 = a24;
    ctx.m_25 = a25;
    ctx.m_depth = depth + 1;
    ctx.m_2c = 1.0f;
    GetNodeByIndex(m_rootIndex)->DebugPrint(this, &ctx);
}

// @func 0x00a065f0 sym=_ZNK21Unk_AnimStateSnapshot14GetNodeByIndexEj
const Unk_AnimSnapshotNode* Unk_AnimStateSnapshot::GetNodeByIndex(uint32_t idx) const
{
    if (idx != (uint32_t)-1)
        return (const Unk_AnimSnapshotNode*)m_pHeap->GetNodeByIndex(idx);
    return &g_1725780;
}

// @func 0x00a06610
bool Unk_AnimStateSnapshot::HasLoopingAnim()
{
    Unk_AnimSnapshotNode* pRootNode = GetNodeByIndex(m_rootIndex);
    RECON_ASSERT(pRootNode, "pRootNode", ANIM_STATE_SNAPSHOT_FILE, "HasLoopingAnim", 0x8d);
    return pRootNode->HasLoopingAnim(this);
}

// @func 0x00a06690
void Unk_AnimStateSnapshot::sub_0a06690(uint32_t a, void* b, void* c)
{
    Unk_AnimSnapshotNode* pRootNode = GetNodeByIndex(m_rootIndex);
    if (pRootNode)
        pRootNode->sub_09c55c0(this, a, b, c);
}

// @func 0x00a066f0
// Clears both counters, lets the node tree fill them, then adds the second count times
// 40 bytes rounded up to the heap alignment to the first.  [I roles]
void Unk_AnimStateSnapshot::sub_0a066f0(uint32_t* pA, uint32_t* pB)
{
    *pA = 0;
    *pB = 0;
    GetNodeByIndex(m_rootIndex)->vf_d0(m_pHeap, pA, pB);
    uint32_t size = *pB * 40;
    uint32_t align = sub_0988990();
    *pA += (size + align - 1) & -align;
}

// @func 0x00a06770
void Unk_AnimStateSnapshot::sub_0a06770(void* pArg)
{
    GetNodeByIndex(m_rootIndex)->vf_c8(pArg, this);
}
