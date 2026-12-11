// Reconstruction of TU 1447 (0xc3f130..0xc3f51a, 6 functions): the particle BakeFields job.
// Reconstruction by render-1.
//
// Path UNRESOLVED.  The TU has no path string; its only string is the job name
// 'BakeFieldsJobEntryPoint' [string-evidence 0x11931b8, registered by the static
// initialiser].  It sits between ndlib/render/particle/ngen/particle-light-probes.cpp
// (TU 1446) and particle-preupdate.cpp (TU 1449); db/curated/tu_modules.csv gives
// ndlib/render/particle/ngen (neighbour interpolation).  The file name stays tu_1447.cpp
// (src/unsorted/AGENTS.md).
//
// The job (constructed by particle-setup.cpp with `new Unk_BakeFieldsJob(m_gparams)`) holds the
// GlobalParams pointer.  The entry point walks the 32-byte field records at GlobalParams +0x300
// (count +0x2f8): for each with a definition (+0x08) it evaluates that definition's field
// nodes into the 0x100-byte states at GlobalParams +0x310 (capacity +0x308) through
// sub_0c57c60, with the same evaluation context particle-update.cpp builds.  Those GlobalParams
// offsets lie inside the variable entry array of the shared declaration, so they are read by
// offset here [V 0xc3f335, 0xc3f350, 0xc3f3d3, 0xc3f3da].
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/job.h"            // Unk_JobNameRecord, sub_0002570
#include "unk/particle-ngen.h"  // Unk_BakeFieldsJob, GlobalParams, sub_0c57c60, Unk_PartEvalCtxView

// @func 0x00c3f130 sym=_ZL11sub_0c3f130PcmPKcz
// @func 0x00c3f1f0 sym=_ZL11sub_0c3f1f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3f130, sub_0c3f1f0)

// One field record at GlobalParams +0x300 (0x20 bytes [V shl rdx, 5]); only this TU reads it.
struct Unk_T1447FieldRec
{
    uint8_t            pad_00[8];
    Unk_PartSystemDef* m_pDef;     // +0x08 NULL = skip
    Unk_ParticleInst*  m_pInst;    // +0x10
    uint16_t           m_seed;     // +0x18
    uint8_t            pad_1a[6];
};

// @func 0x00c3f310 sym=_ZN17Unk_BakeFieldsJobC2EP12GlobalParams
// Stores the GlobalParams pointer (the job's only field [V]).
Unk_BakeFieldsJob::Unk_BakeFieldsJob(GlobalParams* pGParams)
{
    *(GlobalParams**)m_data = pGParams;
}

// Body shared by sub_0c3f320 and the entry point (both copies are identical in the image).
static inline void T1447_Bake(Unk_BakeFieldsJob* pJob)
{
    const uint8_t* g = *(const uint8_t* const*)pJob->m_data;
    if (*(const uint32_t*)(g + 0x2f8) == 0)
        return;
    uint32_t used = 0;
    for (uint32_t i = 0; i < *(const uint32_t*)(g + 0x2f8); ++i)
    {
        const Unk_T1447FieldRec* pRec = *(const Unk_T1447FieldRec* const*)(g + 0x300) + i;
        if (pRec->m_pDef == NULL)
            continue;
        Unk_ParticleInst* pInst = pRec->m_pInst;
        const uint64_t word = *(const uint64_t*)((const uint8_t*)pInst + 0x18);
        Unk_PartEvalCtxView ctx;
        ctx.m_t0 = (float)(uint64_t)(uint32_t)((uint32_t)word - UnkP_InstStartFrame(pInst)) / 300.0f;
        ctx.m_t1 = (float)(int32_t)((word >> 36) & 0xfff) / 300.0f;
        ctx.m_t2 = 0.0f;
        ctx.m_pDef = pRec->m_pDef;
        ctx.m_pInst = pInst;
        ctx.m_seed = pRec->m_seed;
        Unk_PartFieldState* pStates =
            (Unk_PartFieldState*)(*(uint8_t* const*)(g + 0x310) + ((uint64_t)used << 8));
        // The second argument is the remaining capacity (+0x308 minus the states used) [V esi].
        const uint32_t room = *(const uint32_t*)(g + 0x308) - used;
        used += sub_0c57c60(pStates, (void*)(uintptr_t)room, (Unk_PartEvalCtx*)&ctx);
        g = *(const uint8_t* const*)pJob->m_data;
    }
}

// @func 0x00c3f320
// An out-of-line copy of the entry point's body taking the job directly; no caller.  It reads
// its 300 from its own constant (0x11931b0 vs 0x11931b4) [V].
void sub_0c3f320(Unk_BakeFieldsJob* pJob)
{
    T1447_Bake(pJob);
}

// @func 0x00c3f410
// Job entry point: the argument is the Unk_BakeFieldsJob.
void BakeFieldsJobEntryPoint(uint64_t arg)
{
    T1447_Bake((Unk_BakeFieldsJob*)arg);
}

// Job-name record of the entry point [V 0x1aa04b0].
Unk_JobNameRecord g_1aa04b0;

// @func 0x00c3f500 sym=_GLOBAL__sub_I_tu_1447.cpp
// Static initialiser (init_array entry 0x1555618): registers the entry point by name.
static struct Unk_T1447Init
{
    Unk_T1447Init() { sub_0002570(&g_1aa04b0, "BakeFieldsJobEntryPoint", BakeFieldsJobEntryPoint); }
} s_init1447;
