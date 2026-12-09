// shared/src/gamelib/util/kernel-exception-handling-ps4.cpp (TU 2439, 0x103aac0..0x103af11, 4 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// After a GPU kernel exception: replays the recorded draw batches of the context
// through a 0xdda0-byte state object (other TU, ctor 0x103b100) and asserts on the first
// batch whose completion label was not written (0xdeadcaab) or was corrupted.
//
// Names with image evidence: ScanForUncompletedDrawCalls (assert function name of the
// callback).  Other names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/msg.h"

extern uint64_t g_153d958;   // TSC frequency (unk/startup.h)
extern uint64_t g_1b76778;   // TSC at startup (unk/startup.h)

#define KERNEL_EXCEPTION_HANDLING_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/util/kernel-exception-handling-ps4.cpp"

void* sub_0c81090(size_t size, uint32_t align);   // aligned allocation

// Replay state (0xdda0 bytes, other TU).
struct Unk_DrawReplayState
{
    uint8_t data[0xdda0];
};
void sub_103b100(Unk_DrawReplayState* pState);                     // constructor [I]
void sub_103b1a0(Unk_DrawReplayState* pState, void* pItem);        // apply one command [I]
void sub_0b4f4d0(Unk_DrawReplayState* pState);                     // dump [I]
void sub_103b4f0(void* pItem, void* pUser);                        // replay callback (other TU)

// Command walker (other TU).
typedef void (*Unk_DrawItemFn)(void* pItem, void* pUser);
void sub_0b4eea0(void* pCommands, uint32_t numCommands, Unk_DrawItemFn pFn, void* pUser);
bool sub_0b4fda0(void* pItem);                                     // item carries a label [I]

// Recorded batch (0x50 bytes). [V]
struct Unk_DrawBatchRecord
{
    uint64_t        field_00;
    void*           m_pCommands;     // +0x08
    uint64_t        field_10;
    uint32_t        m_numCommands;   // +0x18
    uint32_t        pad_1c;
    const uint64_t* m_pFrame;        // +0x20 frame the batch completed in
    uint64_t        field_28;        // +0x28 compared with the context's +0x8e8
    const char*     m_name;          // +0x30
    uint8_t         pad_38[0x18];
};

struct Unk_DrawContext
{
    uint64_t             m_frame;        // +0x000
    uint8_t              pad_008[0x8e0];
    uint64_t             field_8e8;      // +0x8e8
    uint8_t              pad_8f0[0x100];
    Unk_DrawBatchRecord* m_pBatches;     // +0x9f0
    int64_t              m_numBatches;   // +0x9f8
};

struct Unk_DrawScan
{
    int64_t              m_batch;        // +0x00 commands checked
    int64_t              field_08;
    int64_t              m_frameTotal;   // +0x10
    void*                m_pItem;        // +0x18 batch commands, then the last item checked
    const char*          m_name;         // +0x20
    Unk_DrawReplayState* m_pState;       // +0x28
};

static inline float SecondsSinceStart()
{
    uint64_t start = g_1b76778;
    uint64_t ticks = __builtin_ia32_rdtsc() - start;
    uint64_t freq = g_153d958;
    uint64_t secs = ticks / freq;
    uint64_t rem = ticks - secs * freq;
    return (float)secs + (float)rem / (float)freq;
}

static void ScanForUncompletedDrawCalls(void* pItem, void* pUser);

// @func 0x0103aac0
// Caller sub_0b3d750.
void sub_103aac0(Unk_DrawContext* pCtx)
{
    uint64_t frame = pCtx->m_frame;
    int64_t numBatches = pCtx->m_numBatches;
    ScopedTempAllocator scope("", 0, "");
    Unk_DrawReplayState* pState = (Unk_DrawReplayState*)sub_0c81090(sizeof(Unk_DrawReplayState), 0x80);
    sub_103b100(pState);
    int64_t frameTotal = 0;
    for (int64_t i = 0; i < numBatches; i++) {
        Unk_DrawBatchRecord* pBatch = &pCtx->m_pBatches[i];
        if (pBatch->field_28 >= pCtx->field_8e8 && *pBatch->m_pFrame != frame) {
            ScopedTempAllocator scope2("", 0, "");
            Unk_DrawScan scan;
            scan.m_name = NULL;
            scan.m_pState = NULL;
            scan.m_batch = 0;
            scan.field_08 = 0;
            scan.m_frameTotal = frameTotal;
            scan.m_pItem = pBatch->m_pCommands;
            scan.m_name = pBatch->m_name;
            Unk_DrawReplayState* pCopy = (Unk_DrawReplayState*)sub_0c81090(sizeof(Unk_DrawReplayState), 0x80);
            __builtin_memcpy(pCopy, pState, sizeof(Unk_DrawReplayState));
            scan.m_pState = pCopy;
            sub_0b4eea0(pBatch->m_pCommands, pBatch->m_numCommands, ScanForUncompletedDrawCalls, &scan);
            frameTotal += scan.m_batch;
        }
        sub_0b4eea0(pBatch->m_pCommands, pBatch->m_numCommands, sub_103b4f0, pState);
    }
}

// @func 0x0103ac60 sym=_ZL27ScanForUncompletedDrawCallsPvS_
// Name: ScanForUncompletedDrawCalls [string-evidence: assert function name (0xa9, 0xb1)].
static void ScanForUncompletedDrawCalls(void* pItem, void* pUser)
{
    Unk_DrawScan* pScan = (Unk_DrawScan*)pUser;
    Unk_DrawReplayState* pState = pScan->m_pState;
    sub_103b1a0(pState, pItem);
    if (!sub_0b4fda0(pItem) || *(uint32_t*)((uint8_t*)pItem + 8) != 0)
        return;
    uint32_t label = *(uint32_t*)(((uintptr_t)pItem + 0x13) & ~(uintptr_t)7);
    if (label != 0) {
        if (label == 0xdeadcaab) {
            sub_0b4f4d0(pState);
            RECON_ASSERTF(false, NULL, KERNEL_EXCEPTION_HANDLING_FILE, "ScanForUncompletedDrawCalls", 0xa9,
                          "%.4f - Kernel Exception Handler - Context: %s, Batch %lld (%lld for the frame) - FAILED!!\n",
                          (double)SecondsSinceStart(), pScan->m_name, pScan->m_batch, pScan->m_frameTotal);
        } else {
            RECON_ASSERTF(false, NULL, KERNEL_EXCEPTION_HANDLING_FILE, "ScanForUncompletedDrawCalls", 0xb1,
                          "%.4f - Kernel Exception Handler - Context: %s, Batch %lld (%lld for the frame) - Label was corrupted\n",
                          (double)SecondsSinceStart(), pScan->m_name, pScan->m_batch, pScan->m_frameTotal);
        }
    }
    pScan->m_batch++;
    pScan->m_pItem = pItem;
}

// @func 0x0103af00
// Caller sub_0b29070.
void sub_103af00()
{
}

// @func 0x0103af10
// Caller sub_0b29690.
void sub_103af10()
{
}
