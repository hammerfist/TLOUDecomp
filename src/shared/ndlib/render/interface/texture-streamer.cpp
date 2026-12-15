// texture-streamer.cpp
//
// TU 1299 (0xb0af00..0xb0d4f3, 15 functions).  Reconstruction by o55-rnd-7.
// Original path (assert file string at 0xb0d0c0):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/texture-streamer.cpp
//
// The texture streamer: a queue of up to 0x2000 requests (sorted by sub_0b0d020 and merged in
// AddRequests) feeding 64 streaming slots that read the high mip of a loaded texture from its
// package file with PreadAsync in chunks of at most 0x80000 bytes while fewer than 4 MiB are in
// flight.  The class name Unk_TextureStreamer is a placeholder (only the file name suggests it);
// layouts are in unk/render.h.  Also emitted here: InitializeHighMip (inline code of
// texture-mgr.h, asserts with that file string) and the statistics display that draws two plots
// with TU 1404 code.
//
// render-47 added UpdateStreamingState (0xb0bee0: per-slot state machine, texture creation with
// sub_0b3f920 and the throughput bookkeeping).  All 15 functions are reconstructed here.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"      // RECON_ASSERT
#include "unk/memory.h"      // Unk_SpinLockAcquire / Release
#include "unk/corelib-memory.h"   // sub_0c7cfe0, sub_0c7e290, sub_0c81070 (render-47)
#include "unk/startup.h"     // g_1524a70, g_153d958, Unk_AllocContext, sub_0c7d170
#include "unk/ndlib-io.h"    // g_1820740, Unk_FileSystem::PreadAsync
#include "unk/ndlib-util.h"  // Unk_0c02ef0_Rect, sub_0c02ef0, Unk_FloatRing, sub_0c02f40
#include "unk/level.h"       // g_181a770
#include "unk/render.h"      // Unk_TextureStreamer, Unk_LoadedTexture, ...

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/texture-streamer.cpp";

// ---------------------------------------------------------------------------------------------
// TU statics (.bss 0x1936a10..0x1937527), all accessed rip-relative (internal linkage).

// File-local wrappers giving the shared POD types the constructors the static initialiser runs
// [V 0xb0d193..0xb0d38b].  Overlays used by this TU only.
struct Unk_StreamerPlotRect : Unk_0c02ef0_Rect {
    Unk_StreamerPlotRect()
    {
        flag_00 = 0;
        rect[0] = 0.0f;
        rect[1] = 0.0f;
        rect[2] = 1.0f;
        rect[3] = 1.0f;
        value_18 = 1.0f;
        for (int i = 0; i < 0x80; ++i)
            label[i] = 0;
        value_04 = -1.0f;
        flag_01 = 1;
    }
};
struct Unk_StreamerPlotRing : Unk_FloatRing {
    Unk_StreamerPlotRing()
    {
        start = 0;
        write = 0;
        count = 0;
        data = NULL;
        capacity = 0;
    }
};

static Unk_StreamerPlotRect s_plotRects[4];     // 0x1936a10, stride 0x9c [V]
static Unk_StreamerPlotRing s_plotRings[4];     // 0x1936c80, stride 0x20 [V]
// [V] Adjacent ten-slot series at 0x1936d00 and 0x1936d50. The
// second starts 80 bytes after the first, without alignment padding.
// [I] Grouping into one array preserves that spacing in both builds.
static uint64_t s_readStats[2][10];
static auto& s_readTsc = s_readStats[0];
static auto& s_readBytes = s_readStats[1];
static float    s_plotSamples[4][0x78];         // 0x1936da0 [V] ring storage
static uint64_t s_maxEverMib;                   // 0x1937520 [V]

Unk_TextureStreamer g_1937528;                  // 0x1937528 [V]

// INFERRED: ring push (inline template code; drops the oldest sample when full) [V 0xb0b484].
static inline void PushSample(Unk_FloatRing* r, float v)
{
    int32_t count = r->count;
    int32_t capacity = r->capacity;
    if (count == capacity) {
        int32_t n = count < 2 ? count : 1;
        if (n > 0) {
            count -= n;
            r->count = count;
            int32_t start = r->start + n;
            r->start = start;
            if (start - capacity >= 0)
                r->start = start - capacity;
        }
    }
    r->count = count + 1;
    int32_t i = r->write;
    int32_t next = i + 1;
    if (next == capacity)
        next = 0;
    r->write = next;
    r->data[i] = v;
}

// INFERRED: resets the throughput samples and gives the plot rings their storage
// (inline code of the constructor) [V 0xb0b119..0xb0b241].
static inline void ResetStreamingStats()
{
    for (int i = 0; i < 10; ++i)
        s_readTsc[i] = 0;
    for (int i = 0; i < 10; ++i)
        s_readBytes[i] = 0;
    memset(s_plotSamples, 0, sizeof(s_plotSamples));
    for (int i = 0; i < 4; ++i) {
        if (s_plotRings[i].data == NULL) {
            s_plotRings[i].data = s_plotSamples[i];
            s_plotRings[i].capacity = 0x78;
        }
    }
}

// @func 0x00b0af00 sym=_ZL11sub_0b0af00PcmPKcz
// @func 0x00b0afc0 sym=_ZL11sub_0b0afc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b0af00, sub_0b0afc0)

// @func 0x00b0b0e0 sym=_ZN19Unk_TextureStreamerC2Ev
Unk_TextureStreamer::Unk_TextureStreamer()
{
    memset(field_2200, 0, sizeof(field_2200));
    m_end = 0;
    m_begin = 0;
    m_allocFailures = 0;
    m_failedBytes = 0;
    ResetStreamingStats();
}

// @func 0x00b0b250
// INFERRED: statistics display: read throughput and active slot count (two plots), free
// texture memory, queue length and the texture manager's memory statistics.
void Unk_TextureStreamer::sub_0b0b250(Unk_WindowContext* pWin)
{
    uint64_t freq = g_153d958;
    uint64_t lo = s_readTsc[0];
    uint64_t hi = s_readTsc[0];
    for (int i = 1; i < 10; ++i) {
        if (s_readTsc[i] < lo)
            lo = s_readTsc[i];
        if (s_readTsc[i] > hi)
            hi = s_readTsc[i];
    }
    uint64_t elapsed = hi - lo;
    float seconds = (float)(elapsed / freq) + (float)(elapsed % freq) / (float)freq;
    uint64_t bytes = 0;
    for (int i = 0; i < 10; ++i)
        bytes += s_readBytes[i];
    double mbPerSec = (double)bytes / seconds / 1048576.0;
    sub_0bade40(pWin, 0xffffffffu, "Texture loading throughput %f Mb/s", 50.0f, 15.0f, 0.7f, 0.7f,
                mbPerSec);

    PushSample(&s_plotRings[0], (float)mbPerSec);
    Unk_0c02f40_Style style;
    style.field_00 = 0;
    for (int i = 0; i < 7; ++i)
        style.field_04[i] = 1;
    style.color = 0x80c800ff;
    style.field_10 = 1;
    style.field_11 = 1;
    style.range[0] = 0.0f;
    style.range[1] = 60.0f;
    style.range[2] = -1.0f;
    style.range[3] = -1.0f;
    s_plotRects[0].flag_01 = 0;
    sub_0c02ef0(&s_plotRects[0], false, 10.0f, 240.0f, 210.0f, 340.0f);
    s_plotRects[0].flag_00 = 1;
    sub_0c02f40(&s_plotRects[0], pWin, &s_plotRings[0], NULL, &style);

    uint32_t numActive = 0;
    for (int i = 0; i < 64; ++i)
        numActive += m_streams[i].m_state != 0;
    PushSample(&s_plotRings[1], (float)numActive);
    style.field_00 = 0;
    for (int i = 0; i < 7; ++i)
        style.field_04[i] = 1;
    style.color = 0x80c800ff;
    style.field_10 = 1;
    style.field_11 = 1;
    style.range[0] = 0.0f;
    style.range[1] = 64.0f;
    style.range[2] = -1.0f;
    style.range[3] = -1.0f;
    s_plotRects[1].flag_01 = 0;
    sub_0c02ef0(&s_plotRects[1], false, 10.0f, 350.0f, 210.0f, 450.0f);
    s_plotRects[1].flag_00 = 1;
    sub_0c02f40(&s_plotRects[1], pWin, &s_plotRings[1], NULL, &style);

    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    Unk_Allocator* pAlloc = sub_0c7d170(&ctx);
    uint32_t freeBytes = pAlloc->vtbl->slot_98(pAlloc);
    sub_0bade40(pWin, 0xffffffffu, "FreeTexture Memory %d kb", 50.0f, 30.0f, 0.7f, 0.7f,
                freeBytes >> 10);
    sub_0bade40(pWin, 0xffffffffu, "Num Textures in Loading Queue %d", 50.0f, 40.0f, 0.7f, 0.7f,
                m_end - m_begin);

    uint64_t missing = 0;
    uint64_t visibleMissing = 0;
    uint64_t noStreamingMemory = 0;
    uint64_t potential;
    uint64_t current;
    uint64_t resident;
    uint64_t recent;
    sub_0b09dd0(g_1820740, &missing, &visibleMissing, &potential, &current, &resident, &recent,
                600, &noStreamingMemory);
    potential >>= 20;
    current >>= 20;
    recent >>= 20;
    resident >>= 20;
    noStreamingMemory >>= 20;
    s_maxEverMib = current >= s_maxEverMib ? current : s_maxEverMib;
    sub_0bade40(pWin, 0xffffffffu,
                "Potential Texture Memory[Mib] %lld, resident %lld, current %lld, recent %lld, max ever %lld\n",
                50.0f, 470.0f, 0.7f, 0.7f, potential, resident, current, recent, s_maxEverMib);
    sub_0bade40(pWin, 0xffffffffu,
                "Num Missing highMips: %lld, visible missing %lld, nostreamingMemory %lld",
                50.0f, 485.0f, 0.7f, 0.7f, missing, visibleMissing, noStreamingMemory);
}

// @func 0x00b0b890
// INFERRED: clears the g_181a770 +0x7cb flag (no arguments read).
void sub_0b0b890()
{
    if (g_181a770[0x7cb])
        g_181a770[0x7cb] = 0;
}

// @func 0x00b0b8b0
// INFERRED: issue further reads for one slot: chunks of at most 0x80000 bytes, at most 8 reads
// outstanding, while fewer than 0x400000 bytes are in flight.  *pPending is set when the
// texture still has unrequested bytes.  Out-of-line copy of code inlined into sub_0b0b9f0 and
// UpdateStreamingState (no direct callers).
void sub_0b0b8b0(bool* pPending, int64_t* pBytesInFlight, Unk_StreamTexture* pStream,
                 const Unk_TexFileInfo* pInfo, const int32_t* pFh)
{
    uint64_t issued = pStream->m_issued;
    while (pStream->m_bytesIssued != pInfo->m_size && *pBytesInFlight <= 0x3fffff &&
           issued != (uint64_t)pStream->m_completed + 8) {
        uint32_t size = pInfo->m_size - pStream->m_bytesIssued;
        if (size >= 0x80000)
            size = 0x80000;
        uint32_t slot = (uint32_t)issued & 7;
        g_1524a70.field_28->PreadAsync(*pFh, pStream->m_pBuffer + pStream->m_bytesIssued,
                                       pStream->m_bytesIssued + pInfo->m_offset, size,
                                       &pStream->m_ops[slot], 0, 0);
        pStream->m_bytesIssued += size;
        *pBytesInFlight += size;
        pStream->m_sizes[slot] = size;
        pStream->m_state = 1;
        *pPending |= pStream->m_bytesIssued != pInfo->m_size;
        ++issued;
    }
    pStream->m_issued = (uint8_t)issued;
}

// @func 0x00b0b9f0
// INFERRED: start queued requests in free slots.  A request whose texture is still current
// and has a file location gets a 0x4000-aligned buffer (allocator context 0xe, slot +0x50) and
// its first reads; stale requests are dropped through sub_0b00c80.  Stops at the first texture
// with bytes left to request, or (until 10 failures in a row) at a failed allocation.
void Unk_TextureStreamer::sub_0b0b9f0(uint64_t frame, int64_t* pBytesInFlight,
                                      const int32_t* pFreeSlots, uint64_t numFreeSlots)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 0xe;
    Unk_Allocator* pAlloc = sub_0c7d170(&ctx);
    uint64_t i = m_begin;
    uint64_t failedBytes = 0;
    uint64_t end;
    if (m_failedBytes == 0 && i != (end = m_end) && numFreeSlots != 0) {
        uint32_t used = 0;
        do {
            uint32_t slot = pFreeSlots[used];
            Unk_StreamRequest* pReq = &m_requests[i];
            Unk_LoadedTexture* pTex = GetTexture(g_1820740, pReq->m_index);
            Unk_TexFileDesc desc;
            desc.m_pPackage = NULL;
            desc.m_pInfo = NULL;
            desc.m_fh = 0;
            desc.m_14 = -1;
            bool pending = false;
            bool start = false;
            if (pTex->m_5c == pReq->m_generation && sub_0ac92a0(&g_17aaa40, (Unk_TexDictFindResult*)&desc, pTex->m_3c)) {
                uint64_t index = pTex - (Unk_LoadedTexture*)(g_1820740 + 0x14c0);
                // UNRESOLVED: the machine code reads a u32 at +0x109c14 plus the texture index
                // itself (no scaling) [V 0xb0be2c]; kept as is.
                uint64_t lastFrame = *(const uint32_t*)(g_1820740 + 0x109c14 + index);
                if (lastFrame >= frame - 0x78) {
                    start = true;
                } else {
                    uint64_t a = *(const uint64_t*)(g_1820740 + 0x1015b0);
                    uint64_t b = *(const uint64_t*)(g_1820740 + 0x1015b8);
                    if (a >= b && (int64_t)(a - desc.m_pInfo->m_size) >= (int64_t)b)
                        start = true;
                }
            }
            if (start) {
                uint32_t size = desc.m_pInfo->m_size;
                // Allocator slot +0x50: same argument shape as slot +0x48 [V 0xb0baf6].
                typedef void* (*AllocFn)(Unk_Allocator*, uint32_t, uint32_t, const char*, uint32_t,
                                         const char*);
                uint8_t* pBuffer = (uint8_t*)((AllocFn)pAlloc->vtbl->slot_50[0])(pAlloc, size, 0x4000,
                                                                                 "", 0, "");
                if (pBuffer == NULL) {
                    failedBytes += size;
                    if (++m_allocFailures < 10)
                        break;
                    pTex->m_44 = 0;
                    sub_0b00c80(g_1820740, pTex);
                    m_allocFailures = 0;
                } else {
                    Unk_StreamTexture* pStream = &m_streams[slot];
                    pStream->m_loadedTexture = pTex;
                    pStream->m_pInfo = desc.m_pInfo;
                    pStream->m_state = 2;
                    pStream->m_58 = desc.m_pInfo->m_offset;
                    pStream->m_bytesIssued = 0;
                    pStream->m_pBuffer = pBuffer;
                    pStream->m_70 = 0;
                    pStream->m_78 = 0;
                    pStream->m_7c = *(const uint32_t*)(desc.m_pPackage + 0x144);
                    pStream->m_fh = desc.m_fh;
                    pStream->m_issued = 0;
                    pStream->m_completed = 0;
                    sub_0b0b8b0(&pending, pBytesInFlight, pStream, desc.m_pInfo, &pStream->m_fh);
                    ++used;
                }
            } else {
                pTex->m_44 = 0;
                sub_0b00c80(g_1820740, pTex);
            }
            ++i;
            if (pending)
                break;
        } while (i != end && used != numFreeSlots);
    }
    m_begin = i;
    m_failedBytes = failedBytes;
}

// InitializeHighMip, defined below (render-47 forward declaration).
void sub_0b0caa0(uint8_t* pMgr, Unk_LoadedTexture* pLoadedTexture, uint64_t highMip);

// (render-47) Fields of the texture file record read by UpdateStreamingState beyond
// Unk_TexFileInfo's declared ones [V 0xb0c492..0xb0c573].  Roles UNRESOLVED.
static inline uint32_t Ts_InfoU32(const Unk_TexFileInfo* pInfo, uint32_t offset)
{
    return *(const uint32_t*)((const uint8_t*)pInfo + offset);
}
static inline uint32_t Ts_InfoU16(const Unk_TexFileInfo* pInfo, uint32_t offset)
{
    return *(const uint16_t*)((const uint8_t*)pInfo + offset);
}
static inline uint32_t Ts_InfoU8(const Unk_TexFileInfo* pInfo, uint32_t offset)
{
    return *((const uint8_t*)pInfo + offset);
}

// (render-47) Returns a slot to the free state [V 0xb0c3aa..0xb0c3e9, 0xb0c67d..0xb0c6bb].
static inline void Ts_ClearSlot(Unk_StreamTexture* pStream)
{
    pStream->m_58 = 0;
    pStream->m_bytesIssued = 0;
    pStream->m_70 = 0;
    pStream->m_78 = 0;
    pStream->m_loadedTexture = NULL;
    pStream->m_pInfo = NULL;
    pStream->m_state = 0;
    pStream->m_issued = 0;
    pStream->m_completed = 0;
    pStream->m_7c = 0;
    pStream->m_fh = 0;
}

// @func 0x00b0bee0
// (render-47) One update of the 64 streaming slots (state m_state):
//   0 free: the slot index is collected for sub_0b0b9f0.
//   1 reading: completed reads are polled and released (bytes added to the frame's total); a
//     read reporting an error (> 0) sets state 5.  Once all issued reads are done the slot
//     moves to 2 (bytes left) or 4 (all read).
//   2 issue: further reads as in sub_0b0b8b0, then state 1.
//   4 create: the texture is created from the buffer by sub_0b3f920 (allocation context 0xe);
//     on success state 3.
//   3 done: InitializeHighMip (sub_0b0caa0), the texture's bit is set in a local 0x2000-bit
//     set, the texture is unlinked (sub_0b00c80) and the slot is freed.
//   5 abort (also entered when the slot's package, m_7c != 0, is no longer known to the texture
//     dictionary, sub_0ac93a0): outstanding reads are drained; when none are left the buffer
//     is freed (allocator context 0xe), the texture unlinked and the slot freed.
// Afterwards the local bit set is ORed into the texture manager's set at +0x1098 under its
// lock (+0x14a0), the frame's byte total and rdtsc are stored for the statistics display and,
// unless any slot still has bytes to request, queued requests are started (sub_0b0b9f0) and
// the bytes in flight stored.
void Unk_TextureStreamer::UpdateStreamingState()
{
    void* pDevice = sub_0b3a610();
    const int64_t frame = *(const int64_t*)sub_09b1f00();
    uint64_t doneBits[0x80];
    int64_t bytesInFlight = 0;
    memset(doneBits, 0, sizeof(doneBits));
    Unk_LoadedTexture* const pTextures = (Unk_LoadedTexture*)(g_1820740 + 0x14c0);
    int32_t freeSlots[64];
    uint32_t numFree = 0;
    uint64_t bytesRead = 0;
    bool pending = false;

    for (uint64_t i = 0; i < 64; ++i) {
        Unk_StreamTexture* pStream = &m_streams[i];
        if (pStream->m_state == 0) {
            freeSlots[numFree++] = (int32_t)i;
            continue;
        }
        RECON_ASSERT(pStream->m_loadedTexture != NULL, "streamTexture->m_loadedTexture != NULL", s_file,
                     "UpdateStreamingState", 0x1a2);
        Unk_LoadedTexture* pTex = pStream->m_loadedTexture;
        Unk_TexFileInfo* pInfo = pStream->m_pInfo;
        if (pStream->m_7c != 0 && !sub_0ac93a0(&g_17aaa40, pStream->m_7c))
            pStream->m_state = 5;

        uint32_t completed;
        uint32_t issued;
        switch (pStream->m_state) {
        case 1:
            completed = pStream->m_completed;
            while (completed != pStream->m_issued) {
                int32_t op = pStream->m_ops[completed & 7];
                int status = 0;
                int64_t bytes = 0;
                if (!g_1524a70.field_28->sub_0a495b0(op, &status, &bytes))
                    break;
                if (status > 0) {
                    pStream->m_state = 5;
                    break;
                }
                g_1524a70.field_28->ReleaseOp(pStream->m_ops[completed & 7]);
                bytesRead += bytes;
                ++completed;   // not wrapped; compared with the 8-bit m_issued [V 0xb0c178]
            }
            pStream->m_completed = (uint8_t)completed;
            pending |= pStream->m_bytesIssued != pInfo->m_size;
            // An error (state 5 above) is overwritten here once nothing is outstanding, as in
            // the machine code [V 0xb0c44f..0xb0c48c].
            if (pStream->m_completed != pStream->m_issued)
                break;
            if (pStream->m_bytesIssued != pInfo->m_size) {
                pStream->m_state = 2;
                goto issue;
            }
            pStream->m_state = 4;
            goto create;

        case 2:
        issue:
            // The loop of sub_0b0b8b0, inlined; the state is set to 1 even when nothing is
            // issued [V 0xb0c945].
            issued = pStream->m_issued;
            while (pStream->m_bytesIssued != pInfo->m_size && bytesInFlight <= 0x3fffff &&
                   issued != (uint32_t)pStream->m_completed + 8) {
                uint32_t size = pInfo->m_size - pStream->m_bytesIssued;
                if (size >= 0x80000)
                    size = 0x80000;
                uint32_t slot = issued & 7;
                g_1524a70.field_28->PreadAsync(pStream->m_fh, pStream->m_pBuffer + pStream->m_bytesIssued,
                                               pStream->m_bytesIssued + pInfo->m_offset, size,
                                               &pStream->m_ops[slot], 0, 0);
                pStream->m_bytesIssued += size;
                bytesInFlight += size;
                pStream->m_sizes[slot] = size;
                pStream->m_state = 1;
                pending |= pStream->m_bytesIssued != pInfo->m_size;
                ++issued;
            }
            pStream->m_issued = (uint8_t)issued;
            pStream->m_state = 1;
            break;

        case 4:
        create: {
            // Texture description, two 64-bit words.  The field layout is that of a GNM-style
            // descriptor; which bits mean what is UNRESOLVED [V 0xb0c492..0xb0c5c8].
            uint64_t desc[2];
            desc[0] = (uint64_t)Ts_InfoU16(pInfo, 0x28) | ((uint64_t)(Ts_InfoU32(pInfo, 0x2c) & 0xffff) << 16) |
                      ((uint64_t)(Ts_InfoU32(pInfo, 0x24) & 0xff) << 32) | ((uint64_t)Ts_InfoU8(pInfo, 0x23) << 40);
            uint64_t format = (uint64_t)sub_0b04590((int32_t)Ts_InfoU32(pInfo, 0x1c), (uint8_t)Ts_InfoU8(pInfo, 0x22));
            desc[0] |= format << 48;
            desc[1] = 0x800010001ull;
            if (Ts_InfoU32(pInfo, 0x18) == 2)
                desc[1] |= 0x4000000000000ull;
            Unk_AllocContext ctx = { 0xe };
            if (!sub_0b3f920((void**)&pStream->m_70, (Unk_GfxDevice*)pDevice, &ctx, pStream->m_pBuffer,
                             pInfo->m_size, desc))
                break;
            pStream->m_state = 3;
        }
            // fall through
        case 3: {
            uint64_t index = pTex - pTextures;
            sub_0b0caa0(g_1820740, pTex, pStream->m_70);
            doneBits[index >> 6] |= 1ull << (index & 63);
            pTex->m_44 = 0;
            sub_0b00c80(g_1820740, pTex);
            Ts_ClearSlot(pStream);
            freeSlots[numFree++] = (int32_t)i;
            break;
        }

        case 5:
            // Drain: the op is indexed with the raw counter, without the '& 7' of state 1
            // [V 0xb0c20c]; kept as is.
            completed = pStream->m_completed;
            while (completed != pStream->m_issued) {
                int status = 0;
                int64_t bytes = 0;
                if (!g_1524a70.field_28->sub_0a495b0(pStream->m_ops[completed], &status, &bytes))
                    break;
                g_1524a70.field_28->ReleaseOp(pStream->m_ops[completed]);
                ++completed;
                pStream->m_completed = (uint8_t)completed;
            }
            if (pStream->m_completed != pStream->m_issued)
                break;
            {
                sub_0c7cfe0("", 0, "");
                Unk_AllocContext ctx = { 0xe };
                sub_0c7e290(&ctx);
                if (pStream->m_pBuffer != NULL)
                    sub_0c81070(pStream->m_pBuffer);
                pTex->m_44 = 0;
                sub_0b00c80(g_1820740, pTex);
                Ts_ClearSlot(pStream);
                freeSlots[numFree++] = (int32_t)i;
            }
            break;

        default:
            RECON_ASSERT(false, "false", s_file, "UpdateStreamingState", 0x23c);
            break;
        }
    }

    volatile int64_t* pLock = (volatile int64_t*)(g_1820740 + 0x14a0);
    Unk_SpinLockAcquire(pLock);
    uint64_t* pBits = (uint64_t*)(g_1820740 + 0x1098);
    for (int w = 0; w < 0x80; ++w)
        pBits[w] |= doneBits[w];
    Unk_SpinLockRelease(pLock);

    int64_t slot = frame % 10;
    s_readBytes[slot] = bytesRead;
    s_readTsc[slot] = __builtin_ia32_rdtsc();
    if (!pending) {
        sub_0b0b9f0(frame, &bytesInFlight, freeSlots, numFree);
        m_bytesInFlight = bytesInFlight;
    }
}

// @func 0x00b0caa0
// InitializeHighMip [N function string; texture-mgr.h line 0xca], with the inlined
// ValidateOwnership check of texture-mgr-base.h (line 0xd8).  Out-of-line copy of header code
// on the texture manager (as bytes, see unk/render.h).
void sub_0b0caa0(uint8_t* pMgr, Unk_LoadedTexture* pLoadedTexture, uint64_t highMip)
{
    Unk_LoadedTexture* m_textures = (Unk_LoadedTexture*)(pMgr + 0x14c0);
    RECON_ASSERT(m_textures <= pLoadedTexture && pLoadedTexture < m_textures + kMaxLoadedTextures,
                 "m_textures <= pLoadedTexture && pLoadedTexture < m_textures + kMaxLoadedTextures",
                 ".\\ndlib/render/interface/texture-mgr-base.h", "ValidateOwnership", 0xd8);
    volatile int64_t* pLock = (volatile int64_t*)pMgr;
    Unk_SpinLockAcquire(pLock);
    uint64_t index = pLoadedTexture - m_textures;
    uint64_t bit = 1ull << (index & 63);
    uint64_t word = index >> 6;
    uint64_t* pHighMipBits = (uint64_t*)(pMgr + 0x498);
    uint64_t* pRequestBits = (uint64_t*)(pMgr + 0x898);
    RECON_ASSERT(pLoadedTexture->m_highMip == 0 && !(pHighMipBits[word] & bit) &&
                     (pRequestBits[word] & bit),
                 "!hasHighMip && !hasHighMipBit && hasHighMipRequest",
                 ".\\ndlib/render/interface/texture-mgr.h", "InitializeHighMip", 0xca);
    pLoadedTexture->m_highMip = highMip;
    pHighMipBits[word] |= bit;
    pRequestBits[word] &= ~bit;
    Unk_SpinLockRelease(pLock);
}

// @func 0x00b0cc00
// INFERRED: hand out the free request space after the queue; the queue is first moved to the
// start of the array when the test below says so (unsigned arithmetic as in the machine code).
void Unk_TextureStreamer::sub_0b0cc00(Unk_StreamRequest** ppOut, uint32_t* pMaxRequests,
                                      uint32_t* pC, uint64_t* pD)
{
    uint64_t numQueued = m_end - m_begin;
    if (numQueued < m_begin || numQueued + 1 > (m_begin - 0x2000) >> 1) {
        memmove(&m_requests[0], &m_requests[m_begin], numQueued * sizeof(Unk_StreamRequest));
        m_end = numQueued;
        m_begin = 0;
    }
    *pMaxRequests = GetMaxRequests();
    *ppOut = &m_requests[m_end];
    *pC = 0;
    *pD = 0;
}

// @func 0x00b0d020
// qsort comparator of requests: flag bit, then m_08 (unsigned), then the sign of the key
// difference.
static int sub_0b0d020(const void* pA, const void* pB)
{
    const Unk_StreamRequest* a = (const Unk_StreamRequest*)pA;
    const Unk_StreamRequest* b = (const Unk_StreamRequest*)pB;
    int64_t d = a->m_key - b->m_key;
    int keyResult = d > 0;
    if (d < 0)
        keyResult = -1;
    if (a->m_flag < b->m_flag)
        return -1;
    if (a->m_flag > b->m_flag)
        return 1;
    if (a->m_08 > b->m_08)
        keyResult = 1;
    return a->m_08 >= b->m_08 ? keyResult : -1;
}

// @func 0x00b0ccd0
// The new requests (written after the queue) are sorted; flagged ones that sort after the
// head of the queue are dropped; then queue and new requests are merged into the space after
// the new requests, which becomes the queue.
void Unk_TextureStreamer::AddRequests(uint32_t numTextures)
{
    RECON_ASSERT(numTextures <= GetMaxRequests(), "numTextures <= maxRequests", s_file,
                 "AddRequests", 0x287);
    qsort(&m_requests[m_end], numTextures, sizeof(Unk_StreamRequest), sub_0b0d020);
    Unk_StreamRequest* pOld = &m_requests[m_begin];
    Unk_StreamRequest* pOldEnd = &m_requests[m_end];
    Unk_StreamRequest* pNew = pOldEnd;
    Unk_StreamRequest* pNewEnd = pNew + numTextures;
    while (pOld != pOldEnd && pNew != pNewEnd && sub_0b0d020(pOld, pNew) > 0 && pNew->m_flag) {
        GetTexture(g_1820740, pNew->m_index)->m_44 = 0;
        UnguardedUnlink(g_1820740, GetTexture(g_1820740, pNew->m_index));
        ++pNew;
    }
    Unk_StreamRequest* pOut = pNewEnd;
    while (pNew != pNewEnd && pOld != pOldEnd) {
        if (sub_0b0d020(pOld, pNew) < 0)
            *pOut++ = *pOld++;
        else
            *pOut++ = *pNew++;
    }
    while (pOld != pOldEnd)
        *pOut++ = *pOld++;
    while (pNew != pNewEnd)
        *pOut++ = *pNew++;
    m_begin = pNewEnd - m_requests;
    m_end = pOut - m_requests;
}

// @func 0x00b0d080
void Unk_TextureStreamer::AddPresortedRequests(uint32_t numTextures)
{
    RECON_ASSERT(numTextures <= GetMaxRequests(), "numTextures <= maxRequests", s_file,
                 "AddPresortedRequests", 0x2bd);
    m_end += numTextures;
}

// @func 0x00b0d100
// INFERRED: drop every queued request (sub_0b00cf0 on its texture) and empty the queue.
void Unk_TextureStreamer::sub_0b0d100()
{
    Unk_StreamRequest* p = &m_requests[m_begin];
    Unk_StreamRequest* pEnd = &m_requests[m_end];
    for (; p != pEnd; ++p) {
        Unk_LoadedTexture* pTex = GetTexture(g_1820740, p->m_index);
        pTex->m_44 = 0;
        UnguardedUnlink(g_1820740, pTex);
    }
    m_end = 0;
    m_begin = 0;
}

// @func 0x00b0d180 sym=_GLOBAL__sub_I_texture_streamer.cpp
// Static initialiser: the constructors of s_plotRects, s_plotRings and g_1937528 (above).
