// shared/src/ndlib/anim/anim-streaming.cpp (TU 1071, 0x9b7a30..0x9bad7b, 67 functions).
// Reconstruction by o55-ndanim-20.  Path from the assert strings.
//
// Streamed animations: an anim too long to keep resident is split into chunks
// ('<name>-chunk-0' is resident, '-chunk-last' optional) that are read on demand from
// '<root>/<pak>animstream<N>/<stream>.stm'.  Unk_AnimStream (one per stream buffer,
// registered in AnimStreamManager g_1724d20, anim-streaming-shared.cpp) keeps the chunk
// list; Unk_AnimStreamLoader (pool of 60, g_1715e78) wraps the asynchronous file
// handle.  Types in unk/anim-layer.h.
//
// Names with image evidence (assert function text): LookupSlotIndex, LoadFirstChunk,
// RequestNextChunk, AcquireStream, Attach (0x9b8d60, C++ name kept sub_09b8d60: it is
// declared and called that way by anim-streaming-shared.cpp), AllocateStream, FreeStream,
// Read, RequestOpen; GetNewStreamLoader and GetStreamLock (anim-stream-manager.h) are
// inlined.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"
#include "unk/startup.h"          // g_1524a70
#include "unk/process.h"          // Unk_1524a70_18
#include "unk/ndlib-io.h"         // Unk_FileSystem, PrefetchFile
#include "unk/corelib-memory.h"   // operator new (size, context)
#include "unk/memory.h"           // spin lock
#include "unk/script.h"           // sub_0be8610
#include "unk/hash.h"             // sub_0c68740
#include "unk/ndlib-util.h"       // sub_0bedc00, sub_0bedd70

#define ANIM_STREAMING_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-streaming.cpp"
#define ANIM_STREAM_MANAGER_H ".\\ndlib/anim/anim-stream-manager.h"

static_assert(sizeof(Unk_AnimStreamLoader) == 0x78, "loader size");

// Game interface object bytes used here (same accessor as package-mgr.cpp).
static inline const uint8_t* GameObj() { return (const uint8_t*)g_1524a70.field_00; }
static inline bool        UseAltRoot()   { return GameObj()[0x2e20] != 0; }   // [V 0x9b8b19]
static inline bool        SkipChecksum() { return GameObj()[0x2e3d] != 0; }   // [V 0x9b86ae] (package-mgr: UseArchives)
static inline const char* AltRoot()  { return (const char*)GameObj() + 0x1598; }
static inline const char* DataRoot() { return (const char*)GameObj() + 0x1998; }
static inline const char* PakRoot()  { return (const char*)GameObj() + 0x2e22; }

// The chunk id is the anim id continued with the suffix.  [V 0x9b7dc9]
static inline Unk_9f99e0_Entry* FindChunkAnim(const Unk_9f99e0_Entry* pAnim, uint32_t id, const char* suffix)
{
    uint32_t name = sub_0be8610(id, suffix, true);
    return sub_09d7100(pAnim->m_skelId, pAnim->field_28->field_04, name, true);
}

// anim-stream-manager.h (inlined).
static inline Unk_AnimStreamLock* GetStreamLock(uint32_t index)
{
    RECON_ASSERT(index < AnimStreamManager::kMaxAnimStreams, "index < kMaxAnimStreams",
                 ANIM_STREAM_MANAGER_H, "GetStreamLock", 0x28);
    return &g_1724d20.m_locks[index];
}

// @func 0x009b7a30 sym=_ZL11sub_09b7a30PcmPKcz
// @func 0x009b7af0 sym=_ZL11sub_09b7af0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b7a30, sub_09b7af0)

// @func 0x009b7c10
// Slot whose anim list holds animId (last match); *pOut gets the stream index of the entry.
int32_t Unk_AnimStream::LookupSlotIndex(uint32_t animId, int32_t* pOut)
{
    RECON_ASSERT(m_pStreamBuffer, "m_pStreamBuffer", ANIM_STREAMING_FILE, "LookupSlotIndex", 0x1ea);
    RECON_ASSERT(m_pStreamBuffer->m_ppAnimList, "m_pStreamBuffer->m_ppAnimList", ANIM_STREAMING_FILE, "LookupSlotIndex", 0x1eb);
    RECON_ASSERT(m_pStreamBuffer->m_pNumAnims, "m_pStreamBuffer->m_pNumAnims", ANIM_STREAMING_FILE, "LookupSlotIndex", 0x1ec);

    int32_t slot = -1;
    int32_t value = -1;
    for (uint32_t i = 0; i < m_numSlots; i++) {
        uint32_t numAnims = m_pStreamBuffer->m_pNumAnims[i];
        for (uint32_t j = 0; j < numAnims; j++) {
            if (m_pStreamBuffer->m_ppAnimList[i][j] == animId) {
                value = m_pStreamBuffer->m_10[i][j];
                slot = i;
                break;
            }
        }
    }
    if (pOut)
        *pOut = value;
    return slot;
}

// @func 0x009b7d60
bool Unk_AnimStream::LoadFirstChunk(int32_t slot)
{
    const Unk_9f99e0_Entry* pHeader = (const Unk_9f99e0_Entry*)m_28[slot];
    RECON_ASSERT(pHeader, "pHeader", ANIM_STREAMING_FILE, "LoadFirstChunk", 0x20e);

    Unk_9f99e0_Entry* pChunk = FindChunkAnim(pHeader, m_08[slot], "-chunk-0");
    if (!pChunk)
        return false;

    m_40->m_00 = 0;
    m_40->m_04 = 0.0f;
    float chunkFrames = sub_09dc0a0(pChunk->field_28, 1.0f);
    float animFrames = sub_09dc0a0(pHeader->field_28, 1.0f);
    float end = chunkFrames / animFrames;
    m_40->m_08 = (1.0f < end) ? 1.0f : end;
    m_40->m_10 = NULL;
    m_40->m_18[slot] = pChunk;
    if (m_40->m_08 == 1.0f)
        m_40->m_08 = 1.0001f;
    return true;
}

// @func 0x009b7e90
// Chunk number at the phase, at least 1.  The header search has no bound.
uint32_t Unk_AnimStream::sub_09b7e90(float phase)
{
    uint32_t i = 0;
    const Unk_9f99e0_Entry* pHeader;
    while (!(pHeader = (const Unk_9f99e0_Entry*)m_28[i++]))
        ;
    uint32_t frame = (uint32_t)(sub_09dc0a0(pHeader->field_28, 1.0f) * phase);
    uint32_t chunk = frame / m_pStreamBuffer->m_18;
    return chunk == 0 ? 1 : chunk;
}

// @func 0x009b7f00
const void* Unk_AnimStream::sub_09b7f00() const
{
    for (uint32_t i = 0; i < m_numSlots; i++) {
        if (m_28[i])
            return m_28[i];
    }
    return NULL;
}

// @func 0x009b7f30
// Drops loaded chunks the phase has moved past (or beyond the next one); restarts the
// stream when the phase went back before the oldest loaded chunk.
void Unk_AnimStream::sub_09b7f30(float phase)
{
    uint32_t keep = sub_09b7e90(phase) + 1;
    if (sub_09b80d0() >= 2 && sub_09b8120() > phase) {
        m_numChunks = 1;
        m_54 = 0;
        sub_09b8170();
        return;
    }

    for (int32_t i = 1; i < m_numChunks; i++) {
        if (phase > m_40[i].m_08 || m_40[i].m_00 > keep) {
            Unk_AnimStreamChunk tmp = m_40[i];
            m_40[i] = m_40[m_numChunks - 1];
            m_40[m_numChunks - 1] = tmp;
            m_numChunks--;
            i--;
        }
    }
}

// @func 0x009b80d0
int32_t Unk_AnimStream::sub_09b80d0() const
{
    int32_t lowest = -1;
    for (int32_t i = 1; i < m_numChunks; i++) {
        uint32_t chunk = m_40[i].m_00;
        if (lowest == -1 || chunk < (uint32_t)lowest)
            lowest = chunk;
    }
    return lowest;
}

// @func 0x009b8120
float Unk_AnimStream::sub_09b8120() const
{
    int32_t lowest = -1;
    float phase = 0.0f;
    for (int32_t i = 1; i < m_numChunks; i++) {
        uint32_t chunk = m_40[i].m_00;
        if (lowest == -1 || chunk < (uint32_t)lowest) {
            phase = m_40[i].m_04;
            lowest = chunk;
        }
    }
    return phase;
}

// @func 0x009b8170
void Unk_AnimStream::sub_09b8170()
{
    Unk_AnimStreamLoader* pLoader = m_pStreamLoader;
    if (pLoader) {
        pLoader->vf18();
        pLoader->vf38();
        m_pStreamLoader = NULL;
    }
}

// @func 0x009b81b0
// Points every slot of chunk chunkIndex at its data: a 0x10-byte header, then the
// slots back to back.
void Unk_AnimStream::sub_09b81b0(uint32_t chunkIndex, uint32_t chunkNum)
{
    uint32_t offset = 0x10;
    for (uint64_t i = 0; i < m_pStreamBuffer->m_40[m_10]; i++) {
        m_40[chunkIndex].m_18[i] = m_40[chunkIndex].m_10 + offset;
        offset += m_pStreamBuffer->m_30[i][m_18[i]][chunkNum - 1];
    }
}

// @func 0x009b8230
int32_t Unk_AnimStream::sub_09b8230()
{
    int32_t total = 0;
    uint32_t numChunks = m_pStreamBuffer->m_20[m_10];
    for (uint64_t i = 0; i < numChunks; i++)
        total += sub_09b82b0(i + 1);
    return total;
}

// @func 0x009b82b0
int32_t Unk_AnimStream::sub_09b82b0(int32_t chunkNum)
{
    int32_t size = 0;
    for (uint32_t i = 0; i < m_pStreamBuffer->m_40[m_10]; i++)
        size += m_pStreamBuffer->m_30[i][m_18[i]][chunkNum - 1];
    return size;
}

// @func 0x009b8300
int32_t Unk_AnimStream::sub_09b8300(int32_t chunkNum)
{
    int32_t offset = 0;
    for (int32_t i = 1; i < chunkNum; i++)
        offset += sub_09b82b0(i);
    return offset;
}

// @func 0x009b8380
// Opens the stream file, then reads the chunk the phase needs (at most two beyond the
// first), checks it, and links its per-slot anims.
void Unk_AnimStream::RequestNextChunk(float phase)
{
    if (m_10 == -1)
        return;

    const Unk_9f99e0_Entry* pHeader = (const Unk_9f99e0_Entry*)sub_09b7f00();
    if (m_54 == m_pStreamBuffer->m_20[m_10]) {
        sub_09b8170();
        m_54 = 0;
        return;
    }

    if (!m_pStreamLoader)
        AcquireStream();

    if (!m_pStreamLoader->vf48()) {
        int32_t err;
        if (!m_pStreamLoader->RequestOpen(m_pStreamBuffer->m_38[m_10], &err))
            sub_09b8170();
        return;
    }

    // INFERRED: unsigned compare (ja) of the signed count.
    if ((uint32_t)m_numChunks > 2u)
        return;

    int32_t chunkNum = m_54 + 1;
    float frames = sub_09dc0a0(pHeader->field_28, 1.0f);
    int32_t wanted = (int32_t)(frames * phase / (float)m_pStreamBuffer->m_18);
    if (wanted >= chunkNum)
        chunkNum = wanted;
    int32_t size = sub_09b82b0(chunkNum);
    int32_t offset = sub_09b8300(chunkNum);

    int32_t err;
    if (!m_pStreamLoader->Read(m_40[m_numChunks].m_10, offset, size, &err, m_pStreamBuffer->m_38[m_10])) {
        if (err > 0) {
            sub_0bedc00("Anim stream %s read error: reload actors to fix (%s) size %d\n",
                        m_pStreamBuffer->m_38[m_10], sub_0c86840(&err), size);
            m_numChunks = 1;
            m_54 = 0;
            sub_09b8170();
        }
        return;
    }

    sub_09b81b0(m_numChunks, chunkNum);
    const Unk_9f99e0_Entry* pArtItemAnim = NULL;
    for (uint32_t i = 0; i < m_pStreamBuffer->m_40[m_10]; i++) {
        uint8_t* pData = (uint8_t*)m_40[m_numChunks].m_18[i];
        if (!SkipChecksum()) {
            int32_t len = m_pStreamBuffer->m_30[i][m_18[i]][chunkNum - 1] - 0x10;
            if (sub_0c68740(pData, len, 0) != *(const uint32_t*)(pData - 0x10))
                goto changed;
        }
        {
            Unk_ResItem* items[100];
            int64_t numItems;
            if (!sub_0a4f970((Unk_PakHdr*)pData, (int64_t)size, items, 100, &numItems))
                goto changed;
            // INFERRED: the item found by its type id is the chunk's anim header.
            Unk_ResItem* pFound = NULL;
            for (int64_t k = 0; k < numItems; k++) {
                if (items[k]->field_1c == 0x6d1fbc6e)
                    pFound = items[k];
            }
            pArtItemAnim = (const Unk_9f99e0_Entry*)pFound;
            RECON_ASSERT(pArtItemAnim != NULL, "pArtItemAnim != NULL", ANIM_STREAMING_FILE, "RequestNextChunk", 0x31d);
            m_40[m_numChunks].m_18[i] = (void*)pArtItemAnim;
        }
    }

    {
        float animFrames = sub_09dc0a0(pHeader->field_28, 1.0f);
        float start = (float)chunkNum * (float)m_pStreamBuffer->m_18;
        // Original behaviour: reads the anim of the last slot (NULL when there is none).
        float chunkFrames = sub_09dc0a0(pArtItemAnim->field_28, 1.0f);
        Unk_AnimStreamChunk* pChunk = &m_40[m_numChunks];
        pChunk->m_00 = chunkNum;
        pChunk->m_04 = start / animFrames;
        float end = (start + chunkFrames) / animFrames;
        end = (1.0f < end) ? 1.0f : end;
        pChunk->m_08 = (end == 1.0f) ? 1.0001f : end;
        m_numChunks = m_numChunks + 1;
        m_54 = chunkNum;
        return;
    }

changed:
    sub_0bedc00("Anim stream %s changed!  Reload actors to fix. (size %d)\n", m_pStreamBuffer->m_38[m_10], size);
    m_numChunks = 1;
    m_54 = 0;
    m_50 = 1;
    sub_09b8170();
}

// anim-streaming.cpp GetNewStreamLoader (inlined into AcquireStream, line 0x1ba).
static inline Unk_AnimStreamLoader* GetNewStreamLoader()
{
    for (int32_t i = 0; i < 60; i++) {
        Unk_AnimStreamLoader* pLoader = &g_1715e78[i];
        if (!pLoader->vf28() && !pLoader->vf40()) {
            pLoader->vf30();
            return pLoader;
        }
    }
    RECON_ASSERT(false, "false", ANIM_STREAMING_FILE, "GetNewStreamLoader", 0x1ba);
    return NULL;
}

// @func 0x009b8940
void Unk_AnimStream::AcquireStream()
{
    RECON_ASSERT(m_pStreamLoader == NULL, "m_pStreamLoader == NULL", ANIM_STREAMING_FILE, "AcquireStream", 0x3a4);
    sub_09b8170();
    m_pStreamLoader = GetNewStreamLoader();
}

// @func 0x009b8a40
bool Unk_AnimStream::sub_09b8a40(float phase) const
{
    for (int32_t i = 0; i < m_numChunks; i++) {
        if (phase >= m_40[i].m_04 && phase < m_40[i].m_08)
            return true;
    }
    return false;
}

// @func 0x009b8a90
void Unk_AnimStream::sub_09b8a90()
{
    m_desiredPhase = 0.0f;
    m_numChunks = 1;
    m_54 = 0;
}

// @func 0x009b8ab0
void Unk_AnimStream::sub_09b8ab0(Unk_AnimStreamBuffer* pBuffer)
{
    m_pStreamBuffer = pBuffer;
    for (uint32_t i = 0; i < m_numSlots; i++)
        m_28[i] = NULL;
    m_58 = 0;
    m_desiredPhase = 0.0f;
    m_10 = -1;
    m_pStreamLoader = NULL;
}

// @func 0x009b8b00
void Unk_AnimStream::sub_09b8b00(int32_t streamIndex, char* pPath)
{
    const char* pName = m_pStreamBuffer->m_38[streamIndex];
    sprintf(pPath, "%s/%sanimstream%d/%s.stm", UseAltRoot() ? AltRoot() : DataRoot(), PakRoot(),
            g_1524a70.field_c0, pName);
}

// @func 0x009b8b60
// Number of stream files: highest stream index of any entry plus one.
int32_t Unk_AnimStream::sub_09b8b60()
{
    int32_t count = 0;
    for (uint64_t i = 0; i < m_numSlots; i++) {
        uint32_t numAnims = m_pStreamBuffer->m_pNumAnims[i];
        const int32_t* pStreams = m_pStreamBuffer->m_10[i];
        for (uint64_t j = 0; j < numAnims; j++) {
            int32_t n = pStreams[j] + 1;
            if (count < n)
                count = n;
        }
    }
    return count;
}

// @func 0x009b8c80
void Unk_AnimStream::sub_09b8c80()
{
    Unk_AnimStreamLoader* pLoader = m_pStreamLoader;
    if (pLoader) {
        pLoader->vf20();
        pLoader->vf38();
        m_pStreamLoader = NULL;
    }
    for (uint32_t i = 0; i < m_numSlots; i++)
        m_28[i] = NULL;
}

// The pool behind g_1715e78 (allocated whole by the scalar operator new).
struct Unk_AnimStreamLoaderPool   // file-local [I]
{
    Unk_AnimStreamLoader m_loaders[60];
};

inline Unk_AnimStreamLoader::Unk_AnimStreamLoader()
{
    m_fileHandle = 0;
    m_fileOpenOp = 0;
    m_fileCloseOp = 0;
    m_fileReadOp = 0;
    m_fileStatOp = 0;
    m_1c = false;
    m_inUse = false;
    m_74 = -1;
}

// @func 0x009b8ce0
void sub_09b8ce0()
{
    Unk_AllocContext ctx = { 5 };
    g_1715e78 = (new (&ctx) Unk_AnimStreamLoaderPool)->m_loaders;
}

// @func 0x009b8d60
// Attach [N]: makes pAnim the header of its slot, switching the stream to the anim's
// stream file when needed, and loads chunk 0.
bool Unk_AnimStream::sub_09b8d60(uint32_t animId, const void* pAnim)
{
    Unk_AnimStreamLock* pLock = GetStreamLock(m_5c);
    Unk_SpinLockAcquire(&pLock->m.m_word);

    int32_t selectedStream = -1;
    int32_t slot = LookupSlotIndex(animId, &selectedStream);
    RECON_ASSERT(slot != -1, "slot != -1", ANIM_STREAMING_FILE, "Attach", 0x3b3);
    RECON_ASSERT(selectedStream != -1, "selectedStream != -1", ANIM_STREAMING_FILE, "Attach", 0x3b4);

    for (uint64_t i = 0; i < m_numSlots; i++) {
        m_08[i] = 0;
        m_18[i] = -1;
        for (uint64_t j = 0; j < m_pStreamBuffer->m_pNumAnims[i]; j++) {
            if (m_pStreamBuffer->m_10[i][j] == selectedStream) {
                m_08[i] = m_pStreamBuffer->m_ppAnimList[i][j];
                m_18[i] = j;
            }
        }
    }

    const Unk_9f99e0_Entry* pArtItemAnim = (const Unk_9f99e0_Entry*)pAnim;
    RECON_ASSERT(pArtItemAnim, "pArtItemAnim", ANIM_STREAMING_FILE, "Attach", 0x3ce);
    m_28[slot] = pAnim;
    if (selectedStream != m_10) {
        m_10 = selectedStream;
        m_54 = 0;
        m_desiredPhase = 0.0f;
        m_numChunks = 1;
        m_50 = 0;
        sub_09b8170();
        for (uint64_t i = 0; i < m_numSlots; i++)
            m_28[i] = NULL;
        m_28[slot] = pAnim;

        uint32_t frame = g_1524a70.field_18->field_28;
        if (frame == m_58)
            sub_0bedd70("Anim stream %s played simultaneously with another stream in the same pak!\n",
                        pArtItemAnim->field_00);
        m_58 = frame;
        for (uint64_t i = 0; i < m_numSlots; i++)
            m_40->m_18[i] = NULL;
    }

    bool ok = true;
    if (!LoadFirstChunk(slot)) {
        sub_0bedd70("Anim stream %s skel err, rebuild stream or actor!\n", pArtItemAnim->field_00);
        ok = false;
        m_50 = 1;
    }
    Unk_SpinLockRelease(&pLock->m.m_word);
    return ok;
}

// @func 0x009b9090
bool Unk_AnimStream::sub_09b9090(uint32_t animId)
{
    for (uint64_t i = 0; i < m_numSlots; i++) {
        uint32_t numAnims = m_pStreamBuffer->m_pNumAnims[i];
        for (uint64_t j = 0; j < numAnims; j++) {
            if (m_pStreamBuffer->m_ppAnimList[i][j] == animId)
                return true;
        }
    }
    return false;
}

// @func 0x009b90e0
void Unk_AnimStream::sub_09b90e0(float phase)
{
    if (m_desiredPhase != phase)
        m_desiredPhase = phase;
}

// @func 0x009b9100
void Unk_AnimStream::sub_09b9100()
{
    Unk_AnimStreamLock* pLock = GetStreamLock(m_5c);
    Unk_SpinLockAcquire(&pLock->m.m_word);
    for (uint64_t i = 0; i < m_numSlots; i++)
        m_28[i] = NULL;
    Unk_SpinLockRelease(&pLock->m.m_word);
}

// @func 0x009b91e0
void Unk_AnimStream::sub_09b91e0()
{
    if (m_pStreamLoader)
        m_pStreamLoader->vf08();
    if (!sub_09b7f00())
        return;
    if (m_10 == -1 || m_50 == 1)
        return;
    if (m_pStreamLoader && !m_pStreamLoader->vf00())
        sub_09b7f30(m_desiredPhase);
    RequestNextChunk(m_desiredPhase);
}

// @func 0x009b9270
void* Unk_AnimStream::sub_09b9270(uint32_t animId)
{
    for (uint64_t i = 0; i < m_pStreamBuffer->m_40[m_10]; i++) {
        if (m_08[i] == animId) {
            for (int32_t c = 0; c < m_numChunks; c++) {
                if (m_desiredPhase >= m_40[c].m_04 && m_desiredPhase < m_40[c].m_08)
                    return m_40[c].m_18[i];
            }
            if (m_numChunks > 0)
                return m_40[0].m_18[i];
        }
    }
    return NULL;
}

// @func 0x009b9310
const char* Unk_AnimStream::sub_09b9310() const
{
    if (m_10 == -1)
        return NULL;
    return m_pStreamBuffer->m_38[m_10];
}

// @func 0x009b9330
bool Unk_AnimStream::sub_09b9330(const void* pEntry) const
{
    if (m_10 == -1)
        return false;
    for (int32_t c = 0; c < m_numChunks; c++) {
        for (uint64_t i = 0; i < m_pStreamBuffer->m_40[m_10]; i++) {
            if (m_40[c].m_18[i] == pEntry)
                return true;
        }
    }
    return false;
}

// @func 0x009b93d0
Unk_9f99e0_Entry* Unk_AnimStream::sub_09b93d0(const Unk_9f99e0_Entry* pEntry)
{
    for (int32_t c = 0; c < m_numChunks; c++) {
        for (uint64_t i = 0; i < m_pStreamBuffer->m_40[m_10]; i++) {
            if (m_40[c].m_18[i] == pEntry)
                return sub_09d7100(pEntry->m_skelId, pEntry->field_28->field_04, m_08[i], true);
        }
    }
    return NULL;
}

// @func 0x009b9480
float Unk_AnimStream::sub_09b9480() const
{
    for (int32_t c = 0; c < m_numChunks; c++) {
        float start = m_40[c].m_04;
        if (m_desiredPhase >= start && m_desiredPhase < m_40[c].m_08)
            return (m_desiredPhase - start) / (m_40[c].m_08 - start);
    }
    return 0.0f;
}

// @func 0x009b94d0
bool Unk_AnimStream::sub_09b94d0() const
{
    return sub_09b80d0() != -1;
}

// @func 0x009b9520
Unk_AnimStream* AnimStreamManager::sub_09b9520(const void* pEntry)
{
    for (int32_t i = 0; i < m_numStreams; i++) {
        Unk_AnimStream* pStream = m_pStreams[i];
        if (pStream->sub_09b9330(pEntry))
            return pStream;
    }
    return NULL;
}

// @func 0x009b95c0
void AnimStreamManager::sub_09b95c0()
{
    for (int32_t i = 0; i < m_numStreams; i++)
        m_pStreams[i]->sub_09b8c80();
}

// @func 0x009b9650
void AnimStreamManager::sub_09b9650()
{
    for (int32_t i = 0; i < m_numStreams; i++)
        m_pStreams[i]->sub_09b8a90();
}

// @func 0x009b9690
void AnimStreamManager::sub_09b9690()
{
    for (int32_t i = 0; i < m_numStreams; i++)
        m_pStreams[i]->sub_09b91e0();
}

// @func 0x009b9760
void AnimStreamManager::sub_09b9760()
{
    for (int32_t i = 0; i < m_numStreams; i++)
        m_pStreams[i]->sub_09b9100();
}

// @func 0x009b9870
Unk_AnimStream* AnimStreamManager::AllocateStream(Unk_AnimStreamBuffer* pBuffer)
{
    RECON_ASSERT(m_numStreams < AnimStreamManager::kMaxAnimStreams,
                 "m_numStreams < AnimStreamManager::kMaxAnimStreams", ANIM_STREAMING_FILE, "AllocateStream", 0x4f7);
    m_pStreams[m_numStreams] = pBuffer->m_48;
    int32_t index = m_numStreams;
    m_pStreams[index]->sub_09b8ab0(pBuffer);
    m_pStreams[index]->m_5c = index;
    __atomic_store_n(&m_locks[index].m.m_word, (int64_t)0, __ATOMIC_SEQ_CST);
    return m_pStreams[m_numStreams++];
}

// @func 0x009b9940
void AnimStreamManager::FreeStream(Unk_AnimStreamBuffer* pBuffer)
{
    Unk_AnimStream* pStream = pBuffer->m_48;
    for (int32_t i = 0; i < m_numStreams; i++) {
        if (m_pStreams[i] == pStream) {
            pStream->sub_09b8170();
            m_pStreams[i] = m_pStreams[m_numStreams - 1];
            m_numStreams--;
            return;
        }
    }
    RECON_ASSERTF(false, "false", ANIM_STREAMING_FILE, "FreeStream", 0x511,
                  "Tried to free a stream that wasn't allocated.  Talk to a programmer.");
}

// @func 0x009b9a10
// Registers the buffer's stream and prefetches all of its stream files.
void sub_09b9a10(Unk_AnimStreamBuffer* pBuffer)
{
    Unk_AnimStream* pStream = g_1724d20.AllocateStream(pBuffer);
    for (int64_t i = 0; i < pStream->sub_09b8b60(); i++) {
        char path[256];
        pStream->sub_09b8b00((int32_t)i, path);
        PrefetchFile(g_1524a70.field_30, path, 2, 1, true);
    }
}

// @func 0x009b9ca0
void sub_09b9ca0(Unk_AnimStreamBuffer* pBuffer)
{
    g_1724d20.FreeStream(pBuffer);
}

// @func 0x009b9cc0
// Sets the phase of the anim's stream (nothing to do at the end when a '-chunk-last'
// anim exists).
void sub_09b9cc0(Unk_9f99e0_Entry* pAnim, uint32_t id, float phase)
{
    if (phase == 1.0f && FindChunkAnim(pAnim, id, "-chunk-last"))
        return;
    Unk_AnimStream* pStream = g_1724d20.sub_09d8b10(pAnim, id, true, true, true, true);
    if (pStream)
        pStream->sub_09b90e0(phase);
}

// @func 0x009b9d70
float sub_09b9d70(const void* pEntry)
{
    Unk_AnimStream* pStream = g_1724d20.sub_09b9520(pEntry);
    if (pStream)
        return pStream->GetRealPhase();
    return 0.0f;
}

// @func 0x009b9e20
Unk_9f99e0_Entry* sub_09b9e20(const Unk_9f99e0_Entry* pEntry)
{
    Unk_AnimStream* pStream = g_1724d20.sub_09b9520(pEntry);
    if (pStream)
        return pStream->sub_09b93d0(pEntry);
    return NULL;
}

// @func 0x009b9f00
// Per frame: frees finished seek-ahead reads, closes idle loaders, updates the streams.
void sub_09b9f00()
{
    for (int32_t i = 0; i < 32; i++) {
        if (g_1715e80[i] && g_1743038.sub_0a495b0(g_1715e80[i], NULL, NULL)) {
            g_1743038.ReleaseOp(g_1715e80[i]);
            g_1715e80[i] = 0;
        }
    }
    Unk_AnimStreamLoader* pLoaders = g_1715e78;
    if (pLoaders) {
        for (int32_t i = 0; i < 60; i++) {
            if (!pLoaders[i].vf28())
                pLoaders[i].vf18();
        }
    }
    g_1724d20.sub_09b9690();
}

// @func 0x009b9fb0
void sub_09b9fb0()
{
    g_1724d20.sub_09b9650();
}

// @func 0x009ba000
Unk_9f99e0_Entry* sub_09ba000(Unk_9f99e0_Entry* pAnim, uint32_t id, float phase)
{
    if (phase == 1.0f) {
        Unk_9f99e0_Entry* pLast = FindChunkAnim(pAnim, id, "-chunk-last");
        if (pLast)
            return pLast;
    }
    Unk_AnimStream* pStream = g_1724d20.sub_09d8b10(pAnim, id, false, true, true, true);
    if (!pStream)
        return FindChunkAnim(pAnim, id, "-chunk-0");
    return (Unk_9f99e0_Entry*)pStream->sub_09b9270(id);
}

// @func 0x009ba150
// sub_09ba000 without adding the anim to a stream.
Unk_9f99e0_Entry* sub_09ba150(Unk_9f99e0_Entry* pAnim, uint32_t id, float phase)
{
    if (phase == 1.0f) {
        Unk_9f99e0_Entry* pLast = FindChunkAnim(pAnim, id, "-chunk-last");
        if (pLast)
            return pLast;
    }
    Unk_AnimStream* pStream = g_1724d20.sub_09d8b10(pAnim, id, false, false, true, true);
    if (!pStream)
        return FindChunkAnim(pAnim, id, "-chunk-0");
    return (Unk_9f99e0_Entry*)pStream->sub_09b9270(id);
}

// @func 0x009ba290
Unk_9f99e0_Entry* sub_09ba290(Unk_9f99e0_Entry* pAnim, uint32_t id)
{
    return FindChunkAnim(pAnim, id, "-chunk-0");
}

// @func 0x009ba2d0
void sub_09ba2d0(Unk_9f99e0_Entry* pAnim, uint32_t id)
{
    Unk_AnimStream* pStream = g_1724d20.sub_09d8b10(pAnim, id, false, true, true, true);
    if (pStream)
        pStream->sub_09b8a90();
}

// @func 0x009ba330
float sub_09ba330(Unk_9f99e0_Entry* pAnim, uint32_t id, float phase)
{
    if (phase == 1.0f)
        return 1.0f;
    Unk_AnimStream* pStream = g_1724d20.sub_09d8b10(pAnim, id, false, true, true, true);
    if (!pStream)
        return 0.0f;
    return pStream->sub_09b9480();
}

// @func 0x009ba3d0
float sub_09ba3d0(Unk_9f99e0_Entry* pAnim, uint32_t id, float phase)
{
    Unk_AnimStream* pStream = g_1724d20.sub_09d8b10(pAnim, id, false, true, true, true);
    if (!pStream)
        return 0.0f;
    return pStream->sub_09b8a40(phase) ? 1.0f : 0.0f;
}

// @func 0x009ba470
void sub_09ba470()
{
    g_1724d20.sub_09b95c0();
}

// @func 0x009ba500
void sub_09ba500()
{
    g_1724d20.sub_09b9760();
}

// ---------------------------------------------------------------------------
// Unk_AnimStreamLoader (vt_14ea858)
// ---------------------------------------------------------------------------

static inline Unk_FileSystem* FileSystem() { return g_1524a70.field_28; }

// @func 0x009ba510
bool Unk_AnimStreamLoader::vf00() const
{
    return m_fileReadOp != 0;
}

// @func 0x009ba520
int64_t Unk_AnimStreamLoader::vf08()
{
    if (m_fileStatOp) {
        int32_t err;
        if (FileSystem()->sub_0a495b0(m_fileStatOp, &err, NULL)) {
            FileSystem()->ReleaseOp(m_fileStatOp);
            m_fileStatOp = 0;
        }
    }
    if (m_fileHandle != 0 && m_fileOpenOp == 0 && m_fileStatOp == 0)
        return m_stat.field_00;
    return -1;
}

// @func 0x009ba590
// Starts the read (returns false) or, once it is done, returns whether the expected size
// arrived.  Also queues one-byte reads further into the file (seek-ahead [I]).
bool Unk_AnimStreamLoader::Read(void* pBuf, int32_t offset, int32_t size, int32_t* pErr, const char* pName)
{
    (void)pName;
    *pErr = 0;
    if (m_fileReadOp) {
        int64_t count;
        int32_t err;
        if (!FileSystem()->sub_0a495b0(m_fileReadOp, &err, &count))
            return false;
        FileSystem()->ReleaseOp(m_fileReadOp);
        m_fileReadOp = 0;
        if (err <= 0 && m_74 == count) {
            bool ok = m_74 == size;
            m_74 = -1;
            return ok;
        }
        *pErr = (count == size) ? err : 0xcf10002;
        m_74 = -1;
        return false;
    }

    RECON_ASSERT(m_fileCloseOp == 0 && m_fileOpenOp == 0 && m_fileHandle != 0,
                 "m_fileCloseOp == NULL && m_fileOpenOp == NULL && m_fileHandle != NULL",
                 ANIM_STREAMING_FILE, "Read", 0xa0);
    FileSystem()->PreadAsync(m_fileHandle, pBuf, offset, size, &m_fileReadOp, 0, 2);
    const char* pPath = NULL;
    if (FileSystem()->sub_0a49740(m_fileHandle, &pPath) == 0) {
        if (offset == 0) {
            for (int64_t k = 1; k < 32; k++) {
                for (int64_t i = 0; i < 32; i++) {
                    if (g_1715e80[i] == 0) {
                        g_1715e80[i] = 1;
                        FileSystem()->PreadAsync(m_fileHandle, g_1715f00, k << 19, 1, &g_1715e80[i], 0, (uint8_t)-2);
                        break;
                    }
                }
            }
        } else {
            for (int64_t i = 0; i < 32; i++) {
                if (g_1715e80[i] == 0) {
                    g_1715e80[i] = 1;
                    FileSystem()->PreadAsync(m_fileHandle, g_1715f00, ((int64_t)offset + 0x107ffff) & ~(int64_t)0x7ffff,
                                             1, &g_1715e80[i], 0, (uint8_t)-2);
                    break;
                }
            }
        }
    }
    m_74 = size;
    return false;
}

// @func 0x009ba830
// Frees finished ops and starts closing the file when nothing is pending.
void Unk_AnimStreamLoader::vf18()
{
    if (m_fileOpenOp && FileSystem()->sub_0a495b0(m_fileOpenOp, NULL, NULL)) {
        FileSystem()->ReleaseOp(m_fileOpenOp);
        m_fileOpenOp = 0;
    }
    if (m_fileStatOp && FileSystem()->sub_0a495b0(m_fileStatOp, NULL, NULL)) {
        FileSystem()->ReleaseOp(m_fileStatOp);
        m_fileStatOp = 0;
    }
    if (m_fileReadOp && FileSystem()->sub_0a495b0(m_fileReadOp, NULL, NULL)) {
        FileSystem()->ReleaseOp(m_fileReadOp);
        m_fileReadOp = 0;
    }
    if (m_fileCloseOp && FileSystem()->sub_0a495b0(m_fileCloseOp, NULL, NULL)) {
        FileSystem()->ReleaseOp(m_fileCloseOp);
        m_fileCloseOp = 0;
        m_fileHandle = 0;
    }
    if (m_fileHandle && !m_fileCloseOp && !m_fileOpenOp && !m_fileReadOp && !m_fileStatOp)
        FileSystem()->CloseAsync(m_fileHandle, &m_fileCloseOp);
    m_1c = false;
}

// @func 0x009ba950
// Waits for every op, then closes the file synchronously.  The handle is not cleared
// (original behaviour).
void Unk_AnimStreamLoader::vf20()
{
    if (m_fileOpenOp) {
        while (!FileSystem()->sub_0a495b0(m_fileOpenOp, NULL, NULL))
            sub_0c823f0(1);
        FileSystem()->ReleaseOp(m_fileOpenOp);
        m_fileOpenOp = 0;
        m_74 = -1;
    }
    if (m_fileStatOp) {
        while (!FileSystem()->sub_0a495b0(m_fileStatOp, NULL, NULL))
            sub_0c823f0(1);
        FileSystem()->ReleaseOp(m_fileStatOp);
        m_fileStatOp = 0;
        m_74 = -1;
    }
    if (m_fileReadOp) {
        while (!FileSystem()->sub_0a495b0(m_fileReadOp, NULL, NULL))
            sub_0c823f0(1);
        FileSystem()->ReleaseOp(m_fileReadOp);
        m_fileReadOp = 0;
        m_74 = -1;
    }
    if (m_fileCloseOp) {
        while (!FileSystem()->sub_0a495b0(m_fileCloseOp, NULL, NULL))
            sub_0c823f0(1);
        FileSystem()->ReleaseOp(m_fileCloseOp);
        m_fileCloseOp = 0;
        m_74 = -1;
    }
    if (m_fileHandle)
        FileSystem()->sub_0a48ab0(m_fileHandle);
    m_74 = -1;
    m_1c = false;
}

// @func 0x009baac0
bool Unk_AnimStreamLoader::vf28() const
{
    return m_inUse;
}

// @func 0x009baad0
void Unk_AnimStreamLoader::vf30()
{
    m_inUse = true;
}

// @func 0x009baae0
void Unk_AnimStreamLoader::vf38()
{
    m_inUse = false;
}

// @func 0x009baaf0
bool Unk_AnimStreamLoader::vf40() const
{
    return m_fileCloseOp || m_fileHandle || m_fileReadOp || m_fileOpenOp || m_fileStatOp;
}

// @func 0x009bab20
bool Unk_AnimStreamLoader::vf48() const
{
    return m_fileHandle != 0 && m_fileOpenOp == 0 && m_fileCloseOp == 0;
}

// @func 0x009bab40
// Polls the pending open (on failure retries once in the data root when the alternate
// root is in use), else starts it.  Returns false only on a failed open.
bool Unk_AnimStreamLoader::RequestOpen(const char* pName, int32_t* pErr)
{
    *pErr = 0;
    RECON_ASSERT(m_fileCloseOp == 0, "m_fileCloseOp == NULL", ANIM_STREAMING_FILE, "RequestOpen", 0x175);
    RECON_ASSERT(m_fileReadOp == 0, "m_fileReadOp == NULL", ANIM_STREAMING_FILE, "RequestOpen", 0x176);
    RECON_ASSERT(m_fileStatOp == 0, "m_fileStatOp == NULL", ANIM_STREAMING_FILE, "RequestOpen", 0x177);

    if (m_fileOpenOp) {
        int32_t err;
        if (FileSystem()->sub_0a495b0(m_fileOpenOp, &err, NULL)) {
            FileSystem()->ReleaseOp(m_fileOpenOp);
            m_fileOpenOp = 0;
            if (err > 0) {
                if (UseAltRoot() && !m_1c) {
                    m_1c = true;
                    m_fileHandle = 0;
                } else {
                    sub_0bedd70("Anim stream error: %s (%s)\n", sub_0c86840(&err), pName);
                    *pErr = err;
                    return false;
                }
            }
            // Original behaviour: also issued (with handle 0) on the retry path.
            FileSystem()->FstatAsync(m_fileHandle, &m_stat, &m_fileStatOp);
        }
        if (m_fileOpenOp)
            return true;
    }
    if (m_fileHandle)
        return true;

    char path[1024];
    sprintf(path, "%s/%sanimstream%d/%s.stm", (!m_1c && UseAltRoot()) ? AltRoot() : DataRoot(), PakRoot(),
            g_1524a70.field_c0, pName);
    FileSystem()->OpenAsync(path, &m_fileHandle, &m_fileOpenOp, 0, 0);
    m_1c = false;
    return true;
}

Unk_AnimStreamLoader* g_1715e78;
int32_t g_1715e80[32];
// UNRESOLVED: size of the seek-ahead read target (each read is one byte).
uint8_t g_1715f00[1];
