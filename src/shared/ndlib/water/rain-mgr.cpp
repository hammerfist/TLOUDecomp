// rain-mgr.cpp
//
// TU 1417 (0xc12f60..0xc151f7, 36 functions).  Reconstruction by o55-ndanim-13.
// Original path (assert file string at 0x118f663):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/water/rain-mgr.cpp
//
// The rain manager: one instance (.bss 0x1a94480, here g_rainMgr) holding two rain units
// (0x1280 bytes each: a simulation object of TU 1424 at +0x80, a buffer of g_1a94444 bytes and a
// draw object), two per-screen view blocks and the rain materials found by name in the level's
// material list ('Cannot find materials for rain, talk to Carlos').  Each frame the render job
// (sub_0c13e20) sets up the enabled units (SetupRain [N]) and runs their simulation, as a job
// (RainJob [N]) when m_2550 is set; the scene renderer adds the draw objects to its list
// (sub_0c145c0, pass 0x1a).  Layouts: unk/ndlib-water.h.
//
// The manager object is named g_rainMgr in C++ with the symbol g_1a94480: other TUs declare
// that symbol as `uint8_t g_1a94480[]` (unk/movie.h, unk/render.h), which this TU includes.
// For the same reason 0xc135a0 and 0xc144b0 keep the free-function prototypes of unk/render.h.
//
// 0xc147d0 (constant block and element upload) and 0xc14e40 (the draw object's render slot) by render-97,
// on the layouts of unk/ndlib-fx.h (Unk_FxRainUnit, Unk_RainParams).
#include "unk/nd-tu-statics.h"
#include "unk/assert.h"          // RECON_ASSERT, RECON_ASSERTF
#include "unk/startup.h"         // Unk_AllocContext, Unk_JobDesc, sub_0c6ad30, sub_0c6b090, sub_0c84610, sub_0c84a70, sub_0c812c0
#include "unk/corelib-memory.h"  // operator new overloads
#include "unk/job.h"             // Unk_JobNameRecord, sub_0002570
#include "unk/ndlib-util.h"      // sub_09b1f00, Unk_MaterialTable
#include "unk/render.h"          // Unk_177f750, Unk_FrameParams, Unk_NgenMaterial, Unk_DrawItemTable, ...
#include "unk/script.h"          // LookupPointer
#include "unk/ndphys.h"          // g_1a999a0
#include "unk/ndlib-fx.h"        // Unk_FxRainUnit, Unk_RainParams, Unk_RainJob
#include "unk/ndlib-water.h"

#include <stdio.h>
#include <x86intrin.h>


static const char s_file[] = "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/water/rain-mgr.cpp";

// Gnm pixel-shader binary as 0xc13830 patches it.  File-local view (only this TU touches it in
// this form); INFERRED: input-semantic table after a word table whose length is the top byte of
// +0x00, entries of two bytes whose low byte is the semantic index.
struct Unk_RainPsInput
{
    uint16_t m_index : 8;      // [V 0xc139c0: u16 load, +0xff, byte store]
    uint16_t m_rest  : 8;
};
struct Unk_RainPsShader
{
    uint32_t m_00;             // +0x00 [V 0xc1399d] top byte: words before the input table
    uint8_t  pad_04[0x34];
    uint8_t  m_numInputs;      // +0x38 [V 0xc139a2]
};

// @func 0x00c12f60 sym=_ZL11sub_0c12f60PcmPKcz
// @func 0x00c13020 sym=_ZL11sub_0c13020PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c12f60, sub_0c13020)

// Frame parameters as this TU reads them [V 0xc13e67, 0xc14267, 0xc140c5].
static inline Unk_FrameParams* RainFrameParams()
{
    return (Unk_FrameParams*)sub_09b1f00();
}

// @func 0x00c13190
// Reset of a unit: clears the flags and allocates its buffer (context 5), then initialises the
// simulation over it.
void Unk_RainUnit::sub_0c13190()
{
    m_id   = 0;
    m_04   = 0;
    m_0c   = false;
    m_0d   = false;
    m_0e   = false;
    m_10   = 0;
    m_14   = false;
    m_1208 = false;
    m_11f0.m_10 = g_1a94444;
    m_11f0.m_14 = 0;
    Unk_AllocContext ctx;
    ctx.field_00 = 5;
    m_11f0.m_00 = new (&ctx) uint8_t[m_11f0.m_10];
    sub_0c1aed0(&m_sim, g_153d4d0, 0, g_1a94444, m_11f0.m_00, 0, 0);
}

// @func 0x00c13230
// Constructor (the units' members and the view blocks are constructed inline).
Unk_RainMgr::Unk_RainMgr() : m_2504(true), m_2508(0), m_2550(true), m_5448(false), m_54a0(0)
{
    __atomic_exchange_n(&m_5490, 0, __ATOMIC_SEQ_CST);
    m_counters[0] = NULL;
    m_counters[1] = NULL;
}

// @func 0x00c135a0
// Creates the draw objects of both units (caller render-mgr.cpp, p = g_1a94480).
void sub_0c135a0(uint8_t* p, Unk_GfxDevice* pDevice)
{
    Unk_RainMgr* pMgr = (Unk_RainMgr*)p;
    pMgr->m_units[0].sub_0c135d0(pDevice);
    pMgr->m_units[1].sub_0c135d0(pDevice);
}

// @func 0x00c135d0
// The draw object: a 0x8d0-byte constant buffer, a structured buffer of g_153d4d0 0x40-byte
// elements and an index buffer of 200 quads (two triangles 0,2,1 / 0,3,2 each).
void Unk_RainUnit::sub_0c135d0(Unk_GfxDevice* pDevice)
{
    Unk_AllocContext ctx;
    ctx.field_00 = 5;
    m_1210 = new (&ctx, 0x10) Unk_RainDrawable;

    uint32_t memType = 0x10;
    sub_0b49500(&m_1210->m_20, pDevice, &memType, 0x8d0, 7, NULL);

    Unk_AllocContext ctx2;
    ctx2.field_00 = 0x10;
    sub_0b495f0(&m_1210->m_28, pDevice, &ctx2, 0x40, g_153d4d0, 7, NULL);

    // INFERRED: buffer description {0x960 bytes, 8} and {type 2, stride 2 << 16} (the layout
    // sub_0b495f0 builds for its own buffers).
    uint64_t desc[2];
    desc[0] = 0x800000960ull;
    desc[1] = 0x20002ull;
    uint16_t indices[1200];
    uint32_t v = 0;
    for (int64_t i = 0; i < 1200; i += 6) {
        indices[i + 0] = v;
        indices[i + 1] = v | 2;
        indices[i + 2] = v | 1;
        indices[i + 3] = v;
        indices[i + 4] = v | 3;
        indices[i + 5] = v | 2;
        v += 4;
    }
    Unk_AllocContext ctx3;
    ctx3.field_00 = 0x10;
    sub_0b43500(&m_1210->m_40, pDevice, &ctx3, desc, indices, 0x39, 1);
    m_1208 = true;
}

// @func 0x00c13750
// [N assert function 'Init']: no units, no override; looks the material names up and adds the
// two units.
void Unk_RainMgr::Init(const Unk_RainMgrArgs* pArgs)
{
    m_numUnits = 0;
    m_548c = false;
    m_548d = false;
    m_5484 = 0.0f;
    m_5488 = 0.0f;
    sub_0c13810(pArgs);
    bool result = sub_0c13830();
    RECON_ASSERTF(result, "result", s_file, "Init", 0x74, "Cannot find materials for rain, talk to Carlos");
    sub_0c13a40(0x6f5b20d2);
    sub_0c13a40(0x6218060b);
}

// @func 0x00c13810
void Unk_RainMgr::sub_0c13810(const Unk_RainMgrArgs* pArgs)
{
    m_2510 = pArgs->m_sid;
    m_2518 = pArgs->m_names;
}

// Case-insensitive prefix compare (inlined; ASCII 'A'..'Z' only) [V 0xc138ef..0xc13946].
static inline uint8_t RainToLower(uint8_t c)
{
    return (uint8_t)(c + ((uint8_t)(c - 'A') < 26 ? 0x20 : 0));
}
static inline bool RainNameMatches(const char* pPattern, const char* pName)
{
    for (char c = *pPattern; c != 0; c = *pPattern) {
        char n = *pName;
        if (n == 0)
            return false;
        if (RainToLower((uint8_t)c) != RainToLower((uint8_t)n))
            return false;
        pName++;
        pPattern++;
    }
    return true;
}

// @func 0x00c13830
// Finds the rain materials: every material of the level's list whose name starts with one of the
// rain material names is recorded under that name's index; for each of its parameters whose
// pixel shader's first input semantic index is 16, all input semantic indices are decremented.
// Stops when every name has been found.  False only when there is no level list.
bool Unk_RainMgr::sub_0c13830()
{
    m_5400 = 0;
    if (m_2540 == NULL || m_2540->m_1b0 == NULL)
        return false;
    Unk_MaterialTable* pList = m_2540->m_1b0->m_d0;
    m_53f8 = pList;
    const Unk_RainMaterialNames* pNames = m_2518;
    if (pNames == NULL || pList->count == 0)
        return true;
    for (uint64_t i = 0; i < pList->count; i++) {
        Unk_NgenMaterial* pMat = *(Unk_NgenMaterial**)((uint8_t*)pList->entries + i * 0x28);
        const char* pMatName = (const char*)sub_0b6bdd0(pMat);
        for (int64_t j = 0; j < pNames->m_count; j++) {
            if (!RainNameMatches(pNames->m_entries[j].m_name, pMatName))
                continue;
            m_5358[j] = pMat;
            for (uint64_t k = 0; k < pMat->m_00; k++) {
                Unk_NgenMatParam** ppParams = m_5358[j]->m_08;
                if (ppParams == NULL || ppParams[k] == NULL || ppParams[k]->m_10 == NULL)
                    continue;
                Unk_RainPsShader* pShader = *(Unk_RainPsShader**)*ppParams[k]->m_10->m_30;
                uint32_t skip = pShader->m_00 >> 24;
                if (pShader->m_numInputs == 0)
                    continue;
                Unk_RainPsInput* pInputs = (Unk_RainPsInput*)((uint8_t*)pShader + skip * 4 + 0x3c);
                if (*(uint8_t*)pInputs != 0x10)
                    continue;
                for (int64_t n = 0; n < pShader->m_numInputs; n++)
                    pInputs[n].m_index--;
            }
            m_5350++;
        }
        if (m_5350 == (uint32_t)pNames->m_count)
            break;
    }
    return true;
}

// @func 0x00c13a40
// Adds a unit (at most two; the count is compared unsigned): reset, string id `sid`, level, and
// its material.
void Unk_RainMgr::sub_0c13a40(uint32_t sid)
{
    if (m_numUnits > 1)
        return;
    Unk_RainUnit& u = m_units[m_numUnits];
    u.sub_0c13190();
    u.m_0c = false;
    u.m_0d = false;
    u.m_04 = sid;
    u.m_20 = false;
    u.m_28 = m_2540;
    u.m_38 = NULL;
    u.m_48 = NULL;
    u.m_id = m_numUnits;
    sub_0c13bc0(m_numUnits);
    m_numUnits++;
}

// @func 0x00c13b70
void Unk_RainMgr::sub_0c13b70()
{
    m_2518 = (const Unk_RainMaterialNames*)LookupPointer(m_2510);
}

// @func 0x00c13ba0
void Unk_RainMgr::sub_0c13ba0(Unk_RainLevel* pLevel, bool second)
{
    if (second)
        m_2548 = pLevel;
    else
        m_2540 = pLevel;
}

// Material-table entry of `id`, NULL when absent (sub_0afe0f0 returns -1) [V 0xc13c6c].
static inline const void* RainFindMaterial(Unk_MaterialTable* pTable, uint32_t id)
{
    uint32_t index = sub_0afe0f0(pTable, id);
    if (index == 0xffffffffu)
        return NULL;
    return (const uint8_t*)pTable->entries + (uint64_t)index * 0x28;
}

// @func 0x00c13bc0
// Loads the material of unit `index`: looked up by id in the second level's table first, then in
// the first level's.  Returns before the cached data is copied only when neither level has a
// table.
void Unk_RainMgr::sub_0c13bc0(uint32_t index)
{
    Unk_RainLevel* pFirst = m_2540;
    if (pFirst == NULL)
        return;
    const Unk_RainMaterialNames* pNames = m_2518;
    if (pNames == NULL)
        return;
    Unk_RainUnit& u = m_units[index];
    if (u.m_10 >= (uint32_t)pNames->m_count)
        return;
    Unk_RainLevel* pSecond = m_2548;
    uint32_t id = pNames->m_entries[u.m_10].m_sid;
    printf("Trying to load rain material '%s' !!!!!!!!!!!\n", "");
    sub_0c84610(6);
    sub_0c84a70("Trying to load rain material '%s' !!!!!!!!!!!\n", "");

    bool secondHasTable = false;
    const void* pEntry = NULL;
    if (pSecond != NULL && pSecond->m_178 != NULL) {
        secondHasTable = true;
        pEntry = RainFindMaterial(pSecond->m_178, id);
    }
    if (pEntry != NULL) {
        u.m_38 = pEntry;
    } else if (Unk_MaterialTable* pTable = pFirst->m_178) {
        u.m_38 = RainFindMaterial(pTable, id);
    } else {
        u.m_38 = NULL;
        if (!secondHasTable)
            return;
    }
    if (sub_0c13d70(&u))
        u.m_0d = true;
}

// @func 0x00c13d20
// Reloads the materials of both units.
void Unk_RainMgr::sub_0c13d20()
{
    for (uint32_t i = 0; i < 2; i++) {
        m_units[i].m_38 = NULL;
        m_units[i].m_0d = false;
        sub_0c13bc0(i);
    }
}

// @func 0x00c13d70
// Copies the cached per-unit data when there is some (m_5400).
bool Unk_RainMgr::sub_0c13d70(Unk_RainUnit* pUnit)
{
    if (m_5400 == 0)
        return false;
    uint32_t id = pUnit->m_id;
    pUnit->m_40 = m_5408[id];
    pUnit->m_48 = m_5418[id];
    pUnit->m_18 = m_5428[id];
    return true;
}

// @func 0x00c13db0
// Pre-process update (caller PreProcessUpdate).
void Unk_RainMgr::sub_0c13db0()
{
    m_2520 = false;
    sub_0c144e0();
    m_2508 = 0;
}

// @func 0x00c13e00
void Unk_RainMgr::sub_0c13e00(Unk_RainLevel* pLevel)
{
    m_2540 = pLevel;
}

// @func 0x00c13e10
void Unk_RainMgr::sub_0c13e10()
{
}

// @func 0x00c13e20
// Render-frame update (caller RenderFrameJob): when the water system is active (g_1a999a0 +0x100)
// and rain is enabled or forced (m_5448), sets up every unit whose settings block is enabled and
// whose state flag (or m_5448) is set; the view blocks are refreshed once, before the first unit.
void Unk_RainMgr::sub_0c13e20()
{
    if (!g_1a999a0[0x100])
        return;
    if (!m_2504 && !m_5448)
        return;
    // Settings blocks at +0xe60 (unit 0) and +0xf20 (unit 1); first U32: enabled [V 0xc13f04].
    uint8_t* pSettings = (uint8_t*)RainFrameParams()->m_0d8[1];
    if (pSettings == NULL)
        return;
    Unk_RainState* pState = sub_0c140b0();
    bool viewsDone = false;
    for (uint64_t i = 0; i < 2; i++) {
        Unk_RainUnit& u = m_units[i];
        u.m_0d = false;
        u.m_0e = false;
        uint32_t enabled = i == 0 ? *(uint32_t*)(pSettings + 0xe60) : *(uint32_t*)(pSettings + 0xf20);
        if (enabled == 0)
            continue;
        if (!pState->m_20[i] && !m_5448)
            continue;
        if (!viewsDone) {
            sub_0c14120();
            viewsDone = true;
        }
        u.m_e88 = true;
        SetupRain(&u);
    }
}

// @func 0x00c140b0
// The rain state of the current frame parameters, created on first use (NULL without frame
// parameters).
Unk_RainState* sub_0c140b0(void)
{
    Unk_FrameParams* pFrame = RainFrameParams();
    // The state stays the integer m_188 until the return: set-rain-state (0xc14520) keeps the
    // store through the NULL result, which a pointer-typed merge would let the compiler drop.
    uint64_t state = 0;
    if (pFrame != NULL) {
        state = pFrame->m_188;
        if (state == 0) {
            Unk_AllocContext ctx;
            ctx.field_00 = 0x45;
            Unk_RainState* pState = (Unk_RainState*)operator new(0x30, &ctx, 0x10);
            pFrame->m_188 = (uint64_t)pState;
            pState->m_00 = 50.0f;
            // One 16-byte store of a .rodata vector: m_10 is written as a whole vector.
            _mm_storeu_ps(pState->m_10, _mm_setr_ps(0.0f, -1.0f, 0.0f, 0.0f));
            pState->m_20[0] = false;
            pState->m_20[1] = false;
            state = (uint64_t)pState;
        }
    }
    return (Unk_RainState*)state;
}

// Vector helpers (inlined): xyz negation with the sign mask {-0, -0, -0, +0}, xyz store.
static inline __m128 RainNegate3(__m128 v)
{
    return _mm_xor_ps(v, _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0.0f));
}
static inline void RainStore3(float* p, __m128 v)
{
    p[0] = v[0];
    p[1] = v[1];
    p[2] = v[2];
}

// @func 0x00c14120
// Refreshes the view blocks: one per screen, with the render camera 0 position and the negated
// axes of rows 2 and 0.
void Unk_RainMgr::sub_0c14120()
{
    for (uint32_t i = 0; i < g_177f750.m_88; i++) {
        const Unk_RenderViewCtx* pView = (const Unk_RenderViewCtx*)(g_177f750.m_18 + (uint64_t)i * 0x38);
        Unk_RainView& view = m_views[i];
        sub_0c0ef80(this, pView, &view);
        view.m_1560 = pView;
        const uint8_t* pCam = (const uint8_t*)sub_0aa82a0(0);
        __m128 row2 = *(const __m128*)(pCam + 0x220);
        __m128 row3 = *(const __m128*)(pCam + 0x230);
        __m128 row0 = *(const __m128*)(pCam + 0x200);
        RainStore3(view.m_100, row3);
        RainStore3(view.m_10c, RainNegate3(row2));
        RainStore3(view.m_118, RainNegate3(row0));
    }
}

// @func 0x00c14220
// [N assert function 'SetupRain'] Sets up one unit for the frame (type 0 and type 1 have their
// own settings block and set-up function in TU 1418), hands the buffer to the simulation and runs
// it: as a job ('RainJob', counter m_counters[m_id]) when m_2550 is set, else directly.
void Unk_RainMgr::SetupRain(Unk_RainUnit* pUnit)
{
    Unk_FrameParams* pFrame = RainFrameParams();
    if (pFrame->m_0d8[1] == 0)
        return;
    const Unk_RenderViewCtx* pView = (const Unk_RenderViewCtx*)g_177f750.m_18;
    sub_0abb190(pView);
    void* pD8 = (void*)pFrame->m_0d8[0];
    uint8_t* pSettings = (uint8_t*)pFrame->m_0d8[1];
    uint32_t type = pUnit->m_id;
    if (type == 1) {
        sub_0c153e0(this, pUnit, *(uint32_t*)(pSettings + 0xf30));
        sub_0c15fe0(this, &pUnit->m_sim.m_080, pSettings + 0xf20, pD8, pView, m_views);
    } else if (type == 0) {
        sub_0c153e0(this, pUnit, *(uint32_t*)(pSettings + 0xe74));
        sub_0c15430(this, &pUnit->m_sim.m_080, pSettings + 0xe60, pD8, pView, m_views);
    }
    pUnit->m_0d = true;
    pUnit->m_sim.m_080 = type;
    pUnit->m_sim.m_084 = 0;
    pUnit->m_sim.m_220 = pUnit->m_11f0;
    pUnit->m_0f = true;
    if (m_2550) {
        m_5430 = true;
        RECON_ASSERT(m_counters[pUnit->m_id] == NULL, "m_counters[rainUnit.m_id] == NULL", s_file, "SetupRain",
                     0x28c);
        Unk_JobDesc desc;
        desc.field_00 = RainJob;
        desc.field_08 = (uint64_t)&pUnit->m_sim;
        desc.field_10[0] = 0;
        desc.field_10[1] = 0;
        desc.field_10[2] = 0;
        desc.field_10[3] = 0;
        desc.field_10[4] = 0;
        desc.field_38 = 0;
        sub_0c6ad30(&desc, 1, &m_counters[pUnit->m_id], "", 0, "", 5, 0x3f);
    } else {
        sub_0c1af10(&pUnit->m_sim);
    }
}

// @func 0x00c14440
void Unk_RainMgr::sub_0c14440()
{
}

// @func 0x00c14450
// Waits for the unit jobs (counters reach 0) and forgets their counters.
void Unk_RainMgr::sub_0c14450()
{
    if (!m_2550)
        return;
    for (int i = 0; i < 2; i++) {
        if (m_counters[i]) {
            sub_0c6b090(m_counters[i], 0, 0);
            m_counters[i] = NULL;
        }
    }
}

// @func 0x00c144b0
// True when either unit was set up this frame (caller render-mgr.cpp, p = g_1a94480).
bool sub_0c144b0(const uint8_t* p)
{
    const Unk_RainMgr* pMgr = (const Unk_RainMgr*)p;
    return pMgr->m_units[0].m_e88 || pMgr->m_units[1].m_e88;
}

// @func 0x00c144d0
// [N job-name record 'RainJob'] Runs the simulation of one unit.
void RainJob(uint64_t arg)
{
    sub_0c1af10((Unk_RainSim*)arg);
}

// @func 0x00c144e0
// Moves the intensity override to the previous-frame fields and clears the per-frame flags.
void Unk_RainMgr::sub_0c144e0()
{
    m_548d = m_548c;
    m_5488 = m_5484;
    m_548c = false;
    m_5484 = 0.0f;
    m_units[0].m_0c = false;
    m_units[1].m_0c = false;
}

// @func 0x00c14520
// set-rain-state: enables or disables unit `index` in the frame's rain state.
void Unk_RainMgr::sub_0c14520(bool on, int32_t index)
{
    Unk_RainState* pState = sub_0c140b0();
    pState->m_20[index] = on;
}

// @func 0x00c145a0
// Caller RunCameras.
void Unk_RainMgr::sub_0c145a0()
{
    m_views[0].m_170 = false;
    m_views[1].m_170 = false;
}

// @func 0x00c145b0
void Unk_RainMgr::sub_0c145b0()
{
}

// @func 0x00c145c0
// Adds the draw objects of the units that were set up to the draw list (pass 0x1a only), key
// 0x9000000000, after filling their constant buffer (sub_0c147d0) and material.
void Unk_RainMgr::sub_0c145c0(Unk_GfxContext* pCtx, void* a2, Unk_DrawItemTable* pList, void* a4, void* a5,
                              void* a6, void* a7, void* a8, uint32_t a9, int32_t pass, void* a11, void* a12)
{
    // Q14: Combine the rain enable flag with the render pass guard.
    const int disabled = !m_2504;
    if (pass != 0x1a || disabled)
        return;
    for (int i = 0; i < 2; i++) {
        Unk_RainUnit& u = m_units[i];
        if (!u.m_0f)
            continue;
        u.m_0f = false;
        if (u.m_1210 == NULL)
            continue;
        u.sub_0c147d0(pCtx);
        u.m_1210->sub_0c14e30(m_5358[u.m_10]);

        // corelib/containers/page-table.h Allocate (inlined).
        uint64_t currPage = pList->m_count >> 10;
        RECON_ASSERT(currPage < 16, "currPage < kNumPages", ".\\corelib/containers/page-table.h", "Allocate",
                     0x2d);
        if (pList->m_pages[currPage] == NULL) {
            Unk_AllocContext ctx;
            ctx.field_00 = pList->m_allocCtx;
            pList->m_pages[currPage] = (Unk_DrawItem*)sub_0c812c0(0x4000, &ctx, 0x10);
            pList->m_pageCount[currPage] = 0;
        }
        pList->m_count++;
        Unk_DrawItem* pItem = &pList->m_pages[currPage][pList->m_pageCount[currPage]++];
        pItem->m_key = 0x9000000000ull;
        pItem->m_pDrawable = u.m_1210;
    }
}

template <typename T>
static inline T& Rain_At(void* p, size_t off) { return *(T*)((uint8_t*)p + off); }
template <typename T>
static inline const T& Rain_At(const void* p, size_t off) { return *(const T*)((const uint8_t*)p + off); }

static inline const Unk_RenderViewCtx* Rain_View(uint32_t i)
{
    return (const Unk_RenderViewCtx*)(g_177f750.m_18 + (size_t)i * 0x38);
}

static inline Unk_RainJob* Rain_Job(Unk_FxRainUnit* pUnit) { return (Unk_RainJob*)((uint8_t*)pUnit + 0x80); }

// Constant block of the rain shaders (0x8d0 bytes) as 0xc147d0 fills it; +0xf0..+0x12f and +0x8c4.. are
// never written.  File-local; roles follow the parameters the fields come from.
struct Rain_Constants
{
    uint32_t  m_000;        // type
    uint32_t  m_004;        // quads, at most 200
    float     m_008;        // width
    float     m_00c;        // height
    float     m_010;        // time
    float     m_014;        // previous time
    float     m_018;        // delta time
    float     m_01c;        // turbulence
    float     m_020;        // params +0x8c
    float     m_024;        // params +0x90
    float     m_028;        // cell size
    float     m_02c;        // spacing
    float     m_030;        // params +0x94
    float     m_034;        // texture slots
    float     m_038;        // 1 / texture slots
    uint32_t  m_03c;        // water manager +0x1e4, type open
    uint32_t  m_040;        // 0
    float     m_044;        // scale
    float     m_048;        // in-curve scale
    uint32_t  m_04c;        // params +0x1d0
    float     m_050;        // motion blur active, converted from an integer
    float     m_054;        // motion blur cell
    float     m_058;        // motion blur distance
    float     m_05c;        // motion blur curve
    uint32_t  m_060;        // params +0x70
    uint32_t  m_064;        // params +0x74
    float     m_068;        // motion blur in
    float     m_06c;        // motion blur out
    Unk_Vec4f m_070[4];     // position, previous position, two directions; w = 0
    Unk_Vec4f m_0b0[4];     // params +0xe0
    uint8_t   pad_0f0[0x40];
    Unk_Vec4f m_130[4];     // params +0xa0
    Unk_Vec4f m_170[4];     // params +0x120
    Unk_Vec4f m_1b0[4];     // params +0x160
    Unk_Vec4f m_1f0[99];    // params +0x470
    Unk_Vec4f m_820;        // light +0xf0
    Unk_Vec4f m_830;        // light +0x40
    Unk_Vec4f m_840;        // light +0x20
    Unk_Vec4f m_850;
    Unk_Vec4f m_860[4];     // from the light's matrix
    Unk_Vec4f m_8a0;
    Unk_Vec4f m_8b0;        // light +0x10, or 0
    uint32_t  m_8c0;        // the light fields are set
    uint8_t   pad_8c4[0xc];
};
static_assert(sizeof(Rain_Constants) == 0x8d0, "Rain_Constants");

// One element of the vertex job's buffer (0x40 bytes); the last eight bytes are not copied [V 0xc14d70].
struct Rain_Element
{
    Unk_Vec4f m_00[3];
    uint32_t  m_30;
    uint32_t  m_34;
    uint32_t  pad_38[2];
};

static inline void Rain_SetVec3(Unk_Vec4f& out, const float* v)
{
    UnkR_Store(out, _mm_setr_ps(v[0], v[1], v[2], 0.0f));
}

// @func 0x00c147d0
// Uploads a unit: the constant block (the parameters, then light number +0x780 of the view's light object
// when sub_0a65ea0 accepts the object; the same light as in post-shading-win.cpp 0xb8a4f0) and the
// elements the vertex job wrote to the current buffer, at most g_153d4d0.
void Unk_RainUnit::sub_0c147d0(Unk_GfxContext* pCtx)
{
    Unk_FxRainUnit* pUnit = (Unk_FxRainUnit*)this;   // the same object, further fields
    sub_09b1f00();   // result unused, as in the image
    const Unk_RainParams* p = &pUnit->m_0100;
    Unk_FxRainDrawable* pDraw = pUnit->m_1210;
    Rain_Constants* c = (Rain_Constants*)sub_0b436b0(&pDraw->m_20, sizeof(Rain_Constants), &pDraw->m_30);
    c->m_000 = p->m_008;
    c->m_004 = p->m_46c < 200 ? p->m_46c : 200;
    c->m_008 = p->m_01c;
    c->m_00c = p->m_020;
    c->m_010 = p->m_00c;
    c->m_014 = p->m_010;
    c->m_018 = p->m_014;
    c->m_01c = p->m_018;
    c->m_020 = p->m_08c;
    c->m_024 = p->m_090;
    c->m_028 = p->m_034;
    c->m_02c = p->m_030;
    c->m_030 = p->m_094;
    c->m_034 = p->m_02c;
    c->m_038 = 1.0f / p->m_02c;
    c->m_03c = Rain_At<uint32_t>(g_1a999a0, 0x1e4);
    c->m_040 = 0;
    c->m_044 = p->m_038;
    c->m_048 = p->m_088;
    c->m_04c = p->m_1d0;
    c->m_050 = (float)p->m_060;
    c->m_054 = p->m_064;
    c->m_058 = p->m_068;
    c->m_05c = p->m_06c;
    c->m_060 = p->m_070;
    c->m_064 = p->m_074;
    c->m_068 = p->m_1c8;
    c->m_06c = p->m_1cc;
    Rain_SetVec3(c->m_070[0], p->m_430);
    Rain_SetVec3(c->m_070[1], p->m_43c);
    Rain_SetVec3(c->m_070[2], p->m_448);
    Rain_SetVec3(c->m_070[3], p->m_454);
    for (uint32_t i = 0; i < 4; ++i) {
        c->m_130[i] = p->m_0a0[i];
        c->m_170[i] = p->m_120[i];
        c->m_1b0[i] = p->m_160[i];
        c->m_0b0[i] = p->m_0e0[i];
    }
    for (uint32_t i = 0; i < 99; ++i)
        c->m_1f0[i] = p->m_470[i];

    const Unk_RenderViewCtx* pView = Rain_View(0);
    if (sub_0a65ea0(sub_0abb420(pView))) {
        c->m_8c0 = 1;
        const uint8_t* pSettings = (const uint8_t*)pView->m_10;
        const uint8_t* pObj = (const uint8_t*)sub_0abb420(pView);
        const uint32_t index = Rain_At<uint32_t>(pObj, 0x780);
        // NULL when the index is out of range or there is no table, and then dereferenced anyway, as in
        // the image.
        const uint8_t* pLight = NULL;
        if (index <= 0x1f9f) {
            const uint8_t* const* pTable = Rain_At<const uint8_t* const*>(pObj, 0x420);
            if (pTable)
                pLight = pTable[index];
        }
        c->m_820 = Rain_At<Unk_Vec4f>(pLight, 0xf0);
        c->m_830 = Rain_At<Unk_Vec4f>(pLight, 0x40);
        c->m_840 = Rain_At<Unk_Vec4f>(pLight, 0x20);
        UnkR_Store(c->m_850, _mm_setr_ps(Rain_At<float>(pLight, 0x104), Rain_At<float>(pLight, 0x100),
                                         (float)pLight[0x62], 0.0f));
        const Unk_Vec4f* pMat = Rain_At<const Unk_Vec4f*>(pLight, 0xc8);
        __m128 c0 = UnkR_Load(pMat[0]);
        __m128 c1 = UnkR_Load(pMat[1]);
        __m128 c2 = UnkR_Load(pMat[2]);
        __m128 c3 = UnkR_Load(pMat[3]);
        _MM_TRANSPOSE4_PS(c0, c1, c2, c3);
        // Factors of columns 2 and 3 of the light, or those of the render settings when both are 0.
        float f2 = Rain_At<float>(pLight, 0x88);
        float f3 = Rain_At<float>(pLight, 0x8c);
        if (f2 == 0.0f && f3 == 0.0f) {
            f2 = Rain_At<float>(pSettings, 0x340);
            f3 = Rain_At<float>(pSettings, 0x344);
        }
        const __m128 half = _mm_set1_ps(0.5f);
        UnkR_Store(c->m_860[0], _mm_mul_ps(_mm_add_ps(c0, c3), half));
        UnkR_Store(c->m_860[1], _mm_mul_ps(_mm_add_ps(c3, _mm_sub_ps(_mm_setzero_ps(), c1)), half));
        UnkR_Store(c->m_860[2], _mm_add_ps(_mm_mul_ps(c2, _mm_set1_ps(f2)), _mm_mul_ps(c3, _mm_set1_ps(f3))));
        UnkR_Store(c->m_860[3], c3);
        const float f2c = Rain_At<float>(pLight, 0x2c);
        const float range = f2c > 0.1f ? f2c : 0.1f;
        UnkR_Store(c->m_8a0, _mm_setr_ps(10.0f, -range / 0.1f, Rain_At<float>(pLight, 0x54),
                                         Rain_At<float>(pSettings, 0x150)));
        c->m_8b0 = Rain_At<Unk_Vec4f>(pLight, 0x10);
    } else {
        UnkR_Store(c->m_8b0, _mm_setzero_ps());
        c->m_8c0 = 0;
    }
    sub_0b437d0(&pUnit->m_1210->m_20, pCtx, c, sizeof(Rain_Constants));

    Unk_RainJob* pJob = Rain_Job(pUnit);
    const Rain_Element* pSrc = (const Rain_Element*)(pJob->m_b88.m_30 != 0 ? pJob->m_b88.m_10 : pJob->m_b88.m_08);
    pDraw = pUnit->m_1210;
    Rain_Element* pDst =
        (Rain_Element*)sub_0b436b0(&pDraw->m_28, (uint32_t)g_153d4d0 * 0x40, &pDraw->m_38);
    uint32_t& numElements = Rain_At<uint32_t>(pJob, 0x18);   // written by the vertex job [I]
    uint32_t count = numElements;
    const uint32_t capacity = (uint32_t)g_153d4d0;
    if (count >= capacity) {
        count = capacity;
        numElements = capacity;
    }
    for (uint64_t i = 0; i < count; ++i) {
        pDst[i].m_00[0] = pSrc[i].m_00[0];
        pDst[i].m_00[1] = pSrc[i].m_00[1];
        pDst[i].m_00[2] = pSrc[i].m_00[2];
        pDst[i].m_30 = pSrc[i].m_30;
        pDst[i].m_34 = pSrc[i].m_34;
    }
    sub_0b437d0(&pUnit->m_1210->m_28, pCtx, pDst, (uint32_t)g_153d4d0 * 0x40);

    pDraw = pUnit->m_1210;
    pDraw->m_08 = p->m_008;
    pDraw->m_10 = p->m_46c;
    pDraw->m_0c = numElements;
}

// @func 0x00c14e30
void Unk_RainDrawable::sub_0c14e30(Unk_NgenMaterial* pMaterial)
{
    m_18 = pMaterial;
}

// Same definition as the private ones of ndgi-orbis-device.cpp and material.cpp (unk/render.h only
// declares the type).
struct Unk_NdgiQword2 { uint64_t m_00; uint64_t m_08; };

// Resource block of the vertex shader (0x68 bytes, context 0x32) and the user data that points to it.
struct Rain_ShaderResources
{
    Unk_TSharp32 m_00;   // texture *(g_1a75f30 +0x7f0) +0x10
    Unk_TSharp32 m_20;   // texture of sub_0b126e0
    Unk_TSharp32 m_40;   // texture of g_17a1290 chosen by the light counts
    uint64_t     m_60;   // *(g_1a51360 +0x2670), type open
};
struct Rain_UserData
{
    Unk_NdgiQword2              m_00;   // V# of the structured buffer
    uint64_t                    m_10;   // constant block
    const Rain_ShaderResources* m_18;
};

// Vertex shader name ids by type (rodata 0x118f610).
static const uint32_t s_vsByType[4] = { 0x40912ce5, 0x4767cfe3, 0x60de315f, 0x61af4e04 };

// @func 0x00c14e40
// Draws a unit in pass 0x1a: vertex shader by type (0xb6403391 for other types and while the water
// manager's byte +0x1ed is set), render states, then the material's pass techId, or the plain pixel
// shader 0x11725e40 while byte +0x1ec is set; 6 indices per quad, m_0c instances.
void Unk_RainDrawable::sub_0c14e40(Unk_GfxContext* pCtx, int32_t pass, int32_t techId, void* pvViews,
                                   void* pvTexA)
{
    Unk_NgenCbView* views = (Unk_NgenCbView*)pvViews;
    void* const* texA = (void* const*)pvTexA;
    if (pass != 0x1a)
        return;
    // Larger of the light object's +0x784 and the frame record's +0x868 (unsigned max, signed tests).
    const uint8_t* pLights = (const uint8_t*)sub_0abb420(Rain_View(0));
    const uint32_t numB = Rain_At<uint32_t>(sub_09b1f00(), 0x868);
    const uint32_t numA = Rain_At<uint32_t>(pLights, 0x784);
    const int32_t num = (int32_t)(numA < numB ? numB : numA);
    uint64_t preset;
    if (num < 2)
        preset = 7;
    else if (num == 2)
        preset = 0x11;
    else if (num < 5)
        preset = 0x12;
    else
        preset = 0x13 + (num > 8 ? 1 : 0);

    const Unk_AllocContext ctx = { 0x32 };
    Rain_ShaderResources* pRes = (Rain_ShaderResources*)operator new(sizeof(Rain_ShaderResources), &ctx, 0x10);
    pRes->m_00 = sub_0b43be0((const uint64_t*)(Rain_At<uint8_t*>(g_1a75f30, 0x7f0) + 0x10));
    const uint64_t texB = (uint64_t)sub_0b126e0();
    pRes->m_20 = sub_0b43be0(&texB);
    const uint64_t texC = Rain_At<uint64_t>(g_17a1290, preset * 0x60 + 0x3eb0);
    pRes->m_40 = sub_0b43be0(&texC);
    pRes->m_60 = Rain_At<uint64_t>(g_1a51360, 0x2670);

    Rain_UserData user;
    user.m_10 = sub_0b43830(&m_30);
    user.m_00 = sub_0b43960(&m_38);
    user.m_18 = pRes;
    sub_0b31a70(pCtx, &user, sizeof(user));

    uint32_t vsId = 0xb6403391;
    if (m_08 <= 3)
        vsId = s_vsByType[m_08];
    if (g_1a999a0[0x1ed] != 0)
        vsId = 0xb6403391;
    void** vs = sub_0a9a3c0(g_178c798, vsId);
    void** ps = sub_0a9a520(g_178c798, 0x11725e40);
    sub_0b4c540(pCtx, vs);
    sub_0b32740(pCtx, NULL);
    sub_0b4b920(pCtx, g_179fb98.m_1a0[2], 0);
    sub_0b4b980(pCtx, g_179fb98.m_108[2]);
    sub_0b4b840(pCtx, g_179fb98.m_130[0], NULL, NULL, 0xff);
    if (g_1a999a0[0x1ec] != 0) {
        sub_0b4c580(pCtx, ps);
    } else {
        Unk_NgenMatParam* pPass = m_18->m_08 ? m_18->m_08[techId] : NULL;
        if (pPass) {
            sub_0b6bea0(m_18, pCtx, true);
            // View 2 = the material's constant buffers (the scope goes to +0x10, as in mesh-gpu-inst.cpp).
            const Unk_CBufferPool* pPool = &m_18->m_20;
            Rain_At<uint32_t>(&views[2], 0x10) = pPool->m_scope;
            views[2].m_pEntries = pPool->m_pEntries;
            views[2].m_count = pPool->m_count;
            sub_0b6ad50(pPass, pCtx, views, texA, NULL, NULL, NULL, NULL, NULL, NULL, 0xff, NULL);
        }
    }
    const uint32_t numIndices = m_10 * 6;
    sub_0b2f670(pCtx, m_40, 0x39, 0);
    sub_0b2f710(pCtx, (uint32_t)5);
    // The image also clears r8 and r9 here; sub_0b30230 reads four arguments [V 0xb30230].
    sub_0b30230(pCtx, numIndices, m_0c, 0);
}

// @func 0x00c15180 sym=_GLOBAL__sub_I_rain_mgr.cpp
// Static initialiser: the derived sizes, the manager (destructor 0xc13140 through __cxa_atexit),
// then the 'RainJob' job-name record (bss 0x1a99980).
uint32_t g_153d4d0 = 3000;
uint32_t g_153d4d4 = 100;
uint32_t g_1a94440 = g_153d4d4 * 6;
uint32_t g_1a94444 = g_153d4d0 << 6;
Unk_RainMgr g_rainMgr __asm__("g_1a94480");
static Unk_JobNameRecord g_1a99980;
struct Unk_RainJobRegistrar   // INFERRED: registration object of the job-name macro
{
    Unk_RainJobRegistrar() { sub_0002570(&g_1a99980, "RainJob", RainJob); }
};
static Unk_RainJobRegistrar s_rainJobRegistrar;

// @func 0x00c13140 sym=_ZN11Unk_RainMgrD1Ev
// Destructor (implicit): the units' Unk_RainBuf members, last first.
