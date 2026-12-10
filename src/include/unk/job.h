// Provisional declarations of functions called by the reconstructed job-system
// TUs (corelib/job/*.cpp, recon-c) that live in translation units nobody has
// reconstructed yet.  Signatures are what the call sites and `tlou.py abi`
// show; roles are INFERRED unless a string is quoted.
//
// Owner: recon-c.  Move a declaration to its real header when its TU is done.
#ifndef UNK_JOB_H
#define UNK_JOB_H

#include <stddef.h>
#include <stdint.h>

struct Unk_JobHandle;      // unk/startup.h (job counter)
struct Unk_JobArray;       // corelib/job/job-system.h
struct Unk_Fiber;          // corelib/system/platform/thread-ps4.h
struct Unk_Thread;         // corelib/system/platform/thread-ps4.h
struct Unk_ScePthreadOpaque;
typedef Unk_ScePthreadOpaque *ScePthread;

// Job identity and native-thread lookup used by corelib spin locks [V].
int64_t GetActiveJobId(void);                         // 0xc68c90
Unk_Thread GetCurrent(void);                          // 0xc821e0
ScePthread sub_0c823a0(const Unk_Thread *pThread);   // 0xc823a0

// Job-name registry node (0x18 bytes).  sub_0002570 (TU 1) fills it and pushes
// it on the list headed by g_1aa4758; sub_0c695a0 searches the list.
struct Unk_JobNameRecord {
    const char        *field_00;            // +0x00  name
    void             (*field_08)(uint64_t); // +0x08  job entry point
    Unk_JobNameRecord *field_10;            // +0x10  next
};
void sub_0002570(Unk_JobNameRecord *rec, const char *name, void (*fn)(uint64_t)); // 0x0002570

// TU 1534 (job-scheduling.cpp area): per-thread worker index and job-system locks.
// The lock functions receive a name string in rdi that they never read.
void     sub_0c89b80(void);                  // 0xc89b80  create worker-index TLS slot
void     sub_0c89bb0(void);                  // 0xc89bb0  destroy worker-index TLS slot
uint64_t sub_0c89bd0(void);                  // 0xc89bd0  worker index of the calling thread (> 5: none)
void     sub_0c89c10(uint64_t index);        // 0xc89c10  set worker index
void     sub_0c89c50(const char *name);      // 0xc89c50  lock js+0xd50
void     sub_0c89c70(void);                  // 0xc89c70  unlock js+0xd50
void     sub_0c89cd0(const char *name);      // 0xc89cd0  lock js+0xc10 (counters)
void     sub_0c89cf0(void);                  // 0xc89cf0  unlock js+0xc10
void     sub_0c89d10(const char *name);      // 0xc89d10  lock js+0x4d90 (job local storage)
void     sub_0c89d30(void);                  // 0xc89d30  unlock js+0x4d90

// TU 1533 (scheduler).
bool       sub_0c87310(Unk_JobArray *arr, bool a1);                 // 0xc87310  register job array
bool       sub_0c87430(Unk_JobArray *arr);                          // 0xc87430  unregister job array
void       sub_0c87500(Unk_JobArray *arr);                          // 0xc87500  free / cancel job array
bool       sub_0c875d0(int64_t value, int64_t target, uint32_t mode); // 0xc875d0  0: ==, 1: <=, else false
void       sub_0c875f0(Unk_JobHandle *counter, int64_t newValue);   // 0xc875f0  counter changed
void       sub_0c89380(Unk_JobHandle *counter, int64_t value, uint32_t mode); // 0xc89380  run jobs while waiting
Unk_Fiber *sub_0c87b00(uint32_t a0);                                // 0xc87b00  returns a fiber
void       sub_0c87c10(void);                                       // 0xc87c10  worker scheduling loop

// Bit-array helpers (template instances outside these TUs).
uint64_t sub_0b1f270(const uint64_t *bits);  // 0xb1f270  first clear bit of a 16-qword bit array
uint64_t sub_095c600(const uint64_t *bits);  // 0x95c600  UNRESOLVED (bit-array scan)

// msg.cpp
void sub_0c84640(const char *fmt, ...);                      // 0xc84640  print on the thread's channel
void sub_0c84c70(uint32_t channel, const char *fmt, ...);    // 0xc84c70  print on a channel

void sub_0c7dc10(void);                      // 0xc7dc10  memory.cpp, called at worker-thread exit

// job-system.cpp (TU 1480), same prototype as the definition (also in corelib/job/job-system.h);
// declared by o55-ndmisc-2 for frame-params.cpp (DisableGameFrame waits on it).
bool sub_0c6b620(void);                      // 0xc6b620

#endif // UNK_JOB_H
