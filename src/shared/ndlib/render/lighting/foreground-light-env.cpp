// shared/src/ndlib/render/lighting/foreground-light-env.cpp (TU 1439, 0xc23690..0xc2607a,
// 7 functions; 6 reconstructed here).  Reconstruction by o55-rnd-3.  Path from the assert /
// job-registration file string (unique-cpp-path-string).
//
// Foreground light environments: a 9x9 symmetric matrix built from nine coefficients
// (sub_0c23870; the constants 0.2820948 = 1/(2 sqrt(pi)), 0.2185097, 0.1261566, ... are
// order-2 spherical-harmonic product coefficients [I]), the per-record update
// (sub_0c23c80, not reconstructed) driven either inline or by jobs of eight records
// (CreateLightEnvUpdateJob), and the static initialiser that registers the job name.
//
// Not reconstructed in this batch (claim released): sub_0c23c80 (8268 bytes).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"
#include "unk/render.h"
#include "unk/job.h"
#include "unk/startup.h"
#include "unk/corelib-memory.h"
#include "unk/level.h"      // g_181a770

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/lighting/foreground-light-env.cpp";

// @func 0x00c23690 sym=_ZL11sub_0c23690PcmPKcz
// @func 0x00c23750 sym=_ZL11sub_0c23750PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c23690, sub_0c23750)

// @func 0x00c23870
// Fills the upper triangle of a 9x9 matrix (row-major, 81 floats) from the nine input
// coefficients, then mirrors it into the lower triangle.  Constants from .rodata
// 0x119095c..0x1190988; 0x1190974 (0x3e388c93) and 0x1190988 (0x3e388c94) differ in the last bit.
void sub_0c23870(const float* s, float (*m)[9])
{
    m[0][0] = 0.282094806f * s[0];
    m[0][1] = 0.282094806f * s[1];
    m[0][2] = 0.282094806f * s[2];
    m[0][3] = 0.282094806f * s[3];
    m[0][4] = 0.282094806f * s[4];
    m[0][5] = 0.282094806f * s[5];
    m[0][6] = 0.282094806f * s[6];
    m[0][7] = 0.282094806f * s[7];
    m[0][8] = 0.282094806f * s[8];

    m[1][1] = 0.282094806f * s[0] - 0.126156628f * s[6] - 0.218509689f * s[8];
    m[1][2] = 0.218509689f * s[5];
    m[1][3] = 0.218509689f * s[4];
    m[1][4] = 0.218509689f * s[3];
    m[1][5] = 0.218509689f * s[2];
    m[1][6] = -0.126156628f * s[1];
    m[1][7] = 0.0f;
    m[1][8] = s[1] * -0.218509689f;

    m[2][2] = 0.282094806f * s[0] + 0.252313256f * s[6];
    m[2][3] = 0.218509689f * s[7];
    m[2][4] = 0.0f;
    m[2][5] = 0.218509689f * s[1];
    m[2][6] = 0.252313256f * s[2];
    m[2][7] = 0.218509689f * s[3];
    m[2][8] = 0.0f;

    m[3][3] = 0.282094806f * s[0] - 0.126156628f * s[6] + 0.218509689f * s[8];
    m[3][4] = 0.218509689f * s[1];
    m[3][5] = 0.0f;
    m[3][6] = -0.126156628f * s[3];
    m[3][7] = 0.218509689f * s[2];
    m[3][8] = 0.218509689f * s[3];

    m[4][4] = 0.282094806f * s[0] - 0.180223748f * s[6];
    m[4][5] = 0.156078354f * s[7];
    m[4][6] = -0.180223748f * s[4];
    m[4][7] = 0.156078354f * s[5];
    m[4][8] = 0.0f;

    m[5][5] = 0.282094806f * s[0] + 0.090111874f * s[6] - 0.156078354f * s[8];
    m[5][6] = 0.090111874f * s[5];
    m[5][7] = 0.156078354f * s[4];
    m[5][8] = s[5] * -0.156078354f;

    m[6][6] = 0.282094806f * s[0] + s[6] * 0.180223763f;
    m[6][7] = 0.090111874f * s[7];
    m[6][8] = -0.180223748f * s[8];

    m[7][7] = 0.282094806f * s[0] + 0.090111874f * s[6] + 0.156078354f * s[8];
    m[7][8] = 0.156078354f * s[7];

    m[8][8] = 0.282094806f * s[0] - 0.180223748f * s[6];

    for (uint32_t i = 1; i < 9; i++)
        for (uint32_t j = 0; j < i; j++)
            m[i][j] = m[j][i];
}

// Probe sample for one record: when its flag bit 26 is set and it has a light-env state,
// sub_0c26ea0 returns a count and a weight; otherwise both stay 0.
static inline void SampleForegroundLightEnv(Unk_LightEnvRec* pRec, Unk_ForegroundLightEnvParams* pParams,
                                            uint32_t* pN, float* pF)
{
    if ((pRec->m_38 & 0x4000000) && pRec->m_18)
        sub_0c26ea0((uint8_t*)pRec->m_18 + 0x40, pParams->m_18, pParams->m_20, &pParams->m_28[pRec->m_28],
                    pRec->m_2c, pRec->m_00, pParams->m_70, 0, pN, pF);
}

// @func 0x00c25cd0
// Job entry: records [m_10, m_14) of the parameter block.
void CreateLightEnvUpdateJob(uint64_t arg)
{
    Unk_ForegroundLightEnvJob*    pJob    = (Unk_ForegroundLightEnvJob*)arg;
    Unk_ForegroundLightEnvParams* pParams = pJob->m_00;
    for (uint32_t i = pJob->m_10; i < pJob->m_14; i++) {
        Unk_LightEnvRec* pRec = &pParams->m_10[i];
        uint32_t n = 0;
        float    f = 0.0f;
        SampleForegroundLightEnv(pRec, pParams, &n, &f);
        sub_0c23c80(pRec, pParams, pJob->m_08, n, f);
    }
}

// @func 0x00c25dc0
// Seeds the light blend with three fixed lights when m_08[0x61] is set and m_00[0x28] is 0,
// then updates `count` records: as jobs of eight records each when g_181a770[0x31] is set
// (allocation context 0x34, never freed here), otherwise inline.
void CreateForegroundLightEnvsList(uint32_t count, Unk_ForegroundLightEnvParams* pParams)
{
    Unk_LightBlend blend;
    blend.m_count = 0;

    if (pParams->m_08[0x61] != 0 && *(const uint32_t*)(pParams->m_00 + 0x28) == 0) {
        Unk_Vec4f light[2];
        light[0] = (Unk_Vec4f){{1.0f, 1.0f, 1.0f, 0.6f}};          // .rodata 0x1190b30
        light[1] = (Unk_Vec4f){{0.246f, -0.781f, 0.57f, 0.0f}};    // .rodata 0x1190b40
        sub_0c26260(light, &blend);
        light[1] = (Unk_Vec4f){{-0.246f, 0.781f, 0.57f, 0.0f}};    // .rodata 0x1190b50
        sub_0c26260(light, &blend);
        light[1] = (Unk_Vec4f){{0.246f, 0.781f, -0.57f, 0.0f}};    // .rodata 0x1190b60
        sub_0c26260(light, &blend);
    }

    if (g_181a770[0x31] != 0) {
        Unk_AllocContext ctx;
        ctx.field_00 = 0x34;
        Unk_ForegroundLightEnvJob* pJobs = new (&ctx) Unk_ForegroundLightEnvJob[(count + 7) / 8];

        uint32_t numJobs = 0;
        if (count != 0) {
            uint32_t start = 0;
            do {
                Unk_ForegroundLightEnvJob* pJob = &pJobs[numJobs];
                pJob->m_00 = pParams;
                pJob->m_08 = &blend;
                pJob->m_10 = start;
                start += 8;
                pJob->m_14 = start < count ? start : count;

                Unk_JobDesc desc;
                desc.field_00 = CreateLightEnvUpdateJob;
                desc.field_08 = (uint64_t)pJob;
                desc.field_10[0] = 0;
                desc.field_10[1] = 0;
                desc.field_10[2] = 0;
                desc.field_10[3] = 0;
                desc.field_10[4] = 0;
                desc.field_38 = 0;
                sub_0c6ad30(&desc, 1, &pJob->m_18, kFile, 0x232, "CreateForegroundLightEnvsList", 4, 0x3f);
                numJobs++;
            } while (start < count);

            for (uint32_t i = 0; i < numJobs; i++)
                sub_0c6b090(pJobs[i].m_18, 0, 0);
        }
    } else {
        for (uint32_t i = 0; i < count; i++) {
            Unk_LightEnvRec* pRec = &pParams->m_10[i];
            uint32_t n = 0;
            float    f = 0.0f;
            SampleForegroundLightEnv(pRec, pParams, &n, &f);
            sub_0c23c80(pRec, pParams, &blend, n, f);
        }
    }
}

// Job-name record of CreateLightEnvUpdateJob (.bss 0x1aa0148).
static Unk_JobNameRecord g_1aa0148;

// @func 0x00c26060
// Static initialiser: register the job entry point by name.
void sub_0c26060(void)
{
    sub_0002570(&g_1aa0148, "CreateLightEnvUpdateJob", CreateLightEnvUpdateJob);
}
