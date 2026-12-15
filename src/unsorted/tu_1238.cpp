// Reconstruction of TU 1238 (0xaa51f0..0xaa70ae, 32 functions, all here): the reflection plane
// manager g_179ca70 (12 plane records, per-view mode / id lists) and its setters.
// Reconstruction by render-45; sub_0aa6b60 by render-56; sub_0aa5810 by render-73.
//
// Path UNRESOLVED: no path string (only the per-TU helper pair's assert format).
// db/curated/tu_modules.csv gives ndlib/render (neighbour interpolation, medium).  The file name
// stays tu_1238.cpp (src/unsorted/AGENTS.md).
// Render evidence [V]: the setters are called by the script natives use-reflection-plane,
// use-reflection-plane-with-bbox, use-reflection-plane-with-corners and set-reflection-plane-info
// (nd-script-funcs.cpp, on g_179ca70) and by ndlib/water/water-mgr.cpp (TU 1420); sub_0aa5680 /
// sub_0aa56b0 / sub_0aa56e0 are called from GameInitInternal, GameFramePostRenderUpdate and
// GameFramePreRenderUpdate.  The prototypes keep the void* / uint32_t forms nd-script-funcs.cpp
// already uses.
//
// sub_0aa5810 (render-73) builds the plane record of a view from the scripted records: a jump
// table on the view mode 3..12 (cases 9 -> 10 -> 12 fall through), a function-local static
// record at 0x179d960 (guard 0x179da90) and the settings block g_1a85e50 +0x1044..+0x1054.
// `abi` reports xmm4..xmm7 read before written: they are the mode-5 lerp ends, set only inside
// the loop under the found flags (not arguments).  Its helper sub_0aa6b60 (render-56): the
// plane and four corners of a record attached to a joint of a game object.
//
// Layouts are file-local overlays: no other reconstructed TU touches the fields (callers pass
// g_179ca70 as void*).  Field names are by offset.
//
// The first two functions are the per-TU ndlib helper pair (code hashes 067a7c8b... and
// 0f68aaf4..., src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>

#include "unk/simd-vec.h"   // Unk_Vec4 (user-defined copy: records copy field by field [V 0xaa6550])
#include "unk/startup.h"    // g_1524a70 (field_00: game interface bytes, +0x2e7d)
#include "unk/ndphys.h"     // g_1a999a0
#include "unk/render.h"     // TU 1238 prototypes (render-45 section)
#include "unk/nd-tu-statics.h"
#include "unk/gamelib-script.h" // sub_0a7a3d0, g_1769bb0, sub_07dbfd0, sub_07e00e0, sub_07dcc00, sub_09f6a80, Locator
#include "unk/anim-layer.h"     // sub_09f88d0

// @func 0x00aa51f0 sym=_ZL11sub_0aa51f0PcmPKcz
// @func 0x00aa52b0 sym=_ZL11sub_0aa52b0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0aa51f0, sub_0aa52b0)

// One plane record, 0x130 bytes (stride [V 0xaa650f]).  Copies cover +0x00..+0x08 and
// +0x10..+0x124 only [V 0xaa6550, 0xaa5700].
struct Unk_179ca70Entry
{
    uint8_t  m_00;            // +0x00 valid (sub_0aa6db0 tests it)
    uint8_t  m_pad01[3];      // +0x01 cleared with the header by sub_0aa6500
    uint32_t m_04;            // +0x04 sub_0aa6880
    Unk_Vec4 m_10;            // +0x10 plane (sub_0aa66c0)
    Unk_Vec4 m_20[2];         // +0x20 plane copy / per-slot vectors (sub_0aa6a00, sub_0aa6a30)
    float    m_40[2];         // +0x40 per-slot floats (sub_0aa6a30)
    uint32_t m_48;            // +0x48 -1 when cleared; sub_0aa6850
    uint8_t  m_4c;            // +0x4c in use
    uint32_t m_50;            // +0x50 flags: 1, 2, 4, 8, 0x10, 0x20, 0xc0, 0x100 (setters below)
    uint32_t m_54;            // +0x54 id count (<= 4)
    uint32_t m_58[4];         // +0x58 ids
    Unk_Vec4 m_70;            // +0x70 bbox min (sub_0aa6a90)
    Unk_Vec4 m_80;            // +0x80 UNRESOLVED (copied only)
    Unk_Vec4 m_90;            // +0x90 bbox max
    Unk_Vec4 m_a0;            // +0xa0 UNRESOLVED (copied only)
    Unk_Vec4 m_b0;            // +0xb0 sub_0aa6a70
    Unk_Vec4 m_c0;            // +0xc0 UNRESOLVED (copied only)
    Unk_Vec4 m_d0[4];         // +0xd0 corners (sub_0aa6ac0)
    float    m_110;           // +0x110 sub_0aa6b10
    float    m_114;           // +0x114
    uint32_t m_118;           // +0x118 sub_0aa6b40
    uint32_t m_11c;           // +0x11c
    uint32_t m_120;           // +0x120 UNRESOLVED (copied only)

    Unk_179ca70Entry();
};

// Per-view block, stride 0x40 at +0xe60 [V 0xaa6700].
struct Unk_179ca70View
{
    uint32_t m_00;            // +0x00 mode (sub_0aa6700; nd-script-funcs passes 6, 7, 8, 0xc)
    uint8_t  pad_04[4];
    uint8_t  m_08;            // +0x08 sub_0aa6840
    uint8_t  pad_09[3];
    float    m_0c;            // +0x0c sub_0aa6830
    uint8_t  pad_10[0x10];
    uint32_t m_20;            // +0x20 id count (<= 4)
    uint32_t m_24[4];         // +0x24 ids
    uint8_t  pad_34[0xc];
};

struct Unk_179ca70
{
    uint32_t         m_00;            // +0x000 max of the records' m_48, at least 2 (sub_0aa6850)
    uint8_t          pad_04[0xc];
    Unk_179ca70Entry m_entries[12];   // +0x010 [0] from sub_0aa5810; scripted records start at [2]
    uint32_t         m_e50;           // +0xe50 scripted record count (<= 10)
    uint8_t          pad_e54[0xc];
    // INFERRED: two views; g_179ca70 ends before the function-local static at 0x179d960.
    Unk_179ca70View  m_views[2];      // +0xe60

    Unk_179ca70();
};

static inline Unk_179ca70* Mgr(void* p) { return (Unk_179ca70*)p; }
// The index is zero-extended and scaled in 64 bits after the two fixed entries (imul rax,0x130).
static inline Unk_179ca70Entry& Scripted(void* p, uint32_t idx) { return (&Mgr(p)->m_entries[2])[(U64)idx]; }

Unk_179ca70 g_179ca70;

// Defined below (sub_0aa56e0 precedes it in the image); returns the record by value.
Unk_179ca70Entry sub_0aa5810(const Unk_179ca70* pMgr, uint32_t view);
bool sub_0aa6b60(const Unk_179ca70Entry* e, Unk_Vec4* pPlane, Unk_Vec4* pCorners);   // defined below

// @func 0x00aa53d0 sym=_ZN16Unk_179ca70EntryC2Ev
Unk_179ca70Entry::Unk_179ca70Entry()
{
    m_4c = 0;
    m_00 = 0;
    m_04 = 0;
    m_48 = 0xffffffff;
    m_50 = 0;
    m_54 = 0;
}

// @func 0x00aa5400 sym=_ZN11Unk_179ca70C2Ev
// [V] Only the twelve records are constructed.
Unk_179ca70::Unk_179ca70()
{
}

// @func 0x00aa5680
// [V] Called from GameInitInternal: drops the scripted records unless g_1a999a0[0x248] is clear
// and the game interface byte +0x2e7d is set.
void sub_0aa5680(void* pMgr)
{
    if (g_1a999a0[0x248] != 0 || ((const uint8_t*)g_1524a70.field_00)[0x2e7d] == 0)
        Mgr(pMgr)->m_e50 = 0;
}

// @func 0x00aa56b0
// [V] Same body as sub_0aa5680; called from GameFramePostRenderUpdate.
void sub_0aa56b0(void* pMgr)
{
    if (g_1a999a0[0x248] != 0 || ((const uint8_t*)g_1524a70.field_00)[0x2e7d] == 0)
        Mgr(pMgr)->m_e50 = 0;
}

// @func 0x00aa56e0
// [V] Called from GameFramePreRenderUpdate: record 0 = sub_0aa5810(this, view 0).
void sub_0aa56e0(void* pMgr)
{
    Unk_179ca70Entry e = sub_0aa5810(Mgr(pMgr), 0);
    Mgr(pMgr)->m_entries[0] = e;
}

// Lerp of sub_0aa5810: b * t + a * (1 - t), t splatted [V 0xaa616f.., 0xaa623b.., 0xaa63d6..].
static inline __m128 T1238_Lerp(__m128 a, __m128 b, float t)
{
    return _mm_add_ps(_mm_mul_ps(b, _mm_set1_ps(t)), _mm_mul_ps(a, _mm_set1_ps(1.0f - t)));
}
// (x, y, z) of g_1a85e50 +0x1048 normalised (Dot3 + RsqrtNR); w = 0 [V 0xaa5841..0xaa58cc].
static inline __m128 T1238_SettingsDir()
{
    const float* d = (const float*)(g_1a85e50 + 0x1048);
    const __m128 v = _mm_setr_ps(d[0], d[1], d[2], 0.0f);
    return _mm_mul_ps(v, UnkV_RsqrtNR(UnkV_Dot3(v, v)));
}

// @func 0x00aa5810
// render-73.  The plane record of a view (record 0 of g_179ca70, sub_0aa56e0) [V]:
//  * g_1a85e50 +0x1044 set: a fixed record (valid, in use): plane = normalised settings vector
//    (+0x1048) with w = 0, box (-100, -1, -100) .. (100, 1, 100), +0xb0 = box centre.
//  * otherwise, while the frame-timing float g_1524a70.field_18 +0x60 is 0, the record of the
//    previous call (function-local static, 0x179d960, guard 0x179da90) is returned again.
//  * view mode 0 or no scripted record: an invalid record (stored as the new static).
//  * else the record is built from the scripted records by the view's mode, then stored as the
//    static: plane (default (1, 0, 0, 0); negated when the view's +0x08 flag is set), box
//    (default as above), centre (min + max) * RecipNR(2), corners, flags +0x50, mode +0x120.
//    The settings flag is re-read first (after the guard call): when set, the plane is the
//    settings vector with w = +0x1054, found, mode 0.
//    3: the first record whose id[0] is the view's id[0] (no in-use test), flags 0xc.
//    5: (>= 2 records) the first in-use records of this view whose id[0] / id[1] match the
//       view's id[0] / id[1]; lerp by the view's +0x0c, flags 0xc.
//    6, 7, 8: the last in-use record (its plane w negated, its corners), flags 0x1c for 8,
//       else 0xc.
//    9: (>= 2 records) both ends are the first in-use record of this view (no id test), lerp
//       by +0x0c; then falls into 10.
//    10: (>= 2 records) ends not yet found are taken as in 9, with their +0x40 float; t is
//       -d0 / (d1 - d0) (equal: 0 when d0 >= 0, else 1), clamped to [0, 1]; falls into 12.
//    12: n times sub_0aa6b60 on the record view + 2 (the index does not advance: original);
//       on success flags 0x1c0, found, plane w negated.
//    4, 11 and the rest: nothing.
// ORIGINAL (kept): ids +0x58 / +0x5c are written from two locals that only mode 5 assigns
// (the image stores whatever the registers hold [V 0xaa5ead]); the corners are copied
// uninitialised unless a mode sets them; the other record fields of the temporary
// (+0x20..+0x40, +0x60, +0x80, ...) are copied uninitialised.
Unk_179ca70Entry sub_0aa5810(const Unk_179ca70* pMgr, uint32_t view)
{
    const __m128 boxMin = _mm_setr_ps(-100.0f, -1.0f, -100.0f, 0.0f);
    const __m128 boxMax = _mm_setr_ps(100.0f, 1.0f, 100.0f, 0.0f);
    if (*(const int32_t*)(g_1a85e50 + 0x1044) != 0) {
        Unk_179ca70Entry e;
        e.m_4c = 1;
        e.m_00 = 1;
        e.m_10 = Unk_Vec4(_mm_blend_ps(T1238_SettingsDir(), _mm_setzero_ps(), 8));
        e.m_70 = Unk_Vec4(boxMin);
        e.m_90 = Unk_Vec4(boxMax);
        e.m_b0 = Unk_Vec4(_mm_mul_ps(UnkV_RecipNR(_mm_set1_ps(2.0f)), _mm_add_ps(boxMin, boxMax)));
        return e;
    }

    static Unk_179ca70Entry s_entry;
    if (*(const float*)((const uint8_t*)g_1524a70.field_18 + 0x60) == 0.0f)
        return s_entry;

    const uint32_t n = pMgr->m_e50;
    const Unk_179ca70View& v = pMgr->m_views[view];
    uint32_t mode = v.m_00;
    if (mode == 0 || n == 0) {
        Unk_179ca70Entry e;
        e.m_4c = 1;
        e.m_00 = 0;
        s_entry = e;
        return e;
    }

    const __m128 half = UnkV_RecipNR(_mm_set1_ps(2.0f));
    Unk_Vec4 plane(_mm_set_ss(1.0f));
    const uint8_t flip = v.m_08;
    __m128 vmin = boxMin;
    __m128 vmax = boxMax;
    Unk_Vec4 corners[4];
    bool found = false;
    uint32_t flags = 0;
    uint32_t id0, id1;   // ORIGINAL: only mode 5 assigns them (see above)
    bool f0 = false, f1 = false;
    __m128 p0, min0, max0, p1, min1, max1;

    if (*(const int32_t*)(g_1a85e50 + 0x1044) != 0) {
        found = true;
        mode = 0;
        plane = Unk_Vec4(_mm_blend_ps(T1238_SettingsDir(), _mm_set1_ps(*(const float*)(g_1a85e50 + 0x1054)), 8));
    } else {
        switch (mode) {
        case 3: {
            const uint32_t id = v.m_24[0];
            for (uint64_t i = 0; i < n; ++i) {
                const Unk_179ca70Entry& e = pMgr->m_entries[i + 2];
                if (e.m_58[0] == id) {
                    found = true;
                    flags = 0xc;
                    plane = e.m_10;
                    vmin = e.m_70.m;
                    vmax = e.m_90.m;
                    break;
                }
            }
            break;
        }
        case 5:
            if (n >= 2) {
                for (uint32_t i = 0; i < n; ++i) {
                    const Unk_179ca70Entry& e = pMgr->m_entries[i + 2];
                    if (!e.m_4c || e.m_48 != view)
                        continue;
                    if (!f0 && e.m_58[0] == v.m_24[0]) {
                        p0 = e.m_10.m;
                        min0 = e.m_70.m;
                        max0 = e.m_90.m;
                        f0 = true;
                        id0 = e.m_58[0];
                    }
                    if (!f1 && e.m_58[1] == v.m_24[1]) {
                        p1 = e.m_10.m;
                        min1 = e.m_70.m;
                        max1 = e.m_90.m;
                        id1 = e.m_58[0];
                        f1 = true;
                    }
                }
                if (f0 && f1) {
                    const float t = v.m_0c;
                    flags = 0xc;
                    found = true;
                    plane = Unk_Vec4(T1238_Lerp(p0, p1, t));
                    vmin = T1238_Lerp(min0, min1, t);
                    vmax = T1238_Lerp(max0, max1, t);
                }
            }
            break;
        case 6:
        case 7:
        case 8: {
            const uint32_t kind = (mode == 8) ? 0x1c : 0xc;
            for (uint32_t i = 0; i < n; ++i) {
                const Unk_179ca70Entry& e = pMgr->m_entries[i + 2];
                if (!e.m_4c)
                    continue;
                found = true;
                flags = kind;
                const __m128 p = e.m_10.m;
                plane = Unk_Vec4(_mm_blend_ps(p, _mm_sub_ps(_mm_setzero_ps(), UnkV_Splat3(p)), 8));
                vmin = e.m_70.m;
                vmax = e.m_90.m;
                corners[0] = e.m_d0[0];
                corners[1] = e.m_d0[1];
                corners[2] = e.m_d0[2];
                corners[3] = e.m_d0[3];
            }
            break;
        }
        case 9:
            if (n >= 2) {
                for (uint32_t i = 0; i < n; ++i) {
                    const Unk_179ca70Entry& e = pMgr->m_entries[i + 2];
                    if (!e.m_4c || e.m_48 != view)
                        continue;
                    if (!f0) {
                        p0 = e.m_10.m;
                        min0 = e.m_70.m;
                        max0 = e.m_90.m;
                        f0 = true;
                    }
                    if (!f1) {
                        p1 = e.m_10.m;
                        min1 = e.m_70.m;
                        max1 = e.m_90.m;
                        f1 = true;
                    }
                }
                if (f0 && f1) {
                    const float t = v.m_0c;
                    found = true;
                    flags = 0xc;
                    plane = Unk_Vec4(T1238_Lerp(p0, p1, t));
                    vmin = T1238_Lerp(min0, min1, t);
                    vmax = T1238_Lerp(max0, max1, t);
                }
            }
            // fall through [V 0xaa627d, 0xaa62e8]
        case 10:
            if (n >= 2) {
                float d0 = 0.0f, d1 = 0.0f;
                for (uint32_t i = 0; i < n; ++i) {
                    const Unk_179ca70Entry& e = pMgr->m_entries[i + 2];
                    if (!e.m_4c || e.m_48 != view)
                        continue;
                    if (!f0) {
                        p0 = e.m_10.m;
                        min0 = e.m_70.m;
                        max0 = e.m_90.m;
                        d0 = e.m_40[0];
                        f0 = true;
                    }
                    if (!f1) {
                        p1 = e.m_10.m;
                        min1 = e.m_70.m;
                        max1 = e.m_90.m;
                        d1 = e.m_40[0];
                        f1 = true;
                    }
                }
                if (f0 && f1) {
                    float t;
                    if (d0 == d1)
                        t = (0.0f <= d0) ? 0.0f : 1.0f;
                    else
                        t = (0.0f - d0) / (d1 - d0);
                    t = _mm_cvtss_f32(_mm_max_ps(_mm_min_ps(_mm_set1_ps(t), _mm_set1_ps(1.0f)), _mm_setzero_ps()));
                    found = true;
                    flags = 0xc;
                    plane = Unk_Vec4(T1238_Lerp(p0, p1, t));
                    vmin = T1238_Lerp(min0, min1, t);
                    vmax = T1238_Lerp(max0, max1, t);
                }
            }
            // fall through [V 0xaa639e, 0xaa6418]
        case 12:
            for (uint32_t i = 0; i < n; ++i) {
                if (sub_0aa6b60(&pMgr->m_entries[view + 2], &plane, corners)) {
                    flags = 0x1c0;
                    found = true;
                    const __m128 p = plane.m;
                    plane = Unk_Vec4(_mm_blend_ps(p, _mm_sub_ps(_mm_setzero_ps(), UnkV_Splat3(p)), 8));
                }
            }
            break;
        default:
            break;
        }
    }

    if (flip)
        plane = Unk_Vec4(_mm_sub_ps(_mm_setzero_ps(), plane.m));
    Unk_179ca70Entry e;
    e.m_4c = 1;
    e.m_00 = found;
    e.m_50 = flags;
    e.m_10 = plane;
    e.m_70 = Unk_Vec4(vmin);
    e.m_90 = Unk_Vec4(vmax);
    e.m_b0 = Unk_Vec4(_mm_mul_ps(half, _mm_add_ps(vmin, vmax)));
    e.m_d0[0] = corners[0];
    e.m_d0[1] = corners[1];
    e.m_d0[2] = corners[2];
    e.m_d0[3] = corners[3];
    e.m_120 = mode;
    e.m_58[0] = id0;
    e.m_58[1] = id1;
    s_entry = e;
    return e;
}

// @func 0x00aa64e0
// [V] Empty.
void sub_0aa64e0(void* pMgr)
{
    (void)pMgr;
}

// @func 0x00aa64f0
// [V] The record array (+0x10).
void* sub_0aa64f0(void* pMgr)
{
    return Mgr(pMgr)->m_entries;
}

// @func 0x00aa6500
// [V] Opens the next scripted record (no bound check) and returns its index.
uint32_t sub_0aa6500(void* pRefl)
{
    uint32_t idx = Mgr(pRefl)->m_e50++;
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    __builtin_memset(reinterpret_cast<unsigned char*>(&e), 0, 8);  // m_00 through m_04, including m_pad01.
    e.m_48 = 0xffffffff;
    e.m_4c = 0;
    e.m_50 = 0;
    e.m_54 = 0;
    return idx;
}

// @func 0x00aa6550
// [V] Appends a copy of *pSrc (at most 10 scripted records) and marks it in use.
void sub_0aa6550(void* pRefl, const void* pSrc)
{
    Unk_179ca70* p = Mgr(pRefl);
    if (p->m_e50 > 9)
        return;
    p->m_entries[p->m_e50 + 2] = *(const Unk_179ca70Entry*)pSrc;
    p->m_entries[p->m_e50 + 2].m_4c = 1;
    p->m_e50++;
}

// @func 0x00aa66c0
void sub_0aa66c0(void* pRefl, uint32_t idx, const Unk_Vec4* pPlane)
{
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_4c = 1;
    e.m_10 = *pPlane;
    e.m_20[0] = *pPlane;
    e.m_48 = 0;
}

// @func 0x00aa6700
void sub_0aa6700(void* pRefl, int a, int mode)
{
    Mgr(pRefl)->m_views[(uint32_t)a].m_00 = (uint32_t)mode;
}

// @func 0x00aa6710
// [V] At most 4 ids; larger counts are ignored entirely.
void sub_0aa6710(void* pRefl, uint32_t view, uint32_t count, const uint32_t* pIds)
{
    if (count > 4)
        return;
    Unk_179ca70View& v = Mgr(pRefl)->m_views[view];
    v.m_20 = count;
    for (uint32_t i = 0; i < count; ++i)
        v.m_24[i] = pIds[i];
}

// @func 0x00aa6830
void sub_0aa6830(void* pRefl, uint32_t view, float f)
{
    Mgr(pRefl)->m_views[view].m_0c = f;
}

// @func 0x00aa6840
void sub_0aa6840(void* pRefl, uint32_t view)
{
    Mgr(pRefl)->m_views[view].m_08 = 1;
}

// @func 0x00aa6850
// [V] m_00 = max(m_00, value, 2), unsigned.
void sub_0aa6850(void* pRefl, uint32_t idx, uint32_t value)
{
    Unk_179ca70* p = Mgr(pRefl);
    Scripted(pRefl, idx).m_48 = value;
    uint32_t m = (p->m_00 > value) ? p->m_00 : value;
    p->m_00 = (m > 2) ? m : 2;
}

// @func 0x00aa6880
void sub_0aa6880(void* pRefl, uint32_t idx, uint32_t value)
{
    Scripted(pRefl, idx).m_04 = value;
}

// @func 0x00aa68a0
void sub_0aa68a0(void* pRefl, uint32_t idx)
{
    Scripted(pRefl, idx).m_50 |= 1;
}

// @func 0x00aa68c0
void sub_0aa68c0(void* pRefl, uint32_t idx)
{
    Scripted(pRefl, idx).m_50 |= 2;
}

// @func 0x00aa68e0
// [V] At most 4 ids; larger counts are ignored entirely.
void sub_0aa68e0(void* pRefl, uint32_t idx, uint32_t count, const uint32_t* pIds)
{
    if (count > 4)
        return;
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_54 = count;
    for (uint32_t i = 0; i < count; ++i)
        e.m_58[i] = pIds[i];
}

// @func 0x00aa6a00
void sub_0aa6a00(void* pRefl, uint32_t idx, uint32_t slot, const Unk_Vec4* pV)
{
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_50 |= 4;
    e.m_20[slot] = *pV;
}

// @func 0x00aa6a30
void sub_0aa6a30(void* pRefl, uint32_t idx, uint32_t slot, const Unk_Vec4* pV, float f)
{
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_50 |= 0x20;
    e.m_20[slot] = *pV;
    e.m_40[slot] = f;
}

// @func 0x00aa6a70
void sub_0aa6a70(void* pRefl, uint32_t idx, const Unk_Vec4* pV)
{
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_50 |= 8;
    e.m_b0 = *pV;
}

// @func 0x00aa6a90
void sub_0aa6a90(void* pRefl, uint32_t idx, const Unk_Vec4* pMin, const Unk_Vec4* pMax)
{
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_50 |= 4;
    e.m_70 = *pMin;
    e.m_90 = *pMax;
}

// @func 0x00aa6ac0
void sub_0aa6ac0(void* pRefl, uint32_t idx, const Unk_Vec4* pCorners)
{
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_50 |= 0x10;
    e.m_d0[0] = pCorners[0];
    e.m_d0[1] = pCorners[1];
    e.m_d0[2] = pCorners[2];
    e.m_d0[3] = pCorners[3];
}

// @func 0x00aa6b10
void sub_0aa6b10(void* pRefl, uint32_t idx, float f0, float f1)
{
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_50 |= 0xc0;
    e.m_110 = f0;
    e.m_114 = f1;
}

// @func 0x00aa6b40
void sub_0aa6b40(void* pRefl, uint32_t idx, uint32_t a, uint32_t b)
{
    Unk_179ca70Entry& e = Scripted(pRefl, idx);
    e.m_50 |= 0x100;
    e.m_118 = a;
    e.m_11c = b;
}

// @func 0x00aa6b60
// render-56.  Plane and corners from a joint (flag 0x100 records, sub_0aa6b40 / sub_0aa6b10):
// the process with user id m_118, its game object (sub_07dbfd0), joint m_11c and the joint
// locator.  The rotation's X / Y axes scaled by m_110 / 2 and m_114 / 2 span the four corners
// (w = 1) around the joint position; the plane is the Z axis with w = dot3(position, Z).
// False when an id is 0, a size is not positive or a look-up fails.  Caller sub_0aa5810.
bool sub_0aa6b60(const Unk_179ca70Entry* e, Unk_Vec4* pPlane, Unk_Vec4* pCorners)
{
    if (e->m_118 == 0)
        return false;
    if (e->m_11c == 0)
        return false;
    if (e->m_110 <= 0.0f)
        return false;
    if (e->m_114 <= 0.0f)
        return false;
    Unk_AttachObj* pObj = sub_07dbfd0(sub_0a7a3d0(&g_1769bb0, e->m_118));
    if (pObj == NULL)
        return false;
    const I32 joint = sub_07e00e0((Process*)pObj, e->m_11c);
    if (joint < 0)
        return false;
    void* pJoints = sub_09f88d0(sub_07dcc00((Process*)pObj));
    if (pJoints == NULL)
        return false;
    const Locator* pLoc = sub_09f6a80(pJoints, joint);
    const __m128 q = pLoc->m_rot.m;
    const __m128 pos = pLoc->m_pos.m;
    const __m128 x = UnkV_Splat0(q), y = UnkV_Splat1(q), z = UnkV_Splat2(q), w = UnkV_Splat3(q);
    const __m128 sq = _mm_mul_ps(q, q);
    const __m128 xz = _mm_mul_ps(x, z), wy = _mm_mul_ps(w, y), wx = _mm_mul_ps(w, x);
    const __m128 yz = _mm_mul_ps(y, z), xy = _mm_mul_ps(x, y), wz = _mm_mul_ps(w, z);
    const __m128 sx = UnkV_Splat0(sq), sy = UnkV_Splat1(sq), sz = UnkV_Splat2(sq);
    const __m128 zero = _mm_setzero_ps();
    __m128 axisX = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_sub_ps(zero, _mm_add_ps(sy, sz)), _mm_sub_ps(xz, wy)),
                                   _mm_add_ps(xy, wz));
    __m128 axisY = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_sub_ps(xy, wz), _mm_add_ps(yz, wx)),
                                   _mm_sub_ps(zero, _mm_add_ps(sx, sz)));
    __m128 axisZ = _mm_unpackhi_ps(_mm_unpackhi_ps(_mm_add_ps(xz, wy), _mm_sub_ps(zero, _mm_add_ps(sx, sy))),
                                   _mm_sub_ps(yz, wx));
    axisX = _mm_add_ps(_mm_add_ps(axisX, axisX), _mm_set_ss(1.0f));
    axisY = _mm_add_ps(_mm_add_ps(axisY, axisY), _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f));
    axisZ = _mm_add_ps(_mm_add_ps(axisZ, axisZ), _mm_setr_ps(0.0f, 0.0f, 1.0f, 0.0f));
    const __m128 dx = _mm_mul_ps(_mm_set1_ps(0.5f * e->m_110), axisX);
    const __m128 dy = _mm_mul_ps(axisY, _mm_set1_ps(0.5f * e->m_114));
    const __m128 a = _mm_add_ps(pos, dx);
    const __m128 b = _mm_sub_ps(pos, dx);
    const __m128 one = _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f);
    pCorners[0] = Unk_Vec4(_mm_blend_ps(_mm_add_ps(dy, a), one, 8));
    pCorners[1] = Unk_Vec4(_mm_blend_ps(_mm_add_ps(dy, b), one, 8));
    pCorners[2] = Unk_Vec4(_mm_blend_ps(_mm_sub_ps(b, dy), one, 8));
    pCorners[3] = Unk_Vec4(_mm_blend_ps(_mm_sub_ps(a, dy), one, 8));
    const __m128 d = UnkV_HSum3(_mm_mul_ps(_mm_permute_ps(pos, 0x64), axisZ));
    *pPlane = Unk_Vec4(_mm_insert_ps(axisZ, d, 0x30));
    return true;
}

// @func 0x00aa6db0
// [V] Reads record idx of the whole array (no +2 offset).  The index is the eighth argument
// (stack +0x10); the seventh is never read.  UNRESOLVED: what the seventh argument is.
bool sub_0aa6db0(const void* pRefl, Unk_Vec4* pPlane, Unk_Vec4* pMin, Unk_Vec4* pMax, Unk_Vec4* pCorners,
                 uint32_t* pId, uint32_t unused7, uint32_t idx)
{
    (void)unused7;
    const Unk_179ca70Entry& e = ((const Unk_179ca70*)pRefl)->m_entries[idx];
    if (!e.m_00)
        return false;
    *pPlane = e.m_10;
    *pMin = e.m_70;
    *pMax = e.m_90;
    pCorners[0] = e.m_d0[0];
    pCorners[1] = e.m_d0[1];
    pCorners[2] = e.m_d0[2];
    pCorners[3] = e.m_d0[3];
    *pId = e.m_58[0];
    return true;
}

// @func 0x00aa6e30 sym=_GLOBAL__sub_I_tu_1238.cpp
// [V] Constructs g_179ca70 (sub_0aa5400 inlined: the twelve record constructors).

// A compiler-only fence keeps the startup stores from folding into static data.
static struct Unk_Initaa6e30
{
    Unk_Initaa6e30() { __atomic_signal_fence(__ATOMIC_RELEASE); }
} s_retainStartup;
