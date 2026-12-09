// shared/src/ndlib/anim/anim-node-library.cpp (TU 1110, 0x9f4860..0x9f4e6c, 11 functions).
// Reconstruction by opus55-nav-1.  Path from the assert strings.
//
// The anim node library maps snapshot node keys to type-factory type ids (32 entries of
// 0x18 bytes), remembers the largest registered node size and creates nodes through the
// type factory g_1a89ce8.  Global instance g_172a850 (lazily cleared on first register).
//
// Names with image evidence: CreateFromTypeId (assert function name), pRet (assert text).
#include <stddef.h>
#include <stdint.h>

#include "unk/nd-tu-statics.h"
#include "unk/assert.h"
#include "unk/ndlib-util.h"   // TypeFactory, Unk_TypeRecord, g_1a89ce8

#define ANIM_NODE_LIBRARY_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/anim/anim-node-library.cpp"

// @func 0x009f4860 sym=_ZL11sub_09f4860PcmPKcz
// @func 0x009f4920 sym=_ZL11sub_09f4920PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09f4860, sub_09f4920)

Unk_TypeRecord* sub_0bebb70(TypeFactory* pFactory, uint32_t typeId);            // record lookup
void* sub_0bec020(TypeFactory* f, uint32_t id, void* a, void* b);               // create

// Library entry, 0x18 bytes. [V]
struct Unk_AnimNodeLibEntry
{
    uint32_t m_key;       // +0x00 snapshot node key
    uint32_t m_typeId;    // +0x04 type factory id (0: free)
    uint32_t m_size;      // +0x08 type record +0x60
    uint32_t pad_0c;
    void*    m_pData;     // +0x10 registration argument [I]
};

struct Unk_AnimNodeLibrary
{
    bool     Register(uint32_t key, uint32_t typeId, void* pData);
    uint32_t GetTypeId(uint32_t key) const;
    uint32_t GetKey(uint32_t typeId) const;
    uint8_t* CreateFromTypeId(uint32_t typeId, void* pMem, uint32_t index) const;
    uint8_t* CreateFromKey(uint32_t key, void* pMem, uint32_t index) const;
    uint32_t GetNodeSize(uint32_t typeId) const;
    uint32_t GetMaxNodeSize() const;
    void*    GetData(uint32_t key) const;

    Unk_AnimNodeLibEntry m_entries[0x20];   // +0x000
    uint32_t             m_maxNodeSize;     // +0x300
    bool                 m_initialized;     // +0x304
};

extern Unk_AnimNodeLibrary g_172a850;

// @func 0x009f4a40
// Registers into the global library; the first argument is unused.  Callers
// sub_09cafd0, sub_09d1000, sub_09daa70, sub_09e6250 (node-type registrations [I]).
void sub_09f4a40(void* pUnused, uint32_t typeId, uint32_t key, void* pData)
{
    g_172a850.Register(key, typeId, pData);
}

// @func 0x009f4b30
// Adds a key -> type mapping unless the key is already mapped; the largest node size
// is kept in m_maxNodeSize.
bool Unk_AnimNodeLibrary::Register(uint32_t key, uint32_t typeId, void* pData)
{
    if (!m_initialized) {
        __builtin_memset(this, 0, offsetof(Unk_AnimNodeLibrary, m_initialized));
        m_initialized = true;
    }
    for (uint32_t i = 0; i < 0x20; i++) {
        if (m_entries[i].m_key == key) {
            if (m_entries[i].m_typeId != 0)
                return true;
            break;
        }
    }
    Unk_TypeRecord* pRec = sub_0bebb70(&g_1a89ce8, typeId);
    if (!pRec)
        return false;
    for (int i = 0; i < 0x20; i++) {
        if (m_entries[i].m_typeId == 0) {
            m_entries[i].m_typeId = typeId;
            m_entries[i].m_key = key;
            uint32_t size = (uint32_t)pRec->field_60;
            m_entries[i].m_size = size;
            m_entries[i].m_pData = pData;
            m_maxNodeSize = m_maxNodeSize > size ? m_maxNodeSize : size;
            return true;
        }
    }
    return false;
}

// @func 0x009f4c10
// Callers SnapshotAnimNodeBlend, sub_09cf4d0, sub_09d9580.
uint32_t Unk_AnimNodeLibrary::GetTypeId(uint32_t key) const
{
    for (uint32_t i = 0; i < 0x20; i++) {
        if (m_entries[i].m_key == key)
            return m_entries[i].m_typeId;
    }
    return 0;
}

// @func 0x009f4c40
uint32_t Unk_AnimNodeLibrary::GetKey(uint32_t typeId) const
{
    for (uint32_t i = 0; i < 0x20; i++) {
        if (m_entries[i].m_typeId == typeId)
            return m_entries[i].m_key;
    }
    return 0;
}

// @func 0x009f4c70
// Name: CreateFromTypeId [string-evidence: assert function name, expression 'pRet',
// message "Ran out of snapshot nodes! Couldn't create '%s'"].  Caller AllocNode (0x9bb5f0).
uint8_t* Unk_AnimNodeLibrary::CreateFromTypeId(uint32_t typeId, void* pMem, uint32_t index) const
{
    uint8_t* pRet = NULL;
    if (typeId != 0 && sub_0bebb70(&g_1a89ce8, typeId)) {
        pRet = (uint8_t*)sub_0bec020(&g_1a89ce8, typeId, &index, pMem);
        RECON_ASSERTF(pRet, "pRet", ANIM_NODE_LIBRARY_FILE, "CreateFromTypeId", 0x6c,
                      "Ran out of snapshot nodes! Couldn't create '%s'", "");
    }
    return pRet;
}

// @func 0x009f4d30
uint8_t* Unk_AnimNodeLibrary::CreateFromKey(uint32_t key, void* pMem, uint32_t index) const
{
    return CreateFromTypeId(GetTypeId(key), pMem, index);
}

// @func 0x009f4e10
// Size of a node type (type record +0x60), 0 for an unknown type.  Callers AllocNode,
// Clone, sub_09c5770.
uint32_t Unk_AnimNodeLibrary::GetNodeSize(uint32_t typeId) const
{
    Unk_TypeRecord* pRec = sub_0bebb70(&g_1a89ce8, typeId);
    return pRec ? (uint32_t)pRec->field_60 : 0;
}

// @func 0x009f4e30
uint32_t Unk_AnimNodeLibrary::GetMaxNodeSize() const
{
    return m_maxNodeSize;
}

// @func 0x009f4e40
void* Unk_AnimNodeLibrary::GetData(uint32_t key) const
{
    for (uint32_t i = 0; i < 0x20; i++) {
        if (m_entries[i].m_key == key)
            return m_entries[i].m_pData;
    }
    return NULL;
}
