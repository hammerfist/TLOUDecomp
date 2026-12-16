// shared/src/ndlib/script/script-module.cpp (TU 1374, 0xbc5500..0xbc7375).
//
// A script module is one compiled DC file ("<root>/dc1/<name>.bin", magic
// 0x44433030).  ScriptModule::Loader reads the file on its own thread
// ("DCLoader") into memory taken from one of four sources chosen by the
// request's allocator context (0x2a: a temporary AllocatorHeap over memory-map
// id 0x6a; 0x12: the DC heap; 0x23: the HeapArena of allocator 0x23; otherwise
// the context itself).  The ScriptModule object is constructed in place at the
// start of that memory; the file follows at the next 16-byte boundary after
// +0x80.  The constructor applies the file's pointer fixups (a bit per qword,
// read with the inline BitReader of ndlib/util/bit-reader.h), optionally
// registers every symbol with the script manager, and decides whether the
// module may later be moved (Relocate, vtable slot 2).
//
// Names with evidence: ScriptModule, ScriptModule::Loader, Start (message text
// "ScriptModule::Loader::Start: ..."), ThreadRun, ShowError, Relocate (assert
// function strings), member names quoted by asserts (m_overridePath, m_memory,
// m_fileAllocSize, m_newModuleReady, m_busy, m_allowRelocation, m_byteIndex,
// m_size).  Everything else keeps placeholder names.  Layouts: unk/script.h.

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/assert.h"
#include "unk/corelib-memory.h"
#include "unk/msg.h"
#include "unk/nd-message-manager.h"   // Unk_ScriptObserverArg
#include "unk/nd-tu-statics.h"
#include "unk/script.h"
#include "../../corelib/memory/allocator-heap.h"
#include "../../corelib/system/platform/mutex-ps4.h"
#include "../../corelib/system/platform/thread-ps4.h"

#define SCRIPT_MODULE_CPP "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/script/script-module.cpp"

// ---------------------------------------------------------------------------
// External functions (other TUs).  Signatures from the call sites here.
// ---------------------------------------------------------------------------
// TU 1372 script-manager.cpp
void  sub_0bbbba0(const char *fmt, ...);                       // log (script channel)
void  sub_0bbbc90(const char *fmt, ...);                       // log / error print
void  sub_0bbafd0(uint32_t moduleId, uint32_t nameId, uint32_t typeId, uint64_t value, uint64_t a4,
                  Unk_ScriptObserverArg ctx);                  // bind one symbol
void  sub_0bbb130(uint32_t moduleId, uint32_t nameId, uint32_t typeId, uint64_t value,
                  intptr_t delta, uintptr_t lowerBound, uintptr_t upperBound,
                  Unk_ScriptObserverArg ctx);                  // relocate one symbol
void  sub_0bbb2f0(uint32_t moduleId, uint32_t nameId, uint32_t typeId, uint64_t value,
                  Unk_ScriptObserverArg ctx);                  // unbind one symbol
void  sub_0bbb440(uint32_t moduleId, Unk_ScriptObserverArg ctx);
void  sub_0bbb530(uint32_t moduleId, Unk_ScriptObserverArg ctx, intptr_t delta,
                  uintptr_t lowerBound, uintptr_t upperBound);
void  sub_0bbb670(uint32_t moduleId, Unk_ScriptObserverArg ctx);
Unk_ScriptModuleInfo *sub_0bbb760(uint32_t moduleId);          // module info by id
void  sub_0bbb9c0(uint32_t moduleId, ScriptModule *module);
void  sub_0bbba50(uint32_t moduleId);
void  sub_0bbf810(uint32_t nameId);
void *sub_0bbfaf0(void);                                       // the DC heap
// TU 1373 script-manager-eval.cpp
// EvalEx, sub_0bc4f00: declared in unk/script.h
// DC heap (TU of 0x987c60..0x9899d0)
void **sub_0987c60(void *heap, int64_t size, int a2);          // record; record[0] = memory
bool  sub_09880e0(void *heap, int64_t size);                   // can allocate
void  sub_09881a0(void *heap, void *record);                   // free record
uint32_t sub_0988840(void *heap);                              // free bytes
void  sub_09899d0(void *heap, Unk_MsgOutput *out, int a2, int a3); // dump
// ndlib/io (file system object g_1a7f6f0 / g_1524a70 +0x28)
struct Unk_FileStat
{
    uint64_t m_size;          // +0x00 [V]
    uint8_t  pad_08[0x48];    // INFERRED size: the caller reserves 0x50 bytes
};
int   sub_0a488c0(void *fs, const char *path, Unk_FileStat *st);                  // StatSync
int   sub_0a489b0(void *fs, const char *path, uint32_t *handle, int a3, int a4);    // OpenSync
int   sub_0a48ab0(void *fs, uint32_t handle);                                     // CloseSync
int   sub_0a48c00(void *fs, uint32_t handle, void *buf, uint64_t size, uint64_t *read,
                  void *a5, int a6);                                              // ReadSync
// fixed-size snprintf instantiations (0x80 / 0x400 byte buffers)
int   sub_01316e0(char *buf, const char *fmt, ...);
int   sub_037d320(char *buf, const char *fmt, ...);
// misc
const char *sub_0c86840(const int32_t *pCode);                 // result code -> text (TU 1525)
void  sub_0775cd0(void *self, intptr_t delta, uintptr_t lowerBound, uintptr_t upperBound); // ss-manager.cpp
void *sub_0c811e0(uint64_t size, const Unk_AllocContext *ctx);  // operator new[] (size, context) [I]

inline void *operator new(size_t, void *p) throw() { return p; }   // placement new (no <new> here)

// TU-owned (.bss): only this TU accesses the next two, always with direct rip-relative operands.
static char    *g_1a7f6e8;     // path roots at +0x1dd8 / +0x21d8; bool at +0x2e3d   [V]
static void    *g_1a7f6f0;     // file system used by ThreadRun                    [V]
extern bool     g_1a7f6e6;     // copied into module flag bit 3; disables relocation [V]
extern Unk_SpinLock g_1a7ee60; // DC heap lock                                     [V]
extern char     g_1642b90[];   // ss-manager object passed to sub_0775cd0           [V]

static_assert(offsetof(ScriptModule, m_nameId) == 0x28, "layout");
static_assert(offsetof(ScriptModule, m_numEntries) == 0x30, "layout");
static_assert(offsetof(ScriptModule, m_flags) == 0x50, "layout");
static_assert(offsetof(ScriptModule, m_relocLock) == 0x64, "layout");
static_assert(offsetof(ScriptModule::Loader, m_fileSize) == 0x418, "layout");
static_assert(offsetof(ScriptModule::Loader, m_pInfo) == 0x428, "layout");
static_assert(offsetof(ScriptModule::Loader, m_thread) == 0x450, "layout");
static_assert(offsetof(ScriptModule::Loader, m_pModule) == 0x480, "layout");
static_assert(offsetof(ScriptModule::Loader, field_48e) == 0x48e, "layout");
static_assert(offsetof(Unk_ScriptModuleInfo, m_pModule) == 0x48, "layout");
static_assert(offsetof(Unk_ScriptModuleInfo, m_statOnLoad) == 0x5e, "layout");
static_assert(offsetof(Unk_DcHeader, m_entries) == 0x18, "layout");
static_assert(sizeof(Unk_MaterialParam) == 0x48 && sizeof(Unk_MaterialPatch) == 0x28, "layout");
static_assert(offsetof(Unk_MaterialParamNode, m_dest) == 0x30, "layout");

static const uint32_t kDcMagic      = 0x44433030;
static const uint32_t kModuleInitId = 0x87b03989;   // entry run by sub_0bc6af0, never registered
static const uint32_t kNoRegisterId = 0x5f52eea6;   // presence clears m_registerSymbols
static const uint32_t kNoRelocateId = 0x40a82f97;   // presence forbids relocation

// ---------------------------------------------------------------------------
// Inline helpers
// ---------------------------------------------------------------------------

// ndlib/util/bit-reader.h (name of the file and of ReadBit from its assert).
struct Unk_BitReader
{
    const uint8_t *m_data;
    uint32_t       m_size;       // [N]
    uint32_t       m_byteIndex;  // [N]
    uint32_t       m_bitIndex;

    Unk_BitReader(const uint8_t *data, uint32_t size)
        : m_data(data), m_size(size), m_byteIndex(0), m_bitIndex(0) {}

    bool ReadBit()
    {
        RECON_ASSERT(m_byteIndex < m_size, "m_byteIndex < m_size", ".\\ndlib/util/bit-reader.h",
                     "ReadBit", 0x16);
        bool bit = (m_data[m_byteIndex] >> m_bitIndex) & 1;
        if (++m_bitIndex == 8) {
            m_bitIndex = 0;
            ++m_byteIndex;
        }
        return bit;
    }
};

// Fixup table: u32 byte count, then one bit per qword of the file.
static inline Unk_BitReader FixupReader(const Unk_DcHeader *h)
{
    const uint8_t *table = (const uint8_t *)h + h->m_fixupOffset;
    return Unk_BitReader(table + 4, *(const uint32_t *)table);
}

// Turns the file's offsets into pointers.  INFERRED: one inline helper (the
// constructor, sub_0bc69f0 and sub_0bc7030 contain the same code).
static inline bool RelocateDcFile(Unk_DcHeader *h)
{
    if (h->m_magic != kDcMagic) {
        sub_0bbbc90("Error! Invalid magic number.\n");
        return false;
    }
    Unk_BitReader reader = FixupReader(h);
    const uint32_t numPtrs = reader.m_size * 8;
    uint64_t *p = (uint64_t *)h;
    for (uint32_t i = 0; i < numPtrs; ++i, ++p) {
        if (reader.ReadBit())
            *p += (uint64_t)h;
    }
    return true;
}

template <typename T>
static inline void RelocatePointer(T *&p, intptr_t delta, uintptr_t lowerBound, uintptr_t upperBound)
{
    char *q = (char *)p;   // pointer compares: hi, lo, NULL [V 0xbc6f3d]
    if (q < (char *)upperBound && q >= (char *)lowerBound && q)
        p = (T *)(q + delta);
}

// DC heap record counts at heap +0x98 (used / max) [V 0xbc5d15][I].  File-local.
struct Unk_DcHeapRecordCounts
{
    uint32_t m_used;
    uint32_t m_max;
};

// Q14: returned by value: both counts come from one 8-byte load [V 0xbc5d15].
static inline Unk_DcHeapRecordCounts DcHeapRecordCounts(void *dcHeap)
{
    return *(const Unk_DcHeapRecordCounts *)((char *)dcHeap + 0x98);
}

// m_overridePath assignment (a fixed 0x400-byte string).
static inline void AssignPath(char *dst, const char *src)
{
    if (!src) {
        dst[0] = 0;
    } else if (dst != src) {
        strncpy(dst, src, 0x3ff);
        dst[0x3ff] = 0;
    }
}

static inline Unk_Mutex *LoaderMutex(ScriptModule::Loader *l) { return (Unk_Mutex *)l->m_mutex; }

// ---------------------------------------------------------------------------

// @func 0x00bc5500 sym=_ZL11sub_0bc5500PcmPKcz
// @func 0x00bc55c0 sym=_ZL11sub_0bc55c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0bc5500, sub_0bc55c0)

// @func 0x00bc56e0
// Name: ShowError (own assert).  Prints on msg channel 6 and asserts unless
// the error is code 2 with m_quietError2, or the g_1a7f6e8 +0x2e3d flag is set.
void ScriptModule::Loader::ShowError(int32_t code, const char *what)
{
    if (code == 2 && m_quietError2)
        return;
    sub_0c84610(6);
    sub_0c84a70("Error loading script module '%s': %s (%s)\n", m_name, what, sub_0c86840(&code));
    if (!g_1a7f6e8[0x2e3d])
        RECON_ASSERTF(false, "0", SCRIPT_MODULE_CPP, "ShowError", 0x5b,
                      "Error loading script module '%s': %s (%s)", m_name, what, sub_0c86840(&code));
}

// @func 0x00bc57d0
void ScriptModule::Loader::sub_0bc57d0()
{
    Unk_MutexDesc desc;
    desc.field_00 = 0;
    sub_0c81730(&desc, "SLoadM");
    CreateMutex(&desc, LoaderMutex(this));
}

// @func 0x00bc5810
void ScriptModule::Loader::sub_0bc5810()
{
    if (sub_0c817a0(LoaderMutex(this)))
        DestroyMutex(LoaderMutex(this));
}

// @func 0x00bc5850
// Name: ScriptModule::Loader::Start (its own messages).  Picks the path, sizes
// and allocates the module memory, then starts the "DCLoader" thread.
void ScriptModule::Loader::Start(Unk_ScriptModuleRequest *pRequest, Unk_ScriptModuleInfo *pInfo)
{
    RECON_ASSERT(!m_newModuleReady, "!m_newModuleReady", SCRIPT_MODULE_CPP, "Start", 0x74);
    RECON_ASSERT(!m_busy, "!m_busy", SCRIPT_MODULE_CPP, "Start", 0x75);

    m_pInfo           = pInfo;
    m_name            = pInfo->m_name;
    m_allocCtx        = pRequest->m_allocCtx;
    field_48e         = false;
    m_pModule         = NULL;
    m_registerSymbols = pRequest->field_2c;
    m_newModuleReady  = false;
    m_busy            = true;
    field_48d         = true;
    m_useDir1dd8      = pRequest->field_2d;
    m_quietError2     = pRequest->field_2e;
    // INFERRED: request +0x18 is the override path (const char *).
    AssignPath(m_overridePath, (const char *)pRequest->field_18);

    if (m_pInfo->m_statOnLoad) {
        char path[0x400];
        if (m_overridePath[0]) {
            strncpy(path, m_overridePath, 0x3ff);
            path[0x3ff] = 0;
        } else {
            sub_037d320(path, "%s/dc%u/%s.bin", g_1a7f6e8 + 0x1dd8, 1, m_pInfo->m_name);
        }
        Unk_FileStat st;
        // INFERRED: g_1524a70 +0x28 is a file-system object (not in unk/startup.h's layout).
        if (sub_0a488c0(*(void **)((char *)&g_1524a70 + 0x28), path, &st) > 0) {
            sub_0bbbba0("Can't stat file \"%s\"!\n", path);
            if (m_overridePath[0])
                RECON_ASSERTF(false, "m_overridePath.empty()", SCRIPT_MODULE_CPP, "Start", 0x9f,
                              "ScriptModule::Loader::Start: Cannot StatSync file '%s' given as override!",
                              m_overridePath);
            m_useDir1dd8 = false;
            m_pInfo->field_5d = false;
            pRequest->field_2d = false;
            m_pInfo->m_statOnLoad = false;
        } else {
            m_pInfo->m_fileSize = st.m_size;
        }
    }

    m_fileSize = pInfo->m_fileSize;
    const int32_t minSize = (int32_t)pRequest->field_28;   // INFERRED: request +0x28 minimum size
    m_fileAllocSize = (m_fileSize > (uint64_t)(int64_t)minSize) ? (int32_t)m_fileSize : minSize;

    if (m_allocCtx == 0x12) {
        m_allocSize = m_fileAllocSize + 0x80;
        void *dcHeap = sub_0bbfaf0();
        if (!sub_09880e0(dcHeap, m_allocSize)) {
            sub_09899d0(dcHeap, sub_0c845c0(1), 0, 0);
            sub_0c84610(6);
            sub_0c84a70("ScriptModule::Loader::Start: Unable to allocate DC module %s\n"
                        "Required %d bytes, avail %u bytes (%u/%u records used)\n",
                        m_name, m_allocSize, sub_0988840(dcHeap), DcHeapRecordCounts(dcHeap).m_used,
                        DcHeapRecordCounts(dcHeap).m_max);
            RECON_ASSERTF(false, "false", SCRIPT_MODULE_CPP, "Start", 0xcb,
                          "ScriptModule::Loader::Start: Unable to allocate DC module %s\n"
                          "Required %d bytes, avail %u bytes (%u/%u records used)\n",
                          m_name, m_allocSize, sub_0988840(dcHeap), DcHeapRecordCounts(dcHeap).m_used,
                        DcHeapRecordCounts(dcHeap).m_max);
            return;
        }
        void **pRecord = sub_0987c60(dcHeap, m_allocSize, 0);
        RECON_ASSERT(pRecord, "pRecord", SCRIPT_MODULE_CPP, "Start", 0xd1);
        m_pDcRecord = pRecord;
        m_memory = (uint8_t *)pRecord[0];
    } else if (m_allocCtx == 0x2a) {
        void *mem = sub_0c7cf50(0x6a, "", 0, "");
        uint64_t size = sub_0c7d010(0x6a);
        AllocatorHeap heap(NULL);
        heap.sub_0c7ec20(mem, size);
        PushAllocator((Unk_Allocator *)&heap, "", 0, "");
        m_pDcRecord = NULL;
        m_allocSize = m_fileAllocSize;           // no +0x80 on this path (as in the image)
        // INFERRED: `new (16) U8[m_allocSize]` (signed count clamps to -1).
        m_memory = (uint8_t *)sub_0c810b0(m_allocSize < 0 ? (size_t)-1 : (size_t)m_allocSize, 0x10);
        RECON_ASSERT(m_memory, "m_memory", SCRIPT_MODULE_CPP, "Start", 0xde);
        PopAllocator();
    } else {
        m_pDcRecord = NULL;
        m_allocSize = m_fileAllocSize + 0x80;
        if (m_allocCtx == 0x23) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0x23;
            AllocatorHeap *alloc = (AllocatorHeap *)sub_0c7d170(&ctx);
            // The image passes ("", 0, "") as file/line/func (the declaration's defaults).
            m_memory = (uint8_t *)alloc->sub_0c7ebb0()->Allocate(m_allocSize, 0x10);
            RECON_ASSERT(m_memory, "m_memory", SCRIPT_MODULE_CPP, "Start", 0xe7);
        } else {
            Unk_AllocContext ctx;
            ctx.field_00 = m_allocCtx;
            m_memory = (uint8_t *)sub_0c812c0(m_allocSize < 0 ? (uint64_t)-1 : (uint64_t)m_allocSize,
                                              &ctx, 0x10);
            RECON_ASSERT(m_memory, "m_memory", SCRIPT_MODULE_CPP, "Start", 0xee);
        }
    }

    m_pHeader = (Unk_DcHeader *)(((uintptr_t)m_memory + 0x80 + 0xf) & ~(uintptr_t)0xf);
    m_startTime = __rdtsc();

    Unk_ThreadAttr attr;
    attr.field_00 = 0x4000;
    attr.field_08 = 0x2bb;
    attr.m_cpuAffinity = 0xffffffff;
    attr.field_10 = 1;
    strcpy(attr.field_14, "DCLoader");
    Unk_Thread thread = CreateThread(&attr, &ScriptModule::Loader::sub_0bc5ee0, this);
    *(Unk_Thread *)m_thread = thread;
}

// @func 0x00bc5ee0
// Thread entry: ThreadRun, then exit the thread.
void *ScriptModule::Loader::sub_0bc5ee0(void *arg)
{
    ((ScriptModule::Loader *)arg)->ThreadRun();
    sub_0c823c0(NULL);
    return NULL;
}

// @func 0x00bc5f00
bool ScriptModule::Loader::sub_0bc5f00()
{
    return Lock(LoaderMutex(this), 0xffffffff);
}

// @func 0x00bc5f20
bool ScriptModule::Loader::sub_0bc5f20()
{
    return TryLock(LoaderMutex(this));
}

// @func 0x00bc5f30
void ScriptModule::Loader::sub_0bc5f30()
{
    Unlock(LoaderMutex(this));
}

// @func 0x00bc5f40
void ScriptModule::Loader::sub_0bc5f40()
{
    Join((Unk_Thread *)m_thread);
}

// @func 0x00bc5f50
// Constructs the module in place at m_memory and publishes it to the module info.
ScriptModule *ScriptModule::Loader::sub_0bc5f50()
{
    ScriptModule *module = new (m_memory) ScriptModule(this);
    m_pModule = module;
    m_pInfo->m_pModule = module;
    m_pInfo->m_loadCount++;
    return module;
}

// @func 0x00bc5f90
// No callers.  Copies the entry name ids into a new array (context 8) and
// stores it in the module info.
void sub_0bc5f90(ScriptModule *m)
{
    if (m->m_numEntries <= 0)
        return;
    Unk_AllocContext pushCtx;
    pushCtx.field_00 = 8;
    PushAllocator(&pushCtx, "", 0, "");
    Unk_AllocContext ctx;
    ctx.field_00 = 8;
    uint32_t *ids = new (&ctx) uint32_t[m->m_numEntries];   // operator new[] (size, context), 0xc811e0
    int64_t n = m->m_numEntries;
    for (int64_t i = 0; i < n; ++i)
        ids[i] = m->m_entries[i].m_nameId;
    m->m_pInfo->m_symbolIds = ids;
    m->m_pInfo->m_numSymbols = (int32_t)n;
    PopAllocator();
}

// @func 0x00bc6190
void ScriptModule::Loader::sub_0bc6190()
{
    field_48d = false;
    m_newModuleReady = false;
}

// @func 0x00bc61a0
// Name: ThreadRun (own asserts).  Runs on the DCLoader thread: stat (unless the
// size is known), open, read the whole file into m_pHeader, close.  Sets
// m_newModuleReady on success, clears m_busy, exits the thread.  A failed read
// leaves the file open (as in the image).
void ScriptModule::Loader::ThreadRun()
{
    RECON_ASSERT(!m_newModuleReady, "!m_newModuleReady", SCRIPT_MODULE_CPP, "ThreadRun", 0x169);
    RECON_ASSERT(m_busy, "m_busy", SCRIPT_MODULE_CPP, "ThreadRun", 0x16a);
    bool res = Lock(LoaderMutex(this), 0xffffffff);
    RECON_ASSERT(res, "res", SCRIPT_MODULE_CPP, "ThreadRun", 0x170);

    char path[0x400];
    if (m_overridePath[0]) {
        strncpy(path, m_overridePath, 0x3ff);
        path[0x3ff] = 0;
    } else {
        sub_037d320(path, "%s/dc%u/%s.bin", m_useDir1dd8 ? g_1a7f6e8 + 0x1dd8 : g_1a7f6e8 + 0x21d8, 1,
                    m_name);
    }

    bool success = false;
    uint64_t fileSize = m_fileSize;
    if (fileSize == 0) {
        Unk_FileStat st;
        int err = sub_0a488c0(g_1a7f6f0, path, &st);
        if (err > 0) {
            char msg[0x80];
            sub_01316e0(msg, "StatSync on '%s'", path);
            ShowError(err, msg);
            goto done;
        }
        fileSize = st.m_size;
        m_fileSize = fileSize;
    }
    RECON_ASSERTF(m_fileAllocSize >= fileSize, "m_fileAllocSize >= fileSize", SCRIPT_MODULE_CPP,
                  "ThreadRun", 0x18d,
                  "Module file '%s' size exceeds the reserved memory size!\nReserved size %d, File size %u",
                  path, m_fileAllocSize, (uint32_t)fileSize);
    {
        uint32_t handle;
        int err = sub_0a489b0(g_1a7f6f0, path, &handle, 0, 0);
        if (err > 0) {
            char msg[0x80];
            sub_01316e0(msg, "OpenSync on '%s'", path);
            ShowError(err, msg);
        } else {
            uint64_t bytesRead;
            err = sub_0a48c00(g_1a7f6f0, handle, m_pHeader, fileSize, &bytesRead, NULL, 0);
            if (err > 0 || bytesRead != fileSize) {
                char msg[0x80];
                sub_01316e0(msg, "ReadSync file (req/read: %d/%d)", fileSize, bytesRead);
                ShowError(err, msg);
            } else {
                err = sub_0a48ab0(g_1a7f6f0, handle);
                success = true;
                if (err > 0) {
                    char msg[0x80];
                    sub_01316e0(msg, "CloseSync");
                    ShowError(err, msg);
                    success = false;
                }
            }
        }
    }
done:
    RECON_ASSERT(m_busy, "m_busy", SCRIPT_MODULE_CPP, "ThreadRun", 0x1cd);
    Unlock(LoaderMutex(this));
    m_newModuleReady = success;
    m_busy = false;
    sub_0c823c0(NULL);
}

// @func 0x00bc6540
void sub_0bc6540(void *paths, void *fileSystem)
{
    g_1a7f6e8 = (char *)paths;
    g_1a7f6f0 = fileSystem;
}

// Relocation whitelist: entries of these type ids do not prevent relocation.
// UNRESOLVED: the type names behind the 25 ids.
static inline bool IsRelocatableType(uint32_t typeId)
{
    switch (typeId) {
    case 0xbec54f98: case 0xc7cb275c: case 0xe3825e8d: case 0x187bb094: case 0x2831860f:
    case 0x45c51f9f: case 0x9ed499e1: case 0xa399fa92: case 0xa8969ed4: case 0x05dcdf85:
    case 0x0f182ec3: case 0x16094dd2: case 0xea50e813: case 0xee0bff2f: case 0xf72e9cb9:
    case 0x51c0bc80: case 0x58749ac4: case 0x5b9b5ada: case 0x8b4e76ff: case 0x9ec73b22:
    case 0xfdf62284: case 0x0372cf7e:
        return true;
    default:
        return false;
    }
}

// @func 0x00bc6550
// Name: ScriptModule::ScriptModule (assert function string 'ScriptModule').
ScriptModule::ScriptModule(Loader *pLoader)
    : m_prev(NULL), m_next(NULL)
{
    m_pDcRecord = pLoader->m_pDcRecord;
    m_name      = pLoader->m_name;
    m_nameId    = StringToStringId(m_name, true);
    m_pInfo     = pLoader->m_pInfo;
    m_allocCtx  = pLoader->m_allocCtx;
    // INFERRED: g_1524a70 +0x18 -> +0xa0 is a frame counter (layout owned by recon-proc).
    m_loadFrame = *(const uint32_t *)((const char *)g_1524a70.field_18 + 0xa0);
    *(uint32_t *)&m_flags = 0;
    m_pHeader   = pLoader->m_pHeader;
    m_allocSize = pLoader->m_allocSize;
    m_relocLock = 0;
    if (m_pDcRecord)
        ((ScriptModule **)m_pDcRecord)[1] = this;
    m_flags.m_registerSymbols = pLoader->m_registerSymbols;
    m_flags.m_bit2 = pLoader->field_48e;

    Unk_DcHeader *pHeader = m_pHeader;
    RECON_ASSERT(pHeader, "pHeader", SCRIPT_MODULE_CPP, "ScriptModule", 0x1fc);
    RelocateDcFile(pHeader);

    m_numEntries = pHeader->m_numEntries;
    m_entries = pHeader->m_entries;
    for (int64_t i = 0; i < m_numEntries; ++i) {
        if (m_entries[i].m_nameId == kNoRegisterId) {
            m_flags.m_registerSymbols = 0;
            break;
        }
    }
    if (m_flags.m_registerSymbols) {
        for (int64_t i = 0; i < m_numEntries; ++i) {
            if (m_entries[i].m_nameId != kModuleInitId) {
                uint64_t value = m_entries[i].m_value;
                sub_0bc4f00(m_entries[i].m_nameId, &value);
            }
        }
    }

    bool canRelocate = true;
    for (int64_t i = 0; i < m_numEntries; ++i) {
        const Unk_DcModuleEntry &e = m_entries[i];
        if (e.m_nameId == kModuleInitId)
            continue;
        if (e.m_nameId == kNoRelocateId || !IsRelocatableType(e.m_typeId)) {
            canRelocate = false;
            break;
        }
    }
    m_flags.m_bit3 = g_1a7f6e6;
    if (canRelocate)
        m_flags.m_allowRelocation = !g_1a7f6e6;
    else
        RECON_ASSERT(!m_flags.m_allowRelocation, "!m_flags.m_allowRelocation", SCRIPT_MODULE_CPP,
                     "ScriptModule", 0x251);
}

// @func 0x00bc69f0
// Applies the fixups of a DC file in place; returns the data after the 16-byte
// header, or NULL on a bad magic number.  No direct callers.
void *sub_0bc69f0(Unk_DcHeader *h)
{
    if (!RelocateDcFile(h))
        return NULL;
    return (char *)h + 0x10;
}

// @func 0x00bc6af0
// Binds every symbol of the module (sub_0bbafd0), then runs the module's init
// lambda (entry kModuleInitId) with no arguments.
void sub_0bc6af0(ScriptModule *m)
{
    const uint32_t allocCtx = m->m_allocCtx;
    for (int64_t i = 0; i < m->m_numEntries; ++i) {
        const Unk_DcModuleEntry &e = m->m_entries[i];
        if (e.m_nameId == kModuleInitId)
            continue;
        // Q14: the value is read before the module id [V 0xbc6b31]
        const uint64_t value = e.m_value;
        Unk_ScriptObserverArg ctx;
        ctx.m_value = allocCtx;
        sub_0bbafd0(m->m_nameId, e.m_nameId, e.m_typeId, value, 0, ctx);
    }
    Unk_ScriptObserverArg ctx;
    ctx.m_value = allocCtx;
    sub_0bbb440(m->m_nameId, ctx);
    const uint64_t *pInit = sub_0bc6bf0(m, kModuleInitId);
    if (pInit)
        EvalEx((const Unk_ScriptLambda *)*pInit, 0, NULL);
}

// @func 0x00bc6bf0
// Binary search of the (sorted) entries; returns &entry.m_value or NULL.
const uint64_t *sub_0bc6bf0(const ScriptModule *m, uint32_t nameId)
{
    int lo = 0;
    int hi = m->m_numEntries - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        const Unk_DcModuleEntry &e = m->m_entries[mid];
        if (e.m_nameId < nameId)
            lo = mid + 1;
        else if (e.m_nameId > nameId)
            hi = mid - 1;
        else
            return &e.m_value;
    }
    return NULL;
}

// @func 0x00bc6c60
void sub_0bc6c60(ScriptModule *m)
{
    if (m->m_flags.m_allowRelocation)
        m->m_relocLock++;
}

// @func 0x00bc6c70
void sub_0bc6c70(ScriptModule *m)
{
    if (m->m_flags.m_allowRelocation) {
        int32_t n = m->m_relocLock - 1;
        m->m_relocLock = n < 0 ? 0 : n;
    }
}

// @func 0x00bc6c90
// vtable slot 4: relocatable and not locked.
bool ScriptModule::vf_20() const
{
    if (!m_flags.m_allowRelocation)
        return false;
    return m_relocLock == 0;
}

// @func 0x00bc6cb0
// vtable slot 5.
bool ScriptModule::vf_28() const
{
    return m_flags.m_bit3;
}

// @func 0x00bc6cc0
// Name: Relocate (own assert).  vtable slot 2.  The module and its file moved
// by `delta`; pointers inside [lowerBound, upperBound) are adjusted.
void ScriptModule::Relocate(intptr_t delta, uintptr_t lowerBound, uintptr_t upperBound)
{
    sub_0775cd0(g_1642b90, delta, lowerBound, upperBound);
    sub_0bbba50(m_nameId);
    for (int64_t i = 0; i < m_numEntries; ++i) {
        const Unk_DcModuleEntry &e = m_entries[i];
        if (e.m_nameId == kModuleInitId)
            continue;
        // Q14: the entry is read before the module fields [V 0xbc6d24]
        const uint32_t typeId = e.m_typeId;
        const uint64_t value = e.m_value;
        Unk_ScriptObserverArg ctx;
        ctx.m_value = m_allocCtx;
        sub_0bbb130(m_nameId, e.m_nameId, typeId, value, delta, lowerBound, upperBound, ctx);
    }

    Unk_DcHeader *pHeader = m_pHeader;
    Unk_BitReader reader = FixupReader(pHeader);
    const uint32_t numPtrs = reader.m_size * 8;
    uintptr_t *pLocation = (uintptr_t *)pHeader;
    for (uint32_t iPtr = 0; iPtr < numPtrs; ++iPtr, ++pLocation) {
        if (reader.ReadBit()) {
            RECON_ASSERTF(*pLocation == 0 || (*pLocation >= lowerBound && *pLocation < upperBound),
                          "*pLocation == 0 || (*pLocation >= lowerBound && *pLocation < upperBound)",
                          SCRIPT_MODULE_CPP, "Relocate", 0x2be,
                          "iPtr = %u, pLocation = 0x%p, *pLocation = 0x%p, lowerBound = 0x%p, upperBound = 0x%p",
                          iPtr, pLocation, (void *)*pLocation, (void *)lowerBound, (void *)upperBound);
            *pLocation += delta;   // also for a null pointer, as in the image
        }
    }

    if (m_flags.m_registerSymbols) {
        for (int64_t i = 0; i < m_numEntries; ++i) {
            if (m_entries[i].m_nameId != kModuleInitId) {
                uint64_t value = m_entries[i].m_value;
                sub_0bc4f00(m_entries[i].m_nameId, &value);
            }
        }
    }

    Unk_ScriptObserverArg ctx;
    ctx.m_value = m_allocCtx;
    sub_0bbb530(m_nameId, ctx, delta, lowerBound, upperBound);

    RelocatePointer(m_pInfo->m_pModule, delta, lowerBound, upperBound);
    RelocatePointer(m_entries, delta, lowerBound, upperBound);
    RelocatePointer(m_pHeader, delta, lowerBound, upperBound);
    RelocatePointer(m_prev->m_next, delta, lowerBound, upperBound);
    RelocatePointer(m_next->m_prev, delta, lowerBound, upperBound);

    Unk_ScriptModuleInfo *info = sub_0bbb760(m_nameId);
    if (info != m_pInfo)
        RelocatePointer(info->m_pModule, delta, lowerBound, upperBound);
    info->m_loadCount++;

    // The offset is selected, then added to this [V 0xbc6ff5].
    const intptr_t selfDelta = ((uintptr_t)this >= lowerBound && (uintptr_t)this < upperBound) ? delta : 0;
    sub_0bbb9c0(m_nameId, (ScriptModule *)((char *)this + selfDelta));
}

// @func 0x00bc7030
// As sub_0bc69f0, with a 16-byte alignment check first.  No direct callers.
void *sub_0bc7030(Unk_DcHeader *h)
{
    if ((uintptr_t)h & 0xf) {
        sub_0bbbc90("Script is not 16 byte aligned!\n");
        return NULL;
    }
    if (!RelocateDcFile(h))
        return NULL;
    return (char *)h + 0x10;
}

// @func 0x00bc7150
// Calls fn(ctx, nameId, typeId, value) for every entry (the init entry included).
void sub_0bc7150(const ScriptModule *m, void (*fn)(void *, uint32_t, uint32_t, uint64_t), void *ctx)
{
    for (int64_t i = 0; i < m->m_numEntries; ++i)
        fn(ctx, m->m_entries[i].m_nameId, m->m_entries[i].m_typeId, m->m_entries[i].m_value);
}

// @func 0x00bc71c0
// Unbinds every symbol (sub_0bbf810 first when the module registered them).
void sub_0bc71c0(ScriptModule *m)
{
    for (int64_t i = 0; i < m->m_numEntries; ++i) {
        const Unk_DcModuleEntry &e = m->m_entries[i];
        if (e.m_nameId == kModuleInitId)
            continue;
        if (m->m_flags.m_registerSymbols)
            sub_0bbf810(e.m_nameId);
        // Q14: the entry is read before the module fields [V 0xbc720f]
        const uint32_t nameId = e.m_nameId;
        const uint32_t typeId = e.m_typeId;
        const uint64_t value = e.m_value;
        Unk_ScriptObserverArg ctx;
        ctx.m_value = m->m_allocCtx;
        sub_0bbb2f0(m->m_nameId, nameId, typeId, value, ctx);
    }
    Unk_ScriptObserverArg ctx;
    ctx.m_value = m->m_allocCtx;
    sub_0bbb670(m->m_nameId, ctx);
    sub_0bbba50(m->m_nameId);
}

// @func 0x00bc7270
// Detaches the module: clears the info's module and the header, unlinks it,
// and frees its DC heap record under g_1a7ee60.
void sub_0bc7270(ScriptModule *m)
{
    m->m_pInfo->m_pModule = NULL;
    m->m_pHeader = NULL;
    m->m_prev->m_next = m->m_next;
    m->m_next->m_prev = m->m_prev;
    m->m_prev = NULL;
    m->m_next = NULL;
    if (m->m_pDcRecord) {
        Unk_SpinLockAcquire(&g_1a7ee60.m_word);
        sub_09881a0(sub_0bbfaf0(), m->m_pDcRecord);
        Unk_SpinLockRelease(&g_1a7ee60.m_word);
    }
}

// @func 0x00bc7320
// True for allocator contexts 8, 0x12 and 0x23.
bool sub_0bc7320(const ScriptModule *m)
{
    return m->m_allocCtx == 8 || m->m_allocCtx == 0x12 || m->m_allocCtx == 0x23;
}

// @func 0x00bc7350 sym=_ZN12ScriptModuleD0Ev
// @func 0x00bc7340
// vtable slots 1 (deleting, tail call to operator delete) and 0 (complete; empty).
ScriptModule::~ScriptModule()
{
}

// @func 0x00bc7360
// vtable slot 6.
const char *ScriptModule::vf_30() const
{
    return m_name;
}

// @func 0x00bc7370
// vtable slot 7.
void *ScriptModule::vf_38() const
{
    return m_pDcRecord;
}
