// Reconstruction of TU 1265 (0xaccb40..0xacd579, 10 functions) by render-44.
// No source-path string: its only strings are the job names 'UpdateFgJob' and
// 'PrepareForRenderFgJob' [N], which are not a path.  It sits between TU 1264 (path unknown) and
// TU 1266 (ndlib/render/draw-control.cpp); tu_modules.csv labels it ndlib/render by neighbour
// interpolation, so the file lives in src/unsorted/.
//
// Foreground instance lists (Unk_FgInstanceList, unk/render.h): collect the instances of the used
// anim slots, run a filter, and snapshot / apply the per-frame MeshInstanceData of every listed
// instance in twelve jobs through SpawnerJob.
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"        // Unk_AllocContext, Unk_JobDesc, sub_0c812c0, sub_0c6af50
#include "unk/corelib-memory.h" // sub_0c81190, sub_0c811e0
#include "unk/job.h"            // Unk_JobNameRecord, sub_0002570
#include "unk/anim-layer.h"     // Unk_AnimMgr, Unk_AnimSlotMask, sub_09ffcc0, g_172ad80
#include "unk/foreground.h"     // Unk_FgInstance, g_17a8d00
#include "unk/render.h"
#include "../shared/corelib/job/job-system.h"   // Unk_SpawnerJobData, SpawnerJob

// @func 0x00accb40 sym=_ZL11sub_0accb40PcmPKcz
// @func 0x00accc00 sym=_ZL11sub_0accc00PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0accb40, sub_0accc00)

enum { kFgJobCount = 12 };   // [V] twelve declarations (0x300 bytes), count / 12 per job

// Argument block of one UpdateFgJob (0x20 bytes on sub_0acd210's stack) [V 0xacd320].
struct Unk_UpdateFgJobArgs
{
    Unk_FgPreparedSet* m_pSet;      // +0x00
    uint8_t*           m_pData;     // +0x08 0x170-byte MeshInstanceData array
    Unk_FgInstance**   m_ppItems;   // +0x10 the list's items
    uint32_t           m_begin;     // +0x18
    uint32_t           m_end;       // +0x1c
};

// Argument block of one PrepareForRenderFgJob (0x18 bytes on sub_0acd440's stack) [V 0xacd4b0].
struct Unk_PrepareFgJobArgs
{
    Unk_FgPreparedPair* m_pairs;    // +0x00
    Unk_FgInstance**    m_ppItems;  // +0x08 the output list's items
    uint32_t            m_begin;    // +0x10
    uint32_t            m_end;      // +0x14
};

static inline uint8_t* Unk_InstBytes(Unk_FgInstance* p)
{
    return (uint8_t*)p;
}

void sub_0acd120(Unk_AnimData* pAnim, void* pData);

// @func 0x00accd20
// [V] Mask = used anim slots (Unk_AnimSlotMask::SetQuerySlots on g_172ad80, inlined); appends the
// visible instances of every slot (sub_0acd120), then drops those with bit 0 of +0x198 set.
void sub_0accd20(Unk_FgInstanceList* pOut)
{
    pOut->m_count = 0;
    Unk_AnimSlotMask mask;
    mask.SetQuerySlots((const Unk_AnimMgrBits*)g_172ad80);
    sub_09ffcc0((Unk_AnimMgr*)g_172ad80, &mask, sub_0acd120, pOut);

    int32_t n = 0;
    for (uint64_t i = 0; i < pOut->m_count; i++)
    {
        Unk_FgInstance* pInst = pOut->m_items[i];
        if (!(Unk_InstBytes(pInst)[0x198] & 1))
            pOut->m_items[n++] = pInst;
    }
    pOut->m_count = n;
}

// @func 0x00acd120
// sub_09ffcc0 callback [V]: the anim data's instance indices (+0x100, +0xfc of them, clamped to the
// list's free room) are looked up in g_17a8d00's instance array; instances with none of the bits
// 0..2 of +0x198 set are appended.
void sub_0acd120(Unk_AnimData* pAnim, void* pData)
{
    Unk_FgInstanceList* pOut = (Unk_FgInstanceList*)pData;
    const uint8_t* pA = (const uint8_t*)pAnim;
    uint32_t start = pOut->m_count;
    uint32_t room = 0x800 - start;
    uint32_t count = *(const uint32_t*)(pA + 0xfc);
    if (count > room)
        count = room;

    int32_t n = 0;
    if (count != 0)
    {
        Unk_FgInstance** ppDst = &pOut->m_items[start];
        for (uint64_t i = 0; i < count; i++)
        {
            uint32_t idx = (*(const uint32_t* const*)(pA + 0x100))[i];
            Unk_FgInstance* pInst = &g_17a8d00.m_head.m_pInstances[idx];
            if ((Unk_InstBytes(pInst)[0x198] & 7) == 0)
                ppDst[n++] = pInst;
        }
        start = pOut->m_count;
    }
    pOut->m_count = start + n;
}

// @func 0x00acd190
// [V] Clears pOut and hands it to the filter (vtable slot 0, tail call).
void sub_0acd190(Unk_FgInstanceList* pOut, Unk_FgInstanceFilter* pFilter, uint32_t a, uint32_t b,
                 const Unk_Vec4f* pPos)
{
    pOut->m_count = 0;
    pFilter->Filter(pOut, a, b, pPos);
}

// @func 0x00acd1b0
// [N] job name.  For each index in [begin, end): records (instance, data) in the set and takes the
// instance's MeshInstanceData snapshot (sub_0afcee0).
static void UpdateFgJob(uint64_t arg)
{
    Unk_UpdateFgJobArgs* a = (Unk_UpdateFgJobArgs*)arg;
    for (uint32_t i = a->m_begin; i < a->m_end; i++)
    {
        Unk_FgMeshInstData* pData = (Unk_FgMeshInstData*)(a->m_pData + (uint64_t)i * 0x170);
        Unk_FgInstance* pInst = a->m_ppItems[i];
        a->m_pSet->m_pairs[i].m_pInst = pInst;
        a->m_pSet->m_pairs[i].m_pData = pData;
        sub_0afcee0(pInst, pData);
    }
}

// @func 0x00acd210
// [V] Allocates the result (context 0x31), the pair array and a MeshInstanceData array (both plain
// operator new[] calls of count * size, no overflow check), constructs every data record (the
// Unk_FgMeshInstData constructor of fg-instance.cpp, inlined: box min = FLT_MAX, max = -FLT_MAX,
// +0xe0 = 0, +0xe8..+0x110 = 0), then runs twelve UpdateFgJob jobs through SpawnerJob and waits.
Unk_FgPreparedSet* sub_0acd210(Unk_FgInstanceList* pList)
{
    Unk_AllocContext ctx0 = { 0x31 };
    Unk_FgPreparedSet* pSet = (Unk_FgPreparedSet*)sub_0c81190(0x10, &ctx0);
    Unk_AllocContext ctx1 = { 0x31 };
    pSet->m_pairs = (Unk_FgPreparedPair*)sub_0c811e0((uint64_t)pList->m_count << 4, &ctx1);

    uint32_t count = pList->m_count;
    Unk_AllocContext ctx2 = { 0x31 };
    uint8_t* pData = (uint8_t*)sub_0c811e0((uint64_t)count * 0x170, &ctx2);
    for (uint64_t i = 0; i < count; i++)
    {
        uint8_t* d = pData + i * 0x170;
        for (int k = 0; k < 4; k++)
        {
            ((float*)(d + 0x90))[k] = 3.40282347e+38f;    // 0x116e5e0
            ((float*)(d + 0xa0))[k] = -3.40282347e+38f;   // 0x116e5f0
        }
        *(uint32_t*)(d + 0xe0) = 0;
        for (int k = 0; k < 5; k++)
            ((uint64_t*)(d + 0xe8))[k] = 0;
    }
    pSet->m_count = pList->m_count;

    Unk_AllocContext jobCtx = { 0xb };
    Unk_JobDesc* descs = (Unk_JobDesc*)sub_0c812c0(0x300, &jobCtx, 0x40);
    Unk_UpdateFgJobArgs args[kFgJobCount];
    uint32_t perJob = pList->m_count / kFgJobCount;
    uint32_t begin = 0;
    for (int j = 0; j < kFgJobCount; j++)
    {
        args[j].m_pSet = pSet;
        args[j].m_pData = pData;
        args[j].m_ppItems = pList->m_items;
        args[j].m_begin = begin;
        begin += perJob;
        args[j].m_end = begin;
        if (j == kFgJobCount - 1)
            args[j].m_end = pList->m_count;   // the last job takes the remainder
        descs[j].field_00 = UpdateFgJob;
        descs[j].field_08 = (uint64_t)&args[j];
        for (int k = 0; k < 5; k++)
            descs[j].field_10[k] = 0;
        descs[j].field_38 = 0;
    }

    Unk_SpawnerJobData data;
    data.field_00 = descs;
    data.field_08 = kFgJobCount;
    data.m_jobsPerBatch = kFgJobCount;
    sub_0c6af50(SpawnerJob, &data, 0, "", 0, "");
    return pSet;
}

// @func 0x00acd3e0
// [N] job name.  For each index in [begin, end): applies the snapshot to the instance's mesh
// (sub_0afd010) and stores the instance in the output list.
static void PrepareForRenderFgJob(uint64_t arg)
{
    Unk_PrepareFgJobArgs* a = (Unk_PrepareFgJobArgs*)arg;
    for (uint32_t i = a->m_begin; i < a->m_end; i++)
    {
        Unk_FgInstance* pInst = a->m_pairs[i].m_pInst;
        sub_0afd010(pInst, a->m_pairs[i].m_pData);
        a->m_ppItems[i] = pInst;
    }
}

// @func 0x00acd440
// [V] pOut gets the set's instances in order, after twelve PrepareForRenderFgJob jobs (job context
// 0x34) have applied every snapshot.
void sub_0acd440(Unk_FgInstanceList* pOut, void* pSrc)
{
    Unk_FgPreparedSet* pSet = (Unk_FgPreparedSet*)pSrc;
    pOut->m_count = pSet->m_count;

    Unk_AllocContext jobCtx = { 0x34 };
    Unk_JobDesc* descs = (Unk_JobDesc*)sub_0c812c0(0x300, &jobCtx, 0x40);
    Unk_PrepareFgJobArgs args[kFgJobCount];
    uint32_t perJob = pOut->m_count / kFgJobCount;
    uint32_t begin = 0;
    for (int j = 0; j < kFgJobCount; j++)
    {
        args[j].m_pairs = pSet->m_pairs;
        args[j].m_ppItems = pOut->m_items;
        args[j].m_begin = begin;
        begin += perJob;
        args[j].m_end = begin;
        if (j == kFgJobCount - 1)
            args[j].m_end = pOut->m_count;
        descs[j].field_00 = PrepareForRenderFgJob;
        descs[j].field_08 = (uint64_t)&args[j];
        for (int k = 0; k < 5; k++)
            descs[j].field_10[k] = 0;
        descs[j].field_38 = 0;
    }

    Unk_SpawnerJobData data;
    data.field_00 = descs;
    data.field_08 = kFgJobCount;
    data.m_jobsPerBatch = kFgJobCount;
    sub_0c6af50(SpawnerJob, &data, 0, "", 0, "");
}

// Job-name registration (INFERRED: the original uses a registration object per job; only the
// static initialiser below is in the image).
struct Unk_JobNameReg
{
    Unk_JobNameReg(Unk_JobNameRecord* pRec, const char* name, void (*fn)(uint64_t))
    {
        sub_0002570(pRec, name, fn);
    }
};
static Unk_JobNameRecord g_180cb60;
static Unk_JobNameRecord g_180cb78;

// @func 0x00acd540 sym=_GLOBAL__sub_I_tu_1265.cpp
// Static initialiser [V]: registers both job names.
static Unk_JobNameReg s_regUpdateFgJob(&g_180cb60, "UpdateFgJob", UpdateFgJob);
static Unk_JobNameReg s_regPrepareForRenderFgJob(&g_180cb78, "PrepareForRenderFgJob", PrepareForRenderFgJob);
