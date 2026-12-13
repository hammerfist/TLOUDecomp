// Reconstruction of TU 91 (0x88a20..0x88c91, 5 functions) by opus-night.
// No source-path string; it sits between t1ps4/src/game/prop-control.cpp (TU 90) and
// game-inventory.cpp (TU 92), so it is a t1ps4/src/game TU of unknown name.
//
// A fixed list of up to 32 timed entries of 0x30 bytes (count at +0x600; the instance is
// g_156efa0, aged by RenderFrameJob): sub_0088c40 adds one, sub_0088a30 / sub_0088b30 (identical
// code) age them by the frame time (ticks / 300), drop the expired ones by moving the last entry
// into their place, set the fade-out ratio and grow the value towards its limit.  Roles of the
// fields INFERRED.  The list type is a file-local overlay over the byte array g_156efa0.
//
// UNRESOLVED: the arguments of the two empty functions, and which list each update belongs to
// (0x88b30 has no recorded caller); the order of the float arguments of sub_0088c40 is the
// register order.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"    // Unk_1524a70_18 (field_64)
#include "unk/simd-vec.h"   // Unk_Vec4
#include "unk/startup.h"    // g_1524a70, sub_0088a30

struct Unk_TimedEntry
{
    Unk_Vec4 m_pos;     // +0x00 [V 0x88c58]
    float    m_10;      // +0x10 [V 0x88c5d] stored, never read here
    float    m_ratio;   // +0x14 [V] 1, then time / fade while fading out
    float    m_time;    // +0x18 [V] time left (seconds)
    float    m_value;   // +0x1c [V] 0, grows by rate per second
    float    m_max;     // +0x20 [V] limit of m_value
    float    m_rate;    // +0x24 [V]
    float    m_fade;    // +0x28 [V] fade-out time
};

struct Unk_TimedList
{
    Unk_TimedEntry m_entries[32];   // +0x000
    uint32_t       m_count;         // +0x600 [V]
};

void sub_0088b30(uint8_t* p);
void sub_0088c40(uint8_t* p, const Unk_Vec4* pPos, float max, float rate, float time, float f10, float fade);

static inline void Unk_TimedListUpdate(Unk_TimedList* pList)
{
    size_t i = 0;
    if (pList->m_count == 0)
        return;
    float dt = (float)g_1524a70.field_18->field_64 / 300.0f;
    while (i < pList->m_count)
    {
        Unk_TimedEntry* pEntry = &pList->m_entries[i];
        pEntry->m_time -= dt;
        if (pEntry->m_time <= 0.0f)
        {
            uint32_t last = pList->m_count - 1;
            if (i != last)
                *pEntry = pList->m_entries[last];
            pList->m_count--;
        }
        else
        {
            pEntry->m_ratio = pEntry->m_fade > pEntry->m_time ? pEntry->m_time / pEntry->m_fade : 1.0f;
            i++;
            float value = pEntry->m_value + dt * pEntry->m_rate;
            pEntry->m_value = value < pEntry->m_max ? value : pEntry->m_max;
        }
    }
}

// @func 0x00088a20
// Empty.
void sub_0088a20()
{
}

// @func 0x00088a30
void sub_0088a30(uint8_t* p)
{
    Unk_TimedListUpdate((Unk_TimedList*)p);
}

// @func 0x00088b30
// Same code as sub_0088a30.
void sub_0088b30(uint8_t* p)
{
    Unk_TimedListUpdate((Unk_TimedList*)p);
}

// @func 0x00088c30
// Empty.
void sub_0088c30()
{
}

// @func 0x00088c40
void sub_0088c40(uint8_t* p, const Unk_Vec4* pPos, float max, float rate, float time, float f10, float fade)
{
    Unk_TimedList* pList = (Unk_TimedList*)p;
    uint32_t n = pList->m_count;
    if (n == 32)
        return;
    Unk_TimedEntry* pEntry = &pList->m_entries[n];
    pEntry->m_pos = *pPos;
    pEntry->m_10 = f10;
    pEntry->m_time = time;
    pEntry->m_value = 0.0f;
    pEntry->m_max = max;
    pEntry->m_rate = rate;
    pEntry->m_fade = fade;
    pEntry->m_ratio = 1.0f;
    pList->m_count++;
}
