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

// ---------------------------------------------------------------------------
// Anim streaming (anim-streaming.cpp TU 1071, anim-streaming-shared.cpp TU 1092;
// appended by o55-ndanim-2).  AnimStreamManager, kMaxAnimStreams (50 [V] 0x9b9870),
// m_numStreams, m_pStreamBuffer, m_ppAnimList, m_pNumAnims, m_desiredPhase [N]
// (assert text).  The stream class name is UNRESOLVED.  pAnim parameters are the
// streamed animation's header (type UNRESOLVED; +0x28 pointer, +0x40 u32 read by
// 0x9b9cc0).  Roles [I] unless noted.
// ---------------------------------------------------------------------------
#include "unk/memory.h"   // Unk_SpinLock

struct Unk_AnimStreamBuffer
{
    uint32_t*  m_pNumAnims;    // +0x00 [N] per slot: number of anims  [V] 0x9b7c10
    uint32_t** m_ppAnimList;   // +0x08 [N] per slot: anim ids         [V] 0x9b7c10
    int32_t**  m_10;           // +0x10 [V] per slot, per anim: value returned through LookupSlotIndex's out
    uint8_t    pad_18[0x28];
    uint32_t*  m_40;           // +0x40 [V] 0x9b9d70
};

struct Unk_AnimStreamChunk     // 0x20 bytes [V] 0x9b9d70 (index << 5)
{
    uint8_t pad_00[0x18];
    void**  m_18;              // +0x18 [V] per slot; non-NULL when the slot's data is present [I]
};

struct Unk_AnimStream
{
    int32_t LookupSlotIndex(uint32_t animId, int32_t* pOut);      // 0x9b7c10 [N] (TU 1071)
    bool    sub_09b8d60(uint32_t animId, const void* pAnim);      // 0x9b8d60 (TU 1071)
    bool    sub_09b9090(uint32_t animId);                         // 0x9b9090 (TU 1071)
    float   GetRealPhase() const;                                 // 0x9d8ab0 [N]
    bool    sub_09d8d60(uint32_t animId, bool requireData);       // 0x9d8d60 anim present in the stream
    void    UpdateHeader(uint32_t animId, const void* pAnim);     // 0x9d8e10 [N]

    uint32_t              m_numSlots;       // +0x00 [V] u32 count (0x9d8d60, 0x9b7c10)
    uint32_t              pad_04;
    uint32_t*             m_08;             // +0x08 [V] anim id per slot
    int32_t               m_10;             // +0x10 [V] -1: none; compared with LookupSlotIndex's out
    uint8_t               pad_14[0xc];
    float                 m_desiredPhase;   // +0x20 [N]
    uint32_t              pad_24;
    const void**          m_28;             // +0x28 [V] anim header per buffer slot (UpdateHeader)
    Unk_AnimStreamBuffer* m_pStreamBuffer;  // +0x30 [N]
    int32_t               m_numChunks;      // +0x38 [V] 0x9b9d70
    uint32_t              pad_3c;
    Unk_AnimStreamChunk*  m_40;             // +0x40 [V]
};

// One lock per stream (GetStreamLock [N], 'index < kMaxAnimStreams', anim-stream-manager.h).
struct Unk_AnimStreamLock
{
    Unk_SpinLock m;
    Unk_AnimStreamLock()
    {
        __atomic_store_n(&m.m_word, (int64_t)0, __ATOMIC_SEQ_CST);
        m.field_10 = 0;
    }
};

class AnimStreamManager   // 0x7e0 bytes [V] (g_1724d20 .. constructor's last store)
{
public:
    enum { kMaxAnimStreams = 50 };   // [N] name, [V] value 0x9b9870

    AnimStreamManager();                                                   // 0x9d8f40
    Unk_AnimStream* sub_09d8a00(const void* pAnim, uint32_t animId);       // 0x9d8a00 find
    Unk_AnimStream* sub_09d8b10(const void* pAnim, uint32_t animId, bool unused, bool allowNew,
                                bool updateHeader, bool requireData);      // 0x9d8b10

    int32_t            m_numStreams;                  // +0x000 [N]
    Unk_AnimStream*    m_pStreams[kMaxAnimStreams];   // +0x008 [V]
    uint64_t           pad_198;
    Unk_AnimStreamLock m_locks[kMaxAnimStreams];      // +0x1a0 [V] 0x9b9100
};

extern AnimStreamManager g_1724d20;

float sub_09d88f0(const void* pAnim, uint32_t animId, float defaultPhase);   // 0x9d88f0

// ---------------------------------------------------------------------------
// Anim state instances, their snapshot and the instance track
// (anim-state-snapshot.cpp TU 1119, anim-state-instance-track.cpp TU 1106; appended by
// o55-ndanim-2).  m_ppInstanceList, pRootNode [N] (assert text); other names placeholders.
// Offsets [V] (addresses given), roles [I].
// ---------------------------------------------------------------------------
#include "unk/bound-frame.h"   // BoundFrame, Locator

struct Unk_AnimStateSnapshot;
struct Unk_AnimCmdList;
struct Unk_AnimTreeKeyRecord;   // above (anim-tree-table)
struct Unk_AnimTreeKeySource;

// Allocation through sub_0c81090(size, align) (corelib-memory.h) as a new-expression:
// the original constructs without a NULL check, so this overload is not noexcept.
#include "unk/corelib-memory.h"   // sub_0c81090
struct Unk_AlignedNewTag { uint32_t m_align; };
inline void* operator new(size_t size, Unk_AlignedNewTag tag) { return sub_0c81090(size, tag.m_align); }

// Snapshot node heap (snapshot-node-heap.cpp, TU 1073).  Only the member used here; the
// layout is in that file.
class Unk_SnapshotNodeHeap
{
public:
    void* GetNodeByIndex(uint32_t idx) const;   // 0x9bb530 [N]
};

// Returned by value through a hidden pointer from the node's slot 0x90.  UNRESOLVED:
// contents and size (> 16 bytes or non-trivial; 0x20 assumed).
struct Unk_AnimValidBits
{
    uint64_t m_bits[4];
};

// Anim state description reached from instance +0x168 (DC data [I]).  [V 0xa06200]
struct Unk_AnimStateDescSub
{
    uint8_t pad_00[0x30];
    float   m_facingDiff;   // +0x30 printed as "facing-diff"
};
struct Unk_AnimStateDesc
{
    void*                       m_00;   // +0x00 copied into the print context
    uint64_t                    pad_08;
    const Unk_AnimStateDescSub* m_10;   // +0x10
};

// Context handed to the node tree's command generation (built by 0x9f1040). 0x50 bytes [I].
typedef void (*Unk_AnimCmdCallbackFn)(struct Unk_AnimSnapshotCmdContext* pCtx, Unk_AnimCmdList* pList,
                                      class Unk_AnimStateInstance* pInst, uint32_t a, uint32_t instance,
                                      uint32_t b, int32_t index);
struct Unk_AnimCmdCallback   // 0x18 bytes, passed by value [V 0x9ce1a0 / 0x9f1040]
{
    void*                 m_00;
    void*                 m_08;
    Unk_AnimCmdCallbackFn m_pFn;   // +0x10 [V] called when set

    Unk_AnimCmdCallback() : m_00(NULL), m_08(NULL), m_pFn(NULL) {}
};
struct Unk_AnimSnapshotCmdContext
{
    void*               m_00;          // +0x00 instance +0x130
    Unk_AnimStateDesc*  m_08;          // +0x08 instance +0x168
    float               m_phase;       // +0x10
    uint32_t            m_14;          // +0x14
    bool                m_18;          // +0x18 set true by 0x9f1040
    uint8_t             pad_19[7];
    void*               m_20;          // +0x20
    Unk_AnimCmdCallback m_callback;    // +0x28
    void*               m_40;          // +0x40
    bool                m_48;          // +0x48 instance flag bit 7 of +0x174
    bool                m_49;          // +0x49

    Unk_AnimSnapshotCmdContext() : m_49(false) {}
};

// Context of the node tree's debug print (slot 0xd8), built by 0xa06200.  0x30 bytes [V].
struct Unk_AnimSnapshotPrintCtx
{
    uint32_t    m_rootIndex;   // +0x00
    uint32_t    m_channel;     // +0x04
    void*       m_08;          // +0x08
    void*       m_10;          // +0x10
    uint64_t    pad_18;
    float       m_phase;       // +0x20
    uint8_t     m_24;          // +0x24
    uint8_t     m_25;          // +0x25
    uint8_t     pad_26[2];
    int32_t     m_depth;       // +0x28
    float       m_2c;          // +0x2c 1.0
};

// Snapshot tree node (anim-snapshot-node.cpp, TU 1076).  Only the slots called here. [V]
class Unk_AnimSnapshotNode
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20(); virtual void vf_28(); virtual void vf_30(); virtual void vf_38();
    virtual void vf_40(); virtual void vf_48(); virtual void vf_50(); virtual void vf_58();
    virtual void vf_60(); virtual void vf_68(); virtual void vf_70();
    virtual void GenerateAnimCommands(Unk_AnimStateSnapshot* pSnap, Unk_AnimCmdList* pList,
                                      uint32_t instance, Unk_AnimSnapshotCmdContext* pCtx);   // +0x78
    virtual void vf_80(); virtual void vf_88();
    virtual Unk_AnimValidBits GetValidBits(Unk_AnimStateSnapshot* pSnap, uint32_t arg);       // +0x90
    virtual void vf_98(); virtual void vf_a0();
    virtual bool HasLoopingAnim(Unk_AnimStateSnapshot* pSnap);                                // +0xa8
    virtual void vf_b0(); virtual void vf_b8(); virtual void vf_c0();
    virtual void vf_c8(void* pArg, Unk_AnimStateSnapshot* pSnap);                             // +0xc8
    virtual void vf_d0(Unk_SnapshotNodeHeap* pHeap, uint32_t* pA, uint32_t* pB);             // +0xd0
    virtual void DebugPrint(Unk_AnimStateSnapshot* pSnap, Unk_AnimSnapshotPrintCtx* pCtx);   // +0xd8

    void sub_09c55c0(Unk_AnimStateSnapshot* pSnap, uint32_t a, void* b, void* c);   // 0x9c55c0 (TU 1076)
};

extern Unk_AnimSnapshotNode g_1725780;   // node returned for index -1 [V]

// Anim state snapshot (TU 1119).  Size UNRESOLVED (>= 0x9c).
struct Unk_AnimStateSnapshot
{
    Unk_AnimSnapshotNode*       GetNodeByIndex(uint32_t idx);         // 0xa06150 [I] non-const
    const Unk_AnimSnapshotNode* GetNodeByIndex(uint32_t idx) const;   // 0xa065f0 [I] const
    void              sub_0a06020();                                              // 0xa06020
    void              Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);       // 0xa06080
    void              GenerateAnimCommands(Unk_AnimCmdList* pList, uint32_t instance,
                                           Unk_AnimSnapshotCmdContext* pCtx);    // 0xa060c0 [N]
    Unk_AnimValidBits GetValidBitsFromAnimNodeTree(uint32_t arg);                // 0xa06170 [N]
    void              DebugPrint(uint32_t channel, void* p08, Unk_AnimStateDesc* pDesc, bool flip, uint8_t a24,
                                 float phase, float blend, float blendTarget, uint8_t a25,
                                 bool frozen, int32_t depth);                    // 0xa06200
    bool              HasLoopingAnim();                                           // 0xa06610 [N]
    void              sub_0a06690(uint32_t a, void* b, void* c);                  // 0xa06690
    void              sub_0a066f0(uint32_t* pA, uint32_t* pB);                    // 0xa066f0
    void              sub_0a06770(void* pArg);                                    // 0xa06770

    const char*           m_00;          // +0x00 [V] printed with %s by DebugPrint
    uint32_t              m_08;          // +0x08 [V] (instance +0x98, sub_09e2b40)
    uint8_t               pad_0c[0x5c];
    uint64_t              m_flags;       // +0x68 [V] bits printed by DebugPrint
    Unk_Mat44*            m_70;          // +0x70 [V] 0x40-aligned identity matrix (0xa06020)
    uint8_t               pad_78[0x18];
    Unk_SnapshotNodeHeap* m_pHeap;       // +0x90 [V]
    uint32_t              m_rootIndex;   // +0x98 [V] -1: none
};

// Overlay object owned by the track (anim-overlay.cpp, TU 1104).  0x20 bytes [V].
struct Unk_AnimOverlay
{
    Unk_AnimOverlay();                                              // 0x9eecc0
    uint8_t sub_09edde0(uint32_t a, bool b);                        // 0x9edde0
    void    Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);    // 0x9eee30

    uint8_t pad_00[0x20];
};

// 16-byte value constructed by 0xa0cbe0 (TU 1126; zeroes it).  Contents UNRESOLVED;
// 16-byte aligned [V stack slot in 0x9f1420].
struct alignas(16) Unk_AnimStateUpdateArg
{
    Unk_AnimStateUpdateArg();   // 0xa0cbe0
    uint64_t m_00;
    uint64_t m_08;
};

// Anim state instance (TU 1099, not reconstructed).  The snapshot is embedded at +0x90.
class Unk_AnimStateInstance
{
public:
    void              sub_09e2ad0(const Unk_AnimTreeKeyRecord* pRec, Unk_AnimOverlay* pOverlay);  // 0x9e2ad0
    uint32_t          sub_09e2b40() const;                         // 0x9e2b40 snapshot m_08
    void              sub_09e2cc0(const BoundFrame& frame);        // 0x9e2cc0 m_frame = frame
    void              sub_09e2cd0();                               // 0x9e2cd0
    Unk_AnimStateDesc* sub_09e2ce0() const;                        // 0x9e2ce0 m_168
    const BoundFrame& sub_09e2d40() const;                         // 0x9e2d40 m_frame
    void              sub_09e2d70();                               // 0x9e2d70
    float             sub_09e2e50() const;                         // 0x9e2e50 m_158 (phase)
    void              sub_09e2e80(const Unk_Vec4& posWs);          // 0x9e2e80 m_frame.sub_0a7c000
    void              sub_09e30a0(bool first, Unk_AnimStateUpdateArg* pArg, float f);   // 0x9e30a0

    Unk_AnimStateSnapshot* GetSnapshot() { return (Unk_AnimStateSnapshot*)m_snapshot; }

    BoundFrame m_frame;            // +0x000 [V] (0x9e2cc0, 0x9e2e80)
    uint8_t    pad_60[0x30];
    uint8_t    m_snapshot[0x9c];   // +0x090 [V] Unk_AnimStateSnapshot (its +0x08 is read here directly, 0x9f145e)
    uint8_t    m_12c;              // +0x12c [V] bit 0: "flip" in DebugPrint
    uint8_t    pad_12d[3];
    void*      m_130;              // +0x130 [V]
    uint8_t    pad_138[0xc];
    uint32_t   m_144;              // +0x144 [V]
    float      m_148;              // +0x148 [V] blend
    uint8_t    pad_14c[8];
    float      m_154;              // +0x154 [V] blend target [I]
    float      m_158;              // +0x158 [V] phase
    uint8_t    pad_15c[4];
    float      m_160;              // +0x160 [V]
    uint32_t   pad_164;
    Unk_AnimStateDesc* m_168;      // +0x168 [V]
    uint8_t    pad_170[4];
    uint32_t   m_frozen : 1;       // +0x174 bit 0 [V] (" [frozen]" in DebugPrint)
    uint32_t   m_174_1 : 6;
    uint32_t   m_174_7 : 1;        // +0x174 bit 7 [V]
};

// Instance track (TU 1106).  [V]
class Unk_AnimStateInstanceTrack
{
public:
    void Allocate(uint32_t maxInstances, const struct Unk_AnimTrackInit* pInit);   // 0x9f0dc0 [N]
    void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);                       // 0x9f0e90
    void DebugPrint(uint32_t channel, uint8_t a, uint8_t b);                        // 0x9f0f40
    void GenerateCommands(Unk_AnimCmdList* pList, uint32_t a, bool blend, uint32_t instance,
                          const void* pInfo, float fade, int32_t mode, Unk_AnimCmdCallback cb,
                          uint32_t b, void* p38);                                    // 0x9f1040
    void sub_09f13e0();                                                              // 0x9f13e0
    void sub_09f1420(const Unk_AnimTreeKeySource* pSource);                          // 0x9f1420
    void sub_09f14c0(const BoundFrame& frame, bool (*pFilter)(uint32_t));            // 0x9f14c0
    void sub_09f1560(const Unk_Vec4& posWs, bool (*pFilter)(uint32_t));              // 0x9f1560
    void sub_09f1860(const Locator& from, const Locator& to);                        // 0x9f1860
    float sub_09b7790() const;                                                       // 0x9b7790 (TU 1070)

    Unk_AnimStateInstance** m_ppInstanceList;   // +0x00 [N]
    Unk_AnimOverlay*        m_pOverlay;         // +0x08
    uint16_t                m_capacity;         // +0x10
    uint16_t                m_numInstances;     // +0x12
};

// Argument of Allocate (caller 0x9cc200): a byte and a bit read from the word at +0x18. [V]
struct Unk_AnimTrackInit
{
    uint8_t  pad_00[0x18];
    uint32_t m_18 : 8;
    uint32_t m_18_8 : 8;
    uint32_t m_18_16 : 1;
};

void sub_09f1600(BoundFrame* pFrame, const Locator& from, const Locator& to);   // 0x9f1600
void sub_09dc490(float f);                                                       // 0x9dc490 (TU 1095) sets g_17255a0
const Unk_AnimTreeKeyRecord* sub_09b4c20(const Unk_AnimTreeKeySource* pSource, uint32_t key);   // 0x9b4c20 (TU 1065) record with m_key == key, or NULL
float sub_09dc4c0();   // 0x9dc4c0 (TU 1095 nd-anim-util.cpp) scaled frame delta, 0 when not positive (o55-ndnet-2)
// 0x9f99e0 (TU 1114 anim-control.cpp): entry for an animation id in an anim control (o55-ndnet-2).
// Only the members net-phase-snapshot.cpp reads; types UNRESOLVED.
struct Unk_9f99e0_Clip {
    uint8_t pad_00[0x1c];
    float   field_1c;      // +0x1c [V] multiplied with field_24
    uint8_t pad_20[4];
    float   field_24;      // +0x24 [V] > 0 tested
};
struct Unk_9f99e0_Entry {
    uint8_t          pad_00[0x28];
    Unk_9f99e0_Clip *field_28;   // +0x28 [V]
};
Unk_9f99e0_Entry* sub_09f99e0(void* pAnimControl, uint32_t id);   // 0x9f99e0

// ---------------------------------------------------------------------------
// DC anim states and their transitions (anim-state.cpp, TU 1112; appended by o55-ndanim-2).
// Layouts [V] from TU 1112, roles [I]; type names placeholders (AnimTransitionActive [N]
// is the only name with evidence).
// ---------------------------------------------------------------------------
struct Unk_DcAnimState;
struct Unk_AnimTable;   // anim-table.cpp (TU 1091)

struct Unk_DcAnimTransitionGroup;
struct Unk_DcAnimTransition   // 0x50 bytes [V] (array stride)
{
    uint32_t                         m_name;          // +0x00 [V] compared with the requested name
    uint32_t                         m_flags;         // +0x04 [V] 0x40 sub-group, 0x80 disabled [I], 0x200 needs
                                                      //       the target's anim, 0x10000 target id must match
    void**                           m_ppConditions;  // +0x08 [V] (AnimTransitionActive)
    uint32_t                         m_numConditions; // +0x10 [V] (AnimTransitionActive)
    uint8_t                          pad_14[0xc];
    const Unk_DcAnimState*           m_pTarget;       // +0x20 [V]
    const Unk_DcAnimTransitionGroup* m_pSubGroup;     // +0x28 [V] when m_flags & 0x40
    uint8_t                          pad_30[0x20];
};

struct Unk_DcAnimTransitionGroup
{
    uint32_t                    m_count;          // +0x00 [V]
    uint32_t                    pad_04;
    const Unk_DcAnimTransition* m_pTransitions;   // +0x08 [V]
};

struct Unk_DcAnimState
{
    uint8_t                          pad_00[8];
    uint32_t                         m_id;          // +0x08 [V]
    uint8_t                          pad_0c[0x14];
    uint32_t                         m_animName;    // +0x20 [V] looked up in the anim table
    uint8_t                          pad_24[0xc];
    const Unk_DcAnimTransitionGroup* m_pTransitions;         // +0x30 [V] searched first
    const Unk_DcAnimTransitionGroup* m_pDefaultTransitions;  // +0x38 [V] fallback [I]
};

// Context passed down to AnimTransitionActive.  [V]
struct Unk_AnimTransitionContext
{
    void*                m_00;        // +0x00
    const Unk_AnimTable* m_pTable;    // +0x08
    Unk_AnimOverlay*     m_pOverlay;  // +0x10
};

// Blendable transform of three vectors (0x30 bytes) [V 0x9f53d0].
struct Unk_AnimXform
{
    Unk_Vec4 m_00;   // +0x00 lerped
    Unk_Vec4 m_10;   // +0x10 blended through sub_0cd19b0 (rotation [I])
    Unk_Vec4 m_20;   // +0x20 lerped
};

// Object of 0x2030 bytes built (operator new, ctor 0xa06e90, TU 1121) under a scoped temp
// allocator to resolve a state; slot 0 returns the resolved state.  [V]
class Unk_AnimStateResolver
{
public:
    Unk_AnimStateResolver();   // 0xa06e90
    virtual const Unk_DcAnimState* Resolve(const Unk_DcAnimState* pState, uint32_t id, void* pArg);   // +0x00
    uint8_t pad_08[0x2028];
};

// Visitor dispatched on the DC type id of an object (0x9f5800).
struct Unk_DcTypedObject
{
    uint32_t m_typeId;   // +0x00 [V] string id of the type
};
class Unk_DcTypeVisitor
{
public:
    virtual void vf_00(const Unk_DcTypedObject* p);   // id 0xef949d7d
    virtual void vf_08(const Unk_DcTypedObject* p);   // id 0xb249ac72
    virtual void vf_10(const Unk_DcTypedObject* p);   // id 0x1c3f471c
};

uint32_t    sub_09eee70(Unk_AnimOverlay* pOverlay, uint32_t name);        // 0x9eee70 (anim-overlay.cpp) remapped name [I]
const void* sub_09d8120(const Unk_AnimTable* pTable, uint32_t name);      // 0x9d8120 (anim-table.cpp) anim lookup [I]
bool        AnimTransitionActive(const Unk_DcAnimTransition* pTransition, const Unk_AnimTransitionContext* pCtx);   // 0x9f5a80 [N]

bool                        sub_09f53b0(const Unk_DcAnimTransition* pTransition, uint32_t id);
void                        sub_09f53d0(Unk_AnimXform* pOut, const Unk_AnimXform* pA, const Unk_AnimXform* pB, float t);
void                        sub_09f5800(const Unk_DcTypedObject* p, Unk_DcTypeVisitor* pVisitor);
bool                        sub_09f5840(const Unk_DcAnimTransitionGroup* pGroup, uint32_t name, const Unk_AnimTable* pTable, Unk_AnimOverlay* pOverlay);
const Unk_DcAnimTransition* sub_09f5970(const Unk_DcAnimTransitionGroup* pGroup, uint32_t name);
const Unk_DcAnimTransition* sub_09f59d0(const Unk_DcAnimTransitionGroup* pGroup, const Unk_DcAnimState* pTarget, uint32_t id);
const Unk_DcAnimTransition* sub_09f5d60(const Unk_DcAnimTransitionGroup* pGroup, uint32_t name, const Unk_AnimTransitionContext* pCtx);
const Unk_DcAnimTransition* sub_09f5e00(const Unk_DcAnimTransitionGroup* pGroup, uint32_t id, const Unk_AnimTransitionContext* pCtx);
const Unk_DcAnimTransition* sub_09f5ea0(const Unk_DcAnimState* pState, uint32_t id, void* pArg);
const Unk_DcAnimTransition* sub_09f5f40(const Unk_DcAnimState* pState, uint32_t id, void* pArg, Unk_AnimStateResolver* pResolver);
const Unk_DcAnimTransition* sub_09f6000(const Unk_DcAnimState* pState, uint32_t name, const Unk_AnimTransitionContext* pCtx);
const Unk_DcAnimTransition* sub_09f6060(const Unk_DcAnimState* pState, uint32_t name, const Unk_AnimTransitionContext* pCtx);
const Unk_DcAnimTransition* sub_09f60c0(const Unk_DcAnimState* pState, uint32_t id, const Unk_AnimTransitionContext* pCtx);
const Unk_DcAnimTransition* sub_09f6120(const Unk_DcAnimState* pState, uint32_t id, const Unk_AnimTransitionContext* pCtx);
bool                        sub_09f6180(const Unk_DcAnimState* pState, uint32_t name, const Unk_AnimTable* pTable, Unk_AnimOverlay* pOverlay);
bool                        sub_09f61e0(const Unk_DcAnimState* pState, uint32_t name, const Unk_AnimTable* pTable, Unk_AnimOverlay* pOverlay);
bool                        sub_09f6240(const Unk_DcAnimTransitionGroup* pGroup, uint32_t name);
bool                        sub_09f62b0(const Unk_DcAnimState* pState, uint32_t name);
