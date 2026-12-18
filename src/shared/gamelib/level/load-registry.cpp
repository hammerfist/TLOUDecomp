// load-registry.cpp
//
// TU 771, 37 functions, 0x7928a0 .. 0x79567e.  Reconstructed by recon-level.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/load-registry.cpp
//
// The load registry (one object, pointer at g_1524a70+0x40) holds what the game wants
// loaded: a list of level want-loads and a list of actor-pack want-loads (WantLoadInfo
// records, ListArray [N]) under one spin lock.  The level manager reads them every
// frame (sub_0793b40) and loads / unloads levels to match.  WantLoadInfo::m_flags:
// bit 0 = display the level, bit 1 = persistent (kept by the "clear" operations,
// which drop only entries without bit 1).  Entries also come from the task graph
// (sub_08356f0) and from "load regions" (region volumes at the player position whose
// properties name levels or a level set, sub_0793700).
//
// Console commands (registered by the static initialiser 0x795580 in the command
// table 0x16fe960): loadlevel, unloadlevel, wantload, loadactor, unloadactor,
// loadlevelset, clearwantloads.
#include "unk/level.h"
#include "unk/gamelib-tasks.h"   // sub_0836820, sub_0836190, sub_08356f0 (task graph, TUs 848/849)
#include "unk/msg.h"
#include "unk/memory.h"
#include "unk/ndlib-io.h"   // sub_09ada40, Unk_CmdHandler

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/level/load-registry.cpp";

// ---------------------------------------------------------------------------
// Types used only here.
// ---------------------------------------------------------------------------

// ListArray [N: '.\corelib/containers/list-array.h' asserts].  Same definition as in
// level-mgr.cpp.
template <class T>
struct ListArray
{
    U32 m_size;        // +0x00 [N]
    U32 m_allocSize;   // +0x04 [N]
    T*  m_pData;       // +0x08

    void PushBack(const T& v)
    {
        RECON_ASSERTF(m_size < m_allocSize, "m_size < m_allocSize", ".\\corelib/containers/list-array.h",
                      "PushBack", 0xc4, "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", m_size,
                      m_allocSize);
        m_pData[m_size] = v;
        m_size++;
    }
};

// The registry object (g_1524a70+0x40).  Offsets [V]; byte roles [I] from their uses.
struct Unk_LoadRegistry
{
    ListArray<WantLoadInfo> m_levels;   // +0x00 level want-loads
    ListArray<WantLoadInfo> m_actors;   // +0x10 actor-pack want-loads
    Unk_SpinLock            m_lock;     // +0x20
    bool field_40;   // +0x40 print the load-region scan (sub_0793b20, sub_0793f50)
    U8  field_41;    // +0x41 ignore load regions (sub_0793f50 keeps the current want-loads)
    U8  field_42;    // +0x42 debug print: level want-loads (sub_0795260)
    U8  field_43;    // +0x43 debug print: actor want-loads
    U8  field_44;    // +0x44 debug print: all entries, persistent ones highlighted (1 after init)
    U8  field_45;    // +0x45 cleared by init
    U8  field_46;    // +0x46 cleared by init
    U8  pad_47;
};

// Set of up to 128 cached names with a "display" bit per entry (task graph output,
// sub_0793270 result).  [V layout]
struct Unk_NameSet
{
    const char* m_names[0x80];   // +0x000
    I32         m_count;         // +0x400
    U32         pad_404;
    U64         m_bits[2];       // +0x408 bit i: entry i is displayed
};

// Load-region context passed to sub_0793700 / sub_0793f50.  [V offsets, I roles]
struct Unk_LoadRegionQuery
{
    const Unk_Vec4* m_pPos;     // +0x00 world position
    Unk_TaskNode*   m_pTask;    // +0x08 task subnode (sub_0836820: its level id; sub_0836190: its id)
    U32             field_10;   // +0x10 non-zero: only regions whose object +8 equals field_14
    U32             field_14;   // +0x14
    U8              field_18;
    U8              field_19;   // +0x19 print the scan
};

// Region volume (record of sub_0799dd0's list).  [V offsets]
struct Unk_RegionProp { StringId32 m_key; U32 pad; const char* m_value; };
struct Unk_Region
{
    const char*     m_name;      // +0x00
    StringId32      m_id;        // +0x08 level-set id when the region names a level set
    U8              pad_0c[0x30 - 0x0c];
    I16             m_numProps;  // +0x30
    U8              pad_32[0x40 - 0x32];
    Unk_RegionProp* m_pProps;    // +0x40
};
struct Unk_RegionList { Unk_Region** m_pData; I32 m_count; };

// ---------------------------------------------------------------------------
// External functions (provisional declarations).
// ---------------------------------------------------------------------------
bool                  sub_079a090(const Level* pLevel);                 // level.cpp
void                  sub_0798fb0(Level* pLevel);                        // level.cpp: request unload
const void*           sub_0799dd0(const Level* pLevel, const Unk_Vec4* pPosWs, U32 id);   // level.cpp
Level*                sub_079f6c0(const Unk_LevelMgr* pMgr, StringId32 id);   // level-mgr.cpp: actor pack by id
struct Unk_ParamEntry;
const Unk_ParamEntry* sub_0806410(Unk_Region* p, U32 key);
bool                  sub_0807b90(Unk_Region*, const Unk_Vec4*, bool*, bool, bool, Unk_Vec4*, float);   // inside [I]
void                  sub_0806ed0(const Unk_Region* p);                  // debug draw [I]
const void*           sub_0806ee0(const Unk_Region* p, StringId32 key);
I32                   sub_0807170(const Unk_Region* p, StringId32 key, I32 def);
char*                 sub_06d42a0(char* buf, const char* fmt, ...);      // formats into buf [I]
void                  sub_09d66e0(void* p);
extern U8             g_1721c50[];
extern U8             g_1644388;                                         // debug: print what loads wait on
extern void*          g_1644c70;                                         // optional hook object (slot +0x30)
void                  sub_0c81070(void* p);                              // operator delete[] [I]

static inline Unk_LoadRegistry* Registry() { return *(Unk_LoadRegistry* const*)((const U8*)&g_1524a70 + 0x40); }

// Erases the entries without the persistent bit (bit 1).
static inline void RemoveTransient(ListArray<WantLoadInfo>* pList)
{
    WantLoadInfo* p = pList->m_pData;
    while (p != pList->m_pData + pList->m_size) {
        if (p->m_flags & 2) {
            ++p;
            continue;
        }
        for (WantLoadInfo* q = p + 1; q != pList->m_pData + pList->m_size; ++q)
            q[-1] = *q;
        pList->m_size--;
    }
}

static inline WantLoadInfo* Find(Unk_LoadRegistry* r, StringId32 id)
{
    // Q14: Return directly from either cursor scan without a second null test.
    WantLoadInfo* end = r->m_levels.m_pData + r->m_levels.m_size;
    for (WantLoadInfo* p = r->m_levels.m_pData; p != end; ++p)
        if (p->m_id == id)
            return p;
    end = r->m_actors.m_pData + r->m_actors.m_size;
    for (WantLoadInfo* p = r->m_actors.m_pData; p != end; ++p)
        if (p->m_id == id)
            return p;
    return NULL;
}

// Erases entry `id` unless it is persistent and keepPersistent is set.
static inline void RemoveFrom(ListArray<WantLoadInfo>* pList, StringId32 id, bool keepPersistent)
{
    WantLoadInfo* end = pList->m_pData + pList->m_size;
    for (WantLoadInfo* p = pList->m_pData; p != end; ++p) {
        if (p->m_id != id)
            continue;
        if ((p->m_flags & 2) == 0 || keepPersistent != true) {
            for (WantLoadInfo* q = p + 1; q != end; ++q)
                q[-1] = *q;
            pList->m_size--;
        }
        break;
    }
}

// Adds a cached copy of `name` unless present; false when the set is full.
static inline bool AddUnique(Unk_NameSet* s, const char* name, bool display)
{
    for (I32 i = 0; i < s->m_count; ++i)
        if (s->m_names[i] == name || strcmp(s->m_names[i], name) == 0)
            return true;
    if (s->m_count == 0x80)
        return false;
    s->m_names[s->m_count++] = Unk_GetNameCache()->Cache(name);
    if (display) {
        U32 i = (U32)(s->m_count - 1);
        s->m_bits[i >> 6] |= 1ull << (i & 63);
    }
    return true;
}

void AddActorWantLoad(Unk_LoadRegistry* r, const WantLoadInfo* pInfo);
void sub_0794650(Unk_LoadRegistry* r, const WantLoadInfo* pInfo);

// Replaces the transient want-loads by a list (inlined form of sub_0794210).
static inline void SetWantLoads(Unk_LoadRegistry* r, const Unk_WantLoadList* pList)
{
    RemoveTransient(&r->m_levels);
    for (I32 i = 0; i < pList->m_count; ++i) {
        if (pList->m_entries[i].m_kind == 2)
            AddActorWantLoad(r, &pList->m_entries[i]);
        else
            sub_0794650(r, &pList->m_entries[i]);
    }
}

// ---------------------------------------------------------------------------
// Console commands.  Handlers take (argc, argv) with argv[0] the command name.
// ---------------------------------------------------------------------------

// @func 0x007928a0
// $cmd::loadlevel: wants level argv[1], displayed and persistent.
static void sub_07928a0(int argc, const char** argv)
{
    if (argc > 1) {
        const char* name = Unk_GetNameCache()->Cache(argv[1]);
        Unk_LoadRegistry* r = Registry();
        WantLoadInfo info(name);
        info.m_flags |= 3;
        sub_0794650(r, &info);
    }
}

// @func 0x007928f0
// $cmd::unloadlevel: drops level want-load argv[1] (persistent or not).
static void sub_07928f0(int argc, const char** argv)
{
    if (argc < 2)
        return;
    StringId32 id = StringToStringId(argv[1], false);
    Unk_LoadRegistry* r = Registry();
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    RemoveFrom(&r->m_levels, id, false);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00792a10
// $cmd::wantload: replaces the transient want-loads by argv[1..].  Bug kept: the loop
// runs i = 1 .. argc inclusive, so argv[argc] is read too.  Not locked.
static void sub_0792a10(int argc, const char** argv)
{
    Unk_WantLoadList list;
    list.m_count = 0;
    if (argc > 0) {
        for (I64 i = 1;; ++i) {
            WantLoadInfo info(Unk_GetNameCache()->Cache(argv[i]));
            info.m_flags |= 1;
            list.m_entries[list.m_count++] = info;
            if (i >= argc || list.m_count == 0x80)
                break;
        }
    }
    SetWantLoads(Registry(), &list);
}

// @func 0x00792be0
// $cmd::loadactor: wants actor packs argv[1..argc-1] (persistent), then sub_09d66e0.
static void sub_0792be0(int argc, const char** argv)
{
    for (int i = 1; i < argc; ++i) {
        const char* name = Unk_GetNameCache()->Cache(argv[i]);
        Unk_LoadRegistry* r = Registry();
        WantLoadInfo info(name);
        info.m_flags |= 2;
        AddActorWantLoad(r, &info);
    }
    sub_09d66e0(g_1721c50);
}

// @func 0x00792c60
// $cmd::unloadactor: drops actor want-load argv[1] and requests the unload of the
// loaded pack; then sub_09d66e0 (inlined in the original).
static void sub_0792c60(int argc, const char** argv)
{
    if (argc > 1) {
        StringId32 id = StringToStringId(argv[1], false);
        Unk_LoadRegistry* r = Registry();
        Unk_SpinLockAcquire(&r->m_lock.m_word);
        RemoveFrom(&r->m_actors, id, false);
        Unk_SpinLockRelease(&r->m_lock.m_word);
        Level* pLevel = sub_079f6c0(Unk_GetLevelMgr(), id);
        if (pLevel != NULL)
            sub_0798fb0(pLevel);
    }
    sub_09d66e0(g_1721c50);
}

// @func 0x00792db0
// $cmd::loadlevelset: replaces the transient want-loads by level set argv[1] (TU 775).
static void sub_0792db0(int argc, const char** argv)
{
    if (argc < 2)
        return;
    Unk_WantLoadList list;
    list.m_count = 0;
    const Unk_LevelSetDef* pDef = sub_079ee90(StringToStringId(argv[1], false));
    if (pDef == NULL)
        return;
    sub_079ed00(pDef, &list);
    SetWantLoads(Registry(), &list);
}

void sub_0794cd0(Unk_LoadRegistry* r);

// @func 0x00792f10
// $cmd::clearwantloads (sub_0794cd0 inlined).
static void sub_0792f10(int argc, const char** argv)
{
    (void)argc;
    (void)argv;
    sub_0794cd0(Registry());
}

// ---------------------------------------------------------------------------
// Registry members.
// ---------------------------------------------------------------------------

// @func 0x00792f20
// Constructor body: empty lists, free lock, flags cleared.
void sub_0792f20(Unk_LoadRegistry* r)
{
    r->m_levels.m_size = 0;
    r->m_levels.m_allocSize = 0;
    r->m_levels.m_pData = NULL;
    r->m_actors.m_size = 0;
    r->m_actors.m_allocSize = 0;
    r->m_actors.m_pData = NULL;
    // Lock constructor: the word is cleared with xchg, without the release fence.
    __sync_lock_test_and_set(&r->m_lock.m_word, (int64_t)0);
    r->m_lock.field_10 = 0;
    r->field_46 = 0;
    r->field_44 = 0;
    r->field_45 = 0;
    r->field_40 = 0;
    r->field_41 = 0;
    r->field_42 = 0;
    r->field_43 = 0;
}

// @func 0x00792f50
// Init: allocates the two lists (capacities levels / actors).
void sub_0792f50(Unk_LoadRegistry* r, I32 maxLevels, I32 maxActors)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    r->m_levels.m_size = 0;
    r->m_levels.m_allocSize = (U32)maxLevels;
    r->m_levels.m_pData = NULL;
    if (maxLevels != 0)
        r->m_levels.m_pData = (WantLoadInfo*)operator new[]((size_t)(I64)(maxLevels * 0x18));
    r->m_actors.m_size = 0;
    r->m_actors.m_allocSize = (U32)maxActors;
    r->m_actors.m_pData = NULL;
    if (maxActors != 0)
        r->m_actors.m_pData = (WantLoadInfo*)operator new[]((size_t)(I64)(maxActors * 0x18));
    r->field_45 = 0;
    r->field_40 = 0;
    r->field_41 = 0;
    r->field_42 = 0;
    r->field_43 = 0;
    r->field_44 = 1;
    r->field_46 = 0;
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00793060
// Shutdown: frees both lists.
void sub_0793060(Unk_LoadRegistry* r)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    if (r->m_levels.m_pData != NULL) {
        sub_0c81070(r->m_levels.m_pData);
        r->m_levels.m_pData = NULL;
    }
    r->m_levels.m_size = 0;
    r->m_levels.m_allocSize = 0;
    if (r->m_actors.m_pData != NULL) {
        sub_0c81070(r->m_actors.m_pData);
        r->m_actors.m_pData = NULL;
    }
    r->m_actors.m_size = 0;
    r->m_actors.m_allocSize = 0;
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00793100
// Takes and releases the lock (an emptied body).
void sub_0793100(Unk_LoadRegistry* r)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00793160
// True when some displayed level want-load has a level and every such level is in
// the error state 0xd or sub_079a090 holds.
bool sub_0793160(Unk_LoadRegistry* r)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    bool result = false;
    for (U32 i = 0; i < r->m_levels.m_size; ++i) {
        const WantLoadInfo* w = &r->m_levels.m_pData[i];
        Level* pLevel = sub_079f680(Unk_GetLevelMgr(), w->m_id);
        if (pLevel != NULL && (w->m_flags & 1)) {
            result = true;
            if (pLevel->m_state != 0xd && !sub_079a090(pLevel)) {
                result = false;
                break;
            }
        }
    }
    Unk_SpinLockRelease(&r->m_lock.m_word);
    return result;
}

// @func 0x00793260
bool sub_0793260(Unk_LoadRegistry* r, bool b)
{
    (void)r;
    (void)b;
    return false;
}

// @func 0x00793270
// Collects into pOut the names still to be loaded: task-graph levels not in state 8,
// and displayed level want-loads whose level is missing or neither loaded nor failed.
void sub_0793270(Unk_LoadRegistry* r, Unk_NameSet* pOut, bool b)
{
    Unk_NameSet task;
    task.m_bits[0] = 0;
    task.m_bits[1] = 0;
    task.m_count = 0;
    sub_08356f0(g_164a780, &task, b);
    for (U64 i = 0; i < (U64)(U32)task.m_count; ++i) {
        if (((task.m_bits[i >> 6] >> (i & 63)) & 1) == 0)
            continue;
        const char* name = task.m_names[i];
        Level* pLevel = sub_079f680(Unk_GetLevelMgr(), StringToStringId(name, false));
        if (pLevel == NULL || pLevel->m_state != 8)
            AddUnique(pOut, name, true);
    }
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    for (U32 i = 0; i < r->m_levels.m_size; ++i) {
        const WantLoadInfo* w = &r->m_levels.m_pData[i];
        if ((w->m_flags & 1) == 0)
            continue;
        Level* pLevel = sub_079f680(Unk_GetLevelMgr(), w->m_id);
        if (pLevel == NULL || (!sub_079bb70(pLevel) && pLevel->m_state != 0xd))
            AddUnique(pOut, w->m_name, true);
    }
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x007935f0
// Name-set add (see AddUnique): true unless the set is full.
bool sub_07935f0(Unk_NameSet* s, const char* name, bool display)
{
    return AddUnique(s, name, display);
}

// @func 0x00793700
// Load regions: finds the region volumes (key 0x89335b6e) of the task's level that
// contain the position.  A region naming a level set (+8) contributes that set
// (*pOutSet); otherwise the first region with "level"/"level-no-display" style
// properties contributes those levels (keys "level-%d" / "level-no-display-%d" when
// the region's 0xf131b5e1 index is not 1, plus 0x4f807b48; the hook g_1644c70 slot
// +0x30 may rewrite each).  pOut[0] receives the region; the rest of pOut is cleared.
// `r` is not used.
void sub_0793700(Unk_LoadRegistry* r, const Unk_LoadRegionQuery* q, Unk_WantLoadList* pList, I32 maxOut,
                 const Unk_Region** pOut, const Unk_LevelSetDef** pOutSet, bool verbose)
{
    (void)r;
    if (pOutSet != NULL)
        *pOutSet = NULL;
    I32 n = 0;
    Level* pLevel = sub_079f680(Unk_GetLevelMgr(), sub_0836820(q->m_pTask));
    if (pLevel != NULL) {
        const Unk_RegionList* pRegions = (const Unk_RegionList*)sub_0799dd0(pLevel, q->m_pPos, 0x89335b6e);
        for (I32 k = 0; k < pRegions->m_count; ++k) {
            Unk_Region* pRegion = pRegions->m_pData[k];
            if (q->field_10 != 0) {
                const U8* t = (const U8*)sub_0806410(pRegion, q->field_10);
                if (t != NULL && *(const U32*)(t + 8) != q->field_14)
                    continue;
            }
            if (!sub_0807b90(pRegion, q->m_pPos, NULL, false, true, NULL, 0.0f))
                continue;
            const Unk_LevelSetDef* pSet = sub_079ee90(pRegion->m_id);
            if (pSet != NULL) {
                if (maxOut > 0)
                    pOut[0] = pRegion;
                n = maxOut > 0;
                if (pOutSet != NULL)
                    *pOutSet = pSet;
                sub_079ed00(pSet, pList);
                break;
            }
            I32 index = 1;
            if (sub_0806ee0(pRegion, 0xf131b5e1) != NULL) {
                index = sub_0807170(pRegion, 0xf131b5e1, 1);
                if (index <= 0)
                    continue;
            }
            char buf1[32], buf2[32];
            sub_06d42a0(buf1, "level-%d", index);
            StringId32 keyLevelN = StringToStringId(buf1, true);
            sub_06d42a0(buf2, "level-no-display-%d", index);
            StringId32 keyNoDispN = StringToStringId(buf2, true);
            StringId32 keyNoDisp = index != 1 ? keyNoDispN : 0x3729e786;
            StringId32 keyLevel = index != 1 ? keyLevelN : 0xc4c6f3cc;
            for (I64 i = 0; i < pRegion->m_numProps; ++i) {
                StringId32 key = pRegion->m_pProps[i].m_key;
                if (key != keyNoDisp && key != keyNoDispN && key != keyLevel && key != 0x4f807b48 &&
                    key != keyLevelN)
                    continue;
                const char* name = pRegion->m_pProps[i].m_value;
                StringId32 id = StringToStringId(name, true);
                if (g_1644c70 != NULL) {
                    typedef void (*Fn30)(void*, StringId32*, const char**);
                    ((Fn30)(*(void***)g_1644c70)[0x30 / 8])(g_1644c70, &id, &name);
                }
                key = pRegion->m_pProps[i].m_key;
                bool display = key == keyLevel || key == keyLevelN || key == 0x4f807b48;
                I32 j = 0;
                for (; j < pList->m_count; ++j) {
                    if (pList->m_entries[j].m_id == id) {
                        if (!display)
                            pList->m_entries[j].m_flags &= ~1;
                        break;
                    }
                }
                if (j == pList->m_count && (pList->m_count == 0 || pList->m_count != 0x80)) {
                    WantLoadInfo info(name);
                    info.m_flags = (info.m_flags & ~1) | (display ? 1 : 0);
                    pList->m_entries[pList->m_count++] = info;
                }
            }
            if (maxOut > 0)
                pOut[0] = pRegion;
            n = maxOut > 0;
            if (verbose) {
                sub_0c84610(2);
                (void)sub_0836190(q->m_pTask);
                sub_0c84640("[Load Regions] region '%s', task '%s' (%d)\n", pRegion->m_name, "", index);
            }
            break;
        }
    }
    if (n < maxOut)
        memset(pOut + n, 0, (size_t)(U32)(maxOut - 1 - n) * 8 + 8);
}

// @func 0x00793b20
// sub_0793700 without the level-set output, printing per the registry flag +0x40.
void sub_0793b20(Unk_LoadRegistry* r, const Unk_LoadRegionQuery* q, Unk_WantLoadList* pList, I32 maxOut,
                 const Unk_Region** pOut)
{
    sub_0793700(r, q, pList, maxOut, pOut, NULL, r->field_40);
}

// @func 0x00793b40
// Copies want-loads into pOut: level entries when `levels`, then (with `transient`)
// the task-graph levels (display bit from the graph), then actor entries when
// `actors`.  Entries are taken when persistent and `persistent`, or transient and
// `transient`.
void sub_0793b40(Unk_LoadRegistry* r, ListArray<WantLoadInfo>* pOut, bool actors, bool levels, bool transient,
                 bool persistent)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    if (levels) {
        for (U32 i = 0; i < r->m_levels.m_size; ++i) {
            const WantLoadInfo* w = &r->m_levels.m_pData[i];
            bool p = (w->m_flags >> 1) & 1;
            if (p == persistent || !p == transient)
                pOut->PushBack(*w);
        }
        if (transient) {
            Unk_NameSet task;
            task.m_bits[0] = 0;
            task.m_bits[1] = 0;
            task.m_count = 0;
            sub_08356f0(g_164a780, &task, true);
            for (U64 i = 0; i < (U64)(U32)task.m_count; ++i) {
                WantLoadInfo info(task.m_names[i]);
                info.m_flags = (info.m_flags & ~1) | (((task.m_bits[i >> 6] >> (i & 63)) & 1) != 0);
                pOut->PushBack(info);
            }
        }
    }
    if (actors) {
        for (U32 i = 0; i < r->m_actors.m_size; ++i) {
            const WantLoadInfo* w = &r->m_actors.m_pData[i];
            bool p = (w->m_flags >> 1) & 1;
            if (p == persistent || !p == transient)
                pOut->PushBack(*w);
        }
    }
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00793f50
// Load-region update: draws the regions at the position when printing (query +0x19
// or the global registry's +0x40), scans them (sub_0793700) and, unless +0x41 is
// set, replaces the transient want-loads with the result.  An empty result keeps the
// previous want-loads.
void sub_0793f50(Unk_LoadRegistry* r, const Unk_LoadRegionQuery* q)
{
    bool verbose;
    if (q->field_19 == 0 && Registry()->field_40 == 0) {
        verbose = false;
    } else {
        Level* pLevel = sub_079f680(Unk_GetLevelMgr(), sub_0836820(q->m_pTask));
        verbose = true;
        if (pLevel != NULL) {
            const Unk_RegionList* pRegions = (const Unk_RegionList*)sub_0799dd0(pLevel, q->m_pPos, 0x89335b6e);
            for (I32 k = 0; k < pRegions->m_count; ++k) {
                Unk_Region* pRegion = pRegions->m_pData[k];
                if (sub_0807b90(pRegion, q->m_pPos, NULL, false, false, NULL, 0.0f))
                    sub_0806ed0(pRegion);
            }
        }
    }
    Unk_WantLoadList list;
    const Unk_Region* regions[8];
    const Unk_LevelSetDef* pSet = NULL;
    list.m_count = 0;
    sub_0793700(r, q, &list, 8, regions, &pSet, verbose);
    if (list.m_count == 0) {
        if (verbose) {
            sub_0c85090(2, 0xffff0000);
            sub_0c84610(2);
            sub_0c84640("[Load Regions] want no levels, using previous\n");
            sub_0c85090(2, 0xffffffff);
        }
        return;
    }
    if (r->field_41 == 0)
        SetWantLoads(r, &list);
    if (verbose) {
        sub_0c84610(2);
        sub_0c84640("[Want Loads]\n");
        sub_07a6850(&list, 2, true);
    }
}

// @func 0x00794210
// Replaces the transient level want-loads by a list (actor entries go to
// AddActorWantLoad).  Not locked.
void sub_0794210(Unk_LoadRegistry* r, const Unk_WantLoadList* pList)
{
    SetWantLoads(r, pList);
}

// @func 0x00794300
// Requests the unload of every loaded level / actor pack with a transient want-load.
void sub_0794300(Unk_LoadRegistry* r)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    for (U32 i = 0; i < r->m_levels.m_size; ++i) {
        const WantLoadInfo* w = &r->m_levels.m_pData[i];
        if ((w->m_flags & 2) == 0) {
            Level* pLevel = sub_079f680(Unk_GetLevelMgr(), w->m_id);
            if (pLevel != NULL)
                sub_0798fb0(pLevel);
        }
    }
    for (U32 i = 0; i < r->m_actors.m_size; ++i) {
        const WantLoadInfo* w = &r->m_actors.m_pData[i];
        if ((w->m_flags & 2) == 0) {
            Level* pLevel = sub_079f6c0(Unk_GetLevelMgr(), w->m_id);
            if (pLevel != NULL)
                sub_0798fb0(pLevel);
        }
    }
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00794400
// Erases the transient entries of a list (`r` unused).
void sub_0794400(Unk_LoadRegistry* r, ListArray<WantLoadInfo>* pList)
{
    (void)r;
    RemoveTransient(pList);
}

// s_assertOnActor [N: assert 'info.m_nameId != s_assertOnActor'] (0x16442b8): debug
// id that asserts when wanted; set to 0 by the static initialiser.
static volatile StringId32 s_assertOnActor;  // Preserve the explicit startup clear at 0x795580.

// @func 0x00794480
// AddActorWantLoad [N].  A want-load already in either list only gains the
// persistent bit; else the record is appended to the actor list.
void AddActorWantLoad(Unk_LoadRegistry* r, const WantLoadInfo* pInfo)
{
    const WantLoadInfo& info = *pInfo;
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    WantLoadInfo* pFound = Find(r, info.m_id);
    RECON_ASSERT(info.m_id != s_assertOnActor, "info.m_nameId != s_assertOnActor", s_file, "AddActorWantLoad",
                 0x2d6);
    if (pFound == NULL)
        r->m_actors.PushBack(info);
    else if (info.m_flags & 2)
        pFound->m_flags |= 2;
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00794650
// Level counterpart of AddActorWantLoad: appends to the level list unless the id is
// already wanted (no flag merge).
void sub_0794650(Unk_LoadRegistry* r, const WantLoadInfo* pInfo)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    if (Find(r, pInfo->m_id) == NULL)
        r->m_levels.PushBack(*pInfo);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x007947d0
// Want-load by id in either list (not locked).
WantLoadInfo* sub_07947d0(Unk_LoadRegistry* r, StringId32 id)
{
    return Find(r, id);
}

// @func 0x00794840
// Identical copy of sub_07947d0 (INFERRED: const overload).
const WantLoadInfo* sub_0794840(const Unk_LoadRegistry* r, StringId32 id)
{
    return Find(const_cast<Unk_LoadRegistry*>(r), id);
}

// @func 0x007948b0
// Removes level want-load `id` (a persistent one only when keepPersistent is false).
void sub_07948b0(Unk_LoadRegistry* r, StringId32 id, bool keepPersistent)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    RemoveFrom(&r->m_levels, id, keepPersistent);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x007949b0
// Actor counterpart of sub_07948b0.
void sub_07949b0(Unk_LoadRegistry* r, StringId32 id, bool keepPersistent)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    RemoveFrom(&r->m_actors, id, keepPersistent);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00794ab0
// sub_07949b0 by name.
void sub_0794ab0(Unk_LoadRegistry* r, const char* name, bool keepPersistent)
{
    StringId32 id = StringToStringId(name, false);
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    RemoveFrom(&r->m_actors, id, keepPersistent);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00794bc0
// sub_07948b0 by name.
void sub_0794bc0(Unk_LoadRegistry* r, const char* name, bool keepPersistent)
{
    StringId32 id = StringToStringId(name, false);
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    RemoveFrom(&r->m_levels, id, keepPersistent);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00794cd0
// Clears the transient want-loads of both lists.
void sub_0794cd0(Unk_LoadRegistry* r)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    RemoveTransient(&r->m_levels);
    RemoveTransient(&r->m_actors);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00794e60
// All wanted levels and actor packs are loaded (or failed, state 0xd).  Without
// `any`, a displayed level must also be in state 8.  With g_1644388 the first entry
// waited on is printed.
bool sub_0794e60(Unk_LoadRegistry* r, bool any)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    bool result = true;
    const WantLoadInfo* pWait = NULL;
    for (U32 i = 0; i < r->m_levels.m_size && pWait == NULL; ++i) {
        const WantLoadInfo* w = &r->m_levels.m_pData[i];
        Level* pLevel = sub_079f680(Unk_GetLevelMgr(), w->m_id);
        if (!any) {
            if ((pLevel == NULL || pLevel->m_state != 0xd) && (w->m_flags & 1) &&
                (pLevel == NULL || !sub_079bb70(pLevel) || ((w->m_flags & 1) && pLevel->m_state != 8)))
                pWait = w;
        } else if (pLevel == NULL || (pLevel->m_state != 0xd && !sub_079bb70(pLevel))) {
            pWait = w;
        }
    }
    if (pWait == NULL) {
        for (U32 i = 0; i < r->m_actors.m_size; ++i) {
            const WantLoadInfo* w = &r->m_actors.m_pData[i];
            Level* pLevel = sub_079f6c0(Unk_GetLevelMgr(), w->m_id);
            if (pLevel == NULL || (pLevel->m_state != 0xd && !sub_079bb70(pLevel))) {
                pWait = w;
                break;
            }
        }
    }
    if (pWait != NULL) {
        result = false;
        if (g_1644388) {
            sub_0c84610(2);
            sub_0c84640("Currently waiting on: %s\n", pWait->m_name);
        }
    }
    Unk_SpinLockRelease(&r->m_lock.m_word);
    return result;
}

// @func 0x00795060
// As sub_0794e60, with sub_079a090 in place of the state-8 test.
bool sub_0795060(Unk_LoadRegistry* r, bool any)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    bool result = true;
    const WantLoadInfo* pWait = NULL;
    for (U32 i = 0; i < r->m_levels.m_size && pWait == NULL; ++i) {
        const WantLoadInfo* w = &r->m_levels.m_pData[i];
        Level* pLevel = sub_079f680(Unk_GetLevelMgr(), w->m_id);
        if (!any) {
            if ((pLevel == NULL || pLevel->m_state != 0xd) && (w->m_flags & 1) &&
                (pLevel == NULL || !sub_079bb70(pLevel) || ((w->m_flags & 1) && !sub_079a090(pLevel))))
                pWait = w;
        } else if (pLevel == NULL || (pLevel->m_state != 0xd && !sub_079bb70(pLevel))) {
            pWait = w;
        }
    }
    if (pWait == NULL) {
        for (U32 i = 0; i < r->m_actors.m_size; ++i) {
            const WantLoadInfo* w = &r->m_actors.m_pData[i];
            Level* pLevel = sub_079f6c0(Unk_GetLevelMgr(), w->m_id);
            if (pLevel == NULL || (pLevel->m_state != 0xd && !sub_079bb70(pLevel))) {
                pWait = w;
                break;
            }
        }
    }
    if (pWait != NULL) {
        result = false;
        if (g_1644388) {
            sub_0c84610(2);
            sub_0c84640("Currently waiting on: %s\n", pWait->m_name);
        }
    }
    Unk_SpinLockRelease(&r->m_lock.m_word);
    return result;
}

void sub_0795300(const ListArray<WantLoadInfo>* pList, const char* label, bool all);

// @func 0x00795260
// Debug print of the want-loads (flags +0x42 levels, +0x43 actors, +0x44 all).
void sub_0795260(Unk_LoadRegistry* r)
{
    Unk_SpinLockAcquire(&r->m_lock.m_word);
    if (r->field_42)
        sub_0795300(&r->m_levels, "level", r->field_44 != 0);
    if (r->field_43)
        sub_0795300(&r->m_actors, "actor", r->field_44 != 0);
    Unk_SpinLockRelease(&r->m_lock.m_word);
}

// @func 0x00795300
// Prints one list; with `all` persistent entries are printed with message kind 6 (output slot +0x48), else only
// transient entries are printed.  (The kind reset after a transient entry is dead
// code, as compiled.)
void sub_0795300(const ListArray<WantLoadInfo>* pList, const char* label, bool all)
{
    sub_0c84610(2);
    sub_0c84640("%s want loads:\n", label);
    for (U32 i = 0; i < pList->m_size; ++i) {
        const WantLoadInfo* w = &pList->m_pData[i];
        if (!all) {
            if (w->m_flags & 2)
                continue;
        } else if (w->m_flags & 2) {
            Unk_MsgOutput* o = sub_0c845c0(2);
            o->vtbl->slot_48(o, 6);
        }
        sub_0c84610(2);
        sub_0c84640("   %s\n", w->m_name);
        if (w->m_flags & 2) {
            Unk_MsgOutput* o = sub_0c845c0(2);
            o->vtbl->slot_48(o, 0);
        }
    }
}

// @func 0x00795430
// Fills a name set from an array of names (all displayed).
void sub_0795430(Unk_NameSet* s, I32 count, const char* const* names)
{
    s->m_count = 0;
    s->m_bits[0] = 0;
    s->m_bits[1] = 0;
    for (I64 i = 0; i < count; ++i)
        if (!AddUnique(s, names[i], true))
            return;
}

// ---------------------------------------------------------------------------
// Static initialiser 0x795580: console command registrars (one byte each,
// 0x16442b0..0x16442b6) and s_assertOnActor = 0.
// ---------------------------------------------------------------------------
struct Unk_CmdRegistrar_795580 {
    Unk_CmdRegistrar_795580(const char* name, void (*handler)(int, const char**))
    {
        sub_09ada40(this, name, (Unk_CmdHandler)handler, NULL, true);
    }
};

static StringId32 InitAssertOnActor() { return 0; }

// @func 0x00795580 sym=_GLOBAL__sub_I_load_registry.cpp
static Unk_CmdRegistrar_795580 g_16442b0("loadlevel", sub_07928a0);
static Unk_CmdRegistrar_795580 g_16442b1("unloadlevel", sub_07928f0);
static Unk_CmdRegistrar_795580 g_16442b2("wantload", sub_0792a10);
static Unk_CmdRegistrar_795580 g_16442b3("loadactor", sub_0792be0);
static Unk_CmdRegistrar_795580 g_16442b4("unloadactor", sub_0792c60);
static Unk_CmdRegistrar_795580 g_16442b5("loadlevelset", sub_0792db0);
static Unk_CmdRegistrar_795580 g_16442b6("clearwantloads", sub_0792f10);
static struct Unk_AssertOnActorInit { Unk_AssertOnActorInit() { s_assertOnActor = InitAssertOnActor(); } } g_assertOnActorInit;
