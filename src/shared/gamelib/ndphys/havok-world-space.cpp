// shared/src/gamelib/ndphys/havok-world-space.cpp (TU 918, 0x8e1c00..0x8e2924, 15 functions).
// Reconstruction by o55-gphys-1.  Path from the assert file string.
//
// The physics world can be expressed in the space of a game-driven rigid body ("world space",
// g_havok.m_ws at g_havok+0x410).  The functions here attach the body, reset the world space and
// convert positions, rotations, locators and transforms between game space and world space with
// the world-space rotation/translation m_qTrans.
//
// HavokUpdateWorldSpace (phys7): only changes to a game-driven body update the transform.
// The previous attachment still controls the detach check on nonpositive time steps.
//
// The vector math is the physics library's inline quaternion code, written operation for
// operation with intrinsics (helpers below; the library's own names are not used).
#include <stddef.h>
#include <stdint.h>
#include <math.h>

#include "unk/assert.h"
#include "unk/bound-frame.h"   // RigidBody, RigidBodyHandle, sub_0a6dec0, Locator, UnkQ_*
#include "unk/ndphys.h"

typedef uint8_t  U8;
typedef uint32_t U32;

// ---- helpers ----------------------------------------------------------------------------------

// RigidBodyHandle(pBody) assigned to dst.  INFERRED: in the original a handle constructor and a
// 12-byte assignment; the constructor writes into uninitialised stack (no default-constructor
// stores), so a raw buffer stands in for the temporary.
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

static inline __m128 HkNeg(__m128 v)
{
    return _mm_xor_ps(v, _mm_castsi128_ps(_mm_set1_epi32((int)0x80000000)));
}

// v rotated by unit quaternion q: 2 ((w^2 - 1/2) v + (q.v) q + w (q x v)).
static inline __m128 HkRotateDir(const __m128& q, __m128 v)
{
    const __m128 half = HkNeg(g_1c06690[0x10]);
    const __m128 w = UnkV_Splat3(q);
    __m128 r = _mm_mul_ps(v, _mm_add_ps(half, _mm_mul_ps(w, w)));
    r = _mm_add_ps(r, _mm_mul_ps(q, _mm_dp_ps(q, v, 0x7f)));
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(q, 0xc9), _mm_permute_ps(v, 0xd2)),
                          _mm_mul_ps(_mm_permute_ps(q, 0xd2), _mm_permute_ps(v, 0xc9)));
    r = _mm_add_ps(r, _mm_mul_ps(c, w));
    return _mm_add_ps(r, r);
}

// v rotated by the inverse of q (cross product reversed).
static inline __m128 HkRotateInverseDir(const __m128& q, __m128 v)
{
    const __m128 half = HkNeg(g_1c06690[0x10]);
    const __m128 w = UnkV_Splat3(q);
    __m128 r = _mm_mul_ps(v, _mm_add_ps(half, _mm_mul_ps(w, w)));
    r = _mm_add_ps(r, _mm_mul_ps(q, _mm_dp_ps(q, v, 0x7f)));
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v, 0xc9), _mm_permute_ps(q, 0xd2)),
                          _mm_mul_ps(_mm_permute_ps(v, 0xd2), _mm_permute_ps(q, 0xc9)));
    r = _mm_add_ps(r, _mm_mul_ps(c, w));
    return _mm_add_ps(r, r);
}

// Quaternion product a * b.
static inline __m128 HkQuatMul(__m128 a, __m128 b)
{
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)),
                          _mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)));
    __m128 v = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(a), b), c);
    v = _mm_add_ps(_mm_mul_ps(a, UnkV_Splat3(b)), v);
    __m128 w = _mm_sub_ps(UnkV_Splat3(_mm_mul_ps(a, b)), _mm_dp_ps(a, b, 0x7f));
    return _mm_blend_ps(v, w, 8);
}

// Quaternion product conj(a) * b.
static inline __m128 HkQuatInverseMul(__m128 a, __m128 b)
{
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(a, 0xd2), _mm_permute_ps(b, 0xc9)),
                          _mm_mul_ps(_mm_permute_ps(a, 0xc9), _mm_permute_ps(b, 0xd2)));
    __m128 v = _mm_add_ps(_mm_mul_ps(b, UnkV_Splat3(a)), c);
    v = _mm_sub_ps(v, _mm_mul_ps(a, UnkV_Splat3(b)));
    __m128 w = _mm_dp_ps(a, b, 0xff);
    return _mm_blend_ps(v, w, 8);
}

// Transposed 3x3 rotation (columns c0..c2) applied to v.
static inline __m128 HkRotateInverse3(const __m128* c, __m128 v)
{
    return _mm_or_ps(_mm_or_ps(_mm_dp_ps(c[1], v, 0x72), _mm_dp_ps(c[0], v, 0x71)),
                     _mm_dp_ps(c[2], v, 0x74));
}

// ---- functions --------------------------------------------------------------------------------

// @func 0x008e1c00
// Attaches the world space to pBody (NULL detaches) unless g_havok.field_38 is set.
void sub_08e1c00(const RigidBody* pBody)
{
    Unk_Havok& havok = g_16982c0;
    if (!havok.field_38)
        Unk_AssignHandle(havok.m_ws.m_hBody, pBody);
}

// @func 0x008e1c40
// The body the world space is attached to, NULL when none or gone.
RigidBody* sub_08e1c40()
{
    return g_16982c0.m_ws.m_hBody.ToBody();
}

// @func 0x008e1c60
// Resets the world space: no bodies, identity transforms, zero velocities and flags (called by
// HavokInit).
void sub_08e1c60()
{
    Unk_HavokWorldSpace& ws = g_16982c0.m_ws;
    // Two handle temporaries with their own stack slots (0x8e1c60 frame), not the inlined helper's
    // shared one.
    Unk_RawHandle prev;
    sub_0a6dec0((RigidBodyHandle*)&prev, NULL);
    ws.m_hPrevBody.m_id = prev.m_id;
    ws.m_hPrevBody.m_pBody = prev.m_pBody;
    Unk_RawHandle cur;
    sub_0a6dec0((RigidBodyHandle*)&cur, NULL);
    ws.m_hBody.m_id = cur.m_id;
    ws.m_hBody.m_pBody = cur.m_pBody;
    ws.m_qTrans.m_rotation = g_1c06690[0x1d];
    ws.m_qTrans.m_translation = _mm_setzero_ps();
    ws.m_qPrev.m_rotation = g_1c06690[0x1d];
    ws.m_qPrev.m_translation = _mm_setzero_ps();
    ws.field_60 = _mm_setzero_ps();
    ws.field_70 = _mm_setzero_ps();
    ws.field_80 = false;
    ws.field_81 = false;
}

// @func 0x008e1d00
// Rotation/translation pair from a locator.  INFERRED: argument types (no callers).
void sub_08e1d00(const Locator& loc, Unk_HkQTransform* pOut)
{
    pOut->m_translation = loc.m_pos.m;
    pOut->m_rotation = loc.m_rot.m;
}

// TU-local view of the interface at world +0x88. UNRESOLVED: what slot +0x58 counts.
struct Unk_918WorldQuery {
    void* slots[11];
    int32_t (*vf_58)(void*);
};

static inline __m128 Unk_918InvLength(__m128 squared)
{
    const __m128 r = _mm_rsqrt_ps(squared);
    const __m128 rr = _mm_mul_ps(r, _mm_mul_ps(squared, r));
    return _mm_mul_ps(_mm_mul_ps(r, _mm_set1_ps(0.5f)), _mm_sub_ps(_mm_set1_ps(3.0f), rr));
}

static inline __m128 Unk_918Normalize(__m128 q)
{
    return _mm_mul_ps(q, Unk_918InvLength(_mm_dp_ps(q, q, 0xff)));
}

// Relative quaternion q * conjugate(previous), converted to angular velocity.
static inline __m128 Unk_918Angular(__m128 q, __m128 previous, __m128 rate)
{
    const __m128 zero = _mm_setzero_ps();
    const __m128 cross = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(q, 0xd2), _mm_permute_ps(previous, 0xc9)),
                                    _mm_mul_ps(_mm_permute_ps(q, 0xc9), _mm_permute_ps(previous, 0xd2)));
    const __m128 v = _mm_add_ps(_mm_mul_ps(q, UnkV_Splat3(previous)),
                                _mm_sub_ps(cross, _mm_mul_ps(previous, UnkV_Splat3(q))));
    const __m128 delta = Unk_918Normalize(_mm_blend_ps(v, _mm_dp_ps(q, previous, 0xff), 8));
    const __m128 len2 = _mm_dp_ps(delta, delta, 0x7f);
    if (!(_mm_cvtss_f32(len2) > _mm_cvtss_f32(g_1c06690[0x20])))
        return zero;

    const __m128 w = UnkV_Splat3(delta);
    const float a = _mm_cvtss_f32(_mm_andnot_ps(_mm_set1_ps(-0.0f), w));
    const float angle = a >= 1.0f ? (a > 0.0f ? 0.0f : 3.14159274f) : acosf(a);
    const __m128 sign = _mm_and_ps(_mm_cmplt_ps(w, zero), _mm_set1_ps(-0.0f));
    const __m128 inv = _mm_andnot_ps(_mm_cmple_ps(len2, zero), Unk_918InvLength(len2));
    const __m128 axis = _mm_xor_ps(sign, _mm_mul_ps(delta, inv));
    return _mm_mul_ps(rate, _mm_mul_ps(_mm_set1_ps(angle + angle), axis));
}

#define WORLD_SPACE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/havok-world-space.cpp"

// @func 0x008e1d20
// INFERRED: the second argument is a rate. Only its low float is consumed.
void HavokUpdateWorldSpace(float dt, float invDt)
{
    Unk_HavokWorldSpace& ws = g_16982c0.m_ws;
    RigidBody* active = ws.m_hPrevBody.ToBody();
    RigidBody* body = ws.m_hBody.ToBody();
    const Unk_RigidBodyData* data = reinterpret_cast<const Unk_RigidBodyData*>(body);
    const __m128 zero = _mm_setzero_ps();
    if (dt > 0.0f) {
        if (active != body) {
            active = body;
            ws.m_hPrevBody.m_id = ws.m_hBody.m_id;
            ws.m_hPrevBody.m_pBody = ws.m_hBody.m_pBody;
            if (body) {
                RECON_ASSERTF(data->pad_57[0] == 0, "pBody->GetBucket() == RigidBody::kBucketEarly",
                              WORLD_SPACE_FILE, "HavokUpdateWorldSpace", 0x4c,
                              "Rigid body has to be in early bucket if physics world space is going to be attached to it");
                RECON_ASSERTF(data->field_ac_16 == 2,
                              "pBody->GetEffectiveMotionType() == kRigidBodyMotionTypeGameDriven",
                              WORLD_SPACE_FILE, "HavokUpdateWorldSpace", 0x4d,
                              "Rigid body has to be game driven if physics world space is going to be attached to it");
            }
        }
        if (!active) {
            ws.field_80 = false;
        } else {
            ws.m_qPrev = ws.m_qTrans;
            const Locator& loc = active->m_loc;
            const Locator& prev = active->m_locPrev;
            if (sub_08e97a0(data) != 2 ||
                ((_mm_movemask_ps(_mm_cmpeq_ps(loc.m_pos.m, prev.m_pos.m)) & 7) == 7 &&
                  _mm_movemask_ps(_mm_cmpeq_ps(loc.m_rot.m, prev.m_rot.m)) == 15)) {
                ws.field_60 = ws.field_70 = zero;
                ws.field_80 = false;
            } else {
                Unk_HkQTransform game = {loc.m_rot.m, loc.m_pos.m};
                sub_08e4320();
                const Unk_HkRigidBody* hkBody = data->m_pHkBody;
                Unk_HkQTransform physics;
                physics.m_translation = hkBody->field_1a0;
                __builtin_memcpy(&physics.m_rotation, reinterpret_cast<const U8*>(hkBody) + 0x1e0, 16);
                sub_08e43c0();
                sub_0e22060(&ws.m_qTrans, &game, &physics);
                RECON_ASSERT((_mm_movemask_ps(_mm_cmpunord_ps(zero, ws.m_qTrans.m_translation)) & 7) == 0,
                             "ws.m_qTrans.getTranslation().isOk3()", WORLD_SPACE_FILE, "HavokUpdateWorldSpace", 0x66);
                RECON_ASSERT(_mm_movemask_ps(_mm_cmpunord_ps(ws.m_qTrans.m_rotation, zero)) == 0,
                             "ws.m_qTrans.getRotation().m_vec.isOk4()", WORLD_SPACE_FILE, "HavokUpdateWorldSpace", 0x67);
                ws.m_qTrans.m_rotation = Unk_918Normalize(ws.m_qTrans.m_rotation);
                const __m128 rate = _mm_set1_ps(invDt);
                ws.field_60 = _mm_mul_ps(rate, _mm_sub_ps(ws.m_qTrans.m_translation, ws.m_qPrev.m_translation));
                ws.field_70 = Unk_918Angular(ws.m_qTrans.m_rotation, ws.m_qPrev.m_rotation, rate);
                ws.field_80 = ws.field_81 = true;
            }
        }
    }

    if (g_16982c0.m_pWorld && !active && ws.field_81) {
        sub_08e4320();
        Unk_918WorldQuery** query;
        __builtin_memcpy(&query, reinterpret_cast<const U8*>(g_16982c0.m_pWorld) + 0x88, sizeof(query));
        if (query && (*query)->vf_58(query) <= 9)
            sub_08e1c60();
        sub_08e43c0();
    }
    sub_0903b80();
}

// @func 0x008e22c0
// Point from world space to game space (in place).
void sub_08e22c0(__m128* pPos)
{
    const Unk_HkQTransform& qt = g_16982c0.m_ws.m_qTrans;
    *pPos = _mm_add_ps(HkRotateDir(qt.m_rotation, *pPos), qt.m_translation);
}

// @func 0x008e2350
// Point from game space to world space (in place).
void sub_08e2350(__m128* pPos)
{
    const Unk_HkQTransform& qt = g_16982c0.m_ws.m_qTrans;
    *pPos = HkRotateInverseDir(qt.m_rotation, _mm_sub_ps(*pPos, qt.m_translation));
}

// @func 0x008e23e0
// Transform from world space to game space (in place).
void sub_08e23e0(Unk_HkQTransform* pXf)
{
    pXf->sub_0e24c70(g_16982c0.m_ws.m_qTrans, *pXf);
}

// @func 0x008e2400
// Transform from game space to world space (in place).
void sub_08e2400(Unk_HkQTransform* pXf)
{
    pXf->sub_0e24cf0(g_16982c0.m_ws.m_qTrans, *pXf);
}

// @func 0x008e2420
// Point and rotation from world space to game space (in place).
void sub_08e2420(__m128* pPos, __m128* pRot)
{
    const Unk_HkQTransform& qt = g_16982c0.m_ws.m_qTrans;
    *pPos = _mm_add_ps(HkRotateDir(qt.m_rotation, *pPos), qt.m_translation);
    *pRot = HkQuatMul(qt.m_rotation, *pRot);
}

// @func 0x008e2520
// Point and rotation from game space to world space (in place).
void sub_08e2520(__m128* pPos, __m128* pRot)
{
    const Unk_HkQTransform& qt = g_16982c0.m_ws.m_qTrans;
    *pPos = HkRotateInverseDir(qt.m_rotation, _mm_sub_ps(*pPos, qt.m_translation));
    *pRot = HkQuatInverseMul(qt.m_rotation, *pRot);
}

// @func 0x008e2610
// 3x4 transform from world space to game space (in place).
void sub_08e2610(Unk_HkTransform* pXf)
{
    const Unk_HkQTransform& qt = g_16982c0.m_ws.m_qTrans;
    Unk_HkTransform ws;
    ws.m_translation = qt.m_translation;
    sub_0e20300(ws.m_col, &qt.m_rotation);
    pXf->sub_0e20990(ws, *pXf);
}

// @func 0x008e2660
// 3x4 transform from game space to world space (in place): the rotation columns are rotated by
// the inverse world-space rotation R^T.  The translation becomes R^T (R^T t - T), with T the
// world-space translation: the inverse rotation is applied twice to it, as compiled.
// UNRESOLVED: whether R^T (t - T) was intended.
void sub_08e2660(Unk_HkTransform* pXf)
{
    const Unk_HkQTransform& qt = g_16982c0.m_ws.m_qTrans;
    Unk_HkTransform ws;
    ws.m_translation = qt.m_translation;
    sub_0e20300(ws.m_col, &qt.m_rotation);
    __m128 t = HkRotateInverse3(ws.m_col, pXf->m_translation);
    pXf->m_col[2] = HkRotateInverse3(ws.m_col, pXf->m_col[2]);
    pXf->m_col[1] = HkRotateInverse3(ws.m_col, pXf->m_col[1]);
    pXf->m_col[0] = HkRotateInverse3(ws.m_col, pXf->m_col[0]);
    pXf->m_translation = HkRotateInverse3(ws.m_col, _mm_sub_ps(t, ws.m_translation));
}

// @func 0x008e2760
// Locator from world space to game space (in place).
void sub_08e2760(Locator* pLoc)
{
    const Unk_HkQTransform& qt = g_16982c0.m_ws.m_qTrans;
    __m128 q = qt.m_rotation;
    pLoc->m_pos.m = _mm_add_ps(UnkQ_Rotate(q, pLoc->m_pos.m), qt.m_translation);
    pLoc->m_rot.m = UnkQ_Mul(q, pLoc->m_rot.m);
}

// @func 0x008e2840
// Locator from game space to world space (in place).
void sub_08e2840(Locator* pLoc)
{
    const Unk_HkQTransform& qt = g_16982c0.m_ws.m_qTrans;
    __m128 q = qt.m_rotation;
    pLoc->m_pos.m = UnkQ_InvRotate(q, _mm_sub_ps(pLoc->m_pos.m, qt.m_translation));
    pLoc->m_rot.m = UnkQ_Mul(UnkQ_Conj(q), pLoc->m_rot.m);
}
