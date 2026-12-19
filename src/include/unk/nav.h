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

// Action pack (action-pack.cpp, TU 882).  Vtable vt_14e5548, 31 slots (+0x00..+0xf0); the
// slots +0x40, +0x48, +0x68, +0x90, +0xf0 are inline virtuals emitted in TU 99 (0x8f5f0..).
// Registered action packs of a poly form a list through m_pNextRegistered
// ('pActionPack->GetRegisteredNavPoly()' assert text).  o55-nav-6: slot signatures from the
// definitions in action-pack.cpp; names TryRegisterSelf / RegisterSelfToNavPoly /
// AdjustGameTime from assert function names [string-evidence].
#include "unk/process-handle.h"   // Unk_ProcessHandle
class Process;
class EntitySpawner;
struct Unk_ApRegisterParams;

class Unk_ActionPack
{
public:
    // m_type values: magic 0xac7102 << 8 | kind; the kind names are the strings of the type-name
    // switch in 0x8779d0 and 'ActionPack::kTraversalActionPack' (assert text) [string-evidence].
    enum Type
    {
        kCoverActionPack       = 0xac710200,
        kTraversalActionPack   = 0xac710201,
        kCinematicActionPack   = 0xac710202,
        kTurretActionPack      = 0xac710203,
        kPerchActionPack       = 0xac710204,
        kInvestigateActionPack = 0xac710205,
        kExitActionPack        = 0xac710206,
    };

    Unk_ActionPack(uint32_t type);                                            // 0x8776c0
    Unk_ActionPack(uint32_t type, const Unk_Vec4& offset, const BoundFrame& frame, class Level* pLevel,
                   uint32_t spawnerId);                                       // 0x877740 (then LoginActionPack)

    virtual ~Unk_ActionPack();                    // +0x00 0x8777e0, +0x08 deleting 0x877870
    virtual void vf_10();                         // +0x10 0x877900 INFERRED: logout (the destructor body)
    virtual void vf_18();                         // +0x18 0x877ae0 INFERRED: reset (enable, clear bit 4 and bit 1)
    virtual void vf_20();                         // +0x20 0x878600 empty
    virtual uint32_t vf_28() const;               // +0x28 0x8779b0 string id of m_type
    virtual const char* vf_30() const;            // +0x30 0x8779d0 "<type name>@0x<this>" [V] printed with %s (0x89556a) (o55-nav-4)
    virtual const char* vf_38() const;            // +0x38 0x877a60 status text
    virtual void* vf_40() const;                  // +0x40 TU 99 0x8f5f0 (returns 0); o55-nav-7: was void vf_40(),
    virtual void vf_48(void* p);                  // +0x48 TU 99 0x8f600 (empty)   the traversal override 0x894ab0 returns +0x1b8 and 0x894ac0 stores rsi there
    virtual void vf_50();                         // +0x50 0x877b30 unregister from its poly
    virtual bool TryRegisterSelf(const Unk_ApRegisterParams& params);   // +0x58 0x8781f0 [string-evidence]
    virtual bool RegisterSelfToNavPoly(Unk_NavPoly* pPoly);             // +0x60 0x877b80 [string-evidence]
                                                  //   (o55-nav-6: was vf_60(Unk_NavMesh*); 0x8a2d3c passes params +0x30, the poly)
    virtual Locator vf_68();                      // +0x68 [V] TU 99 0x8f610 (identity) (o55-nav-5)
    virtual Unk_Vec4 vf_70() const;               // +0x70 0x878980 m_frame local position
    virtual Unk_Vec4 vf_78() const;               // +0x78 0x878990 same
    virtual Unk_Vec4 vf_80() const;               // +0x80 0x8789a0 same
    virtual Unk_Vec4 vf_88() const;               // +0x88 0x878900 INFERRED: a point in front of the pack, parent space
    virtual float vf_90();                        // +0x90 TU 99 0x8f650 (0.0f)
    virtual bool vf_98(bool checkBlocked);        // +0x98 0x878410 INFERRED: available
    virtual bool vf_a0(Process* pProcess);        // +0xa0 0x878460 INFERRED: available to the process
    virtual bool vf_a8();                         // +0xa8 0x8782a0 reserver handle valid
    virtual bool vf_b0(const void* pProcess);     // +0xb0 0x8782e0 reserved by this process
    virtual bool vf_b8(Process* pProcess);        // +0xb8 0x878500 INFERRED: reserve
    virtual void vf_c0(Process* pProcess);        // +0xc0 0x878550 clear the reserver (pProcess unread here;
                                                  // overrides 0x8f520, 0x894a00, 0x90550 use or pass it on)
    virtual void vf_c8(bool enable);              // +0xc8 0x878570 m_disabled = !enable
    virtual void vf_d0();                         // +0xd0 0x878280 set bit 1
    virtual void vf_d8();                         // +0xd8 0x878290 clear bit 1
    virtual void vf_e0(const uint32_t* p);        // +0xe0 0x878aa0 AdjustGameTime (asserts false, action-pack.h)
    virtual void vf_e8(EntitySpawner* pSpawner);  // +0xe8 0x878590 INFERRED: re-register at the spawner
    virtual Unk_Vec4 vf_f0() const;               // +0xf0 TU 99 0x8f670 (zero): extra offset

    uint32_t        m_type;                       // +0x08 [V] Unk_ActionPack::Type; low byte = kind (bit index into the type masks, o55-nav-3)
    uint32_t        m_mgrId;                      // +0x0c [V] manager slot << 16 | unique (0x895d4d); -1 logged out (o55-nav-4)
    Unk_Vec4        m_offset;                     // +0x10 [V] INFERRED: registration offset in frame space
    BoundFrame      m_frame;                      // +0x20 [V] assigned by RegisterActionPackAt (0x8a2bc2) (o55-nav-5)
    Unk_ProcessHandle m_hReserver;                // +0x80 [V] process handle (0x878500) [I role]
    NavPolyHandle   m_hRegisteredPoly;            // +0x90 [N 'm_hRegisteredNavPoly.IsNull()']
    Unk_ActionPack* m_pNextRegistered;            // +0x98
    uint64_t        field_a0;                     // +0xa0 [V] zeroed by the constructors
    class Level*    m_pLevel;                     // +0xa8 [V] compared with the level being logged out (0x896431) (o55-nav-4)
    uint32_t        field_b0;                     // +0xb0 [V] spawner id in m_pLevel (0x8789d0); key of the search 0x896d90 (o55-nav-4)
    uint8_t         m_disabled : 1;               // +0xb4 bit 0 [V] skipped by the searches (0x885b70) (o55-nav-3)
    uint8_t         field_b4_1 : 1;               // +0xb4 bit 1 [V] 'player-blocked' when bit 4 is clear (0x877a60)
    uint8_t         field_b4_2 : 1;               // +0xb4 bit 2 [V] cover pack from the level pool (0x8777e0)
    uint8_t         field_b4_3 : 1;               // +0xb4 bit 3 [V] cleared by the constructors
    uint8_t         field_b4_4 : 1;               // +0xb4 bit 4 [V] cleared by vf_18
    uint8_t         pad_b4_5 : 3;
};

// Parameters of TryRegisterSelf / CanRegisterSelf (0x40 bytes; constructor 0x877690).
// [V offsets, I roles]
struct Unk_ApRegisterParams
{
    class Level* pLevel;              // +0x00 [N 'params.pLevel']
    uint32_t     m_bindSpawnerId;     // +0x08 -> Unk_FindNavMeshParams::m_bindSpawnerId
    uint8_t      field_0c;            // +0x0c
    uint8_t      field_0d;            // +0x0d TryRegisterSelf also succeeds when 0
    uint8_t      pad_0e[2];
    float        m_radius;            // +0x10 0.25: clearance tested sideways and backwards
    float        m_yThreshold;        // +0x14 1.5
    uint8_t      pad_18[8];
    Unk_Vec4     m_offset;            // +0x20 frame-space point to look up
    Unk_Vec4     field_30;            // +0x30 zeroed

    Unk_ApRegisterParams();           // 0x877690
};

// action-pack.cpp (TU 882), o55-nav-6.
Unk_Vec4 sub_0878610(const Unk_ActionPack* pAp, const Unk_Vec4& offset);   // INFERRED: world position of the pack (offset along m_offset)
bool sub_08789b0(const Unk_ActionPack* pAp);      // IsCorrupted ('!pAp->IsCorrupted()')
bool       RegisterSelf(Unk_ActionPack* pAp, class Level* pLevel, uint32_t bindSpawnerId);       // 0x877cf0 [string-evidence]
bool       CanRegisterSelf(const Unk_ApRegisterParams& params, BoundFrame* pFrame, Unk_NavPoly** ppPoly); // 0x877de0 [string-evidence]
Process*   sub_0878380(const Unk_ActionPack* pAp);                    // INFERRED: the reserving process (access hooks)
Unk_Vec4   sub_0878740(const Unk_ActionPack* pAp, const Unk_Vec4& offset);   // sub_0899de0 with vf_f0
BoundFrame sub_0878790(const Unk_ActionPack* pAp, const Unk_Vec4& offset);   // INFERRED: m_frame moved to the sub_0878610 point
Process*   sub_08789f0(const Unk_ActionPack* pAp);                    // INFERRED: process of the spawner (sub_08789d0)
// TU 899 (path unknown), not reconstructed.
Unk_Vec4   sub_0899de0(const Unk_ActionPack* pAp, const Unk_Vec4& offset, const Unk_Vec4& extra);   // INFERRED: sub_0878610 in parent space

// Nav poly (0x80 bytes). [V offsets]  Name NavPoly from assert text 'NavPoly::kNoAdjacent'.
struct Unk_NavPoly
{
    uint32_t        m_iPoly;            // +0x00 own index in the mesh
    uint8_t         pad_04[0x04];
    uint16_t        m_iPathNode;        // +0x08 [V] path node of the poly (0x88edb4, nav-mesh-login.cpp) (o55-nav-5)
    uint16_t        m_iLink;            // +0x0a [V] mesh-link index (0x89a590, GetLink) (o55-nav-3)
    uint32_t        m_adjacent[4];      // +0x0c adjacent poly ids, -1 none (count +0x60) [V 0x886370] (o55-nav-3: was [0x11])
    float           m_verts[4][3];      // +0x1c [V] vertices x,y,z, mesh-local (count +0x60) (0x884f50, o55-nav-3)
    uint8_t         pad_4c[4];
    Unk_ActionPack* m_pRegisteredAps;   // +0x50 registered action packs
    Unk_NavId       m_meshId;           // +0x58 owning mesh id
    uint8_t         m_numAdjacent;      // +0x60 also the vertex count (one edge per vertex)
    uint8_t         m_flags61;          // +0x61 [V] bit 0x20 penalised by the closest-poly searches (o55-nav-3)
    uint8_t         pad_62[0x1e];
};

// Nav mesh (partial). [V offsets]
struct Unk_NavMesh
{
    uint8_t      pad_00[0x24];
    uint32_t     m_versionId;   // +0x24 [N] 'kVersionId == m_versionId' (4; 0x88f104) (o55-nav-5)
    uint32_t     pad_28;
    uint32_t     m_nameId;      // +0x2c [V] name string id; 0 = unnamed (0x899fe0, 0x89ad40) (o55-nav-3)
    uint32_t     m_levelNameId; // +0x30 [V] Level::m_nameId of the owning level (0x88f185) (o55-nav-5)
    uint32_t     m_bindSpawnerId; // +0x34 [V] copied to the manager slot (0x899fe0) (o55-nav-3)
    Unk_NavId    m_id;          // +0x38
    const char*  m_name;        // +0x40 [V] printed as the mesh name (nav-blocker-mgr.cpp)
    Unk_NavPoly* m_pPolys;      // +0x48 polys, 0x80 bytes each
    Unk_Vec4     m_50;          // +0x50 [V] box centre, local space [I] (o55-gai-1: search-map-level.cpp)
    Unk_Vec4     m_60;          // +0x60 [V] box half extents [I]; box = (m_50 - m_60, m_50 + m_60)
    float        m_70[3];       // +0x70 [V] point added to the box centre when bound to a spawner, then zeroed (0x88f396) (o55-nav-5)
    uint16_t     m_numPolys;    // +0x7c
    uint16_t     m_linkCount;   // +0x7e [V] 'i < m_linkCount' (GetLink, nav-mesh.h) (o55-nav-3)
    Locator      m_locator;     // +0x80 INFERRED role
    uint8_t      m_polyGrid[0x38]; // +0xa0 [V] Unk_BitGrid (unk/ndlib-util.h) of poly bits, queried by 0x89c9a0 / 0x89cd20 (o55-nav-5)
    uint8_t      pad_d8[0x8];
    struct Unk_NavMeshVolume* m_pVolume;   // +0xe0 [V] box read by 0x89b0d0 (o55-nav-3)
    uint8_t      pad_e8[0x10];
    struct Unk_NavGrid* m_pNavGrid;   // +0xf8 [V] 0x10-byte grid view, new'ed by 0x88fa7b (o55-nav-5)
    struct Unk_SearchMapGrid* m_pSearchMapGrid;   // +0x100 [V] search grid of the mesh (unk/search-map.h)
    uint32_t     m_spawnerId;   // +0x108 [V] spawner that receives the mesh as login data (0x89adf0) (o55-nav-3)
    uint16_t     field_10c;     // +0x10c [V] 0 at login (0x88f221) (o55-nav-5)
    uint16_t     field_10e;     // +0x10e [V] 1, or 0xffff when the XZ area exceeds 6.5 (0x88f212) (o55-nav-5)
    uint8_t      m_disabled : 1; // +0x110 bit 0 [V] (0x89ae50, 0x899fe0) (o55-nav-3); cleared at logout (0x88fc0c)
    uint8_t      field_110_1 : 1; // +0x110 bit 1 [V] cleared by PlatformControl::Destroy for its meshes (0x8a18b7) (o55-nav-5)
    uint8_t      m_pathNodesOk : 1;  // +0x110 bit 2 [V] path-node registration result (0x88f2c3) (o55-nav-5)
    uint8_t      pad_110_3 : 5;
    uint8_t      pad_111[0x27];
    // o55-nav-5: the links start at +0x138, not +0x140 (the link id at +0x00 is compared in
    // 0x88eafc / 0x88f5ac); the absolute offsets of m_hMesh (+0x140) and m_iPoly (+0x154) are unchanged.
    struct Unk_NavMeshLink {    // 0x20 bytes, inline from +0x138 (GetLink, 0x89a590) [V]
        uint32_t          m_linkId;      // +0x00 [V] matched between meshes at login (0x88f5ac)
        uint32_t          pad_04;
        Unk_NavMeshHandle m_hMesh;       // +0x08 [V] mesh on the other side
        uint32_t          m_iPrePoly;    // +0x10 [V] own poly next to the link poly ('pre-link polygon' [N message], 0x88e58d)
        uint32_t          m_iLinkPoly;   // +0x14 [V] own link poly (0x88eb0e)
        uint32_t          m_iOtherPrePoly; // +0x18 [V] pre-link poly of the other side (copied at 0x88f753)
        uint32_t          m_iPoly;       // +0x1c [V] link poly on the other side
    } m_links[1];               // +0x138 [V] m_linkCount entries
};

// Box of a mesh (mesh +0xe0): corner and cell counts; cells are 0.5 m wide and
// 0.125 m high (0x89b0d0).  [V offsets, I roles]  (o55-nav-3)
struct Unk_NavMeshVolume
{
    Unk_Vec4 m_min;             // +0x00
    uint32_t m_sizeX;           // +0x10
    uint32_t m_sizeZ;           // +0x14
    uint32_t m_sizeY;           // +0x18
};

// nav-mesh-handle.cpp (TU 897).
void         sub_08990b0(Unk_NavMeshHandle* self, const Unk_NavMesh* pMesh);   // handle from a mesh (NULL: null id)
Unk_NavMesh* sub_08990d0(const Unk_NavMeshHandle* self);                       // handle -> mesh or NULL

// nav-mesh-shared.cpp (TU 901) / nav-mesh-util.cpp (TU 886); declared by o55-gai-1 for the
// search-map callers.  Roles [I].
bool     sub_089df60(const Unk_NavMesh* pMesh);    // m_id != 0 (mesh registered)
Unk_Vec4 sub_0884fd0(const Unk_NavMesh* pMesh);    // per-poly sum over the mesh (lane 0 used as an area by 0x84e290)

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
    bool sub_0886e10(struct Unk_NavMapPath* pOut);              // INFERRED: wait, copy the result path; true if > 1 point
    void sub_0886ec0(Unk_Vec4& a, Unk_Vec4& b) const;           // INFERRED: clip a local-space segment to the grid
    void ClipPointLs(Unk_Vec4& p) const;                        // 0x887490 [string-evidence]
    void sub_08875c0(Unk_Vec4& a, Unk_Vec4& b) const;           // INFERRED: clip a world-space segment
    void sub_0887650(Unk_Vec4& p) const;                        // INFERRED: clip a world-space point

    // nav-map-core.cpp (TU 909)
    void sub_08ab6c0(float size);                               // sets m_cellSize = 2*size/const, m_invCellSize
    void sub_08ab6f0(const Unk_Vec4& center);                   // sets m_origin (snapped)
    void sub_08ab780();                                         // UNRESOLVED
    void sub_08b0390(Unk_NavMapJob* pJob);                      // job body (build + path find)
    // nav-map-core.cpp (TU 909), o55-nav-6.  Members by the +0x3880/+0x3894 accesses [V];
    // 0x8ab800 and 0x8ab9d0 do not read `this` (membership [I]).
    int32_t  sub_08ab600(const Unk_Vec4& pos) const;            // cell index (bitmap-2d.h asserts)
    bool     sub_08ab7c0(const Unk_Vec4& pos, int32_t* pX, int32_t* pZ) const;
    bool     sub_08ab800(const Unk_Vec4& posLs) const;          // local point inside the grid
    int32_t  sub_08ab830(uint32_t cell, uint32_t dir) const;    // neighbour cell or -1
    bool     sub_08ab8a0(const Unk_Vec4& pos, int32_t* pCell) const;
    uint16_t sub_08ab9d0(const uint64_t* pBitsA, const uint64_t* pBitsB, int32_t cell) const;
    // nav-map-core.cpp (TU 909), declared by o55-nav-8 for nav-control.cpp (not reconstructed).
    // pBits is one of the four 0xe20-byte bit grids at +0x0000/+0x0e20/+0x1c40/+0x2a60 (the
    // callers pass this + offset); the ray record is Unk_Bitmap2dRay (unk/ndlib-util.h).
    void     sub_08aba30(const uint64_t* pBits, struct Unk_Bitmap2dRay* pRay, bool flag) const;  // INFERRED: grid ray cast (world space)
    void     ProbeReentrantPs(const uint64_t* pBits, struct Unk_Bitmap2dRay* pRay) const;   // 0x8abb10 [string-evidence]
    bool     sub_08abe60(const uint64_t* pBits, const Unk_Vec4& pos, Unk_Vec4* pOut, float radius) const;  // INFERRED: nearest free cell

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
void sub_0886c90(NavMap* pMap, int64_t delta, uintptr_t lo, uintptr_t hi);  // empty; INFERRED: relocation (caller 0x89e040)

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
    enum { kMaxGoals = 48 };       // [N] assert 'm_numGoals < kMaxGoals' (cmp 0x30, nav-mesh-util.h)

    Unk_Vec4  field_290[48];       // +0x290 .. +0x590 goal positions (AddGoal, 0x6dcd80)
    // o55-ailib-2: the former uint8_t field_590[0x305], typed from sub_06dd0e0 / AddGoal; the
    // trivially copyable run +0x590..+0x895 is still copied as one 0x305-byte memcpy.
    Unk_NavId field_590[48];       // +0x590 null poly handles in the constructor; AddGoal argument 2
    Unk_NavId field_710[48];       // +0x710 null poly handles in the constructor; AddGoal argument 3
    uint32_t  m_numGoals;          // +0x890 [N] (not set by sub_06dd0e0; zeroed by the ailib callers)
    uint8_t   field_894;           // +0x894 [V] zeroed with m_numGoals
};
void sub_06dd0e0(Unk_MultiPathFindParams* self);   // 0x6dd0e0 constructor (TU 701)

// One path result (0x470 bytes).
struct Unk_PathFindResults
{
    // o55-nav-9: the former pad_000[0x410], split by the struct copy in nav-control.cpp
    // 0x89ff00 (+0x000 as a dword, +0x010..+0x40f as 64 separate 16-byte assignments; the
    // Unk_PathWaypoints layout [I]).  +0x004..+0x00f is not copied (alignment padding).
    int32_t        m_count;        // +0x000 [V 0x89ff1e]
    alignas(16) Unk_Vec4 m_points[64];  // +0x010 [V 0x89ff30]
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
    // o55-nav-9: the former pad_448[0x28].  0x89ff00 copies +0x410..+0x447 as one block, then
    // +0x450 as a 16-byte assignment and +0x460 as a dword; +0x448..+0x44f and +0x464..+0x46f
    // are not copied (alignment padding).  Roles UNRESOLVED.
    alignas(16) Unk_Vec4 field_450;  // +0x450 [V 0x89ff6b]
    uint32_t       field_460;      // +0x460 [V 0x89ff7c]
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
    // o55-nav-8: field_10[4] split by the stores in nav-control.cpp 0x89f110 (was uint32_t field_10[4]).
    float     m_radius;            // +0x10 [V 0x89f16d] INFERRED role
    float     m_yThreshold;        // +0x14 [V 0x89f19e] NavControl +0x18 ('SetPathYThreshold')
    float     field_18;            // +0x18 [V 0x89f172] 1000.0f
    uint32_t  field_1c;            // +0x1c
    Unk_NavId field_20[2];         // +0x20 null poly handles in the constructor
    uint32_t  field_30;            // +0x30
    // o55-nav-8: field_34[4] split by the stores in 0x89f110 (was uint32_t field_34[4]).
    uint32_t  field_34;            // +0x34 [V]
    uint32_t  field_38;            // +0x38 [V]
    uint32_t  field_3c;            // +0x3c [V] a bit (1 << n)
    uint8_t   field_40;            // +0x40 [V] 0 (bit 0 read by 0x885ef0)
    uint8_t   pad_41[3];
    uint32_t  field_44;            // +0x44 0xffbbbbbb in the constructor (a colour [I])
};

// Reachable-poly results (0x6020 bytes).
struct Unk_ReachablePolysResults
{
    uint32_t       m_count;          // +0x0000 [V] polys found (0x88dd85, o55-nav-6)
    uint8_t        pad_0004[4];
    Unk_NavId      m_polys[0x400];   // +0x0008 null-constructed, then the whole block is cleared
    uint8_t        pad_2008[8];
    Unk_Vec4       m_pos[0x400];     // +0x2010 [V] one position per poly (0x88ddac, o55-nav-6) [I role]
    uint8_t        pad_6010[8];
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
void sub_0899cb0(Unk_MultiPathFindResults* pResults);   // 0x899cb0 wait for the searches, release the counter (o55-ailib-2)
void sub_0899850(Unk_PathFindResults* pResults);        // 0x899850 wait for a static search, release the counter (o55-nav-9)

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

// TU 896 (no path): facing direction of an action pack (switch on +0xc4), sret; zero for
// other kinds [V 0x898e60].  Declared by o55-gbeh-2 (behavior-interact-env-utils.cpp).
Unk_Vec4 sub_0898e60(const Unk_ActionPack* pAp);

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
    bool     sub_08aaec0(Unk_NavMesh* pMesh);                                   // INFERRED: create the poly nodes of a mesh (not reconstructed; o55-nav-5)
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

// ---------------------------------------------------------------------------
// Nav-mesh manager (nav-mesh-mgr.cpp TU 900) and nav-mesh-util.cpp (TU 886).
// Appended by o55-nav-3.  The manager layout is private to nav-mesh-mgr.cpp; its
// functions take the manager pointer first (as sub_089a560 above).  Offsets [V], roles [I].
// ---------------------------------------------------------------------------
class Level;    // unk/level.h

// Closest nav-poly search parameters: FindBestNavMeshOldWayWs (0x8855f0) and the
// manager's search (0x89a6e0).  0x40 bytes.  Same layout as level.cpp's local copy.
struct Unk_FindNavMeshParams
{
    Unk_Vec4     m_pos;            // +0x00 world position
    float        m_radius;         // +0x10 XZ search radius
    float        m_yThreshold;     // +0x14 vertical tolerance
    uint32_t     m_bindSpawnerId;  // +0x18 compared with Unk_NavMesh::m_bindSpawnerId; g_1133080 = any
    uint8_t      field_1c;         // +0x1c copied to Unk_NavMeshProbe::field_14 (manager search only)
    uint8_t      pad_1d[3];
    Unk_Vec4     m_nearestPos;     // +0x20 result, world space
    Unk_NavPoly* m_pPoly;          // +0x30 result
    Unk_NavMesh* m_pMesh;          // +0x38 result
};
extern const uint32_t g_1133080;   // 0xc84aed14: "any" bind-spawner id (rodata, read through lea)

// Mesh-local closest-poly probe of sub_089da70 (nav-mesh-shared.cpp TU 901).  The
// constructor clears the first 0x15 bytes (one 16- and one overlapping 8-byte store).
struct Unk_NavMeshProbe
{
    Unk_Vec4     m_pos;            // +0x00 mesh-local position
    float        m_radius;         // +0x10
    uint8_t      field_14;         // +0x14
    uint8_t      pad_15[3];
    Unk_NavPoly* m_pPoly;          // +0x18 result (NULL: none)
    float        m_dist;           // +0x20 [V] result: |dy| + XZ distance to m_nearest (0x89d18a) (o55-nav-5)
    uint8_t      pad_24[0xc];
    Unk_Vec4     m_nearest;        // +0x30 result, mesh-local

    Unk_NavMeshProbe() : m_pos(_mm_setzero_ps()), m_radius(0.0f), field_14(0) {}
};

// nav-mesh-shared.cpp (TU 901), not reconstructed.
void  sub_089da70(const Unk_NavMesh* pMesh, Unk_NavMeshProbe* pProbe);                   // closest poly (local)
bool  sub_089c910(const Unk_NavMesh* pMesh, const Unk_Vec4& posWs, const Unk_Vec4& expand); // INFERRED: point near the mesh box
Unk_NavPoly* sub_089bdc0(const Unk_NavPoly* pPoly);                                      // GetLinkedPoly [string-evidence]: poly on the other side of a link poly (o55-nav-5: was void*)
// nav-mesh-login.cpp (TU 890), not reconstructed.
void  sub_088fbd0(Unk_NavMesh* pMesh, Level* pLevel);                                    // INFERRED: log a mesh out

// nav-mesh-mgr.cpp (TU 900)
void          sub_0899fa0(Unk_NavMeshMgr* pMgr, void (*pfn)(Unk_NavMesh*));
Unk_NavMesh*  sub_0899fb0(Unk_NavMeshMgr* pMgr, Unk_NavId id);
bool          sub_0899fe0(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh);
void          sub_089a230(const char* fmt, ...);
void          sub_089a3d0(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh);
void          ChangeNavMeshBindSpawner(Unk_NavMeshMgr* pMgr, Unk_NavMesh* pMesh, uint32_t bindSpawnerId);
Unk_NavPoly*  sub_089a590(Unk_NavMeshMgr* pMgr, const Unk_NavPoly* pPoly);
Unk_NavMesh*  sub_089a690(Unk_NavMeshMgr* pMgr, const Unk_Vec4& pos, uint32_t bindSpawnerId);
void          sub_089a6e0(Unk_NavMeshMgr* pMgr, Unk_FindNavMeshParams* pParams);
uint32_t      sub_089ad40(Unk_NavMeshMgr* pMgr, uint32_t nameId);
Unk_NavMeshHandle sub_089ad80(Unk_NavMeshMgr* pMgr, uint32_t nameId);
void          sub_089adf0(Unk_NavMeshMgr* pMgr);
void          sub_089ae50(Unk_NavMeshMgr* pMgr, Unk_NavMeshHandle hMesh, bool enable);
void          sub_089af10(Unk_NavMeshMgr* pMgr);
void          sub_089af50(Unk_NavMeshMgr* pMgr);
void          sub_089af60(Unk_NavMeshMgr* pMgr);
void          sub_089afd0(Unk_NavMeshMgr* pMgr, uint32_t id, bool select);
void          sub_089aff0(Unk_NavMeshMgr* pMgr, uint32_t id);
bool          sub_089b030(Unk_NavMeshMgr* pMgr, uint32_t id);
uint32_t      sub_089b040(Unk_NavMeshMgr* pMgr);
void          sub_089b0c0(Unk_NavMeshMgr* pMgr);
uint32_t      sub_089b0d0(Unk_NavMeshMgr* pMgr, const Unk_Vec4& pos, uint32_t maxCount, Unk_NavMeshHandle* pOut);
bool          sub_089b240(Unk_NavMeshMgr* pMgr, Unk_NavMeshHandle hMesh, const Unk_Vec4& pos,
                          const Unk_Vec4& expand, uint32_t bindSpawnerId);
uint32_t      sub_089b320(Unk_NavMeshMgr* pMgr, Unk_NavMesh** pOut, uint32_t maxCount);

// nav-mesh-util.cpp (TU 886).  Appended by o55-nav-3.
// Nav-mesh pointer list ('ListArray', corelib/containers/list-array.h); same layout as
// level.cpp's local copy.
struct Unk_NavMeshArray
{
    uint32_t      m_size;          // +0x00 [N 'm_size']
    uint32_t      m_allocSize;     // +0x04 [N 'm_allocSize']
    Unk_NavMesh** m_pData;         // +0x08
};

// Action-pack search around a point (0x8859b0).  0x50 bytes; +0x00..+0x47 are copied into
// the reachable-poly parameters by 0x885ef0 (not reconstructed).  [V offsets, I roles]
struct Unk_ApSearchParams
{
    Unk_Vec4          m_pos;       // +0x00 mesh-local
    float             m_radius;    // +0x10
    // o55-nav-8: pad_14[0xc] and pad_28[0x20] split by the stores in nav-control.cpp
    // 0x89f3a0 / 0x89f480 / 0x89f550 (same first 0x48 bytes as Unk_ReachablePolysParams).
    float             m_yThreshold; // +0x14 [V] NavControl +0x18
    float             field_18;    // +0x18 [V] 1000.0f
    uint32_t          pad_1c;
    Unk_NavMeshHandle m_hMesh;     // +0x20
    Unk_NavId         field_28;    // +0x28 [V] null poly handle
    uint32_t          field_30;    // +0x30 [V]
    uint32_t          field_34;    // +0x34 [V]
    uint32_t          field_38;    // +0x38 [V]
    uint32_t          field_3c;    // +0x3c [V] a bit (1 << n)
    uint8_t           field_40;    // +0x40 [V] 0
    uint8_t           pad_41[3];
    uint32_t          field_44;    // +0x44 [V] 0xffbbbbbb
    uint32_t          m_typeMask;  // +0x48 bit per Unk_ActionPack::m_type
    float             m_offsetY;   // +0x4c splatted into sub_0878610's offset
};

// FindReachableActionPacksFromPolysAlongSegment parameters (0x885b70).  [V offsets]
struct Unk_ApSegmentParams
{
    uint32_t m_typeMask;           // +0x00 bit per Unk_ActionPack::m_type
    float    m_offsetY;            // +0x04 splatted into sub_0878610's offset
    uint8_t  pad_08[8];
    Unk_Vec4 m_start;              // +0x10
    Unk_Vec4 m_end;                // +0x20
    float    m_distToSegment;      // +0x30 [N 'params.m_distToSegment > 0.f']
    uint8_t  m_skipBeforeStart;    // +0x34 [V] drop packs whose closest point is the start
    uint8_t  m_skipAfterEnd;       // +0x35 [V] drop packs whose closest point is the end
};

// Poly flood (0x886450): one node per poly (0x50 bytes).  [V offsets, I roles]
struct Unk_PolyDistNode
{
    Unk_Vec4          m_pos;       // +0x00 poly centre (start node: the start point), mesh-local
    Unk_Vec4          m_cost;      // +0x10 FLT_MAX until reached
    Unk_PolyDistNode* m_pParent;   // +0x20
    Unk_PolyDistNode* m_pChildren[4]; // +0x28 first four nodes settled from this one
    uint32_t          m_iPoly;     // +0x48 -1 until initialised
    uint8_t           m_closed;    // +0x4c
    uint8_t           m_queued;    // +0x4d

    Unk_PolyDistNode()
        : m_pos(_mm_setzero_ps()), m_cost(_mm_set1_ps(3.40282347e+38f)), m_pParent(NULL),
          m_iPoly(0xffffffff), m_closed(0), m_queued(0)
    {
        m_pChildren[0] = NULL;
        m_pChildren[1] = NULL;
        m_pChildren[2] = NULL;
        m_pChildren[3] = NULL;
    }
};

// Edge cost of the poly flood.  vt_14e5e10 (1 slot, 0x886b00: cost + straight distance);
// another implementation sits at 0x88fd20 (TU 890).
struct Unk_PolyCostFn
{
    virtual Unk_Vec4 Cost(Unk_Vec4 cost, const Unk_PolyDistNode* pFrom, const Unk_PolyDistNode* pTo) const;  // 0x886b00
};

// nav-mesh-shared.cpp (TU 901), not reconstructed.
Unk_Vec4     sub_089b430(const Unk_NavPoly* pPoly);                                    // INFERRED: poly centre (local)
Unk_NavPoly* sub_089c9a0(const Unk_NavMesh* pMesh, const Unk_Vec4* pPosLs, float yThreshold); // INFERRED: poly under a local point

// nav-mesh-util.cpp (TU 886)
Unk_Vec4 sub_0884f00(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c);
Unk_Vec4 sub_0884f50(const Unk_NavPoly* pPoly);
Unk_Vec4 sub_08850a0(const Unk_Vec4& a, const Unk_Vec4& b, const Unk_Vec4& c);
Unk_Vec4 sub_0885150(const Unk_NavPoly* pPoly);
void     FindBestNavMeshOldWayWs(const Unk_NavMeshArray* pArray, Unk_FindNavMeshParams* pParams);
void     sub_08859a0(const Unk_NavMeshArray* pArray, Unk_FindNavMeshParams* pParams);
uint32_t sub_08859b0(Unk_ActionPack** pOut, uint32_t maxCount, NavPolyHandle* pPolys, uint32_t numPolys,
                     const Unk_ApSearchParams& params);
uint32_t FindReachableActionPacksFromPolysAlongSegment(Unk_ActionPack** pOut, uint32_t maxCount, NavPolyHandle* pPolys,
                                                       uint32_t numPolys, const Unk_ApSegmentParams& params);
uint32_t sub_0886450(const Unk_NavMesh* pMesh, const Unk_Vec4& posWs, Unk_PolyDistNode* pNodes, uint32_t maxNodes,
                     const Unk_PolyCostFn* pCostFn);

// ---------------------------------------------------------------------------
// Action-pack manager (action-pack-mgr.cpp TU 893).  Appended by o55-nav-4.  The global
// instance is g_167b580 (constructed by the TU's static initialiser).  Messages name the
// class 'ActionPackMgr' and the mutexes 'ActionPack Mutex'; the type names here stay
// placeholders.  Functions are written as free functions taking the object first, as the
// nav-mesh manager above.  Offsets [V], roles [I] unless noted.
// ---------------------------------------------------------------------------
#include "unk/memory.h"           // Unk_SpinLock
#include "unk/process-handle.h"   // Unk_ProcessHandle

class Process;

// One action-pack mutex (0xb0 bytes; 0xc8 of them in one new[] of 0x8980 bytes, 0x895b0f).
// The action-pack references are 4-byte handles of TU 895 (sub_0898520 / sub_0898540:
// the action pack's m_mgrId, -1 none).
struct Unk_ActionPackMutex
{
    uint32_t          m_nameId;          // +0x00 [V] key of 0x896290
    int32_t           m_numRegistered;   // +0x04 [V] entries used in m_hRegistered (signed: 0x895474, 0x8962e3)
    int32_t           m_numUsers;        // +0x08 [V] counted by 0x8957c0 / 0x8958a0
    uint32_t          m_hOwner;          // +0x0c [V] action pack handle (0x8959f0)
    uint32_t          m_hWaiting[4];     // +0x10 [V] action pack handles (0x895480)
    Unk_ProcessHandle m_users[8];        // +0x20 [V] process handles {record, id}
    uint32_t          m_hRegistered[4];  // +0xa0 [V] action pack handles; message 'has too many registered Aps' [N]
};

typedef void (*Unk_ActionPackFn)(Unk_ActionPack* pAp);

struct Unk_ActionPackMgr                 // 0x480 bytes (memset in the constructor 0x895a60)
{
    enum { kMaxActionPackCount = 0x1000 };   // [N] message 'increase kMaxActionPackCount'

    uint64_t             m_used[0x40];               // +0x000 [V] slot allocated (LoginActionPack)
    uint64_t             m_loggedIn[0x40];           // +0x200 [V] set by 0x8960d0, cleared by 0x896190; lookups need it
    Unk_ActionPack**     m_pActionPack;              // +0x400 [V] kMaxActionPackCount entries (name [N] from TU 903)
    uint8_t*             m_apType;                   // +0x408 [V] Unk_ActionPack::m_type per slot, 0xff free (name [N] from TU 903)
    uint32_t             m_nextUnique;               // +0x410 [V] low 16 bits go into the ids
    uint32_t             m_numLoggedIn;              // +0x414 [V]
    uint32_t             m_numActionPacks;           // +0x418 [V]
    uint32_t             m_peakActionPacks;          // +0x41c [V] high-water mark of m_numActionPacks
    uint32_t             m_maxActionPackMutexCount;  // +0x420 [V] 0xc8 [N] message 'Increase m_maxActionPackMutexCount'
    uint8_t              m_traversalDirty;           // +0x424 [V] set by 0x896960, consumed by 0x896970
    uint8_t              pad_425[3];
    Unk_ActionPackMutex* m_pMutexes;                 // +0x428 [V]
    Unk_SpinLock         m_lock;                     // +0x430 [V] word +0x430 only
    Unk_ActionPackFn     m_pfnOnLogin;               // +0x450 [V] called by 0x8960d0
    Unk_ActionPackFn     m_pfnOnLogout;              // +0x458 [V] called by 0x896190
    uint8_t              pad_460[0x20];

    Unk_ActionPackMgr();                             // 0x895a60
};
extern Unk_ActionPackMgr g_167b580;

// action-pack-mgr.cpp (TU 893)
void            sub_0895400(Unk_ActionPackMutex* pMutex);
void            sub_0895430(Unk_ActionPackMutex* pMutex, uint32_t nameId);
bool            sub_0895470(const Unk_ActionPackMutex* pMutex);
void            sub_0895480(Unk_ActionPackMutex* pMutex, Unk_ActionPack* pAp);
void            sub_0895540(Unk_ActionPackMutex* pMutex, Unk_ActionPack* pAp);
void            sub_0895710(Unk_ActionPackMutex* pMutex, Unk_ActionPack* pAp);
void            sub_08957c0(Unk_ActionPackMutex* pMutex, Process* pProcess);
void            sub_08958a0(Unk_ActionPackMutex* pMutex, Process* pProcess);
bool            sub_0895990(Unk_ActionPackMutex* pMutex, const Unk_ActionPack* pAp);
bool            sub_08959f0(Unk_ActionPackMutex* pMutex, Unk_ActionPack* pAp);
void            sub_0895aa0(Unk_ActionPackMgr* pMgr);
void            sub_0895b60(Unk_ActionPackMgr* pMgr, Unk_ActionPackFn pfn);
void            sub_0895b70(Unk_ActionPackMgr* pMgr, Unk_ActionPackFn pfn);
void            sub_0895b80(Unk_ActionPackMgr* pMgr, const uint32_t* pValue);
void            LoginActionPack(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pActionPack);
void            sub_0895f20(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pAp, int64_t delta, uintptr_t lo, uintptr_t hi);
void            sub_0895ff0(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pAp);
void            sub_08960d0(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pAp);
void            sub_0896190(Unk_ActionPackMgr* pMgr, Unk_ActionPack* pAp);
Unk_ActionPack* sub_0896250(Unk_ActionPackMgr* pMgr, uint32_t id);
bool            sub_0898560(const void* pHandle); // 0x898560: valid ID whose manager lookup returned NULL.
Unk_ActionPackMutex* sub_0896290(Unk_ActionPackMgr* pMgr, uint32_t nameId);
void            LogoutLevel(Unk_ActionPackMgr* pMgr, Level* pLevel);
void            sub_08965b0(Unk_ActionPackMgr* pMgr);
void            sub_0896670(Unk_ActionPackMgr* pMgr);
void            sub_08967e0(Unk_ActionPackMgr* pMgr);
void            sub_0896960(Unk_ActionPackMgr* pMgr);
void            sub_0896970(Unk_ActionPackMgr* pMgr);
uint32_t        sub_08969e0(Unk_ActionPackMgr* pMgr, int32_t slotMod4, Unk_ActionPack** pOut, uint32_t maxOut,
                            int32_t numPoints, const Unk_Vec4* pPoints, const Unk_ActionPack* pExclude);
uint32_t        sub_0896d90(Unk_ActionPackMgr* pMgr, Unk_ActionPack** pOut, uint32_t maxOut, uint32_t key);
uint32_t        sub_0896de0(Unk_ActionPackMgr* pMgr, Unk_ActionPack** pOut, uint32_t maxOut, uint8_t type);
void            sub_0896f20(Unk_ActionPackMgr* pMgr, Unk_ActionPack** ppOut, uint8_t type, const Unk_Vec4* pPos,
                            const void* pFilterArg);
uint64_t        sub_0897160(const Unk_ActionPackMgr* pMgr);
uint64_t        sub_0897190(const Unk_ActionPackMgr* pMgr);
void            sub_08971c0();

// action-pack.cpp (TU 899, path unknown), not reconstructed.
Unk_Vec4 sub_0899d50(const Unk_ActionPack* pAp);    // INFERRED: world position of the pack (sret)
// traversal-action-pack.cpp (TU 891), not reconstructed.  Type-1 packs.
Unk_NavMesh* sub_0891af0(const Unk_ActionPack* pAp);              // mesh of the handle at +0x180
bool         sub_0892740(const Unk_ActionPack* pAp, Unk_Vec4 pos); // INFERRED: point test (copy passed by address)
void         sub_0892aa0(Unk_ActionPack* pAp);                    // UNRESOLVED role (rebuild after a nav change)
void         sub_0893550(Unk_ActionPack* pAp);                    // INFERRED: drop path nodes, clear the mesh / poly handles
// nav-path-node-mgr.cpp (TU 908): defined there without parameters; 0x8969bf passes &g_1693eb0.
void         sub_08aa9f0();

// nav-mesh-shared.cpp (TU 901), not reconstructed; declared by o55-gai-2 for search-map-portal.cpp
// (0x9708eb).  Both return a Unk_Vec4 through a hidden pointer; roles [I] from the poly vertex
// reads (+0x1c.., offset by mesh +0x50).
Unk_Vec4 sub_089b600(const Unk_NavPoly* pPoly);   // INFERRED: min corner of the poly, mesh-local
Unk_Vec4 sub_089b730(const Unk_NavPoly* pPoly);   // INFERRED: max corner of the poly, mesh-local

// ---------------------------------------------------------------------------
// nav-mesh-login.cpp (TU 890).  Appended by o55-nav-5.  Mesh login / logout and the mesh
// links that join two meshes (messages 'NavMesh::Login', 'NavMesh::LoginLink' [N]).
// ---------------------------------------------------------------------------
class Level;
int8_t sub_088eeb0(const Unk_NavPoly* pPoly, const Unk_NavPoly* pOther);   // INFERRED: edge of pPoly that leads to pOther, -1 none
bool   sub_088e550(Unk_NavMesh* pMesh, uint32_t iLink);       // INFERRED: LoginLink (fit the pre-link poly to the other side's quad)
void   sub_088e950(const char* fmt, ...);                     // "Nav: " message (same code as sub_089a230)
void   sub_088ea50(Unk_NavMesh* pMesh, uint32_t iLink);       // INFERRED: detach a link (both sides)
void   sub_088f050(Unk_NavMesh* pMesh, Level* pLevel);        // INFERRED: NavMesh::Login ('Login' assert function name)
// sub_088fbd0 (logout) is declared above.

// Path-node manager instance g_1693eb0 (nav-path-node-mgr.cpp TU 908).  nav-mesh.cpp declares
// the same symbol with a private partial type (Unk_PathNodeMgr), so this declaration binds to it
// through an asm label.  PROPOSAL: give nav-mesh.cpp this declaration and drop the label.
extern Unk_NavPathNodeMgr g_NavPathNodeMgr __asm__("g_1693eb0");
void sub_08aa9e0();   // nav-path-node-mgr.cpp: empty; defined without parameters (callers pass &g_1693eb0)

// nav-mesh.cpp (TU 884)
void sub_0884260(Unk_NavMesh* self, const Locator* pLoc);    // sets the mesh locator, tells the manager

// Grid view of a mesh (nav-grid.cpp TU 892, 0x10 bytes; new'ed per mesh at login).  nav-grid.cpp
// keeps the full private definition (its 'level' argument is the nav mesh: +0x80 locator,
// +0xe0 volume); only Init and the two members are repeated here.  [V 0x894c90]
struct Unk_NavGridLevel;
struct Unk_NavGrid
{
    void Init(const Unk_NavGridLevel* pLevel);   // 0x894c90
    const Unk_NavGridLevel* m_pLevel;            // +0x00
    bool                    m_warned;            // +0x08
};

// TU 862 (path unknown; src/unsorted/tu_0862.cpp).  UNRESOLVED role: a global flag (byte g_1520754+2)
// or a byte (+0x32) of g_1524a70.field_10; when true no search grid is built at login.
bool sub_084bc10();

// nav-mesh-shared.cpp (TU 901).  Appended by o55-nav-5.
void sub_089dad0(Unk_NavMesh* pMesh, const Unk_Vec4& offset);   // m_50 = point(m_70) + offset

// More of nav-mesh-shared.cpp (TU 901), o55-nav-5.  "Parent space" = mesh-local + Unk_NavMesh::m_50.
// XZ move along the polys of a mesh, stopped by edges without a neighbour or into a poly with
// flag 0x10 (0x89d1b0).  [V offsets, I roles]
struct Unk_NavMeshMove
{
    Unk_Vec4           m_start;      // +0x00 [V] start (mesh-local; parent space for the wrappers)
    Unk_Vec4           m_move;       // +0x10 [V] y and w ignored
    const Unk_NavPoly* m_pStartPoly; // +0x20 [V] NULL: looked up with sub_089c9a0
    const Unk_NavPoly* m_pPoly;      // +0x28 [V] result: poly reached (NULL when no start poly)
    uint8_t            m_hit;        // +0x30 [V] result: stopped by an edge
    uint8_t            pad_31[0xf];
    Unk_Vec4           m_end;        // +0x40 [V] result
    Unk_Vec4           m_normal;     // +0x50 [V] result: -(edge normal) when m_hit, else 0
};
// Variant with the blocking edge (0x89d5a0).
struct Unk_NavMeshMoveEx : Unk_NavMeshMove
{
    Unk_Vec4           m_edge0;      // +0x60 [V] blocking edge start vertex
    Unk_Vec4           m_edge1;      // +0x70 [V] blocking edge end vertex
    int32_t            m_iEdge;      // +0x80 [V] -1 when not blocked
};

Unk_Vec4     sub_089b4e0(const Unk_NavPoly* pPoly);                     // INFERRED: min of the 4 vertices (local)
Unk_Vec4     sub_089b570(const Unk_NavPoly* pPoly);                     // INFERRED: max of the 4 vertices (local)
Unk_Vec4     sub_089b860(const Unk_NavPoly* pPoly);                     // INFERRED: min of the 4 vertices (world)
Unk_Vec4     sub_089bb10(const Unk_NavPoly* pPoly);                     // INFERRED: max of the 4 vertices (world)
bool         sub_089bef0(const Unk_NavPoly* pPoly, const Unk_Vec4& p);  // INFERRED: XZ point inside the quad
void         sub_089c070(const Unk_NavPoly* pPoly, Unk_Vec4* pPos, Unk_Vec4* pNormal, const Unk_Vec4& p);  // INFERRED: project onto the poly plane
void         sub_089c360(const Unk_NavPoly* pPoly, Unk_Vec4* pPos, Unk_Vec4* pNormal, const Unk_Vec4& p);  // same, parent space
Unk_Vec4     sub_089c3f0(const Unk_NavPoly* pPoly, Unk_Vec4* pNearest, const Unk_Vec4& p);  // INFERRED: |dy| + XZ distance to the poly
Unk_Vec4     sub_089c660(const Unk_NavPoly* pPoly, Unk_Vec4* pNearest, const Unk_Vec4& p);  // same, parent space
void         sub_089cd20(const Unk_NavMesh* pMesh, Unk_NavMeshProbe* pProbe);              // closest poly (sub_089da70 without the offset)
void         sub_089d1b0(const Unk_NavMesh* pMesh, Unk_NavMeshMove* pMove);
void         sub_089d550(const Unk_NavMesh* pMesh, Unk_NavMeshMove* pMove);                 // parent space
void         sub_089d5a0(const Unk_NavMesh* pMesh, Unk_NavMeshMoveEx* pMove);
void         sub_089d9d0(const Unk_NavMesh* pMesh, Unk_NavMeshMoveEx* pMove);               // parent space
Unk_NavPoly* sub_089da40(const Unk_NavMesh* pMesh, const Unk_Vec4* pPos, float yThreshold); // sub_089c9a0, parent space
uint32_t     sub_089db00(const Unk_NavMesh* pMesh, Unk_NavPoly** pOut, uint32_t maxOut, const Unk_Vec4& pos,
                         const Unk_Vec4& radius);                                           // INFERRED: polys within an XZ radius
uint32_t     sub_089df70(const Unk_NavMesh* pMesh);                     // INFERRED: size of the mesh blob (end of the grid bits)

// ---------------------------------------------------------------------------
// platform-control.cpp (TU 904), o55-nav-5.  Name PlatformControl from the messages
// ('PlatformControl: MEMORY OVERWRITE! ...'); the struct keeps a placeholder name.
// Object at NdGameObject +0x278.  Offsets [V], roles [I].
// ---------------------------------------------------------------------------
class EntitySpawner;
class NdGameObject;
class Process;

// Polymorphic view of the spawner login-chunk list (EntitySpawner::m_pLoginChunks, unk/level.h):
// slot +0x10 gives a nav mesh (0x8a0446; Unk_NavMeshLoginChunk::vf_10 in nav-mesh-login.cpp),
// slot +0x18 an action pack (0x8a246f).  Slots +0x00/+0x08 are the destructors.
struct Unk_LoginChunkView
{
    virtual void vf_00();
    virtual void vf_08();
    virtual Unk_NavMesh*    vf_10();
    virtual Unk_ActionPack* vf_18();

    Unk_LoginChunkView* m_pNext;   // +0x08 [N 'pNode->m_pNext']
};

struct Unk_PlatformControl
{
    uint32_t          m_sig1;          // +0x000 [N 'm_sig1 == kSignatureWord'] 0x504c4154
    uint32_t          pad_004;
    Unk_ProcessHandle m_hOwner;        // +0x008 [V] platform process ('pSelf' assert, 0x8a2b18)
    Unk_ProcessHandle m_hRiders[0x40]; // +0x018 [V] riders ('platform %s is full of riders!')
    Unk_NavMeshArray  m_navMeshes;     // +0x418 [N 'm_navMeshes.size() <= kMaxNavMeshesPerPlatform']
    RigidBodyHandle   m_hBody;         // +0x428 [V] platform body (ToBody 0x8a2b7a)
    uint32_t          m_sig2;          // +0x438 [N 'm_sig2']
    uint32_t          pad_43c;
};
static_assert(__builtin_offsetof(Unk_PlatformControl, m_sig2) == 0x438, "platform signature");

void         sub_08a0350(const Unk_PlatformControl* self);                // Validate [string-evidence]
bool         sub_08a0420(const EntitySpawner* pSpawner);                  // INFERRED: a login chunk carries a nav mesh
void         sub_08a0470(Unk_PlatformControl* self);                      // INFERRED: constructor
void         sub_08a1390(Unk_PlatformControl* self, Unk_ActionPack* pAp, uint32_t bindSpawnerId, bool quiet); // RegisterActionPack [string-evidence]
void         sub_08a1570(Unk_PlatformControl* self, int64_t delta, uintptr_t lo, uintptr_t hi);  // INFERRED: relocate
void         sub_08a15a0(Unk_PlatformControl* self, NdGameObject* pObj);  // Destroy [string-evidence]
void         sub_08a19a0(Unk_PlatformControl* self, Process* pRider);     // INFERRED: add a rider
void         sub_08a1c00(Unk_PlatformControl* self, Process* pRider);     // INFERRED: remove a rider
bool         sub_08a1cd0(const Unk_PlatformControl* self);                // INFERRED: has a nav mesh
void         sub_08a1d10(Unk_PlatformControl* self);                      // empty
Locator      sub_08a1d20(const Unk_PlatformControl* self);                // INFERRED: owner locator (identity without)
void         sub_08a22d0(const Unk_PlatformControl* self, Unk_FindNavMeshParams* pParams);  // sub_08859a0 over m_navMeshes
uint32_t     sub_08a22e0(const Unk_PlatformControl* self, Unk_ActionPack** pOut, uint32_t maxOut, uint32_t typeMask);
void         sub_08a2430(Unk_PlatformControl* self, NdGameObject* pObj);  // INFERRED: unregister the object's platform packs
void         sub_08a24a0(Unk_PlatformControl* self, NdGameObject* pObj);  // INFERRED: re-register them
uint32_t     sub_08a2730(Unk_PlatformControl* self, NdGameObject* pObj, Unk_ActionPack** pOut, int32_t maxOut);
void         sub_08a27b0(Unk_PlatformControl* self, NdGameObject* pObj, bool enable);
Locator      GetActionPackRegistrationLocWs(const Unk_PlatformControl* self, const Unk_ActionPack* pAp);
void         RegisterActionPackAt(Unk_PlatformControl* self, Unk_ActionPack* pAp, const BoundFrame* pFrame,
                                  uint32_t bindSpawnerId, bool quiet);

// Callees outside this TU (o55-nav-5).
bool           sub_0877980(const Unk_ActionPack* pAp);   // action-pack.cpp: the manager maps m_mgrId back to the pack (registered)
EntitySpawner* sub_08789d0(const Unk_ActionPack* pAp);   // action-pack.cpp: spawner field_b0 of m_pLevel (NULL without level)
void           sub_08841e0(Unk_NavMesh* pMesh);          // nav-mesh.cpp (signature from the DB)
void           sub_08738d0(const EntitySpawner* pSpawner, const char* fmt, ...);   // TU 875 (no path): spawner message

// nav-mesh-handle.cpp (TU 897), declared by o55-gai-3 for search-map.cpp: poly handle -> owning mesh.
Unk_NavMesh* sub_08991b0(const NavPolyHandle* self);

// nav-mesh.cpp (TU 884), declared by o55-nav-6 for action-pack.cpp; same prototypes as the definitions.
void ValidateRegisteredActionPacks(const Unk_NavPoly* self);                  // 0x883e20
void RegisterActionPack(Unk_NavPoly* self, Unk_ActionPack* pActionPack);      // 0x883eb0
bool sub_0883fe0(Unk_NavPoly* self, Unk_ActionPack* pActionPack);             // 0x883fe0 unregister

// nav-path-find.cpp (TU 889), o55-nav-6.
uint32_t sub_088dd00(NavPolyHandle* pOutPolys, Unk_Vec4* pOutPos, uint32_t maxOut,
                     const Unk_ReachablePolysParams* pParams);   // INFERRED: synchronous reachable-poly search
float    sub_088e430(const void* pCtx, const Unk_Vec4& a, const Unk_Vec4& b);   // distance a..b (search cost callback, 0x88adb6)
// Debug options block (bss; ss-menu.cpp declares the same symbol): +0xbc selects the open list
// of the path searches (0 linear list, 1 binary heap).  [V 0x888db1]
extern uint8_t g_15207a0[];

// ---------------------------------------------------------------------------
// traversal-action-pack.cpp (TU 891).  Appended by o55-nav-7.  Class name TraversalActionPack
// from the destructor's assert function name '~TraversalActionPack' and the messages
// 'TraversalActionPack::UpdateNavDest: ...' [string-evidence].  Type kTraversalActionPack;
// vtable vt_14e5e70 (31 slots, the base layout; 20 overridden).  A traversal links the pack's
// registered poly (base +0x90) to a destination poly (+0x188) through two path nodes
// (m_pathNodeIds [N]).  Offsets [V], roles [I] unless noted.
// ---------------------------------------------------------------------------
#include "unk/feature.h"   // Unk_FeatureEdgeRef

// Spawn description of a traversal pack (0x80 bytes; constructor 0x88fd50).  Read by the
// constructor 0x88fee0 and refilled by the spawn hook g_167b4c8 in vf_e8 (0x8940d0).
struct Unk_TapSpawnInfo
{
    Locator  m_loc;            // +0x00 [V] -> TraversalActionPack::m_locSpawnerLs; rotation (0,0,0,1)
    Unk_Vec4 m_offset;         // +0x20 [V] -> Unk_ActionPack::m_offset
    Unk_Vec4 field_30;         // +0x30 [V] -> +0x150
    Unk_Vec4 field_40;         // +0x40 [V] -> +0x160
    uint32_t field_50;         // +0x50 [V] -> +0x190
    uint32_t m_mutexNameId;    // +0x54 [V] -> +0xbc
    uint32_t m_spawnerId;      // +0x58 [V] -> Unk_ActionPack::field_b0
    uint32_t field_5c;         // +0x5c [V] -> +0x198
    uint32_t field_60;         // +0x60 [V] -> +0x19c
    uint8_t  field_64;         // +0x64 [V] -> +0x1a0
    uint8_t  field_65;         // +0x65 [V] -> +0x1a1
    uint8_t  pad_66[2];
    float    field_68;         // +0x68 [V] -> +0x178
    float    field_6c;         // +0x6c [V] -> +0x170
    float    field_70;         // +0x70 [V] -> +0x174
    float    m_usageTime;      // +0x74 [V] -> +0xb8
    uint32_t pad_78;           //       never written by the constructor
    uint16_t m_flag0 : 1;      // +0x7c bits 0..13 [V] -> the +0x1a4 bits 0, 2..11, 13, 14, 17
    uint16_t m_flag1 : 1;
    uint16_t m_flag2 : 1;
    uint16_t m_flag3 : 1;
    uint16_t m_flag4 : 1;
    uint16_t m_flag5 : 1;
    uint16_t m_flag6 : 1;
    uint16_t m_flag7 : 1;
    uint16_t m_flag8 : 1;
    uint16_t m_flag9 : 1;
    uint16_t m_flag10 : 1;
    uint16_t m_flag11 : 1;
    uint16_t m_flag12 : 1;
    uint16_t m_flag13 : 1;
    uint16_t pad_7c_14 : 2;

    Unk_TapSpawnInfo();        // 0x88fd50
};

// Spawn hook (bss pointer, called by vf_e8 when set): fills the info for a spawner; argument
// roles [I] from the registers at 0x89416a (rdi info, rsi spawner, edx mutex name id or 0,
// ecx +0x19c), bool result [V].
typedef bool (*Unk_TapSpawnInfoFn)(Unk_TapSpawnInfo* pInfo, EntitySpawner* pSpawner, uint32_t mutexNameId,
                                   uint32_t value19c);
extern Unk_TapSpawnInfoFn g_167b4c8;

class TraversalActionPack : public Unk_ActionPack
{
public:
    TraversalActionPack();                                                    // 0x88fd90
    TraversalActionPack(const BoundFrame& frame, class Level* pLevel, const Unk_TapSpawnInfo& info);   // 0x88fee0

    virtual ~TraversalActionPack();                       // +0x00 0x8903d0 [N], +0x08 deleting 0x890630
    virtual void vf_20();                                 // +0x20 0x8926b0 empty
    virtual uint32_t vf_28() const;                       // +0x28 0x891d80 string id of the traversal kind
    virtual const char* vf_38() const;                    // +0x38 0x8922d0 status text
    virtual void* vf_40() const;                          // +0x40 0x894ab0 field_1b8
    virtual void vf_48(void* p);                          // +0x48 0x894ac0
    virtual void vf_50();                                 // +0x50 0x8937d0 unregister (under the nav-mesh lock)
    virtual bool TryRegisterSelf(const Unk_ApRegisterParams& params);   // +0x58 0x893770
    virtual bool RegisterSelfToNavPoly(Unk_NavPoly* pPoly);             // +0x60 0x8936a0
    virtual Locator vf_68();                              // +0x68 0x894ad0 m_locSpawnerLs
    virtual bool vf_98(bool checkBlocked);                // +0x98 0x8944a0
    virtual bool vf_a0(Process* pProcess);                // +0xa0 0x8946a0
    virtual bool vf_b8(Process* pProcess);                // +0xb8 0x8948b0
    virtual void vf_c0(Process* pProcess);                // +0xc0 0x894a00
    virtual void vf_c8(bool enable);                      // +0xc8 0x893dc0
    virtual void vf_d0();                                 // +0xd0 0x894080
    virtual void vf_d8();                                 // +0xd8 0x8940a0
    virtual void vf_e0(const uint32_t* p);                // +0xe0 0x8940c0 AdjustGameTime: m_lastUseTick += *p
    virtual void vf_e8(EntitySpawner* pSpawner);          // +0xe8 0x8940d0

    void       RemovePathNodes();                                     // 0x8904c0 [string-evidence]
    void       AddPathNodes(const Unk_Vec4& p0, const Unk_Vec4& p1);  // 0x893100 [string-evidence]
    bool       sub_0890650() const;
    Unk_Vec4   sub_0891040();
    BoundFrame sub_0891390();
    void       sub_08918a0(const Locator& locWs, const Unk_Vec4& p);
    const char* sub_0891a60() const;
    Unk_NavPoly* sub_0891ae0() const;
    Unk_Vec4   sub_0891c20();
    bool       sub_0891df0() const;
    bool       sub_0891e00() const;
    bool       sub_0891e90();                                         // not reconstructed
    bool       sub_0892400() const;
    bool       sub_0892470() const;
    bool       sub_0892680() const;
    int32_t    sub_08926c0() const;
    void       sub_0892700(Process* pProcess);
    void       sub_0892720(Process* pProcess);
    bool       sub_0892a30() const;
    bool       GetEdgeVerts(Unk_Vec4* pOut0, Unk_Vec4* pOut1, Unk_Vec4* pEdge0, Unk_Vec4* pEdge1, float offset); // 0x893880 [string-evidence]
    void       sub_0893bf0(bool blocked);
    void       sub_0893c70();
    void       sub_0893fe0(float cost);
    bool       sub_0894610(Process* pProcess) const;
    bool       sub_08947d0(Process* pProcess);
    bool       sub_0894940() const;
    void       sub_08949c0(Process* pProcess);
    bool       sub_08949e0();
    void       sub_0894a90();

    float                m_usageTime;      // +0xb8 [V] seconds (x300 ticks) before the pack is free again
    uint32_t             m_mutexNameId;    // +0xbc [V] key of the action-pack mutex (0x896290)
    Unk_ActionPackMutex* m_pMutex;         // +0xc0 [V]
    uint64_t             pad_c8;
    BoundFrame           m_destFrame;      // +0xd0 [V] frame of the destination (rebound to a platform by UpdateNavDest)
    Locator              m_locSpawnerLs;   // +0x130 [V] pack locator relative to its spawner (0x8918a0, 0x8940d0)
    Unk_Vec4             m_destOffset;     // +0x150 [V] destination point, m_destFrame space
    Unk_Vec4             field_160;        // +0x160 [V] subtracted from m_destOffset (0x891390, 0x893880)
    float                m_cost;           // +0x170 [V] path-node cost (0x893c70)
    float                m_extraCost;      // +0x174 [V] added when 0x891e90 holds
    float                field_178;        // +0x178 [V]
    uint32_t             pad_17c;
    Unk_NavMeshHandle    m_hDestMesh;      // +0x180 [V]
    NavPolyHandle        m_hDestPoly;      // +0x188 [V]
    uint32_t             field_190;        // +0x190 [V]
    uint32_t             field_194;        // +0x194 [V] spawner property 0xc66656d8 (string id)
    uint32_t             field_198;        // +0x198 [V] path-node argument
    uint32_t             field_19c;        // +0x19c [V] passed to the spawn hook
    uint8_t              field_1a0;        // +0x1a0 [V] path-node argument; bit index into a nav-character mask (0x89257c)
    uint8_t              field_1a1;        // +0x1a1 [V] path-node argument
    uint8_t              pad_1a2[2];
    uint32_t             m_bit0 : 1;       // +0x1a4 bit 0 [V] UpdateNavDest computes m_height
    uint32_t             m_bit1 : 1;       //        bit 1 [V] set by the spawn constructor; tested by 0x8969e0
    uint32_t             m_bit2 : 1;
    uint32_t             m_bit3 : 1;       //        bits 3..5 [V] kind (vf_28)
    uint32_t             m_bit4 : 1;
    uint32_t             m_bit5 : 1;
    uint32_t             m_bit6 : 1;       //        bits 6, 7 [V] spawner property 0xcb7c8b47 kept in field_258
    uint32_t             m_bit7 : 1;
    uint32_t             m_bit8 : 1;
    uint32_t             m_bit9 : 1;
    uint32_t             m_bit10 : 1;
    uint32_t             m_bit11 : 1;
    uint32_t             m_briefReserved : 1;   // bit 12 [V] 'brief-reserved' (0x89236f)
    uint32_t             m_bit13 : 1;
    uint32_t             m_bit14 : 1;
    uint32_t             m_bit15 : 1;
    uint32_t             m_bit16 : 1;      //        bit 16 [V] spawner property 0x78ad909e; character check (0x894669)
    uint32_t             m_bit17 : 1;      //        bit 17 [V] pass m_mutexNameId to the spawn hook
    uint32_t             pad_1a4_18 : 6;
    uint8_t              pad_1a7;          // +0x1a7 [I] the flags are read as a 16-bit + 8-bit pair (0x161e04), so a byte follows them
    float                m_height;         // +0x1a8 [V] height of the destination above m_destOffset (UpdateNavDest)
    uint16_t             m_pathNodeIds[2]; // +0x1ac [N 'm_pathNodeIds[0] == NavPathNodeMgr::kInvalidNodeId']
    int32_t              m_lastUseTick;    // +0x1b0 [V] frame tick (g_1524a70.field_18 +0x58)
    uint32_t             pad_1b4;
    void*                field_1b8;        // +0x1b8 [V] vf_40 / vf_48
    Unk_ProcessHandle    m_hUser;          // +0x1c0 [V] process handle (0x894940)
    BoundFrame           field_1d0;        // +0x1d0 [V] copy of m_frame (0x8902ab)
    Unk_Vec4             field_230;        // +0x230 [V] copy of m_destOffset
    Unk_FeatureEdgeRef   m_edge;           // +0x240 [V] edge of the traversal (GetEdgeVerts)
    uint64_t             field_258;        // +0x258 [V] sub_08eb3d0 of a spawner property (0x89034d)
};

// Free functions of the TU (sub_0891af0, sub_0892740, sub_0892aa0 = UpdateNavDest [string-evidence]
// and sub_0893550 are declared above with the prototypes their callers use).
Unk_Vec4     sub_0891b00(BoundFrame* pFrame, const Unk_Vec4& p, float height);
void         sub_0893040(BoundFrame* pFrame, const Unk_Vec4& offset, Unk_FindNavMeshParams* pParams);
bool         sub_08935a0(const Unk_ApRegisterParams& params, BoundFrame* pFrame, Unk_NavPoly** ppPoly);

// nav-character.cpp (TU 874), not reconstructed: checked downcast to NavCharacter (bit
// g_167af58 +0x14 of the type record), NULL otherwise.  [V 0x866f70]
class NdGameObject;
NdGameObject* sub_0866f70(Process* pProcess);

// ---------------------------------------------------------------------------
// nav-control.cpp (TU 902).  Appended by o55-nav-8.  The object NavCharacter (nav-character.cpp
// TU 874) allocates with operator new(0x90) at 0x867c0b and keeps at +0x5f8 (0x867c3c); the
// placeholder name is the one animaction-controller.cpp uses for its 'm_pNavControl'.
// Offsets [V], roles [I] unless noted.
// ---------------------------------------------------------------------------
struct Unk_Bitmap2dRay;            // unk/ndlib-util.h

// 4-byte flag block at +0x50, copied as one dword by 0x89ebc0.
struct Unk_NavControlFlags
{
    uint16_t m_bits;               // +0x0 [V] 0x71 in the constructor; bit 14 saved/restored by 0x89f1f0
    uint8_t  field_2;              // +0x2 [V] 0 in the constructor
    uint8_t  field_3;              // +0x3
};

struct Unk_NavControl              // 0x90 bytes
{
    Unk_NavControl();                                                          // 0x89df80
    void     sub_089e040(int64_t delta, uintptr_t lo, uintptr_t hi);           // INFERRED: relocate (o55-nav-9)

    void     sub_089e0a0(Unk_NavMesh* pMesh);                                  // INFERRED: set the mesh (ref counts +0x10c)
    bool     sub_089e140(const Unk_Vec4& from, const Unk_Vec4& to) const;      // ray over map grid 3 clear
    bool     sub_089e190() const;
    void     sub_089e1c0(NavMap* pMap);
    void     sub_089e1d0(Unk_NavMesh* pMesh);                                  // set the mesh, clear the poly
    void     sub_089e270(const Unk_NavPoly* pPoly);                            // set the poly and its mesh
    void     SetPathYThreshold(float thresh);                                  // 0x89e340 [string-evidence]
    void     sub_089e3a0(float f);
    void     sub_089e3b0(float f);
    int32_t  sub_089e3c0(float radius) const;                                  // INFERRED: radius class index
    float    sub_089e410(float radius, int32_t down) const;
    float    sub_089e470(float radius) const;
    void     sub_089e500(float radius);
    void     sub_089e5e0(int32_t index);
    void     sub_089ebc0(const Unk_NavControlFlags& flags);
    // 0x89ebd0 is not reconstructed.  UNRESOLVED: parameter types (abi: six register
    // arguments, the 7th a pointer to a mesh handle; callers 0x89f1f0 / 0x89f280 pass NULLs).
    void     sub_089ebd0(void* p1, void* p2, void* p3, void* p4, uint32_t a5, const Unk_NavMeshHandle* pMesh);
    uint32_t sub_089f110(const Unk_Vec4& pos, NavPolyHandle* pOut, uint32_t maxOut, float radius) const;
    void     sub_089f1f0(void* p1);
    void     sub_089f280(void* p1);
    void     sub_089f2e0();
    bool     sub_089f300(struct Unk_NavMapPath* pOut);                         // INFERRED: NavMap::sub_0886e10 or false (o55-nav-9)
    Unk_Vec4 sub_089f320(const Unk_Vec4& pos) const;                           // INFERRED: nearest point on the mesh
    uint32_t sub_089f3a0(const Unk_Vec4& pos, uint32_t typeMask, Unk_ActionPack** pOut, uint32_t maxOut, float radius) const;
    uint32_t sub_089f480(const Unk_Vec4& pos, Unk_ActionPack** pOut, uint32_t maxOut, float radius) const;
    uint32_t sub_089f550(const Unk_Vec4& pos, uint32_t type, Unk_ActionPack** pOut, uint32_t maxOut, float radius) const;
    bool     sub_089f670(const Unk_Vec4& from, const Unk_Vec4& to) const;      // ray over map grid 1 clear
    bool     sub_089f6c0(const Unk_Vec4& from, const Unk_Vec4& to) const;      // ray over map grid 0 clear
    bool     sub_089f710(const Unk_Vec4& from, const Unk_Vec4& to) const;      // ray over (~grid 0 & grid 1) clear
    bool     sub_089f900(const Unk_Vec4& pos) const;                           // grid 1 bit at pos
    bool     sub_089f960(const Unk_Vec4& pos) const;                           // grid 0 bit at pos
    bool     sub_089f9c0(const Unk_Vec4& pos, Unk_Vec4* pOut, float radius) const;
    bool     sub_089fa10(const Unk_Vec4& pos, Unk_Vec4* pOut, float radius) const;
    void     sub_089fa60(Unk_Bitmap2dRay* pRay) const;
    void     sub_089fa90(Unk_Bitmap2dRay* pRay) const;
    void     sub_089fab0(Unk_Bitmap2dRay* pRay) const;
    void     sub_089fad0(Unk_Bitmap2dRay* pRay) const;
    bool     sub_089ff00(Unk_PathFindResults* pResults, Unk_PathFindResults* pOut) const;  // INFERRED: wait, copy out (o55-nav-9)

    Unk_NavMeshHandle m_hMesh;          // +0x00 [V]
    Unk_NavId         m_hPoly;          // +0x08 [V] NavPolyHandle id (NavPolyHandle has no default constructor)
    uint32_t          m_meshNameId;     // +0x10 [V] Unk_NavMesh::m_nameId (not set by the constructor)
    uint32_t          m_meshLevelNameId;// +0x14 [V] Unk_NavMesh::m_levelNameId
    float             m_pathYThreshold; // +0x18 [V] 2.0f ('SetPathYThreshold', 'thresh > 0.f')
    float             field_1c;         // +0x1c [V] 3.0f
    float             field_20;         // +0x20 [V] 0.0f
    float             field_24;         // +0x24 [V] radius from sub_089e470
    uint32_t          field_28;         // +0x28 [V] g_1133080 (the "any" bind-spawner id)
    uint32_t          field_2c;         // +0x2c [V] -1
    uint32_t          field_30;         // +0x30 [V] -1
    uint8_t           field_34;         // +0x34 [V] 0; shift count (1 << field_34)
    uint8_t           field_35_0 : 1;   // +0x35 bit 0 [V] 1
    uint8_t           field_35_1 : 1;   // +0x35 bit 1 [V] 1
    uint8_t           field_35_2 : 1;   // +0x35 bit 2 [V] 0
    uint8_t           pad_35_3 : 5;
    uint8_t           pad_36[2];
    uint32_t          field_38;         // +0x38 [V] 0
    uint8_t           pad_3c[4];
    Unk_Vec4          field_40;         // +0x40 [V] zero
    Unk_NavControlFlags m_flags;        // +0x50 [V]
    int32_t           field_54;         // +0x54 [V] radius class index (sub_089e3c0)
    float             field_58;         // +0x58 [V] radius
    uint8_t           pad_5c[4];
    uint64_t          field_60;         // +0x60 [V] 0
    uint32_t          field_68;         // +0x68 [V] 0
    uint8_t           pad_6c[4];
    uint64_t          field_70;         // +0x70 [V] 0
    uint32_t          field_78;         // +0x78 [V] 0
    uint8_t           pad_7c[4];
    NavMap*           m_pNavMap;        // +0x80 [V] set by sub_089e1c0 (0x867c46)
    uint8_t           pad_88[8];
};

// Radius classes (.data): g_1520898 entries of g_1520870 in map cells.  [V 0x89e3c0]
extern float   g_1520870[];
extern int32_t g_1520898;

// nav-mesh-util.cpp (TU 886), not reconstructed: action packs of the polys reachable from
// params.m_pos (0x885ef0 reads +0x00..+0x48 and calls sub_088dd00).
uint32_t sub_0885ef0(Unk_ActionPack** pOut, uint32_t maxOut, const Unk_ApSearchParams* pParams);

// ---------------------------------------------------------------------------
// Appended by o55-gagt-1 for t1ps4 ai/agent/npc-snapshot.cpp (TU 107).
// Value built by nav-control.cpp 0x89faf0 from a nav control and a nav character, and kept in
// the NpcSnapshot at +0xc30 (0x2b0 bytes).  Name UNRESOLVED (placeholder by the builder's
// address).  Offsets [V 0x89faf0 writes; 0xc5e20 / 0xc67e0 member-wise copies], roles [I].
// The copies move the Unk_Vec4 members one by one and the plain runs as blocks, skipping the
// alignment holes (+0x04, +0x1b4, +0x1f8, +0x264, +0x28c), which this layout reproduces.
// ---------------------------------------------------------------------------
struct Unk_089faf0Sub                   // +0x200 block: 0x64 bytes of data, 0x70 with padding
{
    Unk_Vec4 field_00;                  // +0x00 [V] (nav character slot +0x9c8 output)
    Unk_Vec4 field_10;                  // +0x10 [V]
    uint8_t  field_20[0x44];            // +0x20 [V] copied as one block
};

struct Unk_089faf0
{
    uint32_t       m_magic;             // +0x000 [V] 0xdeadbea7
    Locator        m_parentSpace;       // +0x010 [V] *pParentSpace
    Unk_Vec4       m_pos;               // +0x030 [V] first position argument
    Unk_NavId      m_hPoly;             // +0x040 [V] first NavPolyHandle argument
    Unk_NavId      m_hMesh;             // +0x048 [V] null, then the nav control's m_hMesh
    Unk_Vec4       field_50;            // +0x050 [V] nav character slot +0x9d8 result
    Unk_Vec4       field_60;            // +0x060 .. +0x0ef: nine vectors (copied one by one)
    Unk_Vec4       field_70;
    Unk_Vec4       field_80;
    Unk_Vec4       field_90;
    Unk_Vec4       field_a0;
    Unk_Vec4       field_b0;
    Unk_Vec4       field_c0;
    Unk_Vec4       field_d0;
    Unk_Vec4       field_e0;
    uint8_t        field_f0[0xc0];      // +0x0f0 copied as one block
    uint32_t       field_1b0;           // +0x1b0 [V] 0
    Unk_Vec4       field_1c0;           // +0x1c0
    uint64_t       field_1d0;           // +0x1d0
    void*          field_1d8;           // +0x1d8 [V] nav character slot +0x9d0(1)
    float          field_1e0;           // +0x1e0 [V] nav character slot +0x9e0(1)
    uint32_t       field_1e4;           // +0x1e4 [V] nav control field_58
    uint32_t       field_1e8;           // +0x1e8 [V] nav control +0x18
    uint32_t       field_1ec;           // +0x1ec [V] nav control +0x1c
    uint32_t       field_1f0;           // +0x1f0 [V] nav control +0x24
    int32_t        field_1f4;           // +0x1f4 [V] -1
    Unk_089faf0Sub field_200;           // +0x200 [V]
    uint32_t       field_270;           // +0x270 [V] nav control +0x28
    uint32_t       field_274;           // +0x274 [V] nav control +0x2c
    uint32_t       field_278;           // +0x278 [V] nav control +0x30
    uint32_t       field_27c;           // +0x27c [V] 1 << nav control +0x34
    uint8_t        field_280;           // +0x280 [V] 1
    uint8_t        field_281;           // +0x281 [V] 1
    uint8_t        field_282;           // +0x282 [V] flag bits
    uint8_t        field_283;           // +0x283 [V] g_15207a0 +0x5c
    int32_t        field_284;           // +0x284 [V] 0, 1 or 2
    float          field_288;           // +0x288 [V] FLT_MAX
    Unk_Vec4       field_290;           // +0x290 [V] second position argument
    Unk_NavId      field_2a0;           // +0x2a0 [V] second NavPolyHandle argument
    Unk_NavId      field_2a8;           // +0x2a8 [V] null

    // Default construction as inlined in NpcSnapshot::NpcSnapshot (0xc6ca9..0xc6d1a): the four
    // ids null (index, poly, unique in that store order) and +0x1f4 = -1. [V]
    Unk_089faf0()
    {
        m_hPoly.m_index = 0;
        m_hPoly.m_iPoly = 0;
        m_hPoly.m_unique = 0;
        m_hMesh.m_index = 0;
        m_hMesh.m_iPoly = 0;
        m_hMesh.m_unique = 0;
        field_1f4 = -1;
        field_2a0.m_index = 0;
        field_2a0.m_iPoly = 0;
        field_2a0.m_unique = 0;
        field_2a8.m_index = 0;
        field_2a8.m_iPoly = 0;
        field_2a8.m_unique = 0;
    }
};

// nav-control.cpp (TU 902), not reconstructed.  rsi is the nav control (it reads its +0x00,
// +0x18..+0x34, +0x38, +0x58), so this is probably a const member of Unk_NavControl [I]; the
// two handles arrive on the stack. [V abi 0x89faf0]
class Process;
Unk_089faf0 sub_089faf0(const Unk_NavControl* pCtrl, const Locator& parentSpace, Process* pNavChar,
                        const Unk_Vec4& pos, const Unk_Vec4& pos2, NavPolyHandle hPoly, NavPolyHandle hPoly2);

// ---------------------------------------------------------------------------
// Cover action packs (TU 905, no path; type Unk_ActionPack::kCoverActionPack).  Appended by
// o55-gagt-2 for t1ps4 ai/agent/npc-action-pack-util.cpp (TU 108).  Class name placeholder (the
// type name "CoverActionPack" is only the name of the type value).  vtable vt_14e5f68; 0x180 bytes
// [V: the stack copy in 0xc8470 spans 0x180 bytes].  Offsets [V 0x8a3420], roles [I].
// ---------------------------------------------------------------------------
// Constructor argument (0x10 bytes, copied field by field by 0x8a3420).
struct Unk_CoverApInfo
{
    uint32_t field_00;   // +0x00 [V] -> +0xb8
    uint32_t field_04;   // +0x04 [V] -> +0xbc
    float    field_08;   // +0x08 [V] -> +0xc0 (1.0 at 0xc8494)
    uint32_t m_kind;     // +0x0c [V] -> +0xc4
};

class Unk_CoverActionPack : public Unk_ActionPack
{
public:
    Unk_CoverActionPack(const BoundFrame& frame, class Level* pLevel, const Unk_CoverApInfo& info,
                        uint32_t id);                       // 0x8a3420 (base ctor 0x877740, offset 0x1135e90)
    Unk_CoverActionPack(const BoundFrame& frame, class Level* pLevel, const Unk_CoverApInfo& info,
                        uint32_t id, float f);              // 0x8a34d0 (float position in the list [I])

    uint32_t field_b8;      // +0xb8 [V] info.field_00
    uint32_t field_bc;      // +0xbc [V] info.field_04
    float    field_c0;      // +0xc0 [V] info.field_08
    uint32_t m_kind;        // +0xc4 [V] info.m_kind: 0..3 pick a corner point (0xc7e40); 2..4 / 0..1 test
                            //           configuration bits 0x08 / 0x10 (0xc7560)
    uint64_t field_c8;      // +0xc8 [V] -1
    uint32_t field_d0;      // +0xd0 [V] id argument
    uint8_t  pad_d4[0xc];
    Unk_Vec4 field_e0;      // +0xe0 [V] set by sub_08a4530
    Unk_Vec4 field_f0;      // +0xf0 [V] set by sub_08a4530
    uint8_t  field_100;     // +0x100 [V] 0 in the constructor, 1 in sub_08a4530
    uint8_t  pad_101[0x5f];
    uint64_t field_160;     // +0x160 [V] 0
    uint32_t field_168;     // +0x168 [V] 0
    uint32_t pad_16c;
    uint32_t field_170;     // +0x170 [V] 0
    uint8_t  pad_174[0xc];
};

// Five vectors written by sub_08a6f10: four planes tested with dot products > 0 and a weight
// vector (0xc7560).  [V offsets]
struct Unk_CoverPlanes
{
    Unk_Vec4 m_planes[4];   // +0x00 [V]
    Unk_Vec4 field_40;      // +0x40 [V]
};
// pDef: the NPC's +0x3bc block (type UNRESOLVED).  Tail-calls 0x8a68f0(pOut, pDef, m_kind). [V]
void         sub_08a6f10(const Unk_CoverActionPack* pAp, Unk_CoverPlanes* pOut, const void* pDef);
// Finds the poly under the pack (params as for TryRegisterSelf); returns it (NULL when none), stores the
// pack position, the mesh and the poly through the optional pointers. [V 0x8a38eb]
Unk_NavPoly* sub_08a3650(const Unk_ActionPack* pAp, const Unk_ApRegisterParams& params, Unk_Vec4* pPos,
                         Unk_NavMesh** ppMesh, Unk_NavPoly** ppPoly);
// Stores a, b at +0xe0 / +0xf0, sets +0x100, tail-calls 0x8a4560. [V]
void         sub_08a4530(Unk_CoverActionPack* pAp, const Unk_Vec4& a, const Unk_Vec4& b);

// ---------------------------------------------------------------------------
// t1ps4 game/nav/nav-game-util.cpp (TU 391).  Appended by o55-gmisc-1.  Roles [I].
// ---------------------------------------------------------------------------
struct Unk_Zone;   // unk/region.h
// Random point of the zone (up to `count` tries) that has a nav mesh within 0.5 and lies in the
// zone: *pOut = the nearest nav-mesh position.  pParentSpace is not read.  [V 0x374d10]
bool sub_0374d10(Unk_Vec4* pOut, Unk_Zone* pZone, const Locator* pParentSpace, int32_t count);
// Same search; *ppOut = the poly found.  [V 0x374f10]
bool sub_0374f10(Unk_NavPoly** ppOut, Unk_Zone* pZone, const Locator* pParentSpace, int32_t count);
// Random point in a 36-degree sector in front of the camera, minR..maxR from *pCenter (in the
// space pSpace), with a nav mesh within 0.5: *pOut = nearest position in pSpace.  [V 0x375100]
bool sub_0375100(Unk_Vec4* pOut, const Unk_Vec4* pCenter, const Locator* pSpace, int32_t count,
                 float minR, float maxR);
struct Unk_DMenu;
void NavMeshMgrPopulateSelectionMenu(Unk_DMenu* pMenu);   // 0x375780 [string-evidence]
// Nearest action pack of `type` reachable around *pPos (radius 2, 4, .. 10), optionally only
// those pProcess may use; falls back to the action-pack manager when no mesh is there.  [V 0x3759a0]
Unk_ActionPack* sub_03759a0(Process* pProcess, uint32_t type, const Unk_Vec4* pPos, bool checkReserved);
// Debug display options (bss, one bool each), read by the nav debug menu 0x375390.  [V]
extern bool g_167b408[0x14];
// Game debug options block (bss); byte +3 is the 'Display Cover AP Feature Details' bool of
// 0x375390.  nd-prop-control.cpp keeps a file-local struct view of the same symbol (byte +4);
// UNRESOLVED: the block's real type.  [V 0x3755d1]
extern uint8_t g_167b120[];

// nav-character.cpp (TU 874), not reconstructed: a locator of the NavCharacter (sret; built from
// its parent space and +0x740/+0x750) [V 0x86bdf0].  Appended by o55-ganim-1 for
// t1ps4/game/anim/gesture-util.cpp, which reads only its position.  Role UNRESOLVED.
Locator sub_086bdf0(NdGameObject* pChar);   // 0x86bdf0

// Appended by o55-gply-7 for player/cover-ap-tracker.cpp (TU 457).  Not reconstructed.
// TU 905: the two end points of a cover pack: +0xe0 / +0xf0 when +0x100 is set (true), else the
// world position of the pack's frame (+0x20) twice (false). [V 0x8a8880]
bool     sub_08a8880(const Unk_CoverActionPack* pAp, Unk_Vec4* pA, Unk_Vec4* pB);
// TU 896: local +Z axis of the pack's frame (+0x20) in world space, sret. [V 0x898be0]
Unk_Vec4 sub_0898be0(const Unk_ActionPack* pAp);

// Appended by o55-gunk-2 for src/unsorted/tu_0099.cpp (TU 99, no path).  The action pack whose
// constructor passes Unk_ActionPack::kTurretActionPack (0x8f360); class name INFERRED from that
// type.  Vtable 0x147e3f8 (31 slots, base layout); overrides: destructor 0x8f5c0 / D0 0x8f5d0,
// vf_20 0x8f510, vf_70 0x8f630, vf_c0 0x8f520, vf_e0 0x8f660.  The base inline virtuals vf_40,
// vf_48, vf_68, vf_90, vf_f0 (0x8f5f0..0x8f670) are defined in tu_0099.cpp.  Size UNRESOLVED
// (no allocation seen; the factory is TU 102 0x92630).
class Unk_TurretActionPack : public Unk_ActionPack
{
public:
    Unk_TurretActionPack(const BoundFrame& frame, class Level* pLevel);   // 0x8f360 [V abi]

    virtual ~Unk_TurretActionPack();              // +0x00 0x8f5c0, +0x08 deleting 0x8f5d0
    virtual void vf_20();                         // +0x20 0x8f510 empty
    virtual Unk_Vec4 vf_70() const;               // +0x70 0x8f630 frame position + (0, 2, 0, 2)
    virtual void vf_c0(Process* pProcess);        // +0xc0 0x8f520 release the turret, then the base vf_c0
    virtual void vf_e0(const uint32_t* p);        // +0xe0 0x8f660 empty (the base asserts)

    Unk_ProcessHandle m_hTurret;                  // +0xb8 [V] in the base's tail padding; the turret
                                                  //   process (set by turret.cpp 0x6af5d0 through 0x8f3c0) [I role]
};
// TU 99: store the handle of pTurret (NULL: cleared) in pAp->m_hTurret.  [V 0x8f3c0]
void sub_008f3c0(Unk_TurretActionPack* pAp, Process* pTurret);

// action-pack-mgr-shared.cpp (TU 903) keeps this class file-local (same name, with its members);
// the member declaration is repeated here so other TUs can call it on g_167b580.  Appended by
// o55-gbeh-5 for behavior-scavenge.cpp (TU 152).  The callers pass the full 32-bit pack type
// (0xac710202 in ecx, 0x1221a8) and the callee zero-extends cl itself (0x8a01b3): the original
// parameter is probably 32-bit (proposal for TU 903's owner) [V]; kept identical to the definition.
class Unk_ActionPackMgrShared
{
public:
    uint32_t FindInRadius(Unk_ActionPack** pOut, uint32_t maxOut, uint8_t type, const Unk_Vec4& pos,
                          float radius);   // 0x8a0130
};

// nav-mesh.cpp (TU 884) 0x8841c0: empty in the image; simple-nav-probe.cpp (TU 116) 0xfc7eb and
// 0xfcc3b call it with (poly, &colour, &colour, 0.0f) [V abi].  INFERRED: a stripped poly debug
// draw.  nav-mesh.cpp defines it without parameters (`void sub_08841c0()`); proposal for its owner:
// give the definition these parameters.  Appended by o55-gai-7.
void sub_08841c0(const Unk_NavPoly* pPoly, const Unk_Vec4& colour0, const Unk_Vec4& colour1, float duration);

// Appended by o55-gai-12 for t1ps4/src/game/ai/action-pack/cinematic-action-pack.cpp (TU 101).
// Class name from the constructor's assert function name 'CinematicActionPack' [string-evidence];
// the constructor passes Unk_ActionPack::kCinematicActionPack.  Size 0x190 (operator new in the
// factory TU 100 0x8f77e).  Vtable 0x147e690 (36 slots: the 31 base slots, then +0xf8..+0x118).
// Overrides: destructor 0x8fba0 / D0 0x8fbf0, vf_18 0x90090, vf_20 0x90060, vf_30 0x90070,
// vf_38 0x8fff0, vf_40 0x909b0, vf_48 0x909c0, vf_50 0x900b0, RegisterSelfToNavPoly 0x90980,
// vf_a0 0x90910, vf_a8 0x903c0, vf_b0 0x903d0, vf_b8 0x904c0, vf_c0 0x90550, vf_e0 0x900e0.
struct Unk_CapDef;   // unk/game-ai.h

// Spawn parameters of a cinematic pack (constructor argument).  [V offsets 0x8f982..0x8fa28]
struct Unk_CapSpawnInfo
{
    BoundFrame   m_frame;         // +0x00 [V] base constructor frame
    Unk_Vec4     m_offset;        // +0x60 [V] base constructor offset
    class Level* m_pLevel;        // +0x70 [V]
    uint32_t     m_spawnerId;     // +0x78 [V]
    uint32_t     m_defId;         // +0x7c [V] -> CinematicActionPack::m_defId
    uint32_t     m_mutexNameId;   // +0x80 [V] key of sub_0896290 (0 none)
    uint32_t     field_84;        // +0x84 [V] -> +0xbc
    float        m_usageTime;     // +0x88 [V] -> +0xc0
    bool         field_8c;        // +0x8c [V] -> bit 0 of +0xc8
    bool         field_8d;        // +0x8d [V] -> bit 1
    bool         field_8e;        // +0x8e [V] -> bit 2
    bool         field_8f;        // +0x8f [V] -> bit 3
    bool         field_90;        // +0x90 [V] -> bit 4
};

class CinematicActionPack : public Unk_ActionPack
{
public:
    CinematicActionPack(const Unk_CapSpawnInfo& info);   // 0x8f970 [string-evidence]

    virtual ~CinematicActionPack();                       // +0x00 0x8fba0, +0x08 deleting 0x8fbf0
    virtual void vf_18();                                 // +0x18 0x90090 reset (users, timer, then the base)
    virtual void vf_20();                                 // +0x20 0x90060 empty
    virtual const char* vf_30() const;                    // +0x30 0x90070 name of the def
    virtual const char* vf_38() const;                    // +0x38 0x8fff0 status text with the mutex user count
    virtual void* vf_40() const;                          // +0x40 0x909b0 m_pUserData
    virtual void vf_48(void* p);                          // +0x48 0x909c0
    virtual void vf_50();                                 // +0x50 0x900b0
    virtual bool RegisterSelfToNavPoly(Unk_NavPoly* pPoly);   // +0x60 0x90980
    virtual bool vf_a0(Process* pProcess);                // +0xa0 0x90910
    virtual bool vf_a8();                                 // +0xa8 0x903c0 any user
    virtual bool vf_b0(const void* pProcess);             // +0xb0 0x903d0 pProcess is a user
    virtual bool vf_b8(Process* pProcess);                // +0xb8 0x904c0 add pProcess as a user
    virtual void vf_c0(Process* pProcess);                // +0xc0 0x90550 remove pProcess from the users
    virtual void vf_e0(const uint32_t* p);                // +0xe0 0x900e0 AdjustGameTime: m_timer += *p
    virtual bool vf_f8() const;                           // +0xf8 0x909d0 bit 4 of +0xc8
    virtual bool vf_100();                                // +0x100 0x906a0
    virtual void vf_108(Process* pProcess);               // +0x108 0x906e0 set the user's done flag
    virtual bool vf_110();                                // +0x110 0x907d0 every def entry's done flag set
    virtual void vf_118(Process* pProcess);               // +0x118 0x90820 clear the user's done flag

    const Unk_CapDef* GetDef() const;                     // 0x8fb80 [string-evidence: assert text 'GetDef()']

    uint32_t             m_numUsers;          // +0xb8 [V] entries used in m_hUsers (base tail padding)
    uint32_t             field_bc;            // +0xbc [V] from the spawn info
    float                m_usageTime;         // +0xc0 [V] seconds, x300 ticks (0x90330)
    uint32_t             m_defId;             // +0xc4 [V] id of sub_0090bf0
    uint8_t              field_c8_0 : 1;      // +0xc8 [V] from the spawn info
    uint8_t              field_c8_1 : 1;      // [V] set: 0x90330 stores -300
    uint8_t              field_c8_2 : 1;
    uint8_t              field_c8_3 : 1;
    uint8_t              field_c8_4 : 1;      // [V] vf_f8; vf_a0 accepts any process with a def entry
    uint8_t              pad_c8_5 : 3;
    Unk_ProcessHandle    m_hUsers[8];         // +0xd0 [V] user processes
    uint32_t             m_userEntry[8];      // +0x150 [V] def entry index of each user
    uint8_t              m_userDone[8];       // +0x170 [V] per user flag (vf_108 / vf_118 / vf_110) [I role]
    int32_t              m_timer;             // +0x178 [V] game-time stamp (0x90330, AdjustGameTime)
    Unk_ActionPackMutex* m_pMutex;            // +0x180 [V]
    void*                m_pUserData;         // +0x188 [V] vf_40 / vf_48
};
