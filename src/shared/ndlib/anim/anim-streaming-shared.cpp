// shared/src/ndlib/anim/anim-streaming-shared.cpp (TU 1092, 0x9d8710..0x9d933c, 10 functions).
// Reconstruction by o55-ndanim-2.  Path from the assert strings.
//
// Lookups of a streamed animation in the AnimStreamManager (g_1724d20, constructed here)
// and the per-stream helpers they inline.  Types in unk/anim-layer.h.
//
// Names with image evidence: GetRealPhase, UpdateHeader (assert function names),
// AnimStreamManager / kMaxAnimStreams / m_numStreams (assert text in TU 1071).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"

#define ANIM_STREAMING_SHARED_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-streaming-shared.cpp"

static_assert(sizeof(AnimStreamManager) == 0x7e0, "size");

// @func 0x009d8710 sym=_ZL11sub_09d8710PcmPKcz
// @func 0x009d87d0 sym=_ZL11sub_09d87d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09d8710, sub_09d87d0)

// @func 0x009d88f0
// Phase of the stream that holds the anim, or defaultPhase when none does.
float sub_09d88f0(const void* pAnim, uint32_t animId, float defaultPhase)
{
    Unk_AnimStream* pStream = g_1724d20.sub_09d8a00(pAnim, animId);
    if (pStream)
        return pStream->GetRealPhase();
    return defaultPhase;
}

// @func 0x009d8a00
Unk_AnimStream* AnimStreamManager::sub_09d8a00(const void* pAnim, uint32_t animId)
{
    if (pAnim) {
        for (int32_t i = 0; i < m_numStreams; i++) {
            Unk_AnimStream* pStream = m_pStreams[i];
            if (pStream->sub_09d8d60(animId, false))
                return pStream;
        }
    }
    return NULL;
}

// @func 0x009d8ab0
float Unk_AnimStream::GetRealPhase() const
{
    RECON_ASSERT(m_desiredPhase >= 0.0f, "m_desiredPhase >= 0.0f", ANIM_STREAMING_SHARED_FILE, "GetRealPhase", 0x6b);
    return m_desiredPhase;
}

// @func 0x009d8b10
// Finds the stream holding the anim (optionally only one whose data is present, and
// updating its header); failing that and when allowNew, adds the anim to the first
// stream that accepts it.  The fourth parameter is not read.
Unk_AnimStream* AnimStreamManager::sub_09d8b10(const void* pAnim, uint32_t animId, bool unused,
                                               bool allowNew, bool updateHeader, bool requireData)
{
    (void)unused;
    if (!pAnim)
        return NULL;

    for (int32_t i = 0; i < m_numStreams; i++) {
        Unk_AnimStream* pStream = m_pStreams[i];
        if (pStream->sub_09d8d60(animId, requireData)) {
            if (updateHeader)
                pStream->UpdateHeader(animId, pAnim);
            return pStream;
        }
    }

    if (allowNew) {
        for (int32_t i = 0; i < m_numStreams; i++) {
            Unk_AnimStream* pStream = m_pStreams[i];
            if (pStream->sub_09b9090(animId))
                return pStream->sub_09b8d60(animId, pAnim) ? pStream : NULL;
        }
    }
    return NULL;
}

// @func 0x009d8d60
// True when the stream's current slot list contains animId (with requireData, only
// entries whose data pointer is set).
bool Unk_AnimStream::sub_09d8d60(uint32_t animId, bool requireData)
{
    if (m_10 == -1)
        return false;

    int32_t value = -1;
    LookupSlotIndex(animId, &value);
    if (value != m_10)
        return false;

    // UNRESOLVED: the original has the loop unswitched on requireData with m_08 hoisted;
    // stock clang 3.8.1 keeps one loop.
    for (uint64_t i = 0; i < m_numSlots; i++) {
        if (requireData && !m_40->m_18[i])
            continue;
        if (m_08[i] == animId)
            return true;
    }
    return false;
}

// @func 0x009d8e10
void Unk_AnimStream::UpdateHeader(uint32_t animId, const void* pAnim)
{
    RECON_ASSERT(m_pStreamBuffer, "m_pStreamBuffer", ANIM_STREAMING_SHARED_FILE, "UpdateHeader", 0x72);
    RECON_ASSERT(m_pStreamBuffer->m_ppAnimList, "m_pStreamBuffer->m_ppAnimList", ANIM_STREAMING_SHARED_FILE, "UpdateHeader", 0x73);
    RECON_ASSERT(m_pStreamBuffer->m_pNumAnims, "m_pStreamBuffer->m_pNumAnims", ANIM_STREAMING_SHARED_FILE, "UpdateHeader", 0x74);

    int32_t slotIndex = LookupSlotIndex(animId, NULL);
    RECON_ASSERT(slotIndex >= 0, "slotIndex >= 0", ANIM_STREAMING_SHARED_FILE, "UpdateHeader", 0x78);
    m_28[slotIndex] = pAnim;
}

// @func 0x009d8f40
// Only the stream locks are initialised (the rest of g_1724d20 is .bss).
AnimStreamManager::AnimStreamManager()
{
}

// @func 0x009d9330 sym=_GLOBAL__sub_I_anim_streaming_shared.cpp
AnimStreamManager g_1724d20;
