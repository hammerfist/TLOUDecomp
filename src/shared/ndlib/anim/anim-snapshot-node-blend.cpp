// shared/src/ndlib/anim/anim-snapshot-node-blend.cpp (TU 1081, 0x9c95a0..0x9cb07b, 35 functions).
// Reconstruction by o55-ndanim-5.  Path from the assert strings (__FILE__ passed with
// 'SnapshotAnimNodeBlend' and 'RefreshBreadth').
//
// AnimSnapshotNodeBlend [N: type record 0x1716438, parent AnimSnapshotNode, size 0x60]: the
// snapshot node that blends two child nodes (m_childA, m_childB, heap record indices) by
// m_blend.  Declared as Unk_AnimSnapshotNodeBlend in unk/anim-layer.h (vt_14eabc0).  Most slots
// forward to both children, weighting them by 1 - blend and blend; the command generator emits
// command 9 (blend two instances) between the children's commands.  SnapshotAnimNodeBlend builds
// the node from its DC description (type 0xb249ac72) and is registered in the anim node library
// by the static initialiser.
//
// The "Script ID mismatch" asserts with file '.\ndlib/script/script-manager.h' are the inlined
// ScriptManager::Eval (Unk_ScriptEvalChecked, unk/script.h).  The '%s' argument of the "Ran out of
// snapshot memory" message is the empty string 0x1156689 (compiled-out name [I]).
//
// Some slots look their children up with the const GetNodeByIndex (0xa065f0) and still call
// non-const slots: GetNodeConst below, as in anim-state-snapshot-step.cpp.
//
// Names with image evidence: SnapshotAnimNodeBlend, RefreshBreadth (assert function names; the
// latter is slot 0x68, kept as vf_68 because other files call it so), pNodeLs / pLeftNode /
// pRightNode (assert text).  Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/process.h"       // sub_0beb8e0, sub_0bebaa0, Unk_TypeRecordIsA, __cxa_atexit
#include "unk/ndlib-util.h"    // sub_0bedc00, Unk_TypeRecord
#include "unk/script.h"        // Unk_ScriptEvalChecked
#include "unk/startup.h"       // sub_0c84610, sub_0c84a70, g_1524d10
#include "unk/anim-layer.h"

#define ANIM_SNAPSHOT_NODE_BLEND_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-snapshot-node-blend.cpp"

static_assert(offsetof(Unk_AnimSnapshotNodeBlend, m_childA) == 0x28, "layout");
static_assert(offsetof(Unk_AnimSnapshotNodeBlend, m_mode) == 0x34, "layout");
static_assert(offsetof(Unk_AnimSnapshotNodeBlend, m_38) == 0x38, "layout");
static_assert(offsetof(Unk_AnimSnapshotNodeBlend, m_pBlendLambda) == 0x40, "layout");
static_assert(offsetof(Unk_AnimSnapshotNodeBlend, m_blend) == 0x48, "layout");
static_assert(offsetof(Unk_AnimNodeBlendDesc, m_2c) == 0x2c, "layout");
static_assert(sizeof(Unk_AnimEvalResult) == sizeof(Unk_AnimXform), "size");

inline void* operator new(size_t, void* p) noexcept { return p; }

enum
{
    kDcTypeBlendNode = 0xb249ac72,   // DC type of the description = node library key [V]
    kScriptIdBlend   = 0xcdfc7f1b,   // script id of the blend lambda [V]
};

static inline Unk_AnimSnapshotNode* GetNodeConst(const Unk_AnimStateSnapshot* pSnap, uint32_t idx)
{
    return const_cast<Unk_AnimSnapshotNode*>(pSnap->GetNodeByIndex(idx));
}

static inline Unk_AnimSnapshotNode* GetHeapNode(const Unk_SnapshotNodeHeap* pHeap, uint32_t idx)
{
    return (Unk_AnimSnapshotNode*)pHeap->GetNodeByIndex(idx);
}

// x clamped to [0, 1]; a NaN gives 1 (vcmpless / vcmpnless selects).
static inline float Clamp01(float x)
{
    return !(x <= 1.0f) ? 1.0f : (0.0f <= x ? x : 0.0f);
}

// a & ~b is not empty.
static inline bool HasBitsNotIn(const Unk_AnimValidBits& a, const Unk_AnimValidBits& b)
{
    return ((a.m_bits[0] & ~b.m_bits[0]) | (a.m_bits[1] & ~b.m_bits[1])) != 0;
}

// Command 9 (6 words): blend instances a and b into out.
static inline void CmdBlend(Unk_AnimCmdList* pList, uint32_t a, uint32_t b, uint32_t out, uint32_t mode, float f)
{
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 9, 6);
    w[n + 1] = a;
    w[n + 2] = b;
    w[n + 3] = out;
    w[n + 4] = mode;
    *(float*)&w[n + 5] = f;
    pList->m_numWords = n + 6;
    uint32_t m = pList->m_maxInstance;
    m = m > a ? m : a;
    m = m > b ? m : b;
    m = m > out ? m : out;
    pList->m_maxInstance = m;
}

// @func 0x009c95a0 sym=_ZL11sub_09c95a0PcmPKcz
// @func 0x009c9660 sym=_ZL11sub_09c9660PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09c95a0, sub_09c9660)

// @func 0x009c9780 sym=_ZL33AnimSnapshotNodeBlend_TypeFactoryPvS_
// Name: DB 'AnimSnapshotNodeBlend::$TypeFactory' [string-evidence].  a points at the record
// index (CreateFromTypeId); the constructor is inlined.
__attribute__((used)) static void* AnimSnapshotNodeBlend_TypeFactory(void* a, void* pMem)
{
    if (pMem == NULL)
        pMem = operator new(0x60);
    return new (pMem) Unk_AnimSnapshotNodeBlend(StringToStringId("AnimSnapshotNodeBlend", true), kDcTypeBlendNode,
                                                *(uint32_t*)a);
}

// @func 0x009c9810
// Stores a string id (out-of-line copy of an inline helper, also called from other TUs [I]).
void sub_09c9810(uint32_t* pOut, uint32_t value)
{
    *pOut = value;
}

// @func 0x009c9820
// Builds a blend node from its description.  A description whose blend is evaluated at build time
// (+0x2c) and comes out <= 0 builds only the first child; otherwise a blend node is allocated and
// initialised by slot 0x50.  Returns the node index, -1 when the heap is full.
uint32_t SnapshotAnimNodeBlend(Unk_AnimStateSnapshot* pSnapshot, const Unk_AnimNodeDesc* pDesc,
                               Unk_AnimSnapshotBuildCtx* pCtx, Unk_AnimSnapshotBuildOut* pOut)
{
    const Unk_AnimNodeBlendDesc* pNodeLs = (const Unk_AnimNodeBlendDesc*)pDesc;
    RECON_ASSERT(pNodeLs->m_dcType == kDcTypeBlendNode, "pNodeLs->m_dcType == StringId(0xb249ac72U)",
                 ANIM_SNAPSHOT_NODE_BLEND_FILE, "SnapshotAnimNodeBlend", 0x2f3);
    RECON_ASSERT(pSnapshot->m_pHeap, "pSnapshot->m_pSnapshotHeap", ANIM_SNAPSHOT_NODE_BLEND_FILE,
                 "SnapshotAnimNodeBlend", 0x2f4);

    uint32_t index = (uint32_t)-1;
    uint32_t typeId = g_172a850.GetTypeId(pNodeLs->m_dcType);
    float blend = 0.0f;
    if (pNodeLs->m_2c)
    {
        if (pNodeLs->m_pBlendLambda)
        {
            Unk_AnimStateDesc desc = *pCtx->m_pDesc;
            Unk_ScriptValue argv[3];
            argv[0].m_ptr = &desc;
            argv[1].m_u64 = 0;
            argv[1].m_i32 = 0;
            argv[2].m_u64 = pSnapshot->m_flip;
            blend = Unk_ScriptEvalChecked(pNodeLs->m_pBlendLambda, kScriptIdBlend, 3, argv).m_float;
        }
        blend = Clamp01(blend);
        if (!(0.0f < blend) && pNodeLs->m_2c)
        {
            Unk_AnimSnapshotBuildCtx ctx = *pCtx;
            if (pNodeLs->m_flags & 0x40)
            {
                ctx.m_pOverlay = NULL;
                ctx.m_08 = NULL;
            }
            index = pSnapshot->sub_09cf4d0(pNodeLs->m_pChildA, &ctx, pOut);
            return index;
        }
    }

    Unk_AnimSnapshotNode* pNode = (Unk_AnimSnapshotNode*)pSnapshot->m_pHeap->AllocNode(typeId, &index);
    if (pNode && Unk_TypeRecordIsA(pNode->m_pType, &g_1716438))
    {
        Unk_AnimSnapshotNodeBlend* pBlend = (Unk_AnimSnapshotNodeBlend*)pNode;
        pBlend->vf_50(pSnapshot, pDesc, pCtx, pOut);
        if (pNodeLs->m_2c)
        {
            pBlend->m_pBlendLambda = NULL;
            pBlend->m_blend = blend;
        }
    }
    else
    {
        static const char kMsg[] = "Ran out of snapshot memory creating new snapshot node for '%s'\n";
        sub_0bedc00(kMsg, "");
        sub_0c84610(6);
        sub_0c84a70(kMsg, "");
        index = (uint32_t)-1;
    }
    return index;
}

// @func 0x009c9b00
// The node as a blend node, NULL when it is not one (type record is-a test).
Unk_AnimSnapshotNodeBlend* sub_09c9b00(const Unk_AnimSnapshotNode* pNode)
{
    if (!pNode)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(pNode->m_pType, &g_1716438))
        return (Unk_AnimSnapshotNodeBlend*)pNode;
    return NULL;
}

// @func 0x009c9b40
// Byte-identical copy of sub_09c9b00 (a second overload or instantiation [I]).
Unk_AnimSnapshotNodeBlend* sub_09c9b40(const Unk_AnimSnapshotNode* pNode)
{
    if (!pNode)
        return NULL;
    // Q14: Spell out the type check to match the return sequence.
    if (Unk_TypeRecordIsA(pNode->m_pType, &g_1716438))
        return (Unk_AnimSnapshotNodeBlend*)pNode;
    return NULL;
}

// @func 0x009c9b80 sym=_ZN25Unk_AnimSnapshotNodeBlendC2Ejjj
Unk_AnimSnapshotNodeBlend::Unk_AnimSnapshotNodeBlend(uint32_t typeId, uint32_t dcType, uint32_t index)
    : Unk_AnimSnapshotNode(typeId, dcType, index), m_childA((uint32_t)-1), m_childB((uint32_t)-1), m_flags(0),
      m_mode(1), m_38(false), m_pBlendLambda(NULL), m_blend(0.0f)
{
}

// @func 0x009c9bd0
// Initialises the node from its description and builds both children.
void Unk_AnimSnapshotNodeBlend::vf_50(Unk_AnimStateSnapshot* pSnap, const Unk_AnimNodeDesc* pDesc,
                                      Unk_AnimSnapshotBuildCtx* pCtx, Unk_AnimSnapshotBuildOut* pOut)
{
    const Unk_AnimNodeBlendDesc* pNodeLs = (const Unk_AnimNodeBlendDesc*)pDesc;
    Unk_AnimSnapshotBuildCtx ctx = *pCtx;
    if (pNodeLs->m_flags & 0x40)
    {
        ctx.m_pOverlay = NULL;
        ctx.m_08 = NULL;
    }
    m_childA = (uint32_t)-1;
    m_childB = (uint32_t)-1;
    m_flags = pNodeLs->m_flags;
    m_38 = pNodeLs->m_2c;
    m_pBlendLambda = pNodeLs->m_pBlendLambda;
    m_blend = pNodeLs->m_blend;
    m_childA = pSnap->sub_09cf4d0(pNodeLs->m_pChildA, &ctx, pOut);
    m_childB = pSnap->sub_09cf4d0(pNodeLs->m_pChildB, &ctx, pOut);
}

// @func 0x009c9c80
// Both children's slot 0x58; refreshes the blend mode (forced to 1 by flag 0x10).
bool Unk_AnimSnapshotNodeBlend::vf_58(Unk_AnimStateSnapshot* pSnap)
{
    bool a = GetNodeConst(pSnap, m_childA)->vf_58(pSnap);
    bool b = GetNodeConst(pSnap, m_childB)->vf_58(pSnap);
    uint32_t mode = sub_09c9d60(pSnap);
    if (m_flags & 0x10)
        mode = 1;
    m_mode = mode;
    return a & b;
}

// @func 0x009c9d60
// Blend mode from the children's slot 0x98: 6 when both report true, 2 when only the second
// does, else 1.  (Out-of-line copy; inlined into vf_58.)
uint32_t Unk_AnimSnapshotNodeBlend::sub_09c9d60(Unk_AnimStateSnapshot* pSnap)
{
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    bool a = pA->vf_98(pSnap);
    bool b = pB->vf_98(pSnap);
    uint32_t mode = (a && b) ? 6 : 1;
    if (!a && b)
        mode = 2;
    return mode;
}

// @func 0x009c9de0
// Re-evaluates the blend lambda (unless flag 0x80; with flag 0x20 only when `a`), clamps it
// to [0, 1] and steps the children; the second child is skipped while |blend| < 0.0001.
bool Unk_AnimSnapshotNodeBlend::vf_60(Unk_AnimStateSnapshot* pSnap, bool a, void* pArg, float f)
{
    uint8_t flags = m_flags;
    float blend = m_blend;
    if (!(flags & 0x80) && (!(flags & 0x20) || a))
    {
        if (m_pBlendLambda)
        {
            Unk_AnimStateDesc desc = *(const Unk_AnimStateDesc*)pArg;
            Unk_ScriptValue argv[3];
            argv[0].m_ptr = &desc;
            argv[1].m_u64 = 0;
            argv[1].m_float = f;
            argv[2].m_u64 = pSnap->m_flip;
            blend = Unk_ScriptEvalChecked(m_pBlendLambda, kScriptIdBlend, 3, argv).m_float;
        }
        blend = Clamp01(blend);
        m_blend = blend;
    }
    float absBlend = fabsf(blend);
    Unk_AnimSnapshotNode* pA = GetNodeConst(pSnap, m_childA);
    if (0.0001f > absBlend)
    {
        pA->vf_60(pSnap, a, pArg, f);
    }
    else
    {
        Unk_AnimSnapshotNode* pB = GetNodeConst(pSnap, m_childB);
        pA->vf_60(pSnap, a, pArg, f);
        pB->vf_60(pSnap, a, pArg, f);
    }
    return true;
}

// @func 0x009c9fd0
// Name: RefreshBreadth [string-evidence: assert function name].  Breadth of the subtree: the
// larger child's, or the smaller one's plus 1 (2 with flag 0x08) when that is larger.  Flag 0x02
// records that the first child is the smaller one.
uint8_t Unk_AnimSnapshotNodeBlend::vf_68(Unk_AnimStateSnapshot* pSnap)
{
    Unk_AnimSnapshotNode* pLeftNode = GetNodeConst(pSnap, m_childA);
    Unk_AnimSnapshotNode* pRightNode = GetNodeConst(pSnap, m_childB);
    RECON_ASSERT(pLeftNode, "pLeftNode", ANIM_SNAPSHOT_NODE_BLEND_FILE, "RefreshBreadth", 0x84);
    RECON_ASSERT(pRightNode, "pRightNode", ANIM_SNAPSHOT_NODE_BLEND_FILE, "RefreshBreadth", 0x85);
    uint8_t left = pLeftNode->vf_68(pSnap);
    uint8_t right = pRightNode->vf_68(pSnap);
    uint8_t flags = m_flags;
    uint8_t extra = ((flags >> 3) & 1) + 1;
    uint8_t breadth;
    if (left < right)
    {
        uint8_t t = left + extra;
        breadth = t >= right ? t : right;
        flags |= 2;
    }
    else
    {
        uint8_t t = right + extra;
        breadth = t >= left ? t : left;
        flags &= ~2;
    }
    m_flags = flags;
    return breadth;
}

// @func 0x009ca0e0
void Unk_AnimSnapshotNodeBlend::vf_70(Unk_AnimStateSnapshot* pSnap, void* pArg, float f)
{
    GetNodeConst(pSnap, m_childA)->vf_70(pSnap, pArg, f);
    GetNodeConst(pSnap, m_childB)->vf_70(pSnap, pArg, f);
}

// @func 0x009ca150
// Emits the children's commands into `instance` and `instance + 1` (larger subtree first: flag
// 0x02 swaps them) and a blend command into `instance`, between the context's pre and post
// callbacks.  With pCtx->m_18 a blend of ~0 emits only the first child and a blend of ~1 only the
// second (when the mode allows it, the first child's channels are all present in the second and
// the first child's slot 0xa0 agrees).  The debug flag g_1524d10[0x31] zeroes the blend of modes
// 2 and 6.
void Unk_AnimSnapshotNodeBlend::GenerateAnimCommands(Unk_AnimStateSnapshot* pSnap, Unk_AnimCmdList* pList,
                                                     uint32_t instance, Unk_AnimSnapshotCmdContext* pCtx)
{
    uint32_t mode = m_mode;
    float blend = m_blend;
    float debugBlend = (mode | 4) == 6 ? 0.0f : blend;
    if (g_1524d10[0x31])
        blend = debugBlend;

    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    Unk_AnimValidBits validA = pA->GetValidBits(pSnap, pCtx->m_14);
    Unk_AnimValidBits validB = pB->GetValidBits(pSnap, pCtx->m_14);
    bool missingInB = HasBitsNotIn(validA, validB);

    if (pCtx->m_18)
    {
        if (0.0001f > fabsf(blend))
        {
            pA->GenerateAnimCommands(pSnap, pList, instance, pCtx);
            return;
        }
        if ((mode | 4) != 6 && 0.0001f > fabsf(blend + -1.0f) && !missingInB && pA->vf_a0(pSnap))
        {
            pB->GenerateAnimCommands(pSnap, pList, instance, pCtx);
            return;
        }
    }

    uint32_t second = instance + 1;
    if (!(m_flags & 2))
    {
        pA->GenerateAnimCommands(pSnap, pList, instance, pCtx);
        pB->GenerateAnimCommands(pSnap, pList, second, pCtx);
        if (pCtx->m_callback.m_00)
            ((Unk_AnimBlendCmdCallbackFn)pCtx->m_callback.m_00)(pCtx, pList, this, instance, second, instance, mode);
        CmdBlend(pList, instance, second, instance, mode, blend);
        // The post callback (+0x30) is guarded by the pre callback (+0x28) on this path; the swapped
        // path below tests +0x30 itself.  Kept as in the original [V 0x9ca36e / 0x9ca543].
        if (pCtx->m_callback.m_00)
            ((Unk_AnimBlendCmdCallbackFn)pCtx->m_callback.m_08)(pCtx, pList, this, instance, second, instance, mode);
    }
    else
    {
        pB->GenerateAnimCommands(pSnap, pList, instance, pCtx);
        pA->GenerateAnimCommands(pSnap, pList, second, pCtx);
        if (pCtx->m_callback.m_00)
            ((Unk_AnimBlendCmdCallbackFn)pCtx->m_callback.m_00)(pCtx, pList, this, second, instance, instance, mode);
        CmdBlend(pList, second, instance, instance, mode, blend);
        if (pCtx->m_callback.m_08)
            ((Unk_AnimBlendCmdCallbackFn)pCtx->m_callback.m_08)(pCtx, pList, this, second, instance, instance, mode);
    }
}

// @func 0x009ca570
// Forwards slot 0x100 with the weights 1 - blend and blend; outside mode 2 the first child keeps
// the full weight when it has channels the second lacks.
void Unk_AnimSnapshotNodeBlend::vf_100(Unk_AnimStateSnapshot* pSnap, void* pArg, float f)
{
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    float fA = f;
    if (m_mode != 2)
    {
        float blend = m_blend;
        Unk_AnimValidBits validA = pA->GetValidBits(pSnap, 0);
        Unk_AnimValidBits validB = pB->GetValidBits(pSnap, 0);
        if (HasBitsNotIn(validA, validB))
            fA = f;
        else
            fA = (1.0f - blend) * f;
    }
    pA->vf_100(pSnap, pArg, fA);
    pB->vf_100(pSnap, pArg, f * m_blend);
}

// @func 0x009ca660
// Releases both children, then the node itself.
void Unk_AnimSnapshotNodeBlend::vf_80(Unk_SnapshotNodeHeap* pHeap)
{
    Unk_AnimSnapshotNode* pA = GetHeapNode(pHeap, m_childA);
    Unk_AnimSnapshotNode* pB = GetHeapNode(pHeap, m_childB);
    pA->vf_80(pHeap);
    pB->vf_80(pHeap);
    Unk_AnimSnapshotNode::vf_80(pHeap);
}

// @func 0x009ca6d0
// Union of the children's valid bits.
Unk_AnimValidBits Unk_AnimSnapshotNodeBlend::GetValidBits(Unk_AnimStateSnapshot* pSnap, uint32_t arg)
{
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    Unk_AnimValidBits a = pA->GetValidBits(pSnap, arg);
    Unk_AnimValidBits b = pB->GetValidBits(pSnap, arg);
    Unk_AnimValidBits result;
    result.m_bits[0] = a.m_bits[0] | b.m_bits[0];
    result.m_bits[1] = a.m_bits[1] | b.m_bits[1];
    return result;
}

// @func 0x009ca760
bool Unk_AnimSnapshotNodeBlend::vf_98(Unk_AnimStateSnapshot* pSnap)
{
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    bool a = pA->vf_98(pSnap);
    bool b = pB->vf_98(pSnap);
    return b & a;
}

// @func 0x009ca7c0
bool Unk_AnimSnapshotNodeBlend::HasLoopingAnim(Unk_AnimStateSnapshot* pSnap)
{
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    return pA->HasLoopingAnim(pSnap) || pB->HasLoopingAnim(pSnap);
}

// @func 0x009ca820
// Forwards with the weights 1 - blend and blend; only the first child while |blend| < 0.0001.
void Unk_AnimSnapshotNodeBlend::vf_b0(Unk_AnimStateSnapshot* pSnap, Unk_AnimPhaseCtx* pCtx, float f)
{
    float absBlend = fabsf(m_blend);
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    if (0.0001f > absBlend)
    {
        pA->vf_b0(pSnap, pCtx, f);
        return;
    }
    pA->vf_b0(pSnap, pCtx, (1.0f - m_blend) * f);
    pSnap->GetNodeByIndex(m_childB)->vf_b0(pSnap, pCtx, f * m_blend);
}

// True when the second child takes part in an evaluation (flags 0x04 / 0x01, the key's +0x10
// word, the context's m_1d) [V 0x9ca94c].  UNRESOLVED: what m_key.m_00 points to.
static inline bool UseSecondChild(uint8_t flags, const Unk_AnimEvalCtx* pCtx)
{
    if (!(flags & 4) && ((flags & 1) | *(const uint32_t*)((const uint8_t*)pCtx->m_key.m_00 + 0x10)) != 0)
        return true;
    return pCtx->m_1d;
}

// @func 0x009ca8e0
// Evaluates the first child; when the second one takes part and |blend| >= 0.0001, blends both
// results (sub_09f5460 when snapshot flag bit 38 is set, else sub_09f53d0).
bool Unk_AnimSnapshotNodeBlend::vf_b8(Unk_AnimStateSnapshot* pSnap, Unk_AnimEvalResult* pResult,
                                      Unk_AnimEvalCtx* pCtx, bool b, void* pArg)
{
    Unk_AnimEvalResult resultA;
    bool ok = pSnap->GetNodeByIndex(m_childA)->vf_b8(pSnap, &resultA, pCtx, b, pArg);
    if (UseSecondChild(m_flags, pCtx) && !(0.0001f > fabsf(m_blend)))
    {
        Unk_AnimEvalResult resultB;
        if (pSnap->GetNodeByIndex(m_childB)->vf_b8(pSnap, &resultB, pCtx, b, pArg))
        {
            if (pSnap->m_flags & (1ull << 38))
                sub_09f5460((Unk_AnimXform*)pResult, (Unk_AnimXform*)&resultA, (Unk_AnimXform*)&resultB, m_blend);
            else
                sub_09f53d0((Unk_AnimXform*)pResult, (Unk_AnimXform*)&resultA, (Unk_AnimXform*)&resultB, m_blend);
            return true;
        }
    }
    *pResult = resultA;
    return ok;
}

// @func 0x009caa50
// As vf_b8, through slot 0xc0.
bool Unk_AnimSnapshotNodeBlend::vf_c0(Unk_AnimStateSnapshot* pSnap, Unk_AnimEvalResult* pResult,
                                      Unk_AnimEvalCtx* pCtx, bool b)
{
    Unk_AnimEvalResult resultA;
    bool ok = pSnap->GetNodeByIndex(m_childA)->vf_c0(pSnap, &resultA, pCtx, b);
    if (UseSecondChild(m_flags, pCtx) && !(0.0001f > fabsf(m_blend)))
    {
        Unk_AnimEvalResult resultB;
        if (pSnap->GetNodeByIndex(m_childB)->vf_c0(pSnap, &resultB, pCtx, b))
        {
            if (pSnap->m_flags & (1ull << 38))
                sub_09f5460((Unk_AnimXform*)pResult, (Unk_AnimXform*)&resultA, (Unk_AnimXform*)&resultB, m_blend);
            else
                sub_09f53d0((Unk_AnimXform*)pResult, (Unk_AnimXform*)&resultA, (Unk_AnimXform*)&resultB, m_blend);
            return true;
        }
    }
    *pResult = resultA;
    return ok;
}

// @func 0x009cab90
// Empty in this build.
void Unk_AnimSnapshotNodeBlend::DebugPrint(Unk_AnimStateSnapshot* pSnap, Unk_AnimSnapshotPrintCtx* pCtx)
{
    (void)pSnap;
    (void)pCtx;
}

// @func 0x009caba0
void Unk_AnimSnapshotNodeBlend::vf_e0()
{
}

// @func 0x009cabb0
// This node, else the first match below the first child, else below the second.
Unk_AnimSnapshotNode* Unk_AnimSnapshotNodeBlend::vf_e8(Unk_AnimStateSnapshot* pSnap, uint32_t typeId)
{
    Unk_AnimSnapshotNode* pFound = Unk_AnimSnapshotNode::vf_e8(pSnap, typeId);
    if (pFound)
        return pFound;
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    if (pA)
    {
        pFound = pA->vf_e8(pSnap, typeId);
        if (pFound)
            return pFound;
    }
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    if (pB)
    {
        pFound = pB->vf_e8(pSnap, typeId);
        if (pFound)
            return pFound;
    }
    return NULL;
}

// @func 0x009cac30
// Visits this node, then the children with the weights (1 - blend) * w and blend * w.
void Unk_AnimSnapshotNodeBlend::vf_f0(const Unk_AnimStateSnapshot* pSnap, uint32_t typeId, Unk_AnimNodeVisitFn fn,
                                      void* pCtx, float weight) const
{
    Unk_AnimSnapshotNode::vf_f0(pSnap, typeId, fn, pCtx, weight);
    float blend = m_blend;
    const Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    if (pA)
        pA->vf_f0(pSnap, typeId, fn, pCtx, (1.0f - blend) * weight);
    const Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    if (pB)
        pB->vf_f0(pSnap, typeId, fn, pCtx, blend * weight);
}

// @func 0x009cacf0
void Unk_AnimSnapshotNodeBlend::vf_f8(Unk_AnimStateSnapshot* pSnap, uint32_t typeId, Unk_AnimNodeVisitMutFn fn,
                                      void* pCtx, float weight)
{
    Unk_AnimSnapshotNode::vf_f8(pSnap, typeId, fn, pCtx, weight);
    float blend = m_blend;
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    if (pA)
        pA->vf_f8(pSnap, typeId, fn, pCtx, (1.0f - blend) * weight);
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    if (pB)
        pB->vf_f8(pSnap, typeId, fn, pCtx, blend * weight);
}

// @func 0x009cadb0
// Copies the node into pDst, then its children (looked up in pSrc), and links the copies.
uint32_t Unk_AnimSnapshotNodeBlend::Clone(Unk_SnapshotNodeHeap* pDst, Unk_SnapshotNodeHeap* pSrc)
{
    uint32_t index = Unk_AnimSnapshotNode::Clone(pDst, pSrc);
    Unk_AnimSnapshotNodeBlend* pNew = (Unk_AnimSnapshotNodeBlend*)pDst->GetNodeByIndex(index);
    pNew->m_childA = GetHeapNode(pSrc, m_childA)->Clone(pDst, pSrc);
    pNew->m_childB = GetHeapNode(pSrc, m_childB)->Clone(pDst, pSrc);
    return index;
}

// @func 0x009cae40
// Counts this node, then both children.
void Unk_AnimSnapshotNodeBlend::vf_d0(Unk_SnapshotNodeHeap* pHeap, uint32_t* pA, uint32_t* pB)
{
    Unk_AnimSnapshotNode::vf_d0(pHeap, pA, pB);
    GetHeapNode(pHeap, m_childA)->vf_d0(pHeap, pA, pB);
    GetHeapNode(pHeap, m_childB)->vf_d0(pHeap, pA, pB);
}

// @func 0x009caeb0
// Collects the children's results and lets the combiner (pArg, its slot 0x18) merge them with
// the blend; with flag 0x04 only the first child's result is returned.
void* Unk_AnimSnapshotNodeBlend::vf_c8(void* pArg, Unk_AnimStateSnapshot* pSnap)
{
    Unk_AnimSnapshotNodeCombiner* pCombiner = (Unk_AnimSnapshotNodeCombiner*)pArg;
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    void* a = NULL;
    if (pA)
        a = pA->vf_c8(pArg, pSnap);
    if (m_flags & 4)
        return a;
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    void* b = NULL;
    if (pB)
        b = pB->vf_c8(pArg, pSnap);
    return pCombiner->vf_18(a, b, m_blend);
}

// @func 0x009caf50
bool Unk_AnimSnapshotNodeBlend::vf_a0(Unk_AnimStateSnapshot* pSnap)
{
    Unk_AnimSnapshotNode* pA = pSnap->GetNodeByIndex(m_childA);
    Unk_AnimSnapshotNode* pB = pSnap->GetNodeByIndex(m_childB);
    return pA->vf_a0(pSnap) && pB->vf_a0(pSnap);
}

// @func 0x009cafb0
// @func 0x009cafc0 sym=_ZN25Unk_AnimSnapshotNodeBlendD0Ev
Unk_AnimSnapshotNodeBlend::~Unk_AnimSnapshotNodeBlend()
{
}

// ===========================================================================
// Static initialiser (0x9cafd0): type "AnimSnapshotNodeBlend" (parent "AnimSnapshotNode", size
// 0x60) and the node library entry key 0xb249ac72 -> SnapshotAnimNodeBlend.
// ===========================================================================
static const char kAnimSnapshotNodeBlendName[] = "AnimSnapshotNodeBlend";

// Object passed as the (unused) first argument of the library registration (.bss 0x17164c8).
// UNRESOLVED: its type and size.
static uint8_t g_17164c8[8];

// @func 0x009cafd0 sym=_GLOBAL__sub_I_anim_snapshot_node_blend.cpp
static void RegisterAnimSnapshotNodeBlendType()
{
    uint32_t id = StringToStringId(kAnimSnapshotNodeBlendName, true);
    uint32_t parentId = StringToStringId("AnimSnapshotNode", true);
    sub_0beb8e0(&g_1716438, (void*)kAnimSnapshotNodeBlendName, id, AnimSnapshotNodeBlend_TypeFactory, 0x60,
                parentId);
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1716438, g_1520448);

    uint32_t typeId = StringToStringId(kAnimSnapshotNodeBlendName, true);
    uint32_t key;
    sub_09c9810(&key, kDcTypeBlendNode);
    sub_09f4a40(g_17164c8, typeId, key, (void*)SnapshotAnimNodeBlend);
}
static struct Unk_Init1081 { Unk_Init1081() { RegisterAnimSnapshotNodeBlendType(); } } s_init1081;

Unk_TypeRecord g_1716438;
