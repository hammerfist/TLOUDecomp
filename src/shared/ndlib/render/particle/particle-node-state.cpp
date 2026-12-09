// shared/src/ndlib/render/particle/particle-node-state.cpp (TU 1464, 0xc57a80..0xc59525, 7 functions).
// Reconstruction by o55-rpart-4.  Path from the TU's assert-file string.
//
// Field node state: the parameters of a particle definition's field nodes are
// evaluated (particle-eval.cpp, TU 1332) into 0x100-byte states.
//
// Not reconstructed (left out, claims released): UpdateFieldState (0xc57cc0, 3672
// bytes), sub_0c58e00 (0xc58e00, 1422 bytes) and sub_0c59390 (0xc59390, 405 bytes,
// matrix of a field state through UpdateFieldState): large SIMD code not reviewed to
// the standard required.
//
// Names with image evidence: UpdateFieldState (assert __FUNCTION__, declared only).
// Everything else is a placeholder.
#include <stddef.h>
#include <stdint.h>
#include <x86intrin.h>

#include "unk/nd-tu-statics.h"
#include "unk/simd-vec.h"      // Unk_Vec4
#include "unk/particle-ngen.h" // field node / state views

// @func 0x00c57a80 sym=_ZL11sub_0c57a80PcmPKcz
// @func 0x00c57b40 sym=_ZL11sub_0c57b40PKcibS0_z
ND_TU_STATIC_HELPERS(sub_0c57a80, sub_0c57b40)

// @func 0x00c57c60
// Updates the state of every field node of the context's definition (0x100 bytes each).
// Returns the node count.
// UNRESOLVED: the second argument is never read.
uint32_t sub_0c57c60(Unk_PartFieldState* pStates, void* pArg, Unk_PartEvalCtx* pCtx)
{
    const Unk_PartSystemDef* pDef = pCtx->m_pDef;
    uint32_t n = pDef->m_numNodes;
    Unk_PartFieldNode** ppNodes = pDef->m_ppNodes;
    for (uint32_t i = 0; i < n; ++i)
        UpdateFieldState(&pStates[i], ppNodes[i], pCtx);
    return n;
}

// @func 0x00c58b20
// Evaluates the definition's own node (field_e8) into a state: the vectors and floats
// of its mode (m_mode non-zero or zero), then the two common floats and the node's
// table entries (sub_0b7e9f0).
void sub_0c58b20(Unk_PartFieldState* pState, Unk_PartEvalCtx* pCtx)
{
    pState->field_40 = sub_0b7b4e0(pCtx, pCtx->m_pDef->field_60);
    const Unk_PartFieldNode* pNode = pCtx->m_pDef->field_e8;
    __m128 v20 = _mm_loadu_ps(pNode->field_20);   // read before the mode test (0xc58b58)
    if (pNode->m_mode != 0) {
        _mm_storeu_ps(pState->field_00, sub_0b7b750(Unk_Vec4(v20), pCtx).m);
        _mm_storeu_ps(pState->field_10, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_30)), pCtx).m);
        _mm_storeu_ps(pState->field_20, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_40)), pCtx).m);
        pState->field_60 = sub_0b7b4e0(pCtx, pNode->field_14);
        pState->field_4c = sub_0b7b4e0(pCtx, pNode->field_60);
        _mm_storeu_ps(pState->field_30, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_50)), pCtx).m);
        pState->field_64 = sub_0b7b4e0(pCtx, pNode->field_64);
        pState->field_68 = sub_0b7b4e0(pCtx, pNode->field_68);
        pState->field_6c = sub_0b7b4e0(pCtx, pNode->field_6c);
        pState->field_70 = sub_0b7b4e0(pCtx, pNode->field_70);
        pState->field_74 = sub_0b7b4e0(pCtx, pNode->field_74);
        pState->field_78 = sub_0b7b4e0(pCtx, pNode->field_78);
    } else {
        _mm_storeu_ps(pState->field_00, sub_0b7b750(Unk_Vec4(v20), pCtx).m);
        _mm_storeu_ps(pState->field_10, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_30)), pCtx).m);
        pState->field_50 = sub_0b7b4e0(pCtx, pNode->field_50[3]);
        pState->field_4c = sub_0b7b4e0(pCtx, pNode->field_60);
        pState->field_54 = sub_0b7b4e0(pCtx, pNode->field_50[0]);
        pState->field_58 = sub_0b7b4e0(pCtx, pNode->field_50[1]);
        pState->field_5c = sub_0b7b4e0(pCtx, pNode->field_50[2]);
        _mm_storeu_ps(pState->field_30, sub_0b7b750(Unk_Vec4(_mm_loadu_ps(pNode->field_40)), pCtx).m);
    }
    pState->field_44 = sub_0b7b4e0(pCtx, pNode->field_04);
    pState->field_48 = sub_0b7b4e0(pCtx, pNode->field_08);
    uint32_t count = pNode->field_0e;
    if (count != 0)
        sub_0b7e9f0(pState, &pCtx->m_pDef->field_c8[pNode->field_0c], pCtx, count);
}
