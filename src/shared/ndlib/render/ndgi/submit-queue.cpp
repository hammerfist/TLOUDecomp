// shared/src/ndlib/render/ndgi/submit-queue.cpp (TU 1318, 0xb4fec0..0xb50344, 4 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// A queue of GPU command buffer submits filled from render-frame jobs: up to kMaxSubmits
// (0x800) entries of 0x30 bytes, an atomic count at +0x18000 and its high-water mark at
// +0x18010.
//
// Names with image evidence: Add (assert function name), m_numSubmits, kMaxSubmits,
// ndjob::IsRenderFrameJob (assert text).  The class name is a placeholder.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"   // Unk_c6acc0_out, sub_0c6acc0

#define SUBMIT_QUEUE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/ndgi/submit-queue.cpp"

// @func 0x00b4fec0 sym=_ZL11sub_0b4fec0PcmPKcz
// @func 0x00b4ff80 sym=_ZL11sub_0b4ff80PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b4fec0, sub_0b4ff80)

// ndjob::IsRenderFrameJob() [N assert text], inlined: the current job's info block has
// the sign bit of byte +0x38 set.
static inline bool Unk_IsRenderFrameJob()
{
    Unk_c6acc0_out info;
    return sub_0c6acc0(&info) && info.field_38 < 0;
}

// Draw / constant command buffer pair (+0x00..+0x10 and +0x80..+0x90 used). [V]
struct Unk_GfxCmdBuffers
{
    uint8_t* m_pDcbBegin;   // +0x00
    uint8_t  pad_08[8];
    uint8_t* m_pDcbCur;     // +0x10
    uint8_t  pad_18[0x68];
    uint8_t* m_pCcbBegin;   // +0x80
    uint8_t  pad_88[8];
    uint8_t* m_pCcbCur;     // +0x90
};

// Single command buffer (+0x10..+0x20 used). [V]
struct Unk_GfxCmdBuffer
{
    uint8_t  pad_00[0x10];
    uint8_t* m_pBegin;      // +0x10
    uint8_t  pad_18[8];
    uint8_t* m_pCur;        // +0x20
};

struct Unk_Submit   // 0x30 bytes
{
    void*    m_00;          // +0x00
    uint8_t* m_pDcb;        // +0x08
    uint8_t* m_pCcb;        // +0x10 NULL without constant commands
    uint32_t m_dcbSize;     // +0x18
    uint32_t m_ccbSize;     // +0x1c
    int64_t  m_20;          // +0x20 -1, 0 or 1
    void*    m_28;          // +0x28
};

class Unk_SubmitQueue
{
public:
    enum { kMaxSubmits = 0x800 };

    void Add(Unk_GfxCmdBuffers* pBuffers, int64_t mode, void* pArg);
    void Add(Unk_GfxCmdBuffer* pBuffer, int64_t mode, void* p00, void* pArg);

    Unk_Submit        m_submits[kMaxSubmits];   // +0x00000
    volatile uint32_t m_numSubmits;             // +0x18000
    uint8_t           pad_18004[0xc];
    uint32_t          m_maxSubmits;             // +0x18010 high-water mark
};

// @func 0x00b500a0 sym=_ZN15Unk_SubmitQueue3AddEP17Unk_GfxCmdBufferslPv
// Name: Add [string-evidence: assert function name, expressions 'ndjob::IsRenderFrameJob()'
// (line 0x15), 'm_numSubmits.Get() < kMaxSubmits' (line 0x16)].  Caller sub_0b3ac80.
void Unk_SubmitQueue::Add(Unk_GfxCmdBuffers* pBuffers, int64_t mode, void* pArg)
{
    RECON_ASSERT(Unk_IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", SUBMIT_QUEUE_FILE, "Add", 0x15);
    RECON_ASSERT(m_numSubmits < kMaxSubmits, "m_numSubmits.Get() < kMaxSubmits", SUBMIT_QUEUE_FILE, "Add", 0x16);
    uint32_t dcbSize = (uint32_t)(pBuffers->m_pDcbCur - pBuffers->m_pDcbBegin);
    uint32_t ccbSize = (uint32_t)(pBuffers->m_pCcbCur - pBuffers->m_pCcbBegin);
    int index = __sync_fetch_and_add(&m_numSubmits, 1);
    Unk_Submit& s = m_submits[index];
    s.m_00 = NULL;
    s.m_pDcb = pBuffers->m_pDcbBegin;
    uint8_t* pCcb = NULL;
    if (ccbSize != 0)
        pCcb = pBuffers->m_pCcbBegin;
    s.m_pCcb = pCcb;
    s.m_dcbSize = dcbSize;
    s.m_ccbSize = ccbSize;
    s.m_20 = mode < 0 ? -1 : (mode & 1);
    s.m_28 = pArg;
    if (m_numSubmits > m_maxSubmits)
        m_maxSubmits = m_numSubmits;
}

// @func 0x00b50200 sym=_ZN15Unk_SubmitQueue3AddEP16Unk_GfxCmdBufferlPvS2_
// Name: Add [string-evidence: as above, lines 0x2f / 0x30].  Caller sub_0b3d630.
void Unk_SubmitQueue::Add(Unk_GfxCmdBuffer* pBuffer, int64_t mode, void* p00, void* pArg)
{
    RECON_ASSERT(Unk_IsRenderFrameJob(), "ndjob::IsRenderFrameJob()", SUBMIT_QUEUE_FILE, "Add", 0x2f);
    RECON_ASSERT(m_numSubmits < kMaxSubmits, "m_numSubmits.Get() < kMaxSubmits", SUBMIT_QUEUE_FILE, "Add", 0x30);
    uint32_t size = (uint32_t)(pBuffer->m_pCur - pBuffer->m_pBegin);
    int index = __sync_fetch_and_add(&m_numSubmits, 1);
    Unk_Submit& s = m_submits[index];
    s.m_00 = p00;
    s.m_pDcb = pBuffer->m_pBegin;
    s.m_pCcb = NULL;
    s.m_dcbSize = size;
    s.m_ccbSize = 0;
    s.m_28 = pArg;
    s.m_20 = mode < 0 ? -1 : (mode & 1);
    if (m_numSubmits > m_maxSubmits)
        m_maxSubmits = m_numSubmits;
}
