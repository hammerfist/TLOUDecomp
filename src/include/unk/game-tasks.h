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

// ---------------------------------------------------------------------------
// Appended by night-b: tasks/tension.cpp (TU 628).  Same prototypes as the definitions.
// Levels in state order (registration names "Slow", "Normal", "Unaware", "Combat", "Search";
// enumerator names INFERRED from them).  Unsigned enum: indexing zero-extends [V 0x649941].
// ---------------------------------------------------------------------------
enum Unk_TensionLevel : U32
{
    kTensionSlow    = 0,
    kTensionNormal  = 1,
    kTensionUnaware = 2,
    kTensionCombat  = 3,
    kTensionSearch  = 4,
};
const char* sub_06498e0(I32 level);          // 0x6498e0 level name, "INVALID" outside 0..4
I32   sub_0649970();                         // 0x649970 current level (also unk/game-ai.h, unk/player-edge.h)
float GetTensionCombatTime();                // 0x649a80 [N] asserts 'Unsupported', returns 0
void  sub_0649ac0();                         // 0x649ac0
void  sub_0649b90();                         // 0x649b90 initialise the manager
void  sub_0649d20(U32 level, bool skip);     // 0x649d20 force a level
void  sub_0649d60();                         // 0x649d60 per-frame update + fact
void  sub_064a4a0();                         // 0x64a4a0
void  sub_064a660();                         // 0x64a660
I32*  sub_064a820(I32* pOut, U32 level);     // 0x64a820 frames since the level was active
const float* sub_064a910();                  // 0x64a910 DC block 0x7076bb6a
void  sub_064aa70();                         // 0x64aa70 empty
bool  sub_064c120();                         // 0x64c120 in combat
bool  sub_064c1b0();                         // 0x64c1b0 unaware or search
bool  sub_064c2b0();                         // 0x64c2b0 normal or slow
// Data read by tension.cpp, owner TU UNRESOLVED (no definition in TU 628's static init).
extern const char* const g_14c8cb0[5];       // .data.rel.ro level names (strings 0x10fea1c..)
extern I32 g_1520394;                        // .data: forced level, -1 none [V 0x649eb5]
extern U32 g_1567860;                        // DC module id of the lambda lookup [V 0x64a9a1]
extern U8  g_16006b2;                        // debug byte (also unk/player-script-funcs.h)
// tension.cpp's rodata constants whose values are not recovered (vector clamps, a float pair).
struct Unk_Vec4f;
extern const Unk_Vec4f g_10fe8b0;            // upper clamp of the indicator fade (0x649e70)
extern const Unk_Vec4f g_10fe900;            // upper clamp of the indicator fade (0x64b3d0)
extern const float     g_10fe9a0[2];         // indicator range scale [not combat, combat]
// offscreen-indicator.cpp (TU 621): Unk_OffscreenIndicator::Show (file-local class there) and
// its two instances [V 0x64a2c5, 0x64b614].
extern U8 g_1600368[];
extern U8 g_1600280[];
void sub_0639ac0(void* pIndicator, U32 id, float x, float y, float scale);   // 0x639ac0
#endif // UNK_GAME_TASKS_H
