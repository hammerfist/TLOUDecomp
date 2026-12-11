// Reconstruction of shared/src/ndlib/render/interface/animated-texture-streamer.cpp (TU 1300,
// 0xb0d500..0xb0f5cf, 24 functions) by render-8.  Path from the TU's unique __FILE__ string (asserts
// in PrefetchAnimTextures, UpdateReading, StopPlaybackNoLock, StartPlaybackInternal, StartPlayback and
// FindTextureFromMaterial).
//
// The animated texture streamer (object g_1959840, class layout in unk/render.h, section
// animated-texture-streamer.cpp) streams the frames of up to two textures from
// '<data root>/animtex0/<file>' into LoadingHeap pages (15 frame slots per stream).  The per-frame
// update (sub_0b0efc0, called by the texture manager's update) polls the FIOS ops, reads as many
// contiguous frames as fit, advances the shown frame by the frame time and builds a 2D texture
// over the frame data (CreateTextureWithSizeLimit); sub_0b0e260 (texture-mgr.cpp) then swaps it
// into the playing Unk_LoadedTexture.  Each shown frame (and each loop wrap) queues a state-script
// message that sub_0b0e4b0 broadcasts.  A playback request for a texture that is already playing
// stops the old stream and is buffered until the next update.
//
// All 24 functions are reconstructed; the static initialiser 0xb0f560 (render-1) defines the object
// g_1959840 here as bytes (it is declared 'extern uint8_t g_1959840[]' in unk/render.h) and
// constructs the streamer in it.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/memory.h"        // Unk_SpinLockAcquire / Unk_SpinLockRelease
#include "unk/render.h"
#include "unk/startup.h"       // g_1524a70, sub_0c84610, sub_0c84a70
#include "unk/process.h"       // Unk_1524a70_18, Unk_BoxedValue
#include "unk/level.h"         // Unk_LevelMgr, Level
#include "unk/ndlib-io.h"      // Unk_FileSystem, g_1754c10, g_1754d18, g_1820740, PrefetchFile, sub_037d320
#include "unk/ndlib-util.h"    // StringToStringId, Unk_MaterialTable, sub_09b1f00, sub_0c810b0
#include "unk/msg.h"           // ScopedTempAllocator
#include "unk/state-script.h"  // g_1642b90, sub_0777390

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/render/interface/animated-texture-streamer.cpp";

// The streamer object.  INFERRED: g_1959840 is an Unk_AnimTexStreamer (every use in this TU and
// the static initialiser 0xb0f560 [V]); it is declared as a byte array in unk/render.h.
static inline Unk_AnimTexStreamer* Ats_Streamer()
{
    return (Unk_AnimTexStreamer*)(void*)g_1959840;
}

// Data root of the game interface (+0x1998), as in audio-prefetch.cpp and level-def.cpp [V 0xb0d783].
static inline const char* Ats_DataRoot()
{
    return (const char*)g_1524a70.field_00 + 0x1998;
}

// g_1524a70.field_18 +0x60 (padding in unk/process.h): the time step given to the frame update
// [V 0xb0f091].  INFERRED meaning.
static inline float Ats_FrameDelta()
{
    return *(const float*)((const uint8_t*)g_1524a70.field_18 + 0x60);
}

// File-local views (offsets [V], types INFERRED; no other header declares these members).
// Unk_LevelMgr +0x58 / +0x60 (padding in unk/level.h): count and array of the levels whose
// material tables are searched [V 0xb0f115, 0xb0f130].
static inline uint32_t Ats_NumLevels(const Unk_LevelMgr* pMgr)
{
    return *(const uint32_t*)((const uint8_t*)pMgr + 0x58);
}
static inline Level* const* Ats_Levels(const Unk_LevelMgr* pMgr)
{
    return *(Level* const* const*)((const uint8_t*)pMgr + 0x60);
}
// Level +0x178: the level's material table (padding in unk/level.h) [V 0xb0f141].
static inline Unk_MaterialTable* Ats_LevelMaterials(const Level* pLevel)
{
    return *(Unk_MaterialTable* const*)((const uint8_t*)pLevel + 0x178);
}
// Material table entry (0x28 bytes; incomplete in unk/ndlib-util.h) [V 0xb0f1e3..0xb0f253].
struct Ats_MaterialSource
{
    uint8_t                    pad_00[0x28];
    const Unk_NgenStringTable* m_28;    // string table of the technique names
};
struct Ats_MaterialEntry
{
    Unk_NgenMaterial*         m_material;   // +0x00
    uint32_t                  m_id;         // +0x08
    uint32_t                  pad_0c;
    const Ats_MaterialSource* m_10;         // +0x10
    uint8_t                   pad_18[0x10];
};
// Package VRAM item table as sub_0b0ef00 reads it (render-9 keeps the full type file-local in
// texture-mgr.cpp: Tm_VramItemTable / Tm_VramEntry) [V 0xb0ef68..0xb0ef8d].
struct Ats_VramEntry
{
    uint8_t            pad_00[0x20];
    uint32_t           m_20;               // item ignored unless 0
    uint8_t            pad_24[0x34];
    Unk_LoadedTexture* m_58;               // loaded texture of the item
};
struct Ats_VramItemTable
{
    uint32_t             m_count;
    uint32_t             pad_04;
    const Ats_VramEntry* m_items[1];
};

// Inline of '.\ndlib/render/interface/material-table.h' [N assert text, line 0xa6].
static inline const Ats_MaterialEntry* Ats_GetMaterial(const Unk_MaterialTable* pTable, uint64_t index)
{
    RECON_ASSERT(index < pTable->count, "index < m_numMaterials", ".\\ndlib/render/interface/material-table.h",
                 "GetMaterial", 0xa6);
    return (const Ats_MaterialEntry*)((const uint8_t*)pTable->entries + index * 0x28);
}

// Whitespace test of the prefetch list: NUL, tab, LF, CR and space (mask 0x100002601) [V 0xb0d846].
static inline bool Ats_IsSpace(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\0';
}
static inline char* Ats_SkipSpaces(char* p)
{
    if (p == NULL)
        return NULL;
    while (*p != '\0' && Ats_IsSpace(*p))
        ++p;
    return p;
}

// Number of mips of a power-of-two size: count of trailing zeros + 1, 0x21 for 0 (hand-written
// binary search, inlined twice in StartPlaybackInternal) [V 0xb0e8d3..0xb0e932].
static inline uint32_t Ats_NumMips(uint32_t x)
{
    if (x == 0)
        return 0x21;
    uint32_t n = 0;
    if ((x & 0xffff) == 0) { n += 16; x >>= 16; }
    if ((x & 0xff) == 0)   { n += 8;  x >>= 8; }
    if ((x & 0xf) == 0)    { n += 4;  x >>= 4; }
    if ((x & 3) == 0)      { n += 2;  x >>= 2; }
    return n + 2 - (x & 1);
}

// @func 0x00b0d500 sym=_ZL11sub_0b0d500PcmPKcz
// @func 0x00b0d5c0 sym=_ZL11sub_0b0d5c0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0b0d500, sub_0b0d5c0)

// @func 0x00b0d6e0 sym=_ZN19Unk_AnimTexStreamerC2Ev
// Constructor (also inlined in the static initialiser 0xb0f560).  The two +0xe0 stores are the
// streaming infos' m_pendingTexture.
Unk_AnimTexStreamer::Unk_AnimTexStreamer()
{
    m_numMsgs = 0;
    __sync_lock_test_and_set(&m_msgLock.m_word, (int64_t)0);
    m_msgLock.field_10 = 0;
    __sync_lock_test_and_set(&m_lock.m_word, (int64_t)0);
    m_lock.field_10 = 0;
    m_infos[0].m_pendingTexture = NULL;
    m_infos[1].m_pendingTexture = NULL;
    m_numActive = 0;
    m_minBufferedFrames = 2;
    m_2a0 = true;
    m_numCmds = 0;
}

// @func 0x00b0d750
// Reads '<data root>/animtex0/prefetch.txt' (whitespace-separated file names) and prefetches each
// '<data root>/animtex0/<name>'.
void PrefetchAnimTextures()
{
    char listPath[0x100];
    sprintf(listPath, "%s/animtex0/prefetch.txt", Ats_DataRoot());
    int32_t fh;
    if (g_1524a70.field_28->sub_0a489b0(listPath, &fh, 0, 0) > 0)
        return;
    Unk_FileStat stat;
    g_1524a70.field_28->sub_0a48b00(fh, &stat);
    ScopedTempAllocator tempAlloc("", 0, "");
    char* buf = (char*)sub_0c810b0(stat.field_00 + 1, 0x10);
    int64_t numRead;
    g_1524a70.field_28->sub_0a48c00(fh, buf, stat.field_00, &numRead, 0, 0);
    buf[numRead] = '\0';
    g_1524a70.field_28->sub_0a48ab0(fh);

    char name[0x100];       // kTempBufferSize [N assert] = 0x100
    char path[0x400];
    char* str = Ats_SkipSpaces(buf);
    while (str != NULL && *str != '\0') {
        char* lineEnd = str;
        while (*lineEnd != '\0' && !Ats_IsSpace(*lineEnd))
            ++lineEnd;
        int64_t len = lineEnd - str;
        RECON_ASSERT(len < 0x100 - 1, "lineEnd - str < kTempBufferSize-1", s_file, "PrefetchAnimTextures", 0x54);
        strncpy(name, str, len);
        name[len] = '\0';
        sub_037d320(path, "%s/animtex0/%s", Ats_DataRoot(), name);
        PrefetchFile(&g_1525260, path, 2, 1, true);
        str = Ats_SkipSpaces(lineEnd);
    }
}

// @func 0x00b0d9e0 sym=_ZN19Unk_AnimTexStreamer11sub_0b0d9e0Ev
// Takes a free streaming info and appends it to the active list; -1 when none is free (with a
// message when both are active).  Inlined in StartPlaybackInternal.
int32_t Unk_AnimTexStreamer::sub_0b0d9e0()
{
    if (m_numActive > 1) {
        sub_0c84610(6);
        sub_0c84a70("Couldn't allocate new animTextureStreamingInfo - we support only %d!\n", 2);
        return -1;
    }
    int32_t index;
    if (!m_infos[0].m_inUse)
        index = 0;
    else if (!m_infos[1].m_inUse)
        index = 1;
    else
        return -1;
    m_infos[index].m_inUse = true;
    m_active[m_numActive++] = index;
    return index;
}

// @func 0x00b0da60 sym=_ZN19Unk_AnimTexStreamer11sub_0b0da60Ej
// Frees the pages of a streaming info and removes it from the active list (last entry moved
// into its place).
void Unk_AnimTexStreamer::sub_0b0da60(uint32_t index)
{
    Unk_AnimTexStreamingInfo* pInfo = &m_infos[index];
    if (!pInfo->m_inUse)
        return;
    for (int i = 0; i < 3; ++i) {
        if (pInfo->m_pages[i] != NULL) {
            sub_0a50020(&g_1754c10, pInfo->m_pages[i]);
            pInfo->m_pages[i] = NULL;
        }
    }
    pInfo->m_inUse = false;
    uint32_t found = 0xffffffff;
    for (uint32_t i = 0; i < m_numActive; ++i) {
        if (m_active[i] == (int32_t)index) {
            found = i;
            break;
        }
    }
    --m_numActive;
    if (found != m_numActive)
        m_active[found] = m_active[m_numActive];
}

// @func 0x00b0db70 sym=_ZN19Unk_AnimTexStreamer11sub_0b0db70EP24Unk_AnimTexStreamingInfo
// Opening / stopping / closing states.  Returns false when the stream is finished (open failed
// or file closed); the caller then frees the info.
bool Unk_AnimTexStreamer::sub_0b0db70(Unk_AnimTexStreamingInfo* pInfo)
{
    if (pInfo->m_state == 0) {
        if (g_1524a70.field_28->sub_0a495b0(pInfo->m_op, NULL, NULL)) {
            g_1524a70.field_28->ReleaseOp(pInfo->m_op);
            pInfo->m_op = 0;
            if (pInfo->m_fh == 0)
                return false;
            pInfo->m_state = 3;
            return true;
        }
    }
    if (pInfo->m_state == 1) {
        if (g_1524a70.field_28->sub_0a495b0(pInfo->m_op, NULL, NULL)) {
            g_1524a70.field_28->ReleaseOp(pInfo->m_op);
            pInfo->m_op = 0;
            g_1524a70.field_28->CloseAsync(pInfo->m_fh, &pInfo->m_op);
            pInfo->m_state = 2;
        }
    }
    if (pInfo->m_state == 2) {
        if (g_1524a70.field_28->sub_0a495b0(pInfo->m_op, NULL, NULL)) {
            g_1524a70.field_28->ReleaseOp(pInfo->m_op);
            pInfo->m_op = 0;
            return false;
        }
    }
    return true;
}

// @func 0x00b0dca0 sym=_ZN19Unk_AnimTexStreamer13UpdateReadingEP24Unk_AnimTexStreamingInfo
// Completes the pending read, then starts a read of as many frames as are contiguous in the page
// and fit in the 15-frame ring and in the file (the offset wraps to 0 at the end of the file).
// When the ring is full, m_2a0 is cleared.
void Unk_AnimTexStreamer::UpdateReading(Unk_AnimTexStreamingInfo* pInfo)
{
    if (pInfo->m_state == 4) {
        int64_t count = -1;
        int err;
        if (g_1524a70.field_28->sub_0a495b0(pInfo->m_op, &err, &count)) {
            RECON_ASSERT(pInfo->m_lastReadNumFrames > 0, "streamingInfo.m_lastReadNumFrames > 0", s_file,
                         "UpdateReading", 0xd6);
            g_1524a70.field_28->ReleaseOp(pInfo->m_op);
            pInfo->m_op = 0;
            pInfo->m_readFrame += pInfo->m_lastReadNumFrames;
            pInfo->m_lastReadNumFrames = 0;
            pInfo->m_state = 3;
        }
    }
    if (pInfo->m_state != 3)
        return;
    int32_t displayFrame = pInfo->m_displayFrame;
    int32_t readFrame = pInfo->m_readFrame;
    if (readFrame - displayFrame > 14) {
        m_2a0 = false;
        return;
    }
    if (pInfo->m_readOffset >= pInfo->m_fileSize)
        pInfo->m_readOffset = 0;
    uint8_t* pBase = pInfo->m_frames[readFrame % 15];
    uint32_t numFrames = 1;
    while ((uint32_t)(readFrame - displayFrame) + numFrames < 15) {
        if (pInfo->m_frames[(readFrame + numFrames) % 15] != pBase + pInfo->m_frameSizeAligned * numFrames)
            break;
        if (pInfo->m_frameSizeAligned * (numFrames + 1) + pInfo->m_readOffset > pInfo->m_fileSize)
            break;
        ++numFrames;
    }
    g_1524a70.field_28->PreadAsync(pInfo->m_fh, pBase, pInfo->m_readOffset,
                                   pInfo->m_frameSizeAligned * numFrames, &pInfo->m_op, 0, 0);
    pInfo->m_lastReadNumFrames = numFrames;
    pInfo->m_readOffset += numFrames * pInfo->m_frameSizeAligned;
    pInfo->m_state = 4;
}

// @func 0x00b0dec0 sym=_ZN19Unk_AnimTexStreamer11sub_0b0dec0EP24Unk_AnimTexStreamingInfof
// Advances the shown frame by dt (one message per frame, one more on each loop wrap) and creates
// the 2D texture of the newest shown frame as m_pendingTexture (the previous one is released).
void Unk_AnimTexStreamer::sub_0b0dec0(Unk_AnimTexStreamingInfo* pInfo, float dt)
{
    if (pInfo->m_state - 3 > 1)
        return;
    if ((uint32_t)(pInfo->m_readFrame - pInfo->m_displayFrame) < m_minBufferedFrames || m_2a0) {
        sub_0c84610(6);
        sub_0c84a70("Anim Tex: Stalling display - not enough frames buffered!\n");
        return;
    }
    pInfo->m_time += dt;
    if (pInfo->m_time < pInfo->m_frameTime)
        return;
    uint8_t* pFrame = NULL;
    do {
        if (pInfo->m_displayFrame < pInfo->m_readFrame - 1) {
            ++pInfo->m_displayFrame;
            if (pInfo->m_displayFrame % pInfo->m_numFrames == 0)
                sub_0b0e1c0(0x3a8c19ec, pInfo->m_nameId, 0);
            pFrame = pInfo->m_frames[pInfo->m_displayFrame % 15];
            sub_0b0e1c0(0xc9924c1b, pInfo->m_nameId, 1);
        }
        pInfo->m_time -= pInfo->m_frameTime;
    } while (pInfo->m_time >= pInfo->m_frameTime);
    if (pFrame == NULL)
        return;
    Unk_LoadedTexture* pTexture = pInfo->m_texture;
    pTexture->m_28 = (uint64_t)pFrame;
    if (pInfo->m_pendingTexture != NULL) {
        sub_0b01070(g_1820740, pInfo->m_pendingTexture, *(const uint32_t*)sub_09b1f00());
        pInfo->m_pendingTexture = NULL;
    }
    CreateTextureWithSizeLimit(&pInfo->m_pendingTexture, 0x1000, pTexture, 1, 0x48, 0xf, pInfo->m_numMips, 1,
                               pInfo->m_width, pInfo->m_height, pInfo->m_frameSize);
    pTexture->m_28 = 0;
}

// @func 0x00b0e1c0 sym=_ZN19Unk_AnimTexStreamer11sub_0b0e1c0Ejjj
// Queues a message (dropped when 8 are queued).
void Unk_AnimTexStreamer::sub_0b0e1c0(uint32_t msg, uint32_t arg0, uint32_t arg1)
{
    Unk_SpinLockAcquire(&m_msgLock.m_word);
    if (m_numMsgs <= 7) {
        int32_t i = m_numMsgs++;
        m_msgs[i].m_msg = msg;
        m_msgs[i].m_arg0 = arg0;
        m_msgs[i].m_arg1 = arg1;
    }
    Unk_SpinLockRelease(&m_msgLock.m_word);
}

// @func 0x00b0e260
// Called by the texture manager: moves each pending frame texture into its Unk_LoadedTexture,
// updates the view and queues the old texture for release.
void sub_0b0e260(void* pStreamer)
{
    Unk_AnimTexStreamer* self = (Unk_AnimTexStreamer*)pStreamer;
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    for (uint32_t i = 0; i < self->m_numActive; ++i) {
        Unk_AnimTexStreamingInfo* pInfo = &self->m_infos[self->m_active[i]];
        if (pInfo->m_pendingTexture == NULL)
            continue;
        Unk_LoadedTexture* pTexture = pInfo->m_texture;
        void* pOld = pTexture->m_texture;
        pTexture->m_texture = pInfo->m_pendingTexture;
        pInfo->m_pendingTexture = NULL;
        UpdateMap(&pTexture->m_view, pTexture->m_texture);
        sub_0b01070(g_1820740, pOld, *(const uint32_t*)sub_09b1f00());
    }
    Unk_SpinLockRelease(&self->m_lock.m_word);
}

// @func 0x00b0e360 sym=_ZN19Unk_AnimTexStreamer11sub_0b0e360EP17Unk_LoadedTexture
// No callers; a jump to StopPlaybackNoLock.  INFERRED: a wrapper whose callee was not inlined.
void Unk_AnimTexStreamer::sub_0b0e360(Unk_LoadedTexture* pTexture)
{
    StopPlaybackNoLock(pTexture);
}

// @func 0x00b0e370 sym=_ZN19Unk_AnimTexStreamer18StopPlaybackNoLockEP17Unk_LoadedTexture
// Releases the pending frame texture of the texture's stream and requests the stop: an idle
// stream is closed at once, an opening or reading one is flagged (state 1).
void Unk_AnimTexStreamer::StopPlaybackNoLock(Unk_LoadedTexture* pTexture)
{
    int32_t found = -1;
    for (uint32_t i = 0; i < m_numActive; ++i) {
        if (m_infos[m_active[i]].m_texture == pTexture) {
            found = (int32_t)i;
            break;
        }
    }
    if (found == -1)
        return;
    Unk_AnimTexStreamingInfo* pInfo = &m_infos[m_active[found]];
    if (pInfo->m_pendingTexture != NULL) {
        sub_0b01070(g_1820740, pInfo->m_pendingTexture, *(const uint32_t*)sub_09b1f00());
        pInfo->m_pendingTexture = NULL;
    }
    switch (pInfo->m_state) {
    case 0:
    case 4:
        pInfo->m_state = 1;
        break;
    case 1:
    case 2:
        break;
    case 3:
        g_1524a70.field_28->CloseAsync(pInfo->m_fh, &pInfo->m_op);
        pInfo->m_state = 2;
        break;
    default:
        RECON_ASSERTF(false, NULL, s_file, "StopPlaybackNoLock", 0x2c4, "Incorrect animated texture streamer state!");
        break;
    }
}

// @func 0x00b0e4b0 sym=_ZN19Unk_AnimTexStreamer11sub_0b0e4b0Ev
// Called by GameFramePostRenderUpdate: broadcasts the queued messages to the state scripts
// (arguments: name id boxed as type 3, the second word as type 2) and empties the queue.
void Unk_AnimTexStreamer::sub_0b0e4b0()
{
    Unk_SpinLockAcquire(&m_msgLock.m_word);
    for (int64_t i = 0; i < m_numMsgs; ++i) {
        Unk_BoxedValue p0, p1, p2, p3;
        p0.m_type = 3;
        *(uint32_t*)&p0.m_value = m_msgs[i].m_arg0;
        p1.m_type = 2;
        *(uint32_t*)&p1.m_value = m_msgs[i].m_arg1;
        p2.m_type = 0;
        p3.m_type = 0;
        p2.m_value = 0;
        p3.m_value = 0;
        sub_0777390(&g_1642b90, m_msgs[i].m_msg, &p0, &p1, &p2, &p3);
    }
    m_numMsgs = 0;
    Unk_SpinLockRelease(&m_msgLock.m_word);
}

// @func 0x00b0e5b0 sym=_ZN19Unk_AnimTexStreamer11sub_0b0e5b0Ev
// Starts the buffered playback commands whose texture is no longer playing; a command whose
// texture is gone is dropped.  Done commands are replaced by the last one.
void Unk_AnimTexStreamer::sub_0b0e5b0()
{
    for (uint32_t i = 0; i < m_numCmds; ++i) {
        Unk_AnimTexCommand* pCmd = &m_cmds[i];
        Unk_LoadedTexture* pTexture = FindTextureById(g_1820740, pCmd->m_textureUid, false);
        if (pTexture != NULL) {
            if (sub_0b0e7d0(pTexture))
                continue;
            StartPlaybackInternal(pTexture, pCmd->m_fileName, pCmd->m_nameId, pCmd->m_width, pCmd->m_height,
                                  pCmd->m_fps, pCmd->m_numFrames);
        }
        --m_numCmds;
        if (i != m_numCmds) {
            *pCmd = m_cmds[m_numCmds];
            --i;
        }
    }
}

// @func 0x00b0e7d0 sym=_ZNK19Unk_AnimTexStreamer11sub_0b0e7d0EPK17Unk_LoadedTexture
// The texture has an active stream.  Inlined in StartPlayback and sub_0b0e5b0.
bool Unk_AnimTexStreamer::sub_0b0e7d0(const Unk_LoadedTexture* pTexture) const
{
    for (uint32_t i = 0; i < m_numActive; ++i)
        if (m_infos[m_active[i]].m_texture == pTexture)
            return true;
    return false;
}

// @func 0x00b0e810 sym=_ZN19Unk_AnimTexStreamer21StartPlaybackInternalEP17Unk_LoadedTexturePKcjjjfj
// Allocates a stream: frame size from the mip chain of a format 0x48 texture, 15 frame slots
// (128-byte aligned) in up to 3 LoadingHeap pages, then opens the file.
void Unk_AnimTexStreamer::StartPlaybackInternal(Unk_LoadedTexture* pTexture, const char* path, uint32_t nameId,
                                                uint32_t width, uint32_t height, float fps, uint32_t numFrames)
{
    int32_t index = sub_0b0d9e0();
    if (index == -1)
        return;
    uint32_t mipsW = Ats_NumMips(width);
    uint32_t mipsH = Ats_NumMips(height);
    int32_t numMips = (int32_t)(mipsW > mipsH ? mipsW : mipsH);
    Unk_SubResDesc descs[numMips];
    for (int32_t i = 0; i < numMips; ++i) {
        descs[i].m_data = NULL;
        descs[i].m_rowPitch = 0;
        descs[i].m_slicePitch = 0;
    }
    uint32_t frameSize = CreateSubResDescription(descs, 1, numMips, width, height, 0x48, NULL, 0x7fffffff);
    uint32_t frameSizeAligned = (frameSize + 0x7f) & ~0x7fu;

    Unk_AnimTexStreamingInfo* pInfo = &m_infos[index];
    pInfo->m_pages[0] = NULL;
    pInfo->m_pages[1] = NULL;
    pInfo->m_pages[2] = NULL;
    uint8_t* p = NULL;
    uint32_t remaining = 0;
    int32_t currPage = 0;
    for (int i = 0; i < 15; ++i) {
        if (remaining < frameSizeAligned) {
            RECON_ASSERT(frameSizeAligned <= (uint32_t)g_1754d18, "frameSizeAligned <= LoadingHeap::s_PageSize", s_file,
                         "StartPlaybackInternal", 0x254);
            RECON_ASSERT(currPage < 3, "currPage < kMaxNumAllocatedPages", s_file, "StartPlaybackInternal", 0x255);
            p = (uint8_t*)sub_0a4fd40(&g_1754c10);
            pInfo->m_pages[currPage++] = p;
            remaining = (uint32_t)g_1754d18;
        }
        pInfo->m_frames[i] = p;
        p += frameSizeAligned;
        remaining -= frameSizeAligned;
    }
    pInfo->m_displayFrame = 0;
    pInfo->m_readFrame = 1;
    pInfo->m_time = 0.0f;
    pInfo->m_frameTime = 1.0f / (fps + 0.001f);
    pInfo->m_readOffset = 0;
    pInfo->m_lastReadNumFrames = 0;
    pInfo->m_fileSize = frameSize * numFrames;
    pInfo->m_numFrames = numFrames != 0 ? numFrames : 1;
    pInfo->m_frameSize = frameSize;
    pInfo->m_b0 = frameSize;
    pInfo->m_width = width;
    pInfo->m_height = height;
    pInfo->m_numMips = (uint32_t)numMips;
    pInfo->m_frameSizeAligned = frameSizeAligned;
    pInfo->m_nameId = nameId;
    pInfo->m_op = 0;
    pInfo->m_fh = 0;
    pInfo->m_texture = pTexture;
    pInfo->m_state = 0;
    pInfo->m_inUse = true;
    g_1524a70.field_28->OpenAsync(path, &pInfo->m_fh, &pInfo->m_op, 0, 0);
}

// @func 0x00b0eca0 sym=_ZN19Unk_AnimTexStreamer13StartPlaybackEP17Unk_LoadedTexturePKcS3_jjfj
// Starts the stream at once, or (texture already playing) stops the old stream and buffers the
// request.  Sizes above 512 are refused.  The command count is incremented even when an existing
// command of the same texture is overwritten (original behaviour, kept).
void Unk_AnimTexStreamer::StartPlayback(Unk_LoadedTexture* pTexture, const char* path, const char* name,
                                        uint32_t width, uint32_t height, float fps, uint32_t numFrames)
{
    if (width > 0x200 || height > 0x200) {
        sub_0c84610(6);
        sub_0c84a70("Texture too large for animated streaming!\n");
        return;
    }
    uint32_t nameId = StringToStringId(name, true);
    if (!sub_0b0e7d0(pTexture)) {
        StartPlaybackInternal(pTexture, path, nameId, width, height, fps, numFrames);
        return;
    }
    if (m_numCmds == 2) {
        sub_0c84610(6);
        sub_0c84a70("Too many buffered playback commands, ignoring playback of %s\n", path);
        return;
    }
    Unk_SpinLockAcquire(&m_lock.m_word);
    StopPlaybackNoLock(pTexture);
    Unk_SpinLockRelease(&m_lock.m_word);
    uint32_t i;
    for (i = 0; i < m_numCmds; ++i)
        if (m_cmds[i].m_textureUid == pTexture->m_uid)
            break;
    RECON_ASSERT(strlen(path) < 0x80, "strlen(filename) < BufferedPlaybackCommand::kMaxFilenameLength", s_file,
                 "StartPlayback", 0x20b);
    Unk_AnimTexCommand* pCmd = &m_cmds[i];
    strcpy(pCmd->m_fileName, path);
    pCmd->m_nameId = nameId;
    pCmd->m_numFrames = numFrames;
    pCmd->m_fps = fps;
    pCmd->m_textureUid = pTexture->m_uid;
    pCmd->m_width = width;
    pCmd->m_height = height;
    ++m_numCmds;
}

// @func 0x00b0ef00
// Tail of Unk_TextureMgr::Unload: stops the streams of the package's textures.
uint64_t sub_0b0ef00(void* pStreamer, void* a, const void* pList)
{
    (void)a;
    Unk_AnimTexStreamer* self = (Unk_AnimTexStreamer*)pStreamer;
    const Ats_VramItemTable* pTable = (const Ats_VramItemTable*)pList;
    Unk_SpinLockAcquire(&self->m_lock.m_word);
    if (self->m_numActive != 0) {
        for (uint32_t i = 0; i < pTable->m_count; ++i) {
            const Ats_VramEntry* pEntry = pTable->m_items[i];
            if (pEntry->m_20 != 0 || pEntry->m_58 == NULL)
                continue;
            self->StopPlaybackNoLock(pEntry->m_58);
        }
    }
    // UNRESOLVED: the uint64_t return type is the declaration in the texture-mgr.cpp section of
    // unk/render.h (Unload returns it).  The machine code is that of a void function: rax only
    // holds the old lock word (-1) left by the releasing xchg, which is what is returned here.
    __builtin_ia32_sfence();
    return (uint64_t)__sync_lock_test_and_set(&self->m_lock.m_word, (int64_t)0);
}

// @func 0x00b0efc0 sym=_ZN19Unk_AnimTexStreamer11sub_0b0efc0Ev
// Per-frame update (called by the texture manager's update variants): starts buffered commands,
// then updates every active stream; finished streams are freed.
void Unk_AnimTexStreamer::sub_0b0efc0()
{
    Unk_SpinLockAcquire(&m_lock.m_word);
    sub_0b0e5b0();
    for (uint32_t i = 0; i < m_numActive;) {
        int32_t index = m_active[i];
        Unk_AnimTexStreamingInfo* pInfo = &m_infos[index];
        if (!sub_0b0db70(pInfo)) {
            sub_0b0da60(index);
            continue;
        }
        float dt = Ats_FrameDelta();
        UpdateReading(pInfo);
        sub_0b0dec0(pInfo, dt);
        ++i;
    }
    Unk_SpinLockRelease(&m_lock.m_word);
}

// @func 0x00b0f0e0
// First texture of the 'DepthNormal' technique of the material with this id, searched in the
// material tables of all levels; NULL when not found.
Unk_LoadedTexture* FindTextureFromMaterial(uint32_t materialId)
{
    const Unk_LevelMgr* pMgr = g_1524a70.field_48;
    for (Level* const* it = Ats_Levels(pMgr); it != Ats_Levels(pMgr) + Ats_NumLevels(pMgr); ++it) {
        const Level* pLevel = *it;
        const Unk_MaterialTable* pTable = Ats_LevelMaterials(pLevel);
        if (pTable == NULL)
            continue;
        uint64_t numMaterials = pTable->count;
        for (uint64_t i = 0; i < numMaterials; ++i) {
            const Ats_MaterialEntry* pEntry = Ats_GetMaterial(Ats_LevelMaterials(pLevel), i);
            if (pEntry->m_id != materialId)
                continue;
            const Unk_NgenMaterial* pMaterial = pEntry->m_material;
            if (pMaterial == NULL)
                continue;
            for (uint64_t j = 0; j < pMaterial->m_00; ++j) {
                const Unk_NgenMatParam* pPass = pMaterial->m_08 != NULL ? pMaterial->m_08[j] : NULL;
                // The technique is read before the pass is tested (original order).
                const Unk_NgenTechnique* pTech = (const Unk_NgenTechnique*)pPass->m_20;
                const Unk_NgenStringTable* pStrings = pEntry->m_10->m_28;
                uint16_t nameIndex = pTech->m_98->m_00;
                const char* techName = nameIndex < pStrings->m_00 ? pStrings->m_08[nameIndex]
                                                                  : "#OUT_OF_RANGE_INDEX_FOR_STRING_TABLE#";
                int cmp = strcmp(techName, "DepthNormal");
                if (pPass == NULL || cmp != 0)
                    continue;
                void* texInfos[16];
                int32_t numTextures = sub_0b68830(pTech);
                RECON_ASSERT(numTextures < 16, "numTextures < ARRAY_ELEMENT_COUNT(texInfos)", s_file,
                             "FindTextureFromMaterial", 0x313);
                sub_0b68d80(pTech, texInfos);
                if (numTextures > 0)
                    return (Unk_LoadedTexture*)texInfos[0];
            }
        }
    }
    return NULL;
}

// @func 0x00b0f370
// Script 'start-playback-on-material-texture' (its only caller): plays '<data root>/<name>' on
// the DepthNormal texture of a material, if that texture has format 0x48.  The material name
// printed by the messages is "" in this build.
void sub_0b0f370(const char* name, uint32_t width, uint32_t height, uint32_t numFrames, uint32_t materialId,
                 int32_t slot, float fps)
{
    Unk_LoadedTexture* pTexture = FindTextureFromMaterial(materialId);
    if (pTexture == NULL) {
        sub_0c84610(6);
        sub_0c84a70("Couldn't find texture bound to slot %d in material %s\n", slot, "");
        return;
    }
    const Unk_NdgiTexDesc* pDesc =
        sub_0b3fa80(pTexture->m_texture != NULL ? &pTexture->m_texture : &pTexture->m_volume);
    // The machine code tests the top 16 bits of the descriptor's first qword (m_format).
    if (pDesc->m_format != 0x48) {
        sub_0c84610(6);
        sub_0c84a70("Animated stream parameters don't match texture parameters!\n");
        return;
    }
    char path[0x400];
    sprintf(path, "%s/%s", Ats_DataRoot(), name);
    Ats_Streamer()->StartPlayback(pTexture, path, name, width, height, fps, numFrames);
}

// @func 0x00b0f4b0
// Script 'stop-playback-on-material-texture' (its only caller).
void sub_0b0f4b0(uint32_t materialId, int32_t slot)
{
    Unk_LoadedTexture* pTexture = FindTextureFromMaterial(materialId);
    if (pTexture == NULL) {
        sub_0c84610(6);
        sub_0c84a70("Couldn't find texture bound to slot %d in material %s\n", slot, "");
        return;
    }
    Unk_AnimTexStreamer* pStreamer = Ats_Streamer();
    Unk_SpinLockAcquire(&pStreamer->m_lock.m_word);
    pStreamer->StopPlaybackNoLock(pTexture);
    Unk_SpinLockRelease(&pStreamer->m_lock.m_word);
}

// ---- static initialiser (render-1) -------------------------------------------------------------
inline void* operator new(size_t, void* p) noexcept { return p; }

// The streamer object.  Bytes, to match the declaration in unk/render.h [I: size 0x3d8 from the
// class; the original object is the class itself].
uint8_t g_1959840[sizeof(Unk_AnimTexStreamer)] __attribute__((aligned(16)));

// @func 0x00b0f560 sym=_GLOBAL__sub_I_animated_texture_streamer.cpp
// Static initialiser (no callers): the constructor 0xb0d6e0 inlined on g_1959840 [V: the same
// stores, +0x60 .. +0x3d4].
static struct Unk_InitAnimTexStreamer
{
    Unk_InitAnimTexStreamer()
    {
        new (g_1959840) Unk_AnimTexStreamer();
    }
} s_initAnimTexStreamer;
