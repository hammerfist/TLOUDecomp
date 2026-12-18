// dropped-weapon-limiter.cpp
//
// TU 664 (0x687ab0..0x688561, 7 functions).  Reconstruction by o55-weap-1.
// Original path (assert file string of RemoveWeapon / AddWeapon, unique-cpp-path-string):
//   c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/dropped-weapon-limiter.cpp
//
// A list of at most 32 dropped-weapon process handles (oldest first), one global instance
// g_160e7d0.  AddWeapon first drops handles whose process is gone, and when the list is full it
// kills the oldest weapon (in network games it first reports the weapon's user id through
// sub_041ef90, net-event-pickup.cpp).  Callers: 0x41e260 (net), 0x6905f0, 0x6bb710, 0x6c2b00.
//
// Names: RemoveWeapon / AddWeapon, m_numWeapons, kMaxDroppedWeapons [string-evidence: asserts].
// Class declaration: unk/game-weapon.h (Unk_687ab0; class name UNRESOLVED).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/game-weapon.h"   // Unk_687ab0, g_160e7d0
#include "unk/game-ai.h"       // g_15dee08, sub_0418770
#include "unk/game-net.h"      // sub_041ef90

#define DROPPED_WEAPON_LIMITER_FILE \
    "c:/perforce/discbot02/t1ps4final-1.11/t1ps4/src/game/weapon/dropped-weapon-limiter.cpp"

// Liveness test of a handle without the access hooks (as inlined in 0x687f10).
static inline bool Unk_HandleLive(const Unk_ProcessHandle& h)
{
    if (h.m_pRec == NULL || h.m_id == 0)
        return false;
    const Process* p = h.m_pRec->m_pProcess;
    return p != NULL && p->field_8c == h.m_id;
}

// @func 0x00687ab0
Unk_687ab0::Unk_687ab0()
{
    for (U32 i = 0; i < kMaxDroppedWeapons; ++i)
    {
        m_weapons[i].m_pRec = NULL;
        m_weapons[i].m_id = 0;
    }
    m_numWeapons = 0;
}

// @func 0x00687d30
// Kills the weapon in slot `index` (when its process still exists) and closes the gap.
void Unk_687ab0::RemoveWeapon(U32 index)
{
    if (!(index < m_numWeapons))
        RECON_ASSERT_FAIL("index < m_numWeapons", DROPPED_WEAPON_LIMITER_FILE, "RemoveWeapon", "", 0x14);
    if (!(m_numWeapons > 0))
        RECON_ASSERT_FAIL("m_numWeapons > 0", DROPPED_WEAPON_LIMITER_FILE, "RemoveWeapon", "", 0x15);

    Process* p = Unk_ProcessFromHandle(m_weapons[index].m_pRec, m_weapons[index].m_id);
    if (p)
        sub_0a7f5b0(p);

    for (U32 i = index; i + 1 < m_numWeapons; ++i)
    {
        // Q14: Form the destination slot before loading the next handle.
        auto& dest = m_weapons[i];
        dest.m_id = m_weapons[i + 1].m_id;
        dest.m_pRec = m_weapons[i + 1].m_pRec;
    }
    --m_numWeapons;
    if (!(m_numWeapons < kMaxDroppedWeapons))
        RECON_ASSERT_FAIL("m_numWeapons < kMaxDroppedWeapons", DROPPED_WEAPON_LIMITER_FILE, "RemoveWeapon", "",
                          0x24);
}

// @func 0x00687ed0
I32 Unk_687ab0::sub_0687ed0(Unk_ProcessHandle h) const
{
    for (U32 i = 0; i < m_numWeapons; ++i)
        if (m_weapons[i].m_pRec == h.m_pRec && m_weapons[i].m_id == h.m_id)
            return (I32)i;
    return -1;
}

// @func 0x00687f10
// Removes the entries whose process is gone.  The index advances after a removal too, so the
// entry moved into the freed slot is not tested this pass (original behaviour, kept).
void Unk_687ab0::sub_0687f10()
{
    for (U32 i = 0; i < m_numWeapons; ++i)
        if (!Unk_HandleLive(m_weapons[i]))
            RemoveWeapon(i);
}

// @func 0x00687f80
void Unk_687ab0::sub_0687f80(Unk_ProcessHandle h)
{
    sub_0687f10();
    const I32 index = sub_0687ed0(h);
    if (index != -1)
        RemoveWeapon((U32)index);
}

// @func 0x00688050
// Appends a live weapon; a full list loses its oldest entry first.
void Unk_687ab0::AddWeapon(Unk_ProcessHandle h)
{
    sub_0687f10();
    if (!Unk_ProcessFromHandle(h.m_pRec, h.m_id))
        return;

    if (!(m_numWeapons <= kMaxDroppedWeapons))
        RECON_ASSERT_FAIL("m_numWeapons <= kMaxDroppedWeapons", DROPPED_WEAPON_LIMITER_FILE, "AddWeapon", "", 0x4f);
    if (m_numWeapons == kMaxDroppedWeapons)
    {
        if (g_15dee08[0x32] && sub_0418770(g_15dee08))
        {
            Process* pOldest = Unk_ProcessFromHandle(m_weapons[0].m_pRec, m_weapons[0].m_id);
            if (pOldest)
                sub_041ef90(pOldest->field_a8);
        }
        RemoveWeapon(0);
    }
    if (!(m_numWeapons < kMaxDroppedWeapons))
        RECON_ASSERT_FAIL("m_numWeapons < kMaxDroppedWeapons", DROPPED_WEAPON_LIMITER_FILE, "AddWeapon", "", 0x5f);
    Unk_ProcessHandle& slot = m_weapons[m_numWeapons];
    slot.m_pRec = h.m_pRec;
    slot.m_id = h.m_id;
    ++m_numWeapons;
    if (!(m_numWeapons <= kMaxDroppedWeapons))
        RECON_ASSERT_FAIL("m_numWeapons <= kMaxDroppedWeapons", DROPPED_WEAPON_LIMITER_FILE, "AddWeapon", "", 0x64);
}

// @func 0x006882e0 sym=_GLOBAL__sub_I_dropped_weapon_limiter.cpp
// Static initialiser: the constructor of g_160e7d0, inlined.
Unk_687ab0 g_160e7d0;
