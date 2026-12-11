// Region declarations for callers of shared/src/gamelib/region/region.cpp (TU 834, not
// reconstructed).  NOT an original header.
//
// Owner: o55-gai-1 (first author, for gameplay/ai/zone.cpp TU 870).  Others may append; do not
// reorder existing declarations.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#ifndef UNK_REGION_H
#define UNK_REGION_H

#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"

struct Unk_Region;   // region object (layout below)
class Level;         // unk/level.h

// Region handle (0x20 bytes) [V size: embedded at +0 of the AI zone, whose next member is at
// +0x20].  'm_regionHandle' [N assert text in zone.cpp].  Offsets [V] from 0x8082d0 / 0x808340;
// roles [I].  o55-greg-1 (region.cpp): +0x08 is the region found by name (level-mgr.cpp
// 0x7a0120), +0x10/+0x18 a level handle {region->m_pLevel, Level::m_uniqueId (+0x11c)} that
// validates the cached region (it was described as {region, region +0x11c} before).  The
// getter is const but refreshes the cache, hence `mutable` [I].
struct Unk_RegionHandle
{
    int32_t             m_nameId;    // +0x00 [V] region name id; 0 = none
    uint8_t             pad_04[4];
    mutable Unk_Region* m_pRegion;   // +0x08 [V] cached region (sub_07a0120 result)
    mutable Level*      m_pLevel;    // +0x10 [V] the region's level when cached
    mutable uint32_t    m_levelId;   // +0x18 [V] that level's +0x11c when cached
    uint8_t             pad_1c[4];

    Unk_Region* sub_0808340() const;   // region or NULL; the zone.cpp assert text calls it
                                       // 'm_regionHandle.GetTarget()' [N]
    void        sub_08082d0(int32_t nameId);   // 0x8082d0 set the name and look the region up [I role]
};

float    sub_0805620(Unk_Region* pRegion);   // region.cpp: a height of the region [I from the zone caller]
Unk_Vec4 sub_0807480(Unk_Region* pRegion);   // region.cpp: bounding sphere (w = radius) [I]

// region.cpp (TU 834) and TU 832 (no path), declared by o55-ndfx-1 for
// ndlib/lights/god-ray-emitter.cpp.  Tags of a region are 16-byte entries (Unk_ParamEntry
// layout, unk/level.h): count I16 at region +0x30, array at +0x40 [V 0x806470].
struct Unk_ParamEntry;
// Collect up to max tags whose key is `key` into out[]; returns the count [V 0x806470].
int sub_0806470(Unk_Region* pRegion, const Unk_ParamEntry** out, int max, uint32_t key);
// Region-system object passed as `this` (bss byte object; 0x7ff760 never reads rdi) [V].
extern uint8_t g_1647396[];
// Tags `tagKey` of the regions of kind `kind` (passed on to 0x799dd0) that contain pos
// within `radius`; returns the count [I roles].
int sub_07ff760(void* self, const Unk_ParamEntry** out, int max, const Unk_Vec4* pPos,
                uint32_t kind, uint32_t tagKey, float radius);

// ===========================================================================
// region.cpp (TU 834), appended by o55-greg-1.  Class name 'Region' [N assert text
// 'Region::kScriptCount'] (tag kept: Unk_Region).  Offsets [V] at the addresses given.
// ===========================================================================
class EntitySpawner;           // unk/level.h
struct Unk_LevelHandle;        // unk/level.h {Level*, Level::m_uniqueId}
struct Unk_ProcessHandleRec;   // unk/process.h
class Process;
struct Unk_ScriptLambda;       // unk/script.h
union Unk_ScriptValue;         // unk/script.h

// Control object of a region (Region +0x10): optional process spawned for the region.
// Flag bit-fields in the dword at +0 (0x805200 writes it with a 32-bit read-modify-write;
// 0x8052d0 loads +0 and +4 with one qword load and tests the flag dword with
// `cmp 0x3fffffff; jbe`); level.cpp 0x79d5d0 tests bit 0 and 0x79d900 clears bit 30 through
// byte casts.
struct Unk_RegionControl
{
    uint32_t m_state       : 2;    // +0x00 [V] set to 2 by 0x805200 when the state script's options bit 1 is set; bit 0 tested by level.cpp [I]
    uint32_t m_bits02      : 28;
    uint32_t m_bit30       : 1;    // [V] cleared by level.cpp 0x79d900; blocks spawning (0x8052d0)
    uint32_t m_spawnFailed : 1;    // [V] set when the spawn failed (0x805390), cleared on kill (0x805550) [I name]
    uint32_t m_type;               // +0x04 [V] 0xde420f16 = existing object found by m_id (0x806780),
                                   //       0xf18aaf1b = sound process (0x805390), 0xc013a7cd = state script m_id
    uint32_t              m_id;         // +0x08 [V] object / script id, also spawn-info +0x3c
    uint32_t              pad_0c;
    Unk_ProcessHandleRec* m_hProcess;   // +0x10 [V] spawned / found process
    uint32_t              m_processId;  // +0x18 [V]
};

// Polygon node of a shape (types 1 and 2), 0x70 bytes [V stride, 0x805a60].  Before 0x805a60 runs
// +0x00..+0x3f hold a 4x4 matrix (rows; row 3 = translation); 0x805a60 replaces them in place.
struct Unk_RegionShapeNode
{
    Unk_Vec4 m_pos;         // +0x00 [V] Rotate(conj(m_matRot), -m_matPos): the node frame used by the tests
    Unk_Vec4 m_rot;         // +0x10 [V] conj(m_matRot)
    Unk_Vec4 m_matPos;      // +0x20 [V] matrix translation
    Unk_Vec4 m_matRot;      // +0x30 [V] quaternion of the matrix (sub_0cd1060)
    Unk_Vec4 m_plane;       // +0x40 [V] (third column of the rotation of m_rot, -dot(m_pos, it))
    float    m_corners[4][2];   // +0x50 [V] (x, y) of four corners in the node plane
};

// Shape of a region, singly linked from Region +0x28.
struct Unk_RegionShape
{
    Unk_RegionShape* m_pNext;     // +0x00 [V]
    Unk_Vec4*        m_pSphere;   // +0x08 [V] bounding sphere shared by every shape (0x805a60)
    uint16_t         m_type;      // +0x10 [V] 0 sphere, 1 / 2 polygon nodes, 3 capsule
    uint16_t         m_numNodes;  // +0x12 [V] node count (types 1 / 2)
    uint8_t          pad_14[0xc];
    Unk_Vec4         m_center;    // +0x20 [V] types 0 (w = radius) and 3; node 0 for types 1 / 2
    Unk_Vec4         m_rot;       // +0x30 [V] type 3 rotation
    float            m_radius;    // +0x40 [V] type 3
    float            m_height;    // +0x44 [V] type 3
};
static inline Unk_RegionShapeNode* Unk_RegionNodes(Unk_RegionShape* s)
{
    return (Unk_RegionShapeNode*)&s->m_center;   // nodes start at +0x20 [V]
}

// Script entry (16 bytes), sorted by key: binary search in 0x806ee0.
struct Unk_RegionScript
{
    uint32_t                m_key;      // +0x00 [V] unsigned compare
    uint32_t                pad_04;
    const Unk_ScriptLambda* m_pLambda;  // +0x08 [V] EvalEx(lambda, 0, 0)
};

struct Unk_Region
{
    uint64_t           field_00;     // +0x00 [V] copied to spawn-info +0x30 (0x805390)
    uint32_t           m_nameId;     // +0x08 [V] region id (tag table, level lookup 0x799d50)
    uint8_t            pad_0c[2];
    uint8_t            m_flags;      // +0x0e [V] 0x1 disabled (0x807b90), 0x2 tag-table region (0x805a60),
                                     //       0x8 task condition met (0x8064d0), 0x10 control type 0xde420f16
    uint8_t            pad_0f;
    Unk_RegionControl* m_pControl;   // +0x10 [V]
    EntitySpawner*     m_pSpawner;   // +0x18 [V] parent spawner: locator source (0x807230)
    Level*             m_pLevel;     // +0x20 [V] set by 0x805a60
    Unk_RegionShape*   m_pShapes;    // +0x28 [V]
    int16_t            m_numTags;    // +0x30 [V]
    int16_t            m_numScripts; // +0x32 [V]
    uint32_t           pad_34;
    Unk_RegionScript*  m_pScripts;   // +0x38 [V]
    Unk_ParamEntry*    m_pTags;      // +0x40 [V] values of tags 0x2983e4c9 / 0xada5fcbf are replaced by
                                     //       Unk_RegionTagHandle pointers by LoginRegion
};

// Region tag table (*g_16473a0, 0x5008 bytes [V 0x806070]).  Member names [N assert text
// 'm_numTableEntries < kMaxNumRegionTagTableEntries', 'm_numHandles < kMaxNumRegionTagTableHandles'].
struct Unk_RegionTagRef            // passed by value in one register to 0x8063e0 [V]
{
    uint32_t m_regionId;   // +0x00 [V] name id of the target region
    uint32_t m_index;      // +0x04 [V] its slot in m_regions, 0x400 = not logged in
};
struct Unk_RegionTagHandle
{
    Unk_RegionTagRef m_ref;    // +0x00
    uint32_t         m_self;   // +0x08 [V] own index in m_handles
};
struct Unk_RegionTagTable
{
    Unk_Region*         m_regions[0x400];      // +0x0000 [V]
    uint32_t            m_numTableEntries;     // +0x2000 [N]
    Unk_RegionTagHandle m_handles[0x400];      // +0x2004 [V]
    uint32_t            m_numHandles;          // +0x5004 [N]
};
extern Unk_RegionTagTable* g_16473a0;

// Control (this = Region +0x10).
void      sub_0805200(Unk_RegionControl* p);                       // state-script flag refresh (inline copy, no callers)
Process*  sub_0805250(Unk_RegionControl* p);                       // process of the handle
bool      sub_08052d0(Unk_RegionControl* p);                       // may spawn
Process*  sub_0805390(Unk_RegionControl* p, Unk_Region* pRegion);  // spawn the process
void      sub_0805550(Unk_RegionControl* p, uint32_t kind);        // kill the process (Process::vf_e8(kind))
// Region.
float     sub_0805620(Unk_Region* pRegion);                        // (declared above) local height extent
struct Locator;
void      sub_0805990(Unk_Region* pRegion, Locator* pOut);         // inverse of the region locator
void      sub_0805a20(Unk_Region* pRegion);                        // log out of the tag table when flag 0x2
void      sub_0805a40(Unk_Region* pRegion);                        // log out of the tag table
void      sub_0805a60(Unk_Region* pRegion, Level* pLevel);         // login: bounding sphere, nodes, level bits
bool      sub_0805ff0(Unk_Region* pRegion, uint32_t key, uint32_t* pOut);   // tag as string id
void      sub_0806050(Unk_Region* pRegion);                        // LoginRegion(*g_16473a0, region)
void      sub_0806070();                                           // allocate the tag table
void      LoginRegion(Unk_RegionTagTable* pTable, Unk_Region* pRegion);     // 0x8060c0 [N assert function]
void      sub_08062c0(Unk_RegionTagTable* pTable, Unk_Region* pRegion);     // log out
Unk_Region* sub_08063e0(Unk_RegionTagRef ref);                     // region of a tag reference or NULL
const Unk_ParamEntry* sub_0806410(Unk_Region* pRegion, uint32_t key);       // tag lookup
bool      sub_0806430(Unk_Region* pRegion, uint32_t value);        // has tag 0x10a28888 == value
bool      sub_08064d0(Unk_Region* pRegion);                        // task condition (sets / clears flag 0x8)
bool      sub_08065a0(Unk_Region* pRegion);                        // same test without the flag
bool      sub_0806660(Unk_Region* pRegion);                        // shapes and tag 0xe601ddf1 / 0x12b1cfdb
void      sub_08066b0(Unk_Region* pRegion, Unk_RegionShapeNode** pA, Unk_RegionShapeNode** pB);
float     sub_0806740(Unk_Region* pRegion);                        // tag 0xbbb3b618 as float, 0 default
Process*  sub_0806780(Unk_Region* pRegion);                        // object of a 0xde420f16 control
bool      sub_0806870(Unk_Region* pRegion, Unk_Vec4* pOut);        // average shape point in region space
void      sub_0806ed0(Unk_Region* pRegion);                        // empty
const Unk_ScriptLambda* sub_0806ee0(Unk_Region* pRegion, uint32_t key);    // script by key
Unk_ScriptValue sub_0806f50(Unk_Region* pRegion, uint32_t key, uint32_t unused, uint32_t scriptType); // Eval [N]
Unk_ScriptValue sub_0807170(Unk_Region* pRegion, uint32_t key, uint32_t scriptType);
bool      InRegionScript(uint32_t scriptType);                     // 0x807180 [N]
bool      sub_0807230(Unk_Region* pRegion, Locator* pOut);         // world -> region transform
uint32_t  sub_0807430(Unk_Region* pRegion);                        // tag 0x990eb6f7 as string id
uint32_t  sub_0807d70(Unk_Region* pRegion, const Unk_Vec4* pA, const Unk_Vec4* pB, float tol);  // segment crossing (1 / 2 bits)
bool      sub_0807b90(Unk_Region* pRegion, const Unk_Vec4* pPos, bool* pFlag, bool noLocator,
                      bool allowNoLocator, Unk_Vec4* pOut, float radius);   // point inside
// region-shared.cpp (TU 833): point (region space) inside the shapes; *pFlag cleared first,
// pOut written when non-NULL [V rdx/rcx dataflow 0x8047b0]; roles [I].
bool      sub_08047b0(Unk_Region* pRegion, const Unk_Vec4* pLocal, bool* pFlag, Unk_Vec4* pOut, float radius);
bool      sub_08081c0(Unk_Region* pRegion, uint32_t key, const char** pOut);   // tag as string
bool      sub_0808210(Unk_Region* pRegion, uint32_t key, float* pOut);         // tag as float
bool      sub_0808250(Unk_Region* pRegion, uint32_t key, int32_t* pOut);       // tag as int
void      sub_0808290(Unk_LevelHandle* h, Level* pLevel);          // level handle set (inline copy)
Level*    sub_08082b0(const Unk_LevelHandle* h);                   // level handle get (inline copy)

// region.cpp (TU 834, not reconstructed): segment a-b crosses the region [N 'DoesSegmentIntersect'];
// bool fourth argument (ecx tested as a byte) role [I].  Appended by o55-gfeat-1.
bool      DoesSegmentIntersect(Unk_Region* pRegion, const Unk_Vec4* pA, const Unk_Vec4* pB, bool a3);

// zone.cpp (TU 870, not reconstructed): default constructor of the 0x88-byte AI zone (Unk_Zone is
// file-local in zone.cpp; region handle cleared, frame built, radius FLT_MAX, height 1.0).
// Appended by o55-gkn-1 for cover-post-generator.cpp (member at +0x1d00). [V 0x85ffe0]
struct Unk_Zone;
void      sub_085ffe0(Unk_Zone* pZone);                             // 0x85ffe0

// zone.cpp (TU 870, not reconstructed): position test against the zone; *pOut is cleared first
// when pOut is given.  npc-follow.cpp 0xdbbe0 replaces its position with *pOut when this returns
// false (role of the result UNRESOLVED).  Appended by o55-gagt-3. [V 0x860500 abi]
bool      sub_0860500(Unk_Zone* pZone, const Unk_Vec4* pPos, Unk_Vec4* pOut, float f);

// zone.cpp (TU 870): appended by o55-gmisc-1 for nav-game-util.cpp.  zone.cpp defines 0x860410 and
// 0x860940 as members of its file-local Unk_Zone (Unk_Zone::sub_0860410 / sub_0860940); until the
// type moves to this header they are declared here as free functions on the zone pointer.
// 0x860320 (not reconstructed) as declared in zone-info.cpp.  [V abi]
class BoundFrame;
BoundFrame sub_0860320(const Unk_Zone* pZone);   // GetBoundFrame [N] (zone-info.cpp)
float      sub_0860410(const Unk_Zone* pZone);   // height
float      sub_0860940(const Unk_Zone* pZone);   // radius

// ---- render-58 (particle.cpp, TU 914) ----
// TU 832 (no path) 0x7ffa00: tags `tagKey` of all regions into out[] (at most max); returns the
// count [V abi; caller particle.cpp 0x8cb53f passes g_1647396, max 0x400, key 0x1cf04f9e].
int sub_07ffa00(void* self, const Unk_ParamEntry** out, int max, uint32_t tagKey);
// ---- end render-58 ----
// ===========================================================================
// TU 831 (gamelib/region, no path), appended by o55-gunk-6 for tu_0733.cpp (Listener).  An object
// constructed with a string id (operator new 0x40 + 0x7fde00 at 0x7368e2) that is updated with a
// position (0x7fe1f0) and tied to a level (0x7fefa0); polymorphic, slot 0 relocates (call at
// 0x736abf).  NdGameObject keeps one at +0x2c8 (nd-game-object.cpp declares the release and
// level calls locally with void* / NdGameObject* parameters).  Class name UNRESOLVED.  [V]
// ===========================================================================
class NdGameObject;
// Appended by o55-glp-1 (tu_0831.cpp): the data of Unk_07fde00.  A pool of 0x28-byte nodes
// (allocated with new[] in the constructor, count = game info +0x2fa4) kept on two intrusive
// doubly linked lists with sentinel heads: the regions the owner is in, and the free nodes.
// The node layout (Unk_RegionNode: link, region, level handle) is file-local to tu_0831.cpp.
struct Unk_RegionLink
{
    Unk_RegionLink* m_pNext;   // +0x00 [V 0x7fe00a]
    Unk_RegionLink* m_pPrev;   // +0x08 [V]
};
struct Unk_RegionNode;
struct Unk_RegionNodeList                  // at Unk_07fde00 +0x10; relocated by 0x7ff100
{
    Unk_RegionLink  m_active;     // +0x00 [V 0x7fdf24] regions the owner is in [I role]
    Unk_RegionNode* m_pNodes;     // +0x10 [V 0x7fdeaf] node array
    uint32_t        m_numNodes;   // +0x18 [V 0x7fde6c]
    uint32_t        pad_1c;
    Unk_RegionLink  m_free;       // +0x20 [V 0x7fe029] free nodes

    void sub_07ff100(int64_t delta, uintptr_t lo, uintptr_t hi);   // 0x7ff100 relocate
};
class Unk_07fde00
{
public:
    virtual void vf_00(int64_t delta, uintptr_t lo, uintptr_t hi);   // +0x00 [V 0x736abf] relocate

    // Appended by o55-glp-1.  0x40 bytes (operator new 0x40 at 0x7368e2).
    uint32_t           m_id;          // +0x08 [V 0x7fde38] constructor argument; event / script argument when no owner
    uint8_t            m_bNotify : 1; // +0x0c [V 0x7fde53] constructor argument; enter / exit notifications [I role]
    Unk_RegionNodeList m_list;        // +0x10 [V]
};
void sub_07fde00(Unk_07fde00* p, uint32_t id, bool b);                // 0x7fde00 constructor [I]
void sub_07fe060(Unk_07fde00* p, NdGameObject* pOwner);              // 0x7fe060 release (Listener passes NULL)
void sub_07fefa0(Unk_07fde00* p, void* pLevel, NdGameObject* pObj);  // 0x7fefa0 [I] level
// 0x7fe1f0: update with a position; a2 / a3 / f roles UNRESOLVED (Listener passes NULL, 0, 3.0).
void sub_07fe1f0(Unk_07fde00* p, const float* pPos, void* a2, uint32_t a3, float f);
// 0x7fe1b0: empty ('ret' only); parameters from the one call site 0x736a51.  UNRESOLVED types.
void sub_07fe1b0(Unk_07fde00* p, uint32_t a, uint32_t b);
// TU 832 0x804600: empty ('ret' only); called with g_1647396 and a position (0x736a6d). [V]
void sub_0804600(void* self, const float* pPos);

// TU 831, appended by o55-glp-1 (tu_0831.cpp).  Roles [I].
// Same body as sub_07fe060; the one caller (camera-manager.cpp 0x74daa6) passes NULL, so the
// owner type is UNRESOLVED (+0xa8 is read: Process::field_a8).
void sub_07fdf10(Unk_07fde00* p, Process* pOwner);
// Node of region pRegion, or NULL (no caller in the image).
Unk_RegionNode* sub_07fe1c0(Unk_07fde00* p, Unk_Region* pRegion);
// Fill node pNode with pRegion and send the enter notifications (callers 0x7fe1f0, 0x7fe830).
void sub_07fe750(Unk_RegionNode* pNode, Unk_07fde00* p, Unk_Region* pRegion, NdGameObject* pOwner);
// Post event msg with one string-id parameter (id) to the process of the region's control.
void sub_07fed80(uint32_t msg, Unk_Region* pRegion, uint32_t id);
// First tag `key` found in the regions the object is in, or NULL.
const Unk_ParamEntry* sub_07fee70(Unk_07fde00* p, uint32_t key);
// The object is in the region named nameId.
bool sub_07feed0(Unk_07fde00* p, uint32_t nameId);
// Calls fn(region, p, pUser) for each region the object is in until it returns false.
typedef bool (*Unk_RegionVisitFn)(Unk_Region* pRegion, Unk_07fde00* p, void* pUser);
void sub_07fef30(Unk_07fde00* p, Unk_RegionVisitFn fn, void* pUser);

#endif // UNK_REGION_H
