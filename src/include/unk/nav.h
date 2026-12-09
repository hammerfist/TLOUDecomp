// Nav mesh types shared by the reconstructed shared/src/gamelib/gameplay/nav TUs
// (nav-mesh-handle.cpp TU 897, nav-mesh.cpp TU 884).  Provisional: offsets [V], roles [I]
// unless noted.  Type names are placeholders except where noted.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/bound-frame.h"   // Locator

// 8-byte nav id. [V layout, roles I]
struct Unk_NavId
{
    uint16_t m_index;      // +0 manager slot (low 16 bits are the slot index)
    uint16_t m_unique;     // +2 INFERRED: generation / uniqueness half of the mesh id
    uint32_t m_iPoly;      // +4 poly index (0 in a mesh's own id)
};

// Mesh handle: the mesh id. [V]
struct Unk_NavMeshHandle
{
    Unk_NavId m_id;
};

struct Unk_NavPoly;

// Poly handle: the mesh id with the poly index in the high half.  Name NavPolyHandle from
// an assert function name [string-evidence].
struct NavPolyHandle
{
    Unk_NavId m_id;

    NavPolyHandle(const Unk_NavPoly* pPoly);          // 0x899110
};
Unk_NavPoly* sub_08991d0(const NavPolyHandle* self);  // handle -> poly or NULL

// Action pack (action-pack.cpp), partial.  Registered action packs of a poly form a list
// through m_pNextRegistered ('pActionPack->GetRegisteredNavPoly()' assert text).
class Unk_ActionPack
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48();
    virtual void vf_50();                         // +0x50 INFERRED: unregister from its poly

    uint8_t         pad_08[0x88];
    NavPolyHandle   m_hRegisteredPoly;            // +0x90
    Unk_ActionPack* m_pNextRegistered;            // +0x98
};
bool sub_08789b0(const Unk_ActionPack* pAp);      // IsCorrupted ('!pAp->IsCorrupted()')

// Nav poly (0x80 bytes). [V offsets]  Name NavPoly from assert text 'NavPoly::kNoAdjacent'.
struct Unk_NavPoly
{
    uint32_t        m_iPoly;            // +0x00 own index in the mesh
    uint8_t         pad_04[0x08];
    uint32_t        m_adjacent[0x11];   // +0x0c adjacent poly ids (count +0x60) [I size]
    Unk_ActionPack* m_pRegisteredAps;   // +0x50 registered action packs
    Unk_NavId       m_meshId;           // +0x58 owning mesh id
    uint8_t         m_numAdjacent;      // +0x60
    uint8_t         pad_61[0x1f];
};

// Nav mesh (partial). [V offsets]
struct Unk_NavMesh
{
    uint8_t      pad_00[0x38];
    Unk_NavId    m_id;          // +0x38
    const char*  m_name;        // +0x40 [V] printed as the mesh name (nav-blocker-mgr.cpp)
    Unk_NavPoly* m_pPolys;      // +0x48 polys, 0x80 bytes each
    uint8_t      pad_50[0x2c];
    uint16_t     m_numPolys;    // +0x7c
    uint8_t      pad_7e[2];
    Locator      m_locator;     // +0x80 INFERRED role
};

// nav-mesh-handle.cpp (TU 897).
void         sub_08990b0(Unk_NavMeshHandle* self, const Unk_NavMesh* pMesh);   // handle from a mesh (NULL: null id)
Unk_NavMesh* sub_08990d0(const Unk_NavMeshHandle* self);                       // handle -> mesh or NULL

struct Unk_NavMeshMgr;
extern Unk_NavMeshMgr* g_1520860;                                     // nav-mesh manager
Unk_NavMesh* sub_089a560(Unk_NavMeshMgr* pMgr, Unk_NavId id);         // id -> mesh or NULL
bool         sub_089b200(Unk_NavMeshMgr* pMgr, Unk_NavId id);         // id still valid
void         sub_089a330(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh);   // INFERRED: mesh moved

// ---------------------------------------------------------------------------
// NavMap (nav-map.cpp TU 887, nav-map-core.cpp TU 909).  Appended by o55-nav-2.
// Name NavMap from the assert text '!"NavMap::ClipPointLs(): impossible outcode"'
// [string-evidence].  A square local grid of 169 x 169 cells (the 169.0f clip bound in
// ClipPointLs); local space = (world - m_origin) * m_invCellSize.  Size 0x3a00 (memset in
// the constructor 0x886b80).  Offsets [V], roles [I].
// ---------------------------------------------------------------------------
struct Unk_JobHandle;      // unk/startup.h (job counter)
struct Unk_NavMapJob;

struct NavMap
{
    NavMap();                                                   // 0x886b80

    void sub_0886c00();                                         // INFERRED: wait for the job (destructor body)
    void sub_0886c30();                                         // same code as sub_0886c00
    void sub_0886c60();                                         // same code as sub_0886c00
    void BeginBuildAndPathFind(Unk_NavMapJob* pJob);            // 0x886d20
    void sub_0886e10(struct Unk_NavMapPath* pOut);              // INFERRED: wait, then copy the result path
    void sub_0886ec0(Unk_Vec4& a, Unk_Vec4& b) const;           // INFERRED: clip a local-space segment to the grid
    void ClipPointLs(Unk_Vec4& p) const;                        // 0x887490 [string-evidence]
    void sub_08875c0(Unk_Vec4& a, Unk_Vec4& b) const;           // INFERRED: clip a world-space segment
    void sub_0887650(Unk_Vec4& p) const;                        // INFERRED: clip a world-space point

    // nav-map-core.cpp (TU 909)
    void sub_08ab6c0(float size);                               // sets m_cellSize = 2*size/const, m_invCellSize
    void sub_08ab6f0(const Unk_Vec4& center);                   // sets m_origin (snapped)
    void sub_08ab780();                                         // UNRESOLVED
    void sub_08b0390(Unk_NavMapJob* pJob);                      // job body (build + path find)

    uint8_t        pad_0000[0x3880];
    Unk_Vec4       m_origin;           // +0x3880 [V] grid corner in world space
    float          m_cellSize;         // +0x3890 [V]
    float          m_invCellSize;      // +0x3894 [V]
    int32_t        m_dirOffsets[4];    // +0x3898 [V] {1, 170, -1, -170}: cell index steps [I]
    uint8_t        pad_38a8[0x38];
    Unk_Vec4       m_path[16];         // +0x38e0 [V] result path points [I]; count +0x39e4
    int32_t        field_39e0;         // +0x39e0 [V] copied to the path result +0x410
    int32_t        m_numPath;          // +0x39e4 [V]
    uint8_t        pad_39e8[4];
    uint32_t       field_39ec;         // +0x39ec [V] 0x1c390 in the constructor
    uint8_t        pad_39f0;
    uint8_t        field_39f1;         // +0x39f1 [V] copied to the path result +0x415
    uint8_t        field_39f2;         // +0x39f2 [V] 10 in the constructor
    uint8_t        pad_39f3[5];
    Unk_JobHandle* m_pCounter;         // +0x39f8 [V] job counter ('!m_pCounter')
};

// Job parameter block handed to BuildAndPathfindJob (only the fields used in TU 887).
struct Unk_NavMapJob
{
    uint8_t  pad_000[0xc70];
    NavMap*  m_pMap;            // +0xc70 [V]
    void*    m_pScratch;        // +0xc78 [V] 0x39f80-byte stack buffer of the job
    void*    m_pBlockerBuffer;  // +0xc80 [V] copy of the nav-blocker manager's first qword
    uint8_t  field_c88;         // +0xc88 [V] cleared by BeginBuildAndPathFind
};

// Result path copied out by NavMap::sub_0886e10 (0x416+ bytes).
struct Unk_NavMapPath
{
    int32_t  m_count;           // +0x000 [V] at most 64
    uint8_t  pad_004[0xc];
    Unk_Vec4 m_points[64];      // +0x010 [V]
    int32_t  field_410;         // +0x410 [V]
    bool     field_414;         // +0x414 [V] more than one point
    uint8_t  field_415;         // +0x415 [V]
};

// NavBlockerMgr object (nav-blocker-mgr.cpp TU 888); only its first qword (the buffer
// pointer) is read here.
extern void* g_167b450;

void BuildAndPathfindJob(uint64_t arg);                         // 0x886ce0 job entry

// ---------------------------------------------------------------------------
// Path-find job parameters and results (nav-path-find-job.cpp TU 898; the searches
// themselves are in nav-path-find.cpp TU 889).  Appended by o55-nav-2.  Offsets [V] from
// the field-by-field copies in BeginStaticPathFind / BeginMultiplePathFind /
// BeginFindReachableNavPolys and from the inlined constructors; roles [I].  A run of
// uint32_t marks a block the image copies as one memcpy (member types inside UNRESOLVED).
// ---------------------------------------------------------------------------

// Common part of the static and multiple path-find parameters (0x290 bytes).
struct Unk_PathFindParams
{
    uint32_t  field_000;           // +0x000 (0x004..0x00f padding, not copied)
    Unk_Vec4  field_010[3];        // +0x010
    Unk_NavId field_040[2];        // +0x040 null poly handles in the constructor
    Unk_Vec4  field_050[10];       // +0x050
    uint32_t  field_0f0[0x31];     // +0x0f0 .. +0x1b4
    Unk_Vec4  field_1c0;           // +0x1c0
    uint32_t  field_1d0[9];        // +0x1d0
    int32_t   field_1f4;           // +0x1f4 -1 in the constructor
    Unk_Vec4  field_200[2];        // +0x200
    uint32_t  field_220[0x11];     // +0x220 .. +0x264
    alignas(16) uint32_t field_270;  // +0x270 UNRESOLVED: why 16-aligned (copied on its own)
    uint32_t  field_274[6];        // +0x274 .. +0x28c
};

// Static path find (0x2b0 bytes).
struct Unk_StaticPathFindParams : Unk_PathFindParams
{
    Unk_Vec4  field_290;           // +0x290
    Unk_NavId field_2a0[2];        // +0x2a0 null poly handles in the constructor
};

// Multiple path find (0x8a0 bytes with the job's result pointer).  Constructed out of line
// by sub_06dd0e0 (ailib post-pathfinder.cpp, TU 701).
struct Unk_MultiPathFindParams : Unk_PathFindParams
{
    Unk_Vec4  field_290[48];       // +0x290 .. +0x590
    uint8_t   field_590[0x305];    // +0x590 starts with null poly handles (sub_06dd0e0)
};
void sub_06dd0e0(Unk_MultiPathFindParams* self);   // 0x6dd0e0 constructor (TU 701)

// One path result (0x470 bytes).
struct Unk_PathFindResults
{
    uint8_t        pad_000[0x410];
    int32_t        field_410;      // +0x410 -1 when constructed
    uint8_t        pad_414[4];
    Unk_JobHandle* m_pCounter;     // +0x418 job counter
    uint8_t        pad_420;
    uint8_t        field_421;      // +0x421
    uint8_t        pad_422;
    uint16_t       field_423;      // +0x423 (unaligned)
    uint8_t        field_425;      // +0x425
    uint8_t        pad_426[0x1e];
    float          field_444;      // +0x444 FLT_MAX when constructed
    uint8_t        pad_448[0x28];
} __attribute__((packed, aligned(16)));

// Results of BeginMultiplePathFind (0xd510 bytes).
struct Unk_MultiPathFindResults
{
    Unk_PathFindResults m_results[48];   // +0x0000
    uint8_t             pad_d500[8];
    Unk_JobHandle*      m_pCounter;      // +0xd508 job counter
};

// Reachable-poly search parameters (0x50 bytes).
struct Unk_ReachablePolysParams
{
    Unk_Vec4  field_00;            // +0x00
    uint32_t  field_10[4];         // +0x10
    Unk_NavId field_20[2];         // +0x20 null poly handles in the constructor
    uint32_t  field_30;            // +0x30
    uint32_t  field_34[4];         // +0x34
    uint32_t  field_44;            // +0x44 0xffbbbbbb in the constructor (a colour [I])
};

// Reachable-poly results (0x6020 bytes).
struct Unk_ReachablePolysResults
{
    uint8_t        pad_0000[8];
    Unk_NavId      m_polys[0x400];   // +0x0008 null-constructed, then the whole block is cleared
    uint8_t        pad_2008[0x4010];
    Unk_JobHandle* m_pCounter;       // +0x6018 job counter
};

// nav-path-find.cpp (TU 889)
void sub_088a8a0(const Unk_StaticPathFindParams* pParams, Unk_PathFindResults* pResults);       // static search
void FindMultiplePaths(const Unk_MultiPathFindParams* pParams, Unk_MultiPathFindResults* pResults); // 0x88c990
void sub_088ce50(const Unk_ReachablePolysParams* pParams, Unk_ReachablePolysResults* pResults); // reachable search

// nav-path-find-job.cpp (TU 898)
Unk_ReachablePolysResults* BeginFindReachableNavPolys(const Unk_ReachablePolysParams& params, const char* file,
                                                      uint32_t line, const char* func,
                                                      Unk_ReachablePolysResults* pResults);    // 0x899230
Unk_PathFindResults* BeginStaticPathFind(const Unk_StaticPathFindParams& params, const char* file,
                                         uint32_t line, const char* func, uint32_t priority);  // 0x899450
Unk_MultiPathFindResults* BeginMultiplePathFind(const Unk_MultiPathFindParams& params, const char* file,
                                                uint32_t line, const char* func, uint32_t priority); // 0x8998a0

// ---------------------------------------------------------------------------
// Path waypoints (path-waypoints.cpp TU 894; inline accessors from path-waypoints.h).
// Appended by o55-nav-2.  A fixed array of at most kMaxCount points (assert text
// 'm_count >= 0 && m_count <= kMaxCount', 'count <= kMaxCount').  0x410 bytes. [V]
// ---------------------------------------------------------------------------
struct Unk_PathWaypoints
{
    enum { kMaxCount = 64 };

    void     sub_0897210(const Unk_Vec4& p);                         // INFERRED: set the last waypoint
    void     sub_08972e0(uint32_t index, const Unk_Vec4& p);         // INFERRED: set waypoint `index` (if in range)
    float    sub_0897370(float maxDist, float minDist) const;       // INFERRED: min XZ turn cosine in a distance window
    float    sub_08975f0() const;                                   // INFERRED: path length
    float    sub_08976f0() const;                                   // INFERRED: path length in XZ
    int32_t  sub_08977f0(const Unk_Vec4& center, Unk_Vec4* pOut, float radius) const; // INFERRED: XZ circle crossing
    void     sub_0897af0(const Unk_PathWaypoints* pSrc);            // INFERRED: copy (count 0 when NULL)
    Unk_Vec4 sub_0897b70(float dist) const;                         // INFERRED: point at a distance along the path
    float    sub_0897cd0(const Unk_Vec4& p) const;                  // INFERRED: distance along the path up to p
    Unk_Vec4 sub_0897ef0(const Unk_Vec4& p, float* pDist, int32_t* pIndex) const;  // INFERRED: closest point
    Unk_Vec4 sub_0898160(const Unk_Vec4& p, float* pDist, int32_t* pIndex) const;  // INFERRED: closest point in XZ
    void     Validate() const;                                      // 0x8983e0 [string-evidence]

    int32_t  m_count;               // +0x000 [V] ('m_count')
    Unk_Vec4 m_points[kMaxCount];   // +0x010 [V]
};

// ---------------------------------------------------------------------------
// Nav path nodes and links (nav-path-node-mgr.cpp TU 908).  Appended by o55-nav-2.
// Messages 'NavPathNode limit exceeded!' / 'NavPathLink limit exceeded!' name the two
// pools; the type names here stay placeholders.  Offsets [V], roles [I].
// ---------------------------------------------------------------------------
struct Unk_NavPathNode                 // 0x30 bytes
{
    void sub_08aa720(const void* pOwner, const Unk_Vec4& pos, const Unk_NavMesh* pMesh,
                     uint8_t a4, uint8_t a5, float size, uint32_t a7);   // INFERRED: init as a type-2 node
    void sub_08aa800(const Unk_NavPoly* pPoly, const Unk_Vec4& pos);      // INFERRED: init as a poly node

    Unk_Vec4          m_pos;           // +0x00 [V]
    uint16_t          m_halfSize;      // +0x10 [V] half-float of an init argument
    uint16_t          m_index;         // +0x12 [V] own index (set by Init)
    uint16_t          m_firstLink;     // +0x14 [V] head of the link list (0: none)
    uint8_t           pad_16[2];
    Unk_NavMeshHandle m_hMesh;         // +0x18 [V] null-constructed
    uint32_t          field_20;        // +0x20 [V] -1 constructed; owner id (sub_0898520)
    uint32_t          field_24;        // +0x24 [V]
    uint32_t          field_28;        // +0x28 [V] poly index, -1 for type 2
    uint8_t           m_type;          // +0x2c [V] 1 poly node, 2 other; 0 when freed
    uint8_t           field_2d;        // +0x2d [V]
    uint8_t           field_2e;        // +0x2e [V]
    uint8_t           m_flags;         // +0x2f [V] bit 0 cleared by the inits

    Unk_NavPathNode();                 // inlined in the pool allocation (0x8aa8a0)
};

struct Unk_NavPathLink                 // 0xc bytes
{
    uint16_t m_next;                   // +0x00 [V] next link (0: end); link 0 heads the free list
    uint16_t m_target;                 // +0x02 [V] target node (0xffff: free)
    uint8_t  m_edge;                   // +0x04 [V] ('iEdge<4')
    uint8_t  pad_05[3];
    uint32_t m_data;                   // +0x08 [V]
};

struct Unk_NavPathNodeMgr              // 0x430 bytes
{
    enum { kMaxNodes = 0x2000 };

    Unk_NavPathNodeMgr();                                                       // 0x8aa880
    void     sub_08aa8a0();                                                     // INFERRED: allocate the pools
    void     sub_08aaa00();                                                     // INFERRED: reset overflow counters
    uint32_t sub_08aaa10();                                                     // INFERRED: allocate a node (0xffff: none)
    uint16_t sub_08aaad0();                                                     // INFERRED: allocate a link (0: none)
    void     sub_08aab50(uint32_t iNode);                                       // INFERRED: release a node slot
    void     sub_08aab80(Unk_NavPathLink* pLink);                               // INFERRED: free a link
    void     sub_08aabb0(uint32_t iNode);                                       // INFERRED: free a node and its links
    bool     AddLink(uint32_t iFrom, uint32_t iTo, uint32_t iEdge, uint32_t data);  // 0x8aac70 [string-evidence]
    void     sub_08aadf0(uint32_t iFrom, uint32_t iTo, uint8_t iEdge, uint32_t data); // INFERRED: add unless present
    void     sub_08aae50(uint32_t iFrom, uint32_t iTo);                         // INFERRED: remove a link
    void     sub_08ab480(Unk_NavMesh* pMesh);                                   // INFERRED: free the poly nodes of a mesh

    uint32_t         m_maxNodes;       // +0x000 [V] 0x2000
    uint32_t         m_maxLinks;       // +0x004 [V] 0x2000
    uint32_t         m_numNodes;       // +0x008 [V]
    uint32_t         m_numLinks;       // +0x00c [V]
    uint32_t         m_peakNodes;      // +0x010 [V] printed as 'Nodes allocated %d/%d'
    uint32_t         m_peakLinks;      // +0x014 [V]
    uint32_t         m_nodeOverflows;  // +0x018 [V] message printed on the first only
    uint32_t         m_linkOverflows;  // +0x01c [V]
    uint64_t         m_usedNodes[0x80];// +0x020 [V] bit per node
    Unk_NavPathNode* m_pNodes;         // +0x420 [V] new[] 0x2000
    Unk_NavPathLink* m_pLinks;         // +0x428 [V] new[] 0x2000
};
