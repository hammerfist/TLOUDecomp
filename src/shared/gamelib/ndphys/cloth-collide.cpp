// shared/src/gamelib/ndphys/cloth-collide.cpp (TU 920, 0x8e4a80..0x8e8148 for this file's
// functions, 19 in the TU).  Reconstruction by o55-gphys-5.  Path from the assert file string.
//
// Cloth collider (Unk_ClothCollider, unk/ndphys.h; class name UNRESOLVED): a set of vertices
// bound to joints and capsule edges between them, built from a prototype; an object can bind a
// second, external prototype whose vertices and edges are appended after the object's own.  The
// object is 0xc0 bytes and its arrays follow it in memory (assert in Init); field_bc receives the
// size.  Edges are enabled by a 64-bit set (m_edgeEnabledBits, kMaxColliderEdges); each vertex
// keeps the largest radius of the enabled edges that touch it (field_90).
//
// Names with image evidence (assert function strings): Init, InitEdge, InitExternalBindings;
// m_pVerts, m_joint, m_pProto, m_maxNumEdges, m_edgeEnabledBits from the assert expressions.
//
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"         // Process (vf_30, field_a8)
#include "unk/gamelib-script.h"  // sub_07e00e0
#include "unk/level.h"           // Unk_GetGameIface
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"     // Locator, UnkQ_Rotate, UnkQ_InvRotate
#include "unk/ndphys.h"

#define CLOTH_COLLIDE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/cloth-collide.cpp"

enum { kMaxColliderEdges = 64 };     // [N assert text] [V 0x8e4dff]
enum { kSphereListEnd = 9999 };      // vertex index of the terminating sphere record [V 0x8e4de7]

static inline float Max(float a, float b) { return a > b ? a : b; }

static inline bool ReserveExternalSlots(const Unk_ClothColliderProto* pProto)
{
    return ((const U8*)Unk_GetGameIface())[0x2e7d] != 0 || pProto->field_28 != 0;
}

// @func 0x008e4a80
void Unk_ClothCollider::Init(const Unk_ClothColliderProto* pProto, Process* pObj)
{
    RECON_ASSERT(pProto, "pProto", CLOTH_COLLIDE_FILE, "Init", 0x14d);
    U32 maxExternalVerts = 0;
    U32 maxExternalEdges = 0;
    if (ReserveExternalSlots(pProto)) {
        maxExternalVerts = pProto->field_20;
        maxExternalEdges = pProto->field_24;
    }
    U32 numVerts = pProto->field_18;
    U32 maxVerts = maxExternalVerts + numVerts;
    field_60 = numVerts;
    field_64 = 0;
    U32 maxEdges = pProto->field_1c + maxExternalEdges;
    m_maxNumEdges = maxEdges;
    field_58 = maxVerts;
    field_6c = 0;
    field_70 = 0;
    // INFERRED: the first allocation is kept in a local (the assert compares the value returned
    // by operator new[], not a reload of m_pVerts).
    Unk_ClothColliderVert* pVerts = new Unk_ClothColliderVert[maxVerts];
    m_pVerts = pVerts;
    field_48 = new Unk_ClothColliderEdge[maxEdges];
    field_78 = new __m128[maxVerts];
    field_88 = new __m128[maxVerts];
    field_80 = new __m128[maxVerts];
    field_90 = new float[maxVerts];
    field_68 = 0;
    memset(field_90, 0, maxVerts * sizeof(float));
    RECON_ASSERT((char*)pVerts == (char*)this + sizeof(*this),
                 "reinterpret_cast<uintptr_t>((Vert*)m_pVerts) == reinterpret_cast<uintptr_t>(this) + sizeof(*this)",
                 CLOTH_COLLIDE_FILE, "Init", 0x16a);

    for (U32 ii = 0; ii < field_60; ii++) {
        const Unk_ClothColliderProtoVert& protoVert = pProto->field_08[ii];
        float scale = pProto->field_04;
        m_pVerts[ii].m_pos[0] = scale * protoVert.m_pos[0];
        m_pVerts[ii].m_pos[1] = scale * protoVert.m_pos[1];
        m_pVerts[ii].m_pos[2] = scale * protoVert.m_pos[2];
        if (protoVert.field_2c >= 0.0f)
            field_68++;
        U32 jointId = protoVert.field_10 ? protoVert.field_10 : protoVert.field_14;
        I32 joint = sub_07e00e0(pObj, jointId);
        m_pVerts[ii].m_joint = joint;
        // The joint name is printed as "" (no string lookup in this build).
        RECON_ASSERTF(joint >= 0, "m_pVerts[ii].m_joint >= 0", CLOTH_COLLIDE_FILE, "Init", 0x177,
                      "Joint '%s' not found for cloth collider", "");
    }

    U32 numSpheres = field_68;
    Unk_ClothColliderSphere* pSpheres = new Unk_ClothColliderSphere[numSpheres + 1];
    field_50 = pSpheres;
    U32 iSphere = 0;
    for (U32 i = 0; i < field_60; i++) {
        if (pProto->field_08[i].field_2c >= 0.0f) {
            const Unk_ClothColliderProtoVert& protoVert = pProto->field_08[i];
            Unk_ClothColliderSphere& s = pSpheres[iSphere];
            s.field_00 = i;
            s.field_04 = protoVert.field_18;
            s.field_08 = protoVert.field_28;
            s.field_10 = protoVert.field_1c;
            s.field_14 = protoVert.field_20;
            s.field_18 = protoVert.field_24;
            if (protoVert.field_2c > 1e-5f)
                s.field_0c = 1.0f / protoVert.field_2c;
            else
                s.field_0c = 0.0f;
            iSphere++;
        }
    }
    Unk_ClothColliderSphere& end = pSpheres[numSpheres];
    end.field_00 = kSphereListEnd;
    end.field_04 = 0;
    end.field_08 = 0;
    end.field_0c = 0.0f;
    end.field_10 = 0;
    end.field_14 = 0;
    end.field_18 = 0;

    RECON_ASSERTF(kMaxColliderEdges >= m_maxNumEdges, "m_edgeEnabledBits.GetMaxBitCount() >= m_maxNumEdges",
                  CLOTH_COLLIDE_FILE, "Init", 0x197, "too many collider edges -- please increase kMaxColliderEdges");
    m_edgeEnabledBits[0] = 0;
    U32 numEdges = pProto->field_1c;
    for (U32 i = 0; i < numEdges; i++) {
        if (!pProto->field_10[i].field_08)
            m_edgeEnabledBits[i >> 6] |= (U64)1 << (i & 63);
    }
    m_pProto = pProto;
    field_a0 = NULL;
    field_b8 = 0;
    sub_08e4f10(m_edgeEnabledBits);
    // The vertex array itself is not counted (as compiled).
    field_bc = sizeof(*this) + field_58 * 3 * sizeof(__m128) + m_maxNumEdges * sizeof(Unk_ClothColliderEdge) +
               field_58 * sizeof(float);
}

// @func 0x008e4f10
// Builds the enabled edges of the prototype, then every edge of the external prototype, and
// raises each vertex's radius to the largest radius of its edges.
void Unk_ClothCollider::sub_08e4f10(const U64* pEnabledBits)
{
    U32 numEdges = 0;
    Unk_ClothColliderEdge* pEdges = field_48;
    U32 numProtoEdges = m_pProto->field_1c;
    for (U32 i = 0; i < numProtoEdges; i++) {
        // Q14: the bit index is widened to 64 bits (the loop compare stays 32-bit).
        if ((pEnabledBits[(U64)i >> 6] >> ((U64)i & 63)) & 1) {
            InitEdge(m_pProto, i, numEdges, 0);
            const Unk_ClothColliderEdge& e = pEdges[numEdges++];
            field_90[e.field_08] = Max(field_90[e.field_08], e.field_00);
            field_90[e.field_0c] = Max(field_90[e.field_0c], e.field_04);
        }
    }
    field_64 = numEdges;

    U32 numExternalEdges = 0;
    if (field_a0) {
        numExternalEdges = field_a0->field_1c;
        for (U32 i = 0; i < numExternalEdges; i++) {
            U32 iOut = numEdges + i;
            InitEdge(field_a0, i, iOut, field_60);
            const Unk_ClothColliderEdge& e = pEdges[iOut];
            field_90[e.field_08] = Max(field_90[e.field_08], e.field_00);
            field_90[e.field_0c] = Max(field_90[e.field_0c], e.field_04);
        }
    }
    field_70 = numExternalEdges;
}

// @func 0x008e5080
// Finds both vertices of prototype edge iEdge by name; the radii are at least 0.001 and scaled.
void Unk_ClothCollider::InitEdge(const Unk_ClothColliderProto* pProto, U32 iEdge, U32 iOut, U32 vertBase)
{
    bool vertAFound = false;
    bool vertBFound = false;
    U32 numVerts = pProto->field_18;
    if (numVerts) {
        const Unk_ClothColliderProtoVert* pVerts = pProto->field_08;
        U32 nameA = pProto->field_10[iEdge].field_00;
        U32 nameB = pProto->field_10[iEdge].field_04;
        Unk_ClothColliderEdge& e = field_48[iOut];
        for (U64 i = 0; i < numVerts; i++) {
            U32 name = pVerts[i].field_14;
            if (nameA == name) {
                e.field_08 = vertBase + i;
                vertAFound = true;
                e.field_00 = Max(0.001f, pProto->field_08[i].field_0c) * pProto->field_04;
            }
            if (nameB == name) {
                e.field_0c = vertBase + i;
                vertBFound = true;
                e.field_04 = Max(0.001f, pProto->field_08[i].field_0c) * pProto->field_04;
            }
        }
    }
    RECON_ASSERTF(vertAFound, "vertAFound", CLOTH_COLLIDE_FILE, "InitEdge", 0x1c3,
                  "Could not find vertex '%s' for cloth collider edge", "");
    RECON_ASSERTF(vertBFound, "vertBFound", CLOTH_COLLIDE_FILE, "InitEdge", 0x1c4,
                  "Could not find vertex '%s' for cloth collider edge", "");
}

// @func 0x008e5ce0
// Binds the vertices of an external prototype to joints of pObj (appended after the own
// vertices) and rebuilds the edges.  Nothing changes when the prototype has too many.
void Unk_ClothCollider::InitExternalBindings(Process* pObj, const Unk_ClothColliderProto* pExternalColliderProto)
{
    RECON_ASSERT(pExternalColliderProto, "pExternalColliderProto", CLOTH_COLLIDE_FILE, "InitExternalBindings", 0x27c);
    RECON_ASSERT(m_pProto, "m_pProto", CLOTH_COLLIDE_FILE, "InitExternalBindings", 0x27d);
    U32 maxExternalVerts = 0;
    U32 maxExternalEdges = 0;
    if (ReserveExternalSlots(m_pProto)) {
        maxExternalVerts = m_pProto->field_20;
        maxExternalEdges = m_pProto->field_24;
    }
    U32 numExternalEdges = pExternalColliderProto->field_1c;
    U32 numExternalVerts = pExternalColliderProto->field_18;
    RECON_ASSERTF(numExternalEdges <= maxExternalEdges, "numExternalEdges <= maxExternalEdges", CLOTH_COLLIDE_FILE,
                  "InitExternalBindings", 0x286, "Too few external edges specified; add more.");
    RECON_ASSERTF(numExternalVerts <= maxExternalVerts, "numExternalVerts <= maxExternalVerts", CLOTH_COLLIDE_FILE,
                  "InitExternalBindings", 0x287, "Too few external verts specified; add more.");
    if (numExternalEdges > maxExternalEdges || numExternalVerts > maxExternalVerts)
        return;

    field_70 = numExternalEdges;
    field_6c = numExternalVerts;
    field_a0 = pExternalColliderProto;
    for (U32 i = 0; i < field_6c; i++) {
        const Unk_ClothColliderProtoVert& protoVert = pExternalColliderProto->field_08[i];
        U32 jointId = protoVert.field_10 ? protoVert.field_10 : protoVert.field_14;
        U32 iVert = field_60 + i;
        float scale = pExternalColliderProto->field_04;
        m_pVerts[iVert].m_pos[0] = scale * protoVert.m_pos[0];
        m_pVerts[iVert].m_pos[1] = scale * protoVert.m_pos[1];
        m_pVerts[iVert].m_pos[2] = scale * protoVert.m_pos[2];
        I32 joint = sub_07e00e0(pObj, jointId);
        m_pVerts[iVert].m_joint = joint;
        RECON_ASSERTF(joint >= 0, "m_pVerts[iVert].m_joint >= 0", CLOTH_COLLIDE_FILE, "InitExternalBindings", 0x2a4,
                      "Joint '%s' not found for cloth collider bound to external object '%s'", "", pObj->vf_30());
    }
    sub_08e4f10(m_edgeEnabledBits);
    field_b8 = pObj->field_a8;
}

// @func 0x008e6000
// Drops the external bindings (counts and the bound object's id only).
void Unk_ClothCollider::sub_08e6000()
{
    field_6c = 0;
    field_70 = 0;
    field_b8 = 0;
}

// @func 0x008e6020
// External vertices into the parent's space: joint locator applied to the vertex (whose w lane
// carries the joint index bits, as loaded), then the inverse of `parent`.
void Unk_ClothCollider::sub_08e6020(const Locator& parent, const Locator* pJoints)
{
    U32 end = field_60 + field_6c;
    for (U32 i = field_60; i < end; i++) {
        const Unk_ClothColliderVert& vert = m_pVerts[i];
        const Locator& joint = pJoints[(U16)vert.m_joint];
        __m128 v = _mm_loadu_ps(vert.m_pos);
        __m128 world = _mm_add_ps(UnkQ_Rotate(joint.m_rot.m, v), joint.m_pos.m);
        field_78[i] = UnkQ_InvRotate(parent.m_rot.m, _mm_sub_ps(world, parent.m_pos.m));
    }
}

// @func 0x008e6130
// field_88[i] = field_80[i] transformed by m (rows 0-2 scaled by x, y, z, plus row 3).
void Unk_ClothCollider::sub_08e6130(const Unk_Mat44& m)
{
    U32 n = field_60 + field_6c;
    if (n == 0)
        return;
    const __m128* pIn = field_80;
    __m128* pOut = field_88;
    __m128 r0 = m.row[0].m;
    __m128 r1 = m.row[1].m;
    __m128 r2 = m.row[2].m;
    __m128 r3 = m.row[3].m;
    for (U64 i = 0; i < n; i++) {
        __m128 v = pIn[i];
        __m128 t = _mm_add_ps(_mm_mul_ps(r0, UnkV_Splat0(v)), _mm_mul_ps(UnkV_Splat1(v), r1));
        t = _mm_add_ps(_mm_mul_ps(UnkV_Splat2(v), r2), t);
        pOut[i] = _mm_add_ps(r3, t);
    }
}

// @func 0x008e6400
// New enabled-edge set: rebuilds the edges, then recomputes the vertex radii from the enabled
// edges (the rebuild already raised them once; both passes are in the original).
void Unk_ClothCollider::sub_08e6400(const U64* pEnabledBits)
{
    if (!m_pProto)
        return;
    m_edgeEnabledBits[0] = pEnabledBits[0];
    sub_08e4f10(pEnabledBits);
    memset(field_90, 0, field_60 * sizeof(float));
    U32 numEdges = field_64;
    const Unk_ClothColliderEdge* pEdges = field_48;
    float* pRadius = field_90;
    for (U64 i = 0; i < numEdges; i++) {
        pRadius[pEdges[i].field_08] = Max(pRadius[pEdges[i].field_08], pEdges[i].field_00);
        pRadius[pEdges[i].field_0c] = Max(pRadius[pEdges[i].field_0c], pEdges[i].field_04);
    }
}

// Unreferenced empty functions (no callers, no table slots); parameters UNRESOLVED.
// @func 0x008e64a0
void sub_08e64a0()
{
}

// @func 0x008e64b0
void sub_08e64b0()
{
}

// @func 0x008e64c0
void sub_08e64c0()
{
}

// @func 0x008e64d0
void sub_08e64d0()
{
}

template <typename T>
static inline void Relocate(T*& p, ptrdiff_t delta, char* lo, char* hi)
{
    char* q = (char*)p;
    if (q < hi && q >= lo && q)
        p = (T*)(q + delta);
}

// @func 0x008e64e0
// Moves the array pointers that lie in [lo, hi) by delta.
void Unk_ClothCollider::sub_08e64e0(ptrdiff_t delta, char* lo, char* hi)
{
    Relocate(field_78, delta, lo, hi);
    Relocate(field_80, delta, lo, hi);
    Relocate(field_88, delta, lo, hi);
    Relocate(m_pVerts, delta, lo, hi);
    Relocate(field_48, delta, lo, hi);
    Relocate(field_50, delta, lo, hi);
    Relocate(field_90, delta, lo, hi);
}

// @func 0x008e65b0
void sub_08e65b0()
{
}

static inline __m128 Reciprocal(__m128 v)
{
    __m128 r = _mm_rcp_ps(v);
    return r + r * (_mm_setzero_ps() - (v * r + _mm_set1_ps(-1.f)));
}

static inline __m128 Splat(float x) { return _mm_set1_ps(x); }
static inline __m128 Dot3(__m128 a, __m128 b)
{
    __m128 p = a * b;
    return _mm_permute_ps(_mm_permute_ps(p, 0x4e) + (p + _mm_permute_ps(p, 0x39)), 0);
}
static inline __m128 Cross3(__m128 a, __m128 b)
{
    return _mm_permute_ps(a * _mm_permute_ps(b, 9) - b * _mm_permute_ps(a, 9), 9);
}
static inline __m128 InvSqrt(__m128 d)
{
    __m128 r = _mm_rsqrt_ps(d);
    return r + (r * Splat(0.5f)) * (_mm_setzero_ps() - (d * (r * r) + Splat(-1.f)));
}
static inline __m128 Length(__m128 d, __m128 inv)
{
    return _mm_and_ps(d * inv, _mm_cmple_ps(Splat(__FLT_MIN__), d));
}
static inline __m128 Magnitude(__m128 v)
{
    __m128 d = Dot3(v, v);
    return Length(d, InvSqrt(d));
}
static inline __m128 SafeReciprocal(__m128 v)
{
    return v[0] == 0.f ? _mm_setzero_ps() : Reciprocal(v);
}
template<bool interiors> static inline void CollideDiscrete(
    Unk_ClothCollider* collider, const Unk_934Face* faces, U32 faceCount,
    const Unk_934Spring* edges, U32 edgeCount, __m128* p, const float* weights, __m128* v,
    U32 vertices, U32 step, U32 steps, const __m128* timeStep,
    const __m128* strength, const __m128* frictionCoeff)
{
    U32 count = collider->field_64 + collider->field_70;
    if (!count)
        return;
    auto* capsules = collider->field_48;
    auto* current = collider->field_78;
    auto* previous = collider->field_88;
    __m128 begin = Splat(float(step) / float(steps)), end = Splat(float(step + 1) / float(steps));
    __m128 dt = *timeStep, invDt = Reciprocal(dt);
    __m128 zero = _mm_setzero_ps();

    for (U32 j = 0; j < count; ++j) {
        const auto& c = capsules[j];
        __m128 da = current[c.field_08] - previous[c.field_08], db = current[c.field_0c] - previous[c.field_0c];
        __m128 a = previous[c.field_08] + begin * da, b = previous[c.field_0c] + begin * db;
        __m128 va = ((previous[c.field_08] + end * da) - a) * invDt;
        __m128 vb = ((previous[c.field_0c] + end * db) - b) * invDt;
        __m128 axis = b - a;
        __m128 invLengthSq = SafeReciprocal(Dot3(axis, axis));
        auto sample = [&](__m128 p, __m128 v, float w) {
            __m128 t = _mm_min_ps(_mm_max_ps(Dot3(axis, p - a) * invLengthSq, zero), Splat(1.f));
            __m128 diff = p - (a + axis * t);
            __m128 distance = Magnitude(diff);
            __m128 normal = diff * SafeReciprocal(distance);
            __m128 radius = Splat(c.field_00) + t * (Splat(c.field_04) - Splat(c.field_00));
            __m128 relative = v - (va + t * (vb - va));
            __m128 speed = Dot3(relative, normal);
            __m128 tangent = relative - normal * speed;
            __m128 depth = _mm_max_ps(zero, radius - (distance + speed * dt));
            __m128 weight = Splat(w);
            __m128 mass = SafeReciprocal(weight);
            __m128 impulse = depth * (*strength) * invDt * mass;
            __m128 friction = (zero - (*frictionCoeff)) * impulse
                            * SafeReciprocal(Magnitude(tangent));
            __m128 slide = _mm_max_ps(Splat(-1.f), friction) * mass;
            return weight * (normal * impulse + tangent * slide);
        };
        for (U32 i = 0; i < vertices; ++i)
            v[i] += sample(p[i], v[i], weights[i]);
        if (!interiors)
            continue;
        int32_t subdivisions = *reinterpret_cast<const int32_t*>(reinterpret_cast<const U8*>(Unk_GetGameIface()) + 0x2f78);
        for (U32 i = 0; i < edgeCount; ++i) {
            const auto& s = edges[i];
            for (int32_t k = 1; k < subdivisions; ++k) {
                float t = float(k) / float(subdivisions);
                __m128 pos = p[s.a] + Splat(t) * (p[s.b] - p[s.a]);
                __m128 vel = v[s.a] + Splat(t) * (v[s.b] - v[s.a]);
                float weight = (1.f - t) * weights[s.a] + t * weights[s.b];
                __m128 dv = sample(pos, vel, weight);
                v[s.a] += dv;
                v[s.b] += dv;
            }
        }
        for (U32 i = 0; i < faceCount; ++i) {
            const auto& t = faces[i];
            for (int32_t k = 1; k < subdivisions - 1; ++k) {
                float z = float(k) / float(subdivisions);
                for (int32_t l = 1; l < subdivisions - k; ++l) {
                    float y = (float(l) / float(subdivisions - k)) * (1.f - z);
                    float x = 1.f - y - z;
                    __m128 pos = Splat(x) * p[t.a] + Splat(y) * p[t.b] + Splat(z) * p[t.c];
                    __m128 vel = Splat(x) * v[t.a] + Splat(y) * v[t.b] + Splat(z) * v[t.c];
                    float weight = x * weights[t.a] + y * weights[t.b] + z * weights[t.c];
                    __m128 dv = sample(pos, vel, weight);
                    v[t.a] += dv;
                    v[t.b] += dv;
                    v[t.c] += dv;
                }
            }
        }
    }
}


// @func 0x008e6a60
void sub_08e6a60(Unk_ClothCollider* c, __m128* p, const float* weights, __m128* v, U32 count, U32 step, U32 steps,
                 const __m128* dt, const __m128* strength, const __m128* friction, const __m128*)
{
    CollideDiscrete<false>(c, NULL, 0, NULL, 0, p, weights, v, count, step, steps, dt, strength, friction);
}

// @func 0x008e6f90
void sub_08e6f90(Unk_ClothCollider* c, const Unk_934Face* faces, U32 faceCount, const Unk_934Spring* edges, U32 edgeCount,
                 __m128* p, const float* weights, __m128* v, U32 count, U32 step, U32 steps,
                 const __m128* dt, const __m128* strength, const __m128* friction, const __m128*)
{
    CollideDiscrete<true>(c, faces, faceCount, edges, edgeCount, p, weights, v, count, step, steps, dt, strength, friction);
}

// @func 0x008e61b0
void sub_08e61b0(Unk_ClothCollider* collider, const __m128* joints)
{
    for (U32 i = 0; i < collider->field_60 + collider->field_6c; ++i) {
        const auto& vert = collider->m_pVerts[i];
        __m128 p;
        memcpy(&p, &vert, sizeof(p));
        const __m128* src = joints + 3 * U16(vert.m_joint);
        __m128 x = src[0], y = src[1], z = src[2], pos = _mm_setr_ps(0.f, 0.f, 0.f, 1.f);
        _MM_TRANSPOSE4_PS(x, y, z, pos);
        __m128 a = Cross3(y, z), b = Cross3(z, x), c = Cross3(x, y);
        __m128 scale = _mm_blend_ps(Reciprocal(Dot3(z, c)), _mm_setzero_ps(), 8);
        __m128 zero = _mm_setzero_ps();
        _MM_TRANSPOSE4_PS(a, b, c, zero);
        __m128 t = _mm_setzero_ps() - pos;
        __m128 translation = (c * Splat(t[2]) + (a * Splat(t[0]) + b * Splat(t[1]))) * scale;
        Unk_Mat44 inv;
        inv.row[0].m = _mm_blend_ps(a * scale, _mm_setzero_ps(), 8);
        inv.row[1].m = _mm_blend_ps(b * scale, _mm_setzero_ps(), 8);
        inv.row[2].m = _mm_blend_ps(c * scale, _mm_setzero_ps(), 8);
        inv.row[3].m = _mm_blend_ps(translation, Splat(1.f), 8);
        Unk_Vec4 q;
        sub_0cd1060(&q, inv);
        collider->field_88[i] = UnkQ_Rotate(q.m, p) + inv.row[3].m;
    }
}

static inline __m128 ClampUnit(__m128 v)
{
    return _mm_min_ps(_mm_max_ps(v, _mm_setzero_ps()), Splat(1.f));
}

// @func 0x008e65c0
void Check(Unk_ClothCollider* c, const __m128* delta, const __m128* dt, const __m128* p, const __m128* v,
           const float* pInvMass, const U16* indices, U32 count, U32 step, U32 steps)
{
    __m128 start = Splat(float(step) / float(steps)), end = Splat(float(step + 1) / float(steps));
    for (U32 i = 0; i < c->field_64 + c->field_70; ++i) {
        const auto& e = c->field_48[i];
        __m128 a = c->field_88[e.field_08], b = c->field_88[e.field_0c];
        __m128 da = c->field_78[e.field_08] - a, db = c->field_78[e.field_0c] - b;
        __m128 a0 = a + start * da, a1 = a + end * da;
        __m128 axis0 = (b + start * db) - a0;
        __m128 axis1 = (b + end * db) - a1;
        __m128 invLengthSq = SafeReciprocal(Dot3(axis0, axis0));
        for (U32 j = 0; j < count; ++j) {
            U32 index = indices[j];
            __m128 next = p[index] + (v[index] + delta[index]) * *dt;
            __m128 r0 = p[index] - a0, r1 = next - a1;
            __m128 u = Dot3(axis1, r0), w = Dot3(axis0, r1);
            __m128 d = Dot3(axis0, r0) + ((Dot3(axis1, r1) - u) - w);
            __m128 t = ClampUnit((_mm_setzero_ps() - (u + w)) * SafeReciprocal(d + d));
            __m128 axis = axis0 + t * (axis1 - axis0);
            __m128 offset = r0 + t * (r1 - r0);
            __m128 f = ClampUnit(Dot3(offset, axis) * invLengthSq);
            float thickness = e.field_00 + f[0] * (e.field_04 - e.field_00);
            float sepDist = Magnitude(next - (a1 + f * axis1))[0];
            RECON_ASSERT(pInvMass[index] < 0.0001f || (sepDist - thickness) > -0.00001f,
                         "pInvMass[index] < 0.0001f || (sepDist - thickness) > -0.00001f",
                         CLOTH_COLLIDE_FILE, "Check", 0x3eb);
        }
    }
}

static inline __m128 FloatBits(U32 bits)
{
    return _mm_castsi128_ps(_mm_set1_epi32(bits));
}
static inline __m128 Direction(__m128 v)
{
    __m128 d = Dot3(v, v);
    return _mm_and_ps(v * InvSqrt(d), _mm_cmplt_ps(Splat(1.e-30f), d));
}
static inline __m128 AxisExcess(__m128 offset, __m128 axis, U32 extent)
{
    __m128 d = Dot3(offset, axis);
    __m128 zero = _mm_setzero_ps();
    __m128 sign = _mm_or_ps(_mm_and_ps(_mm_cmpge_ps(d, zero), Splat(1.f)),
                            _mm_and_ps(_mm_cmplt_ps(d, zero), Splat(-1.f)));
    __m128 excess = _mm_and_ps(d, FloatBits(0x7fffffff)) - FloatBits(extent);
    return axis * (_mm_max_ps(zero, excess) * sign);
}
static inline bool PositiveStep(const Unk_Vec4& dt)
{
    return _mm_movemask_ps(_mm_cmplt_ps(_mm_setzero_ps(), dt.m)) == 15;
}

// @func 0x008e5240
void sub_08e5240(void* collider, const Locator* parent, const Locator* joints, const Unk_Vec4* dt)
{
    auto* c = static_cast<Unk_ClothCollider*>(collider);
    memcpy(c->field_80, c->field_88, sizeof(__m128) * (c->field_60 + c->field_6c));
    __m128* old = c->field_78;
    c->field_78 = c->field_88;
    c->field_88 = old;
    Locator* frames = reinterpret_cast<Locator*>(c->pad_00);
    frames[0] = frames[1];
    frames[1] = *parent;
    for (U32 i = 0; i < c->field_60; ++i) {
        const auto& vert = c->m_pVerts[i];
        const Locator& joint = joints[U16(vert.m_joint)];
        __m128 p;
        memcpy(&p, &vert, sizeof(p));
        p = UnkQ_Rotate(joint.m_rot.m, p) + joint.m_pos.m;
        c->field_78[i] = UnkQ_InvRotate(parent->m_rot.m, p - parent->m_pos.m);
    }

    auto& previousTime = *reinterpret_cast<float*>(c->pad_a8);
    if (PositiveStep(*dt)) {
        if (c->field_68) {
            __m128 acceleration = UnkQ_InvRotate(parent->m_rot.m, _mm_setr_ps(0.f, -4.9f, 0.f, -4.9f));
            __m128 gravity = dt->m * (dt->m * acceleration);
            __m128 ratio = dt->m * Reciprocal(Splat(previousTime));
            auto toCurrent = [&](const __m128& p) {
                __m128 ws = frames[0].m_pos.m + UnkQ_Rotate(frames[0].m_rot.m, p);
                return UnkQ_InvRotate(parent->m_rot.m, ws - parent->m_pos.m);
            };
            for (U32 j = 0; j < c->field_68; ++j) {
                const auto& sphere = c->field_50[j];
                U32 i = sphere.field_00;
                __m128 prev = toCurrent(c->field_80[i]);
                __m128 pos = toCurrent(c->field_88[i]);
                __m128 x = dt->m * FloatBits(sphere.field_08);
                __m128 damping = Reciprocal((x + Splat(1.f)) + x * (x * Splat(0.48f))
                                            + x * (x * (x * Splat(0.235f))));
                __m128 predicted = (pos + damping * ((pos - prev) * ratio)) + gravity;
                __m128 target = c->field_78[i];
                __m128 diff = target - predicted;
                __m128 move = _mm_max_ps(_mm_setzero_ps(), Magnitude(diff) - FloatBits(sphere.field_04));
                __m128 constrained = predicted + move * Direction(diff);
                __m128 offset = constrained - target;
                __m128 q = joints[c->m_pVerts[i].m_joint].m_rot.m;
                auto jointAxis = [&](const __m128& axis) {
                    return UnkQ_InvRotate(parent->m_rot.m, UnkQ_Rotate(q, axis));
                };
                constrained -= AxisExcess(offset, jointAxis(_mm_setr_ps(1,0,0,0)), sphere.field_10);
                constrained -= AxisExcess(offset, jointAxis(_mm_setr_ps(0,1,0,0)), sphere.field_14);
                constrained -= AxisExcess(offset, jointAxis(_mm_setr_ps(0,0,1,0)), sphere.field_18);
                c->field_78[i] = constrained;
            }
        }

        for (U32 pass = 0; pass < 3; ++pass) {
            for (U32 i = 0; i < c->field_68; ++i) {
                const auto& a = c->field_50[i];
                __m128 wa = Splat(a.field_0c);
                for (U32 j = i + 1; j < c->field_68; ++j) {
                    const auto& b = c->field_50[j];
                    __m128 wb = Splat(b.field_0c);
                    __m128 diff = c->field_78[b.field_00] - c->field_78[a.field_00];
                    __m128 radii = Splat(c->field_90[a.field_00] + c->field_90[b.field_00]);
                    __m128 overlap = _mm_max_ps(_mm_setzero_ps(), radii - Magnitude(diff));
                    __m128 inv = Reciprocal(_mm_max_ps(wa + wb, Splat(__FLT_MIN__)));
                    __m128 n = Direction(diff);
                    c->field_78[a.field_00] += n * ((_mm_setzero_ps() - overlap) * wa * inv);
                    c->field_78[b.field_00] += n * (overlap * wb * inv);
                }
            }
        }
    }
    memcpy(c->field_80, c->field_88, sizeof(__m128) * (c->field_60 + c->field_6c));
    previousTime = PositiveStep(*dt) ? dt->m[0] : 0.0333f;
}
