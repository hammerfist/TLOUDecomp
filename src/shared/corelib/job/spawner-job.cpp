// spawner-job.cpp
//
// TU 1479, 2 functions, 0x00c687f0 .. 0x00c689e9.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/spawner-job.cpp
//
// A job that submits a large list of job declarations in batches of
// m_jobsPerBatch, throttled on a private counter, then signals the counters
// the declarations originally carried.
//
// Reconstructed by recon-c from the disassembly.
#include "job-system.h"

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/corelib/job/spawner-job.cpp";

// @func 0x00c687f0
// Name: assert function-name string 'SpawnerJob' (also the name it registers
// under, see sub_0c689d0).  Job entry point; `arg` is the data block.
//
// Every declaration's counter (+0x10) is saved and replaced by a private
// counter created with value = count.  Batch k is committed once the private
// counter is <= (initial value + batch - jobs already submitted), i.e. at most
// about one batch is outstanding.  After all jobs finished, the private counter
// is freed and every saved counter is decremented once per declaration.
// UNRESOLVED: the empty strings passed as file/function to the counter.
void SpawnerJob(uint64_t arg)
{
    Unk_SpawnerJobData* const pData = (Unk_SpawnerJobData*)arg;
    RECON_ASSERT((pData->m_jobsPerBatch & 1) == 0, "(pData->m_jobsPerBatch & 1) == 0",
                 s_file, "SpawnerJob", 0xe);

    Unk_JobHandle* const pCounter = sub_0c6a5e0("", 0, "", (I64)pData->field_08);

    // Stack array: alloca of count * 8 plus 8 bytes, start aligned up to 8 [V 0xc68860..0xc6888e].
    Unk_JobHandle** const savedCounters = (Unk_JobHandle**)
        (((uintptr_t)__builtin_alloca(pData->field_08 * sizeof(Unk_JobHandle*) + 8) + 7) & ~(uintptr_t)7);
    I64 numSaved = 0;

    // The counter value is shared with other workers (decremented atomically below); the read
    // is not sunk past the loop guard [V 0xc68872].
    // Q14: relaxed atomic load; only the codegen shows the read is atomic (value semantics unchanged).
    I64 threshold = (I64)__atomic_load_n(&pCounter->field_20, __ATOMIC_RELAXED) + (I64)pData->m_jobsPerBatch;
    U64 done = 0;
    while (done < pData->field_08)
    {
        const U64 left = pData->field_08 - done;
        const I64 n = (I64)((left > pData->m_jobsPerBatch) ? pData->m_jobsPerBatch : left);

        for (I64 j = 0; j < n; ++j)
        {
            Unk_JobDesc* const pDecl = &pData->field_00[done + j];
            savedCounters[numSaved++] = (Unk_JobHandle*)pDecl->field_10[0];
            pDecl->field_10[0] = (uint64_t)pCounter;
        }

        Unk_JobArray* const pArray = sub_0c6aa30((U64)n, 3, 0x3f);
        sub_0c6abd0(pArray, &pData->field_00[done], (U64)n);
        sub_0c6b160(pCounter, threshold, 1);
        done += (U64)n;
        sub_0c6ab40(pArray);

        threshold -= n;
    }

    sub_0c6b090(pCounter, 0, 0);

    for (I64 k = 0; k < numSaved; ++k)
    {
        Unk_JobHandle* const pSaved = savedCounters[k];
        if (pSaved != NULL)
        {
            const I64 value = (I64)__atomic_fetch_add(&pSaved->field_20, (U64)-1, __ATOMIC_SEQ_CST) - 1;
            sub_0c6a820(pSaved, value);
        }
    }
}

// Job-name registry node for SpawnerJob (0x18 bytes of .bss).
Unk_JobNameRecord g_1aa4740;

// @func 0x00c689d0
// Static initialiser of the TU: registers SpawnerJob under its name.
void sub_0c689d0(void)
{
    sub_0002570(&g_1aa4740, "SpawnerJob", SpawnerJob);
}
