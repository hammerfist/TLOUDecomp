// shared/src/gamelib/ndphys/rigid-body-tracker.cpp (TU 949, 0x9284f0..0x928b74, 6 functions).
// Reconstruction by o55-gphys-1.  Path from the assert file string.
//
// Up to 16 physics bodies are tracked (g_16d8bb0, 0x30 bytes each): each keeps a small sphere at
// the body's position (radius 0.04 on allocation), and every update sweeps the sphere from its
// last position to the body's current one with a shared cast job (g_16d8eb0), probe index kept
// in the tracker.
//
// Names with image evidence: FindTracker, AllocateTracker (assert function names).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/game-object.h"   // Unk_CastJob, sub_0935bc0, sub_0927c10, sub_0927f80
#include "unk/ndphys.h"

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef int32_t  I32;

#define TRACKER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/rigid-body-tracker.cpp"

// The shared cast job (0xd0 bytes, as in the other cast-job owners).  Its destructor is inline
// (the registered one is a COMDAT copy in another object, 0x37240, jumping to sub_0927c10).
struct Unk_TrackerCastJob
{
    U8 m_data[0xd0];

    Unk_TrackerCastJob() { sub_0935bc0((Unk_CastJob*)this); }
    ~Unk_TrackerCastJob() { sub_0927c10((Unk_CastJob*)this); }
};
extern Unk_TrackerCastJob g_16d8eb0;

// Lane 3 of w replaces lane 3 of v (two shufps, as compiled).
static inline __m128 Unk_SetW(__m128 v, __m128 w)
{
    return _mm_shuffle_ps(v, _mm_shuffle_ps(w, v, 0xe7), 0x24);
}

// @func 0x009284f0
// Name: FindTracker [string-evidence: assert function name].  The tracker of pBody, or NULL.
Unk_RigidBodyTracker* FindTracker(const Unk_HkRigidBody* pBody)
{
    RECON_ASSERT(pBody, "pBody", TRACKER_FILE, "FindTracker", 0x14);
    for (U32 i = 0; i < kMaxRigidBodyTrackers; i++) {
        if (g_16d8bb0.m_trackers[i].m_pBody == pBody)
            return &g_16d8bb0.m_trackers[i];
    }
    return NULL;
}

// @func 0x00928650
// Name: AllocateTracker [string-evidence: assert function name].  The tracker of pBody or the
// first free one (NULL when all 16 are taken by other bodies): takes the body, places the sphere
// at the body's position (game space) with radius 0.04 and clears the probe index.
Unk_RigidBodyTracker* AllocateTracker(Unk_HkRigidBody* pBody)
{
    RECON_ASSERT(pBody, "pBody", TRACKER_FILE, "AllocateTracker", 0x1f);
    U32 i;
    Unk_RigidBodyTracker* pTracker;
    for (i = 0; i < kMaxRigidBodyTrackers; i++) {
        pTracker = &g_16d8bb0.m_trackers[i];
        if (pTracker->m_pBody == NULL || pTracker->m_pBody == pBody)
            break;
    }
    if (i == kMaxRigidBodyTrackers)
        return NULL;

    pTracker->m_pBody = pBody;
    __m128 pos = pBody->field_1a0;
    sub_08e22c0(&pos);
    g_16d8bb0.m_trackers[i].m_sphere = Unk_SetW(_mm_blend_ps(pos, g_16d8bb0.m_trackers[i].m_sphere, 8),
                                     _mm_set_ps(0.04f, 0.0f, 0.0f, 0.0f));
    g_16d8bb0.m_trackers[i].m_castIndex = 0xffff;
    return pTracker;
}

// @func 0x00928940
// Stops tracking pBody (no effect when it is not tracked).
void sub_0928940(const Unk_HkRigidBody* pBody)
{
    if (Unk_RigidBodyTracker* pTracker = FindTracker(pBody))
        pTracker->m_pBody = NULL;
}

// @func 0x00928960
// Update: counts the trackers whose body is still simulated (the others lose their probe), opens
// the cast job for that many probes (layer argument 0x17), sweeps each sphere from its last
// position to the body's current one and moves the sphere there, then kicks the job.
void sub_0928960()
{
    U32 count = 0;
    for (U32 i = 0; i < kMaxRigidBodyTrackers; i++) {
        Unk_RigidBodyTracker& t = g_16d8bb0.m_trackers[i];
        if (t.m_pBody && sub_0f69160(t.m_pBody))
            count++;
        else
            t.m_castIndex = 0xffff;
    }
    if (count == 0)
        return;

    Unk_CastJob* pJob = (Unk_CastJob*)&g_16d8eb0;
    sub_0935c70(pJob, count, 1, 0, 0x17, 0, 0);
    U32 index = 0;
    for (U32 i = 0; i < kMaxRigidBodyTrackers; i++) {
        Unk_RigidBodyTracker& t = g_16d8bb0.m_trackers[i];
        if (!t.m_pBody || !sub_0f69160(t.m_pBody))
            continue;
        __m128 sphere = t.m_sphere;
        __m128 pos = t.m_pBody->field_1c0;
        sub_08e22c0(&pos);
        Unk_Vec4 to(pos);
        Unk_Vec4 from(t.m_sphere);
        sub_0935fd0(pJob, index, &from, &to);

        Unk_CastFilter filter;
        filter.field_00 = t.field_08;
        filter.field_10 = (t.m_flags & 1) ? t.m_pBody->m_collidable.m_filterInfo >> 20 : 0;
        sub_0936670(pJob, index, &filter);

        t.m_sphere = Unk_SetW(_mm_blend_ps(to.m, t.m_sphere, 8), sphere);
        t.m_castIndex = (U16)index;
        index++;
    }
    sub_0935e50(pJob, "", 0, "", 0);
}

// @func 0x00928b20
// Waits for the cast job.
void sub_0928b20()
{
    sub_0927f80((Unk_CastJob*)&g_16d8eb0);
}

// @func 0x00928b30 sym=_GLOBAL__sub_I_rigid_body_tracker.cpp
// Static initialiser of the two globals: clears the trackers, constructs the cast job and
// registers its destructor.
Unk_RigidBodyTrackerTable g_16d8bb0;
Unk_TrackerCastJob   g_16d8eb0;
