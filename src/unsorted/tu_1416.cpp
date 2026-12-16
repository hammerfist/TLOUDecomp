// TU 1416 (0xc12510..0xc12f51, 18 functions; all 18 here).  No source-path string except the log
// line 'Logout water w/ displacement - Releasing displacement memory' (0xc12999); every caller passes
// the water manager g_1a999a0, and water-mgr.cpp (TU 1420) calls the allocation, release and set
// selection, so this is a second ndlib water-area file of the manager, name unknown.
// Reconstruction by o55-ndanim-15.
//
// The TU keeps the surface query buffers: two sets (Unk_WaterQuerySet, +0x3518 / +0x3548) of 1800
// point records (0x24 bytes) and 800 records of a second kind (0x20 bytes); +0x3578 is the set that
// takes new queries.  A query stores its points, returns a handle {first index, frame (+0x34e4)} and
// is read back later through the handle when the frame matches one of the sets.  Points with an
// infinite or NaN coordinate get a zero record.  The TU 1416 view of the manager is the overlay
// Unk_WaterQueryMgr (unk/ndlib-water.h).  Roles [I]; evidence [V] from the image.
//
// Original bug kept (sub_0c12840): after freeing a set's second buffer (m_20) the inlined reset
// clears m_18 (already freed and cleared) instead, so m_20 keeps its dangling pointer.
//
// Not reconstructed: none.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/startup.h"     // g_1524a70, sub_0c812c0, sub_0c84610 (MsgSetThreadChannel)
#include "unk/process.h"     // Unk_1524a70_18 / Unk_1524a70_20
#include "unk/memory.h"      // sub_0c76d00
#include "unk/corelib-memory.h"   // sub_0c81050
#include "unk/msg.h"         // sub_0c84640 (PrintToActiveMsgOutput)
#include "unk/ndphys.h"      // sub_0c129d0, sub_0c12d30, sub_0c12e00
#include "unk/ndlib-water.h"

// @func 0x00c12510 sym=_ZL11sub_0c12510PcmPKcz
// @func 0x00c125d0 sym=_ZL11sub_0c125d0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c12510, sub_0c125d0)

static inline Unk_WaterQueryMgr* Wq_Mgr(void* p)
{
    return static_cast<Unk_WaterQueryMgr*>(p);
}

// True when x, y or z is infinite or NaN: (x, y, z, z) masked with the exponent bits and compared
// with them (constant 0x118f510 / 0x118f520: four 0x7f800000).
static inline bool Wq_NotFinite(const float* p)
{
    const __m128 exp = _mm_castsi128_ps(_mm_set1_epi32(0x7f800000));
    const __m128 v = _mm_setr_ps(p[0], p[1], p[2], p[2]);
    return _mm_movemask_ps(_mm_cmpeq_ps(_mm_and_ps(v, exp), exp)) != 0;
}

// Queries run only while the game clock advances or g_1524a70.field_20->field_1a is set.
static inline bool Wq_ClockAllows()
{
    return g_1524a70.field_18->field_90.m_deltaTime != 0.0f || g_1524a70.field_20->field_1a;
}

// @func 0x00c126f0
// Resets a buffer set (the buffers are not freed).
void sub_0c126f0(void* p)
{
    Unk_WaterQuerySet* pSet = static_cast<Unk_WaterQuerySet*>(p);
    pSet->m_00 = false;
    pSet->m_04 = 0;
    pSet->m_28 = false;
    pSet->m_18 = NULL;
}

// @func 0x00c12710
// Allocates both sets' buffers (context 6, alignment 0x80) and fills them with a debug pattern.
void sub_0c12710(void* pWaterMgr)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    Unk_AllocContext c0;
    c0.field_00 = 6;
    m->m_sets[0].m_18 = (Unk_WaterQueryResA*)sub_0c812c0(0xfd20, &c0, 0x80);
    Unk_AllocContext c1;
    c1.field_00 = 6;
    m->m_sets[1].m_18 = (Unk_WaterQueryResA*)sub_0c812c0(0xfd20, &c1, 0x80);
    sub_0c76d00(m->m_sets[0].m_18, 0xca102ca102ca102cull, 0xfd20);
    sub_0c76d00(m->m_sets[1].m_18, 0xca102ca102ca102cull, 0xfd20);
    Unk_AllocContext c2;
    c2.field_00 = 6;
    m->m_sets[0].m_20 = (Unk_WaterQueryResB*)sub_0c812c0(0x6400, &c2, 0x80);
    Unk_AllocContext c3;
    c3.field_00 = 6;
    m->m_sets[1].m_20 = (Unk_WaterQueryResB*)sub_0c812c0(0x6400, &c3, 0x80);
    sub_0c76d00(m->m_sets[0].m_20, 0xca102ca102ca102cull, 0x6400);
    sub_0c76d00(m->m_sets[1].m_20, 0xca102ca102ca102cull, 0x6400);
    // The set index is read through the global, not through pWaterMgr [V 0xc127fc].
    m->m_3578 = g_waterMgr.m_63c != 0 ? &m->m_sets[1] : &m->m_sets[0];
    m->m_34e0 = true;
}

// @func 0x00c12840
// Frees the buffers (pattern fill first).  See the file header for the reset bug on m_20.
void sub_0c12840(void* pWaterMgr)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    for (uint32_t i = 0; i < 2; ++i)
    {
        Unk_WaterQuerySet* pSet = &m->m_sets[i];
        if (pSet->m_18 != NULL)
        {
            sub_0c76d00(pSet->m_18, 0x102ac102ac102ac1ull, 0xfd20);
            if (pSet->m_18 != NULL)
                sub_0c81050(pSet->m_18);
            sub_0c126f0(pSet);
        }
    }
    for (uint32_t i = 0; i < 2; ++i)
    {
        Unk_WaterQuerySet* pSet = &m->m_sets[i];
        if (pSet->m_20 != NULL)
        {
            sub_0c76d00(pSet->m_20, 0x102ac102ac102ac1ull, 0x6400);
            if (pSet->m_20 != NULL)
                sub_0c81050(pSet->m_20);
            sub_0c126f0(pSet);   // original bug: clears m_18, not m_20
        }
    }
    m->m_34e0 = false;
    sub_0c84610(2);
    sub_0c84640("Logout water w/ displacement - Releasing displacement memory");
}

// @func 0x00c129b0
bool sub_0c129b0(void* pWaterMgr)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    if (!m->m_34e0)
        return false;
    return m->m_3578->m_00;
}

// @func 0x00c129d0
// Adds `count` point queries to the current set; the handle gets the first record and the frame.
// The count is compared signed [V 0xc12a67 jg, 0xc12a6f jle]; the declared type is kept (unk/ndphys.h).
bool sub_0c129d0(void* pSys, uint32_t countArg, const Unk_Float3* pPositions, int32_t* pHandle, uint32_t mask)
{
    const int32_t count = (int32_t)countArg;
    Unk_WaterQueryMgr* m = Wq_Mgr(pSys);
    pHandle[0] = -1;
    pHandle[1] = 0;
    if (!m->m_34e0)
        return false;
    if (!m->m_34e8)
        return false;
    if (m->m_3578->m_28)
        return false;
    if (!Wq_ClockAllows())
        return false;

    Unk_WaterQuerySet* pSet = m->m_3578;
    int32_t start;
    if (pSet->m_00)
    {
        pSet->m_00 = false;
        pSet->m_04 = 0;
        start = 0;
    }
    else
    {
        start = pSet->m_04;
    }
    if (start + count > 0x707)
        return false;

    const float* p = (const float*)pPositions;
    for (int32_t i = 0; i < count; ++i, p += 3)
    {
        Unk_WaterQueryResA* r = &m->m_3578->m_18[start + i];
        if (Wq_NotFinite(p))
        {
            r->m_00 = 0.0f;
            r->m_04 = 0.0f;
            r->m_0c = 0;
            r->m_0e = 0;
        }
        else
        {
            r->m_00 = p[0];
            r->m_04 = p[2];
            r->m_0c = (uint16_t)mask;
            r->m_0e = 0;
        }
        r->m_10 = 0.0f;
        r->m_14 = 1.0f;
        r->m_18 = 0;
        r = &m->m_3578->m_18[start + i];   // reloaded [V 0xc12b27]
        r->m_1c = 0;
        r->m_20 = 0;
    }
    m->m_3578->m_04 += count;
    pHandle[0] = start;
    pHandle[1] = (int32_t)m->m_34e4;
    return true;
}

// @func 0x00c12b80
// The same for the second record kind: point, the sixth argument and three values per point.
bool sub_0c12b80(void* pWaterMgr, int32_t count, const Unk_Float3* pPositions, const uint32_t* pValues,
                 int32_t* pHandle, uint32_t a5)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    pHandle[0] = -1;
    pHandle[1] = 0;
    if (!m->m_34e0)
        return false;
    if (!m->m_34e8)
        return false;
    if (m->m_3578->m_28)
        return false;
    if (!Wq_ClockAllows())
        return false;

    Unk_WaterQuerySet* pSet = m->m_3578;
    int32_t start;
    if (pSet->m_00)
    {
        pSet->m_00 = false;
        pSet->m_10 = 0;
        start = 0;
    }
    else
    {
        start = pSet->m_10;
    }
    if (start + count > 0x31f)
        return false;

    const float* p = (const float*)pPositions;
    for (int32_t i = 0; i < count; ++i, p += 3, pValues += 3)
    {
        if (Wq_NotFinite(p))
        {
            m->m_3578->m_20[start + i].m_00 = 0.0f;
            Unk_WaterQueryResB* r = &m->m_3578->m_20[start + i];
            r->m_04 = 0.0f;
            r->m_08 = 0.0f;
            r->m_0c = 0;
            r->m_10[0] = 0;
            r->m_10[1] = 0;
            r->m_10[2] = 0;
        }
        else
        {
            m->m_3578->m_20[start + i].m_00 = p[0];
            Unk_WaterQueryResB* r = &m->m_3578->m_20[start + i];
            r->m_04 = p[1];
            r->m_08 = p[2];
            r->m_10[0] = pValues[0];
            r->m_10[1] = pValues[1];
            r->m_10[2] = pValues[2];
            r->m_0c = a5;
        }
    }
    m->m_3578->m_10 += count;
    pHandle[0] = start;
    pHandle[1] = (int32_t)m->m_34e4;
    return true;
}

// @func 0x00c12d30
// Point records of a handle whose frame matches one of the sets.
bool sub_0c12d30(void* pSys, const int32_t* pHandle, void** ppResults)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pSys);
    if (!m->m_34e0)
        return false;
    if (!m->m_171)
        return false;
    Unk_WaterQuerySet* pSet;
    if ((uint32_t)pHandle[1] == m->m_sets[0].m_08)
        pSet = &m->m_sets[0];
    else if ((uint32_t)pHandle[1] == m->m_sets[1].m_08)
        pSet = &m->m_sets[1];
    else
        return false;
    if (!pSet->m_00)
        return false;
    *ppResults = &pSet->m_18[pHandle[0]];
    return true;
}

// @func 0x00c12d90
// The same for the second record kind.
bool sub_0c12d90(void* pWaterMgr, const int32_t* pHandle, void** ppResults)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    if (!m->m_34e0)
        return false;
    if (!m->m_171)
        return false;
    Unk_WaterQuerySet* pSet;
    if ((uint32_t)pHandle[1] == m->m_sets[0].m_08)
        pSet = &m->m_sets[0];
    else if ((uint32_t)pHandle[1] == m->m_sets[1].m_08)
        pSet = &m->m_sets[1];
    else
        return false;
    if (!pSet->m_00)
        return false;
    *ppResults = &pSet->m_20[pHandle[0]];
    return true;
}

// @func 0x00c12df0
// Clears three flags; the first two arguments are not read.
void sub_0c12df0(void* a0, void* a1, bool* pA, bool* pB, bool* pC)
{
    (void)a0;
    (void)a1;
    *pC = false;
    *pB = false;
    *pA = false;
}

// @func 0x00c12e00
// True when the handle is set and its frame matches one of the sets.
bool sub_0c12e00(void* pSys, const int32_t* pHandle)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pSys);
    if (!m->m_34e0)
        return false;
    if (!m->m_171)
        return false;
    if (pHandle[0] == -1)
        return false;
    return (uint32_t)pHandle[1] == m->m_sets[0].m_08 || (uint32_t)pHandle[1] == m->m_sets[1].m_08;
}

// @func 0x00c12e40
// Selects the set that takes new queries.
void sub_0c12e40(void* pWaterMgr, uint32_t index)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    m->m_3578 = index != 0 ? &m->m_sets[1] : &m->m_sets[0];
}

// @func 0x00c12e60
// Clears the counts and the block flag of set a (-1: the current set).
void sub_0c12e60(void* pWaterMgr, uint32_t a)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    switch (a)
    {
    case 0xffffffffu:
        m->m_3578->m_04 = 0;
        m->m_3578->m_10 = 0;
        m->m_3578->m_28 = false;
        break;
    case 0:
        m->m_sets[0].m_04 = 0;
        m->m_sets[0].m_10 = 0;
        m->m_sets[0].m_28 = false;
        break;
    case 1:
        m->m_sets[1].m_04 = 0;
        m->m_sets[1].m_10 = 0;
        m->m_sets[1].m_28 = false;
        break;
    }
}

// @func 0x00c12ec0
// Whether the set selected by g_waterMgr.m_63c holds point records.
bool sub_0c12ec0(void* pWaterMgr)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    if (!m->m_34e0)
        return false;
    int32_t count = g_waterMgr.m_63c != 0 ? m->m_sets[1].m_04 : m->m_sets[0].m_04;
    return count > 0;
}

// @func 0x00c12f00
// The same for the second record kind.
bool sub_0c12f00(void* pWaterMgr)
{
    Unk_WaterQueryMgr* m = Wq_Mgr(pWaterMgr);
    if (!m->m_34e0)
        return false;
    int32_t count = g_waterMgr.m_63c != 0 ? m->m_sets[1].m_10 : m->m_sets[0].m_10;
    return count > 0;
}

// @func 0x00c12f40
// Returns 0; no caller.  UNRESOLVED: parameters and return type (32-bit zero).
int32_t sub_0c12f40()
{
    return 0;
}

// @func 0x00c12f50
// Empty; no caller.  UNRESOLVED: parameters.
void sub_0c12f50()
{
}
