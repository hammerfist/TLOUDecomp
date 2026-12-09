// shared/src/ndlib/anim/anim-state-snapshot-step.cpp (TU 1085, 0x9cedc0..0x9d013b, 20 functions).
// Reconstruction by o55-ndanim-3.  Path from the assert strings (__FILE__ passed with
// 'SnapshotAnimState', 'TransformState', 'RefreshPhasesAndBlends', 'StepNodes', 'Evaluate',
// 'EvaluateDelta').
//
// Building and stepping an Unk_AnimStateSnapshot (unk/anim-layer.h): SnapshotAnimState copies
// a 0x70-byte DC state record into the snapshot, applies the tree table's per-state override,
// evaluates the anim-name and flip lambdas, builds the snapshot node tree from the state's node
// description (sub_09cf4d0, recursive) and wraps it in blend nodes for the overlay entries
// (TransformState).  The remaining functions forward to the root node's virtual functions.
//
// The "Script ID mismatch" asserts with file '.\ndlib/script/script-manager.h' are the inlined
// ScriptManager::Eval (Unk_ScriptEvalChecked, unk/script.h).  The '%s' arguments of those
// asserts and of the "Ran out of snapshot memory" message are the empty string 0x1156c2d
// (a string-id-to-text helper compiled out in this build [I]).
#include <stddef.h>
#include <stdint.h>

#include <math.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/script.h"        // EvalEx, Unk_ScriptEvalChecked, sub_0bc4820
#include "unk/startup.h"       // sub_0c84610, sub_0c84a70
#include "unk/ndlib-util.h"    // sub_0bedc00
#include "unk/anim-layer.h"

#define ANIM_STATE_SNAPSHOT_STEP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-state-snapshot-step.cpp"

static_assert(sizeof(Unk_AnimStateDesc) == 0x30, "size");
static_assert(sizeof(Unk_AnimNodeDesc) == 0x28, "size");
static_assert(sizeof(Unk_AnimSnapshotBuildCtx) == 0x28, "size");
static_assert(sizeof(Unk_AnimEvalCtx) == 0x20, "size");
static_assert(sizeof(Unk_AnimPhaseCtx) == 0x28, "size");
static_assert(offsetof(Unk_AnimStateSnapshot, m_animKey) == 0x78, "layout");
static_assert(offsetof(Unk_AnimStateSnapshot, m_pHeap) == 0x90, "layout");
static_assert(offsetof(Unk_AnimSnapshotNodeBlend, m_childA) == 0x28, "layout");
static_assert(offsetof(Unk_AnimSnapshotNodeBlend, m_blend) == 0x48, "layout");
static_assert(offsetof(Unk_AnimOverlayEntry, m_type) == 0x20, "layout");

// Node kinds of the node library [V]; names are placeholders.
enum
{
    kAnimNodeIndirect = 0x1c3f471c,   // the node description's lambda picks the description
    kAnimNodeBlend    = 0xdd66b2a9,   // blend node inserted for overlay entries
    kAnimNodeAnim     = 0xef949d7d,   // description built for an overlay entry without one [I]
};

// Script ids checked by the inlined ScriptManager::Eval [V].
enum
{
    kScriptIdAnimName = 0x54fbf9ea,
    kScriptIdFlip     = 0x7158e004,
    kScriptIdNodeDesc = 0xf5b7af36,
    kScriptIdBlend    = 0xcdfc7f1b,
    kScriptIdMapKey   = 0x01c4c042,
};

// The callers use the const overload of GetNodeByIndex (0xa065f0) and then call non-const
// virtual functions on the node.
static inline Unk_AnimSnapshotNode* GetNodeConst(const Unk_AnimStateSnapshot* pSnap, uint32_t idx)
{
    return const_cast<Unk_AnimSnapshotNode*>(pSnap->GetNodeByIndex(idx));
}

// @func 0x009cedc0 sym=_ZL11sub_09cedc0PcmPKcz
// @func 0x009cee80 sym=_ZL11sub_09cee80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09cedc0, sub_09cee80)

// @func 0x009cefa0
// Blend node flags (+0x30) for an overlay entry's flags (+0x21): bit 3 kept, then 1 when
// bit 4 is set, otherwise 4.
uint8_t sub_09cefa0(uint8_t flags)
{
    return (flags & 8) | ((flags & 0x10) ? 1 : 4);
}

// @func 0x009cefc0
// Snapshot flags for an overlay entry's flags: bit 0 becomes bit 28.
uint64_t sub_09cefc0(uint32_t flags)
{
    return (uint64_t)(flags & 1) << 28;
}

// @func 0x009cefd0
void Unk_AnimStateSnapshot::SnapshotAnimState(const Unk_AnimTreeKeyRecord* pState, const Unk_AnimTreeTable* pTreeTable,
                                              Unk_AnimOverlay* pOverlay, Unk_AnimOverlay* pOverlay2,
                                              const Unk_AnimTable* pTable, const Unk_AnimStateDesc* pDesc)
{
    // INFERRED: the record has the layout of the snapshot's first 0x70 bytes (copied member
    // by member: +0x00, +0x08, +0x0c, +0x10..+0x1f, +0x20, +0x24, +0x68, +0x28..+0x67).
    const Unk_AnimStateSnapshot* pSrc = reinterpret_cast<const Unk_AnimStateSnapshot*>(pState);
    m_00            = pSrc->m_00;
    m_08            = pSrc->m_08;
    m_0c            = pSrc->m_0c;
    m_10            = pSrc->m_10;
    m_pNodeDesc     = pSrc->m_pNodeDesc;
    m_animName      = pSrc->m_animName;
    m_24            = pSrc->m_24;
    m_pMapKeyLambda = pSrc->m_pMapKeyLambda;
    m_mapValue      = pSrc->m_mapValue;
    m_38            = pSrc->m_38;
    m_40            = pSrc->m_40;
    m_48            = pSrc->m_48;
    m_pFlipLambda   = pSrc->m_pFlipLambda;
    m_58            = pSrc->m_58;
    m_pAnimLambda   = pSrc->m_pAnimLambda;
    m_flags         = pSrc->m_flags;

    if (pTreeTable)
        sub_09cf380((const Unk_AnimStateOverride*)pTreeTable->Lookup(pState->m_key));

    uint32_t animName;
    if (m_pAnimLambda)
    {
        Unk_AnimStateDesc desc = *pDesc;
        Unk_ScriptValue argv[2];
        argv[0].m_ptr = this;
        argv[1].m_ptr = &desc;
        animName = Unk_ScriptEvalChecked(m_pAnimLambda, kScriptIdAnimName, 2, argv).m_u32;
    }
    else
    {
        animName = m_animName;
    }

    bool flip = sub_09cf400(pDesc);
    m_flip = flip;

    Unk_AnimSnapshotBuildCtx ctx = {};
    ctx.m_pOverlay = pOverlay;
    ctx.m_08       = pOverlay2;
    ctx.m_pTable   = pTable;
    ctx.m_pDesc    = pDesc;
    ctx.m_flip     = flip;
    Unk_AnimSnapshotBuildOut out;
    out.m_00    = 0;
    out.m_flags = 0;
    m_rootIndex = sub_09cf4d0(m_pNodeDesc, &ctx, &out);
    m_pNodeDesc = NULL;
    m_flags |= out.m_flags;
    m_40 = out.m_00 ? out.m_00 : m_40;

    if (pOverlay)
        TransformState(&ctx);

    Unk_AnimSnapshotNode* pRootSnapshotNode = GetNodeConst(this, m_rootIndex);
    RECON_ASSERT(pRootSnapshotNode, "pRootSnapshotNode", ANIM_STATE_SNAPSHOT_STEP_FILE, "SnapshotAnimState", 0x78);
    pRootSnapshotNode->vf_68(this);

    if (pOverlay)
        animName = sub_09eee70(pOverlay, animName);
    m_animKey = sub_09d81d0(pTable, animName);
}

// @func 0x009cf380
// Applies a tree-table override record (inlined into SnapshotAnimState).
void Unk_AnimStateSnapshot::sub_09cf380(const Unk_AnimStateOverride* pOverride)
{
    if (!pOverride)
        return;
    if (pOverride->m_pNodeDesc)
        m_pNodeDesc = pOverride->m_pNodeDesc;
    uint32_t mask = pOverride->m_mask;
    if (mask & 1)
        m_animName = pOverride->m_animName;
    m_flags = (m_flags | pOverride->m_setFlags) & ~pOverride->m_clearFlags;
    if (mask & 0x100)
        m_flags = pOverride->m_flags;
    m_flags |= pOverride->m_addFlags;
    if (mask & 4)
        m_40 = pOverride->m_40;
    if (mask & 8)
        m_48 = pOverride->m_48;
    if (mask & 0x10)
        m_pFlipLambda = pOverride->m_pFlipLambda;
    if (mask & 2)
        m_pAnimLambda = pOverride->m_pAnimLambda;
}

// @func 0x009cf400
// Value of the flip lambda (false without one).  Inlined into SnapshotAnimState.
bool Unk_AnimStateSnapshot::sub_09cf400(const Unk_AnimStateDesc* pDesc)
{
    if (!m_pFlipLambda)
        return false;
    Unk_AnimStateDesc desc = *pDesc;
    Unk_ScriptValue argv[2];
    argv[0].m_ptr = this;
    argv[1].m_ptr = &desc;
    return Unk_ScriptEvalChecked(m_pFlipLambda, kScriptIdFlip, 2, argv).m_u32 != 0;
}

// @func 0x009cf4d0
// Builds the snapshot node for a node description and returns its heap index (-1: none).
// The node library's registered build function, if any, replaces the heap allocation; an
// indirect description evaluates its lambda for the description to build.
uint32_t Unk_AnimStateSnapshot::sub_09cf4d0(const Unk_AnimNodeDesc* pNodeDesc, Unk_AnimSnapshotBuildCtx* pCtx,
                                            Unk_AnimSnapshotBuildOut* pOut)
{
    uint32_t index = 0xffffffff;
    uint32_t type = g_172a850.GetTypeId(pNodeDesc->m_typeId);
    if (!type)
        return 0xffffffff;

    Unk_AnimNodeBuildFn pBuild = (Unk_AnimNodeBuildFn)g_172a850.GetData(pNodeDesc->m_typeId);
    if (pBuild)
        return pBuild(this, pNodeDesc, pCtx, pOut);

    if (pNodeDesc->m_typeId == (uint32_t)kAnimNodeIndirect)
    {
        Unk_AnimStateDesc desc = *pCtx->m_pDesc;
        Unk_ScriptValue argv[2];
        argv[0].m_ptr = (void*)pNodeDesc;
        argv[1].m_ptr = &desc;
        const Unk_AnimNodeDesc* pNext =
            (const Unk_AnimNodeDesc*)Unk_ScriptEvalChecked(pNodeDesc->m_18, kScriptIdNodeDesc, 2, argv).m_ptr;
        index = sub_09cf4d0(pNext, pCtx, pOut);
        return index;
    }

    Unk_AnimSnapshotNode* pNode = (Unk_AnimSnapshotNode*)m_pHeap->AllocNode(type, &index);
    if (!pNode)
    {
        const char* pName = "";   // 0x1156c2d
        sub_0bedc00("Ran out of snapshot memory creating new snapshot node for '%s'\n", pName);
        sub_0c84610(6);
        sub_0c84a70("Ran out of snapshot memory creating new snapshot node for '%s'\n", pName);
        index = 0xffffffff;
        return 0xffffffff;
    }
    pNode->vf_50(this, pNodeDesc, pCtx, pOut);
    return index;
}

// @func 0x009cf6a0
// Inserts a blend node above the current root for every overlay entry of this state that
// supplies a node (type 1, or type 4 with a description); the built child becomes the
// blend's second input.
void Unk_AnimStateSnapshot::TransformState(Unk_AnimSnapshotBuildCtx* pCtx)
{
    if (!pCtx->m_pOverlay)
        return;

    uint32_t name = m_08;
    const Unk_AnimSnapshotNode* pRootNode = GetNodeByIndex(m_rootIndex);
    RECON_ASSERT(pRootNode, "pRootNode", ANIM_STATE_SNAPSHOT_STEP_FILE, "TransformState", 0xb4);

    Unk_AnimOverlayIter it;
    it.m_name   = name;
    it.m_group  = -1;
    it.m_index  = -1;
    it.m_pEntry = NULL;
    it.m_18     = 1;
    it.m_19     = 0;
    it = sub_09ef290(pCtx->m_pOverlay, it);

    while (it.m_pEntry)
    {
        const Unk_AnimOverlayEntry* pEntry = it.m_pEntry;
        if (pEntry->m_type == 4 ? pEntry->m_pNodeDesc != NULL : pEntry->m_type == 1)
        {
            uint32_t blendIndex;
            Unk_AnimSnapshotNodeBlend* pBlend =
                sub_09c9b00((Unk_AnimSnapshotNode*)m_pHeap->AllocNode(kAnimNodeBlend, &blendIndex));
            pBlend->m_blend        = 1.0f;
            pBlend->m_childA       = m_rootIndex;
            pBlend->m_pBlendLambda = pEntry->m_10;
            uint8_t flags = pEntry->m_flags;
            pBlend->m_flags = sub_09cefa0(flags);

            const Unk_AnimNodeDesc* pDesc = pEntry->m_pNodeDesc;
            Unk_AnimNodeDesc desc;
            if (!pDesc)
            {
                desc.m_typeId = kAnimNodeAnim;
                desc.m_04     = pEntry->m_animName;
                desc.m_08     = 0;
                desc.m_10     = 0;
                desc.m_18     = NULL;
                desc.m_20     = (flags >> 5) & 3;
                pDesc = &desc;
            }
            Unk_AnimSnapshotBuildOut out;
            out.m_00    = 0;
            out.m_flags = (uint32_t)sub_09cefc0(flags);
            pBlend->m_childB = sub_09cf4d0(pDesc, pCtx, &out);
            m_flags |= out.m_flags;
            if (out.m_00)
                m_40 = out.m_00;
            m_rootIndex = blendIndex;
        }
        it = sub_09ef290(pCtx->m_pOverlay, it);
    }
}

// @func 0x009cf970
void Unk_AnimStateSnapshot::RefreshPhasesAndBlends(bool a, void* pArg, float f)
{
    Unk_AnimSnapshotNode* pRootNode = GetNodeConst(this, m_rootIndex);
    RECON_ASSERT(pRootNode, "pRootNode", ANIM_STATE_SNAPSHOT_STEP_FILE, "RefreshPhasesAndBlends", 0x14c);
    pRootNode->vf_60(this, a, pArg, f);
}

// @func 0x009cfa10
void Unk_AnimStateSnapshot::StepNodes(void* pArg, float f)
{
    Unk_AnimSnapshotNode* pRootNode = GetNodeConst(this, m_rootIndex);
    RECON_ASSERT(pRootNode, "pRootNode", ANIM_STATE_SNAPSHOT_STEP_FILE, "StepNodes", 0x156);
    pRootNode->vf_70(this, pArg, f);
}

// @func 0x009cfaa0
bool Unk_AnimStateSnapshot::sub_09cfaa0(const Unk_AnimStateDesc* pDesc)
{
    sub_09cfac0(m_rootIndex, pDesc);
    return true;
}

// @func 0x009cfac0
// Walks the blend nodes below `index`: a blend driven by a lambda (flags bit 7) gets the
// lambda's value clamped to [0, 1]; the second input is skipped while |blend| < 0.0001.
bool Unk_AnimStateSnapshot::sub_09cfac0(uint32_t index, const Unk_AnimStateDesc* pDesc)
{
    Unk_AnimSnapshotNodeBlend* pBlend = sub_09c9b00(GetNodeConst(this, index));
    if (!pBlend)
        return true;

    float blend = pBlend->m_blend;
    if (pBlend->m_flags & 0x80)
    {
        if (pBlend->m_pBlendLambda)
        {
            Unk_AnimStateDesc desc = *pDesc;
            Unk_ScriptValue argv[3];
            argv[0].m_ptr = &desc;
            argv[1].m_u64 = 0;   // stored as a qword, then as a dword [V 0x9cfb1b]
            argv[1].m_i32 = 0;
            argv[2].m_u64 = m_flip;
            blend = Unk_ScriptEvalChecked(pBlend->m_pBlendLambda, kScriptIdBlend, 3, argv).m_float;
        }
        blend = !(blend <= 1.0f) ? 1.0f : (0.0f <= blend ? blend : 0.0f);
        pBlend->m_blend = blend;
    }
    float absBlend = fabsf(blend);
    sub_09cfac0(pBlend->m_childA, pDesc);
    if (!(0.0001f > absBlend))
        sub_09cfac0(pBlend->m_childB, pDesc);
    return true;
}

// @func 0x009cfc50
// Asks the root node (slot 0x58), then reads the frame count and rate of the current anim
// (sub_09d7100): m_84 = frames * 30 / clip +0x1c, m_88 = 30 or clip +0x1c * clip +0x24 for
// two or more frames; 0.5 and false when the anim is missing.
bool Unk_AnimStateSnapshot::sub_09cfc50()
{
    bool result = false;
    Unk_AnimSnapshotNode* pRootNode = GetNodeConst(this, m_rootIndex);
    if (pRootNode && pRootNode->vf_58(this))
        result = true;

    Unk_9f99e0_Entry* pEntry = sub_09d7100(m_animKey.m_a, m_animKey.m_b, m_animKey.m_name, 1);
    Unk_9f99e0_Clip* pClip;
    if (pEntry && (pClip = pEntry->field_28) != NULL)
    {
        uint32_t frames = pClip->field_22;
        float rate = pClip->field_1c;
        m_84 = (int32_t)((float)(int32_t)frames * 30.0f / rate);
        m_88 = 30.0f;
        if (frames >= 2)
            m_88 = rate * pClip->field_24;
        return result;
    }
    m_88 = 0.5f;
    return false;
}

// @func 0x009cfd00
// Looks the state's DC map value up (m_10 +0xa0) under the key from the key lambda, or
// under the state name remapped by the anim table (sub_09d84c0).  False without a map owner.
bool Unk_AnimStateSnapshot::sub_09cfd00(const Unk_AnimStateDesc* pDesc, const Unk_AnimTable* pTable)
{
    if (!m_10)
        return false;
    m_mapValue = 0;
    uint32_t key;
    if (m_pMapKeyLambda)
    {
        Unk_AnimStateDesc desc = *pDesc;
        Unk_ScriptValue argv[2];
        argv[0].m_ptr = this;
        argv[1].m_ptr = &desc;
        key = Unk_ScriptEvalChecked(m_pMapKeyLambda, kScriptIdMapKey, 2, argv).m_u32;
    }
    else
    {
        key = m_08;
        uint32_t remapped = sub_09d84c0(pTable, key);
        if (remapped)
            key = remapped;
    }
    uint64_t value = sub_0bc4820(m_10->m_pMap, key);
    if (value)
        m_mapValue = value;
    return true;
}

// @func 0x009cfe20
// Evaluates the root node (slot 0xb8) for each id; bit i of the result is set when id i
// succeeded.  pResults has one 0x30-byte record per id.
uint32_t Unk_AnimStateSnapshot::Evaluate(const Unk_AnimEvalKey* pKey, const uint32_t* pIds, uint32_t count,
                                         Unk_AnimEvalResult* pResults, bool b1c, bool b, void* pArg, bool b1d,
                                         float f)
{
    Unk_AnimEvalCtx ctx;
    ctx.m_key = *pKey;
    ctx.m_id  = 0;
    ctx.m_1c  = b1c;
    ctx.m_1d  = b1d;
    ctx.m_14  = f;
    ctx.m_18  = -1.0f;
    uint32_t result = 0;
    for (uint32_t i = 0; i < count; i++)
    {
        ctx.m_id = pIds[i];
        Unk_AnimSnapshotNode* pRootNode = GetNodeByIndex(m_rootIndex);
        RECON_ASSERT(pRootNode, "pRootNode", ANIM_STATE_SNAPSHOT_STEP_FILE, "Evaluate", 0x219);
        result |= pRootNode->vf_b8(this, pResults, &ctx, b, pArg) ? (1u << i) : 0;
        pResults++;
    }
    return result;
}

// @func 0x009cff40
// As Evaluate, through the root node's slot 0xc0.
uint32_t Unk_AnimStateSnapshot::EvaluateDelta(const Unk_AnimEvalKey* pKey, const uint32_t* pIds, uint32_t count,
                                              Unk_AnimEvalResult* pResults, bool b1c, bool b, bool b1d,
                                              float f18, float f14)
{
    Unk_AnimEvalCtx ctx;
    ctx.m_key = *pKey;
    ctx.m_id  = 0;
    ctx.m_1c  = b1c;
    ctx.m_1d  = b1d;
    ctx.m_14  = f14;
    ctx.m_18  = f18;
    uint32_t result = 0;
    for (uint32_t i = 0; i < count; i++)
    {
        ctx.m_id = pIds[i];
        Unk_AnimSnapshotNode* pRootNode = GetNodeByIndex(m_rootIndex);
        RECON_ASSERT(pRootNode, "pRootNode", ANIM_STATE_SNAPSHOT_STEP_FILE, "EvaluateDelta", 0x23d);
        result |= pRootNode->vf_c0(this, pResults, &ctx, b) ? (1u << i) : 0;
        pResults++;
    }
    return result;
}

// @func 0x009d0050
// Root node slot 0xb0 with a phase context (factor 1.0), then stores f0/f1 at pOut +0x10/+0x14.
void Unk_AnimStateSnapshot::sub_09d0050(const Unk_AnimEvalKey* pKey, bool a, bool b, bool c,
                                        Unk_AnimPhaseOut* pOut, float f0, float f1)
{
    Unk_AnimPhaseCtx ctx;
    ctx.m_key  = *pKey;
    ctx.m_10   = f0;
    ctx.m_14   = f1;
    ctx.m_18   = a;
    ctx.m_19   = b;
    ctx.m_1a   = c;
    ctx.m_pOut = pOut;
    GetNodeByIndex(m_rootIndex)->vf_b0(this, &ctx, 1.0f);
    pOut->m_10 = f0;
    pOut->m_14 = f1;
}

// @func 0x009d00e0
Unk_Mat44 Unk_AnimStateSnapshot::sub_09d00e0() const
{
    return *m_70;
}

// @func 0x009d0110
void Unk_AnimStateSnapshot::sub_09d0110(const Unk_Mat44& m)
{
    *m_70 = m;
}
