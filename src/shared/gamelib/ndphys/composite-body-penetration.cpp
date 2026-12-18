// shared/src/gamelib/ndphys/composite-body-penetration.cpp (TU 1002, 0x9784f0..0x979936, 14 functions).
// Reconstruction by o55-gphys-3.  Path from the assert file string.
//
// Penetration test of a composite body (a set of game rigid bodies with a parent hierarchy):
// one probe per body-to-parent segment (from the parent to the body) and one past each leaf
// body (1.5 times the vector between two points of its physics body), each cast in both
// directions by a ray job (probe i + m_numProbes is the inverse of probe i).  A body hit by a
// probe gets an impulse (ApplyImpulse) and the composite body's collision layers are switched to
// layer 13 while its probes hit.
//
// Names with image evidence: DisregardCollisionWith, ApplyImpulse (assert function names),
// m_numIgnoreBodies / kMaxIgnoreBodies (assert expression).  The class name is UNRESOLVED
// (Unk_CompositeBodyPenetration, unk/ndphys.h); 0x978b80 contains DisregardCollisionWith inlined
// (same assert line) and keeps a placeholder.
//
// Byte matching: the zeroing loops over the probe states (sub_0978800 and its inlined copies)
// were turned into memset calls by the original compiler; our -ffreestanding build keeps them
// as loops (MISMATCH).
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // RigidBody, RigidBodyHandle, sub_0a6dec0
#include "unk/game-object.h"   // sub_0927f80, sub_0935fa0, sub_0935fc0
#include "unk/ndphys.h"

typedef uint8_t  U8;
typedef uint32_t U32;
typedef int32_t  I32;
typedef int16_t  I16;

#define CBP_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/composite-body-penetration.cpp"

// RigidBodyHandle(pBody) assigned to dst: a handle constructor writing into uninitialised stack and
// a 12-byte assignment (as in havok-world-space.cpp).  INFERRED form.
struct Unk_RawHandle
{
    RigidBody* m_pBody;
    U32        m_id;
};
static inline void Unk_AssignHandle(RigidBodyHandle& dst, const RigidBody* pBody)
{
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, pBody);
    dst.m_id = h.m_id;
    dst.m_pBody = h.m_pBody;
}

// In-range pointer fix-up (src/AGENTS.md idiom).
template <typename T>
static inline void Unk_Relocate(T*& p, int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

// Ignore record of the probe filter: the owner's +0x78 / +0x8c, zero without an owner.
static inline void Unk_SetIgnore(Unk_CastIgnoreHandle& ignore, const Unk_PenetrationOwner* pOwner)
{
    if (pOwner) {
        ignore.field_00 = pOwner->field_78;
        ignore.field_08 = pOwner->field_8c;
    } else {
        ignore.field_00 = 0;
        ignore.field_08 = 0;
    }
}

// @func 0x009784f0
// Init [I] (tail-called from SetQualityType).  Marks the leaf bodies (no other body names them
// as parent) in an aligned stack array, then builds one probe per non-root body (parent -> body)
// and one per leaf (m_to = -1), allocates the per-probe arrays (two entries per probe), clears the
// states, and saves each body's collision layer.
void Unk_CompositeBodyPenetration::sub_09784f0(Unk_CompositeBodyData* pBody)
{
    m_pBody = pBody;
    m_numIgnoreBodies = 0;
    field_38 = 0;

    // INFERRED: an aligned-alloca helper ((p + 15) & ~15 over alloca(n + 16)).
    U8* isLeaf = (U8*)(((uintptr_t)__builtin_alloca(pBody->m_numBodies + 16) + 15) & ~(uintptr_t)15);
    memset(isLeaf, 1, pBody->m_numBodies);

    U32 numBodies = pBody->m_numBodies;
    for (U32 i = 0; i < numBodies; i++) {
        I32 parent = pBody->m_pBodies[i].m_pNode->m_parent;
        if (parent >= 0)
            isLeaf[parent] = 0;
    }
    U32 numLeaves = 0;
    for (U32 i = 0; i < numBodies; i++)
        numLeaves += isLeaf[i];

    U32 numProbes = numBodies - 1 + numLeaves;
    m_numProbes = numProbes;
    m_pProbes = new Unk_CompositeProbe[numProbes];
    for (U32 i = 1; i < numBodies; i++) {
        m_pProbes[i - 1].m_to = i;
        m_pProbes[i - 1].m_from = pBody->m_pBodies[i].m_pNode->m_parent;
    }
    U32 leaf = 0;
    for (U32 i = numBodies - 1; i < m_numProbes; i++) {
        while (!isLeaf[leaf])
            leaf++;
        m_pProbes[i].m_to = -1;
        m_pProbes[i].m_from = leaf;
        leaf++;
    }

    field_20 = new U32[2 * m_numProbes];
    field_28 = new Unk_PenetrationHit[2 * m_numProbes];
    field_30 = new RigidBodyHandle[2 * m_numProbes];
    sub_0978800();

    field_18 = new U32[pBody->m_numBodies];
    for (U32 i = 0; i < pBody->m_numBodies; i++)
        field_18[i] = pBody->m_pBodies[i].m_layer;
    field_3c = true;
}

// @func 0x00978800
// Clear [I]: all probe states to 0 (a memset in the original, see the file header).
void Unk_CompositeBodyPenetration::sub_0978800()
{
    for (U32 i = 0; i < 2 * m_numProbes; i++)
        field_20[i] = 0;
    field_3c = false;
}

// @func 0x00978840
// Copy [I] (tail-called from 0x8fa730): takes the probes, results and ignored bodies of pOther for
// the composite body pBody.
void Unk_CompositeBodyPenetration::sub_0978840(Unk_CompositeBodyData* pBody,
                                               const Unk_CompositeBodyPenetration* pOther)
{
    m_pBody = pBody;
    U32 numProbes = pOther->m_numProbes;
    m_numProbes = numProbes;
    field_38 = pOther->field_38;
    field_3c = pOther->field_3c;
    m_numIgnoreBodies = pOther->m_numIgnoreBodies;
    memcpy(m_ignoreBodies, pOther->m_ignoreBodies, m_numIgnoreBodies * sizeof(RigidBodyHandle));

    m_pProbes = new Unk_CompositeProbe[numProbes];
    memcpy(m_pProbes, pOther->m_pProbes, numProbes * sizeof(Unk_CompositeProbe));

    U32 n = 2 * numProbes;
    field_20 = new U32[n];
    field_28 = new Unk_PenetrationHit[n];
    field_30 = new RigidBodyHandle[n];
    memcpy(field_20, pOther->field_20, n * sizeof(U32));
    memcpy(field_28, pOther->field_28, n * sizeof(Unk_PenetrationHit));
    memcpy(field_30, pOther->field_30, n * sizeof(RigidBodyHandle));

    U32 numBodies = pBody->m_numBodies;
    field_18 = new U32[numBodies];
    memcpy(field_18, pOther->field_18, numBodies * sizeof(U32));
}

// @func 0x009789b0
// Relocate [I]: pointers inside [lo, hi) are moved by delta.
void Unk_CompositeBodyPenetration::sub_09789b0(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_Relocate(m_pBody, delta, lo, hi);
    Unk_Relocate(m_pProbes, delta, lo, hi);
    Unk_Relocate(field_20, delta, lo, hi);
    Unk_Relocate(field_28, delta, lo, hi);
    Unk_Relocate(field_30, delta, lo, hi);
    Unk_Relocate(field_18, delta, lo, hi);
}

// @func 0x00978a50
// Reset [I]: the penetration frame count and the probe states (sub_0978800 inlined).
void Unk_CompositeBodyPenetration::sub_0978a50()
{
    field_38 = 0;
    sub_0978800();
}

// @func 0x00978aa0
// Name: DisregardCollisionWith [string-evidence: assert function name].  Adds pBody to the
// ignored bodies unless it is already there.
void Unk_CompositeBodyPenetration::DisregardCollisionWith(const RigidBody* pBody)
{
    for (U32 i = 0; i < m_numIgnoreBodies; i++) {
        if (m_ignoreBodies[i].ToBody() == pBody)
            return;
    }
    RECON_ASSERT(m_numIgnoreBodies < kMaxIgnoreBodies, "m_numIgnoreBodies < kMaxIgnoreBodies", CBP_FILE,
                 "DisregardCollisionWith", 0x86);
    Unk_AssignHandle(m_ignoreBodies[m_numIgnoreBodies++], pBody);
}

// @func 0x00978b80
// Disregards every body of another composite body (DisregardCollisionWith inlined).
void Unk_CompositeBodyPenetration::sub_0978b80(const Unk_CompositeBodyData* pOther)
{
    for (U32 i = 0; i < pOther->m_numBodies; i++)
        DisregardCollisionWith(pOther->m_pBodies[i].AsBody());
}

// @func 0x00978ca0
// Index of the first probe starting at body, -1 if none [I].
I32 Unk_CompositeBodyPenetration::sub_0978ca0(I32 body) const
{
    for (U32 i = 0; i < m_numProbes; i++) {
        if (m_pProbes[i].m_from == (U32)body)
            return i;
    }
    return -1;
}

// @func 0x00978ce0
// True when a probe starting at body (not the root, and only while g_1520ac4 is set) or its
// inverse hit something [I].
bool Unk_CompositeBodyPenetration::sub_0978ce0(I32 body) const
{
    if (body == 0 || !g_1520ac4)
        return false;
    I32 probe = sub_0978ca0(body);
    if (probe < 0)
        return false;
    return field_20[probe] != 0 || field_20[m_numProbes + probe] != 0;
}

// @func 0x00978d50
// Kick the probes [I]: unless a result is pending and g_1520ac5 is clear, opens 2 * m_numProbes
// rays and sets each probe and its inverse with the collision mask of the probe's body layer
// (from the game collision filter) and the owner to ignore.
void Unk_CompositeBodyPenetration::sub_0978d50()
{
    if (field_3c && !g_1520ac5)
        return;

    Unk_CastJob* pJob = (Unk_CastJob*)m_castJob;
    sub_0935c70(pJob, 2 * m_numProbes, 1, 0, 5, 0, 0);
    for (U32 i = 0; i < m_numProbes; i++) {
        I32 to = m_pProbes[i].m_to;
        U32 from = m_pProbes[i].m_from;

        __m128 p = m_pBody->m_pBodies[from].m_pHkBody->field_1a0;
        sub_08e22c0(&p);
        Unk_Vec4 start = p;
        Unk_Vec4 end;
        I32 body;
        if (to >= 0) {
            __m128 q = m_pBody->m_pBodies[to].m_pHkBody->field_1a0;
            sub_08e22c0(&q);
            end = q;
            body = to;
        } else {
            __m128 q = m_pBody->m_pBodies[from].m_pHkBody->field_1c0;
            sub_08e22c0(&q);
            end = _mm_add_ps(start.m, _mm_mul_ps(_mm_sub_ps(q, start.m), _mm_set1_ps(1.5f)));
            body = from;
        }

        U32 layer = field_18[body];
        sub_0935fd0(pJob, i, &start, &end);
        sub_0935fd0(pJob, m_numProbes + i, &end, &start);

        uint64_t mask = g_16982c0.field_4f8->field_48[layer];
        Unk_CastIgnoreHandle ignore;
        Unk_SetIgnore(ignore, m_pBody->m_pOwner);
        sub_0936310(pJob, i, mask, 0, &ignore);
        Unk_CastIgnoreHandle ignoreInv;
        Unk_SetIgnore(ignoreInv, m_pBody->m_pOwner);
        sub_0936310(pJob, m_numProbes + i, mask, 0, &ignoreInv);
    }
    sub_0935e50(pJob, "", 0, "", 0);
}

// @func 0x00978fd0
// Gather the results [I].  Clears the states; when the job is valid, waits for it, drops the
// ignored bodies that are gone (the last one moves into the hole), and records, for each probe
// and its inverse that hit a game body not ignored, the hit point, the normal (negated for the
// inverse), the body and state 1.  Without any hit: field_3c is set and false returned.
// Otherwise state 2 marks a probe whose start body is hit by the probe ending there (in the same
// direction), and true is returned.
bool Unk_CompositeBodyPenetration::sub_0978fd0()
{
    for (U32 i = 0; i < 2 * m_numProbes; i++)
        field_20[i] = 0;

    Unk_CastJob* pJob = (Unk_CastJob*)m_castJob;
    if (!sub_0935fa0(pJob))
        return false;
    sub_0927f80(pJob);

    for (U32 i = 0; i < m_numIgnoreBodies;) {
        if (m_ignoreBodies[i].ToBody()) {
            i++;
        } else {
            RigidBodyHandle& last = m_ignoreBodies[m_numIgnoreBodies - 1];
            m_ignoreBodies[i].m_id = last.m_id;
            m_ignoreBodies[i].m_pBody = last.m_pBody;
            m_numIgnoreBodies--;
        }
    }

    U32 numHits = 0;
    for (U32 i = 0; i < m_numProbes; i++) {
        bool hit = sub_0936800(pJob, i, 0);
        bool hitInv = sub_0936800(pJob, m_numProbes + i, 0);

        if (hit) {
            RigidBody* pHit = sub_0904fa0(sub_0936b60(pJob, i, 0));
            bool ignored = false;
            if (pHit) {
                for (U32 k = 0; k < m_numIgnoreBodies; k++) {
                    if (pHit == m_ignoreBodies[k].ToBody()) {
                        ignored = true;
                        break;
                    }
                }
            }
            if (pHit && !ignored) {
                field_28[i].field_00 = sub_0936a50(pJob, i, 0).m;
                field_28[i].field_10 = sub_0936ab0(pJob, i, 0).m;
                Unk_AssignHandle(field_30[i], pHit);
                numHits++;
                field_20[i] = 1;
                if (g_16e4370) {
                    // Debug draw of the probe (compiled out): only the two queries remain.
                    sub_09366b0(pJob, i);
                    sub_09366d0(pJob, i);
                }
            } else {
                hit = false;
            }
        }

        if (hitInv) {
            RigidBody* pHit = sub_0904fa0(sub_0936b60(pJob, m_numProbes + i, 0));
            bool ignored = false;
            if (pHit) {
                for (U32 k = 0; k < m_numIgnoreBodies; k++) {
                    if (pHit == m_ignoreBodies[k].ToBody()) {
                        ignored = true;
                        break;
                    }
                }
            }
            if (pHit && !ignored) {
                field_28[m_numProbes + i].field_00 = sub_0936a50(pJob, m_numProbes + i, 0).m;
                field_28[m_numProbes + i].field_10 =
                    _mm_sub_ps(_mm_setzero_ps(), sub_0936ab0(pJob, m_numProbes + i, 0).m);
                Unk_AssignHandle(field_30[m_numProbes + i], pHit);
                numHits++;
                field_20[m_numProbes + i] = 1;
                if (g_16e4370) {
                    sub_09366b0(pJob, m_numProbes + i);
                    sub_09366d0(pJob, m_numProbes + i);
                }
            } else {
                hitInv = false;
            }
        }

        if (!hit && !hitInv && g_16e4370) {
            sub_09366b0(pJob, i);
            sub_09366d0(pJob, i);
        }
    }
    sub_0935fc0(pJob);

    if (numHits == 0) {
        field_3c = true;
        return false;
    }

    field_3c = false;
    U32 numProbes = m_numProbes;
    for (I16 i = 1; i < numProbes; i++) {
        I16 prev = (I16)(m_pProbes[i].m_from - 1);
        if (prev >= 0) {
            if (field_20[prev] != 0)
                field_20[i] = 2;
            if (field_20[m_numProbes + prev] != 0 && field_20[m_numProbes + i] != 1)
                field_20[m_numProbes + i] = 2;
        }
    }
    return true;
}

// @func 0x00979560
// Update the collision layers [I]: each probe's start body saves its layer (unless it is 13) and
// is put on layer 13 while the inverse probe hits (state 1 or 2), else back on the saved layer.
void Unk_CompositeBodyPenetration::sub_0979560()
{
    for (U32 i = 0; i < m_numProbes; i++) {
        U32 from = m_pProbes[i].m_from;
        // Q14: resolve the probe body before loading the state, then select the saved layer on a miss.
        Unk_RigidBodyData* pBody = &m_pBody->m_pBodies[from];
        U32 state = field_20[m_numProbes + i];
        U32 layer = pBody->m_layer;
        if (layer != 13)
            field_18[from] = layer;
        if (state == 1 || state == 2)
            sub_0909670(pBody->AsBody(), 13);
        else
            sub_0909670(pBody->AsBody(), field_18[from]);
    }
}

// @func 0x009795f0
// Post-step update [I] (called from 0x8fc9e0).  With bit 16 of the composite body's first word
// set the job is only closed.  Otherwise the results are gathered, the layers updated, and every
// probe that hit (state 1 or 2) pushes its start body; field_38 counts the frames with a push.
// Below 150 such frames (or with g_16e4371 set) the body registers for the next post-Havok step.
void Unk_CompositeBodyPenetration::sub_09795f0()
{
    if (m_pBody->field_00_b16) {
        sub_0935fc0((Unk_CastJob*)m_castJob);
        return;
    }

    sub_0978fd0();
    sub_0979560();

    bool pushed = false;
    for (U32 i = 0; i < m_numProbes; i++) {
        U32 state = field_20[i];
        if (state == 1 || state == 2) {
            ApplyImpulse(i, m_pBody->m_pBodies[m_pProbes[i].m_from].AsBody(), false);
            pushed = true;
        }
    }
    if (pushed)
        field_38++;
    if (field_38 < 150 || g_16e4371)
        RegisterForPostHavokStep(m_pBody);
}

// @func 0x00979730
// Name: ApplyImpulse [string-evidence: assert function name].  From the probe (or the inverse
// probe), walks up to the first probe with state 1 (through the probe ending at each start body);
// stops at the root.  With that probe's hit body still present (and of kind 1), pushes pBody
// along the hit normal: inverse mass (sub_0a6ca20) * (g_1520ac8 - closing speed), the closing
// speed being min(0, dot(relative velocity at the hit point, normal)).
void Unk_CompositeBodyPenetration::ApplyImpulse(I32 probe, RigidBody* pBody, bool inverse)
{
    RECON_ASSERT(!inverse, "!inverse", CBP_FILE, "ApplyImpulse", 0x1ea);
    I32 i = probe;
    if (inverse)
        i += m_numProbes;

    while (field_20[i] != 1) {
        I32 from;
        if (inverse)
            from = m_pProbes[i - m_numProbes].m_from;
        else
            from = m_pProbes[i].m_from;
        if (from <= 0)
            return;
        i = from - 1;
        if (inverse)
            i += m_numProbes;
    }

    Unk_PenetrationHit hit = field_28[i];
    RigidBody* pHit = field_30[i].ToBody();
    if (!pHit)
        return;
    RigidBody* pOther = sub_0a6c290(pHit);
    if (!pOther)
        return;

    Unk_Vec4 velA = sub_090ae60(pBody, hit.field_00);
    Unk_Vec4 velB = sub_090ae60(pOther, hit.field_00);
    float dot = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(_mm_sub_ps(velA.m, velB.m), hit.field_10)));
    float closing = (0.0f < dot) ? 0.0f : dot;
    float scale = sub_0a6ca20(pBody) * (g_1520ac8 - closing);
    __m128 impulse = _mm_mul_ps(_mm_set1_ps(scale), hit.field_10);
    if (inverse)
        impulse = _mm_sub_ps(_mm_setzero_ps(), impulse);
    sub_090bda0(pBody, impulse, _mm_setzero_ps());
    if (g_16e4370)
        sub_0a6ca20(pBody);   // debug output compiled out [I]
}
