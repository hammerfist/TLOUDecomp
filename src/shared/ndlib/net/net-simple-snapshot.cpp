// net-simple-snapshot.cpp
//
// TU 1407 (0xc05070..0xc05eb4, 9 functions).  Reconstruction by o55-ndnet-2.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-simple-snapshot.cpp
//
// History of the last eight (time, frame) pairs received for a remote object, newest
// first, and the locator interpolated at a playback time that trails the clock
// (Unk_NetSimpleSnapshot in unk/sce-net.h, class name UNRESOLVED).  A second history of
// eight 0x40-byte records is kept next to it.  Owned by nd-net-controller.cpp (TU 1406).
//
// Not reconstructed: slot +0x20 (0xc058c0, 1516 bytes: spawns and drives processes from
// the second history; too entangled to rebuild faithfully here).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/startup.h"       // g_1524a70
#include "unk/process.h"       // Unk_1524a70_18
#include "unk/simd-vec.h"      // Unk_Vec4, sub_0cd19b0
#include "unk/bound-frame.h"   // BoundFrame, Locator, sub_0a7b8e0
#include "unk/sce-net.h"       // Unk_NetSimpleSnapshot

#include <stdint.h>
#include <string.h>

typedef uint32_t U32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/net-simple-snapshot.cpp";

// @func 0x00c05070 sym=_ZL11sub_0c05070PcmPKcz
// @func 0x00c05130 sym=_ZL11sub_0c05130PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c05070, sub_0c05130)

// @func 0x00c05250 sym=_ZN21Unk_NetSimpleSnapshotC2Ev
Unk_NetSimpleSnapshot::Unk_NetSimpleSnapshot()
{
    vf_10();
}

// @func 0x00c05380 sym=_ZN21Unk_NetSimpleSnapshot5vf_00ERK10BoundFramejf
// Insert a frame by time stamp (newest first); a frame older than every stored one is
// dropped, and the oldest falls off when the history is full.  Also sets the object id.
void Unk_NetSimpleSnapshot::vf_00(const BoundFrame& frame, U32 id, float t)
{
    field_08 = id;
    if (m_snapshotCount == 0) {
        m_samples[0].field_00 = t;
        m_samples[0].m_frame = frame;
        m_snapshotCount++;
        return;
    }
    for (int i = 0; i < m_snapshotCount; i++) {
        if (t >= m_samples[i].field_00) {
            for (int j = kMaxSnapshots - 1; j > i; j--)
                m_samples[j] = m_samples[j - 1];
            m_samples[i].field_00 = t;
            m_samples[i].m_frame = frame;
            if (m_snapshotCount < kMaxSnapshots)
                m_snapshotCount++;
            return;
        }
    }
}

// @func 0x00c05470 sym=_ZN21Unk_NetSimpleSnapshot5vf_08EjRK18Unk_NetSimpleEvent
// Same insertion into the second history, for records of this object only.
void Unk_NetSimpleSnapshot::vf_08(U32 id, const Unk_NetSimpleEvent& e)
{
    if (field_08 != id)
        return;
    if (m_eventCount == 0) {
        m_events[0] = e;
        m_eventCount++;
        return;
    }
    for (int i = 0; i < m_eventCount; i++) {
        if (e.field_00 >= m_events[i].field_00) {
            // UNRESOLVED: the image shifts records member by member (+0x00, +0x04, +0x08
            // qword, +0x10, +0x20 16 bytes, +0x30), skipping +0x14..+0x1f and +0x34..+0x3f,
            // while the insertion below copies all 0x40 bytes; the element's copy
            // assignment is therefore not trivial in the original.  The whole-record copy
            // here differs only in those padding bytes.
            for (int j = kMaxSnapshots - 1; j > i; j--)
                m_events[j] = m_events[j - 1];
            m_events[i] = e;
            if (m_eventCount < kMaxSnapshots)
                m_eventCount++;
            return;
        }
    }
}

// @func 0x00c05550 sym=_ZN21Unk_NetSimpleSnapshot5vf_10Ev
// Reset: clear both histories (each memset covers the array and its count) and reset
// every frame.
void Unk_NetSimpleSnapshot::vf_10()
{
    field_08 = 0;
    field_10 = 0.0f;
    // INFERRED: sizes 0x384 / 0x204 are the arrays plus their counts.
    memset(m_samples, 0, sizeof(m_samples) + sizeof(m_snapshotCount));
    memset(m_events, 0, sizeof(m_events) + sizeof(m_eventCount));
    for (int i = 0; i < kMaxSnapshots; i++) {
        // UNRESOLVED: the original passes a second argument (0) to the 0xa7b8e0
        // constructor, which does not read it.  The temporary is built here in raw storage.
        alignas(16) char frame[sizeof(BoundFrame)];
        sub_0a7b8e0((BoundFrame*)frame);
        m_samples[i].m_frame = *(const BoundFrame*)frame;
    }
}

// @func 0x00c05680 sym=_ZN21Unk_NetSimpleSnapshot18GetSnapshotLocatorEP10BoundFrame
// GetSnapshotLocator [string-evidence]: the frame at playback time field_10 (0: the
// clock less 0.2 s), interpolated between the two stored frames around it and bound
// like the nearer one.  With fewer than three frames, the newest is copied and the
// result is false.
bool Unk_NetSimpleSnapshot::GetSnapshotLocator(BoundFrame* pOut)
{
    const U32 count = m_snapshotCount;
    if (count < 3) {
        if (count)
            *pOut = m_samples[0].m_frame;
        return false;
    }

    float t = field_10;
    if (t == 0.0f)
        t = g_1524a70.field_18->field_240.m_frame / 300.0f + -0.2f;
    U32 index = 0;
    float frac = 0.0f;
    for (U32 i = 0; i < count - 1; i++) {
        index = i;
        frac = 0.0f;
        const float tNext = m_samples[i + 1].field_00;
        if (tNext == 0.0f)
            continue;
        const float tCur = m_samples[i].field_00;
        if (t > tCur)
            break;
        if (t > tNext && tCur >= t) {
            frac = (tCur - t) / (tCur - tNext);
            break;
        }
    }

    const Unk_NetSimpleSample& a = m_samples[index];
    const Unk_NetSimpleSample& b = m_samples[index + 1];
    float phase = a.field_00 == b.field_00 ? 0.0f : frac;
    if (frac < 0.0f)
        phase = 0.0f;
    RECON_ASSERT(index < count - 1, "index < m_snapshotCount - 1", s_file,
                 "GetSnapshotLocator", 0x80);

    const Locator la = m_samples[index].m_frame.GetLocatorWs();
    const Locator lb = m_samples[index + 1].m_frame.GetLocatorWs();
    const __m128 tv = _mm_set1_ps(phase);
    const __m128 pos = _mm_add_ps(la.m_pos.m, _mm_mul_ps(tv, _mm_sub_ps(lb.m_pos.m, la.m_pos.m)));
    const Unk_Vec4 ra = la.m_rot;
    const Unk_Vec4 rb = lb.m_rot;
    const Unk_Vec4 rot = sub_0cd19b0(ra, rb, Unk_Vec4(tv));
    const Locator loc(pos, rot.m);
    const U32 nearer = phase < 0.5f ? index : index + 1;
    *pOut = BoundFrame(loc, m_samples[nearer].m_frame);
    return true;
}

// @func 0x00c05eb0 sym=_ZN21Unk_NetSimpleSnapshot5vf_28Ev
U32 Unk_NetSimpleSnapshot::vf_28()
{
    return field_08;
}
