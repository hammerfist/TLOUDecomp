// Animation layers (shared/src/ndlib/anim): the AnimLayer base and the animation command list
// the layers write into.  Provisional; offsets [V], roles [I] unless noted.
//
// Class names AnimLayer / AnimPoseLayer / AnimSnapshotLayer come from the assert messages
// "This variant of AnimLayer::Setup() is not intended to be used on AnimPoseLayer" (and
// "... on AnimSnapshotLayer") [string-evidence].  The base class lives in TU 1078
// (0x9c6d60..0x9c6f00), not reconstructed here.
#pragma once

#include <stddef.h>
#include <stdint.h>

// Growing array of 32-bit command words.  A command starts with a header word
// (u16 opcode, u16 length in words).
struct Unk_AnimCmdList
{
    uint32_t* m_pWords;        // +0x00
    uint32_t  m_capacity;      // +0x08 INFERRED
    uint32_t  m_numWords;      // +0x0c
    uint32_t  m_maxInstance;   // +0x10 largest instance index referenced so far
};

static inline void AnimCmdHeader(uint32_t* pWords, uint32_t at, uint16_t opcode, uint16_t numWords)
{
    uint16_t* h = (uint16_t*)&pWords[at];
    h[0] = opcode;
    h[1] = numWords;
}

class AnimLayer
{
public:
    AnimLayer(uint32_t type, void* a, void* b);                       // 0x9c6d60

    virtual void  Relocate(int64_t delta, uintptr_t lo, uintptr_t hi); // slot 0 (base 0x9c6db0)
    virtual float GetCurrentFade() const;                             // slot 1 (0x9c6ee0, +0x28) INFERRED name
    virtual float vf_10() const;                                      // slot 2 (0x9c6ef0, +0x30)
    virtual bool  vf_18() const;                                      // slot 3
    virtual bool  vf_20() const;                                      // slot 4
    virtual void  Setup(uint32_t a, uint32_t b);                      // slot 5 (name: assert function)
    virtual void  vf_30(void* pArg, float f);                         // slot 6 (0x9f5050) INFERRED params (AnimCmdGeneratorLayer)
    virtual void  vf_38();                                            // slot 7 (0x9f5110)
    virtual void  vf_40();                                            // slot 8 (0x9c6f00)
    virtual void  Setup(uint32_t a, uint32_t b, void* pData);         // slot 9 (base 0x9c6df0) INFERRED overload

    uint8_t  pad_08[0x18];
    uint32_t m_20;     // +0x20 Setup a
    uint32_t m_24;     // +0x24 Setup b
    float    m_fade;   // +0x28
    uint8_t  pad_2c[4];
    float    m_30;     // +0x30
    uint8_t  pad_34[0xa];
    uint8_t  m_3e;     // +0x3e when set, BeginStepInternal passes NULL instead of the control [I role]
    uint8_t  pad_3f;
};

// Pose layer (type 4, vt_14f2c18): plays a fixed pose.
struct Unk_AnimPose
{
    uint64_t m_00;
    uint64_t m_08;
    uint64_t m_10;
};

class AnimPoseLayer : public AnimLayer
{
public:
    AnimPoseLayer(void* a, void* b);
    virtual void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual bool vf_18() const;
    virtual bool vf_20() const;
    virtual void Setup(uint32_t a, uint32_t b);
    virtual void Setup(uint32_t a, uint32_t b, void* pData);

    Unk_AnimPose* m_pPose;   // +0x40
};

// Snapshot layer (type 8, vt_14f2c78): plays a captured snapshot.
struct Unk_AnimSnapshot
{
    uint64_t m_00;
    uint64_t m_08;
    uint64_t m_10;
    uint32_t m_id;     // +0x18 compared with the context's id
};

class AnimSnapshotLayer : public AnimLayer
{
public:
    AnimSnapshotLayer(void* a, void* b);
    virtual void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual bool vf_18() const;
    virtual bool vf_20() const;
    virtual void Setup(uint32_t a, uint32_t b);
    virtual void Setup(uint32_t a, uint32_t b, void* pData);

    Unk_AnimSnapshot* m_pSnapshot;   // +0x40
};

// Command generator driven by an AnimCmdGeneratorLayer (+0x40).  Interface only. [V slots]
struct Unk_AnimCmdGenResult    // returned through a hidden pointer; contents UNRESOLVED
{
    uint64_t m_00;
    Unk_AnimCmdGenResult(const Unk_AnimCmdGenResult& o) : m_00(o.m_00) {}
};
class Unk_AnimCmdGenerator
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void Generate(Unk_AnimCmdList* pList, void* a, void* b, bool instance);   // +0x10 INFERRED
    virtual Unk_AnimCmdGenResult vf_18();                                            // +0x18
    virtual void vf_20(void* pArg);                                                  // +0x20
    virtual void vf_28();
    virtual void vf_30(void* pArg);                                                  // +0x30
    virtual float vf_38();                                                           // +0x38 fade scale
};

// Command-generator layer (type 0x10, vt_14eb3c8): forwards to a command generator.
// Class name from the assert message "This variant of AnimLayer::Setup() is not intended to
// be used on AnimCmdGeneratorLayer"; member name m_pAnimCmdGenerator from assert text.
class AnimCmdGeneratorLayer : public AnimLayer
{
public:
    AnimCmdGeneratorLayer(void* a, void* b);
    virtual void  Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);
    virtual float GetCurrentFade() const;
    virtual bool  vf_20() const;
    virtual void  Setup(uint32_t a, uint32_t b);
    virtual void  vf_30(void* pArg, float f);
    virtual void  vf_38();
    virtual void  Setup(uint32_t a, uint32_t b, void* pData);

    Unk_AnimCmdGenerator* m_pAnimCmdGenerator;   // +0x40
};
// ---------------------------------------------------------------------------
// Animation data slot (anim-data.cpp, TU 1079; appended by o55-ndanim-1).
// 0x200 bytes [V]: sub_09feb80 allocates 0x300 of them (new[] 0x60000) and runs the
// constructor 0x9c71f0 on each; AllocateAnimData calls Reset (0x9c7350).
// Class name UNRESOLVED (Unk_AnimData also used by nd-game-object-collector.cpp, same
// layout at +0xa0 / +0xf0).  Offsets [V] from TU 1079, roles [I]; member function names
// other than StartUp are INFERRED from behaviour (not recorded in the database).
// ---------------------------------------------------------------------------
#include "unk/simd-vec.h"

struct Locator;   // unk/bound-frame.h

// Skeleton description the slot is initialised from (Init 0x9c7490 reads +0x28..+0x40).
struct Unk_AnimSkelInfo
{
    uint8_t     pad_00[0x24];
    uint32_t    m_numJoints;   // +0x24 [V] 0x9c78c0, count for the joint-id search 0x9c78a0
    void*       m_28;          // +0x28 [V] copied to Unk_AnimData +0x20
    void*       m_30;          // +0x30 [V] copied to Unk_AnimData +0x50
    void*       m_38;          // +0x38 [V] copied to Unk_AnimData +0x58; joint-id table (0x10-byte
                               //       entries, u32 id first) searched by sub_09de540
    void*       m_40;          // +0x40 [V] copied to Unk_AnimData +0x88
};

// 0x30-byte bound record allocated by Init (sub_0c81090(0x30, 16)).
struct Unk_AnimBoundInfo
{
    Unk_Vec4 m_min;      // +0x00 [V] FLT_MAX on Init
    Unk_Vec4 m_max;      // +0x10 [V] -FLT_MAX on Init
    Unk_Vec4 m_sphere;   // +0x20 [V] (centre xyz, radius); Init: (transform translation, 0)
};

// Member at Unk_AnimData +0x28 (0x28 bytes; functions in TU 1113, not reconstructed).
struct Unk_AnimDataSub28;
void sub_09f64e0(Unk_AnimDataSub28* self);                                     // 0x9f64e0 clear (ctor)
void sub_09f6500(Unk_AnimDataSub28* self, void* p, const Unk_Mat44* pXform,
                 uint32_t mode);                                               // 0x9f6500 init [I params]
void sub_09f6920(Unk_AnimDataSub28* self, int64_t delta, uintptr_t lo, uintptr_t hi); // 0x9f6920 relocate
struct Unk_AnimDataSub28
{
    void* m_00;
    void* m_08;   // +0x08 relocated
    void* m_10;   // +0x10 relocated
    void* m_18;   // +0x18 relocated
    void* m_20;   // +0x20 relocated

    Unk_AnimDataSub28() { sub_09f64e0(this); }
};

int16_t sub_09de540(const void* pTable, uint32_t count, uint32_t id);   // 0x9de540 (nd-anim-util.cpp) index or -1
void    sub_0a12350(void* pJointLimits, int64_t delta, uintptr_t lo, uintptr_t hi); // 0xa12350 (joint-limits.cpp) relocate

// Two pairs of state bytes (+0x03, +0x05), cleared together.  [V]
struct Unk_AnimStateBytes
{
    uint8_t m_a[2];   // SetStateA / GetStateA
    uint8_t m_b[2];   // SetStateB / GetStateB
};

// Blocks cleared with a single vector store on Reset; contents UNRESOLVED except the
// relocated pointer in the first qword (+0x08 of Unk_AnimData32).  [V]
struct Unk_AnimData16
{
    void*    m_p;
    uint64_t m_08;
};
struct Unk_AnimData32
{
    uint64_t m_00;
    void*    m_p;
    uint64_t m_10;
    uint64_t m_18;
};

struct Unk_AnimData
{
    Unk_AnimData();                                                    // 0x9c71f0
    void      Reset();                                                 // 0x9c7350
    void      Init(const Unk_AnimSkelInfo* pInfo, const Unk_Mat44* pXform, uint32_t mode); // 0x9c7490
    void      SetMode(uint32_t mode);                                  // 0x9c7650
    void      Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);     // 0x9c7750
    void      SetStateA(uint32_t i, uint32_t v);                       // 0x9c7860
    void      SetStateB(uint32_t i, uint32_t v);                       // 0x9c7870
    uint32_t  GetStateA(uint32_t i) const;                             // 0x9c7880
    uint32_t  GetStateB(uint32_t i) const;                             // 0x9c7890
    int16_t   FindJointIndex(uint32_t jointId) const;                  // 0x9c78a0
    uint32_t  GetNumJoints() const;                                    // 0x9c78c0
    void      SetTransform(const Unk_Mat44& m);                        // 0x9c78d0
    void      SetLocator(const Locator& loc);                          // 0x9c7910
    Locator   GetLocator() const;                                      // 0x9c7a90

    uint16_t                m_flags;       // +0x00 [V] 0x78 on Reset, one 16-bit store (bitfields?) UNRESOLVED
    uint8_t                 m_mode;        // +0x02 [V] SetMode
    Unk_AnimStateBytes      m_state;       // +0x03 [V] cleared by one 4-byte store on Reset
    uint8_t                 pad_07;
    float                   m_08;          // +0x08 [V] 1.0 on Reset
    uint32_t                pad_0c;
    void*                   m_10;          // +0x10 [V] relocated
    const Unk_AnimSkelInfo* m_pSkelInfo;   // +0x18 [V]
    void*                   m_20;          // +0x20 [V] pInfo->m_28
    Unk_AnimDataSub28       m_28;          // +0x28 [V]
    void*                   m_50;          // +0x50 [V] pInfo->m_30
    void*                   m_58;          // +0x58 [V] pInfo->m_38
    float                   m_scale;       // +0x60 [V] uniform scale applied to m_xform [I role]
    uint8_t                 pad_64[0x1c];
    int32_t                 m_80;          // +0x80 [V] -1 on Reset
    uint32_t                pad_84;
    void*                   m_88;          // +0x88 [V] pInfo->m_40
    int32_t                 m_90;          // +0x90 [V] -1 on Reset
    uint32_t                pad_94;
    uint64_t                m_98;          // +0x98 [V] 0 on Init
    void*                   m_hOwnerRec;   // +0xa0 [V] process handle (see nd-game-object-collector.cpp)
    uint32_t                m_hOwnerId;    // +0xa8 [V]
    uint32_t                pad_ac;
    Unk_Mat44               m_xform;       // +0xb0 [V] scaled object transform
    Unk_AnimBoundInfo*      m_pBound;      // +0xf0 [V]
    Unk_AnimData32          m_f8;          // +0xf8 [V] one 32-byte clear on Reset; +0x100 relocated
    Unk_AnimData16          m_118;         // +0x118 [V] 16-byte clear on Reset
    Unk_AnimData16          m_128;         // +0x128 [V] 16-byte clear on Reset
    uint32_t                m_138;         // +0x138 [V] 0 on Reset
    float                   m_13c;         // +0x13c [V] 1.0 on Reset
    uint16_t                m_140;         // +0x140 [V] 0xffff on Init
    uint16_t                m_142;         // +0x142 [V] 0xffff on Init
    uint32_t                pad_144;
    Unk_AnimData16          m_148;         // +0x148 [V] 16-byte clear on Reset; +0x148 relocated
    uint64_t                pad_158;
    uint64_t                m_160;         // +0x160 [V] 0 on Reset
    uint16_t                m_168;         // +0x168 [V] 0xfffe on Init
    uint8_t                 pad_16a[6];
    void*                   m_pJointLimits; // +0x170 [V] relocated through sub_0a12350 [I role]
    uint32_t                m_178;         // +0x178 [V] 0 on Reset
    uint32_t                pad_17c;
    void*                   m_180;         // +0x180 [V] relocated
    uint8_t                 pad_188[0x78];
};

// ---------------------------------------------------------------------------
// Mesh table (mesh-table.cpp, TU 1082; appended by o55-ndanim-1).  A fixed table of
// kMaxNumEntries (600 [V], assert 'm_numEntries < kMaxNumEntries') 0x40-byte entries
// g_17164d0, count g_171fad0 (m_numEntries [N]), plus an intrusive list of listeners
// whose head is g_171fad8.  Each entry pairs a mesh and/or collision resource of one
// package.  Roles [I] unless noted.
// ---------------------------------------------------------------------------
struct Unk_ResItemHeader
{
    const char* m_pItemName;   // +0x00 [N] 'pCollision->m_res.m_pItemName'
};
struct Unk_MeshRes
{
    Unk_ResItemHeader m_res;   // +0x00 [I] same layout as the collision's
};
struct Unk_CollisionRes
{
    Unk_ResItemHeader m_res;   // +0x00 [N]
};

struct Unk_MeshTableEntry
{
    Unk_MeshRes*      m_pMesh;        // +0x00 [V] LoginMesh arg 0
    Unk_CollisionRes* m_pCollision;   // +0x08 [V] LoginCollision arg 0
    void*             m_pMeshData;    // +0x10 [V] LoginMesh arg 1
    const char*       m_pMeshName;    // +0x18 [V] item name ('pMeshName' [N] in LoginCollision)
    uint32_t          m_meshNameId;   // +0x20 [V] StringToStringId(m_pMeshName, true)
    uint32_t          pad_24;
    const char*       m_pPackageName; // +0x28 [V] passed to sub_0a577b0
    uint32_t          m_packageId;    // +0x30 [V] StringToStringId(m_pPackageName, true)
    int32_t           m_refCount;     // +0x34 [V] sub_09cb760 / sub_09cb7b0
    uint8_t           m_38;           // +0x38 [V] copied when an entry is removed
    uint8_t           pad_39[7];
};

// Listener (vt_14eacd8: 2 slots, both empty in the base).  kind: 1 mesh, 2 collision,
// 3 both (sub_09cbf10).  [V]
class Unk_MeshTableListener
{
public:
    Unk_MeshTableListener() : m_pNext(NULL), m_pPrev(NULL) {}
    virtual void OnLogin(Unk_MeshTableEntry* pEntry, uint32_t kind);    // +0x00 (0x9cbfe0)
    virtual void OnLogout(Unk_MeshTableEntry* pEntry, uint32_t kind);   // +0x08 (0x9cbff0)

    Unk_MeshTableListener* m_pNext;   // +0x08
    Unk_MeshTableListener* m_pPrev;   // +0x10
};

extern Unk_MeshTableEntry    g_17164d0[600];   // entries
extern int32_t               g_171fad0;        // m_numEntries [N]
extern Unk_MeshTableListener g_171fad8;        // listener list head

void                sub_09cb260();                                        // reset listener list
void                sub_09cb280(Unk_MeshTableListener* pListener);        // add listener
void                sub_09cb2b0(Unk_MeshTableListener* pListener);        // remove listener
Unk_MeshTableEntry* sub_09cb2d0(uint32_t meshNameId, bool anyPackage);    // find entry by name
Unk_MeshTableEntry* sub_09cb3d0(const Unk_MeshRes* pMesh);                // find entry by mesh
Unk_MeshRes*        sub_09cb420(uint32_t meshNameId);
Unk_CollisionRes*   sub_09cb4d0(uint32_t meshNameId);
void*               sub_09cb590(const Unk_MeshRes* pMesh);
const char*         sub_09cb5f0(uint32_t meshNameId);
const char*         sub_09cb6b0(uint32_t meshNameId);
void                sub_09cb760(const Unk_MeshRes* pMesh);                // ref count +1
void                sub_09cb7b0(const Unk_MeshRes* pMesh);                // ref count -1
void                LoginMesh(Unk_MeshRes* pMesh, void* pMeshData, const char* pPackageName);   // 0x9cb800
void                sub_09cb9a0(Unk_MeshRes* pMesh, const char* pPackageName);                  // logout mesh
void                LoginCollision(Unk_CollisionRes* pCollision, const char* pPackageName);     // 0x9cbae0
void                sub_09cbd50(Unk_CollisionRes* pCollision, const char* pPackageName);        // logout collision
int32_t             sub_09cbea0(uint32_t packageId);                      // sum of ref counts
void                sub_09cbf10(uint32_t packageId);                      // OnLogout for a package's entries

// ---------------------------------------------------------------------------
// Anim tree table (anim-tree-table.cpp, TU 1123; appended by o55-ndanim-1): an array of
// "tree remap layers" (name from the debug print "%s's Tree Remap Layers:"), each an
// enabled flag, an id and a DC map looked up by name.  m_pLayers [N] (assert
// 'NULL == m_pLayers').  Roles [I] unless noted; member function names other than
// AllocateRemapLayers are INFERRED from behaviour (not recorded in the database).
// ---------------------------------------------------------------------------
struct Unk_DcMap;   // unk/script.h

struct Unk_AnimRemapLayer   // 0x18 bytes [V] (new[] count * 0x18)
{
    bool             m_enabled;   // +0x00 [V]
    uint32_t         m_id;        // +0x04 [V] searched by sub_0a084c0
    uint32_t         m_mapId;     // +0x08 [V] LookupPointer(m_mapId)
    const Unk_DcMap* m_pMap;      // +0x10 [V] its m_count is printed as "(%d states)"

    Unk_AnimRemapLayer() : m_enabled(false), m_id(0), m_mapId(0), m_pMap(NULL) {}
};

// Argument of sub_0a08750: a count at +0x88 and 0x70-byte records at +0x90 whose +0x08
// is a key.  Type UNRESOLVED.  [V]
struct Unk_AnimTreeKeyRecord
{
    uint8_t  pad_00[8];
    uint32_t m_key;   // +0x08
    uint8_t  pad_0c[0x64];
};
struct Unk_AnimTreeKeySource
{
    uint8_t                pad_00[0x88];
    uint32_t               m_numRecords;   // +0x88
    uint32_t               pad_8c;
    Unk_AnimTreeKeyRecord* m_pRecords;     // +0x90
};

struct Unk_AnimTreeTable   // 0x10 bytes [V] (cleared by one 16-byte store)
{
    Unk_AnimTreeTable();                                               // 0xa08310
    void     Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);      // 0xa08320
    bool     AllocateRemapLayers(uint32_t count);                      // 0xa08340 [N]
    void     AddLayer(uint32_t id, uint32_t mapId);                    // 0xa083f0
    bool     SetLayerEnabledAt(uint32_t index, bool enabled);          // 0xa08440
    bool     SetLayerEnabled(uint32_t id, bool enabled);               // 0xa08460
    int32_t  FindLayer(uint32_t id) const;                             // 0xa084c0
    bool     IsLayerEnabledAt(uint32_t index) const;                   // 0xa08500
    uint64_t Lookup(uint32_t key) const;                               // 0xa08510
    void     RelookupMaps();                                           // 0xa08590
    void     DebugPrint(const char* pOwnerName) const;                 // 0xa08600
    void     LookupAll(const Unk_AnimTreeKeySource* pSource) const;    // 0xa08750
    void     DisableAllLayers();                                       // 0xa08840
    void     ClearLayers();                                            // 0xa08870

    Unk_AnimRemapLayer* m_pLayers;     // +0x00 [V][N]
    uint32_t            m_capacity;    // +0x08 [V]
    uint32_t            m_numLayers;   // +0x0c [V]
};
