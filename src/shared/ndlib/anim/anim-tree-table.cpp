// shared/src/ndlib/anim/anim-tree-table.cpp (TU 1123, 0xa08130..0xa08878, 16 functions).
// Reconstruction by o55-ndanim-1.  Path from the assert strings.
//
// Unk_AnimTreeTable (unk/anim-layer.h): a fixed-capacity array of "tree remap layers",
// each an enabled flag, an id and a DC map found by name; lookups go through the
// enabled layers from the last one down.
//
// Names with image evidence: AllocateRemapLayers (assert function name), m_pLayers
// (assert text), "Tree Remap Layers" (debug print).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/script.h"       // LookupPointer, LookupPointerOrDefault, Unk_DcMap, sub_0bc4820
#include "unk/msg.h"          // sub_0c84c70 (print), sub_0c85090 (colour)
#include "unk/anim-layer.h"   // Unk_AnimTreeTable

#define ANIM_TREE_TABLE_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-tree-table.cpp"

static_assert(sizeof(Unk_AnimRemapLayer) == 0x18, "size");

// @func 0x00a08130 sym=_ZL11sub_0a08130PcmPKcz
// @func 0x00a081f0 sym=_ZL11sub_0a081f0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a08130, sub_0a081f0)

// @func 0x00a08310
Unk_AnimTreeTable::Unk_AnimTreeTable()
    : m_pLayers(NULL), m_capacity(0), m_numLayers(0)
{
}

// @func 0x00a08320
void Unk_AnimTreeTable::Relocate(int64_t delta, uintptr_t lo, uintptr_t hi)
{
    char* q = (char*)m_pLayers;
    if (q < (char*)hi && q >= (char*)lo && q)
        m_pLayers = (Unk_AnimRemapLayer*)(q + delta);
}

// @func 0x00a08340
bool Unk_AnimTreeTable::AllocateRemapLayers(uint32_t count)
{
    RECON_ASSERT(NULL == m_pLayers, "NULL == m_pLayers", ANIM_TREE_TABLE_FILE, "AllocateRemapLayers", 0x1c);
    m_pLayers = new Unk_AnimRemapLayer[count];
    m_capacity = count;
    m_numLayers = 0;
    return true;
}

// @func 0x00a083f0
// Appends an enabled layer; no capacity check.
void Unk_AnimTreeTable::AddLayer(uint32_t id, uint32_t mapId)
{
    const Unk_DcMap* pMap = (const Unk_DcMap*)LookupPointer(mapId);
    Unk_AnimRemapLayer& layer = m_pLayers[m_numLayers];
    layer.m_id = id;
    layer.m_mapId = mapId;
    layer.m_pMap = pMap;
    layer.m_enabled = true;
    m_numLayers++;
}

// @func 0x00a08440
bool Unk_AnimTreeTable::SetLayerEnabledAt(uint32_t index, bool enabled)
{
    if (!m_pLayers)
        return false;
    if (index >= m_numLayers)
        return false;
    m_pLayers[index].m_enabled = enabled;
    return true;
}

// @func 0x00a08460
// False when no layer has this id.  The bounds tests after the search are as compiled
// (an index equal to m_numLayers would return true without a store; it cannot occur).
bool Unk_AnimTreeTable::SetLayerEnabled(uint32_t id, bool enabled)
{
    int32_t index = FindLayer(id);
    if (index < 0)
        return false;
    if ((uint32_t)index > m_numLayers)
        return false;
    // Q14: compare written count-first, store indexed by the unsigned value.
    if (m_numLayers > (uint32_t)index)
        m_pLayers[(uint32_t)index].m_enabled = enabled;
    return true;
}

// @func 0x00a084c0
// Index of the last layer with this id, or -1.
int32_t Unk_AnimTreeTable::FindLayer(uint32_t id) const
{
    if (!m_pLayers || !m_numLayers)
        return -1;
    for (int32_t i = m_numLayers - 1; i >= 0; i--) {
        if (m_pLayers[i].m_id == id)
            return i;
    }
    return -1;
}

// @func 0x00a08500
bool Unk_AnimTreeTable::IsLayerEnabledAt(uint32_t index) const
{
    return m_pLayers[index].m_enabled;
}

// @func 0x00a08510
// First non-zero value for the key in the enabled layers' maps, last layer first.
uint64_t Unk_AnimTreeTable::Lookup(uint32_t key) const
{
    const Unk_AnimRemapLayer* pLayers = m_pLayers;
    if (!pLayers || !m_numLayers)
        return 0;
    for (int32_t i = m_numLayers - 1; i >= 0; i--) {
        const Unk_AnimRemapLayer& layer = pLayers[i];
        if (layer.m_pMap && layer.m_enabled) {
            uint64_t value = sub_0bc4820(layer.m_pMap, key);
            if (value)
                return value;
        }
    }
    return 0;
}

// @func 0x00a08590
// Looks the maps up again by name (layers without a map are skipped).
void Unk_AnimTreeTable::RelookupMaps()
{
    for (uint32_t i = 0; i < m_numLayers; i++) {
        if (m_pLayers[i].m_pMap)
            m_pLayers[i].m_pMap = (const Unk_DcMap*)LookupPointerOrDefault(m_pLayers[i].m_mapId, NULL);
    }
}

// @func 0x00a08600
// Prints the layers on channel 2: red without a map, grey when disabled, else white.
void Unk_AnimTreeTable::DebugPrint(const char* pOwnerName) const
{
    if (!m_pLayers || !m_numLayers)
        return;
    sub_0c85090(2, 0xffffffff);
    sub_0c84c70(2, "-----------------------------------------\n");
    if (pOwnerName)
        sub_0c84c70(2, "%s's Tree Remap Layers:\n", pOwnerName);
    for (int32_t i = m_numLayers - 1; i >= 0; i--) {
        const Unk_AnimRemapLayer& layer = m_pLayers[i];
        if (!layer.m_pMap)
            sub_0c85090(2, 0xffff0000);
        else if (!layer.m_enabled)
            sub_0c85090(2, 0xff777777);
        else
            sub_0c85090(2, 0xffffffff);
        // UNRESOLVED: both %s arguments are "" in this build (string-id names compiled out?).
        sub_0c84c70(2, "%d : %s : %s (%d states)\n", i, "", "",
                    layer.m_pMap ? layer.m_pMap->m_count : 0);
    }
    sub_0c85090(2, 0xffffffff);
    sub_0c84c70(2, "-----------------------------------------\n");
}

// @func 0x00a08750
// Runs Lookup for the key of every record; the results are not used.
void Unk_AnimTreeTable::LookupAll(const Unk_AnimTreeKeySource* pSource) const
{
    if (!pSource)
        return;
    for (uint32_t i = 0; i < pSource->m_numRecords; i++)
        Lookup(pSource->m_pRecords[i].m_key);
}

// @func 0x00a08840
void Unk_AnimTreeTable::DisableAllLayers()
{
    for (int32_t i = m_numLayers - 1; i >= 0; i--)
        m_pLayers[i].m_enabled = false;
}

// @func 0x00a08870
void Unk_AnimTreeTable::ClearLayers()
{
    m_numLayers = 0;
}
