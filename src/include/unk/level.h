// Shared provisional declarations for gamelib/level (TUs 770-782, 979; recon-level).
//
// Evidence tags: [V] offset/behaviour seen in code, [N] name from a string in the
// image, [I] inferred.  Type names starting with Unk_ are placeholders.  Level is
// named from the assert text 'Level::kMaxLevelNameLength' (want-load.cpp) and the
// level.cpp function strings; EntitySpawner from the 'EntitySpawner::Spawn' and
// '\nEntitySpawner "%s":' messages (entity-spawner.cpp).
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "unk/assert.h"
#include "unk/process.h"       // U8..U64, StringId32, Process, Unk_ProcessHandleRec
#include "unk/bound-frame.h"   // Locator, BoundFrame, Unk_Binding, quaternion helpers
#include "unk/startup.h"       // g_1524a70, PushAllocator, message helpers
#include "unk/ndlib-util.h"    // Unk_StringCache, StringToStringId, Unk_BitStream
#include "unk/text.h"          // StringIdSelection

class Level;
class EntitySpawner;
struct Unk_LevelMgr;
struct Unk_ScriptLambda;       // unk/script.h

// ---------------------------------------------------------------------------
// g_1524a70 slots used here (struct in unk/startup.h): +0x00 polymorphic game
// interface, +0x48 level manager, +0x50 string cache.  [V]
// ---------------------------------------------------------------------------
struct Unk_ProcessSpawnInfo;
class Unk_GameIface            // object whose pointer is the first qword of g_1524a70
{
public:
    virtual void vf_00();  virtual void vf_08();  virtual void vf_10();  virtual void vf_18();
    virtual bool vf_20();                         // +0x20 [V] bool result tested by TU 624 (0x646fb2)
    virtual void vf_28();
    virtual bool vf_30();                         // +0x30 [V] bool result tested by SaveManager::Request (0x80a110)
    virtual bool vf_38();                         // +0x38 [V] read by EntitySpawner init (0x7970c0)
    virtual bool vf_40();                         // +0x40 [V] bool result tested by sub_01ad4b0 (0x1ad4f8)
    virtual void vf_48();  virtual void vf_50();  virtual void vf_58();
    virtual Process* vf_60(I32 screenIndex);      // +0x60 [V] player process of a screen (camera-control.cpp 0x743a04; nd-interactable.cpp)
    virtual struct Unk_ProcessHandle vf_68(I32 screenIndex);   // +0x68 [V] handle of the screen's player (rax:edx; conversation-piece.cpp 0x2e08c8; o55-gint-1)
    virtual void vf_70();  virtual void vf_78();
    virtual void vf_80();  virtual void vf_88();
    // +0x90 [V] may replace the spawn info of an entity spawner (EntitySpawner::Spawn);
    // returns NULL to keep the default one.  Argument roles [I].
    virtual Unk_ProcessSpawnInfo* vf_90(EntitySpawner* pSpawner, const Locator* pLoc, void* pArg,
                                        void* pScratch, Unk_ProcessSpawnInfo* pDefault);
    // Appended by o55-glib-2 (nd-actor-viewer.cpp): two more slots it calls.
    virtual void vf_98();  virtual void vf_a0();  virtual void vf_a8();
    virtual void vf_b0(I32 a);                    // +0xb0 [V 0x6f8bec] called with 1 when no actor viewer runs [I: start it]
    virtual void vf_b8();  virtual void vf_c0();
    virtual void vf_c8();                         // +0xc8 [V 0x6f9214] the 'resetActors' command [I]
    // Appended by o55-glib-3 (nd-cutscene.cpp): slot +0x118 [V 0x957120, 0x956ea1], no arguments.
    virtual void vf_d0();  virtual void vf_d8();  virtual void vf_e0();  virtual void vf_e8();
    virtual void vf_f0();  virtual void vf_f8();  virtual void vf_100(); virtual void vf_108();
    virtual void vf_110();
    virtual void vf_118();
};
static inline Unk_LevelMgr*    Unk_GetLevelMgr()    { return g_1524a70.field_48; }
static inline Unk_StringCache* Unk_GetNameCache()   { return g_1524a70.field_50; }
static inline Unk_GameIface*   Unk_GetGameIface()   { return g_1524a70.field_00; }

// ---------------------------------------------------------------------------
// Schema property table of an entity spawner (TU 774, path-less).  A sorted array of
// {key, value} records; each value is a tagged union.  [V]
// Value types seen: 1 int, 4 float, 5 string, 7/8/9 16-byte vector, 0xd string id.
// ---------------------------------------------------------------------------
struct Unk_EntityDbValue
{
    I16   m_type;      // +0x00 [V] signed: movsx at 0x79ec10
    U16   pad_02[3];
    void* m_pData;     // +0x08 [V] points at the payload
};
struct Unk_EntityDbRecord
{
    StringId32         m_key;      // +0x00 [V] sort key
    U32                pad_04;
    Unk_EntityDbValue* m_pValue;   // +0x08 [V]
};
struct Unk_EntityDbTable
{
    Unk_EntityDbRecord* m_pRecords;   // +0x00 [V]
    I32                 m_count;      // +0x08 [V]
};
Unk_EntityDbValue*  sub_079ea80(const Unk_EntityDbTable* pTable, StringId32 key);  // find
Unk_EntityDbRecord* sub_079eae0(const Unk_EntityDbTable* pTable, StringId32 key);  // lower bound
Unk_EntityDbRecord* sub_079eb30(const Unk_EntityDbTable* pTable);                  // end
I32                 sub_079eb40(const Unk_EntityDbValue* v, const I32* pDef);
bool                sub_079eb50(const Unk_EntityDbValue* v, const bool* pDef);
StringId32          sub_079eb70(const Unk_EntityDbValue* v, const StringId32* pDef);
StringId32          sub_079eba0(const Unk_EntityDbValue* v, const StringId32* pDef);
const char*         sub_079ebd0(const Unk_EntityDbValue* v, const char* const* pDef);
float               sub_079ebe0(const Unk_EntityDbValue* v, const float* pDef);
Unk_Vec4            sub_079ec10(const Unk_EntityDbValue* v, const Unk_Vec4* pDef);
const I32*          sub_079ec30(const Unk_EntityDbValue* v, const I32* pDef);

// Inline form the callers use everywhere: look a key up, read a string id with a
// default of 0.  [I] (the call pair 0x79ea80 + 0x79eba0 recurs in many TUs)
static inline StringId32 Unk_GetPropStringId(const Unk_EntityDbTable* pTable, StringId32 key)
{
    // Q14: the default lives in an 8-byte slot [V 0x795966].
    union { StringId32 m_id; U64 m_raw; } def;
    def.m_id = 0;
    const Unk_EntityDbValue* v = sub_079ea80(pTable, key);
    return v ? sub_079eba0(v, &def.m_id) : 0;
}

// ---------------------------------------------------------------------------
// Want-load records (want-load.cpp, TU 781).  Constructor name 'WantLoadInfo' [N].
// ---------------------------------------------------------------------------
struct Unk_LevelNameId                // {m_string, id} pair ('id.m_string' [N])
{
    const char* m_string;   // +0x00 [N]
    StringId32  m_id;       // +0x08 [V]
    U32         pad_0c;
    U8          m_flags;    // +0x10 [V] bit 0 copied into WantLoadInfo::m_flags (TU 775) [I role]
};
struct WantLoadInfo
{
    const char* m_name;     // +0x00 [V] cached string (g_1524a70.field_50)
    StringId32  m_id;       // +0x08 [V]
    U16         m_kind;     // +0x0c [V] 1 when added from a level set (TU 775) [I role]
    U8          m_flags;    // +0x0e [V] bit 0 set by every constructor
    U8          pad_0f;
    U64         field_10;   // +0x10 [V] cleared

    WantLoadInfo();                                               // 0x7a6670 all zero, m_flags = 1
    WantLoadInfo(const char* name, StringId32 id);                // 0x7a6690 name stored as given
    explicit WantLoadInfo(const char* name);                      // 0x7a6710
    explicit WantLoadInfo(const Unk_LevelNameId& id);             // 0x7a67b0
};
// List with 128 records and the count at +0xc00. [V]
struct Unk_WantLoadList
{
    WantLoadInfo m_entries[128];   // +0x000
    I32          m_count;          // +0xc00 [V]
};
// Second record type built in want-load.cpp (0x7a6650): {a, b, U64 = 0, U16 = 0}.
// Callers 0x3ee520, 0x647980, 0x647be0, 0x836c70, 0x838600.  Meaning UNRESOLVED.
struct Unk_WantLoadRec_7a6650
{
    U64 field_00;    // +0x00 [V] first argument
    U64 field_08;    // +0x08 [V] second argument
    U64 field_10;    // +0x10 [V] 0
    U16 field_18;    // +0x18 [V] 0
};
void sub_07a6650(Unk_WantLoadRec_7a6650* p, U64 a, U64 b);
void sub_07a6850(const Unk_WantLoadList* pList, U32 channel, bool showLoaded);   // 0x7a6850 debug print

// ---------------------------------------------------------------------------
// Level-set definitions (TU 775, path-less).  [V] offsets.
// ---------------------------------------------------------------------------
struct Unk_LevelSetGroup              // conditional group
{
    const Unk_ScriptLambda* m_pCondition;   // +0x00 [V] EvalEx(cond, 0, 0)
    Unk_LevelNameId**       m_ppLevels;     // +0x08 [V]
    U32                     m_count;        // +0x10 [V]
};
struct Unk_LevelSetDef
{
    U8                  pad_00[0x10];
    Unk_LevelNameId**   m_ppLevels;     // +0x10 [V]
    U32                 m_numLevels;    // +0x18 [V]
    U32                 pad_1c;
    Unk_LevelSetGroup** m_ppGroups;     // +0x20 [V]
    U32                 m_numGroups;    // +0x28 [V]
};
struct Unk_LevelNameIdArray
{
    Unk_LevelNameId** m_pData;   // +0x00 [V]
    U32               m_count;   // +0x08 [V]
};
void sub_079ec40(void* pUnused, const Unk_LevelNameIdArray* pLevels, Unk_WantLoadList* pList);
void sub_079ed00(const Unk_LevelSetDef* pDef, Unk_WantLoadList* pList);
const Unk_LevelSetDef* sub_079ee90(StringId32 id);

// ---------------------------------------------------------------------------
// Level handle (TU 780, path-less): {level, unique id at Level+0x11c}.  [V]
// ---------------------------------------------------------------------------
struct Unk_LevelHandle
{
    Level* m_pLevel;   // +0x00 [V]
    U32    m_id;       // +0x08 [V]
};
void   sub_07a6610(Unk_LevelHandle* h, Level* pLevel);
Level* sub_07a6630(const Unk_LevelHandle* h);

// ---------------------------------------------------------------------------
// Typed parameter records (TU 777, path-less).  16-byte entries {key, type, value};
// types 1 int, 2 float, 3 string, 4 string id.  [V]
// ---------------------------------------------------------------------------
union Unk_ParamValue
{
    I32         i;
    float       f;
    const char* s;
    StringId32  sid;
    U64         raw;
};
struct Unk_ParamEntry
{
    StringId32     m_key;    // +0x00 [V] 0 terminates a definition list
    I32            m_type;   // +0x04 [V]
    Unk_ParamValue m_value;  // +0x08 [V]
};

// ---------------------------------------------------------------------------
// Level (level.cpp, TU 773).  Not polymorphic.  Constructor 0x797790 ('Level' [N]).
// Fields are added as the TUs that read them are reconstructed; unnamed ones keep
// their offset.  Size at least 0x468 [V constructor].
// ---------------------------------------------------------------------------
class Level
{
public:
    U64         field_00;          // +0x000 [V] cleared
    U8          pad_08[0x20 - 0x08];
    Unk_Vec4    m_origin;          // +0x020 [V] level position (spawner parent space without +0x1b0)
    I32         m_state;           // +0x030 [V] 7 / 8 = loaded (sub_079bb70)
    char        m_name[0x40];      // +0x034 [V] 'nameLen < kMaxLevelNameLength' [N]
    StringId32  m_nameId;          // +0x074 [V] StringToStringId(m_name, true)
    U8          pad_78[0x11c - 0x78];
    U32         m_uniqueId;        // +0x11c [V] from an atomic counter (0x1644370)
    U8          pad_120[0x198 - 0x120];
    struct Unk_EntitySpawnerGroup* m_pSpawners;   // +0x198 [V] spawner group (entity-spawner-group.cpp)
    U8          pad_1a0[0x1b0 - 0x1a0];
    struct Unk_LevelFrame* field_1b0;  // +0x1b0 [V] optional moving frame: locators at +0x90 / +0xb0
    U8          pad_1b8[0x480 - 0x1b8];
};
struct Unk_LevelFrame
{
    U8      pad_00[0x90];
    Locator m_loc90;    // +0x90 [V]
    Locator m_locB0;    // +0xb0 [V] used when sub_0c6acc0 succeeds with a negative +0x38 byte [I: other frame]
};
// sizeof(Level) is 0x480: the level manager keeps them in a 512-slot pool [V 0x7a3290].

// ---------------------------------------------------------------------------
// Entity spawner (entity-spawner.cpp, TU 772).  Not polymorphic.  [V] offsets.
// Flag word +0x50 (24 bits used through +0x50 U16 / +0x52 U8; the whole U32 is
// bit-reversed after loading and serialised): see m_flags below.
// ---------------------------------------------------------------------------
struct Unk_LoginChunk                 // node of the login-chunk list ('pNode->m_pNext' [N])
{
    U64             field_00;
    Unk_LoginChunk* m_pNext;          // +0x08 [N]
};
struct Unk_TaskNode;                  // task graph node (g_164a780, TU 848/849)
class EntitySpawner
{
public:
    Locator               m_loc;          // +0x00 [V] local position / rotation ('Local Pos/Quat')
    const char*           m_name;         // +0x20 [V] printed as 'EntitySpawner "%s"'
    StringId32            m_nameId;       // +0x28 [V]
    U32                   pad_2c;
    Unk_ProcessHandleRec* m_hProcess;     // +0x30 [V] spawned process (handle record + id)
    U32                   m_processId;    // +0x38 [V]
    U32                   pad_3c;
    StringId32            m_processType;  // +0x40 [V] 0 = no process ('NOPRC')
    U32                   pad_44;
    const char*           m_artGroup;     // +0x48 [V] printed as 'Art Group'
    // +0x50 flags [V]: 0x2 noAutoBirth, 0x4 killed, 0x8 birthError, 0x10 out of memory,
    // 0x20 dataError, 0x40 [I] spawn requested, 0x80 property 0x351ff562, 0x200 task error,
    // 0x1000 [I] keep process, 0x4000 [I], 0x0800.. bits 11+ spawn argument,
    // 0x10000 property 0xe5d5e502 ('EXCLA' check), 0x20000 / 0x40000 checked against g_181a770.
    // The bits are one 24-bit field: read and written as word + byte [V 0x7964e2, 0x79650a].
    union {
        U32               m_flags;        // +0x50
        struct {
            U32           m_flags24 : 24;
            U8            pad_53;
        };
    };
    U32                   pad_54;
    Level*                m_pLevel;       // +0x58 [V] (a pointer to it before init, 0x7970c0)
    EntitySpawner*        m_pParent;      // +0x60 [V] 'Parent Spawner'
    Unk_EntityDbTable*    m_pProps;       // +0x68 [V] 'Schema Properties'
    void*                 m_pLoginData;   // +0x70 [V] 'Has login data'
    Unk_TaskNode*         m_pTaskNode;    // +0x78 [V] resolved from two properties (0x797000)
    Unk_LoginChunk*       m_pLoginChunks; // +0x80 [V] AddLoginChunk [N]

    Process* GetProcess() const           // inline everywhere (see Unk_ProcessFromHandle)
    {
        // The id is read only once the record is known to be non-NULL [V 0x8789f0].
        // Q14: the record test is repeated by Unk_ProcessFromHandle; the compiler folds it.
        if (m_hProcess == NULL)
            return NULL;
        return Unk_ProcessFromHandle(m_hProcess, m_processId);
    }
};

// Spawner group (entity-spawner-group.cpp, TU 979).  [V] offsets.
struct Unk_SpawnerIdEntry { StringId32 m_id; U32 pad_04; EntitySpawner* m_pSpawner; };
struct Unk_EntitySpawnerGroup
{
    U64                 field_00;       // +0x00 [V] set by sub_095c110
    EntitySpawner**     m_ppSpawners;   // +0x08 [V]
    I32                 m_count;        // +0x10 [V] 'numSpawners < kMaxNumLevelSpawners' (0x800) [N]
    U32                 pad_14;
    Unk_SpawnerIdEntry* m_pById;        // +0x18 [V] sorted by id
    I32                 m_numById;      // +0x20 [V]
};

// ---------------------------------------------------------------------------
// Level manager (level-mgr.cpp, TU 776), pointer at g_1524a70.field_48.  [V] offsets.
// ---------------------------------------------------------------------------
// LevelDef [N: assert function 'LevelDef' in level-def.cpp, the constructor 0x7a3b20].
// Built from "<name>.txt" (LoadTxtFile / ReadTxtFile).  Count member names [N] from the
// asserts 'm_numPackages <= Level::kMaxPackagesPerLevel' etc.; array names [I].
struct LevelDef
{
    explicit LevelDef(const char* pName);   // 0x7a3b20
    const char*  m_pName;               // +0x00 [V]
    StringId32   m_nameId;              // +0x08 [V] StringToStringId(name, true)
    U8           m_flags;               // +0x0c [V] bit 0 = text file read
    U8           pad_0d;
    I16          m_numPackages;         // +0x0e [N] <= 5
    I16          m_numActors;           // +0x10 [N] <= 0xa0 ("actor" and "cutscene" lines)
    I16          m_numCaches;           // +0x12 [N] <= 0x80 ("cache": other level defs)
    I16          m_numModules;          // +0x14 [N] <= 0x40 ("symbol" / "module")
    I16          m_numSoundBanks;       // +0x16 [N] <= 0x100
    I16          m_numParticleModules;  // +0x18 [N] <= 0x80
    I16          m_numLutTables;        // +0x1a [N] <= 8
    U32          pad_1c;
    const char*  m_packages[5];         // +0x20 [V] cached names
    const char** m_actorNames;          // +0x48 [V]
    StringId32*  m_actorIds;            // +0x50 [V]
    const char** m_caches;              // +0x58 [V]
    StringId32*  m_modules;             // +0x60 [V] script module ids
    const char** m_soundBanks;          // +0x68 [V]
    StringId32*  m_particleModules;     // +0x70 [V]
    const char** m_lutTables;           // +0x78 [V]
};
typedef LevelDef Unk_LevelDefEntry;   // earlier name in this header
struct Unk_LevelMgr
{
    Level*              m_pPool;        // +0x000 [V] 512 Level objects (stride 0x480)
    U64                 m_used[8];      // +0x008 [V] one bit per pool slot
    U32                 m_numLevels;    // +0x048 [V]
    U32                 pad_4c;
    Level**             m_ppLevels;     // +0x050 [V]
    U8                  pad_58[0xa0 - 0x58];
    I32                 m_numDefs;      // +0x0a0 [V]
    U32                 pad_a4;
    U64                 field_a8;
    Unk_LevelDefEntry** m_ppDefs;       // +0x0b0 [V] sorted by id (+8)
    U8                  pad_b8[0xd0 - 0xb8];
    StringIdSelection   m_selectedSpawners;   // +0x0d0 [V] spawner-selection.cpp
    U8                  pad_100[0x85264 - 0x100];
    U8                  field_85264;          // +0x85264 [V] set when a spawner gets selected
};

// ---------------------------------------------------------------------------
// Cross-TU functions of this batch (defined in the files named).
// ---------------------------------------------------------------------------
// level.cpp (TU 773)
I32* sub_079d7a0(I32* pOut, const Level* pLevel);
bool            sub_079bb70(const Level* pLevel);                 // state (+0x30) is 7 or 8 [I: loaded]
EntitySpawner*  sub_079d520(const Level* pLevel, StringId32 id);  // spawner by id
I32             sub_079e520(const Level* pLevel);                 // number of load items
I32             sub_079e560(const Level* pLevel);                 // number of loaded items
// level-mgr.cpp (TU 776)
Level*             sub_079f680(const Unk_LevelMgr* pMgr, StringId32 id);   // level by name id
Level*             sub_079f700(const Unk_LevelMgr* pMgr, StringId32 id);   // loaded actor pack by mesh-table id (declared by o55-weap-1 for shell-casing.cpp)
const Unk_LevelDefEntry* sub_079f820(const Unk_LevelMgr* pMgr, StringId32 id); // level def by id
bool               sub_07a0370(const Unk_LevelMgr* pMgr, StringId32 id);   // level present and loaded
EntitySpawner*     sub_07a0730(const Unk_LevelMgr* pMgr, StringId32 id);   // spawner by id (all levels)
Level*             sub_07a3290(const Unk_LevelMgr* pMgr, StringId32 id);   // pool walk by name id
// entity-spawner.cpp (TU 772)
bool            sub_0795780(const EntitySpawner* p);
bool            sub_0795ac0(const EntitySpawner* p);
bool            sub_0795b80(const EntitySpawner* p);
Locator         sub_0795d20(const EntitySpawner* p);
bool            sub_07963e0(const EntitySpawner* p);
void            sub_0796410(EntitySpawner* p, const char* reason);
void            sub_0796520(EntitySpawner* p);
Process*        sub_0796530(EntitySpawner* p, void* pArg, const Locator* pLoc, I16 spawnArg,
                            U32 arg64, U32 arg68);
void            sub_07970c0(EntitySpawner* p);

// entity-spawner-group.cpp (TU 979)
void           sub_095c110(Unk_EntitySpawnerGroup* g, U64 a);
void           sub_095c160(Unk_EntitySpawnerGroup* g);
I32            sub_095c1b0(float timeLimit, Unk_EntitySpawnerGroup* g, bool spawn, bool killAll,
                           U64* pPending, I32 maxSpawns);
void           sub_095c870(Unk_EntitySpawnerGroup* g);
void           sub_095c8d0(Unk_EntitySpawnerGroup* g, U32 kind);
EntitySpawner* sub_095c9e0(const Unk_EntitySpawnerGroup* g, StringId32 id);
I32            sub_095ca60(const Unk_EntitySpawnerGroup* g, StringId32* pOut, I32 max);
I32            sub_095cc50(const Unk_EntitySpawnerGroup* g, StringId32* pOut, U8* pOutChars, I32 max,
                           U8* pChar);
void           sub_095cf00(const Unk_EntitySpawnerGroup* g, I32* pTotal, I32* pReady);
bool           sub_095cfa0(const Unk_EntitySpawnerGroup* g);
// spawner-selection.cpp (TU 782)
struct Unk_DMenu;
struct Unk_DMenuItem;
// Spawner reference read under its own spin lock (callers 0x6eef60, 0x6ef1b0, 0x6f8670).
struct Unk_SpawnerRef
{
    U32               field_00;
    I32               m_type;     // +0x04 [V] 1 = by id
    const StringId32* m_pId;      // +0x08 [V]
    volatile int64_t  m_lock;     // +0x10 [V] 0 free, -1 held
};
EntitySpawner* sub_07a6ad0(Unk_SpawnerRef* pRef);
U32            sub_07a6b60(StringIdSelection* pSel, EntitySpawner** pOut, U32 max);
Unk_DMenuItem* sub_07a6c00(const char* name, const char* subMenuName);
void           sub_07a6c70(Unk_DMenu* pSubMenu);
Unk_DMenuItem* sub_07a7040(const char* name);

// Globals of entity-spawner.cpp (bss 0x16442bd..0x16442f0).
extern U8 g_16442bd;   // [V] cleared by the TU 979 counters
extern U8 g_16442be;   // [V] when set, 0x795b80 also computes the world locator of a rejected spawner
extern U32 g_1773bd0;  // [V] non-zero: no time limit in entity-spawner-group Update (debug option) [I]

// ---------------------------------------------------------------------------
// Callees in other subsystems (provisional declarations; owners in brackets).
// ---------------------------------------------------------------------------
uint32_t sub_0be8910(uint64_t v);   // TU 1381, identity (menu data -> string id) [I]
uint32_t sub_0be8930(uint32_t v);   // TU 1381, identity (string id -> menu data) [I]
// Debug menu (TU 1158, ndlib/debug menus).  Item callbacks get (item, message); 4 = activate [I].
typedef bool (*Unk_DMenuCallback)(Unk_DMenuItem* pItem, I32 msg);
struct Unk_DMenuItem                 // 0xa0 bytes [V operator new]
{
    U8         pad_00[0x50];
    U64        m_data;                // +0x50 [V] user data
    U8         pad_58[0x98 - 0x58];
    Unk_DMenu* m_pSubMenu;            // +0x98 [V] submenu of a submenu item
};
struct Unk_DMenu { U8 pad_00[0xb0]; };   // 0xb0 bytes [V operator new]
void sub_0a2d900(Unk_DMenu* m, const char* name, U32 a, U32 b);                                   // menu ctor
void sub_0a2cdc0(Unk_DMenuItem* it, const char* name, Unk_DMenu* sub, Unk_DMenuCallback cb, U64 a); // submenu item
void sub_0a2c830(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, U64 data, U32 a);      // function item
void sub_0a29930(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, U64 data, U32 a);      // bool item [I]
void sub_0a2da80(Unk_DMenu* m);                     // remove all items [I]
void sub_0a2db80(Unk_DMenu* m, Unk_DMenuItem* it);  // append item [I]
// Appended for catmull-rom-manager.cpp (o55-gspl-1); prototypes as in ss-menu.cpp's local copies.
void sub_0a2dcc0(Unk_DMenu* m, Unk_DMenuItem* it);  // append item
void sub_0a2ae00(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, I32 width,
                 const char* fmt, I32* pValue, U32 a);              // int item (0xc8 bytes)
void sub_0a2b960(Unk_DMenuItem* it, const char* name, Unk_DMenuCallback cb, I32 width,
                 const char* fmt, float* pValue);                   // float item (0xc8 bytes)
void sub_0a2bc70(Unk_DMenuItem* it, float lo, float hi);           // float range
bool sub_0a298a0(Unk_DMenuItem* it, I32 msg);                      // bool item handler [I]
bool sub_0a29e90(Unk_DMenuItem* it, I32 msg) __asm__("_Z11sub_0a29e90P13Unk_DMenuItemiii");                      // int item handler
bool sub_0a2bbd0(Unk_DMenuItem* it, I32 msg) __asm__("_Z11sub_0a2bbd0P13Unk_DMenuItemif");                      // float item handler
// gamelib/state-script (TU 756, recon-state-script): context lookups used for special ids.
// (types aligned with unk/state-script.h, which declares the same functions; recon-ss)
struct SsContext;
class  SsInstance;
SsContext*  sub_0761c10();
SsInstance* sub_07624b0(SsContext* p, I32 a);
void* sub_0c81270(uint64_t size, const Unk_AllocContext* context, uint32_t align);   // TU 1515 operator new (size, context, align)

// entity-spawner.cpp hooks (bss 0x16442c0, 6 slots; set as a block by 0x795690).  Slot
// roles from their call sites [V]; names UNRESOLVED.
struct Unk_SpawnerHooks
{
    const char* (*m_pBirthBlockReason)(const EntitySpawner* p);   // +0x00 0x795780
    bool        (*m_pCanSpawn)(const EntitySpawner* p);           // +0x08 0x795b80
    void*       field_10;                                         // +0x10 not called in this TU
    void        (*m_pOnInit)(EntitySpawner* p);                   // +0x18 0x7970c0
    void        (*m_pOnKill)(EntitySpawner* p);                   // +0x20 0x796410
    void        (*m_pHook28)(EntitySpawner* p);                   // +0x28 0x797750 (args forwarded) [I]
};
// Other entity-spawner.cpp members called from outside.
void            sub_0795680(Unk_SpawnerHooks* pHooks);
void            sub_0795720(EntitySpawner* p);
void            sub_0795690(const Unk_SpawnerHooks* pHooks);
Unk_SpawnerHooks* sub_07956b0();
void            AddLoginChunk(EntitySpawner* p, Unk_LoginChunk* pNode);
StringId32      sub_0795950(const EntitySpawner* p);
bool            sub_0795990(const EntitySpawner* p, StringId32 type);
bool            sub_0796030(const EntitySpawner* p);
Process*        sub_07960d0(const EntitySpawner* p);
class NdGameObject;
NdGameObject*   sub_0796160(const EntitySpawner* p);
U64             sub_07961f0(const EntitySpawner* p);
Unk_Binding     sub_07962e0(const EntitySpawner* p);
NdGameObject*   sub_0796840(const EntitySpawner* p);
Locator         sub_07968d0(const EntitySpawner* p);
Locator         sub_0796a00(const EntitySpawner* p);
void            sub_0796c40(EntitySpawner* p, BoundFrame* pFrame);
BoundFrame      sub_0796fb0(const EntitySpawner* p);
void            sub_0797000(EntitySpawner* p);
struct Unk_DebugPrinter;
void            sub_07972d0(const EntitySpawner* p, Unk_DebugPrinter* pOut);
void            sub_0797720(EntitySpawner* p);
void            sub_0797750(EntitySpawner* p);
void            sub_0797770(const EntitySpawner* p, Unk_BitStream* pStream);
void            sub_0797780(EntitySpawner* p, Unk_BitStream* pStream);

// Text sink with a printf-like virtual at slot +0x28 (spawner dump 0x7972d0).  [V slot]
struct Unk_DebugPrinter
{
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10(); virtual void vf_18();
    virtual void vf_20();
    virtual void Printf(const char* fmt, ...);   // +0x28 [I name]
};

// Callees in TU 818 (owner object of an attached spawner; [I] role "attach target"),
// TU 848/849 (task graph), TU 1279 (g_181a770), TU 757 (state scripts).
class NdGameObject;      // unk/game-object.h (Phase 3d): type record 'NdGameObject' [N]
typedef NdGameObject Unk_AttachObj;   // polymorphic; slot +0x418 takes an attach-point id (NdGameObject::vf_418)
Unk_AttachObj* sub_07dbfd0(Process* p);
bool           sub_07e1300(Unk_AttachObj* pObj, Unk_ProcessSpawnInfo* pInfo);
Unk_Binding    sub_07e5540(Unk_AttachObj* pObj, StringId32 attachId);
Locator        sub_07e5850(Unk_AttachObj* pObj, StringId32 attachId);
extern U8      g_164a780[];   // task graph
Unk_TaskNode*  sub_0834db0(void* pGraph, StringId32 a, StringId32 b);
bool           sub_0837a60(Unk_TaskNode* pNode);   // node active [I] (non-const as defined in task-subnode.cpp)
extern U8      g_181a770[];
bool           sub_0aebb90(void* p);
bool           sub_0aebba0(void* p);
SsInstance*    sub_0764c10(Process* p);
void           sub_07643b0(SsInstance* p, const char* reason);
extern U32     g_164628c;     // type bit index tested against a process type record (+0x20 bitset)
bool           sub_0bec120(TypeFactory* f, uint32_t id);   // TU 1385 type registered

// level-def.cpp (TU 778)
int  ReadTxtFile(LevelDef* p, const char* pText, U64 unused, Unk_Allocator* pAlloc);
bool LoadTxtFile(LevelDef* p, Unk_Allocator* pAlloc);
void sub_07a4c60(const LevelDef* p);
void sub_07a4cf0(const LevelDef* p);
bool sub_07a4d30(const LevelDef* p);
void sub_07a4d80(const LevelDef* p, int priority, bool recurse);
// script-manager.cpp (TU 1372, recon-script) and TU 423.
bool  sub_0bbef90(uint32_t moduleId);
bool  sub_0bbe000(uint32_t moduleId, const Unk_AllocContext* pCtx);   // returns AddModuleRequest result (al) [V]
bool  sub_0bbdd90(uint32_t moduleId, const Unk_AllocContext* pCtx);   // [V] al
void  sub_0bbe3d0(uint32_t moduleId, bool wait);
bool  sub_0bbe9d0(uint32_t moduleId);
struct Unk_ScriptModuleInfo;
Unk_ScriptModuleInfo* sub_0bbed80(uint32_t nameId, bool loadedOnly);
char* sub_03e7420(char* buf, const char* fmt, ...);   // snprintf(buf, 0x100, ...) and returns buf [V]

// game-loading.cpp (TU 770), declared for savemanager.cpp by o55-gsave-2.
bool sub_0791a30();   // 0x0791a30 PlayGo suspended? (g_1643dd0 > 0)

// TU 777 (tu_0777.cpp): string-id value of a 16-byte tag entry, or *pDef [V 0x7a3830].
// Same prototype as spline-tracker.cpp's local copy (o55-ndfx-1).
const StringId32* sub_07a3830(const Unk_ParamEntry* e, const StringId32* pDef);
// TU 777 (tu_0777.cpp): tag entry with key `key` among `count` entries, or NULL (declared for
// catmull-rom-manager.cpp, o55-gspl-1; same prototype as tu_0777.cpp's definition).
const Unk_ParamEntry* sub_07a3700(StringId32 key, I32 count, const Unk_ParamEntry* pEntries);

// nd-dmenu.cpp (TU 1158), appended by o55-gcam-2 (camera-shake.cpp).  Same prototypes as the
// file-local copies in ss-menu.cpp and gesture-menu.cpp.
void sub_0a29510(Unk_DMenuItem* it);                  // separator item (0x90 bytes)
void sub_0a2dcc0(Unk_DMenu* m, Unk_DMenuItem* it);    // append item
bool sub_0a298a0(Unk_DMenuItem* it, I32 msg);         // bool-item callback (passed as Unk_DMenuCallback) [I]
bool sub_0a31880(Unk_DMenuItem* it, I32 msg);         // bool-item callback (passed as Unk_DMenuCallback) [I]

// Appended by o55-greg-1 (gamelib/region/region.cpp, TU 834).  Same prototypes as the definitions.
// TU 777 (tu_0777.cpp): typed tag getters, value or *pDef.
const I32*   sub_07a3730(const Unk_ParamEntry* e, const I32* pDef);
const bool*  sub_07a3770(const Unk_ParamEntry* e, const bool* pDef);
const float* sub_07a3790(const Unk_ParamEntry* e, const float* pDef);
// level.cpp (TU 773) / level-mgr.cpp (TU 776).
void  sub_079dde0(Level* pLevel, Process* pProcess);
void* sub_07a0120(const Unk_LevelMgr* p, StringId32 id);   // region (Unk_Region) by name id, first level that has it
// task-graph-mgr.cpp (TU 848) on g_164a780; roles [I] from region.cpp 0x8064d0.
bool  sub_0835a10(void* pGraph, StringId32 nodeId, StringId32 value);
bool  sub_08359e0(void* pGraph, StringId32 nodeId);

// level.cpp, declared by o55-nav-5 (platform-control.cpp calls it); same prototype as the definition.
struct Unk_FindNavMeshParams;   // unk/nav.h
void sub_0799390(Level* pLevel, Unk_FindNavMeshParams* pParams);

// load-registry.cpp (TU 771): add a level name to a want-load name set unless present.  Called by
// task-graph-mgr.cpp 0x8356f0 (o55-gspl-2); same prototype as the definition.
struct Unk_NameSet;
bool sub_07935f0(Unk_NameSet* s, const char* name, bool display);

// level.cpp, declared by o55-nav-6 (action-pack.cpp destructor returns cover packs to the level's
// cover pool); same prototype as the definition (the pointer travels as a 32-bit value).
void sub_0799b60(Level* pLevel, const void* p);

// game-loading.cpp, load-registry.cpp and level-mgr.cpp functions called by task-subnode.cpp
// (TU 849); declared by o55-gtask-1 with the same prototypes as the definitions.
struct Unk_LoadRegistry;
struct Unk_LoadRegionQuery;   // load-registry.cpp (file-local layout)
struct Unk_Region;
bool sub_078dba0(const char* name);                                    // game-loading.cpp
void sub_0791110(const char* pMovie);                                  // game-loading.cpp, 0x791110
bool sub_078dcf0(const char* suffix);                                  // game-loading.cpp
void SwitchToSPLevel(const char* pWorldLevel, const char* pNext);      // game-loading.cpp [N]
bool sub_07917a0(const char* name);                                    // game-loading.cpp
void sub_0793b20(Unk_LoadRegistry* r, const Unk_LoadRegionQuery* q, Unk_WantLoadList* pList, I32 maxOut,
                 const Unk_Region** pOut);                             // load-registry.cpp
void sub_0794ab0(Unk_LoadRegistry* r, const char* name, bool keepPersistent);
void sub_0794cd0(Unk_LoadRegistry* r);                                 // load-registry.cpp
bool sub_07a0450(const Unk_LevelMgr* p, StringId32 id);                // level-mgr.cpp

// level.cpp (TU 773): feature-database registry of a level (at most 8).  Declared for
// feature-db.cpp (o55-gfeat-1); same prototypes as the definitions.
void sub_0799530(Level* pLevel, void* pFeatureDb);   // add ('Out of featuredb slots')
void sub_0799580(Level* pLevel, void* pFeatureDb);   // remove (swap with the last)

// Debug menu (TU 1158) number items with range / step pairs passed by address (o55-rnd-3,
// ssr.cpp).  The ctor copies range to +0xa8/+0xac and steps to +0xb0/+0xb4 [V 0xa2bacb];
// items are 0xc8 bytes [V operator new at 0xb111c4].
struct Unk_DMenuFloatPair { float m_0; float m_1; };
struct Unk_DMenuIntPair   { I32 m_0; I32 m_1; };
void sub_0a2ba30(Unk_DMenuItem* it, const char* name, float* pValue, const Unk_DMenuFloatPair* pRange,
                 const Unk_DMenuFloatPair* pSteps);   // 0xa2ba30 float item, format '%6.2f'
void sub_0a2aed0(Unk_DMenuItem* it, const char* name, I32* pValue, const Unk_DMenuIntPair* pRange,
                 const Unk_DMenuIntPair* pSteps);     // 0xa2aed0 int item

// ---- used by cutscene/nd-cutscene-loader.cpp (TU 976; o55-gcut-1); definitions in load-registry.cpp,
// level.cpp and level-mgr.cpp (same signatures as there) ----
void        AddActorWantLoad(Unk_LoadRegistry* r, const WantLoadInfo* pInfo);   // 0x794480 [N]
void        sub_0794650(Unk_LoadRegistry* r, const WantLoadInfo* pInfo);        // 0x794650 add level want-load
bool        sub_079e6e0(const Level* pLevel);                                   // 0x79e6e0 status is a loading status
const char* sub_07a3600(const Unk_LevelMgr* p);                                 // 0x7a3600 name of the loading level
// Same prototypes as the local copies in ss-menu.cpp (o55-rnd-3, ambient-shadows.cpp).
void sub_0a29830(Unk_DMenuItem* it, const char* name, bool* pValue);   // 0xa29830 bool item (0xa0 bytes)
void sub_0a2bce0(Unk_DMenuItem* it, float step, float fineStep);      // 0xa2bce0 float steps [I]
// Appended by o55-gmisc-1 (nav-game-util.cpp): same prototype as the local copies in ss-menu.cpp.
void sub_0a29510(Unk_DMenuItem* it);   // 0xa29510 separator item (0x90 bytes)
// Appended by render-29 (render/dev/menu-selectgeo.cpp): the int-item handler reads a third
// argument, the new value, and returns the value [V abi 0xa29e90: rdi, esi, edx; callers
// 0xae3aba / 0xae3e4b return its eax].  The two-argument declaration above is kept for its users.
// a3: ecx, which 0xae3d50 preserves across an assert call and passes on; not read by the
// handler itself [abi].  UNRESOLVED role.
I32 sub_0a29e90(Unk_DMenuItem* it, I32 msg, I32 value, I32 a3);   // 0xa29e90
// Appended by render-47 (render/dev/menu-selectgeo.cpp): enum item constructor (0xc0 bytes).
// pEntries: {name, value} pairs ending with a NULL name [V 0xae34e4..0xae3511], stored at +0xb8;
// cb at +0x90; data at +0x50 (m_data, the value's address); a at +0x48; b (stack) at +0x98
// [V 0xa29d86..0xa29db1].  Roles of a / b UNRESOLVED (menu-selectgeo passes 0, 0).
void sub_0a29d30(Unk_DMenuItem* it, const char* name, const void* pEntries, Unk_DMenuCallback cb,
                 U64 data, U32 a, U64 b);   // 0xa29d30
// Appended by render-47 (gamelib/render/dev/dmenu-render.cpp).
// Base destructor of the menu item classes (nd-dmenu.cpp); the item classes of dmenu-render.cpp
// tail-call it from their D1 and call it before operator delete in their D0 [V 0x8c0d70, 0x8c0d80].
void sub_0a28c60(Unk_DMenuItem* it);   // 0xa28c60
// The float-item handler also takes the new value in xmm0 and returns a float in xmm0 [V 0xa2bbee
// stores xmm0 for msg 4; 0xa2bc59 converts its result to float; caller 0x8b4740 forwards xmm0 and
// returns the handler's xmm0].  The two-argument declaration above is kept for its users.
float sub_0a2bbd0(Unk_DMenuItem* it, I32 msg, float value);   // 0xa2bbd0

// ---- render-48 (gamelib/render/dev/dmenu-render.cpp) ----
// nd-dmenu.cpp (TU 1158): bool-item handler for an int flag (fog menu items) [abi: rdi, esi].
bool sub_0a317e0(Unk_DMenuItem* it, I32 msg);   // 0xa317e0
// render-48, TU 1276 (src/unsorted/tu_1276.cpp): nd-dmenu.cpp (TU 1158) helpers it calls.
// Draw text at (x, y) scaled by the menu scale (0x1525108) [V 0xa28780]; rdi / rsi not read.
void     sub_0a28780(void* pCtx, uint32_t color, const char* text, float x, float y);
// The same with a style flag (rdx, read by the callee 0xbada70 [I]); rdi / rsi / rdx not read
// directly [V 0xa287b0].
void     sub_0a287b0(void* pCtx, uint32_t color, uint32_t style, const char* text, float x, float y);
// The view of an item: its cached +0x78, else the first parent (+0x30) that has one (then
// cached); +0xb0 of the result is the selected item [V 0xa28d60].  Type UNRESOLVED.
uint8_t* sub_0a28d60(Unk_DMenuItem* it);
struct Unk_172e1b0;   // unk/dmenu.h
void     sub_0a28840(Unk_172e1b0* pOut, double value);   // writes '"<path>" = %f' [V 0xa28840]
void     sub_0a2ce30(Unk_DMenuItem* it);   // destructor of the submenu item class [I] (0xa2ce30)
extern const char* g_15250f0;   // nd-dmenu.cpp .data: separator text drawn after item names [V]

// ---- render-45 ----
// level.cpp (TU 773) 0x799dd0, same prototype as the definition: the value stored under `id` in
// the region grid cell of a world position (render-settings.cpp passes 0x89335b6e and reads a
// {Unk_Region**, I32 count} list from it).
const void* sub_0799dd0(const Level* pLevel, const Unk_Vec4* pPosWs, U32 id);
// ---- end render-45 ----
// ---- render-42 (lensflare.cpp, TU 1167) ----
// level.cpp 0x798fb0 (request unload); also declared locally in load-registry.cpp / level-mgr.cpp.
void sub_0798fb0(Level* pLevel);
// nd-dmenu.cpp (TU 1158) text item (0x98 bytes): pTextFn at +0x90, color at +0x58, text at +0x50
// (m_data) [V 0xa29600]; lensflare.cpp 0xa42532 passes a function returning m_data.
void sub_0a29600(Unk_DMenuItem* it, const char* (*pTextFn)(const Unk_DMenuItem*), U32 color, const char* text);
// ---- end render-42 ----
// ---- render-58 (particle.cpp, TU 914) ----
// level-mgr.cpp 0x7a2e10, same prototype as the definition; particle.cpp 0x8ccbb5 calls it on
// g_1524a70.field_48 while the manager's field_f10 countdown runs.
void sub_07a2e10(Unk_LevelMgr* p);
// ---- end render-58 ----
// Appended by o55-gunk-6 (tu_0702.cpp): nd-dmenu.cpp (TU 1158).  Same prototype as gesture-menu.cpp's
// local copy; debug-selection.cpp calls it "insert first" [I].
void sub_0a2dc80(Unk_DMenu* m, Unk_DMenuItem* it);   // 0xa2dc80 add item [I]
// Appended by o55-glib-2 (nd-actor-viewer.cpp): nd-dmenu.cpp (TU 1158) text item, same prototype as
// debug-selection.cpp's local copy [V abi 0xa29670: rdi, rsi, edx, rcx]; and level-mgr.cpp (TU 776).
void sub_0a29670(Unk_DMenuItem* it, const char* text, U32 color, void* a);   // 0xa29670 text item (0x98 bytes)
void sub_07a0610(Unk_LevelMgr* p, bool quick);                              // 0x7a0610 as defined in level-mgr.cpp
// Appended by o55-ndanim-21 (anim-overlay-debugger.cpp menu subclasses): nd-dmenu.cpp (TU 1158).
void sub_0a2d980(Unk_DMenu* m);               // 0xa2d980 menu base destructor (tail-called by the D1 slots 0x9c4330/0x9c43b0) [V]
void sub_0a2e050(Unk_DMenu* m, int32_t msg);  // 0xa2e050 menu base slot 3 (message), tail-called by 0x9c4360/0x9c43e0; return not used [V abi rdi, esi]

// game-loading.cpp, menu progress read by TU 383 (0x31eb5b and 0x3256be).
void GetProgressForMenu(const char* setName, const char* suffix, float* pProgress, float* pEta);
void sub_0791780(uint32_t* pA, uint32_t* pB);

void GetMovieProgressForMenu(const char* chunks, float* progress, float* seconds); // [V 0x348ef8] result unused
bool sub_078de70(); // [V] game-loading.cpp, 0x323f16

void sub_078d9f0(const char* name);
void sub_078db40(const char* suffix);
bool sub_078e000(const char* name);

// ---- BEGIN ov-net-1 (net-event-player.cpp, TU 455) ----
// level-mgr.cpp (TU 776), defined at 0x7a05b0 (also declared in unk/player-menu.h).  Called on
// g_1524a70.field_48 with DC name strings and true by net-event-player.cpp 0x438ed0.
void sub_07a05b0(Unk_LevelMgr* p, const char* name, bool b);   // 0x7a05b0
// ---- END ov-net-1 ----
