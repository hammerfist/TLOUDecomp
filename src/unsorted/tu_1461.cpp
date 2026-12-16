// tu_1461.cpp
//
// Reconstruction of TU 1461 (0xc52f40..0xc53795, 19 functions).  Reconstruction by render-51:
// 19 of 19.  Module label ndlib/render/particle (db/curated/tu_modules.csv, neighbour
// interpolation).
//
// Path UNRESOLVED: no path string besides the per-TU helper pair.  The content is WATER code,
// not particle code [N strings]: debug text of the water manager ("Number of Water Units",
// "Water time", "Clipmap active", "Shape wave", "Rain"), and the script observer whose messages
// name it "WaterMgr::MaterialDescObserver" (OnSymbolImported / OnModuleImported).  The
// observer's constructor 0xc536d0 is called by 0xc17510 of water-mgr.cpp (TU 1420) on
// g_1a999a0 +0x3d30, and both handlers call 0xc18790 of that TU on g_1a999a0.  The TU is
// probably a second water source file (or a header's out-of-line copies); the label is kept as
// recorded.
//
// g_1a999a0 (the water manager, unk/ndphys.h) is read by raw offsets as in the other users.
// The first two functions are the per-TU ndlib helper pair (src/include/unk/nd-tu-statics.h).
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>             // puts
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/msg.h"           // sub_0c84640 (PrintToActiveMsgOutput), sub_0c85090
#include "unk/startup.h"       // g_177f750
#include "unk/render.h"        // MsgSetThreadChannel, sub_0c18790, g_153d6f0, g_1aa2e10, sub_0c63920
#include "unk/ndphys.h"        // g_1a999a0

// @func 0x00c52f40 sym=_ZL11sub_0c52f40PcmPKcz
// @func 0x00c53000 sym=_ZL11sub_0c53000PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c52f40, sub_0c53000)

// @func 0x00c53120
// Empty (no caller found).
void sub_0c53120() {}

// @func 0x00c53130
// Empty (no caller found).
void sub_0c53130() {}

// @func 0x00c53140
// Empty (no caller found).
void sub_0c53140() {}

static inline __m128 T1461_Load(const uint8_t* p) { return _mm_loadu_ps((const float*)p); }

// @func 0x00c53150
// Water manager debug text, part 1 (channel 2, white): clipmap flag (+0x38dc), local space
// (+0x2c0), water time (+0x5e8 + +0x5f0, previous +0x5f4, delta +0x5ec, offset +0x5f0), the
// clipmap / displacement rows (time +0x3920 / +0x392c and five flags each), amplitudes
// (+0x3590..+0x35a0) and the four grid positions (+0x37d0, +0x3810, +0x3850, +0x3890).  The
// "grid2" label repeated for the fourth grid is in the original strings.  No caller found.
void sub_0c53150(const uint8_t* pMgr)
{
    sub_0c85090(2, 0xffffffff);
    MsgSetThreadChannel(2);
    sub_0c84640("Clipmap active: %s\n", g_153d6f0[pMgr[0x38dc]]);
    MsgSetThreadChannel(2);
    const __m128 local = T1461_Load(pMgr + 0x2c0);
    sub_0c84640("Local space: %5.3f %5.3f %5.3f\n", (double)local[0], (double)local[1], (double)local[2]);
    MsgSetThreadChannel(2);
    const float offset = *(const float*)(pMgr + 0x5f0);
    sub_0c84640("     Water time:   %5.3f  prev:  %5.3f delta: %5.3f offset %5.3f\n",
                (double)(offset + *(const float*)(pMgr + 0x5e8)), (double)*(const float*)(pMgr + 0x5f4),
                (double)*(const float*)(pMgr + 0x5ec), (double)offset);
    MsgSetThreadChannel(2);
    sub_0c84640("                 Time    Grid0 Grid1 Grid2 Flow Shape\n");
    MsgSetThreadChannel(2);
    sub_0c84640("     Clipmap:   %5.3f    %s    %s    %s    %s   %s\n", (double)*(const float*)(pMgr + 0x3920),
                g_153d6f0[pMgr[0x3924]], g_153d6f0[pMgr[0x3925]], g_153d6f0[pMgr[0x3926]],
                g_153d6f0[pMgr[0x392a]], g_153d6f0[pMgr[0x3929]]);
    MsgSetThreadChannel(2);
    sub_0c84640("Displacement:   %5.3f    %s    %s    %s    %s   %s\n", (double)*(const float*)(pMgr + 0x392c),
                g_153d6f0[pMgr[0x3930]], g_153d6f0[pMgr[0x3931]], g_153d6f0[pMgr[0x3932]],
                g_153d6f0[pMgr[0x3936]], g_153d6f0[pMgr[0x3935]]);
    MsgSetThreadChannel(2);
    sub_0c84640("Amplitude gers: %5.2f, grid0: %5.2f, grid1: %5.2f, grid2: %5.2f, grid2: %5.2f\n",
                (double)*(const float*)(pMgr + 0x3590), (double)*(const float*)(pMgr + 0x3594),
                (double)*(const float*)(pMgr + 0x3598), (double)*(const float*)(pMgr + 0x359c),
                (double)*(const float*)(pMgr + 0x35a0));
    MsgSetThreadChannel(2);
    const __m128 g0 = T1461_Load(pMgr + 0x37d0);
    const __m128 g1 = T1461_Load(pMgr + 0x3810);
    const __m128 g2 = T1461_Load(pMgr + 0x3850);
    const __m128 g3 = T1461_Load(pMgr + 0x3890);
    sub_0c84640("Pos grid0: (%5.2f, %5.2f) grid1: (%5.2f, %5.2f), grid2: (%5.2f, %5.2f), grid2: (%5.2f, %5.2f)\n",
                (double)g0[0], (double)g0[2], (double)g1[0], (double)g1[2], (double)g2[0], (double)g2[2],
                (double)g3[0], (double)g3[2]);
}

// @func 0x00c53390
// Empty (no caller found).
void sub_0c53390() {}

// Water unit node of the manager's list at +0x108 (ring, next pointer at +0x00) [V 0xc533d0].
struct Unk_T1461WaterUnit
{
    Unk_T1461WaterUnit* m_next;   // +0x00
    uint8_t  pad_08[0x24];
    uint8_t  m_2c;                // +0x2c counted as "Active"
    uint8_t  m_2d;                // +0x2d counted as "Visible"
};

// @func 0x00c533a0
// Water manager debug text, part 2: unit counts (total +0x138, active / visible from the unit
// list), the rendering and memory counts of buffer set +0x638 (+0x3d10 / +0x3d18 / +0x3d20 /
// +0x3d28), the allowed counts (+0x298 / +0x29c); with mode +0x154 >= 3 the rain line (always
// "No ", id -1; cells / quads from (g_177f750 +0x28) +0xe88 / +0xe94) and the shape-wave line;
// then the unit table header in grey.  The per-unit rows are gone: with +0x153 set the list is
// walked without printing anything (kept as compiled).
void sub_0c533a0(const uint8_t* pMgr)
{
    const Unk_T1461WaterUnit* pHead = (const Unk_T1461WaterUnit*)(pMgr + 0x108);
    int32_t active = 0;
    int32_t visible = 0;
    for (const Unk_T1461WaterUnit* p = pHead->m_next; p != pHead; p = p->m_next) {
        active += p->m_2c;
        visible += p->m_2d;
    }
    const uint8_t* pRain = *(uint8_t* const*)((const uint8_t*)&g_177f750 + 0x28);
    sub_0c85090(2, 0xffffffff);
    MsgSetThreadChannel(2);
    sub_0c84640("Number of Water Units: %d  Active:%d  Visible:%d,]\n", *(const int32_t*)(pMgr + 0x138), active,
                visible);
    MsgSetThreadChannel(2);
    uint32_t set = *(const uint32_t*)(pMgr + 0x638);
    sub_0c84640("Rendering vertices: %d, indices: %d\n", ((const int32_t*)(pMgr + 0x3d10))[set],
                ((const int32_t*)(pMgr + 0x3d18))[set]);
    MsgSetThreadChannel(2);
    set = *(const uint32_t*)(pMgr + 0x638);
    sub_0c84640("Memory usage. Vertices: %6d, indices: %6d\n", ((const int32_t*)(pMgr + 0x3d20))[set],
                ((const int32_t*)(pMgr + 0x3d28))[set]);
    MsgSetThreadChannel(2);
    sub_0c84640("     Allowed. Vertices: %6d, indices: %6d\n", *(const int32_t*)(pMgr + 0x298),
                *(const int32_t*)(pMgr + 0x29c));
    // Q14: written as !(mode < 3): the original compares with 3 (jb), not 2 (jbe).
    if (!(*(const uint32_t*)(pMgr + 0x154) < 3)) {
        MsgSetThreadChannel(2);
        sub_0c84640("Rain: %s, id: %d cells: %d quads: %d\n", g_153d6f0[0], -1, *(const int32_t*)(pRain + 0xe88),
                    *(const int32_t*)(pRain + 0xe94));
        MsgSetThreadChannel(2);
        // Q14: the label is looked up before the two vector loads, as in the original.
        const char* pOn = g_153d6f0[g_1aa2e10[0x1680]];
        const __m128 c = T1461_Load(g_1aa2e10 + 0x1690);
        const __m128 s = T1461_Load(g_1aa2e10 + 0x16c0);
        sub_0c84640("Shape wave %s, center %5.3f %5.3f %5.3f, scale: %5.3f %5.3f %5.3f\n",
                    pOn, (double)c[0], (double)c[1], (double)c[2], (double)s[0],
                    (double)s[1], (double)s[2]);
    }
    sub_0c85090(2, 0xff808080);
    MsgSetThreadChannel(2);
    sub_0c84640("Act  Vis Tech     Id  [ Dc ODc]   Lvel     Anim  Lvel  Mat   Mat\n");
    MsgSetThreadChannel(2);
    sub_0c84640("                                   off      off   idx  idx   Wtr Id\n");
    if (pMgr[0x153]) {
        // UNRESOLVED: the per-unit rows were compiled out; only the walk remains [V 0xc5359b].
        for (volatile const Unk_T1461WaterUnit* p = pHead->m_next; p != pHead; p = p->m_next) {
        }
    }
    sub_0c85090(2, 0xffffffff);
}

// @func 0x00c535e0
// Empty (no caller found).
void sub_0c535e0() {}

// @func 0x00c535f0
// Empty (no caller found).
void sub_0c535f0() {}

// @func 0x00c53600
// Unpacks the packed normal (+0x0c) of 63 x 63 records (0x20 bytes, rows 0x800 bytes apart) and
// discards the results; before that, an empty 63-iteration loop.  Both are what remains of a
// compiled-out debug pass (kept as compiled).  No caller found.
void sub_0c53600(const uint8_t* pGrid, bool enable)
{
    for (volatile int i = 0x3f; i != 0; --i) {   // INFERRED: the image counts eax down without a body
    }
    if (!enable)
        return;
    for (uint64_t row = 0; row < 0x3f; ++row) {
        const uint8_t* p = pGrid + row * 0x800;
        for (uint64_t col = 0; col < 0x3f; ++col) {
            float x, y, z;
            sub_0c63920(*(const uint32_t*)(p + col * 0x20 + 0xc), &x, &y, &z);
        }
    }
}

// @func 0x00c536a0
// Empty (no caller found).
void sub_0c536a0() {}

// @func 0x00c536b0
// Empty (no caller found).
void sub_0c536b0() {}

// @func 0x00c536c0
// Empty (no caller found).
void sub_0c536c0() {}

// ---------------------------------------------------------------------------
// Script observer base: file-local copy of the declaration in id-group.cpp /
// nd-effect-control.cpp (no shared header yet).  Its constructor is inlined here.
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
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, Unk_ScriptObserverArg arg);
    virtual void vf_18(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, uint64_t f, uint64_t g,
                       Unk_ScriptObserverArg arg);   // 0x17f00 (base)
    virtual void vf_20(uint32_t a, uint32_t b, uint32_t key, uint64_t d, Unk_ScriptObserverArg arg);   // 0x2de70
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
    virtual void vf_30(uint32_t a, Unk_ScriptObserverArg arg, uint64_t c, uint64_t d, uint64_t e);   // 0x56680
    virtual void vf_38(uint32_t a, Unk_ScriptObserverArg arg);   // 0x17f20

    Unk_ScriptObserver* m_next;   // +0x08
    Unk_ScriptObserver* m_prev;   // +0x10
    uint32_t            m_key;    // +0x18
    const char*         m_file;   // +0x20
    uint32_t            m_line;   // +0x28
};

// WaterMgr::MaterialDescObserver [N: puts strings in both handlers], vtable 0x14f42c0 (8 slots:
// D2 0xc53780, D0 0xc53790, +0x10 0xc53710, +0x28 0xc53750, the others base code).  Placeholder
// class name; the embedded instance is g_1a999a0 +0x3d30 [V 0xc176ab].
class Unk_WaterMaterialDescObserver : public Unk_ScriptObserver
{
public:
    Unk_WaterMaterialDescObserver();
    virtual ~Unk_WaterMaterialDescObserver();
    virtual void vf_10(uint32_t a, uint32_t b, uint32_t key, uint64_t d, uint64_t e, Unk_ScriptObserverArg arg);
    virtual void vf_28(uint32_t a, Unk_ScriptObserverArg arg);
};

// @func 0x00c536d0
// Constructor (key 0x9403aa7e, file "", line 0).
Unk_WaterMaterialDescObserver::Unk_WaterMaterialDescObserver() : Unk_ScriptObserver("", 0, "", 0x9403aa7e) {}

// @func 0x00c53710
// OnSymbolImported [N]: reloads the water materials (0xc18790) for symbol 0x422d70be; the
// unconditional second message and call follow in the image as well, so a match does it twice
// (kept as compiled).
void Unk_WaterMaterialDescObserver::vf_10(uint32_t a, uint32_t, uint32_t, uint64_t, uint64_t, Unk_ScriptObserverArg)
{
    if (a == 0x422d70be) {
        puts("MaterialDescObserver::OnSymbolImported");
        sub_0c18790(g_1a999a0);
    }
    puts("MaterialDescObserver::OnSymbolImported");
    sub_0c18790(g_1a999a0);
}

// @func 0x00c53750
// OnModuleImported [N]: reloads (0xc18790) for module 0xa3f70b53.
void Unk_WaterMaterialDescObserver::vf_28(uint32_t a, Unk_ScriptObserverArg)
{
    if (a == 0xa3f70b53) {
        puts("WaterMgr::MaterialDescObserver::OnModuleImported");
        sub_0c18790(g_1a999a0);
    }
}

// @func 0x00c53790 sym=_ZN29Unk_WaterMaterialDescObserverD0Ev
// @func 0x00c53780
Unk_WaterMaterialDescObserver::~Unk_WaterMaterialDescObserver() {}
