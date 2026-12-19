// Trophies (t1ps4/src/game/trophymanager.cpp, TU 23): the trophy manager (global g_15686f0)
// and the DC trophy table it reads.
// NOT an original header.  Owner: o55-gmisc-2.  Others may append.
// Evidence tags: [V] read/written as described, [N] name from image text, [I] inferred.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"   // U8 .. I64, StringId32
#include "../../shared/corelib/system/platform/thread-ps4.h"   // Unk_Thread
#include "unk/sce-kernel-io.h"   // Unk_KernelEqueue

// ---------------------------------------------------------------------------
// Trophy table: the DC symbol 0x57ca7e16 (LookupPointer).  Entries 0x20 bytes [V 0x30c13,
// 0x31000..0x31249].  Roles [I].
// ---------------------------------------------------------------------------
struct Unk_TrophyDef
{
    U32        field_00;     // +0x00
    StringId32 m_statId;     // +0x04 [V] compared with the stat id passed to sub_0030ea0
    I32        m_threshold;  // +0x08 [V] 0: entry ignored; value (or bit count) to reach
    U32        m_flags;      // +0x0c [V] bit 0 network game only, bit 1 compare the number of
                             //       set bits of the value, bits 0|2: never awarded locally
    I32        m_trophyId;   // +0x10 [V] NP trophy id (> 0; 0 is the platinum trophy [I])
    U32        pad_14;
    I32        m_points;     // +0x18 [V] added to Unk_TrophyMgr::field_180
    U32        m_iconId;     // +0x1c [V] passed to sub_0af54e0 for the HUD
};
struct Unk_TrophyTable
{
    I32                  m_count;     // +0x00 [V]
    U32                  pad_04;
    const Unk_TrophyDef* m_entries;   // +0x08 [V]
};

// ---------------------------------------------------------------------------
// Trophy manager.  The constructor 0x31680 initialises +0x30..+0xd9 and creates the event
// queue; the static initialiser 0x31cb0 inlines it and also clears +0xe0..+0x17f.  The split
// into a base (0x31680) and the global's class is INFERRED from that difference.  Names with
// [N] come from the SDK-call texts of the result checks ('m_eventQueueId', 'm_npHandle',
// 'm_npContext', 's_eventId').
// ---------------------------------------------------------------------------
class Unk_TrophyMgrBase
{
public:
    Unk_TrophyMgrBase();                 // 0x31680

    U32              field_00;           // +0x00 [V] 0 when the thread initialises NP (0x3183b)
    U32              pad_04;
    U8               field_08[0x18];     // +0x08 [V] config object filled by sub_09a2b20 (thread)
    const char*      field_20;           // +0x20 [V] config value 0xcf0ad2c7 (thread)
    U32              field_28;           // +0x28 [V] config value 0x7de9d65 (_Stoul, base 10)
    U32              pad_2c;
    Unk_Thread       m_thread;           // +0x30 [V] 'Thread' (thread.h) created by PushOp
    Unk_KernelEqueue m_eventQueueId;     // +0x40 [N]
    bool             m_threadStarted;    // +0x48 [V]
    bool             m_npReady;          // +0x49 [V] set by the thread on operation 0 [I]
    U8               pad_4a[2];
    I32              m_npHandle;         // +0x4c [N]
    I32              m_npContext;        // +0x50 [N]
    U32              field_54;           // +0x54 [V] 2 on operation 3
    bool             m_unlocked[0x81];   // +0x58 [V] per NP trophy id (unlock-state bits); the
                                         //       constructor clears +0x4c..+0xd8
    U8               pad_d9[7];
};

class Unk_TrophyMgr : public Unk_TrophyMgrBase
{
public:
    // Inlined into the static initialiser 0x31cb0 [V].
    Unk_TrophyMgr() { __builtin_memset(m_awarded, 0, sizeof(m_awarded)); }

    void sub_0030be0();                                  // 0x30be0 init (GameInitInternal)
    void PushOp(U32 op, I32 data);                       // 0x30c50 [N assert function name]
    void sub_0030de0();                                  // 0x30de0 shutdown (GameCloseInternal)
    void sub_0030df0();                                  // 0x30df0
    void sub_0030ea0(StringId32 statId, I32 value);      // 0x30ea0 stat changed (11 callers)
    void sub_00312a0(I32 screen, I32 index);             // 0x312a0 show a trophy on a HUD
    void sub_0031310();                                  // 0x31310 re-evaluate every entry
    void sub_0031370(I32 index);                         // 0x31370 re-evaluate one entry
    I32  sub_00313c0();                                  // 0x313c0 number of table entries
    const Unk_TrophyDef* sub_00313e0(I32 index);         // 0x313e0 table entry or NULL
    I32  sub_0031420();                                  // 0x31420 number of awarded entries
    U32  sub_0031640(I32 index);                         // 0x31640 m_awarded[index] (32-bit result [V 0x3206b9])
    void sub_0031660(I32 index);                         // 0x31660 m_awarded[index] = 1
    void sub_0031740();                                  // 0x31740 thread loop
    void sub_0031c30();                                  // 0x31c30 refresh m_unlocked

    bool             m_awarded[0xa0];    // +0xe0 [V] per table entry (0x31640 returns the byte as is)
    I32              field_180;          // +0x180 [V] sum of m_points of awarded entries
    U32              field_184;          // +0x184 [V] largest trophy id of the table
};
static_assert(offsetof(Unk_TrophyMgr, m_awarded) == 0xe0, "Unk_TrophyMgr layout");

extern Unk_TrophyMgr g_15686f0;   // the trophy manager [V static initialiser 0x31cb0]

// TU 75 (no source path, not reconstructed): sets bit 3 of the first byte of p and returns bit
// `bit` of the bit array at p [V 0x6ef60].  Called by trophymanager.cpp on g_156aed8.
// Declared here until its area is known.  Roles [I].
bool sub_006ef60(void* p, I32 bit);
extern U8 g_156aed8[];
// The rest of TU 75 (opus-night; p is g_156aed8 at the known call sites).  Roles [I].
I32         sub_006edc0(void* p);                     // 0x6edc0 clear (GameInitInternal); returns 0
void        sub_006edd0(void* p, I32 bit, bool value); // 0x6edd0 set or clear one bit (< 64)
const void* sub_006ee00(void* p, I32 bit);            // 0x6ee00 DC add-on entry of `bit`; p unread
void        sub_006ee60(void* p, I32 id);             // 0x6ee60 refresh from the entitlements
