// Provisional declarations for the corelib memory / messaging TUs
// (memory.cpp 1509, allocator-heap.cpp 1510, memory-ps4.cpp 1512,
//  memory-linearizer.cpp 1513, memory-new-malloc-ps4.cpp 1515, msg.cpp 1523,
//  msg-mem.cpp 1524).  Not an original header.
//
// Builds on unk/startup.h (Unk_AllocContext, Unk_AllocStack, g_1ae6150, ...)
// and on the allocator base class view in
// src/shared/corelib/memory/allocator-pool.h (Unk_Allocator_14f44d8).
//
// First author: recon-e.  Complements unk/memory.h (recon-d: bigmalloc, heaps,
// spin lock); other agents may extend; keep declarations identical to their
// definitions.
#ifndef UNK_CORELIB_MEMORY_H
#define UNK_CORELIB_MEMORY_H

#include "unk/startup.h"
#include "unk/memory.h"     // Unk_SpinLockAcquire / Unk_SpinLockRelease (recon-d)

// ---------------------------------------------------------------------------
// Thread-local accessors (TU 1535, no source path; not reconstructed).
// Slots by relro offset word: 0x15132c0 alloc stack, 0x15132c8 "free
// context" id, 0x15132d0 / 0x15132e0 / 0x15132d8 allocation source
// (INFERRED: file / line / function, from the arguments memory.cpp passes).
// ---------------------------------------------------------------------------
void     sub_0c89e40(void);                    // create alloc-stack slot
void     sub_0c89e70(void);                    // destroy alloc-stack slot
void     sub_0c89eb0(Unk_AllocStack *stack);   // set alloc stack
void     sub_0c89ee0(void);                    // create free-context slot
void     sub_0c89f10(void);                    // destroy free-context slot
uint32_t sub_0c89f30(void);                    // get free-context id
void     sub_0c89f50(uint32_t id);             // set free-context id
void     sub_0c89f80(void);                    // create source-file slot
void     sub_0c89fb0(void);                    // destroy source-file slot
void     sub_0c89ff0(const char *file);        // set source file
void     sub_0c8a020(void);                    // create source-line slot
void     sub_0c8a050(void);                    // destroy source-line slot
void     sub_0c8a090(uint32_t line);           // set source line
void     sub_0c8a0c0(void);                    // create source-function slot
void     sub_0c8a0f0(void);                    // destroy source-function slot
void     sub_0c8a130(const char *func);        // set source function

// ---------------------------------------------------------------------------
// memory.cpp (TU 1509)
// ---------------------------------------------------------------------------

void sub_0c7e2e0(void *self); // allocator base destructor; thunk target at 0xc7e2e0

// Fixed pool of 256 AllocStack objects (g_1b5e380).  Layout from
// sub_0c7d750 / sub_0c7da50 / the static initialiser sub_0c7e6d0.
struct Unk_1b5e380 {
    volatile int64_t field_00;   // +0x00  spin lock
    uint64_t         pad_08;
    uint64_t         field_10;   // +0x10  zeroed by the initialiser, otherwise unused here
    uint64_t         pad_18;
    uint64_t         field_20[4];// +0x20  "in use" bits, one per element
    Unk_AllocStack  *field_40;   // +0x40  element storage (set by sub_0c7ff10)
    uint32_t         field_48;   // +0x48  number of elements (set by sub_0c7ff10)
    uint32_t         pad_4c;
};

// Object at g_1b5e3d0, built by sub_0c7e6b0: context id + two flags.
struct Unk_1b5e3d0 {
    uint32_t field_00;   // +0x00  allocator context id (0 = none)
    uint8_t  field_04;   // +0x04  0 after construction
    uint8_t  field_05;   // +0x05  1 after construction
};

extern Unk_1b5e3d0 g_1b5e3d0;
extern uint8_t     g_1ae6141;
// System memory figures printed by Init (memory-ps4.cpp); fields 0x00..0x0c are
// written elsewhere through sub_0c7cc50 (UNRESOLVED where).
struct Unk_1aaa028 {
    uint32_t field_00;   // +0x00  "Observed Total User Memory" (bytes)
    uint32_t field_04;   // +0x04  "Observed Available User Memory" (bytes)
    uint32_t field_08;   // +0x08  "Observed Code And Data Size" (bytes)
    uint32_t field_0c;   // +0x0c  "Observed Mem Used By Persistent PRXs" (bytes)
    uint32_t field_10;   // +0x10  "Observed Mem Used By Dynamic PRXs" (bytes); = config field_28
    uint32_t field_14;   // +0x14  not accessed here
    uint32_t field_18;   // +0x18  "Observed OS Size" (bytes)
    uint32_t field_1c;   // +0x1c  not accessed here
};
extern Unk_1aaa028 g_1aaa028;
extern void       *g_1aaa048;
extern void       *g_1aaa050;
extern int32_t     g_1aa9d88;
extern Unk_AllocStack g_1ae6380[0x100];  // storage of the g_1b5e380 pool (0x780 bytes each)

struct Unk_MemoryArea_8018;              // 0x8018-byte objects built by sub_0c7b900 (memory-area-ps4.cpp)
extern Unk_MemoryArea_8018 g_1aaa058, g_1ab2070, g_1aba088, g_1ac20a0, g_1aca0b8,
                           g_1ad20d0, g_1ada0e8;
void sub_0c7b900(Unk_MemoryArea_8018 *self);   // memory-area-ps4.cpp, constructor
// memory-area-ps4.cpp (TU 1507) and memory-util.cpp (TU 1502) are reconstructed
// by recon-d: Unk_MemoryArea_8018 and its functions (sub_0c7b920 'Initialize',
// sub_0c7bcc0, sub_0c7ba40, sub_0c7ba60, sub_0c7bfc0 = size in MB, ...) and
// sub_0c771e0 (memory test) are declared in unk/memory.h (included above).

// ---------------------------------------------------------------------------
// memory-linearizer.cpp (TU 1513).  Class name INFERRED from the file name;
// member names are from assert texts where marked.
// ---------------------------------------------------------------------------
struct Unk_TaggedHeap;                   // tagged-heap.cpp (TU 1475), 'pTaggedHeap'
struct Unk_MemoryLinearizer {
    Unk_TaggedHeap *field_00;            // +0x00    tagged heap ('pTaggedHeap' in Init)
    uint64_t        field_08;            // +0x08    tag / owner value passed to the heap (UNRESOLVED)
    uint8_t        *field_10;            // +0x10    reserved linear address range (sub_0c7b850)
    int64_t         m_memorySize;        // +0x18    string-evidence
    int64_t         m_blockSize;         // +0x20    string-evidence
    uint64_t        m_alignment;         // +0x28    string-evidence
    uint8_t         field_30;            // +0x30    active (set by Activate, cleared by Deactivate)
    uint8_t         pad_31[7];
    void           *field_38[0x400];     // +0x38    heap blocks ('pBlock'); 0x400 = kMaxNumBlocks
    int64_t         field_2038[0x400];   // +0x2038  direct-memory offsets ('offsetToDmStart')
};
extern Unk_MemoryLinearizer g_1ae2100;

void  sub_0c80520(Unk_MemoryLinearizer *self);   // constructor
void  sub_0c80540(Unk_MemoryLinearizer *self);   // destructor
void  sub_0c80560(Unk_MemoryLinearizer *self, Unk_TaggedHeap *pTaggedHeap,
                  int64_t requiredMemorySize, int64_t requiredBlockSize,
                  uint64_t alignment, uint64_t tag);  // 'Init'
void  Activate(Unk_MemoryLinearizer *self);
void  Deactivate(Unk_MemoryLinearizer *self);
uint8_t *sub_0c80b30(const Unk_MemoryLinearizer *self);
int64_t  sub_0c80b40(const Unk_MemoryLinearizer *self);

// tagged-heap.cpp (TU 1475): Unk_TaggedHeap layout and sub_0c67790 (returns
// bool), sub_0c679c0, sub_0c67a80, sub_0c67f10 ... are declared in unk/memory.h
// (recon-d, reconstructed in src/shared/corelib/containers/tagged-heap.cpp).
// memory-area-ps4.cpp (TU 1507, recon-d):
uint8_t *sub_0c7b850(int64_t size);

// libkernel imports (names nid-hash verified in the database; prototypes are
// the public SDK ones, INFERRED).
struct SceKernelVirtualQueryInfo {       // 0x48 bytes
    void    *start;                      // +0x00
    void    *end;                        // +0x08
    int64_t  offset;                     // +0x10
    int32_t  protection;                 // +0x18
    int32_t  memoryType;                 // +0x1c
    uint8_t  isFlexibleMemory : 1;       // +0x20 bit 0
    uint8_t  isDirectMemory   : 1;       // +0x20 bit 1 ('queryInfo.isDirectMemory')
    uint8_t  isStack          : 1;
    uint8_t  isPooledMemory   : 1;
    uint8_t  isCommitted      : 1;
    char     name[32];                   // +0x21
};
extern "C" {
int sceKernelVirtualQuery(const void *addr, int flags, SceKernelVirtualQueryInfo *info,
                          size_t infoSize);
int sceKernelMunmap(void *addr, size_t len);
int sceKernelMapDirectMemory(void **addr, size_t len, int prot, int flags,
                             int64_t directMemoryStart, size_t alignment);
}

void      sub_0c7cb40(Unk_1b5e380 *pool);
void      sub_0c7cc00(void);
void      sub_0c7cc20(void);
bool      sub_0c7cc40(void);
Unk_1aaa028 *sub_0c7cc50(void);
void      ModifyMemoryMap(uint32_t id, uint64_t newSizeForId);
void      ReallocMemoryMap(uint32_t toId, uint32_t fromId, uint64_t size);
Unk_MemoryMapEntry *sub_0c7cf10(uint32_t id);
void     *sub_0c7cf50(uint32_t id, const char *file, uint32_t line, const char *func);
void      sub_0c7cfe0(const char *file, uint32_t line, const char *func);
uint32_t  sub_0c7d050(uint32_t id);
Unk_AllocContext *sub_0c7d090(Unk_AllocContext *ret, uint32_t id);  // sret
void      sub_0c7d0e0(const Unk_AllocContext *context, bool flag);
void      sub_0c7d1f0(void *p);
void      sub_0c7d200(void *p);
void     *sub_0c7d210(void);
void     *sub_0c7d220(void);
Unk_MemoryArea_8018 *sub_0c7d230(void);
Unk_MemoryArea_8018 *sub_0c7d240(void);
Unk_MemoryArea_8018 *sub_0c7d250(void);
Unk_MemoryArea_8018 *sub_0c7d260(void);
Unk_MemoryArea_8018 *sub_0c7d270(void);
Unk_MemoryLinearizer *sub_0c7d280(void);
void     *sub_0c7d290(uint32_t size, uint32_t align, const char *file, uint32_t line,
                      const char *func);
Unk_AllocStack *sub_0c7d330(void);
Unk_Allocator  *sub_0c7d340(void);
void      sub_0c7d370(void *p, const char *file, uint32_t line, const char *func);
void      sub_0c7d4f0(void *p, const Unk_AllocContext *context, const char *file,
                      uint32_t line, const char *func);
Unk_AllocStack *AllocateAllocStack(void);
void      FreeAllocStack(Unk_AllocStack *pAllocStack);
void      sub_0c7db30(Unk_AllocStack *dst, const Unk_AllocStack *src);
void      sub_0c7db60(Unk_AllocStack *stack);
void      FreeThreadAllocStack(void);
void      sub_0c81070(void *p);   // 0xc81070 operator delete[] (same prototype as corelib-pilot-externs.h; o55-gmov-1)
void      sub_0c81050(void *p);   // 0xc81050 operator delete (INFERRED; deleting-destructor call sites)
// PushAllocator (both overloads) is declared in unk/startup.h.
void     *sub_0c7df70(void *p);
int32_t   sub_0c7e070(void *p);
uint32_t  GetAllocatorStackDepth(void);
void      sub_0c7e290(const Unk_AllocContext *context);
void      sub_0c7e6b0(Unk_1b5e3d0 *self);
void      sub_0c7e9d0(Unk_Allocator *self, void *arg);           // allocator-stack constructor path, 0xc7e9d0
void  sub_0c7ec20(Unk_Allocator *self, void *memory, uint64_t size); // bind memory, then base allocator init, 0xc7ec20
void  sub_0c7ea10(Unk_Allocator *self);                     // allocator-stack destructor thunk, 0xc7ea10

// ---------------------------------------------------------------------------
// memory-ps4.cpp (TU 1512)
// ---------------------------------------------------------------------------
// Module list of a sys-module configuration (Unk_SysModuleConfigEntry::field_20),
// 0x18-byte entries terminated by field_00 == 0.
struct Unk_SysModuleListEntry {
    uint32_t    field_00;   // +0x00  module id (low 16 bits passed to sceSysmodule*)
    uint32_t    pad_04;
    const char *field_08;   // +0x08  PRX name (printed)
    uint64_t    field_10;   // +0x10  not accessed
};
struct Unk_SysModuleStackEntry {   // 0x10 bytes
    Unk_SysModuleConfigEntry *field_00;
    uint8_t                   field_08;
};
extern uint32_t g_sysModuleStackSize;            // 0x1aaa020; name from assert text
extern uint32_t g_persistentSysModuleStackSize;  // 0x1aaa024; name from assert text
extern Unk_SysModuleStackEntry g_1aa9fd0[5];
extern Unk_SysModuleStackEntry g_1aa9f80[5];
extern uint8_t  g_1ae6140;                       // flag argument of Init
extern uint64_t g_153d958;                       // TSC frequency (startup.h)

void AddPersistentSysModuleConfig(const char *name, bool flag);
Unk_SysModuleConfigEntry *sub_0c7f9d0(const char *name);
void PushSysModuleConfig(const char *name);
void SwitchSysModuleConfig(const Unk_SysModuleConfigEntry *pOld, const Unk_SysModuleConfigEntry *pNew);
void PopSysModuleConfig(void);
int  sub_0c7ff00(void);
int  sub_0c80480(void);
int  sub_0c80510(void);
extern "C" {
int sceSysmoduleLoadModule(uint16_t id);      // nid-hash (import 0x1086530)
int sceSysmoduleUnloadModule(uint16_t id);    // nid-hash (import 0x1086600)
}

// ---------------------------------------------------------------------------
// memory-new-malloc-ps4.cpp (TU 1515)
// ---------------------------------------------------------------------------
void *sub_0c813a0(uint64_t size, const Unk_AllocContext *context, uint32_t align);
void *sub_0c811e0(size_t size, const Unk_AllocContext *context);   // operator new[] (size, context) (recon-mem)
void *sub_0c81090(size_t size, uint32_t align);   // memory-new-malloc-ps4.cpp; (size, align) allocation (o55-ndanim-1)
void *sub_0c81190(size_t size, const Unk_AllocContext *context);   // operator new (size, context) (o55-ailib-1)
void *sub_0c814f0(size_t bytes, uint32_t id);   // operator new[] (memory-map id overload), memory-new-malloc-ps4.cpp (o55-gsave-2)
// The same entry points as operator new overloads, for new-expressions (constructor run on the
// result, no NULL test) seen in the image (o55-gai-2: search-map-kick-job.cpp 0x972eec,
// 0x97264d, 0x9730c8).  Same addresses as sub_0c81190 / sub_0c811e0 / sub_0c812c0.
void *operator new(size_t size, const Unk_AllocContext *context);                    // 0xc81190
void *operator new[](size_t size, const Unk_AllocContext *context);                  // 0xc811e0
void *operator new[](size_t size, const Unk_AllocContext *context, uint32_t align);  // 0xc812c0
// sub_0c810b0 (size, align) as an operator new[] for new-expressions (o55-rnd-5: frame-submission.cpp
// 0xb4a492, overflow-checked `mul; cmovo` size).  The align parameter type is INFERRED.
void *operator new[](size_t size, uint32_t align);                                    // 0xc810b0

// ---- render-25 ----
// sub_0c81270 (size, context, align) as an operator new for new-expressions (no NULL test after
// the call): mesh.cpp 0xb770e7, 0xb772e0, 0xb77475, 0xb775c9.  Same address as sub_0c81270 (unk/level.h).
void *operator new(size_t size, const Unk_AllocContext *context, uint32_t align);   // 0xc81270

#endif // UNK_CORELIB_MEMORY_H
