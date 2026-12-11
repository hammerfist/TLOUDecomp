// shared/src/ndlib/render/particle/ngen/particle-engine.cpp (TU 1334, 0xb82f00..0xb84ae7, 22 functions).
// Reconstruction by render-24.  Path from the assert __FILE__ string (SpawnEffect,
// KickGameUpdateJob, AssertJobsNotRunning).
//
// The particle engine object (Unk_PartEngine, unk/particle-ngen.h) owns the particle
// block buffers and builds the per-frame GlobalParams of the particle job graph:
//   * sub_0b830e0 constructs it, sub_0b83150 allocates its buffers (two 1 MB block
//     data buffers used alternately, a 0x8000-byte buffer, three Unk_PartBlockBuffer
//     headers and the frame counter), sub_0b83350 frees them;
//   * SpawnEffect allocates a 0xa0-byte block (header + one 0x70-byte particle) in the
//     current block buffer with a lock-free bump allocator and stores the emitter
//     locator relative to two parent spaces selected by the definition;
//   * sub_0b84500 starts a frame: swaps the block buffers, builds GlobalParams
//     (sub_0b83be0: 0x330 bytes, setup / update / copy-for-render inputs, the job
//     table of counters) and either kicks the game update job (KickGameUpdateJob,
//     setup job type 0) or only copy-for-render (sub_0b84460);
//   * sub_0b846d0 / sub_0b84730 wait for / test a frame through the frame counter,
//     sub_0b84760 asserts that no job of the graph is still running;
//   * sub_0b83b40 / sub_0b83b70 / sub_0b83ba0 are the job-table helpers used by
//     particle-setup.cpp; sub_0b849c0 / sub_0b84a00 are the two constructor copies
//     (C1 / C2) of Unk_PartBlockIter.
//
// Names with image evidence: SpawnEffect, KickGameUpdateJob, AssertJobsNotRunning
// (__FUNCTION__ of the asserts), pe, jobsAdded, jobCounterSetupPreupdate,
// jobCounterPreupdate, jobCounterSetupUpdate, jobCounterUpdate, jobCounterCopyForRender
// (assert text).  Everything else is a placeholder.
//
// Fields of GlobalParams and Unk_PartDef that this TU touches but their declarations
// (owner o55-rpart-2) leave as padding are reached through UnkPE_At with the offset
// (see the proposals in docs/subsystems/ndlib-render.md, render-24 section).

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/startup.h"          // PushAllocator, PopAllocator, Unk_AllocContext, Unk_JobDesc, g_1524a70, sub_0c812c0
#include "unk/corelib-memory.h"   // sub_0c81090, sub_0c81070, sub_0c7cfe0, sub_0c7e290, operator new (size, context, align)
#include "unk/ndlib-util.h"       // sub_0c810b0
#include "unk/ndlib-io.h"         // sub_0c6a740
#include "unk/script.h"           // LookupPointer
#include "unk/level.h"            // Unk_GameIface
#include "unk/render.h"           // sub_0c6a5e0, sub_0c6a820, sub_0aebba0, Unk_RenderOptions, g_181a770
#include "unk/bound-frame.h"      // BoundFrame, Locator, UnkQ_*
#include "unk/particle-ngen.h"    // GlobalParams, SetupJob, Unk_PartEngine, Unk_PartBlockBuffer
#include "../../../../corelib/job/job-system.h"   // sub_0c6a850, sub_0c6abd0, sub_0c6ab40, sub_0c6b160

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-engine.cpp";

// Field of 'p' at byte offset 'off' (fields missing from the shared declarations).
#define UnkPE_At(type, p, off) (*(type*)((char*)(p) + (off)))

// The particle written by SpawnEffect (the 0x70 bytes after the 0x30-byte block
// header; Unk_PartBlock::m_numQwords = 7).  File-local view.  [V] offsets.
struct Unk_SpawnParticle
{
    uint32_t m_birth;      // +0x00 Unk_ParticleInst +0x14
    uint16_t m_flags;      // +0x04 1
    uint8_t  pad_06[0xa];
    float    m_pos2[4];    // +0x10 position relative to the second parent space
    uint8_t  pad_20[0x10];
    float    field_30;     // +0x30 -1, or Unk_PartDef +0x190 when positive
    uint32_t field_34;     // +0x34 birth << 16
    uint16_t m_seed0;      // +0x38
    uint16_t m_seed1;      // +0x3a
    uint32_t pad_3c;
    float    m_rot2[4];    // +0x40 rotation relative to the second parent space
    float    m_pos1[4];    // +0x50 position relative to the first parent space
    float    m_rot1[4];    // +0x60 rotation relative to the first parent space
};

// Job declaration with entry point, argument and completion counter.
static inline void UnkPE_InitJobDesc(Unk_JobDesc* pDesc, void (*fn)(uint64_t), void* pArg, Unk_JobHandle* pCounter)
{
    pDesc->field_00 = fn;
    pDesc->field_08 = (uint64_t)pArg;
    __builtin_memset(pDesc->field_10, 0, sizeof(pDesc->field_10) + sizeof(pDesc->field_38));
    pDesc->field_10[0] = (uint64_t)pCounter;
}

// Unk_PartBlockBuffer set-up (the 'used' count is stored with xchg).
static inline void UnkPE_ClearBuffer(Unk_PartBlockBuffer* pBuf)
{
    pBuf->m_pData = NULL;
    pBuf->m_pLimit = NULL;
    __atomic_store_n(&pBuf->m_used, 0, __ATOMIC_SEQ_CST);
    pBuf->m_capacity = 0;
}

static inline void UnkPE_SetBuffer(Unk_PartBlockBuffer* pBuf, char* pData, uint64_t size, int64_t used)
{
    pBuf->m_pData = pData;
    pBuf->m_capacity = size;
    pBuf->m_pLimit = pData + size;
    __atomic_store_n(&pBuf->m_used, used, __ATOMIC_SEQ_CST);
}

// Lock-free bump allocation of 'size' bytes (16-byte aligned) in a block buffer.
static inline char* UnkPE_Alloc(Unk_PartBlockBuffer* pBuf, uint64_t size)
{
    char* p = NULL;
    do {
        int64_t used = pBuf->m_used;
        uint64_t ofs = ((uint64_t)used + 15) & ~(uint64_t)15;
        uint64_t newUsed = ofs + size;
        if (newUsed >= pBuf->m_capacity)
            return NULL;
        if (__sync_val_compare_and_swap(&pBuf->m_used, used, (int64_t)newUsed) == used)
            p = pBuf->m_pData + ofs;
    } while (p == NULL);
    return p;
}

// First particle of a block: header + 0x30 + field_0e * 16 when bit 0 of field_08 is
// set, else NULL (the 8-byte word at +0x08 is read whole).  [V]
static inline Unk_SpawnParticle* UnkPE_Particle(Unk_PartBlock* pBlock)
{
    uint64_t w = *(const uint64_t*)&pBlock->field_08;
    return (w & 1) ? (Unk_SpawnParticle*)((char*)pBlock + 0x30 + ((w >> 48) << 4)) : NULL;
}

// Parent space 'mode' of an instance: 1 the binding's parent space, 2 the world
// locator, otherwise identity.  With instance flag 0x800 (static locator) the stored
// locators are used instead (+0x110, m_loc).  [V]
static inline Locator UnkPE_Space(Unk_ParticleInst* pInst, uint8_t mode)
{
    if (!(pInst->m_flags & 0x800)) {
        switch (mode) {
        case 1:
            return *pInst->m_frame.GetParentSpace();
        case 2:
            return pInst->m_frame.GetLocatorWs();
        }
    } else {
        switch (mode) {
        case 1:
            return UnkPE_At(Locator, pInst, 0x110);
        case 2:
            return pInst->m_loc;
        }
    }
    return Locator(_mm_setzero_ps(), _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// 'loc' expressed in 'space': inverse(space) * loc.
static inline void UnkPE_Relative(const Locator& space, const Locator& loc, float* pPos, float* pRot)
{
    __m128 conj = UnkQ_Conj(space.m_rot.m);
    __m128 invPos = UnkQ_Rotate(conj, _mm_sub_ps(_mm_setzero_ps(), space.m_pos.m));
    _mm_storeu_ps(pPos, _mm_add_ps(invPos, UnkQ_Rotate(conj, loc.m_pos.m)));
    _mm_storeu_ps(pRot, UnkQ_Mul(conj, loc.m_rot.m));
}

// @func 0x00b82f00 sym=_ZL11sub_0b82f00PcmPKcz
// @func 0x00b82fc0 sym=_ZL11sub_0b82fc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b82f00, sub_0b82fc0)

// Constructor.  m_pCounter, field_38, field_48 and field_58 are not set.
// @func 0x00b830e0
void sub_0b830e0(Unk_PartEngine* pEngine, Unk_PartEngineSettings* pSettings)
{
    pEngine->m_running = false;
    pEngine->m_pPrevBlocks = NULL;
    pEngine->m_pBlocks = NULL;
    pEngine->m_pBlockData[0] = NULL;
    pEngine->m_pBlockData[1] = NULL;
    pEngine->m_p30 = NULL;
    __atomic_store_n(&pEngine->field_40, 0, __ATOMIC_SEQ_CST);
    pEngine->field_50 = 0;
    memset(pEngine->m_80, 0, sizeof(pEngine->m_80));
    pEngine->m_pBuffer60 = NULL;
    pEngine->m_p68 = NULL;
    pEngine->m_gparams = NULL;
    pEngine->m_numFields = 0;
    pEngine->m_count2884 = 0;
    pEngine->m_pFields = NULL;
    pEngine->m_pSettings = pSettings;
}

// @func 0x00b83150
void sub_0b83150(Unk_PartEngine* pEngine)
{
    sub_0c3f700(pEngine->m_80, pEngine->m_880);
    sub_0c3f950(pEngine->m_80, pEngine->m_880);

    Unk_AllocContext ctx0 = { 0x24 };
    Unk_PartBlockBuffer* pBuf = new (&ctx0, 0x10) Unk_PartBlockBuffer;
    UnkPE_ClearBuffer(pBuf);
    pEngine->m_pBuffer60 = pBuf;
    Unk_AllocContext ctx1 = { 0x24 };
    pBuf = new (&ctx1, 0x10) Unk_PartBlockBuffer;
    UnkPE_ClearBuffer(pBuf);
    pEngine->m_pBlocks = pBuf;
    Unk_AllocContext ctx2 = { 0x24 };
    pBuf = new (&ctx2, 0x10) Unk_PartBlockBuffer;
    UnkPE_ClearBuffer(pBuf);
    pEngine->m_pPrevBlocks = pBuf;

    Unk_AllocContext ctx3 = { 0x25 };
    pEngine->m_p68 = (char*)sub_0c812c0(0x8000, &ctx3, 0x80);
    Unk_AllocContext ctx4 = { 0x25 };
    pEngine->m_pBlockData[0] = (char*)sub_0c812c0(0x100000, &ctx4, 0x400);
    Unk_AllocContext ctx5 = { 0x25 };
    pEngine->m_pBlockData[1] = (char*)sub_0c812c0(0x100000, &ctx5, 0x400);
    Unk_AllocContext ctx6 = { 0x25 };
    pEngine->m_p30 = sub_0c812c0(0x80, &ctx6, 0x80);

    memset(pEngine->m_p68, 0, 0x8000);
    memset(pEngine->m_pBlockData[0], 0, 0x100000);
    memset(pEngine->m_pBlockData[1], 0, 0x100000);
    memset(pEngine->m_p30, 0, 0x80);

    UnkPE_SetBuffer(pEngine->m_pBuffer60, pEngine->m_p68, 0x8000, 0);
    UnkPE_SetBuffer(pEngine->m_pBlocks, pEngine->m_pBlockData[0], 0x100000, 0);
    pEngine->m_pCounter = sub_0c6a5e0("", 0, "", 1);
}

// The 0x25-context buffers are freed through operator delete[] (sub_0c81070), the
// block buffer headers through operator delete.
// @func 0x00b83350
void sub_0b83350(Unk_PartEngine* pEngine)
{
    sub_0c6a740(pEngine->m_pCounter);
    pEngine->m_pCounter = NULL;

    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx0 = { 0x25 };
    sub_0c7e290(&ctx0);
    if (pEngine->m_p30)
        sub_0c81070(pEngine->m_p30);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx1 = { 0x25 };
    sub_0c7e290(&ctx1);
    if (pEngine->m_pBlockData[1])
        sub_0c81070(pEngine->m_pBlockData[1]);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx2 = { 0x25 };
    sub_0c7e290(&ctx2);
    if (pEngine->m_pBlockData[0])
        sub_0c81070(pEngine->m_pBlockData[0]);
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx3 = { 0x25 };
    sub_0c7e290(&ctx3);
    if (pEngine->m_p68)
        sub_0c81070(pEngine->m_p68);
    pEngine->m_p68 = NULL;
    pEngine->m_pBlockData[0] = NULL;
    pEngine->m_pBlockData[1] = NULL;
    pEngine->m_p30 = NULL;

    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx4 = { 0x24 };
    sub_0c7e290(&ctx4);
    delete pEngine->m_pPrevBlocks;
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx5 = { 0x24 };
    sub_0c7e290(&ctx5);
    delete pEngine->m_pBlocks;
    sub_0c7cfe0("", 0, "");
    Unk_AllocContext ctx6 = { 0x24 };
    sub_0c7e290(&ctx6);
    delete pEngine->m_pBuffer60;
    pEngine->m_pBuffer60 = NULL;
    pEngine->m_pPrevBlocks = NULL;
    pEngine->m_pBlocks = NULL;
}

// @func 0x00b83500
void sub_0b83500(Unk_PartEngine* pEngine)
{
    __atomic_store_n(&pEngine->m_pBlocks->m_used, 0, __ATOMIC_SEQ_CST);
    __atomic_store_n(&pEngine->m_pPrevBlocks->m_used, 0, __ATOMIC_SEQ_CST);
    __atomic_store_n(&pEngine->m_pBuffer60->m_used, 0, __ATOMIC_SEQ_CST);
}

// One block with one particle for an effect instance; NULL when the buffer is full.
// The particle is written once before the 'pe' assert (no NULL test) and again after.
// @func 0x00b83520
Unk_PartBlock* SpawnEffect(Unk_PartEngine* pEngine, const Unk_PartDef* pDef, uint16_t slot,
                           Unk_ParticleInst* pInst, uint16_t* pSeed)
{
    Unk_PartBlock* pBlock = (Unk_PartBlock*)UnkPE_Alloc(pEngine->m_pBlocks, 0xa0);
    if (!pBlock)
        return NULL;

    UnkPE_At(uint32_t, pBlock, 0x10) = 0xb10cb10c;
    pBlock->field_0e = 0;
    pBlock->m_numQwords = 7;
    UnkPE_At(uint16_t, pBlock, 0x08) = (uint16_t)(((uint32_t)pDef->m_flags >> 23 & 2) | 1);
    UnkPE_At(uint32_t, pBlock, 0x18) = pDef->field_20;
    pBlock->field_00 = (uint64_t)pDef;
    pBlock->m_slot = slot;
    pBlock->field_16 = UnkPE_At(uint16_t, pDef, 0x04);
    pBlock->field_1c = 0;
    pBlock->m_pRootData = (Unk_PartRootData*)pInst;

    Unk_SpawnParticle* p = UnkPE_Particle(pBlock);
    p->m_birth = 0;
    p->m_flags = 1;
    p->field_34 = 0;
    p->field_30 = -1.0f;
    uint16_t seed = UnkPE_At(uint16_t, pDef, 0x4a);
    if (seed != 0) {
        p->m_seed0 = seed;
        p->m_seed1 = (uint16_t)(seed * 0x6255 + 0x986e);
    } else {
        uint16_t s = *pSeed;
        p->m_seed0 = (uint16_t)(s * 0x6255 + 0x986e);
        uint16_t s1 = (uint16_t)(s * 0x3039 + 0x50f4);
        p->m_seed1 = s1;
        *pSeed = s1;
    }
    UnkPE_At(uint16_t, pBlock, 0x28) = p->m_seed0;

    Unk_SpawnParticle* pe = UnkPE_Particle(pBlock);
    RECON_ASSERT(pe, "pe", s_file, "SpawnEffect", 0x9f);

    uint32_t birth = UnkPE_At(uint32_t, pInst, 0x14);
    pBlock->field_1c = birth;
    pe->m_birth = birth;
    pe->field_34 = birth << 16;

    Locator loc = (pInst->m_flags & 0x800) ? pInst->m_loc : pInst->m_frame.GetLocatorWs();
    Locator space1 = UnkPE_Space(pInst, UnkPE_At(uint8_t, pDef, 0x4c));
    Locator space2 = UnkPE_Space(pInst, UnkPE_At(uint8_t, pDef, 0x4d));
    UnkPE_Relative(space2, loc, pe->m_pos2, pe->m_rot2);
    UnkPE_Relative(space1, loc, pe->m_pos1, pe->m_rot1);

    if (!(pDef->m_flags & 2)) {
        float f = UnkPE_At(float, pDef, 0x190);
        if (f > 0.0f)
            pe->field_30 = f;
    }
    return pBlock;
}

// Counter 'idx' of the job table set to 'value'.
// @func 0x00b83b40
Unk_JobHandle* sub_0b83b40(GlobalParams* pGParams, uint32_t idx, uint64_t value)
{
    Unk_JobHandle* pCounter = pGParams->m_pJobTable->m_counters[idx];
    __atomic_store_n(&pCounter->field_20, value, __ATOMIC_SEQ_CST);
    sub_0c6a820(pCounter, value);
    return pCounter;
}

// @func 0x00b83b70
Unk_JobArray* sub_0b83b70(GlobalParams* pGParams, uint32_t idx, uint64_t count)
{
    return sub_0c6a850(count, pGParams->m_pJobTable->m_arrayArgs[idx], 0, 0, 3, 0x3f);
}

// Declaration without entry point: waits on argument 'arrayIdx', signals counter
// 'counterIdx'.  The two extra zero stores are in the original.
// @func 0x00b83ba0
Unk_JobDesc sub_0b83ba0(GlobalParams* pGParams, uint32_t arrayIdx, uint32_t counterIdx)
{
    Unk_JobDesc desc;
    __builtin_memset(&desc, 0, sizeof(desc));
    Unk_PartJobTable* pTable = pGParams->m_pJobTable;
    desc.field_10[0] = pTable->m_arrayArgs[arrayIdx];
    desc.field_10[1] = (uint64_t)pTable->m_counters[counterIdx];
    desc.field_10[3] = 0;
    desc.field_38 = 0;
    return desc;
}

// Builds the GlobalParams of a frame (and every job input hanging off it) under
// allocator context 0x31.
// UNRESOLVED: the view loop writes numViews 16-byte vectors from the start of the
// 0x50-byte update params, so more than two views would overwrite the pointers at
// +0x20; no bound is checked.
// @func 0x00b83be0
GlobalParams* sub_0b83be0(Unk_PartEngine* pEngine, uint64_t numViews, void* const* ppViews,
                          Unk_PartFrameParams* pFrame, Unk_PartRootCopyList* pRootCopies)
{
    Unk_AllocContext ctx = { 0x31 };
    PushAllocator(&ctx, "", 0, "");

    Unk_PartEngineSettings* pSettings = pEngine->m_pSettings;
    const void* pLookup = LookupPointer(0x11d136f7);
    GlobalParams* pGParams = (GlobalParams*)sub_0c81090(0x330, 0x80);
    Unk_SetupJobParams* pSetup = (Unk_SetupJobParams*)sub_0c810b0(0x50, 0x10);
    Unk_PartUpdateParams* pUpdate = (Unk_PartUpdateParams*)sub_0c81090(0x50, 0x10);
    Unk_CopyForRenderParams* pCopy = (Unk_CopyForRenderParams*)sub_0c81090(0x50, 0x10);
    Unk_PartJobTable* pTable = (Unk_PartJobTable*)sub_0c81090(0xe0, 0x80);
    Unk_PartBlockBuffer* pDstBlocks = (Unk_PartBlockBuffer*)sub_0c81090(0x30, 0x80);
    UnkPE_ClearBuffer(pDstBlocks);
    char* pDstBlockData = (char*)sub_0c810b0(0x100000, 0x80);
    char* pDstRootData = (char*)sub_0c810b0(UnkPE_At(uint32_t, pRootCopies, 0x0c), 0x80);   // copy list +0x0c: total size [I]
    Unk_PartRootData** ppRootData = (Unk_PartRootData**)sub_0c810b0(0x2000, 0x80);
    Unk_PartGlobalField* pDstFields = (Unk_PartGlobalField*)sub_0c810b0(0x800, 0x10);

    memset(pGParams, 0, 0x330);
    pGParams->magic = GlobalParams::kMagic;

    uint32_t flags = (pSettings->field_56 ? 0x2 : 0) | (pSettings->field_54 ? 0x10 : 0);
    flags |= (pSettings->field_12 ? 0x4 : 0);
    flags |= (pSettings->field_13 ? 0x8 : 0);
    flags |= (pSettings->field_14 ? 0x1000 : 0);
    flags |= (pSettings->field_58 ? 0x20 : 0);
    // INFERRED: slot +0x48 of the game interface returns a bool here (unk/level.h
    // declares vf_48 void); called through the vtable directly.
    Unk_GameIface* pIface = g_1524a70.field_00;
    typedef bool (*Unk_IfaceBoolFn)(Unk_GameIface*);
    flags |= (uint32_t)(*(Unk_IfaceBoolFn**)pIface)[0x48 / 8](pIface) << 6;
    if (pSettings->field_24) {
        flags |= (uint32_t)(pSettings->field_30 == 1) << 8;
        flags |= (uint32_t)(pSettings->field_30 == 2) << 9;
    }
    flags |= (pSettings->field_5c ? 0x800 : 0);
    flags |= (uint32_t)sub_0aebba0((const Unk_RenderOptions*)g_181a770) << 10;
    UnkPE_At(uint32_t, pGParams, 0x04) = flags;

    UnkPE_At(int64_t, pGParams, 0x08) = pFrame->m_frame;
    UnkPE_At(bool, pGParams, 0x10) = pFrame->field_08;
    pGParams->field_11 = pFrame->field_09;
    UnkPE_At(uint32_t, pGParams, 0x320) = pSettings->field_50;
    UnkPE_At(Unk_PartEngineSettings*, pGParams, 0x318) = pEngine->m_pSettings;
    pGParams->m_passBuffer[0] = 0;   // [0..7] one 32-byte rodata copy (0x1181160)
    pGParams->m_passBuffer[1] = 0;
    pGParams->m_passBuffer[2] = 0;
    pGParams->m_passBuffer[3] = 0;
    pGParams->m_passBuffer[4] = 0;
    pGParams->m_passBuffer[5] = 0;
    pGParams->m_passBuffer[6] = 0;
    pGParams->m_passBuffer[7] = 1;
    pGParams->m_passBuffer[8] = 2;
    pGParams->m_passBuffer[9] = 0;
    pGParams->m_passBuffer[10] = 0;
    pGParams->m_passBuffer[11] = 0;
    pGParams->m_passBuffer[12] = 0;
    pGParams->m_passBuffer[13] = 0;
    pGParams->m_passBuffer[14] = 3;
    UnkPE_At(GlobalParams*, pGParams, 0x50) = pGParams;
    pGParams->m_pSetupParams = pSetup;
    pGParams->field_60 = pUpdate;
    pGParams->m_pCopyParams = pCopy;
    pGParams->m_pJobTable = pTable;
    UnkPE_At(uint32_t, pGParams, 0x2f8) = pEngine->m_numFields;
    UnkPE_At(Unk_PartGlobalField*, pGParams, 0x300) = pEngine->m_pFields;
    uint32_t count = pEngine->m_count2884;
    UnkPE_At(uint32_t, pGParams, 0x308) = count;
    UnkPE_At(void*, pGParams, 0x310) = count ? sub_0c810b0((uint64_t)count << 8, 0x10) : NULL;
    pGParams->m_pStats = pFrame->m_pStats;
    pGParams->m_numEntries = (uint32_t)numViews;

    pTable->m_arrayArgs[14] = (uint64_t)pEngine->m_pCounter;
    for (int i = 0; i < 13; ++i)
        pTable->m_counters[i] = sub_0c6a5e0("", 0, "", 0);
    pTable->m_arrayArgs[0] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[1] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[2] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[3] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[4] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[5] = (uint64_t)sub_0c6a5e0("", 0, "", 2);
    pTable->m_arrayArgs[11] = (uint64_t)sub_0c6a5e0("", 0, "", 2);
    pTable->m_arrayArgs[7] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[6] = (uint64_t)sub_0c6a5e0("", 0, "", 2);
    pTable->m_arrayArgs[8] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[9] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[10] = (uint64_t)sub_0c6a5e0("", 0, "", 1);
    pTable->m_arrayArgs[12] = (uint64_t)sub_0c6a5e0("", 0, "", 4);
    pTable->m_arrayArgs[13] = (uint64_t)sub_0c6a5e0("", 0, "", 2);

    Unk_PartBlockBuffer* pBlocks = pEngine->m_pBlocks;
    UnkPE_At(Unk_PartBlockBuffer*, pUpdate, 0x20) = pBlocks;
    UnkPE_At(Unk_PartBlockBuffer*, pUpdate, 0x28) = pEngine->m_pBuffer60;
    UnkPE_At(int64_t*, pUpdate, 0x30) = &pEngine->field_40;
    pUpdate->m_arrays.m_pA = (uint16_t*)pEngine->m_p30;
    pUpdate->m_arrays.m_pB = (uint16_t*)pLookup;
    // One vector per view from the start of the block.
    char* pViewPos = (char*)pUpdate;
    for (uint64_t i = 0; i < numViews; ++i, pViewPos += 16)
        _mm_storeu_ps((float*)pViewPos, _mm_loadu_ps((const float*)(UnkPE_At(char*, ppViews[i], 0x08) + 0x230)));

    pCopy->m_pSrcBlocks = pBlocks;
    pCopy->m_pDstBlocks = pDstBlocks;
    pCopy->m_pDstBlockData = pDstBlockData;
    pCopy->m_copyBlocks = pFrame->field_09;
    pCopy->m_pRootCopies = pRootCopies;
    pCopy->m_pDstRootData = pDstRootData;
    pCopy->m_ppRootData = ppRootData;
    uint32_t numFields = pEngine->m_numFields;
    pCopy->m_numFields = numFields;
    pCopy->m_pSrcFields = pEngine->m_pFields;
    pCopy->m_pDstFields = pDstFields;

    Unk_SetupJobParams* pSetupParams = pGParams->m_pSetupParams;
    pSetupParams[0].m_type = 0;
    pSetupParams[0].m_pBlocks = pEngine->m_pPrevBlocks;
    pSetupParams[1].m_type = 1;
    pSetupParams[1].m_pBlocks = pBlocks;
    pSetupParams[2].m_type = 2;
    pSetupParams[2].m_pBlocks = NULL;
    pSetupParams[3].m_type = 3;
    pSetupParams[3].m_pBlocks = pDstBlocks;
    pSetupParams[4].m_type = 4;
    pSetupParams[4].m_pBlocks = NULL;

    pFrame->m_pDstBlocks = pDstBlocks;
    pFrame->m_ppRootData = ppRootData;
    pFrame->m_numFields = numFields;
    pFrame->m_pDstFields = pDstFields;
    pFrame->m_gparams = pGParams;
    PopAllocator();
    return pGParams;
}

// Setup job of type 0 plus the wait declaration, in one job array.
// @func 0x00b842d0
void KickGameUpdateJob(Unk_PartEngine* pEngine)
{
    Unk_AllocContext ctx = { 0x31 };
    PushAllocator(&ctx, "", 0, "");
    Unk_JobArray* pArray = sub_0b83b70(pEngine->m_gparams, 0, 2);
    Unk_JobHandle* pCounter = sub_0b83b40(pEngine->m_gparams, 0, 1);
    SetupJob* pJob = new SetupJob(pEngine->m_gparams, pEngine->m_gparams->m_pSetupParams);
    Unk_JobDesc job;
    UnkPE_InitJobDesc(&job, SetupJobEntryPoint, pJob, pCounter);
    uint64_t jobsAdded = sub_0c6abd0(pArray, &job, 1);
    Unk_JobDesc wait = sub_0b83ba0(pEngine->m_gparams, 1, 0);
    jobsAdded += sub_0c6abd0(pArray, &wait, 1);
    RECON_ASSERT(jobsAdded == 2, "jobsAdded == 2", s_file, "KickGameUpdateJob", 0x19a);
    sub_0c6ab40(pArray);
    PopAllocator();
}

// Clears job-table arguments 0..3 and kicks copy-for-render (sub_0c3d0d0).
// @func 0x00b84460
void sub_0b84460(Unk_PartEngine* pEngine)
{
    __atomic_store_n(&((Unk_JobHandle*)pEngine->m_gparams->m_pJobTable->m_arrayArgs[0])->field_20, 0, __ATOMIC_SEQ_CST);
    __atomic_store_n(&((Unk_JobHandle*)pEngine->m_gparams->m_pJobTable->m_arrayArgs[1])->field_20, 0, __ATOMIC_SEQ_CST);
    __atomic_store_n(&((Unk_JobHandle*)pEngine->m_gparams->m_pJobTable->m_arrayArgs[2])->field_20, 0, __ATOMIC_SEQ_CST);
    __atomic_store_n(&((Unk_JobHandle*)pEngine->m_gparams->m_pJobTable->m_arrayArgs[3])->field_20, 0, __ATOMIC_SEQ_CST);
    Unk_AllocContext ctx = { 0x31 };
    PushAllocator(&ctx, "", 0, "");
    sub_0c3d0d0(pEngine->m_gparams);
    PopAllocator();
}

// Frame start.
// @func 0x00b84500
void sub_0b84500(Unk_PartEngine* pEngine, Unk_PartFrameParams* pFrame, Unk_PartRootCopyList* pRootCopies,
                 uint64_t numViews, void* const* ppViews)
{
    bool kick = pFrame->field_08;
    if (kick) {
        char* pData = pEngine->m_pBlockData[0];
        pEngine->m_pBlockData[0] = pEngine->m_pBlockData[1];
        pEngine->m_pBlockData[1] = pData;
        UnkPE_SetBuffer(pEngine->m_pPrevBlocks, pData, 0x100000, pEngine->m_pBlocks->m_used);
        UnkPE_SetBuffer(pEngine->m_pBlocks, pEngine->m_pBlockData[0], 0x100000, 0);
    }
    __atomic_store_n(&pEngine->m_pBuffer60->m_used, 0, __ATOMIC_SEQ_CST);
    pEngine->m_gparams = sub_0b83be0(pEngine, numViews, ppViews, pFrame, pRootCopies);
    pEngine->m_numFields = 0;
    pEngine->m_count2884 = 0;
    pEngine->m_pFields = NULL;

    Unk_JobHandle* pCounter;
    if (kick) {
        KickGameUpdateJob(pEngine);
        pCounter = (Unk_JobHandle*)pEngine->m_gparams->m_pJobTable->m_arrayArgs[0];
    } else {
        sub_0b84460(pEngine);
        pCounter = (Unk_JobHandle*)pEngine->m_gparams->m_pJobTable->m_arrayArgs[4];
    }
    int64_t value = (int64_t)__sync_sub_and_fetch(&pCounter->field_20, 1);
    sub_0c6a820(pCounter, value);
    pEngine->m_running = true;
    sub_0b846d0(pEngine, UnkPE_At(int64_t, pEngine->m_gparams, 0x08));
}

// @func 0x00b846d0
void sub_0b846d0(Unk_PartEngine* pEngine, int64_t frame)
{
    sub_0c6b160(pEngine->m_pCounter, 1 - frame, 1);
    int64_t cur = UnkPE_At(int64_t, pEngine->m_gparams, 0x08);
    if (cur <= frame && pEngine->m_running) {
        sub_0c6b160(pEngine->m_pCounter, -cur, 1);
        sub_0b84760(pEngine);
        pEngine->m_running = false;
    }
}

// @func 0x00b84730
bool sub_0b84730(Unk_PartEngine* pEngine, int64_t frame)
{
    if ((int64_t)__atomic_load_n(&pEngine->m_pCounter->field_20, __ATOMIC_RELAXED) >= -frame)
        return false;
    if (UnkPE_At(int64_t, pEngine->m_gparams, 0x08) > frame)
        return false;
    return pEngine->m_running;
}

// AssertJobsNotRunning (__FUNCTION__): counters 0..4 of the job table must be zero.
// @func 0x00b84760
void sub_0b84760(Unk_PartEngine* pEngine)
{
    Unk_PartJobTable* pTable = pEngine->m_gparams->m_pJobTable;
    int64_t jobCounterSetupPreupdate = (int64_t)pTable->m_counters[0]->field_20;
    int64_t jobCounterPreupdate = (int64_t)pTable->m_counters[1]->field_20;
    int64_t jobCounterSetupUpdate = (int64_t)pTable->m_counters[2]->field_20;
    int64_t jobCounterUpdate = (int64_t)pTable->m_counters[3]->field_20;
    int64_t jobCounterCopyForRender = (int64_t)pTable->m_counters[4]->field_20;
    RECON_ASSERTF(jobCounterSetupPreupdate == 0, "jobCounterSetupPreupdate == 0", s_file, "AssertJobsNotRunning",
                  0x206, "%d SetupPreupdate jobs still running!", jobCounterSetupPreupdate);
    RECON_ASSERTF(jobCounterPreupdate == 0, "jobCounterPreupdate == 0", s_file, "AssertJobsNotRunning",
                  0x207, "%d Preupdate jobs still running!", jobCounterPreupdate);
    RECON_ASSERTF(jobCounterSetupUpdate == 0, "jobCounterSetupUpdate == 0", s_file, "AssertJobsNotRunning",
                  0x208, "%d SetupUpdate jobs still running!", jobCounterSetupUpdate);
    RECON_ASSERTF(jobCounterUpdate == 0, "jobCounterUpdate == 0", s_file, "AssertJobsNotRunning",
                  0x209, "%d Update jobs still running!", jobCounterUpdate);
    RECON_ASSERTF(jobCounterCopyForRender == 0, "jobCounterCopyForRender == 0", s_file, "AssertJobsNotRunning",
                  0x20a, "%d CopyForRender jobs still running!", jobCounterCopyForRender);
}

// @func 0x00b849a0
void sub_0b849a0(Unk_PartEngine* pEngine, uint32_t numFields, uint32_t count2884, Unk_PartGlobalField* pFields)
{
    pEngine->m_numFields = numFields;
    pEngine->m_count2884 = count2884;
    pEngine->m_pFields = pFields;
}

// Both constructor copies are emitted (complete object C1 at 0xb849c0, the one with
// callers; base object C2 at 0xb84a00).  INFERRED: which copy is which.
// @func 0x00b849c0 sym=_ZN17Unk_PartBlockIterC1EPK19Unk_PartBlockBuffer
// @func 0x00b84a00 sym=_ZN17Unk_PartBlockIterC2EPK19Unk_PartBlockBuffer
Unk_PartBlockIter::Unk_PartBlockIter(const Unk_PartBlockBuffer* pBuffer)
{
    if (pBuffer) {
        m_pBegin = pBuffer->m_pData;
        m_pEnd = pBuffer->m_pData + pBuffer->m_used;
        field_18 = pBuffer->m_pLimit;
    } else {
        m_pBegin = NULL;
        m_pEnd = NULL;
        field_18 = NULL;
    }
    m_pCur = m_pBegin;
}

// @func 0x00b84a40
void sub_0b84a40(Unk_PartBlockRange* pOut, const Unk_PartBlockBuffer* pBuffer)
{
    char* pData = pBuffer->m_pData;
    pOut->m_pCur = pData;
    pOut->m_pBegin = pData;
    pOut->m_pEnd = pData + pBuffer->m_used;
}

// Particle stride from the block's definition: optional 0x40-byte trail data (type
// 5, field_198), 0x40 bytes for flag bit 20, 0x10 for types 3 and 4, field slots
// for flag bit 3 (+0x131 count), plus field_48 units.  [V] (meanings [I])
// @func 0x00b84a60
void sub_0b84a60(Unk_PartSlotIter* pOut, Unk_PartBlock* pBlock)
{
    const Unk_PartDef* pDef = (const Unk_PartDef*)pBlock->field_00;
    uint16_t type = pDef->field_198;
    uint64_t flags = pDef->m_flags;
    uint64_t extra = 0;
    if (flags & 8)
        extra = ((uint32_t)UnkPE_At(uint8_t, pDef, 0x131) * 16 + 0x3f) & ~0xfu;
    uint64_t bytes = (type == 5 ? 0x40 : 0) + ((flags & 0x100000) ? 0x40 : 0) +
                     ((uint16_t)(type - 3) < 2 ? 0x10 : 0) + extra;
    pOut->m_stride = (bytes >> 4) + pDef->field_48;
    char* pFirst = (char*)pBlock + 0x30;
    pOut->m_pFirst = pFirst;
    pOut->m_pCur = pFirst;
    pOut->m_pEnd = pFirst + (uint64_t)pBlock->field_0e * 16;
}
