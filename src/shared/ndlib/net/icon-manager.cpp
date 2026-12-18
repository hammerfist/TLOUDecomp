// icon-manager.cpp
//
// TU 1023 (0x992470..0x99566c, 23 functions).  Reconstruction by o55-ndnet-6.
// Original path (assert file string of Init, 0x992b50):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/icon-manager.cpp
//
// Icon texture cache (Unk_IconManager, the global g_16e6300; layout in unk/sce-net.h).
// Five fixed arrays of Unk_Icon (0x1c8 bytes each).  A request looks the name up by string
// id; a hit returns the icon's texture once loaded, a miss takes a free (or the least
// recently requested) slot and starts one loader thread, at most one at a time
// (m_request.m_done).  Loaders: http PNG (0x993270) and JPEG (0x994870) through the file
// cache of TU 1021, JPEG icons resampled to the slot size (0x993700), and DDS files
// '%s/vtex1/%s.dds' (0x9944e0).  Failed http/JPEG loads are retried after 1500 ticks
// (5 s at 300 ticks per second).  Thread names 'Load http png', 'Load http jpg',
// 'Load Icon', 'Load vTex' are image text.
//
// Nothing in this TU names the class; Unk_Icon::Init is named by its assert.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERT
#include "unk/startup.h"         // g_1524a70, g_1b76778, g_153d958, PushAllocator, sub_0c812c0, sub_0c84610
#include "unk/corelib-memory.h"  // FreeThreadAllocStack, sub_0c81070, sub_0c811e0
#include "unk/memory.h"          // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/msg.h"             // sub_0c84640
#include "unk/process.h"         // Unk_1524a70_18 (frame clock), StringToStringId
#include "unk/render.h"          // Unk_TextureMap, sub_0afa960
#include "unk/sce-image-dec.h"   // scePngDec*, sceJpegDec*
#include "unk/sce-net.h"         // Unk_Icon, Unk_IconManager, sub_098e7b0, g_16e5ee8
#include "../../corelib/system/platform/thread-ps4.h"   // CreateThread, sub_0c823c0, sub_0c823f0

#include <stdint.h>
#include <string.h>
#include <stdio.h>

static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/net/icon-manager.cpp";

// ---------------------------------------------------------------------------
// File-local helpers (inline; no code of their own in the image)
// ---------------------------------------------------------------------------

enum {
    kIconNone    = 0,   // [I]
    kIconFailed  = 1,   // [I] retried after kRetryTicks
    kIconLoading = 2,   // [I]
    kIconLoaded  = 3,   // [I]
    kRetryTicks  = 1500
};

// Value stored in Unk_Icon::m_loadTime before a load completes (0x60ad78ec).
static const float kNotLoaded = 1e20f;

// Current frame of the clock read through g_1524a70.field_18 (+0x130).
static inline int32_t Unk_Now()
{
    return g_1524a70.field_18->field_120.m_frame;
}

// Seconds since g_1b76778 (TSC at start-up).
static inline float Unk_SecondsSinceStart()
{
    uint64_t start = g_1b76778;
    uint64_t ticks = __builtin_ia32_rdtsc() - start;
    uint64_t freq = g_153d958;
    uint64_t secs = ticks / freq;
    return (float)secs + (float)(ticks - secs * freq) / (float)freq;
}

// Allocation on memory context 0x14, 128-byte aligned.
static inline void* Unk_IconAlloc(uint64_t size)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0x14;
    return sub_0c812c0(size, &ctx, 0x80);
}

// Slot search shared by the request functions: the entry whose id matches (returned), the
// first empty entry (*ppFree) and the least recently requested entry that is not loading
// (*ppOldest).  An entry with id 0 also matches an id of 0.
static inline Unk_Icon* Unk_FindIcon(Unk_Icon* pIcons, uint32_t count, uint32_t id,
                                     Unk_Icon** ppFree, Unk_Icon** ppOldest)
{
    Unk_Icon* pFree = NULL;
    Unk_Icon* pOldest = NULL;
    int32_t oldest = 0;
    Unk_Icon* pFound = NULL;
    for (uint32_t i = 0; i < count; ++i) {
        Unk_Icon* p = &pIcons[i];
        if (!pFree && p->m_nameId == 0)
            pFree = p;
        if (p->m_nameId != 0 && (!pOldest || p->m_time < oldest) && p->m_state != kIconLoading) {
            oldest = p->m_time;
            pOldest = p;
        }
        if (p->m_nameId == id) {
            pFound = p;
            break;
        }
    }
    *ppFree = pFree;
    *ppOldest = pOldest;
    return pFound;
}

// Claims pIcon for `name` (0x178 bytes are copied whatever the string length) and makes it
// the request in flight.
static inline void Unk_BeginLoad(Unk_IconManager* pMgr, Unk_Icon* pIcon, const char* name,
                                 int32_t now)
{
    pIcon->m_time = now;
    pIcon->m_loadTime = kNotLoaded;
    memcpy(pIcon->m_name, name, 0x178);
    pIcon->m_nameId = StringToStringId(pIcon->m_name, false);
    pIcon->m_state = kIconLoading;
    pMgr->m_request.m_pIcon = pIcon;
    pMgr->m_request.m_done = false;
}

// Starts a loader thread (stack 0x10000, priority 0x2bb, all CPUs) on m_request.
static inline void Unk_StartLoader(Unk_IconManager* pMgr, Unk_ThreadEntry entry, const char* name)
{
    Unk_ThreadAttr attr;
    attr.field_00 = 0x10000;
    attr.field_08 = 0x2bb;
    attr.m_cpuAffinity = 0xffffffff;
    attr.field_10 = 0;
    strcpy(attr.field_14, name);
    CreateThread(&attr, entry, &pMgr->m_request);
}

// Common end of every loader thread.
static inline void* Unk_EndLoader(Unk_IconLoadRequest* pRequest, Unk_Icon* pIcon)
{
    if (pIcon->m_state == kIconLoading) {
        pIcon->m_state = kIconLoaded;
        pIcon->m_loadTime = Unk_SecondsSinceStart();
    }
    pRequest->m_done = true;
    PopAllocator();
    FreeThreadAllocStack();
    sub_0c823c0(NULL);
    return NULL;
}

// Swaps the rows of a width x height RGBA8 image top to bottom.
static inline void Unk_FlipRows(uint32_t* pPixels, uint32_t width, uint32_t height)
{
    uint32_t* pRow = (uint32_t*)Unk_IconAlloc(width * 4);
    for (uint32_t y = 0; y < height / 2; ++y) {
        uint32_t* pTop = pPixels + y * width;
        uint32_t* pBottom = pPixels + (height - 1 - y) * width;
        memcpy(pRow, pTop, width * 4);
        memcpy(pTop, pBottom, width * 4);
        memcpy(pBottom, pRow, width * 4);
    }
    if (pRow)
        sub_0c81070(pRow);
}

// Reverses the byte order of every pixel (movbe).
static inline void Unk_SwapPixels(uint32_t* pPixels, uint32_t width, uint32_t height)
{
    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            uint32_t i = y * width + x;
            pPixels[i] = __builtin_bswap32(pPixels[i]);
        }
    }
}

// @func 0x00992470 sym=_ZL11sub_0992470PcmPKcz
// @func 0x00992530 sym=_ZL11sub_0992530PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0992470, sub_0992530)

// @func 0x00992650
// Init, called by GameInitInternal.  The three sized arrays are set up unless the byte
// +0x2e7d of the game interface is set; the DDS array is cleared; the four locks are reset.
void Unk_IconManager::sub_0992650()
{
    if (!((const uint8_t*)g_1524a70.field_00)[0x2e7d]) {
        for (uint32_t i = 0; i < 12; ++i)
            field_0000[i].Init(50, 50, 4, 0x1e);
        for (uint32_t i = 0; i < 12; ++i)
            field_1560[i].Init(50, 50, 4, 0x1c);
        for (uint32_t i = 0; i < 2; ++i)
            field_2ac0[i].Init(116, 116, 4, 0x1c);
    }
    memset(field_2e50, 0, sizeof(field_2e50));
    field_8af0 = false;
    __sync_lock_test_and_set(&field_8b00.m_word, (int64_t)0);
    __sync_lock_test_and_set(&field_8b20.m_word, (int64_t)0);
    __sync_lock_test_and_set(&field_8b40.m_word, (int64_t)0);
    __sync_lock_test_and_set(&field_8b60.m_word, (int64_t)0);
    m_request.m_pIcon = NULL;
    m_request.m_done = true;
}

// @func 0x00992b50
void Unk_Icon::Init(uint32_t width, uint32_t height, uint32_t depth, uint32_t format)
{
    RECON_ASSERT(depth == 2 || depth == 4, "depth == 2 || depth == 4", s_file, "Init", 0x98);
    m_width = width;
    m_height = height;
    m_depth = depth;
    m_state = kIconNone;
    m_name[0] = 0;
    m_nameId = 0;
    m_loadTime = kNotLoaded;
    m_format = format;
}

// @func 0x00992c00
// Releases the loaded DDS textures and clears the DDS array.
void Unk_IconManager::sub_0992c00()
{
    for (uint32_t i = 0; i < 36; ++i) {
        if (field_2e50[i].m_tex.m_valid)
            sub_0afa960(&field_2e50[i].m_tex, 1);
    }
    memset(field_2e50, 0, sizeof(field_2e50));
}

// @func 0x00992c60
// Clears the name of every failed http icon.
void Unk_IconManager::sub_0992c60()
{
    for (uint32_t i = 0; i < 16; ++i) {
        if (field_6e70[i].m_state == kIconFailed)
            field_6e70[i].m_name[0] = 0;
    }
}

// @func 0x00992da0
// Box-filters the RGBA8 image pSrc (srcWidth pixels per row) into a new m_width x m_height
// buffer and recreates the texture from it.  Each output pixel averages the samples taken
// every step/4 over a step x step cell, step = srcWidth / (n + 1); packed R<<24|G<<16|B<<8|A.
// A cell without samples divides by zero (original behaviour, kept).
void Unk_Icon::sub_0992da0(const uint8_t* pSrc, uint32_t srcWidth, uint32_t n)
{
    const uint32_t width = m_width;
    const uint32_t height = m_height;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x14;
    uint8_t* pBuf = (uint8_t*)sub_0c811e0(width * 4 * height, &ctx);

    const float step = (float)srcWidth / (float)(n + 1);
    const float subStep = step * 0.25f;
    float y1 = 0.0f;
    for (uint32_t y = 0; y < height; ++y) {
        const float y0 = y1;
        y1 = step + y0;
        uint8_t* pDst = pBuf + m_depth * y * m_width;
        float x1 = 0.0f;
        for (uint32_t x = 0; x < width; ++x) {
            const float x0 = x1;
            x1 = step + x0;
            int32_t count = 0, r = 0, g = 0, b = 0, a = 0;
            for (float sy = y0; sy < y1; sy += subStep) {
                for (float sx = x0; sx < x1; sx += subStep) {
                    uint32_t i = ((int32_t)sx + (int32_t)sy * srcWidth) * 4;
                    r += pSrc[i];
                    g += pSrc[i + 1];
                    b += pSrc[i + 2];
                    a += pSrc[i + 3];
                    ++count;
                }
            }
            *(uint32_t*)pDst = (r / count) << 24 | (g / count) << 16 | (b / count) << 8 | (a / count);
            pDst += m_depth;
        }
    }

    sub_0afa960(&m_tex, 1);
    m_tex.CreateFromRGBA8(m_width, m_height, 1, m_format, pBuf);
    if (pBuf)
        sub_0c81070(pBuf);
}

// @func 0x00993000
// Same filter as sub_0992da0, packed A<<24|R<<16|G<<8|B, and without releasing the texture
// first.  No callers in the image.
void Unk_Icon::sub_0993000(const uint8_t* pSrc, uint32_t srcWidth, uint32_t n)
{
    const uint32_t width = m_width;
    const uint32_t height = m_height;
    Unk_AllocContext ctx;
    ctx.field_00 = 0x14;
    uint8_t* pBuf = (uint8_t*)sub_0c811e0(width * 4 * height, &ctx);

    const float step = (float)srcWidth / (float)(n + 1);
    const float subStep = step * 0.25f;
    float y1 = 0.0f;
    for (uint32_t y = 0; y < height; ++y) {
        const float y0 = y1;
        y1 = step + y0;
        uint8_t* pDst = pBuf + m_depth * y * m_width;
        float x1 = 0.0f;
        for (uint32_t x = 0; x < width; ++x) {
            const float x0 = x1;
            x1 = step + x0;
            int32_t count = 0, r = 0, g = 0, b = 0, a = 0;
            for (float sy = y0; sy < y1; sy += subStep) {
                for (float sx = x0; sx < x1; sx += subStep) {
                    uint32_t i = ((int32_t)sx + (int32_t)sy * srcWidth) * 4;
                    r += pSrc[i];
                    g += pSrc[i + 1];
                    b += pSrc[i + 2];
                    a += pSrc[i + 3];
                    ++count;
                }
            }
            *(uint32_t*)pDst = (a / count) << 24 | (r / count) << 16 | (g / count) << 8 | (b / count);
            pDst += m_depth;
        }
    }

    m_tex.CreateFromRGBA8(m_width, m_height, 1, m_format, pBuf);
    if (pBuf)
        sub_0c81070(pBuf);
}

// @func 0x00993270
// Loader thread 'Load http png': fetches m_name through the file cache (128 KB at most),
// decodes it, flips and byte-swaps the pixels, sizes the icon to the image and filters it
// into the texture.
static void* sub_0993270(void* arg)
{
    Unk_IconLoadRequest* pRequest = (Unk_IconLoadRequest*)arg;
    InitializeThreadAllocStack();
    Unk_AllocContext ctx;
    ctx.field_00 = 0x14;
    PushAllocator(&ctx, "", 0, "");
    Unk_Icon* pIcon = pRequest->m_pIcon;

    Unk_PngDecCreateParam createParam;
    createParam.field_00 = 0xc;
    createParam.field_04 = 0;
    createParam.field_08 = 0x200;
    int32_t memSize = scePngDecQueryMemorySize(&createParam);
    if (memSize < 0) {
        pIcon->m_state = kIconFailed;
    } else {
        void* pDecMem = Unk_IconAlloc(memSize);
        void* handle;
        if (scePngDecCreate(&createParam, pDecMem, memSize, &handle) < 0) {
            pIcon->m_state = kIconFailed;
        } else {
            uint8_t* pFile = (uint8_t*)Unk_IconAlloc(0x20000);
            uint16_t status = 0;
            int32_t fileSize = sub_098e7b0(&g_16e5ee8, pIcon->m_name, pFile, 0x20000, &status);
            Unk_PngDecParseParam parseParam;
            Unk_PngDecImageInfo info;
            if (fileSize <= 0) {
                pIcon->m_state = kIconFailed;
            } else {
                memset(&parseParam, 0, sizeof(parseParam));
                parseParam.field_00 = pFile;
                parseParam.field_08 = fileSize;
                parseParam.field_0c = 0;
                if (scePngDecParseHeader(&parseParam, &info) < 0) {
                    pIcon->m_state = kIconFailed;
                } else {
                    uint32_t* pPixels = (uint32_t*)Unk_IconAlloc(info.field_00 * info.field_04 * 4);
                    Unk_PngDecDecodeParam decodeParam;
                    decodeParam.field_18 = 0;
                    decodeParam.field_1a = 0xff;
                    decodeParam.field_1c = 0;
                    decodeParam.field_00 = pFile;
                    decodeParam.field_10 = fileSize;
                    decodeParam.field_08 = pPixels;
                    decodeParam.field_14 = info.field_00 * info.field_04 * 4;
                    pIcon->m_height = info.field_04;
                    pIcon->m_width = info.field_00;
                    pIcon->m_depth = 4;
                    pIcon->m_format = 0x1c;
                    if (scePngDecDecode(handle, &decodeParam, &info) <= 0) {
                        pIcon->m_state = kIconFailed;
                    } else {
                        Unk_FlipRows(pPixels, info.field_00, info.field_04);
                        Unk_SwapPixels(pPixels, info.field_00, info.field_04);
                        pIcon->sub_0992da0((const uint8_t*)pPixels, info.field_00, pIcon->m_width);
                    }
                    if (pPixels)
                        sub_0c81070(pPixels);
                }
            }
            scePngDecDelete(handle);
            if (pFile)
                sub_0c81070(pFile);
        }
        if (pDecMem)
            sub_0c81070(pDecMem);
    }
    return Unk_EndLoader(pRequest, pIcon);
}

// @func 0x00993700
// Loader thread 'Load Icon': JPEG through the file cache, flipped and byte-swapped, then
// filtered into the icon's preset size.
static void* sub_0993700(void* arg)
{
    Unk_IconLoadRequest* pRequest = (Unk_IconLoadRequest*)arg;
    InitializeThreadAllocStack();
    Unk_AllocContext ctx;
    ctx.field_00 = 0x14;
    PushAllocator(&ctx, "", 0, "");
    Unk_Icon* pIcon = pRequest->m_pIcon;

    Unk_JpegDecCreateParam createParam;
    createParam.field_00 = 0xc;
    createParam.field_04 = 2;
    createParam.field_08 = 0x80;
    int32_t memSize = sceJpegDecQueryMemorySize(&createParam);
    if (memSize < 0) {
        pIcon->m_state = kIconFailed;
    } else {
        void* pDecMem = Unk_IconAlloc(memSize);
        void* handle;
        if (sceJpegDecCreate(&createParam, pDecMem, memSize, &handle) < 0) {
            pIcon->m_state = kIconFailed;
        } else {
            uint8_t* pFile = (uint8_t*)Unk_IconAlloc(0x20000);
            uint16_t status = 0;
            int32_t fileSize = sub_098e7b0(&g_16e5ee8, pIcon->m_name, pFile, 0x20000, &status);
            Unk_JpegDecParseParam parseParam;
            Unk_JpegDecImageInfo info;
            if (fileSize <= 0) {
                pIcon->m_state = kIconFailed;
            } else {
                memset(&parseParam, 0, sizeof(parseParam));
                parseParam.field_00 = pFile;
                parseParam.field_08 = fileSize;
                parseParam.field_0c = 0x10000;
                if (sceJpegDecParseHeader(&parseParam, &info) < 0) {
                    pIcon->m_state = kIconFailed;
                } else {
                    uint32_t* pPixels = (uint32_t*)Unk_IconAlloc(info.field_00 * info.field_04 * 4);
                    void* pWork = info.field_14 ? Unk_IconAlloc(info.field_14) : NULL;
                    uint32_t workSize = info.field_14 ? info.field_14 : 0;
                    Unk_JpegDecDecodeParam decodeParam;
                    decodeParam.field_10 = pWork;
                    decodeParam.field_20 = workSize;
                    decodeParam.field_2a = 0xff;
                    decodeParam.field_28 = 0;
                    decodeParam.field_2c = 0;
                    decodeParam.field_00 = pFile;
                    decodeParam.field_18 = fileSize;
                    decodeParam.field_08 = pPixels;
                    decodeParam.field_1c = info.field_00 * info.field_04 * 4;
                    decodeParam.field_24 = 0x10000;
                    if (sceJpegDecDecode(handle, &decodeParam, &info) <= 0) {
                        pIcon->m_state = kIconFailed;
                    } else {
                        Unk_FlipRows(pPixels, info.field_00, info.field_04);
                        Unk_SwapPixels(pPixels, info.field_00, info.field_04);
                        pIcon->sub_0992da0((const uint8_t*)pPixels, info.field_00, pIcon->m_width);
                    }
                    if (pPixels)
                        sub_0c81070(pPixels);
                    if (pWork)
                        sub_0c81070(pWork);
                }
            }
            sceJpegDecDelete(handle);
            if (pFile)
                sub_0c81070(pFile);
        }
        if (pDecMem)
            sub_0c81070(pDecMem);
    }
    return Unk_EndLoader(pRequest, pIcon);
}

// @func 0x00993bf0
Unk_TextureMap* Unk_IconManager::sub_0993bf0(const char* url)
{
    return sub_0993c00(url, NULL);
}

static void* sub_0994870(void* arg);   // 'Load http jpg', defined below

// @func 0x00993c00
// http icon (16 slots).  Returns the texture once loaded, else NULL; a new request starts
// 'Load http png' when the url ends in "png", else 'Load http jpg'.  *pResult (optional) is
// 0, or -1 when the url failed before; a failed url is retried kRetryTicks after its request.
Unk_TextureMap* Unk_IconManager::sub_0993c00(const char* url, int32_t* pResult)
{
    Unk_SpinLockAcquire(&field_8b20.m_word);
    if (pResult)
        *pResult = 0;
    uint32_t id = StringToStringId(url, false);
    Unk_Icon* pFree;
    Unk_Icon* pOldest;
    Unk_Icon* pFound = Unk_FindIcon(field_6e70, 16, id, &pFree, &pOldest);
    int32_t now = Unk_Now();
    Unk_TextureMap* pResultTex = NULL;
    if (pFound) {
        if (pFound->m_state == kIconFailed) {
            if (pResult)
                *pResult = -1;
            sub_0c84610(2);
            sub_0c84640("Need to retry %s\n", url);
            if (now < pFound->m_time + kRetryTicks) {
                Unk_SpinLockRelease(&field_8b20.m_word);
                return NULL;
            }
            sub_0afa960(&pFound->m_tex, 1);
            pFree = pFound;
        } else {
            if (pFound->m_state == kIconLoaded) {
                pFound->m_time = now;
                pResultTex = &pFound->m_tex;
            }
            Unk_SpinLockRelease(&field_8b20.m_word);
            return pResultTex;
        }
    }
    if (m_request.m_done) {
        if (pOldest && !pFree) {
            sub_0afa960(&pOldest->m_tex, 1);
            pFree = pOldest;
        }
        if (pFree && !field_8af0) {
            Unk_BeginLoad(this, pFree, url, now);
            if (strcmp(url + strlen(url) - 3, "png") == 0)
                Unk_StartLoader(this, sub_0993270, "Load http png");
            else
                Unk_StartLoader(this, sub_0994870, "Load http jpg");
        }
    }
    Unk_SpinLockRelease(&field_8b20.m_word);
    return NULL;
}

// @func 0x00993f00
// Clears the names of the two JPEG icon arrays.
void Unk_IconManager::sub_0993f00()
{
    for (uint32_t i = 0; i < 12; ++i) {
        field_1560[i].m_name[0] = 0;
        field_1560[i].m_nameId = 0;
    }
    for (uint32_t i = 0; i < 2; ++i) {
        field_2ac0[i].m_name[0] = 0;
        field_2ac0[i].m_nameId = 0;
    }
}

// @func 0x00993ff0
// JPEG icon, 50x50 array (12 slots), loaded by 'Load Icon'.  A failed name is retried
// kRetryTicks after its request (in the same slot, texture not released).
Unk_TextureMap* Unk_IconManager::sub_0993ff0(const char* name)
{
    Unk_SpinLockAcquire(&field_8b60.m_word);
    uint32_t id = StringToStringId(name, false);
    Unk_Icon* pFree;
    Unk_Icon* pOldest;
    Unk_Icon* pFound = Unk_FindIcon(field_1560, 12, id, &pFree, &pOldest);
    int32_t now = Unk_Now();
    Unk_TextureMap* pResultTex = NULL;
    if (pFound) {
        if (pFound->m_state == kIconFailed) {
            sub_0c84610(2);
            sub_0c84640("Need to retry %s\n", name);
            if (now < pFound->m_time + kRetryTicks) {
                Unk_SpinLockRelease(&field_8b60.m_word);
                return NULL;
            }
            pFree = pFound;
        } else {
            if (pFound->m_state == kIconLoaded) {
                pFound->m_time = now;
                pResultTex = &pFound->m_tex;
            }
            Unk_SpinLockRelease(&field_8b60.m_word);
            return pResultTex;
        }
    }
    if (m_request.m_done) {
        if (pOldest && !pFree) {
            sub_0afa960(&pOldest->m_tex, 1);
            pFree = pOldest;
        }
        if (pFree && !field_8af0) {
            Unk_BeginLoad(this, pFree, name, now);
            Unk_StartLoader(this, sub_0993700, "Load Icon");
        }
    }
    Unk_SpinLockRelease(&field_8b60.m_word);
    return NULL;
}

// @func 0x00994260
// JPEG icon, 116x116 array (2 slots); otherwise as sub_0993ff0.
Unk_TextureMap* Unk_IconManager::sub_0994260(const char* name)
{
    Unk_SpinLockAcquire(&field_8b40.m_word);
    uint32_t id = StringToStringId(name, false);
    Unk_Icon* pFree;
    Unk_Icon* pOldest;
    Unk_Icon* pFound = Unk_FindIcon(field_2ac0, 2, id, &pFree, &pOldest);
    int32_t now = Unk_Now();
    Unk_TextureMap* pResultTex = NULL;
    if (pFound) {
        if (pFound->m_state == kIconFailed) {
            sub_0c84610(2);
            sub_0c84640("Need to retry %s\n", name);
            if (now < pFound->m_time + kRetryTicks) {
                Unk_SpinLockRelease(&field_8b40.m_word);
                return NULL;
            }
            pFree = pFound;
        } else {
            if (pFound->m_state == kIconLoaded) {
                pFound->m_time = now;
                pResultTex = &pFound->m_tex;
            }
            Unk_SpinLockRelease(&field_8b40.m_word);
            return pResultTex;
        }
    }
    if (m_request.m_done) {
        if (pOldest && !pFree) {
            sub_0afa960(&pOldest->m_tex, 1);
            pFree = pOldest;
        }
        if (pFree && !field_8af0) {
            Unk_BeginLoad(this, pFree, name, now);
            Unk_StartLoader(this, sub_0993700, "Load Icon");
        }
    }
    Unk_SpinLockRelease(&field_8b40.m_word);
    return NULL;
}

// @func 0x009944e0
// Loader thread 'Load vTex': creates the texture from the file '%s/vtex1/<name>.dds' under
// the directory at game interface +0x1998.
static void* sub_09944e0(void* arg)
{
    Unk_IconLoadRequest* pRequest = (Unk_IconLoadRequest*)arg;
    InitializeThreadAllocStack();
    Unk_AllocContext ctx;
    ctx.field_00 = 0x2e;
    PushAllocator(&ctx, "", 0, "");
    Unk_Icon* pIcon = pRequest->m_pIcon;
    char path[0x100];   // INFERRED size (frame of 0x108 bytes)
    sprintf(path, "%s/vtex1/%s.dds", (const char*)g_1524a70.field_00 + 0x1998, pIcon->m_name);
    pIcon->m_tex.Create(path);
    return Unk_EndLoader(pRequest, pIcon);
}

// @func 0x00994640
// DDS texture by name (36 slots; 33 callers in game code).  NULL or empty names return NULL.
// A hit refreshes the request time and returns the texture once loaded; no retry of failures.
Unk_TextureMap* Unk_IconManager::sub_0994640(const char* name)
{
    if (!name || !*name)
        return NULL;
    Unk_SpinLockAcquire(&field_8b00.m_word);
    int32_t now = Unk_Now();
    uint32_t id = StringToStringId(name, false);
    Unk_Icon* pFree;
    Unk_Icon* pOldest;
    Unk_Icon* pFound = Unk_FindIcon(field_2e50, 36, id, &pFree, &pOldest);
    Unk_TextureMap* pResultTex = NULL;
    if (pFound) {
        pFound->m_time = now;
        if (pFound->m_state == kIconLoaded)
            pResultTex = &pFound->m_tex;
    } else if (m_request.m_done) {
        if (!pFree && pOldest) {
            sub_0afa960(&pOldest->m_tex, 1);
            pOldest->m_name[0] = 0;
            pFree = pOldest;
        }
        if (pFree && !field_8af0) {
            pFree->m_state = kIconLoading;
            strcpy(pFree->m_name, name);
            pFree->m_nameId = StringToStringId(pFree->m_name, false);
            pFree->m_time = now;
            pFree->m_loadTime = kNotLoaded;
            m_request.m_pIcon = pFree;
            m_request.m_done = false;
            Unk_StartLoader(this, sub_09944e0, "Load vTex");
        }
    }
    Unk_SpinLockRelease(&field_8b00.m_word);
    return pResultTex;
}

// @func 0x00994870
// Loader thread 'Load http jpg': JPEG through the file cache, flipped (no byte swap), and the
// texture created at the image size.
static void* sub_0994870(void* arg)
{
    Unk_IconLoadRequest* pRequest = (Unk_IconLoadRequest*)arg;
    InitializeThreadAllocStack();
    Unk_AllocContext ctx;
    ctx.field_00 = 0x14;
    PushAllocator(&ctx, "", 0, "");
    Unk_Icon* pIcon = pRequest->m_pIcon;

    Unk_JpegDecCreateParam createParam;
    createParam.field_00 = 0xc;
    createParam.field_04 = 2;
    createParam.field_08 = 0x200;
    int32_t memSize = sceJpegDecQueryMemorySize(&createParam);
    if (memSize < 0) {
        pIcon->m_state = kIconFailed;
    } else {
        void* pDecMem = Unk_IconAlloc(memSize);
        void* handle;
        if (sceJpegDecCreate(&createParam, pDecMem, memSize, &handle) < 0) {
            pIcon->m_state = kIconFailed;
        } else {
            uint8_t* pFile = (uint8_t*)Unk_IconAlloc(0x20000);
            uint16_t status = 0;
            int32_t fileSize = sub_098e7b0(&g_16e5ee8, pIcon->m_name, pFile, 0x20000, &status);
            Unk_JpegDecParseParam parseParam;
            Unk_JpegDecImageInfo info;
            if (fileSize <= 0) {
                pIcon->m_state = kIconFailed;
            } else {
                memset(&parseParam, 0, sizeof(parseParam));
                parseParam.field_00 = pFile;
                parseParam.field_08 = fileSize;
                parseParam.field_0c = 0x10000;
                if (sceJpegDecParseHeader(&parseParam, &info) < 0) {
                    pIcon->m_state = kIconFailed;
                } else {
                    uint32_t* pPixels = (uint32_t*)Unk_IconAlloc(info.field_00 * info.field_04 * 4);
                    void* pWork = info.field_14 ? Unk_IconAlloc(info.field_14) : NULL;
                    uint32_t workSize = info.field_14 ? info.field_14 : 0;
                    Unk_JpegDecDecodeParam decodeParam;
                    decodeParam.field_10 = pWork;
                    decodeParam.field_20 = workSize;
                    decodeParam.field_2a = 0xff;
                    decodeParam.field_28 = 0;
                    decodeParam.field_2c = 0;
                    decodeParam.field_00 = pFile;
                    decodeParam.field_18 = fileSize;
                    decodeParam.field_08 = pPixels;
                    decodeParam.field_1c = info.field_00 * info.field_04 * 4;
                    decodeParam.field_24 = 0x10000;
                    if (sceJpegDecDecode(handle, &decodeParam, &info) <= 0) {
                        pIcon->m_state = kIconFailed;
                    } else {
                        pIcon->m_format = 0x1c;
                        pIcon->m_width = info.field_00;
                        pIcon->m_height = info.field_04;
                        Unk_FlipRows(pPixels, info.field_00, info.field_04);
                        pIcon->m_tex.CreateFromRGBA8(info.field_00, info.field_04, 1,
                                                     pIcon->m_format, pPixels);
                    }
                    if (pPixels)
                        sub_0c81070(pPixels);
                    if (pWork)
                        sub_0c81070(pWork);
                }
            }
            sceJpegDecDelete(handle);
            if (pFile)
                sub_0c81070(pFile);
        }
        if (pDecMem)
            sub_0c81070(pDecMem);
    }
    return Unk_EndLoader(pRequest, pIcon);
}

// @func 0x00994d20
// Returns 0.  No callers or references in the image.
// UNRESOLVED: owner, parameters and return type (only `xor eax, eax; ret`).
int sub_0994d20()
{
    return 0;
}

// @func 0x00994d30
// Releases the loaded http textures and clears every http slot's name.
void Unk_IconManager::sub_0994d30()
{
    // Q14: walking the icon pointer gives the original 0x1c8-byte stride and 0x1c80 end test.
    auto* it = field_6e70;
    for (uint32_t remaining = 16; remaining > 0; --remaining, ++it) {
        Unk_Icon& icon = *it;
        if (icon.m_name[0] && icon.m_state == kIconLoaded) {
            sub_0afa960(&icon.m_tex, 1);
            icon.m_state = kIconNone;
        }
        icon.m_name[0] = 0;
        icon.m_nameId = 0;
    }
}

// @func 0x00994da0
// Releases the DDS texture pTex (NULL ignored) and clears its slot.
void Unk_IconManager::sub_0994da0(Unk_TextureMap* pTex)
{
    if (!pTex)
        return;
    for (uint32_t i = 0; i < 36; ++i) {
        if (pTex == &field_2e50[i].m_tex) {
            sub_0afa960(pTex, 1);
            memset(&field_2e50[i], 0, sizeof(Unk_Icon));
        }
    }
}

// @func 0x00994e70
Unk_IconManager::Unk_IconManager()
{
    __sync_lock_test_and_set(&field_8b00.m_word, (int64_t)0);
    field_8b00.field_10 = 0;
    __sync_lock_test_and_set(&field_8b20.m_word, (int64_t)0);
    field_8b20.field_10 = 0;
    __sync_lock_test_and_set(&field_8b40.m_word, (int64_t)0);
    field_8b40.field_10 = 0;
    __sync_lock_test_and_set(&field_8b60.m_word, (int64_t)0);
    field_8b60.field_10 = 0;
}

// @func 0x00995660 sym=_GLOBAL__sub_I_icon_manager.cpp
Unk_IconManager g_16e6300;
