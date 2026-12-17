// TU 1415 (0xc10b00..0xc12510, 23 functions; all 23 here).  Reconstruction by render-103.
//
// Path UNRESOLVED: no source-path string besides the per-TU helper pair.  The TU sits between TU 1414 and
// the water query system (TU 1416).  It is WATER code: the ripple manager g_1a93220 (Unk_RippleMgr,
// unk/ndlib-fx.h section render-103), a layer over the ripple grid of TU 1459 (manager +0x30).
//  * 0xc10da0 / 0xc10df0 / 0xc115d0 / 0xc119a0 / 0xc12380 queue ripple points and lines into the
//    per-frame block Unk_RippleFrame (created on demand, pointer at sub_09b1f00() +0x180);
//  * 0xc11ac0 (PreRenderFxWork) adds random rain ripples and fills the block's parameters;
//  * 0xc12200 (RenderFrameJob) hands the block to the GPU work of TU 1459.
// Script users: $script::add-ripple, add-line-ripple, set-rain-ripples-state, set-ripples-values,
// set-ripples-center-and-scale (nd-script-funcs.cpp).  Evidence: [V] from the image; roles [I].
#include <stddef.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"          // Unk_AllocContext, g_1524a70
#include "unk/corelib-memory.h"   // operator new(size, context, align)
#include "unk/cutscene.h"         // sub_0755580
#include "unk/gamelib-script.h"   // Unk_Vec3f
#include "unk/ndlib-util.h"       // sub_09b1f00
#include "unk/process.h"          // Unk_1524a70_18
#include "unk/render.h"           // Unk_177f750, Unk_RenderViewCtx
#include "unk/ndlib-fx.h"         // Unk_RippleMgr, Unk_FxWaterMgr, ripple grid functions (TU 1459)
#include "unk/ndphys.h"           // g_1a999a0

inline void* operator new(size_t, void* p) noexcept { return p; }   // placement new (no <new> here)

// @func 0x00c10b00 sym=_ZL11sub_0c10b00PcmPKcz
// @func 0x00c10bc0 sym=_ZL11sub_0c10bc0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c10b00, sub_0c10bc0)

// .data / .bss of this TU [V: no other TU refers to the first three].
uint32_t g_153d4b0 = 128;     // cells per side
float    g_153d4b4 = 15.0f;   // grid size in mode 0
float    g_153d4b8 = 15.0f;   // grid size in mode 1
uint8_t  g_1a93220[sizeof(Unk_RippleMgr)] __attribute__((aligned(16)));   // Unk_RippleMgr

// 0xc10df0: times and counters of the three kinds of caller.
static float   g_1a94428;   // last ripple time, kind 0
static float   g_1a9442c;   // kind 1
static float   g_1a94430;   // kind 2
static int32_t g_1a94434;   // calls since the last accepted one, kind 0
static int32_t g_1a94438;   // counts 0..10 over all calls; only written
static int32_t g_1a9443c;   // 0xc11ac0: counts updates while the centre ripple is on

static inline Unk_T1459RippleGrid* Grid(Unk_RippleMgr* pMgr) { return (Unk_T1459RippleGrid*)pMgr->m_0030; }
static inline const Unk_FxWaterMgr* WaterMgr() { return (const Unk_FxWaterMgr*)g_1a999a0; }
static inline float WaterTime() { return WaterMgr()->m_05e8 + WaterMgr()->m_05f0; }

inline Unk_RippleFrame::Unk_RippleFrame() : m_810(NULL), m_820()
{
    for (uint32_t i = 0; i < 40; i++) {
        for (uint32_t k = 0; k < 4; k++) {
            m_60[i][k] = 0.0f;
            m_2e0[i][k] = 0.0f;
            m_560[i][k] = 0.0f;
        }
    }
}

// The frame's ripple block; inlined everywhere, with create = true except in 0xc12110 and the plain reads.
static inline Unk_RippleFrame* GetFrame(bool create)
{
    Unk_RippleFrame*& pFrame = *(Unk_RippleFrame**)(sub_09b1f00() + 0x180);
    if (pFrame == NULL && create) {
        const Unk_AllocContext ctx = { 0x31 };
        pFrame = new (&ctx, 0x10) Unk_RippleFrame;
    }
    return pFrame;
}

// Makes sure the block exists and queues a point.  `weight` is never read by the callee; the image also
// passes the value a second time in xmm2, which the callee does not read either [V 0xc51390].
static inline void AddPoint(Unk_RippleMgr* pMgr, const float* pPos, bool skip, float weight, float value)
{
    GetFrame(true);
    sub_0c51390(Grid(pMgr), pPos, skip, weight, value);
}

static inline float Length(float x, float y, float z) { return sqrtf(x * x + y * y + z * z); }

// @func 0x00c10ce0
// Constructor; no caller (inlined in the static initialiser).
void sub_0c10ce0(Unk_RippleMgr* pMgr)
{
    pMgr->m_000c = 0.0f;
    pMgr->m_0010 = false;
    sub_0c51000(Grid(pMgr));
    new (&pMgr->m_0940) Unk_RippleValues;
    pMgr->m_1150 = true;
    pMgr->m_1151 = false;
    pMgr->m_0940.m_00 = 0;
}

// @func 0x00c10d70
// Sets the grid up with g_153d4b0 cells per side, one unit each.
void sub_0c10d70(Unk_RippleMgr* pMgr)
{
    sub_0c51090(Grid(pMgr), g_153d4b0, (float)g_153d4b0);
}

// @func 0x00c10d90
void sub_0c10d90(Unk_RippleMgr* pMgr)
{
    sub_0c51160(Grid(pMgr));
}

// @func 0x00c10da0
// 0xc10df0 with vectors.  No caller.
void sub_0c10da0(Unk_RippleMgr* pMgr, const Unk_Vec4f* pPos, const Unk_Vec4f* pVel, int32_t kind, uint32_t frames,
                 uint32_t unread5, uint32_t unread6, float value)
{
    float pos[4], vel[4];
    _mm_storeu_ps(pos, _mm_loadu_ps(pPos->m));
    _mm_storeu_ps(vel, _mm_loadu_ps(pVel->m));
    sub_0c10df0(pMgr, pos, vel, kind, frames, unread5, unread6, value);
}

// @func 0x00c10df0
// Ripples of a moving object, rate-limited by kind with state shared by all objects:
//  0: every call until `frames` calls were counted, then at most one per 0.02 s (a call in between still
//     reaches the grid, with skip = true, which only stamps its time);
//  1: one per 0.3 s at half value; sooner when both the speed and the distance from the last ripple exceed
//     0.5;
//  2: one per 3 s at a quarter of the value.
// Other kinds only advance the last counter.  `pVel` is read for kind 1 only.
void sub_0c10df0(Unk_RippleMgr* pMgr, const float* pPos, const float* pVel, int32_t kind, uint32_t frames,
                 uint32_t unread5, uint32_t unread6, float value)
{
    const float time = WaterTime();
    float* pLast = pMgr->m_0014;
    switch (kind) {
    case 0: {
        const float elapsed = time - g_1a94428;
        g_1a94434++;
        if ((uint32_t)g_1a94434 >= frames) {
            if (!(elapsed > 0.02f)) {
                AddPoint(pMgr, pPos, true, 1.0f, value);
                break;
            }
            g_1a94434 = 0;
            g_1a94428 = time;
        }
        AddPoint(pMgr, pPos, false, 1.0f, value);
        memcpy(pLast, pPos, 12);
        break;
    }
    case 1: {
        const float elapsed = time - g_1a9442c;
        if (elapsed > 0.3f) {
            AddPoint(pMgr, pPos, false, 0.1f, value * 0.5f);
            memcpy(pLast, pPos, 12);
            g_1a9442c = time;
        } else if (Length(pVel[0], pVel[1], pVel[2]) > 0.5f &&
                   Length(pPos[0] - pLast[0], pPos[1] - pLast[1], pPos[2] - pLast[2]) > 0.5f) {
            AddPoint(pMgr, pPos, false, 0.0f, value);
            memcpy(pLast, pPos, 12);
            g_1a9442c = time;
        } else if (elapsed > 0.6f) {   // never true after the first test; kept as in the image
            g_1a9442c = time;
            AddPoint(pMgr, pPos, false, 0.0f, value);
            memcpy(pLast, pPos, 12);
        }
        break;
    }
    case 2:
        if (time - g_1a94430 > 3.0f) {
            g_1a94430 = time;
            AddPoint(pMgr, pPos, false, 1.0f, value * 0.25f);
            memcpy(pLast, pPos, 12);
        }
        break;
    }
    g_1a94438 = g_1a94438 == 10 ? 0 : g_1a94438 + 1;
}

// Last ripple of one of the objects of 0xc115d0.
struct T1415_Stamp
{
    float m_pos[3];   // +0x00
    float m_time;     // +0x0c
    T1415_Stamp() {}
};

// @func 0x00c115d0
// Ripples of an object with an index: a point when it moved more than 0.025 from its last stamp, and once
// per 0.5 s a point with a tenth of the value that also renews the stamp.  Without an index (above 10) a
// point each time.  No caller.
// Original bug kept: the table has ten entries (0x1a94380..0x1a94420) and index 10 passes the test; in the
// image its position overlaps the table's initialisation guard and g_1a94428, its time is g_1a9442c.
void sub_0c115d0(Unk_RippleMgr* pMgr, uint32_t index, const Unk_Vec4f* pPos, float value)
{
    static T1415_Stamp s_stamps[10];   // 0x1a94380, guard 0x1a94420
    float pos[4];
    _mm_storeu_ps(pos, _mm_loadu_ps(pPos->m));
    if (index > 10) {
        AddPoint(pMgr, pos, false, 1.0f, value);
        return;
    }
    T1415_Stamp* pStamp = s_stamps + index;
    const float distance = Length(pos[0] - pStamp->m_pos[0], pos[1] - pStamp->m_pos[1], pos[2] - pStamp->m_pos[2]);
    const float time = WaterTime();
    const float elapsed = time - pStamp->m_time;
    if (distance > 0.025f)
        AddPoint(pMgr, pos, false, 0.0f, value);
    if (elapsed > 0.5f) {
        AddPoint(pMgr, pos, false, 0.0f, (float)(value * 0.1));
        memcpy(pStamp->m_pos, pos, 12);
        pStamp->m_time = time;
    }
}

// @func 0x00c119a0
// Adds one ripple point.  The third argument is not read.  UNRESOLVED: the image passes the low byte of
// the fourth on as the callee's bool (0xc11a97), so its original type is bool; `int` is the shared
// declaration's.
void sub_0c119a0(void* pRipples, const Unk_Vec3f* pPos, int unread, int skip, float weight, float value)
{
    AddPoint((Unk_RippleMgr*)pRipples, &pPos->x, (skip & 0xff) != 0, weight, value);
}

// @func 0x00c11ac0
// Per-frame update: queues the random rain ripples (interval and count from the render settings +0xe80 /
// +0xe84, count limited to 40) and the test ripple at the grid centre (every ninth update), then fills the
// frame block's parameters and updates the grid.
void sub_0c11ac0(Unk_RippleMgr* pMgr)
{
    const Unk_WaterSettings* pWater = &WaterMgr()->m_013c;
    const bool mode = pWater->m_0b2[0] || pMgr->m_1150;
    float size = mode ? g_153d4b8 : g_153d4b4;
    __m128 values;
    float  value4;
    if (pMgr->m_0940.m_00 != 0) {
        values = _mm_loadu_ps(pMgr->m_0940.m_20);
        value4 = pMgr->m_0940.m_20[4];
        size = pMgr->m_1154;
    } else {
        values = _mm_setr_ps(0.98f, 0.5f, mode ? 2.5f : 3.0f, 1.0f);
        value4 = 0.1f;
    }
    if (pWater->m_115) {
        values = _mm_loadu_ps(&pWater->m_118);
        value4 = pWater->m_11c[3];
    }
    pMgr->m_0010 = true;

    float step, rate;
    if (((const uint8_t*)&g_1524a70)[0xd8] != 0) {
        const float delta = g_1524a70.field_18->field_90.m_deltaTime;
        const float fixedStep =
            *(const int32_t*)((const uint8_t*)g_1524a70.field_00 + 0x2f64) != 0 ? 1.0f / 30.0f : 1.0f / 60.0f;
        step = delta > 0.0f ? fixedStep : delta;
        rate = delta > 0.0f ? 29.999998f : 0.0f;
    } else {
        // Object returned by the cutscene code; float at +0x38 of its +0x128 block.  Types UNRESOLVED.
        const uint8_t* pCutscene = (const uint8_t*)sub_0755580();
        step = pCutscene ? *(const float*)(*(const uint8_t* const*)(pCutscene + 0x128) + 0x38)
                         : g_1524a70.field_18->field_90.m_deltaTime;
        rate = 0.0f;
    }

    if (pMgr->m_1150 || pWater->m_0b2[0]) {
        const float time = WaterTime();
        const uint8_t* pSettings = (const uint8_t*)((const Unk_RenderViewCtx*)g_177f750.m_18)->m_10;
        if (time - pMgr->m_000c > *(const float*)(pSettings + 0xe80)) {
            pMgr->m_000c = time;
            int32_t count = *(const int32_t*)(pSettings + 0xe84);
            count = count < 0 ? 0 : (count > 40 ? 40 : count);
            sub_0c51210(Grid(pMgr), (uint32_t)count, (uint8_t*)GetFrame(true));
        }
    }
    if (pWater->m_0b2[1]) {
        if (g_1a9443c % 9 == 0)
            AddPoint(pMgr, pMgr->m_0020, false, 0.0f, 1.0f);
        g_1a9443c++;
    }

    Unk_RippleFrame* pFrame = GetFrame(true);
    pFrame->m_00 = 1;
    pFrame->m_04 = mode;
    pFrame->m_08 = size;
    pFrame->m_4c = g_1524a70.field_18->field_90.m_deltaTime == 0.0f ? 1.0f : 0.0f;
    pFrame->m_58 = step;
    pFrame->m_5c = rate;
    _mm_storeu_ps(pFrame->m_20, values);
    pFrame->m_20[4] = value4;
    sub_0c52bc0(Grid(pMgr), mode, size);
    sub_0c52a30(Grid(pMgr), (uint8_t*)pFrame);
    _mm_storeu_ps(pFrame->m_820, sub_0c51810().m);   // the image also passes the grid, unread
    memcpy(pFrame->m_834, pMgr->m_0030, 12);
}

// @func 0x00c12010
// Queues `count` random ripples.  No caller.
void sub_0c12010(Unk_RippleMgr* pMgr, uint32_t count)
{
    Unk_RippleFrame* pFrame = GetFrame(true);
    sub_0c51210(Grid(pMgr), count, (uint8_t*)pFrame);
}

// @func 0x00c12110
// The frame block, created when missing and `create` is set.  The manager is not read.  No caller.
Unk_RippleFrame* sub_0c12110(Unk_RippleMgr* pMgr, bool create)
{
    return GetFrame(create);
}

// @func 0x00c12200
void sub_0c12200(Unk_RippleMgr* pMgr)
{
    Unk_RippleFrame* pFrame = GetFrame(false);
    if (pFrame != NULL)
        sub_0c52af0(Grid(pMgr), (uint8_t*)pFrame);
}

// @func 0x00c12240
// Reset: rain ripples and override off, default size, grid marked for update.
void sub_0c12240(Unk_RippleMgr* pMgr)
{
    pMgr->m_1150 = false;
    pMgr->m_000c = WaterTime();
    pMgr->m_0940.m_00 = 0;
    sub_0c510e0(Grid(pMgr), g_153d4b4);
    sub_0c51150(Grid(pMgr));
}

// @func 0x00c122a0
void sub_0c122a0(Unk_RippleMgr* pMgr)
{
    pMgr->m_1150 = false;
}

// @func 0x00c122b0
// Empty.
void sub_0c122b0(Unk_RippleMgr* pMgr)
{
}

// @func 0x00c122c0
// Tail call of an empty function (the image passes the grid).
void sub_0c122c0(Unk_RippleMgr* pMgr)
{
    sub_0c51800((Unk_T1459RippleGrid*)pMgr->m_0030);
}

// @func 0x00c122d0
// Stores the override values and turns the override on.
void sub_0c122d0(void* pRipples, const Unk_RippleValues* pValues)
{
    Unk_RippleMgr* pMgr = (Unk_RippleMgr*)pRipples;
    memcpy(&pMgr->m_0940, pValues, sizeof(Unk_RippleValues));
    pMgr->m_0940.m_00 = 1;
}

// @func 0x00c12300
// Moves the grid.
void sub_0c12300(void* pRipples, const Unk_Vec3f* pCenter)
{
    Unk_RippleMgr* pMgr = (Unk_RippleMgr*)pRipples;
    sub_0c518b0(Grid(pMgr), &pCenter->x);
    memcpy(pMgr->m_0020, pCenter, 12);
}

// @func 0x00c12330
// The frame block's corner vector, or (0, 0, 0, 1) without a block.  The manager is not read.  The image
// returns pOut in rax (a function returning a vector); the shared declaration has no result.
void sub_0c12330(Unk_Vec4f* pOut, uint8_t* pRipples)
{
    const Unk_RippleFrame* pFrame = GetFrame(false);
    _mm_storeu_ps(pOut->m, pFrame != NULL ? _mm_loadu_ps(pFrame->m_820) : _mm_setr_ps(0.0f, 0.0f, 0.0f, 1.0f));
}

// @func 0x00c12370
// The ripple texture view.
void* sub_0c12370(uint8_t* pRipples)
{
    return sub_0c52ba0(Grid((Unk_RippleMgr*)pRipples));
}

// @func 0x00c12380
// Adds a ripple line from pA to pB.
void sub_0c12380(void* pRipples, const Unk_Vec3f* pA, const Unk_Vec3f* pB, float value)
{
    GetFrame(true);
    sub_0c51760(Grid((Unk_RippleMgr*)pRipples), &pA->x, &pB->x, value);
}

// @func 0x00c12480 sym=_GLOBAL__sub_I_tu_1415.cpp
// Static initialiser (.ctors slot 0x15555e0): constructs g_1a93220.
static struct T1415_StaticInit
{
    T1415_StaticInit() { sub_0c10ce0((Unk_RippleMgr*)g_1a93220); }
} s_rippleStaticInit;
