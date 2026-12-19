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
#include <string.h>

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

    uint32_t m_type;   // +0x08 [V] constructor argument (0x9c6d76); 1 simple, 2 state layer [V 0x9c8576] (o55-ndanim-3)
    uint32_t pad_0c;
    const struct Unk_AnimTable* m_10;   // +0x10 [V] ctor arg a; returned by 0x9c6e30; anim lookups (0x9e1050) (o55-ndanim-4)
    struct Unk_AnimOverlay*     m_18;   // +0x18 [V] ctor arg b; name remap (0x9e1050), set by 0x9e2410 (o55-ndanim-4)
    uint32_t m_20;     // +0x20 Setup a
    uint32_t m_24;     // +0x24 Setup b; blend mode (0x9c6e20, 'GetBlendMode' in ss-animate assert text)
    float    m_fade;   // +0x28
    float    m_2c;     // +0x2c [V 0x9f5120] fade target [I] (o55-ndanim-4)
    float    m_30;     // +0x30
    float    m_34;     // +0x34 [V 0x9f5120] fade time [I]
    float    m_38;     // +0x38 [V 0x9f5120] fade start (copy of m_fade) [I]
    uint8_t  m_3c;     // +0x3c [V 0x9f5120] fade curve/mode [I]
    uint8_t  m_3d;     // +0x3d [V 0x9f5120, 0x9c6df0]
    uint8_t  m_3e;     // +0x3e when set, BeginStepInternal passes NULL instead of the control [I role]
    uint8_t  pad_3f;
};

// AnimLayer non-virtual members in TUs 1078 / 1111 (not reconstructed; o55-ndanim-4).
int32_t                     sub_09c6e20(const AnimLayer* pLayer);   // 0x9c6e20 returns m_24 (blend mode)
const struct Unk_AnimTable* sub_09c6e30(const AnimLayer* pLayer);   // 0x9c6e30 returns m_10
void sub_09f5120(AnimLayer* pLayer, float target, float time, uint8_t mode);   // 0x9f5120 start a fade [I]; callers set the floats up first [V 0x540360, 0x5415c0, 0x49c350]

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
// g_171fad8 (listener list head) is file-static in mesh-table.cpp [V rip-relative].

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
    uint32_t   m_18;           // +0x18 [V 0x9b7ede] frames per chunk [I] (o55-ndanim-20)
    uint32_t   pad_1c;
    uint32_t*  m_20;           // +0x20 [V 0x9b83e7] per stream: chunk count [I] (o55-ndanim-20)
    uint8_t    pad_28[8];
    uint32_t*** m_30;          // +0x30 [V 0x9b82e0] per slot, per anim, per chunk: data size (o55-ndanim-20)
    const char** m_38;         // +0x38 [V 0x9b8b07] per stream: file name (%s.stm) (o55-ndanim-20)
    uint32_t*  m_40;           // +0x40 [V] 0x9b9d70
    struct Unk_AnimStream* m_48;   // +0x48 [V 0x9b98b9] stream object registered by AllocateStream (o55-ndanim-20)
};

struct Unk_AnimStreamChunk     // 0x20 bytes [V] 0x9b9d70 (index << 5)
{
    uint32_t m_00;             // +0x00 [V 0x9b80d0] chunk number (unsigned compares) (o55-ndanim-20)
    float    m_04;             // +0x04 [V 0x9b8a60] start phase (o55-ndanim-20)
    float    m_08;             // +0x08 [V 0x9b8a67] end phase (1.0001 for the last) (o55-ndanim-20)
    uint32_t pad_0c;
    char*    m_10;             // +0x10 [V 0x9b81ec] chunk data buffer (o55-ndanim-20)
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
    uint32_t              pad_14;
    int32_t*              m_18;             // +0x18 [V 0x9b8ec8] per slot: anim index in the buffer list, -1 none (o55-ndanim-20)
    float                 m_desiredPhase;   // +0x20 [N]
    uint32_t              pad_24;
    const void**          m_28;             // +0x28 [V] anim header per buffer slot (UpdateHeader)
    Unk_AnimStreamBuffer* m_pStreamBuffer;  // +0x30 [N]
    int32_t               m_numChunks;      // +0x38 [V] 0x9b9d70
    uint32_t              pad_3c;
    Unk_AnimStreamChunk*  m_40;             // +0x40 [V]
    struct Unk_AnimStreamLoader* m_pStreamLoader;   // +0x48 [N 'm_pStreamLoader == NULL'] (o55-ndanim-20)
    int32_t               m_50;             // +0x50 [V 0x9b9221] 1: stream failed, no more requests [I] (o55-ndanim-20)
    uint32_t              m_54;             // +0x54 [V 0x9b83db] last requested chunk number (o55-ndanim-20)
    uint32_t              m_58;             // +0x58 [V 0x9b900a] frame stamp of the last Attach (o55-ndanim-20)
    uint32_t              m_5c;             // +0x5c [V 0x9b8d7b] index in AnimStreamManager (lock index) (o55-ndanim-20)

    // anim-streaming.cpp (TU 1071), o55-ndanim-20.  Names [N] from assert function text.
    bool        LoadFirstChunk(int32_t slot);                         // 0x9b7d60 [N]
    uint32_t    sub_09b7e90(float phase);                             // 0x9b7e90 chunk number at phase (>= 1)
    const void* sub_09b7f00() const;                                  // 0x9b7f00 first attached header
    void        sub_09b7f30(float phase);                             // 0x9b7f30 drop chunks behind phase
    int32_t     sub_09b80d0() const;                                  // 0x9b80d0 lowest chunk number after chunk 0, -1 none
    float       sub_09b8120() const;                                  // 0x9b8120 its start phase
    void        sub_09b8170();                                        // 0x9b8170 give the loader back (close)
    void        sub_09b81b0(uint32_t chunkIndex, uint32_t chunkNum);  // 0x9b81b0 per-slot pointers into a chunk
    int32_t     sub_09b8230();                                        // 0x9b8230 total data size
    int32_t     sub_09b82b0(int32_t chunkNum);                        // 0x9b82b0 size of a chunk
    int32_t     sub_09b8300(int32_t chunkNum);                        // 0x9b8300 file offset of a chunk
    void        RequestNextChunk(float phase);                        // 0x9b8380 [N]
    void        AcquireStream();                                      // 0x9b8940 [N]
    bool        sub_09b8a40(float phase) const;                       // 0x9b8a40 a chunk covers phase
    void        sub_09b8a90();                                        // 0x9b8a90 restart
    void        sub_09b8ab0(Unk_AnimStreamBuffer* pBuffer);           // 0x9b8ab0 init
    void        sub_09b8b00(int32_t streamIndex, char* pPath);        // 0x9b8b00 .stm path
    int32_t     sub_09b8b60();                                        // 0x9b8b60 stream count
    void        sub_09b8c80();                                        // 0x9b8c80 close and detach all
    void        sub_09b90e0(float phase);                             // 0x9b90e0 set m_desiredPhase
    void        sub_09b9100();                                        // 0x9b9100 detach all (locked)
    void        sub_09b91e0();                                        // 0x9b91e0 update
    void*       sub_09b9270(uint32_t animId);                         // 0x9b9270 chunk entry at the phase
    const char* sub_09b9310() const;                                  // 0x9b9310 current stream name
    bool        sub_09b9330(const void* pEntry) const;                // 0x9b9330 holds chunk entry
    struct Unk_9f99e0_Entry* sub_09b93d0(const struct Unk_9f99e0_Entry* pEntry);   // 0x9b93d0 anim of a chunk entry
    float       sub_09b9480() const;                                  // 0x9b9480 phase within the current chunk
    bool        sub_09b94d0() const;                                  // 0x9b94d0 more than the first chunk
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
    // anim-streaming.cpp (TU 1071), o55-ndanim-20.
    Unk_AnimStream* sub_09b9520(const void* pEntry);                       // 0x9b9520 stream holding a chunk entry
    void            sub_09b95c0();                                         // 0x9b95c0 sub_09b8c80 on every stream
    void            sub_09b9650();                                         // 0x9b9650 sub_09b8a90 on every stream
    void            sub_09b9690();                                         // 0x9b9690 update every stream
    void            sub_09b9760();                                         // 0x9b9760 sub_09b9100 on every stream
    Unk_AnimStream* AllocateStream(Unk_AnimStreamBuffer* pBuffer);         // 0x9b9870 [N]
    void            FreeStream(Unk_AnimStreamBuffer* pBuffer);             // 0x9b9940 [N]

    int32_t            m_numStreams;                  // +0x000 [N]
    Unk_AnimStream*    m_pStreams[kMaxAnimStreams];   // +0x008 [V]
    uint64_t           pad_198;
    Unk_AnimStreamLock m_locks[kMaxAnimStreams];      // +0x1a0 [V] 0x9b9100
};

extern AnimStreamManager g_1724d20;

float sub_09d88f0(const void* pAnim, uint32_t animId, float defaultPhase);   // 0x9d88f0

#include "unk/sce-fios2.h"   // Unk_FiosStat

// Stream file reader (anim-streaming.cpp TU 1071, o55-ndanim-20).  0x78 bytes [V 0x9b8ce0 stride];
// vtable vt_14ea858 (11 slots, no destructor) [V relptrs].  Op/handle names [N] (assert text).
// Class name UNRESOLVED.  Ops are Unk_FileSystem op handles (unk/ndlib-io.h).
struct Unk_AnimStreamLoader
{
    Unk_AnimStreamLoader();                                      // inline in 0x9b8ce0
    virtual bool    vf00() const;                                // 0x9ba510 a read is pending
    virtual int64_t vf08();                                      // 0x9ba520 file size once open, else -1
    virtual bool    Read(void* pBuf, int32_t offset, int32_t size, int32_t* pErr,
                         const char* pName);                     // 0x9ba590 [N]
    virtual void    vf18();                                      // 0x9ba830 close (async)
    virtual void    vf20();                                      // 0x9ba950 close (waits)
    virtual bool    vf28() const;                                // 0x9baac0 m_inUse
    virtual void    vf30();                                      // 0x9baad0 m_inUse = true
    virtual void    vf38();                                      // 0x9baae0 m_inUse = false
    virtual bool    vf40() const;                                // 0x9baaf0 any handle or op set
    virtual bool    vf48() const;                                // 0x9bab20 open and idle
    virtual bool    RequestOpen(const char* pName, int32_t* pErr);   // 0x9bab40 [N]

    int32_t  m_fileHandle;     // +0x08 [N]
    int32_t  m_fileOpenOp;     // +0x0c [N]
    int32_t  m_fileCloseOp;    // +0x10 [N]
    int32_t  m_fileReadOp;     // +0x14 [N]
    int32_t  m_fileStatOp;     // +0x18 [N]
    bool     m_1c;             // +0x1c [V 0x9bacb4] retrying in the second directory [I]
    uint8_t  pad_1d[3];
    struct Unk_FiosStat m_stat;   // +0x20 [V 0x9bacc7] FstatAsync result (0x50 bytes)
    bool     m_inUse;          // +0x70 [V]
    uint8_t  pad_71[3];
    int32_t  m_74;             // +0x74 [V] size of the pending read, -1 none
};

extern Unk_AnimStreamLoader* g_1715e78;   // [V 0x9b8d44] array of 60 loaders (sub_09b8ce0)
extern int32_t g_1715e80[32];             // [V 0x9b9f13] seek-ahead read ops (0x80 bytes to g_1715f00)
extern uint8_t g_1715f00[];               // [V 0x9ba747] one-byte read target (size UNRESOLVED)

void              sub_09b8ce0();                                          // 0x9b8ce0 create the loaders
void              sub_09b9a10(Unk_AnimStreamBuffer* pBuffer);             // 0x9b9a10 allocate + prefetch
void              sub_09b9ca0(Unk_AnimStreamBuffer* pBuffer);             // 0x9b9ca0 FreeStream
float             sub_09b9d70(const void* pEntry);                        // 0x9b9d70 phase of the holder
struct Unk_9f99e0_Entry* sub_09b9e20(const struct Unk_9f99e0_Entry* pEntry);   // 0x9b9e20
void              sub_09b9f00();                                          // 0x9b9f00 per-frame update
void              sub_09b9fb0();                                          // 0x9b9fb0
struct Unk_9f99e0_Entry* sub_09ba150(struct Unk_9f99e0_Entry* pAnim, uint32_t id, float phase);   // 0x9ba150
struct Unk_9f99e0_Entry* sub_09ba290(struct Unk_9f99e0_Entry* pAnim, uint32_t id);   // 0x9ba290 '-chunk-0' anim
void              sub_09ba2d0(struct Unk_9f99e0_Entry* pAnim, uint32_t id);   // 0x9ba2d0 restart the stream
float             sub_09ba3d0(struct Unk_9f99e0_Entry* pAnim, uint32_t id, float phase);   // 0x9ba3d0 1 when loaded
void              sub_09ba470();                                          // 0x9ba470
void              sub_09ba500();                                          // 0x9ba500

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

// Snapshot node heap (snapshot-node-heap.cpp, TU 1073).  Nodes live in a relocatable heap
// (m_reloHeap [N], assert text 'idx < m_reloHeap.GetMaxRecordCount()'), addressed by record
// index.  Layout [V 0x9bb3b0 / 0x9bb410 / 0x9bb4b0]; class name is a placeholder.
#include "../../shared/ndlib/memory/relocatable-heap.h"   // RelocatableHeap (0xf8 bytes)
class Unk_AnimSnapshotNode;   // below
// 16-byte aligned: allocated with operator new(0x120) at 0x49e1c2 and 0x9cca5a (fields end at +0x118).
class alignas(16) Unk_SnapshotNodeHeap
{
public:
    void      Init(void* pMem, uint64_t numBytes, uint32_t maxNumItems, uint32_t heapId);   // 0x9bb3b0
    void      Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);                         // 0x9bb3f0
    void      sub_09bb400(void* a, void* b);                                               // 0x9bb400
    void      Print(uint32_t channel) const;                                               // 0x9bb410
    void      Update();                                                                    // 0x9bb4b0
    // Returns a node pointer: the inlined callers in 0xa06170 / 0xa06610 test it without a cast.
    Unk_AnimSnapshotNode* GetNodeByIndex(uint32_t idx) const;   // 0x9bb530 [N]; &g_1725780 for idx -1
    uint8_t*  AllocNode(uint32_t type, uint32_t* pIndex);                                  // 0x9bb5f0
    void      ReleaseNode(uint32_t idx);                                                   // 0x9bb6b0 [N]
    uint32_t  GetMaxNodeCount() const;                                                     // 0x9bb760

    RelocatableHeap m_reloHeap;      // +0x000 (0xf8 bytes) [N]
    uint8_t         pad_f8[8];
    uint32_t        m_numBytes;      // +0x100 [V]
    uint32_t        m_highRecords;   // +0x104 [V] most records in use
    uint32_t        m_highUsed;      // +0x108 [V] most bytes in use
    uint64_t        m_frame;         // +0x110 [V] frame of the last update [I]
};

// Returned by value through a hidden pointer from the node's slot 0x90.  16 bytes [V 0x9ca6d0:
// the blend node ORs two results with one 16-byte store; 0x9ca150 tests a & ~b over both
// qwords].  A 16-byte value returned in memory is not trivially copyable: the user-provided
// copy constructor is INFERRED from that (o55-ndanim-5; was a 0x20-byte guess).
struct Unk_AnimValidBits
{
    uint64_t m_bits[2];

    Unk_AnimValidBits() {}
    Unk_AnimValidBits(const Unk_AnimValidBits& o) { m_bits[0] = o.m_bits[0]; m_bits[1] = o.m_bits[1]; }
};

// Anim state description reached from instance +0x168 (DC data [I]).  [V 0xa06200]
struct Unk_AnimStateDescSub
{
    uint8_t pad_00[0x30];
    float   m_facingDiff;   // +0x30 printed as "facing-diff"
};
struct Unk_AnimStateDesc   // 0x30 bytes [V copied by value as a script argument, 0x9cf0d8]
{
    void*                       m_00;   // +0x00 copied into the print context
    union {                             // (union views added by o55-ndanim-18, TU 1069; offsets unchanged)
        uint64_t                pad_08;
        void*                   m_08;   // +0x08 [V 0x9b6827] block of m_1c bytes (new[] align 16)
    };
    const Unk_AnimStateDescSub* m_10;   // +0x10
    union {
        uint8_t                 pad_18[0x18];   // (+0x1c, +0x20 sizes of the +0x08/+0x10 blocks [V 0x9e2646])
        struct {
            uint32_t            m_18;
            int32_t             m_1c;   // +0x1c [V 0x9b680f] signed (movsxd) size of the m_08 block
            int32_t             m_20;   // +0x20 [V 0x9b6846] signed size of the m_10 block
        };
    };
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

// Snapshot tree node: AnimSnapshotNode [N: type record 0x1716358 'AnimSnapshotNode', built by the
// static initialiser 0x9c5840] (anim-snapshot-node.cpp, TU 1076; o55-ndanim-5).  Abstract (null
// factory); vtable vt_14ea9d8, 33 slots [V relptrs / __cxa_pure_virtual imports].  Nodes live in
// the snapshot node heap and refer to each other by heap record index.  Slot names are
// placeholders unless noted; slot 0x68 is RefreshBreadth [N: the blend override's assert].
// Slots marked "pure" hold __cxa_pure_virtual in the image; they are not declared `= 0` here
// because g_1725780 below is declared with this type.
struct Unk_TypeRecord;                 // unk/ndlib-util.h
class  Unk_AnimSnapshotNode;
// Callback of the node walks (slots 0xf0 / 0xf8): called for every node of the requested type
// with the accumulated weight [V 0x9c55e0: fn(pSnap, node, ctx, weight)].
typedef void (*Unk_AnimNodeVisitFn)(const Unk_AnimStateSnapshot* pSnap, const Unk_AnimSnapshotNode* pNode,
                                    void* pCtx, float weight);
typedef void (*Unk_AnimNodeVisitMutFn)(Unk_AnimStateSnapshot* pSnap, Unk_AnimSnapshotNode* pNode,
                                       void* pCtx, float weight);
// Object handed to slot 0xc8: combines the results of two subtrees [V 0x9caeb0 slot 0x18].
class Unk_AnimSnapshotNodeCombiner
{
public:
    virtual void  vf_00(); virtual void vf_08(); virtual void vf_10();
    virtual void* vf_18(void* pA, void* pB, float blend);   // +0x18 [V 0x9caf33]
};
class Unk_AnimSnapshotNode
{
public:
    Unk_AnimSnapshotNode(uint32_t typeId, uint32_t dcType, uint32_t index);   // 0x9c5530
    virtual ~Unk_AnimSnapshotNode() {}   // +0x00 / +0x08 (0x9c57c0 / 0x9c57d0); inline [V: the blend destructor
                                         // 0x9cafb0 is a bare ret, no call to it]
    virtual void        Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);   // +0x10 0x9c5580 relocates m_20
    virtual void        vf_18() {}               // +0x18 0x17fb0 (TU 10: an empty inline virtual emitted once); args UNRESOLVED
    virtual bool        vf_20();                 // +0x20 0x9c57e0 true; args UNRESOLVED
    virtual uint64_t    vf_28() { return 0; }    // +0x28 0x17fd0 (TU 10: inline, returns 0); args/type UNRESOLVED
    virtual const char* vf_30();                 // +0x30 0x9c55a0 "" (a name [I]); args UNRESOLVED
    virtual void*       vf_38();                 // +0x38 0x9c57f0 m_20
    virtual void        vf_40();                 // +0x40 0x9c5800 empty; args UNRESOLVED
    virtual void        vf_48();                 // +0x48 0x9c5810 empty; args UNRESOLVED
    virtual void vf_50(Unk_AnimStateSnapshot* pSnap, const struct Unk_AnimNodeDesc* pDesc,
                       struct Unk_AnimSnapshotBuildCtx* pCtx, struct Unk_AnimSnapshotBuildOut* pOut);   // +0x50 pure [V 0x9cf5c7] build
    virtual bool vf_58(Unk_AnimStateSnapshot* pSnap);                                         // +0x58 pure [V 0x9cfc73]
    virtual bool vf_60(Unk_AnimStateSnapshot* pSnap, bool a, void* pArg, float f);            // +0x60 pure [V 0x9cf9ff] (pArg: Unk_AnimStateDesc [V 0x9c9e33])
    virtual uint8_t vf_68(Unk_AnimStateSnapshot* pSnap);                                      // +0x68 pure RefreshBreadth [N] [V 0x9cf33f]
    virtual void vf_70(Unk_AnimStateSnapshot* pSnap, void* pArg, float f);                    // +0x70 pure [V 0x9cfa90]
    virtual void GenerateAnimCommands(Unk_AnimStateSnapshot* pSnap, Unk_AnimCmdList* pList,
                                      uint32_t instance, Unk_AnimSnapshotCmdContext* pCtx);   // +0x78 pure
    virtual void     vf_80(Unk_SnapshotNodeHeap* pHeap);                                      // +0x80 0x9c5570 releases the node
    virtual uint32_t Clone(Unk_SnapshotNodeHeap* pDst, Unk_SnapshotNodeHeap* pSrc);           // +0x88 0x9c56e0 [N]; index of the copy
    virtual Unk_AnimValidBits GetValidBits(Unk_AnimStateSnapshot* pSnap, uint32_t arg);       // +0x90 pure
    virtual bool vf_98(Unk_AnimStateSnapshot* pSnap);                                         // +0x98 pure [V 0x9c9cf2]
    virtual bool vf_a0(Unk_AnimStateSnapshot* pSnap);                                         // +0xa0 0x9c5820 true
    virtual bool HasLoopingAnim(Unk_AnimStateSnapshot* pSnap);                                // +0xa8 pure
    virtual void vf_b0(Unk_AnimStateSnapshot* pSnap, struct Unk_AnimPhaseCtx* pCtx, float f); // +0xb0 pure [V 0x9d00ac]
    virtual bool vf_b8(Unk_AnimStateSnapshot* pSnap, struct Unk_AnimEvalResult* pResult,
                       struct Unk_AnimEvalCtx* pCtx, bool b, void* pArg);                     // +0xb8 pure [V 0x9cfeed]
    virtual bool vf_c0(Unk_AnimStateSnapshot* pSnap, struct Unk_AnimEvalResult* pResult,
                       struct Unk_AnimEvalCtx* pCtx, bool b);                                 // +0xc0 0x9c5830 false [V 0x9d0009]
    virtual void* vf_c8(void* pArg, Unk_AnimStateSnapshot* pSnap);                            // +0xc8 0x9c57b0 NULL (pArg: Unk_AnimSnapshotNodeCombiner)
    virtual void vf_d0(Unk_SnapshotNodeHeap* pHeap, uint32_t* pA, uint32_t* pB);             // +0xd0 0x9c5770 adds the node size / count
    virtual void DebugPrint(Unk_AnimStateSnapshot* pSnap, Unk_AnimSnapshotPrintCtx* pCtx);   // +0xd8 pure
    virtual void vf_e0();                                                                     // +0xe0 pure; args UNRESOLVED
    virtual Unk_AnimSnapshotNode* vf_e8(Unk_AnimStateSnapshot* pSnap, uint32_t typeId);       // +0xe8 0x9c55b0 node of a type
    virtual void vf_f0(const Unk_AnimStateSnapshot* pSnap, uint32_t typeId, Unk_AnimNodeVisitFn fn,
                       void* pCtx, float weight) const;                                       // +0xf0 0x9c55e0
    virtual void vf_f8(Unk_AnimStateSnapshot* pSnap, uint32_t typeId, Unk_AnimNodeVisitMutFn fn,
                       void* pCtx, float weight);                                             // +0xf8 0x9c5670
    virtual void vf_100(Unk_AnimStateSnapshot* pSnap, void* pArg, float f);                   // +0x100 pure [V 0x9ca627]

    void sub_09c55c0(Unk_AnimStateSnapshot* pSnap, uint32_t a, void* b, void* c);   // 0x9c55c0 vf_f0 with weight 1
    void sub_09c5650(Unk_AnimStateSnapshot* pSnap, uint32_t a, void* b, void* c);   // 0x9c5650 vf_f8 with weight 1

    uint32_t              m_typeId;   // +0x08 [V] type factory id (heap allocation type, node library key of the size)
    uint32_t              m_dcType;   // +0x0c [V] DC type of the description (0xb249ac72 for a blend)
    const Unk_TypeRecord* m_pType;    // +0x10 [V] type record of m_typeId
    uint32_t              m_index;    // +0x18 [V] own heap record index (released by slot 0x80)
    uint32_t              pad_1c;
    void*                 m_20;       // +0x20 [V] relocated by slot 0x10, returned by slot 0x38; NULL at construction
};

// Node returned for index -1 [V lea_bss in 0x9bb530 and 0xa06150]; BSS, so its vtable is
// set by a static constructor.  UNRESOLVED: which TU defines it.
extern Unk_AnimSnapshotNode g_1725780;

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

    // anim-state-snapshot-step.cpp (TU 1085; o55-ndanim-3)
    void              SnapshotAnimState(const Unk_AnimTreeKeyRecord* pState, const Unk_AnimTreeTable* pTreeTable,
                                        struct Unk_AnimOverlay* pOverlay, struct Unk_AnimOverlay* pOverlay2,
                                        const struct Unk_AnimTable* pTable, const Unk_AnimStateDesc* pDesc);   // 0x9cefd0 [N]
    void              sub_09cf380(const struct Unk_AnimStateOverride* pOverride);                     // 0x9cf380
    bool              sub_09cf400(const Unk_AnimStateDesc* pDesc);                                    // 0x9cf400
    uint32_t          sub_09cf4d0(const struct Unk_AnimNodeDesc* pNodeDesc, struct Unk_AnimSnapshotBuildCtx* pCtx,
                                  struct Unk_AnimSnapshotBuildOut* pOut);                             // 0x9cf4d0
    void              TransformState(struct Unk_AnimSnapshotBuildCtx* pCtx);                          // 0x9cf6a0 [N]
    void              RefreshPhasesAndBlends(bool a, void* pArg, float f);                            // 0x9cf970 [N]
    void              StepNodes(void* pArg, float f);                                                 // 0x9cfa10 [N]
    bool              sub_09cfaa0(const Unk_AnimStateDesc* pDesc);                                    // 0x9cfaa0
    bool              sub_09cfac0(uint32_t index, const Unk_AnimStateDesc* pDesc);                    // 0x9cfac0
    bool              sub_09cfc50();                                                                  // 0x9cfc50
    bool              sub_09cfd00(const Unk_AnimStateDesc* pDesc, const struct Unk_AnimTable* pTable);       // 0x9cfd00
    uint32_t          Evaluate(const struct Unk_AnimEvalKey* pKey, const uint32_t* pIds, uint32_t count,
                               struct Unk_AnimEvalResult* pResults, bool b1c, bool b, void* pArg, bool b1d,
                               float f);                                                              // 0x9cfe20 [N]
    uint32_t          EvaluateDelta(const struct Unk_AnimEvalKey* pKey, const uint32_t* pIds, uint32_t count,
                                    struct Unk_AnimEvalResult* pResults, bool b1c, bool b, bool b1d,
                                    float f18, float f14);                                            // 0x9cff40 [N]
    void              sub_09d0050(const struct Unk_AnimEvalKey* pKey, bool a, bool b, bool c,
                                  struct Unk_AnimPhaseOut* pOut, float f0, float f1);                 // 0x9d0050
    Unk_Mat44         sub_09d00e0() const;                                                            // 0x9d00e0
    void              sub_09d0110(const Unk_Mat44& m);                                                // 0x9d0110

    // +0x00..+0x70: copy of the 0x70-byte state record (SnapshotAnimState) [V 0x9cefd0]
    const char*           m_00;          // +0x00 [V] printed with %s by DebugPrint
    uint32_t              m_08;          // +0x08 [V] (instance +0x98, sub_09e2b40); tree-table key
    uint32_t              m_0c;          // +0x0c
    const struct Unk_AnimStateMapOwner* m_10;   // +0x10 [V 0x9cfd00]
    const struct Unk_AnimNodeDesc* m_pNodeDesc; // +0x18 [V] root node description; cleared once built
    uint32_t              m_animName;    // +0x20 [V] default when m_pAnimLambda is NULL
    uint32_t              m_24;          // +0x24
    const struct Unk_ScriptLambda* m_pMapKeyLambda;   // +0x28 [V 0x9cfd00] script id 0x1c4c042
    uint64_t              m_mapValue;    // +0x30 [V 0x9cfd00] DC map value
    uint64_t              m_38;          // +0x38
    uint64_t              m_40;          // +0x40 [V] (override +0x20, build output)
    uint64_t              m_48;          // +0x48 [V] (override +0x28)
    const struct Unk_ScriptLambda* m_pFlipLambda;     // +0x50 [V] script id 0x7158e004 -> m_flip
    uint64_t              m_58;          // +0x58
    const struct Unk_ScriptLambda* m_pAnimLambda;     // +0x60 [V] script id 0x54fbf9ea -> anim name
    uint64_t              m_flags;       // +0x68 [V] bits printed by DebugPrint
    Unk_Mat44*            m_70;          // +0x70 [V] 0x40-aligned identity matrix (0xa06020)
    struct Unk_AnimTableKey { uint32_t m_name, m_a, m_b; } m_animKey;   // +0x78 [V] sub_09d81d0 result
    int32_t               m_84;          // +0x84 [V 0x9cfc50] frames * 30 / clip +0x1c
    float                 m_88;          // +0x88 [V 0x9cfc50]
    uint32_t              pad_8c;
    Unk_SnapshotNodeHeap* m_pHeap;       // +0x90 [V]
    uint32_t              m_rootIndex;   // +0x98 [V] -1: none
    uint8_t               m_flip : 1;    // +0x9c bit 0 [V 0x9cf265] (instance +0x12c "flip")
};

// Overlay object owned by the track (anim-overlay.cpp, TU 1104).  0x20 bytes [V].
struct Unk_AnimOverlay
{
    Unk_AnimOverlay();                                              // 0x9eecc0
    bool    sub_09edde0(uint32_t a, bool b);                        // 0x9edde0 returns true [V 0x9edee6]
    void    Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);    // 0x9eee30
    // Remaining members and the field layout: o55-ndanim-6 (anim-overlay.cpp); see the
    // anim-overlay section at the end of this header.  Bitfield packing of +0x19/+0x1a INFERRED.
    void    ClearLayer(int32_t layerIndex);                                        // 0x9ee0b0 [N]
    void    sub_09ee4d0(uint32_t layerIndex, const struct Unk_DcAnimOverlaySet* pSet); // 0x9ee4d0 set a layer
    uint32_t sub_09ee8c0(uint32_t id) const;                                       // 0x9ee8c0 variant of id or 0
    void    sub_09ee910(uint32_t id, uint32_t count, bool random);                 // 0x9ee910 advance variant of id
    struct Unk_AnimRemapCache sub_09eeb30(const struct Unk_AnimRemapCache& cache); // 0x9eeb30 cached remap
    void    sub_09eece0();                                                         // 0x9eece0 update m_hash
    void    sub_09eed50();                                                         // 0x9eed50 random seed
    void    sub_09eed80(uint32_t seed);                                            // 0x9eed80 set seed
    uint32_t sub_09eeda0() const;                                                  // 0x9eeda0 get seed
    void    sub_09eedc0(const Unk_AnimOverlay* pOther);                            // 0x9eedc0 copy layers + variants
    void    sub_09eee10(const Unk_AnimOverlay* pOther);                            // 0x9eee10 copy variants
    void    sub_09ef3a0();                                                         // 0x9ef3a0 clear variant ids

    uint32_t                            m_hash;              // +0x00 [V] recomputed after every change
    uint32_t                            pad_04;
    const struct Unk_DcAnimOverlaySet** m_ppLayers;          // +0x08 [V] one set per layer (or NULL)
    struct Unk_AnimOverlayVariant*      m_pVariants;         // +0x10 [V] 4 entries (0x20 bytes, align 16)
    uint8_t                             m_numOverlayLayers;  // +0x18 [N] assert in ClearLayer
    uint8_t                             m_seedLo;            // +0x19 [V] bits 0..7 of the 23-bit seed
    uint16_t                            m_1a;                // +0x1a [V] bit 0: flag (Init arg); bits 1..15: seed bits 8..22
    uint32_t                            pad_1c;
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
    void              sub_09e2e90(void* p);                        // 0x9e2e90 (o55-ndanim-7: called by 0x9fc200 with layer m_4f0 +0x10)
    void              sub_09e30a0(bool first, Unk_AnimStateUpdateArg* pArg, float f);   // 0x9e30a0
    void              sub_09e2b50();                               // 0x9e2b50 (o55-ndanim-17: called by 0x9b75f0)
    uint8_t           sub_09e3d60(bool b, float f);                // 0x9e3d60 returns flag | result, 8-bit [I] (o55-ndanim-17)

    // TU 1069 (tu_1069.cpp, o55-ndanim-18): constructor, init, relocation and accessors.
    Unk_AnimStateInstance();                                       // 0x9b65b0
    void              sub_09b6620(void* p60, void* pTable, Unk_AnimOverlay* pOverlay, void* p138,
                                  Unk_SnapshotNodeHeap* pHeap, const uint32_t* pIds, uint32_t numIds,
                                  const Unk_AnimStateDesc* pDesc, bool b);   // 0x9b6620 init
    Unk_AnimValidBits sub_09b6880(uint32_t arg);                   // 0x9b6880 snapshot valid bits
    void              sub_09b68a0(int64_t delta, uintptr_t lo, uintptr_t hi);   // 0x9b68a0 relocate
    uint32_t          sub_09b6a20() const;                         // 0x9b6a20 snapshot anim key name
    struct Unk_9f99e0_Entry* sub_09b6a30() const;                  // 0x9b6a30 anim entry of the key
    uint32_t          sub_09b6a50(const uint32_t* pIds, uint32_t count, struct Unk_AnimEvalResult* pResults,
                                  bool b, void* pArg, bool b1d);  // 0x9b6a50 snapshot Evaluate
    uint32_t          sub_09b6ad0(const uint32_t* pIds, uint32_t count, struct Unk_AnimEvalResult* pResults,
                                  int32_t flipMode, bool b, void* pArg, bool b1d);   // 0x9b6ad0
    uint32_t          sub_09b6b70() const;                         // 0x9b6b70 clip +0x22 or 0
    float             sub_09b6bb0() const;                         // 0x9b6bb0 clip frame at m_158
    float             sub_09b6c00() const;                         // 0x9b6c00 clip frame at sub_09e2e70
    float             sub_09b6c50() const;                         // 0x9b6c50 clip frame at phase 1
    float             sub_09b6c90() const;                         // 0x9b6c90 clip +0x28 * +0x2c or 0
    const struct Unk_DcAnimTransition* sub_09b6cd0(uint32_t id, void* pArg,
                                                   class Unk_AnimStateResolver* pResolver);   // 0x9b6cd0
    Locator           sub_09b6d40(uint32_t id) const;              // 0x9b6d40 m_70 locator of id
    bool              sub_09b7080() const;                         // 0x9b7080 snapshot m_flags bit 3

    Unk_AnimStateSnapshot* GetSnapshot() { return (Unk_AnimStateSnapshot*)m_snapshot; }
    const Unk_AnimStateSnapshot* GetSnapshot() const { return (const Unk_AnimStateSnapshot*)m_snapshot; }

    BoundFrame m_frame;            // +0x000 [V] (0x9e2cc0, 0x9e2e80)
    void*      m_60;               // +0x060 [V 0x9b6644] (fields +0x60..+0x88, +0x138, +0x178..+0x184: o55-ndanim-18)
    uint32_t*  m_68;               // +0x068 [V 0x9b6d60] ids, m_88 entries
    Locator*   m_70;               // +0x070 [V 0x9b6d86] one locator per id
    Locator*   m_78;               // +0x078 [V 0x9b6e88] one locator per id
    Locator*   m_80;               // +0x080 [V 0x9b6e8c] one locator per id
    uint32_t   m_88;               // +0x088 [V 0x9b6d49] number of ids
    uint32_t   pad_8c;
    uint8_t    m_snapshot[0x9c];   // +0x090 [V] Unk_AnimStateSnapshot (its +0x08 is read here directly, 0x9f145e)
    uint8_t    m_12c;              // +0x12c [V] bit 0: "flip" in DebugPrint
    uint8_t    pad_12d[3];
    void*      m_130;              // +0x130 [V] anim table [I: 0x9e3b2b copies it to the transition context m_pTable]
    void*      m_138;              // +0x138 [V 0x9b664f]
    uint8_t    pad_140[4];
    uint32_t   m_144;              // +0x144 [V]
    float      m_148;              // +0x148 [V] blend
    uint8_t    pad_14c[8];
    float      m_154;              // +0x154 [V] blend target [I]
    float      m_158;              // +0x158 [V] phase
    uint8_t    pad_15c[4];
    float      m_160;              // +0x160 [V]
    uint32_t   m_164;              // +0x164 [V 0x9cdf30] key matched by the state layer (o55-ndanim-4)
    Unk_AnimStateDesc* m_168;      // +0x168 [V]
    uint8_t    pad_170[4];
    union {
        struct {
            uint32_t m_frozen : 1;  // +0x174 bit 0 [V] (" [frozen]" in DebugPrint)
            uint32_t m_174_1 : 4;
            uint32_t m_174_5 : 1;   // +0x174 bit 5 [V 0x9b6834] init argument b
            uint32_t m_174_6 : 1;
            uint32_t m_174_7 : 1;   // +0x174 bit 7 [V]
        };
        uint32_t m_174;             // whole word, cleared by the constructor [V 0x9b65fa]
    };
    Unk_AnimOverlay* m_178;        // +0x178 [V 0x9b6656] [I: 0x9e3b36 copies it to the transition context m_pOverlay]
    uint32_t   m_180;              // +0x180 [V 0x9b65fa] cleared by the constructor
    uint32_t   m_184;              // +0x184 [V 0x9b6602]
    uint8_t    pad_188[8];         // size 0x190 [V array stride in 0x9cdf30] (o55-ndanim-4)
};

// Visitor called per instance by the track walks 0x9b77f0..0x9b7980 (rdi instance, rsi layer,
// rdx context; false stops the walk).  Appended by o55-ndanim-7.  [V 0x9b7953]
class Unk_AnimStateLayer;
typedef bool (*Unk_AnimInstanceVisitor)(Unk_AnimStateInstance* pInst, Unk_AnimStateLayer* pLayer, void* pCtx);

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
    void sub_09b72b0(void* p);   // 0x9b72b0 (TU 1070) passes p to m_pOverlay (sub_09eedc0) when both are set [V] (o55-ndanim-4)
    void sub_09f1420(const Unk_AnimTreeKeySource* pSource);                          // 0x9f1420
    void sub_09f14c0(const BoundFrame& frame, bool (*pFilter)(uint32_t));            // 0x9f14c0
    void sub_09f1560(const Unk_Vec4& posWs, bool (*pFilter)(uint32_t));              // 0x9f1560
    void sub_09f1860(const Locator& from, const Locator& to);                        // 0x9f1860
    float sub_09b7790() const;                                                       // 0x9b7790 (TU 1070)
    Unk_AnimStateInstance* sub_09b7380(uint32_t index) const;   // 0x9b7380 (TU 1070) m_ppInstanceList[index] [V] (o55-gcam-3)
    float sub_09b7760() const;                                  // 0x9b7760 (TU 1070) value of the last instance (0 when none) (o55-gcam-3)
    float sub_09b77c0() const;                                  // 0x9b77c0 (TU 1070) same pattern (o55-gcam-3)
    // TU 1070 members used by anim-state-layer-step.cpp (TU 1115), appended by o55-ndanim-7.  [V callers]
    const Unk_AnimStateInstance* sub_09b7370() const;             // 0x9b7370 m_ppInstanceList[0]
    Unk_AnimStateInstance*       sub_09b7390();                   // 0x9b7390 m_ppInstanceList[0]
    Unk_AnimStateInstance*       sub_09b73a0(uint32_t index);     // 0x9b73a0 m_ppInstanceList[index]
    void                         sub_09b72d0();                   // 0x9b72d0 empties the track (memset of the list)
    Unk_AnimStateInstance*       sub_09b73f0();                   // 0x9b73f0 pops the last instance [I]
    Unk_AnimStateInstance*       sub_09b7430(uint32_t id) const;  // 0x9b7430 newest instance whose sub_09e2b40() == id, or NULL
    void                         sub_09b74c0(Unk_AnimStateLayer* pLayer);   // 0x9b74c0
    void                         sub_09b75f0();                   // 0x9b75f0
    uint8_t                      sub_09b7660(bool b, float f);    // 0x9b7660 chains sub_09e3d60 over the instances; returns its
                                                                  // last result, tested as al != 0 (setne 0x9fe41d): 8-bit, not bool [I]
    void                         sub_09b76c0(bool first, void* p, float f);   // 0x9b76c0 return UNRESOLVED (unused)
    bool sub_09b77f0(Unk_AnimInstanceVisitor pFn, Unk_AnimStateLayer* pLayer, void* pCtx);   // 0x9b77f0 newest first
    bool sub_09b7880(Unk_AnimInstanceVisitor pFn, Unk_AnimStateLayer* pLayer, void* pCtx);   // 0x9b7880 newest first
    bool sub_09b7910(Unk_AnimInstanceVisitor pFn, Unk_AnimStateLayer* pLayer, void* pCtx);   // 0x9b7910 oldest first
    bool sub_09b7980(Unk_AnimInstanceVisitor pFn, Unk_AnimStateLayer* pLayer, void* pCtx);   // 0x9b7980 oldest first
    bool                         sub_09b79f0(const Unk_AnimStateInstance* pInst) const;   // 0x9b79f0 holds pInst
    // Remaining TU 1070 members, appended by o55-ndanim-17.  [V tu_1070.cpp]
    Unk_AnimStateInstanceTrack();                                 // 0x9b7270 (array construction in 0x9cc200, stride 0x18)
    void                         sub_09b7290(const Unk_AnimOverlay* pOverlay);   // 0x9b7290 same body as sub_09b72b0
    bool                         sub_09b7300() const;             // 0x9b7300 m_numInstances < m_capacity
    bool                         sub_09b7310(Unk_AnimStateInstance* pInst);      // 0x9b7310 insert at the front when not full
    const Unk_AnimStateInstance* sub_09b73b0() const;             // 0x9b73b0 last instance or NULL (const pairing INFERRED)
    Unk_AnimStateInstance*       sub_09b73d0();                   // 0x9b73d0 last instance or NULL

    Unk_AnimStateInstance** m_ppInstanceList;   // +0x00 [N]
    Unk_AnimOverlay*        m_pOverlay;         // +0x08
    uint16_t                m_capacity;         // +0x10
    uint16_t                m_numInstances;     // +0x12
    // +0x14..+0x17: four bytes set to 'C','W','B','Y' by the constructor (byte, word at +0x15, byte
    // stores: separate members [I]); no reader found.  [V 0x9b7270] (o55-ndanim-17)
    uint8_t                 m_14;               // +0x14
    uint8_t                 m_15;               // +0x15
    uint8_t                 m_16;               // +0x16
    uint8_t                 m_17;               // +0x17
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
    uint8_t pad_00[4];
    uint32_t field_04;     // +0x04 [V 0x9b7dda] passed as sub_09d7100's second argument (o55-ndanim-20)
    uint32_t field_08;     // +0x08 [V 0x9bb1a0] (that accessor has no callers: owner type [I]) (o55-ndanim-18)
    uint16_t field_0c;     // +0x0c [V 0x9bb1b0] bound of the sub_09bb1c0 index [V 0x9d9ccb] (o55-ndanim-18)
    uint8_t pad_0e[0xe];
    float   field_1c;      // +0x1c [V] multiplied with field_24
    uint8_t pad_20[2];
    uint16_t field_22;     // +0x22 [V 0x9cfca4] frame count [I] (o55-ndanim-3)
    float   field_24;      // +0x24 [V] > 0 tested
    float   field_28;      // +0x28 [V 0x9dc516] multiplied with field_2c (o55-ndanim-11)
    float   field_2c;      // +0x2c [V 0x9dc51b] (nd-anim-util.cpp scales field_2c * 30 * field_28 by a phase)
};
struct Unk_9f99e0_Entry {
    const char*      field_00;   // +0x00 [V 0x9e15ca] name printed with %s (o55-ndanim-4)
    const uint32_t*  m_pHeader;  // +0x08 [V 0x9d767f] first word 0x4d494e41 ('ANIM') for anims (o55-ndanim-7)
    uint8_t          pad_10[8];
    uint32_t         field_18;   // +0x18 [V 0x9e14bb] id passed to the stream queries (o55-ndanim-4)
    uint8_t          pad_1c[4];
    int32_t          m_versionNumber;   // +0x20 [N 'pAnim->m_versionNumber < 1000'] [V 0x9d734a] (o55-ndanim-7)
    uint16_t         field_24;   // +0x24 [V 0x9e1446] flags; bit 2: streamed (o55-ndanim-4), bit 0: loops; 16-bit [V 0x9d03dd word load]
    uint8_t          pad_26[2];
    Unk_9f99e0_Clip *field_28;   // +0x28 [V]
    const struct Unk_AnimChannelList* m_pChannels;   // +0x30 [V 0x9df9b5] channel ids (o55-ndanim-11)
    uint8_t          pad_38[8];
    uint32_t         m_skelId;   // +0x40 [V 0x9d7167] skeleton id the art item belongs to (o55-ndanim-7)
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
    virtual bool vf_08(const Unk_DcAnimTransition*);   // +0x08 [V 0xa07332] TU1121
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

// ---------------------------------------------------------------------------
// Snapshot building and evaluation (anim-state-snapshot-step.cpp, TU 1085; appended by
// o55-ndanim-3).  Offsets [V] (addresses given), roles [I]; all names placeholders except
// those of the TU 1085 functions themselves (assert function names).
// ---------------------------------------------------------------------------
struct Unk_ScriptLambda;   // unk/script.h
struct Unk_DcMap;          // unk/script.h

// Anim node library (anim-node-library.cpp, TU 1110).  Only the members called from TU 1085;
// the layout is in that file.  UNRESOLVED: merge with its private definition.
struct Unk_AnimNodeLibrary
{
    uint32_t GetTypeId(uint32_t key) const;   // 0x9f4c10
    void*    GetData(uint32_t key) const;     // 0x9f4e40 registration argument of the key
    uint32_t GetNodeSize(uint32_t typeId) const;   // 0x9f4e10 (o55-ndanim-5: Clone, slot 0xd0)
};
extern Unk_AnimNodeLibrary g_172a850;

// Description of a snapshot node (DC typed object: m_typeId is the key of the node library).
// 0x28 bytes [V local built in 0x9cf83d].
struct Unk_AnimNodeDesc
{
    uint32_t                       m_typeId;   // +0x00 [V] 0x1c3f471c: indirect (m_18 picks the node)
    uint32_t                       m_04;       // +0x04 [V] (overlay entry +0x04)
    uint64_t                       m_08;       // +0x08
    uint64_t                       m_10;       // +0x10
    const struct Unk_ScriptLambda* m_18;       // +0x18 [V 0x9cf56a] script id 0xf5b7af36
    uint32_t                       m_20;       // +0x20 [V] (overlay entry flags bits 5-6)
};

// Node build function registered in the node library (GetData), called instead of the
// heap allocation when present [V 0x9cf535].
typedef uint32_t (*Unk_AnimNodeBuildFn)(Unk_AnimStateSnapshot* pSnap, const Unk_AnimNodeDesc* pDesc,
                                        struct Unk_AnimSnapshotBuildCtx* pCtx,
                                        struct Unk_AnimSnapshotBuildOut* pOut);

// Context of a snapshot build (SnapshotAnimState).  0x28 bytes [V 0x9cf26b].
struct Unk_AnimSnapshotBuildCtx
{
    Unk_AnimOverlay*         m_pOverlay;   // +0x00 [V] TransformState is skipped when NULL
    Unk_AnimOverlay*         m_08;         // +0x08 [V] (both callers pass the overlay twice)
    const Unk_AnimTable*     m_pTable;     // +0x10
    const Unk_AnimStateDesc* m_pDesc;      // +0x18 [V 0x9cf547] copied as a script argument
    bool                     m_flip;       // +0x20
};
// Output of a node build.  [V 0x9cf285]
struct Unk_AnimSnapshotBuildOut
{
    uint64_t m_00;      // +0x00 [V] replaces snapshot m_40 when non-zero
    uint32_t m_flags;   // +0x08 [V] or'ed into snapshot m_flags
};

// Per-key override record found in the tree table (Unk_AnimTreeTable::Lookup). [V 0x9cf380]
struct Unk_AnimStateOverride
{
    uint32_t                       m_mask;          // +0x00 [V] 1 anim name, 2 anim lambda, 4/8/0x10 m_40/m_48/flip
                                                    //       lambda, 0x100 replace the flags
    uint32_t                       pad_04;
    const Unk_AnimNodeDesc*        m_pNodeDesc;     // +0x08 [V] used when non-NULL
    uint32_t                       m_animName;      // +0x10 [V]
    uint32_t                       pad_14;
    const struct Unk_ScriptLambda* m_pAnimLambda;   // +0x18 [V]
    uint64_t                       m_40;            // +0x20 [V]
    uint64_t                       m_48;            // +0x28 [V]
    const struct Unk_ScriptLambda* m_pFlipLambda;   // +0x30 [V]
    uint64_t                       m_setFlags;      // +0x38 [V]
    uint64_t                       m_clearFlags;    // +0x40 [V]
    uint64_t                       m_addFlags;      // +0x48 [V] or'ed in last
    uint64_t                       m_flags;         // +0x50 [V] with m_mask 0x100
};

// Owner of the snapshot's DC map (snapshot +0x10).  [V 0x9cfdf1]
struct Unk_AnimStateMapOwner
{
    uint8_t                 pad_00[0xa0];
    const struct Unk_DcMap* m_pMap;   // +0xa0 [V]
};

// Blend node of the snapshot tree: AnimSnapshotNodeBlend [N: type record 0x1716438, parent
// 'AnimSnapshotNode', registered size 0x60] (anim-snapshot-node-blend.cpp, TU 1081;
// o55-ndanim-5).  vt_14eabc0, 33 slots.  Node library key 0xb249ac72 (the DC type of its
// description), type id 0xdd66b2a9.  Type check sub_09c9b00 / sub_09c9b40.
class Unk_AnimSnapshotNodeBlend : public Unk_AnimSnapshotNode
{
public:
    Unk_AnimSnapshotNodeBlend(uint32_t typeId, uint32_t dcType, uint32_t index);   // 0x9c9b80
    virtual ~Unk_AnimSnapshotNodeBlend();                                           // 0x9cafb0 / 0x9cafc0

    virtual void vf_50(Unk_AnimStateSnapshot* pSnap, const struct Unk_AnimNodeDesc* pDesc,
                       struct Unk_AnimSnapshotBuildCtx* pCtx, struct Unk_AnimSnapshotBuildOut* pOut);   // 0x9c9bd0
    virtual bool vf_58(Unk_AnimStateSnapshot* pSnap);                                         // 0x9c9c80
    virtual bool vf_60(Unk_AnimStateSnapshot* pSnap, bool a, void* pArg, float f);            // 0x9c9de0
    virtual uint8_t vf_68(Unk_AnimStateSnapshot* pSnap);                                      // 0x9c9fd0 RefreshBreadth [N]
    virtual void vf_70(Unk_AnimStateSnapshot* pSnap, void* pArg, float f);                    // 0x9ca0e0
    virtual void GenerateAnimCommands(Unk_AnimStateSnapshot* pSnap, Unk_AnimCmdList* pList,
                                      uint32_t instance, Unk_AnimSnapshotCmdContext* pCtx);   // 0x9ca150
    virtual void     vf_80(Unk_SnapshotNodeHeap* pHeap);                                      // 0x9ca660
    virtual uint32_t Clone(Unk_SnapshotNodeHeap* pDst, Unk_SnapshotNodeHeap* pSrc);           // 0x9cadb0
    virtual Unk_AnimValidBits GetValidBits(Unk_AnimStateSnapshot* pSnap, uint32_t arg);       // 0x9ca6d0
    virtual bool vf_98(Unk_AnimStateSnapshot* pSnap);                                         // 0x9ca760
    virtual bool vf_a0(Unk_AnimStateSnapshot* pSnap);                                         // 0x9caf50
    virtual bool HasLoopingAnim(Unk_AnimStateSnapshot* pSnap);                                // 0x9ca7c0
    virtual void vf_b0(Unk_AnimStateSnapshot* pSnap, struct Unk_AnimPhaseCtx* pCtx, float f); // 0x9ca820
    virtual bool vf_b8(Unk_AnimStateSnapshot* pSnap, struct Unk_AnimEvalResult* pResult,
                       struct Unk_AnimEvalCtx* pCtx, bool b, void* pArg);                     // 0x9ca8e0
    virtual bool vf_c0(Unk_AnimStateSnapshot* pSnap, struct Unk_AnimEvalResult* pResult,
                       struct Unk_AnimEvalCtx* pCtx, bool b);                                 // 0x9caa50
    virtual void* vf_c8(void* pArg, Unk_AnimStateSnapshot* pSnap);                            // 0x9caeb0
    virtual void vf_d0(Unk_SnapshotNodeHeap* pHeap, uint32_t* pA, uint32_t* pB);             // 0x9cae40
    virtual void DebugPrint(Unk_AnimStateSnapshot* pSnap, Unk_AnimSnapshotPrintCtx* pCtx);   // 0x9cab90 empty
    virtual void vf_e0();                                                                     // 0x9caba0 empty
    virtual Unk_AnimSnapshotNode* vf_e8(Unk_AnimStateSnapshot* pSnap, uint32_t typeId);       // 0x9cabb0
    virtual void vf_f0(const Unk_AnimStateSnapshot* pSnap, uint32_t typeId, Unk_AnimNodeVisitFn fn,
                       void* pCtx, float weight) const;                                       // 0x9cac30
    virtual void vf_f8(Unk_AnimStateSnapshot* pSnap, uint32_t typeId, Unk_AnimNodeVisitMutFn fn,
                       void* pCtx, float weight);                                             // 0x9cacf0
    virtual void vf_100(Unk_AnimStateSnapshot* pSnap, void* pArg, float f);                   // 0x9ca570

    uint32_t sub_09c9d60(Unk_AnimStateSnapshot* pSnap);   // 0x9c9d60 blend mode from the children's slot 0x98

    uint32_t                       m_childA;        // +0x28 [V] node index
    uint32_t                       m_childB;        // +0x2c [V] node index (skipped when |m_blend| < 0.0001)
    uint8_t                        m_flags;         // +0x30 [V] description +0x18.  0x01 / 0x04 gate the second
                                                    //       child in slots 0xb8 / 0xc0 (0x04 also in 0xc8), 0x02
                                                    //       children swapped (RefreshBreadth), 0x08 extra breadth,
                                                    //       0x10 mode forced to 1, 0x20 lambda only when asked
                                                    //       (slot 0x60), 0x40 build without overlay, 0x80 slot 0x60
                                                    //       keeps m_blend
    uint8_t                        pad_31[3];
    uint32_t                       m_mode;          // +0x34 [V] 1, 2 or 6: blend command mode (slot 0x58)
    bool                           m_38;            // +0x38 [V] description +0x2c
    uint8_t                        pad_39[7];
    const struct Unk_ScriptLambda* m_pBlendLambda;  // +0x40 [V] script id 0xcdfc7f1b
    float                          m_blend;         // +0x48 [V]
};
Unk_AnimSnapshotNodeBlend* sub_09c9b00(const Unk_AnimSnapshotNode* pNode);   // 0x9c9b00 NULL unless a blend node
Unk_AnimSnapshotNodeBlend* sub_09c9b40(const Unk_AnimSnapshotNode* pNode);   // 0x9c9b40 identical copy [I second overload]

// DC description of a blend node (DC type 0xb249ac72 [V assert 0x9c983d]).  [V 0x9c9bd0]
struct Unk_AnimNodeBlendDesc
{
    uint32_t                       m_dcType;        // +0x00 [N 'pNodeLs->m_dcType']
    uint32_t                       pad_04;
    const struct Unk_AnimNodeDesc* m_pChildA;       // +0x08 [V]
    const struct Unk_AnimNodeDesc* m_pChildB;       // +0x10 [V]
    uint8_t                        m_flags;         // +0x18 [V] copied to the node; bit 6: build without overlay
    uint8_t                        pad_19[7];
    const struct Unk_ScriptLambda* m_pBlendLambda;  // +0x20 [V]
    float                          m_blend;         // +0x28 [V]
    bool                           m_2c;            // +0x2c [V] blend evaluated at build time
};

// Type records of the two node classes (static initialisers 0x9c5840 / 0x9cafd0). [V]
extern Unk_TypeRecord g_1716358;   // 'AnimSnapshotNode'
extern Unk_TypeRecord g_1716438;   // 'AnimSnapshotNodeBlend'

// Build function of the blend node, registered in the node library [N __FUNCTION__ 0x9c9875].
uint32_t SnapshotAnimNodeBlend(Unk_AnimStateSnapshot* pSnapshot, const Unk_AnimNodeDesc* pDesc,
                               struct Unk_AnimSnapshotBuildCtx* pCtx, struct Unk_AnimSnapshotBuildOut* pOut);   // 0x9c9820
// Pre/post callbacks of a blend command (context +0x28 / +0x30) [V 0x9ca36c]: (ctx, list, node,
// first input, second input, output, mode).
typedef void (*Unk_AnimBlendCmdCallbackFn)(Unk_AnimSnapshotCmdContext* pCtx, Unk_AnimCmdList* pList,
                                           Unk_AnimSnapshotNodeBlend* pNode, uint32_t a, uint32_t b,
                                           uint32_t out, uint32_t mode);
void sub_09c9810(uint32_t* pOut, uint32_t value);   // 0x9c9810 stores a string id (out-of-line inline helper [I])
void sub_09f4a40(void* pUnused, uint32_t typeId, uint32_t key, void* pData);   // 0x9f4a40 (anim-node-library.cpp)
void sub_09f5460(Unk_AnimXform* pOut, const Unk_AnimXform* pA, const Unk_AnimXform* pB, float t);   // 0x9f5460 (TU 1112)

// Overlay entry, 0x28 bytes [V stride in 0x9ef290].
struct Unk_AnimOverlayEntry
{
    uint32_t                       m_00;
    uint32_t                       m_animName;    // +0x04 [V]
    const Unk_AnimNodeDesc*        m_pNodeDesc;   // +0x08 [V]
    const struct Unk_ScriptLambda* m_10;          // +0x10 [V] copied to the blend node +0x40
    uint64_t                       m_18;
    uint8_t                        m_type;        // +0x20 [V] 1, 4 insert a blend
    uint8_t                        m_flags;       // +0x21 [V]
};
// Overlay iterator (returned by value from 0x9ef290). [V]
struct Unk_AnimOverlayIter
{
    uint32_t                    m_name;     // +0x00
    int32_t                     m_group;    // +0x04
    int32_t                     m_index;    // +0x08
    const Unk_AnimOverlayEntry* m_pEntry;   // +0x10 NULL: end
    uint8_t                     m_18;       // +0x18
    uint8_t                     m_19;       // +0x19
};
Unk_AnimOverlayIter sub_09ef290(const Unk_AnimOverlay* pOverlay, const Unk_AnimOverlayIter& prev);   // 0x9ef290 (TU 1104)

// Key and result of Evaluate / EvaluateDelta.  Contents UNRESOLVED.
struct Unk_AnimEvalKey    { uint64_t m_00; uint64_t m_08; };   // 16 bytes [V copied, 0x9cfe31]
struct Unk_AnimEvalResult { uint8_t m_bytes[0x30]; };           // 0x30 bytes [V array stride]
struct Unk_AnimEvalCtx                                          // 0x20 bytes [V 0x9cfe42]
{
    Unk_AnimEvalKey m_key;   // +0x00
    uint32_t        m_id;    // +0x10 [V] the current id
    float           m_14;    // +0x14
    float           m_18;    // +0x18 (-1 in Evaluate)
    bool            m_1c;    // +0x1c
    bool            m_1d;    // +0x1d
};
struct Unk_AnimPhaseOut   // [V 0x9d00bc]
{
    uint8_t pad_00[0x10];
    float   m_10;   // +0x10
    float   m_14;   // +0x14
};
struct Unk_AnimPhaseCtx   // 0x28 bytes [V 0x9d006f]
{
    Unk_AnimEvalKey   m_key;    // +0x00
    float             m_10;     // +0x10
    float             m_14;     // +0x14
    bool              m_18;     // +0x18
    bool              m_19;     // +0x19
    bool              m_1a;     // +0x1a
    Unk_AnimPhaseOut* m_pOut;   // +0x20
};

uint8_t  sub_09cefa0(uint8_t flags);   // 0x9cefa0 blend node flags from overlay entry flags
uint64_t sub_09cefc0(uint32_t flags);  // 0x9cefc0 snapshot flags from overlay entry flags

// anim-table.cpp (TU 1091).
Unk_AnimStateSnapshot::Unk_AnimTableKey sub_09d81d0(const Unk_AnimTable* pTable, uint32_t name);   // 0x9d81d0
uint32_t          sub_09d84c0(const Unk_AnimTable* pTable, uint32_t name);   // 0x9d84c0 remapped name or 0
Unk_9f99e0_Entry* sub_09d7100(uint32_t a, uint32_t b, uint32_t name, bool d);   // 0x9d7100 anim entry or NULL (a skeleton id; d: bool, xor al,1 at 0x9d7187, o55-ndanim-7)

// ---------------------------------------------------------------------------
// Appended by o55-gcam-2 for gamelib/camera/camera-shake.cpp (TU 742).
// anim-table.cpp (TU 1091): count and entries of an anim table id [I roles from the use in
// 0x750060: the count bounds a loop over the entries].
int32_t  sub_09d7600(uint32_t tableId);                // 0x9d7600
uint32_t sub_09d7640(uint32_t tableId, int32_t index); // 0x9d7640
// Byte +0x24 of an anim entry: bit 0 set = the animation loops [I: 0x751c6a wraps the phase
// with fmodf when set, clamps it to 1 otherwise].  Unk_9f99e0_Entry keeps +0x24 as padding.
static inline bool Unk_AnimEntryLoops(const Unk_9f99e0_Entry* p)
{
    return (((const uint8_t*)p)[0x24] & 1) != 0;
}
// TU 1107 (ndlib/anim, unsorted): evaluates one channel of an animation at a phase.  The request
// layout is the one nd-game-object.cpp keeps file-locally as Unk_PartRequest (0x7e8383); the
// output is scale, rotation quaternion, translation (0x9f36e9 writes the identity on failure).
// 16-byte aligned: every caller places it at a 16-aligned frame slot (0x9dc5b8, 0x9e4af1;
// o55-ndanim-11).
struct alignas(16) Unk_AnimChannelRequest
{
    uint64_t          field_00;   // +0x00 UNRESOLVED: not written by the callers seen
    Unk_9f99e0_Entry* m_pAnim;    // +0x08 [V 0x9f364e]
    uint32_t          m_channel;  // +0x10 [V 0x9f366f] channel id
    float             m_phase;    // +0x14 [V 0x75162f]
    uint64_t          field_18;   // +0x18 [V] 0
    uint8_t           field_20;   // +0x20 [V] 0
    uint8_t           field_21;   // +0x21 [V] 1 in camera-shake.cpp
    uint8_t           pad_22[6];
};
struct Unk_AnimJointSqt
{
    Unk_Vec4 m_scale;   // +0x00 [V] (1,1,1,1) on failure
    Unk_Vec4 m_rot;     // +0x10 [V] (0,0,0,1) on failure
    Unk_Vec4 m_trans;   // +0x20 [V] scaled by 0x9f36cb
};
bool sub_09f3640(uint32_t skelId, const Unk_AnimChannelRequest* pReq, Unk_AnimJointSqt* pOut);   // 0x9f3640

// ---------------------------------------------------------------------------
// AnimAction (anim-action.cpp, TU 1080; appended by o55-ndanim-3).  Class name AnimAction
// [N] (__FUNCTION__ of the constructor 0x9c7e10, with 'm_layerId != INVALID_STRING_ID');
// everything else placeholders.  Offsets [V] (addresses given), roles [I].
// ---------------------------------------------------------------------------
// Read wherever an anim instance id is reset or compared [V 0x9c7e17].  It lies in .rodata,
// but the code reloads it after calls, so it is declared without const [I].
extern uint32_t g_1156a40;

// Layer kinds reached through the anim control (anim-control.cpp, TU 1114).  Layouts beyond
// AnimLayer UNRESOLVED.
class Unk_AnimSimpleLayer;                         // m_type 1 (anim-simple-layer.cpp); defined below (o55-ndanim-4)
class Unk_AnimStateLayer;                          // m_type 2 (anim-state-layer.cpp); defined below (o55-ndanim-4)
struct Unk_AnimSimpleInstance;                     // instance of a simple layer (TUs 1068/1086/1096)

Unk_AnimStateLayer*        sub_09fa100(void* pAnimControl, uint32_t layerId);         // 0x9fa100 state layer by id
Unk_AnimSimpleLayer*       sub_09f9d20(void* pAnimControl, uint32_t layerId);         // 0x9f9d20 simple layer by id
AnimLayer*                 sub_09fa9e0(void* pAnimControl, uint32_t layerId);         // 0x9fa9e0 any layer by id
const AnimLayer*           sub_09fab20(const void* pAnimControl, uint32_t layerId);   // 0x9fab20 const variant
const Unk_AnimStateLayer*  sub_09fabc0(const void* pAnimControl, uint32_t layerId);   // 0x9fabc0 const variant

// Fade parameters of sub_09cd0d0 (anim-state-layer.cpp).  0xd0 bytes [V locals 0x9c80f0,
// 0x9c9270]; only the members the callers set or the inlined constructor initialises.
struct Unk_AnimFadeParams
{
    BoundFrame m_apRef;          // +0x00 [V] assigned when given (m_hasApRef)
    Unk_Mat44  m_60;             // +0x60 [V] identity
    float      m_a0;             // +0xa0 [V]
    float      m_a4;             // +0xa4 [V]
    float      m_a8;             // +0xa8 [V]
    uint32_t   m_ac;             // +0xac [V] 0
    uint64_t   m_b0[2];          // +0xb0 [V] 0
    uint64_t   m_c0;             // +0xc0 [V] 0
    uint8_t    m_c8;             // +0xc8 [V]
    uint16_t   m_mode : 2;       // +0xc9 bits 0-1 [V]
    uint16_t   m_c9_2 : 1;       //       bit 2 [V]
    uint16_t   m_c9_3 : 1;       //       bit 3 [V]
    uint16_t   m_c9_4 : 3;       //       bits 4-6 [V] 0
    uint16_t   m_hasApRef : 1;   //       bit 7 [V] set with m_apRef [I]
    uint16_t   m_c9_8 : 1;       //       bit 8 [V] 0
    uint16_t   m_c9_9 : 1;       //       bit 9 [V] cleared by both callers

    // INFERRED constructor (inlined in both callers): the stores that survive in them.
    Unk_AnimFadeParams() : m_ac(0), m_c0(0)
    {
        m_60.row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        m_60.row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        m_60.row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        m_60.row[3].m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        m_b0[0] = 0;
        m_b0[1] = 0;
        m_mode = 0;
        m_c9_2 = 0;
        m_c9_3 = 0;
        m_c9_4 = 0;
        m_c9_8 = 0;
    }

    // [V 0x4c7dd3 0x521a58] Player callers: the times and m_c8 are stored first; the flag word is
    // read before the matrix stores and written after them.
    Unk_AnimFadeParams(float a0, float a4, float a8, uint8_t c8)
        : m_a0(a0), m_a4(a4), m_a8(a8), m_ac(0), m_c8(c8)
    {
        m_mode = 0;
        m_c9_2 = 0;
        m_c9_3 = 0;
        m_c9_4 = 0;
        m_hasApRef = 0;
        m_c9_8 = 0;
        m_b0[0] = 0;
        m_b0[1] = 0;
        m_c0 = 0;
        m_60.row[0].m = _mm_setr_ps(1.0f, 0.0f, 0.0f, 0.0f);
        m_60.row[1].m = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
        m_60.row[2].m = _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f);
        m_60.row[3].m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
        m_c9_9 = 0;
    }
};

// Play parameters of sub_09e1050 (anim-simple-layer.cpp).  0x90 bytes [V local 0x9c82d0];
// the same record as Unk_SimplePlayParams in ss-animate-simple.cpp (file-local there).
struct Unk_AnimSimplePlayParams
{
    uint8_t    m_00;      // +0x00 [V] 2 by default
    float      m_04;      // +0x04 [V]
    float      m_08;      // +0x08 [V]
    float      m_0c;      // +0x0c [V] 1.0
    float      m_10;      // +0x10 [V] 1.0
    uint8_t    m_14;      // +0x14 [V] 0
    bool       m_15;      // +0x15 [V] bool: shifted into a bitfield unmasked (0x9e1280) (o55-ndanim-4)
    uint8_t    m_16;      // +0x16 [V] 0
    bool       m_17;      // +0x17 [V] bool: passed straight to sub_09e03c0 (0x9e12d2) (o55-ndanim-4)
    uint8_t    m_18;      // +0x18 [V] 0
    bool       m_19;      // +0x19 [V] 0; bool: shifted into a bitfield unmasked (0x9e121a) (o55-ndanim-4)
    uint8_t    m_1a;      // +0x1a [V] 0
    BoundFrame m_apRef;   // +0x20 [V] default-constructed
    int32_t    m_80;      // +0x80 [V] 0
    float      m_84;      // +0x84 [V] 0.3
    uint8_t    m_88;      // +0x88 [V] 2
    uint8_t    m_89;      // +0x89 [V] 0

    // INFERRED constructor (inlined into FadeToAnim).
    Unk_AnimSimplePlayParams()
        : m_00(2), m_04(0.0f), m_08(0.0f), m_0c(1.0f), m_10(1.0f), m_14(0), m_15(0), m_16(0), m_17(0),
          m_18(0), m_19(0), m_1a(0), m_apRef(), m_80(0), m_84(0.3f), m_88(2), m_89(0) {}
};

// anim-state-layer.cpp (TU 1083) / anim-state-layer-step.cpp (TU 1115).
uint32_t sub_09cd0d0(Unk_AnimStateLayer* pLayer, uint32_t name, const Unk_AnimFadeParams* pParams);   // 0x9cd0d0 instance id
uint32_t sub_09cd8e0(Unk_AnimStateLayer* pLayer, uint32_t name, const BoundFrame* pApRef, float f);  // 0x9cd8e0 instance id
uint8_t  sub_09cdde0(Unk_AnimStateLayer* pLayer, uint32_t instanceId);                 // 0x9cdde0 status of an instance
bool     sub_09ccfd0(Unk_AnimStateLayer* pLayer, uint32_t name);                       // 0x9ccfd0
void     sub_09ce110(Unk_AnimStateLayer* pLayer, uint8_t mask);                        // 0x9ce110 [V byte test 0x9ce14a]
Unk_AnimStateInstance*       sub_09cdfa0(Unk_AnimStateLayer* pLayer, uint32_t instanceId);         // 0x9cdfa0
const Unk_AnimStateInstance* sub_09cde70(const Unk_AnimStateLayer* pLayer, uint32_t instanceId);   // 0x9cde70
bool     sub_09cd870(Unk_AnimStateLayer* pLayer);                                      // 0x9cd870
bool     sub_09cd010(Unk_AnimStateLayer* pLayer, uint32_t id);                         // 0x9cd010
Unk_AnimStateInstance*       sub_09fbd50(Unk_AnimStateLayer* pLayer);         // 0x9fbd50 current instance [I]
const Unk_AnimStateInstance* sub_09fbd30(const Unk_AnimStateLayer* pLayer);   // 0x9fbd30 const variant
// TU 1069: per-instance queries.
uint32_t sub_09b6a20(const Unk_AnimStateInstance* pInst) __asm__("_ZNK21Unk_AnimStateInstance11sub_09b6a20Ev");   // 0x9b6a20 phase anim name id [I]
float    sub_09b6c50(const Unk_AnimStateInstance* pInst);   // 0x9b6c50 max frame [I]
float    sub_09b6bb0(const Unk_AnimStateInstance* pInst);   // 0x9b6bb0 frame [I]
float    sub_09b6c90(const Unk_AnimStateInstance* pInst);   // 0x9b6c90
// Simple layer and its instance.
Unk_AnimSimpleInstance*       sub_09b5ef0(Unk_AnimSimpleLayer* pLayer);         // 0x9b5ef0 (TU 1068)
const Unk_AnimSimpleInstance* sub_09b5ee0(const Unk_AnimSimpleLayer* pLayer);   // 0x9b5ee0 (TU 1068)
float    sub_09e0140(const Unk_AnimSimpleInstance* pInst);   // 0x9e0140 (TU 1096) phase [I]
uint32_t sub_09e01d0(const Unk_AnimSimpleInstance* pInst);   // 0x9e01d0 (TU 1096) max frame [I]
float    sub_09d0690(const Unk_AnimSimpleInstance* pInst);   // 0x9d0690 (TU 1086) frame [I]
const BoundFrame& sub_09d07a0(const Unk_AnimSimpleInstance* pInst);                 // 0x9d07a0 (TU 1086)
void     sub_09d0790(Unk_AnimSimpleInstance* pInst, const BoundFrame& frame);       // 0x9d0790 (TU 1086)
bool     sub_09e1050(Unk_AnimSimpleLayer* pLayer, uint32_t name, const Unk_AnimSimplePlayParams* pParams);   // 0x9e1050 (TU 1098)

class AnimAction   // 0x20 bytes [V] (Reset 0x9c7e90 writes +0x00..+0x1f)
{
public:
    explicit AnimAction(uint32_t layerId);                                                  // 0x9c7e10 [N]
    AnimAction();                                                                           // 0x9c7ec0
    void     Reset();                                                                       // 0x9c7e90
    bool     Request(void* pAnimControl, uint32_t name, uint32_t finishCondition,
                     const BoundFrame* pApRef, float f);                                    // 0x9c7f00 [N]
    void     sub_09c7ff0(void* pAnimControl, uint32_t name, const Unk_AnimFadeParams* pParams,
                         uint32_t finishCondition);                                         // 0x9c7ff0
    void     sub_09c80b0(Unk_AnimStateLayer* pLayer);                                       // 0x9c80b0
    // f0 comes right after the name: callers set edx, xmm0, then ecx, r8, r9 [V 0x111c50, 0x112bb0].
    void     sub_09c80f0(void* pAnimControl, uint32_t name, float f0, const BoundFrame* pApRef, bool b2,
                         bool b3, float f1, float f2, uint32_t finishCondition, uint8_t c8,
                         uint8_t mode);                                                     // 0x9c80f0
    bool     FadeToAnim(void* pAnimControl, uint32_t name, uint8_t a00, bool a15, bool a17,
                        float f04, float f08);                                              // 0x9c82d0 [N]
    void     sub_09c8460(void* pAnimControl, uint32_t name, uint32_t instanceId,
                         uint32_t finishCondition);                                         // 0x9c8460
    void     Update(void* pAnimControl);                                                    // 0x9c8510 [N]
    void     CheckFinishCondition(void* pAnimControl);                                      // 0x9c8600 [N]
    Unk_AnimStateInstance*       GetTransitionDestInstance(void* pAnimControl);             // 0x9c8890 [N]
    bool     sub_09c8910() const;                                                           // 0x9c8910
    const Unk_AnimStateInstance* GetTransitionDestInstance(const void* pAnimControl) const; // 0x9c8930 [N]
    uint32_t GetPhaseAnimNameId(const void* pAnimControl) const;                            // 0x9c89b0 [N]
    float    GetAnimPhase(const void* pAnimControl) const;                                  // 0x9c8ac0 [N]
    float    GetMayaMaxFrame(const void* pAnimControl) const;                               // 0x9c8c00 [N]
    float    GetAnimFrame(const void* pAnimControl) const;                                  // 0x9c8d40 [N]
    bool     sub_09c8e80(const void* pAnimControl, BoundFrame* pOut) const;                 // 0x9c8e80
    bool     sub_09c8f10(void* pAnimControl, const BoundFrame& frame);                      // 0x9c8f10

    bool     m_00;                // +0x00 [V] set once a state layer took the request
    uint32_t m_layerId;           // +0x04 [N] assert text
    uint32_t m_name;              // +0x08 [V] requested anim / state name [I]
    uint32_t m_instanceId;        // +0x0c [V] g_1156a40: none
    uint8_t  m_status;            // +0x10 [V] 1, 4, 8, 0x10 (sub_09cdde0)
    uint8_t  m_prevStatus;        // +0x11 [V] copied from m_status by Update
    float    m_14;                // +0x14 [V] 0 (float INFERRED: the original keeps its store apart from +0x18)
    uint32_t m_finishCondition;   // +0x18 [V] 0..5 ("Unknown finish condition '%d'")
    uint32_t m_1c;                // +0x1c [V] 0..3 (1: running [I])
};

// Blend settings copied by Unk_AnimActionEx::sub_09c9210. [V]
struct Unk_AnimActionBlend
{
    float   m_00;   // +0x00 -> +0x94
    float   m_04;   // +0x04 -> +0x98
    uint8_t m_08;   // +0x08 -> +0x9c
};

// AnimAction with a follow-up fade (constructor 0x9c8f90: base layer 0x7339d08c).
// 0xa0 bytes [I] (last member +0x9c).  Name placeholder.
class Unk_AnimActionEx : public AnimAction
{
public:
    Unk_AnimActionEx();                                                       // 0x9c8f90
    void Reset();                                                             // 0x9c9080
    void sub_09c9120();                                                       // 0x9c9120
    void sub_09c9150(const Unk_AnimActionBlend* pBlend, const BoundFrame& apRef, bool b);   // 0x9c9150
    void sub_09c9210(const Unk_AnimActionBlend* pBlend);                      // 0x9c9210
    void Update(void* pAnimControl);                                          // 0x9c9270
    bool sub_09c94e0(const void* pAnimControl) const;                         // 0x9c94e0

    uint32_t   m_pendingId;   // +0x20 [V] instance id of the follow-up fade until it exists
    uint8_t    pad_24[0xc];
    BoundFrame m_apRef;       // +0x30 [V]
    bool       m_90;          // +0x90 [V]
    bool       m_91;          // +0x91 [V]
    bool       m_92;          // +0x92 [V] limit the blend by the remaining time
    float      m_94;          // +0x94 [V] phase that starts the follow-up fade
    float      m_98;          // +0x98 [V] blend time [I]
    uint8_t    m_9c;          // +0x9c [V] -> fade params +0xc8
};

// ---------------------------------------------------------------------------
// Simple layer and its instances (anim-simple-layer.cpp, TU 1098; appended by o55-ndanim-4).
// The instance functions live in TUs 1086 / 1096 / 1102 (not reconstructed).  Offsets [V]
// (addresses given), roles [I]; all names placeholders.
// ---------------------------------------------------------------------------
// Per-call information handed to the layers' command generation by the anim control
// (0x9fb140, rbp-0x40).  Only the member read here.  [V 0x9e17fa]
struct Unk_AnimCmdGenInfo
{
    uint8_t  pad_00[0x50];
    uint32_t m_50;   // +0x50 [V] passed to the layer's command hooks
};

// Hooks called around the layer's blend command (layer +0x98 / +0xa0).  Argument types
// UNRESOLVED (all passed in 32-bit registers: list, info m_50, 0, 1, 0, 1).  [V 0x9e17e8]
typedef void (*Unk_AnimLayerCmdHook)(Unk_AnimCmdList* pList, uint32_t a, uint32_t b, uint32_t c,
                                     uint32_t d, uint32_t e);

// 0xa0 bytes [V stride 0x9e0d18].  Constructor 0x9d0320 (TU 1086).
struct Unk_AnimSimpleInstance
{
    Unk_AnimSimpleInstance();                       // 0x9d0320

    BoundFrame              m_apRef;    // +0x00 [V] 0x9d07a0 returns it, 0x9d0790 assigns it
    Unk_9f99e0_Entry*       m_pAnim;    // +0x60 [V 0x9d03b8] NULL: anim not found
    uint32_t                m_name;     // +0x68 [V 0x9d03d7]
    uint32_t                pad_6c;
    const Unk_AnimTable*    m_pTable;   // +0x70 [V 0x9d039d] relocated by 0x9d0720
    float                   m_frame;    // +0x78 [V 0x9d0433] (frames + C) * phase; command 8 operand
    float                   m_phase;    // +0x7c [V 0x9e0140]
    float                   m_80;       // +0x80 [V 0x9e0150] phase at the previous step [I]
    float                   m_84;       // +0x84 [V 0x9e152a] passed to sub_09dc490 with flag 6
    float                   m_88;       // +0x88 [V 0x9d043d]
    float                   m_8c;       // +0x8c [V 0x9d045a]
    float                   m_90;       // +0x90 [V 0x9d0462]
    float                   m_blend;    // +0x94 [V 0x9e0370] blend into the previous instance [I]
    uint16_t                m_f0 : 1;   // +0x98 bit 0 [V 0x9e03b0 / 0x9e03c0]
    uint16_t                m_f1 : 1;   //       bit 1 [V 0x9e0380] (anim entry bit 0, loops)
    uint16_t                m_f2 : 1;   //       bit 2 [V 0x9e1212]
    uint16_t                m_hasApRef : 1;   // bit 3 [V 0x9d0760 / 0x9d0780]
    uint16_t                m_f4 : 1;   //       bit 4 [V 0x9e121f]
    uint16_t                m_f5 : 1;   //       bit 5 [V 0x9e11f8]
    uint16_t                m_f6 : 1;   //       bit 6 [V 0x9e1516]
    uint16_t                m_f7 : 1;   //       bit 7 [V 0x9e11d5]
    uint16_t                m_f8 : 1;   //       bit 8 [V 0x9e12fe]
    uint8_t                 m_9a;       // +0x9a [V 0x9d046a] mode
    uint8_t                 m_key;      // +0x9b [V 0x9d0396] low byte of the layer's play counter
    uint32_t                pad_9c;
};

void  sub_09d0380(Unk_AnimSimpleInstance* pInst, uint32_t key, const Unk_AnimTable* pTable,
                  Unk_9f99e0_Entry* pAnim, uint8_t mode, float phase, float f88, float f8c);   // 0x9d0380 start
void  sub_09d0720(Unk_AnimSimpleInstance* pInst, int64_t delta, uintptr_t lo, uintptr_t hi); // 0x9d0720 relocate
void  sub_09d0740(Unk_AnimSimpleInstance* pInst);                  // 0x9d0740 look the anim up again
void  sub_09d0760(Unk_AnimSimpleInstance* pInst, bool b);          // 0x9d0760 m_hasApRef = b
bool  sub_09d0780(const Unk_AnimSimpleInstance* pInst);            // 0x9d0780 m_hasApRef
float sub_09e0150(const Unk_AnimSimpleInstance* pInst);            // 0x9e0150 m_80
float sub_09e0370(const Unk_AnimSimpleInstance* pInst);            // 0x9e0370 m_blend
void  sub_09e0380(Unk_AnimSimpleInstance* pInst, bool b);          // 0x9e0380 m_f1 = b
bool  sub_09e03b0(const Unk_AnimSimpleInstance* pInst);            // 0x9e03b0 m_f0
void  sub_09e03c0(Unk_AnimSimpleInstance* pInst, bool b);          // 0x9e03c0 m_f0 = b
bool  sub_09e6a60(const Unk_AnimSimpleInstance* pInst, const Locator* pIn, Locator* pOut);   // 0x9e6a60 (TU 1102)
void  sub_09b6050(AnimLayer* pLayer, void* pControl, float dt);    // 0x9b6050 (TU 1068) step a simple layer
// anim-streaming.cpp (TU 1071).  Third argument: the phase left in xmm0 by the caller [V 0x9b9ccb].
void              sub_09b9cc0(Unk_9f99e0_Entry* pAnim, uint32_t id, float phase);    // 0x9b9cc0
float             sub_09ba330(Unk_9f99e0_Entry* pAnim, uint32_t id, float phase);    // 0x9ba330 phase in the chunk [I]
Unk_9f99e0_Entry* sub_09ba000(Unk_9f99e0_Entry* pAnim, uint32_t id, float phase);    // 0x9ba000 chunk entry [I]

// Error text buffer (BSS, size UNRESOLVED) written by sprintf when an anim is missing.
extern char g_17255d0[];

// Byte +0x214 of the object at AnimLayer +0x10: skeleton id passed to sub_09f3640 [V 0x9e1c44].
static inline uint32_t Unk_AnimTableSkelId(const Unk_AnimTable* p)
{
    return *(const uint32_t*)((const char*)p + 0x214);
}

// Simple layer (type 1, vt_14eb0a0: 9 slots).  Size >= 0xb8 [V].
class Unk_AnimSimpleLayer : public AnimLayer
{
public:
    Unk_AnimSimpleLayer(void* a, void* b, uint32_t numInstances);   // 0x9e0c80
    void Reset();                                                    // 0x9e0da0
    virtual void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi);   // slot 0, 0x9e0e00
    virtual bool vf_20() const;                                      // slot 4, 0x9b5ec0 (TU 1068)
    virtual void Setup(uint32_t a, uint32_t b);                      // slot 5, 0x9e0ff0
    virtual void vf_30(void* pArg, float f);                         // slot 6, 0x9e1330
    virtual void vf_38();                                            // slot 7, 0x9e1340
    // Slot 3 (0x9e0ed0) returns a 32-bit count, but AnimLayer declares slot 3 `bool vf_18()`;
    // kept non-virtual until the base declaration is settled.  UNRESOLVED.
    uint32_t sub_09e0ed0() const;

    Unk_AnimSimpleInstance*  m_pInstances;    // +0x40 [V] new[] of m_numInstances (0x9e0c80)
    Unk_AnimSimpleInstance*  m_active[6];     // +0x48 [V] newest first; count INFERRED (+0x78 follows)
    uint64_t                 m_used[1];       // +0x78 [V] bit per m_pInstances entry
    uint32_t                 m_numInstances;  // +0x80 [V]
    uint32_t                 m_numActive;     // +0x84 [V]
    uint32_t                 m_counter;       // +0x88 [V] incremented per play; low byte is the key
    uint8_t                  pad_8c[0xc];
    Unk_AnimLayerCmdHook     m_pPreHook;      // +0x98 [V 0x9e17dc]
    Unk_AnimLayerCmdHook     m_pPostHook;     // +0xa0 [V 0x9e1869]
    uint64_t                 m_a8;            // +0xa8 [V] cleared by the command generation
    float                    m_b0;            // +0xb0 [V] 0.3 (play params +0x84)
    uint8_t                  m_b4;            // +0xb4 [V] 2   (play params +0x88)
    uint8_t                  m_b5;            // +0xb5 [V] 0   (play params +0x89)
};

// ---------------------------------------------------------------------------
// State layer (anim-state-layer.cpp, TU 1083; appended by o55-ndanim-4).  vt_14ead08, 11
// slots: 0 Relocate 0x9ccc90, 1/2 base, 3 0x9cd850, 4 0x9ccf80, 5 Setup 0x9cce80, 6 0x9fdf30
// (TU 1115), 7 0x9cd830, 8 0x9ce920, 9 0x9ccfa0, 10 0x9ccf60.  The base AnimLayer has 9 slots
// (vt_14eab68), so its declared "slot 9 Setup(a, b, pData)" does not hold here: slots 3, 9 and
// 10 are kept non-virtual.  UNRESOLVED.  Offsets [V] (addresses given), roles [I]; names
// placeholders.
// ---------------------------------------------------------------------------
// Pending request: the fade parameters plus bookkeeping; 0xf0 bytes [V stride 0x9cd620].
struct Unk_AnimStateRequest
{
    Unk_AnimFadeParams m_params;   // +0x00 [V] (m_apRef read by 0x9ce7a0)
    uint32_t           m_id;       // +0xd0 [V] instance id (0x9cdde0)
    uint32_t           pad_d4;
    uint32_t           m_d8;       // +0xd8 [V] cleared by 0x9cd680
    uint8_t            m_dc;       // +0xdc [V] flags tested against a mask (0x9ce110)
    uint8_t            m_dd;       // +0xdd [V] status (0x9cdde0); bit 6 keeps it (0x9ce110)
    uint8_t            m_de;       // +0xde [V] bit 0: ignore the request's ap reference (0x9ce7a0)
    uint8_t            pad_df[0x11];
};

// Finished request: id, instance key and status; 0x1c bytes [V stride 0x9cdde0].
struct Unk_AnimStateDoneRecord
{
    uint32_t m_id;         // +0x00 [V]
    uint32_t m_key;        // +0x04 [V] matched against Unk_AnimStateInstance::m_164
    uint32_t m_08;         // +0x08 [V] cleared by 0x9cd680
    uint8_t  pad_0c[0xc];
    uint8_t  m_status;     // +0x18 [V]
    uint8_t  pad_19[3];
};

class Unk_AnimStateLayer : public AnimLayer
{
public:
    Unk_AnimStateLayer(const Unk_AnimTable*, struct Unk_AnimTreeTable*, struct Unk_AnimCtrlInfo*,
                       Unk_AnimOverlay*, const struct Unk_AnimStateLayerParams*);
    void Relocate(int64_t delta, uintptr_t lo, uintptr_t hi) override;  // 0x9ccc90
    virtual bool vf_20() const;   // slot 4, 0x9ccf80: a current instance exists
    virtual void vf_38();         // slot 7, 0x9cd830: empty
    virtual void vf_40();         // slot 8, 0x9ce920: releases every used instance
    virtual void Setup(uint32_t a, uint32_t b);   // slot 5, 0x9cce80: reset, then AnimLayer::Setup (o55-ndanim-23)
    using AnimLayer::Setup;
    uint32_t sub_09cd850() const;                                   // slot 3 (returns a count; see above)
    bool     sub_09ccfa0() const;                                   // slot 9
    void     sub_09ccf60(uint32_t a, uint32_t b, const Unk_AnimTreeKeySource* pSource);   // slot 10

    const Unk_AnimTreeKeySource* m_40;           // +0x40 [V] passed to every track (0x9cd680)
    uint8_t                      pad_48[0x18];   // +0x48 node heap, +0x50 (constructor 0x9cc200)
    Unk_AnimStateRequest         m_requests[4];  // +0x60 [V] count INFERRED (0x9cd640 checks four)
    Unk_AnimStateDoneRecord      m_done[4];      // +0x420 [V] (0x9cdde0 checks four)
    uint32_t                     m_490;
    uint32_t                     m_numRequests;  // +0x494 [V]
    uint32_t                     m_498;          // +0x498 [V 0x9ccc47] 0 on reset (o55-ndanim-23)
    uint32_t                     pad_49c;
    Unk_AnimStateInstanceTrack*  m_pTrackPool;   // +0x4a0 [V 0x9fc063] track array (0x9cc200) (o55-ndanim-7)
    uint64_t                     m_trackUsed[1]; // +0x4a8 [V 0x9fc131] bit per m_pTrackPool entry
    uint32_t                     m_numTrackPool; // +0x4b0 [V 0x9fc054]
    uint32_t                     pad_4b4;
    Unk_AnimStateInstanceTrack** m_ppTracks;     // +0x4b8 [V] first entry is the current track [I]
    uint32_t                     m_numTracks;    // +0x4c0 [V]
    uint32_t                     pad_4c4;
    Unk_AnimStateInstance*       m_pInstances;   // +0x4c8 [V] 0x190-byte instances
    uint64_t                     m_used[1];      // +0x4d0 [V] bit per instance
    uint32_t                     m_numInstances; // +0x4d8 [V]
    uint32_t                     m_4dc;          // +0x4dc [V 0x9ccc26] 0 on reset (o55-ndanim-23)
    uint32_t                     m_4e0;          // +0x4e0 [V] (0x9cd8d0)
    uint32_t                     pad_4e4;
    uint8_t                      m_4e8;          // +0x4e8 [V 0x9ccc52] 1 on reset (o55-ndanim-23)
    uint8_t                      pad_4e9[7];
    void*                        m_4f0;          // +0x4f0 [V] passed to the instance queries (0x9cd010)
    uint8_t                      pad_4f8[0x10];
    uint64_t                     m_508[8];       // +0x508..+0x548 [V 0x9ccc5a..0x9ccc7b] cleared on reset; element
                                                 // types UNRESOLVED (o55-ndanim-23); size INFERRED
};

// TU 1083 functions not declared above.
uint32_t RequestTransitionByFinalState(Unk_AnimStateLayer* pLayer, uint32_t destStateId, const BoundFrame* pApRef,
                                       void* pArg);                                        // 0x9ce060 [N]
void     SetApRefOnCurrentState(Unk_AnimStateLayer* pLayer, const BoundFrame& apReference);   // 0x9ce640 [N]
void     UpdateCurrentApReference(Unk_AnimStateLayer* pLayer, const BoundFrame& apReference); // 0x9ce6f0 [N]
uint32_t sub_09cd080(const Unk_AnimStateLayer* pLayer, uint32_t id);                       // 0x9cd080
Unk_AnimStateRequest*  sub_09cd620(Unk_AnimStateLayer* pLayer, int32_t index);             // 0x9cd620
Unk_AnimStateRequest*  sub_09cd640(Unk_AnimStateLayer* pLayer, uint32_t id);               // 0x9cd640
void     sub_09cd680(Unk_AnimStateLayer* pLayer, const Unk_AnimTreeKeySource* pSource);    // 0x9cd680
void     sub_09cd740(Unk_AnimStateLayer* pLayer);                                          // 0x9cd740
void     sub_09cd790(Unk_AnimStateLayer* pLayer);                                          // 0x9cd790
void     sub_09cd7e0(Unk_AnimStateLayer* pLayer, void* p);                                 // 0x9cd7e0
bool     sub_09cd840(const Unk_AnimStateLayer* pLayer);                                    // 0x9cd840
uint32_t sub_09cd890(const Unk_AnimStateLayer* pLayer);                                    // 0x9cd890 current state id [I]
uint32_t sub_09cd8b0(const Unk_AnimStateLayer* pLayer);                                    // 0x9cd8b0
uint32_t sub_09cd8d0(const Unk_AnimStateLayer* pLayer);                                    // 0x9cd8d0
Unk_AnimStateInstance* sub_09cdf30(Unk_AnimStateLayer* pLayer, uint32_t key);              // 0x9cdf30
bool     sub_09ce190(Unk_AnimStateLayer* pLayer);                                          // 0x9ce190
void     sub_09ce410(Unk_AnimStateLayer* pLayer, const BoundFrame& frame, bool (*pFilter)(uint32_t));   // 0x9ce410
void     sub_09ce470(Unk_AnimStateLayer* pLayer, const Unk_Vec4& posWs, bool (*pFilter)(uint32_t));     // 0x9ce470
void     sub_09ce4d0(Unk_AnimStateLayer* pLayer, const Locator& from, const Locator& to);              // 0x9ce4d0
bool     sub_09ce530(const Unk_AnimStateLayer* pLayer, BoundFrame* pOut);                  // 0x9ce530
bool     sub_09ce590(const Unk_AnimStateLayer* pLayer, Locator* pOut);                     // 0x9ce590
void     sub_09ce7a0(const Unk_AnimStateLayer* pLayer, BoundFrame* pOut);                  // 0x9ce7a0
bool     sub_09ce8d0(const Unk_AnimStateLayer* pLayer, const Unk_AnimStateInstance* pInst);   // 0x9ce8d0

// Callees in anim-state-layer-step.cpp (TU 1115) and the instance TUs 1069 / 1099 (not
// reconstructed).  The snapshot embedded at instance +0x90 starts with the copy of the DC state
// record, so it is also read as an Unk_DcAnimState (0x9ccfd0).  [I]
const Unk_AnimStateSnapshot* sub_09fbd70(const Unk_AnimStateLayer* pLayer);   // 0x9fbd70 &current instance->m_snapshot or NULL
Unk_AnimStateSnapshot*       sub_09fbdb0(Unk_AnimStateLayer* pLayer);         // 0x9fbdb0 non-const variant
uint32_t sub_09fbc70(const Unk_AnimStateLayer* pLayer);                       // 0x9fbc70 instances over all tracks
void     sub_09fc5b0(Unk_AnimStateLayer* pLayer, int32_t index);              // 0x9fc5b0 RemoveChangeRequestByIndex(index, 4, 0)
const void*     sub_09e39c0(const Unk_AnimStateInstance* pInst, uint32_t id, void* p);   // 0x9e39c0 (TU 1099)
const uint32_t* sub_09e3c20(const Unk_AnimStateInstance* pInst, uint32_t id, void* p);   // 0x9e3c20 (TU 1099)

// skel-table.cpp (TU 1088) and attach-system.cpp (TU 1118), not reconstructed.  Appended by
// o55-gik-1 for human-center-of-mass.cpp.  GetLocator: same prototype as the file-local
// declarations in nd-attachable-object.cpp / nd-particle-tracker.cpp.
Unk_AnimSkelInfo* sub_09d13b0(uint32_t skelId);              // 0x9d13b0 skeleton by id (+0x50), or NULL [I]
// Attach point index (attach-system.cpp): a one-byte class passed by value, hence the callee's
// movzx of sil [V 0xa0528d, 0xa05531]; 'attachPointIndex.GetValue()' [N] in the asserts.  The
// implicit constructor keeps callers passing a uint8_t working.  Type name UNRESOLVED.
// (o55-ndanim-6: GetLocator's index parameter changed from uint8_t to this, same ABI.)
#include "unk/attach-index.h"   // Unk_AttachIndex, g_115ae20
Locator           GetLocator(void* pAttachSystem, Unk_AttachIndex index);   // 0xa05520 [N] attach point locator

// ---------------------------------------------------------------------------
// anim-commands.cpp (TU 1125), appended by o55-ndanim-5.
// ---------------------------------------------------------------------------
// skel-table.cpp (TU 1088, not reconstructed): packs a Locator into 14 bytes (7 halfs: pos xyz,
// rotation xyzw; float -> half conversion inlined).  [V 0x9d3f00]
void sub_09d3f00(void* pOut14, const Locator* pLoc);

// Abstract class with vtable vt_14eb570 (8 slots from 0x14eb580; no RTTI).  Its key function is
// in anim-commands.cpp.  Slot 0x18 (0xa0be80) also appears in the vtables at 0x1476f80 and
// 0x14eb470, so this is probably a base class of those; slots 0x20 / 0x38 point to TU 44
// (inline virtuals emitted once there).  Argument lists of the empty slots are UNRESOLVED.
class Unk_14eb570
{
public:
    virtual ~Unk_14eb570();                 // +0x00 / +0x08 (0xa0bea0 / 0xa0beb0)
    virtual void    vf_10(Unk_AnimCmdList*,const Unk_9f99e0_Entry*,void*,uint32_t) = 0;            // +0x10 __cxa_pure_virtual
    virtual Locator vf_18() const;          // +0x18 0xa0be80 identity locator
    virtual void    vf_20() {}              // +0x20 0x41260 (TU 44 copy)
    virtual void    vf_28();                // +0x28 0xa0bec0
    virtual void    vf_30();                // +0x30 0xa0bed0
    virtual float   vf_38() { return 1.0f; }   // +0x38 0x41270 (TU 44 copy)
};

// ---------------------------------------------------------------------------
// anim-align-cache.cpp (TU 1090), appended by o55-ndanim-5.  Cache of sampled align channels
// (packed locators) per (anim, channel); one global instance (bss 0x1721c50, set up by
// GameInitInternal with 0x100 entries / 0xf00 locators).  Field names [N] from the asserts of
// EvictEntry; inline helpers named by the asserts of '.\ndlib/anim/anim-align-cache.h'.
// load-registry.cpp and tu_0788.cpp still see the global as U8[] with free-function callees.
// ---------------------------------------------------------------------------
// 14-byte packed locator: position xyz and rotation xyzw as halfs.  [V 0x9d5930]
struct Unk_AACPackedLocator
{
    uint16_t m_pos[3];   // +0x00
    uint16_t m_rot[4];   // +0x06

    void FromLocator(const Locator& loc);   // 0x9d5930 [N] (asserts 'IsFinite(p)', 'IsNormal(r)')
};

// 12-byte cache entry.  [V 0x9d5719..0x9d5788, 0x9d6586..0x9d6630]
struct Unk_AACEntry
{
    uint32_t m_key;            // +0x00 channel id + anim +0x18 + anim +0x40 (sub_09d5590)
    uint16_t m_locatorStart;   // +0x04 first locator in m_pLocators [I name, 'locatorStart' local]
    uint16_t m_numLocators;    // +0x06 locators cached
    uint16_t m_firstSample;    // +0x08 [I] sample index of the first cached locator
    uint16_t m_numSamples;     // +0x0a [I] samples of the whole channel

    float PhaseStart() const;  // inline [N 'PhaseStart', anim-align-cache.h line 0x64]
    float PhaseEnd() const;    // inline [N 'PhaseEnd', anim-align-cache.h line 0x6e]
};

class Unk_AnimAlignCache
{
public:
    Unk_SpinLock          m_lock;          // +0x00
    Unk_AACEntry*         m_pEntries;      // +0x20
    uint16_t              m_numEntries;    // +0x28 [N]
    uint16_t              m_maxEntries;    // +0x2a [N]
    uint32_t              pad_2c;
    Unk_AACPackedLocator* m_pLocators;     // +0x30
    uint16_t              m_numLocators;   // +0x38 [N]
    uint16_t              m_maxLocators;   // +0x3a [N]
    uint32_t              pad_3c;
    uint32_t*             m_pSentinal;     // +0x40 [N] holds kAACSentinalVal 0x53544f50

    Unk_AnimAlignCache();                                                  // 0x9d48e0
    bool     sub_09d4920(uint16_t maxEntries, uint16_t maxLocators);        // 0x9d4920 allocate
    void     sub_09d49f0();                                                 // 0x9d49f0 empty (per frame)
    uint32_t sub_09d5590(const void* pAnim, uint32_t channelId) const;      // 0x9d5590 entry key
    int32_t  sub_09d55a0(uint32_t key) const;                               // 0x9d55a0 entry index or -1
    void     EvictEntry(int32_t entryIndex);                                // 0x9d55e0 [N]
    bool     sub_09d5900();                                                 // 0x9d5900 evict entry 0
    bool     sub_09d64b0(const void* pAnim, uint32_t channelId, float phase);   // 0x9d64b0 phase cached
    void     sub_09d66e0();                                                 // 0x9d66e0 evict all (locked)
    // o55-ndanim-25: samples channelId of pAnim over [phaseStart, phaseEnd] into a new entry.
    bool     TryCacheAnim(const struct Unk_9f99e0_Entry* pAnim, uint32_t channelId, float phaseStart,
                          float phaseEnd);                                  // 0x9d4a00 [N]
};

// ---------------------------------------------------------------------------
// attach-system.cpp (TU 1118), appended by o55-ndanim-6.  An attach system: a fixed array of
// attach points (0x30-byte specs) allocated once, each a locator offset relative to a joint
// of the owner's Unk_AnimData (or relative to the object when the joint is invalid).  Points
// are added one by one (sub_0a05200) or from a DC set looked up by id in the map 0x2a05a814.
// Field names [N] from the asserts of SetPointOffset / GetLocator / GetDebugName
// ('attachPointIndex.GetValue() < m_allocCount', '... < m_pointCount', 'm_pAnimData',
// 'spec.m_jointIndex == kInvalidJointIndex || (m_pAnimData && (spec.m_jointIndex <
// m_pAnimData->m_jointCache.GetNumTotalJoints()))').  Class names UNRESOLVED.  The functions are
// free functions because GetLocator (0xa05520) and sub_0a053b0 were already declared that way
// (here and in unk/gamelib-script.h); the first parameter is the attach system.
// ---------------------------------------------------------------------------
enum { kInvalidJointIndex = -1 };   // [N] name from the assert text, value [V 0xa05550]

// 0x30 bytes [V 0xa04e30: new[] stride 0x30].
struct Unk_AttachPointSpec
{
    Locator  m_offset;       // +0x00 [V] locator relative to the joint (SetPointOffset)
    uint32_t m_id;           // +0x20 [V] attach point id (searched by FindPointIndexById)
    int32_t  m_jointIndex;   // +0x24 [N] joint index or kInvalidJointIndex
    uint32_t m_28;           // +0x28 [V] 0 on construction; sub_0a05da0 / sub_0a05dc0

    Unk_AttachPointSpec();                                                         // 0xa04d50
    Unk_AttachPointSpec(uint32_t id, int32_t jointIndex);                          // 0xa04d60
    Unk_AttachPointSpec(uint32_t id, int32_t jointIndex, const Locator& offset);   // 0xa04d90
    explicit Unk_AttachPointSpec(uint32_t id);                                     // 0xa04db0
    Unk_AttachPointSpec(uint32_t id, const Locator& offset);                       // 0xa04de0
};

// 0x18 bytes [V 0xa04e10 clears 0x18].
struct Unk_AttachSystem
{
    uint32_t             m_allocCount;   // +0x00 [N]
    uint32_t             m_pointCount;   // +0x04 [N]
    Unk_AttachPointSpec* m_pPoints;      // +0x08 [V] new[] m_allocCount specs
    Unk_AnimData*        m_pAnimData;    // +0x10 [N]
};

// Entry of the DC attach point set (count at +0, entries at +8).  [V 0xa04f60..0xa04fc3]
struct Unk_DcAttachPointDef
{
    uint32_t m_id;        // +0x00
    uint32_t m_jointId;   // +0x04 0 = no joint (joint index 0)
    uint8_t  pad_08[8];
    Locator  m_offset;    // +0x10
};
struct Unk_DcAttachPointSet
{
    int32_t                     m_count;      // +0x00
    uint32_t                    pad_04;
    const Unk_DcAttachPointDef* m_pPoints;    // +0x08
};

void        sub_0a04e10(Unk_AttachSystem* pSys);                                      // 0xa04e10 construct (all zero)
void        sub_0a04e30(Unk_AttachSystem* pSys, uint32_t count);                      // 0xa04e30 allocate count specs
bool        sub_0a04ea0(Unk_AttachSystem* pSys, uint32_t setId, uint32_t extra);      // 0xa04ea0 allocate set + extra, add the set
bool        sub_0a05000(Unk_AttachSystem* pSys, uint32_t setId);                      // 0xa05000 add a set into free slots
void        sub_0a05120(Unk_AttachSystem* pSys, const Unk_AttachSystem* pOther);      // 0xa05120 copy (no anim data)
void        sub_0a051c0(Unk_AttachSystem* pSys, Unk_AnimData* pAnimData);             // 0xa051c0
void        sub_0a051d0(Unk_AttachSystem* pSys);                                      // 0xa051d0 m_pointCount = 0
void        sub_0a051e0(Unk_AttachSystem* pSys, intptr_t delta, uintptr_t lo, uintptr_t hi); // 0xa051e0 relocate
void        sub_0a05200(Unk_AttachSystem* pSys, const Unk_AttachPointSpec* pSpec);   // 0xa05200 add a point
void        SetPointOffset(Unk_AttachSystem* pSys, Unk_AttachIndex index, const Locator& offset); // 0xa05280 [N]
void        SetJoint(Unk_AttachSystem* pSys, Unk_AttachIndex index, int32_t jointIndex);     // 0xa05300 [N]
bool        sub_0a05370(const Unk_AttachSystem* pSys, uint8_t* pOut, int32_t jointIndex); // 0xa05370 first point on a joint
// sub_0a053b0 (find point by id) is declared in unk/gamelib-script.h.
uint8_t     FindPointIndexById(const Unk_AttachSystem* pSys, uint32_t id);            // 0xa053f0 [N] 0xff + assert if absent
const Unk_AttachPointSpec* GetPointSpec(const Unk_AttachSystem* pSys, Unk_AttachIndex index); // 0xa05490 [N]
bool        sub_0a054f0(const Unk_AttachSystem* pSys, Unk_AttachIndex index);                 // 0xa054f0 index < m_pointCount
int32_t     sub_0a05500(const Unk_AttachSystem* pSys, Unk_AttachIndex index);                 // 0xa05500 joint index or 0
// GetLocator (0xa05520) is declared above (void* first parameter).
Unk_Vec4    GetAttachPosition(const Unk_AttachSystem* pSys, Unk_AttachIndex index);           // 0xa05770 [N]
Locator     sub_0a058f0(const Unk_AttachSystem* pSys, uint32_t id);                   // 0xa058f0 GetLocator by id
Unk_Vec4    sub_0a059b0(const Unk_AttachSystem* pSys, uint32_t id);                   // 0xa059b0 GetAttachPosition by id
void        sub_0a05a70(Unk_AttachSystem* pSys, Unk_AttachIndex index, const Locator& locWs); // 0xa05a70 set offset from a world locator
void        sub_0a05bc0(Unk_AttachSystem* pSys, uint32_t id, const Locator& locWs);   // 0xa05bc0 same, by id
uint32_t    sub_0a05da0(const Unk_AttachSystem* pSys, Unk_AttachIndex index);                 // 0xa05da0 spec m_28 or 0
void        sub_0a05dc0(Unk_AttachSystem* pSys, Unk_AttachIndex index, uint32_t value);       // 0xa05dc0 set spec m_28
const char* GetDebugName(const Unk_AttachSystem* pSys, Unk_AttachIndex index);                // 0xa05de0 [N] "" in this build

// ---------------------------------------------------------------------------
// anim-overlay.cpp (TU 1104), appended by o55-ndanim-6.  Animation overlays: per layer
// (layers named by a DC priorities map) one DC overlay set remapping anim names.  The owner
// (Unk_AnimOverlays, 0x20 bytes) keeps the set ids and the priorities; the snapshot
// (Unk_AnimOverlay, above) holds the set pointers, a 4-entry variant table and a hash.  Names
// [N] from the asserts ('m_pOverlaySnapshot', 'm_pPriorities', 'pOverlaySet', function names
// Init, GetLayerIndex, GetLayerName, ClearLayer, SetOverlaySet, IsOverlaySet,
// GetCurrentOverlaySet, NotifyDcUpdated).  Class names UNRESOLVED.
// ---------------------------------------------------------------------------
// DC overlay set.  [V 0x9eeec9..0x9eeef0, 0x9ef2dc..0x9ef311, 0x9ee264, 0x9ee381]
struct Unk_DcAnimOverlaySet
{
    const Unk_AnimOverlayEntry* m_pEntries;    // +0x00 0x28-byte entries
    uint32_t                    m_count;       // +0x08
    uint32_t                    m_layerName;   // +0x0c layer id looked up in the priorities map
    uint32_t                    m_id;          // +0x10 [I] set id (kept per layer; hashed)
    uint8_t                     pad_14[0xc];
    const uint32_t*             m_pNames;      // +0x20 anim name of each entry
};

struct Unk_DcMap;   // unk/script.h
// DC priorities record: layer name -> int32 layer index.  [V 0x9edf3d, 0x9edfac]
struct Unk_DcAnimOverlayPriorities
{
    uint64_t         m_00;
    const Unk_DcMap* m_pMap;   // +0x08 (unk/script.h)
};

// Variant table entry (8 bytes, 4 entries): most recently advanced id first.  [V 0x9ee910]
struct Unk_AnimOverlayVariant
{
    uint32_t m_id;
    uint8_t  m_value;
    uint8_t  pad_05[3];
};

// Cached remap result, returned in rax:rdx.  [V 0x9eeae0]
struct Unk_AnimRemapCache
{
    uint32_t m_name;       // +0x00
    uint32_t m_remapped;   // +0x04
    uint32_t m_hash;       // +0x08 snapshot hash the result is valid for
};

struct Unk_AnimOverlays
{
    Unk_AnimOverlay*                   m_pOverlaySnapshot;   // +0x00 [N]
    uint32_t                           m_prioritiesId;       // +0x08 [V]
    uint32_t                           pad_0c;
    uint32_t*                          m_pSetIds;            // +0x10 [V] set id per layer
    const Unk_DcAnimOverlayPriorities* m_pPriorities;        // +0x18 [N]

    void        sub_09edd10();                                              // 0x9edd10 construct
    void        Init(uint32_t prioritiesId, bool flag);                     // 0x9edd20 [N]
    int32_t     GetLayerIndex(uint32_t layerName) const;                    // 0x9edef0 [N]
    uint32_t    GetLayerName(int32_t layerIndex) const;                     // 0x9edf60 [N]
    void        ClearLayer(uint32_t layerName);                             // 0x9edfe0 [N]
    uint32_t    sub_09ee0a0() const;                                        // 0x9ee0a0 number of layers
    bool        sub_09ee180(uint32_t setId, bool allowMissing);             // 0x9ee180 SetOverlaySet by id
    bool        SetOverlaySet(const Unk_DcAnimOverlaySet* pOverlaySet, bool allowMissing); // 0x9ee1c0 [N]
    bool        IsOverlaySet(uint32_t setId) const;                         // 0x9ee3b0 [N]
    uint32_t    sub_09ee550(uint32_t layerName) const;                      // 0x9ee550 current set id or 0
    const Unk_DcAnimOverlaySet* GetCurrentOverlaySet(uint32_t layerName) const; // 0x9ee570 [N]
    void        NotifyDcUpdated();                                          // 0x9ee670 [N]
    uint32_t    sub_09ee880(uint32_t id) const;                            // 0x9ee880 variant of id
    void        sub_09ee900(uint32_t id, uint32_t count, bool random);      // 0x9ee900
    uint32_t    sub_09eea90(uint32_t name) const;                           // 0x9eea90 remapped name
    Unk_AnimRemapCache sub_09eeae0(const Unk_AnimRemapCache& cache) const;  // 0x9eeae0 cached remap
    void        sub_09eeb80(intptr_t delta, uintptr_t lo, uintptr_t hi);    // 0x9eeb80 relocate
    void        sub_09eec20() const;                                        // 0x9eec20 print the layers
};

void sub_09eec00();                   // 0x9eec00 register the DC-reload observer once
void sub_09ef7b0(Unk_AnimData* pAnim);    // 0x9ef7b0 per anim slot: re-resolve its overlays (observer callback)

// anim-control.cpp (TU 1114, not reconstructed).  [I roles]
void sub_09fb830(void* pAnimControl, Unk_AnimOverlay* pSnapshot);   // 0x9fb830
void sub_09fb710(void* pAnimControl);                               // 0x9fb710

// Appended by o55-gjm-1 (joint modifiers, TU 242).  [V 0x9fad80, 0x9ce820]
// 0x9fad80 (anim-control.cpp): the layer 0x7339d08c when it is active (+0x14) and a state layer
// (m_type 2), else NULL.  (player-face.cpp / net-character-death.cpp still declare it locally
// returning void*.)
Unk_AnimStateLayer* sub_09fad80(void* pAnimControl);                                       // 0x9fad80
// 0x9ce820 (anim-state-layer.cpp): locator of channel channelId, returned through sret;
// *pValid (if given) receives the evaluation's valid byte; pDefault (if given) seeds the result
// (identity otherwise).  Roles of pOther UNRESOLVED.
Locator sub_09ce820(const Unk_AnimStateLayer* pLayer, uint32_t channelId, bool* pValid,
                    bool* pOther, const Locator* pDefault);                                 // 0x9ce820

// ---------------------------------------------------------------------------
// skel-table.cpp (TU 1088), appended by o55-ndanim-7.  The skeleton table: up to 256 entries
// (g_171fc00, count g_1721400; 'm_table[i].m_pSkel', 'm_numEntries < kMaxNumEntries' [N]) of
// logged-in skeletons (Unk_ArtSkel, unk/ndphys.h; the same object as Unk_AnimSkelInfo above),
// the retarget table (48 x Unk_RetargetEntry at g_1721480, count g_1721c00;
// 'm_numRetargetEntries < kMaxNumRetargetEntries' [N]) and a listener list told about every
// login / logout.
// ---------------------------------------------------------------------------
struct Unk_ArtSkel;          // unk/ndphys.h
struct Unk_RetargetEntry;    // unk/ndphys.h

// DC record of one skeleton retarget ('pSkelRetarget' [N] 0x9d1d99), 0x30 bytes (array stride
// 0x9d1af6).  [V]
struct Unk_DcSkelRetarget
{
    uint32_t m_00;          // +0x00 [V 0x9d7297] must be 0 for anim-table.cpp's retarget fallback
    uint8_t  pad_04[8];
    uint32_t m_srcNameId;   // +0x0c [V 0x9d1dd7] compared with the table entries' name id
    uint32_t m_dstNameId;   // +0x10 [V 0x9d1e26]
    uint8_t  pad_14[0xc];
    uint16_t m_20;          // +0x20 [V 0x9d1c93] copied to Unk_RetargetEntry::field_20
    uint16_t pad_22;
    uint32_t m_24;          // +0x24 [V 0x9d1e56] nonzero: BuildRetargetEntries calls sub_09d7100
    float    m_28;          // +0x28 [V 0x9d1c73] copied to Unk_RetargetEntry::field_24
    uint32_t pad_2c;
};

// The DC list at LookupPointer(0xfe014fd2) read by sub_09d1aa0.  [V 0x9d1ac8]
struct Unk_DcSkelRetargetList
{
    const Unk_DcSkelRetarget* m_pArray;   // +0x00
    uint32_t                  m_count;    // +0x08
};

// Listener (vt_14eaeb0: 2 slots, both empty in the base: 0x9d43d0, 0x9d43e0).  Slot 0 is called
// on logout (0x9d196c), slot 1 on login (0x9d183c).  [V]
class Unk_SkelTableListener
{
public:
    Unk_SkelTableListener() : m_pNext(NULL), m_pPrev(NULL) {}
    virtual void vf_00(Unk_ArtSkel* pSkel, const char* pName);   // +0x00 logout [I role]
    virtual void vf_08(Unk_ArtSkel* pSkel, const char* pName);   // +0x08 login [I role]

    Unk_SkelTableListener* m_pNext;   // +0x08
    Unk_SkelTableListener* m_pPrev;   // +0x10
};

// Skeleton table entry, 0x18 bytes.  [V]
struct Unk_SkelTableEntry
{
    Unk_ArtSkel* m_pSkel;      // +0x00 [N 'm_table[i].m_pSkel']
    const char*  m_pName;      // +0x08 [V 0x9d17e4] LoginSkeleton arg 1
    uint32_t     m_nameId;     // +0x10 [V 0x9d17fc] StringToStringId(m_pName, true)
    int32_t      m_refCount;   // +0x14 [V] sub_09d1600 / sub_09d1650; signed (jle 0x9d1946)
};

extern Unk_SkelTableEntry g_171fc00[256];   // m_table [N]
extern uint32_t           g_1721400;        // m_numEntries [N]
extern Unk_RetargetEntry  g_1721480[48];    // retarget entries
extern uint32_t           g_1721c00;        // m_numRetargetEntries [N]
extern uint32_t           g_1721c04;        // generation, bumped (never 0) on login / logout;
                                            // read by 0x9baf70.. and 0xa07ba0 [V]
extern uint64_t           g_1721c10[2];     // set to all ones by sub_09d1280; role UNRESOLVED
extern uint64_t           g_1721c20[2];
// g_1721c30 (listener list head) is file-static in skel-table.cpp [V rip-relative].

typedef void (*Unk_SkelRetargetFn)(uint32_t skelId, uint32_t arg, Unk_RetargetEntry* pEntry, void* pCtx);

void                sub_09d1280();                                       // 0x9d1280 reset g_1721c10 / g_1721c20
void                sub_09d12b0();                                       // 0x9d12b0 reset listener list
void                sub_09d12d0(Unk_SkelTableListener* pListener);       // 0x9d12d0 add listener
void                sub_09d1300(Unk_SkelTableListener* pListener);       // 0x9d1300 remove listener
Unk_SkelTableEntry* sub_09d1320(uint32_t skelId);                        // 0x9d1320 entry by skeleton id
Unk_SkelTableEntry* sub_09d1370(const Unk_ArtSkel* pSkel);               // 0x9d1370 entry by skeleton
const char*         sub_09d1400(uint32_t skelId);                        // 0x9d1400 name by skeleton id
uint32_t            sub_09d1470(uint32_t skelId);                        // 0x9d1470 name id by skeleton id
Unk_ArtSkel*        sub_09d14d0(uint32_t nameId);                        // 0x9d14d0 skeleton by name id
void                sub_09d1600(const Unk_ArtSkel* pSkel);               // 0x9d1600 add reference
void                sub_09d1650(const Unk_ArtSkel* pSkel);               // 0x9d1650 release reference
void                LoginSkeleton(Unk_ArtSkel* pSkel, const char* pName);   // 0x9d16a0 [N]
void                sub_09d1890(Unk_ArtSkel* pSkel, const char* pName);  // 0x9d1890 logout
void                sub_09d1a00(uint32_t skelId);                        // 0x9d1a00 clear retargets of a skeleton
int32_t             sub_09d1a50(uint32_t nameId);                        // 0x9d1a50 total references of a name
void                sub_09d1aa0();                                       // 0x9d1aa0 add the DC retarget list
void                AddRetargetEntry(const Unk_DcSkelRetarget* pRec);    // 0x9d1be0 [N]
void                sub_09d4120();                                       // 0x9d4120 empty
bool                sub_09d4180(uint32_t srcNameId, uint32_t dstNameId); // 0x9d4180 enable retarget
bool                sub_09d4260(uint32_t srcNameId, uint32_t dstNameId); // 0x9d4260 disable retarget
void                sub_09d4340(uint32_t skelId, uint32_t arg, Unk_SkelRetargetFn fn, void* pCtx);   // 0x9d4340
// Joint cache of an anim data (Unk_AnimData +0x28, TU 1113): 0x30-byte joint transforms.
// [V 0x9f6c50 / 0x9f7160 index * 0x30; roles I from 0x208030, which reads +0x20 as a position
// and +0x10 as a rotation]
struct Unk_AnimJointXform
{
    Unk_Vec4 m_scale;   // +0x00 [I]
    Unk_Vec4 m_rot;     // +0x10 [I]
    Unk_Vec4 m_trans;   // +0x20 [I]
};
void*                     sub_09f88d0(void* pAnimControl);   // 0x9f88d0 GetJointCache [N assert function 'GetJointCache']: &m_pAnimData->m_28 (Unk_AnimDataSub28*)
void*                     GetSkeleton(void* pAnimControl);   // 0x9f8870 [N] m_pAnimData->m_pSkelInfo->m_28
Unk_AnimJointXform*       sub_09f6900(Unk_AnimDataSub28* self);                     // 0x9f6900 joint transform array (through m_00)
Unk_AnimJointXform*       sub_09f6c50(Unk_AnimDataSub28* self, uint32_t index);     // 0x9f6c50 &m_08[index]
void                      sub_09f7160(Unk_AnimDataSub28* self, uint32_t index, const Unk_AnimJointXform* pXform); // 0x9f7160 m_08[index] = *pXform

// ---------------------------------------------------------------------------
// anim-state-layer-step.cpp (TU 1115), appended by o55-ndanim-7.  Further members of the state
// layer, as free functions (layer in rdi).  sub_09fbc70 / 0x9fbd30 / 0x9fbd50 / 0x9fbd70 /
// 0x9fbdb0 / 0x9fc5b0 are declared above.
// ---------------------------------------------------------------------------
void RemoveChangeRequestByIndex(Unk_AnimStateLayer* pLayer, uint32_t index, uint32_t a, void* p);   // 0x9fc2b0 [N] not reconstructed; params [V 0x9fc2c1], return UNRESOLVED
Unk_AnimStateInstance*       sub_09fbcb0(Unk_AnimStateLayer* pLayer, uint32_t id);          // 0x9fbcb0 instance by id, newest track first
const Unk_AnimStateSnapshot* sub_09fbdf0(const Unk_AnimStateLayer* pLayer, uint32_t id);    // 0x9fbdf0 snapshot of that instance [I const]
Unk_AnimStateSnapshot*       sub_09fbe80(Unk_AnimStateLayer* pLayer, uint32_t id);          // 0x9fbe80
void     sub_09fbf10(Unk_AnimStateLayer* pLayer);                                         // 0x9fbf10
void     sub_09fbfc0(Unk_AnimStateLayer* pLayer);                                         // 0x9fbfc0
void     sub_09fc040(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstanceTrack* pTrack);     // 0x9fc040 release a track
void     sub_09fc150(Unk_AnimStateLayer* pLayer, Unk_AnimStateInstance* pInst);           // 0x9fc150 release an instance
void     sub_09fc1c0(Unk_AnimStateLayer* pLayer);                                         // 0x9fc1c0
void     sub_09fc200(Unk_AnimStateLayer* pLayer);                                         // 0x9fc200
void     sub_09fc250(Unk_AnimStateLayer* pLayer);                                         // 0x9fc250
void     sub_09fc280(Unk_AnimStateLayer* pLayer);                                         // 0x9fc280
Unk_AnimStateInstance*       sub_09fda20(Unk_AnimStateLayer* pLayer);                     // 0x9fda20 allocate an instance
Unk_AnimStateInstanceTrack*  sub_09fdbf0(Unk_AnimStateLayer* pLayer, const Unk_AnimStateInstance* pInst);   // 0x9fdbf0 track holding pInst
bool     sub_09fdc60(Unk_AnimStateLayer* pLayer, const Unk_AnimStateInstance* pInst);     // 0x9fdc60 pInst heads a track
void     sub_09fe3e0(Unk_AnimStateLayer* pLayer, float f);                                // 0x9fe3e0
void     sub_09fe440(Unk_AnimStateLayer* pLayer, void* p, float f);                       // 0x9fe440
void     sub_09fe4c0(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx);   // 0x9fe4c0 oldest track first
void     sub_09fe530(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx);   // 0x9fe530 newest track first
void     sub_09fe5b0(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx);   // 0x9fe5b0 newest track first
void     sub_09fe630(Unk_AnimStateLayer* pLayer, Unk_AnimInstanceVisitor pFn, void* pCtx);   // 0x9fe630 oldest track first
const void*               sub_09f8930(const void* pAnimControl);                    // 0x9f8930 GetJointCache [N assert function] (second variant, line 0x9c): &m_pAnimData->m_28
const Unk_Vec4*           sub_09f6a80(const Unk_AnimDataSub28* self, uint32_t index); // 0x9f6a80 &m_10[index] (0x20-byte entries; first vector a position [I])

// Joint chain (ik/joint-chain.cpp, TU 1133) and arm IK (armik.cpp, TU 1124); appended by o55-gjm-1
// for weapon-grip-modifier.cpp, which embeds an Unk_ArmIk at +0x28 and inlines its destructor.
// [V 0xa09890 ctor, 0xa166d0 base chain dtor, 0x209b00 inlined dtors]
#include "unk/assert.h"   // RECON_ASSERTF in the armik.h inline Init overrides
class Process;
struct Unk_ProcessHandleRec;   // unk/process.h
// Joint data block of a chain (m_jointData [N assert 'm_jointData', GetJointLocLs 0xa17360]);
// arrays indexed by chain joint.  Pointers +0x00..+0x20 are relocated by 0xa167f0.
// Updated by o55-ndanim-10 (joint-chain.cpp).
struct Unk_JointChainData
{
    Locator*  m_jointLocLs;   // +0x00 [V 0xa17472] local-space locators (GetJointLocLs) [I role]
    Locator*  m_jointLocWs;   // +0x08 [V 0xa1749e] world-space locators [I role]
    Unk_Vec4* m_10;           // +0x10 [V 0xa16923] relocated; per-joint scale (joint transform +0x00) [V 0xa17a39, 0xa1957b] (o55-ndanim-24)
    float*    m_18;           // +0x18 [V 0xa1786d] per-joint length summed by sub_0a17830 [I role]
    bool*     m_jointValid;   // +0x20 [N assert 'm_jointData->m_jointValid[jointOffset]']
    float     m_28;           // +0x28 [V 0xa178a4] uniform scale: local positions are multiplied by it [V 0xa19a7c] (o55-ndanim-24)
    uint32_t  pad_2c;
    Unk_Vec4  m_30;           // +0x30 [V 0x9efb00] written by Unk_LegIkChain::vf_70
    Unk_Vec4  m_40;           // +0x40 [V 0x9efb00]
};
// Joint limit data (joint-limits.cpp, TU 1131), 0x80 bytes; moved here from joint-limits.cpp by
// o55-ndanim-10 because the chain's limit table (m_30) holds an array of them.
struct Unk_JointLimitData
{
    Unk_Vec4 m_00;       // +0x00 [V 0xa16ac2] bind-pose position of the joint (sub_0a16d50; 0 for joint 0) (o55-ndanim-24)
    Unk_Vec4 m_10;       // +0x10 [V 0xa16acd] bind-pose rotation (identity for joint 0)
    Unk_Vec4 m_20;       // +0x20 [V 0xa16adb] 0 on setup
    Unk_Vec4 m_30;       // +0x30 [V 0xa16ae6] (0, 0, 0, 1) on setup
    void*   m_ptrs[5];   // +0x40 [V 0xa12374..0xa123f4] relocated pointers (+0x48 read by ApplyJointLimit);
                         //       the chain destructor 0xa166d0 frees [0..2] with operator delete[]
    int32_t m_type;      // +0x68 [V 0xa15810, 0xa19921] 0 = no limit
    float   m_6c;        // +0x6c [V 0xa15844]
    uint8_t pad_70[4];   // +0x70 zeroed by sub_0a169a0
    int32_t m_74;        // +0x74 [V 0xa1709f] definition +0x44 (o55-ndanim-24)
    uint8_t pad_78[8];
};
// Limit table of a chain (+0x30): a DC symbol and one Unk_JointLimitData per chain joint.  Only
// joint-chain.cpp touches its members, so it is defined there.
struct Unk_JointChainLimits;
// Corrected by o55-ndanim-8 (armik.cpp): joint-chain.cpp has two levels.  The base (vtable
// 0x14eb668, 13 slots: slot 0 Init(Process*) 0xa167d0, slots 1/2 destructor 0xa166d0/0xa167b0,
// slot 3 relocate 0xa167f0, slots 4, 6, 8..12 pure) and the chain proper (vtable 0x14eb6e0,
// constructor 0xa19b50 sets type +0x18 = 2; slot 0 0xa19ba0; slot 13 Init(Process*, start, end)
// 0xa19c00).  The chain's own destructor is empty and inline: ~ArmIkChain (0xa0a9f0) jumps
// straight to the base destructor (Unk_JointChain's D2/D0 are emitted in joint-chain.cpp at
// 0xa1a860 / 0xa1a870).  Slot signatures from joint-chain.cpp (o55-ndanim-10): slot 4 returns
// the parent of a chain joint (Unk_JointChain: joint - 1), slot 8 brings a joint's world
// locator up to date, slot 9 invalidates from a joint, slot 10 tests validity.
class Unk_JointChainBase                   // vtable 0x14eb668 [V 0xa166d0]
{
public:
    Unk_JointChainBase();                                               // 0xa16690 (inlined everywhere)
    virtual bool Init(Process* pObj);                                   // 0  0xa167d0
    virtual ~Unk_JointChainBase();                                      // 1, 2  0xa166d0, 0xa167b0
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);    // 3  relocate 0xa167f0 [V 0xa0994f]
    virtual int  vf_20(int joint) = 0;                                  // 4  parent joint [V 0xa17338]
    virtual void vf_28();                                               // 5  0xa184e0
    virtual void vf_30() = 0;                                           // 6
    virtual void vf_38(const Locator& parentWs, const Locator& jointLs, Locator* pJointWs);   // 7  0xa19a60 [V 0xa18687] (o55-ndanim-24)
    virtual void vf_40(int joint) = 0;                                  // 8  [V 0xa17490]
    virtual void vf_48(int joint, bool flag) = 0;                       // 9  [V 0xa19111]
    virtual bool vf_50(int joint) = 0;                                  // 10 [V 0xa19fd0]
    virtual void vf_58(int joint) = 0;                                  // 11 [V 0xa19fe0]
    virtual void vf_60(int numJoints) = 0;                              // 12 [V 0xa179e9: rsi = m_numJoints] (o55-ndanim-24)

    Unk_ProcessHandleRec* m_08;     // +0x08 [V 0xa167dc] owner +0x78 (handle record)
    uint32_t m_10;     // +0x10 [V 0xa167e0] owner +0x8c (unique id)
    uint32_t pad_14;
    uint16_t m_type;   // +0x18 [V 0xa19b84] 2 = Unk_JointChain, 3 = Unk_ArmIkChain [V 0xa08bcd]
    int16_t  m_numJoints;   // +0x1a [N assert 'jointOffset < m_numJoints'] (was m_1a)
    uint32_t pad_1c;
    int16_t* m_20;     // +0x20 [V 0xa171b0] skeleton joint index of each chain joint [I role]
    Unk_JointChainData* m_jointData;   // +0x28 [N assert 'm_jointData'] (was m_28)
    Unk_JointChainLimits* m_30;        // +0x30 [V 0xa166f9]
};
class Unk_JointChain : public Unk_JointChainBase   // vtable 0x14eb6e0, 14 slots [V 0xa19b50]
{
public:
    ~Unk_JointChain() override {}
    Unk_JointChain();                                                   // 0xa19b50
    virtual bool Init(Process* pObj);                                   // 0  0xa19ba0
    virtual int  vf_20(int joint);                                      // 4  0xa19d30
    virtual void vf_30();                                               // 6  0xa19d40
    virtual void vf_40(int joint);                                      // 8  0xa19e60
    virtual void vf_48(int joint, bool flag);                           // 9  0xa19fb0
    virtual bool vf_50(int joint);                                      // 10 0xa19fd0
    virtual void vf_58(int joint);                                      // 11 0xa19fe0
    virtual void vf_60(int numJoints);                                  // 12 0xa19fc0 (argument unused)
    virtual bool Init(Process* pObj, uint32_t startJoint, uint32_t endJoint);   // 13 0xa19c00 (joint name ids)

    int32_t  m_38;     // +0x38 [V 0xa19b8a] -1; first joint whose world locator is stale [I role]
};
// Joint index (in the chain) of a joint name id, < 0 when absent.  [V 0xa08c3f; INFERRED role]
int32_t sub_0a17200(Unk_JointChainBase* pChain, uint32_t jointName);
// Joint `joint` as two vectors: [0] position, [1] rotation (same declaration as unk/leg-ik.h).
const Unk_Vec4* sub_0a17480(Unk_JointChainBase* pChain, int joint);
// Called for (shoulder, elbow) and (elbow, wrist) before the arm IK solve; result unused.  [V 0xa08d16]
float sub_0a17830(Unk_JointChainBase* pChain, int joint, int childJoint);
// Rotates `joint` by `rot` (same declaration as unk/leg-ik.h).  INFERRED role.
Unk_Vec4 sub_0a186c0(Unk_JointChain* pChain, int joint, const Unk_Vec4& rot, bool flag);
// Owner process of the chain [I] (footik.cpp 0x9efb12), skeleton joint of chain joint `joint` [I]
// (0x9efb2a), and a chain update run before reading joints [I] (0x9efb0a, 0xa0a63b).
Process* sub_0a17130(Unk_JointChainBase* pChain);
int32_t  sub_0a171b0(Unk_JointChainBase* pChain, int joint);
void     sub_0a17d80(Unk_JointChain* pChain);
// Moves the chain by `offset` (leg-ik.cpp root adjustment).  INFERRED role.  [V 0x960b65]
void     sub_0a195a0(Unk_JointChain* pChain, const Unk_Vec4& offset, bool flag);
// Clamps chain joint `joint` against `ikData` (joint-limits.cpp, TU 1131, not reconstructed).
// The third argument is never read (UNRESOLVED type); `pScratch` is a 0x50-byte stack buffer or
// NULL.  [N assert function name]  First parameter: the chain (0xa1993b passes it).
void ApplyJointLimit(Unk_JointChainBase* pChain, Unk_JointLimitData* ikData, int unused, int joint,
                     void* pScratch);   // 0xa15780
// Further joint-chain.cpp accessors (o55-ndanim-10).  Chain joint = index into the chain,
// skeleton joint = m_20[chain joint].  Roles INFERRED unless a name is given.
const Locator* GetJointLocLs(const Unk_JointChainBase* pChain, int jointOffset);   // 0xa17360 [N assert function]
Locator  sub_0a174b0(Unk_JointChainBase* pChain, int joint);                          // 0xa174b0 (not reconstructed)
void*    sub_0a170e0(Unk_JointChainBase* pChain);                    // 0xa170e0 limit table DC symbol value
int      sub_0a171c0(const Unk_JointChainBase* pChain, int skelJoint);          // 0xa171c0 chain joint of a skeleton joint, -1
int      sub_0a172e0(Unk_JointChainBase* pChain, uint32_t jointName);          // 0xa172e0 skeleton joint of a joint name, -1
bool     sub_0a17310(Unk_JointChainBase* pChain, int joint, int childJoint);   // 0xa17310 joint is childJoint or a parent of it
const Locator*  sub_0a17660(const Unk_JointChainBase* pChain, int skelJoint);  // 0xa17660 GetJointLocLs by skeleton joint
const Unk_Vec4* sub_0a176b0(Unk_JointChainBase* pChain, int skelJoint);        // 0xa176b0 sub_0a17480 by skeleton joint
Locator  sub_0a17710(Unk_JointChainBase* pChain, int skelJoint);               // 0xa17710 sub_0a174b0 by skeleton joint
const Unk_Vec4* sub_0a17760(Unk_JointChainBase* pChain, uint32_t jointName);   // 0xa17760 sub_0a17480 by joint name
float    sub_0a178a0(const Unk_JointChainBase* pChain);                         // 0xa178a0 m_jointData->m_28
bool     sub_0a178b0(const Unk_JointChainBase* pChain, const uint64_t* pBits, int firstJoint); // 0xa178b0 128-bit joint set test
const Unk_Vec4* sub_0a188c0(Unk_JointChainBase* pChain, int joint);            // 0xa188c0 sub_0a17480 of the parent
void     sub_0a190f0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag);    // 0xa190f0 set local rotation
void     sub_0a19270(Unk_JointChainBase* pChain, int joint, const Locator& loc, bool flag);     // 0xa19270 set local locator
void     sub_0a19430(Unk_JointChainBase* pChain, int skelJoint, const Locator& loc, bool flag); // 0xa19430 same by skeleton joint
void     sub_0a19910(Unk_JointChainBase* pChain, int joint);                    // 0xa19910 apply the joint's limit
void     sub_0a19950(Unk_JointChainBase* pChain);                               // 0xa19950 apply the limits of joints 1..n-1
struct Unk_JointChainLimitSel;   // joint-chain.cpp (file-local view)
void     sub_0a199d0(Unk_JointChainBase* pChain, const Unk_JointChainLimitSel* pSel); // 0xa199d0 apply the limits of listed joints

// Joint chain with an explicit parent table (vtable 0x14eb760, 15 slots; constructor 0xa1a010
// sets type +0x18 = 1).  0x48 bytes.  Used by Unk_ArmIkRig (armik.cpp).  Slot signatures not
// listed here are UNRESOLVED; the functions not marked are not reconstructed.  (o55-ndanim-10)
// o55-ndanim-24: the original class is JointTree (assert message 'this variant of Init() it not
// intended to be used for JointTree', '.\ndlib/anim/ik/joint-chain.h', 0xa1a8ba); placeholder kept.
class Unk_JointChain_14eb760 : public Unk_JointChainBase
{
public:
    Unk_JointChain_14eb760();                                           // 0xa1a010
    virtual bool Init(Process* pObj);                                   // 0  0xa1a890
    virtual ~Unk_JointChain_14eb760();                                  // 1, 2  0xa1a050, 0xa1a090
    virtual void vf_18(intptr_t delta, uintptr_t lo, uintptr_t hi);    // 3  0xa1a4f0
    virtual int  vf_20(int joint);                                      // 4  0xa1a540 m_parents[joint]
    virtual void vf_28();                                               // 5  0xa1a5f0
    virtual void vf_30();                                               // 6  0xa1a550
    virtual void vf_40(int joint);                                      // 8  0xa1a620
    virtual void vf_48(int joint, bool flag);                           // 9  0xa1a780
    virtual bool vf_50(int joint);                                      // 10 0xa1a7e0 m_valid[joint]
    virtual void vf_58(int joint);                                      // 11 0xa1a7f0 m_valid[joint] = true
    virtual void vf_60(int numJoints);                                  // 12 0xa1a5a0
    virtual bool vf_68(Process* pObj, uint32_t rootJoint, int count, ...);   // 13 0xa1a0d0 (variadic joint name ids) (o55-ndanim-24)
    virtual bool vf_70(Process* pObj, uint32_t rootJoint, int count, const uint32_t* pEndJoints);   // 14 0xa1a1c0

    int16_t* m_parents;   // +0x38 [V 0xa1a540] parent chain joint of each joint [I role]; freed by the destructor
    bool*    m_valid;     // +0x40 [V 0xa1a7e0] [I role]; not freed by the destructor [V 0xa1a050]
};

// ArmIkChain [N assert message 'this variant of Init() it not intended to be used for
// ArmIkChain', '.\ndlib/anim/armik.h'].  0x50 bytes.  [V 0xa08a60, 0xa08a90, 0xa08b70]
class Unk_ArmIkChain : public Unk_JointChain   // vtable 0x14eb4a0 [V 0xa098b1]; inline destructor
{
public:
    Unk_ArmIkChain();                                                   // 0xa08a60
    virtual ~Unk_ArmIkChain() {}                                      // 0xa0a9f0 / 0xa0aa00 (armik.h)
    virtual bool Init(Process* pObj);   // 0xa0a970
    virtual bool Init(Process* pObj, uint32_t startJoint, uint32_t endJoint);   // 0xa0aa20
    bool Init(Process* pObj, int8_t armIndex, bool fromRoot, bool toProp);   // 0xa08a90
    void sub_0a08b70(float a, float b);                                 // 0xa08b70

    int8_t m_armIndex;     // +0x3c [V 0xa08aab] 0 or 1 (kLeftArm, kRightArm)
    int8_t m_joints[5];    // +0x3d [V 0xa08af5] chain indices of the five arm joint names
    bool   m_42;           // +0x42 [V 0xa08a7c, 0xa08b70]
    uint8_t pad_43;
    float  m_44;           // +0x44 [V 0xa08b74]
    float  m_48;           // +0x48 [V 0xa08b79]
};
// LegIkChain [N assert message 'this variant of Init() it not intended to be used for
// LegIkChain', '.\ndlib/anim/footik.h'] (footik.cpp, TU 1105).  0x48 bytes (leg-ik.h: the right
// chain is the left + 0x48).  Adds virtual slot 14 (0x9efb00).  [V 0x9ef9e0, 0x9efa10]
class Unk_LegIkChain : public Unk_JointChain   // vtable 0x14eb320, 15 slots
{
public:
    Unk_LegIkChain();                                                   // 0x9ef9e0
    virtual ~Unk_LegIkChain();                                        // 0x9f0b20 / 0x9f0b30 (footik.h)
    virtual bool Init(Process* pObj);   // 0x9f0aa0
    virtual bool Init(Process* pObj, uint32_t startJoint, uint32_t endJoint);   // 0x9f0b50
    virtual void vf_70();                                               // 14 0x9efb00
    bool Init(Process* pObj, int8_t legIndex, bool fromRoot);           // 0x9efa10

    int8_t m_legIndex;     // +0x3c [V 0x9efa2b]
    int8_t m_joints[6];    // +0x3d [V 0x9efa69] chain indices of the six leg joint names
                           // ([0] root side [V 0x9609e4], [3] ankle [V 0x960cbf], leg-ik.cpp)
};
// Foot IK solve request (footik.cpp, TU 1105; moved here from unk/leg-ik.h by o55-ndanim-10).
// 0x60 bytes; sub_09efc60 zeroes it and sets +0x50 to (0, pi, -pi, pi). [V 0x9efc60]
struct Unk_LegIkRequest
{
    Unk_JointChain* m_pChain;   // +0x00 [V 0x960ca1]
    uint8_t         pad_08[8];
    Unk_Vec4        m_target;   // +0x10 [V 0x960cad] goal position
    uint8_t         pad_20[0x30];
    Unk_Vec4        m_50;       // +0x50 [V 0x9600c8, 0x9efc7a] (0, pi, -pi, pi) [I angle limits]
};
void sub_09efc60(Unk_LegIkRequest* pReq);   // 0x9efc60 constructor
void SolveLegIk(Unk_LegIkRequest* pReq);    // 0x9efc80 [N]; return value unused by leg-ik.cpp
class Unk_ArmIk                             // vtable 0x14eb520, 0xb0 bytes [V 0xa09890; 0x209550: the next member is at +0xb0]
{
public:
    Unk_ArmIk();                                                        // 0xa09890
    virtual ~Unk_ArmIk() {}                                             // inline (0x209b00; 0xa0a890 / 0xa0a8c0)
    void sub_0a098f0(void* pOwner);                                     // 0xa098f0 set up both chains for the owner
    virtual void sub_0a09930(intptr_t delta, uintptr_t lo, uintptr_t hi);   // slot 2 0xa09930 relocate both chains

    Unk_ArmIkChain m_chain[2];   // +0x08, +0x58 [V]
    uint8_t        pad_a8[8];    // +0xa8 UNRESOLVED (not touched by the constructor)
};
// Arm IK subclass with one extra pointer (vtable 0x14eb548; constructor 0xa0a490, no caller in
// the image).  The pointee is a 0x48-byte joint chain (vtable 0x14eb760, ctor 0xa1a010) followed
// by a jacobian IK object (jacobian-ik.cpp); its setup 0xa0a320 is not reconstructed.
struct Unk_ArmIkRig;
class Unk_ArmIk_14eb548 : public Unk_ArmIk
{
public:
    explicit Unk_ArmIk_14eb548(Unk_ArmIkRig* pRig);                     // 0xa0a490
    virtual ~Unk_ArmIk_14eb548();                                     // 0xa0a900 / 0xa0a930
    virtual void sub_0a09930(intptr_t delta, uintptr_t lo, uintptr_t hi);   // slot 2 0xa0a510

    Unk_ArmIkRig* m_pRig;        // +0xb0 [V 0xa0a4f8]
};

// Arm IK solve request, 0x40 bytes.  The constructor 0xa08b80 zeroes it and sets
// m_armIndex = -1.  Field names [N] from the SolveArmIk asserts ('ik->m_armIndex').
// Same layout as globe-hand-ik.cpp's file-local view.
enum { kLeftArm = 0, kRightArm = 1 };   // [N assert text]
struct Unk_ArmIkRequest
{
    Unk_ArmIkRequest();                 // 0xa08b80

    Unk_JointChain* m_pChain;    // +0x00 [V 0xa08bca]
    int32_t         m_armIndex;  // +0x08 [N]
    uint32_t        pad_0c;
    Unk_Vec4        m_target;    // +0x10 [V 0xa08e01] goal position
    Unk_Vec4        m_result;    // +0x20 [V 0xa0986d] written on success [I role]
    float           m_blend;     // +0x30 [V 0xa08e4b, 0xa092b6] slerp weight of both rotations
    bool            m_34;        // +0x34 [V 0xa08e8c] fail when out of reach [I]
    uint8_t         pad_35[0xb];
};
bool SolveArmIk(Unk_ArmIkRequest* ik);  // 0xa08ba0 [N assert function name]

// ---------------------------------------------------------------------------
// anim-table.cpp (TU 1091), appended by o55-ndanim-7.  The art-group table: up to 512 entries
// (g_1721d00, count g_1724d00) pairing a skeleton id with a logged-in art group, a generation
// counter g_1724d04, and a listener list (head g_1724d08, vt_14eaed0: 7 slots, all inline
// virtuals emitted in other TUs: 0x483750, 0x483760, 0x483770, 0x483780, 0x277980, 0x483790,
// 0x277990).  Art items are Unk_9f99e0_Entry (name +0x00, 'ANIM' header +0x08, skeleton id +0x40).
// ---------------------------------------------------------------------------
// One 16-byte entry of an art group's item list.  [V 0x9d765d]
struct Unk_AnimArtGroupEntry
{
    uint64_t           m_00;
    Unk_9f99e0_Entry** m_ppItem;   // +0x08 NULL or the item
};
// Art group (same object as cutscene-table.cpp's file-local Unk_ArtGroup).  [V 0x9d76c2]
struct Unk_AnimArtGroup
{
    uint8_t                pad_00[0x1c];
    int32_t                m_numEntries;   // +0x1c
    Unk_AnimArtGroupEntry* m_pEntries;     // +0x20
};
// Table entry, 0x18 bytes.  [V 0x9d7700]
struct Unk_AnimTableEntry
{
    uint32_t          m_skelId;   // +0x00
    uint32_t          pad_04;
    Unk_AnimArtGroup* m_pGroup;   // +0x08
    int32_t           m_10;       // +0x10 summed per skeleton by sub_09d7600 [I count]
    uint32_t          pad_14;
};
// Listener: only the slots called from anim-table.cpp are given argument lists; +0x30 is
// UNRESOLVED.  +0x00 / +0x08 / +0x10 argument lists from LoginArtGroup 0x9d7539 / 0x9d748c /
// 0x9d75bf (o55-ndanim-23).
class Unk_AnimTableListener
{
public:
    virtual void vf_00(Unk_9f99e0_Entry* pAnim);                                 // per anim of the skeleton logged in
    virtual void vf_08(Unk_AnimArtGroup* pGroup, uint32_t skelId);               // login begins
    virtual void vf_10(Unk_AnimArtGroup* pGroup, uint32_t skelId, int32_t numAnims);   // login done
    virtual void vf_18(Unk_AnimArtGroup* pGroup);                                 // logout begins (0x9d7729)
    virtual void vf_20(Unk_AnimArtGroup* pGroup);                                 // logout done (0x9d77c9)
    virtual void vf_28(uint32_t skelId, Unk_AnimArtGroup* pGroup, void* pArg);   // 0x9d788f
    virtual void vf_30();

    Unk_AnimTableListener* m_pNext;   // +0x08
    Unk_AnimTableListener* m_pPrev;   // +0x10
};

extern Unk_AnimTableEntry    g_1721d00[512];
extern uint32_t              g_1724d00;      // entry count
extern uint32_t              g_1724d04;      // generation, incremented on logout
// g_1724d08 (listener list head) is file-static in anim-table.cpp: the original reaches it
// rip-relative [V 0x9d86fb, 0x9d785c].
extern uint64_t              g_1524cd0;      // .data; copy of g_1524a70.field_18 +0x28 (frame counter [I]) taken on logout

void              sub_09d7090();                                       // 0x9d7090 reset listener list
void              sub_09d70b0(Unk_AnimTableListener* pListener);       // 0x9d70b0 add listener
void              sub_09d70e0(Unk_AnimTableListener* pListener);       // 0x9d70e0 remove listener
Unk_9f99e0_Entry* sub_09d72c0(uint32_t skelId, uint32_t index);        // 0x9d72c0 LookupAnimByIndex [N]
void              sub_09d75e0();                                       // 0x9d75e0
bool              sub_09d76e0();                                       // 0x9d76e0
void              sub_09d7700(Unk_AnimArtGroup* pGroup);               // 0x9d7700 logout
void              sub_09d77e0(uint32_t skelId, bool b);                // 0x9d77e0 empty
uint32_t          sub_09d77f0(uint32_t skelId, void* pArg);            // 0x9d77f0 notify listeners per entry
void              ValidateAnimTable();                                 // 0x9d78e0 [N]
void*             sub_0a5c960(const void* pTable, uint32_t index);     // 0xa5c960 (TU 1188) item by index [I]

// ---------------------------------------------------------------------------
// pose-matching.cpp (TU 1103), appended by o55-ndanim-9.
// ---------------------------------------------------------------------------
// The align-cache instance and its channel read (anim-align-cache.cpp, TU 1090; ReadCachedChannel
// not reconstructed).  Returns true when the locator was read from the cache [V 0x9e7906].
// tu_0788.cpp / load-registry.cpp still declare the global as U8[] locally.
extern Unk_AnimAlignCache g_1721c50;
bool ReadCachedChannel(Unk_AnimAlignCache* pCache, uint32_t skelId, const Unk_9f99e0_Entry* pAnim,
                       uint32_t channelId, Locator* pOut, float phase);   // 0x9d5c20 [N]
// TU 1107 (not reconstructed): joint `index` of a pose source into *pOut [V 0x9e7938].  Type of
// the first argument and the return value UNRESOLVED.
void sub_09f27d0(void* pSource, uint16_t index, Unk_AnimJointXform* pOut);

// 0x60-byte filter state cleared by sub_09e7720 / sub_09e7740 and advanced by sub_09e7760
// (callers in game code: Player::Player 0x49ce70, 0x8672c0).  Roles [I] from 0x9e7760: the last
// two inputs, then two filtered values and their rates (critically damped smoothing).
struct Unk_9e7760_State
{
    Unk_Vec4 m_00;   // +0x00 [V] last input A
    Unk_Vec4 m_10;   // +0x10 [V] last input B
    Unk_Vec4 m_20;   // +0x20 [V] smoothed rate of A
    Unk_Vec4 m_30;   // +0x30 [V] smoothed rate of B
    Unk_Vec4 m_40;   // +0x40 [V] spring velocity of m_20
    Unk_Vec4 m_50;   // +0x50 [V] spring velocity of m_30
};
struct Unk_9e7760_Out
{
    Unk_Vec4 m_00;   // +0x00 [V] input A
    Unk_Vec4 m_10;   // +0x10 [V] state m_10
    Unk_Vec4 m_20;   // +0x20 [V] state m_20
    Unk_Vec4 m_30;   // +0x30 [V] state m_30
    Unk_Vec4 m_40;   // +0x40 [V] input C
};
void sub_09e7720(Unk_9e7760_State* pState);   // 0x9e7720 clear
void sub_09e7740(Unk_9e7760_State* pState);   // 0x9e7740 clear (identical body)
void sub_09e7760(Unk_9e7760_State* pState, const Unk_Vec4* pA, const Unk_Vec4* pB,
                 const Unk_Vec4* pC, Unk_9e7760_Out* pOut, float dt);   // 0x9e7760

// Records initialised by sub_09ea340 (caller 0x6f1cc0) and sub_09ed470 (caller 0x6f2820).
// Only the touched offsets; roles UNRESOLVED.  0xeb87513f is the channel id the align-channel
// readers use (tu_0788.cpp).
struct Unk_9ea340_Params
{
    uint32_t m_00;        // +0x00 [V] 0
    uint32_t pad_04;
    uint64_t m_08;        // +0x08 [V] 0
    uint32_t m_channel;   // +0x10 [V] 0xeb87513f
    uint8_t  m_14;        // +0x14 [V] 0
    uint8_t  pad_15[3];
    float    m_18[8];     // +0x18 [V] constants 0.15 .. 0.8
};
struct Unk_9ed470_Params
{
    uint64_t m_00;        // +0x00 [V] 0
    uint16_t m_08;        // +0x08 [V] 0
    uint8_t  pad_0a[6];
    float    m_10[4];     // +0x10 [V] 0
    uint64_t m_20;        // +0x20 [V] 0
    float    m_28;        // +0x28 [V] 1.0
    uint32_t m_channel;   // +0x2c [V] 0xeb87513f
    uint8_t  m_30;        // +0x30 [V] 0
    uint8_t  pad_31[7];
    float    m_38[4];     // +0x38 [V] 0 (16-byte store at an 8-aligned offset)
};
void sub_09ea340(Unk_9ea340_Params* p);   // 0x9ea340 defaults
void sub_09ed470(Unk_9ed470_Params* p);   // 0x9ed470 defaults

// 16-byte joint weight produced by ConvertJointWeights from a DC list of 12-byte entries
// (DC module 0x3be1d0f0).  Field names [N] from 'newWeight.m_jointIndex != -1' and
// 'settings->m_count <= maxNumWeights'.
struct Unk_DcJointWeight
{
    uint32_t m_jointName;   // +0x00 [V] looked up in the skeleton's joint table
    uint32_t m_04;          // +0x04 [V] copied to +0x08
    uint32_t m_08;          // +0x08 [V] copied to +0x0c
};
struct Unk_DcJointWeightSettings
{
    uint32_t           m_00;        // +0x00 [V] returned through the third argument
    uint32_t           m_count;     // +0x04 [N]
    Unk_DcJointWeight* m_pWeights;  // +0x08 [V]
};
struct Unk_JointWeight
{
    uint32_t m_jointName;   // +0x00 [V]
    int16_t  m_jointIndex;  // +0x04 [N]
    uint16_t pad_06;
    uint32_t m_08;          // +0x08 [V]
    uint32_t m_0c;          // +0x0c [V]
};
void ConvertJointWeights(uint32_t settingsId, uint32_t skelId, uint32_t* pOut00,
                         Unk_JointWeight* pWeights, uint32_t* pCount,
                         int32_t maxNumWeights);   // 0x9ed2f0 [N]

// nd-anim-util.cpp (TU 1095), not reconstructed.  Appended by o55-gctl-1 (traversal controller).
// Locator of an animation's channel (channelId, e.g. 0xeb87513f / 0xcb6a9241) at a phase, placed
// relative to apRef [I].  Return value unused by the callers (bool [I]).  [V abi]
bool sub_09dc800(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, const Locator* pApRef, uint32_t channelId,
                 Locator* pOut, bool b, float phase);   // 0x9dc800
bool sub_09dcbd0(void* pAnimControl, uint32_t animId, const Locator* pApRef, Locator* pOut, bool b,
                 float phase);                          // 0x9dcbd0 (channel 0xeb87513f, skeleton of the anim control)
// anim-util.cpp (TU 1100, not reconstructed) [N ComputePhaseToMatchDistance]: phase of pAnim's
// align channel at which it has travelled `distance`.  Reads rdi, esi, xmm0..xmm3 [V abi].
// Declared by o55-gbeh-2; roles of a1, f1..f3 UNRESOLVED.
float ComputePhaseToMatchDistance(const Unk_9f99e0_Entry* pAnim, uint32_t a1, float distance, float f1,
                                  float f2, float f3);   // 0x9e4600
// anim-control.cpp (TU 1114) 0x9fade0: the anim control's layer of kind 2 (state layer) with id
// 0x7339d08c, or NULL.  TU 1069 0x9b6a30: forwards the instance's +0x10c, +0x108, +0x110 to
// sub_09d7100 (role UNRESOLVED).  Appended by o55-gbeh-1 for behavior-throw-grenade.cpp.
void*               sub_09fade0(void* pAnimControl);              // 0x9fade0 (Unk_AnimStateLayer*; void* as the private copies in nd-game-object.cpp, nd-script-funcs.cpp)
void*               sub_09b6a30(const Unk_AnimStateInstance* p) __asm__("_ZNK21Unk_AnimStateInstance11sub_09b6a30Ev");  // 0x9b6a30

// ---------------------------------------------------------------------------
// anim-util.cpp (TU 1100), appended by o55-ndanim-9.
// ---------------------------------------------------------------------------
// nd-anim-util.cpp (TU 1095): clip +0x28 * clip +0x2c of the anim, -1.0 [V 0x11580bc] when
// the anim or its clip is NULL (duration [I], as ss-animate.cpp reads it).
float sub_09dc500(const Unk_9f99e0_Entry* pAnim);   // 0x9dc500
// TU 1069 (not reconstructed): forwards to pInst's snapshot Evaluate (flip bit and the instance
// phase added) [V 0x9b6a50].  pResults: 0x30-byte results read as Unk_AnimJointSqt [I].
uint32_t sub_09b6a50(const Unk_AnimStateInstance* pInst, const uint32_t* pIds, uint32_t count,
                     Unk_AnimJointSqt* pResults, bool b, void* pArg, bool b1d)
    __asm__("_ZN21Unk_AnimStateInstance11sub_09b6a50EPKjjP18Unk_AnimEvalResultbPvb");

// 0x20-byte record refreshed by sub_09f9790 (anim-control.cpp, TU 1114), with its inline
// constructor and Set [V 0x9e54ef..0x9e5532].  Same layout as the file-local Unk_AnimTrack of
// t1ps4/game/player/player-face.cpp (proposal: that file should use this declaration).
struct Unk_AnimTrack
{
    Unk_AnimTrack()
    {
        c = 0;
        memset(&a, 0, 8);   // a and b in one store [V 0x49af3a]
        Clear();
    }
    // The ids are read as two qwords and stored as four dwords [V 0x49b61a..0x49b634].
    Unk_AnimTrack& operator=(const Unk_AnimTrack& other)
    {
        uint64_t ab, cd;
        memcpy(&ab, &other.a, 8);
        a = (uint32_t)ab;
        b = (uint32_t)(ab >> 32);
        memcpy(&cd, &other.c, 8);
        c = (uint32_t)cd;
        d = (uint32_t)(cd >> 32);
        memcpy(&m_10, &other.m_10, 16);   // one 16-byte block [V 0x49b638 0x52178f]
        return *this;
    }
    void Clear();                                    // 0x9bb010 (TU 1072) zeroes 32 bytes

    void Set(uint32_t id)
    {
        if (a != id) {
            Clear();
            if (a != id) {
                c = 0;
                a = id;
                b = id;
            }
            d = id;
        }
    }

    uint32_t a;          // +0x00 [V]
    uint32_t b;          // +0x04 [V]
    uint32_t c;          // +0x08 [V]
    uint32_t d;          // +0x0c [V]
    void*    m_10;       // +0x10 [V] returned by sub_09e54d0 [I pointer]
    uint64_t m_18;       // +0x18
};
Unk_AnimTrack sub_09f9790(void* pAnimControl, const Unk_AnimTrack& cur);   // 0x9f9790 (TU 1114)
// TU 1072 (tu_1072.cpp, o55-ndanim-18): m_18 holds an Unk_CacheStamp (read as one qword).
// sub_09bb020: stamp current and (pp NULL, or c equal to the first word of *pp, 0 for NULL).
bool sub_09bb020(const Unk_AnimTrack* p, const uint32_t* const* pp);   // 0x9bb020 [V 0x9f97c4: pp = anim control +0x48]
void sub_09bb070(Unk_AnimTrack* p, uint32_t d, void* p10);           // 0x9bb070 set d, m_10 and the stamp

// Locator sample with a flag, blended by Unk_14eb130 (0x30 bytes).  The inline default
// constructor [V 0x9e5860, 0x9e4437]: position 0, identity rotation, flag false.
struct Unk_AnimLocatorSample
{
    Locator m_loc;   // +0x00 [V]
    bool    m_20;    // +0x20 [V] when set in the first blend operand, the second is taken as is

    Unk_AnimLocatorSample()
        : m_loc(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f)), m_20(false) {}
};

// Two blender classes of this TU with the same slot shape: +0x10 default value, +0x18 sample an
// instance, +0x20 blend two values with three weights.  No RTTI; a common (template) base is
// INFERRED and not modelled.
// vt_14eb130 (5 slots from 0x14eb140): value Unk_AnimLocatorSample.  Only a vptr [V 0x9e42f7].
class Unk_14eb130
{
public:
    virtual ~Unk_14eb130();                                                            // 0x9e45f0 / D0 0x9e5850
    virtual Unk_AnimLocatorSample vf_10() const;                                       // 0x9e5860
    virtual bool vf_18(const Unk_AnimStateInstance* pInst, Unk_AnimLocatorSample* pOut) const;   // 0x9e5880 (not reconstructed)
    virtual Unk_AnimLocatorSample vf_20(const Unk_AnimLocatorSample& a, const Unk_AnimLocatorSample& b,
                                        float f0, float f1, float f2) const;          // 0x9e5d90
};
// vt_14eb0f8 (5 slots from 0x14eb108): value Locator, sampled from channel m_channelId.
class Unk_14eb0f8
{
public:
    Unk_14eb0f8(uint32_t channelId, const Locator& loc);                               // 0x9e5630
    virtual ~Unk_14eb0f8();                                                            // 0x9e5830 / D0 0x9e5840
    virtual Locator vf_10() const;                                                     // 0x9e5660 m_loc
    virtual bool    vf_18(const Unk_AnimStateInstance* pInst, Locator* pOut) const;   // 0x9e5680
    virtual Locator vf_20(const Locator& a, const Locator& b, float f0, float f1, float f2) const;   // 0x9e5770

    uint32_t m_channelId;   // +0x08 [V]
    uint32_t pad_0c;
    Locator  m_loc;         // +0x10 [V]
};

Unk_AnimLocatorSample sub_09e4350(const Unk_14eb130* pBlender, const Unk_AnimStateLayer* pLayer,
                                  const Unk_AnimLocatorSample& init);                   // 0x9e4350
void          sub_09e42e0(const void* pAnimControl, uint32_t layerId, Locator* pOut);  // 0x9e42e0
float         sub_09e4ad0(const Unk_9f99e0_Entry* pAnim, float phase0, float phase1);  // 0x9e4ad0
void          sub_09e5300(Unk_AnimDataSub28* pJointCache, uint32_t index, const Unk_Vec4* pRot);   // 0x9e5300
bool          sub_09e53c0(Unk_AnimStateInstance* pInst, Unk_AnimStateLayer* pLayer, void* pCtx);  // 0x9e53c0
void          sub_09e5450(Unk_AnimStateLayer* pLayer);                                  // 0x9e5450
float         sub_09e5460();                                                            // 0x9e5460 0.0f
bool          sub_09e5470(const Unk_AnimStateLayer* pLayer, const Unk_AnimOverlays* pOverlays);   // 0x9e5470
void*         sub_09e54d0(void* pAnimControl, uint32_t key);                            // 0x9e54d0
Unk_AnimTrack sub_09e5560(void* pAnimControl, uint32_t key, Unk_AnimTrack* pTrack,
                          const Unk_AnimTreeKeyRecord** ppRec);                         // 0x9e5560

// ---------------------------------------------------------------------------
// anim-mgr.cpp (TU 1116), appended by o55-ndanim-9.  The animation manager: one global
// instance g_172ad80 (GameInitInternal calls sub_09feb80, GameCloseInternal sub_09febf0) owning
// the pool of 0x300 Unk_AnimData slots and sixteen 4096-bit slot bitmaps.  Bitmap roles [I] from
// the setters below; kNumBuckets [N] ('newBucket < kNumBuckets', value 8 [V 0x9ff723]).
// Unk_AnimMgrBits / Unk_AnimSlotMask / sub_09ffcc0 moved here from
// gamelib/gameplay/nd-game-object-collector.cpp (same declarations).
// ---------------------------------------------------------------------------
enum { kNumBuckets = 8 };

// nd-anim-plugins.cpp (TU 1094), stored at Unk_AnimMgr +0x2a50 by sub_09feb80.  Argument types
// UNRESOLVED (five integer registers read, the third dereferenced).
void NdCustomAnimPlugin_ProcessCommand(void* a, void* b, void* c, uint32_t d, void* e);   // 0x9db900 [N]
typedef void (*Unk_AnimMgrCmdFn)(void* a, void* b, void* c, uint32_t d, void* e);

// 0x10-byte entry of the array at Unk_AnimMgr +0x2008 (32 x 5 entries), cleared by the
// constructor [V 0x9feae0]; role UNRESOLVED.
struct Unk_AnimMgrEntry
{
    uint64_t m_00;   // +0x00 [V] 0
    uint32_t m_08;   // +0x08 [V] 0
    uint32_t pad_0c;
};

struct Unk_AnimMgr
{
    // m_bits[k][w] bit b: slot w * 64 + b.  [V]
    //   0, 1   read by the shape queries (bits1 & ~bits0) [I allocated / ...]
    //   2      set by sub_09ff1a0 (free), skipped by sub_09ffcc0 [I free]
    //   3      m_160 non-NULL (flag 0x400)          sub_09ff3b0
    //   4      set by sub_09ff4a0, read by the shape queries (excluded)
    //   5      flag 0x200                           sub_09ff2d0
    //   6      sub_09ff540
    //   7      m_98 non-NULL (flag 0x800)           sub_0a03260
    //   8..15  bucket (kNumBuckets)                 ChangeBucket / sub_09ff7f0
    uint64_t         m_bits[16][64];   // +0x0000
    Unk_AnimData*    m_pSlots;         // +0x2000 [V] 0x300 slots of 0x200 bytes
    Unk_AnimMgrEntry m_2008[32][5];    // +0x2008 [V] stride 0x50 / 0x10 (0xa01af3)
    uint32_t         m_2a08[5];        // +0x2a08 [V] entries used per column (third argument of sub_0a03100)
    int32_t          m_2a1c;           // +0x2a1c [V] -1 on construction; sub_0a01aa0
    void*            m_2a20;           // +0x2a20 [V] sub_0a03160
    uint64_t         pad_2a28;
    Unk_SpinLock     m_lock;           // +0x2a30 [V] taken by the slot setters
    Unk_AnimMgrCmdFn m_pCmdFn;         // +0x2a50 [V] NdCustomAnimPlugin_ProcessCommand by default
};
// The instance is g_172ad80 (.bss).  Not declared here yet: nd-game-object.cpp and
// nd-game-object-collector.cpp still declare it locally as U8[] (proposal: switch them to
// `extern Unk_AnimMgr g_172ad80;` here).

// View of the first bitmaps as the shape queries read them (nd-game-object-collector.cpp).
struct Unk_AnimMgrBits
{
    uint64_t m_bits0[64];     // +0x000 [V]
    uint64_t m_bits1[64];     // +0x200 [V]
    uint8_t  pad_400[0x400];
    uint64_t m_bits2[64];     // +0x800 [V]
};

// Bit array of anim slots handed to the iterator.  INFERRED: a corelib bit array whose
// constructor clears it; the queries select (bits1 & ~bits0) & ~bits2.
// 128-byte aligned on the stack in both users (and rsp,-0x80 [V 0x7d87d4, 0x9ef3fe]).
struct alignas(128) Unk_AnimSlotMask
{
    uint64_t m_words[64];
    Unk_AnimSlotMask()
    {
        for (int i = 0; i < 64; i++)
            m_words[i] = 0;
    }
    void SetQuerySlots(const Unk_AnimMgrBits* pBits)
    {
        for (int i = 0; i < 64; i++)
            m_words[i] = ~pBits->m_bits0[i] & pBits->m_bits1[i];
        for (int i = 0; i < 64; i++)
            m_words[i] = ~pBits->m_bits2[i] & m_words[i];
    }
};

typedef void (*Unk_AnimDataFn)(Unk_AnimData* pAnim, void* pData);

void     sub_09fe880(int32_t kind, Unk_AnimData* pAnim);                           // 0x9fe880 (not reconstructed)
void     sub_09feab0(Unk_AnimMgr* pMgr);                                           // 0x9feab0 construct
void     sub_09feb60(Unk_AnimMgr* pMgr);                                           // 0x9feb60 clear m_2a08
void     sub_09feb80(Unk_AnimMgr* pMgr);                                           // 0x9feb80 allocate the slots
void     sub_09febf0(Unk_AnimMgr* pMgr);                                           // 0x9febf0 empty
void     sub_09fec00(Unk_AnimMgr* pMgr, Unk_AnimMgrCmdFn fn);                      // 0x9fec00
void     sub_09ff1a0(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim);                      // 0x9ff1a0 free a slot
void     sub_09ff2d0(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, bool set);            // 0x9ff2d0
void     sub_09ff3b0(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, void* p);             // 0x9ff3b0
void     sub_09ff4a0(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim);                      // 0x9ff4a0
void     sub_09ff540(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, bool set);            // 0x9ff540
void     ChangeBucket(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, uint32_t newBucket); // 0x9ff710 [N]
uint32_t sub_09ff7f0(const Unk_AnimMgr* pMgr, const Unk_AnimData* pAnim);          // 0x9ff7f0 bucket, kNumBuckets if none
void     sub_09ffcc0(Unk_AnimMgr* pMgr, const Unk_AnimSlotMask* pMask, Unk_AnimDataFn fn, void* pData);   // 0x9ffcc0
void     sub_0a00390(Unk_AnimData* pAnim);                                         // 0xa00390
void     sub_0a01aa0(Unk_AnimMgr* pMgr, int32_t v);                                // 0xa01aa0
void     sub_0a01ab0(Unk_AnimMgr* pMgr, uint32_t a, uint32_t column);              // 0xa01ab0 (not reconstructed)
void     sub_0a03100(Unk_AnimMgr* pMgr, uint32_t a, uint32_t column);              // 0xa03100
void     sub_0a03160(Unk_AnimMgr* pMgr, void* p);                                  // 0xa03160
void     sub_0a03260(Unk_AnimMgr* pMgr, Unk_AnimData* pAnim, const void* p);       // 0xa03260

// Appended by o55-gaip-1 for t1ps4 ai/ai-process.cpp (TU 93).  [V abi]
// The Unk_AnimMgr instance, declared as the other users declare it (U8[]; cast at the call).
extern uint8_t g_172ad80[];
// anim-control.cpp (TU 1114), not reconstructed: out-of-line member addresses.
void* sub_09f9640(void* pAnimControl);   // 0x9f9640 returns pAnimControl + 0x58 [V]
void* sub_09f9660(void* pAnimControl);   // 0x9f9660 returns pAnimControl + 0x278 [V] (an Unk_AnimTreeTable: RelookupMaps is called on it)
void  sub_09fb6a0(void* pAnimControl);   // 0x9fb6a0 walks the 0x20-byte entries at +0x28 (count +0x20) [V]; role UNRESOLVED
// anim-table.cpp (TU 1091): re-resolves the table at the +0x58 block of an anim control
// (LookupPointerOrDefault of +0x200 into +0x208, ...). [V 0x9d84e0]; role [I]
void  sub_09d84e0(void* pAnimTable);     // 0x9d84e0
// TU 1065 (no path): log in an anim actor (DC symbol of type 0x1c0746f3); false on failure.
// [V 0x8b835; N 'actorLoggedin' / 'Anim actor failed to login' in ai-process.cpp]
bool  sub_09b49e0(void* pActor);         // 0x9b49e0

// ---------------------------------------------------------------------------
// nd-anim-util.cpp (TU 1095), appended by o55-ndanim-11.  Also declared above: sub_09dc490,
// sub_09dc4c0, sub_09dc500, sub_09dc800, sub_09dcbd0, sub_09de540; sub_09dc710 in
// unk/gamelib-script.h (same prototype here).
// ---------------------------------------------------------------------------
// Channel ids of an animation (Unk_9f99e0_Entry +0x30).  [V 0x9df9c7]
struct Unk_AnimChannelList
{
    uint32_t        m_count;   // +0x00 [V]
    uint32_t        pad_04;
    const uint32_t* m_pIds;    // +0x08 [V]
};
// Sorted table searched by sub_09dbfd0 (callers in anim-table.cpp 0x9d8120..0x9d84c0).  [V]
struct Unk_AnimSortedEntry
{
    uint32_t m_key;   // +0x00 [V] ascending
    uint32_t m_04;    // +0x04 UNRESOLVED (stride 8)
};
struct Unk_AnimSortedTable
{
    const Unk_AnimSortedEntry* m_pEntries;   // +0x00 [V]
    int32_t                    m_count;      // +0x08 [V] signed (jle)
};
// anim-control.cpp (TU 1114): pAnimControl + 0x58 (same body as sub_09f9640); its +0x214 is the
// skeleton id.  [V 0x9f9650]
void* sub_09f9650(void* pAnimControl);   // 0x9f9650

float    sub_09dbeb0(uint32_t type, float t);                                            // 0x9dbeb0 blend curve, clamped
const Unk_AnimSortedEntry* sub_09dbfd0(const Unk_AnimSortedTable* pTable, uint32_t key); // 0x9dbfd0
uint32_t sub_09dc050(uint32_t a, uint32_t b);                                            // 0x9dc050
float    sub_09dc0a0(const Unk_9f99e0_Clip* pClip, float phase);                         // 0x9dc0a0 frame at a phase
float    sub_09dc0e0(const Unk_9f99e0_Clip* pClip, float frame);                         // 0x9dc0e0 phase at a frame, clamped
void     sub_09dc3c0();                                                                  // 0x9dc3c0 decay the time offset
float    sub_09dc4a0();                                                                  // 0x9dc4a0
void     sub_09dc4f0(void* pClock);                                                      // 0x9dc4f0 set g_1524d10 +0xb8
float    sub_09dc530(const Unk_9f99e0_Clip* pClip, float frame);                         // 0x9dc530
float    sub_09dc570(const Unk_9f99e0_Clip* pClip, float t);                             // 0x9dc570
bool     sub_09dc5a0(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, uint32_t channelId,
                     Unk_AnimJointSqt* pOut, bool b20, bool b21, uint64_t f18, float phase);   // 0x9dc5a0
bool     sub_09dc5f0(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, uint32_t channelId, Locator* pOut,
                     bool b20, bool b21, uint64_t f18, float phase);                     // 0x9dc5f0
bool     sub_09dc650(void* pAnimControl, uint32_t animId, uint32_t channelId, Unk_AnimJointSqt* pOut,
                     bool b20, bool b21, uint64_t f18, float phase);                     // 0x9dc650
bool     sub_09dc710(void* pAnimControl, uint32_t animId, uint32_t channelId, void* pOut, uint64_t a5,
                     uint64_t a6, uint64_t a7, float phase);                             // 0x9dc710 (pOut: Locator)
bool     sub_09dcb60(void* pAnimControl, uint32_t animId, const Locator* pApRef, uint32_t channelId,
                     Locator* pOut, bool b, float phase);                                // 0x9dcb60
bool     sub_09dcc40(void* pAnimControl, uint32_t animId, const Locator* pApRef, Locator* pOut, bool b);   // 0x9dcc40 phase 0
bool     sub_09dccb0(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, const Locator* pFrom, Locator* pOut,
                     uint32_t channelId, bool b, float phase);                           // 0x9dccb0
bool     sub_09dce40(uint32_t skelId, const Unk_9f99e0_Entry* pAnim, const Locator* pFrom, Locator* pOut, bool b,
                     float phase);                                                       // 0x9dce40 (align channel)
// joint-cache (TU 1113): entry +4 of hierarchy entry `joint` (parent index [I]), -1 when out of range.  [V 0x9f6e20]
int32_t  sub_09f6e20(const Unk_AnimDataSub28* self, int32_t joint);                      // 0x9f6e20
void     sub_09dd2d0(const Unk_AnimDataSub28* pJoints, Unk_AnimJointSqt* pOut, int32_t joint, const Locator* pWorld,
                     const Locator* pRoot);                                              // 0x9dd2d0 world -> parent space
int16_t  sub_09de570(const void* pTable, uint32_t count, const char* name);              // 0x9de570 joint index by name
bool     sub_09df9b0(const Unk_9f99e0_Entry* pAnim, uint32_t channelId);                 // 0x9df9b0 has the channel
void     sub_09dfa00(void* pAnimControl, uint32_t animId, const Locator* pApRef, bool b, uint64_t a5,
                     uint64_t a6, uint64_t a7, uint32_t count);                          // 0x9dfa00 (no callers)

// Two more blender classes with the slot shape of Unk_14eb130 / Unk_14eb0f8 above.
// vt_14eb030 (5 slots from 0x14eb040): float weight, 1 for instances whose snapshot flags share
// a bit with m_mask; lerped by the weight m_mode selects.  0x18 bytes [V 0x9df4d8].
class Unk_14eb030
{
public:
    Unk_14eb030(uint64_t mask, uint32_t mode) : m_mask(mask), m_mode(mode) {}
    virtual ~Unk_14eb030();                                                           // 0x9df510 / D0 0x9dfd60
    virtual float vf_10() const;                                                      // 0x9dfd70
    virtual bool  vf_18(const Unk_AnimStateInstance* pInst, float* pOut) const;       // 0x9dfd80
    virtual float vf_20(const float& a, const float& b, float f0, float f1, float f2) const;   // 0x9dfdb0

    uint64_t m_mask;   // +0x08 [V]
    uint32_t m_mode;   // +0x10 [V] 0, 1, 2 select f0, f1, f2
};
// t1ps4 leg-modifier.cpp object (TU 241): the state-layer walk instantiated for Unk_14eb030
// (same shape as sub_09e4350).  Return float [I] (xmm0 of the last vf_20).
float sub_02045d0(const Unk_14eb030* pBlender, const Unk_AnimStateLayer* pLayer, float init);   // 0x2045d0
float sub_09df4d0(const Unk_AnimStateLayer* pLayer, uint64_t mask, uint32_t mode);   // 0x9df4d0

// vt_14eb068 (5 slots from 0x14eb078): value = joint transform + result word of sub_09b6a50.
// Copies are member-wise (0x34 bytes) [V 0x9dfe00, 0x9dfea7].  Constructor not seen (UNRESOLVED).
struct Unk_14eb068_Value
{
    Unk_AnimJointSqt m_sqt;   // +0x00 [V]
    uint32_t         m_30;    // +0x30 [V] 0 = no sample
};
class Unk_14eb068
{
public:
    virtual ~Unk_14eb068();                                                           // 0x9df9a0 / D0 0x9dfdf0
    virtual Unk_14eb068_Value vf_10() const;                                          // 0x9dfe00 (m_sqt, 0)
    virtual bool vf_18(const Unk_AnimStateInstance* pInst, Unk_14eb068_Value* pOut);  // 0x9dfe30
    virtual Unk_14eb068_Value vf_20(const Unk_14eb068_Value& a, const Unk_14eb068_Value& b,
                                    float f0, float f1, float f2) const;              // 0x9dfea0

    uint32_t         m_08;          // +0x08 [V] or of the sample results
    uint32_t         m_channelId;   // +0x0c [V] passed as a 1-entry id list
    Unk_AnimJointSqt m_sqt;         // +0x10 [V] default value
    bool             m_40;          // +0x40 [V] passed to sub_09b6a50
    bool             m_41;          // +0x41 [V] weight f2 when set, else f1
    bool             m_42;          // +0x42 [V] blend towards m_sqt when b is empty
};

// ---------------------------------------------------------------------------
// Appended by o55-gply-1 for t1ps4/game/player/calc-start-phase.cpp (TU 499).
// Channel data returned by sub_09f2960 (declared below by o55-gagt-2 as const void*; NULL
// also when the entry itself is NULL [V 0x9f2962]).  First member only.
struct Unk_AnimChannel
{
    uint16_t m_numSamples;   // +0x00 [N 'pChanLeft->m_numSamples == pChanRight->m_numSamples'] [V 0x4d0a57]
};
// TU 1093 (not reconstructed): the node if it is-a the type record g_1725500 (same shape as
// sub_09c9b40), else NULL.  Same prototype as the declaration in nd-game-object.cpp.  [V 0x9d96f0]
void* sub_09d96f0(void* p);   // 0x9d96f0
// Members of the node returned by sub_09d96f0 that calc-start-phase.cpp reads.  Type UNRESOLVED.
struct Unk_9d96f0_Node
{
    uint8_t           pad_00[0x38];
    Unk_9f99e0_Entry* m_pAnim;   // +0x38 [V 0x4d1757] animation of the node, may be NULL
};

// Appended by o55-gagt-2 for t1ps4 ai/agent/npc-action-pack-util.cpp (TU 108).
// TU 1107 (ndlib/anim, unsorted): data of channel `channelId` of an animation, NULL when the
// animation has no such channel (linear search of m_pChannels; data array at +0x10 of the list).
// [V 0x9f2960]
const void* sub_09f2960(const Unk_9f99e0_Entry* pAnim, uint32_t channelId);

// Appended by o55-gply-1 for t1ps4/game/player/bow-aim-control.cpp (TU 527).
// anim-control.cpp (TU 1114): (+0x40)->+0x10 of the anim control, or NULL.  Only the members
// bow-aim-control.cpp reads.  [V 0x9fa7b0]
struct Unk_9fa7b0_Data
{
    uint8_t pad_00[0xdc];
    float   m_dc;   // +0xdc [V 0x51cec4] (1 - m_dc) scales the bow charge
    uint8_t pad_e0[4];
    float   m_e4;   // +0xe4 [V 0x51c984] bow charge 0..1 [I]
    // Members below appended by o55-gply-10 (player-weapon-gets.cpp, TU 506).
    uint8_t pad_e8[0x18];
    float   m_100;  // +0x100 [V 0x4df636] eased towards a target by 0x4df490
    uint8_t pad_104[4];
    bool    m_108;  // +0x108 [V 0x4df1f5]
    bool    m_109;  // +0x109 [V 0x4df245] set by 0x4df380 (read with m_108 as one U16 there)
    bool    m_10a;  // +0x10a [V 0x4e0507]
    uint8_t pad_10b;
    float   m_10c;  // +0x10c [V 0x4df19f]
    float   m_110;  // +0x110 [V 0x4df1cf]
};
Unk_9fa7b0_Data* sub_09fa7b0(void* pAnimControl);   // 0x9fa7b0
// anim-control.cpp (TU 1114): creates layer layerId (kind 2 [I]) with priority 0xf [I].  [V 0x51cce6]
AnimLayer* sub_09f9460(void* pAnimControl, uint32_t layerId, uint32_t kind, uint32_t a4);   // 0x9f9460
// TU 1078 (AnimLayer): fade out over `time` (sub_09f5120(layer, mode, 0, time)) and set m_3d;
// clear m_3d.  [V 0x9c6e90, 0x9c6ed0]
void sub_09c6e90(AnimLayer* pLayer, float time, uint8_t mode);   // 0x9c6e90
void sub_09c6ed0(AnimLayer* pLayer);                             // 0x9c6ed0
// TU 1111: m_fade = m_2c = clamp(f, 0, 1); m_30 = m_34 = 0.  [V 0x9f5190]
void sub_09f5190(AnimLayer* pLayer, float f);                    // 0x9f5190

// joint-chain.cpp (TU 1133, not reconstructed) 0xa180d0: chain update after the solve; the
// bool is tested once (0xa18242).  Roles [I].  Appended by o55-gply-3 (character-hand-ik.cpp).
void sub_0a180d0(Unk_JointChain* pChain, bool flag);

// anim-control.cpp (TU 1114, not reconstructed).  Appended by o55-gply-5 (player-flame.cpp).
// 0x9f9540: creates layer layerId; edx is passed through untouched (blend mode [I]: 2 for the
// 'pAddLayer', 1 for the 'pPartLayer' of player-flame.cpp), ecx a priority [I].  [V abi]
AnimLayer* sub_09f9540(void* pAnimControl, uint32_t layerId, uint32_t blendMode, uint32_t priority);   // 0x9f9540
// 0x9fb640: fades layer layerId out (sub_09c6e90(layer, time, mode)) when it exists and is active;
// true when it did.  [V 0x9fb640]
bool sub_09fb640(void* pAnimControl, uint32_t layerId, uint8_t mode, float time);   // 0x9fb640
// anim-simple-layer.cpp (TU 1096): play anim pAnim on a simple layer with pParams; false when
// it could not.  Same prototype as the definition (local declaration there).  Appended by
// o55-gply-5 (character-wall-touch-hand-ik.cpp).
bool sub_09e10a0(Unk_AnimSimpleLayer* self, Unk_9f99e0_Entry* pAnim, const Unk_AnimSimplePlayParams* pParams);   // 0x9e10a0

// Appended by o55-gmel-1 for net-character-melee-control.cpp (TU 596).  [V abi]
// anim-control.cpp (TU 1114): record of the anim control; +0x04 U32 read (non-zero test) [V 0x5fb583].
void* sub_09fa7a0(void* pAnimControl);                     // 0x9fa7a0
// TU 1099: second float of an anim state instance, compared with sub_09e2e50's phase [V 0x5fb729].
float sub_09e2e70(const Unk_AnimStateInstance* pInst);     // 0x9e2e70
// TU 1099 (not reconstructed), appended by o55-ndanim-18 for tu_1069.cpp: builds the 0x30-byte
// transition context of an instance (cleared [V 0x9e3b10..0x9e3b21], m_00 = p, m_pTable = +0x130,
// m_pOverlay = +0x178, then phase and blend values from +0x158/+0x114/+0x118/+0x148 at +0x18..+0x24
// and byte +0x2e = 1).  Only the prefix shared with Unk_AnimTransitionContext is named.
struct Unk_AnimInstanceTransitionContext
{
    Unk_AnimTransitionContext m_base;      // +0x00 [V] passed to AnimTransitionActive (0x9b6d0f)
    uint8_t                   pad_18[0x18];
};
Unk_AnimInstanceTransitionContext sub_09e3b00(const Unk_AnimStateInstance* pInst, void* p);   // 0x9e3b00 (sret)

// Appended by o55-gmenu-1 for t1ps4 menu/menutreasurescene.cpp (TU 375).  [V abi]
// anim-mgr.cpp (TU 1116): AllocateAnimData [N curated] (called with (g_172ad80, 1, NULL) there).
Unk_AnimData* AllocateAnimData(Unk_AnimMgr* pMgr, uint32_t a, void* p);   // 0x9fec10
// anim-control.cpp (TU 1114), not reconstructed: the 0x290-byte anim control kept at
// Unk_AnimData +0x10 (operator new(0x290) then sub_09f85d0 [V 0x2fd205]).  Roles [I].
void sub_09f85d0(void* pAnimControl);                                         // 0x9f85d0 constructor
uint32_t sub_09f8630(void* pAnimControl, Unk_AnimData* pAnim, const Unk_AnimSkelInfo* pSkel,
                 uint32_t a, uint32_t b);                                     // 0x9f8630 init (result unused here; returns 0 [V 0x9f873d], o55-ndanim-19: was void)
void sub_09f8ad0(void* pAnimControl, uint32_t n);                             // 0x9f8ad0

// TU 1099 (not reconstructed), appended by o55-gply-8: &instance->m_snapshot (+0x90) and
// instance->m_168->+0x08 (a record whose +0x18 U32 is read by TU 543).  [V 0x9e2cf0, 0x9e2d10]
Unk_AnimStateSnapshot* sub_09e2cf0(const Unk_AnimStateInstance* pInst);   // 0x9e2cf0
const void*            sub_09e2d10(const Unk_AnimStateInstance* pInst);   // 0x9e2d10

// anim-control.cpp (TU 1114, not reconstructed), appended by o55-gunk-1 (TU 531): the anim
// control's +0x40 (passed as the third argument of sub_09e39c0).  [V 0x9fa790]  Returned as an
// integer to agree with the local declaration in ss-animate.cpp (stores it as a script U64).
uint64_t sub_09fa790(void* pAnimControl);   // 0x9fa790

// joint-chain.cpp (TU 1133, not reconstructed), appended by o55-glp-2 (TU 827): writes a 4x4
// matrix for chain joint `joint` to *pOut (the inverse of an affine joint matrix computed by
// 0xa19730, [I]).  0x7f1ce0 reads row 3 y.  [V 0xa197e0]
void sub_0a197e0(Unk_JointChainBase* pChain, int joint, Unk_Mat44* pOut);   // 0xa197e0

// ---------------------------------------------------------------------------
// debug-anim-channels.cpp (TU 1077), appended by o55-ndanim-12.
// ---------------------------------------------------------------------------
// nd-anim-util.cpp (TU 1095, not reconstructed): evaluates anim pAnim at `phase` for skeleton
// pSkel under the root transform *pXform, writing one 4x4 joint matrix per joint to pOutMats and
// one scale/rotation/translation record per joint to pOutXforms.  Returns false on failure
// (callers assert 'valid').  Argument roles [I]; p6 / p7 / b8 always NULL / NULL / false in
// TU 1077 (p7 read at 0x9dd913, b8 tested at 0x9dd9a9).  [V 0x9c66b7, 0x9c68aa]
bool sub_09dd7e0(const Unk_Mat44* pXform, const Unk_AnimSkelInfo* pSkel,
                 const Unk_9f99e0_Entry* pAnim, Unk_Mat44* pOutMats,
                 Unk_AnimJointXform* pOutXforms, void* p6, void* p7, bool b8,
                 float phase);   // 0x9dd7e0

// ---------------------------------------------------------------------------
// nd-anim-plugins.cpp (TU 1094), appended by o55-ndanim-12.  ND custom commands of the anim
// command pipeline (NdCustomAnimPlugin_ProcessCommand) and the plugin callbacks they reach.
// Placeholder names; [N] only where an assert names a member.
// ---------------------------------------------------------------------------
struct Unk_RsxSkel;         // unk/ndphys.h
struct Unk_ArtSkel;         // unk/ndphys.h
struct Unk_RetargetEntry;   // unk/ndphys.h
struct Unk_JointParams;     // unk/ndphys.h

// Result of the plugin callbacks: one status word (0 = ok, 0xc00a0003 when a setup is missing
// [V 0x9db2bf]).  Returned through a hidden pointer although it fits a register, and the slot is
// at most 8 bytes [V 0x9db0e8: result at rbp-0x98, parameters at rbp-0x90], so the type is not
// trivially copyable: the user copy constructor reproduces that.  INFERRED layout.
struct Unk_AnimPluginStatus
{
    uint32_t m_status;   // +0x00 [V]

    Unk_AnimPluginStatus() {}
    Unk_AnimPluginStatus(const Unk_AnimPluginStatus& o) : m_status(o.m_status) {}
};

// 128-bit joint mask (bit 63 - (j & 63) of word j >> 6 is joint j).  [V 0x9db180..0x9db19e]
struct Unk_JointValidBits
{
    uint64_t m_w[2];
};

// Shared parameter block of the retarget plugins (0x10 bytes, sub_0c81090(0x10, 0x10)).
// [V 0x9daffa..0x9db036, 0x9db834..0x9db870]
struct Unk_RetargetPluginBlock
{
    float    m_scale;    // +0x00 destination / source root-joint distance (1 when degenerate)
    uint16_t m_04;       // +0x04 Unk_RetargetEntry::field_20
    uint16_t m_06;       // +0x06 source Unk_RsxSkel::field_18
    uint16_t m_08;       // +0x08 destination Unk_RsxSkel::field_18
    uint16_t m_0a;       // +0x0a
    uint16_t m_0c;       // +0x0c
    uint8_t  m_0e;       // +0x0e
    uint8_t  pad_0f;
};

// Anim-pipeline object reached through the command context (+0x00); the same pointer is the
// fourth argument of the plugin registration calls below.  Only the members TU 1094 reads.
struct Unk_AnimPluginRootSub20 { uint8_t pad_00[0xc]; uint16_t m_0c; };              // [V 0x9db9ee]
struct Unk_AnimPluginRootSub30 { uint16_t m_00; uint8_t pad_02[0xe]; uint16_t m_10; };   // [V 0x9db06a, 0x9db077]
struct Unk_AnimPluginRoot
{
    uint8_t                  pad_00[0x20];
    Unk_AnimPluginRootSub20* m_20;   // +0x20 [V 0x9db9e6]
    uint8_t                  pad_28[8];
    Unk_AnimPluginRootSub30* m_30;   // +0x30 [V 0x9db066, 0x9db5c9]
    uint8_t                  pad_38[8];
    uint8_t                  m_40;   // +0x40 [V 0x9db2f3] nonzero: the batch commands are skipped
    uint8_t                  pad_41[7];
    void*                    m_48;   // +0x48 [V 0x9db8d5, 0x9dba41]
    uint8_t*                 m_50;   // +0x50 [V 0x9db9fa] (+0x40 passed on)
};

// Command group context ('pGroupContext' [N assert 0x9dbbf1]).  The location and mask arrays
// hold m_20->m_02 entries per instance.
struct Unk_AnimPluginGroupSub20 { uint8_t pad_00[2]; uint8_t m_02; };   // [V 0x9db30c]
struct Unk_AnimPluginGroupContext
{
    Unk_AnimPluginRoot*       m_00;            // +0x00 [V]
    void**                    m_pLocs;         // +0x08 [V] channel group locations [I]
    Unk_JointValidBits*       m_pValidBits;    // +0x10 [V]
    uint8_t                   pad_18[8];
    Unk_AnimPluginGroupSub20* m_20;            // +0x20 [V]
    uint16_t                  m_28;            // +0x28 [V] nonzero: the batch commands are skipped
    uint8_t                   m_numInstances;  // +0x2a [N]
};

// Parameters of RetargetAnimPluginCallback (retarget.plugin.cpp, TU 1141), 0x60 bytes, built by
// AddRetargetPlugin [V 0x9db039..0x9db0fa].  retarget.plugin.cpp has its own file-local view of
// the same block (same size, other field grouping); field names there are placeholders too.
struct Unk_RetargetPluginParams
{
    struct Counts   // value-initialised as one 16-byte block [V 0x9db039]
    {
        uint32_t m_00;
        uint32_t m_04;
        uint32_t m_08;
        uint32_t m_0c;
    };

    Unk_RetargetPluginBlock* m_pBlock;                // +0x00
    const void*              m_pJointRetargetTable;   // +0x08 [N 'data.m_pJointRetargetTable']
    void*                    m_10;                    // +0x10 Unk_AnimPluginRoot::m_48
    Counts                   m_18;                    // +0x18
    Unk_JointValidBits*      m_pSrcValidBits;         // +0x28 [N 'pSrcValidBits']
    const void*              m_30;                    // +0x30 sub_09bb100(source skeleton)
    const void*              m_38;                    // +0x38 sub_09bb100(destination skeleton)
    const Unk_JointParams*   m_40;                    // +0x40 destination default joints
    float                    m_48;                    // +0x48 Unk_RetargetEntry::field_24
    uint32_t                 pad_4c;
    void*                    m_50;                    // +0x50
    void*                    m_58;                    // +0x58
};
Unk_AnimPluginStatus RetargetAnimPluginCallback(const Unk_RetargetPluginParams* pParams);   // 0xa1e990

// Setup data of AddPostRetargetPlugin ('pSetupData' [N]).  [V 0x9db603..0x9db62c]
struct Unk_PostRetargetSetup
{
    const Unk_RetargetEntry* m_00;   // +0x00 [V] m_pTable / field_20 read
    const Unk_ArtSkel*       m_08;   // +0x08 [V] source
    const Unk_ArtSkel*       m_10;   // +0x10 [V] destination
    void*                    m_18;   // +0x18 [V]
};
void AddPostRetargetPlugin(void* pPipeline, Unk_AnimPluginRoot* pRoot,
                           const Unk_PostRetargetSetup* pSetupData);   // 0x9db5e0 [N] (anim-commands.cpp caller)

// skeleton accessors, TU 1072 (no path).  [V 0x9bb0d0..0x9bb1c0]
uint32_t                  sub_09bb0d0(const Unk_RsxSkel* pSkel, uint32_t index);   // 0x9bb0d0 byte +0xc of the 32-byte record index (< byte +0x12), else 0
uint32_t                  sub_09bb110(const Unk_RsxSkel* pSkel);                   // 0x9bb110 field_18
uint32_t                  sub_09bb120(const Unk_RsxSkel* pSkel, uint32_t index);   // 0x9bb120 byte +2 of the 8-byte record index (< field_16), else 0
const Unk_JointValidBits* sub_09bb1c0(const void* pClip, uint32_t index);          // 0x9bb1c0 tail call to 0xc8e430
// Rest of TU 1072 (tu_1072.cpp, o55-ndanim-18).  [V 0x9bb090..0x9bb1b0]
uint32_t                  sub_09bb0f0(const Unk_RsxSkel* pSkel);                   // 0x9bb0f0 field_16 (no callers; owner type [I])
const void*               sub_09bb0c0(const Unk_RsxSkel* pSkel);                   // 0x9bb0c0 field_30 data, NULL when the offset is 0
uint32_t                  sub_09bb140(const Unk_RsxSkel* pSkel, uint32_t index);   // 0x9bb140 u16 +0x0 of the 32-byte record index, else 0
uint32_t                  sub_09bb160(const Unk_RsxSkel* pSkel, uint32_t index);   // 0x9bb160 u16 +0xa of the 32-byte record index, else 0
uint32_t                  sub_09bb180(const Unk_RsxSkel* pSkel, uint32_t index);   // 0x9bb180 byte +0 of the 8-byte record index, else 0
uint32_t                  sub_09bb1a0(const Unk_9f99e0_Clip* pClip);               // 0x9bb1a0 field_08 (no callers; owner type [I])
uint32_t                  sub_09bb1b0(const Unk_9f99e0_Clip* pClip);               // 0x9bb1b0 field_0c
const Unk_JointValidBits* sub_0c8e430(const void* pClip, uint32_t index);          // 0xc8e430 OrbisAnim (TU 1538, not reconstructed) [I prototype from 0x9bb1c0]

// Generation stamp of cached lookups (TU 1072): valid while equal to the art-group table
// generation g_1724d04 and the skeleton table generation g_1721c04.  8 bytes.  [V 0x9baf60..0x9bb08f]
// t1ps4 TU 788 (tu_0788.cpp) has the same struct file-locally (proposal: use this one).
struct Unk_CacheStamp
{
    uint32_t m_a;   // +0x00 [V] g_1724d04 when taken
    uint32_t m_b;   // +0x04 [V] g_1721c04 when taken
    Unk_CacheStamp();                  // 0x9baf60 clears both
};
bool sub_09baf70(const Unk_CacheStamp* p);   // 0x9baf70 still current
void sub_09baf90(Unk_CacheStamp* p);         // 0x9baf90 take the current generation

// Cached anim lookup of anim-control.cpp's LookupAnimCached (TU 1114; the assert there reads
// 'lookup.CachedValueValid()' [N]).  0x18 bytes [V 0x9f96b6..0x9f9778].
struct Unk_AnimLookupCache
{
    uint32_t       m_id;      // +0x00 [V] name looked up
    uint32_t       pad_04;
    const void*    m_pValue;  // +0x08 [V] result of sub_09d8270 (0x9f96e2)
    Unk_CacheStamp m_stamp;   // +0x10 [V]
};
void sub_09bafb0(Unk_AnimLookupCache* p, uint32_t id);              // 0x9bafb0 constructor
bool sub_09bafc0(const Unk_AnimLookupCache* p);                     // 0x9bafc0 stamp current ('CachedValueValid' [I])
void sub_09baff0(Unk_AnimLookupCache* p, const void* pValue);       // 0x9baff0 store the value and stamp

// Plugin registration / batch functions in TUs 1132..1148 (no paths, not reconstructed); the
// first two arguments after the status are the pipeline and its first word.  Roles UNRESOLVED.
Unk_AnimPluginStatus sub_0a16350(const void* pCmd, void* pRoot48, const Unk_AnimPluginRootSub30* pRoot30);   // 0xa16350
Unk_AnimPluginStatus sub_0a1c010(const void* pParams);                       // 0xa1c010 (0x30-byte block)
Unk_AnimPluginStatus sub_0a1de50(const void* pParams);                       // 0xa1de50 (0x18-byte block)
Unk_AnimPluginStatus sub_0a1e290(void* pPipeline, void* pPipeline0, Unk_AnimPluginRoot* pRoot, const void* pParams);   // 0xa1e290
Unk_AnimPluginStatus sub_0a1e730(void* a, void* c, void* d, uint16_t b, void* e);                                    // 0xa1e730
Unk_AnimPluginStatus sub_0a1ecd0(void* pPipeline, void* pPipeline0, Unk_AnimPluginRoot* pRoot, const void* pParams);   // 0xa1ecd0
Unk_AnimPluginStatus sub_0a205d0(void* pPipeline, void* pPipeline0, Unk_AnimPluginRoot* pRoot, const void* pParams);   // 0xa205d0
Unk_AnimPluginStatus sub_0a22320(void* pPipeline, void* pPipeline0, Unk_AnimPluginRoot* pRoot, const void* pParams);   // 0xa22320
void*                sub_0a1b580();                                      // 0xa1b580 leg-fix setup owner [I]
const void*          sub_0a1b5f0(void* pOwner, uint32_t id);             // 0xa1b5f0 leg-fix setup by id, or NULL
struct Unk_HandFixIkArg;
bool                 sub_0a04600(const Unk_HandFixIkArg* pArg);          // 0xa04600 CheckMagic [N assert text]
Unk_AnimPluginStatus sub_0a04790(const void* pCmd, void* pOutputLoc, void* pRightLoc);   // 0xa04790

// Appended by o55-gply-16 (player-weapon-anim-control.cpp): TU 1078 (AnimLayer), returns m_2c
// [V 0x9c6e50].  nd-simple-object.cpp declares it locally as (void*).
float sub_09c6e50(const AnimLayer* pLayer);   // 0x9c6e50
// anim-control.cpp (TU 1114): creates layer layerId (sub_09f9540(ac, layerId, blendMode,
// priority)) and starts state `state` on it; the new layer or NULL [V 0x9f9fe0].
AnimLayer* sub_09f9fe0(void* pAnimControl, uint32_t layerId, uint32_t state, uint32_t blendMode,
                       uint32_t priority);   // 0x9f9fe0

// ---------------------------------------------------------------------------
// jacobian-ik.cpp (TU 1129), appended by o55-ndanim-14.  Only the members the reconstructed
// functions touch.  Class names are placeholders; SetGoalPosition / SetGoalRotation / Init /
// SetEndEffectorEnabled are [N] assert function names.
// ---------------------------------------------------------------------------

// One IK goal, 0x40 bytes (sixteen in Unk_JacobianIkRequest).  Kinds 3 and 4 are set by
// sub_0a0da30 / sub_0a0da60; their names are UNRESOLVED.
struct Unk_JacobianIkGoal
{
    // Goal kinds [N kPosition, kRotation, kGoalNone from the assert texts; values V 0xa0d961, 0xa0d9d3].
    enum { kGoalNone = 0, kPosition = 1, kRotation = 2 };

    void     SetGoalPosition(const Unk_Vec4& pos, bool check);              // 0xa0d950 [N]
    void     SetGoalRotation(const Unk_Vec4& rot, bool check);              // 0xa0d9c0 [N]
    void     sub_0a0da30(const Unk_Vec4& pos, int32_t a, const Unk_Vec4& dir);   // 0xa0da30 kind 3
    void     sub_0a0da60(const Unk_Vec4& a, const Unk_Vec4& b);             // 0xa0da60 kind 4
    Unk_Vec4 sub_0a0db50() const;                                           // 0xa0db50 m_10
    Unk_Vec4 sub_0a0db60() const;                                           // 0xa0db60 m_10
    void     sub_0a0db70(Unk_Vec4* pA, int32_t* pB, Unk_Vec4* pC) const;   // 0xa0db70
    Unk_Vec4 sub_0a0db90(void* pUnused, float weight, const Unk_Vec4& axis, uint8_t dof,
                         const Unk_Vec4& jointPos, const Unk_Vec4& effectorPos) const;   // 0xa0db90
    void     sub_0a0e250();                                                 // 0xa0e250 reset

    uint32_t m_type;     // +0x00 [N 'm_type == kPosition || m_type == kGoalNone']
    uint8_t  pad_04[0xc];
    Unk_Vec4 m_10;       // +0x10 [V] position (w = 1) / rotation / kind 3 position / kind 4 direction
    Unk_Vec4 m_20;       // +0x20 [V] kind 3 direction (w = 0) / kind 4 direction
    int32_t  m_30;       // +0x30 [V 0xa0da49]
    float    m_34;       // +0x34 [V 0xa0e256] 1.0 after a reset
    uint8_t  pad_38[8];
};

// Request object, 0x440 bytes, initialised by 0xa0e260 (callers 0x6edc00, 0xa0a580).
struct Unk_JacobianIkRequest
{
    void sub_0a0e260();                // 0xa0e260

    uint64_t           m_00;           // +0x00 [V]
    uint64_t           m_08;           // +0x08 [V]
    uint64_t           m_10;           // +0x10 [V]
    uint8_t            pad_18[8];
    Unk_JacobianIkGoal m_goals[16];    // +0x20 [V 0xa0e26c..0xa0e39b] 16 x 0x40
    uint32_t           m_420;          // +0x420 [V]
    float              m_424[4];       // +0x424 [V] (0, 1, 1, -1)
    bool               m_434;          // +0x434 [V]
    bool               m_435;          // +0x435 [V]
    uint8_t            pad_436[2];
    void*              m_438;          // +0x438 [V]
};

// End effector of the solver, 0x40 bytes [V 0xa10f70].
struct Unk_JacobianIkEffector
{
    int32_t  m_00;       // +0x00 [V] compared with the first key of SetEndEffectorEnabled
    uint32_t pad_04;
    int32_t  m_08;       // +0x08 [V] second key (printed with %d)
    uint8_t  pad_0c[0x24];
    bool     m_enabled;  // +0x30 [V 0xa10fbb] [I name]
    uint8_t  pad_31[0xf];
};

// Joint entry of the solver, 0x30 bytes [V 0xa10ed0, 0xa0e630].
struct Unk_JacobianIkJoint
{
    uint32_t m_00;
    int32_t  m_04;       // +0x04 [V 0xa0e630] copied to Unk_JacobianIkState::m_30
    uint8_t  pad_08[8];
    Unk_Vec4 m_10;       // +0x10 [V] (0, 0, 0, 0) after sub_0a10ea0
    Unk_Vec4 m_20;       // +0x20 [V] (0, 0, 0, 1) after sub_0a10ea0
};

// The joint -> limit map member at +0x08 is joint-limits.cpp's Unk_JointLimitMap (0x18 bytes,
// file-local there); its functions are called through these prototypes (same as that file).
struct Unk_JointLimitMap;
void sub_0a12250(Unk_JointLimitMap* pMap);   // 0xa12250 joint-limits.cpp: clear
void sub_0a122a0(Unk_JointLimitMap* pMap);   // 0xa122a0 joint-limits.cpp: free
void sub_0a122e0(Unk_JointLimitMap* pMap, intptr_t delta, uintptr_t lo, uintptr_t hi);   // 0xa122e0 relocate

// The solver: vtable 0x14eb638 with one slot (relocate), constructor 0xa106e0 (callers 0x6edf80,
// 0xa0a320), at least 0x51 bytes.
class Unk_JacobianIk
{
public:
    Unk_JacobianIk();                                                        // 0xa106e0
    ~Unk_JacobianIk();                                                       // 0xa10740 (not virtual)
    virtual void sub_0a10ef0(intptr_t delta, uintptr_t lo, uintptr_t hi);    // slot 0 0xa10ef0 relocate
    void sub_0a107c0();                                                      // 0xa107c0 free
    void sub_0a10ea0();                                                      // 0xa10ea0 reset the joints
    void SetEndEffectorEnabled(int32_t key, int32_t index, bool enabled);    // 0xa10f50 [N]

    uint8_t                 m_08[0x18];   // +0x08 [V 0xa106fb] Unk_JointLimitMap
    uint8_t*                m_20;         // +0x20 [V] freed with delete[]; contents UNRESOLVED
    int32_t                 m_28;         // +0x28 [V 0xa0e641] count (Unk_JacobianIkState::m_04)
    uint32_t                pad_2c;
    Unk_JacobianIkEffector* m_30;         // +0x30 [V]
    uint32_t                m_38;         // +0x38 [V 0xa10f57] effector count
    uint32_t                pad_3c;
    Unk_JacobianIkJoint*    m_40;         // +0x40 [V]
    int32_t                 m_48;         // +0x48 [V] joint count
    float                   m_4c;         // +0x4c [V] 0.1
    bool                    m_50;         // +0x50 [V]
};

// 32-byte element of the state arrays [V 0xa0e682: count << 5].  Contents UNRESOLVED.
struct Unk_JacobianIkCol
{
    float m_v[8];
};
// 16 bytes copied as a unit by sub_0a0e6d0 [V 0xa0e72e]; +0x14 is printed by 0xa11010.
struct Unk_JacobianIkStats
{
    int32_t m_v[4];
};

// Solver work state (built by Init from a solver) [V 0xa0e3e0, 0xa0e670, 0xa0e6d0].
struct Unk_JacobianIkState
{
    void Init(const Unk_JacobianIk* pJacobian);            // 0xa0e3e0 [N assert 'pJacobian' in 'Init']
    void sub_0a0e670();                                    // 0xa0e670 clear the arrays
    void sub_0a0e6d0(const Unk_JacobianIkState* pOther);   // 0xa0e6d0 copy the arrays

    int32_t             m_00;   // +0x00 [V] joint count
    int32_t             m_04;   // +0x04 [V] solver m_28
    Unk_JacobianIkStats m_08;   // +0x08 [V]
    Unk_JacobianIkCol*  m_18;   // +0x18 [V] m_00 entries
    Unk_JacobianIkCol*  m_20;   // +0x20 [V] m_00 entries
    Unk_JacobianIkCol*  m_28;   // +0x28 [V] m_00 entries
    int32_t*            m_30;   // +0x30 [V] m_00 entries: the joints' m_04
    float*              m_38;   // +0x38 [V] m_04 entries of 4 bytes [I float]
};

const char* sub_0a0d900(int32_t axis);   // 0xa0d900 "x" / "y" / "z" / "???"
const char* sub_0a0d920(int32_t dof);    // 0xa0d920 "rot" / "trans" / "???"

// anim-simple-instance (TU 1096, not reconstructed); appended by o55-gply-24 for
// interactable/door.cpp.  0x9e0300: m_pAnim ? m_pAnim->field_28 : NULL [V].  0x9e01f0: m_80 =
// m_7c unless keepPrev, then m_7c = phase (0 for a one-frame clip) and m_78 from it [V abi rdi,
// xmm0, sil].
const Unk_9f99e0_Clip* sub_09e0300(const Unk_AnimSimpleInstance* pInst);   // 0x9e0300
void sub_09e01f0(Unk_AnimSimpleInstance* pInst, float phase, bool keepPrev);  // 0x9e01f0
// Appended by o55-gply-25 (player-heal.cpp): two functions of the anim layer TU 1136 whose
// addresses are stored into a state layer at +0x520 / +0x528 (callbacks [I]).  Signatures
// UNRESOLVED (only their addresses are taken).  [V 0x4462d2]
void sub_0a1bcc0();   // 0xa1bcc0
void sub_0a1bd10();   // 0xa1bd10

// Appended by o55-gply-26 (openable.cpp): anim-control.cpp 0x9f9960, the lookup of an animation
// id through the control's +0x48 remap (sub_09eea90) and +0x58 table (tail 0x9d81d0).  Result
// in rax:edx: first dword the resolved animation id (the only part the callers read) [V
// 0x9d8247..0x9d825b, openable.cpp 0x2bdb84].  Roles of the other dwords UNRESOLVED.
struct Unk_AnimIdLookup
{
    uint32_t m_animId;
    uint32_t field_04;
    uint32_t field_08;
};
Unk_AnimIdLookup sub_09f9960(void* pAnimControl, uint32_t animId);   // 0x9f9960

// skel-table.cpp (TU 1088) and TU 1084, as called by tu_0322.cpp (o55-weap-1).  [V 0x27da03, 0x27d9a2]
void BuildRetargetEntries(uint32_t skelId);    // 0x9d1cb0 [N] reads edi only; return value unused
void sub_09cecc0(const char* fmt, ...);        // 0x9cecc0 variadic message print (TU 1084) [V abi]

// ---------------------------------------------------------------------------
// anim-control.cpp (TU 1114), appended by o55-ndanim-19.  The 0x290-byte anim control
// (operator new(0x290) then sub_09f85d0 [V 0x2fd205]).  Every function of the TU takes it as
// `void* pAnimControl` (the declarations above); Unk_AnimCtrl is the layout they cast to.
// anim-control-step.cpp (TU 1430) keeps a file-local view (Unk_AnimControl / Unk_AnimLayerEntry)
// of the same object (proposal: move it onto these).  Names [N] from assert text, roles [I].
// ---------------------------------------------------------------------------
// Layer entry, 0x20 bytes [V 0x9f89f0].
struct Unk_AnimCtrlLayerEntry
{
    uint32_t   m_id;         // +0x00 [V] layer id (0 = free)
    uint32_t   pad_04;
    AnimLayer* m_pLayer;     // +0x08 [V]
    uint32_t   m_priority;   // +0x10 [V] sort key; 0x7fffffff when released
    uint8_t    m_active;     // +0x14 [V] byte tested != 0 (0x9f9d40), not 0/1
    uint8_t    pad_15[3];
    uint32_t   m_type;       // +0x18 [V] layer type (1 simple, 2 state, 4 pose, 8 snapshot, 0x10 command generator)
    uint32_t   pad_1c;
};

// DC anim actor record (LookupPointerOrDefault(actor id) [V 0x9f8fc2]; 'AnimActor' in the debug
// print 0x9faf50).  Three typed blocks; only the members the TU reads.  Also passed where an
// Unk_AnimTreeKeySource is expected (sub_09b4c20, state layer slot 10).
struct Unk_AnimActorDc
{
    uint8_t         pad_00[0x18];
    uint32_t        m_18;          // +0x18 [V] must equal *m_pData0 (0x9f9076)
    uint8_t         pad_1c[0xc];
    uint32_t        m_typeId0;     // +0x28 [V] type created for Unk_AnimCtrlInfo::m_p00
    uint8_t         pad_2c[0xc];
    uint32_t        m_38;          // +0x38 [V] must equal *m_pData1
    uint8_t         pad_3c[0xc];
    uint32_t        m_typeId1;     // +0x48 [V]
    uint8_t         pad_4c[0xc];
    uint32_t        m_58;          // +0x58 [V] must equal *m_pData2
    uint8_t         pad_5c[0xc];
    uint32_t        m_typeId2;     // +0x68 [V]
    uint32_t        pad_6c;
    const uint32_t* m_pData0;      // +0x70 [V] copied into m_p00 (memcpy)
    const uint32_t* m_pData1;      // +0x78 [V]
    const uint32_t* m_pData2;      // +0x80 [V]
    uint8_t         pad_88[0x10];
    uint32_t        m_defaultState;  // +0x98 [V 0x9f9378] state started when none is given [I role]
};

// First block of Unk_AnimCtrlInfo: only the float the TU writes.
struct Unk_AnimCtrlInfo00
{
    uint8_t pad_00[0xc];
    float   m_0c;   // +0x0c [V 0x9f943a] random value after a reset / step [I role]
};

// 0x30-byte block at anim control +0x40 (operator new(0x30) [V 0x9f909e]): instances of the
// actor's three DC types (type-factory g_1a89ce8) and their sizes.  The TU registers the types
// AnimActorInfo (0x70), AnimInstanceInfo (4), AnimTopInfo (0x40) [N strings 0x9fb99b]; which
// block is which is UNRESOLVED.
struct Unk_AnimCtrlInfo
{
    Unk_AnimCtrlInfo00* m_p00;     // +0x00 [V] (sub_09f9630)
    void*               m_p08;     // +0x08 [V] (sub_09fa7a0)
    Unk_9fa7b0_Data*    m_p10;     // +0x10 [V] (sub_09fa7b0)
    int32_t             m_size00;  // +0x18 [V] sub_0bec0c0 (movsxd: signed)
    int32_t             m_size08;  // +0x1c [V]
    int32_t             m_size10;  // +0x20 [V]
    uint8_t             pad_24[0xc];
};

struct Unk_AnimCtrl
{
    uint8_t                 m_00[0x18];      // +0x00 [V] Unk_Tu1126Array (unk/cutscene.h; 0xa0cbe0 / 0xa0cbf0 / 0xa0cc40)
    Unk_AnimData*           m_pAnimData;     // +0x18 [N 'm_pAnimData']
    uint32_t                m_numLayers;     // +0x20 [N 'index < m_numLayers']
    uint32_t                m_maxLayers;     // +0x24 [V 0x9f8717] capacity, rounded up to 4
    Unk_AnimCtrlLayerEntry* m_pLayers;       // +0x28 [V]
    uint32_t                m_layerTypes;    // +0x30 [V] OR of the entry types
    uint32_t                m_actorId;       // +0x34 [V 0x9f8fd6]
    const Unk_AnimActorDc*  m_pActor;        // +0x38 [V]
    Unk_AnimCtrlInfo*       m_pInfo;         // +0x40 [V]
    Unk_AnimOverlays*       m_pAnimOverlays; // +0x48 [N 'm_pAnimOverlays == NULL']
    const uint32_t*         m_50;            // +0x50 [V] DC pointer copied to every state layer (+0x500)
    uint8_t                 m_table[0x220];  // +0x58 [V] Unk_AnimTable (anim-table.cpp; sub_09d79c0 / sub_09d7a00)
    Unk_AnimTreeTable       m_treeTable;     // +0x278 [V]
    uint16_t                m_288;           // +0x288 [V] 0 in the constructor
    uint8_t                 m_28a;           // +0x28a [V] set after the begin step (0x9fae4e)
    uint8_t                 pad_28b[5];
};

// Parameters of a new state layer, 0x38 bytes [V 0x9f8590 defaults; copied by 0x9f8b50].
struct Unk_AnimStateLayerParams
{
    uint32_t m_mode;       // +0x00 [V] 1; second argument of state layer slot 10 (0x9f8c34)
    uint32_t m_priority;   // +0x04 [V] 0x7fffffff; the layer entry priority (0x9f8bfb)
    uint32_t m_08;         // +0x08 [V] 1
    uint32_t m_0c;         // +0x0c [V] 1
    uint64_t m_10;         // +0x10 [V] 0
    uint32_t m_seed;       // +0x18 [V] 0; replaced by owner id + layer id when 0 (0x9f8bc3) [I role]
    uint32_t pad_1c;
    uint64_t m_20;         // +0x20 [V] 0 (one 16-byte store with m_28 / m_2c)
    uint32_t m_28;         // +0x28 [V] 0
    uint16_t m_2c;         // +0x2c [V] 0
    uint8_t  m_2e[8];      // +0x2e [V] 0 (one 8-byte store)
    uint8_t  m_36;         // +0x36 [V] 2
    uint8_t  pad_37;
};

// Callees of anim-control.cpp.
// anim-table.cpp (TU 1091), the table at anim control +0x58 (not reconstructed).  [V abi]
void        sub_09d79c0(Unk_AnimTable* pTable);                                    // 0x9d79c0 constructor [I]
void        sub_09d7a00(Unk_AnimTable* pTable, uint32_t a, uint32_t skelId);       // 0x9d7a00 init (skel info +0x50, skel info m_28 +0x04) [V 0x9f8650]
const void* sub_09d8270(const Unk_AnimTable* pTable, uint32_t name);               // 0x9d8270
const void* sub_09d8300(const Unk_AnimTable* pTable, uint32_t name);               // 0x9d8300
void        sub_09d80b0(Unk_AnimTable* pTable, int64_t delta, uintptr_t lo, uintptr_t hi);   // 0x9d80b0 relocate (a single ret)
// anim-state-layer.cpp (TU 1083, not reconstructed): constructor of the 0x550-byte state layer.
void sub_09cc200(Unk_AnimStateLayer* pThis, const Unk_AnimTable* pTable, Unk_AnimTreeTable* pTree,
                 Unk_AnimCtrlInfo* pInfo, Unk_AnimOverlay* pOverlay, const Unk_AnimStateLayerParams* pParams)
    __asm__("_ZN18Unk_AnimStateLayerC2EPK13Unk_AnimTableP17Unk_AnimTreeTableP16Unk_AnimCtrlInfoP15Unk_AnimOverlayPK24Unk_AnimStateLayerParams");   // 0x9cc200 [V abi 6 args]
// anim-state-layer-step.cpp (TU 1115): start state record pRec on the layer (tail-calls 0x9fd450).
void sub_09fcb10(Unk_AnimStateLayer* pLayer, const Unk_AnimTreeKeyRecord* pRec, const Unk_AnimFadeParams* pParams);   // 0x9fcb10
// anim-simple-layer.cpp (TU 1096): same prototypes as the definitions there.
Unk_AnimSimpleInstance* sub_09e1350(Unk_AnimSimpleLayer* self, uint32_t i);          // 0x9e1350 active instance i
void                    sub_09e23d0(Unk_AnimSimpleLayer* self);                      // 0x9e23d0
void                    sub_09e2410(Unk_AnimSimpleLayer* self, Unk_AnimOverlay* pOverlay);   // 0x9e2410

// anim-control.cpp functions not declared above (o55-ndanim-19).
void sub_09f8590(Unk_AnimStateLayerParams* pParams);   // 0x9f8590 defaults

// ---------------------------------------------------------------------------
// retarget-util.cpp (TU 1108) and its callees, appended by o55-ndanim-22.
// ---------------------------------------------------------------------------
// anim-commands.cpp (TU 1125, not reconstructed): runs a command list.  The caller in TU 1108
// zeroes the third argument register, which the callee never reads [V 0x9f3d1e, 0xa0b1a0 abi].
void ProcessAnimCmdList(const Unk_AnimCmdList* pList, Unk_AnimMgrCmdFn fn, void* pUnused);   // 0xa0b1a0 [N]

// Inline data of the retarget plugin command (id 0x87f2cebb), 0x38 bytes, copied into command
// 0x16 by RetargetAnimUsingBatchMgr [V 0x9f3bfa..0x9f3ce1].  m_00 is never set by that writer.
// nd-anim-plugins.cpp reads the same block through its file-local Unk_RetargetCmd
// (proposal: use this one there).
struct Unk_RetargetPluginCmdData
{
    uint64_t                 m_00;               // +0x00 not written [V]
    const Unk_RetargetEntry* m_pRetargetEntry;   // +0x08 [N 'pCmdData->m_pRetargetEntry']
    const Unk_9f99e0_Clip*   m_pClip;            // +0x10 anim +0x28
    const Unk_ArtSkel*       m_pSrc;             // +0x18
    const Unk_ArtSkel*       m_pDst;             // +0x20
    Unk_JointParams*         m_pOutJoints;       // +0x28 output joint params
    Unk_JointValidBits*      m_pOutValidBits;    // +0x30 output valid bits
};

void RetargetAnimUsingBatchMgr(const Unk_9f99e0_Entry* pArtItemAnim, const Unk_ArtSkel* pSrcSkel,
                               const Unk_ArtSkel* pTgtSkel, const Unk_RetargetEntry* pRetargetEntry,
                               Unk_JointParams** ppOutJointParams, Unk_JointValidBits** ppOutValidBits,
                               float phase);   // 0x9f3910 [N]
bool RetargetAnim(const Unk_9f99e0_Entry* pArtItemAnim, const Unk_ArtSkel* pTgtSkel,
                  Unk_JointParams** ppOutJointParams, Unk_JointValidBits** ppOutValidBits,
                  float phase);   // 0x9f3d50 [N]

// anim-control.cpp (TU 1114) 0x9faab0, same prototype as the definition there; appended by
// o55-ndanim-21 for anim-overlay-debugger.cpp (0x9c1aa3).  nd-game-object.cpp keeps a local
// (void*, U32) copy.
const AnimLayer* sub_09faab0(const void* pAnimControl, int32_t index);   // 0x9faab0 layer by index

// ---------------------------------------------------------------------------
// anim-table.cpp (TU 1091): the anim table object, 0x220 bytes (anim control +0x58).  Appended
// by o55-ndanim-23.  Offsets [V] from 0x9d79c0..0x9d8630; names [N] from the PushRemap /
// PushVariation assert texts, the rest placeholders; roles [I].
// ---------------------------------------------------------------------------
// Remap table record (LookupPointerOrDefault(id) [V 0x9d7af2]; also the items of a variation
// group).  Its first two words are searched as an Unk_AnimSortedTable by sub_09dbfd0 [V 0x9d8166].
struct Unk_AnimRemapTable
{
    const Unk_AnimSortedEntry* m_pEntries;   // +0x00 [V]
    int32_t                    m_count;      // +0x08 [V]
    uint32_t                   m_skelName;   // +0x0c [V 0x9d7b03] skeleton name id (sub_09d14d0), 0: the table's skeleton
};
struct Unk_AnimVariationGroup   // 0x10 [V 0x9d7c1d]
{
    Unk_AnimRemapTable* m_pItems;   // +0x00 [V]
    int32_t             m_count;    // +0x08 [V] signed (jle 0x9d7c24)
    int32_t             m_cur;      // +0x0c [V] -1: pick at random (0x9d7c34)
};
struct Unk_AnimVariationSet   // LookupPointerOrDefault(m_variationSet) [V 0x9d7bea]
{
    Unk_AnimVariationGroup* m_pGroups;     // +0x00 [V]
    int32_t                 m_numGroups;   // +0x08 [V] signed (jge 0x9d8542)
};
struct Unk_AnimRemapEntry   // 0x20 [V 0x9d7b40]
{
    uint32_t                  m_type;          // +0x00 [V] 0 remap, 1 instance variation (0x9d8697)
    uint32_t                  m_name;          // +0x04 [V] key (0x9d7e90); 0 = empty slot (0x9d7ed8)
    const Unk_AnimRemapTable* m_pTable;        // +0x08 [V]
    uint32_t                  m_id;            // +0x10 [V] remap record id (type 0)
    uint32_t                  m_skelId;        // +0x14 [V] Unk_ArtSkel::field_50
    uint32_t                  m_hierarchyId;   // +0x18 [V] Unk_RsxSkel::m_hierarchyId
    uint16_t                  m_group;         // +0x1c [V] variation group (type 1)
    uint16_t                  m_item;          // +0x1e [V] variation item (type 1)
};
struct Unk_AnimTable
{
    Unk_AnimRemapEntry    m_entries[16];            // +0x000 [V]; entry 15 is the slot of sub_09d8440 (0x9d8465)
    uint32_t              m_variationSet;           // +0x200 [V 0x9d7be4] id of the variation set
    uint32_t              pad_204;
    Unk_AnimVariationSet* m_pInstanceVariations;    // +0x208 [N 'm_pInstanceVariations']
    uint32_t              m_numUsedRemapEntries;    // +0x210 [N 'm_numUsedRemapEntries < kMaxNumRemapEntries'] (15)
    uint32_t              m_skelId;                 // +0x214 [V 0x9d7a04]
    uint32_t              m_hierarchyId;            // +0x218 [V 0x9d7a0a]
    uint32_t              pad_21c;
};

void        LoginArtGroup(Unk_AnimArtGroup* pGroup, uint32_t skelId);                    // 0x9d73a0 [N]
void        PushRemap(Unk_AnimTable* pTable, uint32_t name, uint32_t id);               // 0x9d7a90 [N]
void        sub_09d7bc0(Unk_AnimTable* pTable, uint32_t variationSet);                  // 0x9d7bc0 push one item of every variation group
void        PushVariation(Unk_AnimTable* pTable, uint32_t name, uint32_t group, uint32_t item);   // 0x9d7ce0 [N]
void        sub_09d7e70(Unk_AnimTable* pTable, uint32_t name);                          // 0x9d7e70 remove entry
void        sub_09d7f40(Unk_AnimTable* pTable);                                         // 0x9d7f40 clear entries
bool        sub_09d7fd0(Unk_AnimTable* pTable, uint32_t name, uint32_t id);             // 0x9d7fd0 replace a remap
const Unk_AnimRemapTable* sub_09d80c0(const Unk_AnimTable* pTable, uint32_t index);      // 0x9d80c0
uint32_t    sub_09d80e0(const Unk_AnimTable* pTable, uint32_t name);                    // 0x9d80e0 remap id of an entry
const char* sub_09d83e0(const Unk_AnimTable* pTable, uint32_t name);                    // 0x9d83e0 always ""
bool        sub_09d8440(Unk_AnimTable* pTable, uint32_t id);                            // 0x9d8440 set entry 15
void        sub_09d8630(const Unk_AnimTable* pTable);                                   // 0x9d8630 debug print

// anim-state-layer.cpp (TU 1083), appended by o55-ndanim-23.
// Visitor of sub_00e8b30 (emitted in TU 114, simple-locomotion.cpp; not reconstructed): walks the
// state layer's tracks (+0x4b8 / +0x4c0) and their instances, asks the visitor for each
// instance's locator (+0x18) and blends them (+0x20) starting from pInit.  Slots [V 0xe8c10,
// 0xe8c57]; the second float of +0x20 is the one used (0x9cea81).  Base class INFERRED (only
// the derived vtable vt_14ead70 is seen); nd-game-object.cpp keeps a different private
// prototype of sub_00e8b30.
class Unk_AnimLayerLocatorVisitor
{
public:
    virtual ~Unk_AnimLayerLocatorVisitor() {}                                                 // +0x00 / +0x08
    virtual Locator vf_10() = 0;                                                              // +0x10
    virtual bool    vf_18(const Unk_AnimStateInstance* pInst, Locator* pOut) = 0;             // +0x18
    virtual Locator vf_20(const Locator& a, const Locator& b, float t0, float t1) = 0;        // +0x20
};
Locator  sub_00e8b30(Unk_AnimLayerLocatorVisitor* pVisitor, const Unk_AnimStateLayer* pLayer,
                     const Locator* pInit);                                                   // 0xe8b30 [V abi]
Locator  sub_09ce820(const Unk_AnimStateLayer* pLayer, uint32_t channelId, bool* pFound, bool* pAllFound,
                     const Locator* pDefault);                                                // 0x9ce820
void     sub_09ccbc0(Unk_AnimStateLayer* pLayer);                                             // 0x9ccbc0 reset (no callers)
// anim-state-layer-step.cpp (TU 1115), appended by o55-ndanim-23.
// 0x9fd450 (not reconstructed): rdi layer, rsi record (+0x08, +0x68), rdx params (+0xa4..+0xc9);
// returns a pointer (r15, 0x9fd9e0) whose type is UNRESOLVED.  [V abi]
void* sub_09fd450(Unk_AnimStateLayer* pLayer, const Unk_AnimTreeKeyRecord* pRec, const Unk_AnimFadeParams* pParams);   // 0x9fd450
Unk_AnimStateInstanceTrack* sub_09fdab0(Unk_AnimStateLayer* pLayer);   // 0x9fdab0 free or recycled track

// ---------------------------------------------------------------------------
// joint-chain.cpp (TU 1133), appended by o55-ndanim-24.  Chain joint = index into the chain,
// skeleton joint = m_20[chain joint].  Roles INFERRED unless a name is given.
// ---------------------------------------------------------------------------
// Joint limit definitions (DC array named by the chain's / Unk_JointLimits' symbol): a count and
// an array of 0x48-byte records.  Shared by joint-chain.cpp and joint-limits.cpp (moved here from
// joint-limits.cpp).  [V 0xa124f6, 0xa125db, 0xa16c63]
struct Unk_JointLimitDef
{
    uint32_t m_jointName;   // +0x00 [V 0xa16c67] joint name id the definition applies to
    uint8_t  pad_04[0x18];
    int32_t  m_1c;          // +0x1c [V 0xa16ca1] point count (>= 3 to build a limit)
    uint8_t  pad_20[0x24];
    int32_t  m_44;          // +0x44 [V 0xa17096] copied to Unk_JointLimitData::m_74
};
struct Unk_JointLimitDefs
{
    int32_t            m_count;   // +0x00 [V 0xa124f6]
    uint32_t           pad_04;
    Unk_JointLimitDef* m_pDefs;   // +0x08 [V 0xa125db]
};
void sub_0a14900(Unk_JointLimitData* pLimit, const Unk_JointLimitDef* pDef);   // 0xa14900 (joint-limits.cpp, not reconstructed; return UNRESOLVED, unused)
void sub_09f7310(Unk_AnimDataSub28* self, const Locator* pLocWs, int joint);   // 0x9f7310 (TU 1113, not reconstructed; return UNRESOLVED, unused)

void     sub_0a169a0(Unk_JointChainBase* pChain, uint32_t limitsName);          // 0xa169a0 build the limit table
Locator  sub_0a16d50(Unk_JointChainBase* pChain, int joint);                    // 0xa16d50 bind-pose locator (skeleton default joint)
uint32_t sub_0a16e20(Unk_JointChainBase* pChain, int joint);                    // 0xa16e20 joint name id
void     sub_0a16ed0(Unk_JointChainBase* pChain, bool setup);                   // 0xa16ed0 set the limits up from their definitions
void     sub_0a17910(Unk_JointChainBase* pChain, const Unk_AnimJointXform* pXforms, int firstJoint,
                     uint32_t numXforms, float scale);                          // 0xa17910 joint data from a transform array
void     sub_0a17c00(Unk_JointChainBase* pChain, Unk_AnimJointXform* pXforms, int firstJoint,
                     uint32_t numXforms, bool release, float t);                // 0xa17c00 blend the joints back (numXforms unused)
void     sub_0a182a0(Unk_JointChain* pChain, bool setRoot, float t);            // 0xa182a0 blended form of sub_0a180d0
void     UpdateAllJointLocsWs(Unk_JointChainBase* pChain);                      // 0xa185b0 [N assert function]
void     sub_0a18900(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag);   // 0xa18900 local rot = rot * local rot
Unk_Vec4 sub_0a189e0(Unk_JointChainBase* pChain, int skelJoint, const Unk_Vec4& rotWs, bool flag); // 0xa189e0 sub_0a186c0 by skeleton joint
void     sub_0a18c10(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag);   // 0xa18c10 local rot = local rot * rot
void     sub_0a18cf0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& rot, bool flag);   // 0xa18cf0 same code as 0xa18c10
Unk_Vec4 sub_0a18dd0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& offsetWs, bool flag); // 0xa18dd0 move a joint by a world offset
Unk_Vec4 sub_0a18ec0(Unk_JointChainBase* pChain, int joint, const Unk_Vec4& offsetLs, bool flag); // 0xa18ec0 move a joint along its own axes
void     sub_0a18f60(Unk_JointChainBase* pChain, int joint, const Locator& delta, bool flag);      // 0xa18f60 sub_0a18ec0 + sub_0a18c10
void     sub_0a19120(Unk_JointChainBase* pChain, int joint, const Locator& locWs, bool flag);      // 0xa19120 set a joint's world locator
void     sub_0a192b0(Unk_JointChainBase* pChain, int skelJoint, const Locator& locWs, bool flag);  // 0xa192b0 same by skeleton joint
void     SetJointScaleIndex(Unk_JointChainBase* pChain, int skelJoint, const Unk_Vec4& scale, bool flag); // 0xa194a0 [N assert function]
Locator  sub_0a196a0(Unk_JointChainBase* pChain, int joint);                    // 0xa196a0 bind-pose world locator under the current parent
void     sub_0a19730(Unk_JointChainBase* pChain, int joint, Unk_Mat44* pOut);   // 0xa19730 joint matrix of the owner's joint cache
void     sub_0a19d50(Unk_JointChainBase* pChain, int joint, const Locator& parentWs); // 0xa19d50 world locator from a given parent
void     sub_0a1a000(Unk_JointChain* pChain);                                   // 0xa1a000 empty [V 0x6edd6a]

// ---------------------------------------------------------------------------
// anim-align-cache.cpp (TU 1090), appended by o55-ndanim-25.
// ---------------------------------------------------------------------------
// TU 1107 (not reconstructed): samples the channel data pChannel (sub_09f2960) of the request
// (same Unk_AnimChannelRequest as sub_09f3640: reads +0x08, +0x10, +0x14, +0x18, +0x20, +0x21
// [V 0x9f2c5a..0x9f35cb]) into *pOut (TryCacheAnim uses rotation and translation).  Return
// UNRESOLVED (unused).
void sub_09f2c40(const Unk_AnimChannelRequest* pReq, const void* pChannel, Unk_AnimJointSqt* pOut);
// Locator of channelId at phase placed relative to *pApRef (from the cache when possible, else
// sub_09d6770 falls back to sub_09dc800).  [V 0x9d6770]
bool sub_09d6770(uint32_t skelId, const struct Unk_9f99e0_Entry* pAnim, const Locator* pApRef,
                 uint32_t channelId, bool mirror, Locator* pOut, float phase);   // 0x9d6770
float ComputePhaseToMatchDistanceCached(const struct Unk_9f99e0_Entry* pAnim, uint32_t channelId,
                                        float targetDistance, float frameStep, float minPhase,
                                        float phase);   // 0x9d6b10 [N]

// anim-util.cpp (TU 1100), appended by o55-ndanim-25.
// nd-anim-util.cpp (TU 1095, not reconstructed): the phase reached from `phase` after travelling
// *pDistance along the channel data pChannel; *pDistance is updated with what is left [I].
// Reads rdi, rsi, xmm0; float return [V abi 0x9dc150, use at 0x9e419e].
float sub_09dc150(const void* pChannel, float* pDistance, float phase);   // 0x9dc150
float ComputePhaseToTravelDistance(const struct Unk_9f99e0_Entry* pAnim, bool clampToEnd, float phase,
                                   float distance, float frameStep, float endFrames);   // 0x9e40b0 [N]
float sub_09e48f0(const struct Unk_9f99e0_Entry* pAnim, uint32_t channelId, float frameStep,
                  float startPhase, float endPhase);   // 0x9e48f0
float GetPhaseForAlignPosition(uint32_t skelId, const struct Unk_9f99e0_Entry* pAnim, const Unk_Vec4* pPos,
                               BoundFrame* pApRef, float maxPhase, float frameStep);   // 0x9e50c0 [N]

// anim-mgr.cpp (TU 1116), appended by o55-ndanim-25.
// Parameter block of the three AsyncObjectUpdate_* jobs (job argument), 0x28 bytes: sub_0a01970
// writes +0x00, +0x08, +0x20 [V 0xa019af..0xa019ce]; the jobs read the rest [V 0xa003dd..0xa00444].
struct Unk_AnimMgrJobParams
{
    void*                 m_pAnimControl;   // +0x00 [V] pAnim->m_10
    Unk_AnimData*         m_pAnim;          // +0x08 [V]
    float                 m_dt;             // +0x10 [V] times pAnim->m_08 for the step [I name]
    bool                  m_14;             // +0x14 [V] set: skip the step and the owner callbacks
    uint8_t               pad_15[3];
    void*                 m_18;             // +0x18 [V] handed to sub_0a032d0
    struct Unk_JobHandle* m_pCounter;       // +0x20 [V] decremented when the job ends
};
// Cursor block handed to sub_0a01970 through sub_09ffcc0 (pData): three job-declaration cursors
// and the parameter-block cursor [V 0xa0197d..0xa019be].
struct Unk_AnimMgrJobCursor
{
    Unk_JobDesc*          m_pStep;     // +0x00 [V] AsyncObjectUpdate_AnimStep_Job declarations
    Unk_JobDesc*          m_pBlend;    // +0x08 [V] AsyncObjectUpdate_AnimBlend_Job
    Unk_JobDesc*          m_pJoint;    // +0x10 [V] AsyncObjectUpdate_JointBlend_Job
    uint64_t              pad_18;
    Unk_AnimMgrJobParams* m_pParams;   // +0x20 [V]
};
// Argument of sub_0a032d0 (anim-mgr.cpp, not reconstructed: 4128 bytes) as the blend jobs build
// it [V 0xa0049f..0xa004bf, 0xa00597..0xa005b0].  +0x00 not written.  Roles UNRESOLVED.
struct Unk_AnimMgrBlendArgs
{
    uint32_t      pad_00;
    uint32_t      m_04;     // +0x04 [V] 0 (anim blend) / 1 (joint blend)
    uint8_t       m_08;     // +0x08 [V] g_1524d10 byte +0x2d
    uint8_t       m_09;     // +0x09 [V] job params m_14
    uint8_t       m_0a;     // +0x0a [V] 0, then 1 for the second anim-blend pass (flag 0x800)
    uint8_t       pad_0b[5];
    void*         m_10;     // +0x10 [V] job params m_18
    Unk_AnimData* m_pAnim;  // +0x18 [V]
    uint8_t       pad_20[0x10];   // INFERRED: the jobs' frames hold 0x30 bytes for it [V 0xa00489]
};
void sub_0a032d0(Unk_AnimMgrBlendArgs* pArgs);   // 0xa032d0 (not reconstructed; return UNRESOLVED, unused)
// anim-control.cpp (TU 1114, not reconstructed): begin the step (calls
// Unk_AnimControl::BeginStepInternal); reads rdi, xmm0 [V abi 0x9fae40].
void sub_09fae40(void* pAnimControl, float dt);   // 0x9fae40
void sub_09fae60(void* pAnimControl, float dt);   // 0x9fae60 (anim-control.cpp, same prototype)
void AsyncObjectUpdate_AnimStep_Job(uint64_t arg);     // 0xa003d0 [N]
void AsyncObjectUpdate_AnimBlend_Job(uint64_t arg);    // 0xa00480 [N]
void AsyncObjectUpdate_JointBlend_Job(uint64_t arg);   // 0xa00570 [N]
void sub_0a01970(Unk_AnimData* pAnim, void* pData);    // 0xa01970 (Unk_AnimDataFn; pData: Unk_AnimMgrJobCursor)
bool sub_0a03170(const Unk_AnimMgr* pMgr, const Unk_AnimData* pAnim);   // 0xa03170
void sub_09ff600(Unk_AnimMgr* pMgr);   // 0x9ff600 clear bitmap 6
void AnimateDisabledObjectJob(uint64_t arg);   // 0xa01bf0 [N] (anim-mgr.cpp; arg: Unk_AnimDisabledJob, file-local there)
// TU 1205's g_17697a0 viewed as the U64 pair copied ([1] = [0]) before each owner callback
// (anim-mgr.cpp 0x9fe986, 0xa01b9b); same view as game-player.h and process.cpp.  Not in
// unk/process.h because tu_1205.cpp defines it there with its own struct type.
extern uint64_t g_17697a0[2];

// ---- play-9 (player-fire.cpp, player-targeting.cpp, grenade-magnet.cpp, tu_0497/0498.cpp) ----
// Align evaluation of a state layer.  sub_00e8b30 (simple-locomotion.cpp, TU 114, not
// reconstructed) walks the tracks of a state layer (count +0x4c0, array +0x4b8) and their
// instances, asks the evaluator for each instance's align locator (slot +0x18) and blends the
// results (slot +0x20); it starts from `loc` and returns it unchanged for a NULL layer.
// [V 0xe8b30]  Evaluator base vtable 0x14eb280 (TU 1102, not reconstructed); the class is named
// after it.  Slot prototypes from the bodies; roles [I].
class Character;
class Unk_14eb280
{
public:
    Unk_14eb280(float scale, const Locator& loc) : m_08(scale), m_10(loc) {}
    virtual ~Unk_14eb280() {}                                             // +0x00 0x9e67a0, +0x08 0x9e7530
    virtual Locator vf_10() { return m_10; }                              // +0x10 0xe9d10 (emitted in TU 114)
    virtual bool    vf_18(Unk_AnimStateInstance* pInst, Locator* pOut);   // +0x18 0x9e6c80 new align of an instance
    virtual Locator vf_20(const Locator& a, const Locator& b, float f0, float f1, float f2);   // +0x20 0x9e74c0 blend by f2
    virtual Locator vf_28(Unk_AnimStateInstance* pInst);                  // +0x28 0x9e7480 locator of the instance's frame
    virtual float   vf_30();                                              // +0x30 0x9e74b0 1.0
    virtual Locator vf_38(const Locator& loc);                            // +0x38 0x9e7340 rotation kept level

    float   m_08;   // +0x08 [V 0x9e6cab] scale of the align delta
    Locator m_10;   // +0x10 [V 0xe9d10]
};
// The player's evaluator (TU 497, src/unsorted/tu_0497.cpp); also built on the stack by
// PrePlayerAnimUpdate (TU 340, 0x29ef43).
class Unk_14bb260 : public Unk_14eb280
{
public:
    Unk_14bb260(Character* pPlayer, float scale, const Locator& loc) : Unk_14eb280(scale, loc), m_pPlayer(pPlayer) {}
    virtual ~Unk_14bb260();                                               // +0x00 0x4d0000, +0x08 0x4d0120
    virtual bool vf_18(Unk_AnimStateInstance* pInst, Locator* pOut);      // +0x18 0x4d0010

    Character* m_pPlayer;   // +0x30 [V 0x29ef86] the player; not read in TU 497
};
static_assert(sizeof(Unk_14bb260) == 0x40, "Unk_14bb260 size");
Locator sub_00e8b30(Unk_14eb280* pEval, const Unk_AnimStateLayer* pLayer, const Locator& loc);   // 0xe8b30
Locator sub_09e6500(const Unk_AnimStateInstance* pInst);   // 0x9e6500 (TU 1102) align of the instance [I]
// anim-control.cpp (TU 1114, not reconstructed): writes +0x10 of the layer slot with that id.
void sub_09fb590(void* pAnimControl, uint32_t layerId, uint32_t v);   // 0x9fb590
// ---- end play-9 ----

// ---- play-10 (commonactions.cpp): TU 1078 AnimLayer: current fade value and target are both 0 ----
bool sub_09c6e60(const AnimLayer* pLayer);   // 0x9c6e60 [V] +0x28 == 0 && +0x2c == 0
// ---- end play-10 ----

// ---- play-1 ----
bool  sub_09e03a0(const Unk_AnimSimpleInstance* pInst);            // 0x9e03a0 (TU 1096) m_f1
// ---- end play-1 ----

// ---- play-7: callees of player-base.cpp (TU 465) [V abi], roles [I] ----
// anim-control.cpp (TU 1114): create the layer `id` for object pObj (priority pair 1, 0xd at the call
// 0x468233) / remove the layer `id`.
class Unk_14eb448;
AnimLayer* sub_09fa6b0(void* pAnimControl, uint32_t layerId, uint32_t a, uint32_t b, Unk_14eb448* pObj);   // 0x9fa6b0
void       sub_09fa860(void* pAnimControl, uint32_t layerId);                                             // 0x9fa860
// TU 1122 (no path): animation object of 0x2c8 bytes (vtable 0x14eb448) bound to a character.
class Unk_14eb448 : public Unk_14eb570
{
public:
    explicit Unk_14eb448(Process* pOwner);                                   // 0xa07670
    // TU1122, slots +0x18 and +0x20 inherited verbatim [V 0x14eb448].
    ~Unk_14eb448() override;
    void vf_10(Unk_AnimCmdList*,const Unk_9f99e0_Entry*,void*,uint32_t) override;
    void vf_28() override;
    void vf_30() override;
    float vf_38() override;
    virtual void vf_40(int64_t delta, uintptr_t lo, uintptr_t hi);           // +0x40 0xa080f0 relocate
    uint8_t m_data[0x2c0];   // +0x008
};
// TU 1089 / TU 1126 (no paths): value of an effect tag as integer / string id; type id of effect data.
int32_t  sub_09d4610(const void* pTag);                                      // 0x9d4610
uint32_t sub_09d4640(const void* pTag);                                      // 0x9d4640
uint32_t sub_0a0c2a0(const void* pEffData);                                  // 0xa0c2a0
// TU 1135 (no path): register a leg-fix setup for an object's anim data.
void     sub_0a1b630(void* pOwner, void* pAnimData);                         // 0xa1b630
// ---- end play-7 ----


// Appended by ov-ai-1 for ai/characters/infected.cpp (TU 165).  anim-control.cpp (TU 1114) and
// TU 1136; same prototypes as unk/player-main.h (AllocateOverlays, the two layer callbacks) and the
// local declarations of nd-game-object.cpp (sub_09f8a20, sub_09f9c90) [V abi].
void       AllocateOverlays(void* pAnimControl, uint32_t prioritiesId, bool b);              // 0x9fb900 [N]
void       sub_09f8a20(void* pAnimControl, uint32_t layerId, uint32_t a, uint32_t b, uint32_t c);   // 0x9f8a20 add a layer [I]
AnimLayer* sub_09f9c90(void* pAnimControl, uint32_t layerId);                        // 0x9f9c90 [I] (result unused here)
void       sub_0a1bc10(void*, void*, const void*, int32_t, int32_t);   // 0xa1bc10 stored at state layer +0x508
void       sub_0a1bc60(void*, void*, const void*, int32_t, int32_t);   // 0xa1bc60 stored at state layer +0x510

// ---- anim-data.cpp (TU 1079): appended by opus-night for tu_0714.cpp ----
void StartUp();   // 0x9c70f0 [curated name] identity-matrix pool
// nd-anim-plugins.cpp (TU 1094): appended by opus-night for tu_0319.cpp.
void sub_09dad00(void* a, uint32_t b, void* c, void* d, void* e);   // 0x9dad00
