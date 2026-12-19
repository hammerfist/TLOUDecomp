// unk/feature.h: gamelib/feature (cedgedb.cpp TU 709, feature-db-ref.cpp TU 713).
//
// NOT an original header.  Provisional declarations for the feature (climbing edge / corner)
// database and the references into it.  Owner: o55-gspl-1.
// Evidence tags: [V] offset read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_FEATURE_H
#define UNK_FEATURE_H

#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/simd-vec.h"
#include "unk/bound-frame.h"   // RigidBody, RigidBodyHandle, Locator
#include "unk/mat33.h"         // Unk_Mat34, Unk_Vec3

class Process;

// 12-byte local-space vector as stored in the edge records.  [V]  Same type as the vectors the
// 3x4 transforms of TU 1488 take and return (feature-db.cpp passes the fields to them directly).
typedef Unk_Vec3 Unk_FeatureFloat3;

// Feature edge record, 0x40 bytes (stride of the clear loop in 0x6ed440).  [V]
struct Unk_FeatureEdge
{
    Unk_FeatureFloat3 m_vert0;        // +0x00 [V][N 'GetVert0'] point, edge-local space
    Unk_FeatureFloat3 m_vert1;        // +0x0c [V][N 'GetVert1']
    Unk_FeatureFloat3 m_topNormal;    // +0x18 [V][N 'GetTopNormal'] direction (rotated, not translated)
    Unk_FeatureFloat3 m_wallNormal;   // +0x24 [V][N 'GetWallNormal']
    uint32_t          m_flags;        // +0x30 [V] GetFlags = m_flags | field_3c; bit 0x200 cleared by 0x6ed440
    uint8_t           pad_34[4];
    uint16_t          field_38;       // +0x38 [V 0x6e7ab0] edge index, 0xffff none; that edge's field_3a [I link]
    uint16_t          field_3a;       // +0x3a [V 0x6e7ae5] edge index, 0xffff none; that edge's field_38 [I link]
    uint16_t          field_3c;       // +0x3c [V] second flag word (bit 0x200 cleared by 0x6ed440)
    uint16_t          field_3e;       // +0x3e [V] 0 in 0x6e7790; links equal to it are kept by 0x6e78b0
};

// Feature corner record, 0x38 bytes: the array at FeatureDb +0x10 ('m_cornerArray' [N assert
// of GetCorner 0x6ea840], stride 0x38 [V]).  Two points and two directions like an edge.
// o55-gfeat-1 (feature-db.cpp): the 0x28-byte records at +0x20 were first named "corner"; the
// GetCorner assert shows the corners are the +0x10 array, so that type is now Unk_FeatureCover.
struct Unk_FeatureCorner
{
    Unk_FeatureFloat3 m_vert0;        // +0x00 [V] point (translated by 0x6e7720 / 0x6ea650)
    Unk_FeatureFloat3 m_vert1;        // +0x0c [V] point; must be >= 0.4 above m_vert0 for 0x6e75c0
    Unk_FeatureFloat3 m_dir18;        // +0x18 [V] direction (rotated only); |y| <= 0.5 for 0x6e75c0
    Unk_FeatureFloat3 m_dir24;        // +0x24 [V] direction (rotated only)
    uint16_t          m_flags;        // +0x30 [V] bit 0: hand placed (level.cpp 0x7995d0) [I]
    uint16_t          field_32;       // +0x32 [V] copied by 0x6e74c0
    uint8_t           pad_34[4];
};

// Cover record: the third array of the database (FeatureDb +0x20), 0x28 bytes (stride in 0x6ed440,
// 0x6ea650) [V].  Role [I] from cedgedb.cpp: the region search over this array (0x6e8940) is
// used by 0x6e4580, called by the '...-covers-in-region' script natives, and 0x6e3350 (which
// gathers these records) prints 'ERROR: Too many covers!'.
struct Unk_FeatureCover
{
    Unk_FeatureFloat3 m_vert0;        // +0x00 [V] point
    Unk_FeatureFloat3 m_vert1;        // +0x0c [V] point
    Unk_FeatureFloat3 m_dir18;        // +0x18 [V] direction (rotated only); . up > 0.7 in 0x6ea0a0
    uint8_t           field_24;       // +0x24 [V] bit 7 cleared by 0x6ed440; set: skipped by 0x6ea0a0
    uint8_t           pad_25[3];
};

// Bounding-sphere tree over one record array ('.\ndlib/util/stacktree.h' asserts [N]).  Node
// layout [V 0x6e7f30, 0x6e8810]; the three trees of a database instantiate it for their record
// type (identical code at three addresses each).
template <class T>
struct Unk_FeatureTreeNode
{
    Unk_Vec4              m_sphere;        // +0x00 [V] centre xyz, radius w
    Unk_FeatureTreeNode** m_ppChildren;    // +0x10 [V]
    uint16_t              m_numChildren;   // +0x18 [V] 0: leaf
    int16_t               m_index;         // +0x1a [V] leaf: record index (sign-extended)

    void Transform(const Unk_Mat44& m);    // 0x6e7f30 / 0x6e7fc0 / 0x6e8050, feature-db.cpp
};

// Depth-first iterator ('m_stackIdx < 16', 'NextNode' [N], stacktree.h line 0x4d).  0x110 bytes
// on the stack of every query [V 0x6e8147..0x6e8188].
template <class T>
struct Unk_FeatureStackTreeIter
{
    typedef Unk_FeatureTreeNode<T> Node;

    Node*   m_pRoot;           // +0x00 [V]
    int32_t m_stackIdx;        // +0x08 [N]
    Node*   m_stack[16];       // +0x10 [V]
    int32_t m_childIdx[16];    // +0x90 [V] -1: no child visited yet
    int32_t m_userData[16];    // +0xd0 [V] caller value saved per level, restored on the way up

    Unk_FeatureStackTreeIter(Node* pRoot, int32_t userData)
    {
        m_pRoot = pRoot;
        m_stackIdx = 0;
        m_stack[0] = pRoot;
        m_childIdx[0] = -1;
        m_userData[0] = userData;
    }

    // Next node in depth-first order; skipChildren leaves the current node's subtree.  NULL at
    // the end.  0x6e8810 / 0x6e9040 / 0x6e9f70 (feature-db.cpp).
    Node* NextNode(bool skipChildren, int32_t* pUserData);
};

// Pointer list ('ListArray', corelib/containers/list-array.h [N]); same layout as level.cpp's
// local copy.  PushBack is inlined (assert line 0xc4).
template <class T>
struct Unk_FeatureList
{
    uint32_t m_size;        // +0x00 [N]
    uint32_t m_allocSize;   // +0x04 [N]
    T*       m_pData;       // +0x08

    void PushBack(const T& v)
    {
        RECON_ASSERTF(m_size < m_allocSize, "m_size < m_allocSize", ".\\corelib/containers/list-array.h",
                      "PushBack", 0xc4, "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", m_size,
                      m_allocSize);
        m_pData[m_size] = v;
        m_size++;
    }
};

class Level;
struct Unk_Region;

// Edge database (cedgedb.cpp / feature-db.cpp).  [V 0x6e78b0, 0x6ea650, 0x6ea840]
struct Unk_FeatureDb
{
    Unk_FeatureEdge*                     m_pEdges;       // +0x00
    uint32_t                             m_numEdges;     // +0x08
    uint8_t                              pad_0c[4];
    Unk_FeatureCorner*                   m_pCorners;     // +0x10 [N 'm_cornerArray']
    uint32_t                             m_numCorners;   // +0x18 [N 'm_cornerArray.size()']
    uint8_t                              pad_1c[4];
    Unk_FeatureCover*                    m_pCovers;       // +0x20
    uint32_t                             m_numCovers;     // +0x28
    uint8_t                              pad_2c[4];
    void*                                field_30;       // +0x30 [V] sub_06eaf00(field_30, m) when set
    Unk_FeatureTreeNode<Unk_FeatureEdge>*   m_pEdgeTree;    // +0x38 [V]
    Unk_FeatureTreeNode<Unk_FeatureCorner>* m_pCornerTree;  // +0x40 [V]
    Unk_FeatureTreeNode<Unk_FeatureCover>*  m_pCoverTree;   // +0x48 [V]
};

// ---- feature-db.cpp (TU 711); appended by o55-gfeat-1 ----
Unk_FeatureCorner  sub_06e74c0(const Unk_Mat34& m, const Unk_FeatureCorner& src);   // transformed copy [I]
void               sub_06e7550(Unk_FeatureCorner* self, const Unk_Mat34& m);         // transform in place [I]
bool               sub_06e75c0(const Unk_FeatureCorner* self, const Unk_Mat34& m);   // upright corner test [I]
void               sub_06e7720(Unk_FeatureEdge* self, const Unk_Mat34& m);           // transform in place [I]
Unk_FeatureEdge*   sub_06e7790(Unk_Vec3 vert0, Unk_Vec3 vert1, Unk_Vec3 topNormal, Unk_Vec3 wallNormal,
                               uint32_t flags);                                       // new edge
void               sub_06e7850(Unk_FeatureCover* self, const Unk_Mat34& m);          // transform in place [I]
void               sub_06e78b0(Unk_FeatureDb* pDb, Level* pLevel);   // move into level space, register
void               sub_06e80e0(Unk_FeatureDb* pDb, Level* pLevel);   // unregister (sub_0799580)
uint32_t           sub_06e80f0(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureEdge*>* pOut,
                               Unk_Region* pRegion, const Locator* pLoc);
uint32_t           sub_06e8940(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureCover*>* pOut,
                               Unk_Region* pRegion, const Locator* pLoc);
uint32_t           sub_06e9170(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureEdge*>* pOut,
                               const Unk_Vec4* pSphere, const Locator* pLoc, const Unk_Vec4* pUp,
                               const float* pMinDot);
// Capsule: start xyz + radius w, then the start-to-end vector.  [V 0x6e9b01]
struct Unk_FeatureCapsule
{
    Unk_Vec4 m_start;   // +0x00 w: radius
    Unk_Vec4 m_dir;     // +0x10
};
uint32_t           sub_06e9ae0(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureCorner*>* pOut,
                               const Unk_FeatureCapsule* pCapsule, const Unk_Mat34& m);
uint32_t           sub_06ea0a0(const Unk_FeatureDb* pDb, Unk_FeatureList<const Unk_FeatureCover*>* pOut,
                               const Unk_FeatureCapsule* pCapsule, const Locator* pLoc);
void               sub_06ea650(Unk_FeatureDb* pDb, const Unk_Mat34& m);
const Unk_FeatureCorner* GetCorner(const Unk_FeatureDb* pDb, int32_t iCorner);   // 0x6ea840 [N]

// Debug switch: print the edge count of 0x6e9170 (bss byte).  [V]
extern uint8_t g_1620230;

// TU 712 (no source path): one-byte ret, called with FeatureDb +0x30 and the matrix [V 0x6ea670].
void sub_06eaf00(void* p, const Unk_Mat34& m);

// TU 917 (no source path, 22 KB, not reconstructed): closest points of two segments.  Writes two
// floats at +0x00/+0x04 [V 0x8e1bab]; feature-db.cpp reads the distance at +0x08 [V 0x6e9cdb].
// Return value unused here [I float].
struct Unk_FeatureSeg { Unk_Vec3 m_p0, m_p1; };
struct Unk_SegSegResult
{
    float field_00;     // +0x00 [V]
    float field_04;     // +0x04 [V]
    float m_dist;       // +0x08 [V] compared with the capsule radius [I distance]
    float field_0c;
};
float sub_08dc430(Unk_SegSegResult* pOut, const Unk_FeatureSeg* pA, const Unk_FeatureSeg* pB);

// cedgedb.cpp (TU 709): world locator of the body an edge is attached to (game locator of the
// owning object when the body is of kind 1, else the body's own locator).  [V 0x6e2ec0]
Locator sub_06e2ec0(const RigidBody* pBody);

// Reference to one edge: m_pSrcEdge [N assert 'm_pSrcEdge != NULL'] plus the handle of the body
// it moves with.  At least 0x18 bytes.  Class name UNRESOLVED (placeholder).
struct Unk_FeatureEdgeRef
{
    const Unk_FeatureEdge* m_pSrcEdge;   // +0x00 [V][N]
    RigidBodyHandle        m_handle;     // +0x08 [V] (pointer +0x08, id +0x10)

    // 0x6eba20 sets both members and returns *this (mov rax, rbx), so it is a method and not a
    // constructor; the constructors are inline: they clear the handle, then call it [V 0x5a1927].
    Unk_FeatureEdgeRef& sub_06eba20(const RigidBody* pBody, const Unk_FeatureEdge* pEdge);
    Unk_FeatureEdgeRef() { sub_06eba20(NULL, NULL); }
    Unk_FeatureEdgeRef(const RigidBody* pBody, const Unk_FeatureEdge* pEdge) { sub_06eba20(pBody, pEdge); }
    // Copied member by member: 8 bytes, then the 16-byte handle [V 0x44cfd7..0x44cfec, 0x44d00f..0x44d029].
    Unk_FeatureEdgeRef(const Unk_FeatureEdgeRef& o) : m_pSrcEdge(o.m_pSrcEdge), m_handle(o.m_handle) {}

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
void sub_06ed440();              // clear edge bit 0x200 / cover bit 0x80 of all, empty the list

// ---- cedgedb.cpp (TU 709); appended by o55-gfeat-1 ----
// List of rigid-body handles used by the region / sphere queries ('m_maxSize' [N assert of
// CloneFrom]); 0x30 bytes [V nd-script-funcs.cpp stack use].  nd-script-funcs.cpp keeps a local
// copy of this layout (Unk_06e3960).
struct Unk_FeatureBodyList
{
    RigidBodyHandle* m_pHandles;   // +0x00 [V] new[m_maxSize], handles zeroed
    uint8_t          pad_08[8];
    Unk_Vec4         field_10;     // +0x10 [V] copied by CloneFrom
    int32_t          m_maxSize;    // +0x20 [N]
    int32_t          m_size;       // +0x24 [V] signed compare with m_maxSize in 0x6e4170
    uint8_t          field_28;     // +0x28 [V] cleared / copied by CloneFrom
    uint8_t          pad_29[7];

    void CloneFrom(const Unk_FeatureBodyList* pRhs);   // 0x6e41c0 [N]
};
void sub_06e3960(Unk_FeatureBodyList* self, int32_t maxSize);          // allocate the handles
void sub_06e4170(Unk_FeatureBodyList* self, const RigidBody* pBody);   // append a body's handle if room

// Edge hit (0x30 bytes, stride of the hit lists [V nd-script-funcs.cpp]): edge reference and the
// point of the edge nearest a query point.
struct Unk_FeatureEdgeHit
{
    Unk_FeatureEdgeRef m_ref;      // +0x00 [V] (GetVert0 / GetVert1 on it)
    uint8_t            pad_18[8];
    Unk_Vec4           m_point;    // +0x20 [V 0x6e333c]
};
void sub_06e3260(Unk_FeatureEdgeHit* self, const Unk_Vec4& p);   // m_point = nearest edge point, x/z parameter

Unk_Vec3 sub_06e2f10(const Unk_Vec3& a, const Unk_Vec3& b, const Unk_Vec3& p);   // nearest point, x/z parameter
void     sub_06e2e60();                                  // create the shared fixed rigid body once
extern void*   g_161f5c8;                                // that body (0x120 bytes, heap 0x39) [V]
extern uint8_t g_161f5d0;                                // created flag [V]
class Unk_CastJob;   // unk/ndphys.h
float    sub_06e5960(Unk_CastJob* job, int32_t i, float f);   // (hit ? fraction * 10 : 10) * f + 0.15

// Reference to one cover record (Unk_FeatureCover) with the handle of the body it moves with, as
// read by npc-follow.cpp 0xe2590 (world normal of the cover; 13 callers, most in player/).
// Appended by o55-gagt-3.  Layout of +0x10..+0x1f UNRESOLVED.  Class name UNRESOLVED.
struct Unk_FeatureCoverRef
{
    RigidBodyHandle         m_hBody;    // +0x00 [V] ToBody 0xe25a4
    uint8_t                 pad_10[0x10];
    const Unk_FeatureCover* m_pCover;   // +0x20 [V]
};

// ---- Appended by opus-night for TU 710 (tu_0710.cpp) ----
// FeatureDbManager ['FeatureDbManager::LoginFeatureDb()' N 0x110c3f8]: 128 slots, a list of the
// slots in use and its count.  The instance is g_161f5d8 (declared as uint8_t[] in ndphys.h and
// level.cpp).  [V 0x6e7300..0x6e74bf]
struct Unk_FeatureDbSlot
{
    Level*         m_pLevel;   // +0x00 [V] when set, sub_06e72c0 returns the db only if its byte +2 has bit 0x10
    Unk_FeatureDb* m_pDb;      // +0x08 [V] NULL = free
};
struct Unk_FeatureDbMgr
{
    Unk_FeatureDbSlot  m_slots[128];    // +0x000 [V]
    Unk_FeatureDbSlot* m_pActive[128];  // +0x800 [V] dense, unordered (removal swaps the last in)
    int32_t            m_numActive;     // +0xc00 [V]
};
void               sub_06e72a0(Unk_FeatureDbMgr* pMgr);                        // clears the slots (not the count)
Unk_FeatureDb*     sub_06e72c0(const Unk_FeatureDbMgr* pMgr, int32_t i);       // i-th active db, or NULL (level bit)
int                sub_06e72e0(const Unk_FeatureDbMgr* pMgr, int32_t i);       // returns 0
Unk_FeatureDbSlot* sub_06e72f0(Unk_FeatureDbSlot* pSlot);                      // clears a slot
void               sub_06e7300(Unk_FeatureDbMgr* pMgr, Level* pLevel, Unk_FeatureDb* pDb);   // LoginFeatureDb [N]
Unk_FeatureDbSlot* sub_06e7380(Unk_FeatureDbMgr* pMgr);                        // allocate a slot
void               sub_06e7460(Unk_FeatureDbMgr* pMgr, Unk_FeatureDb* pDb);    // remove without unregister
// sub_06e73d0 (logout: unregister, then remove) is declared in ndphys.h as (void*, void*).

#endif // UNK_FEATURE_H
