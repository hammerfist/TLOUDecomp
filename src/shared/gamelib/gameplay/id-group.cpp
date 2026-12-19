// id-group.cpp
//
// TU 791, 82 functions, 0x007b3020 .. 0x007b7145.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/id-group.cpp
//
// What it is: script-visible groups of ids (string ids or 64-bit values).
//   * A static group is a symbol array found with LookupPointerOrDefault(groupId).
//   * DynamicIdGroup (type 0xecf7206f) is a Process holding up to 36 ids; longer groups
//     chain further DynamicIdGroups as first children.  Its user id is the group id.
//   * OrphanedIdGroup (type 0x4676089a) is a DynamicIdGroup created by a script
//     (group-create / group-clone); it dies with its owner process and can be shaped
//     as a 1-3D array (SetDimensions).
//   * A group can also come from the game interface (slot +0xa8 of g_1524a70.field_00).
// Unk_IdGroupRef wraps the three sources behind one list interface; the script natives
// build one on the stack per call.  Writing to a static group first copies it into a
// DynamicIdGroup with the same id.
//
// Names with image evidence: DynamicIdGroup, OrphanedIdGroup (type registration
// strings), SetDimensions (assert function name), the $script:: native names
// (registration records).  Everything else is sub_/Unk_/INFERRED.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/gamelib-script.h"
#include "unk/ndlib-util.h"

void* operator new(size_t size);
inline void* operator new(size_t, void* p) noexcept { return p; }

// ---- callees outside this TU (roles INFERRED) ----
void       sub_0a6ef30(Process* p, const char* name);           // process-tree.cpp: set the debug name
StringId32 sub_0be8750(StringId32 base, I32 index, bool flag);  // id of "<base><index>"

static const StringId32 kDynamicIdGroupType  = 0xecf7206f;   // SID("DynamicIdGroup") [I]
static const StringId32 kOrphanedIdGroupType = 0x4676089a;   // SID("OrphanedIdGroup") [I]
static const U32        kGroupCapacity       = 36;

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/id-group.cpp";

// ---------------------------------------------------------------------------
// Id list interface (slots: dtor, dtor, Count, Get).  Implemented by Unk_IdGroupRef
// (vtable 0x14dcd30) and by the objects returned by the game interface slot +0xa8.
// ---------------------------------------------------------------------------
class Unk_IdList
{
public:
    virtual ~Unk_IdList() {}
    virtual U32 Count() = 0;
    virtual U64 Get(U32 i) = 0;
};

// Static group: symbol array value (LookupPointerOrDefault) [V layout].
struct Unk_SymbolArray
{
    U32  m_count;   // +0x00
    U32  pad_04;
    U64* m_items;   // +0x08
};

class DynamicIdGroup;
class OrphanedIdGroup;

// Spawn info of the group processes (vtable 0x14dcdb0, no overrides).  0xa8 bytes.
struct Unk_IdGroupSpawnInfo : public Unk_SpawnInfo_14ed1f0
{
    Unk_IdGroupSpawnInfo(StringId32 type, Process* pParent, StringId32 userId, Unk_IdList* pSource,
                         U32 start, U32 count)
        : Unk_SpawnInfo_14ed1f0(type, pParent)
    {
        m_userId = userId;
        m_pSource = pSource;
        m_start = start;
        m_count = count;
    }
    StringId32  m_userId;    // +0x90 user id of the new group (0: chained part)
    U32         pad_94;
    Unk_IdList* m_pSource;   // +0x98 ids to copy
    U32         m_start;     // +0xa0 first source index
    U32         m_count;     // +0xa4 preset count (SetDimensions)
};

// ---------------------------------------------------------------------------
// DynamicIdGroup (vtable 0x14dca10, 0x200 bytes).
// ---------------------------------------------------------------------------
class __attribute__((aligned(32))) DynamicIdGroup : public Process
{
public:
    DynamicIdGroup();
    virtual ~DynamicIdGroup();
    virtual I32 vf_60(Unk_ProcessSpawnInfo* pInfo);
    virtual U32 vf_80();

    void Reset()
    {
        m_count = 0;
        memset(m_items, 0, sizeof(m_items));
    }
    void Kill()
    {
        ChangeParentProcess(NULL);
        sub_0a7f5b0(this);
    }
    void CopyFrom(Unk_IdList* pSource, U32 start)
    {
        const U32 total = pSource->Count();
        if (total <= start)
            return;
        U32 n = total - start;
        if (n > kGroupCapacity)
            n = kGroupCapacity;
        for (U32 k = 0; k < n; k++)
            m_items[k] = pSource->Get(start + k);
        start += n;
        m_count = n;
        if (start < total) {
            Unk_IdGroupSpawnInfo info(kDynamicIdGroupType, this, 0, pSource, start, 0);
            sub_0a80bb0(&info, NULL);
        }
    }

    void            sub_07b3420(Unk_IdList* pSource, U32 start);
    DynamicIdGroup* sub_07b35c0();
    const DynamicIdGroup* sub_07b35d0() const;
    void            sub_07b35e0();
    U32             sub_07b3610();
    U64             sub_07b3640(U32 i, U32 base);
    U64             sub_07b36b0(U32 i);
    void            sub_07b3720(U32 i, U32 base, U64 value);
    void            sub_07b3790(U32 i, U64 value);
    bool            sub_07b3800(U64 id);
    bool            sub_07b3900(DynamicIdGroup* pNode, U64 id, U32 index);
    void            sub_07b3b00(DynamicIdGroup* pNode, U32 index);
    bool            sub_07b3c00(U32 i);
    bool            sub_07b3c80(DynamicIdGroup* pRoot, U32 i, U32 base);
    void            sub_07b3d70();

    DynamicIdGroup* Next() const { return (DynamicIdGroup*)sub_0a7dd00(this); }
    U32 Total() const
    {
        U32 n = 0;
        for (const DynamicIdGroup* g = this; g; g = g->Next())
            n += g->m_count;
        return n;
    }
    // Part holding element i; the local index goes to *pLocal.
    DynamicIdGroup* Find(U32 i, U32* pLocal)
    {
        DynamicIdGroup* g = this;
        U32 base = 0;
        U32 local = i;
        while (local >= g->m_count) {
            DynamicIdGroup* n = g->Next();
            if (!n)
                return NULL;
            base += g->m_count;
            g = n;
            local = i - base;
        }
        *pLocal = local;
        return g;
    }
    U64 At(U32 i)
    {
        U32 local;
        DynamicIdGroup* g = Find(i, &local);
        return g ? g->m_items[(I32)local] : 0;
    }

    U32 m_count;                    // +0x0c8 ids in this part
    U32 pad_cc;
    U64 m_items[kGroupCapacity];    // +0x0d0
};

// ---------------------------------------------------------------------------
// OrphanedIdGroup (vtable 0x14dcba0, 0x220 bytes).
// ---------------------------------------------------------------------------
class OrphanedIdGroup : public DynamicIdGroup
{
public:
    OrphanedIdGroup();
    virtual I32  vf_60(Unk_ProcessSpawnInfo* pInfo);
    virtual void ProcessUpdate();

    void SetDimensions(U32 width, U32 height, U32 depth);
    I32  sub_07b43b0(U32 x, U32 y, U32 z) const;

    Unk_ProcessHandle     m_owner;       // +0x1f0 owner process of the creating script
    U32                   m_width;       // +0x200
    U32                   m_height;      // +0x204
    U32                   m_depth;       // +0x208
};

Unk_TypeRecord g_1644d98;   // DynamicIdGroup
Unk_TypeRecord g_1644e28;   // OrphanedIdGroup
I32            g_1644d60;   // group-create counter

// ---------------------------------------------------------------------------
// Unk_IdGroupRef (vtable 0x14dcd30, 0x28 bytes): one group id resolved to its source.
// ---------------------------------------------------------------------------
class Unk_IdGroupRef : public Unk_IdList
{
public:
    Unk_IdGroupRef(StringId32 id);
    // The script natives pass pIdOut pointing at an 8-byte, 8-aligned local that is never
    // read back (rbp-0x40 style slots, not rbp-0x3c); only its low dword is written here.
    // UNRESOLVED: the type of that local (written as U64 at the call sites).
    Unk_IdGroupRef(ScriptArgIterator* pIter, StringId32* pIdOut);
    virtual ~Unk_IdGroupRef();
    virtual U32 Count();
    virtual U64 Get(U32 i);

    bool IsValid() const;
    bool sub_07b46b0(U64 id);
    bool sub_07b4790(U64 id);
    bool sub_07b48b0(U64 id, U32 index);
    bool sub_07b49e0(U32 index);
    void sub_07b4b10();
    void sub_07b4b60();
    OrphanedIdGroup*       sub_07b4cb0();
    const OrphanedIdGroup* sub_07b4cf0() const;

    void Resolve(StringId32 id)
    {
        typedef Unk_IdList* (*Unk_GroupFn)(Unk_GameIface*, StringId32);
        Unk_GameIface* pGame = g_1524a70.field_00;
        Unk_IdList* pExt = ((Unk_GroupFn)(*(void***)pGame)[0xa8 / 8])(pGame, id);
        if (pExt) {
            m_pExternal = pExt;
            return;
        }
        Process* p = sub_0a7a3d0(&g_1769bb0, id);
        if (p && Unk_TypeRecordIsA(p->field_38, &g_1644d98)) {
            m_pGroup = (DynamicIdGroup*)p;
            return;
        }
        m_pGroup = NULL;
        m_pArray = (Unk_SymbolArray*)LookupPointerOrDefault(id, NULL);
    }
    // Writable group: a static group is first copied into a DynamicIdGroup.
    DynamicIdGroup* MakeDynamic()
    {
        if (m_pArray) {
            Unk_IdGroupSpawnInfo info(kDynamicIdGroupType, g_1769bb0.field_a8, m_id, this, 0, 0);
            m_pGroup = (DynamicIdGroup*)sub_0a80bb0(&info, NULL);
            if (m_pGroup)
                m_pArray = NULL;
            return m_pGroup;
        }
        return m_pGroup;
    }
    U32 InlineCount()
    {
        if (m_pExternal)
            return m_pExternal->Count();
        if (m_pGroup)
            return m_pGroup->Total();
        return m_pArray ? m_pArray->m_count : 0;
    }
    U64 InlineGet(U32 i)
    {
        if (m_pExternal)
            return m_pExternal->Get(i);
        if (m_pGroup)
            return m_pGroup->At(i);
        if (m_pArray && i < m_pArray->m_count)
            return m_pArray->m_items[i];
        return 0;
    }
    OrphanedIdGroup* Array()
    {
        if (m_pGroup && sub_0bebb00(m_pGroup->field_38, kOrphanedIdGroupType))
            return (OrphanedIdGroup*)m_pGroup;
        return NULL;
    }

    StringId32       m_id;          // +0x08
    U32              pad_0c;
    Unk_SymbolArray* m_pArray;      // +0x10 static group
    DynamicIdGroup*  m_pGroup;      // +0x18 dynamic group
    Unk_IdList*      m_pExternal;   // +0x20 group of the game interface
};

// ---------------------------------------------------------------------------
// Script observer: kills the dynamic group of a script group id when the script
// side drops it (slot +0x20, vtable 0x14dcd60).  Base declaration copied from
// nd-effect-control.cpp (vtable 0x14f2430).
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg &o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char *file, uint32_t line, const char *func, uint32_t key);
    virtual ~Unk_ScriptObserver() {}   // INFERRED: empty inline here (D1 0x7b3020 is a bare ret)
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, uint64_t c, uint64_t d, uint64_t e);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver *m_next;    // +0x08 ring link
    Unk_ScriptObserver *m_prev;    // +0x10
    uint32_t            m_key;     // +0x18 0 = global ring
    const char         *m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};
void sub_0bba720(Unk_ScriptObserver *obs);   // RegisterObserver

class Unk_IdGroupObserver : public Unk_ScriptObserver
{
public:
    // INFERRED: in the image the base construction is inlined (key 0x372cf7e, file "").
    Unk_IdGroupObserver() : Unk_ScriptObserver("", 0, "", 0x372cf7e) {}
    virtual ~Unk_IdGroupObserver();
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
};

Unk_IdGroupObserver g_1644d68;

Unk_ScriptNativeRecord g_1644eb8, g_1644ed0, g_1644ee8, g_1644f00, g_1644f18, g_1644f30,
    g_1644f48, g_1644f60, g_1644f78, g_1644f90, g_1644fa8, g_1644fc0, g_1644fd8, g_1644ff0,
    g_1645008, g_1645020, g_1645038, g_1645050, g_1645068, g_1645080, g_1645098, g_16450b0,
    g_16450c8, g_16450e0, g_16450f8, g_1645110;

// @func 0x007b3020 sym=_ZN19Unk_IdGroupObserverD2Ev
// @func 0x007b6ac0 sym=_ZN19Unk_IdGroupObserverD0Ev
Unk_IdGroupObserver::~Unk_IdGroupObserver()
{
}

// @func 0x007b3030 sym=_ZL22DynamicIdGroup_FactoryPvS_
// Name: DB 'DynamicIdGroup::$TypeFactory' [string-evidence: type record].
static void* DynamicIdGroup_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(DynamicIdGroup));
    return new (b) DynamicIdGroup();
}

// @func 0x007b30d0 sym=_Z11sub_07b30d0P7Process
// Checked downcast.
DynamicIdGroup* sub_07b30d0(Process* p)
{
    DynamicIdGroup* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_1644d98))
        r = (DynamicIdGroup*)p;
    return r;
}

// @func 0x007b3110 sym=_Z11sub_07b3110PK7Process
// Const overload of sub_07b30d0.
const DynamicIdGroup* sub_07b3110(const Process* p)
{
    const DynamicIdGroup* r = NULL;
    if (p && Unk_TypeRecordIsA(p->field_38, &g_1644d98))
        r = (const DynamicIdGroup*)p;
    return r;
}

// @func 0x007b3150 sym=_ZN14DynamicIdGroupC2Ev
DynamicIdGroup::DynamicIdGroup()
{
    Reset();
}

// @func 0x007b31d0 sym=_ZN14DynamicIdGroupD2Ev
// @func 0x007b31f0 sym=_ZN14DynamicIdGroupD0Ev
DynamicIdGroup::~DynamicIdGroup()
{
    m_count = 0;
}

// @func 0x007b3230
// Init: copy the source list of the spawn info (spawning chained parts as needed),
// take the user id and disable updates.
I32 DynamicIdGroup::vf_60(Unk_ProcessSpawnInfo* pInfo0)
{
    Unk_IdGroupSpawnInfo* pInfo = (Unk_IdGroupSpawnInfo*)pInfo0;
    Reset();
    const I32 rc = Process::vf_60(pInfo);
    if (rc > 0)
        return rc;
    m_count = pInfo->m_count;
    if (pInfo->m_pSource)
        CopyFrom(pInfo->m_pSource, pInfo->m_start);
    sub_0a802f0(this, pInfo->m_userId);
    sub_0a6ef30(this, pInfo->m_userId ? "" : "-");
    m_flags &= ~0x100000u;
    return rc;
}

// @func 0x007b3420
void DynamicIdGroup::sub_07b3420(Unk_IdList* pSource, U32 start)
{
    CopyFrom(pSource, start);
}

// @func 0x007b3530 sym=_Z11sub_07b3530jP10Unk_IdList
// Spawn a DynamicIdGroup with user id `userId` holding a copy of pSource.
Process* sub_07b3530(StringId32 userId, Unk_IdList* pSource)
{
    Unk_IdGroupSpawnInfo info(kDynamicIdGroupType, g_1769bb0.field_a8, userId, pSource, 0, 0);
    return sub_0a80bb0(&info, NULL);
}

// @func 0x007b35c0
DynamicIdGroup* DynamicIdGroup::sub_07b35c0()
{
    return (DynamicIdGroup*)sub_0a7dd00(this);
}

// @func 0x007b35d0
const DynamicIdGroup* DynamicIdGroup::sub_07b35d0() const
{
    return (const DynamicIdGroup*)sub_0a7dd00(this);
}

// @func 0x007b35e0
void DynamicIdGroup::sub_07b35e0()
{
    Kill();
}

// @func 0x007b3610
U32 DynamicIdGroup::sub_07b3610()
{
    // Q14: Count the current group first, then visit any remaining groups.
    U32 total = 0;
    const DynamicIdGroup* group = this;
    do {
        total += group->m_count;
        group = group->Next();
    } while (group);
    return total;
}

// @func 0x007b3640
U64 DynamicIdGroup::sub_07b3640(U32 i, U32 base)
{
    DynamicIdGroup* g = this;
    U32 local = i - base;
    while (local >= g->m_count) {
        DynamicIdGroup* n = g->Next();
        if (!n)
            return 0;
        base += g->m_count;
        g = n;
        local = i - base;
    }
    return g->m_items[(I32)local];
}

// @func 0x007b36b0
U64 DynamicIdGroup::sub_07b36b0(U32 i)
{
    return At(i);
}

// @func 0x007b3720
void DynamicIdGroup::sub_07b3720(U32 i, U32 base, U64 value)
{
    DynamicIdGroup* g = this;
    U32 local = i - base;
    while (local >= g->m_count) {
        DynamicIdGroup* n = g->Next();
        if (!n)
            return;
        base += g->m_count;
        g = n;
        local = i - base;
    }
    g->m_items[(I32)local] = value;
}

// @func 0x007b3790
void DynamicIdGroup::sub_07b3790(U32 i, U64 value)
{
    U32 local;
    DynamicIdGroup* g = Find(i, &local);
    if (g)
        g->m_items[(I32)local] = value;
}

// @func 0x007b3800
// Append id unless present; a full last part gets a chained part.
bool DynamicIdGroup::sub_07b3800(U64 id)
{
    DynamicIdGroup* g = this;
    for (;;) {
        for (U32 k = 0; k < g->m_count; k++)
            if (g->m_items[k] == id)
                return true;
        DynamicIdGroup* n = g->Next();
        if (!n)
            break;
        g = n;
    }
    if (g->m_count == kGroupCapacity) {
        Unk_IdGroupSpawnInfo info(kDynamicIdGroupType, g, 0, NULL, 0, 0);
        g = (DynamicIdGroup*)sub_0a80bb0(&info, NULL);
        if (!g)
            return false;
    }
    g->m_items[g->m_count] = id;
    g->m_count++;
    return true;
}

// @func 0x007b3900
// Insert id at index of pNode, carrying the last id of a full part over.
// UNRESOLVED: as compiled the carry repeats on pNode itself (not on the next part)
// and the clamp reads this->m_count; kept as found.
bool DynamicIdGroup::sub_07b3900(DynamicIdGroup* pNode, U64 id, U32 index)
{
    DynamicIdGroup* next = pNode->Next();
    if (index > m_count)
        index = m_count;
    if (m_count == kGroupCapacity && index == m_count) {
        Unk_IdGroupSpawnInfo info(kDynamicIdGroupType, pNode, 0, NULL, 0, 0);
        next = (DynamicIdGroup*)sub_0a80bb0(&info, NULL);
        if (!next)
            return false;
    }
    if (next) {
        const U64 last = pNode->m_items[kGroupCapacity - 1];
        const I32 n = (I32)pNode->m_count - (I32)index - (pNode->m_count == kGroupCapacity);
        if (n > 0)
            memmove(&pNode->m_items[(I32)index + 1], &pNode->m_items[(I32)index], (I64)n * 8);
        pNode->m_items[(I32)index] = id;
        return sub_07b3900(pNode, last, 0);
    }
    const I32 n = (I32)pNode->m_count - (I32)index - (pNode->m_count == kGroupCapacity);
    if (n > 0)
        memmove(&pNode->m_items[(I32)index + 1], &pNode->m_items[(I32)index], (I64)n * 8);
    pNode->m_items[(I32)index] = id;
    pNode->m_count++;
    return true;
}

// @func 0x007b3a80 sym=_Z11sub_07b3a80P14DynamicIdGroupmj
bool sub_07b3a80(DynamicIdGroup* g, U64 id, U32 index)
{
    if (!g)
        return false;
    DynamicIdGroup* node = g;
    DynamicIdGroup* next = g->Next();
    if (next && index >= g->m_count) {
        do {
            node = next;
            next = node->Next();
            index -= kGroupCapacity;
        } while (next && index >= node->m_count);
    }
    return g->sub_07b3900(node, id, index);
}

// @func 0x007b3b00
// Remove element index of pNode, pulling the first id of every following part back;
// an emptied trailing part (other than this) is killed.
void DynamicIdGroup::sub_07b3b00(DynamicIdGroup* pNode, U32 index)
{
    const I32 n = (I32)(pNode->m_count - index - 1);
    if (n > 0)
        memmove(&pNode->m_items[index], &pNode->m_items[index + 1], (I64)n * 8);
    for (DynamicIdGroup* next = pNode->Next(); next; next = pNode->Next()) {
        pNode->m_items[pNode->m_count - 1] = next->m_items[0];
        if (next->m_count >= 2)
            memmove(&next->m_items[0], &next->m_items[1], (U64)(next->m_count - 1) * 8);
        pNode = next;
    }
    const U32 c = pNode->m_count - 1;
    pNode->m_items[c] = 0;
    pNode->m_count = c;
    if (pNode != this && c == 0)
        pNode->Kill();
}

// @func 0x007b3c00
bool DynamicIdGroup::sub_07b3c00(U32 i)
{
    DynamicIdGroup* g = this;
    U32 base = 0;
    for (;;) {
        U32 local = i - base;
        if (local < g->m_count) {
            sub_07b3b00(g, local);
            return true;
        }
        DynamicIdGroup* n = g->Next();
        if (!n)
            return false;
        base += g->m_count;
        g = n;
    }
}

// @func 0x007b3c80
bool DynamicIdGroup::sub_07b3c80(DynamicIdGroup* pRoot, U32 i, U32 base)
{
    DynamicIdGroup* g = this;
    U32 local = i - base;
    while (local >= g->m_count) {
        DynamicIdGroup* n = g->Next();
        if (!n)
            return false;
        base += g->m_count;
        g = n;
        local = i - base;
    }
    pRoot->sub_07b3b00(g, local);
    return true;
}

// @func 0x007b3d00 sym=_Z11sub_07b3d00P14DynamicIdGroupm
bool sub_07b3d00(DynamicIdGroup* g, U64 id)
{
    // Q14: guard the entire traversal so a null starting group skips it.
    if (g) {
        for (DynamicIdGroup* p = g; p; p = p->Next()) {
            for (I64 k = 0; k < (I32)p->m_count; ++k) {
                if (p->m_items[k] == id) {
                    g->sub_07b3b00(p, (U32)k);
                    return true;
                }
            }
        }
    }
    return false;
}

// @func 0x007b3d70
// Clear: kill the chained parts and empty this one.
void DynamicIdGroup::sub_07b3d70()
{
    if (DynamicIdGroup* n = Next())
        n->Kill();
    Reset();
}

// @func 0x007b3e00 sym=_ZL23OrphanedIdGroup_FactoryPvS_
// Name: DB 'OrphanedIdGroup::$TypeFactory' [string-evidence: type record].
static void* OrphanedIdGroup_Factory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(OrphanedIdGroup));
    return new (b) OrphanedIdGroup();
}

// @func 0x007b3eb0 sym=_ZN15OrphanedIdGroupC2Ev
OrphanedIdGroup::OrphanedIdGroup()
{
    m_owner.m_pRec = NULL;
    m_owner.m_id = 0;
}

// @func 0x007b3f40 sym=_ZN15OrphanedIdGroupD0Ev
// (implicit destructor; its D1 is folded into DynamicIdGroup's, 0x7b31d0.)

// @func 0x007b3f80 sym=_Z11sub_07b3f80jP10Unk_IdList
// Spawn an OrphanedIdGroup with user id `userId` holding a copy of pSource.
Process* sub_07b3f80(StringId32 userId, Unk_IdList* pSource)
{
    Unk_IdGroupSpawnInfo info(kOrphanedIdGroupType, g_1769bb0.field_a8, userId, pSource, 0, 0);
    return sub_0a80bb0(&info, NULL);
}

// @func 0x007b4010
// Init: needs a running state-script instance with a live owner; remembers the owner
// and enables updates (ProcessUpdate kills the group once the owner is gone).
I32 OrphanedIdGroup::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    SsInstance* pInst = sub_07624b0(sub_0761c10(), -1);
    if (!pInst || !Unk_ProcessFromHandle(pInst->m_pOwnerRec, pInst->m_ownerPid))
        return 0xcf10002;
    const I32 rc = DynamicIdGroup::vf_60(pInfo);
    if (rc > 0)
        return rc;
    Process* pOwner = Unk_ProcessFromHandle(pInst->m_pOwnerRec, pInst->m_ownerPid);
    m_owner.m_pRec = pOwner ? pOwner->m_pHandle : NULL;
    m_owner.m_id = pOwner ? pOwner->field_8c : 0;
    m_width = 0;
    m_height = 0;
    m_depth = 0;
    m_flags |= 0x100000u;
    return rc;
}

// @func 0x007b41a0
void OrphanedIdGroup::ProcessUpdate()
{
    if (m_owner.m_pRec && m_owner.m_id) {
        Process* p = m_owner.m_pRec->m_pProcess;
        if (p && p->field_8c == m_owner.m_id)
            return;
    }
    Kill();
}

// @func 0x007b4200 sym=_ZN15OrphanedIdGroup13SetDimensionsEjjj
// Name: assert function name 'SetDimensions' [string-evidence].
void OrphanedIdGroup::SetDimensions(U32 width, U32 height, U32 depth)
{
    RECON_ASSERT(width != 0, "width != 0", kFile, "SetDimensions", 0x23b);
    m_width = width;
    U32 total = width;
    if (height) {
        total *= height;
        m_height = height;
    }
    if (depth) {
        total *= depth;
        m_depth = depth;
    }
    const U32 numGroups = (total + kGroupCapacity - 1) / kGroupCapacity;
    RECON_ASSERT(numGroups >= 1, "numGroups >= 1", kFile, "SetDimensions", 0x24e);
    m_count = total < kGroupCapacity ? total : kGroupCapacity;
    U32 left = total - m_count;
    Process* parent = this;
    for (U32 k = 1; k < numGroups; k++) {
        const U32 n = left < kGroupCapacity ? left : kGroupCapacity;
        Unk_IdGroupSpawnInfo info(kDynamicIdGroupType, parent, 0, NULL, 0, n);
        parent = sub_0a80bb0(&info, NULL);
        left -= n;
    }
}

// @func 0x007b43b0
// Flat index of (x, y, z), -1 when outside the dimensions in use.
I32 OrphanedIdGroup::sub_07b43b0(U32 x, U32 y, U32 z) const
{
    I32 index = 0;
    if (m_depth) {
        if (z >= m_depth)
            return -1;
        index = z * m_width * m_height;
    }
    if (m_height) {
        if (y >= m_height)
            return -1;
        index += y * m_width;
    }
    if (x >= m_width)
        return -1;
    return index + x;
}

// @func 0x007b4420 sym=_Z11sub_07b4420v
// Registers the observer (called from GameInitInternal).
void sub_07b4420()
{
    sub_0bba720(&g_1644d68);
}

// @func 0x007b4430 sym=_Z11sub_07b4430v
// Kill every top-level DynamicIdGroup.
void sub_07b4430()
{
    Process* p = sub_0a7dd00(g_1769bb0.field_a8);
    // Q14: test for an empty list once, then advance through the saved next process.
    if (!p)
        return;
    do {
        const bool isGroup = Unk_TypeRecordIsA(p->field_38, &g_1644d98);
        Process* next = sub_0a7dd20(p);
        if (p && isGroup) {
            p->ChangeParentProcess(NULL);
            sub_0a7f5b0(p);
        }
        p = next;
    } while (p);
}

// @func 0x007b44c0 sym=_ZN14Unk_IdGroupRefC2Ej
Unk_IdGroupRef::Unk_IdGroupRef(StringId32 id)
{
    m_id = id;
    m_pArray = NULL;
    m_pGroup = NULL;
    m_pExternal = NULL;
    Resolve(id);
}

// @func 0x007b4570
bool Unk_IdGroupRef::IsValid() const
{
    return m_pArray || m_pGroup || m_pExternal;
}

// @func 0x007b4590
U32 Unk_IdGroupRef::Count()
{
    return InlineCount();
}

// @func 0x007b45f0
U64 Unk_IdGroupRef::Get(U32 i)
{
    return InlineGet(i);
}

// @func 0x007b46b0
bool Unk_IdGroupRef::sub_07b46b0(U64 id)
{
    if (m_pExternal)
        return false;
    DynamicIdGroup* g = MakeDynamic();
    return g ? g->sub_07b3800(id) : false;
}

// @func 0x007b4790
bool Unk_IdGroupRef::sub_07b4790(U64 id)
{
    if (m_pExternal)
        return false;
    DynamicIdGroup* g = MakeDynamic();
    return g ? sub_07b3d00(g, id) : false;
}

// @func 0x007b48b0
bool Unk_IdGroupRef::sub_07b48b0(U64 id, U32 index)
{
    if (m_pExternal)
        return false;
    DynamicIdGroup* g = MakeDynamic();
    return g ? sub_07b3a80(g, id, index) : false;
}

// @func 0x007b49e0
bool Unk_IdGroupRef::sub_07b49e0(U32 index)
{
    if (m_pExternal)
        return false;
    DynamicIdGroup* g = MakeDynamic();
    return g ? g->sub_07b3c00(index) : false;
}

// @func 0x007b4b10
// Reset: drop the dynamic copy and fall back to the static group.
void Unk_IdGroupRef::sub_07b4b10()
{
    if (m_pExternal || !m_pGroup)
        return;
    m_pGroup->Kill();
    m_pGroup = NULL;
    m_pArray = (Unk_SymbolArray*)LookupPointerOrDefault(m_id, NULL);
}

// @func 0x007b4b60
// Clear: an empty dynamic group replaces a static one.
void Unk_IdGroupRef::sub_07b4b60()
{
    if (m_pExternal)
        return;
    if (m_pArray) {
        Unk_IdGroupSpawnInfo info(kDynamicIdGroupType, g_1769bb0.field_a8, m_id, NULL, 0, 0);
        m_pGroup = (DynamicIdGroup*)sub_0a80bb0(&info, NULL);
        if (m_pGroup)
            m_pArray = NULL;
        return;
    }
    if (m_pGroup)
        m_pGroup->sub_07b3d70();
}

// @func 0x007b4cb0
OrphanedIdGroup* Unk_IdGroupRef::sub_07b4cb0()
{
    return Array();
}

// @func 0x007b4cf0
const OrphanedIdGroup* Unk_IdGroupRef::sub_07b4cf0() const
{
    if (m_pGroup && sub_0bebb00(m_pGroup->field_38, kOrphanedIdGroupType))
        return (const OrphanedIdGroup*)m_pGroup;
    return NULL;
}

// @func 0x007b4d30 sym=_ZN14Unk_IdGroupRefC2EP17ScriptArgIteratorPj
// Group named by the next script argument; the id goes to *pIdOut.
Unk_IdGroupRef::Unk_IdGroupRef(ScriptArgIterator* pIter, StringId32* pIdOut)
{
    const StringId32 id = pIter->NextStringId(g_1520710, g_1520714);
    m_id = id;
    m_pArray = NULL;
    m_pGroup = NULL;
    m_pExternal = NULL;
    Resolve(id);
    if (!m_pExternal && !m_pGroup && !m_pArray)
        pIter->sub_08118f0("%s: Unknown group '%s'\n", pIter->sub_0811900(), "");
    *pIdOut = id;
}

// @func 0x007b4e40 sym=_ZN14Unk_IdGroupRefD2Ev
// @func 0x007b6ab0 sym=_ZN14Unk_IdGroupRefD0Ev
Unk_IdGroupRef::~Unk_IdGroupRef()
{
}

// ---------------------------------------------------------------------------
// Script natives.  The second '%s' of the messages is always "" (a name lookup
// compiled out, as in TU 841) [V].
// ---------------------------------------------------------------------------

// @func 0x007b4e50 sym=_ZL11sub_07b4e50iP15Unk_ScriptValuePKv
// Name: '$script::begin-foreach-in-group' [string-evidence: registration record].
static Unk_ScriptValue sub_07b4e50(int argc, Unk_ScriptValue* argv, const void* self)
{
    (void)argc; (void)argv; (void)self;
    if (void* p = sub_0762610(sub_0761c10(), -1))
        sub_0770980((Unk_SsTrackInstance*)p);
    return Unk_SV(0);
}

// @func 0x007b4e80 sym=_ZL11sub_07b4e80iP15Unk_ScriptValuePKv
// Name: '$script::end-foreach-in-group' [string-evidence].
static Unk_ScriptValue sub_07b4e80(int argc, Unk_ScriptValue* argv, const void* self)
{
    (void)argc; (void)argv; (void)self;
    if (void* p = sub_0762610(sub_0761c10(), -1))
        EndForeachInGroup((Unk_SsTrackInstance*)p);
    return Unk_SV(0);
}

// @func 0x007b4eb0 sym=_ZL11sub_07b4eb0iP15Unk_ScriptValuePKv
// Name: '$script::group-at' [string-evidence].  String id at an index.
static Unk_ScriptValue sub_07b4eb0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const I32 index = it.sub_08119f0(-1, g_1520714);
    U64 r = 0;
    if (g.IsValid()) {
        if (index >= 0 && (U32)index < g.InlineCount())
            r = (StringId32)g.InlineGet(index);
        else
            it.sub_08118f0("%s: '%s' Index %d out of bounds\n", it.sub_0811900(), "", index);
    }
    return Unk_SV(r);
}

// @func 0x007b5050 sym=_ZL11sub_07b5050iP15Unk_ScriptValuePKv
// Name: '$script::group-at-uint64' [string-evidence].
static Unk_ScriptValue sub_07b5050(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const I32 index = it.sub_08119f0(-1, g_1520714);
    U64 r = 0;
    if (g.IsValid()) {
        if (index >= 0 && (U32)index < g.InlineCount())
            r = g.InlineGet(index);
        else
            it.sub_08118f0("%s: '%s' Index %d out of bounds\n", it.sub_0811900(), "", index);
    }
    return Unk_SV(r);
}

// @func 0x007b5200 sym=_ZL11sub_07b5200iP15Unk_ScriptValuePKv
// Name: '$script::group-count' [string-evidence].
static Unk_ScriptValue sub_07b5200(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    return Unk_SV((I64)(I32)g.InlineCount());
}

// @func 0x007b52a0 sym=_ZL11sub_07b52a0iP15Unk_ScriptValuePKv
// Name: '$script::group-spawned-count' [string-evidence].  Members whose entity
// spawner has a live process.
static Unk_ScriptValue sub_07b52a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    I32 n = 0;
    if (g.IsValid()) {
        const U32 count = g.InlineCount();
        for (U32 i = 0; i < count; i++) {
            Unk_LevelMgr* pMgr = g_1524a70.field_48;
            EntitySpawner* pSp = sub_07a0730(pMgr, (StringId32)g.InlineGet(i));
            if (pSp && Unk_ProcessFromHandle(pSp->m_hProcess, pSp->m_processId))
                n++;
        }
    }
    return Unk_SV((I64)n);
}

// @func 0x007b5510 sym=_ZL11sub_07b5510iP15Unk_ScriptValuePKv
// Name: '$script::group-is-member-symbol?' [string-evidence].
static Unk_ScriptValue sub_07b5510(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const StringId32 sym = it.NextStringId(g_1520710, g_1520714);
    bool r = false;
    if (g.IsValid()) {
        const U32 count = g.InlineCount();
        for (U32 i = 0; i < count; i++) {
            if (g.InlineGet(i) == (U64)sym) {
                r = true;
                break;
            }
        }
    }
    return Unk_SV(r);
}

// @func 0x007b5780 sym=_ZL11sub_07b5780iP15Unk_ScriptValuePKv
// Name: '$script::group-is-member-uint64?' [string-evidence].
static Unk_ScriptValue sub_07b5780(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const U64 v = it.sub_0811a50(0, g_1520714);
    bool r = false;
    if (g.IsValid()) {
        const U32 count = g.InlineCount();
        for (U32 i = 0; i < count; i++) {
            if (g.InlineGet(i) == v) {
                r = true;
                break;
            }
        }
    }
    return Unk_SV(r);
}

// @func 0x007b59e0 sym=_ZL11sub_07b59e0iP15Unk_ScriptValuePKv
// Name: '$script::group-add' [string-evidence].
static Unk_ScriptValue sub_07b59e0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const StringId32 sym = it.NextStringId(g_1520710, g_1520714);
    bool r = false;
    if (g.IsValid())
        r = g.sub_07b46b0(sym);
    return Unk_SV(r);
}

// @func 0x007b5b60 sym=_ZL11sub_07b5b60iP15Unk_ScriptValuePKv
// Name: '$script::group-add-uint64' [string-evidence].
static Unk_ScriptValue sub_07b5b60(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const U64 v = it.sub_0811a50(0, g_1520714);
    bool r = false;
    if (g.IsValid())
        r = g.sub_07b46b0(v);
    return Unk_SV(r);
}

// @func 0x007b5cd0 sym=_ZL11sub_07b5cd0iP15Unk_ScriptValuePKv
// Name: '$script::group-insert' [string-evidence].
static Unk_ScriptValue sub_07b5cd0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const StringId32 sym = it.NextStringId(g_1520710, g_1520714);
    const I32 index = it.sub_08119f0(0, g_1520714);
    bool r = false;
    if (g.IsValid())
        r = g.sub_07b48b0(sym, index);
    return Unk_SV(r);
}

// @func 0x007b5d80 sym=_ZL11sub_07b5d80iP15Unk_ScriptValuePKv
// Name: '$script::group-insert-uint64' [string-evidence].
static Unk_ScriptValue sub_07b5d80(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const U64 v = it.sub_0811a50(0, g_1520714);
    const I32 index = it.sub_08119f0(0, g_1520714);
    bool r = false;
    if (g.IsValid())
        r = g.sub_07b48b0(v, index);
    return Unk_SV(r);
}

// @func 0x007b5e30 sym=_ZL11sub_07b5e30iP15Unk_ScriptValuePKv
// Name: '$script::group-remove' [string-evidence].
static Unk_ScriptValue sub_07b5e30(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const StringId32 sym = it.NextStringId(g_1520710, g_1520714);
    bool r = false;
    if (g.IsValid())
        r = g.sub_07b4790(sym);
    return Unk_SV(r);
}

// @func 0x007b5ec0 sym=_ZL11sub_07b5ec0iP15Unk_ScriptValuePKv
// Name: '$script::group-remove-uint64' [string-evidence].
static Unk_ScriptValue sub_07b5ec0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const U64 v = it.sub_0811a50(0, g_1520714);
    bool r = false;
    if (g.IsValid())
        r = g.sub_07b4790(v);
    return Unk_SV(r);
}

// @func 0x007b5f50 sym=_ZL11sub_07b5f50iP15Unk_ScriptValuePKv
// Name: '$script::group-remove-at' [string-evidence].
static Unk_ScriptValue sub_07b5f50(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 2);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const U32 index = it.sub_0811a10(0xffffffff, g_1520714);
    bool r = false;
    if (g.IsValid())
        r = g.sub_07b49e0(index);
    return Unk_SV(r);
}

// @func 0x007b5fe0 sym=_ZL11sub_07b5fe0iP15Unk_ScriptValuePKv
// Name: '$script::group-reset' [string-evidence].
static Unk_ScriptValue sub_07b5fe0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    if (g.IsValid())
        g.sub_07b4b10();
    return Unk_SV(0);
}

// @func 0x007b6080 sym=_ZL11sub_07b6080iP15Unk_ScriptValuePKv
// Name: '$script::group-clear' [string-evidence].
static Unk_ScriptValue sub_07b6080(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    if (g.IsValid())
        g.sub_07b4b60();
    return Unk_SV(0);
}

// @func 0x007b60f0 sym=_Z11sub_07b60f0v
// Next id for a script-created group (the counter wraps to 1).
StringId32 sub_07b60f0()
{
    g_1644d60 = g_1644d60 == 0x7fffffff ? 1 : g_1644d60 + 1;
    return sub_0be8750(0xa8d2b77c, g_1644d60, true);
}

// @func 0x007b6120 sym=_ZL11sub_07b6120iP15Unk_ScriptValuePKv
// Name: '$script::group-create' [string-evidence].  New empty OrphanedIdGroup.
static Unk_ScriptValue sub_07b6120(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 0);
    const StringId32 id = sub_07b60f0();
    Unk_IdGroupSpawnInfo info(kOrphanedIdGroupType, g_1769bb0.field_a8, id, NULL, 0, 0);
    const bool ok = it.sub_0811990(sub_0a80bb0(&info, NULL));
    return Unk_SV(ok ? id : 0);
}

// @func 0x007b6230 sym=_ZL11sub_07b6230iP15Unk_ScriptValuePKv
// Name: '$script::group-clone' [string-evidence].  New OrphanedIdGroup copying a group.
static Unk_ScriptValue sub_07b6230(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    StringId32 srcId;
    Unk_IdGroupRef g(&it, &srcId);
    const StringId32 id = sub_07b60f0();
    Unk_IdGroupSpawnInfo info(kOrphanedIdGroupType, g_1769bb0.field_a8, id,
                              g.IsValid() ? &g : NULL, 0, 0);
    const bool ok = it.sub_0811990(sub_0a80bb0(&info, NULL));
    return Unk_SV(ok ? id : 0);
}

// @func 0x007b6380 sym=_ZL11sub_07b6380iP15Unk_ScriptValuePKv
// Name: '$script::group-destroy' [string-evidence].
static Unk_ScriptValue sub_07b6380(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    if (g.m_pGroup)
        g.m_pGroup->Kill();
    return Unk_SV(0);
}

// @func 0x007b63f0 sym=_ZL11sub_07b63f0iP15Unk_ScriptValuePKv
// Name: '$script::array-set-dimensions' [string-evidence].
static Unk_ScriptValue sub_07b63f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 4);   // r8d = 4 at 0x7b640b
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const U32 w = it.sub_0811a10(0, g_1520714);
    const U32 h = it.sub_0811a10(0, g_1520714);
    const U32 d = it.sub_0811a10(0, g_1520714);
    if (g.IsValid()) {
        if (OrphanedIdGroup* a = g.Array())
            a->SetDimensions(w, h, d);
        else
            it.sub_08118f0("array-set-dimensions: array %s is not an array group!\n", "");
    }
    return Unk_SV(0);
}

// @func 0x007b64f0 sym=_ZL11sub_07b64f0iP15Unk_ScriptValuePKv
// Name: '$script::array-width' [string-evidence].
static Unk_ScriptValue sub_07b64f0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    U64 r = 0;
    if (g.IsValid()) {
        if (OrphanedIdGroup* a = g.Array())
            r = a->m_width;
        else
            it.sub_08118f0("array-width: array %s is not an array group!\n", "");
    }
    return Unk_SV(r);
}

// @func 0x007b65a0 sym=_ZL11sub_07b65a0iP15Unk_ScriptValuePKv
// Name: '$script::array-height' [string-evidence].
static Unk_ScriptValue sub_07b65a0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    U64 r = 0;
    if (g.IsValid()) {
        if (OrphanedIdGroup* a = g.Array())
            r = a->m_height;
        else
            it.sub_08118f0("array-height: array %s is not an array group!\n", "");
    }
    return Unk_SV(r);
}

// @func 0x007b6650 sym=_ZL11sub_07b6650iP15Unk_ScriptValuePKv
// Name: '$script::array-depth' [string-evidence].
static Unk_ScriptValue sub_07b6650(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 1);
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    U64 r = 0;
    if (g.IsValid()) {
        if (OrphanedIdGroup* a = g.Array())
            r = a->m_depth;
        else
            it.sub_08118f0("array-depth: array %s is not an array group!\n", "");
    }
    return Unk_SV(r);
}

// @func 0x007b6700 sym=_ZL11sub_07b6700iP15Unk_ScriptValuePKv
// Name: '$script::array-get-3d' [string-evidence].
static Unk_ScriptValue sub_07b6700(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);   // r8d = 3 at 0x7b671d
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const U32 x = it.sub_0811a10(0, g_1520714);
    const U32 y = it.sub_0811a10(0, g_1520714);
    const U32 z = it.sub_0811a10(0, g_1520714);
    U64 r = 0;
    if (g.IsValid()) {
        if (OrphanedIdGroup* a = g.Array()) {
            const I32 index = a->sub_07b43b0(x, y, z);
            if (index >= 0)
                r = (StringId32)a->At(index);
            else
                it.sub_08118f0("array-get: indices out of range!\n");
        } else {
            it.sub_08118f0("array-get: array %s is not an array group!\n", "");
        }
    }
    return Unk_SV(r);
}

// @func 0x007b68c0 sym=_ZL11sub_07b68c0iP15Unk_ScriptValuePKv
// Name: '$script::array-set-3d' [string-evidence].
static Unk_ScriptValue sub_07b68c0(int argc, Unk_ScriptValue* argv, const void* self)
{
    ScriptArgIterator it(argc, argv, self, 3);   // r8d = 3 at 0x7b68dd
    U64 id;   // 8-byte slot, see Unk_IdGroupRef
    Unk_IdGroupRef g(&it, (StringId32*)&id);
    const U32 x = it.sub_0811a10(0, g_1520714);
    const U32 y = it.sub_0811a10(0, g_1520714);
    const U32 z = it.sub_0811a10(0, g_1520714);
    const StringId32 sym = it.NextStringId(g_1520710, g_1520714);
    if (g.IsValid()) {
        if (OrphanedIdGroup* a = g.Array()) {
            const I32 index = a->sub_07b43b0(x, y, z);
            if (index >= 0)
                a->sub_07b3790(index, sym);
            else
                it.sub_08118f0("array-set: indices out of range!\n");
        } else {
            it.sub_08118f0("array-set: array %s is not an array group!\n", "");
        }
    }
    return Unk_SV(0);
}

// @func 0x007b6aa0
U32 DynamicIdGroup::vf_80()
{
    return 0;
}

// @func 0x007b6ad0
// Script observer slot +0x20: kill the top-level DynamicIdGroup whose user id is b.
void Unk_IdGroupObserver::vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d,
                                Unk_ScriptObserverArg arg)
{
    (void)a; (void)key; (void)d; (void)arg;
    if (!b)
        return;
    for (Process* p = sub_0a7dd00(g_1769bb0.field_a8); p; p = sub_0a7dd20(p)) {
        if (Unk_TypeRecordIsA(p->field_38, &g_1644d98) && p->field_a8 == b) {
            p->ChangeParentProcess(NULL);
            sub_0a7f5b0(p);
            return;
        }
    }
}

// @func 0x007b6b80 sym=_GLOBAL__sub_I_id_group.cpp
// Static initialiser: observer, types DynamicIdGroup (parent Process) and
// OrphanedIdGroup (parent DynamicIdGroup), 26 script natives.
static void RegisterTypes()
{
    static const char kDyn[] = "DynamicIdGroup";
    static const char kOrph[] = "OrphanedIdGroup";
    sub_0beb8e0(&g_1644d98, (void*)kDyn, StringToStringId(kDyn, true), DynamicIdGroup_Factory, 0x10000,
                StringToStringId("Process", true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1644d98, g_1520448);
    sub_0beb8e0(&g_1644e28, (void*)kOrph, StringToStringId(kOrph, true), OrphanedIdGroup_Factory,
                0x10000, StringToStringId(kDyn, true));
    __cxa_atexit((void (*)(void*))sub_0bebaa0, &g_1644e28, g_1520448);

    RECON_REGISTER_NATIVE(g_1644eb8, "begin-foreach-in-group", sub_07b4e50);
    RECON_REGISTER_NATIVE(g_1644ed0, "end-foreach-in-group", sub_07b4e80);
    RECON_REGISTER_NATIVE(g_1644ee8, "group-at", sub_07b4eb0);
    RECON_REGISTER_NATIVE(g_1644f00, "group-at-uint64", sub_07b5050);
    RECON_REGISTER_NATIVE(g_1644f18, "group-count", sub_07b5200);
    RECON_REGISTER_NATIVE(g_1644f30, "group-spawned-count", sub_07b52a0);
    RECON_REGISTER_NATIVE(g_1644f48, "group-is-member-symbol?", sub_07b5510);
    RECON_REGISTER_NATIVE(g_1644f60, "group-is-member-uint64?", sub_07b5780);
    RECON_REGISTER_NATIVE(g_1644f78, "group-add", sub_07b59e0);
    RECON_REGISTER_NATIVE(g_1644f90, "group-add-uint64", sub_07b5b60);
    RECON_REGISTER_NATIVE(g_1644fa8, "group-insert", sub_07b5cd0);
    RECON_REGISTER_NATIVE(g_1644fc0, "group-insert-uint64", sub_07b5d80);
    RECON_REGISTER_NATIVE(g_1644fd8, "group-remove", sub_07b5e30);
    RECON_REGISTER_NATIVE(g_1644ff0, "group-remove-uint64", sub_07b5ec0);
    RECON_REGISTER_NATIVE(g_1645008, "group-remove-at", sub_07b5f50);
    RECON_REGISTER_NATIVE(g_1645020, "group-reset", sub_07b5fe0);
    RECON_REGISTER_NATIVE(g_1645038, "group-clear", sub_07b6080);
    RECON_REGISTER_NATIVE(g_1645050, "group-create", sub_07b6120);
    RECON_REGISTER_NATIVE(g_1645068, "group-clone", sub_07b6230);
    RECON_REGISTER_NATIVE(g_1645080, "group-destroy", sub_07b6380);
    RECON_REGISTER_NATIVE(g_1645098, "array-set-dimensions", sub_07b63f0);
    RECON_REGISTER_NATIVE(g_16450b0, "array-width", sub_07b64f0);
    RECON_REGISTER_NATIVE(g_16450c8, "array-height", sub_07b65a0);
    RECON_REGISTER_NATIVE(g_16450e0, "array-depth", sub_07b6650);
    RECON_REGISTER_NATIVE(g_16450f8, "array-get-3d", sub_07b6700);
    RECON_REGISTER_NATIVE(g_1645110, "array-set-3d", sub_07b68c0);
}
// Q14: internal linkage, so the constructor is inlined into the static initialiser.
namespace {
struct Unk_Init791 { Unk_Init791() { RegisterTypes(); } } s_init791;
}  // namespace
