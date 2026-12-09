// net-phase-snapshot.cpp
//
// TU 1428 (0xc1d130..0xc1d9d4, 8 functions).  Reconstruction by o55-ndnet-2.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-phase-snapshot.cpp
//
// History of the last four animation-phase samples received for a remote object
// (Unk_NetPhaseSnapshot in unk/sce-net.h, class name UNRESOLVED), newest first, and
// the phase interpolated at a playback time that trails the newest sample.  Used by
// nd-net-controller.cpp (TU 1406).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/startup.h"       // g_1524a70
#include "unk/process.h"       // Unk_1524a70_18, Unk_ProcessFromHandle
#include "unk/game-object.h"   // NdGameObject, sub_07dcc00
#include "unk/anim-layer.h"    // sub_09dc4c0, sub_09f99e0
#include "unk/bound-frame.h"   // BoundFrame
#include "unk/sce-net.h"       // Unk_NetPhaseSnapshot, Unk_GetNetSession

#include <stdint.h>

typedef uint32_t U32;
typedef uint8_t  U8;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-phase-snapshot.cpp";

// @func 0x00c1d130 sym=_ZL11sub_0c1d130PcmPKcz
// @func 0x00c1d1f0 sym=_ZL11sub_0c1d1f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c1d130, sub_0c1d1f0)

// @func 0x00c1d310 sym=_ZN20Unk_NetPhaseSnapshotC2Ev
Unk_NetPhaseSnapshot::Unk_NetPhaseSnapshot()
{
    sub_0c1d370();
}

// @func 0x00c1d370
void Unk_NetPhaseSnapshot::sub_0c1d370()
{
    m_snapshotCount = 0;
    field_00 = 0;
    field_08 = 0.0f;
    field_0c = 0.0f;
}

// @func 0x00c1d390
// Insert a sample by time stamp (newest first); a sample older than every stored one
// is dropped, and the oldest falls off when the history is full.
void Unk_NetPhaseSnapshot::sub_0c1d390(Unk_NetPhaseSample s)
{
    if (m_snapshotCount == 0) {
        m_samples[0] = s;
        m_snapshotCount++;
        return;
    }
    for (int i = 0; i < m_snapshotCount; i++) {
        if (s.field_04 >= m_samples[i].field_04) {
            for (int j = kMaxSnapshots - 1; j > i; j--)
                m_samples[j] = m_samples[j - 1];
            m_samples[i] = s;
            if (m_snapshotCount < kMaxSnapshots)
                m_snapshotCount++;
            return;
        }
    }
}

// @func 0x00c1d4d0 sym=_ZN20Unk_NetPhaseSnapshot16GetSnapshotPhaseEP18Unk_NetPhaseSample
// GetSnapshotPhase [string-evidence]: the sample at playback time field_08, interpolated
// between the two stored samples around it.  Sets field_10 to the phase rate between
// them.  False when nothing is stored.
bool Unk_NetPhaseSnapshot::GetSnapshotPhase(Unk_NetPhaseSample* pOut)
{
    if (m_snapshotCount < 2) {
        if (m_snapshotCount == 0)
            return false;
        field_10 = 0.0f;
        *pOut = m_samples[0];
        return true;
    }

    const float t = field_08;
    U32 index = 0;
    float frac = 0.0f;
    for (U32 i = 0; i < m_snapshotCount - 1; i++) {
        index = i;
        frac = 0.0f;
        const float tNext = m_samples[i + 1].field_04;
        if (tNext == 0.0f)
            continue;
        const float tCur = m_samples[i].field_04;
        if (t > tCur)
            break;
        if (t > tNext && tCur >= t) {
            frac = (tCur - t) / (tCur - tNext);
            break;
        }
    }

    pOut->field_00 = m_samples[index].field_00;
    RECON_ASSERT(index < m_snapshotCount - 1, "index < m_snapshotCount - 1", s_file,
                 "GetSnapshotPhase", 0x53);
    const Unk_NetPhaseSample& a = m_samples[index];
    const Unk_NetPhaseSample& b = m_samples[index + 1];
    const float ta = a.field_04;
    const float va = a.field_08;
    const float tb = b.field_04;
    const float vb = b.field_08;
    const float dt = ta - tb;
    float rate = 0.0f;
    if (dt > 0.0f && va - vb > 0.0f)
        rate = (va - vb) / dt;
    field_10 = rate;
    const bool sameAnim = pOut->field_00 == b.field_00;
    if (!sameAnim)
        field_10 = 0.0f;
    float phase = sameAnim ? (0.0f > frac ? 0.0f : frac) : 0.0f;
    if (ta == tb)
        phase = 0.0f;

    if (phase != 0.0f && vb > va && a.field_70_1) {
        // The phase wrapped from 1 to 0 between the samples.
        pOut->field_08 = phase * vb + (1.0f - phase) * (va + 1.0f);
        field_10 = (a.field_08 + 1.0f - b.field_08) / dt;
        if (pOut->field_08 > 1.0f)
            pOut->field_08 += -1.0f;
    } else {
        pOut->field_08 = (1.0f - phase) * va + phase * vb;
    }
    pOut->field_04 = (1.0f - phase) * ta + phase * tb;
    pOut->m_frame = a.m_frame;
    pOut->field_70 = a.field_70;
    pOut->field_70_1 = a.field_70_1;
    return true;
}

// @func 0x00c1d770
// Phase of sample `s`'s animation advanced to field_08 (also stored in field_0c), and
// the playback rate that matches field_10 (clamped to 2; 1 without the animation, 0 for
// a zero-length one).  Without the animation the sample's phase is returned and
// field_0c is left alone.  `flag` and `t` are not read.
float Unk_NetPhaseSnapshot::sub_0c1d770(bool flag, float t, NdGameObject* pObj,
                                       const Unk_NetPhaseSample& s, float* pRate)
{
    (void)flag;
    (void)t;
    const float now = field_08;
    const float stamp = s.field_04;
    Unk_9f99e0_Entry* pEntry = sub_09f99e0(sub_07dcc00(pObj), s.field_00);
    if (!pEntry) {
        *pRate = 1.0f;
        return s.field_08;
    }
    const Unk_9f99e0_Clip* pClip = pEntry->field_28;
    const float speed = pClip->field_24 * pClip->field_1c;
    float phase = (now - stamp) * speed + s.field_08;
    phase = 0.0f > phase ? 0.0f : phase;
    if (pClip->field_24 > 0.0f) {
        *pRate = field_10 / speed;
        if (*pRate > 2.0f)
            *pRate = 2.0f;
    } else {
        *pRate = 0.0f;
    }
    if (phase > 1.0f) {
        if (s.field_70_1)
            phase += -1.0f;
        else
            phase = 1.0f;
    }
    field_0c = phase;
    return phase;
}

// @func 0x00c1d850
// Advance the playback time: towards the newest sample (half the gap when it is
// closer than one frame), kept two frame periods behind the clock, and never behind
// the object's own value (virtual slot +0x8b0).
void Unk_NetPhaseSnapshot::sub_0c1d850()
{
    const float dt = sub_09dc4c0();
    float t = 0.0f;
    if (m_snapshotCount > 2) {
        const float oldest = m_samples[m_snapshotCount - 1].field_04;
        t = oldest > field_08 ? oldest : field_08;
        if (m_samples[2].field_04 > t)
            t = dt * 0.1f + t;
        const Unk_1524a70_18* pTiming = g_1524a70.field_18;
        const float ahead = (m_samples[0].field_04 - t) * pTiming->field_90.m_timeScale;
        t = t + (ahead < dt ? ahead * 0.5f : dt);
        const float lag = pTiming->field_240.m_frame / 300.0f - t;
        // UNRESOLVED: the frame-timing member at +0x1c (inside the declared padding).
        const float period = *(const float*)((const U8*)pTiming + 0x1c);
        const float minLag = period + period;
        t = lag < minLag ? t - (minLag - lag) : t;
    }
    float objTime = 0.0f;
    if (field_00) {
        if (Unk_NetObjectRef* pRef = Unk_GetNetSession()->vf_08(field_00)) {
            // INFERRED: slot +0x8b0 is declared on Character in unk/game-object.h (the
            // first class whose layout reaches it); the object's class is UNRESOLVED.
            if (Process* p = Unk_ProcessFromHandle(pRef->m_hObject.m_pRec, pRef->m_hObject.m_id))
                objTime = ((Character*)p)->vf_8b0();
        }
    }
    field_08 = t > objTime ? t : objTime;
}
