// feature-db-ref.cpp
//
// TU 713, 28 functions, 0x006eb0b0 .. 0x006ed4d2.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/feature/feature-db-ref.cpp
//
// What it is: accessors of references into the feature (climbing edge) database.  An edge
// reference holds the edge record (m_pSrcEdge [N]) and the handle of the rigid body the edge
// moves with; the accessors return the edge's vertices and normals in world space (rotated by
// the body locator and, for points, translated), the edge flags, and grab orientations built
// with the basis-to-quaternion helper sub_0c6e230.  Also here: a closest-point query, three
// initialisers of a 0x28-byte filter record, and a small registry of edge databases whose
// transient flag bits are cleared in one sweep.
//
// Names with image evidence (assert __FUNCTION__ strings): GetVert0, GetVert1, GetTopNormal,
// GetWallNormal, GetFlags, GetGrabQuaternionSpiderMode, GetGameObject.  The class names are
// UNRESOLVED (Unk_ placeholders in unk/feature.h).
//
// Edge vectors are loaded from three floats with w = y (the image builds (x, y, z, y)), see
// Unk_LoadFloat3.
//
// Reconstructed by o55-gspl-1.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // RigidBodyHandle::ToBody, UnkQ_Rotate, sub_0a6dec0
#include "unk/game-object.h"     // sub_0a6c2d0
#include "unk/ndphys.h"          // sub_0a6c270, sub_0a6c2b0, sub_0909540
#include "unk/feature.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/feature/feature-db-ref.cpp";

void*   g_1620260[100];
int32_t g_1620580;

// (x, y, z, y): unpacklo(unpacklo(x, z), unpacklo(y, y)) of splats.  The w lane is y in the
// image (vmovsd/vpermilps 0xc4/0x54/vunpckhps); INFERRED source form, the codegen differs.
static inline __m128 Unk_LoadFloat3(Unk_FeatureFloat3 v)
{
    __m128 x = _mm_set1_ps(v.x), y = _mm_set1_ps(v.y), z = _mm_set1_ps(v.z);
    return _mm_unpacklo_ps(_mm_unpacklo_ps(x, z), _mm_unpacklo_ps(y, y));
}

// v . up with w ignored, lane 0 only (no splat), as compared against 0.99.
static inline float Unk_Dot3f(__m128 a, __m128 b)
{
    return _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(a, b)));
}

// Rotation-quaternion z axis, negated: -(2(xz + wy), 2(yz - wx), 1 - 2(x^2 + y^2), *).
static inline __m128 Unk_NegQuatZAxis(__m128 q)
{
    __m128 x = UnkV_Splat0(q), z = UnkV_Splat2(q), y = UnkV_Splat1(q), w = UnkV_Splat3(q);
    __m128 sq = _mm_mul_ps(q, q);
    __m128 a = _mm_add_ps(_mm_mul_ps(x, z), _mm_mul_ps(w, y));
    __m128 b = _mm_sub_ps(_mm_mul_ps(y, z), _mm_mul_ps(w, x));
    __m128 zero = _mm_setzero_ps();
    __m128 c = _mm_sub_ps(zero, _mm_add_ps(UnkV_Splat0(sq), UnkV_Splat1(sq)));
    __m128 r = _mm_unpackhi_ps(_mm_unpackhi_ps(a, c), b);
    r = _mm_add_ps(_mm_add_ps(r, r), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    return _mm_sub_ps(zero, r);
}

// @func 0x006eb0b0
Unk_Vec4 Unk_FeatureEdgeRef::GetVert0() const
{
    RECON_ASSERT(m_pSrcEdge != NULL, "m_pSrcEdge != NULL", s_file, "GetVert0", 0x13);
    if (const RigidBody* pBody = m_handle.ToBody()) {
        Locator loc = sub_06e2ec0(pBody);
        __m128 p = Unk_LoadFloat3(m_pSrcEdge->m_vert0);
        return _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, p), loc.m_pos.m);
    }
    return Unk_LoadFloat3(m_pSrcEdge->m_vert0);
}

// @func 0x006eb1e0
Unk_Vec4 Unk_FeatureEdgeRef::GetVert1() const
{
    RECON_ASSERT(m_pSrcEdge != NULL, "m_pSrcEdge != NULL", s_file, "GetVert1", 0x1a);
    if (const RigidBody* pBody = m_handle.ToBody()) {
        Locator loc = sub_06e2ec0(pBody);
        __m128 p = Unk_LoadFloat3(m_pSrcEdge->m_vert1);
        return _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, p), loc.m_pos.m);
    }
    return Unk_LoadFloat3(m_pSrcEdge->m_vert1);
}

// @func 0x006eb310
// Edge vector in world space.
Unk_Vec4 Unk_FeatureEdgeRef::sub_06eb310() const
{
    __m128 v1 = GetVert1().m;
    return _mm_sub_ps(v1, GetVert0().m);
}

// @func 0x006eb560
// Edge midpoint in world space.
Unk_Vec4 Unk_FeatureEdgeRef::sub_06eb560() const
{
    __m128 half = _mm_mul_ps(sub_06eb310().m, _mm_set1_ps(0.5f));
    return _mm_add_ps(half, GetVert0().m);
}

// @func 0x006eb6c0
Unk_Vec4 Unk_FeatureEdgeRef::GetTopNormal() const
{
    RECON_ASSERT(m_pSrcEdge != NULL, "m_pSrcEdge != NULL", s_file, "GetTopNormal", 0x2b);
    if (const RigidBody* pBody = m_handle.ToBody()) {
        Locator loc = sub_06e2ec0(pBody);
        __m128 n = Unk_LoadFloat3(m_pSrcEdge->m_topNormal);
        return UnkQ_Rotate(loc.m_rot.m, n);
    }
    return Unk_LoadFloat3(m_pSrcEdge->m_topNormal);
}

// @func 0x006eb7f0
// World wall normal with its component along `up` removed, normalised; (0, 0, 1, 0) when
// the squared length is not above 1e-30.
Unk_Vec4 Unk_FeatureEdgeRef::GetWallNormal(const Unk_Vec4& up) const
{
    RECON_ASSERT(m_pSrcEdge != NULL, "m_pSrcEdge != NULL", s_file, "GetWallNormal", 0x32);
    __m128 n;
    if (const RigidBody* pBody = m_handle.ToBody()) {
        Locator loc = sub_06e2ec0(pBody);
        n = UnkQ_Rotate(loc.m_rot.m, Unk_LoadFloat3(m_pSrcEdge->m_wallNormal));
    } else {
        n = Unk_LoadFloat3(m_pSrcEdge->m_wallNormal);
    }
    n = _mm_sub_ps(n, _mm_mul_ps(up.m, UnkV_Dot3(n, up.m)));
    return UnkV_NormalizeOr(n, UnkV_Dot3(n, n), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
}

// @func 0x006eb9c0
uint32_t Unk_FeatureEdgeRef::GetFlags() const
{
    RECON_ASSERT(m_pSrcEdge != NULL, "m_pSrcEdge != NULL", s_file, "GetFlags", 0x3b);
    return m_pSrcEdge->m_flags | m_pSrcEdge->field_3c;
}

// @func 0x006eba20
Unk_FeatureEdgeRef& Unk_FeatureEdgeRef::sub_06eba20(const RigidBody* pBody, const Unk_FeatureEdge* pEdge)
{
    m_pSrcEdge = pEdge;
    struct { RigidBody* m_pBody; uint32_t m_id; } h;   // not cleared first: 0xa6dec0 is its constructor
    sub_0a6dec0((RigidBodyHandle*)&h, pBody);
    m_handle.m_id = h.m_id;
    m_handle.m_pBody = h.m_pBody;
    return *this;
}

// @func 0x006eba50
Unk_Vec4 Unk_FeatureEdgeRef::sub_06eba50() const
{
    return Unk_NegQuatZAxis(sub_06ebae0().m);
}

// @func 0x006ebae0
// Orientation from the wall normal (projected off +y) and an up vector: +y, or, when the
// wall normal points against the top normal, a vector rebuilt from both by cross products.
// Identity when wall and up are nearly parallel (|dot| > 0.99).
Unk_Vec4 Unk_FeatureEdgeRef::sub_06ebae0() const
{
    Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    __m128 wall = GetWallNormal(up).m;
    __m128 top = GetTopNormal().m;
    if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Dot3(wall, top), _mm_setzero_ps()))) {
        __m128 c1 = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(wall, 9), top), _mm_mul_ps(wall, _mm_permute_ps(top, 9)));
        __m128 s = _mm_permute_ps(c1, 9);
        __m128 c2 = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(top, c1), 9), _mm_mul_ps(top, _mm_permute_ps(s, 9)));
        __m128 s0 = _mm_blend_ps(s, _mm_setzero_ps(), 2);
        __m128 c3 = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(s0, c2), 9),
                               _mm_mul_ps(s0, _mm_permute_ps(_mm_permute_ps(c2, 9), 9)));
        __m128 r = _mm_permute_ps(c3, 9);
        up.m = _mm_mul_ps(r, UnkV_RsqrtNR(UnkV_Dot3(r, r)));
    }
    if (__builtin_fabsf(Unk_Dot3f(wall, up.m)) > 0.99f)
        return _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Unk_Vec4 negWall(_mm_sub_ps(_mm_setzero_ps(), wall));
    return sub_0c6e230(negWall, up, true);
}

// @func 0x006ebf20
Unk_Vec4 Unk_FeatureEdgeRef::sub_06ebf20() const
{
    return Unk_NegQuatZAxis(GetGrabQuaternionSpiderMode().m);
}

// @func 0x006ebfb0
Unk_Vec4 Unk_FeatureEdgeRef::GetGrabQuaternionSpiderMode() const
{
    RECON_ASSERT(m_pSrcEdge != NULL, "m_pSrcEdge != NULL", s_file, "GetGrabQuaternionSpiderMode", 0x77);
    __m128 wall;
    if (const RigidBody* pBody = m_handle.ToBody()) {
        Locator loc = sub_06e2ec0(pBody);
        wall = UnkQ_Rotate(loc.m_rot.m, Unk_LoadFloat3(m_pSrcEdge->m_wallNormal));
    } else {
        wall = Unk_LoadFloat3(m_pSrcEdge->m_wallNormal);
    }
    Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    __m128 top = GetTopNormal().m;
    __m128 c1 = _mm_sub_ps(_mm_mul_ps(_mm_permute_ps(wall, 9), top), _mm_mul_ps(wall, _mm_permute_ps(top, 9)));
    __m128 s = _mm_permute_ps(c1, 9);
    __m128 c2 = _mm_sub_ps(_mm_permute_ps(_mm_mul_ps(top, c1), 9), _mm_mul_ps(top, _mm_permute_ps(s, 9)));
    __m128 p = _mm_permute_ps(c2, 9);
    __m128 c3 = _mm_sub_ps(_mm_mul_ps(s, c2), _mm_mul_ps(c1, _mm_permute_ps(p, 9)));
    __m128 r = _mm_permute_ps(c3, 0x52);
    up.m = _mm_mul_ps(r, UnkV_RsqrtNR(UnkV_Dot3(r, r)));
    Unk_Vec4 negP(_mm_sub_ps(_mm_setzero_ps(), p));
    return sub_0c6e230(negP, up, true);
}

// @func 0x006ec2c0
// Orientation from the wall normal (projected off +y) and +y, or the top normal when edge
// flag 0x20 is set.  Identity when the two are nearly parallel.
Unk_Vec4 Unk_FeatureEdgeRef::sub_06ec2c0() const
{
    Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    __m128 wall = GetWallNormal(up).m;
    if (GetFlags() & 0x20)
        up = GetTopNormal();
    if (__builtin_fabsf(Unk_Dot3f(wall, up.m)) > 0.99f)
        return _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Unk_Vec4 negWall(_mm_sub_ps(_mm_setzero_ps(), wall));
    return sub_0c6e230(negWall, up, true);
}

// @func 0x006ec670
// Orientation from the wall normal (projected off +y) and the top normal.  No callers.
Unk_Vec4 Unk_FeatureEdgeRef::sub_06ec670() const
{
    Unk_Vec4 wall = GetWallNormal(Unk_Vec4(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f)));
    Unk_Vec4 top = GetTopNormal();
    if (__builtin_fabsf(Unk_Dot3f(wall.m, top.m)) > 0.99f)
        return _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Unk_Vec4 negWall(_mm_sub_ps(_mm_setzero_ps(), wall.m));
    return sub_0c6e230(negWall, top, true);
}

// @func 0x006ec9c0
// Same machine code as sub_06ec2c0 (own constant pool).  No callers.
Unk_Vec4 Unk_FeatureEdgeRef::sub_06ec9c0() const
{
    Unk_Vec4 up(_mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    __m128 wall = GetWallNormal(up).m;
    if (GetFlags() & 0x20)
        up = GetTopNormal();
    if (__builtin_fabsf(Unk_Dot3f(wall, up.m)) > 0.99f)
        return _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    Unk_Vec4 negWall(_mm_sub_ps(_mm_setzero_ps(), wall));
    return sub_0c6e230(negWall, up, true);
}

// @func 0x006ecd70
Process* Unk_FeatureEdgeRef::sub_06ecd70() const
{
    if (const RigidBody* pBody = m_handle.ToBody())
        return sub_0a6c2d0(pBody);
    return NULL;
}

// @func 0x006ecd90
// The edge is usable: top normal . dir >= minDot (all lanes); with flag 0x2000 the body must
// also exist, be active (sub_0a6c2b0, or a non-zero motion type of its kind-1 body) and its
// process must not have bit 2 of +0x2f0 set.
bool Unk_FeatureEdgeRef::sub_06ecd90(const Unk_Vec4& dir, const Unk_Vec4& minDot) const
{
    if (m_pSrcEdge == NULL)
        return false;
    __m128 top = GetTopNormal().m;
    if (!UnkV_AllTrue(_mm_cmple_ps(minDot.m, UnkV_Dot3(top, dir.m))))
        return false;
    if (!(GetFlags() & 0x2000))
        return true;
    RigidBody* pBody = m_handle.ToBody();
    if (pBody == NULL)
        return false;
    RigidBody* pKind1 = sub_0a6c270(pBody);
    bool ok = true;
    if (!sub_0a6c2b0(pBody))
        ok = pKind1 != NULL && sub_0909540(pKind1) != 0;
    bool visible = sub_0a6c2d0(pBody) != NULL ? !(((const uint8_t*)sub_0a6c2d0(pBody))[0x2f0] & 2) : false;
    return ok & visible;
}

// @func 0x006ecf50
bool Unk_FeatureEdgeRef::sub_06ecf50() const
{
    if (m_pSrcEdge == NULL)
        return false;
    if (!(GetFlags() & 0x2000))
        return true;
    const RigidBody* pBody = m_handle.ToBody();
    if (pBody == NULL)
        return false;
    return sub_0a6c2b0(pBody);
}

// @func 0x006ecf90
Unk_FeatureFilter* sub_06ecf90(Unk_FeatureFilter* self, const void* pSrc)
{
    uint32_t v;
    if (pSrc != NULL) {
        self->field_10 = *(const uint64_t*)((const uint8_t*)pSrc + 0x78);
        v = *(const uint32_t*)((const uint8_t*)pSrc + 0x8c);
        self->m_mask = 0x1000fa;
    } else {
        self->field_10 = 0;
        v = 0;
        self->m_mask = 0x1000da;
    }
    self->field_08 = 0;
    self->field_18 = v;
    self->field_20 = 0;
    return self;
}

// @func 0x006ecfe0
Unk_FeatureFilter* sub_06ecfe0(Unk_FeatureFilter* self)
{
    self->m_mask = 0x10001a;
    self->field_20 = 0;
    self->field_08 = 0;
    self->field_10 = 0;
    self->field_18 = 0;
    return self;
}

// @func 0x006ed010
Unk_FeatureFilter* sub_06ed010(Unk_FeatureFilter* self)
{
    self->m_mask = 0xc0;
    self->field_20 = 0;
    self->field_08 = 0;
    self->field_10 = 0;
    self->field_18 = 0;
    return self;
}

// @func 0x006ed040
Process* Unk_FeatureDbRef::GetGameObject() const
{
    RECON_ASSERT(m_source != 2, "m_source != kUninitialized", s_file, "GetGameObject", 0xea);
    if (const RigidBody* pBody = m_handle.ToBody())
        return sub_0a6c2d0(pBody);
    return NULL;
}

// @func 0x006ed0b0
Process* sub_06ed0b0(const RigidBodyHandle& handle)
{
    if (const RigidBody* pBody = handle.ToBody())
        return sub_0a6c2d0(pBody);
    return NULL;
}

// @func 0x006ed0d0
// Point of the edge closest to p, the parameter measured in the x/z plane and clamped to
// [0, 1]; the far vertex when the edge has (almost) no x/z extent.
Unk_Vec4 Unk_FeatureEdgePoint::sub_06ed0d0(Unk_Vec4 p) const
{
    __m128 v0, v1;
    if (m_handle.ToBody()) {
        Locator loc = sub_06e2ec0(m_handle.ToBody());
        v0 = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, Unk_LoadFloat3(m_pEdge->m_vert0)), loc.m_pos.m);
    } else {
        v0 = Unk_LoadFloat3(m_pEdge->m_vert0);
    }
    if (m_handle.ToBody()) {
        Locator loc = sub_06e2ec0(m_handle.ToBody());
        v1 = _mm_add_ps(UnkQ_Rotate(loc.m_rot.m, Unk_LoadFloat3(m_pEdge->m_vert1)), loc.m_pos.m);
    } else {
        v1 = Unk_LoadFloat3(m_pEdge->m_vert1);
    }
    const __m128 xz = _mm_setr_ps(1.0f, 0.0f, 1.0f, 0.0f);
    __m128 d = _mm_sub_ps(v1, v0);
    __m128 dxz = _mm_mul_ps(d, xz);
    __m128 len2 = UnkV_Dot3(dxz, dxz);
    float t;
    if (UnkV_AllTrue(_mm_cmplt_ps(len2, _mm_set1_ps(1e-7f)))) {
        t = 1.0f;
    } else {
        float num = Unk_Dot3f(dxz, _mm_mul_ps(_mm_sub_ps(p.m, v0), xz));
        __m128 r = _mm_rcp_ps(len2);
        float r0 = _mm_cvtss_f32(r);
        float e = 0.0f - (_mm_cvtss_f32(_mm_mul_ps(len2, r)) + -1.0f);
        t = num * (r0 + r0 * e);
        t = t > 0.0f ? t : 0.0f;
        t = t < 1.0f ? t : 1.0f;
    }
    return _mm_add_ps(v0, _mm_mul_ps(d, _mm_set1_ps(t)));
}

// @func 0x006ed370
void Unk_FeatureEdgePoint::sub_06ed370(const Unk_Vec4& p)
{
    m_point = sub_06ed0d0(p);
}

// @func 0x006ed3b0
void sub_06ed3b0(void* pDb)
{
    int32_t n = g_1620580;
    for (int64_t i = 0; i < n; ++i)
        if (g_1620260[i] == pDb)
            return;
    g_1620260[n] = pDb;
    g_1620580 = n + 1;
}

// @func 0x006ed3f0
void sub_06ed3f0(void* pDb)
{
    // Q14: move the last record into the gap before publishing the shorter count.
    for (int64_t i = 0; i < g_1620580; ++i) {
        if (g_1620260[i] == pDb) {
            g_1620260[i] = g_1620260[g_1620580 - 1];
            --g_1620580;
            return;
        }
    }
}

// @func 0x006ed440
void sub_06ed440()
{
    for (int64_t i = 0; i < g_1620580; ++i) {
        Unk_FeatureDb* pDb = (Unk_FeatureDb*)g_1620260[i];
        const uint32_t numEdges = pDb->m_numEdges;
        for (uint64_t j = 0; j < numEdges; ++j) {
            pDb->m_pEdges[j].m_flags &= ~0x200u;
            pDb->m_pEdges[j].field_3c &= ~0x200;
        }
        pDb = (Unk_FeatureDb*)g_1620260[i];
        const uint32_t numCovers = pDb->m_numCovers;
        for (uint64_t j = 0; j < numCovers; ++j)
            pDb->m_pCovers[j].field_24 &= 0x7f;
    }
    g_1620580 = 0;
}
