// t1ps4/src/game/player/player-collision.cpp (TU 473, 0x483800..0x4866d9, 33 functions).
// Reconstruction by o55-gply-14.  Path from the TU's source-path string (database evidence
// unique-cpp-path-string).
//
// The player's collision object: Unk_14b8110 (vtable 0x14b8110, 33 slots, sizeof 0x4a0; embedded
// in the player at +0x1e30 and built by Player::Player 0x49ce70 through 0x4864d0), derived from
// the nd-player-collision base of gamelib (TU 830; interface declared as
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
// Initial 31 functions by o55-gply-14. Move probes and nearby actors added by player8.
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
    return Unk_ProcessFromHandle(m_hOwner);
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
    Process* pOwner = Unk_ProcessFromHandle(m_hOwner);
    void* pObj = sub_04af130(pOwner);
    if (pObj == NULL)
        return;
    if (!sub_04a0870(pOwner) && !Unk_PlayerObj1180(pOwner)->vf_98())
        return;
    struct { U64 words[2]; } mem;   // constructed in place by sub_0a6dec0
    RigidBodyHandle& h = (RigidBodyHandle&)mem;
    sub_0a6dec0(&h, NULL);
    // Only the body and the id are copied [V 0x4839b6].
    m_110.m_id = h.m_id;
    m_110.m_pBody = h.m_pBody;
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
    // Q14: the max is written in each branch so that each branch keeps its own field load.
    if (pSnap[0x434])
        return m_494 > r + r ? m_494 : r + r;
    return m_490 > r + r ? m_490 : r + r;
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
        if (sub_0a7f180(Unk_ProcessFromHandle(m_hOwner), 0x6a3a8c4c))
            pFilter->m_layers &= ~(uint64_t)0xc0;
    } else if (sub_0a7f180(Unk_ProcessFromHandle(m_hOwner), 0x6a3a8c4c) ||
               sub_0a7f180(Unk_ProcessFromHandle(m_hOwner), 0x5ec9a3e7) ||
               sub_0a7f180(Unk_ProcessFromHandle(m_hOwner), 0x9aa003f4)) {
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
    if (Unk_ProcessFromHandle(m_h120) == p) {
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
    Process* pOwner = Unk_ProcessFromHandle(m_hOwner);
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
        Process* pOwner = Unk_ProcessFromHandle(m_hOwner);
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
// Q14: the owner handle is initialised ahead of m_110 (whose constructor runs in member order), as
// the original stores +0x100 before +0x110.
inline Unk_NdPlayerCollision::Unk_NdPlayerCollision() : m_hOwner{NULL, 0}, m_17c(0)
{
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

// Additional reconstruction by player8.
#include "unk/player-tu0473-more.h"

#include <math.h>

bool sub_04b3390(Character*,float*);
Unk_Vec4 sub_0937dd0(Unk_CastJob*,int32_t,int32_t);
Unk_ProcessHandle sub_00d3210(Unk_NpcManager*,Unk_ProcessHandle,float);

namespace {
using ProbeVec = Unk_Vec4;
inline float moveLength(__m128 v)
{
    return UnkV_SafeSqrt(UnkV_Dot3(v,v))[0];
}
inline float moveHorizontalLength(__m128 v)
{
    __m128 sq = v*v;
    return UnkV_SafeSqrt(UnkV_Splat0(sq)+UnkV_Splat2(sq))[0];
}
inline __m128 moveUnit(__m128 v)
{
    return UnkV_NormalizeOr(v,UnkV_Dot3(v,v),_mm_setzero_ps());
}
template<class T> T& probeField(void* p,ptrdiff_t offset)
{
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p)+offset);
}
}

namespace {
struct MoveSphere
{
    float t = -1.f;
    __m128 normal = _mm_setr_ps(0,1,0,0);
    U64 surface = 0;
};

// Read the first unfiltered contact of one sphere. With a separated
// pair, a contact facing into the segment is projected into the XZ plane.
MoveSphere firstContact(Unk_14b8110* c,Unk_CastJob* job,I32 i,bool separated)
{
    MoveSphere sphere;
    if (!c->sub_0485800(job,i,0)) return sphere;
    sub_0937e10(job,i,0);
    sub_0937b40(job,i,0);
    sphere.t = sub_0937970(job,i,0).m[0];
    sphere.normal = sub_0937ab0(job,i,0).m;
    if (!i) sphere.surface = sub_0937ba0(job,0,0);
    if (separated && (i ? sphere.normal[1]>0 : sphere.normal[1]<0)) {
        auto flat = _mm_blend_ps(sphere.normal,_mm_setzero_ps(),10);
        sphere.normal = UnkV_NormalizeOr(flat,UnkV_Dot3(flat,flat),sphere.normal);
        if (!i) sphere.surface |= 0x400000;
    }
    return sphere;
}

void storeContact(Unk_CastJob* job,I32 i,Unk_ProbeResult& hit,__m128 normal,U64 surface)
{
    hit.m_surface = surface;
    auto obj = sub_0937b40(job,i,0);
    hit.m_hPid = obj.m_pid;
    hit.m_hRec = obj.m_rec;
    hit.m_normal = normal;
    auto point = sub_0937a60(job,i,0);
    hit.m_point = point.m+sub_0937c30(job,i,0).m;
}

// Only these states enter the zero-displacement overlap pass. The first
// state suppresses all vertical displacement, the others allow upward motion.
bool canSeparate(U32 state)
{
    switch (state) {
    case 0x5ec9a3e7: case 0x643ee14e: case 0x6954787b: case 0xa7eb9162:
    case 0xa81ac044: case 0xb67442a2: case 0x25d76468: case 0x25e31bdb:
    case 0x5abc2b77: case 0xe1939f43: case 0xf34dd4be: case 0xf60bc7de:
    case 0x6a3a8c4c: case 0x77adc34f: case 0x7861af68: case 0x8934fe7e:
    case 0x9aa003f4: case 0xfa711f68: case 0x12d842c0: case 0xbc9990a7:
    case 0xc6766de4:
        return true;
    default:
        return false;
    }
}
float separateSpheres(Unk_14b8110* c,Unk_CastJob* job,ProbeVec& pos,
                      ProbeVec& corrected,Unk_ProbeResult& hit,__m128 upperNormal,U32 state)
{
    corrected = pos;
    __m128 push = _mm_setzero_ps();
    float longest = 0.f;
    float t = -1.f;
    for (I32 i=0; i<2; ++i) {
        for (I32 j=0; j<5; ++j) {
            if (!c->sub_0485800(job,i,j)) continue;
            __m128 offset = -sub_0937dd0(job,i,j).m;
            if (state==0x5ec9a3e7 || offset[1]<0) offset[1] = 0.f;
            float length = moveLength(offset);
            if (length>longest) {
                longest = length;
                push = offset;
            }
            t = 0.f;
            if (sub_0937ba0(job,i,j)&0x200000) c->m_168 = true;
        }
    }
    c->m_178 = moveLength(push);
    corrected = push+corrected.m;
    if (c->sub_0485800(job,1,0)) storeContact(job,1,hit,upperNormal,sub_0937ba0(job,1,0));
    else {
        hit.m_surface = 0;
        hit.m_hRec = nullptr;
        hit.m_hPid = 0;
        hit.m_normal = hit.m_point = _mm_setr_ps(0,1,0,0);
    }
    return t;
}

ProcessSnapshot* moveNpcSnapshot(Process* npc)
{
    if (!npc || !npc->field_80) return nullptr;
    auto* snapshot = (ProcessSnapshot*)npc->field_80;
    if (!sub_0a73a90(snapshot)) return nullptr;
    U32 index = *(const U32*)((const U8*)sub_00c6a30()+0x14);
    snapshot = (ProcessSnapshot*)npc->field_80;
    auto* words = (const U64*)((const U8*)snapshot->m_pTypeRecord+0x20);
    return words[index>>6] & (1ull<<(index&63)) ? snapshot : nullptr;
}
float adjustNpcContact(Character* owner,ProbeVec& pos,ProbeVec& delta,ProbeVec& corrected,
                       Unk_ProbeResult& hit,float fraction)
{
    __m128 motion = delta.m;
    if (!(moveHorizontalLength(motion)>1.17549435e-38f)) return fraction;
    Unk_ProcessHandle nearby;
    {
        Unk_NpcManagerAccess2 access;
        Unk_ProcessHandle self{};
        if (owner) {
            self.m_pRec = owner->m_pHandle;
            self.m_id = owner->field_8c;
        }
        nearby = sub_00d3210(access.m_pMgr,self,4.f);
    }
    if (!Unk_ProcessFromHandleNoMark(nearby.m_pRec,nearby.m_id)) return fraction;
    if (!Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_hRec,hit.m_hPid)) return fraction;
    auto* npc = Unk_ProcessFromHandleNoMark(nearby.m_pRec,nearby.m_id);
    auto* other = Unk_ProcessFromHandle((Unk_ProcessHandleRec*)hit.m_hRec,hit.m_hPid);
    if (!other || other->field_8c!=(npc ? nearby.m_id : 0)) return fraction;
    auto* snapshot = moveNpcSnapshot(Unk_ProcessFromHandleNoMark(nearby.m_pRec,nearby.m_id));
    auto state = sub_0a7f240(owner);
    if (state==0x5ec9a3e7 || state==0x6a3a8c4c) return fraction;
    // The binary assumes the matching actor has a current NPC snapshot here.
    if (!probeField<bool>(snapshot,0x7d3)) return fraction;
    __m128 velocity = probeField<U32>(snapshot,0x7d8)==owner->field_a8 ?
        probeField<__m128>(snapshot,0x7e0) : _mm_setzero_ps();
    float speed = moveHorizontalLength(velocity);
    auto loc = probeField<BoundFrame>(snapshot,0x60).GetLocatorWs();
    if (!(speed<.2f)) return fraction;
    float dot = UnkV_Dot3(moveUnit(motion),hit.m_normal.m)[0];
    if (!(dot>-.7071f)) return fraction;
    auto start = pos.m;
    auto normal = moveUnit(_mm_blend_ps(start-loc.m_pos.m,_mm_setzero_ps(),10));
    float angle = acosf(dot>1.f ? 1.f : dot<-1.f ? -1.f : dot)*57.29578f;
    float blend = (angle-135.f)/-25.f;
    fraction += (1.f-fraction)*(blend<0.f ? 0.f : blend>1.f ? 1.f : blend);
    corrected = start+delta.m*_mm_set1_ps(fraction);
    hit.m_surface = probeField<U64>(snapshot,0x7f0);
    hit.m_normal = normal;
    hit.m_point = corrected;
    return fraction;
}
}

// Slot +0xe8. The inherited header declares only an unresolved void()
// placeholder. The free function models the float-returning ABI called by
// DoMove in TU 830, including the final unused pass index on the stack.

// @func 0x000483b10
float DoMoveProbe(Unk_14b8110* c, Unk_Vec4& pos, Unk_Vec4& delta, Unk_ProbeResult& hit, Unk_ProbeFilter28& filter, Unk_Vec4& corrected, int)
{
    auto* player = static_cast<Character*>(c->sub_0483850());
    float scale = sub_04a4c20(player);
    auto simple = [&](const ProbeVec& start,__m128 offset) {
        sub_0923d00("",0,"");
        float t = _SimpleProbe(&start,&delta,&hit,&filter,c->vf_78(0),false,0,.001f);
        if (t>=0) {
            auto n = hit.m_normal.m;
            auto p = hit.m_point.m;
            corrected = p+n*_mm_set1_ps(c->vf_78(0)+.001f)-offset;
        }
        return t;
    };
    if (sub_04a0870(player)) {
        auto frame = player->m_boundFrame.GetLocatorWs();
        auto offset = UnkQ_Rotate(frame.m_rot.m,_mm_setr_ps(0,.4f,1.2f,.4f));
        ProbeVec start = offset+pos.m;
        float t = simple(start,offset);
        return t>=0 ? t : simple(pos,_mm_setzero_ps());
    }
    if (g_15f5110[0xc0] || c->m_47c) return simple(pos,_mm_setzero_ps());

    alignas(16) U8 storage[0xd0];
    auto* job = reinterpret_cast<Unk_CastJob*>(storage);
    sub_0936f00(job);
    float radius = c->vf_78(0);
    float height = c->vf_70();
    float ceiling;
    float top;
    if (sub_04b3390(player,&ceiling)) {
        float maximum = c->vf_70()*scale-radius;
        auto frame = player->m_boundFrame.GetLocatorWs();
        top = ceiling-frame.m_pos.m[1]-radius;
        if (!(top>radius)) top = radius;
        if (!(top<maximum)) top = maximum;
    } else top = height*scale-radius;

    Unk_ProbeFilter28 local = filter;
    bool stationary = moveLength(delta.m)==0.f;
    if (stationary) local.m_layers &= ~0xc0ull;
    sub_0936fc0(job,2,stationary ? 5 : 1,stationary ? 0x12 : 2,7,nullptr,0);
    sub_0937270(job,0,&pos,&delta,1.f);
    sub_09372b0(job,0,radius);
    sub_09375a0(job,0,&local);
    ProbeVec upper = pos.m+_mm_setr_ps(0,top-radius,0,top-radius);
    sub_0937270(job,1,&upper,&delta,1.f);
    sub_09372b0(job,1,radius);
    sub_09375a0(job,1,&local);
    sub_09370e0(job,"c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/player/player-collision.cpp",
                0xe5,"DoMoveProbe",2);
    sub_0927f80(job);

    auto lo = firstContact(c,job,0,top>radius);
    auto hi = firstContact(c,job,1,top>radius);
    float fraction = -1.f;
    if (moveLength(delta.m)==0.f) {
        U32 state = sub_0a7f240(player);
        if (!canSeparate(state)) {
            sub_0927c10(job);
            return -1.f;
        }
        fraction = separateSpheres(c,job,pos,corrected,hit,hi.normal,state);
    } else {
        auto point = [&](const MoveSphere& sphere) {
            return pos.m+delta.m*_mm_set1_ps(sphere.t)+sphere.normal*_mm_set1_ps(.001f);
        };
        auto lowerPos = point(lo);
        auto upperPos = point(hi);
        bool both = c->sub_0485800(job,0,0) && c->sub_0485800(job,1,0);
        if (both ? hi.t>lo.t : c->sub_0485800(job,0,0)) {
            corrected = lowerPos;
            storeContact(job,0,hit,lo.normal,both ? lo.surface : sub_0937ba0(job,0,0));
            fraction = lo.t;
        } else if (both || c->sub_0485800(job,1,0)) {
            corrected = upperPos;
            storeContact(job,1,hit,hi.normal,sub_0937ba0(job,1,0));
            fraction = hi.t;
        } else sub_0937230(job);
    }
    fraction = adjustNpcContact(player,pos,delta,corrected,hit,fraction);
    sub_0927c10(job);
    return fraction;
}

// @func 0x000485ee0
NdGameObject* sub_0485ee0(Unk_NdPlayerCollision* pColl, Unk_Vec4 pos, float radius)
{
    // Returns the first actor inside the collision radius. The explicit
    // radius argument controls whether to ignore a vertical separation.
    auto inRange = [&](Process* p) {
        if (!p) return false;
        using Test = bool (*)(Process*);
        if ((*reinterpret_cast<Test**>(p))[0x6c0/8](p)) return false;
        auto frame = static_cast<NdGameObject*>(p)->m_boundFrame.GetLocatorWs();
        __m128 delta = pos.m-frame.m_pos.m;
        if (radius>fabsf(delta[1])) delta[1] = 0.f;
        float distance = moveLength(delta);
        return pColl->vf_78(0)>distance;
    };
    auto h = pColl->m_hOwner;
    auto* self = sub_03f42e0(g_15d5d40,Unk_ProcessFromHandle(h));
    for (U32 i=0; i<8; ++i) {
        auto* tracker = sub_03ec900(g_15d5d40,i);
        if (!tracker || tracker==self) continue;
        auto* p = Unk_ProcessFromHandle(tracker->field_08,tracker->field_10);
        if (inRange(p)) return static_cast<NdGameObject*>(p);
    }
    Unk_NpcManagerAccess access;
    I32 count = access.m_pMgr->m_numNpc;
    for (I32 i=0; i<count; ++i) {
        auto* p = sub_00c9250(access.m_pMgr,i);
        if (inRange(p)) return static_cast<NdGameObject*>(p);
    }
    return nullptr;
}
