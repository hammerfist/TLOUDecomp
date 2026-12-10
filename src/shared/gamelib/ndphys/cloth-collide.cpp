// shared/src/gamelib/ndphys/cloth-collide.cpp (TU 920, 0x8e4a80..0x8e6a74 for this file's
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
// Left out (claims released), SIMD-heavy code not reconstructed faithfully in this batch:
// 0x8e5240 (2715 bytes), 0x8e61b0 (584: affine inverse per joint, then a quaternion from
// sub_0cd1060), 0x8e65c0 'Check' (1173), 0x8e6a60 (1327), 0x8e6f90 (4536).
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
    for (U64 i = 0; i < numProtoEdges; i++) {
        if ((pEnabledBits[i >> 6] >> (i & 63)) & 1) {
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
