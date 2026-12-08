// job-system.h
//
// Declarations for the corelib job TUs reconstructed by recon-c:
//   TU 1479 spawner-job.cpp, TU 1480 job-system.cpp, TU 1481 job-trace.cpp,
//   TU 1482 job-mutex.cpp.
// NOT an original header.  Type and member names are provisional unless a
// string quoted next to them supplies them.
#ifndef RECON_CORELIB_JOB_JOB_SYSTEM_H
#define RECON_CORELIB_JOB_JOB_SYSTEM_H

#include "unk/corelib-memory.h"     // startup.h + memory.h (spin lock, bigmalloc heap)
#include "unk/job.h"
#include "../system/platform/condition-variable-ps4.h"
#include "../system/platform/thread-ps4.h"

// The job counter is Unk_JobHandle (unk/startup.h); value at +0x20.

// Job array, 0x80-byte element of the array pool.  A ring buffer of job
// declarations plus scheduling data.
struct Unk_JobArray {
    I32          field_00;   // +0x00  head (index of the oldest declaration)
    I32          field_04;   // +0x04  tail (next write index)
    I32          field_08;   // +0x08  count
    U32          pad_0c;
    Unk_JobDesc* field_10;   // +0x10  declarations (bigmalloc, 0x80-aligned)
    I32          field_18;   // +0x18  capacity
    U32          pad_1c;
    U64          field_20;   // +0x20  UNRESOLVED (sub_0c6a850 arg 2)
    U64          field_28;   // +0x28  UNRESOLVED (sub_0c6a850 arg 3)
    U32          field_30;   // +0x30  UNRESOLVED (sub_0c6a850 arg 4)
    U32          pad_34;
    U64          field_38;   // +0x38  affinity mask (0x3f = all six workers)
    Unk_JobDesc* field_40;   // +0x40  copy of field_10
    U8           field_48;   // +0x48  1 while open, 0 once committed
    U8           pad_49[3];
    U32          field_4c;   // +0x4c  priority (3 by default)
    U64          field_50;   // +0x50  rdtsc at commit
    U8           field_58;   // +0x58  worker index of the committing thread
    U8           pad_59[0x27];
};

// Fixed pools: spin lock, allocation bit array, items, capacity.
struct Unk_JobCounterPool {               // js+0xae0, 0x130 bytes
    Unk_SpinLock   field_000;             // +0x000
    U64            field_020[32];         // +0x020  in-use bits (2048)
    Unk_JobHandle* field_120;             // +0x120  items (0x80 each)
    U32            field_128;             // +0x128  capacity
    U32            pad_12c;
};
struct Unk_JobArrayPool {                 // js+0xc30, 0xb0 bytes
    Unk_SpinLock   field_00;
    U64            field_20[16];          // +0x20  in-use bits (1024)
    Unk_JobArray*  field_a0;              // +0xa0  items
    U32            field_a8;              // +0xa8  capacity
    U32            pad_ac;
};
struct Unk_JobWaitContextPool {           // js+0x4e90, 0x38 bytes
    Unk_SpinLock   field_00;
    U64            field_20[1];           // +0x20  in-use bits (64)
    void*          field_28;              // +0x28  items (0x80 each)
    U32            field_30;              // +0x30  capacity (0x40)
    U32            pad_34;
};

// Per-worker data, 0x100 bytes at js+0x180 + i*0x100.
struct Unk_JobWorker {
    Unk_JobDesc field_00;    // +0x00  declaration of the running job (flags at +0x38)
    U64         field_40;    // +0x40
    U32         field_48;    // +0x48  read by sub_0c6b440
    U32         pad_4c;
    I64         field_50;    // +0x50  active job id ('GetActiveJobId')
    U64         field_58;
    U8          field_60;    // +0x60  0xff after init
    U8          pad_61[7];
    U64         field_68;
    U64         pad_70[2];
    I64         field_80;    // +0x80  job-local-storage slot, -1 = none
    I64         field_88;
    U8          field_90;
    U8          pad_91[7];
    U64         field_98[8];
    U8          pad_d8[0x28];
};

// One job-local-storage slot: three (id, value) pairs and a used mask.
struct Unk_JlsPair  { U64 field_00; U64 field_08; };   // id, value
struct Unk_JlsSlot {
    Unk_JlsPair field_00[3]; // +0x00
    U64         field_30;    // +0x30  bit i: pair i used
    U64         pad_38;
};

// Priority queue of committed job arrays (8 of them, 0x2078 bytes each).
struct Unk_JobQueue {
    U64           field_0000;         // +0x0000  number of arrays
    U8            pad_0008[0x30];
    Unk_JobArray* field_0038[0x407];  // +0x0038  arrays (capacity UNRESOLVED)
    void*         field_2070;         // +0x2070  0x8000-byte buffer
};

// The job system (g_1aa4780), 0x4f80 bytes, allocated 0x80-aligned.
// Members touched by the constructor (sub_0c6b750), init (sub_0c695e0) and
// shutdown (sub_0c6a0f0) are described from those functions [V]; roles [I].
struct Unk_JobSystem {
    Unk_JobSystem();                          // 0xc6b750

    Unk_c695e0_params      field_0000;        // +0x0000  copy of the init parameters
    U8                     field_0058;        // +0x0058  shutting down (1 in shutdown)
    U8                     field_0059;        // +0x0059  power-save mode
    U8                     pad_005a[6];
    Unk_Mutex              field_0060;        // +0x0060  "JobSysPowerSave" (kind 0)
    Unk_ConditionVariable  field_0080;        // +0x0080  unnamed
    Unk_Thread             field_00a0[6];     // +0x00a0  worker threads
    U64                    field_0100;        // +0x0100  number of workers
    U8                     pad_0108[0x78];
    Unk_JobWorker          field_0180[6];     // +0x0180
    U8                     pad_0780[0x300];   // +0x0780  only cleared (ctor memset 0x180..0xac0)
    U64                    field_0a80[6];     // +0x0a80  per-worker rdtsc
    U64                    pad_0ab0;
    void*                  field_0ab8;        // +0x0ab8  delete[]'d (context 8) by shutdown; never set by init
    Unk_Mutex              field_0ac0;        // +0x0ac0  constructed (zeroed) but never created by the ctor
    Unk_JobCounterPool     field_0ae0;        // +0x0ae0
    Unk_Mutex              field_0c10;        // +0x0c10  counter lock ("jobSysLock", kind 2)
    Unk_JobArrayPool       field_0c30;        // +0x0c30
    Unk_BigMallocHeap      field_0ce0;        // +0x0ce0  heap for declarations
    Unk_Mutex              field_0d50;        // +0x0d50  job-system lock ("jobSysLock", kind 2)
    Unk_JlsSlot            field_0d70[256];   // +0x0d70
    U64                    field_4d70[4];     // +0x4d70  slot in-use bits
    Unk_Mutex              field_4d90;        // +0x4d90  JLS lock ("jobSysLock", kind 2)
    Unk_FiberContext*      field_4db0;        // +0x4db0  contexts: large fibers first, then small
    U8*                    field_4db8;        // +0x4db8  fiber stacks (large first), 0x4000-aligned
    Unk_Fiber*             field_4dc0;        // +0x4dc0  small fibers
    Unk_Fiber*             field_4dc8;        // +0x4dc8  large fibers
    U64                    field_4dd0;        // +0x4dd0  number of small fibers created
    U64                    field_4dd8;        // +0x4dd8  number of large fibers created
    U8                     field_4de0[0x90];  // +0x4de0  UNRESOLVED: zeroed as one member by the ctor, never read here
    Unk_Mutex              field_4e70;        // +0x4e70  worker start lock ("jobSysLock", kind 2)
    Unk_JobWaitContextPool field_4e90;        // +0x4e90
    U64                    pad_4ec8;
    void*                  field_4ed0;        // +0x4ed0  cleared by ctor and init
    void*                  field_4ed8;        // +0x4ed8  0x8000-byte buffer (init)
    U64                    field_4ee0;        // +0x4ee0  compared with 1 by sub_0c6b620
    U64                    pad_4ee8;
    Unk_Mutex              field_4ef0;        // +0x4ef0  "jobSysLock", kind 2
    Unk_JobQueue*          field_4f10;        // +0x4f10  8 queues
    U64                    pad_4f18;
    volatile I64           field_4f20;        // +0x4f20  0x1001 after construction (xchg)
    U64                    pad_4f28;
    Unk_Mutex              field_4f30;        // +0x4f30  "jobSysLock", kind 2
    volatile I64           field_4f50;        // +0x4f50  number of workers (atomic)
    U8                     pad_4f58[0x28];
};

static_assert(sizeof(Unk_JobHandle) == 0x80, "counter");
static_assert(sizeof(Unk_JobArray) == 0x80, "job array");
static_assert(sizeof(Unk_JobWorker) == 0x100, "worker");
static_assert(sizeof(Unk_JlsSlot) == 0x40, "jls slot");
static_assert(sizeof(Unk_JobQueue) == 0x2078, "queue");
static_assert(offsetof(Unk_JobSystem, field_0180) == 0x180, "js");
static_assert(offsetof(Unk_JobSystem, field_0a80) == 0xa80, "js");
static_assert(offsetof(Unk_JobSystem, field_0ae0) == 0xae0, "js");
static_assert(offsetof(Unk_JobSystem, field_0c30) == 0xc30, "js");
static_assert(offsetof(Unk_JobSystem, field_0ce0) == 0xce0, "js");
static_assert(offsetof(Unk_JobSystem, field_0d70) == 0xd70, "js");
static_assert(offsetof(Unk_JobSystem, field_4d90) == 0x4d90, "js");
static_assert(offsetof(Unk_JobSystem, field_4dd8) == 0x4dd8, "js");
static_assert(offsetof(Unk_JobSystem, field_4e70) == 0x4e70, "js");
static_assert(offsetof(Unk_JobSystem, field_4e90) == 0x4e90, "js");
static_assert(offsetof(Unk_JobSystem, field_4ed0) == 0x4ed0, "js");
static_assert(offsetof(Unk_JobSystem, field_4ef0) == 0x4ef0, "js");
static_assert(offsetof(Unk_JobSystem, field_4f10) == 0x4f10, "js");
static_assert(offsetof(Unk_JobSystem, field_4f20) == 0x4f20, "js");
static_assert(offsetof(Unk_JobSystem, field_4f30) == 0x4f30, "js");
static_assert(offsetof(Unk_JobSystem, field_4f50) == 0x4f50, "js");
static_assert(sizeof(Unk_JobSystem) == 0x4f80, "js");

extern Unk_JobSystem*    g_1aa4780;   // the job system
extern Unk_JobNameRecord* g_1aa4758;  // head of the job-name list
extern bool              g_1aa4788;   // set while the large fibers are first started

// ---- job-system.cpp (TU 1480) ----
void        sub_0c689f0(void* p);                                  // 0xc689f0
void        sub_0c68a10(void);                                     // 0xc68a10
void        IncrementLockCount(void);                              // 0xc68a20
I64         GetActiveJobId(void);                                  // 0xc68c90
bool        sub_0c68ce0(U64 id);                                   // 0xc68ce0 HasJobLocalStorage (INFERRED)
bool        AllocateJobLocalStorage(U64 id);                       // 0xc68d70
bool        sub_0c68f80(U64 id, U64* pValue);                      // 0xc68f80 get
bool        sub_0c69030(U64 id, U64 value);                        // 0xc69030 set
void        DecrementLockCount(void);                              // 0xc690f0
U64         GetLockCount(void);                                    // 0xc693b0
U64         sub_0c69540(void);                                     // 0xc69540 worker index or 6
bool        sub_0c69570(void);                                     // 0xc69570 is worker thread
Unk_JobNameRecord* sub_0c695a0(void (*fn)(uint64_t));              // 0xc695a0
void        sub_0c6a050(U64 argOnInit, U64 argOnRun);              // 0xc6a050 fiber entry
void*       sub_0c6a0a0(void* arg);                                // 0xc6a0a0 thread entry
void        sub_0c6a530(bool on);                                  // 0xc6a530
bool        sub_0c6a5d0(void);                                     // 0xc6a5d0
Unk_JobHandle* sub_0c6a5e0(const char* file, U32 line, const char* func, I64 initialValue); // 0xc6a5e0
void        sub_0c6a740(Unk_JobHandle* counter);                   // 0xc6a740
void        sub_0c6a810(void);                                     // 0xc6a810
void        sub_0c6a820(Unk_JobHandle* counter, I64 newValue);     // 0xc6a820
Unk_JobArray* sub_0c6a850(U64 count, U64 a1, U64 a2, U32 a3, U32 priority, U64 affinity); // 0xc6a850
Unk_JobArray* sub_0c6a910(Unk_JobArrayPool* pool);                 // 0xc6a910
Unk_JobArray* sub_0c6aa30(U64 count, U32 priority, U64 affinity);  // 0xc6aa30
bool        sub_0c6aad0(Unk_JobArray* arr, bool a1);               // 0xc6aad0
bool        sub_0c6ab10(Unk_JobArray* arr);                        // 0xc6ab10
void        sub_0c6ab40(Unk_JobArray* arr);                        // 0xc6ab40
void        sub_0c6aba0(Unk_JobArray* arr);                        // 0xc6aba0
U64         sub_0c6abd0(Unk_JobArray* arr, Unk_JobDesc* decls, U64 count); // 0xc6abd0
void        sub_0c6b160(Unk_JobHandle* counter, I64 value, U32 mode); // 0xc6b160
void        sub_0c6b260(void);                                     // 0xc6b260
U64         sub_0c6b270(Unk_Thread* out, U64 max);                 // 0xc6b270
U64         sub_0c6b2f0(void);                                     // 0xc6b2f0
bool        sub_0c6b310(U64 worker, Unk_JobDesc* out);             // 0xc6b310
bool        sub_0c6b350(bool (*fn)(Unk_JobDesc*, void*), void* userData); // 0xc6b350
U32         sub_0c6b440(void);                                     // 0xc6b440
U32         sub_0c6b490(const Unk_JobArray* arr);                  // 0xc6b490
Unk_JobSystem* sub_0c6b4a0(void);                                  // 0xc6b4a0
void        sub_0c6b4b0(void);                                     // 0xc6b4b0
bool        sub_0c6b620(void);                                     // 0xc6b620
U32         sub_0c6be90(const U64* bits);                          // 0xc6be90
// sub_0c695e0, sub_0c6a0f0, sub_0c6acc0, sub_0c6ad30, sub_0c6af50, sub_0c6b090: unk/startup.h

// ---- spawner-job.cpp (TU 1479) ----
// 'pData->m_jobsPerBatch' is assert text; the other member names are UNRESOLVED.
struct Unk_SpawnerJobData {
    Unk_JobDesc* field_00;        // +0x00  declarations to run
    U64          field_08;        // +0x08  count
    U64          m_jobsPerBatch;  // +0x10  must be even
};
void SpawnerJob(uint64_t arg);                                     // 0xc687f0
void sub_0c689d0(void);                                            // 0xc689d0

// ---- job-mutex.cpp (TU 1482) ----
struct Unk_JobMutex {               // 'm_pCounter' (assert text)
    Unk_JobHandle* m_pCounter;      // +0x00
    bool           field_08;        // +0x08  held by this object

    bool Initialize(const char* file, U32 line, const char* func);   // 0xc6cd60
};
struct Unk_JobRwLock {              // 'm_pReadCounter', 'm_pWriteCounter' (assert text)
    Unk_JobHandle* m_pReadCounter;  // +0x00
    Unk_JobHandle* m_pWriteCounter; // +0x08
    I64            field_10;        // +0x10  owner of a converted write lock, -1 = none
    U64            pad_18;
    volatile I64   field_20;        // +0x20  bit 63: exclusive; low bits: shared holders

    void Initialize(const char* file, U32 line, const char* func);   // 0xc6cf20
    void ConvertReadToWriteLock(void);                                // 0xc6d220
};

// ---- job-trace.cpp (TU 1481) ----
// One event, 0x30 bytes.  The meaning of +0x10..+0x2c depends on field_08 (see
// PrintTraceElement).
struct Unk_JobTraceEntry {
    U64 field_00;   // +0x00  rdtsc
    U32 field_08;   // +0x08  event type 0..21
    U32 pad_0c;
    U64 field_10;   // +0x10  job array / counter / job entry point / perf counters 0-1
    U64 field_18;   // +0x18  counter value / counter / perf counters 2-3
    U64 field_20;   // +0x20  job count / counter target value
    U32 field_28;   // +0x28  job index
    U32 field_2c;   // +0x2c  bit 0: large fiber
};
// Ring buffer of events, one per worker (g_1aa4790[6]), 0x40 bytes.
struct Unk_JobTraceBuffer {
    Unk_JobTraceEntry* field_00;  // +0x00  storage
    U64                field_08;  // +0x08  capacity (entries)
    U64                field_10;  // +0x10  count
    U64                field_18;  // +0x18  next write index
    Unk_SpinLock       field_20;  // +0x20
};
static_assert(sizeof(Unk_JobTraceEntry) == 0x30, "trace entry");
static_assert(sizeof(Unk_JobTraceBuffer) == 0x40, "trace buffer");

extern Unk_JobTraceBuffer g_1aa4790[6];

void                sub_0c6bfc0(U64 thread, void* mem, U64 bytes);           // 0xc6bfc0
void                sub_0c6c000(void);                                       // 0xc6c000
Unk_JobTraceBuffer* sub_0c6c010(U64 thread);                                 // 0xc6c010
void                sub_0c6c030(U64 tsStart, U64 tsEnd);                     // 0xc6c030
void                PrintTraceElement(U64 thread, const Unk_JobTraceEntry* pEntry, U32 channel); // 0xc6c2c0
void                sub_0c6c6d0(void);                                       // 0xc6c6d0
void                sub_0c6c750(U64 maxCount, U32 channel);                  // 0xc6c750
void                sub_0c6cc00(void);                                       // 0xc6cc00

#endif // RECON_CORELIB_JOB_JOB_SYSTEM_H
