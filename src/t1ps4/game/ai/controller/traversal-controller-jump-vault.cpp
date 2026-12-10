// t1ps4/src/game/ai/controller/traversal-controller-jump-vault.cpp (TU 194, 0x18eed0..0x190695,
// 11 functions).  Reconstruction by o55-gctl-1.  Path from the assert strings of
// RefreshExitAnimSelection (0x190110).
//
// The jump / vault part of the NPC traversal controller (class in unk/ai-controller.h,
// Unk_TraversalController; the rest of the class is traversal-controller.cpp, TU 182, not
// reconstructed).  The controller walks the states 1..4 of m_state (+0x250): 1 entry anim
// requested (0x190580), 2 jump / vault anim (0x18fca0), 3 exit anim (0x18fd50), 4 done
// (0x1900c0).  0x18f340 is the per-frame update that switches on the state.
//
// Names: RefreshExitAnimSelection [string-evidence: assert function name]; the members
// m_pVarTapAnims / m_exitList / m_count from the assert expressions.  Everything else keeps
// placeholders; roles in comments are INFERRED unless marked [V].
#include <stddef.h>
#include <stdint.h>

#include "unk/ai-controller.h"
#include "unk/anim-layer.h"
#include "unk/assert.h"
#include "unk/bound-frame.h"
#include "unk/game-ai.h"          // sub_0107320
#include "unk/game-object.h"      // sub_0935bc0 / sub_0927c10
#include "unk/gamelib-anim.h"     // sub_09f9630
#include "unk/gamelib-script.h"   // sub_07dcc00, sub_0bebb00
#include "unk/nav.h"              // TraversalActionPack, NavMap, sub_08990d0, sub_08789d0
#include "unk/level.h"            // sub_0796160
#include "unk/ndlib-util.h"       // Unk_Bitmap2d, sub_0bf3250
#include "unk/ndphys.h"           // cast job
#include "unk/process.h"          // GetContextProcess
#include "unk/simd-vec.h"
#include "unk/state-script.h"    // g_1642b90, sub_0777390

#define TRAVERSAL_JUMP_VAULT_FILE "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/ai/controller/traversal-controller-jump-vault.cpp"

// x clamped to [0, 1] (NaN gives 0). [V 0x18f267..0x18f281]
static inline float Unk_Limit01(float x)
{
    return (x <= 1.0f) ? ((0.0f <= x) ? x : 0.0f) : 1.0f;
}

static inline Unk_AnimCtrl40* Unk_AnimCtrl40Of(void* pAnimControl)
{
    return (Unk_AnimCtrl40*)sub_09f9630(pAnimControl);
}

// Broadcast msg with (character id, pack field_b0, pack field_190) to the state scripts and pass it
// on to sub_015f570.  Inlined at every use (one shared tail at 0x18fc78). [V]
static inline void Unk_TapSignal(Unk_TraversalController* pCtrl, StringId32 msg, Unk_NavCharacter* pChar,
                                 TraversalActionPack* pAp)
{
    Unk_BoxedValue p0, p1, p2, p3;
    p0.m_type = 3;   // string ids: only the low 32 bits are written [V]
    *(U32*)&p0.m_value = Unk_NavCharProcess(pChar)->field_a8;
    p1.m_type = 3;
    *(U32*)&p1.m_value = pAp->field_b0;
    p2.m_type = 3;
    *(U32*)&p2.m_value = pAp->field_190;
    p3.m_type = 0;
    p3.m_value = 0;
    sub_0777390(&g_1642b90, msg, &p0, &p1, &p2, &p3);
    pCtrl->sub_015f570(msg, pChar, pAp);
}

// @func 0x0018eed0
// Playback speed of the jump / vault anim: the ratio of the distance the entry anim leaves to
// the exit anim's start at the pack (m_apLoc) and the distance to its start at the pack's current
// frame, slowed (0.5 + 0.5 r) below 1 [I].  Also the anim's scaled duration (+0x264) and the
// exit offset in pack space (+0x270).
void Unk_TraversalController::sub_018eed0(TraversalActionPack* pAp)
{
    const U32 entryAnimId = m_pAnimSet->m_animId;
    const U32 tapAnimId = m_pVarTapAnims->field_08;
    const U32 exitAnimId = m_pVarTapAnims->m_exitList->m_pData[m_exitIndex].m_animId;
    void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
    const Unk_9f99e0_Entry* pExit = sub_09f99e0(pAc, exitAnimId);
    const U32 skelId = Unk_NavCharSkeletonId(GetCharacter());

    Locator entryEnd;
    sub_09dcbd0(pAc, entryAnimId, &m_apLoc, &entryEnd, false, 1.0f);
    Locator exitStart;
    sub_09dc800(skelId, pExit, &m_apLoc, 0xeb87513f, &exitStart, false, 0.0f);
    const __m128 d0 = _mm_sub_ps(exitStart.m_pos.m, entryEnd.m_pos.m);
    const __m128 len0 = UnkV_SafeSqrt(UnkV_Dot3(d0, d0));

    BoundFrame frame = sub_01600a0(pAp);
    Locator loc = frame.GetLocatorWs();
    Locator exitAlign;
    sub_09dc800(skelId, pExit, &loc, 0xcb6a9241, &exitAlign, false, 0.0f);
    const __m128 d1 = _mm_sub_ps(exitAlign.m_pos.m, entryEnd.m_pos.m);

    Unk_AnimCtrl40* pInfo = Unk_AnimCtrl40Of(pAc);
    float ratio;
    if (_mm_cvtss_f32(len0) == 0.0f) {
        ratio = 1.0f;
    } else {
        const float len1 = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d1, d1)));
        ratio = 1.0f;
        if (len1 != 0.0f)
            ratio = _mm_cvtss_f32(len0) / len1;
    }
    pInfo->field_d0 = (ratio < 1.0f) ? ratio * 0.5f + 0.5f : ratio;

    const Unk_9f99e0_Entry* pTap = sub_09f99e0(pAc, tapAnimId);
    if (pTap) {
        const Unk_9f99e0_Clip* pClip = pTap->field_28;
        field_264 = Unk_ClipField28(pClip) * Unk_ClipField2c(pClip) / pInfo->field_d0;
        field_270 = UnkQ_InvRotate(m_apLoc.m_rot.m, _mm_sub_ps(exitAlign.m_pos.m, exitStart.m_pos.m));
    }
}

// @func 0x0018f210
// Phase rate of the jump / vault anim: the exit anim's field_24 when set (>= 0), otherwise
// (maxFrame - 12) / maxFrame of pInst clamped to [0, 1], -1 without an instance [I roles].
float Unk_TraversalController::sub_018f210(const Unk_AnimStateInstance* pInst)
{
    if (HasCurExitAnim() && CurExitAnimRef().field_24 >= 0.0f)
        return CurExitAnimRef().field_24;
    if (!pInst)
        return -1.0f;
    const float maxFrame = sub_09b6c50(pInst);
    return Unk_Limit01((maxFrame - 12.0f) / maxFrame);
}

// @func 0x0018f290
// Same as 0x18f210 with the exit anim's field_28 tried before field_24.
float Unk_TraversalController::sub_018f290(const Unk_AnimStateInstance* pInst)
{
    if (HasCurExitAnim()) {
        if (CurExitAnimRef().field_28 >= 0.0f)
            return CurExitAnimRef().field_28;
        if (CurExitAnimRef().field_24 >= 0.0f)
            return CurExitAnimRef().field_24;
    }
    if (!pInst)
        return -1.0f;
    const float maxFrame = sub_09b6c50(pInst);
    return Unk_Limit01((maxFrame - 12.0f) / maxFrame);
}

// @func 0x0018f320
// Slot +0x128: true in states 3, 4, 7 and 10 (mask 0x93 over m_state - 3). [V]
bool Unk_TraversalController::vf_128() const
{
    switch (m_state) {
    case 3:
    case 4:
    case 7:
    case 10:
        return true;
    default:
        return false;
    }
}

// @func 0x0018f340
// Per-frame update (reached by a tail call from 0x15d340).  State 1: once the entry anim's
// action has stopped running, start the jump / vault anim (signal 0x62d711e6).  State 2: in the
// jump anim, past the anim set's phase thresholds, start the blend-out values (+0x230..+0x238);
// when its action stops, enter the exit (signal 0x46e8d68b).  State 3: in the exit anim,
// re-pick the exit anim when the character's frame passed +0x2c4; when it stops, enter state 4
// (signal 0x41860ce3).  State 4: track the exit anim's phase against the rates of 0x18f210 /
// 0x18f290; past +0x258 send 0x97bbde3a to the owner of the body the character stands on and
// signal 0xfe056ca0 once; finish (sub_0162670) at phase 1, or past +0x254 when 0x1904e0 holds.
void Unk_TraversalController::sub_018f340(TraversalActionPack* pAp)
{
    Unk_NavCharacter* pChar = GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    Unk_AnimStateLayer* pLayer = sub_09fad80(pAc);
    sub_09fbd50(pLayer);   // result unused [V 0x18f37b]

    switch (m_state) {
    case 1:
        if (m_action20.m_1c == 1 || m_action20.m_91 || sub_09cd840(pLayer))
            break;
        sub_018fca0(pAp);
        Unk_TapSignal(this, 0x62d711e6, pChar, pAp);
        break;

    case 2: {
        if (Unk_AnimStateInstance* pInst = m_action20.GetTransitionDestInstance(pAc)) {
            const Unk_CtrlAnimSet* pSet = m_pAnimSet;
            const float phase = pInst->sub_09e2e50();
            const float* pThreshold = pSet->field_40 ? pSet->field_40 : &pSet->field_10;
            if (phase >= pSet->field_10)
                m_flags1 = 0;
            if (phase >= *pThreshold && field_230 > 0.0f) {
                const float f = sub_09b6c90(pInst);
                field_230 = 0.0f;
                field_238 = 3;
                if (pAp->m_bit9 || pAp->m_bit10 || pAp->m_bit11) {
                    field_234 = 4.0f;
                } else {
                    const float d = (1.0f - phase) * f;
                    if (d > 0.0f)
                        field_234 = 1.0f / d;
                    else
                        field_234 = 3.40282347e+38f;   // FLT_MAX (0x7f7fffff)
                }
            }
        }
        if (m_actionC0.m_1c == 1)
            break;
        m_flags1 = 0;
        if (field_230 > 0.0f) {
            field_230 = 0.0f;
            field_22c = 0.0f;
            field_234 = 0.0f;
            field_238 = 1;
        }
        sub_018fd50(pAp);
        Unk_TapSignal(this, 0x46e8d68b, pChar, pAp);
        break;
    }

    case 3:
        if (m_actionC0.m_1c == 1) {
            const Unk_AiFrame frame = sub_0872ad0(pChar);
            if (frame.m_value > field_2c4)
                RefreshExitAnimSelection(pAp);
        } else {
            sub_01900c0();
            Unk_TapSignal(this, 0x41860ce3, pChar, pAp);
        }
        break;

    case 4: {
        if (m_actionC0.m_1c == 1)
            break;
        Unk_AnimStateInstance* pInst = m_actionC0.GetTransitionDestInstance(pAc);
        if (0.0f > field_254) {
            field_254 = sub_018f210(pInst);
            field_258 = sub_018f290(pInst);
            if (0.0f > field_258)
                field_258 = field_254;
        }
        if (!pInst) {
            sub_0162670(pAp, NULL);
            return;
        }
        const float phase = pInst->sub_09e2e50();
        const float rate = field_254;
        if (phase >= field_258) {
            field_230 = 1.0f;
            field_234 = 4.0f;
            field_238 = 1;
            if (!m_flags11) {
                RigidBody* pBody = Unk_NavCharLocatable(pChar)->m_boundFrame.m_handle.ToBody();
                if (pBody && sub_0a6c2d0(pBody)) {
                    Unk_ProcessHandle hSender;
                    hSender.m_pRec = NULL;
                    hSender.m_id = 0;
                    if (pChar) {
                        hSender.m_pRec = Unk_NavCharProcess(pChar)->m_pHandle;
                        hSender.m_id = Unk_NavCharProcess(pChar)->field_8c;
                    }
                    Process* pOwner = sub_0a6c2d0(pBody);
                    Unk_ProcessHandle hOwner;
                    hOwner.m_pRec = NULL;
                    hOwner.m_id = 0;
                    if (pOwner) {
                        hOwner.m_pRec = pOwner->m_pHandle;
                        hOwner.m_id = pOwner->field_8c;
                    }
                    Unk_BoxedValue p0, p1, p2, p3;
                    p0.m_type = 0;
                    p1.m_type = 0;
                    p2.m_type = 0;
                    p3.m_type = 0;
                    p0.m_value = 0;
                    p1.m_value = 0;
                    p2.m_value = 0;
                    p3.m_value = 0;
                    Unk_BoxedValue ret;
                    sub_0a71ca0(&ret, hSender.m_pRec, hSender.m_id, 0x97bbde3a, hOwner.m_pRec, hOwner.m_id,
                                &p0, &p1, &p2, &p3);
                }
                Unk_TapSignal(this, 0xfe056ca0, pChar, pAp);
                m_flags11 = 1;
            }
        }
        if (!(phase >= 1.0f)) {
            if (phase < rate)
                break;
            if (!sub_01904e0())
                break;
        }
        m_flags1 = 1;
        pInst->sub_09e2b40();   // results unused [V 0x18fb46, 0x18fb4e]
        pInst->sub_09e2e50();
        sub_0162670(pAp, pInst);
        break;
    }

    default:
        break;
    }
}

// @func 0x0018fca0
// Enter state 2: reset +0x254/+0x258, normal speed, request the jump / vault anim
// (m_pVarTapAnims->field_08) at the pack's frame with name 0x13fe1164.
void Unk_TraversalController::sub_018fca0(TraversalActionPack* pAp)
{
    m_state = 2;
    field_254 = -1.0f;
    field_258 = -1.0f;
    Unk_AnimCtrl40Of(sub_07dcc00(Unk_NavCharProcess(GetCharacter())))->field_d0 = 1.0f;
    const U32 animId = m_pVarTapAnims->field_08;
    BoundFrame apRef(pAp->m_frame);
    sub_01622e0(pAp, animId, &apRef, 0x13fe1164, 0, NULL, NULL, false);
}

// @func 0x0018fd50
// Enter state 3 (exit).  For a pack of a kind with bits 3..5 set, probe 0.5 up and down at the
// exit anim's alignment point (channel 0xcb6a9241) and keep the hit's offset in pack space in
// +0x240.  Then store the pack locator, the frame, refresh the jump speed (0x18eed0) and pick an
// exit anim afresh.
void Unk_TraversalController::sub_018fd50(TraversalActionPack* pAp)
{
    m_state = 3;
    field_240 = _mm_setzero_ps();
    m_flags11 = 0;
    if (pAp->sub_0890650() && m_pVarTapAnims && (pAp->m_bit3 || pAp->m_bit4 || pAp->m_bit5)) {
        void* pAc = sub_07dcc00(Unk_NavCharProcess(GetCharacter()));
        const U32 exitAnimId = m_pVarTapAnims->m_exitList->m_pData[m_exitIndex].m_animId;
        const U32 skelId = Unk_NavCharSkeletonId(GetCharacter());
        const Unk_AnimStateInstance* pInst = m_actionC0.GetTransitionDestInstance(pAc);
        const float phase = sub_018f290(pInst);
        const Unk_9f99e0_Entry* pExit = sub_09f99e0(pAc, exitAnimId);

        BoundFrame frame = sub_01600a0(pAp);
        Locator loc = frame.GetLocatorWs();
        Locator align;
        sub_09dc800(skelId, pExit, &loc, 0xcb6a9241, &align, false, phase);

        U8 job[0xd0];
        sub_0935bc0((Unk_CastJob*)job);
        Unk_ProbeFilter28 filter;
        filter.m_layers = 0x10001a;
        filter.field_20 = 0;
        const Unk_Vec4 from = _mm_add_ps(align.m_pos.m, _mm_setr_ps(0.0f, 0.5f, 0.0f, 0.0f));
        const Unk_Vec4 to = _mm_add_ps(align.m_pos.m, _mm_setr_ps(-0.0f, -0.5f, -0.0f, -0.0f));
        filter.field_08 = 0;
        filter.field_10 = NULL;
        filter.field_18 = 0;
        sub_0936c50((Unk_CastJob*)job, &from, &to, &filter, 0);
        if (_mm_cvtss_f32(sub_0936e10((Unk_CastJob*)job).m) >= 0.0f) {
            const Unk_Vec4 hit = sub_0936a50((Unk_CastJob*)job, 0, 0);
            const Locator apLoc = pAp->m_frame.GetLocatorWs();
            field_240 = UnkQ_InvRotate(apLoc.m_rot.m, _mm_sub_ps(hit.m, align.m_pos.m));
        }
        sub_0927c10((Unk_CastJob*)job);
    }
    const Locator apLoc = pAp->m_frame.GetLocatorWs();
    m_apLoc.m_pos = apLoc.m_pos;
    m_apLoc.m_rot = apLoc.m_rot;
    field_2c0 = GetContextProcess()->field_b0->m_frame;
    sub_018eed0(pAp);
    m_exitIndex = 0xffffffff;
    RefreshExitAnimSelection(pAp);
}

// @func 0x001900c0
// Enter state 4 (done): sub_01629b0, normal speed.
void Unk_TraversalController::sub_01900c0()
{
    sub_01629b0();
    m_state = 4;
    Unk_AnimCtrl40Of(sub_07dcc00(Unk_NavCharProcess(GetCharacter())))->field_d0 = 1.0f;
}

// @func 0x00190110
// Name: RefreshExitAnimSelection [string-evidence].  Let sub_08751d0 pick the exit anim; when it
// is the current one only refresh its blend, otherwise switch to it: anim-control string id by
// the anim's field_04 and the character's type, request 0x0f17aea1 at its reference frame, and
// notify the character.
void Unk_TraversalController::RefreshExitAnimSelection(TraversalActionPack* pAp)
{
    Unk_NavCharacter* pChar = GetCharacter();
    void* pAc = sub_07dcc00(Unk_NavCharProcess(pChar));
    Unk_AnimCtrl40* pInfo = Unk_AnimCtrl40Of(pAc);
    RECON_ASSERT(m_pVarTapAnims->m_exitList, "m_pVarTapAnims->m_exitList", TRAVERSAL_JUMP_VAULT_FILE,
                 "RefreshExitAnimSelection", 0x1da);
    RECON_ASSERT(m_pVarTapAnims->m_exitList->m_count > 0, "m_pVarTapAnims->m_exitList->m_count > 0",
                 TRAVERSAL_JUMP_VAULT_FILE, "RefreshExitAnimSelection", 0x1db);
    BoundFrame apRef0 = sub_0160160(pAp, m_pVarTapAnims->m_exitList->m_pData[0].m_animId);
    void* p1 = sub_086b860(pChar);
    BoundFrame selFrame;
    const Unk_TapExitAnim* pSel = sub_08751d0(this, p1, &apRef0, m_pVarTapAnims->m_exitList, &selFrame,
                                              0xeb87513f, true);
    const U32 index = pSel ? (U32)(pSel - m_pVarTapAnims->m_exitList->m_pData) : 0;

    Unk_NavCharAnimNotify notify;
    notify.field_0c = 0xe5dfb0f0;
    notify.field_08 = pSel ? pSel->field_24 : 0.0f;
    notify.m_mode = (pSel && pSel->field_04) ? Unk_NavCharField668(pChar) : 3;

    if (index == m_exitIndex) {
        if (pSel) {
            m_actionC0.sub_09c9150(pSel->m_pBlend, selFrame, false);
            sub_0874e10(&notify, m_actionC0.m_instanceId);
            sub_0872a20(pChar, &notify, "", 0, "");
        } else {
            m_actionC0.sub_09c9120();
        }
        return;
    }

    m_exitIndex = index;
    const Unk_TapExitAnim* pExit = &m_pVarTapAnims->m_exitList->m_pData[index];
    m_flags0 = !pExit || pExit->field_04 == 0;
    if (sub_0bebb00(Unk_NavCharProcess(pChar)->field_38, 0x179bf7e7) && !pAp->sub_0891df0() &&
        !pAp->sub_0891e00())
        pInfo->field_fc = !m_flags0 ? 0x9e4a4b6d : 0xd4f8d097;
    else
        pInfo->field_fc = !m_flags0 ? 0x812b8345 : 0xcb9918bf;
    sub_0107320(Unk_NavCharProcess(pChar), pExit->m_animId, 0, 0, false);
    BoundFrame apRef = sub_0160160(pAp, pExit->m_animId);
    if (Unk_AnimStateLayer* pLayer = sub_09fad80(pAc))
        sub_09ce110(pLayer, 0xff);
    m_actionC0.Request(pAc, 0x0f17aea1, 0, &apRef, -1.0f);
    m_actionC0.sub_09c9150(pExit->m_pBlend, selFrame, false);
    sub_0874e10(&notify, m_actionC0.m_instanceId);
    sub_0872a20(pChar, &notify, "", 0, "");
    field_2c4 = Unk_NavCharProcess(pChar)->field_b0->m_frame;
}

// @func 0x001904e0
// True when the character stands on the controller's nav mesh (+0x220) in a cell whose grid-0
// bit of the nav map is clear.
bool Unk_TraversalController::sub_01904e0()
{
    Unk_NavCharacter* pChar = GetCharacter();
    Unk_NavMesh* pMesh = sub_01622d0();
    if (!pChar || !pMesh)
        return false;
    if (sub_08990d0(&sub_08693c0(pChar)->m_hMesh) != pMesh)
        return false;
    const __m128 pos = Unk_NavCharPos110(pChar);
    const NavMap* pMap = sub_08693c0(pChar)->m_pNavMap;
    float cell[4];   // unaligned stack copy [V vmovups 0x190563]
    _mm_storeu_ps(cell, _mm_mul_ps(_mm_sub_ps(pos, pMap->m_origin.m), _mm_set1_ps(pMap->m_invCellSize)));
    return !sub_0bf3250((const Unk_Bitmap2d*)pMap, cell);
}

// @func 0x00190580
// Enter state 1: request the entry anim (m_pAnimSet) at the pack's frame with name 0xb7e27e70
// on the first action.  When the pack's spawner process answers slot +0x550, clear flag bit 1
// and start +0x22c/+0x230 at 0 instead of 1.
void Unk_TraversalController::sub_0190580(TraversalActionPack* pAp)
{
    m_state = 1;
    const Unk_CtrlAnimSet* pSet = m_pAnimSet;
    const U32 animId = pSet->m_animId;
    BoundFrame apRef(pAp->m_frame);
    Process* pProc = sub_0796160(sub_08789d0(pAp));
    bool b;
    if (pProc) {
        // Slot +0x550 (NdGameObject::vf_550, declared U32): only al is used. [V 0x1905da]
        typedef bool (*Fn550)(Process*);
        b = ((Fn550)(*(void***)pProc)[0x550 / 8])(pProc);
    } else {
        b = false;
    }
    U32 out = 0;
    sub_01622e0(pAp, animId, &apRef, 0xb7e27e70, 0, &out, pSet->m_pBlend, true);
    sub_01622c0(pAp, true);
    float f;
    if (b) {
        m_flags1 = 0;
        f = 0.0f;
    } else {
        f = 1.0f;
    }
    field_22c = f;
    field_230 = f;
    field_234 = 0.0f;
    field_238 = 1;
    field_25c = out;
}
