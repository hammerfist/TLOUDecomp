// Process handle value type, shared by unk/process.h and unk/ndlib-util.h.
// NOT an original header.  Split out during Phase 3b integration: both headers had
// their own definition, so no TU could include both.
//
// Layout evidence: the ProcessMgr id-table node stores it at +0x18 (process.h), and
// BoxedValue::SetProcessHandle (0xbecb20) receives it by value in (rsi, edx) and stores
// the pointer at +0 and the id at +8.  16 bytes; the upper half of the second
// eightbyte is never read.
#pragma once

#include <stdint.h>

struct Unk_ProcessHandleRec;            // 0x28-byte handle record, see unk/process.h

struct Unk_ProcessHandle
{
    Unk_ProcessHandleRec* m_pRec;       // +0x00 [V]
    uint32_t              m_id;         // +0x08 [V] Process+0x8c
    // +0x0c: alignment padding only, not a member.  Passed by value, the second eightbyte
    // is a 32-bit value (edx; e.g. 0x32633 `mov r15d, edx`).  [V]
};
