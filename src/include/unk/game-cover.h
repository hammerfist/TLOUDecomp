// Player cover declarations (t1ps4/src/game/player/): cover-edge.cpp (TU 522),
// cover-edge-spline.cpp (TU 477) and cover/cover-environment.cpp (TU 600), plus the cover
// accessor of ai/agent/npc-follow.cpp (TU 112) that the cover edge calls.
// NOT an original header.  Owner: o55-gply-2.  Others may append; keep edits small.
// Evidence tags: [V] offset / role read from the machine code (address given), [N] name from
// image text (assert / __FUNCTION__ strings), [I] inferred.
#ifndef UNK_GAME_COVER_H
#define UNK_GAME_COVER_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"      // Unk_Vec4
#include "unk/bound-frame.h"   // RigidBodyHandle
#include "unk/feature.h"       // Unk_FeatureCover, Unk_FeatureEdgePoint
#include "unk/assert.h"
#include "unk/process-handle.h"   // Unk_ProcessHandle
#include "../../shared/corelib/containers/fixedsizeheap.h"   // FixedSizeHeap (TU 1474)

class Process;

// ---------------------------------------------------------------------------
// Reference to one cover record of a feature database: the handle of the body the cover moves
// with, a cached point and the record.  0x30 bytes (stride of the query result list in
// 0x490390 [V]).  Same layout as Unk_FeatureEdgePoint (feature.h), whose member sub_06ed370
// cover-edge.cpp calls on it (0x50f872, 0x510d2c): the original probably used one class for
// both record kinds [I].  Class name UNRESOLVED.
// ---------------------------------------------------------------------------
struct Unk_CoverRef
{
    RigidBodyHandle         m_handle;   // +0x00 [V 0x50f0d0]
    Unk_Vec4                m_point;    // +0x10 [V 0x50f877] written by sub_06ed370
    const Unk_FeatureCover* m_pCover;   // +0x20 [V] flags byte +0x24 read by 0x50f470 / 0x5104c0

    // The feature-db-ref.cpp view of the same object (layout-identical, see above). [I]
    Unk_FeatureEdgePoint*       AsEdgePoint()       { return (Unk_FeatureEdgePoint*)this; }
};

// npc-follow.cpp (TU 112, not reconstructed): world-space normal of the cover (direction
// +0x18 .. of the record rotated by the body locator, negated unless flag 8 of +0x24 is set).
// Returns through sret [V 0xe2590].
Unk_Vec4 sub_00e2590(const Unk_CoverRef* pRef);

// cover-edge.cpp callee in TU 512 (no path, not reconstructed); bool in al [V 0x50f11e].
bool sub_04ee1f0(const Unk_CoverRef* pRef);

// ---------------------------------------------------------------------------
// One cover edge (cover-edge.cpp, TU 522).  0x60 bytes: element of the 0x60-stride lists of
// cover-edge-spline.cpp [V 0x4900f0, 0x490390].  Class name UNRESOLVED.
// ---------------------------------------------------------------------------
struct Unk_CoverEdge
{
    uint8_t         field_00;     // +0x00 [V] 0 after construction from a cover; read by 0x510190
    bool            m_valid;      // +0x01 [V] true after construction from a cover (0x50efd0)
    uint8_t         pad_02[0x0e];
    Unk_CoverRef    m_ref;        // +0x10 [V]
    RigidBodyHandle field_40;     // +0x40 [V] zeroed by both constructors; otherwise UNRESOLVED
    Unk_Vec4        m_normal;     // +0x50 [V] cover normal with y cleared, normalised (0x50efd0)

    Unk_CoverEdge();                                  // 0x50efa0
    Unk_CoverEdge(const Unk_CoverRef& ref);           // 0x50efd0
    Process* sub_050f0b0() const;                     // 0x50f0b0 process owning the body [I]
    void     sub_050f0c0();                           // 0x50f0c0 m_valid = false
    bool     sub_050f0d0(const Unk_CoverEdge& other) const;   // 0x50f0d0 same record and body
    bool     sub_050f110() const;                     // 0x50f110 m_valid && sub_04ee1f0
    Unk_Vec4 sub_050f130() const;                     // 0x50f130 XZ direction end - start [I]
    Unk_Vec4 sub_050f470() const;                     // 0x50f470 end point (vert1, vert0 if flag 4) [I]
    Unk_Vec4 sub_050f5f0() const;                     // 0x50f5f0 start point (vert0, vert1 if flag 4) [I]
    Unk_Vec4 sub_050f770() const;                     // 0x50f770 sub_00e2590 of m_ref
    Unk_Vec4 sub_050f7a0() const;                     // 0x50f7a0 normalised cross(normal, up) [I]
    Unk_Vec4 sub_050f850(Unk_Vec4 p);                 // 0x50f850 closest point on the cover [I]
    uint8_t  sub_0510190() const;               // 0x510190 field_00
    uint32_t sub_05104c0() const;                     // 0x5104c0 cover flag bit 0
    bool     sub_05104d0() const;                     // 0x5104d0 cover flag bit 1
    // UNRESOLVED (not reconstructed): 0x50f890 GetClosestPointOnGround, 0x5101a0, 0x5104e0.
};

// Static vector (0, 1, 0, 0) through sret [V 0x50f790].  Role [I]: up vector.
Unk_Vec4 sub_050f790();

// 0x5104e0 (cover-edge.cpp, not reconstructed): score of the edge *self relative to the edge
// pPrev whose two end points are passed (start, end order depends on the caller's direction);
// float in xmm0, `debug` selects the debug path [V 0x490546..0x49054e].
float sub_05104e0(const Unk_CoverEdge* self, const Unk_Vec4* pA, const Unk_Vec4* pB,
                  const Unk_CoverEdge* pPrev, bool debug, float f);

// 0x510a00 / 0x510af0 / 0x510d10 (cover-edge.cpp): 0, 1 or 2 by the angle between `dir` and the
// XZ direction from `from` to a point (to: 0x510a00; every hostile living NPC: 0x510af0, max).
float sub_0510a00(const Unk_Vec4& from, const Unk_Vec4& to, const Unk_Vec4& dir);
float sub_0510af0(const Unk_Vec4& from, const Unk_Vec4& dir);
float sub_0510d10(Unk_Vec4 p, Unk_CoverRef ref);   // callers 0x4eb4c0, 0x4ec9b0 (TU 512)

// ---------------------------------------------------------------------------
// cover-edge-spline.cpp (TU 477): a chain of cover edges turned into Catmull-Rom splines.
// ---------------------------------------------------------------------------
struct Unk_CatmullRom;        // unk/spline.h
class NdLocatableObject;      // unk/game-object.h

// List with a fixed capacity ('ListArray', corelib/containers/list-array.h [N assert of the
// inlined PushBack, line 0xc4]).  Storage comes from operator new[] without element
// construction [V 0x490070, 0x490164].
template <class T>
struct Unk_CoverList
{
    uint32_t m_size;        // +0x00 [N 'm_size']
    uint32_t m_allocSize;   // +0x04 [N 'm_allocSize']
    T*       m_pData;       // +0x08

    void Alloc(uint32_t n)
    {
        m_size = 0;
        m_allocSize = n;
        m_pData = (T*)new uint8_t[n * sizeof(T)];
    }
    void PushBack(const T& v)
    {
        RECON_ASSERTF(m_size < m_allocSize, "m_size < m_allocSize",
                      "../../shared/src\\corelib/containers/list-array.h", "PushBack", 0xc4,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", m_size, m_allocSize);
        m_pData[m_size] = v;
        m_size++;
    }
};

// Position on the chain of splines ('splineLocator' [N assert in MoveLocatorOnSpline]).
// 0x28 bytes [V copies in 0x491b20].
struct Unk_SplineLocator
{
    Unk_Vec4 m_pos;            // +0x00 [V] world position (sub_0786340)
    Unk_Vec4 m_rot;            // +0x10 [V] rotation quaternion (GetRotation)
    int32_t  m_segmentIndex;   // +0x20 [N 'splineLocator.m_segmentIndex'] index in m_coverWrapperList
    float    m_tt;             // +0x24 [N 'result.m_tt'] parameter 0..1 along that wrapper
};

// Callbacks passed by the callers of the queries (vtable slot 0 only [V]).  Placeholders.
class Unk_CoverPairFilter     // 0x491650: called with the wrapper's two edges
{
public:
    virtual bool vf_00(const Unk_CoverEdge* pEdge0, const Unk_CoverEdge* pEdge1) = 0;
};
class Unk_CoverEdgeFilter     // 0x491b20: called with one edge
{
public:
    virtual bool vf_00(const Unk_CoverEdge* pEdge) = 0;
};

// One spline over one edge or between two neighbouring edges ('m_coverWrapperList' [N]).
// 0x40 bytes [V stride 0x491650].  m_pEdge0 == m_pEdge1 for a spline along a single edge,
// otherwise the spline has extra end segments and only segments 1..2 are used [V 0x491890].
struct Unk_CoverWrapper
{
    Unk_CatmullRom*      m_pSpline;   // +0x00 [V] built in the heap of the owner (0x4909c0)
    uint8_t              pad_08[8];
    Unk_Vec4             field_10;    // +0x10 [V] cover normal at the start [I]
    Unk_Vec4             field_20;    // +0x20 [V] cover normal at the end [I]
    const Unk_CoverEdge* m_pEdge0;    // +0x30 [V]
    const Unk_CoverEdge* m_pEdge1;    // +0x38 [V]

    Unk_SplineLocator sub_0491890(const Unk_Vec4& p) const;                 // GetLocatorClosestToPoint [N assert]
    Unk_SplineLocator sub_0491d80(const Unk_SplineLocator& loc, float dist, float* pRemaining) const;
    float             sub_0492480(float tt) const;                          // tt -> arc length [I]
    float             sub_04924e0(float arc) const;                         // arc length -> tt [I]
    Unk_Vec4          GetRotation(float tt) const;                          // 0x492550 [N assert]
    void              sub_0492230(int64_t delta, uintptr_t lo, uintptr_t hi);   // relocate
};

// The spline chain object (class name UNRESOLVED; size >= 0x75 [V]).  The heap at +0x00 holds
// 0x10 blocks of 0x378 bytes in which the splines are built [V 0x490070, 0x4909c0].
struct Unk_CoverEdgeSpline
{
    FixedSizeHeap                   m_heap;               // +0x00 [V]
    Unk_CoverList<Unk_CoverWrapper> m_coverWrapperList;   // +0x50 [N] capacity 0x10
    Unk_CoverList<Unk_CoverEdge>    m_edges;              // +0x60 [V] capacity 8 [I name]
    int32_t                         field_70;             // +0x70 [V] index of the start edge in m_edges [I]
    bool                            field_74;             // +0x74 [V] the chain closes on itself [I]

    Unk_CoverEdgeSpline();                                                     // 0x490070
    void  sub_04900f0(NdLocatableObject* pObj, const Unk_CoverEdge& start);    // build [I]
    void  sub_0490370();                                                       // clear
    static bool sub_0490390(NdLocatableObject* pObj, Unk_CoverList<Unk_CoverEdge>* pList, bool forward,
                            bool debug);                                       // extend a chain [I]
    void  sub_04909c0();                                                       // CreateSplinesFromCovers [N] (not reconstructed)
    bool  sub_04914b0(const Unk_CoverRef& ref) const;                          // chain contains the cover
    float sub_0491530() const;                                                 // summed edge lengths
    void  sub_0491640();                                                       // empty
    Unk_SplineLocator sub_0491650(const Unk_Vec4& p, Unk_CoverPairFilter* pFilter) const;
    Unk_SplineLocator MoveLocatorOnSpline(const Unk_SplineLocator& splineLocator, float dist,
                                          Unk_CoverEdgeFilter* pFilter) const;  // 0x491b20 [N]
    void  sub_0492100(const Unk_SplineLocator& loc, const Unk_CoverEdge** ppEdge0,
                      const Unk_CoverEdge** ppEdge1) const;
    void  sub_0492140(int64_t delta, uintptr_t lo, uintptr_t hi);              // relocate
    float sub_0492290(const Unk_SplineLocator& a, const Unk_SplineLocator& b) const;   // arc distance [I]
};

// ---------------------------------------------------------------------------
// cover/cover-environment.cpp (TU 600).  Only the small functions are reconstructed; the owner
// object and the list type are known from the offsets those touch.  Names are placeholders.
// ---------------------------------------------------------------------------
class NdGameObject;           // unk/game-object.h

// Object whose +0xa20.. block the cover-environment functions use (UNRESOLVED: which class;
// 0x607160 compares it with GetPlayer).  Only the relocated pointers are declared. [V 0x606d60]
struct Unk_CoverEnvOwner
{
    uint8_t pad_000[0xa28];
    void*   field_a28;   // +0xa28 [V] relocated
    uint8_t pad_a30[8];
    void*   field_a38;   // +0xa38 [V] relocated
    uint8_t pad_a40[8];
    void*   field_a48;   // +0xa48 [V] relocated
};

// List of up to 16 pointers with inline storage ('linkedCovers' of GatherLinkedCovers [N]
// assert '!linkedCovers.IsEmpty()' 0x607c60; element size 8 [V 0x607fe4]).
struct Unk_CoverPtrList16
{
    const void*                m_buffer[16];   // +0x00 [V] storage
    Unk_CoverList<const void*> m_list;         // +0x80 [V] size, capacity 0x10, data -> m_buffer

    void sub_0608010();                                            // 0x608010 initialise [I]
    void sub_0608290(int64_t delta, uintptr_t lo, uintptr_t hi);   // 0x608290 relocate
};

void sub_0606d60(Unk_CoverEnvOwner* self, int64_t delta, uintptr_t lo, uintptr_t hi);   // relocate
void sub_0606dd0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* p);   // not reconstructed
void sub_0606ff0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* p);   // not reconstructed
void sub_06078a0();                                                        // empty
void sub_06078b0(Unk_CoverEnvOwner* self, Unk_ProcessHandle h, void* p);
// Callers 0x93000, 0x43ac80, 0x4ff800, 0x536b20: pC +0xc4 must be >= 2 [V]; type UNRESOLVED.
bool sub_06078f0(Unk_ProcessHandle h, NdGameObject* pObj, const void* pC);
bool sub_0608640(Unk_ProcessHandle h, NdGameObject* pObj);

#endif // UNK_GAME_COVER_H
