// feature-db.cpp
//
// TU 711, 21 functions, 0x006e74c0 .. 0x006ea895.
// Original path (assert file string of GetCorner):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/feature/feature-db.cpp
//
// What it is: the feature (climbing edge / corner) database.  A database holds three record
// arrays (edges 0x40 bytes, corners 0x38 bytes, covers 0x28 bytes [I]) and one bounding-
// sphere tree per array ('.\ndlib/util/stacktree.h').  Here: per-record transforms by a 3x4
// matrix, the corner suitability test, edge allocation, moving a database into level space and
// registering it with its level (sub_06e78b0), and the queries that collect records into a
// ListArray: inside a region (sub_06e80f0, sub_06e8940), near a sphere (sub_06e9170) and near a
// capsule (sub_06e9ae0, sub_06ea0a0).  The tree code (node transform, iterator NextNode) is a
// template instantiated once per record type, so it appears three times.
//
// Names with image evidence: GetCorner, 'm_cornerArray' (assert), 'NextNode', 'm_stackIdx'
// (stacktree.h asserts), 'PushBack', 'm_size', 'm_allocSize' (list-array.h asserts).  Record and
// class names are UNRESOLVED (Unk_ placeholders in unk/feature.h).  Which of the identical
// in-place transforms 0x6e7550 / 0x6e7720 belongs to edges or corners is INFERRED from the
// address order (corner functions 0x6e74c0..0x6e75c0, edge functions 0x6e7720..0x6e7790).
//
// Reconstructed by o55-gfeat-1.
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // Locator, UnkQ_Rotate, UnkQ_InvRotate
#include "unk/mat33.h"         // Unk_Mat34, Unk_Vec3, sub_0c6f4d0 / sub_0c6f540 / sub_0c6f5c0
#include "unk/level.h"         // Level, Unk_LevelFrame, sub_0799530, sub_0799580
#include "unk/region.h"        // sub_0807b90, DoesSegmentIntersect
#include "unk/startup.h"       // sub_0c6acc0, Unk_c6acc0_out, sub_0c84610
#include "unk/msg.h"           // sub_0c84640
#include "unk/feature.h"

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/feature/feature-db.cpp";

// (x, y, z, y) from a stored float triple: the image builds the w lane from y (vmovq /
// vbroadcastss / vpermilps 0xc4 / 0x54 / vunpckhps), as in feature-db-ref.cpp.  INFERRED form.
static inline __m128 Unk_LoadFloat3(const Unk_FeatureFloat3& v)
{
    __m128 x = _mm_set1_ps(v.x), y = _mm_set1_ps(v.y), z = _mm_set1_ps(v.z);
    return _mm_unpacklo_ps(_mm_unpacklo_ps(x, z), _mm_unpacklo_ps(y, y));
}

static inline void Unk_Store3(Unk_FeatureFloat3& v, __m128 r)
{
    v.x = r[0];
    v.y = r[1];
    v.z = r[2];
}

// ((x row0 + y row1) + z row2) [+ row3].
static inline __m128 Unk_MulDir(const Unk_Mat44& m, const Unk_FeatureFloat3& v)
{
    __m128 r = _mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.x), m.row[0].m), _mm_mul_ps(_mm_set1_ps(v.y), m.row[1].m));
    return _mm_add_ps(_mm_mul_ps(_mm_set1_ps(v.z), m.row[2].m), r);
}
static inline __m128 Unk_MulPoint(const Unk_Mat44& m, const Unk_FeatureFloat3& v)
{
    return _mm_add_ps(m.row[3].m, Unk_MulDir(m, v));
}

// Row matrix of a locator: rows 0-2 the rotation of the quaternion, row 3 (pos, 1).
static inline void Unk_LocatorToMat44(Unk_Mat44* m, const Locator& loc)
{
    __m128 q = loc.m_rot.m;
    __m128 q2 = _mm_add_ps(q, q);
    __m128 yzx = _mm_permute_ps(q, 9), zxy = _mm_permute_ps(q, 0x12);
    __m128 sq = _mm_mul_ps(q, q2);
    __m128 w2 = UnkV_Splat3(q2);
    __m128 diag = _mm_sub_ps(_mm_sub_ps(_mm_set1_ps(1.0f), _mm_permute_ps(sq, 9)), _mm_permute_ps(sq, 0x12));
    __m128 a = _mm_sub_ps(_mm_mul_ps(yzx, q2), _mm_mul_ps(zxy, w2));   // (2xy-2wz, 2yz-2wx, 2zx-2wy)
    __m128 b = _mm_add_ps(_mm_mul_ps(zxy, q2), _mm_mul_ps(yzx, w2));   // (2xz+2wy, 2xy+2wz, 2yz+2wx)
    __m128 zero = _mm_setzero_ps();
    diag = _mm_blend_ps(diag, zero, 8);
    a = _mm_blend_ps(a, zero, 8);
    b = _mm_blend_ps(b, zero, 8);
    m->row[0].m = _mm_blend_ps(_mm_blend_ps(b, diag, 1), a, 4);
    m->row[1].m = _mm_blend_ps(_mm_blend_ps(diag, a, 1), b, 4);
    m->row[2].m = _mm_blend_ps(_mm_blend_ps(a, b, 1), diag, 4);
    m->row[3].m = _mm_blend_ps(_mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f), loc.m_pos.m, 7);
}

// Distance of p from segment a-b (the parameter clamped to [0, 1]; the distance to a when the
// segment is shorter than FLT_EPSILON squared), splatted.  Inlined in 0x6e9170.
static inline __m128 Unk_DistPointSegment(__m128 p, __m128 a, __m128 b)
{
    __m128 d = _mm_sub_ps(b, a);
    __m128 rel = _mm_sub_ps(p, a);
    __m128 len2 = UnkV_HSum3(_mm_mul_ps(d, d));
    if (1.1920929e-7f > _mm_cvtss_f32(len2))
        return UnkV_SafeSqrt(UnkV_Dot3(rel, rel));
    float t = _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(rel, d)));
    __m128 l = UnkV_Splat0(len2);
    __m128 r = _mm_rcp_ps(l);
    float r0 = _mm_cvtss_f32(r);
    float e = 0.0f - (_mm_cvtss_f32(_mm_mul_ps(l, r)) + -1.0f);
    t = t * (r0 + r0 * e);
    float c = (0.0f <= t) ? t : 0.0f;
    t = (t <= 1.0f) ? c : 1.0f;
    rel = _mm_sub_ps(rel, _mm_mul_ps(d, _mm_set1_ps(t)));
    return UnkV_SafeSqrt(UnkV_Dot3(rel, rel));
}

// Bounding sphere of a capsule: centre start + dir/2, radius start.w + |dir|/2.
static inline __m128 Unk_CapsuleBound(const Unk_FeatureCapsule* pCap)
{
    __m128 start = pCap->m_start.m, dir = pCap->m_dir.m;
    const __m128 half = _mm_set1_ps(0.5f);
    __m128 centre = _mm_add_ps(start, _mm_mul_ps(dir, half));
    __m128 r = _mm_add_ps(UnkV_Splat3(start), _mm_mul_ps(UnkV_SafeSqrt(UnkV_Dot3(dir, dir)), half));
    return _mm_blend_ps(centre, r, 8);
}

static inline Unk_FeatureSeg Unk_CapsuleSeg(const Unk_FeatureCapsule* pCap)
{
    __m128 start = pCap->m_start.m;
    __m128 end = _mm_add_ps(start, pCap->m_dir.m);
    Unk_FeatureSeg s;
    Unk_Store3(s.m_p0, start);
    Unk_Store3(s.m_p1, end);
    return s;
}

// Tree and array of one record type.
static inline Unk_FeatureTreeNode<Unk_FeatureEdge>* Unk_TreeOf(const Unk_FeatureDb* p, const Unk_FeatureEdge*)
{
    return p->m_pEdgeTree;
}
static inline Unk_FeatureTreeNode<Unk_FeatureCover>* Unk_TreeOf(const Unk_FeatureDb* p, const Unk_FeatureCover*)
{
    return p->m_pCoverTree;
}
static inline const Unk_FeatureEdge* Unk_RecordAt(const Unk_FeatureDb* p, const Unk_FeatureEdge*, int32_t i)
{
    return &p->m_pEdges[i];
}
static inline const Unk_FeatureCover* Unk_RecordAt(const Unk_FeatureDb* p, const Unk_FeatureCover*, int32_t i)
{
    return &p->m_pCovers[i];
}
static inline uint32_t Unk_CountOf(const Unk_FeatureDb* p, const Unk_FeatureEdge*) { return p->m_numEdges; }
static inline uint32_t Unk_CountOf(const Unk_FeatureDb* p, const Unk_FeatureCover*) { return p->m_numCovers; }

// Records whose segment (m_vert0, m_vert1, moved by pLoc) crosses the region; the tree, when
// present, prunes with the region test of the node spheres.  0x6e80f0 (edges) / 0x6e8940.
template <class T>
static inline uint32_t Unk_FindInRegion(const Unk_FeatureDb* pDb, Unk_FeatureList<const T*>* pOut,
                                        Unk_Region* pRegion, const Locator* pLoc)
{
    const T* const kType = NULL;
    Locator ident(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
    const Locator& loc = pLoc != NULL ? *pLoc : ident;
    uint32_t count = 0;
    Unk_FeatureTreeNode<T>* pNode = Unk_TreeOf(pDb, kType);
    if (pNode != NULL) {
        int32_t data = 0;
        Unk_FeatureStackTreeIter<T> it(pNode, data);
        bool done = false;
        do {
            bool skip = false;
            Unk_Vec4 c(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, pNode->m_sphere.m), loc.m_pos.m));
            bool inside;
            if (!sub_0807b90(pRegion, &c, &inside, false, false, NULL, pNode->m_sphere.m[3])) {
                skip = true;
            } else if (inside) {
                // Whole subtree inside: take every leaf without further tests.
                // A full list leaves this loop and goes on with the next node (as compiled).
                int32_t depth = it.m_stackIdx;
                bool full = false;
                do {
                    if (pNode->m_numChildren == 0) {
                        if (pOut->m_size == pOut->m_allocSize) {
                            full = true;
                            break;
                        }
                        ++count;
                        pOut->PushBack(Unk_RecordAt(pDb, kType, pNode->m_index));
                    }
                    pNode = it.NextNode(false, &data);
                    if (pNode == NULL)
                        return count;
                } while (depth < it.m_stackIdx);
                if (!full)
                    continue;
            } else if (pNode->m_numChildren == 0) {
                const T* pRec = Unk_RecordAt(pDb, kType, pNode->m_index);
                Unk_Vec4 a(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, Unk_LoadFloat3(pRec->m_vert0)), loc.m_pos.m));
                Unk_Vec4 b(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, Unk_LoadFloat3(pRec->m_vert1)), loc.m_pos.m));
                if (DoesSegmentIntersect(pRegion, &a, &b, false)) {
                    if (pOut->m_size == pOut->m_allocSize) {
                        done = true;
                    } else {
                        ++count;
                        pOut->PushBack(pRec);
                    }
                }
            }
            pNode = it.NextNode(skip, &data);
        } while (pNode != NULL && !done);
    } else {
        for (int32_t i = 0; (uint32_t)i < Unk_CountOf(pDb, kType); ++i) {
            const T* pRec = Unk_RecordAt(pDb, kType, i);
            Unk_Vec4 a(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, Unk_LoadFloat3(pRec->m_vert0)), loc.m_pos.m));
            Unk_Vec4 b(_mm_add_ps(UnkQ_Rotate(loc.m_rot.m, Unk_LoadFloat3(pRec->m_vert1)), loc.m_pos.m));
            if (DoesSegmentIntersect(pRegion, &a, &b, false)) {
                if (pOut->m_size == pOut->m_allocSize)
                    break;
                ++count;
                pOut->PushBack(pRec);
            }
        }
    }
    return count;
}

// @func 0x006e74c0
// Copy of a corner moved by m (points through the second transform copy sub_0c6f5c0); the
// bytes after +0x34 are not written.
Unk_FeatureCorner sub_06e74c0(const Unk_Mat34& m, const Unk_FeatureCorner& src)
{
    Unk_FeatureCorner c;
    c.m_vert0 = sub_0c6f5c0(m, src.m_vert0);
    c.m_vert1 = sub_0c6f5c0(m, src.m_vert1);
    c.m_dir18 = sub_0c6f4d0(m, src.m_dir18);
    c.m_dir24 = sub_0c6f4d0(m, src.m_dir24);
    c.m_flags = src.m_flags;
    c.field_32 = src.field_32;
    return c;
}

// @func 0x006e7550
void sub_06e7550(Unk_FeatureCorner* self, const Unk_Mat34& m)
{
    self->m_vert0 = sub_0c6f540(m, self->m_vert0);
    self->m_vert1 = sub_0c6f540(m, self->m_vert1);
    self->m_dir18 = sub_0c6f4d0(m, self->m_dir18);
    self->m_dir24 = sub_0c6f4d0(m, self->m_dir24);
}

// @func 0x006e75c0
// Corner usable after moving it by m: m_vert1 at least 0.4 above m_vert0, the vert0->vert1
// direction within ~20 degrees of +y (y component >= 0.9397), and the m_dir18 direction
// mostly horizontal (|y| <= 0.5).  Each test transforms the points again (copies on the stack).
bool sub_06e75c0(const Unk_FeatureCorner* self, const Unk_Mat34& m)
{
    Unk_Vec3 p1 = self->m_vert1;
    float y1 = sub_0c6f540(m, p1).y;
    Unk_Vec3 p0 = self->m_vert0;
    if (0.4f > y1 - sub_0c6f540(m, p0).y)
        return false;
    Unk_Vec3 q1 = self->m_vert1;
    Unk_Vec3 a = sub_0c6f540(m, q1);
    Unk_Vec3 q0 = self->m_vert0;
    Unk_Vec3 b = sub_0c6f540(m, q0);
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    float len = sqrtf((dx * dx + dy * dy) + dz * dz);
    float inv = (0x1p-63f >= len) ? 1.0f : 1.0f / len;
    if (0.9397f > dy * inv)
        return false;
    Unk_Vec3 d = self->m_dir18;
    return fabsf(sub_0c6f4d0(m, d).y) <= 0.5f;
}

// @func 0x006e7720
void sub_06e7720(Unk_FeatureEdge* self, const Unk_Mat34& m)
{
    self->m_vert0 = sub_0c6f540(m, self->m_vert0);
    self->m_vert1 = sub_0c6f540(m, self->m_vert1);
    self->m_topNormal = sub_0c6f4d0(m, self->m_topNormal);
    self->m_wallNormal = sub_0c6f4d0(m, self->m_wallNormal);
}

// @func 0x006e7790
// New zeroed edge (global operator new, 0x40 bytes) with the given vectors and flags (also as
// the second flag word); both links 0xffff.
Unk_FeatureEdge* sub_06e7790(Unk_Vec3 vert0, Unk_Vec3 vert1, Unk_Vec3 topNormal, Unk_Vec3 wallNormal,
                             uint32_t flags)
{
    Unk_FeatureEdge* e = new Unk_FeatureEdge();
    e->m_vert0 = vert0;
    e->m_vert1 = vert1;
    e->m_topNormal = topNormal;
    e->m_wallNormal = wallNormal;
    e->field_3c = (uint16_t)flags;
    e->m_flags = flags;
    e->field_3e = 0;
    e->field_38 = 0xffff;
    e->field_3a = 0xffff;
    return e;
}

// @func 0x006e7850
void sub_06e7850(Unk_FeatureCover* self, const Unk_Mat34& m)
{
    self->m_vert0 = sub_0c6f540(m, self->m_vert0);
    self->m_vert1 = sub_0c6f540(m, self->m_vert1);
    self->m_dir18 = sub_0c6f4d0(m, self->m_dir18);
}

// @func 0x006e78b0
// Moves the database into the space of pLevel (identity without a level) and registers it
// with the level.  Degenerate edges (zero length) and edges without flags other than 0x8000
// are first unlinked from their neighbours (unless the link equals field_3e) and moved
// 10000 up.  Corners and cover records and the three trees are transformed as well.
void sub_06e78b0(Unk_FeatureDb* pDb, Level* pLevel)
{
    Unk_Mat44 m;
    if (pLevel == NULL) {
        m.row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        m.row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        m.row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        m.row[3].m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    } else {
        Locator loc;
        const Unk_LevelFrame* f = pLevel->field_1b0;
        if (f == NULL) {
            loc.m_rot.m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
            loc.m_pos = pLevel->m_origin;
        } else {
            Unk_c6acc0_out info;
            bool ok = sub_0c6acc0(&info);
            loc = (ok && info.field_38 < 0) ? f->m_locB0 : f->m_loc90;
        }
        Unk_LocatorToMat44(&m, loc);
    }

    const uint32_t numEdges = pDb->m_numEdges;
    for (int32_t i = 0; (uint32_t)i < numEdges; ++i) {
        Unk_FeatureEdge& e = pDb->m_pEdges[i];
        float dx = e.m_vert0.x - e.m_vert1.x;
        float dy = e.m_vert0.y - e.m_vert1.y;
        float dz = e.m_vert0.z - e.m_vert1.z;
        if ((dx * dx + dy * dy) + dz * dz == 0.0f || ((e.field_3c | e.m_flags) & 0xffff7fffu) == 0) {
            if (e.field_38 != 0xffff && e.field_38 != e.field_3e)
                pDb->m_pEdges[e.field_38].field_3a = 0xffff;
            if (e.field_3a != 0xffff && e.field_3a != e.field_3e)
                pDb->m_pEdges[e.field_3a].field_38 = 0xffff;
            e.m_vert0.x += 0.0f;
            e.m_vert0.y += 10000.0f;
            e.m_vert0.z += 0.0f;
            e.m_vert1.x += 0.0f;
            e.m_vert1.y += 10000.0f;
            e.m_vert1.z += 0.0f;
        }
    }
    for (int32_t i = 0; (uint32_t)i < pDb->m_numEdges; ++i) {
        Unk_FeatureEdge& e = pDb->m_pEdges[i];
        Unk_Store3(e.m_vert0, Unk_MulPoint(m, e.m_vert0));
        Unk_Store3(e.m_topNormal, Unk_MulDir(m, e.m_topNormal));
        Unk_Store3(e.m_vert1, Unk_MulPoint(m, e.m_vert1));
        Unk_Store3(e.m_wallNormal, Unk_MulDir(m, e.m_wallNormal));
    }
    if (pDb->m_numEdges != 0 && pDb->m_pEdgeTree != NULL)
        pDb->m_pEdgeTree->Transform(m);

    for (int32_t i = 0; (uint32_t)i < pDb->m_numCorners; ++i) {
        Unk_FeatureCorner& c = pDb->m_pCorners[i];
        Unk_Store3(c.m_vert0, Unk_MulPoint(m, c.m_vert0));
        Unk_Store3(c.m_dir18, Unk_MulDir(m, c.m_dir18));
        Unk_Store3(c.m_vert1, Unk_MulPoint(m, c.m_vert1));
        Unk_Store3(c.m_dir24, Unk_MulDir(m, c.m_dir24));
    }
    if (pDb->m_numCorners != 0 && pDb->m_pCornerTree != NULL)
        pDb->m_pCornerTree->Transform(m);

    for (int32_t i = 0; (uint32_t)i < pDb->m_numCovers; ++i) {
        Unk_FeatureCover& r = pDb->m_pCovers[i];
        Unk_Store3(r.m_vert0, Unk_MulPoint(m, r.m_vert0));
        Unk_Store3(r.m_vert1, Unk_MulPoint(m, r.m_vert1));
        Unk_Store3(r.m_dir18, Unk_MulDir(m, r.m_dir18));
    }
    if (pDb->m_numCovers != 0 && pDb->m_pCoverTree != NULL)
        pDb->m_pCoverTree->Transform(m);

    if (pLevel != NULL)
        sub_0799530(pLevel, pDb);
}

// Tree node moved by m (centre only; the radius is kept), then its children.
template <class T>
void Unk_FeatureTreeNode<T>::Transform(const Unk_Mat44& m)
{
    __m128 s = m_sphere.m;
    __m128 p = _mm_add_ps(_mm_mul_ps(UnkV_Splat0(s), m.row[0].m), _mm_mul_ps(UnkV_Splat1(s), m.row[1].m));
    p = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(s), m.row[2].m), p);
    p = _mm_add_ps(p, m.row[3].m);
    m_sphere.m = _mm_blend_ps(p, s, 8);
    for (uint32_t i = 0; i < m_numChildren; ++i) {
        if (m_ppChildren[i] != NULL)
            m_ppChildren[i]->Transform(m);
    }
}

template <class T>
typename Unk_FeatureStackTreeIter<T>::Node* Unk_FeatureStackTreeIter<T>::NextNode(bool skipChildren,
                                                                                int32_t* pUserData)
{
    if (skipChildren) {
        if (m_stackIdx-- == 0)
            return NULL;
        *pUserData = m_userData[m_stackIdx];
    }
    int32_t next;
    while ((next = m_childIdx[m_stackIdx] + 1) >= m_stack[m_stackIdx]->m_numChildren) {
        if (m_stackIdx-- == 0)
            return NULL;
        *pUserData = m_userData[m_stackIdx];
    }
    Node* pChild = m_stack[m_stackIdx]->m_ppChildren[next];
    m_childIdx[m_stackIdx] = next;
    ++m_stackIdx;
    RECON_ASSERT(m_stackIdx < 16, "m_stackIdx < 16", ".\\ndlib/util/stacktree.h", "NextNode", 0x4d);
    m_stack[m_stackIdx] = pChild;
    m_childIdx[m_stackIdx] = -1;
    m_userData[m_stackIdx] = *pUserData;
    return pChild;
}

// @func 0x006e7f30 sym=_ZN19Unk_FeatureTreeNodeI15Unk_FeatureEdgeE9TransformERK9Unk_Mat44
template void Unk_FeatureTreeNode<Unk_FeatureEdge>::Transform(const Unk_Mat44& m);

// @func 0x006e7fc0 sym=_ZN19Unk_FeatureTreeNodeI17Unk_FeatureCornerE9TransformERK9Unk_Mat44
template void Unk_FeatureTreeNode<Unk_FeatureCorner>::Transform(const Unk_Mat44& m);

// @func 0x006e8050 sym=_ZN19Unk_FeatureTreeNodeI16Unk_FeatureCoverE9TransformERK9Unk_Mat44
template void Unk_FeatureTreeNode<Unk_FeatureCover>::Transform(const Unk_Mat44& m);

// @func 0x006e80e0
void sub_06e80e0(Unk_FeatureDb* pDb, Level* pLevel)
{
    sub_0799580(pLevel, pDb);
}

// @func 0x006e80f0
// Edges crossing the region (edge points moved by pLoc, identity when NULL).  Returns the
// number added.  When pOut fills up the search stops after a partial-node edge, but only leaves
// the current fully-inside subtree (as compiled).
uint32_t sub_06e80f0(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureEdge*>* pOut,
                     Unk_Region* pRegion, const Locator* pLoc)
{
    return Unk_FindInRegion<Unk_FeatureEdge>(pDb, pOut, pRegion, pLoc);
}

// @func 0x006e8810 sym=_ZN24Unk_FeatureStackTreeIterI15Unk_FeatureEdgeE8NextNodeEbPi
template Unk_FeatureStackTreeIter<Unk_FeatureEdge>::Node*
Unk_FeatureStackTreeIter<Unk_FeatureEdge>::NextNode(bool skipChildren, int32_t* pUserData);

// @func 0x006e8940
// cover records crossing the region; same code as sub_06e80f0.
uint32_t sub_06e8940(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureCover*>* pOut,
                     Unk_Region* pRegion, const Locator* pLoc)
{
    return Unk_FindInRegion<Unk_FeatureCover>(pDb, pOut, pRegion, pLoc);
}

// @func 0x006e9040 sym=_ZN24Unk_FeatureStackTreeIterI16Unk_FeatureCoverE8NextNodeEbPi
template Unk_FeatureStackTreeIter<Unk_FeatureCover>::Node*
Unk_FeatureStackTreeIter<Unk_FeatureCover>::NextNode(bool skipChildren, int32_t* pUserData);

static inline float Unk_DotTop(const Unk_FeatureFloat3& n, float dx, float dy, float dz)
{
    return (n.x * dx + n.y * dy) + dz * n.z;
}

// @func 0x006e9170
// Edges within the sphere *pSphere (centre xyz, radius w) whose flag 0x200 is clear and whose
// top normal . dir exceeds *pMinDot, dir = *pUp rotated by the inverse of pLoc's rotation.
// Tree path: dot > min, linear path: dot >= min (as compiled).  Prints the count when the
// debug byte g_1620230 is set.
uint32_t sub_06e9170(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureEdge*>* pOut,
                     const Unk_Vec4* pSphere, const Locator* pLoc, const Unk_Vec4* pUp,
                     const float* pMinDot)
{
    __m128 dir = UnkQ_InvRotate(pLoc->m_rot.m, pUp->m);
    const float dx = dir[0], dy = dir[1], dz = dir[2];
    const __m128 s = pSphere->m;
    uint32_t count = 0;
    Unk_FeatureTreeNode<Unk_FeatureEdge>* pNode = pDb->m_pEdgeTree;
    if (pNode != NULL) {
        int32_t data = 0;
        Unk_FeatureStackTreeIter<Unk_FeatureEdge> it(pNode, data);
        do {
            bool skip = false;
            __m128 q = pSphere->m;
            __m128 c = pNode->m_sphere.m;
            __m128 d2 = UnkV_Dot3(_mm_sub_ps(s, c), _mm_sub_ps(s, c));
            __m128 rsum = _mm_add_ps(c, q);
            if (!UnkV_AllTrue(_mm_cmplt_ps(d2, UnkV_Splat3(_mm_mul_ps(rsum, rsum))))) {
                skip = true;
            } else if (UnkV_AllTrue(_mm_cmplt_ps(UnkV_Splat3(c), UnkV_Splat3(q))) &&
                       UnkV_AllTrue(_mm_cmplt_ps(d2, UnkV_Splat3(_mm_mul_ps(_mm_sub_ps(q, c), _mm_sub_ps(q, c)))))) {
                // Node sphere inside the query sphere: every leaf below passes the distance test.
                int32_t depth = it.m_stackIdx;
                do {
                    if (pNode->m_numChildren == 0 && pOut->m_size != pOut->m_allocSize) {
                        const Unk_FeatureEdge* e = &pDb->m_pEdges[pNode->m_index];
                        if (!((e->field_3c | e->m_flags) & 0x200) && Unk_DotTop(e->m_topNormal, dx, dy, dz) > *pMinDot) {
                            ++count;
                            pOut->PushBack(e);
                        }
                    }
                    pNode = it.NextNode(false, &data);
                    if (pNode == NULL)
                        goto done;
                } while (depth < it.m_stackIdx);
                continue;
            } else if (pNode->m_numChildren == 0) {
                const Unk_FeatureEdge* e = &pDb->m_pEdges[pNode->m_index];
                __m128 dist = Unk_DistPointSegment(s, Unk_LoadFloat3(e->m_vert0), Unk_LoadFloat3(e->m_vert1));
                if (UnkV_AllTrue(_mm_cmplt_ps(dist, UnkV_Splat3(q)))) {
                    if (pOut->m_size == pOut->m_allocSize)
                        goto done;
                    if (!((e->field_3c | e->m_flags) & 0x200) && Unk_DotTop(e->m_topNormal, dx, dy, dz) > *pMinDot) {
                        ++count;
                        pOut->PushBack(e);
                    }
                }
            }
            pNode = it.NextNode(skip, &data);
        } while (pNode != NULL);
    } else {
        for (int32_t i = 0; (uint32_t)i < pDb->m_numEdges; ++i) {
            const Unk_FeatureEdge* e = &pDb->m_pEdges[i];
            if (*pMinDot > Unk_DotTop(e->m_topNormal, dx, dy, dz))
                continue;
            __m128 dist = Unk_DistPointSegment(s, Unk_LoadFloat3(e->m_vert0), Unk_LoadFloat3(e->m_vert1));
            if (!UnkV_AllTrue(_mm_cmplt_ps(dist, _mm_set1_ps(pSphere->m[3]))))
                continue;
            if (pOut->m_size == pOut->m_allocSize)
                break;
            if ((e->field_3c | e->m_flags) & 0x200)
                continue;
            ++count;
            pOut->PushBack(e);
        }
    }
done:
    if (g_1620230) {
        sub_0c84610(2);
        sub_0c84640("%i edges found\n", count);
    }
    return count;
}

// @func 0x006e9ae0
// Corners whose segment comes closer to the capsule axis than the capsule radius.  The tree
// prunes with the capsule's bounding sphere centre against node radius + capsule radius; only
// the linear path (no tree) applies the corner test sub_06e75c0 with m.
uint32_t sub_06e9ae0(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureCorner*>* pOut,
                     const Unk_FeatureCapsule* pCapsule, const Unk_Mat34& m)
{
    Unk_FeatureSeg seg = Unk_CapsuleSeg(pCapsule);
    Unk_FeatureTreeNode<Unk_FeatureCorner>* pNode = pDb->m_pCornerTree;
    uint32_t count = 0;
    if (pNode != NULL) {
        __m128 bound = Unk_CapsuleBound(pCapsule);
        int32_t data = 0;
        Unk_FeatureStackTreeIter<Unk_FeatureCorner> it(pNode, data);
        do {
            bool skip = false;
            __m128 c = pNode->m_sphere.m;
            __m128 d2 = UnkV_Dot3(_mm_sub_ps(bound, c), _mm_sub_ps(bound, c));
            __m128 rsum = _mm_add_ps(c, pCapsule->m_start.m);
            if (!UnkV_AllTrue(_mm_cmplt_ps(d2, UnkV_Splat3(_mm_mul_ps(rsum, rsum))))) {
                skip = true;
            } else if (pNode->m_numChildren == 0) {
                const Unk_FeatureCorner* pRec = &pDb->m_pCorners[pNode->m_index];
                Unk_FeatureSeg recSeg = { pRec->m_vert0, pRec->m_vert1 };
                Unk_SegSegResult res;
                sub_08dc430(&res, &seg, &recSeg);
                if (pCapsule->m_start.m[3] > res.m_dist) {
                    if (pOut->m_size == pOut->m_allocSize)
                        return count;
                    ++count;
                    pOut->PushBack(pRec);
                }
            }
            pNode = it.NextNode(skip, &data);
        } while (pNode != NULL);
    } else {
        for (int32_t i = 0; (uint32_t)i < pDb->m_numCorners; ++i) {
            Unk_FeatureSeg capSeg = Unk_CapsuleSeg(pCapsule);
            const Unk_FeatureCorner* pRec = &pDb->m_pCorners[i];
            Unk_FeatureSeg recSeg = { pRec->m_vert0, pRec->m_vert1 };
            Unk_SegSegResult res;
            sub_08dc430(&res, &capSeg, &recSeg);
            if (pCapsule->m_start.m[3] > res.m_dist && sub_06e75c0(pRec, m)) {
                if (pOut->m_size == pOut->m_allocSize)
                    return count;
                ++count;
                pOut->PushBack(pRec);
            }
        }
    }
    return count;
}

// @func 0x006e9f70 sym=_ZN24Unk_FeatureStackTreeIterI17Unk_FeatureCornerE8NextNodeEbPi
template Unk_FeatureStackTreeIter<Unk_FeatureCorner>::Node*
Unk_FeatureStackTreeIter<Unk_FeatureCorner>::NextNode(bool skipChildren, int32_t* pUserData);

// @func 0x006ea0a0
// cover records near the capsule (as sub_06e9ae0) whose m_dir18 . up exceeds 0.7, up = +y
// rotated by the inverse of pLoc's rotation, and whose field_24 bit 7 is clear.  Tree path:
// distance test first, dot > 0.7; linear path: dot >= 0.7 first.
uint32_t sub_06ea0a0(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureCover*>* pOut,
                     const Unk_FeatureCapsule* pCapsule, const Locator* pLoc)
{
    Unk_FeatureSeg seg = Unk_CapsuleSeg(pCapsule);
    __m128 up = UnkQ_InvRotate(pLoc->m_rot.m, _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    const float ux = up[0], uy = up[1], uz = up[2];
    Unk_FeatureTreeNode<Unk_FeatureCover>* pNode = pDb->m_pCoverTree;
    uint32_t count = 0;
    if (pNode != NULL) {
        __m128 bound = Unk_CapsuleBound(pCapsule);
        int32_t data = 0;
        Unk_FeatureStackTreeIter<Unk_FeatureCover> it(pNode, data);
        do {
            bool skip = false;
            __m128 c = pNode->m_sphere.m;
            __m128 d2 = UnkV_Dot3(_mm_sub_ps(bound, c), _mm_sub_ps(bound, c));
            __m128 rsum = _mm_add_ps(c, pCapsule->m_start.m);
            if (!UnkV_AllTrue(_mm_cmplt_ps(d2, UnkV_Splat3(_mm_mul_ps(rsum, rsum))))) {
                skip = true;
            } else if (pNode->m_numChildren == 0) {
                const Unk_FeatureCover* pRec = &pDb->m_pCovers[pNode->m_index];
                Unk_FeatureSeg recSeg = { pRec->m_vert0, pRec->m_vert1 };
                Unk_SegSegResult res;
                sub_08dc430(&res, &seg, &recSeg);
                if (pCapsule->m_start.m[3] > res.m_dist && Unk_DotTop(pRec->m_dir18, ux, uy, uz) > 0.7f) {
                    if (pOut->m_size == pOut->m_allocSize)
                        return count;
                    if (!(pRec->field_24 & 0x80)) {
                        ++count;
                        pOut->PushBack(pRec);
                    }
                }
            }
            pNode = it.NextNode(skip, &data);
        } while (pNode != NULL);
    } else {
        for (int32_t i = 0; (uint32_t)i < pDb->m_numCovers; ++i) {
            const Unk_FeatureCover* pRec = &pDb->m_pCovers[i];
            if (0.7f > Unk_DotTop(pRec->m_dir18, ux, uy, uz))
                continue;
            Unk_FeatureSeg capSeg = Unk_CapsuleSeg(pCapsule);
            Unk_FeatureSeg recSeg = { pRec->m_vert0, pRec->m_vert1 };
            Unk_SegSegResult res;
            sub_08dc430(&res, &capSeg, &recSeg);
            if (pCapsule->m_start.m[3] > res.m_dist) {
                if (pOut->m_size == pOut->m_allocSize)
                    return count;
                if (!(pRec->field_24 & 0x80)) {
                    ++count;
                    pOut->PushBack(pRec);
                }
            }
        }
    }
    return count;
}

// @func 0x006ea650
// Moves every record by m (no trees); the object at +0x30 is given the matrix first.
void sub_06ea650(Unk_FeatureDb* pDb, const Unk_Mat34& m)
{
    if (pDb->field_30 != NULL)
        sub_06eaf00(pDb->field_30, m);
    for (int32_t i = 0; (uint32_t)i < pDb->m_numEdges; ++i)
        sub_06e7720(&pDb->m_pEdges[i], m);
    for (int32_t i = 0; (uint32_t)i < pDb->m_numCorners; ++i)
        sub_06e7550(&pDb->m_pCorners[i], m);
    for (int32_t i = 0; (uint32_t)i < pDb->m_numCovers; ++i)
        sub_06e7850(&pDb->m_pCovers[i], m);
}

// @func 0x006ea840
const Unk_FeatureCorner* GetCorner(const Unk_FeatureDb* pDb, int32_t iCorner)
{
    RECON_ASSERT((uint32_t)iCorner < pDb->m_numCorners, "iCorner < m_cornerArray.size()", s_file, "GetCorner",
                 0x2fa);
    return &pDb->m_pCorners[iCorner];
}
