// compute-queue-mgr.cpp
//
// TU 1327 (0xb617b0..0xb61d17, 8 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/compute-queue-mgr.cpp
//
// Tracks which hardware compute queues are mapped: m_mapped[pipeId][queueId] [N] for 7
// pipes of 8 queues, under a spin lock.  MapComputeQueue [N] maps a queue at the given
// pipe/queue, or (both -1) at the first free one, scanning pipes within each queue index;
// UnmapComputeQueue [N] releases it ('wasMapped' [N]).  One instance (g_1a53a70).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"   // RECON_ASSERT
#include "unk/memory.h"   // Unk_SpinLock, Unk_SpinLockAcquire / Release

#include <stdint.h>
#include <string.h>

typedef uint32_t U32;
typedef int32_t  I32;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ngen/compute-queue-mgr.cpp";

// ngen compute queue (TU 1316).
struct Unk_ComputeQueue;
void Map(Unk_ComputeQueue* pQueue, I32 pipeId, I32 queueId, U32 arg);   // 0xb2d350 [N DB]
I32  sub_0b2d5b0(const Unk_ComputeQueue* pQueue);   // pipe id
I32  sub_0b2d5c0(const Unk_ComputeQueue* pQueue);   // queue id
void sub_0b2d420(Unk_ComputeQueue* pQueue);         // unmap

class Unk_ComputeQueueMgr
{
public:
    enum { kNumPipes = 7, kNumQueues = 8 };

    Unk_ComputeQueueMgr();
    void Init();
    void Shutdown();
    bool MapComputeQueue(Unk_ComputeQueue* pQueue, I32 pipeId, I32 queueId, U32 arg);
    bool UnmapComputeQueue(Unk_ComputeQueue* pQueue);

    bool         m_initialized;                    // +0x00 [V][N]
    bool         m_mapped[kNumPipes][kNumQueues];  // +0x01 [V][N]
    uint8_t      pad_39[7];
    Unk_SpinLock m_lock;                           // +0x40 [V]
};

// @func 0x00b617b0 sym=_ZL11sub_0b617b0PcmPKcz
// @func 0x00b61870 sym=_ZL11sub_0b61870PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b617b0, sub_0b61870)

static inline void Unk_ClearMapped(Unk_ComputeQueueMgr* p)
{
    memset(p->m_mapped, 0, sizeof(p->m_mapped));
}

// @func 0x00b61990
// INFERRED: Init (caller GameInitInternal).
void Unk_ComputeQueueMgr::Init()
{
    Unk_ClearMapped(this);
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_initialized = true;
}

// @func 0x00b619b0
// INFERRED: Shutdown (no callers found).
void Unk_ComputeQueueMgr::Shutdown()
{
    m_initialized = false;
}

// @func 0x00b619c0
bool Unk_ComputeQueueMgr::MapComputeQueue(Unk_ComputeQueue* pQueue, I32 pipeId, I32 queueId, U32 arg)
{
    RECON_ASSERT(m_initialized, "m_initialized", s_file, "MapComputeQueue", 0x1d);
    Unk_SpinLockAcquire(&m_lock.m_word);
    bool result;
    if ((pipeId & queueId) == -1) {
        // Any queue: the first free one, pipes scanned within each queue index.
        bool found = false;
        for (I32 queue = 0; queue < kNumQueues && !found; queue++) {
            for (I32 pipe = 0; pipe < kNumPipes; pipe++) {
                if (!m_mapped[pipe][queue]) {
                    Map(pQueue, pipe, queue, arg);
                    m_mapped[pipe][queue] = true;
                    found = true;
                    break;
                }
            }
        }
        if (!found)
            RECON_ASSERT(false, "false", s_file, "MapComputeQueue", 0x2f);
        result = found;
    } else {
        RECON_ASSERT(!m_mapped[pipeId][queueId], "!m_mapped[pipeId][queueId]", s_file,
                     "MapComputeQueue", 0x34);
        Map(pQueue, pipeId, queueId, 0xffffffff);
        m_mapped[pipeId][queueId] = true;
        result = true;
    }
    Unk_SpinLockRelease(&m_lock.m_word);
    return result;
}

// @func 0x00b61c00
bool Unk_ComputeQueueMgr::UnmapComputeQueue(Unk_ComputeQueue* pQueue)
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    const I32 pipeId = sub_0b2d5b0(pQueue);
    const I32 queueId = sub_0b2d5c0(pQueue);
    const bool wasMapped = m_mapped[pipeId][queueId];
    RECON_ASSERT(wasMapped, "wasMapped", s_file, "UnmapComputeQueue", 0x43);
    sub_0b2d420(pQueue);
    m_mapped[pipeId][queueId] = false;
    Unk_SpinLockRelease(&m_lock.m_word);
    return wasMapped;
}

// Constructor: inlined into the static initialiser only (no out-of-line copy).
inline Unk_ComputeQueueMgr::Unk_ComputeQueueMgr()
{
    m_initialized = false;
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    Unk_ClearMapped(this);
}

// @func 0x00b61cf0 sym=_GLOBAL__sub_I_compute_queue_mgr.cpp
// Static initialiser: constructs the manager.
Unk_ComputeQueueMgr g_1a53a70;
