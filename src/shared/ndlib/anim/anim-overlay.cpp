// shared/src/ndlib/anim/anim-overlay.cpp (TU 1104, 0x9edb30..0x9ef7f7, 43 functions; 43 here).
// Reconstruction by o55-ndanim-6.  Path from the assert strings (Init, GetLayerIndex, ClearLayer,
// SetOverlaySet, IsOverlaySet, GetCurrentOverlaySet, NotifyDcUpdated pass this file name).
//
// Animation overlays (unk/anim-layer.h, "anim-overlay.cpp" section): an owner
// (Unk_AnimOverlays) with a DC priorities map naming the layers, and a snapshot
// (Unk_AnimOverlay) holding one DC overlay set per layer, a 4-entry variant table (most recent
// first, values advanced sequentially or by a 23-bit LCG seed) and a hash of both that callers
// use to cache remap results.  A script observer (vtable 0x14eb2e0, object 0x1524e58) marks the
// overlays dirty when one of two DC modules reloads.
//
// Names with image evidence: the function names of the asserts (see the header).  The inlined
// GetLayerIndex body is the out-of-line 0x9edef0.  Everything else is a placeholder.
//
// Overlay logic completed by pending5.
// 0x9ef3f0 (observer slot +0x28) was added later by o55-ndanim-11 once Unk_AnimSlotMask and
// sub_09ffcc0 moved to unk/anim-layer.h.
// 0x9edb30 / 0x9edbf0 are the TU's copies of the static helpers.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/anim-layer.h"
#include "unk/script.h"        // LookupPointer, LookupPointerOrDefault, sub_0bc4820, Unk_DcMap, sub_0bba720
#include "unk/ndlib-util.h"    // sub_0c810b0
#include "unk/memory.h"        // sub_0c6f800
#include "unk/msg.h"           // ScopedTempAllocator, sub_0c84640
#include "unk/startup.h"       // sub_0c84610, g_1524d10

#define ANIM_OVERLAY_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-overlay.cpp"

static_assert(sizeof(Unk_AnimOverlay) == 0x20, "layout");
static_assert(offsetof(Unk_AnimOverlay, m_numOverlayLayers) == 0x18, "layout");
static_assert(sizeof(Unk_AnimOverlays) == 0x20, "layout");
static_assert(offsetof(Unk_DcAnimOverlaySet, m_pNames) == 0x20, "layout");
static_assert(sizeof(Unk_AnimOverlayVariant) == 8, "layout");

// @func 0x009edb30 sym=_ZL11sub_09edb30PcmPKcz
// @func 0x009edbf0 sym=_ZL11sub_09edbf0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09edb30, sub_09edbf0)

// Global settings block g_1524d10 (unk/startup.h): byte +0xd0 enables remap caching, int +0xf0
// is added to the variant random number.  [V 0x9eeaa2, 0x9ee9df]  Roles INFERRED.
static inline bool RemapCacheEnabled() { return g_1524d10[0xd0] != 0; }
static inline uint32_t VariantRandomOffset() { return *(const uint32_t*)(g_1524d10 + 0xf0); }

// Layer pointer array size: n pointers rounded up to 32 bytes.  [V 0x9ede16, 0x9eede3]
// Relocates one pointer member in place when it lies in [lo, hi).  The writes go through a
// plain reference, so the caller reloads its own members afterwards [V 0x9eebbc].
template <typename T>
static inline void Unk_RelocatePtr(T*& p, intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)p;
    if (q < (char*)hi && q >= (char*)lo && q)
        p = (T*)(q + delta);
}

static inline size_t LayerArraySize(size_t numLayers)
{
    return ((numLayers + 3) & ~(size_t)3) * sizeof(void*);   // whole groups of four pointers [V 0x9ede16]
}

// @func 0x009edd10
void Unk_AnimOverlays::sub_09edd10()
{
    m_pOverlaySnapshot = NULL;
    m_pPriorities = NULL;
}

// @func 0x009edd20
void Unk_AnimOverlays::Init(uint32_t prioritiesId, bool flag)
{
    m_prioritiesId = prioritiesId;
    const Unk_DcAnimOverlayPriorities* pPriorities = (const Unk_DcAnimOverlayPriorities*)LookupPointer(prioritiesId);
    RECON_ASSERT(pPriorities, "pPriorities", ANIM_OVERLAY_FILE, "Init", 0x2e);
    m_pPriorities = pPriorities;
    uint32_t numLayers = pPriorities->m_pMap->m_count;
    m_pOverlaySnapshot = new Unk_AnimOverlay;
    m_pOverlaySnapshot->sub_09edde0(numLayers, flag);
    m_pSetIds = new uint32_t[numLayers];
    memset(m_pSetIds, 0, numLayers * sizeof(uint32_t));
}

// Snapshot initialisation: layer array, cleared variant table, hash, random seed.
// @func 0x009edde0
bool Unk_AnimOverlay::sub_09edde0(uint32_t a, bool b)
{
    m_numOverlayLayers = (uint8_t)a;
    m_1a = (uint16_t)(b | (m_1a & 0xfffe));
    if (a != 0) {
        size_t size = LayerArraySize(a);
        m_ppLayers = (const Unk_DcAnimOverlaySet**)sub_0c810b0(size, 0x10);
        memset(m_ppLayers, 0, size);
    } else {
        m_ppLayers = NULL;
    }
    m_pVariants = (Unk_AnimOverlayVariant*)sub_0c810b0(0x20, 0x10);
    memset(m_pVariants, 0, 0x20);
    sub_09eece0();
    sub_09eed50();
    return true;
}

// @func 0x009edef0
int32_t Unk_AnimOverlays::GetLayerIndex(uint32_t layerName) const
{
    RECON_ASSERT(m_pPriorities, "m_pPriorities", ANIM_OVERLAY_FILE, "GetLayerIndex", 0x3c);
    const int32_t* pIndex = (const int32_t*)sub_0bc4820(m_pPriorities->m_pMap, layerName);
    return pIndex ? *pIndex : -1;
}

// @func 0x009edf60
uint32_t Unk_AnimOverlays::GetLayerName(int32_t layerIndex) const
{
    RECON_ASSERT(m_pPriorities, "m_pPriorities", ANIM_OVERLAY_FILE, "GetLayerName", 0x44);
    const Unk_DcMap* pMap = m_pPriorities->m_pMap;
    for (uint32_t i = 0; i < (uint32_t)pMap->m_count; ++i) {
        if (*((const int32_t* const*)pMap->m_values)[i] == layerIndex)
            return pMap->m_keys[i];
    }
    return 0;
}

// @func 0x009edfe0
void Unk_AnimOverlays::ClearLayer(uint32_t layerName)
{
    int32_t iLayer = GetLayerIndex(layerName);
    if (iLayer < 0)
        return;
    RECON_ASSERT((uint32_t)iLayer < sub_09ee0a0(), "iLayer < GetNumLayers()", ANIM_OVERLAY_FILE,
                 "ClearLayer", 0x58);
    m_pSetIds[iLayer] = 0;
    m_pOverlaySnapshot->ClearLayer(iLayer);
}

// GetNumLayers() of the assert in ClearLayer (name INFERRED, inlined there).
// @func 0x009ee0a0
uint32_t Unk_AnimOverlays::sub_09ee0a0() const
{
    return m_pOverlaySnapshot->m_numOverlayLayers;
}

// @func 0x009ee0b0
void Unk_AnimOverlay::ClearLayer(int32_t layerIndex)
{
    RECON_ASSERT(layerIndex < m_numOverlayLayers, "layerIndex < m_numOverlayLayers", ANIM_OVERLAY_FILE,
                 "ClearLayer", 0x2b9);
    if (layerIndex < m_numOverlayLayers && m_ppLayers[layerIndex]) {
        m_ppLayers[layerIndex] = NULL;
        sub_09eece0();
    }
}

// @func 0x009ee180
bool Unk_AnimOverlays::sub_09ee180(uint32_t setId, bool allowMissing)
{
    const Unk_DcAnimOverlaySet* pSet = (const Unk_DcAnimOverlaySet*)LookupPointerOrDefault(setId, NULL);
    if (pSet == NULL)
        return false;
    return SetOverlaySet(pSet, allowMissing);
}

// @func 0x009ee1c0
bool Unk_AnimOverlays::SetOverlaySet(const Unk_DcAnimOverlaySet* pOverlaySet, bool allowMissing)
{
    RECON_ASSERT(m_pOverlaySnapshot, "m_pOverlaySnapshot", ANIM_OVERLAY_FILE, "SetOverlaySet", 0x7c);
    if (m_pOverlaySnapshot == NULL)
        return false;
    RECON_ASSERT(allowMissing || pOverlaySet, "allowMissing || pOverlaySet", ANIM_OVERLAY_FILE,
                 "SetOverlaySet", 0x80);
    if (pOverlaySet == NULL)
        return false;
    int32_t index = GetLayerIndex(pOverlaySet->m_layerName);
    RECON_ASSERT(allowMissing || index >= 0, "allowMissing || index >= 0", ANIM_OVERLAY_FILE,
                 "SetOverlaySet", 0x85);
    if (index < 0)
        return false;
    m_pOverlaySnapshot->sub_09ee4d0(index, pOverlaySet);
    uint32_t* pSlot = &m_pSetIds[index];   // Q14: slot address formed before the id is read [V 0x9ee37c]
    *pSlot = pOverlaySet->m_id;
    return true;
}

// @func 0x009ee3b0
bool Unk_AnimOverlays::IsOverlaySet(uint32_t setId) const
{
    RECON_ASSERT(m_pOverlaySnapshot, "m_pOverlaySnapshot", ANIM_OVERLAY_FILE, "IsOverlaySet", 0x6a);
    if (m_pOverlaySnapshot == NULL)
        return false;
    const Unk_DcAnimOverlaySet* pSet = (const Unk_DcAnimOverlaySet*)LookupPointerOrDefault(setId, NULL);
    if (pSet == NULL)
        return false;
    int32_t index = GetLayerIndex(pSet->m_layerName);
    if (index >= 0) {
        if (m_pOverlaySnapshot->m_ppLayers[index] == pSet)
            return true;
    } else {
        RECON_ASSERT_FAIL("index >= 0", ANIM_OVERLAY_FILE, "IsOverlaySet", "", 0x72);
    }
    return false;
}

// @func 0x009ee4d0
void Unk_AnimOverlay::sub_09ee4d0(uint32_t layerIndex, const Unk_DcAnimOverlaySet* pSet)
{
    if (layerIndex < m_numOverlayLayers) {
        m_ppLayers[layerIndex] = pSet;
        sub_09eece0();
    }
}

// @func 0x009ee550
uint32_t Unk_AnimOverlays::sub_09ee550(uint32_t layerName) const
{
    const Unk_DcAnimOverlaySet* pSet = GetCurrentOverlaySet(layerName);
    return pSet ? pSet->m_id : 0;
}

// The index is used even when the assert fired (-1 reads the slot before the array): original
// behaviour, kept.
// @func 0x009ee570
const Unk_DcAnimOverlaySet* Unk_AnimOverlays::GetCurrentOverlaySet(uint32_t layerName) const
{
    RECON_ASSERT(m_pOverlaySnapshot, "m_pOverlaySnapshot", ANIM_OVERLAY_FILE, "GetCurrentOverlaySet", 0x9c);
    if (m_pOverlaySnapshot == NULL)
        return NULL;
    int32_t index = GetLayerIndex(layerName);
    RECON_ASSERT(index >= 0, "index >= 0", ANIM_OVERLAY_FILE, "GetCurrentOverlaySet", 0xa1);
    return m_pOverlaySnapshot->m_ppLayers[index];
}

// Re-resolves every layer's set by id after a DC reload and re-applies them under the
// (possibly changed) priorities.
// @func 0x009ee670
void Unk_AnimOverlays::NotifyDcUpdated()
{
    RECON_ASSERT(m_pOverlaySnapshot, "m_pOverlaySnapshot", ANIM_OVERLAY_FILE, "NotifyDcUpdated", 0xa8);
    if (m_pOverlaySnapshot == NULL)
        return;
    uint32_t numLayers = m_pOverlaySnapshot->m_numOverlayLayers;
    const Unk_DcAnimOverlaySet** ppLayers = m_pOverlaySnapshot->m_ppLayers;
    for (uint32_t i = 0; i < numLayers; ++i) {
        ppLayers[i] = (const Unk_DcAnimOverlaySet*)LookupPointerOrDefault(m_pSetIds[i], NULL);
        if (ppLayers[i] == NULL)
            m_pSetIds[i] = 0;
    }
    const Unk_DcAnimOverlayPriorities* pPriorities =
        (const Unk_DcAnimOverlayPriorities*)LookupPointerOrDefault(m_prioritiesId, NULL);
    if (pPriorities == NULL || numLayers < (uint32_t)pPriorities->m_pMap->m_count) {
        RECON_ASSERT_FAIL("false && \"MR error: Removed or increased size of anim-overlay priorities\"",
                          ANIM_OVERLAY_FILE, "NotifyDcUpdated", "", 0xd0);
        return;
    }
    ScopedTempAllocator tempAlloc("", 0, "");
    const Unk_DcAnimOverlaySet** ppOld = new const Unk_DcAnimOverlaySet*[numLayers];
    memcpy(ppOld, ppLayers, numLayers * sizeof(*ppOld));
    m_pPriorities = pPriorities;
    m_pOverlaySnapshot->m_numOverlayLayers = (uint8_t)pPriorities->m_pMap->m_count;
    memset(ppLayers, 0, m_pOverlaySnapshot->m_numOverlayLayers * sizeof(*ppLayers));
    memset(m_pSetIds, 0, m_pOverlaySnapshot->m_numOverlayLayers * sizeof(uint32_t));
    for (uint32_t i = 0; i < numLayers; ++i) {
        const Unk_DcAnimOverlaySet* pSet = ppOld[i];
        if (pSet && GetLayerIndex(pSet->m_layerName) >= 0)
            SetOverlaySet(pSet, false);
    }
}

// @func 0x009ee880
uint32_t Unk_AnimOverlays::sub_09ee880(uint32_t id) const
{
    return m_pOverlaySnapshot->sub_09ee8c0(id);
}

// @func 0x009ee8c0
uint32_t Unk_AnimOverlay::sub_09ee8c0(uint32_t id) const
{
    const Unk_AnimOverlayVariant* pVariants = m_pVariants;
    if (pVariants == NULL)
        return 0;
    uint32_t i;
    for (i = 0; i < 4; ++i) {
        if (pVariants[i].m_id == id)
            break;
    }
    if (i == 4)
        return 0;
    return pVariants[i].m_value;
}

// @func 0x009ee900
void Unk_AnimOverlays::sub_09ee900(uint32_t id, uint32_t count, bool random)
{
    m_pOverlaySnapshot->sub_09ee910(id, count, random);
}

// Moves id to the front of the variant table (dropping the oldest entry when it is new) and
// advances its value: 0 for count 0; a random value other than the current one for count >= 3
// when random; otherwise (value + 1) % count.
// @func 0x009ee910
void Unk_AnimOverlay::sub_09ee910(uint32_t id, uint32_t count, bool random)
{
    Unk_AnimOverlayVariant* pVariants = m_pVariants;
    uint32_t i;
    for (i = 0; i < 4; ++i) {
        if (pVariants[i].m_id == id)
            break;
    }
    uint8_t value = 0;
    if (i < 4)
        value = pVariants[i].m_value;
    else
        i = 3;
    for (; i > 0; --i) {
        pVariants[i].m_id = pVariants[i - 1].m_id;
        pVariants[i].m_value = pVariants[i - 1].m_value;
    }
    pVariants[0].m_id = id;
    pVariants[0].m_value = value;

    if (count == 0) {
        pVariants[0].m_value = 0;
    } else if (count >= 3 && random) {
        uint32_t seed = sub_09eeda0() * 0x19660d + 0x3c6ef35f;
        sub_09eed80(seed);
        uint32_t r = (seed + VariantRandomOffset()) % (count - 1);
        pVariants[0].m_value = (uint8_t)(r + (r >= pVariants[0].m_value ? 1 : 0));
    } else {
        pVariants[0].m_value = (uint8_t)((value + 1) % count);
    }
    sub_09eece0();
}

// @func 0x009eea90
uint32_t Unk_AnimOverlays::sub_09eea90(uint32_t name) const
{
    Unk_AnimRemapCache cache;
    cache.m_name = name;
    cache.m_remapped = name;
    cache.m_hash = 0;
    return m_pOverlaySnapshot->sub_09eeb30(cache).m_remapped;
}

// @func 0x009eeae0
Unk_AnimRemapCache Unk_AnimOverlays::sub_09eeae0(const Unk_AnimRemapCache& cache) const
{
    return m_pOverlaySnapshot->sub_09eeb30(cache);
}

// @func 0x009eeb30
Unk_AnimRemapCache Unk_AnimOverlay::sub_09eeb30(const Unk_AnimRemapCache& cache)
{
    if (RemapCacheEnabled() && m_hash == cache.m_hash)
        return cache;
    Unk_AnimRemapCache result;
    result.m_name = cache.m_name;
    result.m_remapped = sub_09eee70(this, cache.m_name);
    result.m_hash = m_hash;
    return result;
}

// @func 0x009eeb80
void Unk_AnimOverlays::sub_09eeb80(intptr_t delta, uintptr_t lo, uintptr_t hi)
{
    if (m_pOverlaySnapshot)
        m_pOverlaySnapshot->Relocate(delta, lo, hi);
    Unk_RelocatePtr(m_pOverlaySnapshot, delta, lo, hi);
    Unk_RelocatePtr(m_pSetIds, delta, lo, hi);
}

// ---------------------------------------------------------------------------
// DC-reload observer.  Base class copied from script-manager.cpp (TU 1372), as the other
// observer users do.  Vtable vt_14eb2e0 (8 slots): 0x9eebf0, 0x9ef3c0 (D0), 0x9ef3d0,
// 0x17f00, 0x2de70, 0x9ef3f0, 0x56680, 0x17f20 (base defaults in other TUs).  0x30 bytes;
// statically initialised at 0x1524e58 (key 0, file "", line 0).
// ---------------------------------------------------------------------------
struct Unk_ScriptObserverArg
{
    uint32_t m_value;
    Unk_ScriptObserverArg() {}
    Unk_ScriptObserverArg(const Unk_ScriptObserverArg& o) : m_value(o.m_value) {}
};
class Unk_ScriptObserver
{
public:
    Unk_ScriptObserver(const char* file, uint32_t line, const char*, uint32_t key)
        : m_next(NULL), m_prev(NULL), m_key(key), m_file(file), m_line(line) {}
    virtual ~Unk_ScriptObserver() {}
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f,
                       uint64_t g, Unk_ScriptObserverArg arg);
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, uint64_t c, uint64_t d, uint64_t e);
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);

    Unk_ScriptObserver* m_next;    // +0x08
    Unk_ScriptObserver* m_prev;    // +0x10
    uint32_t            m_key;     // +0x18
    const char*         m_file;    // +0x20
    uint32_t            m_line;    // +0x28
};

class Unk_AnimOverlayObserver : public Unk_ScriptObserver
{
public:
    Unk_AnimOverlayObserver() : Unk_ScriptObserver("", 0, "", 0), m_dirty(false) {}
    virtual ~Unk_AnimOverlayObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                       Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);   // 0x9ef3f0

    bool m_dirty;   // +0x2c [V 0x9ef3e0]
};

Unk_AnimOverlayObserver g_1524e58;                    // the observer (statically initialised data)
static bool g_17257c0;           // bss 0x17257c0

// @func 0x009eebf0 sym=_ZN23Unk_AnimOverlayObserverD2Ev
// @func 0x009ef3c0 sym=_ZN23Unk_AnimOverlayObserverD0Ev
Unk_AnimOverlayObserver::~Unk_AnimOverlayObserver()
{
}

// @func 0x009eec00
void sub_09eec00()
{
    if (g_17257c0)
        return;
    g_17257c0 = true;
    sub_0bba720(&g_1524e58);
}

// Prints the layers ("(none)" for an empty one; set names are "" in this build).
// @func 0x009eec20
void Unk_AnimOverlays::sub_09eec20() const
{
    sub_0c84610(2);
    sub_0c84640("Overlays:\n");
    for (uint32_t i = 0; i < m_pOverlaySnapshot->m_numOverlayLayers; ++i) {
        sub_0c84610(2);
        sub_0c84640("%2d: %s\n", i, m_pOverlaySnapshot->m_ppLayers[i] == NULL ? "(none)" : "");
    }
}

// @func 0x009eecc0
Unk_AnimOverlay::Unk_AnimOverlay()
{
    m_hash = 0;
    m_ppLayers = NULL;
    m_numOverlayLayers = 0;
    m_1a = 0;
    m_seedLo = 0;
}

// Hash of the layer sets and the variant table.
// @func 0x009eece0
void Unk_AnimOverlay::sub_09eece0()
{
    uint32_t hash = 0x90ef76eb;
    for (size_t i = 0; i < m_numOverlayLayers; ++i) {
        const Unk_DcAnimOverlaySet* pSet = m_ppLayers[i];
        if (pSet)
            hash = hash + pSet->m_id + pSet->m_layerName;
    }
    const Unk_AnimOverlayVariant* pVariants = m_pVariants;
    for (uint32_t i = 0; i < 4; ++i)
        hash += pVariants[i].m_value * pVariants[i].m_id;
    if (m_hash != hash)
        m_hash = hash;
}

// @func 0x009eed50
void Unk_AnimOverlay::sub_09eed50()
{
    sub_09eed80(sub_0c6f800() >> 9);
}

// @func 0x009eed80
void Unk_AnimOverlay::sub_09eed80(uint32_t seed)
{
    m_1a = (uint16_t)(((seed >> 7) & 0xfffe) | (m_1a & 1));
    m_seedLo = (uint8_t)seed;
}

// @func 0x009eeda0
uint32_t Unk_AnimOverlay::sub_09eeda0() const
{
    return m_seedLo | (((uint32_t)m_1a << 7) & 0x7fff00);
}

// @func 0x009eedc0
void Unk_AnimOverlay::sub_09eedc0(const Unk_AnimOverlay* pOther)
{
    if (pOther == NULL)
        return;
    // Q14: source pointers read before destination pointers [V 0x9eedd7, 0x9eedf3].
    const void* pSrcLayers = pOther->m_ppLayers;
    memcpy(m_ppLayers, pSrcLayers, LayerArraySize(m_numOverlayLayers));
    const void* pSrc = pOther->m_pVariants;
    void* pDst = m_pVariants;
    uint32_t hash = pOther->m_hash;
    m_hash = hash;
    memcpy(pDst, pSrc, 0x20);
    m_hash = pOther->m_hash;   // stored twice [V 0x9eedfb, 0x9eee08]
}

// @func 0x009eee10
void Unk_AnimOverlay::sub_09eee10(const Unk_AnimOverlay* pOther)
{
    if (pOther == NULL)
        return;
    // Q14: both variant pointers and the hash are read before the store [V 0x9eee15..0x9eee1f].
    const void* pSrc = pOther->m_pVariants;
    void* pDst = m_pVariants;
    uint32_t hash = pOther->m_hash;
    m_hash = hash;
    memcpy(pDst, pSrc, 0x20);
}

// @func 0x009eee30
void Unk_AnimOverlay::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    Unk_RelocatePtr(m_ppLayers, delta, lo, hi);
    Unk_RelocatePtr(m_pVariants, delta, lo, hi);
}

// Next overlay entry for prev.m_name after (prev.m_group, prev.m_index) whose flag bit 1 equals
// prev.m_18; an empty iterator (group / index -1) at the end.
// @func 0x009ef290
Unk_AnimOverlayIter sub_09ef290(const Unk_AnimOverlay* pOverlay, const Unk_AnimOverlayIter& prev)
{
    Unk_AnimOverlayIter it;
    uint32_t layer = prev.m_group < 0 ? 0 : (uint32_t)prev.m_group;
    uint32_t numLayers = pOverlay->m_numOverlayLayers;
    uint32_t start = prev.m_index < 0 ? 0 : (uint32_t)prev.m_index + 1;
    for (; layer < numLayers; ++layer) {
        const Unk_DcAnimOverlaySet* pSet = pOverlay->m_ppLayers[layer];
        if (pSet == NULL || pSet->m_count == 0)
            continue;
        for (uint32_t i = start; i < pSet->m_count; ++i) {
            const Unk_AnimOverlayEntry* pEntry;
            if (prev.m_name == pSet->m_pNames[i] && (pEntry = &pSet->m_pEntries[i]) != NULL
                && prev.m_18 == ((pEntry->m_flags >> 1) & 1)) {
                it.m_name = prev.m_name;
                it.m_18 = prev.m_18;
                it.m_19 = 0;
                it.m_group = (int32_t)layer;
                it.m_index = (int32_t)i;
                it.m_pEntry = pEntry;
                if (pEntry->m_flags & 4)
                    it.m_19 = 1;
                return it;
            }
        }
        start = 0;
    }
    it.m_name = 0;
    it.m_group = -1;
    it.m_index = -1;
    it.m_pEntry = NULL;
    it.m_18 = 0;
    it.m_19 = 0;
    return it;
}

// @func 0x009ef3a0
void Unk_AnimOverlay::sub_09ef3a0()
{
    m_pVariants[0].m_id = 0;
    m_pVariants[1].m_id = 0;
    m_pVariants[2].m_id = 0;
    m_pVariants[3].m_id = 0;
}

// Marks the overlays dirty when one of two DC modules is (re)loaded.  [V key in ecx]
// @func 0x009ef3d0
void Unk_AnimOverlayObserver::vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e,
                                    Unk_ScriptObserverArg arg)
{
    if (key == 0x65fa07c0 || key == 0x2bd7dc2a)
        m_dirty = true;
}

// When dirty, re-resolves the overlays of every live anim slot of the manager g_172ad80
// (slots in bits1 & ~bits0 & ~bits2, as the game-object shape queries select them).
// g_172ad80 is declared uint8_t[] in unk/anim-layer.h (as its other users declare it).
// @func 0x009ef3f0
void Unk_AnimOverlayObserver::vf_28(uint32_t a, Unk_ScriptObserverArg arg)
{
    if (!m_dirty)
        return;
    m_dirty = false;
    Unk_AnimSlotMask mask;
    mask.SetQuerySlots((const Unk_AnimMgrBits*)g_172ad80);
    // sub_09ef7b0 ignores the data argument (0 is passed in rcx).  [V 0x9ef423]
    sub_09ffcc0((Unk_AnimMgr*)g_172ad80, &mask, (Unk_AnimDataFn)sub_09ef7b0, NULL);
}

// Callback per anim slot: its control (+0x10) owns the overlays at +0x48.  [V]
// @func 0x009ef7b0
void sub_09ef7b0(Unk_AnimData* pAnim)
{
    if (pAnim == NULL || pAnim->m_10 == NULL)
        return;
    Unk_AnimOverlays* pOverlays = *(Unk_AnimOverlays**)((char*)pAnim->m_10 + 0x48);
    if (pOverlays == NULL)
        return;
    pOverlays->NotifyDcUpdated();
    sub_09fb830(pAnim->m_10, pOverlays->m_pOverlaySnapshot);
    sub_09fb710(pAnim->m_10);
}
void sub_0bedc00(const char*,...);
static bool g_17257c1;


// @func 0x009eee70
uint32_t sub_09eee70(Unk_AnimOverlay* p,uint32_t name)
{
    if(!name)return 0;
    Unk_AnimOverlayIter it={name,-1,-1,nullptr,0,0};
    for(unsigned depth=0;depth<100;depth++) {
        it=sub_09ef290(p,it);
        if(!it.m_pEntry)return name;
        auto entry=it.m_pEntry;
        if(entry->m_type==0) {
            name=entry->m_animName;
        } else if(entry->m_type==2||entry->m_type==3) {
            const Unk_AnimOverlayEntry* variants[16];
            unsigned count=0;
            do {
                variants[count++]=it.m_pEntry;
                it=sub_09ef290(p,it);
            } while(it.m_pEntry&&count<16&&it.m_pEntry->m_type==entry->m_type);
            name=variants[p->sub_09ee8c0(name)%count]->m_animName;
        } else continue;
        if(!((p->m_1a&1)||it.m_19))it.m_index=it.m_group=-1;
        it.m_name=name;
    }
    if(!g_17257c1) {
        sub_0bedc00("Circular remap chain detected in remap starting with anim '%s' in overlay set '%s'\n","","");
        g_17257c1=true;
    }
    return name;
}
