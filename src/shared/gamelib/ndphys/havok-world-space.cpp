// shared/src/gamelib/ndphys/havok-world-space.cpp (TU 918, 0x8e1c00..0x8e2924, 15 functions).
// Reconstruction by o55-gphys-1.  Path from the assert file string.
//
// The physics world can be expressed in the space of a game-driven rigid body ("world space",
// g_havok.m_ws at g_havok+0x410).  The functions here attach the body, reset the world space and
// convert positions, rotations, locators and transforms between game space and world space with
// the world-space rotation/translation m_qTrans.
//
// Left out: HavokUpdateWorldSpace (0x8e1d20, 1430 bytes; velocity / axis-angle computation),
// not reconstructed in this batch.
//
// The vector math is the physics library's inline quaternion code, written operation for
// operation with intrinsics (helpers below; the library's own names are not used).
#include <stddef.h>
#include <stdint.h>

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
static inline __m128 HkRotateDir(__m128 q, __m128 v)
{
    __m128 w2m = _mm_add_ps(HkNeg(g_1c06690[0x10]), UnkV_Splat3(_mm_mul_ps(q, q)));
    __m128 r = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, v, 0x7f)), _mm_mul_ps(v, w2m));
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v, 0xd2), _mm_permute_ps(q, 0xc9)),
                          _mm_mul_ps(_mm_permute_ps(v, 0xc9), _mm_permute_ps(q, 0xd2)));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), c), r);
    return _mm_add_ps(r, r);
}

// v rotated by the inverse of q (cross product reversed).
static inline __m128 HkRotateInverseDir(__m128 q, __m128 v)
{
    __m128 w2m = _mm_add_ps(HkNeg(g_1c06690[0x10]), UnkV_Splat3(_mm_mul_ps(q, q)));
    __m128 r = _mm_add_ps(_mm_mul_ps(q, _mm_dp_ps(q, v, 0x7f)), _mm_mul_ps(v, w2m));
    __m128 c = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(v, 0xc9), _mm_permute_ps(q, 0xd2)),
                          _mm_mul_ps(_mm_permute_ps(v, 0xd2), _mm_permute_ps(q, 0xc9)));
    r = _mm_add_ps(_mm_mul_ps(UnkV_Splat3(q), c), r);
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
    Unk_AssignHandle(ws.m_hPrevBody, NULL);
    Unk_AssignHandle(ws.m_hBody, NULL);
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
