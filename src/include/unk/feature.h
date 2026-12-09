// unk/feature.h: gamelib/feature (cedgedb.cpp TU 709, feature-db-ref.cpp TU 713).
//
// NOT an original header.  Provisional declarations for the feature (climbing edge / corner)
// database and the references into it.  Owner: o55-gspl-1.
// Evidence tags: [V] offset read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_FEATURE_H
#define UNK_FEATURE_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // RigidBody, RigidBodyHandle, Locator

class Process;

// 12-byte local-space vector as stored in the edge records.  [V]
struct Unk_FeatureFloat3
{
    float x, y, z;
};

// Feature edge record, 0x40 bytes (stride of the clear loop in 0x6ed440).  [V]
struct Unk_FeatureEdge
{
    Unk_FeatureFloat3 m_vert0;        // +0x00 [V][N 'GetVert0'] point, edge-local space
    Unk_FeatureFloat3 m_vert1;        // +0x0c [V][N 'GetVert1']
    Unk_FeatureFloat3 m_topNormal;    // +0x18 [V][N 'GetTopNormal'] direction (rotated, not translated)
    Unk_FeatureFloat3 m_wallNormal;   // +0x24 [V][N 'GetWallNormal']
    uint32_t          m_flags;        // +0x30 [V] GetFlags = m_flags | field_3c; bit 0x200 cleared by 0x6ed440
    uint8_t           pad_34[8];
    uint16_t          field_3c;       // +0x3c [V] second flag word (bit 0x200 cleared by 0x6ed440)
    uint8_t           pad_3e[2];
};

// Feature corner record, 0x28 bytes (stride in 0x6ed440).  [V]
struct Unk_FeatureCorner
{
    uint8_t pad_00[0x24];
    uint8_t field_24;                 // +0x24 [V] bit 7 cleared by 0x6ed440 [I role]
    uint8_t pad_25[3];
};

// Edge database (cedgedb.cpp).  Only the fields 0x6ed440 touches.  [V]
struct Unk_FeatureDb
{
    Unk_FeatureEdge*   m_pEdges;      // +0x00
    uint32_t           m_numEdges;    // +0x08
    uint8_t            pad_0c[0x14];
    Unk_FeatureCorner* m_pCorners;    // +0x20
    uint32_t           m_numCorners;  // +0x28
};

// cedgedb.cpp (TU 709): world locator of the body an edge is attached to (game locator of the
// owning object when the body is of kind 1, else the body's own locator).  [V 0x6e2ec0]
Locator sub_06e2ec0(const RigidBody* pBody);

// Reference to one edge: m_pSrcEdge [N assert 'm_pSrcEdge != NULL'] plus the handle of the body
// it moves with.  At least 0x18 bytes.  Class name UNRESOLVED (placeholder).
struct Unk_FeatureEdgeRef
{
    const Unk_FeatureEdge* m_pSrcEdge;   // +0x00 [V][N]
    RigidBodyHandle        m_handle;     // +0x08 [V] (pointer +0x08, id +0x10)

    Unk_FeatureEdgeRef(const RigidBody* pBody, const Unk_FeatureEdge* pEdge);   // 0x6eba20

    Unk_Vec4 GetVert0() const;                                 // 0x6eb0b0 [N]
    Unk_Vec4 GetVert1() const;                                 // 0x6eb1e0 [N]
    Unk_Vec4 sub_06eb310() const;                              // GetVert1() - GetVert0() [I]
    Unk_Vec4 sub_06eb560() const;                              // edge midpoint [I]
    Unk_Vec4 GetTopNormal() const;                             // 0x6eb6c0 [N]
    Unk_Vec4 GetWallNormal(const Unk_Vec4& up) const;          // 0x6eb7f0 [N] projected off `up`, normalised
    uint32_t GetFlags() const;                                 // 0x6eb9c0 [N]
    Unk_Vec4 sub_06eba50() const;                              // -(z axis of sub_06ebae0) [I]
    Unk_Vec4 sub_06ebae0() const;                              // grab quaternion [I]
    Unk_Vec4 sub_06ebf20() const;                              // -(z axis of GetGrabQuaternionSpiderMode) [I]
    Unk_Vec4 GetGrabQuaternionSpiderMode() const;              // 0x6ebfb0 [N]
    Unk_Vec4 sub_06ec2c0() const;                              // quaternion, flag 0x20 picks the up vector [I]
    Unk_Vec4 sub_06ec670() const;                              // quaternion from wall and top normals [I]
    Unk_Vec4 sub_06ec9c0() const;                              // same code as sub_06ec2c0
    Process* sub_06ecd70() const;                              // process owning the body [I]
    bool     sub_06ecd90(const Unk_Vec4& dir, const Unk_Vec4& minDot) const;
    bool     sub_06ecf50() const;
};

// Edge reference with a cached point; 0x6ed0d0 / 0x6ed370.  Class name UNRESOLVED.
struct Unk_FeatureEdgePoint
{
    RigidBodyHandle        m_handle;   // +0x00 [V]
    Unk_Vec4               m_point;    // +0x10 [V] written by 0x6ed370
    const Unk_FeatureEdge* m_pEdge;    // +0x20 [V]

    Unk_Vec4 sub_06ed0d0(Unk_Vec4 p) const;   // closest point of the edge to p, parameter from x/z [I]
    void     sub_06ed370(const Unk_Vec4& p);  // m_point = sub_06ed0d0(p)
};

// Feature reference with a source kind; only GetGameObject is in this TU.  Class name UNRESOLVED.
struct Unk_FeatureDbRef
{
    uint8_t         pad_00[0x58];
    RigidBodyHandle m_handle;          // +0x58 [V]
    uint8_t         pad_68[0x10];
    int32_t         m_source;          // +0x78 [V][N 'm_source != kUninitialized'] kUninitialized == 2 [V]

    Process* GetGameObject() const;    // 0x6ed040 [N]
};

// Collision-filter style record, 0x28 bytes (three initialisers).  Roles UNRESOLVED.
struct Unk_FeatureFilter
{
    uint64_t m_mask;      // +0x00 [V] 0x1000fa / 0x1000da / 0x10001a / 0xc0
    uint64_t field_08;    // +0x08 [V] 0
    uint64_t field_10;    // +0x10 [V] source +0x78 or 0
    uint32_t field_18;    // +0x18 [V] source +0x8c or 0
    uint32_t pad_1c;
    uint64_t field_20;    // +0x20 [V] 0
};
Unk_FeatureFilter* sub_06ecf90(Unk_FeatureFilter* self, const void* pSrc);   // [V] returns self
Unk_FeatureFilter* sub_06ecfe0(Unk_FeatureFilter* self);
Unk_FeatureFilter* sub_06ed010(Unk_FeatureFilter* self);

Process* sub_06ed0b0(const RigidBodyHandle& handle);   // process owning the handle's body, or NULL

// Registry of edge databases whose transient flags 0x6ed440 clears (no capacity check). [V]
extern void*   g_1620260[100];   // INFERRED capacity: the count follows at +0x320
extern int32_t g_1620580;
void sub_06ed3b0(void* pDb);     // add once
void sub_06ed3f0(void* pDb);     // remove (swap with last)
void sub_06ed440();              // clear edge bit 0x200 / corner bit 0x80 of all, empty the list

#endif // UNK_FEATURE_H
