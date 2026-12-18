// smoke-bomb-list.cpp
//
// TU 804, 10 functions, 0x007c4000 .. 0x007c4502.
// Original path (assert file string of the TU):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/smoke-bomb-list.cpp
//
// What it is: the list of active smoke clouds (centre, radius, expiry tick) used by AI and
// script queries (17 callers of the instance getter, e.g. $script::is-line-in-smoke).
// Writers take the lock exclusively (bit 63), readers count in the low bits.
//
// Names with image evidence: CleanupList and m_numSmokeBombs (assert 'm_numSmokeBombs >= 0'
// in 'CleanupList').  SmokeBombList is [I] from the file name.  Class declaration:
// src/include/unk/game-object.h (TU 804 section).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"
#include "unk/startup.h"        // g_1524a70
#include "unk/simd-vec.h"
#include "unk/game-object.h"

static const char kFile[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/gameplay/smoke-bomb-list.cpp";

extern const float g_111ed78;   // seconds -> clock ticks (rodata)

// Frame-timing block fields read here (g_1524a70.field_18) [V offsets].
static inline U64 Unk_FrameNumber() { return *(const U64*)((const U8*)g_1524a70.field_18 + 0x30); }
static inline I32 Unk_FrameTick()   { return *(const I32*)((const U8*)g_1524a70.field_18 + 0x58); }

// INFERRED helpers (inlined in the original).
static inline void Unk_WriteLock(volatile I64* p)
{
    while (__sync_val_compare_and_swap(p, 0, (I64)0x8000000000000000ULL) != 0) {
    }
    __builtin_ia32_lfence();
}
static inline void Unk_WriteUnlock(volatile I64* p)
{
    __builtin_ia32_sfence();
    __atomic_exchange_n(p, 0, __ATOMIC_SEQ_CST);
}
static inline void Unk_ReadLock(volatile I64* p)
{
    for (;;) {
        const I64 v = *p & 0x7fffffffffffffffLL;
        auto observed = v;
        __atomic_compare_exchange_n(p, &observed, v + 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
        if (observed == v)
            break;
    }
    __builtin_ia32_lfence();
}
static inline void Unk_ReadUnlock(volatile I64* p)
{
    __builtin_ia32_sfence();
    __sync_fetch_and_sub(p, 1);
}

bool sub_0c74440(const Unk_Vec4* pSphere, const Unk_Vec4& a, const Unk_Vec4& b);   // segment vs sphere (xyz, w = radius) [I]

// @func 0x007c4000
SmokeBombList* sub_07c4000()
{
    static SmokeBombList s_list;
    return &s_list;
}

// @func 0x007c4070
void SmokeBombList::sub_07c4070(const Unk_Vec4& pos, float radius, float seconds)
{
    Unk_WriteLock(&m_lock);
    if (m_numSmokeBombs <= 0x12) {
        m_pos[m_numSmokeBombs] = pos;
        m_radius[m_numSmokeBombs] = radius;
        m_expireTick[m_numSmokeBombs] = (I32)(seconds * g_111ed78) + Unk_FrameTick();
        m_numSmokeBombs++;
    }
    Unk_WriteUnlock(&m_lock);
}

// @func 0x007c4100
// UNRESOLVED: empty function (no callers known in this TU).
void sub_07c4100()
{
}

// @func 0x007c4110
// CleanupList [N]: once per frame, swap-remove every expired cloud.
void SmokeBombList::CleanupList()
{
    Unk_WriteLock(&m_lock);
    const U64 frame = Unk_FrameNumber();
    if (m_lastFrame != frame) {
        m_lastFrame = frame;
        const I32 now = Unk_FrameTick();
        for (I32 i = 0; i < m_numSmokeBombs; i++) {
            if (now > m_expireTick[i]) {
                const I32 last = m_numSmokeBombs - 1;
                m_expireTick[i] = m_expireTick[last];
                m_pos[i] = m_pos[last];
                m_radius[i] = m_radius[last];
                i--;
                m_numSmokeBombs--;
            }
        }
        RECON_ASSERT(m_numSmokeBombs >= 0, "m_numSmokeBombs >= 0", kFile, "CleanupList", 0x43);
    }
    Unk_WriteUnlock(&m_lock);
}

// @func 0x007c4220
void SmokeBombList::sub_07c4220()
{
    Unk_WriteLock(&m_lock);
    m_numSmokeBombs = 0;
    Unk_WriteUnlock(&m_lock);
}

// @func 0x007c4260
bool SmokeBombList::sub_07c4260(const Unk_Vec4& pt)
{
    CleanupList();
    Unk_ReadLock(&m_lock);
    bool inside = false;
    for (I64 i = 0; i < m_numSmokeBombs; i++) {
        const __m128 d = _mm_sub_ps(m_pos[i].m, pt.m);
        if (m_radius[i] * m_radius[i] > _mm_cvtss_f32(UnkV_HSum3(_mm_mul_ps(d, d)))) {
            inside = true;
            break;
        }
    }
    Unk_ReadUnlock(&m_lock);
    return inside;
}

// @func 0x007c4330
bool SmokeBombList::sub_07c4330(const Unk_Vec4& a, const Unk_Vec4& b)
{
    CleanupList();
    Unk_ReadLock(&m_lock);
    bool hit = false;
    for (I64 i = 0; i < m_numSmokeBombs; i++) {
        const Unk_Vec4 sphere = _mm_blend_ps(_mm_set1_ps(m_radius[i]), m_pos[i].m, 7);
        if (sub_0c74440(&sphere, a, b)) {
            hit = true;
            break;
        }
    }
    Unk_ReadUnlock(&m_lock);
    return hit;
}

// @func 0x007c4400
I32 SmokeBombList::sub_07c4400()
{
    Unk_ReadLock(&m_lock);
    const I32 n = m_numSmokeBombs;
    Unk_ReadUnlock(&m_lock);
    return n;
}

// @func 0x007c4450
Unk_Vec4 SmokeBombList::sub_07c4450(I32 i)
{
    Unk_ReadLock(&m_lock);
    const Unk_Vec4 p = m_pos[i];
    Unk_ReadUnlock(&m_lock);
    return p;
}

// @func 0x007c44b0
float SmokeBombList::sub_07c44b0(I32 i)
{
    const I64 index = i; // Q14: Widen the signed slot before acquiring the read lock.
    Unk_ReadLock(&m_lock);
    const float r = m_radius[index];
    Unk_ReadUnlock(&m_lock);
    return r;
}
