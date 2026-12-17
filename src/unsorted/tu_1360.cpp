// Reconstruction of TU 1360 (0xbaa840..0xbaba5a, 5 functions): the cube-map stitch job.
// Reconstruction by render-46; StitchCubemapJob by render-54.
//
// Path UNRESOLVED.  The TU has no path string.  Its neighbours are TU 1359 (no path) and TU 1361;
// ndlib/render/util/exr-image.cpp is TU 1362.  db/curated/tu_modules.csv gives ndlib/render/util
// (neighbour interpolation).  The file name stays tu_1360.cpp (src/unsorted/AGENTS.md).
//
// Names: StitchCubemapJob is the name the static initialiser registers for 0xbaaa20 [N 0xbaba40].
// The log text of sub_0bab820 calls it 'StitchCubemapDds()' [N]; that name is not used here.
//
// What the code does [V]: screen-shot-ctrl.cpp calls sub_0bab820(&g_1a7b960, entry) after the six
// faces of a cube-map probe were written as .raw files.  sub_0bab820 fills a 0x24c-byte job block
// (output .dds path, face directory, options from g_181a770) and runs StitchCubemapJob on it
// directly.
//
// StitchCubemapJob (0xbaaa20, 3572 bytes) was added by render-54: it copies and frees the job
// block, opens the output .dds and the six '%s/%s.raw' face files, writes a 0x80-byte DDS header,
// then per face reads 512x512 pixels, mirrors them in x and y, box-filters by 2^m_04 and
// optionally re-encodes half floats to 8-bit with a scale in alpha before writing the rows.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <math.h>        // powf
#include <x86intrin.h>   // __rdtsc

#include "unk/corelib-memory.h"   // Unk_AllocContext, operator new(size, ctx) = 0xc81190
#include "unk/startup.h"          // sub_0c84a70
#include "unk/ndlib-io.h"         // sub_0a4ea40
#include "unk/job.h"              // Unk_JobNameRecord, sub_0002570
#include "unk/render.h"           // ScreenShotAct, Unk_CubemapEntry, sub_0ba24e0, MsgSetThreadChannel
#include "unk/nd-tu-statics.h"

extern uint8_t g_181a770[];   // settings block (unk/level.h declares it as U8[])

// @func 0x00baa840 sym=_ZL11sub_0baa840PcmPKcz
// @func 0x00baa900 sym=_ZL11sub_0baa900PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0baa840, sub_0baa900)

// Job block, 0x24c bytes [V 0xbab820].  Roles of the flags [I].
struct Unk_T1360StitchJob
{
    bool    m_00;          // +0x000 g_181a770[0x1fe] or act->m_10
    bool    m_01;          // +0x001 g_181a770[0x1fd] or act->m_10
    int32_t m_04;          // +0x004 0 when act->m_10, else g_181a770 +0x204
    char    m_path[0x100]; // +0x008 output .dds path
    char    m_dir[0x100];  // +0x108 face directory (act->m_pSnapshotPathName)
    char    m_name[0x40];  // +0x208 cube-map name, or empty; size INFERRED (next field at +0x248)
    float   m_248;         // +0x248 4.0 when act->m_10, else g_181a770 +0x200
};

// Half-float helpers inlined into StitchCubemapJob [V 0xbab11b, 0xbab210].  Zero maps to zero;
// no denormal, infinity or NaN handling (original behaviour).
static inline float T1360_HalfToFloat(uint16_t h)
{
    if (h == 0)
        return 0.0f;
    uint32_t bits = (((uint32_t)h << 13) & 0x0fffe000u) + (((uint32_t)h << 16) & 0x80000000u) +
                    0x38000000u;
    float f;
    memcpy(&f, &bits, sizeof(f));
    return f;
}

static inline uint16_t T1360_FloatToHalf(float f)
{
    if (f == 0.0f)
        return 0;
    uint32_t bits;
    memcpy(&bits, &f, sizeof(bits));
    return (uint16_t)(((bits >> 16) & 0x8000u) | ((bits + 0x08000000u) >> 13));
}

// @func 0x00baaa20
// Job entry: the argument is the job block filled by sub_0bab820.  Writes job.m_path as a .dds
// with a 0x80-byte header and the six 512x512 faces '<m_dir>/<face name>.raw', each mirrored in x
// and y, box-filtered down by 2^m_04, and (m_00 && m_01) re-encoded from half floats to 8-bit
// with a shared scale in alpha.  Format roles from the DDS header values [I].
static void StitchCubemapJob(uint64_t arg)
{
    Unk_T1360StitchJob* pArg = (Unk_T1360StitchJob*)(uintptr_t)arg;
    Unk_T1360StitchJob job;
    memcpy(&job, pArg, sizeof(job));

    sub_0c7cfe0("", 0, "");
    Unk_AllocContext freeCtx = { 8 };
    sub_0c7e290(&freeCtx);
    delete pArg;

    const bool    bHalf    = job.m_01;                 // 8-byte RGBA16F pixels in the .raw files
    const int32_t mip      = job.m_04;
    const bool    bHalfOut = !job.m_00 && job.m_01;    // half floats written out (FourCC 0x71)

    // UNRESOLVED: a time-stamp counter read whose result is unused (an elided timer).
    (void)__rdtsc();

    int32_t fhOut;
    if (g_1524a70.field_28->sub_0a489b0(job.m_path, &fhOut, 0x241, 0) > 0) {
        MsgSetThreadChannel(6);
        sub_0c84a70("StitchCubemapJob - file '%s' can't be created\n", job.m_path);
        return;
    }

    int32_t fhFace[6];
    char    facePath[0x100];
    for (int32_t i = 0; i < 6; i++) {
        sprintf(facePath, "%s/%s.raw", job.m_dir, sub_0ba3cf0(i));
        if (g_1524a70.field_28->sub_0a489b0(facePath, &fhFace[i], 0, 0) > 0) {
            MsgSetThreadChannel(6);
            sub_0c84a70("StitchCubemapJob failed - couldn't open intermediate file '%s'\n", facePath);
            // Only the faces already open are closed; fhOut stays open (original behaviour).
            for (int32_t j = 0; j < i; j++)
                g_1524a70.field_28->sub_0a48ab0(fhFace[j]);
            return;
        }
    }

    // DDS header (0x80 bytes including the magic).
    const uint32_t size = 0x200u >> mip;
    uint32_t hdr[0x20];
    memset(hdr, 0, sizeof(hdr));
    hdr[0x00] = 0x20534444;                  // 'DDS '
    hdr[0x01] = 0x7c;
    hdr[0x02] = 0x1007;
    hdr[0x03] = size;
    hdr[0x04] = size;
    hdr[0x13] = 0x20;                        // +0x4c
    if (bHalfOut) {
        hdr[0x14] = 4;                       // +0x50
        hdr[0x15] = 0x71;                    // +0x54
    } else if (job.m_00) {
        hdr[0x14] = 0x41;
        hdr[0x16] = 0x20;                    // +0x58..+0x67 from rodata 0x1186fe0
        hdr[0x17] = 0x00ff0000;
        hdr[0x18] = 0x0000ff00;
        hdr[0x19] = 0x000000ff;
        hdr[0x1a] = 0xff000000;              // +0x68
    } else {
        hdr[0x14] = 0x40;
        hdr[0x16] = 0x20;                    // rodata 0x1186ff0
        hdr[0x17] = 0x000000ff;
        hdr[0x18] = 0x0000ff00;
        hdr[0x19] = 0x00ff0000;
    }
    hdr[0x1b] = 0x1008;                      // +0x6c
    hdr[0x1c] = 0xfe00;                      // +0x70
    g_1524a70.field_28->sub_0a48d30(fhOut, hdr, 0x80, 0);

    const uint32_t bpp       = (uint32_t)bHalf * 4 + 4;
    const uint64_t faceBytes = bpp << 18;   // 512 x 512 pixels
    Unk_AllocContext allocCtx = { 8 };
    uint8_t* pBuf = (uint8_t*)sub_0c812c0(faceBytes, &allocCtx, 0x80);
    if (pBuf == NULL) {
        g_1524a70.field_28->sub_0a48ab0(fhOut);
        MsgSetThreadChannel(6);
        sub_0c84a70("StitchCubemapJob - Failed to allocate temporary buffer\n");
        g_1524a70.field_28->sub_0a48ab0(fhFace[0]);
        g_1524a70.field_28->sub_0a48ab0(fhFace[1]);
        g_1524a70.field_28->sub_0a48ab0(fhFace[2]);
        g_1524a70.field_28->sub_0a48ab0(fhFace[3]);
        g_1524a70.field_28->sub_0a48ab0(fhFace[4]);
        g_1524a70.field_28->sub_0a48ab0(fhFace[5]);
        return;
    }

    const uint32_t outBpp      = (uint32_t)bHalfOut * 4 + 4;
    const uint32_t factor      = 1u << mip;
    const uint32_t pitch       = bpp << 9;           // bytes per 512-pixel row
    const uint64_t samples     = factor << mip;      // factor * factor
    const float    fSamples    = (float)samples;
    const uint64_t outRowBytes = outBpp * size;

    for (uint64_t face = 0; face < 6; face++) {
        g_1524a70.field_28->sub_0a48c00(fhFace[face], pBuf, faceBytes, NULL, 0, 0);

        // Mirror every row.
        for (uint32_t y = 0; y < 0x200; y++) {
            for (uint32_t x = 0; x < 0x100; x++) {
                const uint32_t a = y * pitch + x * bpp;
                const uint32_t b = y * pitch + (pitch - bpp) - x * bpp;
                for (uint32_t k = 0; k < bpp; k++) {
                    const uint8_t t = pBuf[b + k];
                    pBuf[b + k] = pBuf[a + k];
                    pBuf[a + k] = t;
                }
            }
        }
        // Mirror every column.
        for (uint32_t y = 0; y < 0x100; y++) {
            for (uint32_t x = 0; x < 0x200; x++) {
                const uint32_t a = y * pitch + x * bpp;
                const uint32_t b = bpp * 0x3fe00 - y * pitch + x * bpp;
                for (uint32_t k = 0; k < bpp; k++) {
                    const uint8_t t = pBuf[b + k];
                    pBuf[b + k] = pBuf[a + k];
                    pBuf[a + k] = t;
                }
            }
        }

        // Box filter down by 'factor' in place; the output keeps the 512-pixel row stride.
        if (mip > 0) {
            if (bHalf) {
                for (uint32_t y = 0; y < size; y++) {
                    for (uint32_t x = 0; x < size; x++) {
                        const uint8_t* pSrc = pBuf + (((x << mip) + ((y << mip) << 9)) << 3);
                        float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;
                        for (uint32_t j = 0; j < factor; j++) {
                            for (uint32_t k = 0; k < factor; k++) {
                                const uint32_t off = j * 0x1000 + k * 8;
                                r += T1360_HalfToFloat(*(const uint16_t*)(pSrc + off + 0));
                                g += T1360_HalfToFloat(*(const uint16_t*)(pSrc + off + 2));
                                b += T1360_HalfToFloat(*(const uint16_t*)(pSrc + off + 4));
                                a += T1360_HalfToFloat(*(const uint16_t*)(pSrc + off + 6));
                            }
                        }
                        const uint32_t dst = (x + (y << 9)) << 3;
                        *(uint16_t*)(pBuf + dst + 0) = T1360_FloatToHalf(r / fSamples);
                        *(uint16_t*)(pBuf + dst + 2) = T1360_FloatToHalf(g / fSamples);
                        *(uint16_t*)(pBuf + dst + 4) = T1360_FloatToHalf(b / fSamples);
                        *(uint16_t*)(pBuf + dst + 6) = T1360_FloatToHalf(a / fSamples);
                    }
                }
            } else {
                for (uint32_t y = 0; y < size; y++) {
                    for (uint32_t x = 0; x < size; x++) {
                        const uint8_t* pSrc = pBuf + (((x << mip) + ((y << mip) << 9)) << 2);
                        uint32_t s0 = 0, s1 = 0, s2 = 0, s3 = 0;
                        for (uint32_t j = 0; j < factor; j++) {
                            for (uint32_t k = 0; k < factor; k++) {
                                const uint32_t off = j * 0x800 + k * 4;
                                s0 += pSrc[off + 0];
                                s1 += pSrc[off + 1];
                                s2 += pSrc[off + 2];
                                s3 += pSrc[off + 3];
                            }
                        }
                        const uint32_t dst = (x + (y << 9)) << 2;
                        const uint32_t n   = (uint32_t)samples;
                        uint32_t q;
                        q = s0 / n; pBuf[dst + 0] = (uint8_t)(q < 0xff ? q : 0xff);
                        q = s1 / n; pBuf[dst + 1] = (uint8_t)(q < 0xff ? q : 0xff);
                        q = s2 / n; pBuf[dst + 2] = (uint8_t)(q < 0xff ? q : 0xff);
                        q = s3 / n; pBuf[dst + 3] = (uint8_t)(q < 0xff ? q : 0xff);
                    }
                }
            }
        }

        // Half floats to 8-bit BGR plus a shared scale in alpha, in place: the scale is the
        // largest channel over job.m_248, clamped to [1e-6, 1] and rounded up to 1/255 steps; all
        // four values get a 1/2.2 power.  The alpha channel of the source is dropped.
        if (job.m_01 && job.m_00) {
            const float scale = job.m_248;
            for (uint32_t y = 0; y < size; y++) {
                uint8_t* pRow = pBuf + pitch * y;
                for (uint32_t x = 0; x < size; x++) {
                    const uint8_t* pPix = pRow + x * bpp;
                    const float r = T1360_HalfToFloat(*(const uint16_t*)(pPix + 0)) / scale;
                    const float g = T1360_HalfToFloat(*(const uint16_t*)(pPix + 2)) / scale;
                    const float b = T1360_HalfToFloat(*(const uint16_t*)(pPix + 4)) / scale;
                    float m = g > b ? g : b;
                    m = r > m ? r : m;
                    m = 1e-6f > m ? 1e-6f : m;
                    m = 1.0f < m ? 1.0f : m;
                    m = __builtin_ceilf(m * 255.0f) / 255.0f;
                    const float pr = powf(r / m, 1.0f / 2.2f);
                    const float pg = powf(g / m, 1.0f / 2.2f);
                    const float pb = powf(b / m, 1.0f / 2.2f);
                    const float pm = powf(m, 1.0f / 2.2f);
                    float v;
                    v = pm * 255.0f; v = 0.0f > v ? 0.0f : v; v = 255.0f < v ? 255.0f : v;
                    const uint32_t im = (uint32_t)v;
                    v = 255.0f * pr; v = 0.0f > v ? 0.0f : v; v = 255.0f < v ? 255.0f : v;
                    const uint32_t ir = (uint32_t)v;
                    v = 255.0f * pg; v = 0.0f > v ? 0.0f : v; v = 255.0f < v ? 255.0f : v;
                    const uint32_t ig = (uint32_t)v;
                    v = 255.0f * pb; v = 0.0f > v ? 0.0f : v; v = 255.0f < v ? 255.0f : v;
                    const uint32_t ib = (uint32_t)v;
                    *(uint32_t*)(pRow + x * 4) = (im << 24) | (ir << 16) | (ig << 8) | ib;
                }
            }
        }

        // Rows of 'size' pixels, at the 512-pixel stride.
        uint32_t off = 0;
        for (uint64_t y = 0; y < size; y++) {
            g_1524a70.field_28->sub_0a48d30(fhOut, pBuf + off, outRowBytes, 0);
            off += pitch;
        }
    }

    g_1524a70.field_28->sub_0a48ab0(fhOut);
    g_1524a70.field_28->sub_0a48ab0(fhFace[0]);
    g_1524a70.field_28->sub_0a48ab0(fhFace[1]);
    g_1524a70.field_28->sub_0a48ab0(fhFace[2]);
    g_1524a70.field_28->sub_0a48ab0(fhFace[3]);
    g_1524a70.field_28->sub_0a48ab0(fhFace[4]);
    g_1524a70.field_28->sub_0a48ab0(fhFace[5]);

    sub_0c7cfe0("", 0, "");
    Unk_AllocContext freeCtx2 = { 8 };
    sub_0c7e290(&freeCtx2);
    sub_0c81070(pBuf);
}

// @func 0x00bab820
void sub_0bab820(ScreenShotAct* pAct, const Unk_CubemapEntry* pEntry)
{
    Unk_AllocContext ctx = { 8 };
    Unk_T1360StitchJob* pJob = (Unk_T1360StitchJob*)operator new(0x24c, &ctx);

    bool b00 = true;
    if (g_181a770[0x1fe] == 0)
        b00 = pAct->m_10;
    pJob->m_00 = b00;
    pJob->m_01 = (g_181a770[0x1fd] | (uint8_t)pAct->m_10) != 0;
    pJob->m_04 = pAct->m_10 ? 0 : *(const int32_t*)(g_181a770 + 0x204);
    pJob->m_248 = pAct->m_10 ? 4.0f : *(const float*)(g_181a770 + 0x200);
    strcpy(pJob->m_dir, pAct->m_pSnapshotPathName);

    char dir[0x100];
    if (g_181a770[0x208] != 0) {
        // Output next to the source named by the entry: the char* at +0xc0 of the object at
        // entry +0x10 (UNRESOLVED; unk/render.h types that field as Unk_Vec4f*), from its first
        // '/' (or '\\'), under the host drive.
        strcpy(pJob->m_name, pAct->m_68);
        const char* pSrc = *(const char* const*)((const uint8_t*)pEntry->m_pos + 0xc0);
        const char* pTail = strchr(pSrc, '/');
        if (pTail == NULL) {
            pTail = strchr(pSrc, '\\');
            if (pTail == NULL)
                pTail = pSrc;
        }
        snprintf(pJob->m_path, 0x100, "%s%s", "/host/Z:", pTail);
        strncpy(dir, pJob->m_path, 0x100);
        char* pSlash = strrchr(dir, '/');
        if (pSlash == NULL)
            pSlash = strrchr(dir, '\\');
        if (pSlash != NULL)
            *pSlash = 0;
        if (sub_0a4ea40(dir) > 0)
            goto fail;
    } else {
        sprintf(dir, "%s/cubemap", sub_0ba24e0());
        if (sub_0a4ea40(dir) > 0)
            goto fail;
        sprintf(pJob->m_path, "%s/%s.dds", dir, pAct->m_68);
        strcpy(pJob->m_dir, pAct->m_pSnapshotPathName);
        pJob->m_name[0] = 0;
    }
    StitchCubemapJob((uint64_t)(uintptr_t)pJob);
    return;

fail:
    // The job block is not freed on this path (original behaviour).
    MsgSetThreadChannel(6);
    sub_0c84a70("StitchCubemapDds() - Failed to create folder %s\n", dir);
}

// Job-name registry node for StitchCubemapJob (0x18 bytes of .bss).
Unk_JobNameRecord g_1a7c0e0;

namespace {
struct T1360_StaticInit
{
    T1360_StaticInit() { sub_0002570(&g_1a7c0e0, "StitchCubemapJob", StitchCubemapJob); }
};
T1360_StaticInit s_staticInit;
}   // namespace

// @func 0x00baba40 sym=_GLOBAL__sub_I_tu_1360.cpp
// Static initialiser: registers StitchCubemapJob under its name (above).
