// replay-mgr.cpp
//
// TU 1225 (0xa84c30..0xa85027, 12 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/profiling/replay-mgr.cpp
//
// The replay manager (one instance, g_1773ad0): two named recorders ("replay",
// "validate"), a mode (+0x100), an enable flag (+0x104) and the job id of the main path
// (m_mainPathJobId [N], atomic).  While replay is enabled and a mode is set, code that
// runs the main path on another job swaps that job in (sub_0a84ea0) and restores it
// afterwards (RestoreMainPath [N]) or clears it (ClearMainPath [N]); both assert
// 'm_mainPathJobId.Get() == ndjob::GetActiveJobId()'.  The record functions are empty
// in this build.  Class names are placeholders.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"   // RECON_ASSERT

#include <stdint.h>

typedef int64_t I64;
typedef uint32_t U32;

// ndjob::GetActiveJobId [N] (job-system.cpp, 0xc68c90); declared at global scope like the
// job-system reconstruction.
I64 GetActiveJobId();

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/profiling/replay-mgr.cpp";

// Named recorder (TU 1435, constructor 0xc21590): 0x80 bytes.
struct Unk_ReplayChannel
{
    Unk_ReplayChannel(const char* name);   // 0xc21590 [I]
    uint8_t m_data[0x80];
};

// Atomic 64-bit value with Get() [N: 'm_mainPathJobId.Get()'].
struct Unk_AtomicI64
{
    I64  Get() const { return m_value; }
    void Set(I64 value) { __atomic_exchange_n(&m_value, value, __ATOMIC_SEQ_CST); }
    volatile I64 m_value;
};

class Unk_ReplayMgr
{
public:
    Unk_ReplayMgr();

    void sub_0a84e50();
    void sub_0a84e60();
    void sub_0a84e70(U32);
    void sub_0a84e80();
    void sub_0a84e90();
    I64  SwapInMainPath();
    void RestoreMainPath(I64 jobId);
    void ClearMainPath();

    Unk_ReplayChannel m_replay;            // +0x000 [V] "replay"
    Unk_ReplayChannel m_validate;          // +0x080 [V] "validate"
    U32               m_mode;              // +0x100 [V]
    bool              m_enabled;           // +0x104 [V]
    uint8_t           pad_105[0xb];
    Unk_AtomicI64     m_mainPathJobId;     // +0x110 [V][N]
};

// @func 0x00a84c30 sym=_ZL11sub_0a84c30PcmPKcz
// @func 0x00a84cf0 sym=_ZL11sub_0a84cf0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a84c30, sub_0a84cf0)

// @func 0x00a84e10 sym=_ZN13Unk_ReplayMgrC2Ev
// Constructor (no callers found; the static initialiser inlines it).
Unk_ReplayMgr::Unk_ReplayMgr() : m_replay("replay"), m_validate("validate"), m_mode(0), m_enabled(false)
{
}

// @func 0x00a84e50
void Unk_ReplayMgr::sub_0a84e50() {}

// @func 0x00a84e60
void Unk_ReplayMgr::sub_0a84e60() {}

// @func 0x00a84e70
// Empty in this build. The callers pass 0 in esi at 0x956b98 and 1 at 0x956ecf.
void Unk_ReplayMgr::sub_0a84e70(U32) {}

// @func 0x00a84e80
void Unk_ReplayMgr::sub_0a84e80() {}

// @func 0x00a84e90
void Unk_ReplayMgr::sub_0a84e90() {}

// @func 0x00a84ea0
// INFERRED: make the active job the main path, returning the previous one (0 when
// replay is off).  Caller sub_0956d60.
I64 Unk_ReplayMgr::SwapInMainPath()
{
    I64 previous = 0;
    if (m_enabled && m_mode) {
        previous = m_mainPathJobId.Get();
        m_mainPathJobId.Set(GetActiveJobId());
    }
    return previous;
}

// @func 0x00a84ee0
void Unk_ReplayMgr::RestoreMainPath(I64 jobId)
{
    if (!m_enabled || !m_mode)
        return;
    RECON_ASSERT(m_mainPathJobId.Get() == GetActiveJobId(),
                 "m_mainPathJobId.Get() == ndjob::GetActiveJobId()", s_file, "RestoreMainPath", 0xd1);
    m_mainPathJobId.Set(jobId);
}

// @func 0x00a84f60
void Unk_ReplayMgr::ClearMainPath()
{
    if (!m_enabled || !m_mode)
        return;
    RECON_ASSERT(m_mainPathJobId.Get() == GetActiveJobId(),
                 "m_mainPathJobId.Get() == ndjob::GetActiveJobId()", s_file, "ClearMainPath", 0xdb);
    m_mainPathJobId.Set(0);
}

// @func 0x00a84fe0 sym=_GLOBAL__sub_I_replay_mgr.cpp
// Static initialiser: constructs the replay manager.
Unk_ReplayMgr g_1773ad0;
