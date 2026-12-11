// t1ps4/src/game/player/player-collision.cpp (TU 473, 0x483800..0x4866d9, 33 functions; 31 here).
// Reconstruction by o55-gply-14.  Path from the TU's source-path string (database evidence
// unique-cpp-path-string).
//
// The player's collision object: Unk_14b8110 (vtable 0x14b8110, 33 slots, sizeof 0x4a0; embedded
// in the player at +0x1e30 and built by Player::Player 0x49ce70 through 0x4864d0), derived from
// the nd-player-collision base of gamelib (TU 830, not reconstructed; interface declared as
// Unk_NdPlayerCollision in unk/gamelib-player.h).  Class names are placeholders (no type record).
//
// Vtable 0x14b8110 (base slots in brackets): D1 0x486660 [0x7f51d0], D0 0x486670, 0x7f5030,
// 0x4838e0, 0x4858b0, 0x486690, 0x486610, 0x7fb550, 0x7fb580, 0x7fb910, 0x4866a0, 0x485c50,
// 0x485c80, 0x485c60, 0x483a40, 0x483ab0, 0x483a20, 0x483a30, 0x4866b0, 0x4862d0, 0x7fda00,
// 0x4866c0, 0x7fdb70, 0x4864c0, 0x486640, 0x486650, 0x4866d0, 0x485b70, 0x485c40, 0x483b10,
// 0x4858c0, 0x7faa10, then the new slot +0x100 0x483800.
// 0x486690, 0x4866a0, 0x4866b0, 0x4866c0 and 0x4866d0 are in both vtables: inline virtuals of the
// base, emitted in this TU.  They are written here as out-of-line base members (INFERRED form).
// The base constructor is inline (inlined into 0x4864d0); it is defined here for the same reason.
//
// Not reconstructed (claims released, UNRESOLVED):
//   0x483b10 DoMoveProbe (7397 bytes, slot +0xe8): the move probe - too large for this batch.
//   0x485ee0 (1006 bytes, callers in TU 531/539; declared as a free function in
//            unk/game-player.h): nearest object to a position over the net-game manager's
//            list, with a job-scoped allocator - types not declared.
//
// Names: none with evidence; every function keeps its placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/process.h"          // Process, Unk_ProcessFromHandle, GetProcessDeltaTime, sub_0a71ca0, sub_0a7f180
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "unk/bound-frame.h"      // RigidBodyHandle, Locator, Unk_Binding, sub_0a6dec0
#include "unk/game-object.h"      // NdLocatableObject, NdGameObjectSnapshot, sub_0a6c2d0
#include "unk/ndphys.h"           // Unk_CastJob, Unk_ProbeFilter28, Unk_ProbeHitObject, sphere-job functions
#include "unk/game-net.h"         // Unk_NetIsNetGame, g_15d5d40, sub_03eb200
#include "unk/game-ai.h"          // sub_04aac60
#include "unk/gamelib-player.h"   // Unk_NdPlayerCollision
#include "unk/game-player.h"      // Unk_14b8110, Unk_PlayerObj1180, sub_04a0870, sub_04af130, g_15f5110

// Player-game settings block g_15f5110 (owner UNRESOLVED): fields read here [V].
static inline float Unk_15f5110F(size_t off) { return *(const float*)(g_15f5110 + off); }

// Process type ids (Process::field_30) tested by the body-owner walks of vf_60 / vf_98.
// UNRESOLVED: the walks' results are not used (the loops are kept as compiled).
static inline void Unk_WalkBodyOwners(Process* p)
{
    for (; p != NULL; p = static_cast<NdLocatableObject*>(p)->sub_07cdfc0()) {
        if (p->field_30 == 0xdfddf753 || p->field_30 == 0xf812794b)
            break;
    }
}

// @func 0x00483800
// Slot +0x100: initialise for the owner (base init with the g_15f5110 +0x40 / +0x44 settings).
void Unk_14b8110::vf_100(Process* pOwner)
{
    Unk_NdPlayerCollision::vf_10(pOwner, Unk_15f5110F(0x40), *(const bool*)(g_15f5110 + 0x44));
    m_478 = m_48c;
    m_47c = false;
    m_460 = _mm_setzero_ps();
    m_470 = 0.0f;
}

// @func 0x00483850
// The owner process (handle +0x100).  No callers or table references.
Process* Unk_14b8110::sub_0483850() const
{
    return Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
}

// @func 0x004838e0
bool Unk_14b8110::vf_18()
{
    return false;
}

// @func 0x004838f0
// Caller 0x4cbff0.  When the owner's player.cpp object (sub_04af130) exists and either
// sub_04a0870 or slot +0x98 of the owner's +0x1180 object answers true: clear the handle +0x110,
// copy the object's +0x230 vector to +0xb0, +0x154 = +0x150, +0x158 = g_15f5110 +0x40, then the
// owner's slot +0x1a8 with 0.
void Unk_14b8110::sub_04838f0()
{
    Process* pOwner = Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    void* pObj = sub_04af130(pOwner);
    if (pObj == NULL)
        return;
    if (!sub_04a0870(pOwner) && !Unk_PlayerObj1180(pOwner)->vf_98())
        return;
    RigidBodyHandle h;
    sub_0a6dec0(&h, NULL);
    m_110 = h;
    m_b0 = *(const Unk_Vec4*)((const uint8_t*)pObj + 0x230);
    m_154 = m_150;
    m_158 = Unk_15f5110F(0x40);
    static_cast<NdLocatableObject*>(pOwner)->vf_1a8(0);
}

// @func 0x00483a20
float Unk_14b8110::vf_80() const
{
    return m_470;
}

// @func 0x00483a30
float Unk_14b8110::vf_88() const
{
    return m_474;
}

// @func 0x00483a40
// max(+0x494 or +0x490 by the snapshot's +0x434 byte, 2 * vf_78(0) / snapshot +0x1a4) for the
// snapshot of player 0 (not NULL-checked).
float Unk_14b8110::vf_70() const
{
    const uint8_t* pSnap = (const uint8_t*)sub_04aac60(0);
    const float scale = *(const float*)(pSnap + 0x1a4);
    const float r = vf_78(0) / scale;
    float lo;
    if (pSnap[0x434])
        lo = m_494;
    else
        lo = m_490;
    const float r2 = r + r;
    return lo > r2 ? lo : r2;
}

// @func 0x00483ab0
// Snapshot +0x1a4 of player 0 times: g_15f5110 +0x2f8 when > 0, else 0.5 when g_15f5110 +0xc0
// is set, else +0x478.  `a` is not read.
float Unk_14b8110::vf_78(int a) const
{
    const float scale = *(const float*)((const uint8_t*)sub_04aac60(0) + 0x1a4);
    float mult = Unk_15f5110F(0x2f8);
    if (!(mult > 0.0f)) {
        if (g_15f5110[0xc0])
            mult = 0.5f;
        else
            mult = m_478;
    }
    return scale * mult;
}

// @func 0x00485800
// True when probe (i, j) of the sphere job has a hit whose object is not the vf_e0 process of
// the probe's start (a hit without a live process counts).  No callers or table references.
bool Unk_14b8110::sub_0485800(Unk_CastJob* job, int32_t i, int32_t j)
{
    if (!sub_0937810(job, i, j))
        return false;
    Unk_ProbeHitObject hit = sub_0937b40(job, i, j);
    Unk_ProcessHandleRec* pRec = (Unk_ProcessHandleRec*)hit.m_rec;
    if (pRec != NULL && hit.m_pid != 0 && pRec->m_pProcess != NULL &&
        pRec->m_pProcess->field_8c == hit.m_pid) {
        Unk_ProcessHandle h = vf_e0(sub_09376d0(job, i));
        if (pRec == h.m_pRec && hit.m_pid == h.m_id)
            return false;
    }
    return true;
}

// @func 0x004858b0
void Unk_14b8110::vf_20(NdLocatableObject* pObj)
{
    Unk_NdPlayerCollision::vf_20(pObj);
}

// @func 0x004858c0
// Probe filter: layer bits 0x40 | 0x80 (0x80 dropped when g_15f5110 +0x61 is set), +0x08 =
// 0x400, then the owner-state adjustments of sub_04858f0.  The base slot is not called.
void Unk_14b8110::vf_f0(Unk_ProbeFilter28* pFilter)
{
    pFilter->m_layers |= 0xc0;
    if (g_15f5110[0x61])
        pFilter->m_layers &= ~(uint64_t)0x80;
    pFilter->field_08 = 0x400;
    sub_04858f0(pFilter);
}

// @func 0x004858f0
// Outside network games (or when net-game manager sub_03eb200 answers true): drop layer bits
// 0xc0 while the owner is in state 0x6a3a8c4c.  Otherwise drop bit 0x40 while the owner is in
// state 0x6a3a8c4c, 0x5ec9a3e7 or 0x9aa003f4.  The owner is looked up again for each test.
void Unk_14b8110::sub_04858f0(Unk_ProbeFilter28* pFilter)
{
    if (!Unk_NetIsNetGame() || sub_03eb200(g_15d5d40)) {
        if (sub_0a7f180(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id), 0x6a3a8c4c))
            pFilter->m_layers &= ~(uint64_t)0xc0;
    } else if (sub_0a7f180(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id), 0x6a3a8c4c) ||
               sub_0a7f180(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id), 0x5ec9a3e7) ||
               sub_0a7f180(Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id), 0x9aa003f4)) {
        pFilter->m_layers &= ~(uint64_t)0x40;
    }
}

// @func 0x00485b70
bool Unk_14b8110::vf_d8(Unk_ProcessHandle hTarget)
{
    return Unk_NdPlayerCollision::vf_d8(hTarget);
}

// @func 0x00485b80
// Caller 0x695830: forget the +0x120 process when it is p.
void Unk_14b8110::sub_0485b80(Process* p)
{
    if (p == NULL)
        return;
    if (Unk_ProcessFromHandle(m_h120.m_pRec, m_h120.m_id) == p) {
        m_h120.m_pRec = NULL;
        m_h120.m_id = 0;
    }
}

// @func 0x00485c40
Unk_ProcessHandle Unk_14b8110::vf_e0(const Unk_Vec4& pos) const
{
    Unk_ProcessHandle h;
    h.m_pRec = m_h120.m_pRec;
    h.m_id = m_h120.m_id;
    return h;
}

// @func 0x00485c50
void Unk_14b8110::vf_58()
{
    vf_40();
}

// @func 0x00485c60
void Unk_14b8110::vf_68()
{
    vf_58();
    vf_60();
}

// @func 0x00485c80
// Velocity / rotation / identity at +0xb0 / +0xc0 / +0xd0 from the base locator (sub_07faff0)
// over the frame time, when the owner stands on a body owned by a process, or when slot +0x98
// of its +0x1180 object answers true; zero / identity otherwise (and when the frame time is not
// positive).  Then slot +0x48.
void Unk_14b8110::vf_60()
{
    Process* pOwner = Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
    const float dt = GetProcessDeltaTime();
    Unk_Binding binding = static_cast<NdLocatableObject*>(pOwner)->sub_07cdf80();
    const RigidBody* pBody = binding.m_handle.ToBody();
    const __m128 kPointW = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    const __m128 kIdentity = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    if (pBody != NULL && sub_0a6c2d0(pBody) != NULL) {
        const Locator loc = sub_07faff0();
        if (dt > 0.0f) {
            m_b0 = _mm_mul_ps(_mm_blend_ps(loc.m_pos.m, kPointW, 8), UnkV_RecipNR(_mm_set1_ps(dt)));
            m_c0 = loc.m_rot;
            m_d0 = kIdentity;
            Unk_WalkBodyOwners(sub_0a6c2d0(pBody));
        } else {
            m_b0 = _mm_setzero_ps();
            m_c0 = kIdentity;
            m_d0 = kIdentity;
        }
    } else if (Unk_PlayerObj1180(pOwner)->vf_98()) {
        const Locator loc = sub_07faff0();
        __m128 vel = _mm_setzero_ps();
        __m128 rot = kIdentity;
        if (dt > 0.0f) {
            vel = _mm_mul_ps(_mm_blend_ps(loc.m_pos.m, kPointW, 8), UnkV_RecipNR(_mm_set1_ps(dt)));
            rot = loc.m_rot.m;
        }
        m_b0 = vel;
        m_c0 = rot;
        m_d0 = kIdentity;
    } else {
        m_b0 = _mm_setzero_ps();
        m_c0 = kIdentity;
        m_d0 = kIdentity;
    }
    vf_48();
}

// @func 0x004862d0
// +0x160 / +0x15c from g_15f5110 +0x44 / +0x40.  With a positive frame time, when the owner
// stands on a body whose owning process has type id 0x821310d2, sends event 0x91f4ca21 (no
// sender, no parameters) to the owner.  Then the base update.
void Unk_14b8110::vf_98()
{
    m_160 = *(const bool*)(g_15f5110 + 0x44);
    m_15c = Unk_15f5110F(0x40);
    if (GetProcessDeltaTime() > 0.0f) {
        Process* pOwner = Unk_ProcessFromHandle(m_hOwner.m_pRec, m_hOwner.m_id);
        Unk_Binding binding = static_cast<NdLocatableObject*>(pOwner)->sub_07cdf80();
        const RigidBody* pBody = binding.m_handle.ToBody();
        if (pBody != NULL) {
            Process* pBodyProc = sub_0a6c2d0(pBody);
            if (pBodyProc != NULL) {
                Unk_WalkBodyOwners(pBodyProc);
                if (pBodyProc->field_30 == 0x821310d2) {
                    Unk_ProcessHandleRec* pRec = NULL;
                    U32 pid = 0;
                    if (pOwner != NULL) {
                        pRec = pOwner->m_pHandle;
                        pid = pOwner->field_8c;
                    }
                    Unk_BoxedValue p0, p1, p2, p3, ret;
                    p0.m_type = 0;
                    p1.m_type = 0;
                    p2.m_type = 0;
                    p3.m_type = 0;
                    p0.m_value = 0;
                    p1.m_value = 0;
                    p2.m_value = 0;
                    p3.m_value = 0;
                    sub_0a71ca0(&ret, NULL, 0, 0x91f4ca21, pRec, pid, &p0, &p1, &p2, &p3);
                }
            }
        }
    }
    Unk_NdPlayerCollision::vf_98();
}

// @func 0x004864c0
float Unk_14b8110::vf_b8() const
{
    return m_488;
}

// INFERRED: the base constructor is inline in the original (inlined into 0x4864d0).
inline Unk_NdPlayerCollision::Unk_NdPlayerCollision() : m_17c(0)
{
    m_hOwner.m_pRec = NULL;
    m_hOwner.m_id = 0;
    m_h120.m_pRec = NULL;
    m_h120.m_id = 0;
    m_h130.m_pRec = NULL;
    m_h130.m_id = 0;
    m_h140.m_pRec = NULL;
    m_h140.m_id = 0;
    m_h190.m_pRec = NULL;
    m_h190.m_id = 0;
    m_h1a0.m_pRec = NULL;
    m_h1a0.m_id = 0;
    m_h1b0.m_pRec = NULL;
    m_h1b0.m_id = 0;
    sub_0936f00((Unk_CastJob*)m_job1c0);
    sub_0936f00((Unk_CastJob*)m_job290);
    sub_0936f00((Unk_CastJob*)m_job360);
    __atomic_store_n(&m_440, (uint64_t)0, __ATOMIC_SEQ_CST);
}

// @func 0x004864d0 sym=_ZN11Unk_14b8110C2Ev
Unk_14b8110::Unk_14b8110() : m_450(0)
{
    m_488 = 0.5f;
    m_48c = 0.5f;
    m_490 = 1.8f;
    m_494 = 1.05f;
    m_474 = 0.0f;
    m_498 = 0.0f;
}

// @func 0x00486610
void Unk_14b8110::vf_30(Unk_ProbeFilter28* pFilter, const Unk_Vec4& pos)
{
    Unk_NdPlayerCollision::vf_30(pFilter, pos);
    sub_04858f0(pFilter);
}

// @func 0x00486640
float Unk_14b8110::vf_c0() const
{
    return m_498;
}

// @func 0x00486650
float Unk_14b8110::vf_c8() const
{
    return Unk_NdPlayerCollision::vf_c8();
}

// @func 0x00486660 sym=_ZN11Unk_14b8110D1Ev
Unk_14b8110::~Unk_14b8110()
{
}

// @func 0x00486670 sym=_ZN11Unk_14b8110D0Ev

// @func 0x00486690
bool Unk_NdPlayerCollision::vf_28() const
{
    return m_169;
}

// @func 0x004866a0
bool Unk_NdPlayerCollision::vf_50() const
{
    return true;
}

// @func 0x004866b0
void Unk_NdPlayerCollision::vf_90()
{
}

// @func 0x004866c0
Unk_Vec4 Unk_NdPlayerCollision::vf_a8() const
{
    return _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
}

// @func 0x004866d0
float Unk_NdPlayerCollision::vf_d0() const
{
    return 1.0f;
}
