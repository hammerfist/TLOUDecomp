// shared/src/ndlib/anim/anim-state-instance-track.cpp (TU 1106, 0x9f0be0..0x9f1b36, 12 functions).
// Reconstruction by o55-ndanim-2.  Path from the assert strings.
//
// Unk_AnimStateInstanceTrack (unk/anim-layer.h): a fixed-capacity list of anim state
// instances (m_ppInstanceList), most recent last, plus an optional overlay object.
// The functions loop over the instances, forwarding to the instance (TU 1099) or its
// snapshot (anim-state-snapshot.cpp), and emit the blend commands between instances.
//
// Names with image evidence: Allocate (assert function name), m_ppInstanceList (assert text).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"    // sub_0c810b0
#include "unk/startup.h"       // g_1524d10
#include "unk/anim-layer.h"

#define ANIM_STATE_INSTANCE_TRACK_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-state-instance-track.cpp"

static_assert(offsetof(Unk_AnimStateInstance, m_snapshot) == 0x90, "layout");
static_assert(offsetof(Unk_AnimStateInstance, m_130) == 0x130, "layout");
static_assert(offsetof(Unk_AnimStateInstance, m_168) == 0x168, "layout");
static_assert(sizeof(Unk_AnimSnapshotCmdContext) == 0x50, "size");

// Animation command words (see Unk_AnimCmdList).  Opcode roles UNRESOLVED.
static inline void AnimCmd_0A(Unk_AnimCmdList* pList, uint32_t instance)
{
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 0xa, 2);
    w[n + 1] = instance;
    pList->m_numWords = n + 2;
    pList->m_maxInstance = pList->m_maxInstance > instance ? pList->m_maxInstance : instance;
}

static inline void AnimCmd_09(Unk_AnimCmdList* pList, uint32_t a, uint32_t b, uint32_t c, uint32_t mode, float f)
{
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 9, 6);
    w[n + 1] = a;
    w[n + 2] = b;
    w[n + 3] = c;
    w[n + 4] = mode;
    *(float*)&w[n + 5] = f;
    pList->m_numWords = n + 6;
    uint32_t m = pList->m_maxInstance;
    m = m > a ? m : a;
    m = m > b ? m : b;
    m = m > c ? m : c;
    pList->m_maxInstance = m;
}

static inline void AnimCmd_1A(Unk_AnimCmdList* pList, uint32_t a, uint32_t b)
{
    uint32_t n = pList->m_numWords;
    uint32_t* w = pList->m_pWords;
    AnimCmdHeader(w, n, 0x1a, 3);
    w[n + 1] = a;
    w[n + 2] = b;
    pList->m_numWords = n + 3;
}

// @func 0x009f0be0 sym=_ZL11sub_09f0be0PcmPKcz
// @func 0x009f0ca0 sym=_ZL11sub_09f0ca0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f0be0, sub_09f0ca0)

// @func 0x009f0dc0
void Unk_AnimStateInstanceTrack::Allocate(uint32_t maxInstances, const Unk_AnimTrackInit* pInit)
{
    const uint64_t slots = (uint64_t(maxInstances) + 3) & ~uint64_t(3);
    m_ppInstanceList = (Unk_AnimStateInstance**)sub_0c810b0(slots * sizeof(*m_ppInstanceList), 16);
    RECON_ASSERT(m_ppInstanceList, "m_ppInstanceList", ANIM_STATE_INSTANCE_TRACK_FILE, "Allocate", 0x17);
    m_capacity = maxInstances;
    if (pInit) {
        Unk_AlignedNewTag tag = { 16 };
        m_pOverlay = new (tag) Unk_AnimOverlay;
        m_pOverlay->sub_09edde0(pInit->m_18, pInit->m_18_16);
    }
}

// @func 0x009f0e90
void Unk_AnimStateInstanceTrack::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    for (uint64_t i = 0; i < m_numInstances; i++) {
        char* q = (char*)m_ppInstanceList[i];
        if (q < (char*)hi && q >= (char*)lo && q)
            m_ppInstanceList[i] = (Unk_AnimStateInstance*)(q + delta);
    }
    char* q = (char*)m_ppInstanceList;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_ppInstanceList = (Unk_AnimStateInstance**)(q + delta);
    if (m_pOverlay) {
        m_pOverlay->Relocate(delta, lo, hi);
        q = (char*)m_pOverlay;
        if (q < (char*)hi && q >= (char*)lo && q)
            m_pOverlay = (Unk_AnimOverlay*)(q + delta);
    }
}

// @func 0x009f0f40
// Prints every instance from the oldest, stopping after the first fully blended one.
void Unk_AnimStateInstanceTrack::DebugPrint(uint32_t channel, uint8_t a, uint8_t b)
{
    for (uint32_t i = 0; i < m_numInstances; i++) {
        Unk_AnimStateInstance* pInst = m_ppInstanceList[i];
        pInst->GetSnapshot()->DebugPrint(channel, pInst->m_130, pInst->sub_09e2ce0(), pInst->m_12c & 1, a,
                                         pInst->sub_09e2e50(), pInst->m_148, pInst->m_154, b,
                                         pInst->m_frozen, 2);
        float blend = pInst->m_154 < pInst->m_148 ? pInst->m_154 : pInst->m_148;
        if (blend == 1.0f)
            break;
    }
}

// @func 0x009f1040
// Emits the commands of every instance, newest first: each one's node tree, the optional
// 0xa commands around a mode-2 blend (instance flag bit 0), the blend with the caller's
// fade, the caller's callback, and from the second instance on a blend of the two most
// recent instance slots with the instance's blend value.
void Unk_AnimStateInstanceTrack::GenerateCommands(Unk_AnimCmdList* pList, uint32_t a, bool blend, uint32_t instance,
                                                  const void* pInfo, float fade, int32_t mode,
                                                  Unk_AnimCmdCallback cb, uint32_t b, void* p38)
{
    sub_09b7790();
    for (uint32_t k = 0; k < m_numInstances; k++) {
        int32_t index = m_numInstances - 1 - k;
        Unk_AnimStateInstance* pInst = m_ppInstanceList[index];

        Unk_AnimSnapshotCmdContext ctx;
        ctx.m_00 = pInst->m_130;
        ctx.m_08 = pInst->sub_09e2ce0();
        ctx.m_phase = pInst->sub_09e2e50();
        ctx.m_14 = a;
        ctx.m_18 = true;
        ctx.m_20 = (void*)pInfo;
        ctx.m_callback = cb;
        ctx.m_48 = pInst->m_174_7;
        ctx.m_40 = p38;
        ctx.m_49 = blend;
        if (pInst->m_174_7)
            sub_09dc490(pInst->m_160);

        pInst->GetSnapshot()->GenerateAnimCommands(pList, instance, &ctx);

        bool flip = pInst->m_12c & 1;
        if (flip && mode != 2)
            AnimCmd_0A(pList, instance);
        if (blend) {
            if (flip && mode == 2)
                AnimCmd_0A(pList, 0);
            AnimCmd_09(pList, 0, instance, instance, mode, fade);
            if (mode == 2 && flip) {
                AnimCmd_0A(pList, instance);
                AnimCmd_0A(pList, 0);
            }
        }

        if (a == 0 && cb.m_pFn)
            cb.m_pFn(&ctx, pList, pInst, *(const uint32_t*)((const uint8_t*)pInfo + 0x50), instance, b, index);

        if (k > 0)
            AnimCmd_09(pList, instance - 1, instance, instance - 1, 1, pInst->m_148);
        else
            instance++;

        if (g_1524d10[0xc0])
            AnimCmd_1A(pList, pInst->sub_09e2b40(), pInst->m_144);
    }
}

// @func 0x009f13e0
void Unk_AnimStateInstanceTrack::sub_09f13e0()
{
    for (uint32_t i = 0; i < m_numInstances; i++)
        m_ppInstanceList[i]->sub_09e2cd0();
}

// @func 0x009f1420
void Unk_AnimStateInstanceTrack::sub_09f1420(const Unk_AnimTreeKeySource* pSource)
{
    Unk_AnimStateUpdateArg arg;
    for (uint32_t i = 0; i < m_numInstances; i++) {
        Unk_AnimStateInstance* pInst = m_ppInstanceList[i];
        const Unk_AnimTreeKeyRecord* pRec = sub_09b4c20(pSource, pInst->GetSnapshot()->m_08);
        pInst->sub_09e2d70();
        pInst->sub_09e2ad0(pRec, m_pOverlay);
        pInst->sub_09e30a0(i == 0, &arg, 0.0f);
    }
}

// @func 0x009f14c0
void Unk_AnimStateInstanceTrack::sub_09f14c0(const BoundFrame& frame, bool (*pFilter)(uint32_t))
{
    for (uint32_t i = 0; i < m_numInstances; i++) {
        Unk_AnimStateInstance* pInst = m_ppInstanceList[i];
        if (!pFilter || pFilter(pInst->sub_09e2b40()))
            pInst->sub_09e2cc0(frame);
    }
}

// @func 0x009f1560
void Unk_AnimStateInstanceTrack::sub_09f1560(const Unk_Vec4& posWs, bool (*pFilter)(uint32_t))
{
    for (uint32_t i = 0; i < m_numInstances; i++) {
        Unk_AnimStateInstance* pInst = m_ppInstanceList[i];
        if (!pFilter || pFilter(pInst->sub_09e2b40()))
            pInst->sub_09e2e80(posWs);
    }
}

// @func 0x009f1600
// Moves the frame from space `from` to space `to`: the position keeps its offset in the
// space, the rotation is turned by the yaw part (y, w lanes) of the space change.
void sub_09f1600(BoundFrame* pFrame, const Locator& from, const Locator& to)
{
    Locator loc = pFrame->GetLocatorWs();
    __m128 local = UnkQ_InvRotate(from.m_rot.m, _mm_sub_ps(loc.m_pos.m, from.m_pos.m));
    Unk_Vec4 pos(_mm_add_ps(UnkQ_Rotate(to.m_rot.m, local), to.m_pos.m));
    pFrame->sub_0a7c000(pos);

    __m128 d = UnkQ_Mul(UnkQ_Conj(from.m_rot.m), to.m_rot.m);
    // INFERRED: only the yaw part is kept (x and z lanes cleared), then normalised.
    d = _mm_blend_ps(d, _mm_setzero_ps(), 0x5);
    __m128 yaw = _mm_mul_ps(d, UnkV_RsqrtNR(UnkV_Dot4(d, d)));

    Locator loc2 = pFrame->GetLocatorWs();
    Unk_Vec4 rot(UnkQ_Mul(loc2.m_rot.m, yaw));
    pFrame->sub_0a7c0a0(rot);
}

// @func 0x009f1860
void Unk_AnimStateInstanceTrack::sub_09f1860(const Locator& from, const Locator& to)
{
    for (uint32_t i = 0; i < m_numInstances; i++) {
        Unk_AnimStateInstance* pInst = m_ppInstanceList[i];
        BoundFrame frame(pInst->sub_09e2d40());
        sub_09f1600(&frame, from, to);
        pInst->sub_09e2cc0(frame);
    }
}
