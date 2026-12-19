// ss-manager.cpp
//
// TU 765, 115 functions, 0x00775480 .. 0x0077a70a.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-manager.cpp
//
// What it is: the state-script manager g_1642b90 (Unk_SsManager, class name
// UNRESOLVED) and the TU's file statics.  It
//   * keeps the ring of ProcessListNodes of every process that owns an SsInstance
//     (OnSpawnStateScript / OnDestroyStateScript) and collects them for
//     broadcasts (CollectSsInstances, sub_0777420);
//   * logs to the message channel 0x11 / the script log, filtered by a selection
//     of process user ids (StringIdSelection at +0x80), and appends to the IGC log
//     file "<dir>/igc-log.txt";
//   * keeps a table of loaded StateScripts (a script observer at g_163b5b0.m_scriptObserver is told
//     when a StateScript module is loaded or unloaded: running instances and track
//     groups are re-pointed, or stopped through WalkForUnload);
//   * keeps up to 512 audio-prefetch spheres (position + radius, list of sound ids);
//   * keeps a 16-entry pool of timed on-screen texts (g_163b370);
//   * owns two process classes: SsBroadcastFutureEvent (broadcast an event to all
//     state scripts at a later frame) and ScriptFailDelay (stop an action after 10
//     frames);
//   * out-of-line copies of header code: the Event default constructor
//     (0x779750), PersistentEvent::vf_80 (0x779700), the hash table Insert of
//     Unk_HashTable<U32,U32> (0x7793d0) and the bigsort.h QuickSort (0x779db0).
//
// Names with image evidence: CompareGos, CollectSsInstances, SetRegionContextSender,
// OnSpawnStateScript, WalkForUnload (__FUNCTION__ strings); SsBroadcastFutureEvent,
// ScriptFailDelay (type registration); s_priv.m_numSsInstances, m_regionContextLock,
// pUnloadList->m_num... (assert text).  'OnDestroyStateScript' is the assert function
// name inside 0x778670, kept as sub_ because the DB has no name for it yet.
// Everything else is sub_ / INFERRED.
// Shared declarations: src/include/unk/state-script.h (section TU 765).
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/script.h"        // LookupPointerOrDefault, sub_0bc46b0, StringToStringId
#include "unk/hashtable.h"     // Unk_HashTable
#include "unk/text.h"          // StringIdSelection
#include "unk/memory.h"        // Unk_SpinLock helpers, sub_0c81070
#include "unk/msg.h"           // ScopedTempAllocator, sub_0c845c0
#include "unk/startup.h"       // g_1524a70, PushAllocator, PopAllocator, sub_0c812c0
#include "unk/simd-vec.h"      // Unk_Vec4, UnkV_* helpers
#include "unk/bound-frame.h"   // Locator
#include "unk/state-script.h"
#include "../../corelib/memory/allocator-heap.h"   // AllocatorHeap (sub_07755f0)

void* operator new(size_t size);
void* operator new[](size_t size);
void  operator delete(void* p) noexcept;
inline void* operator new(size_t, void* p) noexcept { return p; }

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/state-script/ss-manager.cpp";

// ---------------------------------------------------------------------------
// Callees outside this TU (roles from their use here; signatures provisional).
// ---------------------------------------------------------------------------
// ss-context.cpp (TU 756)
void        sub_0761540();                                   // called by the manager init [I]
bool        sub_0761d60();                                   // a script context is active [I]
const char* GetGroupName(SsContext* pCtx, int depth);        // 0x762a60 (DB name)
const char* GetTrackName(SsContext* pCtx, int depth);        // 0x762b20 (DB name)
// ss-instance.cpp (TU 757)
SsInstance* sub_0764c10(Process* p);                         // SsInstance of a process
Locator*    sub_0763c50(Locator* pOut, SsInstance* pInst, bool* pFound);   // instance position
void        sub_07643d0(SsInstance* pInst);                  // detach from the script (unload)
void        sub_07691d0(SsInstance* pInst, StateScript* pScript);   // script reloaded [I]
// state-script.cpp (TU 761)
StringId32  sub_076f610(const StateScript* pScript);         // m_nameId
void        sub_076f620(StateScript* pScript);               // [I] per-script reset
void        sub_076f630(StateScript* pScript);               // [I] per-script reset (second pass)
// game objects (TU of 0x7dbfd0 / 0x7e3d80)
Process*    sub_07dbfd0(Process* p);                         // checked downcast to the game-object class
int         sub_07e3d80(Process* pGo);                       // [I] IGC object is active
float       sub_07e3d90(Process* pGo);                       // [I] sort key (start time)
// audio-prefetch.cpp
struct Unk_SsAudioPrefetch;
void  sub_06fb9e0(Unk_SsAudioPrefetch* p);                                  // init
bool  sub_06fb9f0(Unk_SsAudioPrefetch* p, const char* file, int maxEntries, char* errOut);   // load list file
void* sub_06fc2a0(Unk_SsAudioPrefetch* p, U32 id);                         // lookup -> &value or NULL
bool  sub_06fc320(Unk_SsAudioPrefetch* p, const U32* pId);                 // [I] id is prefetched
// arm.cpp (audio)
extern U8 g_1622210[];
void  sub_070bc90(void* pArm, U32 id, int a2, int a3);
// ndlib/script (script-manager.cpp)
void  sub_0bbdbc0();
void  sub_0bbbc80(const char* text);   // script-manager.cpp defines it as (void); rdi is the text here [V]
// misc
U32   sub_0bedbd0();                                         // tu_1388.cpp (message level [I])
extern I32 g_179f860;                                        // message level limit [I]
extern U8  g_1525eb0;                                        // bit 1: messages off [I]
void  sub_0a72f30();                                         // TU 1205 [I]
void  sub_0a72f50();                                         // TU 1205 [I]
void  sub_0c7cfe0(const char* file, uint32_t line, const char* func);
void  sub_0c7e290(const Unk_AllocContext* context);
void  sub_0c81070(void* p);                                  // operator delete[]
// file system (file-system-fios2.cpp)
int   sub_0a489b0(void* fs, const char* path, uint32_t* handle, int mode, int a4);   // open
int   sub_0a48ab0(void* fs, uint32_t handle);                                        // close
int   sub_0a48d30(void* fs, uint32_t handle, const void* buf, uint64_t size, uint64_t* written); // write
// events (tu_1205.cpp)
Unk_BoxedValue* sub_0a71ca0(Unk_BoxedValue* ret, Unk_ProcessHandleRec* senderRec, U32 senderPid,
                            StringId32 msg, Unk_ProcessHandleRec* targetRec, U32 targetPid,
                            const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                            const Unk_BoxedValue* p2, const Unk_BoxedValue* p3);
bool  sub_0a72050(Unk_Event* ev, Process* target, bool flag);
void  sub_0a72240(Unk_EventQueue* queue, const Unk_Event* ev, Unk_ProcessHandleRec* targetRec, U32 targetPid);
// text printer (TU of 0xba91c0)
struct Unk_SsTextPrinter
{
    U8  pad_00[0x48];
    U32 field_48;      // +0x48 [V] = first dword of g_153d930
    U8  pad_4c;
    U8  field_4d;      // +0x4d [V] = manager byte +0x32
};
void  sub_0ba91c0(Unk_SsTextPrinter* p, const float* rgba, const char* text, ...)
    asm("_ZN20Unk_T1358TextPrinter6PrintfEPKfPKcz");
void  sub_0ba9400(Unk_SsTextPrinter* p);
void  sub_0ba9640(Unk_SsTextPrinter* p);

// BoxedValue as declared in unk/ndlib-util.h (that header clashes with
// unk/process.h here); same declaration as tu_1204.cpp.
struct BoxedValue
{
    U64 m_value;
    U32 m_extra;
    U32 m_type;
    void* GetPointer() const;   // 0xbecb50
};

// Copy of the declaration in src/shared/ndlib/script/script-manager.cpp (class
// defined there; name UNRESOLVED).  Keep identical.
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
    virtual ~Unk_ScriptObserver() {}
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

// Copy of the declaration in src/shared/ndlib/process/processlist.cpp.  Keep identical.
struct ProcessListNode
{
    ProcessListNode*      m_pNext;   // +0x00 [V]
    ProcessListNode*      m_pPrev;   // +0x08 [V]
    Unk_ProcessHandleRec* m_pRec;    // +0x10 [V] process handle record
    U32                   m_id;      // +0x18 [V] Process+0x8c at Alloc time

    ProcessListNode();
    ~ProcessListNode();

    bool     IsValidNode() const;              // 0xa6e5d0
    void     Free();                           // 0xa6e6a0
    void     SetProcess(const Process* p);     // 0xa6e680 [I name]
    Process* GetProcess() const;               // 0xa6e820 [I name]
    bool     sub_0a6e8a0() const;

    static void             StartUp();         // 0xa6e1f0
    static void             sub_0a6e350();     // INFERRED: ShutDown
    static ProcessListNode* Alloc(const Process* p);   // 0xa6e3e0
};

// Scoped write lock on the process critical section (process-critical-section.cpp;
// same declaration as ss-instance.cpp).  0xa76a80 constructor, 0xa76c10 destructor.
struct Unk_ScopedProcessWriteLock
{
    bool m_locked;
    Unk_ScopedProcessWriteLock(const char* file, int line, const char* func);
    Unk_ScopedProcessWriteLock(Unk_ProcessHandleRec* pRec, U32 id, const char* file, int line, const char* func);
    ~Unk_ScopedProcessWriteLock();
};

// IGC list filled by sub_0776a80 (same declaration as ss-menu.cpp, which reads it).
struct Unk_SsIgcEntry { Process* m_pObj; float m_time; U32 pad_0c; };
struct Unk_SsIgcList
{
    U32             m_count;          // +0x000
    U32             pad_04;
    Unk_SsIgcEntry  m_storage[128];   // +0x008
    Unk_SsIgcEntry* m_sorted[128];    // +0x808 [V] read by 0x76a0d0
    U8              pad_c08[0x28];
};

// {record, id} pair as collected for broadcasts; the element constructor zeroes
// both (new[] loop in CollectSsInstances, stack array in sub_0777d60).  [V]
struct Unk_SsHandle
{
    Unk_ProcessHandleRec* m_pRec;
    U32                   m_id;
    U32                   pad_0c;
    Unk_SsHandle() : m_pRec(NULL), m_id(0) {}
};
U32 sub_0a75ae0(StringIdSelection* pSel, Unk_SsHandle* pOut, U32 maxCount);   // tu_1213.cpp: handles of the selected processes
void sub_0c741f0(Unk_Vec4* s, const Unk_Vec4& p);                             // tu_1499.cpp: merge a point [I]

// Forward declarations of this TU's functions used before their definitions.
struct Unk_SsIgcList;
struct Unk_SsUnloadList;
void sub_0775820(Unk_SsManager* pMgr, const char* text, bool truncate);
static bool sub_0775d10(Process* p, void* pData);
static bool sub_0775d60(Process* p, void* pData);
static bool sub_0779320(Process* p, void* pData);
static bool sub_0779370(Process* p, void* pData);
bool WalkForUnload(Process* p, void* pData);
U32  CollectSsInstances(Unk_SsHandle** pOut);
void sub_0776b20(Unk_SsManager* pMgr, int level, bool toScriptLog, const char* fmt, ...);
Unk_HashTable<U32, U32>::Iter sub_07793d0(Unk_HashTable<U32, U32>* pTable, U32 key, const U32* pValue, int mode);

// ---------------------------------------------------------------------------
// Inline helpers (INFERRED; the original inlines these sequences)
// ---------------------------------------------------------------------------
// Frame counter read by this TU: dword +0x58 of g_1524a70.field_18 (the m_frame of
// a Clock at +0x48 [I]).
static inline I32 Unk_SsFrame() { return *(const I32*)((const U8*)g_1524a70.field_18 + 0x58); }
// File system object (qword at g_1524a70 + 0x28 = 0x1524a98).
static inline void* Unk_SsFileSystem() { return *(void* const*)((const U8*)&g_1524a70 + 0x28); }
// Directory strings inside the object at g_1524a70.field_00.
static inline const char* Unk_SsConfigString(U32 offset) { return (const char*)g_1524a70.field_00 + offset; }

// Snapshot (Process+0x80) of a process when it is a ProcessSnapshot, else NULL.
static inline ProcessSnapshot* Unk_SsSnapshotOf(Process* p)
{
    ProcessSnapshot* s = (ProcessSnapshot*)p->field_80;
    if (s == NULL || !sub_0a73a90(s))
        return NULL;
    return Unk_TypeRecordIsA(s->m_pTypeRecord, sub_0a73930()) ? s : NULL;
}

// ---------------------------------------------------------------------------
// File statics.  The assert 'countOut < s_priv.m_numSsInstances' shows that they
// were members of one object `s_priv`: 0x163b5b0 .. 0x1642b8f (Unk_SsManagerPriv
// below); the text pool g_163b370 before it is a separate object.
// ---------------------------------------------------------------------------

// Timed on-screen texts: a 16-entry node pool and the list of shown entries.
// Object at g_163b370, 0x240 bytes, vtable 0x14db958 (slots +0x10, +0x18).  [V]
struct Unk_SsTextNode
{
    Unk_SsTextNode* m_pNext;     // +0x00
    Unk_SsTextNode* m_pPrev;     // +0x08
    char*           m_pText;     // +0x10 [V] freed with sub_0c81070 under allocator context 8
    U8              m_color[4];  // +0x18 [V] rgba bytes
    float           m_time;      // +0x1c [V] seconds left
};
struct Unk_SsTextLink
{
    Unk_SsTextNode* m_pNext;
    Unk_SsTextNode* m_pPrev;
};
class Unk_SsTextPool
{
public:
    Unk_SsTextPool();                           // 0x778aa0 (inlined into the static initialiser)
    virtual void            vf_00(Unk_SsTextNode* pNode);   // 0x77a190 give a node back
    virtual Unk_SsTextNode* vf_08();                         // 0x77a1c0 take a node (NULL when empty)

    Unk_SsTextNode* FreeSentinel() { return (Unk_SsTextNode*)&m_free; }
    Unk_SsTextNode* ListSentinel() { return (Unk_SsTextNode*)&m_list; }

    Unk_SsTextNode  m_nodes[16];   // +0x008
    Unk_SsTextLink  m_free;        // +0x208 free ring sentinel
    Unk_SsTextLink  m_used;        // +0x218 [V] self-linked, otherwise unused here
    Unk_SsTextPool* m_pPool;       // +0x228 [V] = this
    Unk_SsTextLink  m_list;        // +0x230 shown texts
};

static Unk_SsTextPool g_163b370;

// Script observer for DC type 0x45c51f9f (StateScript).  vtable 0x14db590.
class Unk_SsScriptObserver : public Unk_ScriptObserver
{
public:
    Unk_SsScriptObserver() : Unk_ScriptObserver("", 0, "", 0x45c51f9f) {}
    virtual ~Unk_SsScriptObserver();                                    // 0x779030 / 0x779040
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);                      // 0x779050 module loaded [I]
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d,
                       Unk_ScriptObserverArg arg);                      // 0x7791a0 module unloaded [I]
};

// Loaded StateScripts: key and value are the script id (symbol id).  797 nodes.
struct Unk_SsScriptTable : public Unk_HashTable<U32, U32>
{
    Unk_SsScriptTable()
    {
        m_buckets = NULL;
        m_pDeadList = NULL;
        m_numBuckets = 0;
        m_initialized = false;
    }
};
typedef Unk_HashTable<U32, U32>::Iter Unk_SsScriptIter;

// Audio prefetch list (methods in audio-prefetch.cpp; object constructed here).
// 0x80 bytes; hash table at +0x00 (+0x3c buckets, +0x40 initialised).  [V]
struct Unk_SsAudioPrefetch
{
    Unk_HashTable<U32, U64> m_table;   // +0x00
    U8  pad_48[0x10];
    U64 field_58[4];                   // +0x58 [V] zeroed by the static initialiser
    Unk_SsAudioPrefetch()
    {
        m_table.m_buckets = NULL;
        m_table.m_pDeadList = NULL;
        m_table.m_numBuckets = 0;
        m_table.m_initialized = false;
        field_58[0] = field_58[1] = field_58[2] = field_58[3] = 0;
    }
};

// Audio prefetch spheres: 512 slots of (x, y, z, radius), a record pointer each
// and an occupancy bitset.  The record is {const U32* ids; U32 count}.  [V]
struct Unk_SsAudioRegion
{
    const U32* m_pIds;
    U32        m_count;
};

// Text printer used by the overlay (set elsewhere) [I].

// Ring of ProcessListNodes of processes that own an SsInstance.
struct Unk_SsInstanceRing
{
    ProcessListNode* m_pNext;
    ProcessListNode* m_pPrev;
    Unk_SsInstanceRing() { m_pNext = Sentinel(); m_pPrev = Sentinel(); }
    ProcessListNode* Sentinel() { return (ProcessListNode*)this; }
};

// Source files shown by the debug display (values deleted by sub_0778800 /
// sub_0778890).  [V]
struct Unk_SsSourceTable : public Unk_HashTable<U32, SsSourceFile*>
{
    Unk_SsSourceTable()
    {
        m_buckets = NULL;
        m_pDeadList = NULL;
        m_numBuckets = 0;
        m_initialized = false;
    }
};
typedef Unk_HashTable<U32, SsSourceFile*>::Iter Unk_SsSourceIter;


// The file statics, members of one object `s_priv` [N] ('countOut < s_priv.m_numSsInstances'):
// indexed accesses address its members from 0x163b5b0 [V 0x776068, 0x775ef0], the start of the
// object; it ends before the manager g_1642b90.  Placeholder name by address.
struct Unk_SsManagerPriv
{
    U32                   field_0;             // +0x0000 [V] reset by the manager constructor
    U32                   field_4;             // +0x0004 [V]
    U32                   field_8;             // +0x0008 [V]
    Unk_SsScriptObserver  m_scriptObserver;    // +0x0010
    Unk_SsScriptTable     m_scripts;           // +0x0040
    U8                    pad_88[0x4000];
    U32                   field_4088;          // +0x4088 [V] number of entries added to m_scripts (sub_0775da0) [I]
    Unk_SsAudioPrefetch   m_prefetch;          // +0x4090
    __m128                m_spheres[512];      // +0x4110 audio prefetch spheres
    void*                 m_records[512];      // +0x6110 their records
    U64                   m_used[8];           // +0x7110 occupancy bitset
    Unk_SsTextPrinter*    m_pTextPrinter;      // +0x7150 text printer used by the overlay (set elsewhere) [I]
    U32                   m_numSsInstances;    // +0x7158 [N]
    Unk_SsInstanceRing    m_instanceRing;      // +0x7160
    volatile I64          m_ringLock;          // +0x7170 [V] spin lock of the ring
    U64                   pad_7178;
    U64                   field_7180;          // +0x7180 [V] 0
    U64                   pad_7188;
    Unk_SsSourceTable     m_sources;           // +0x7190
    char                  m_message[0x400];    // +0x71e0 [V] message buffer of sub_07764e0
};
static_assert(offsetof(Unk_SsManagerPriv, m_scripts) == 0x40, "s_priv +0x40");
static_assert(offsetof(Unk_SsManagerPriv, field_4088) == 0x4088, "s_priv +0x4088");
static_assert(offsetof(Unk_SsManagerPriv, m_spheres) == 0x4110, "s_priv +0x4110");
static_assert(offsetof(Unk_SsManagerPriv, m_records) == 0x6110, "s_priv +0x6110");
static_assert(offsetof(Unk_SsManagerPriv, m_pTextPrinter) == 0x7150, "s_priv +0x7150");
static_assert(offsetof(Unk_SsManagerPriv, m_sources) == 0x7190, "s_priv +0x7190");
static_assert(sizeof(Unk_SsManagerPriv) == 0x75e0, "s_priv size");
static Unk_SsManagerPriv g_163b5b0;

// Script observer embedded in the manager at +0xd8 (key 0x6e1f9470), vtable 0x14db540.
class Unk_SsManagerObserver : public Unk_ScriptObserver
{
public:
    Unk_SsManagerObserver();                                            // 0x778a50
    virtual ~Unk_SsManagerObserver();                                   // 0x779010 / 0x779020
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);                      // 0x778a90 empty
};

Unk_SsManager g_1642b90;

// Type records (built by the static initialiser).
alignas(16) U8 g_1642ca8[0x90];   // SsBroadcastFutureEvent
alignas(16) U8 g_1642d38[0x90];   // ScriptFailDelay

// ---------------------------------------------------------------------------
// Text pool helpers
// ---------------------------------------------------------------------------
// Remove one shown text: free its string under allocator context 8, unlink it
// and give the node back to the pool.  Inlined in 0x775950, 0x775ab0, 0x777060,
// 0x778c30, 0x778cc0, 0x778d50.  INFERRED helper.
static inline void Unk_SsTextRemove(Unk_SsTextPool* pList, Unk_SsTextNode* pNode)
{
    if (pNode->m_pText) {
        Unk_AllocContext ctx = { 8 };
        PushAllocator(&ctx, "", 0, "");
        if (pNode->m_pText)
            sub_0c81070(pNode->m_pText);
        pNode->m_pText = NULL;
        PopAllocator();
    }
    Unk_SsTextNode* next = pNode->m_pNext;
    next->m_pPrev = pNode->m_pPrev;
    pNode->m_pPrev->m_pNext = next;
    pNode->m_pNext = NULL;
    pNode->m_pPrev = NULL;
    pList->m_pPool->vf_00(pNode);
}

static inline void Unk_SsTextClear(Unk_SsTextPool* pList)
{
    Unk_SsTextNode* n = pList->m_list.m_pNext;
    while (n != pList->ListSentinel()) {
        if (n == NULL)
            continue;   // INFERRED: the image loops on NULL as well
        Unk_SsTextRemove(pList, n);
        n = pList->m_list.m_pNext;
    }
}

// Begin iterator of a hash table (first non-empty bucket).  INFERRED helper.
template <typename T>
static inline typename T::Iter Unk_SsTableBegin(const T* t)
{
    typename T::Node** b = t->m_buckets;
    while (b != t->m_pBucketsEnd && *b == NULL)
        ++b;
    typename T::Iter it = { b, *b };
    return it;
}

// ===========================================================================
// Manager
// ===========================================================================

// @func 0x00775480
// Constructor (also inlined into the static initialiser).  Besides the members it
// resets the file statics (counters, text printer, instance count, ring lock).
Unk_SsManager::Unk_SsManager()
{
    field_00 = 0;
    field_08 = 0;
    field_10 = 0;
    field_14 = -1;
    field_18 = 0;
    field_1c = 20.0f;
    field_20 = 0;
    field_24 = 0;
    field_28 = 1;
    // The clear starts at +0x2a, leaving field_29 unchanged.
    field_2a = 0;
    memset(pad_2b, 0, sizeof(pad_2b));
    field_32 = 0;
    pad_33 = 0;
    field_34 = 0;
    field_35 = 0;
    field_36 = 0;
    pad_37 = 0;
    field_38 = 0;
    field_39 = 0;
    field_3a = 0;
    field_3b = 1;
    field_3c = 1;
    field_3d = 0;
    field_3e = 0;
    field_3f = 0;
    field_70 = NULL;
    field_42 = 0;
    memset(pad_43, 0, sizeof(pad_43));
    field_46 = 0;
    field_47 = 0;
    field_58 = 0;
    m_senderRec = NULL;
    m_senderPid = 0;
    __sync_lock_test_and_set(&m_regionContextLock.m_word, (int64_t)0);
    m_regionContextLock.field_10 = 0;
    m_regionContextSender = 0;
    new (m_observer) Unk_SsManagerObserver();
    field_41 = 0;
    field_40 = 0;
    field_48 = 0;
    field_4c[0] = 0;
    field_4c[1] = 0;
    __sync_lock_test_and_set(&m_regionContextLock.m_word, (int64_t)0);
    field_110 = 0;
    field_114 = 1;

    g_163b5b0.field_4088 = 0;
    g_163b5b0.m_pTextPrinter = NULL;
    g_163b5b0.field_0 = 0;
    g_163b5b0.field_4 = 0;
    g_163b5b0.field_8 = 0;
    g_163b5b0.m_numSsInstances = 0;
    __sync_lock_test_and_set(&g_163b5b0.m_ringLock, (I64)0);
}

static const char s_igcLogHeader[] =
    "---------------------------------------------------------------------------------\n"
    " IGC Log\n"
    " Playthrough started on Sep 29 2020 at 14:44:59\n"   // __DATE__ / __TIME__ of the original build
    "---------------------------------------------------------------------------------\n";

// @func 0x007755f0
// INFERRED: Init (called by GameInitInternal): start the IGC log, set up the script
// table (797 nodes), the context, the audio prefetch list read from
// "ss-audio-precache.txt" under a heap made from memory map entry 0x72, and register
// the script observer.
void sub_07755f0(Unk_SsManager* pMgr)
{
    (void)pMgr;
    sub_0775820(&g_1642b90, s_igcLogHeader, false);
    g_163b5b0.m_scripts.Init(0x31d, "", 0, "");
    sub_0761540();
    g_163b5b0.field_4088 = 0;
    sub_06fb9e0(&g_163b5b0.m_prefetch);
    const U32 size = (U32)sub_0c7d010(0x72);   // the image keeps 32 bits [V 0x77574b]
    if (size != 0) {
        Unk_AllocContext ctx = { 5 };
        void* mem = sub_0c812c0(size, &ctx, 8);
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator*)&heap, "", 0, "");
        char err[0x400];
        err[0] = 0;
        if (!sub_06fb9f0(&g_163b5b0.m_prefetch, "ss-audio-precache.txt", 0x31d, err)) {
            sub_0c84610(6);
            sub_0c84a70("Unable to read %s - audio prefetching disabled\n", err);
        }
        PopAllocator();
    }
    sub_0bba720(&g_163b5b0.m_scriptObserver);
}

// @func 0x00775820
// INFERRED: append `text` to "<dir>/igc-log.txt" when field_34 is set; `truncate`
// selects open mode 0x241 (create/truncate) instead of 0x441 (append).
void sub_0775820(Unk_SsManager* pMgr, const char* text, bool truncate)
{
    if (text == NULL)
        return;
    const size_t len = strlen(text);
    if (len == 0 || !pMgr->field_34)
        return;
    char path[0x88];
    sprintf(path, "%s/igc-log.txt", Unk_SsConfigString(0x918));
    uint32_t fd;
    if (sub_0a489b0(Unk_SsFileSystem(), path, &fd, truncate ? 0x241 : 0x441, 0) < 1) {
        sub_0a48d30(Unk_SsFileSystem(), fd, text, len, NULL);
        sub_0a48ab0(Unk_SsFileSystem(), fd);
    }
}

// @func 0x007758f0
// INFERRED: Shutdown (called by GameCloseInternal): release the selection storage.
void sub_07758f0(Unk_SsManager* pMgr)
{
    if (pMgr->field_70 == NULL)
        return;
    pMgr->m_selection.sub_0beaab0();
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx = { 8 };
    sub_0c7e290(&ctx);
    if (pMgr->field_70)
        sub_0c81070(pMgr->field_70);
    pMgr->field_70 = NULL;
}

// @func 0x00775950
// INFERRED: reset (level restart): clear the per-frame flags and counters, the
// shown texts, then reset every loaded StateScript (sub_076f620).
void sub_0775950(Unk_SsManager* pMgr)
{
    pMgr->field_40 = 0;
    pMgr->field_41 = 0;
    pMgr->field_4c[0] = 0;
    pMgr->field_4c[1] = 0;
    g_1642b90.field_20 = 0;
    sub_0a72f30();
    Unk_SsTextClear(&g_163b370);
    Unk_SsScriptIter it = Unk_SsTableBegin(&g_163b5b0.m_scripts);
    Unk_HashTable<U32, U32>::Node* end = g_163b5b0.m_scripts.EndNode();
    while (it.node != end) {
        StateScript* s = (StateScript*)LookupPointerOrDefault(it.node->value, NULL);
        if (s)
            sub_076f620(s);
        Unk_HashTable<U32, U32>::Advance(it);
    }
}

// @func 0x00775ab0
// INFERRED: remove every shown text of a text list.
void sub_0775ab0(Unk_SsTextPool* pList)
{
    Unk_SsTextClear(pList);
}

// @func 0x00775b80
// INFERRED: begin iterator of the script table (returned in rax:rdx).
Unk_SsScriptIter sub_0775b80(Unk_SsManager* pMgr)
{
    (void)pMgr;
    return Unk_SsTableBegin(&g_163b5b0.m_scripts);
}

// @func 0x00775bc0
// INFERRED: end iterator of the script table.
Unk_SsScriptIter sub_0775bc0(Unk_SsManager* pMgr)
{
    (void)pMgr;
    // Q14: End() written out with pointer-plus-index (bucket array loaded before the count).
    Unk_SsScriptTable::Node** pEnd = g_163b5b0.m_scripts.m_buckets + (int32_t)g_163b5b0.m_scripts.m_numBuckets;
    Unk_SsScriptIter it = { pEnd, *pEnd };
    return it;
}

// @func 0x00775be0
// INFERRED: StateScript value of a script symbol (tail call of LookupPointerOrDefault).
StateScript* sub_0775be0(Unk_SsManager* pMgr, StringId32 scriptId)
{
    (void)pMgr;
    return (StateScript*)LookupPointerOrDefault(scriptId, NULL);
}

// @func 0x00775bf0
// INFERRED: second reset variant: clear per-frame flags, then sub_076f620 and
// sub_076f630 for every loaded StateScript.
void sub_0775bf0(Unk_SsManager* pMgr)
{
    pMgr->field_40 = 0;
    pMgr->field_41 = 0;
    pMgr->field_4c[0] = 0;
    pMgr->field_4c[1] = 0;
    Unk_SsScriptIter it = Unk_SsTableBegin(&g_163b5b0.m_scripts);
    Unk_HashTable<U32, U32>::Node* end = g_163b5b0.m_scripts.EndNode();
    while (it.node != end) {
        StateScript* s = (StateScript*)LookupPointerOrDefault(it.node->value, NULL);
        if (s) {
            sub_076f620(s);
            sub_076f630(s);
        }
        Unk_HashTable<U32, U32>::Advance(it);
    }
}

// @func 0x00775cb0
// INFERRED: per-frame hook: sub_0bbdbc0 when field_3d is set, then sub_076a560.
void sub_0775cb0(Unk_SsManager* pMgr)
{
    if (pMgr->field_3d)
        sub_0bbdbc0();
    sub_076a560();
}

struct Unk_SsRelocateArgs
{
    I64       m_delta;
    uintptr_t m_lo;
    uintptr_t m_hi;
};

// @func 0x00775cd0
// INFERRED: relocate every SsTrackGroupProcess under "RootTree".
void sub_0775cd0(Unk_SsManager* pMgr, I64 delta, uintptr_t lo, uintptr_t hi)
{
    (void)pMgr;
    Unk_SsRelocateArgs args = { delta, lo, hi };
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_0775d10, &args);
}

// @func 0x00775d10
// Walk callback of sub_0775cd0 (type id 0xb80f53f8 = SsTrackGroupProcess).
bool sub_0775d10(Process* p, void* pData)
{
    if (p->field_30 == 0xb80f53f8u) {
        const Unk_SsRelocateArgs* a = (const Unk_SsRelocateArgs*)pData;
        sub_0774ff0((SsTrackGroupProcess*)p, a->m_delta, a->m_lo, a->m_hi);
    }
    return true;
}

// @func 0x00775d40
// INFERRED: kill the track groups of script 0xe73c8027 under "RootTree".
void sub_0775d40(Unk_SsManager* pMgr)
{
    (void)pMgr;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_0775d60, NULL);
}

// @func 0x00775d60
// Walk callback of sub_0775d40.
bool sub_0775d60(Process* p, void* pData)
{
    (void)pData;
    if (p->field_30 == 0xb80f53f8u &&
        sub_07740d0(&((SsTrackGroupProcess*)p)->m_group) == 0xe73c8027u)
        sub_0a7f5b0(p);
    return true;
}

// @func 0x00775da0
U32 sub_0775da0(Unk_SsManager* pMgr)
{
    (void)pMgr;
    return g_163b5b0.field_4088;
}

// @func 0x00775db0
// INFERRED: audio prefetch entry of a sound id (tail call).
void* sub_0775db0(Unk_SsManager* pMgr, U32 id)
{
    (void)pMgr;
    return sub_06fc2a0(&g_163b5b0.m_prefetch, id);
}

// ---------------------------------------------------------------------------
// Audio prefetch spheres
// ---------------------------------------------------------------------------

// @func 0x00775dc0
// INFERRED: take the first free slot, store the sphere and the record; -1 when full.
I64 sub_0775dc0(Unk_SsManager* pMgr, void* pRecord, const Unk_Vec4* pPosRadius)
{
    (void)pMgr;
    I64 slot = -1;
    for (U32 w = 0; w < 8; ++w) {
        const U64 bit = ~g_163b5b0.m_used[w] & (g_163b5b0.m_used[w] + 1);
        if (bit != 0) {
            slot = (I64)(w * 64 + (63 - __builtin_clzll(bit)));
            break;
        }
    }
    if (slot == -1)
        return -1;
    g_163b5b0.m_used[(U64)slot >> 6] |= 1ull << (slot & 63);
    g_163b5b0.m_spheres[slot] = pPosRadius->m;
    g_163b5b0.m_records[slot] = pRecord;
    return slot;
}

// @func 0x00775ee0
// INFERRED: free a slot.
void sub_0775ee0(Unk_SsManager* pMgr, I64 slot)
{
    (void)pMgr;
    if (slot == -1)
        return;
    g_163b5b0.m_used[(U64)slot >> 6] &= ~(1ull << (slot & 63));
    g_163b5b0.m_records[slot] = NULL;
}

// @func 0x00775f20
// INFERRED: first used slot, -1 when none.
I64 sub_0775f20(Unk_SsManager* pMgr)
{
    (void)pMgr;
    for (U32 w = 0; w < 8; ++w) {
        const U64 v = g_163b5b0.m_used[w];
        if (v != 0)
            return (I64)(w * 64 + 63) - __builtin_clzll(v & (0 - v));
    }
    return -1;
}

// @func 0x00775fd0
// INFERRED: next used slot after `slot`, -1 when none.
I64 sub_0775fd0(Unk_SsManager* pMgr, U64 slot)
{
    (void)pMgr;
    U64 w = slot >> 6;
    const U64 b = 1ull << (slot & 63);
    U64 v = g_163b5b0.m_used[w] & ~((b - 1) | b);
    v &= 0 - v;
    if (v != 0)
        return (I64)(slot | 63) - __builtin_clzll(v);
    while (++w < 8) {
        U64 x = g_163b5b0.m_used[w];
        x &= 0 - x;
        if (x != 0)
            return (I64)(w * 64 | 63) - __builtin_clzll(x);
    }
    return -1;
}

// @func 0x00776060
void* sub_0776060(Unk_SsManager* pMgr, I64 slot)
{
    (void)pMgr;
    return slot != -1 ? g_163b5b0.m_records[slot] : NULL;
}

// @func 0x00776080
// INFERRED: sphere of a used slot, NULL otherwise.
const Unk_Vec4* sub_0776080(Unk_SsManager* pMgr, U64 slot)
{
    (void)pMgr;
    if (slot == (U64)-1)
        return NULL;
    if (!((g_163b5b0.m_used[slot >> 6] >> (slot & 63)) & 1))
        return NULL;
    return (const Unk_Vec4*)&g_163b5b0.m_spheres[slot];
}

// @func 0x007760c0
// INFERRED: for every sphere that contains `pos` (strictly), prefetch its sound
// ids: ids already in the prefetch list go to the game interface (slot +0x100),
// the others to the arm object g_1622210.  Skipped when field_42 is set.
void sub_07760c0(Unk_SsManager* pMgr, const Unk_Vec4* pos)
{
    (void)pMgr;
    if (g_1642b90.field_42)
        return;
    for (I64 slot = sub_0775f20(&g_1642b90); slot != -1; slot = sub_0775fd0(&g_1642b90, (U64)slot)) {
        const __m128 c = g_163b5b0.m_spheres[slot];
        const __m128 d = _mm_sub_ps(pos->m, c);
        const __m128 r2 = UnkV_Splat3(_mm_mul_ps(c, c));
        const __m128 d2 = UnkV_Dot3(d, d);
        if (_mm_movemask_ps(_mm_cmplt_ps(d2, r2)) != 0xf)
            continue;
        const Unk_SsAudioRegion* r = (const Unk_SsAudioRegion*)g_163b5b0.m_records[slot];
        const U32* pId = r->m_pIds;
        for (U32 n = r->m_count; n != 0; --n, ++pId) {
            if (sub_06fc320(&g_163b5b0.m_prefetch, pId)) {
                // UNRESOLVED: slot +0x100 of the game interface (g_1524a70.field_00), arg = id.
                void* gi = (void*)g_1524a70.field_00;
                typedef void (*Fn)(void*, U32);
                (*(Fn*)(*(U8**)gi + 0x100))(gi, *pId);
            } else {
                sub_070bc90(g_1622210, *pId, 0, 2);
            }
        }
    }
}

// @func 0x007762e0
void sub_07762e0()
{
}

// Extra spawn data (stack object whose address goes to spawn info field_28).  [V]
struct Unk_SsSpawnExtra
{
    void* m_p;     // +0x00
    U8    m_b;     // +0x08
    U32   m_u;     // +0x0c (set by sub_07763a0 only)
};

// @func 0x007762f0
// INFERRED: spawn a script process: type `typeId` (0 = 0xc013a7cd) under
// "ScriptTree"; field_3c = script id, field_78 = a2, field_30 = a3, field_28 =
// &{a6, a4}.
SsProcess* sub_07762f0(Unk_SsManager* pMgr, StringId32 scriptId, void* a2, void* a3,
                       bool a4, StringId32 typeId, void* a6)
{
    (void)pMgr;
    Unk_SsSpawnExtra extra;
    extra.m_p = a6;
    extra.m_b = a4;
    Unk_SpawnInfo_14ed1f0 info(typeId ? typeId : 0xc013a7cdu, g_1769bb0.field_f0);
    info.field_30 = a3;
    info.field_3c = scriptId;
    info.field_78 = (U64)a2;
    info.field_28 = &extra;
    return (SsProcess*)sub_0a80bb0(&info, NULL);
}

// Spawn request read by sub_07763a0.  [V offsets, I roles]
struct Unk_SsSpawnRequest
{
    StringId32 m_scriptId;   // +0x00 -> spawn info field_3c
    U32        pad_04;
    void*      field_08;     // +0x08 -> field_78
    void*      field_10;     // +0x10 -> field_30
    U8         field_18;     // +0x18 -> extra.m_b
    U8         pad_19[3];
    StringId32 m_typeId;     // +0x1c 0 = 0xc013a7cd
    void*      field_20;     // +0x20 -> extra.m_p
    Process*   m_pParent;    // +0x28 NULL = "ScriptTree"
    U32        field_30;     // +0x30 -> extra.m_u
};

// @func 0x007763a0
// INFERRED: spawn a script process from a request structure.
SsProcess* sub_07763a0(Unk_SsManager* pMgr, const Unk_SsSpawnRequest* pReq)
{
    (void)pMgr;
    const StringId32 type = pReq->m_typeId ? pReq->m_typeId : 0xc013a7cdu;
    Unk_SsSpawnExtra extra;
    extra.m_p = pReq->field_20;
    Process* parent = pReq->m_pParent ? pReq->m_pParent : g_1769bb0.field_f0;
    extra.m_b = pReq->field_18;
    extra.m_u = pReq->field_30;
    Unk_SpawnInfo_14ed1f0 info(type, parent);
    info.field_3c = pReq->m_scriptId;
    info.field_28 = &extra;
    info.field_30 = pReq->field_10;
    info.field_78 = (U64)pReq->field_08;
    return (SsProcess*)sub_0a80bb0(&info, NULL);
}

// ---------------------------------------------------------------------------
// Logging
// ---------------------------------------------------------------------------

// @func 0x00776450
// INFERRED: script log (printf-style), see sub_07764e0.
void sub_0776450(Unk_SsManager* pMgr, int flags, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    sub_07764e0(pMgr, flags, fmt, args);
    va_end(args);
}

// @func 0x007764e0
// INFERRED: format into g_163b5b0.m_message when `level` passes the threshold (field_18
// while field_48 != 0, else field_10) and, unless field_2a, only for a selected
// script instance.  The group/track names and the group time are computed and
// not used (the print itself is compiled out [I]).
void sub_07764e0(Unk_SsManager* pMgr, int level, const char* fmt, va_list args)
{
    const I32 threshold = pMgr->field_48 ? pMgr->field_18 : pMgr->field_10;
    if (threshold < 1 || threshold < level)
        return;
    SsInstance* pInst = sub_07624b0(sub_0761c10(), -1);
    Unk_SsGroupInstance* pGroup = sub_0762560(sub_0761c10(), -1);
    if (!pMgr->field_2a) {
        Unk_SpinLockAcquire(&pMgr->m_selection.m_lock.m_word);
        const U32 count = pMgr->m_selection.m_count;
        Unk_SpinLockRelease(&pMgr->m_selection.m_lock.m_word);
        if (count == 0 || pInst == NULL || pGroup == NULL || !sub_0776800(pMgr, pInst))
            return;
    }
    vsnprintf(g_163b5b0.m_message, 0x3ff, fmt, args);
    g_163b5b0.m_message[0x3ff] = 0;
    if (pGroup == NULL)
        return;
    GetGroupName(sub_0761c10(), -1);
    GetTrackName(sub_0761c10(), -1);
    sub_07745f0(pGroup);
}

// @func 0x00776650
// INFERRED: log in the context of a track group: inside a running context call
// sub_07764e0 directly, otherwise push a temporary context for (group, track).
void sub_0776650(Unk_SsManager* pMgr, int flags, Unk_SsGroupInstance* pGroup,
                 Unk_SsTrackInstance* pTrack, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    if (sub_0761d60() && sub_0762560(sub_0761c10(), -1) != NULL) {
        sub_07764e0(pMgr, flags, fmt, args);
    } else {
        sub_07618f0();
        SsContext* ctx = sub_0761d40();
        BeginExec(ctx, sub_0774510(pGroup), pGroup, pTrack, NULL, NULL);
        sub_07764e0(pMgr, flags, fmt, args);
        EndExec(sub_0761d40());
        sub_0761a70();
    }
    va_end(args);
}

// @func 0x00776780
// INFERRED: number of selected ids (read under the selection lock).
U32 sub_0776780(Unk_SsManager* pMgr)
{
    Unk_SpinLockAcquire(&pMgr->m_selection.m_lock.m_word);
    const U32 n = pMgr->m_selection.m_count;
    Unk_SpinLockRelease(&pMgr->m_selection.m_lock.m_word);
    return n;
}

// @func 0x00776800
// INFERRED: is the owner of `pInst` selected (its snapshot's user id is in the
// selection)?
bool sub_0776800(Unk_SsManager* pMgr, SsInstance* pInst)
{
    Process* p = Unk_ProcessFromHandle(pInst->m_pOwnerRec, pInst->m_ownerPid);
    if (p == NULL)
        return false;
    if (p->m_pHandle == NULL || p->field_8c == 0)
        return false;
    Process* self = p->m_pHandle->m_pProcess;
    if (self == NULL || self->field_8c != p->field_8c)
        return false;
    ProcessSnapshot* s = Unk_SsSnapshotOf(self);
    if (s == NULL)
        return false;
    return pMgr->m_selection.sub_0bead10(s->field_20);
}

// @func 0x00776930
// Empty ("Dump All Running Scripts to TTY" per the menu caller).
void sub_0776930(Unk_SsManager* pMgr)
{
    (void)pMgr;
}

// @func 0x00776940
void sub_0776940()
{
}

// @func 0x00776950
// Walk callback of sub_0776a80: append active game objects (max 0x80; returning
// false stops the walk when full).
static bool sub_0776950(Process* p, void* pData)
{
    Unk_SsIgcList* list = (Unk_SsIgcList*)pData;
    Process* go = sub_07dbfd0(p);
    if (go == NULL)
        return true;
    if (sub_07e3d80(go) == 0)
        return true;
    const U32 n = list->m_count;
    if (n < 0x80) {
        Unk_SsIgcEntry* e = &list->m_storage[n];
        e->m_pObj = go;
        e->m_time = sub_07e3d90(go);
        list->m_sorted[n] = e;
        list->m_count = n + 1;
        return true;
    }
    return false;
}

// @func 0x007769e0
static int CompareGos(const Unk_SsIgcEntry* pGoA, const Unk_SsIgcEntry* pGoB)
{
    RECON_ASSERT(pGoA, "pGoA", s_file, "CompareGos", 0x4dd);
    RECON_ASSERT(pGoB, "pGoB", s_file, "CompareGos", 0x4de);
    return pGoA->m_time > pGoB->m_time ? 1 : -1;
}

typedef int (*Unk_SsIgcCompare)(const Unk_SsIgcEntry*, const Unk_SsIgcEntry*);
void sub_0779db0(Unk_SsIgcEntry** arr, int n, Unk_SsIgcCompare cmp, int* istack, int bufferSize);

// INFERRED: the bigsort.h front end of sub_0779db0 (inlined): a temporary stack of
// 2 ints per element; its size in bytes is passed as the stack size, as in the image.
static inline void Unk_SsQuickSort(Unk_SsIgcEntry** arr, U64 n, Unk_SsIgcCompare cmp)
{
    if (n > 1) {
        ScopedTempAllocator tmp("", 0, "");
        // Q14: one byte count for the allocation and the argument (a single shl, 0x776ae0).
        const U64 size = n * 2 * sizeof(int);
        int* stack = (int*)operator new[](size);
        sub_0779db0(arr, (int)n, cmp, stack, (int)size);
    }
}

// @func 0x00776a80
// INFERRED: list the active game objects under "RootTree", sorted by CompareGos.
void sub_0776a80(Unk_SsIgcList* pOut)
{
    pOut->m_count = 0;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, sub_0776950, pOut);
    Unk_SsQuickSort(pOut->m_sorted, pOut->m_count, CompareGos);
}

// Message kind of a log level: 7 -> 0, 1..7 -> level, other -> 0.  [V]
static inline int Unk_SsMsgKind(int level)
{
    const U32 k = (level == 7) ? 0xffffffffu : (U32)(level - 1);
    return k < 7 ? (int)k + 1 : 0;
}

// @func 0x00776b20
// INFERRED: print to message channel 0x11 with the kind of `level`; also to the
// script log (sub_0bbbc80) when `toScriptLog`.  The va_list is reused (as compiled).
void sub_0776b20(Unk_SsManager* pMgr, int level, bool toScriptLog, const char* fmt, ...)
{
    (void)pMgr;
    va_list args;
    va_start(args, fmt);
    const int kind = Unk_SsMsgKind(level);
    Unk_MsgOutput* out = sub_0c845c0(0x11);
    out->vtbl->slot_48(out, kind);
    out->vtbl->slot_30(out, fmt, args, NULL);
    out->vtbl->slot_48(out, 0);
    if (toScriptLog) {
        char buf[0x200];
        vsnprintf(buf, 0x1ff, fmt, args);
        buf[0x1ff] = 0;
        sub_0bbbc80(buf);
    }
    va_end(args);
}

// @func 0x00776c50
// va_list form of sub_0776b20.
void sub_0776c50(Unk_SsManager* pMgr, int level, bool toScriptLog, const char* fmt, va_list args)
{
    (void)pMgr;
    const int kind = Unk_SsMsgKind(level);
    Unk_MsgOutput* out = sub_0c845c0(0x11);
    out->vtbl->slot_48(out, kind);
    out->vtbl->slot_30(out, fmt, args, NULL);
    out->vtbl->slot_48(out, 0);
    if (toScriptLog) {
        char buf[0x200];
        vsnprintf(buf, 0x1ff, fmt, args);
        buf[0x1ff] = 0;
        sub_0bbbc80(buf);
    }
}

// @func 0x00776d00
// INFERRED: script log only (va_list form of sub_0776f80).
void sub_0776d00(Unk_SsManager* pMgr, int level, const char* fmt, va_list args)
{
    (void)pMgr;
    (void)level;
    char buf[0x200];
    vsnprintf(buf, 0x1ff, fmt, args);
    buf[0x1ff] = 0;
    sub_0bbbc80(buf);
}

// @func 0x00776d40
void sub_0776d40(Unk_SsManager* pMgr, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    sub_0776dd0(pMgr, fmt, args);
    va_end(args);
}

// @func 0x00776dd0
// INFERRED: script message: prefixed with the owner's name when running inside a
// script instance whose owner is alive, otherwise printed as kind 1 (error).
void sub_0776dd0(Unk_SsManager* pMgr, const char* fmt, va_list args)
{
    if (pMgr->field_29 || (I32)sub_0bedbd0() > g_179f860 || (g_1525eb0 & 2))
        return;
    char buf[0x200];
    if (sub_0761d60()) {
        SsInstance* pInst = sub_07624b0(sub_0761c10(), -1);
        if (pInst) {
            Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&pInst->m_pOwnerRec);
            if (p) {
                vsnprintf(buf, 0x200, fmt, args);
                sub_0776b20(pMgr, 1, true, "%s: %s", p->vf_30(), buf);
                return;
            }
        }
    }
    Unk_MsgOutput* out = sub_0c845c0(0x11);
    out->vtbl->slot_48(out, 1);
    out->vtbl->slot_30(out, fmt, args, NULL);
    out->vtbl->slot_48(out, 0);
    vsnprintf(buf, 0x1ff, fmt, args);
    buf[0x1ff] = 0;
    sub_0bbbc80(buf);
}

// @func 0x00776f80
void sub_0776f80(Unk_SsManager* pMgr, int level, const char* fmt, ...)
{
    (void)pMgr;
    (void)level;
    va_list args;
    va_start(args, fmt);
    char buf[0x200];
    vsnprintf(buf, 0x1ff, fmt, args);
    buf[0x1ff] = 0;
    sub_0bbbc80(buf);
    va_end(args);
}

// @func 0x00777050
void sub_0777050()
{
}

// @func 0x00777060
// "Clear State Script Messages" (menu caller): remove every shown text.
void sub_0777060(Unk_SsManager* pMgr)
{
    (void)pMgr;
    Unk_SsTextClear(&g_163b370);
}

// @func 0x00777130
void sub_0777130(Unk_SsManager* pMgr)
{
    ++pMgr->field_48;
}

// @func 0x00777140
void sub_0777140(Unk_SsManager* pMgr)
{
    if (pMgr->field_48 != 0)
        --pMgr->field_48;
}

// @func 0x00777150
// INFERRED: end of frame: latch whether the counters moved, clear them.
void sub_0777150(Unk_SsManager* pMgr)
{
    pMgr->field_40 = pMgr->field_4c[0] != 0;
    pMgr->field_41 = pMgr->field_4c[1] != 0;
    pMgr->field_4c[0] = 0;
    pMgr->field_4c[1] = 0;
}

// @func 0x00777170
// INFERRED: per-frame update of the text printer and the deferred-event hooks.
void sub_0777170()
{
    if (g_163b5b0.m_pTextPrinter)
        sub_0ba9400(g_163b5b0.m_pTextPrinter);
    if (g_1642b90.field_39) {
        g_1642b90.field_39 = 0;
        sub_0a72f30();
    }
    if (g_1642b90.field_38)
        sub_0a72f50();
    if (g_163b5b0.m_pTextPrinter)
        sub_0ba9640(g_163b5b0.m_pTextPrinter);
}

// @func 0x007771d0
Unk_SsTextPrinter* sub_07771d0()
{
    return g_163b5b0.m_pTextPrinter;
}

// @func 0x007771e0
// INFERRED: hand a pending request to the debug menu (g_1524a70.field_20) unless
// it is busy (byte +0x17).
void sub_07771e0(Unk_SsManager* pMgr)
{
    if (pMgr->field_46 && !g_1524a70.field_20->field_17) {
        sub_0a30870((Unk_1568970*)g_1524a70.field_20, 1);   // startup.h types the argument Unk_1568970*
        pMgr->field_46 = 0;
    }
}

// @func 0x00777220
void sub_0777220(Unk_SsManager* pMgr, int index)
{
    ++pMgr->field_4c[index];
}

// @func 0x00777230
// INFERRED: remember the owner of `pInst` as the region-context sender (NULL clears).
void sub_0777230(Unk_SsManager* pMgr, SsInstance* pInst)
{
    if (pInst == NULL) {
        pMgr->m_senderRec = NULL;
        pMgr->m_senderPid = 0;
        return;
    }
    // Q14: declaration order follows the original's register order.
    U32 pid = 0;
    Unk_ProcessHandleRec* rec = NULL;
    Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&pInst->m_pOwnerRec);
    if (p) {
        rec = p->m_pHandle;
        pid = p->field_8c;
    }
    pMgr->m_senderRec = rec;
    pMgr->m_senderPid = pid;
}

// @func 0x00777300
// INFERRED: SsInstance of the remembered sender (asks it with message 0xdbb01bf4,
// as sub_0764c10 does); NULL when gone or flagged (m_flags bit 1).
SsInstance* sub_0777300(Unk_SsManager* pMgr)
{
    Process* p = Unk_ProcessFromHandle(pMgr->m_senderRec, pMgr->m_senderPid);
    if (p == NULL || (p->m_flags & 2))
        return NULL;
    Unk_BoxedValue a0, a1, a2, a3, r;
    a0.m_value = 0; a0.m_type = 0;
    a1.m_value = 0; a1.m_type = 0;
    a2.m_value = 0; a2.m_type = 0;
    a3.m_value = 0; a3.m_type = 0;
    sub_0a71ca0(&r, NULL, 0, 0xdbb01bf4u, p->m_pHandle, p->field_8c, &a3, &a2, &a1, &a0);
    if (r.m_type == 0)
        return NULL;
    return (SsInstance*)((const BoxedValue*)&r)->GetPointer();
}

// ---------------------------------------------------------------------------
// Broadcasts
// ---------------------------------------------------------------------------

// @func 0x00777390
// INFERRED: broadcast an event (sender = context process) to every script instance.
void sub_0777390(Unk_SsManager* pMgr, StringId32 msg, const Unk_BoxedValue* p0, const Unk_BoxedValue* p1,
                 const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    Process* ctx = GetContextProcess();
    Unk_Event ev;
    sub_0084f80(&ev, msg, ctx ? ctx->m_pHandle : NULL, ctx ? ctx->field_8c : 0, p0, p1, p2, p3);
    sub_0777420(pMgr, &ev);
    sub_0a72680(&ev);
}

// @func 0x00777420
// INFERRED: broadcast `pEvent` to every process with a script instance; when events
// cannot be sent now (sub_0a78070) it is queued for the script event queue with
// flag bit 1.  pMgr is unused (callers do not even load it).
void sub_0777420(Unk_SsManager* pMgr, Unk_Event* pEvent)
{
    (void)pMgr;
    if (sub_0a78070(&g_1769bb0)) {
        pEvent->m_flags |= 2;
        sub_0a72240(&g_176fdb0, pEvent, NULL, 0);
        return;
    }
    ScopedTempAllocator tmp("", 0, "");
    Unk_SsHandle* list = NULL;
    for (U32 n = CollectSsInstances(&list), i = 0; n != 0; --n, ++i) {
        Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&list[i]);
        if (p)
            sub_0a72050(pEvent, p, false);
    }
}

// @func 0x00777560
// Handles of every process in the instance ring that still has an SsInstance;
// the array is allocated with new[] (callers use a temp allocator).
U32 CollectSsInstances(Unk_SsHandle** pOut)
{
    Unk_SpinLockAcquire(&g_163b5b0.m_ringLock);
    Unk_SsHandle* arr = new Unk_SsHandle[(I32)g_163b5b0.m_numSsInstances];
    U32 count = 0;
    for (ProcessListNode* n = g_163b5b0.m_instanceRing.m_pNext; n != g_163b5b0.m_instanceRing.Sentinel(); n = n->m_pNext) {
        if (n == NULL || !n->IsValidNode())
            continue;
        if (sub_0764c10(n->GetProcess()) == NULL)
            continue;
        RECON_ASSERT(count < g_163b5b0.m_numSsInstances, "countOut < s_priv.m_numSsInstances", s_file,
                     "CollectSsInstances", 0x104);
        arr[count].m_id = n->m_id;
        arr[count].m_pRec = n->m_pRec;
        ++count;
    }
    *pOut = arr;
    Unk_SpinLockRelease(&g_163b5b0.m_ringLock);
    return count;
}

// ---------------------------------------------------------------------------
// SsBroadcastFutureEvent
// ---------------------------------------------------------------------------

SsBroadcastFutureEvent::SsBroadcastFutureEvent()
{
    pad_4fc = 0;   // fire frame [I]
}

// @func 0x007776d0
// Type factory (DB name 'SsBroadcastFutureEvent::$TypeFactory').  b = memory
// (operator new(0x500) when NULL).
static void* SsBroadcastFutureEvent_TypeFactory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(SsBroadcastFutureEvent));
    return new (b) SsBroadcastFutureEvent();
}

// @func 0x00777740
// INFERRED: broadcast an event to every script instance `*pDelay` frames from now
// (spawns an SsBroadcastFutureEvent, type SID 0x99b6a347).
void sub_0777740(Unk_SsManager* pMgr, const I32* pDelay, StringId32 msg, const Unk_BoxedValue* p0,
                 const Unk_BoxedValue* p1, const Unk_BoxedValue* p2, const Unk_BoxedValue* p3)
{
    (void)pMgr;
    Process* ctx = GetContextProcess();
    Unk_Event ev;
    sub_0084f80(&ev, msg, ctx ? ctx->m_pHandle : NULL, ctx ? ctx->field_8c : 0, p0, p1, p2, p3);
    const I32 delay = *pDelay;
    Process* p = sub_0a754a0(&ev, 0x99b6a347u);
    if (p)
        ((SsBroadcastFutureEvent*)p)->pad_4fc = (U32)(delay + Unk_SsFrame());
    sub_0a72680(&ev);
}

// @func 0x00777800
// INFERRED: same for an existing event.
void sub_0777800(Unk_SsManager* pMgr, const I32* pDelay, const Unk_Event* pEvent)
{
    (void)pMgr;
    const I32 delay = *pDelay;
    Process* p = sub_0a754a0(pEvent, 0x99b6a347u);
    if (p)
        ((SsBroadcastFutureEvent*)p)->pad_4fc = (U32)(delay + Unk_SsFrame());
}

// @func 0x00777840
// INFERRED: kill every process running script `scriptId` (slot +0x138 result gets
// byte +0x50 bit 2 first).
void sub_0777840(Unk_SsManager* pMgr, StringId32 scriptId)
{
    (void)pMgr;
    ScopedTempAllocator tmp("", 0, "");
    Unk_SsHandle* list = NULL;
    for (U32 n = CollectSsInstances(&list), i = 0; n != 0; --n, ++i) {
        Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&list[i]);
        if (p == NULL)
            continue;
        SsInstance* pInst = sub_0764c10(p);
        if (pInst == NULL || pInst->field_20 != scriptId)
            continue;
        U8* r = (U8*)p->vf_138();
        if (r)
            r[0x50] |= 4;
        sub_0a7f5b0(p);
    }
}

// @func 0x00777980
// INFERRED: call fn(instance, data) for every script instance.
void sub_0777980(Unk_SsManager* pMgr, void (*fn)(SsInstance*, void*), void* pData)
{
    (void)pMgr;
    if (fn == NULL)
        return;
    ScopedTempAllocator tmp("", 0, "");
    Unk_SsHandle* list = NULL;
    for (U32 n = CollectSsInstances(&list), i = 0; n != 0; --n, ++i) {
        Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&list[i]);
        SsInstance* pInst = sub_0764c10(p);   // also called with NULL (as compiled)
        if (pInst)
            fn(pInst, pData);
    }
}

// ---------------------------------------------------------------------------
// Selection
// ---------------------------------------------------------------------------

// @func 0x00777ab0
bool sub_0777ab0(Unk_SsManager* pMgr, U32 userId)
{
    return pMgr->m_selection.sub_0bead10(userId);
}

// @func 0x00777ac0
void sub_0777ac0(Unk_SsManager* pMgr, U32 userId, bool select)
{
    if (select) {
        if (!pMgr->m_selection.sub_0bead10(userId))
            pMgr->field_20 = 0;
        pMgr->m_selection.sub_0beab90(userId);
    } else {
        pMgr->m_selection.sub_0beac50(userId);
    }
}

// @func 0x00777b20
void sub_0777b20(Unk_SsManager* pMgr, U32 userId)
{
    if (pMgr->m_selection.sub_0bead10(userId)) {
        pMgr->m_selection.sub_0beac50(userId);
    } else {
        if (!pMgr->m_selection.sub_0bead10(userId))
            pMgr->field_20 = 0;
        pMgr->m_selection.sub_0beab90(userId);
    }
}

// @func 0x00777b90
// INFERRED: select / deselect the owner of `pInst` (by its snapshot's user id).
// The snapshot type test result is not checked for NULL (as compiled).
void sub_0777b90(Unk_SsManager* pMgr, SsInstance* pInst, bool select)
{
    Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&pInst->m_pOwnerRec);
    if (p == NULL)
        return;
    Unk_ProcessHandleRec* rec = p->m_pHandle;
    const U32 pid = p->field_8c;
    if (pid == 0 || rec == NULL)
        return;
    Process* self = rec->m_pProcess;
    if (self == NULL || self->field_8c != pid)
        return;
    ProcessSnapshot* s = (ProcessSnapshot*)self->field_80;
    sub_0a73a90(s);   // result unused (as compiled)
    ProcessSnapshot* snap = Unk_TypeRecordIsA(s->m_pTypeRecord, sub_0a73930()) ? s : NULL;
    const U32 id = snap->field_20;
    if (select)
        pMgr->m_selection.sub_0beab90(id);
    else
        pMgr->m_selection.sub_0beac50(id);
}

// @func 0x00777d20
// INFERRED: toggle the selection of the owner of `pInst`.
void sub_0777d20(Unk_SsManager* pMgr, SsInstance* pInst)
{
    sub_0777b90(pMgr, pInst, !sub_0776800(pMgr, pInst));
}

// @func 0x00777d50
void sub_0777d50(Unk_SsManager* pMgr)
{
    pMgr->m_selection.sub_0beadc0();
}

// @func 0x00777d60
// INFERRED: merge the positions of the selected script instances (up to 0x40) into
// *pOut (first one replaces xyz, keeps w; the rest go through sub_0c741f0).
// Returns whether any was found.
bool sub_0777d60(Unk_SsManager* pMgr, Unk_Vec4* pOut)
{
    pOut->m = _mm_setzero_ps();
    Unk_SsHandle handles[0x40];
    const U32 n = sub_0a75ae0(&pMgr->m_selection, handles, 0x40);
    bool found = false;
    for (U32 i = 0; i < n; ++i) {
        Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&handles[i]);
        if (p == NULL)
            continue;
        SsInstance* pInst = sub_0764c10(p);
        if (pInst == NULL)
            continue;
        Locator loc;
        sub_0763c50(&loc, pInst, NULL);
        const Unk_Vec4 pos = loc.m_pos;
        if (!found)
            pOut->m = _mm_blend_ps(pos.m, pOut->m, 8);
        else
            sub_0c741f0(pOut, pos);
        found = true;
    }
    return found;
}

// @func 0x007783f0
bool sub_07783f0(Unk_SsManager* pMgr)
{
    return !pMgr->field_47;
}

// @func 0x00778400
void sub_0778400(Unk_SsManager* pMgr, bool b)
{
    pMgr->field_47 = !b;
}

// ---------------------------------------------------------------------------
// Region context, instance ring
// ---------------------------------------------------------------------------

// @func 0x00778410
// Non-zero sender: take m_regionContextLock and store it; zero: release.
void SetRegionContextSender(Unk_SsManager* pMgr, StringId32 sender)
{
    if (sender == 0) {
        RECON_ASSERT(pMgr->m_regionContextLock.m_word != 0, "m_regionContextLock.IsLocked()", s_file,
                     "SetRegionContextSender", 0x746);
        pMgr->m_regionContextSender = 0;
        Unk_SpinLockRelease(&pMgr->m_regionContextLock.m_word);
        return;
    }
    Unk_SpinLockAcquire(&pMgr->m_regionContextLock.m_word);
    pMgr->m_regionContextSender = sender;
}

// @func 0x007784e0
StringId32 sub_07784e0(Unk_SsManager* pMgr)
{
    return pMgr->m_regionContextSender;
}

// @func 0x007784f0
// Add the owner of a new script instance to the instance ring (front).
void OnSpawnStateScript(Unk_SsManager* pMgr, SsInstance* pInst)
{
    pMgr->field_47 = 0;
    ProcessListNode* pNode;
    {
        Unk_ScopedProcessWriteLock lock("", 0, "");
        pNode = ProcessListNode::Alloc(Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&pInst->m_pOwnerRec));
    }
    if (pNode == NULL)
        return;
    Unk_SpinLockAcquire(&g_163b5b0.m_ringLock);
    RECON_ASSERT(pNode->IsValidNode(), "pNode->IsValidNode()", s_file, "OnSpawnStateScript", 0x76c);
    ProcessListNode* first = g_163b5b0.m_instanceRing.m_pNext;
    pNode->m_pPrev = first->m_pPrev;
    pNode->m_pNext = first;
    first->m_pPrev = pNode;
    pNode->m_pPrev->m_pNext = pNode;
    ++g_163b5b0.m_numSsInstances;
    Unk_SpinLockRelease(&g_163b5b0.m_ringLock);
}

// @func 0x00778670
// OnDestroyStateScript (assert function name): remove the owner's node.
void sub_0778670(Unk_SsManager* pMgr, SsInstance* pInst)
{
    pMgr->field_47 = 0;
    Process* p = Unk_ProcessFromHandle(*(const Unk_ProcessHandle*)&pInst->m_pOwnerRec);
    if (p == NULL)
        return;
    Unk_SpinLockAcquire(&g_163b5b0.m_ringLock);
    for (ProcessListNode* n = g_163b5b0.m_instanceRing.m_pNext; n != g_163b5b0.m_instanceRing.Sentinel(); n = n->m_pNext) {
        if (n == NULL)
            continue;
        RECON_ASSERT(!n || n->IsValidNode(), "!pNode || pNode->IsValidNode()", s_file,
                     "OnDestroyStateScript", 0x78d);
        if (n->GetProcess() == p) {
            --g_163b5b0.m_numSsInstances;
            n->Free();
            break;
        }
    }
    Unk_SpinLockRelease(&g_163b5b0.m_ringLock);
}

// @func 0x007787f0
// Source file of a script path; the lookup is compiled out in this build (returns
// NULL).  The only caller, the call-stack dump sub_0762be0 (TU 756), passes the
// script's source path.
SsSourceFile* sub_07787f0(Unk_SsManager* pMgr, const char* path)
{
    (void)pMgr;
    (void)path;
    return NULL;
}

// ---------------------------------------------------------------------------
// Source-file table
// ---------------------------------------------------------------------------

// @func 0x00778800
// INFERRED: erase one entry of the source-file table, deleting its SsSourceFile.
void sub_0778800(void* pUnused, Unk_SsSourceIter it)
{
    (void)pUnused;
    SsSourceFile* f = it.node->value;
    if (f) {
        sub_095b390(f);
        operator delete(f);
    }
    g_163b5b0.m_sources.Erase(it);
}

// @func 0x00778890
// INFERRED: delete every SsSourceFile and empty the table.
void sub_0778890()
{
    Unk_HashTable<U32, SsSourceFile*>::Node* end = g_163b5b0.m_sources.EndNode();
    for (Unk_SsSourceIter it = Unk_SsTableBegin(&g_163b5b0.m_sources); it.node != end;
         Unk_HashTable<U32, SsSourceFile*>::Advance(it)) {
        SsSourceFile* f = it.node->value;
        if (f) {
            sub_095b390(f);
            operator delete(f);
        }
    }
    // A second, empty iteration over the table follows in the image.  UNRESOLVED.
    for (Unk_SsSourceIter it = Unk_SsTableBegin(&g_163b5b0.m_sources); it.node != g_163b5b0.m_sources.EndNode();
         Unk_HashTable<U32, SsSourceFile*>::Advance(it)) {
    }
    g_163b5b0.m_sources.RelinkPool();
    memset(g_163b5b0.m_sources.m_buckets, 0, (size_t)(I64)(I32)g_163b5b0.m_sources.m_numBuckets * 8);
}

// @func 0x00778a10
U32 sub_0778a10()
{
    return 0;
}

// @func 0x00778a20
void sub_0778a20()
{
}

// @func 0x00778a30
void sub_0778a30()
{
}

// @func 0x00778a40
void sub_0778a40()
{
}

// @func 0x00778a50
Unk_SsManagerObserver::Unk_SsManagerObserver()
    : Unk_ScriptObserver("", 0, "", 0x6e1f9470)
{
}

// @func 0x00778a90
void Unk_SsManagerObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                                  Unk_ScriptObserverArg arg)
{
    (void)a; (void)b; (void)key; (void)d; (void)e; (void)arg;
}

// ---------------------------------------------------------------------------
// Text pool
// ---------------------------------------------------------------------------

// @func 0x00778aa0
Unk_SsTextPool::Unk_SsTextPool()
{
    for (int i = 0; i < 16; ++i) {
        m_nodes[i].m_pNext = (i == 15) ? FreeSentinel() : &m_nodes[i + 1];
        m_nodes[i].m_pPrev = (i == 0) ? FreeSentinel() : &m_nodes[i - 1];
    }
    m_free.m_pNext = &m_nodes[0];
    m_free.m_pPrev = &m_nodes[15];
    m_used.m_pNext = (Unk_SsTextNode*)&m_used;
    m_used.m_pPrev = (Unk_SsTextNode*)&m_used;
    m_pPool = this;
    m_list.m_pNext = ListSentinel();
    m_list.m_pPrev = ListSentinel();
}

// @func 0x00778c30
// INFERRED: remove the oldest shown text; false when there is none.
bool sub_0778c30(Unk_SsTextPool* pList)
{
    Unk_SsTextNode* n = pList->m_list.m_pNext;
    if (n == NULL)   // UNRESOLVED: the image tests NULL, not the sentinel
        return false;
    Unk_SsTextRemove(pList, n);
    return true;
}

// @func 0x00778cc0
void sub_0778cc0(Unk_SsTextPool* pList, Unk_SsTextNode* pNode)
{
    if (pNode)
        Unk_SsTextRemove(pList, pNode);
}

// @func 0x00778d50
// INFERRED: draw the shown texts with the text printer and age them; expired
// texts are removed.
void sub_0778d50(Unk_SsTextPool* pList)
{
    if (g_1642b90.field_29 || (I32)sub_0bedbd0() > g_179f860 || (g_1525eb0 & 2))
        return;
    Unk_SsTextPrinter* pr = g_163b5b0.m_pTextPrinter;
    if (pr == NULL)
        return;
    pr->field_48 = *(const U32*)&g_153d930;
    pr->field_4d = g_1642b90.field_32;
    Unk_SsTextNode* n = pList->m_list.m_pNext;
    while (n != pList->ListSentinel()) {
        Unk_SsTextNode* next = n->m_pNext;
        if (n) {
            float rgba[4];
            rgba[0] = (float)n->m_color[0] / 255.0f;
            rgba[1] = (float)n->m_color[1] / 255.0f;
            rgba[2] = (float)n->m_color[2] / 255.0f;
            rgba[3] = (float)n->m_color[3] / 255.0f;
            sub_0ba91c0(pr, rgba, n->m_pText);
            sub_0ba9400(pr);
            n->m_time -= GetProcessDeltaTime();
            if (n->m_time <= 0.0f)
                Unk_SsTextRemove(pList, n);
        }
        n = next;
    }
}

// ---------------------------------------------------------------------------
// ScriptFailDelay
// ---------------------------------------------------------------------------

// Spawn info of ScriptFailDelay (vtable 0x14db900, no slot overrides).  [V]
struct Unk_ScriptFailDelaySpawnInfo : public Unk_SpawnInfo_14ed1f0
{
    Unk_ScriptFailDelaySpawnInfo(StringId32 type, Process* pParent)
        : Unk_SpawnInfo_14ed1f0(type, pParent) {}
    Unk_ProcessHandle m_waiter;   // +0x90 [V] passed to sub_076ea40
    U32               m_arg;      // +0xa0 [V]
};

ScriptFailDelay::ScriptFailDelay()
{
    m_startFrame = 0;
    sub_076e9c0(ActionPtr());
}

// @func 0x00778f20
// Type factory (DB name 'ScriptFailDelay::$TypeFactory').
static void* ScriptFailDelay_TypeFactory(void* a, void* b)
{
    (void)a;
    if (b == NULL)
        b = operator new(sizeof(ScriptFailDelay));
    return new (b) ScriptFailDelay();
}

// @func 0x00778f80
// INFERRED: spawn a ScriptFailDelay (type 0xf4e5c674) under g_1769bb0.field_120.
void sub_0778f80(const Unk_ProcessHandle* pWaiter, U32 arg)
{
    Unk_ScriptFailDelaySpawnInfo info(0xf4e5c674u, g_1769bb0.field_120);
    info.m_waiter = *pWaiter;
    info.m_arg = arg;
    sub_0a80bb0(&info, NULL);
}

// ---------------------------------------------------------------------------
// Observers
// ---------------------------------------------------------------------------

// @func 0x00779020 sym=_ZN21Unk_SsManagerObserverD0Ev
// @func 0x00779010 sym=_ZN21Unk_SsManagerObserverD1Ev
Unk_SsManagerObserver::~Unk_SsManagerObserver()
{
}

// @func 0x00779040 sym=_ZN20Unk_SsScriptObserverD0Ev
// @func 0x00779030 sym=_ZN20Unk_SsScriptObserverD1Ev
Unk_SsScriptObserver::~Unk_SsScriptObserver()
{
}

// Walk data of the reload callbacks.
struct Unk_SsReloadArgs
{
    StateScript* m_pScript;
    U32          m_moduleId;
};

// @func 0x00779050
// INFERRED: a StateScript module was (re)loaded: validate it, re-point running
// instances (field_28 set) or track groups, then (re)enter it in the script table.
// Replacing an existing entry still increments g_163b5b0.field_4088 (as compiled).
void Unk_SsScriptObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                                 Unk_ScriptObserverArg arg)
{
    (void)key; (void)e; (void)arg;
    StateScript* pScript = (StateScript*)d;
    if (pScript == NULL)
        return;
    U32 value = b;
    sub_076f3c0(pScript, "");   // the image passes "" as the second argument
    Unk_SsReloadArgs args = { pScript, a };
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, g_1642b90.field_28 ? sub_0779320 : sub_0779370, &args);
    Unk_SsScriptIter it = g_163b5b0.m_scripts.Find(b);
    if (it.node != g_163b5b0.m_scripts.EndNode())
        g_163b5b0.m_scripts.Erase(it);
    else if (g_163b5b0.m_scripts.m_pDeadList == NULL)
        return;
    sub_07793d0(&g_163b5b0.m_scripts, b, &value, 0);
    ++g_163b5b0.field_4088;
}

// Unload list filled by WalkForUnload (stack object of 0x7791a0).  [N members]
struct Unk_SsUnloadList
{
    StringId32           m_scriptId;                  // +0x0000
    U32                  m_numScriptInstances;        // +0x0004 [N]
    U32                  m_numTrackGroupInstances;    // +0x0008 [N]
    U32                  pad_0c;
    SsInstance*          m_apScriptInst[512];         // +0x0010 [N]
    Unk_SsGroupInstance* m_apTrackGroupInst[512];     // +0x1010 [N]
};

// @func 0x007791a0
// INFERRED: a StateScript module is being unloaded: detach its instances, prepare
// its track groups, and drop it from the script table.
void Unk_SsScriptObserver::vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d,
                                 Unk_ScriptObserverArg arg)
{
    (void)a; (void)key; (void)d; (void)arg;
    Unk_SsUnloadList list;
    list.m_numScriptInstances = 0;
    list.m_numTrackGroupInstances = 0;
    list.m_scriptId = b;
    sub_0a7a750(&g_1769bb0, g_1769bb0.field_a0, WalkForUnload, &list);
    for (U32 i = 0; i < list.m_numScriptInstances; ++i)
        sub_07643d0(list.m_apScriptInst[i]);
    for (U32 i = 0; i < list.m_numTrackGroupInstances; ++i)
        sub_0773db0(list.m_apTrackGroupInst[i]);
    Unk_SsScriptIter it = g_163b5b0.m_scripts.Find(b);
    if (it.node == g_163b5b0.m_scripts.EndNode())
        return;
    if (g_163b5b0.field_4088 != 0)
        --g_163b5b0.field_4088;
    g_163b5b0.m_scripts.Erase(it);
}

// @func 0x00779320
// Walk callback (reload, instance mode): re-point instances of the reloaded script.
bool sub_0779320(Process* p, void* pData)
{
    StateScript* pScript = ((const Unk_SsReloadArgs*)pData)->m_pScript;
    SsInstance* pInst = sub_0764c10(p);
    if (pInst && pInst->field_20 == sub_076f610(pScript))
        sub_07691d0(pInst, pScript);
    return true;
}

// @func 0x00779370
// Walk callback (reload, track-group mode).
bool sub_0779370(Process* p, void* pData)
{
    const Unk_SsReloadArgs* args = (const Unk_SsReloadArgs*)pData;
    if (p == NULL)
        return true;
    // Q14: Reuse the script captured before the two group lookups.
    auto script = args->m_pScript;
    if (script == NULL || p->field_30 != 0xb80f53f8u)
        return true;
    Unk_SsGroupInstance* g = &((SsTrackGroupProcess*)p)->m_group;
    if (sub_07740d0(g) == sub_076f610(script))
        sub_0773f30(g, script, args->m_moduleId);
    return true;
}

// @func 0x007793d0
// Out-of-line Unk_HashTable<U32,U32>::Insert (hashtable.h, 'Insert' line 0x1b4);
// also called by 0x8c35a0.
Unk_SsScriptIter sub_07793d0(Unk_HashTable<U32, U32>* pTable, U32 key, const U32* pValue, int mode)
{
    return pTable->Insert(key, *pValue, mode);
}

// @func 0x00779540
bool WalkForUnload(Process* p, void* pData)
{
    Unk_SsUnloadList* pUnloadList = (Unk_SsUnloadList*)pData;
    const StringId32 scriptId = pUnloadList->m_scriptId;
    if (p->field_30 == 0xb80f53f8u) {
        Unk_SsGroupInstance* g = &((SsTrackGroupProcess*)p)->m_group;
        if (sub_07740d0(g) == scriptId) {
            RECON_ASSERT(pUnloadList->m_numTrackGroupInstances < 512,
                         "pUnloadList->m_numTrackGroupInstances < ARRAY_ELEMENT_COUNT(pUnloadList->m_apTrackGroupInst)",
                         s_file, "WalkForUnload", 0x2a3);
            if (pUnloadList->m_numTrackGroupInstances < 512)
                pUnloadList->m_apTrackGroupInst[pUnloadList->m_numTrackGroupInstances++] = g;
        }
    } else {
        SsInstance* pInst = sub_0764c10(p);
        if (pInst && pInst->field_20 == scriptId) {
            RECON_ASSERT(pUnloadList->m_numScriptInstances < 512,
                         "pUnloadList->m_numScriptInstances < ARRAY_ELEMENT_COUNT(pUnloadList->m_apScriptInst)",
                         s_file, "WalkForUnload", 0x2b0);
            if (pUnloadList->m_numScriptInstances < 512)
                pUnloadList->m_apScriptInst[pUnloadList->m_numScriptInstances++] = pInst;
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// SsBroadcastFutureEvent virtuals
// ---------------------------------------------------------------------------

// @func 0x00779690 sym=_ZN22SsBroadcastFutureEventD0Ev
// @func 0x00779650 sym=_ZN22SsBroadcastFutureEventD1Ev
SsBroadcastFutureEvent::~SsBroadcastFutureEvent()
{
}

// @func 0x007796d0
// Init: base Init; on success set m_flags bit 0x100000, on error kill the process.
I32 SsBroadcastFutureEvent::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 r = PersistentEvent::vf_60(pInfo);
    if (r < 1)
        ((U8*)&m_flags)[2] |= 0x10;
    else
        sub_0a7f5b0(this);
    return r;
}

// @func 0x00779700
// PersistentEvent::vf_80 (header inline; this TU's copy is the one in the
// PersistentEvent and DeferredEvent vtables too).
U32 PersistentEvent::vf_80()
{
    return 0;
}

// @func 0x00779710
// Update: once the frame counter reaches the stored frame, broadcast the event
// (sub_0777420; the image passes `this` as its unused first argument) and kill
// this process.
void SsBroadcastFutureEvent::ProcessUpdate()
{
    if (Unk_SsFrame() < (I32)pad_4fc)
        return;
    sub_0777420(&g_1642b90, &m_event);
    sub_0a7f5a0(this);
}

// @func 0x00779750
// Event default constructor (out-of-line copy of event.h code): zero message and
// sender, empty response (copy of g_17697c0), every parameter value/type zero.
void sub_0779750(Unk_Event* ev)
{
    ev->m_message = 0;
    ev->m_senderRec = NULL;
    ev->m_senderPid = 0;
    sub_0becd80(Unk_AsBoxed(&ev->m_response), Unk_AsBoxed(&g_17697c0));
    for (int i = 0; i < 64; ++i) {
        ev->m_params[i].m_type = 0;
        ev->m_params[i].m_value = 0;
    }
    ev->m_numParams = 0;
    ev->m_flags = 0;
}

// ---------------------------------------------------------------------------
// ScriptFailDelay virtuals
// ---------------------------------------------------------------------------

// @func 0x00779cc0 sym=_ZN15ScriptFailDelayD0Ev
// @func 0x00779cb0 sym=_ZN15ScriptFailDelayD1Ev
ScriptFailDelay::~ScriptFailDelay()
{
}

// @func 0x00779ce0
// Init: base Init; on success remember the frame and start the action for the
// waiting process.
I32 ScriptFailDelay::vf_60(Unk_ProcessSpawnInfo* pInfo)
{
    const I32 r = Process::vf_60(pInfo);
    if (r < 1) {
        const Unk_ScriptFailDelaySpawnInfo* si = (const Unk_ScriptFailDelaySpawnInfo*)pInfo;
        m_startFrame = Unk_SsFrame();
        sub_076ea40(ActionPtr(), si->m_waiter.m_pRec, si->m_waiter.m_id, si->m_arg);
    }
    return r;
}

// @func 0x00779d50
U32 ScriptFailDelay::vf_80()
{
    return 0;
}

// @func 0x00779d60
// Update: after 10 frames stop the action when started (flags byte +0x24 bit 1)
// and kill this process.
void ScriptFailDelay::ProcessUpdate()
{
    if (Unk_SsFrame() - m_startFrame >= 10) {
        if (((const U8*)m_action)[0x24] & 2)
            sub_076ec60(ActionPtr());
        sub_0a7f5b0(this);
    }
}

// @func 0x00779db0
// bigsort.h QuickSort instance (assert 'jstack <= (I32)bufferSize', function name
// 'QuickSort'), Numerical-Recipes style with insertion sort below 7 elements;
// same algorithm as msg-mem.cpp sub_0c86420.  Loop bounds INFERRED from that copy.
void sub_0779db0(Unk_SsIgcEntry** arr, int n, Unk_SsIgcCompare cmp, int* istack, int bufferSize)
{
    int ir = n - 1;
    int l = 0;
    int jstack = 0;
    for (;;) {
        if (ir - l < 7) {
            for (int j = l + 1; j <= ir; ++j) {
                Unk_SsIgcEntry* a = arr[j];
                int i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(arr[i], a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int k = (l + ir) >> 1;
            Unk_SsIgcEntry* t = arr[k];
            arr[k] = arr[l + 1];
            arr[l + 1] = t;
            if (cmp(arr[l], arr[ir]) > 0) {
                t = arr[l]; arr[l] = arr[ir]; arr[ir] = t;
            }
            if (cmp(arr[l + 1], arr[ir]) > 0) {
                t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t;
            }
            if (cmp(arr[l], arr[l + 1]) > 0) {
                t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t;
            }
            int i = l + 1;
            int j = ir;
            Unk_SsIgcEntry* a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(arr[i], a) < 0);
                do
                    --j;
                while (j >= i && cmp(arr[j], a) > 0);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                         "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// @func 0x0077a190
void Unk_SsTextPool::vf_00(Unk_SsTextNode* pNode)
{
    pNode->m_pPrev = FreeSentinel()->m_pPrev;
    pNode->m_pNext = FreeSentinel();
    FreeSentinel()->m_pPrev = pNode;
    pNode->m_pPrev->m_pNext = pNode;
}

// @func 0x0077a1c0
Unk_SsTextNode* Unk_SsTextPool::vf_08()
{
    Unk_SsTextNode* n = m_free.m_pNext;
    if (n == FreeSentinel())
        return NULL;
    Unk_SsTextNode* next = n->m_pNext;
    next->m_pPrev = n->m_pPrev;
    n->m_pPrev->m_pNext = next;
    n->m_pNext = NULL;
    n->m_pPrev = NULL;
    return n;
}

// ---------------------------------------------------------------------------
// Type registration
// ---------------------------------------------------------------------------
struct Unk_SsTypeRegistration
{
    Unk_SsTypeRegistration(U8* rec, const char* name, Unk_TypeCreateFn create, int64_t field60,
                           const char* parent)
    {
        const uint32_t id = StringToStringId(name, true);
        const uint32_t parentId = StringToStringId(parent, true);
        sub_0beb8e0((Unk_TypeRecord*)rec, (void*)name, id, create, field60, parentId);
        __cxa_atexit((void (*)(void*))sub_0bebaa0, rec, g_1520448);
    }
};
static Unk_SsTypeRegistration s_regSsBroadcastFutureEvent(g_1642ca8, "SsBroadcastFutureEvent",
                                                          SsBroadcastFutureEvent_TypeFactory, 0x10000,
                                                          "PersistentEvent");
static Unk_SsTypeRegistration s_regScriptFailDelay(g_1642d38, "ScriptFailDelay",
                                                   ScriptFailDelay_TypeFactory, 0x158, "Process");

// @func 0x0077a200 sym=_GLOBAL__sub_I_ss_manager.cpp
// (compiler-generated from the definitions above)
