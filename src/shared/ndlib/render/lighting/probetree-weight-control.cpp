// probetree-weight-control.cpp
//
// TU 1307 (0xb22720..0xb22a37, 9 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/probetree-weight-control.cpp
//
// A pool of 426 probe-tree weight controls (0x18 bytes each; the first word is non-zero
// while the entry is in use), allocated 0x80-aligned in memory context 5.  AllocEntry [N]
// returns the first free entry and asserts "Out of memory for probe tree weight
// controls!" when there is none; game objects free theirs on destruction
// (NdGameObject::~NdGameObject, UpdateProbeTreeWeightControls).  Names other than
// AllocEntry are placeholders.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"    // RECON_ASSERT
#include "unk/startup.h"   // Unk_AllocContext, sub_0c812c0

#include <stdint.h>

void sub_0c81070(void* p);   // operator delete[] [I] (memory-new-malloc-ps4.cpp)

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/probetree-weight-control.cpp";

// @func 0x00b22720 sym=_ZL11sub_0b22720PcmPKcz
// @func 0x00b227e0 sym=_ZL11sub_0b227e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b22720, sub_0b227e0)

struct Unk_ProbeTreeWeightControl
{
    uint32_t m_used;          // +0x00 [V] 0 = free
    uint8_t  m_data[0x14];    // +0x04
};

class Unk_ProbeTreeWeightControlMgr
{
public:
    enum { kNumEntries = 0x1aa };

    void Reset();
    void Shutdown();
    void Shutdown2();
    void Init();
    Unk_ProbeTreeWeightControl* AllocEntry();
    void FreeEntry(Unk_ProbeTreeWeightControl* pEntry);

    Unk_ProbeTreeWeightControl* m_pEntries;   // +0x00 [V]
};

// @func 0x00b22900
// INFERRED: clear the pool pointer (caller sub_0a86c60).
void Unk_ProbeTreeWeightControlMgr::Reset()
{
    m_pEntries = NULL;
}

// @func 0x00b22910
// INFERRED: release the pool (no callers found).
void Unk_ProbeTreeWeightControlMgr::Shutdown()
{
    if (m_pEntries)
        sub_0c81070(m_pEntries);
    m_pEntries = NULL;
}

// @func 0x00b22940
// Identical to 0xb22910 (no callers found).
void Unk_ProbeTreeWeightControlMgr::Shutdown2()
{
    if (m_pEntries)
        sub_0c81070(m_pEntries);
    m_pEntries = NULL;
}

// @func 0x00b22970
// INFERRED: allocate the pool and mark every entry free (caller sub_0a86c60).
void Unk_ProbeTreeWeightControlMgr::Init()
{
    Unk_AllocContext ctx;
    ctx.field_00 = 5;
    m_pEntries = (Unk_ProbeTreeWeightControl*)sub_0c812c0(
        kNumEntries * sizeof(Unk_ProbeTreeWeightControl), &ctx, 0x80);
    for (int i = 0; i < kNumEntries; i++)
        m_pEntries[i].m_used = 0;
}

// @func 0x00b229c0
Unk_ProbeTreeWeightControl* Unk_ProbeTreeWeightControlMgr::AllocEntry()
{
    for (uint64_t i = 0; (uint32_t)i < kNumEntries; i++) {
        if (m_pEntries[i].m_used == 0)
            return &m_pEntries[i];
    }
    RECON_ASSERT(false, "!\"Out of memory for probe tree weight controls!\"", s_file, "AllocEntry", 0x33);
    return NULL;
}

// @func 0x00b22a30
// INFERRED: release an entry.
void Unk_ProbeTreeWeightControlMgr::FreeEntry(Unk_ProbeTreeWeightControl* pEntry)
{
    pEntry->m_used = 0;
}
