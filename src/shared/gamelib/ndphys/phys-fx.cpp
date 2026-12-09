// shared/src/gamelib/ndphys/phys-fx.cpp (TU 954, 0x9305b0..0x933f41, 23 functions).
// Reconstruction by o55-gphys-4.  Path from the assert file string.
//
// Physics effects of a rigid body (Unk_PhysFx, unk/ndphys.h; class name UNRESOLVED): the state
// that drives hit / slide / roll effects from contacts, with up to five spawned effect processes.
// Reconstructed here: the reset, Init, binding to a body (kills the effect processes when the
// body changes), moving the state to another body, SyncDc, flag setters, the two smoothed
// vectors, and the two "-phys-fx" / "-skel-phys-fx" data lookups.
//
// Names with image evidence: SyncDc (assert function name, DB), Init (assert function name of
// 0x930aa0); m_pFxProto / m_numHits / kMaxHits from the assert text.
//
// Left out (claims released): contact / update code over library bodies and effect spawning,
// not reconstructed faithfully in this batch: 0x9305b0 PhysFxIsUnderwaterBody (668 bytes),
// 0x930850 (271), 0x930960 (310), 0x9312c0 (1342), 0x931800 (357), 0x931970 (4147, 'Update'),
// 0x9329b0 (2364), 0x933300 (943), 0x9336b0 (617), 0x933920 (1056), 0x933d40 (364).
#include <stddef.h>
#include <stdint.h>

#include "unk/assert.h"
#include "unk/process.h"   // Unk_ProcessFromHandle, sub_0a7f5b0
#include "unk/script.h"    // sub_0bc4d50, sub_0be8610
#include "unk/ndphys.h"

#define PHYSFX_FILE "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/ndphys/phys-fx.cpp"

// RigidBodyHandle(pBody) assigned to dst: the handle constructor writes into uninitialised stack,
// then a 12-byte copy (id first).  INFERRED form (as in composite-body-penetration.cpp).
struct Unk_RawHandle
{
    RigidBody* m_pBody;
    U32        m_id;
};
static inline void AssignHandle(RigidBodyHandle& dst, const RigidBody* pBody)
{
    Unk_RawHandle h;
    sub_0a6dec0((RigidBodyHandle*)&h, pBody);
    dst.m_id = h.m_id;
    dst.m_pBody = h.m_pBody;
}

void sub_0930c00(Unk_PhysFx* pFx);
void sub_0930d10(Unk_PhysFx* pFx, const RigidBody* pBody);

// @func 0x00930aa0
// Init [N assert function name]: prototype, reset, bind to pBody.
void sub_0930aa0(Unk_PhysFx* pFx, const RigidBody* pBody, const Unk_PhysFxProto* pProto)
{
    pFx->m_pFxProto = pProto;
    RECON_ASSERT(pFx->m_pFxProto->m_numHits <= 8, "m_pFxProto->m_numHits <= kMaxHits", PHYSFX_FILE, "Init", 0xa8);
    sub_0930c00(pFx);
    sub_0930d10(pFx, pBody);
}

// @func 0x00930c00
// Reset (inlined into its callers in this TU).
void sub_0930c00(Unk_PhysFx* pFx)
{
    pFx->field_28 = -1.0f;
    pFx->field_2c = 0;
    for (I32 i = 0; i < 5; i++) {
        pFx->m_processes[i].m_pRec = NULL;
        pFx->m_processes[i].m_id = 0;
    }
    _mm_storeu_ps(pFx->field_f8, _mm_set1_ps(-1.0f));
    pFx->field_108 = -1.0f;
    pFx->field_30 = 0;
    pFx->field_38 = 0;
    AssignHandle(pFx->field_10, NULL);
    pFx->field_40 = _mm_setr_ps(0.0f, 1.0f, 0.0f, 0.0f);
    pFx->field_a0 = 0;
    pFx->field_3a_b4 = 0;   // UNRESOLVED: the bits are cleared after the 32-bit store above
    pFx->field_3a_b6 = 0;
    pFx->field_3a_b7 = 0;
    pFx->field_3a_b8 = 0;
    pFx->field_35 = 0;
    pFx->field_34 = 0;
    pFx->field_90 = _mm_setzero_ps();
}

// @func 0x00930d10
// Binds the state to pBody; when it was bound to another live body, the effect processes are
// killed (KillTree through 0xa7f5b0, also for empty slots) and the state is reset first.
void sub_0930d10(Unk_PhysFx* pFx, const RigidBody* pBody)
{
    RigidBody* pCur = pFx->m_hBody.ToBody();
    if (pCur && pCur != pBody) {
        for (I32 i = 0; i < 5; i++)
            sub_0a7f5b0(Unk_ProcessFromHandle(pFx->m_processes[i].m_pRec, pFx->m_processes[i].m_id));
        sub_0930c00(pFx);
    }
    AssignHandle(pFx->m_hBody, pBody);
}

// @func 0x00930f40
// Moves the state from pSrc to pDst bound to pBody; pSrc keeps its data but loses its body and
// its effect processes.
void sub_0930f40(Unk_PhysFx* pDst, const RigidBody* pBody, Unk_PhysFx* pSrc)
{
    memcpy(pDst, pSrc, sizeof(Unk_PhysFx));
    AssignHandle(pDst->m_hBody, pBody);
    AssignHandle(pSrc->m_hBody, NULL);
    for (I32 i = 0; i < 5; i++) {
        pSrc->m_processes[i].m_pRec = NULL;
        pSrc->m_processes[i].m_id = 0;
    }
}

// @func 0x00931010
// Name: DB 'SyncDc' [string-evidence: assert function name].  New prototype, reset.
void SyncDc(Unk_PhysFx* pFx, const Unk_PhysFxProto* pProto)
{
    pFx->m_pFxProto = pProto;
    RECON_ASSERT(pFx->m_pFxProto->m_numHits <= 8, "m_pFxProto->m_numHits <= kMaxHits", PHYSFX_FILE, "SyncDc", 0xbb);
    sub_0930c00(pFx);
}

// @func 0x00931150
void sub_0931150(Unk_PhysFx* pFx, bool b)
{
    pFx->field_3a_b5 = b;
}

// @func 0x00931170
// Updates bit 1: false without a live body or physics body, or for a body of motion type 4 / 5
// without bit 5; otherwise field_40.y > 0 and not bit 6.  No callers in the image.
void sub_0931170(Unk_PhysFx* pFx)
{
    const Unk_RigidBodyData* pBody = (const Unk_RigidBodyData*)pFx->m_hBody.ToBody();
    if (pBody == NULL) {
        pFx->field_3a_b1 = 0;
        return;
    }
    const Unk_HkRigidBody* pHk = pBody->m_pHkBody;
    if (pHk == NULL) {
        pFx->field_3a_b1 = 0;
        return;
    }
    bool b;
    if ((*((const U8*)pHk + 0x15c) | 1) == 5 && !pFx->field_3a_b5)
        b = false;
    else if (_mm_cvtss_f32(_mm_broadcast_ss((const float*)&pFx->field_40 + 1)) > 0.0f)
        b = !pFx->field_3a_b6;
    else
        b = false;
    pFx->field_3a_b1 = b;
}

// @func 0x00931200
// Smooths *pA / *pB into field_50 / field_60 (factor g_1520994; first call copies) and returns
// the smoothed values through the arguments.  No callers in the image.
void sub_0931200(Unk_PhysFx* pFx, __m128* pA, __m128* pB)
{
    if (!pFx->field_3a_b4) {
        pFx->field_50 = *pA;
        pFx->field_60 = *pB;
        pFx->field_3a_b4 = 1;
        return;
    }
    const __m128 t = _mm_set1_ps(g_1520994);
    const __m128 s = _mm_sub_ps(g_1aa4940, t);
    pFx->field_50 = _mm_add_ps(_mm_mul_ps(t, *pA), _mm_mul_ps(s, pFx->field_50));
    *pA = pFx->field_50;
    pFx->field_60 = _mm_add_ps(_mm_mul_ps(t, *pB), _mm_mul_ps(s, pFx->field_60));
    *pB = pFx->field_60;
}

// @func 0x00931270
// Same smoothing for field_70.  No callers in the image.
void sub_0931270(Unk_PhysFx* pFx, __m128* pA)
{
    if (!pFx->field_3a_b7) {
        pFx->field_70 = *pA;
        pFx->field_3a_b7 = 1;
        return;
    }
    const __m128 t = _mm_set1_ps(g_1520994);
    pFx->field_70 = _mm_add_ps(_mm_mul_ps(t, *pA), _mm_mul_ps(_mm_sub_ps(g_1aa4940, t), pFx->field_70));
    *pA = pFx->field_70;
}

// @func 0x009332f0
// Empty; no callers.  Signature UNRESOLVED.
void sub_09332f0()
{
}

// @func 0x00933eb0
// Phys-fx data "<name>-phys-fx" (module 0x88bcd76e), NULL when missing or empty.
const void* sub_0933eb0(StringId32 id)
{
    const void* const* p = (const void* const*)sub_0bc4d50(sub_0be8610(id, "-phys-fx", true), 0x88bcd76e, NULL);
    if (p == NULL)
        return NULL;
    return *p ? p : NULL;
}

// @func 0x00933f00
// Same for "<name>-skel-phys-fx".
const void* sub_0933f00(StringId32 id)
{
    const void* const* p = (const void* const*)sub_0bc4d50(sub_0be8610(id, "-skel-phys-fx", true), 0x88bcd76e, NULL);
    if (p == NULL)
        return NULL;
    return *p ? p : NULL;
}
