// shared/src/ndlib/render/particle/particle-node-state.cpp (TU 1464, 0xc57a80..0xc59525, 7 functions).
// Reconstruction by o55-rpart-4; UpdateFieldState, sub_0c58e00 and sub_0c59390 by render-32.
// Path from the TU's assert-file string.  All 7 functions are reconstructed.
//
// Field node state: the parameters of a particle definition's field nodes are
// evaluated (particle-eval.cpp, TU 1332) into 0x100-byte states.
//
// UpdateFieldState also builds the node's world matrix (local Euler transform times the
// instance's world locator) and rotates the direction / axis vectors; sub_0c58e00 and
// sub_0c59390 evaluate a node with a context of their own (Unk_PartEvalCtxView).  The
// matrix helpers below reproduce the inlined quaternion-to-rows, affine product and
// affine inverse sequences.
//
// Names with image evidence: UpdateFieldState (assert __FUNCTION__); state +0x30
// 'direction' and +0x40 'axis' (assert text '!IsHuge(fstate->direction.GetVec4())').
// Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"      // Unk_Vec4
#include "unk/particle-ngen.h" // field node / state views
#include "unk/render.h"        // sub_0cd1360 (Euler angles to quaternion)

// @func 0x00c57a80 sym=_ZL11sub_0c57a80PcmPKcz
// @func 0x00c57b40 sym=_ZL11sub_0c57b40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c57a80, sub_0c57b40)

// Rotation matrix of quaternion q, as inlined at 0xc58fcc..0xc59096: the off-diagonal
// sums a, differences b and the diagonal d (w lanes cleared).  The rows are
// (d.x, a.y, b.z), (b.x, d.y, a.z) and (a.x, b.y, d.z).
static inline void UnkP_QuatTerms(__m128 q, __m128* pA, __m128* pB, __m128* pD)
{
    __m128 q2 = _mm_add_ps(q, q);
    __m128 yzx = _mm_permute_ps(q, 9);
    __m128 zxy = _mm_permute_ps(q, 0x12);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 zero = _mm_setzero_ps();
    __m128 a = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2));
    __m128 b = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2));
    __m128 d = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    *pA = _mm_blend_ps(a, zero, 8);
    *pB = _mm_blend_ps(b, zero, 8);
    *pD = _mm_blend_ps(d, zero, 8);
}

static inline void UnkP_QuatRows(__m128 q, __m128* pRows)
{
    __m128 a, b, d;
    UnkP_QuatTerms(q, &a, &b, &d);
    pRows[0] = _mm_blend_ps(_mm_blend_ps(a, d, 1), b, 4);
    pRows[1] = _mm_blend_ps(_mm_blend_ps(d, b, 1), a, 4);
    pRows[2] = _mm_blend_ps(_mm_blend_ps(b, a, 1), d, 4);
}

// v (x, y, z) through the rows of an affine matrix: z*m2 + (x*m0 + y*m1).
static inline __m128 UnkP_XformVec(__m128 v, const __m128* m)
{
    return _mm_add_ps(_mm_mul_ps(m[2], UnkV_Splat2(v)),
                      _mm_add_ps(_mm_mul_ps(m[0], UnkV_Splat0(v)), _mm_mul_ps(m[1], UnkV_Splat1(v))));
}

// Matrix of the rows l[0..2] (vectors) and l[3] (point) through m.
static inline void UnkP_AffineMul(__m128* pOut, const __m128* l, const __m128* m)
{
    pOut[0] = UnkP_XformVec(l[0], m);
    pOut[1] = UnkP_XformVec(l[1], m);
    pOut[2] = UnkP_XformVec(l[2], m);
    pOut[3] = _mm_add_ps(m[3], UnkP_XformVec(l[3], m));
}

// Inverse of an affine matrix (rows r[0..2], translation r[3]), as inlined at 0xc5941c and
// 0xc585eb: the 3x3 part through cross products and the reciprocal of the determinant
// (one Newton step, w cleared); the translation becomes -t times the inverse, w = 1.
static inline void UnkP_AffineInverse(__m128* pOut, const __m128* r)
{
    __m128 zero = _mm_setzero_ps();
    __m128 c01 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(r[0], _mm_permute_ps(r[1], 9)),
                                           _mm_mul_ps(_mm_permute_ps(r[0], 9), r[1])), 9);
    __m128 c20 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(_mm_permute_ps(r[0], 9), r[2]),
                                           _mm_mul_ps(r[0], _mm_permute_ps(r[2], 9))), 9);
    __m128 c12 = _mm_permute_ps(_mm_sub_ps(_mm_mul_ps(r[1], _mm_permute_ps(r[2], 9)),
                                           _mm_mul_ps(_mm_permute_ps(r[1], 9), r[2])), 9);
    __m128 nt = _mm_sub_ps(zero, r[3]);
    __m128 det = UnkV_Splat0(UnkV_HSum3(_mm_mul_ps(r[2], c01)));
    __m128 inv = _mm_blend_ps(UnkV_RecipNR(det), zero, 8);
    // Transpose of (c12, c20, c01).
    __m128 lo = _mm_unpacklo_ps(c12, c20);
    __m128 hi = _mm_unpackhi_ps(c12, c20);
    __m128 t0 = _mm_shuffle_ps(lo, c01, 0x04);
    __m128 t1 = _mm_shuffle_ps(lo, c01, 0x1e);
    __m128 t2 = _mm_shuffle_ps(hi, c01, 0x24);
    pOut[0] = _mm_mul_ps(t0, inv);
    pOut[1] = _mm_mul_ps(t1, inv);
    pOut[2] = _mm_mul_ps(t2, inv);
    __m128 t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(nt), t2),
                          _mm_add_ps(_mm_mul_ps(UnkV_Splat0(nt), t0), _mm_mul_ps(UnkV_Splat1(nt), t1)));
    pOut[3] = _mm_add_ps(_mm_mul_ps(t, inv), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x00c57c60
// Updates the state of every field node of the context's definition (0x100 bytes each).
// Returns the node count.
// UNRESOLVED: the second argument is never read.
uint32_t sub_0c57c60(Unk_PartFieldState* pStates, void* pArg, Unk_PartEvalCtx* pCtx)
{
    const Unk_PartSystemDef* pDef = pCtx->m_pDef;
    uint32_t n = pDef->m_numNodes;
    Unk_PartFieldNode** ppNodes = pDef->m_ppNodes;
    for (uint32_t i = 0; i < n; ++i) {
        Unk_PartFieldNode* pNode = ppNodes[i];
        UpdateFieldState(&pStates[i], pNode, pCtx);
    }
    return n;
}

// State bytes past Unk_PartFieldState::field_78 (its pad_7c).  [V] offsets
#define UNKP_STATE(T, pState, off) (*(T*)((char*)(pState) + (off)))

// IsHuge (assert text '!IsHuge(fstate->direction.GetVec4())'): some x, y, z lane at or
// above 1e20 in magnitude, or infinite / NaN.  [V] 0xc58a32..0xc58a67
static inline bool UnkP_IsHuge(__m128 v)
{
    __m128 abs3 = _mm_castsi128_ps(_mm_setr_epi32(0x7fffffff, 0x7fffffff, 0x7fffffff, 0));
    __m128 exp3 = _mm_castsi128_ps(_mm_setr_epi32(0x7f800000, 0x7f800000, 0x7f800000, 0));
    if (!UnkV_AllTrue(_mm_cmplt_ps(_mm_and_ps(v, abs3), _mm_set1_ps(1e20f))))
        return true;
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v, exp3), _mm_set1_ps(__builtin_huge_valf()))) != 0;
}

#define PARTICLE_NODE_STATE_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/particle-node-state.cpp"

// @func 0x00c57cc0
// Evaluates a field node into its 0x100-byte state: position (+0x00), Euler angles
// (+0x10), scale (+0x20), three floats and the fields of the node type (2..8), then the
// node's script entries (sub_0b7e9f0).  The node's world matrix is the local transform
// (Euler rotation scaled by +0x20, position +0x00) times the instance's world locator
// (scaled by the instance scale with m_flags & 8): its position goes to +0xe0 and its
// inverse to +0xa0..+0xdf; +0xf0 is the length of the scale.  The direction (+0x30) and
// axis (+0x40) of types 2..4, 6 and 7 are rotated into the space chosen by node byte +7
// (type 7 takes the local y axis as its axis), with the two '!IsHuge' asserts for type 7.
// Kept as in the image: the world locator is fetched twice (GetLocatorWs).
void UpdateFieldState(Unk_PartFieldState* pState, const Unk_PartFieldNode* pNodeArg, Unk_PartEvalCtx* pCtx)
{
    const Unk_PartFieldNodeU* pNode = (const Unk_PartFieldNodeU*)pNodeArg;
    __builtin_memset(pState, 0, 0x100);
    _mm_storeu_ps(pState->field_00, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_20)), pCtx).m);
    _mm_storeu_ps(pState->field_10, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_30)), pCtx).m);
    _mm_storeu_ps(pState->field_20, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_40)), pCtx).m);
    pState->field_60 = sub_0b7b4e0(pCtx, pNode->field_08);
    pState->field_64 = sub_0b7b4e0(pCtx, pNode->field_0c);
    pState->field_68 = sub_0b7b4e0(pCtx, pNode->field_10);
    switch (pNode->m_type) {
    case 2:
        _mm_storeu_ps(pState->field_30, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_50)), pCtx).m);
        break;
    case 3:
        _mm_storeu_ps(pState->field_30, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_50)), pCtx).m);
        break;
    case 4:
        _mm_storeu_ps(pState->field_30, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_50)), pCtx).m);
        pState->field_6c = sub_0b7b4e0(pCtx, pNode->field_60[0]);
        pState->field_70 = sub_0b7b4e0(pCtx, pNode->field_60[1]);
        break;
    case 5:
        pState->field_74 = sub_0b7b4e0(pCtx, pNode->field_50[0]);
        break;
    case 6:
        _mm_storeu_ps(&pState->field_40, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_50)), pCtx).m);
        break;
    case 7:
        _mm_storeu_ps(pState->field_30, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_50)), pCtx).m);
        pState->field_78 = sub_0b7b4e0(pCtx, pNode->field_60[1]);
        UNKP_STATE(float, pState, 0x7c) = sub_0b7b4e0(pCtx, pNode->field_60[2]);
        UNKP_STATE(float, pState, 0x80) = sub_0b7b4e0(pCtx, pNode->field_60[3]);
        UNKP_STATE(float, pState, 0x84) = sub_0b7b4e0(pCtx, pNode->field_60[4]);
        UNKP_STATE(float, pState, 0x88) = sub_0b7b4e0(pCtx, pNode->field_60[5]);
        UNKP_STATE(uint32_t, pState, 0x98) = *(const uint8_t*)pNode->field_60;
        break;
    case 8:
        UNKP_STATE(float, pState, 0x8c) = sub_0b7b4e0(pCtx, pNode->field_50[0]);
        _mm_storeu_ps(&pState->field_50, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_60)), pCtx).m);
        break;
    }
    uint32_t count = pNode->field_16;
    if (count != 0)
        sub_0b7e9f0(pState, &pCtx->m_pDef->field_c8[pNode->field_14], pCtx, count);

    // Spaces of the instance.
    Unk_ParticleInst* pInst = ((Unk_PartEvalCtxView*)pCtx)->m_pInst;
    __m128 parentRot;
    if (!(pInst->m_flags & 0x800))
        parentRot = pInst->m_frame.GetParentSpace()->m_rot.m;
    else
        parentRot = UnkP_InstParentLoc(pInst)->m_rot.m;
    __m128 worldRot;
    if (!(pInst->m_flags & 0x800)) {
        Locator loc = pInst->m_frame.GetLocatorWs();
        worldRot = loc.m_rot.m;
    } else {
        Locator loc = pInst->m_loc;
        worldRot = loc.m_rot.m;
    }
    __m128 rotRows[3];
    UnkP_QuatRows(worldRot, rotRows);
    __m128 worldPos;
    if (!(pInst->m_flags & 0x800)) {
        Locator loc = pInst->m_frame.GetLocatorWs();
        worldPos = loc.m_pos.m;
        worldRot = loc.m_rot.m;
    } else {
        Locator loc = pInst->m_loc;
        worldPos = loc.m_pos.m;
        worldRot = loc.m_rot.m;
    }
    __m128 world[4];
    UnkP_QuatRows(worldRot, world);
    world[3] = _mm_blend_ps(worldPos, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    if (pInst->m_flags & 8) {
        const float* pScale = UnkP_InstScale(pInst);
        __m128 s = _mm_setr_ps(pScale[0], pScale[1], pScale[2], 1.0f);
        __m128 zero = _mm_setzero_ps();
        __m128 diag[4];
        diag[0] = _mm_blend_ps(zero, s, 1);
        diag[1] = _mm_blend_ps(zero, s, 2);
        diag[2] = _mm_blend_ps(zero, s, 4);
        diag[3] = _mm_blend_ps(zero, s, 8);
        __m128 scaled[4];
        UnkP_AffineMul(scaled, diag, world);
        world[0] = scaled[0];
        world[1] = scaled[1];
        world[2] = scaled[2];
        world[3] = scaled[3];
    }
    UNKP_STATE(uint16_t, pState, 0x9c) = (uint16_t)pNode->m_type;
    UNKP_STATE(uint16_t, pState, 0x9e) = pNode->field_06;
    UNKP_STATE(uint32_t, pState, 0x90) = pNode->field_05;
    UNKP_STATE(uint32_t, pState, 0x94) = pNode->field_04;

    // Local transform: Euler rotation scaled by +0x20, at +0x00; then the world matrix.
    __m128 angles = _mm_loadu_ps(pState->field_10);
    Unk_Vec4 q = sub_0cd1360(angles[0], angles[1], angles[2], 0);
    __m128 local[4];
    UnkP_QuatRows(q.m, local);
    __m128 one = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    __m128 s = _mm_blend_ps(one, _mm_loadu_ps(pState->field_20), 7);
    __m128 zero = _mm_setzero_ps();
    __m128 diag[4];
    diag[0] = _mm_blend_ps(zero, s, 1);
    diag[1] = _mm_blend_ps(zero, s, 2);
    diag[2] = _mm_blend_ps(zero, s, 4);
    diag[3] = _mm_blend_ps(zero, s, 8);
    __m128 rows[4];
    rows[0] = local[0];
    rows[1] = local[1];
    rows[2] = local[2];
    rows[3] = _mm_blend_ps(one, _mm_loadu_ps(pState->field_00), 7);
    __m128 scaledLocal[4];
    UnkP_AffineMul(scaledLocal, diag, rows);
    __m128 node[4];
    UnkP_AffineMul(node, scaledLocal, world);
    _mm_storeu_ps(&UNKP_STATE(float, pState, 0xe0), node[3]);
    __m128 inv[4];
    UnkP_AffineInverse(inv, node);
    _mm_storeu_ps(&UNKP_STATE(float, pState, 0xa0), inv[0]);
    _mm_storeu_ps(&UNKP_STATE(float, pState, 0xb0), inv[1]);
    _mm_storeu_ps(&UNKP_STATE(float, pState, 0xc0), inv[2]);
    _mm_storeu_ps(&UNKP_STATE(float, pState, 0xd0), inv[3]);
    __m128 sc = _mm_loadu_ps(pState->field_20);
    UNKP_STATE(float, pState, 0xf0) = _mm_cvtss_f32(UnkV_SafeSqrt(UnkV_Dot3(sc, sc)));

    // Space of the direction and axis.
    __m128 m[3];
    uint32_t space = pNode->m_dirSpace;
    if (space == 3) {
        m[0] = UnkP_XformVec(local[0], rotRows);
        m[1] = UnkP_XformVec(local[1], rotRows);
        m[2] = UnkP_XformVec(local[2], rotRows);
    } else if (space == 2) {
        m[0] = rotRows[0];
        m[1] = rotRows[1];
        m[2] = rotRows[2];
    } else if (space == 1) {
        UnkP_QuatRows(parentRot, m);
    } else {
        m[0] = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        m[1] = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        m[2] = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
    }
    switch (pNode->m_type) {
    case 2:
    case 3:
        _mm_storeu_ps(pState->field_30, UnkP_XformVec(_mm_blend_ps(_mm_loadu_ps(pState->field_30), zero, 8), m));
        break;
    case 4:
        _mm_storeu_ps(pState->field_30, UnkP_XformVec(_mm_blend_ps(_mm_loadu_ps(pState->field_30), zero, 8), m));
        if (pState->field_6c > 1.0f)
            pState->field_6c = 1.0f;
        break;
    case 6:
        _mm_storeu_ps(&pState->field_40, UnkP_XformVec(_mm_blend_ps(_mm_loadu_ps(&pState->field_40), zero, 8), m));
        break;
    case 7:
        _mm_storeu_ps(pState->field_30, UnkP_XformVec(_mm_blend_ps(_mm_loadu_ps(pState->field_30), zero, 8), m));
        _mm_storeu_ps(&pState->field_40, UnkP_XformVec(_mm_blend_ps(local[1], zero, 8), m));
        RECON_ASSERT(!UnkP_IsHuge(_mm_loadu_ps(pState->field_30)), "!IsHuge(fstate->direction.GetVec4())",
                     PARTICLE_NODE_STATE_FILE, "UpdateFieldState", 0xb7);
        RECON_ASSERT(!UnkP_IsHuge(_mm_loadu_ps(&pState->field_40)), "!IsHuge(fstate->axis.GetVec4())",
                     PARTICLE_NODE_STATE_FILE, "UpdateFieldState", 0xb8);
        break;
    }
}

// @func 0x00c58b20
// Evaluates the definition's own node (field_e8) into a state: the vectors and floats
// of its mode (m_mode non-zero or zero), then the two common floats and the node's
// table entries (sub_0b7e9f0).
void sub_0c58b20(Unk_PartFieldState* pState, Unk_PartEvalCtx* pCtx)
{
    pState->field_40 = sub_0b7b4e0(pCtx, pCtx->m_pDef->field_60);
    const Unk_PartFieldNode* pNode = pCtx->m_pDef->field_e8;
    __m128 v20 = _mm_loadu_ps(pNode->field_20);   // read before the mode test (0xc58b58)
    if (pNode->m_mode != 0) {
        _mm_storeu_ps(pState->field_00, sub_0b7b750(Unk_Vec4(v20), pCtx).m);
        _mm_storeu_ps(pState->field_10, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_30)), pCtx).m);
        _mm_storeu_ps(pState->field_20, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_40)), pCtx).m);
        pState->field_60 = sub_0b7b4e0(pCtx, pNode->field_14);
        pState->field_4c = sub_0b7b4e0(pCtx, pNode->field_60);
        _mm_storeu_ps(pState->field_30, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_50)), pCtx).m);
        pState->field_64 = sub_0b7b4e0(pCtx, pNode->field_64);
        pState->field_68 = sub_0b7b4e0(pCtx, pNode->field_68);
        pState->field_6c = sub_0b7b4e0(pCtx, pNode->field_6c);
        pState->field_70 = sub_0b7b4e0(pCtx, pNode->field_70);
        pState->field_74 = sub_0b7b4e0(pCtx, pNode->field_74);
        pState->field_78 = sub_0b7b4e0(pCtx, pNode->field_78);
    } else {
        _mm_storeu_ps(pState->field_00, sub_0b7b750(Unk_Vec4(v20), pCtx).m);
        _mm_storeu_ps(pState->field_10, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_30)), pCtx).m);
        pState->field_50 = sub_0b7b4e0(pCtx, pNode->field_50[3]);
        pState->field_4c = sub_0b7b4e0(pCtx, pNode->field_60);
        pState->field_54 = sub_0b7b4e0(pCtx, pNode->field_50[0]);
        pState->field_58 = sub_0b7b4e0(pCtx, pNode->field_50[1]);
        pState->field_5c = sub_0b7b4e0(pCtx, pNode->field_50[2]);
        _mm_storeu_ps(pState->field_30, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_40)), pCtx).m);
    }
    pState->field_44 = sub_0b7b4e0(pCtx, pNode->field_04);
    pState->field_48 = sub_0b7b4e0(pCtx, pNode->field_08);
    uint32_t count = pNode->field_0e;
    if (count != 0)
        sub_0b7e9f0(pState, &pCtx->m_pDef->field_c8[pNode->field_0c], pCtx, count);
}

// @func 0x00c58e00
// World matrix of the definition's node (sub_0c58b20) for an instance: the space of the
// instance (definition byte +0x4d: 1 parent space, 2 world locator, otherwise identity;
// the instance's stored locators when m_flags & 0x800), moved by pRec's offset and
// rotated by pRec's quaternion, scaled by the instance scale when m_flags & 8, then the
// node's local transform (Euler angles state +0x10, position state +0x00) applied in
// front.  Also returns state +0x20 and state +0x30 as a direction in that matrix.
// UNRESOLVED: no direct caller; the record type of pRec is unknown.
void sub_0c58e00(Unk_Mat44* pOut, Unk_Vec4* pVec20, Unk_Vec4* pDir, Unk_PartSystemDef* pDef,
                 const Unk_PartNodeRec* pRec, Unk_ParticleInst* pInst)
{
    Unk_PartEvalCtxView ctx;
    Unk_PartFieldState state;
    uint64_t frames = UnkP_InstFrameWord(pInst);
    ctx.m_t0 = (float)((uint32_t)frames - pRec->m_startFrame) / 300.0f;
    ctx.m_t1 = (float)(uint32_t)((frames >> 36) & 0xfff) / 300.0f;
    ctx.m_t2 = 0.0f;
    ctx.m_pDef = pDef;
    ctx.m_pInst = pInst;
    ctx.m_seed = pRec->m_seed;
    sub_0c58b20(&state, (Unk_PartEvalCtx*)&ctx);

    uint32_t mode = UnkP_DefSpaceMode(pDef);
    __m128 pos;
    __m128 rot;
    if (pInst->m_flags & 0x800) {
        if (mode == 1) {
            pos = UnkP_InstParentLoc(pInst)->m_pos.m;
            rot = UnkP_InstParentLoc(pInst)->m_rot.m;
        } else if (mode == 2) {
            pos = pInst->m_loc.m_pos.m;
            rot = pInst->m_loc.m_rot.m;
        } else {
            pos = _mm_setzero_ps();
            rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        }
    } else {
        if (mode == 1) {
            const Locator* pLoc = pInst->m_frame.GetParentSpace();
            pos = pLoc->m_pos.m;
            rot = pLoc->m_rot.m;
        } else if (mode == 2) {
            Locator loc = pInst->m_frame.GetLocatorWs();
            pos = loc.m_pos.m;
            rot = loc.m_rot.m;
        } else {
            pos = _mm_setzero_ps();
            rot = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        }
    }

    // Space matrix: rotation rot * pRec->m_rot, origin pos + rot(pRec->m_offset).
    __m128 space[4];
    __m128 origin = _mm_add_ps(pos, UnkQ_Rotate(rot, _mm_loadu_ps(pRec->m_offset)));
    UnkP_QuatRows(UnkQ_Mul(rot, _mm_loadu_ps(pRec->m_rot)), space);
    space[3] = _mm_blend_ps(origin, _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), 8);
    if (pInst->m_flags & 8) {
        const float* pScale = UnkP_InstScale(pInst);
        __m128 s = _mm_setr_ps(pScale[0], pScale[1], pScale[2], 1.0f);
        __m128 zero = _mm_setzero_ps();
        __m128 diag[4];
        diag[0] = _mm_blend_ps(zero, s, 1);
        diag[1] = _mm_blend_ps(zero, s, 2);
        diag[2] = _mm_blend_ps(zero, s, 4);
        diag[3] = _mm_blend_ps(zero, s, 8);
        __m128 scaled[4];
        UnkP_AffineMul(scaled, diag, space);
        space[0] = scaled[0];
        space[1] = scaled[1];
        space[2] = scaled[2];
        space[3] = scaled[3];
    }

    // Local matrix of the node in front of the space.
    __m128 local[4];
    __m128 angles = _mm_loadu_ps(state.field_10);
    Unk_Vec4 q = sub_0cd1360(angles[0], angles[1], angles[2], 0);
    UnkP_QuatRows(q.m, local);
    local[3] = _mm_loadu_ps(state.field_00);
    _mm_storeu_ps((float*)pVec20, _mm_loadu_ps(state.field_20));
    __m128 out[4];
    UnkP_AffineMul(out, local, space);
    pOut->row[0].m = out[0];
    pOut->row[1].m = out[1];
    pOut->row[2].m = out[2];
    pOut->row[3].m = out[3];
    pDir->m = UnkP_XformVec(_mm_blend_ps(_mm_loadu_ps(state.field_30), _mm_setzero_ps(), 8), out);
}

// @func 0x00c59390
// The matrix that UpdateFieldState leaves at state +0xa0..+0xdf (the inverse of the
// node's world matrix) for a node evaluated with a fresh context, inverted again.
// UNRESOLVED: no direct caller.
void sub_0c59390(Unk_Mat44* pOut, Unk_PartSystemDef* pDef, const Unk_PartFieldNode* pNode,
                 Unk_ParticleInst* pInst, uint16_t seed)
{
    Unk_PartEvalCtxView ctx;
    Unk_PartFieldState state;
    uint64_t frames = UnkP_InstFrameWord(pInst);
    ctx.m_t0 = (float)((uint32_t)frames - UnkP_InstStartFrame(pInst)) / 300.0f;
    ctx.m_t1 = (float)(uint32_t)((frames >> 36) & 0xfff) / 300.0f;
    ctx.m_t2 = 0.0f;
    ctx.m_pDef = pDef;
    ctx.m_pInst = pInst;
    ctx.m_seed = seed;
    UpdateFieldState(&state, pNode, (Unk_PartEvalCtx*)&ctx);

    // INFERRED: state +0xa0..+0xdf is inside Unk_PartFieldState::pad_7c.
    const float* pM = (const float*)&state + 0x28;
    __m128 r[4];
    r[0] = _mm_loadu_ps(pM + 0);
    r[1] = _mm_loadu_ps(pM + 4);
    r[2] = _mm_loadu_ps(pM + 8);
    r[3] = _mm_loadu_ps(pM + 12);
    __m128 out[4];
    UnkP_AffineInverse(out, r);
    pOut->row[0].m = out[0];
    pOut->row[1].m = out[1];
    pOut->row[2].m = out[2];
    pOut->row[3].m = out[3];
}
