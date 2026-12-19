// nd-prop-control.cpp
//
// TU 784, 50 functions, 0x007a80a0 .. 0x007aaea3.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-prop-control.cpp
//
// Prop control of a game object (vtable vt_14dc160, 6 slots): the list of props
// (attached child objects) a game object spawns from DC "prop set" / "prop" maps and
// from its spawner's properties, plus the props given to it at run time.  Each list
// entry keeps a handle to the spawned prop process and its definition.  The owner is
// the game object whose handle is stored at +0x48; sub_0088740 (t1ps4 prop-control.cpp,
// TU 90; assert text 'pSelf' in nd-prop-control.h) resolves it.
//
// Names: Init, DeterminePropCapacity, BuildPropSpawnList, AddPropToSpawnList,
// SpawnPropFromDefinition, GiveProp, SetRagdollIgnore (__FUNCTION__ strings); member
// names m_storedProps, m_size, m_allocSize, kNumSpots-style texts from assert expressions.
// Everything else is sub_ / Unk_ / INFERRED.
//
#include "unk/nd-prop-spawn.h"
#include "unk/assert.h"
#include "unk/game-object.h"
#include "unk/level.h"
#include "unk/script.h"
#include "unk/startup.h"   // sub_0c84610 / sub_0c84a70 (msg.cpp)
#include "unk/anim-layer.h"       // GetLocator (attach-system.cpp)
#include "unk/gamelib-script.h"  // sub_0a053b0 (attach-system.cpp)
#include <stdio.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/nd-prop-control.cpp";
static const char s_listFile[] = ".\\corelib/containers/list-array.h";

// ---------------------------------------------------------------------------
// Types
// ---------------------------------------------------------------------------

// DC prop definition (value of the prop map 0x6d97f76f).  Only the fields read here.
struct Unk_PropDef
{
    Locator     m_loc;       // +0x00 [V] copied into the spawn arguments (+0x20)
    const char* field_20;    // +0x20 [V] second name, compared with name ids by sub_07a9710
    U32         m_type;      // +0x28 [V] copied into the entry (+0x18); 1 = ragdoll-ignored kind [I]
    U32         pad_2c;
    const char* m_name;      // +0x30 [V] StringToStringId(m_name, true) compared with name ids
    U8          pad_38[0x14];
    U32         field_4c;    // +0x4c [V] spawn argument +0x5c
    U32         m_attachId;  // +0x50 [V] attach point on the owner; spawn argument +0x58
    U32         field_54;    // +0x54 [V] spawn argument +0x70
    U32         m_animId;
    U32         m_flags;     // +0x5c [V] bit 2: not spawned by sub_07a8840; bit 1: tint (sub_0acf9a0)
    U32         field_60;    // [V 0x7a92c0] type 1, argument +0x78
    U32         pad_64;
    U64         field_68;    // +0x68 [V] spawn argument +0x68
    U32         field_70;    // [V 0x7a92c0] type 1, argument +0x7c
    float       m_blend[2];  // +0x74 [V] passed to NdAttachableObject::sub_07d4ba0
    I32         m_blendA;    // +0x7c [V]
    I32         m_blendB;    // +0x80 [V]
};

// Arguments of Unk_PropControl::vf_28, built on the stack by SpawnPropFromDefinition.  [V offsets]
struct Unk_PropSpawnArgs
{
    Locator               m_loc;        // +0x00 locator of the owner's attach point (identity if none)
    Locator               m_defLoc;     // +0x20 Unk_PropDef::m_loc
    Unk_ProcessHandleRec* m_pOwnerRec;  // +0x40
    U32                   m_ownerId;    // +0x48
    U32                   pad_4c;
    U32                   m_id;         // +0x50 vf_10(name id)
    U32                   m_uniqueId;   // +0x54 sub_0be8750(id of the +0x20 name, counter) or 0
    U32                   m_attachId;   // +0x58
    U32                   field_5c;     // +0x5c
    U8                    field_60;     // +0x60 1
    U8                    pad_61[4];
    U8                    m_slot;       // +0x65 0xff (g_115ae20)
    U8                    pad_66[2];
    U64                   field_68;     // +0x68
    U32                   field_70;     // +0x70
    U8                    field_74;     // +0x74 0
    U8                    pad_75[3];
    U32                   field_78;
    U32                   field_7c;
};

// DC prop set (value of the prop-set map 0xd6888d82).  [V: DeterminePropCapacity]
struct Unk_PropSet
{
    I32         m_count;     // +0x00 [V]
    U32         pad_04;
    const U32*  m_propIds;   // +0x08 [V] keys into the prop map
};

// One entry of the prop list, 0x28 bytes (index * 5 * 8).  [V]
struct Unk_PropEntry
{
    I32                m_serial;   // +0x00 [V] from g_1644480, wraps around skipping -1
    U32                pad_04;
    Unk_ProcessHandle  m_hProp;    // +0x08 [V] spawned prop process
    U32                m_type;     // +0x18 [V] Unk_PropDef::m_type (or the type given to GiveProp)
    U32                pad_1c;
    const Unk_PropDef* m_pDef;     // +0x20 [V]
};

// Object at NdGameObject +0x160, notified when a prop is attached or detached.  [V: slots
// +0x28 / +0x30 called with (prop process, definition)]  Name UNRESOLVED.
class Unk_PropOwnerIface
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10();
    virtual void vf_18(); virtual void vf_20();
    virtual void vf_28(Process* pProp, const Unk_PropDef* pDef);   // +0x28 prop attached [I]
    virtual void vf_30(Process* pProp, const Unk_PropDef* pDef);   // +0x30 prop detached [I]
};

// Ragdoll (format string "Telling JointedBody @ 0x%.8X to ignore %d props").  Only slot +0x28
// is used; its result goes to ragdoll.cpp sub_09406c0.  [V]
class Unk_JointedBody
{
public:
    virtual void vf_00(); virtual void vf_08(); virtual void vf_10();
    virtual void vf_18(); virtual void vf_20();
    virtual void* vf_28();
};

class Unk_PropControl
{
public:
    Unk_PropControl();                                             // 0x7a80a0
    virtual ~Unk_PropControl();                                    // +0x00 D1 0x7a80d0, +0x08 D0 0x7a80f0
    virtual U32        vf_10(U32 value);                           // +0x10 0x7aaea0 returns value
    virtual StringId32 vf_18(const Unk_SpawnInfo_14ed1f0* pInfo);  // +0x18 0x7a8690 spawner prop-set id
    virtual bool       vf_20(U32 type);                            // +0x20 0x7aa1a0 type == 1
    virtual Process*   vf_28(const Unk_PropDef* pDef, const struct Unk_PropSpawnArgs* pArgs); // +0x28 0x7a92c0 spawn one prop [V: 0x7a8980]

    void      sub_07a8100(const void* pSource);
    bool      Init(Process* pOwner, const Unk_SpawnInfo_14ed1f0* pInfo, I32 extraCapacity);
    I32       DeterminePropCapacity(const Unk_SpawnInfo_14ed1f0* pInfo, const Unk_DcMap* pPropSetsMap,
                                    const Unk_DcMap* pPropMap);
    void      BuildPropSpawnList(const Unk_SpawnInfo_14ed1f0* pInfo, const Unk_DcMap* pPropSetsMap,
                                 const Unk_DcMap* pPropMap);      // 0x7a83d0
    void      sub_07a8670(intptr_t delta, uintptr_t lo, uintptr_t hi);
    void      AddPropToSpawnList(const Unk_PropDef* pProp);
    void      sub_07a8840();
    Process*  SpawnPropFromDefinition(const Unk_PropDef* pDef);   // 0x7a8980
    void      sub_07a8c90();
    void      sub_07a8d80(StringId32 nameId);
    void      sub_07a8e50(Unk_PropEntry* pEntry);
    void      sub_07a8eb0(StringId32 nameId);
    void      sub_07a8f30(Unk_PropEntry* pEntry);
    void      sub_07a9000(StringId32 nameId);
    void      sub_07a9080(Unk_PropEntry* pEntry);
    void      sub_07a9160(StringId32 nameId);
    void      sub_07a91e0(Unk_PropEntry* pEntry);
    I32       sub_07a96d0(U32 type) const;
    I32       sub_07a9710(StringId32 nameId);                     // 0x7a9710
    Process*  sub_07a9990(I32 index) const;
    Unk_ProcessHandle sub_07a9a30(I32 index) const;
    U32       sub_07a9a60(I32 index) const;
    const Unk_PropDef* sub_07a9a80(I32 index) const;
    I32       GiveProp(Process* pProp, U32 type);
    I32       GiveProp(Process* pProp, const Unk_PropDef* pDef);
    void      sub_07a9e30(I32 index);
    void      sub_07aa040(Process* pProp);
    void      SetRagdollIgnore(Unk_JointedBody* pBody);
    void      sub_07aa430();
    void      sub_07aa5d0(U32 value);
    StringId32 sub_07aa7a0(U32 type) const;
    void      sub_07aa800(U32 type);
    void      sub_07aa930(U32 type);
    void      sub_07aaa10(U32 type);
    void      sub_07aaaf0(U32 type);
    void      sub_07aabd0(StringId32 nameId);
    void      sub_07aad80(StringId32 nameId);
    void      sub_07aadc0(StringId32 nameId);
    void      sub_07aae00(StringId32 nameId);
    I32       sub_07aae40(I32 index) const;
    I32       sub_07aae60(I32 serial) const;

    Unk_PropEntry* Begin() const { return m_pData; }
    // Q14: the size is loaded before the data pointer wherever End() is re-read (0x7a8eb0).
    Unk_PropEntry* End() const   { return m_size + m_pData; }
    bool IsFull() const          { return m_size == m_allocSize; }     // 'm_storedProps.IsFull()' [N]
    void PushBack(const Unk_PropEntry& e)                              // list-array.h line 0xc4 [N]
    {
        RECON_ASSERTF(m_size < m_allocSize, "m_size < m_allocSize", s_listFile, "PushBack", 0xc4,
                      "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", m_size, m_allocSize);
        m_pData[m_size] = e;
        m_size++;
    }
    void Erase(Unk_PropEntry* pos)       // INFERRED: ListArray erase, inlined (shifts the tail down)
    {
        for (Unk_PropEntry* p = pos + 1; p != End(); ++p)
            p[-1] = *p;
        m_size--;
    }

    U32            m_numSets;     // +0x08 [V] number of prop-set ids
    U32            m_setIds[8];   // +0x0c [V] (Init appends while m_numSets <= 7)
    U32            field_2c;      // +0x2c UNRESOLVED (never touched in this TU)
    I32            m_capacity;    // +0x30 [V]
    U32            pad_34;
    // m_storedProps (ListArray<Unk_PropEntry>) [N: assert text]
    U32            m_size;        // +0x38 [N]
    U32            m_allocSize;   // +0x3c [N]
    Unk_PropEntry* m_pData;       // +0x40 [V]
    Unk_ProcessHandleRec* m_pOwnerRec;   // +0x48 [V] owner handle
    U32            m_ownerId;     // +0x50 [V]
    U32            field_54;      // +0x54 not covered by the constructor stores
};

struct Unk_PropSetIdSource              // INFERRED: object read by sub_07a8100
{
    U8  pad_000[0x630];
    U32 m_numSets;      // +0x630 [V]
    U32 m_setIds[8];    // +0x634 [V]
};

// ---------------------------------------------------------------------------
// Callees (provisional declarations; owners in other TUs)
// ---------------------------------------------------------------------------
// t1ps4 prop-control.cpp (TU 90): owner game object of a prop control (assert 'pSelf'). [V]
NdGameObject* sub_0088740(const Unk_PropControl* pCtrl);
// process-critical-section.cpp (TU 1215)
struct Unk_ScopedProcessWriteLock
{
    bool m_locked;
    Unk_ScopedProcessWriteLock(const char* file, int line, const char* func);   // 0xa76a80
    ~Unk_ScopedProcessWriteLock();                                              // 0xa76c10
};
void*  sub_07e0050(Process* pObj);                    // nd-game-object.cpp: draw control (+0x148)
void   sub_0acf9a0(void* pDrawControl, U32 id, I32 index);   // draw-control.cpp [I]
void*  sub_07e3df0(NdGameObject* pObj);
void*  sub_07dea90(Process* pObj);
void   sub_0ad0350(void* pDrawControl, I32 index);    // TU ~1300: per-mesh flag, -1 = all [I]
void   sub_0ad0450(void* pDrawControl, I32 index);    // TU ~1300: per-mesh flag, -1 = all [I]
bool   sub_08e4250();                                 // havok-base.cpp: physics world present [I]
void   sub_09406c0(void* pRagdollData, void* pCompositeBody);   // ragdoll.cpp
uint32_t sub_0be8750(uint32_t seed, int value, bool flag);       // tu_1381.cpp
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);   // tu_1205.cpp send now

struct Unk_PropGlobals                 // g_167b120; only byte +4 is read here
{
    U32 field_00;
    U8  m_noProps;     // +0x04 [V] non-zero: prop controls spawn nothing [I]
};
extern Unk_PropGlobals g_167b120;
extern I32 g_1644480;                  // prop entry serial counter [V]
extern I32 g_152066c;                  // counter passed to sub_0be8750 [V]

// ---------------------------------------------------------------------------
// Local helpers (INFERRED; the image inlines them)
// ---------------------------------------------------------------------------
static inline I32 Unk_NextPropSerial()
{
    I32 serial = g_1644480;
    I32 next = serial + 1;
    g_1644480 = (next == -1) ? 0 : next;
    return serial;
}

// Handle liveness test without the access hooks.
static inline bool Unk_PropHandleAlive(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    Process* p = h.m_pRec->m_pProcess;
    return p != NULL && p->field_8c == h.m_id;
}

static inline Process* Unk_PropProcess(const Unk_PropEntry* e)
{
    return Unk_ProcessFromHandle(e->m_hProp.m_pRec, e->m_hProp.m_id);
}

static inline Unk_ProcessHandle Unk_HandleOf(Process* p)
{
    Unk_ProcessHandle h;
    h.m_pRec = p ? p->m_pHandle : NULL;
    h.m_id = p ? p->field_8c : 0;
    return h;
}

static inline Unk_PropOwnerIface* Unk_OwnerIface(NdGameObject* pSelf)
{
    return (Unk_PropOwnerIface*)pSelf->field_160;
}

// ---------------------------------------------------------------------------
// Functions
// ---------------------------------------------------------------------------

// @func 0x007a80a0
Unk_PropControl::Unk_PropControl()
{
    m_numSets = 0;
    m_capacity = 0;
    m_size = 0;
    m_allocSize = 0;
    m_pData = NULL;
    m_pOwnerRec = NULL;
    m_ownerId = 0;
}

// @func 0x007a80f0 sym=_ZN15Unk_PropControlD0Ev
// @func 0x007a80d0 sym=_ZN15Unk_PropControlD2Ev
Unk_PropControl::~Unk_PropControl()
{
    m_size = 0;   // ListArray destructor [I]
}

// @func 0x007a8100
void Unk_PropControl::sub_07a8100(const void* pSource)
{
    const Unk_PropSetIdSource* s = (const Unk_PropSetIdSource*)pSource;
    // The eight set IDs form one 32-byte block.
    __builtin_memcpy(m_setIds, s->m_setIds, sizeof(m_setIds));
    m_numSets = s->m_numSets;
}

// @func 0x007a8120
bool Unk_PropControl::Init(Process* pOwner, const Unk_SpawnInfo_14ed1f0* pInfo, I32 extraCapacity)
{
    m_pOwnerRec = pOwner ? pOwner->m_pHandle : NULL;
    m_ownerId = pOwner ? pOwner->field_8c : 0;

    StringId32 setId = vf_18(pInfo);
    if (setId != 0 && m_numSets <= 7)
        m_setIds[m_numSets++] = setId;

    const Unk_DcMap* pPropSetsMap = (const Unk_DcMap*)LookupPointerOrDefault(0xd6888d82, NULL);
    const Unk_DcMap* pPropMap = (const Unk_DcMap*)LookupPointerOrDefault(0x6d97f76f, NULL);
    if (!(pPropSetsMap && pPropMap))
    {
        RECON_ASSERT_FAIL("pPropSetsMap && pPropMap", s_file, "Init", "", 0x64);
        m_capacity = 0;
    }
    else if (g_167b120.m_noProps)
    {
        m_capacity = 0;
    }
    else
    {
        I32 cap = DeterminePropCapacity(pInfo, pPropSetsMap, pPropMap) + extraCapacity;
        m_capacity = cap;
        if (cap != 0)
        {
            m_size = 0;
            m_allocSize = cap;
            m_pData = new Unk_PropEntry[cap];
            BuildPropSpawnList(pInfo, pPropSetsMap, pPropMap);
        }
    }
    return true;
}

// @func 0x007a8260
I32 Unk_PropControl::DeterminePropCapacity(const Unk_SpawnInfo_14ed1f0* pInfo,
                                           const Unk_DcMap* pPropSetsMap, const Unk_DcMap* pPropMap)
{
    RECON_ASSERT(pPropSetsMap && pPropMap, "pPropSetsMap && pPropMap", s_file,
                 "DeterminePropCapacity", 0x91);

    I32 count = 0;
    for (U32 i = 0; i < m_numSets; i++)
    {
        const Unk_PropSet* pSet = (const Unk_PropSet*)sub_0bc4820(pPropSetsMap, m_setIds[i]);
        if (pSet)
        {
            for (I64 j = 0; j < pSet->m_count; j++)
            {
                const Unk_PropDef* const* pp =
                    (const Unk_PropDef* const*)sub_0bc4820(pPropMap, pSet->m_propIds[j]);
                if (pp)
                    count += (*pp != NULL);
            }
        }
    }

    // Spawner properties: every 'prop' record (key 0xa33da1fc) names one more prop.
    EntitySpawner* pSpawner = (EntitySpawner*)pInfo->field_58;
    if (pSpawner)
    {
        Unk_EntityDbTable* pProps = pSpawner->m_pProps;
        if (pProps)
        {
            for (Unk_EntityDbRecord* r = sub_079eae0(pProps, 0xa33da1fc);
                 r != sub_079eb30(pProps) && r->m_key == 0xa33da1fc; r++)
            {
                StringId32 id = 0;
                if (r->m_pValue)
                {
                    // Q14: Align the local to match its stack slot.
                    alignas(8) StringId32 def = 0;
                    id = sub_079eba0(r->m_pValue, &def);
                }
                const Unk_PropDef* const* pp = (const Unk_PropDef* const*)sub_0bc4820(pPropMap, id);
                if (pp)
                    count += (*pp != NULL);
            }
        }
    }
    return count;
}

// Adds every prop of the prop sets and of the spawner's 'prop' records (0xa33da1fc).  The
// "not found" messages pass "" for every argument, so the id printed is garbage [V].
// @func 0x007a83d0
void Unk_PropControl::BuildPropSpawnList(const Unk_SpawnInfo_14ed1f0* pInfo,
                                         const Unk_DcMap* pPropSetsMap, const Unk_DcMap* pPropMap)
{
    RECON_ASSERT(sub_0088740(this), "pOwner", s_file, "BuildPropSpawnList", 0xc4);
    RECON_ASSERT(pPropSetsMap && pPropMap, "pPropSetsMap && pPropMap", s_file,
                 "BuildPropSpawnList", 0xc5);

    bool anyType1 = false;   // computed but never used [V]
    for (U32 i = 0; i < m_numSets; i++)
    {
        const Unk_PropSet* pSet = (const Unk_PropSet*)sub_0bc4820(pPropSetsMap, m_setIds[i]);
        if (!pSet)
        {
            sub_0c84610(6);
            sub_0c84a70("Prop Set '%s' (0x%.8X) not found\n", "");
            continue;
        }
        for (I64 j = 0; j < pSet->m_count; j++)
        {
            const Unk_PropDef* const* pp =
                (const Unk_PropDef* const*)sub_0bc4820(pPropMap, pSet->m_propIds[j]);
            if (pp && *pp)
            {
                AddPropToSpawnList(*pp);
                anyType1 = anyType1 || (*pp)->m_type == 1;
            }
            else
            {
                sub_0c84610(6);
                sub_0c84a70("Prop '%s' (0x%.8X) not found\n", "");
            }
        }
    }

    EntitySpawner* pSpawner = (EntitySpawner*)pInfo->field_58;
    if (pSpawner)
    {
        Unk_EntityDbTable* pProps = pSpawner->m_pProps;
        if (pProps)
        {
            for (Unk_EntityDbRecord* r = sub_079eae0(pProps, 0xa33da1fc);
                 r != sub_079eb30(pProps) && r->m_key == 0xa33da1fc; r++)
            {
                StringId32 id = 0;
                if (r->m_pValue)
                {
                    StringId32 def = 0;
                    id = sub_079eba0(r->m_pValue, &def);
                }
                const Unk_PropDef* const* pp = (const Unk_PropDef* const*)sub_0bc4820(pPropMap, id);
                if (pp && *pp)
                {
                    AddPropToSpawnList(*pp);
                    anyType1 = anyType1 || (*pp)->m_type == 1;
                }
                else
                {
                    sub_0c84610(6);
                    sub_0c84a70("Prop '%s' not found\n", "");
                }
            }
        }
    }
    (void)anyType1;
}

// Relocation of the entry array.  [I]
// @func 0x007a8670
void Unk_PropControl::sub_07a8670(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    uintptr_t p = (uintptr_t)m_pData;
    if (p < hi && p >= lo && p != 0)
        m_pData = (Unk_PropEntry*)(p + delta);
}

// Prop-set id named by the spawner property 0x2a34f70a.  [V]
// @func 0x007a8690
StringId32 Unk_PropControl::vf_18(const Unk_SpawnInfo_14ed1f0* pInfo)
{
    EntitySpawner* pSpawner = (EntitySpawner*)pInfo->field_58;
    if (pSpawner)
    {
        if (const Unk_EntityDbTable* pProps = pSpawner->m_pProps)
        {
            const char* def = NULL;
            if (const Unk_EntityDbValue* v = sub_079ea80(pProps, 0x2a34f70a))
            {
                if (const char* s = sub_079ebd0(v, &def))
                    return StringToStringId(s, true);
            }
        }
    }
    return 0;
}

// @func 0x007a86f0
void Unk_PropControl::AddPropToSpawnList(const Unk_PropDef* pProp)
{
    RECON_ASSERT(pProp, "pProp", s_file, "AddPropToSpawnList", 0x307);

    Unk_PropEntry e;
    e.m_serial = Unk_NextPropSerial();
    e.m_hProp.m_pRec = NULL;
    e.m_hProp.m_id = 0;
    if (IsFull())
    {
        sub_0c84610(6);
        sub_0c84a70("Too many props for this configuration. Rejecting prop.\n");
        return;
    }
    e.m_type = pProp->m_type;
    e.m_pDef = pProp;
    PushBack(e);
}

// Spawn every listed prop; entries that fail to spawn are removed.  The spawned prop
// takes the owner's process flag 0x40000.  [V]
// @func 0x007a8840
void Unk_PropControl::sub_07a8840()
{
    if (g_167b120.m_noProps)
        return;

    NdGameObject* pSelf = sub_0088740(this);
    U32 ownerBit = pSelf ? (pSelf->m_flags >> 18) & 1 : 0;

    for (Unk_PropEntry* e = Begin(); e != End();)
    {
        Unk_PropEntry* next = e + 1;
        if (e->m_pDef && !(e->m_pDef->m_flags & 4))
        {
            Process* p = SpawnPropFromDefinition(e->m_pDef);
            if (p == NULL)
            {
                Erase(e);
                continue;
            }
            p->m_flags = (p->m_flags & ~0x40000u) | (ownerBit << 18);
            e->m_hProp = Unk_HandleOf(p);
        }
        e = next;
    }
}

// Spawn one prop: fill the spawn arguments (owner, ids, locator of the owner's attach
// point), spawn through vf_28, then set flags, blend, level and tint.  [V]
// @func 0x007a8980
Process* Unk_PropControl::SpawnPropFromDefinition(const Unk_PropDef* pDef)
{
    RECON_ASSERT(pDef, "pProp", s_file, "SpawnPropFromDefinition", 0x324);

    Unk_PropSpawnArgs args;
    memset(&args, 0, sizeof(args));   // INFERRED: the original leaves the padding uninitialised
    args.m_loc.m_pos.m = _mm_setzero_ps();
    args.m_loc.m_rot.m = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    args.m_slot = g_115ae20.m_value;
    args.m_ownerId = m_ownerId;
    args.m_pOwnerRec = m_pOwnerRec;
    args.m_id = vf_10(StringToStringId(pDef->m_name, true));
    args.field_5c = pDef->field_4c;
    args.m_attachId = pDef->m_attachId;
    args.m_defLoc = pDef->m_loc;
    args.field_60 = 1;
    U32 uniqueId = 0;
    if (pDef && pDef->field_20[0])
        uniqueId = sub_0be8750(StringToStringId(pDef->field_20, false), g_152066c++, true);
    args.m_uniqueId = uniqueId;
    args.field_70 = pDef->field_54;
    args.field_68 = pDef->field_68;

    NdGameObject* pOwner = sub_0088740(this);
    if (void* attach = sub_07e3df0(pOwner))
    {
        U8 idx = 0xff;
        if (sub_0a053b0(attach, &idx, pDef->m_attachId))
            args.m_loc = GetLocator(attach, idx);
    }

    Process* p = vf_28(pDef, &args);
    if (!p)
    {
        sub_0c84610(6);
        sub_0c84a70("Failed to spawn prop \"%s\"\n", "");
        return NULL;
    }
    if (U8* pData = (U8*)sub_07dea90(p))
        *pData |= 4;
    if (pDef->m_blendA && pDef->m_blendB)
        ((NdAttachableObject*)p)->sub_07d4ba0(pDef->m_blendA, pDef->m_blendB, pDef->m_blend[0], pDef->m_blend[1]);
    if (!p->m_pLevel)
    {
        // The owner handle is dereferenced without the id check [V].
        Process* owner = m_pOwnerRec->m_pProcess;
        if (g_177157c | g_177157b)
            CheckProcessAccessConflict(owner);
        if (g_177157d)
            RecordProcessAccess(owner, "", 0, "");
        __builtin_ia32_lfence();
        owner->field_46 = 1;
        __builtin_ia32_sfence();
        sub_0a7f3f0(p, owner->m_pLevel);
    }
    if (pDef->m_flags & 2)
        sub_0acf9a0(sub_07e0050(p), args.m_id, -1);
    if (pOwner->m_flags & 0x40000)
        p->m_flags |= 0x40000;
    return p;
}

// Kill every prop and empty the control.  [V]
// @func 0x007a8c90
void Unk_PropControl::sub_07a8c90()
{
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (Process* p = Unk_PropProcess(e))
            sub_0a7f5b0(p);
    }
    m_size = 0;
    m_numSets = 0;
    m_pOwnerRec = NULL;
    m_ownerId = 0;
}

// Respawn the prop with this name if it is not alive.  [V]
// @func 0x007a8d80
void Unk_PropControl::sub_07a8d80(StringId32 nameId)
{
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (e->m_pDef && StringToStringId(e->m_pDef->m_name, true) == nameId)
        {
            if (!Unk_PropHandleAlive(e->m_hProp) && e->m_pDef)
            {
                if (Process* p = SpawnPropFromDefinition(e->m_pDef))
                {
                    e->m_hProp = Unk_HandleOf(p);
                }
            }
            return;
        }
    }
}

// @func 0x007a8e50
void Unk_PropControl::sub_07a8e50(Unk_PropEntry* e)
{
    if (!Unk_PropHandleAlive(e->m_hProp) && e->m_pDef)
    {
        if (Process* p = SpawnPropFromDefinition(e->m_pDef))
        {
            e->m_hProp = Unk_HandleOf(p);
        }
    }
}

// @func 0x007a8eb0
void Unk_PropControl::sub_07a8eb0(StringId32 nameId)
{
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (e->m_pDef && StringToStringId(e->m_pDef->m_name, true) == nameId)
        {
            sub_07a8f30(e);
            return;
        }
    }
}

// Detach (notify the owner) and kill the prop of an entry.  [V]
// @func 0x007a8f30
void Unk_PropControl::sub_07a8f30(Unk_PropEntry* e)
{
    Process* p = Unk_PropProcess(e);
    if (!p)
        return;
    NdGameObject* pSelf = sub_0088740(this);
    if (pSelf && Unk_OwnerIface(pSelf))
        Unk_OwnerIface(pSelf)->vf_30(p, e->m_pDef);
    sub_0a7f5b0(p);
}

// @func 0x007a9000
void Unk_PropControl::sub_07a9000(StringId32 nameId)
{
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (e->m_pDef && StringToStringId(e->m_pDef->m_name, true) == nameId)
        {
            sub_07a9080(e);
            return;
        }
    }
}

// Detach the prop of an entry and apply sub_0ad0350(-1) to its draw control (hide [I]).
// @func 0x007a9080
void Unk_PropControl::sub_07a9080(Unk_PropEntry* e)
{
    Process* p = Unk_PropProcess(e);
    if (!p)
        return;
    NdGameObject* pSelf = sub_0088740(this);
    if (pSelf && Unk_OwnerIface(pSelf))
        Unk_OwnerIface(pSelf)->vf_30(p, e->m_pDef);
    sub_0ad0350(sub_07e0050(p), -1);
}

// @func 0x007a9160
void Unk_PropControl::sub_07a9160(StringId32 nameId)
{
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (e->m_pDef && StringToStringId(e->m_pDef->m_name, true) == nameId)
        {
            sub_07a91e0(e);
            return;
        }
    }
}

// Re-attach the prop of an entry and apply sub_0ad0450(-1) to its draw control (show [I]).
// @func 0x007a91e0
void Unk_PropControl::sub_07a91e0(Unk_PropEntry* e)
{
    Process* p = Unk_PropProcess(e);
    if (!p)
        return;
    NdGameObject* pSelf = sub_0088740(this);
    if (pSelf && Unk_OwnerIface(pSelf))
        Unk_OwnerIface(pSelf)->vf_28(p, e->m_pDef);
    sub_0ad0450(sub_07e0050(p), -1);
}

// Index of the first entry of a type, or -1.  [V]
// @func 0x007a96d0
I32 Unk_PropControl::sub_07a96d0(U32 type) const
{
    I32 i = 0;
    for (Unk_PropEntry* e = Begin(); e != End(); ++e, ++i)
    {
        if (e->m_type == type)
            return i;
    }
    return -1;
}

// INFERRED: index of the entry whose prop answers to nameId: the definition's +0x20 name,
// the prop's reply to event 0x2408dcdc (type not checked [V]), its slot +0x260, or its
// reply to event 0x3c757360; -1 when none.
// @func 0x007a9710
I32 Unk_PropControl::sub_07a9710(StringId32 nameId)
{
    if (m_size == 0)
        return -1;
    I32 index = 0;
    for (Unk_PropEntry* e = Begin(); e != End(); ++e, ++index)
    {
        if (e->m_pDef && StringToStringId(e->m_pDef->field_20, true) == nameId)
            return index;
        Process* p = Unk_PropProcess(e);
        if (!p)
            continue;
        Unk_BoxedValue r, p0, p1, p2, p3;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0x2408dcdc, p->m_pHandle, p->field_8c, &p0, &p1, &p2, &p3);
        if ((U32)r.m_value == nameId)
            return index;
        if (((NdGameObject*)p)->vf_260() == nameId)
            return index;
        Unk_BoxedValue q, q0, q1, q2, q3;
        q0.m_value = 0; q0.m_type = 0;
        q1.m_value = 0; q1.m_type = 0;
        q2.m_value = 0; q2.m_type = 0;
        q3.m_value = 0; q3.m_type = 0;
        sub_0a71ca0(&q, NULL, 0, 0x3c757360, p->m_pHandle, p->field_8c, &q0, &q1, &q2, &q3);
        if (q.m_type != 0 && (U32)q.m_value == nameId)
            return index;
    }
    return -1;
}

// @func 0x007a9990
Process* Unk_PropControl::sub_07a9990(I32 index) const
{
    if (index < 0 || (U32)index >= m_size)
        return NULL;
    const Unk_PropEntry* e = &m_pData[(U32)index];
    return Unk_ProcessFromHandle(e->m_hProp);
}

// @func 0x007a9a30
Unk_ProcessHandle Unk_PropControl::sub_07a9a30(I32 index) const
{
    Unk_ProcessHandle h;
    h.m_id = 0;   // cleared too [V 0x7a9a30]
    h.m_pRec = NULL;
    if (index >= 0 && (U32)index < m_size)
        h = m_pData[(U32)index].m_hProp;
    return h;
}

// @func 0x007a9a60
U32 Unk_PropControl::sub_07a9a60(I32 index) const
{
    if (index >= 0 && m_size > (U32)index)
        return m_pData[(U32)index].m_type;
    return 0;
}

// @func 0x007a9a80
const Unk_PropDef* Unk_PropControl::sub_07a9a80(I32 index) const
{
    if (index >= 0 && m_size > (U32)index)
        return m_pData[(U32)index].m_pDef;
    return NULL;
}

// Store an already spawned prop with an explicit type.  Returns the entry serial or -1.
// @func 0x007a9aa0 sym=_ZN15Unk_PropControl8GivePropEP7Processj
I32 Unk_PropControl::GiveProp(Process* pProp, U32 type)
{
    RECON_ASSERTF(!IsFull(), "!m_storedProps.IsFull()", s_file, "GiveProp", 0x269,
                  "Gave prop '%s' with full inventory", pProp->vf_30());
    if (IsFull())
        return -1;

    Unk_PropEntry e;
    e.m_serial = Unk_NextPropSerial();
    e.m_hProp = Unk_HandleOf(pProp);
    e.m_type = type;
    e.m_pDef = NULL;
    PushBack(e);

    NdGameObject* pSelf = sub_0088740(this);
    if (pSelf && pProp && Unk_OwnerIface(pSelf))
        // UNRESOLVED: the original leaves rdx (the definition) unset here.
        Unk_OwnerIface(pSelf)->vf_28(pProp, NULL);
    return e.m_serial;
}

// Store an already spawned prop with its definition.  Returns the entry serial or -1.
// @func 0x007a9c60 sym=_ZN15Unk_PropControl8GivePropEP7ProcessPK11Unk_PropDef
I32 Unk_PropControl::GiveProp(Process* pProp, const Unk_PropDef* pDef)
{
    RECON_ASSERTF(!IsFull(), "!m_storedProps.IsFull()", s_file, "GiveProp", 0x27f,
                  "Gave prop '%s' with full inventory", pProp->vf_30());
    if (IsFull())
        return -1;

    Unk_PropEntry e;
    e.m_serial = Unk_NextPropSerial();
    e.m_type = pDef->m_type;
    e.m_hProp = Unk_HandleOf(pProp);
    e.m_pDef = pDef;
    PushBack(e);

    NdGameObject* pSelf = sub_0088740(this);
    if (pSelf && pProp && Unk_OwnerIface(pSelf))
        Unk_OwnerIface(pSelf)->vf_28(pProp, pDef);
    return e.m_serial;
}

// Remove an entry (detach notification, the prop itself stays alive).  [V]
// @func 0x007a9e30
void Unk_PropControl::sub_07a9e30(I32 index)
{
    if (index < 0 || (U32)index >= m_size)
        return;
    Unk_PropEntry* e = &m_pData[index];
    NdGameObject* pSelf = sub_0088740(this);
    if (pSelf)
    {
        Unk_PropOwnerIface* pIface = Unk_OwnerIface(pSelf);
        if (pIface && Unk_PropProcess(e))
            pIface->vf_30(Unk_PropProcess(e), e->m_pDef);
    }
    Erase(&m_pData[index]);
}

// Remove the entry of a prop process (detach notification).  [V]
// @func 0x007aa040
void Unk_PropControl::sub_07aa040(Process* pProp)
{
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (Unk_PropProcess(e) == pProp)
        {
            NdGameObject* pSelf = sub_0088740(this);
            if (pSelf && pProp && Unk_OwnerIface(pSelf))
                Unk_OwnerIface(pSelf)->vf_30(pProp, e->m_pDef);
            Erase(e);
            return;
        }
    }
}

// @func 0x007aa1a0
bool Unk_PropControl::vf_20(U32 type)
{
    return type == 1;
}

// Debug print with a fixed format; the text is formatted into a stack buffer and dropped.
// UNRESOLVED: the second register argument is never written by the caller.
// @func 0x007aa380
static void sub_07aa380(NdGameObject* pSelf, void* unused, ...)
{
    // Q14: Declare the argument list first to match the stack layout.
    va_list args;
    char buf[0x400];
    va_start(args, unused);
    vsprintf(buf, "Telling JointedBody @ 0x%.8X to ignore %d props\n", args);
    va_end(args);
}

// @func 0x007aa1b0
void Unk_PropControl::SetRagdollIgnore(Unk_JointedBody* pBody)
{
    if (!sub_08e4250())
        return;

    U32 ignoreCount = 0;
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
        ignoreCount += !vf_20(e->m_type);

    sub_07aa380(sub_0088740(this), NULL, pBody, ignoreCount);
    RECON_ASSERT(ignoreCount < 32, "ignoreCount < 32", s_file, "SetRagdollIgnore", 0x2d6);

    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (vf_20(e->m_type))
            continue;
        Unk_ScopedProcessWriteLock lock("", 0, "");
        if (Process* p = Unk_PropProcess(e))
            sub_09406c0(pBody->vf_28(), ((NdGameObject*)p)->field_210);
    }
}

// Send event 0x267b0136 (no arguments) to every type-1 prop.  [V]
// @func 0x007aa430
void Unk_PropControl::sub_07aa430()
{
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (e->m_type != 1)
            continue;
        Unk_ProcessHandle h = Unk_HandleOf(Unk_PropProcess(e));
        Unk_BoxedValue r, p0, p1, p2, p3;
        p0.m_value = 0; p0.m_type = 0;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0x267b0136, h.m_pRec, h.m_id, &p0, &p1, &p2, &p3);
    }
}

// Send event 0x6f7bf7a7 with one integer argument to every type-1 prop.  [V]
// @func 0x007aa5d0
void Unk_PropControl::sub_07aa5d0(U32 value)
{
    for (Unk_PropEntry* e = Begin(); e != End(); ++e)
    {
        if (e->m_type != 1)
            continue;
        Unk_ProcessHandle h = Unk_HandleOf(Unk_PropProcess(e));
        Unk_BoxedValue r, p0, p1, p2, p3;
        *(U32*)&p0.m_value = value;   // only the low dword is written [V]
        p0.m_type = 2;
        p1.m_value = 0; p1.m_type = 0;
        p2.m_value = 0; p2.m_type = 0;
        p3.m_value = 0; p3.m_type = 0;
        sub_0a71ca0(&r, NULL, 0, 0x6f7bf7a7, h.m_pRec, h.m_id, &p0, &p1, &p2, &p3);
    }
}

// Object with a name string at +0x20 (role UNRESOLVED).
struct Unk_NamedAt20
{
    U8          pad_00[0x20];
    const char* m_name;   // +0x20 [V]
};

// Unique id derived from a name, or the default.  No callers in the image.  [V]
// @func 0x007aa760
U32 sub_07aa760(const Unk_NamedAt20* p, U32 def)
{
    if (p && p->m_name[0] != '\0')
        return sub_0be8750(StringToStringId(p->m_name, false), g_152066c++, true);
    return def;
}

// Name id of the first prop of a type, or 0.  [V]
// @func 0x007aa7a0
StringId32 Unk_PropControl::sub_07aa7a0(U32 type) const
{
    I32 index = sub_07a96d0(type);
    // Q14: the lookup of sub_07a9a80 written out; the bound test is in the other order here.
    const Unk_PropDef* pDef = NULL;
    if (index >= 0 && (U32)index < m_size)
        pDef = m_pData[(U32)index].m_pDef;
    if (pDef)
        return StringToStringId(pDef->m_name, true);
    return 0;
}

// sub_07a8d80 for the name of the first prop of a type.  [V]
// @func 0x007aa800
void Unk_PropControl::sub_07aa800(U32 type)
{
    sub_07a8d80(sub_07aa7a0(type));
}

// @func 0x007aa930
void Unk_PropControl::sub_07aa930(U32 type)
{
    sub_07a8eb0(sub_07aa7a0(type));
}

// @func 0x007aaa10
void Unk_PropControl::sub_07aaa10(U32 type)
{
    sub_07a9000(sub_07aa7a0(type));
}

// @func 0x007aaaf0
void Unk_PropControl::sub_07aaaf0(U32 type)
{
    sub_07a9160(sub_07aa7a0(type));
}

// Respawn a prop by name; a prop not in the list is added from the prop map first.  [V]
// @func 0x007aabd0
void Unk_PropControl::sub_07aabd0(StringId32 nameId)
{
    I32 index = sub_07a9710(nameId);
    if (index < 0)
    {
        if (IsFull())
            return;
        const Unk_DcMap* pPropMap = (const Unk_DcMap*)LookupPointerOrDefault(0x6d97f76f, NULL);
        if (!pPropMap)
            return;
        const Unk_PropDef* const* pp = (const Unk_PropDef* const*)sub_0bc4820(pPropMap, nameId);
        if (!pp || !*pp)
            return;
        const Unk_PropDef* pDef = *pp;
        Unk_PropEntry e;
        e.m_serial = Unk_NextPropSerial();
        e.m_hProp.m_pRec = NULL;
        e.m_hProp.m_id = 0;
        e.m_type = pDef->m_type;
        e.m_pDef = pDef;
        PushBack(e);
        index = m_size - 1;
        if (index < 0)
            return;
    }
    sub_07a8e50(&m_pData[index]);
}

// @func 0x007aad80
void Unk_PropControl::sub_07aad80(StringId32 nameId)
{
    I32 index = sub_07a9710(nameId);
    if (index >= 0)
        sub_07a8f30(&m_pData[(U32)index]);   // Q14: zero-extended index (mov eax, eax)
}

// @func 0x007aadc0
void Unk_PropControl::sub_07aadc0(StringId32 nameId)
{
    I32 index = sub_07a9710(nameId);
    if (index >= 0)
        sub_07a9080(&m_pData[(U32)index]);   // Q14: zero-extended index (mov eax, eax)
}

// @func 0x007aae00
void Unk_PropControl::sub_07aae00(StringId32 nameId)
{
    I32 index = sub_07a9710(nameId);
    if (index >= 0)
        sub_07a91e0(&m_pData[(U32)index]);   // Q14: zero-extended index (mov eax, eax)
}

// Serial of an entry, or -1.  [V]
// @func 0x007aae40
I32 Unk_PropControl::sub_07aae40(I32 index) const
{
    if (index >= 0 && m_size > (U32)index)
        return m_pData[(U32)index].m_serial;
    return -1;
}

// Index of the entry with a serial, or -1.  [V]
// @func 0x007aae60
I32 Unk_PropControl::sub_07aae60(I32 serial) const
{
    I32 i = 0;
    for (Unk_PropEntry* e = Begin(); e != End(); ++i, ++e)
    {
        if (e->m_serial == serial)
            return i;
    }
    return -1;
}

// @func 0x007aaea0
U32 Unk_PropControl::vf_10(U32 value)
{
    return value;
}

// @func 0x007a92c0
Process* Unk_PropControl::vf_28(const Unk_PropDef* pDef, const Unk_PropSpawnArgs* pArgs)
{
    // SpawnPropInternal [N assert function]. Types 1 and 2 use a private copy of the arguments.
    RECON_ASSERT(pDef, "pProp", s_file, "SpawnPropInternal", 0x1b7);
    auto* owner = sub_0088740(this);
    Process* prop;
    switch (pDef->m_type) {
    case 1:
    case 2: {
        Unk_PropSpawnArgs args;
        args.m_loc = pArgs->m_loc;
        args.m_defLoc = pArgs->m_defLoc;
        args.m_pOwnerRec = pArgs->m_pOwnerRec;
        args.m_ownerId = pArgs->m_ownerId;
        args.m_id = pArgs->m_id;
        args.m_uniqueId = pArgs->m_uniqueId;
        args.m_attachId = pArgs->m_attachId;
        args.field_5c = pArgs->field_5c;
        args.field_60 = pArgs->field_60;
        __builtin_memset(args.pad_61, 0, sizeof(args.pad_61));
        args.m_slot = g_115ae20.m_value;
        args.field_68 = pDef->field_68;
        args.field_70 = 0;
        args.field_74 = 0;
        if (pDef->m_type == 1) {
            args.field_78 = pDef->field_60;
            args.field_7c = pDef->field_70;
            prop = sub_07d3b10(&args, 0xe5a1dfe0);
        } else {
            prop = sub_07d3b10(&args, 0xb6fad87b);
        }
        break;
    }
    case 3:
        prop = sub_07d3b10(const_cast<Unk_PropSpawnArgs*>(pArgs), 0x7c248cc7);
        break;
    default:
        prop = sub_07d3b70(const_cast<Unk_PropSpawnArgs*>(pArgs));
        if (prop && pDef->m_animId) {
            Unk_SsAnimateParams anim;
            anim.m_animId = pDef->m_animId;
            auto* sender = Unk_ProcessFromHandle(m_pOwnerRec, m_ownerId);
            Unk_BoxedValue result, param, empty = {};
            param.m_type = 15;
            sub_0becb40(reinterpret_cast<void**>(&param.m_value), &anim);
            sub_0a71ca0(&result, sender ? sender->m_pHandle : nullptr, sender ? sender->field_8c : 0,
                        0x09a3f435, prop->m_pHandle, prop->field_8c, &param, &empty, &empty, &empty);
        }
        break;
    }
    if (owner && prop && Unk_OwnerIface(owner))
        Unk_OwnerIface(owner)->vf_28(prop, pDef);
    return prop;
}
