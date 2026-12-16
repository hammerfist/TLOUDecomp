// Reconstruction of TU 472 (0x4835c0..0x4837f7, 10 functions) by o55-weap-1.
// No source-path string of its own (the file string is the inlined corelib list-array.h
// PushBack assert); the TU sits between player/player-swim.cpp (TU 471) and
// player/player-collision.cpp (TU 473).  Module: game/player.
//
// A global logger of "old" animations (object g_15e0f88, vtable 0x14b80c0, 8 slots): slot +0x38
// maps a skeleton id to a name id (sub_09d1470) and, for the two ids 0x1003d654 / 0xb91c4ea3,
// records each (name, value) pair once in a 256-entry ListArray with inline storage, printing
// "Using old %s anim - %s\n" through the script manager log when the flag at +0x828 is set (both
// %s arguments are the empty string in the image: compiled-out name lookups [I]).  Slots 0..3 and
// 5 are empty bodies of a base shared with vtables 0x14eab30 / 0x14eaee0 (slots 4 and 6 are in TU
// 311).  sub_0483720 is an empty member called by player-menu.cpp (sub_0518140) on the object.
// The static initialiser constructs the object and registers its destructor.  The class is a
// file-local overlay (proposal: move to unk/game-player.h when player-menu.cpp is
// reconstructed).  Names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"       // g_1520448, __cxa_atexit
#include "unk/anim-layer.h"    // sub_09d1470
#include "unk/state-script.h"  // g_1642b90, sub_0776d40

#define LIST_ARRAY_H "../../shared/src\\corelib/containers/list-array.h"

struct Unk_AnimUsePair
{
    uint32_t m_nameId;   // +0x00 [V]
    uint32_t m_value;    // +0x04 [V]
    bool operator==(const Unk_AnimUsePair& o) const;
};

// Base with empty virtuals (bodies shared by three vtables).
class Unk_AnimObserverBase
{
public:
    virtual void vf_00();
    virtual void vf_08();
    virtual void vf_10();
    virtual void vf_18();
    virtual void vf_20();   // 0x277980 (TU 311)
    virtual void vf_28();
    virtual void vf_30();   // 0x277990 (TU 311)
    virtual void vf_38(uint64_t unused, uint32_t skelId, uint32_t value) = 0;

    // INFERRED base members: zeroed before the derived vptr store in the static initialiser [V 0x4837c8].
    Unk_AnimObserverBase() : field_08(0), field_10(0) {}
    uint64_t field_08;   // +0x008 [V] 0
    uint64_t field_10;   // +0x010 [V] 0
};

class Unk_AnimUseLog : public Unk_AnimObserverBase
{
public:
    Unk_AnimUseLog()
    {
        m_size = 0;
        m_allocSize = 0x100;
        m_pData = m_storage;
        m_print = false;
    }
    ~Unk_AnimUseLog();
    virtual void vf_38(uint64_t unused, uint32_t skelId, uint32_t value);
    void sub_0483720();

    Unk_AnimUsePair  m_storage[0x100];  // +0x018 [V] inline storage of the list
    uint32_t         m_size;            // +0x818 [N 'm_size']
    uint32_t         m_allocSize;       // +0x81c [N 'm_allocSize']
    Unk_AnimUsePair* m_pData;           // +0x820 [V]
    bool             m_print;           // +0x828 [V]
};

// @func 0x004835c0 sym=_ZNK15Unk_AnimUsePaireqERKS_
bool Unk_AnimUsePair::operator==(const Unk_AnimUsePair& o) const
{
    return m_nameId == o.m_nameId && m_value == o.m_value;
}

// @func 0x004835e0 sym=_ZN14Unk_AnimUseLog5vf_38Emjj
void Unk_AnimUseLog::vf_38(uint64_t, uint32_t skelId, uint32_t value)
{
    const uint32_t nameId = sub_09d1470(skelId);
    if (nameId != 0x1003d654 && nameId != 0xb91c4ea3)
        return;
    Unk_AnimUsePair pair;
    pair.m_nameId = nameId;
    pair.m_value = value;
    const Unk_AnimUsePair* end = m_pData + m_size;
    for (const Unk_AnimUsePair* it = m_pData; it != end; ++it)
    {
        if (*it == pair)
            return;
    }
    RECON_ASSERTF(m_size < m_allocSize, "m_size < m_allocSize", LIST_ARRAY_H, "PushBack", 0xc4,
                  "ListArray: m_size(%u) met or exceeded m_allocSize(%u)", m_size, m_allocSize);
    m_pData[m_size] = pair;
    m_size++;
    if (m_print)
        sub_0776d40(&g_1642b90, "Using old %s anim - %s\n", "", "");
}

// @func 0x00483720 sym=_ZN14Unk_AnimUseLog11sub_0483720Ev
void Unk_AnimUseLog::sub_0483720()
{
}

// @func 0x00483730 sym=_ZN14Unk_AnimUseLogD2Ev
Unk_AnimUseLog::~Unk_AnimUseLog()
{
    m_size = 0;
}

// @func 0x00483750 sym=_ZN20Unk_AnimObserverBase5vf_00Ev
void Unk_AnimObserverBase::vf_00()
{
}

// @func 0x00483760 sym=_ZN20Unk_AnimObserverBase5vf_08Ev
void Unk_AnimObserverBase::vf_08()
{
}

// @func 0x00483770 sym=_ZN20Unk_AnimObserverBase5vf_10Ev
void Unk_AnimObserverBase::vf_10()
{
}

// @func 0x00483780 sym=_ZN20Unk_AnimObserverBase5vf_18Ev
void Unk_AnimObserverBase::vf_18()
{
}

// @func 0x00483790 sym=_ZN20Unk_AnimObserverBase5vf_28Ev
void Unk_AnimObserverBase::vf_28()
{
}

Unk_AnimUseLog g_15e0f88;

// @func 0x004837a0 sym=_GLOBAL__sub_I_tu_0472.cpp
// Static initialiser: constructs g_15e0f88 and registers its destructor with __cxa_atexit.
