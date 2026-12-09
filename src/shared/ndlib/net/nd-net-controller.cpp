// nd-net-controller.cpp
//
// TU 1406 (0xc03d30..0xc05061, 19 functions).  Reconstruction by o55-ndnet-2.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/nd-net-controller.cpp
//
// Base of the per-object network controllers (Unk_NetController in unk/sce-net.h, class
// name UNRESOLVED).  It owns a frame history (Unk_NetSimpleSnapshot, TU 1407) and an
// animation-phase history (Unk_NetPhaseSnapshot, TU 1428), filled from two network
// events.
//
// Not reconstructed (game-side update and interpolation code, too entangled to rebuild
// faithfully here): 0xc04bb0.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/startup.h"       // g_1524a70
#include "unk/process.h"       // Unk_Event, g_17697c0, Unk_AsBoxed, Unk_1524a70_18
#include "unk/ndlib-util.h"    // BoxedValue::GetPointer
#include "unk/game-object.h"   // NdGameObject
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/sce-net.h"       // Unk_NetController, Unk_GetNetSession
#include "unk/memory.h"        // sub_0c6f700
#include "unk/ndlib-io.h"      // sub_0a75080, sub_0a750e0
#include "unk/simd-vec.h"      // Unk_Vec4

#include <stdint.h>

typedef uint32_t U32;
typedef int32_t  I32;
typedef uint8_t  U8;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/nd-net-controller.cpp";

// 'g_ndConfig.m_pNetInfo->IsNetActive()' (assert text): byte +0x32 of the net info at
// g_1524a70 + 0x10.
static inline bool Unk_IsNetActive()
{
    const U8* pNetInfo = *(const U8* const*)((const U8*)&g_1524a70 + 0x10);
    return pNetInfo[0x32] != 0;
}

// Event parameter `i`, or the shared empty value when the event has fewer
// (inline event.h accessor, INFERRED).
static inline const Unk_BoxedValue& Unk_EventParam(const Unk_Event* pEvent, int i)
{
    return i < pEvent->m_numParams ? pEvent->m_params[i] : g_17697c0;
}

// @func 0x00c03d30 sym=_ZL11sub_0c03d30PcmPKcz
// @func 0x00c03df0 sym=_ZL11sub_0c03df0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c03d30, sub_0c03df0)

// @func 0x00c03f10 sym=_ZN17Unk_NetControllerC2Ev
Unk_NetController::Unk_NetController()
    : m_pSimple(NULL), field_38(0), m_pPhase(NULL), field_48(0), field_5c(0)
{
}

// @func 0x00c03f50 sym=_ZN17Unk_NetControllerD2Ev
// @func 0x00c03f60 sym=_ZN17Unk_NetControllerD0Ev
Unk_NetController::~Unk_NetController()
{
}

// @func 0x00c03f70 sym=_ZN17Unk_NetController4InitEP12NdGameObjectP15Unk_NetCtrlInfo
// Init [string-evidence]: create the histories the object asks for (object slots +0x488
// and +0x490) and record the local peer id.
I32 Unk_NetController::Init(NdGameObject* pObj, Unk_NetCtrlInfo* pInfo)
{
    RECON_ASSERT(Unk_IsNetActive(), "g_ndConfig.m_pNetInfo->IsNetActive()", s_file, "Init", 0x26);
    if (!Unk_IsNetActive()) {
        field_58 = 0;
        return 0;
    }

    if (pObj->vf_488((uint64_t)pInfo)) {
        m_pSimple = new Unk_NetSimpleSnapshot;
        m_pSimple->vf_00(pObj->m_boundFrame, 0, g_1524a70.field_18->field_240.m_frame / 300.0f);
        field_38 = g_1524a70.field_18->field_240.m_frame + 30;
    }

    Unk_NetEventPeer* pPeer = Unk_GetNetSession()->vf_20();
    field_58 = pPeer ? pPeer->vf_00() : 0;

    bool def0 = false;
    field_60 = pInfo->vf_08(0xbdb7d9d9, &def0);

    if (pObj->vf_490((uint64_t)pInfo)) {
        m_pPhase = new Unk_NetPhaseSnapshot;
        field_48 = 0;
        field_60_1 = true;
        bool def2 = true;
        field_60_2 = pInfo->vf_08(0x9b255f95, &def2);
    }
    field_54 = 0;
    return 0;
}

// @func 0x00c04110
// Relocate the two history pointers when they lie in [lo, hi).
void Unk_NetController::sub_0c04110(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pSimple;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pSimple = (Unk_NetSimpleSnapshot*)(q + delta);
    q = (char*)m_pPhase;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pPhase = (Unk_NetPhaseSnapshot*)(q + delta);
}

// @func 0x00c04150
// Network events: 0x3b4cacd2 (time, frame) feeds the frame history; 0xdb77172d (time,
// animation id, phase, frame, looping) feeds the phase history.  Event names UNRESOLVED.
void Unk_NetController::sub_0c04150(void* a1, const Unk_Event* pEvent)
{
    (void)a1;
    const U32 msg = pEvent->m_message;
    if (msg == 0x3b4cacd2) {
        if (m_pSimple && pEvent->m_numParams >= 2) {
            const float t = *(const float*)&pEvent->m_params[0].m_value;
            BoundFrame frame(*(const BoundFrame*)Unk_AsBoxed(&pEvent->m_params[1])->GetPointer());
            m_pSimple->vf_00(frame, 0, t);
        }
    } else if (msg == 0xdb77172d) {
        if (m_pPhase && pEvent->m_numParams >= 4) {
            Unk_NetPhaseSample s;
            s.field_04 = *(const float*)&Unk_EventParam(pEvent, 0).m_value;
            s.field_00 = *(const U32*)&Unk_EventParam(pEvent, 1).m_value;
            s.field_08 = *(const float*)&Unk_EventParam(pEvent, 2).m_value;
            if (const BoundFrame* p =
                    (const BoundFrame*)Unk_AsBoxed(&Unk_EventParam(pEvent, 3))->GetPointer()) {
                s.m_frame = *p;
                s.field_70 = true;
            } else {
                s.field_70 = false;
            }
            s.field_70_1 = *(const bool*)&Unk_EventParam(pEvent, 4).m_value;
            m_pPhase->sub_0c1d390(s);
        }
    }
}

// @func 0x00c04300
void Unk_NetController::sub_0c04300(uint64_t a1, Unk_NetEventPeer* pPeer)
{
    (void)a1;
    field_58 = pPeer ? pPeer->vf_00() : 0;
}

// @func 0x00c04330
bool Unk_NetController::sub_0c04330(uint64_t a1)
{
    if (Unk_GetNetSession()->vf_40())
        return false;
    Unk_NetCtrlTarget* pTarget = vf_10(a1);
    if (pTarget)
        return pTarget->vf_18();
    return true;
}

// Distance between the world positions of two bound frames (|b - a|, x/y/z), the
// locator of `a` taken first.  INFERRED inline helper (identical sequence at each use).
static inline float Unk_FrameDistance(BoundFrame& a, BoundFrame& b)
{
    const Locator la = a.GetLocatorWs();
    const Locator lb = b.GetLocatorWs();
    const __m128 d = _mm_sub_ps(lb.m_pos.m, la.m_pos.m);
    return _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
}

static inline BoundFrame& Unk_ProcessFrame(Process* p)
{
    return static_cast<NdLocatableObject*>(p)->m_boundFrame;
}

// @func 0x00c04390
// True when the object resolved through slot +0x10 is farther from pObj than the
// object of pOther (both handles must resolve; INFERRED role).  pOther's type is
// INFERRED (only its handle at +0x08 is read).
bool Unk_NetController::sub_0c04390(NdGameObject* pObj, const Unk_NetCtrlTarget* pOther)
{
    // The call site tests only al: slot +0x498 is declared U32 in unk/game-object.h.
    if (!Unk_IsNetActive() || !(U8)pObj->vf_498() || Unk_GetNetSession()->vf_40())
        return false;

    Unk_NetCtrlTarget* pTarget = vf_10((uint64_t)pObj);
    const bool notReady = pTarget ? !pTarget->vf_18() : false;
    if (!pOther || notReady)
        return false;

    pTarget = vf_10((uint64_t)pObj);
    if (!pTarget)
        return true;
    Process* pMine = Unk_ProcessFromHandle(pTarget->m_hObject.m_pRec, pTarget->m_hObject.m_id);
    if (!pMine)
        return true;
    Process* pTheirs = Unk_ProcessFromHandle(pOther->m_hObject.m_pRec, pOther->m_hObject.m_id);
    if (!pTheirs)
        return false;

    const float dMine = Unk_FrameDistance(Unk_ProcessFrame(pMine), pObj->m_boundFrame);
    const float dTheirs = Unk_FrameDistance(Unk_ProcessFrame(pTheirs), pObj->m_boundFrame);
    return dMine > dTheirs;
}

// @func 0x00c04680
// When the slot +0x10 target accepts slot +0x20 (with 0) and sub_0c04330 is false:
// once the clock stamp at +0x5c has expired, if the session's local object (slot
// +0x18 with 0) is within 10 of pObj and the target's object is missing or more than
// 1.2 times as far, call slot +0x20 and restamp 10 s ahead.  Without such a target,
// refresh the peer id at +0x58.  Roles INFERRED.
void Unk_NetController::sub_0c04680(NdGameObject* pObj)
{
    if (!Unk_IsNetActive() || !(U8)pObj->vf_498())   // only al is tested (see 0xc04390)
        return;

    Unk_NetCtrlTarget* pTarget = vf_10((uint64_t)pObj);
    if (pTarget && pTarget->vf_20(0)) {
        if (sub_0c04330((uint64_t)pObj))
            return;
        Unk_NetEventPeer* pLocal = Unk_GetNetSession()->vf_18(0);
        if (!pLocal)
            return;
        Process* pLocalObj = Unk_ProcessFromHandle(pLocal->m_hObject.m_pRec, pLocal->m_hObject.m_id);
        if (!pLocalObj || !sub_0a750e0(&field_5c))
            return;
        const float dLocal = Unk_FrameDistance(Unk_ProcessFrame(pLocalObj), pObj->m_boundFrame);
        if (dLocal > 10.0f)
            return;
        // Constants 10.0 (0x118db04) and 1.2 (0x118db08) from the read-only pool.
        Process* pTargetObj = Unk_ProcessFromHandle(pTarget->m_hObject.m_pRec, pTarget->m_hObject.m_id);
        if (pTargetObj &&
            !(Unk_FrameDistance(Unk_ProcessFrame(pTargetObj), pObj->m_boundFrame) > dLocal * 1.2f))
            return;
        vf_20(pObj);
        sub_0a75080(&field_5c, 10.0f);
    } else {
        Unk_NetEventPeer* pPeer = Unk_GetNetSession()->vf_20();
        field_58 = pPeer ? pPeer->vf_00() : 0;
    }
}

// @func 0x00c049f0
// With a frame history and an active session (slot +0x38 false): when sub_0c04330 is
// false or session slot +0x40 is set, move the object to the interpolated snapshot
// locator; otherwise (sub_0c04330 re-evaluated) send the object's locator through slot
// +0x28 at most every 30 frames, or every 30 + (0.8..1.2) * 300 frames while it has not
// moved and bit 0 of +0x60 is clear.  Roles INFERRED.
void Unk_NetController::sub_0c049f0(NdGameObject* pObj)
{
    if (!m_pSimple || !Unk_IsNetActive() || Unk_GetNetSession()->vf_38())
        return;

    if (!sub_0c04330((uint64_t)pObj) || Unk_GetNetSession()->vf_40()) {
        BoundFrame frame;
        m_pSimple->GetSnapshotLocator(&frame);
        pObj->sub_07cddc0(frame);
    } else if (sub_0c04330((uint64_t)pObj)) {
        I32 frame = g_1524a70.field_18->field_240.m_frame;
        const Locator loc = pObj->m_boundFrame.GetLocatorWs();
        if ((_mm_movemask_ps(_mm_cmpeq_ps(loc.m_pos.m, field_10.m_pos.m)) & 7) == 7 &&
            _mm_movemask_ps(_mm_cmpeq_ps(loc.m_rot.m, field_10.m_rot.m)) == 0xf && !field_60) {
            // Constants 0.4, 0.8, 300 from the read-only pool (0x118db0c..0x118db14).
            frame -= (I32)((sub_0c6f700() * 0.4f + 0.8f) * 300.0f);
        }
        if (frame >= field_38) {
            field_54++;
            field_10 = loc;
            vf_28(pObj);
            field_38 = frame + 30;
        }
    }
}

// @func 0x00c04b80
void Unk_NetController::sub_0c04b80(const BoundFrame& frame, U32 id, float t)
{
    m_pSimple->vf_00(frame, id, t);
}

// @func 0x00c04b90
void Unk_NetController::sub_0c04b90()
{
    m_pSimple->vf_10();
}

// @func 0x00c04ba0
bool Unk_NetController::sub_0c04ba0(BoundFrame* pOut)
{
    return m_pSimple->GetSnapshotLocator(pOut);
}

// @func 0x00c04fb0
// True when enough history arrived to start playback (INFERRED role).
bool Unk_NetController::sub_0c04fb0(uint64_t a1)
{
    if (sub_0c04330(a1))
        return (!m_pSimple && !m_pPhase) || field_54 > 2;
    if (!m_pSimple && !m_pPhase)
        return true;
    if (m_pPhase && m_pPhase->m_snapshotCount > 2)
        return true;
    if (m_pSimple && m_pSimple->m_snapshotCount > 1)
        return true;
    return false;
}

// @func 0x00c05060 sym=_ZN17Unk_NetController5vf_38Ev
void Unk_NetController::vf_38()
{
}
