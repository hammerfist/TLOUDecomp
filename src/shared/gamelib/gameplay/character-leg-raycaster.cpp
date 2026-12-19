// shared/src/gamelib/gameplay/character-leg-raycaster.cpp (TU 796, 0x7bb040..0x7bcab3, 19 functions).
// Reconstruction by recon-obj-c (Phase 3d).  Path from the assert strings.
//
// The leg raycaster of a character (returned by Character slot +0x680): it casts a
// ray per foot each frame through the collision job system (sub_0b5c9f0, callback
// sub_07bc800) and keeps the two foot targets (+0x1e0 / +0x1f0) with their ground
// frames (+0x210 / +0x290).  The character manager updates every raycaster per frame
// (sub_07bb980, players first).
//
// Name with image evidence: SetCharacter (DB, assert function string, expression
// 'pChar').  The class name is UNRESOLVED (Unk_LegRaycaster).  recon-obj-j added the
// constructor / init / reset functions and the ground-hit helpers.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/game-object.h"

#define LEG_RAYCASTER_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/character-leg-raycaster.cpp"

// ---------------------------------------------------------------------------
// External functions / data (roles [I]).
// ---------------------------------------------------------------------------
extern U8 g_181a770[];      // +0x3a8: collision casts gated by g_1773ad0+0x100 [I]
extern U8 g_1773ad0[];
extern U8 g_1a53a60[];      // collision cast queue
typedef void (*Unk_CastCallback)(void* pResult, void* pUser);
void sub_0b5c9f0(void* pQueue, const Unk_Vec4* pStart, const Unk_Vec4* pEnd, U32 a, U32 b, U32 layers,
                 Unk_CastCallback cb, void* pUser);
void sub_07bc800(void* pResult, void* pUser);   // cast callback
void sub_07bb9c0(void* self, Unk_Vec4* pFoot, void* pLeg);   // per-foot update

// The raycaster (0x400 bytes).  [V offsets, roles I]
struct Unk_LegRaycaster
{
    Unk_ProcessHandle m_character;    // +0x000 SetCharacter
    U32               m_mode;
    U8                m_enabled;      // +0x014 sub_07bb8b0
    bool              m_received;
    U8                pad_016[10];
    Unk_Vec4          m_dir;
    float             m_scale;
    U8                pad_034[12];
    U8                m_leg1[0xd0];   // +0x040 record of the second foot
    U8                m_leg0[0xd0];   // +0x110 record of the first foot
    Unk_Vec4          m_foot[2];      // +0x1e0 / +0x1f0 foot targets
    alignas(16) U8    m_hits[2][0x80]; // +0x200 current hits, each frame occupies +0x10..0x6f
    alignas(16) U8    m_prevHits[2][0x80]; // +0x300 previous hits

    void SetCharacter(Process* pChar);
};

// Record written by sub_07bcaa0 (20 bytes). [V]
struct Unk_LegRayDefaults
{
    Unk_Vec4 m_dir;      // (0, -1, 0, 0)
    float    m_scale;    // 1
};

// ===========================================================================

// @func 0x007bcaa0
void sub_07bcaa0(Unk_LegRayDefaults* p)
{
    _mm_storeu_ps((float*)&p->m_dir, _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f));
    p->m_scale = 1.0f;
}

// @func 0x007bb350
// Name: DB 'SetCharacter' [string-evidence: assert function name, expression 'pChar'].
void Unk_LegRaycaster::SetCharacter(Process* pChar)
{
    RECON_ASSERT(pChar, "pChar", LEG_RAYCASTER_FILE, "SetCharacter", 0x20);
    Unk_ProcessHandleRec* rec = NULL;
    U32 id = 0;
    if (pChar) {
        rec = pChar->m_pHandle;
        id = pChar->field_8c;
    }
    m_character.m_pRec = rec;
    m_character.m_id = id;
}

// Ground-hit records: four 0x80-byte entries at +0x200 (current hits of foot 0 / 1, then
// the previous ones at +0x300 / +0x380); byte +0 valid, byte +2 flag, BoundFrame at +0x10.  [V]
static inline U8* LegHit(Unk_LegRaycaster* self, U32 k)
{
    return (U8*)self + 0x200 + (U64)k * 0x80;
}

// A frame built by the second BoundFrame constructor (sub_0a7b8e0, unk/bound-frame.h). [V]
struct Unk_LegHitFrame
{
    alignas(16) U8 m_data[sizeof(BoundFrame)];

    Unk_LegHitFrame() { sub_0a7b8e0((BoundFrame*)m_data); }
    const BoundFrame* Get() const { return (const BoundFrame*)m_data; }
};

// INFERRED: clear the four ground-hit records and reset their frames (inlined in four functions).
static inline void ResetHits(Unk_LegRaycaster* self)
{
    memset(LegHit(self, 0), 0, 0x200);
    *(BoundFrame*)(LegHit(self, 2) + 0x10) = *Unk_LegHitFrame().Get();
    *(BoundFrame*)(LegHit(self, 3) + 0x10) = *Unk_LegHitFrame().Get();
    *(BoundFrame*)(LegHit(self, 0) + 0x10) = *Unk_LegHitFrame().Get();
    *(BoundFrame*)(LegHit(self, 1) + 0x10) = *Unk_LegHitFrame().Get();
}

// INFERRED: disabled, cast defaults (direction (0,-1,0), scale 1, the Unk_LegRayDefaults
// record at +0x20), foot targets cleared, then the reset (inlined in three functions).
static inline void InitRaycaster(Unk_LegRaycaster* self)
{
    self->m_enabled = 0;
    self->m_received = false;
    self->m_mode = 0;
    sub_07bcaa0((Unk_LegRayDefaults*)&self->m_dir);
    memset(&self->m_foot[0], 0, 0x20);
    ResetHits(self);
}

// @func 0x007bb3c0
void sub_07bb3c0(Unk_LegRaycaster* self)
{
    ResetHits(self);
}

// @func 0x007bb780
// INFERRED: ground hit to use for foot `foot`: the previous one (+0x100) when the current
// one is invalid, or when it is unflagged while the previous one is valid and flagged;
// otherwise the current one, unless maxDist > 0 and the two hit positions are further
// apart than maxDist.
const U8* sub_07bb780(Unk_LegRaycaster* self, U32 foot, float maxDist)
{
    const U8* pHit;
    if (self->m_hits[foot][0]
        && (self->m_hits[foot][2] || !self->m_prevHits[foot][0] || !self->m_prevHits[foot][2])) {
        pHit = self->m_hits[foot];
        if (maxDist > 0.0f) {
            __m128 a, b;
            {
                Locator loc = ((BoundFrame*)&self->m_hits[foot][0x10])->GetLocatorWs();
                a = loc.m_pos.m;
            }
            {
                Locator loc = ((BoundFrame*)&self->m_prevHits[foot][0x10])->GetLocatorWs();
                b = loc.m_pos.m;
            }
            __m128 d = _mm_sub_ps(b, a);
            float dist = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(d, d)));
            if (dist > maxDist)
                pHit = self->m_prevHits[foot];
        }
    } else {
        pHit = self->m_prevHits[foot];
    }
    return pHit;
}

// @func 0x007bb1f0
void sub_07bb1f0(Unk_LegRaycaster* self)
{
    InitRaycaster(self);
}

#include "unk/leg-raycast-batch.h"
bool sub_07bbdc0(Unk_LegRaycaster* self, U8* pHit, void* pLeg);   // ground hit of one leg

// @func 0x007bbc50
// INFERRED: when both leg records are ready, refresh the previous ground hits of both
// feet (sub_07bbdc0), copy their +0x70 words into the current hits, and when the
// character's animation data (+0xb0 -> +0x1c) has entries, re-apply the current hit
// positions to their frames.  The character handle is resolved with the access hooks
// but without the field_46 stamp.
void sub_07bbc50(Unk_LegRaycaster* self)
{
    if (!sub_0937210((Unk_CastJob*)self->m_leg0) || !sub_0937210((Unk_CastJob*)self->m_leg1))
        return;
    sub_07bbdc0(self, LegHit(self, 2), self->m_leg0);
    sub_07bbdc0(self, LegHit(self, 3), self->m_leg1);
    *(U64*)(LegHit(self, 0) + 0x70) = *(U64*)(LegHit(self, 2) + 0x70);
    *(U64*)(LegHit(self, 1) + 0x70) = *(U64*)(LegHit(self, 3) + 0x70);
    Unk_ProcessHandleRec* rec = self->m_character.m_pRec;
    U32 id = self->m_character.m_id;
    if (rec == NULL || id == 0)
        return;
    Process* p = rec->m_pProcess;
    if (p == NULL || p->field_8c != id)
        return;
    if (g_177157c | g_177157b)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    if (*(const I32*)(*(const U8* const*)((const U8*)p + 0xb0) + 0x1c) <= 0)
        return;
    // The two feet are written out: each position is a temporary with its own stack slot,
    // while the two locators share one.
    // INFERRED: a zero offset is added to the position before it is written back.
    if (LegHit(self, 0)[0]) {
        BoundFrame* f = (BoundFrame*)(LegHit(self, 0) + 0x10);
        Locator loc = f->GetLocatorWs();
        f->sub_0a7c000(Unk_Vec4(_mm_add_ps(_mm_setzero_ps(), loc.m_pos.m)));
    }
    if (LegHit(self, 1)[0]) {
        BoundFrame* f = (BoundFrame*)(LegHit(self, 1) + 0x10);
        Locator loc = f->GetLocatorWs();
        f->sub_0a7c000(Unk_Vec4(_mm_add_ps(_mm_setzero_ps(), loc.m_pos.m)));
    }
}

inline void* operator new(size_t, void* p) throw() { return p; }


// @func 0x007bb040
// INFERRED: constructor: empty character handle, both leg records and the four ground
// frames constructed, then the initialisation of sub_07bb1f0 (inlined in the original).
void sub_07bb040(Unk_LegRaycaster* self)
{
    self->m_character.m_pRec = NULL;
    self->m_character.m_id = 0;
    sub_0936f00((Unk_CastJob*)self->m_leg1);
    sub_0936f00((Unk_CastJob*)self->m_leg0);
    for (U32 k = 0; k < 4; k++)
        new (LegHit(self, k) + 0x10) BoundFrame();
    InitRaycaster(self);
}

// @func 0x007bb580
// INFERRED: re-initialise (sub_07bb1f0, inlined) when the character's slot +0x6a0 value
// changed, then remember it at +0x10.  The handle is not validated (access hooks only).
void sub_07bb580(Unk_LegRaycaster* self)
{
    Process* p = self->m_character.m_pRec->m_pProcess;
    if (g_177157c | g_177157b)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    U32 v = ((Character*)p)->vf_6a0();
    if (v == self->m_mode)
        return;
    InitRaycaster(self);
    self->m_mode = v;
}

// @func 0x007bb4f0
// INFERRED: transform both foot targets by the 3x4 matrix *pMat (rows x, y, z, t).
void sub_07bb4f0(Unk_LegRaycaster* self, const Unk_Vec4* pMat)
{
    __m128 x = pMat[0].m, y = pMat[1].m, z = pMat[2].m, t = pMat[3].m;
    for (int i = 0; i < 2; i++) {
        __m128 p = self->m_foot[i].m;
        __m128 r = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(p), z),
                              _mm_add_ps(_mm_mul_ps(x, UnkV_Splat0(p)), _mm_mul_ps(UnkV_Splat1(p), y)));
        self->m_foot[i] = Unk_Vec4(_mm_add_ps(t, r));
    }
}

// @func 0x007bb740
void sub_07bb740(Unk_LegRaycaster* self, const Unk_Vec4* pFoot0, const Unk_Vec4* pFoot1)
{
    // Unaligned 16-byte copies in the original (vmovups). [V]
    _mm_storeu_ps((float*)&self->m_foot[0], _mm_loadu_ps((const float*)pFoot0));
    _mm_storeu_ps((float*)&self->m_foot[1], _mm_loadu_ps((const float*)pFoot1));
}

// @func 0x007bb760
void sub_07bb760(const Unk_LegRaycaster* self, Unk_Vec4* pFoot0, Unk_Vec4* pFoot1)
{
    _mm_storeu_ps((float*)pFoot0, _mm_loadu_ps((const float*)&self->m_foot[0]));
    _mm_storeu_ps((float*)pFoot1, _mm_loadu_ps((const float*)&self->m_foot[1]));
}

// @func 0x007bb8b0
// INFERRED: enable / disable; disabling clears the results and both ground frames.
void sub_07bb8b0(Unk_LegRaycaster* self, bool enable)
{
    if (static_cast<U8>(enable) == self->m_enabled)
        return;
    self->m_enabled = enable;
    if (enable)
        return;
    memset((U8*)self + 0x200, 0, 0x100);
    *reinterpret_cast<BoundFrame*>(LegHit(self, 0) + 0x10) = BoundFrame();
    *reinterpret_cast<BoundFrame*>(LegHit(self, 1) + 0x10) = BoundFrame();
}

// @func 0x007bb980
// INFERRED: per-frame update of both feet (called by the character manager).
void sub_07bb980(void* pRaycaster)
{
    Unk_LegRaycaster* self = (Unk_LegRaycaster*)pRaycaster;
    sub_07bb9c0(self, &self->m_foot[0], self->m_leg0);
    sub_07bb9c0(self, &self->m_foot[1], self->m_leg1);
}

// @func 0x007bc720
// INFERRED: queue a ray from *pStart along *pDelta for pChar (layer mask 2 for type
// 0xa5a63e9b, else 4); the callback receives {character handle, tag}.
void sub_07bc720(void* pUnused, Process* pChar, const Unk_Vec4* pStart, const Unk_Vec4* pDelta, U32 tag)
{
    (void)pUnused;
    if (g_181a770[0x3a8] && *(U32*)(g_1773ad0 + 0x100) == 0)
        return;
    struct
    {
        Unk_ProcessHandleRec* m_pRec;
        U32 m_id;
        U32 pad;
        U32 m_tag;
        U8  field_14[0x7c];   // UNRESOLVED: 0x90 bytes in the original's frame, only the head is set
    } user;
    U32 id = 0;
    Unk_ProcessHandleRec* rec = NULL;
    if (pChar) {
        rec = pChar->m_pHandle;
        id = pChar->field_8c;
    }
    user.m_pRec = rec;
    user.m_id = id;
    user.m_tag = tag;
    U32 layers = pChar->field_30 == 0xa5a63e9b ? 2 : 4;
    Unk_Vec4 end(_mm_add_ps(pStart->m, pDelta->m));
    sub_0b5c9f0(g_1a53a60, pStart, &end, 0x22, 5, layers, sub_07bc800, &user);
}

// @func 0x007bc7e0
// INFERRED: flag bit 1 of +0x2f2, valid when bit 1 of +0x272 is set.
bool sub_07bc7e0(const Unk_LegRaycaster* self)
{
    const U8* p = (const U8*)self;
    if (!(p[0x272] & 2))
        return false;
    return (p[0x2f2] & 2) >> 1;
}

namespace {
inline NdLocatableObject* RayOwner(const Unk_LegRaycaster* self)
{
    auto& h = self->m_character;
    if (!h.m_pRec || !h.m_id)
        return nullptr;
    auto* p = h.m_pRec->m_pProcess;
    if (!p || p->field_8c != h.m_id)
        return nullptr;
    if (g_177157c | g_177157b)
        CheckProcessAccessConflict(p);
    if (g_177157d)
        RecordProcessAccess(p, "", 0, "");
    return reinterpret_cast<NdLocatableObject*>(p);
}

inline Unk_LegRayDefaults RaySettings(void* character, U32 mode)
{
    Unk_LegRayDefaults settings;
    sub_07bcaa0(&settings);
    using Settings = void (*)(void*, U32, Unk_LegRayDefaults*);
    reinterpret_cast<Settings>((*static_cast<void***>(character))[0x698/8])(character, mode, &settings);
    return settings;
}

inline Unk_Vec4 FootPosition(BoundFrame& frame, const Unk_Vec4& foot)
{
    auto* parent = frame.GetParentSpace();
    return UnkQ_Rotate(parent->m_rot.m, foot.m) + parent->m_pos.m;
}

inline Unk_Vec4 SurfaceRotation(const Unk_Vec4& normal, const Unk_Vec4& axis)
{
    auto q = sub_0c6e230(normal, axis, true);
    return q.m * UnkV_RsqrtNR(UnkV_Dot4(q.m, q.m));
}
}

// @func 0x007bb9c0
void sub_07bb9c0(void* pSelf, Unk_Vec4* foot, void* leg)
{
    auto* self = static_cast<Unk_LegRaycaster*>(pSelf);
    auto* owner = RayOwner(self);
    auto settings = RaySettings(owner, self->m_mode);
    Unk_Vec4 start = FootPosition(owner->m_boundFrame, *foot).m + settings.m_dir.m * _mm_set1_ps(-0.35f);
    auto* job = static_cast<Unk_CastJob*>(leg);
    job->vf_10(3, 1, 0x801, 13, 0, 0);
    for (int i = 0; i < 3; ++i) {
        sub_0937270(job, i, &start, &settings.m_dir, 1.f);
        sub_09372b0(job, i, 0.01f);
    }
    Unk_ProcessHandle ignore = {};
    sub_09373f0(job, 0, 0x10001a, 0, &ignore);
    sub_09373f0(job, 1, 6, 0, &ignore);
    sub_09373f0(job, 2, 2, 0, &ignore);
    job->vf_18("", 0, "", 3);
}

// @func 0x007bbdc0
bool sub_07bbdc0(Unk_LegRaycaster* self, U8* hit, void* leg)
{
    auto* job = static_cast<Unk_CastJob*>(leg);
    if (!sub_0937210(job))
        return false;
    sub_0927f80(job);
    hit[0] = 1;
    hit[1] = 0;

    Unk_Vec4 fraction[2] = {_mm_set1_ps(-1.f), _mm_set1_ps(-1.f)};
    U64 surface[2] = {};
    Unk_ProbeHitObject object[2] = {};
    for (int i = 0; i < 2; ++i)
        if (sub_09377f0(job, i))
            sub_0937870(job, i, 0, &fraction[i], &surface[i], &object[i]);

    bool alternate = false;
    if (fraction[1].m[0] >= 0.f &&
        Unk_ProcessFromHandle(static_cast<Unk_ProcessHandleRec*>(object[0].m_rec), object[0].m_pid) &&
        (surface[1] & 0x4000)) {
        hit[1] = 1;
        if (sub_09377f0(job, 2)) {
            fraction[0] = sub_0937970(job, 2, 0);
            alternate = fraction[0].m[0] >= 0.f;
        }
    }

    auto* owner = alternate ? nullptr : RayOwner(self);
    auto* frame = reinterpret_cast<BoundFrame*>(hit + 0x10);
    const Unk_Vec4 axis = _mm_setr_ps(1, 0, 0, 0);
    bool found = fraction[0].m[0] >= 0.f;
    if (found) {
        Unk_Vec4 point, normal;
        sub_0937910(job, alternate ? 2 : 0, 0, &point, &normal);
        auto rot = SurfaceRotation(normal, axis);
        if (!alternate)
            frame->sub_0a7c150(Unk_Binding());
        frame->sub_0a7c0a0(rot);
        frame->sub_0a7c000(point);
        if (!alternate)
            frame->sub_0a7c150(Unk_Binding(owner->sub_07cdf20()));
        *reinterpret_cast<U64*>(hit + 0x70) = surface[0];
    } else {
        frame->sub_0a7c000(_mm_setzero_ps());
        frame->sub_0a7c150(Unk_Binding());
        frame->sub_0a7c0a0(SurfaceRotation(_mm_setr_ps(0, 1, 0, 0), axis));
        *reinterpret_cast<U64*>(hit + 0x70) = 0;
    }
    frame->sub_0a7c000(frame->GetLocatorWs().m_pos.m + _mm_setr_ps(0, -0.01f, 0, -0.01f));
    hit[2] = found;
    job->vf_20();
    return true;
}

// @func 0x007bc360
void sub_07bc360(Unk_LegRaycaster* self, Character* character, bool skipDefault)
{
    if (!self->m_enabled || (!self->m_mode && skipDefault))
        return;
    auto settings = RaySettings(character, self->m_mode);
    self->m_dir = settings.m_dir;
    self->m_scale = settings.m_scale;
    Unk_Vec4 delta = settings.m_dir.m * _mm_set1_ps(settings.m_scale);
    auto& frame = RayOwner(self)->m_boundFrame;
    Unk_Vec4 pos[] = {FootPosition(frame, self->m_foot[0]), FootPosition(frame, self->m_foot[1])};
    for (U32 i = 0; i < 2; ++i) {
        Unk_Vec4 start = pos[i].m + settings.m_dir.m * _mm_set1_ps(-0.35f);
        sub_07bc720(self, reinterpret_cast<Process*>(character), &start, &delta, i);
    }
}

// @func 0x007bc800
void sub_07bc800(void* result, void* user)
{
    auto* handle = static_cast<Unk_ProcessHandle*>(user);
    U32 index = *reinterpret_cast<U32*>((U8*)user + 0x10);
    auto* obj = Unk_ProcessFromHandle(handle->m_pRec, handle->m_id);
    if (!obj)
        return;
    using GetRays = Unk_LegRaycaster* (*)(Process*);
    auto* self = reinterpret_cast<GetRays>((*reinterpret_cast<void***>(obj))[0x680/8])(obj);
    auto* owner = reinterpret_cast<NdLocatableObject*>(obj);
    owner->m_boundFrame.GetParentSpace();
    self->m_received = true;
    auto* hit = LegHit(self, index);
    hit[0] = 1;
    hit[2] = *static_cast<U64*>(result) != 0;
    hit[1] = 0;
    auto* point = reinterpret_cast<Unk_Vec4*>((U8*)result + 0x20);
    auto normal = point[1].m;
    auto cross = _mm_permute_ps(normal * _mm_setr_ps(0, 0, 1, 1)
                                 - _mm_permute_ps(normal, 9) * _mm_setr_ps(1, 0, 0, 0), 9);
    auto axis = UnkV_NormalizeOr(cross, UnkV_Dot3(cross, cross), _mm_setr_ps(0, 0, 1, 0));
    Locator loc(point->m, SurfaceRotation(normal, axis).m);
    *reinterpret_cast<BoundFrame*>(hit + 0x10) = BoundFrame(loc, owner->sub_07cdf80());
    auto* item = *reinterpret_cast<U8**>((U8*)result + 0x18);
    auto& id = *reinterpret_cast<U32*>(hit + 0x78);
    if (!item)
        id = 0;
    else if (auto* data = *reinterpret_cast<U8**>(item + 0x38))
        id = *reinterpret_cast<U32*>(data + 0x68);
}
