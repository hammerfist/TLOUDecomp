// Provisional declarations for t1ps4/src/game/tasks/ (task-manager.cpp, TU 631, not
// reconstructed): only what other TUs call.  NOT an original header.
// Owner: o55-gmisc-3 (created for serial-save-data.cpp, TU 688).  Others may append; do not
// reorder.
// Evidence tags: [V] read/written as described (address given), [N] name from image text, [I] inferred.
#ifndef UNK_GAME_TASKS_H
#define UNK_GAME_TASKS_H

#include "unk/process.h"   // U8..U64

// Scoped exclusive lock on the task manager's lock word g_1600bd0 (8-byte stack object).
// Constructor 0x64fc80 [V]: stores &g_1600bd0, spins on `lock cmpxchg 0 -> -1` with `pause`,
// sleeping 1 ms (Thread::SleepMs) after 10000 tries; destructor 0x64fcf0 [V]: sfence, then
// exchanges 0 into the word.  Class name UNRESOLVED.
class Unk_GameTaskMgrLock
{
public:
    Unk_GameTaskMgrLock();    // 0x64fc80
    ~Unk_GameTaskMgrLock();   // 0x64fcf0

    volatile I64* m_pLock;   // +0x00 [V] &g_1600bd0
};

// Pointer read by task-manager.cpp (0x6543c0, 0x6570a0) and serial-save-data.cpp (0x6d1bfe):
// when non-NULL, serial-save-data.cpp deletes a record without taking Unk_GameTaskMgrLock [V].
// Role UNRESOLVED (INFERRED: the lock is already held while it is set).
extern void* g_1600e10;


// TU 631 [V] 0x30e6cb..0x30e6db. Object spans at least 0x13844 bytes.
void sub_0650e80(void* tasks);
void sub_0650f20(void* tasks);
void sub_0651ac0(void* tasks);

bool sub_0648c20(bool immediate); // [V] task.cpp, TU 626
#endif // UNK_GAME_TASKS_H
