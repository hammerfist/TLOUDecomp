// shared/src/ndlib/render/particle/ngen/particle-setup.cpp (TU 1445, 0xc3c360..0xc3e57a, 22 functions).
// Reconstruction by o55-rpart-2.  Path from the assert strings.
//
// Particle setup job.  A SetupJob of type 0..4 lists the live particle blocks of its
// input buffer, sorts them (QuickSort from corelib/util/bigsort.h), groups them and
// builds the next stage of the particle job graph: bake-fields and preupdate jobs
// (type 0), update jobs plus copy-for-render (type 1), draw registration (type 2),
// cull, light-probe and draw-env jobs (type 3) and the sort jobs (type 4).  Every
// stage ends with a SetupJob of the next type.  Jobs go through the corelib job
// system as 0x40-byte declarations; counters and job arrays come from the particle
// engine (sub_0b83b40 / sub_0b83b70 / sub_0b83ba0).  The job reports its run time
// (microseconds) to the stats block of the shared GlobalParams.
//
// The PrepareN / RunN member names are INFERRED placeholders (type N stage): the
// Prepare functions are emitted out of line but only called inlined.
//
// Names with image evidence: SetupJob (the constructor's __FUNCTION__),
// CreateBlockList (assert __FUNCTION__), m_pInputIterator, GlobalParams, kMagic,
// m_gparams (assert text), EntryPoint (__FUNCTION__ of SetupJobEntryPoint's assert),
// SetupJobEntryPoint (job-name registration string), QuickSort (bigsort.h assert).
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Release
#include "unk/startup.h"       // PushAllocator, PopAllocator, Unk_AllocContext, Unk_JobDesc
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/job.h"           // Unk_JobNameRecord, sub_0002570
#include "unk/particle-ngen.h" // GlobalParams, SetupJob, job classes, block iterator
#include "../../../../corelib/job/job-system.h"   // sub_0c6abd0, sub_0c6ab40

#define PARTICLE_SETUP_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/particle/ngen/particle-setup.cpp"

// @func 0x00c3c360 sym=_ZL11sub_0c3c360PcmPKcz
// @func 0x00c3c420 sym=_ZL11sub_0c3c420PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c3c360, sub_0c3c420)

typedef int (*Unk_SetupBlockCompare)(const Unk_SetupBlock* a, const Unk_SetupBlock* b);
int64_t sub_0c3c920(const Unk_SetupBlock* a, const Unk_SetupBlock* b);
void sub_0c3e160(Unk_SetupBlock* arr, uint32_t n, Unk_SetupBlockCompare cmp, int32_t* istack, uint32_t bufferSize);

// Stack array of 'count' job declarations, 64-byte aligned by hand: alloca of
// count * 64 + 64 bytes, rounded up.  [V] (INFERRED: a macro or inline in the original)
#define Unk_AllocaJobDescs(count)     ((Unk_JobDesc*)(((uintptr_t)__builtin_alloca((count) * sizeof(Unk_JobDesc) + 0x40) + 0x3f) & ~(uintptr_t)0x3f))

// Job declaration: entry point, argument, counter; the rest cleared.
static inline void Unk_InitJobDesc(Unk_JobDesc* pDesc, void (*fn)(uint64_t), void* pArg, Unk_JobHandle* pCounter)
{
    pDesc->field_00 = fn;
    pDesc->field_08 = (uint64_t)pArg;
    __builtin_memset(pDesc->field_10, 0, sizeof(pDesc->field_10) + sizeof(pDesc->field_38));
    pDesc->field_10[0] = (uint64_t)pCounter;
}

// Number of views the cull and sort jobs run for: one when GlobalParams flag 0x4 is
// set, else one per GlobalParams entry.
static inline uint64_t Unk_NumViews(const GlobalParams* pGParams)
{
    uint64_t numViews = 1;
    if (!(pGParams->m_flags05 & 4))
        numViews = pGParams->m_numEntries;
    return numViews;
}

// @func 0x00c3c540
SetupJob::SetupJob(GlobalParams* pGParams, Unk_SetupJobParams* pParams)
    : m_gparams(pGParams), m_pParams(pParams), m_flags(0)
{
    // m_pBlockList and m_numBlocks are cleared as one 16-byte store.
    __builtin_memset(&m_pBlockList, 0, sizeof(m_pBlockList) + sizeof(m_numBlocks));
    RECON_ASSERT(GlobalParams::kMagic == m_gparams->magic, "GlobalParams::kMagic == m_gparams->magic",
                 PARTICLE_SETUP_FILE, "SetupJob", 0x20);
}

// @func 0x00c3c5a0
void SetupJob::Start()
{
    m_startTicks = __rdtsc();
    Unk_SetupJobParams* pParams = m_pParams;
    m_type = pParams->m_type;
    Unk_PartBlockIter* pIter = NULL;
    if (pParams->m_pBlocks != NULL)
        pIter = new Unk_PartBlockIter(pParams->m_pBlocks);
    m_pInputIterator = pIter;
}

// Appends a block to the list (at most 0x800 are kept; the count keeps running).
static inline void Unk_AddBlock(SetupJob* pJob, Unk_PartBlock* pBlock)
{
    uint64_t n = pJob->m_numBlocks;
    if (n < 0x800) {
        Unk_SetupBlock* pEntry = &pJob->m_pBlockList[n];
        pEntry->m_pBlock = pBlock;
        pEntry->m_count = 0;
        pEntry->m_same = false;
    }
    pJob->m_numBlocks = n + 1;
}

// @func 0x00c3c600
// Lists the blocks of the input buffer that are live (flag bit 0 of the header word at
// +0x08, or a non-zero count in its top 16 bits) and have an owner (+0x00); without
// 'all' a block also needs flag bit 1 or that count.  Sorts the list by owner, then by
// root-data slot.
// UNRESOLVED: the original reads the 8 bytes at +0x08 as one value (one load, then
// and 1 / shr 0x30); written here as a copy of that word.
void SetupJob::CreateBlockList(bool all)
{
    RECON_ASSERT(m_pInputIterator, "m_pInputIterator", PARTICLE_SETUP_FILE, "CreateBlockList", 0x3a);
    m_pBlockList = new Unk_SetupBlock[0x800];
    m_numBlocks = 0;
    for (Unk_PartBlock* pBlock = m_pInputIterator->Begin(); pBlock != NULL; pBlock = m_pInputIterator->Next()) {
        uint64_t word = *(const uint64_t*)((const char*)pBlock + 8);
        uint16_t count = (uint16_t)(word >> 48);
        if (!((word & 1) | count))
            continue;
        if (all) {
            if (pBlock->field_00 != 0)
                Unk_AddBlock(this, pBlock);
        } else {
            if (pBlock->field_00 != 0 && ((word & 2) || count != 0))
                Unk_AddBlock(this, pBlock);
        }
    }

    uint64_t n = m_numBlocks;
    if (n > 0x800) {
        m_flags |= 1;
        m_numBlocks = 0x800;
        n = 0x800;
    }
    if (n != 0) {
        uint32_t count = (uint32_t)n;
        if (count >= 2) {
            ScopedTempAllocator scope("", 0, "");
            uint64_t bufferSize = (uint64_t)count * 16;
            sub_0c3e160(m_pBlockList, count, (Unk_SetupBlockCompare)sub_0c3c920,
                        (int32_t*)::operator new[](bufferSize), (uint32_t)bufferSize);
        }
    }
}

// @func 0x00c3c920
// Block-list order: by owner, then by root-data slot.
// UNRESOLVED: returns a 64-bit value (the owner difference, or the sign of the slot
// difference sign-extended) while QuickSort tests only the low 32 bits; the original
// comparator type is not known, hence the cast at the call.
int64_t sub_0c3c920(const Unk_SetupBlock* a, const Unk_SetupBlock* b)
{
    int64_t d = (int64_t)(a->m_pBlock->field_00 - b->m_pBlock->field_00);
    if (d != 0)
        return d;
    int32_t s = (int32_t)a->m_pBlock->m_slot - (int32_t)b->m_pBlock->m_slot;
    return (s > 0) - (s < 0);
}

// @func 0x00c3c950
// Splits the sorted list into groups of at most 16 blocks with the same owner; a
// group also ends where the 'same slot as a neighbour' flag changes.  Stores the group
// size and that flag in the first entry of each group and returns the number of groups.
// Kept as in the image: when the flag changes, the stored flag is the one of the block
// that ended the group.
uint64_t SetupJob::GroupBlocks()
{
    uint64_t numGroups = 0;
    uint64_t n = m_numBlocks;
    Unk_SetupBlock* pList = m_pBlockList;
    for (uint64_t i = 0; i < n; ++numGroups) {
        uint64_t count = 0;
        bool same = false;
        if (i < n) {
            uint64_t key = pList[i].m_pBlock->field_00;
            bool prevSame = false;
            do {
                if (count > 15)
                    break;
                Unk_SetupBlock* pEntry = &m_pBlockList[i + count];
                Unk_PartBlock* pBlock = pEntry->m_pBlock;
                if (pBlock->field_00 != key)
                    break;
                Unk_PartBlock* pPrev = i + count != 0 ? pEntry[-1].m_pBlock : NULL;
                Unk_PartBlock* pNext = i + count + 1 != m_numBlocks ? pEntry[1].m_pBlock : NULL;
                same = (pPrev != NULL && key == pPrev->field_00 && pBlock->m_slot == pPrev->m_slot) ||
                       (pNext != NULL && key == pNext->field_00 && pBlock->m_slot == pNext->m_slot);
                if (count != 0 && prevSame != same)
                    break;
                ++count;
                prevSame = same;
            } while (i + count < m_numBlocks);
        }
        pList[i].m_count = (uint16_t)count;
        pList[i].m_same = same;
        i += count;
    }
    return numGroups;
}

// @func 0x00c3cab0
void SetupJob::Prepare0()
{
    CreateBlockList(true);
}

// @func 0x00c3cac0
// Type 0: groups the blocks by owner; one bake-fields job and one preupdate job per
// group (counter 1), then the setup job of type 1 (counter 2).
void SetupJob::Run0()
{
    uint64_t numJobs = 1;
    uint64_t n = m_numBlocks;
    Unk_SetupBlock* pList = m_pBlockList;
    for (uint64_t i = 0; i < n; ++numJobs) {
        uint64_t count = 0;
        if (i < n) {
            uint64_t key = pList[i].m_pBlock->field_00;
            do {
                if (m_pBlockList[i + count].m_pBlock->field_00 != key)
                    break;
                ++count;
            } while (i + count < m_numBlocks);
        }
        pList[i].m_count = (uint16_t)count;
        i += count;
    }

    Unk_JobHandle* pCounter = sub_0b83b40(m_gparams, 1, numJobs);
    Unk_JobHandle* pNextCounter = sub_0b83b40(m_gparams, 2, 1);
    Unk_JobArray* pArray = sub_0b83b70(m_gparams, 1, numJobs + 1);
    Unk_JobDesc bake;
    Unk_InitJobDesc(&bake, BakeFieldsJobEntryPoint, new Unk_BakeFieldsJob(m_gparams), pCounter);
    sub_0c6abd0(pArray, &bake, 1);

    Unk_JobDesc* descs = Unk_AllocaJobDescs(numJobs);
    uint64_t k = 0;
    for (uint64_t i = 0; i < m_numBlocks;) {
        Unk_SetupBlock* pList = m_pBlockList;
        PreupdateJob* pJob = new PreupdateJob(m_gparams, m_gparams->field_60, &pList[i], pList[i].m_count);
        Unk_JobDesc job;
        Unk_InitJobDesc(&job, PreupdateJobEntryPoint, pJob, pCounter);
        job.field_38 |= 0x20;
        descs[k++] = job;
        i += pList[i].m_count;
    }
    sub_0c6abd0(pArray, descs, k);
    Unk_JobDesc wait = sub_0b83ba0(m_gparams, 2, 1);
    sub_0c6abd0(pArray, &wait, 1);
    sub_0c6ab40(pArray);

    pArray = sub_0b83b70(m_gparams, 2, 2);
    Unk_JobDesc setup;
    Unk_InitJobDesc(&setup, SetupJobEntryPoint, new SetupJob(m_gparams, &m_gparams->m_pSetupParams[1]), pNextCounter);
    sub_0c6abd0(pArray, &setup, 1);
    Unk_JobDesc wait2 = sub_0b83ba0(m_gparams, 3, 2);
    sub_0c6abd0(pArray, &wait2, 1);
    sub_0c6ab40(pArray);
}

// @func 0x00c3ce40
void SetupJobEntryPoint(uint64_t arg)
{
    SetupJob* pJob = (SetupJob*)arg;
    uint32_t type = pJob->m_pParams->m_type;
    Unk_AllocContext context = { (type == 0 || type == 1) ? 0x31u : 0x34u };
    PushAllocator(&context, "", 0, "");
    pJob->Start();
    switch (pJob->m_type) {
    case 0:
        pJob->Prepare0();
        pJob->Run0();
        break;
    case 1:
        pJob->Prepare1();
        pJob->Run1();
        break;
    case 2:
        pJob->Prepare2();
        pJob->Run2();
        break;
    case 3:
        pJob->Prepare3();
        pJob->Run3();
        break;
    case 4:
        pJob->Prepare4();
        pJob->Run4();
        break;
    default:
        RECON_ASSERTF(false, NULL, PARTICLE_SETUP_FILE, "EntryPoint", 0x2dd, "Invalid SetupJobType '%d'!",
                      pJob->m_type);
        break;
    }
    pJob->Finish();
    PopAllocator();
}

// @func 0x00c3d0c0
void SetupJob::Prepare1()
{
    CreateBlockList(false);
}

// @func 0x00c3d0d0
// Kicks the copy-for-render job (counter 4) and the setup job of type 2 (counter 5,
// under allocator context 0x31), with their wait declarations.
void sub_0c3d0d0(GlobalParams* pGParams)
{
    Unk_JobHandle* pCounter4 = sub_0b83b40(pGParams, 4, 1);
    Unk_JobHandle* pCounter5 = sub_0b83b40(pGParams, 5, 1);
    Unk_JobArray* pArray4 = sub_0b83b70(pGParams, 4, 3);
    Unk_JobArray* pArray5 = sub_0b83b70(pGParams, 5, 3);
    Unk_JobDesc desc = sub_0b83ba0(pGParams, 5, 4);
    sub_0c6abd0(pArray4, &desc, 1);
    // The body of sub_0b83ba0 (pGParams, 14, 4), inlined.  [I]
    __builtin_memset(&desc, 0, sizeof(desc));
    desc.field_10[0] = pGParams->m_pJobTable->m_arrayArgs[14];
    desc.field_10[1] = (uint64_t)pCounter4;
    desc.field_10[3] = 0;
    desc.field_38 = 0;
    sub_0c6abd0(pArray4, &desc, 1);
    Unk_JobDesc waits[2];
    waits[0] = sub_0b83ba0(pGParams, 7, 5);
    waits[1] = sub_0b83ba0(pGParams, 6, 5);
    sub_0c6abd0(pArray5, waits, 2);
    Unk_InitJobDesc(&desc, CopyForRenderJobEntryPoint, new CopyForRenderJob(pGParams, pGParams->m_pCopyParams),
                    pCounter4);
    sub_0c6abd0(pArray4, &desc, 1);
    Unk_AllocContext context = { 0x31 };
    PushAllocator(&context, "", 0, "");
    Unk_InitJobDesc(&desc, SetupJobEntryPoint, new SetupJob(pGParams, &pGParams->m_pSetupParams[2]), pCounter5);
    desc.field_38 = 0x80;
    sub_0c6abd0(pArray5, &desc, 1);
    PopAllocator();
    sub_0c6ab40(pArray4);
    sub_0c6ab40(pArray5);
}

// @func 0x00c3d3d0
// Type 1: one update job per group (counter 3), then sub_0c3d0d0.
void SetupJob::Run1()
{
    uint64_t numGroups = GroupBlocks();
    Unk_JobHandle* pCounter = sub_0b83b40(m_gparams, 3, numGroups);
    Unk_JobArray* pArray = sub_0b83b70(m_gparams, 3, numGroups + 1);
    Unk_JobDesc desc = sub_0b83ba0(m_gparams, 4, 3);
    sub_0c6abd0(pArray, &desc, 1);

    Unk_JobDesc* descs = Unk_AllocaJobDescs(numGroups);
    uint64_t k = 0;
    for (uint64_t i = 0; i < m_numBlocks;) {
        Unk_SetupBlock* pList = m_pBlockList;
        UpdateJob* pJob = new UpdateJob(m_gparams, m_gparams->field_60, &pList[i], pList[i].m_count);
        Unk_JobDesc job;
        Unk_InitJobDesc(&job, UpdateJobEntryPoint, pJob, pCounter);
        job.field_38 |= 0x20;
        descs[k++] = job;
        i += pList[i].m_count;
    }
    sub_0c6abd0(pArray, descs, k);
    sub_0c3d0d0(m_gparams);
    sub_0c6ab40(pArray);
}

// @func 0x00c3d570
void SetupJob::Prepare2()
{
}

// @func 0x00c3d580
// Type 2: the draw-registration job (counter 7); with GlobalParams+0x11 set, also the
// setup job of type 3 (counter 8).
void SetupJob::Run2()
{
    bool withSetup = m_gparams->field_11;
    Unk_JobHandle* pCounter7 = sub_0b83b40(m_gparams, 7, 1);
    if (withSetup) {
        Unk_JobHandle* pCounter8 = sub_0b83b40(m_gparams, 8, 1);
        Unk_JobArray* pArray7 = sub_0b83b70(m_gparams, 7, 3);
        Unk_JobArray* pArray6 = sub_0b83b70(m_gparams, 6, 2);
        Unk_JobDesc waits[2];
        waits[0] = sub_0b83ba0(m_gparams, 12, 7);
        waits[1] = sub_0b83ba0(m_gparams, 6, 7);
        sub_0c6abd0(pArray7, waits, 2);
        Unk_JobDesc wait = sub_0b83ba0(m_gparams, 8, 8);
        sub_0c6abd0(pArray6, &wait, 1);
        Unk_JobDesc reg;
        Unk_InitJobDesc(&reg, DrawRegJobEntryPoint, new DrawRegJob(m_gparams, m_gparams->m_pRegParams), pCounter7);
        sub_0c6abd0(pArray7, &reg, 1);
        Unk_JobDesc setup;
        Unk_InitJobDesc(&setup, SetupJobEntryPoint, new SetupJob(m_gparams, &m_gparams->m_pSetupParams[3]),
                        pCounter8);
        sub_0c6abd0(pArray6, &setup, 1);
        sub_0c6ab40(pArray7);
        sub_0c6ab40(pArray6);
    } else {
        Unk_JobArray* pArray7 = sub_0b83b70(m_gparams, 7, 3);
        Unk_JobDesc waits[2];
        waits[0] = sub_0b83ba0(m_gparams, 13, 7);
        waits[1] = sub_0b83ba0(m_gparams, 13, 7);
        sub_0c6abd0(pArray7, waits, 2);
        Unk_JobDesc reg;
        Unk_InitJobDesc(&reg, DrawRegJobEntryPoint, new DrawRegJob(m_gparams, m_gparams->m_pRegParams), pCounter7);
        sub_0c6abd0(pArray7, &reg, 1);
        sub_0c6ab40(pArray7);
    }
}

// @func 0x00c3d910
void SetupJob::Prepare3()
{
    CreateBlockList(false);
}

// @func 0x00c3d920
// Type 3: one cull job per group and view (counter 9), the setup job of type 4
// (counter 10), the light-probe job (counter 6) and the draw-env job (counter 12).
void SetupJob::Run3()
{
    uint64_t numViews = Unk_NumViews(m_gparams);
    uint64_t numJobs = GroupBlocks() * numViews;
    Unk_JobHandle* pCounter9 = sub_0b83b40(m_gparams, 9, numJobs);
    Unk_JobHandle* pCounter10 = sub_0b83b40(m_gparams, 10, 1);
    Unk_JobHandle* pCounter12 = sub_0b83b40(m_gparams, 12, 1);
    Unk_JobHandle* pCounter6 = sub_0b83b40(m_gparams, 6, 1);
    Unk_JobArray* pArray8 = sub_0b83b70(m_gparams, 8, numJobs + 3);
    Unk_JobArray* pArray9 = sub_0b83b70(m_gparams, 9, 2);
    Unk_JobArray* pArray12 = sub_0b83b70(m_gparams, 12, 2);
    Unk_JobArray* pArray11 = sub_0b83b70(m_gparams, 11, 2);
    Unk_JobDesc waits[3];
    waits[0] = sub_0b83ba0(m_gparams, 12, 9);
    waits[1] = sub_0b83ba0(m_gparams, 9, 9);
    waits[2] = sub_0b83ba0(m_gparams, 11, 9);
    sub_0c6abd0(pArray8, waits, 3);
    Unk_JobDesc wait11 = sub_0b83ba0(m_gparams, 12, 6);
    sub_0c6abd0(pArray11, &wait11, 1);
    Unk_JobDesc wait9 = sub_0b83ba0(m_gparams, 10, 10);
    sub_0c6abd0(pArray9, &wait9, 1);
    Unk_JobDesc wait12 = sub_0b83ba0(m_gparams, 13, 12);
    sub_0c6abd0(pArray12, &wait12, 1);

    Unk_JobDesc* descs = Unk_AllocaJobDescs(numJobs);
    uint64_t k = 0;
    for (uint64_t i = 0; i < m_numBlocks; i += m_pBlockList[i].m_count) {
        Unk_SetupBlock* pEntry = &m_pBlockList[i];
        for (uint64_t v = 0; v < numViews; ++v) {
            CullJob* pJob = new CullJob(m_gparams, pEntry, pEntry->m_count, (uint32_t)v);
            Unk_JobDesc job;
            Unk_InitJobDesc(&job, CullJobEntryPoint, pJob, pCounter9);
            job.field_38 |= 0x20;
            descs[k + v] = job;
        }
        k += numViews;
    }
    sub_0c6abd0(pArray8, descs, k);

    Unk_JobDesc setup;
    Unk_InitJobDesc(&setup, SetupJobEntryPoint, new SetupJob(m_gparams, &m_gparams->m_pSetupParams[4]), pCounter10);
    sub_0c6abd0(pArray9, &setup, 1);
    Unk_JobDesc probes;
    Unk_InitJobDesc(&probes, LightProbesJobEntryPoint, new LightProbesJob(m_gparams, m_gparams->m_pProbeParams),
                    pCounter6);
    sub_0c6abd0(pArray11, &probes, 1);
    Unk_JobDesc env;
    Unk_InitJobDesc(&env, DrawEnvJobEntryPoint, new DrawEnvJob(m_gparams, m_gparams->m_pEnvParams), pCounter12);
    sub_0c6abd0(pArray12, &env, 1);
    sub_0c6ab40(pArray8);
    sub_0c6ab40(pArray9);
    sub_0c6ab40(pArray12);
    sub_0c6ab40(pArray11);
}

// @func 0x00c3dee0
void SetupJob::Prepare4()
{
}

// UNRESOLVED: input read 0x10 bytes before entry v (see GlobalParams).
static inline void* Unk_SortParams(const GlobalParams* pGParams, uint64_t v)
{
    void* pParams;
    __builtin_memcpy(&pParams, (const char*)&pGParams->m_entries[v] - 0x10, sizeof(pParams));
    return pParams;
}

// @func 0x00c3def0
// Type 4: one sort job per view (counter 11).
void SetupJob::Run4()
{
    uint64_t numViews = Unk_NumViews(m_gparams);
    Unk_JobHandle* pCounter = sub_0b83b40(m_gparams, 11, numViews);
    Unk_JobArray* pArray = sub_0b83b70(m_gparams, 10, numViews + 1);
    for (uint64_t v = 0; v < numViews; ++v) {
        // Q14: Read the view input as a constructor argument, after job allocation.
        Unk_SortJob* pJob = new Unk_SortJob(m_gparams, Unk_SortParams(m_gparams, v));
        Unk_JobDesc desc;
        Unk_InitJobDesc(&desc, SortJobEntryPoint, pJob, pCounter);
        sub_0c6abd0(pArray, &desc, 1);
    }
    Unk_JobDesc wait = sub_0b83ba0(m_gparams, 13, 11);
    sub_0c6abd0(pArray, &wait, 1);
    sub_0c6ab40(pArray);
}

// @func 0x00c3e020
// Ors the flags into the stats, counts one run and adds the run time (microseconds).
void SetupJob::Finish()
{
    float seconds = Unk_TicksToSeconds(__rdtsc() - m_startTicks);
    Unk_ParticleJobStats* pStats = m_gparams->m_pStats;
    Unk_SpinLockAcquire(&pStats->m_lock);
    pStats->field_20 |= m_flags;
    pStats->field_3c++;
    pStats->field_68 += seconds * 1000000.0f;
    Unk_SpinLockRelease(&pStats->m_lock);
}

// @func 0x00c3e160
// QuickSort from '.\corelib/util/bigsort.h' (assert 'jstack <= (I32)bufferSize',
// line 0x4f), the instance for Unk_SetupBlock; the same algorithm as the instance
// 0xc86420 in msg-mem.cpp (same code hash), written here for this element type.
void sub_0c3e160(Unk_SetupBlock* arr, uint32_t n, Unk_SetupBlockCompare cmp, int32_t* istack, uint32_t bufferSize)
{
    int32_t ir = (int32_t)n - 1;
    int32_t l = 0;
    int32_t jstack = 0;
    for (;;) {
        if (ir - l < 7) {
            for (int32_t j = l + 1; j <= ir; ++j) {
                const Unk_SetupBlock a = arr[j];
                int32_t i;
                for (i = j - 1; i >= 0; --i) {
                    if (cmp(&arr[i], &a) <= 0)
                        break;
                    arr[i + 1] = arr[i];
                }
                arr[i + 1] = a;
            }
            if (jstack == 0)
                break;
            ir = istack[jstack];
            l = istack[jstack - 1];
            jstack -= 2;
        } else {
            const int32_t k = (l + ir) >> 1;
            Unk_SetupBlock t = arr[k];
            arr[k] = arr[l + 1];
            arr[l + 1] = t;
            if (cmp(&arr[l], &arr[ir]) > 0) {
                t = arr[l]; arr[l] = arr[ir]; arr[ir] = t;
            }
            if (cmp(&arr[l + 1], &arr[ir]) > 0) {
                t = arr[l + 1]; arr[l + 1] = arr[ir]; arr[ir] = t;
            }
            if (cmp(&arr[l], &arr[l + 1]) > 0) {
                t = arr[l]; arr[l] = arr[l + 1]; arr[l + 1] = t;
            }
            int32_t i = l + 1;
            int32_t j = ir;
            const Unk_SetupBlock a = arr[l + 1];
            for (;;) {
                do
                    ++i;
                while (i <= j && cmp(&arr[i], &a) < 0);
                do
                    --j;
                while (j >= i && cmp(&arr[j], &a) > 0);
                if (j < i)
                    break;
                t = arr[i]; arr[i] = arr[j]; arr[j] = t;
            }
            arr[l + 1] = arr[j];
            arr[j] = a;
            jstack += 2;
            RECON_ASSERT(jstack <= (int32_t)bufferSize, "jstack <= (I32)bufferSize", ".\\corelib/util/bigsort.h",
                         "QuickSort", 0x4f);
            if (ir - i + 1 >= j - l) {
                istack[jstack] = ir;
                istack[jstack - 1] = i;
                ir = j - 1;
            } else {
                istack[jstack] = j - 1;
                istack[jstack - 1] = l;
                l = i;
            }
        }
    }
}

// Job-name registry node for SetupJobEntryPoint (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa0480;

// @func 0x00c3e560
// Static initialiser of the TU: registers SetupJobEntryPoint under its name.
void sub_0c3e560(void)
{
    sub_0002570(&g_1aa0480, "SetupJobEntryPoint", SetupJobEntryPoint);
}
