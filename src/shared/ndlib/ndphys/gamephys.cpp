// gamephys.cpp
//
// TU 1200 (0xa6dc00..0xa6e001, 7 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/ndphys/gamephys.cpp
//
// Rigid-body handles: every live body owns a slot of the handle table g_1759500
// (kMaxRigidBodyHandles [N] = 0x2000 entries) and a unique id.  A RigidBodyHandle [N] holds
// the slot address and the id; ToBody [curated] returns the body only while the slot
// still holds a body with the same id (or, for ids up to 0xfffe, the same low 16 bits)
// and the same slot index.
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/bound-frame.h"   // RigidBody, RigidBodyHandle

#include <stdint.h>

typedef uint8_t  U8;
typedef uint16_t U16;
typedef uint32_t U32;
typedef uint64_t U64;

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/ndphys/gamephys.cpp";

enum { kMaxRigidBodyHandles = 0x2000 };   // [N]
enum { kInvalidId = 0 };                  // [N] value from the asserts

extern RigidBody* g_1759500[kMaxRigidBodyHandles];   // handle table

// @func 0x00a6dc00 sym=_ZL11sub_0a6dc00PcmPKcz
// @func 0x00a6dcc0 sym=_ZL11sub_0a6dcc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0a6dc00, sub_0a6dcc0)

// Settings record (0x22 bytes, no callers found); field roles UNRESOLVED.
struct Unk_GamePhysSettings
{
    Unk_GamePhysSettings();

    U8  field_00;
    U8  field_01;
    U16 field_02;
    U16 field_04;
    U16 field_06;      // not initialised
    U32 field_08;      // 0x2000 (= kMaxRigidBodyHandles?)
    U16 field_0c;      // not initialised
    U16 field_0e[10];  // +0x0e..+0x21
};

// @func 0x00a6dde0 sym=_ZN20Unk_GamePhysSettingsC2Ev
Unk_GamePhysSettings::Unk_GamePhysSettings()
{
    field_00 = 0;
    field_01 = 1;
    field_02 = 0;
    field_04 = 0;
    field_08 = 0x2000;
    for (int i = 0; i < 10; i++)
        field_0e[i] = 0;
}

static inline RigidBody* Unk_SlotAddress(U16 index)
{
    return (RigidBody*)&g_1759500[index];
}

// @func 0x00a6de10
// RigidBodyHandle(const RigidBody*) [N assert func 'RigidBodyHandle', lines 0x3c / 0x3d].
void sub_0a6de10(RigidBodyHandle* pHandle, const RigidBody* pBody)
{
    RECON_ASSERT(pBody->m_handleIndex < kMaxRigidBodyHandles,
                 "pBody->m_handleIndex < kMaxRigidBodyHandles", s_file, "RigidBodyHandle", 0x3c);
    RECON_ASSERT(pBody->m_handleId != kInvalidId, "pBody->m_handleId != kInvalidId", s_file,
                 "RigidBodyHandle", 0x3d);
    pHandle->m_pBody = Unk_SlotAddress(pBody->m_handleIndex);
    pHandle->m_id = pBody->m_handleId;
}

// @func 0x00a6dec0
// Handle of a body, or an empty handle for NULL / an unregistered body
// ('RigidBodyHandle' assert, line 0x4a).
void sub_0a6dec0(RigidBodyHandle* pHandle, const RigidBody* pBody)
{
    if (pBody && pBody->m_handleId != kInvalidId) {
        RECON_ASSERT(pBody->m_handleIndex < kMaxRigidBodyHandles,
                     "pBody->m_handleIndex < kMaxRigidBodyHandles", s_file, "RigidBodyHandle", 0x4a);
        pHandle->m_pBody = Unk_SlotAddress(pBody->m_handleIndex);
        pHandle->m_id = pBody->m_handleId;
    } else {
        pHandle->m_pBody = NULL;
        pHandle->m_id = 0;
    }
}

// @func 0x00a6df60
// INFERRED: handle of the body in slot `index` (valid slots 1..0x1fff).
void sub_0a6df60(RigidBodyHandle* pHandle, U32 index)
{
    pHandle->m_pBody = NULL;
    pHandle->m_id = 0;
    if (index - 1 > 0x1ffe)
        return;
    RigidBody* pBody = g_1759500[index];
    if (pBody && pBody->m_handleIndex == index && pBody->m_handleId != kInvalidId) {
        pHandle->m_pBody = Unk_SlotAddress(pBody->m_handleIndex);
        pHandle->m_id = pBody->m_handleId;
    }
}

// @func 0x00a6dfb0
RigidBody* RigidBodyHandle::ToBody() const
{
    RigidBody* const* pSlot = (RigidBody* const*)m_pBody;
    if (!pSlot || !m_id)
        return NULL;
    RigidBody* pBody = *pSlot;
    if (!pBody)
        return NULL;
    if (pBody->m_handleId != m_id) {
        if (m_id > 0xfffe || (U16)pBody->m_handleId != m_id)
            return NULL;
    }
    if (pBody->m_handleIndex != (U64)(pSlot - g_1759500))
        return NULL;
    return pBody;
}
